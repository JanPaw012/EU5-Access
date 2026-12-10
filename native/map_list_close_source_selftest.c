/* Real owned-memory source/Vars/MapDocument regression across native List
 * hiding. The state readers and map_list_close.inc are production code.
 * Transport, button binding, strict surface and typed selection have their
 * own fixtures and are explicit service boundaries here. No EU5, native
 * callback/event, private text, input, process writes or campaign start.
 * The 4020 -> 4028 list-box case is a synthetic regression for the separately
 * measured V38 CLOSED/source proof (lobby-list-close-state-33392-...-v38).
 * Fixture success itself is not a native-event, runtime or NVDA result. */
#define EU5ACCESS_MAP_LIST_CLOSE
#define MAP_COUNTRY_CONTENT_SELFTEST_FIXTURE_ONLY
#include "map_country_content_selftest.c"
#undef EU5ACCESS_MAP_LIST_CLOSE

static MpCountrySelection mlcs_selected;
static uintptr_t mlcs_country;
static BOOL mlcs_focused=TRUE,mlcs_strict=TRUE;
static unsigned mlcs_selection_reads,mlcs_selection_change_after,mlcs_posts;
static BOOL mlcs_foreground(void) {return mlcs_focused;}
static BOOL mlcs_pending(void) {return TRUE;} /* No action can be admitted. */
static BOOL mlcs_selection(const MapDocument *doc,MpCountrySelection *out,uintptr_t *country) {
    if(!doc || !out || !country || !mp_document_current(doc))return FALSE;
    *out=mlcs_selected;*country=mlcs_country;
    if(++mlcs_selection_reads==mlcs_selection_change_after)mlcs_selected.fullref^=0x01000000u;
    return TRUE;
}
static BOOL mlcs_surface(const MapDocument *doc,unsigned kind) {
    return mlcs_strict && (kind==MP_BACK || kind==MP_LIST) && mp_document_current(doc);
}
static BOOL mlcs_thread_ready(LONG generation) {(void)generation;return FALSE;}
static BOOL mlcs_binding(const MapLayout *layout,unsigned kind,MpButtonBinding *out) {
    (void)layout;(void)kind;(void)out;return FALSE;
}
static BOOL mlcs_binding_matches(const MpButtonBinding *a,const MpButtonBinding *b) {(void)a;(void)b;return FALSE;}
static BOOL mlcs_pick_surface(const MapDocument *doc) {(void)doc;return FALSE;}
static BOOL mlcs_request_matches(const ActivationRequest *r,const MapDocument *doc) {(void)r;(void)doc;return FALSE;}
static unsigned mlcs_freshness(const ActivationRequest *r) {(void)r;return 1u;}
static BOOL mlcs_discover(Found *out) {(void)out;return FALSE;}
static BOOL mlcs_roots(const Found *found) {(void)found;return FALSE;}
static BOOL mlcs_dialogs(const Found *found) {(void)found;return FALSE;}
static BOOL mlcs_post(HMODULE self,const ActivationRequest *r,DWORD tick) {
    (void)self;(void)r;(void)tick;++mlcs_posts;return FALSE;
}
static void mlcs_log(const WCHAR *reason,const ActivationRequest *r,const OkBinding *binding,int result) {
    (void)reason;(void)r;(void)binding;(void)result;
}
/* Only the Close module uses these service substitutes. In particular,
 * mp_snapshot, mp_document_current, mp_path_node, mp_vars_sample and every
 * mp_country_source/member read still inspect the real fixture memory. */
#define own_window_foreground mlcs_foreground
#define ok_activation_pending mlcs_pending
#define mgr_selection mlcs_selection
#define mp_surface_ready mlcs_surface
#define mp_country_name_thread_ready mlcs_thread_ready
#define mp_button_binding_sample mlcs_binding
#define mp_binding_matches mlcs_binding_matches
#define mp_list_close_pick_surface_ready mlcs_pick_surface
#define mp_request_matches mlcs_request_matches
#define activation_freshness_reason mlcs_freshness
#define discover_gui_dialogs_from_roots mlcs_discover
#define gui_roots_match_found mlcs_roots
#define tool_dialogs_empty mlcs_dialogs
#define post_activation mlcs_post
#define activation_log mlcs_log
#include "map_list_close.inc"
#undef own_window_foreground
#undef ok_activation_pending
#undef mgr_selection
#undef mp_surface_ready
#undef mp_country_name_thread_ready
#undef mp_button_binding_sample
#undef mp_binding_matches
#undef mp_list_close_pick_surface_ready
#undef mp_request_matches
#undef activation_freshness_reason
#undef discover_gui_dialogs_from_roots
#undef gui_roots_match_found
#undef tool_dialogs_empty
#undef post_activation
#undef activation_log

static const uint32_t mlcs_open_flags[7]={0x6020u,0x4020u,0x4020u,0x4000u,0x4020u,0x4020u,0x4020u};
static const uint32_t mlcs_closed_flags[7]={0x6020u,0x4020u,0x4038u,0x4008u,0x4028u,0x4028u,0x4028u};
static void mlcs_set_flags(MpcFixture *f,const uint32_t flags[7]) {
    for(unsigned i=0u;i<7u;++i)ngl_word(mpf_node(&f->map,MPP_RIGHT_PANEL+i),0xD8u,flags[i]);
}
static void mlcs_open(MpcFixture *f) {
    unsigned char *entry=f->map.vars_entries[7];
    entry[4]=1u;fixture_pdx(entry+8u,"tab");fixture_pdx(entry+24u,"country_list");
    f->map.game_lobby[0x528]=1u;ngl_word(f->map.game_lobby,0x520u,1u);
    mlcs_set_flags(f,mlcs_open_flags);ngl_word(f->box,0xD8u,0x4020u);
}
static void mlcs_close(MpcFixture *f) {
    f->map.vars_entries[7][4]=0u;ngl_word(f->map.game_lobby,0x520u,0u);
    uint32_t generation=0;memcpy(&generation,f->map.game_lobby+0x508u,4u);
    ngl_word(f->map.game_lobby,0x508u,generation+1u);
    mlcs_set_flags(f,mlcs_closed_flags);ngl_word(f->box,0xD8u,0x4028u);
}
static void mlcs_init(MpcFixture *f,MapDocument *open) {
    mpc_init(f);mlcs_open(f);
    mlcs_focused=mlcs_strict=TRUE;mlcs_selection_reads=mlcs_selection_change_after=mlcs_posts=0u;
    navigation_paused=activation_disabled=0;pause_generation=7;
    ZeroMemory(&mlcs_selected,sizeof(mlcs_selected));
    mlcs_selected.provider=(uintptr_t)f->source;mlcs_selected.fullref=0x01000000u;
    mlcs_country=(uintptr_t)f->country[1];
    ZeroMemory(&mpl_close_job,sizeof(mpl_close_job));
    CHECK(mp_snapshot(open) && open->list_known && open->list_visible && open->vars.known && open->vars.selected);
    for(unsigned i=0u;i<7u;++i)CHECK(open->layout.path[MPP_RIGHT_PANEL+i].flags==mlcs_open_flags[i]);
    mpl_close_job.document=*open;mpl_close_job.selection=mlcs_selected;mpl_close_job.country=mlcs_country;
    mpl_close_job.generation=pause_generation;mpl_close_job.serial=19u;
    CHECK(mp_country_source_header_read(open,&mpl_close_job.header));
    CHECK(mpl_close_job.header.list_box.flags==0x4020u);
}
static void mlcs_closed_document(MpcFixture *f,MapDocument *closed) {
    (void)f;CHECK(mp_snapshot(closed));
    CHECK(closed->loaded && closed->list_known && !closed->list_visible && closed->vars.known && !closed->vars.selected);
    for(unsigned i=0u;i<7u;++i)CHECK(closed->layout.path[MPP_RIGHT_PANEL+i].flags==mlcs_closed_flags[i]);
}
static void mlcs_changed_source_requires_full_reload(MpcFixture *f,MpCountrySource *old,MpCountrySource *fresh) {
    MapDocument open={0},closed={0};MpCountrySourceHeader header={0},normalized={0};
    mlcs_init(f,&open);CHECK(mp_country_source_load(&open,old));
    CHECK(mp_country_source_header_current(&open,old) && mp_country_member_current(&open,old,1u));
    CHECK(!mpl_close_confirmed(&open,mpl_close_job.serial) && !mpl_closed_ready(&open));
    mlcs_close(f);mlcs_closed_document(f,&closed);
    CHECK(closed.vars.generation==open.vars.generation+1u && !mp_document_current(&open));
    memset(&header,0xCC,sizeof(header));
    CHECK(!mp_country_source_header_read(&open,&header) && ngl_zero(&header,sizeof(header)));
    CHECK(!mp_country_source_header_current(&closed,old) && !mp_country_member_current(&closed,old,1u));
    CHECK(old->list_box.flags==0x4020u); /* Refusal cannot patch the old cache. */
    CHECK(mp_country_source_header_read(&closed,&header) && header.list_box.flags==0x4028u);
    CHECK(memcmp(&header,&mpl_close_job.header,sizeof(header))!=0 && !mpl_close_header_current(&closed));
    normalized=mpl_close_job.header;normalized.list_box.flags=header.list_box.flags;
    CHECK(!memcmp(&normalized,&header,sizeof(header))); /* Exact cause in this fixture. */
    CHECK(mpl_close_confirmed(&closed,mpl_close_job.serial) && mpl_closed_ready(&closed));
    CHECK(!mpl_close_confirmed(&open,mpl_close_job.serial) && !mpl_close_confirmed(&closed,mpl_close_job.serial+1u));
    mpc_prefix_tracking_reset();CHECK(mp_country_source_load(&closed,fresh));
    CHECK(fresh->loaded && fresh->list_box.flags==0x4028u && mpc_member_prefix_reads==4u);
    CHECK(!memcmp(fresh,&header,sizeof(header)) &&
          !memcmp(&fresh->country[1],&old->country[1],sizeof(fresh->country[1])));
    CHECK(mp_country_source_header_current(&closed,fresh) && mp_country_member_current(&closed,fresh,1u));
    CHECK(!mp_country_source_header_current(&closed,old) && !mlcs_posts && !ngl_private_reads && !mpc_prefix_overreads);
}
static void mlcs_closed_requires_all_path_flags_and_vars(MpcFixture *f) {
    MapDocument open={0},closed={0};mlcs_init(f,&open);mlcs_close(f);mlcs_closed_document(f,&closed);
    for(unsigned i=0u;i<7u;++i) {
        ngl_word(mpf_node(&f->map,MPP_RIGHT_PANEL+i),0xD8u,mlcs_closed_flags[i]^0x40u);
        CHECK(mp_snapshot(&closed) && closed.loaded && !closed.list_known && closed.vars.known && !closed.vars.selected);
        CHECK(!mpl_close_confirmed(&closed,mpl_close_job.serial) && !mpl_closed_ready(&closed));
        ngl_word(mpf_node(&f->map,MPP_RIGHT_PANEL+i),0xD8u,mlcs_closed_flags[i]);
    }
    mlcs_closed_document(f,&closed);CHECK(mpl_close_confirmed(&closed,mpl_close_job.serial));
    unsigned char *entry=f->map.vars_entries[7];entry[4]=1u;
    ngl_word(f->map.game_lobby,0x520u,1u);
    CHECK(mp_snapshot(&closed) && !closed.list_known && closed.vars.selected);
    CHECK(!mpl_close_confirmed(&closed,mpl_close_job.serial) && !mpl_closed_ready(&closed));
    entry[4]=0u;ngl_word(f->map.game_lobby,0x520u,0u);mlcs_closed_document(f,&closed);
    CHECK(mpl_close_confirmed(&closed,mpl_close_job.serial) && mpl_closed_ready(&closed) && !mlcs_posts);
}
static void mlcs_physical_ack_is_not_source_readiness(MpcFixture *f,MpCountrySource *fresh) {
    MapDocument open={0},closed={0};MpCountrySourceHeader header={0};
    mlcs_init(f,&open);mlcs_close(f);mlcs_closed_document(f,&closed);
    f->record[0x3Cu]=0u; /* Hidden subtree no longer supplies its sort source. */
    CHECK(!mp_country_source_header_read(&closed,&header) && ngl_zero(&header,sizeof(header)));
    memset(fresh,0xCC,sizeof(*fresh));
    CHECK(!mp_country_source_load(&closed,fresh) && ngl_zero(fresh,sizeof(*fresh)));
    CHECK(mpl_close_confirmed(&closed,mpl_close_job.serial) && mpl_closed_ready(&closed));
    f->record[0x3Cu]=1u;
    CHECK(mp_country_source_load(&closed,fresh) && fresh->loaded && fresh->list_box.flags==0x4028u);
    CHECK(mp_country_member_current(&closed,fresh,1u) && !mlcs_posts && !ngl_private_reads);
}
static void mlcs_selected_pin_and_environment(MpcFixture *f) {
    MapDocument open={0},closed={0};mlcs_init(f,&open);mlcs_close(f);mlcs_closed_document(f,&closed);
    mlcs_selected.fullref=0u;mlcs_country=(uintptr_t)f->country[0];
    CHECK(!mpl_close_confirmed(&closed,mpl_close_job.serial));
    CHECK(mpl_closed_ready(&closed)); /* Fresh AlreadyClosed has no former job. */
    mlcs_selected=mpl_close_job.selection;mlcs_country=mpl_close_job.country;
    mlcs_selection_reads=0u;mlcs_selection_change_after=1u;
    CHECK(!mpl_closed_ready(&closed));mlcs_selection_change_after=0u;
    mlcs_selected=mpl_close_job.selection;
    CHECK(mpl_close_confirmed(&closed,mpl_close_job.serial));
    ++pause_generation;CHECK(!mpl_close_confirmed(&closed,mpl_close_job.serial));--pause_generation;
    navigation_paused=1;CHECK(!mpl_close_confirmed(&closed,mpl_close_job.serial) && !mpl_closed_ready(&closed));navigation_paused=0;
    activation_disabled=1;CHECK(!mpl_close_confirmed(&closed,mpl_close_job.serial) && !mpl_closed_ready(&closed));activation_disabled=0;
    mlcs_focused=FALSE;CHECK(!mpl_close_confirmed(&closed,mpl_close_job.serial) && !mpl_closed_ready(&closed));mlcs_focused=TRUE;
    mlcs_strict=FALSE;CHECK(!mpl_close_confirmed(&closed,mpl_close_job.serial) && !mpl_closed_ready(&closed));mlcs_strict=TRUE;
    CHECK(mpl_close_confirmed(&closed,mpl_close_job.serial) && !mlcs_posts && !ngl_private_reads);
}
int main(void) {
    mpc_global_memory=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,0x70000u);CHECK(mpc_global_memory!=NULL);
    CHECK((uintptr_t)mpc_global_memory>0x8350000u);ngl_fixture_base=(uintptr_t)mpc_global_memory-0x8350000u;
    MpcFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    MpCountrySource *source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*source));CHECK(source!=NULL);
    mlcs_changed_source_requires_full_reload(f,&source[0],&source[1]);
    mlcs_closed_requires_all_path_flags_and_vars(f);
    mlcs_physical_ack_is_not_source_readiness(f,&source[1]);mlcs_selected_pin_and_environment(f);
    CHECK(!mlcs_posts && !ngl_private_reads && !mpc_prefix_overreads);
    SecureZeroMemory(source,2u*sizeof(*source));HeapFree(GetProcessHeap(),0,source);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    SecureZeroMemory(mpc_global_memory,0x70000u);HeapFree(GetProcessHeap(),0,mpc_global_memory);
    printf("map_list_close_source_selftest: %u checks PASS; actual_source=1 actual_vars=1 actual_close_ack=1 native_calls=0 posts=0\n",ngl_checks);
    return 0;
}
