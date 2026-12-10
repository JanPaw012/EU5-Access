/* Bounded metadata-only mainmenu_panel pass for the unnamed New Game
 * welcome window declared by frontend_mainview.gui. Exact EXE/PID creation
 * and existing GUI roots are required. No text/edit/account/save payloads,
 * native calls, input, hooks, heap scan, writes or process launch.
 * The owned Load probe supplies only already-reviewed structural readers.
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
/* Keep diagnostics for this probe distinct while reusing metadata readers.
 * Only the constant format prefix is rewritten, never any printed payload. */
static int new_game_probe_printf(const char *format,...) {
    char rewritten[1024];const char *actual=format;va_list args;int result;
    if(!strncmp(format,"LOAD_",5)) {
        size_t length=strlen(format+5);
        if(length>sizeof(rewritten)-10) return -1;
        memcpy(rewritten,"NEW_GAME_",9);memcpy(rewritten+9,format+5,length+1);actual=rewritten;
    }
    va_start(args,format);result=vprintf(actual,args);va_end(args);return result;
}
#define printf new_game_probe_printf
#define LOAD_GAME_PROBE_TREE_ONLY
#include "load_game_probe.c"
#undef printf

#ifndef NEW_GAME_PROBE_TREE_ONLY
int main(int argc,char **argv) {
    ULONGLONG parsed_pid=0,expected=0;int result=1;
    BOOL recommended=argc==4 && !strcmp(argv[3],"--recommended");
    if((argc!=3 && !recommended) || !load_probe_number(argv[1],UINT32_MAX,&parsed_pid) ||
       !load_probe_number(argv[2],UINT64_MAX,&expected)) {
        fprintf(stderr,"usage: EU5AccessNewGameProbe.exe PID CREATION_TIME; metadata only\n");return 1;
    }
    DWORD pid=(DWORD)parsed_pid;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    if(!target_handle) return 2;
    if(!load_probe_same_process(expected)) {result=2;goto done;}
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    if(snap==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL module_ok=Module32FirstW(snap,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    if(module_ok) {target_base=(uintptr_t)module.modBaseAddr;load_probe_image_size=module.modBaseSize;}
    CloseHandle(snap);
    if(!module_ok || !load_probe_image_size) {result=3;goto done;}
    if(!exact_game_hash()) {result=4;goto done;}
    printf("NEW_GAME_READ_ONLY pid=%lu creation=%llu base=%llx exact_exe=1 native_calls=0 text_payloads=0 account_payloads=0 edit_payloads=0 save_payloads=0 heap_scan=0\n",
        (unsigned long)pid,(unsigned long long)expected,(unsigned long long)target_base);
    Menu menu={0};uintptr_t login=0,root=0,context=0;unsigned logins=0,nodes=0;
    BOOL roots=login_state_roots(&menu,&login,&logins);
    printf("NEW_GAME_ROOTS verified=%d root_count=%u mainmenu_found=%d\n",roots,
        menu.found.tool_dialog_count,menu.found.panels==1);
    if(!roots || menu.found.panels!=1 || !menu.found.panel.address ||
       !object_name_is(menu.found.panel.address,"mainmenu_panel") ||
       !ach_vt(menu.found.panel.address,UBER_WIDGET_VTABLE_RVA)) {result=5;goto done;}
    uintptr_t panel=menu.found.panel.address,parent=0;
    if(recommended) {
        panel=0;
        for(unsigned r=0;r<menu.found.tool_dialog_count;++r) {
            uintptr_t layers[256];uint32_t count=0;
            if(!gui_tree_children(menu.found.tool_dialogs[r].parent,layers,&count)) {result=6;goto done;}
            for(unsigned l=0;l<count;++l) if(object_name_is(layers[l],"_layer_")) {
                uintptr_t views[256];uint32_t n=0;
                if(!gui_tree_children(layers[l],views,&n)) {result=6;goto done;}
                for(unsigned v=0;v<n;++v) if(object_name_is(views[v],"mainmenu_single_player")) {
                    if(panel) {result=6;goto done;}panel=views[v];
                }
            }
        }
        if(!panel || !ach_vt(panel,UBER_WIDGET_VTABLE_RVA)) {result=6;goto done;}
    }
    if(!read_exact(panel+0xF0,&parent,8) || !parent || !linked_child(parent,panel)) {result=6;goto done;}
    printf("NEW_GAME_PANEL panel=%llx parent=%llx static_name=%s welcome_unnamed=%d visibility_not_inferred=1\n",
        (unsigned long long)panel,(unsigned long long)parent,recommended?"mainmenu_single_player":"mainmenu_panel",!recommended);
    if(!load_probe_parents(panel,&root,&context)) {result=7;goto done;}
    if(!load_probe_tree(panel,parent,&nodes)) {result=8;goto done;}
    uintptr_t repeat_parent=0;
    BOOL stable=gui_roots_match_found(&menu.found) && object_name_is(panel,recommended?"mainmenu_single_player":"mainmenu_panel") &&
        ach_vt(panel,UBER_WIDGET_VTABLE_RVA) && read_exact(panel+0xF0,&repeat_parent,8) &&
        repeat_parent==parent && linked_child(parent,panel) && load_probe_same_process(expected);
    printf("NEW_GAME_END roots_stable=%d panel_same=%d parent_same=%d nodes=%u native_calls=0 payloads_read=0 unnamed_window_not_identified=1\n",
        stable,stable,repeat_parent==parent,nodes);
    result=stable?0:9;
done:
    CloseHandle(target_handle);target_handle=NULL;return result;
}
#endif
