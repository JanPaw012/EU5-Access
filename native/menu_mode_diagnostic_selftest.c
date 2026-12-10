/* Actual diagnostic sampler over owned scalar layouts, including both final
 * passes. The sparse EXE/TLS mapping is the only service seam. No EU5, window,
 * native getter/Mode/predicate/event, input, file I/O or private text is used. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "menu_mode_diagnostic.inc"
#define MMF_BASE UINT64_C(0x140000000)
#define MMF_IMAGE 144310272u
typedef struct MmfFixture {
    unsigned char teb[0x60],tls[0x4A30],manager[0x90],single[0x20],button[0xA20],record[0x270];
    uintptr_t tls_array,service;
    unsigned char block,occupied;
    uint32_t now,read_cost;
    unsigned reads,denied,mutate_at,matched,reenter,inner_reason,partial;
    uintptr_t fail_at,change_at;
    unsigned change_size;
    MenuModeTarget target;
} MmfFixture;
static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;fprintf(stderr,"FAIL line=%u: %s\n",(unsigned)__LINE__,#x);}}while(0)
static void mmf_u32(void *p,uint32_t v){memcpy(p,&v,4u);}
static void mmf_ptr(void *p,uintptr_t v){memcpy(p,&v,8u);}
static uint32_t mmf_clock(void *opaque){return ((MmfFixture *)opaque)->now;}
static int mmf_read(void *opaque,uintptr_t at,void *out,size_t size);
static MenuModeOps mmf_ops(MmfFixture *f){return (MenuModeOps){mmf_read,mmf_clock,f};}
static void mmf_setup(MmfFixture *f) {
    memset(f,0,sizeof(*f));
    f->tls_array=(uintptr_t)f->tls;
    mmf_ptr(f->teb+0x58u,(uintptr_t)&f->tls_array);
    mmf_u32(f->tls+0x4A28u,1u);mmf_u32(f->tls+0x47A8u,2u);
    f->service=UINT64_C(0x123456789ABC);f->occupied=1u; /* Opaque; NEVER followed. */
    mmf_ptr(f->manager,MMF_BASE+0x62FA988u);
    mmf_ptr(f->manager+0x88u,(uintptr_t)f->single);
    mmf_ptr(f->single,MMF_BASE+0x631D9B8u);
    mmf_ptr(f->single+0x10u,(uintptr_t)f->button);
    mmf_ptr(f->button+0xA08u,(uintptr_t)f->record);
    mmf_u32(f->button+0xA10u,1u);mmf_u32(f->button+0xA14u,1u);
    f->record[0xD0u]=99u; /* Raw property marker, not BOOL==1. */
    f->target=(MenuModeTarget){MMF_BASE,(uintptr_t)f->teb,(uintptr_t)f->button,
        (uintptr_t)f->manager,(uintptr_t)f->single,0u,MMF_IMAGE};
}
static int mmf_read(void *opaque,uintptr_t at,void *out,size_t size) {
    MmfFixture *f=opaque;const void *source=NULL;++f->reads;
    if(f->reenter) {
        f->reenter=0u;MenuModeSample nested={0};MenuModeOps ops=mmf_ops(f);
        menu_mode_sample(&ops,&f->target,&nested);f->inner_reason=nested.reason;
    }
    if(at==f->fail_at){if(f->partial)memset(out,0xFF,size);++f->denied;return 0;}
    /* Exact active fields only: registry padding, service contents, compiled
     * payloads and unrelated fields deliberately have no readable mapping. */
#define MMF_FIELD(address,bytes,pointer) if(at==(uintptr_t)(address) && size==(bytes))source=(pointer)
    MMF_FIELD(MMF_BASE+0x83570CCu,1u,&f->block);
    MMF_FIELD(MMF_BASE+0x75DE0A8u+2u*16u,8u,&f->service);
    MMF_FIELD(MMF_BASE+0x75DE0A8u+2u*16u+8u,1u,&f->occupied);
    MMF_FIELD(f->teb+0x58u,8u,f->teb+0x58u);
    MMF_FIELD(&f->tls_array,8u,&f->tls_array);
    MMF_FIELD(f->tls+0x4A28u,4u,f->tls+0x4A28u);
    MMF_FIELD(f->tls+0x47A8u,4u,f->tls+0x47A8u);
    MMF_FIELD(f->manager,8u,f->manager);
    MMF_FIELD(f->manager+0x88u,8u,f->manager+0x88u);
    MMF_FIELD(f->manager+0x10u,8u,f->manager+0x10u);
    MMF_FIELD(f->single,8u,f->single);
    MMF_FIELD(f->single+0x10u,8u,f->single+0x10u);
    MMF_FIELD(f->single+0x18u,4u,f->single+0x18u);
    MMF_FIELD(f->button+0xA08u,16u,f->button+0xA08u);
    MMF_FIELD(f->record+0x268u,1u,f->record+0x268u);
    MMF_FIELD(f->record+0xD0u,1u,f->record+0xD0u);
    MMF_FIELD(f->record+0xB4u,12u,f->record+0xB4u);
#undef MMF_FIELD
    if(!source){++f->denied;return 0;}
    memcpy(out,source,size);
    if(at==f->change_at && size==f->change_size && ++f->matched==f->mutate_at)
        ((unsigned char *)(uintptr_t)source)[0]^=1u;
    f->now+=f->read_cost;return 1;
}
static MenuModeSample mmf_sample(MmfFixture *f) {
    MenuModeSample s={0};MenuModeOps ops=mmf_ops(f);menu_mode_sample(&ops,&f->target,&s);return s;
}
static void mmf_baseline(MmfFixture *f) {
    mmf_setup(f);MenuModeSample s=mmf_sample(f);
    CHECK(s.state==1u && s.reason==MMD_OK && s.stage==MMD_STAGE_NONE && !s.pass);
    CHECK(s.known==255u && s.block==0u && s.d0==99u && s.tag==0u);
    CHECK(menu_mode_tls_bits(&s)==7u && !menu_mode_code_bits(&s));
    CHECK(s.service==f->service && s.owner==(uintptr_t)f->button && s.array==(uintptr_t)f->record);
    CHECK(f->reads==51u && !f->denied && !menu_mode_sampling);
    /* Coherent observations can show a real blocker, not permission to act.
     * The actual Mode results are supplied separately by its single calls. */
    for(unsigned i=0;i<4u;++i) {
        mmf_setup(f);
        if(i==0u)f->block=5u;
        if(i==1u)f->service=0u;
        if(i==2u)f->record[0xD0u]=0u;
        if(i==3u)f->record[0xD0u]=1u;
        s=mmf_sample(f);
        CHECK(s.state && s.known==255u && !f->denied && f->reads==51u);
        CHECK(i!=0u || s.block==5u);
        CHECK(i!=1u || menu_mode_tls_bits(&s)==3u);
        CHECK(i<2u || s.d0==(i==2u?0u:1u));
    }
}
static void mmf_refusals(MmfFixture *f) {
    for(unsigned i=0;i<15u;++i) {
        mmf_setup(f);unsigned expected=MMD_SHAPE;
        switch(i) {
        case 0:mmf_u32(f->tls+0x4A28u,0u);expected=MMD_TLS_INIT;break;
        case 1:mmf_u32(f->tls+0x47A8u,UINT32_MAX);expected=MMD_TLS_INDEX;break;
        case 2:mmf_u32(f->tls+0x47A8u,MMF_IMAGE/16u);expected=MMD_TLS_INDEX;break;
        case 3:f->occupied=0u;expected=MMD_TLS_SLOT;break;
        case 4:mmf_ptr(f->manager,MMF_BASE+1u);break;
        case 5:mmf_ptr(f->manager+0x88u,(uintptr_t)f->single+8u);break;
        case 6:mmf_ptr(f->manager+0x10u,(uintptr_t)f->single);break;
        case 7:mmf_ptr(f->single,MMF_BASE+0x631D9B9u);break;
        case 8:mmf_ptr(f->single+0x10u,(uintptr_t)f->button+8u);break;
        case 9:mmf_u32(f->single+0x18u,1u);break;
        case 10:mmf_u32(f->button+0xA14u,2u);break;
        case 11:mmf_u32(f->button+0xA10u,0u);break;
        case 12:f->record[0x268u]=1u;break;
        case 13:mmf_u32(f->record+0xB4u,1u);break;
        default:f->fail_at=(uintptr_t)f->manager+0x88u;expected=MMD_READ;break;
        }
        MenuModeSample s=mmf_sample(f);
        CHECK(!s.state && s.reason==expected && !s.pass && !menu_mode_sampling);
        CHECK(f->reads<51u && f->denied==(i==14u?1u:0u));
        CHECK(i!=12u || !(s.known&128u)); /* Tag never follows compiled payload. */
    }
    mmf_setup(f);f->tls_array=UINTPTR_MAX-1u;
    MenuModeSample s=mmf_sample(f);CHECK(!s.state && s.reason==MMD_INPUT && !f->denied);
    mmf_setup(f);f->target.confirm=(uintptr_t)f->single;
    s=mmf_sample(f);CHECK(!s.state && s.reason==MMD_INPUT && !f->reads);
    mmf_setup(f);f->target.image_size=0x75DE0A8u;
    s=mmf_sample(f);CHECK(!s.state && s.reason==MMD_INPUT && !f->reads);
    mmf_setup(f);f->partial=1u;f->fail_at=(uintptr_t)f->tls+0x4A28u;
    s=mmf_sample(f);
    CHECK(!s.state && s.reason==MMD_READ && !s.tls_init && s.known==1u);
    mmf_setup(f);mmf_u32(f->tls+0x47A8u,MENU_MODE_DIAGNOSTIC_TLS_INDICES);
    s=mmf_sample(f);CHECK(!s.state && s.reason==MMD_TLS_INDEX && f->reads==5u && !f->denied);
}
static void mmf_races(MmfFixture *f) {
    for(unsigned pass=1u;pass<=2u;++pass) {
        mmf_setup(f);f->change_at=(uintptr_t)f->record+0xD0u;f->change_size=1u;f->mutate_at=pass;
        MenuModeSample s=mmf_sample(f);
        CHECK(!s.state && s.reason==MMD_MUTATION && s.stage==MMD_STAGE_FINAL && s.pass==pass);
        CHECK(s.d0==99u && f->record[0xD0u]==98u && !f->denied && !menu_mode_sampling);
    }
    mmf_setup(f);f->reenter=1u;MenuModeSample s=mmf_sample(f);
    CHECK(s.state && f->inner_reason==MMD_REENTRANT && f->reads==51u);
    for(unsigned wrap=0u;wrap<2u;++wrap) {
        mmf_setup(f);f->read_cost=1u;f->now=wrap?UINT32_MAX-2u:0u;s=mmf_sample(f);
        CHECK(!s.state && s.reason==MMD_DEADLINE && f->reads==MENU_MODE_DIAGNOSTIC_MS);
        CHECK(!menu_mode_sampling);
    }
    /* Limits belong to the diagnostic scope alone, not activation/RDS. */
    mmf_setup(f);MenuModeOps ops=mmf_ops(f);MenuModeScope scope={0};scope.ops=&ops;
    scope.count=MENU_MODE_DIAGNOSTIC_RANGES;unsigned char byte=0;
    CHECK(!menu_mode_read(&scope,MMF_BASE+0x83570CCu,&byte,1u) && scope.reason==MMD_LIMIT && !f->reads);
    memset(&scope,0,sizeof(scope));scope.ops=&ops;scope.used=MENU_MODE_DIAGNOSTIC_BYTES;
    CHECK(!menu_mode_read(&scope,MMF_BASE+0x83570CCu,&byte,1u) && scope.reason==MMD_LIMIT && !f->reads);
}
static void mmf_pair(MmfFixture *f) {
    MenuModeDiagnostic d={0},zero={0};wchar_t text[MENU_MODE_DIAGNOSTIC_TEXT];
    mmf_setup(f);MenuModeOps ops=mmf_ops(f);
    menu_mode_diagnostic_before(&d,0,&ops,&f->target);menu_mode_diagnostic_after(&d,&ops,&f->target);
    CHECK(!memcmp(&d,&zero,sizeof(d)) && !f->reads);
    menu_mode_diagnostic_before(&d,1,&ops,&f->target);
    CHECK(d.before.state && d.seen==0u && !d.pair_state);
    menu_mode_diagnostic_result(&d,0u,1u);menu_mode_diagnostic_result(&d,1u,0u);
    menu_mode_diagnostic_result(&d,0u,0u); /* A result is captured once, no extra Mode call. */
    menu_mode_diagnostic_after(&d,&ops,&f->target);
    CHECK(d.single==1u && !d.confirm && d.seen==3u && d.pair_state && !d.pair_changed);
    CHECK(f->reads==102u && !f->denied);
    menu_mode_diagnostic_after(&d,&ops,&f->target);CHECK(f->reads==102u);
    unsigned length=menu_mode_diagnostic_format(&d,text,MENU_MODE_DIAGNOSTIC_TEXT);
    CHECK(length && wcslen(text)==length && wcsstr(text,L"seen=3 single=1 confirm=0 pair_state=1 changed=0")!=NULL);
    CHECK(wcsstr(text,L"pre_known=255 pre_block=0 pre_tls=7 pre_d0=99 pre_codes=0")!=NULL);
    CHECK(wcsstr(text,L"123456789ABC")==NULL); /* Opaque pointers never enter the line. */
    for(unsigned i=0;i<3u;++i) {
        mmf_setup(f);ops=mmf_ops(f);menu_mode_diagnostic_before(&d,1,&ops,&f->target);
        menu_mode_diagnostic_result(&d,0u,0u);menu_mode_diagnostic_result(&d,1u,0u);
        if(i==0u)f->block=1u;
        if(i==1u)f->service=0u;
        if(i==2u)f->record[0xD0u]=1u;
        menu_mode_diagnostic_after(&d,&ops,&f->target);
        CHECK(d.before.state && d.after.state && !d.pair_state && d.pair_changed==(1u<<(i==2u?4u:i)));
    }
    mmf_setup(f);ops=mmf_ops(f);menu_mode_diagnostic_before(&d,1,&ops,&f->target);
    menu_mode_diagnostic_result(&d,0u,0u); /* Native fault before second return: pair UNKNOWN. */
    CHECK(menu_mode_diagnostic_format(&d,text,MENU_MODE_DIAGNOSTIC_TEXT) && !d.pair_state && d.seen==1u && !d.after_done);
    f->fail_at=(uintptr_t)f->manager;menu_mode_diagnostic_after(&d,&ops,&f->target);
    CHECK(!d.after.state && !d.pair_state && d.after.reason==MMD_READ);
    menu_mode_diagnostic_before(&d,0,&ops,&f->target);
    CHECK(!memcmp(&d,&zero,sizeof(d)));
    CHECK(!menu_mode_diagnostic_format(&d,text,MENU_MODE_DIAGNOSTIC_TEXT) && !text[0]);
    /* Conservative full uint-width formatting bound, including future raw
     * samples. Prefix/suffix265 is the existing activation_log max with CRLF. */
    memset(&d,0,sizeof(d));d.active=1u;
    d.seen=d.single=d.confirm=d.pair_state=d.pair_changed=UINT32_MAX;
    d.before.state=d.before.reason=d.before.stage=d.before.pass=d.before.known=UINT32_MAX;
    d.after.state=d.after.reason=d.after.stage=d.after.pass=d.after.known=UINT32_MAX;
    d.before.block=d.before.d0=d.after.block=d.after.d0=255u;
    d.before.tls_init=d.after.tls_init=1u;d.before.occupied=d.after.occupied=1u;
    d.before.service=d.after.service=1u;d.before.codes[0]=d.before.codes[1]=d.before.codes[2]=1u;
    d.after.codes[0]=d.after.codes[1]=d.after.codes[2]=1u;
    length=menu_mode_diagnostic_format(&d,text,MENU_MODE_DIAGNOSTIC_TEXT);
    CHECK(length && length+265u+1u<768u);
    wchar_t small[MENU_MODE_DIAGNOSTIC_TEXT+1u];
    for(unsigned i=0;i<MENU_MODE_DIAGNOSTIC_TEXT+1u;++i)small[i]=(wchar_t)0x1234;
    CHECK(!menu_mode_diagnostic_format(&d,small,1u) && !small[0] && small[1]==(wchar_t)0x1234);
    CHECK(!menu_mode_diagnostic_format(&d,small,length) && !small[0] && small[length]==(wchar_t)0x1234);
    CHECK(menu_mode_diagnostic_format(&d,small,length+1u)==length && !small[length] && small[length+1u]==(wchar_t)0x1234);
    CHECK(!menu_mode_diagnostic_format(NULL,text,MENU_MODE_DIAGNOSTIC_TEXT) && !text[0]);
}
int main(void) {
    MmfFixture fixture;
    mmf_baseline(&fixture);mmf_refusals(&fixture);mmf_races(&fixture);mmf_pair(&fixture);
    printf("menu_mode_diagnostic checks=%u failures=%u\n",checks,failures);return failures?1:0;
}

