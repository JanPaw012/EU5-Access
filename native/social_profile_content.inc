#ifndef EU5ACCESS_SOCIAL_PROFILE_CONTENT
#define EU5ACCESS_SOCIAL_PROFILE_CONTENT
/* The measured CreateSocialProfileWindow only. Model and snapshot reads do
 * not touch the private name payload. That payload belongs exclusively to
 * the private speech/editor/digest path, never to diagnostic reports.
 * Identity/layout: PID22360; typed context and SDK states: targeted Ghidra. */
/* wingdi.h uses SP_ERROR for the obsolete printer escape return value.
 * This translation unit does not use printer escapes. */
#ifdef SP_ERROR
#undef SP_ERROR
#endif
enum { SP_NAME,SP_INFO,SP_ERROR,SP_CREATE,SP_CANCEL,SP_COUNT };
typedef struct SocialProfileLayout {
    uintptr_t window,inner,context,root,title,description,name_label,edit,error,error_parent;
    uintptr_t button[2],caption[2]; /* create/cancel */
} SocialProfileLayout;
typedef struct SocialProfileModel {
    uintptr_t address,window,data,records,record,backend,api;
    uint32_t type,creating,phase;
    int32_t error_code,record_count,record_capacity;
    unsigned char requested;
} SocialProfileModel;
static const WCHAR sp_title[]=L"Utwórz profil społecznościowy";
static const WCHAR sp_description[]=L"Aby korzystać z usług społecznościowych, musisz utworzyć profil społecznościowy. Wybierz dla niego nazwę.";

static BOOL sp_active_window(const Menu *menu,uintptr_t window,BOOL active) {
    uintptr_t ctx,root,layer,parent,pointer,children[256]; uint32_t flags,inner_flags,count;
    if(!menu || !menu->root_snapshot || !gui_roots_match_found(&menu->found) || !tool_dialogs_empty(&menu->found) ||
       !ach_vt(window,WINDOW_VTABLE_RVA) || !object_name_is(window,"create_social_profile_window") ||
       !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=(active?0x6000u:0x6018u) ||
       !read_exact(window+0xE0,&ctx,8) || !ctx || !read_exact(ctx+0xD8,&root,8) ||
       !read_exact(window+0xF0,&layer,8) || !ach_vt(layer,WIDGET_VTABLE_RVA) || !object_name_is(layer,"windows_layer") ||
       !read_exact(layer+0xF0,&parent,8) || parent!=root || !object_name_is(root,"_root_") ||
       !linked_child(root,layer) || !linked_child(layer,window) ||
       !gui_tree_children(window,children,&count) || count!=1 || !ach_vt(children[0],WINDOW_VTABLE_RVA) ||
       !object_name_is(children[0],"create_social_profile_window_inner") ||
       !read_exact(children[0]+0xD8,&inner_flags,4) || (inner_flags&0xFFFFFu)!=(active?0x24000u:0x24008u) ||
       !read_exact(ctx+0x110,&pointer,8) || (active?pointer!=window:pointer==window)) return FALSE;
    unsigned roots=0;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) if(menu->found.tool_dialogs[i].parent==root) ++roots;
    return roots==1 && (!active || credits_parent_chain(window,ctx,root,TRUE));
}
static uintptr_t sp_find_window(const Menu *menu) {
    uintptr_t result=0;
    if(!menu || !menu->root_snapshot || !gui_roots_match_found(&menu->found)) return 0;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) {
        uintptr_t ctx,at;
        if(!read_exact(menu->found.tool_dialogs[i].parent+0xE0,&ctx,8) || !read_exact(ctx+0x110,&at,8)) return 0;
        if(at && object_name_is(at,"create_social_profile_window")) { if(result) return 0; result=at; }
    }
    return result;
}
static BOOL sp_model_sample(const SocialProfileLayout *layout,uint32_t registered,SocialProfileModel *out) {
    uintptr_t data,array,again,backend,api;
    int32_t count,repeat; SocialProfileModel m={0}; BOOL ok=FALSE;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!layout || registered!=1464 || !read_exact(layout->window+0xE8,&data,8) || !data ||
       !read_exact(data+0x98,&m.record_capacity,4) || m.record_capacity<0 || m.record_capacity>4096 ||
       !ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t slot=array+(uintptr_t)i*64,at,owner; uint32_t type; unsigned char tag;
        if(!read_exact(slot+0x38,&type,4)) goto done;
        if(type!=registered) continue;
        if(m.address || !read_exact(slot,&at,8) || !ach_vt(at,0x650DEE8u) ||
           !read_exact(slot+0x30,&tag,1) || tag!=1 || !ach_vt(at+0x10,0x650D5C0u) ||
           !read_exact(at+0x28,&owner,8) || owner!=layout->window ||
           !ach_pdx_equals(at+0x40,"create_social_profile_window")) goto done;
        m.address=at; m.record=slot;
    }
    m.window=layout->window; m.data=data; m.records=array; m.type=registered; m.record_count=count;
    if(m.record_capacity<count) goto done;
    /* F10 stores an allocated API pointer; the API is not embedded here.
     * Factory2B96E70 -> 2BA2770 and mov rbx,[rax+F10] at2B96D64 agree
     * with the measured model+70 pointer. Repeat both links below. */
    if(!m.address || !lg_backend(&backend) || backend>UINTPTR_MAX-0xF2Cu ||
       !read_exact(backend+0xF10,&api,8) || !api || api>UINTPTR_MAX-0x40u ||
       !read_exact(m.address+0x70,&again,8) || again!=api ||
       !read_exact(api+0x38,&m.creating,4) || m.creating>7 || !read_exact(api+0x3C,&m.error_code,4) ||
       !read_exact(m.address+0x78,&m.requested,1) || m.requested>1 ||
       !read_exact(backend+0xF28,&m.phase,4) || m.phase!=4) goto done;
    m.backend=backend; m.api=api;
    uintptr_t at,owner; uint32_t type,creating,phase; int32_t error; unsigned char tag,requested;
    int32_t capacity;
    if(!read_exact(layout->window+0xE8,&again,8) || again!=data ||
       !ach_vector(data+0x90,32,64,&again,&repeat) || again!=array || repeat!=count ||
       !read_exact(data+0x98,&capacity,4) || capacity!=m.record_capacity ||
       !read_exact(m.record,&at,8) || at!=m.address || !read_exact(m.record+0x30,&tag,1) || tag!=1 ||
       !read_exact(m.record+0x38,&type,4) || type!=registered || !ach_vt(m.address,0x650DEE8u) ||
       !ach_vt(m.address+0x10,0x650D5C0u) || !read_exact(m.address+0x28,&owner,8) || owner!=layout->window ||
       !lg_backend(&again) || again!=backend || !read_exact(backend+0xF10,&again,8) || again!=api ||
       !read_exact(m.address+0x70,&again,8) || again!=api ||
       !read_exact(api+0x38,&creating,4) || creating!=m.creating || !read_exact(api+0x3C,&error,4) || error!=m.error_code ||
       !read_exact(m.address+0x78,&requested,1) || requested!=m.requested ||
       !read_exact(backend+0xF28,&phase,4) || phase!=m.phase) goto done;
    *out=m; ok=TRUE;
done:
    SecureZeroMemory(&m,sizeof(m)); return ok;
}
static BOOL sp_model_at(const SocialProfileLayout *layout,uint32_t registered,SocialProfileModel *out) {
    SocialProfileModel first={0},second={0}; BOOL ok=FALSE;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(sp_model_sample(layout,registered,&first) && sp_model_sample(layout,registered,&second) &&
       !memcmp(&first,&second,sizeof(first))) { *out=first; ok=TRUE; }
    SecureZeroMemory(&first,sizeof(first)); SecureZeroMemory(&second,sizeof(second)); return ok;
}
static BOOL sp_model(const SocialProfileLayout *layout,SocialProfileModel *out) {
    uint32_t type,repeat;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8443E00u,&type,4) && sp_model_at(layout,type,out) &&
       read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8443E00u,&repeat,4) && repeat==type) return TRUE;
    ZeroMemory(out,sizeof(*out)); return FALSE;
}
static BOOL sp_current(const SocialProfileModel *model,SocialProfileModel *out) {
    SocialProfileLayout l={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!model) return FALSE;
    l.window=model->window;
    if(sp_model(&l,out) && out->type==model->type && out->address==model->address && out->data==model->data &&
       out->record==model->record && out->records==model->records && out->backend==model->backend && out->api==model->api) return TRUE;
    ZeroMemory(out,sizeof(*out)); return FALSE;
}
static BOOL sp_profile_state(const SocialProfileModel *model,uint32_t *phase,int32_t *error) {
    SocialProfileModel current;
    if(!phase || !error || !sp_current(model,&current)) return FALSE;
    *phase=current.creating; *error=current.error_code; return TRUE;
}
static BOOL sp_busy(const SocialProfileModel *model) {
    SocialProfileModel current;
    return !sp_current(model,&current) || current.requested || current.creating==1 || current.creating==2 || current.creating==3;
}
/* This is the model's editable name, not an SDK/account value. */
static BOOL sp_name(const SocialProfileModel *model,WCHAR *out,unsigned capacity) {
    if(!out || capacity<2) return FALSE;
    out[0]=0;
    if(model && model->address && ca_text(model->address+0x58,out,capacity,TRUE)) return TRUE;
    out[0]=0; return FALSE;
}
static BOOL sp_submit_ready(const SocialProfileModel *model) {
    SocialProfileModel current; WCHAR name[256]={0}; BOOL ok=FALSE;
    if(sp_current(model,&current) && !memcmp(model,&current,sizeof(current)) && !current.requested &&
       current.creating!=1 && current.creating!=2 && current.creating!=3 && sp_name(&current,name,256) && *name) ok=TRUE;
    SecureZeroMemory(name,sizeof(name)); SecureZeroMemory(&current,sizeof(current)); return ok;
}
static BOOL sp_digest(const SocialProfileModel *model,unsigned char out[32]) {
    HCRYPTPROV provider=0; HCRYPTHASH hash=0; WCHAR name[256]={0}; DWORD length=32; BOOL ok=FALSE;
    if(!out) return FALSE;
    SecureZeroMemory(out,32);
    if(!sp_name(model,name,256) || !CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) ||
       !CryptHashData(hash,(BYTE *)name,(DWORD)((wcslen(name)+1)*sizeof(WCHAR)),0)) goto done;
    ok=CryptGetHashParam(hash,HP_HASHVAL,out,&length,0) && length==32;
done:
    if(!ok) SecureZeroMemory(out,32);
    SecureZeroMemory(name,sizeof(name)); if(hash) CryptDestroyHash(hash); if(provider) CryptReleaseContext(provider,0); return ok;
}
static BOOL sp_layout(const Menu *menu,uintptr_t window,SocialProfileLayout *out) {
    SocialProfileLayout l={0}; uintptr_t content,at,normal,entry,row; WCHAR text[4096]={0}; BOOL ok=FALSE;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!sp_active_window(menu,window,TRUE) || !read_exact(window+0xE0,&l.context,8) ||
       !read_exact(l.context+0xD8,&l.root,8)) goto done;
    l.window=window; l.inner=ach_child(window,0,1,WINDOW_VTABLE_RVA);
    content=ach_child(l.inner,0,2,0x630FE00u);
    at=ach_child(content,0,2,0x6315CE8u); at=ach_child(at,0,1,0x630FE00u);
    at=ach_child(at,0,1,0x6315CE8u); at=ach_child(at,0,1,0x630F7E0u); l.title=ach_child(at,0,1,TEXT_VTABLE_RVA);
    at=ach_child(content,1,2,0x630F7E0u); at=ach_child(at,0,1,0x6315CE8u);
    normal=ach_child(at,0,1,0x630FE00u);
    if(!normal || !credits_parent_chain(normal,l.context,l.root,TRUE)) goto done;
    l.description=ach_child(normal,0,5,TEXT_VTABLE_RVA);
    entry=ach_child(normal,1,5,0x630F7E0u);
    at=ach_child(entry,0,2,0x6315CE8u); at=ach_child(at,0,1,0x630F7E0u); l.name_label=ach_child(at,1,2,TEXT_VTABLE_RVA);
    at=ach_child(entry,1,2,0x6315CE8u); at=ach_child(at,0,1,0x630F7E0u); l.edit=ach_child(at,0,1,0x656DE80u);
    l.error_parent=ach_child(normal,2,5,0x6315CE8u); l.error=ach_child(l.error_parent,0,1,TEXT_VTABLE_RVA);
    row=ach_child(normal,4,5,0x630F7E0u);
    l.button[1]=ach_child(row,0,3,BUTTON_VTABLE_RVA); l.caption[1]=ach_child(l.button[1],0,1,TEXT_VTABLE_RVA);
    l.button[0]=ach_child(row,2,3,BUTTON_VTABLE_RVA); l.caption[0]=ach_child(l.button[0],1,2,TEXT_VTABLE_RVA);
    if(!l.edit || !object_name_is(l.edit,"social_editbox") || !l.error ||
       !credits_parent_chain(l.edit,l.context,l.root,TRUE) ||
       !ca_widget_text(l.title,text,4096,FALSE) || wcscmp(text,sp_title) ||
       !ca_widget_text(l.description,text,4096,FALSE) || wcscmp(text,sp_description) ||
       !ca_widget_text(l.name_label,text,4096,FALSE) || wcscmp(text,L"Nazwa użytkownika")) goto done;
    for(unsigned i=0;i<2;++i) if(!l.button[i] || !l.caption[i] || !ca_callback(l.button[i],1) ||
       !ca_widget_text(l.caption[i],text,4096,FALSE) || wcscmp(text,i?L"Anuluj":L"Utwórz profil")) goto done;
    if(!sp_active_window(menu,window,TRUE)) goto done;
    *out=l; ok=TRUE;
done:
    SecureZeroMemory(text,sizeof(text)); return ok;
}
static BOOL sp_error_visible(const SocialProfileLayout *layout,BOOL *visible) {
    uint32_t flags,parent;
    if(!layout || !visible || !read_exact(layout->error+0xD8,&flags,4) ||
       !read_exact(layout->error_parent+0xD8,&parent,4)) return FALSE;
    flags&=0xFFFFFu; parent&=0xFFFFFu;
    if(flags==0x6028u && parent==0x4038u) { *visible=FALSE; return TRUE; }
    if(flags==0x6020u && parent==0x4020u && credits_parent_chain(layout->error,layout->context,layout->root,TRUE)) {
        *visible=TRUE; return TRUE;
    }
    return FALSE;
}
static BOOL sp_snapshot(const Menu *menu,uintptr_t window,SocialProfileLayout *layout,SocialProfileModel *model) {
    SocialProfileLayout l={0},again; SocialProfileModel m={0},repeat; BOOL visible,ok=FALSE;
    if(!layout || !model) return FALSE;
    ZeroMemory(layout,sizeof(*layout)); ZeroMemory(model,sizeof(*model));
    if(sp_layout(menu,window,&l) && sp_model(&l,&m) && sp_error_visible(&l,&visible) &&
       visible==(m.error_code!=0 && m.error_code!=-1) && sp_layout(menu,window,&again) &&
       !memcmp(&l,&again,sizeof(l)) && sp_model(&again,&repeat) && !memcmp(&m,&repeat,sizeof(m))) {
        *layout=l; *model=m; ok=TRUE;
    }
    SecureZeroMemory(&m,sizeof(m)); SecureZeroMemory(&repeat,sizeof(repeat)); return ok;
}
static BOOL sp_format(const SocialProfileLayout *layout,const SocialProfileModel *model,unsigned kind,WCHAR out[MAX_TESTER_SPEECH]) {
    WCHAR value[4096]={0}; uint32_t flags; BOOL ok=FALSE,visible;
    if(!out) return FALSE;
    out[0]=0;
    if(!layout || !model || kind>=SP_COUNT) goto done;
    if(kind==SP_NAME) {
        ok=sp_name(model,value,256);
        if(ok) ok=swprintf(out,MAX_TESTER_SPEECH,L"Nazwa użytkownika. Pole edycyjne, wymagane. %ls. Enter edytuje.",*value?value:L"Puste")>0;
    } else if(kind==SP_INFO) { ok=ca_widget_text(layout->description,out,MAX_TESTER_SPEECH,FALSE); }
    else if(kind==SP_ERROR) {
        ok=sp_error_visible(layout,&visible);
        if(ok && visible) ok=ca_widget_text(layout->error,out,MAX_TESTER_SPEECH,FALSE);
        else if(ok) wcscpy(out,sp_busy(model)?L"Zapisywanie profilu społecznościowego w toku.":L"Brak komunikatu błędu.");
    } else if(kind==SP_CREATE) {
        ok=read_exact(layout->button[0]+0xD8,&flags,4);
        if(ok) ok=swprintf(out,MAX_TESTER_SPEECH,L"Utwórz profil. Przycisk, %ls. Zapisuje nazwę profilu na serwerze; może zmienić nazwę istniejącego profilu. Wymaga potwierdzenia drugim Enterem.",
            (flags&2u) || !sp_submit_ready(model)?L"nieaktywny":L"aktywny")>0;
    } else { wcscpy(out,L"Anuluj. Przycisk."); ok=TRUE; }
done:
    SecureZeroMemory(value,sizeof(value)); if(!ok) out[0]=0; return ok;
}
#endif
