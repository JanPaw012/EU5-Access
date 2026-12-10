#ifndef EU5ACCESS_MAP_START_BINDING
#define EU5ACCESS_MAP_START_BINDING
/* Read-only single-player/postpreparation start event, not host StartLobbyGame.
 * The full ordered action is HideRules, HideMods, Vars.Clear('tab'),
 * LobbyView.ControlSelected, GameLobby.Ready. Binding does not grant enabled,
 * CanJoin, focus, modal, confirmation or native HWND execution permission.
 * Two fixed owner slots are sampled; exactly one measured visible path must
 * exist. No selection by pointer order and no fallback to an unrelated button.
 */
#define MPS_CALLBACK_COUNT 5u
typedef struct MpStartBinding {
    uintptr_t button,caption,target,game_lobby,manager,single,confirm,before,pending,mode_owner;
    uintptr_t action_record,side,global;
    AmBindingVector actions,callbacks,contexts,other[6];
    uint32_t descriptor,codes[3],lobby_type,game_type;
    unsigned active_slot,resolved[2];
    unsigned char enabled,action_tag;
    MpCallbackBinding callback[MPS_CALLBACK_COUNT];
    MpPathNode path[2][3];
    StBindingNode node[2][3];
} MpStartBinding;
static BOOL mps_clear_expression_binding(uintptr_t address,MpExpressionBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MpExpressionBinding e={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));e.address=address;
    if(!ld_pointer(address) || address>UINTPTR_MAX-0xC8u ||
       !am_binding_vector(address,0u,96,0,&e.nested) ||
       !am_binding_vector(address+0x18u,1u,32,1,&e.args) ||
       !am_binding_vector(address+0xA0u,1u,48,1,&e.literals) ||
       !am_binding_vector(address+0xB8u,1u,8,1,&e.dependencies) ||
       !read_exact(address+0x34u,&e.passed,4) || e.passed ||
       !read_exact(address+0x38u,&e.kind,4) || e.kind!=3 ||
       !read_exact(address+0x40u,&e.wrapper,8) || e.wrapper!=base+0x1848580u ||
       !read_exact(address+0x58u,&e.type,4) || e.type!=375u ||
       !read_exact(address+0x5Cu,&e.flag,1) || e.flag ||
       !read_exact(address+0x64u,&e.dependency,4) || e.dependency ||
       !read_exact(e.dependencies.array,&e.dependency_type,4) || e.dependency_type!=375u) return FALSE;
    e.argument=e.args.array;
    if(!ld_pointer(e.argument) || e.argument>UINTPTR_MAX-32u ||
       !read_exact(e.argument,&e.argument_type,4) || e.argument_type ||
       !read_exact(e.argument+4u,&e.argument_kind,4) || e.argument_kind!=1 ||
       !read_exact(e.argument+8u,&e.argument_wrapper,8) || e.argument_wrapper!=base+0xE301E0u ||
       !mp_literal_binding(e.literals.array,0u,&e.literal[0])) return FALSE;
    *out=e;return TRUE;
}
static BOOL mps_clear_callback_binding(uintptr_t at,uintptr_t button,MpCallbackBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;MpCallbackBinding c={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));c.address=at;
    if(!ld_pointer(at) || at>UINTPTR_MAX-72u || !read_exact(at+0x40u,&c.callback,8) ||
       !ld_pointer(c.callback) || c.callback>UINTPTR_MAX-24u || !ach_vt(c.callback,0x630B4B0u) ||
       !read_exact(base+0x630B4B0u+0x10u,&c.function,8) || c.function!=base+0xE75C20u ||
       !read_exact(c.callback+8u,&c.owner,8) || c.owner!=button ||
       !read_exact(c.callback+0x10u,&expression,8) ||
       !mps_clear_expression_binding(expression,&c.expression)) return FALSE;
    *out=c;return TRUE;
}
static BOOL mps_start_paths(const MapDocument *doc,MpStartBinding *out) {
    MpPathNode owner={0};unsigned visible=0u;
    if(!doc || !out || !mp_path_node(doc->layout.proof.owner,doc->layout.proof.layer,
        doc->layout.proof.context,UBER_WIDGET_VTABLE_RVA,18u,&owner) ||
       memcmp(&owner,&doc->layout.path[MPP_OWNER],sizeof(owner))) return FALSE;
    for(unsigned mode=0;mode<2u;++mode) {
        MpPathNode *path=out->path[mode];
        if(!mp_path_node(owner.child[8u+mode],owner.address,owner.context,UBER_WIDGET_VTABLE_RVA,5u,&path[0]) ||
           !mp_path_node(path[0].child[2],path[0].address,owner.context,BUTTON_VTABLE_RVA,1u,&path[1]) ||
           !mp_path_node(path[1].child[0],path[1].address,owner.context,TEXT_VTABLE_RVA,0u,&path[2])) return FALSE;
        if(path[0].flags==0x24020u && path[1].flags==0x24000u && path[2].flags==0x6020u) {
            ++visible;out->active_slot=8u+mode;out->button=path[1].address;out->caption=path[2].address;
        } else if(path[0].flags!=0x24038u || path[1].flags!=0x24018u || path[2].flags!=0x6028u) return FALSE;
    }
    return visible==1u;
}
static BOOL mps_button_binding_sample(const MapDocument *doc,MpStartBinding *out) {
    const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    const unsigned wrappers[5]={0x791DD0u,0x791E50u,0x1848580u,0x2369A30u,0xE2F930u};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MpStartBinding b={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || doc->count!=MP_ITEM_COUNT || !doc->vars.known ||
       doc->vars.type!=375u || doc->layout.proof.type!=1297u || !ld_pointer(doc->vars.model) ||
       !doc->vars.record || !mp_document_current(doc) || !ach_vt(doc->vars.model,0x6319598u) ||
       !mps_start_paths(doc,&b)) return FALSE;
    b.target=doc->layout.proof.model;b.game_lobby=doc->vars.model;b.lobby_type=1297u;b.game_type=375u;
    if(!ld_pointer(b.button) || b.button>UINTPTR_MAX-0xA20u ||
       !read_exact(b.button+0xA00u,&b.manager,8) || !ld_pointer(b.manager) ||
       b.manager>UINTPTR_MAX-0x178u || !ach_vt(b.manager,0x62FA988u) ||
       !read_exact(b.manager+0x88u,&b.single,8) || !read_exact(b.manager+0x10u,&b.confirm,8) || b.confirm ||
       !read_exact(b.manager+0x130u,&b.before,8) || b.before ||
       !read_exact(b.manager+0x170u,&b.pending,8) || b.pending ||
       !ld_pointer(b.single) || b.single>UINTPTR_MAX-0x1Cu || !ach_vt(b.single,0x631D9B8u) ||
       !read_exact(b.single+0x10u,&b.mode_owner,8) || b.mode_owner!=b.button ||
       !read_exact(b.single+0x18u,&b.descriptor,4) || b.descriptor) return FALSE;
    for(unsigned i=0;i<6u;++i) if(!am_binding_vector(b.button+groups[i],0u,72,0,&b.other[i])) return FALSE;
    if(!am_binding_vector(b.button+0xA08u,1u,0x270,1,&b.actions)) return FALSE;
    b.action_record=b.actions.array;
    if(!ld_pointer(b.action_record) || b.action_record>UINTPTR_MAX-0x270u ||
       !read_exact(b.action_record+0x268u,&b.action_tag,1) || b.action_tag ||
       !read_exact(b.action_record+0xD0u,&b.enabled,1) ||
       !read_exact(b.action_record+0xB4u,b.codes,12) || b.codes[0] || b.codes[1] || b.codes[2] ||
       !read_exact(b.action_record+0xC0u,&b.side,8) || b.side ||
       !read_exact(b.action_record+0xC8u,&b.global,8) || b.global ||
       !am_binding_vector(b.action_record,5u,72,5,&b.callbacks) ||
       !am_binding_vector(b.action_record+0x20u,0u,8,0,&b.contexts)) return FALSE;
    for(unsigned i=0;i<5u;++i) {
        uintptr_t at=b.callbacks.array+(uintptr_t)i*72u;
        if(i==2u) {if(!mps_clear_callback_binding(at,b.button,&b.callback[i])) return FALSE;}
        else if(!mp_callback_binding(at,b.button,wrappers[i],i==3u?1297u:i==4u?375u:UINT32_MAX,
                                     3u,&b.callback[i])) return FALSE;
    }
    for(unsigned type_index=0;type_index<2u;++type_index) {
        uint32_t type=type_index?1297u:375u;uintptr_t expected=type_index?b.target:b.game_lobby;
        uintptr_t record=type_index?doc->layout.proof.record:doc->vars.record;
        uintptr_t widget=b.button,child=0;
        for(unsigned depth=0;depth<3u;++depth) {
            StBindingNode *n=&b.node[type_index][depth];
            if(!st_binding_node(widget,child,type,n) || n->context!=doc->layout.proof.context ||
               (n->flags&(8u|2u|16u)) || (n->redirect && n->redirect!=n->parent)) return FALSE;
            unsigned active=b.active_slot-8u;
            if(depth<2u) {
                if(widget!=b.path[active][1u-depth].address || n->flags!=b.path[active][1u-depth].flags ||
                   (depth==1u && n->child_index!=2)) return FALSE;
            } else if(widget!=doc->layout.proof.owner || n->child_index!=(int32_t)b.active_slot ||
                      n->flags!=0x6020u || n->vtable!=base+UBER_WIDGET_VTABLE_RVA ||
                      n->data!=doc->layout.proof.data || n->records.array!=doc->layout.proof.records.array ||
                      n->records.count!=doc->layout.proof.records.count || n->record!=record ||
                      n->tag!=1u || n->supplied!=1u) return FALSE;
            if(n->supplied) {
                if(b.resolved[type_index] || depth!=2u || n->value!=expected) return FALSE;
                b.resolved[type_index]=depth+1u;
            }
            if(depth<2u) {
                if(!ld_pointer(n->parent) || (!child && !n->record)) return FALSE;
                child=widget;widget=n->parent;
            }
        }
        if(b.resolved[type_index]!=3u) return FALSE;
    }
    if(!mp_document_current(doc)) return FALSE;
    *out=b;return TRUE;
}
static BOOL mps_binding_matches(const MpStartBinding *before,const MpStartBinding *after) {
    return before && after && before->button && before->caption && before->callbacks.count==5 &&
        (before->active_slot==8u || before->active_slot==9u) && before->resolved[0]==3u && before->resolved[1]==3u &&
        !memcmp(before,after,sizeof(*before));
}
static BOOL mps_button_binding(const MapDocument *doc) {
    MpStartBinding before={0},after={0};
    return mps_button_binding_sample(doc,&before) && mps_button_binding_sample(doc,&after) &&
        mps_binding_matches(&before,&after);
}
#endif
