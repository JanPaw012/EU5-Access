/* Bounded read-only comparison of the current front-end and backend playset.
 * No methods, input, changes, account fields, file payloads or private output.
 * Backend ordered entries: Ghidra ToggleLocalMod / constructor 2B7C540 and
 * BackendSavePlaysets 2F041F0; independent instruction reports, 6 Oct 2026.
 * Compare session IDs only within this same live graph, never across reloads. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"

typedef struct PlaysetVerify {
    DlcModsSnapshot snapshot;
    DapState state;
    uintptr_t playset,backend,backend_playset;
    DapDraft draft; /* Private name and keys, never output or saved. */
    int32_t backend_mod_count,backend_mod_id[DMC_ROWS];
    unsigned char backend_mod_flag[DMC_ROWS];
    int32_t catalog_count,extra_keys,extra_enabled,missing_keys;
    BOOL mod_order,local_members,dlc_states,digest_valid,issues_empty;
    BOOL issues_read;
    BOOL issue70_present,issue80_present;
    unsigned version_warnings,dlc_verification_warnings,missing_mod_warnings;
} PlaysetVerify;

static unsigned verify_phrase_count(const WCHAR *text,const WCHAR *phrase) {
    unsigned n=0;size_t length=wcslen(phrase);
    while((text=wcsstr(text,phrase))!=NULL) {++n;text+=length;}return n;
}

static BOOL verify_sample(const Menu *menu,PlaysetVerify *out,unsigned *stage) {
    DmcDocument d={0};uintptr_t array=0;
    unsigned char digest[32]={0};WCHAR key[256]={0},other[256]={0};
    WCHAR issues[4096]={0};
    PlaysetVerify *v=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*v));
    BOOL ok=FALSE;
    *stage=1;
    if(!v || !dm_snapshot(menu,&v->snapshot) || !dmc_sources(&v->snapshot,&d))goto done;
    *stage=2;
    if(!dap_state(&d,&v->state) || !dap_draft(&d,&v->draft))goto done;
    v->playset=d.playset;v->backend=d.backend;v->backend_playset=d.backend_playset;
    v->digest_valid=dap_digest(&d,FALSE,digest);
    v->issues_empty=ach_pdx_equals(d.playset+0x90,"");
    /* Fixed PL/EN issue phrases from installed interfaces localization.
     * Classify privately; never print names, full issues or tooltip payloads. */
    /* ComposePlaysetIssues 2B7D220 concatenates source fields70/80 into90.
     * When both sources are empty it returns without clearing the aggregate.
     * Inspect the sources, rather than assuming a nonempty aggregate is fresh. */
    v->issue70_present=!ach_pdx_equals(d.playset+0x70,"");
    v->issue80_present=!ach_pdx_equals(d.playset+0x80,"");
    v->issues_read=TRUE;
    for(unsigned source=0;source<2;++source) {
        if(!(source?v->issue80_present:v->issue70_present))continue;
        if(!ach_plain_text(d.playset+(source?0x80u:0x70u),issues,4096)) {v->issues_read=FALSE;break;}
        v->version_warnings+=verify_phrase_count(issues,L"wspiera wersję gry inną od obecnej")+
            verify_phrase_count(issues,L"Wspiera wersję gry inną od obecnej")+
            verify_phrase_count(issues,L"supports a game version different to the current one")+
            verify_phrase_count(issues,L"Supports a game version different to the current one");
        v->dlc_verification_warnings+=verify_phrase_count(issues,L"nie zweryfikowano, DLC nie będzie użyte w grze")+
            verify_phrase_count(issues,L"is not verified, will not be used in game");
        v->missing_mod_warnings+=verify_phrase_count(issues,L"Brakujące mody:")+
            verify_phrase_count(issues,L"Missing mods:");
    }
    *stage=3;
    if(!ach_vector(d.backend_playset+0x40,DMC_ROWS,8,&array,&v->backend_mod_count))goto done;
    v->mod_order=v->backend_mod_count==v->draft.mods;
    v->local_members=TRUE;
    for(int32_t i=0;i<v->backend_mod_count;++i) {
        int32_t id=0;unsigned matches=0;
        if(!read_exact(array+8u*i,&id,4) || id<1 ||
           !read_exact(array+8u*i+4,&v->backend_mod_flag[i],1) || v->backend_mod_flag[i]>3)goto done;
        for(int32_t j=0;j<i;++j)if(v->backend_mod_id[j]==id)goto done;
        v->backend_mod_id[i]=id;
        if(i>=v->draft.mods || v->draft.mod_id[i]!=id)v->mod_order=FALSE;
        for(int32_t j=0;j<d.local_count;++j) {
            int32_t local_id=0;
            if(!read_exact(d.local_array+0x140u*j+0x50,&local_id,4))goto done;
            if(local_id==id)++matches;
        }
        if(matches!=1)v->local_members=FALSE;
    }
    *stage=4;
    v->catalog_count=d.dlc_count;v->dlc_states=TRUE;
    for(int32_t i=0;i<d.dlc_count;++i) {
        uintptr_t entry=0;BOOL checked=FALSE;unsigned matches=0;
        if(!read_exact(d.dlc_array+8u*i,&entry,8) ||
           !ach_plain_text(entry+0x18,key,256) || !*key || !dmc_dlc_checked(&d,entry,&checked))goto done;
        for(int32_t j=0;j<i;++j) {
            uintptr_t previous=0;
            if(!read_exact(d.dlc_array+8u*j,&previous,8) || !ach_plain_text(previous+0x18,other,256))goto done;
            if(!wcscmp(key,other))goto done;
        }
        for(int32_t j=0;j<v->draft.dlcs;++j)if(!wcscmp(key,v->draft.dlc_key[j])) {
            ++matches;
            if(checked!=(BOOL)v->draft.dlc_enabled[j])v->dlc_states=FALSE;
        }
        if(matches>1)goto done;
        if(!matches) {++v->missing_keys;if(checked)v->dlc_states=FALSE;}
    }
    *stage=5;
    for(int32_t i=0;i<v->draft.dlcs;++i) {
        unsigned matches=0;
        for(int32_t j=0;j<d.dlc_count;++j) {
            uintptr_t entry=0;
            if(!read_exact(d.dlc_array+8u*j,&entry,8) || !ach_plain_text(entry+0x18,key,256))goto done;
            if(!wcscmp(key,v->draft.dlc_key[i]))++matches;
        }
        if(!matches) {++v->extra_keys;if(v->draft.dlc_enabled[i])++v->extra_enabled;}
    }
    *stage=6;
    if(!gui_roots_match_found(&menu->found))goto done;
    *out=*v;ok=TRUE;
done:
    SecureZeroMemory(digest,sizeof(digest));SecureZeroMemory(key,sizeof(key));SecureZeroMemory(other,sizeof(other));
    SecureZeroMemory(issues,sizeof(issues));
    SecureZeroMemory(&d,sizeof(d));
    if(v){SecureZeroMemory(v,sizeof(*v));HeapFree(GetProcessHeap(),0,v);}return ok;
}

int main(int argc,char **argv) {
    if(argc!=3)return 1;
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10);ULONGLONG expected=strtoull(argv[2],NULL,10);
    int exit_code=2;HANDLE modules=INVALID_HANDLE_VALUE;FILETIME c,e,k,u;
    PlaysetVerify *a=NULL,*b=NULL;unsigned stage=0;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    if(!target_handle || !GetProcessTimes(target_handle,&c,&e,&k,&u) ||
       (((ULONGLONG)c.dwHighDateTime<<32)|c.dwLowDateTime)!=expected)goto done;
    modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);
    exit_code=3;
    if(modules==INVALID_HANDLE_VALUE || !Module32FirstW(modules,&mod) || _wcsicmp(mod.szModule,L"eu5.exe"))goto done;
    target_base=(uintptr_t)mod.modBaseAddr;
    exit_code=4;if(!exact_game_hash())goto done;
    Menu menu={0};uintptr_t login=0;unsigned logins=0;
    exit_code=5;
    if(!login_state_roots(&menu,&login,&logins) || !resolve_achievements_window(&menu.found) || !build_menu_from_found(&menu))goto done;
    a=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*a));b=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*b));
    exit_code=6;
    if(!a || !b || !verify_sample(&menu,a,&stage) || !verify_sample(&menu,b,&stage))goto done;
    exit_code=7;
    if(memcmp(a,b,sizeof(*a)) || WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !gui_roots_match_found(&menu.found))goto done;
    printf("CURRENT_PLAYSET pid=%lu creation=%llu exact_exe=1 stable=1 open=%d selected=%d active=%d busy=%u changed=%u saved=%u dirty=%u calls=0 payloads_output=0\n",
        (unsigned long)pid,expected,a->snapshot.open,a->draft.id,a->state.active,a->state.busy,a->state.selected_changed,a->state.saved,a->state.dirty);
    printf("CURRENT_CONTENT frontend_mods=%d backend_mods=%d order_matches=%d local_members_unique=%d dlc_catalog=%d backend_dlc_keys=%d dlc_states_match=%d backend_extra_keys=%d backend_extra_enabled=%d catalog_missing_keys=%d digest_valid=%d issues_empty=%d\n",
        a->draft.mods,a->backend_mod_count,a->mod_order,a->local_members,a->catalog_count,a->draft.dlcs,a->dlc_states,
        a->extra_keys,a->extra_enabled,a->missing_keys,a->digest_valid,a->issues_empty);
    printf("CURRENT_ISSUE_CLASSIFICATION read=%d source70_present=%d source80_present=%d version_warnings=%u dlc_verification_warnings=%u missing_mod_labels=%u full_text_output=0\n",
        a->issues_read,a->issue70_present,a->issue80_present,a->version_warnings,a->dlc_verification_warnings,a->missing_mod_warnings);
    exit_code=0;
done:
    if(exit_code)printf("CURRENT_PLAYSET_REFUSED code=%d stage=%u calls=0 payloads_output=0\n",exit_code,stage);
    if(a){SecureZeroMemory(a,sizeof(*a));HeapFree(GetProcessHeap(),0,a);}
    if(b){SecureZeroMemory(b,sizeof(*b));HeapFree(GetProcessHeap(),0,b);}
    if(modules!=INVALID_HANDLE_VALUE)CloseHandle(modules);
    if(target_handle)CloseHandle(target_handle);return exit_code;
}
