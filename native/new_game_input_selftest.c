/* Czysta bramka i zdarzenia nawigacji. Bez haka, GUI, EU5, generowania
 * klawiszy, capture, wywołań gry i zmian konfiguracji. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "new_game_input.inc"
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
typedef struct NgInputFixtureState {
    BOOL held[10],swallowed[10];int queue[16],queue_count;DWORD queue_ticks[16];
} NgInputFixtureState;
static void reset_input(void) {
    InitializeSRWLock(&input_lock);ZeroMemory(held,sizeof(held));ZeroMemory(swallowed,sizeof(swallowed));
    ZeroMemory(queue,sizeof(queue));ZeroMemory(queue_ticks,sizeof(queue_ticks));queue_count=0;
    input_ready=FALSE;input_credits_mode=0;input_window=NULL;
    toggle_held=toggle_swallowed=FALSE;navigation_paused=pause_generation=0;
}
static NgInputFixtureState current_state(void) {
    NgInputFixtureState s={0};memcpy(s.held,held,sizeof(held));memcpy(s.swallowed,swallowed,sizeof(swallowed));
    memcpy(s.queue,queue,sizeof(queue));memcpy(s.queue_ticks,queue_ticks,sizeof(queue_ticks));s.queue_count=queue_count;return s;
}
/* Tylko czysta decyzja konsumowania, taka jak nowa gałąź przed normalną
 * nawigacją; nie symulujemy urządzenia ani instalowanego hooka Windows. */
static BOOL fixture_event_modified(DWORD key,BOOL down,BOOL up,BOOL injected,
                          unsigned mode,BOOL ready,BOOL foreground,BOOL paused,BOOL modifiers) {
    if(ng_input_synthetic_block(key,injected,mode,ready && !modifiers,foreground,paused)) return TRUE;
    if(injected && (mode==INPUT_MODE_NEW_GAME || mode==INPUT_MODE_MAP || mode==INPUT_MODE_MAP_TREE || mode==INPUT_MODE_MAP_CONTENT || mode==INPUT_MODE_MAP_LIST_BUTTON) && modifiers) return FALSE;
    AcquireSRWLockExclusive(&input_lock);
    BOOL consume=navigation_event(key,down,up,ready && foreground && !paused && !modifiers);
    ReleaseSRWLockExclusive(&input_lock);return consume;
}
static BOOL fixture_event(DWORD key,BOOL down,BOOL up,BOOL injected,
                          unsigned mode,BOOL ready,BOOL foreground,BOOL paused) {
    return fixture_event_modified(key,down,up,injected,mode,ready,foreground,paused,FALSE);
}
/* The actual Tab gate and physical down/up ownership, without an installed
 * hook. Direction is captured at down; later Shift/context cannot change it. */
static BOOL fixture_tab_event(BOOL down,BOOL up,unsigned mode,BOOL ready,
                             BOOL foreground,BOOL paused,BOOL control,BOOL shift,
                             BOOL other,DWORD age) {
    BOOL allowed=input_allowed(ready && !paused,foreground,
        input_key_modifiers(VK_TAB,mode,control,shift,other),age) && input_context_key(VK_TAB,mode);
    return navigation_event_with_shift(VK_TAB,down,up,allowed,shift);
}
static void map_list_button_input(void) {
    const DWORD allowed[]={VK_UP,VK_DOWN,VK_HOME,VK_END,VK_RETURN,VK_ESCAPE,VK_TAB,VK_SPACE};
    for(unsigned key=0;key<256;++key) {
        BOOL expected=FALSE;
        for(unsigned i=0;i<sizeof(allowed)/sizeof(allowed[0]);++i)if(key==allowed[i])expected=TRUE;
        CHECK(input_context_key(key,INPUT_MODE_MAP_LIST_BUTTON)==expected);
    }
    CHECK(!input_context_key(VK_SPACE,INPUT_MODE_MAP) && !input_context_key(VK_SPACE,INPUT_MODE_MAP_TREE));
    CHECK(!input_key_modifiers(VK_TAB,INPUT_MODE_MAP_LIST_BUTTON,FALSE,TRUE,FALSE));
    for(unsigned flags=1;flags<8;++flags)
        CHECK(input_key_modifiers(VK_SPACE,INPUT_MODE_MAP_LIST_BUTTON,(flags&1)!=0,(flags&2)!=0,(flags&4)!=0));
    for(unsigned flags=0;flags<8;++flags) {
        BOOL ready=(flags&1)!=0,foreground=(flags&2)!=0,paused=(flags&4)!=0;
        reset_input();
        CHECK(fixture_event(VK_SPACE,TRUE,FALSE,TRUE,INPUT_MODE_MAP_LIST_BUTTON,ready,foreground,paused)==(flags==3));
        CHECK(!queue_count && held[8]==(flags!=3) && !swallowed[8]);
        reset_input();
        CHECK(fixture_event(VK_SPACE,TRUE,FALSE,FALSE,INPUT_MODE_MAP_LIST_BUTTON,ready,foreground,paused)==(flags==3));
        CHECK(queue_count==(flags==3?1:0));if(flags==3)CHECK(queue[0]==NAV_TOGGLE);
        /* Releasing a consumed physical down remains ours after focus/mode
         * changes; an unowned Space does not acquire ownership on key-up. */
        CHECK(fixture_event(VK_SPACE,FALSE,TRUE,FALSE,INPUT_MODE_MAP,FALSE,FALSE,TRUE)==(flags==3));
        CHECK(!held[8] && !swallowed[8]);
    }
}
int main(void) {
    CHECK(SI_INPUT_ACTIONS_ENABLED==0);
    const DWORD action_keys[2]={VK_RETURN,VK_SPACE};
    /* Wszystkie osiem kombinacji gotowości/fokusu/pauzy: blokowanie tylko
     * obu syntetycznych klawiszy w dedykowanym aktywnym trybie6. */
    for(unsigned mode=0;mode<=INPUT_MODE_MAP_CONTENT;++mode) for(unsigned flags=0;flags<8;++flags) for(unsigned key=0;key<2;++key) {
        BOOL ready=(flags&1)!=0,foreground=(flags&2)!=0,paused=(flags&4)!=0;
        BOOL expected=(mode==INPUT_MODE_NEW_GAME || ((mode==INPUT_MODE_MAP || mode==INPUT_MODE_MAP_TREE || mode==INPUT_MODE_MAP_CONTENT) && key==0)) && flags==3;
        CHECK(ng_input_synthetic_block(action_keys[key],TRUE,mode,ready,foreground,paused)==expected);
        CHECK(!ng_input_synthetic_block(action_keys[key],FALSE,mode,ready,foreground,paused));
    }
    const DWORD safe_keys[]={VK_TAB,VK_ESCAPE,VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_HOME,VK_END,
        VK_INSERT,VK_CAPITAL,VK_LWIN,VK_RWIN,VK_CONTROL,VK_LCONTROL,VK_RCONTROL,
        VK_SHIFT,VK_LSHIFT,VK_RSHIFT,VK_MENU,VK_LMENU,VK_RMENU,VK_F12,VK_F4,
        VK_DELETE,VK_BACK,'A',0,255,256,UINT32_MAX};
    for(unsigned i=0;i<sizeof(safe_keys)/sizeof(safe_keys[0]);++i)
        CHECK(!ng_input_synthetic_block(safe_keys[i],TRUE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
    CHECK(!ng_input_synthetic_block(VK_RETURN,TRUE,UINT32_MAX,TRUE,TRUE,FALSE));
    CHECK(INPUT_MODE_NEW_GAME!=INPUT_MODE_SETTINGS);
    CHECK(INPUT_MODE_MAP!=INPUT_MODE_NEW_GAME && INPUT_MODE_MAP!=INPUT_MODE_SETTINGS);
    const DWORD map_nav[]={VK_UP,VK_DOWN,VK_HOME,VK_END,VK_RETURN,VK_ESCAPE,VK_TAB};
    for(unsigned key=0;key<256;++key) {
        BOOL expected=FALSE;
        for(unsigned i=0;i<sizeof(map_nav)/sizeof(map_nav[0]);++i) if(key==map_nav[i]) expected=TRUE;
        CHECK(input_context_key(key,INPUT_MODE_MAP)==expected);
        CHECK(input_context_key(key,INPUT_MODE_MAP_TREE)==(expected || key==VK_LEFT || key==VK_RIGHT));
        CHECK(input_context_key(key,INPUT_MODE_MAP_CONTENT)==(expected || key==VK_LEFT || key==VK_RIGHT));
    }
    /* No capture/shield in the map mode. Modifier handling and system keys
     * keep the same pass-through policy as the established plain actions. */
    for(unsigned flags=1;flags<8;++flags) {
        CHECK(input_key_modifiers(VK_RETURN,INPUT_MODE_MAP,(flags&1)!=0,(flags&2)!=0,(flags&4)!=0));
        reset_input();NgInputFixtureState saved=current_state();
        CHECK(!fixture_event_modified(VK_RETURN,TRUE,FALSE,TRUE,INPUT_MODE_MAP,TRUE,TRUE,FALSE,TRUE));
        CHECK(!fixture_event_modified(VK_RETURN,FALSE,TRUE,TRUE,INPUT_MODE_MAP,TRUE,TRUE,FALSE,TRUE));
        NgInputFixtureState actual=current_state();CHECK(!memcmp(&saved,&actual,sizeof(saved)));
    }
    /* Only settings/map areas admit Shift+Tab. All other modified map keys,
     * and Ctrl/Alt/Windows/NVDA Insert or CapsLock with Tab, remain outside
     * accessibility navigation. The hook combines those latter keys as other. */
    for(unsigned mode=0;mode<=INPUT_MODE_MAP_CONTENT;++mode) {
        BOOL area_mode=mode==INPUT_MODE_SETTINGS || mode==INPUT_MODE_MAP || mode==INPUT_MODE_MAP_TREE || mode==INPUT_MODE_MAP_CONTENT;
        CHECK(input_key_modifiers(VK_TAB,mode,FALSE,TRUE,FALSE)==!area_mode);
    }
    for(unsigned mode=INPUT_MODE_MAP;mode<=INPUT_MODE_MAP_CONTENT;++mode) {
        for(unsigned key=0;key<256;++key)
            CHECK(input_key_modifiers(key,mode,FALSE,TRUE,FALSE)==(key!=VK_TAB));
        for(unsigned flags=1;flags<8;++flags) {
            BOOL control=(flags&1)!=0,shift=(flags&2)!=0,other=(flags&4)!=0;
            BOOL blocked=control || other;
            CHECK(input_key_modifiers(VK_TAB,mode,control,shift,other)==blocked);
            reset_input();
            CHECK(fixture_tab_event(TRUE,FALSE,mode,TRUE,TRUE,FALSE,control,shift,other,0)==!blocked);
            CHECK(queue_count==(blocked?0:1));
            if(!blocked) CHECK(queue[0]==NAV_AREA_PREV);
            CHECK(fixture_tab_event(FALSE,TRUE,mode,TRUE,TRUE,FALSE,control,shift,other,0)==!blocked);
            CHECK(!held[9] && !swallowed[9]);
        }
        /* Ready/focus/pause combinations and stale readiness never enqueue a
         * map Tab; no capture shield is used as a fallback after refusal. */
        for(unsigned flags=0;flags<8;++flags) {
            reset_input();BOOL ready=(flags&1)!=0,focus=(flags&2)!=0,paused=(flags&4)!=0;
            CHECK(fixture_tab_event(TRUE,FALSE,mode,ready,focus,paused,FALSE,FALSE,FALSE,0)==(flags==3));
            CHECK(queue_count==(flags==3?1:0));
            CHECK(fixture_tab_event(FALSE,TRUE,mode,FALSE,FALSE,TRUE,FALSE,FALSE,FALSE,999)==(flags==3));
            CHECK(!held[9] && !swallowed[9]);
        }
        reset_input();CHECK(!fixture_tab_event(TRUE,FALSE,mode,TRUE,TRUE,FALSE,FALSE,FALSE,FALSE,300));
        CHECK(queue_count==0);CHECK(!fixture_tab_event(FALSE,TRUE,mode,TRUE,TRUE,FALSE,FALSE,FALSE,FALSE,300));
        for(unsigned shift=0;shift<2;++shift) for(unsigned after=0;after<4;++after) {
            reset_input();CHECK(fixture_tab_event(TRUE,FALSE,mode,TRUE,TRUE,FALSE,FALSE,shift,FALSE,299));
            CHECK(held[9] && swallowed[9] && queue_count==1);
            CHECK(queue[0]==(shift?NAV_AREA_PREV:NAV_AREA_NEXT));
            CHECK(fixture_tab_event(TRUE,FALSE,mode,TRUE,TRUE,FALSE,FALSE,!shift,FALSE,0));
            CHECK(queue_count==1 && queue[0]==(shift?NAV_AREA_PREV:NAV_AREA_NEXT));
            if(after==1) {
                gate_input_mode(FALSE,0);CHECK(queue_count==0 && !input_ready);
            } else if(after==2) {
                CHECK(pause_event(TRUE,FALSE,TRUE,TRUE));
                CHECK(navigation_paused && pause_generation==1 && queue_count==0 && !input_ready);
            }
            CHECK(fixture_tab_event(FALSE,TRUE,after?0:mode,after==0,after!=3,after==2,
                                    FALSE,!shift,FALSE,999));
            CHECK(!held[9] && !swallowed[9]);
            CHECK(!fixture_tab_event(FALSE,TRUE,mode,TRUE,TRUE,FALSE,FALSE,shift,FALSE,0));
            if(after==2) CHECK(pause_event(FALSE,TRUE,FALSE,FALSE));
        }
        /* A pending/unknown context does not own a new down. Becoming ready
         * while that same key is held must not create a delayed area switch. */
        reset_input();CHECK(!fixture_tab_event(TRUE,FALSE,0,FALSE,TRUE,FALSE,FALSE,FALSE,FALSE,0));
        CHECK(!fixture_tab_event(TRUE,FALSE,mode,TRUE,TRUE,FALSE,FALSE,FALSE,FALSE,0));
        CHECK(queue_count==0);CHECK(!fixture_tab_event(FALSE,TRUE,mode,TRUE,TRUE,FALSE,FALSE,FALSE,FALSE,0));
        CHECK(fixture_tab_event(TRUE,FALSE,mode,TRUE,TRUE,FALSE,FALSE,FALSE,FALSE,0));
        CHECK(queue_count==1 && queue[0]==NAV_AREA_NEXT);
        CHECK(fixture_tab_event(FALSE,TRUE,mode,TRUE,TRUE,FALSE,FALSE,FALSE,FALSE,0));
    }
    /* Syntetyczny up nie przejmuje ani nie zwalnia własności realnego down.
     * Realny up jest nadal konsumowany, także po utracie kontekstu. */
    for(unsigned k=0;k<2;++k) for(unsigned after=0;after<3;++after) {
        DWORD key=action_keys[k];unsigned slot=k?8u:4u;reset_input();
        CHECK(fixture_event(key,TRUE,FALSE,FALSE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
        CHECK(held[slot] && swallowed[slot] && queue_count==1 && queue[0]==(k?NAV_TOGGLE:NAV_ACTIVATE));
        NgInputFixtureState before=current_state();
        CHECK(fixture_event(key,TRUE,FALSE,TRUE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
        CHECK(fixture_event(key,FALSE,TRUE,TRUE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
        NgInputFixtureState synthetic=current_state();CHECK(!memcmp(&before,&synthetic,sizeof(before)));
        /* Powtórzenie fizycznego down zachowuje jedno żądanie. */
        CHECK(fixture_event(key,TRUE,FALSE,FALSE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE) && queue_count==1);
        BOOL focus=after!=1,pause=after==2;
        CHECK(fixture_event(key,FALSE,TRUE,FALSE,INPUT_MODE_NEW_GAME,TRUE,focus,pause));
        CHECK(!held[slot] && !swallowed[slot] && queue_count==1);
    }
    /* Brak poprzedniego realnego naciśnięcia: fałszywy down/up nie tworzy
     * żądania, stanu held ani własności późniejszego fizycznego up. */
    for(unsigned k=0;k<2;++k) {
        reset_input();NgInputFixtureState before=current_state();
        CHECK(fixture_event(action_keys[k],TRUE,FALSE,TRUE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
        CHECK(fixture_event(action_keys[k],FALSE,TRUE,TRUE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
        NgInputFixtureState after=current_state();CHECK(!memcmp(&before,&after,sizeof(before)));
        CHECK(!fixture_event(action_keys[k],FALSE,TRUE,FALSE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
    }
    /* Inny rzeczywisty klawisz w kolejce także nie jest czyszczony przez
     * syntetyczną aktywację. Nie ograniczamy standardowych strzałek. */
    reset_input();CHECK(fixture_event(VK_DOWN,TRUE,FALSE,FALSE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
    NgInputFixtureState before=current_state();
    CHECK(fixture_event(VK_RETURN,TRUE,FALSE,TRUE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
    CHECK(fixture_event(VK_SPACE,FALSE,TRUE,TRUE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
    NgInputFixtureState after=current_state();CHECK(!memcmp(&before,&after,sizeof(before)));
    CHECK(fixture_event(VK_DOWN,FALSE,TRUE,FALSE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
    /* NVDA/system modifiers pass synthetic action keys through and cannot
     * release a real held Enter/Space or append/clear navigation requests. */
    for(unsigned k=0;k<2;++k) for(unsigned flags=1;flags<8;++flags) {
        reset_input();DWORD key=action_keys[k];
        CHECK(fixture_event(key,TRUE,FALSE,FALSE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
        NgInputFixtureState saved=current_state();
        BOOL modifiers=input_key_modifiers(key,INPUT_MODE_NEW_GAME,(flags&1)!=0,(flags&2)!=0,(flags&4)!=0);
        CHECK(modifiers);
        CHECK(!fixture_event_modified(key,TRUE,FALSE,TRUE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE,modifiers));
        CHECK(!fixture_event_modified(key,FALSE,TRUE,TRUE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE,modifiers));
        NgInputFixtureState unchanged=current_state();CHECK(!memcmp(&saved,&unchanged,sizeof(saved)));
        CHECK(fixture_event(key,FALSE,TRUE,FALSE,INPUT_MODE_NEW_GAME,TRUE,TRUE,FALSE));
    }
    map_list_button_input();
    printf("NewGameInputSelfTest: %u PASS\n",checks);return 0;
}
