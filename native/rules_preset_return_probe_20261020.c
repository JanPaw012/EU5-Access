/* Pure current-session return diagnostics. Reuses only our V45c scaffold/discovery/bootstrap, never its editor/adapter sampler. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static HANDLE target_handle;
static uintptr_t target_base;
static DWORD target_id,probe_started;
static uint64_t probe_reads,probe_bytes;
static BOOL probe_budget_refused,probe_own_core_refused;
static BOOL probe_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;
    if(bytes && (at>UINTPTR_MAX-bytes || (at<UINT64_C(140714753589248)+9732096u &&
       at+bytes>UINT64_C(140714753589248)))){probe_own_core_refused=TRUE;return FALSE;}
    if(++probe_reads>3000000u || bytes>96u*1024u*1024u-probe_bytes ||
       GetTickCount()-probe_started>=15000u){probe_budget_refused=TRUE;return FALSE;}
    probe_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD probe_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(target_handle,0,out,&size)?size:0;
}
#define GetCurrentProcess() target_handle
#define GetCurrentProcessId() target_id
#define GetModuleHandleW(x) ((HMODULE)target_base)
#define GetModuleFileNameW(m,p,c) probe_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(target_handle,a,b,c)
#define ReadProcessMemory probe_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
/* This read-only helper measures source reads while Codex has focus.
 * It does not certify focus/activation. All memory guards remain real. */
#define own_window_foreground() TRUE
#include "map_controller.inc"
#include "map_rules_content.inc"
#include "map_rules_controls_binding.inc"
#include "tooltip_engine.inc"
#include "tooltip_map_source.inc"
#include "tooltip_natural_prepare.inc"
#include "tooltip_natural_nested_prepare.inc"
#include "tooltip_owned_tree.inc"
#include "tooltip_key_bindings.inc"
#include "tooltip_document.c"
#undef ReadProcessMemory

/* This diagnostic is exclusively for the active private variant. If the
 * window closes during a new scope, refuse the original reader's CLOSED
 * branch rather than attempting an ordinary lobby snapshot as a fallback. */
static BOOL rpr20_ordinary_snapshot_refused(MapDocument *out) {
    if(out)SecureZeroMemory(out,sizeof(*out));return FALSE;
}

/* Reuse the exact source AFTER the diagnostic foreground macro. The old
 * scaffold included it before that macro. No production source is edited. */
#undef EU5ACCESS_MAP_RULES_PRESET_SOURCE
#define MrwSource Rpr20Source
#define MrwParentClosed Rpr20ParentClosed
#define mrw_modal_stamp rpr20_modal_stamp
#define mrw_lobby_sample rpr20_lobby_sample
#define mrw_active_map rpr20_active_map
#define mrw_source_sample rpr20_source_sample
#define mrw_source_equal rpr20_source_equal
#define mrw_read rpr20_read
#define mrw_parent_closed_sample rpr20_parent_closed_sample
#define mrw_parent_closed rpr20_parent_closed
#define mrw_target_path rpr20_target_path
#define mrw_modal_current rpr20_modal_current
#define mrw_surface rpr20_surface
#define mp_snapshot rpr20_ordinary_snapshot_refused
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
#undef mrw_modal_current
#undef mrw_surface

#define RPR20_PID 16276u
#define RPR20_CREATION UINT64_C(134369197415506678)
#define RPR20_EXE_BASE UINT64_C(140700125233152)
#define RPR20_EXE_SIZE 144310272u
#define RPR20_CORE_BASE UINT64_C(140714753589248)
#define RPR20_CORE_SIZE 9732096u
static DWORD rpr20_image_size;
static unsigned rpr20_stage;
static BOOL rpr20_modules(void) {
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,target_id);
    if(snap==INVALID_HANDLE_VALUE)return FALSE;
    MODULEENTRY32W m={0};m.dwSize=sizeof(m);unsigned exe=0,core=0;uintptr_t base=0;DWORD size=0;BOOL valid=TRUE;
    if(Module32FirstW(snap,&m)) {
        do {
            if(!_wcsicmp(m.szModule,L"eu5.exe")) {
                ++exe;base=(uintptr_t)m.modBaseAddr;size=m.modBaseSize;
                if(_wcsicmp(m.szExePath,L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Europa Universalis V\\binaries\\eu5.exe"))valid=FALSE;
            }
            if(!_wcsicmp(m.szModule,L"EU5AccessCore.dll")) {
                ++core;if((uint64_t)(uintptr_t)m.modBaseAddr!=RPR20_CORE_BASE || m.modBaseSize!=RPR20_CORE_SIZE ||
                   _wcsicmp(m.szExePath,L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Europa Universalis V\\binaries\\EU5AccessCore.dll"))valid=FALSE;
            }
        }while(Module32NextW(snap,&m));
    }
    CloseHandle(snap);
    if(!valid || exe!=1u || core!=1u || (uint64_t)base!=RPR20_EXE_BASE || size!=RPR20_EXE_SIZE ||
       (target_base && target_base!=base) ||
       (rpr20_image_size && rpr20_image_size!=size))return FALSE;
    target_base=base;rpr20_image_size=size;return TRUE;
}
static void rpr20_reset(void) {
    rpr20_stage=0;mgr_view_busy=FALSE;mrc_failure_stage=0u;InterlockedExchange(&mgr_view_failure_stage,0);
    ZeroMemory(&rds_last,sizeof(rds_last));
}
/* A fresh, unexported identity prefix. This helper never substitutes an
 * ordinary ng_lobby_ready/mp_snapshot for the active preset source and
 * grants no permission from the partial prefix. */
static BOOL rpr20_discovery(MapDocument *out) {
    MapDocument d={0};NgLobbyProof *p=&d.layout.proof;Found roots={0};uintptr_t owner=0;
    unsigned char repeat[GUI_ROOT_SLOTS*16u];
    rpr20_stage=101u;
    if(!ng_session_identity_sample(&p->session) || p->session.phase!=1u ||
       !read_exact(p->session.handler+0x10u,&p->model,8) ||
       !ng_session_typed(p->model,0x647BAA0u,&p->model_vtable) ||
       !ng_session_typed(p->model+0x10u,0x647C570u,&p->model_secondary) ||
       !ach_pdx_equals(p->model+0x40u,"lobbyview") ||
       !read_exact(p->model+0x60u,&p->handler_backlink,8) || p->handler_backlink!=p->session.handler ||
       !read_exact(p->model+0x28u,&owner,8) ||
       !ng_lobby_node(owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",0x6020u,&p->node[0]))return FALSE;
    p->owner=owner;p->layer=p->node[0].parent;p->context=p->node[0].context;
    rpr20_stage=102u;
    if(!ng_lobby_node(p->layer,WIDGET_VTABLE_RVA,"_layer_",0x4120u,&p->node[1]))return FALSE;
    p->root=p->node[1].parent;
    if(p->owner==p->layer || p->root==p->owner || p->root==p->layer ||
       !ng_lobby_node(p->root,WIDGET_VTABLE_RVA,"_root_",0x4120u,&p->node[2]) || p->node[2].parent ||
       p->node[1].context!=p->context || p->node[2].context!=p->context ||
       !read_exact(p->context+0xD8u,&p->context_root,8) || p->context_root!=p->root ||
       !ng_lobby_children(p->layer,p->owner,&p->layer_children) ||
       !ng_lobby_children(p->root,p->layer,&p->root_children))return FALSE;
    rpr20_stage=103u;
    if(!discover_gui_dialogs_from_roots(&roots) || roots.tool_dialog_count!=1u ||
       roots.tool_dialogs[0].parent!=p->root || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots))return FALSE;
    p->tool=roots.tool_dialogs[0].address;p->tool_parent=roots.tool_dialogs[0].parent;p->tool_flags=roots.tool_dialogs[0].state&0xFFFFFu;
    if(!read_exact(target_base+GUI_ROOT_TABLE_RVA,p->root_table,sizeof(p->root_table)) ||
       !read_exact(target_base+0x8432B6Cu,&p->type,4) || !p->type || p->type==UINT32_MAX || !ng_lobby_record(p) ||
       !mp_vars_sample(p,&d.vars) || !d.vars.known || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots) ||
       !read_exact(target_base+GUI_ROOT_TABLE_RVA,repeat,sizeof(repeat)) || memcmp(p->root_table,repeat,sizeof(repeat)))return FALSE;
    d.loaded=TRUE;d.count=MP_ITEM_COUNT;*out=d;return TRUE;
}
static BOOL rpr20_bootstrap(MapDocument *anchor,MrwLayout *layout) {
    MapDocument discovery={0},active={0};MgrView view={0},again={0};MrwLayout path={0};MgrJob local={0};
    rpr20_reset(); /* No stale diagnostics on allocation/scope failure. */
    Rpr20Source *pair=calloc(2u,sizeof(*pair));if(!pair)return FALSE;
    BOOL provisional=FALSE,checked=FALSE;RdsScope *scope=rds_begin();if(!scope){free(pair);return FALSE;}
    __try {
        if(!rpr20_discovery(&discovery))__leave;
        rpr20_stage=104u;if(!mgr_view_snapshot(&discovery,&view) || view.state!=MGR_OPEN)__leave;
        rpr20_stage=105u;if(!mrw_layout_snapshot(&view,&path) || !path.shown)__leave;
        rpr20_stage=106u;if(!rpr20_active_map(&discovery,&path,&active) || !active.loaded)__leave;
        rpr20_stage=107u;if(!mgr_view_snapshot(&active,&again) || !mgr_view_same_identity(&view,&again) ||
            !mgr_selection(&active,&local.selection,&local.country))__leave;
        local.document=active;local.view=again;local.serial=local.family=1u;mgr_job=local;
        rpr20_stage=108u;
        if(!rpr20_source_sample(1u,&active,&path,&pair[0]) || !pair[0].layout.shown ||
           !rpr20_source_sample(1u,&active,&path,&pair[1]) || !pair[1].layout.shown ||
           !rpr20_source_equal(&pair[0],&pair[1]))__leave;
        provisional=TRUE;rpr20_stage=0u;
    } __finally {checked=mrr_finish(scope,provisional,discovery.layout.proof.context);}
    if(checked){*anchor=pair[1].map;*layout=pair[1].layout;}
    else SecureZeroMemory(&mgr_job,sizeof(mgr_job));
    SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);SecureZeroMemory(&local,sizeof(local));
    SecureZeroMemory(&discovery,sizeof(discovery));SecureZeroMemory(&active,sizeof(active));
    SecureZeroMemory(&view,sizeof(view));SecureZeroMemory(&again,sizeof(again));SecureZeroMemory(&path,sizeof(path));return checked;
}

/* The real navigation reader, re-included only to bind the same production
 * source helpers after the explicit diagnostic foreground stub. NAV_BACK
 * always skips both title and preset-name reading. No resident UI is read. */
#undef EU5ACCESS_MAP_RULES_PRESET_READ
#define MrwSource Rpr20Source
#define mrw_source_sample rpr20_source_sample
#define mrw_source_equal rpr20_source_equal
#define mrw_modal_current rpr20_modal_current
#define mrw_target_path rpr20_target_path
#define mrw_display_sample rpr20_display_sample
#define mrw_navigation_read rpr20_navigation_read
#include "map_rules_preset_read.inc"
#undef MrwSource
#undef mrw_source_sample
#undef mrw_source_equal
#undef mrw_modal_current
#undef mrw_target_path
#undef mrw_display_sample
#undef mrw_navigation_read

typedef struct Rpr20Node {
    MgrNode node;
    float position[2],size[2],scale[2];
    unsigned char position_mode[2];
    unsigned role,slot,matches,canvas_result;
    BOOL parent_member,local_direct;
    uintptr_t material,material_vtable,material_method;
    unsigned material_read_mask;
} Rpr20Node;
typedef struct Rpr20Metadata {
    Rpr20Node path[MGR_PATH_LIMIT],special;
    Rpr20Node close_child[8];
    unsigned path_count;
    unsigned close_children_count,close_children_sampled;
    BOOL binding,enabled,modal,surface,path_ready,special_named,special_known;
    BOOL focus_zero[2],focus_close[2],capture_zero[3];
    uint32_t counts[4];
    LoadGameVector modals;
    uint32_t modal_flags[2];unsigned modal_vt[2];
    BOOL modal_preset[2],modal_hidden[2],modal_parent[2],modal_context[2];
    unsigned special_vt[8];uint32_t special_flags[8];
    BOOL special_children_known[8],special_children_parent[8],special_children_context[8];
    unsigned special_children_sampled,special_children_count,stage;
    BOOL selected_valid,empty_catalog;
    unsigned catalog_count;
} Rpr20Metadata;
static unsigned rpr20_rva(uintptr_t at) {
    return at>=target_base && at-target_base<rpr20_image_size?(unsigned)(at-target_base):0u;
}
static BOOL rpr20_widget_class(uintptr_t vt) {
    return vt==target_base+WIDGET_VTABLE_RVA || vt==target_base+UBER_WIDGET_VTABLE_RVA ||
        vt==target_base+WINDOW_VTABLE_RVA || vt==target_base+BUTTON_VTABLE_RVA ||
        vt==target_base+TEXT_VTABLE_RVA || mpp_container(vt);
}
static BOOL rpr20_node(uintptr_t at,uintptr_t context,Rpr20Node *out) {
    if(!mgr_node(at,context,&out->node) ||
       !read_exact(at+0x118u,out->scale,8) || !read_exact(at+0x120u,out->position,8) ||
       !read_exact(at+0x130u,out->size,8) || !read_exact(at+0x151u,out->position_mode,2))return FALSE;
    out->local_direct=out->position_mode[0]==0x11u && out->position_mode[1]==0x11u;
    out->canvas_result=tnc_current(mgr_canvas_read,NULL,context,at,!(out->node.flags&8u),&out->node.canvas);
    if(!read_exact(at+0xD0u,&out->material,8))return FALSE;
    out->material_read_mask=1u;
    if(ld_pointer(out->material) && read_exact(out->material,&out->material_vtable,8)) {
        out->material_read_mask|=2u;
        if(rpr20_rva(out->material_vtable) && out->material_vtable<=UINTPTR_MAX-0x38u &&
           read_exact(out->material_vtable+0x30u,&out->material_method,8))out->material_read_mask|=4u;
    }
    return TRUE;
}
static BOOL rpr20_metadata(const Rpr20Source *source,Rpr20Metadata *out) {
    MrwBinding close={0};uintptr_t context=source->layout.view.context,at=0;
    out->stage=1u;out->binding=mrw_binding(&source->layout,MRW_CLOSE,&close);
    out->enabled=out->binding && close.enabled;
    if(!out->binding)return FALSE;
    out->modal=rpr20_modal_current(&source->map.layout.proof,&source->layout);
    out->surface=rpr20_surface(source,close.button);out->path_ready=rpr20_target_path(&source->layout,close.button);
    out->catalog_count=(unsigned)source->presets.count;out->empty_catalog=!source->presets.count;
    out->selected_valid=source->model.selected<0 || source->model.selected<source->presets.count;
    const unsigned counts[]={0x2FCu,0x314u,0x2E4u,0x1CCu},capture[]={0x130u,0x148u,0x150u};
    out->stage=2u;
    for(unsigned i=0;i<4u;++i)if(!read_exact(context+counts[i],&out->counts[i],4))return FALSE;
    for(unsigned i=0;i<2u;++i) {
        if(!read_exact(context+(i?0x120u:0x118u),&at,8))return FALSE;
        out->focus_zero[i]=!at;out->focus_close[i]=at==close.button;
    }
    for(unsigned i=0;i<3u;++i) {if(!read_exact(context+capture[i],&at,8))return FALSE;out->capture_zero[i]=!at;}
    out->stage=3u;
    if(!ld_vector(context+0x2C0u,2u,8u,&out->modals))return FALSE;
    for(unsigned i=0;i<(unsigned)out->modals.count;++i) {
        uintptr_t vt=0,parent=0,ctx=0;
        if(!read_exact(out->modals.array+(uintptr_t)i*8u,&at,8) || !ld_pointer(at) ||
           !read_exact(at,&vt,8) || !read_exact(at+0xD8u,&out->modal_flags[i],4) ||
           !read_exact(at+0xF0u,&parent,8) || !read_exact(at+0xE0u,&ctx,8))return FALSE;
        out->modal_vt[i]=rpr20_rva(vt);out->modal_preset[i]=at==source->layout.node[MRW_WINDOW].widget;
        out->modal_hidden[i]=at==source->map.layout.proof.modal;
        out->modal_parent[i]=parent==(out->modal_preset[i]?source->layout.node[MRW_WINDOW].parent:source->map.layout.proof.layer);
        out->modal_context[i]=ctx==context;
    }
    out->stage=4u;at=close.button;uintptr_t child=0;
    while(at && out->path_count<MGR_PATH_LIMIT) {
        Rpr20Node *n=&out->path[out->path_count];
        for(unsigned i=0;i<out->path_count;++i)if(out->path[i].node.widget==at)return FALSE;
        if(!rpr20_node(at,context,n))return FALSE;
        n->role=at==close.button?1u:at==source->layout.node[MRW_WINDOW].widget?2u:
            at==source->layout.view.window?3u:at==source->layout.view.root?4u:0u;
        if(child) {
            n->parent_member=mgr_membership(&n->node,child);n->slot=UINT32_MAX;
            for(unsigned i=0;i<n->node.count;++i) {
                uintptr_t member=0;if(!read_exact(n->node.children+(uintptr_t)i*8u,&member,8))return FALSE;
                if(member==child){++n->matches;n->slot=i;}
            }
        }
        ++out->path_count;if(at==source->layout.view.root)break;
        child=at;at=n->node.parent;
    }
    if(!out->path_count || out->path[out->path_count-1u].node.widget!=source->layout.view.root)return FALSE;
    out->close_children_count=out->path[0].node.count;
    out->close_children_sampled=out->close_children_count<8u?out->close_children_count:8u;
    for(unsigned i=0;i<out->close_children_sampled;++i) {
        uintptr_t widget=0,vt=0;
        if(!read_exact(out->path[0].node.children+(uintptr_t)i*8u,&widget,8) ||
           !ld_pointer(widget) || !read_exact(widget,&vt,8) || !rpr20_widget_class(vt) ||
           !rpr20_node(widget,context,&out->close_child[i]))return FALSE;
        out->close_child[i].role=5u;out->close_child[i].slot=i;
        out->close_child[i].parent_member=out->close_child[i].node.parent==close.button && mgr_membership(&out->path[0].node,widget);
    }
    out->stage=5u;
    if(!read_exact(context+0xE0u,&at,8) || !ld_pointer(at))return FALSE;
    uintptr_t vt=0;if(!read_exact(at,&vt,8))return FALSE;
    out->special_known=rpr20_widget_class(vt);
    if(!out->special_known)return FALSE;
    out->special_named=object_name_is(at,"_tooltip_root_");
    if(!rpr20_node(at,context,&out->special))return FALSE;
    out->special_children_count=out->special.node.count;
    out->special_children_sampled=out->special.node.count<8u?out->special.node.count:8u;
    for(unsigned i=0;i<out->special_children_sampled;++i) {
        uintptr_t widget=0,parent=0,ctx=0;
        if(!read_exact(out->special.node.children+(uintptr_t)i*8u,&widget,8) || !ld_pointer(widget) ||
           !read_exact(widget,&vt,8))return FALSE;
        out->special_vt[i]=rpr20_rva(vt);out->special_children_known[i]=rpr20_widget_class(vt);
        if(!out->special_children_known[i])continue; /* Unknown type is a leaf. */
        if(!read_exact(widget+0xF0u,&parent,8) || !read_exact(widget+0xE0u,&ctx,8) ||
           !read_exact(widget+0xD8u,&out->special_flags[i],4))return FALSE;
        out->special_children_parent[i]=parent==out->special.node.widget;out->special_children_context[i]=ctx==context;
    }
    out->stage=0u;return TRUE;
}
static void rpr20_print_node(unsigned round,unsigned index,const Rpr20Node *n) {
    printf("RPR20_NODE round=%u index=%u role=%u vt_rva=%X flags=%X count=%u capacity=%u parent_member=%u matches=%u slot=%u raw_x=%.6g raw_y=%.6g size_w=%.6g size_h=%.6g scale_x=%.6g scale_y=%.6g mode_x=%u mode_y=%u local_direct=%u canvas_result=%u canvas_index=%d canvas_table_count=%u animations=%u transition0=%d transition1=%d active00=%u active01=%u active10=%u active11=%u material_present=%u material_read_mask=%u material_vt_rva=%X material_method_rva=%X computed_screen_rect=0 native_pick_proof=0 material_hit_proof=0\n",
        round,index,n->role,rpr20_rva(n->node.vtable),n->node.flags,n->node.count,n->node.capacity,n->parent_member,n->matches,n->slot,
        n->position[0],n->position[1],n->size[0],n->size[1],n->scale[0],n->scale[1],n->position_mode[0],n->position_mode[1],
        n->local_direct,n->canvas_result,n->node.canvas.index,n->node.canvas.table.count,n->node.canvas.animations.count,
        n->node.canvas.transition[0],n->node.canvas.transition[1],n->node.canvas.active[0][0],n->node.canvas.active[0][1],
        n->node.canvas.active[1][0],n->node.canvas.active[1][1],n->material!=0,n->material_read_mask,
        rpr20_rva(n->material_vtable),rpr20_rva(n->material_method));
}
static BOOL rpr20_measure(unsigned round,const Rpr20Source *expected,LARGE_INTEGER frequency) {
    rpr20_reset();BOOL complete=FALSE,coherent=FALSE;LARGE_INTEGER start,end;QueryPerformanceCounter(&start);
    Rpr20Source *pair=calloc(2u,sizeof(*pair));Rpr20Metadata *metadata=calloc(2u,sizeof(*metadata));
    if(!pair || !metadata)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    __try {
        if(!rpr20_source_sample(1u,&expected->map,&expected->layout,&pair[0]) || !pair[0].layout.shown ||
           !rpr20_metadata(&pair[0],&metadata[0]) || !rpr20_metadata(&pair[0],&metadata[1]) ||
           memcmp(&metadata[0],&metadata[1],sizeof(*metadata)) ||
           !rpr20_source_sample(1u,&expected->map,&expected->layout,&pair[1]) ||
           !rpr20_source_equal(&pair[0],&pair[1]))__leave;
        complete=TRUE;
    } __finally {coherent=mrr_finish(scope,complete,expected->layout.view.context);}
done:QueryPerformanceCounter(&end);
    printf("RPR20_METADATA round=%u observations_complete=%u coherent=%u final2=%u stage=%u view_stage=%ld busy=%u elapsed_us=%llu ranges=%u bytes=%u reason=%u failure_index=%u pass=%u foreground_proof=0 native_pick_proof=0\n",
        round,complete,coherent,coherent,metadata?metadata[0].stage:0u,(long)mgr_view_failure_stage,mgr_view_busy,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(coherent) {
        const Rpr20Metadata *m=&metadata[0];
        printf("RPR20_SURFACE round=%u source_ready=1 close_binding=%u enabled=%u modal=%u surface=%u target_path=%u catalog_count=%u empty_catalog=%u selected_valid=%u count2FC=%u count314=%u count2E4=%u count1CC=%u focus0_zero=%u focus0_close=%u focus1_zero=%u focus1_close=%u capture0_zero=%u capture1_zero=%u capture2_zero=%u modals=%d modal_capacity=%d coherent_refusal=%u\n",
            round,m->binding,m->enabled,m->modal,m->surface,m->path_ready,m->catalog_count,m->empty_catalog,m->selected_valid,
            m->counts[0],m->counts[1],m->counts[2],m->counts[3],m->focus_zero[0],m->focus_close[0],m->focus_zero[1],m->focus_close[1],
            m->capture_zero[0],m->capture_zero[1],m->capture_zero[2],m->modals.count,m->modals.capacity,!m->surface);
        for(unsigned i=0;i<(unsigned)m->modals.count;++i)
            printf("RPR20_MODAL round=%u index=%u vt_rva=%X flags=%X preset=%u hidden=%u parent_known=%u context_same=%u\n",
                round,i,m->modal_vt[i],m->modal_flags[i],m->modal_preset[i],m->modal_hidden[i],m->modal_parent[i],m->modal_context[i]);
        for(unsigned i=0;i<m->path_count;++i)rpr20_print_node(round,i,&m->path[i]);
        printf("RPR20_CLOSE_CHILDREN round=%u count=%u sampled=%u full_source_requires_count_zero=1 native_pick_result_unknown=1\n",
            round,m->close_children_count,m->close_children_sampled);
        for(unsigned i=0;i<m->close_children_sampled;++i)rpr20_print_node(round,MGR_PATH_LIMIT+1u+i,&m->close_child[i]);
        printf("RPR20_SPECIAL round=%u named=%u known=%u children=%u sampled=%u\n",round,m->special_named,m->special_known,m->special_children_count,m->special_children_sampled);
        rpr20_print_node(round,MGR_PATH_LIMIT,&m->special);
        for(unsigned i=0;i<m->special_children_sampled;++i)
            printf("RPR20_SPECIAL_CHILD round=%u index=%u vt_rva=%X flags=%X class_known=%u parent_same=%u context_same=%u\n",
                round,i,m->special_vt[i],m->special_flags[i],m->special_children_known[i],m->special_children_parent[i],m->special_children_context[i]);
    }
    if(pair){SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);}if(metadata){SecureZeroMemory(metadata,2u*sizeof(*metadata));free(metadata);}
    return coherent;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--preset-return-v1"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=RPR20_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=RPR20_CREATION || *end)return 1;
    target_id=RPR20_PID;target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !rpr20_modules() || !exact_game_hash())goto done;
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0)goto done;
    printf("RPR20_BEGIN session_pinned=1 installed_core=6C7C cycles=3 max_ms=15000 max_reads=3000000 max_bytes=100663296 active_variant_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 helper_local_ticket=1 resident_ticket_proof=0 generation_proof=0 historical_request_proof=0 pdb=0 own_layout=0 editor_payload_fields=0 title=0 preset_name=0 native_calls=0 native_pick=0 input=0 target_writes=0\n");
    unsigned cycles=0,returns=0,metadata_ready=0;Rpr20Source *source=calloc(1u,sizeof(*source)),*out=calloc(1u,sizeof(*out));
    if(!source || !out){free(source);free(out);goto done;}
    for(;cycles<3u && GetTickCount()-probe_started<14000u;++cycles) {
        MapDocument anchor={0};MrwLayout layout={0};rpr20_reset();BOOL ready=rpr20_bootstrap(&anchor,&layout);
        printf("RPR20_BOOTSTRAP round=%u ready=%u stage=%u view_stage=%ld busy=%u reason=%u index=%u pass=%u\n",
            cycles,ready,rpr20_stage,(long)mgr_view_failure_stage,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
        BOOL source_ready=FALSE;
        if(ready) {
            rpr20_reset();LARGE_INTEGER source_start,source_end;QueryPerformanceCounter(&source_start);
            source_ready=rpr20_read(1u,&anchor,&layout,source);QueryPerformanceCounter(&source_end);
            printf("RPR20_SOURCE round=%u ready=%u final2=%u elapsed_us=%llu view_stage=%ld busy=%u reason=%u index=%u pass=%u\n",
                cycles,source_ready,source_ready,(unsigned long long)((source_end.QuadPart-source_start.QuadPart)*1000000/frequency.QuadPart),
                (long)mgr_view_failure_stage,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
        }
        if(source_ready) {
            MrwNavigation before={0},after={0};MrwReadDisplay display={0};LARGE_INTEGER start,end_time;rpr20_reset();
            QueryPerformanceCounter(&start);BOOL valid=rpr20_navigation_read(1u,source,&before,NAV_BACK,out,&after,&display);QueryPerformanceCounter(&end_time);
            uint64_t elapsed=(uint64_t)((end_time.QuadPart-start.QuadPart)*1000000/frequency.QuadPart);
            printf("RPR20_RETURN round=%u ready=%u final2=%u elapsed_us=%llu read_only_within_300ms=%u empty_display=%u shown=%u catalog_count=%d view_stage=%ld busy=%u reason=%u index=%u pass=%u controller_intent_proof=0 foreground_proof=0 resident_ticket_proof=0 native_pick_proof=0\n",
                cycles,valid,valid,(unsigned long long)elapsed,elapsed<300000u,!display.title[0] && !display.name[0],valid && out->layout.shown,
                valid?out->presets.count:0,(long)mgr_view_failure_stage,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
            if(valid)++returns;
            if(rpr20_measure(cycles,source,frequency))++metadata_ready;
            SecureZeroMemory(&display,sizeof(display));SecureZeroMemory(&after,sizeof(after));
        }
        SecureZeroMemory(source,sizeof(*source));SecureZeroMemory(out,sizeof(*out));SecureZeroMemory(&mgr_job,sizeof(mgr_job));
        SecureZeroMemory(&anchor,sizeof(anchor));SecureZeroMemory(&layout,sizeof(layout));
        if(cycles<2u && GetTickCount()-probe_started<14000u)Sleep(25u);
    }
    SecureZeroMemory(source,sizeof(*source));SecureZeroMemory(out,sizeof(*out));free(source);free(out);
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !rpr20_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("RPR20_END cycles=%u returns_ready=%u metadata_coherent=%u elapsed_ms=%lu reads=%llu bytes=%llu budget_refused=%u own_core_read_refused=%u session_post=1 exact_exe_post=1 loaded_core_post=1 native_calls=0 input=0 target_writes=0\n",
        cycles,returns,metadata_ready,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes,
        probe_budget_refused,probe_own_core_refused);
    result=metadata_ready && !probe_budget_refused && !probe_own_core_refused?0:3;
done:CloseHandle(target_handle);return result;
}
