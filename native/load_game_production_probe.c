/* Uses production ld_ readers, without actions or private save payloads.
 * Nonempty documents are deliberately not formatted/evaluated by the probe. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"

int main(int argc,char **argv) {
    if(argc!=3) return 1;
    char *end;unsigned long pid=strtoul(argv[1],&end,10);if(!pid || *end) return 1;
    ULONGLONG expected=_strtoui64(argv[2],&end,10);if(!expected || *end) return 1;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle) return 2;
    FILETIME created,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) return 2;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(snap==INVALID_HANDLE_VALUE) return 3;
    MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);
    BOOL matched=Module32FirstW(snap,&mod) && !_wcsicmp(mod.szModule,L"eu5.exe");CloseHandle(snap);
    if(!matched) return 3;target_base=(uintptr_t)mod.modBaseAddr;
    if(!exact_game_hash()) return 4;
    Menu menu={0};uintptr_t login=0;unsigned logins=0;
    BOOL roots=login_state_roots(&menu,&login,&logins);
    BOOL built=roots && build_menu_from_found(&menu);
    printf("LD_PRODUCTION pid=%lu creation=%llu exact_exe=1 roots=%d menu_built=%d native_calls=0 payloads_logged=0\n",pid,expected,roots,built);
    if(!built) return 5;
    uintptr_t view=ld_find_view(&menu);LoadGameLayout layout={0};LoadGameModel model={0};
    BOOL active=view && ld_active_view(&menu,view,TRUE),hidden=view && ld_active_view(&menu,view,FALSE);
    BOOL laid=active && ld_layout(&menu,view,&layout);
    BOOL modeled=laid && ld_model(&layout,&model);
    printf("LD_GRAPH view=%llx active=%d hidden=%d layout=%d model=%d frontend=%llx list=%llx inner=%llx back=%llx groups=%d pending=%u\n",
        (unsigned long long)view,active,hidden,laid,modeled,(unsigned long long)model.address,
        (unsigned long long)model.list,(unsigned long long)layout.inner,(unsigned long long)layout.back,
        model.group_count,model.pending);
    LoadGameBackBinding binding={0};uintptr_t context=0,root=0,special=0;
    BOOL bound=modeled && ld_back_binding_sample(&layout,&model,&binding) && ld_back_binding(&layout,&model);
    BOOL surface=modeled && native_surface(&menu,view,layout.back,layout.inner,&context,&root,&special);
    BOOL other=surface && credits_other_contexts(&menu,context);
    printf("LD_BACK binding=%d depth=%u resolved=%u manager=%llx expression=%llx surface=%d other_contexts=%d game_calls=0\n",
        bound,binding.depth,binding.resolved,(unsigned long long)binding.manager,(unsigned long long)binding.expression,surface,other);
    BOOL loaded=FALSE;unsigned count=0;
    if(modeled && !model.group_count) {
        LoadGameDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));
        if(doc) {loaded=ld_document_load(&menu,view,doc);count=doc->count;SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);}
    }
    printf("LD_DOCUMENT loaded=%d count=%u nonempty_not_evaluated=%d private_payloads_read=0\n",loaded,count,modeled && model.group_count!=0);
    BOOL stable=gui_roots_match_found(&menu.found) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("LD_END stable=%d native_calls=0\n",stable);CloseHandle(target_handle);target_handle=NULL;
    return active && modeled && bound && surface && other && loaded && stable?0:6;
}
