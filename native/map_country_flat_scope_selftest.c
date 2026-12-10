/* Actual flat-open wrapper and real RDS/own-process RPM. Dependency services
 * supply one bounded synthetic Country/locale source; no game or formatter.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#define MP_COUNTRY_LIMIT 32u
#define MPCT_NAME_CAP 256u
#define MPC_BATCH_LIMIT 16u
enum {ACT_MAP_READ=12,MPC_READ_FLAT=3};
typedef struct MapDocument {uintptr_t owner;BOOL loaded;} MapDocument;
typedef struct MpCountrySourceHeader {uintptr_t identity;int count;} MpCountrySourceHeader;
typedef struct MpCountryMember {uintptr_t pointer,vtable,secondary;uint32_t fullref;} MpCountryMember;
typedef struct MpCountrySource {uintptr_t identity;int count;MpCountryMember country[32];BOOL loaded;} MpCountrySource;
typedef struct MpCountryLocaleIdentity {uintptr_t table;uint32_t version;} MpCountryLocaleIdentity;
static struct {MpCountrySource source;MpCountryLocaleIdentity locale;unsigned char writing;} live;
static uintptr_t change_trigger,change_memory;
static SIZE_T change_bytes,change_value_bytes;
static unsigned raw_changes,change_after,source_loads,mode,foreign_reads,checks,failures;
static unsigned char change_value[16];
static BOOL fallback_outside_scope;
static BOOL fs_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    uintptr_t p=(uintptr_t)at,start=(uintptr_t)&live;
    if(p<start || bytes>sizeof(live) || p-start>sizeof(live)-bytes){++foreign_reads;if(got)*got=0;return FALSE;}
    BOOL valid=ReadProcessMemory(process,at,out,bytes,got);
    if(valid && p==change_trigger && bytes==change_bytes && ++raw_changes==change_after)
        memcpy((void *)change_memory,change_value,change_value_bytes);
    return valid;
}
#define ReadProcessMemory fs_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
static BOOL mp_country_source_load(const MapDocument *doc,MpCountrySource *out) {
    ++source_loads;if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded)return FALSE;
    if(mode==1u) {out->loaded=TRUE;out->count=17;return FALSE;} /* Partial failed reader. */
    if(mode==2u && source_loads==1u) {
        MpCountrySourceHeader header={0};
        if(!rds_read((uintptr_t)&live.source,&header,sizeof(header)))return FALSE;
        out->loaded=TRUE;out->count=29;
        rds_current->failed=TRUE;rds_current->failure=2u;
        live.source.country[0].fullref=0x09000042u;return FALSE;
    }
    if(mode==2u && source_loads==2u)fallback_outside_scope=rds_current==NULL;
    MpCountrySource a={0},b={0};
    if(!rds_read((uintptr_t)&live.source,&a,sizeof(a)) || !rds_read((uintptr_t)&live.source,&b,sizeof(b)) ||
       memcmp(&a,&b,sizeof(a)) || a.identity!=doc->owner || !a.loaded || a.count!=4)return FALSE;
    *out=b;return TRUE;
}
static BOOL mp_country_source_header_current(const MapDocument *doc,const MpCountrySource *source) {
    MpCountrySourceHeader header={0};
    return doc && source && source->loaded && rds_read((uintptr_t)&live.source,&header,sizeof(header)) &&
        header.identity==doc->owner && !memcmp(source,&header,sizeof(header));
}
static BOOL mpc_locale_read(MpCountryLocaleIdentity *out) {
    unsigned char writing=1;
    return out && rds_read((uintptr_t)&live.writing,&writing,1u) && !writing &&
        rds_read((uintptr_t)&live.locale,out,sizeof(*out)) && out->table==88u;
}
static BOOL mpc_locale_current(const MpCountryLocaleIdentity *expected) {
    MpCountryLocaleIdentity now={0};return expected && mpc_locale_read(&now) && !memcmp(&now,expected,sizeof(now));
}
static BOOL mp_country_member_current(const MapDocument *doc,const MpCountrySource *source,unsigned index) {
    MpCountryMember now={0};return index<4 && mp_country_source_header_current(doc,source) &&
        rds_read((uintptr_t)&live.source.country[index],&now,sizeof(now)) && !memcmp(&now,&source->country[index],sizeof(now));
}
typedef struct MpCountryReadBatch {
    ULONG_PTR serial;unsigned mode,first,count,completed;BOOL ready;
    MpCountrySourceHeader header;MpCountryMember member[16];MpCountryLocaleIdentity locale;
    unsigned index[16];struct {WCHAR name[256];} caption[16];
} MpCountryReadBatch;
static MpCountryReadBatch mpc_batch;
static BOOL request_mpc_read_flat(HMODULE self,const MapDocument *doc,const MpCountrySource *source,unsigned first,
    unsigned count,const MpCountryLocaleIdentity *locale,ULONG_PTR *serial) {
    (void)self;(void)doc;(void)source;(void)first;(void)count;(void)locale;(void)serial;return FALSE;
}
#include "map_country_flat.inc"
#define CHECK(x) do{++checks;if(!(x)){++failures;printf("FAIL line=%u: %s\n",__LINE__,#x);}}while(0)
static void setup(void) {
    ZeroMemory(&live,sizeof(live));live.source.identity=77u;live.source.count=4;live.source.loaded=TRUE;
    for(unsigned i=0;i<4u;++i){live.source.country[i].pointer=0x10000u+i*8u;live.source.country[i].fullref=0x03000042u+i;}
    live.locale.table=88u;live.locale.version=1u;
    source_loads=mode=foreign_reads=raw_changes=change_after=0;change_trigger=change_memory=change_bytes=change_value_bytes=0;
    fallback_outside_scope=FALSE;ZeroMemory(change_value,sizeof(change_value));
}
static void mutation(uintptr_t trigger,SIZE_T bytes,uintptr_t memory,const void *value,SIZE_T size,unsigned after) {
    change_trigger=trigger;change_bytes=bytes;change_memory=memory;change_value_bytes=size;change_after=after;
    memcpy(change_value,value,size);
}
static void empty(const MpCountryFlat *flat) {
    MpCountryFlat zero={0};CHECK(!memcmp(flat,&zero,sizeof(zero)) && !rds_current);
}
int main(void) {
    MapDocument doc={77u,TRUE};MpCountryFlat flat={0};
    setup();CHECK(mpcf_open(&flat,&doc) && flat.loaded && flat.count==4 && !rds_current && !rds_last.reason);
    CHECK(rds_last.ranges>=4 && source_loads==1 && !foreign_reads);
    for(unsigned i=0;i<4u;++i)CHECK(!flat.name[i].ready && !flat.name[i].text[0]);
    MpCountrySource *saved=flat.source;MpCountryFlatName *names=flat.name;
    flat.pending=TRUE;flat.serial=29u;CHECK(!mpcf_open(&flat,&doc) && flat.source==saved && flat.name==names && flat.serial==29u);
    flat.pending=FALSE;mpcf_clear(&flat);
    setup();mode=1u;CHECK(!mpcf_open(&flat,&doc));empty(&flat);
    setup();mode=2u;CHECK(mpcf_open(&flat,&doc) && flat.loaded && source_loads==2 && fallback_outside_scope);
    CHECK(flat.source->count==4 && flat.source->country[0].fullref==0x09000042u && !flat.name[0].ready);
    mpcf_clear(&flat);
    for(unsigned pass=1;pass<=2;++pass)for(unsigned kind=0;kind<3;++kind) {
        setup();uint32_t value=0x04000042u;unsigned char writing=1u;
        if(kind==0)mutation((uintptr_t)&live.source,sizeof(live.source),(uintptr_t)&live.source.country[0].fullref,&value,4u,pass);
        if(kind==1)mutation((uintptr_t)&live.locale,sizeof(live.locale),(uintptr_t)&live.locale.version,&value,4u,pass);
        if(kind==2)mutation((uintptr_t)&live.writing,1u,(uintptr_t)&live.writing,&writing,1u,pass);
        CHECK(!mpcf_open(&flat,&doc));empty(&flat);CHECK(source_loads==1 && rds_last.reason==6u && rds_last.pass==pass);
    }
    setup();live.writing=1u;CHECK(!mpcf_open(&flat,&doc));empty(&flat);
    setup();RdsScope *outer=rds_begin();CHECK(outer!=NULL);rds_last.reason=777u;
    CHECK(mpcf_open(&flat,&doc) && flat.loaded && rds_current==outer && rds_last.reason==777u && source_loads==1);
    CHECK(rds_finish(outer,TRUE) && !rds_current);mpcf_clear(&flat);
    setup();outer=rds_begin();CHECK(outer!=NULL);CHECK(mpcf_open(&flat,&doc));
    ++live.source.country[0].fullref;CHECK(!rds_finish(outer,TRUE));mpcf_clear(&flat);empty(&flat);
    setup();mode=2u;outer=rds_begin();CHECK(outer!=NULL);
    CHECK(!mpcf_open(&flat,&doc) && !flat.source && !flat.name && source_loads==1u && rds_current==outer);
    CHECK(!rds_finish(outer,FALSE) && rds_last.reason==2u);empty(&flat);
    CHECK(!foreign_reads);printf("map_country_flat_scope_selftest checks=%u failures=%u; real own-RPM/RDS, native_calls=0\n",checks,failures);
    return failures?1:0;
}
