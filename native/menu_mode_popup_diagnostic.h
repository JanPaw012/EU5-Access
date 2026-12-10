#ifndef EU5ACCESS_MENU_MODE_POPUP_DIAGNOSTIC
#define EU5ACCESS_MENU_MODE_POPUP_DIAGNOSTIC
/* Optional TELEMETRY after RulesClose Mode refusal, not an admission check.
 * Ghidra C450D0/C42E40 establishes the exact lobby
 * owner vector; CDEA60/DA9F20/DAA250 establish the popup identity. This small
 * subset deliberately does not prove DialogConfig/window membership, native
 * visibility, top layer, input recipient, OnDecline binding or permission.
 *
 * One private dependency set, two final rereads, no scope across Mode. The
 * caller supplies the refused request's manager/context only for equality.
 * Current globals are read afresh. Count>2 is coherent CAPPED, never absence.
 * No tree, canvas, strings, profile, callback payload, native call or write.
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <wchar.h>
#define MMP_RANGES 48u
#define MMP_BYTES 384u
#define MMP_MS 3u
#define MMP_ENTRIES 2u
enum {MMP_OK=0,MMP_INACTIVE,MMP_INPUT,MMP_READ,MMP_SHAPE,MMP_LIMIT,
    MMP_MUTATION,MMP_DEADLINE,MMP_REENTRANT,MMP_BLOCK_CLEARED,MMP_CAPPED};
enum {MMP_STAGE_NONE=0,MMP_STAGE_BLOCK,MMP_STAGE_IDLER,MMP_STAGE_GFX,
    MMP_STAGE_HANDLER,MMP_STAGE_OWNER,MMP_STAGE_LIST,MMP_STAGE_MODEL,
    MMP_STAGE_WINDOW,MMP_STAGE_CONTEXT,MMP_STAGE_FINAL};
typedef struct MmpOps {
    int (*read)(void *,uintptr_t,void *,size_t);
    uint32_t (*clock)(void *);
    void *opaque;
} MmpOps;
typedef struct MmpTarget {
    uintptr_t base,request_manager,request_context;
    uint32_t image_size;
    unsigned mode_refused;
} MmpTarget;
typedef struct MmpEntry {
    uintptr_t model,vtable,secondary,tertiary,self,manager,manager_vtable;
    uintptr_t window,window_vtable,context,root;
    uint16_t frame;
    unsigned char completed,processing;
    unsigned typed,manager_matches_request,context_matches_request;
} MmpEntry;
typedef struct MmpSample {
    uintptr_t idler,idler_vtable,gfx,gfx_vtable,handler_raw,handler_raw_vtable;
    uintptr_t handler,handler_vtable,handler_secondary,owner,array;
    uint32_t capacity,count,phase;
    MmpEntry entry[MMP_ENTRIES];
    unsigned active,complete,reason,stage,pass,index,owner_known,scanned,typed,foreign;
    unsigned reads,ranges,bytes;
    uint32_t elapsed_ms;
    unsigned char block;
} MmpSample;
typedef struct MmpRange {uintptr_t at;unsigned size,offset;} MmpRange;
typedef struct MmpScope {
    const MmpOps *ops;MmpRange range[MMP_RANGES];unsigned char bytes[MMP_BYTES];
    unsigned count,used,reads,reason,pass;uint32_t start;
} MmpScope;
static _Thread_local unsigned mmp_sampling;
static int mmp_pointer(uintptr_t at,size_t size) {
    return at>=0x10000u && size && at<=UINT64_C(0x00007FFFFFFFFFFF)-size;
}
static int mmp_shape(MmpScope *s){s->reason=MMP_SHAPE;return 0;}
static int mmp_time(MmpScope *s) {
    if((uint32_t)(s->ops->clock(s->ops->opaque)-s->start)>=MMP_MS) {
        s->reason=MMP_DEADLINE;return 0;
    }
    return 1;
}
static int mmp_read(MmpScope *s,uintptr_t at,void *out,unsigned size) {
    if(!out || !size || size>16u || !mmp_pointer(at,size)){s->reason=MMP_INPUT;return 0;}
    if(!mmp_time(s))return 0;
    for(unsigned i=0;i<s->count;++i)if(s->range[i].at==at && s->range[i].size==size) {
        memcpy(out,s->bytes+s->range[i].offset,size);return 1;
    }
    if(s->count==MMP_RANGES || size>MMP_BYTES-s->used){s->reason=MMP_LIMIT;return 0;}
    unsigned char fresh[16]={0};++s->reads;
    if(!s->ops->read(s->ops->opaque,at,fresh,size)) {
        memset(fresh,0,sizeof(fresh));s->reason=MMP_READ;return 0;
    }
    if(!mmp_time(s)){memset(fresh,0,sizeof(fresh));return 0;}
    s->range[s->count++]=(MmpRange){at,size,s->used};
    memcpy(s->bytes+s->used,fresh,size);memcpy(out,fresh,size);s->used+=size;
    memset(fresh,0,sizeof(fresh));return 1;
}
static int mmp_finish(MmpScope *s) {
    unsigned char fresh[16]={0};int okay=1;
    for(unsigned pass=1u;pass<=2u;++pass)for(unsigned i=0;i<s->count;++i) {
        const MmpRange *r=&s->range[i];
        if(!mmp_time(s)){s->pass=pass;okay=0;goto done;}
        ++s->reads;
        if(!s->ops->read(s->ops->opaque,r->at,fresh,r->size) ||
           memcmp(fresh,s->bytes+r->offset,r->size)) {
            s->reason=MMP_MUTATION;s->pass=pass;okay=0;goto done;
        }
        if(!mmp_time(s)){s->pass=pass;okay=0;goto done;}
    }
done:memset(fresh,0,sizeof(fresh));return okay && s->count;
}
static int mmp_entry_fields(MmpScope *s,const MmpTarget *t,MmpSample *out,MmpEntry *e) {
    out->stage=MMP_STAGE_MODEL;
    if(!mmp_pointer(e->model,0x118u))return mmp_shape(s);
    if(!mmp_read(s,e->model,&e->vtable,8u))return 0;
    if(e->vtable<t->base || e->vtable-t->base>=t->image_size || (e->vtable&7u))return mmp_shape(s);
    if(e->vtable!=t->base+0x630A140u){++out->foreign;return 1;}
    if(!mmp_read(s,e->model+0x10u,&e->secondary,8u) ||
       !mmp_read(s,e->model+0x20u,&e->tertiary,8u) ||
       !mmp_read(s,e->model+0x70u,&e->self,8u) ||
       !mmp_read(s,e->model+0x110u,&e->manager,8u))return 0;
    if(e->secondary!=t->base+0x62FD5D0u || e->tertiary!=t->base+0x62F5DA0u ||
       e->self!=e->model || !mmp_pointer(e->manager,8u))return mmp_shape(s);
    if(!mmp_read(s,e->manager,&e->manager_vtable,8u) ||
       !mmp_read(s,e->model+0xC8u,&e->completed,1u) ||
       !mmp_read(s,e->model+0x38u,&e->window,8u))return 0;
    if(e->manager_vtable!=t->base+0x62FA988u || e->completed>1u ||
       !mmp_pointer(e->window,0xE8u))return mmp_shape(s);
    out->stage=MMP_STAGE_WINDOW;
    if(!mmp_read(s,e->window,&e->window_vtable,8u) ||
       !mmp_read(s,e->window+0xE0u,&e->context,8u))return 0;
    if(e->window_vtable!=t->base+0x6565C10u || !mmp_pointer(e->context,0x4C6u))return mmp_shape(s);
    out->stage=MMP_STAGE_CONTEXT;
    if(!mmp_read(s,e->context+0xD8u,&e->root,8u) ||
       !mmp_read(s,e->context+0x168u,&e->processing,1u) ||
       !mmp_read(s,e->context+0x4C4u,&e->frame,2u))return 0;
    if(!mmp_pointer(e->root,1u))return mmp_shape(s);
    e->typed=1u;e->manager_matches_request=e->manager==t->request_manager;
    e->context_matches_request=e->context==t->request_context;++out->typed;return 1;
}
static int mmp_fields(MmpScope *s,const MmpTarget *t,MmpSample *out) {
    out->stage=MMP_STAGE_BLOCK;
    if(!mmp_read(s,t->base+0x83570CCu,&out->block,1u))return 0;
    if(out->block>1u)return mmp_shape(s);
    if(!out->block){s->reason=MMP_BLOCK_CLEARED;return 1;}
    out->stage=MMP_STAGE_IDLER;
    if(!mmp_read(s,t->base+0x83823E0u,&out->idler,8u))return 0;
    if(!mmp_pointer(out->idler,0x18u))return mmp_shape(s);
    if(!mmp_read(s,out->idler,&out->idler_vtable,8u) ||
       !mmp_read(s,out->idler+0x10u,&out->gfx,8u))return 0;
    if(out->idler_vtable!=t->base+0x62DBCF0u || !mmp_pointer(out->gfx,0x78u))return mmp_shape(s);
    out->stage=MMP_STAGE_GFX;
    if(!mmp_read(s,out->gfx,&out->gfx_vtable,8u) ||
       !mmp_read(s,out->gfx+0x70u,&out->handler_raw,8u))return 0;
    if(out->gfx_vtable!=t->base+0x62DEFB8u || !mmp_pointer(out->handler_raw,8u))return mmp_shape(s);
    out->stage=MMP_STAGE_HANDLER;
    if(!mmp_read(s,out->handler_raw,&out->handler_raw_vtable,8u))return 0;
    if(out->handler_raw_vtable==t->base+0x62D21D8u)out->handler=out->handler_raw;
    else if(out->handler_raw_vtable==t->base+0x62EB0D0u && out->handler_raw>=0x10040u)
        out->handler=out->handler_raw-0x40u;
    else return mmp_shape(s);
    if(!mmp_pointer(out->handler,0x48u))return mmp_shape(s);
    if(!mmp_read(s,out->handler,&out->handler_vtable,8u) ||
       !mmp_read(s,out->handler+0x40u,&out->handler_secondary,8u) ||
       !mmp_read(s,out->handler+8u,&out->phase,4u))return 0;
    if(out->handler_vtable!=t->base+0x62D21D8u || out->handler_secondary!=t->base+0x62EB0D0u ||
       out->phase!=1u)return mmp_shape(s);
    out->stage=MMP_STAGE_OWNER;
    if(!mmp_read(s,out->gfx+0x40u,&out->owner,8u))return 0;
    if(!mmp_pointer(out->owner,0x20u))return mmp_shape(s);
    out->stage=MMP_STAGE_LIST;unsigned char vector[16]={0};
    if(!mmp_read(s,out->owner+8u,vector,16u))return 0;
    memcpy(&out->array,vector,8u);memcpy(&out->capacity,vector+8u,4u);memcpy(&out->count,vector+12u,4u);
    if(out->count>4096u || out->capacity<out->count || out->capacity>4096u ||
       (out->count && !mmp_pointer(out->array,(size_t)out->count*8u)))return mmp_shape(s);
    out->owner_known=1u;
    if(out->count>MMP_ENTRIES){s->reason=MMP_CAPPED;return 1;}
    for(unsigned i=0;i<out->count;++i) {
        out->index=i;MmpEntry *e=&out->entry[i];
        if(!mmp_read(s,out->array+(uintptr_t)i*8u,&e->model,8u))return 0;
        for(unsigned j=0;j<i;++j)if(e->model==out->entry[j].model)return mmp_shape(s);
        if(!mmp_entry_fields(s,t,out,e))return 0;
        ++out->scanned;
    }
    return 1;
}
static void mmp_sample(const MmpOps *ops,const MmpTarget *target,MmpSample *out) {
    if(!out)return;memset(out,0,sizeof(*out));
    if(!ops || !ops->read || !ops->clock || !target){out->reason=MMP_INPUT;return;}
    if(!target->mode_refused){out->reason=MMP_INACTIVE;return;}
    out->active=1u;
    if(mmp_sampling){out->reason=MMP_REENTRANT;return;}
    MmpTarget t=*target;
    if(!mmp_pointer(t.base,t.image_size) || t.image_size<0x83823E8u ||
       !mmp_pointer(t.request_manager,8u) || !mmp_pointer(t.request_context,8u)) {out->reason=MMP_INPUT;return;}
    mmp_sampling=1u;MmpScope scope={0};scope.ops=ops;scope.start=ops->clock(ops->opaque);
    int valid=mmp_fields(&scope,&t,out);
    unsigned stage=out->stage,index=out->index;
    if(valid){out->stage=MMP_STAGE_FINAL;valid=mmp_finish(&scope);stage=out->stage;}
    if(t.base!=target->base || t.request_manager!=target->request_manager ||
       t.request_context!=target->request_context || t.image_size!=target->image_size ||
       t.mode_refused!=target->mode_refused){valid=0;scope.reason=MMP_MUTATION;}
    if(!valid){memset(out,0,sizeof(*out));out->active=1u;out->stage=stage;out->index=index;}
    else {out->complete=1u;out->stage=MMP_STAGE_NONE;}
    out->reason=scope.reason;out->pass=scope.pass;out->reads=scope.reads;
    out->ranges=scope.count;out->bytes=scope.used;out->elapsed_ms=ops->clock(ops->opaque)-scope.start;
    memset(&scope,0,sizeof(scope));mmp_sampling=0u;
}
static unsigned mmp_format(const MmpSample *s,wchar_t *out,unsigned capacity) {
    if(!out || !capacity)return 0u;out[0]=0;if(!s || !s->active)return 0u;
    int n=swprintf(out,capacity,
        L"rules_popup_diagnostic complete=%u reason=%u stage=%u pass=%u index=%u block=%u owner_known=%u count=%u scanned=%u typed=%u foreign=%u e0_type=%u e0_done=%u e0_manager=%u e0_context=%u e0_busy=%u e1_type=%u e1_done=%u e1_manager=%u e1_context=%u e1_busy=%u reads=%u ranges=%u bytes=%u elapsed_ms=%u activation_proof=0",
        s->complete,s->reason,s->stage,s->pass,s->index,s->block,s->owner_known,s->count,s->scanned,s->typed,s->foreign,
        s->entry[0].typed,s->entry[0].completed,s->entry[0].manager_matches_request,
        s->entry[0].context_matches_request,(s->entry[0].processing&8u)!=0u,
        s->entry[1].typed,s->entry[1].completed,s->entry[1].manager_matches_request,
        s->entry[1].context_matches_request,(s->entry[1].processing&8u)!=0u,
        s->reads,s->ranges,s->bytes,s->elapsed_ms);
    if(n<=0 || (unsigned)n>=capacity){out[0]=0;return 0u;}return (unsigned)n;
}
#endif
