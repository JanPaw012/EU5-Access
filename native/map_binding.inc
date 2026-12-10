#ifndef EU5ACCESS_MAP_BINDING
#define EU5ACCESS_MAP_BINDING
/* Exact measured lobby entrance events, PID6848 / EXE C0DB...3683EF.
 * Back: confirm-mode A08[0] contains GoBack, then HideGameRules. Country tab:
 * single-mode A08[0] contains HideGameRules, HideModsView, then the Vars call.
 * Inspect the entire ordered event without evaluating scripts or getters.
 * Native enabled/focus/modal/picker checks remain the HWND actor's job.
 * D0 is the BYTE read by DB80E0; D1..D3 are inactive padding, not state.
 * Resolve supplied dependencies only up to the proven lobby owner. In
 * particular, do not run the shared 256-child reader on its 274-child layer.
 */
typedef struct MpLiteralBinding {
    uintptr_t address,descriptor,representation,pointer,string_pointer;
    uint32_t length,argument_index;
    signed char tag;
    unsigned char bytes[12];
} MpLiteralBinding;
typedef struct MpExpressionBinding {
    uintptr_t address,wrapper,argument,argument_wrapper;
    AmBindingVector nested,args,literals,dependencies;
    uint32_t type,dependency_type,argument_type;
    int32_t passed,kind,dependency,argument_kind;
    unsigned char flag;
    MpLiteralBinding literal[2];
} MpExpressionBinding;
typedef struct MpCallbackBinding {
    uintptr_t address,callback,function,owner;
    MpExpressionBinding expression;
} MpCallbackBinding;
typedef struct MpButtonBinding {
    uintptr_t button,target,manager,single,confirm,before,pending,mode_owner;
    uintptr_t action_record,side,global;
    AmBindingVector actions,callbacks,contexts,other[6];
    uint32_t type,lobby_type,descriptor,codes[3];
    unsigned kind,depth,resolved,callback_count;
    unsigned char enabled,action_tag;
    MpCallbackBinding callback[3];
    StBindingNode node[MP_PATH_LIMIT];
} MpButtonBinding;

/* The two literal48 operands are public script constants, not Vars payload.
 * PdxString descriptor/active-union ABI is independently proved by the
 * frontend details contract. Only the exact bytes tab/country_list are read.
 * map-literals-6848-20261003 confirms both inline representations, descriptor,
 * exact constants and argument indices, with stable LIST/BACK bindings.
 * Other representations remain synthetic coverage, not a live observation. */
static BOOL mp_literal_binding(uintptr_t address,unsigned index,MpLiteralBinding *out) {
    static const char *const expected[2]={"tab","country_list"};
    const unsigned lengths[2]={3u,12u};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    MpLiteralBinding l={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));l.address=address;
    if(index>1u || !ld_pointer(address) || address>UINTPTR_MAX-48u ||
       !read_exact(address,&l.descriptor,8) || (l.descriptor&~(uintptr_t)1)!=base+0x75C46C8u) return FALSE;
    l.representation=address+8u;
    if(l.descriptor&1u) {
        if(!read_exact(address+8u,&l.pointer,8) || !ld_pointer(l.pointer) || l.pointer>UINTPTR_MAX-16u) return FALSE;
        l.representation=l.pointer;
    }
    if(!read_exact(l.representation+15u,&l.tag,1)) return FALSE;
    if(l.tag>=0) {l.length=(unsigned char)l.tag;l.string_pointer=l.representation;}
    else if(!read_exact(l.representation,&l.string_pointer,8) ||
            !read_exact(l.representation+8u,&l.length,4)) return FALSE;
    if(l.length!=lengths[index] || !l.string_pointer || l.string_pointer>UINTPTR_MAX-l.length ||
       !read_exact(l.string_pointer,l.bytes,l.length) || memcmp(l.bytes,expected[index],l.length) ||
       !read_exact(address+0x28u,&l.argument_index,4) || l.argument_index!=index) return FALSE;
    *out=l;return TRUE;
}
static BOOL mp_expression_binding(uintptr_t address,unsigned wrapper,uint32_t type,
                                  unsigned callback_kind,MpExpressionBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MpExpressionBinding e={0};
    BOOL vars=wrapper==0x1848560u;unsigned dependent=type!=UINT32_MAX;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));e.address=address;
    if(!ld_pointer(address) || address>UINTPTR_MAX-0xC8u ||
       !am_binding_vector(address,0,96,0,&e.nested) ||
       !am_binding_vector(address+0x18u,vars?1u:0u,32,vars?1:0,&e.args) ||
       !am_binding_vector(address+0xA0u,vars?2u:0u,48,vars?2:0,&e.literals) ||
       !am_binding_vector(address+0xB8u,dependent,8,(int)dependent,&e.dependencies) ||
       !read_exact(address+0x34u,&e.passed,4) || e.passed ||
       !read_exact(address+0x38u,&e.kind,4) || e.kind!=(int32_t)callback_kind ||
       !read_exact(address+0x40u,&e.wrapper,8) || e.wrapper!=base+wrapper ||
       !read_exact(address+0x58u,&e.type,4) || e.type!=type ||
       !read_exact(address+0x5Cu,&e.flag,1) || e.flag!=(wrapper==0x236A370u?1u:0u) ||
       !read_exact(address+0x64u,&e.dependency,4) || e.dependency!=(dependent?0:-1)) return FALSE;
    if(dependent && (!read_exact(e.dependencies.array,&e.dependency_type,4) || e.dependency_type!=type)) return FALSE;
    if(vars) {
        e.argument=e.args.array;
        if(!ld_pointer(e.argument) || e.argument>UINTPTR_MAX-32u ||
           !read_exact(e.argument,&e.argument_type,4) || e.argument_type ||
           !read_exact(e.argument+4u,&e.argument_kind,4) || e.argument_kind!=1 ||
           !read_exact(e.argument+8u,&e.argument_wrapper,8) || e.argument_wrapper!=base+0xE301E0u ||
           !mp_literal_binding(e.literals.array,0,&e.literal[0]) ||
           !mp_literal_binding(e.literals.array+48u,1,&e.literal[1])) return FALSE;
    }
    *out=e;return TRUE;
}
static BOOL mp_callback_binding(uintptr_t at,uintptr_t button,unsigned wrapper,uint32_t type,
                                unsigned callback_kind,MpCallbackBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;MpCallbackBinding c={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));c.address=at;
    if(!ld_pointer(at) || at>UINTPTR_MAX-72u || !read_exact(at+0x40u,&c.callback,8) ||
       !ld_pointer(c.callback) || c.callback>UINTPTR_MAX-24u || !ach_vt(c.callback,0x630B4B0u) ||
       !read_exact(base+0x630B4B0u+0x10u,&c.function,8) || c.function!=base+0xE75C20u ||
       !read_exact(c.callback+8u,&c.owner,8) || c.owner!=button ||
       !read_exact(c.callback+0x10u,&expression,8) ||
       !mp_expression_binding(expression,wrapper,type,callback_kind,&c.expression)) return FALSE;
    *out=c;return TRUE;
}
static BOOL mp_binding_layout_current(const MapLayout *layout) {
    MapLayout current={0};
    return layout && mp_controls_snapshot(&current) &&
        !memcmp(&layout->proof,&current.proof,sizeof(current.proof)) &&
        !memcmp(layout->path,current.path,sizeof(MpPathNode)*MPP_RIGHT_PANEL) &&
        layout->back==current.back && layout->back_outer==current.back_outer &&
        layout->tab==current.tab && layout->tab_outer==current.tab_outer && layout->tab_caption==current.tab_caption;
}
static BOOL mp_button_binding_sample(const MapLayout *layout,unsigned kind,MpButtonBinding *out) {
    const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget,child=0;MpButtonBinding b={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if((kind!=MP_LIST && kind!=MP_BACK) || !mp_binding_layout_current(layout)) return FALSE;
    b.kind=kind;b.lobby_type=layout->proof.type;b.type=b.lobby_type;
    b.button=kind==MP_BACK?layout->back:layout->tab;b.target=layout->proof.model;
    if(kind==MP_LIST && (!read_exact(base+0x8416A04u,&b.type,4) || !b.type || b.type>0xFFFFu)) return FALSE;
    if(!ld_pointer(b.button) || b.button>UINTPTR_MAX-0xA20u || !ach_vt(b.button,BUTTON_VTABLE_RVA) ||
       !read_exact(b.button+0xA00u,&b.manager,8) || !ld_pointer(b.manager) ||
       b.manager>UINTPTR_MAX-0x178u || !ach_vt(b.manager,0x62FA988u) ||
       !read_exact(b.manager+0x88u,&b.single,8) || !read_exact(b.manager+0x10u,&b.confirm,8) ||
       !read_exact(b.manager+0x130u,&b.before,8) || b.before ||
       !read_exact(b.manager+0x170u,&b.pending,8) || b.pending) return FALSE;
    uintptr_t mode=kind==MP_BACK?b.confirm:b.single;
    if((kind==MP_BACK?b.single:b.confirm) || !ld_pointer(mode) || mode>UINTPTR_MAX-0x1Cu ||
       !ach_vt(mode,0x631D9B8u) || !read_exact(mode+0x10u,&b.mode_owner,8) || b.mode_owner!=b.button ||
       !read_exact(mode+0x18u,&b.descriptor,4) || b.descriptor) return FALSE;
    for(unsigned i=0;i<6;++i) if(!am_binding_vector(b.button+groups[i],0,72,0,&b.other[i])) return FALSE;
    if(!am_binding_vector(b.button+0xA08u,1,0x270,1,&b.actions)) return FALSE;
    b.action_record=b.actions.array;b.callback_count=kind==MP_BACK?2u:3u;
    if(!ld_pointer(b.action_record) || b.action_record>UINTPTR_MAX-0x270u ||
       !read_exact(b.action_record+0x268u,&b.action_tag,1) || b.action_tag ||
       !read_exact(b.action_record+0xD0u,&b.enabled,1) ||
       !read_exact(b.action_record+0xB4u,b.codes,12) || b.codes[0] || b.codes[1]!=(kind==MP_BACK?1u:0u) || b.codes[2] ||
       !read_exact(b.action_record+0xC0u,&b.side,8) || b.side ||
       !read_exact(b.action_record+0xC8u,&b.global,8) || b.global ||
       !am_binding_vector(b.action_record,b.callback_count,72,(int)b.callback_count,&b.callbacks) ||
       !am_binding_vector(b.action_record+0x20u,0,8,0,&b.contexts)) return FALSE;
    for(unsigned i=0;i<b.callback_count;++i) {
        unsigned wrapper=kind==MP_BACK?(i?0x791DD0u:0x236A370u):
            i==0?0x791DD0u:i==1?0x791E50u:0x1848560u;
        uint32_t type=wrapper==0x236A370u || wrapper==0x1848560u?b.type:UINT32_MAX;
        if(!mp_callback_binding(b.callbacks.array+(uintptr_t)i*72u,b.button,wrapper,type,
                               wrapper==0x236A370u?4u:3u,&b.callback[i])) return FALSE;
    }
    widget=b.button;
    while(b.depth<MP_PATH_LIMIT) {
        for(unsigned i=0;i<b.depth;++i) if(b.node[i].widget==widget) return FALSE;
        StBindingNode *n=&b.node[b.depth++];
        if(!st_binding_node(widget,child,b.type,n) || n->context!=layout->proof.context ||
           (n->flags&(8u|2u|16u)) || (n->redirect && n->redirect!=n->parent)) return FALSE;
        if(n->supplied) {
            if(b.resolved || widget!=layout->proof.owner) return FALSE;
            if(kind==MP_BACK) {if(n->value!=b.target) return FALSE;}
            else {if(!ld_pointer(n->value) || !ach_vt(n->value,0x6319598u)) return FALSE;b.target=n->value;}
            b.resolved=b.depth;
        }
        if(widget==layout->proof.owner) {
            if(!b.resolved || n->vtable!=base+UBER_WIDGET_VTABLE_RVA || n->data!=layout->proof.data ||
               n->records.array!=layout->proof.records.array || n->records.count!=layout->proof.records.count ||
               n->tag!=1 || n->supplied!=1 ||
               (kind==MP_BACK && n->record!=layout->proof.record)) return FALSE;
            *out=b;return TRUE;
        }
        if(!n->parent || (!child && !n->record)) return FALSE;
        child=widget;widget=n->parent;
    }
    return FALSE;
}
static BOOL mp_binding_matches(const MpButtonBinding *before,const MpButtonBinding *after) {
    return before && after && before->button && before->depth && before->resolved &&
        !memcmp(before,after,sizeof(*before));
}
static BOOL mp_button_binding(const MapLayout *layout,unsigned kind) {
    MpButtonBinding before={0},after={0};
    return mp_button_binding_sample(layout,kind,&before) && mp_button_binding_sample(layout,kind,&after) &&
        mp_binding_matches(&before,&after);
}
#endif
