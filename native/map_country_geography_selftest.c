/* Pure synthetic metadata fixture: own process bytes only, no EU5/callbacks,
 * getters, HWND, source enumeration, names, account data or game writes. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct MpCountryMember {uintptr_t pointer,vtable,secondary;uint32_t fullref;} MpCountryMember;
static uintptr_t mpcg_base=0x10000000u,mpcg_database,mpcg_fallback;
static uintptr_t mpcg_change_at,mpcg_change_memory,mpcg_failed,mpcg_country,mpcg_sub,mpcg_cont;
static unsigned char mpcg_change_bytes[8];
static SIZE_T mpcg_change_size;
static unsigned mpcg_changed,mpcg_reads,mpcg_globals,mpcg_private_reads,mpcg_checks;
static BOOL ld_pointer(uintptr_t p) {return p>=0x10000u && p<=0x7FFFFFFFFFFFu && !(p&7u);}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {
    if(at==mpcg_failed) return FALSE;
    if((mpcg_country && at>=mpcg_country+0x20u && at<mpcg_country+0x44ECu) ||
       (mpcg_sub && at>=mpcg_sub+8u && at<mpcg_sub+0xA8u) ||
       (mpcg_cont && at>=mpcg_cont+8u && at<mpcg_cont+0xA8u)) {++mpcg_private_reads;return FALSE;}
    BOOL ok=FALSE;
    if(at==mpcg_base+0x7601780u && size==8) {memcpy(out,&mpcg_database,8);++mpcg_globals;ok=TRUE;}
    else if(at==mpcg_base+0x8351898u && size==8) {memcpy(out,&mpcg_fallback,8);++mpcg_globals;ok=TRUE;}
    else {SIZE_T got=0;ok=ReadProcessMemory(GetCurrentProcess(),(const void *)at,out,size,&got) && got==size;}
    if(ok && at==mpcg_change_at && size==mpcg_change_size && ++mpcg_reads==1u) {
        memcpy((void *)mpcg_change_memory,mpcg_change_bytes,size);++mpcg_changed;
    }
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)mpcg_base)
#include "map_country_geography.inc"
#undef GetModuleHandleW
#define CHECK(x) do {++mpcg_checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
typedef struct MpcgFixture {
    _Alignas(8) unsigned char country[0x44F0],database[0x160],other_database[0x160];
    _Alignas(8) unsigned char capital[0x20],other_capital[0x20],fallback[0x20];
    _Alignas(8) unsigned char a[0x160],b[0xB0],c[0xF8],d[0xB0],subcontinent[0xB0],continent[0xB0];
    uintptr_t slots[MPCG_LOCATION_LIMIT],other_slots[3];
    MpCountryMember member;
} MpcgFixture;
static void mpcg_put_pointer(unsigned char *object,unsigned offset,uintptr_t p) {memcpy(object+offset,&p,8);}
static void mpcg_put_u32(unsigned char *object,unsigned offset,uint32_t value) {memcpy(object+offset,&value,4);}
static void mpcg_put_u16(unsigned char *object,unsigned offset,uint16_t value) {memcpy(object+offset,&value,2);}
static BOOL mpcg_zero(const void *p,SIZE_T size) {
    const unsigned char *bytes=p;for(SIZE_T i=0;i<size;++i) if(bytes[i]) return FALSE;return TRUE;
}
static void mpcg_init(MpcgFixture *f) {
    ZeroMemory(f,sizeof(*f));mpcg_change_at=mpcg_change_memory=mpcg_failed=0;
    mpcg_change_size=0;mpcg_reads=mpcg_changed=mpcg_globals=mpcg_private_reads=0;
    SecureZeroMemory(mpcg_change_bytes,sizeof(mpcg_change_bytes));
    mpcg_country=(uintptr_t)f->country;mpcg_sub=(uintptr_t)f->subcontinent;mpcg_cont=(uintptr_t)f->continent;
    mpcg_database=(uintptr_t)f->database;mpcg_fallback=(uintptr_t)f->fallback;
    f->member.pointer=(uintptr_t)f->country;f->member.vtable=mpcg_base+0x65E5DD0u;
    f->member.secondary=mpcg_base+0x65E7AA8u;f->member.fullref=0x1000003u;
    mpcg_put_pointer(f->country,0,f->member.vtable);mpcg_put_pointer(f->country,8,f->member.secondary);
    mpcg_put_u32(f->country,0x10,f->member.fullref);mpcg_put_u16(f->country,0x44EC,1);
    mpcg_put_pointer(f->database,0x150,(uintptr_t)f->slots);mpcg_put_u32(f->database,0x15C,3);
    f->slots[1]=(uintptr_t)f->capital;f->slots[2]=(uintptr_t)f->other_capital;
    mpcg_put_pointer(f->capital,0,mpcg_base+0x663AFF0u);mpcg_put_pointer(f->capital,8,mpcg_base+0x663A470u);
    mpcg_put_pointer(f->capital,0x18,(uintptr_t)f->a);memcpy(f->other_capital,f->capital,sizeof(f->capital));
    mpcg_put_pointer(f->a,0x158,(uintptr_t)f->b);mpcg_put_pointer(f->b,0xA8,(uintptr_t)f->c);
    mpcg_put_pointer(f->c,0xF0,(uintptr_t)f->d);mpcg_put_pointer(f->d,0xA8,(uintptr_t)f->subcontinent);
    mpcg_put_pointer(f->subcontinent,0,mpcg_base+0x66B2880u);
    mpcg_put_pointer(f->subcontinent,0xA8,(uintptr_t)f->continent);
    mpcg_put_pointer(f->continent,0,mpcg_base+0x66B62E0u);
    memcpy(f->other_database,f->database,sizeof(f->database));
    f->other_slots[1]=(uintptr_t)f->capital;f->other_slots[2]=(uintptr_t)f->other_capital;
}
static void mpcg_race(uintptr_t at,uintptr_t memory,const void *value,SIZE_T size) {
    CHECK(size<=sizeof(mpcg_change_bytes));mpcg_change_at=at;mpcg_change_memory=memory;
    mpcg_change_size=size;mpcg_reads=mpcg_changed=0;memcpy(mpcg_change_bytes,value,size);
}
#define MPCG_REFUSE(f) do {MpCountryGeography rejected;memset(&rejected,0xCC,sizeof(rejected)); \
    CHECK(!mp_country_geography_read(&(f)->member,&rejected));CHECK(mpcg_zero(&rejected,sizeof(rejected))); \
    CHECK(!mpcg_private_reads);mpcg_init(f);} while(0)
static void mpcg_positive(MpcgFixture *f) {
    MpCountryGeography g={0},second={0};CHECK(mp_country_geography_read(&f->member,&g));
    CHECK(g.known && g.direct_capital_reference==1 && g.country.pointer==f->member.pointer &&
        g.country.fullref==f->member.fullref && g.database==(uintptr_t)f->database && g.array==(uintptr_t)f->slots &&
        g.slot==(uintptr_t)&f->slots[1] && g.location_count==3 && g.capital==(uintptr_t)f->capital);
    CHECK(g.capital_vtable==mpcg_base+0x663AFF0u && g.capital_secondary==mpcg_base+0x663A470u);
    CHECK(g.chain[0]==(uintptr_t)f->a && g.chain[1]==(uintptr_t)f->b && g.chain[2]==(uintptr_t)f->c && g.chain[3]==(uintptr_t)f->d);
    CHECK(g.subcontinent==(uintptr_t)f->subcontinent && g.continent==(uintptr_t)f->continent);
    CHECK(mp_country_geography_current(&f->member,&g) && !mpcg_private_reads);
    CHECK(mp_country_geography_read(&f->member,&second) && !memcmp(&g,&second,sizeof(g)));
    f->member.fullref=0;mpcg_put_u32(f->country,0x10,0);
    CHECK(mp_country_geography_read(&f->member,&g) && g.country.fullref==0);mpcg_init(f);
    mpcg_put_u16(f->country,0x44EC,65534);f->slots[65534]=(uintptr_t)f->capital;
    mpcg_put_u32(f->database,0x15C,65536);
    CHECK(mp_country_geography_read(&f->member,&g) && g.direct_capital_reference==65534 && g.location_count==65536);
    mpcg_put_u32(f->database,0x15C,65535);CHECK(mp_country_geography_read(&f->member,&g));mpcg_init(f);
    /* Unknown direct branch never dereferences a native alternate/fallback,
     * even if no Location database is available or another branch exists. */
    const uint16_t unknown[2]={0,UINT16_MAX};
    for(unsigned i=0;i<2;++i) {
        mpcg_put_u16(f->country,0x44EC,unknown[i]);mpcg_database=0;mpcg_fallback=0;mpcg_globals=0;
        CHECK(mp_country_geography_read(&f->member,&g) && !g.known && !g.database && !g.capital &&
            !g.subcontinent && !g.continent && g.direct_capital_reference==unknown[i]);
        CHECK(mp_country_geography_current(&f->member,&g) && !mpcg_globals && !mpcg_private_reads);mpcg_init(f);
    }
    CHECK(!mp_country_geography_read(NULL,&g) && mpcg_zero(&g,sizeof(g)));
    CHECK(!mp_country_geography_read(&f->member,NULL));CHECK(!mp_country_geography_current(&f->member,NULL));
}
static void mpcg_refusals(MpcgFixture *f) {
    f->member.fullref=UINT32_MAX;MPCG_REFUSE(f);
    f->member.pointer=0;MPCG_REFUSE(f);
    f->member.pointer=(uintptr_t)f->country+1u;MPCG_REFUSE(f);
    f->member.pointer=UINTPTR_MAX-0x100u;MPCG_REFUSE(f);
    f->member.vtable=mpcg_base+0x65E5DD8u;MPCG_REFUSE(f);
    f->member.secondary=mpcg_base+0x65E7AA0u;MPCG_REFUSE(f);
    mpcg_put_pointer(f->country,0,mpcg_base+0x65E5DD8u);MPCG_REFUSE(f);
    mpcg_put_pointer(f->country,8,mpcg_base+0x65E7AA0u);MPCG_REFUSE(f);
    mpcg_put_u32(f->country,0x10,0x2000003u);MPCG_REFUSE(f);
    mpcg_database=0;MPCG_REFUSE(f);mpcg_database=(uintptr_t)f->database+1u;MPCG_REFUSE(f);
    mpcg_put_pointer(f->database,0x150,0);MPCG_REFUSE(f);
    mpcg_put_pointer(f->database,0x150,(uintptr_t)f->slots+1u);MPCG_REFUSE(f);
    const uint32_t bad_counts[4]={0,1,65537,UINT32_MAX};
    for(unsigned i=0;i<4;++i) {mpcg_put_u32(f->database,0x15C,bad_counts[i]);MPCG_REFUSE(f);}
    mpcg_put_u16(f->country,0x44EC,3);MPCG_REFUSE(f);
    f->slots[1]=0;MPCG_REFUSE(f);f->slots[1]=(uintptr_t)f->capital+1u;MPCG_REFUSE(f);
    f->slots[1]=mpcg_fallback;MPCG_REFUSE(f);mpcg_fallback=(uintptr_t)f->capital;MPCG_REFUSE(f);
    mpcg_put_pointer(f->capital,0,mpcg_base+0x663AFF8u);MPCG_REFUSE(f);
    mpcg_put_pointer(f->capital,8,mpcg_base+0x663A478u);MPCG_REFUSE(f);
    unsigned char *parents[6]={f->capital,f->a,f->b,f->c,f->d,f->subcontinent};
    const unsigned offsets[6]={0x18,0x158,0xA8,0xF0,0xA8,0xA8};
    for(unsigned i=0;i<6;++i) {
        mpcg_put_pointer(parents[i],offsets[i],0);MPCG_REFUSE(f);
        mpcg_put_pointer(parents[i],offsets[i],(uintptr_t)f->a+1u);MPCG_REFUSE(f);
    }
    mpcg_put_pointer(f->subcontinent,0,mpcg_base+0x66B2888u);MPCG_REFUSE(f);
    mpcg_put_pointer(f->continent,0,mpcg_base+0x66B62E8u);MPCG_REFUSE(f);
    const uintptr_t failures[]={mpcg_base+0x7601780u,mpcg_base+0x8351898u,(uintptr_t)f->country+0x44ECu,
        (uintptr_t)f->slots+8u,(uintptr_t)f->database+0x15Cu,(uintptr_t)f->capital,
        (uintptr_t)f->a+0x158u,(uintptr_t)f->subcontinent+0xA8u,(uintptr_t)f->continent};
    for(unsigned i=0;i<sizeof(failures)/sizeof(failures[0]);++i) {mpcg_failed=failures[i];MPCG_REFUSE(f);}
}
static void mpcg_races(MpcgFixture *f) {
    uint16_t word=2;mpcg_race((uintptr_t)f->country+0x44ECu,(uintptr_t)f->country+0x44ECu,&word,2);MPCG_REFUSE(f);
    uint32_t ref=0x2000003u;mpcg_race((uintptr_t)f->country+0x10u,(uintptr_t)f->country+0x10u,&ref,4);MPCG_REFUSE(f);
    uintptr_t pointer=(uintptr_t)f->other_database;
    mpcg_race(mpcg_base+0x7601780u,(uintptr_t)&mpcg_database,&pointer,8);MPCG_REFUSE(f);
    pointer=(uintptr_t)f->other_slots;
    mpcg_race((uintptr_t)f->database+0x150u,(uintptr_t)f->database+0x150u,&pointer,8);MPCG_REFUSE(f);
    uint32_t count=4;mpcg_race((uintptr_t)f->database+0x15Cu,(uintptr_t)f->database+0x15Cu,&count,4);MPCG_REFUSE(f);
    pointer=(uintptr_t)f->capital;mpcg_race(mpcg_base+0x8351898u,(uintptr_t)&mpcg_fallback,&pointer,8);MPCG_REFUSE(f);
    pointer=(uintptr_t)f->other_capital;mpcg_race((uintptr_t)&f->slots[1],(uintptr_t)&f->slots[1],&pointer,8);MPCG_REFUSE(f);
    unsigned char *parents[6]={f->capital,f->a,f->b,f->c,f->d,f->subcontinent};
    const unsigned offsets[6]={0x18,0x158,0xA8,0xF0,0xA8,0xA8};pointer=0;
    for(unsigned i=0;i<6;++i) {
        mpcg_race((uintptr_t)parents[i]+offsets[i],(uintptr_t)parents[i]+offsets[i],&pointer,8);MPCG_REFUSE(f);
    }
    word=0;mpcg_race((uintptr_t)f->country+0x44ECu,(uintptr_t)f->country+0x44ECu,&word,2);MPCG_REFUSE(f);
    mpcg_put_u16(f->country,0x44EC,0);word=UINT16_MAX;
    mpcg_race((uintptr_t)f->country+0x44ECu,(uintptr_t)f->country+0x44ECu,&word,2);MPCG_REFUSE(f);
    /* Cache use requires the same full country identity and geography stamp. */
    MpCountryGeography cached;CHECK(mp_country_geography_read(&f->member,&cached));
    cached.country.fullref=0x2000003u;CHECK(!mp_country_geography_current(&f->member,&cached));
    CHECK(mp_country_geography_read(&f->member,&cached));cached.known=FALSE;
    CHECK(!mp_country_geography_current(&f->member,&cached));
    CHECK(mp_country_geography_read(&f->member,&cached));cached.chain[2]=(uintptr_t)f->d;
    CHECK(!mp_country_geography_current(&f->member,&cached));
    CHECK(mp_country_geography_read(&f->member,&cached));f->slots[1]=(uintptr_t)f->other_capital;
    CHECK(!mp_country_geography_current(&f->member,&cached));CHECK(!mpcg_private_reads);mpcg_init(f);
}
int main(void) {
    MpcgFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mpcg_init(f);mpcg_positive(f);mpcg_refusals(f);mpcg_races(f);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_country_geography_selftest: %u checks PASS\n",mpcg_checks);return 0;
}
