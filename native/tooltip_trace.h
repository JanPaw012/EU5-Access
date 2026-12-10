#ifndef EU5ACCESS_TOOLTIP_TRACE
#define EU5ACCESS_TOOLTIP_TRACE
#include <windows.h>
#include <stdint.h>
#include <string.h>
/* Diagnostic data only. Never authorizes a read or action. Fixed storage,
 * nonblocking publication into a bucket, no allocation/file/speech in callbacks.
 * The owner resets only before issuing a request and exports after retirement.
 * Timings are inclusive and MUST NOT be added across nested categories. */
enum {TTD_ACTOR,TTD_PRE,TTD_POST,TTD_WORKER,TTD_OUTSIDE,TTD_PHASES};
enum {TTD_UNSPECIFIED,TTD_SOURCE,TTD_NORMAL,TTD_SNAPSHOT,TTD_FRAME,
      TTD_SEMANTIC,TTD_HIDDEN,TTD_RUNTIME,TTD_ARM,TTD_SYNC,TTD_SITES};
enum {TTD_ENV=1,TTD_SOURCE_GATE,TTD_SOURCE_PROOF,TTD_SCOPE_SAMPLE,
      TTD_SCOPE_FINAL,TTD_SCOPE_AFTER,TTD_FRAME_IDENTITY,TTD_FRAME_FIELD,
      TTD_FRAME_PROPERTY,TTD_FRAME_SEMANTIC,TTD_FRAME_REPEAT,
      TTD_FRAME_PAIR,TTD_READER_LOCK,TTD_READER_REASON,TTD_FRAME_LIST,
      TTD_FRAME_PHASE,TTD_FRAME_THREAD,TTD_FRAME_PRE_MISSING,TTD_SOURCE_DETAIL,TTD_MODEL_DETAIL,
      TTD_PROPERTY_ROUTE,TTD_MODEL_ROUTE};
typedef struct TtdFailure {
    uint64_t scope,epoch;
    uintptr_t vtable;
    unsigned frame,clause,detail,result,node;
    unsigned rds_reason,rds_index,rds_pass,property,category,reader_step;
} TtdFailure;
typedef struct TtdBucket {
    volatile LONG64 calls,scopes,nested,proofs,unscoped,early,memo;
    volatile LONG64 scope_ticks,proof_ticks,semantic_ticks,final_ticks;
    volatile LONG64 ranges,bytes,max_proofs,max_ranges;
    volatile LONG64 failures,dropped;
    volatile LONG lock;
    TtdFailure first,last,boundary_first,boundary_last;
} TtdBucket;
typedef struct TtdTrace {
    uint64_t serial;
    volatile LONG64 next_scope;
    TtdBucket bucket[TTD_PHASES][TTD_SITES];
} TtdTrace;
typedef struct TtdContext {
    TtdTrace *trace;
    unsigned phase,site,frame;
    uint64_t scope,epoch,proofs;
    unsigned node,property,category,reader_step;
    uintptr_t vtable;
} TtdContext;
static _Thread_local TtdContext ttd_context;
static inline uint64_t ttd_clock(void) {
    LARGE_INTEGER tick={0};QueryPerformanceCounter(&tick);return (uint64_t)tick.QuadPart;
}
static inline void ttd_add(volatile LONG64 *at,uint64_t n) {
    InterlockedExchangeAdd64(at,(LONG64)n);
}
static inline void ttd_max(volatile LONG64 *at,uint64_t value) {
    LONG64 before=InterlockedCompareExchange64(at,0,0);
    while(value>(uint64_t)before) {
        LONG64 seen=InterlockedCompareExchange64(at,(LONG64)value,before);
        if(seen==before)break;before=seen;
    }
}
static inline TtdBucket *ttd_bucket(void) {
    TtdContext *c=&ttd_context;
    return c->trace && c->trace->serial && c->phase<TTD_PHASES && c->site<TTD_SITES?
        &c->trace->bucket[c->phase][c->site]:NULL;
}
static inline TtdContext ttd_enter(TtdTrace *trace,unsigned phase,unsigned site,uint64_t epoch) {
    TtdContext saved=ttd_context;
    ttd_context=(TtdContext){.trace=trace,.phase=phase,.site=site,.epoch=epoch};
    TtdBucket *b=ttd_bucket();if(b)InterlockedIncrement64(&b->calls);
    return saved;
}
static inline void ttd_leave(TtdContext saved) {ttd_context=saved;}
static inline unsigned ttd_site(unsigned site) {
    unsigned old=ttd_context.site;ttd_context.site=site;return old;
}
/* MODEL_DETAIL/PROPERTY_ROUTE describe the very same refusal as the reader's
 * preceding generic reason. Enrich only that first record, under its lock,
 * before later frames can replace last with PRE_MISSING. Do not replace a
 * different first cause, and never carry a record across a request/epoch. */
static inline BOOL ttd_enriches_first(const TtdFailure *first,const TtdFailure *detail) {
    return ((first->clause==TTD_READER_REASON &&
        (detail->clause==TTD_MODEL_DETAIL || detail->clause==TTD_PROPERTY_ROUTE)) ||
        (first->clause==TTD_MODEL_DETAIL && detail->clause==TTD_MODEL_ROUTE)) &&
        first->scope==detail->scope && first->epoch==detail->epoch &&
        first->frame==detail->frame && first->node==detail->node;
}
static inline void ttd_fail(unsigned clause,unsigned detail,unsigned result,
                            unsigned reason,unsigned index,unsigned pass) {
    TtdBucket *b=ttd_bucket();if(!b)return;
    InterlockedIncrement64(&b->failures);
    if(InterlockedCompareExchange(&b->lock,1,0)) {
        InterlockedIncrement64(&b->dropped);return;
    }
    TtdFailure f={ttd_context.scope,ttd_context.epoch,ttd_context.vtable,
        ttd_context.frame,clause,detail,result,ttd_context.node,reason,index,pass,
        ttd_context.property,ttd_context.category,ttd_context.reader_step};
    if(clause==TTD_ENV || clause==TTD_SCOPE_SAMPLE || clause==TTD_SCOPE_FINAL || clause==TTD_SCOPE_AFTER) {
        if(!b->boundary_first.clause)b->boundary_first=f;
        b->boundary_last=f;
    } else {
        if(!b->first.clause || ttd_enriches_first(&b->first,&f))b->first=f;
        /* A wrapper must not replace the specific failure it just observed.
         * Boundary completion has independent first/last records above. */
        BOOL wrapper=clause==TTD_SOURCE_PROOF || clause==TTD_FRAME_SEMANTIC ||
            clause==TTD_FRAME_PAIR || (clause==TTD_FRAME_IDENTITY && detail<=3u);
        if(!wrapper || !b->last.clause ||
           (f.scope && b->last.scope!=f.scope))b->last=f;
    }
    InterlockedExchange(&b->lock,0);
}
static inline void ttd_scope_begin(void) {
    TtdBucket *b=ttd_bucket();if(!b)return;
    ttd_context.scope=(uint64_t)InterlockedIncrement64(&ttd_context.trace->next_scope);
    ttd_context.proofs=0;InterlockedIncrement64(&b->scopes);
}
static inline void ttd_scope_end(uint64_t started,uint64_t final_ticks,unsigned ranges,unsigned bytes) {
    TtdBucket *b=ttd_bucket();if(!b)return;
    ttd_add(&b->scope_ticks,ttd_clock()-started);ttd_add(&b->final_ticks,final_ticks);
    ttd_add(&b->ranges,ranges);ttd_add(&b->bytes,bytes);
    ttd_max(&b->max_proofs,ttd_context.proofs);ttd_max(&b->max_ranges,ranges);
}
static inline uint64_t ttd_proof_begin(void) {
    TtdBucket *b=ttd_bucket();if(!b)return 0;
    InterlockedIncrement64(&b->proofs);
    if(!ttd_context.scope)InterlockedIncrement64(&b->unscoped);
    ++ttd_context.proofs;return ttd_clock();
}
static inline void ttd_proof_end(uint64_t started,BOOL okay) {
    TtdBucket *b=ttd_bucket();if(!b || !started)return;
    ttd_add(&b->proof_ticks,ttd_clock()-started);
    if(!okay)ttd_fail(TTD_SOURCE_PROOF,0,0,0,0,0);
}
static inline void ttd_early(unsigned detail) {
    TtdBucket *b=ttd_bucket();if(b)InterlockedIncrement64(&b->early);
    ttd_fail(TTD_SOURCE_GATE,detail,0,0,0,0);
}
static inline void ttd_memo(void) {
    TtdBucket *b=ttd_bucket();if(b)InterlockedIncrement64(&b->memo);
}
#endif
