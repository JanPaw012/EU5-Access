/* Exact Start43: active preset source and whitelisted editor-adapter metadata.
 * Pure bounded RPM, no PDB/installed private state, editor values, native
 * calls, input or target writes. Discovery is not a published MapDocument.
 * Only a complete exact active-MRW source pair/final2 can publish metadata. */
#define main rp43_unused_legacy_main
#include "tooltip_map_source_probe.c"
#undef main

/* This diagnostic is exclusively for the active private variant. If the
 * window closes during a new scope, refuse the original reader's CLOSED
 * branch rather than attempting an ordinary lobby snapshot as a fallback. */
static BOOL rp43_ordinary_snapshot_refused(MapDocument *out) {
    if(out)SecureZeroMemory(out,sizeof(*out));return FALSE;
}

/* Reuse the exact source AFTER the diagnostic foreground macro. The old
 * scaffold included it before that macro. No production source is edited. */
#undef EU5ACCESS_MAP_RULES_PRESET_SOURCE
#define MrwSource Rp43Source
#define MrwParentClosed Rp43ParentClosed
#define mrw_modal_stamp rp43_modal_stamp
#define mrw_lobby_sample rp43_lobby_sample
#define mrw_active_map rp43_active_map
#define mrw_source_sample rp43_source_sample
#define mrw_source_equal rp43_source_equal
#define mrw_read rp43_read
#define mrw_parent_closed_sample rp43_parent_closed_sample
#define mrw_parent_closed rp43_parent_closed
#define mrw_target_path rp43_target_path
#define mrw_surface rp43_surface
#define mp_snapshot rp43_ordinary_snapshot_refused
#include "map_rules_preset_source.inc"
#undef mp_snapshot
#undef MrwSource
#undef MrwParentClosed
#undef mrw_modal_stamp
#undef mrw_lobby_sample
#undef mrw_active_map
#undef mrw_source_sample
#undef mrw_source_equal
#undef mrw_read
#undef mrw_parent_closed_sample
#undef mrw_parent_closed
#undef mrw_target_path
#undef mrw_surface

#define RP43_PID 33608u
#define RP43_CREATION UINT64_C(134368397705827362)
#define RP43_CORE_BASE UINT64_C(140714601480192)
#define RP43_CORE_SIZE 8470528u
#define RP43_CALLBACK_LIMIT 8u
static DWORD rp43_image_size;
static unsigned rp43_stage;
typedef struct Rp43Callback {
    uintptr_t object,vt,dispatch,callee,base,receiver;
    int32_t delta;unsigned group;
    BOOL edited_adapter,fields_known,receiver_rules,receiver_editor,receiver_window,receiver_supply;
} Rp43Callback;
typedef struct Rp43Editor {
    AmBindingVector group[2];Rp43Callback callback[RP43_CALLBACK_LIMIT];unsigned count;
    uintptr_t setter,getter,notify,validator,validator_vt,validator_check,validator_apply;
    uint32_t maximum;unsigned char composing;
    BOOL close_binding,close_enabled,surface,adapter_ready;
    BOOL focus_zero[2],focus_editor[2],focus_close[2];
} Rp43Editor;
static BOOL rp43_image(uintptr_t at) {return at>=target_base && at-target_base<rp43_image_size;}
static BOOL rp43_modules(void) {
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,target_id);
    if(snap==INVALID_HANDLE_VALUE)return FALSE;
    MODULEENTRY32W m={0};m.dwSize=sizeof(m);unsigned exe=0,core=0;uintptr_t base=0;DWORD size=0;BOOL valid=TRUE;
    if(Module32FirstW(snap,&m)) {
        do {
            if(!_wcsicmp(m.szModule,L"eu5.exe")){++exe;base=(uintptr_t)m.modBaseAddr;size=m.modBaseSize;}
            if(!_wcsicmp(m.szModule,L"EU5AccessCore.dll")) {
                ++core;if((uint64_t)(uintptr_t)m.modBaseAddr!=RP43_CORE_BASE || m.modBaseSize!=RP43_CORE_SIZE)valid=FALSE;
            }
        }while(Module32NextW(snap,&m));
    }
    CloseHandle(snap);
    if(!valid || exe!=1u || core!=1u || !base || !size || (target_base && target_base!=base) ||
       (rp43_image_size && rp43_image_size!=size))return FALSE;
    target_base=base;rp43_image_size=size;return TRUE;
}
static void rp43_reset(void) {
    rp43_stage=0;mgr_view_busy=FALSE;mrc_failure_stage=0u;InterlockedExchange(&mgr_view_failure_stage,0);
    ZeroMemory(&rds_last,sizeof(rds_last));
}
/* A fresh, unexported identity prefix. Ordinary ng_lobby_ready/mp_snapshot
 * correctly refuse an active preset; this helper never calls either one as
 * a fallback and grants no permission from the partial prefix. */
static BOOL rp43_discovery(MapDocument *out) {
    MapDocument d={0};NgLobbyProof *p=&d.layout.proof;Found roots={0};uintptr_t owner=0;
    unsigned char repeat[GUI_ROOT_SLOTS*16u];
    rp43_stage=101u;
    if(!ng_session_identity_sample(&p->session) || p->session.phase!=1u ||
       !read_exact(p->session.handler+0x10u,&p->model,8) ||
       !ng_session_typed(p->model,0x647BAA0u,&p->model_vtable) ||
       !ng_session_typed(p->model+0x10u,0x647C570u,&p->model_secondary) ||
       !ach_pdx_equals(p->model+0x40u,"lobbyview") ||
       !read_exact(p->model+0x60u,&p->handler_backlink,8) || p->handler_backlink!=p->session.handler ||
       !read_exact(p->model+0x28u,&owner,8) ||
       !ng_lobby_node(owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",0x6020u,&p->node[0]))return FALSE;
    p->owner=owner;p->layer=p->node[0].parent;p->context=p->node[0].context;
    rp43_stage=102u;
    if(!ng_lobby_node(p->layer,WIDGET_VTABLE_RVA,"_layer_",0x4120u,&p->node[1]))return FALSE;
    p->root=p->node[1].parent;
    if(p->owner==p->layer || p->root==p->owner || p->root==p->layer ||
       !ng_lobby_node(p->root,WIDGET_VTABLE_RVA,"_root_",0x4120u,&p->node[2]) || p->node[2].parent ||
       p->node[1].context!=p->context || p->node[2].context!=p->context ||
       !read_exact(p->context+0xD8u,&p->context_root,8) || p->context_root!=p->root ||
       !ng_lobby_children(p->layer,p->owner,&p->layer_children) ||
       !ng_lobby_children(p->root,p->layer,&p->root_children))return FALSE;
    rp43_stage=103u;
    if(!discover_gui_dialogs_from_roots(&roots) || roots.tool_dialog_count!=1u ||
       roots.tool_dialogs[0].parent!=p->root || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots))return FALSE;
    p->tool=roots.tool_dialogs[0].address;p->tool_parent=roots.tool_dialogs[0].parent;p->tool_flags=roots.tool_dialogs[0].state&0xFFFFFu;
    if(!read_exact(target_base+GUI_ROOT_TABLE_RVA,p->root_table,sizeof(p->root_table)) ||
       !read_exact(target_base+0x8432B6Cu,&p->type,4) || !p->type || p->type==UINT32_MAX || !ng_lobby_record(p) ||
       !mp_vars_sample(p,&d.vars) || !d.vars.known || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots) ||
       !read_exact(target_base+GUI_ROOT_TABLE_RVA,repeat,sizeof(repeat)) || memcmp(p->root_table,repeat,sizeof(repeat)))return FALSE;
    d.loaded=TRUE;d.count=MP_ITEM_COUNT;*out=d;return TRUE;
}

/* V43b: exact-return split of active_map. These are PARTIAL diagnostic
 * observations, never a replacement for the original source permission. */
enum {RP43B_MODAL_UNREADABLE,RP43B_MODAL_ZERO,RP43B_MODAL_WITHOUT_PRESET,
      RP43B_MODAL_WITH_PRESET,RP43B_MODAL_UNKNOWN};
typedef struct Rp43bModalEntry {
    BOOL read,is_preset,is_hidden,vt_same,parent_same,context_same,active_flags,hidden_flags,member;
    uintptr_t vt_rva;uint32_t flags;
} Rp43bModalEntry;
typedef struct Rp43bGates {
    unsigned stage,checked_mask,matched_mask,modal_class,preset_matches,hidden_matches;
    BOOL observations_complete,ready,modal_header,modal_vector,modal_stamp,roots,roots_match,tools_empty;
    BOOL vars,vars_known,vars_selected,list,list_known,list_visible;
    int32_t modal_capacity,modal_count;
    unsigned layer_children,root_children,path_node,raw_mask;uint32_t path_flags,raw_flags,raw_count;
    uintptr_t raw_vt_rva;BOOL node_read,flags_match,raw_parent,raw_context,raw_alpha;
    Rp43bModalEntry entry[2];
} Rp43bGates;
static Rp43bGates rp43b_facts[2];
static BOOL rp43b_actual_active,rp43b_observations_complete,rp43b_coherent_refusal;
static BOOL rp43b_modal(NgLobbyProof *p,const MrwLayout *l,Rp43bGates *d) {
    uintptr_t array=0;d->stage=201u;
    d->modal_header=read_exact(p->context+0x2C0u,&array,8) &&
        read_exact(p->context+0x2C8u,&d->modal_capacity,4) && read_exact(p->context+0x2CCu,&d->modal_count,4);
    if(!d->modal_header)return FALSE;
    if(!ld_vector(p->context+0x2C0u,2u,8u,&p->modals)){d->modal_class=RP43B_MODAL_UNKNOWN;return FALSE;}
    d->modal_vector=TRUE;d->modal_class=d->modal_count?RP43B_MODAL_UNKNOWN:RP43B_MODAL_ZERO;
    for(unsigned i=0;i<(unsigned)p->modals.count;++i) {
        uintptr_t at=0,vt=0,parent=0,context=0;uint32_t flags=0;Rp43bModalEntry *e=&d->entry[i];d->stage=202u+i;
        if(!read_exact(p->modals.array+(uintptr_t)i*8u,&at,8) || !ld_pointer(at) || at>UINTPTR_MAX-0xF8u ||
           !read_exact(at,&vt,8) || !read_exact(at+0xF0u,&parent,8) ||
           !read_exact(at+0xE0u,&context,8) || !read_exact(at+0xD8u,&flags,4))return FALSE;
        e->read=TRUE;e->vt_rva=rp43_image(vt)?vt-target_base:0u;e->flags=flags;
        e->context_same=context==p->context;e->is_preset=at==l->node[MRW_WINDOW].widget;
        if(!e->context_same)return FALSE;
        if(e->is_preset) {
            ++d->preset_matches;e->vt_same=vt==l->node[MRW_WINDOW].vtable;
            e->parent_same=parent==l->node[MRW_WINDOW].parent;e->active_flags=!(flags&0x18u);
            d->stage=204u;if(d->preset_matches!=1u || !e->vt_same || !e->parent_same || !e->active_flags)return FALSE;
        } else {
            ++d->hidden_matches;e->vt_same=vt==target_base+UBER_WIDGET_VTABLE_RVA;
            e->is_hidden=e->vt_same && object_name_is(at,"JominiMultiplayerEndPreparationConfirmation");
            e->parent_same=parent==p->layer;e->hidden_flags=(flags&0xFFFFFu)==0x40B8u;
            d->stage=205u;if(d->hidden_matches!=1u || !e->is_hidden || !e->parent_same || !e->hidden_flags)return FALSE;
            unsigned members=0;for(unsigned j=0;j<p->layer_children.count;++j)if(p->layer_children.child[j]==at)++members;
            e->member=members==1u;d->stage=206u;if(!e->member)return FALSE;
            p->modal=at;p->modal_vtable=vt;p->modal_parent=parent;p->modal_context=context;p->modal_flags=flags&0xFFFFFu;
        }
    }
    p->modal_count=(uint32_t)p->modals.count;
    d->modal_class=d->preset_matches?RP43B_MODAL_WITH_PRESET:d->modal_count?RP43B_MODAL_WITHOUT_PRESET:RP43B_MODAL_ZERO;
    d->stage=207u;d->modal_stamp=d->preset_matches==1u;return d->modal_stamp;
}
static BOOL rp43b_lobby(const MapDocument *a,const MrwLayout *l,NgLobbyProof *p,Rp43bGates *d) {
    uintptr_t owner=0;Found roots={0};unsigned char repeat[GUI_ROOT_SLOTS*16u];d->stage=110u;
    if(!a || !a->loaded || !l || !l->loaded || !l->shown || !ng_session_identity_sample(&p->session) ||
       p->session.phase!=1u)return FALSE;
#define RP43B_MATCH(bit,value) do {d->checked_mask|=1u<<(bit);if(value)d->matched_mask|=1u<<(bit);else return FALSE;} while(0)
    RP43B_MATCH(0u,!memcmp(&p->session,&a->layout.proof.session,sizeof(p->session)));
    d->stage=111u;if(!read_exact(p->session.handler+0x10u,&p->model,8))return FALSE;
    RP43B_MATCH(1u,p->model==a->layout.proof.model);
    if(!ng_session_typed(p->model,0x647BAA0u,&p->model_vtable) ||
       !ng_session_typed(p->model+0x10u,0x647C570u,&p->model_secondary) ||
       !ach_pdx_equals(p->model+0x40u,"lobbyview") ||
       !read_exact(p->model+0x60u,&p->handler_backlink,8) || p->handler_backlink!=p->session.handler ||
       !read_exact(p->model+0x28u,&owner,8))return FALSE;
    d->stage=112u;RP43B_MATCH(2u,owner==a->layout.proof.owner);
    if(!ng_lobby_node(owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",0x6020u,&p->node[0]))return FALSE;
    p->owner=owner;p->layer=p->node[0].parent;p->context=p->node[0].context;d->stage=113u;
    RP43B_MATCH(3u,p->layer==a->layout.proof.layer);RP43B_MATCH(4u,p->context==a->layout.proof.context);
    if(p->context!=l->view.context || !ng_lobby_node(p->layer,WIDGET_VTABLE_RVA,"_layer_",0x4120u,&p->node[1]))return FALSE;
    p->root=p->node[1].parent;d->stage=114u;RP43B_MATCH(5u,p->root==a->layout.proof.root);
    if(p->root!=l->view.root || !ng_lobby_node(p->root,WIDGET_VTABLE_RVA,"_root_",0x4120u,&p->node[2]) ||
       p->node[2].parent || p->node[1].context!=p->context || p->node[2].context!=p->context ||
       !read_exact(p->context+0xD8u,&p->context_root,8) || p->context_root!=p->root)return FALSE;
    d->stage=115u;if(!ng_lobby_children(p->layer,p->owner,&p->layer_children))return FALSE;
    d->layer_children=p->layer_children.count;d->stage=116u;
    if(!ng_lobby_children(p->root,p->layer,&p->root_children))return FALSE;d->root_children=p->root_children.count;
    if(!rp43b_modal(p,l,d))return FALSE;
    d->stage=120u;d->roots=discover_gui_dialogs_from_roots(&roots);if(!d->roots || roots.tool_dialog_count!=1u ||
       roots.tool_dialogs[0].parent!=p->root)return FALSE;
    d->roots_match=gui_roots_match_found(&roots);d->tools_empty=tool_dialogs_empty(&roots);
    if(!d->roots_match || !d->tools_empty)return FALSE;
    p->tool=roots.tool_dialogs[0].address;p->tool_parent=roots.tool_dialogs[0].parent;p->tool_flags=roots.tool_dialogs[0].state&0xFFFFFu;
    d->stage=121u;RP43B_MATCH(6u,p->tool==a->layout.proof.tool);
    if(!read_exact(target_base+GUI_ROOT_TABLE_RVA,p->root_table,sizeof(p->root_table)) ||
       !read_exact(target_base+0x8432B6Cu,&p->type,4))return FALSE;
    RP43B_MATCH(7u,p->type==a->layout.proof.type);
    d->stage=122u;if(!ng_lobby_record(p))return FALSE;
    RP43B_MATCH(8u,p->record==a->layout.proof.record);RP43B_MATCH(9u,p->data==a->layout.proof.data);
    d->stage=123u;if(!gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots) ||
       !read_exact(target_base+GUI_ROOT_TABLE_RVA,repeat,sizeof(repeat)) || memcmp(p->root_table,repeat,sizeof(repeat)))return FALSE;
#undef RP43B_MATCH
    return TRUE;
}
static void rp43b_raw_path(uintptr_t at,uintptr_t parent,uintptr_t context,Rp43bGates *d) {
    uintptr_t vt=0,p=0,c=0;uint32_t alpha[2]={0};
    if(!ld_pointer(at) || at>UINTPTR_MAX-0x118u)return;
    if(read_exact(at,&vt,8)){d->raw_mask|=1u;d->raw_vt_rva=rp43_image(vt)?vt-target_base:0u;}
    if(read_exact(at+0xD8u,&d->raw_flags,4))d->raw_mask|=2u;
    if(read_exact(at+0x104u,&d->raw_count,4))d->raw_mask|=4u;
    if(read_exact(at+0xF0u,&p,8)){d->raw_mask|=8u;d->raw_parent=p==parent;}
    if(read_exact(at+0xE0u,&c,8)){d->raw_mask|=16u;d->raw_context=c==context;}
    if(read_exact(at+0x110u,alpha,8)){d->raw_mask|=32u;d->raw_alpha=alpha[0]==0x3F800000u && alpha[1]==0x3F800000u;}
}
static BOOL rp43b_path(MapLayout *m,unsigned target,unsigned parent,unsigned slot,unsigned vt,unsigned count,uint32_t flags,Rp43bGates *d) {
    d->stage=300u+target;d->path_node=target;d->node_read=FALSE;d->flags_match=FALSE;
    if(slot>=m->path[parent].count)return FALSE;uintptr_t at=m->path[parent].child[slot];
    if(!mp_path_node(at,m->path[parent].address,m->proof.context,vt,count,&m->path[target])) {
        rp43b_raw_path(at,m->path[parent].address,m->proof.context,d);return FALSE;
    }
    d->node_read=TRUE;d->path_flags=m->path[target].flags;d->flags_match=d->path_flags==flags;return d->flags_match;
}
static BOOL rp43b_list(MapLayout *out,const MpVarsState *vars,Rp43bGates *d) {
    static const unsigned parent[7]={MPP_OWNER,MPP_RIGHT_PANEL,MPP_RIGHT_BOX,MPP_LIST_CONTAINER,MPP_LIST_WINDOW,MPP_LIST_BODY,MPP_LIST_CONTENT};
    static const unsigned slot[7]={1u,0u,3u,0u,0u,1u,0u},count[7]={1u,4u,1u,2u,3u,1u,1u};
    static const unsigned vt[7]={UBER_WIDGET_VTABLE_RVA,0x630FE00u,0x630FE00u,UBER_WIDGET_VTABLE_RVA,0x630FE00u,0x630FE00u,UBER_WIDGET_VTABLE_RVA};
    static const uint32_t closed[7]={0x6020u,0x4020u,0x4038u,0x4008u,0x4028u,0x4028u,0x4028u};
    static const uint32_t open[7]={0x6020u,0x4020u,0x4020u,0x4000u,0x4020u,0x4020u,0x4020u};
    MapLayout l=*out;
    for(unsigned i=0;i<7u;++i) {
        unsigned target=MPP_RIGHT_PANEL+i;d->stage=370u+i;d->path_node=target;d->node_read=FALSE;
        if(slot[i]>=l.path[parent[i]].count)return FALSE;uintptr_t at=l.path[parent[i]].child[slot[i]];
        if(!mp_path_node(at,l.path[parent[i]].address,l.proof.context,vt[i],count[i],&l.path[target])) {
            rp43b_raw_path(at,l.path[parent[i]].address,l.proof.context,d);return FALSE;
        }
        d->node_read=TRUE;d->path_flags=l.path[target].flags;
    }
    d->stage=377u;if(!object_name_is(l.path[MPP_LIST].address,"lobby_country_list"))return FALSE;
    l.list=l.path[MPP_LIST].address;l.list_container=l.path[MPP_LIST_CONTAINER].address;
    if(vars && vars->known) {
        d->list_known=TRUE;const uint32_t *expected=vars->selected?open:closed;
        for(unsigned i=0;i<7u;++i)if(l.path[MPP_RIGHT_PANEL+i].flags!=expected[i])d->list_known=FALSE;
        d->list_visible=d->list_known && vars->selected;
    }
    *out=l;d->list=TRUE;return TRUE;
}
static BOOL rp43b_active_detail(const MapDocument *anchor,const MrwLayout *layout,Rp43bGates *d) {
    MapDocument doc={0};MapLayout *m=&doc.layout;ZeroMemory(d,sizeof(*d));
    /* A bounded attempt is complete even when an exact guard refuses. The
     * pair/final2 below validates only these partial facts, not the source. */
    d->observations_complete=TRUE;
    if(!rp43b_lobby(anchor,layout,&m->proof,d))return FALSE;
    d->stage=300u;d->path_node=MPP_OWNER;
    if(!mp_path_node(m->proof.owner,m->proof.layer,m->proof.context,UBER_WIDGET_VTABLE_RVA,18u,&m->path[MPP_OWNER])) {
        rp43b_raw_path(m->proof.owner,m->proof.layer,m->proof.context,d);return FALSE;
    }
    d->node_read=TRUE;d->path_flags=m->path[MPP_OWNER].flags;d->flags_match=d->path_flags==0x6020u;
    if(!d->flags_match)return FALSE;
#define RP43B_PATH(t,p,s,v,c,f) do {if(!rp43b_path(m,t,p,s,v,c,f,d))return FALSE;} while(0)
    RP43B_PATH(MPP_TOP,MPP_OWNER,14u,UBER_WIDGET_VTABLE_RVA,1u,0x6000u);
    RP43B_PATH(MPP_TOP_ROW,MPP_TOP,0u,TESTER_ROW_VTABLE_RVA,5u,0x4020u);
    RP43B_PATH(MPP_LEFT,MPP_TOP_ROW,0u,UBER_WIDGET_VTABLE_RVA,1u,0x4020u);
    RP43B_PATH(MPP_LEFT_ROW,MPP_LEFT,0u,TESTER_ROW_VTABLE_RVA,7u,0x4020u);
    RP43B_PATH(MPP_BACK_OUTER,MPP_LEFT_ROW,0u,BUTTON_VTABLE_RVA,2u,0x4000u);
    RP43B_PATH(MPP_BACK,MPP_BACK_OUTER,0u,BUTTON_VTABLE_RVA,0u,0x6000u);
    RP43B_PATH(MPP_RIGHT,MPP_TOP_ROW,4u,UBER_WIDGET_VTABLE_RVA,1u,0x4020u);
    RP43B_PATH(MPP_TAB_ROW,MPP_RIGHT,0u,TESTER_ROW_VTABLE_RVA,4u,0x4020u);
    RP43B_PATH(MPP_TAB,MPP_TAB_ROW,2u,BUTTON_VTABLE_RVA,2u,0x4000u);
    RP43B_PATH(MPP_TAB_ICON,MPP_TAB,0u,0x657F3A8u,0u,0x4020u);
    RP43B_PATH(MPP_TAB_CAPTION,MPP_TAB,1u,TEXT_VTABLE_RVA,0u,0x4020u);
#undef RP43B_PATH
    m->back_outer=m->path[MPP_BACK_OUTER].address;m->back=m->path[MPP_BACK].address;
    m->tab_outer=m->tab=m->path[MPP_TAB].address;m->tab_caption=m->path[MPP_TAB_CAPTION].address;
    d->stage=350u;d->vars=mp_vars_sample(&m->proof,&doc.vars);d->vars_known=doc.vars.known;d->vars_selected=doc.vars.selected;
    if(!d->vars || !d->vars_known || !rp43b_list(m,&doc.vars,d))return FALSE;
    d->ready=TRUE;d->stage=0u;SecureZeroMemory(&doc,sizeof(doc));return TRUE;
}
static void rp43b_print(unsigned attempt,BOOL source_ready) {
    const Rp43bGates *d=&rp43b_facts[0];
    printf("RPA43B_GATES attempt=%u observations_complete=%u coherent_refusal=%u source_ready=%u actual_active_ready=%u detail_first=%u detail_second=%u first_stage=%u second_stage=%u anchor_checked_mask=%u anchor_match_mask=%u modal_class=%u modal_header=%u modal_vector=%u modal_capacity=%d modal_count=%d preset_matches=%u hidden_matches=%u modal_stamp_ready=%u layer_children=%u root_children=%u roots=%u roots_match=%u tools_empty=%u path_node=%u node_read=%u path_flags=%u flags_match=%u raw_known_mask=%u raw_vt_rva=%llx raw_flags=%u raw_count=%u raw_parent=%u raw_context=%u raw_alpha=%u vars=%u vars_known=%u vars_selected=%u list=%u list_known=%u list_visible=%u partial_diagnostics_only=1 refusal_is_not_source_proof=1 foreground_proof=0 payloads=0\n",
        attempt,rp43b_observations_complete,rp43b_coherent_refusal,source_ready,rp43b_actual_active,d->ready,rp43b_facts[1].ready,
        d->stage,rp43b_facts[1].stage,d->checked_mask,d->matched_mask,d->modal_class,d->modal_header,d->modal_vector,
        d->modal_capacity,d->modal_count,d->preset_matches,d->hidden_matches,d->modal_stamp,d->layer_children,d->root_children,
        d->roots,d->roots_match,d->tools_empty,d->path_node,d->node_read,d->path_flags,d->flags_match,d->raw_mask,
        (unsigned long long)d->raw_vt_rva,d->raw_flags,d->raw_count,d->raw_parent,d->raw_context,d->raw_alpha,
        d->vars,d->vars_known,d->vars_selected,d->list,d->list_known,d->list_visible);
    for(unsigned i=0;i<2u;++i) {
        const Rp43bModalEntry *e=&d->entry[i];
        printf("RPA43B_MODAL_ENTRY attempt=%u index=%u coherent_refusal=%u read=%u exact_preset=%u known_hidden=%u vt_rva=%llx raw_flags=%u vt_same=%u parent_same=%u context_same=%u active_flags=%u hidden_flags=%u unique_member=%u partial_diagnostics_only=1 absolute_pointers=0\n",
            attempt,i,rp43b_coherent_refusal,e->read,e->is_preset,e->is_hidden,(unsigned long long)e->vt_rva,e->flags,
            e->vt_same,e->parent_same,e->context_same,e->active_flags,e->hidden_flags,e->member);
    }
}

static BOOL rp43_bootstrap(MapDocument *anchor,MrwLayout *layout) {
    MapDocument discovery={0},active={0};MgrView view={0},again={0};MrwLayout path={0};MgrJob local={0};
    rp43b_actual_active=FALSE;rp43b_observations_complete=FALSE;rp43b_coherent_refusal=FALSE;
    ZeroMemory(rp43b_facts,sizeof(rp43b_facts));
    Rp43Source *pair=calloc(2u,sizeof(*pair));if(!pair)return FALSE;
    BOOL provisional=FALSE,checked=FALSE;RdsScope *scope=rds_begin();if(!scope){free(pair);return FALSE;}
    __try {
        if(!rp43_discovery(&discovery))__leave;
        rp43_stage=104u;if(!mgr_view_snapshot(&discovery,&view) || view.state!=MGR_OPEN)__leave;
        rp43_stage=105u;if(!mrw_layout_snapshot(&view,&path) || !path.shown)__leave;
        rp43_stage=106u;rp43b_actual_active=rp43_active_map(&discovery,&path,&active) && active.loaded;
        BOOL a=rp43b_active_detail(&discovery,&path,&rp43b_facts[0]);
        BOOL b=rp43b_active_detail(&discovery,&path,&rp43b_facts[1]);
        rp43b_observations_complete=rp43b_facts[0].observations_complete && rp43b_facts[1].observations_complete &&
            a==b && a==rp43b_actual_active && !memcmp(&rp43b_facts[0],&rp43b_facts[1],sizeof(rp43b_facts[0]));
        if(!rp43b_actual_active || !rp43b_observations_complete)__leave;
        rp43_stage=107u;if(!mgr_view_snapshot(&active,&again) || !mgr_view_same_identity(&view,&again) ||
            !mgr_selection(&active,&local.selection,&local.country))__leave;
        local.document=active;local.view=again;local.serial=local.family=1u;mgr_job=local;
        rp43_stage=108u;
        if(!rp43_source_sample(1u,&active,&path,&pair[0]) || !pair[0].layout.shown ||
           !rp43_source_sample(1u,&active,&path,&pair[1]) || !pair[1].layout.shown ||
           !rp43_source_equal(&pair[0],&pair[1]))__leave;
        provisional=TRUE;rp43_stage=0u;
    } __finally {checked=mrr_finish(scope,provisional || (!rp43b_actual_active && rp43b_observations_complete),discovery.layout.proof.context);}
    rp43b_coherent_refusal=checked && !provisional && !rp43b_actual_active && rp43b_observations_complete;
    if(checked && provisional){*anchor=pair[1].map;*layout=pair[1].layout;}
    else SecureZeroMemory(&mgr_job,sizeof(mgr_job));
    SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);SecureZeroMemory(&local,sizeof(local));
    SecureZeroMemory(&discovery,sizeof(discovery));SecureZeroMemory(&active,sizeof(active));
    SecureZeroMemory(&view,sizeof(view));SecureZeroMemory(&again,sizeof(again));SecureZeroMemory(&path,sizeof(path));return checked && provisional;
}
static BOOL rp43_receiver(uintptr_t base,int32_t delta,uintptr_t *out) {
    if(!out || !ld_pointer(base))return FALSE;uintptr_t at=0;
    if(delta>=0) {
        uintptr_t add=(uintptr_t)(uint32_t)delta;if(base>UINTPTR_MAX-add)return FALSE;at=base+add;
    } else {
        uint64_t magnitude=(uint64_t)(-(int64_t)delta);if(base<magnitude)return FALSE;at=base-(uintptr_t)magnitude;
    }
    if(!ld_pointer(at))return FALSE;*out=at;return TRUE;
}
static BOOL rp43_editor_sample(const Rp43Source *s,Rp43Editor *out) {
    if(!s || !s->loaded || !s->layout.loaded || !s->layout.shown || !out)return FALSE;
    ZeroMemory(out,sizeof(*out));uintptr_t editor=s->layout.node[MRW_EDITOR].widget;
    rp43_stage=201u;
    if(s->layout.node[MRW_EDITOR].vtable!=target_base+0x656DE80u ||
       (s->layout.node[MRW_EDITOR].flags&0x18u) || !ld_pointer(editor) || editor>UINTPTR_MAX-0x54Cu ||
       !read_exact(target_base+0x656DE80u+0x248u,&out->setter,8) || out->setter!=target_base+0x323AFE0u ||
       !read_exact(target_base+0x656DE80u+0x260u,&out->getter,8) || out->getter!=target_base+0x3163500u ||
       !read_exact(target_base+0x656DE80u+0x280u,&out->notify,8) || out->notify!=target_base+0x3163080u ||
       !read_exact(editor+0x3E8u,&out->maximum,4) || out->maximum>4096u ||
       !read_exact(editor+0x54Bu,&out->composing,1) || out->composing>1u ||
       !read_exact(editor+0x408u,&out->validator,8))return FALSE;
    rp43_stage=202u;
    if(out->validator && (!ld_pointer(out->validator) || !read_exact(out->validator,&out->validator_vt,8) ||
       !rp43_image(out->validator_vt) || out->validator_vt>UINTPTR_MAX-0x18u ||
       !read_exact(out->validator_vt+8u,&out->validator_check,8) || !rp43_image(out->validator_check) || !ok_game_code(out->validator_check) ||
       !read_exact(out->validator_vt+0x10u,&out->validator_apply,8) || !rp43_image(out->validator_apply) || !ok_game_code(out->validator_apply)))return FALSE;
    for(unsigned group=0;group<2u;++group) {
        rp43_stage=210u+group;
        if(!am_binding_vector(editor+(group?0x420u:0x2D0u),RP43_CALLBACK_LIMIT,72u,-1,&out->group[group]) ||
           (unsigned)out->group[group].count>RP43_CALLBACK_LIMIT-out->count)return FALSE;
        for(unsigned i=0;i<(unsigned)out->group[group].count;++i) {
            Rp43Callback *c=&out->callback[out->count++];c->group=group;rp43_stage=220u+group;
            if(!read_exact(out->group[group].array+(uintptr_t)i*72u+0x40u,&c->object,8) ||
               !ld_pointer(c->object) || c->object>UINTPTR_MAX-0x150u || !read_exact(c->object,&c->vt,8) ||
               !rp43_image(c->vt) || c->vt>UINTPTR_MAX-0x18u ||
               !read_exact(c->vt+0x10u,&c->dispatch,8) || !rp43_image(c->dispatch) || !ok_game_code(c->dispatch))return FALSE;
            c->edited_adapter=group==1u && c->vt==target_base+0x656E148u && c->dispatch==target_base+0xE72A70u;
            if(!c->edited_adapter)continue; /* No closure-layout guess. */
            rp43_stage=230u;
            /* EXACT whitelist from E72A70 instructions: never read any byte
             * in private callback payload +18..+147, or copy whole object. */
            if(!read_exact(c->object+8u,&c->callee,8) || !rp43_image(c->callee) || !ok_game_code(c->callee) ||
               !read_exact(c->object+0x10u,&c->delta,4) || !read_exact(c->object+0x148u,&c->base,8) ||
               !rp43_receiver(c->base,c->delta,&c->receiver))return FALSE;
            c->fields_known=TRUE;c->receiver_rules=c->receiver==s->root.view.controller;
            c->receiver_editor=c->receiver==editor;c->receiver_window=c->receiver==s->root.view.window;
            c->receiver_supply=c->receiver==s->root.view.data;out->adapter_ready=TRUE;
        }
    }
    rp43_stage=240u;MrwBinding close={0};out->close_binding=mrw_binding(&s->layout,MRW_CLOSE,&close);
    out->close_enabled=out->close_binding && close.enabled;
    if(out->close_binding)out->surface=rp43_surface(s,close.button);
    for(unsigned i=0;i<2u;++i) {
        uintptr_t at=0;if(!read_exact(s->root.view.context+(i?0x120u:0x118u),&at,8))return FALSE;
        out->focus_zero[i]=!at;out->focus_editor[i]=at==editor;
        out->focus_close[i]=at==s->layout.node[MRW_CLOSE_BUTTON].widget;
    }
    SecureZeroMemory(&close,sizeof(close));rp43_stage=0u;return TRUE;
}
static BOOL rp43_measure(unsigned attempt,const MapDocument *anchor,const MrwLayout *layout,LARGE_INTEGER frequency) {
    Rp43Source *pair=calloc(2u,sizeof(*pair));Rp43Editor metadata[2]={{0}};if(!pair)return FALSE;
    BOOL complete=FALSE,checked=FALSE;rp43_reset();LARGE_INTEGER start,end;
    uint64_t reads=probe_reads,bytes=probe_bytes;QueryPerformanceCounter(&start);RdsScope *scope=rds_begin();
    if(scope) {
        __try {
            rp43_stage=301u;if(!rp43_source_sample(1u,anchor,layout,&pair[0]) || !pair[0].layout.shown)__leave;
            if(!rp43_editor_sample(&pair[0],&metadata[0]) || !rp43_editor_sample(&pair[0],&metadata[1]))__leave;
            rp43_stage=302u;if(memcmp(&metadata[0],&metadata[1],sizeof(metadata[0])) ||
                !rp43_source_sample(1u,anchor,layout,&pair[1]) || !pair[1].layout.shown ||
                !rp43_source_equal(&pair[0],&pair[1]))__leave;
            complete=TRUE;rp43_stage=0u;
        } __finally {checked=mrr_finish(scope,complete,anchor->layout.proof.context);}
    }
    QueryPerformanceCounter(&end);
    printf("RPA43B_SAMPLE attempt=%u observations_complete=%u coherent=%u stage=%u busy=%u view_stage=%ld content_stage=%u elapsed_us=%llu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2 foreground_proof=0 ticket_proof=0 activation_proof=0 payload_bytes_read=0\n",
        attempt,complete,checked,rp43_stage,mgr_view_busy,(long)mgr_view_failure_stage,mrc_failure_stage,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.ranges,rds_last.bytes,
        rds_last.reason,rds_last.index,rds_last.pass);
    if(checked) {
        const Rp43Editor *m=&metadata[1];
        printf("RPA43B_EDITOR attempt=%u shown=1 maximum=%u maximum240=%u composing=%u changed_count=%d edited_count=%d callbacks=%u adapter_ready=%u validator_present=%u validator_vt_rva=%llx check_rva=%llx apply_rva=%llx close_binding=%u close_enabled=%u surface_rpm=%u source_final2=1 foreground_proof=0 surface_activation_proof=0 private_payloads=0\n",
            attempt,m->maximum,m->maximum==240u,m->composing,m->group[0].count,m->group[1].count,m->count,m->adapter_ready,
            m->validator!=0,(unsigned long long)(m->validator?m->validator_vt-target_base:0u),
            (unsigned long long)(m->validator?m->validator_check-target_base:0u),(unsigned long long)(m->validator?m->validator_apply-target_base:0u),
            m->close_binding,m->close_enabled,m->surface);
        for(unsigned i=0;i<m->count;++i) {
            const Rp43Callback *c=&m->callback[i];
            printf("RPA43B_CALLBACK attempt=%u index=%u group=%x vt_rva=%llx dispatch_rva=%llx edited_adapter=%u fields_known=%u callee_rva=%llx signed_delta=%ld receiver_rules=%u receiver_editor=%u receiver_window=%u receiver_supply=%u private_payload_read=0 absolute_pointers_printed=0\n",
                attempt,i,c->group?0x420u:0x2D0u,(unsigned long long)(c->vt-target_base),(unsigned long long)(c->dispatch-target_base),
                c->edited_adapter,c->fields_known,(unsigned long long)(c->fields_known?c->callee-target_base:0u),(long)c->delta,
                c->receiver_rules,c->receiver_editor,c->receiver_window,c->receiver_supply);
        }
        for(unsigned i=0;i<2u;++i)printf("RPA43B_FOCUS attempt=%u slot=%u zero=%u editor=%u close=%u source_final2=1 foreground_proof=0\n",
            attempt,i,m->focus_zero[i],m->focus_editor[i],m->focus_close[i]);
    }
    SecureZeroMemory(metadata,sizeof(metadata));SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);return checked;
}
static BOOL rp43_probe(void) {
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0)return FALSE;
    unsigned attempts=0,coherent=0,refusals=0;Rp43Source *actual=calloc(1u,sizeof(*actual));if(!actual)return FALSE;
    for(unsigned i=0;i<8u && coherent+refusals<2u && GetTickCount()-probe_started<14000u;++i) {
        ++attempts;MapDocument anchor={0};MrwLayout layout={0};rp43_reset();
        BOOL pinned=rp43_bootstrap(&anchor,&layout);
        if(rp43b_coherent_refusal)++refusals;rp43b_print(i,pinned);
        printf("RPA43B_BOOTSTRAP attempt=%u ready=%u stage=%u busy=%u view_stage=%ld reason=%u index=%u pass=%u final_checks_required=2 discovery_published=0 helper_local_owner=1 foreground_proof=0\n",
            i,pinned,rp43_stage,mgr_view_busy,(long)mgr_view_failure_stage,rds_last.reason,rds_last.index,rds_last.pass);
        if(pinned) {
            rp43_reset();LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;
            QueryPerformanceCounter(&start);BOOL ready=rp43_read(1u,&anchor,&layout,actual);QueryPerformanceCounter(&end);
            printf("RPA43B_ACTUAL attempt=%u ready=%u busy=%u view_stage=%ld content_stage=%u elapsed_us=%llu reads=%llu bytes=%llu reason=%u index=%u pass=%u final_checks_required=2 same_source_reinclude=1 active_branch_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 ticket_proof=0\n",
                i,ready,mgr_view_busy,(long)mgr_view_failure_stage,mrc_failure_stage,
                (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
                (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.reason,rds_last.index,rds_last.pass);
            if(ready && actual->layout.shown && rp43_measure(i,&actual->map,&actual->layout,frequency))++coherent;
        }
        SecureZeroMemory(actual,sizeof(*actual));SecureZeroMemory(&mgr_job,sizeof(mgr_job));
        SecureZeroMemory(&anchor,sizeof(anchor));SecureZeroMemory(&layout,sizeof(layout));
        if(i<7u && coherent+refusals<2u && GetTickCount()-probe_started<14000u)Sleep(25u);
    }
    SecureZeroMemory(actual,sizeof(*actual));free(actual);
    printf("RPA43B_END attempts=%u coherent=%u coherent_refusals=%u elapsed_ms=%lu reads=%llu bytes=%llu private_payloads=0 native_calls=0 input=0 target_writes=0\n",
        attempts,coherent,refusals,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes);
    return coherent+refusals!=0u;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--preset-active-metadata-v43b"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=RP43_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=RP43_CREATION || *end)return 1;
    target_id=RP43_PID;target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !rp43_modules() || !exact_game_hash())goto done;
    printf("RPA43B_BEGIN pid=%lu creation=%llu session_pinned=1 loaded_core_pinned=1 exact_exe=1 max_attempts=8 stop_total_coherent=2 partial_refusal_not_fullproof=1 max_ms=15000 max_reads=3000000 max_bytes=100663296 max_callbacks=8 active_variant_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 ticket_proof=0 historical_cause_proof=0 pdb=0 own_layout=0 native_calls=0 input=0 target_writes=0 private_payloads=0\n",
        (unsigned long)target_id,(unsigned long long)creation);
    BOOL measured=rp43_probe();
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !rp43_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("RPA43B_POST session=1 loaded_core_pinned=1 exact_exe=1 measured=%u native_calls=0 input=0 target_writes=0\n",measured);
    result=measured?0:2;
done:CloseHandle(target_handle);return result;
}

