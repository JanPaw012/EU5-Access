/* Bounded, read-only follow-up. The three supplied button addresses must be
 * observed in the current process and remain in the same welcome/typed Main
 * graph. Only known compiled string constants and the typed skip bool are
 * read. No arbitrary text, account/profile/save payloads, native calls,
 * input, writes, game launch or heap scan. Existing probes are not modified. */
#define NEW_GAME_MODEL_PROBE_TREE_ONLY
#include "new_game_model_probe.c"

#define NG_DETAILS_DEPTH 32u
typedef struct NgDetailsVector {
    uintptr_t array,allocator;
    int32_t capacity,count;
} NgDetailsVector;
typedef struct NgDetailsNode {
    uintptr_t address,parent,context,data,record,value;
    NgDetailsVector records;
    uint32_t flags,type;
    unsigned char tag,final;
} NgDetailsNode;
typedef struct NgDetailsLiteral {
    uintptr_t address,descriptor,representation,pointer;
    uint32_t argument_index,length;
    signed char tag;
    unsigned match_start,match_single;
    char bytes[15];
} NgDetailsLiteral;
typedef struct NgDetailsButton {
    uintptr_t button,window,manager,single,confirm,before,pending,owner;
    uintptr_t record,callback,expression,wrapper;
    NgDetailsVector actions,callbacks,nested,args,literals,dependencies,other[6],contexts;
    NgDetailsNode node[NG_DETAILS_DEPTH];
    NgDetailsLiteral literal;
    uint32_t descriptor,enabled,codes[3],type,dependency;
    int32_t passed,kind,index,iterator[2];
    unsigned depth,resolved;
    unsigned char flag,record_tag;
} NgDetailsButton;
typedef struct NgDetailsSkip {
    uintptr_t setting,vt,header,representation,pointer;
    unsigned offset;
    unsigned char requirement,value;
} NgDetailsSkip;
typedef struct NgDetailsManager {
    uintptr_t manager,view,vt,main;
    int32_t current,transition;
} NgDetailsManager;

static BOOL ng_details_hex(const char *text,uintptr_t *out) {
    uintptr_t value=0;
    if(!text || !*text || !out) return FALSE;
    if(text[0]=='0' && (text[1]=='x' || text[1]=='X')) text+=2;
    if(!*text) return FALSE;
    for(const char *p=text;*p;++p) {
        unsigned digit;
        if(*p>='0' && *p<='9') digit=(unsigned)(*p-'0');
        else if(*p>='a' && *p<='f') digit=(unsigned)(*p-'a')+10u;
        else if(*p>='A' && *p<='F') digit=(unsigned)(*p-'A')+10u;
        else return FALSE;
        if(value>(UINTPTR_MAX-digit)/16u) return FALSE;
        value=value*16u+digit;
    }
    if(!load_probe_pointer(value)) return FALSE;
    *out=value;return TRUE;
}
static BOOL ng_details_vector(uintptr_t at,unsigned limit,unsigned stride,int expected,NgDetailsVector *out) {
    NgDetailsVector vector={0};uintptr_t array;int32_t count;
    if(!out || !ach_vector(at,limit,stride,&array,&count) ||
       (expected>=0 && count!=expected) ||
       !read_exact(at,&vector.array,8) || !read_exact(at+8,&vector.capacity,4) ||
       !read_exact(at+12,&vector.count,4) || !read_exact(at+16,&vector.allocator,8) ||
       vector.array!=array || vector.count!=count) return FALSE;
    *out=vector;return TRUE;
}
static BOOL ng_details_main_record(uintptr_t widget,uint32_t type,NgDetailsNode *out) {
    NgDetailsNode n={0};n.address=widget;n.type=type;
    uintptr_t vt;
    if(!read_exact(widget,&vt,8) || !load_probe_rva(vt) ||
       !read_exact(widget+0xF0,&n.parent,8) ||
       !read_exact(widget+0xE0,&n.context,8) || !load_probe_pointer(n.context) ||
       !read_exact(widget+0xE8,&n.data,8) || !load_probe_pointer(n.data) ||
       !read_exact(widget+0xD8,&n.flags,4) ||
       !ng_details_vector(n.data+0x90,32,64,-1,&n.records)) return FALSE;
    for(int32_t i=0;i<n.records.count;++i) {
        uintptr_t record=n.records.array+(uintptr_t)i*64u;uint32_t actual;
        if(!read_exact(record+0x38,&actual,4)) return FALSE;
        if(actual!=type) continue;
        if(n.record || !read_exact(record,&n.value,8) ||
           !read_exact(record+0x30,&n.tag,1) || !read_exact(record+0x3C,&n.final,1) ||
           n.final>1 || n.tag>1 ||
           (!n.final && (n.tag || n.value)) || (n.final && (n.tag!=1 || !load_probe_pointer(n.value)))) return FALSE;
        n.record=record;
    }
    *out=n;return TRUE;
}
static BOOL ng_details_literal(uintptr_t at,NgDetailsLiteral *out) {
    NgDetailsLiteral l={0};l.address=at;
    if(!out || !load_probe_pointer(at) || at>UINTPTR_MAX-48u ||
       !read_exact(at,&l.descriptor,8) || (l.descriptor&~(uintptr_t)1)!=target_base+0x75C46C8u ||
       !read_exact(at+0x28,&l.argument_index,4) || l.argument_index>31u) return FALSE;
    l.representation=at+8;
    if(l.descriptor&1u) {
        if(!read_exact(at+8,&l.pointer,8) || !load_probe_pointer(l.pointer)) return FALSE;
        l.representation=l.pointer;
    }
    if(!read_exact(l.representation+15,&l.tag,1)) return FALSE;
    uintptr_t payload=l.representation;
    if(l.tag>=0) l.length=(uint32_t)l.tag;
    else if(!read_exact(l.representation+8,&l.length,4) ||
            !read_exact(l.representation,&payload,8) || !load_probe_pointer(payload)) return FALSE;
    /* Do not read an arbitrary compiled string: only the two public lengths
     * supplied by this exact MainView method are sampled and never printed. */
    if((l.length!=12 && l.length!=14) || !read_exact(payload,l.bytes,l.length)) return FALSE;
    l.match_start=l.length==12 && !memcmp(l.bytes,"StartNewGame",12);
    l.match_single=l.length==14 && !memcmp(l.bytes,"OnSinglePlayer",14);
    *out=l;return TRUE;
}
static BOOL ng_details_button(const NgProbeMain *main,uintptr_t window,uintptr_t button,
                              unsigned wrapper,BOOL has_literal,NgDetailsButton *out) {
    NgDetailsButton b={0};b.button=button;b.window=window;b.type=main->type;
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    if(!out || !ach_vt(button,BUTTON_VTABLE_RVA) ||
       !read_exact(button+0xA00,&b.manager,8) || !load_probe_pointer(b.manager) ||
       !read_exact(b.manager+0x88,&b.single,8) || !ach_vt(b.single,0x631D9B8u) ||
       !read_exact(b.single+0x10,&b.owner,8) || b.owner!=button ||
       !read_exact(b.single+0x18,&b.descriptor,4) || b.descriptor ||
       !read_exact(b.manager+0x10,&b.confirm,8) || b.confirm ||
       !read_exact(b.manager+0x130,&b.before,8) || b.before ||
       !read_exact(b.manager+0x170,&b.pending,8) || b.pending ||
       !ng_details_vector(button+0xA08,1,0x270,1,&b.actions)) return FALSE;
    for(unsigned i=0;i<6;++i)
        if(!ng_details_vector(button+groups[i],0,72,0,&b.other[i])) return FALSE;
    b.record=b.actions.array;
    if(!read_exact(b.record+0x268,&b.record_tag,1) || b.record_tag ||
       !read_exact(b.record+0xD0,&b.enabled,4) ||
       !read_exact(b.record+0xB4,b.codes,sizeof(b.codes)) || b.codes[0] || b.codes[1] || b.codes[2] ||
       !ng_details_vector(b.record+0x20,0,8,0,&b.contexts) ||
       !ng_details_vector(b.record,1,72,1,&b.callbacks) ||
       !read_exact(b.callbacks.array+0x40,&b.callback,8) || !ach_vt(b.callback,0x630B4B0u) ||
       !read_exact(b.callback+8,&b.owner,8) || b.owner!=button ||
       !read_exact(b.callback+0x10,&b.expression,8) || !load_probe_pointer(b.expression)) return FALSE;
    uintptr_t e=b.expression;
    if(!ng_details_vector(e,0,96,0,&b.nested) ||
       !ng_details_vector(e+0x18,0,32,0,&b.args) ||
       !ng_details_vector(e+0xA0,has_literal?1u:0u,48,has_literal?1:0,&b.literals) ||
       !ng_details_vector(e+0xB8,1,8,1,&b.dependencies) ||
       !read_exact(e+0x34,&b.passed,4) || b.passed || !read_exact(e+0x38,&b.kind,4) || b.kind!=3 ||
       !read_exact(e+0x40,&b.wrapper,8) || b.wrapper!=target_base+wrapper ||
       !read_exact(e+0x58,&b.dependency,4) || b.dependency!=b.type ||
       !read_exact(e+0x5C,&b.flag,1) || b.flag ||
       !read_exact(e+0x64,&b.index,4) || b.index ||
       !read_exact(b.dependencies.array,&b.dependency,4) || b.dependency!=b.type) return FALSE;
    if(has_literal && !ng_details_literal(b.literals.array,&b.literal)) return FALSE;
    BOOL seen_window=FALSE;uintptr_t widget=button;
    while(b.depth<NG_DETAILS_DEPTH) {
        for(unsigned i=0;i<b.depth;++i) if(b.node[i].address==widget) return FALSE;
        NgDetailsNode *n=&b.node[b.depth++];
        if(!ng_details_main_record(widget,b.type,n) ||
           (b.depth>1 && n->context!=b.node[0].context)) return FALSE;
        if(n->final && !b.resolved) {
            if(n->value!=main->model) return FALSE;
            b.resolved=b.depth;
        }
        if(widget==window) {
            if(!ach_vt(window,WINDOW_VTABLE_RVA)) return FALSE;
            seen_window=TRUE;
        }
        if(widget==main->panel) {
            if(!seen_window || !b.resolved || !n->final || n->value!=main->model) return FALSE;
            *out=b;return TRUE;
        }
        if(!n->parent || !linked_child(n->parent,widget)) return FALSE;
        widget=n->parent;
    }
    return FALSE;
}
static BOOL ng_details_skip(NgDetailsSkip *out) {
    NgDetailsSkip s={0};
    if(!out || !read_exact(target_base+0x838BD90u,&s.setting,8) || !load_probe_pointer(s.setting) ||
       !read_exact(s.setting,&s.vt,8) || s.vt!=target_base+0x65C01A8u ||
       !read_exact(s.setting+0xB0,&s.requirement,1) || s.requirement>2) return FALSE;
    s.offset=s.requirement==2?0xB8u:0xE8u;
    if(!read_exact(s.setting+s.offset,&s.header,8) ||
       (s.header&~(uintptr_t)1)!=target_base+0x75C4980u) return FALSE;
    s.representation=s.setting+s.offset+8u;
    if(s.header&1u) {
        if(!read_exact(s.representation,&s.pointer,8) || !load_probe_pointer(s.pointer)) return FALSE;
        s.representation=s.pointer;
    }
    if(!read_exact(s.representation,&s.value,1) || s.value>1) return FALSE;
    *out=s;return TRUE;
}
static BOOL ng_details_manager(const NgProbeMain *main,NgDetailsManager *out) {
    NgDetailsManager m={0};m.manager=main->manager;m.main=main->model;
    /* This stage has proven only Main(index0) and SinglePlayer(index1).
     * An unknown later view must not make us guess the fixed array bounds. */
    if(!out || !read_exact(m.manager+8,&m.current,4) || m.current<0 || m.current>1 ||
       !read_exact(m.manager+12,&m.transition,4) ||
       !read_exact(m.manager+0x10+(uintptr_t)m.current*8u,&m.view,8) || !load_probe_pointer(m.view) ||
       !read_exact(m.view,&m.vt,8) || !load_probe_rva(m.vt)) return FALSE;
    *out=m;return TRUE;
}
int main(int argc,char **argv) {
    ULONGLONG parsed_pid=0,expected=0;uintptr_t window=0,buttons[3]={0};int result=1;
    if(argc!=7 || !load_probe_number(argv[1],UINT32_MAX,&parsed_pid) ||
       !load_probe_number(argv[2],UINT64_MAX,&expected) || !ng_details_hex(argv[3],&window) ||
       !ng_details_hex(argv[4],&buttons[0]) || !ng_details_hex(argv[5],&buttons[1]) ||
       !ng_details_hex(argv[6],&buttons[2]) || buttons[0]==buttons[1] || buttons[0]==buttons[2] || buttons[1]==buttons[2]) {
        fprintf(stderr,"usage: EU5AccessNewGameDetailsProbe.exe PID CREATION_TIME WINDOW_HEX ANY_BUTTON_HEX RECOMMENDED_BUTTON_HEX CLOSE_BUTTON_HEX; read only\n");return 1;
    }
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)parsed_pid);
    if(!target_handle) return 2;
    if(!load_probe_same_process(expected)) {result=2;goto done;}
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)parsed_pid);
    if(snap==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL ok=Module32FirstW(snap,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    if(ok) {target_base=(uintptr_t)module.modBaseAddr;load_probe_image_size=module.modBaseSize;}
    CloseHandle(snap);if(!ok || !load_probe_image_size || !exact_game_hash()) {result=4;goto done;}
    Menu menu={0};uintptr_t login=0,root=0,context=0;unsigned logins=0;
    NgProbeMain first={0},again={0};NgDetailsSkip skip={0},skip_again={0};
    NgDetailsManager manager={0},manager_again={0};
    NgDetailsButton *bindings=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,6u*sizeof(*bindings));
    if(!bindings) {result=5;goto done;}
    const char *stage="roots";
    if(!login_state_roots(&menu,&login,&logins) || menu.found.panels!=1 ||
       !ng_probe_main(&menu,&first)) goto fail;
    stage="parents";
    if(!load_probe_parents(window,&root,&context)) goto fail;
    unsigned root_matches=0;
    for(unsigned i=0;i<menu.found.tool_dialog_count;++i)
        if(menu.found.tool_dialogs[i].parent==root) ++root_matches;
    if(root_matches!=1) goto fail;
    stage="skip";
    if(!ng_details_skip(&skip) || !ng_details_skip(&skip_again) || memcmp(&skip,&skip_again,sizeof(skip))) goto fail;
    stage="manager";
    if(!ng_details_manager(&first,&manager) || !ng_details_manager(&first,&manager_again) ||
       memcmp(&manager,&manager_again,sizeof(manager))) goto fail;
    for(unsigned i=0;i<3;++i) {
        stage=i==0?"any":i==1?"recommended":"close";
        unsigned wrapper=i<2?0xF0A1E0u:0xF0A090u;
        if(!ng_details_button(&first,window,buttons[i],wrapper,i<2,&bindings[i]) ||
           !ng_details_button(&first,window,buttons[i],wrapper,i<2,&bindings[i+3]) ||
           memcmp(&bindings[i],&bindings[i+3],sizeof(bindings[i])) ||
           bindings[i].node[0].context!=context ||
           (i==0 && !bindings[i].literal.match_start) || (i==1 && !bindings[i].literal.match_single)) goto fail;
    }
    stage="final";
    if(!ng_probe_main(&menu,&again) || memcmp(&first,&again,sizeof(first)) ||
       !ng_details_skip(&skip_again) || memcmp(&skip,&skip_again,sizeof(skip)) ||
       !ng_details_manager(&first,&manager_again) || memcmp(&manager,&manager_again,sizeof(manager)) ||
       !gui_roots_match_found(&menu.found) || !load_probe_same_process(expected)) goto fail;
    printf("NEW_GAME_DETAILS pid=%llu creation=%llu panel=%llx model=%llx type=%u window=%llx root=%llx context=%llx showing=%u exact_exe=1 stable=1 native_calls=0 arbitrary_payloads=0 account_payloads=0\n",
        parsed_pid,expected,(unsigned long long)first.panel,(unsigned long long)first.model,first.type,
        (unsigned long long)window,(unsigned long long)root,(unsigned long long)context,first.showing);
    printf("NEW_GAME_SKIP setting=%llx vt_rva=%llx requirement=%u variant_offset=%x descriptor_rva=%llx heap=%u value=%u two_samples=1 native_getter_calls=0\n",
        (unsigned long long)skip.setting,(unsigned long long)load_probe_rva(skip.vt),skip.requirement,skip.offset,
        (unsigned long long)load_probe_rva(skip.header&~(uintptr_t)1),(unsigned)(skip.header&1u),skip.value);
    printf("NEW_GAME_MANAGER manager=%llx index_offset=8 current=%d transition_offset=c transition=%d view_pointer_offset=%llx view=%llx view_vt_rva=%llx same_main=%d two_samples=1 visibility_not_inferred=1\n",
        (unsigned long long)manager.manager,manager.current,manager.transition,
        (unsigned long long)(0x10u+(unsigned)manager.current*8u),(unsigned long long)manager.view,
        (unsigned long long)load_probe_rva(manager.vt),manager.view==first.model);
    for(unsigned i=0;i<3;++i) {
        const NgDetailsButton *b=&bindings[i];
        printf("NEW_GAME_LITERAL slot=%u button=%llx expression=%llx wrapper_rva=%llx literal_count=%d literals_array=%llx argument_index=%u descriptor_rva=%llx heap=%u pdx_heap=%u length=%u match_StartNewGame=%u match_OnSinglePlayer=%u resolved_main=1 depth=%u callback_count=1 native_calls=0 arbitrary_payload_printed=0\n",
            i,(unsigned long long)b->button,(unsigned long long)b->expression,
            (unsigned long long)load_probe_rva(b->wrapper),b->literals.count,(unsigned long long)b->literals.array,
            b->literal.argument_index,(unsigned long long)load_probe_rva(b->literal.descriptor&~(uintptr_t)1),
            (unsigned)(b->literal.descriptor&1u),b->literal.tag<0,b->literal.length,
            b->literal.match_start,b->literal.match_single,b->depth);
    }
    result=0;goto free_bindings;
fail:
    printf("NEW_GAME_DETAILS_FAIL stage=%s stable=0 native_calls=0 arbitrary_payloads_printed=0\n",stage);
    result=6;
free_bindings:
    SecureZeroMemory(bindings,6u*sizeof(*bindings));HeapFree(GetProcessHeap(),0,bindings);
done:
    CloseHandle(target_handle);target_handle=NULL;return result;
}
