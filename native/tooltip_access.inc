#ifndef EU5ACCESS_TOOLTIP_ACCESS
#define EU5ACCESS_TOOLTIP_ACCESS
/* Integration of the own presentation, physical chord and shared engine.
 * The provider snapshot is resident and immutable while its HWND actor runs.
 * Tooltip text is always sent through private speech, without a payload log. */
#include "tooltip_document.c"
#include "tooltip_controller.inc"
#include "tooltip_key_bindings.inc"
#include "tooltip_engine.inc"
#include "tooltip_map_read_boundary.inc"
#include "tooltip_map_source.inc"
#include "tooltip_map_source_memo.inc"
#include "tooltip_transport.inc"
#include "tooltip_settings_source.inc"
#include "tooltip_natural_frame.inc"
#include "tooltip_natural_read.inc"
#include "tooltip_natural_provider.inc"
#include "tooltip_hwnd_read.inc"
#include "tooltip_hwnd_ui.inc"

enum {TTA_NONE,TTA_SETTINGS,TTA_MENU,TTA_MAP};
enum {TTA_FRAME_LEGACY,TTA_FRAME_NATURAL};
enum {TTA_UI_JOB_NONE,TTA_UI_JOB_PUBLICATION,TTA_UI_JOB_KEY};
#include "tooltip_child_read_scope.inc"
typedef struct TtaChildReadCost {
    uint64_t intent,queue_serial,read_ticks,total_ticks,final_ticks,proofs,unscoped,memo,scopes,max_proofs;
    DWORD key_age_ms;TtcReadOutcome outcome;TtResult result;
    unsigned first_clause,first_detail,first_result;
    BOOL pending;
} TtaChildReadCost;
typedef struct TtaFrame {
    TteDocument *document,*legacy;
    TnrDocument *natural;
    /* Worker validation can overlap an HWND child's link-current proof.
     * Separate resident scratch prevents a legitimate concurrent reader
     * from looking like a changed source because of TnrContext.lock. */
    TnrContext *reader[2];
    unsigned route;
    TtToken token;
} TtaFrame;
typedef struct TtAccess {
    TtUi ui;
    TtaFrame frame[TT_STACK_LIMIT];
    TteDocument *result;
    SettingsDocument *settings;
    SettingsItem item;
    SettingsItem offer_item,published_item;
    TtsSettingsProof settings_proof;
    TtmFrozenProof map;
    Menu menu;
    TteSource origin_source,offer;
    TteSource published;
    uintptr_t offer_cookie,cookie_serial;
    unsigned origin_kind,offer_kind,origin_area,origin_index,offer_area,offer_index;
    WCHAR title[TT_TITLE_CAPACITY],offer_title[TT_TITLE_CAPACITY];
    TtToken origin_token;
    TtOrigin origin;
    TtUiTicket issued;
    /* Independent immutable identity for the resident CHILD operation.
     * Its header never borrows tta_start's stack or provider scratch. */
    TtTransportRequest issued_request;
    char issued_header[TT_TRANSPORT_HEADER_LIMIT+1u];
    BOOL issued_request_pinned;
    /* Explicit request snapshot, assigned only with reviewed step wiring.
     * NULL preserves the current synchronous/inline paths. Neither this
     * pointer nor a frame owns/resets the observer or its borrowed callbacks. */
    TnpTxn *issued_provider;
    /* A terminal transport result is consumed once. A busy GUI frame may
     * defer publication without polling/resetting that completed result. */
    BOOL publication_ready,publication_prepared;
    TtTransportResult publication_transport;
    TteResult publication_engine;
    TtResult publication_result;
    uint64_t diagnostic_ui_serial;
    TtResult diagnostic_ui_result;
    BOOL diagnostic_ui_valid;
    unsigned validation_attempts,validation_busy;
    volatile LONG validation_state,validation_reason;
    DWORD validation_ms;
    unsigned hwnd_read_calls,hwnd_read_ms,hwnd_read_state;
    volatile LONG hwnd_read_stage,hwnd_read_reason;
    int (*natural_canvas_ready)(void *,uintptr_t,uintptr_t,int);
    void *natural_canvas_opaque; /* resident and immutable for saved frames */
    TtPhysicalRequest physical;
    uint64_t serial;
    volatile LONG64 read_cost_serial,read_full_proofs,read_memo_hits,read_final_ticks;
    TtdTrace trace;
    BOOL read_cost_logged,trace_logged;
    DWORD key_tick,request_tick;
    HMODULE module;HWND window;DWORD thread;
    LONG generation;
    BOOL initialized,init_failed,exact_verified,issued_active;
    BOOL publishing,publication_timeout;
    BOOL validation_scope;
    DWORD validation_deadline;
    /* Only resident data reaches the own-UI HWND job. The worker is its
     * exclusive peer and cannot touch presentation until callback0. */
    BOOL ui_hwnd_running,ui_job_owned,ui_job_abandoned,ui_job_invalidate;
    unsigned ui_job_kind,ui_job_previous_depth;
    TtUiAction ui_job_action;
    TtUiTicket ui_job_ticket;
    TtToken ui_job_token;
    TtResult ui_job_status,ui_job_result;
    TtValidation ui_job_transport;
    Speech ui_job_speech;
    BOOL ui_job_speech_ready,ui_job_child,ui_job_return;
    TtUiTicket ui_job_child_ticket;
    TteSource ui_job_child_source;
    uintptr_t ui_job_child_text;
    WCHAR ui_job_child_header[TT_HEADER_LIMIT+1u];
    TtOrigin ui_job_return_origin;
    TtArea ui_job_previous_area;
    unsigned ui_job_previous_selection[2];
    uint64_t ui_job_previous_serial;
    unsigned ui_job_calls,ui_job_ms;
    volatile LONG ui_job_stage;
    /* Own-UI Enter admission is a separate, bounded read operation, before
     * any transport/provider serial exists. Never label it with ROOT data. */
    BOOL child_read_running;
    uint64_t child_intent;
    TtdTrace child_trace;
    TtaChildReadCost child_cost;
    BOOL key_read_running;
    uint64_t key_intent;TtdTrace key_trace;TtaChildReadCost key_cost;
    unsigned key_job_previous_ms;
    /* These pointers are only used on the navigation thread. Native callbacks
     * use the own snapshots above, never a worker's stack or presentation. */
    Speech *speech;SettingsUi *return_settings;MapUi *return_map;
} TtAccess;
#include "tooltip_retired_diagnostic.inc"
#include "tooltip_trace_log.inc"
#include "tooltip_read_cost.inc"
#include "tooltip_child_read_diagnostic.inc"
#include "tooltip_key_read_diagnostic.inc"
static TtAccess tt_access;
typedef struct TtaReadGuard {
    TtAccess *access;TteSource source;
    uint64_t serial,origin_serial;LONG generation;DWORD thread;unsigned phase;
    uint16_t frame;BOOL frame_pinned;
} TtaReadGuard;
static _Thread_local TtaReadGuard tta_read_guard;
static BOOL tta_natural_native_current(void);
static TtaChildReadCost *tta_ui_read_cost(TtAccess *access) {
    return access->child_read_running?&access->child_cost:access->key_read_running?&access->key_cost:NULL;
}
static TtdTrace *tta_ui_read_trace(TtAccess *access) {
    return access->child_read_running?&access->child_trace:access->key_read_running?&access->key_trace:&access->trace;
}
static uint64_t tta_scope_serial(TtAccess *access) {
    TtaChildReadCost *cost=tta_ui_read_cost(access);
    return cost?cost->intent:
        (uint64_t)InterlockedCompareExchange64(&access->read_cost_serial,0,0);
}
/* Pre-actor refusals need their own numeric record; no borrowed provider,
 * previous transport profile, source title or private payload is inspected. */
static void tta_prepare_log(unsigned stage,DWORD sent,DWORD offer_ms,DWORD binding_ms,
                            DWORD freeze_ms,TtResult status) {
    static unsigned count;WCHAR directory[MAX_PATH],path[MAX_PATH];char line[256];DWORD written=0;
    if(!tt_access.exact_verified || count>=64u)return;
    DWORD size=GetEnvironmentVariableW(L"LOCALAPPDATA",directory,MAX_PATH);
    if(!size || size>=MAX_PATH-64u)return;wcscat(directory,L"\\EU5Access");
    if(!CreateDirectoryW(directory,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS)return;
    int n=swprintf(path,MAX_PATH,L"%ls\\tooltip-preparation-%lu.txt",directory,(unsigned long)GetCurrentProcessId());
    if(n<=0 || n>=MAX_PATH)return;
    n=snprintf(line,sizeof(line),"stage=%u age_ms=%lu offer_ms=%lu binding_ms=%lu freeze_ms=%lu status=%u\r\n",
        stage,(unsigned long)(GetTickCount()-sent),(unsigned long)offer_ms,(unsigned long)binding_ms,
        (unsigned long)freeze_ms,(unsigned)status);
    if(n<=0 || n>=(int)sizeof(line))return;
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return;
    ++count;WriteFile(file,line,(DWORD)n,&written,NULL);CloseHandle(file);
}
/* Shared bounded sink for current and retired metadata. The fixture replaces
 * only this I/O seam; capture/format/poll and retirement remain production. */
static void tta_log_write(const char *line,unsigned length) {
    static unsigned lines,logged_bytes;WCHAR directory[MAX_PATH],path[MAX_PATH];DWORD written=0;
    if(!tt_access.exact_verified || !line || !length || length>=TTA_DIAGNOSTIC_LINE_CAPACITY ||
       lines>=64u || length>65536u-logged_bytes)return;
    DWORD size=GetEnvironmentVariableW(L"LOCALAPPDATA",directory,MAX_PATH);
    if(!size || size>=MAX_PATH-64u)return;wcscat(directory,L"\\EU5Access");
    if(!CreateDirectoryW(directory,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS)return;
    int used=swprintf(path,MAX_PATH,L"%ls\\tooltip-%lu.txt",directory,(unsigned long)GetCurrentProcessId());
    if(used<=0 || used>=MAX_PATH)return;
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return;
    ++lines;if(WriteFile(file,line,length,&written,NULL))logged_bytes+=written;CloseHandle(file);
}
#ifndef TTA_DIAGNOSTIC_EMIT
#define TTA_DIAGNOSTIC_EMIT tta_log_write
#endif
/* Bounded metadata only. No title, body, link header or private value. */
static void tta_log_provider(const char *stage,unsigned transport,unsigned engine,unsigned presentation,
                             const TnpTxn *provider) {
    TtAccess *access=&tt_access;char line[TTA_DIAGNOSTIC_LINE_CAPACITY];
    if(!access->exact_verified)return;int used;
    unsigned length=access->result?access->result->length:0;
    unsigned nodes=access->result?access->result->node_count:0;
    unsigned segments=access->result?access->result->segment_count:0;
    unsigned depth=access->ui.stack?access->ui.stack->depth:0;
    unsigned links=depth?access->ui.stack->frames[depth-1u].document.link_count:0;
    unsigned fragments=depth?access->ui.stack->frames[depth-1u].document.fragment_count:0;
    uint64_t request_serial=access->issued_active?access->issued.serial:0;
    TtTransportProfile profile={0};
    /* Request and origin serials are different domains. Only the actual
     * issued ticket can own terminal transport telemetry. Navigation and a
     * timeout whose actor still drains expose explicit unavailable zeros. */
    if(transport)(void)tt_transport_profile_snapshot(request_serial,&profile);
    TtTransportProgress progress={0};(void)tt_transport_progress_snapshot(request_serial,&progress);
    TteExpressionProfile expression=profile.expression;
    TteBoundaryProfile boundary=profile.boundary;
    TnpSyncSnapshot sync={0};
    BOOL sync_valid=tnp_sync_diagnostic_snapshot(provider,request_serial,&sync);
    /* The caller supplies this resident transaction only after transport has
     * retired its actor. Numeric completion diagnostics contain no payload. */
    unsigned ledger=provider?(provider->prepared_once?1u:0u)|(provider->bind_attempted?2u:0u)|
        (provider->register_attempted?4u:0u)|(provider->show_attempted?8u:0u)|
        (provider->hide_attempted?16u:0u)|(provider->aborted?32u:0u)|
        (provider->faulted?64u:0u)|(provider->settled?128u:0u):0u;
    used=snprintf(line,sizeof(line),"stage=%s serial=%llu kind=%u transport=%u engine=%u engine_stage=%lu presentation=%u source=%llx context=%llx nodes=%u segments=%u length=%u depth=%u fragments=%u links=%u speech=%u elapsed_ms=%lu source_calls=%llu source_us=%llu source_max_us=%llu actor_us=%llu chain_us=%llu expression_calls=%llu expression_us=%llu expression_max_us=%llu environment_reason=%u source_failure=%u natural_phase=%u failure_phase=%u frame_reason=%ld read_reason=%ld ledger=%u ui_validation=%u validation_reason=%u validation_attempts=%u validation_busy=%u validation_ms=%lu hwnd_calls=%u hwnd_ms=%u hwnd_state=%u hwnd_stage=%ld hwnd_reason=%ld ui_job_calls=%u ui_job_ms=%u ui_job_state=%u ui_job_result=%u ui_job_stage=%ld boundary_calls=%llu boundary_us=%llu boundary_max_us=%llu factory_calls=%llu factory_us=%llu factory_max_us=%llu witness_result=%u witness_stage=%u witness_reader_reason=%u witness_pre_thread=%u witness_post_thread=%u witness_prefab=%llx witness_list_kind=%u witness_list_reason=%u witness_list_mask=%u profile_serial=%llu profile_valid=%u engine_stage_valid=%u expression_profile_valid=%u boundary_profile_valid=%u sync_state=%u sync_result=%u sync_clause=%u sync_kind=%u sync_reason=%u sync_mask=%u progress_serial=%llu progress_valid=%u progress_phase=%u progress_actor_started=%u progress_callbacks=%ld\r\n",
        stage,(unsigned long long)request_serial,access->issued_active?access->issued.kind:0u,transport,engine,
        (unsigned long)profile.engine_stage,presentation,
        (unsigned long long)access->origin_source.source,(unsigned long long)access->origin_source.context,
        nodes,segments,length,depth,fragments,links,access->ui.last.speech_accepted!=0,
        (unsigned long)(GetTickCount()-(transport?access->request_tick:access->key_tick)),
        (unsigned long long)profile.source_calls,
        (unsigned long long)tt_transport_microseconds(profile.source_ticks,profile.frequency),
        (unsigned long long)tt_transport_microseconds(profile.source_max_ticks,profile.frequency),
        (unsigned long long)tt_transport_microseconds(profile.actor_ticks,profile.frequency),
        (unsigned long long)tt_transport_microseconds(profile.chain_ticks,profile.frequency),
        (unsigned long long)expression.call_count,
        (unsigned long long)tt_transport_microseconds(expression.total_ticks,expression.frequency),
        (unsigned long long)tt_transport_microseconds(expression.max_ticks,expression.frequency),
        profile.environment_reason,profile.source_failure,
        provider?(unsigned)provider->phase:0u,
        provider && provider->failure_recorded?(unsigned)provider->failure_phase:0u,
        provider?(long)InterlockedCompareExchange((volatile LONG *)&provider->observer.last_reason,0,0):0L,
        provider?(long)InterlockedCompareExchange((volatile LONG *)&provider->reader.reason,0,0):0L,ledger,
        (unsigned)InterlockedCompareExchange(&access->validation_state,0,0),
        (unsigned)InterlockedCompareExchange(&access->validation_reason,0,0),access->validation_attempts,
        access->validation_busy,(unsigned long)access->validation_ms,
        access->hwnd_read_calls,access->hwnd_read_ms,access->hwnd_read_state,
        (long)InterlockedCompareExchange(&access->hwnd_read_stage,0,0),
        (long)InterlockedCompareExchange(&access->hwnd_read_reason,0,0),access->ui_job_calls,access->ui_job_ms,
        (unsigned)access->ui_job_transport,(unsigned)access->ui_job_result,
        (long)InterlockedCompareExchange(&access->ui_job_stage,0,0),
        (unsigned long long)boundary.boundary_calls,
        (unsigned long long)tt_transport_microseconds(boundary.boundary_ticks,boundary.frequency),
        (unsigned long long)tt_transport_microseconds(boundary.boundary_max_ticks,boundary.frequency),
        (unsigned long long)boundary.factory_calls,
        (unsigned long long)tt_transport_microseconds(boundary.factory_ticks,boundary.frequency),
        (unsigned long long)tt_transport_microseconds(boundary.factory_max_ticks,boundary.frequency),
        provider?(unsigned)provider->failure_witness_result:0u,
        provider?(unsigned)provider->failure_snapshot_stage:0u,
        provider?(unsigned)provider->failure_reader_reason:0u,
        provider?(unsigned)provider->failure_observed_thread[0]:0u,
        provider?(unsigned)provider->failure_observed_thread[1]:0u,
        provider && provider->failure_witness_result!=TNF_OK?
            (unsigned long long)provider->prepared.prefab:0ull,
        provider?(unsigned)provider->failure_list_kind:0u,
        provider?(unsigned)provider->failure_list_reason:0u,
        provider?(unsigned)provider->failure_list_mask:0u,
        (unsigned long long)profile.serial,(unsigned)profile.valid,(unsigned)profile.engine_stage_valid,
        (unsigned)profile.expression_valid,(unsigned)profile.boundary_valid,
        sync_valid?(unsigned)sync.state:0u,sync_valid?(unsigned)sync.diagnostic.result:0u,
        sync_valid?(unsigned)sync.diagnostic.clause:0u,sync_valid?(unsigned)sync.diagnostic.list.kind:0u,
        sync_valid?(unsigned)sync.diagnostic.list.reason:0u,sync_valid?(unsigned)sync.diagnostic.list.mask:0u,
        (unsigned long long)progress.serial,(unsigned)progress.valid,progress.phase,
        (unsigned)progress.actor_started,(long)progress.callbacks);
    if(used<=0 || used>=(int)sizeof(line))return;
    TTA_DIAGNOSTIC_EMIT(line,(unsigned)used);
    tta_read_cost_log(access);
}
static void tta_log_retired(TtAccess *access,TtTransportResult transport,TteResult engine) {
    if(!access->exact_verified)return;
    TtaRetiredRecord record={0};char line[TTA_DIAGNOSTIC_LINE_CAPACITY];
    if(!tta_retired_capture(access,transport,engine,&record))return;
    unsigned length=tta_retired_format(line,sizeof(line),&record);
    if(length)TTA_DIAGNOSTIC_EMIT(line,length);
    tta_read_cost_log(access);
}
static void tta_log(const char *stage,unsigned transport,unsigned engine,unsigned presentation) {
    tta_log_provider(stage,transport,engine,presentation,NULL);
}

static int tta_binding_read(uintptr_t at,void *out,size_t bytes,void *unused) {
    (void)unused;return read_exact(at,out,bytes);
}
static BOOL tta_source_full_inner(void *opaque,const TteSource *source) {
    TtAccess *access=opaque;const TteSource *origin=&access->origin_source;
    if(!source || !access->origin_kind || !own_window_foreground() ||
       InterlockedCompareExchange(&navigation_paused,0,0) ||
       access->generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       source->generation!=origin->generation || source->source!=origin->source ||
       source->context!=origin->context || source->boundary!=origin->boundary ||
       memcmp(source->pin,origin->pin,sizeof(source->pin)))return FALSE;
    if(access->origin_kind==TTA_SETTINGS) {
        SettingsDocument *doc=access->settings;SettingsModel model={0};
        if(!doc || !st_document_surface(&access->menu,doc) || !st_model_current(doc,&model) ||
           memcmp(&model,&doc->model,sizeof(model)))return FALSE;
        if(access->origin_area==ST_AREA_OPTIONS) {
            SettingsItem fresh={0};
            return st_item_current(doc,access->origin_index,&fresh) &&
                !memcmp(&fresh,&access->item,sizeof(fresh)) && fresh.title==source->source;
        }
        if(access->origin_area==ST_AREA_TABS)
            return access->origin_index<doc->tab_count && st_button_binding(doc,ST_AREA_TABS,access->origin_index) &&
                doc->tab[access->origin_index].widget==source->source;
        int footer=st_footer_native_index(doc,access->origin_index);
        return access->origin_area==ST_AREA_FOOTER && footer>=0 &&
            st_button_binding(doc,ST_AREA_FOOTER,access->origin_index) && doc->layout.button[footer]==source->source;
    }
    if(access->origin_kind==TTA_MENU) {
        WCHAR labels[MENU_COUNT][64];uintptr_t context=0,root=0,special=0;
        return access->origin_index<MENU_COUNT && read_menu(&access->menu,labels)==CONTEXT_MENU &&
            menu_native_surface(&access->menu,&context,&root,&special) && context==source->context &&
            root==source->boundary && access->menu.found.button[access->origin_index].address==source->source &&
            ach_vt(source->source,BUTTON_VTABLE_RVA) &&
            (!button_names[access->origin_index] || object_name_is(source->source,button_names[access->origin_index]));
    }
    if(access->origin_kind==TTA_MAP) {
        RdsScope *scope=tta_map_boundary_token(access);uint64_t epoch=0;
        TtmSourceMemo *memo=tta_map_boundary_memo(access,scope,&epoch);
        if(!memo) {
            TtaChildReadCost *cost=tta_ui_read_cost(access);
            if(cost)++cost->unscoped;
            else InterlockedIncrement64(&access->read_full_proofs);
        }
        return ttm_frozen_current_memo(&access->map,source,access->origin_source.generation,scope,memo,epoch);
    }
    return FALSE;
}
static BOOL tta_source_full(void *opaque,const TteSource *source) {
    TtAccess *access=opaque;
    if(ttd_context.trace)return tta_source_full_inner(opaque,source);
    TtdContext saved=ttd_enter(tta_ui_read_trace(access),TTD_OUTSIDE,
        ttd_context.site?ttd_context.site:TTD_SOURCE,ttd_context.epoch);
    BOOL result=FALSE;
    __try {result=tta_source_full_inner(opaque,source);}
    __finally {ttd_leave(saved);}
    return result;
}
static BOOL tta_source_current(void *opaque,const TteSource *source) {
    TtAccess *access=opaque;const TteSource *origin=&access->origin_source;
    if(access->origin_kind!=TTA_SETTINGS)return tta_source_full(opaque,source);
    if(!source || !own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0) ||
       access->generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       source->generation!=origin->generation || source->source!=origin->source ||
       source->context!=origin->context || source->boundary!=origin->boundary ||
       memcmp(source->pin,origin->pin,sizeof(source->pin)))return FALSE;
    return tts_settings_current(&access->menu,access->settings,&access->item,access->origin_area,
        access->origin_index,source->source,&access->settings_proof);
}
static BOOL tta_hwnd(void *opaque) {
    TtAccess *access=opaque;return GetCurrentThreadId()==access->thread &&
        activation_window_ready(access->window,access->thread);
}
static BOOL tta_native_verified(void *opaque) {
    TtAccess *access=opaque;return access->exact_verified && tta_hwnd(opaque) &&
        access->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        !InterlockedCompareExchange(&navigation_paused,0,0) && tta_natural_native_current();
}
static BOOL tta_boundary_environment(void *opaque) {
    TtAccess *access=opaque;
    TtaReadGuard *g=&tta_read_guard;unsigned char updating=0;uint16_t frame=0;
#define TTA_ENV_CHECK(expr,detail) do {if(!(expr)){ttd_fail(TTD_ENV,detail,0,0,0,0);return FALSE;}}while(0)
    TTA_ENV_CHECK(access && g->access==access,20u);
    TTA_ENV_CHECK(g->thread==GetCurrentThreadId(),21u);
    TTA_ENV_CHECK(g->generation==access->generation,22u);
    TTA_ENV_CHECK(g->origin_serial==access->serial,23u);
    TTA_ENV_CHECK(g->serial==tta_scope_serial(access),24u);
    TTA_ENV_CHECK(!memcmp(&g->source,&access->origin_source,sizeof(g->source)),25u);
    TTA_ENV_CHECK(access->origin_kind==TTA_MAP,26u);
    TTA_ENV_CHECK(access->initialized && access->exact_verified,27u);
    TTA_ENV_CHECK(own_window_foreground(),28u);
    TTA_ENV_CHECK(!InterlockedCompareExchange(&navigation_paused,0,0),29u);
    TTA_ENV_CHECK(access->generation==InterlockedCompareExchange(&pause_generation,0,0),30u);
    TTA_ENV_CHECK(!access->ui_hwnd_running || thu_guard()==TT_VALIDATION_CURRENT,31u);
#undef TTA_ENV_CHECK
    if(g->phase!=TTE_READ_WORKER && !tta_hwnd(opaque)){ttd_fail(TTD_ENV,11u,0,0,0,0);return FALSE;}
    if((tt_transport_state.phase==TT_TRANSPORT_EXECUTING || tt_transport_state.phase==TT_TRANSPORT_WAITING) &&
       (tt_transport_state.request.serial!=g->serial ||
        tt_transport_state_environment(&tt_transport_state,g->phase!=TTE_READ_WORKER)!=TT_TRANSPORT_PENDING)){
        ttd_fail(TTD_ENV,12u,0,0,0,0);return FALSE;
    }
    if(!read_exact(g->source.context+0x168,&updating,1) ||
       !read_exact(g->source.context+0x4C4,&frame,2)){ttd_fail(TTD_ENV,13u,0,0,0,0);return FALSE;}
    if(g->frame_pinned && g->frame!=frame){ttd_fail(TTD_ENV,14u,0,0,0,0);return FALSE;}
    g->frame=frame;g->frame_pinned=TRUE;
    ttd_context.frame=frame;
    BOOL okay=(g->phase==TTE_READ_PRE || g->phase==TTE_READ_POST)?(updating&8u)!=0:!(updating&8u);
    if(!okay)ttd_fail(TTD_ENV,15u,updating,0,0,0);return okay;
}
static BOOL tta_read_scope(void *opaque,unsigned phase,BOOL once,BOOL (*sample)(void *),void *sample_context) {
    TtAccess *access=opaque;TtmSourceMemo memo={0};BOOL result=FALSE;uint64_t final_ticks=0;
    if(!access || !sample || phase>TTE_READ_WORKER)return FALSE;
    if(tta_read_guard.access) {
        TtdBucket *bucket=ttd_bucket();if(bucket)InterlockedIncrement64(&bucket->nested);
        /* Only an explicitly matching synchronous owner can lend its scope.
         * A pure nested reader inherits the callback phase; a once operation
         * must request exactly the enclosing phase. No arbitrary RDS loan. */
        if(tta_read_guard.access!=access || (once && phase!=tta_read_guard.phase) ||
           !tta_map_boundary_token(access) || !tta_boundary_environment(access))return FALSE;
        return sample(sample_context) && (once || sample(sample_context)) && tta_boundary_environment(access);
    }
    if(rds_current)return FALSE;
    TtdContext trace_saved=ttd_enter(tta_ui_read_trace(access),
        phase,ttd_context.site,ttd_context.epoch);
    tta_read_guard=(TtaReadGuard){access,access->origin_source,
        tta_scope_serial(access),access->serial,
        access->generation,GetCurrentThreadId(),phase,0,FALSE};
    __try {result=tta_map_boundary_run_mode(access,tta_boundary_environment,sample,sample_context,&memo,once,&final_ticks);}
    __finally {
        TtaChildReadCost *cost=tta_ui_read_cost(access);
        if(cost) {
            cost->proofs+=memo.full_proofs;cost->memo+=memo.memo_hits;
            cost->final_ticks+=final_ticks;
        } else {
            InterlockedExchangeAdd64(&access->read_full_proofs,(LONG64)memo.full_proofs);
            InterlockedExchangeAdd64(&access->read_memo_hits,(LONG64)memo.memo_hits);
            InterlockedExchangeAdd64(&access->read_final_ticks,(LONG64)final_ticks);
        }
        ttm_source_memo_clear(&memo);ZeroMemory(&tta_read_guard,sizeof(tta_read_guard));
        ttd_leave(trace_saved);
    }
    return result;
}
static BOOL tta_read_boundary(void *opaque,BOOL (*sample)(void *),void *sample_context) {
    TtAccess *access=opaque;
    return tta_read_scope(opaque,GetCurrentThreadId()==access->thread?TTE_READ_ACTOR:TTE_READ_WORKER,FALSE,sample,sample_context);
}
static BOOL tta_read_once_boundary(void *opaque,unsigned phase,BOOL (*sample)(void *),void *sample_context) {
    return tta_read_scope(opaque,phase,TRUE,sample,sample_context);
}
static BOOL tta_prefab_bound(void *opaque,const TteSource *source,uintptr_t prefab) {
    if(!tta_source_current(opaque,source))return FALSE;
    if(source->actual_text || source->manager)return tte_typed_prefab_bound(source,prefab);
    uintptr_t definition=0,cached=0,supply=0,bound=0,context=0,stack=0;int32_t count=0;
    if(!read_exact(source->source+0x1D8,&definition,8) || !definition ||
       !read_exact(definition+0x58,&cached,8) || cached!=prefab ||
       !read_exact(prefab+0xE8,&supply,8) || !supply || !read_exact(supply+0xF8,&bound,8) ||
       bound!=source->source || !read_exact(prefab+0xE0,&context,8) || context!=source->context ||
       !ach_vector(source->context+0x1C0,16,32,&stack,&count))return FALSE;
    for(int32_t i=0;i<count;++i) {uintptr_t window=0;
        if(!read_exact(stack+32u*(unsigned)i,&window,8) || window==prefab)return FALSE;}
    return TRUE;
}
static TtePublicState tta_node_public(void *opaque,const TteSource *source,
                                     uintptr_t prefab,const TteNode *node) {
    (void)opaque;
    uintptr_t function=0;
    if(!source->conditions_evaluated || source->evaluated_prefab!=prefab || !node ||
       node->context!=source->context || object_name_is(node->widget,"sdk_editbox") ||
       !read_exact(node->vtable+0x58,&function,8) || !ok_game_code(function))return TTE_PUBLIC_UNCONFIRMED;
    /* Native expressions have just been evaluated with the actual source.
     * Requested visibility16 is independent of inherited hidden8. The root
     * cache is explicitly hidden by the engine; never ignore a root visible
     * expression that evaluated false. This is not visible_at_creation. */
    if((node->has_visibility_expression && !node->condition_visible) ||
       (!node->has_visibility_expression && node->widget!=prefab && (node->flags&0x10u)))
        return TTE_PUBLIC_HIDDEN;
    return node->vtable==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA?
        TTE_PUBLIC_TEXT:TTE_PUBLIC_CONTAINER;
}
static BOOL tta_text(void *opaque,uintptr_t text,WCHAR *out,unsigned capacity) {
    (void)opaque;return ca_widget_text(text,out,capacity,TRUE);
}
static BOOL tta_ref_text(void *opaque,uintptr_t ref,WCHAR *out,unsigned capacity) {
    (void)opaque;return ca_text(ref+0x10,out,capacity,TRUE);
}
static TteOps tta_ops(void);
static TtValidation tta_frame_read_hwnd(void *opaque,TthStamp *stamp);
static TnrCurrent tta_frame_receipt(TtaFrame *frame,const TthStamp *stamp) {
    uint16_t tick=0;
    if(!frame || !frame->document || !frame->reader[0] || !stamp)return TNR_CHANGED;
    TnrCurrent after=tnr_frame_status(frame->reader[0],&tick);
    if(after==TNR_CHANGED)return TNR_CHANGED;
    return after!=TNR_CURRENT || stamp->context!=frame->document->source.context ||
        tick!=stamp->frame || GetTickCount()-stamp->tick>50u?TNR_BUSY:TNR_CURRENT;
}
static TtValidation tta_frame_status(TtAccess *access,TtaFrame *frame) {
    if(!frame || !frame->document || !frame->document->loaded)return TT_VALIDATION_CHANGED;
    if(frame->route==TTA_FRAME_NATURAL) {
        unsigned actor=GetCurrentThreadId()==access->thread?1u:0u;
        if(!frame->natural || !frame->reader[0] || !frame->reader[1] || frame->document!=&frame->natural->document)
            return TT_VALIDATION_CHANGED;
        TnrCurrent status=TNR_CHANGED;
        if(actor && access->ui_hwnd_running) {
            TthStamp stamp={0};TtValidation checked=tta_frame_read_hwnd(frame,&stamp);
            status=checked==TT_VALIDATION_CURRENT?TNR_CURRENT:checked==TT_VALIDATION_BUSY?TNR_BUSY:TNR_CHANGED;
        } else if(actor)status=tnr_document_status(frame->reader[1],frame->natural);
        else {
            DWORD now=GetTickCount(),deadline=now+500u;
            if(access->validation_scope && (LONG)(access->validation_deadline-deadline)<0)
                deadline=access->validation_deadline;
            if(access->issued_active && access->publication_ready &&
               (LONG)((access->request_tick+TT_TRANSPORT_PUBLICATION_MS)-deadline)<0)
                deadline=access->request_tick+TT_TRANSPORT_PUBLICATION_MS;
            TthReadRequest request={0};TthStamp stamp={0};
            request.module=access->module;request.window=access->window;request.thread=access->thread;
            request.deadline_tick=deadline;request.generation=access->generation;
            request.paused=&navigation_paused;request.generation_state=&pause_generation;
            request.read=tta_frame_read_hwnd;request.opaque=frame;request.resident=TRUE;
            if(!tth_busy()) {InterlockedExchange(&access->hwnd_read_stage,0);
                InterlockedExchange(&access->hwnd_read_reason,0);}
            ++access->hwnd_read_calls;DWORD began=GetTickCount();
            TtValidation current=tth_read(&request,&stamp);
            access->hwnd_read_ms+=GetTickCount()-began;access->hwnd_read_state=(unsigned)current;
            if(current==TT_VALIDATION_CURRENT) {
                /* This receipt belongs only to this synchronous validation.
                 * A later GUI frame or delayed worker cannot reuse it. */
                if(!tta_source_current(access,&access->origin_source))status=TNR_CHANGED;
                else status=tth_remaining(deadline,GetTickCount())?
                    tta_frame_receipt(frame,&stamp):TNR_BUSY;
            } else status=current==TT_VALIDATION_BUSY?TNR_BUSY:TNR_CHANGED;
        }
        InterlockedExchange(&access->validation_state,(LONG)status+10);
        /* BUSY owns no changed-source reason; its lock may belong to another
         * reader. Record a reason only for this completed changed sample. */
        InterlockedExchange(&access->validation_reason,status==TNR_CHANGED && actor?
            InterlockedCompareExchange(&frame->reader[1]->reason,0,0):0);
        return status==TNR_CURRENT?TT_VALIDATION_CURRENT:status==TNR_BUSY?TT_VALIDATION_BUSY:TT_VALIDATION_CHANGED;
    }
    if(frame->route!=TTA_FRAME_LEGACY)return TT_VALIDATION_CHANGED;
    TteOps ops=tta_ops();return tte_document_current(&ops,frame->document)?TT_VALIDATION_CURRENT:TT_VALIDATION_CHANGED;
}
static BOOL tta_frame_current(TtAccess *access,TtaFrame *frame) {
    return tta_frame_status(access,frame)==TT_VALIDATION_CURRENT;
}
static BOOL tta_link_current(void *opaque,const TteSource *source,uintptr_t text,const char *header) {
    TtAccess *access=opaque;
    if(!tta_source_current(opaque,source) || !text || !header)return FALSE;
    WCHAR wide[TT_HEADER_LIMIT+1u];
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,header,-1,wide,TT_HEADER_LIMIT+1u))return FALSE;
    for(unsigned f=0;f<TT_STACK_LIMIT;++f) {
        TteDocument *doc=access->frame[f].document;
        if(!doc || !doc->loaded || memcmp(&doc->source,source,sizeof(*source)))continue;
        for(unsigned s=0;s<doc->segment_count;++s)if(doc->segment[s].widget==text) {
            /* A child keeps every ancestor's actual link/model current too.
             * These frame readers are independent of the active transaction. */
            for(unsigned ancestor=0;ancestor<=f;++ancestor)
                if(!tta_frame_current(access,&access->frame[ancestor]))return FALSE;
            TtDocument *parsed=calloc(1,sizeof(*parsed));BOOL found=FALSE;
            if(!parsed)return FALSE;
            if(tt_document_parse(parsed,doc->raw,TTE_RAW_LIMIT)==TT_OK) {
                for(unsigned l=0;l<parsed->link_count;++l) {
                    TtLink *link=&parsed->links[l];TteSegment *segment=&doc->segment[s];
                    if(link->header.offset>=segment->offset &&
                       link->header.offset+link->header.length<=segment->offset+segment->length &&
                       link->header.length==wcslen(wide) &&
                       !wmemcmp(doc->raw+link->header.offset,wide,link->header.length)) {found=TRUE;break;}
                }
            }
            SecureZeroMemory(parsed,sizeof(*parsed));free(parsed);return found;
        }
    }
    return FALSE;
}
static TteOps tta_ops(void) {
    TteOps ops={0};ops.hwnd_thread=tta_hwnd;ops.source_current=tta_source_current;
    ops.prefab_bound=tta_prefab_bound;ops.node_public=tta_node_public;ops.text_read=tta_text;
    ops.opaque=&tt_access;ops.native_verified=tta_native_verified;
    ops.text_ref_read=tta_ref_text;ops.link_current=tta_link_current;
    if(tt_access.origin_kind==TTA_MAP) {ops.read_boundary=tta_read_boundary;ops.read_once_boundary=tta_read_once_boundary;}
    return ops;
}
/* A resident HWND producer can be between attaching its own prefab and
 * publishing its cache row. Worker reads cannot prove a stable graph there.
 * This reports ownership ONLY: BUSY never authorizes text, an action, return
 * or publication. Actor/source proofs on HWND remain unchanged. Ownership
 * survives timeout/cancel until callback0 and drain, without renewing time. */
static BOOL tta_worker_graph_owned(TtAccess *access) {
    if(!access || !access->initialized || !access->exact_verified ||
       access->origin_kind!=TTA_MAP || access->ui_hwnd_running ||
       !access->thread || GetCurrentThreadId()==access->thread ||
       !access->issued_active || access->issued.kind!=TT_UI_REQUEST_CHILD ||
       !access->issued_request_pinned)return FALSE;
    const TtTransportRequest *request=&access->issued_request;
    if(request->serial!=access->issued.serial || request->kind!=TT_TRANSPORT_NESTED ||
       request->module!=access->module || request->window!=access->window ||
       request->thread!=access->thread || request->generation!=access->generation ||
       request->key_tick!=access->request_tick || request->ops.opaque!=access ||
       request->source_proof!=tta_source_full || request->raw_header!=access->issued_header ||
       !ttm_source_matches(&request->source,&access->origin_source))return FALSE;
    return tt_transport_request_owned(request);
}
static TtValidation tta_validate_state(const TtToken *token,void *opaque) {
    TtAccess *access=opaque;
    if(access->ui_hwnd_running) {
        TtValidation guard=thu_guard();if(guard!=TT_VALIDATION_CURRENT)return guard;
    }
    if(!token || token->value[1]!=access->serial) {
        InterlockedExchange(&access->validation_state,1);
        InterlockedExchange(&access->validation_reason,0);return TT_VALIDATION_CHANGED;
    }
    unsigned index=0;
    if(!token->value[0]) {
        if(memcmp(token,&access->origin_token,sizeof(*token)))return TT_VALIDATION_CHANGED;
    } else {
        index=(unsigned)token->value[0]-1u;
        if(index>=TT_STACK_LIMIT || memcmp(token,&access->frame[index].token,sizeof(*token)))return TT_VALIDATION_CHANGED;
    }
    if(tta_worker_graph_owned(access)) {
        const TtTransportRequest *request=&access->issued_request;
        /* Same immediate window/focus/capture/menu gate as the actor. This
         * does not inspect mutable provider fields or read old GUI text. */
        BOOL current=own_window_foreground() &&
            !InterlockedCompareExchange(&navigation_paused,0,0) &&
            access->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
            request->paused==&navigation_paused && request->generation_state==&pause_generation &&
            tt_transport_window_current(request);
        InterlockedExchange(&access->validation_state,current?3:1);
        InterlockedExchange(&access->validation_reason,0);
        return current?TT_VALIDATION_BUSY:TT_VALIDATION_CHANGED;
    }
    if(!tta_source_current(opaque,&access->origin_source)) {
        InterlockedExchange(&access->validation_state,1);
        InterlockedExchange(&access->validation_reason,0);return TT_VALIDATION_CHANGED;
    }
    if(!token->value[0])return access->ui_hwnd_running?thu_guard():TT_VALIDATION_CURRENT;
    TtValidation result=tta_frame_status(access,&access->frame[index]);
    if(result==TT_VALIDATION_CURRENT && access->ui_hwnd_running)result=thu_guard();
    return result;
}
static BOOL tta_validate(const TtToken *token,void *opaque) {
    return tta_validate_state(token,opaque)==TT_VALIDATION_CURRENT;
}
static BOOL tta_speak(const WCHAR *text,BOOL interrupt,void *opaque) {
    TtAccess *access=opaque;Speech *speech=access->ui_hwnd_running?&access->ui_job_speech:access->speech;
    if(access->ui_hwnd_running && (!access->ui_job_speech_ready || thu_guard()!=TT_VALIDATION_CURRENT))return FALSE;
    if(access->publishing && GetTickCount()-access->request_tick>=TT_TRANSPORT_PUBLICATION_MS) {
        access->publication_timeout=TRUE;return FALSE;
    }
    if(!speech || !own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0) ||
       access->generation!=InterlockedCompareExchange(&pause_generation,0,0) || speech->test()!=0)return FALSE;
    if(access->ui_hwnd_running && (thu_guard()!=TT_VALIDATION_CURRENT ||
       !tta_source_current(access,&access->origin_source)))return FALSE;
    if(interrupt && speech->cancel()!=0)return FALSE;
    if(access->publishing && GetTickCount()-access->request_tick>=TT_TRANSPORT_PUBLICATION_MS) {
        access->publication_timeout=TRUE;return FALSE;
    }
    if(access->ui_hwnd_running && (thu_guard()!=TT_VALIDATION_CURRENT ||
       !tta_source_current(access,&access->origin_source)))return FALSE;
    BOOL okay=own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0) &&
        access->generation==InterlockedCompareExchange(&pause_generation,0,0) && speech->speak(text)==0;
    core_status(okay?L"Tooltip: komunikat przekazany do NVDA.":L"NVDA nie przyjęła mowy tooltipu.");return okay;
}
static TtResult tta_return(const TtOrigin *origin,void *opaque) {
    TtAccess *access=opaque;
    if(!origin || !tta_validate(&origin->token,opaque))return TT_STALE;
    if(access->ui_hwnd_running) {
        access->ui_job_return_origin=*origin;access->ui_job_return=TRUE;return TT_PENDING;
    }
    if(access->origin_kind==TTA_SETTINGS) {
        SettingsUi *ui=access->return_settings;
        if(!ui || !ui->document || ui->window!=access->origin_source.pin[0] ||
           ui->document->model.address!=access->settings->model.address ||
           origin->area>=ST_AREA_COUNT || origin->selection>=st_area_count(ui->document,origin->area))return TT_STALE;
        ui->area=origin->area;ui->selection[origin->area]=(int)origin->selection;
    }
    if(access->origin_kind==TTA_MAP) {
        MapUi *ui=access->return_map;
        if(!ui || !ttm_source_current(ui,&access->origin_source))return TT_STALE;
        ui->workspace.area=origin->area;
        if(origin->area==MPW_TABS)ui->workspace.tab_position=origin->selection;
        else if(origin->area==MPW_CONTENT)ui->workspace.content_position=origin->selection;
        else if(origin->area==MPW_BUTTONS)ui->workspace.button_position=origin->selection;
    }
    return TT_OK;
}
#include "tooltip_natural_runtime.inc"
static int tta_read_frontend(void *opaque,const TtoTarget *target) {
    TtaFrame *frame=opaque;
    return tt_access.exact_verified && !InterlockedCompareExchange(&ttn_native_disabled,0,0) &&
        frame && frame->document && frame->document->source.context==target->context &&
        tta_source_current(&tt_access,&tt_access.origin_source);
}
static BOOL tta_read_owner(TtaFrame *frame) {
    TtAccess *access=&tt_access;
    if(!frame || !frame->document || GetCurrentThreadId()!=access->thread ||
       !activation_window_ready(access->window,access->thread))return FALSE;
    TtoTarget target={(uintptr_t)GetModuleHandleW(NULL),frame->document->source.context,access->thread};
    TtoOps ops={ttn_read,ttn_thread,ttn_teb,tta_read_frontend,frame};
    return ttn_route_owner(&ops,&target,access->origin_kind);
}
static TtValidation tta_frame_read_hwnd(void *opaque,TthStamp *stamp) {
    TtaFrame *frame=opaque;uint16_t before=0,after=0;
    InterlockedExchange(&tt_access.hwnd_read_stage,1);
    if(!frame || !stamp || frame->route!=TTA_FRAME_NATURAL || !frame->natural ||
       !frame->reader[1] || frame->document!=&frame->natural->document || !tta_read_owner(frame))
        return TT_VALIDATION_CHANGED;
    InterlockedExchange(&tt_access.hwnd_read_stage,2);
    TnrCurrent current=tnr_frame_status(frame->reader[1],&before);
    if(current!=TNR_CURRENT)return current==TNR_BUSY?TT_VALIDATION_BUSY:TT_VALIDATION_CHANGED;
    InterlockedExchange(&tt_access.hwnd_read_stage,3);
    current=tnr_document_status(frame->reader[1],frame->natural);
    if(current==TNR_CHANGED)InterlockedExchange(&tt_access.hwnd_read_reason,
        InterlockedCompareExchange(&frame->reader[1]->reason,0,0));
    if(current!=TNR_CURRENT)return current==TNR_BUSY?TT_VALIDATION_BUSY:TT_VALIDATION_CHANGED;
    InterlockedExchange(&tt_access.hwnd_read_stage,4);
    current=tnr_frame_status(frame->reader[1],&after);
    InterlockedExchange(&tt_access.hwnd_read_stage,5);
    if(current==TNR_CHANGED || !tta_read_owner(frame))return TT_VALIDATION_CHANGED;
    if(current!=TNR_CURRENT || before!=after)return TT_VALIDATION_BUSY;
    stamp->context=frame->document->source.context;stamp->frame=after;stamp->tick=GetTickCount();
    InterlockedExchange(&tt_access.hwnd_read_stage,6);
    return TT_VALIDATION_CURRENT;
}
static TtResult tta_start(const TtUiTicket *ticket,const TteSource *parent_source,
                         uintptr_t actual_text,const WCHAR *header) {
    TtAccess *access=&tt_access;TtTransportRequest request={0};char utf8[TT_TRANSPORT_HEADER_LIMIT+1u]={0};
    if(access->issued_active || tt_transport_busy() || tth_busy() || thu_busy())return TT_PENDING;
    InterlockedExchange64(&access->read_full_proofs,0);InterlockedExchange64(&access->read_memo_hits,0);
    InterlockedExchange64(&access->read_final_ticks,0);InterlockedExchange64(&access->read_cost_serial,(LONG64)ticket->serial);
    SecureZeroMemory(&access->trace,sizeof(access->trace));access->trace.serial=ticket->serial;
    access->read_cost_logged=FALSE;access->trace_logged=FALSE;
    if(!tta_source_current(access,&access->origin_source))return TT_STALE;
    if(header && !WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,header,-1,utf8,sizeof(utf8),NULL,NULL))return TT_LIMIT;
    request.module=access->module;request.window=access->window;request.thread=access->thread;
    request.generation=access->generation;request.key_tick=access->key_tick;request.serial=ticket->serial;
    request.kind=header?TT_TRANSPORT_NESTED:TT_TRANSPORT_ROOT;
    request.source=parent_source?*parent_source:access->origin_source;
    request.actual_text=actual_text;request.raw_header=header?utf8:NULL;request.ops=tta_ops();
    request.source_proof=tta_source_full;
    request.opaque_resident=TRUE;request.paused=&navigation_paused;request.generation_state=&pause_generation;
    request.left_alt_physical=&tt_left_alt_physical;
    TtnRuntime *runtime=ttn_acquire(request.source.context,access->origin_kind);
    if(!runtime) {SecureZeroMemory(utf8,sizeof(utf8));return TT_UNSUPPORTED;}
    request.step=ttn_step;request.step_opaque=runtime;request.step_resident=TRUE;
    request.step_owns_source_validation=TRUE;
    access->natural_canvas_ready=ttn_canvas;access->natural_canvas_opaque=NULL;
    access->request_tick=access->key_tick;
    TtTransportResult result=tt_transport_start(&request);
    if(result==TT_TRANSPORT_PENDING) {
        access->issued_request=request;
        memcpy(access->issued_header,utf8,sizeof(utf8));
        access->issued_request.raw_header=access->issued_header;
        access->issued_request_pinned=TRUE;
    }
    SecureZeroMemory(utf8,sizeof(utf8));
    if(result!=TT_TRANSPORT_PENDING) {
        TtResult refused=result==TT_TRANSPORT_TIMEOUT?TT_TIMEOUT:TT_UNSUPPORTED;
        tta_prepare_log(6u,access->key_tick,0u,0u,0u,refused);return refused;
    }
    access->issued=*ticket;access->issued_provider=runtime->transaction;
    tta_terminal_diagnostic_reset(access);
    access->publication_ready=access->publication_prepared=FALSE;
    access->validation_attempts=access->validation_busy=0;access->validation_ms=0;
    InterlockedExchange(&access->validation_state,0);InterlockedExchange(&access->validation_reason,0);
    access->hwnd_read_calls=access->hwnd_read_ms=access->hwnd_read_state=0;
    access->ui_job_calls=access->ui_job_ms=0;
    access->ui_job_transport=0;access->ui_job_result=0;
    InterlockedExchange(&access->ui_job_stage,0);
    InterlockedExchange(&access->hwnd_read_stage,0);
    InterlockedExchange(&access->hwnd_read_reason,0);
    access->issued_active=TRUE;return TT_PENDING;
}
static TtResult tta_request_root(const TtUiTicket *ticket,void *opaque) {
    (void)opaque;return tta_start(ticket,NULL,0,NULL);
}
static TtResult tta_request_child(const TtUiTicket *ticket,const TtToken *parent,
                                 const WCHAR *header,const WCHAR *caption,void *opaque) {
    TtAccess *access=opaque;(void)caption;
    /* A scoped own-UI key may only stage this request. It must never fall
     * through to worker transport while final2 is still outstanding. */
    if(access->child_read_running && !access->ui_hwnd_running)return TT_INVALID;
    TtValidation current=tta_validate_state(parent,opaque);
    if(current==TT_VALIDATION_BUSY)return TT_PENDING;
    if(current!=TT_VALIDATION_CURRENT || !parent->value[0] || parent->value[0]>TT_STACK_LIMIT)return TT_STALE;
    TteDocument *doc=access->frame[parent->value[0]-1u].document;
    const TtFrame *frame=NULL;TtResult checked=tt_stack_current(access->ui.stack,&frame);
    if(checked!=TT_OK)return checked;
    if(ticket->link.link_index>=frame->document.link_count)return TT_STALE;
    TtLink link=frame->document.links[ticket->link.link_index];
    for(unsigned i=0;i<doc->segment_count;++i) {
        TteSegment *segment=&doc->segment[i];
        if(link.header.offset>=segment->offset && link.header.offset+link.header.length<=segment->offset+segment->length) {
            if(access->ui_hwnd_running) {
                if(thu_guard()!=TT_VALIDATION_CURRENT)return TT_PENDING;
                access->ui_job_child_ticket=*ticket;access->ui_job_child_source=doc->source;
                access->ui_job_child_text=segment->widget;
                wcscpy(access->ui_job_child_header,header);access->ui_job_child=TRUE;return TT_PENDING;
            } else return tta_start(ticket,&doc->source,segment->widget,header);
        }
    }
    return TT_UNSUPPORTED;
}
static BOOL tta_init(HMODULE module) {
    TtAccess *access=&tt_access;if(access->initialized)return TRUE;
    if(access->init_failed)return FALSE;
    TtUiCallbacks callbacks={tta_validate,tta_request_root,tta_request_child,tta_speak,tta_return};
    access->module=module;access->exact_verified=TRUE;
    access->settings=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*access->settings));
    access->result=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*access->result));
    if(!access->settings || !access->result || tt_ui_init(&access->ui,&callbacks,access)!=TT_OK) {
        /* No actor can exist before successful init. Free only these partial
         * own allocations, then refuse further init attempts this session. */
        tt_ui_destroy(&access->ui);
        if(access->settings) {
            SecureZeroMemory(access->settings,sizeof(*access->settings));
            HeapFree(GetProcessHeap(),0,access->settings);access->settings=NULL;
        }
        if(access->result) {
            SecureZeroMemory(access->result,sizeof(*access->result));
            HeapFree(GetProcessHeap(),0,access->result);access->result=NULL;
        }
        access->exact_verified=FALSE;access->init_failed=TRUE;return FALSE;
    }
    access->ui.stack->validate_state=tta_validate_state;
    access->initialized=TRUE;return TRUE;
}
static void tta_invalidate(void) {
    TtAccess *access=&tt_access;
    if(!access->initialized)return;
    tth_cancel();thu_cancel();
    if(access->issued_active)tt_transport_cancel(access->issued.serial);
    if(thu_busy()) {access->ui_job_invalidate=TRUE;return;}
    (void)tt_ui_step(&access->ui,TT_UI_INVALIDATE);
    /* Retire the UI ticket immediately. Keep issued_active and every source
     * snapshot until poll observes that the actor really released ownership. */
}
static BOOL tta_offer_settings(SettingsUi *ui,const Menu *menu,LONG generation) {
    TtAccess *access=&tt_access;SettingsDocument *doc=ui->document;
    if(!ui->announced || ui->pending || ui->awaiting || !doc || !doc->loaded || ui->area>=ST_AREA_COUNT ||
       ui->selection[ui->area]<0 || !st_document_surface(menu,doc))return FALSE;
    unsigned index=(unsigned)ui->selection[ui->area];uintptr_t widget=0;const WCHAR *label=NULL;
    if(index>=st_area_count(doc,ui->area))return FALSE;
    if(ui->area==ST_AREA_OPTIONS) {SettingsItem item={0};
        if(!st_item_current(doc,index,&item))return FALSE;widget=item.title;label=item.label;
        access->offer_item=item;
        if(!widget || wcslen(label)>=TT_TITLE_CAPACITY)return FALSE;
        wcscpy(access->offer_title,label);
    } else if(ui->area==ST_AREA_TABS) {
        if(!st_button_binding(doc,ui->area,index))return FALSE;widget=doc->tab[index].widget;label=doc->tab[index].label;
    } else {int footer=st_footer_native_index(doc,index);
        if(footer<0 || !st_button_binding(doc,ui->area,index))return FALSE;widget=doc->layout.button[footer];label=doc->footer[index];}
    if(ui->area!=ST_AREA_OPTIONS) {if(!label || wcslen(label)>=TT_TITLE_CAPACITY)return FALSE;wcscpy(access->offer_title,label);}
    access->offer=(TteSource){0};access->offer.source=widget;access->offer.context=doc->layout.context;
    access->offer.boundary=doc->layout.window;access->offer.generation=(uint64_t)(uint32_t)generation+1u;
    access->offer.pin[0]=doc->layout.window;access->offer.pin[1]=doc->model.address;
    access->offer.pin[2]=doc->model.pages;access->offer.pin[3]=doc->model.records;
    access->offer.pin[4]=doc->model.selected;access->offer.pin[5]=ui->area;access->offer.pin[6]=index;
    access->offer_kind=TTA_SETTINGS;access->offer_area=ui->area;access->offer_index=index;return TRUE;
}
static BOOL tta_offer_map(MapUi *ui,LONG generation) {
    TtAccess *access=&tt_access;
    if(!ui->workspace.announced || ttm_source_snapshot(ui,(uint64_t)(uint32_t)generation+1u,
       &access->offer,access->offer_title,TT_TITLE_CAPACITY)!=TTE_OK)return FALSE;
    access->offer_kind=TTA_MAP;access->offer_area=(unsigned)(access->offer.pin[6]>>32u);
    access->offer_index=(unsigned)access->offer.pin[6];return TRUE;
}
static BOOL tta_offer_menu(const Menu *menu,int selected,BOOL announced,LONG generation) {
    TtAccess *access=&tt_access;uintptr_t context=0,root=0,special=0;WCHAR labels[MENU_COUNT][64];
    if(!announced || selected<0 || selected>=(int)MENU_COUNT || read_menu(menu,labels)!=CONTEXT_MENU ||
       !menu_native_surface(menu,&context,&root,&special))return FALSE;
    access->offer=(TteSource){0};access->offer.source=menu->found.button[selected].address;
    access->offer.context=context;access->offer.boundary=root;access->offer.generation=(uint64_t)(uint32_t)generation+1u;
    access->offer.pin[0]=menu->panel;access->offer.pin[1]=menu->found.button[selected].parent;
    access->offer.pin[2]=(uint64_t)(unsigned)selected;
    wcscpy(access->offer_title,labels[selected]);access->offer_kind=TTA_MENU;access->offer_area=0;
    access->offer_index=(unsigned)selected;return access->offer.source!=0;
}
static uintptr_t tta_cookie(void) {
    TtAccess *access=&tt_access;
    if(!access->cookie_serial || memcmp(&access->offer,&access->published,sizeof(access->offer)) ||
       (access->offer_kind==TTA_SETTINGS && access->offer_area==ST_AREA_OPTIONS &&
        memcmp(&access->offer_item,&access->published_item,sizeof(access->offer_item)))) {
        ++access->cookie_serial;if(!access->cookie_serial)++access->cookie_serial;
        access->published=access->offer;access->published_item=access->offer_item;
    }
    return access->cookie_serial;
}
static TtResult tta_engine_result(TteResult result) {
    return result==TTE_OK?TT_OK:result==TTE_NO_TOOLTIP?TT_NO_TOOLTIP:result==TTE_STALE?TT_STALE:
        result==TTE_LIMIT?TT_LIMIT:result==TTE_UNCONFIRMED?TT_UNSUPPORTED:TT_INVALID;
}
/* Only the worker after transport has released callback-owned storage may
 * publish/reset frame data. The native observer and its resident callbacks
 * never point to these independent presentation buffers. */
static void tta_frame_clear(TtaFrame *frame) {
    if(tth_busy() || thu_busy())return; /* A timed-out job still owns this payload. */
    TteDocument *legacy=frame->legacy;
    if(!legacy && frame->route==TTA_FRAME_LEGACY)legacy=frame->document;
    if(legacy)SecureZeroMemory(legacy,sizeof(*legacy));
    if(frame->natural)SecureZeroMemory(frame->natural,sizeof(*frame->natural));
    for(unsigned i=0;i<2u;++i)if(frame->reader[i])SecureZeroMemory(frame->reader[i],sizeof(*frame->reader[i]));
    frame->legacy=legacy;frame->document=legacy;frame->route=TTA_FRAME_LEGACY;
    ZeroMemory(&frame->token,sizeof(frame->token));
}
static TtResult tta_frame_publish(TtAccess *access,unsigned index,const TtToken *token,
                                 const TteDocument *document,const TnpTxn *provider) {
    if(thu_busy())return TT_PENDING;
    if(index>=TT_STACK_LIMIT || !token || !document || !document->loaded)return TT_STALE;
    TtaFrame *frame=&access->frame[index];
    if(provider) {
        if(provider->phase!=TNP_DONE || provider->serial!=token->value[2] ||
           provider->result!=TTE_OK || provider->aborted || provider->faulted ||
           !provider->natural_ready || memcmp(document,&provider->natural.document,sizeof(*document)))return TT_STALE;
        if(provider->prepared.custom) {
            if(!provider->settled || !provider->pair_safe || !provider->natural.proof.epoch ||
               !tnf_origin_same(&provider->natural.proof.frame.origin,&provider->origin) ||
               provider->origin.serial!=provider->serial ||
               provider->origin.prefab!=provider->prepared.prefab ||
               provider->origin.cache_key!=provider->prepared.cache_key ||
               provider->prepared.prefab!=document->prefab ||
               !access->natural_canvas_ready || !provider->read_ops.source_current ||
               !provider->read_ops.prefab_bound)return TT_STALE;
            if(!frame->natural)frame->natural=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*frame->natural));
            for(unsigned i=0;i<2u;++i)if(!frame->reader[i])
                frame->reader[i]=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*frame->reader[i]));
            if(!frame->natural || !frame->reader[0] || !frame->reader[1])return TT_LIMIT;
            if(!frame->legacy && frame->route==TTA_FRAME_LEGACY)frame->legacy=frame->document;
            *frame->natural=provider->natural;
            for(unsigned i=0;i<2u;++i) {
                tnr_initialize(frame->reader[i],&provider->read_ops,&provider->prepared.source,
                    &provider->origin,provider->prepared.prefab);
                tnr_set_canvas(frame->reader[i],access->natural_canvas_ready,access->natural_canvas_opaque);
            }
            frame->document=&frame->natural->document;frame->route=TTA_FRAME_NATURAL;
            frame->token=*token;return TT_OK;
        }
    }
    /* A provider's plain result and an actualTEXT inline-link browser use
     * their existing document-current contract, without a fake frontier. */
    if(!frame->legacy && frame->route==TTA_FRAME_LEGACY)frame->legacy=frame->document;
    if(!frame->legacy)frame->legacy=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*frame->legacy));
    if(!frame->legacy)return TT_LIMIT;
    *frame->legacy=*document;frame->document=frame->legacy;frame->route=TTA_FRAME_LEGACY;
    frame->token=*token;return TT_OK;
}
static void tta_publication_release(TtAccess *access) {
    tta_terminal_diagnostic_reset(access);
    access->issued_active=FALSE;access->issued_provider=NULL;
    access->issued_request_pinned=FALSE;
    SecureZeroMemory(&access->issued_request,sizeof(access->issued_request));
    SecureZeroMemory(access->issued_header,sizeof(access->issued_header));
    access->publication_ready=access->publication_prepared=FALSE;
    SecureZeroMemory(access->result,sizeof(*access->result));
}
static void tta_publication_rollback(TtAccess *access,unsigned previous_depth,const TtToken *token) {
    TtStack *stack=access->ui.stack;
    /* Remove only our exact just-committed layer. Its stale contents cannot
     * invalidate a still valid parent while undoing our own presentation. */
    if(!stack || stack->depth!=previous_depth+1u ||
       memcmp(&stack->frames[previous_depth].source,token,sizeof(*token)))return;
    if(!previous_depth) {tt_stack_clear(stack);return;}
    SecureZeroMemory(&stack->frames[previous_depth],sizeof(stack->frames[previous_depth]));
    stack->depth=previous_depth;++stack->serial;if(!stack->serial)++stack->serial;
}
static BOOL tta_needs_hwnd(TtAccess *access,unsigned extra) {
    if(extra<TT_STACK_LIMIT && access->frame[extra].route==TTA_FRAME_NATURAL)return TRUE;
    for(unsigned i=0;i<access->ui.stack->depth;++i)
        if(access->frame[i].route==TTA_FRAME_NATURAL)return TRUE;
    return FALSE;
}
static TtResult tta_ui_job(unsigned kind,TtUiAction action,const TtUiTicket *ticket,
                           const TtToken *token,TtResult status);
static BOOL tta_publication_read_boundary(void *opaque,BOOL (*sample)(void *),void *context) {
    TtAccess *access=opaque;BOOL result=FALSE;
    if(!access || !access->ui_hwnd_running || !tta_hwnd(access))return FALSE;
    TtdContext saved=ttd_enter(&access->trace,TTD_ACTOR,TTD_SOURCE,0);
    __try {result=tta_read_once_boundary(access,TTE_READ_ACTOR,sample,context);}
    __finally {ttd_leave(saved);}
    return result;
}
/* Runs wholly on the HWND for a natural document. The worker must not split
 * these repeated fresh checks and their use across separate frame receipts. */
static TtResult tta_present(TtAccess *access,TtResult status,const TtUiTicket *ticket,const TtToken *token) {
    unsigned previous_depth=access->ui.stack->depth;TtResult presented=TT_INVALID;
    WCHAR caption[TT_TITLE_CAPACITY]={0};
    if(ticket->kind==TT_UI_REQUEST_CHILD && previous_depth && ticket->link.link_index<
       access->ui.stack->frames[previous_depth-1u].document.link_count)
        (void)tt_document_copy_caption(&access->ui.stack->frames[previous_depth-1u].document,
            ticket->link.link_index,caption,TT_TITLE_CAPACITY);
    BOOL scoped=status==TT_OK && access->origin_kind==TTA_MAP && access->ui_hwnd_running;
    access->publication_timeout=FALSE;access->publishing=status==TT_OK;
    if(scoped) {
        DWORD began=GetTickCount();++access->validation_attempts;
        TtcCompletion completion={ticket,&access->origin,token,
            ticket->kind==TT_UI_REQUEST_ROOT?access->title:caption,access->result->raw,TTE_RAW_LIMIT,TT_INVALID};
        TtcReadOutcome outcome={0};
        presented=ttc_read_complete(&access->ui,tta_publication_read_boundary,access,&completion,&outcome);
        access->validation_ms+=GetTickCount()-began;
        if(!outcome.committed) {
            /* The provisional stack and pending ticket were restored. Retire
             * this failed read outside RDS, preserving an existing parent. */
            scoped=FALSE;status=presented;
        }
    } else if(status==TT_OK) {
        DWORD began=GetTickCount();++access->validation_attempts;
        TtResult checked=ticket->kind==TT_UI_REQUEST_CHILD?tt_stack_check(access->ui.stack):
            tt_stack_validate_token(access->ui.stack,&access->origin.token);
        if(checked==TT_OK)checked=tt_stack_validate_token(access->ui.stack,token);
        access->validation_ms+=GetTickCount()-began;
        if(GetTickCount()-access->request_tick>=TT_TRANSPORT_PUBLICATION_MS)status=TT_TIMEOUT;
        else if(checked==TT_PENDING) {access->publishing=FALSE;++access->validation_busy;return TT_PENDING;}
        else if(checked!=TT_OK)status=checked;
    }
    if(!scoped) {
        access->publishing=status==TT_OK;
        if(ticket->kind==TT_UI_REQUEST_ROOT)
            presented=tt_ui_complete_root(&access->ui,ticket,status,&access->origin,token,access->title,
                                      access->result->raw,TTE_RAW_LIMIT);
        else presented=tt_ui_complete_child(&access->ui,ticket,status,token,caption,access->result->raw,TTE_RAW_LIMIT);
    }
    if(access->publishing && GetTickCount()-access->request_tick>=TT_TRANSPORT_PUBLICATION_MS)
        access->publication_timeout=TRUE;
    access->publishing=FALSE;
    if(status==TT_OK && presented==TT_PENDING && !access->ui.last.opened &&
       tt_ui_ticket_matches(&access->ui,ticket,ticket->kind) && !access->publication_timeout) {
        ++access->validation_busy;return TT_PENDING;
    }
    if(access->publication_timeout) {
        tta_publication_rollback(access,previous_depth,token);
        if(tt_ui_ticket_matches(&access->ui,ticket,ticket->kind))tt_ui_cancel_pending(&access->ui);
        access->ui.last.opened=FALSE;
        presented=tt_ui_report(&access->ui,TT_TIMEOUT,ticket->kind==TT_UI_REQUEST_CHILD);
    }
    return presented;
}
/* Presentation only, after transport ownership has retired. A changed native
 * callback list is distinct from an unsupported format, without granting a
 * retry, weakening TTE classification or touching a draining transaction. */
static BOOL tta_provider_unstable(TtTransportResult transport,TteResult engine,BOOL busy,
                                   const TnpTxn *provider,uint64_t serial) {
    return !busy && transport==TT_TRANSPORT_COMPLETE && engine==TTE_UNCONFIRMED &&
        serial && provider && provider->serial==serial && provider->phase==TNP_DONE &&
        (provider->failure_witness_result==TNF_LIST_CHANGED || provider->failure_witness_result==TNF_THREAD);
}
static void tta_poll(void) {
    TtAccess *access=&tt_access;if(!access->issued_active || thu_busy() || access->ui_job_owned)return;
    TteResult engine=access->publication_engine;
    TtTransportResult result=access->publication_transport;BOOL busy=FALSE;
    if(!access->publication_ready) {
        engine=TTE_UNCONFIRMED;result=tt_transport_poll(access->issued.serial,access->result,&engine);
        if(result==TT_TRANSPORT_PENDING || result==TT_TRANSPORT_BUSY)return;
        busy=tt_transport_busy();
        if(busy && result==TT_TRANSPORT_COMPLETE)return;
        if(!busy) {
            access->publication_ready=TRUE;access->publication_prepared=FALSE;
            access->publication_engine=engine;access->publication_transport=result;
            access->publication_result=result==TT_TRANSPORT_COMPLETE?tta_engine_result(engine):
                result==TT_TRANSPORT_TIMEOUT?TT_TIMEOUT:TT_STALE;
            if(tta_provider_unstable(result,engine,FALSE,access->issued_provider,access->issued.serial))
                access->publication_result=TT_UNSTABLE;
        }
    }
    /* A latched abort retires presentation before resident cleanup finishes.
     * Completing/refusing a ticket changes its UI serial, so repeated polls
     * and a late result cannot report it twice or reopen a cancelled layer. */
    TtUiTicket ticket=access->issued;TnpTxn *provider=access->issued_provider;
    if(!tt_ui_ticket_matches(&access->ui,&ticket,ticket.kind)) {
        if(!busy) {tta_log_retired(access,result,engine);tta_publication_release(access);}
        else SecureZeroMemory(access->result,sizeof(*access->result));
        return;
    }
    TtResult status=access->publication_ready?access->publication_result:result==TT_TRANSPORT_COMPLETE?tta_engine_result(engine):
        result==TT_TRANSPORT_TIMEOUT?TT_TIMEOUT:TT_STALE;
    if(!access->publication_prepared && ticket.kind==TT_UI_REQUEST_ROOT &&
       result==TT_TRANSPORT_COMPLETE && engine==TTE_NO_TOOLTIP) {
        /* An actual rich TEXT can supply links without an own popup. Expose
         * its real text as a named link browser, without inventing a tooltip. */
        TteOps ops=tta_ops();TtDocument *parsed=NULL;uintptr_t vt=0;
        if(GetTickCount()-access->request_tick>=TT_TRANSPORT_PUBLICATION_MS)status=TT_TIMEOUT;
        else if(!read_exact(access->origin_source.source,&vt,8))status=TT_STALE;
        else if(vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA) {
            parsed=calloc(1,sizeof(*parsed));
            if(!parsed)status=TT_LIMIT;
            else {
                TteResult text_result=tte_text_source_document(&ops,&access->origin_source,access->result);
                status=tta_engine_result(text_result);
                if(text_result==TTE_OK) {
                    status=tt_document_parse(parsed,access->result->raw,TTE_RAW_LIMIT);
                    if(status==TT_OK) {
                        status=parsed->link_count?TT_OK:TT_NO_TOOLTIP;
                        if(parsed->link_count)wcscpy(access->title,L"Podpowiedzi w tekście elementu");
                    }
                }
            }
        }
        if(GetTickCount()-access->request_tick>=TT_TRANSPORT_PUBLICATION_MS)status=TT_TIMEOUT;
        if(parsed){SecureZeroMemory(parsed,sizeof(*parsed));free(parsed);}
        provider=NULL;access->issued_provider=NULL; /* Independent inline document is legacy. */
    }
    unsigned index=ticket.kind==TT_UI_REQUEST_ROOT?0:ticket.link.depth;
    if(GetTickCount()-access->request_tick>=TT_TRANSPORT_PUBLICATION_MS)status=TT_TIMEOUT;
    if(index>=TT_STACK_LIMIT)status=TT_LIMIT;
    TtToken token={{index+1u,access->serial,ticket.serial,0}};
    if(!access->publication_prepared) {
        if(status==TT_OK)status=tta_frame_publish(access,index,&token,access->result,provider);
        if(!busy) {access->publication_result=status;access->publication_prepared=TRUE;}
    }
    TtResult presented=status==TT_OK && tta_needs_hwnd(access,index)?
        tta_ui_job(TTA_UI_JOB_PUBLICATION,TT_UI_OPEN,&ticket,&token,status):
        tta_present(access,status,&ticket,&token);
    if(access->ui_job_owned)return; /* Timed-out callback still owns all UI. */
    if(status==TT_OK && presented==TT_PENDING && !access->ui.last.opened &&
       tt_ui_ticket_matches(&access->ui,&ticket,ticket.kind))return;
    tta_terminal_diagnostic_latch(access,presented);
    tta_log_provider("complete",result,engine,presented,busy?NULL:provider);
    if(!busy)tta_publication_release(access);
    else SecureZeroMemory(access->result,sizeof(*access->result));
}
/* Navigation may survive a failed child while its actor drains. Starting
 * another child must not replace that actor's borrowed provider snapshots. */
static BOOL tta_child_read_key(TtAccess *access,TtUiAction action) {
    return access && action==TT_UI_ENTER && access->origin_kind==TTA_MAP &&
        access->ui.stack && access->ui.stack->depth && access->ui.stack->depth<=TT_STACK_LIMIT &&
        !tt_ui_pending(&access->ui) &&
        access->ui.stack->frames[access->ui.stack->depth-1u].area==TT_AREA_LINKS;
}
static BOOL tta_child_read_boundary(void *opaque,BOOL (*sample)(void *),void *context) {
    TtAccess *access=opaque;uint64_t began=ttd_clock();
    TtdContext saved=ttd_enter(&access->child_trace,TTD_ACTOR,TTD_SOURCE,0);
    BOOL result=FALSE;
    __try {result=tta_read_once_boundary(access,TTE_READ_ACTOR,sample,context);}
    __finally {access->child_cost.read_ticks+=ttd_clock()-began;ttd_leave(saved);}
    return result;
}
static TtResult tta_child_read_enter(TtAccess *access) {
    if(!access->ui_hwnd_running || !tta_hwnd(access) || tt_transport_busy() ||
       !tta_child_read_key(access,TT_UI_ENTER))return TT_INVALID;
    if(!++access->child_intent)++access->child_intent;
    ZeroMemory(&access->child_cost,sizeof(access->child_cost));
    ZeroMemory(&access->child_trace,sizeof(access->child_trace));
    access->child_cost.intent=access->child_trace.serial=access->child_intent;
    access->child_cost.pending=TRUE;access->child_read_running=TRUE;
    uint64_t began=ttd_clock();TtResult result=TT_INVALID;
    __try {result=ttc_read_enter(&access->ui,tta_child_read_boundary,access,&access->child_cost.outcome);}
    __finally {
        access->child_read_running=FALSE;access->child_cost.total_ticks=ttd_clock()-began;
        access->child_cost.key_age_ms=GetTickCount()-access->key_tick;
        TtdBucket *bucket=&access->child_trace.bucket[TTD_ACTOR][TTD_SOURCE];
        access->child_cost.scopes=(uint64_t)bucket->scopes;
        access->child_cost.max_proofs=(uint64_t)bucket->max_proofs;
        access->child_cost.first_clause=bucket->first.clause;
        access->child_cost.first_detail=bucket->first.detail;
        access->child_cost.first_result=bucket->first.result;
        if(!access->child_cost.outcome.committed) {
            access->ui_job_child=FALSE;ZeroMemory(&access->ui_job_child_ticket,sizeof(access->ui_job_child_ticket));
            ZeroMemory(&access->ui_job_child_source,sizeof(access->ui_job_child_source));access->ui_job_child_text=0;
            SecureZeroMemory(access->ui_job_child_header,sizeof(access->ui_job_child_header));
        }
    }
    access->child_cost.result=result;
    access->child_cost.queue_serial=access->ui_job_child?access->ui_job_child_ticket.serial:0;
    if(!access->child_cost.outcome.committed)result=tt_ui_report(&access->ui,result,TRUE);
    return result;
}
static BOOL tta_key_read_boundary(void *opaque,BOOL (*sample)(void *),void *context) {
    TtAccess *access=opaque;uint64_t began=ttd_clock();BOOL result=FALSE;
    TtdContext saved=ttd_enter(&access->key_trace,TTD_ACTOR,TTD_SOURCE,0);
    __try {result=tta_read_once_boundary(access,TTE_READ_ACTOR,sample,context);}
    __finally {access->key_cost.read_ticks+=ttd_clock()-began;ttd_leave(saved);}
    return result;
}
static TtResult tta_key_read(TtAccess *access,TtUiAction action) {
    if(!access->key_cost.pending || !access->ui_hwnd_running || !tta_hwnd(access))return TT_INVALID;
    /* A live producer owns its changing graph. Movement does not replay a
     * request or cancel it while merely reporting that this read is busy. */
    BOOL producer_busy=tt_transport_busy();
    access->key_read_running=TRUE;uint64_t began=ttd_clock();TtResult result=TT_INVALID;
    __try {result=producer_busy?tt_ui_report(&access->ui,TT_PENDING,FALSE):
        ttc_read_key(&access->ui,action,tta_key_read_boundary,access,&access->key_cost.outcome);}
    __finally {
        access->key_read_running=FALSE;access->key_cost.total_ticks=ttd_clock()-began;
        access->key_cost.key_age_ms=GetTickCount()-access->key_tick;
        TtdBucket *bucket=&access->key_trace.bucket[TTD_ACTOR][TTD_SOURCE];
        access->key_cost.scopes=(uint64_t)bucket->scopes;access->key_cost.max_proofs=(uint64_t)bucket->max_proofs;
        access->key_cost.first_clause=bucket->boundary_first.clause?bucket->boundary_first.clause:bucket->first.clause;
        access->key_cost.first_detail=bucket->boundary_first.clause?bucket->boundary_first.detail:bucket->first.detail;
        access->key_cost.first_result=bucket->boundary_first.clause?bucket->boundary_first.result:bucket->first.result;
    }
    if(!producer_busy && !access->key_cost.outcome.committed)result=tt_ui_report(&access->ui,result,FALSE);
    return result;
}
static TtResult tta_ui_action_local(TtUiAction action) {
    TtAccess *access=&tt_access;const TtFrame *current=NULL;TtResult result;
    access->validation_scope=TRUE;access->validation_deadline=GetTickCount()+500u;
    if(action==TT_UI_ESCAPE)tth_cancel();
    if(action==TT_UI_ENTER && tt_transport_busy() && !tt_ui_pending(&access->ui) &&
       tt_stack_current(access->ui.stack,&current)==TT_OK && current->area==TT_AREA_LINKS) {
        memset(&access->ui.last,0,sizeof(access->ui.last));
        access->ui.last.model_result=TT_PENDING;
        result=tt_ui_say(&access->ui,L"Trwa kończenie poprzedniego odczytu podpowiedzi",TRUE)?TT_PENDING:TT_SPEECH_FAILED;
    } else if(access->ui_hwnd_running && !tt_transport_busy() && tta_child_read_key(access,action))
        result=tta_child_read_enter(access);
    else if(access->ui_hwnd_running && access->origin_kind==TTA_MAP && ttc_read_key_allowed(&access->ui,action))
        result=tta_key_read(access,action);
    else result=tt_ui_step(&access->ui,action);
    /* A validation overlap before request dispatch must not create a pending
     * request with no actor. The key is consumed; the user can try again. */
    if(tt_ui_pending(&access->ui) && !access->issued_active && !access->ui_job_child) {
        tt_ui_cancel_pending(&access->ui);result=tt_ui_report(&access->ui,TT_PENDING,TRUE);
    }
    if(result==TT_PENDING && action!=TT_UI_ESCAPE && !access->ui.last.speech_attempted)
        result=tt_ui_report(&access->ui,TT_PENDING,FALSE);
    if(!tt_ui_pending(&access->ui) && access->issued_active) {
        tt_transport_cancel(access->issued.serial);
    }
    access->validation_scope=FALSE;
    return result;
}
static BOOL tta_ui_job_speech(TtAccess *access) {
    Speech *speech=access->speech;HMODULE actual=NULL;
    access->ui_job_speech_ready=FALSE;
    if(!speech || !speech->dll || !speech->test || !speech->cancel || !speech->speak)return FALSE;
    uintptr_t addresses[]={(uintptr_t)speech->test,(uintptr_t)speech->cancel,(uintptr_t)speech->speak};
    for(unsigned i=0;i<3u;++i)
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              (LPCWSTR)addresses[i],&actual) || actual!=speech->dll)return FALSE;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                          (LPCWSTR)addresses[2],&actual) || actual!=speech->dll)return FALSE;
    access->ui_job_speech=*speech;access->ui_job_speech_ready=TRUE;return TRUE;
}
static TtResult tta_ui_job_run(void *opaque) {
    TtAccess *access=opaque;TtResult result=TT_PENDING;
    if(access!=&tt_access || thu_guard()!=TT_VALIDATION_CURRENT)return TT_PENDING;
    InterlockedExchange(&access->ui_job_stage,1);access->ui_hwnd_running=TRUE;
    __try {
        InterlockedExchange(&access->ui_job_stage,2);
        result=access->ui_job_kind==TTA_UI_JOB_PUBLICATION?
            tta_present(access,access->ui_job_status,&access->ui_job_ticket,&access->ui_job_token):
            tta_ui_action_local(access->ui_job_action);
        access->ui_job_result=result;
        InterlockedExchange(&access->ui_job_stage,3);
    } __finally {access->ui_hwnd_running=FALSE;}
    return result;
}
/* Only after callback0. No HWND callback dereferences return_settings/map or
 * the worker's Speech. A failed/late job cannot dispatch a child or return. */
static TtResult tta_ui_job_finish(TtAccess *access) {
    if(!access->ui_job_owned || thu_busy())return TT_PENDING;
    access->ui_hwnd_running=FALSE;access->validation_scope=FALSE;access->publishing=FALSE;
    TtResult result=access->ui_job_result;
    if(access->ui_job_abandoned || access->ui_job_transport!=TT_VALIDATION_CURRENT || access->ui_job_invalidate) {
        if(access->ui_job_kind==TTA_UI_JOB_PUBLICATION)
            tta_publication_rollback(access,access->ui_job_previous_depth,&access->ui_job_token);
        else if(access->ui.stack->depth==access->ui_job_previous_depth && access->ui.stack->depth) {
            TtFrame *frame=&access->ui.stack->frames[access->ui.stack->depth-1u];
            frame->area=access->ui_job_previous_area;
            frame->selection[0]=access->ui_job_previous_selection[0];
            frame->selection[1]=access->ui_job_previous_selection[1];
            access->ui.stack->serial=access->ui_job_previous_serial;
        }
        tt_ui_cancel_pending(&access->ui);access->ui.last.opened=FALSE;
        BOOL changed=access->ui_job_invalidate || access->ui_job_transport==TT_VALIDATION_CHANGED;
        if(changed)(void)tt_ui_step(&access->ui,TT_UI_INVALIDATE);
        result=tt_ui_report(&access->ui,changed?TT_STALE:TT_TIMEOUT,
                           access->ui_job_kind==TTA_UI_JOB_PUBLICATION && access->ui_job_ticket.kind==TT_UI_REQUEST_CHILD);
    } else if(access->ui_job_child) {
        TtUiTicket ticket=access->ui_job_child_ticket;
        result=tt_ui_ticket_matches(&access->ui,&ticket,TT_UI_REQUEST_CHILD)?
            tta_start(&ticket,&access->ui_job_child_source,access->ui_job_child_text,access->ui_job_child_header):TT_STALE;
        if(result!=TT_PENDING || !access->issued_active) {
            tt_ui_cancel_pending(&access->ui);result=tt_ui_report(&access->ui,result,TRUE);
        }
    } else if(access->ui_job_return) {
        result=tta_return(&access->ui_job_return_origin,access);
        if(result==TT_OK) {
            access->ui.last.returned=TRUE;access->ui.last.model_result=TT_CLOSED;
            result=tt_ui_say(&access->ui,L"Powrót do poprzedniego ekranu",TRUE)?TT_CLOSED:TT_SPEECH_FAILED;
        } else result=tt_ui_report(&access->ui,result,FALSE);
    }
    access->ui_job_child=access->ui_job_return=FALSE;
    SecureZeroMemory(access->ui_job_child_header,sizeof(access->ui_job_child_header));
    access->ui_job_owned=FALSE;access->ui_job_result=result;
    tta_child_read_cost_log(access,result);tta_key_read_cost_log(access,result);
    access->ui_job_abandoned=access->ui_job_invalidate=FALSE;return result;
}
static TtResult tta_ui_job(unsigned kind,TtUiAction action,const TtUiTicket *ticket,
                           const TtToken *token,TtResult status) {
    TtAccess *access=&tt_access;
    if(thu_busy() || access->ui_job_owned)return TT_PENDING;
    if(!tta_ui_job_speech(access)) {
        if(kind==TTA_UI_JOB_PUBLICATION && ticket && tt_ui_ticket_matches(&access->ui,ticket,ticket->kind))
            tt_ui_cancel_pending(&access->ui);
        return tt_ui_report(&access->ui,TT_INVALID,kind==TTA_UI_JOB_PUBLICATION && ticket && ticket->kind==TT_UI_REQUEST_CHILD);
    }
    access->ui_job_kind=kind;access->ui_job_action=action;access->ui_job_status=status;
    if(ticket)access->ui_job_ticket=*ticket;else ZeroMemory(&access->ui_job_ticket,sizeof(access->ui_job_ticket));
    if(token)access->ui_job_token=*token;else ZeroMemory(&access->ui_job_token,sizeof(access->ui_job_token));
    access->ui_job_previous_depth=access->ui.stack->depth;
    access->ui_job_previous_serial=access->ui.stack->serial;
    if(access->ui.stack->depth) {
        const TtFrame *frame=&access->ui.stack->frames[access->ui.stack->depth-1u];
        access->ui_job_previous_area=frame->area;
        access->ui_job_previous_selection[0]=frame->selection[0];
        access->ui_job_previous_selection[1]=frame->selection[1];
    }
    access->ui_job_child=access->ui_job_return=FALSE;
    access->ui_job_abandoned=access->ui_job_invalidate=FALSE;
    access->ui_job_result=TT_PENDING;access->ui_job_owned=TRUE;
    InterlockedExchange(&access->ui_job_stage,0);
    if(kind==TTA_UI_JOB_KEY && access->origin_kind==TTA_MAP && ttc_read_key_allowed(&access->ui,action)) {
        if(!++access->key_intent)++access->key_intent;
        ZeroMemory(&access->key_cost,sizeof(access->key_cost));ZeroMemory(&access->key_trace,sizeof(access->key_trace));
        access->key_cost.intent=access->key_trace.serial=access->key_intent;
        access->key_cost.pending=TRUE;access->key_cost.outcome.computed=TT_INVALID;
        access->key_job_previous_ms=access->ui_job_ms;
    }
    DWORD began=GetTickCount(),deadline=began+500u;
    if(kind==TTA_UI_JOB_PUBLICATION && (LONG)((access->request_tick+TT_TRANSPORT_PUBLICATION_MS)-deadline)<0)
        deadline=access->request_tick+TT_TRANSPORT_PUBLICATION_MS;
    ThuRequest request={0};request.module=access->module;request.window=access->window;request.thread=access->thread;
    request.deadline_tick=deadline;request.generation=access->generation;
    request.paused=&navigation_paused;request.generation_state=&pause_generation;
    request.run=tta_ui_job_run;request.opaque=access;request.resident=TRUE;
    ++access->ui_job_calls;TtResult executed=TT_PENDING;
    access->ui_job_transport=thu_run(&request,&executed);
    access->ui_job_ms+=GetTickCount()-began;
    if(thu_busy()) {
        access->ui_job_abandoned=TRUE;gate_input(FALSE);
        tt_input_publish(FALSE,TT_KEY_BINDINGS_UNKNOWN,0,access->generation);return TT_PENDING;
    }
    if(access->ui_job_transport==TT_VALIDATION_CURRENT)access->ui_job_result=executed;
    return tta_ui_job_finish(access);
}
static TtResult tta_ui_action(TtUiAction action) {
    TtAccess *access=&tt_access;
    return (tta_needs_hwnd(access,TT_STACK_LIMIT) || tta_child_read_key(access,action))?
        tta_ui_job(TTA_UI_JOB_KEY,action,NULL,NULL,TT_OK):tta_ui_action_local(action);
}
/* Called before ordinary context controllers. An open/pending tooltip owns
 * only its own navigation; the source UI does not receive Enter or Escape. */
static BOOL tta_step(HMODULE module,const Menu *menu,SettingsUi *settings,MapUi *map,int menu_selection,
                     BOOL menu_announced,Speech *speech,LONG generation) {
    TtAccess *access=&tt_access;if(!tta_init(module))return FALSE;
    if(thu_busy()) {
        if(!own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0) ||
           access->generation!=generation) {thu_cancel();access->ui_job_invalidate=TRUE;}
        gate_input(FALSE);tt_input_publish(FALSE,TT_KEY_BINDINGS_UNKNOWN,0,generation);return TRUE;
    }
    access->speech=speech;access->return_settings=settings;access->return_map=map;
    if(access->ui_job_owned) {
        BOOL publication=access->ui_job_kind==TTA_UI_JOB_PUBLICATION;
        TtResult finished=tta_ui_job_finish(access);
        if(publication) {
            tta_log_provider("complete",access->publication_transport,access->publication_engine,finished,access->issued_provider);
            tta_publication_release(access);
        }
        gate_input(FALSE);return TRUE;
    }
    BOOL was_owned=tt_ui_active(&access->ui) || tt_ui_pending(&access->ui);
    tta_poll();
    if(thu_busy() || access->ui_job_owned)return TRUE;
    BOOL active=tt_ui_active(&access->ui) || tt_ui_pending(&access->ui);
    if(was_owned && !active) {gate_input(FALSE);return TRUE;}
    if(active) {
        /* Background checks only the live origin/focus. Full saved text is
         * validated on demand before publication, movement, read or Enter. */
        TtResult checked=tt_ui_active(&access->ui)?
            tt_stack_validate_token(access->ui.stack,&access->ui.stack->origin.token):TT_OK;
        if(checked==TT_STALE || checked==TT_INVALID) {
            tta_log("origin_invalid",0,0,checked);
            tta_invalidate();tta_speak(L"Podpowiedź zamknięta: źródło się zmieniło",TRUE,access);
        }
        int action=take_input();if(action)access->key_tick=last_input_tick;
        if(action) {
            TtUiAction mapped=action==NAV_PREVIOUS?TT_UI_PREVIOUS:action==NAV_NEXT?TT_UI_NEXT:
                action==NAV_FIRST?TT_UI_FIRST:action==NAV_LAST?TT_UI_LAST:
                action==NAV_AREA_NEXT?TT_UI_NEXT_AREA:action==NAV_AREA_PREV?TT_UI_PREVIOUS_AREA:
                action==NAV_ACTIVATE?TT_UI_ENTER:action==NAV_BACK?TT_UI_ESCAPE:TT_UI_REPEAT;
            TtResult stepped=tta_ui_action(mapped);
            if(thu_busy() || access->ui_job_owned)return TRUE;
            if(mapped==TT_UI_ESCAPE || mapped==TT_UI_ENTER)tta_log("navigation",0,0,stepped);
        }
        TtPhysicalRequest repeat={0};if(tt_input_take(&repeat))(void)tta_ui_action(TT_UI_REPEAT);
        if(thu_busy() || access->ui_job_owned)return TRUE;
        BOOL ready=own_window_foreground() && (tt_ui_active(&access->ui) || tt_ui_pending(&access->ui)) &&
            !InterlockedCompareExchange(&navigation_paused,0,0);
        gate_input_mode(ready,INPUT_MODE_TOOLTIP);
        if(ready && !tt_transport_busy() && !tth_busy()) {TtBindingsSnapshot bindings={0};unsigned state=tt_bindings_current((uintptr_t)GetModuleHandleW(NULL),
            access->origin_source.context,access->origin_kind==TTA_SETTINGS?access->settings->layout.root:
            access->origin_kind==TTA_MAP?access->map.view->document->layout.proof.root:access->origin_source.boundary,
            tta_binding_read,NULL,&bindings);tt_input_publish(TRUE,state,access->offer_cookie,generation);}
        else tt_input_publish(FALSE,TT_KEY_BINDINGS_UNKNOWN,0,generation);
        return TRUE;
    }
    if(tt_transport_busy() || tth_busy()) {
        /* The source controllers may resume their own fresh guards and input.
         * Do not rebuild generation/menu/map/settings/frame snapshots still
         * borrowed by the HWND actor, or publish a new Alt+T offer. */
        tt_input_publish(FALSE,TT_KEY_BINDINGS_UNKNOWN,0,generation);return FALSE;
    }
    access->generation=generation;access->offer_kind=TTA_NONE;
    DWORD offer_tick=GetTickCount();
    BOOL offered=tta_offer_map(map,generation) || tta_offer_settings(settings,menu,generation) ||
        tta_offer_menu(menu,menu_selection,menu_announced,generation);
    DWORD offer_ms=GetTickCount()-offer_tick;
    if(offered)access->offer_cookie=tta_cookie();
    TtPhysicalRequest physical={0};BOOL requested=tt_input_take(&physical);
    if(requested) {
        DWORD binding_tick=GetTickCount(),freeze_ms=0;
        TtBindingsSnapshot current_bindings={0};
        uintptr_t root=access->offer_kind==TTA_SETTINGS?settings->document->layout.root:
            access->offer_kind==TTA_MAP?map->document->layout.proof.root:access->offer.boundary;
        unsigned binding_state=offered?tt_bindings_current((uintptr_t)GetModuleHandleW(NULL),access->offer.context,
            root,tta_binding_read,NULL,&current_bindings):TT_KEY_BINDINGS_UNKNOWN;
        DWORD binding_ms=GetTickCount()-binding_tick;
        if(GetTickCount()-physical.sent>=TT_TRANSPORT_DEADLINE_MS) {
            tta_prepare_log(1u,physical.sent,offer_ms,binding_ms,0u,TT_TIMEOUT);
            tta_speak(L"Nie udało się odczytać podpowiedzi: przekroczono limit czasu",TRUE,access);return TRUE;
        }
        if(!offered || physical.gate.source_cookie!=access->offer_cookie || physical.gate.generation!=(uint32_t)generation ||
           binding_state!=TT_KEY_BINDINGS_FREE || ok_activation_pending()) {
            tta_prepare_log(2u,physical.sent,offer_ms,binding_ms,0u,TT_STALE);
            tta_speak(L"Nie udało się odczytać podpowiedzi: źródło lub fokus się zmienił",TRUE,access);return TRUE;
        }
        access->menu=*menu;access->origin_source=access->offer;
        access->origin_kind=access->offer_kind;access->origin_area=access->offer_area;access->origin_index=access->offer_index;
        if(access->origin_kind==TTA_SETTINGS)*access->settings=*settings->document;
        if(access->origin_kind==TTA_MAP) {
            DWORD freeze_tick=GetTickCount();
            ttm_snapshot_destroy(&access->map);
            if(ttm_snapshot_copy(map,&access->origin_source,&access->map)!=TTE_OK) {
                tta_prepare_log(3u,physical.sent,offer_ms,binding_ms,GetTickCount()-freeze_tick,TT_STALE);
                tta_speak(L"Nie udało się odczytać podpowiedzi: źródło się zmieniło",TRUE,access);return TRUE;}
            freeze_ms=GetTickCount()-freeze_tick;
            mp_disarm(map);mpw_start_disarm(&map->workspace);
        }
        access->generation=generation;access->window=(HWND)physical.gate.window;
        access->thread=GetWindowThreadProcessId(access->window,NULL);access->key_tick=physical.sent;access->physical=physical;
        ++access->serial;if(!access->serial)++access->serial;
        access->origin_token=(TtToken){{0,access->serial,access->origin_source.source,access->origin_source.pin[1]}};
        access->origin=(TtOrigin){access->origin_token,access->origin_area,access->origin_index};
        wcscpy(access->title,access->offer_title);
        for(unsigned i=0;i<TT_STACK_LIMIT;++i)tta_frame_clear(&access->frame[i]);
        if(access->origin_kind==TTA_SETTINGS && access->origin_area==ST_AREA_OPTIONS &&
           !st_item_current(access->settings,access->origin_index,&access->item)) {
            tta_prepare_log(4u,physical.sent,offer_ms,binding_ms,freeze_ms,TT_STALE);
            tta_speak(L"Nie udało się odczytać podpowiedzi: źródło się zmieniło",TRUE,access);return TRUE;}
        if(access->origin_kind==TTA_SETTINGS && !tts_settings_capture(&access->menu,access->settings,&access->item,
           access->origin_area,access->origin_index,access->origin_source.source,&access->settings_proof)) {
            tta_prepare_log(4u,physical.sent,offer_ms,binding_ms,freeze_ms,TT_STALE);
            tta_speak(L"Nie udało się potwierdzić źródła podpowiedzi",TRUE,access);return TRUE;}
        tta_prepare_log(5u,physical.sent,offer_ms,binding_ms,freeze_ms,TT_OK);
        (void)tt_ui_step(&access->ui,TT_UI_OPEN);
        gate_input_mode(tt_ui_active(&access->ui) || tt_ui_pending(&access->ui),INPUT_MODE_TOOLTIP);
        return TRUE;
    }
    if(offered) {TtBindingsSnapshot bindings={0};unsigned state=tt_bindings_current((uintptr_t)GetModuleHandleW(NULL),
        access->offer.context,access->offer_kind==TTA_SETTINGS?settings->document->layout.root:
        access->offer_kind==TTA_MAP?map->document->layout.proof.root:access->offer.boundary,tta_binding_read,NULL,&bindings);
        tt_input_publish(TRUE,state,access->offer_cookie,generation);
    } else tt_input_publish(FALSE,TT_KEY_BINDINGS_UNKNOWN,0,generation);
    return FALSE;
}
static void tta_stop(void) {tta_invalidate();thu_stop();tth_stop();tt_transport_stop();}
#endif
