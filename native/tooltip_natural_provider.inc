#ifndef EU5ACCESS_TOOLTIP_NATURAL_PROVIDER
#define EU5ACCESS_TOOLTIP_NATURAL_PROVIDER
#define TNP_CLEANUP_MS 2000u
_Static_assert((unsigned)TNF_READ_ACTOR==(unsigned)TTE_READ_ACTOR &&
    (unsigned)TNF_READ_PRE==(unsigned)TTE_READ_PRE && (unsigned)TNF_READ_POST==(unsigned)TTE_READ_POST,
    "natural frame and engine read phases agree");
/* Include after natural_frame, natural_read and tooltip_transport. This is
 * the resident transaction, not a native implementation: all game actions
 * remain in the caller's reviewed adapters. It never evaluates expressions,
 * invokes the GUI updater, changes raw GUI flags, or inserts a candidate.
 *
 * Initialize once before native registration. The transaction, observer,
 * adapter opaque and module remain resident after retirement/quarantine.
 * A native remove returning void is NOT proof that its opaque is detached.
 * No pointer from TtTransportStepCall is retained. The pure read_ops supplied
 * at initialization must not be transport's callback-local guarded ops. */
#ifndef TNP_PREPARED_DEFINED
#define TNP_PREPARED_DEFINED
typedef struct TnpPrepared {
    TteSource source;
    uintptr_t prefab,cache_key;
    TteExtraBinding extra;
    BOOL custom;
} TnpPrepared;
#endif

typedef enum TnpCheck {TNP_READY,TNP_WAIT,TNP_REFUSED} TnpCheck;
typedef enum TnpPhase {
    TNP_START,TNP_WAIT_INITIAL_HIDDEN,TNP_BIND,TNP_REGISTER,TNP_ARM,
    TNP_SHOW,TNP_WAIT_WITNESS,TNP_HIDE,TNP_WAIT_HIDDEN,TNP_READ,
    TNP_DISARM,TNP_RETIRE,TNP_WAIT_RETIRED,TNP_SETTLE,TNP_DONE,TNP_QUARANTINE,
    TNP_SYNC_PAIR /* Appended to preserve existing numeric completion diagnostics. */
} TnpPhase;
/* Numeric progress only; never an admission, retry or completion predicate. */
typedef enum TnpSyncState {
    TNP_SYNC_ATTEMPTED=1u,TNP_SYNC_ACCEPTED=2u,TNP_SYNC_SEAM_STARTED=4u,
    TNP_SYNC_SEAM_READY=8u,TNP_SYNC_REARMED=16u,TNP_SYNC_LATER_REFUSAL=32u
} TnpSyncState;
typedef struct TnpSyncSnapshot {uint32_t state;TnfSyncDiagnostic diagnostic;} TnpSyncSnapshot;
typedef struct TnpPair {
    TnfRoute route;
    uint64_t pre_id,post_id;
    uintptr_t pre_entry,post_entry;
} TnpPair;
typedef struct TnpOps {
    /* Init/Base/Destroy and request/header ownership finish inside prepare.
     * Plain/NO_TOOLTIP finish without registration or Show. On failure after
     * touching a custom cache, preserve its copied identity in prepared. */
    TteResult (*prepare)(void *,const TtTransportStepCall *,TnpPrepared *,TteDocument *);
    /* Bind once while initially hidden, before registration. The adapter
     * owns a partial-bind ledger too; a failure must never lose its own pool.
     * It may update source's own binding fields and the ROOT owner serial,
     * never source/definition/private-cache identity. */
    TteResult (*bind_once)(void *,const TtTransportStepCall *,TnpPrepared *);
    /* Pure cleanup-safe proofs, independent of focus, pause and deadline.
     * owned pins exact cache_key (ROOT definition or typed owned_cache),
     * source/creation serial, prefab/VT/context/reciprocal complete subtree.
     * It accepts our shown cache and excludes every native candidate. */
    BOOL (*owned)(void *,const TnpPrepared *);
    /* Native pre/post callbacks run inside ctx168&8. This separate pure
     * adapter pins exact source/cache/binding identity while permitting that
     * active frame. Tnf independently samples graph/visibility/canvas. Never
     * reuse the idle-only Show/Hide/cleanup ownership predicate here. */
    BOOL (*frame_owned)(void *,const TnpPrepared *);
    BOOL (*owner_thread)(void *,const TnpPrepared *);
    TnpCheck (*hidden)(void *,const TnpPrepared *); /* requested/effective + canvas */
    /* Canonical 30DCEA0(prefab,show,0), not a callback invoked directly.
     * Before Show: fresh source/focus/modal/deadline/no-UIAction and subtree.
     * Cleanup Hide uses only owner_thread/owned/idle; async Hide is awaited.
     * The adapter must recheck these boundaries immediately before the call. */
    TteResult (*visibility)(void *,const TnpPrepared *,BOOL show);
    /* Canonical registration/reuse of the SAME resident observer pair after
     * bind. Before ARM, an adapter may maintain its inactive pre entry
     * with a bounded remove/drain/add ledger and return WAIT between phases.
     * IDs/entry/route are published before READY; partial handles must remain
     * available for cleanup. A single post-Show SYNC may reuse this seam only
     * after strict append validation closed the old window. No bind or Show
     * retry, no deadline renewal. REFUSED supplies failure. */
    TnpCheck (*register_pair)(void *,const TtTransportStepCall *,const TnpPrepared *,TnfObserver *,TnpPair *,TteResult *);
    void (*retire_pair)(void *,const TnpPrepared *,const TnpPair *);
    /* READY also permits a permanently inactive persistent pair, provided
     * callbacks still point to this exact resident observer and will not be
     * reset/moved/freed. Otherwise require canonical deferred-remove drain. */
    TnpCheck (*pair_retired)(void *,const TnpPrepared *,const TnpPair *);
    /* Release only OUR owner/pool quarantine after hidden/disarm/current
     * binding. Keep borrowed models resident. This proof must also work on
     * ordinary cancel without relying on focus/deadline. Fault never settles.
     * document is non-NULL only for a complete natural document. */
    BOOL (*settle)(void *,const TnpPrepared *,TteResult,const TteDocument *);
    int (*read)(void *,uintptr_t,void *,size_t);
    uint32_t (*thread_id)(void *);
    int (*canvas_ready)(void *,uintptr_t,uintptr_t,int);
    /* Worker may call tnp_wake while WAITING, including abort/drain. It only
     * posts transport's next token; it never serves as frame completion. */
    BOOL (*wake)(void *,uint64_t);
    void *opaque;
    DWORD (*clock)(void *); /* Optional deterministic fixture clock; NULL uses GetTickCount. */
    /* Optional pure no-progress hint, only for OUR inactive deferred Remove.
     * TRUE yields without source/document read. FALSE never admits an action:
     * the ordinary full registration path must still prove it freshly. */
    BOOL (*registration_waiting)(void *,const TnpPrepared *,const TnpPair *);
    int (*read_ids)(void *,uintptr_t,unsigned,uint64_t *);
} TnpOps;
typedef struct TnpTxn {
    volatile LONG wake_enabled;
    volatile LONG64 wake_serial;
    TnpOps ops;TteOps read_ops;
    TnpPrepared prepared;TnfOrigin origin;TnpPair pair;
    TnfObserver observer;TnrContext reader;TnfProof proof;TnrDocument natural;
    TteSource request_source;
    uint64_t serial;
    DWORD hwnd_thread;
    DWORD cleanup_tick;
    uint64_t phase_ticks[TNP_SYNC_PAIR+1u],phase_tick;
    TnpPhase timed_phase;
    TnpPhase phase,failure_phase;
    TnfResult failure_witness_result;
    LONG failure_reader_reason,failure_snapshot_stage;
    uint32_t failure_observed_thread[2];
    uint32_t failure_list_kind,failure_list_reason,failure_list_mask;
    /* Read-only wait diagnostics are retained before cleanup changes the
     * observer/reader reason. Skipped wakes never become successful proofs. */
    uint32_t wait_samples,wait_skipped,wait_result,wait_stage,wait_reader_reason;
    uint32_t registration_polls,registration_skipped;
    uint32_t failure_callback_result[2];
    TnfWaitStamp wait_stamp;
    BOOL wait_stamp_valid;
    TteResult result;
    TtTransportResult abort_reason;
    BOOL started,prepared_once,bind_attempted,register_attempted,armed;
    BOOL show_attempted,hide_attempted,retire_attempted,pair_safe;
    BOOL aborted,faulted,natural_ready,settled,cleanup_started,failure_recorded;
    BOOL sync_attempted;
    uint32_t sync_state;
    TnfSyncDiagnostic sync_diagnostic;
} TnpTxn;
_Static_assert(offsetof(TnpTxn,wake_serial)%8u==0u,"EU5 natural provider Interlocked64 alignment");
/* Caller supplies a retired actor only. A stale ticket or a still-live phase
 * has no diagnostic, including when the resident transaction was reused. */
static inline BOOL tnp_sync_diagnostic_snapshot(const TnpTxn *t,uint64_t serial,TnpSyncSnapshot *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!t || !serial || t->serial!=serial || (t->phase!=TNP_DONE && t->phase!=TNP_QUARANTINE))return FALSE;
    out->state=t->sync_state;out->diagnostic=t->sync_diagnostic;return TRUE;
}
static inline BOOL tnp_wake(TnpTxn *t);
static inline DWORD tnp_clock(TnpTxn *t) {
    return t->ops.clock?t->ops.clock(t->ops.opaque):GetTickCount();
}
static inline void tnp_trace_phase(TnpTxn *t) {
    uint64_t now=ttd_clock();
    if(t->phase_tick && t->timed_phase<=TNP_SYNC_PAIR)
        t->phase_ticks[t->timed_phase]+=now-t->phase_tick;
    t->phase_tick=now;t->timed_phase=t->phase;
}
static inline BOOL tnp_cleanup_expired(TnpTxn *t) {
    return t->cleanup_started && (DWORD)(tnp_clock(t)-t->cleanup_tick)>=TNP_CLEANUP_MS;
}

static inline int tnp_frame_read(void *opaque,uintptr_t at,void *out,size_t size) {
    TnpTxn *t=opaque;return t->ops.read(t->ops.opaque,at,out,size);
}
static inline int tnp_frame_read_ids(void *opaque,uintptr_t at,unsigned count,uint64_t *out) {
    TnpTxn *t=opaque;return t->ops.read_ids && t->ops.read_ids(t->ops.opaque,at,count,out);
}
static inline uint32_t tnp_frame_thread(void *opaque) {
    TnpTxn *t=opaque;return t->ops.thread_id(t->ops.opaque);
}
static inline int tnp_frame_identity(void *opaque,const TnfOrigin *origin) {
    TnpTxn *t=opaque;
    if(!tnf_origin_same(origin,&t->origin)){ttd_fail(TTD_FRAME_IDENTITY,1u,0,0,0,0);return FALSE;}
    if(!t->ops.frame_owned(t->ops.opaque,&t->prepared)){ttd_fail(TTD_FRAME_IDENTITY,2u,0,0,0,0);return FALSE;}
    if(!t->read_ops.source_current(t->read_ops.opaque,&t->prepared.source)){
        ttd_fail(TTD_FRAME_IDENTITY,3u,0,0,0,0);return FALSE;
    }
    return TRUE;
}
static inline int tnp_frame_semantic(void *opaque,uintptr_t widget,uintptr_t vt,
                                    int boundary,TnfSemantic *out) {
    TnpTxn *t=opaque;return tnr_semantic_sample_typed(&t->reader,widget,vt,boundary,out);
}
static inline int tnp_frame_canvas(void *opaque,uintptr_t context,uintptr_t widget,int visible) {
    TnpTxn *t=opaque;return t->ops.canvas_ready(t->ops.opaque,context,widget,visible);
}
/* Called after the native post observer released its lock, also inactive.
 * It only posts our next transport token through resident atomic wake state. */
static inline void tnp_frame_notify(void *opaque) {(void)tnp_wake((TnpTxn *)opaque);}
static inline BOOL tnp_frame_read_once(void *opaque,unsigned phase,BOOL (*sample)(void *),void *sample_opaque) {
    TnpTxn *t=opaque;
    return t->read_ops.read_once_boundary?
        t->read_ops.read_once_boundary(t->read_ops.opaque,phase,sample,sample_opaque):sample(sample_opaque);
}
static inline BOOL tnp_initialize(TnpTxn *t,const TnpOps *ops,const TteOps *read_ops) {
    if(!t || !ops || !read_ops || !ops->prepare || !ops->bind_once || !ops->owned || !ops->frame_owned ||
       !ops->owner_thread || !ops->hidden || !ops->visibility || !ops->register_pair ||
       !ops->retire_pair || !ops->pair_retired || !ops->settle || !ops->read ||
       !ops->thread_id || !ops->canvas_ready || !ops->wake ||
       !read_ops->source_current || !read_ops->prefab_bound)return FALSE;
    ZeroMemory(t,sizeof(*t));t->ops=*ops;t->read_ops=*read_ops;
    t->phase=TNP_START;t->result=TTE_UNCONFIRMED;t->pair_safe=TRUE;
    TnfOps frame={tnp_frame_read,tnp_frame_thread,tnp_frame_identity,
        tnp_frame_semantic,tnp_frame_canvas,t,tnp_frame_notify,tnp_frame_read_once,
        ops->read_ids?tnp_frame_read_ids:NULL};
    tnf_initialize(&t->observer,&frame);return TRUE;
}
/* Only after the consumer has copied the completed document into independent
 * frame storage. Reuse keeps the observer/callback addresses and pair IDs;
 * register_pair must freshly prove the same-context persistent pair/pre-last.
 * A quarantined observer can never be reset or rearmed by this function. */
static inline BOOL tnp_rearm(TnpTxn *t) {
    if(!t || t->phase!=TNP_DONE || !t->pair_safe || t->faulted || !tnf_enter(&t->observer))return FALSE;
    if(InterlockedCompareExchange(&t->observer.active,0,0)) {tnf_leave(&t->observer);return FALSE;}
    InterlockedExchange(&t->wake_enabled,0);InterlockedExchange64(&t->wake_serial,0);
    ZeroMemory(&t->prepared,sizeof(t->prepared));ZeroMemory(&t->origin,sizeof(t->origin));
    ZeroMemory(&t->reader,sizeof(t->reader));ZeroMemory(&t->proof,sizeof(t->proof));
    SecureZeroMemory(&t->natural,sizeof(t->natural));ZeroMemory(&t->request_source,sizeof(t->request_source));
    t->serial=0;t->hwnd_thread=0;t->cleanup_tick=0;t->phase=TNP_START;t->result=TTE_UNCONFIRMED;
    ZeroMemory(t->phase_ticks,sizeof(t->phase_ticks));t->phase_tick=0;t->timed_phase=TNP_START;
    t->abort_reason=TT_TRANSPORT_PENDING;t->started=t->prepared_once=t->bind_attempted=FALSE;
    t->register_attempted=t->armed=t->show_attempted=t->hide_attempted=FALSE;
    t->retire_attempted=t->aborted=t->natural_ready=t->settled=t->cleanup_started=t->failure_recorded=FALSE;
    t->sync_attempted=FALSE;
    t->sync_state=0;ZeroMemory(&t->sync_diagnostic,sizeof(t->sync_diagnostic));
    t->failure_phase=TNP_START;
    t->failure_witness_result=TNF_OK;t->failure_reader_reason=0;t->failure_snapshot_stage=TNF_SNAPSHOT_NONE;
    ZeroMemory(t->failure_observed_thread,sizeof(t->failure_observed_thread));
    t->failure_list_kind=t->failure_list_reason=t->failure_list_mask=0;
    t->wait_samples=t->wait_skipped=t->wait_result=t->wait_stage=t->wait_reader_reason=0;
    t->registration_polls=t->registration_skipped=0;
    ZeroMemory(t->failure_callback_result,sizeof(t->failure_callback_result));
    ZeroMemory(&t->wait_stamp,sizeof(t->wait_stamp));t->wait_stamp_valid=FALSE;
    InterlockedExchange(&t->observer.snapshot_stage,TNF_SNAPSHOT_NONE);
    ZeroMemory(&t->observer.snapshot_list_failure,sizeof(t->observer.snapshot_list_failure));
    tnf_leave(&t->observer);return TRUE;
}
/* One resident transaction per context, not a new multi-megabyte allocation
 * per request. The worker/caller serializes begin with transport ownership. */
static inline BOOL tnp_begin(TnpTxn *t) {
    return t && ((t->phase==TNP_START && !t->started) || tnp_rearm(t));
}
static inline BOOL tnp_cleanup_owned(TnpTxn *t) {
    return t->prepared.custom && t->ops.owner_thread(t->ops.opaque,&t->prepared) &&
        t->ops.owned(t->ops.opaque,&t->prepared);
}
typedef struct TnpNormalSample {TnpTxn *transaction;const TtTransportStepCall *call;} TnpNormalSample;
static inline BOOL tnp_normal_current_sample(void *opaque) {
    TnpNormalSample *sample=opaque;TnpTxn *t=sample->transaction;const TtTransportStepCall *call=sample->call;
    return !t->aborted && call->abort_reason==TT_TRANSPORT_PENDING &&
        tte_native_ready(call->ops,&t->prepared.source) && tnp_cleanup_owned(t) &&
        tte_native_ready(call->ops,&t->prepared.source);
}
static inline BOOL tnp_normal_current(TnpTxn *t,const TtTransportStepCall *call) {
    /* One ephemeral pure scope owns both unchanged ready/source boundaries.
     * It ends here, before any action or YIELD; NULL retains the full sample. */
    TnpNormalSample sample={t,call};
    unsigned site=ttd_site(TTD_NORMAL);
    BOOL result=call->ops->read_boundary?
        call->ops->read_boundary(call->ops->opaque,tnp_normal_current_sample,&sample):
        tnp_normal_current_sample(&sample);
    ttd_site(site);return result;
}
/* ARM and READ contain no call into the game. Each borrows one ACTOR scope
 * for its admission, observer/document work and closing source check. ARM
 * mutates our observer once, hence read_once (never read_boundary). A failed
 * final dependency check must revoke its provisional active/ready state. */
typedef struct TnpPureRead {
    TnpTxn *transaction;const TtTransportStepCall *call;BOOL arm;
    TnfResult frame;TteResult content;
} TnpPureRead;
static inline BOOL tnp_pure_read_sample(void *opaque) {
    TnpPureRead *s=opaque;TnpTxn *t=s->transaction;
    if(!tnp_normal_current(t,s->call))return FALSE;
    if(s->arm) {
        s->frame=tnf_arm(&t->observer,&t->origin,&t->pair.route,
            t->pair.pre_id,t->pair.pre_entry,t->pair.post_id,t->pair.post_entry);
        if(s->frame!=TNF_OK)return FALSE;
    } else {
        s->content=tnr_read_hidden(&t->reader,&t->proof,&t->natural);
        if(s->content!=TTE_OK)return FALSE;
    }
    return tnp_normal_current(t,s->call);
}
static inline BOOL tnp_pure_read(TnpPureRead *s) {
    const TteOps *ops=s->call->ops;
    unsigned site=ttd_site(s->arm?TTD_ARM:TTD_HIDDEN);
    BOOL valid=ops->read_once_boundary?
        ops->read_once_boundary(ops->opaque,TTE_READ_ACTOR,tnp_pure_read_sample,s):
        tnp_pure_read_sample(s);
    ttd_site(site);return valid;
}
typedef struct TnpSyncRead {TnpTxn *transaction;TnfResult result;} TnpSyncRead;
static inline BOOL tnp_sync_read_sample(void *opaque) {
    TnpSyncRead *s=opaque;
    s->result=tnf_sync_append_with_diagnostic(&s->transaction->observer,&s->transaction->sync_diagnostic);
    return s->result==TNF_OK;
}
static inline TnfResult tnp_sync_read(TnpTxn *t,const TtTransportStepCall *call) {
    TnpSyncRead sample={t,TNF_IDENTITY};unsigned site=ttd_site(TTD_SYNC);
    BOOL valid=call->ops->read_once_boundary?
        call->ops->read_once_boundary(call->ops->opaque,TTE_READ_ACTOR,tnp_sync_read_sample,&sample):
        tnp_sync_read_sample(&sample);
    ttd_site(site);
    /* Qualification disarms/increments only our observation epoch; it does
     * not Remove/Add. Those game operations happen after this scope ends. */
    if(!valid && sample.result==TNF_OK) {
        sample.result=TNF_SEMANTIC_CHANGED;
        t->sync_diagnostic.result=sample.result;
    }
    return sample.result;
}
static inline void tnp_record_failure(TnpTxn *t) {
    if(!t->failure_recorded) {
        t->failure_phase=t->phase;t->failure_recorded=TRUE;
        for(unsigned i=0;i<2u;++i)t->failure_callback_result[i]=(uint32_t)t->observer.callback_result[i];
    }
}
typedef struct TnpWitnessSample {
    TnpTxn *transaction;const TtTransportStepCall *call;TnfResult result;
    BOOL body_passed;
} TnpWitnessSample;
static inline BOOL tnp_witness_sample(void *opaque) {
    TnpWitnessSample *s=opaque;TnpTxn *t=s->transaction;
    if(!tnp_normal_current(t,s->call))return FALSE;
    s->result=tnf_snapshot(&t->observer,&t->proof);
    s->body_passed=s->result!=TNF_OK || tnp_normal_current(t,s->call);
    return s->body_passed;
}
static inline BOOL tnp_witness_current(TnpTxn *t,const TtTransportStepCall *call,TnfResult *result) {
    TnpWitnessSample sample={t,call,TNF_IDENTITY,FALSE};
    /* Admission/final2 may fail before a snapshot or after its successful
     * provisional sample. These diagnostics must belong to this attempt. */
    InterlockedExchange(&t->observer.snapshot_stage,TNF_SNAPSHOT_NONE);
    InterlockedExchange(&t->reader.reason,TNR_REASON_NONE);
    ZeroMemory(&t->observer.snapshot_list_failure,sizeof(t->observer.snapshot_list_failure));
    unsigned site=ttd_site(TTD_SNAPSHOT);
    BOOL okay=call->ops->read_once_boundary?
        call->ops->read_once_boundary(call->ops->opaque,TTE_READ_ACTOR,tnp_witness_sample,&sample):
        tnp_witness_sample(&sample);
    ttd_site(site);
    if(!okay) {
        ZeroMemory(&t->proof,sizeof(t->proof));
        /* Both in-scope source checks succeeded. Failure of final2 is an
         * incoherent provisional read, not a proved change of source. */
        if(sample.body_passed) {
            sample.result=tnf_revoke_snapshot(&t->observer);
            *result=sample.result;return TRUE;
        }
    }
    *result=sample.result;return okay;
}
static inline BOOL tnp_final_read_sample(void *opaque) {
    TnpNormalSample *s=opaque;
    return tnp_normal_current(s->transaction,s->call) &&
        tnr_document_current(&s->transaction->reader,&s->transaction->natural);
}
static inline BOOL tnp_final_read(TnpTxn *t,const TtTransportStepCall *call) {
    TnpNormalSample sample={t,call};unsigned site=ttd_site(TTD_RUNTIME);
    BOOL valid=call->ops->read_once_boundary?
        call->ops->read_once_boundary(call->ops->opaque,TTE_READ_ACTOR,tnp_final_read_sample,&sample):
        tnp_final_read_sample(&sample);
    ttd_site(site);return valid;
}
static inline void tnp_abort(TnpTxn *t,TteResult result,TtTransportResult reason) {
    tnp_record_failure(t);
    if(!t->cleanup_started) {t->cleanup_started=TRUE;t->cleanup_tick=tnp_clock(t);}
    t->aborted=TRUE;t->result=result;t->natural_ready=FALSE;
    SecureZeroMemory(&t->natural,sizeof(t->natural));
    if(t->abort_reason==TT_TRANSPORT_PENDING)t->abort_reason=reason;
    /* Never replay Show/bind. Hide is attempted at most once, even on failure. */
    if(t->show_attempted && !t->hide_attempted)t->phase=TNP_HIDE;
    else if(t->prepared.custom)t->phase=TNP_WAIT_HIDDEN;
    else t->phase=TNP_DISARM;
}
static inline TtTransportStepResult tnp_quarantine(TnpTxn *t,const TtTransportStepCall *call) {
    tnp_record_failure(t);
    /* Own atomic state only. A fault may have interrupted a reader while its
     * lock was held; do not reset locks or free/reuse its resident buffers. */
    InterlockedExchange(&t->observer.active,0);InterlockedExchange(&t->wake_enabled,0);t->natural_ready=FALSE;
    if(t->result==TTE_OK)t->result=TTE_UNCONFIRMED;
    SecureZeroMemory(&t->natural,sizeof(t->natural));t->phase=TNP_QUARANTINE;
    if(call->document)SecureZeroMemory(call->document,sizeof(*call->document));
    if(call->engine_result)*call->engine_result=t->result;return TT_STEP_QUARANTINED;
}
static inline TtTransportStepResult tnp_finish(TnpTxn *t,const TtTransportStepCall *call) {
    InterlockedExchange(&t->wake_enabled,0);
    if(t->aborted || t->result!=TTE_OK || !t->natural_ready)
        SecureZeroMemory(call->document,sizeof(*call->document));
    else *call->document=t->natural.document;
    *call->engine_result=t->result;t->phase=TNP_DONE;return TT_STEP_FINISHED;
}
static inline BOOL tnp_prepared_same(const TnpPrepared *a,const TnpPrepared *b) {
    /* Binding may add own game_info/slot and ROOT owner cache_serial, but
     * cannot switch ROOT to typed or replace source/definition/private cache.
     * The immediately following owned/normal_current must prove that exact
     * ROOT owner slot, pool and new serial; this shape is not an ownership
     * substitute. Typed private-cache serial remains immutable here. */
    TteSource before=a->source,after=b->source;
    if(!before.actual_text && !after.actual_text && !before.owned_cache && !after.owned_cache &&
       !before.cache_depth && !after.cache_depth && after.game_mode==TTE_GAME_ROOT &&
       tte_pointer(after.game_info) && after.cache_serial)before.cache_serial=after.cache_serial;
    before.game_info=after.game_info=0;before.game_mode=after.game_mode=0;before.game_slot=after.game_slot=0;
    return a->custom==b->custom && a->prefab==b->prefab && a->cache_key==b->cache_key &&
        !memcmp(&before,&after,sizeof(before)) && !memcmp(&a->extra,&b->extra,sizeof(a->extra));
}
static inline BOOL tnp_waitable(TnfResult result) {
    return result==TNF_WAIT || result==TNF_BUSY || result==TNF_FRAME ||
        result==TNF_CANVAS || result==TNF_PENDING || result==TNF_NOT_VISIBLE ||
        result==TNF_GRAPH_CHANGED || result==TNF_SEMANTIC_CHANGED;
}
static inline BOOL tnp_registration_waiting(TnpTxn *t) {
    if(!t->ops.registration_waiting)return FALSE;
    if(t->registration_polls!=UINT32_MAX)++t->registration_polls;
    if(!t->ops.registration_waiting(t->ops.opaque,&t->prepared,&t->pair))return FALSE;
    if(t->registration_skipped!=UINT32_MAX)++t->registration_skipped;
    return TRUE;
}
static inline TtTransportStepResult tnp_advance(TnpTxn *t,const TtTransportStepCall *call) {
    if(!t->started) {
        t->started=TRUE;t->serial=call->request->serial;t->hwnd_thread=call->request->thread;
        t->request_source=call->request->source;
    }
    if(!t->serial || t->serial!=call->request->serial || t->hwnd_thread!=call->request->thread ||
       memcmp(&t->request_source,&call->request->source,sizeof(t->request_source))) {
        t->result=TTE_STALE;return tnp_quarantine(t,call);
    }
    if(call->abort_reason!=TT_TRANSPORT_PENDING && !t->aborted) {
        if(t->phase==TNP_DONE) {
            /* Transport can discover a cancel after our final normal return.
             * Cleanup already settled; do not release the same owner twice. */
            tnp_record_failure(t);t->aborted=TRUE;t->result=TTE_STALE;t->abort_reason=call->abort_reason;
            t->natural_ready=FALSE;SecureZeroMemory(&t->natural,sizeof(t->natural));
        } else tnp_abort(t,TTE_STALE,call->abort_reason);
    }
    if(t->phase==TNP_QUARANTINE)return tnp_quarantine(t,call);
    if(t->phase==TNP_DONE)return tnp_finish(t,call);
    /* At most one pass through each action. WAIT phases always return; no
     * native updater, spin, sleep, automatic re-Show or deadline extension. */
    for(unsigned transitions=0;transitions<20u;++transitions) {
        tnp_trace_phase(t);
        if(tnp_cleanup_expired(t))return tnp_quarantine(t,call);
        switch(t->phase) {
        case TNP_START: {
            if(!call->ops->hwnd_thread || !call->ops->hwnd_thread(call->ops->opaque)) {
                tnp_abort(t,TTE_STALE,TT_TRANSPORT_STALE);break;
            }
            t->prepared_once=TRUE;
            TteResult r=t->ops.prepare(t->ops.opaque,call,&t->prepared,call->document);
            if(r!=TTE_OK) {
                if(t->prepared.custom) {tnp_abort(t,r,TT_TRANSPORT_PENDING);break;}
                SecureZeroMemory(call->document,sizeof(*call->document));
                t->result=r;*call->engine_result=r;t->phase=TNP_DONE;return TT_STEP_FINISHED;
            }
            if(!t->prepared.custom) {
                if(!call->document->loaded) {t->result=TTE_UNCONFIRMED;return tnp_finish(t,call);}
                t->natural.document=*call->document;t->natural_ready=TRUE;
                t->result=TTE_OK;return tnp_finish(t,call);
            }
            SecureZeroMemory(call->document,sizeof(*call->document));t->phase=TNP_WAIT_INITIAL_HIDDEN;break;
        }
        case TNP_WAIT_INITIAL_HIDDEN: {
            if(!tnp_normal_current(t,call)) {tnp_abort(t,TTE_STALE,TT_TRANSPORT_PENDING);break;}
            TnpCheck hidden=t->ops.hidden(t->ops.opaque,&t->prepared);
            if(hidden==TNP_WAIT)return TT_STEP_YIELD;
            if(hidden!=TNP_READY) {tnp_abort(t,TTE_UNCONFIRMED,TT_TRANSPORT_PENDING);break;}
            t->phase=TNP_BIND;break;
        }
        case TNP_BIND: {
            if(t->bind_attempted || !tnp_normal_current(t,call)) {tnp_abort(t,TTE_STALE,TT_TRANSPORT_PENDING);break;}
            TnpPrepared before=t->prepared;t->bind_attempted=TRUE;
            TteResult r=t->ops.bind_once(t->ops.opaque,call,&t->prepared);
            if(!tnp_prepared_same(&before,&t->prepared)) {t->result=TTE_STALE;return tnp_quarantine(t,call);}
            if(r!=TTE_OK) {tnp_abort(t,r,TT_TRANSPORT_PENDING);break;}
            if(!tnp_normal_current(t,call) || t->ops.hidden(t->ops.opaque,&t->prepared)!=TNP_READY) {
                tnp_abort(t,TTE_STALE,TT_TRANSPORT_PENDING);break;
            }
            t->origin=(TnfOrigin){t->prepared.source.source,t->prepared.source.context,t->prepared.prefab,
                t->prepared.cache_key,t->serial,t->prepared.source.generation,t->hwnd_thread};
            tnr_initialize(&t->reader,&t->read_ops,&t->prepared.source,&t->origin,t->prepared.prefab);
            tnr_set_canvas(&t->reader,t->ops.canvas_ready,t->ops.opaque);t->phase=TNP_REGISTER;break;
        }
        case TNP_REGISTER: {
            if(tnp_registration_waiting(t))return TT_STEP_YIELD;
            if(!tnp_normal_current(t,call)) {tnp_abort(t,TTE_STALE,TT_TRANSPORT_PENDING);break;}
            if(!t->register_attempted) {t->register_attempted=TRUE;t->pair_safe=FALSE;}
            TteResult failure=TTE_UNCONFIRMED;
            TnpCheck r=t->ops.register_pair(t->ops.opaque,call,&t->prepared,&t->observer,&t->pair,&failure);
            if(r==TNP_WAIT)return TT_STEP_YIELD;
            if(r!=TNP_READY) {tnp_abort(t,failure==TTE_OK?TTE_UNCONFIRMED:failure,TT_TRANSPORT_PENDING);break;}
            t->phase=TNP_ARM;break;
        }
        case TNP_ARM: {
            TnpPureRead sample={t,call,TRUE,TNF_IDENTITY,TTE_UNCONFIRMED};
            if(!tnp_pure_read(&sample)) {
                if(tnf_disarm(&t->observer)!=TNF_OK)return tnp_quarantine(t,call);
                t->armed=FALSE;ZeroMemory(&t->proof,sizeof(t->proof));
                tnp_abort(t,TTE_UNCONFIRMED,TT_TRANSPORT_PENDING);break;
            }
            t->armed=TRUE;
            t->wait_stamp_valid=FALSE;
            if(t->show_attempted) {
                if(!t->sync_attempted) {tnp_abort(t,TTE_UNCONFIRMED,TT_TRANSPORT_PENDING);break;}
                t->sync_state|=TNP_SYNC_REARMED;
                t->phase=TNP_WAIT_WITNESS;return TT_STEP_YIELD;
            }
            t->phase=TNP_SHOW;break;
        }
        case TNP_SHOW: {
            if(t->show_attempted || !tnp_normal_current(t,call)) {tnp_abort(t,TTE_STALE,TT_TRANSPORT_PENDING);break;}
            t->show_attempted=TRUE; /* ledger precedes even a faulting native call */
            TteResult r=t->ops.visibility(t->ops.opaque,&t->prepared,TRUE);
            if(r!=TTE_OK) {tnp_abort(t,r,TT_TRANSPORT_PENDING);break;}
            t->phase=TNP_WAIT_WITNESS;return TT_STEP_YIELD;
        }
        case TNP_WAIT_WITNESS: {
            TnfWaitStamp stamp={0};TnfResult hint=tnf_wait_hint(&t->observer,&stamp);
            if(hint==TNF_OK && !stamp.ready) {
                /* A completed but rejected POST is progress, not a ready
                 * document. Do not rebuild source/snapshot just to read
                 * ready0 again. Lists were freshly checked by wait_hint. */
                t->wait_stamp=stamp;t->wait_stamp_valid=TRUE;
                t->wait_result=stamp.completed?stamp.post_result:TNF_WAIT;
                t->wait_stage=TNF_SNAPSHOT_READY;
                t->wait_reader_reason=(uint32_t)InterlockedCompareExchange(&t->reader.reason,0,0);
                TnfResult post=stamp.completed?(TnfResult)stamp.post_result:TNF_WAIT;
                if(post==TNF_UNSUPPORTED || post==TNF_IDENTITY || post==TNF_THREAD || post==TNF_LIMIT) {
                    t->failure_witness_result=post;
                    t->failure_reader_reason=t->wait_reader_reason;
                    t->failure_snapshot_stage=TNF_SNAPSHOT_READY;
                    tnp_abort(t,post==TNF_IDENTITY && t->wait_reader_reason==TNR_REASON_SOURCE?
                        TTE_STALE:post==TNF_LIMIT?TTE_LIMIT:TTE_UNCONFIRMED,
                        TT_TRANSPORT_PENDING);break;
                }
                if(t->wait_skipped!=UINT32_MAX)++t->wait_skipped;
                return TT_STEP_YIELD;
            }
            if(hint==TNF_BUSY || (hint==TNF_OK && t->wait_stamp_valid &&
               !memcmp(&stamp,&t->wait_stamp,sizeof(stamp)))) {
                if(t->wait_skipped!=UINT32_MAX)++t->wait_skipped;
                return TT_STEP_YIELD;
            }
            TnfResult r=TNF_WAIT;
            BOOL current=tnp_witness_current(t,call,&r);
            if(t->wait_samples!=UINT32_MAX)++t->wait_samples;
            t->wait_result=(uint32_t)r;
            t->wait_stage=(uint32_t)InterlockedCompareExchange(&t->observer.snapshot_stage,0,0);
            t->wait_reader_reason=(uint32_t)InterlockedCompareExchange(&t->reader.reason,0,0);
            if(!current) {tnp_abort(t,TTE_STALE,TT_TRANSPORT_PENDING);break;}
            if(hint==TNF_OK) {t->wait_stamp=stamp;t->wait_stamp_valid=TRUE;}
            if(tnp_waitable(r))return TT_STEP_YIELD;
            if(r!=TNF_OK) {
                if(!t->sync_attempted && t->show_attempted && !t->hide_attempted && !t->faulted &&
                   r==TNF_LIST_CHANGED && t->observer.snapshot_stage==TNF_SNAPSHOT_LISTS_BEFORE &&
                   tnf_sync_candidate(&t->observer.snapshot_list_failure)) {
                    /* Record the sole attempt before closing the observation
                     * window or mutating its persistent native registration. */
                    t->sync_attempted=TRUE;
                    t->sync_state|=TNP_SYNC_ATTEMPTED;
                    if(tnp_sync_read(t,call)==TNF_OK) {
                        t->sync_state|=TNP_SYNC_ACCEPTED;
                        t->armed=FALSE;t->natural_ready=FALSE;
                        ZeroMemory(&t->proof,sizeof(t->proof));
                        SecureZeroMemory(&t->natural,sizeof(t->natural));
                        t->phase=TNP_SYNC_PAIR;break;
                    }
                }
                if(t->sync_state&TNP_SYNC_REARMED)t->sync_state|=TNP_SYNC_LATER_REFUSAL;
                /* Preserve the actual terminal consumer refusal before
                 * disarm. Waitable observations have their separate fields. */
                if(t->failure_witness_result==TNF_OK) {
                    t->failure_witness_result=r;
                    t->failure_reader_reason=InterlockedCompareExchange(&t->reader.reason,0,0);
                    t->failure_snapshot_stage=InterlockedCompareExchange(&t->observer.snapshot_stage,0,0);
                    memcpy(t->failure_observed_thread,t->observer.observed_thread,sizeof(t->failure_observed_thread));
                    t->failure_list_kind=t->observer.snapshot_list_failure.kind;
                    t->failure_list_reason=t->observer.snapshot_list_failure.reason;
                    t->failure_list_mask=t->observer.snapshot_list_failure.mask;
                }
                tnp_abort(t,r==TNF_IDENTITY?TTE_STALE:TTE_UNCONFIRMED,TT_TRANSPORT_PENDING);break;
            }
            t->phase=TNP_HIDE;break;
        }
        case TNP_SYNC_PAIR: {
            if(!t->sync_attempted || !t->show_attempted || t->hide_attempted || t->armed) {
                tnp_abort(t,TTE_STALE,TT_TRANSPORT_PENDING);break;
            }
            if(tnp_registration_waiting(t))return TT_STEP_YIELD;
            if(!tnp_normal_current(t,call)) {tnp_abort(t,TTE_STALE,TT_TRANSPORT_PENDING);break;}
            TteResult failure=TTE_UNCONFIRMED;
            t->sync_state|=TNP_SYNC_SEAM_STARTED;
            TnpCheck r=t->ops.register_pair(t->ops.opaque,call,&t->prepared,&t->observer,&t->pair,&failure);
            if(r==TNP_WAIT)return TT_STEP_YIELD;
            if(r!=TNP_READY) {tnp_abort(t,failure==TTE_OK?TTE_UNCONFIRMED:failure,TT_TRANSPORT_PENDING);break;}
            t->sync_state|=TNP_SYNC_SEAM_READY;
            t->phase=TNP_ARM;break;
        }
        case TNP_HIDE: {
            if(t->hide_attempted) {t->phase=TNP_WAIT_HIDDEN;break;}
            if(!tnp_cleanup_owned(t)) {t->result=TTE_STALE;return tnp_quarantine(t,call);}
            /* Normal Hide also needs focus/deadline. A failed boundary switches
             * to cleanup, which deliberately retains only ownership/thread. */
            if(!t->aborted && !tnp_normal_current(t,call)) {tnp_abort(t,TTE_STALE,TT_TRANSPORT_PENDING);break;}
            t->hide_attempted=TRUE;
            TteResult r=t->ops.visibility(t->ops.opaque,&t->prepared,FALSE);
            if(r!=TTE_OK) {t->result=r;return tnp_quarantine(t,call);}
            t->phase=TNP_WAIT_HIDDEN;return TT_STEP_YIELD;
        }
        case TNP_WAIT_HIDDEN: {
            if(!tnp_cleanup_owned(t)) {t->result=TTE_STALE;return tnp_quarantine(t,call);}
            TnpCheck hidden=t->ops.hidden(t->ops.opaque,&t->prepared);
            if(hidden==TNP_WAIT)return TT_STEP_YIELD;
            if(hidden!=TNP_READY)return tnp_quarantine(t,call);
            t->phase=t->aborted?TNP_DISARM:TNP_READ;break;
        }
        case TNP_READ: {
            TnpPureRead sample={t,call,FALSE,TNF_IDENTITY,TTE_UNCONFIRMED};
            BOOL valid=tnp_pure_read(&sample);t->result=sample.content;
            if(!valid) {
                tnp_abort(t,sample.content==TTE_OK?TTE_UNCONFIRMED:sample.content,TT_TRANSPORT_PENDING);break;
            }
            t->natural_ready=TRUE;t->phase=TNP_DISARM;break;
        }
        case TNP_DISARM: {
            TnfResult r=tnf_disarm(&t->observer);
            if(r==TNF_BUSY)return TT_STEP_YIELD;
            if(r!=TNF_OK)return tnp_quarantine(t,call);
            t->armed=FALSE;t->phase=TNP_RETIRE;break;
        }
        case TNP_RETIRE:
            if(!t->register_attempted) {t->pair_safe=TRUE;t->phase=TNP_SETTLE;break;}
            if(!tnp_cleanup_owned(t)) {t->result=TTE_STALE;return tnp_quarantine(t,call);}
            if(!t->retire_attempted) {
                t->retire_attempted=TRUE;t->ops.retire_pair(t->ops.opaque,&t->prepared,&t->pair);
            }
            t->phase=TNP_WAIT_RETIRED;break;
        case TNP_WAIT_RETIRED: {
            if(!tnp_cleanup_owned(t)) {t->result=TTE_STALE;return tnp_quarantine(t,call);}
            TnpCheck retired=t->ops.pair_retired(t->ops.opaque,&t->prepared,&t->pair);
            if(retired==TNP_WAIT)return TT_STEP_YIELD;
            if(retired!=TNP_READY)return tnp_quarantine(t,call);
            t->pair_safe=TRUE;t->phase=TNP_SETTLE;break;
        }
        case TNP_SETTLE:
            if(t->faulted)return tnp_quarantine(t,call);
            if(t->prepared.custom && (!tnp_cleanup_owned(t) ||
               t->ops.hidden(t->ops.opaque,&t->prepared)!=TNP_READY ||
               !t->ops.settle(t->ops.opaque,&t->prepared,t->result,
                   t->natural_ready?&t->natural.document:NULL)))return tnp_quarantine(t,call);
            t->settled=TRUE;
            if(!t->aborted && t->natural_ready && !tnp_final_read(t,call)) {
                tnp_abort(t,TTE_UNCONFIRMED,TT_TRANSPORT_PENDING);t->phase=TNP_DONE;
            }
            return tnp_finish(t,call);
        case TNP_DONE:return tnp_finish(t,call);
        case TNP_QUARANTINE:return tnp_quarantine(t,call);
        default:t->result=TTE_UNCONFIRMED;return tnp_quarantine(t,call);
        }
    }
    /* The bounded sequence is longer than every ordinary transaction path.
     * Exhaustion is an internal state error, not permission to repeat work. */
    t->result=TTE_UNCONFIRMED;return tnp_quarantine(t,call);
}
static inline TtTransportStepResult tnp_step(void *opaque,const TtTransportStepCall *call) {
    TnpTxn *t=opaque;
    if(!t || !call || !call->request || !call->ops || !call->document || !call->engine_result)
        return TT_STEP_QUARANTINED;
    tnp_trace_phase(t);
    if(t->phase==TNP_QUARANTINE)return tnp_quarantine(t,call);
    TtTransportStepResult result=TT_STEP_QUARANTINED;BOOL returned=FALSE;
    __try {
        __try {result=tnp_advance(t,call);returned=TRUE;}
        __finally {
            if(!returned) {
                t->faulted=TRUE;InterlockedExchange(&t->observer.active,0);
                tnp_abort(t,TTE_UNCONFIRMED,TT_TRANSPORT_FAULT);
                SecureZeroMemory(call->document,sizeof(*call->document));
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        /* Best-effort canonical Hide is still single-shot and uses no stale
         * guarded transport callbacks. Any fault/partial action quarantines
         * the resident owner/observer even if the hide later drains safely. */
        __try {
            if(t->show_attempted && !t->hide_attempted && tnp_cleanup_owned(t)) {
                t->hide_attempted=TRUE;
                (void)t->ops.visibility(t->ops.opaque,&t->prepared,FALSE);
                t->phase=TNP_WAIT_HIDDEN;result=TT_STEP_YIELD;
            } else result=tnp_quarantine(t,call);
        } __except(EXCEPTION_EXECUTE_HANDLER) {result=tnp_quarantine(t,call);}
    }
    tnp_trace_phase(t);
    InterlockedExchange64(&t->wake_serial,(LONG64)t->serial);
    InterlockedExchange(&t->wake_enabled,result==TT_STEP_YIELD?1:0);return result;
}
static inline BOOL tnp_wake(TnpTxn *t) {
    if(!t || !InterlockedCompareExchange(&t->wake_enabled,0,0))return FALSE;
    uint64_t serial=(uint64_t)InterlockedCompareExchange64(&t->wake_serial,0,0);
    return serial && InterlockedCompareExchange(&t->wake_enabled,0,0) &&
        t->ops.wake(t->ops.opaque,serial);
}
#endif
