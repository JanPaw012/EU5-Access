#ifndef EU5ACCESS_TOOLTIP_NATURAL_FRAME
#define EU5ACCESS_TOOLTIP_NATURAL_FRAME
/* Read-only foundation for a natural GUI frame. No Show, Hide, expression
 * evaluator, registration or game allocator is called here. The caller owns
 * canonical registration, resident callback lifetime and the HWND source/
 * focus/deadline proof before any action or publication.
 *
 * Both callbacks are persistent native FunctionList entries. Pre must really
 * be the last entry of its current invocation, not merely last at add time.
 * Post proves return of D8/E0 full updates, not the later canvas drain.
 * Canvas and semantic adapters must be bounded and read-only. An observed
 * thread different from the HWND thread is recorded but refused before any
 * context/model read. Adapters must not read an unrecognized private TEXT.
 */
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "tooltip_trace.h"

#define TNF_NODE_LIMIT 1024u
#define TNF_CHILD_LIMIT 256u
#define TNF_PATH_CHILD_LIMIT 512u
#define TNF_DEPTH_LIMIT 32u
#define TNF_LIST_LIMIT 65536u
#define TNF_PROPERTY_LIMIT 128u

typedef enum TnfResult {
    TNF_OK,TNF_WAIT,TNF_INPUT,TNF_BUSY,TNF_INACTIVE,TNF_IDENTITY,
    TNF_THREAD,TNF_LIST_CHANGED,TNF_NOT_LAST,TNF_FRAME,TNF_STRUCTURE,
    TNF_NOT_VISIBLE,TNF_CANVAS,TNF_PENDING,TNF_RATE_SKIP,TNF_NOT_VISITED,
    TNF_GRAPH_CHANGED,TNF_SEMANTIC_CHANGED,TNF_HIDDEN_REQUIRED,
    TNF_LIMIT,TNF_UNSUPPORTED
} TnfResult;
/* Numeric consumer diagnostics only. Callback/disarm paths never overwrite
 * the last snapshot boundary; the result still comes from the same guards. */
typedef enum TnfSnapshotStage {
    TNF_SNAPSHOT_NONE,TNF_SNAPSHOT_INPUT,TNF_SNAPSHOT_LOCK,TNF_SNAPSHOT_ACTIVE,
    TNF_SNAPSHOT_THREAD,TNF_SNAPSHOT_LISTS_BEFORE,TNF_SNAPSHOT_IDENTITY_BEFORE,
    TNF_SNAPSHOT_READY,TNF_SNAPSHOT_CAPTURE,TNF_SNAPSHOT_SEMANTIC,
    TNF_SNAPSHOT_LISTS_AFTER,TNF_SNAPSHOT_FINAL,TNF_SNAPSHOT_COMPLETE
} TnfSnapshotStage;
/* Consumer-only metadata: identify the first existing list guard that failed.
 * kind is 0=none, 1=pre, 2=post. No native pointer or payload is exported. */
typedef enum TnfListReason {
    TNF_LIST_NONE,TNF_LIST_OWNER_READ,TNF_LIST_OWNER_POINTER,
    TNF_LIST_ARRAY_READ,TNF_LIST_CAPACITY_READ,TNF_LIST_COUNT_READ,
    TNF_LIST_COUNT_LIMIT,TNF_LIST_CAPACITY_SMALL,TNF_LIST_CAPACITY_LIMIT,
    TNF_LIST_COUNT_ZERO,TNF_LIST_ARRAY_POINTER,TNF_LIST_ARRAY_OVERFLOW,
    TNF_LIST_CURSOR_READ,TNF_LIST_END_READ,TNF_LIST_PENDING_READ,TNF_LIST_PENDING,
    TNF_LIST_CURSOR_RANGE,TNF_LIST_ENTRY_BELOW,TNF_LIST_ENTRY_ALIGNMENT,TNF_LIST_ENTRY_INDEX,
    TNF_LIST_OWN_ID_READ,TNF_LIST_OWN_ID,TNF_LIST_OWN_FUNCTOR_READ,
    TNF_LIST_SAMPLE_OWN_ID_READ,TNF_LIST_SAMPLE_OWN_FUNCTOR_READ,
    TNF_LIST_SAMPLE_OWN_VT_READ,TNF_LIST_SAMPLE_OWN_INVOKE_READ,
    TNF_LIST_TAIL_ID_READ,TNF_LIST_TAIL_FUNCTOR_READ,TNF_LIST_TAIL_VT_READ,TNF_LIST_TAIL_INVOKE_READ,
    TNF_LIST_ROUTE_VT_READ,TNF_LIST_ROUTE_VT,TNF_LIST_ROUTE_INVOKE_READ,TNF_LIST_ROUTE_INVOKE,
    TNF_LIST_FUNCTION_READ,TNF_LIST_FUNCTION,TNF_LIST_OPAQUE_READ,TNF_LIST_OPAQUE,
    TNF_LIST_CALLBACK_CURSOR,TNF_LIST_CALLBACK_END,TNF_LIST_PRE_NOT_LAST,
    TNF_LIST_IDLE_CURSOR,TNF_LIST_IDLE_END,
    TNF_LIST_REPEAT_ARRAY_READ,TNF_LIST_REPEAT_ARRAY,
    TNF_LIST_REPEAT_CAPACITY_READ,TNF_LIST_REPEAT_CAPACITY,
    TNF_LIST_REPEAT_COUNT_READ,TNF_LIST_REPEAT_COUNT,
    TNF_LIST_REPEAT_CURSOR_READ,TNF_LIST_REPEAT_CURSOR,
    TNF_LIST_REPEAT_END_READ,TNF_LIST_REPEAT_END,
    TNF_LIST_REPEAT_PENDING_READ,TNF_LIST_REPEAT_PENDING,TNF_LIST_BASELINE
} TnfListReason;
typedef struct TnfListFailure {uint32_t kind,reason,mask;} TnfListFailure;
/* Direct result of the single consumer sync qualification. These clauses
 * only split existing short-circuit guards; they never replace the original
 * snapshot failure or add a native read. Zero is success/not attempted. */
typedef enum TnfSyncClause {
    TNF_SYNC_NONE,TNF_SYNC_INPUT,TNF_SYNC_LOCK,TNF_SYNC_ACTIVE,
    TNF_SYNC_SNAPSHOT_STAGE,TNF_SYNC_LIST_KIND,TNF_SYNC_LIST_REASON,TNF_SYNC_LIST_MASK,
    TNF_SYNC_THREAD,TNF_SYNC_IDENTITY_BEFORE,TNF_SYNC_CONTEXT_READ_BEFORE,TNF_SYNC_CONTEXT_ACTIVE_BEFORE,
    TNF_SYNC_PRE_READ,TNF_SYNC_PRE_MASK,TNF_SYNC_OLD_PRE_LAST,TNF_SYNC_PRE_GROWTH,TNF_SYNC_PRE_POSITION,
    TNF_SYNC_POST_READ,TNF_SYNC_PRE_REPEAT_READ,TNF_SYNC_POST_REPEAT_READ,
    TNF_SYNC_PRE_REPEAT,TNF_SYNC_POST_REPEAT,TNF_SYNC_IDENTITY_AFTER,
    TNF_SYNC_CONTEXT_READ_AFTER,TNF_SYNC_CONTEXT_ACTIVE_AFTER,TNF_SYNC_EPOCH
} TnfSyncClause;
typedef struct TnfSyncDiagnostic {
    TnfResult result;uint32_t clause;TnfListFailure list;
} TnfSyncDiagnostic;
typedef struct TnfOrigin {
    uintptr_t source,context,prefab,cache_key;
    uint64_t serial,generation;
    uint32_t hwnd_thread;
} TnfOrigin;
/* These are resident digests, not diagnostics or exported payloads. Hidden
 * boundaries need only model/visibility identity; their content is not read. */
typedef struct TnfSemantic {uint64_t model,condition,content,captured,section;} TnfSemantic;
enum {TNF_READ_ACTOR=0u,TNF_READ_PRE=1u,TNF_READ_POST=2u};
typedef struct TnfOps {
    int (*read)(void *,uintptr_t,void *,size_t);
    uint32_t (*thread_id)(void *);
    int (*identity_current)(void *,const TnfOrigin *);
    int (*semantic_sample)(void *,uintptr_t,uintptr_t,int,TnfSemantic *);
    int (*canvas_ready)(void *,uintptr_t,uintptr_t,int);
    void *opaque;
    /* Optional own notification after POST has released the observer lock,
     * also while inactive. It may post a transport wake, never perform a
     * game action or treat the notification as completion. */
    void (*post_notify)(void *);
    /* Optional one-shot pure-read boundary. It must never execute sample
     * twice. Returning TRUE includes final2; state commits happen afterwards. */
    BOOL (*read_once_boundary)(void *,unsigned,BOOL (*)(void *),void *);
    /* Optional packed ID metadata for two known FunctionLists, stride48.
     * Must pin every ID and final2; no callback payload or native call. */
    int (*read_ids)(void *,uintptr_t,unsigned,uint64_t *);
} TnfOps;
typedef struct TnfVector {uintptr_t array;uint32_t capacity,count;uintptr_t allocator;} TnfVector;
typedef struct TnfNode {
    uintptr_t widget,vtable,parent,context,supply,children;
    uint32_t flags,alpha[2],capacity,count;
    unsigned depth;
    unsigned char rate;int8_t self_delay,child_delay;
    uint16_t self_frame,child_frame;
    unsigned char hidden;
    TnfVector property[4];
    TnfSemantic semantic;
} TnfNode;
typedef struct TnfFrame {
    TnfOrigin origin;
    uintptr_t update_owner,root[2];
    uint32_t thread;
    uint16_t frame;
    unsigned node_count,path_count;
    /* Path is anchor first, prefab parent last. No content of these nodes. */
    TnfNode path[TNF_DEPTH_LIMIT];
    TnfNode node[TNF_NODE_LIMIT];
} TnfFrame;
typedef struct TnfProof {uint64_t epoch;TnfFrame frame;} TnfProof;
typedef struct TnfList {
    uintptr_t list,array,entry,functor;
    uint32_t capacity,count,index;
    uint64_t id,stamp;
} TnfList;
typedef struct TnfListHead {uintptr_t list,array;uint32_t capacity,count;} TnfListHead;
typedef struct TnfWaitStamp {
    uint64_t window_epoch,completed,dirty;
    unsigned ready,pre_result,post_result;
} TnfWaitStamp;
/* Existing seams return 1/0. A typed reader may return -(result+1), so a
 * BUSY/source race cannot be confused with a permanently unsupported class.
 * Negative or malformed success is never accepted as a semantic sample. */
static inline TnfResult tnf_semantic_status(int value) {
    if(value==1)return TNF_OK;
    if(value<=-2 && value>=-((int)TNF_UNSUPPORTED+1))return (TnfResult)(-value-1);
    return TNF_UNSUPPORTED;
}
struct TnfObserver;
typedef struct TnfCallback {struct TnfObserver *owner;unsigned kind;} TnfCallback;
typedef struct TnfRoute {uintptr_t wrapper_vtable,invoke;} TnfRoute;
typedef struct TnfObserver {
    TtdTrace *trace; /* Optional numeric sink, never used to authorize observation. */
    volatile LONG lock,active,last_reason,snapshot_stage,missed_callback;
    volatile LONG64 epoch;
    uint64_t window_epoch; /* Proofs from a superseded pre/post window are invalid. */
    uint64_t completed_sequence,dirty_sequence;
    TnfResult callback_result[2];
    TnfOps ops;TnfOrigin origin;TnfRoute route;
    TnfCallback callback[2];TnfList list[2];
    TnfListHead pre_post_head;
    TnfListFailure snapshot_list_failure;
    uint32_t observed_thread[2];
    int pre_valid,prior_valid,ready;
    TnfFrame pre,post,prior,work;
} TnfObserver;
_Static_assert(sizeof(uintptr_t)==8u,"EU5 natural frame requires Win64");
_Static_assert(sizeof(TnfVector)==24u,"EU5 native vector metadata");
_Static_assert(offsetof(TnfObserver,epoch)%8u==0u,"Interlocked64 alignment");

static inline void tnf_pre_callback(void *opaque);
static inline void tnf_post_callback(void *opaque);
static inline int tnf_pointer(uintptr_t p) {return p>=0x10000u && p<=0x00007FFFFFFFFFFFULL;}
static inline int tnf_read(TnfObserver *o,uintptr_t p,void *out,size_t n) {
    return tnf_pointer(p) && p<=UINTPTR_MAX-n && o->ops.read(o->ops.opaque,p,out,n);
}
static inline void tnf_hash(uint64_t *h,const void *p,size_t n) {
    const unsigned char *b=p;for(size_t i=0;i<n;++i)*h=(*h^b[i])*1099511628211ULL;
}
static inline int tnf_origin_same(const TnfOrigin *a,const TnfOrigin *b) {
    return a->source==b->source && a->context==b->context && a->prefab==b->prefab &&
        a->cache_key==b->cache_key && a->serial==b->serial && a->generation==b->generation &&
        a->hwnd_thread==b->hwnd_thread;
}
static inline TnfResult tnf_reason(TnfObserver *o,TnfResult r) {
    InterlockedExchange(&o->last_reason,(LONG)r);return r;
}
static inline int tnf_enter(TnfObserver *o) {
    return InterlockedCompareExchange(&o->lock,1,0)==0;
}
static inline void tnf_leave(TnfObserver *o) {InterlockedExchange(&o->lock,0);}
/* A callback which cannot acquire the lock must not silently preserve an old
 * ready frame. Only this atomic mask is written without our observation lock;
 * the next owner consumes it and invalidates all partial/stable pairs. */
static inline TnfResult tnf_consume_missed(TnfObserver *o) {
    LONG missed=InterlockedExchange(&o->missed_callback,0);if(!missed)return TNF_OK;
    o->pre_valid=o->prior_valid=o->ready=0;
    for(unsigned i=0;i<2u;++i)if(missed&(1u<<i))o->callback_result[i]=TNF_BUSY;
    if(o->dirty_sequence==UINT64_MAX)return TNF_LIMIT;
    ++o->dirty_sequence;return TNF_BUSY;
}
/* A consumer's final2 rejected a provisional snapshot. Require fresh
 * natural pairs without removing callbacks, rebinding or showing again. */
static inline TnfResult tnf_revoke_snapshot(TnfObserver *o) {
    if(!tnf_enter(o)) {
        InterlockedOr(&o->missed_callback,3);return TNF_BUSY;
    }
    o->pre_valid=o->prior_valid=o->ready=0;
    TnfResult result=TNF_SEMANTIC_CHANGED;
    if(o->dirty_sequence==UINT64_MAX)result=TNF_LIMIT;
    else ++o->dirty_sequence;
    o->callback_result[1]=result;
    tnf_reason(o,result);tnf_leave(o);return result;
}
static inline BOOL tnf_read_once(TnfObserver *o,unsigned phase,BOOL (*sample)(void *),void *opaque) {
    return o->ops.read_once_boundary?
        o->ops.read_once_boundary(o->ops.opaque,phase,sample,opaque):sample(opaque);
}
static inline uintptr_t tnf_function(unsigned kind) {
    void (*fn)(void *)=kind?tnf_post_callback:tnf_pre_callback;uintptr_t p=0;
    _Static_assert(sizeof(fn)==sizeof(p),"EU5 native callback pointer ABI");
    memcpy(&p,&fn,sizeof(p));return p;
}
static inline unsigned char tnf_effective_rate(unsigned char own,unsigned char inherited) {
    return (int8_t)own<0?inherited:own;
}
static inline int tnf_due(uint16_t frame,uint16_t previous,int8_t delay) {
    return (int32_t)(uint16_t)(frame-previous)>=(int32_t)delay;
}
static inline int tnf_children_due(uint16_t frame,const TnfNode *n,unsigned char rate) {
    return rate==0xFFu || tnf_due(frame,n->child_frame,n->child_delay);
}

/* Canonical add returns our initial entry pointer. Read only our entry and the last
 * entry, not thousands of unrelated listeners. Header/own/tail mutation is
 * refused. This is not a claim to detect an in-place foreign middle-entry
 * change: the paired semantic capture and consumer resample remain required. */
static inline TnfResult tnf_list_failure(TnfListFailure *failure,unsigned kind,
                                        TnfListReason reason,uint32_t mask,TnfResult result) {
    if(failure && !failure->reason) {
        failure->kind=kind+1u;failure->reason=(uint32_t)reason;failure->mask=mask;
    }
    return result;
}
/* All eight fields below have been read and validated before BASELINE.
 * This mask never substitutes zero-initialized, unread native fields. */
static inline uint32_t tnf_list_baseline_mask(const TnfList *a,const TnfList *b) {
    return (a->list!=b->list?1u:0u)|(a->array!=b->array?2u:0u)|
        (a->capacity!=b->capacity?4u:0u)|(a->count!=b->count?8u:0u)|
        (a->index!=b->index?16u:0u)|(a->entry!=b->entry?32u:0u)|
        (a->functor!=b->functor?64u:0u)|(a->stamp!=b->stamp?128u:0u);
}
static inline TnfResult tnf_list_read_checked_mode(TnfObserver *o,unsigned kind,int in_callback,
                                             TnfList *out,TnfListFailure *failure,int compare_baseline,int sync_rebase) {
    TnfList l={0},old=o->list[kind];uintptr_t owner=0,vt=0,invoke=0,fn=0,arg=0;
    uint32_t cursor=0,end=0,pending=0;uint64_t id=0;
    uint64_t stamp=1469598103934665603ULL;
    if(!tnf_read(o,o->origin.context+0x430u,&owner,8))return tnf_list_failure(failure,kind,TNF_LIST_OWNER_READ,0,TNF_IDENTITY);
    if(!tnf_pointer(owner))return tnf_list_failure(failure,kind,TNF_LIST_OWNER_POINTER,0,TNF_IDENTITY);
    l.list=owner+(kind?0x48u:0u);l.id=old.id;
    if(!tnf_read(o,l.list,&l.array,8))return tnf_list_failure(failure,kind,TNF_LIST_ARRAY_READ,0,TNF_LIST_CHANGED);
    if(!tnf_read(o,l.list+8,&l.capacity,4))return tnf_list_failure(failure,kind,TNF_LIST_CAPACITY_READ,0,TNF_LIST_CHANGED);
    if(!tnf_read(o,l.list+0xC,&l.count,4))return tnf_list_failure(failure,kind,TNF_LIST_COUNT_READ,0,TNF_LIST_CHANGED);
    if(l.count>TNF_LIST_LIMIT)return tnf_list_failure(failure,kind,TNF_LIST_COUNT_LIMIT,0,TNF_LIST_CHANGED);
    if(l.capacity<l.count)return tnf_list_failure(failure,kind,TNF_LIST_CAPACITY_SMALL,0,TNF_LIST_CHANGED);
    if(l.capacity>TNF_LIST_LIMIT)return tnf_list_failure(failure,kind,TNF_LIST_CAPACITY_LIMIT,0,TNF_LIST_CHANGED);
    if(!l.count)return tnf_list_failure(failure,kind,TNF_LIST_COUNT_ZERO,0,TNF_LIST_CHANGED);
    if(!tnf_pointer(l.array))return tnf_list_failure(failure,kind,TNF_LIST_ARRAY_POINTER,0,TNF_LIST_CHANGED);
    if(l.array>UINTPTR_MAX-(uintptr_t)l.count*0x48u)return tnf_list_failure(failure,kind,TNF_LIST_ARRAY_OVERFLOW,0,TNF_LIST_CHANGED);
    if(!tnf_read(o,l.list+0x18,&cursor,4))return tnf_list_failure(failure,kind,TNF_LIST_CURSOR_READ,0,TNF_LIST_CHANGED);
    if(!tnf_read(o,l.list+0x1C,&end,4))return tnf_list_failure(failure,kind,TNF_LIST_END_READ,0,TNF_LIST_CHANGED);
    if(!tnf_read(o,l.list+0x30,&pending,4))return tnf_list_failure(failure,kind,TNF_LIST_PENDING_READ,0,TNF_LIST_CHANGED);
    if(pending)return tnf_list_failure(failure,kind,TNF_LIST_PENDING,0,TNF_LIST_CHANGED);
    if(in_callback) {
        if(cursor>=l.count)return tnf_list_failure(failure,kind,TNF_LIST_CURSOR_RANGE,0,TNF_LIST_CHANGED);
        l.index=cursor;l.entry=l.array+(uintptr_t)cursor*0x48u;
    } else if(sync_rebase && old.array!=l.array) {
        /* Exact FunctionList Add3297FE0 relocates entries/native inline
         * wrappers (329FAF0/85EDA0). Addresses are not lifetime tokens.
         * Qualification only: same owner/list, old logical slot and ID,
         * capacity-exhausting growth. The full route and unique ID below
         * still have to pass; this cannot accept a document or send input. */
        unsigned refusal=old.list!=l.list?1u:!old.array?2u:old.index>=old.count?3u:
            old.capacity<old.count?4u:old.entry!=old.array+(uintptr_t)old.index*0x48u?5u:
            l.count<=old.capacity?6u:l.capacity<=old.capacity?7u:0u;
        if(refusal) {
            /* Existing trace, no payload/read: PRE101..107, POST111..117.
             * Keep the list result distinct from a complete BASELINE mask. */
            ttd_fail(TTD_FRAME_LIST,100u+kind*10u+refusal,TNF_LIST_CHANGED,0,0,0);
            return tnf_list_failure(failure,kind,TNF_LIST_ENTRY_INDEX,0,TNF_LIST_CHANGED);
        }
        l.index=old.index;l.entry=l.array+(uintptr_t)l.index*0x48u;
    } else {
        if(old.entry<l.array)return tnf_list_failure(failure,kind,TNF_LIST_ENTRY_BELOW,0,TNF_LIST_CHANGED);
        if((old.entry-l.array)%0x48u)return tnf_list_failure(failure,kind,TNF_LIST_ENTRY_ALIGNMENT,0,TNF_LIST_CHANGED);
        if((old.entry-l.array)/0x48u>=l.count)return tnf_list_failure(failure,kind,TNF_LIST_ENTRY_INDEX,0,TNF_LIST_CHANGED);
        l.entry=old.entry;l.index=(uint32_t)((l.entry-l.array)/0x48u);
    }
    if(!tnf_read(o,l.entry,&id,8))return tnf_list_failure(failure,kind,TNF_LIST_OWN_ID_READ,0,TNF_LIST_CHANGED);
    if(id!=l.id)return tnf_list_failure(failure,kind,TNF_LIST_OWN_ID,0,TNF_LIST_CHANGED);
    if(!tnf_read(o,l.entry+0x40,&l.functor,8))return tnf_list_failure(failure,kind,TNF_LIST_OWN_FUNCTOR_READ,0,TNF_LIST_CHANGED);
    for(unsigned k=0;k<2u;++k) {
        uintptr_t entry=k?l.array+(uintptr_t)(l.count-1u)*0x48u:l.entry;
        uintptr_t functor=0,fvt=0,target=0;
        if(!tnf_read(o,entry,&id,8))return tnf_list_failure(failure,kind,k?TNF_LIST_TAIL_ID_READ:TNF_LIST_SAMPLE_OWN_ID_READ,0,TNF_LIST_CHANGED);
        if(!tnf_read(o,entry+0x40,&functor,8))return tnf_list_failure(failure,kind,k?TNF_LIST_TAIL_FUNCTOR_READ:TNF_LIST_SAMPLE_OWN_FUNCTOR_READ,0,TNF_LIST_CHANGED);
        if(!tnf_read(o,functor,&fvt,8))return tnf_list_failure(failure,kind,k?TNF_LIST_TAIL_VT_READ:TNF_LIST_SAMPLE_OWN_VT_READ,0,TNF_LIST_CHANGED);
        if(!tnf_read(o,fvt+0x10,&target,8))return tnf_list_failure(failure,kind,k?TNF_LIST_TAIL_INVOKE_READ:TNF_LIST_SAMPLE_OWN_INVOKE_READ,0,TNF_LIST_CHANGED);
        tnf_hash(&stamp,&id,8);tnf_hash(&stamp,&functor,8);
        tnf_hash(&stamp,&fvt,8);tnf_hash(&stamp,&target,8);
    }
    if(!tnf_read(o,l.functor,&vt,8))return tnf_list_failure(failure,kind,TNF_LIST_ROUTE_VT_READ,0,TNF_LIST_CHANGED);
    if(vt!=o->route.wrapper_vtable)return tnf_list_failure(failure,kind,TNF_LIST_ROUTE_VT,0,TNF_LIST_CHANGED);
    if(!tnf_read(o,vt+0x10,&invoke,8))return tnf_list_failure(failure,kind,TNF_LIST_ROUTE_INVOKE_READ,0,TNF_LIST_CHANGED);
    if(invoke!=o->route.invoke)return tnf_list_failure(failure,kind,TNF_LIST_ROUTE_INVOKE,0,TNF_LIST_CHANGED);
    if(!tnf_read(o,l.functor+8,&fn,8))return tnf_list_failure(failure,kind,TNF_LIST_FUNCTION_READ,0,TNF_LIST_CHANGED);
    if(fn!=tnf_function(kind))return tnf_list_failure(failure,kind,TNF_LIST_FUNCTION,0,TNF_LIST_CHANGED);
    if(!tnf_read(o,l.functor+0x10,&arg,8))return tnf_list_failure(failure,kind,TNF_LIST_OPAQUE_READ,0,TNF_LIST_CHANGED);
    if(arg!=(uintptr_t)&o->callback[kind])return tnf_list_failure(failure,kind,TNF_LIST_OPAQUE,0,TNF_LIST_CHANGED);
    if(sync_rebase) {
        unsigned matches=0;
        /* Add itself does not guarantee unique IDs. Only this one bounded
         * sync qualification scans IDs in the two known lists, no payload. */
        uint64_t ids[128];
        for(uint32_t i=0;i<l.count;) {
            unsigned count=l.count-i;if(count>128u)count=128u;
            uintptr_t at=l.array+(uintptr_t)i*0x48u;BOOL read=TRUE;
            if(o->ops.read_ids)read=o->ops.read_ids(o->ops.opaque,at,count,ids);
            else for(unsigned k=0;k<count;++k)if(!tnf_read(o,at+(uintptr_t)k*0x48u,&ids[k],8u)){read=FALSE;break;}
            if(!read){SecureZeroMemory(ids,sizeof(ids));return tnf_list_failure(failure,kind,TNF_LIST_OWN_ID_READ,0,TNF_LIST_CHANGED);}
            for(unsigned k=0;k<count;++k)if(ids[k]==l.id)++matches;
            i+=count;
        }
        SecureZeroMemory(ids,sizeof(ids));
        if(matches!=1u)return tnf_list_failure(failure,kind,TNF_LIST_OWN_ID,0,TNF_LIST_CHANGED);
    }
    tnf_hash(&stamp,&fn,8);tnf_hash(&stamp,&arg,8);l.stamp=stamp;
    if(in_callback) {
        if(cursor!=l.index)return tnf_list_failure(failure,kind,TNF_LIST_CALLBACK_CURSOR,0,TNF_LIST_CHANGED);
        if(end!=l.count)return tnf_list_failure(failure,kind,TNF_LIST_CALLBACK_END,0,TNF_LIST_CHANGED);
        if(!kind && cursor+1u!=end)return tnf_list_failure(failure,kind,TNF_LIST_PRE_NOT_LAST,0,TNF_NOT_LAST);
    } else {
        if(cursor)return tnf_list_failure(failure,kind,TNF_LIST_IDLE_CURSOR,0,TNF_LIST_CHANGED);
        if(end)return tnf_list_failure(failure,kind,TNF_LIST_IDLE_END,0,TNF_LIST_CHANGED);
    }
    {uintptr_t array=0;uint32_t capacity=0,count=0,again_cursor=0,again_end=0,again_pending=0;
        if(!tnf_read(o,l.list,&array,8))return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_ARRAY_READ,0,TNF_LIST_CHANGED);
        if(array!=l.array)return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_ARRAY,0,TNF_LIST_CHANGED);
        if(!tnf_read(o,l.list+8,&capacity,4))return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_CAPACITY_READ,0,TNF_LIST_CHANGED);
        if(capacity!=l.capacity)return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_CAPACITY,0,TNF_LIST_CHANGED);
        if(!tnf_read(o,l.list+0xC,&count,4))return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_COUNT_READ,0,TNF_LIST_CHANGED);
        if(count!=l.count)return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_COUNT,0,TNF_LIST_CHANGED);
        if(!tnf_read(o,l.list+0x18,&again_cursor,4))return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_CURSOR_READ,0,TNF_LIST_CHANGED);
        if(again_cursor!=cursor)return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_CURSOR,0,TNF_LIST_CHANGED);
        if(!tnf_read(o,l.list+0x1C,&again_end,4))return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_END_READ,0,TNF_LIST_CHANGED);
        if(again_end!=end)return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_END,0,TNF_LIST_CHANGED);
        if(!tnf_read(o,l.list+0x30,&again_pending,4))return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_PENDING_READ,0,TNF_LIST_CHANGED);
        if(again_pending)return tnf_list_failure(failure,kind,TNF_LIST_REPEAT_PENDING,0,TNF_LIST_CHANGED);
    }
    if(compare_baseline && !in_callback && old.list && (old.list!=l.list || old.array!=l.array || old.capacity!=l.capacity ||
       old.count!=l.count || old.index!=l.index || old.entry!=l.entry ||
       old.functor!=l.functor || old.stamp!=l.stamp))
        return tnf_list_failure(failure,kind,TNF_LIST_BASELINE,tnf_list_baseline_mask(&old,&l),TNF_LIST_CHANGED);
    *out=l;return TNF_OK;
}
static inline TnfResult tnf_list_read_checked(TnfObserver *o,unsigned kind,int in_callback,
                                             TnfList *out,TnfListFailure *failure,int compare_baseline) {
    return tnf_list_read_checked_mode(o,kind,in_callback,out,failure,compare_baseline,0);
}
static inline BOOL tnf_sync_candidate(const TnfListFailure *failure) {
    if(!failure || (failure->kind!=1u && failure->kind!=2u))return FALSE;
    if(failure->reason==TNF_LIST_BASELINE)return failure->mask==136u;
    /* A stale stored entry may fail before BASELINE can be computed. These
     * are candidate reasons only: fresh same-owner growth must be proved. */
    switch(failure->reason) {
    case TNF_LIST_ENTRY_BELOW:case TNF_LIST_ENTRY_ALIGNMENT:case TNF_LIST_ENTRY_INDEX:
    case TNF_LIST_OWN_ID_READ:case TNF_LIST_OWN_ID:case TNF_LIST_OWN_FUNCTOR_READ:
    case TNF_LIST_SAMPLE_OWN_ID_READ:case TNF_LIST_SAMPLE_OWN_FUNCTOR_READ:
    case TNF_LIST_SAMPLE_OWN_VT_READ:case TNF_LIST_SAMPLE_OWN_INVOKE_READ:
    case TNF_LIST_ROUTE_VT_READ:case TNF_LIST_ROUTE_VT:case TNF_LIST_ROUTE_INVOKE_READ:case TNF_LIST_ROUTE_INVOKE:
    case TNF_LIST_FUNCTION_READ:case TNF_LIST_FUNCTION:case TNF_LIST_OPAQUE_READ:case TNF_LIST_OPAQUE:return TRUE;
    default:return FALSE;
    }
}
static inline BOOL tnf_sync_growth(const TnfList *old,const TnfList *fresh,uint32_t mask) {
    if(!mask)return TRUE;
    if(old->list!=fresh->list || old->id!=fresh->id || old->index!=fresh->index ||
       fresh->count<=old->count)return FALSE;
    if(mask==136u)return old->array==fresh->array && old->capacity==fresh->capacity &&
        old->entry==fresh->entry && old->functor==fresh->functor;
    if(mask!=174u && mask!=238u)return FALSE;
    return old->array!=fresh->array && fresh->count>old->capacity && fresh->capacity>old->capacity &&
        fresh->entry==fresh->array+(uintptr_t)old->index*0x48u &&
        (old->functor==fresh->functor ||
         (old->functor==old->entry+8u && fresh->functor==fresh->entry+8u));
}
static inline TnfResult tnf_list_read_with_failure(TnfObserver *o,unsigned kind,int in_callback,
                                                  TnfList *out,TnfListFailure *failure) {
    return tnf_list_read_checked(o,kind,in_callback,out,failure,1);
}
static inline TnfResult tnf_list_read(TnfObserver *o,unsigned kind,int in_callback,TnfList *out) {
    return tnf_list_read_with_failure(o,kind,in_callback,out,NULL);
}
static inline TnfResult tnf_post_head_read(TnfObserver *o,TnfListHead *out) {
    TnfListHead h={0},repeat={0};uintptr_t owner=0;uint32_t cursor=0,end=0,pending=0;
    if(!tnf_read(o,o->origin.context+0x430,&owner,8) || !tnf_pointer(owner))return TNF_IDENTITY;
    h.list=owner+0x48u;
    if(!tnf_read(o,h.list,&h.array,8) || !tnf_read(o,h.list+8,&h.capacity,4) ||
       !tnf_read(o,h.list+0xC,&h.count,4) || !h.count || h.count>TNF_LIST_LIMIT ||
       h.capacity<h.count || h.capacity>TNF_LIST_LIMIT || !tnf_pointer(h.array) ||
       h.array>UINTPTR_MAX-(uintptr_t)h.count*0x48u ||
       !tnf_read(o,h.list+0x18,&cursor,4) || cursor || !tnf_read(o,h.list+0x1C,&end,4) || end ||
       !tnf_read(o,h.list+0x30,&pending,4) || pending)return TNF_LIST_CHANGED;
    repeat.list=h.list;
    if(!tnf_read(o,h.list,&repeat.array,8) || !tnf_read(o,h.list+8,&repeat.capacity,4) ||
       !tnf_read(o,h.list+0xC,&repeat.count,4) || memcmp(&h,&repeat,sizeof(h)))return TNF_LIST_CHANGED;
    *out=h;return TNF_OK;
}
static inline TnfResult tnf_lists_current_with_failure(TnfObserver *o,int callback_kind,TnfListFailure *failure) {
    TnfList l={0};TnfResult r=tnf_list_read_with_failure(o,0,callback_kind==0,&l,failure);
    if(r!=TNF_OK)return r;
    if(callback_kind==0) {
        o->list[0]=l;
        return tnf_post_head_read(o,&o->pre_post_head);
    }
    r=tnf_list_read_with_failure(o,1,callback_kind==1,&l,failure);if(r!=TNF_OK)return r;
    if(callback_kind==1) {
        const TnfListHead *h=&o->pre_post_head;
        if(h->list!=l.list || h->array!=l.array || h->capacity!=l.capacity || h->count!=l.count)return TNF_LIST_CHANGED;
        o->list[1]=l;
    }
    return TNF_OK;
}
static inline TnfResult tnf_lists_current(TnfObserver *o,int callback_kind) {
    return tnf_lists_current_with_failure(o,callback_kind,NULL);
}
static inline TnfResult tnf_node_read_bounded(TnfObserver *o,uintptr_t widget,uintptr_t parent,
                                             unsigned depth,unsigned child_limit,TnfNode *out) {
    TnfNode n={0};unsigned char update[8]={0};uintptr_t supply=0,children=0;
    uint32_t capacity=0,count=0;
    if(!child_limit || child_limit>TNF_PATH_CHILD_LIMIT || depth>TNF_DEPTH_LIMIT || !tnf_pointer(widget))return TNF_LIMIT;
    n.widget=widget;n.depth=depth;
    if(!tnf_read(o,widget,&n.vtable,8) || !tnf_pointer(n.vtable) ||
       !tnf_read(o,widget+0xF0,&n.parent,8) || n.parent!=parent ||
       !tnf_read(o,widget+0xE0,&n.context,8) || n.context!=o->origin.context ||
       !tnf_read(o,widget+0xE8,&n.supply,8) || (n.supply && !tnf_pointer(n.supply)) ||
       !tnf_read(o,widget+0xD8,&n.flags,4) || !tnf_read(o,widget+0x110,n.alpha,8) ||
       !tnf_read(o,widget+0xF8,&n.children,8) || !tnf_read(o,widget+0x100,&n.capacity,4) ||
       !tnf_read(o,widget+0x104,&n.count,4) || n.count>child_limit || n.capacity<n.count ||
       n.capacity>4096u || (n.count && (!tnf_pointer(n.children) ||
       n.children>UINTPTR_MAX-(uintptr_t)n.count*8u)) ||
       !tnf_read(o,widget+0x2C0,update,sizeof(update)))return TNF_STRUCTURE;
    n.rate=update[0];memcpy(&n.self_delay,update+1,1);memcpy(&n.child_delay,update+2,1);
    memcpy(&n.self_frame,update+4,2);memcpy(&n.child_frame,update+6,2);n.hidden=(n.flags&8u)!=0;
    {uint32_t pending=0;
        if(!tnf_read(o,widget+0x274,&pending,4) || pending)return TNF_PENDING;
    }
    if(n.supply) {
        uint32_t added=0,removed=0;unsigned char processing=1;
        for(unsigned i=0;i<4u;++i)if(!tnf_read(o,n.supply+(uintptr_t)i*0x18u,&n.property[i],sizeof(TnfVector)) ||
           n.property[i].count>TNF_PROPERTY_LIMIT || n.property[i].capacity<n.property[i].count ||
           n.property[i].capacity>1024u || (n.property[i].count && (!tnf_pointer(n.property[i].array) ||
           n.property[i].array>UINTPTR_MAX-(uintptr_t)n.property[i].count*0x1D8u)))return TNF_STRUCTURE;
        if(!tnf_read(o,n.supply+0x100,&processing,1) || processing ||
           !tnf_read(o,n.supply+0x6C,&added,4) || added ||
           !tnf_read(o,n.supply+0x84,&removed,4) || removed)return TNF_PENDING;
    }
    if(!tnf_read(o,widget+0xE8,&supply,8) || supply!=n.supply ||
       !tnf_read(o,widget+0xF8,&children,8) || children!=n.children ||
       !tnf_read(o,widget+0x100,&capacity,4) || capacity!=n.capacity ||
       !tnf_read(o,widget+0x104,&count,4) || count!=n.count)return TNF_STRUCTURE;
    *out=n;return TNF_OK;
}
static inline TnfResult tnf_node_read(TnfObserver *o,uintptr_t widget,uintptr_t parent,unsigned depth,TnfNode *out) {
    return tnf_node_read_bounded(o,widget,parent,depth,TNF_CHILD_LIMIT,out);
}
static inline int tnf_same_structure(const TnfNode *a,const TnfNode *b) {
    return a->widget==b->widget && a->vtable==b->vtable && a->parent==b->parent &&
        a->context==b->context && a->supply==b->supply && a->children==b->children &&
        a->capacity==b->capacity && a->count==b->count && a->depth==b->depth &&
        !memcmp(a->property,b->property,sizeof(a->property));
}
static inline int tnf_same_semantic_node(const TnfNode *a,const TnfNode *b,int after_hide,int root) {
    uint32_t mask=after_hide?(8u|(root?0x10u:0u)):0u;
    return tnf_same_structure(a,b) && ((a->flags^b->flags)&~mask)==0u &&
        !memcmp(a->alpha,b->alpha,sizeof(a->alpha)) &&
        !memcmp(&a->semantic,&b->semantic,sizeof(a->semantic));
}
static inline TnfResult tnf_walk(TnfObserver *o,TnfFrame *f,uintptr_t widget,
                                uintptr_t parent,unsigned depth,int semantic,
                                const TnfFrame *hidden_expected) {
    TnfNode n={0},repeat={0};TnfResult r=tnf_node_read(o,widget,parent,depth,&n);
    ttd_context.node=f->node_count;ttd_context.vtable=n.vtable;
    if(r!=TNF_OK)return r;
    if(f->node_count==TNF_NODE_LIMIT)return TNF_LIMIT;
    for(unsigned i=0;i<f->node_count;++i)if(f->node[i].widget==widget)return TNF_STRUCTURE;
    unsigned at=f->node_count;
    if(hidden_expected) {
        if(at>=hidden_expected->node_count || !tnf_same_structure(&n,&hidden_expected->node[at]))return TNF_GRAPH_CHANGED;
        if(!(n.flags&8u) || (!at && !(n.flags&0x10u)))return TNF_HIDDEN_REQUIRED;
        n.hidden=hidden_expected->node[at].hidden;
    } else {
        if(!at && (n.flags&0x18u))return TNF_NOT_VISIBLE;
        if(n.hidden && !(n.flags&0x10u))return TNF_NOT_VISIBLE;
    }
    if(!o->ops.canvas_ready(o->ops.opaque,o->origin.context,widget,hidden_expected?0:!n.hidden))return TNF_CANVAS;
    if(n.property[3].count){ttd_fail(TTD_FRAME_PROPERTY,3u,TNF_UNSUPPORTED,0,0,0);return TNF_UNSUPPORTED;}
    if(semantic) {
        r=tnf_semantic_status(o->ops.semantic_sample(o->ops.opaque,widget,n.vtable,n.hidden,&n.semantic));
        if(r!=TNF_OK){ttd_fail(TTD_FRAME_SEMANTIC,1u,r,0,0,0);return r;}
    }
    f->node[f->node_count++]=n;
    if(!n.hidden)for(unsigned i=0;i<n.count;++i) {
        uintptr_t child=0,again=0;
        if(!tnf_read(o,n.children+(uintptr_t)i*8u,&child,8))return TNF_STRUCTURE;
        r=tnf_walk(o,f,child,widget,depth+1u,semantic,hidden_expected);if(r!=TNF_OK)return r;
        if(!tnf_read(o,n.children+(uintptr_t)i*8u,&again,8) || child!=again)return TNF_STRUCTURE;
    }
    ttd_context.node=at;ttd_context.vtable=n.vtable;
    r=tnf_node_read(o,widget,parent,depth,&repeat);if(r!=TNF_OK)return r;
    if(!tnf_same_structure(&n,&repeat) || n.flags!=repeat.flags || n.rate!=repeat.rate ||
       n.self_delay!=repeat.self_delay || n.child_delay!=repeat.child_delay ||
       n.self_frame!=repeat.self_frame || n.child_frame!=repeat.child_frame ||
       memcmp(n.alpha,repeat.alpha,sizeof(n.alpha)))return TNF_STRUCTURE;
    if(semantic) {
        r=tnf_semantic_status(o->ops.semantic_sample(o->ops.opaque,widget,n.vtable,n.hidden,&repeat.semantic));
        if(r!=TNF_OK){ttd_fail(TTD_FRAME_REPEAT,1u,r,0,0,0);return r;}
        if(memcmp(&n.semantic,&repeat.semantic,sizeof(n.semantic))){
            ttd_fail(TTD_FRAME_REPEAT,1u,TNF_SEMANTIC_CHANGED,0,0,0);return TNF_SEMANTIC_CHANGED;
        }
    }
    return TNF_OK;
}
static inline TnfResult tnf_capture(TnfObserver *o,TnfFrame *f,int semantic,
                                   const TnfFrame *hidden_expected) {
    uintptr_t at=o->origin.prefab,parent=0,seen[TNF_DEPTH_LIMIT+1u]={0};unsigned seen_count=0;
    memset(f,0,sizeof(*f));f->origin=o->origin;f->thread=o->ops.thread_id(o->ops.opaque);
    if(!f->thread || f->thread!=o->origin.hwnd_thread)return TNF_THREAD;
#define TNF_CAPTURE_CHECK(expr,detail) do {if(!(expr)){ttd_fail(TTD_FRAME_FIELD,detail,TNF_IDENTITY,0,0,0);return TNF_IDENTITY;}}while(0)
    TNF_CAPTURE_CHECK(o->ops.identity_current(o->ops.opaque,&o->origin),1u);
    TNF_CAPTURE_CHECK(tnf_read(o,o->origin.context+0x430,&f->update_owner,8),2u);
    TNF_CAPTURE_CHECK(f->update_owner==o->list[0].list,3u);
    TNF_CAPTURE_CHECK(tnf_read(o,o->origin.context+0xD8,&f->root[0],8),4u);
    TNF_CAPTURE_CHECK(tnf_read(o,o->origin.context+0xE0,&f->root[1],8),5u);
    TNF_CAPTURE_CHECK(tnf_read(o,o->origin.context+0x4C4,&f->frame,2),6u);
    TNF_CAPTURE_CHECK(tnf_read(o,at+0xF0,&parent,8),7u);
    ttd_context.frame=f->frame;
    /* Reciprocal path to the exact root actually passed to3141ED0. */
    while(at!=f->root[0] && at!=f->root[1]) {
        TnfNode n={0};uintptr_t pp=0;unsigned matches=0;
        if(seen_count==TNF_DEPTH_LIMIT || !tnf_pointer(parent))return TNF_STRUCTURE;
        for(unsigned i=0;i<seen_count;++i)if(seen[i]==parent)return TNF_STRUCTURE;
        seen[seen_count++]=parent;
        if(!tnf_read(o,parent+0xF0,&pp,8))return TNF_STRUCTURE;
        TnfResult r=tnf_node_read_bounded(o,parent,pp,0,TNF_PATH_CHILD_LIMIT,&n);if(r!=TNF_OK)return r;
        for(unsigned i=0;i<n.count;++i) {uintptr_t child=0;
            if(!tnf_read(o,n.children+(uintptr_t)i*8u,&child,8))return TNF_STRUCTURE;
            if(child==at)++matches;
        }
        if(matches!=1u || (n.flags&8u) || !o->ops.canvas_ready(o->ops.opaque,o->origin.context,parent,1))return TNF_NOT_VISIBLE;
        f->path[f->path_count++]=n;at=parent;parent=pp;
    }
    for(unsigned i=0;i<f->path_count/2u;++i) {
        TnfNode n=f->path[i];f->path[i]=f->path[f->path_count-1u-i];f->path[f->path_count-1u-i]=n;
    }
    if(!tnf_read(o,o->origin.prefab+0xF0,&parent,8))return TNF_STRUCTURE;
    TnfResult r=tnf_walk(o,f,o->origin.prefab,parent,0,semantic,hidden_expected);
    if(r!=TNF_OK)return r;
    for(unsigned i=0;i<f->path_count;++i) {
        const TnfNode *n=&f->path[i];TnfNode repeat={0};unsigned matches=0;
        r=tnf_node_read_bounded(o,n->widget,n->parent,n->depth,TNF_PATH_CHILD_LIMIT,&repeat);if(r!=TNF_OK)return r;
        if(!tnf_same_structure(n,&repeat) || n->flags!=repeat.flags || n->rate!=repeat.rate ||
           n->self_delay!=repeat.self_delay || n->child_delay!=repeat.child_delay ||
           n->self_frame!=repeat.self_frame || n->child_frame!=repeat.child_frame ||
           memcmp(n->alpha,repeat.alpha,sizeof(n->alpha)))return TNF_STRUCTURE;
        uintptr_t child=i+1u<f->path_count?f->path[i+1u].widget:o->origin.prefab;
        for(unsigned j=0;j<repeat.count;++j) {uintptr_t p=0;
            if(!tnf_read(o,repeat.children+(uintptr_t)j*8u,&p,8))return TNF_STRUCTURE;
            if(p==child)++matches;
        }
        if(matches!=1u || !o->ops.canvas_ready(o->ops.opaque,o->origin.context,n->widget,1))return TNF_STRUCTURE;
    }
    uint16_t frame=0;uintptr_t owner=0,roots[2]={0};
    TNF_CAPTURE_CHECK(tnf_read(o,o->origin.context+0x4C4,&frame,2),8u);
    TNF_CAPTURE_CHECK(frame==f->frame,9u);
    TNF_CAPTURE_CHECK(tnf_read(o,o->origin.context+0x430,&owner,8),10u);
    TNF_CAPTURE_CHECK(owner==f->update_owner,11u);
    TNF_CAPTURE_CHECK(tnf_read(o,o->origin.context+0xD8,&roots[0],8),12u);
    TNF_CAPTURE_CHECK(roots[0]==f->root[0],13u);
    TNF_CAPTURE_CHECK(tnf_read(o,o->origin.context+0xE0,&roots[1],8),14u);
    TNF_CAPTURE_CHECK(roots[1]==f->root[1],15u);
    TNF_CAPTURE_CHECK(o->ops.thread_id(o->ops.opaque)==f->thread,16u);
    TNF_CAPTURE_CHECK(o->ops.identity_current(o->ops.opaque,&o->origin),17u);
#undef TNF_CAPTURE_CHECK
    return TNF_OK;
}
static inline TnfResult tnf_pair_node(const TnfNode *pre,const TnfNode *post,uint16_t frame,
                                     unsigned char inherited,int own_required,int children_required,
                                     unsigned char *effective) {
    if(!tnf_same_structure(pre,post) || pre->hidden!=post->hidden || pre->rate!=post->rate)return TNF_GRAPH_CHANGED;
    unsigned char rate=tnf_effective_rate(pre->rate,inherited);*effective=rate;
    if(own_required && pre->supply) {
        unsigned count=pre->property[0].count+pre->property[1].count+(!pre->hidden?pre->property[2].count:0u);
        if(pre->rate==0xFEu) {if(count){ttd_fail(TTD_FRAME_PROPERTY,4u,TNF_UNSUPPORTED,0,0,0);return TNF_UNSUPPORTED;}}
        else {
            if(rate && !tnf_due(frame,pre->self_frame,pre->self_delay))return TNF_RATE_SKIP;
            if(rate && post->self_frame!=frame)return TNF_NOT_VISITED;
        }
    }
    if(children_required) {
        if(!tnf_children_due(frame,pre,rate))return TNF_RATE_SKIP;
        if(rate!=0xFFu && post->child_frame!=frame)return TNF_NOT_VISITED;
    }
    return TNF_OK;
}
static inline TnfResult tnf_pair(const TnfFrame *pre,const TnfFrame *post) {
    if(pre->thread!=post->thread)return TNF_THREAD;
    if(pre->frame!=post->frame)return TNF_FRAME;
    if(!tnf_origin_same(&pre->origin,&post->origin) || pre->update_owner!=post->update_owner ||
       memcmp(pre->root,post->root,sizeof(pre->root)))return TNF_IDENTITY;
    if(pre->path_count!=post->path_count || pre->node_count!=post->node_count)return TNF_GRAPH_CHANGED;
    unsigned char inherited=0,effective=0;TnfResult r;
    /* FullExpressionEntry clamps a negative root rate to0 before recursion. */
    if(pre->path_count && (int8_t)pre->path[0].rate>=0)inherited=pre->path[0].rate;
    else if(!pre->path_count && (int8_t)pre->node[0].rate>=0)inherited=pre->node[0].rate;
    for(unsigned i=0;i<pre->path_count;++i) {
        r=tnf_pair_node(&pre->path[i],&post->path[i],pre->frame,inherited,0,1,&effective);
        if(r!=TNF_OK)return r;inherited=effective;
    }
    unsigned char rate[TNF_DEPTH_LIMIT+1u]={0};rate[0]=inherited;
    for(unsigned i=0;i<pre->node_count;++i) {
        const TnfNode *n=&pre->node[i];
        ttd_context.node=i;ttd_context.vtable=n->vtable;
        if(n->depth>TNF_DEPTH_LIMIT)return TNF_LIMIT;
        r=tnf_pair_node(n,&post->node[i],pre->frame,rate[n->depth],1,!n->hidden && n->count,&effective);
        if(r!=TNF_OK)return r;
        if(n->depth<TNF_DEPTH_LIMIT)rate[n->depth+1u]=effective;
    }
    return TNF_OK;
}
static inline int tnf_same_frame_semantics(const TnfFrame *a,const TnfFrame *b,int after_hide) {
    if(!tnf_origin_same(&a->origin,&b->origin) || a->update_owner!=b->update_owner ||
       memcmp(a->root,b->root,sizeof(a->root)) || a->path_count!=b->path_count || a->node_count!=b->node_count)return 0;
    for(unsigned i=0;i<a->path_count;++i)if(!tnf_same_semantic_node(&a->path[i],&b->path[i],0,0))return 0;
    for(unsigned i=0;i<a->node_count;++i)if(!tnf_same_semantic_node(&a->node[i],&b->node[i],after_hide,i==0u))return 0;
    return 1;
}

/* Initialize once while no native entry points to this object yet. Both
 * callback payloads must then remain resident even after disarm/remove. */
static inline void tnf_initialize(TnfObserver *o,const TnfOps *ops) {
    memset(o,0,sizeof(*o));o->ops=*ops;
    for(unsigned i=0;i<2u;++i) {o->callback[i].owner=o;o->callback[i].kind=i;}
}
/* Registration is a caller-provided native seam. Call it with these functions
 * and &o->callback[kind], then pass its IDs and returned entry pointers here
 * on the HWND thread. No duplicate-ID search in unrelated native entries. */
static inline TnfResult tnf_arm(TnfObserver *o,const TnfOrigin *origin,const TnfRoute *route,
                                 uint64_t pre_id,uintptr_t pre_entry,uint64_t post_id,uintptr_t post_entry) {
    if(!o || !origin || !route || !o->ops.read || !o->ops.thread_id || !o->ops.identity_current ||
       !o->ops.semantic_sample || !o->ops.canvas_ready || !origin->serial || !origin->hwnd_thread ||
       !tnf_pointer(origin->source) || !tnf_pointer(origin->context) || !tnf_pointer(origin->prefab) ||
       !tnf_pointer(origin->cache_key) || !tnf_pointer(pre_entry) || !tnf_pointer(post_entry) ||
       !tnf_pointer(route->wrapper_vtable) || !tnf_pointer(route->invoke) ||
       pre_id==UINT64_MAX || post_id==UINT64_MAX)return TNF_INPUT;
    if(!tnf_enter(o))return TNF_BUSY;
    TnfResult r=TNF_INPUT;unsigned char processing=8;
    if(InterlockedCompareExchange(&o->active,0,0)) {r=TNF_BUSY;goto done;}
    if(o->ops.thread_id(o->ops.opaque)!=origin->hwnd_thread) {r=TNF_THREAD;goto done;}
    o->origin=*origin;o->route=*route;memset(o->list,0,sizeof(o->list));
    o->list[0].id=pre_id;o->list[0].entry=pre_entry;
    o->list[1].id=post_id;o->list[1].entry=post_entry;o->pre_valid=o->prior_valid=o->ready=0;
    o->callback_result[0]=o->callback_result[1]=TNF_INACTIVE;
    InterlockedExchange(&o->missed_callback,0);
    o->observed_thread[0]=o->observed_thread[1]=0;
    if(!o->ops.identity_current(o->ops.opaque,origin) ||
       !tnf_read(o,origin->context+0x168,&processing,1)) {r=TNF_IDENTITY;goto done;}
    if(processing&8u) {r=TNF_WAIT;goto done;}
    r=tnf_list_read(o,0,0,&o->list[0]);if(r!=TNF_OK)goto done;
    if(o->list[0].index+1u!=o->list[0].count) {r=TNF_NOT_LAST;goto done;}
    r=tnf_list_read(o,1,0,&o->list[1]);if(r!=TNF_OK)goto done;
    if(!o->ops.identity_current(o->ops.opaque,origin)) {r=TNF_IDENTITY;goto done;}
    InterlockedExchange(&o->active,1);r=TNF_OK;
done:tnf_reason(o,r);tnf_leave(o);return r;
}
typedef struct TnfCallbackRead {TnfObserver *observer;unsigned kind;TnfResult result;} TnfCallbackRead;
static inline BOOL tnf_callback_read(void *opaque) {
    TnfCallbackRead *s=opaque;TnfObserver *o=s->observer;unsigned char processing=0;
    s->result=tnf_lists_current(o,(int)s->kind);if(s->result!=TNF_OK){
        ttd_fail(TTD_FRAME_LIST,s->kind,s->result,0,0,0);return FALSE;
    }
    if(!tnf_read(o,o->origin.context+0x168,&processing,1) || !(processing&8u)) {
        s->result=TNF_FRAME;ttd_fail(TTD_FRAME_PHASE,processing,TNF_FRAME,0,0,0);return FALSE;
    }
    if(s->kind && !o->pre_valid) {s->result=TNF_FRAME;ttd_fail(TTD_FRAME_PRE_MISSING,0,TNF_FRAME,0,0,0);return FALSE;}
    s->result=tnf_capture(o,s->kind?&o->post:&o->pre,s->kind?1:0,NULL);
    return s->result==TNF_OK;
}
static inline void tnf_callback_run_inner(TnfCallback *callback) {
    if(!callback || !callback->owner || callback->kind>1u)return;
    TnfObserver *o=callback->owner;
    if(!tnf_enter(o)) {
        ttd_fail(TTD_READER_LOCK,1u,TNF_BUSY,0,0,0);
        if(callback==&o->callback[callback->kind] && InterlockedCompareExchange(&o->active,0,0))
            InterlockedOr(&o->missed_callback,(LONG)(1u<<callback->kind));
        tnf_reason(o,TNF_BUSY);return;
    }
    TnfResult r=TNF_INACTIVE;unsigned kind=callback->kind;
    if(!InterlockedCompareExchange(&o->active,0,0))goto done;
    if(callback!=&o->callback[kind]) {r=TNF_IDENTITY;ttd_fail(TTD_FRAME_IDENTITY,30u,r,0,0,0);goto invalid;}
    if(tnf_consume_missed(o)==TNF_LIMIT) {r=TNF_LIMIT;goto invalid;}
    o->observed_thread[kind]=o->ops.thread_id(o->ops.opaque);
    if(o->observed_thread[kind]!=o->origin.hwnd_thread) {r=TNF_THREAD;ttd_fail(TTD_FRAME_THREAD,0,r,0,0,0);goto invalid;}
    TnfList saved_list[2]={o->list[0],o->list[1]};TnfListHead saved_head=o->pre_post_head;
    TnfCallbackRead sample={o,kind,TNF_IDENTITY};
    if(!kind) {
        o->pre_valid=0;o->ready=0;
    } else o->ready=0;
    BOOL sampled=tnf_read_once(o,kind?TNF_READ_POST:TNF_READ_PRE,tnf_callback_read,&sample);
    r=sample.result;
    if(!sampled) {
        o->list[0]=saved_list[0];o->list[1]=saved_list[1];o->pre_post_head=saved_head;
        if(r==TNF_OK)r=TNF_SEMANTIC_CHANGED;
        goto invalid;
    }
    if(InterlockedCompareExchange(&o->missed_callback,0,0)) {r=TNF_BUSY;goto invalid;}
    if(!kind) {
        o->pre_valid=1;
    } else {
        r=tnf_pair(&o->pre,&o->post);
        if(r!=TNF_OK)ttd_fail(TTD_FRAME_PAIR,0,r,0,0,0);
        if(r!=TNF_OK && r!=TNF_GRAPH_CHANGED)goto invalid;
        /* A changed/new public frontier is the baseline for a later pair,
         * never evidence of completion in this frame. No native action repeats. */
        if(r==TNF_OK && o->prior_valid && o->prior.frame!=o->post.frame &&
           tnf_same_frame_semantics(&o->prior,&o->post,0)) {
            if(InterlockedCompareExchange64(&o->epoch,0,0)==INT64_MAX) {r=TNF_LIMIT;goto invalid;}
            InterlockedIncrement64(&o->epoch);o->ready=1;r=TNF_OK;
        } else if(r==TNF_OK)r=TNF_WAIT;
        memcpy(&o->prior,&o->post,sizeof(o->prior));o->prior_valid=1;o->pre_valid=0;
    }
    goto done;
invalid:o->pre_valid=0;o->prior_valid=0;o->ready=0;
    if(o->dirty_sequence!=UINT64_MAX)++o->dirty_sequence;else r=TNF_LIMIT;
done:
    if(kind && o->active) {
        if(o->completed_sequence!=UINT64_MAX)++o->completed_sequence;else {r=TNF_LIMIT;o->ready=0;}
    }
    o->callback_result[kind]=r;
    tnf_reason(o,r);tnf_leave(o);
    if(kind && o->ops.post_notify)o->ops.post_notify(o->ops.opaque);
}
static inline void tnf_callback_run(TnfCallback *callback) {
    if(!callback || !callback->owner || callback->kind>1u)return;
    TnfObserver *o=callback->owner;
    TtdTrace *trace=o->trace && o->trace->serial==o->origin.serial &&
        InterlockedCompareExchange(&o->active,0,0)?o->trace:NULL;
    TtdContext saved=ttd_enter(trace,callback->kind?TTD_POST:TTD_PRE,TTD_FRAME,o->window_epoch);
    __try {tnf_callback_run_inner(callback);}
    __finally {ttd_leave(saved);}
}
static inline void tnf_pre_callback(void *opaque) {tnf_callback_run((TnfCallback *)opaque);}
static inline void tnf_post_callback(void *opaque) {tnf_callback_run((TnfCallback *)opaque);}
/* HWND consumer only. A different native update thread is observable metadata,
 * but is not authority for our Show/Hide until a separate contract permits it. */
static inline TnfResult tnf_snapshot_raw(TnfObserver *o,TnfProof *out) {
    if(o)InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_INPUT);
    if(!o || !out)return TNF_INPUT;memset(out,0,sizeof(*out));
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_LOCK);
    if(!tnf_enter(o))return TNF_BUSY;
    TnfResult r=TNF_WAIT;unsigned char processing=8;uint16_t frame=0;TnfListFailure list_failure={0};
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_ACTIVE);
    if(!InterlockedCompareExchange(&o->active,0,0)) {r=TNF_INACTIVE;goto done;}
    r=tnf_consume_missed(o);if(r!=TNF_OK)goto done;
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_THREAD);
    if(o->ops.thread_id(o->ops.opaque)!=o->origin.hwnd_thread ||
       (o->observed_thread[0] && o->observed_thread[0]!=o->origin.hwnd_thread) ||
       (o->observed_thread[1] && o->observed_thread[1]!=o->origin.hwnd_thread) ||
       (o->ready && o->post.thread!=o->origin.hwnd_thread)) {r=TNF_THREAD;goto done;}
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_LISTS_BEFORE);
    r=tnf_lists_current_with_failure(o,-1,&list_failure);if(r!=TNF_OK)goto done;
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_IDENTITY_BEFORE);
    if(!o->ops.identity_current(o->ops.opaque,&o->origin)) {r=TNF_IDENTITY;goto done;}
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_READY);
    if(!tnf_read(o,o->origin.context+0x168,&processing,1) || processing&8u ||
       !tnf_read(o,o->origin.context+0x4C4,&frame,2) || !o->ready || frame!=o->post.frame) {r=TNF_WAIT;goto done;}
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_CAPTURE);
    r=tnf_capture(o,&o->work,1,NULL);if(r!=TNF_OK)goto done;
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_SEMANTIC);
    if(o->work.thread!=o->origin.hwnd_thread || o->work.frame!=o->post.frame ||
       !tnf_same_frame_semantics(&o->post,&o->work,0)) {r=TNF_SEMANTIC_CHANGED;goto done;}
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_LISTS_AFTER);
    r=tnf_lists_current_with_failure(o,-1,&list_failure);if(r!=TNF_OK)goto done;
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_FINAL);
    if(!tnf_read(o,o->origin.context+0x168,&processing,1) || processing&8u ||
       !o->ops.identity_current(o->ops.opaque,&o->origin)) {r=TNF_IDENTITY;goto done;}
    r=tnf_consume_missed(o);if(r!=TNF_OK)goto done;
    out->epoch=(uint64_t)InterlockedCompareExchange64(&o->epoch,0,0);out->frame=o->post;r=TNF_OK;
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_COMPLETE);
done:
    if(!o->snapshot_list_failure.reason && list_failure.reason)o->snapshot_list_failure=list_failure;
    tnf_reason(o,r);tnf_leave(o);return r;
}
typedef struct TnfSnapshotRead {TnfObserver *observer;TnfProof *proof;TnfResult result;} TnfSnapshotRead;
static inline BOOL tnf_snapshot_read(void *opaque) {
    TnfSnapshotRead *s=opaque;s->result=tnf_snapshot_raw(s->observer,s->proof);return TRUE;
}
static inline TnfResult tnf_snapshot(TnfObserver *o,TnfProof *out) {
    if(!o || !out)return tnf_snapshot_raw(o,out);
    TnfSnapshotRead sample={o,out,TNF_IDENTITY};
    if(!tnf_read_once(o,TNF_READ_ACTOR,tnf_snapshot_read,&sample)) {
        ZeroMemory(out,sizeof(*out));
        if(sample.result==TNF_OK)sample.result=TNF_SEMANTIC_CHANGED;
        tnf_reason(o,sample.result);
    }
    return sample.result;
}
/* A wake is only a scheduling hint. Poll exact owner/list/own callbacks and
 * own completion generations without another source/semantic graph proof.
 * A changed/missing list is sent through the full consumer path; no action or
 * result is ever authorized here. Context-active BUSY waits for a later wake. */
static inline TnfResult tnf_wait_hint(TnfObserver *o,TnfWaitStamp *stamp) {
    if(!o || !stamp)return TNF_INPUT;ZeroMemory(stamp,sizeof(*stamp));
    if(!tnf_enter(o))return TNF_BUSY;
    TnfResult r=TNF_INACTIVE;unsigned char processing=8;
    if(!o->active)goto done;
    if(tnf_consume_missed(o)==TNF_LIMIT) {r=TNF_LIMIT;goto done;}
    if(o->ops.thread_id(o->ops.opaque)!=o->origin.hwnd_thread) {r=TNF_THREAD;goto done;}
    if(!tnf_read(o,o->origin.context+0x168,&processing,1)) {r=TNF_IDENTITY;goto done;}
    if(processing&8u) {r=TNF_BUSY;goto done;}
    r=tnf_lists_current(o,-1);if(r!=TNF_OK)goto done;
    if(!tnf_read(o,o->origin.context+0x168,&processing,1)) {r=TNF_IDENTITY;goto done;}
    if(processing&8u) {r=TNF_BUSY;goto done;}
    stamp->window_epoch=o->window_epoch;stamp->completed=o->completed_sequence;stamp->dirty=o->dirty_sequence;
    stamp->ready=!!o->ready;stamp->pre_result=(unsigned)o->callback_result[0];
    stamp->post_result=(unsigned)o->callback_result[1];
done:tnf_leave(o);return r;
}
/* Read the saved frontier after Hide, not the now-all-hidden GUI flags as a
 * new prune instruction. Only inherited8 and root requested10 are masked.
 * The caller still performs full HWND source/focus/deadline checks around it. */
static inline TnfResult tnf_hidden_matches(TnfObserver *o,const TnfProof *proof,TnfFrame *out) {
    if(!o || !proof || !proof->epoch || !out)return TNF_INPUT;memset(out,0,sizeof(*out));
    if(!tnf_enter(o))return TNF_BUSY;
    TnfResult r=TNF_INACTIVE;unsigned char processing=8;
    if(!InterlockedCompareExchange(&o->active,0,0))goto done;
    if(!tnf_origin_same(&proof->frame.origin,&o->origin) || proof->epoch<o->window_epoch ||
       proof->epoch>(uint64_t)InterlockedCompareExchange64(&o->epoch,0,0)) {r=TNF_IDENTITY;goto done;}
    if(o->ops.thread_id(o->ops.opaque)!=o->origin.hwnd_thread ||
       proof->frame.thread!=o->origin.hwnd_thread) {r=TNF_THREAD;goto done;}
    r=tnf_lists_current(o,-1);if(r!=TNF_OK)goto done;
    if(!tnf_read(o,o->origin.context+0x168,&processing,1) || processing&8u) {r=TNF_WAIT;goto done;}
    r=tnf_capture(o,&o->work,1,&proof->frame);if(r!=TNF_OK)goto done;
    if(!tnf_same_frame_semantics(&proof->frame,&o->work,1)) {r=TNF_SEMANTIC_CHANGED;goto done;}
    r=tnf_lists_current(o,-1);if(r!=TNF_OK)goto done;
    if(!tnf_read(o,o->origin.context+0x168,&processing,1) || processing&8u ||
       !o->ops.identity_current(o->ops.opaque,&o->origin)) {r=TNF_IDENTITY;goto done;}
    *out=o->work;r=TNF_OK;
done:tnf_reason(o,r);tnf_leave(o);return r;
}
static inline TnfResult tnf_disarm(TnfObserver *o) {
    if(!o)return TNF_INPUT;if(!tnf_enter(o))return TNF_BUSY;
    InterlockedExchange(&o->active,0);o->pre_valid=o->prior_valid=o->ready=0;
    tnf_reason(o,TNF_INACTIVE);tnf_leave(o);return TNF_OK;
}
/* One caller-led synchronization may follow a precisely diagnosed append.
 * This only validates and closes the old observation window. Canonical
 * Remove/drain/Add remains an idle HWND adapter operation, never a callback.
 * In particular, accepting a new count here cannot publish an old frame. */
static inline TnfResult tnf_sync_append_with_diagnostic(TnfObserver *o,TnfSyncDiagnostic *diagnostic) {
    if(diagnostic)ZeroMemory(diagnostic,sizeof(*diagnostic));
    if(!o) {
        if(diagnostic){diagnostic->result=TNF_INPUT;diagnostic->clause=TNF_SYNC_INPUT;}
        return TNF_INPUT;
    }
    if(!tnf_enter(o)) {
        if(diagnostic){diagnostic->result=TNF_BUSY;diagnostic->clause=TNF_SYNC_LOCK;}
        return TNF_BUSY;
    }
    TnfResult r=TNF_LIST_CHANGED;unsigned char processing=8;
    TnfSyncClause clause=TNF_SYNC_NONE;TnfListFailure failure={0};uint32_t mask=0,post_mask=0;
    TnfList pre={0},post={0},again_pre={0},again_post={0};
    if(!o->active){clause=TNF_SYNC_ACTIVE;goto done;}
    if(o->snapshot_stage!=TNF_SNAPSHOT_LISTS_BEFORE){clause=TNF_SYNC_SNAPSHOT_STAGE;goto done;}
    if(o->snapshot_list_failure.kind!=1u && o->snapshot_list_failure.kind!=2u){clause=TNF_SYNC_LIST_KIND;goto done;}
    if(!tnf_sync_candidate(&o->snapshot_list_failure)) {
        clause=o->snapshot_list_failure.reason==TNF_LIST_BASELINE?TNF_SYNC_LIST_MASK:TNF_SYNC_LIST_REASON;goto done;
    }
    if(o->ops.thread_id(o->ops.opaque)!=o->origin.hwnd_thread) {r=TNF_THREAD;clause=TNF_SYNC_THREAD;goto done;}
    if(!o->ops.identity_current(o->ops.opaque,&o->origin)) {r=TNF_IDENTITY;clause=TNF_SYNC_IDENTITY_BEFORE;goto done;}
    if(!tnf_read(o,o->origin.context+0x168,&processing,1)) {r=TNF_IDENTITY;clause=TNF_SYNC_CONTEXT_READ_BEFORE;goto done;}
    if(processing&8u) {r=TNF_IDENTITY;clause=TNF_SYNC_CONTEXT_ACTIVE_BEFORE;goto done;}
    r=tnf_list_read_checked_mode(o,0,0,&pre,&failure,0,1);if(r!=TNF_OK){clause=TNF_SYNC_PRE_READ;goto done;}
    mask=tnf_list_baseline_mask(&o->list[0],&pre);
    if(!tnf_sync_growth(&o->list[0],&pre,mask)) {
        r=tnf_list_failure(&failure,0,TNF_LIST_BASELINE,mask,TNF_LIST_CHANGED);clause=TNF_SYNC_PRE_MASK;goto done;
    }
    if(o->list[0].index+1u!=o->list[0].count) {r=TNF_LIST_CHANGED;clause=TNF_SYNC_OLD_PRE_LAST;goto done;}
    if(mask && pre.count<=o->list[0].count) {r=TNF_LIST_CHANGED;clause=TNF_SYNC_PRE_GROWTH;goto done;}
    if((mask && pre.index+1u>=pre.count) || (!mask && pre.index+1u!=pre.count)) {
        r=TNF_LIST_CHANGED;clause=TNF_SYNC_PRE_POSITION;goto done;
    }
    r=tnf_list_read_checked_mode(o,1,0,&post,&failure,0,1);if(r!=TNF_OK){clause=TNF_SYNC_POST_READ;goto done;}
    post_mask=tnf_list_baseline_mask(&o->list[1],&post);
    if(!tnf_sync_growth(&o->list[1],&post,post_mask) ||
       (o->snapshot_list_failure.kind==2u && !post_mask)) {
        r=tnf_list_failure(&failure,1,TNF_LIST_BASELINE,post_mask,TNF_LIST_CHANGED);clause=TNF_SYNC_POST_READ;goto done;
    }
    if(o->snapshot_list_failure.kind==1u && !mask) {
        r=tnf_list_failure(&failure,0,TNF_LIST_BASELINE,mask,TNF_LIST_CHANGED);clause=TNF_SYNC_PRE_MASK;goto done;
    }
    r=tnf_list_read_checked_mode(o,0,0,&again_pre,&failure,0,1);if(r!=TNF_OK){clause=TNF_SYNC_PRE_REPEAT_READ;goto done;}
    r=tnf_list_read_checked_mode(o,1,0,&again_post,&failure,0,1);if(r!=TNF_OK){clause=TNF_SYNC_POST_REPEAT_READ;goto done;}
    if(memcmp(&pre,&again_pre,sizeof(pre))) {
        r=tnf_list_failure(&failure,0,TNF_LIST_BASELINE,tnf_list_baseline_mask(&pre,&again_pre),TNF_LIST_CHANGED);
        clause=TNF_SYNC_PRE_REPEAT;goto done;
    }
    if(memcmp(&post,&again_post,sizeof(post))) {
        r=tnf_list_failure(&failure,1,TNF_LIST_BASELINE,tnf_list_baseline_mask(&post,&again_post),TNF_LIST_CHANGED);
        clause=TNF_SYNC_POST_REPEAT;goto done;
    }
    if(!o->ops.identity_current(o->ops.opaque,&o->origin)) {r=TNF_IDENTITY;clause=TNF_SYNC_IDENTITY_AFTER;goto done;}
    if(!tnf_read(o,o->origin.context+0x168,&processing,1)) {r=TNF_IDENTITY;clause=TNF_SYNC_CONTEXT_READ_AFTER;goto done;}
    if(processing&8u) {r=TNF_IDENTITY;clause=TNF_SYNC_CONTEXT_ACTIVE_AFTER;goto done;}
    if(InterlockedCompareExchange64(&o->epoch,0,0)==INT64_MAX) {r=TNF_LIMIT;clause=TNF_SYNC_EPOCH;goto done;}
    InterlockedExchange(&o->active,0);
    o->window_epoch=(uint64_t)InterlockedIncrement64(&o->epoch);
    o->pre_valid=o->prior_valid=o->ready=0;
    ZeroMemory(&o->pre,sizeof(o->pre));ZeroMemory(&o->post,sizeof(o->post));
    ZeroMemory(&o->prior,sizeof(o->prior));ZeroMemory(&o->work,sizeof(o->work));
    ZeroMemory(&o->pre_post_head,sizeof(o->pre_post_head));
    ZeroMemory(o->observed_thread,sizeof(o->observed_thread));
    /* A later fatal refusal belongs to the new window, not this recoverable
     * scheduling change. Transaction failure latches have not been set. */
    ZeroMemory(&o->snapshot_list_failure,sizeof(o->snapshot_list_failure));
    InterlockedExchange(&o->snapshot_stage,TNF_SNAPSHOT_NONE);r=TNF_OK;
done:
    if(diagnostic){diagnostic->result=r;diagnostic->clause=(uint32_t)clause;diagnostic->list=failure;}
    tnf_reason(o,r);tnf_leave(o);return r;
}
static inline TnfResult tnf_sync_append(TnfObserver *o) {return tnf_sync_append_with_diagnostic(o,NULL);}
#endif
