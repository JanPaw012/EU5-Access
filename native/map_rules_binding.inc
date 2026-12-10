#ifndef EU5ACCESS_MAP_RULES_BINDING
#define EU5ACCESS_MAP_RULES_BINDING
/* Read-only complete Rules entrance/close events in the exact caller-checked
 * EXE. Include after map_binding.inc (MapDocument, MpButtonBinding,
 * StBindingNode and the common metadata readers).
 * Open is the inactive Rules sibling1, never the active sibling0/onclick.
 * Close is lobby owner.child17.child1. A fresh MapDocument is required for
 * either operation, including close after the separately proved Rules open.
 *
 * This proves paths and bindings only: no expression/getter/native call,
 * window open/closed ACK, focus/modal/occlusion or activation permission.
 * Action D0 is a stamped BYTE; its inactive padding is never interpreted.
 */
enum {MGR_BIND_OPEN,MGR_BIND_CLOSE};

/* These two exact public script constants are the only string payloads read.
 * Other lengths fail before dereferencing/materializing their string data. */
static BOOL mgr_literal_binding(uintptr_t at,unsigned index,MpLiteralBinding *out) {
    static const char *const values[2]={"tab","GameRules"};
    const unsigned lengths[2]={3u,9u};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    MpLiteralBinding l={0};unsigned char bytes[12]={0};
    if(!out)return FALSE;
    ZeroMemory(out,sizeof(*out));l.address=at;
    if(index>1u || !ld_pointer(at) || at>UINTPTR_MAX-48u ||
       !read_exact(at,&l.descriptor,8) || (l.descriptor&~(uintptr_t)1)!=base+0x75C46C8u)return FALSE;
    l.representation=at+8u;
    if(l.descriptor&1u) {
        if(!read_exact(at+8u,&l.pointer,8) || !ld_pointer(l.pointer) ||
           l.pointer>UINTPTR_MAX-16u)return FALSE;
        l.representation=l.pointer;
    }
    if(!read_exact(l.representation+15u,&l.tag,1))return FALSE;
    if(l.tag>=0) {l.length=(unsigned char)l.tag;l.string_pointer=l.representation;}
    else if(!read_exact(l.representation,&l.string_pointer,8) ||
            !read_exact(l.representation+8u,&l.length,4))return FALSE;
    if(l.length!=lengths[index] || !ld_pointer(l.string_pointer) ||
       l.string_pointer>UINTPTR_MAX-l.length-1u ||
       !read_exact(l.string_pointer,bytes,l.length+1u) || bytes[l.length] ||
       memcmp(bytes,values[index],l.length) ||
       !read_exact(at+0x28u,&l.argument_index,4) || l.argument_index!=index)return FALSE;
    memcpy(l.bytes,bytes,l.length+1u);*out=l;return TRUE;
}
static BOOL mgr_vars_expression_binding(uintptr_t at,uint32_t type,MpExpressionBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MpExpressionBinding e={0};
    if(!out)return FALSE;
    ZeroMemory(out,sizeof(*out));e.address=at;
    if(!ld_pointer(at) || at>UINTPTR_MAX-0xC8u ||
       !am_binding_vector(at,0u,96,0,&e.nested) ||
       !am_binding_vector(at+0x18u,1u,32,1,&e.args) ||
       !am_binding_vector(at+0xA0u,2u,48,2,&e.literals) ||
       !am_binding_vector(at+0xB8u,1u,8,1,&e.dependencies) ||
       !read_exact(at+0x34u,&e.passed,4) || e.passed ||
       !read_exact(at+0x38u,&e.kind,4) || e.kind!=3 ||
       !read_exact(at+0x40u,&e.wrapper,8) || e.wrapper!=base+0x1848560u ||
       !read_exact(at+0x58u,&e.type,4) || e.type!=type ||
       !read_exact(at+0x5Cu,&e.flag,1) || e.flag ||
       !read_exact(at+0x64u,&e.dependency,4) || e.dependency ||
       !read_exact(e.dependencies.array,&e.dependency_type,4) || e.dependency_type!=type)return FALSE;
    e.argument=e.args.array;
    if(!ld_pointer(e.argument) || e.argument>UINTPTR_MAX-32u ||
       !read_exact(e.argument,&e.argument_type,4) || e.argument_type ||
       !read_exact(e.argument+4u,&e.argument_kind,4) || e.argument_kind!=1 ||
       !read_exact(e.argument+8u,&e.argument_wrapper,8) || e.argument_wrapper!=base+0xE301E0u ||
       !mgr_literal_binding(e.literals.array,0u,&e.literal[0]) ||
       !mgr_literal_binding(e.literals.array+48u,1u,&e.literal[1]))return FALSE;
    *out=e;return TRUE;
}
static BOOL mgr_callback_binding(uintptr_t at,uintptr_t button,unsigned wrapper,uint32_t type,
                                 MpCallbackBinding *out) {
    if(wrapper!=0x1848560u)return mp_callback_binding(at,button,wrapper,UINT32_MAX,3u,out);
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;MpCallbackBinding c={0};
    if(!out)return FALSE;
    ZeroMemory(out,sizeof(*out));c.address=at;
    if(!ld_pointer(at) || at>UINTPTR_MAX-72u || !read_exact(at+0x40u,&c.callback,8) ||
       !ld_pointer(c.callback) || c.callback>UINTPTR_MAX-24u || !ach_vt(c.callback,0x630B4B0u) ||
       !read_exact(base+0x630B4B0u+0x10u,&c.function,8) || c.function!=base+0xE75C20u ||
       !read_exact(c.callback+8u,&c.owner,8) || c.owner!=button ||
       !read_exact(c.callback+0x10u,&expression,8) ||
       !mgr_vars_expression_binding(expression,type,&c.expression))return FALSE;
    *out=c;return TRUE;
}
static BOOL mgr_button_path(const MapDocument *doc,BOOL closing,MpPathNode path[2]) {
    const MpPathNode *owner=&doc->layout.path[MPP_OWNER],*row=&doc->layout.path[MPP_TAB_ROW];
    ZeroMemory(path,sizeof(MpPathNode)*2u);
    if(closing) {
        if(owner->count!=18u || !mp_path_node(owner->child[17],owner->address,doc->layout.proof.context,
            UBER_WIDGET_VTABLE_RVA,5u,&path[0]) || (path[0].flags&(8u|2u|16u)) ||
           !mp_path_node(path[0].child[1],path[0].address,doc->layout.proof.context,
            BUTTON_VTABLE_RVA,0u,&path[1]))return FALSE;
    } else {
        if(row->count!=4u || !mp_path_node(row->child[1],row->address,doc->layout.proof.context,
            BUTTON_VTABLE_RVA,2u,&path[1]))return FALSE;
    }
    return !(path[1].flags&(8u|2u|16u));
}
static BOOL mgr_button_binding_sample(const MapDocument *doc,BOOL closing,MpButtonBinding *out) {
    const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget,child=0;
    MpButtonBinding b={0};MpPathNode path[2],repeat[2];
    if(!out)return FALSE;
    ZeroMemory(out,sizeof(*out));
    if((closing!=FALSE && closing!=TRUE) || !doc || !doc->loaded || doc->count!=MP_ITEM_COUNT ||
       !doc->vars.known || !doc->vars.record || !ld_pointer(doc->vars.model) ||
       !mp_binding_layout_current(&doc->layout) || !mgr_button_path(doc,closing,path) ||
       !read_exact(base+0x8416A04u,&b.type,4) || !b.type || b.type>0xFFFFu ||
       b.type!=doc->vars.type || b.type==doc->layout.proof.type ||
       !ach_vt(doc->vars.model,0x6319598u))return FALSE;
    b.kind=closing?MGR_BIND_CLOSE:MGR_BIND_OPEN;b.lobby_type=doc->layout.proof.type;
    b.button=path[1].address;b.target=doc->vars.model;b.callback_count=closing?2u:3u;
    if(b.button>UINTPTR_MAX-0xA20u || !read_exact(b.button+0xA00u,&b.manager,8) ||
       !ld_pointer(b.manager) || b.manager>UINTPTR_MAX-0x178u || !ach_vt(b.manager,0x62FA988u) ||
       !read_exact(b.manager+0x88u,&b.single,8) || !read_exact(b.manager+0x10u,&b.confirm,8) || b.confirm ||
       !read_exact(b.manager+0x130u,&b.before,8) || b.before ||
       !read_exact(b.manager+0x170u,&b.pending,8) || b.pending ||
       !ld_pointer(b.single) || b.single>UINTPTR_MAX-0x1Cu || !ach_vt(b.single,0x631D9B8u) ||
       !read_exact(b.single+0x10u,&b.mode_owner,8) || b.mode_owner!=b.button ||
       !read_exact(b.single+0x18u,&b.descriptor,4) || b.descriptor)return FALSE;
    for(unsigned i=0;i<6u;++i)
        if(!am_binding_vector(b.button+groups[i],0u,72,0,&b.other[i]))return FALSE;
    if(!am_binding_vector(b.button+0xA08u,1u,0x270,1,&b.actions))return FALSE;
    b.action_record=b.actions.array;
    if(!ld_pointer(b.action_record) || b.action_record>UINTPTR_MAX-0x270u ||
       !read_exact(b.action_record+0x268u,&b.action_tag,1) || b.action_tag ||
       !read_exact(b.action_record+0xD0u,&b.enabled,1) ||
       !read_exact(b.action_record+0xB4u,b.codes,12) || b.codes[0] || b.codes[1] || b.codes[2] ||
       !read_exact(b.action_record+0xC0u,&b.side,8) || b.side ||
       !read_exact(b.action_record+0xC8u,&b.global,8) || b.global ||
       !am_binding_vector(b.action_record,b.callback_count,72,(int)b.callback_count,&b.callbacks) ||
       !am_binding_vector(b.action_record+0x20u,0u,8,0,&b.contexts))return FALSE;
    for(unsigned i=0;i<b.callback_count;++i) {
        unsigned wrapper=closing?(i?0x1848560u:0x791DD0u):
            i==0u?0x791DB0u:i==1u?0x791E50u:0x1848560u;
        if(!mgr_callback_binding(b.callbacks.array+(uintptr_t)i*72u,b.button,wrapper,b.type,&b.callback[i]))return FALSE;
    }
    widget=b.button;
    while(b.depth<MP_PATH_LIMIT) {
        for(unsigned i=0;i<b.depth;++i)if(b.node[i].widget==widget)return FALSE;
        StBindingNode *n=&b.node[b.depth++];
        if(!st_binding_node(widget,child,b.type,n) || n->context!=doc->layout.proof.context ||
           (n->flags&(8u|2u|16u)) || (n->redirect && n->redirect!=n->parent))return FALSE;
        if(n->supplied) {
            if(b.resolved || widget!=doc->layout.proof.owner || n->value!=b.target)return FALSE;
            b.resolved=b.depth;
        }
        if(widget==doc->layout.proof.owner) {
            if(!b.resolved || n->vtable!=base+UBER_WIDGET_VTABLE_RVA ||
               n->data!=doc->layout.proof.data || n->records.array!=doc->layout.proof.records.array ||
               n->records.count!=doc->layout.proof.records.count || n->record!=doc->vars.record ||
               n->tag!=1u || n->supplied!=1u ||
               !mp_binding_layout_current(&doc->layout) || !mgr_button_path(doc,closing,repeat) ||
               memcmp(path,repeat,sizeof(path)))return FALSE;
            *out=b;return TRUE;
        }
        if(!n->parent || (!child && !n->record))return FALSE;
        child=widget;widget=n->parent;
    }
    return FALSE;
}
static BOOL mgr_button_binding(const MapDocument *doc,BOOL closing) {
    MpButtonBinding before={0},after={0};
    return mgr_button_binding_sample(doc,closing,&before) && mgr_button_binding_sample(doc,closing,&after) &&
        mp_binding_matches(&before,&after);
}
#endif
