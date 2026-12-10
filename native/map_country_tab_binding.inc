#ifndef EU5ACCESS_MAP_COUNTRY_TAB_BINDING
#define EU5ACCESS_MAP_COUNTRY_TAB_BINDING
/* Read-only complete bindings of the five actual GameLobby country tabs.
 * Wrapper order: Overview, Diplomacy, Info, Content, Description; one kind3
 * callback each, no arguments and one exact supplied GameLobby375 dependency.
 * The measured PID22292 tab path is stamped independently of the panel reader.
 * This does not establish enabled/focus/modal/picker readiness for activation
 * and never evaluates an expression or invokes a native callback.
 */
#define MPT_TAB_COUNT 5u
#define MPT_PATH_COUNT 10u
typedef struct MpCountryTabBinding {
    MpButtonBinding event;
    MpPathNode path[MPT_PATH_COUNT];
} MpCountryTabBinding;
static unsigned mpt_wrapper(unsigned tab) {
    static const unsigned wrappers[MPT_TAB_COUNT]={0xE2F9D0u,0xE2FA30u,0xE2FA50u,0xE2F9F0u,0xE2FA10u};
    return tab<MPT_TAB_COUNT?wrappers[tab]:0u;
}
static BOOL mpt_button_binding_sample(const MapDocument *doc,uintptr_t button,unsigned tab,
                                      MpCountryTabBinding *out) {
    const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    const unsigned vt[MPT_PATH_COUNT]={BUTTON_VTABLE_RVA,TESTER_ROW_VTABLE_RVA,
        UBER_WIDGET_VTABLE_RVA,0x630FE00u,0x630FE00u,UBER_WIDGET_VTABLE_RVA,
        0x630FE00u,0x630FE00u,UBER_WIDGET_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA};
    const unsigned counts[MPT_PATH_COUNT]={3u,5u,1u,3u,7u,2u,1u,1u,1u,18u};
    const unsigned slots[MPT_PATH_COUNT]={0u,tab,0u,2u,0u,0u,0u,0u,0u,0u};
    const uint32_t flags[MPT_PATH_COUNT]={0x4000u,0x4020u,0x4020u,0x4020u,
        0x4020u,0x4000u,0x4020u,0x4020u,0x6020u,0x6020u};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget=button,child=0;
    MpCountryTabBinding binding={0};MpButtonBinding *b=&binding.event;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || doc->count!=MP_ITEM_COUNT || tab>=MPT_TAB_COUNT ||
       !doc->vars.known || doc->vars.type!=375u || !ld_pointer(doc->vars.model) ||
       !doc->vars.record || !mp_document_current(doc) ||
       !ach_vt(doc->vars.model,0x6319598u)) return FALSE;
    b->button=button;b->target=doc->vars.model;b->type=375u;b->lobby_type=doc->layout.proof.type;
    b->kind=tab;b->callback_count=1u;
    if(!ld_pointer(button) || button>UINTPTR_MAX-0xA20u || !ach_vt(button,BUTTON_VTABLE_RVA) ||
       !read_exact(button+0xA00u,&b->manager,8) || !ld_pointer(b->manager) ||
       b->manager>UINTPTR_MAX-0x178u || !ach_vt(b->manager,0x62FA988u) ||
       !read_exact(b->manager+0x88u,&b->single,8) || !read_exact(b->manager+0x10u,&b->confirm,8) || b->confirm ||
       !read_exact(b->manager+0x130u,&b->before,8) || b->before ||
       !read_exact(b->manager+0x170u,&b->pending,8) || b->pending ||
       !ld_pointer(b->single) || b->single>UINTPTR_MAX-0x1Cu || !ach_vt(b->single,0x631D9B8u) ||
       !read_exact(b->single+0x10u,&b->mode_owner,8) || b->mode_owner!=button ||
       !read_exact(b->single+0x18u,&b->descriptor,4) || b->descriptor) return FALSE;
    for(unsigned i=0;i<6u;++i) if(!am_binding_vector(button+groups[i],0u,72,0,&b->other[i])) return FALSE;
    if(!am_binding_vector(button+0xA08u,1u,0x270,1,&b->actions)) return FALSE;
    b->action_record=b->actions.array;
    if(!ld_pointer(b->action_record) || b->action_record>UINTPTR_MAX-0x270u ||
       !read_exact(b->action_record+0x268u,&b->action_tag,1) || b->action_tag ||
       !read_exact(b->action_record+0xD0u,&b->enabled,1) ||
       !read_exact(b->action_record+0xB4u,b->codes,12) || b->codes[0] || b->codes[1] || b->codes[2] ||
       !read_exact(b->action_record+0xC0u,&b->side,8) || b->side ||
       !read_exact(b->action_record+0xC8u,&b->global,8) || b->global ||
       !am_binding_vector(b->action_record,1u,72,1,&b->callbacks) ||
       !am_binding_vector(b->action_record+0x20u,0u,8,0,&b->contexts) ||
       !mp_callback_binding(b->callbacks.array,button,mpt_wrapper(tab),375u,3u,&b->callback[0])) return FALSE;
    for(unsigned i=0;i<MPT_PATH_COUNT;++i) {
        for(unsigned j=0;j<i;++j) if(b->node[j].widget==widget) return FALSE;
        StBindingNode *n=&b->node[i];
        if(!st_binding_node(widget,child,375u,n) || n->context!=doc->layout.proof.context ||
           (n->redirect && n->redirect!=n->parent) ||
           !mp_path_node(widget,n->parent,doc->layout.proof.context,vt[i],counts[i],&binding.path[i]) ||
           n->flags!=flags[i] || binding.path[i].flags!=flags[i] ||
           (i && n->child_index!=(int32_t)slots[i])) return FALSE;
        b->depth=i+1u;
        if(n->supplied) {
            if(b->resolved || widget!=doc->layout.proof.owner || n->value!=b->target) return FALSE;
            b->resolved=b->depth;
        }
        if(i==6u && !object_name_is(widget,"lobby_left_panel")) return FALSE;
        if(i==MPT_PATH_COUNT-1u) {
            if(widget!=doc->layout.proof.owner || !b->resolved || n->vtable!=base+UBER_WIDGET_VTABLE_RVA ||
               n->data!=doc->layout.proof.data || n->records.array!=doc->layout.proof.records.array ||
               n->records.count!=doc->layout.proof.records.count || n->tag!=1u || n->supplied!=1u ||
               n->record!=doc->vars.record || !mp_document_current(doc)) return FALSE;
            *out=binding;return TRUE;
        }
        if(!ld_pointer(n->parent) || (!child && !n->record)) return FALSE;
        child=widget;widget=n->parent;
    }
    return FALSE;
}
static BOOL mpt_binding_matches(const MpCountryTabBinding *before,const MpCountryTabBinding *after) {
    return before && after && before->event.callback_count==1u && before->event.depth==MPT_PATH_COUNT &&
        before->event.kind<MPT_TAB_COUNT && mp_binding_matches(&before->event,&after->event) &&
        !memcmp(before->path,after->path,sizeof(before->path));
}
static BOOL mpt_button_binding(const MapDocument *doc,uintptr_t button,unsigned tab) {
    MpCountryTabBinding before={0},after={0};
    return mpt_button_binding_sample(doc,button,tab,&before) && mpt_button_binding_sample(doc,button,tab,&after) &&
        mpt_binding_matches(&before,&after);
}
#endif
