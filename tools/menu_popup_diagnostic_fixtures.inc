/* Real bounded sampler over owned data. No process/window/game/native call.
 * Exercise both final passes, caps, changing identity, reentrancy and cost.
 */
#include <stdio.h>
#include "../native/menu_mode_popup_diagnostic.h"
#define MPD_FIXTURE_BASE UINT64_C(0x140000000)
#define MPD_FIXTURE_IMAGE 144310272u
typedef struct MpdFixture {
    unsigned char idler[0x20],gfx[0x80],handler[0x50],owner[0x20];
    unsigned char model[2][0x118],manager[2][8],window[2][0xE8],context[2][0x4D0],root[2][8];
    uintptr_t global_idler,array[4];unsigned char blocked;
    MmpTarget target;
    uintptr_t fail_at,change_at;
    unsigned reads,matched,change_match,read_cost,reenter,inner_reason,change_target;
    uint32_t now;
} MpdFixture;
static unsigned mpd_fixture_checks,mpd_fixture_failures;
#define MPD_FIXTURE_CHECK(x) do {++mpd_fixture_checks;if(!(x)){++mpd_fixture_failures;fprintf(stderr,"FAIL line=%u: %s\n",(unsigned)__LINE__,#x);}}while(0)
static void mpd_fixture_ptr(void *p,uintptr_t v){memcpy(p,&v,8u);}
static void mpd_fixture_u32(void *p,uint32_t v){memcpy(p,&v,4u);}
static uint32_t mpd_fixture_clock(void *opaque){return ((MpdFixture *)opaque)->now;}
static int mpd_fixture_read(void *opaque,uintptr_t at,void *out,size_t size);
static MmpOps mpd_fixture_ops(MpdFixture *f){return (MmpOps){mpd_fixture_read,mpd_fixture_clock,f};}
static void mpd_fixture_setup(MpdFixture *f) {
    memset(f,0,sizeof(*f));f->blocked=1u;f->global_idler=(uintptr_t)f->idler;
    mpd_fixture_ptr(f->idler,MPD_FIXTURE_BASE+0x62DBCF0u);mpd_fixture_ptr(f->idler+0x10u,(uintptr_t)f->gfx);
    mpd_fixture_ptr(f->gfx,MPD_FIXTURE_BASE+0x62DEFB8u);mpd_fixture_ptr(f->gfx+0x40u,(uintptr_t)f->owner);
    mpd_fixture_ptr(f->gfx+0x70u,(uintptr_t)(f->handler+0x40u));
    mpd_fixture_ptr(f->handler,MPD_FIXTURE_BASE+0x62D21D8u);mpd_fixture_u32(f->handler+8u,1u);
    mpd_fixture_ptr(f->handler+0x40u,MPD_FIXTURE_BASE+0x62EB0D0u);
    mpd_fixture_ptr(f->owner+8u,(uintptr_t)f->array);mpd_fixture_u32(f->owner+0x10u,4u);mpd_fixture_u32(f->owner+0x14u,1u);
    for(unsigned i=0;i<2u;++i) {
        f->array[i]=(uintptr_t)f->model[i];mpd_fixture_ptr(f->model[i],MPD_FIXTURE_BASE+0x630A140u);
        mpd_fixture_ptr(f->model[i]+0x10u,MPD_FIXTURE_BASE+0x62FD5D0u);mpd_fixture_ptr(f->model[i]+0x20u,MPD_FIXTURE_BASE+0x62F5DA0u);
        mpd_fixture_ptr(f->model[i]+0x38u,(uintptr_t)f->window[i]);mpd_fixture_ptr(f->model[i]+0x70u,(uintptr_t)f->model[i]);
        mpd_fixture_ptr(f->model[i]+0x110u,(uintptr_t)f->manager[i]);mpd_fixture_ptr(f->manager[i],MPD_FIXTURE_BASE+0x62FA988u);
        mpd_fixture_ptr(f->window[i],MPD_FIXTURE_BASE+0x6565C10u);mpd_fixture_ptr(f->window[i]+0xE0u,(uintptr_t)f->context[i]);
        mpd_fixture_ptr(f->context[i]+0xD8u,(uintptr_t)f->root[i]);
    }
    f->target=(MmpTarget){MPD_FIXTURE_BASE,(uintptr_t)f->manager[0],(uintptr_t)f->context[0],MPD_FIXTURE_IMAGE,1u};
}
static int mpd_fixture_read(void *opaque,uintptr_t at,void *out,size_t size) {
    MpdFixture *f=opaque;const unsigned char *source=NULL;++f->reads;f->now+=f->read_cost;
    if(f->change_target){f->change_target=0;f->target.mode_refused=0u;}
    if(f->reenter) {
        f->reenter=0;MmpOps ops=mpd_fixture_ops(f);MmpSample inner;
        mmp_sample(&ops,&f->target,&inner);f->inner_reason=inner.reason;
    }
    if(at==f->fail_at)return 0;
    if(at==MPD_FIXTURE_BASE+0x83570CCu && size==1u)source=&f->blocked;
    else if(at==MPD_FIXTURE_BASE+0x83823E0u && size==8u)source=(const unsigned char *)&f->global_idler;
#define MPD_FIXTURE_MAP(field) do {uintptr_t begin=(uintptr_t)(f->field);if(!source && at>=begin && at-begin<=sizeof(f->field) && size<=sizeof(f->field)-(size_t)(at-begin))source=(const unsigned char *)(f->field)+(at-begin);}while(0)
    MPD_FIXTURE_MAP(idler);MPD_FIXTURE_MAP(gfx);MPD_FIXTURE_MAP(handler);MPD_FIXTURE_MAP(owner);MPD_FIXTURE_MAP(array);
    MPD_FIXTURE_MAP(model);MPD_FIXTURE_MAP(manager);MPD_FIXTURE_MAP(window);MPD_FIXTURE_MAP(context);MPD_FIXTURE_MAP(root);
#undef MPD_FIXTURE_MAP
    if(!source)return 0;memcpy(out,source,size);
    if(at==f->change_at && ++f->matched==f->change_match)((unsigned char *)out)[0]^=1u;
    return 1;
}
static void mpd_fixture_sample(MpdFixture *f,MmpSample *out) {MmpOps ops=mpd_fixture_ops(f);mmp_sample(&ops,&f->target,out);}
static unsigned mpd_fixture_run(unsigned *failures_out) {
    mpd_fixture_checks=mpd_fixture_failures=0u;
    MpdFixture f;MmpSample out;wchar_t text[768];
    mpd_fixture_setup(&f);mpd_fixture_sample(&f,&out);
    MPD_FIXTURE_CHECK(out.complete && out.reason==MMP_OK && out.owner_known && out.count==1u);
    MPD_FIXTURE_CHECK(out.typed==1u && out.scanned==1u && out.foreign==0u && out.block==1u);
    MPD_FIXTURE_CHECK(out.entry[0].manager_matches_request && out.entry[0].context_matches_request);
    MPD_FIXTURE_CHECK(out.reads==3u*out.ranges && out.reads==f.reads && out.ranges<=MMP_RANGES && out.bytes<=MMP_BYTES);
    MPD_FIXTURE_CHECK(mmp_format(&out,text,768u)>0u && wcsstr(text,L"activation_proof=0") && !wcsstr(text,L"pointer="));
    MPD_FIXTURE_CHECK(!mmp_format(&out,text,4u) && !text[0]);
    mpd_fixture_setup(&f);mpd_fixture_u32(f.owner+0x14u,2u);f.model[1][0xC8u]=1u;f.context[1][0x168u]=8u;mpd_fixture_sample(&f,&out);
    MPD_FIXTURE_CHECK(out.complete && out.typed==2u && out.count==2u && out.scanned==2u);
    MPD_FIXTURE_CHECK(out.entry[1].completed && out.entry[1].processing==8u && !out.entry[1].manager_matches_request && !out.entry[1].context_matches_request);
    MPD_FIXTURE_CHECK(out.ranges<=MMP_RANGES && out.bytes<=MMP_BYTES && out.reads==out.ranges*3u);
    mpd_fixture_setup(&f);mpd_fixture_ptr(f.gfx+0x70u,(uintptr_t)f.handler);mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(out.complete && out.phase==1u);
    mpd_fixture_setup(&f);mpd_fixture_u32(f.owner+0x14u,0u);mpd_fixture_sample(&f,&out);
    MPD_FIXTURE_CHECK(out.complete && out.owner_known && !out.count && !out.scanned && !out.typed);
    mpd_fixture_setup(&f);mpd_fixture_u32(f.owner+0x14u,3u);f.fail_at=(uintptr_t)f.array;mpd_fixture_sample(&f,&out);
    MPD_FIXTURE_CHECK(out.complete && out.reason==MMP_CAPPED && out.owner_known && out.count==3u && !out.scanned && !out.typed);
    mpd_fixture_setup(&f);mpd_fixture_ptr(f.model[0],MPD_FIXTURE_BASE+0x6316EB8u);f.fail_at=(uintptr_t)(f.model[0]+0x70u);mpd_fixture_sample(&f,&out);
    MPD_FIXTURE_CHECK(out.complete && out.foreign==1u && out.scanned==1u && !out.typed && !out.entry[0].window);
    mpd_fixture_setup(&f);mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(out.complete && out.typed);
    f.blocked=0u;f.reads=0;mpd_fixture_sample(&f,&out);
    MPD_FIXTURE_CHECK(out.complete && out.reason==MMP_BLOCK_CLEARED && !out.block && !out.owner_known && !out.count && !out.typed && !out.entry[0].model);
    MPD_FIXTURE_CHECK(f.reads==3u && out.ranges==1u);
    mpd_fixture_setup(&f);f.target.mode_refused=0u;mpd_fixture_sample(&f,&out);
    MPD_FIXTURE_CHECK(!out.active && !out.complete && out.reason==MMP_INACTIVE && !f.reads);
    MPD_FIXTURE_CHECK(!mmp_format(&out,text,768u));
    mpd_fixture_setup(&f);f.blocked=2u;mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_SHAPE && !out.block && !out.owner_known);
    mpd_fixture_setup(&f);mpd_fixture_ptr(f.gfx,MPD_FIXTURE_BASE+0x630A140u);mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_SHAPE && out.stage==MMP_STAGE_GFX);
    mpd_fixture_setup(&f);mpd_fixture_u32(f.handler+8u,2u);mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.stage==MMP_STAGE_HANDLER);
    mpd_fixture_setup(&f);mpd_fixture_u32(f.owner+0x10u,0u);mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.stage==MMP_STAGE_LIST);
    mpd_fixture_setup(&f);mpd_fixture_u32(f.owner+0x14u,2u);f.array[1]=f.array[0];mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_SHAPE && !out.typed);
    mpd_fixture_setup(&f);mpd_fixture_ptr(f.model[0]+0x70u,0u);mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.stage==MMP_STAGE_MODEL && !out.count);
    mpd_fixture_setup(&f);f.model[0][0xC8u]=2u;mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_SHAPE);
    mpd_fixture_setup(&f);mpd_fixture_ptr(f.window[0],MPD_FIXTURE_BASE+0x630A140u);mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.stage==MMP_STAGE_WINDOW);
    mpd_fixture_setup(&f);f.fail_at=(uintptr_t)(f.context[0]+0xD8u);mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_READ && !out.typed);
    for(unsigned pass=1u;pass<=2u;++pass) {
        mpd_fixture_setup(&f);f.change_at=(uintptr_t)(f.context[0]+0x4C4u);f.change_match=pass+1u;mpd_fixture_sample(&f,&out);
        MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_MUTATION && out.pass==pass && out.stage==MMP_STAGE_FINAL);
        MPD_FIXTURE_CHECK(!out.count && !out.owner_known && !out.typed && !out.entry[0].model);
    }
    mpd_fixture_setup(&f);f.change_at=MPD_FIXTURE_BASE+0x83570CCu;f.change_match=2u;mpd_fixture_sample(&f,&out);
    MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_MUTATION && out.pass==1u);
    mpd_fixture_setup(&f);f.read_cost=1u;mpd_fixture_sample(&f,&out);
    MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_DEADLINE && f.reads==MMP_MS && !out.owner_known);
    mpd_fixture_setup(&f);f.now=UINT32_MAX-1u;f.read_cost=1u;mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_DEADLINE && out.elapsed_ms==MMP_MS);
    mpd_fixture_setup(&f);f.reenter=1u;mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(out.complete && f.inner_reason==MMP_REENTRANT && !mmp_sampling);
    mpd_fixture_setup(&f);f.change_target=1u;mpd_fixture_sample(&f,&out);MPD_FIXTURE_CHECK(!out.complete && out.reason==MMP_MUTATION && !out.typed);
    mpd_fixture_setup(&f);MmpOps ops=mpd_fixture_ops(&f);mmp_sample(NULL,&f.target,&out);MPD_FIXTURE_CHECK(out.reason==MMP_INPUT && !out.complete);
    mmp_sample(&ops,NULL,&out);MPD_FIXTURE_CHECK(out.reason==MMP_INPUT && !out.complete);mmp_sample(&ops,&f.target,NULL);
    MmpScope scope={0};scope.ops=&ops;scope.start=f.now;scope.count=MMP_RANGES;unsigned char byte=0;
    MPD_FIXTURE_CHECK(!mmp_read(&scope,MPD_FIXTURE_BASE+0x83570CCu,&byte,1u) && scope.reason==MMP_LIMIT);
    scope.count=0;scope.used=MMP_BYTES;MPD_FIXTURE_CHECK(!mmp_read(&scope,MPD_FIXTURE_BASE+0x83570CCu,&byte,1u) && scope.reason==MMP_LIMIT);
    MPD_FIXTURE_CHECK(!mmp_read(&scope,0u,&byte,1u) && scope.reason==MMP_INPUT);
    if(failures_out)*failures_out=mpd_fixture_failures;return mpd_fixture_checks;
}
