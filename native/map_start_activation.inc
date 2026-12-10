#ifndef EU5ACCESS_MAP_START_ACTIVATION
#define EU5ACCESS_MAP_START_ACTIVATION
/* Single-player only. Dispatch the actual five-action button event, never
 * a fabricated Ready alone. Engine enabled is evaluated by the common HWND
 * actor through the complete mode predicate. Void dispatch is not an ACK. */
typedef struct MpStartJob {
    MapDocument document;
    MpCountrySource source;
    MpCountryPanelLayout layout;
    MpStartBinding binding;
    ULONG_PTR serial;
    WCHAR caption[256];
    unsigned char before_d3;
} MpStartJob;
static MpStartJob mps_job;
static ULONG_PTR mps_serial;
static BOOL mps_single_player(const MapDocument *doc) {
    uint32_t multiplayer=UINT32_MAX;unsigned char wait=255;uintptr_t view=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    /* Complete6F0000/ B9C060 and the GameLobby back-reference proved with
     * the exact wrappers. Host/wait/preparation variants are not allowed. */
    return doc && doc->loaded && doc->vars.type==375u &&
        read_exact(base+0x8393A80u,&multiplayer,4) && !multiplayer &&
        read_exact(doc->vars.model+0x9AAu,&wait,1) && !wait &&
        read_exact(doc->vars.model+0x18u,&view,8) && view==doc->layout.proof.model;
}
static BOOL mps_start_caption(const MapDocument *doc,WCHAR *out,unsigned capacity) {
    MpStartBinding first={0},after={0};WCHAR text[MPP_TEXT_CAPACITY]={0};BOOL empty=FALSE,ok=FALSE;
    if(!out || capacity<2u) return FALSE;out[0]=0;
    if(mps_single_player(doc) && mps_button_binding_sample(doc,&first) &&
       mpp_text_read(first.caption,text,&empty) && !empty && mpp_plain_public_text(text,MPP_TEXT_CAPACITY) &&
       wcslen(text)<capacity && mps_button_binding_sample(doc,&after) && mps_binding_matches(&first,&after)) {
        wcscpy(out,text);ok=TRUE;
    }
    SecureZeroMemory(text,sizeof(text));return ok;
}
static BOOL mps_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    MapDocument doc={0};MpCountryPanelLayout current={0};MpStartBinding binding={0};
    WCHAR caption[256]={0};
    if(!r || !r->menu_action || !r->map_action || !r->map_start_action || !r->confirmed ||
       r->map_panel_action || r->map_read_action || r->map_select_action ||
       r->map_read_serial!=mps_job.serial || wcscmp(r->label,L"Rozpoczęcie gry") ||
       !mp_snapshot(&doc) || memcmp(&doc,&mps_job.document,sizeof(doc)) || !mp_request_matches(r,&doc) ||
       !mps_single_player(&doc) || !mp_surface_ready(&doc,MP_BACK) ||
       !mpp_panel_layout(&doc,&mps_job.source,&current) || memcmp(&current,&mps_job.layout,sizeof(current)) ||
       !mps_button_binding_sample(&doc,&binding) || !mps_binding_matches(&binding,&mps_job.binding) ||
       !mps_start_caption(&doc,caption,256u) || wcscmp(caption,mps_job.caption) ||
       !mp_country_name_thread_ready(r->generation) || !activation_window_ready(r->window,r->thread) ||
       activation_modifiers() || !gui_roots_match_found(&r->found) || !tool_dialogs_empty(&r->found)) return FALSE;
    *button=binding.button;*context=doc.layout.proof.context;*root=doc.layout.proof.root;
    return *button==r->tester.ok_button && read_exact(*context+0xE0u,special,8) &&
        object_name_is(*special,"_tooltip_root_");
}
static BOOL request_mps_action(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                               const MpCountryPanelLayout *layout,const MpStartBinding *expected,
                               const WCHAR *expected_caption,BOOL confirmed,ULONG_PTR *serial) {
    ActivationRequest r={0};MpCountryPanelLayout current={0};MpStartBinding binding={0};
    WCHAR caption[256]={0};
    if(!confirmed || !serial || !source || !layout || !expected || !expected_caption || ok_activation_pending() ||
       !mps_single_player(doc) || !mp_surface_ready(doc,MP_BACK) || !mpp_panel_layout(doc,source,&current) ||
       memcmp(layout,&current,sizeof(current)) || !mps_button_binding_sample(doc,&binding) ||
       !mps_binding_matches(expected,&binding) || !mps_button_binding(doc) ||
       !mps_start_caption(doc,caption,256u) || wcscmp(caption,expected_caption)) return FALSE;
    SecureZeroMemory(&mps_job,sizeof(mps_job));mps_job.document=*doc;mps_job.source=*source;
    if(!read_exact(doc->layout.proof.model+0xD3u,&mps_job.before_d3,1) || mps_job.before_d3>1u) return FALSE;
    mps_job.layout=current;mps_job.binding=binding;mps_job.serial=++mps_serial;
    wcscpy(mps_job.caption,caption);
    if(!mps_job.serial)mps_job.serial=++mps_serial;
    const NgLobbyProof *p=&doc->layout.proof;
    r.menu_action=TRUE;r.map_action=TRUE;r.map_start_action=TRUE;r.confirmed=TRUE;r.map_kind=MP_LIST;
    r.map_read_serial=mps_job.serial;r.entry_id=114u;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=doc->layout.back;r.map_tab=doc->layout.tab;r.map_list=doc->layout.list;r.map_game_lobby=doc->vars.model;
    r.tester.ok_button=binding.button;wcscpy(r.label,L"Rozpoczęcie gry");
    if(!discover_gui_dialogs_from_roots(&r.found) || !gui_roots_match_found(&r.found) ||
       !tool_dialogs_empty(&r.found) || !post_activation(self,&r,last_input_tick)) return FALSE;
    *serial=mps_job.serial;return TRUE;
}
/* Verified join/Ready logic changes ControlSelected/+D3 and the handler.
 * Their change is an intermediate observation only; do not claim that a
 * playable campaign or accessible gameplay has been recognized. */
static BOOL mps_preparation_changed(ULONG_PTR serial) {
    NgSessionIdentity current={0},same={0},after={0};unsigned char now=0;
    uintptr_t model=0,backlink=0,owner=0,vt=0,secondary=0;
    if(serial!=mps_job.serial || !ng_session_identity(&current) ||
       current.handler!=mps_job.document.layout.proof.session.handler) return FALSE;
    same=current;same.phase=mps_job.document.layout.proof.session.phase;
    if(memcmp(&same,&mps_job.document.layout.proof.session,sizeof(same))) return FALSE;
    if(current.phase!=same.phase) return ng_session_identity(&after) && !memcmp(&current,&after,sizeof(current));
    if(!read_exact(current.handler+0x10u,&model,8) || model!=mps_job.document.layout.proof.model ||
       !ng_session_typed(model,0x647BAA0u,&vt) || vt!=mps_job.document.layout.proof.model_vtable ||
       !ng_session_typed(model+0x10u,0x647C570u,&secondary) || secondary!=mps_job.document.layout.proof.model_secondary ||
       !read_exact(model+0x60u,&backlink,8) || backlink!=current.handler ||
       !read_exact(model+0x28u,&owner,8) || owner!=mps_job.document.layout.proof.owner) return FALSE;
    MpCountrySelection controlled={0};
    uintptr_t repeated_model=0;
    return read_exact(model+0xD3u,&now,1) && now==1u && now!=mps_job.before_d3 &&
        mpcs_selection_read(model+0x10u,&controlled) &&
        controlled.provider==mps_job.layout.provider && controlled.fullref==mps_job.layout.fullref &&
        ng_session_identity(&after) && !memcmp(&current,&after,sizeof(current)) &&
        read_exact(current.handler+0x10u,&repeated_model,8) && repeated_model==model &&
        ng_session_typed(model,0x647BAA0u,&vt) &&
        ng_session_typed(model+0x10u,0x647C570u,&secondary) &&
        read_exact(model+0x60u,&backlink,8) && backlink==current.handler &&
        read_exact(model+0x28u,&owner,8) && owner==mps_job.document.layout.proof.owner;
}
#endif
