/* Actual local navigation/controller, synthetic source/native-event
 * services and synthetic names. The separate reader fixture covers actual
 * RPM/RDS. No EU5, persistence, native edit, hooks or screen reader. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
/* The isolated preset controller is included before the legacy outer
 * fixture's compatible tentative declaration of this read-status service. */
static BOOL mgr_view_busy;
#define MRP_UI_FIXTURE 1
#define MRW_UI_FIXTURE 1
#define main mrw_legacy_rule_ui_main
#include "map_rules_edit_controller_selftest.c"
#undef main
static unsigned window_count,window_reader_calls;
static int32_t window_selected;
static BOOL window_display_ok,window_reader_busy;
static BOOL mrw_navigation_read(ULONG_PTR owner,const MrwSource *expected,
    const MrwNavigation *before,int action,MrwSource *out,MrwNavigation *after,MrwReadDisplay *display) {
    ++window_reader_calls;ZeroMemory(out,sizeof(*out));ZeroMemory(after,sizeof(*after));SecureZeroMemory(display,sizeof(*display));
    mgr_view_busy=FALSE;
    if(window_reader_busy){ticks+=read_delay;mgr_view_busy=TRUE;return FALSE;}
    MrwSource current={0};MrwNavigation next={0};
    if(!expected || !expected->loaded || !mrw_read(owner,&expected->map,&expected->layout,&current) ||
       !mrwn_apply(before,action,window_count,&next))return FALSE;
    BOOL close_intent=action==NAV_BACK || (action==NAV_ACTIVATE && next.area==MRWN_RETURN);
    if(current.layout.shown && !close_intent) {
        if(!window_display_ok)return FALSE;
        wcscpy(display->title,L"Rzeczywisty nagłówek");display->count=window_count;display->selected=window_selected;
        if(next.area==MRWN_CATALOG && window_count) {
            display->index=next.position[MRWN_CATALOG];
            (void)swprintf(display->name,256,L"Zapis %u",display->index+1u);
        }
        display->loaded=TRUE;
    }
    *out=current;*after=next;return TRUE;
}
static BOOL window_private_empty(void) {
    MrwReadDisplay empty={0};return !memcmp(&mrw_ui.display,&empty,sizeof(empty));
}
static void window_prepare(void) {
    mrw_ui.pending=mrw_ui.awaiting=mrw_ui.open=FALSE;mrw_ui_clear();reset();
    mrw_fixture_read_ok=mrw_fixture_post_ok=TRUE;mrw_fixture_ack_ok=mrw_fixture_shown=FALSE;
    mrw_fixture_requests=mrw_fixture_kind=0;mrw_fixture_serial=0;
    mrw_fixture_parent_closed=FALSE;mrw_fixture_post_generation=0;
    mrw_fixture_read_busy=mrw_fixture_admission_busy=mrw_fixture_admission_input=FALSE;
    mrw_fixture_admission_delay=0;
    window_count=3u;window_selected=1;window_reader_calls=0;window_display_ok=TRUE;window_reader_busy=FALSE;mgr_view_busy=FALSE;
    mgr_job.document.identity=live.root.identity;
    to_rules();CHECK(!step(NAV_AREA_NEXT));mre_ui.panel_position=4u;
}
static void window_reset(void) {
    window_prepare();
    CHECK(!step(NAV_ACTIVATE));CHECK(mrw_ui.owner==17u && mrw_ui.pending && !mre_ui.pending && mrw_fixture_requests==1u);
}
static void window_dispatch(void) {
    int result=ACT_MENU_DISPATCHED;CHECK(mrw_ui_result(&result,&speech) && !result && !mrw_ui.pending && mrw_ui.awaiting);
}
static void window_opened(void) {
    window_reset();window_dispatch();mrw_fixture_shown=mrw_fixture_ack_ok=TRUE;
    CHECK(mrw_ui_step(17,NULL,&speech));CHECK(mrw_ui.open && !mrw_ui.awaiting && wcsstr(spoken,L"Otworzono okno"));
    CHECK(wcsstr(spoken,L"Rzeczywisty nagłówek") && wcsstr(spoken,L"nie są jeszcze dostępne") && window_private_empty());
}
static void window_key(int action) {input=action;last_input_tick=ticks;CHECK(mrw_ui_step(17,NULL,&speech));CHECK(!input);}
static void window_read_and_return(void) {
    window_opened();unsigned before=messages;
    for(unsigned i=0;i<30u;++i)CHECK(mrw_ui_step(17,NULL,&speech));
    CHECK(messages==before && mrw_fixture_requests==1u);
    window_key(NAV_NEXT);CHECK(!mrw_ui.pending && mrw_fixture_requests==1u);
    window_key(NAV_BACK);CHECK(mrw_ui.pending && mrw_fixture_kind==MRW_CLOSE && mrw_fixture_requests==2u);
    window_dispatch();mrw_fixture_shown=FALSE;
    CHECK(mrw_ui_step(17,NULL,&speech));CHECK(!mrw_ui.owner && !mrw_ui.current && mre_ui.area==MRU_PANEL);
    CHECK(wcsstr(spoken,L"Wrócono do ustawień") && mre_ui.document->loaded);
    CHECK(!mrw_ui_step(17,NULL,&speech));
    window_opened();window_key(NAV_ACTIVATE);CHECK(!mrw_ui.pending && mrw_fixture_requests==1u);
    window_key(NAV_AREA_PREV);CHECK(mrw_ui.navigation.area==MRWN_RETURN);
    window_key(NAV_ACTIVATE);CHECK(mrw_ui.pending && mrw_fixture_kind==MRW_CLOSE && window_private_empty());
}
static void window_catalog_navigation(void) {
    window_opened();CHECK(mrw_ui.navigation.area==MRWN_INFORMATION);
    unsigned before=window_reader_calls;window_key(NAV_AREA_NEXT);
    CHECK(window_reader_calls==before+1u && mrw_ui.navigation.area==MRWN_CATALOG &&
        mrw_ui.navigation.position[MRWN_CATALOG]==0u && wcsstr(spoken,L"Zapis 1") && wcsstr(spoken,L"1 z 3"));
    CHECK(!wcsstr(spoken,L"jeszcze dostępne") && window_private_empty() && mrw_fixture_requests==1u);
    window_key(NAV_NEXT);CHECK(mrw_ui.navigation.position[MRWN_CATALOG]==1u && wcsstr(spoken,L"Wybrany w grze"));
    window_key(NAV_LAST);CHECK(mrw_ui.navigation.position[MRWN_CATALOG]==2u && wcsstr(spoken,L"Zapis 3"));
    window_key(NAV_AREA_NEXT);CHECK(mrw_ui.navigation.area==MRWN_RETURN && wcsstr(spoken,L"Powrót"));
    window_key(NAV_AREA_NEXT);CHECK(mrw_ui.navigation.area==MRWN_INFORMATION && wcsstr(spoken,L"Liczba zapisanych zestawów: 3"));
    window_key(NAV_AREA_PREV);CHECK(mrw_ui.navigation.area==MRWN_RETURN);
    window_key(NAV_AREA_PREV);CHECK(mrw_ui.navigation.area==MRWN_CATALOG && mrw_ui.navigation.position[MRWN_CATALOG]==2u);
    window_key(NAV_FIRST);CHECK(mrw_ui.navigation.position[MRWN_CATALOG]==0u);
    window_key(NAV_LAST);window_key(NAV_ACTIVATE);
    CHECK(!mrw_ui.pending && mrw_fixture_requests==1u && wcsstr(spoken,L"tylko do odczytu"));
    window_key(NAV_TOGGLE);window_key(NAV_LEFT);window_key(NAV_RIGHT);
    CHECK(mrw_fixture_requests==1u && window_selected==1 && window_private_empty());
    CHECK(!mrw_ui.navigation.position[MRWN_INFORMATION] && !mrw_ui.navigation.position[MRWN_RETURN]);
    window_count=1u;window_selected=-1;window_key(NAV_NEXT);
    CHECK(mrw_ui.navigation.position[MRWN_CATALOG]==0u && wcsstr(spoken,L"1 z 1") && mrw_fixture_requests==1u);
    window_count=0u;window_key(NAV_LAST);CHECK(!mrw_ui.navigation.position[MRWN_CATALOG] && wcsstr(spoken,L"Brak zapisanych zestawów"));
    window_key(NAV_PREVIOUS);window_key(NAV_NEXT);window_key(NAV_FIRST);window_key(NAV_ACTIVATE);
    CHECK(!mrw_ui.navigation.position[MRWN_CATALOG] && !mrw_ui.pending && mrw_fixture_requests==1u && window_private_empty());
}
static void window_private_lifetime(void) {
    window_opened();window_key(NAV_AREA_NEXT);MrwNavigation saved=mrw_ui.navigation;
    mrw_fixture_read_ok=FALSE;wcscpy(mrw_ui.display.name,L"Prywatna próbka");mrw_ui.display.loaded=TRUE;
    window_key(NAV_NEXT);CHECK(window_private_empty() && !memcmp(&saved,&mrw_ui.navigation,sizeof(saved)) && mrw_fixture_requests==1u);
    mrw_fixture_read_ok=TRUE;window_display_ok=FALSE;window_key(NAV_NEXT);
    CHECK(window_private_empty() && !memcmp(&saved,&mrw_ui.navigation,sizeof(saved)) && mrw_fixture_requests==1u);
    window_key(NAV_BACK);CHECK(mrw_ui.pending && mrw_fixture_kind==MRW_CLOSE && window_private_empty());
    window_opened();window_key(NAV_AREA_NEXT);saved=mrw_ui.navigation;read_delay=300u;window_key(NAV_NEXT);
    CHECK(window_private_empty() && !memcmp(&saved,&mrw_ui.navigation,sizeof(saved)) && mrw_fixture_requests==1u);
    window_opened();wcscpy(mrw_ui.display.name,L"Prywatna próbka");mrw_ui.display.loaded=TRUE;focused=FALSE;
    CHECK(mrw_ui_step(17,NULL,&speech) && window_private_empty() && mrw_ui.open && mrw_fixture_requests==1u);
    focused=TRUE;navigation_paused=1;wcscpy(mrw_ui.display.name,L"Prywatna próbka");
    CHECK(mrw_ui_step(17,NULL,&speech) && window_private_empty() && mrw_fixture_requests==1u);
    navigation_paused=0;window_opened();pause_during_read=1;window_key(NAV_AREA_NEXT);
    CHECK(window_private_empty() && mrw_ui.navigation.area==MRWN_INFORMATION && mrw_fixture_requests==1u);
    window_reset();window_dispatch();mrw_fixture_shown=mrw_fixture_ack_ok=TRUE;window_display_ok=FALSE;
    CHECK(mrw_ui_step(17,NULL,&speech) && mrw_ui.open && !mrw_ui.awaiting && window_private_empty());
    CHECK(wcsstr(spoken,L"Nie potwierdzono jego bieżącego odczytu") && mrw_fixture_requests==1u);
    window_key(NAV_BACK);CHECK(mrw_ui.pending && mrw_fixture_kind==MRW_CLOSE && mrw_fixture_requests==2u);
}
static void window_lifetime(void) {
    window_reset();MrwSource *pin=mrw_ui.current;mrw_ui_clear();CHECK(mrw_ui.current==pin && mrw_ui.pending);
    mrw_ui_invalidate();CHECK(mrw_ui.cancelled);int result=ACT_MENU_DISPATCHED;
    CHECK(mrw_ui_result(&result,&speech) && !result && !mrw_ui.awaiting && mrw_ui.owner);
    mrw_fixture_shown=TRUE;window_key(NAV_NEXT);CHECK(mrw_ui.open && mrw_fixture_requests==1u);
    window_reset();window_dispatch();ticks=mrw_ui.deadline;unsigned before=messages;
    CHECK(mrw_ui_step(17,NULL,&speech) && !mrw_ui.awaiting && mrw_ui.cancelled && messages==before+1u);
    CHECK(mrw_fixture_requests==1u);mrw_fixture_shown=TRUE;
    window_key(NAV_BACK);CHECK(mrw_ui.pending && mrw_fixture_requests==2u);
    window_opened();mrw_fixture_read_ok=FALSE;window_key(NAV_BACK);CHECK(!mrw_ui.pending && mrw_fixture_requests==1u);
    window_key(NAV_BACK);CHECK(mrw_fixture_requests==1u);
    mrw_fixture_read_ok=TRUE;window_key(NAV_BACK);CHECK(mrw_ui.pending && mrw_fixture_requests==2u);
    window_opened();focused=FALSE;CHECK(mrw_ui_step(17,NULL,&speech) && mrw_ui.open && !mrw_ui.pending);
    focused=TRUE;window_key(NAV_NEXT);CHECK(mrw_fixture_requests==1u);
    window_opened();window_key(NAV_BACK);window_dispatch();mrw_fixture_shown=FALSE;read_delay=8000u;
    before=messages;CHECK(mrw_ui_step(17,NULL,&speech));CHECK(mrw_ui.owner && !mrw_ui.awaiting && !wcsstr(spoken,L"Wrócono do ustawień"));
    CHECK(messages==before+1u && mrw_fixture_requests==2u);read_delay=0;
    window_key(NAV_NEXT);CHECK(!mrw_ui.owner);
    window_opened();window_key(NAV_BACK);window_dispatch();
    focused=FALSE;CHECK(mrw_ui_step(17,NULL,&speech) && mrw_ui.cancelled && mrw_ui.awaiting);
    focused=TRUE;mrw_fixture_shown=FALSE;before=messages;
    CHECK(mrw_ui_step(17,NULL,&speech) && !mrw_ui.awaiting && mrw_ui.owner && messages==before);
    CHECK(mrw_ui_step(17,NULL,&speech) && messages==before); /* No spontaneous late close success. */
    window_key(NAV_NEXT);CHECK(!mrw_ui.owner && wcsstr(spoken,L"Wrócono do ustawień"));
    window_opened();mrw_fixture_read_ok=FALSE;mrw_fixture_parent_closed=TRUE;mrw_fixture_shown=FALSE;
    input=NAV_NEXT;last_input_tick=ticks;
    CHECK(mrw_ui_step(17,NULL,&speech)==2 && !input && !mrw_ui.owner && !mrw_ui.current);
    window_opened();mrw_fixture_post_generation=2;
    window_key(NAV_BACK);CHECK(mrw_ui.pending && mrw_ui.cancelled);
    result=ACT_MENU_DISPATCHED;CHECK(mrw_ui_result(&result,&speech) && !mrw_ui.awaiting);
}
static void window_busy_read_completion(void) {
    static const int actions[]={NAV_AREA_NEXT,NAV_BACK,NAV_ACTIVATE};
    for(unsigned i=0;i<sizeof(actions)/sizeof(actions[0]);++i) {
        window_opened();if(actions[i]==NAV_ACTIVATE)window_key(NAV_AREA_PREV);
        MrwNavigation before_nav=mrw_ui.navigation;unsigned before_messages=messages;
        unsigned before_requests=mrw_fixture_requests;DWORD original=ticks;
        window_reader_busy=TRUE;window_key(actions[i]);
        CHECK(mrw_ui_read_waiting() && mrw_ui.read_action==actions[i] &&
            mrw_ui.read_tick==original && last_input_tick==original &&
            !memcmp(&before_nav,&mrw_ui.navigation,sizeof(before_nav)) &&
            mrw_fixture_requests==before_requests && messages==before_messages && window_private_empty());
        unsigned gates=gate_calls;
        for(unsigned retry=0;retry<2u;++retry) {
            ticks+=80u;CHECK(mrw_ui_step(17,NULL,&speech));
            CHECK(mrw_ui.read_action==actions[i] && mrw_ui.read_tick==original &&
                last_input_tick==original && mrw_ui_read_waiting() && gate_calls==gates &&
                mrw_fixture_requests==before_requests && messages==before_messages && window_private_empty());
        }
        ticks=original+299u;window_reader_busy=FALSE;CHECK(mrw_ui_step(17,NULL,&speech));
        CHECK(!mrw_ui.read_action && !mrw_ui_read_waiting() && window_private_empty());
        if(actions[i]==NAV_AREA_NEXT)
            CHECK(mrw_ui.navigation.area==MRWN_CATALOG && mrw_fixture_requests==before_requests &&
                messages==before_messages+1u && wcsstr(spoken,L"Zapis 1"));
        else CHECK(mrw_ui.pending && mrw_fixture_kind==MRW_CLOSE && mrw_fixture_requests==before_requests+1u);
        unsigned completed_requests=mrw_fixture_requests,completed_reads=window_reader_calls;
        for(unsigned idle=0;idle<3u;++idle)CHECK(mrw_ui_step(17,NULL,&speech));
        CHECK(mrw_fixture_requests==completed_requests && window_reader_calls==completed_reads && !mrw_ui.read_action);
    }
    /* A new physical read replaces Escape; it cannot leave a hidden close
     * intent to run after this later read completes. */
    window_opened();window_reader_busy=TRUE;window_key(NAV_BACK);DWORD first=mrw_ui.read_tick;
    ticks+=80u;window_key(NAV_AREA_NEXT);
    CHECK(mrw_ui.read_action==NAV_AREA_NEXT && mrw_ui.read_tick==first+80u && mrw_fixture_requests==1u);
    window_reader_busy=FALSE;CHECK(mrw_ui_step(17,NULL,&speech));
    CHECK(!mrw_ui.read_action && mrw_ui.navigation.area==MRWN_CATALOG && mrw_fixture_requests==1u);
    CHECK(mrw_ui_step(17,NULL,&speech) && mrw_fixture_requests==1u);
    /* Request refusal is terminal for this key, including refusal caused by
     * the actor's own fresh admission read. Never retain/repost a request. */
    window_opened();window_reader_busy=TRUE;window_key(NAV_BACK);
    ticks+=10u;window_reader_busy=FALSE;mrw_fixture_post_ok=FALSE;
    CHECK(mrw_ui_step(17,NULL,&speech));CHECK(!mrw_ui.read_action && !mrw_ui.pending && mrw_fixture_requests==2u);
    mrw_fixture_post_ok=TRUE;
    for(unsigned idle=0;idle<3u;++idle)CHECK(mrw_ui_step(17,NULL,&speech));
    CHECK(mrw_fixture_requests==2u && !mrw_ui.pending);
}
static void window_busy_read_cancellation(void) {
    for(unsigned loss=0;loss<12u;++loss) {
        window_opened();window_reader_busy=TRUE;window_key(NAV_BACK);
        CHECK(mrw_ui_read_waiting() && mrw_ui.read_action==NAV_BACK);
        if(loss==0u)ticks=mrw_ui.read_tick+300u;
        if(loss==1u)focused=FALSE;
        if(loss==2u)navigation_paused=1;
        if(loss==3u)pause_generation+=2;
        if(loss==4u)++mrw_ui.current->layout.identity;
        if(loss==5u)mrw_ui.navigation.area=MRWN_CATALOG;
        if(loss==6u)mrw_ui.pending=TRUE;
        if(loss==7u){mrw_ui.awaiting=TRUE;mrw_ui.cancelled=TRUE;}
        if(loss==8u)mrw_ui_invalidate();
        if(loss==9u)++mrw_ui.owner;
        if(loss==10u)++mrw_ui.navigation.position[MRWN_CATALOG];
        if(loss==11u)++mrw_ui.current->map.identity;
        CHECK(!mrw_ui_read_waiting());
        CHECK(mrw_ui_step(17,NULL,&speech));
        CHECK(!mrw_ui.read_action && window_private_empty() && mrw_fixture_requests==1u);
        focused=TRUE;navigation_paused=0;mrw_ui.pending=mrw_ui.awaiting=FALSE;
        window_reader_busy=FALSE;
        CHECK(mrw_ui_step(mrw_ui.owner,NULL,&speech));
        CHECK(!mrw_ui.read_action && mrw_fixture_requests==1u);
    }
    /* Full fresh proof taking the last millisecond is still too late.
     * The boundary is the original physical tick, not a retry's start. */
    window_opened();window_reader_busy=TRUE;window_key(NAV_BACK);
    DWORD original=mrw_ui.read_tick;ticks=original+299u;window_reader_busy=FALSE;read_delay=1u;
    CHECK(mrw_ui_step(17,NULL,&speech));
    CHECK(ticks==original+300u && !mrw_ui.read_action && !mrw_ui.pending &&
        mrw_fixture_requests==1u && window_private_empty());
    /* Continuous BUSY cannot renew either the input tick or the read TTL. */
    window_opened();window_reader_busy=TRUE;window_key(NAV_BACK);original=mrw_ui.read_tick;
    ticks=original+300u;unsigned calls=window_reader_calls;
    CHECK(mrw_ui_step(17,NULL,&speech));
    CHECK(window_reader_calls==calls && !mrw_ui.read_action && last_input_tick==original &&
        mrw_fixture_requests==1u && !mrw_ui_read_waiting());
    /* BUSY followed by an actual hard refusal is not a new waiting period. */
    window_opened();window_reader_busy=TRUE;window_key(NAV_BACK);
    window_reader_busy=FALSE;mrw_fixture_read_ok=FALSE;CHECK(mrw_ui_step(17,NULL,&speech));
    CHECK(!mrw_ui.read_action && mrw_fixture_requests==1u && window_private_empty());
    mrw_fixture_read_ok=TRUE;CHECK(mrw_ui_step(17,NULL,&speech));CHECK(mrw_fixture_requests==1u);
}
static void window_open_admission(void) {
    /* The older generic panel read must not consume SAVE first. Its BUSY
     * status is irrelevant to the separate complete MRW proof. */
    window_prepare();read_busy=TRUE;mrw_fixture_read_busy=TRUE;
    CHECK(!step(NAV_ACTIVATE));CHECK(mrw_ui_read_waiting() && !mrw_fixture_requests);
    ticks+=40u;mrw_fixture_read_busy=FALSE;CHECK(mrw_ui_step(17,NULL,&speech));
    CHECK(mrw_ui.pending && mrw_fixture_requests==1u);read_busy=FALSE;
    /* Outer window BUSY retains only this route. It cannot post from the
     * busy observer, and the normal step owes all live source checks. */
    window_prepare();input=NAV_ACTIVATE;last_input_tick=ticks;
    mre_ui_view_busy(&speech);
    CHECK(mrw_ui_read_waiting() && !mrw_fixture_requests && !mrw_ui.owner);
    ticks+=40u;CHECK(mrw_ui_step(17,NULL,&speech));
    CHECK(mrw_ui.pending && mrw_fixture_requests==1u);
    /* A stale local SAVE route is no permission when the full source has
     * changed. No fallback to a different row or old model is allowed. */
    window_prepare();input=NAV_ACTIVATE;last_input_tick=ticks;mre_ui_view_busy(&speech);
    ++live.root.identity;CHECK(mrw_ui_step(17,NULL,&speech));
    CHECK(!mrw_ui.pending && !mrw_fixture_requests && !mrw_ui.opening->waiting);
    /* Both the initial source and the actor's still-pure admission may be
     * busy. Neither creates a job or resets the original input lease. */
    for(unsigned second=0;second<2u;++second) {
        window_prepare();unsigned before=messages;DWORD original=ticks;
        mrw_fixture_read_busy=!second;mrw_fixture_admission_busy=second!=0u;
        CHECK(!step(NAV_ACTIVATE));CHECK(mrw_ui_read_waiting() && !mrw_ui.pending &&
            !mrw_ui.owner && !mrw_fixture_requests && messages==before);
        unsigned gates=gate_calls;
        ticks+=100u;CHECK(mrw_ui_step(17,NULL,&speech));
        CHECK(mrw_ui_read_waiting() && !mrw_fixture_requests && gate_calls==gates &&
            mrw_ui.opening->tick==original && last_input_tick==original);
        ticks=original+299u;mrw_fixture_read_busy=mrw_fixture_admission_busy=FALSE;
        CHECK(mrw_ui_step(17,NULL,&speech));
        CHECK(mrw_ui.pending && mrw_ui.owner==17u && mrw_fixture_requests==1u && !mrw_ui_read_waiting());
        int result=ACT_OCCLUDED;CHECK(mrw_ui_result(&result,&speech));
        CHECK(!mrw_ui.pending && !mrw_ui.awaiting && !mrw_ui.opening->waiting);
        for(unsigned i=0;i<3u;++i)CHECK(mrw_ui_step(17,NULL,&speech));
        CHECK(mrw_fixture_requests==1u); /* No replay after native rejection. */
    }
    for(unsigned loss=0;loss<10u;++loss) {
        window_prepare();mrw_fixture_read_busy=TRUE;CHECK(!step(NAV_ACTIVATE));
        CHECK(mrw_ui_read_waiting());
        if(loss==0u)ticks+=300u;
        if(loss==1u)focused=FALSE;
        if(loss==2u)navigation_paused=1;
        if(loss==3u)++pause_generation;
        if(loss==4u)++mre_ui.owner;
        if(loss==5u)mre_ui.area=MRU_RULES;
        if(loss==6u)++mre_ui.panel_position;
        if(loss==7u)++mre_ui.document->root.identity;
        if(loss==8u)++mgr_job.document.identity;
        if(loss==9u)input=NAV_BACK;
        CHECK(!mrw_ui_step(17,NULL,&speech));
        CHECK(!mrw_ui.opening->waiting && !mrw_ui.pending && !mrw_fixture_requests);
        if(loss==9u)CHECK(input==NAV_BACK); /* Parent must receive the new key. */
        focused=TRUE;navigation_paused=0;input=0;
        mrw_fixture_read_busy=FALSE;CHECK(!mrw_ui_step(17,NULL,&speech));
        CHECK(!mrw_fixture_requests);
    }
    /* The post boundary rechecks the original key after all admission reads. */
    window_prepare();mrw_fixture_admission_delay=300u;CHECK(!step(NAV_ACTIVATE));
    CHECK(!mrw_fixture_requests && !mrw_ui.pending && !mrw_ui.opening->waiting);
    window_prepare();mrw_fixture_admission_input=TRUE;
    last_input_tick=ticks;CHECK(!mrw_ui_open(NULL,&speech,ticks,pause_generation));
    CHECK(input==NAV_NEXT && !mrw_fixture_requests && !mrw_ui.pending && !mrw_ui.opening->waiting);
    input=0;
    /* A hard source refusal or attempted post is terminal, even if BUSY
     * preceded it. Recovery never sends the old Enter later. */
    for(unsigned post=0;post<2u;++post) {
        window_prepare();mrw_fixture_read_busy=TRUE;CHECK(!step(NAV_ACTIVATE));
        mrw_fixture_read_busy=FALSE;mrw_fixture_read_ok=post!=0u;mrw_fixture_post_ok=FALSE;
        CHECK(mrw_ui_step(17,NULL,&speech));CHECK(!mrw_ui.pending && !mrw_ui.opening->waiting);
        CHECK(mrw_fixture_requests==post);
        mrw_fixture_read_ok=mrw_fixture_post_ok=TRUE;CHECK(!mrw_ui_step(17,NULL,&speech));
        CHECK(mrw_fixture_requests==post);
    }
    window_prepare();mrw_fixture_read_busy=TRUE;CHECK(!step(NAV_ACTIVATE));
    mrw_ui_invalidate();CHECK(!mrw_ui_read_waiting() && !mrw_ui.opening->waiting && !mrw_fixture_requests);
}
int main(void) {
    window_read_and_return();window_catalog_navigation();window_private_lifetime();window_lifetime();
    window_busy_read_completion();window_busy_read_cancellation();
    window_open_admission();
    mrw_ui.pending=mrw_ui.awaiting=mrw_ui.open=FALSE;mrw_ui_clear();mre_ui.pending=FALSE;mre_ui_clear();
    printf("map_rules_preset_controller: %u checks, %u failures; synthetic services only\n",checks,failures);
    return failures?1:0;
}
