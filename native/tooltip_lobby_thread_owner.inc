#ifndef EU5ACCESS_TOOLTIP_LOBBY_THREAD_OWNER
#define EU5ACCESS_TOOLTIP_LOBBY_THREAD_OWNER
/* Bounded read-only witness for the recognized country-selection
 * Lobby route in the exact EXE checked by the caller. This does not extend
 * tto_sample's FrontEnd route. No native method, TLS initializer, task,
 * allocation, observer registration or GUI mutation is invoked here.
 *
 * TtoOps supplies the ACTUAL executing thread and its current TEB, as in Tto.
 * frontend_current is a mandatory generic source/surface predicate here: its
 * Lobby adapter must freshly exclude Loading/campaign and prove the intended
 * source. Owner is only range/context checked; no Widget VT is inferred.
 *
 * EC2720/EC2750 registration and primary task policy are static contracts.
 * Equal snapshots below establish only this current thread/session graph.
 * They do not prove source visibility, a completed GUI frame, FunctionList
 * ownership/idle, tooltip readiness, canvas drain or permission to act.
 * Source/focus/deadline and per-callback thread guards remain external.
 */
#include "tooltip_thread_owner.inc"

typedef enum TltoResult {
    TLTO_OK,TLTO_INPUT,TLTO_THREAD,TLTO_READ,TLTO_PRIMARY,TLTO_GUI,
    TLTO_APPLICATION,TLTO_IDLER,TLTO_LOGIC,TLTO_GFX,TLTO_HANDLER,
    TLTO_PHASE,TLTO_LOBBY,TLTO_OWNER,TLTO_SOURCE,TLTO_CHANGED
} TltoResult;

typedef struct TltoProof {
    uintptr_t image_base,teb,tls_array,tls_block,gui_record,context;
    uintptr_t application,application_vtable,application_update,application_frame;
    uintptr_t idler,global_idler,idler_vtable,logic,logic_vtable,gfx,gfx_vtable;
    uintptr_t handler_raw,handler_raw_vtable,handler,handler_vtable,handler_secondary;
    uintptr_t lobby,lobby_vtable,lobby_secondary,lobby_handler,owner,owner_context;
    uint32_t thread,primary_initialized,gui_initialized,gui_index,application_state,phase;
    unsigned char primary,secondary,record_initialized,padding;
} TltoProof;

static inline TltoResult tlto_sample_once(const TtoOps *o,const TtoTarget *t,TltoProof *s) {
    memset(s,0,sizeof(*s));s->image_base=t->image_base;
    s->thread=o->current_thread_id(o->opaque);
    if(s->thread!=t->hwnd_thread)return TLTO_THREAD;
    if(!o->frontend_current(o->opaque,t))return TLTO_SOURCE;
    s->teb=o->current_teb(o->opaque);
    if(!tto_range(s->teb,0x60u) ||
       !tto_read(o,s->teb+0x58u,&s->tls_array,8) ||
       !tto_read(o,s->tls_array,&s->tls_block,8) ||
       !tto_range(s->tls_block,0x4A2Cu))return TLTO_READ;
    if(!tto_read(o,s->tls_block+0x49E0u,&s->primary_initialized,4) ||
       !tto_read(o,s->tls_block+0x49ACu,&s->primary,1) ||
       !tto_read(o,s->tls_block+0x49ADu,&s->secondary,1))return TLTO_READ;
    if(!(s->primary_initialized&1u) || s->primary!=1u || s->secondary)return TLTO_PRIMARY;
    if(!tto_read(o,s->tls_block+0x4A28u,&s->gui_initialized,4) ||
       !tto_read(o,s->tls_block+0x47A8u,&s->gui_index,4))return TLTO_READ;
    if(!(s->gui_initialized&1u) || s->gui_index>=16u)return TLTO_GUI;
    s->gui_record=t->image_base+0x75DE0A8u+(uintptr_t)s->gui_index*16u;
    if(!tto_read(o,s->gui_record,&s->context,8) ||
       !tto_read(o,s->gui_record+8u,&s->record_initialized,1))return TLTO_READ;
    if(s->context!=t->context || s->record_initialized!=1u)return TLTO_GUI;
    if(!tto_read(o,t->image_base+0x8382498u,&s->application,8) ||
       !tto_range(s->application,0x4BCu) ||
       !tto_read(o,s->application,&s->application_vtable,8))return TLTO_READ;
    if(s->application_vtable!=t->image_base+0x62914B0u)return TLTO_APPLICATION;
    if(!tto_read(o,s->application_vtable+0x48u,&s->application_update,8) ||
       !tto_read(o,s->application_vtable+0x78u,&s->application_frame,8) ||
       !tto_read(o,s->application+0x4B8u,&s->application_state,4))return TLTO_READ;
    if(s->application_update!=t->image_base+0x4072D60u ||
       s->application_frame!=t->image_base+0x2C41AD0u ||
       s->application_state!=4u)return TLTO_APPLICATION;
    if(!tto_read(o,s->application+0x1A0u,&s->idler,8) ||
       !tto_read(o,t->image_base+0x83823E0u,&s->global_idler,8))return TLTO_READ;
    if(!tto_range(s->idler,0x18u) || s->idler!=s->global_idler)return TLTO_IDLER;
    if(!tto_read(o,s->idler,&s->idler_vtable,8))return TLTO_READ;
    if(s->idler_vtable!=t->image_base+0x62DBCF0u)return TLTO_IDLER;
    if(!tto_read(o,s->idler+8u,&s->logic,8) ||
       !tto_read(o,s->logic,&s->logic_vtable,8))return TLTO_READ;
    if(s->logic_vtable!=t->image_base+0x669D440u)return TLTO_LOGIC;
    if(!tto_read(o,s->idler+0x10u,&s->gfx,8) || !tto_range(s->gfx,0x78u) ||
       !tto_read(o,s->gfx,&s->gfx_vtable,8))return TLTO_READ;
    if(s->gfx_vtable!=t->image_base+0x62DEFB8u)return TLTO_GFX;
    if(!tto_read(o,s->gfx+0x70u,&s->handler_raw,8) ||
       !tto_read(o,s->handler_raw,&s->handler_raw_vtable,8))return TLTO_READ;
    if(s->handler_raw_vtable==t->image_base+0x62D21D8u)s->handler=s->handler_raw;
    else if(s->handler_raw_vtable==t->image_base+0x62EB0D0u &&
            s->handler_raw>=0x10040u)s->handler=s->handler_raw-0x40u;
    else return TLTO_HANDLER;
    if(!tto_range(s->handler,0x48u) ||
       !tto_read(o,s->handler,&s->handler_vtable,8) ||
       !tto_read(o,s->handler+0x40u,&s->handler_secondary,8) ||
       !tto_read(o,s->handler+8u,&s->phase,4))return TLTO_READ;
    if(s->handler_vtable!=t->image_base+0x62D21D8u ||
       s->handler_secondary!=t->image_base+0x62EB0D0u)return TLTO_HANDLER;
    if(s->phase!=1u)return TLTO_PHASE;
    if(!tto_read(o,s->handler+0x10u,&s->lobby,8) || !tto_range(s->lobby,0x68u) ||
       !tto_read(o,s->lobby,&s->lobby_vtable,8) ||
       !tto_read(o,s->lobby+0x10u,&s->lobby_secondary,8) ||
       !tto_read(o,s->lobby+0x60u,&s->lobby_handler,8) ||
       !tto_read(o,s->lobby+0x28u,&s->owner,8))return TLTO_READ;
    if(s->lobby_vtable!=t->image_base+0x647BAA0u ||
       s->lobby_secondary!=t->image_base+0x647C570u ||
       s->lobby_handler!=s->handler)return TLTO_LOBBY;
    if(!tto_range(s->owner,0xE8u))return TLTO_OWNER;
    if(!tto_read(o,s->owner+0xE0u,&s->owner_context,8))return TLTO_READ;
    if(s->owner_context!=t->context)return TLTO_OWNER;
    if(o->current_thread_id(o->opaque)!=t->hwnd_thread)return TLTO_THREAD;
    if(!o->frontend_current(o->opaque,t))return TLTO_SOURCE;
    return TLTO_OK;
}

static inline TltoResult tlto_sample(const TtoOps *ops,const TtoTarget *target,TltoProof *out) {
    TtoOps o;TtoTarget t;TltoProof first,second;TltoResult result;
    if(out)memset(out,0,sizeof(*out));
    if(!out || !ops || !target || !ops->read || !ops->current_thread_id ||
       !ops->current_teb || !ops->frontend_current)return TLTO_INPUT;
    o=*ops;t=*target;
    if(!t.hwnd_thread || !tto_range(t.image_base,0x83824A0u) ||
       !tto_range(t.context,1))return TLTO_INPUT;
    result=tlto_sample_once(&o,&t,&first);if(result!=TLTO_OK)return result;
    result=tlto_sample_once(&o,&t,&second);if(result!=TLTO_OK)return result;
    if(!tto_target_same(&t,target) || memcmp(&first,&second,sizeof(first)))return TLTO_CHANGED;
    if(o.current_thread_id(o.opaque)!=t.hwnd_thread)return TLTO_THREAD;
    *out=second;return TLTO_OK;
}
#endif
