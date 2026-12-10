#ifndef EU5ACCESS_TOOLTIP_INPUT
#define EU5ACCESS_TOOLTIP_INPUT
/* Included after the existing input lock and pause state. The LL hook sees
 * only a bounded worker snapshot. It owns a physical T down/up, never Alt.
 * A tooltip request has a separate queue so no existing view mistakes it for
 * movement, Enter or Escape. Provider validation runs on the worker/HWND. */
#include "tooltip_key_policy.h"
typedef struct {TtKeyGate gate;DWORD sent;} TtPhysicalRequest;
static TtKeyGate tt_input_gate;
static TtKeyState tt_input_key;
static TtPhysicalRequest tt_input_request;
static BOOL tt_input_pending;
static volatile LONG tt_left_alt_physical;

/* Observe modifiers, including injections, without owning their events. */
static void tt_input_observe_alt(const KBDLLHOOKSTRUCT *key,BOOL down,BOOL up,BOOL injected) {
    if(key->vkCode!=VK_LMENU && key->vkCode!=VK_MENU && key->vkCode!=VK_RMENU)return;
    LONG state=TT_ALT_UNKNOWN;
    if(key->vkCode!=VK_RMENU && key->scanCode==0x38 &&
       !(key->flags&(LLKHF_EXTENDED|LLKHF_INJECTED|LLKHF_LOWER_IL_INJECTED)) &&
       !injected && down!=up)
        state=down?TT_ALT_DOWN:TT_ALT_RELEASED;
    /* The physical key-up precedes the asynchronous state update. Retain
     * its provenance for an already accepted read, never for a new chord. */
    InterlockedExchange(&tt_left_alt_physical,state);
}

/* Caller holds input_lock. Retain ownership of a real held T until its up. */
static void tt_input_invalidate_locked(void) {
    ZeroMemory(&tt_input_gate,sizeof(tt_input_gate));
    ZeroMemory(&tt_input_request,sizeof(tt_input_request));tt_input_pending=FALSE;
}
static void tt_input_publish(BOOL ready,unsigned bindings,uintptr_t cookie,LONG generation) {
    AcquireSRWLockExclusive(&input_lock);
    if(!ready || !input_ready || InterlockedCompareExchange(&navigation_paused,0,0) ||
       generation!=InterlockedCompareExchange(&pause_generation,0,0)) {
        tt_input_invalidate_locked();
    } else {
        tt_input_gate.ready=TRUE;tt_input_gate.source_ready=cookie!=0;
        tt_input_gate.bindings=bindings;tt_input_gate.source_cookie=cookie;
        tt_input_gate.generation=(uint32_t)generation;
        tt_input_gate.tick=GetTickCount();tt_input_gate.window=(uintptr_t)input_window;
    }
    ReleaseSRWLockExclusive(&input_lock);
}
/* Caller holds input_lock. RAlt and NVDA/system chords always pass through. */
static BOOL tt_input_event(const KBDLLHOOKSTRUCT *key,BOOL down,BOOL up,BOOL foreground,BOOL injected) {
    TtKeyModifiers modifiers={
        (GetAsyncKeyState(VK_LMENU)&0x8000)!=0 &&
            InterlockedCompareExchange(&tt_left_alt_physical,0,0)==TT_ALT_DOWN,
        (GetAsyncKeyState(VK_RMENU)&0x8000)!=0,
        (GetAsyncKeyState(VK_CONTROL)&0x8000)!=0,(GetAsyncKeyState(VK_SHIFT)&0x8000)!=0,
        ((GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN)|GetAsyncKeyState(VK_INSERT)|
          GetAsyncKeyState(VK_CAPITAL))&0x8000)!=0};
    BOOL allowed=tt_key_allowed(&tt_input_gate,(uintptr_t)GetForegroundWindow(),foreground,
        GetTickCount(),(uint32_t)InterlockedCompareExchange(&pause_generation,0,0),
        InterlockedCompareExchange(&navigation_paused,0,0)!=0,&modifiers) &&
        key->scanCode==0x14 && !(key->flags&LLKHF_EXTENDED);
    int result=tt_key_event(&tt_input_key,key->vkCode,down,up,injected,allowed);
    if(result==TT_KEY_REQUEST) {
        if(tt_input_pending)tt_input_invalidate_locked();
        else {tt_input_request.gate=tt_input_gate;tt_input_request.sent=GetTickCount();tt_input_pending=TRUE;}
    }
    return result!=TT_KEY_PASS;
}
static BOOL tt_input_take(TtPhysicalRequest *request) {
    BOOL present;
    AcquireSRWLockExclusive(&input_lock);present=tt_input_pending;
    if(present && request)*request=tt_input_request;
    ZeroMemory(&tt_input_request,sizeof(tt_input_request));tt_input_pending=FALSE;
    ReleaseSRWLockExclusive(&input_lock);return present;
}
#endif
