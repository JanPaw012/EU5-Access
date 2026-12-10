/* Rezydentny mailbox nazw: substytuty transportu, locale i HWND.
 * Bez EU5, getterów natywnych, payloadów konta albo zmian gry. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MCO_CATEGORY_LIMIT 32u
#define MP_COUNTRY_LIMIT 4096u
#define MP_ITEM_COUNT 3u
enum {MP_LIST=1,MP_BACK=2,ACT_STATE_REJECTED=2,ACT_FAULT=6,ACT_MAP_OVERVIEW_READ=12};
typedef struct NgLobbyProof {
    uintptr_t owner,model,layer,root,context;struct {uintptr_t handler;}session;
} NgLobbyProof;
typedef struct MapDocument {
    struct {NgLobbyProof proof;uintptr_t back,tab,list;}layout;
    struct {uintptr_t model;}vars;uintptr_t country;unsigned count;BOOL loaded;
} MapDocument;
typedef struct MpCountrySource {uintptr_t country;unsigned count;BOOL loaded;} MpCountrySource;
typedef struct MpCountryPanelDocument {uintptr_t country;unsigned count;BOOL loaded;unsigned owned_nodes[8];} MpCountryPanelDocument;
typedef struct McoCatalogue {uintptr_t country;unsigned count;BOOL loaded;unsigned owned_entries[32];} McoCatalogue;
typedef struct MpCountryLocaleIdentity {uint32_t version;uintptr_t localization;} MpCountryLocaleIdentity;
typedef struct ActivationRequest {
    BOOL map_action,map_overview_read,map_read_action;ULONG_PTR map_read_serial;
    BOOL menu_action,credits_back,achievements_action,create_action,login_action,profile_action,
         settings_action,load_game_action,new_game_action,recommended_action,map_content_category_action,
         map_select_action,map_panel_action,map_start_action,map_rules_action,map_rules_control,settings_input_action,legal_action,am_action;
    LONG generation;HWND window;DWORD thread;unsigned map_kind,entry_id;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;
    WCHAR label[256];
} ActivationRequest;
static DWORD ticks;
static unsigned checks,names,posts,current_calls,current_fail_call,native_ms,name_fail_index;
static BOOL focused,paused,locale_ready,surface_ready,post_ready,pending,modifiers;
static BOOL invalidate_locale_after_name,fault_after_name;
static BOOL header_ready,modifiers_after_name,generation_after_name;
static BOOL invalidate_surface_after_name;
static unsigned hwnd_locale_calls,hwnd_locale_fail_call;
static LONG activation_disabled,generation;
static uint32_t locale_version=5u;
static uintptr_t selected_country=0xABC000u;
static ActivationRequest posted;
static unsigned admission_logs,admission_stage;
static unsigned read_logs,read_stage;static int read_result;
static WCHAR admission_text[192];
static WCHAR read_text[224];
#define GetTickCount() ticks
static void activation_log(const WCHAR *event,const void *request,const void *result,int code) {
    (void)request;(void)result;
    if(wcsstr(event,L"map_overview_admission ")==event) {
        ++admission_logs;admission_stage=(unsigned)code;wcsncpy(admission_text,event,191u);admission_text[191]=0;
    } else {
        ++read_logs;read_result=code;wcsncpy(read_text,event,223u);read_text[223]=0;
        unsigned stage=0;(void)swscanf(event,L"map_overview_read_rejected stage=%u",&stage);read_stage=stage;
    }
}
static BOOL mp_request_matches(const ActivationRequest *r,const MapDocument *d) {
    const NgLobbyProof *p=&d->layout.proof;
    return r && d->loaded && r->map_owner==p->owner && r->map_model==p->model &&
        r->map_handler==p->session.handler && r->map_layer==p->layer && r->map_root==p->root &&
        r->map_context==p->context && r->map_back==d->layout.back && r->map_tab==d->layout.tab &&
        r->map_list==d->layout.list && r->map_game_lobby==d->vars.model;
}
static BOOL mp_read_surface_ready(const MapDocument *d,unsigned kind) {
    return surface_ready && d && d->loaded && d->country==selected_country && kind==MP_BACK;
}
static BOOL mpc_locale_current(const MpCountryLocaleIdentity *l) {return locale_ready && l && l->version==locale_version;}
static BOOL mpc_locale_hwnd_current(const MpCountryLocaleIdentity *l) {
    ++hwnd_locale_calls;
    return hwnd_locale_calls!=hwnd_locale_fail_call && focused && !paused && mpc_locale_current(l);
}
static BOOL mp_country_name_thread_ready(LONG request_generation) {
    return focused && !paused && !activation_disabled && generation==request_generation;
}
static BOOL activation_modifiers(void) {return modifiers;}
static BOOL activation_window_ready(HWND window,DWORD thread) {
    return focused && !paused && window==(HWND)1 && thread==GetCurrentThreadId();
}
static BOOL mco_entry_current(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,
                              const McoCatalogue *c,unsigned index) {
    ++current_calls;
    return current_calls!=current_fail_call && d->loaded && s->loaded && p->loaded && c->loaded &&
        d->country==selected_country && s->country==selected_country && p->country==selected_country &&
        c->country==selected_country && index<c->count && p->owned_nodes[index]==100u+index &&
        c->owned_entries[index]==200u+index;
}
static BOOL mco_name_hwnd(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,
                          const McoCatalogue *c,unsigned index,LONG request_generation,WCHAR out[256]) {
    (void)d;(void)s;(void)p;(void)c;
    if(!mp_country_name_thread_ready(request_generation)) return FALSE;
    ++names;ticks+=native_ms;
    if(modifiers_after_name)modifiers=TRUE;
    if(generation_after_name)++generation;
    if(invalidate_surface_after_name)surface_ready=FALSE;
    if(invalidate_locale_after_name) ++locale_version;
    if(fault_after_name) InterlockedExchange(&activation_disabled,1);
    if(activation_disabled) return FALSE;
    if(index==name_fail_index) {out[0]=0;return FALSE;}
    swprintf(out,256u,L"Kategoria %u",index);return TRUE;
}
static BOOL mp_country_source_header_current(const MapDocument *d,const MpCountrySource *s) {
    return header_ready && d->loaded && s->loaded && d->country==selected_country && s->country==selected_country;
}
static BOOL ok_activation_pending(void) {return pending;}
static BOOL mco_read_only_request(const ActivationRequest *r);
static BOOL post_activation(HMODULE self,ActivationRequest *r,DWORD now) {
    (void)self;(void)now;
    if(!post_ready || (activation_modifiers() && !mco_read_only_request(r))) return FALSE;
    ++posts;r->generation=generation;r->window=(HWND)1;r->thread=GetCurrentThreadId();posted=*r;return TRUE;
}
#include "map_overview_activation.inc"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %u %s\n",__LINE__,#x);exit(1);}}while(0)
static MapDocument doc;
static MpCountrySource source;
static MpCountryPanelDocument panel;
static McoCatalogue catalogue;
static MpCountryLocaleIdentity locale;
static void reset(void) {
    ZeroMemory(&mco_job,sizeof(mco_job));ZeroMemory(&posted,sizeof(posted));ZeroMemory(&doc,sizeof(doc));
    ZeroMemory(&source,sizeof(source));ZeroMemory(&panel,sizeof(panel));ZeroMemory(&catalogue,sizeof(catalogue));
    ticks=100u;names=posts=current_calls=current_fail_call=native_ms=0;name_fail_index=UINT32_MAX;
    admission_logs=admission_stage=0;admission_text[0]=0;
    read_logs=read_stage=hwnd_locale_calls=hwnd_locale_fail_call=0;read_result=0;read_text[0]=0;
    focused=locale_ready=surface_ready=post_ready=TRUE;paused=pending=modifiers=FALSE;
    invalidate_locale_after_name=fault_after_name=FALSE;activation_disabled=generation=0;
    modifiers_after_name=generation_after_name=invalidate_surface_after_name=FALSE;header_ready=TRUE;
    selected_country=0xABC000u;locale_version=5u;locale.version=5u;locale.localization=0xDAD000u;
    doc.loaded=TRUE;doc.count=MP_ITEM_COUNT;doc.country=selected_country;doc.layout.proof.owner=1u;doc.layout.proof.model=2u;
    doc.layout.proof.layer=3u;doc.layout.proof.root=4u;doc.layout.proof.context=5u;doc.layout.proof.session.handler=6u;
    doc.layout.back=7u;doc.layout.tab=8u;doc.layout.list=9u;doc.vars.model=10u;
    source.loaded=panel.loaded=catalogue.loaded=TRUE;source.country=panel.country=catalogue.country=selected_country;
    source.count=4u;panel.count=4u;catalogue.count=4u;
    for(unsigned i=0;i<4u;++i) {panel.owned_nodes[i]=100u+i;catalogue.owned_entries[i]=200u+i;}
}
static BOOL request(unsigned first,ULONG_PTR *serial) {
    return request_mco_read(NULL,&doc,&source,&panel,&catalogue,&locale,first,serial);
}
int main(void) {
    ULONG_PTR serial=0;reset();CHECK(request(0,&serial));CHECK(serial && serial==mco_job.serial && posts==1u && !names);
    CHECK(!admission_logs && !admission_stage);
    CHECK(posted.entry_id==114u && posted.map_action && posted.map_overview_read && !posted.map_read_action);
    CHECK(posted.map_read_serial==serial && mp_request_matches(&posted,&mco_job.document));
    CHECK(mco_checked_read(&posted)==ACT_MAP_OVERVIEW_READ);
    CHECK(!read_logs && !admission_logs);
    CHECK(mco_job.ready && mco_job.completed==4u && names==4u && mco_job.name[3][0]);
    reset();CHECK(request(1,&serial));CHECK(mco_job.first==1u && mco_job.count==3u);
    name_fail_index=2u;CHECK(mco_checked_read(&posted)==ACT_MAP_OVERVIEW_READ);
    CHECK(mco_job.completed==3u && !mco_job.name[2][0] && mco_job.name[1][0] && mco_job.name[3][0] && names==3u);
    reset();CHECK(request(0,&serial));native_ms=50u;CHECK(mco_checked_read(&posted)==ACT_MAP_OVERVIEW_READ);
    CHECK(mco_job.completed==1u && names==1u && ticks==150u && !mco_job.name[1][0]);
    reset();CHECK(request(0,&serial));native_ms=13u;CHECK(mco_checked_read(&posted)==ACT_MAP_OVERVIEW_READ);
    CHECK(mco_job.completed==2u && names==2u && ticks==126u);
    /* Mailbox przechowuje kopie wartości, nie wskaźniki do workerowego panelu. */
    reset();MapDocument *heap_doc=HeapAlloc(GetProcessHeap(),0,sizeof(*heap_doc));
    MpCountryPanelDocument *heap_panel=HeapAlloc(GetProcessHeap(),0,sizeof(*heap_panel));
    if(!heap_doc || !heap_panel) return 2;
    *heap_doc=doc;*heap_panel=panel;
    CHECK(request_mco_read(NULL,heap_doc,&source,heap_panel,&catalogue,&locale,0,&serial));
    SecureZeroMemory(heap_doc,sizeof(*heap_doc));SecureZeroMemory(heap_panel,sizeof(*heap_panel));
    HeapFree(GetProcessHeap(),0,heap_doc);HeapFree(GetProcessHeap(),0,heap_panel);
    ZeroMemory(&doc,sizeof(doc));ZeroMemory(&source,sizeof(source));ZeroMemory(&panel,sizeof(panel));ZeroMemory(&catalogue,sizeof(catalogue));
    CHECK(mco_checked_read(&posted)==ACT_MAP_OVERVIEW_READ && mco_job.completed==4u && names==4u);
    for(unsigned failure=0;failure<13u;++failure) {
        reset();CHECK(request(0,&serial));modifiers=TRUE;
        switch(failure) {
            case 0: ++posted.map_read_serial;break;
            case 1: posted.map_overview_read=FALSE;break;
            case 2: posted.map_read_action=TRUE;break;
            case 3: posted.map_owner=77u;break;
            case 4: ++locale_version;break;
            case 5: focused=FALSE;break;
            case 6: paused=TRUE;break;
            case 7: ++generation;break;
            case 8: mco_job.source.country++;break;
            case 9: surface_ready=FALSE;break;
            case 10: ++selected_country;break;
            case 11: mco_job.count=5u;break;
            default: posted.thread=0;break;
        }
        CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED);CHECK(!names && !mco_job.ready);
        const unsigned stages[13]={MCO_READ_HEADER,MCO_READ_HEADER,MCO_READ_HEADER,MCO_READ_HEADER,
            MCO_READ_LOCALE_START,MCO_READ_LOCALE_START,MCO_READ_LOCALE_START,MCO_READ_THREAD_BEFORE,
            MCO_READ_ENTRY_BEFORE,MCO_READ_SURFACE,MCO_READ_SURFACE,MCO_READ_HEADER,MCO_READ_WINDOW_BEFORE};
        CHECK(read_logs==1u && read_stage==stages[failure] && read_result==ACT_STATE_REJECTED && !admission_logs);
    }
    /* Predykat jest czysto metadany: modyfikator przy admission i podczas
     * formattera nie zmienia odczytu, ale żadna mieszana akcja nie przejdzie. */
    reset();modifiers=TRUE;CHECK(request(0,&serial));CHECK(mco_read_only_request(&posted));
    CHECK(mco_checked_read(&posted)==ACT_MAP_OVERVIEW_READ && names==4u && mco_job.ready && !read_logs);
    const size_t other_flags[]={offsetof(ActivationRequest,menu_action),offsetof(ActivationRequest,credits_back),
        offsetof(ActivationRequest,achievements_action),offsetof(ActivationRequest,create_action),
        offsetof(ActivationRequest,login_action),offsetof(ActivationRequest,profile_action),
        offsetof(ActivationRequest,settings_action),offsetof(ActivationRequest,load_game_action),
        offsetof(ActivationRequest,new_game_action),offsetof(ActivationRequest,recommended_action),
        offsetof(ActivationRequest,map_read_action),offsetof(ActivationRequest,map_content_category_action),
        offsetof(ActivationRequest,map_select_action),offsetof(ActivationRequest,map_panel_action),
        offsetof(ActivationRequest,map_start_action),offsetof(ActivationRequest,settings_input_action),
        offsetof(ActivationRequest,legal_action),offsetof(ActivationRequest,am_action)};
    for(unsigned i=0;i<sizeof(other_flags)/sizeof(other_flags[0]);++i) {
        reset();CHECK(request(0,&serial));modifiers=TRUE;
        *(BOOL *)((unsigned char *)&posted+other_flags[i])=TRUE;
        CHECK(!mco_read_only_request(&posted));
        CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED && !names && read_stage==MCO_READ_HEADER);
    }
    for(unsigned bad=0;bad<12u;++bad) {
        reset();CHECK(request(0,&serial));modifiers=TRUE;
        switch(bad) {
            case 0: posted.entry_id=113u;break;
            case 1: posted.map_kind=MP_BACK;break;
            case 2: posted.map_read_serial=mco_job.serial=0;break;
            case 3: mco_job.document.loaded=FALSE;break;
            case 4: mco_job.document.count=MP_ITEM_COUNT+1u;break;
            case 5: mco_job.panel.loaded=FALSE;break;
            case 6: mco_job.source.loaded=FALSE;break;
            case 7: mco_job.source.count=0;break;
            case 8: mco_job.source.count=MP_COUNTRY_LIMIT+1u;break;
            case 9: mco_job.catalogue.count=MCO_CATEGORY_LIMIT+1u;break;
            case 10: mco_job.first=mco_job.catalogue.count;break;
            default: ++posted.map_game_lobby;break;
        }
        CHECK(!mco_read_only_request(&posted));
        CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED && !names && !mco_job.ready && read_stage==MCO_READ_HEADER);
    }
    reset();CHECK(request(0,&serial));modifiers=TRUE;invalidate_locale_after_name=TRUE;
    CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED && names==1u && !mco_job.ready && !mco_job.completed);
    CHECK(read_logs==1u && read_stage==MCO_READ_LOCALE_AFTER);
    reset();CHECK(request(0,&serial));modifiers=TRUE;current_fail_call=current_calls+2u;
    CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED && names==1u && !mco_job.ready && !mco_job.completed);
    CHECK(read_logs==1u && read_stage==MCO_READ_ENTRY_AFTER);
    for(unsigned failure=0;failure<6u;++failure) {
        reset();
        switch(failure) {
            case 0: pending=TRUE;break;
            case 1: locale_ready=FALSE;break;
            case 2: surface_ready=FALSE;break;
            case 3: catalogue.loaded=FALSE;break;
            case 4: post_ready=FALSE;break;
            default: current_fail_call=1;break;
        }
        serial=123u;CHECK(!request(0,&serial));CHECK(!posts && !names && serial==123u);
        const unsigned expected[6]={MCO_ADMIT_PENDING,MCO_ADMIT_LOCALE,MCO_ADMIT_SURFACE,
            MCO_ADMIT_ARGUMENT,MCO_ADMIT_POST,MCO_ADMIT_ENTRY};
        CHECK(admission_logs==1u && admission_stage==expected[failure]);
        CHECK(wcsstr(admission_text,L"map_overview_admission stage=") &&
              wcsstr(admission_text,failure==3u?L"first=0 count=0":L"first=0 count=4") && wcsstr(admission_text,L"elapsed_ms=0"));
        CHECK(!wcsstr(admission_text,L"Kategoria") && current_calls==(failure==4u || failure==5u?1u:0u));
    }
    reset();CHECK(!request(4,&serial));CHECK(!posts && !names);
    CHECK(admission_logs==1u && admission_stage==MCO_ADMIT_INDEX && !current_calls);
    /* Kolejność short-circuit nie wykonuje kolejnych bramek po pierwszej odmowie. */
    reset();pending=TRUE;locale_ready=surface_ready=FALSE;current_fail_call=1u;
    CHECK(!request(0,&serial) && admission_stage==MCO_ADMIT_PENDING && admission_logs==1u && !current_calls && !posts && !names);
    reset();CHECK(!request_mco_read(NULL,NULL,&source,&panel,&catalogue,&locale,0,&serial));
    CHECK(admission_stage==MCO_ADMIT_ARGUMENT && admission_logs==1u && !current_calls && !posts && !names);
    reset();CHECK(request(0,&serial));activation_disabled=1;
    CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED && !names && !mco_job.ready);
    reset();CHECK(request(0,&serial));fault_after_name=TRUE;
    CHECK(mco_checked_read(&posted)==ACT_FAULT && names==1u && !mco_job.ready && !mco_job.completed);
    CHECK(read_logs==1u && read_stage==MCO_READ_NAME_FAULT && read_result==ACT_FAULT);
    reset();CHECK(request(1,&serial));modifiers_after_name=TRUE;native_ms=50u;
    CHECK(mco_checked_read(&posted)==ACT_MAP_OVERVIEW_READ && modifiers && names==1u && mco_job.ready && mco_job.completed==1u);
    CHECK(!read_logs && !read_stage && ticks==150u && mco_job.name[1][0] && !mco_job.name[2][0]);
    reset();CHECK(request(0,&serial));modifiers_after_name=generation_after_name=TRUE;
    CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED && modifiers && names==1u && !mco_job.ready && !mco_job.completed);
    CHECK(read_logs==1u && read_stage==MCO_READ_THREAD_AFTER);
    reset();CHECK(request(0,&serial));modifiers=TRUE;header_ready=FALSE;
    CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED && names==4u && mco_job.completed==4u && !mco_job.ready);
    CHECK(read_logs==1u && read_stage==MCO_READ_SOURCE_FINISH);
    for(unsigned final=0;final<2u;++final) {
        reset();CHECK(request(0,&serial));native_ms=50u;hwnd_locale_fail_call=final?5u:4u;
        CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED && names==1u && mco_job.completed==1u && !mco_job.ready);
        CHECK(read_logs==1u && read_stage==(final?MCO_READ_LOCALE_FINAL:MCO_READ_LOCALE_FINISH));
    }
    reset();CHECK(request(0,&serial));mco_job.ready=TRUE;
    CHECK(mco_checked_read(NULL)==ACT_STATE_REJECTED && !mco_job.ready && !names && read_stage==MCO_READ_HEADER);
    reset();CHECK(request(0,&serial));invalidate_surface_after_name=TRUE;mco_job.ready=TRUE;
    CHECK(mco_checked_read(&posted)==ACT_STATE_REJECTED && !mco_job.ready && names==4u && mco_job.completed==4u);
    CHECK(read_stage==MCO_READ_SURFACE_FINAL && read_logs==1u);
    printf("MAP_OVERVIEW_ACTIVATION checks=%u PASS; resident fixtures only\n",checks);return 0;
}
