/* Synthetic engine-owned source/queue mutations, no WinAPI or game calls. */
#include <stdio.h>
#include <stdlib.h>
#include "db67_animation_contract_growth.inc"
#define AB UINT64_C(0x140000000)
#define AW UINT64_C(0x240000000)
#define AP UINT64_C(0x240010000)
#define AC UINT64_C(0x240020000)
#define CACHE UINT64_C(0x240030000)
#define WIDGETS UINT64_C(0x240040000)
#define RECORDS UINT64_C(0x240050000)
#define SOURCE(i) (UINT64_C(0x240060000)+(uintptr_t)(i)*0x1000u)
#define QUEUE(i) (UINT64_C(0x240070000)+(uintptr_t)(i)*0x1000u)
#define COPY UINT64_C(0x240080000)
#define PRIVATE(i) (UINT64_C(0x340000000)+(uintptr_t)(i)*0x1000u)
#define RECORD(i) (RECORDS+(uintptr_t)(i)*0x2A8u)
typedef struct ACell {uintptr_t at;size_t size;unsigned char value[16];} ACell;
typedef struct AFixture {
    ACell cell[256];unsigned count,reads,unexpected,private_reads,fail_at,mutate_at,mutate_cell;
    Db67NativeReadOps ops;Db67AnimationTarget target;
} AFixture;
static unsigned checks;
#define ACHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line=%u %s\n",(unsigned)__LINE__,#x);exit(1);}}while(0)
static unsigned acell(AFixture *f,uintptr_t at,const void *value,size_t size){
    if(!size || size>16 || f->count>=256){fprintf(stderr,"fixture cell budget\n");exit(2);}
    for(unsigned i=0;i<f->count;++i)if(f->cell[i].at==at && f->cell[i].size==size){memcpy(f->cell[i].value,value,size);return i;}
    unsigned i=f->count++;f->cell[i].at=at;f->cell[i].size=size;memcpy(f->cell[i].value,value,size);return i;
}
static unsigned ascalar(AFixture *f,uintptr_t at,uint64_t value,size_t size){return acell(f,at,&value,size);}
static unsigned avec(AFixture *f,uintptr_t at,uintptr_t pointer,int32_t cap,int32_t count){
    unsigned char b[16];memcpy(b,&pointer,8);memcpy(b+8,&cap,4);memcpy(b+12,&count,4);return acell(f,at,b,16);
}
static int aread(void *opaque,uintptr_t at,void *out,size_t size){
    AFixture *f=opaque;++f->reads;
    if(at>=PRIVATE(0) && at<PRIVATE(8)){++f->private_reads;return 0;}
    if(f->reads==f->mutate_at)f->cell[f->mutate_cell].value[0]^=1;
    if(f->reads==f->fail_at){memset(out,0xEE,size);return 0;}
    for(unsigned i=0;i<f->count;++i)if(f->cell[i].at==at && f->cell[i].size==size){memcpy(out,f->cell[i].value,size);return 1;}
    ++f->unexpected;return 0;
}
static void acallback(AFixture *f,uintptr_t entry,uintptr_t statement){
    ascalar(f,entry,AW,8);ascalar(f,entry+0x40,entry+8,8);ascalar(f,entry+8,AB+DB67_ANIMATION_CALLBACK_VT,8);
    ascalar(f,entry+0x10,AW,8);ascalar(f,entry+0x18,statement,8);
}
static void ainit(AFixture *f){
    memset(f,0,sizeof(*f));f->ops=(Db67NativeReadOps){f,aread};f->target=(Db67AnimationTarget){AB,AW,AC,AP,8};
    ascalar(f,AW,AB+DB67_NATIVE_BUTTON_VTABLE_RVA,8);ascalar(f,AW+0xE0,AC,8);ascalar(f,AW+0xF0,AP,8);
    ascalar(f,AW+0xD8,0x204000u,4);ascalar(f,AP+0xD8,0x204020u,4);ascalar(f,AC+0xC8,CACHE,8);ascalar(f,AW+0x244,0,4);
    ascalar(f,AB+DB67_NATIVE_CACHE_LOCK_RVA,0,4);ascalar(f,CACHE+0x6C,0,4);
    avec(f,CACHE+0x88,WIDGETS,1,1);avec(f,CACHE+8,RECORDS,2,2);
    ascalar(f,WIDGETS+0x30,UINT32_MAX,4);ascalar(f,WIDGETS+0x34,UINT32_MAX,4);
    ascalar(f,WIDGETS+0x40,0,4);ascalar(f,WIDGETS+0x44,1,4);ascalar(f,WIDGETS+0x48,UINT32_MAX,4);
    const unsigned methods[5]={0x5B769B0u,0x5B769D0u,0x5B769F0u,0x5B76A00u,0x5B76A10u};
    for(unsigned i=0;i<5;++i)ascalar(f,AB+DB67_ANIMATION_CALLBACK_VT+i*8u,AB+methods[i],8);
    ascalar(f,AB+DB67_ANIMATION_CALLBACK_VT-8u,AB+0xCB66630u,8);
    ascalar(f,AB+DB67_ANIMATION_ALLOCATOR,AB+0xC3B5BF8u,8);
    ascalar(f,AB+0xC3B5BF8u+8,AB+0x5180u,8);ascalar(f,AB+0xC3B5BF8u+0x10,AB+0x5200u,8);
    for(unsigned i=0;i<2;++i){uintptr_t r=RECORD(i);
        ascalar(f,r,i,4);ascalar(f,r+4,UINT32_MAX,4);ascalar(f,r+0x20,AW,8);
        avec(f,r+0x28,SOURCE(i),1,1);avec(f,r+0x48,0,0,0);ascalar(f,r+0x38,AB+DB67_ANIMATION_ALLOCATOR,8);
        ascalar(f,r+0x40,0,4);ascalar(f,r+0x44,0,4);ascalar(f,r+0x60,0,4);ascalar(f,r+0x64,0,4);
        ascalar(f,r+0x26F,0,1);ascalar(f,r+0x280,6u+i,4);ascalar(f,r+0x28C,0x7FF7u,4);
        ascalar(f,r+0x290,0,1);ascalar(f,r+0x2A0,0,1);ascalar(f,r+0x2A1,0,1);acallback(f,SOURCE(i),PRIVATE(i));
    }
    const unsigned offsets[6]={0xE0,0xF8,0x110,0x128,0x140,0x158};
    for(unsigned i=0;i<6;++i)avec(f,CACHE+offsets[i],(i==3 || i==5)?QUEUE(i):0,(i==3 || i==5)?2:0,0);
    ascalar(f,CACHE+0x168,AB+DB67_ANIMATION_ALLOCATOR,8);
}
static int azero(const void *p,size_t n){const unsigned char *b=p;for(size_t i=0;i<n;++i)if(b[i])return 0;return 1;}
static unsigned arun(AFixture *f,unsigned phase,const Db67AnimationSource *expected,Db67AnimationResult *out){
    memset(out,0xA5,sizeof(*out));unsigned reason=db67_animation_check(&f->ops,&f->target,phase,expected,out);
    ACHECK(!f->unexpected && !f->private_reads);ACHECK(f->reads<=3u*DB67_ANIMATION_MAX_RANGES);
    if(reason)ACHECK(azero(out,sizeof(*out)));return reason;
}
/* The engine produced a distinct inline copy; the source itself is unchanged. */
static void astop_batch(AFixture *f,unsigned stop,int other){
    ascalar(f,RECORD(stop)+0x2A0,1,1);ascalar(f,RECORD(stop)+0x2A1,1,1);
    avec(f,CACHE+0x128,QUEUE(3),2,1);ascalar(f,QUEUE(3),stop,4);
    avec(f,CACHE+0x158,QUEUE(5),2,other?2:1);if(other)ascalar(f,QUEUE(5),999,4);
    uintptr_t row=QUEUE(5)+(other?0x30u:0u);ascalar(f,row,stop,4);
    avec(f,row+8,COPY,1,1);ascalar(f,row+0x18,AB+DB67_ANIMATION_ALLOCATOR,8);
    ascalar(f,row+0x20,0,8);ascalar(f,row+0x28,AW,8);acallback(f,COPY,PRIVATE(stop));
}
static void reset_reads(AFixture *f){f->reads=f->unexpected=f->private_reads=f->fail_at=f->mutate_at=0;}
int main(void){
    static AFixture f;Db67AnimationResult out;Db67AnimationSource saved;
    ainit(&f);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==0);saved=out.source;unsigned initial_reads=f.reads;
    ACHECK(initial_reads%3u==0 && out.source.record[0].callback.statement==PRIVATE(0));
    /* Same source survives a native-created allocation and legal flags. */
    reset_reads(&f);astop_batch(&f,0,0);ACHECK(arun(&f,DB67_ANIMATION_RELEASE,&saved,&out)==0);
    unsigned release_reads=f.reads;ACHECK(out.clone.callable==COPY+8 && out.active[0]==1 && out.queues[5].stop_matches==1);
    /* A later initial press handles the still-active previous release record. */
    ainit(&f);astop_batch(&f,1,0);ascalar(&f,RECORD(0)+0x2A1,1,1);
    ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==0);
    /* Other batch payload is untouched when target STOP is the final row. */
    ainit(&f);astop_batch(&f,1,1);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==0);
    /* Full queue is acceptable because Stop removes its sole matching row. */
    ainit(&f);astop_batch(&f,1,0);avec(&f,CACHE+0x128,QUEUE(3),1,1);avec(&f,CACHE+0x158,QUEUE(5),1,1);
    ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==0);
    ainit(&f);f.target.entry_id=16;ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==0);
    ainit(&f);ascalar(&f,RECORD(0)+0x2A1,1,1);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==0);
    /* Source lifetime is not inferred from native-created queue addresses. */
    ainit(&f);ACHECK(arun(&f,DB67_ANIMATION_RELEASE,NULL,&out)==DB67_ANIMATION_ARGUMENT && !f.reads);
    ainit(&f);f.target.entry_id=7;ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_ARGUMENT && !f.reads);
    ainit(&f);ascalar(&f,SOURCE(0)+0x18,PRIVATE(2),8);ACHECK(arun(&f,DB67_ANIMATION_RELEASE,&saved,&out)==DB67_ANIMATION_SOURCE_CHANGED);
    ainit(&f);ascalar(&f,RECORD(0)+0x2A0,1,1);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_STATE);
    ainit(&f);ascalar(&f,RECORD(1)+0x2A0,2,1);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_STATE);
    ainit(&f);ascalar(&f,AW+0xD8,8,4);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_STATE);
    ainit(&f);ascalar(&f,AP+0xD8,8,4);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_STATE);
    ainit(&f);ascalar(&f,CACHE+0x6C,1,4);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_STATE);
    ainit(&f);ascalar(&f,WIDGETS+0x30,0,4);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_IDENTITY);
    ainit(&f);ascalar(&f,WIDGETS+0x44,0,4);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_IDENTITY);
    ainit(&f);ascalar(&f,RECORD(0),17,4);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_IDENTITY);
    ainit(&f);ascalar(&f,RECORD(0)+4,0,4);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_IDENTITY);
    ainit(&f);ascalar(&f,RECORD(0)+0x26F,1,1);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_STATE);
    ainit(&f);avec(&f,RECORD(0)+0x48,PRIVATE(0),1,1);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_BOUNDS);
    ainit(&f);ascalar(&f,SOURCE(0)+8,AB+0xCB66698u,8);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_CALLBACK);
    ainit(&f);ascalar(&f,SOURCE(0)+0x40,PRIVATE(0),8);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_CALLBACK);
    ainit(&f);ascalar(&f,SOURCE(0)+0x10,AP,8);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_CALLBACK);
    ainit(&f);ascalar(&f,SOURCE(0)+0x18,0,8);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_CALLBACK);
    ainit(&f);ascalar(&f,AB+DB67_ANIMATION_CALLBACK_VT+0x20,AB+0x1000u,8);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_CALLBACK);
    ainit(&f);ascalar(&f,AB+0xC3B5BF8u+0x10,AB+0x1000u,8);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_IDENTITY);
    const unsigned no_match[3]={0xE0,0xF8,0x110};
    for(unsigned i=0;i<3;++i){ainit(&f);avec(&f,CACHE+no_match[i],QUEUE(i),1,1);ascalar(&f,QUEUE(i),1,4);
        ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_QUEUE);}
    ainit(&f);astop_batch(&f,1,0);ascalar(&f,RECORD(1)+0x2A0,0,1);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_QUEUE);
    ainit(&f);astop_batch(&f,1,1);ascalar(&f,QUEUE(5),1,4);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_QUEUE);
    ainit(&f);astop_batch(&f,1,0);ascalar(&f,COPY+0x18,PRIVATE(0),8);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_CALLBACK);
    ainit(&f);astop_batch(&f,1,0);avec(&f,QUEUE(5)+8,SOURCE(1),1,1);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_ALIAS);
    ainit(&f);avec(&f,CACHE+0x128,SOURCE(0),1,0);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_ALIAS);
    ainit(&f);avec(&f,CACHE+0x158,QUEUE(5),0,0);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_BOUNDS);
    ainit(&f);avec(&f,CACHE+0x128,0,1,0);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_BOUNDS);
    ainit(&f);avec(&f,CACHE+0x128,QUEUE(3),129,129);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_BOUNDS);
    /* Native queue writes/free must not alias even a nonmatching active buffer. */
    ainit(&f);avec(&f,CACHE+0xE0,QUEUE(3),1,1);ascalar(&f,QUEUE(3),999,4);
    avec(&f,CACHE+0x128,QUEUE(3),2,1);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_ALIAS);
    ainit(&f);astop_batch(&f,1,0);avec(&f,CACHE+0xE0,COPY,1,1);ascalar(&f,COPY,(uint32_t)AW,4);
    ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_ALIAS);
    /* Partial read at every boundary of the full release path zeros output. */
    for(unsigned i=1;i<=release_reads;++i){ainit(&f);astop_batch(&f,0,0);f.fail_at=i;
        ACHECK(arun(&f,DB67_ANIMATION_RELEASE,&saved,&out)==DB67_ANIMATION_UNREADABLE);}
    const uintptr_t changes[]={SOURCE(0)+0x18,COPY+0x18,CACHE+0x168,WIDGETS+0x40};
    const uint64_t values[]={PRIVATE(0),PRIVATE(0),AB+DB67_ANIMATION_ALLOCATOR,0};const size_t sizes[]={8,8,8,4};
    for(unsigned i=0;i<4;++i)for(unsigned pass=1;pass<=2;++pass){ainit(&f);astop_batch(&f,0,0);
        f.mutate_cell=ascalar(&f,changes[i],values[i],sizes[i]);f.mutate_at=pass*(release_reads/3u)+1u;
        ACHECK(arun(&f,DB67_ANIMATION_RELEASE,&saved,&out)==DB67_ANIMATION_CHANGED);}
        ainit(&f);avec(&f,CACHE+0x158,0,0,0);ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==0);Db67AnimationSource empty_saved=out.source;
    reset_reads(&f);astop_batch(&f,0,0);ACHECK(arun(&f,DB67_ANIMATION_RELEASE,&empty_saved,&out)==0);
    ainit(&f);avec(&f,CACHE+0x158,0,0,0);ascalar(&f,AB+0xC3B5BF8u+8,AB+0x1000u,8);
    ACHECK(arun(&f,DB67_ANIMATION_INITIAL,NULL,&out)==DB67_ANIMATION_IDENTITY);
    printf("PASS db67_animation_contract_growth checks=%u initial_reads=%u release_reads=%u game_calls=0 private_payload_reads=0 game_start=0 installed=0\n",checks,initial_reads,release_reads);
    return 0;
}