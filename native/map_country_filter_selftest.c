/* Actual filter/catalogue/projection and RDS over owned process bytes.
 * Geography ABI and HWND formatter are explicit dependency boundaries:
 * their already-tested value contracts are supplied here, never game calls.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MP_COUNTRY_LIMIT 32u
#define MPCT_CONTINENT_LIMIT 4u
#define MPCT_SUBCONTINENT_LIMIT 8u
#define MPCT_NAME_CAP 256u
#define MPC_BATCH_LIMIT 16u
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,MPC_READ_GROUPS=1,ACT_MAP_READ=7};
typedef struct MapDocument {unsigned root;} MapDocument;
typedef struct MpCountryMember {uintptr_t pointer,vtable,secondary;uint32_t fullref;} MpCountryMember;
#define FILTER_HEADER uintptr_t array,allocator;int32_t capacity_metadata,count;unsigned identity
typedef struct MpCountrySourceHeader {FILTER_HEADER;} MpCountrySourceHeader;
typedef struct MpCountrySource {FILTER_HEADER;MpCountryMember country[MP_COUNTRY_LIMIT];BOOL loaded;} MpCountrySource;
#undef FILTER_HEADER
typedef struct MpCountryGeography {
    MpCountryMember country;
    uintptr_t database,array,continent,continent_vtable,subcontinent,subcontinent_vtable,capital;
    int32_t location_count;uint16_t direct_capital_reference;BOOL known;
} MpCountryGeography;
typedef struct MpCountryLocaleIdentity {unsigned version;} MpCountryLocaleIdentity;
typedef struct MpCountryCaption {MpCountryGeography geography;WCHAR continent_name[MPCT_NAME_CAP],subcontinent_name[MPCT_NAME_CAP];} MpCountryCaption;
typedef struct MpCountryReadBatch {
    MpCountrySourceHeader header;MpCountryLocaleIdentity locale;MpCountryMember member[MPC_BATCH_LIMIT];
    MpCountryCaption caption[MPC_BATCH_LIMIT];unsigned index[MPC_BATCH_LIMIT],first,count,completed,mode;
    ULONG_PTR serial;BOOL ready;
} MpCountryReadBatch;
static MpCountryReadBatch mpc_batch;
static uintptr_t change_at,change_memory;
static SIZE_T change_size;
static unsigned change_after,change_reads;
static unsigned char change_bytes[256];
static BOOL filter_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    BOOL valid=ReadProcessMemory(process,at,out,bytes,got);
    if(valid && (uintptr_t)at==change_at && bytes==change_size && ++change_reads==change_after)
        memcpy((void *)change_memory,change_bytes,bytes);
    return valid;
}
#define ReadProcessMemory filter_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
static BOOL read_exact(uintptr_t at,void *out,SIZE_T bytes) {return rds_read(at,out,bytes);}
static volatile LONG pause_generation,navigation_paused;
static BOOL focused=TRUE,header_ok=TRUE,locale_ok=TRUE,geography_ok=TRUE,post_ok=TRUE,transport_pending,force_capacity;
static DWORD ticks=1000u,geo_cost;
static unsigned locale_version=1u,geo_reads,member_reads,posts,checks,failures;
static ULONG_PTR next_serial;
static MpCountrySource live;
static MpCountryGeography geo[MP_COUNTRY_LIMIT];
static const MapDocument document={17u};
#define GetTickCount() ticks
static BOOL own_window_foreground(void) {return focused;}
static BOOL mpc_locale_read(MpCountryLocaleIdentity *out) {
    return out && locale_ok && read_exact((uintptr_t)&locale_version,&out->version,sizeof(out->version));
}
static BOOL mpc_locale_current(const MpCountryLocaleIdentity *expected) {
    MpCountryLocaleIdentity now={0};return expected && mpc_locale_read(&now) && !memcmp(&now,expected,sizeof(now));
}
static BOOL mp_country_source_header_current(const MapDocument *doc,const MpCountrySource *source) {
    MpCountrySourceHeader current={0};
    return header_ok && doc && doc->root==document.root && source && source->loaded &&
        read_exact((uintptr_t)&live,&current,sizeof(current)) && !memcmp(source,&current,sizeof(current));
}
static BOOL mp_country_member_current(const MapDocument *doc,const MpCountrySource *source,unsigned index) {
    ++member_reads;MpCountryMember now={0};
    return source && index<(unsigned)source->count && mp_country_source_header_current(doc,source) &&
        read_exact((uintptr_t)&live.country[index],&now,sizeof(now)) && !memcmp(&now,&source->country[index],sizeof(now));
}
static BOOL mp_country_geography_read(const MpCountryMember *member,MpCountryGeography *out) {
    ++geo_reads;ticks+=geo_cost;if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(force_capacity && rds_current){rds_current->failed=TRUE;rds_current->failure=2u;force_capacity=FALSE;return FALSE;}
    if(!geography_ok || !member || member->pointer<0x100000u || (member->pointer-0x100000u)%0x20u)return FALSE;
    unsigned slot=(unsigned)((member->pointer-0x100000u)/0x20u);if(slot>=MP_COUNTRY_LIMIT)return FALSE;
    return read_exact((uintptr_t)&geo[slot],out,sizeof(*out)) && !memcmp(&out->country,member,sizeof(*member));
}
static BOOL mp_country_geography_current(const MpCountryMember *member,const MpCountryGeography *expected) {
    MpCountryGeography current={0};return expected && mp_country_geography_read(member,&current) && !memcmp(&current,expected,sizeof(current));
}
/* Immutable value-copy mailbox analogue. One completed row models the
 * production formatter's cooperative yield; it never formats country names. */
static BOOL request_mpc_read_indices(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
        unsigned mode,const unsigned *indices,const MpCountryGeography *expected,unsigned count,
        const MpCountryLocaleIdentity *locale,ULONG_PTR *serial) {
    (void)self;
    if(!serial || !post_ok || transport_pending || mode!=MPC_READ_GROUPS || !count || count>MPC_BATCH_LIMIT ||
       !mp_country_source_header_current(doc,source) || !mpc_locale_current(locale))return FALSE;
    ZeroMemory(&mpc_batch,sizeof(mpc_batch));memcpy(&mpc_batch.header,source,sizeof(mpc_batch.header));
    mpc_batch.locale=*locale;mpc_batch.mode=mode;mpc_batch.first=indices[0];mpc_batch.count=count;
    mpc_batch.completed=1u;mpc_batch.ready=TRUE;mpc_batch.serial=++next_serial;
    for(unsigned i=0;i<count;++i) {
        if(indices[i]>=(unsigned)source->count)return FALSE;
        mpc_batch.index[i]=indices[i];mpc_batch.member[i]=source->country[indices[i]];
        mpc_batch.caption[i].geography=expected[i];
        (void)swprintf(mpc_batch.caption[i].continent_name,MPCT_NAME_CAP,L"Continent %u",(unsigned)expected[i].continent);
        (void)swprintf(mpc_batch.caption[i].subcontinent_name,MPCT_NAME_CAP,L"Subcontinent %u",(unsigned)expected[i].subcontinent);
    }
    ++posts;transport_pending=TRUE;*serial=mpc_batch.serial;return TRUE;
}
#include "map_country_filter.inc"
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);}}while(0)
static void reset(void) {
    focused=header_ok=locale_ok=geography_ok=post_ok=TRUE;transport_pending=force_capacity=FALSE;
    pause_generation=navigation_paused=0;ticks=1000u;geo_cost=0u;locale_version=1u;geo_reads=member_reads=posts=0u;
    change_at=change_memory=0;change_size=change_after=change_reads=0;
    ZeroMemory(&live,sizeof(live));ZeroMemory(geo,sizeof(geo));ZeroMemory(&mpc_batch,sizeof(mpc_batch));
    live.array=(uintptr_t)live.country;live.allocator=0x80000u;live.capacity_metadata=20;live.identity=91;live.count=20;live.loaded=TRUE;
    for(unsigned i=0;i<20u;++i) {
        live.country[i]=(MpCountryMember){.pointer=0x100000u+i*0x20u,.vtable=0x65E5DD0u,.secondary=0x65E7AA8u,.fullref=0x03000000u+i};
        geo[i].country=live.country[i];geo[i].capital=0x50000u+i*8u;geo[i].known=i<18u;
        geo[i].direct_capital_reference=i<18u?(uint16_t)(i+1u):i==18u?0u:UINT16_MAX;
        if(i<18u){geo[i].database=0x60000u;geo[i].array=0x70000u;geo[i].location_count=100;
            geo[i].continent=i%3u==2u?20u:10u;geo[i].continent_vtable=0x66B62E0u;
            geo[i].subcontinent=i%3u==2u?21u:i%3u==1u?12u:11u;geo[i].subcontinent_vtable=0x66B2880u;}
    }
}
static void finish(MpCountryFilter *f) {
    unsigned steps=0;
    while(!mpfilter_ready(f) && steps++<50u) {
        unsigned state=mpfilter_prepare_step(f,&document);CHECK(state!=MPFILTER_FAILED);if(state==MPFILTER_FAILED)return;
        if(mpfilter_needs_labels(f)) {
            ULONG_PTR serial=0;CHECK(mpfilter_request_labels(f,NULL,&document,&serial) && serial && f->pending);
            transport_pending=FALSE;CHECK(mpfilter_labels_result(f,&document,serial,ACT_MAP_READ));
        }
    }
    CHECK(mpfilter_ready(f) && !f->pending && !rds_current);
}
static unsigned find_group(const MpCountryFilter *f,unsigned kind,uintptr_t model) {
    for(unsigned i=0;i<f->group_count;++i)if(f->group[i].kind==kind &&
        (kind==MPFILTER_UNKNOWN || (kind==MPFILTER_CONTINENT?f->group[i].continent:f->group[i].subcontinent)==model))return i;
    return UINT32_MAX;
}
static void build(MpCountryFilter *f) {CHECK(mpfilter_begin(f,&document,&live));finish(f);}
static void projection_and_labels(void) {
    reset();MpCountryFilter f={0};unsigned native=0,ordinal=0;WCHAR text[512]={0};
    CHECK(mpfilter_view_count(NULL,&live)==20u && mpfilter_source_index(NULL,&live,19u,&native) && native==19u);
    CHECK(mpfilter_sourceindex_current(NULL,&document,&live,19u) && !geo_reads);
    CHECK(mpfilter_begin(&f,&document,&live) && !geo_reads && !posts);
    CHECK(mpfilter_prepare_step(&f,&document)==MPFILTER_BUSY && geo_reads==16u && !posts && !f.loaded);
    finish(&f);CHECK(f.group_count==7u && posts==3u && f.representative_count==3u);
    unsigned sub=find_group(&f,MPFILTER_SUBCONTINENT,11u),cont=find_group(&f,MPFILTER_CONTINENT,20u),unknown=find_group(&f,MPFILTER_UNKNOWN,0u);
    MpCountryFilterGroup info={0};CHECK(mpfilter_group_info(&f,&document,sub,&info) && info.country_count==6u);
    CHECK(mpfilter_group_format(&f,&document,sub,text,512u) && !wcsstr(text,L"Podkontynent") && wcsstr(text,L"Liczba krajów: 6"));
    native=3u;CHECK(mpfilter_apply(&f,&document,&live,sub,&native) && native==3u && mpfilter_view_count(&f,&live)==6u);
    CHECK(mpfilter_ordinal(&f,&live,3u,&ordinal) && ordinal==1u);
    CHECK(mpfilter_source_index(&f,&live,5u,&native) && native==15u);
    CHECK(mpfilter_move(&f,&live,15u,NAV_NEXT,&native) && native==15u);
    CHECK(mpfilter_move(&f,&live,3u,NAV_PREVIOUS,&native) && native==0u);
    CHECK(mpfilter_move(&f,&live,3u,NAV_LAST,&native) && native==15u);
    CHECK(!mpfilter_sourceindex_current(&f,&document,&live,1u));
    native=3u;CHECK(mpfilter_apply(&f,&document,&live,cont,&native) && native==2u);
    CHECK(mpfilter_apply(&f,&document,&live,unknown,&native) && native==18u && f.visible_count==2u);
    navigation_paused=1;mpfilter_suspend(&f);navigation_paused=0;++pause_generation;
    CHECK(f.selected==unknown && mpfilter_sourceindex_current(&f,&document,&live,18u));
    unsigned before=geo_reads;native=19u;
    CHECK(mpfilter_apply(&f,&document,&live,0u,&native) && native==19u && f.selected==0u && geo_reads==before);
    CHECK(mpfilter_view_count(&f,&live)==20u && mpfilter_sourceindex_current(&f,&document,&live,3u) && geo_reads==before);
    CHECK(mpfilter_move(&f,&live,3u,NAV_NEXT,&native) && native==4u && geo_reads==before);
    CHECK(mpfilter_selected_label(&f,&document,text,512u) && !wcscmp(text,L"Wszystkie kraje"));
    CHECK(mpfilter_clear(&f) && !f.source && !f.geography && !f.group && !f.native_indices);
}
static void pending_and_failures(void) {
    for(unsigned bad=0;bad<9u;++bad) {
        reset();MpCountryFilter f={0};CHECK(mpfilter_begin(&f,&document,&live));
        CHECK(mpfilter_prepare_step(&f,&document)==MPFILTER_BUSY);CHECK(mpfilter_prepare_step(&f,&document)==MPFILTER_BUSY);
        ULONG_PTR serial=0;CHECK(mpfilter_request_labels(&f,NULL,&document,&serial));
        CHECK(!mpfilter_labels_result(&f,&document,serial+1u,ACT_MAP_READ) && f.pending);
        if(bad==0u){CHECK(!mpfilter_clear(&f) && f.pending && f.source);transport_pending=FALSE;
            CHECK(!mpfilter_labels_result(&f,NULL,serial,ACT_MAP_READ) && !f.pending);CHECK(mpfilter_clear(&f));continue;}
        if(bad==1u)++mpc_batch.serial;if(bad==2u)++mpc_batch.member[0].fullref;
        if(bad==3u)++mpc_batch.caption[0].geography.capital;
        if(bad==4u)mpc_batch.caption[0].continent_name[0]=0;
        if(bad==5u)++locale_version;if(bad==6u)++pause_generation;
        if(bad==7u)focused=FALSE;if(bad==8u)ticks=f.deadline;
        transport_pending=FALSE;CHECK(!mpfilter_labels_result(&f,&document,serial,ACT_MAP_READ) && !f.pending && !f.loaded);
        CHECK(!f.group[1].label_ready);CHECK(mpfilter_clear(&f));
    }
    reset();MpCountryFilter f={0};CHECK(mpfilter_begin(&f,&document,&live));
    ticks=f.deadline;CHECK(mpfilter_prepare_step(&f,&document)==MPFILTER_FAILED && !geo_reads);CHECK(mpfilter_clear(&f));
    reset();CHECK(mpfilter_begin(&f,&document,&live));force_capacity=TRUE;
    CHECK(mpfilter_prepare_step(&f,&document)==MPFILTER_BUSY && f.cursor==16u && !rds_current);CHECK(mpfilter_clear(&f));
    for(unsigned pass=1u;pass<=2u;++pass) {
        reset();CHECK(mpfilter_begin(&f,&document,&live));
        MpCountryGeography changed=geo[0];changed.capital+=8u;
        change_at=change_memory=(uintptr_t)&geo[0];change_size=sizeof(changed);change_after=pass;change_reads=0;
        CHECK(change_size<=sizeof(change_bytes));memcpy(change_bytes,&changed,change_size);
        CHECK(mpfilter_prepare_step(&f,&document)==MPFILTER_FAILED && !f.loaded && !f.cursor && !rds_current);
        CHECK(rds_last.reason==6u && rds_last.pass==pass);change_at=0;CHECK(mpfilter_clear(&f));
    }
}
static void rebase_and_empty(void) {
    reset();MpCountryFilter f={0};build(&f);unsigned sub=find_group(&f,MPFILTER_SUBCONTINENT,11u),native=3u;
    CHECK(mpfilter_apply(&f,&document,&live,sub,&native));
    for(unsigned i=0;i<10u;++i){MpCountryMember swap=live.country[i];live.country[i]=live.country[19u-i];live.country[19u-i]=swap;}
    live.allocator+=8u;live.capacity_metadata=32;
    CHECK(mpfilter_rebase(&f,&document,&live,ticks+8000u) && f.selected==sub && f.visible_count==6u);
    CHECK(f.native_indices[0]==4u && f.native_indices[5]==19u && f.source->country[19].fullref==0x03000000u);
    CHECK(mpfilter_sourceindex_current(&f,&document,&live,19u));
    native=19u;CHECK(mpfilter_apply(&f,&document,&live,sub,&native) && native==19u);
    unsigned selected=f.selected;geo[0].capital+=8u;
    CHECK(!mpfilter_rebase(&f,&document,&live,ticks+8000u) && f.selected==selected && !f.loaded && !mpfilter_view_count(&f,&live));
    unsigned before=geo_reads;CHECK(mpfilter_apply(&f,&document,&live,0u,&native) && geo_reads==before && !f.selected);
    CHECK(mpfilter_clear(&f));
    reset();build(&f);sub=find_group(&f,MPFILTER_SUBCONTINENT,11u);native=0u;CHECK(mpfilter_apply(&f,&document,&live,sub,&native));
    before=geo_reads;DWORD deadline=ticks+1u;geo_cost=1u;
    CHECK(!mpfilter_rebase(&f,&document,&live,deadline) && !f.loaded && geo_reads-before<=MPC_BATCH_LIMIT && f.selected==sub);
    CHECK(mpfilter_clear(&f));
    for(unsigned refusal=0;refusal<2u;++refusal) {
        reset();build(&f);sub=find_group(&f,MPFILTER_SUBCONTINENT,11u);native=3u;
        CHECK(mpfilter_apply(&f,&document,&live,sub,&native));
        MpCountrySource *owned=f.source;ULONG_PTR serial=f.serial;BOOL pending=f.pending;before=geo_reads;
        deadline=ticks+8000u;if(refusal)++live.identity;else deadline=ticks;
        CHECK(!mpfilter_rebase(&f,&document,&live,deadline));
        CHECK(!f.loaded && f.phase==MPFILTER_PHASE_FAILED && f.selected==sub && !mpfilter_view_count(&f,&live));
        CHECK(f.source==owned && f.serial==serial && f.pending==pending && geo_reads==before);
        CHECK(mpfilter_apply(&f,&document,&live,0u,&native) && !f.selected && native==3u && geo_reads==before);
        CHECK(mpfilter_clear(&f));
    }
    reset();live.count=0;build(&f);CHECK(f.group_count==1u && !f.visible_count && !geo_reads && !posts);
    CHECK(mpfilter_view_current(&f,&document,&live) && !mpfilter_view_count(&f,&live));
    native=0u;CHECK(mpfilter_apply(&f,&document,&live,0u,&native) && native==UINT32_MAX && !geo_reads);
    CHECK(mpfilter_clear(&f));
}
int main(void) {
    projection_and_labels();pending_and_failures();rebase_and_empty();
    CHECK(!rds_current);printf("map_country_filter_selftest: %u checks, %u failures; actual model/RDS, no game/native calls\n",checks,failures);
    return failures?1:0;
}
