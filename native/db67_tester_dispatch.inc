/* Testable ordering boundary. Calls real guards/picker/callback only through
 * private providers; no IPC accepts providers or a callback address. */
#include <stdint.h>
typedef struct S67TesterSurfaceOps {
    void *opaque;uintptr_t button;
    int (*current)(void *);int (*pick)(void *,unsigned,uintptr_t *);
} S67TesterSurfaceOps;
/* 0/1 are the two retained tooltip roots, 2 is this tester Window. A failed
 * or nonempty tooltip hit never falls through to the tester callback. */
static int s67t_surfaces_check(const S67TesterSurfaceOps *ops) {
    if(!ops || !ops->button || !ops->current || !ops->pick)return 0;
    for(unsigned i=0;i<3;++i){uintptr_t hit=0;
        if(!ops->current(ops->opaque) || !ops->pick(ops->opaque,i,&hit) || !ops->current(ops->opaque) ||
           hit!=(i==2?ops->button:0))return 0;
    }
    return 1;
}
typedef struct S67TesterDispatchOps {
    void *opaque;int (*current)(void *);int (*state)(void *);int (*pick)(void *);int (*call)(void *);
} S67TesterDispatchOps;
typedef struct S67TesterDispatchResult {int called,returned;} S67TesterDispatchResult;
static S67TesterDispatchResult s67t_dispatch(const S67TesterDispatchOps *ops) {
    S67TesterDispatchResult result={0};
    if(!ops || !ops->current || !ops->state || !ops->pick || !ops->call)return result;
    if(!ops->current(ops->opaque) || !ops->state(ops->opaque) || !ops->current(ops->opaque) ||
       !ops->pick(ops->opaque) || !ops->current(ops->opaque) || !ops->state(ops->opaque) || !ops->current(ops->opaque))return result;
    result.called=1;result.returned=ops->call(ops->opaque)!=0;return result;
}
