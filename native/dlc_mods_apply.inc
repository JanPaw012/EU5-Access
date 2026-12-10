/* Apply uses the real full primary event. Hashes are private, transient
 * confirmation pins, never log payloads. Presentation order is irrelevant
 * to the canonical DLC state; mod load order is significant. */
typedef struct DapDraft {
    int32_t id,mods,dlcs;
    WCHAR name[256]; /* Private playset identity, hashed only in memory. */
    int32_t mod_id[DMC_ROWS];
    WCHAR dlc_key[DMC_ROWS][256];
    unsigned char dlc_enabled[DMC_ROWS];
} DapDraft;
/* A confirmed menu is useful before Apply's stronger completion proof.
 * Unknown loading state, an open modal or unconfirmed menu never qualifies. */
static BOOL dap_transition_menu(BOOL menu_ready,BOOL panel_closed,BOOL progress,
                                LoadingPhase phase) {
    return menu_ready && panel_closed && progress &&
        (phase==LOADING_PHASE_ACTIVE || phase==LOADING_PHASE_READY || phase==LOADING_PHASE_ABSENT);
}
typedef enum DapMenuPhase {DAP_MENU_BLOCKED,DAP_MENU_READONLY,DAP_MENU_COMPLETE} DapMenuPhase;
static DapMenuPhase dap_menu_phase(BOOL menu_ready,BOOL panel_closed,BOOL progress,
                                    LoadingPhase phase,BOOL state_confirmed,BOOL busy,
                                    BOOL can_apply,BOOL active_matches) {
    if(!dap_transition_menu(menu_ready,panel_closed,progress,phase))return DAP_MENU_BLOCKED;
    if(state_confirmed && !busy && !can_apply && active_matches &&
       (phase==LOADING_PHASE_READY || phase==LOADING_PHASE_ABSENT))return DAP_MENU_COMPLETE;
    return DAP_MENU_READONLY;
}
static BOOL dap_draft(const DmcDocument *d,DapDraft *out) {
    DapDraft *p=(DapDraft *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*p));
    BOOL ok=FALSE;uintptr_t array=0;int32_t count=0;
    if(!p || !d || d->mod_count<0 || (unsigned)d->mod_count>DMC_ROWS ||
       !ach_vector(d->backend_playset+0x28,DMC_ROWS,16,&array,&count))goto done;
    p->id=d->id;p->mods=d->mod_count;p->dlcs=count;
    if(!ach_plain_text(d->backend_playset,p->name,256) || !*p->name)goto done;
    for(int32_t i=0;i<d->mod_count;++i) {
        uintptr_t member=0;int32_t id=0;unsigned order=0;
        if(!read_exact(d->mod_array+8u*i,&member,8) || !dmc_selected_member(d,member,&id,&order) ||
           !order || order>(unsigned)p->mods || p->mod_id[order-1])goto done;
        for(int32_t j=0;j<p->mods;++j)if(p->mod_id[j]==id)goto done;
        p->mod_id[order-1]=id;
    }
    for(int32_t i=0;i<count;++i) {
        uintptr_t key=0;
        if(!read_exact(array+16u*i,&key,8) || !ld_pointer(key) ||
           !ach_plain_text(key,p->dlc_key[i],256) || !*p->dlc_key[i] ||
           !read_exact(array+16u*i+8,&p->dlc_enabled[i],1) || p->dlc_enabled[i]>1)goto done;
        for(int32_t j=0;j<i;++j)if(!wcscmp(p->dlc_key[j],p->dlc_key[i]))goto done;
    }
    for(int32_t i=1;i<count;++i)for(int32_t j=i;j>0 && wcscmp(p->dlc_key[j-1],p->dlc_key[j])>0;--j) {
        WCHAR key[256];memcpy(key,p->dlc_key[j],sizeof(key));
        memcpy(p->dlc_key[j],p->dlc_key[j-1],sizeof(key));memcpy(p->dlc_key[j-1],key,sizeof(key));
        unsigned char enabled=p->dlc_enabled[j];p->dlc_enabled[j]=p->dlc_enabled[j-1];p->dlc_enabled[j-1]=enabled;
        SecureZeroMemory(key,sizeof(key));
    }
    *out=*p;ok=TRUE;
done:
    if(p){SecureZeroMemory(p,sizeof(*p));HeapFree(GetProcessHeap(),0,p);}return ok;
}
static BOOL dap_digest(const DmcDocument *d,BOOL guard,unsigned char out[32]) {
    DapDraft *a=(DapDraft *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*a));
    DapDraft *b=(DapDraft *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*b));
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;DWORD length=32;DapState state={0};BOOL ok=FALSE;
    SecureZeroMemory(out,32);
    if(!a || !b || !dap_draft(d,a) || !dap_draft(d,b) || memcmp(a,b,sizeof(*a)) ||
       (guard && (!dap_state(d,&state) || !dap_can_apply(d,&state))))goto done;
    /* Backend IDs are session identities. A rebuilt catalog may assign a
     * new playset ID; completion pins its private name and ordered content.
     * Dispatch still requires the old exact ID/model on the HWND thread. */
    if(!guard)a->id=0;
    if(
       !CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) ||
       !CryptHashData(hash,(BYTE *)a,sizeof(*a),0) ||
       (guard && !CryptHashData(hash,(BYTE *)&state,sizeof(state),0)))goto done;
    ok=CryptGetHashParam(hash,HP_HASHVAL,out,&length,0) && length==32;
done:
    if(!ok)SecureZeroMemory(out,32);
    if(a){SecureZeroMemory(a,sizeof(*a));HeapFree(GetProcessHeap(),0,a);}
    if(b){SecureZeroMemory(b,sizeof(*b));HeapFree(GetProcessHeap(),0,b);}
    if(hash)CryptDestroyHash(hash);if(provider)CryptReleaseContext(provider,0);return ok;
}
static BOOL dap_confirm_live(BOOL armed,DWORD at,DWORD now,LONG generation,LONG current,
                            const unsigned char expected[32],const unsigned char fresh[32]) {
    return armed && now-at<15000u && generation==current && !memcmp(expected,fresh,32);
}
