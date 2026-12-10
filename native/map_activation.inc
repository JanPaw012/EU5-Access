/* Map requests have their own typed session/GUI proof. The panel's unknown
 * state does not stand in for the button's visibility/enabled proof. LIST
 * opens a confirmed closed list by its complete measured toggle. An already
 * open list is presented without toggling; unknown state is never toggled.
 * An empty historical
 * Menu is never used to authorize a lobby action. Native execution remains
 * the common complete button event on the HWND thread. */
static const WCHAR *mp_action_label(unsigned kind) {
    return kind==MP_LIST?L"Lista krajów":kind==MP_BACK?L"Wstecz do menu głównego":NULL;
}
static BOOL mp_controls_current(const MapLayout *layout) {
    MapLayout fresh={0};
    return layout && mp_controls_snapshot(&fresh) &&
        !memcmp(&fresh.proof,&layout->proof,sizeof(fresh.proof)) &&
        !memcmp(fresh.path,layout->path,sizeof(MpPathNode)*MPP_RIGHT_PANEL) &&
        fresh.back==layout->back && fresh.back_outer==layout->back_outer &&
        fresh.tab==layout->tab && fresh.tab_outer==layout->tab_outer && fresh.tab_caption==layout->tab_caption;
}
/* Diagnostic only, scoped to the calling thread. These numbers never
 * authorize a read/action or classify a failed proof as transient BUSY. */
#include "map_popup_diagnostic.inc"
enum {MP_SURFACE_OK=0,MP_SURFACE_ARGUMENT,MP_SURFACE_CONTROLS,MP_SURFACE_BINDING,
    MP_SURFACE_CONTEXT,MP_SURFACE_LISTS,MP_SURFACE_POPUP,MP_SURFACE_FOCUS,
    MP_SURFACE_CAPTURE,MP_SURFACE_ROOTS,MP_SURFACE_PRECONDITION};
static _Thread_local unsigned mp_surface_failure_stage;
static BOOL mp_surface_refused(unsigned stage) {mp_surface_failure_stage=stage;return FALSE;}
static BOOL mp_surface_ready_mode(const MapDocument *doc,unsigned kind,const uintptr_t proved_focus[2],BOOL allow_row_popup) {
    uintptr_t root=0,special=0,pointer=0;uint32_t count=0;
    mp_surface_failure_stage=MP_SURFACE_OK;
    ZeroMemory(&mp_surface_popup_failure,sizeof(mp_surface_popup_failure));
    if(!doc || !doc->loaded || (kind!=MP_LIST && kind!=MP_BACK))return mp_surface_refused(MP_SURFACE_ARGUMENT);
    if(!mp_controls_current(&doc->layout))return mp_surface_refused(MP_SURFACE_CONTROLS);
    if(!mp_button_binding(&doc->layout,kind))return mp_surface_refused(MP_SURFACE_BINDING);
    const MapLayout *layout=&doc->layout;const NgLobbyProof *proof=&layout->proof;
    if(!read_exact(proof->context+0xD8,&root,8) || root!=proof->root ||
       !read_exact(proof->context+0xE0,&special,8) || !object_name_is(special,"_tooltip_root_")) return mp_surface_refused(MP_SURFACE_CONTEXT);
    const unsigned lists[4]={0x2CC,0x2FC,0x314,0x2E4};
    for(unsigned i=0;i<4;++i) {
        if(!read_exact(proof->context+lists[i],&count,4) ||
            count!=(i==0?proof->modal_count:0u)) return mp_surface_refused(MP_SURFACE_LISTS);
    }
    if(!mp_popup_ready(proof)) {
        MpPopupDiagnostic failure=mp_popup_diagnostic;
        if(!(allow_row_popup && mp_list_popup_ready(doc))) {
            mp_surface_popup_failure=failure;return mp_surface_refused(MP_SURFACE_POPUP);
        }
    }
    const unsigned focus[2]={0x118,0x120},capture[3]={0x130,0x148,0x150};
    for(unsigned i=0;i<2;++i) {
        if(!read_exact(proof->context+focus[i],&pointer,8) ||
           (pointer && pointer!=layout->back && pointer!=layout->back_outer && pointer!=layout->tab &&
            !(proved_focus && pointer==proved_focus[i]) && !mcc_map_focus_allowed(doc,pointer))) return mp_surface_refused(MP_SURFACE_FOCUS);
    }
    for(unsigned i=0;i<3;++i) if(!read_exact(proof->context+capture[i],&pointer,8) || pointer) return mp_surface_refused(MP_SURFACE_CAPTURE);
    Found roots={0};
    if(!discover_gui_dialogs_from_roots(&roots) || roots.tool_dialog_count!=1 ||
       roots.tool_dialogs[0].parent!=proof->root || roots.tool_dialogs[0].address!=proof->tool ||
       !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots))return mp_surface_refused(MP_SURFACE_ROOTS);
    mp_surface_failure_stage=MP_SURFACE_OK;return TRUE;
}
static BOOL mp_surface_ready_extra(const MapDocument *doc,unsigned kind,const uintptr_t proved_focus[2]) {
    return mp_surface_ready_mode(doc,kind,proved_focus,FALSE);
}
static BOOL mp_surface_ready(const MapDocument *doc,unsigned kind) {return mp_surface_ready_extra(doc,kind,NULL);}
/* Read/navigation consumers opt into a physically bound list tooltip.
 * The separate action preparations below do not authorize dispatch;
 * native selection and tooltip construction still require strict state. */
static BOOL mp_read_surface_ready_extra(const MapDocument *doc,unsigned kind,const uintptr_t proved_focus[2]) {
    return mp_surface_ready_mode(doc,kind,proved_focus,TRUE);
}
static BOOL mp_read_surface_ready(const MapDocument *doc,unsigned kind) {
    return mp_read_surface_ready_extra(doc,kind,NULL);
}
/* Preparation only. CountrySelect must remove the exact sole owned-row
 * candidate under its separate guard, then repeat ordinary strict checks.
 * This helper never authorizes the native selection method. */
static BOOL mp_select_prepare_surface_ready(const MapDocument *doc) {
    return mp_surface_ready_mode(doc,MP_LIST,NULL,TRUE);
}
/* MLS precondition only, not permission to dispatch. That family always uses
 * the complete HWND button path: native special/root point picks, blocked,
 * mode, freshness, repeated state and press/release. A row tooltip which
 * actually covers the sort button still fails the native special pick.
 * This does not grant the separate Select preparation any dispatch rights. */
static BOOL mp_sort_pick_surface_ready_extra(const MapDocument *doc,const uintptr_t proved_focus[2]) {
    if(!proved_focus || !proved_focus[0] || proved_focus[0]!=proved_focus[1])
        return mp_surface_refused(MP_SURFACE_PRECONDITION);
    return mp_surface_ready_mode(doc,MP_LIST,proved_focus,TRUE);
}
/* Opening CLOSED Rules only. The ordinary close/read/edit paths must not
 * use this precondition. The complete NativePick/button actor still decides
 * actual availability and obstruction; no callback/model shortcut. */
static BOOL mp_rules_open_pick_surface_ready_extra(const MapDocument *doc,const uintptr_t proved_focus[2]) {
    if(!proved_focus || !proved_focus[0] || proved_focus[0]!=proved_focus[1])
        return mp_surface_refused(MP_SURFACE_PRECONDITION);
    return mp_surface_ready_mode(doc,MP_BACK,proved_focus,TRUE);
}
/* Closing the visible List only. This is a precondition for the complete
 * menu actor; the special/root NativePick and native blocked/Mode checks
 * still decide whether its button can receive the full left event. */
static BOOL mp_list_close_pick_surface_ready(const MapDocument *doc) {
    if(!doc || !doc->loaded || !doc->list_known || !doc->list_visible ||
       !doc->vars.known || !doc->vars.selected)return mp_surface_refused(MP_SURFACE_PRECONDITION);
    return mp_surface_ready_mode(doc,MP_LIST,NULL,TRUE);
}
static BOOL mp_request_matches(const ActivationRequest *r,const MapDocument *doc) {
    const MapLayout *l=&doc->layout;const NgLobbyProof *p=&l->proof;
    return (r->map_kind==MP_BACK || r->map_kind==MP_LIST) &&
        r->map_owner==p->owner && r->map_model==p->model && r->map_handler==p->session.handler &&
        r->map_layer==p->layer && r->map_root==p->root && r->map_context==p->context &&
        r->map_back==l->back && r->map_tab==l->tab &&
        (r->map_kind!=MP_LIST || (r->map_game_lobby && r->map_game_lobby==doc->vars.model &&
          r->map_list==l->list));
}
static BOOL mp_list_open_request_valid(const MapDocument *doc) {
    return doc && doc->loaded && doc->list_known && !doc->list_visible &&
        doc->vars.known && !doc->vars.selected && doc->vars.model && doc->layout.list;
}
static BOOL mp_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    if(r->map_list_close_action)return mlc_menu_state(r,button,context,root,special);
    if(r->map_rules_control) {
#ifndef EU5ACCESS_RULES_CONTENT_DISABLED
        return mre_menu_state(r,button,context,root,special);
#else
        return FALSE; /* Isolated fixture deliberately has no edit backend. */
#endif
    }
    if(r->map_kind>=200u && r->map_kind<205u)return mls_menu_state(r,button,context,root,special);
    if(r->map_kind>=100u && r->map_kind<103u)return mle_menu_state(r,button,context,root,special);
    if(r->map_rules_action) return mgr_menu_state(r,button,context,root,special);
    if(r->map_start_action) return mps_menu_state(r,button,context,root,special);
    if(r->map_content_category_action) return mcc_menu_state(r,button,context,root,special);
    if(r->map_panel_action) return mpt_menu_state(r,button,context,root,special);
    MapDocument doc={0};const WCHAR *label=mp_action_label(r->map_kind);
    if(!r->menu_action || !r->map_action || !label || wcscmp(r->label,label) ||
       (r->map_kind==MP_BACK && !r->confirmed) || !mp_snapshot(&doc) ||
       !mp_request_matches(r,&doc) ||
       (r->map_kind==MP_LIST && !mp_list_open_request_valid(&doc)) ||
       !mp_surface_ready(&doc,r->map_kind) ||
       !gui_roots_match_found(&r->found) || !tool_dialogs_empty(&r->found)) return FALSE;
    *button=r->map_kind==MP_BACK?doc.layout.back:doc.layout.tab;
    *context=doc.layout.proof.context;*root=doc.layout.proof.root;
    return *button==r->tester.ok_button && read_exact(*context+0xE0,special,8) &&
        object_name_is(*special,"_tooltip_root_");
}
static BOOL request_mp_action(HMODULE self,const MapDocument *doc,unsigned kind,BOOL confirmed,DWORD tick) {
    ActivationRequest r={0};const WCHAR *label=mp_action_label(kind);
    if(!label || (kind==MP_BACK && !confirmed) ||
       (kind==MP_LIST && !mp_list_open_request_valid(doc)) || !mp_surface_ready(doc,kind) ||
       !discover_gui_dialogs_from_roots(&r.found) || r.found.tool_dialog_count!=1 ||
       r.found.tool_dialogs[0].parent!=doc->layout.proof.root ||
       !gui_roots_match_found(&r.found) || !tool_dialogs_empty(&r.found)) return FALSE;
    const MapLayout *l=&doc->layout;const NgLobbyProof *p=&l->proof;
    r.menu_action=TRUE;r.map_action=TRUE;r.confirmed=confirmed;r.map_kind=kind;r.entry_id=104u+kind;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=l->back;r.map_tab=l->tab;r.map_list=l->list;r.map_list_visible=doc->list_visible;
    r.map_game_lobby=doc->vars.model;
    r.tester.ok_button=kind==MP_BACK?l->back:l->tab;
    wcscpy(r.label,label);return post_activation(self,&r,tick);
}
/* A returned frontend is only an intermediate observation. The controller
 * confirms success after fresh menu discovery, never from this alone. */
static unsigned mp_return_state(const MapDocument *before) {
    if(!before || !before->loaded) return 0;
    return ng_frontend_identity()?1u:0u;
}
static BOOL mp_session_present(void) {
    NgSessionIdentity session={0};return ng_session_identity(&session) && session.phase==1;
}
