#ifndef EU5ACCESS_TOOLTIP_MAP_READ_BOUNDARY
#define EU5ACCESS_TOOLTIP_MAP_READ_BOUNDARY
#include "tooltip_trace.h"
/* Synchronous opt-in for one PURE map-tooltip proof. The exact TLS token is
 * lent only while sampling; the caller must not invoke a game operation,
 * wait, yield or publish within sample. Every dependency is checked twice
 * before TRUE. Arbitrary outer scopes and recursive runners are refused.
 * No scope/value survives return; callers still check live transport guards. */
typedef struct TtaMapBoundaryScope {void *owner;RdsScope *scope;void *memo;uint64_t epoch;} TtaMapBoundaryScope;
static _Thread_local TtaMapBoundaryScope tta_map_boundary_scope;
static _Thread_local uint64_t tta_map_boundary_epoch;
static RdsScope *tta_map_boundary_token(void *owner) {
    return owner && tta_map_boundary_scope.owner==owner &&
        tta_map_boundary_scope.scope==rds_current?tta_map_boundary_scope.scope:NULL;
}
static void *tta_map_boundary_memo(void *owner,RdsScope *scope,uint64_t *epoch) {
    if(epoch)*epoch=0;
    if(!scope || scope!=tta_map_boundary_token(owner) || !tta_map_boundary_scope.memo || !epoch)return NULL;
    *epoch=tta_map_boundary_scope.epoch;return tta_map_boundary_scope.memo;
}
static BOOL tta_map_boundary_run_mode(void *owner,BOOL (*environment)(void *),
                                 BOOL (*sample)(void *),void *sample_context,void *memo,BOOL once,
                                 uint64_t *final_ticks) {
    if(!owner || !environment || !sample || rds_current ||
       tta_map_boundary_scope.owner || tta_map_boundary_scope.scope || !environment(owner)){
        ttd_fail(TTD_ENV,1u,0,0,0,0);return FALSE;
    }
    RdsScope *scope=rds_begin();if(!scope){ttd_fail(TTD_ENV,2u,0,0,0,0);return FALSE;}
    uint64_t trace_start=ttd_clock();ttd_scope_begin();
    BOOL valid=FALSE,checked=FALSE;
    uint64_t epoch=++tta_map_boundary_epoch;if(!epoch)epoch=++tta_map_boundary_epoch;
    tta_map_boundary_scope=(TtaMapBoundaryScope){owner,scope,memo,epoch};
    __try {
        valid=environment(owner) && sample(sample_context) && (once || sample(sample_context));
        if(!valid)ttd_fail(TTD_SCOPE_SAMPLE,0,0,scope->failure,0,0);
    }
    __finally {
        ZeroMemory(&tta_map_boundary_scope,sizeof(tta_map_boundary_scope));
        LARGE_INTEGER before={0},after={0};QueryPerformanceCounter(&before);
        checked=rds_finish(scope,valid);
        QueryPerformanceCounter(&after);
        if(final_ticks)*final_ticks+=(uint64_t)(after.QuadPart-before.QuadPart);
        if(valid && !checked)ttd_fail(TTD_SCOPE_FINAL,0,0,rds_last.reason,rds_last.index,rds_last.pass);
        ttd_scope_end(trace_start,(uint64_t)(after.QuadPart-before.QuadPart),rds_last.ranges,rds_last.bytes);
    }
    BOOL result=checked && environment(owner);
    if(checked && !result)ttd_fail(TTD_SCOPE_AFTER,0,0,0,0,0);
    return result;
}
static inline BOOL tta_map_boundary_run_with_memo(void *owner,BOOL (*environment)(void *),
                                 BOOL (*sample)(void *),void *sample_context,void *memo) {
    return tta_map_boundary_run_mode(owner,environment,sample,sample_context,memo,FALSE,NULL);
}
static inline BOOL tta_map_boundary_run_once(void *owner,BOOL (*environment)(void *),
                                 BOOL (*sample)(void *),void *sample_context,void *memo,uint64_t *final_ticks) {
    return tta_map_boundary_run_mode(owner,environment,sample,sample_context,memo,TRUE,final_ticks);
}
static inline BOOL tta_map_boundary_run(void *owner,BOOL (*environment)(void *),
                                 BOOL (*sample)(void *),void *sample_context) {
    return tta_map_boundary_run_with_memo(owner,environment,sample,sample_context,NULL);
}
#endif
