/* Unit tests of the provider state machine only. Reuse the existing own-RPM
 * engine fixture types/setup, but do NOT run that harness's main/tests here.
 * Frame completion and document reading are explicitly stubbed boundaries:
 * no fixture token is evidence of an actual natural GUI update. The separate
 * natural_frame/read harnesses test those production proofs. No native game
 * method, registration, Show/Hide, hook, timer or input is executed. */
#define main tooltip_provider_engine_fixture_main
#include "tooltip_engine_selftest.c"
#undef main
#include "../native/tooltip_key_policy.h"
#include "../native/tooltip_transport.inc"
#include "../native/tooltip_natural_prepare.inc"

typedef struct ProviderFixture ProviderFixture;
static ProviderFixture *provider_active;
static TnfResult provider_arm(TnfObserver *,const TnfOrigin *,const TnfRoute *,uint64_t,uintptr_t,uint64_t,uintptr_t);
static TnfResult provider_snapshot(TnfObserver *,TnfProof *);
static TnfResult provider_wait_hint(TnfObserver *,TnfWaitStamp *);
static TnfResult provider_disarm(TnfObserver *);
static TteResult provider_read_hidden(TnrContext *,const TnfProof *,TnrDocument *);
static BOOL provider_document_current(TnrContext *,const TnrDocument *);
#define tnf_arm provider_arm
#define tnf_snapshot provider_snapshot
#define tnf_wait_hint provider_wait_hint
#define tnf_disarm provider_disarm
#define tnr_read_hidden provider_read_hidden
#define tnr_document_current provider_document_current
#include "../native/tooltip_natural_provider.inc"
#undef tnr_document_current
#undef tnr_read_hidden
#undef tnf_disarm
#undef tnf_snapshot
#undef tnf_wait_hint
#undef tnf_arm

struct ProviderFixture {
    Fixture memory;
    TnpTxn txn;
    TteSource source;
    TteOps ops;
    TtTransportRequest request;
    TteDocument output;
    TteResult engine_result,prepare_result,bind_result,register_result;
    TnpCheck retired;
    DWORD now;
    unsigned prepares,binds,registers,arms,shows,hides,reads,currents,disarms,retires,settles,wakes,errors;
    BOOL hidden_pending,witness,plain,show_fault,hide_fault,hide_pending,root_serial,read_failure;
    BOOL frame_refused,snapshot_real,hint_real;
    BOOL sync_case,sync_drained,sync_add_fault;
    uint64_t maintenance;
    unsigned sync_removes,sync_adds;
    unsigned frame_owned_calls;
    unsigned source_calls,snapshot_calls,once_calls,once_samples,once_depth;
    unsigned once_proofs,once_hits;
    BOOL once_has_source;
    unsigned snapshot_reader_reason;
    BOOL once_final_fail;
    unsigned boundary_calls,boundary_depth,boundary_sources,boundary_outside_sources;
    BOOL boundary_tracking,boundary_refused,boundary_final_fail,boundary_last_sample;
    unsigned register_pending;
    uint64_t owner_serial;
    unsigned char record[0x38],entry[2][0x48],wrapper[24],route[24],list_owner[0x90];
    unsigned char sync_entries[3][0x48],sync_post_entries[3][0x48],sync_functor[2][24],sync_foreign[24],saved_pre[0x48];
};
static unsigned provider_checks,provider_failures;
#define PCHECK(x) do{++provider_checks;if(!(x)){++provider_failures;printf("FAIL provider line=%u\n",(unsigned)__LINE__);}}while(0)

static BOOL provider_source(void *opaque,const TteSource *source) {
    ProviderFixture *f=opaque;uintptr_t vt=0,context=0,definition=0;
    ++f->source_calls;
    if(f->once_depth) {
        if(f->once_has_source)++f->once_hits;
        else {++f->once_proofs;f->once_has_source=TRUE;}
    }
    if(f->boundary_tracking) {
        if(f->boundary_depth)++f->boundary_sources;else ++f->boundary_outside_sources;
    }
    return f->memory.fresh && source && source->source==f->source.source &&
        source->context==f->source.context && source->generation==f->source.generation &&
        read_exact(source->source,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA &&
        read_exact(source->source+0xE0,&context,8) && context==source->context &&
        read_exact(source->source+0x1D8,&definition,8) && definition==(uintptr_t)f->memory.definition;
}
/* Declared pure-scope seam: no game action or natural completion is faked.
 * A final-pass refusal must suppress a successful provisional sample. */
static BOOL provider_boundary(void *opaque,TteReadBoundarySample sample,void *sample_opaque) {
    ProviderFixture *f=opaque;++f->boundary_calls;
    if(f->boundary_depth || !sample){++f->errors;return FALSE;}
    if(f->boundary_refused)return FALSE;
    ++f->boundary_depth;
    __try {f->boundary_last_sample=sample(sample_opaque) && sample(sample_opaque);}
    __finally {--f->boundary_depth;}
    return f->boundary_last_sample && !f->boundary_final_fail;
}
static BOOL provider_once(void *opaque,unsigned phase,TteReadBoundarySample sample,void *sample_opaque) {
    ProviderFixture *f=opaque;++f->once_calls;
    if(!sample || phase!=TTE_READ_ACTOR){++f->errors;return FALSE;}
    if(!f->once_depth)f->once_has_source=FALSE;
    ++f->once_depth;++f->once_samples;
    BOOL result=FALSE;
    __try {result=sample(sample_opaque);}
    __finally {--f->once_depth;}
    return result && !f->once_final_fail;
}
static BOOL provider_hwnd(void *opaque) {return ((ProviderFixture *)opaque)->memory.hwnd;}
static BOOL provider_bound(void *opaque,const TteSource *source,uintptr_t prefab) {
    ProviderFixture *f=opaque;
    return provider_source(f,source) && prefab==(uintptr_t)f->memory.root && tte_root_prefab_bound(source,prefab);
}
static BOOL provider_cache_identity(void *opaque,const TnpPrepared *prepared) {
    ProviderFixture *f=opaque;
    if(!f->memory.bound || prepared->source.source!=f->source.source ||
       prepared->source.context!=f->source.context || prepared->prefab!=(uintptr_t)f->memory.root ||
       !tnp_root_cache_current(prepared))return FALSE;
    /* Own native-owner adapter seam. The actual pool/model producer is tested
     * by root factory fixtures, not claimed to execute in this unit test. */
    return prepared->source.game_mode!=TTE_GAME_ROOT ||
        (prepared->source.game_info==(uintptr_t)f->record && prepared->source.game_slot==3u &&
         prepared->source.cache_serial==f->owner_serial);
}
static BOOL provider_owned(void *opaque,const TnpPrepared *prepared) {
    ProviderFixture *f=opaque;unsigned char updating=8;
    return read_exact(f->source.context+0x168,&updating,1) && !(updating&8u) &&
        provider_cache_identity(f,prepared);
}
static BOOL provider_frame_owned(void *opaque,const TnpPrepared *prepared) {
    ProviderFixture *f=opaque;++f->frame_owned_calls;
    return !f->frame_refused && provider_cache_identity(f,prepared);
}
static BOOL provider_thread(void *opaque,const TnpPrepared *prepared) {
    ProviderFixture *f=opaque;
    return f->memory.hwnd && prepared->source.context==f->source.context;
}
static TnpCheck provider_hidden(void *opaque,const TnpPrepared *prepared) {
    ProviderFixture *f=opaque;uint32_t flags=0;
    if(!provider_owned(f,prepared) || !read_exact(prepared->prefab+0xD8,&flags,4))return TNP_REFUSED;
    return !f->hidden_pending && (flags&0x18u)==0x18u?TNP_READY:TNP_WAIT;
}
static TteResult provider_prepare(void *opaque,const TtTransportStepCall *call,TnpPrepared *out,TteDocument *plain) {
    ProviderFixture *f=opaque;++f->prepares;ZeroMemory(out,sizeof(*out));ZeroMemory(plain,sizeof(*plain));
    if(call->request->source.source!=f->source.source)++f->errors;
    if(f->prepare_result!=TTE_OK)return f->prepare_result;
    out->source=f->source;
    if(f->plain) {plain->source=f->source;plain->loaded=TRUE;plain->length=5;wcscpy(plain->raw,L"plain");return TTE_OK;}
    out->prefab=(uintptr_t)f->memory.root;out->cache_key=(uintptr_t)f->memory.definition;out->custom=TRUE;
    return tte_extra_binding_sample(out->source.source,&out->extra)?TTE_OK:TTE_UNCONFIRMED;
}
static TteResult provider_bind(void *opaque,const TtTransportStepCall *call,TnpPrepared *out) {
    ProviderFixture *f=opaque;++f->binds;
    if(f->boundary_depth)++f->errors;
    if(!f->txn.bind_attempted || f->txn.register_attempted || provider_hidden(f,out)!=TNP_READY ||
       call->request->source.game_info)++f->errors;
    if(f->root_serial) {
        out->source.game_mode=TTE_GAME_ROOT;out->source.game_slot=3;out->source.game_info=(uintptr_t)f->record;
        out->source.cache_serial=++f->owner_serial;
    }
    return f->bind_result;
}
static TnpCheck provider_register(void *opaque,const TtTransportStepCall *call,const TnpPrepared *p,
                                  TnfObserver *observer,TnpPair *pair,TteResult *failure) {
    ProviderFixture *f=opaque;++f->registers;(void)call;
    if(f->boundary_depth)++f->errors;
    if(!f->txn.bind_attempted || !f->txn.register_attempted || observer!=&f->txn.observer ||
       (!f->txn.show_attempted && provider_hidden(f,p)!=TNP_READY) ||
       (f->txn.show_attempted && (!f->sync_case || f->txn.phase!=TNP_SYNC_PAIR ||
        !f->txn.sync_attempted || observer->active)))++f->errors;
    pair->route=(TnfRoute){(uintptr_t)f->route,(uintptr_t)f->wrapper};
    pair->pre_id=41;pair->post_id=42;
    pair->pre_entry=(uintptr_t)f->entry[0];pair->post_entry=(uintptr_t)f->entry[1];
    *failure=f->register_result;
    if(f->register_pending) {--f->register_pending;return TNP_WAIT;}
    if(f->sync_case && f->register_result==TTE_OK) {
        pair->pre_entry=(uintptr_t)f->sync_entries[0];
        pair->post_entry=(uintptr_t)f->sync_post_entries[0];
        if(f->maintenance&1u) {
            if(!f->sync_drained)return TNP_WAIT;
            ++f->maintenance;++f->sync_adds;
            if(f->sync_add_fault)RaiseException(0xE1230003u,0,0,NULL);
            memcpy(f->sync_entries[1],f->saved_pre,0x48u);u32(f->list_owner,0xC,2u);
            pair->pre_entry=(uintptr_t)f->sync_entries[1];return TNP_READY;
        }
        uint32_t pre_count=0;memcpy(&pre_count,f->list_owner+0xCu,4u);
        if(f->txn.show_attempted && !f->sync_drained && pre_count>1u) {
            ++f->maintenance;++f->sync_removes;u32(f->list_owner,0x30,1u);return TNP_WAIT;
        }
    }
    return f->register_result==TTE_OK?TNP_READY:TNP_REFUSED;
}
static TteResult provider_visibility(void *opaque,const TnpPrepared *prepared,BOOL show) {
    ProviderFixture *f=opaque;
    if(f->boundary_depth)++f->errors;
    if(!provider_owned(f,prepared) || !provider_thread(f,prepared))++f->errors;
    if(show) {
        ++f->shows;if(!f->txn.show_attempted || !f->txn.armed)++f->errors;
        u32(f->memory.root,0xD8,0x4000u);
        if(f->show_fault)RaiseException(0xE1230001u,0,0,NULL);
    } else {
        ++f->hides;if(!f->txn.hide_attempted)++f->errors;
        u32(f->memory.root,0xD8,f->hide_pending?0x4010u:0x4018u);
        f->hidden_pending=f->hide_pending;
        if(f->hide_fault)RaiseException(0xE1230002u,0,0,NULL);
    }
    return TTE_OK;
}
static void provider_retire(void *opaque,const TnpPrepared *prepared,const TnpPair *pair) {
    ProviderFixture *f=opaque;++f->retires;(void)prepared;
    if(!f->txn.retire_attempted || f->txn.observer.active || pair->pre_id!=41u)++f->errors;
}
static TnpCheck provider_retired(void *opaque,const TnpPrepared *p,const TnpPair *pair) {
    ProviderFixture *f=opaque;(void)p;(void)pair;return f->retired;
}
static BOOL provider_settle(void *opaque,const TnpPrepared *prepared,TteResult result,const TteDocument *doc) {
    ProviderFixture *f=opaque;++f->settles;
    if(f->txn.faulted || f->txn.observer.active || provider_hidden(f,prepared)!=TNP_READY ||
       (result==TTE_OK && (!doc || !doc->loaded)))++f->errors;
    return provider_owned(f,prepared) && !f->errors;
}
static int provider_read(void *opaque,uintptr_t at,void *out,size_t bytes) {
    (void)opaque;return read_exact(at,out,bytes);
}
static uint32_t provider_thread_id(void *opaque) {(void)opaque;return GetCurrentThreadId();}
static int provider_canvas(void *opaque,uintptr_t context,uintptr_t widget,int visible) {
    ProviderFixture *f=opaque;(void)visible;
    return context==f->source.context && widget==(uintptr_t)f->memory.root && !f->hidden_pending;
}
static BOOL provider_wake(void *opaque,uint64_t serial) {
    ProviderFixture *f=opaque;if(serial!=f->request.serial)++f->errors;++f->wakes;return TRUE;
}
static DWORD provider_clock(void *opaque) {return ((ProviderFixture *)opaque)->now;}
static TnfResult provider_arm(TnfObserver *o,const TnfOrigin *origin,const TnfRoute *route,
                              uint64_t pre,uintptr_t pre_entry,uint64_t post,uintptr_t post_entry) {
    ProviderFixture *f=provider_active;++f->arms;
    if(o!=&f->txn.observer || pre!=41u || post!=42u ||
       (f->txn.show_attempted && !f->txn.sync_attempted))++f->errors;
    if(f->sync_case)return tnf_arm(o,origin,route,pre,pre_entry,post,post_entry);
    o->origin=*origin;o->route=*route;o->list[0].id=pre;o->list[1].id=post;
    o->list[0].entry=pre_entry;o->list[1].entry=post_entry;InterlockedExchange(&o->active,1);return TNF_OK;
}
static TnfResult provider_snapshot(TnfObserver *o,TnfProof *proof) {
    ProviderFixture *f=provider_active;++f->snapshot_calls;
    if(f->snapshot_real)return tnf_snapshot(o,proof);
    InterlockedExchange(&f->txn.reader.reason,(LONG)f->snapshot_reader_reason);
    if(!f->witness)return TNF_WAIT;
    ZeroMemory(proof,sizeof(*proof));proof->epoch=o->window_epoch+1u;proof->frame.origin=o->origin;
    proof->frame.thread=o->origin.hwnd_thread;return TNF_OK;
}
static TnfResult provider_wait_hint(TnfObserver *o,TnfWaitStamp *stamp) {
    /* Most state-machine cases declare the scheduling boundary explicitly;
     * the wait-progress fixture below exercises the real metadata gate. */
    if(provider_active->hint_real)return tnf_wait_hint(o,stamp);
    ZeroMemory(stamp,sizeof(*stamp));return TNF_LIST_CHANGED;
}
static TnfResult provider_disarm(TnfObserver *o) {
    ++provider_active->disarms;return tnf_disarm(o);
}
static TteResult provider_read_hidden(TnrContext *reader,const TnfProof *proof,TnrDocument *out) {
    ProviderFixture *f=provider_active;++f->reads;ZeroMemory(out,sizeof(*out));
    if(reader!=&f->txn.reader || provider_hidden(f,&f->txn.prepared)!=TNP_READY)++f->errors;
    if(f->read_failure)return TTE_UNCONFIRMED;
    out->proof=*proof;out->document.source=reader->source;out->document.prefab=reader->prefab;
    out->document.loaded=TRUE;out->document.length=4;wcscpy(out->document.raw,L"unit");return TTE_OK;
}
static BOOL provider_document_current(TnrContext *reader,const TnrDocument *doc) {
    ProviderFixture *f=provider_active;++f->currents;
    return reader==&f->txn.reader && doc->document.loaded && provider_owned(f,&f->txn.prepared) &&
        provider_source(f,&reader->source);
}
static BOOL provider_setup(ProviderFixture *f) {
    ZeroMemory(f,sizeof(*f));setup(&f->memory);setup_extra(&f->memory);
    u32(f->memory.root,0xD8,0x4018u);
    ptr(f->memory.source,0,(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA);
    ptr(f->memory.source,0xE0,(uintptr_t)f->memory.context);
    f->source.source=(uintptr_t)f->memory.source;f->source.context=(uintptr_t)f->memory.context;f->source.generation=17;
    f->ops.hwnd_thread=provider_hwnd;f->ops.native_verified=provider_hwnd;
    f->ops.source_current=provider_source;f->ops.prefab_bound=provider_bound;f->ops.opaque=f;
    f->request.source=f->source;f->request.serial=19;f->request.thread=GetCurrentThreadId();
    f->engine_result=TTE_UNCONFIRMED;f->prepare_result=f->bind_result=f->register_result=TTE_OK;
    f->retired=TNP_READY;f->now=100;
    TnpOps ops={0};ops.prepare=provider_prepare;ops.bind_once=provider_bind;ops.owned=provider_owned;
    ops.frame_owned=provider_frame_owned;
    ops.owner_thread=provider_thread;ops.hidden=provider_hidden;ops.visibility=provider_visibility;
    ops.register_pair=provider_register;ops.retire_pair=provider_retire;ops.pair_retired=provider_retired;
    ops.settle=provider_settle;ops.read=provider_read;ops.thread_id=provider_thread_id;
    ops.canvas_ready=provider_canvas;ops.wake=provider_wake;ops.opaque=f;ops.clock=provider_clock;
    provider_active=f;return tnp_initialize(&f->txn,&ops,&f->ops);
}
static TtTransportStepResult provider_step(ProviderFixture *f,TtTransportResult abort) {
    TtTransportStepCall call={&f->request,&f->ops,&f->output,&f->engine_result,abort};
    return tnp_step(&f->txn,&call);
}
static BOOL provider_sync_setup(ProviderFixture *f) {
    if(!provider_setup(f))return FALSE;
    f->sync_case=f->snapshot_real=TRUE;
    /* A completed pre-Show maintenance already exists. The subsequent sync
     * must advance 2->3->4, never reset or replay its old Add. */
    f->maintenance=2u;
    ptr(f->memory.context,0x430,(uintptr_t)f->list_owner);
    ptr(f->route,0x10,(uintptr_t)f->wrapper);
    for(unsigned kind=0;kind<2u;++kind) {
        unsigned char *list=f->list_owner+(kind?0x48u:0u);
        unsigned char *entry=kind?f->sync_post_entries[0]:f->sync_entries[0];
        ptr(list,0,(uintptr_t)entry);u32(list,8,3u);u32(list,0xC,1u);
        ptr(entry,0,41u+kind);ptr(entry,0x40,(uintptr_t)f->sync_functor[kind]);
        ptr(f->sync_functor[kind],0,(uintptr_t)f->route);
        ptr(f->sync_functor[kind],8,tnf_function(kind));
        ptr(f->sync_functor[kind],0x10,(uintptr_t)&f->txn.observer.callback[kind]);
    }
    ptr(f->sync_foreign,0,(uintptr_t)f->route);
    memcpy(f->saved_pre,f->sync_entries[0],0x48u);return TRUE;
}
static void provider_sync_append(ProviderFixture *f,unsigned index) {
    ptr(f->sync_entries[index],0,900u+index);
    ptr(f->sync_entries[index],0x40,(uintptr_t)f->sync_foreign);u32(f->list_owner,0xC,index+1u);
}
static void provider_sync_append_post(ProviderFixture *f,unsigned index) {
    ptr(f->sync_post_entries[index],0,950u+index);
    ptr(f->sync_post_entries[index],0x40,(uintptr_t)f->sync_foreign);u32(f->list_owner+0x48u,0xC,index+1u);
}
static void provider_sync_drain(ProviderFixture *f) {
    /* Native removal itself is a declared adapter seam; only its resulting
     * owned metadata is synthesized. Production frame guards remain real. */
    memcpy(f->sync_entries[0],f->sync_entries[1],0x48u);
    ZeroMemory(f->sync_entries[1],0x48u);u32(f->list_owner,0xC,1u);
    u32(f->list_owner,0x30,0u);f->sync_drained=TRUE;
}
static void provider_sync_cases(ProviderFixture *f) {
    TnpSyncSnapshot diagnostic={0};
    PCHECK(provider_sync_setup(f));
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.phase==TNP_WAIT_WITNESS);
    PCHECK(!tnp_sync_diagnostic_snapshot(&f->txn,f->txn.serial,&diagnostic) && !diagnostic.state);
    provider_sync_append(f,1u);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.phase==TNP_SYNC_PAIR &&
        f->txn.sync_attempted && !f->txn.armed && !f->txn.observer.active &&
        f->maintenance==3u && f->sync_removes==1u && !f->sync_adds &&
        !f->txn.proof.epoch && !f->txn.natural_ready && !f->txn.failure_witness_result &&
        f->txn.sync_state==7u && f->txn.sync_diagnostic.result==TNF_OK && !f->txn.sync_diagnostic.clause);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->maintenance==3u &&
        f->sync_removes==1u && !f->sync_adds && f->shows==1u && f->binds==1u && !f->hides);
    provider_sync_drain(f);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.phase==TNP_WAIT_WITNESS &&
        f->txn.observer.active && f->txn.armed && f->arms==2u && f->maintenance==4u &&
        f->sync_removes==1u && f->sync_adds==1u && f->shows==1u && f->binds==1u && !f->errors &&
        f->txn.sync_state==31u);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && !f->hides && !f->reads);
    /* Completion here stays an explicit state-machine seam. The separate
     * frame fixture requires two actual new post samples after sync. */
    f->snapshot_real=FALSE;f->witness=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->hides==1u);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->engine_result==TTE_OK &&
        f->output.loaded && f->reads==1u && f->shows==1u && f->binds==1u &&
        f->sync_adds==1u && f->sync_removes==1u && !f->errors);
    PCHECK(tnp_sync_diagnostic_snapshot(&f->txn,f->txn.serial,&diagnostic) && diagnostic.state==31u &&
        diagnostic.diagnostic.result==TNF_OK && !diagnostic.diagnostic.clause);
    PCHECK(!tnp_sync_diagnostic_snapshot(&f->txn,f->txn.serial+1u,&diagnostic) && !diagnostic.state &&
        !diagnostic.diagnostic.result && !diagnostic.diagnostic.clause && !diagnostic.diagnostic.list.reason);
    PCHECK(tnp_begin(&f->txn) && !f->txn.sync_attempted && f->maintenance==4u &&
        !f->txn.sync_state && !f->txn.sync_diagnostic.result && !f->txn.sync_diagnostic.clause);

    PCHECK(provider_sync_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    provider_sync_append(f,1u);PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    provider_sync_drain(f);PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    provider_sync_append(f,2u);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->hides==1u &&
        f->txn.failure_phase==TNP_WAIT_WITNESS && f->txn.failure_witness_result==TNF_LIST_CHANGED &&
        f->txn.failure_list_kind==1u && f->txn.failure_list_reason==TNF_LIST_BASELINE &&
        f->txn.failure_list_mask==136u && f->maintenance==4u && f->sync_removes==1u && f->sync_adds==1u &&
        f->txn.sync_state==63u && f->txn.sync_diagnostic.result==TNF_OK && !f->txn.sync_diagnostic.clause);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && !f->output.loaded && !f->reads);
    PCHECK(tnp_sync_diagnostic_snapshot(&f->txn,f->txn.serial,&diagnostic) && diagnostic.state==63u &&
        f->txn.observer.last_reason==TNF_INACTIVE && f->txn.failure_list_mask==136u);

    /* PRE qualifies for an attempt, but the already-read POST baseline has
     * also changed. Keep that helper refusal separate from original PRE136. */
    PCHECK(provider_sync_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    provider_sync_append(f,1u);u32(f->list_owner+0x48u,8u,2u);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->hides==1u &&
        f->txn.sync_state==1u && f->txn.sync_diagnostic.result==TNF_LIST_CHANGED &&
        f->txn.sync_diagnostic.clause==TNF_SYNC_POST_READ && f->txn.sync_diagnostic.list.kind==2u &&
        f->txn.sync_diagnostic.list.reason==TNF_LIST_BASELINE && f->txn.sync_diagnostic.list.mask==4u &&
        f->txn.failure_witness_result==TNF_LIST_CHANGED && f->txn.failure_list_kind==1u &&
        f->txn.failure_list_reason==TNF_LIST_BASELINE && f->txn.failure_list_mask==136u &&
        !f->sync_removes && !f->sync_adds);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && !f->reads && !f->output.loaded &&
        f->txn.observer.last_reason==TNF_INACTIVE && f->txn.sync_state==1u &&
        f->txn.sync_diagnostic.clause==TNF_SYNC_POST_READ && f->txn.failure_list_mask==136u);

    for(unsigned timeout=0;timeout<2u;++timeout) {
        PCHECK(provider_sync_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
        provider_sync_append(f,1u);PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
        uint64_t serial=f->txn.serial;DWORD key=f->request.key_tick;
        TtTransportResult abort=timeout?TT_TRANSPORT_TIMEOUT:TT_TRANSPORT_CANCELLED;
        PCHECK(provider_step(f,abort)==TT_STEP_YIELD && f->hides==1u && f->maintenance==3u && !f->sync_adds);
        PCHECK(provider_step(f,abort)==TT_STEP_FINISHED && f->txn.phase==TNP_DONE &&
            f->engine_result==TTE_STALE && !f->output.loaded && f->txn.serial==serial &&
            f->request.key_tick==key && f->maintenance==3u && f->shows==1u && f->binds==1u && !f->errors);
    }
    PCHECK(provider_sync_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    provider_sync_append(f,1u);PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    provider_sync_drain(f);f->sync_add_fault=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.faulted &&
        f->maintenance==4u && f->sync_adds==1u && f->hides==1u);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_QUARANTINED &&
        !tnp_begin(&f->txn) && !f->output.loaded && f->shows==1u && f->binds==1u && f->sync_adds==1u &&
        f->txn.sync_state==7u);

    PCHECK(provider_sync_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    provider_sync_append(f,1u);ptr(f->sync_functor[0],8,tnf_function(1));
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->hides==1u &&
        f->txn.sync_attempted && f->txn.sync_state==TNP_SYNC_ATTEMPTED &&
        f->txn.sync_diagnostic.clause==TNF_SYNC_PRE_READ &&
        f->txn.sync_diagnostic.list.reason==TNF_LIST_FUNCTION &&
        !f->sync_removes && !f->sync_adds);
}
static BOOL provider_registration_waiting(void *opaque,const TnpPrepared *prepared,const TnpPair *pair) {
    ProviderFixture *f=opaque;uint32_t pending=0;(void)prepared;(void)pair;
    return f->sync_case && (f->maintenance&1u) && !f->sync_drained &&
        read_exact((uintptr_t)f->list_owner+0x30u,&pending,4) && pending==1u;
}
static void provider_registration_progress_cases(ProviderFixture *f) {
    for(unsigned variant=0;variant<4u;++variant) {
        PCHECK(provider_sync_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
        provider_sync_append(f,1u);PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD &&
            f->txn.phase==TNP_SYNC_PAIR && f->maintenance==3u);
        f->txn.ops.registration_waiting=provider_registration_waiting;
        unsigned sources=f->source_calls,snapshots=f->snapshot_calls,registers=f->registers;
        for(unsigned i=0;i<100u;++i)PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
        PCHECK(f->source_calls==sources && f->snapshot_calls==snapshots && f->registers==registers &&
            f->txn.registration_polls==100u && f->txn.registration_skipped==100u &&
            f->sync_removes==1u && !f->sync_adds && f->shows==1u && f->binds==1u && !f->hides);
        if(variant==1u || variant==2u) {
            TtTransportResult abort=variant==1u?TT_TRANSPORT_CANCELLED:TT_TRANSPORT_TIMEOUT;
            PCHECK(provider_step(f,abort)==TT_STEP_YIELD && f->hides==1u && !f->sync_adds);
            PCHECK(provider_step(f,abort)==TT_STEP_FINISHED && !f->output.loaded && !f->errors);
        } else {
            provider_sync_drain(f);if(variant==3u)f->memory.fresh=FALSE;
            PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
            if(variant==3u)PCHECK(f->txn.aborted && !f->sync_adds && f->hides==1u);
            else PCHECK(f->txn.phase==TNP_WAIT_WITNESS && f->source_calls>sources &&
                f->sync_adds==1u && f->shows==1u && f->binds==1u && f->txn.registration_skipped==100u);
        }
    }
}
static void provider_post_sync_cases(ProviderFixture *f) {
    for(unsigned both=0;both<2u;++both) {
        PCHECK(provider_sync_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
        if(both)provider_sync_append(f,1u);provider_sync_append_post(f,1u);
        PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.sync_attempted);
        if(both) {
            PCHECK(f->txn.phase==TNP_SYNC_PAIR && f->sync_removes==1u && !f->sync_adds);
            provider_sync_drain(f);PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
        }
        PCHECK(f->txn.phase==TNP_WAIT_WITNESS && f->txn.sync_state==31u &&
            f->sync_removes==both && f->sync_adds==both && f->shows==1u && f->binds==1u &&
            f->txn.observer.list[1].count==2u && f->arms==2u && !f->errors);
        provider_sync_append_post(f,2u);
        PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD &&
            f->txn.failure_witness_result==TNF_LIST_CHANGED && f->txn.failure_list_kind==2u &&
            f->txn.failure_list_mask==136u && f->txn.sync_state==63u &&
            f->sync_removes==both && f->sync_adds==both && f->hides==1u);
        PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && !f->output.loaded && !f->reads);
    }
}
static void provider_wait_progress_cases(ProviderFixture *f) {
    PCHECK(provider_sync_setup(f));f->hint_real=TRUE;f->snapshot_real=FALSE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    f->txn.observer.ready=TRUE; /* This case has a ready pair and a stub snapshot. */
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.wait_samples==1u);
    unsigned source_calls=f->source_calls,snapshot_calls=f->snapshot_calls;
    for(unsigned i=0;i<100u;++i)PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    PCHECK(f->source_calls==source_calls && f->snapshot_calls==snapshot_calls &&
        f->txn.wait_samples==1u && f->txn.wait_skipped==100u && f->shows==1u && f->binds==1u && !f->reads);
    ++f->txn.observer.dirty_sequence;f->snapshot_reader_reason=TNR_REASON_MODEL;
    ++f->txn.observer.completed_sequence;
    f->txn.observer.ready=FALSE;
    InterlockedExchange(&f->txn.reader.reason,TNR_REASON_MODEL);
    f->txn.observer.callback_result[1]=TNF_SEMANTIC_CHANGED;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.wait_samples==1u &&
        f->txn.wait_result==TNF_SEMANTIC_CHANGED && f->txn.wait_reader_reason==TNR_REASON_MODEL &&
        f->source_calls==source_calls && f->snapshot_calls==snapshot_calls);
    PCHECK(provider_step(f,TT_TRANSPORT_TIMEOUT)==TT_STEP_YIELD && f->hides==1u &&
        f->txn.failure_phase==TNP_WAIT_WITNESS &&
        f->txn.failure_callback_result[1]==TNF_SEMANTIC_CHANGED);
    PCHECK(provider_step(f,TT_TRANSPORT_TIMEOUT)==TT_STEP_FINISHED && !f->output.loaded && !f->reads &&
        f->txn.wait_reader_reason==TNR_REASON_MODEL && f->txn.failure_callback_result[1]==TNF_SEMANTIC_CHANGED);

    PCHECK(provider_sync_setup(f));f->hint_real=TRUE;f->snapshot_real=FALSE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    /* A list change must run the full proof even without another callback. */
    provider_sync_append_post(f,1u);f->snapshot_real=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.sync_state==31u &&
        !f->sync_removes && !f->sync_adds && f->shows==1u && f->binds==1u);

    PCHECK(provider_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    f->ops.read_once_boundary=provider_once;f->witness=TRUE;f->once_final_fail=TRUE;
    f->txn.wait_result=TNF_LIST_CHANGED;f->txn.wait_stage=TNF_SNAPSHOT_LISTS_BEFORE;
    f->txn.wait_reader_reason=TNR_REASON_BOOL;
    InterlockedExchange(&f->txn.observer.snapshot_stage,TNF_SNAPSHOT_LISTS_BEFORE);
    InterlockedExchange(&f->txn.reader.reason,TNR_REASON_BOOL);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->once_calls==1u &&
        f->once_samples==1u && f->snapshot_calls==1u && !f->txn.proof.epoch && !f->hides &&
        !f->txn.aborted && !f->reads && !f->errors && f->txn.wait_samples==1u &&
        !f->txn.observer.ready && !f->txn.observer.prior_valid &&
        f->txn.wait_result==TNF_SEMANTIC_CHANGED && f->txn.wait_stage==TNF_SNAPSHOT_NONE &&
        f->txn.wait_reader_reason==TNR_REASON_NONE);
    f->once_final_fail=FALSE;
    PCHECK(provider_step(f,TT_TRANSPORT_TIMEOUT)==TT_STEP_YIELD && f->hides==1u &&
        f->shows==1u && f->binds==1u);
    PCHECK(provider_step(f,TT_TRANSPORT_TIMEOUT)==TT_STEP_FINISHED && !f->output.loaded && !f->reads);
}
static void provider_normal_boundary_cases(ProviderFixture *f) {
    PCHECK(provider_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    f->boundary_tracking=TRUE;f->ops.read_boundary=provider_boundary;
    TtTransportStepCall call={&f->request,&f->ops,&f->output,&f->engine_result,TT_TRANSPORT_PENDING};
    PCHECK(tnp_normal_current(&f->txn,&call) && f->boundary_calls==1u &&
        f->boundary_sources==4u && !f->boundary_outside_sources && !f->boundary_depth);
    PCHECK(tnp_normal_current(&f->txn,&call) && f->boundary_calls==2u &&
        f->boundary_sources==8u && !f->boundary_outside_sources);
    f->ops.read_boundary=NULL;
    PCHECK(tnp_normal_current(&f->txn,&call) && f->boundary_calls==2u && f->boundary_outside_sources==2u);
    f->ops.read_boundary=provider_boundary;f->boundary_refused=TRUE;
    PCHECK(!tnp_normal_current(&f->txn,&call) && f->boundary_calls==3u && f->boundary_sources==8u);
    f->boundary_refused=FALSE;f->boundary_final_fail=TRUE;
    PCHECK(!tnp_normal_current(&f->txn,&call) && f->boundary_last_sample &&
        f->boundary_calls==4u && f->boundary_sources==12u && !f->boundary_depth);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->hides==1u && !f->reads && !f->output.loaded);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && !f->reads && !f->output.loaded &&
        f->engine_result==TTE_STALE && f->shows==1u && f->binds==1u && !f->errors);
}
static void provider_arm_read_scope_cases(ProviderFixture *f) {
    PCHECK(provider_setup(f));
    f->ops.read_once_boundary=provider_once;f->ops.read_boundary=provider_boundary;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    PCHECK(f->arms==1u && f->once_samples==1u && f->once_proofs==1u &&
        f->once_hits>=3u && !f->once_depth && !f->errors);
    f->witness=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->hides==1u);
    unsigned samples=f->once_samples,proofs=f->once_proofs;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->output.loaded);
    PCHECK(f->once_samples==samples+2u && f->once_proofs==proofs+2u &&
        f->reads==1u && f->shows==1u && f->binds==1u && !f->errors);

    PCHECK(provider_setup(f));f->ops.read_once_boundary=provider_once;f->once_final_fail=TRUE;
    (void)provider_step(f,TT_TRANSPORT_PENDING);
    PCHECK(f->arms==1u && f->txn.aborted && !f->txn.observer.active &&
        !f->txn.armed && !f->txn.natural_ready && !f->shows && !f->output.loaded);

    PCHECK(provider_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    f->witness=TRUE;PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    f->ops.read_once_boundary=provider_once;f->once_final_fail=TRUE;
    (void)provider_step(f,TT_TRANSPORT_PENDING);
    PCHECK(f->reads==1u && f->txn.aborted && !f->txn.natural_ready &&
        !f->txn.natural.document.loaded && !f->output.loaded && !f->errors);

    for(unsigned fail=0;fail<2u;++fail) {
        PCHECK(provider_sync_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
        provider_sync_append(f,1u);
        PCHECK(tnf_snapshot(&f->txn.observer,&f->txn.proof)==TNF_LIST_CHANGED);
        f->ops.read_once_boundary=provider_once;f->once_final_fail=fail!=0;
        TtTransportStepCall call={&f->request,&f->ops,&f->output,&f->engine_result,TT_TRANSPORT_PENDING};
        PCHECK(tnp_sync_read(&f->txn,&call)==(fail?TNF_SEMANTIC_CHANGED:TNF_OK));
        PCHECK(f->once_samples==1u && f->once_proofs==1u && f->once_hits==1u &&
            !f->txn.observer.active && !f->txn.observer.ready && !f->sync_removes &&
            !f->sync_adds && f->shows==1u && f->binds==1u);
    }
}
static void provider_unready_post_cases(ProviderFixture *f) {
    PCHECK(provider_sync_setup(f));f->hint_real=TRUE;f->snapshot_real=FALSE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    unsigned sources=f->source_calls,snapshots=f->snapshot_calls;
    for(unsigned i=0;i<100u;++i) {
        ++f->txn.observer.completed_sequence;
        f->txn.observer.callback_result[1]=TNF_BUSY;
        PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    }
    PCHECK(f->source_calls==sources && f->snapshot_calls==snapshots && !f->txn.wait_samples &&
        f->txn.wait_skipped==100u && f->shows==1u && f->binds==1u);
    /* A genuinely ready new frame must take a fresh source and snapshot. */
    f->txn.observer.ready=TRUE;f->txn.observer.callback_result[1]=TNF_OK;
    ++f->txn.observer.completed_sequence;f->witness=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->source_calls>sources &&
        f->snapshot_calls==snapshots+1u && f->hides==1u);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->output.loaded);
    const TnfResult fatal[]={TNF_UNSUPPORTED,TNF_IDENTITY,TNF_THREAD,TNF_LIMIT};
    for(unsigned i=0;i<sizeof(fatal)/sizeof(fatal[0]);++i) {
        PCHECK(provider_sync_setup(f));f->hint_real=TRUE;f->snapshot_real=FALSE;
        PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
        ++f->txn.observer.completed_sequence;f->txn.observer.callback_result[1]=fatal[i];
        sources=f->source_calls;snapshots=f->snapshot_calls;
        PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.aborted &&
            f->txn.failure_witness_result==fatal[i] && !f->reads && f->hides==1u);
        PCHECK(f->source_calls==sources && f->snapshot_calls==snapshots && !f->txn.wait_samples);
        PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && !f->output.loaded &&
            f->shows==1u && f->binds==1u);
    }
}
static void provider_witness_diagnostics(ProviderFixture *f) {
    PCHECK(provider_setup(f));
    PCHECK(f->txn.failure_witness_result==TNF_OK && !f->txn.failure_reader_reason &&
        f->txn.failure_snapshot_stage==TNF_SNAPSHOT_NONE && !f->txn.failure_observed_thread[0] &&
        !f->txn.failure_observed_thread[1] && f->txn.observer.snapshot_stage==TNF_SNAPSHOT_NONE &&
        !f->txn.failure_list_kind && !f->txn.failure_list_reason && !f->txn.failure_list_mask &&
        !f->txn.observer.snapshot_list_failure.reason);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.phase==TNP_WAIT_WITNESS);
    /* Exercise the REAL snapshot list guard, not a synthetic completion token.
     * The readable owned list has count1/capacity0, so it fails before capture. */
    f->snapshot_real=TRUE;ptr(f->memory.context,0x430,(uintptr_t)f->list_owner);
    u32(f->list_owner,0xC,1u);
    f->txn.observer.observed_thread[0]=f->txn.observer.observed_thread[1]=f->request.thread;
    /* A diagnostic from an earlier callback cannot be labelled as this
     * consumer attempt: the list guard fails before any semantic read. */
    InterlockedExchange(&f->txn.reader.reason,TNR_REASON_BOOL);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD &&
        f->txn.phase==TNP_WAIT_HIDDEN && f->hides==1u);
    PCHECK(f->txn.failure_phase==TNP_WAIT_WITNESS && f->txn.failure_witness_result==TNF_LIST_CHANGED &&
        f->txn.failure_snapshot_stage==TNF_SNAPSHOT_LISTS_BEFORE &&
        f->txn.failure_reader_reason==TNR_REASON_NONE &&
        f->txn.failure_observed_thread[0]==f->request.thread &&
        f->txn.failure_observed_thread[1]==f->request.thread &&
        f->txn.failure_list_kind==1u && f->txn.failure_list_reason==TNF_LIST_CAPACITY_SMALL &&
        !f->txn.failure_list_mask);
    InterlockedExchange(&f->txn.reader.reason,TNR_REASON_NONE);
    f->txn.observer.observed_thread[0]=f->txn.observer.observed_thread[1]=0;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->txn.phase==TNP_DONE &&
        f->engine_result==TTE_UNCONFIRMED && !f->output.loaded && f->txn.observer.last_reason==TNF_INACTIVE);
    PCHECK(f->txn.failure_witness_result==TNF_LIST_CHANGED &&
        f->txn.failure_snapshot_stage==TNF_SNAPSHOT_LISTS_BEFORE && f->txn.failure_reader_reason==TNR_REASON_NONE &&
        f->txn.failure_observed_thread[0]==f->request.thread &&
        f->txn.failure_observed_thread[1]==f->request.thread &&
        f->txn.failure_list_kind==1u && f->txn.failure_list_reason==TNF_LIST_CAPACITY_SMALL &&
        !f->txn.failure_list_mask && f->txn.observer.snapshot_list_failure.kind==1u &&
        f->txn.observer.snapshot_list_failure.reason==TNF_LIST_CAPACITY_SMALL);
    PCHECK(f->prepares==1u && f->binds==1u && f->registers==1u && f->shows==1u && f->hides==1u &&
        !f->reads && f->disarms==1u && f->retires==1u && f->settles==1u && !f->errors);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED &&
        f->shows==1u && f->hides==1u && f->binds==1u && f->settles==1u &&
        f->txn.failure_witness_result==TNF_LIST_CHANGED && f->txn.failure_list_reason==TNF_LIST_CAPACITY_SMALL);
    PCHECK(tnp_begin(&f->txn) && f->txn.failure_witness_result==TNF_OK && !f->txn.failure_reader_reason &&
        f->txn.failure_snapshot_stage==TNF_SNAPSHOT_NONE && !f->txn.failure_observed_thread[0] &&
        !f->txn.failure_observed_thread[1] && f->txn.observer.snapshot_stage==TNF_SNAPSHOT_NONE &&
        !f->txn.failure_list_kind && !f->txn.failure_list_reason && !f->txn.failure_list_mask &&
        !f->txn.observer.snapshot_list_failure.reason);
}

int main(void) {
    ProviderFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));
    PCHECK(f!=NULL);if(!f)return 1;
    provider_witness_diagnostics(f);
    provider_sync_cases(f);provider_registration_progress_cases(f);provider_post_sync_cases(f);provider_wait_progress_cases(f);provider_unready_post_cases(f);
    provider_normal_boundary_cases(f);
    provider_arm_read_scope_cases(f);
    PCHECK(provider_setup(f) && tnp_begin(&f->txn));
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.phase==TNP_WAIT_WITNESS);
    /* The callback seam permits active-frame metadata. Idle ownership must
     * remain closed, so this cannot silently test the same predicate twice. */
    f->memory.context[0x168]=8u;
    PCHECK(!provider_owned(f,&f->txn.prepared) &&
        tnp_frame_identity(&f->txn,&f->txn.origin) && f->frame_owned_calls==1u);
    f->frame_refused=TRUE;
    PCHECK(!tnp_frame_identity(&f->txn,&f->txn.origin) && f->frame_owned_calls==2u);
    f->frame_refused=FALSE;f->memory.context[0x168]=0;
    PCHECK(provider_owned(f,&f->txn.prepared));
    PCHECK(f->prepares==1u && f->binds==1u && f->registers==1u && f->arms==1u && f->shows==1u && !f->hides);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->shows==1u && !f->reads);
    PCHECK(f->txn.failure_witness_result==TNF_OK && !f->txn.failure_snapshot_stage);
    f->txn.observer.ops.post_notify(f->txn.observer.ops.opaque);
    PCHECK(f->wakes==1u && tnp_wake(&f->txn) && f->wakes==2u);
    f->witness=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->hides==1u && f->txn.phase==TNP_WAIT_HIDDEN);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->engine_result==TTE_OK && f->output.loaded);
    PCHECK(f->shows==1u && f->hides==1u && f->binds==1u && f->reads==1u && f->settles==1u && !f->errors);
    PCHECK(f->txn.pair_safe && !f->txn.observer.active && !tnp_wake(&f->txn));
    /* A late transport abort discards publication without double release. */
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_FINISHED && !f->output.loaded && f->settles==1u);
    TnfCallback *pre=&f->txn.observer.callback[0],*post=&f->txn.observer.callback[1];
    uintptr_t entry=f->txn.observer.list[0].entry;uint64_t id=f->txn.pair.pre_id;
    PCHECK(tnp_begin(&f->txn) && f->txn.phase==TNP_START && !f->txn.serial &&
        &f->txn.observer.callback[0]==pre && &f->txn.observer.callback[1]==post &&
        f->txn.observer.list[0].entry==entry && f->txn.pair.pre_id==id);
    ++f->request.serial;f->witness=FALSE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->shows==2u && f->registers==2u && !f->errors);

    PCHECK(provider_setup(f));
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_FINISHED && !f->prepares && !f->shows && !f->hides && !f->output.loaded);
    PCHECK(provider_setup(f));f->hidden_pending=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.phase==TNP_WAIT_INITIAL_HIDDEN && !f->binds && !f->shows);
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_YIELD && !f->hides);
    f->hidden_pending=FALSE;
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_FINISHED && !f->binds && f->settles==1u && !f->errors);

    PCHECK(provider_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    f->hide_pending=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_YIELD && f->shows==1u && f->hides==1u);
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_YIELD && f->hides==1u && !f->retires);
    f->hidden_pending=FALSE;u32(f->memory.root,0xD8,0x4018u);f->retired=TNP_WAIT;
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_YIELD && f->txn.phase==TNP_WAIT_RETIRED && f->retires==1u);
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_YIELD && f->retires==1u);
    f->retired=TNP_READY;
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_FINISHED && f->engine_result==TTE_STALE && !f->output.loaded && !f->errors);

    PCHECK(provider_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    f->hide_pending=TRUE;PCHECK(provider_step(f,TT_TRANSPORT_TIMEOUT)==TT_STEP_YIELD);
    DWORD cleanup=f->txn.cleanup_tick;f->now+=TNP_CLEANUP_MS-1u;
    PCHECK(provider_step(f,TT_TRANSPORT_TIMEOUT)==TT_STEP_YIELD && f->txn.cleanup_tick==cleanup);
    ++f->now;
    PCHECK(provider_step(f,TT_TRANSPORT_TIMEOUT)==TT_STEP_QUARANTINED && !f->txn.observer.active && !f->output.loaded &&
        f->shows==1u && f->hides==1u && !f->settles && !tnp_begin(&f->txn) && !tnp_wake(&f->txn));
    PCHECK(provider_step(f,TT_TRANSPORT_TIMEOUT)==TT_STEP_QUARANTINED && f->hides==1u);

    PCHECK(provider_setup(f));PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    f->retired=TNP_WAIT;
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_YIELD && f->txn.phase==TNP_WAIT_HIDDEN);
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_YIELD && f->txn.phase==TNP_WAIT_RETIRED);
    f->now+=TNP_CLEANUP_MS;
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_QUARANTINED && f->retires==1u &&
        f->hides==1u && !f->settles && !f->txn.observer.active && !f->output.loaded);

    PCHECK(provider_setup(f));f->root_serial=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.prepared.source.cache_serial==1u &&
        f->txn.reader.source.cache_serial==1u && !f->request.source.cache_serial && f->txn.prepared.source.game_mode==TTE_GAME_ROOT);
    PCHECK(provider_owned(f,&f->txn.prepared));++f->owner_serial;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_QUARANTINED && !f->hides && !f->output.loaded);

    PCHECK(provider_setup(f));f->bind_result=TTE_UNCONFIRMED;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->engine_result==TTE_UNCONFIRMED &&
        f->binds==1u && !f->registers && !f->shows && !f->hides && f->settles==1u && !f->errors);
    PCHECK(provider_setup(f));f->register_result=TTE_UNCONFIRMED;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->registers==1u && f->retires==1u &&
        !f->shows && !f->hides && f->settles==1u && !f->errors);
    PCHECK(provider_setup(f));f->register_pending=1u;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.phase==TNP_REGISTER &&
        f->registers==1u && f->binds==1u && !f->arms && !f->shows);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.phase==TNP_WAIT_WITNESS &&
        f->registers==2u && f->binds==1u && f->arms==1u && f->shows==1u && !f->errors);
    PCHECK(provider_setup(f));f->register_pending=1u;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.phase==TNP_REGISTER);
    PCHECK(provider_step(f,TT_TRANSPORT_CANCELLED)==TT_STEP_FINISHED && f->registers==1u &&
        f->binds==1u && !f->shows && !f->hides && f->retires==1u && f->settles==1u && !f->errors);
    PCHECK(provider_setup(f));f->prepare_result=TTE_NO_TOOLTIP;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->engine_result==TTE_NO_TOOLTIP &&
        !f->binds && !f->registers && !f->shows && !f->output.loaded);
    PCHECK(provider_setup(f));f->plain=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->engine_result==TTE_OK &&
        f->output.loaded && !wcscmp(f->output.raw,L"plain") && !f->binds && !f->registers && !f->shows);

    PCHECK(provider_setup(f));f->read_failure=TRUE;f->witness=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->hides==1u);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_FINISHED && f->engine_result==TTE_UNCONFIRMED &&
        !f->output.loaded && f->reads==1u && f->settles==1u && f->shows==1u && f->hides==1u);
    TnpPrepared before=f->txn.prepared,after=before;
    before.source.actual_text=after.source.actual_text=(uintptr_t)f->memory.text;
    before.source.owned_cache=after.source.owned_cache=(uintptr_t)f->entry;
    before.source.cache_depth=after.source.cache_depth=1u;
    before.source.cache_serial=1u;after.source.cache_serial=2u;
    PCHECK(!tnp_prepared_same(&before,&after)); /* Typed serial can never be masked as ROOT binding. */

    /* Fault is local synthetic SEH, never a fault deliberately injected into
     * the game. Once faulted, no native action/rebind/rearm is retried. */
    PCHECK(provider_setup(f));f->show_fault=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD && f->txn.faulted && f->shows==1u && f->hides==1u);
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_QUARANTINED && !f->txn.observer.active &&
        !f->output.loaded && !f->settles && !tnp_begin(&f->txn));
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_QUARANTINED && f->shows==1u && f->hides==1u && f->binds==1u);
    PCHECK(provider_setup(f));f->hide_fault=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_YIELD);f->witness=TRUE;
    PCHECK(provider_step(f,TT_TRANSPORT_PENDING)==TT_STEP_QUARANTINED && f->txn.faulted && f->hides==1u && !f->output.loaded);

    /* Never free storage which a canonical native callback might reference.
     * These tests register nothing; every frame/read boundary above is a
     * declared stub, so this own test allocation is safe to release. */
    provider_active=NULL;SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("natural_provider checks=%u failures=%u\n",provider_checks,provider_failures);
    return provider_failures?1:0;
}
