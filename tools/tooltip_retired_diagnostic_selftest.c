/* Actual Core retirement/capture/formatter over owned synthetic state.
 * The only replacement is the final file I/O sink. No EU5, game RPM, hook,
 * native method, input, private speech or request replay is performed. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
static void retired_fixture_emit(const char *,unsigned);
#define TTA_DIAGNOSTIC_EMIT retired_fixture_emit
#include "../native/eu5access_inprocess.c"
#undef TTA_DIAGNOSTIC_EMIT
#include "menu_popup_diagnostic_fixtures.inc"

static unsigned checks,emitted,speech_calls,max_current,max_retired;
static char captured[TTA_DIAGNOSTIC_LINE_CAPACITY];
static TnpTxn *owned_provider;
static TteDocument *owned_result;
static TtStack *owned_stack;
static TtUiScratch *owned_scratch;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
static void retired_fixture_emit(const char *line,unsigned bytes) {
    CHECK(line && bytes && bytes<sizeof(captured) && strlen(line)==bytes);
    memcpy(captured,line,bytes+1u);++emitted;
}
static BOOL retired_fixture_speech(const WCHAR *text,BOOL interrupt,void *opaque) {
    (void)text;(void)interrupt;(void)opaque;++speech_calls;return TRUE;
}
static void owned_fixture(void) {
    ZeroMemory(&tt_access,sizeof(tt_access));ZeroMemory(&tt_transport_state,sizeof(tt_transport_state));
    ZeroMemory(&tt_transport_last_profile,sizeof(tt_transport_last_profile));
    ZeroMemory(&thu_state,sizeof(thu_state));
    tt_transport_callbacks=tt_transport_cancelled=tt_transport_stopping=tt_transport_disabled=0;
    tt_transport_environment_reason=TT_ENV_NONE;tt_transport_hook=NULL;
    thu_callbacks=thu_stopping=0;thu_hook=NULL;
    ZeroMemory(owned_provider,sizeof(*owned_provider));ZeroMemory(owned_result,sizeof(*owned_result));
    ZeroMemory(owned_stack,sizeof(*owned_stack));
    emitted=speech_calls=0;captured[0]=0;
    tt_access.result=owned_result;tt_access.ui.stack=owned_stack;tt_access.ui.scratch=owned_scratch;
    tt_access.ui.callbacks.speak_private=retired_fixture_speech;
    tt_access.exact_verified=TRUE;tt_access.issued_active=tt_access.issued_request_pinned=TRUE;
    tt_access.issued=(TtUiTicket){.serial=9001u,.kind=TT_UI_REQUEST_CHILD};
    tt_access.ui.pending=tt_access.issued;tt_access.ui.serial=44u;
    tt_access.issued_request.serial=tt_access.issued.serial;
    tt_access.issued_request.kind=TT_TRANSPORT_NESTED;
    tt_access.issued_request.source.source=0x11110000u;
    tt_access.issued_request.source.context=0x22220000u;
    tt_access.issued_request.key_tick=GetTickCount()-100u;
    tt_access.issued_provider=owned_provider;
    owned_provider->serial=tt_access.issued.serial;owned_provider->phase=TNP_DONE;
    owned_provider->failure_recorded=TRUE;owned_provider->failure_phase=TNP_WAIT_WITNESS;
    owned_provider->failure_witness_result=TNF_LIST_CHANGED;
    owned_provider->failure_snapshot_stage=TNF_SNAPSHOT_LISTS_BEFORE;
    owned_provider->failure_list_kind=2u;owned_provider->failure_list_reason=56u;
    owned_provider->failure_list_mask=4u;
    owned_provider->sync_state=TNP_SYNC_ATTEMPTED;
    owned_provider->sync_diagnostic.result=TNF_LIST_CHANGED;
    owned_provider->sync_diagnostic.clause=17u;
    owned_provider->sync_diagnostic.list.kind=2u;owned_provider->sync_diagnostic.list.reason=56u;
    owned_provider->sync_diagnostic.list.mask=4u;
}
static void completed_profile(TtTransportProfile *p,uint64_t serial) {
    ZeroMemory(p,sizeof(*p));p->serial=serial;p->valid=p->engine_stage_valid=p->boundary_valid=TRUE;
    p->engine_stage=141u;p->source_calls=3u;p->source_ticks=123u;p->source_max_ticks=61u;
    p->actor_ticks=777u;p->chain_ticks=9u;p->frequency=1000000u;
    p->boundary.frequency=1000000u;p->boundary.boundary_calls=4u;p->boundary.boundary_ticks=98u;
    p->boundary.factory_calls=1u;p->boundary.factory_ticks=12u;
}
static void capture_and_latch(void) {
    TtaRetiredRecord r,zero={0};owned_fixture();memset(&r,0xA5,sizeof(r));
    CHECK(!tta_retired_capture(NULL,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) && !memcmp(&r,&zero,sizeof(r)));
    CHECK(!tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,NULL));
    ++tt_access.issued_request.serial;
    CHECK(!tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) && !memcmp(&r,&zero,sizeof(r)));
    --tt_access.issued_request.serial;
    tta_terminal_diagnostic_latch(&tt_access,TT_PENDING);CHECK(!tt_access.diagnostic_ui_valid);
    tta_terminal_diagnostic_latch(&tt_access,TT_TIMEOUT);
    tta_terminal_diagnostic_latch(&tt_access,TT_CLOSED);
    CHECK(tt_access.diagnostic_ui_valid && tt_access.diagnostic_ui_serial==9001u &&
        tt_access.diagnostic_ui_result==TT_TIMEOUT);
    completed_profile(&tt_transport_last_profile,9001u);
    CHECK(tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) &&
        r.serial==9001u && r.kind==TT_UI_REQUEST_CHILD && r.ui_result_valid && r.ui_result==TT_TIMEOUT &&
        r.profile.valid && r.profile.serial==9001u && r.profile.source_calls==3u && r.provider_valid &&
        r.natural_phase==TNP_DONE && r.witness_result==TNF_LIST_CHANGED && r.sync.state==1u &&
        r.sync.diagnostic.clause==17u && r.source==0x11110000u && r.context==0x22220000u);
    tta_terminal_diagnostic_reset(&tt_access);
    CHECK(tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) &&
        !r.ui_result_valid && !r.ui_result); /* Unknown is not an alleged TT_OK. */
    tt_access.diagnostic_ui_valid=TRUE;tt_access.diagnostic_ui_serial=9000u;
    tt_access.diagnostic_ui_result=TT_CLOSED;
    CHECK(tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) &&
        !r.ui_result_valid && !r.ui_result);
    tt_access.issued_provider=NULL;
    CHECK(tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) && !r.provider_valid &&
        !r.natural_phase && !r.witness_result && !r.sync.state);
    tt_access.issued_provider=owned_provider;++owned_provider->serial;
    CHECK(tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) && !r.provider_valid &&
        !r.witness_list_reason && !r.sync.diagnostic.clause);
    --owned_provider->serial;owned_provider->phase=TNP_WAIT_WITNESS;
    CHECK(tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) && !r.provider_valid);
    owned_provider->phase=TNP_QUARANTINE;
    CHECK(tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) && r.provider_valid);
    tt_transport_last_profile.serial=9000u;
    CHECK(tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) &&
        !r.profile.valid && !r.profile.serial && !r.profile.source_calls && r.provider_valid);
    /* No live provider may be inspected, even a deliberately unreadable pointer. */
    tt_access.issued_provider=(TnpTxn *)(uintptr_t)1;
    tt_transport_state.phase=TT_TRANSPORT_EXECUTING;
    CHECK(!tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) && !memcmp(&r,&zero,sizeof(r)));
    tt_transport_state.phase=TT_TRANSPORT_IDLE;tt_transport_callbacks=1;
    CHECK(!tta_retired_capture(&tt_access,TT_TRANSPORT_TIMEOUT,TTE_STALE,&r) && !memcmp(&r,&zero,sizeof(r)));
    tt_transport_callbacks=0;tt_access.issued_provider=owned_provider;
}
static void late_completion(void) {
    owned_fixture();TtaFrame frames[TT_STACK_LIMIT];memcpy(frames,tt_access.frame,sizeof(frames));
    /* Actual cancellation invalidates the UI ticket. No current UI/origin
     * may be visited on its later completion; the sentinel catches that. */
    tta_terminal_diagnostic_latch(&tt_access,TT_TIMEOUT);
    tt_ui_cancel_pending(&tt_access.ui);tt_access.ui.stack=(TtStack *)(uintptr_t)1;
    tt_access.origin_source.source=0xAAAAu;tt_access.origin_source.context=0xBBBBu;
    tt_transport_state.phase=TT_TRANSPORT_EXECUTING;tt_transport_state.request=tt_access.issued_request;
    tt_transport_state.result=TT_TRANSPORT_TIMEOUT;tt_transport_cancelled=1;
    tt_access.issued_provider=(TnpTxn *)(uintptr_t)1;owned_result->loaded=TRUE;
    tta_poll();
    CHECK(!emitted && tt_access.issued_active && tt_access.issued_request_pinned &&
        !owned_result->loaded && !speech_calls && tt_access.ui.stack==(TtStack *)(uintptr_t)1);
    CHECK(!memcmp(frames,tt_access.frame,sizeof(frames)) && tt_transport_state.phase==TT_TRANSPORT_EXECUTING);
    /* Retirement is observed only after DONE/callback0; actual poll copies
     * the final profile, formats once, then releases issued ownership. */
    tt_access.issued_provider=owned_provider;tt_transport_state.phase=TT_TRANSPORT_DONE;
    tt_transport_state.engine_result=TTE_STALE;
    completed_profile(&tt_transport_state.profile,tt_access.issued.serial);
    tta_poll();
    CHECK(emitted==1u && strstr(captured,"stage=retired serial=9001 kind=2 source=11110000 context=22220000 ") &&
        strstr(captured,"ui_result_valid=1 ui_result=12 ") && strstr(captured,"profile_serial=9001 profile_valid=1 ") &&
        strstr(captured,"source_calls=3 source_us=123 ") && strstr(captured,"provider_valid=1 "));
    CHECK(!strstr(captured,"aaaa") && !strstr(captured,"bbbb") && !strstr(captured,"depth=") &&
        !strstr(captured,"speech=") && !strstr(captured,"ui_validation="));
    CHECK(!tt_access.issued_active && !tt_access.issued_provider && !tt_access.issued_request_pinned &&
        !tt_access.issued_request.serial && !tt_access.diagnostic_ui_valid && !owned_result->loaded);
    CHECK(!speech_calls && !memcmp(frames,tt_access.frame,sizeof(frames)) &&
        tt_access.ui.stack==(TtStack *)(uintptr_t)1 && !tt_transport_busy());
    tta_poll();CHECK(emitted==1u && !speech_calls); /* No second record, speech, frame or replay. */

    owned_fixture();tt_ui_cancel_pending(&tt_access.ui);
    tt_access.ui.stack=(TtStack *)(uintptr_t)1;tt_access.issued_provider=NULL;
    tt_transport_state.phase=TT_TRANSPORT_DONE;tt_transport_state.request=tt_access.issued_request;
    tt_transport_state.result=TT_TRANSPORT_CANCELLED;tt_transport_state.engine_result=TTE_STALE;
    tta_poll();CHECK(emitted==1u && strstr(captured,"ui_result_valid=0 ui_result=0 ") &&
        strstr(captured,"profile_serial=0 profile_valid=0 ") && strstr(captured,"provider_valid=0 ") && !speech_calls);
}
static void actual_pending_exit(void) {
    const TtUiAction actions[]={TT_UI_ESCAPE,TT_UI_INVALIDATE};
    for(unsigned i=0;i<sizeof(actions)/sizeof(actions[0]);++i) {
        owned_fixture();tt_transport_state.phase=TT_TRANSPORT_EXECUTING;
        tt_transport_state.request=tt_access.issued_request;
        tt_transport_state.result=TT_TRANSPORT_PENDING;
        TtResult navigation=tta_ui_action_local(actions[i]);
        CHECK(navigation==(actions[i]==TT_UI_ESCAPE?TT_CLOSED:TT_STALE) &&
            !tt_ui_pending(&tt_access.ui) && !tt_access.diagnostic_ui_valid &&
            tt_access.issued_active && tt_transport_cancelled && !emitted);
        unsigned before=speech_calls;CHECK(before==(actions[i]==TT_UI_ESCAPE?1u:0u));
        /* A navigation result is not the result of opening the child. */
        tt_access.ui.stack=(TtStack *)(uintptr_t)1;tt_transport_state.phase=TT_TRANSPORT_DONE;
        tt_transport_state.engine_result=TTE_STALE;
        tta_poll();CHECK(emitted==1u && strstr(captured,"ui_result_valid=0 ui_result=0 ") &&
            speech_calls==before && !tt_access.issued_active);
        tta_poll();CHECK(emitted==1u && speech_calls==before);
    }
}
static unsigned field_count(const char *line) {
    unsigned count=0;for(;*line;++line)if(*line=='=')++count;return count;
}
static void actual_format_bounds(void) {
    TtaRetiredRecord r={0};char line[TTA_DIAGNOSTIC_LINE_CAPACITY+8u];
    memset(line,0xA5,sizeof(line));CHECK(!tta_retired_format(line,sizeof(line),NULL) && !line[0]);
    CHECK(!tta_retired_format(NULL,0,&r));
    r.serial=UINT64_MAX;r.source=r.context=UINTPTR_MAX;
    r.kind=r.transport=r.engine=r.ui_result=r.elapsed_ms=UINT_MAX;
    r.ui_result_valid=r.provider_valid=TRUE;
    completed_profile(&r.profile,UINT64_MAX);r.profile.engine_stage=UINT_MAX;
    r.profile.source_calls=UINT64_MAX;r.profile.frequency=1u;
    r.profile.source_ticks=r.profile.source_max_ticks=UINT64_MAX/1000000u;
    r.profile.actor_ticks=r.profile.chain_ticks=UINT64_MAX/1000000u;
    r.profile.environment_reason=r.profile.source_failure=UINT_MAX;
    r.profile.boundary.frequency=1u;
    r.profile.boundary.boundary_calls=r.profile.boundary.factory_calls=UINT64_MAX;
    r.profile.boundary.boundary_ticks=r.profile.boundary.factory_ticks=UINT64_MAX/1000000u;
    r.natural_phase=r.failure_phase=r.witness_result=r.witness_stage=UINT_MAX;
    r.witness_list_kind=r.witness_list_reason=r.witness_list_mask=UINT_MAX;
    r.sync.state=UINT_MAX;r.sync.diagnostic.result=(TnfResult)UINT_MAX;
    r.sync.diagnostic.clause=r.sync.diagnostic.list.kind=r.sync.diagnostic.list.reason=r.sync.diagnostic.list.mask=UINT_MAX;
    unsigned bytes=tta_retired_format(line,TTA_DIAGNOSTIC_LINE_CAPACITY,&r);max_retired=bytes;
    CHECK(bytes && bytes==strlen(line) && bytes<TTA_DIAGNOSTIC_LINE_CAPACITY && field_count(line)==40u &&
        line[bytes-2u]=='\r' && line[bytes-1u]=='\n');
    for(unsigned i=TTA_DIAGNOSTIC_LINE_CAPACITY;i<sizeof(line);++i)CHECK((unsigned char)line[i]==0xA5u);
    CHECK(!tta_retired_format(line,16u,&r) && !line[0]);
    CHECK(!tta_retired_format(line,0,&r));

    /* Actual current logger, not a separately transcribed format. Give its
     * numeric inputs maximum widths while retaining safe owned containers. */
    owned_fixture();tt_access.issued.serial=tt_access.issued_request.serial=UINT64_MAX;
    tt_access.origin_source.source=tt_access.origin_source.context=UINTPTR_MAX;
    tt_access.result->length=tt_access.result->node_count=tt_access.result->segment_count=UINT_MAX;
    owned_stack->depth=TT_STACK_LIMIT;owned_stack->frames[TT_STACK_LIMIT-1u].document.fragment_count=UINT_MAX;
    owned_stack->frames[TT_STACK_LIMIT-1u].document.link_count=UINT_MAX;
    tt_access.validation_state=tt_access.validation_reason=LONG_MAX;
    tt_access.validation_attempts=tt_access.validation_busy=tt_access.validation_ms=UINT_MAX;
    tt_access.hwnd_read_calls=tt_access.hwnd_read_ms=tt_access.hwnd_read_state=UINT_MAX;
    tt_access.hwnd_read_stage=tt_access.hwnd_read_reason=LONG_MIN;
    tt_access.ui_job_calls=tt_access.ui_job_ms=UINT_MAX;tt_access.ui_job_transport=(TtValidation)UINT_MAX;
    tt_access.ui_job_result=(TtResult)UINT_MAX;tt_access.ui_job_stage=LONG_MIN;
    r.profile.expression_valid=TRUE;r.profile.expression.frequency=1u;
    r.profile.expression.call_count=UINT64_MAX;
    r.profile.expression.total_ticks=r.profile.expression.max_ticks=UINT64_MAX/1000000u;
    r.profile.boundary.boundary_max_ticks=r.profile.boundary.factory_max_ticks=UINT64_MAX/1000000u;
    tt_transport_last_profile=r.profile;
    owned_provider->serial=UINT64_MAX;owned_provider->failure_snapshot_stage=LONG_MIN;
    owned_provider->failure_reader_reason=LONG_MIN;
    owned_provider->failure_observed_thread[0]=owned_provider->failure_observed_thread[1]=UINT_MAX;
    owned_provider->prepared.prefab=UINTPTR_MAX;
    owned_provider->observer.last_reason=owned_provider->reader.reason=LONG_MIN;
    owned_provider->failure_list_kind=owned_provider->failure_list_reason=owned_provider->failure_list_mask=UINT_MAX;
    owned_provider->sync_state=UINT_MAX;owned_provider->sync_diagnostic=r.sync.diagnostic;
    tta_log_provider("12345678901234567890123456789012",UINT_MAX,UINT_MAX,UINT_MAX,owned_provider);
    CHECK(emitted==1u && field_count(captured)==78u && strlen(captured)<TTA_DIAGNOSTIC_LINE_CAPACITY);
    max_current=(unsigned)strlen(captured);
    CHECK(strstr(captured,"progress_serial=0 progress_valid=0 progress_phase=0 progress_actor_started=0 progress_callbacks=0\r\n"));
    tt_transport_state.phase=TT_TRANSPORT_EXECUTING;tt_transport_state.request.serial=UINT64_MAX;
    tt_transport_state.actor_started=TRUE;tt_transport_callbacks=LONG_MAX;
    tta_log_provider("navigation",0,0,TT_PENDING,NULL);
    CHECK(emitted==2u && strstr(captured,"profile_serial=0 profile_valid=0 ") &&
        strstr(captured,"progress_serial=18446744073709551615 progress_valid=1 progress_phase=2 progress_actor_started=1 progress_callbacks=2147483647\r\n"));
    tt_transport_callbacks=0;tt_transport_state.phase=TT_TRANSPORT_IDLE;
}
static void read_cost_receipt(void) {
    owned_fixture();TtaReadCost cost={0};char line[512];
    CHECK(!tta_read_cost_capture(&tt_access,&cost) && !cost.serial);
    tt_access.read_cost_serial=(LONG64)tt_access.issued.serial;
    tt_access.read_full_proofs=3;tt_access.read_memo_hits=91;tt_access.read_final_ticks=17;
    owned_provider->wait_samples=2;owned_provider->wait_skipped=100;
    owned_provider->wait_result=TNF_WAIT;owned_provider->wait_stage=TNF_SNAPSHOT_NONE;
    owned_provider->failure_callback_result[0]=TNF_OK;owned_provider->failure_callback_result[1]=TNF_WAIT;
    owned_provider->registration_polls=101u;owned_provider->registration_skipped=100u;
    CHECK(tta_read_cost_capture(&tt_access,&cost) && cost.serial==9001u && cost.full_proofs==3u &&
        cost.memo_hits==91u && cost.wait_samples==2u && cost.wait_skipped==100u && cost.post_result==TNF_WAIT &&
        cost.registration_polls==101u && cost.registration_skipped==100u);
    CHECK(tta_read_cost_format(line,sizeof(line),&cost) && field_count(line)==16u &&
        strstr(line,"stage=read_cost serial=9001 valid=1 full_proofs=3 memo_hits=91 ") &&
        strstr(line,"registration_schema=1 registration_polls=101 registration_skipped=100\r\n"));
    CHECK(!tta_read_cost_format(line,8u,&cost) && !line[0]);
    ++tt_access.read_cost_serial;CHECK(!tta_read_cost_capture(&tt_access,&cost) && !cost.serial);
    --tt_access.read_cost_serial;owned_provider->phase=TNP_WAIT_WITNESS;
    CHECK(!tta_read_cost_capture(&tt_access,&cost) && !cost.serial);
    owned_provider->phase=TNP_DONE;tt_transport_callbacks=1;
    CHECK(!tta_read_cost_capture(&tt_access,&cost) && !cost.serial);
    tt_transport_callbacks=0;
}
int main(void) {
    owned_provider=calloc(1,sizeof(*owned_provider));owned_result=calloc(1,sizeof(*owned_result));
    owned_stack=calloc(1,sizeof(*owned_stack));CHECK(owned_provider && owned_result && owned_stack);
    owned_scratch=calloc(1,sizeof(*owned_scratch));CHECK(owned_scratch);
    capture_and_latch();late_completion();actual_pending_exit();actual_format_bounds();
    read_cost_receipt();
    unsigned popup_failures=0;
    checks+=mpd_fixture_run(&popup_failures);
    CHECK(!popup_failures);
    free(owned_scratch);free(owned_stack);free(owned_result);free(owned_provider);
    printf("Tooltip retired diagnostics: %u PASS (actual Core poll/format; current_max=%u retired_max=%u capacity=%u, no EU5).\n",
        checks,max_current,max_retired,TTA_DIAGNOSTIC_LINE_CAPACITY);return 0;
}
