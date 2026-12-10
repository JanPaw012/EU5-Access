/* DB67 action orchestration. Native helpers and transport are independently
 * checked. A completed pair is dispatch evidence only; worker owns GUI ACK. */
static void s67d_partial(S67ActorResult *result,const char *reason) {
    result->state=S67_ACTOR_FAULT;result->reason=reason;
    InterlockedExchange(&s67_actor_disabled,1);
}
static void s67_dispatch(const S67Request *request,S67ActorResult *result) {
    S67Target current;float point[2]={0};MenuPrimaryEvent event={0};
    Db67AnimationSource source={0},again={0};
    result->state=S67_ACTOR_REFUSED;result->reason="target_changed";
    if(!s67_actor_current(request))return;
    if(!s67d_validate(request,&current,NULL,&source)){
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
        if(s67_settings_action(request->operation) && s67d_settings_refusal)result->reason=s67d_settings_refusal;
#endif
        return;
    }
    result->reason="picker_refused";if(!s67d_pick(request,point))return;
    result->reason="mode_refused";if(!s67d_modes(request))return;
    result->reason="pre_dispatch_changed";
    if(!s67d_validate(request,&current,&source,&again) || !s67_actor_current(request))return;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(s67_widget_value_action(request->operation)){
        result->native_phase=3;result->dispatched=TRUE;
        if(!s67d_value(request)){s67d_partial(result,"value_fault_or_expired");return;}
        result->state=S67_ACTOR_COMPLETED;result->reason="native_value_returned";
        return;
    }
#endif
    event.type=12;event.flags=1;event.button=2;event.point[0]=point[0];event.point[1]=point[1];
    /* Phase2 now marks the final pre-press point for this new stage tag. */
#ifndef S67_PHYSICAL_ACTOR_ONLY
    if(request->origin==S67_ORIGIN_DIAGNOSTIC)db_trace_foreground(request->diagnostic_serial,2u,request->window);
#endif
    if(!s67_actor_current(request)){result->reason="pre_press_expired";return;}
    result->native_phase=1;result->dispatched=TRUE;
    if(!s67d_event(request,&event)){s67d_partial(result,"press_fault_or_expired");return;}
    if(!((unsigned char *)&event)[6]){s67d_partial(result,"press_not_consumed");return;}
    /* Press legitimately changes state flags. Re-prove identity and request,
     * never substitute a new target or retry the press. */
    if(!s67d_identity(request,&source) || !s67_actor_current(request)){
        s67d_partial(result,"after_press_identity_or_expiry");return;
    }
    event.type=13;((unsigned char *)&event)[6]=0;
    result->native_phase=2;
    if(!s67d_event(request,&event)){s67d_partial(result,"release_fault_or_expired");return;}
    if(!((unsigned char *)&event)[6]){s67d_partial(result,"release_not_consumed");return;}
    result->state=S67_ACTOR_COMPLETED;result->reason="native_pair_completed";
}
