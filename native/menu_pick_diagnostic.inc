#ifndef EU5ACCESS_MENU_PICK_DIAGNOSTIC
#define EU5ACCESS_MENU_PICK_DIAGNOSTIC
/* Own-stack metadata only. No target dereference, RPM, native call or clock.
 * The caller admits only the already validated MRW request. Inputs are copied
 * BEFORE its existing root Pick; only a returned result completes the sample.
 * IEEE32 hex preserves the original values without locale/NaN formatting. */
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#define MENU_PICK_DIAGNOSTIC_REASON_CAPACITY 512u
#define MENU_PICK_DIAGNOSTIC_SUFFIX_MAX 199u
typedef struct MenuPickDiagnostic {
    uintptr_t target,root,result;
    uint32_t screen[4],point[2],local[2];
    unsigned state; /* 0 absent,1 input only,2 returned result */
} MenuPickDiagnostic;
_Static_assert(sizeof(float)==4u,"Pick diagnostic requires IEEE32 storage");
_Static_assert(sizeof(uintptr_t)==8u,"Pick diagnostic requires the x64 actor");
static void menu_pick_diagnostic_begin(MenuPickDiagnostic *d,int admitted,
        uintptr_t target,uintptr_t root,const float screen[4],const float point[2],const float local[2]) {
    if(!d)return;
    memset(d,0,sizeof(*d));
    if(!admitted || !screen || !point || !local)return;
    d->target=target;d->root=root;
    memcpy(d->screen,screen,sizeof(d->screen));
    memcpy(d->point,point,sizeof(d->point));
    memcpy(d->local,local,sizeof(d->local));d->state=1u;
}
static void menu_pick_diagnostic_complete(MenuPickDiagnostic *d,uintptr_t result) {
    if(!d || d->state!=1u)return;
    d->result=result;d->state=2u;
}
static unsigned menu_pick_diagnostic_format(const MenuPickDiagnostic *d,wchar_t *out,unsigned capacity) {
    if(!out || !capacity)return 0u;
    out[0]=0;
    if(!d || d->state!=2u)return 0u;
    int n=swprintf(out,capacity,
        L" mrw_pick=1 pick_target=%llx pick_root=%llx pick_hit=%llx pick_screen=%08X,%08X,%08X,%08X pick_point=%08X,%08X pick_local=%08X,%08X",
        (unsigned long long)d->target,(unsigned long long)d->root,(unsigned long long)d->result,
        (unsigned)d->screen[0],(unsigned)d->screen[1],(unsigned)d->screen[2],(unsigned)d->screen[3],
        (unsigned)d->point[0],(unsigned)d->point[1],(unsigned)d->local[0],(unsigned)d->local[1]);
    if(n<=0 || (unsigned)n>=capacity){out[0]=0;return 0u;}
    return (unsigned)n;
}
#endif
