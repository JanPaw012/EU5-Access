/* Pure hook/capture events with mocked foreground and key state. No EU5,
 * installed hook, keyboard injection, receiving-byte writes, speech or I/O. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
static HWND fixture_game=(HWND)(uintptr_t)0x123400u,fixture_foreground;
static SHORT fixture_async[256];static DWORD fixture_tick;
static BOOL fixture_enabled=TRUE,fixture_visible=TRUE,fixture_dialog;
static unsigned fixture_forwards;
static HWND fixture_GetForegroundWindow(void) { return fixture_foreground; }
static SHORT fixture_GetAsyncKeyState(int key) { return key>=0 && key<256?fixture_async[key]:0; }
static DWORD fixture_GetTickCount(void) { return fixture_tick; }
static BOOL fixture_IsWindowEnabled(HWND window) { (void)window;return fixture_enabled; }
static BOOL fixture_IsWindowVisible(HWND window) { (void)window;return fixture_visible; }
static DWORD fixture_GetWindowThreadProcessId(HWND window,LPDWORD pid) {
    if(pid) *pid=GetCurrentProcessId()+(window!=fixture_game);return 1;
}
static int fixture_GetClassNameW(HWND window,LPWSTR out,int limit) {
    (void)window;const WCHAR *value=fixture_dialog?L"#32770":L"EU5Game";
    size_t count=wcslen(value);if(limit<=0 || (size_t)limit<=count) return 0;
    memcpy(out,value,(count+1)*sizeof(WCHAR));return (int)count;
}
static LRESULT fixture_CallNextHookEx(HHOOK hook,int code,WPARAM message,LPARAM value) {
    (void)hook;(void)code;(void)message;(void)value;++fixture_forwards;return 42;
}
#define GetForegroundWindow fixture_GetForegroundWindow
#define GetAsyncKeyState fixture_GetAsyncKeyState
#define GetTickCount fixture_GetTickCount
#define IsWindowEnabled fixture_IsWindowEnabled
#define IsWindowVisible fixture_IsWindowVisible
#define GetWindowThreadProcessId fixture_GetWindowThreadProcessId
#define GetClassNameW fixture_GetClassNameW
#define CallNextHookEx fixture_CallNextHookEx
#include "eu5access_inprocess.c"
#undef GetForegroundWindow
#undef GetAsyncKeyState
#undef GetTickCount
#undef IsWindowEnabled
#undef IsWindowVisible
#undef GetWindowThreadProcessId
#undef GetClassNameW
#undef CallNextHookEx
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks;if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1); } } while(0)
static void reset(void) {
    InitializeSRWLock(&input_lock);ZeroMemory(&si_capture,sizeof(si_capture));
    ZeroMemory(fixture_async,sizeof(fixture_async));ZeroMemory(held,sizeof(held));ZeroMemory(swallowed,sizeof(swallowed));
    ZeroMemory(queue,sizeof(queue));ZeroMemory(queue_ticks,sizeof(queue_ticks));
    fixture_foreground=fixture_game;fixture_tick=100;fixture_enabled=fixture_visible=TRUE;fixture_dialog=FALSE;
    fixture_forwards=0;navigation_paused=0;pause_generation=7;toggle_held=toggle_swallowed=FALSE;
    queue_count=0;enter_unavailable_notice=0;input_ready=TRUE;input_credits_mode=INPUT_MODE_SETTINGS;
    input_window=fixture_game;input_tick=fixture_tick;
    si_capture_shield(fixture_game,pause_generation,TRUE);
}
static int event(DWORD key,BOOL down,BOOL up,BOOL foreground,BOOL injected,DWORD now) {
    AcquireSRWLockExclusive(&input_lock);
    int result=si_capture_event(key,down,up,foreground,injected,now);
    ReleaseSRWLockExclusive(&input_lock);return result;
}
static int physical(DWORD key,BOOL down) {
    int result=event(key,down,!down,fixture_foreground==fixture_game,FALSE,fixture_tick);
    if(key<256) fixture_async[key]=down?(SHORT)0x8000:0;
    return result;
}
static LRESULT hook(DWORD key,BOOL down,BOOL injected) {
    KBDLLHOOKSTRUCT data={0};data.vkCode=key;data.flags=injected?LLKHF_INJECTED:0;
    LRESULT result=keyboard_proc(HC_ACTION,down?WM_KEYDOWN:WM_KEYUP,(LPARAM)&data);
    if(key<256 && !injected) fixture_async[key]=down?(SHORT)0x8000:0;
    return result;
}
int main(void) {
    DWORD tick;
    reset();CHECK(si_capture_phase(&tick)==SI_CAPTURE_IDLE);
    CHECK(event(VK_UP,TRUE,FALSE,TRUE,FALSE,100)==0 && !si_capture.owned[VK_UP]);
    CHECK(physical('A',TRUE)==1 && si_capture.owned['A']);
    CHECK(physical('A',FALSE)==1 && !si_capture.owned['A']);
    fixture_async[VK_INSERT]=(SHORT)0x8000;
    CHECK(event('H',TRUE,FALSE,TRUE,FALSE,100)==0); /* NVDA chord in paused receiver mode. */
    fixture_async[VK_INSERT]=0;fixture_async[VK_CONTROL]=(SHORT)0x8000;
    CHECK(event('C',TRUE,FALSE,TRUE,FALSE,100)==0);fixture_async[VK_CONTROL]=0;
    CHECK(event('A',FALSE,TRUE,TRUE,FALSE,100)==-1); /* Foreign old down's release, receiver0. */
    CHECK(event(256,TRUE,FALSE,TRUE,FALSE,100)==0);
    CHECK(event('A',FALSE,FALSE,TRUE,FALSE,100)==0 && si_capture.phase==SI_CAPTURE_IDLE);
    reset();fixture_async['A']=(SHORT)0x8000;
    CHECK(!si_capture_arm(fixture_game,pause_generation) && si_capture.phase==SI_CAPTURE_IDLE);
    CHECK(physical('A',FALSE)==-1);CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(!si_capture_arm(fixture_game,pause_generation)); /* Cannot rearm an active capture. */
    reset();fixture_foreground=(HWND)(uintptr_t)0x7777;
    CHECK(!si_capture_arm(fixture_game,pause_generation));
    fixture_foreground=fixture_game;fixture_dialog=TRUE;CHECK(!si_capture_arm(fixture_game,pause_generation));
    fixture_dialog=FALSE;fixture_enabled=FALSE;CHECK(!si_capture_arm(fixture_game,pause_generation));
    fixture_enabled=TRUE;navigation_paused=1;CHECK(!si_capture_arm(fixture_game,pause_generation));
    navigation_paused=0;CHECK(!si_capture_arm(fixture_game,pause_generation+1));
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));fixture_tick=110;
    CHECK(physical('A',TRUE)==-1 && si_capture.key=='A' && si_capture.forward_up);
    CHECK(si_capture_phase(&tick)==SI_CAPTURE_KEY && tick==110);
    CHECK(physical('A',TRUE)==1 && !si_capture.owned['A'] && si_capture.forward_up);
    CHECK(physical('B',TRUE)==1 && si_capture.owned['B']);
    CHECK(physical('B',FALSE)==1 && !si_capture.owned['B']);
    CHECK(event('A',FALSE,TRUE,TRUE,TRUE,111)==1 && si_capture.forward_up && si_capture.held['A']);
    CHECK(physical('A',FALSE)==-1 && !si_capture.forward_up && !si_capture.held['A']);
    CHECK(si_capture.key=='A' && si_capture.phase==SI_CAPTURE_KEY);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(physical(VK_UP,TRUE)==-1);si_capture_stop();
    CHECK(si_capture.phase==SI_CAPTURE_IDLE && si_capture.forward_up);
    CHECK(physical(VK_UP,TRUE)==1 && !si_capture.owned[VK_UP]);
    CHECK(!si_capture_arm(fixture_game,pause_generation));
    CHECK(physical(VK_UP,FALSE)==-1);CHECK(si_capture_arm(fixture_game,pause_generation));
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(event('A',TRUE,FALSE,TRUE,TRUE,100)==1 && si_capture.phase==SI_CAPTURE_ARMED && !si_capture.held['A']);
    CHECK(event('A',FALSE,TRUE,TRUE,TRUE,100)==1 && si_capture.phase==SI_CAPTURE_ARMED);
    CHECK(event(VK_CONTROL,TRUE,FALSE,TRUE,TRUE,100)==1 && !si_capture.held[VK_CONTROL]);
    CHECK(physical(VK_CONTROL,TRUE)==-1 && si_capture.held[VK_CONTROL]);
    CHECK(physical('A',TRUE)==-1);
    CHECK(physical(VK_CONTROL,TRUE)==1 && !si_capture.owned[VK_CONTROL]);
    CHECK(physical(VK_CONTROL,FALSE)==-1);
    CHECK(physical(VK_MENU,TRUE)==1 && si_capture.owned[VK_MENU]); /* New modifier cannot replace the chosen key. */
    CHECK(physical(VK_MENU,FALSE)==1 && !si_capture.owned[VK_MENU]);
    CHECK(physical('A',FALSE)==-1);
    static const DWORD reserved[]={VK_INSERT,VK_CAPITAL,VK_LWIN,VK_RWIN};
    for(unsigned i=0;i<4;++i) {
        reset();CHECK(si_capture_arm(fixture_game,pause_generation));
        CHECK(physical(reserved[i],TRUE)==1 && si_capture.phase==SI_CAPTURE_STOP && !si_capture.key);
        CHECK(physical(reserved[i],FALSE)==1 && !si_capture.owned[reserved[i]]);
        reset();fixture_async[reserved[i]]=(SHORT)0x8000;CHECK(!si_capture_arm(fixture_game,pause_generation));
    }
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));fixture_async[VK_INSERT]=(SHORT)0x8000;
    CHECK(event('A',TRUE,FALSE,TRUE,FALSE,100)==1 && si_capture.phase==SI_CAPTURE_STOP && !si_capture.key);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));++pause_generation;
    CHECK(physical('A',TRUE)==1 && si_capture.phase==SI_CAPTURE_STOP && !si_capture.key);
    CHECK(physical('A',FALSE)==1);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));navigation_paused=1;
    CHECK(physical('A',TRUE)==1 && si_capture.phase==SI_CAPTURE_STOP);CHECK(physical('A',FALSE)==1);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));fixture_foreground=(HWND)(uintptr_t)0x7777;
    CHECK(physical('A',TRUE)==0 && si_capture.phase==SI_CAPTURE_STOP && !si_capture.owned['A']);
    CHECK(event('B',TRUE,FALSE,FALSE,TRUE,100)==0); /* No foreign app injected-key shield. */
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));CHECK(physical('A',TRUE)==-1);
    fixture_foreground=(HWND)(uintptr_t)0x7777;navigation_paused=1;++pause_generation;
    CHECK(event('A',FALSE,TRUE,FALSE,TRUE,101)==1 && si_capture.forward_up);
    CHECK(physical('A',FALSE)==-1 && !si_capture.forward_up);
    reset();CHECK(physical('B',TRUE)==1);fixture_foreground=(HWND)(uintptr_t)0x7777;
    CHECK(event('B',FALSE,TRUE,FALSE,TRUE,100)==1 && si_capture.owned['B']);
    CHECK(physical('B',FALSE)==1 && !si_capture.owned['B']);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(event('A',FALSE,TRUE,TRUE,FALSE,100)==1 && si_capture.phase==SI_CAPTURE_ARMED); /* No held key-up can become native capture. */
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(event('A',TRUE,FALSE,TRUE,FALSE,15099)==-1 && si_capture.phase==SI_CAPTURE_KEY);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(event('A',TRUE,FALSE,TRUE,FALSE,15100)==1 && si_capture.phase==SI_CAPTURE_STOP && !si_capture.key);
    reset();fixture_tick=UINT32_MAX-100u;CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(event('A',TRUE,FALSE,TRUE,FALSE,fixture_tick+15000u)==1 && si_capture.phase==SI_CAPTURE_STOP);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));
    si_capture_shield(fixture_game,pause_generation+1,TRUE);CHECK(si_capture.phase==SI_CAPTURE_STOP);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));CHECK(physical('A',TRUE)==-1);
    si_capture_shield(fixture_game,pause_generation,FALSE);
    CHECK(si_capture.phase==SI_CAPTURE_IDLE && si_capture.forward_up && !si_capture.shield);
    CHECK(physical('A',TRUE)==1);CHECK(physical('A',FALSE)==-1 && !si_capture.forward_up);

    /* An uncertain native gate is discharged only by the HWND actor. UI
     * clear/invalidate/stop/generation changes cannot remove its shield. */
    reset();si_capture_block(fixture_game,pause_generation);
    CHECK(si_capture.blocked && si_capture.shield && si_capture.phase==SI_CAPTURE_STOP);
    si_capture_stop();si_capture_shield(NULL,0,FALSE);
    CHECK(si_capture.blocked && si_capture.shield && si_capture.window==fixture_game &&
          si_capture.generation==pause_generation && si_capture.phase==SI_CAPTURE_STOP);
    si_capture_shield((HWND)(uintptr_t)0x7777,pause_generation+1,TRUE);
    si_capture_block((HWND)(uintptr_t)0x7777,pause_generation+1);
    CHECK(si_capture.window==fixture_game && si_capture.generation==pause_generation);
    CHECK(!si_capture_unblock((HWND)(uintptr_t)0x7777) && si_capture.blocked);
    CHECK(!si_capture_arm(fixture_game,pause_generation));
    navigation_paused=1;++pause_generation;
    CHECK(event(VK_UP,TRUE,FALSE,FALSE,FALSE,101)==1 && si_capture.owned[VK_UP]); /* Same HWND, invalid ordinary foreground gate. */
    CHECK(event(VK_UP,FALSE,TRUE,FALSE,TRUE,102)==1 && si_capture.owned[VK_UP] && si_capture.blocked);
    CHECK(physical(VK_UP,FALSE)==1 && !si_capture.owned[VK_UP] && si_capture.blocked);
    CHECK(physical(VK_CONTROL,TRUE)==1 && si_capture.owned[VK_CONTROL]);
    CHECK(physical(VK_CONTROL,FALSE)==1 && !si_capture.owned[VK_CONTROL]);
    CHECK(physical(VK_INSERT,TRUE)==1);CHECK(physical(VK_INSERT,FALSE)==1);
    CHECK(event('A',FALSE,TRUE,TRUE,FALSE,103)==-1); /* Finish an old forwarded down, never a new down. */
    fixture_foreground=(HWND)(uintptr_t)0x7777;
    CHECK(physical('B',TRUE)==0 && !si_capture.owned['B']);
    CHECK(event('C',TRUE,FALSE,FALSE,TRUE,104)==0 && si_capture.blocked);
    CHECK(si_capture_unblock(fixture_game) && !si_capture.blocked && si_capture.phase==SI_CAPTURE_IDLE);
    si_capture_shield(NULL,0,FALSE);CHECK(!si_capture.shield);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));CHECK(physical('A',TRUE)==-1);
    si_capture_block(fixture_game,pause_generation);si_capture_stop();si_capture_shield(NULL,0,FALSE);
    CHECK(physical('A',TRUE)==1 && si_capture.forward_up && !si_capture.owned['A']);
    CHECK(physical('A',FALSE)==-1 && !si_capture.forward_up && si_capture.blocked);
    CHECK(si_capture_unblock(fixture_game));
    reset();si_capture_block(fixture_game,pause_generation);
    CHECK(hook(VK_CONTROL,TRUE,FALSE)==1);CHECK(hook(VK_SHIFT,TRUE,FALSE)==1);
    CHECK(hook(VK_F12,TRUE,FALSE)==1 && navigation_paused && si_capture.blocked && toggle_swallowed);
    CHECK(hook(VK_CONTROL,FALSE,FALSE)==1);CHECK(hook(VK_SHIFT,FALSE,FALSE)==1);
    CHECK(hook(VK_F12,FALSE,FALSE)==1 && !toggle_swallowed && si_capture.blocked);
    si_capture_stop();si_capture_shield(NULL,0,FALSE);
    CHECK(hook(VK_RETURN,TRUE,FALSE)==1 && si_capture.blocked && !queue_count);
    CHECK(hook(VK_RETURN,FALSE,FALSE)==1 && si_capture.blocked);

    /* Main callback ownership: the Enter that opened capture is not its key. */
    reset();CHECK(hook(VK_RETURN,TRUE,FALSE)==1 && swallowed[4] && queue_count==1);
    CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(hook(VK_RETURN,TRUE,FALSE)==1 && si_capture.phase==SI_CAPTURE_ARMED);
    CHECK(hook(VK_RETURN,FALSE,TRUE)==1 && swallowed[4] && si_capture.held[VK_RETURN]);
    CHECK(hook(VK_RETURN,FALSE,FALSE)==1 && !swallowed[4] && !si_capture.owned[VK_RETURN]);
    CHECK(hook(VK_RETURN,TRUE,FALSE)==42 && si_capture.phase==SI_CAPTURE_KEY && queue_count==1);
    si_capture_stop();CHECK(hook(VK_RETURN,TRUE,FALSE)==1 && queue_count==1);
    CHECK(hook(VK_RETURN,FALSE,FALSE)==42 && !si_capture.forward_up && !swallowed[4]);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(hook(VK_F12,TRUE,FALSE)==42 && si_capture.key==VK_F12);
    CHECK(hook(VK_CONTROL,TRUE,FALSE)==1);CHECK(hook(VK_SHIFT,TRUE,FALSE)==1);
    CHECK(hook(VK_F12,TRUE,FALSE)==1 && !navigation_paused && si_capture.forward_up);
    CHECK(hook(VK_F12,FALSE,FALSE)==42 && !si_capture.forward_up && !navigation_paused);
    reset();CHECK(si_capture_arm(fixture_game,pause_generation));
    CHECK(hook(VK_CONTROL,TRUE,FALSE)==42);CHECK(hook(VK_SHIFT,TRUE,FALSE)==42);
    CHECK(hook(VK_F12,TRUE,FALSE)==1 && navigation_paused && si_capture.phase==SI_CAPTURE_STOP && toggle_swallowed);
    CHECK(hook(VK_CONTROL,FALSE,FALSE)==42);CHECK(hook(VK_SHIFT,FALSE,FALSE)==42);
    CHECK(hook(VK_F12,TRUE,FALSE)==1 && si_capture.owned[VK_F12]);
    CHECK(hook(VK_F12,FALSE,TRUE)==1 && toggle_swallowed && toggle_held);
    CHECK(hook(VK_F12,FALSE,FALSE)==1 && !toggle_swallowed && !toggle_held && !si_capture.owned[VK_F12]);
    si_capture_stop();si_capture_shield(fixture_game,pause_generation,FALSE);
    CHECK(hook(VK_CONTROL,TRUE,FALSE)==42);CHECK(hook(VK_SHIFT,TRUE,FALSE)==42);
    CHECK(hook(VK_F12,TRUE,FALSE)==1 && !navigation_paused);
    printf("SettingsInputCaptureSelfTest: %u PASS\n",checks);return 0;
}
