/* Synthetic metadata cells; no OS API, process memory, native calls or payload. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "db67_native_preflight.inc"
#define BASE UINT64_C(0x140000000)
#define BUTTON UINT64_C(0x200001000)
#define INNER UINT64_C(0x200002000)
#define CONTEXT UINT64_C(0x200003000)
#define MANAGER UINT64_C(0x200004000)
#define MODEL UINT64_C(0x200005000)
#define POLICY UINT64_C(0x200006000)
#define OPTIONS UINT64_C(0x200007000)
#define HEAPINDEX UINT64_C(0x200008000)
#define MATERIAL UINT64_C(0x200009000)
#define CACHE UINT64_C(0x20000a000)
#define SLOTS UINT64_C(0x20000b000)
#define ANIM UINT64_C(0x20000c000)
#define CALLBACK UINT64_C(0x20000d000)
#define RECORDS UINT64_C(0x200010000)
#define CELL_LIMIT 800u
typedef struct Cell {uintptr_t at;size_t size;unsigned char bytes[16];} Cell;
typedef struct Fixture {
    Cell cells[CELL_LIMIT];unsigned count,reads,unexpected,fail_at,mutate_at,mutation_cell,forbidden_reads;
    uintptr_t forbidden_at;
    Db67NativeReadOps ops;Db67NativePreflightTarget target;
} Fixture;
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line=%u %s\n",(unsigned)__LINE__,#x);exit(1);}}while(0)
static int zero(const void *p,size_t n){const unsigned char *s=p;for(size_t i=0;i<n;++i)if(s[i])return 0;return 1;}
static unsigned cell(Fixture *f,uintptr_t at,const void *bytes,size_t size) {
    CHECK(size && size<=16);
    for(unsigned i=0;i<f->count;++i)if(f->cells[i].at==at && f->cells[i].size==size){memcpy(f->cells[i].bytes,bytes,size);return i;}
    CHECK(f->count<CELL_LIMIT);unsigned i=f->count++;f->cells[i].at=at;f->cells[i].size=size;memcpy(f->cells[i].bytes,bytes,size);return i;
}
static unsigned scalar(Fixture *f,uintptr_t at,uint64_t value,size_t size){return cell(f,at,&value,size);}
static unsigned vector(Fixture *f,uintptr_t at,uintptr_t pointer,int32_t cap,int32_t count) {
    unsigned char bytes[16];memcpy(bytes,&pointer,8);memcpy(bytes+8,&cap,4);memcpy(bytes+12,&count,4);return cell(f,at,bytes,16);
}
static int read_cell(void *opaque,uintptr_t at,void *out,size_t size) {
    Fixture *f=opaque;++f->reads;
    if(at==f->forbidden_at){++f->forbidden_reads;memset(out,0xEE,size);return 0;}
    if(f->reads==f->mutate_at)f->cells[f->mutation_cell].bytes[0]^=1;
    if(f->reads==f->fail_at){memset(out,0xCC,size);return 0;}
    for(unsigned i=0;i<f->count;++i)if(f->cells[i].at==at && f->cells[i].size==size){memcpy(out,f->cells[i].bytes,size);return 1;}
    ++f->unexpected;memset(out,0xEE,size);return 0;
}
static void widget(Fixture *f,uintptr_t pointer,unsigned index,uintptr_t vtable) {
    scalar(f,pointer,vtable,8);scalar(f,pointer+0xE0,CONTEXT,8);scalar(f,vtable+0x58,BASE+DB67_NATIVE_BUTTON_CONTAINS_RVA,8);
    scalar(f,pointer+0xD0,MATERIAL,8);scalar(f,MATERIAL,BASE+0xC100000u,8);scalar(f,BASE+0xC100030u,BASE+0x100000u,8);
    scalar(f,pointer+0x244,index,4);scalar(f,CONTEXT+0xC8,CACHE,8);scalar(f,BASE+DB67_NATIVE_CACHE_LOCK_RVA,0,4);
    vector(f,CACHE+0x88,SLOTS,3,3);vector(f,CACHE+8,ANIM,3,3);
    scalar(f,SLOTS+(uintptr_t)index*0x70u+0x2Cu,index,4);scalar(f,ANIM+(uintptr_t)index*0x2A8u+0x2A0u,0,1);
}
static void init(Fixture *f) {
    memset(f,0,sizeof(*f));f->ops=(Db67NativeReadOps){f,read_cell};
    f->target.action=(Db67ModeTarget){.image_base=BASE,.button=BUTTON,.manager=MANAGER,.single_model=MODEL,.entry_id=8};
    f->target.context=CONTEXT;widget(f,BUTTON,0,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA);
    scalar(f,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA+0x50,BASE+DB67_NATIVE_BUTTON_CLICK_RVA,8);
    scalar(f,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA+0x240,BASE+DB67_NATIVE_BUTTON_PROPAGATE_RVA,8);
    scalar(f,BUTTON+0x8D0,0,8);scalar(f,BUTTON+0x8F8,0,1);
    static const unsigned event_fields[5]={0x30,0x34,0x40,0x44,0x48};
    for(unsigned i=0;i<5;++i)scalar(f,SLOTS+event_fields[i],UINT32_MAX,4);
    scalar(f,BUTTON+0x9F8,MANAGER,8);scalar(f,MANAGER+0x88,MODEL,8);scalar(f,MANAGER+0x10,0,8);
    scalar(f,MODEL,BASE+DB67_MODE_ACTION_VTABLE_RVA,8);scalar(f,MODEL+0x10,BUTTON,8);scalar(f,MODEL+0x18,0,4);
    scalar(f,MANAGER+0xA0,0,4);scalar(f,MANAGER+0x130,0,8);scalar(f,MANAGER+0x170,0,8);
    scalar(f,BUTTON+0x8F0,1,1);scalar(f,BUTTON+0x8E8,1,4);scalar(f,BUTTON+0x8E0,0,8);
    static const unsigned groups[6]={0x468,0x2C8,0x508,0x2E8,0x3C8,0x308};
    for(unsigned i=0;i<6;++i){vector(f,BUTTON+groups[i],0,0,0);scalar(f,BUTTON+groups[i]+0x18,0,4);scalar(f,BUTTON+groups[i]+0x1C,0,4);}
    scalar(f,BASE+DB67_NATIVE_POLICY_GLOBAL_RVA,POLICY,8);scalar(f,POLICY,BASE+DB67_NATIVE_POLICY_VTABLE_RVA,8);
    scalar(f,POLICY+8,BASE+DB67_NATIVE_POLICY_SECONDARY_RVA,8);scalar(f,POLICY+0xE8,0,8);vector(f,POLICY+0x198,OPTIONS,2,2);
    scalar(f,POLICY+0xF0,0,4);scalar(f,OPTIONS,0,4);scalar(f,OPTIONS+4,1,4);
}
static unsigned run(Fixture *f,Db67NativePreflightMetadata *out) {
    memset(out,0xA5,sizeof(*out));unsigned reason=db67_native_preflight_check(&f->ops,&f->target,out);
    CHECK(!f->unexpected);CHECK(f->reads<=3u*DB67_NATIVE_MAX_RANGES);
    if(reason)CHECK(zero(out,sizeof(*out)));return reason;
}
static unsigned run_widget(Fixture *f,Db67NativeWidgetMetadata *out) {
    Db67NativeWidgetTarget t={BASE,BUTTON,CONTEXT,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA};memset(out,0xA5,sizeof(*out));
    unsigned reason=db67_native_widget_check(&f->ops,&t,out);CHECK(!f->unexpected);
    if(reason)CHECK(zero(out,sizeof(*out)));return reason;
}
static unsigned run_cache(Fixture *f,uintptr_t vt,Db67NativeWidgetMetadata *out) {
    Db67NativeWidgetTarget target={BASE,BUTTON,CONTEXT,vt};memset(out,0xA5,sizeof(*out));
    unsigned reason=db67_native_widget_cache_check(&f->ops,&target,out);
    CHECK(!f->unexpected && !f->forbidden_reads);if(reason)CHECK(zero(out,sizeof(*out)));return reason;
}
int main(void) {
    static Fixture f;Db67NativePreflightMetadata out;Db67NativeWidgetMetadata w;
    init(&f);CHECK(run(&f,&out)==0);unsigned total=f.reads;CHECK(total%3u==0);
    CHECK(out.policy.value==0 && out.widget.cache.mapped && out.widget.material==MATERIAL && out.model_owner==BUTTON);
    init(&f);CHECK(run_widget(&f,&w)==0 && w.cache.mapped);unsigned widget_reads=f.reads;
    init(&f);f.target.action.entry_id=16;f.target.action.credits_back=1;f.target.inner=INNER;
    widget(&f,INNER,1,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA);scalar(&f,INNER+0xF0,BUTTON,8);
    CHECK(run(&f,&out)==0 && out.inner.cache.animation_index==1);
    init(&f);scalar(&f,POLICY+0xE8,1,8);scalar(&f,POLICY+0xF0,HEAPINDEX,8);scalar(&f,HEAPINDEX,1,4);
    CHECK(run(&f,&out)==0 && out.policy.value==1);
    init(&f);scalar(&f,CONTEXT+0xC8,0,8);CHECK(run(&f,&out)==0 && !out.widget.cache.pointer);
    init(&f);scalar(&f,BUTTON+0x244,UINT32_MAX,4);CHECK(run(&f,&out)==0 && !out.widget.cache.mapped);
    init(&f);scalar(&f,SLOTS+0x2C,UINT32_MAX,4);CHECK(run(&f,&out)==0 && !out.widget.cache.mapped);
    init(&f);scalar(&f,BUTTON+0xD0,0,8);CHECK(run(&f,&out)==0 && !out.widget.material);
    init(&f);scalar(&f,ANIM+0x2A0,1,1);CHECK(run(&f,&out)==0 && out.widget.cache.excluded==1);
    init(&f);scalar(&f,MANAGER+0x170,0x1234,8);CHECK(run(&f,&out)==0 && out.pending==0x1234);
    init(&f);scalar(&f,MANAGER+0x130,CALLBACK,8);scalar(&f,CALLBACK,BASE+0xC100100u,8);scalar(&f,BASE+0xC100110u,BASE+0x100100u,8);
    vector(&f,BUTTON+0x468,RECORDS,2,2);scalar(&f,BUTTON+0x480,1,4);scalar(&f,BUTTON+0x484,2,4);
    scalar(&f,RECORDS+64,CALLBACK,8);scalar(&f,RECORDS+72+64,CALLBACK,8);
    CHECK(run(&f,&out)==0 && out.before.pointer==CALLBACK && out.lists[0].vector.count==2 && out.lists[0].iterator==1);
    /* In-range metadata does not imply approval: generic node's method is only observed. */
    init(&f);scalar(&f,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA+0x58,BASE+0x100200u,8);
    CHECK(run_widget(&f,&w)==0 && w.method58==BASE+0x100200u);f.reads=0;CHECK(run(&f,&out)==DB67_NATIVE_IDENTITY);
    init(&f);scalar(&f,POLICY,BASE+0x100u,8);CHECK(run(&f,&out)==DB67_NATIVE_POLICY_IDENTITY);
    init(&f);scalar(&f,POLICY+0xF0,2,4);CHECK(run(&f,&out)==DB67_NATIVE_POLICY_INDEX);
    init(&f);scalar(&f,POLICY+0xF0,UINT32_MAX,4);CHECK(run(&f,&out)==DB67_NATIVE_POLICY_INDEX);
    init(&f);scalar(&f,OPTIONS,2,4);CHECK(run(&f,&out)==DB67_NATIVE_POLICY_VARIANT);
    init(&f);vector(&f,POLICY+0x198,OPTIONS,1,2);CHECK(run(&f,&out)==DB67_NATIVE_VECTOR_BOUNDS);
    init(&f);vector(&f,POLICY+0x198,OPTIONS,65,2);CHECK(run(&f,&out)==DB67_NATIVE_VECTOR_BOUNDS);
    init(&f);vector(&f,POLICY+0x198,0,2,2);CHECK(run(&f,&out)==DB67_NATIVE_VECTOR_BOUNDS);
    init(&f);scalar(&f,BUTTON+0x244,3,4);CHECK(run(&f,&out)==DB67_NATIVE_CACHE_WIDGET_INDEX);
    init(&f);scalar(&f,SLOTS+0x2C,3,4);CHECK(run(&f,&out)==DB67_NATIVE_CACHE_ANIMATION_INDEX);
    init(&f);vector(&f,CACHE+8,ANIM,1,3);CHECK(run(&f,&out)==DB67_NATIVE_VECTOR_BOUNDS);
    init(&f);scalar(&f,BASE+DB67_NATIVE_CACHE_LOCK_RVA,1,4);CHECK(run(&f,&out)==DB67_NATIVE_CACHE_BUSY);
    init(&f);scalar(&f,MATERIAL,BASE+DB67_MODE_IMAGE_SIZE-8u,8);CHECK(run(&f,&out)==DB67_NATIVE_MATERIAL_METADATA);
    init(&f);scalar(&f,MODEL+0x10,INNER,8);CHECK(run(&f,&out)==DB67_NATIVE_IDENTITY);
    init(&f);scalar(&f,MANAGER+0x88,MODEL+8,8);CHECK(run(&f,&out)==DB67_NATIVE_IDENTITY);
    init(&f);vector(&f,BUTTON+0x468,RECORDS,33,33);CHECK(run(&f,&out)==DB67_NATIVE_LIST_BOUNDS);
    init(&f);vector(&f,BUTTON+0x468,RECORDS,1,1);scalar(&f,RECORDS+64,0,8);CHECK(run(&f,&out)==DB67_NATIVE_CALLBACK_METADATA);
    /* Only exact two material families read +238. Nonnull masks remain metadata. */
    const uintptr_t material_types[2]={DB67_NATIVE_FRAMED_MATERIAL_RVA,DB67_NATIVE_PUSH_MATERIAL_RVA};
    for(unsigned i=0;i<2;++i){
        init(&f);scalar(&f,MATERIAL,BASE+material_types[i],8);
        scalar(&f,BASE+material_types[i]+0x30,BASE+DB67_NATIVE_MATERIAL_CONTAINS_RVA,8);
        scalar(&f,MATERIAL+0x238,0,8);
        CHECK(run(&f,&out)==0 && out.widget.material_mask_observed==1 && !out.widget.material_mask238);
        f.reads=0;scalar(&f,MATERIAL+0x238,0x1234,8);
        CHECK(run(&f,&out)==0 && out.widget.material_mask_observed==1 && out.widget.material_mask238==0x1234);
        f.reads=0;scalar(&f,BASE+material_types[i]+0x30,BASE+0x100200u,8);
        CHECK(run(&f,&out)==0 && !out.widget.material_mask_observed && !out.widget.material_mask238);
        init(&f);scalar(&f,MATERIAL,BASE+material_types[i],8);
        scalar(&f,BASE+material_types[i]+0x30,BASE+DB67_NATIVE_MATERIAL_CONTAINS_RVA,8);
        unsigned mask_cell=scalar(&f,MATERIAL+0x238,0,8);CHECK(run(&f,&out)==0);unsigned material_reads=f.reads;
        f.reads=0;f.mutation_cell=mask_cell;f.mutate_at=material_reads/3u+1u;
        CHECK(run(&f,&out)==DB67_NATIVE_CHANGED);
    }
    init(&f);CHECK(run(&f,&out)==0 && !out.widget.material_mask_observed);
    /* Event-tail slots and callback controls are metadata, not permission. */
    init(&f);CHECK(run(&f,&out)==0 && out.events.cache_route==DB67_EVENT_CACHE_INDICES);
    for(unsigned i=0;i<5;++i)CHECK(out.events.animation_index[i]==-1);
    CHECK(out.events.method50==BASE+DB67_NATIVE_BUTTON_CLICK_RVA && out.events.method240==BASE+DB67_NATIVE_BUTTON_PROPAGATE_RVA);
    init(&f);scalar(&f,CONTEXT+0xC8,0,8);f.forbidden_at=SLOTS+0x30;
    CHECK(run(&f,&out)==0 && out.events.cache_route==DB67_EVENT_CACHE_NULL && !f.forbidden_reads);
    init(&f);scalar(&f,BUTTON+0x244,UINT32_MAX,4);f.forbidden_at=SLOTS+0x30;
    CHECK(run(&f,&out)==0 && out.events.cache_route==DB67_EVENT_CACHE_NO_WIDGET_INDEX && !f.forbidden_reads);
    init(&f);vector(&f,CACHE+0x88,0,0,0);f.forbidden_at=SLOTS+0x30;
    CHECK(run(&f,&out)==0 && out.events.cache_route==DB67_EVENT_CACHE_NO_ARENA && !f.forbidden_reads);
    init(&f);scalar(&f,SLOTS+0x2C,UINT32_MAX,4);scalar(&f,SLOTS+0x30,0,4);
    CHECK(run(&f,&out)==0 && !out.widget.cache.mapped && out.events.cache_route==DB67_EVENT_CACHE_INDICES && out.events.animation_index[0]==0);
    static const unsigned tail_offsets[5]={0x30,0x34,0x40,0x44,0x48};
    for(unsigned i=0;i<5;++i){init(&f);scalar(&f,SLOTS+tail_offsets[i],99999,4);
        CHECK(run(&f,&out)==0 && out.events.animation_index[i]==99999);}
    init(&f);scalar(&f,BUTTON+0x8D0,0xDEADBEEF,8);scalar(&f,BUTTON+0x8F8,1,1);
    CHECK(run(&f,&out)==0 && out.events.click_observer8d0==0xDEADBEEF && out.events.propagate8f8==1);
    init(&f);scalar(&f,BUTTON+0x8F8,2,1);CHECK(run(&f,&out)==0 && out.events.propagate8f8==2);
    init(&f);scalar(&f,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA+0x50,BASE+0x100u,8);CHECK(run(&f,&out)==DB67_NATIVE_IDENTITY);
    init(&f);scalar(&f,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA+0x240,BASE+0x100u,8);CHECK(run(&f,&out)==DB67_NATIVE_IDENTITY);
    /* Widget/Text cache-only proof never samples or follows unused material. */
    const uintptr_t cache_types[4]={0xCECD488u,0xCCF8A08u,0xCCF8168u,0xCECDD28u};
    for(unsigned i=0;i<4;++i){
        init(&f);scalar(&f,BUTTON,BASE+cache_types[i],8);
        scalar(&f,BASE+cache_types[i]+0x58,BASE+(i==1?0x53DA0F0u:i==3?0x90DB9A0u:0x90C8E90u),8);
        scalar(&f,BUTTON+0xD0,0xDEADBEEF,8);f.forbidden_at=BUTTON+0xD0;
        CHECK(run_cache(&f,BASE+cache_types[i],&w)==0 && w.cache.mapped && !w.material && !w.material_mask_observed);
        unsigned cache_reads=f.reads;
        for(unsigned n=1;n<=cache_reads;++n){f.reads=0;f.fail_at=n;
            CHECK(run_cache(&f,BASE+cache_types[i],&w)==DB67_NATIVE_UNREADABLE);}
        f.reads=f.fail_at=0;f.mutation_cell=scalar(&f,SLOTS+0x2C,0,4);f.mutate_at=cache_reads/3u+1u;
        CHECK(run_cache(&f,BASE+cache_types[i],&w)==DB67_NATIVE_CHANGED);
        init(&f);scalar(&f,BUTTON,BASE+cache_types[i],8);scalar(&f,BASE+cache_types[i]+0x58,BASE+0x100u,8);
        CHECK(run_cache(&f,BASE+cache_types[i],&w)==DB67_NATIVE_IDENTITY);
    }
    init(&f);CHECK(run_cache(&f,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA,&w)==DB67_NATIVE_ARGUMENT && !f.reads);
    init(&f);CHECK(run_cache(&f,BASE+0x100u,&w)==DB67_NATIVE_ARGUMENT && !f.reads);
    /* Every read, including both final passes, may fail or return partial bytes. */
    for(unsigned n=1;n<=total;++n){init(&f);f.fail_at=n;CHECK(run(&f,&out)==DB67_NATIVE_UNREADABLE);CHECK(f.reads==n);}
    for(unsigned n=1;n<=widget_reads;++n){init(&f);f.fail_at=n;CHECK(run_widget(&f,&w)==DB67_NATIVE_UNREADABLE);CHECK(f.reads==n);}
    /* Change each sampled scalar/vector before either final pass; unused cell skipped. */
    init(&f);unsigned count=f.count;
    for(unsigned phase=0;phase<2;++phase)for(unsigned i=0;i<count;++i){
        init(&f);if(f.cells[i].at==OPTIONS+4)continue;
        f.mutation_cell=i;f.mutate_at=total/3u*(phase+1u)+1u;CHECK(run(&f,&out)==DB67_NATIVE_CHANGED);
    }
    init(&f);f.target.action.confirm_model=MODEL;CHECK(run(&f,&out)==DB67_NATIVE_ARGUMENT && !f.reads);
    init(&f);f.target.action.entry_id=9;CHECK(run(&f,&out)==DB67_NATIVE_ARGUMENT && !f.reads);
    init(&f);f.target.inner=INNER;CHECK(run(&f,&out)==DB67_NATIVE_ARGUMENT && !f.reads);
    init(&f);f.target.action.image_base=UINT64_C(0x00007ffffffffff0);CHECK(run(&f,&out)==DB67_NATIVE_ARGUMENT && !f.reads);
    init(&f);f.ops.read=NULL;CHECK(run(&f,&out)==DB67_NATIVE_ARGUMENT && !f.reads);
    init(&f);CHECK(db67_native_preflight_check(&f.ops,&f.target,NULL)==DB67_NATIVE_ARGUMENT && !f.reads);
    memset(&out,0xA5,sizeof(out));CHECK(db67_native_preflight_check(NULL,&f.target,&out)==DB67_NATIVE_ARGUMENT && zero(&out,sizeof(out)));
    Db67NativeWidgetTarget invalid={BASE,BUTTON,CONTEXT,BASE+DB67_MODE_IMAGE_SIZE-8u};
    memset(&w,0xA5,sizeof(w));CHECK(db67_native_widget_check(&f.ops,&invalid,&w)==DB67_NATIVE_ARGUMENT && zero(&w,sizeof(w)));
    printf("PASS db67_native_preflight checks=%u action_metadata_reads=%u widget_metadata_reads=%u game_calls=0 private_payload_reads=0 game_start=0 installed=0\n",checks,total,widget_reads);
    return 0;
}
