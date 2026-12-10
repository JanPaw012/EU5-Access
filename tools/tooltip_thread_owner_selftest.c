#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "../native/tooltip_thread_owner.inc"

/* Exact-address synthetic metadata. No process/TEB read, game/native call,
 * registration, Show/Hide, injection or actual thread selection is performed. */
#define BASE ((uintptr_t)0x140000000ULL)
#define TEB ((uintptr_t)0x30000000u)
#define TLS_ARRAY ((uintptr_t)0x31000000u)
#define TLS_BLOCK ((uintptr_t)0x32000000u)
#define CONTEXT ((uintptr_t)0x33000000u)
#define APP ((uintptr_t)0x34000000u)
#define IDLER ((uintptr_t)0x35000000u)
#define PRESENTATION ((uintptr_t)0x36000000u)
#define FRONTEND ((uintptr_t)0x37000000u)
typedef struct Cell {uintptr_t at;uint64_t value;size_t size;} Cell;
typedef struct Fixture {
    Cell cell[40];unsigned count,reads,teb_calls,thread_calls,source_calls;
    uint32_t thread;unsigned source_fail_at,thread_change_at;
    uintptr_t fail_at,change_at;unsigned change_reads;uint64_t change_value;
    int source_ok;
    TtoTarget target;TtoOps ops;
} Fixture;
static Fixture f;
static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;printf("FAIL line=%u\n",(unsigned)__LINE__);}} while(0)
static void set(uintptr_t at,size_t n,uint64_t v) {
    for(unsigned i=0;i<f.count;++i)if(f.cell[i].at==at){f.cell[i].value=v;f.cell[i].size=n;return;}
    if(f.count>=40u){++failures;return;}
    f.cell[f.count++]=(Cell){at,v,n};
}
static int read_metadata(void *opaque,uintptr_t at,void *out,size_t n) {
    Fixture *s=opaque;++s->reads;
    if(at==s->fail_at)return 0;
    for(unsigned i=0;i<s->count;++i)if(s->cell[i].at==at && s->cell[i].size==n) {
        if(at==s->change_at && ++s->change_reads==2u)s->cell[i].value=s->change_value;
        memcpy(out,&s->cell[i].value,n);return 1;
    }
    return 0;
}
static uint32_t current_thread(void *opaque) {
    Fixture *s=opaque;++s->thread_calls;
    return s->thread_change_at && s->thread_calls>=s->thread_change_at?s->thread+1u:s->thread;
}
static uintptr_t current_teb(void *opaque) {++((Fixture *)opaque)->teb_calls;return TEB;}
static int frontend_current(void *opaque,const TtoTarget *t) {
    Fixture *s=opaque;++s->source_calls;
    return s->source_ok && tto_target_same(t,&s->target) &&
        (!s->source_fail_at || s->source_calls!=s->source_fail_at);
}
static void setup(void) {
    memset(&f,0,sizeof(f));f.thread=77;f.source_ok=1;
    f.target=(TtoTarget){BASE,CONTEXT,77};
    f.ops=(TtoOps){read_metadata,current_thread,current_teb,frontend_current,&f};
    set(TEB+0x58u,8,TLS_ARRAY);set(TLS_ARRAY,8,TLS_BLOCK);
    set(TLS_BLOCK+0x49E0u,4,1);set(TLS_BLOCK+0x49ACu,1,1);set(TLS_BLOCK+0x49ADu,1,0);
    set(TLS_BLOCK+0x4A28u,4,1);set(TLS_BLOCK+0x47A8u,4,0);
    set(BASE+0x75DE0A8u,8,CONTEXT);set(BASE+0x75DE0B0u,1,1);
    set(BASE+0x8382498u,8,APP);set(APP,8,BASE+0x62914B0u);
    set(BASE+0x62914F8u,8,BASE+0x4072D60u);set(BASE+0x6291528u,8,BASE+0x2C41AD0u);
    set(APP+0x1A0u,8,IDLER);set(BASE+0x83823E0u,8,IDLER);set(IDLER,8,BASE+0x62BD958u);
    set(IDLER+0x10u,8,PRESENTATION);set(PRESENTATION,8,BASE+0x6329780u);
    set(BASE+0x63297A0u,8,BASE+0xEF92F0u);set(PRESENTATION+0x10u,8,FRONTEND);
    set(FRONTEND,8,BASE+0x63289E8u);set(FRONTEND+0x60u,8,BASE+0x6328858u);
    set(BASE+0x6328890u,8,BASE+0xEF9050u);
}
static int all_zero(const TtoProof *p) {
    const unsigned char *b=(const unsigned char *)p;
    for(size_t i=0;i<sizeof(*p);++i)if(b[i])return 0;return 1;
}
static void refusal(TtoResult expected) {
    TtoProof p;memset(&p,0xA5,sizeof(p));CHECK(tto_sample(&f.ops,&f.target,&p)==expected);CHECK(all_zero(&p));
}
static void corrupt(uintptr_t at,size_t size,uint64_t value,TtoResult expected) {
    setup();set(at,size,value);refusal(expected);
}
int main(void) {
    TtoProof p;setup();CHECK(tto_sample(&f.ops,&f.target,&p)==TTO_OK);
    CHECK(p.thread==77u && p.teb==TEB && p.tls_array==TLS_ARRAY && p.tls_block==TLS_BLOCK);
    CHECK(p.gui_index==0u && p.context==CONTEXT && p.record_initialized==1u);
    CHECK(p.application==APP && p.idler==IDLER && p.presentation==PRESENTATION && p.frontend==FRONTEND);
    CHECK(p.presentation_vtable==BASE+0x6329780u && p.presentation_update==BASE+0xEF92F0u);
    CHECK(f.teb_calls==2u && f.source_calls==4u && f.reads==46u);

    setup();f.thread=78;refusal(TTO_THREAD);CHECK(!f.reads && !f.teb_calls && !f.source_calls);
    setup();f.source_ok=0;refusal(TTO_SOURCE);CHECK(!f.reads && !f.teb_calls);
    setup();f.source_fail_at=4;refusal(TTO_SOURCE);CHECK(f.teb_calls==2u);
    setup();f.thread_change_at=4;refusal(TTO_THREAD);
    setup();f.fail_at=TEB+0x58u;refusal(TTO_READ);
    corrupt(TLS_BLOCK+0x49E0u,4,0,TTO_PRIMARY);
    corrupt(TLS_BLOCK+0x49ACu,1,0,TTO_PRIMARY);
    corrupt(TLS_BLOCK+0x49ACu,1,2,TTO_PRIMARY);
    corrupt(TLS_BLOCK+0x49ADu,1,1,TTO_PRIMARY);
    corrupt(TLS_BLOCK+0x4A28u,4,0,TTO_GUI);
    corrupt(TLS_BLOCK+0x47A8u,4,16,TTO_GUI);
    corrupt(BASE+0x75DE0A8u,8,CONTEXT+0x1000u,TTO_GUI);
    corrupt(BASE+0x75DE0B0u,1,0,TTO_GUI);
    corrupt(APP,8,BASE+0x666C910u,TTO_APPLICATION);
    corrupt(BASE+0x62914F8u,8,BASE+0x4072D61u,TTO_APPLICATION);
    corrupt(BASE+0x6291528u,8,BASE+0x2C41AD1u,TTO_APPLICATION);
    corrupt(BASE+0x83823E0u,8,IDLER+0x1000u,TTO_IDLER);
    corrupt(IDLER,8,BASE+0x62BD959u,TTO_IDLER);
    corrupt(PRESENTATION,8,BASE+0x6329798u,TTO_PRESENTATION);
    corrupt(BASE+0x63297A0u,8,BASE+0x6AC920u,TTO_PRESENTATION);
    corrupt(FRONTEND,8,BASE+0x63289E9u,TTO_FRONTEND);
    corrupt(FRONTEND+0x60u,8,BASE+0x6328859u,TTO_FRONTEND);
    corrupt(BASE+0x6328890u,8,BASE+0xEF9051u,TTO_FRONTEND);

    /* Same admitted bit/route, but unequal snapshots must never certify. */
    setup();f.change_at=TLS_BLOCK+0x49E0u;f.change_value=3;refusal(TTO_CHANGED);
    setup();f.change_at=TLS_BLOCK+0x4A28u;f.change_value=3;refusal(TTO_CHANGED);
    /* Nonzero current index is legal; no hardcoded session index/context. */
    setup();set(TLS_BLOCK+0x47A8u,4,15);set(BASE+0x75DE0A8u+15u*16u,8,CONTEXT);
    set(BASE+0x75DE0B0u+15u*16u,1,1);CHECK(tto_sample(&f.ops,&f.target,&p)==TTO_OK);CHECK(p.gui_index==15u);
    setup();f.ops.frontend_current=NULL;refusal(TTO_INPUT);
    setup();f.target.hwnd_thread=0;refusal(TTO_INPUT);CHECK(!f.reads);
    setup();f.target.image_base=UINTPTR_MAX-16u;refusal(TTO_INPUT);CHECK(!f.reads);
    setup();f.target.context=0;refusal(TTO_INPUT);CHECK(!f.reads);
    printf("tooltip-thread-owner: %u/%u PASS\n",checks-failures,checks);return failures?1:0;
}
