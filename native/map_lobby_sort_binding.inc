#ifndef EU5ACCESS_MAP_LOBBY_SORT_BINDING
#define EU5ACCESS_MAP_LOBBY_SORT_BINDING
/* Exact C0DB EXE, Ghidra SortKey and PID38748 metadata, 20261018.
 * Five actual SP country-list OUTER buttons, not the player sort controls.
 * Retain both ordered actions; dispatch is always the primary left event.
 * BYTE D0 is a property stamp. It is never interpreted as enabled/BOOL. */
#define MLS_KEY_COUNT 5u
enum {MLS_KIND_FIRST=200u,MLS_KIND_END=MLS_KIND_FIRST+MLS_KEY_COUNT};
static const char *const mls_names[MLS_KEY_COUNT]={"name","difficulty","country_type","population","unique_content"};
static const WCHAR *const mls_labels[MLS_KEY_COUNT]={L"Nazwa kraju",L"Trudność",L"Typ kraju",L"Ludność",L"Unikalna zawartość"};
typedef struct MlsLiteral {
    uintptr_t address,pointer;
    uint32_t length;
    signed char tag;
    unsigned key;
} MlsLiteral;
typedef struct MlsState {
    MlsLiteral active;
    uintptr_t function,vector,key_array;
    int32_t key_count;
    uint32_t direction,dirty;
} MlsState;
typedef struct MlsAction {
    uintptr_t address,side,global;
    AmBindingVector callbacks,contexts;
    MpCallbackBinding callback;
    uint32_t codes[3];
    unsigned char marker,tag;
} MlsAction;
typedef struct MlsBinding {
    MpPathNode holder,row,path;
    StBindingNode key_node,node[MP_PATH_LIMIT];
    MlsLiteral key;
    uintptr_t button,model,owner,manager,single,confirm,before,pending,mode_owner;
    AmBindingVector actions,other[6];
    MlsAction action[2];
    uint32_t descriptor;
    uint32_t default_direction;
    unsigned index,depth,resolved;
    unsigned char storage;
} MlsBinding;
static BOOL mls_kind(unsigned kind) {return kind>=MLS_KIND_FIRST && kind<MLS_KIND_END;}
static BOOL mls_literal(uintptr_t at,MlsLiteral *out) {
    MlsLiteral s={0};unsigned char bytes[16]={0};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));s.address=at;s.pointer=at;
    if(!ld_pointer(at) || at>UINTPTR_MAX-16u || !read_exact(at+15u,&s.tag,1))return FALSE;
    if(s.tag>=0)s.length=(unsigned char)s.tag;
    else if(!read_exact(at,&s.pointer,8) || !read_exact(at+8u,&s.length,4) || !ld_pointer(s.pointer))return FALSE;
    /* Only public sort constants (plus the initial empty key) may be read. */
    for(unsigned i=0;i<=MLS_KEY_COUNT;++i) {
        const char *value=i<MLS_KEY_COUNT?mls_names[i]:"";unsigned length=(unsigned)strlen(value);
        if(s.length!=length)continue;
        if(s.pointer>UINTPTR_MAX-length-1u || !read_exact(s.pointer,bytes,length+1u) ||
           bytes[length] || memcmp(bytes,value,length))continue;
        s.key=i;*out=s;return TRUE;
    }
    return FALSE;
}
static BOOL mls_state(const MpCountrySourceHeader *source,MlsState *out) {
    MlsState s={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!source || source->source_vtable!=base+0x6390B08u || !ld_pointer(source->source) ||
       source->source>UINTPTR_MAX-0x154u ||
       !read_exact(source->source_vtable+0x18u,&s.function,8) || s.function!=base+0x148B2B0u ||
       !read_exact(source->source+0x200u,&s.vector,8) || s.vector!=source->source+0x3F8u ||
       !read_exact(source->source+8u,&s.key_array,8) || !ld_pointer(s.key_array) ||
       !read_exact(source->source+0x14u,&s.key_count,4) || s.key_count<1 || s.key_count>32 ||
       s.key_array>UINTPTR_MAX-(uintptr_t)s.key_count*0x40u ||
       !mls_literal(source->source+0x128u,&s.active) ||
       !read_exact(source->source+0x138u,&s.direction,4) || s.direction>1u ||
       !read_exact(source->source+0x150u,&s.dirty,4))return FALSE;
    *out=s;return TRUE;
}
static BOOL mls_action(uintptr_t at,uintptr_t button,unsigned index,MlsAction *out) {
    MlsAction a={0};a.address=at;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(index>1u || !ld_pointer(at) || at>UINTPTR_MAX-0x270u ||
       !read_exact(at+0x268u,&a.tag,1) || a.tag || !read_exact(at+0xD0u,&a.marker,1) ||
       !read_exact(at+0xB4u,a.codes,12) || a.codes[0]!=index || a.codes[1] || a.codes[2] ||
       !read_exact(at+0xC0u,&a.side,8) || a.side || !read_exact(at+0xC8u,&a.global,8) || a.global ||
       !am_binding_vector(at+0x20u,0u,8,0,&a.contexts) ||
       !am_binding_vector(at,1u,72,1,&a.callbacks) ||
       !mp_callback_binding(a.callbacks.array,button,index?0xA2B590u:0xA2AC10u,
           index?147u:155u,3u,&a.callback))return FALSE;
    *out=a;return TRUE;
}
static BOOL mls_binding_sample(const MapDocument *doc,const MpCountrySourceHeader *source,
                               unsigned index,MlsBinding *out) {
    const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    const uint32_t types[4]={38u,155u,24u,147u};
    MlsBinding b={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget=0,child=0;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || !doc->list_known || !doc->list_visible || !source || source->sort_type!=147u ||
       index>=MLS_KEY_COUNT || !mp_document_current(doc) || !mp_binding_layout_current(&doc->layout))return FALSE;
    const MpPathNode *box=&source->list_box;b.index=index;
    if(box->count!=3u || !mp_path_node(box->child[1],box->address,source->context,UBER_WIDGET_VTABLE_RVA,2u,&b.holder) ||
       !mp_path_node(b.holder.child[1],b.holder.address,source->context,TESTER_ROW_VTABLE_RVA,MLS_KEY_COUNT,&b.row) ||
       !mp_path_node(b.row.child[index],b.row.address,source->context,BUTTON_VTABLE_RVA,1u,&b.path) ||
       ((b.holder.flags|b.row.flags|b.path.flags)&(8u|2u|16u)) ||
       !object_name_is(b.path.address,mls_names[index]))return FALSE;
    b.button=b.path.address;
    if(!st_binding_node(b.button,0,155u,&b.key_node) || b.key_node.context!=source->context ||
       b.key_node.redirect || b.key_node.records.count!=4 || memcmp(b.key_node.types,types,sizeof(types)) ||
       b.key_node.tag!=1u || b.key_node.supplied!=1u || !ld_pointer(b.key_node.value))return FALSE;
    b.model=b.key_node.value;
    /* Current measured GetSortKeyButton supplies its inline key variant.
     * A future indirect variant requires its own runtime proof. */
    if(b.model>UINTPTR_MAX-0x40u || !read_exact(b.model+0x10u,&b.storage,1) || b.storage ||
       !read_exact(b.model+0x30u,&b.owner,8) || b.owner!=source->source ||
       !read_exact(b.model+0x38u,&b.default_direction,4) || b.default_direction>1u ||
       !mls_literal(b.model,&b.key) || b.key.key!=index ||
       b.button>UINTPTR_MAX-0xA20u || !read_exact(b.button+0xA00u,&b.manager,8) ||
       !ld_pointer(b.manager) || b.manager>UINTPTR_MAX-0x178u || !ach_vt(b.manager,0x62FA988u) ||
       !read_exact(b.manager+0x88u,&b.single,8) || !ld_pointer(b.single) || b.single>UINTPTR_MAX-0x1Cu ||
       !ach_vt(b.single,0x631D9B8u) || !read_exact(b.single+0x10u,&b.mode_owner,8) || b.mode_owner!=b.button ||
       !read_exact(b.single+0x18u,&b.descriptor,4) || b.descriptor ||
       !read_exact(b.manager+0x10u,&b.confirm,8) || b.confirm ||
       !read_exact(b.manager+0x130u,&b.before,8) || b.before ||
       !read_exact(b.manager+0x170u,&b.pending,8) || b.pending ||
       !am_binding_vector(b.button+0xA08u,2u,0x270,2,&b.actions))return FALSE;
    for(unsigned i=0;i<6u;++i)if(!am_binding_vector(b.button+groups[i],0u,72,0,&b.other[i]))return FALSE;
    for(unsigned i=0;i<2u;++i)if(!mls_action(b.actions.array+(uintptr_t)i*0x270u,b.button,i,&b.action[i]))return FALSE;
    widget=b.button;
    while(b.depth<MP_PATH_LIMIT) {
        for(unsigned i=0;i<b.depth;++i)if(b.node[i].widget==widget)return FALSE;
        StBindingNode *n=&b.node[b.depth++];
        if(!st_binding_node(widget,child,147u,n) || n->context!=source->context ||
           (n->flags&(8u|2u|16u)) || (n->redirect && n->redirect!=n->parent))return FALSE;
        if(n->supplied) {
            if(b.resolved || widget!=box->address || n->record!=source->sort_record || n->value!=source->source)return FALSE;
            b.resolved=b.depth;
        }
        if(widget==doc->layout.proof.owner) {
            MpCountrySourceHeader after={0};
            if(!b.resolved || n->vtable!=base+UBER_WIDGET_VTABLE_RVA ||
               !mp_country_source_header_read(doc,&after) || memcmp(source,&after,sizeof(after)))return FALSE;
            *out=b;return TRUE;
        }
        if(!n->parent)return FALSE;child=widget;widget=n->parent;
    }
    return FALSE;
}
static BOOL mls_binding_matches(const MlsBinding *a,const MlsBinding *b) {
    return a && b && a->button && a->resolved && !memcmp(a,b,sizeof(*a));
}
#endif
