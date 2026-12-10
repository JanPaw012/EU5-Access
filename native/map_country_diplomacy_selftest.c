/* Real MPP node/path + MPD record/typed-vector/IO scalar reader and real RDS.
 * Owned memory only; outer lobby selection/layout services deliberately
 * refuse. The tooltip boundary fixture separately tests the actual adapter. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MP_COUNTRY_LIMIT 4096u
#define UBER_WIDGET_VTABLE_RVA 0x6315CE8u
#define TESTER_ROW_VTABLE_RVA 0x630F7E0u
#define BUTTON_VTABLE_RVA 0x631BF20u
#define TEXT_VTABLE_RVA 0x630BC60u
typedef struct LoadGameVector {uintptr_t array;int32_t capacity,count;} LoadGameVector;
typedef struct MpCountryMember {uintptr_t pointer,vtable,secondary;uint32_t fullref;} MpCountryMember;
typedef struct MpCountrySourceHeader {uint32_t country_type;int count;} MpCountrySourceHeader;
typedef struct MpCountrySource {uint32_t country_type;int count;MpCountryMember country[2];BOOL loaded;} MpCountrySource;
typedef struct MapDocument {struct {struct {uintptr_t owner,layer,context,model;}proof;}layout;struct {uintptr_t model;}vars;BOOL loaded;} MapDocument;
typedef struct MpCountrySelection {uintptr_t provider;uint32_t fullref;} MpCountrySelection;
static const uintptr_t test_base=UINT64_C(0x140000000);
typedef struct MpdFixture {
    _Alignas(8) unsigned char node[14][0x210],supply[0x110],record[64],lobby[0x130];
    _Alignas(8) unsigned char database[0x40],slots[32],organization[0x138],other[0x138],definition[8];
    _Alignas(8) unsigned char category_supply[0x110],category_record[64],category[0x80],other_category[0x80];
    _Alignas(8) unsigned char description[16],other_description[16];
    uintptr_t children[14][4],members[2],sentinel;
    uintptr_t category_members[2],relation_members[2];
    uint32_t types[4];
} MpdFixture;
static MpdFixture *fixture;
static unsigned checks,forbidden_reads,mutate_on,mutation_reads;
static uintptr_t mutation_at;
static BOOL test_raw(uintptr_t at,void *out,SIZE_T bytes) {
    static const unsigned globals[]={0x8416A04u,0x83B844Cu,0x841B4F8u,0x8350A50u};
    for(unsigned i=0;i<4u;++i)if(at==test_base+globals[i] && bytes==4u){memcpy(out,&fixture->types[i],4);return TRUE;}
    uintptr_t pointer=0;
    if(at==test_base+0x8351290u && bytes==8u)pointer=(uintptr_t)fixture->database;
    else if(at==test_base+0x8354818u && bytes==8u)pointer=fixture->sentinel;
    else {
        uintptr_t start=(uintptr_t)fixture;
        if(at<start || bytes>sizeof(*fixture) || at-start>sizeof(*fixture)-bytes)return FALSE;
        uintptr_t private_at=(uintptr_t)fixture->record+0x18u;
        if(at<private_at+0x10u && at+bytes>private_at)++forbidden_reads;
        if(at==mutation_at && ++mutation_reads==mutate_on)fixture->record[0x30]^=1u;
        memcpy(out,(const void *)at,bytes);return TRUE;
    }
    memcpy(out,&pointer,8);return TRUE;
}
static BOOL test_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    (void)process;BOOL okay=test_raw((uintptr_t)at,out,bytes);if(got)*got=okay?bytes:0;return okay;
}
#define ReadProcessMemory test_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
static BOOL read_exact(uintptr_t at,void *out,SIZE_T bytes){return rds_read(at,out,bytes);}
static HMODULE test_module(const WCHAR *unused){(void)unused;return (HMODULE)test_base;}
#define GetModuleHandleW test_module
static BOOL ld_pointer(uintptr_t p){return p>=0x10000u && p<=UINT64_C(0x7FFFFFFFFFFF) && !(p&7u);}
static BOOL ach_vt(uintptr_t p,unsigned rva){uintptr_t vt=0;return read_exact(p,&vt,8) && vt==test_base+rva;}
static BOOL ld_vector(uintptr_t field,unsigned limit,unsigned stride,LoadGameVector *out) {
    LoadGameVector a={0},b={0};ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(field) || !stride || !read_exact(field,&a,sizeof(a)) || a.count<0 ||
       a.capacity<a.count || a.capacity>4096 || (unsigned)a.count>limit ||
       (a.count && (!ld_pointer(a.array) || a.array>UINTPTR_MAX-(uintptr_t)a.count*stride)) ||
       !read_exact(field,&b,sizeof(b)) || memcmp(&a,&b,sizeof(a)))return FALSE;
    *out=a;return TRUE;
}
static BOOL object_name_is(uintptr_t p,const char *name){(void)p;(void)name;return FALSE;}
static BOOL mp_country_source_header_current(const MapDocument *d,const MpCountrySource *s){(void)d;(void)s;return FALSE;}
static BOOL mp_country_member_read(const MpCountrySourceHeader *h,unsigned i,MpCountryMember *m){(void)h;(void)i;(void)m;return FALSE;}
static BOOL mpcs_selection_read(uintptr_t m,MpCountrySelection *s){(void)m;(void)s;return FALSE;}
static BOOL mpcs_resolve(uintptr_t db,uint32_t ref,uintptr_t *p){(void)db;(void)ref;(void)p;return FALSE;}
static BOOL mp_document_current(const MapDocument *d){(void)d;return FALSE;}
#include "map_country_public_text.inc"
#include "pdx_string.inc"
#include "map_country_panel.inc"
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line=%u: %s\n",(unsigned)__LINE__,#x);exit(1);}}while(0)
static void putp(void *at,uintptr_t value){memcpy(at,&value,8);}
static void put32(void *at,uint32_t value){memcpy(at,&value,4);}
static void vector(void *at,uintptr_t array,unsigned capacity,unsigned count) {
    putp(at,array);put32((unsigned char *)at+8u,capacity);put32((unsigned char *)at+12u,count);
}
static void setup(MpCountryPanelDocument *d) {
    static const unsigned slots[]={5u,0u,2u,0u,0u,0u,0u,0u,0u,0u,1u,0u,0u,0u};
    static const unsigned vt[]={0x630FE00u,0x630FE00u,0x630FE00u,0x6319C88u,0x6315CE8u,0x630FE00u,
        0x630FE00u,0x630F7E0u,0x6315CE8u,0x630F7E0u,0x6315CE8u,0x630F7E0u,0x630F7E0u,0x656D6E8u};
    CHECK(!rds_current);ZeroMemory(fixture,sizeof(*fixture));ZeroMemory(d,sizeof(*d));
    forbidden_reads=mutate_on=mutation_reads=0;mutation_at=0;
    for(unsigned i=0;i<4u;++i)fixture->types[i]=100u+i;
    uintptr_t context=(uintptr_t)fixture->definition;
    for(unsigned i=0;i<14u;++i) {
        unsigned char *n=fixture->node[i];unsigned count=i<13u?slots[i+1u]+1u:2u;
        putp(n,test_base+vt[i]);putp(n+0xF0u,i?(uintptr_t)fixture->node[i-1u]:0u);putp(n+0xE0u,context);
        put32(n+0xD8u,i==3u?0x4040u:0x4020u);put32(n+0x110u,0x3F800000u);put32(n+0x114u,0x3F800000u);
        putp(n+0xF8u,(uintptr_t)fixture->children[i]);put32(n+0x100u,count);put32(n+0x104u,count);
        if(i<13u)fixture->children[i][slots[i+1u]]=(uintptr_t)fixture->node[i+1u];
        CHECK(mpp_node_read((uintptr_t)n,i?(uintptr_t)fixture->node[i-1u]:0u,context,slots[i],&d->node[i].identity));
        d->node[i].parent_node=i?i-1u:UINT32_MAX;d->node[i].depth=i;
    }
    d->node_count=14u;d->layout.loaded=TRUE;d->layout.selected_tab=MPP_DIPLOMACY;d->layout.visible[MPP_DIPLOMACY]=TRUE;
    d->layout.page[MPP_DIPLOMACY]=d->node[0].identity;d->loaded=TRUE;
    putp(fixture->lobby,test_base+0x6319598u);vector(fixture->lobby+0x90u,0,0,0);
    fixture->members[0]=(uintptr_t)fixture->organization;fixture->members[1]=(uintptr_t)fixture->other;
    vector(fixture->lobby+0x108u,(uintptr_t)fixture->members,2u,2u);
    putp(fixture->node[13]+0x1D8u,(uintptr_t)fixture->definition);putp(fixture->node[13]+0xE8u,(uintptr_t)fixture->supply);
    vector(fixture->supply+0x90u,(uintptr_t)fixture->record,1u,1u);
    putp(fixture->record,test_base+0x75EF2D8u);put32(fixture->record+8u,0x1000001u);
    putp(fixture->record+0x28u,test_base+0x3B6B0C0u);fixture->record[0x30]=2u;
    put32(fixture->record+0x38u,fixture->types[3]);fixture->record[0x3C]=1u;
    putp(fixture->database+0x30u,(uintptr_t)fixture->slots);put32(fixture->database+0x3Cu,2u);
    putp(fixture->slots+16u+8u,(uintptr_t)fixture->organization);put32(fixture->organization+0x130u,0x1000001u);
    CHECK(mpd_append_owner(d,(uintptr_t)fixture->lobby,13u,MPD_ORGANIZATION,0u,0u,UINT32_MAX));
    CHECK(d->count==1u && d->item[0].readable && d->item[0].diplomacy.loaded);
}
static BOOL current(MpCountryPanelDocument *d) {
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    return rds_finish(scope,mpd_item_current(d,0u));
}
/* A distinct path/model variant: Desc is supplied on the carrier while the
 * Category is inherited through six reciprocal ancestors. Both real record
 * resolutions and both typed membership vectors must remain current. */
static void setup_relation(MpCountryPanelDocument *d) {
    static const unsigned slots[]={5u,0u,2u,0u,0u,0u,0u,1u,0u,1u,0u,0u,1u,0u};
    static const unsigned vt[]={0x630FE00u,0x630FE00u,0x630FE00u,0x6319C88u,0x6315CE8u,0x630FE00u,
        0x630FE00u,0x6315CE8u,0x630F7E0u,0x6315CE8u,0x630F7E0u,0x630F7E0u,0x630F7E0u,0x656D6E8u};
    setup(d);ZeroMemory(d,sizeof(*d));ZeroMemory(fixture->children,sizeof(fixture->children));
    for(unsigned i=0;i<14u;++i) {
        unsigned char *n=fixture->node[i];ZeroMemory(n,sizeof(fixture->node[i]));
        unsigned count=i<13u?slots[i+1u]+1u:2u;
        putp(n,test_base+vt[i]);putp(n+0xF0u,i?(uintptr_t)fixture->node[i-1u]:0u);
        putp(n+0xE0u,(uintptr_t)fixture->definition);put32(n+0xD8u,i==3u?0x4040u:0x4020u);
        put32(n+0x110u,0x3F800000u);put32(n+0x114u,0x3F800000u);
        putp(n+0xF8u,(uintptr_t)fixture->children[i]);put32(n+0x100u,count);put32(n+0x104u,count);
        if(i<13u)fixture->children[i][slots[i+1u]]=(uintptr_t)fixture->node[i+1u];
        CHECK(mpp_node_read((uintptr_t)n,i?(uintptr_t)fixture->node[i-1u]:0u,(uintptr_t)fixture->definition,slots[i],&d->node[i].identity));
        d->node[i].parent_node=i?i-1u:UINT32_MAX;d->node[i].depth=i;
    }
    d->node_count=14u;d->layout.loaded=TRUE;d->layout.selected_tab=MPP_DIPLOMACY;d->layout.visible[MPP_DIPLOMACY]=TRUE;
    d->layout.page[MPP_DIPLOMACY]=d->node[0].identity;d->loaded=TRUE;
    fixture->category_members[0]=(uintptr_t)fixture->category;fixture->category_members[1]=(uintptr_t)fixture->other_category;
    fixture->relation_members[0]=(uintptr_t)fixture->description;fixture->relation_members[1]=(uintptr_t)fixture->other_description;
    vector(fixture->lobby+0x90u,(uintptr_t)fixture->category_members,2u,2u);
    vector(fixture->category+0x50u,(uintptr_t)fixture->relation_members,2u,2u);
    putp(fixture->node[7]+0xE8u,(uintptr_t)fixture->category_supply);
    vector(fixture->category_supply+0x90u,(uintptr_t)fixture->category_record,1u,1u);
    putp(fixture->category_record,test_base+0x75EF2C8u);putp(fixture->category_record+8u,(uintptr_t)fixture->category);
    putp(fixture->category_record+0x28u,test_base+0x13BD5F0u);fixture->category_record[0x30]=3u;
    put32(fixture->category_record+0x38u,fixture->types[1]);fixture->category_record[0x3C]=1u;
    putp(fixture->node[13]+0xE8u,(uintptr_t)fixture->supply);putp(fixture->node[13]+0x1D8u,(uintptr_t)fixture->definition);
    putp(fixture->record,test_base+0x75EF2B8u);putp(fixture->record+8u,(uintptr_t)fixture->description);
    putp(fixture->record+0x28u,test_base+0x13BD510u);fixture->record[0x30]=3u;
    put32(fixture->record+0x38u,fixture->types[2]);
    CHECK(mpd_append_owner(d,(uintptr_t)fixture->lobby,13u,MPD_RELATION,0u,0u,7u));
    CHECK(d->count==1u && d->item[0].readable && d->item[0].diplomacy.loaded);
}
int main(void) {
    fixture=calloc(1u,sizeof(*fixture));MpCountryPanelDocument *d=calloc(1u,sizeof(*d));CHECK(fixture && d);
    setup(d);CHECK(current(d));CHECK(!forbidden_reads);
    CHECK(d->item[0].diplomacy.record.fullref==0x1000001u && d->item[0].diplomacy.member_index==0u);
    WCHAR label[96]={0};CHECK(mpd_label(&d->item[0].diplomacy,label,96u) && !wcscmp(label,L"Organizacja międzynarodowa 1"));
    fixture->members[1]=fixture->members[0];CHECK(!current(d)); /* same header/count, new duplicate */
    setup(d);fixture->members[0]=(uintptr_t)fixture->other;CHECK(!current(d));
    setup(d);put32(fixture->organization+0x130u,0x2000001u);CHECK(!current(d)); /* same low24, changed full ref */
    setup(d);putp(fixture->slots+24u,(uintptr_t)fixture->other);CHECK(!current(d));
    setup(d);put32(fixture->database+0x3Cu,1u);CHECK(!current(d));
    setup(d);putp(fixture->record,test_base+0x75EF2C8u);CHECK(!current(d));
    setup(d);fixture->record[0x30]=3u;CHECK(!current(d));
    setup(d);fixture->record[0x3C]=0u;CHECK(!current(d));
    setup(d);putp(fixture->record+0x28u,test_base+0x13BD5F0u);CHECK(!current(d));
    setup(d);putp(fixture->node[13]+0x1D0u,(uintptr_t)fixture->definition);CHECK(!current(d));
    setup(d);putp(fixture->node[13]+0x1D8u,(uintptr_t)fixture->other);CHECK(!current(d));
    setup(d);fixture->children[1][0]=(uintptr_t)fixture->node[2];CHECK(!current(d)); /* second reciprocal alias */
    setup(d);putp(fixture->node[8]+0xF0u,(uintptr_t)fixture->node[6]);CHECK(!current(d));
    setup(d);put32(fixture->node[7]+0xD8u,0x4038u);CHECK(!current(d));
    setup(d);putp(fixture->node[13],test_base+BUTTON_VTABLE_RVA);CHECK(!current(d));
    for(unsigned pass=1u;pass<=2u;++pass) {
        setup(d);mutation_at=(uintptr_t)fixture->record+0x30u;mutate_on=pass+1u;
        CHECK(!current(d));CHECK(rds_last.reason==6u && rds_last.pass==pass);
    }
    setup(d);MpdItemProof out;memset(&out,0xA5,sizeof(out));put32(fixture->organization+0x130u,UINT32_MAX);
    CHECK(!mpd_item_sample(d,0u,&out));MpdItemProof zero={0};CHECK(!memcmp(&out,&zero,sizeof(out)));
    setup_relation(d);CHECK(current(d));
    CHECK(d->item[0].diplomacy.record.hops==1u && d->item[0].diplomacy.category_record.hops==7u);
    CHECK(mpd_label(&d->item[0].diplomacy,label,96u) && !wcscmp(label,L"Relacja 1 w kategorii 1"));
    fixture->relation_members[1]=fixture->relation_members[0];CHECK(!current(d));
    setup_relation(d);putp(fixture->record+8u,(uintptr_t)fixture->other_description);CHECK(!current(d));
    setup_relation(d);putp(fixture->category_record+8u,(uintptr_t)fixture->other_category);CHECK(!current(d));
    setup_relation(d);fixture->category_record[0x3C]=0u;CHECK(!current(d));
    setup_relation(d);putp(fixture->supply+0xF8u,(uintptr_t)fixture->node[12]);CHECK(!current(d)); /* retained redirect changed */
    setup_relation(d);putp(fixture->supply+0xF8u,(uintptr_t)fixture->other);CHECK(!current(d)); /* foreign, no fallback */
    CHECK(!forbidden_reads);SecureZeroMemory(d,sizeof(*d));free(d);SecureZeroMemory(fixture,sizeof(*fixture));free(fixture);
    printf("map_country_diplomacy: %u/%u PASS\n",checks,checks);return 0;
}
