/* Fixed GUI metadata and ordinary menu reader after map return. No payload
 * values are exported: only identities, state, counts and success booleans. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
static void mfr_object(const char *role,uintptr_t at,uintptr_t root,unsigned slot) {
    uintptr_t vt=0,parent=0,context=0;uint32_t flags=0,children=0;
    BOOL ok=read_exact(at,&vt,8) && read_exact(at+0xF0,&parent,8) && read_exact(at+0xE0,&context,8) &&
        read_exact(at+0xD8,&flags,4) && read_exact(at+0x104,&children,4);
    printf("FRONTEND_OBJECT slot=%u role=%s read=%d object=%llx root=%llx vt_rva=%llx parent=%llx context=%llx flags=%x children=%u\n",
        slot,role,ok,(unsigned long long)at,(unsigned long long)root,(unsigned long long)(vt?vt-target_base:0),
        (unsigned long long)parent,(unsigned long long)context,flags&0xFFFFFu,children);
}
int main(int argc,char **argv) {
    if(argc!=3)return 1;char *end=NULL;unsigned long pid=strtoul(argv[1],&end,10);if(!pid || *end)return 1;
    ULONGLONG expected=_strtoui64(argv[2],&end,10);if(!expected || *end)return 1;
    int result=2;target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle)return 2;FILETIME c,e,k,u;
    if(!GetProcessTimes(target_handle,&c,&e,&k,&u) || (((ULONGLONG)c.dwHighDateTime<<32)|c.dwLowDateTime)!=expected)goto done;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);if(snap==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);BOOL module=Module32FirstW(snap,&mod) && !_wcsicmp(mod.szModule,L"eu5.exe");CloseHandle(snap);
    if(!module)goto done;target_base=(uintptr_t)mod.modBaseAddr;if(!exact_game_hash()){result=3;goto done;}
    Found found={0},dialogs={0};BOOL roots=discover_gui_from_roots(&found,NULL),tools=discover_gui_dialogs_from_roots(&dialogs);
    Menu menu={0};WCHAR labels[MENU_COUNT][64]={{0}};BOOL resolved=FALSE,built=FALSE;Context state=CONTEXT_LOST;
    if(roots){menu.found=found;resolved=resolve_achievements_window(&menu.found);built=resolved && build_menu_from_found(&menu);
        if(built){menu.root_snapshot=TRUE;state=read_menu(&menu,labels);}}
    printf("FRONTEND_MENU resolved=%d built=%d context=%u menu_count=%u achievements_family=%u root_match=%d native_calls=0 labels_exported=0\n",
        resolved,built,(unsigned)state,menu.count,menu.found.achievements_windows,roots && gui_roots_match_found(&found));
    printf("FRONTEND_PROOF pid=%lu creation=%llu exact_exe=1 frontend=%d roots=%d dialogs=%d panels=%u settings=%u achievements_candidates=%u resolved=%u native_calls=0 private_payloads_exported=0\n",
        pid,expected,ng_frontend_identity(),roots,tools,found.panels,found.settings_windows,found.achievements_candidate_count,found.achievements_windows);
    unsigned char table[256],again[256];
    if(!read_exact(target_base+GUI_ROOT_TABLE_RVA,table,sizeof(table))){result=4;goto done;}
    for(unsigned slot=0;slot<16;++slot){
        uintptr_t context=0,root=0,children[256];uint32_t count=0;memcpy(&context,table+slot*16,8);if(!context)continue;
        if(!read_exact(context+0xD8,&root,8) || !gui_tree_children(root,children,&count)){result=5;goto done;}
        mfr_object("root",root,root,slot);
        for(unsigned i=0;i<count;++i){
            const char *role=object_name_is(children[i],"_layer_")?"layer":object_name_is(children[i],"windows_layer")?"windows_layer":NULL;
            if(!role)continue;mfr_object(role,children[i],root,slot);uintptr_t nodes[256];uint32_t n=0;
            if(!gui_tree_children(children[i],nodes,&n)){result=5;goto done;}
            for(unsigned j=0;j<n;++j){
                const char *name=object_name_is(nodes[j],"mainmenu_panel")?"mainmenu_panel":object_name_is(nodes[j],"jomini_settings_window")?"jomini_settings_window":
                    object_name_is(nodes[j],"achievements_window")?"achievements_window":NULL;
                if(name)mfr_object(name,nodes[j],root,slot);
            }
        }
    }
    BOOL stable=read_exact(target_base+GUI_ROOT_TABLE_RVA,again,sizeof(again)) && !memcmp(table,again,sizeof(table)) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("FRONTEND_END stable=%d no_text_export=1 native_calls=0 heap_scan=0\n",stable);result=stable?0:6;
done:CloseHandle(target_handle);target_handle=NULL;return result;
}
