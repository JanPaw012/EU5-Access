/* Synthetic real map/lobby topology plus the measured supplied sort source.
 * Uses production graph readers and real owned memory; no EU5, callbacks,
 * captions/private fields, native getters, input hooks or campaign start. */
#define MAP_CONTENT_SELFTEST_FIXTURE_ONLY
#define EU5ACCESS_MAP_COUNTRY_CONTENT_SELFTEST
#include "map_content_selftest.c"
#include "map_country_content.inc"

typedef struct MpcFixture {
    MpfFixture map;
    _Alignas(8) unsigned char handler[0xF90],source[0x410];
    _Alignas(8) unsigned char box[0x210],spare[3][0x210],data[0xA0],record[192];
    _Alignas(8) unsigned char country[MP_COUNTRY_LIMIT][0x18];
    uintptr_t array[MP_COUNTRY_LIMIT],children[3];
} MpcFixture;
static unsigned char *mpc_global_memory;
static MpcFixture *mpc_read_fixture;
static unsigned mpc_member_prefix_reads,mpc_source_prefix_reads,mpc_prefix_overreads;
static uintptr_t mpc_partial_address;
static SIZE_T mpc_partial_size;
static unsigned mpc_partial_after,mpc_partial_reads;
/* This substitute delegates all complete reads to the existing real-memory
 * fixture. Only the three batched prefix read sites are wrapped: they record
 * the exact public spans and can return FALSE after copying size-1 bytes. */
static BOOL mpc_fixture_read_exact(uintptr_t address,void *out,SIZE_T size) {
    if(mpc_read_fixture) {
        uintptr_t country=(uintptr_t)mpc_read_fixture->country;
        uintptr_t source=(uintptr_t)mpc_read_fixture->source+0x3F8u;
        if(address>=country && address<country+sizeof(mpc_read_fixture->country)) {
            SIZE_T offset=(SIZE_T)((address-country)%sizeof(mpc_read_fixture->country[0]));
            if(offset>=20u || size>20u-offset) {++mpc_prefix_overreads;return FALSE;}
            if(!offset && size==20u) ++mpc_member_prefix_reads;
        }
        if(address>=source && address<source+24u) {
            if(address!=source || size!=24u) {++mpc_prefix_overreads;return FALSE;}
            ++mpc_source_prefix_reads;
        }
    }
    if(address==mpc_partial_address && size==mpc_partial_size &&
       ++mpc_partial_reads==mpc_partial_after) {
        if(size>1u) (void)read_exact(address,out,size-1u);
        return FALSE;
    }
    return read_exact(address,out,size);
}
static void mpc_prefix_tracking_reset(void) {
    mpc_member_prefix_reads=mpc_source_prefix_reads=mpc_prefix_overreads=0;
    mpc_partial_address=0;mpc_partial_size=0;mpc_partial_after=mpc_partial_reads=0;
}
static void mpc_change_prefix(uintptr_t address,unsigned size,unsigned offset,const void *value,unsigned value_size) {
    unsigned char bytes[24]={0};
    CHECK(size<=sizeof(bytes) && offset<=size && value_size<=size-offset);
    memcpy(bytes,(void *)address,size);memcpy(bytes+offset,value,value_size);
    ngl_change(address,address,bytes,size,1);
}
/* All additional type globals occupy this small owned region. Its base is
 * chosen so the existing native fixture's global readers keep their exact
 * relative addresses; no process/module memory is modified or simulated
 * by approving a source-reader return value. */
static void mpc_type_global(unsigned rva,uint32_t value) {
    ngl_word(mpc_global_memory,rva-0x8350000u,value);
}
static void mpc_init(MpcFixture *f) {
    ZeroMemory(f,sizeof(*f));mpf_init(&f->map);
    mpc_read_fixture=f;mpc_prefix_tracking_reset();
    memcpy(f->handler,f->map.lobby.handler,sizeof(f->map.lobby.handler));
    ngl_ptr(f->map.lobby.gfx,0x70,(uintptr_t)f->handler+0x40u);
    ngl_ptr(f->map.lobby.model,0x60,(uintptr_t)f->handler);
    ngl_ptr(f->handler,0xF88,(uintptr_t)f->source);
    mpc_type_global(0x8352BA8u,100);mpc_type_global(0x8354A54u,17);
    mpc_type_global(0x835206Cu,13);mpc_type_global(0x83B48A8u,147);
    ngl_ptr(f->source,0,ngl_fixture_base+0x6390B08u);
    ngl_ptr(f->source,0x3F8,(uintptr_t)f->array);
    ngl_word(f->source,0x400,(uint32_t)-7);ngl_word(f->source,0x404,2);
    ngl_ptr(f->source,0x408,UINTPTR_MAX);
    for(unsigned i=0;i<MP_COUNTRY_LIMIT;++i) {
        f->array[i]=(uintptr_t)f->country[i];
        ngl_ptr(f->country[i],0,ngl_fixture_base+0x65E5DD0u);
        ngl_ptr(f->country[i],8,ngl_fixture_base+0x65E7AA8u);
        /* Same low24 index, different generations for the first two. */
        ngl_word(f->country[i],0x10,i==1u?0x01000000u:i);
    }
    uintptr_t context=(uintptr_t)f->map.lobby.context;
    ngl_node(f->box,0x630FE00u,NULL,(uintptr_t)mpf_node(&f->map,MPP_LIST),context,0x4020u);
    ngl_ptr(f->box,0xF8,(uintptr_t)f->children);ngl_word(f->box,0x104,3);
    f->map.child[MPP_LIST][0]=(uintptr_t)f->box;
    for(unsigned i=0;i<3;++i) {
        ngl_node(f->spare[i],UBER_WIDGET_VTABLE_RVA,NULL,(uintptr_t)f->box,context,0x4020u);
        f->children[i]=(uintptr_t)f->spare[i];
    }
    ngl_ptr(f->box,0xE8,(uintptr_t)f->data);
    ngl_ptr(f->data,0x90,(uintptr_t)f->record);ngl_word(f->data,0x98,2);ngl_word(f->data,0x9C,2);
    ngl_ptr(f->record,0,(uintptr_t)f->source);f->record[0x30]=1;f->record[0x3C]=1;
    ngl_word(f->record,0x38,147);ngl_ptr(f->record,0x28,UINTPTR_MAX);
    ngl_word(f->record,64+0x38,777);f->record[64+0x30]=255;f->record[64+0x3C]=255;
    ngl_ptr(f->record,64,UINTPTR_MAX);ngl_ptr(f->record,64+0x28,UINTPTR_MAX);
    ngl_private_record=(uintptr_t)f->record+64u;
}
static void mpc_doc(MpcFixture *f,MapDocument *doc) {
    (void)f;CHECK(mp_snapshot(doc));
    CHECK(doc->loaded && doc->layout.list && doc->layout.list_container);
}
static void mpc_reject(MpcFixture *f,MpCountrySource *out) {
    MapDocument doc;mpc_doc(f,&doc);memset(out,0xCC,sizeof(*out));
    CHECK(!mp_country_source_load(&doc,out));CHECK(ngl_zero(out,sizeof(*out)));
    CHECK(!ngl_private_reads);mpc_init(f);
}
static void mpc_positive(MpcFixture *f,MpCountrySource *source) {
    MapDocument doc;mpc_doc(f,&doc);
    CHECK(mp_country_source_load(&doc,source));
    CHECK(source->loaded && source->count==2 && source->capacity_metadata==-7 &&
        source->handler==(uintptr_t)f->handler && source->source==(uintptr_t)f->source &&
        source->array==(uintptr_t)f->array && source->allocator==UINTPTR_MAX);
    CHECK(source->context_type==100 && source->result_type==17 && source->country_type==13 && source->sort_type==147);
    CHECK(source->sort_data==(uintptr_t)f->data && source->sort_record==(uintptr_t)f->record &&
        source->sort_records.count==2 && source->list_box.address==(uintptr_t)f->box);
    CHECK(source->country[0].pointer==(uintptr_t)f->country[0] && source->country[0].fullref==0 &&
        source->country[1].pointer==(uintptr_t)f->country[1] && source->country[1].fullref==0x01000000u);
    CHECK(mp_country_source_header_current(&doc,source));
    CHECK(mp_country_member_current(&doc,source,0));CHECK(mp_country_member_current(&doc,source,1));
    CHECK(!ngl_private_reads);
    /* A real Vars dictionary-generation update rejects the old complete
     * MapDocument, while the fresh document still proves the SAME source.
     * Revalidation must not relax or overwrite the cached source stamp. */
    MpCountrySourceHeader cached_header={0},fresh_header={0};
    memcpy(&cached_header,source,sizeof(cached_header));
    ngl_word(f->map.game_lobby,0x508,doc.vars.generation+1u);
    CHECK(!mp_country_source_header_current(&doc,source));
    CHECK(!mp_country_member_current(&doc,source,0));
    MapDocument fresh_doc={0};CHECK(mp_snapshot(&fresh_doc));
    CHECK(fresh_doc.vars.generation==doc.vars.generation+1u);
    CHECK(mp_country_source_header_read(&fresh_doc,&fresh_header));
    CHECK(!memcmp(&cached_header,&fresh_header,sizeof(cached_header)));
    CHECK(mp_country_source_header_current(&fresh_doc,source));
    CHECK(mp_country_member_current(&fresh_doc,source,0));
    doc=fresh_doc;
    /* The four bytes after the full reference are not identity fields. */
    ngl_word(f->country[1],0x14,0xAABBCCDDu);
    CHECK(mp_country_member_current(&doc,source,1));
    /* A direct supplied record's inactive getter union is ignored. */
    ngl_ptr(f->record,0x28,(uintptr_t)f->country[0]);
    CHECK(mp_country_source_header_current(&doc,source));CHECK(mp_country_member_current(&doc,source,1));
    /* Header/navigation never walks all cached countries. */
    uint32_t changed=2;
    mpc_change_prefix((uintptr_t)f->country[0],20,16,&changed,4);
    CHECK(mp_country_source_header_current(&doc,source));CHECK(ngl_change_reads==0);
    CHECK(mp_country_member_current(&doc,source,1));CHECK(ngl_change_reads==0);
    ngl_stop_change();ngl_word(f->country[0],0x10,2);
    CHECK(mp_country_source_header_current(&doc,source));CHECK(!mp_country_member_current(&doc,source,0));
    CHECK(mp_country_member_current(&doc,source,1));
    mpc_init(f);mpc_doc(f,&doc);CHECK(mp_country_source_load(&doc,source));
    /* A structurally current, unrecognized list flag state does not block
     * reading the real model source or invent list visibility. */
    ngl_word(mpf_node(&f->map,MPP_LIST_CONTAINER),0xD8,0x4020u);mpc_doc(f,&doc);
    CHECK(!doc.list_known);CHECK(mp_country_source_load(&doc,source));CHECK(mp_country_member_current(&doc,source,1));
    CHECK(!ngl_private_reads);mpc_init(f);
}
static void mpc_invalid(MpcFixture *f,MpCountrySource *out) {
    mpc_type_global(0x835206Cu,0);mpc_reject(f,out);
    mpc_type_global(0x83B48A8u,UINT32_MAX);mpc_reject(f,out);
    mpc_type_global(0x8354A54u,13);mpc_reject(f,out);
    ngl_ptr(f->handler,0xF88,ngl_fixture_base+0x8404990u);mpc_reject(f,out);
    ngl_ptr(f->handler,0xF88,(uintptr_t)f->source+1u);mpc_reject(f,out);
    ngl_ptr(f->source,0,ngl_fixture_base+0x65E5DD0u);mpc_reject(f,out);
    ngl_ptr(f->record,0,(uintptr_t)f->country[0]);mpc_reject(f,out);
    f->record[0x30]=0;mpc_reject(f,out);f->record[0x3C]=0;mpc_reject(f,out);
    ngl_word(f->record,0x38,13);mpc_reject(f,out);
    memcpy(f->record+64,f->record,64);mpc_reject(f,out);
    ngl_word(f->data,0x98,33);ngl_word(f->data,0x9C,33);mpc_reject(f,out);
    ngl_ptr(f->box,0xE8,0);mpc_reject(f,out);
    ngl_ptr(f->box,0,ngl_fixture_base+UBER_WIDGET_VTABLE_RVA);mpc_reject(f,out);
    ngl_word(f->box,0x104,2);mpc_reject(f,out);
    ngl_ptr(f->box,0xE0,(uintptr_t)f->source);mpc_reject(f,out);
    ngl_ptr(f->spare[1],0xF0,(uintptr_t)f->source);mpc_reject(f,out);
    ngl_word(f->source,0x404,(uint32_t)-1);mpc_reject(f,out);
    ngl_word(f->source,0x404,MP_COUNTRY_LIMIT+1u);mpc_reject(f,out);
    ngl_ptr(f->source,0x3F8,0);mpc_reject(f,out);
    ngl_ptr(f->source,0x3F8,(uintptr_t)f->array+1u);mpc_reject(f,out);
    f->array[1]=f->array[0];mpc_reject(f,out);
    ngl_word(f->country[1],0x10,0);mpc_reject(f,out);
    ngl_word(f->country[1],0x10,UINT32_MAX);mpc_reject(f,out);
    ngl_ptr(f->country[1],0,ngl_fixture_base+0x65E7AA8u);mpc_reject(f,out);
    ngl_ptr(f->country[1],8,ngl_fixture_base+0x65E5DD0u);mpc_reject(f,out);
    f->array[1]=(uintptr_t)f->country[1]+1u;mpc_reject(f,out);
    ngl_fail_address=(uintptr_t)f->array+8u;mpc_reject(f,out);
    ngl_fail_address=(uintptr_t)f->country[1];mpc_reject(f,out);
    MapDocument doc;mpc_doc(f,&doc);
    CHECK(!mp_country_source_load(NULL,out) && ngl_zero(out,sizeof(*out)));
    CHECK(!mp_country_source_load(&doc,NULL));CHECK(!mp_country_source_header_current(&doc,NULL));
    CHECK(!mp_country_member_current(&doc,NULL,0));CHECK(!mp_country_source_header_current(NULL,out));
    CHECK(!mp_country_member_current(NULL,out,0));
    CHECK(mp_country_source_load(&doc,out));CHECK(!mp_country_member_current(&doc,out,2));
    ngl_ptr(f->handler,0xF88,(uintptr_t)f->country[0]);
    CHECK(!mp_country_source_header_current(&doc,out));CHECK(!mp_country_member_current(&doc,out,0));
    ngl_ptr(f->handler,0xF88,(uintptr_t)f->source);
    out->loaded=FALSE;CHECK(!mp_country_source_header_current(&doc,out));CHECK(!mp_country_member_current(&doc,out,0));
    mpc_init(f);
}
static void mpc_limits_and_races(MpcFixture *f,MpCountrySource *out) {
    MapDocument doc;mpc_doc(f,&doc);
    /* Empty source is explicit metadata, not a conclusion about playability. */
    ngl_word(f->source,0x404,0);ngl_ptr(f->source,0x3F8,0);
    CHECK(mp_country_source_load(&doc,out) && out->loaded && !out->count && !out->array);
    CHECK(mp_country_source_header_current(&doc,out));CHECK(!mp_country_member_current(&doc,out,0));
    mpc_init(f);mpc_doc(f,&doc);
    /* Inclusive maximum is checked by the real loader; names are not read. */
    ngl_word(f->source,0x404,MP_COUNTRY_LIMIT);
    CHECK(mp_country_source_load(&doc,out) && out->count==(int32_t)MP_COUNTRY_LIMIT);
    CHECK(mp_country_member_current(&doc,out,MP_COUNTRY_LIMIT-1u));
    mpc_init(f);
    uint32_t changed=1;
    mpc_change_prefix((uintptr_t)f->source+0x3F8u,24,12,&changed,4);mpc_reject(f,out);
    changed=3;
    mpc_change_prefix((uintptr_t)f->country[0],20,16,&changed,4);mpc_reject(f,out);
    uintptr_t pointer=(uintptr_t)f->country[2];
    ngl_change((uintptr_t)f->array+8u,(uintptr_t)f->array+8u,&pointer,8,1);mpc_reject(f,out);
    changed=13;
    ngl_change(ngl_fixture_base+0x83B48A8u,ngl_fixture_base+0x83B48A8u,&changed,4,1);mpc_reject(f,out);
    mpc_doc(f,&doc);CHECK(mp_country_source_load(&doc,out));
    changed=4;mpc_change_prefix((uintptr_t)f->country[1],20,16,&changed,4);
    CHECK(!mp_country_member_current(&doc,out,1));ngl_stop_change();mpc_init(f);
    mpc_doc(f,&doc);CHECK(mp_country_source_load(&doc,out));
    ngl_word(f->source,0x400,1);CHECK(!mp_country_source_header_current(&doc,out));
    CHECK(!mp_country_member_current(&doc,out,0));mpc_init(f);
}
static void mpc_prefix_boundaries(MpcFixture *f,MpCountrySource *out) {
    MapDocument doc;mpc_doc(f,&doc);
    mpc_prefix_tracking_reset();
    CHECK(mp_country_source_load(&doc,out));
    /* Two full samples, each bracketed by two complete header reads; every
     * header still reads its 24-byte metadata twice with exact comparison. */
    CHECK(mpc_source_prefix_reads==8u && mpc_member_prefix_reads==4u);
    CHECK(!mpc_prefix_overreads && !ngl_private_reads);
    MpCountrySourceHeader header={0};MpCountryMember member={0};
    mpc_prefix_tracking_reset();CHECK(mp_country_source_header_read(&doc,&header));
    CHECK(mpc_source_prefix_reads==2u && !mpc_member_prefix_reads && !mpc_prefix_overreads);
    mpc_prefix_tracking_reset();CHECK(mp_country_member_read(&header,1,&member));
    CHECK(mpc_member_prefix_reads==1u && !mpc_source_prefix_reads && !mpc_prefix_overreads);
    CHECK(member.fullref==0x01000000u);
    ngl_word(f->country[1],0x14,0xDEADBEEFu);
    CHECK(mp_country_member_read(&header,1,&member) && member.fullref==0x01000000u);
    CHECK(!mpc_prefix_overreads && !ngl_private_reads);
    /* A partial 20-byte read cannot publish a partly filled member. */
    mpc_prefix_tracking_reset();mpc_partial_address=(uintptr_t)f->country[1];
    mpc_partial_size=20u;mpc_partial_after=1u;memset(&member,0xCC,sizeof(member));
    CHECK(!mp_country_member_read(&header,1,&member) && ngl_zero(&member,sizeof(member)));
    CHECK(mpc_partial_reads==1u && mpc_member_prefix_reads==1u && !mpc_prefix_overreads);
    /* Both the initial and repeated 24-byte read must be complete. */
    for(unsigned after=1;after<=2u;++after) {
        mpc_prefix_tracking_reset();mpc_partial_address=(uintptr_t)f->source+0x3F8u;
        mpc_partial_size=24u;mpc_partial_after=after;memset(&header,0xCC,sizeof(header));
        CHECK(!mp_country_source_header_read(&doc,&header) && ngl_zero(&header,sizeof(header)));
        CHECK(mpc_partial_reads==after && mpc_source_prefix_reads==after && !mpc_prefix_overreads);
    }
    mpc_prefix_tracking_reset();mpc_partial_address=(uintptr_t)f->country[1];
    mpc_partial_size=20u;mpc_partial_after=1u;memset(out,0xCC,sizeof(*out));
    CHECK(!mp_country_source_load(&doc,out) && ngl_zero(out,sizeof(*out)));
    CHECK(mpc_partial_reads==1u && !mpc_prefix_overreads && !ngl_private_reads);
    /* A mutation of EACH public metadata field between the two bounded
     * reads is refused. Capacity remains metadata, not a >=count guess. */
    const unsigned offsets[4]={0u,8u,12u,16u},sizes[4]={8u,4u,4u,8u};
    for(unsigned i=0;i<4u;++i) {
        mpc_init(f);mpc_doc(f,&doc);
        uintptr_t pointer=i==0u?(uintptr_t)f->array+8u:0u;int32_t number=i==1u?-6:1;
        mpc_change_prefix((uintptr_t)f->source+0x3F8u,24u,offsets[i],
            sizes[i]==8u?(const void *)&pointer:(const void *)&number,sizes[i]);
        memset(&header,0xCC,sizeof(header));
        CHECK(!mp_country_source_header_read(&doc,&header) && ngl_zero(&header,sizeof(header)));
        CHECK(ngl_change_reads==2u && mpc_source_prefix_reads==2u && !mpc_prefix_overreads);
        CHECK(!ngl_private_reads);
    }
    mpc_init(f);
}
#ifndef MAP_COUNTRY_CONTENT_SELFTEST_FIXTURE_ONLY
int main(void) {
    mpc_global_memory=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,0x70000u);CHECK(mpc_global_memory!=NULL);
    CHECK((uintptr_t)mpc_global_memory>0x8350000u);
    ngl_fixture_base=(uintptr_t)mpc_global_memory-0x8350000u;
    MpcFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    MpCountrySource *source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*source));CHECK(source!=NULL);
    mpc_init(f);mpc_positive(f,source);mpc_invalid(f,source);mpc_limits_and_races(f,source);
    mpc_prefix_boundaries(f,source);
    CHECK(!ngl_private_reads);
    SecureZeroMemory(source,sizeof(*source));HeapFree(GetProcessHeap(),0,source);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    SecureZeroMemory(mpc_global_memory,0x70000u);HeapFree(GetProcessHeap(),0,mpc_global_memory);
    printf("map_country_content_selftest: %u checks PASS\n",ngl_checks);return 0;
}
#endif
