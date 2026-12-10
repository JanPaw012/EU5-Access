#include "db67_animation_contract.h"
#include <string.h>
_Static_assert(sizeof(uintptr_t)==8,"DB67 animation requires x64");
typedef struct DanRange {uintptr_t at;size_t size;unsigned char value[16];} DanRange;
typedef struct DanLedger {const Db67NativeReadOps *ops;DanRange ranges[DB67_ANIMATION_MAX_RANGES];unsigned count,reason;} DanLedger;
typedef struct DanSpan {uintptr_t at;size_t size;} DanSpan;
static int dan_pointer(uintptr_t p){return p>=0x10000u && p<=UINT64_C(0x00007fffffffffff);}
static int dan_fail(DanLedger *l,unsigned r){if(!l->reason)l->reason=r;return 0;}
static int dan_span(uintptr_t p,size_t n){return n && dan_pointer(p) && n-1u<=UINT64_C(0x00007fffffffffff)-p;}
static int dan_raw(DanLedger *l,uintptr_t at,void *out,size_t size){
    memset(out,0,size);
    if(!size || size>16u || !dan_span(at,size) || !l->ops->read(l->ops->opaque,at,out,size)){
        memset(out,0,size);return dan_fail(l,DB67_ANIMATION_UNREADABLE);
    }
    return 1;
}
static int dan_read(DanLedger *l,uintptr_t at,void *out,size_t size){
    if(l->count==DB67_ANIMATION_MAX_RANGES)return dan_fail(l,DB67_ANIMATION_BUDGET);
    DanRange *r=&l->ranges[l->count];if(!dan_raw(l,at,r->value,size))return 0;
    r->at=at;r->size=size;++l->count;memcpy(out,r->value,size);return 1;
}
static int dan_final(DanLedger *l){
    unsigned char value[16];
    for(unsigned pass=0;pass<2;++pass){
        for(unsigned i=0;i<l->count;++i){
            DanRange *r=&l->ranges[pass?i:l->count-i-1u];
            if(!dan_raw(l,r->at,value,r->size))return 0;
            if(memcmp(r->value,value,r->size))return dan_fail(l,DB67_ANIMATION_CHANGED);
        }
    }
    return 1;
}
static int dan_vector(DanLedger *l,uintptr_t at,unsigned stride,unsigned count_limit,Db67NativeVector *v){
    unsigned char raw[16];if(!dan_read(l,at,raw,16))return 0;
    memcpy(&v->array,raw,8);memcpy(&v->capacity,raw+8,4);memcpy(&v->count,raw+12,4);
    if(v->count<0 || v->capacity<v->count || v->capacity>1048576 || (unsigned)v->count>count_limit ||
       (v->count && !dan_span(v->array,(size_t)v->count*stride)))return dan_fail(l,DB67_ANIMATION_BOUNDS);
    return 1;
}
static int dan_equal_vector(const Db67NativeVector *a,const Db67NativeVector *b){return a->array==b->array && a->capacity==b->capacity && a->count==b->count;}
static int dan_equal_callback(const Db67AnimationCallback *a,const Db67AnimationCallback *b,int same_storage){
    return (!same_storage || (a->entry==b->entry && a->callable==b->callable)) && a->owner==b->owner && a->statement==b->statement;
}
static int dan_equal_target(const Db67AnimationTarget *a,const Db67AnimationTarget *b){
    return a->image_base==b->image_base && a->button==b->button && a->context==b->context && a->parent==b->parent && a->entry_id==b->entry_id;
}
static int dan_equal_source(const Db67AnimationSource *a,const Db67AnimationSource *b){
    if(a->tag!=DB67_ANIMATION_SOURCE_TAG || b->tag!=a->tag || !dan_equal_target(&a->target,&b->target) ||
       a->cache!=b->cache || a->widget_array!=b->widget_array || a->slot!=b->slot || a->record_array!=b->record_array)return 0;
    for(unsigned i=0;i<2;++i){const Db67AnimationRecord *x=&a->record[i],*y=&b->record[i];
        if(x->address!=y->address || x->index!=y->index || !dan_equal_vector(&x->start,&y->start) || !dan_equal_vector(&x->stop,&y->stop) ||
           x->start_allocator!=y->start_allocator || x->start_iterator!=y->start_iterator || x->start_end!=y->start_end ||
           x->stop_iterator!=y->stop_iterator || x->stop_end!=y->stop_end || x->policy!=y->policy || x->field28c!=y->field28c ||
           x->name_tag!=y->name_tag || x->flags290!=y->flags290 || !dan_equal_callback(&x->callback,&y->callback,1))return 0;
    }
    return 1;
}
static int dan_callback(DanLedger *l,uintptr_t base,uintptr_t entry,uintptr_t owner,Db67AnimationCallback *c){
    uintptr_t header_owner=0,vt=0,method=0,col=0;c->entry=entry;
    if(!dan_span(entry,72))return dan_fail(l,DB67_ANIMATION_BOUNDS);
    if(!dan_read(l,entry,&header_owner,8) || !dan_read(l,entry+0x40,&c->callable,8))return 0;
    if(header_owner!=owner || c->callable!=entry+8u)return dan_fail(l,DB67_ANIMATION_CALLBACK);
    if(!dan_read(l,c->callable,&vt,8))return 0;
    if(vt!=base+DB67_ANIMATION_CALLBACK_VT)return dan_fail(l,DB67_ANIMATION_CALLBACK);
    static const unsigned methods[5]=DB67_ANIMATION_CALLBACK_METHODS;
    for(unsigned i=0;i<5;++i){if(!dan_read(l,vt+i*8u,&method,8))return 0;if(method!=base+methods[i])return dan_fail(l,DB67_ANIMATION_CALLBACK);}
    if(!dan_read(l,vt-8u,&col,8))return 0;
    if(col!=base+DB67_ANIMATION_CALLBACK_COL)return dan_fail(l,DB67_ANIMATION_CALLBACK);
    if(!dan_read(l,c->callable+8u,&c->owner,8) || !dan_read(l,c->callable+0x10u,&c->statement,8))return 0;
    if(c->owner!=owner || !dan_pointer(c->statement))return dan_fail(l,DB67_ANIMATION_CALLBACK);
    return 1;
}
static int dan_record(DanLedger *l,const Db67AnimationTarget *t,Db67AnimationResult *r,unsigned i){
    Db67AnimationRecord *s=&r->source.record[i];int32_t id=0,resolved=0;uintptr_t owner=0;
    if(s->index<0 || s->index>=r->records.count || !dan_pointer(r->records.array))return dan_fail(l,DB67_ANIMATION_BOUNDS);
    s->address=r->records.array+(uintptr_t)s->index*0x2A8u;
    if(!dan_read(l,s->address,&id,4) || !dan_read(l,s->address+4,&resolved,4) || !dan_read(l,s->address+0x20,&owner,8))return 0;
    if(id!=s->index || resolved!=-1 || owner!=t->button)return dan_fail(l,DB67_ANIMATION_IDENTITY);
    if(!dan_vector(l,s->address+0x28,72u,1,&s->start) || !dan_vector(l,s->address+0x48,72u,0,&s->stop))return 0;
    if(s->start.count!=1)return dan_fail(l,DB67_ANIMATION_CALLBACK);
    if(!dan_read(l,s->address+0x38,&s->start_allocator,8) || !dan_read(l,s->address+0x40,&s->start_iterator,4) ||
       !dan_read(l,s->address+0x44,&s->start_end,4) || !dan_read(l,s->address+0x60,&s->stop_iterator,4) ||
       !dan_read(l,s->address+0x64,&s->stop_end,4) || !dan_read(l,s->address+0x26F,&s->name_tag,1) ||
       !dan_read(l,s->address+0x280,&s->policy,4) || !dan_read(l,s->address+0x28C,&s->field28c,4) ||
       !dan_read(l,s->address+0x290,&s->flags290,1) || !dan_read(l,s->address+0x2A0,&r->active[i],1) ||
       !dan_read(l,s->address+0x2A1,&r->queued[i],1))return 0;
    if(!dan_pointer(s->start_allocator) || s->start_iterator || s->start_end || s->stop_iterator || s->stop_end ||
       s->name_tag || s->flags290 || s->policy!=6u+i || r->active[i]>1u || r->queued[i]>1u)return dan_fail(l,DB67_ANIMATION_STATE);
    return dan_callback(l,t->image_base,s->start.array,t->button,&s->callback);
}
static int dan_collect_source(DanLedger *l,const Db67AnimationTarget *t,Db67AnimationResult *r){
    uintptr_t vt=0,context=0,parent=0;int32_t widget_index=0;int32_t slots[5];
    r->source.target=*t;r->source.tag=DB67_ANIMATION_SOURCE_TAG;
    if(!dan_read(l,t->button,&vt,8) || !dan_read(l,t->button+0xE0,&context,8) || !dan_read(l,t->button+0xF0,&parent,8))return 0;
    if(vt!=t->image_base+DB67_NATIVE_BUTTON_VTABLE_RVA || context!=t->context || parent!=t->parent)return dan_fail(l,DB67_ANIMATION_IDENTITY);
    if(!dan_read(l,t->button+0xD8,&r->owner_flags,4) || !dan_read(l,parent+0xD8,&r->parent_flags,4) ||
       !dan_read(l,t->context+0xC8,&r->source.cache,8) || !dan_read(l,t->button+0x244,&widget_index,4))return 0;
    if((r->owner_flags&8u) || (r->parent_flags&8u) || !dan_pointer(r->source.cache))return dan_fail(l,DB67_ANIMATION_STATE);
    uintptr_t cache=r->source.cache;
    if(!dan_read(l,t->image_base+DB67_NATIVE_CACHE_LOCK_RVA,&r->reader_lock,4) || !dan_read(l,cache+0x6C,&r->cache_guard,4))return 0;
    if((r->reader_lock&1u) || r->cache_guard)return dan_fail(l,DB67_ANIMATION_STATE);
    if(!dan_vector(l,cache+0x88,0x70u,1048576u,&r->widgets) || !dan_vector(l,cache+8,0x2A8u,1048576u,&r->records))return 0;
    if(widget_index<0 || widget_index>=r->widgets.count || !dan_pointer(r->widgets.array))return dan_fail(l,DB67_ANIMATION_BOUNDS);
    r->source.widget_array=r->widgets.array;r->source.record_array=r->records.array;
    r->source.slot=r->widgets.array+(uintptr_t)widget_index*0x70u;
    static const unsigned offsets[5]={0x30,0x34,0x40,0x44,0x48};
    for(unsigned i=0;i<5;++i)if(!dan_read(l,r->source.slot+offsets[i],&slots[i],4))return 0;
    if(slots[0]!=-1 || slots[1]!=-1 || slots[4]!=-1 || slots[2]<0 || slots[3]<0 || slots[2]==slots[3])return dan_fail(l,DB67_ANIMATION_IDENTITY);
    r->source.record[0].index=slots[2];r->source.record[1].index=slots[3];
    return dan_record(l,t,r,0) && dan_record(l,t,r,1);
}
static int dan_overlap(DanSpan a,DanSpan b){return a.size && b.size && a.at<=b.at+b.size-1u && b.at<=a.at+a.size-1u;}
static int dan_queues(DanLedger *l,const Db67AnimationTarget *t,Db67AnimationResult *r){
    const unsigned start=r->phase==DB67_ANIMATION_INITIAL?0u:1u,stop=1u-start;
    int32_t start_index=r->source.record[start].index,stop_index=r->source.record[stop].index;
    if(r->active[start])return dan_fail(l,DB67_ANIMATION_STATE);
    static const unsigned offsets[6]={0xE0,0xF8,0x110,0x128,0x140,0x158},strides[6]={0x218,16,0x2A8,8,8,0x30};
    for(unsigned i=0;i<6;++i){Db67AnimationQueue *q=&r->queues[i];
        if(!dan_vector(l,r->source.cache+offsets[i],strides[i],DB67_ANIMATION_MAX_LIST,&q->vector))return 0;
        for(int32_t j=0;j<q->vector.count;++j){
            if(!dan_read(l,q->vector.array+(uintptr_t)j*strides[i],&q->index[j],4))return 0;
            if(q->index[j]==start_index)return dan_fail(l,DB67_ANIMATION_QUEUE);
            if(q->index[j]==stop_index){++q->stop_matches;
                if(i<3u || q->stop_matches>1u || (i==5u && j!=q->vector.count-1))return dan_fail(l,DB67_ANIMATION_QUEUE);}
        }
    }
    if(r->queues[3].stop_matches+r->queues[4].stop_matches>1u)return dan_fail(l,DB67_ANIMATION_QUEUE);
    for(unsigned i=3;i<=5;i+=2){Db67AnimationQueue *q=&r->queues[i];
        unsigned removed=q->stop_matches;
        if(i==5u && removed && !r->active[stop])return dan_fail(l,DB67_ANIMATION_QUEUE);
        /* Only the measured empty batch may grow from NULL. The full native
         * append owns allocation; exact allocator slots are checked below.
         * Nonempty/full foreign batches and primitive128 growth still refuse. */
        int empty_batch=i==5u && !q->vector.array && !q->vector.capacity && !q->vector.count;
        if(!empty_batch && (q->vector.capacity<=q->vector.count-(int32_t)removed || !dan_span(q->vector.array,(size_t)q->vector.capacity*strides[i])))
            return dan_fail(l,DB67_ANIMATION_BOUNDS);
    }
    if(!dan_read(l,r->source.cache+0x168,&r->queue_allocator,8))return 0;
    if(r->queue_allocator!=t->image_base+DB67_ANIMATION_ALLOCATOR)return dan_fail(l,DB67_ANIMATION_IDENTITY);
    uintptr_t allocator_vt=0,allocate=0,release=0;
    if(!dan_read(l,t->image_base+DB67_ANIMATION_ALLOCATOR,&allocator_vt,8))return 0;
    if(allocator_vt!=t->image_base+DB67_ANIMATION_ALLOCATOR_VT)return dan_fail(l,DB67_ANIMATION_IDENTITY);
    if(!dan_read(l,allocator_vt+8,&allocate,8) || !dan_read(l,allocator_vt+0x10,&release,8))return 0;
    if(allocate!=t->image_base+0x5180u || release!=t->image_base+0x5200u)return dan_fail(l,DB67_ANIMATION_IDENTITY);
    Db67AnimationQueue *batch=&r->queues[5];
    if(batch->stop_matches){uint64_t iter_end=0;uintptr_t owner=0;
        r->clone_row=batch->vector.array+(uintptr_t)(batch->vector.count-1)*0x30u;
        if(!dan_vector(l,r->clone_row+8,72u,1,&r->clone_list) || !dan_read(l,r->clone_row+0x18,&r->clone_allocator,8) ||
           !dan_read(l,r->clone_row+0x20,&iter_end,8) || !dan_read(l,r->clone_row+0x28,&owner,8))return 0;
        if(r->clone_list.count!=1 || r->clone_allocator!=t->image_base+DB67_ANIMATION_ALLOCATOR || iter_end || owner!=t->button)
            return dan_fail(l,DB67_ANIMATION_CALLBACK);
        if(!dan_callback(l,t->image_base,r->clone_list.array,t->button,&r->clone) ||
           !dan_equal_callback(&r->clone,&r->source.record[stop].callback,0))return dan_fail(l,DB67_ANIMATION_CALLBACK);
    }
    return 1;
}
static int dan_aliases(DanLedger *l,const Db67AnimationTarget *t,const Db67AnimationResult *r){
    DanSpan source[12]={{t->image_base,DB67_MODE_IMAGE_SIZE},{r->source.cache,0x170},
        {r->widgets.array,(size_t)r->widgets.count*0x70u},{r->records.array,(size_t)r->records.count*0x2A8u},
        {t->button,0xA10},{t->parent,0x108},{t->context,0x170},
        {r->source.record[0].start.array,72},{r->source.record[1].start.array,72},
        {r->queues[0].vector.array,(size_t)r->queues[0].vector.capacity*0x218u},
        {r->queues[1].vector.array,(size_t)r->queues[1].vector.capacity*16u},
        {r->queues[2].vector.array,(size_t)r->queues[2].vector.capacity*0x2A8u}};
    for(unsigned i=0;i<12;++i)if(source[i].size && !dan_span(source[i].at,source[i].size))return dan_fail(l,DB67_ANIMATION_ALIAS);
    if(dan_overlap(source[7],source[8]))return dan_fail(l,DB67_ANIMATION_ALIAS);
    for(unsigned i=7;i<9;++i)for(unsigned j=0;j<7;++j)if(dan_overlap(source[i],source[j]))return dan_fail(l,DB67_ANIMATION_ALIAS);
    DanSpan writable[3]={{r->queues[3].vector.array,(size_t)r->queues[3].vector.capacity*8u},
        {r->queues[4].vector.array,(size_t)r->queues[4].vector.count*8u},
        {r->queues[5].vector.array,(size_t)r->queues[5].vector.capacity*0x30u}};
    for(unsigned i=0;i<3;++i){
        if(!writable[i].size)continue;
        if(!dan_span(writable[i].at,writable[i].size))return dan_fail(l,DB67_ANIMATION_ALIAS);
        for(unsigned j=0;j<12;++j)if(dan_overlap(writable[i],source[j]))return dan_fail(l,DB67_ANIMATION_ALIAS);
        for(unsigned j=0;j<i;++j)if(dan_overlap(writable[i],writable[j]))return dan_fail(l,DB67_ANIMATION_ALIAS);
        for(unsigned j=0;j<2;++j)if(dan_overlap(writable[i],(DanSpan){r->source.record[j].callback.statement,1}))return dan_fail(l,DB67_ANIMATION_ALIAS);
    }
    if(r->clone_row){DanSpan clone={r->clone_list.array,(size_t)r->clone_list.capacity*72u};
        if(!dan_span(clone.at,clone.size))return dan_fail(l,DB67_ANIMATION_ALIAS);
        for(unsigned j=0;j<12;++j)if(dan_overlap(clone,source[j]))return dan_fail(l,DB67_ANIMATION_ALIAS);
        for(unsigned j=0;j<3;++j)if(dan_overlap(clone,writable[j]))return dan_fail(l,DB67_ANIMATION_ALIAS);
        for(unsigned j=0;j<2;++j)if(dan_overlap(clone,(DanSpan){r->source.record[j].callback.statement,1}))return dan_fail(l,DB67_ANIMATION_ALIAS);
    }
    return 1;
}
static unsigned db67_animation_check(const Db67NativeReadOps *ops,const Db67AnimationTarget *t,unsigned phase,
                                     const Db67AnimationSource *expected,Db67AnimationResult *out){
    if(out)memset(out,0,sizeof(*out));
    if(!ops || !ops->read || !t || !out || phase>DB67_ANIMATION_RELEASE ||
       !dan_span(t->image_base,DB67_MODE_IMAGE_SIZE) || !dan_pointer(t->button) || !dan_pointer(t->context) || !dan_pointer(t->parent) ||
       t->button==t->context || t->button==t->parent || t->parent==t->context || (t->entry_id!=8 && t->entry_id!=16) ||
       (phase==DB67_ANIMATION_RELEASE && !expected) || (expected && (expected->tag!=DB67_ANIMATION_SOURCE_TAG || !dan_equal_target(t,&expected->target))))
        return DB67_ANIMATION_ARGUMENT;
    Db67AnimationResult value;DanLedger ledger;memset(&value,0,sizeof(value));memset(&ledger,0,sizeof(ledger));ledger.ops=ops;value.phase=phase;
    if(!dan_collect_source(&ledger,t,&value))return ledger.reason;
    if(expected && !dan_equal_source(expected,&value.source))return DB67_ANIMATION_SOURCE_CHANGED;
    if(!dan_queues(&ledger,t,&value) || !dan_aliases(&ledger,t,&value) || !dan_final(&ledger))return ledger.reason;
    *out=value;return DB67_ANIMATION_READY;
}
