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

typedef struct Rp43cSurface {
    BOOL complete,actual,split;
    unsigned first_stage,context_read,count_read,focus_read,capture_read;
    BOOL context_zero,context_preset,context_rules,context_known;
    BOOL modals_read,modals_same,entries_read;int32_t modal_capacity,modal_count;unsigned preset_matches;
    uint32_t counts[4];
    BOOL focus_zero[2],focus_known[2],focus_allowed[2];
    BOOL capture_zero[3],capture_known[3];
    BOOL path,roots,tool_count_one,tool_same,tool_parent,roots_match,tools_empty;
} Rp43cSurface;

typedef struct Rp43Editor {
    Rp43cSurface surface_facts;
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
static BOOL rp43_bootstrap(MapDocument *anchor,MrwLayout *layout) {
    MapDocument discovery={0},active={0};MgrView view={0},again={0};MrwLayout path={0};MgrJob local={0};
    rp43_reset(); /* No stale diagnostics on allocation/scope failure. */
    Rp43Source *pair=calloc(2u,sizeof(*pair));if(!pair)return FALSE;
    BOOL provisional=FALSE,checked=FALSE;RdsScope *scope=rds_begin();if(!scope){free(pair);return FALSE;}
    __try {
        if(!rp43_discovery(&discovery))__leave;
        rp43_stage=104u;if(!mgr_view_snapshot(&discovery,&view) || view.state!=MGR_OPEN)__leave;
        rp43_stage=105u;if(!mrw_layout_snapshot(&view,&path) || !path.shown)__leave;
        rp43_stage=106u;if(!rp43_active_map(&discovery,&path,&active) || !active.loaded)__leave;
        rp43_stage=107u;if(!mgr_view_snapshot(&active,&again) || !mgr_view_same_identity(&view,&again) ||
            !mgr_selection(&active,&local.selection,&local.country))__leave;
        local.document=active;local.view=again;local.serial=local.family=1u;mgr_job=local;
        rp43_stage=108u;
        if(!rp43_source_sample(1u,&active,&path,&pair[0]) || !pair[0].layout.shown ||
           !rp43_source_sample(1u,&active,&path,&pair[1]) || !pair[1].layout.shown ||
           !rp43_source_equal(&pair[0],&pair[1]))__leave;
        provisional=TRUE;rp43_stage=0u;
    } __finally {checked=mrr_finish(scope,provisional,discovery.layout.proof.context);}
    if(checked){*anchor=pair[1].map;*layout=pair[1].layout;}
    else SecureZeroMemory(&mgr_job,sizeof(mgr_job));
    SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);SecureZeroMemory(&local,sizeof(local));
    SecureZeroMemory(&discovery,sizeof(discovery));SecureZeroMemory(&active,sizeof(active));
    SecureZeroMemory(&view,sizeof(view));SecureZeroMemory(&again,sizeof(again));SecureZeroMemory(&path,sizeof(path));return checked;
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

static BOOL rp43c_known(const MrwLayout *l,uintptr_t at) {
    if(!at)return FALSE;
    if(at==l->node[MRW_WINDOW].widget || at==l->view.window ||
       at==l->node[MRW_EDITOR].widget || at==l->node[MRW_CLOSE_BUTTON].widget)return TRUE;
    for(unsigned i=MRW_DELETE_BUTTON;i<=MRW_OVERWRITE_BUTTON;++i)if(at==l->node[i].widget)return TRUE;
    return FALSE;
}
static BOOL rp43c_focus_allowed(const MrwLayout *l,uintptr_t at) {
    if(!at || at==l->node[MRW_WINDOW].widget || at==l->node[MRW_EDITOR].widget ||
       at==l->node[MRW_CLOSE_BUTTON].widget)return TRUE;
    for(unsigned i=MRW_DELETE_BUTTON;i<=MRW_OVERWRITE_BUTTON;++i)
        if(!(l->node[i].flags&0x18u) && at==l->node[i].widget)return TRUE;
    return FALSE;
}
/* Exact original surface return, plus separately observed bounded facts.
 * No predicate, event, native method or new permission is introduced. */
static BOOL rp43c_surface_sample(const Rp43Source *s,uintptr_t target,Rp43cSurface *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!s || !s->loaded || !s->layout.loaded || !s->layout.shown || !target){out->first_stage=1u;return FALSE;}
    const MrwLayout *l=&s->layout;uintptr_t at=0,window=l->node[MRW_WINDOW].widget;LoadGameVector modals={0};
    out->actual=rp43_surface(s,target);
    out->context_read=read_exact(l->view.context+0x110u,&at,8);
    if(out->context_read) {
        out->context_zero=!at;out->context_preset=at==window;out->context_rules=at==l->view.window;
        out->context_known=out->context_preset || out->context_rules;
    }
    out->modals_read=ld_vector(l->view.context+0x2C0u,2u,8u,&modals);
    if(out->modals_read) {
        out->modal_capacity=modals.capacity;out->modal_count=modals.count;
        out->modals_same=!memcmp(&modals,&s->map.layout.proof.modals,sizeof(modals));out->entries_read=TRUE;
        for(unsigned i=0;i<(unsigned)modals.count;++i) {
            at=0;if(!read_exact(modals.array+(uintptr_t)i*8u,&at,8)){out->entries_read=FALSE;break;}
            if(at==window)++out->preset_matches;
        }
    }
    static const unsigned count_offset[]={0x2FCu,0x314u,0x2E4u,0x1CCu};
    static const unsigned focus_offset[]={0x118u,0x120u},capture_offset[]={0x130u,0x148u,0x150u};
    for(unsigned i=0;i<4u;++i)if(read_exact(l->view.context+count_offset[i],&out->counts[i],4))out->count_read|=1u<<i;
    for(unsigned i=0;i<2u;++i) {
        at=0;if(!read_exact(l->view.context+focus_offset[i],&at,8))continue;out->focus_read|=1u<<i;
        out->focus_zero[i]=!at;out->focus_known[i]=rp43c_known(l,at);out->focus_allowed[i]=rp43c_focus_allowed(l,at);
    }
    for(unsigned i=0;i<3u;++i) {
        at=0;if(!read_exact(l->view.context+capture_offset[i],&at,8))continue;out->capture_read|=1u<<i;
        out->capture_zero[i]=!at;out->capture_known[i]=rp43c_known(l,at);
    }
    out->path=rp43_target_path(l,target);Found roots={0};out->roots=discover_gui_dialogs_from_roots(&roots);
    if(out->roots) {
        out->tool_count_one=roots.tool_dialog_count==1u;
        if(out->tool_count_one){out->tool_same=roots.tool_dialogs[0].address==s->map.layout.proof.tool;out->tool_parent=roots.tool_dialogs[0].parent==l->view.root;}
        out->roots_match=gui_roots_match_found(&roots);out->tools_empty=tool_dialogs_empty(&roots);
    }
    /* First refusal in exactly the original short-circuit ordering. */
    if(!out->context_read || !out->context_preset)out->first_stage=2u;
    else if(!out->modals_read)out->first_stage=3u;
    else if(!out->modals_same)out->first_stage=4u;
    else if(!out->entries_read)out->first_stage=5u;
    else if(out->preset_matches!=1u)out->first_stage=6u;
    for(unsigned i=0;i<4u && !out->first_stage;++i)if(!(out->count_read&(1u<<i)) || out->counts[i])out->first_stage=10u+i;
    for(unsigned i=0;i<2u && !out->first_stage;++i)if(!(out->focus_read&(1u<<i)) || !out->focus_allowed[i])out->first_stage=20u+i;
    for(unsigned i=0;i<3u && !out->first_stage;++i)if(!(out->capture_read&(1u<<i)) || !out->capture_zero[i])out->first_stage=30u+i;
    if(!out->first_stage) {
        if(!out->path)out->first_stage=40u;
        else if(!out->roots || !out->tool_count_one)out->first_stage=41u;
        else if(!out->tool_same || !out->tool_parent)out->first_stage=42u;
        else if(!out->roots_match)out->first_stage=43u;
        else if(!out->tools_empty)out->first_stage=44u;
    }
    out->split=!out->first_stage;out->complete=TRUE;
    return out->actual==out->split;
}
static void rp43c_surface_print(unsigned attempt,const Rp43cSurface *s) {
    printf("RPA43C_SURFACE attempt=%u observations_complete=%u actual=%u split=%u first_failure=%u context110_read=%u context110_zero=%u context110_preset=%u context110_rules=%u context110_known=%u modal_read=%u modal_capacity=%d modal_count=%d modal_header_same=%u entries_read=%u preset_matches=%u count_read_mask=%u count2FC=%u count314=%u count2E4=%u count1CC=%u target_path=%u roots=%u tool_count_one=%u tool_same=%u tool_parent=%u roots_match=%u tools_empty=%u source_final2=1 foreground_proof=0 activation_proof=0 absolute_pointers=0\n",
        attempt,s->complete,s->actual,s->split,s->first_stage,s->context_read,s->context_zero,s->context_preset,s->context_rules,s->context_known,
        s->modals_read,s->modal_capacity,s->modal_count,s->modals_same,s->entries_read,s->preset_matches,s->count_read,
        s->counts[0],s->counts[1],s->counts[2],s->counts[3],s->path,s->roots,s->tool_count_one,s->tool_same,s->tool_parent,s->roots_match,s->tools_empty);
    for(unsigned i=0;i<2u;++i)printf("RPA43C_SURFACE_FOCUS attempt=%u slot=%u read=%u zero=%u known=%u allowed=%u source_final2=1 pointer_values=0\n",
        attempt,i,(s->focus_read&(1u<<i))!=0,s->focus_zero[i],s->focus_known[i],s->focus_allowed[i]);
    for(unsigned i=0;i<3u;++i)printf("RPA43C_SURFACE_CAPTURE attempt=%u slot=%u read=%u zero=%u known=%u allowed=%u source_final2=1 pointer_values=0\n",
        attempt,i,(s->capture_read&(1u<<i))!=0,s->capture_zero[i],s->capture_known[i],s->capture_zero[i]);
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
    /* The exact layout Close identity isolates RPM surface from its separate
     * action binder. Neither result grants activation permission. */
    if(!rp43c_surface_sample(s,s->layout.node[MRW_CLOSE_BUTTON].widget,&out->surface_facts))return FALSE;
    out->surface=out->surface_facts.actual;
    for(unsigned i=0;i<2u;++i) {
        uintptr_t at=0;if(!read_exact(s->root.view.context+(i?0x120u:0x118u),&at,8))return FALSE;
        out->focus_zero[i]=!at;out->focus_editor[i]=at==editor;
        out->focus_close[i]=at==s->layout.node[MRW_CLOSE_BUTTON].widget;
    }
    SecureZeroMemory(&close,sizeof(close));rp43_stage=0u;return TRUE;
}
static BOOL rp43_measure(unsigned attempt,const MapDocument *anchor,const MrwLayout *layout,LARGE_INTEGER frequency,BOOL *surface_ready) {
    rp43_reset();
    if(surface_ready)*surface_ready=FALSE; /* Reset before any allocation. */
    Rp43Source *pair=calloc(2u,sizeof(*pair));Rp43Editor metadata[2]={{0}};if(!pair)return FALSE;
    BOOL complete=FALSE,checked=FALSE;LARGE_INTEGER start,end;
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
    printf("RPA43C_SAMPLE attempt=%u observations_complete=%u coherent=%u stage=%u busy=%u view_stage=%ld content_stage=%u elapsed_us=%llu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2 foreground_proof=0 ticket_proof=0 activation_proof=0 payload_bytes_read=0\n",
        attempt,complete,checked,rp43_stage,mgr_view_busy,(long)mgr_view_failure_stage,mrc_failure_stage,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.ranges,rds_last.bytes,
        rds_last.reason,rds_last.index,rds_last.pass);
    if(checked) {
        const Rp43Editor *m=&metadata[1];
        if(surface_ready)*surface_ready=m->surface;
        rp43c_surface_print(attempt,&m->surface_facts);
        printf("RPA43C_EDITOR attempt=%u shown=1 maximum=%u maximum240=%u composing=%u changed_count=%d edited_count=%d callbacks=%u adapter_ready=%u validator_present=%u validator_vt_rva=%llx check_rva=%llx apply_rva=%llx close_binding=%u close_enabled=%u surface_rpm=%u source_final2=1 foreground_proof=0 surface_activation_proof=0 private_payloads=0\n",
            attempt,m->maximum,m->maximum==240u,m->composing,m->group[0].count,m->group[1].count,m->count,m->adapter_ready,
            m->validator!=0,(unsigned long long)(m->validator?m->validator_vt-target_base:0u),
            (unsigned long long)(m->validator?m->validator_check-target_base:0u),(unsigned long long)(m->validator?m->validator_apply-target_base:0u),
            m->close_binding,m->close_enabled,m->surface);
        for(unsigned i=0;i<m->count;++i) {
            const Rp43Callback *c=&m->callback[i];
            printf("RPA43C_CALLBACK attempt=%u index=%u group=%x vt_rva=%llx dispatch_rva=%llx edited_adapter=%u fields_known=%u callee_rva=%llx signed_delta=%ld receiver_rules=%u receiver_editor=%u receiver_window=%u receiver_supply=%u private_payload_read=0 absolute_pointers_printed=0\n",
                attempt,i,c->group?0x420u:0x2D0u,(unsigned long long)(c->vt-target_base),(unsigned long long)(c->dispatch-target_base),
                c->edited_adapter,c->fields_known,(unsigned long long)(c->fields_known?c->callee-target_base:0u),(long)c->delta,
                c->receiver_rules,c->receiver_editor,c->receiver_window,c->receiver_supply);
        }
        for(unsigned i=0;i<2u;++i)printf("RPA43C_FOCUS attempt=%u slot=%u zero=%u editor=%u close=%u source_final2=1 foreground_proof=0\n",
            attempt,i,m->focus_zero[i],m->focus_editor[i],m->focus_close[i]);
    }
    SecureZeroMemory(metadata,sizeof(metadata));SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);return checked;
}
static BOOL rp43_probe(void) {
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0)return FALSE;
    unsigned attempts=0,coherent=0,sources_ready=0,surfaces_ready=0;Rp43Source *actual=calloc(1u,sizeof(*actual));if(!actual)return FALSE;
    for(unsigned i=0;i<8u && coherent<2u && GetTickCount()-probe_started<14000u;++i) {
        ++attempts;MapDocument anchor={0};MrwLayout layout={0};rp43_reset();
        BOOL pinned=rp43_bootstrap(&anchor,&layout);
        printf("RPA43C_BOOTSTRAP attempt=%u ready=%u stage=%u busy=%u view_stage=%ld reason=%u index=%u pass=%u final_checks_required=2 discovery_published=0 helper_local_owner=1 foreground_proof=0\n",
            i,pinned,rp43_stage,mgr_view_busy,(long)mgr_view_failure_stage,rds_last.reason,rds_last.index,rds_last.pass);
        if(pinned) {
            rp43_reset();LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;
            QueryPerformanceCounter(&start);BOOL ready=rp43_read(1u,&anchor,&layout,actual);QueryPerformanceCounter(&end);
            printf("RPA43C_ACTUAL attempt=%u ready=%u busy=%u view_stage=%ld content_stage=%u elapsed_us=%llu reads=%llu bytes=%llu reason=%u index=%u pass=%u final_checks_required=2 same_source_reinclude=1 active_branch_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 ticket_proof=0\n",
                i,ready,mgr_view_busy,(long)mgr_view_failure_stage,mrc_failure_stage,
                (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
                (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.reason,rds_last.index,rds_last.pass);
            if(ready && actual->layout.shown) {
                ++sources_ready;BOOL surface_ready=FALSE;
                if(rp43_measure(i,&actual->map,&actual->layout,frequency,&surface_ready)){++coherent;if(surface_ready)++surfaces_ready;}
            }
        }
        SecureZeroMemory(actual,sizeof(*actual));SecureZeroMemory(&mgr_job,sizeof(mgr_job));
        SecureZeroMemory(&anchor,sizeof(anchor));SecureZeroMemory(&layout,sizeof(layout));
        if(i<7u && coherent<2u && GetTickCount()-probe_started<14000u)Sleep(25u);
    }
    SecureZeroMemory(actual,sizeof(*actual));free(actual);
    printf("RPA43C_END attempts=%u metadata_coherent=%u full_source_reads_ready=%u surface_rpm_ready=%u elapsed_ms=%lu reads=%llu bytes=%llu private_payloads=0 native_calls=0 input=0 target_writes=0\n",
        attempts,coherent,sources_ready,surfaces_ready,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes);
    return coherent!=0u;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--preset-active-metadata-v43c"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=RP43_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=RP43_CREATION || *end)return 1;
    target_id=RP43_PID;target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !rp43_modules() || !exact_game_hash())goto done;
    printf("RPA43C_BEGIN pid=%lu creation=%llu session_pinned=1 loaded_core_pinned=1 exact_exe=1 max_attempts=8 stop_coherent=2 max_ms=15000 max_reads=3000000 max_bytes=100663296 max_callbacks=8 active_variant_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 ticket_proof=0 historical_cause_proof=0 pdb=0 own_layout=0 native_calls=0 input=0 target_writes=0 private_payloads=0\n",
        (unsigned long)target_id,(unsigned long long)creation);
    BOOL measured=rp43_probe();
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !rp43_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("RPA43C_POST session=1 loaded_core_pinned=1 exact_exe=1 measured=%u native_calls=0 input=0 target_writes=0\n",measured);
    result=measured?0:2;
done:CloseHandle(target_handle);return result;
}

