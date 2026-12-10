/* The actual four-area workspace with explicit panel/actor/tree substitutes.
 * No EU5, native callback, game start, physical input or NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MAX_TESTER_SPEECH 2048u
#define INPUT_MODE_MAP 7u
#define INPUT_MODE_MAP_CONTENT 8u
#define INPUT_MODE_MAP_LIST_BUTTON 13u
#define MCO_CATEGORY_LIMIT 32u
#define MPP_TEXT_CAPACITY 4096u
enum {MPP_OVERVIEW,MPP_DIPLOMACY,MPP_COUNTRY_INFO,MPP_CONTENT,MPP_DESCRIPTION};
enum {NAV_PREVIOUS=1,NAV_NEXT,NAV_FIRST,NAV_LAST,NAV_ACTIVATE,NAV_BACK,NAV_AREA_NEXT,NAV_AREA_PREV,NAV_LEFT,NAV_RIGHT,NAV_TOGGLE};
enum {ACT_MENU_DISPATCHED=1,ACT_STATE_REJECTED=2,ACT_EXPIRED=4,ACT_OCCLUDED=5,ACT_DISABLED=9,ACT_FAULT=6,ACT_MAP_OVERVIEW_READ=12,ACT_MAP_CONTENT_CATEGORY=16};
typedef struct Speech {WCHAR last[MAX_TESTER_SPEECH];unsigned count;} Speech;
typedef struct MapDocument {uintptr_t owner,model,world,selected_country;BOOL loaded;} MapDocument;
typedef struct MpCountrySource {BOOL loaded;uintptr_t identity;} MpCountrySource;
typedef struct FixtureTree {unsigned expanded,selection;uintptr_t highlighted_country;} FixtureTree;
typedef struct MpCountryUi {
    MpCountrySource *source;FixtureTree *tree;
    BOOL open,failed,building,naming,cancelled_naming,pending,announced,tree_mode;
    int selection_result,area_request,exit_action;
    DWORD exit_tick;
    LONG exit_generation;
} MpCountryUi;
typedef struct MpCountryPanelLayout {
    uintptr_t country,provider;uint32_t fullref;unsigned selected_tab,native_page;BOOL visible[5],loaded;
} MpCountryPanelLayout;
typedef struct MpCountryPanelDocument {
    MpCountryPanelLayout layout;unsigned count,omitted_category_counts;BOOL loaded;
    unsigned node_count;
    struct {struct {uintptr_t widget;}identity;}node[2];
    struct {BOOL overview_category,diplomacy_owner,readable;unsigned category_index;}item[8];
} MpCountryPanelDocument;
typedef struct McoCatalogue {
    uintptr_t owner,model,world,country,source;unsigned count;BOOL loaded;
    struct {unsigned text_node;struct {int count;}items;}entry[MCO_CATEGORY_LIMIT];
} McoCatalogue;
typedef struct MpCountryLocaleIdentity {unsigned version;} MpCountryLocaleIdentity;
typedef struct McoReadJob {
    McoCatalogue catalogue;MpCountryLocaleIdentity locale;
    WCHAR name[MCO_CATEGORY_LIMIT][256];ULONG_PTR serial;unsigned first,count,completed;BOOL ready;
} McoReadJob;
static McoReadJob mco_job;
typedef struct MpStartBinding {uintptr_t country,button;unsigned generation;} MpStartBinding;
static DWORD ticks,last_input_tick;
static LONG pause_generation;
static unsigned checks,snapshots,item_reads,tab_reads,posts,takes,tree_steps,tree_speech,logged;
static BOOL focused=TRUE,paused,gate,snapshot_ok=TRUE,item_ok[8]={TRUE,TRUE,TRUE,TRUE,TRUE,TRUE,TRUE,TRUE},tab_ok=TRUE,request_ok=TRUE;
static BOOL overview_snapshot_ok=TRUE,overview_request_ok=TRUE,overview_current_ok=TRUE,overview_locale_ok=TRUE,overview_count_ok=TRUE;
static unsigned overview_version=1u,overview_posts,overview_snapshots;
static WCHAR overview_counter[2][96],last_log_event[320];
static unsigned overview_read_fail_at=UINT32_MAX,overview_empty_at=UINT32_MAX,overview_current_fail_at=UINT32_MAX;
static unsigned overview_append_fail_at=UINT32_MAX,overview_bad_delta_at=UINT32_MAX,overview_locale_change_at=UINT32_MAX;
static unsigned content_posts,content_refreshes,content_keys,content_results,content_acks;
static BOOL content_request_ok,content_refresh_ok,content_state_ok,content_ack_ready,content_expanded;
static ULONG_PTR content_job_serial;
static unsigned page,item_count=3u,omitted_count,native_page,target_page;
static const unsigned native_enum[5]={0u,3u,4u,1u,2u};
static BOOL page_visible=TRUE,dispatched;
static int queued;
static ULONG_PTR job_serial,next_serial=40u;
static uintptr_t selected_country=203u;
static unsigned start_posts,start_binding_generation=1u;
static uintptr_t start_country;
static BOOL single_player=TRUE,start_binding_ok=TRUE,start_request_ok=TRUE,preparation_changed;
static BOOL start_caption_ok=TRUE;
static BOOL diplomacy_fixture;
static WCHAR start_caption[256]=L"Graj",expected_start_caption[256];
#define GetTickCount() ticks
static BOOL ca_say(Speech *s,const WCHAR *text) {
    if(!s || !text || !text[0]) return FALSE;
    wcsncpy(s->last,text,MAX_TESTER_SPEECH-1u);s->last[MAX_TESTER_SPEECH-1u]=0;++s->count;return TRUE;
}
static BOOL own_window_foreground(void) {return focused && !paused;}
static unsigned gate_mode;
static void gate_input(BOOL enabled) {gate=enabled && focused && !paused;gate_mode=0;if(!enabled) queued=0;}
static void gate_input_mode(BOOL enabled,unsigned mode) {gate=enabled && focused && !paused;gate_mode=gate?mode:0;}
static int take_input(void) {++takes;if(!gate)return 0;int action=queued;queued=0;return action;}
static int move_selection(int position,int action,unsigned count) {
    if(!count)return 0;
    if(action==NAV_FIRST)return 0;
    if(action==NAV_LAST)return(int)count-1;
    if(action==NAV_NEXT && position+1<(int)count)return position+1;
    if(action==NAV_PREVIOUS && position>0)return position-1;
    return position;
}
static BOOL mpp_panel_snapshot(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelDocument *out) {
    ++snapshots;ZeroMemory(out,sizeof(*out));
    if(!snapshot_ok || !doc || !doc->loaded || !source || !source->loaded || doc->selected_country!=selected_country) return FALSE;
    out->layout.country=selected_country;out->layout.provider=0x501u;out->layout.fullref=(uint32_t)selected_country;
    out->layout.selected_tab=page;out->layout.native_page=native_page;
    out->layout.visible[page]=page_visible;out->layout.loaded=TRUE;out->count=item_count;
    out->node_count=2u;out->node[0].identity.widget=0x1000u;out->node[1].identity.widget=0x1001u;
    if(diplomacy_fixture && page==MPP_DIPLOMACY)for(unsigned i=1u;i<item_count && i<8u;++i) {
        out->item[i].diplomacy_owner=TRUE;out->item[i].readable=TRUE;
    }
    out->omitted_category_counts=omitted_count;out->loaded=TRUE;return TRUE;
}
static BOOL mpp_panel_tab_current(const MapDocument *doc,const MpCountrySource *source,
                                  const MpCountryPanelDocument *d,unsigned tab,WCHAR *out,unsigned cap) {
    (void)doc;(void)source;++tab_reads;
    if(!tab_ok || !d->loaded || tab>=5u || cap<32u)return FALSE;
    swprintf(out,cap,L"Zakladka %u",tab);return TRUE;
}
static BOOL mpp_panel_item_current(const MapDocument *doc,const MpCountrySource *source,
                                   const MpCountryPanelDocument *d,unsigned index,WCHAR *out,unsigned cap) {
    (void)doc;(void)source;++item_reads;
    if(!d->loaded || index>=d->count || index>=8u || !item_ok[index] || cap<32u)return FALSE;
    if(d->item[index].overview_category) {
        if(!d->item[index].readable)return FALSE;
        swprintf(out,cap,L"%u",d->item[index].category_index+2u);return TRUE;
    }
    if(d->item[index].diplomacy_owner) {
        swprintf(out,cap,L"Relacja %u. Alt+T odczytuje podpowiedź.",index);return TRUE;
    }
    swprintf(out,cap,L"Kraj %llu. Linia %u",(unsigned long long)d->layout.country,index);return TRUE;
}
static BOOL request_mpt_action(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                               const MpCountryPanelLayout *layout,unsigned target,ULONG_PTR *serial) {
    (void)self;(void)source;
    if(!request_ok || !focused || paused || !layout->loaded || doc->selected_country!=layout->country || target>=5u)return FALSE;
    ++posts;target_page=target;job_serial=++next_serial;*serial=job_serial;dispatched=FALSE;return TRUE;
}
static BOOL mpt_result_current(const MapDocument *doc,const MpCountrySource *source,ULONG_PTR serial) {
    (void)source;
    return focused && !paused && dispatched && serial==job_serial && doc->selected_country==selected_country &&
        page==target_page && native_page==native_enum[target_page] && page_visible;
}
static BOOL mpp_panel_layout(const MapDocument *d,const MpCountrySource *s,MpCountryPanelLayout *out) {
    MpCountryPanelDocument panel={0};
    if(!mpp_panel_snapshot(d,s,&panel))return FALSE;
    *out=panel.layout;return TRUE;
}
static BOOL mps_start_caption(const MapDocument *d,WCHAR *out,unsigned cap) {
    if(!start_caption_ok || !d || !d->loaded || cap<=wcslen(start_caption))return FALSE;
    wcscpy(out,start_caption);return TRUE;
}
static BOOL mps_single_player(const MapDocument *d) {return d && d->loaded && single_player;}
static BOOL mps_button_binding_sample(const MapDocument *d,MpStartBinding *out) {
    if(!start_binding_ok || !d || !d->loaded)return FALSE;
    ZeroMemory(out,sizeof(*out));out->country=d->selected_country;out->button=0x661u;out->generation=start_binding_generation;return TRUE;
}
static BOOL mps_binding_matches(const MpStartBinding *a,const MpStartBinding *b) {return !memcmp(a,b,sizeof(*a));}
static BOOL request_mps_action(HMODULE self,const MapDocument *d,const MpCountrySource *source,
                               const MpCountryPanelLayout *layout,const MpStartBinding *binding,const WCHAR *caption,BOOL confirmed,ULONG_PTR *serial) {
    (void)self;(void)source;
    if(!focused || paused || !start_request_ok || !confirmed || !layout->loaded ||
       d->selected_country!=layout->country || layout->fullref!=(uint32_t)d->selected_country ||
       binding->country!=d->selected_country || binding->generation!=start_binding_generation ||
       !start_caption_ok || !caption || wcscmp(caption,start_caption))return FALSE;
    ++posts;++start_posts;start_country=layout->country;wcscpy(expected_start_caption,caption);
    job_serial=++next_serial;*serial=job_serial;return TRUE;
}
static BOOL mps_preparation_changed(ULONG_PTR serial) {return preparation_changed && serial==job_serial;}
static void activation_log(const WCHAR *event,const void *r,const void *b,int value) {
    (void)r;(void)b;(void)value;++logged;
    wcsncpy(last_log_event,event,319u);last_log_event[319]=0;
}
static BOOL mpc_ui_ready(const MpCountryUi *u) {return u && u->tree && u->open && !u->failed;}
static BOOL mpc_ui_toggle_presentation(MpCountryUi *u) {
    if(u->pending)return FALSE;
    u->tree_mode=!u->tree_mode;u->open=FALSE;return TRUE;
}
static BOOL mpc_ui_speak(MpCountryUi *u,const MapDocument *doc,Speech *s,BOOL opening) {
    (void)doc;(void)opening;++tree_speech;u->announced=TRUE;return ca_say(s,L"Drzewo. Biezacy wiersz.");
}
static void mpc_ui_exit_clear(MpCountryUi *u) {
    u->exit_action=0;u->exit_tick=0;u->exit_generation=0;
}
/* Only the country UI's exit-intent contract is substituted here. Its actual
 * implementation and mailbox ownership are covered by the country UI tests. */
static BOOL fixture_country_exit(MpCountryUi *u,int action,Speech *s) {
    if(action!=NAV_AREA_NEXT && action!=NAV_AREA_PREV && action!=NAV_BACK)return FALSE;
    gate_input(FALSE);
    if(u->pending) {ca_say(s,L"Lista krajów jest zajęta odczytem lub wyborem.");return TRUE;}
    u->exit_action=action;u->exit_tick=last_input_tick;u->exit_generation=pause_generation;
    if(u->building){u->building=FALSE;u->failed=TRUE;}
    u->naming=FALSE;return TRUE;
}
static BOOL mpc_ui_step(MpCountryUi *u,HMODULE self,const MapDocument *doc,Speech *s) {
    (void)self;(void)doc;++tree_steps;
    if(u->exit_action) {gate_input(FALSE);return TRUE;}
    if(!u->open)return FALSE;
    if(u->naming || u->building || u->pending || u->selection_result) {
        gate_input_mode(own_window_foreground(),INPUT_MODE_MAP);int action=take_input();
        (void)fixture_country_exit(u,action,s);
        return TRUE;
    }
    if(!u->announced) {gate_input(FALSE);return mpc_ui_speak(u,doc,s,TRUE);}
    gate_input_mode(own_window_foreground(),INPUT_MODE_MAP);int action=take_input();
    if(fixture_country_exit(u,action,s))return TRUE;
    if(action==NAV_NEXT)++u->tree->selection;
    return TRUE;
}
/* Substytuty wyłącznie nowego lifecycle. Reader/actor mają osobne fixtures. */
static BOOL mpc_locale_read(MpCountryLocaleIdentity *locale) {
    if(!overview_locale_ok)return FALSE;
    locale->version=overview_version;return TRUE;
}
static BOOL mpc_locale_current(const MpCountryLocaleIdentity *locale) {
    return overview_locale_ok && locale->version==overview_version;
}
static BOOL mco_snapshot(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,McoCatalogue *out) {
    ++overview_snapshots;ZeroMemory(out,sizeof(*out));
    if(!overview_snapshot_ok || !d->loaded || !s->loaded || !p->loaded || p->layout.selected_tab!=MPP_OVERVIEW ||
       p->layout.country!=d->selected_country)return FALSE;
    out->owner=d->owner;out->model=d->model;out->world=d->world;
    out->country=d->selected_country;out->source=s->identity;out->count=2u;out->loaded=TRUE;
    for(unsigned i=0;i<2u;++i) {out->entry[i].text_node=i;out->entry[i].items.count=(int)i+2;}
    return TRUE;
}
static BOOL mco_entry_current(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,
                              const McoCatalogue *c,unsigned index) {
    return overview_current_ok && index!=overview_current_fail_at && d->loaded && s->loaded && p->loaded && c->loaded && index<c->count &&
        c->country==d->selected_country && c->country==selected_country && p->layout.country==c->country &&
        p->layout.selected_tab==MPP_OVERVIEW && c->source==s->identity &&
        c->owner==d->owner && c->model==d->model && c->world==d->world;
}
static BOOL mpp_text_read(uintptr_t widget,WCHAR out[MPP_TEXT_CAPACITY],BOOL *empty) {
    *empty=FALSE;if(!overview_count_ok || widget<0x1000u || widget>0x1001u)return FALSE;
    unsigned index=(unsigned)(widget-0x1000u);
    if(index==overview_read_fail_at)return FALSE;
    if(index==overview_empty_at){out[0]=0;*empty=TRUE;return TRUE;}
    wcscpy(out,overview_counter[index]);return TRUE;
}
/* Prawdziwy parser na granicy publikacji licznika, zamiast substytutu
 * przyjmującego dowolny niepusty wynik. Nie czyta gry ani tooltipów. */
#include "map_country_public_text.inc"
static BOOL mpp_append_text(MpCountryPanelDocument *d,unsigned node,const WCHAR *text,BOOL readable) {
    if(!d || d->count>=8u || node>=2u || !text[0] || node==overview_append_fail_at)return FALSE;
    d->item[d->count].readable=readable;++d->count;
    if(node==overview_bad_delta_at && d->count<8u)++d->count;
    if(node==overview_locale_change_at)++overview_version;
    return TRUE;
}
static BOOL request_mco_read(HMODULE self,const MapDocument *d,const MpCountrySource *s,
                             const MpCountryPanelDocument *p,const McoCatalogue *c,
                             const MpCountryLocaleIdentity *locale,unsigned first,ULONG_PTR *serial) {
    (void)self;
    if(!overview_request_ok || !focused || paused || !mpc_locale_current(locale) ||
       !mco_entry_current(d,s,p,c,first))return FALSE;
    ZeroMemory(&mco_job,sizeof(mco_job));mco_job.catalogue=*c;mco_job.locale=*locale;
    mco_job.first=first;mco_job.count=c->count-first;mco_job.serial=++next_serial;
    *serial=mco_job.serial;++posts;++overview_posts;return TRUE;
}
/* Wyłącznie granica routingu nowego helpera. Rzeczywiste ścieżki, wiązanie
 * kategorii, raw Vars, parser i aktor mają osobne fixtures. Te substytuty
 * wymagają wskazanego kraju/źródła/strony, a nie zawsze TRUE dla dokumentu. */
#define EU5ACCESS_MAP_WORKSPACE_CONTENT
enum {MPWC_PASS,MPWC_HANDLED,MPWC_POSTED,MPWC_WAITING,MPWC_REFRESH};
typedef struct MpWorkspaceContent {
    ULONG_PTR serial;
    DWORD deadline;
    uintptr_t country,source,owner,model,provider;
    uint32_t fullref;
    unsigned position;
    BOOL bookmark,pending,awaiting,cancelled,desired,refresh_ready,readable,announced;
    int area_request;
} MpWorkspaceContent;
static BOOL mpwc_notice(MpWorkspaceContent *c,Speech *speech,const WCHAR *text) {
    if(!c)return FALSE;
    c->announced=ca_say(speech,text);return c->announced;
}
static void mpwc_invalidate(MpWorkspaceContent *c) {
    if(!c)return;
    c->awaiting=c->refresh_ready=c->readable=c->announced=FALSE;
    c->cancelled=c->pending;c->area_request=0;
}
static void mpwc_clear(MpWorkspaceContent *c) {if(c)ZeroMemory(c,sizeof(*c));}
static BOOL content_panel_current(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p) {
    return focused && !paused && content_state_ok && d && d->loaded && s && s->loaded && p && p->loaded &&
        d->selected_country==selected_country && p->layout.country==selected_country &&
        p->layout.provider==0x501u && p->layout.fullref==(uint32_t)selected_country &&
        p->layout.selected_tab==MPP_CONTENT && p->layout.visible[MPP_CONTENT] && page==MPP_CONTENT && page_visible;
}
static BOOL mpwc_refresh(MpWorkspaceContent *c,const MapDocument *d,const MpCountrySource *s,
                         const MpCountryPanelDocument *p,unsigned *position) {
    ++content_refreshes;
    if(!c || !position || !content_refresh_ok || !content_panel_current(d,s,p))return FALSE;
    BOOL same=!c->country || (c->country==p->layout.country && c->source==s->identity &&
        c->owner==d->owner && c->model==d->model && c->provider==p->layout.provider && c->fullref==p->layout.fullref);
    if(c->refresh_ready && (!same || !content_ack_ready || content_expanded!=c->desired))return FALSE;
    if(!same) {mpwc_invalidate(c);*position=0;}
    else if(c->refresh_ready && c->bookmark)*position=c->position;
    if(*position>=p->count)*position=0;
    c->refresh_ready=FALSE;c->country=p->layout.country;c->source=s->identity;
    c->owner=d->owner;c->model=d->model;c->provider=p->layout.provider;c->fullref=p->layout.fullref;
    c->position=*position;c->bookmark=*position<p->count;c->announced=FALSE;
    return TRUE;
}
static BOOL mpwc_speak(MpWorkspaceContent *c,const MapDocument *d,const MpCountrySource *s,
                       const MpCountryPanelDocument *p,unsigned position,WCHAR *out,unsigned cap) {
    if(!c || !content_panel_current(d,s,p))return FALSE;
    c->position=position;c->bookmark=position<p->count;
    c->readable=mpp_panel_item_current(d,s,p,position,out,cap);return c->readable;
}
static unsigned mpwc_key(MpWorkspaceContent *c,HMODULE self,const MapDocument *d,const MpCountrySource *s,
                         const MpCountryPanelDocument *p,unsigned *position,int action,Speech *speech) {
    (void)self;++content_keys;
    if(action!=NAV_ACTIVATE && action!=NAV_LEFT && action!=NAV_RIGHT)return MPWC_PASS;
    if(c->pending || c->awaiting || c->refresh_ready)return MPWC_HANDLED;
    c->announced=FALSE;
    if(!content_panel_current(d,s,p) || !position || *position!=1u || !item_ok[*position]) {
        mpwc_notice(c,speech,L"Nie potwierdzono tej kategorii lub wpisu.");return MPWC_HANDLED;
    }
    BOOL desired=action==NAV_ACTIVATE?!content_expanded:action==NAV_RIGHT;
    if(content_expanded==desired)return MPWC_HANDLED;
    if(!content_request_ok) {
        gate_input(FALSE);mpwc_notice(c,speech,L"Nie potwierdzono żądania kategorii. Akcji nie ponawiam automatycznie.");return MPWC_HANDLED;
    }
    c->country=p->layout.country;c->source=s->identity;c->owner=d->owner;c->model=d->model;
    c->provider=p->layout.provider;c->fullref=p->layout.fullref;c->position=*position;c->bookmark=TRUE;
    c->desired=desired;c->cancelled=FALSE;c->refresh_ready=FALSE;c->pending=TRUE;
    c->serial=++next_serial;content_job_serial=c->serial;++posts;++content_posts;gate_input(FALSE);
    return MPWC_POSTED;
}
static BOOL mpwc_result(MpWorkspaceContent *c,int *result,Speech *speech) {
    if(!c || !result || !c->pending || !*result)return FALSE;
    ++content_results;int code=*result;*result=0;c->pending=FALSE;c->announced=FALSE;
    if(c->cancelled) {c->cancelled=FALSE;return TRUE;}
    if(code==ACT_MAP_CONTENT_CATEGORY) {c->awaiting=TRUE;c->deadline=ticks+3000u;return TRUE;}
    c->awaiting=c->refresh_ready=FALSE;
    mpwc_notice(c,speech,L"Nie potwierdzono zmiany kategorii. Akcji nie ponawiam automatycznie.");return TRUE;
}
static unsigned mpwc_step(MpWorkspaceContent *c,const MapDocument *d,const MpCountrySource *s,Speech *speech) {
    if(!c || !c->awaiting)return MPWC_PASS;
    if(!own_window_foreground()) {mpwc_invalidate(c);gate_input(FALSE);return MPWC_HANDLED;}
    gate_input_mode(TRUE,INPUT_MODE_MAP_CONTENT);int action=take_input();
    if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV || action==NAV_BACK) {
        mpwc_invalidate(c);c->area_request=action;gate_input(FALSE);return MPWC_HANDLED;
    }
    if((LONG)(ticks-c->deadline)>=0) {
        c->awaiting=FALSE;gate_input(FALSE);mpwc_notice(c,speech,L"Nie potwierdzono zmiany kategorii w ciągu trzech sekund.");return MPWC_HANDLED;
    }
    ++content_acks;
    if(content_ack_ready && content_state_ok && c->serial==content_job_serial && s && s->loaded &&
       s->identity==c->source && d && d->loaded && d->selected_country==c->country &&
       d->selected_country==selected_country && d->owner==c->owner && d->model==c->model &&
       page==MPP_CONTENT && page_visible && content_expanded==c->desired) {
        c->awaiting=FALSE;c->refresh_ready=TRUE;gate_input(FALSE);return MPWC_REFRESH;
    }
    return MPWC_WAITING;
}
/* Provisional readers are explicit substitutes in this controller fixture. */
#define mco_entry_sample mco_entry_current
#define mpp_panel_item_sample mpp_panel_item_current
enum {MLE_RANDOM=100u,MLE_OBSERVER,MLE_CLEAR};
static BOOL mle_button_format(const MapDocument *doc,unsigned kind,WCHAR *out,unsigned capacity,BOOL *ready) {
    if(!doc || !doc->loaded || kind<MLE_RANDOM || kind>MLE_CLEAR || capacity<64u)return FALSE;
    *ready=TRUE;swprintf(out,capacity,L"Synthetic lobby extra %u",kind);return TRUE;
}
#include "map_workspace.inc"
#undef mco_entry_sample
#undef mpp_panel_item_sample
#define CHECK(c) do {++checks;if(!(c)){fprintf(stderr,"FAIL line=%u\n",__LINE__);exit(1);}}while(0)
static MapDocument doc={.owner=1u,.model=2u,.world=3u,.selected_country=203u,.loaded=TRUE};
static MpCountrySource source={TRUE,99u};
static FixtureTree tree={0x25u,7u,91u};
static MpCountryUi countries;
static Speech speech;
static void reset(MpWorkspace *w) {
    mpw_clear(w);ZeroMemory(&countries,sizeof(countries));ZeroMemory(&speech,sizeof(speech));
    countries.source=&source;countries.tree=&tree;countries.open=TRUE;
    tree.expanded=0x25u;tree.selection=7u;tree.highlighted_country=91u;
    focused=TRUE;paused=FALSE;gate=FALSE;queued=0;snapshot_ok=TRUE;tab_ok=TRUE;request_ok=TRUE;
    for(unsigned i=0;i<8u;++i)item_ok[i]=TRUE;
    overview_snapshot_ok=overview_request_ok=overview_current_ok=overview_locale_ok=overview_count_ok=TRUE;
    overview_version=1u;overview_posts=overview_snapshots=0u;ZeroMemory(&mco_job,sizeof(mco_job));source.identity=99u;
    wcscpy(overview_counter[0],L"2");wcscpy(overview_counter[1],L"3");last_log_event[0]=0;
    overview_read_fail_at=overview_empty_at=overview_current_fail_at=UINT32_MAX;
    overview_append_fail_at=overview_bad_delta_at=overview_locale_change_at=UINT32_MAX;
    ZeroMemory(&mpwo_apply_diagnostic,sizeof(mpwo_apply_diagnostic));
    content_posts=content_refreshes=content_keys=content_results=content_acks=0u;
    content_request_ok=content_refresh_ok=content_state_ok=TRUE;content_ack_ready=content_expanded=FALSE;content_job_serial=0;
    page=0u;native_page=0u;item_count=3u;omitted_count=0u;page_visible=TRUE;selected_country=203u;
    doc.owner=1u;doc.model=2u;doc.world=3u;doc.loaded=TRUE;doc.selected_country=selected_country;source.loaded=TRUE;
    ticks=last_input_tick=100u;pause_generation=0;dispatched=FALSE;job_serial=0;posts=takes=tree_steps=tree_speech=logged=0u;snapshots=item_reads=tab_reads=0u;
    start_posts=0u;start_country=0;start_binding_generation=1u;single_player=start_binding_ok=start_request_ok=TRUE;preparation_changed=FALSE;
    start_caption_ok=TRUE;diplomacy_fixture=FALSE;wcscpy(start_caption,L"Graj");expected_start_caption[0]=0;
}
static int step(MpWorkspace *w,int action) {queued=action;if(action)last_input_tick=ticks;return mpw_step(w,&countries,NULL,&doc,&speech);}
/* Explicitly simulate the OUTER controller receiving a physical close ACK.
 * This fixture never dispatches or claims to test a native close operation. */
static void list_close_ack_fixture(MpWorkspace *w) {
    int action=countries.exit_action;
    CHECK(countries.open && (action==NAV_AREA_NEXT || action==NAV_AREA_PREV || action==NAV_BACK));
    mpc_ui_exit_clear(&countries);countries.open=FALSE;countries.selection_result=0;
    if(action==NAV_BACK) {w->area=MPW_BUTTONS;w->button_position=MPW_BUTTON_LIST;w->announced=FALSE;w->changed=TRUE;}
    else mpw_area(w,action);
}
static void ready(MpWorkspace *w,unsigned area) {
    w->initialized=TRUE;w->area=area;w->announced=FALSE;
    int result=step(w,0);
    if(!w->announced || (area==MPW_TREE && !countries.announced))
        fprintf(stderr,"READY area=%u actual=%u checks=%u result=%d announced=%d pending=%d awaiting=%d tree_open=%d tree_building=%d tree_pending=%d tree_announced=%d\n",
                area,w->area,checks,result,w->announced,w->pending,w->awaiting,
                countries.open,countries.building,countries.pending,countries.announced);
    CHECK(result==MPW_HANDLED);if(area==MPW_TREE && countries.open)CHECK(countries.announced);
    CHECK(w->announced);
}
static void cycle(MpWorkspace *w) {
    ready(w,MPW_BUTTONS);w->button_position=2u;w->tab_position=3u;w->content_position=1u;
    unsigned snapshot_count=snapshots,post_count=posts;
    for(unsigned i=0;i<8u;++i) {
        unsigned old=w->area;int result=step(w,NAV_AREA_NEXT);
        if(result==MPW_LEAVE_LIST) {CHECK(w->area==old && countries.open);list_close_ack_fixture(w);}
        else CHECK(result==MPW_HANDLED);
        CHECK(w->area==(old+1u)%MPW_AREA_COUNT && w->changed && !w->announced);
        CHECK(step(w,0)==MPW_HANDLED && w->announced);
    }
    CHECK(w->area==MPW_BUTTONS && w->button_position==2u && w->tab_position==3u);
    CHECK(tree.expanded==0x25u && tree.selection==7u && countries.tree==&tree);
    for(unsigned i=0;i<4u;++i) {
        unsigned old=w->area;int result=step(w,NAV_AREA_PREV);
        if(result==MPW_LEAVE_LIST) {CHECK(w->area==old && countries.open);list_close_ack_fixture(w);}
        else CHECK(result==MPW_HANDLED);
        CHECK(w->area==(old+3u)%MPW_AREA_COUNT);CHECK(step(w,0)==MPW_HANDLED);
    }
    CHECK(posts==post_count && snapshots>=snapshot_count);
    ready(w,MPW_TABS);CHECK(w->tab_position==3u);CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->tab_position==4u);
    CHECK(step(w,NAV_FIRST)==MPW_HANDLED && w->tab_position==0u);CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->tab_position==4u);
    CHECK(posts==post_count && page==0u);
    ready(w,MPW_CONTENT);CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==1u);
    ready(w,MPW_BUTTONS);CHECK(w->content_position==1u);ready(w,MPW_CONTENT);CHECK(w->content_position==1u);
}
static void tree_handoff(MpWorkspace *w) {
    ready(w,MPW_TREE);unsigned before=takes;FixtureTree *pointer=countries.tree;
    CHECK(step(w,NAV_AREA_NEXT)==MPW_LEAVE_LIST && w->area==MPW_TREE && countries.open && countries.exit_action==NAV_AREA_NEXT);
    CHECK(takes==before+1u && countries.tree==pointer && tree.expanded==0x25u && tree.selection==7u);
    list_close_ack_fixture(w);CHECK(w->area==MPW_TABS && !countries.open && !countries.exit_action);
    CHECK(step(w,0)==MPW_HANDLED && w->document && w->document->layout.country==203u);
    CHECK(w->document->layout.country!=tree.highlighted_country && !posts);
    unsigned snapshot_count=snapshots;CHECK(step(w,0)==MPW_HANDLED && snapshots==snapshot_count);
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_TREE);
    CHECK(step(w,0)==MPW_HANDLED && !countries.open);
    CHECK(step(w,NAV_ACTIVATE)==MPW_OPEN_LIST && !countries.open); /* A closed List is really opened again. */
    countries.open=TRUE;countries.announced=w->announced=FALSE;CHECK(step(w,0)==MPW_HANDLED);
    before=takes;CHECK(step(w,NAV_NEXT)==MPW_HANDLED);
    CHECK(takes==before+1u && tree.selection==8u && tree.expanded==0x25u && !posts);
}
static void transport(MpWorkspace *w) {
    ready(w,MPW_TABS);w->tab_position=2u;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending && posts==1u);
    ULONG_PTR serial=w->serial;CHECK(serial==job_serial);unsigned before=takes;
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && takes==before && w->pending && w->serial==serial);
    focused=FALSE;mpw_invalidate(w);CHECK(w->pending && w->serial==serial);
    int result=ACT_MENU_DISPATCHED;mpw_result(w,&result,&speech);
    CHECK(!result && !w->pending && w->awaiting && w->serial==serial);
    dispatched=TRUE;focused=TRUE;page=target_page;native_page=0u;
    CHECK(step(w,0)==MPW_HANDLED && w->awaiting && !logged);
    native_page=native_enum[target_page];page_visible=FALSE;CHECK(step(w,0)==MPW_HANDLED && w->awaiting && !logged);
    page_visible=TRUE;++job_serial;CHECK(step(w,0)==MPW_HANDLED && w->awaiting && !logged);
    job_serial=serial;CHECK(step(w,0)==MPW_HANDLED && !w->awaiting && logged==1u && w->document->layout.selected_tab==2u);
    CHECK(posts==1u && w->content_position==0u);
    ready(w,MPW_TABS);w->tab_position=1u;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending);
    result=ACT_DISABLED;mpw_result(w,&result,&speech);CHECK(!result && !w->pending && !w->awaiting && !w->readable);
    unsigned post_count=posts;CHECK(step(w,0)==MPW_HANDLED && posts==post_count);
    ready(w,MPW_TABS);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending);
    result=ACT_EXPIRED;mpw_result(w,&result,&speech);CHECK(!w->pending && !w->awaiting && !result);
    ready(w,MPW_TABS);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending);
    result=ACT_MENU_DISPATCHED;mpw_result(w,&result,&speech);paused=TRUE;mpw_invalidate(w);
    CHECK(!w->awaiting && !w->pending && w->serial);paused=FALSE;
    ready(w,MPW_TABS);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending);
    result=ACT_MENU_DISPATCHED;mpw_result(w,&result,&speech);ticks=w->deadline;
    post_count=posts;CHECK(step(w,0)==MPW_HANDLED && !w->awaiting && posts==post_count);
}
static void errors_and_back(MpWorkspace *w) {
    item_count=0u;ready(w,MPW_CONTENT);CHECK(wcsstr(speech.last,L"Brak tekstowych")!=NULL);
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && !w->content_position && !posts);
    item_count=3u;w->announced=FALSE;CHECK(step(w,0)==MPW_HANDLED);item_ok[1]=FALSE;
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==1u && !w->readable);
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==2u && w->readable);
    CHECK(wcsstr(speech.last,L"Linia 2")!=NULL && !posts);
    ready(w,MPW_TABS);focused=FALSE;unsigned position=w->tab_position;
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !posts && !w->pending && w->tab_position==position);
    queued=0;focused=TRUE;paused=TRUE;CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->tab_position==position);
    queued=0;paused=FALSE;request_ok=FALSE;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->pending && !posts);
    ready(w,MPW_BUTTONS);w->button_position=1u;
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->button_position==MPW_BUTTON_BACK);
    CHECK(step(w,NAV_PREVIOUS)==MPW_HANDLED && w->button_position==MPW_BUTTON_RULES);
    CHECK(wcsstr(speech.last,L"Zasady gry")!=NULL);
    CHECK(step(w,NAV_ACTIVATE)==MPW_OPEN_RULES && !posts && !start_posts);
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->button_position==MPW_BUTTON_BACK);
    /* Root's existing mp_confirm_back receives the same request on each
     * Enter. No area/position change disarms its required second Enter. */
    CHECK(step(w,NAV_ACTIVATE)==MPW_BACK && !w->changed && !posts);
    ticks+=200u;CHECK(step(w,NAV_ACTIVATE)==MPW_BACK && !w->changed && !posts);
    CHECK(tree.expanded==0x25u && tree.selection==7u && countries.tree==&tree);
    CHECK(step(w,NAV_BACK)==MPW_HANDLED && w->area==MPW_TREE && w->changed);
    countries.open=FALSE;ready(w,MPW_TREE);CHECK(step(w,NAV_ACTIVATE)==MPW_OPEN_LIST);
}
static void unreadable_position_isolated(MpWorkspace *w) {
    ready(w,MPW_CONTENT);MpCountryPanelDocument *owned=w->document;
    unsigned snapshot_count=snapshots,post_count=posts;item_ok[1]=FALSE;
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==1u && !w->readable);
    CHECK(wcsstr(speech.last,L"Nie udało się odczytać tej pozycji")!=NULL &&
          w->document==owned && owned->loaded && snapshots==snapshot_count);
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->pending && posts==post_count && !start_posts);
    /* A separate full traversal may transiently fail. A still-valid next
     * cached item must be read without making that unrelated traversal. */
    snapshot_ok=FALSE;
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==2u && w->readable);
    CHECK(wcsstr(speech.last,L"Linia 2")!=NULL && snapshots==snapshot_count &&
          w->document==owned && owned->loaded && posts==post_count);
    CHECK(step(w,NAV_PREVIOUS)==MPW_HANDLED && w->content_position==1u && !w->readable);
    CHECK(step(w,NAV_FIRST)==MPW_HANDLED && !w->content_position && w->readable &&
          wcsstr(speech.last,L"Linia 0")!=NULL && snapshots==snapshot_count && posts==post_count);
    snapshot_ok=TRUE;ready(w,MPW_TABS);snapshot_count=snapshots;tab_ok=FALSE;
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && !w->readable && snapshots==snapshot_count);
    unsigned tab_position=w->tab_position;
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->pending && posts==post_count &&
          w->tab_position==tab_position && !start_posts);
    tab_ok=TRUE;snapshot_ok=FALSE;
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->tab_position==tab_position+1u && w->readable);
    CHECK(wcsstr(speech.last,L"Zakladka")!=NULL && snapshots==snapshot_count &&
          w->document==owned && owned->loaded && posts==post_count);
    /* An absent document still requires explicit navigation to retry its
     * snapshot. A failure never invents a loaded page or posts an action. */
    owned->loaded=FALSE;
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && !w->readable && !owned->loaded &&
          snapshots==snapshot_count+1u && posts==post_count);
    CHECK(wcsstr(speech.last,L"Informacje wybranego kraju nie są jeszcze dostępne")!=NULL);
    snapshot_ok=TRUE;
    CHECK(step(w,NAV_PREVIOUS)==MPW_HANDLED && w->readable && owned->loaded &&
          snapshots==snapshot_count+2u && posts==post_count);
}
static void start_row(MpWorkspace *w) {ready(w,MPW_BUTTONS);CHECK(step(w,NAV_FIRST)==MPW_HANDLED && w->button_position==0u);}
static void pending_tree_validation_handoff(MpWorkspace *w) {
    for(unsigned i=0;i<3;++i) {
        reset(w);ready(w,MPW_TREE);countries.selection_result=13;countries.failed=TRUE;
        unsigned before=takes;int action=i==0?NAV_AREA_NEXT:i==1?NAV_AREA_PREV:NAV_BACK;
        BOOL announced=w->announced;pause_generation=4;
        CHECK(step(w,action)==MPW_LEAVE_LIST && takes==before+1u);
        CHECK(countries.selection_result==13 && countries.exit_action==action && !countries.area_request && !posts && !start_posts);
        CHECK(w->area==MPW_TREE && w->announced==announced && countries.open && countries.exit_tick==100u && countries.exit_generation==4);
        CHECK(tree.selection==7u && tree.expanded==0x25u);
        ticks=150u;CHECK(step(w,NAV_NEXT)==MPW_LEAVE_LIST && takes==before+1u && !queued);
        CHECK(countries.exit_action==action && countries.exit_tick==100u && w->area==MPW_TREE && countries.open);
        list_close_ack_fixture(w);
        CHECK(step(w,0)==MPW_HANDLED && w->announced && !countries.exit_action && !countries.open);
        CHECK(w->area==(i==0?MPW_TABS:MPW_BUTTONS) && !posts && !start_posts);
    }
}
static void omitted_category_information(MpWorkspace *w) {
    omitted_count=16u;overview_snapshot_ok=FALSE;ready(w,MPW_CONTENT);
    CHECK(w->document->count==3u && w->document->omitted_category_counts==16u);
    unsigned reads=item_reads;
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->content_position==w->document->count && w->readable);
    CHECK(wcsstr(speech.last,L"Ponów odczyt podpisów liczników")!=NULL && item_reads==reads);
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_BUTTONS);
    CHECK(step(w,0)==MPW_HANDLED && w->content_position==3u);
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_CONTENT);
    CHECK(step(w,0)==MPW_HANDLED && w->content_position==w->document->count && w->readable);
    CHECK(wcsstr(speech.last,L"Ponów odczyt podpisów liczników")!=NULL && item_reads==reads);
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_TABS);
    CHECK(step(w,0)==MPW_HANDLED && w->content_position==3u);
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_CONTENT);
    CHECK(step(w,0)==MPW_HANDLED && w->content_position==w->document->count);
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->content_position==3u);
    CHECK(wcsstr(speech.last,L"Nie potwierdzono świeżych danych")!=NULL && !posts && !start_posts &&
          !w->pending && !w->pending_start && !w->start_confirmation && item_reads==reads);
}
static void start_confirmation(MpWorkspace *w) {
    start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation && !w->pending && !start_posts);
    CHECK(wcsstr(speech.last,L"Kraj 203")!=NULL && wcsstr(speech.last,L"91")==NULL);
    /* Tree highlight can change independently of the game's selected ref. */
    tree.highlighted_country=1001u;
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending && w->pending_start && !w->start_confirmation);
    CHECK(start_posts==1u && start_country==203u);
    int result=ACT_MENU_DISPATCHED;mpw_result(w,&result,&speech);
    CHECK(!result && !w->pending && !w->pending_start && w->start_waiting);
    CHECK(mpw_start_step(w,&speech) && w->start_waiting && start_posts==1u);
    preparation_changed=TRUE;CHECK(mpw_start_step(w,&speech) && !w->start_waiting && start_posts==1u);
    CHECK(wcsstr(speech.last,L"stan przygotowania")!=NULL && wcsstr(speech.last,L"rozgrywki nie")!=NULL);
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation);
    selected_country=204u;doc.selected_country=204u;
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation && !start_posts &&
          w->confirm_start_layout.country==204u && w->confirm_start_layout.fullref==204u);
    CHECK(wcsstr(speech.last,L"Kraj 204")!=NULL);
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && start_posts==1u && start_country==204u);
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation);
    wcscpy(start_caption,L"Obserwuj");CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation && !start_posts);
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && start_posts==1u && !wcscmp(expected_start_caption,L"Obserwuj"));
    reset(w);start_caption_ok=FALSE;start_row(w);
    CHECK(!w->readable && step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->start_confirmation && !start_posts);
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation);
    start_caption_ok=FALSE;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->start_confirmation && !start_posts);
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation);
    ++start_binding_generation;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !start_posts && w->start_confirmation);
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && !w->start_confirmation && !start_posts);
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation);
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && !w->start_confirmation && !start_posts);
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation);
    focused=FALSE;mpw_invalidate(w);CHECK(!w->start_confirmation);
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !start_posts);queued=0;focused=TRUE;
    start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation && !start_posts);
    paused=TRUE;mpw_invalidate(w);CHECK(!w->start_confirmation && !w->pending);paused=FALSE;
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation);
    ticks=w->start_deadline;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !start_posts && w->start_confirmation);
    reset(w);start_row(w);single_player=FALSE;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->start_confirmation && !start_posts);
    reset(w);start_row(w);item_ok[0]=FALSE;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->start_confirmation && !start_posts);
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->start_confirmation);
    start_request_ok=FALSE;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->pending && !w->start_confirmation && !start_posts);
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending_start);
    result=ACT_FAULT;mpw_result(w,&result,&speech);CHECK(!result && !w->start_waiting && !w->pending_start && !w->pending);
    reset(w);start_row(w);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED);CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending_start);
    result=ACT_MENU_DISPATCHED;mpw_result(w,&result,&speech);ticks=w->deadline;
    CHECK(mpw_start_step(w,&speech) && !w->start_waiting && start_posts==1u);
}
static void overview_begin_fixture(MpWorkspace *w) {
    omitted_count=2u;w->initialized=TRUE;w->area=MPW_CONTENT;w->announced=FALSE;
    CHECK(step(w,0)==MPW_HANDLED && w->pending && w->pending_overview && w->overview_preparing && w->announced);
    CHECK(wcsstr(speech.last,L"Przygotowywanie podpisów liczników")!=NULL && speech.count==1u);
    CHECK(w->overview_attempted && !w->overview_ready && overview_posts==1u && overview_snapshots==1u);
    CHECK(w->document && w->document->count==3u && w->document->omitted_category_counts==2u);
}
static void overview_complete_fixture(MpWorkspace *w,BOOL unreadable_second) {
    BOOL cancelled=w->overview_cancelled;unsigned previous=w->overview_next;
    mco_job.ready=TRUE;mco_job.completed=mco_job.count;
    wcscpy(mco_job.name[0],L"Reformy");if(!unreadable_second)wcscpy(mco_job.name[1],L"Jednostki");
    int result=ACT_MAP_OVERVIEW_READ;mpw_result(w,&result,&speech);
    CHECK(!result && !w->pending && !w->pending_overview && !w->overview_cancelled);
    CHECK(w->overview_next==(cancelled?previous:2u));
}
static void overview_lifecycle(MpWorkspace *w) {
    reset(w);overview_begin_fixture(w);unsigned before=takes;ULONG_PTR serial=w->serial;
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && takes==before+1u && w->pending && w->serial==serial && !w->overview_cancelled);
    CHECK(wcsstr(speech.last,L"Enter i strzałki nie uruchamiają akcji gry")!=NULL && !start_posts && overview_posts==1u);
    overview_complete_fixture(w,FALSE);
    CHECK(step(w,0)==MPW_HANDLED && w->overview_ready && !w->overview_preparing && !w->announced);
    CHECK(w->document->count==5u && !w->document->omitted_category_counts &&
          w->document->item[3].overview_category && w->document->item[4].category_index==1u);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && w->overview_ready && w->document->count==5u);
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->content_position==4u && w->readable);
    CHECK(wcsstr(speech.last,L"Jednostki: 3")!=NULL && overview_posts==1u && !start_posts);
    unsigned original_position=w->content_position,original_overview_snapshots=overview_snapshots;
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_TABS);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && w->overview_ready);
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_CONTENT);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && w->content_position==original_position && w->readable);
    CHECK(overview_posts==1u && overview_snapshots==original_overview_snapshots && w->document->count==5u &&
          wcsstr(speech.last,L"Jednostki: 3")!=NULL);
    /* Locale/source/current nadal bramkują mowę wcześniej zapisanej nazwy. */
    ++overview_version;CHECK(step(w,NAV_PREVIOUS)==MPW_HANDLED && !w->readable);
    CHECK(wcsstr(speech.last,L"Nie udało się odczytać tej pozycji")!=NULL && overview_posts==1u);
    CHECK(step(w,NAV_FIRST)==MPW_HANDLED && w->readable && overview_posts==1u);
    reset(w);overview_begin_fixture(w);overview_complete_fixture(w,TRUE);
    CHECK(step(w,0)==MPW_HANDLED && w->overview_ready);CHECK(step(w,0)==MPW_HANDLED && w->announced);
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && !w->readable && w->content_position==4u && overview_posts==1u);
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->pending && overview_posts==1u && !start_posts);
    CHECK(step(w,NAV_PREVIOUS)==MPW_HANDLED && w->readable && wcsstr(speech.last,L"Reformy: 2")!=NULL);
    /* Odrzucony read ma komunikat i nie powoduje automatycznego retry. */
    reset(w);overview_begin_fixture(w);int result=ACT_STATE_REJECTED;mpw_result(w,&result,&speech);
    CHECK(!result && !w->pending && !w->overview_preparing && !w->overview_ready && w->overview_attempted);
    unsigned attempted_posts=overview_posts,notice_count=speech.count;
    CHECK(w->announced && wcsstr(speech.last,L"odczytu nie ponawiam")!=NULL);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && overview_posts==attempted_posts && speech.count==notice_count);
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->content_position==3u && overview_posts==attempted_posts);
    CHECK(speech.count==notice_count+1u);
    CHECK(wcsstr(speech.last,L"Ponów odczyt podpisów liczników")!=NULL);
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_BUTTONS);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && overview_posts==attempted_posts);
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_CONTENT);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && overview_posts==attempted_posts);
    /* Nowy wybrany kraj unieważnia cache, nie przepina dawnych nazw. */
    selected_country=204u;doc.selected_country=204u;w->announced=FALSE;
    CHECK(step(w,0)==MPW_HANDLED && w->pending_overview && w->overview_preparing && !w->overview_ready);
    CHECK(w->overview->country==204u && overview_posts==attempted_posts+1u && w->overview_name[0][0]==0);
    overview_complete_fixture(w,FALSE);CHECK(step(w,0)==MPW_HANDLED && w->overview_ready);
    CHECK(w->document->layout.country==204u && w->document->count==5u);
    reset(w);overview_begin_fixture(w);++mco_job.serial;result=ACT_MAP_OVERVIEW_READ;
    mco_job.ready=TRUE;mco_job.completed=2u;mpw_result(w,&result,&speech);
    CHECK(!result && !w->pending && !w->overview_preparing && !w->overview_ready && w->overview_attempted);
    CHECK(step(w,0)==MPW_HANDLED && overview_posts==1u);
    /* Pauza zachowuje transport, lecz nie wznawia publikacji po rezultacie. */
    reset(w);overview_begin_fixture(w);paused=TRUE;mpw_invalidate(w);
    CHECK(w->pending && w->pending_overview && !w->overview_preparing && !w->overview_ready);
    overview_complete_fixture(w,FALSE);paused=FALSE;
    CHECK(step(w,0)==MPW_HANDLED && w->announced && !w->overview_ready && overview_posts==1u);
    CHECK(w->document->count==3u && w->document->omitted_category_counts==2u);
    /* Odmowa aktualnego count rollbackuje wyłącznie dopisane pozycje. */
    reset(w);overview_begin_fixture(w);overview_complete_fixture(w,FALSE);overview_count_ok=FALSE;
    CHECK(step(w,0)==MPW_HANDLED && !w->overview_ready && !w->overview_preparing && w->document->count==3u);
    notice_count=speech.count;CHECK(w->announced && mpwo_apply_diagnostic.stage==MPWO_APPLY_TEXT);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && overview_posts==1u && !start_posts && speech.count==notice_count);
    /* Odmowa kolejnego przygotowania ma tę samą zasadę idle/no retry. */
    reset(w);overview_begin_fixture(w);mco_job.ready=TRUE;mco_job.completed=1u;
    wcscpy(mco_job.name[0],L"Reformy");result=ACT_MAP_OVERVIEW_READ;mpw_result(w,&result,&speech);
    overview_request_ok=FALSE;CHECK(step(w,0)==MPW_HANDLED && !w->overview_preparing && w->announced);
    notice_count=speech.count;CHECK(step(w,0)==MPW_HANDLED && speech.count==notice_count && overview_posts==1u);
    CHECK(step(w,NAV_FIRST)==MPW_HANDLED && speech.count==notice_count+1u && overview_posts==1u);
}
/* Committed cache ma osobny stan od chwilowej gotowości dokumentu.
 * Po focus/pause wystarcza świeży strict apply, bez kolejnego HWND namejob.
 * Przerwane wcześniej przygotowanie nie staje się committed przez result. */
static void overview_committed_cache(MpWorkspace *w) {
    for(unsigned loss=0;loss<2u;++loss) {
        reset(w);overview_begin_fixture(w);overview_complete_fixture(w,FALSE);
        CHECK(step(w,0)==MPW_HANDLED && w->overview_ready && w->overview_cached);
        CHECK(step(w,0)==MPW_HANDLED && w->announced);
        CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->content_position==4u && w->readable);
        unsigned reads=overview_posts,catalogues=overview_snapshots,spoken=speech.count;
        ULONG_PTR serial=w->serial;
        if(loss)paused=TRUE;else focused=FALSE;
        mpw_invalidate(w);
        CHECK(!w->overview_ready && !w->overview_preparing && w->overview_cached && w->overview_attempted);
        CHECK(!w->pending && !w->pending_overview && w->serial==serial && w->overview_next==2u);
        CHECK(!wcscmp(w->overview_name[1],L"Jednostki") && speech.count==spoken);
        CHECK(wcsstr(last_log_event,L"map_overview_abort reason=1")!=NULL && wcsstr(last_log_event,L"cached=1")!=NULL);
        focused=TRUE;paused=FALSE;
        CHECK(step(w,0)==MPW_HANDLED && w->overview_ready && w->overview_cached && w->announced);
        CHECK(w->document->count==5u && !w->document->omitted_category_counts && w->content_position==4u);
        CHECK(wcsstr(speech.last,L"Jednostki: 3")!=NULL && speech.count==spoken+1u);
        CHECK(overview_posts==reads && overview_snapshots==catalogues && !w->pending && w->serial==serial);
        CHECK(step(w,0)==MPW_HANDLED && speech.count==spoken+1u && overview_posts==reads);
        CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_TABS);
        CHECK(step(w,0)==MPW_HANDLED && w->overview_cached && w->overview_ready);
        CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_CONTENT);
        CHECK(step(w,0)==MPW_HANDLED && w->document->count==5u && w->overview_cached && overview_posts==reads);
    }
    /* Locale, source i owner/world nadal wymagają pełnych bieżących bramek.
     * Porażka usuwa cache raz; idle i Tab nie próbują getterów ani apply. */
    for(unsigned change=0;change<5u;++change) {
        reset(w);overview_begin_fixture(w);overview_complete_fixture(w,FALSE);
        CHECK(step(w,0)==MPW_HANDLED && w->overview_cached);
        CHECK(step(w,0)==MPW_HANDLED && w->announced);
        mpw_invalidate(w);CHECK(w->overview_cached && !w->overview_ready);
        if(change==0u)++overview_version;
        else if(change==1u)++source.identity;
        else if(change==2u)++doc.owner;
        else if(change==3u)++doc.model;
        else ++doc.world;
        CHECK(step(w,0)==MPW_HANDLED && w->announced && !w->overview_cached && !w->overview_ready);
        CHECK(w->overview_attempted && !w->overview_preparing && !w->pending && overview_posts==1u);
        CHECK(w->document->count==3u && w->document->omitted_category_counts==2u);
        CHECK(mpwo_apply_diagnostic.stage==(change?MPWO_APPLY_CURRENT:MPWO_APPLY_LOCALE));
        unsigned log_count=logged,spoken=speech.count;
        CHECK(step(w,0)==MPW_HANDLED && logged==log_count && speech.count==spoken && overview_posts==1u);
        CHECK(step(w,NAV_FIRST)==MPW_HANDLED && w->readable && overview_posts==1u);
        CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_BUTTONS);
        CHECK(step(w,0)==MPW_HANDLED && w->announced);
        CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_CONTENT);
        CHECK(step(w,0)==MPW_HANDLED && !w->overview_cached && !w->overview_ready && logged==log_count && overview_posts==1u);
    }
    /* Zmiana rzeczywistej strony usuwa cache; powrót nie używa dawnych nazw. */
    reset(w);overview_begin_fixture(w);overview_complete_fixture(w,FALSE);
    CHECK(step(w,0)==MPW_HANDLED && w->overview_cached);CHECK(step(w,0)==MPW_HANDLED);
    page=MPP_DESCRIPTION;native_page=native_enum[page];mpw_invalidate(w);
    CHECK(step(w,0)==MPW_HANDLED && !w->overview_cached && !w->overview_ready && !w->overview_attempted && overview_posts==1u);
    /* Owner forget nie zwalnia transportu i nie kasuje jego own result. */
    reset(w);overview_begin_fixture(w);ULONG_PTR serial=w->serial;
    mpwo_forget_cache(w);CHECK(w->pending && w->pending_overview && w->serial==serial);
    paused=TRUE;mpw_invalidate(w);overview_complete_fixture(w,FALSE);paused=FALSE;
    CHECK(step(w,0)==MPW_HANDLED && !w->overview_cached && !w->overview_ready && overview_posts==1u);
    CHECK(w->overview_attempted && w->document->count==3u && w->document->omitted_category_counts==2u);
}
static void overview_publication_diagnostics(MpWorkspace *w) {
    /* Pełne domknięte style pochodzą z potwierdzonego publicznego formatu
     * liczby; używamy prawdziwego parsera. Brak nazw izoluje tylko pozycję. */
    reset(w);overview_begin_fixture(w);overview_complete_fixture(w,TRUE);
    wcscpy(overview_counter[0],L"\x15L; 2\x15!");wcscpy(overview_counter[1],L"\x15L; 3\x15!");
    CHECK(step(w,0)==MPW_HANDLED && w->overview_ready && !w->document->omitted_category_counts);
    CHECK(mpwo_apply_diagnostic.stage==MPWO_APPLY_COMPLETE && mpwo_apply_diagnostic.completed==2u &&
          mpwo_apply_diagnostic.before==3u && mpwo_apply_diagnostic.after==5u &&
          mpwo_apply_diagnostic.raw_length==7u && mpwo_apply_diagnostic.plain_length==1u &&
          mpwo_apply_diagnostic.numeric_valid && mpwo_apply_diagnostic.numeric_value==3u &&
          !mpwo_apply_diagnostic.name_present);
    CHECK(wcsstr(last_log_event,L"stage=13")!=NULL && wcsstr(last_log_event,L"numeric_value=3")!=NULL);
    CHECK(step(w,0)==MPW_HANDLED && w->document->count==5u && overview_posts==1u);
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && !w->readable && w->content_position==4u);
    /* Powrót obszarów: świeży panel 3 pozycji + dokładnie 2 cached liczniki,
     * nigdy kumulacja do 7 i nigdy drugi native read. */
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_TABS);
    CHECK(step(w,0)==MPW_HANDLED && w->document->count==5u);
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_CONTENT);
    CHECK(step(w,0)==MPW_HANDLED && w->document->count==5u && overview_posts==1u);
    static const unsigned expected_stage[]={MPWO_APPLY_LOCALE,MPWO_APPLY_NODE,MPWO_APPLY_CURRENT,
        MPWO_APPLY_TEXT,MPWO_APPLY_EMPTY,MPWO_APPLY_PARSE,MPWO_APPLY_VALUE,MPWO_APPLY_VALUE,
        MPWO_APPLY_VALUE,MPWO_APPLY_APPEND,MPWO_APPLY_DELTA,MPWO_APPLY_FINAL_LOCALE};
    for(unsigned bad=0u;bad<sizeof(expected_stage)/sizeof(expected_stage[0]);++bad) {
        reset(w);overview_begin_fixture(w);overview_complete_fixture(w,FALSE);
        unsigned char original[3u*sizeof(w->document->item[0])];memcpy(original,w->document->item,sizeof(original));
        if(bad==0u)overview_locale_ok=FALSE;
        if(bad==1u)w->overview->entry[0].text_node=w->document->node_count;
        if(bad==2u)overview_current_fail_at=1u;
        if(bad==3u)overview_read_fail_at=1u;
        if(bad==4u)overview_empty_at=1u;
        if(bad==5u)wcscpy(overview_counter[1],L"\x15unknown 3\x15!");
        if(bad==6u)wcscpy(overview_counter[1],L"4");
        if(bad==7u)wcscpy(overview_counter[1],L"03");
        if(bad==8u)wcscpy(overview_counter[1],L" 3");
        if(bad==9u)overview_append_fail_at=1u;
        if(bad==10u)overview_bad_delta_at=1u;
        if(bad==11u)overview_locale_change_at=1u;
        CHECK(step(w,0)==MPW_HANDLED && !w->overview_ready && !w->overview_preparing && w->announced);
        CHECK(mpwo_apply_diagnostic.stage==expected_stage[bad] && w->document->count==3u &&
              w->document->omitted_category_counts==2u && !memcmp(original,w->document->item,sizeof(original)));
        CHECK(!w->document->item[3].overview_category && !w->document->item[4].overview_category);
        if(bad>=2u && bad<=10u)CHECK(mpwo_apply_diagnostic.index==1u && mpwo_apply_diagnostic.completed==1u);
        if(bad==6u)CHECK(mpwo_apply_diagnostic.numeric_valid && mpwo_apply_diagnostic.numeric_value==4u);
        if(bad==7u)CHECK(mpwo_apply_diagnostic.numeric_valid && mpwo_apply_diagnostic.numeric_value==3u && mpwo_apply_diagnostic.plain_length==2u);
        if(bad==8u)CHECK(!mpwo_apply_diagnostic.numeric_valid);
        if(bad==10u)CHECK(mpwo_apply_diagnostic.after==6u);
        if(bad==11u)CHECK(mpwo_apply_diagnostic.completed==2u && mpwo_apply_diagnostic.after==5u);
        unsigned spoken=speech.count;CHECK(step(w,0)==MPW_HANDLED && speech.count==spoken && overview_posts==1u);
        CHECK(step(w,NAV_FIRST)==MPW_HANDLED && speech.count==spoken+1u && overview_posts==1u && !start_posts);
    }
    uint32_t numeric=99u;
    CHECK(!mpwo_diagnostic_number(L"",&numeric) && !mpwo_diagnostic_number(L"-1",&numeric));
    CHECK(mpwo_diagnostic_number(L"4294967295",&numeric) && numeric==UINT32_MAX);
    CHECK(!mpwo_diagnostic_number(L"4294967296",&numeric) && !mpwo_diagnostic_number(L"00000000000",&numeric));
}
/* Przerwanie własnej prezentacji nie kasuje mailboxa, nie publikuje partial
 * names i nie uruchamia żadnej akcji gry. Powtórzenie wymaga jawnego przycisku. */
static void overview_input_and_retry(MpWorkspace *w) {
    const int exits[3]={NAV_AREA_NEXT,NAV_AREA_PREV,NAV_BACK};
    for(unsigned i=0;i<3u;++i) {
        reset(w);overview_begin_fixture(w);ULONG_PTR serial=w->serial;
        unsigned scan=snapshots,read=overview_snapshots;int tree_selection=(int)tree.selection;
        CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->pending && !w->overview_cancelled && !w->content_position);
        CHECK(overview_posts==1u && !start_posts && !content_posts && !tab_reads);
        CHECK(step(w,exits[i])==MPW_HANDLED && w->pending && w->pending_overview && w->serial==serial);
        unsigned expected=i==0u?MPW_BUTTONS:i==1u?MPW_TABS:MPW_TREE;
        CHECK(w->area==expected && w->overview_cancelled && !w->overview_preparing && !w->overview_cached && !w->overview_ready);
        CHECK(wcsstr(speech.last,L"Przerwano przygotowywanie")!=NULL && !gate);
        unsigned notices=speech.count;
        CHECK(step(w,0)==MPW_HANDLED && speech.count==notices && w->pending && overview_posts==1u);
        CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending && w->serial==serial && w->area==expected);
        CHECK(wcsstr(speech.last,L"Oczekiwanie na zakończenie wysłanego odczytu")!=NULL);
        CHECK(snapshots==scan && overview_snapshots==read && (int)tree.selection==tree_selection && !start_posts && !content_posts);
        overview_complete_fixture(w,FALSE);
        CHECK(w->overview_next==0u && !w->overview_name[0][0] && !w->overview_name[1][0] && !w->overview_preparing);
        CHECK(w->area==expected && !w->pending && w->overview_attempted && !w->overview_cancelled);
        CHECK(step(w,0)==MPW_HANDLED && w->announced && w->area==expected && overview_posts==1u);
    }
    const int waiting[6]={NAV_PREVIOUS,NAV_NEXT,NAV_FIRST,NAV_LAST,NAV_LEFT,NAV_RIGHT};
    for(unsigned key=0;key<6u;++key) {
        reset(w);overview_begin_fixture(w);ULONG_PTR serial=w->serial;
        CHECK(step(w,waiting[key])==MPW_HANDLED && w->pending && w->serial==serial && !w->overview_cancelled);
        CHECK(w->area==MPW_CONTENT && !w->content_position && overview_posts==1u && !start_posts && !content_posts && !tab_reads);
        CHECK(wcsstr(speech.last,L"Enter i strzałki nie uruchamiają akcji gry")!=NULL);
    }
    /* Między partiami można przerwać bez wysłania następnego read. */
    reset(w);overview_begin_fixture(w);mco_job.ready=TRUE;mco_job.completed=1u;
    wcscpy(mco_job.name[0],L"Reformy");int result=ACT_MAP_OVERVIEW_READ;mpw_result(w,&result,&speech);
    CHECK(!result && !w->pending && w->overview_next==1u && w->overview_preparing);
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_TABS && !w->overview_preparing && overview_posts==1u);
    CHECK(!w->overview_cached && w->overview_name[0][0] && w->overview_attempted);
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_CONTENT);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && overview_posts==1u);
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->content_position==3u && w->readable);
    CHECK(wcsstr(speech.last,L"Ponów odczyt podpisów liczników")!=NULL);
    ULONG_PTR old_serial=w->serial;
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending && w->pending_overview && w->serial!=old_serial);
    CHECK(overview_posts==2u && w->overview_next==0u && !w->overview_name[0][0] && !w->overview_cancelled);
    CHECK(wcsstr(speech.last,L"Przygotowywanie podpisów liczników")!=NULL);
    overview_complete_fixture(w,FALSE);CHECK(step(w,0)==MPW_HANDLED && w->overview_cached && w->document->count==5u);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && overview_posts==2u && !w->pending);
    /* Błąd nie powoduje kolejnego begin podczas idle; jawne retry jest nowe. */
    reset(w);overview_begin_fixture(w);result=ACT_STATE_REJECTED;mpw_result(w,&result,&speech);
    unsigned notices=speech.count;
    CHECK(step(w,0)==MPW_HANDLED && speech.count==notices && overview_posts==1u);
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->readable);
    old_serial=w->serial;CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->serial!=old_serial && overview_posts==2u && w->pending);
    overview_complete_fixture(w,FALSE);CHECK(step(w,0)==MPW_HANDLED && w->overview_cached);
    /* Fresh refresh/source/locale/model odmowa nie staje się obejściem. */
    for(unsigned invalid=0;invalid<6u;++invalid) {
        reset(w);overview_begin_fixture(w);result=ACT_STATE_REJECTED;mpw_result(w,&result,&speech);
        CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->readable && w->content_position==3u);
        if(invalid==0u)snapshot_ok=FALSE;
        else if(invalid==1u)source.loaded=FALSE;
        else if(invalid==2u)overview_locale_ok=FALSE;
        else if(invalid==3u)overview_snapshot_ok=FALSE;
        else if(invalid==4u){page=MPP_DESCRIPTION;native_page=native_enum[page];}
        else {++selected_country;doc.selected_country=selected_country;}
        CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->pending && !w->overview_preparing && overview_posts==1u);
        CHECK(wcsstr(speech.last,L"Nie potwierdzono świeżych danych")!=NULL && !start_posts && !content_posts);
        notices=speech.count;CHECK(step(w,0)==MPW_HANDLED && speech.count==notices && overview_posts==1u);
    }
    /* Pusta lista podstawowa nadal nazywa terminalny marker przyciskiem. */
    reset(w);item_count=0u;omitted_count=2u;overview_snapshot_ok=FALSE;ready(w,MPW_CONTENT);
    CHECK(w->content_position==0u && w->readable && wcsstr(speech.last,L"Ponów odczyt podpisów liczników")!=NULL);
    CHECK(!posts && !start_posts && !content_posts);
    /* Foreground/pause nigdy nie konsumują mapowego klawisza jako retry. */
    for(unsigned loss=0;loss<2u;++loss) {
        reset(w);overview_begin_fixture(w);ULONG_PTR serial=w->serial;
        if(loss)paused=TRUE;else focused=FALSE;
        mpw_invalidate(w);unsigned takes_before=takes;notices=speech.count;
        CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && !gate && !queued && takes==takes_before && speech.count==notices);
        CHECK(w->pending && w->pending_overview && w->overview_cancelled && w->serial==serial && w->area==MPW_CONTENT);
        overview_complete_fixture(w,FALSE);focused=TRUE;paused=FALSE;
        CHECK(step(w,0)==MPW_HANDLED && !w->overview_cached && !w->overview_preparing && overview_posts==1u);
    }
}
static void pending_naming_refuses_exit(MpWorkspace *w) {
    for(unsigned i=0;i<3u;++i) {
        reset(w);ready(w,MPW_TREE);countries.naming=TRUE;countries.pending=TRUE;
        unsigned before=takes,original_posts=posts;int action=i==0?NAV_AREA_NEXT:i==1?NAV_AREA_PREV:NAV_BACK;
        CHECK(step(w,action)==MPW_HANDLED && takes==before+1u && countries.naming && countries.pending && !countries.cancelled_naming);
        CHECK(w->area==MPW_TREE && countries.open && !countries.exit_action && !countries.area_request && posts==original_posts);
        CHECK(wcsstr(speech.last,L"Lista krajów jest zajęta")!=NULL);
        CHECK(step(w,0)==MPW_HANDLED && w->area==MPW_TREE && !countries.exit_action &&
              countries.pending && countries.naming && !countries.cancelled_naming && posts==original_posts);
        CHECK(tree.selection==7u && tree.expanded==0x25u && countries.tree==&tree);
        /* After transport completion there is no queued exit to replay. */
        countries.pending=FALSE;countries.naming=FALSE;
        CHECK(step(w,0)==MPW_HANDLED && w->area==MPW_TREE && !countries.naming && !countries.pending && !countries.exit_action && posts==original_posts);
        CHECK(tree.selection==7u && tree.expanded==0x25u);
        CHECK(step(w,action)==MPW_LEAVE_LIST && countries.exit_action==action && w->area==MPW_TREE && countries.open);
        list_close_ack_fixture(w);CHECK(!countries.open && w->area==(i==0?MPW_TABS:MPW_BUTTONS));
    }
}
static void content_begin_fixture(MpWorkspace *w) {
    page=MPP_CONTENT;native_page=native_enum[MPP_CONTENT];ready(w,MPW_CONTENT);
    CHECK(w->document && w->document->loaded && w->document->layout.selected_tab==MPP_CONTENT);
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==1u && w->readable && !content_posts);
    CHECK(step(w,NAV_RIGHT)==MPW_HANDLED && w->pending && w->content.pending && !w->content.awaiting);
    CHECK(content_posts==1u && !w->pending_overview && !w->pending_start && posts==1u);
    CHECK(w->content.serial==content_job_serial && w->content.desired && !w->awaiting);
}
static void content_dispatch_fixture(MpWorkspace *w) {
    int result=ACT_MAP_CONTENT_CATEGORY;unsigned before=content_results;
    mpw_result(w,&result,&speech);
    CHECK(!result && !w->pending && !w->content.pending && w->content.awaiting && !w->awaiting);
    CHECK(content_results==before+1u && w->content.deadline==ticks+3000u);
}
static void content_routing(MpWorkspace *w) {
    reset(w);int unrelated=ACT_MAP_CONTENT_CATEGORY;mpw_result(w,&unrelated,&speech);
    CHECK(unrelated==ACT_MAP_CONTENT_CATEGORY && !content_results && !w->content.awaiting);
    page=MPP_CONTENT;native_page=native_enum[MPP_CONTENT];ready(w,MPW_CONTENT);
    CHECK(w->content.bookmark && step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==1u);
    page=MPP_COUNTRY_INFO;native_page=native_enum[MPP_COUNTRY_INFO];w->announced=FALSE;
    CHECK(step(w,0)==MPW_HANDLED && !w->content.bookmark && !w->content_position && !posts);
    reset(w);content_begin_fixture(w);
    unsigned before_takes=takes,before_snapshots=snapshots,before_posts=posts;
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->pending && w->content.pending &&
          takes==before_takes && snapshots==before_snapshots && posts==before_posts && w->area==MPW_CONTENT);
    /* Wynik konsumuje tylko właściciel kategorii. Zwykły callback ani stan
     * panelu nie przełączają go w oczekiwanie tabów albo Podsumowania. */
    content_dispatch_fixture(w);
    CHECK(step(w,0)==MPW_HANDLED && w->content.awaiting && !w->announced &&
          snapshots==before_snapshots && posts==before_posts && content_acks==1u);
    content_ack_ready=TRUE;content_expanded=TRUE;item_count=4u;
    CHECK(step(w,0)==MPW_HANDLED && !w->content.awaiting && !w->content.refresh_ready && !w->pending);
    CHECK(snapshots==before_snapshots+1u && w->document->count==4u && w->content_position==1u &&
          wcsstr(speech.last,L"Kategoria rozwinięta")!=NULL && posts==before_posts && w->announced && w->content.announced);
    unsigned confirmation_calls=speech.count,confirmation_reads=item_reads;
    for(unsigned idle=0;idle<3u;++idle)
        CHECK(step(w,0)==MPW_HANDLED && w->announced && gate && speech.count==confirmation_calls && item_reads==confirmation_reads &&
              snapshots==before_snapshots+1u && wcsstr(speech.last,L"Kategoria rozwinięta")!=NULL);
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==2u && w->readable && posts==before_posts);
    CHECK(speech.count==confirmation_calls+1u && wcsstr(speech.last,L"Linia 2")!=NULL);
    CHECK(step(w,NAV_PREVIOUS)==MPW_HANDLED && w->content_position==1u);
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending && w->content.pending && !w->content.desired && content_posts==2u);
    content_dispatch_fixture(w);content_expanded=FALSE;item_count=3u;
    CHECK(step(w,0)==MPW_HANDLED && !w->content.awaiting && w->document->count==3u &&
          w->content_position==1u && wcsstr(speech.last,L"Kategoria zwinięta")!=NULL && content_posts==2u);
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->pending && w->content.pending && w->content.desired && content_posts==3u);
    content_dispatch_fixture(w);content_expanded=TRUE;item_count=4u;
    CHECK(step(w,0)==MPW_HANDLED && w->announced && !w->content.awaiting && w->document->count==4u && content_posts==3u);
    /* Świeży ACK bez świeżych wpisów nie publikuje potwierdzonej listy. */
    reset(w);content_begin_fixture(w);content_dispatch_fixture(w);
    content_ack_ready=content_expanded=TRUE;content_refresh_ok=FALSE;
    CHECK(step(w,0)==MPW_HANDLED && !w->content.awaiting && !w->content.refresh_ready && !w->content.readable &&
          wcsstr(speech.last,L"nie potwierdzono jej bieżących wpisów")!=NULL && content_posts==1u);
    confirmation_calls=speech.count;confirmation_reads=item_reads;before_snapshots=snapshots;
    CHECK(w->announced && w->content.announced);
    for(unsigned idle=0;idle<3u;++idle)
        CHECK(step(w,0)==MPW_HANDLED && gate && speech.count==confirmation_calls && item_reads==confirmation_reads && snapshots==before_snapshots &&
              wcsstr(speech.last,L"nie potwierdzono jej bieżących wpisów")!=NULL);
    /* Przekazanie Tab/ShiftTab/Escape jest jednorazowe, także w ACK wait. */
    for(unsigned action_index=0;action_index<3u;++action_index) {
        reset(w);content_begin_fixture(w);content_dispatch_fixture(w);
        int action=action_index==0?NAV_AREA_NEXT:action_index==1?NAV_AREA_PREV:NAV_BACK;
        before_takes=takes;before_posts=posts;unsigned before_acks=content_acks;
        CHECK(step(w,action)==MPW_HANDLED && takes==before_takes+1u && !w->content.awaiting &&
              !w->content.area_request && w->changed && !w->announced && posts==before_posts);
        unsigned expected_area=action_index==0?MPW_BUTTONS:action_index==1?MPW_TABS:MPW_TREE;
        CHECK(w->area==expected_area && tree.selection==7u && tree.expanded==0x25u);
        content_ack_ready=content_expanded=TRUE;
        CHECK(step(w,0)==MPW_HANDLED && w->area==expected_area && w->announced &&
              takes==before_takes+1u && content_acks==before_acks && posts==before_posts);
    }
    /* Pause/fokus przerywa intent, nie gubi jeszcze nieodebranego wyniku. */
    for(unsigned loss=0;loss<2u;++loss) {
        reset(w);content_begin_fixture(w);ULONG_PTR own_serial=w->content.serial;
        if(loss)paused=TRUE;else focused=FALSE;mpw_invalidate(w);
        CHECK(w->pending && w->content.pending && w->content.cancelled && w->content.serial==own_serial);
        int result=ACT_MAP_CONTENT_CATEGORY;mpw_result(w,&result,&speech);
        CHECK(!result && !w->pending && !w->content.pending && !w->content.awaiting && !w->content.cancelled);
        focused=TRUE;paused=FALSE;content_ack_ready=content_expanded=TRUE;item_count=4u;
        before_posts=posts;CHECK(step(w,0)==MPW_HANDLED && w->announced && !w->content.awaiting &&
              content_acks==0u && posts==before_posts && wcsstr(speech.last,L"Kategoria rozwinięta")==NULL);
    }
    for(unsigned bad=0;bad<5u;++bad) {
        reset(w);content_begin_fixture(w);content_dispatch_fixture(w);content_ack_ready=content_expanded=TRUE;
        if(bad==0)++content_job_serial;
        if(bad==1)++source.identity;
        if(bad==2)++doc.owner;
        if(bad==3) {++selected_country;doc.selected_country=selected_country;}
        if(bad==4)content_state_ok=FALSE;
        before_snapshots=snapshots;before_posts=posts;
        CHECK(step(w,0)==MPW_HANDLED && w->content.awaiting && snapshots==before_snapshots && posts==before_posts);
        ticks=w->content.deadline;
        CHECK(step(w,0)==MPW_HANDLED && !w->content.awaiting && !w->pending && posts==before_posts &&
              wcsstr(speech.last,L"trzech sekund")!=NULL);
    }
    /* Błędny kod jest konsumowany, lecz nie podszywa się pod zmianę strony. */
    reset(w);content_begin_fixture(w);int result=ACT_MENU_DISPATCHED;mpw_result(w,&result,&speech);
    CHECK(!result && !w->pending && !w->content.pending && !w->content.awaiting && !w->awaiting && content_results==1u);
    before_posts=posts;CHECK(step(w,0)==MPW_HANDLED && w->announced && posts==before_posts && !content_acks);
}
static void content_notice_idle(MpWorkspace *w) {
    reset(w);page=MPP_CONTENT;native_page=native_enum[MPP_CONTENT];ready(w,MPW_CONTENT);
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==1u);
    content_request_ok=FALSE;unsigned calls=speech.count,reads=item_reads,scans=snapshots;DWORD before_ticks=ticks;
    CHECK(step(w,NAV_RIGHT)==MPW_HANDLED && w->announced && w->content.announced &&
          !w->pending && !w->content.pending && speech.count==calls+1u && !posts);
    CHECK(wcsstr(speech.last,L"Akcji nie ponawiam automatycznie.")!=NULL);
    for(unsigned idle=0;idle<5u;++idle)
        CHECK(step(w,0)==MPW_HANDLED && gate && w->announced && speech.count==calls+1u && item_reads==reads && snapshots==scans &&
              ticks==before_ticks && !posts && wcsstr(speech.last,L"Akcji nie ponawiam automatycznie.")!=NULL);
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==2u && speech.count==calls+2u && wcsstr(speech.last,L"Linia 2")!=NULL);
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_BUTTONS && !w->announced);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && speech.count==calls+3u && wcsstr(speech.last,L"Przyciski")!=NULL);
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_CONTENT && !w->announced);
    CHECK(step(w,0)==MPW_HANDLED && w->announced && speech.count==calls+4u && wcsstr(speech.last,L"Treść zakładki")!=NULL && !posts);
    for(unsigned failure=0;failure<2u;++failure) {
        reset(w);content_begin_fixture(w);calls=speech.count;
        if(!failure) {int result=ACT_STATE_REJECTED;mpw_result(w,&result,&speech);CHECK(!result && !w->pending);}
        else {content_dispatch_fixture(w);ticks=w->content.deadline;CHECK(step(w,0)==MPW_HANDLED && !w->content.awaiting);}
        CHECK(w->announced && w->content.announced && speech.count==calls+1u && wcsstr(speech.last,L"Nie potwierdzono")!=NULL);
        reads=item_reads;scans=snapshots;calls=speech.count;
        for(unsigned idle=0;idle<3u;++idle)
            CHECK(step(w,0)==MPW_HANDLED && gate && speech.count==calls && item_reads==reads && snapshots==scans && posts==1u);
        CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==2u && speech.count==calls+1u && wcsstr(speech.last,L"Linia 2")!=NULL && posts==1u);
    }
}
static void lobby_extra_toolbar(MpWorkspace *w) {
    reset(w);ready(w,MPW_BUTTONS);
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->button_position==MPW_BUTTON_BACK);
    CHECK(step(w,NAV_PREVIOUS)==MPW_HANDLED && w->button_position==MPW_BUTTON_RULES);
    CHECK(step(w,NAV_ACTIVATE)==MPW_OPEN_RULES && !posts && !start_posts);
    CHECK(step(w,NAV_FIRST)==MPW_HANDLED && !w->button_position);
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->button_position==MPW_BUTTON_LIST);
    for(unsigned i=0;i<3u;++i) {
        CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->button_position==MPW_BUTTON_RANDOM+i && w->readable);
        CHECK(step(w,NAV_ACTIVATE)==(int)(MPW_RANDOM+i) && !posts && !start_posts);
    }
    w->extra_armed=TRUE;
    CHECK(step(w,NAV_BACK)==MPW_HANDLED && w->extra_cancel && w->area==MPW_BUTTONS && !w->changed);
    w->extra_armed=FALSE;
    CHECK(step(w,NAV_BACK)==MPW_HANDLED && !w->extra_cancel && w->area==MPW_TREE && w->changed && !posts);
}
static void country_presentation_toolbar(MpWorkspace *w) {
    reset(w);ready(w,MPW_BUTTONS);w->button_position=MPW_BUTTON_LIST;w->announced=FALSE;
    CHECK(step(w,0)==MPW_HANDLED && wcsstr(speech.last,L"płaska lista") && !posts && !start_posts);
    CHECK(step(w,NAV_TOGGLE)==MPW_HANDLED && countries.tree_mode && !countries.open && w->changed);
    CHECK(!w->readable && (!w->document || !w->document->loaded));
    CHECK(gate_mode==0 && wcsstr(speech.last,L"drzewo") && !posts && !start_posts);
    CHECK(step(w,0)==MPW_HANDLED && gate_mode==INPUT_MODE_MAP_LIST_BUTTON);
    CHECK(step(w,NAV_ACTIVATE)==MPW_OPEN_LIST && !posts && !start_posts);
    w->area=MPW_BUTTONS;w->announced=TRUE;w->button_position=MPW_BUTTON_LIST;
    CHECK(step(w,NAV_TOGGLE)==MPW_HANDLED && !countries.tree_mode && wcsstr(speech.last,L"płaska lista"));
    CHECK(!posts && !start_posts);
    w->button_position=MPW_BUTTON_RULES;w->announced=TRUE;
    CHECK(step(w,NAV_TOGGLE)==MPW_HANDLED && !countries.tree_mode && !posts && !start_posts);
}
/* This fixture tests only local routing; actual member/source/path and
 * non-TEXT reading belong to the separate real-memory Diplomacy fixture. */
static void diplomacy_local_routing(MpWorkspace *w) {
    reset(w);page=MPP_DIPLOMACY;native_page=native_enum[page];diplomacy_fixture=TRUE;
    ready(w,MPW_CONTENT);
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==1u && w->readable);
    CHECK(wcsstr(speech.last,L"Relacja 1") && !posts && !content_posts && !start_posts);
    unsigned calls=speech.count;
    for(unsigned i=0;i<2u;++i) {
        CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && w->content_position==1u &&
              !w->pending && !w->awaiting && !posts && !content_posts && !start_posts);
        CHECK(speech.count==calls+i+1u && wcsstr(speech.last,L"Alt+T") &&
              wcsstr(speech.last,L"Pozycja odczytowa"));
    }
    CHECK(step(w,NAV_LAST)==MPW_HANDLED && w->content_position==2u);
    CHECK(step(w,NAV_AREA_NEXT)==MPW_HANDLED && w->area==MPW_BUTTONS);
    CHECK(step(w,0)==MPW_HANDLED && w->announced);
    CHECK(step(w,NAV_AREA_PREV)==MPW_HANDLED && w->area==MPW_CONTENT);
    CHECK(step(w,0)==MPW_HANDLED && w->content_position==2u && w->readable &&
          wcsstr(speech.last,L"Relacja 2"));
    CHECK(!posts && !content_posts && !start_posts);
    CHECK(step(w,NAV_BACK)==MPW_HANDLED && w->area==MPW_TREE && w->changed &&
          !w->pending && !posts && !content_posts && !start_posts);
    /* A refused reading never falls through to a native action on Enter. */
    reset(w);page=MPP_DIPLOMACY;native_page=native_enum[page];diplomacy_fixture=TRUE;
    ready(w,MPW_CONTENT);item_ok[1]=FALSE;
    CHECK(step(w,NAV_NEXT)==MPW_HANDLED && w->content_position==1u && !w->readable);
    CHECK(step(w,NAV_ACTIVATE)==MPW_HANDLED && !w->pending && !w->awaiting &&
          !posts && !content_posts && !start_posts);
}
int main(void) {
    MpWorkspace workspace={0};reset(&workspace);cycle(&workspace);
    reset(&workspace);tree_handoff(&workspace);reset(&workspace);transport(&workspace);
    reset(&workspace);errors_and_back(&workspace);reset(&workspace);omitted_category_information(&workspace);
    reset(&workspace);unreadable_position_isolated(&workspace);
    reset(&workspace);start_confirmation(&workspace);mpw_clear(&workspace);
    pending_tree_validation_handoff(&workspace);mpw_clear(&workspace);
    overview_lifecycle(&workspace);overview_committed_cache(&workspace);overview_publication_diagnostics(&workspace);
    overview_input_and_retry(&workspace);mpw_clear(&workspace);
    pending_naming_refuses_exit(&workspace);mpw_clear(&workspace);
    content_routing(&workspace);mpw_clear(&workspace);
    content_notice_idle(&workspace);mpw_clear(&workspace);
    lobby_extra_toolbar(&workspace);mpw_clear(&workspace);
    country_presentation_toolbar(&workspace);mpw_clear(&workspace);
    diplomacy_local_routing(&workspace);mpw_clear(&workspace);
    CHECK(!workspace.document && !workspace.initialized && !workspace.pending && !workspace.content.bookmark);
    printf("map_workspace_selftest: %u checks PASS; native_calls=0 game_start=0\n",checks);return 0;
}
