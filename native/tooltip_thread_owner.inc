#ifndef EU5ACCESS_TOOLTIP_THREAD_OWNER
#define EU5ACCESS_TOOLTIP_THREAD_OWNER
/* Bounded, read-only witness for the recognized current FrontEnd route.
 * No native game method, TLS initializer, registration or allocator is called.
 *
 * read must copy exact metadata or fail. current_thread_id/current_teb must
 * report the ACTUAL executing thread (GetCurrentThreadId/NtCurrentTeb in the
 * resident adapter), not cached values or a selected foreign thread. The
 * caller verifies the loaded EXE before using these version-specific RVAs.
 * frontend_current is mandatory and read-only: it confirms the current
 * recognized frontend/source/surface, excluding Loading and campaign. Its
 * cleanup adapter may omit focus/deadline but must still prove ownership.
 *
 * This witness does not prove completion, source visibility, FunctionList
 * idle/ownership/lifetime, or exclusion of unrelated shared-Any users. It is
 * checked again at the registration boundary; observer callbacks independently
 * check their actual thread. No previous proof is used after any refusal.
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

typedef enum TtoResult {
    TTO_OK,TTO_INPUT,TTO_THREAD,TTO_READ,TTO_PRIMARY,TTO_GUI,
    TTO_APPLICATION,TTO_IDLER,TTO_PRESENTATION,TTO_FRONTEND,
    TTO_SOURCE,TTO_CHANGED
} TtoResult;

typedef struct TtoTarget {
    uintptr_t image_base,context;
    uint32_t hwnd_thread;
} TtoTarget;

typedef struct TtoOps {
    int (*read)(void *,uintptr_t,void *,size_t);
    uint32_t (*current_thread_id)(void *);
    uintptr_t (*current_teb)(void *);
    int (*frontend_current)(void *,const TtoTarget *);
    void *opaque;
} TtoOps;

typedef struct TtoProof {
    uintptr_t image_base,teb,tls_array,tls_block,gui_record,context;
    uintptr_t application,application_vtable,application_update,application_frame;
    uintptr_t idler,idler_vtable,presentation,presentation_vtable,presentation_update;
    uintptr_t frontend,frontend_vtable,handler_vtable,handler_update;
    uint32_t thread,primary_initialized,gui_initialized,gui_index;
    unsigned char primary,secondary,record_initialized,padding;
} TtoProof;

_Static_assert(sizeof(uintptr_t)==8u,"EU5 thread witness requires Win64");

static inline int tto_range(uintptr_t p,size_t n) {
    return n && n<=0x00007FFFFFFFFFFFULL && p>=0x10000u &&
        p<=0x00007FFFFFFFFFFFULL-n;
}
static inline int tto_read(const TtoOps *o,uintptr_t p,void *out,size_t n) {
    return tto_range(p,n) && o->read(o->opaque,p,out,n);
}
static inline int tto_target_same(const TtoTarget *a,const TtoTarget *b) {
    return a->image_base==b->image_base && a->context==b->context &&
        a->hwnd_thread==b->hwnd_thread;
}

static inline TtoResult tto_sample_once(const TtoOps *o,const TtoTarget *t,TtoProof *s) {
    uintptr_t global_idler=0;
    memset(s,0,sizeof(*s));s->image_base=t->image_base;
    s->thread=o->current_thread_id(o->opaque);
    if(s->thread!=t->hwnd_thread)return TTO_THREAD;
    if(!o->frontend_current(o->opaque,t))return TTO_SOURCE;
    s->teb=o->current_teb(o->opaque);
    if(!tto_range(s->teb,0x60u) ||
       !tto_read(o,s->teb+0x58u,&s->tls_array,8) ||
       !tto_read(o,s->tls_array,&s->tls_block,8) ||
       !tto_range(s->tls_block,0x4A2Cu))return TTO_READ;
    if(!tto_read(o,s->tls_block+0x49E0u,&s->primary_initialized,4) ||
       !tto_read(o,s->tls_block+0x49ACu,&s->primary,1) ||
       !tto_read(o,s->tls_block+0x49ADu,&s->secondary,1))return TTO_READ;
    if(!(s->primary_initialized&1u) || s->primary!=1u || s->secondary)return TTO_PRIMARY;
    if(!tto_read(o,s->tls_block+0x4A28u,&s->gui_initialized,4) ||
       !tto_read(o,s->tls_block+0x47A8u,&s->gui_index,4))return TTO_READ;
    if(!(s->gui_initialized&1u) || s->gui_index>=16u)return TTO_GUI;
    s->gui_record=t->image_base+0x75DE0A8u+(uintptr_t)s->gui_index*16u;
    if(!tto_read(o,s->gui_record,&s->context,8) ||
       !tto_read(o,s->gui_record+8u,&s->record_initialized,1))return TTO_READ;
    if(s->context!=t->context || s->record_initialized!=1u)return TTO_GUI;
    if(!tto_read(o,t->image_base+0x8382498u,&s->application,8) ||
       !tto_read(o,s->application,&s->application_vtable,8))return TTO_READ;
    if(s->application_vtable!=t->image_base+0x62914B0u)return TTO_APPLICATION;
    if(!tto_read(o,s->application_vtable+0x48u,&s->application_update,8) ||
       !tto_read(o,s->application_vtable+0x78u,&s->application_frame,8))return TTO_READ;
    if(s->application_update!=t->image_base+0x4072D60u ||
       s->application_frame!=t->image_base+0x2C41AD0u)return TTO_APPLICATION;
    if(!tto_read(o,s->application+0x1A0u,&s->idler,8) ||
       !tto_read(o,t->image_base+0x83823E0u,&global_idler,8))return TTO_READ;
    if(!tto_range(s->idler,0x18u) || s->idler!=global_idler)return TTO_IDLER;
    if(!tto_read(o,s->idler,&s->idler_vtable,8))return TTO_READ;
    if(s->idler_vtable!=t->image_base+0x62BD958u)return TTO_IDLER;
    if(!tto_read(o,s->idler+0x10u,&s->presentation,8) ||
       !tto_read(o,s->presentation,&s->presentation_vtable,8))return TTO_READ;
    if(s->presentation_vtable!=t->image_base+0x6329780u)return TTO_PRESENTATION;
    if(!tto_read(o,s->presentation_vtable+0x20u,&s->presentation_update,8))return TTO_READ;
    if(s->presentation_update!=t->image_base+0xEF92F0u)return TTO_PRESENTATION;
    if(!tto_read(o,s->presentation+0x10u,&s->frontend,8) ||
       !tto_read(o,s->frontend,&s->frontend_vtable,8) ||
       !tto_read(o,s->frontend+0x60u,&s->handler_vtable,8))return TTO_READ;
    if(s->frontend_vtable!=t->image_base+0x63289E8u ||
       s->handler_vtable!=t->image_base+0x6328858u)return TTO_FRONTEND;
    if(!tto_read(o,s->handler_vtable+0x38u,&s->handler_update,8))return TTO_READ;
    if(s->handler_update!=t->image_base+0xEF9050u)return TTO_FRONTEND;
    if(o->current_thread_id(o->opaque)!=t->hwnd_thread)return TTO_THREAD;
    if(!o->frontend_current(o->opaque,t))return TTO_SOURCE;
    return TTO_OK;
}

static inline TtoResult tto_sample(const TtoOps *ops,const TtoTarget *target,TtoProof *out) {
    TtoOps o;TtoTarget t;TtoProof first,second;TtoResult r;
    if(out)memset(out,0,sizeof(*out));
    if(!out || !ops || !target || !ops->read || !ops->current_thread_id ||
       !ops->current_teb || !ops->frontend_current)return TTO_INPUT;
    o=*ops;t=*target;
    if(!t.hwnd_thread || !tto_range(t.image_base,0x83824A0u) ||
       !tto_range(t.context,1))return TTO_INPUT;
    r=tto_sample_once(&o,&t,&first);if(r!=TTO_OK)return r;
    r=tto_sample_once(&o,&t,&second);if(r!=TTO_OK)return r;
    if(!tto_target_same(&t,target) || memcmp(&first,&second,sizeof(first)))return TTO_CHANGED;
    if(o.current_thread_id(o.opaque)!=t.hwnd_thread)return TTO_THREAD;
    *out=second;return TTO_OK;
}
#endif
