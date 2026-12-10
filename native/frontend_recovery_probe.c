/* One bounded, read-only frontend recovery measurement. Mandatory PID and
 * creation time, exact EXE hash, two complete stable snapshots. No game calls,
 * input, hooks, writes, heap scan, arbitrary names or exported text payloads.
 * Inactive root slots are never dereferenced, even if they retain a pointer. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
static HANDLE target_handle;
static uintptr_t target_base;
static SIZE_T recovery_image_size;
static DWORD recovery_target_path(HMODULE module,WCHAR *path,DWORD capacity) {
    DWORD size=capacity;(void)module;
    return QueryFullProcessImageNameW(target_handle,0,path,&size)?size:0;
}
#define GetCurrentProcess() target_handle
#define GetModuleHandleW(x) ((HMODULE)target_base)
#define GetModuleFileNameW(m,p,c) recovery_target_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(target_handle,a,b,c)
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"

#define RECOVERY_NODE_LIMIT 1024u
enum {FR_OTHER,FR_ROOT,FR_TOOLS,FR_LAYER,FR_WINDOWS,FR_TOOLTIP,FR_PANEL,
      FR_LOAD,FR_LOAD_INNER,FR_SETTINGS,FR_SETTINGS_INNER,FR_ACHIEVEMENTS};
typedef struct RecoveryNode {
    uintptr_t address,root,vtable,parent,context,children;
    uint32_t flags,capacity,count;
    unsigned slot,depth,role;
} RecoveryNode;
typedef struct RecoverySnapshot {
    unsigned char table[GUI_ROOT_SLOTS*16u];
    uintptr_t contexts[GUI_ROOT_SLOTS],roots[GUI_ROOT_SLOTS];
    RecoveryNode node[RECOVERY_NODE_LIMIT];
    unsigned occupied,nodes;
    BOOL discovered,matched,resolved,built,load_checked,matched_after;
    unsigned tools,panels,settings,achievements_candidates,achievements,menu_count;
    Context menu_state;
    uintptr_t panel,settings_window,load_view;
} RecoverySnapshot;
static unsigned recovery_stage;

static uintptr_t recovery_rva(uintptr_t value) {
    return value>=target_base && value-target_base<recovery_image_size?value-target_base:0;
}
static unsigned recovery_role(uintptr_t widget) {
    static const char *names[]={NULL,"_root_","_tools_dialog_","_layer_",
        "windows_layer","_tooltip_root_","mainmenu_panel","mainmenu_load",
        "mainmenu_load_window","jomini_settings_window","settings","achievements_window"};
    for(unsigned i=1;i<sizeof(names)/sizeof(names[0]);++i)
        if(object_name_is(widget,names[i]))return i;
    return FR_OTHER;
}
static const char *recovery_role_label(unsigned role) {
    static const char *labels[]={"other","root","tools","layer","windows_layer",
        "tooltip_root","mainmenu_panel","mainmenu_load","mainmenu_load_window",
        "settings_window","settings","achievements_window"};
    return role<sizeof(labels)/sizeof(labels[0])?labels[role]:"other";
}
static BOOL recovery_node(RecoverySnapshot *snapshot,uintptr_t widget,uintptr_t root,
                          uintptr_t parent,uintptr_t context,unsigned slot,unsigned depth) {
    if(snapshot->nodes>=RECOVERY_NODE_LIMIT)return FALSE;
    for(unsigned i=0;i<snapshot->nodes;++i)
        if(snapshot->node[i].address==widget)return FALSE;
    RecoveryNode n={0};n.address=widget;n.root=root;n.slot=slot;n.depth=depth;
    if(widget<0x10000u || widget>0x00007FFFFFFFFFFFULL ||
       !read_exact(widget,&n.vtable,8) || !recovery_rva(n.vtable) ||
       !read_exact(widget+0xF0,&n.parent,8) || n.parent!=parent ||
       !read_exact(widget+0xE0,&n.context,8) || n.context!=context ||
       !read_exact(widget+0xD8,&n.flags,4) ||
       !read_exact(widget+0xF8,&n.children,8) ||
       !read_exact(widget+0x100,&n.capacity,4) ||
       !read_exact(widget+0x104,&n.count,4) || n.count>256u || n.capacity<n.count ||
       n.capacity>4096u || (n.count && (n.children<0x10000u ||
       n.children>0x00007FFFFFFFFFFFULL-(uintptr_t)n.count*8u)))return FALSE;
    n.role=recovery_role(widget);
    snapshot->node[snapshot->nodes++]=n;return TRUE;
}
static BOOL recovery_snapshot(RecoverySnapshot *snapshot) {
    unsigned char repeat[GUI_ROOT_SLOTS*16u];
    ZeroMemory(snapshot,sizeof(*snapshot));recovery_stage=10;
    if(!read_exact(target_base+GUI_ROOT_TABLE_RVA,snapshot->table,sizeof(snapshot->table)))return FALSE;
    /* Parse every occupancy flag before following any context. Strict padding
     * and ignored inactive pointers are the production slot contract. */
    for(unsigned slot=0;slot<GUI_ROOT_SLOTS;++slot) {
        uintptr_t context=0;
        if(!gui_root_slot_context(snapshot->table+slot*16u,&context))return FALSE;
        snapshot->contexts[slot]=context;if(context)++snapshot->occupied;
    }
    recovery_stage=20;
    for(unsigned slot=0;slot<GUI_ROOT_SLOTS;++slot) {
        uintptr_t context=snapshot->contexts[slot],root=0,children[256];uint32_t count=0;
        if(!context)continue;
        if(!read_exact(context+0xD8,&root,8) ||
           !recovery_node(snapshot,root,root,0,context,slot,0))return FALSE;
        RecoveryNode *root_node=&snapshot->node[snapshot->nodes-1u];
        if(root_node->vtable!=target_base+WIDGET_VTABLE_RVA || root_node->role!=FR_ROOT ||
           !gui_tree_children(root,children,&count) || count!=root_node->count)return FALSE;
        snapshot->roots[slot]=root;
        for(unsigned j=0;j<slot;++j)
            if(snapshot->contexts[j]==context || snapshot->roots[j]==root)return FALSE;
        recovery_stage=30;
        for(unsigned i=0;i<count;++i) {
            uintptr_t widget=children[i];
            if(!recovery_node(snapshot,widget,root,root,context,slot,1))return FALSE;
            RecoveryNode *n=&snapshot->node[snapshot->nodes-1u];
            if(n->role==FR_LAYER || n->role==FR_WINDOWS) {
                uintptr_t nested[256];uint32_t nested_count=0;
                if(!gui_tree_children(widget,nested,&nested_count) || nested_count!=n->count)return FALSE;
                for(unsigned k=0;k<nested_count;++k)
                    if(!recovery_node(snapshot,nested[k],root,widget,context,slot,2))return FALSE;
            }
        }
        uintptr_t again=0,children_again[256];uint32_t count_again=0;
        if(!read_exact(context+0xD8,&again,8) || again!=root ||
           !gui_tree_children(root,children_again,&count_again) || count_again!=count ||
           memcmp(children,children_again,count*sizeof(children[0])))return FALSE;
    }
    recovery_stage=40;
    Found found={0};Menu menu={0};WCHAR labels[MENU_COUNT][64]={{0}};
    snapshot->discovered=discover_gui_from_roots(&found,NULL);
    if(snapshot->discovered) {
        snapshot->matched=gui_roots_match_found(&found);
        snapshot->tools=found.tool_dialog_count;snapshot->panels=found.panels;
        snapshot->settings=found.settings_windows;
        snapshot->achievements_candidates=found.achievements_candidate_count;
        snapshot->settings_window=found.settings.address;
        menu.found=found;menu.root_snapshot=TRUE;
        snapshot->load_checked=ld_find_view_checked(&menu,&snapshot->load_view);
        snapshot->resolved=resolve_achievements_window(&menu.found);
        snapshot->achievements=menu.found.achievements_windows;
        snapshot->built=snapshot->resolved && build_menu_from_found(&menu);
        if(snapshot->built) {
            snapshot->menu_state=read_menu(&menu,labels);
            snapshot->menu_count=menu.count;snapshot->panel=menu.panel;
        }
        snapshot->matched_after=gui_roots_match_found(&menu.found);
    }
    SecureZeroMemory(labels,sizeof(labels));SecureZeroMemory(&menu,sizeof(menu));
    SecureZeroMemory(&found,sizeof(found));recovery_stage=50;
    return read_exact(target_base+GUI_ROOT_TABLE_RVA,repeat,sizeof(repeat)) &&
           !memcmp(snapshot->table,repeat,sizeof(repeat)) &&
           WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
}
int main(int argc,char **argv) {
    if(argc!=3){fprintf(stderr,"Usage: FrontendRecoveryProbe PID creation\n");return 1;}
    char *end=NULL;errno=0;unsigned long long parsed_pid=strtoull(argv[1],&end,10);
    if(errno || !parsed_pid || parsed_pid>MAXDWORD || *end || argv[1][0]=='-')return 1;
    errno=0;unsigned long long expected=strtoull(argv[2],&end,10);
    if(errno || !expected || *end || argv[2][0]=='-')return 1;
    DWORD pid=(DWORD)parsed_pid;int result=2;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    if(!target_handle)return result;
    FILETIME created,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected)goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    if(modules==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL module_ok=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(modules);if(!module_ok)goto done;
    target_base=(uintptr_t)module.modBaseAddr;recovery_image_size=module.modBaseSize;
    if(!exact_game_hash()){result=3;goto done;}
    RecoverySnapshot *samples=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*samples));
    if(!samples){result=4;goto done;}
    BOOL first=recovery_snapshot(&samples[0]);unsigned first_stage=recovery_stage;
    BOOL second=first && recovery_snapshot(&samples[1]);unsigned second_stage=recovery_stage;
    BOOL stable=first && second && !memcmp(&samples[0],&samples[1],sizeof(samples[0])) &&
                WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("RECOVERY_PROOF pid=%lu creation=%llu exact_exe=1 first=%d second=%d stable=%d first_stage=%u second_stage=%u occupied=%u native_calls=0 heap_scan=0 payloads_exported=0 unknown_names_exported=0\n",
        (unsigned long)pid,expected,first,second,stable,first_stage,second_stage,samples[0].occupied);
    if(stable) {
        const RecoverySnapshot *s=&samples[0];
        for(unsigned slot=0;slot<GUI_ROOT_SLOTS;++slot)
            printf("RECOVERY_SLOT slot=%u occupied=%u context=%llx root=%llx inactive_pointer_ignored=%u\n",
                slot,s->table[slot*16u+8u],(unsigned long long)s->contexts[slot],
                (unsigned long long)s->roots[slot],s->contexts[slot]?0u:1u);
        for(unsigned i=0;i<s->nodes;++i) {
            const RecoveryNode *n=&s->node[i];
            printf("RECOVERY_NODE slot=%u depth=%u role=%s at=%llx root=%llx vt_rva=%llx parent=%llx context=%llx flags=%x child_capacity=%u child_count=%u reciprocal=1\n",
                n->slot,n->depth,recovery_role_label(n->role),(unsigned long long)n->address,
                (unsigned long long)n->root,(unsigned long long)recovery_rva(n->vtable),
                (unsigned long long)n->parent,(unsigned long long)n->context,
                n->flags&0xFFFFFu,n->capacity,n->count);
        }
        printf("RECOVERY_PRODUCTION discovered=%d root_match=%d root_match_after=%d tools=%u panels=%u settings=%u achievements_candidates=%u achievements_resolved=%u resolve_ok=%d menu_built=%d menu_state=%u menu_count=%u panel=%llx settings_window=%llx load_checked=%d load_view=%llx nodes=%u native_calls=0 labels_exported=0\n",
            s->discovered,s->matched,s->matched_after,s->tools,s->panels,s->settings,
            s->achievements_candidates,s->achievements,s->resolved,s->built,(unsigned)s->menu_state,
            s->menu_count,(unsigned long long)s->panel,(unsigned long long)s->settings_window,
            s->load_checked,(unsigned long long)s->load_view,s->nodes);
    }
    printf("RECOVERY_RESULT bounded_snapshot_complete=%d actual_occupied=%u production_discovery=%d production_root_match=%d production_menu_built=%d production_menu_state=%u production_load_checked=%d native_calls=0\n",
        stable,samples[0].occupied,stable && samples[0].discovered,
        stable && samples[0].matched_after,stable && samples[0].built,
        (unsigned)(stable?samples[0].menu_state:CONTEXT_LOST),stable && samples[0].load_checked);
    SecureZeroMemory(samples,2u*sizeof(*samples));HeapFree(GetProcessHeap(),0,samples);
    result=stable?0:5;
done:
    CloseHandle(target_handle);target_handle=NULL;return result;
}
