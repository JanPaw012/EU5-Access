#ifndef EU5ACCESS_MENU_MODE_DIAGNOSTIC
#define EU5ACCESS_MENU_MODE_DIAGNOSTIC
/* Diagnostic only: exact RulesClose tag0 subclass, never activation permission.
 * Pure reads have a SMALL private dependency set and two final rereads. No
 * scope survives return or spans Mode; no shared RDS/TLS/game state is changed.
 * Service pointers remain opaque. Failed/changed/uninitialised samples are
 * UNKNOWN. No getter, TLS initializer, vtable predicate or callback is invoked. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <wchar.h>
#define MENU_MODE_DIAGNOSTIC_RANGES 32u
#define MENU_MODE_DIAGNOSTIC_BYTES 256u
#define MENU_MODE_DIAGNOSTIC_MS 5u
#define MENU_MODE_DIAGNOSTIC_TEXT 512u
#define MENU_MODE_DIAGNOSTIC_TLS_INDICES 1024u
enum {MMD_OK=0,MMD_READ,MMD_TLS_INIT,MMD_TLS_INDEX,MMD_TLS_SLOT,
    MMD_SHAPE,MMD_LIMIT,MMD_MUTATION,MMD_DEADLINE,MMD_INPUT,MMD_REENTRANT};
enum {MMD_STAGE_NONE=0,MMD_STAGE_INPUT,MMD_STAGE_GLOBAL,MMD_STAGE_TEB,
    MMD_STAGE_TLS_ARRAY,MMD_STAGE_TLS_INIT,MMD_STAGE_TLS_INDEX,MMD_STAGE_TLS_ENTRY,
    MMD_STAGE_MANAGER,MMD_STAGE_MODEL,MMD_STAGE_VECTOR,MMD_STAGE_RECORD,
    MMD_STAGE_FINAL};
typedef struct MenuModeOps {
    int (*read)(void *,uintptr_t,void *,size_t);
    uint32_t (*clock)(void *);
    void *opaque;
} MenuModeOps;
typedef struct MenuModeTarget {
    uintptr_t base,teb,button,manager,single,confirm;
    uint32_t image_size;
} MenuModeTarget;
typedef struct MenuModeSample {
    uintptr_t service,single,confirm,owner,array,model_vtable;
    uint32_t tls_init,descriptor,capacity,count,codes[3];
    int32_t tls_index;
    unsigned state,reason,stage,pass,known;
    unsigned char block,occupied,d0,tag;
} MenuModeSample;
typedef struct MenuModeDiagnostic {
    MenuModeSample before,after;
    unsigned active,seen,single,confirm,pair_changed,pair_state,after_done;
} MenuModeDiagnostic;
typedef struct MenuModeRange {uintptr_t at;unsigned size,offset;} MenuModeRange;
typedef struct MenuModeScope {
    const MenuModeOps *ops;
    MenuModeRange range[MENU_MODE_DIAGNOSTIC_RANGES];
    unsigned char bytes[MENU_MODE_DIAGNOSTIC_BYTES];
    unsigned count,used;
    uint32_t start;
    unsigned reason,pass;
} MenuModeScope;
static _Thread_local unsigned menu_mode_sampling;
static int menu_mode_pointer(uintptr_t at,size_t bytes) {
    return at>=0x10000u && bytes && at<=UINT64_C(0x00007FFFFFFFFFFF)-bytes;
}
static int menu_mode_time(MenuModeScope *s) {
    if((uint32_t)(s->ops->clock(s->ops->opaque)-s->start)>=MENU_MODE_DIAGNOSTIC_MS) {
        s->reason=MMD_DEADLINE;return 0;
    }
    return 1;
}
static int menu_mode_read(MenuModeScope *s,uintptr_t at,void *out,unsigned size) {
    if(!out || !size || size>16u || !menu_mode_pointer(at,size)) {s->reason=MMD_INPUT;return 0;}
    if(!menu_mode_time(s))return 0;
    for(unsigned i=0;i<s->count;++i)
        if(s->range[i].at==at && s->range[i].size==size) {
            memcpy(out,s->bytes+s->range[i].offset,size);return 1;
        }
    if(s->count==MENU_MODE_DIAGNOSTIC_RANGES || size>MENU_MODE_DIAGNOSTIC_BYTES-s->used) {
        s->reason=MMD_LIMIT;return 0;
    }
    unsigned char fresh[16]={0};
    if(!s->ops->read(s->ops->opaque,at,fresh,size)) {
        memset(fresh,0,sizeof(fresh));s->reason=MMD_READ;return 0;
    }
    if(!menu_mode_time(s)){memset(fresh,0,sizeof(fresh));return 0;}
    s->range[s->count++]=(MenuModeRange){at,size,s->used};
    memcpy(s->bytes+s->used,fresh,size);memcpy(out,fresh,size);s->used+=size;
    memset(fresh,0,sizeof(fresh));return 1;
}
static int menu_mode_finish(MenuModeScope *s) {
    unsigned char fresh[16]={0};
    int okay=1;
    for(unsigned pass=1u;pass<=2u;++pass)
        for(unsigned i=0;i<s->count;++i) {
            const MenuModeRange *r=&s->range[i];
            if(!menu_mode_time(s)){s->pass=pass;okay=0;goto done;}
            if(!s->ops->read(s->ops->opaque,r->at,fresh,r->size) ||
               memcmp(fresh,s->bytes+r->offset,r->size)) {
                s->reason=MMD_MUTATION;s->pass=pass;okay=0;goto done;
            }
            if(!menu_mode_time(s)){s->pass=pass;okay=0;goto done;}
        }
done:
    memset(fresh,0,sizeof(fresh));return okay && s->count!=0u;
}
static int menu_mode_sample_fields(MenuModeScope *s,const MenuModeTarget *t,MenuModeSample *out) {
    uintptr_t tls_array=0,tls=0,vt=0;
    const uintptr_t registry_rva=0x75DE0A8u;
    out->stage=MMD_STAGE_INPUT;
    if(!t || !menu_mode_pointer(t->base,t->image_size) || t->image_size<=0x83570CCu ||
       !menu_mode_pointer(t->teb,0x60u) || !menu_mode_pointer(t->button,0xA18u) ||
       !menu_mode_pointer(t->manager,0x90u) || !menu_mode_pointer(t->single,0x20u) || t->confirm) {
        s->reason=MMD_INPUT;return 0;
    }
    out->stage=MMD_STAGE_GLOBAL;
    if(!menu_mode_read(s,t->base+0x83570CCu,&out->block,1u))return 0;
    out->known|=1u;
    /* 31A09C0: gs58 -> slot0 -> executable TLS. Never call its lazy
     * initialization/assert paths. The index is followed only when bit0 is
     * already set, is nonnegative, and its exact16B registry entry is inside
     * this verified executable image. No registry service is dereferenced. */
    out->stage=MMD_STAGE_TEB;
    if(!menu_mode_read(s,t->teb+0x58u,&tls_array,8u))return 0;
    out->stage=MMD_STAGE_TLS_ARRAY;
    if(!menu_mode_read(s,tls_array,&tls,8u))return 0;
    if(!menu_mode_pointer(tls,0x4A2Cu)){s->reason=MMD_INPUT;return 0;}
    out->stage=MMD_STAGE_TLS_INIT;
    if(!menu_mode_read(s,tls+0x4A28u,&out->tls_init,4u))return 0;
    out->known|=2u;
    if(!(out->tls_init&1u)){s->reason=MMD_TLS_INIT;return 0;}
    out->stage=MMD_STAGE_TLS_INDEX;
    if(!menu_mode_read(s,tls+0x47A8u,&out->tls_index,4u))return 0;
    out->known|=4u;
    /* Match the existing passive GUI-instance whitelist. A larger index is
     * UNKNOWN, not a reason to sample an unrelated part of the image. */
    if(out->tls_index<0 || (uint32_t)out->tls_index>=MENU_MODE_DIAGNOSTIC_TLS_INDICES ||
       (uint64_t)(uint32_t)out->tls_index>
       ((uint64_t)t->image_size-registry_rva-16u)/16u) {s->reason=MMD_TLS_INDEX;return 0;}
    out->stage=MMD_STAGE_TLS_ENTRY;
    uintptr_t slot=t->base+registry_rva+(uintptr_t)(uint32_t)out->tls_index*16u;
    if(!menu_mode_read(s,slot,&out->service,8u) ||
       !menu_mode_read(s,slot+8u,&out->occupied,1u))return 0;
    out->known|=8u;
    if(!out->occupied){s->reason=MMD_TLS_SLOT;return 0;}
    out->stage=MMD_STAGE_MANAGER;
    if(!menu_mode_read(s,t->manager,&vt,8u) ||
       !menu_mode_read(s,t->manager+0x88u,&out->single,8u) ||
       !menu_mode_read(s,t->manager+0x10u,&out->confirm,8u))return 0;
    out->known|=16u;
    if(vt!=t->base+0x62FA988u || out->single!=t->single || out->confirm) {s->reason=MMD_SHAPE;return 0;}
    out->stage=MMD_STAGE_MODEL;
    if(!menu_mode_read(s,t->single,&out->model_vtable,8u) ||
       !menu_mode_read(s,t->single+0x10u,&out->owner,8u) ||
       !menu_mode_read(s,t->single+0x18u,&out->descriptor,4u))return 0;
    out->known|=32u;
    if(out->model_vtable!=t->base+0x631D9B8u || out->owner!=t->button || out->descriptor) {
        s->reason=MMD_SHAPE;return 0;
    }
    out->stage=MMD_STAGE_VECTOR;
    unsigned char vector[16]={0};
    if(!menu_mode_read(s,t->button+0xA08u,vector,16u))return 0;
    memcpy(&out->array,vector,8u);memcpy(&out->capacity,vector+8u,4u);memcpy(&out->count,vector+12u,4u);
    out->known|=64u;
    if(out->count!=1u || out->capacity<out->count ||
       out->capacity>4096u || !menu_mode_pointer(out->array,0x270u)) {s->reason=MMD_SHAPE;return 0;}
    out->stage=MMD_STAGE_RECORD;
    if(!menu_mode_read(s,out->array+0x268u,&out->tag,1u))return 0;
    if(out->tag){s->reason=MMD_SHAPE;return 0;} /* Never inspect compiled payload. */
    if(!menu_mode_read(s,out->array+0xD0u,&out->d0,1u) ||
       !menu_mode_read(s,out->array+0xB4u,out->codes,12u))return 0;
    out->known|=128u;
    if(out->codes[0] || out->codes[1] || out->codes[2]){s->reason=MMD_SHAPE;return 0;}
    return 1;
}
static void menu_mode_sample(const MenuModeOps *ops,const MenuModeTarget *target,MenuModeSample *out) {
    if(!out)return;memset(out,0,sizeof(*out));
    if(!ops || !ops->read || !ops->clock){out->reason=MMD_INPUT;return;}
    if(menu_mode_sampling){out->reason=MMD_REENTRANT;return;}
    menu_mode_sampling=1u;MenuModeScope scope={0};scope.ops=ops;scope.start=ops->clock(ops->opaque);
    int valid=menu_mode_sample_fields(&scope,target,out);
    if(valid){out->stage=MMD_STAGE_FINAL;valid=menu_mode_finish(&scope);}
    out->state=valid!=0;out->reason=valid?MMD_OK:scope.reason;out->pass=scope.pass;
    if(valid)out->stage=MMD_STAGE_NONE;
    memset(&scope,0,sizeof(scope));menu_mode_sampling=0u;
}
static void menu_mode_diagnostic_before(MenuModeDiagnostic *d,int admitted,
                                        const MenuModeOps *ops,const MenuModeTarget *target) {
    if(!d)return;memset(d,0,sizeof(*d));if(!admitted)return;
    d->active=1u;menu_mode_sample(ops,target,&d->before);
}
static void menu_mode_diagnostic_result(MenuModeDiagnostic *d,unsigned mode,unsigned value) {
    if(!d || !d->active || mode>1u || (d->seen&(1u<<mode)))return;
    if(mode)d->confirm=value!=0u;else d->single=value!=0u;d->seen|=1u<<mode;
}
static void menu_mode_diagnostic_after(MenuModeDiagnostic *d,const MenuModeOps *ops,const MenuModeTarget *target) {
    if(!d || !d->active || d->after_done)return;
    d->after_done=1u;menu_mode_sample(ops,target,&d->after);
    if(d->before.state && d->after.state) {
        const MenuModeSample *a=&d->before,*b=&d->after;
        d->pair_changed=(a->block!=b->block?1u:0u)|
            (a->tls_init!=b->tls_init || a->tls_index!=b->tls_index ||
             a->occupied!=b->occupied || a->service!=b->service?2u:0u)|
            (a->single!=b->single || a->confirm!=b->confirm || a->owner!=b->owner ||
             a->descriptor!=b->descriptor || a->model_vtable!=b->model_vtable?4u:0u)|
            (a->array!=b->array || a->capacity!=b->capacity || a->count!=b->count ||
             a->tag!=b->tag || memcmp(a->codes,b->codes,sizeof(a->codes))?8u:0u)|
            (a->d0!=b->d0?16u:0u);
    }
    /* Two individually coherent observations are not an atomic observation
     * of the native calls. A changed/incomplete pair stays UNKNOWN; it must
     * never diagnose a permission or turn a native FALSE into a success. */
    d->pair_state=d->seen==3u && d->before.state && d->after.state && !d->pair_changed;
}
static unsigned menu_mode_tls_bits(const MenuModeSample *s) {
    return ((s->tls_init&1u)?1u:0u)|(s->occupied?2u:0u)|(s->service?4u:0u);
}
static unsigned menu_mode_code_bits(const MenuModeSample *s) {
    return (s->codes[0]?1u:0u)|(s->codes[1]?2u:0u)|(s->codes[2]?4u:0u);
}
static unsigned menu_mode_diagnostic_format(const MenuModeDiagnostic *d,wchar_t *out,unsigned capacity) {
    if(!out || !capacity)return 0u;out[0]=0;
    if(!d || !d->active)return 0u;
    int n=swprintf(out,capacity,
        L"rules_mode_diagnostic seen=%u single=%u confirm=%u pair_state=%u changed=%u pre_state=%u pre_reason=%u pre_stage=%u pre_pass=%u pre_known=%u pre_block=%u pre_tls=%u pre_d0=%u pre_codes=%u post_state=%u post_reason=%u post_stage=%u post_pass=%u post_known=%u post_block=%u post_tls=%u post_d0=%u post_codes=%u",
        d->seen,d->single,d->confirm,d->pair_state,d->pair_changed,
        d->before.state,d->before.reason,d->before.stage,d->before.pass,d->before.known,d->before.block,
        menu_mode_tls_bits(&d->before),d->before.d0,menu_mode_code_bits(&d->before),
        d->after.state,d->after.reason,d->after.stage,d->after.pass,d->after.known,d->after.block,
        menu_mode_tls_bits(&d->after),d->after.d0,menu_mode_code_bits(&d->after));
    if(n<=0 || (unsigned)n>=capacity){out[0]=0;return 0u;}return (unsigned)n;
}
#endif

