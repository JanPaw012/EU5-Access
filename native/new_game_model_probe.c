/* Exact-build, one-pass MainView state metadata. No text/account payloads,
 * native methods, settings writes, input, launch or memory scan. */
#define NEW_GAME_PROBE_TREE_ONLY
#include "new_game_probe.c"

typedef struct NgProbeMain {
    uintptr_t panel,data,record,array,model,owner,manager;
    uint32_t type;
    int32_t records;
    unsigned char showing;
} NgProbeMain;
static BOOL ng_probe_main(const Menu *menu,NgProbeMain *out) {
    NgProbeMain s={0};s.panel=menu->found.panel.address;
    if(!s.panel || !read_exact(target_base+0x84179B8u,&s.type,4) || !s.type || s.type>65535u ||
       !read_exact(s.panel+0xE8,&s.data,8) || !load_probe_pointer(s.data) ||
       !ach_vector(s.data+0x90,32,64,&s.array,&s.records)) return FALSE;
    for(int32_t i=0;i<s.records;++i) {
        uintptr_t record=s.array+(uintptr_t)i*64u,value=0;uint32_t type=0;unsigned char tag=0,final=0;
        if(!read_exact(record+0x38,&type,4)) return FALSE;
        if(type!=s.type) continue;
        if(s.record || !read_exact(record,&value,8) || !load_probe_pointer(value) ||
           !read_exact(record+0x30,&tag,1) || tag!=1 ||
           !read_exact(record+0x3C,&final,1) || final!=1) return FALSE;
        s.record=record;s.model=value;
    }
    if(!s.record || !ach_vt(s.model,0x6328AA8u) || !ach_vt(s.model+0x10,0x6329508u) ||
       !read_exact(s.model+0x28,&s.owner,8) || s.owner!=s.panel ||
       !ach_pdx_equals(s.model+0x40,"mainmenu_panel") ||
       !read_exact(s.model+0x60,&s.manager,8) || !load_probe_pointer(s.manager) ||
       !read_exact(s.model+0x121,&s.showing,1) || s.showing>1) return FALSE;
    *out=s;return TRUE;
}
#ifndef NEW_GAME_MODEL_PROBE_TREE_ONLY
int main(int argc,char **argv) {
    ULONGLONG parsed_pid=0,expected=0;int result=1;
    if(argc!=3 || !load_probe_number(argv[1],UINT32_MAX,&parsed_pid) ||
       !load_probe_number(argv[2],UINT64_MAX,&expected)) return 1;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)parsed_pid);
    if(!target_handle) return 2;
    if(!load_probe_same_process(expected)) {result=2;goto done;}
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)parsed_pid);
    if(snap==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL ok=Module32FirstW(snap,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    if(ok) {target_base=(uintptr_t)module.modBaseAddr;load_probe_image_size=module.modBaseSize;}
    CloseHandle(snap);if(!ok || !exact_game_hash()) {result=4;goto done;}
    Menu menu={0};uintptr_t login=0;unsigned logins=0;NgProbeMain first={0},again={0};
    if(!login_state_roots(&menu,&login,&logins) || menu.found.panels!=1 ||
       !ng_probe_main(&menu,&first) || !ng_probe_main(&menu,&again) || memcmp(&first,&again,sizeof(first))) {result=5;goto done;}
    BOOL stable=gui_roots_match_found(&menu.found) && load_probe_same_process(expected);
    printf("NEW_GAME_MAIN pid=%llu creation=%llu panel=%llx data=%llx records=%d record=%llx model=%llx type=%u owner=%llx manager=%llx showing=%u exact_exe=1 stable=%d native_calls=0 payloads_read=0\n",
        parsed_pid,expected,(unsigned long long)first.panel,(unsigned long long)first.data,first.records,
        (unsigned long long)first.record,(unsigned long long)first.model,first.type,(unsigned long long)first.owner,
        (unsigned long long)first.manager,first.showing,stable);
    result=stable?0:6;
done:CloseHandle(target_handle);target_handle=NULL;return result;
}
#endif
