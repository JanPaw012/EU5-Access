/* Production welcome readers and bindings only, no callback or input.
 * Prints metadata and public text lengths, never arbitrary/account payload. */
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
    BOOL roots=login_state_roots(&menu,&login,&logins),built=roots && build_menu_from_found(&menu);
    printf("NG_PRODUCTION pid=%lu creation=%llu exact_exe=1 roots=%d menu_built=%d native_calls=0 payloads_logged=0\n",pid,expected,roots,built);
    if(!built) return 5;
    uintptr_t window=0;NewGameModel current={0};BOOL found=ng_find_checked(&menu,&window,&current);
    NewGameDocument document={0};BOOL loaded=found && current.showing && ng_document_load(&menu,window,&document);
    printf("NG_GRAPH found=%d window=%llx showing=%u model=%llx loaded=%d count=%u skip=%u\n",found,
        (unsigned long long)window,current.showing,(unsigned long long)current.address,loaded,document.count,current.skip);
    if(found && !loaded) {
        uintptr_t c=0,r=0,p=0;NewGameLayout d={0};NewGameModel m={0};
        BOOL panel=ng_panel(&menu,&p,&c,&r),alpha=ng_alpha(window,TRUE),empty=tool_dialogs_empty(&menu.found);
        d.panel=p;d.window=window;d.context=c;d.root=r;
        uintptr_t vbox=ach_child(window,0,1,0x630FE00u),header=ach_child(vbox,0,2,TESTER_ROW_VTABLE_RVA),
            bodybox=ach_child(vbox,1,2,0x630FE00u),controls=ach_child(bodybox,1,2,0x630FE00u),
            routes=ach_child(controls,0,2,TESTER_ROW_VTABLE_RVA),footer=ach_child(controls,1,2,TESTER_ROW_VTABLE_RVA);
        d.title=ach_child(header,2,3,TEXT_VTABLE_RVA);d.body=ach_child(bodybox,0,2,TEXT_VTABLE_RVA);
        d.button[0]=ach_child(routes,0,2,BUTTON_VTABLE_RVA);d.button[1]=ach_child(routes,1,2,BUTTON_VTABLE_RVA);
        d.button[2]=ach_child(footer,0,3,BUTTON_VTABLE_RVA);d.button[3]=ach_child(footer,2,3,BUTTON_VTABLE_RVA);
        d.caption[2]=ach_child(footer,1,3,TEXT_VTABLE_RVA);
        printf("NG_DIAG panel=%d alpha=%d empty=%d window_flags=%d model=%d path=%d title=%d body=%d chain_window=%d chain_title=%d chain_body=%d\n",
            panel,alpha,empty,ld_flags(window,0x4000u),ng_model(&d,&m),vbox&&header&&bodybox&&controls&&routes&&footer,
            d.title!=0,d.body!=0,credits_parent_chain(window,c,r,TRUE),credits_parent_chain(d.title,c,r,TRUE),credits_parent_chain(d.body,c,r,TRUE));
        for(unsigned i=0;i<4;++i) {
            if(i!=2) d.caption[i]=ach_child(d.button[i],0,1,TEXT_VTABLE_RVA);
            printf("NG_DIAG_CONTROL kind=%u button=%d caption=%d flags=%d button_chain=%d caption_chain=%d\n",
                i,d.button[i]!=0,d.caption[i]!=0,ld_flags(d.button[i],i==2?0:0x4000u),
                credits_parent_chain(d.button[i],c,r,TRUE),credits_parent_chain(d.caption[i],c,r,TRUE));
        }
    }
    BOOL all=loaded;
    for(unsigned i=0;i<4;++i) {
        NgButtonBinding binding={0};BOOL bound=loaded && ng_button_binding_sample(&document.layout,&document.model,i,&binding) &&
            ng_button_binding(&document.layout,&document.model,i);
        printf("NG_BUTTON kind=%u bound=%d widget=%llx wrapper_rva=%llx resolved=%u depth=%u literal_length=%u\n",i,bound,
            (unsigned long long)binding.button,(unsigned long long)(binding.wrapper?binding.wrapper-target_base:0),
            binding.resolved,binding.depth,binding.literal.length);all=all && bound;
    }
    uintptr_t context=0,root=0,special=0;
    BOOL surface=loaded && native_surface(&menu,window,document.layout.button[NG_CLOSE],window,&context,&root,&special);
    BOOL other=surface && credits_other_contexts(&menu,context);
    printf("NG_SURFACE surface=%d other_contexts=%d context=%llx root=%llx\n",surface,other,
        (unsigned long long)context,(unsigned long long)root);
    BOOL texts=loaded;
    if(loaded) for(unsigned i=0;i<document.count;++i) {
        WCHAR text[MAX_TESTER_SPEECH];BOOL formatted=ng_format(&document,i,text);
        printf("NG_ITEM index=%u kind=%u formatted=%d speech_length=%zu\n",i,document.item[i].kind,formatted,formatted?wcslen(text):0u);
        texts=texts && formatted;SecureZeroMemory(text,sizeof(text));
    }
    BOOL stable=gui_roots_match_found(&menu.found) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("NG_END stable=%d native_calls=0\n",stable);CloseHandle(target_handle);target_handle=NULL;
    SecureZeroMemory(&document,sizeof(document));
    return all && surface && other && texts && stable?0:6;
}
