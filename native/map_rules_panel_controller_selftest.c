/* Actual shared rule UI plus panel UI. Synthetic services only; no EU5,
 * native callbacks, persistence, private names or NVDA. */
#define MRP_UI_FIXTURE 1
#define main legacy_rule_ui_main
#include "map_rules_edit_controller_selftest.c"
#undef main
static void panel_reset(unsigned position) {
    reset();panel_binding_ok=panel_enabled=TRUE;panel_binding_stamp=0u;panel_binding_delay=0u;
    ZeroMemory(&mrp_fixture_job,sizeof(mrp_fixture_job));mre_job.kind=0;
    to_rules();CHECK(!step(NAV_AREA_NEXT));CHECK(mre_ui.area==MRU_PANEL);
    mre_ui.panel_position=position;CHECK(!requests && !mre_ui.confirmation);
}
static void panel_arm(unsigned position) {
    panel_reset(position);CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation && !requests);
}
static void panel_confirmation(void) {
    for(unsigned position=0;position<6u;++position) {
        panel_reset(position);CHECK(!step(NAV_ACTIVATE));
        if(position==0u || position==3u) {
            CHECK(mre_ui.confirmation && !requests);CHECK(!step(NAV_ACTIVATE));
            CHECK(requests==1u && mre_ui.pending && !mre_ui.confirmation);
            CHECK(kind==100u+(position==0u?MRP_IRONMAN:MRP_RESET));
        } else if(position==4u)CHECK(requests==1u && mre_ui.pending && kind==100u+MRP_OPEN_PRESET_MANAGER);
        else if(position==5u) {
            CHECK(!requests && !mre_ui.pending && !mre_ui.confirmation && wcsstr(spoken,L"nie jest jeszcze przygotowane"));
            CHECK(!step(NAV_ACTIVATE));CHECK(!requests && !mre_ui.confirmation);
        }
        else CHECK(!requests && !mre_ui.confirmation);
    }
    panel_arm(0u);CHECK(!step(NAV_BACK));CHECK(!mre_ui.confirmation && !requests);
    CHECK(step(NAV_BACK)==NAV_BACK);
    for(unsigned loss=0;loss<8u;++loss) {
        panel_arm(0u);
        if(loss==0u)CHECK(!step(NAV_NEXT));
        if(loss==1u)CHECK(!step(NAV_AREA_NEXT));
        if(loss==2u)mre_ui_invalidate();
        if(loss==3u)ticks+=15000u;
        if(loss==4u)wcscpy(live_panel.item[0].value,L"Zewnętrzne");
        if(loss==5u)++panel_binding_stamp;
        if(loss==6u)pause_generation+=2;
        if(loss==7u){speech_ok=FALSE;mre_ui_disarm();}
        if(loss==1u){CHECK(step(NAV_ACTIVATE)==NAV_BACK);}else CHECK(!step(NAV_ACTIVATE));
        CHECK(!requests);
    }
    panel_reset(0u);panel_enabled=FALSE;CHECK(!step(NAV_ACTIVATE));CHECK(!requests && !mre_ui.confirmation);
    panel_reset(0u);panel_binding_ok=FALSE;CHECK(!step(NAV_ACTIVATE));CHECK(!requests && !mre_ui.confirmation);
}
static void panel_busy_ack_and_fault(void) {
    panel_arm(0u);unsigned before=messages;read_busy=TRUE;CHECK(!step(NAV_ACTIVATE));
    CHECK(!mre_ui.read_action && !mre_ui.confirmation && !requests && messages==before+1u &&
        wcsstr(spoken,L"aktualizowany") && wcsstr(spoken,L"Niczego nie zmieniono"));
    /* The failed fresh native intent must also drop its old confirmation. */
    read_busy=FALSE;CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation && !requests);
    CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.pending && requests==1u);dispatch();
    mrp_job->ack_panel=live_panel;wcscpy(mrp_job->ack_panel.item[0].value,L"Włączone");
    mrp_job->ack_panel_ready=TRUE;ack_ok=TRUE;CHECK(!step(0));
    CHECK(!mre_ui.awaiting && mre_ui.area==MRU_PANEL && wcsstr(spoken,L"Włączone"));
    CHECK(!step(0));CHECK(requests==1u);
    panel_arm(3u);CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.pending);dispatch();
    mrp_job->ack_panel=live_panel;mrp_job->ack_panel_ready=mrp_job->unchanged=TRUE;ack_ok=TRUE;
    CHECK(!step(0));CHECK(wcsstr(spoken,L"już domyślne"));
    panel_arm(0u);CHECK(!step(NAV_ACTIVATE));mrp_job->native_fault=TRUE;
    int result=ACT_DISABLED;CHECK(mre_ui_result(&result,&speech));CHECK(!result && !mre_ui.awaiting && wcsstr(spoken,L"wyłączona"));
    panel_arm(0u);CHECK(!step(NAV_ACTIVATE));dispatch();ticks=mre_ui.deadline;
    CHECK(!step(0));CHECK(mre_ui.cancelled && !mre_ui.awaiting && requests==1u);
    CHECK(!step(0));CHECK(requests==1u);
}
static void panel_idle_busy_keeps_original_confirmation(void) {
    panel_arm(0u);MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
    DWORD original=mrp_ui.deadline;unsigned before=messages;
    outer_state=0u;mgr_view_busy=TRUE;ticks+=100u;
    CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(mre_ui.confirmation && mrp_ui.armed && mrp_ui.armed->loaded &&
        mrp_ui.kind==MRP_IRONMAN && mrp_ui.deadline==original && messages==before && !requests);
    input=NAV_ACTIVATE;last_input_tick=ticks;
    CHECK(mgr_ui_step(&owner,NULL,&speech));
    CHECK(!input && !mre_ui.confirmation && mrp_ui.armed && !mrp_ui.armed->loaded &&
        !mrp_ui.kind && !mrp_ui.deadline && !mre_ui.read_action && !requests);
    CHECK(wcsstr(spoken,L"Enter ponownie rozpoczyna") && !wcsstr(spoken,L"kierunek"));
    before=messages;outer_state=2u;mgr_view_busy=FALSE;
    CHECK(mgr_ui_step(&owner,NULL,&speech));CHECK(!requests && messages==before);
}
static DWORD observed_prompt_deadline;
static unsigned prompt_loss;
static void panel_prompt_checkpoint(void) {
    CHECK(!mre_ui.confirmation && mrp_ui.armed && mrp_ui.armed->loaded && mrp_ui.owner==mre_ui.owner);
    observed_prompt_deadline=mrp_ui.deadline;
    /* These changes happen while the synchronous NVDA RPC owns the worker.
     * The candidate is already pinned, but is NOT yet an armed action. */
    if(prompt_loss==1u)focused=FALSE;
    if(prompt_loss==2u)navigation_paused=1;
    if(prompt_loss==3u)++pause_generation;
    if(prompt_loss==4u)++mre_ui.owner;
    if(prompt_loss==5u)mre_ui.area=MRU_RULES;
    if(prompt_loss==6u)++mre_ui.panel_position;
    if(prompt_loss==7u)wcscpy(mre_ui.panel->item[0].value,L"Zmienione podczas RPC");
    if(prompt_loss==8u)mre_ui.document->loaded=FALSE;
    speech_hook=NULL;speech_delay=0;
}
static void panel_prompt_rpc_lifetime(void) {
    static const DWORD accepted_costs[]={299u,300u};
    for(unsigned i=0;i<sizeof(accepted_costs)/sizeof(accepted_costs[0]);++i) {
        panel_reset(0u);DWORD began=ticks;unsigned before=messages;
        prompt_loss=0u;speech_hook=panel_prompt_checkpoint;speech_delay=accepted_costs[i];
        CHECK(!step(NAV_ACTIVATE));
        CHECK(mre_ui.confirmation && !mre_ui.pending && !requests && messages==before+1u &&
            mrp_ui.deadline==began+15000u && mre_ui.confirm_deadline==mrp_ui.deadline &&
            observed_prompt_deadline==mrp_ui.deadline && ticks==began+accepted_costs[i]);
        CHECK(mrp_ui.owner==17u && mrp_ui.position==0u && wcsstr(spoken,L"Drugi Enter"));
        /* Only a new physical key with a fresh300ms admission can dispatch. */
        CHECK(!step(0));CHECK(!requests && mre_ui.confirmation);
        CHECK(!step(NAV_ACTIVATE));CHECK(requests==1u && mre_ui.pending && !mre_ui.confirmation);
    }
    panel_reset(0u);DWORD began=ticks;prompt_loss=0u;
    speech_hook=panel_prompt_checkpoint;speech_delay=14999u;CHECK(!step(NAV_ACTIVATE));
    CHECK(mre_ui.confirmation && mrp_ui.deadline==began+15000u && !requests);
    ticks=mrp_ui.deadline;unsigned before=messages;
    CHECK(!step(NAV_ACTIVATE));
    CHECK(!mre_ui.confirmation && !mrp_ui.deadline && !requests && messages==before+1u &&
        wcsstr(spoken,L"Minął czas") && !wcsstr(spoken,L"Drugi Enter w ciągu"));
    for(unsigned late=15000u;late<=15001u;++late) {
        panel_reset(0u);began=ticks;before=messages;prompt_loss=0u;
        speech_hook=panel_prompt_checkpoint;speech_delay=late;CHECK(!step(NAV_ACTIVATE));
        CHECK(observed_prompt_deadline==began+15000u && ticks==began+late && messages==before+2u &&
            !mre_ui.confirmation && !mre_ui.confirm_deadline && !mrp_ui.deadline &&
            !mrp_ui.kind && !mrp_ui.owner && !mre_ui.read_action && !requests &&
            wcsstr(spoken,L"Nie uzbrojono potwierdzenia"));
        before=messages;CHECK(!step(0));CHECK(messages==before && !requests);
        CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation && !requests && mrp_ui.deadline==ticks+15000u);
    }
    /* A second key that itself expires during its full panel read still
     * refuses. Acceptance of a slow FIRST prompt is no action permission. */
    panel_arm(0u);read_delay=300u;before=messages;CHECK(!step(NAV_ACTIVATE));
    CHECK(!requests && !mre_ui.confirmation && !mrp_ui.deadline && !mre_ui.read_action &&
        messages==before+1u && wcsstr(spoken,L"ważności klawisza"));
    panel_reset(0u);panel_binding_delay=300u;before=messages;CHECK(!step(NAV_ACTIVATE));
    CHECK(!requests && !mre_ui.confirmation && !mrp_ui.deadline && messages==before+1u &&
        !wcsstr(spoken,L"Drugi Enter w ciągu"));
}
static void panel_prompt_cancelled_during_rpc(void) {
    for(unsigned loss=1u;loss<=9u;++loss) {
        panel_reset(0u);prompt_loss=loss;speech_hook=panel_prompt_checkpoint;
        speech_delay=300u;if(loss==9u)speech_ok=FALSE;
        unsigned before=messages;CHECK(!step(NAV_ACTIVATE));
        CHECK(!mre_ui.confirmation && !mre_ui.confirm_deadline && !mrp_ui.deadline &&
            !mrp_ui.kind && !mrp_ui.owner && mrp_ui.armed && !mrp_ui.armed->loaded &&
            !mre_ui.read_action && !mre_ui.pending && !requests);
        if(loss!=1u && loss!=2u)CHECK(messages==before+2u);
        focused=speech_ok=TRUE;navigation_paused=0;mre_ui.owner=17u;mre_ui.area=MRU_PANEL;
        mre_ui.panel_position=0u;mre_ui.document->loaded=TRUE;
        before=messages;CHECK(!step(0));CHECK(messages==before && !requests);
        CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation && !requests && mrp_ui.deadline==ticks+15000u);
    }
}
static void panel_second_enter_refuses_without_rearming(void) {
    for(unsigned change=0u;change<9u;++change) {
        panel_arm(0u);unsigned before=messages;
        if(change==0u)ticks=mrp_ui.deadline;
        if(change==1u)wcscpy(live_panel.item[0].value,L"Zewnętrzna wartość");
        if(change==2u)++panel_binding_stamp;
        if(change==3u)++pause_generation;
        if(change==4u)mre_ui.panel_position=3u;
        if(change==5u)++mrp_ui.owner;
        if(change==6u)wcscpy(live_panel.item[1].value,L"Inna pozycja także jest przypięta");
        if(change==7u)mrp_ui.kind=MRP_RESET;
        if(change==8u)++mrp_ui.position;
        CHECK(!step(NAV_ACTIVATE));
        CHECK(!mre_ui.confirmation && !mre_ui.confirm_deadline && !mrp_ui.deadline &&
            !mrp_ui.kind && !mrp_ui.owner && !mre_ui.read_action && !requests && messages==before+1u);
        CHECK(wcsstr(spoken,L"Niczego nie zmieniono") && !wcsstr(spoken,L"Drugi Enter w ciągu"));
        before=messages;CHECK(!step(0));CHECK(messages==before && !requests);
        CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation && !requests &&
            mrp_ui.deadline==ticks+15000u && wcsstr(spoken,L"Drugi Enter w ciągu"));
    }
}
static void panel_enter_busy_and_pure_reads(void) {
    for(unsigned armed=0u;armed<2u;++armed)for(unsigned failure=0u;failure<3u;++failure) {
        if(armed)panel_arm(0u);else panel_reset(0u);
        unsigned before=messages;
        if(failure==0u)read_busy=TRUE;
        if(failure==1u)read_ok=FALSE;
        if(failure==2u)read_delay=300u;
        CHECK(!step(NAV_ACTIVATE));
        CHECK(!mre_ui.confirmation && !mrp_ui.deadline && !mrp_ui.kind && !requests &&
            !mre_ui.read_action && !mre_ui.pending && messages==before+1u && wcsstr(spoken,L"Niczego nie zmieniono"));
        read_busy=FALSE;read_ok=TRUE;read_delay=0u;
        before=messages;CHECK(!step(0));CHECK(messages==before && !requests);
        CHECK(!step(NAV_ACTIVATE));CHECK(mre_ui.confirmation && !requests);
    }
    panel_arm(0u);unsigned before=messages;
    input=NAV_ACTIVATE;last_input_tick=ticks-300u;
    CHECK(!mre_ui_step(17u,NULL,&speech));
    CHECK(!input && !mre_ui.confirmation && !mrp_ui.deadline && !mre_ui.read_action &&
        !requests && messages==before+1u && wcsstr(spoken,L"ważności klawisza"));
    static const int reads_only[]={NAV_TOGGLE,NAV_NEXT};
    for(unsigned i=0;i<sizeof(reads_only)/sizeof(reads_only[0]);++i) {
        panel_reset(0u);read_busy=TRUE;unsigned before=messages;DWORD began=ticks;
        CHECK(!step(reads_only[i]));
        CHECK(mre_ui.read_action==reads_only[i] && mre_ui.read_tick==began &&
            mre_ui.panel_position==0u && messages==before && !mre_ui.confirmation && !requests);
        ticks+=50u;read_busy=FALSE;CHECK(!step(0));
        CHECK(!mre_ui.read_action && !mre_ui.confirmation && !requests && messages==before+1u);
        CHECK(mre_ui.panel_position==(reads_only[i]==NAV_NEXT?1u:0u));
    }
}
static void panel_outer_busy_enter_is_explicit(void) {
    for(unsigned armed=0u;armed<2u;++armed)for(unsigned stale=0u;stale<2u;++stale) {
        if(armed)panel_arm(0u);else panel_reset(0u);
        MgrUi owner={0};owner.serial=17u;owner.open=owner.announced=owner.dispatched=TRUE;
        unsigned before=messages;outer_state=0u;mgr_view_busy=TRUE;
        input=NAV_ACTIVATE;last_input_tick=stale?ticks-300u:ticks;
        CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(!input && !mre_ui.confirmation && !mrp_ui.deadline && !mrp_ui.kind &&
            !mre_ui.read_action && !mre_ui.pending && !requests && messages==before+1u);
        CHECK(stale?wcsstr(spoken,L"ważności klawisza")!=NULL:
            wcsstr(spoken,L"Enter ponownie rozpoczyna")!=NULL);
        before=messages;outer_state=2u;mgr_view_busy=FALSE;
        CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(messages==before && !requests && !mre_ui.confirmation && !mre_ui.read_action);
        input=NAV_ACTIVATE;last_input_tick=ticks;CHECK(mgr_ui_step(&owner,NULL,&speech));
        CHECK(mre_ui.confirmation && !requests && wcsstr(spoken,L"Drugi Enter w ciągu"));
    }
}
int main(void) {
    panel_confirmation();panel_busy_ack_and_fault();panel_idle_busy_keeps_original_confirmation();
    panel_prompt_rpc_lifetime();panel_prompt_cancelled_during_rpc();panel_second_enter_refuses_without_rearming();panel_enter_busy_and_pure_reads();
    panel_outer_busy_enter_is_explicit();
    mre_ui.pending=FALSE;mre_ui_clear();CHECK(!mrp_ui.armed);
    printf("map_rules_panel_controller: %u checks, %u failures; synthetic services only\n",checks,failures);
    return failures?1:0;
}
