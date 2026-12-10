/* Production actor + bounded memory fixture; native predicates/selection are
 * explicit substitutes. No EU5, physical input, server, campaign or NVDA. */
#define WIN32_LEAN_AND_MEAN
#define EU5ACCESS_MAP_COUNTRY_SELECT_SELFTEST
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MP_LIST 1u
#define MP_BACK 0u
#define MP_COUNTRY_LIMIT 2u
enum {ACT_STATE_REJECTED=2,ACT_EXPIRED=4,ACT_FAULT=6,ACT_DISABLED=9,ACT_MAP_SELECTED=13,ACT_MAP_SELECTION_UNCONFIRMED=14};
typedef struct MpCountryMember {uintptr_t pointer,vtable,secondary;uint32_t fullref;} MpCountryMember;
typedef struct NgSessionIdentity {uintptr_t handler;uint32_t phase;} NgSessionIdentity;
typedef struct NgLobbyProof {NgSessionIdentity session;uintptr_t owner,model,layer,root,context;} NgLobbyProof;
typedef struct MapDocument {struct {NgLobbyProof proof;uintptr_t back,tab,list;}layout;struct{uintptr_t model;}vars;BOOL loaded,list_known,list_visible;} MapDocument;
typedef struct MpCountrySourceHeader {uintptr_t identity;int count;} MpCountrySourceHeader;
typedef struct MpCountrySource {uintptr_t identity;int count;MpCountryMember country[2];BOOL loaded;} MpCountrySource;
typedef struct MpListPopupPin {MpCountrySourceHeader header;MpCountryMember member;uintptr_t context,special,window,origin,definition,window_data,candidate_array;} MpListPopupPin;
typedef struct ActivationRequest {BOOL map_action,map_select_action,map_read_action,menu_action,map_overview_read,map_content_category_action,map_panel_action,map_start_action,map_rules_action,map_rules_control;ULONG_PTR map_read_serial,token;unsigned map_kind,entry_id;uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;WCHAR label[64];LONG generation;HWND window;DWORD thread,sent;} ActivationRequest;
static const uintptr_t fixture_base=0x140000000ULL;
static unsigned char country[0x3230],popup_country[0x3230],locations[0x110],storage[0x21E08],database[0x40],slots[32],world[0x20C0],world_child[0x46],model[0x74];
static uintptr_t location_global,database_global,world_global,fallback_global;
static MpCountrySource source;
static MapDocument document;
static ActivationRequest posted;
static LONG navigation_paused,pause_generation,activation_disabled;
static BOOL pending,focused,modifiers,surface,header,member_current,native_valid,native_playable,ack,ack_provider,ack_session,fault;
static BOOL row_popup,foreign_popup,pin_ok,prepare_surface_ok,worker_ready,hwnd_ready,actor_executing;
static BOOL clear_hides,clear_reappears,clear_fault,predicate_fault,refresh_key_during_pin;
static unsigned checks,valid_calls,predicate_calls,select_calls,posts;
static unsigned clear_calls,pin_calls,pin_after_clear,worker_checks,hwnd_checks,clear_mutation,clear_fault_marks;
static DWORD pin_cost,clear_cost,predicate_cost,hwnd_guard_cost;
static MpListPopupPin popup_pin;
static DWORD last_input_tick,ticks;
static void putp(void *p,uintptr_t v){memcpy(p,&v,8);}
static void put32(void *p,uint32_t v){memcpy(p,&v,4);}
static HMODULE fixture_module(const WCHAR *unused){(void)unused;return(HMODULE)fixture_base;}
#define GetModuleHandleW fixture_module
#define GetTickCount() ticks
static BOOL ld_pointer(uintptr_t p){return p>=0x10000u && p<UINTPTR_MAX-0x10000u;}
static BOOL ok_game_code(uintptr_t p){return p>=fixture_base && p<fixture_base+0x6000000u;}
static BOOL range_copy(uintptr_t at,void *out,SIZE_T size,void *buffer,SIZE_T bytes){
    uintptr_t start=(uintptr_t)buffer;
    if(at<start || size>bytes || at-start>bytes-size)return FALSE;
    memcpy(out,(void*)at,size);return TRUE;
}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size){
    if(size==8){uintptr_t value=0;
        if(at==fixture_base+0x7601780u)value=location_global;
        else if(at==fixture_base+0x83B3E58u)value=database_global;
        else if(at==fixture_base+0x83572E0u)value=world_global;
        else if(at==fixture_base+0x8354508u)value=fallback_global;
        else if(at==fixture_base+0x65E5DD0u+0x10u)value=fixture_base+0x3828EC0u;
        else if(at==fixture_base+0x65E7AA8u+8u)value=fixture_base+0x6B3090u;
        else if(at==fixture_base+0x65FBB28u+8u)value=fixture_base+0x38AA340u;
        else goto regions;
        memcpy(out,&value,8);return TRUE;
    }
regions:
    return range_copy(at,out,size,country,sizeof(country)) || range_copy(at,out,size,locations,sizeof(locations)) ||
        range_copy(at,out,size,storage,sizeof(storage)) || range_copy(at,out,size,database,sizeof(database)) ||
        range_copy(at,out,size,slots,sizeof(slots)) || range_copy(at,out,size,world,sizeof(world)) ||
        range_copy(at,out,size,world_child,sizeof(world_child)) || range_copy(at,out,size,model,sizeof(model)) ||
        range_copy(at,out,size,popup_country,sizeof(popup_country));
}
static BOOL activation_modifiers(void){return modifiers;}
static BOOL activation_window_ready(HWND w,DWORD t){return focused && w==(HWND)1 && t==GetCurrentThreadId();}
static unsigned activation_freshness_reason(const ActivationRequest *r){
    return !r || !activation_window_ready(r->window,r->thread) || activation_modifiers() || navigation_paused ||
        activation_disabled || r->generation!=pause_generation || ticks-r->sent>=500u?1u:0u;
}
static BOOL mp_country_name_thread_ready(LONG generation){return focused && !navigation_paused && !activation_disabled && generation==pause_generation;}
static BOOL ok_activation_pending(void){return pending;}
static BOOL mp_surface_ready(const MapDocument *d,unsigned kind){return surface && !row_popup && !foreign_popup && kind==MP_LIST && !memcmp(d,&document,sizeof(*d));}
/* Explicit substitutes for separately tested full physical popup and
 * Core ownership guards. No claim of a native Clear or transport run. */
static BOOL mp_select_prepare_surface_ready(const MapDocument *d){return surface && prepare_surface_ok && row_popup && !foreign_popup && !memcmp(d,&document,sizeof(*d));}
static BOOL mp_list_popup_pin(const MapDocument *d,MpListPopupPin *out){
    ++pin_calls;if(clear_calls)++pin_after_clear;ticks+=pin_cost;ZeroMemory(out,sizeof(*out));
    if(refresh_key_during_pin)last_input_tick=ticks;
    if(!pin_ok || !row_popup || foreign_popup || memcmp(d,&document,sizeof(*d)))return FALSE;*out=popup_pin;return TRUE;
}
static BOOL tta_select_clear_worker_ready(uintptr_t context,LONG gen){
    ++worker_checks;return worker_ready && context==document.layout.proof.context && focused && !navigation_paused && gen==pause_generation;
}
static BOOL tta_select_clear_hwnd_ready(const ActivationRequest *r){
    ++hwnd_checks;ticks+=hwnd_guard_cost;return hwnd_ready && actor_executing && r->token==posted.token && r->map_read_serial==posted.map_read_serial &&
        r->map_context==document.layout.proof.context && !activation_freshness_reason(r);
}
static void tta_select_clear_faulted(void){++clear_fault_marks;worker_ready=hwnd_ready=FALSE;}
static BOOL mp_request_matches(const ActivationRequest *r,const MapDocument *d){return r->map_model==d->layout.proof.model && r->map_game_lobby==d->vars.model && (r->map_kind==MP_LIST || r->map_kind==MP_BACK);}
static BOOL mpc_header_matches(const MapDocument *d,const MpCountrySourceHeader *h){return header && !memcmp(d,&document,sizeof(*d)) && !memcmp(h,&source,sizeof(*h));}
static BOOL mpc_member_matches(const MpCountrySourceHeader *h,unsigned i,const MpCountryMember *m){return member_current && h->count==source.count && i<(unsigned)source.count && !memcmp(m,&source.country[i],sizeof(*m));}
static BOOL mp_country_member_current(const MapDocument *d,const MpCountrySource *s,unsigned i){return header && member_current && !memcmp(d,&document,sizeof(*d)) && s==&source && i<(unsigned)s->count;}
static BOOL ng_session_identity(NgSessionIdentity *out){*out=document.layout.proof.session;if(!ack_session)++out->phase;return TRUE;}
static BOOL post_activation(HMODULE self,const ActivationRequest *r,DWORD tick){
    (void)self;if(!focused || modifiers || navigation_paused || activation_disabled || ticks-tick>=300u)return FALSE;
    posted=*r;posted.generation=pause_generation;posted.window=(HWND)1;posted.thread=GetCurrentThreadId();
    posted.sent=ticks;posted.token=posts+1u;pending=TRUE;++posts;return TRUE;
}
static unsigned char mpcs_fixture_predicate(uintptr_t fn,uintptr_t p){
    if(fn==fixture_base+0x6B3090u){if(p!=(uintptr_t)country+8u)abort();++valid_calls;return(unsigned char)native_valid;}
    if(fn!=fixture_base+0x3855430u || p!=(uintptr_t)country)abort();
    ++predicate_calls;if(predicate_fault)RaiseException(0xE1234569u,0,0,NULL);
    ticks+=predicate_cost;return(unsigned char)native_playable;
}
static void mpcs_fixture_clear(uintptr_t context){
    if(context!=document.layout.proof.context)abort();++clear_calls;
    if(clear_fault)RaiseException(0xE1234568u,0,0,NULL);
    if(clear_hides){row_popup=FALSE;ZeroMemory(&popup_pin,sizeof(popup_pin));}
    if(clear_reappears)row_popup=TRUE;ticks+=clear_cost;
    if(clear_mutation==1u)focused=FALSE;if(clear_mutation==2u)navigation_paused=1;
    if(clear_mutation==3u)++pause_generation;if(clear_mutation==4u)header=FALSE;
    if(clear_mutation==5u)member_current=FALSE;if(clear_mutation==6u)put32(model+0x70u,0u);
}
static void mpcs_fixture_select(uintptr_t fn,uintptr_t p){
    if(fn!=fixture_base+0x724AF0u || p!=(uintptr_t)country)abort();++select_calls;
    if(fault)RaiseException(0xE1234567u,0,0,NULL);
    world_child[0x45]|=6u;
    if(ack){putp(model+0x68u,ack_provider?(uintptr_t)storage+0x21DF8u:0);put32(model+0x70u,source.country[0].fullref);}
}
#include "map_country_select.inc"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line%d %s\n",__LINE__,#x);exit(1);}}while(0)
static void reset(void){
    ZeroMemory(country,sizeof(country));ZeroMemory(popup_country,sizeof(popup_country));ZeroMemory(locations,sizeof(locations));ZeroMemory(storage,sizeof(storage));
    ZeroMemory(database,sizeof(database));ZeroMemory(slots,sizeof(slots));ZeroMemory(world,sizeof(world));
    ZeroMemory(world_child,sizeof(world_child));ZeroMemory(model,sizeof(model));ZeroMemory(&source,sizeof(source));
    ZeroMemory(&document,sizeof(document));ZeroMemory(&posted,sizeof(posted));ZeroMemory(&mpc_select_job,sizeof(mpc_select_job));
    location_global=(uintptr_t)locations;database_global=(uintptr_t)database;world_global=(uintptr_t)world;fallback_global=0;
    putp(country,fixture_base+0x65E5DD0u);putp(country+8u,fixture_base+0x65E7AA8u);put32(country+0x10u,0x01000000u);
    put32(country+0x3228u,2u);putp(locations+0x108u,(uintptr_t)storage);
    putp(storage+0x21DF8u,fixture_base+0x65FBB28u); /* provider+8 is not a backing DB */
    putp(database,fixture_base+0x65E5DF8u);putp(database+0x30u,(uintptr_t)slots);put32(database+0x3Cu,2u);
    putp(slots+8u,(uintptr_t)country);putp(world,fixture_base+0x640ED08u);putp(world+0x20B8u,(uintptr_t)world_child);
    put32(model+0x70u,UINT32_MAX);
    source.identity=9;source.count=1;source.loaded=TRUE;
    source.country[0].pointer=(uintptr_t)country;source.country[0].vtable=fixture_base+0x65E5DD0u;
    source.country[0].secondary=fixture_base+0x65E7AA8u;source.country[0].fullref=0x01000000u;
    document.layout.proof.model=(uintptr_t)model;document.layout.proof.owner=77;document.layout.proof.session.handler=88;
    document.layout.proof.context=0x400000u;
    document.layout.proof.session.phase=1;document.vars.model=99;document.loaded=document.list_known=document.list_visible=TRUE;
    focused=surface=header=member_current=native_valid=native_playable=ack=ack_provider=ack_session=TRUE;
    pending=modifiers=fault=FALSE;navigation_paused=pause_generation=activation_disabled=0;
    row_popup=foreign_popup=actor_executing=clear_reappears=clear_fault=predicate_fault=refresh_key_during_pin=FALSE;
    pin_ok=prepare_surface_ok=worker_ready=hwnd_ready=clear_hides=TRUE;
    clear_calls=pin_calls=pin_after_clear=worker_checks=hwnd_checks=clear_mutation=clear_fault_marks=0u;
    pin_cost=clear_cost=predicate_cost=hwnd_guard_cost=0u;ZeroMemory(&popup_pin,sizeof(popup_pin));
    valid_calls=predicate_calls=select_calls=posts=0;ticks=last_input_tick=10000u;
}
static ULONG_PTR request(void){ULONG_PTR serial=0;CHECK(request_mpc_select(NULL,&document,&source,0,&serial));CHECK(serial && serial==mpc_select_job.serial && posts==1);return serial;}
static void setup_popup(void){
    row_popup=TRUE;source.count=2;
    putp(popup_country,fixture_base+0x65E5DD0u);putp(popup_country+8u,fixture_base+0x65E7AA8u);put32(popup_country+0x10u,0x01000001u);
    source.country[1]=(MpCountryMember){.pointer=(uintptr_t)popup_country,.vtable=fixture_base+0x65E5DD0u,.secondary=fixture_base+0x65E7AA8u,.fullref=0x01000001u};
    putp(slots+24u,(uintptr_t)popup_country);
    ZeroMemory(&popup_pin,sizeof(popup_pin));memcpy(&popup_pin.header,&source,sizeof(popup_pin.header));popup_pin.member=source.country[1];
    popup_pin.context=document.layout.proof.context;popup_pin.special=0x410000u;popup_pin.window=0x420000u;
    popup_pin.origin=0x430000u;popup_pin.definition=0x440000u;popup_pin.window_data=0x450000u;popup_pin.candidate_array=0x460000u;
}
static int run_posted(void){actor_executing=TRUE;int result=mpc_checked_select(&posted);actor_executing=FALSE;return result;}
static void test_popup_clear(void){
    reset();setup_popup();ULONG_PTR serial=request();
    CHECK(mpc_select_job.clear_prepared && mpc_select_job.clear_worker_ready && mpc_select_job.popup_index==1u && mpc_select_job.index==0u);
    CHECK(!mpcs_request_current(&posted) && !clear_calls && !select_calls);
    CHECK(run_posted()==ACT_MAP_SELECTED && clear_calls==1u && select_calls==1u && valid_calls==1u && predicate_calls==1u);
    CHECK(mpc_select_job.execution_started && mpc_select_job.clear_attempted && mpc_select_job.dispatched && mpc_select_job.confirmed);
    CHECK(!pin_after_clear && hwnd_checks==2u && !clear_fault_marks && mpc_select_result_current(&document,serial));
    CHECK(run_posted()==ACT_STATE_REJECTED && clear_calls==1u && select_calls==1u); /* No direct-call replay. */
    reset();setup_popup();serial=request();row_popup=FALSE;
    CHECK(run_posted()==ACT_MAP_SELECTED && !clear_calls && select_calls==1u && !mpc_select_job.clear_attempted && !hwnd_checks);
    /* No native action can be admitted by only a physical row. Its complete
     * member must occur uniquely in the logical cached source. */
    for(unsigned bad=0;bad<10u;++bad){
        reset();setup_popup();
        if(bad==0u)foreign_popup=TRUE;if(bad==1u)pin_ok=FALSE;if(bad==2u)prepare_surface_ok=FALSE;
        if(bad==3u)worker_ready=FALSE;if(bad==4u)++popup_pin.header.identity;
        if(bad==5u)popup_pin.member.pointer+=8u;
        if(bad==6u){source.country[1]=source.country[0];popup_pin.member=source.country[0];}
        if(bad==7u)++popup_pin.context;if(bad==8u)++source.country[0].fullref;if(bad==9u)put32(model+0x70u,0u);
        serial=123u;CHECK(!request_mpc_select(NULL,&document,&source,0u,&serial) && serial==123u && !posts && !clear_calls && !select_calls);
    }
    /* The full saved pin is compared again on HWND, rather than following
     * a new popup or accepting a different physical owner. */
    for(unsigned field=0;field<9u;++field){
        reset();setup_popup();serial=request();
        if(field==0u)++popup_pin.header.identity;if(field==1u)++popup_pin.member.fullref;
        if(field==2u)++popup_pin.context;if(field==3u)++popup_pin.special;if(field==4u)++popup_pin.window;
        if(field==5u)++popup_pin.origin;if(field==6u)++popup_pin.definition;if(field==7u)++popup_pin.window_data;
        if(field==8u)++popup_pin.candidate_array;
        CHECK(run_posted()==ACT_STATE_REJECTED && !clear_calls && !select_calls && !valid_calls && !predicate_calls);
        CHECK(mpc_select_job.execution_started && !mpc_select_job.clear_attempted && !mpc_select_job.dispatched);
    }
    for(unsigned bad=0;bad<10u;++bad){
        reset();setup_popup();serial=request();
        if(bad==0u)hwnd_ready=FALSE;if(bad==1u)foreign_popup=TRUE;if(bad==2u)prepare_surface_ok=FALSE;
        if(bad==3u)header=FALSE;if(bad==4u)member_current=FALSE;if(bad==5u)++posted.generation;
        if(bad==6u)posted.thread=0u;if(bad==7u)posted.token=0u;if(bad==8u)posted.map_kind=MP_BACK;
        if(bad==9u)ticks=posted.sent+500u;
        CHECK(run_posted()==ACT_STATE_REJECTED && !clear_calls && !select_calls && !mpc_select_job.dispatched);
    }
    /* A disappeared popup skips Clear. A surviving or newly reappeared one
     * after Clear never permits strict selection or another Clear. */
    for(unsigned survives=0;survives<2u;++survives){
        reset();setup_popup();serial=request();clear_hides=survives!=0u;clear_reappears=survives!=0u;
        CHECK(run_posted()==ACT_STATE_REJECTED && clear_calls==1u && !select_calls && !valid_calls && !pin_after_clear && !clear_fault_marks);
        row_popup=FALSE;CHECK(run_posted()==ACT_STATE_REJECTED && clear_calls==1u && !select_calls && !mpc_select_job.dispatched);
    }
    for(unsigned loss=1u;loss<=6u;++loss){
        reset();setup_popup();serial=request();clear_mutation=loss;
        CHECK(run_posted()==ACT_STATE_REJECTED && clear_calls==1u && !select_calls && !valid_calls && !pin_after_clear);
        CHECK(!mpc_select_job.dispatched && !mpc_select_job.confirmed);
    }
    reset();setup_popup();serial=request();clear_cost=500u;
    CHECK(run_posted()==ACT_STATE_REJECTED && clear_calls==1u && !select_calls && !valid_calls && !pin_after_clear);
    reset();setup_popup();serial=request();predicate_cost=500u;
    CHECK(run_posted()==ACT_STATE_REJECTED && clear_calls==1u && !select_calls && valid_calls==1u && predicate_calls==1u && !pin_after_clear);
    reset();setup_popup();serial=request();hwnd_guard_cost=250u;
    CHECK(run_posted()==ACT_STATE_REJECTED && !clear_calls && !select_calls && hwnd_checks==2u);
    reset();setup_popup();pin_cost=300u;refresh_key_during_pin=TRUE;serial=123u;
    CHECK(!request_mpc_select(NULL,&document,&source,0u,&serial) && serial==123u && last_input_tick==ticks && !posts && !clear_calls && !select_calls);
    for(unsigned disabled=0;disabled<2u;++disabled){
        reset();setup_popup();serial=request();native_valid=disabled!=0u;native_playable=FALSE;
        CHECK(run_posted()==ACT_DISABLED && clear_calls==1u && !select_calls && !mpc_select_job.dispatched && !clear_fault_marks);
    }
    reset();setup_popup();serial=request();clear_fault=TRUE;
    CHECK(run_posted()==ACT_FAULT && activation_disabled && clear_calls==1u && clear_fault_marks==1u && !select_calls && !mpc_select_job.dispatched && mpc_select_job.clear_attempted);
    activation_disabled=0;clear_fault=FALSE;CHECK(run_posted()==ACT_STATE_REJECTED && clear_calls==1u && !select_calls);
    for(unsigned native_fault=0;native_fault<2u;++native_fault){
        reset();setup_popup();serial=request();predicate_fault=native_fault==0u;fault=native_fault==1u;
        CHECK(run_posted()==ACT_FAULT && activation_disabled && clear_calls==1u && !clear_fault_marks &&
              select_calls==(native_fault==1u?1u:0u) && mpc_select_job.dispatched==(native_fault==1u));
    }
    reset();setup_popup();worker_ready=FALSE;serial=0;
    CHECK(!request_mpc_select(NULL,&document,&source,0u,&serial) && !posts);
    worker_ready=TRUE;CHECK(!posts && !clear_calls && !select_calls); /* Ownership recovery does not post a request. */
}
int main(void){
    reset();MpCountrySelectIdentity identity={0};uintptr_t resolved=0;
    CHECK(mpcs_identity(&source.country[0],&identity));CHECK(identity.provider==(uintptr_t)storage+0x21DF8u);
    CHECK(mpcs_resolve((uintptr_t)database,0x01000000u,&resolved) && resolved==(uintptr_t)country);
    CHECK(!mpcs_resolve((uintptr_t)database,0,&resolved)); /* low24 is not full ID */
    ULONG_PTR serial=request();CHECK(posted.map_select_action && posted.map_action && !posted.menu_action && !posted.map_read_action);
    CHECK(!request_mpc_select(NULL,&document,&source,0,&serial));
    CHECK(mpc_checked_select(&posted)==ACT_MAP_SELECTED && select_calls==1 && predicate_calls==1 && valid_calls==1);
    CHECK(mpc_select_job.dispatched && mpc_select_job.confirmed && world_child[0x45]==6u);
    CHECK(mpc_select_result_current(&document,serial));
    put32(model+0x70u,0);CHECK(!mpc_select_result_current(&document,serial));
    for(unsigned bad=0;bad<13u;++bad){reset();serial=request();
        if(bad==0)++posted.map_read_serial;
        if(bad==1)posted.menu_action=TRUE;
        if(bad==2)posted.map_read_action=TRUE;
        if(bad==3)focused=FALSE;
        if(bad==4)navigation_paused=1;
        if(bad==5)++pause_generation;
        if(bad==6)header=FALSE;
        if(bad==7)member_current=FALSE;
        if(bad==8)putp(world+0x20B8u,0);
        if(bad==9)putp(storage+0x21DF8u,fixture_base+0x65E5DF8u);
        if(bad==10)put32(country+0x10u,0);
        if(bad==11)put32(model+0x70u,0);
        if(bad==12)posted.thread=0;
        CHECK(mpc_checked_select(&posted)==ACT_STATE_REJECTED && !select_calls && !predicate_calls && !valid_calls);
        CHECK(!mpc_select_job.dispatched && !mpc_select_job.confirmed);
    }
    for(unsigned disabled=0;disabled<4u;++disabled){reset();
        if(disabled==0)put32(country+0x3228u,1u);
        if(disabled==1)put32(country+0x3220u,1u);
        if(disabled==2)native_valid=FALSE;
        if(disabled==3)native_playable=FALSE;
        serial=request();CHECK(mpc_checked_select(&posted)==ACT_DISABLED && !select_calls && !mpc_select_job.dispatched);
        CHECK(predicate_calls==(disabled==3?1u:0u));
    }
    for(unsigned unconfirmed=0;unconfirmed<3u;++unconfirmed){reset();
        if(unconfirmed==0)ack=FALSE;if(unconfirmed==1)ack_provider=FALSE;if(unconfirmed==2)ack_session=FALSE;
        serial=request();CHECK(mpc_checked_select(&posted)==ACT_MAP_SELECTION_UNCONFIRMED && select_calls==1);
        CHECK(mpc_select_job.dispatched && !mpc_select_job.confirmed);
    }
    reset();fault=TRUE;serial=request();CHECK(mpc_checked_select(&posted)==ACT_FAULT && activation_disabled && select_calls==1 && !mpc_select_job.confirmed);
    for(unsigned invalid=0;invalid<6u;++invalid){reset();
        if(invalid==0)document.list_visible=FALSE;
        if(invalid==1)document.list_known=FALSE;
        if(invalid==2)fallback_global=(uintptr_t)country;
        if(invalid==3)database_global=(uintptr_t)world;
        if(invalid==4)putp(world,fixture_base+0x648D028u);
        if(invalid==5)last_input_tick=ticks-300u;
        serial=0;CHECK(!request_mpc_select(NULL,&document,&source,0,&serial) && !posts && !serial && !select_calls);
    }
    reset();put32(country+0x10u,0);source.country[0].fullref=0;serial=request();
    CHECK(mpc_checked_select(&posted)==ACT_MAP_SELECTED && mpc_select_result_current(&document,serial));
    reset();putp(storage+0x21E00u,1);serial=request(); /* unrelated provider+8 is never a DB */
    CHECK(mpc_checked_select(&posted)==ACT_MAP_SELECTED && mpc_select_result_current(&document,serial));
    test_popup_clear();
    printf("MAP_COUNTRY_SELECT checks=%u PASS; production guards, explicit native substitutes only\n",checks);return 0;
}
