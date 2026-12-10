#ifndef EU5ACCESS_TOOLTIP_RETIRED_DIAGNOSTIC
#define EU5ACCESS_TOOLTIP_RETIRED_DIAGNOSTIC
/* Own copied identity and terminal telemetry only. Include after TtAccess.
 * No source/widget/header/body read, UI operation, speech or replay. A live
 * provider is never inspected. This record has no borrowed payload pointer. */
#define TTA_DIAGNOSTIC_LINE_CAPACITY 2304u
typedef struct TtaRetiredRecord {
    uint64_t serial;
    unsigned kind,transport,engine,ui_result;
    uintptr_t source,context;
    DWORD elapsed_ms;
    BOOL ui_result_valid,provider_valid;
    TtTransportProfile profile;
    unsigned natural_phase,failure_phase,witness_result,witness_stage;
    unsigned witness_list_kind,witness_list_reason,witness_list_mask;
    TnpSyncSnapshot sync;
} TtaRetiredRecord;
static BOOL tta_issued_diagnostic_identity(const TtAccess *access) {
    return access && access->issued_active && access->issued_request_pinned &&
        access->issued.serial && access->issued_request.serial==access->issued.serial &&
        ((access->issued.kind==TT_UI_REQUEST_ROOT && access->issued_request.kind==TT_TRANSPORT_ROOT) ||
         (access->issued.kind==TT_UI_REQUEST_CHILD && access->issued_request.kind==TT_TRANSPORT_NESTED));
}
static void tta_terminal_diagnostic_reset(TtAccess *access) {
    access->diagnostic_ui_serial=0;access->diagnostic_ui_result=TT_OK;access->diagnostic_ui_valid=FALSE;
}
static void tta_terminal_diagnostic_latch(TtAccess *access,TtResult result) {
    if(!tta_issued_diagnostic_identity(access) || result==TT_PENDING || access->diagnostic_ui_valid)return;
    access->diagnostic_ui_serial=access->issued.serial;
    access->diagnostic_ui_result=result;access->diagnostic_ui_valid=TRUE;
}
static BOOL tta_retired_capture(const TtAccess *access,TtTransportResult transport,TteResult engine,
                               TtaRetiredRecord *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    /* This short circuit precedes even a provider pointer read. Retirement
     * still belongs to the exact issued ticket until publication_release. */
    if(!tta_issued_diagnostic_identity(access) || tt_transport_busy())return FALSE;
    TtaRetiredRecord r={0};const TtTransportRequest *request=&access->issued_request;
    r.serial=request->serial;r.kind=(unsigned)access->issued.kind;
    r.source=request->source.source;r.context=request->source.context;
    r.transport=(unsigned)transport;r.engine=(unsigned)engine;
    r.elapsed_ms=GetTickCount()-request->key_tick;
    r.ui_result_valid=access->diagnostic_ui_valid && access->diagnostic_ui_serial==r.serial;
    if(r.ui_result_valid)r.ui_result=(unsigned)access->diagnostic_ui_result;
    (void)tt_transport_profile_snapshot(r.serial,&r.profile);
    const TnpTxn *provider=access->issued_provider;
    if(provider && provider->serial==r.serial &&
       (provider->phase==TNP_DONE || provider->phase==TNP_QUARANTINE)) {
        r.provider_valid=TRUE;r.natural_phase=(unsigned)provider->phase;
        if(provider->failure_recorded)r.failure_phase=(unsigned)provider->failure_phase;
        r.witness_result=(unsigned)provider->failure_witness_result;
        r.witness_stage=(unsigned)provider->failure_snapshot_stage;
        r.witness_list_kind=provider->failure_list_kind;
        r.witness_list_reason=provider->failure_list_reason;r.witness_list_mask=provider->failure_list_mask;
        (void)tnp_sync_diagnostic_snapshot(provider,r.serial,&r.sync);
    }
    *out=r;return TRUE;
}
/* Pure bounded actual producer format; no current Access/UI is consulted.
 * Failed formatting leaves no partial/stale line for an emitter to publish. */
static unsigned tta_retired_format(char *line,size_t capacity,const TtaRetiredRecord *r) {
    if(line && capacity)line[0]=0;
    if(!line || !capacity || !r || !r->serial)return 0;
    const TtTransportProfile *p=&r->profile;const TteBoundaryProfile *b=&p->boundary;
    int used=snprintf(line,capacity,
        "stage=retired serial=%llu kind=%u source=%llx context=%llx transport=%u engine=%u ui_result_valid=%u ui_result=%u elapsed_ms=%lu profile_serial=%llu profile_valid=%u engine_stage=%u engine_stage_valid=%u source_calls=%llu source_us=%llu source_max_us=%llu actor_us=%llu chain_us=%llu environment_reason=%u source_failure=%u boundary_profile_valid=%u boundary_calls=%llu boundary_us=%llu factory_calls=%llu factory_us=%llu provider_valid=%u natural_phase=%u failure_phase=%u witness_result=%u witness_stage=%u witness_list_kind=%u witness_list_reason=%u witness_list_mask=%u sync_state=%u sync_result=%u sync_clause=%u sync_kind=%u sync_reason=%u sync_mask=%u\r\n",
        (unsigned long long)r->serial,r->kind,(unsigned long long)r->source,(unsigned long long)r->context,
        r->transport,r->engine,(unsigned)r->ui_result_valid,r->ui_result,(unsigned long)r->elapsed_ms,
        (unsigned long long)p->serial,(unsigned)p->valid,p->engine_stage,(unsigned)p->engine_stage_valid,
        (unsigned long long)p->source_calls,
        (unsigned long long)tt_transport_microseconds(p->source_ticks,p->frequency),
        (unsigned long long)tt_transport_microseconds(p->source_max_ticks,p->frequency),
        (unsigned long long)tt_transport_microseconds(p->actor_ticks,p->frequency),
        (unsigned long long)tt_transport_microseconds(p->chain_ticks,p->frequency),
        p->environment_reason,p->source_failure,(unsigned)p->boundary_valid,
        (unsigned long long)b->boundary_calls,
        (unsigned long long)tt_transport_microseconds(b->boundary_ticks,b->frequency),
        (unsigned long long)b->factory_calls,
        (unsigned long long)tt_transport_microseconds(b->factory_ticks,b->frequency),
        (unsigned)r->provider_valid,r->natural_phase,r->failure_phase,r->witness_result,r->witness_stage,
        r->witness_list_kind,r->witness_list_reason,r->witness_list_mask,r->sync.state,
        (unsigned)r->sync.diagnostic.result,r->sync.diagnostic.clause,r->sync.diagnostic.list.kind,
        r->sync.diagnostic.list.reason,r->sync.diagnostic.list.mask);
    if(used<=0 || (size_t)used>=capacity){line[0]=0;return 0;}
    return (unsigned)used;
}
#endif
