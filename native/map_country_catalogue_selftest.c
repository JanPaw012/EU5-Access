/* Tests the actual bounded mailbox actor with explicit pure substitutes. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MPCT_NAME_CAP 256u
#define MP_COUNTRY_LIMIT 32u
#define MP_LIST 1u
enum {MPC_NAME_COUNTRY,MPC_NAME_CONTINENT,MPC_NAME_SUBCONTINENT,MPC_NAME_COUNT};
enum {ACT_STATE_REJECTED=2,ACT_FAULT=6,ACT_MAP_READ=12};
typedef struct NgLobbyProof {uintptr_t owner,model,handler,layer,root,context;struct{uintptr_t handler;}session;}NgLobbyProof;
typedef struct MapDocument {struct{NgLobbyProof proof;uintptr_t back,tab,list;}layout;struct{uintptr_t model;}vars;}MapDocument;
typedef struct MpCountrySourceHeader {uintptr_t identity;int count;}MpCountrySourceHeader;
typedef struct MpCountryMember {uintptr_t pointer;uint32_t fullref;}MpCountryMember;
typedef struct MpCountrySource {uintptr_t identity;int count;MpCountryMember country[32];BOOL loaded;}MpCountrySource;
typedef struct MpCountryGeography {uintptr_t continent,subcontinent,continent_vtable,subcontinent_vtable,database,array;int32_t location_count;BOOL known;}MpCountryGeography;
typedef struct MpCountryLocaleIdentity {uintptr_t table;unsigned version;}MpCountryLocaleIdentity;
typedef struct ActivationRequest {BOOL map_action,map_read_action;ULONG_PTR map_read_serial;unsigned map_kind,entry_id,map_read_mode;uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;WCHAR label[64];LONG generation;HWND window;DWORD thread;}ActivationRequest;
static ActivationRequest posted;
static MpCountrySource source;
static LONG pause_generation,navigation_paused,activation_disabled;
static BOOL pending,header_ok=TRUE,member_ok=TRUE,surface_ok=TRUE,focused=TRUE,names_ok=TRUE;
static BOOL geography_ok=TRUE,geography_current_ok=TRUE;
static BOOL geography_known=TRUE;
static BOOL locale_ok=TRUE,locale_hwnd_ok=TRUE,mutate_locale_after_name;
static BOOL invalidate_surface_after_name;
static unsigned locale_version=1;
static unsigned failed_name_kind=MPC_NAME_COUNT;
static unsigned geography_mode,geography_fail_index=UINT32_MAX;
static unsigned calls,calls_by_kind[MPC_NAME_COUNT],geography_reads,geography_checks,member_reads,checks;
static uintptr_t last_model[MPC_NAME_COUNT];
static DWORD ticks;
static DWORD fixture_tick(void){return ticks;}
static BOOL activation_modifiers(void){return FALSE;}
static BOOL activation_window_ready(HWND w,DWORD t){(void)w;(void)t;return focused;}
static BOOL ok_activation_pending(void){return pending;}
static BOOL mp_read_surface_ready(const MapDocument *doc,unsigned k){(void)doc;return surface_ok && k==MP_LIST;}
static BOOL mp_request_matches(const ActivationRequest *r,const MapDocument *doc){return r->map_model==doc->layout.proof.model;}
static BOOL mp_country_source_header_read(const MapDocument *d,MpCountrySourceHeader *h){(void)d;if(!header_ok)return FALSE;memcpy(h,&source,sizeof(*h));return TRUE;}
static BOOL mp_country_source_header_current(const MapDocument *d,const MpCountrySource *s){(void)d;return header_ok && s->loaded;}
static BOOL mp_country_member_read(const MpCountrySourceHeader *h,unsigned i,MpCountryMember *out){(void)h;++member_reads;if(!member_ok || i>=(unsigned)source.count)return FALSE;*out=source.country[i];return TRUE;}
static BOOL mp_country_geography_read(const MpCountryMember *m,MpCountryGeography *g){
    ++geography_reads;ZeroMemory(g,sizeof(*g));g->known=geography_known;
    if(g->known) {
        g->continent=10;g->subcontinent=11;g->continent_vtable=200;g->subcontinent_vtable=201;
        g->database=500;g->array=501;g->location_count=100;
        if(geography_mode==1 && (m->fullref&1u)) g->subcontinent=12;
        if(geography_mode==2 && (m->fullref&1u)) {g->continent=20;g->subcontinent=21;}
        if(geography_mode==3 && m->fullref) {g->database=600;g->array=601;}
        if(geography_mode==4 && m->fullref) {g->continent_vtable=202;g->subcontinent_vtable=203;}
    }
    return geography_ok;
}
static BOOL mp_country_geography_current(const MpCountryMember *m,const MpCountryGeography *g){(void)g;++geography_checks;return geography_current_ok && m->fullref!=geography_fail_index;}
static BOOL mpc_locale_current(const MpCountryLocaleIdentity *s){return locale_ok && s && s->table==88 && s->version==locale_version;}
static BOOL mpc_locale_hwnd_current(const MpCountryLocaleIdentity *s){return locale_hwnd_ok && mpc_locale_current(s);}
static BOOL mp_country_name_hwnd(unsigned k,uintptr_t m,WCHAR out[256]){
    ++calls;++calls_by_kind[k];last_model[k]=m;ticks+=2;
    if(mutate_locale_after_name)++locale_version;
    if(invalidate_surface_after_name)surface_ok=FALSE;
    if(!names_ok || k==failed_name_kind) {out[0]=0;return FALSE;}
    swprintf(out,256,L"Nazwa %u model %llu",k,(unsigned long long)m);return TRUE;
}
static BOOL post_activation(HMODULE self,const ActivationRequest *r,DWORD tick){(void)self;(void)tick;posted=*r;posted.generation=pause_generation;pending=TRUE;return TRUE;}
#define GetTickCount fixture_tick
#include "map_country_catalogue.inc"
#undef GetTickCount
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);exit(1);}}while(0)
static void reset(void){
    ZeroMemory(&source,sizeof(source));source.identity=9;source.count=20;source.loaded=TRUE;
    for(unsigned i=0;i<20;++i){source.country[i].pointer=100+i;source.country[i].fullref=i;}
    pending=FALSE;header_ok=member_ok=surface_ok=focused=names_ok=geography_ok=geography_current_ok=geography_known=TRUE;
    failed_name_kind=MPC_NAME_COUNT;geography_fail_index=UINT32_MAX;geography_mode=0;
    pause_generation=navigation_paused=activation_disabled=0;ticks=calls=geography_reads=geography_checks=member_reads=0;
    locale_ok=locale_hwnd_ok=TRUE;mutate_locale_after_name=invalidate_surface_after_name=FALSE;locale_version=1;
    ZeroMemory(calls_by_kind,sizeof(calls_by_kind));ZeroMemory(last_model,sizeof(last_model));
}
static void indexed_fixtures(void){
    MapDocument doc={0};doc.layout.proof.model=77;ULONG_PTR serial=0;
    unsigned indices[3]={0,3,6};MpCountryGeography expected[3];MpCountryLocaleIdentity locale={88,1};
    for(unsigned mode=MPC_READ_GROUPS;mode<=MPC_READ_COUNTRIES;++mode){
        reset();geography_mode=1;
        for(unsigned i=0;i<3;++i)CHECK(mp_country_geography_read(&source.country[indices[i]],&expected[i]));
        CHECK(request_mpc_read_indices(NULL,&doc,&source,mode,indices,expected,3,&locale,&serial));
        CHECK(mpc_batch.mode==mode && posted.map_read_mode==mode && mpc_batch.first==0 && mpc_batch.count==3);
        /* Caller arrays and stamp are never held as pointers by the actor. */
        unsigned saved_index=indices[1];uintptr_t saved_sub=expected[1].subcontinent;
        indices[1]=19;expected[1].subcontinent=999;locale.version=99;
        CHECK(mpc_batch.index[1]==saved_index && mpc_batch.expected_geography[1].subcontinent==saved_sub && mpc_batch.locale.version==1);
        geography_reads=0;CHECK(mpc_checked_read(&posted)==ACT_MAP_READ && mpc_batch.ready && mpc_batch.completed==3);
        CHECK(geography_reads==3 && geography_checks==3 && member_reads==6);
        if(mode==MPC_READ_GROUPS){
            CHECK(!calls_by_kind[MPC_NAME_COUNTRY] && calls_by_kind[MPC_NAME_CONTINENT]==1 && calls_by_kind[MPC_NAME_SUBCONTINENT]==2);
            CHECK(!mpc_batch.caption[0].name[0] && mpc_batch.caption[0].continent_name[0]);
        }else{
            CHECK(calls_by_kind[MPC_NAME_COUNTRY]==3 && !calls_by_kind[MPC_NAME_CONTINENT] && !calls_by_kind[MPC_NAME_SUBCONTINENT]);
            CHECK(mpc_batch.caption[0].name[0] && !mpc_batch.caption[0].continent_name[0] && last_model[MPC_NAME_COUNTRY]==106);
        }
        indices[1]=saved_index;expected[1].subcontinent=saved_sub;locale.version=1;
    }
    for(unsigned kind=0;kind<7;++kind){
        reset();for(unsigned i=0;i<3;++i)CHECK(mp_country_geography_read(&source.country[indices[i]],&expected[i]));
        CHECK(request_mpc_read_indices(NULL,&doc,&source,MPC_READ_COUNTRIES,indices,expected,3,&locale,&serial));
        if(kind==0)posted.map_read_mode=MPC_READ_GROUPS;
        if(kind==1)mpc_batch.index[0]=20;
        if(kind==2)++mpc_batch.expected_geography[0].subcontinent;
        if(kind==3)++locale_version;
        if(kind==4)locale_hwnd_ok=FALSE;
        if(kind==5)mutate_locale_after_name=TRUE;
        if(kind==6)source.country[0].fullref+=0x1000000u;
        CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && !mpc_batch.ready && !mpc_batch.completed);
        CHECK(calls==(kind==5?1u:0u));
        CHECK(mpc_batch.stage==(kind==0?MPC_READ_STAGE_MODE:kind==1?MPC_READ_STAGE_INDEX:
            kind==2?MPC_READ_STAGE_EXPECTED_GEOGRAPHY:kind==5?MPC_READ_STAGE_FINAL_LOCALE:
            kind==6?MPC_READ_STAGE_MEMBER:MPC_READ_STAGE_LOCALE));
    }
    reset();for(unsigned i=0;i<3;++i)CHECK(mp_country_geography_read(&source.country[indices[i]],&expected[i]));
    CHECK(!request_mpc_read_indices(NULL,&doc,&source,MPC_READ_FULL,indices,expected,3,&locale,&serial));
    CHECK(!request_mpc_read_indices(NULL,&doc,&source,MPC_READ_GROUPS,indices,expected,0,&locale,&serial));
    CHECK(!request_mpc_read_indices(NULL,&doc,&source,MPC_READ_GROUPS,indices,expected,17,&locale,&serial));
    indices[1]=indices[0];CHECK(!request_mpc_read_indices(NULL,&doc,&source,MPC_READ_GROUPS,indices,expected,3,&locale,&serial));
    indices[1]=20;CHECK(!request_mpc_read_indices(NULL,&doc,&source,MPC_READ_GROUPS,indices,expected,3,&locale,&serial));
    indices[1]=3;locale_ok=FALSE;CHECK(!request_mpc_read_indices(NULL,&doc,&source,MPC_READ_GROUPS,indices,expected,3,&locale,&serial));
    CHECK(!pending && !calls);
}
static void flat_fixtures(void) {
    MapDocument doc={0};doc.layout.proof.model=77;ULONG_PTR serial=0;
    MpCountryLocaleIdentity locale={88,1};
    reset();geography_ok=geography_current_ok=FALSE;
    CHECK(request_mpc_read_flat(NULL,&doc,&source,16,4,&locale,&serial));
    CHECK(posted.map_read_mode==MPC_READ_FLAT && mpc_batch.mode==MPC_READ_FLAT && mpc_batch.first==16);
    CHECK(mpc_checked_read(&posted)==ACT_MAP_READ && mpc_batch.ready && mpc_batch.completed==4);
    CHECK(calls==4 && calls_by_kind[MPC_NAME_COUNTRY]==4 && !geography_reads && !geography_checks && member_reads==8);
    CHECK(!calls_by_kind[MPC_NAME_CONTINENT] && !calls_by_kind[MPC_NAME_SUBCONTINENT]);
    CHECK(!mpc_batch.caption[0].geography.known && !mpc_batch.caption[0].continent_name[0] &&
        !mpc_batch.caption[0].subcontinent_name[0] && !mpc_batch.expected_geography[0].known);
    for(unsigned kind=0;kind<12;++kind) {
        reset();CHECK(request_mpc_read_flat(NULL,&doc,&source,16,4,&locale,&serial));
        if(kind==0)++posted.map_read_serial;
        if(kind==1)posted.map_read_mode=MPC_READ_COUNTRIES;
        if(kind==2)source.country[16].fullref+=0x1000000u;
        if(kind==3)header_ok=FALSE;
        if(kind==4)++locale_version;
        if(kind==5)locale_hwnd_ok=FALSE;
        if(kind==6)mutate_locale_after_name=TRUE;
        if(kind==7)focused=FALSE;
        if(kind==8)++pause_generation;
        if(kind==9)navigation_paused=1;
        if(kind==10)names_ok=FALSE;
        if(kind==11){names_ok=FALSE;activation_disabled=1;}
        CHECK(mpc_checked_read(&posted)==(kind==11?ACT_FAULT:ACT_STATE_REJECTED));
        CHECK(!mpc_batch.ready && !mpc_batch.completed && !geography_reads && !geography_checks);
        CHECK(calls==(kind==6 || kind>=10?1u:0u));
    }
    reset();
    CHECK(!request_mpc_read_flat(NULL,&doc,&source,0,0,&locale,&serial) && !serial);
    CHECK(!request_mpc_read_flat(NULL,&doc,&source,0,17,&locale,&serial));
    CHECK(!request_mpc_read_flat(NULL,&doc,&source,15,2,&locale,&serial));
    CHECK(!request_mpc_read_flat(NULL,&doc,&source,19,2,&locale,&serial));
    CHECK(!request_mpc_read_flat(NULL,&doc,&source,20,1,&locale,&serial));
    CHECK(!request_mpc_read_flat(NULL,&doc,&source,0,1,NULL,&serial));
    source.count=-1;CHECK(!request_mpc_read_flat(NULL,&doc,&source,0,1,&locale,&serial));
    source.count=33;CHECK(!request_mpc_read_flat(NULL,&doc,&source,0,1,&locale,&serial));
    CHECK(!pending && !calls);
}
int main(void){
    reset();MapDocument doc={0};doc.layout.proof.model=77;ULONG_PTR serial=0;
    CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));CHECK(mpc_batch.count==16 && serial==mpc_batch.serial && pending);
    CHECK(mpc_batch.stage==MPC_READ_STAGE_NONE && mpc_batch.name_kind==MPC_NAME_COUNT);
    CHECK(!request_mpc_read(NULL,&doc,&source,0,&serial));CHECK(mpc_checked_read(&posted)==ACT_MAP_READ && mpc_batch.ready);
    CHECK(mpc_batch.completed>1 && mpc_batch.completed<16 && calls==mpc_batch.completed+2);
    CHECK(calls_by_kind[MPC_NAME_COUNTRY]==mpc_batch.completed && calls_by_kind[MPC_NAME_CONTINENT]==1 && calls_by_kind[MPC_NAME_SUBCONTINENT]==1);
    CHECK(geography_reads==mpc_batch.completed && geography_checks==mpc_batch.completed && member_reads==2*mpc_batch.completed);
    CHECK(last_model[MPC_NAME_COUNTRY]==source.country[mpc_batch.completed-1].pointer && last_model[MPC_NAME_CONTINENT]==10 && last_model[MPC_NAME_SUBCONTINENT]==11);
    CHECK(!wcscmp(mpc_batch.caption[0].continent_name,mpc_batch.caption[mpc_batch.completed-1].continent_name) &&
          !wcscmp(mpc_batch.caption[0].subcontinent_name,mpc_batch.caption[mpc_batch.completed-1].subcontinent_name));
    CHECK(mpc_batch.stage==MPC_READ_STAGE_COMPLETE && mpc_batch.name_kind==MPC_NAME_COUNTRY);
    /* Nowy serial zeruje caption: identyczny region z poprzedniej partii
     * wymaga nowego native formattera, mimo niezmienionego źródła. */
    ULONG_PTR previous_serial=serial;unsigned previous_country_calls=calls_by_kind[MPC_NAME_COUNTRY];
    pending=FALSE;CHECK(request_mpc_read(NULL,&doc,&source,16,&serial));
    CHECK(serial!=previous_serial && !mpc_batch.completed && !mpc_batch.caption[0].continent_name[0]);
    CHECK(mpc_checked_read(&posted)==ACT_MAP_READ && mpc_batch.completed==4);
    CHECK(calls_by_kind[MPC_NAME_CONTINENT]==2 && calls_by_kind[MPC_NAME_SUBCONTINENT]==2 &&
          calls_by_kind[MPC_NAME_COUNTRY]==previous_country_calls+4);
    reset();geography_mode=1;CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));CHECK(mpc_checked_read(&posted)==ACT_MAP_READ);
    CHECK(calls_by_kind[MPC_NAME_CONTINENT]==1 && calls_by_kind[MPC_NAME_SUBCONTINENT]==2 && calls==mpc_batch.completed+3);
    CHECK(!wcscmp(mpc_batch.caption[0].continent_name,mpc_batch.caption[1].continent_name) &&
          wcscmp(mpc_batch.caption[0].subcontinent_name,mpc_batch.caption[1].subcontinent_name) &&
          !wcscmp(mpc_batch.caption[0].subcontinent_name,mpc_batch.caption[2].subcontinent_name));
    reset();geography_mode=2;CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));CHECK(mpc_checked_read(&posted)==ACT_MAP_READ);
    CHECK(calls_by_kind[MPC_NAME_CONTINENT]==2 && calls_by_kind[MPC_NAME_SUBCONTINENT]==2 && calls==mpc_batch.completed+4);
    CHECK(wcscmp(mpc_batch.caption[0].continent_name,mpc_batch.caption[1].continent_name) &&
          wcscmp(mpc_batch.caption[0].subcontinent_name,mpc_batch.caption[1].subcontinent_name) &&
          !wcscmp(mpc_batch.caption[0].continent_name,mpc_batch.caption[2].continent_name));
    /* Same pointers nie wystarczają po zmianie świata albo exactVT. */
    for(unsigned mode=3;mode<=4;++mode) {
        reset();geography_mode=mode;CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));
        CHECK(mpc_checked_read(&posted)==ACT_MAP_READ);
        CHECK(calls_by_kind[MPC_NAME_CONTINENT]==2 && calls_by_kind[MPC_NAME_SUBCONTINENT]==2 && calls==mpc_batch.completed+4);
    }
    reset();geography_known=FALSE;CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));CHECK(mpc_checked_read(&posted)==ACT_MAP_READ);
    CHECK(calls_by_kind[MPC_NAME_COUNTRY]==mpc_batch.completed && !calls_by_kind[MPC_NAME_CONTINENT] && !calls_by_kind[MPC_NAME_SUBCONTINENT]);
    CHECK(!mpc_batch.caption[0].continent_name[0] && !mpc_batch.caption[0].subcontinent_name[0]);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,16,&serial));CHECK(mpc_batch.count==4 && mpc_batch.first==16);
    /* Request holds value copies: changing/freeing caller storage cannot
     * mutate the mailbox input. Current source checks still reject changes. */
    uintptr_t before=mpc_batch.member[0].pointer;source.country[16].pointer=999;
    CHECK(mpc_batch.member[0].pointer==before);CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && !calls && !mpc_batch.ready);
    CHECK(mpc_batch.stage==MPC_READ_STAGE_MEMBER && mpc_batch.first==16 && !mpc_batch.completed && mpc_batch.name_kind==MPC_NAME_COUNT);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));++posted.map_read_serial;CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && !calls);
    CHECK(mpc_batch.stage==MPC_READ_STAGE_SERIAL && mpc_batch.name_kind==MPC_NAME_COUNT);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));focused=FALSE;CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && !calls);
    CHECK(mpc_batch.stage==MPC_READ_STAGE_WINDOW);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));++pause_generation;CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && !calls);
    CHECK(mpc_batch.stage==MPC_READ_STAGE_GENERATION);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));names_ok=FALSE;CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && !mpc_batch.ready && !mpc_batch.completed);
    CHECK(mpc_batch.stage==MPC_READ_STAGE_COUNTRY_NAME && mpc_batch.name_kind==MPC_NAME_COUNTRY && calls==1);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));surface_ok=FALSE;
    CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && mpc_batch.stage==MPC_READ_STAGE_SURFACE && !calls);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));header_ok=FALSE;
    CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && mpc_batch.stage==MPC_READ_STAGE_HEADER && !calls);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));geography_ok=FALSE;
    CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && mpc_batch.stage==MPC_READ_STAGE_GEOGRAPHY && !calls && mpc_batch.name_kind==MPC_NAME_COUNT);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));failed_name_kind=MPC_NAME_CONTINENT;
    CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && mpc_batch.stage==MPC_READ_STAGE_CONTINENT_NAME && mpc_batch.name_kind==MPC_NAME_CONTINENT && calls==2 && !mpc_batch.completed);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));failed_name_kind=MPC_NAME_SUBCONTINENT;
    CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && mpc_batch.stage==MPC_READ_STAGE_SUBCONTINENT_NAME && mpc_batch.name_kind==MPC_NAME_SUBCONTINENT && calls==3 && !mpc_batch.completed);
    /* Nieukończony caption nie może dać hitu przy kolejnym wejściu tego
     * samego mailboxa. Liczniki obu getterów muszą wzrosnąć ponownie. */
    failed_name_kind=MPC_NAME_COUNT;
    CHECK(mpc_checked_read(&posted)==ACT_MAP_READ && mpc_batch.completed>1);
    CHECK(calls_by_kind[MPC_NAME_CONTINENT]==2 && calls_by_kind[MPC_NAME_SUBCONTINENT]==2);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));geography_fail_index=1;
    CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && mpc_batch.stage==MPC_READ_STAGE_GEOGRAPHY_CURRENT && mpc_batch.completed==1 && !mpc_batch.ready);
    CHECK(calls_by_kind[MPC_NAME_COUNTRY]==2 && calls_by_kind[MPC_NAME_CONTINENT]==1 && calls_by_kind[MPC_NAME_SUBCONTINENT]==1);
    CHECK(geography_reads==2 && geography_checks==2 && !wcscmp(mpc_batch.caption[0].continent_name,mpc_batch.caption[1].continent_name));
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));geography_current_ok=FALSE;
    CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && mpc_batch.stage==MPC_READ_STAGE_GEOGRAPHY_CURRENT && calls==3 && !mpc_batch.completed);
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));
    CHECK(mpc_checked_read(NULL)==ACT_STATE_REJECTED && mpc_batch.stage==MPC_READ_STAGE_REQUEST && !calls);
    reset();header_ok=FALSE;CHECK(!request_mpc_read(NULL,&doc,&source,0,&serial));
    reset();surface_ok=FALSE;CHECK(!request_mpc_read(NULL,&doc,&source,0,&serial));
    reset();CHECK(!request_mpc_read(NULL,&doc,&source,20,&serial));CHECK(!request_mpc_read(NULL,&doc,&source,0,NULL));
    reset();CHECK(request_mpc_read(NULL,&doc,&source,0,&serial));mpc_batch.ready=TRUE;
    CHECK(mpc_checked_read(NULL)==ACT_STATE_REJECTED && !mpc_batch.ready && !calls && mpc_batch.stage==MPC_READ_STAGE_REQUEST);
    reset();MpCountryLocaleIdentity final_locale={88,1};
    CHECK(request_mpc_read_flat(NULL,&doc,&source,16u,4u,&final_locale,&serial));
    invalidate_surface_after_name=TRUE;mpc_batch.ready=TRUE;
    CHECK(mpc_checked_read(&posted)==ACT_STATE_REJECTED && !mpc_batch.ready && calls==4u && mpc_batch.completed==4u);
    CHECK(mpc_batch.stage==MPC_READ_STAGE_FINAL_SURFACE && !geography_reads && !geography_checks);
    indexed_fixtures();flat_fixtures();
    printf("MAP_COUNTRY_CATALOGUE checks=%u PASS; native substitutes only\n",checks);return 0;
}
