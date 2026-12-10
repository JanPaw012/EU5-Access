/* Isolated DB67 Mode preflight. Not included by a production Core yet.
 * No allocation, logging, writes to game memory, or native fallback.
 * Every native callback must contain faults. Full event12/13 and ACK remain
 * the caller's separate responsibility; COMPLETE/enabled is not action success. */
#include "db67_mode.h"
#include <string.h>
_Static_assert(sizeof(uintptr_t)==8,"DB67 Mode requires Win64 pointers");
#ifndef DB67_MODE_BUTTON_VTABLE_RVA
#define DB67_MODE_BUTTON_VTABLE_RVA 0xCCF7358u
#endif
#define DB67_MODE_TLS_INDEX_LIMIT 4096u /* conservative adapter bound, not an OS layout claim */
typedef struct Db67ModeTls {
    uintptr_t teb,vector,block,context;
    uint32_t module_index;
    int32_t context_index;
    unsigned char initialized,occupied;
} Db67ModeTls;
typedef struct Db67ModeModel {
    uintptr_t pointer,vtable,owner,possible,valid;
    uint32_t primary;
} Db67ModeModel;
typedef struct Db67ModeDescriptor {
    uint32_t primary,kind,required;
    unsigned char tag,flags;
} Db67ModeDescriptor;
typedef struct Db67ModeBinding {
    uintptr_t button_vtable,manager,table;
    int32_t count;
    uint32_t lateral;
    Db67ModeModel model[2];
    Db67ModeDescriptor descriptor[DB67_MODE_MAX_DESCRIPTORS];
} Db67ModeBinding;
static int db67_mode_pointer(uintptr_t pointer) {
    return pointer>=0x10000u && pointer<=UINT64_C(0x00007fffffffffff);
}
static int db67_mode_read(const Db67ModeOps *ops,uintptr_t address,void *out,size_t size) {
    memset(out,0,size);
    return size && db67_mode_pointer(address) && size-1<=UINT64_C(0x00007fffffffffff)-address &&
        ops->read(ops->opaque,address,out,size);
}
static unsigned db67_mode_input(const Db67ModeOps *ops,const Db67ModeTarget *target,Db67ModeInput *input) {
    static const unsigned slot[3]={0x20,0x30,0x28};
    memset(input,0,sizeof(*input));
    if(!db67_mode_read(ops,target->image_base+DB67_MODE_INPUT_ROOT_RVA,&input->root,8)) return DB67_MODE_UNREADABLE;
    if(!db67_mode_pointer(input->root)) return DB67_MODE_INPUT_UNREADY;
    if(!db67_mode_read(ops,input->root+0x178,&input->backend,8)) return DB67_MODE_UNREADABLE;
    if(!db67_mode_pointer(input->backend)) return DB67_MODE_INPUT_UNREADY;
    if(!db67_mode_read(ops,input->backend,&input->vtable,8)) return DB67_MODE_UNREADABLE;
    if(input->vtable<target->image_base || input->vtable>=target->image_base+DB67_MODE_IMAGE_SIZE-0x38)
        return DB67_MODE_INPUT_UNREADY;
    for(unsigned i=0;i<3;++i) {
        if(!db67_mode_read(ops,input->vtable+slot[i],&input->method[i],8)) return DB67_MODE_UNREADABLE;
        if(input->method[i]<target->image_base || input->method[i]>=target->image_base+DB67_MODE_IMAGE_SIZE)
            return DB67_MODE_INPUT_UNREADY;
    }
    return ops->input_approved(ops->opaque,target,input)?DB67_MODE_REASON_NONE:DB67_MODE_INPUT_UNREADY;
}
static int db67_mode_input_equal(const Db67ModeInput *a,const Db67ModeInput *b) {
    return a->root==b->root && a->backend==b->backend && a->vtable==b->vtable &&
        a->method[0]==b->method[0] && a->method[1]==b->method[1] && a->method[2]==b->method[2];
}
static unsigned db67_mode_actor(const Db67ModeOps *ops,const Db67ModeTarget *target,uintptr_t *teb) {
    uint32_t thread=0; *teb=0;
    if(!ops->actor(ops->opaque,target,&thread,teb) || thread!=target->actor_thread ||
       !db67_mode_pointer(*teb)) return DB67_MODE_WRONG_ACTOR;
    return DB67_MODE_REASON_NONE;
}
static unsigned db67_mode_tls_snapshot(const Db67ModeOps *ops,const Db67ModeTarget *target,
                                      uintptr_t teb,Db67ModeTls *tls) {
    memset(tls,0,sizeof(*tls));tls->teb=teb;
    if(!db67_mode_pointer(teb))return DB67_MODE_TLS_UNREADY;
    if(!db67_mode_read(ops,target->image_base+DB67_MODE_TLS_INDEX_RVA,&tls->module_index,4) ||
       !db67_mode_read(ops,tls->teb+0x58,&tls->vector,8)) return DB67_MODE_UNREADABLE;
    if(tls->module_index>=DB67_MODE_TLS_INDEX_LIMIT || !db67_mode_pointer(tls->vector))
        return DB67_MODE_TLS_UNREADY;
    if(!db67_mode_read(ops,tls->vector+(uintptr_t)tls->module_index*8,&tls->block,8)) return DB67_MODE_UNREADABLE;
    if(!db67_mode_pointer(tls->block)) return DB67_MODE_TLS_UNREADY;
    if(!db67_mode_read(ops,tls->block+0xDD0,&tls->initialized,1) ||
       !db67_mode_read(ops,tls->block+0xDC8,&tls->context_index,4)) return DB67_MODE_UNREADABLE;
    if(!tls->initialized || tls->context_index<0 || tls->context_index>=16) return DB67_MODE_TLS_UNREADY;
    uintptr_t record=target->image_base+DB67_MODE_REGISTRY_RVA+(uintptr_t)tls->context_index*0x10;
    /* An unoccupied record can retain an old pointer: never consume it. */
    if(!db67_mode_read(ops,record+8,&tls->occupied,1)) return DB67_MODE_UNREADABLE;
    if(tls->occupied!=1) return DB67_MODE_TLS_UNREADY;
    if(!db67_mode_read(ops,record,&tls->context,8)) return DB67_MODE_UNREADABLE;
    if(!db67_mode_pointer(tls->context)) return DB67_MODE_TLS_UNREADY;
    return DB67_MODE_REASON_NONE;
}
static unsigned db67_mode_tls(const Db67ModeOps *ops,const Db67ModeTarget *target,Db67ModeTls *tls) {
    uintptr_t teb=0;
    unsigned reason=db67_mode_actor(ops,target,&teb);
    if(reason){memset(tls,0,sizeof(*tls));return reason;}
    return db67_mode_tls_snapshot(ops,target,teb,tls);
}
static int db67_mode_tls_equal(const Db67ModeTls *a,const Db67ModeTls *b) {
    return a->teb==b->teb && a->vector==b->vector && a->block==b->block && a->context==b->context &&
        a->module_index==b->module_index && a->context_index==b->context_index &&
        a->initialized==b->initialized && a->occupied==b->occupied;
}
static unsigned db67_mode_model(const Db67ModeOps *ops,const Db67ModeTarget *target,
                               uintptr_t pointer,Db67ModeModel *model) {
    memset(model,0,sizeof(*model)); model->pointer=pointer;
    if(!pointer) return DB67_MODE_REASON_NONE;
    if(!db67_mode_pointer(pointer)) return DB67_MODE_BINDING_INVALID;
    if(!db67_mode_read(ops,pointer,&model->vtable,8)) return DB67_MODE_UNREADABLE;
    if(model->vtable!=target->image_base+DB67_MODE_ACTION_VTABLE_RVA) return DB67_MODE_BINDING_INVALID;
    if(!db67_mode_read(ops,pointer+0x10,&model->owner,8) ||
       !db67_mode_read(ops,pointer+0x18,&model->primary,4) ||
       !db67_mode_read(ops,model->vtable+0x80,&model->possible,8) ||
       !db67_mode_read(ops,model->vtable+0x90,&model->valid,8)) return DB67_MODE_UNREADABLE;
    if(model->owner!=target->button || model->primary!=0 ||
       model->possible!=target->image_base+DB67_MODE_POSSIBLE_RVA ||
       model->valid!=target->image_base+DB67_MODE_VALID_RVA) return DB67_MODE_BINDING_INVALID;
    return DB67_MODE_REASON_NONE;
}
static unsigned db67_mode_binding(const Db67ModeOps *ops,const Db67ModeTarget *target,Db67ModeBinding *binding) {
    uintptr_t single=0,confirm=0; unsigned reason;
    memset(binding,0,sizeof(*binding));
    if(!db67_mode_read(ops,target->button,&binding->button_vtable,8)) return DB67_MODE_UNREADABLE;
    if(binding->button_vtable!=target->image_base+DB67_MODE_BUTTON_VTABLE_RVA) return DB67_MODE_BINDING_INVALID;
    if(!db67_mode_read(ops,target->button+DB67_MODE_BUTTON_MANAGER_OFFSET,&binding->manager,8)) return DB67_MODE_UNREADABLE;
    if(binding->manager!=target->manager) return DB67_MODE_BINDING_INVALID;
    if(!db67_mode_read(ops,target->manager+0x88,&single,8) ||
       !db67_mode_read(ops,target->manager+0x10,&confirm,8) ||
       !db67_mode_read(ops,target->manager+0xA0,&binding->lateral,4)) return DB67_MODE_UNREADABLE;
    if(single!=target->single_model || confirm!=target->confirm_model) return DB67_MODE_BINDING_INVALID;
    if((reason=db67_mode_model(ops,target,single,&binding->model[0])) ||
       (reason=db67_mode_model(ops,target,confirm,&binding->model[1]))) return reason;
    if(!db67_mode_read(ops,target->button+DB67_MODE_DESCRIPTOR_COUNT_OFFSET,&binding->count,4)) return DB67_MODE_UNREADABLE;
    if(binding->count<0 || binding->count>(int32_t)DB67_MODE_MAX_DESCRIPTORS) return DB67_MODE_DESCRIPTOR_INVALID;
    if(!db67_mode_read(ops,target->button+DB67_MODE_DESCRIPTOR_POINTER_OFFSET,&binding->table,8)) return DB67_MODE_UNREADABLE;
    if(binding->count && !db67_mode_pointer(binding->table)) return DB67_MODE_DESCRIPTOR_INVALID;
    /* Validate every record reachable by the reverse scan, not just a match.
     * No capacity+A08 hypothesis and no dynamic/tag1 payload is read. */
    for(int32_t i=0;i<binding->count;++i) {
        uintptr_t record=binding->table+(uintptr_t)i*DB67_MODE_DESCRIPTOR_STRIDE;
        Db67ModeDescriptor *descriptor=&binding->descriptor[i];
        if(!db67_mode_read(ops,record+0x268,&descriptor->tag,1)) return DB67_MODE_UNREADABLE;
        if(descriptor->tag!=0) return DB67_MODE_DESCRIPTOR_UNSUPPORTED;
        if(!db67_mode_read(ops,record+0xB4,&descriptor->primary,4) ||
           !db67_mode_read(ops,record+0xB8,&descriptor->kind,4) ||
           !db67_mode_read(ops,record+0xBC,&descriptor->required,4) ||
           !db67_mode_read(ops,record+0xD0,&descriptor->flags,1)) return DB67_MODE_UNREADABLE;
        /* Initial public family: two primary channels, two modes, native mask bits1/2/4. */
        if(descriptor->primary>1 || descriptor->kind>1 || (descriptor->required&~7u))
            return DB67_MODE_DESCRIPTOR_INVALID;
    }
    return DB67_MODE_REASON_NONE;
}
static int db67_mode_model_equal(const Db67ModeModel *a,const Db67ModeModel *b) {
    return a->pointer==b->pointer && a->vtable==b->vtable && a->owner==b->owner &&
        a->possible==b->possible && a->valid==b->valid && a->primary==b->primary;
}
static int db67_mode_binding_equal(const Db67ModeBinding *a,const Db67ModeBinding *b) {
    if(a->button_vtable!=b->button_vtable || a->manager!=b->manager || a->table!=b->table ||
       a->count!=b->count || a->lateral!=b->lateral) return 0;
    for(unsigned i=0;i<2;++i) if(!db67_mode_model_equal(&a->model[i],&b->model[i])) return 0;
    for(int32_t i=0;i<a->count;++i) {
        const Db67ModeDescriptor *x=&a->descriptor[i],*y=&b->descriptor[i];
        if(x->primary!=y->primary || x->kind!=y->kind || x->required!=y->required ||
           x->tag!=y->tag || x->flags!=y->flags) return 0;
    }
    return 1;
}
static unsigned db67_mode_guard(const Db67ModeOps *ops,const Db67ModeTarget *target,
                               const Db67ModeTls *tls,const Db67ModeBinding *binding,const Db67ModeInput *input) {
    Db67ModeTls now_tls; Db67ModeBinding now_binding; Db67ModeInput now_input; unsigned reason; uintptr_t final_teb=0;
    if((reason=db67_mode_tls(ops,target,&now_tls))) return reason;
    if(!db67_mode_tls_equal(tls,&now_tls)) return DB67_MODE_TLS_CHANGED;
    if((reason=db67_mode_binding(ops,target,&now_binding))) return reason;
    if(!db67_mode_binding_equal(binding,&now_binding)) return DB67_MODE_BINDING_CHANGED;
    if((reason=db67_mode_input(ops,target,&now_input))) return reason;
    if(!db67_mode_input_equal(input,&now_input)) return DB67_MODE_INPUT_CHANGED;
    if((reason=db67_mode_actor(ops,target,&final_teb))) return reason;
    if(final_teb!=tls->teb) return DB67_MODE_TLS_CHANGED;
    return DB67_MODE_REASON_NONE;
}
static Db67ModeResult db67_mode_check(const Db67ModeOps *ops,const Db67ModeTarget *target,
                                    unsigned primary,unsigned kind) {
    Db67ModeResult result={0}; Db67ModeTls tls; Db67ModeBinding binding; Db67ModeInput input_binding;
    uintptr_t gui=0; uint32_t input=0,context[4]={0}; unsigned char value=0,blocked=0;
    unsigned reason; result.reason=DB67_MODE_ARGUMENT;
    if(!ops || !target || !ops->read || !ops->actor || !ops->current_gui || !ops->input_mask ||
       !ops->predicate || !ops->input_approved || primary!=0 || kind>1 || !db67_mode_pointer(target->image_base) ||
       target->image_base>UINT64_C(0x00007fffffffffff)-DB67_MODE_IMAGE_SIZE ||
       !db67_mode_pointer(target->button) || !db67_mode_pointer(target->manager) ||
       !target->actor_window || !target->actor_thread ||
       !((target->entry_id==8 && target->credits_back==0) ||
         (target->entry_id==16 && target->credits_back==1)
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
         || (s67_settings_action(target->entry_id) && !target->credits_back)
#endif
       )) return result;
    if(target->family!=DB67_MODE_STATIC_TAG0) {result.reason=DB67_MODE_FAMILY_UNCONFIRMED;return result;}
    if((reason=db67_mode_tls(ops,target,&tls)) || (reason=db67_mode_binding(ops,target,&binding)) ||
       (reason=db67_mode_input(ops,target,&input_binding)) ||
       (reason=db67_mode_guard(ops,target,&tls,&binding,&input_binding))) {result.reason=reason;return result;}
    ++result.native_calls;
    if(!ops->current_gui(ops->opaque,target->image_base+DB67_MODE_CURRENT_GUI_RVA,&gui)) goto native_failure;
    if((reason=db67_mode_guard(ops,target,&tls,&binding,&input_binding))) goto refused;
    if(!gui) {result.status=DB67_MODE_COMPLETE;result.reason=DB67_MODE_NO_CURRENT_GUI;return result;}
    if(gui!=tls.context) {reason=DB67_MODE_CURRENT_GUI_CHANGED;goto refused;}
    ++result.native_calls;
    if(!ops->input_mask(ops->opaque,target->image_base+DB67_MODE_INPUT_MASK_RVA,&input)) goto native_failure;
    if((reason=db67_mode_guard(ops,target,&tls,&binding,&input_binding))) goto refused;
    if(input&~7u) {reason=DB67_MODE_INPUT_INVALID;goto refused;}
    context[0]=primary;context[1]=kind;context[2]=input;context[3]=binding.lateral;
    /* Preserve CE0110 order: CurrentGUI, native mask, context/model, block,
     * possible, valid. Rechecks add no native operation and never call Mode
     * recursively or synthesize a native enabled result from flags. */
    if(!db67_mode_read(ops,target->image_base+DB67_MODE_GLOBAL_BLOCK_RVA,&blocked,1)) {
        reason=DB67_MODE_UNREADABLE;goto refused;
    }
    if(blocked) {result.status=DB67_MODE_COMPLETE;result.reason=DB67_MODE_GLOBAL_BLOCKED;return result;}
    if(!binding.model[kind].pointer) {result.status=DB67_MODE_COMPLETE;result.reason=DB67_MODE_MODEL_ABSENT;return result;}
    for(unsigned predicate=0;predicate<2;++predicate) {
        if((reason=db67_mode_guard(ops,target,&tls,&binding,&input_binding))) goto refused;
        if(!db67_mode_read(ops,target->image_base+DB67_MODE_GLOBAL_BLOCK_RVA,&blocked,1)) {
            reason=DB67_MODE_UNREADABLE;goto refused;
        }
        if(blocked) {result.status=DB67_MODE_COMPLETE;result.reason=DB67_MODE_GLOBAL_BLOCKED;return result;}
        uintptr_t dispatch_teb=0;
        if((reason=db67_mode_actor(ops,target,&dispatch_teb))) goto refused;
        if(dispatch_teb!=tls.teb) {reason=DB67_MODE_TLS_CHANGED;goto refused;}
        value=0; ++result.native_calls; ++result.predicate_calls;
        if(!ops->predicate(ops->opaque,predicate?binding.model[kind].valid:binding.model[kind].possible,
                           binding.model[kind].pointer,context,&value)) goto native_failure;
        if((reason=db67_mode_guard(ops,target,&tls,&binding,&input_binding))) goto refused;
        if(context[0]!=primary || context[1]!=kind || context[2]!=input || context[3]!=binding.lateral) {
            reason=DB67_MODE_BINDING_CHANGED;goto refused;
        }
        if(!value) {result.status=DB67_MODE_COMPLETE;result.reason=DB67_MODE_PREDICATE_FALSE;return result;}
    }
    if(!db67_mode_read(ops,target->image_base+DB67_MODE_GLOBAL_BLOCK_RVA,&blocked,1)) {
        reason=DB67_MODE_UNREADABLE;goto refused;
    }
    if(blocked) {result.status=DB67_MODE_COMPLETE;result.reason=DB67_MODE_GLOBAL_BLOCKED;return result;}
    uintptr_t completed_teb=0;
    if((reason=db67_mode_actor(ops,target,&completed_teb))) goto refused;
    if(completed_teb!=tls.teb) {reason=DB67_MODE_TLS_CHANGED;goto refused;}
    result.status=DB67_MODE_COMPLETE;result.reason=DB67_MODE_REASON_NONE;result.enabled=1;return result;
refused:
    result.reason=reason;return result;
native_failure:
    result.status=DB67_MODE_FAULT;result.reason=DB67_MODE_NATIVE_FAILURE;return result;
}
