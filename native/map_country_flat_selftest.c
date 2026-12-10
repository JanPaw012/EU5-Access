/* Actual flat data/cache and bounded HWND actor, with explicit synthetic
 * source/locale/name services. No EU5, native getters, GUI input or sorting.
 */
#define main mpc_catalogue_original_main
#include "map_country_catalogue_selftest.c"
#undef main
static BOOL flat_source_ok,flat_locale_read_ok;
static unsigned flat_source_loads,flat_locale_reads;
static BOOL mp_country_source_load(const MapDocument *doc,MpCountrySource *out) {
    (void)doc;++flat_source_loads;
    if(!out || !flat_source_ok) return FALSE;
    *out=source;return TRUE;
}
static BOOL mpc_locale_read(MpCountryLocaleIdentity *out) {
    ++flat_locale_reads;
    if(!out || !flat_locale_read_ok) return FALSE;
    out->table=88;out->version=locale_version;return TRUE;
}
static BOOL mp_country_member_current(const MapDocument *doc,const MpCountrySource *saved,unsigned index) {
    (void)doc;++member_reads;
    return header_ok && member_ok && saved && saved->loaded && saved->identity==source.identity &&
        saved->count==source.count && index<(unsigned)source.count &&
        !memcmp(&saved->country[index],&source.country[index],sizeof(MpCountryMember));
}
#include "map_country_flat.inc"
static void flat_reset(void) {
    reset();flat_source_ok=flat_locale_read_ok=TRUE;flat_source_loads=flat_locale_reads=0;
}
static void flat_complete(MpCountryFlat *flat,const MapDocument *doc,ULONG_PTR serial) {
    CHECK(mpc_checked_read(&posted)==ACT_MAP_READ);pending=FALSE;
    CHECK(mpcf_names_result(flat,doc,serial,ACT_MAP_READ));
}
static void flat_lazy(void) {
    MapDocument doc={0};doc.layout.proof.model=77;MpCountryFlat flat={0};ULONG_PTR serial=0;
    flat_reset();CHECK(mpcf_open(&flat,&doc));
    CHECK(flat.loaded && flat.count==20 && !flat.pending && !calls && !geography_reads && !geography_checks);
    CHECK(flat_source_loads==1 && flat_locale_reads==1);
    for(unsigned i=0;i<flat.count;++i)CHECK(!flat.name[i].ready && !flat.name[i].text[0]);
    /* Source identity/order is used verbatim, including full generation bits.
     * The fixtures' names happen to differ from any locale sort order. */
    CHECK(flat.source->country[0].pointer==100 && flat.source->country[19].pointer==119);
    CHECK(!mpcf_name(&flat,&doc,17));
    CHECK(mpcf_request_names(&flat,NULL,&doc,17,&serial));
    CHECK(flat.pending && posted.map_read_mode==MPC_READ_FLAT && mpc_batch.first==16 && mpc_batch.count==4);
    CHECK(!mpcf_open(&flat,&doc));CHECK(!mpcf_request_names(&flat,NULL,&doc,0,&serial));
    serial=flat.serial;flat_complete(&flat,&doc,serial);
    CHECK(!flat.pending && calls_by_kind[MPC_NAME_COUNTRY]==4 && !calls_by_kind[MPC_NAME_CONTINENT] &&
        !calls_by_kind[MPC_NAME_SUBCONTINENT] && !geography_reads && !geography_checks);
    CHECK(mpcf_name(&flat,&doc,17) && !mpcf_name(&flat,&doc,0));
    CHECK(!mpcf_request_names(&flat,NULL,&doc,17,&serial) && !serial);
    unsigned before=calls;CHECK(mpcf_request_names(&flat,NULL,&doc,0,&serial));
    CHECK(mpc_batch.first==0 && mpc_batch.count==16);flat_complete(&flat,&doc,serial);
    unsigned completed=mpc_batch.completed;
    CHECK(completed>0 && completed<16 && calls==before+completed);
    for(unsigned i=0;i<16;++i)CHECK(flat.name[i].ready==(i<completed));
    /* No background fetch follows a partial result. A further explicit
     * missing-row request stays within the same requested block. */
    before=calls;CHECK(!flat.pending && !pending && mpcf_name(&flat,&doc,0));CHECK(calls==before);
    CHECK(mpcf_request_names(&flat,NULL,&doc,completed,&serial));
    CHECK(mpc_batch.first==completed && mpc_batch.count==16-completed);flat_complete(&flat,&doc,serial);
    CHECK(!geography_reads && !geography_checks);
    MpCountryMember member={0};CHECK(mpcf_member(&flat,&doc,17,&member) && member.pointer==117 && member.fullref==17);
    member.pointer=999;CHECK(!mpcf_member(&flat,&doc,20,&member) && !member.pointer && !member.fullref);
    mpcf_clear(&flat);CHECK(!flat.loaded && !flat.source && !flat.name && !flat.count);
}
static void flat_rejections(void) {
    MapDocument doc={0};doc.layout.proof.model=77;MpCountryFlat flat={0};ULONG_PTR serial;
    /* Rejected outputs do not publish any caption, including the valid
     * prefix before a later invalid row. Foreign completion is not ours. */
    for(unsigned kind=0;kind<12;++kind) {
        flat_reset();CHECK(mpcf_open(&flat,&doc));CHECK(mpcf_request_names(&flat,NULL,&doc,17,&serial));
        CHECK(mpc_checked_read(&posted)==ACT_MAP_READ);pending=FALSE;
        if(kind==0) {
            CHECK(!mpcf_names_result(&flat,&doc,serial+1,ACT_MAP_READ) && flat.pending);
            CHECK(!flat.name[16].ready);CHECK(mpcf_names_result(&flat,&doc,serial,ACT_MAP_READ));
            mpcf_clear(&flat);continue;
        }
        if(kind==1)++mpc_batch.serial;
        if(kind==2)mpc_batch.mode=MPC_READ_COUNTRIES;
        if(kind==3)++mpc_batch.header.identity;
        if(kind==4)++mpc_batch.locale.version;
        if(kind==5)++mpc_batch.index[1];
        if(kind==6)mpc_batch.member[1].fullref+=0x1000000u;
        if(kind==7)mpc_batch.caption[1].name[0]=0;
        if(kind==8)for(unsigned i=0;i<MPCT_NAME_CAP;++i)mpc_batch.caption[1].name[i]=L'x';
        if(kind==9)++locale_version;
        if(kind==10)source.country[17].fullref+=0x1000000u;
        if(kind==11)mpc_batch.completed=mpc_batch.count+1;
        CHECK(!mpcf_names_result(&flat,&doc,serial,ACT_MAP_READ) && !flat.pending);
        for(unsigned i=0;i<flat.count;++i)CHECK(!flat.name[i].ready && !flat.name[i].text[0]);
        mpcf_clear(&flat);
    }
    flat_reset();CHECK(mpcf_open(&flat,&doc));CHECK(mpcf_request_names(&flat,NULL,&doc,17,&serial));
    pending=FALSE;CHECK(!mpcf_names_result(&flat,&doc,serial,ACT_STATE_REJECTED) && !flat.pending);
    CHECK(!flat.name[17].ready);mpcf_clear(&flat);
    /* A cached row cannot be read or selected after a native in-place
     * reorder, fullref generation change or locale change. Reopen clears
     * every cached name and uses the newly sampled source order verbatim. */
    for(unsigned kind=0;kind<3;++kind) {
        flat_reset();CHECK(mpcf_open(&flat,&doc));CHECK(mpcf_request_names(&flat,NULL,&doc,17,&serial));
        flat_complete(&flat,&doc,serial);CHECK(mpcf_name(&flat,&doc,17));
        if(kind==0) {MpCountryMember swap=source.country[16];source.country[16]=source.country[17];source.country[17]=swap;}
        if(kind==1)source.country[17].fullref+=0x1000000u;
        if(kind==2)++locale_version;
        CHECK(!mpcf_name(&flat,&doc,17));MpCountryMember member={0};
        CHECK(!mpcf_member(&flat,&doc,17,&member) && !member.pointer);
        CHECK(mpcf_open(&flat,&doc) && !flat.name[17].ready);
        CHECK(!memcmp(&flat.source->country[17],&source.country[17],sizeof(member)));
        mpcf_clear(&flat);
    }
    /* Failed explicit openings cannot leave the old name cache usable. */
    for(unsigned kind=0;kind<4;++kind) {
        flat_reset();CHECK(mpcf_open(&flat,&doc));
        if(kind==0)flat_source_ok=FALSE;
        if(kind==1)flat_locale_read_ok=FALSE;
        if(kind==2)header_ok=FALSE;
        if(kind==3)locale_ok=FALSE;
        CHECK(!mpcf_open(&flat,&doc) && !flat.loaded && !flat.source && !flat.name);
    }
    flat_reset();source.count=0;CHECK(mpcf_open(&flat,&doc) && flat.loaded && !flat.count && !calls);
    CHECK(!mpcf_position_current(&flat,&doc,0) && !mpcf_request_names(&flat,NULL,&doc,0,&serial));mpcf_clear(&flat);
}
int main(void) {
    checks=0;flat_lazy();flat_rejections();
    printf("map_country_flat_selftest: %u/%u PASS\n",checks,checks);return 0;
}
