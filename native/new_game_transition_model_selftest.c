/* Synthetic subsystem identity only. No EU5, game methods, GUI, hooks,
 * country selection, private payloads, configuration or campaign start. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t ngt_fixture_base=0x10000000u,ngt_app,ngt_idler;
static unsigned char ngt_app_vtable[0x148],ngt_change_value[8];
static uintptr_t ngt_change_address,ngt_change_memory,ngt_fail_address;
static SIZE_T ngt_change_size;
static unsigned ngt_change_reads,ngt_change_after;
static BOOL ngt_fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address,start=ngt_fixture_base+0x62914B0u;BOOL ok=FALSE;
    if(at==ngt_fail_address) {if(got) *got=0;return FALSE;}
    if(at==ngt_fixture_base+0x8382498u && size==8) {memcpy(out,&ngt_app,8);ok=TRUE;}
    else if(at==ngt_fixture_base+0x83823E0u && size==8) {memcpy(out,&ngt_idler,8);ok=TRUE;}
    else if(at>=start && at-start<=sizeof(ngt_app_vtable) && size<=sizeof(ngt_app_vtable)-(at-start)) {
        memcpy(out,ngt_app_vtable+(at-start),size);ok=TRUE;
    }
    if(ok) {if(got) *got=size;} else ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && at==ngt_change_address && size==ngt_change_size && ++ngt_change_reads==ngt_change_after)
        memcpy((void *)ngt_change_memory,ngt_change_value,ngt_change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)ngt_fixture_base)
#define ReadProcessMemory ngt_fixture_read
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#include "new_game_transition_model.inc"
#undef ReadProcessMemory
#include <stdlib.h>
static unsigned ngt_checks;
#define CHECK(x) do {++ngt_checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
typedef struct NgtFixture {
    _Alignas(8) unsigned char app[0xB0],stage[8],idler[0x18],logic[8],gfx[0x78],handler[0x48];
    _Alignas(8) unsigned char alternate_app[0xB0],alternate_idler[0x18];
    _Alignas(8) unsigned char alternate_stage[8],alternate_logic[8],alternate_gfx[0x78],alternate_handler[0x48];
} NgtFixture;
static void ngt_ptr(unsigned char *p,unsigned off,uintptr_t value) {memcpy(p+off,&value,8);}
static void ngt_word(unsigned char *p,unsigned off,uint32_t value) {memcpy(p+off,&value,4);}
static BOOL ngt_zero(const void *p,SIZE_T size) {
    const unsigned char *bytes=p;for(SIZE_T i=0;i<size;++i) if(bytes[i]) return FALSE;return TRUE;
}
static void ngt_stop_change(void) {
    ngt_change_address=ngt_change_memory=ngt_fail_address=0;ngt_change_size=0;ngt_change_reads=ngt_change_after=0;
    SecureZeroMemory(ngt_change_value,sizeof(ngt_change_value));
}
static void ngt_change(uintptr_t at,uintptr_t memory,const void *value,SIZE_T size,unsigned after) {
    ngt_change_address=at;ngt_change_memory=memory;ngt_change_size=size;ngt_change_reads=0;ngt_change_after=after;
    memcpy(ngt_change_value,value,size);
}
static void ngt_init(NgtFixture *f) {
    ngt_stop_change();ZeroMemory(f,sizeof(*f));ZeroMemory(ngt_app_vtable,sizeof(ngt_app_vtable));
    ngt_app=(uintptr_t)f->app;ngt_idler=(uintptr_t)f->idler;
    ngt_ptr(f->app,0,ngt_fixture_base+0x62914B0u);ngt_ptr(f->app,0xA8,(uintptr_t)f->stage);
    ngt_ptr(ngt_app_vtable,0x80,ngt_fixture_base+0x2C41FC0u);ngt_ptr(ngt_app_vtable,0x140,ngt_fixture_base+0x6D5810u);
    ngt_ptr(f->stage,0,ngt_fixture_base+0x6298CE8u);ngt_ptr(f->idler,0,ngt_fixture_base+0x62DBCF0u);
    ngt_ptr(f->idler,8,(uintptr_t)f->logic);ngt_ptr(f->idler,0x10,(uintptr_t)f->gfx);
    ngt_ptr(f->logic,0,ngt_fixture_base+0x669D440u);ngt_ptr(f->gfx,0,ngt_fixture_base+0x62DEFB8u);
    ngt_ptr(f->gfx,0x70,(uintptr_t)f->handler+0x40u);
    ngt_ptr(f->handler,0,ngt_fixture_base+0x62D21D8u);ngt_ptr(f->handler,0x40,ngt_fixture_base+0x62EB0D0u);
    ngt_word(f->handler,8,1);
    memcpy(f->alternate_app,f->app,sizeof(f->app));memcpy(f->alternate_idler,f->idler,sizeof(f->idler));
    memcpy(f->alternate_stage,f->stage,sizeof(f->stage));memcpy(f->alternate_logic,f->logic,sizeof(f->logic));
    memcpy(f->alternate_gfx,f->gfx,sizeof(f->gfx));memcpy(f->alternate_handler,f->handler,sizeof(f->handler));
}
#define REJECT(f) do {NgSessionIdentity rejected;memset(&rejected,0xCC,sizeof(rejected)); \
    CHECK(!ng_session_identity(&rejected));CHECK(ngt_zero(&rejected,sizeof(rejected)));ngt_init(f);} while(0)
static void ngt_positive(NgtFixture *f) {
    NgSessionIdentity s,other;
    CHECK(ng_session_identity_sample(&s));CHECK(ng_session_identity(&other));CHECK(!memcmp(&s,&other,sizeof(s)));
    CHECK(s.app==(uintptr_t)f->app && s.idler==(uintptr_t)f->idler && s.stage==(uintptr_t)f->stage &&
        s.logic==(uintptr_t)f->logic && s.gfx==(uintptr_t)f->gfx && s.handler==(uintptr_t)f->handler &&
        s.handler_raw==(uintptr_t)f->handler+0x40u && s.phase==1);
    ngt_ptr(f->gfx,0x70,(uintptr_t)f->handler);CHECK(ng_session_identity(&other));
    CHECK(other.handler==s.handler && other.handler_raw==other.handler && other.handler_raw_vtable==s.handler_vtable);
    /* No readiness semantics are inferred, and adjacent padding is ignored. */
    ngt_word(f->handler,8,0);CHECK(ng_session_identity(&s) && s.phase==0);
    ngt_word(f->handler,8,UINT32_MAX);CHECK(ng_session_identity(&s) && s.phase==UINT32_MAX);
    memset(f->handler+12,0xAD,0x40u-12u);memset(f->app+8,0xEF,0xA8u-8u);
    CHECK(ng_session_identity(&other) && !memcmp(&s,&other,sizeof(s)));ngt_init(f);
    CHECK(!ng_session_identity(NULL));CHECK(!ng_session_identity_sample(NULL));
}
static void ngt_negative(NgtFixture *f) {
    ngt_app=0;REJECT(f);ngt_app=(uintptr_t)f->app+1;REJECT(f);ngt_idler=0;REJECT(f);
    ngt_ptr(f->app,0,ngt_fixture_base+0x666C990u);REJECT(f);
    ngt_ptr(ngt_app_vtable,0x80,ngt_fixture_base+0x2C41FC8u);REJECT(f);
    ngt_ptr(ngt_app_vtable,0x140,ngt_fixture_base+0x6D5818u);REJECT(f);
    ngt_ptr(f->app,0xA8,0);REJECT(f);ngt_ptr(f->stage,0,ngt_fixture_base+0x6298CF0u);REJECT(f);
    ngt_ptr(f->idler,0,ngt_fixture_base+0x62BD958u);REJECT(f);
    ngt_ptr(f->idler,8,0);REJECT(f);ngt_ptr(f->logic,0,ngt_fixture_base+0x62BD220u);REJECT(f);
    ngt_ptr(f->idler,0x10,0);REJECT(f);ngt_ptr(f->gfx,0,ngt_fixture_base+0x62DEFC0u);REJECT(f);
    ngt_ptr(f->gfx,0x70,0);REJECT(f);ngt_ptr(f->gfx,0x70,(uintptr_t)f->handler+8);REJECT(f);
    ngt_ptr(f->handler,0,ngt_fixture_base+0x62D21E0u);REJECT(f);
    ngt_ptr(f->handler,0x40,ngt_fixture_base+0x62EB0D8u);REJECT(f);
    ngt_ptr(f->gfx,0x70,(uintptr_t)f->handler);ngt_ptr(f->handler,0x40,0);REJECT(f);
    const uintptr_t failed[]={ngt_fixture_base+0x8382498u,ngt_fixture_base+0x83823E0u,
        ngt_fixture_base+0x62914B0u+0x80u,ngt_fixture_base+0x62914B0u+0x140u,
        (uintptr_t)f->app,(uintptr_t)f->app+0xA8u,(uintptr_t)f->stage,(uintptr_t)f->idler,
        (uintptr_t)f->idler+8u,(uintptr_t)f->idler+0x10u,(uintptr_t)f->logic,(uintptr_t)f->gfx,
        (uintptr_t)f->gfx+0x70u,(uintptr_t)f->handler,(uintptr_t)f->handler+0x40u,(uintptr_t)f->handler+8u};
    for(unsigned i=0;i<sizeof(failed)/sizeof(failed[0]);++i) {ngt_fail_address=failed[i];REJECT(f);}
}
static void ngt_races(NgtFixture *f) {
    uintptr_t replacement=(uintptr_t)f->alternate_stage;
    ngt_change((uintptr_t)f->app+0xA8u,(uintptr_t)f->app+0xA8u,&replacement,8,1);REJECT(f);
    replacement=(uintptr_t)f->alternate_logic;
    ngt_change((uintptr_t)f->idler+8u,(uintptr_t)f->idler+8u,&replacement,8,1);REJECT(f);
    replacement=(uintptr_t)f->alternate_gfx;
    ngt_change((uintptr_t)f->idler+0x10u,(uintptr_t)f->idler+0x10u,&replacement,8,1);REJECT(f);
    replacement=(uintptr_t)f->alternate_handler+0x40u;
    ngt_change((uintptr_t)f->gfx+0x70u,(uintptr_t)f->gfx+0x70u,&replacement,8,1);REJECT(f);
    replacement=ngt_fixture_base+0x62D21E0u;
    ngt_change((uintptr_t)f->handler,(uintptr_t)f->handler,&replacement,8,1);REJECT(f);
    replacement=ngt_fixture_base+0x62EB0D8u;
    ngt_change((uintptr_t)f->handler+0x40u,(uintptr_t)f->handler+0x40u,&replacement,8,1);REJECT(f);
    uint32_t phase=2;
    ngt_change((uintptr_t)f->handler+8u,(uintptr_t)f->handler+8u,&phase,4,1);REJECT(f);
    replacement=(uintptr_t)f->alternate_app;
    ngt_change(ngt_fixture_base+0x8382498u,(uintptr_t)&ngt_app,&replacement,8,1);REJECT(f);
    replacement=(uintptr_t)f->alternate_idler;
    ngt_change(ngt_fixture_base+0x83823E0u,(uintptr_t)&ngt_idler,&replacement,8,1);REJECT(f);
    replacement=ngt_fixture_base+0x2C41FC8u;
    ngt_change(ngt_fixture_base+0x62914B0u+0x80u,(uintptr_t)ngt_app_vtable+0x80u,&replacement,8,1);REJECT(f);
}
int main(void) {
    NgtFixture f;ngt_init(&f);ngt_positive(&f);ngt_negative(&f);ngt_races(&f);
    SecureZeroMemory(&f,sizeof(f));printf("new_game_transition_model_selftest: %u checks PASS\n",ngt_checks);return 0;
}
