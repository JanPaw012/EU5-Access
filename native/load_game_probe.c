/* One bounded read-only pass over mainmenu_load_window.
 * PID and creation time are mandatory. Exact EXE hash and GUI roots are gated.
 * Never reads caption/edit/account/save payloads, calls a game method, writes,
 * installs a hook, sends input, scans a heap or starts a persistent helper.
 * Structural names below come from frontend_loadview.gui/load_save_menu.gui;
 * unrecognized names are never printed. TEXT contains header length only.
 */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"

#define LOAD_PROBE_NODE_LIMIT 8192u
#define LOAD_PROBE_DEPTH_LIMIT 32u
#define LOAD_PROBE_RECORD_LIMIT 32u
static SIZE_T load_probe_image_size;

typedef struct LoadProbeNode {
    GuiTreeNode node;
    uintptr_t vt,parent,context,data;
    uint32_t flags,children;
    float alpha[2];
    unsigned first_child;
} LoadProbeNode;

static BOOL load_probe_pointer(uintptr_t p) {
    return p>=0x10000u && p<=0x00007FFFFFFFFFFFULL && !(p&7u);
}
static uintptr_t load_probe_rva(uintptr_t p) {
    return p>=target_base && p-target_base<load_probe_image_size?p-target_base:0;
}
static const char *load_probe_name(uintptr_t at) {
    static const char *names[]={"_root_","_layer_","windows_layer","_tooltip_root_",
        "mainmenu_load","load_window_container","back_button","mainmenu_load_window",
        "savegame_grid","savegame_grid_saves","name","date"};
    for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i)
        if(object_name_is(at,names[i])) return names[i];
    return "unknown";
}
static BOOL load_probe_read_node(LoadProbeNode *out) {
    const uintptr_t at=out->node.address;
    return read_exact(at,&out->vt,8) && load_probe_rva(out->vt) &&
        read_exact(at+0xF0,&out->parent,8) &&
        (!out->node.parent || out->parent==out->node.parent) &&
        read_exact(at+0xE0,&out->context,8) &&
        read_exact(at+0xE8,&out->data,8) &&
        read_exact(at+0xD8,&out->flags,4) &&
        read_exact(at+0x110,out->alpha,sizeof(out->alpha));
}

/* Only the PdxString length/tag are read. Inline characters, heap pointer and
 * heap data at TEXT+3C8 are not read, even for names/date of saved games. */
static BOOL load_probe_text_length(uintptr_t widget,unsigned *length) {
    signed char tag=0,again=0; uint32_t n=0,repeat=0;
    *length=0;
    if(!read_exact(widget+0x3C8+15,&tag,1)) return FALSE;
    if(tag>=0) {
        if(tag>15 || !read_exact(widget+0x3C8+15,&again,1) || tag!=again) return FALSE;
        *length=(unsigned)tag; return TRUE;
    }
    if(!read_exact(widget+0x3C8+8,&n,4) || n>1048576u ||
       !read_exact(widget+0x3C8+8,&repeat,4) || n!=repeat ||
       !read_exact(widget+0x3C8+15,&again,1) || tag!=again) return FALSE;
    *length=n; return TRUE;
}

static BOOL load_probe_records(uintptr_t widget,uintptr_t data) {
    uintptr_t array=0,repeat_array=0; int32_t count=0,repeat_count=0;
    if(!data) return TRUE;
    if(!load_probe_pointer(data) ||
       !ach_vector(data+0x90,LOAD_PROBE_RECORD_LIMIT,0x40,&array,&count)) return FALSE;
    printf("LOAD_TYPED_HEADER widget=%llx data=%llx records=%llx count=%d\n",
        (unsigned long long)widget,(unsigned long long)data,(unsigned long long)array,count);
    for(int32_t i=0;i<count;++i) {
        const uintptr_t record=array+(uintptr_t)i*0x40u;
        uintptr_t model=0,getter=0,mvt=0,model_again=0,getter_again=0,mvt_again=0;
        uint32_t type=0,type_again=0; unsigned char tag=0,final=0,tag_again=0,final_again=0;
        if(!read_exact(record,&model,8) || !read_exact(record+0x28,&getter,8) ||
           !read_exact(record+0x30,&tag,1) || !read_exact(record+0x38,&type,4) ||
           !read_exact(record+0x3C,&final,1)) return FALSE;
        /* A direct typed record alone does not prove a polymorphic model.
         * Print a vtable only when its first pointer is within the exact EXE.
         * No getter, owner field or model payload is followed. */
        BOOL model_pointer=tag==1 && load_probe_pointer(model);
        BOOL vt_read=model_pointer && read_exact(model,&mvt,8);
        uintptr_t vt_rva=vt_read?load_probe_rva(mvt):0;
        if(!read_exact(record,&model_again,8) || !read_exact(record+0x28,&getter_again,8) ||
           !read_exact(record+0x30,&tag_again,1) || !read_exact(record+0x38,&type_again,4) ||
           !read_exact(record+0x3C,&final_again,1) || model!=model_again || getter!=getter_again ||
           tag!=tag_again || type!=type_again || final!=final_again ||
           (vt_rva && (!read_exact(model,&mvt_again,8) || mvt!=mvt_again))) return FALSE;
        printf("LOAD_TYPED_RECORD widget=%llx index=%d type=%u tag=%u final=%u model_pointer=%llx direct_pointer=%d vt_rva=%llx vt_in_image=%d getter_rva=%llx getter_code=%d getter_called=0\n",
            (unsigned long long)widget,i,type,tag,final,
            (unsigned long long)(model_pointer?model:0),model_pointer,
            (unsigned long long)vt_rva,vt_rva!=0,(unsigned long long)load_probe_rva(getter),
            load_probe_rva(getter)!=0 && ok_game_code(getter));
    }
    return ach_vector(data+0x90,LOAD_PROBE_RECORD_LIMIT,0x40,&repeat_array,&repeat_count) &&
        array==repeat_array && count==repeat_count;
}

/* Compiled expression metadata only: no arguments/literal payloads, text,
 * model getters, strings or external values are followed. */
static BOOL load_probe_expression(uintptr_t widget,uintptr_t callback,uintptr_t expression) {
    uintptr_t wrapper=0,deps=0,repeat_deps=0; int32_t count=0,repeat_count=0;
    int32_t nested=0,literals=0,args=0,passed=0,kind=0,index=0;
    uint32_t required=0; unsigned char flag=0;
    if(!load_probe_pointer(expression) || !read_exact(expression+0x40,&wrapper,8) ||
       !read_exact(expression+0x0C,&nested,4) || !read_exact(expression+0xAC,&literals,4) ||
       !read_exact(expression+0x24,&args,4) || !read_exact(expression+0x34,&passed,4) ||
       !read_exact(expression+0x38,&kind,4) || !read_exact(expression+0x58,&required,4) ||
       !read_exact(expression+0x5C,&flag,1) || !read_exact(expression+0x64,&index,4) ||
       !ach_vector(expression+0xB8,32,8,&deps,&count) ||
       nested<0 || nested>64 || literals<0 || literals>64 || args<0 || args>64 ||
       passed<0 || passed>64) return FALSE;
    printf("LOAD_EXPRESSION widget=%llx callback=%llx expression=%llx wrapper_rva=%llx wrapper_code=%d nested=%d literals=%d args=%d passed=%d kind=%d required_type=%u flag=%u dependency_index=%d dependencies=%d payloads_read=0\n",
        (unsigned long long)widget,(unsigned long long)callback,(unsigned long long)expression,
        (unsigned long long)load_probe_rva(wrapper),load_probe_rva(wrapper)!=0 && ok_game_code(wrapper),
        nested,literals,args,passed,kind,required,flag,index,count);
    for(int32_t i=0;i<count;++i) {
        uint32_t type=0,again=0;
        if(!read_exact(deps+(uintptr_t)i*8,&type,4) ||
           !read_exact(deps+(uintptr_t)i*8,&again,4) || type!=again) return FALSE;
        printf("LOAD_DEPENDENCY widget=%llx callback=%llx index=%d type=%u selected=%d\n",
            (unsigned long long)widget,(unsigned long long)callback,i,type,i==index);
    }
    uintptr_t again=0;
    return read_exact(expression+0x40,&again,8) && wrapper==again &&
        ach_vector(expression+0xB8,32,8,&repeat_deps,&repeat_count) &&
        deps==repeat_deps && count==repeat_count;
}

static BOOL load_probe_callback(uintptr_t widget,unsigned group,uintptr_t callback) {
    uintptr_t vt=0,again=0,fn=0,owner=0,expression=0;
    if(!load_probe_pointer(callback) || !read_exact(callback,&vt,8)) return FALSE;
    uintptr_t vt_rva=load_probe_rva(vt);
    BOOL compiled=vt==target_base+0x657D1B0u || vt==target_base+0x630B4B0u;
    BOOL fn_read=vt_rva && read_exact(vt+0x10,&fn,8);
    if(compiled && (!read_exact(callback+8,&owner,8) || !read_exact(callback+0x10,&expression,8))) return FALSE;
    if(!read_exact(callback,&again,8) || vt!=again) return FALSE;
    printf("LOAD_CALLBACK widget=%llx group=%x callback=%llx vt_rva=%llx fn_rva=%llx fn_code=%d compiled=%d owner=%llx owner_same_widget=%d\n",
        (unsigned long long)widget,group,(unsigned long long)callback,(unsigned long long)vt_rva,
        (unsigned long long)(fn_read?load_probe_rva(fn):0),fn_read && load_probe_rva(fn)!=0 && ok_game_code(fn),
        compiled,(unsigned long long)(compiled?owner:0),compiled && owner==widget);
    return !compiled || !expression || load_probe_expression(widget,callback,expression);
}
static BOOL load_probe_callback_vector(uintptr_t widget,uintptr_t vector,unsigned group) {
    uintptr_t array=0,again_array=0; int32_t count=0,again_count=0;
    if(!ach_vector(vector,8,72,&array,&count)) return FALSE;
    printf("LOAD_CALLBACKS widget=%llx group=%x count=%d\n",(unsigned long long)widget,group,count);
    for(int32_t i=0;i<count;++i) {
        uintptr_t callback=0,again=0;
        if(!read_exact(array+(uintptr_t)i*72+64,&callback,8) ||
           !load_probe_callback(widget,group,callback) ||
           !read_exact(array+(uintptr_t)i*72+64,&again,8) || callback!=again) return FALSE;
    }
    return ach_vector(vector,8,72,&again_array,&again_count) && array==again_array && count==again_count;
}
static BOOL load_probe_actions(uintptr_t widget) {
    const unsigned groups[]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    for(unsigned i=0;i<sizeof(groups)/sizeof(groups[0]);++i)
        if(!load_probe_callback_vector(widget,widget+groups[i],groups[i])) return FALSE;
    uintptr_t manager=0,single=0,array=0,repeat_array=0; int32_t count=0,repeat_count=0; uint32_t descriptor=0;
    if(!read_exact(widget+0xA00,&manager,8)) return FALSE;
    if(!manager) return TRUE;
    BOOL descriptor_read=load_probe_pointer(manager) && read_exact(manager+0x88,&single,8) &&
        load_probe_pointer(single) && read_exact(single+0x18,&descriptor,4);
    if(!ach_vector(widget+0xA08,8,0x270,&array,&count)) return FALSE;
    printf("LOAD_ACTION_HEADER widget=%llx manager=%llx single=%llx descriptor_read=%d descriptor=%u records=%d\n",
        (unsigned long long)widget,(unsigned long long)manager,
        (unsigned long long)(descriptor_read?single:0),descriptor_read,descriptor_read?descriptor:0,count);
    for(int32_t i=0;i<count;++i) {
        uintptr_t record=array+(uintptr_t)i*0x270u; unsigned char tag=0,enabled=0; int32_t contexts=0;
        uint32_t codes[3]={0};
        if(!read_exact(record+0x268,&tag,1)) return FALSE;
        if(tag!=0) {
            printf("LOAD_ACTION_RECORD widget=%llx index=%d tag=%u union_not_followed=1\n",
                (unsigned long long)widget,i,tag); continue;
        }
        if(!read_exact(record+0xD0,&enabled,1) || !read_exact(record+0x2C,&contexts,4) ||
           !read_exact(record+0xB4,codes,sizeof(codes)) || contexts<0 || contexts>32) return FALSE;
        printf("LOAD_ACTION_RECORD widget=%llx index=%d tag=%u enabled=%u contexts=%d codes=%u,%u,%u\n",
            (unsigned long long)widget,i,tag,enabled,contexts,codes[0],codes[1],codes[2]);
        if(!load_probe_callback_vector(widget,record,0xA08)) return FALSE;
    }
    uintptr_t again_manager=0;
    return read_exact(widget+0xA00,&again_manager,8) && manager==again_manager &&
        ach_vector(widget+0xA08,8,0x270,&repeat_array,&repeat_count) && array==repeat_array && count==repeat_count;
}

static BOOL load_probe_context(uintptr_t ctx,uintptr_t root) {
    if(!load_probe_pointer(ctx)) return FALSE;
    const unsigned offsets[]={0xD8,0xE0,0x110,0x118,0x120,0x130,0x148,0x150};
    const unsigned counts[]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    uintptr_t recorded=0;
    if(!read_exact(ctx+0xD8,&recorded,8) || recorded!=root) return FALSE;
    printf("LOAD_CONTEXT context=%llx root=%llx fixed_metadata_only=1\n",
        (unsigned long long)ctx,(unsigned long long)root);
    for(unsigned i=0;i<sizeof(offsets)/sizeof(offsets[0]);++i) {
        uintptr_t p=0,again=0,vt=0;
        if(!read_exact(ctx+offsets[i],&p,8) || !read_exact(ctx+offsets[i],&again,8) || p!=again) return FALSE;
        BOOL vt_read=load_probe_pointer(p) && read_exact(p,&vt,8);
        printf("LOAD_CONTEXT_POINTER offset=%x at=%llx vt_rva=%llx static_name=%s\n",
            offsets[i],(unsigned long long)p,(unsigned long long)(vt_read?load_probe_rva(vt):0),
            vt_read && load_probe_rva(vt)?load_probe_name(p):p?"unknown":"null");
    }
    for(unsigned i=0;i<sizeof(counts)/sizeof(counts[0]);++i) {
        uint32_t count=0,again=0;
        if(!read_exact(ctx+counts[i],&count,4) || !read_exact(ctx+counts[i],&again,4) || count!=again) return FALSE;
        printf("LOAD_CONTEXT_COUNT offset=%x count=%u\n",counts[i],count);
    }
    return TRUE;
}
static BOOL load_probe_parents(uintptr_t window,uintptr_t *root_out,uintptr_t *ctx_out) {
    uintptr_t seen[LOAD_PROBE_DEPTH_LIMIT]; unsigned n=0; uintptr_t at=window;
    *root_out=*ctx_out=0;
    while(at && n<LOAD_PROBE_DEPTH_LIMIT) {
        LoadProbeNode node={.node={at,0,0}};
        for(unsigned i=0;i<n;++i) if(seen[i]==at) return FALSE;
        seen[n++]=at;
        if(!load_probe_read_node(&node) || (node.parent && !linked_child(node.parent,at)) ||
           !node.context || (*ctx_out && *ctx_out!=node.context)) return FALSE;
        *ctx_out=node.context;
        printf("LOAD_PARENT depth=%u at=%llx parent=%llx vt_rva=%llx context=%llx flags=%x alpha=%.9g,%.9g name=%s linked=%d\n",
            n-1,(unsigned long long)at,(unsigned long long)node.parent,
            (unsigned long long)load_probe_rva(node.vt),(unsigned long long)node.context,
            node.flags&0xFFFFFu,(double)node.alpha[0],(double)node.alpha[1],load_probe_name(at),
            node.parent?linked_child(node.parent,at):1);
        if(!node.parent) *root_out=at;
        at=node.parent;
    }
    return !at && *root_out && object_name_is(*root_out,"_root_") &&
        load_probe_context(*ctx_out,*root_out);
}
static BOOL load_probe_find(const Menu *menu,uintptr_t *window,uintptr_t *layer,unsigned *matches) {
    *window=*layer=0; *matches=0;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t root=menu->found.tool_dialogs[r].parent,layers[256]; uint32_t count=0;
        if(!gui_tree_children(root,layers,&count)) return FALSE;
        for(unsigned i=0;i<count;++i) if(object_name_is(layers[i],"windows_layer")) {
            uintptr_t windows[256]; uint32_t n=0;
            if(!gui_tree_children(layers[i],windows,&n)) return FALSE;
            for(unsigned j=0;j<n;++j) if(ach_vt(windows[j],WINDOW_VTABLE_RVA) &&
                object_name_is(windows[j],"mainmenu_load_window")) {
                *window=windows[j]; *layer=layers[i]; ++*matches;
            }
        }
    }
    return gui_roots_match_found(&menu->found);
}

static BOOL load_probe_tree(uintptr_t window,uintptr_t layer,unsigned *node_count) {
    LoadProbeNode *queue=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,LOAD_PROBE_NODE_LIMIT*sizeof(*queue));
    unsigned head=0,tail=1; BOOL ok=FALSE;
    *node_count=0;
    if(!queue) return FALSE;
    queue[0].node=(GuiTreeNode){window,layer,0};
    while(head<tail) {
        LoadProbeNode *n=&queue[head]; uintptr_t children[256]; uint32_t count=0;
        if(!load_probe_read_node(n) || !gui_tree_children(n->node.address,children,&count) ||
           count>LOAD_PROBE_NODE_LIMIT-tail || (count && n->node.depth>=LOAD_PROBE_DEPTH_LIMIT)) goto done;
        n->children=count; n->first_child=tail;
        printf("LOAD_NODE index=%u depth=%u at=%llx parent=%llx vt_rva=%llx context=%llx data=%llx flags=%x alpha=%.9g,%.9g children=%u name=%s\n",
            head,n->node.depth,(unsigned long long)n->node.address,(unsigned long long)n->parent,
            (unsigned long long)load_probe_rva(n->vt),(unsigned long long)n->context,(unsigned long long)n->data,
            n->flags&0xFFFFFu,(double)n->alpha[0],(double)n->alpha[1],count,load_probe_name(n->node.address));
        if(n->vt==target_base+TEXT_VTABLE_RVA) {
            unsigned length=0; BOOL header=load_probe_text_length(n->node.address,&length);
            printf("LOAD_TEXT_HEADER index=%u readable=%d length=%u payload_read=0\n",head,header,header?length:0);
        }
        if(!load_probe_records(n->node.address,n->data) ||
           (n->vt==target_base+BUTTON_VTABLE_RVA && !load_probe_actions(n->node.address))) goto done;
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].node.address==children[i]) goto done;
            queue[tail++].node=(GuiTreeNode){children[i],n->node.address,n->node.depth+1};
        }
        ++head;
    }
    /* Repeat structural fields and every child link in the captured subtree.
     * A partial dump is never a successful bounded snapshot. */
    for(unsigned i=0;i<tail;++i) {
        LoadProbeNode again={.node=queue[i].node}; uintptr_t children[256]; uint32_t count=0;
        if(!load_probe_read_node(&again) || again.vt!=queue[i].vt || again.parent!=queue[i].parent ||
           again.context!=queue[i].context || again.data!=queue[i].data ||
           again.flags!=queue[i].flags || memcmp(again.alpha,queue[i].alpha,sizeof(again.alpha)) ||
           !gui_tree_children(again.node.address,children,&count) || count!=queue[i].children) goto done;
        for(unsigned j=0;j<count;++j) if(children[j]!=queue[queue[i].first_child+j].node.address) goto done;
    }
    ok=TRUE;
done:
    *node_count=tail;
    printf("LOAD_TREE_END nodes=%u processed=%u complete=%d limit=%u depth_limit=%u no_text_payload=1 game_calls=0\n",
        tail,head,ok,LOAD_PROBE_NODE_LIMIT,LOAD_PROBE_DEPTH_LIMIT);
    HeapFree(GetProcessHeap(),0,queue); return ok;
}
static BOOL load_probe_number(const char *text,ULONGLONG limit,ULONGLONG *out) {
    ULONGLONG n=0;
    if(!text || !*text) return FALSE;
    for(const char *p=text;*p;++p) {
        if(*p<'0' || *p>'9' || n>(limit-(unsigned)(*p-'0'))/10u) return FALSE;
        n=n*10u+(unsigned)(*p-'0');
    }
    if(!n) return FALSE;
    *out=n; return TRUE;
}
static BOOL load_probe_same_process(ULONGLONG expected) {
    FILETIME created,ended,kernel,user;
    return WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT &&
        GetProcessTimes(target_handle,&created,&ended,&kernel,&user) &&
        (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)==expected;
}
#ifndef LOAD_GAME_PROBE_TREE_ONLY
int main(int argc,char **argv) {
    ULONGLONG parsed_pid=0,expected=0; int result=1;
    if(argc!=3 || !load_probe_number(argv[1],UINT32_MAX,&parsed_pid) ||
       !load_probe_number(argv[2],UINT64_MAX,&expected)) {
        fprintf(stderr,"usage: EU5AccessLoadGameProbe.exe PID CREATION_TIME; no optional modes\n"); return 1;
    }
    DWORD pid=(DWORD)parsed_pid;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    if(!target_handle) return 2;
    if(!load_probe_same_process(expected)) { result=2; goto done; }
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    if(snap==INVALID_HANDLE_VALUE) { result=3; goto done; }
    MODULEENTRY32W module={0}; module.dwSize=sizeof(module);
    BOOL module_ok=Module32FirstW(snap,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    if(module_ok) { target_base=(uintptr_t)module.modBaseAddr; load_probe_image_size=module.modBaseSize; }
    CloseHandle(snap);
    if(!module_ok || !load_probe_image_size) { result=3; goto done; }
    if(!exact_game_hash()) { result=4; goto done; }
    printf("LOAD_READ_ONLY pid=%lu creation=%llu base=%llx sha256=",(unsigned long)pid,
        (unsigned long long)expected,(unsigned long long)target_base);
    for(unsigned i=0;i<sizeof(expected_sha256);++i) printf("%02X",expected_sha256[i]);
    printf(" hash_verified=1 game_calls=0 account_payloads=0 edit_payloads=0 save_payloads=0 heap_scan=0\n");
    const unsigned type_offsets[]={0x8427318u,0x8350924u,0x8355E24u,0x8417904u};
    const char *type_names[]={"SaveListWindow","PlaythroughItem","SaveGameItem","FrontEndLoadView"};
    for(unsigned i=0;i<sizeof(type_offsets)/sizeof(type_offsets[0]);++i) {
        uint32_t type=0,again=0;
        if(!read_exact(target_base+type_offsets[i],&type,4) ||
           !read_exact(target_base+type_offsets[i],&again,4) || type!=again) { result=10; goto done; }
        printf("LOAD_REGISTERED_TYPE name=%s rva=%x type=%u stable=1 getter_called=0\n",
            type_names[i],type_offsets[i],type);
    }
    Menu menu={0}; uintptr_t login=0,window=0,layer=0,root=0,ctx=0; unsigned logins=0,matches=0,nodes=0;
    BOOL roots=login_state_roots(&menu,&login,&logins);
    printf("LOAD_ROOTS verified=%d root_count=%u mainmenu_found=%d\n",roots,
        menu.found.tool_dialog_count,menu.found.panels==1);
    if(!roots || menu.found.panels!=1) { result=5; goto done; }
    BOOL found=load_probe_find(&menu,&window,&layer,&matches);
    printf("LOAD_WINDOW found=%d matches=%u window=%llx windows_layer=%llx visibility_not_inferred=1\n",
        found,matches,(unsigned long long)window,(unsigned long long)layer);
    if(!found || matches!=1 || !linked_child(layer,window)) { result=6; goto done; }
    if(!load_probe_parents(window,&root,&ctx)) { result=7; goto done; }
    if(!load_probe_tree(window,layer,&nodes)) { result=8; goto done; }
    uintptr_t repeat_window=0,repeat_layer=0; unsigned repeat_matches=0;
    BOOL stable=gui_roots_match_found(&menu.found) &&
        load_probe_find(&menu,&repeat_window,&repeat_layer,&repeat_matches) &&
        repeat_matches==1 && repeat_window==window && repeat_layer==layer &&
        load_probe_same_process(expected);
    printf("LOAD_END roots_stable=%d window_same=%d layer_same=%d nodes=%u game_calls=0 payloads_read=0\n",
        stable,repeat_window==window,repeat_layer==layer,nodes);
    result=stable?0:9;
done:
    CloseHandle(target_handle); target_handle=NULL; return result;
}
#endif
