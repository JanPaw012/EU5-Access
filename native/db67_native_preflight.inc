/* Bounded metadata only. No process APIs, native calls, keys or payload reads. */
#include "db67_native_preflight.h"
#include <string.h>
_Static_assert(sizeof(uintptr_t)==8,"DB67 native metadata requires x64");
typedef struct DnpRange {uintptr_t at;size_t size;unsigned char bytes[16];} DnpRange;
typedef struct DnpLedger {
    const Db67NativeReadOps *ops;DnpRange ranges[DB67_NATIVE_MAX_RANGES];unsigned count,reason;
} DnpLedger;
static int dnp_pointer(uintptr_t p) {return p>=0x10000u && p<=UINT64_C(0x00007fffffffffff);}
static int dnp_fail(DnpLedger *l,unsigned reason){if(!l->reason)l->reason=reason;return 0;}
static int dnp_raw(DnpLedger *l,uintptr_t at,void *out,size_t n) {
    memset(out,0,n);
    if(!n || n>16u || !dnp_pointer(at) || n-1u>UINT64_C(0x00007fffffffffff)-at ||
       !l->ops->read(l->ops->opaque,at,out,n)) {
        memset(out,0,n);return dnp_fail(l,DB67_NATIVE_UNREADABLE);
    }return 1;
}
static int dnp_read(DnpLedger *l,uintptr_t at,void *out,size_t n) {
    unsigned char bytes[16];
    if(!n || n>16u || l->count>=DB67_NATIVE_MAX_RANGES)return dnp_fail(l,DB67_NATIVE_BUDGET);
    if(!dnp_raw(l,at,bytes,n))return 0;
    DnpRange *r=&l->ranges[l->count++];r->at=at;r->size=n;memcpy(r->bytes,bytes,n);memcpy(out,bytes,n);return 1;
}
static int dnp_final(DnpLedger *l) {
    unsigned char bytes[16];
    for(unsigned pass=0;pass<2;++pass) {
        for(unsigned j=0;j<l->count;++j) {
            const DnpRange *r=&l->ranges[pass?j:l->count-1u-j];
            if(!dnp_raw(l,r->at,bytes,r->size))return 0;
            if(memcmp(r->bytes,bytes,r->size))return dnp_fail(l,DB67_NATIVE_CHANGED);
        }
    }
    return 1;
}
static int dnp_base(uintptr_t base) {
    return dnp_pointer(base) && base<=UINT64_C(0x00007fffffffffff)-DB67_MODE_IMAGE_SIZE;
}
static int dnp_image(uintptr_t base,uintptr_t at,size_t n) {
    return n && n<=DB67_MODE_IMAGE_SIZE && at>=base && at-base<=DB67_MODE_IMAGE_SIZE-n;
}
static int dnp_vector(DnpLedger *l,uintptr_t at,Db67NativeVector *out,unsigned limit,unsigned stride) {
    unsigned char bytes[16];if(!dnp_read(l,at,bytes,16))return 0;
    memcpy(&out->array,bytes,8);memcpy(&out->capacity,bytes+8,4);memcpy(&out->count,bytes+12,4);
    if(out->count<0 || out->capacity<out->count || (unsigned)out->capacity>limit ||
       (out->count && (!dnp_pointer(out->array) ||
        (uint64_t)(unsigned)out->count*stride-1u>UINT64_C(0x00007fffffffffff)-out->array)))
        return dnp_fail(l,DB67_NATIVE_VECTOR_BOUNDS);
    return 1;
}
static int dnp_policy(DnpLedger *l,uintptr_t base,Db67NativePolicy *p) {
    if(!dnp_read(l,base+DB67_NATIVE_POLICY_GLOBAL_RVA,&p->pointer,8))return 0;
    if(!dnp_pointer(p->pointer))return dnp_fail(l,DB67_NATIVE_POLICY_IDENTITY);
    if(!dnp_read(l,p->pointer,&p->vtable,8) || !dnp_read(l,p->pointer+8,&p->secondary,8))return 0;
    if(p->vtable!=base+DB67_NATIVE_POLICY_VTABLE_RVA || p->secondary!=base+DB67_NATIVE_POLICY_SECONDARY_RVA)
        return dnp_fail(l,DB67_NATIVE_POLICY_IDENTITY);
    if(!dnp_read(l,p->pointer+0xE8,&p->value_tag,8) || !dnp_vector(l,p->pointer+0x198,&p->options,64u,4u))return 0;
    p->index_pointer=p->pointer+0xF0;
    if((p->value_tag&1u) && !dnp_read(l,p->pointer+0xF0,&p->index_pointer,8))return 0;
    if(!dnp_pointer(p->index_pointer))return dnp_fail(l,DB67_NATIVE_POLICY_INDEX);
    if(!dnp_read(l,p->index_pointer,&p->index,4))return 0;
    if(p->index<0 || p->index>=p->options.count)return dnp_fail(l,DB67_NATIVE_POLICY_INDEX);
    if(!dnp_read(l,p->options.array+(uintptr_t)p->index*4u,&p->value,4))return 0;
    return (p->value>=0 && p->value<=1) || dnp_fail(l,DB67_NATIVE_POLICY_VARIANT);
}
static int dnp_cache(DnpLedger *l,const Db67NativeWidgetTarget *t,Db67NativeCache *c) {
    c->animation_index=-1;
    if(!dnp_read(l,t->widget+0x244,&c->widget_index,4) || !dnp_read(l,t->context+0xC8,&c->pointer,8))return 0;
    if(!c->pointer)return 1;
    if(!dnp_pointer(c->pointer))return dnp_fail(l,DB67_NATIVE_IDENTITY);
    if(!dnp_read(l,t->image_base+DB67_NATIVE_CACHE_LOCK_RVA,&c->lock_word,4))return 0;
    if(c->lock_word&1u)return dnp_fail(l,DB67_NATIVE_CACHE_BUSY);
    if(!dnp_vector(l,c->pointer+0x88,&c->widgets,1048576u,0x70u) ||
       !dnp_vector(l,c->pointer+8,&c->animations,1048576u,0x2A8u))return 0;
    if(c->widget_index==-1 || !c->widgets.array)return 1;
    if(c->widget_index<0 || c->widget_index>=c->widgets.count)return dnp_fail(l,DB67_NATIVE_CACHE_WIDGET_INDEX);
    if(!dnp_read(l,c->widgets.array+(uintptr_t)c->widget_index*0x70u+0x2Cu,&c->animation_index,4))return 0;
    if(c->animation_index==-1)return 1;
    if(c->animation_index<0 || c->animation_index>=c->animations.count)return dnp_fail(l,DB67_NATIVE_CACHE_ANIMATION_INDEX);
    if(!dnp_read(l,c->animations.array+(uintptr_t)c->animation_index*0x2A8u+0x2A0u,&c->excluded,1))return 0;
    c->mapped=1;return 1;
}
static int dnp_widget(DnpLedger *l,const Db67NativeWidgetTarget *t,Db67NativeWidgetMetadata *w) {
    uintptr_t vt=0,context=0;w->binding=*t;
    if(!dnp_read(l,t->widget,&vt,8) || !dnp_read(l,t->widget+0xE0,&context,8))return 0;
    if(vt!=t->vtable || context!=t->context)return dnp_fail(l,DB67_NATIVE_IDENTITY);
    if(!dnp_read(l,vt+0x58,&w->method58,8))return 0;
    if(!dnp_image(t->image_base,w->method58,1))return dnp_fail(l,DB67_NATIVE_IDENTITY);
    if(!dnp_read(l,t->widget+0xD0,&w->material,8))return 0;
    if(w->material) {
        if(!dnp_read(l,w->material,&w->material_vtable,8))return 0;
        if(!dnp_image(t->image_base,w->material_vtable,0x38))return dnp_fail(l,DB67_NATIVE_MATERIAL_METADATA);
        if(!dnp_read(l,w->material_vtable+0x30,&w->material_method30,8))return 0;
        if(!dnp_image(t->image_base,w->material_method30,1))return dnp_fail(l,DB67_NATIVE_MATERIAL_METADATA);
        if((w->material_vtable==t->image_base+DB67_NATIVE_FRAMED_MATERIAL_RVA ||
            w->material_vtable==t->image_base+DB67_NATIVE_PUSH_MATERIAL_RVA
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
            /* CPdxGuiGfxTypeTogglePushButton shares exact Contains and mask. */
            || w->material_vtable==t->image_base+0xCD37928u
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
            || (vt==t->image_base+S67_PICK_CHECK_RVA &&
                (w->material_vtable==t->image_base+0xD059D68u || w->material_vtable==t->image_base+0xCD3D778u))
#endif
            ) &&
           w->material_method30==t->image_base+DB67_NATIVE_MATERIAL_CONTAINS_RVA) {
            if(!dnp_read(l,w->material+0x238,&w->material_mask238,8))return 0;
            w->material_mask_observed=1;
        }
    }return dnp_cache(l,t,&w->cache);
}
static int dnp_callback(DnpLedger *l,uintptr_t base,uintptr_t pointer,Db67NativeCallback *c) {
    c->pointer=pointer;if(!pointer)return 1;
    if(!dnp_read(l,pointer,&c->vtable,8))return 0;
    if(!dnp_image(base,c->vtable,0x18))return dnp_fail(l,DB67_NATIVE_CALLBACK_METADATA);
    if(!dnp_read(l,c->vtable+0x10,&c->method10,8))return 0;
    return dnp_image(base,c->method10,1) || dnp_fail(l,DB67_NATIVE_CALLBACK_METADATA);
}
static int dnp_list(DnpLedger *l,uintptr_t base,uintptr_t at,Db67NativeList *list) {
    if(!dnp_vector(l,at,&list->vector,256u,72u))return 0;
    if(list->vector.count>(int32_t)DB67_NATIVE_MAX_CALLBACKS)return dnp_fail(l,DB67_NATIVE_LIST_BOUNDS);
    if(!dnp_read(l,at+0x18,&list->iterator,4) || !dnp_read(l,at+0x1C,&list->end,4))return 0;
    if(list->iterator<0 || list->iterator>list->end || list->end<0 || list->end>list->vector.capacity)
        return dnp_fail(l,DB67_NATIVE_LIST_BOUNDS);
    for(int32_t i=0;i<list->vector.count;++i) {
        uintptr_t callback=0;if(!dnp_read(l,list->vector.array+(uintptr_t)i*72u+64u,&callback,8))return 0;
        if(!callback)return dnp_fail(l,DB67_NATIVE_CALLBACK_METADATA);
        if(!dnp_callback(l,base,callback,&list->callback[i]))return 0;
    }return 1;
}
static int dnp_event_metadata(DnpLedger *l,uintptr_t base,uintptr_t button,const Db67NativeWidgetMetadata *widget,
                              Db67NativeEventMetadata *event) {
    const Db67NativeCache *c=&widget->cache;uintptr_t vt=widget->binding.vtable;
    for(unsigned i=0;i<5;++i)event->animation_index[i]=-1;
    if(!dnp_read(l,vt+0x50,&event->method50,8) || !dnp_read(l,vt+0x240,&event->method240,8))return 0;
    if(event->method50!=base+DB67_NATIVE_BUTTON_CLICK_RVA || event->method240!=base+DB67_NATIVE_BUTTON_PROPAGATE_RVA)
        return dnp_fail(l,DB67_NATIVE_IDENTITY);
    if(!dnp_read(l,button+0x8D0,&event->click_observer8d0,8) || !dnp_read(l,button+0x8F8,&event->propagate8f8,1))return 0;
    /* Match native guards exactly; the animation helpers return without
     * touching cache/record memory when cache==NULL or effective index==-1. */
    if(!c->pointer){event->cache_route=DB67_EVENT_CACHE_NULL;return 1;}
    if(c->widget_index==-1){event->cache_route=DB67_EVENT_CACHE_NO_WIDGET_INDEX;return 1;}
    if(!c->widgets.array){event->cache_route=DB67_EVENT_CACHE_NO_ARENA;return 1;}
    if(c->widget_index<0 || c->widget_index>=c->widgets.count)return dnp_fail(l,DB67_NATIVE_CACHE_WIDGET_INDEX);
    static const unsigned offsets[5]={0x30,0x34,0x40,0x44,0x48};
    uintptr_t slot=c->widgets.array+(uintptr_t)c->widget_index*0x70u;
    for(unsigned i=0;i<5;++i)if(!dnp_read(l,slot+offsets[i],&event->animation_index[i],4))return 0;
    event->cache_route=DB67_EVENT_CACHE_INDICES;return 1;
}
static int dnp_target(DnpLedger *l,const Db67NativePreflightTarget *t,Db67NativePreflightMetadata *out) {
    const Db67ModeTarget *a=&t->action;uintptr_t manager=0,single=0,confirm=0,before=0;
    Db67NativeWidgetTarget widget={a->image_base,a->button,t->context,a->image_base+DB67_NATIVE_BUTTON_VTABLE_RVA};
    out->binding=*t;
    if(!dnp_widget(l,&widget,&out->widget))return 0;
    if(out->widget.method58!=a->image_base+DB67_NATIVE_BUTTON_CONTAINS_RVA)return dnp_fail(l,DB67_NATIVE_IDENTITY);
    if(!dnp_read(l,a->button+0x9F8,&manager,8))return 0;
    if(manager!=a->manager)return dnp_fail(l,DB67_NATIVE_IDENTITY);
    if(!dnp_read(l,manager+0x88,&single,8) || !dnp_read(l,manager+0x10,&confirm,8))return 0;
    if(single!=a->single_model || confirm!=a->confirm_model)return dnp_fail(l,DB67_NATIVE_IDENTITY);
    if(!dnp_read(l,single,&out->model_vtable,8) || !dnp_read(l,single+0x10,&out->model_owner,8) ||
       !dnp_read(l,single+0x18,&out->model_primary,4))return 0;
    if(out->model_vtable!=a->image_base+DB67_MODE_ACTION_VTABLE_RVA || out->model_owner!=a->button || out->model_primary)
        return dnp_fail(l,DB67_NATIVE_IDENTITY);
    if(!dnp_read(l,manager+0xA0,&out->lateral,4) || !dnp_read(l,manager+0x130,&before,8) ||
       !dnp_read(l,manager+0x170,&out->pending,8) || !dnp_callback(l,a->image_base,before,&out->before) ||
       !dnp_read(l,a->button+0x8F0,&out->state,1) || !dnp_read(l,a->button+0x8E8,&out->primary_mask,4) ||
       !dnp_read(l,a->button+0x8E0,out->blocked_masks,8))return 0;
    static const unsigned group[6]={0x468,0x2C8,0x508,0x2E8,0x3C8,0x308};
    for(unsigned i=0;i<6;++i)if(!dnp_list(l,a->image_base,a->button+group[i],&out->lists[i]))return 0;
    if(t->inner) {
        uintptr_t parent=0;widget.widget=t->inner;
        if(!dnp_read(l,t->inner+0xF0,&parent,8))return 0;
        if(parent!=a->button)return dnp_fail(l,DB67_NATIVE_IDENTITY);
        if(!dnp_widget(l,&widget,&out->inner))return 0;
        if(out->inner.method58!=a->image_base+DB67_NATIVE_BUTTON_CONTAINS_RVA)return dnp_fail(l,DB67_NATIVE_IDENTITY);
    }return dnp_event_metadata(l,a->image_base,a->button,&out->widget,&out->events) &&
        dnp_policy(l,a->image_base,&out->policy);
}
static unsigned db67_native_widget_check(const Db67NativeReadOps *ops,const Db67NativeWidgetTarget *target,
                                        Db67NativeWidgetMetadata *out) {
    if(out)memset(out,0,sizeof(*out));
    if(!ops || !ops->read || !target || !out || !dnp_base(target->image_base) ||
       !dnp_pointer(target->widget) || !dnp_pointer(target->context) || !dnp_image(target->image_base,target->vtable,0x60))
        return DB67_NATIVE_ARGUMENT;
    Db67NativeWidgetMetadata value;DnpLedger ledger;memset(&value,0,sizeof(value));memset(&ledger,0,sizeof(ledger));ledger.ops=ops;
    if(!dnp_widget(&ledger,target,&value) || !dnp_final(&ledger))return ledger.reason;
    *out=value;return DB67_NATIVE_METADATA_OBSERVED;
}
/* Only known predicate families that do not need material in the caller's
 * approved path. Exact Textbox early-path proof belongs to the graph reader. */
static uintptr_t dnp_cache_only_method(uintptr_t base,uintptr_t vt) {
    static const unsigned geometry[]={0xCECD488u,0xCCF4A68u,0xCCF5D18u,0xCCF6618u,
        0xCCF9358u,0xCFCC198u,0xCABC908u,0xCCF9668u,0xCCF8168u,
        0xD00F5D8u}; /* FlowContainer: exact PE RTTI + measured menu instance */
    static const unsigned text[]={0xCCF8A08u,0xCABDCA8u,0xCCF8D88u};
    for(unsigned i=0;i<sizeof(geometry)/sizeof(geometry[0]);++i)if(vt==base+geometry[i])return base+0x90C8E90u;
    for(unsigned i=0;i<sizeof(text)/sizeof(text[0]);++i)if(vt==base+text[i])return base+0x53DA0F0u;
    if(vt==base+0xCECDD28u)return base+0x90DB9A0u;
    return 0;
}
static unsigned db67_native_widget_known_cache_check(const Db67NativeReadOps *ops,const Db67NativeWidgetTarget *target,
                                                    uintptr_t expected,Db67NativeWidgetMetadata *out) {
    if(out)memset(out,0,sizeof(*out));
    if(!ops || !ops->read || !target || !out || !dnp_base(target->image_base) ||
       !dnp_pointer(target->widget) || !dnp_pointer(target->context) || !dnp_image(target->image_base,target->vtable,0x60))
        return DB67_NATIVE_ARGUMENT;
    if(!dnp_image(target->image_base,expected,1))return DB67_NATIVE_ARGUMENT;
    Db67NativeWidgetMetadata value;DnpLedger ledger;memset(&value,0,sizeof(value));memset(&ledger,0,sizeof(ledger));ledger.ops=ops;
    uintptr_t vt=0,context=0;value.binding=*target;
    if(!dnp_read(&ledger,target->widget,&vt,8) || !dnp_read(&ledger,target->widget+0xE0,&context,8))return ledger.reason;
    if(vt!=target->vtable || context!=target->context)return DB67_NATIVE_IDENTITY;
    if(!dnp_read(&ledger,vt+0x58,&value.method58,8))return ledger.reason;
    if(value.method58!=expected)return DB67_NATIVE_IDENTITY;
    if(!dnp_cache(&ledger,target,&value.cache) || !dnp_final(&ledger))return ledger.reason;
    *out=value;return DB67_NATIVE_METADATA_OBSERVED;
}
static unsigned db67_native_widget_cache_check(const Db67NativeReadOps *ops,const Db67NativeWidgetTarget *target,
                                              Db67NativeWidgetMetadata *out) {
    uintptr_t method=target?dnp_cache_only_method(target->image_base,target->vtable):0;
    return db67_native_widget_known_cache_check(ops,target,method,out);
}
static unsigned db67_native_preflight_check(const Db67NativeReadOps *ops,const Db67NativePreflightTarget *target,
                                           Db67NativePreflightMetadata *out) {
    if(out)memset(out,0,sizeof(*out));
    if(!ops || !ops->read || !target || !out)return DB67_NATIVE_ARGUMENT;
    const Db67ModeTarget *a=&target->action;
    BOOL public_operation=a->entry_id==8u || a->entry_id==16u;
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    public_operation=public_operation || s67_settings_action(a->entry_id);
#endif
    if(!dnp_base(a->image_base) || !dnp_pointer(a->button) || !dnp_pointer(a->manager) || !dnp_pointer(a->single_model) ||
       a->confirm_model || !dnp_pointer(target->context) || !public_operation ||
       a->credits_back!=(a->entry_id==16u) || (target->inner && (a->entry_id!=16u || !dnp_pointer(target->inner))))
        return DB67_NATIVE_ARGUMENT;
    Db67NativePreflightMetadata value;DnpLedger ledger;memset(&value,0,sizeof(value));memset(&ledger,0,sizeof(ledger));ledger.ops=ops;
    if(!dnp_target(&ledger,target,&value) || !dnp_final(&ledger))return ledger.reason;
    *out=value;return DB67_NATIVE_METADATA_OBSERVED;
}
