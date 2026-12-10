/* Pure keyboard fixtures. No hook, window, NVDA, EU5, setter or transport
 * is invoked. Tab changes presentation areas only in settings mode. */
#include "eu5access_inprocess.c"
#include <stdlib.h>

static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)

static void reset_keys(void) {
    ZeroMemory(held,sizeof(held)); ZeroMemory(swallowed,sizeof(swallowed));
    ZeroMemory(queue,sizeof(queue)); ZeroMemory(queue_ticks,sizeof(queue_ticks));
    queue_count=0; input_ready=FALSE; input_window=NULL; input_credits_mode=0;
    navigation_paused=0; pause_generation=0; toggle_held=toggle_swallowed=FALSE;
}
static BOOL fixture_event(DWORD key,BOOL down,BOOL up,unsigned mode,BOOL ready,
                          BOOL foreground,BOOL paused,DWORD age,BOOL control,BOOL shift,BOOL other) {
    BOOL allowed=input_allowed(ready && !paused,foreground,
                              input_key_modifiers(key,mode,control,shift,other),age) && input_context_key(key,mode);
    return key==VK_TAB?navigation_event_with_shift(key,down,up,allowed,shift):navigation_event(key,down,up,allowed);
}
static BOOL tab_event(BOOL down,BOOL up,unsigned mode,BOOL shift) {
    return fixture_event(VK_TAB,down,up,mode,TRUE,TRUE,FALSE,0,FALSE,shift,FALSE);
}
static void test_existing_modes(void) {
    const DWORD keys[]={VK_UP,VK_DOWN,VK_HOME,VK_END,VK_RETURN,VK_ESCAPE,VK_LEFT,VK_RIGHT,VK_SPACE,VK_TAB};
    for(unsigned mode=0;mode<5;++mode) {
        for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);++i) {
            DWORD key=keys[i]; BOOL expected;
            if(mode==2) expected=key==VK_ESCAPE;
            else if(key==VK_ESCAPE) expected=mode!=0;
            else if(key==VK_LEFT || key==VK_RIGHT) expected=mode==3;
            else if(key==VK_SPACE) expected=mode==4;
            else expected=key!=VK_TAB;
            CHECK(input_context_key(key,mode)==expected);
            CHECK(input_key_modifiers(key,mode,FALSE,TRUE,FALSE));
        }
        reset_keys();
        CHECK(!tab_event(TRUE,FALSE,mode,FALSE));
        CHECK(!tab_event(FALSE,TRUE,mode,FALSE) && !queue_count && !held[9]);
        CHECK(!tab_event(TRUE,FALSE,mode,TRUE));
        CHECK(!tab_event(FALSE,TRUE,mode,FALSE) && !queue_count && !swallowed[9]);
    }
}
static void test_settings_directions(void) {
    const DWORD keys[]={VK_UP,VK_DOWN,VK_HOME,VK_END,VK_RETURN,VK_ESCAPE,VK_LEFT,VK_RIGHT,VK_SPACE,VK_TAB};
    for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);++i) CHECK(input_context_key(keys[i],INPUT_MODE_SETTINGS));
    reset_keys();
    CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,FALSE));
    CHECK(queue_count==1 && held[9] && swallowed[9]);
    CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE)); /* Autorepeat cannot reverse the queued down. */
    CHECK(queue_count==1 && take_input()==NAV_AREA_NEXT && !queue_count);
    CHECK(tab_event(FALSE,TRUE,INPUT_MODE_SETTINGS,TRUE) && !held[9] && !swallowed[9]);
    CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE));
    CHECK(tab_event(FALSE,TRUE,INPUT_MODE_SETTINGS,FALSE)); /* Shift released before Tab-up. */
    CHECK(take_input()==NAV_AREA_PREV && !queue_count);
    CHECK(!navigation_event_with_shift(VK_TAB,FALSE,FALSE,TRUE,TRUE) && !queue_count);

    CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,FALSE));
    CHECK(fixture_event(VK_TAB,FALSE,TRUE,0,FALSE,FALSE,TRUE,300,FALSE,TRUE,TRUE));
    CHECK(take_input()==NAV_AREA_NEXT && !held[9] && !swallowed[9]); /* Key-up ownership survives lost focus/mode. */
    CHECK(!tab_event(TRUE,FALSE,0,FALSE));
    CHECK(!tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,FALSE) && !queue_count); /* Do not capture a native hold halfway. */
    CHECK(!tab_event(FALSE,TRUE,INPUT_MODE_SETTINGS,FALSE));
    CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,FALSE));
    CHECK(tab_event(FALSE,TRUE,INPUT_MODE_SETTINGS,FALSE));
    CHECK(take_input()==NAV_AREA_NEXT && !queue_count);
}
static void test_modifiers_and_gates(void) {
    const DWORD keys[]={VK_TAB,VK_SPACE,VK_LEFT,VK_RIGHT,VK_RETURN,VK_ESCAPE,VK_UP};
    for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);++i) {
        DWORD key=keys[i];
        CHECK(!input_key_modifiers(key,INPUT_MODE_SETTINGS,FALSE,FALSE,FALSE));
        CHECK(input_key_modifiers(key,INPUT_MODE_SETTINGS,TRUE,FALSE,FALSE));
        CHECK(input_key_modifiers(key,INPUT_MODE_SETTINGS,FALSE,FALSE,TRUE));
        CHECK(input_key_modifiers(key,INPUT_MODE_SETTINGS,FALSE,TRUE,FALSE)==(key!=VK_TAB));
        CHECK(input_key_modifiers(key,INPUT_MODE_SETTINGS,TRUE,TRUE,FALSE));
        CHECK(input_key_modifiers(key,INPUT_MODE_SETTINGS,FALSE,TRUE,TRUE));
    }
    /* Every disallowed down passes through, and a later context cannot take
     * over that same physical hold. Only a fresh down can become navigation. */
    for(unsigned condition=0;condition<7;++condition) {
        reset_keys();
        BOOL ready=condition!=0,foreground=condition!=1,paused=condition==2;
        DWORD age=condition==3?300:0;
        BOOL control=condition==4,other=condition==5;
        unsigned mode=condition==6?0:INPUT_MODE_SETTINGS;
        CHECK(!fixture_event(VK_TAB,TRUE,FALSE,mode,ready,foreground,paused,age,control,TRUE,other));
        CHECK(!tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE) && !queue_count);
        CHECK(!tab_event(FALSE,TRUE,INPUT_MODE_SETTINGS,FALSE));
        CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE));
        CHECK(tab_event(FALSE,TRUE,INPUT_MODE_SETTINGS,FALSE));
        CHECK(take_input()==NAV_AREA_PREV && !queue_count);
    }
    reset_keys();
    CHECK(fixture_event(VK_TAB,TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE,TRUE,FALSE,299,FALSE,FALSE,FALSE));
    CHECK(tab_event(FALSE,TRUE,INPUT_MODE_SETTINGS,FALSE));
    CHECK(take_input()==NAV_AREA_NEXT);
    CHECK(!fixture_event(VK_TAB,TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE,TRUE,FALSE,300,FALSE,FALSE,FALSE));
    CHECK(!tab_event(FALSE,TRUE,INPUT_MODE_SETTINGS,FALSE) && !queue_count);
}
static void test_settings_action_keys(void) {
    const DWORD keys[]={VK_SPACE,VK_LEFT,VK_RIGHT,VK_ESCAPE};
    const int actions[]={NAV_TOGGLE,NAV_LEFT,NAV_RIGHT,NAV_BACK};
    for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);++i) {
        reset_keys();
        CHECK(fixture_event(keys[i],TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE,TRUE,FALSE,0,FALSE,FALSE,FALSE));
        CHECK(fixture_event(keys[i],TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE,TRUE,FALSE,0,FALSE,FALSE,FALSE));
        CHECK(queue_count==1 && take_input()==actions[i] && !queue_count);
        CHECK(fixture_event(keys[i],FALSE,TRUE,0,FALSE,FALSE,TRUE,300,FALSE,TRUE,TRUE));
        CHECK(!fixture_event(keys[i],TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE,TRUE,FALSE,0,FALSE,TRUE,FALSE));
        CHECK(!fixture_event(keys[i],FALSE,TRUE,INPUT_MODE_SETTINGS,TRUE,TRUE,FALSE,0,FALSE,FALSE,FALSE) && !queue_count);
    }
}
static void test_pause_and_queue_clear(void) {
    reset_keys();
    CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE) && queue_count==1);
    CHECK(pause_event(TRUE,FALSE,TRUE,TRUE));
    CHECK(navigation_paused==1 && pause_generation==1 && !queue_count && !input_ready);
    CHECK(pause_event(FALSE,TRUE,FALSE,TRUE)); /* Swallowed pause chord release. */
    CHECK(fixture_event(VK_TAB,FALSE,TRUE,INPUT_MODE_SETTINGS,FALSE,TRUE,TRUE,0,FALSE,FALSE,FALSE));
    CHECK(!fixture_event(VK_TAB,TRUE,FALSE,INPUT_MODE_SETTINGS,TRUE,TRUE,TRUE,0,FALSE,TRUE,FALSE));
    CHECK(!fixture_event(VK_TAB,FALSE,TRUE,INPUT_MODE_SETTINGS,TRUE,TRUE,TRUE,0,FALSE,FALSE,FALSE));
    CHECK(!queue_count);
    CHECK(pause_event(TRUE,FALSE,TRUE,TRUE));
    CHECK(navigation_paused==0 && pause_generation==2);
    CHECK(pause_event(FALSE,TRUE,FALSE,TRUE));
    CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,FALSE) && queue_count==1);
    gate_input(FALSE); /* Controller invalidation clears stale cross-area actions. */
    CHECK(!queue_count && !input_ready && input_credits_mode==0);
    CHECK(tab_event(FALSE,TRUE,0,TRUE)); /* Still own the down captured before invalidation. */
    CHECK(!held[9] && !swallowed[9]);

    reset_keys();
    input_ready=TRUE;
    for(unsigned i=0;i<16;++i) {
        CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,(i&1u)!=0));
        CHECK(tab_event(FALSE,TRUE,INPUT_MODE_SETTINGS,FALSE));
    }
    CHECK(queue_count==16);
    CHECK(tab_event(TRUE,FALSE,INPUT_MODE_SETTINGS,FALSE));
    CHECK(!queue_count && !input_ready); /* Full queue fails closed. */
    CHECK(tab_event(FALSE,TRUE,0,FALSE));
    CHECK(!take_input());
}
int main(void) {
    test_existing_modes(); test_settings_directions(); test_modifiers_and_gates();
    test_settings_action_keys(); test_pause_and_queue_clear();
    printf("SETTINGS_NAVIGATION_SELFTEST checks=%u PASS; pure input fixtures; no EU5/NVDA/hooks/game calls\n",checks);
    return 0;
}
