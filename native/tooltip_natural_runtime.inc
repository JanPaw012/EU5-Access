#ifndef EU5ACCESS_TOOLTIP_NATURAL_RUNTIME
#define EU5ACCESS_TOOLTIP_NATURAL_RUNTIME
/* Resident FrontEnd/Lobby adapter. Include after TtAccess, tta_ops and transport.
 * The only UI operations are native Base preparation, own model binding,
 * FunctionList registration, and canonical tooltip Show/Hide. GUI updates
 * remain the game's ordinary updates. No mouse, OCR or candidate insertion.
 * Each request owns a temporary HWND-thread wake timer, not a helper process. */
#include "tooltip_thread_owner.inc"
#include "tooltip_lobby_thread_owner.inc"
#include "tooltip_canvas_state.inc"
#include "tooltip_owned_tree.inc"
#include "tooltip_natural_prepare.inc"
#include "tooltip_natural_nested_prepare.inc"
#include "tooltip_registration_wait.inc"

#define TTN_CONTEXT_LIMIT 4u
typedef struct TtnRuntime {
    uintptr_t context,list_owner;
    TnpTxn *transaction;
    TtnTree scratch[2];
    UINT_PTR timer;
    unsigned origin_kind; /* Pinned until this transaction has fully retired. */
    /* Monotonic resident ledger: odd=Remove issued, waiting for drain;
     * even=Add issued (or initial zero). Never reset to replay an action. */
    uint64_t maintenance;
    BOOL maintenance_add_confirmed;
    BOOL registered,quarantined;
} TtnRuntime;
typedef struct TtnCallback {uintptr_t function,opaque;} TtnCallback;
typedef uintptr_t (*TtnNativeAdd)(uintptr_t,const uint64_t *,const TtnCallback *);
typedef void (*TtnNativeRemove)(uintptr_t,uint64_t);
static TtnRuntime ttn_runtime[TTN_CONTEXT_LIMIT];
/* This pointer is touched only by the HWND step, including native_ready.
 * It is never retained by a registered callback or used by the worker. */
static TtnRuntime *ttn_actor_runtime;
static volatile LONG ttn_native_disabled;
static BOOL ttn_route_known(unsigned kind) {
    return kind==TTA_MENU || kind==TTA_SETTINGS || kind==TTA_MAP;
}
static BOOL ttn_route_owner(const TtoOps *ops,const TtoTarget *target,unsigned kind) {
    /* No fallback between sessions: each route has a separate exact graph.
     * Both actor operations and own-panel HWND reads use this same choice. */
    if(kind==TTA_MAP) {TltoProof proof={0};return tlto_sample(ops,target,&proof)==TLTO_OK;}
    if(kind==TTA_MENU || kind==TTA_SETTINGS) {TtoProof proof={0};return tto_sample(ops,target,&proof)==TTO_OK;}
    return FALSE;
}
static int ttn_read(void *opaque,uintptr_t at,void *out,size_t size) {
    (void)opaque;return read_exact(at,out,size);
}
static int ttn_read_ids(void *opaque,uintptr_t at,unsigned count,uint64_t *out) {
    (void)opaque;return rds_read_u64_stride(at,0x48u,count,out);
}
static uint32_t ttn_thread(void *opaque) {(void)opaque;return GetCurrentThreadId();}
static uintptr_t ttn_teb(void *opaque) {(void)opaque;return (uintptr_t)NtCurrentTeb();}
static int ttn_frontend(void *opaque,const TtoTarget *target) {
    TtnRuntime *r=opaque;TnpTxn *t=r->transaction;uintptr_t context=0;
    /* Cleanup deliberately omits focus, pause and the ordinary deadline.
     * The selected witness still pins the live application and session route. */
    return tt_access.exact_verified && !InterlockedCompareExchange(&ttn_native_disabled,0,0) &&
        target->context==r->context && t->request_source.context==r->context &&
        read_exact(t->request_source.source+0xE0,&context,8) && context==r->context;
}
static BOOL ttn_thread_owned(void *opaque,const TnpPrepared *prepared,BOOL idle) {
    TtnRuntime *r=opaque;
    TtoTarget target={(uintptr_t)GetModuleHandleW(NULL),r->context,tt_access.thread};
    TtoOps ops={ttn_read,ttn_thread,ttn_teb,ttn_frontend,r};unsigned char updating=8;
    return (!prepared || prepared->source.context==r->context) &&
        GetCurrentThreadId()==tt_access.thread &&
        GetWindowThreadProcessId(tt_access.window,NULL)==tt_access.thread &&
        ttn_route_owner(&ops,&target,r->origin_kind) &&
        read_exact(r->context+0x168,&updating,1) && (!idle || !(updating&8u));
}
static BOOL ttn_owner(void *opaque,const TnpPrepared *prepared) {
    return ttn_thread_owned(opaque,prepared,TRUE);
}
/* Frame callbacks run with context168 bit8 ON. Ownership of the exact cache
 * is separate from idle actor authority; Tnf captures the reciprocal graph.
 * No shared cleanup scratch or native method is used by this adapter. */
static BOOL ttn_frame_owned(void *opaque,const TnpPrepared *p) {
    TtnRuntime *r=opaque;uintptr_t definition=0,repeat=0;
#define TTN_FRAME_CHECK(expr,detail) do {if(!(expr)){ttd_fail(TTD_FRAME_IDENTITY,detail,0,0,0,0);return FALSE;}}while(0)
    TTN_FRAME_CHECK(p && p->custom,10u);
    TTN_FRAME_CHECK(ttn_thread_owned(r,p,FALSE),11u);
    TTN_FRAME_CHECK(tte_native_tooltips_idle(r->context),12u);
    TTN_FRAME_CHECK(tte_cache_owned(&p->source,p->prefab),13u);
    if(p->source.actual_text) {
        TTN_FRAME_CHECK(p->source.owned_cache==p->cache_key,19u);
        TTN_FRAME_CHECK(tte_cache_owned(&p->source,p->prefab),20u);
        return TRUE;
    }
    TTN_FRAME_CHECK(read_exact(p->source.source+0x1D8,&definition,8),14u);
    TTN_FRAME_CHECK(definition==p->cache_key,15u);
    TTN_FRAME_CHECK(tte_cache_owned(&p->source,p->prefab),16u);
    TTN_FRAME_CHECK(read_exact(p->source.source+0x1D8,&repeat,8),17u);
    TTN_FRAME_CHECK(repeat==definition,18u);
#undef TTN_FRAME_CHECK
    return TRUE;
}
static BOOL tta_natural_native_current(void) {
    return !ttn_actor_runtime || ttn_owner(ttn_actor_runtime,NULL);
}
static int ttn_canvas(void *opaque,uintptr_t context,uintptr_t widget,int visible) {
    TncState state={0};(void)opaque;
    return tnc_current(ttn_read,NULL,context,widget,visible,&state)==TNC_OK;
}
static BOOL ttn_owned(void *opaque,const TnpPrepared *p) {
    TtnRuntime *r=opaque;
    return p && p->custom && p->source.context==r->context &&
        ttn_owned_tree(&p->source,p->prefab,p->cache_key,r->scratch);
}
static TnpCheck ttn_hidden(void *opaque,const TnpPrepared *p) {
    TtnRuntime *r=opaque;uint32_t flags=0;
    if(!ttn_owned(r,p))return TNP_REFUSED;
    for(unsigned i=0;i<r->scratch[0].count;++i) {
        uintptr_t widget=r->scratch[0].visited[i];
        if(!read_exact(widget+0xD8,&flags,4))return TNP_REFUSED;
        if(!(flags&8u) || (!i && !(flags&0x10u)) ||
           !ttn_canvas(NULL,r->context,widget,0))return TNP_WAIT;
    }
    return TNP_READY;
}
static BOOL ttn_normal_sample(TtnRuntime *r,const TnpPrepared *p) {
    if(p->source.actual_text) {
        TnpNestedLedger *ledger=tnp_nested_state(p);
        if(!ledger || !tnp_nested_cache_current(p) ||
           !tnp_nested_boundary(&tt_transport_state.request.ops,ledger))return FALSE;
    }
    return r->transaction->serial==tt_transport_state.request.serial &&
        tt_transport_guard(&tt_transport_state) &&
        tta_source_current(&tt_access,&p->source) &&
        ttn_owner(r,p) && ttn_owned(r,p) &&
        tt_transport_guard(&tt_transport_state);
}
typedef struct TtnNormalRead {TtnRuntime *runtime;const TnpPrepared *prepared;} TtnNormalRead;
static BOOL ttn_normal_read(void *opaque) {
    TtnNormalRead *sample=opaque;return ttn_normal_sample(sample->runtime,sample->prepared);
}
static BOOL ttn_normal(TtnRuntime *r,const TnpPrepared *p) {
    TtnNormalRead sample={r,p};TteOps *ops=&r->transaction->read_ops;
    unsigned site=ttd_site(TTD_RUNTIME);
    BOOL result=ops->read_once_boundary?ops->read_once_boundary(ops->opaque,TTE_READ_ACTOR,ttn_normal_read,&sample):
        ttn_normal_read(&sample);
    ttd_site(site);return result;
}
static TteResult ttn_visibility(void *opaque,const TnpPrepared *p,BOOL show) {
    TtnRuntime *r=opaque;TteGameBinding binding={0};
    if(!ttn_owner(r,p) || !ttn_owned(r,p))return TTE_STALE;
    if(show && (!ttn_normal(r,p) ||
       (p->source.game_info && !tte_game_binding_sample(&p->source,p->prefab,&binding))))return TTE_STALE;
    /* Canonical native operation, with ordinary layout/visibility callbacks.
     * No manual geometry/no-op exceptions or forced third argument. */
    if(!ttn_owner(r,p) || !ttn_owned(r,p) ||
       (show && !tt_transport_guard(&tt_transport_state)))return TTE_STALE;
    ((TteNativeVisibility)((uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_VISIBILITY))(p->prefab,show?1:0,0);
    return ttn_owner(r,p) && ttn_owned(r,p)?TTE_OK:TTE_STALE;
}
static TteResult ttn_prepare(void *opaque,const TtTransportStepCall *call,TnpPrepared *p,TteDocument *plain) {
    TtnRuntime *r=opaque;
    if(!ttn_owner(r,NULL))return TTE_UNCONFIRMED;
    if(call->request->kind==TT_TRANSPORT_NESTED)
        return tnp_nested_prepare_hwnd(call->ops,&call->request->source,
            call->request->actual_text,call->request->raw_header,p,plain);
    return tnp_root_prepare_hwnd(call->ops,&call->request->source,p,plain);
}
static TteResult ttn_bind(void *opaque,const TtTransportStepCall *call,TnpPrepared *p) {
    TtnRuntime *r=opaque;TteSource bound={0};
    if(!ttn_normal(r,p) || ttn_hidden(r,p)!=TNP_READY)return TTE_STALE;
    if(p->source.actual_text)return tnp_nested_bind_once_hwnd(call->ops,p);
    TteResult result=tte_root_game_prepare(call->ops,&p->source,p->prefab,&p->extra,&bound);
    if(result==TTE_OK)p->source=bound;
    return result;
}
static BOOL ttn_list(uintptr_t list,uintptr_t *array,uint32_t *count) {
    uint32_t capacity=0,iteration[2]={1,1},pending=1;
    return read_exact(list,array,8) && read_exact(list+8,&capacity,4) &&
        read_exact(list+0xC,count,4) && *count<=TNF_LIST_LIMIT && capacity>=*count && capacity<=TNF_LIST_LIMIT &&
        (!*count || (tte_pointer(*array) && *array<=UINTPTR_MAX-(uintptr_t)*count*0x48u)) &&
        read_exact(list+0x18,iteration,8) && !iteration[0] && !iteration[1] &&
        read_exact(list+0x30,&pending,4) && !pending;
}
static BOOL ttn_entry(uintptr_t list,uint64_t id,uintptr_t *entry,BOOL *last) {
    uintptr_t array=0,repeat_array=0;uint32_t count=0,repeat_count=0;unsigned matches=0;
    *entry=0;*last=FALSE;if(!ttn_list(list,&array,&count))return FALSE;
    /* Known FunctionList IDs only, once per request; no memory or payload scan. */
    for(unsigned i=0;i<count;++i) {uint64_t candidate=0;
        if(!read_exact(array+(uintptr_t)i*0x48u,&candidate,8))return FALSE;
        if(candidate==id) {++matches;*entry=array+(uintptr_t)i*0x48u;*last=i+1u==count;}
    }
    return matches<=1u && ttn_list(list,&repeat_array,&repeat_count) && array==repeat_array && count==repeat_count;
}
static BOOL ttn_callback_current(uintptr_t entry,uint64_t id,unsigned kind,
                                 const TnfObserver *observer,const TnfRoute *route) {
    uint64_t actual=0;uintptr_t functor=0,vt=0,invoke=0,function=0,opaque=0;
    return read_exact(entry,&actual,8) && actual==id &&
        read_exact(entry+0x40,&functor,8) && tte_pointer(functor) &&
        read_exact(functor,&vt,8) && vt==route->wrapper_vtable &&
        read_exact(vt+0x10,&invoke,8) && invoke==route->invoke &&
        read_exact(functor+8,&function,8) && function==tnf_function(kind) &&
        read_exact(functor+0x10,&opaque,8) && opaque==(uintptr_t)&observer->callback[kind];
}
static BOOL ttn_registration_waiting(void *opaque,const TnpPrepared *p,const TnpPair *pair) {
    TtnRuntime *r=opaque;
    if(!r || !p || !pair || !r->registered || r->quarantined || !(r->maintenance&1u) ||
       r->maintenance_add_confirmed || !r->transaction || r->transaction->observer.active ||
       r->transaction->serial!=tt_transport_state.request.serial ||
       r->context!=p->source.context || r->context!=tt_transport_state.request.source.context ||
       pair->pre_id!=(uint64_t)(uintptr_t)&r->transaction->observer.callback[0] ||
       pair->post_id!=(uint64_t)(uintptr_t)&r->transaction->observer.callback[1] ||
       GetCurrentThreadId()!=tt_access.thread || !tt_transport_guard(&tt_transport_state))return FALSE;
    TtrWaitTarget target={p->source.source,r->context,r->list_owner,pair->post_entry,
        pair->post_id,pair->route,&r->transaction->observer.callback[1]};
    return ttr_pending_remove(&target) && !r->transaction->observer.active &&
        tt_transport_guard(&tt_transport_state);
}
static BOOL ttn_registration_idle(TtnRuntime *r,uintptr_t owner) {
    uintptr_t current=0,array=0;uint32_t count=0;
    return read_exact(r->context+0x430,&current,8) && current==owner &&
        ttn_list(owner,&array,&count) && ttn_list(owner+0x48,&array,&count);
}
static TnpCheck ttn_registration_partial(TtnRuntime *r,TteResult *failure) {
    /* A returned-but-unconfirmed Add is not a reusable registration. Keep
     * every payload resident and take the existing fault/poison cleanup. */
    r->quarantined=TRUE;r->transaction->faulted=TRUE;*failure=TTE_UNCONFIRMED;return TNP_REFUSED;
}
static TnpCheck ttn_register(void *opaque,const TtTransportStepCall *call,const TnpPrepared *p,
                            TnfObserver *observer,TnpPair *pair,TteResult *failure) {
    TtnRuntime *r=opaque;uintptr_t owner=0;BOOL last[2]={FALSE,FALSE};
    *failure=TTE_UNCONFIRMED;
    if(!ttn_normal(r,p) || !read_exact(r->context+0x430,&owner,8) || !tte_pointer(owner)) {
        *failure=TTE_STALE;return TNP_REFUSED;
    }
    if(r->registered) {
        if(owner!=r->list_owner || observer->active)return TNP_REFUSED;
        if(r->maintenance&1u) {
            uint32_t pending=0,iteration[2]={1,1};
            if(!read_exact(owner+0x30,&pending,4) || pending>TNF_LIST_LIMIT ||
               !read_exact(owner+0x18,iteration,8) || iteration[0] || iteration[1])return TNP_REFUSED;
            if(pending)return TNP_WAIT; /* Canonical dispatcher drains deferred Remove. */
            if(!ttn_entry(owner,pair->pre_id,&pair->pre_entry,&last[0]) || pair->pre_entry ||
               !ttn_entry(owner+0x48,pair->post_id,&pair->post_entry,&last[1]) || !pair->post_entry ||
               !ttn_callback_current(pair->post_entry,pair->post_id,1,observer,&pair->route) ||
               r->maintenance==UINT64_MAX || !tte_native_ready(call->ops,&p->source) ||
               !ttn_normal(r,p) || !ttn_registration_idle(r,owner))return TNP_REFUSED;
            TtnCallback callback={tnf_function(0),(uintptr_t)&observer->callback[0]};
            ++r->maintenance;r->maintenance_add_confirmed=FALSE; /* Before Add, including fault. */
            uintptr_t added=((TtnNativeAdd)((uintptr_t)GetModuleHandleW(NULL)+0x3297FE0u))
                (owner,&pair->pre_id,&callback);
            pair->pre_entry=added;
            if(!added ||
               !ttn_entry(owner,pair->pre_id,&pair->pre_entry,&last[0]) || !pair->pre_entry || !last[0] ||
               pair->pre_entry!=added || !ttn_callback_current(pair->pre_entry,pair->pre_id,0,observer,&pair->route) ||
               !ttn_entry(owner+0x48,pair->post_id,&pair->post_entry,&last[1]) || !pair->post_entry ||
               !ttn_callback_current(pair->post_entry,pair->post_id,1,observer,&pair->route))
                return ttn_registration_partial(r,failure);
            r->maintenance_add_confirmed=TRUE;
            if(!ttn_normal(r,p)) {*failure=TTE_STALE;return TNP_REFUSED;}
            return TNP_READY;
        }
        if(r->maintenance && !r->maintenance_add_confirmed)return ttn_registration_partial(r,failure);
        if(!ttn_entry(owner,pair->pre_id,&pair->pre_entry,&last[0]) ||
           !ttn_entry(owner+0x48,pair->post_id,&pair->post_entry,&last[1]) ||
           !pair->pre_entry || !pair->post_entry ||
           !ttn_callback_current(pair->pre_entry,pair->pre_id,0,observer,&pair->route) ||
           !ttn_callback_current(pair->post_entry,pair->post_id,1,observer,&pair->route))return TNP_REFUSED;
        if(!last[0]) {
            /* A new cache/visible update may append native listeners. Before ARM,
             * move our inactive pre to the tail through native Remove/drain/Add.
             * Payload and ID remain resident; this never repeats bind or Show. */
            if(r->maintenance>UINT64_MAX-2u || !tte_native_ready(call->ops,&p->source) ||
               !ttn_normal(r,p) || !ttn_registration_idle(r,owner))return TNP_REFUSED;
            ++r->maintenance;r->maintenance_add_confirmed=FALSE;
            ((TtnNativeRemove)((uintptr_t)GetModuleHandleW(NULL)+0x9A25A0u))(owner,pair->pre_id);
            if(!ttn_normal(r,p)) {*failure=TTE_STALE;return TNP_REFUSED;}
            return TNP_WAIT;
        }
        if(!ttn_normal(r,p)) {*failure=TTE_STALE;return TNP_REFUSED;}
        return TNP_READY;
    }
    pair->route=(TnfRoute){(uintptr_t)GetModuleHandleW(NULL)+0x657DF18u,
                          (uintptr_t)GetModuleHandleW(NULL)+0xE736F0u};
    pair->pre_id=(uint64_t)(uintptr_t)&observer->callback[0];
    pair->post_id=(uint64_t)(uintptr_t)&observer->callback[1];
    uintptr_t occupied=0;
    if(!ttn_entry(owner,pair->pre_id,&occupied,&last[0]) || occupied ||
       !ttn_entry(owner+0x48,pair->post_id,&occupied,&last[1]) || occupied)return TNP_REFUSED;
    r->list_owner=owner;r->registered=TRUE; /* Own payload stays resident even on partial Add/fault. */
    for(unsigned i=0;i<2u;++i) {
        uintptr_t current=0,array=0;uint32_t count=0;
        if(!read_exact(r->context+0x430,&current,8) || current!=owner ||
           !ttn_list(owner+(i?0x48u:0u),&array,&count) ||
           !tte_native_ready(call->ops,&p->source) || !ttn_normal(r,p) ||
           !ttn_registration_idle(r,owner)) {
            if(i)return ttn_registration_partial(r,failure);
            *failure=TTE_STALE;return TNP_REFUSED;
        }
        TtnCallback callback={tnf_function(i),(uintptr_t)&observer->callback[i]};
        uint64_t id=i?pair->post_id:pair->pre_id;
        uintptr_t entry=((TtnNativeAdd)((uintptr_t)GetModuleHandleW(NULL)+0x3297FE0u))
            (owner+(i?0x48u:0u),&id,&callback);
        if(i)pair->post_entry=entry;else pair->pre_entry=entry;
        uintptr_t confirmed=0;BOOL is_last=FALSE;
        if(!entry || !ttn_entry(owner+(i?0x48u:0u),id,&confirmed,&is_last) || confirmed!=entry ||
           !ttn_callback_current(entry,id,i,observer,&pair->route))return ttn_registration_partial(r,failure);
    }
    if(!ttn_normal(r,p)) {*failure=TTE_STALE;return TNP_REFUSED;}
    return TNP_READY;
}
static void ttn_retire(void *opaque,const TnpPrepared *p,const TnpPair *pair) {
    (void)opaque;(void)p;(void)pair;
    /* A permanent inactive pair avoids deferred-remove/reuse ambiguity.
     * The exact observer, payloads, module and context lease stay resident. */
}
static TnpCheck ttn_retired(void *opaque,const TnpPrepared *p,const TnpPair *pair) {
    TtnRuntime *r=opaque;(void)p;(void)pair;
    return !InterlockedCompareExchange(&r->transaction->observer.active,0,0)?TNP_READY:TNP_WAIT;
}
static BOOL ttn_settle(void *opaque,const TnpPrepared *p,TteResult result,const TteDocument *document) {
    TtnRuntime *r=opaque;(void)result;(void)document;
    if(!ttn_owner(r,p) || !ttn_owned(r,p) || ttn_hidden(r,p)!=TNP_READY || r->transaction->faulted)return FALSE;
    if(p->source.actual_text)return tnp_nested_settle(p,result,document);
    if(!p->source.game_info)return !r->transaction->bind_attempted;
    TteCachePool *pool=tte_root_owner_state(&p->source,p->prefab);TteGameBinding binding={0};uintptr_t owned=0;
    if(!pool || !pool->quarantined || !tte_game_owner_record(pool,p->prefab,&owned) ||
       owned!=p->source.game_info || !tte_game_binding_sample(&p->source,p->prefab,&binding) ||
       !tte_extra_binding_current(p->source.source,&p->extra))return FALSE;
    pool->quarantined=FALSE;return TRUE;
}
static BOOL ttn_wake(void *opaque,uint64_t serial) {
    (void)opaque;
    /* The provider and transport share one resident serial while busy. */
    AcquireSRWLockShared(&tt_transport_lock);
    BOOL current=serial && tt_transport_state.request.serial==serial &&
        tt_transport_state.phase!=TT_TRANSPORT_IDLE && tt_transport_state.phase!=TT_TRANSPORT_DONE;
    ReleaseSRWLockShared(&tt_transport_lock);return current && tt_transport_wake();
}
static void CALLBACK ttn_timer(HWND window,UINT message,UINT_PTR id,DWORD tick) {
    (void)window;(void)message;(void)tick;
    for(unsigned i=0;i<TTN_CONTEXT_LIMIT;++i)
        if(ttn_runtime[i].timer==id && ttn_runtime[i].transaction) {
            (void)tnp_wake(ttn_runtime[i].transaction);return;
        }
}
static TtTransportStepResult ttn_step(void *opaque,const TtTransportStepCall *call) {
    TtnRuntime *r=opaque;TnpTxn *t=r->transaction;
    if(!r->timer) {
        if(GetCurrentThreadId()!=call->request->thread ||
           !(r->timer=SetTimer(NULL,0,50,ttn_timer))) {
            t->result=TTE_UNCONFIRMED;r->quarantined=TRUE;return tnp_quarantine(t,call);
        }
    }
    TtTransportStepResult outcome=TT_STEP_QUARANTINED;
    ttn_actor_runtime=r;
    __try {outcome=tnp_step(t,call);}
    __finally {ttn_actor_runtime=NULL;}
    if(t->faulted) {
        InterlockedExchange(&ttn_native_disabled,1);InterlockedExchange(&tt_transport_disabled,1);
        InterlockedExchange(&tte_refresh_poisoned,1);
    }
    if(outcome!=TT_STEP_YIELD) {
        UINT_PTR timer=r->timer;r->timer=0;if(timer)KillTimer(NULL,timer);
        if(outcome==TT_STEP_QUARANTINED)r->quarantined=TRUE;
    }
    return outcome;
}
static TtnRuntime *ttn_acquire(uintptr_t context,unsigned origin_kind) {
    if(!ttn_route_known(origin_kind) || !tte_pointer(context) ||
       InterlockedCompareExchange(&ttn_native_disabled,0,0))return NULL;
    TtnRuntime *r=NULL;
    for(unsigned i=0;i<TTN_CONTEXT_LIMIT;++i)if(ttn_runtime[i].context==context) {r=&ttn_runtime[i];break;}
    if(!r)for(unsigned i=0;i<TTN_CONTEXT_LIMIT;++i)if(!ttn_runtime[i].context) {r=&ttn_runtime[i];break;}
    if(!r || r->quarantined)return NULL;
    if(!r->transaction) {
        r->transaction=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(TnpTxn));
        if(!r->transaction)return NULL;r->context=context;
        TnpOps ops={0};ops.prepare=ttn_prepare;ops.bind_once=ttn_bind;ops.owned=ttn_owned;
        ops.owner_thread=ttn_owner;ops.frame_owned=ttn_frame_owned;
        ops.hidden=ttn_hidden;ops.visibility=ttn_visibility;
        ops.register_pair=ttn_register;ops.retire_pair=ttn_retire;ops.pair_retired=ttn_retired;
        ops.registration_waiting=ttn_registration_waiting;
        ops.settle=ttn_settle;ops.read=ttn_read;ops.read_ids=ttn_read_ids;ops.thread_id=ttn_thread;
        ops.canvas_ready=ttn_canvas;ops.wake=ttn_wake;ops.opaque=r;
        TteOps reads=tta_ops();
        if(!tnp_initialize(r->transaction,&ops,&reads)) {r->quarantined=TRUE;return NULL;}
    }
    if(!tnp_begin(r->transaction))return NULL;
    /* Begin proves the resident observer inactive. A failed acquire cannot
     * redirect cleanup or a late callback to another session's witness. */
    r->origin_kind=origin_kind;
    /* The context can be reused across FrontEnd/Lobby routes. Begin proved
     * the resident observer inactive; never retain the first route's scope
     * adapters for subsequent requests on this same context. */
    r->transaction->read_ops=tta_ops();
    r->transaction->observer.trace=&tt_access.trace;
    /* A cancelled request may have issued Remove before its deferred drain.
     * Preserve the monotonic ledger, including an already completed Add.
     * The next explicit request may finish the inactive pair before ARM. */
    return r;
}
#endif
