/* Only state and public action metadata. No native provider is installed. */
#include "db67_mode.inc"
#include "db67_propagation_metadata.inc"
#include "db67_animation_contract_growth.inc"

typedef struct P52CreditsAction {
    unsigned operation,refusal_stage,descriptor_reason,descriptor_count;
    BOOL bound,caption_link,event_slots,descriptor_checked,single_plain;
    P52TesterGeometry geometry;
    BOOL preflight_checked,press_shape,animation_checked;
    unsigned preflight_reason,propagation_reason,animation_reason;
    BOOL window_bound,tls_checked,tls_context_matches,input_ready;
    unsigned tls_reason;
} P52CreditsAction;

typedef struct P52ThreadBasic {
    LONG status;
    uintptr_t teb,pid,tid,affinity;
    LONG priority,base_priority;
} P52ThreadBasic;
_Static_assert(sizeof(P52ThreadBasic)==48u,"Win64 THREAD_BASIC_INFORMATION");
typedef LONG (WINAPI *P52QueryThread)(HANDLE,ULONG,void *,ULONG,ULONG *);

static DWORD WINAPI p52_process_id(void) {
    return GetProcessId(p52_process);
}

static BOOL p52_query_thread(P52QueryThread query,HANDLE thread,const DbWindowPin *pin,P52ThreadBasic *out) {
    ULONG returned=0;
    return WaitForSingleObject(thread,0)==WAIT_TIMEOUT &&
        query(thread,0,out,sizeof(*out),&returned)==0 && returned==sizeof(*out) &&
        out->status==STILL_ACTIVE && out->pid==p52_process_id() && out->tid==pin->thread &&
        s67r_pointer(out->teb);
}

static void p52_credits_thread(const S67Target *bound,P52CreditsAction *result) {
    result->input_ready=s67t_input_ready();
    DbWindowApi api=*db_window_api();
    api.process_id=p52_process_id;
    DbWindowPin pin={0};
    if(!db_window_pick_with(&api,&pin))return;
    result->window_bound=TRUE;
    HMODULE ntdll=GetModuleHandleA("ntdll.dll");
    P52QueryThread query=ntdll?(P52QueryThread)(void *)GetProcAddress(ntdll,"NtQueryInformationThread"):NULL;
    if(!query)return;
    HANDLE thread=OpenThread(THREAD_QUERY_INFORMATION|SYNCHRONIZE,FALSE,pin.thread);
    if(!thread)return;
    P52ThreadBasic first={0},last={0};
    if(p52_query_thread(query,thread,&pin,&first)){
        RdsScope *scope=rds_begin();
        if(scope){
            Db67ModeTarget target={.image_base=(uintptr_t)GetModuleHandleW(NULL)};
            Db67ModeOps ops={.read=s67p_read};
            Db67ModeTls snapshot;
            unsigned reason=db67_mode_tls_snapshot(&ops,&target,first.teb,&snapshot);
            if(rds_finish(scope,TRUE) && db_window_pin_current_with(&api,&pin) &&
               p52_query_thread(query,thread,&pin,&last) && last.teb==first.teb){
                result->tls_checked=TRUE;
                result->tls_reason=reason;
                result->tls_context_matches=reason==DB67_MODE_REASON_NONE && snapshot.context==bound->context;
            }
            SecureZeroMemory(&snapshot,sizeof(snapshot));
        }
    }
    CloseHandle(thread);
}

static BOOL p52_credits_event_slots(const S67Target *target) {
    static const unsigned offsets[]={0x50,0x68,0x108,0x110,0x240};
    static const unsigned methods[]={DB67_NATIVE_BUTTON_CLICK_RVA,0xA0FB540u,0x741B310u,0x741B560u,DB67_NATIVE_BUTTON_PROPAGATE_RVA};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vtable=0;
    if(!read_exact(target->button,&vtable,8) || vtable!=base+DB67_VT_BUTTON_RVA)return FALSE;
    for(unsigned i=0;i<sizeof(offsets)/sizeof(offsets[0]);++i){
        uintptr_t method=0;
        if(!read_exact(vtable+offsets[i],&method,8) || method!=base+methods[i])return FALSE;
    }
    return TRUE;
}

static BOOL p52_credits_pick_material(const Db67NativeWidgetMetadata *widget) {
    return widget->material && widget->material_mask_observed && !widget->material_mask238 &&
        (!widget->cache.mapped || !widget->cache.excluded);
}

static void p52_credits_preflight(const S67Target *bound,P52CreditsAction *result) {
    if(bound->depth!=9)return;
    RdsScope *scope=rds_begin();if(!scope)return;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    Db67ModeTarget action={.image_base=base,.button=bound->button,.manager=bound->manager,
        .single_model=bound->single,.confirm_model=bound->confirm,.entry_id=bound->entry_id,.credits_back=bound->entry_id==16};
    Db67NativeReadOps reader={NULL,s67p_read};
    Db67NativePreflightTarget preflight={action,bound->context,bound->inner};
    Db67NativePreflightMetadata metadata;
    Db67PropagationTarget graph={.image_base=base,.button=bound->button,.textbox=bound->textbox,
        .inner=bound->inner,.context=bound->context,.entry_id=bound->entry_id};
    Db67PropagationMetadata propagation;
    for(unsigned i=0;i<DB67_PROPAGATION_ANCESTORS;++i)graph.ancestors[i]=bound->chain[i+2u].address;
    result->preflight_checked=TRUE;
    result->preflight_reason=db67_native_preflight_check(&reader,&preflight,&metadata);
    result->propagation_reason=db67_propagation_check(&reader,&graph,&propagation);
    BOOL simple=result->preflight_reason==DB67_NATIVE_METADATA_OBSERVED &&
        result->propagation_reason==DB67_PROPAGATION_OBSERVED &&
        p52_credits_pick_material(&metadata.widget) && (!bound->inner || p52_credits_pick_material(&metadata.inner)) &&
        !metadata.before.pointer && !metadata.pending && (metadata.primary_mask&1u) &&
        !metadata.blocked_masks[0] && !metadata.blocked_masks[1] && (metadata.state&1u) && !(metadata.state&12u) &&
        propagation.outer_state.state8f0==metadata.state && propagation.outer_state.propagate8f8==metadata.events.propagate8f8 &&
        !metadata.events.click_observer8d0 && metadata.events.cache_route==DB67_EVENT_CACHE_INDICES;
    for(unsigned i=0;simple && i<6;++i)
        simple=!metadata.lists[i].vector.count && !metadata.lists[i].iterator && !metadata.lists[i].end;
    result->press_shape=simple;
    if(simple){
        Db67AnimationTarget animation={base,bound->button,bound->context,bound->chain[1].parent,bound->entry_id};
        Db67AnimationResult measurement;
        result->animation_checked=TRUE;
        result->animation_reason=db67_animation_check(&reader,&animation,DB67_ANIMATION_INITIAL,NULL,&measurement);
        SecureZeroMemory(&measurement,sizeof(measurement));
    }
    if(!rds_finish(scope,TRUE)){
        result->preflight_checked=result->press_shape=result->animation_checked=FALSE;
        result->preflight_reason=result->propagation_reason=result->animation_reason=0;
    }
    SecureZeroMemory(&metadata,sizeof(metadata));SecureZeroMemory(&propagation,sizeof(propagation));
}

static P52CreditsAction p52_credits_action(const S67Snapshot *snap,unsigned operation) {
    P52CreditsAction result={.operation=operation};
    S67Target bound={0},current={0};
    Db67ModeBinding binding={0},again={0};
    p52_credits_stage=0;
    if(!s67_prepare_target(snap,operation,&bound)){
        result.refusal_stage=p52_credits_stage?p52_credits_stage:6u;
        goto done;
    }
    result.bound=TRUE;
    RdsScope *scope=rds_begin();
    if(!scope){result.refusal_stage=5;goto done;}
    uintptr_t caption=0,roots[3]={0},owner=0;
    result.caption_link=read_exact(bound.button+DB67_BUTTON_CAPTION_OFFSET,&caption,8) && caption==bound.textbox;
    result.event_slots=p52_credits_event_slots(&bound);
    if(result.caption_link && result.event_slots){
        Db67ModeTarget input={.image_base=(uintptr_t)GetModuleHandleW(NULL),.button=bound.button,
            .manager=bound.manager,.single_model=bound.single,.confirm_model=bound.confirm};
        Db67ModeOps ops={.read=s67p_read};
        result.descriptor_checked=TRUE;
        result.descriptor_reason=db67_mode_binding(&ops,&input,&binding);
        if(result.descriptor_reason==DB67_MODE_REASON_NONE){
            result.descriptor_reason=db67_mode_binding(&ops,&input,&again);
            if(result.descriptor_reason==DB67_MODE_REASON_NONE && !db67_mode_binding_equal(&binding,&again))
                result.descriptor_reason=DB67_MODE_BINDING_CHANGED;
        }
    }
    BOOL roots_bound=s67r_tooltip_root(&snap->menu,0,&roots[0],&owner) &&
        s67r_tooltip_root(&snap->menu,1,&roots[1],&owner);
    roots[2]=bound.root;
    if(!rds_finish(scope,TRUE) || !s67_prepare_target(snap,operation,&current) || !s67r_target_equal(&bound,&current)){
        result=(P52CreditsAction){.operation=operation,.refusal_stage=6};
        goto done;
    }
    if(result.descriptor_checked && result.descriptor_reason==DB67_MODE_REASON_NONE){
        unsigned single=0;
        result.descriptor_count=(unsigned)binding.count;
        for(int32_t i=0;i<binding.count;++i){
            const Db67ModeDescriptor *d=&binding.descriptor[i];
            if(!d->primary && !d->kind && !d->required && (d->flags&3u)==3u)++single;
        }
        result.single_plain=single==1;
    }
    if(result.single_plain && roots_bound){
        result.geometry=p52_button_geometry(&snap->menu,bound.button,roots,bound.context);
        p52_credits_preflight(&bound,&result);
        p52_credits_thread(&bound,&result);
        if(!s67_prepare_target(snap,operation,&current) || !s67r_target_equal(&bound,&current))
            result=(P52CreditsAction){.operation=operation,.refusal_stage=6};
    }
done:
    SecureZeroMemory(&bound,sizeof(bound));SecureZeroMemory(&current,sizeof(current));
    SecureZeroMemory(&binding,sizeof(binding));SecureZeroMemory(&again,sizeof(again));
    return result;
}
