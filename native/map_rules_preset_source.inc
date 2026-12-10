#ifndef EU5ACCESS_MAP_RULES_PRESET_SOURCE
#define EU5ACCESS_MAP_RULES_PRESET_SOURCE
/* Narrow variant of the lobby source for this ONE typed preset window.
 * The ordinary ng_lobby_ready/mp_snapshot remains unchanged. A MapDocument
 * inside MrwSource is private to this variant: its modal stamp may contain
 * the exact active preset as well as the original hidden preparation window.
 * Never pass it to ordinary mp_surface_ready/mp_document_current.
 * Every retained address is re-read from the current session/owner/tree.
 * No hidden name, private TEXT, native call or target write is performed. */
typedef struct MrwSource {
    MapDocument map;
    MrcRoot root;
    MrwLayout layout;
    MrpModelState model;
    LoadGameVector presets;
    uintptr_t preset[MRC_PRESET_LIMIT];
    BOOL loaded;
} MrwSource;
static BOOL mrw_modal_stamp(NgLobbyProof *p,const MrwLayout *l) {
    if(!p || !l || !l->loaded || !l->shown ||
       !ld_vector(p->context+0x2C0u,2u,8u,&p->modals))return FALSE;
    unsigned preset=0,hidden=0;
    for(unsigned i=0;i<(unsigned)p->modals.count;++i) {
        uintptr_t at=0,vt=0,parent=0,context=0;uint32_t flags=0;
        if(!read_exact(p->modals.array+(uintptr_t)i*8u,&at,8) || !ld_pointer(at) ||
           !read_exact(at,&vt,8) || !read_exact(at+0xF0u,&parent,8) ||
           !read_exact(at+0xE0u,&context,8) || context!=p->context ||
           !read_exact(at+0xD8u,&flags,4))return FALSE;
        if(at==l->node[MRW_WINDOW].widget) {
            if(++preset!=1u || vt!=l->node[MRW_WINDOW].vtable ||
               parent!=l->node[MRW_WINDOW].parent || (flags&0x18u))return FALSE;
        } else {
            if(++hidden!=1u || vt!=(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA ||
               !object_name_is(at,"JominiMultiplayerEndPreparationConfirmation") ||
               (flags&0xFFFFFu)!=0x40B8u || parent!=p->layer)return FALSE;
            unsigned members=0;
            for(unsigned j=0;j<p->layer_children.count;++j)if(p->layer_children.child[j]==at)++members;
            if(members!=1u)return FALSE;
            p->modal=at;p->modal_vtable=vt;p->modal_parent=parent;p->modal_context=context;
            p->modal_flags=flags&0xFFFFFu;
        }
    }
    /* V43b: the shown, separately typed preset may be absent from this
     * vector while its sole entry is the exact hidden preparation window.
     * This is source metadata only; mrw_surface keeps its own permission. */
    p->modal_count=(uint32_t)p->modals.count;
    return preset==1u || (!preset && hidden==1u && p->modals.count==1);
}
static BOOL mrw_lobby_sample(const MapDocument *anchor,const MrwLayout *l,NgLobbyProof *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),owner=0;
    NgLobbyProof p={0};Found roots={0};unsigned char repeat[GUI_ROOT_SLOTS*16u];
    if(!anchor || !anchor->loaded || !l || !l->loaded || !l->shown || !out ||
       !ng_session_identity_sample(&p.session) || p.session.phase!=1u ||
       memcmp(&p.session,&anchor->layout.proof.session,sizeof(p.session)) ||
       !read_exact(p.session.handler+0x10u,&p.model,8) || p.model!=anchor->layout.proof.model ||
       !ng_session_typed(p.model,0x647BAA0u,&p.model_vtable) ||
       !ng_session_typed(p.model+0x10u,0x647C570u,&p.model_secondary) ||
       !ach_pdx_equals(p.model+0x40u,"lobbyview") ||
       !read_exact(p.model+0x60u,&p.handler_backlink,8) || p.handler_backlink!=p.session.handler ||
       !read_exact(p.model+0x28u,&owner,8) || owner!=anchor->layout.proof.owner ||
       !ng_lobby_node(owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",0x6020u,&p.node[0]))return FALSE;
    p.owner=owner;p.layer=p.node[0].parent;p.context=p.node[0].context;
    if(p.layer!=anchor->layout.proof.layer || p.context!=anchor->layout.proof.context ||
       p.context!=l->view.context || !ng_lobby_node(p.layer,WIDGET_VTABLE_RVA,"_layer_",0x4120u,&p.node[1]))return FALSE;
    p.root=p.node[1].parent;
    if(p.root!=anchor->layout.proof.root || p.root!=l->view.root ||
       !ng_lobby_node(p.root,WIDGET_VTABLE_RVA,"_root_",0x4120u,&p.node[2]) || p.node[2].parent ||
       p.node[1].context!=p.context || p.node[2].context!=p.context ||
       !read_exact(p.context+0xD8u,&p.context_root,8) || p.context_root!=p.root ||
       !ng_lobby_children(p.layer,p.owner,&p.layer_children) ||
       !ng_lobby_children(p.root,p.layer,&p.root_children) || !mrw_modal_stamp(&p,l) ||
       !discover_gui_dialogs_from_roots(&roots) || roots.tool_dialog_count!=1u ||
       roots.tool_dialogs[0].parent!=p.root || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots))return FALSE;
    p.tool=roots.tool_dialogs[0].address;p.tool_parent=roots.tool_dialogs[0].parent;p.tool_flags=roots.tool_dialogs[0].state&0xFFFFFu;
    if(p.tool!=anchor->layout.proof.tool ||
       !read_exact(base+GUI_ROOT_TABLE_RVA,p.root_table,sizeof(p.root_table)) ||
       !read_exact(base+0x8432B6Cu,&p.type,4) || p.type!=anchor->layout.proof.type || !ng_lobby_record(&p) ||
       p.record!=anchor->layout.proof.record || p.data!=anchor->layout.proof.data ||
       !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots) ||
       !read_exact(base+GUI_ROOT_TABLE_RVA,repeat,sizeof(repeat)) || memcmp(p.root_table,repeat,sizeof(repeat)))return FALSE;
    *out=p;return TRUE;
}
static BOOL mrw_active_map(const MapDocument *anchor,const MrwLayout *l,MapDocument *out) {
    MapDocument d={0};MapLayout *m=&d.layout;
    if(!out || !mrw_lobby_sample(anchor,l,&m->proof) ||
       !mp_path_node(m->proof.owner,m->proof.layer,m->proof.context,UBER_WIDGET_VTABLE_RVA,18u,&m->path[MPP_OWNER]) ||
       m->path[MPP_OWNER].flags!=0x6020u ||
       !mp_path_child(m,MPP_TOP,MPP_OWNER,14u,UBER_WIDGET_VTABLE_RVA,1u,0x6000u) ||
       !mp_path_child(m,MPP_TOP_ROW,MPP_TOP,0u,TESTER_ROW_VTABLE_RVA,5u,0x4020u) ||
       !mp_path_child(m,MPP_LEFT,MPP_TOP_ROW,0u,UBER_WIDGET_VTABLE_RVA,1u,0x4020u) ||
       !mp_path_child(m,MPP_LEFT_ROW,MPP_LEFT,0u,TESTER_ROW_VTABLE_RVA,7u,0x4020u) ||
       !mp_path_child(m,MPP_BACK_OUTER,MPP_LEFT_ROW,0u,BUTTON_VTABLE_RVA,2u,0x4000u) ||
       !mp_path_child(m,MPP_BACK,MPP_BACK_OUTER,0u,BUTTON_VTABLE_RVA,0u,0x6000u) ||
       !mp_path_child(m,MPP_RIGHT,MPP_TOP_ROW,4u,UBER_WIDGET_VTABLE_RVA,1u,0x4020u) ||
       !mp_path_child(m,MPP_TAB_ROW,MPP_RIGHT,0u,TESTER_ROW_VTABLE_RVA,4u,0x4020u) ||
       !mp_path_child(m,MPP_TAB,MPP_TAB_ROW,2u,BUTTON_VTABLE_RVA,2u,0x4000u) ||
       !mp_path_child(m,MPP_TAB_ICON,MPP_TAB,0u,0x657F3A8u,0u,0x4020u) ||
       !mp_path_child(m,MPP_TAB_CAPTION,MPP_TAB,1u,TEXT_VTABLE_RVA,0u,0x4020u))return FALSE;
    m->back_outer=m->path[MPP_BACK_OUTER].address;m->back=m->path[MPP_BACK].address;
    m->tab_outer=m->tab=m->path[MPP_TAB].address;m->tab_caption=m->path[MPP_TAB_CAPTION].address;
    if(!mp_vars_sample(&m->proof,&d.vars) || !d.vars.known ||
       !mp_list_sample(m,&d.list_known,&d.list_visible,&d.vars))return FALSE;
    d.count=MP_ITEM_COUNT;d.loaded=TRUE;*out=d;return TRUE;
}
static BOOL mrw_source_sample(ULONG_PTR owner,const MapDocument *anchor,const MrwLayout *expected,MrwSource *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!owner || owner!=mgr_job.serial || !anchor || !anchor->loaded || !own_window_foreground() ||
       InterlockedCompareExchange(&navigation_paused,0,0))return FALSE;
    /* Discovery reads are not published unless a complete current source
     * below validates them. No cached permission survives this first read. */
    MgrView discovery={0};MrwLayout path={0};
    if(!mgr_view_snapshot(anchor,&discovery) || !mrw_layout_snapshot(&discovery,&path) ||
       (expected && !mrw_layout_identity(expected,&path)))return FALSE;
    if(path.shown) {
        if(!mrw_active_map(anchor,&path,&out->map))return FALSE;
    } else if(!mp_snapshot(&out->map))return FALSE;
    if(!mrc_root_sample(&out->map,&out->root) || !mgr_job_identity(&out->map,&out->root.view) ||
       !mrw_layout_snapshot(&out->root.view,&out->layout) ||
       !mrw_layout_identity(&path,&out->layout) || path.shown!=out->layout.shown ||
       !mrp_model_sample(&out->root,&out->model) ||
       !ld_vector(out->root.view.controller+0x80u,MRC_PRESET_LIMIT,8u,&out->presets) ||
       (out->model.selected>=0 && out->model.selected>=out->presets.count) ||
       (out->presets.count && !read_exact(out->presets.array,out->preset,(SIZE_T)out->presets.count*8u)) ||
       !own_window_foreground() ||
       InterlockedCompareExchange(&navigation_paused,0,0))return FALSE;
    for(unsigned i=0;i<(unsigned)out->presets.count;++i) {
        if(!ld_pointer(out->preset[i]))return FALSE;
        for(unsigned j=0;j<i;++j)if(out->preset[i]==out->preset[j])return FALSE;
    }
    out->loaded=TRUE;return TRUE;
}
static BOOL mrw_source_equal(const MrwSource *a,const MrwSource *b) {
    if(!a || !b || !a->loaded || !b->loaded)return FALSE;
    MrwLayout x=a->layout,y=b->layout;x.view.frame=y.view.frame;
    return !memcmp(&a->map,&b->map,sizeof(a->map)) && mre_root_current(&a->root,&b->root) &&
        !memcmp(&x,&y,sizeof(x)) && !memcmp(&a->model,&b->model,sizeof(a->model)) &&
        !memcmp(&a->presets,&b->presets,sizeof(a->presets)) && !memcmp(a->preset,b->preset,sizeof(a->preset));
}
static BOOL mrw_read(ULONG_PTR owner,const MapDocument *anchor,const MrwLayout *expected,MrwSource *out) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));mgr_view_busy=FALSE;
    MrwSource *pair=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*pair));if(!pair)return FALSE;
    BOOL valid=FALSE,checked=FALSE;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    RdsScope *scope=rds_begin();
    if(!scope){HeapFree(GetProcessHeap(),0,pair);return FALSE;}
    __try {
        valid=mrw_source_sample(owner,anchor,expected,&pair[0]) &&
            mrw_source_sample(owner,anchor,expected,&pair[1]) && mrw_source_equal(&pair[0],&pair[1]);
    } __finally {checked=mrr_finish(scope,valid,anchor?anchor->layout.proof.context:0u);}
#else
    valid=mrw_source_sample(owner,anchor,expected,&pair[0]) &&
        mrw_source_sample(owner,anchor,expected,&pair[1]) && mrw_source_equal(&pair[0],&pair[1]);checked=valid;
#endif
    if(checked)*out=pair[1];SecureZeroMemory(pair,2u*sizeof(*pair));HeapFree(GetProcessHeap(),0,pair);return checked;
}
/* Recovery classification only, never an ACK of the old operation. A user
 * can pause and close both native windows. The active-modal variant must
 * then relinquish routing only after a complete ordinary lobby proves the
 * SAME Rules controller/window closed. Its current country may differ.
 * No ordinary source is transplanted into a shown preset or retained as
 * permission to activate anything. The caller still owns transport drain. */
typedef struct MrwParentClosed {
    MapDocument map;
    MgrView view;
} MrwParentClosed;
static BOOL mrw_parent_closed_sample(ULONG_PTR owner,const MrwSource *anchor,MrwParentClosed *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!owner || owner!=mgr_job.serial || !anchor || !anchor->loaded || !anchor->layout.loaded ||
       !mp_snapshot(&out->map) || !mgr_view_snapshot(&out->map,&out->view) ||
       out->view.state!=MGR_CLOSED ||
       !mgr_view_same_identity(&anchor->layout.view,&out->view))return FALSE;
    const NgLobbyProof *a=&anchor->map.layout.proof,*b=&out->map.layout.proof;
    const MgrView *before=&anchor->layout.view,*now=&out->view;unsigned char shown=255;
    return !memcmp(&a->session,&b->session,sizeof(a->session)) &&
        a->model==b->model && a->model_vtable==b->model_vtable && a->model_secondary==b->model_secondary &&
        a->handler_backlink==b->handler_backlink && a->owner==b->owner && a->layer==b->layer &&
        a->root==b->root && a->context==b->context && a->type==b->type && a->data==b->data &&
        a->record==b->record && !memcmp(&a->records,&b->records,sizeof(a->records)) &&
        a->tag==b->tag && a->supplied==b->supplied &&
        !memcmp(a->record_type,b->record_type,sizeof(a->record_type)) &&
        a->tool==b->tool && a->tool_parent==b->tool_parent &&
        before->data==now->data && before->record==now->record &&
        !memcmp(&before->records,&now->records,sizeof(before->records)) &&
        read_exact(now->controller+0xE0u,&shown,1) && !shown;
}
static BOOL mrw_parent_closed(ULONG_PTR owner,const MrwSource *anchor) {
    if(!owner || owner!=mgr_job.serial || !anchor || !anchor->loaded || ok_activation_pending() ||
       !own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0))return FALSE;
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    MrwParentClosed *pair=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*pair));if(!pair)return FALSE;
    BOOL provisional=FALSE,valid=FALSE;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    RdsScope *scope=rds_begin();if(!scope){HeapFree(GetProcessHeap(),0,pair);return FALSE;}
    __try {
        provisional=mrw_parent_closed_sample(owner,anchor,&pair[0]) &&
            mrw_parent_closed_sample(owner,anchor,&pair[1]) && !memcmp(&pair[0],&pair[1],sizeof(*pair));
    } __finally {valid=mrr_finish(scope,provisional,anchor->layout.view.context);}
#else
    provisional=mrw_parent_closed_sample(owner,anchor,&pair[0]) &&
        mrw_parent_closed_sample(owner,anchor,&pair[1]) && !memcmp(&pair[0],&pair[1],sizeof(*pair));valid=provisional;
#endif
    valid=valid && owner==mgr_job.serial && !ok_activation_pending() && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        generation==InterlockedCompareExchange(&pause_generation,0,0);
    SecureZeroMemory(pair,2u*sizeof(*pair));HeapFree(GetProcessHeap(),0,pair);return valid;
}
/* Same active flags/alpha as the common chain, with the measured lobby's
 * 512-child bound. A root-connected underlay button is never a preset target:
 * the physical reciprocal path must cross these two exact windows in order.
 */
static BOOL mrw_target_path(const MrwLayout *l,uintptr_t target) {
    uintptr_t visited[MGR_PATH_LIMIT]={0},child=0,at=target;
    unsigned crossed=0;
    if(!l || !l->loaded || !l->shown || !target)return FALSE;
    for(unsigned depth=0;depth<MGR_PATH_LIMIT;++depth) {
        MgrNode node={0};float alpha[2]={0};
        for(unsigned i=0;i<depth;++i)if(visited[i]==at)return FALSE;
        visited[depth]=at;
        if(!mgr_node(at,l->view.context,&node) || (node.flags&0x1Au) ||
           !read_exact(at+0x110u,alpha,sizeof(alpha)) || alpha[0]!=1.0f || alpha[1]!=1.0f ||
           (child && !mgr_membership(&node,child)))return FALSE;
        if(at==l->node[MRW_WINDOW].widget) {
            if(crossed || node.vtable!=l->node[MRW_WINDOW].vtable ||
               node.parent!=l->node[MRW_WINDOW].parent || !object_name_is(at,"game_rules_preset"))return FALSE;
            crossed=1u;
        }
        if(at==l->view.window) {
            if(crossed!=1u || node.vtable!=l->view.window_vtable || !object_name_is(at,"game_rules"))return FALSE;
            crossed=2u;
        }
        if(at==l->view.root)return crossed==2u && !node.parent &&
            node.vtable==(uintptr_t)GetModuleHandleW(NULL)+WIDGET_VTABLE_RVA && object_name_is(at,"_root_");
        if(!node.parent)return FALSE;
        child=at;at=node.parent;
    }
    return FALSE;
}
/* Fresh modal content, pinned to the complete private source. The shown
 * preset is either present once, optionally beside the exact hidden
 * preparation window, or absent beside that ONE hidden entry. A header or
 * pointer count alone never proves either variant. Rules has its own
 * reciprocal path to the same exact root/context; its layer need not be
 * the lobby layer that owns the pinned hidden preparation window. Keep
 * that hidden window's fresh membership in pin->layer below. No
 * second NgLobbyProof, heap allocation or ordinary lobby-source fallback. */
static BOOL mrw_modal_current(const NgLobbyProof *pin,const MrwLayout *l) {
    LoadGameVector modals={0},again={0};uintptr_t entries[2]={0};
    unsigned preset=0,hidden=0;
    if(!pin || !l || !l->loaded || !l->shown || l->view.context!=pin->context ||
       l->view.root!=pin->root ||
       !ld_vector(pin->context+0x2C0u,2u,8u,&modals) ||
       memcmp(&modals,&pin->modals,sizeof(modals)) ||
       pin->modal_count!=(uint32_t)modals.count)return FALSE;
    for(unsigned i=0;i<(unsigned)modals.count;++i) {
        uintptr_t at=0,vt=0,parent=0,context=0,repeat=0;uint32_t flags=0,raw=0;
        if(!read_exact(modals.array+(uintptr_t)i*8u,&at,8) || !ld_pointer(at) ||
           at>UINTPTR_MAX-0xF8u || !read_exact(at,&vt,8) ||
           !read_exact(at+0xF0u,&parent,8) || !read_exact(at+0xE0u,&context,8) ||
           context!=pin->context || !read_exact(at+0xD8u,&flags,4))return FALSE;
        entries[i]=at;
        if(at==l->node[MRW_WINDOW].widget) {
            if(++preset!=1u || vt!=l->node[MRW_WINDOW].vtable ||
               parent!=l->node[MRW_WINDOW].parent || flags!=l->node[MRW_WINDOW].flags ||
               (flags&0x18u) || !object_name_is(at,"game_rules_preset"))return FALSE;
        } else {
            MgrNode layer={0};
            if(++hidden!=1u || at!=pin->modal ||
               vt!=(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA || vt!=pin->modal_vtable ||
               parent!=pin->layer || parent!=pin->modal_parent || context!=pin->modal_context ||
               (flags&0xFFFFFu)!=0x40B8u || (flags&0xFFFFFu)!=pin->modal_flags ||
               !object_name_is(at,"JominiMultiplayerEndPreparationConfirmation") ||
               !mgr_node(pin->layer,pin->context,&layer) ||
               layer.vtable!=pin->node[1].vtable || layer.parent!=pin->root ||
               (layer.flags&0xFFFFFu)!=pin->node[1].flags ||
               layer.children!=pin->layer_children.array || layer.count!=pin->layer_children.count ||
               !mgr_membership(&layer,at))return FALSE;
        }
        /* Outside an RDS owner these repeats still reject a changed entry.
         * Inside it the caller's two raw final passes validate every byte. */
        if(!read_exact(at,&repeat,8) || repeat!=vt ||
           !read_exact(at+0xF0u,&repeat,8) || repeat!=parent ||
           !read_exact(at+0xE0u,&repeat,8) || repeat!=context ||
           !read_exact(at+0xD8u,&raw,4) || raw!=flags)return FALSE;
    }
    if(hidden!=(pin->modal?1u:0u) ||
       (preset!=1u && !(preset==0u && hidden==1u && modals.count==1)) ||
       !ld_vector(pin->context+0x2C0u,2u,8u,&again) || memcmp(&again,&modals,sizeof(again)))return FALSE;
    for(unsigned i=0;i<(unsigned)modals.count;++i) {
        uintptr_t at=0;if(!read_exact(modals.array+(uintptr_t)i*8u,&at,8) || at!=entries[i])return FALSE;
    }
    return TRUE;
}
static BOOL mrw_surface(const MrwSource *s,uintptr_t button) {
    if(!s || !s->loaded || !s->layout.shown || !button)return FALSE;
    const MrwLayout *l=&s->layout;uintptr_t window=l->node[MRW_WINDOW].widget,at=0;
    /* context+110 is the mouse-hover candidate, not focus or top window.
     * HWND NativePick of this exact button still decides obstruction. */
    if(!mrw_modal_current(&s->map.layout.proof,l))return FALSE;
    const unsigned counts[]={0x2FCu,0x314u,0x2E4u,0x1CCu},focus[]={0x118u,0x120u},capture[]={0x130u,0x148u,0x150u};
    for(unsigned i=0;i<4u;++i){uint32_t count=0;if(!read_exact(l->view.context+counts[i],&count,4) || count)return FALSE;}
    for(unsigned i=0;i<2u;++i) {
        if(!read_exact(l->view.context+focus[i],&at,8))return FALSE;
        BOOL allowed=!at || at==window || at==l->node[MRW_EDITOR].widget || at==l->node[MRW_CLOSE_BUTTON].widget;
        for(unsigned j=MRW_DELETE_BUTTON;j<=MRW_OVERWRITE_BUTTON;++j)
            if(!(l->node[j].flags&0x18u) && at==l->node[j].widget)allowed=TRUE;
        if(!allowed)return FALSE;
    }
    for(unsigned i=0;i<3u;++i)if(!read_exact(l->view.context+capture[i],&at,8) || at)return FALSE;
    Found roots={0};
    return mrw_target_path(l,button) &&
        discover_gui_dialogs_from_roots(&roots) && roots.tool_dialog_count==1u &&
        roots.tool_dialogs[0].address==s->map.layout.proof.tool && roots.tool_dialogs[0].parent==l->view.root &&
        gui_roots_match_found(&roots) && tool_dialogs_empty(&roots);
}
#endif
