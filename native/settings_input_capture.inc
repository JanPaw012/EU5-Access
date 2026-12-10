/* Accessibility owns the popup keyboard until explicit single-key capture.
 * This state belongs to our DLL. The native receiving byte is bracketed on
 * HWND separately; no VK/scancode conversion or synthetic key is used. */
/* Quarantined after PID50452: opening a slot could leave the failure shield
 * swallowing modifier keys. Do not re-enable without a new proven design. */
#include "settings_input_policy.h"
enum { SI_CAPTURE_IDLE,SI_CAPTURE_ARMED,SI_CAPTURE_KEY,SI_CAPTURE_STOP };
typedef struct StInputCapture {
    HWND window; LONG generation; DWORD started,key_tick,key;
    unsigned phase; BOOL shield,held[256],owned[256],forward_up,blocked;
} StInputCapture;
static StInputCapture si_capture;
static BOOL si_modifier_key(DWORD key) {
    return key==VK_CONTROL || key==VK_LCONTROL || key==VK_RCONTROL ||
        key==VK_SHIFT || key==VK_LSHIFT || key==VK_RSHIFT ||
        key==VK_MENU || key==VK_LMENU || key==VK_RMENU;
}
static BOOL si_reserved_key(DWORD key) {
    return key==VK_INSERT || key==VK_CAPITAL || key==VK_LWIN || key==VK_RWIN;
}
static BOOL si_reserved_held(void) {
    return ((GetAsyncKeyState(VK_INSERT)|GetAsyncKeyState(VK_CAPITAL)|
        GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN))&0x8000)!=0;
}
static BOOL si_navigation_owned(DWORD key) {
    static const DWORD keys[10]={VK_UP,VK_DOWN,VK_HOME,VK_END,VK_RETURN,VK_ESCAPE,
        VK_RIGHT,VK_LEFT,VK_SPACE,VK_TAB};
    for(unsigned i=0;i<10;++i) if(key==keys[i]) return swallowed[i];
    return FALSE;
}
static void si_capture_shield(HWND window,LONG generation,BOOL enabled) {
    AcquireSRWLockExclusive(&input_lock);
    /* Only the HWND actor may discharge an uncertain native receive gate.
     * Presentation invalidation must not redirect or remove this shield. */
    if(si_capture.blocked) {
        si_capture.phase=SI_CAPTURE_STOP;si_capture.shield=TRUE;
        ReleaseSRWLockExclusive(&input_lock);return;
    }
    if(enabled && si_capture.phase!=SI_CAPTURE_IDLE &&
        (window!=si_capture.window || generation!=si_capture.generation)) si_capture.phase=SI_CAPTURE_STOP;
    si_capture.shield=enabled;si_capture.window=enabled?window:NULL;si_capture.generation=generation;
    if(!enabled) si_capture.phase=SI_CAPTURE_IDLE;
    ReleaseSRWLockExclusive(&input_lock);
}
static BOOL si_capture_arm(HWND window,LONG generation) {
    if(!SI_INPUT_ACTIONS_ENABLED) return FALSE;
    BOOL ready=FALSE;
    AcquireSRWLockExclusive(&input_lock);
    if(window && si_capture.shield && !si_capture.blocked && si_capture.phase==SI_CAPTURE_IDLE && !si_capture.forward_up &&
       si_capture.window==window && GetForegroundWindow()==window &&
       own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0) &&
       generation==InterlockedCompareExchange(&pause_generation,0,0)) {
        ready=TRUE;
        for(unsigned i=0;i<256;++i) {
            BOOL physical=(GetAsyncKeyState((int)i)&0x8000)!=0;
            if(physical && i>=VK_BACK && !si_modifier_key(i) &&
                (si_reserved_key(i) || (!si_capture.owned[i] && !si_navigation_owned(i)))) ready=FALSE;
            /* A down swallowed by our hook remains ours even before Windows
             * updates AsyncKeyState, and until its actual up is accounted for. */
            si_capture.held[i]=physical || si_capture.owned[i] || si_navigation_owned(i);
        }
        if(ready) {
            si_capture.phase=SI_CAPTURE_ARMED;si_capture.generation=generation;si_capture.started=GetTickCount();
            si_capture.key_tick=0;si_capture.key=0;
        }
    }
    ReleaseSRWLockExclusive(&input_lock);return ready;
}
static unsigned si_capture_phase(DWORD *tick) {
    unsigned phase;
    AcquireSRWLockShared(&input_lock);phase=si_capture.phase;
    if(tick) *tick=phase==SI_CAPTURE_KEY?si_capture.key_tick:si_capture.started;
    ReleaseSRWLockShared(&input_lock);return phase;
}
static void si_capture_stop(void) {
    AcquireSRWLockExclusive(&input_lock);
    si_capture.phase=si_capture.blocked?SI_CAPTURE_STOP:SI_CAPTURE_IDLE;
    ReleaseSRWLockExclusive(&input_lock);
}
static void si_capture_block(HWND window,LONG generation) {
    if(!SI_INPUT_ACTIONS_ENABLED) return;
    if(!window) return;
    AcquireSRWLockExclusive(&input_lock);
    if(!si_capture.blocked || si_capture.window==window) {
        si_capture.blocked=TRUE;si_capture.shield=TRUE;si_capture.phase=SI_CAPTURE_STOP;
        si_capture.window=window;si_capture.generation=generation;
    }
    ReleaseSRWLockExclusive(&input_lock);
}
/* Actor-only: call on HWND after fresh proof of native receiving zero. */
static BOOL si_capture_unblock(HWND window) {
    BOOL cleared=FALSE;AcquireSRWLockExclusive(&input_lock);
    if(window && si_capture.blocked && si_capture.window==window) {
        si_capture.blocked=FALSE;si_capture.phase=SI_CAPTURE_IDLE;cleared=TRUE;
    }
    ReleaseSRWLockExclusive(&input_lock);return cleared;
}
/* Called under input_lock. -1 forwards this actual event and skips ordinary
 * accessibility processing; +1 swallows it; zero uses normal navigation. */
static int si_capture_event(DWORD key,BOOL down,BOOL up,BOOL foreground,BOOL injected,DWORD now) {
    if(!SI_INPUT_ACTIONS_ENABLED) return 0;
    if(key>=256 || down==up) return 0;
    /* Synthetic events never become the selected actual key, never release
     * actual ownership, and never forward the selected physical key's up. */
    if(injected) return ((si_capture.shield && (foreground || si_capture.blocked) && GetForegroundWindow()==si_capture.window) ||
        (up && (si_capture.owned[key] || (si_capture.forward_up && key==si_capture.key))))?1:0;
    if(up && si_capture.owned[key]) {
        si_capture.owned[key]=FALSE;si_capture.held[key]=FALSE;return 1;
    }
    if(up && si_capture.forward_up && key==si_capture.key) {
        si_capture.forward_up=FALSE;si_capture.held[key]=FALSE;return -1;
    }
    if(down && si_capture.forward_up && key==si_capture.key) {
        /* HWND may have paused native recording while this key is still down.
         * Its repeat must not turn into ordinary accessibility navigation. */
        si_capture.held[key]=TRUE;return 1;
    }
    if(!si_capture.shield) return 0;
    if(si_capture.blocked) {
        /* Unknown native ownership permits no new actual down in this HWND,
         * including modifiers/NVDA keys. Releases already forwarded before
         * the failure may finish; our owned releases were consumed above.
         * Ctrl+Shift+F12 remains main's explicit pause/recovery boundary. */
        if(GetForegroundWindow()!=si_capture.window) return 0;
        si_capture.phase=SI_CAPTURE_STOP;
        if(down) {si_capture.held[key]=TRUE;si_capture.owned[key]=TRUE;return 1;}
        si_capture.held[key]=FALSE;return -1;
    }
    if(!foreground || GetForegroundWindow()!=si_capture.window) {
        if(si_capture.phase!=SI_CAPTURE_IDLE) si_capture.phase=SI_CAPTURE_STOP;
        return 0;
    }
    if(si_capture.generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       InterlockedCompareExchange(&navigation_paused,0,0)) {
        if(si_capture.phase!=SI_CAPTURE_IDLE) si_capture.phase=SI_CAPTURE_STOP;
        else return 0;
    }
    unsigned phase=si_capture.phase;
    if(phase==SI_CAPTURE_ARMED && now-si_capture.started>=15000) si_capture.phase=phase=SI_CAPTURE_STOP;
    if((phase==SI_CAPTURE_ARMED || phase==SI_CAPTURE_KEY || phase==SI_CAPTURE_STOP) &&
        (si_reserved_key(key) || si_reserved_held())) {
        si_capture.phase=SI_CAPTURE_STOP;
        if(down) {
            if(!(si_capture.forward_up && key==si_capture.key)) si_capture.owned[key]=TRUE;
            si_capture.held[key]=TRUE;
        }
        return 1;
    }
    if(phase==SI_CAPTURE_ARMED) {
        if(si_modifier_key(key)) {si_capture.held[key]=down;return -1;}
        BOOL held_key=si_capture.held[key];si_capture.held[key]=down;
        if(down) {
            if(!held_key) {
                si_capture.key=key;si_capture.key_tick=now;si_capture.phase=SI_CAPTURE_KEY;si_capture.forward_up=TRUE;
                return -1;
            }
            si_capture.owned[key]=TRUE;return 1;
        }
        /* An unselected up must not enter native recording. Foreign held
         * downs block arm; our already-owned downs have the earlier up path. */
        return 1;
    }
    if(phase==SI_CAPTURE_KEY || phase==SI_CAPTURE_STOP) {
        if(si_modifier_key(key)) {
            BOOL was_held=si_capture.held[key];si_capture.held[key]=down;
            if(up) return -1;
            if(!was_held) si_capture.owned[key]=TRUE;
            return 1;
        }
        if(down) {
            /* Swallow auto-repeat without stealing the actual key's up. */
            if(!(si_capture.forward_up && key==si_capture.key)) si_capture.owned[key]=TRUE;
            si_capture.held[key]=TRUE;return 1;
        }
        return 1;
    }
    /* Native recording is paused in this mode. Keep ordinary navigation in
     * our layer; unrelated unmodified keys do not reach the game's popup. */
    if(si_modifier_key(key) || key==VK_F12 || si_reserved_key(key) || si_reserved_held() ||
        ((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_SHIFT)|GetAsyncKeyState(VK_MENU))&0x8000)) return 0;
    if(key==VK_UP || key==VK_DOWN || key==VK_HOME || key==VK_END || key==VK_RETURN || key==VK_ESCAPE) return 0;
    if(down) {si_capture.owned[key]=TRUE;si_capture.held[key]=TRUE;return 1;}
    /* The native receiver is paused in IDLE. Let an actual unowned release
     * finish a down that predates our shield; owned releases were swallowed. */
    return up?-1:1;
}
