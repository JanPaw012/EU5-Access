#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "../native/tooltip_lobby_thread_owner.inc"

/* Detached synthetic metadata only. No process/TEB reads, game functions,
 * thread selection, observer, input, Show/Hide or integration is exercised. */
#define BASE ((uintptr_t)0x140000000ULL)
#define TEB ((uintptr_t)0x30000000u)
#define TLS_ARRAY ((uintptr_t)0x31000000u)
#define TLS_BLOCK ((uintptr_t)0x32000000u)
#define CONTEXT ((uintptr_t)0x33000000u)
#define APP ((uintptr_t)0x34000000u)
#define IDLER ((uintptr_t)0x35000000u)
#define LOGIC ((uintptr_t)0x36000000u)
#define GFX ((uintptr_t)0x37000000u)
#define HANDLER ((uintptr_t)0x38000000u)
#define LOBBY ((uintptr_t)0x39000000u)
#define OWNER ((uintptr_t)0x3A000000u)
typedef struct Cell {uintptr_t at;uint64_t value;size_t size;} Cell;
typedef struct Fixture {
    Cell cell[80];unsigned count,reads,read_bytes,teb_calls,thread_calls,source_calls;
    uint32_t thread;unsigned source_fail_at,thread_change_at,target_change_at;
    uintptr_t fail_at,change_at;unsigned change_reads;uint64_t change_value;
    int source_ok;TtoTarget target;TtoOps ops;
} Fixture;
static Fixture f;
static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;printf("FAIL line=%u\n",(unsigned)__LINE__);}} while(0)
static void set(uintptr_t at,size_t n,uint64_t value) {
    for(unsigned i=0;i<f.count;++i)if(f.cell[i].at==at){f.cell[i].value=value;f.cell[i].size=n;return;}
    if(f.count>=80u){++failures;return;}
    f.cell[f.count++]=(Cell){at,value,n};
}
static int read_metadata(void *opaque,uintptr_t at,void *out,size_t n) {
    Fixture *s=opaque;++s->reads;s->read_bytes+=(unsigned)n;
    if(at==s->fail_at)return 0;
    for(unsigned i=0;i<s->count;++i)if(s->cell[i].at==at && s->cell[i].size==n) {
        if(at==s->change_at && ++s->change_reads==2u)s->cell[i].value=s->change_value;
        memcpy(out,&s->cell[i].value,n);return 1;
    }
    return 0;
}
static uint32_t current_thread(void *opaque) {
    Fixture *s=opaque;++s->thread_calls;
    if(s->target_change_at && s->thread_calls==s->target_change_at)++s->target.context;
    return s->thread_change_at && s->thread_calls>=s->thread_change_at?s->thread+1u:s->thread;
}
static uintptr_t current_teb(void *opaque) {++((Fixture *)opaque)->teb_calls;return TEB;}
static int source_current(void *opaque,const TtoTarget *target) {
    Fixture *s=opaque;++s->source_calls;
    return s->source_ok && target->image_base==BASE && target->context==CONTEXT &&
        target->hwnd_thread==77u && (!s->source_fail_at || s->source_calls!=s->source_fail_at);
}
static void setup(void) {
    memset(&f,0,sizeof(f));f.thread=77;f.source_ok=1;
    f.target=(TtoTarget){BASE,CONTEXT,77};
    f.ops=(TtoOps){read_metadata,current_thread,current_teb,source_current,&f};
    set(TEB+0x58u,8,TLS_ARRAY);set(TLS_ARRAY,8,TLS_BLOCK);
    set(TLS_BLOCK+0x49E0u,4,1);set(TLS_BLOCK+0x49ACu,1,1);set(TLS_BLOCK+0x49ADu,1,0);
    set(TLS_BLOCK+0x4A28u,4,1);set(TLS_BLOCK+0x47A8u,4,0);
    set(BASE+0x75DE0A8u,8,CONTEXT);set(BASE+0x75DE0B0u,1,1);
    set(BASE+0x8382498u,8,APP);set(APP,8,BASE+0x62914B0u);
    set(BASE+0x62914F8u,8,BASE+0x4072D60u);set(BASE+0x6291528u,8,BASE+0x2C41AD0u);
    set(APP+0x4B8u,4,4);set(APP+0x1A0u,8,IDLER);set(BASE+0x83823E0u,8,IDLER);
    set(IDLER,8,BASE+0x62DBCF0u);set(IDLER+8u,8,LOGIC);set(LOGIC,8,BASE+0x669D440u);
    set(IDLER+0x10u,8,GFX);set(GFX,8,BASE+0x62DEFB8u);set(GFX+0x70u,8,HANDLER);
    set(HANDLER,8,BASE+0x62D21D8u);set(HANDLER+0x40u,8,BASE+0x62EB0D0u);
    set(HANDLER+8u,4,1);set(HANDLER+0x10u,8,LOBBY);
    set(LOBBY,8,BASE+0x647BAA0u);set(LOBBY+0x10u,8,BASE+0x647C570u);
    set(LOBBY+0x60u,8,HANDLER);set(LOBBY+0x28u,8,OWNER);set(OWNER+0xE0u,8,CONTEXT);
}
static int all_zero(const TltoProof *proof) {
    const unsigned char *bytes=(const unsigned char *)proof;
    for(size_t i=0;i<sizeof(*proof);++i)if(bytes[i])return 0;
    return 1;
}
static void refusal(TltoResult expected) {
    TltoProof proof;memset(&proof,0xA5,sizeof(proof));
    CHECK(tlto_sample(&f.ops,&f.target,&proof)==expected);CHECK(all_zero(&proof));
}
static void corrupt(uintptr_t at,size_t size,uint64_t value,TltoResult expected) {
    setup();set(at,size,value);refusal(expected);
}
int main(void) {
    TltoProof proof;setup();CHECK(tlto_sample(&f.ops,&f.target,&proof)==TLTO_OK);
    CHECK(proof.thread==77u && proof.teb==TEB && proof.tls_array==TLS_ARRAY && proof.tls_block==TLS_BLOCK);
    CHECK(proof.context==CONTEXT && proof.gui_index==0u && proof.record_initialized==1u);
    CHECK(proof.application==APP && proof.application_state==4u && proof.idler==IDLER && proof.global_idler==IDLER);
    CHECK(proof.logic==LOGIC && proof.gfx==GFX && proof.handler_raw==HANDLER && proof.handler==HANDLER);
    CHECK(proof.phase==1u && proof.lobby==LOBBY && proof.lobby_handler==HANDLER &&
          proof.owner==OWNER && proof.owner_context==CONTEXT);
    CHECK(f.teb_calls==2u && f.source_calls==4u && f.thread_calls==5u && f.reads==64u && f.read_bytes==430u);

    /* Either native base pointer is allowed; both canonical VTs stay pinned. */
    setup();set(GFX+0x70u,8,HANDLER+0x40u);CHECK(tlto_sample(&f.ops,&f.target,&proof)==TLTO_OK);
    CHECK(proof.handler_raw==HANDLER+0x40u && proof.handler_raw_vtable==BASE+0x62EB0D0u &&
          proof.handler==HANDLER && proof.handler_vtable==BASE+0x62D21D8u);
    setup();f.thread=78;refusal(TLTO_THREAD);CHECK(!f.reads && !f.teb_calls && !f.source_calls);
    setup();f.source_ok=0;refusal(TLTO_SOURCE);CHECK(!f.reads && !f.teb_calls);
    setup();f.source_fail_at=2u;refusal(TLTO_SOURCE);CHECK(f.teb_calls==1u);
    setup();f.source_fail_at=4u;refusal(TLTO_SOURCE);CHECK(f.teb_calls==2u);
    setup();f.thread_change_at=4u;refusal(TLTO_THREAD);
    setup();f.thread_change_at=5u;refusal(TLTO_THREAD);
    setup();f.fail_at=OWNER+0xE0u;refusal(TLTO_READ);
    corrupt(TLS_BLOCK+0x49E0u,4,0,TLTO_PRIMARY);
    corrupt(TLS_BLOCK+0x49ACu,1,0,TLTO_PRIMARY);
    corrupt(TLS_BLOCK+0x49ACu,1,2,TLTO_PRIMARY);
    corrupt(TLS_BLOCK+0x49ADu,1,1,TLTO_PRIMARY);
    corrupt(TLS_BLOCK+0x4A28u,4,0,TLTO_GUI);
    corrupt(TLS_BLOCK+0x47A8u,4,16,TLTO_GUI);
    corrupt(BASE+0x75DE0A8u,8,CONTEXT+0x1000u,TLTO_GUI);
    corrupt(BASE+0x75DE0B0u,1,0,TLTO_GUI);
    corrupt(APP,8,BASE+0x62914B8u,TLTO_APPLICATION);
    corrupt(BASE+0x62914F8u,8,BASE+0x4072D61u,TLTO_APPLICATION);
    corrupt(BASE+0x6291528u,8,BASE+0x2C41AD1u,TLTO_APPLICATION);
    corrupt(APP+0x4B8u,4,3,TLTO_APPLICATION);
    corrupt(BASE+0x83823E0u,8,IDLER+0x1000u,TLTO_IDLER);
    corrupt(IDLER,8,BASE+0x62BD958u,TLTO_IDLER); /* FrontEnd is not Lobby. */
    corrupt(LOGIC,8,BASE+0x669D448u,TLTO_LOGIC);
    corrupt(GFX,8,BASE+0x62DEFC0u,TLTO_GFX);
    corrupt(HANDLER,8,BASE+0x62D21E0u,TLTO_HANDLER);
    corrupt(HANDLER+0x40u,8,BASE+0x62EB0D8u,TLTO_HANDLER);
    corrupt(HANDLER+8u,4,0,TLTO_PHASE);
    corrupt(HANDLER+8u,4,2,TLTO_PHASE);
    corrupt(LOBBY,8,BASE+0x647BAA8u,TLTO_LOBBY);
    corrupt(LOBBY+0x10u,8,BASE+0x647C578u,TLTO_LOBBY);
    corrupt(LOBBY+0x60u,8,HANDLER+0x40u,TLTO_LOBBY);
    corrupt(LOBBY+0x28u,8,0,TLTO_OWNER);
    corrupt(OWNER+0xE0u,8,CONTEXT+0x1000u,TLTO_OWNER);
    setup();set(GFX+0x70u,8,HANDLER+0x40u);set(HANDLER,8,BASE+0x62D21E0u);refusal(TLTO_HANDLER);

    /* A valid second session must not replace the first snapshot silently. */
    setup();set(LOGIC+0x1000u,8,BASE+0x669D440u);
    f.change_at=IDLER+8u;f.change_value=LOGIC+0x1000u;refusal(TLTO_CHANGED);
    setup();f.change_at=TLS_BLOCK+0x49E0u;f.change_value=3u;refusal(TLTO_CHANGED);
    setup();f.change_at=TLS_BLOCK+0x4A28u;f.change_value=3u;refusal(TLTO_CHANGED);
    setup();f.target_change_at=4u;refusal(TLTO_CHANGED);
    setup();set(TLS_BLOCK+0x47A8u,4,15u);set(BASE+0x75DE0A8u+15u*16u,8,CONTEXT);
    set(BASE+0x75DE0B0u+15u*16u,1,1);CHECK(tlto_sample(&f.ops,&f.target,&proof)==TLTO_OK);
    CHECK(proof.gui_index==15u);
    setup();f.ops.frontend_current=NULL;refusal(TLTO_INPUT);
    setup();f.target.hwnd_thread=0;refusal(TLTO_INPUT);CHECK(!f.reads);
    setup();f.target.image_base=UINTPTR_MAX-16u;refusal(TLTO_INPUT);CHECK(!f.reads);
    setup();f.target.context=0;refusal(TLTO_INPUT);CHECK(!f.reads);
    printf("tooltip-lobby-thread-owner: %u/%u PASS\n",checks-failures,checks);
    return failures?1:0;
}
