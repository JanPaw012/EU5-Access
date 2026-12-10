/* Exact DB67 native providers. These are reachable only from the HWND actor
 * of the isolated stage. No C0DB RVA, direct model execute or input injection. */
#include "db67_native_preflight.inc"
#include "db67_propagation_metadata.inc"
#include "db67_animation_contract_growth.inc"
#include "db67_stage_picker_point.inc"
#ifndef S67_NATIVE_PRIMARY_EVENT_RVA
#define S67_NATIVE_PRIMARY_EVENT_RVA 0xA0B7AD0u
#define S67_NATIVE_PRIMARY_BLOCKED_RVA 0xA0B7BF0u
#define S67_NATIVE_PRIMARY_PRESS_RVA 0x73DE750u
#define S67_NATIVE_PRIMARY_RELEASE_RVA 0x73DE9A0u
#define S67_NATIVE_RECT_TO_SCREEN_RVA 0x90C5500u
#define S67_NATIVE_SCREEN_TO_LOCAL_RVA 0x90C5340u
#define S67_NATIVE_CHILD_POINT_RVA 0x90C5200u
#define S67_NATIVE_PICK_RVA 0x90C9400u
#endif
_Static_assert(sizeof(MenuPrimaryEvent)==0x28,"DB67 primary event size");
_Static_assert(offsetof(MenuPrimaryEvent,point)==8,"DB67 primary point");
_Static_assert(offsetof(MenuPrimaryEvent,button)==0x14,"DB67 primary button");
_Static_assert(offsetof(MenuPrimaryEvent,original)==0x20,"DB67 primary original");
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
static BOOL s67d_unmanaged_ready(const S67Request *r) {
    Db67ModeTarget target=s67_mode_target(r);
    Db67ModeOps ops=s67_mode_ops(r);
    Db67ModeTls tls,after;
    Db67ModeInput input,input_after;
    uintptr_t current=0;
    uint32_t mask=0;
    unsigned char blocked=1;
    return s67_actor_current(r) && !db67_mode_tls(&ops,&target,&tls) &&
        !db67_mode_input(&ops,&target,&input) &&
        ops.current_gui(ops.opaque,target.image_base+DB67_MODE_CURRENT_GUI_RVA,&current) && current==tls.context &&
        ops.input_mask(ops.opaque,target.image_base+DB67_MODE_INPUT_MASK_RVA,&mask) && !(mask&~7u) &&
        db67_mode_read(&ops,target.image_base+DB67_MODE_GLOBAL_BLOCK_RVA,&blocked,1) && !blocked &&
        !db67_mode_tls(&ops,&target,&after) && db67_mode_tls_equal(&tls,&after) &&
        !db67_mode_input(&ops,&target,&input_after) && db67_mode_input_equal(&input,&input_after) &&
        s67_actor_current(r);
}
#endif
static BOOL s67d_runtime_ready(const S67Request *r) {
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(s67_settings_unmanaged(r->operation))return s67d_unmanaged_ready(r);
#endif
    Db67ModeTarget target=s67_mode_target(r);Db67ModeOps ops=s67_mode_ops(r);
    Db67ModeTls tls;Db67ModeBinding binding;Db67ModeInput input;
    return s67_actor_current(r) && !db67_mode_tls(&ops,&target,&tls) &&
        !db67_mode_binding(&ops,&target,&binding) && !db67_mode_input(&ops,&target,&input) &&
        !db67_mode_guard(&ops,&target,&tls,&binding,&input) && s67_actor_current(r);
}
static BOOL s67d_slots(const S67Target *target) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,function=0;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(target->entry_id==S67_SETTINGS_CHECKBOX)
        return target->callback && target->setting &&
            read_exact(target->button,&vt,8) && vt==base+S67_PICK_CHECK_RVA &&
            read_exact(vt+0x68,&function,8) && function==base+S67_NATIVE_PRIMARY_EVENT_RVA &&
            read_exact(vt+0x108,&function,8) && function==base+0xA0FBC80u &&
            read_exact(vt+0x110,&function,8) && function==base+0xA0FBDC0u;
#endif
    if(!read_exact(target->button,&vt,8) || vt!=base+DB67_VT_BUTTON_RVA)return FALSE;
    static const unsigned slots[3]={0x68,0x108,0x110};
    static const unsigned methods[3]={S67_NATIVE_PRIMARY_EVENT_RVA,S67_NATIVE_PRIMARY_PRESS_RVA,S67_NATIVE_PRIMARY_RELEASE_RVA};
    for(unsigned i=0;i<3;++i)if(!read_exact(vt+slots[i],&function,8) || function!=base+methods[i])return FALSE;
#ifdef S67_NATIVE_REQUIRE_CAPTION_LINK
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    if(s67_settings_action(target->entry_id))return target->callback && target->expression;
#endif
    uintptr_t caption=0;
    if(!read_exact(target->button+DB67_BUTTON_CAPTION_OFFSET,&caption,8) || caption!=target->textbox)return FALSE;
#endif
    return TRUE;
}
static BOOL s67d_material(const Db67NativeWidgetMetadata *widget) {
    return widget->material && widget->material_mask_observed==1u && !widget->material_mask238 &&
        (!widget->cache.mapped || !widget->cache.excluded);
}

#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
static BOOL s67d_settings_observer(const S67Request *r,uintptr_t observer) {
    if(!observer)return TRUE;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,resolve=0;
    return s67_settings_action(r->operation) && r->operation!=S67_SETTINGS_TAB &&
        read_exact(observer,&vt,8) && vt==base+0xCE4B228u &&
        read_exact(vt+8,&resolve,8) && resolve==base+0x84D08E0u;
}

static _Thread_local const char *s67d_settings_refusal;
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
static BOOL s67d_unmanaged_metadata(const S67Request *r,BOOL before_press) {
    static const unsigned offsets[]={0x468,0x2C8,0x508,0x2E8,0x3C8,0x308};
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),button=r->target.button;
    const unsigned widget_type=r->operation==S67_SETTINGS_CHECKBOX?S67_PICK_CHECK_RVA:DB67_VT_BUTTON_RVA;
    Db67NativeReadOps ops={NULL,s67p_read};
    DnpLedger ledger={.ops=&ops};
    Db67NativeWidgetTarget target={base,button,r->target.context,base+widget_type};
    Db67NativeWidgetMetadata widget={0};
    Db67NativeEventMetadata events={0};
    Db67NativePolicy policy={0};
    unsigned char state=0;
    uint32_t mask=0,blocked[2];
    if(!s67_settings_unmanaged(r->operation) || !s67d_slots(&r->target) ||
       !dnp_widget(&ledger,&target,&widget) || widget.method58!=base+DB67_NATIVE_BUTTON_CONTAINS_RVA ||
       !s67d_material(&widget) || !dnp_event_metadata(&ledger,base,button,&widget,&events) ||
       !s67d_settings_observer(r,events.click_observer8d0) || !dnp_policy(&ledger,base,&policy) ||
       !dnp_read(&ledger,button+0x8F0,&state,1) || (before_press && (!(state&1u) || (state&12u))) ||
       !dnp_read(&ledger,button+0x8E8,&mask,4) || !(mask&1u) ||
       !dnp_read(&ledger,button+0x8E0,blocked,8) || blocked[0] || blocked[1])return FALSE;
    for(unsigned i=0;i<sizeof(offsets)/sizeof(offsets[0]);++i){
        Db67NativeList list={0};
        const BOOL checkbox=r->operation==S67_SETTINGS_CHECKBOX;
        const BOOL paired=checkbox && r->target.callback==r->target.expression+0x50u;
        const unsigned expected=i==5u?(paired?2u:1u):0u;
        if(!dnp_list(&ledger,base,button+offsets[i],&list) || (unsigned)list.vector.count!=expected ||
           list.iterator || list.end>(int)expected ||
           (expected && list.callback[expected-1u].pointer!=r->target.callback) ||
           (expected==2u && (list.vector.array!=r->target.expression ||
             list.callback[0].pointer!=r->target.expression+8u ||
             !r52_settings_checkbox_aux(button,r->target.expression))))return FALSE;
    }
    if(r->operation==S67_SETTINGS_CHECKBOX){
        Db67NativeList alternate={0};
        uintptr_t observer=0;
        if(!dnp_read(&ledger,button+0x8D8,&observer,8) || observer ||
           !dnp_list(&ledger,base,button+0x368,&alternate) ||
           alternate.vector.count || alternate.iterator || alternate.end ||
           !dnp_list(&ledger,base,button+0x388,&alternate) ||
           alternate.vector.count || alternate.iterator || alternate.end)return FALSE;
    }
    return dnp_final(&ledger);
}
#endif
/* Only the measured kind0 primary press/release path: one Textbox leaf in
 * menu, or Textbox+inner Button leaves in Back, seven non-PushButton parents.
 * The caller's RDS scope joins this proof to the rest of native preflight. */
static BOOL s67d_propagation(const S67Request *r,Db67PropagationMetadata *out) {
    SecureZeroMemory(out,sizeof(*out));
    const S67Target *saved=&r->target;uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!rds_current || (r->operation!=S67_OPEN_CREDITS && r->operation!=S67_BACK_CREDITS) ||
       saved->entry_id!=r->operation || saved->depth!=9 ||
       saved->chain[0].address!=saved->textbox || saved->chain[0].parent!=saved->button ||
       saved->chain[0].vtable!=base+DB67_VT_TEXT_RVA || saved->chain[1].address!=saved->button ||
       saved->chain[1].vtable!=base+DB67_VT_BUTTON_RVA || saved->chain[8].address!=saved->root ||
       saved->chain[8].parent || (r->operation==S67_OPEN_CREDITS && saved->inner) ||
       (r->operation==S67_BACK_CREDITS && !saved->inner))return FALSE;
    Db67PropagationTarget target={.image_base=base,.button=saved->button,.textbox=saved->textbox,
        .inner=saved->inner,.context=saved->context,.entry_id=saved->entry_id};
    for(unsigned i=0;i<8;++i)if(saved->chain[i].parent!=saved->chain[i+1u].address)return FALSE;
    for(unsigned i=0;i<DB67_PROPAGATION_ANCESTORS;++i)target.ancestors[i]=saved->chain[i+2u].address;
    Db67NativeReadOps ops={NULL,s67p_read};
    if(db67_propagation_check(&ops,&target,out)!=DB67_PROPAGATION_OBSERVED)return FALSE;
    for(unsigned i=0;i<DB67_PROPAGATION_ANCESTORS;++i){
        const Link *link=&saved->chain[i+2u];const Db67PropagationNode *fresh=&out->ancestors[i];
        if(fresh->address!=link->address || fresh->parent!=link->parent || fresh->vtable!=link->vtable){
            SecureZeroMemory(out,sizeof(*out));return FALSE;
        }
    }
    return TRUE;
}
static BOOL s67d_metadata(const S67Request *r,BOOL before_press,const Db67AnimationSource *expected,Db67AnimationSource *source) {
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(s67_widget_value_action(r->operation)){
        const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        Db67NativeWidgetTarget target={base,r->target.button,r->target.context,base+DB67_VT_BUTTON_RVA};
        Db67NativeReadOps ops={NULL,s67p_read};
        Db67NativeWidgetMetadata widget;
        return r->target.setting && s67d_slots(&r->target) &&
            db67_native_widget_check(&ops,&target,&widget)==DB67_NATIVE_METADATA_OBSERVED &&
            widget.method58==base+DB67_NATIVE_BUTTON_CONTAINS_RVA && s67d_material(&widget);
    }
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(s67_settings_unmanaged(r->operation))return s67d_unmanaged_metadata(r,before_press);
#endif
    Db67NativeReadOps ops={NULL,s67p_read};
    Db67NativePreflightTarget target={s67_mode_target(r),r->target.context,r->target.inner};
    Db67NativePreflightMetadata metadata;Db67PropagationMetadata propagation;
    if(db67_native_preflight_check(&ops,&target,&metadata)!=DB67_NATIVE_METADATA_OBSERVED ||
       !s67d_slots(&r->target) || !s67d_material(&metadata.widget) ||
       (r->target.inner && !s67d_material(&metadata.inner)) || metadata.before.pointer || metadata.pending ||
       !(metadata.primary_mask&1u) || metadata.blocked_masks[0] || metadata.blocked_masks[1])return FALSE;
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    /* A regular button with one action-tooltip descriptor. The native
     * event decides its animation and propagation through the matched graph. */
    if(s67_settings_action(r->operation)){
        if(!s67d_settings_observer(r,metadata.events.click_observer8d0) ||
           (before_press && (!(metadata.state&1u) || (metadata.state&12u))))
            return FALSE;
        for(unsigned i=0;i<6;++i)
            if(metadata.lists[i].vector.count || metadata.lists[i].iterator || metadata.lists[i].end)return FALSE;
        return TRUE;
    }
#endif
    if(!s67d_propagation(r,&propagation) || propagation.outer_state.state8f0!=metadata.state ||
       propagation.outer_state.propagate8f8!=metadata.events.propagate8f8 || metadata.events.click_observer8d0 ||
       metadata.events.cache_route<DB67_EVENT_CACHE_NULL || metadata.events.cache_route>DB67_EVENT_CACHE_INDICES)return FALSE;
    Db67AnimationTarget animation_target={(uintptr_t)GetModuleHandleW(NULL),r->target.button,r->target.context,r->target.chain[1].parent,r->operation};
    Db67AnimationResult animation;
    if(metadata.events.cache_route!=DB67_EVENT_CACHE_INDICES ||
       db67_animation_check(&ops,&animation_target,before_press?DB67_ANIMATION_INITIAL:DB67_ANIMATION_RELEASE,expected,&animation)!=DB67_ANIMATION_READY)return FALSE;
    if(source)*source=animation.source;
    if(before_press && (!(metadata.state&1u) || (metadata.state&12u)))return FALSE;
    for(unsigned i=0;i<6;++i)if(metadata.lists[i].vector.count || metadata.lists[i].iterator || metadata.lists[i].end)return FALSE;
    return TRUE;
}
static BOOL s67d_validate(const S67Request *r,S67Target *current,const Db67AnimationSource *expected,Db67AnimationSource *source) {
    if(!source)return FALSE;SecureZeroMemory(source,sizeof(*source));
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    s67d_settings_refusal=NULL;
#endif
    if(!s67_actor_current(r))return FALSE;
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    if(s67_settings_action(r->operation)){
        s67d_settings_refusal="settings_binding_refused";
#ifdef EU5ACCESS_5D52_MENU_REPAIR
        if(s67_menu_open_action(r->operation)){
            if(!r52_menu_open_current(r,current))return FALSE;
        }else
#endif
        if(!r52_settings_target_current(r,current))return FALSE;
        s67d_settings_refusal="settings_event_metadata_refused";
    }else
#endif
    if(!s67_target_current(r,current))return FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL okay=s67d_metadata(r,TRUE,expected,source);
    okay=rds_finish(scope,okay);
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    if(okay && s67_settings_action(r->operation))s67d_settings_refusal="settings_runtime_input_refused";
#endif
    okay=okay && s67d_runtime_ready(r);
    if(!okay)SecureZeroMemory(source,sizeof(*source));return okay;
}
/* Identity after press deliberately ignores pressed/hover flags. Caption,
 * ancestry, model owner, active surfaces and modal/focus gates remain fresh. */
static BOOL s67d_identity(const S67Request *r,const Db67AnimationSource *source) {
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    if(s67_settings_action(r->operation)){
        S67Target fresh;
#ifdef EU5ACCESS_5D52_MENU_REPAIR
        if(s67_menu_open_action(r->operation)){
            if(!r52_menu_open_current(r,&fresh))return FALSE;
        }else
#endif
        if(!r52_settings_target_current(r,&fresh))return FALSE;
        RdsScope *proof=rds_begin();if(!proof)return FALSE;
        return rds_finish(proof,s67d_metadata(r,FALSE,source,NULL)) && s67d_runtime_ready(r);
    }
#endif
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    const S67Target *saved=&r->target;Link chain[32];unsigned depth=0;
    S67Target current=*saved;S67Surface surface;WCHAR label[64]={0};
    uintptr_t vt=0,context=0,children[256];uint32_t count=0;BOOL okay=FALSE;
    if(!s67r_chain(saved->textbox,saved->context,saved->root,TRUE,chain,&depth) || depth!=saved->depth)goto done;
    for(unsigned i=0;i<depth;++i)if(chain[i].address!=saved->chain[i].address || chain[i].parent!=saved->chain[i].parent ||
        chain[i].vtable!=saved->chain[i].vtable)goto done;
    if(chain[0].vtable!=(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_TEXT_RVA ||
       !gui_tree_children(saved->button,children,&count) || count!=(saved->inner?2u:1u))goto done;
    unsigned text_matches=0,inner_matches=0;
    for(unsigned i=0;i<count;++i){text_matches+=children[i]==saved->textbox;inner_matches+=saved->inner && children[i]==saved->inner;}
    if(text_matches!=1 || (saved->inner && inner_matches!=1))goto done;
    if(saved->inner && (!read_exact(saved->inner,&vt,8) || vt!=(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_BUTTON_RVA ||
        !read_exact(saved->inner+0xE0,&context,8) || context!=saved->context))goto done;
    if(!s67r_label(saved->textbox,r->operation==8?label_texts[8]:"Wstecz",label) || wcscmp(label,saved->label) ||
       !s67r_roots(&r->menu) || !s67r_contexts(&r->menu,&current) || current.special!=saved->special ||
       !s67r_model(&current) || current.manager!=saved->manager || current.single!=saved->single || current.confirm!=saved->confirm ||
       !s67r_surface(&r->menu,&surface) || !s67_surface_same_identity(&surface,&r->before) ||
       surface.view.state!=r->before.view.state || surface.document.state!=r->before.document.state || !s67d_metadata(r,FALSE,source,NULL))goto done;
    okay=TRUE;
 done:SecureZeroMemory(label,sizeof(label));return rds_finish(scope,okay) && s67d_runtime_ready(r);
}
static BOOL s67d_geometry(const S67Request *r,uintptr_t widget,float *out,const float *in,BOOL rectangle) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);typedef float *(*Geometry)(uintptr_t,float *,const float *);
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    Link chain[32];unsigned depth=0;
    BOOL geometry=s67r_geometry_chain(&r->menu,widget,chain,&depth);
    for(unsigned i=0;geometry && i<depth;++i) {
        float scale[2];geometry=s67p_geometry(chain[i].address) && read_exact(chain[i].address+0x118,scale,8);
        if(geometry && chain[i].parent)geometry=isfinite(scale[0]*scale[1]) && scale[0]*scale[1]>0.0f;
    }
    if(!rds_finish(scope,geometry) || !s67d_runtime_ready(r))return FALSE;
    Geometry function=(Geometry)(base+(rectangle?S67_NATIVE_RECT_TO_SCREEN_RVA:S67_NATIVE_SCREEN_TO_LOCAL_RVA));
    __try {if(function(widget,out,in)!=out)return FALSE;}
    __except(EXCEPTION_EXECUTE_HANDLER){InterlockedExchange(&s67_actor_disabled,1);return FALSE;}
    for(unsigned i=0;i<(rectangle?4u:2u);++i)if(!isfinite(out[i]))return FALSE;
    return s67_actor_current(r);
}
static BOOL s67d_point_current(void *opaque){return s67_actor_current((const S67Request *)opaque);}
static BOOL s67d_child_point(void *opaque,uintptr_t widget,const float in[2],float out[2]) {
    const S67Request *r=opaque;typedef float *(*Transform)(uintptr_t,float *,const float *);
    if(!s67_actor_current(r) || rds_current)return FALSE;
    __try {if(((Transform)((uintptr_t)GetModuleHandleW(NULL)+S67_NATIVE_CHILD_POINT_RVA))(widget,out,in)!=out)return FALSE;}
    __except(EXCEPTION_EXECUTE_HANDLER){InterlockedExchange(&s67_actor_disabled,1);return FALSE;}
    return isfinite(out[0]) && isfinite(out[1]) && s67_actor_current(r);
}
static BOOL s67d_native_pick(const S67Request *r,uintptr_t root,const float point[2],uintptr_t *out) {
    float local[2];*out=0;
    if(!s67d_geometry(r,root,local,point,FALSE) || !s67d_runtime_ready(r))return FALSE;
    uintptr_t context=0;RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL bound=read_exact(root+0xE0,&context,8);
    if(!rds_finish(scope,bound))return FALSE;
    S67PointOps path={(void *)r,s67d_point_current,s67d_child_point};
    if(!s67_pick_point_tree(root,context,local,&path) || !s67d_runtime_ready(r))return FALSE;
    typedef uintptr_t (*Pick)(uintptr_t,const float *,uint64_t,unsigned char,unsigned char);
    __try {*out=((Pick)((uintptr_t)GetModuleHandleW(NULL)+S67_NATIVE_PICK_RVA))(root,local,UINT64_MAX,0,0);}
    __except(EXCEPTION_EXECUTE_HANDLER){InterlockedExchange(&s67_actor_disabled,1);return FALSE;}
    return s67_actor_current(r);
}
static BOOL s67d_pick(const S67Request *r,float point[2]) {
    const S67Target *target=&r->target;float size[2],rect[4]={0},screen[4];
    uintptr_t others[2]={0},contexts[2]={0};unsigned other_count=0;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL okay=FALSE;
    if(!read_exact(target->button+0x130,size,8) || !(size[0]>0 && size[0]<8192 && size[1]>0 && size[1]<8192))goto graph_done;
    for(unsigned i=0;i<2;++i){uintptr_t root=r->menu.found.tool_dialogs[i].parent,context=0,special=0;
        if(!read_exact(root+0xE0,&context,8))goto graph_done;if(context==target->context)continue;
        if(!s67r_tooltip_root(&r->menu,i,&special,&context))goto graph_done;
        others[other_count]=special;contexts[other_count++]=context;
    }
    okay=other_count==1;
 graph_done:if(!rds_finish(scope,okay) || !s67d_runtime_ready(r))return FALSE;
    (void)contexts;rect[2]=size[0];rect[3]=size[1];
    if(!s67d_geometry(r,target->button,screen,rect,TRUE) ||
       !(screen[0]>=0 && screen[0]<16384 && screen[1]>=0 && screen[1]<16384 &&
         screen[2]>0 && screen[2]<16384 && screen[3]>0 && screen[3]<16384))return FALSE;
    point[0]=screen[0]+screen[2]*0.5f;point[1]=screen[1]+screen[3]*0.5f;
    uintptr_t hit=0;
    for(unsigned i=0;i<other_count;++i)if(!s67d_native_pick(r,others[i],point,&hit) || hit)return FALSE;
    if(!s67d_native_pick(r,target->special,point,&hit) || hit ||
       !s67d_native_pick(r,target->root,point,&hit) || hit!=target->button || !s67d_runtime_ready(r))return FALSE;
    MenuPrimaryEvent event={.type=12,.flags=1,.point={point[0],point[1]},.button=2};
    typedef unsigned char (*Blocked)(uintptr_t,MenuPrimaryEvent *);unsigned char blocked=1;
    __try {blocked=((Blocked)((uintptr_t)GetModuleHandleW(NULL)+S67_NATIVE_PRIMARY_BLOCKED_RVA))(target->button,&event);}
    __except(EXCEPTION_EXECUTE_HANDLER){InterlockedExchange(&s67_actor_disabled,1);return FALSE;}
    return !blocked && s67_actor_current(r);
}
static BOOL s67d_modes(const S67Request *r) {
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(s67_settings_unmanaged(r->operation))return s67d_unmanaged_ready(r);
#endif
    Db67ModeTarget target=s67_mode_target(r);Db67ModeOps ops=s67_mode_ops(r);
    Db67ModeResult single=db67_mode_check(&ops,&target,0,0);
    if(single.status!=DB67_MODE_COMPLETE || single.reason!=DB67_MODE_REASON_NONE || !single.enabled)return FALSE;
    Db67ModeResult confirm=db67_mode_check(&ops,&target,0,1);
    return confirm.status==DB67_MODE_COMPLETE && confirm.reason==DB67_MODE_MODEL_ABSENT && !confirm.enabled && s67_actor_current(r);
}
static BOOL s67d_event(const S67Request *r,MenuPrimaryEvent *event) {
    if(!event || (event->type!=12u && event->type!=13u) || event->button!=2u ||
       !s67d_runtime_ready(r) || !s67d_slots(&r->target))return FALSE;
    typedef void (*Event)(uintptr_t,MenuPrimaryEvent *);
    __try {((Event)((uintptr_t)GetModuleHandleW(NULL)+S67_NATIVE_PRIMARY_EVENT_RVA))(r->target.button,event);}
    __except(EXCEPTION_EXECUTE_HANDLER){InterlockedExchange(&s67_actor_disabled,1);return FALSE;}
    return TRUE;
}

#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
/* The GUI's two editing callbacks both pass event 1 into these exact
 * setters. The widget and its hit target have already been checked. */
static BOOL s67d_value(const S67Request *r) {
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    const S67Target *action=&r->target;
    uint32_t current=0,wanted=action->expected_value;
    if(!s67d_unmanaged_ready(r) || !r52_value_available(action->setting,base,action->argument_type,&current) ||
       current!=action->value_before || current==wanted || !s67_actor_current(r))return FALSE;
    __try {
        if(action->argument_type==R52_VALUE_FLOAT){
            float value=0;
            memcpy(&value,&wanted,4);
            ((void (*)(uintptr_t,const float *,unsigned char))(base+0x9CBFA0u))(action->setting,&value,1);
        }else if(action->argument_type==R52_VALUE_ENUM){
            ((void (*)(uintptr_t,int32_t,unsigned char))(base+0xC53550u))(action->setting,(int32_t)wanted,1);
        }else return FALSE;
    }__except(EXCEPTION_EXECUTE_HANDLER){
        InterlockedExchange(&s67_actor_disabled,1);
        return FALSE;
    }
    return TRUE;
}
#endif
