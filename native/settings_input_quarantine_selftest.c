/* Containment proof only: no hooks installed, game opened, receiving byte
 * written, native callback, speech, key injection or profile file touched. */
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}} while(0)
int main(void) {
    CHECK(SI_INPUT_ACTIONS_ENABLED==0);
    InitializeSRWLock(&input_lock);InitializeSRWLock(&si_native_lock);
    for(unsigned phase=SI_CAPTURE_IDLE;phase<=SI_CAPTURE_STOP;++phase) {
        ZeroMemory(&si_capture,sizeof(si_capture));
        si_capture.phase=phase;si_capture.shield=TRUE;si_capture.blocked=TRUE;
        si_capture.window=(HWND)(uintptr_t)1;
        for(unsigned key=0;key<256;++key) for(unsigned injected=0;injected<2;++injected) {
            CHECK(si_capture_event(key,TRUE,FALSE,TRUE,injected,123)==0);
            CHECK(si_capture_event(key,FALSE,TRUE,TRUE,injected,123)==0);
            CHECK(si_capture_event(key,TRUE,FALSE,FALSE,injected,123)==0);
        }
        CHECK(!si_capture_arm(si_capture.window,0));CHECK(!si_capture_wake());
        /* Uncertain stale state cannot activate a new shield or native gate. */
        ZeroMemory(&si_capture,sizeof(si_capture));si_capture_block((HWND)(uintptr_t)1,7);
        CHECK(!si_capture.blocked && !si_capture.shield && si_capture.phase==SI_CAPTURE_IDLE);
        si_capture_safety_on_hwnd();CHECK(!si_capture.blocked);
    }
    for(unsigned operation=SI_OP_SHOW;operation<=SI_OP_RESTORE;++operation) {
        ActivationRequest request={0},prepared;OkBinding binding={0};
        request.settings_input_action=TRUE;request.settings_input_operation=operation;
        CHECK(si_checked_call(&request,&binding)==ACT_DISABLED);
        memset(&prepared,0xA5,sizeof(prepared));
        CHECK(!si_prepare_request(NULL,NULL,operation,NULL,NULL,0,NULL,&prepared));
        ActivationRequest empty={0};CHECK(!memcmp(&empty,&prepared,sizeof(empty)));
    }
    ActivationRequest prepared,empty={0};memset(&prepared,0xA5,sizeof(prepared));
    CHECK(!si_prepare_restore_request(NULL,NULL,&prepared));CHECK(!memcmp(&empty,&prepared,sizeof(empty)));
    BOOL available=TRUE;CHECK(si_undo_available(NULL,&available) && !available);
    CHECK(!si_restore_bindings(NULL));
    BOOL returned=TRUE;CHECK(!si_step(NULL,NULL,NULL,NULL,0,&returned) && !returned);
    CHECK(!si_ui.pending && !si_ui.awaiting);
    printf("SETTINGS_INPUT_QUARANTINE_SELFTEST checks=%u PASS; no EU5/hooks/native calls/keys/config\n",checks);
    return 0;
}
