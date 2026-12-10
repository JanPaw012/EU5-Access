/* Fresh MRW Pick-hit metadata. Reuses our reviewed return scaffold and exact
 * discovery/bootstrap only; does not execute any old probe or read its payloads. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
static HANDLE target_handle;
static uintptr_t target_base;
static DWORD target_id,probe_started;
static uint64_t probe_reads,probe_bytes;
static BOOL probe_budget_refused,probe_own_core_refused;
static BOOL probe_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;
    if(bytes && (at>UINTPTR_MAX-bytes || (at<UINT64_C(140714560323584)+9744384u &&
       at+bytes>UINT64_C(140714560323584)))){probe_own_core_refused=TRUE;return FALSE;}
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
static BOOL rph20_ordinary_snapshot_refused(MapDocument *out) {
    if(out)SecureZeroMemory(out,sizeof(*out));return FALSE;
}

/* Reuse the exact source AFTER the diagnostic foreground macro. The old
 * scaffold included it before that macro. No production source is edited. */
#undef EU5ACCESS_MAP_RULES_PRESET_SOURCE
#define MrwSource Rph20Source
#define MrwParentClosed Rph20ParentClosed
#define mrw_modal_stamp rph20_modal_stamp
#define mrw_lobby_sample rph20_lobby_sample
#define mrw_active_map rph20_active_map
#define mrw_source_sample rph20_source_sample
#define mrw_source_equal rph20_source_equal
#define mrw_read rph20_read
#define mrw_parent_closed_sample rph20_parent_closed_sample
#define mrw_parent_closed rph20_parent_closed
#define mrw_target_path rph20_target_path
#define mrw_modal_current rph20_modal_current
#define mrw_surface rph20_surface
#define mp_snapshot rph20_ordinary_snapshot_refused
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

#define RPH20_PID 23452u
#define RPH20_CREATION UINT64_C(134369272711482984)
#define RPH20_EXE_BASE UINT64_C(140700125233152)
#define RPH20_EXE_SIZE 144310272u
#define RPH20_CORE_BASE UINT64_C(140714560323584)
#define RPH20_CORE_SIZE 9744384u
static DWORD rph20_image_size;
static unsigned rph20_stage;
static BOOL rph20_modules(void) {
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
                ++core;if((uint64_t)(uintptr_t)m.modBaseAddr!=RPH20_CORE_BASE || m.modBaseSize!=RPH20_CORE_SIZE ||
                   _wcsicmp(m.szExePath,L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Europa Universalis V\\binaries\\EU5AccessCore.dll"))valid=FALSE;
            }
        }while(Module32NextW(snap,&m));
    }
    CloseHandle(snap);
    if(!valid || exe!=1u || core!=1u || (uint64_t)base!=RPH20_EXE_BASE || size!=RPH20_EXE_SIZE ||
       (target_base && target_base!=base) ||
       (rph20_image_size && rph20_image_size!=size))return FALSE;
    target_base=base;rph20_image_size=size;return TRUE;
}
static void rph20_reset(void) {
    rph20_stage=0;mgr_view_busy=FALSE;mrc_failure_stage=0u;InterlockedExchange(&mgr_view_failure_stage,0);
    ZeroMemory(&rds_last,sizeof(rds_last));
}
/* A fresh, unexported identity prefix. This helper never substitutes an
 * ordinary ng_lobby_ready/mp_snapshot for the active preset source and
 * grants no permission from the partial prefix. */
static BOOL rph20_discovery(MapDocument *out) {
    MapDocument d={0};NgLobbyProof *p=&d.layout.proof;Found roots={0};uintptr_t owner=0;
    unsigned char repeat[GUI_ROOT_SLOTS*16u];
    rph20_stage=101u;
    if(!ng_session_identity_sample(&p->session) || p->session.phase!=1u ||
       !read_exact(p->session.handler+0x10u,&p->model,8) ||
       !ng_session_typed(p->model,0x647BAA0u,&p->model_vtable) ||
       !ng_session_typed(p->model+0x10u,0x647C570u,&p->model_secondary) ||
       !ach_pdx_equals(p->model+0x40u,"lobbyview") ||
       !read_exact(p->model+0x60u,&p->handler_backlink,8) || p->handler_backlink!=p->session.handler ||
       !read_exact(p->model+0x28u,&owner,8) ||
       !ng_lobby_node(owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",0x6020u,&p->node[0]))return FALSE;
    p->owner=owner;p->layer=p->node[0].parent;p->context=p->node[0].context;
    rph20_stage=102u;
    if(!ng_lobby_node(p->layer,WIDGET_VTABLE_RVA,"_layer_",0x4120u,&p->node[1]))return FALSE;
    p->root=p->node[1].parent;
    if(p->owner==p->layer || p->root==p->owner || p->root==p->layer ||
       !ng_lobby_node(p->root,WIDGET_VTABLE_RVA,"_root_",0x4120u,&p->node[2]) || p->node[2].parent ||
       p->node[1].context!=p->context || p->node[2].context!=p->context ||
       !read_exact(p->context+0xD8u,&p->context_root,8) || p->context_root!=p->root ||
       !ng_lobby_children(p->layer,p->owner,&p->layer_children) ||
       !ng_lobby_children(p->root,p->layer,&p->root_children))return FALSE;
    rph20_stage=103u;
    if(!discover_gui_dialogs_from_roots(&roots) || roots.tool_dialog_count!=1u ||
       roots.tool_dialogs[0].parent!=p->root || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots))return FALSE;
    p->tool=roots.tool_dialogs[0].address;p->tool_parent=roots.tool_dialogs[0].parent;p->tool_flags=roots.tool_dialogs[0].state&0xFFFFFu;
    if(!read_exact(target_base+GUI_ROOT_TABLE_RVA,p->root_table,sizeof(p->root_table)) ||
       !read_exact(target_base+0x8432B6Cu,&p->type,4) || !p->type || p->type==UINT32_MAX || !ng_lobby_record(p) ||
       !mp_vars_sample(p,&d.vars) || !d.vars.known || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots) ||
       !read_exact(target_base+GUI_ROOT_TABLE_RVA,repeat,sizeof(repeat)) || memcmp(p->root_table,repeat,sizeof(repeat)))return FALSE;
    d.loaded=TRUE;d.count=MP_ITEM_COUNT;*out=d;return TRUE;
}
static BOOL rph20_bootstrap(MapDocument *anchor,MrwLayout *layout) {
    MapDocument discovery={0},active={0};MgrView view={0},again={0};MrwLayout path={0};MgrJob local={0};
    rph20_reset(); /* No stale diagnostics on allocation/scope failure. */
    Rph20Source *pair=calloc(2u,sizeof(*pair));if(!pair)return FALSE;
    BOOL provisional=FALSE,checked=FALSE;RdsScope *scope=rds_begin();if(!scope){free(pair);return FALSE;}
    __try {
        if(!rph20_discovery(&discovery))__leave;
        rph20_stage=104u;if(!mgr_view_snapshot(&discovery,&view) || view.state!=MGR_OPEN)__leave;
        rph20_stage=105u;if(!mrw_layout_snapshot(&view,&path) || !path.shown)__leave;
        rph20_stage=106u;if(!rph20_active_map(&discovery,&path,&active) || !active.loaded)__leave;
        rph20_stage=107u;if(!mgr_view_snapshot(&active,&again) || !mgr_view_same_identity(&view,&again) ||
            !mgr_selection(&active,&local.selection,&local.country))__leave;
        local.document=active;local.view=again;local.serial=local.family=1u;mgr_job=local;
        rph20_stage=108u;
        if(!rph20_source_sample(1u,&active,&path,&pair[0]) || !pair[0].layout.shown ||
           !rph20_source_sample(1u,&active,&path,&pair[1]) || !pair[1].layout.shown ||
           !rph20_source_equal(&pair[0],&pair[1]))__leave;
        provisional=TRUE;rph20_stage=0u;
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
#define MrwSource Rph20Source
#define mrw_source_sample rph20_source_sample
#define mrw_source_equal rph20_source_equal
#define mrw_modal_current rph20_modal_current
#define mrw_target_path rph20_target_path
#define mrw_display_sample rph20_display_sample
#define mrw_navigation_read rph20_navigation_read
#include "map_rules_preset_read.inc"
#undef MrwSource
#undef mrw_source_sample
#undef mrw_source_equal
#undef mrw_modal_current
#undef mrw_target_path
#undef mrw_display_sample
#undef mrw_navigation_read

typedef struct Rph20Node {
    MgrNode node;
    float position[2],size[2],scale[2];
    unsigned char position_mode[2];
    unsigned role,slot,matches,canvas_result;
    BOOL parent_member,local_direct;
    uintptr_t material,material_vtable,material_method;
    unsigned material_read_mask;
} Rph20Node;
static unsigned rph20_rva(uintptr_t at) {
    return at>=target_base && at-target_base<rph20_image_size?(unsigned)(at-target_base):0u;
}
static BOOL rph20_widget_class(uintptr_t vt) {
    return vt==target_base+WIDGET_VTABLE_RVA || vt==target_base+UBER_WIDGET_VTABLE_RVA ||
        vt==target_base+WINDOW_VTABLE_RVA || vt==target_base+BUTTON_VTABLE_RVA ||
        vt==target_base+TEXT_VTABLE_RVA || mpp_container(vt);
}
static BOOL rph20_node(uintptr_t at,uintptr_t context,Rph20Node *out) {
    if(!mgr_node(at,context,&out->node) ||
       !read_exact(at+0x118u,out->scale,8) || !read_exact(at+0x120u,out->position,8) ||
       !read_exact(at+0x130u,out->size,8) || !read_exact(at+0x151u,out->position_mode,2))return FALSE;
    out->local_direct=out->position_mode[0]==0x11u && out->position_mode[1]==0x11u;
    out->canvas_result=tnc_current(mgr_canvas_read,NULL,context,at,!(out->node.flags&8u),&out->node.canvas);
    if(!read_exact(at+0xD0u,&out->material,8))return FALSE;
    out->material_read_mask=1u;
    if(ld_pointer(out->material) && read_exact(out->material,&out->material_vtable,8)) {
        out->material_read_mask|=2u;
        if(rph20_rva(out->material_vtable) && out->material_vtable<=UINTPTR_MAX-0x38u &&
           read_exact(out->material_vtable+0x30u,&out->material_method,8))out->material_read_mask|=4u;
    }
    return TRUE;
}

/* Historical Pick arguments are SEEDS only. No seed grants read/activation
 * permission. A fresh complete MRW source and reciprocal typed paths to its
 * exact root/context are required before geometry/material fields are read. */
typedef struct Rph20Path {
    MgrNode node[MGR_PATH_LIMIT];
    uintptr_t first_vtable;
    unsigned count,relations,reason,failure_depth;
} Rph20Path;
enum {RPH_PATH_OK=0,RPH_PATH_POINTER,RPH_PATH_READ,RPH_PATH_CLASS,RPH_PATH_CONTEXT,
    RPH_PATH_MEMBERSHIP,RPH_PATH_ROOT,RPH_PATH_CYCLE,RPH_PATH_LIMIT,RPH_PATH_GEOMETRY,RPH_PATH_HEADER};
typedef struct Rph20Metadata {
    Rph20Path target_path,hit_path;
    Rph20Node target_node,hit_node;
    unsigned stage;
    BOOL binding,enabled,surface,hit_present,full,partial;
} Rph20Metadata;
static uintptr_t rph20_historical_target,rph20_historical_hit,rph20_historical_root;
static uint64_t rph20_historical_token;
static uint32_t rph20_screen[4],rph20_point[2],rph20_local[2];
static unsigned rph20_full_ready,rph20_partial_ready;
static BOOL rph20_path(const Rph20Source *s,uintptr_t start,Rph20Path *out) {
    uintptr_t at=start,child=0,root=s->layout.view.root,context=s->layout.view.context;
    for(unsigned depth=0;depth<MGR_PATH_LIMIT;++depth) {
        uintptr_t vt=0,ctx=0;out->failure_depth=depth;
        for(unsigned i=0;i<depth;++i)if(out->node[i].widget==at){out->reason=RPH_PATH_CYCLE;return FALSE;}
        /* No unknown-class layout/body is followed. No object name, TEXT
         * string, EDIT union or model-supply payload is materialized. */
        if(!ld_pointer(at)){out->reason=RPH_PATH_POINTER;return FALSE;}
        if(!read_exact(at,&vt,8)){out->reason=RPH_PATH_READ;return FALSE;}
        if(!depth)out->first_vtable=vt;
        if(!rph20_widget_class(vt)){out->reason=RPH_PATH_CLASS;return FALSE;}
        if(!read_exact(at+0xE0u,&ctx,8)){out->reason=RPH_PATH_READ;return FALSE;}
        if(ctx!=context){out->reason=RPH_PATH_CONTEXT;return FALSE;}
        if(!mgr_node(at,context,&out->node[depth])){out->reason=RPH_PATH_HEADER;return FALSE;}
        MgrNode *n=&out->node[depth];
        if(n->vtable!=vt){out->reason=RPH_PATH_HEADER;return FALSE;}
        if(child && !mgr_membership(n,child)){out->reason=RPH_PATH_MEMBERSHIP;return FALSE;}
        ++out->count;
        if(at==rph20_historical_target)out->relations|=1u;
        if(at==s->layout.node[MRW_WINDOW].widget)out->relations|=2u;
        if(at==s->layout.view.window)out->relations|=4u;
        if(at==root) {
            out->relations|=8u;
            if(n->parent || n->vtable!=target_base+WIDGET_VTABLE_RVA){out->reason=RPH_PATH_ROOT;return FALSE;}
            out->failure_depth=0u;return TRUE;
        }
        if(!n->parent){out->reason=RPH_PATH_ROOT;return FALSE;}child=at;at=n->parent;
    }
    out->reason=RPH_PATH_LIMIT;return FALSE;
}
static BOOL rph20_hit_metadata(const Rph20Source *s,Rph20Metadata *m) {
    MrwBinding close={0};
    m->stage=1u;
    if(!s->loaded || !s->layout.shown || s->layout.view.root!=rph20_historical_root ||
       !mrw_binding(&s->layout,MRW_CLOSE,&close) ||
       close.button!=rph20_historical_target)return FALSE;
    m->binding=TRUE;m->enabled=close.enabled;
    m->stage=2u;
    if(!rph20_target_path(&s->layout,close.button) ||
       !rph20_path(s,close.button,&m->target_path))return FALSE;
    m->stage=3u;
    if(!rph20_node(close.button,s->layout.view.context,&m->target_node))return FALSE;
    m->surface=rph20_surface(s,close.button);
    m->hit_present=rph20_historical_hit!=0u;
    if(m->hit_present) {
        m->stage=4u;
        if(!rph20_path(s,rph20_historical_hit,&m->hit_path)){m->partial=TRUE;return TRUE;}
        m->stage=5u;
        if(!rph20_node(rph20_historical_hit,s->layout.view.context,&m->hit_node)) {
            m->hit_path.reason=RPH_PATH_GEOMETRY;m->partial=TRUE;return TRUE;
        }
    }
    m->stage=0u;m->full=TRUE;return TRUE;
}
static void rph20_print_node(unsigned round,unsigned kind,unsigned index,const Rph20Node *n) {
    uint32_t pos[2],size[2],scale[2];
    memcpy(pos,n->position,sizeof(pos));memcpy(size,n->size,sizeof(size));memcpy(scale,n->scale,sizeof(scale));
    printf("RPH20_NODE round=%u kind=%u index=%u vt_rva=%X flags=%X count=%u capacity=%u raw_position=%08X,%08X raw_size=%08X,%08X raw_scale=%08X,%08X mode_x=%u mode_y=%u canvas_result=%u canvas_index=%d canvas_table_count=%u animations=%u transition0=%d transition1=%d active00=%u active01=%u active10=%u active11=%u material_present=%u material_read_mask=%u material_vt_rva=%X material_method_rva=%X computed_screen_rect=0 native_pick_proof=0 material_hit_proof=0\n",
        round,kind,index,rph20_rva(n->node.vtable),n->node.flags,n->node.count,n->node.capacity,
        pos[0],pos[1],size[0],size[1],scale[0],scale[1],n->position_mode[0],n->position_mode[1],
        n->canvas_result,n->node.canvas.index,n->node.canvas.table.count,n->node.canvas.animations.count,
        n->node.canvas.transition[0],n->node.canvas.transition[1],n->node.canvas.active[0][0],n->node.canvas.active[0][1],
        n->node.canvas.active[1][0],n->node.canvas.active[1][1],n->material!=0,n->material_read_mask,
        rph20_rva(n->material_vtable),rph20_rva(n->material_method));
}
static void rph20_print_path(unsigned round,unsigned kind,const Rph20Path *p,const Rph20Source *s) {
    printf("RPH20_PATH round=%u kind=%u count=%u target_ancestor=%u preset_ancestor=%u rules_ancestor=%u root_ancestor=%u reciprocal_root_proof=1 current_only=1 historical_identity_proof=0\n",
        round,kind,p->count,(p->relations&1u)!=0u,(p->relations&2u)!=0u,(p->relations&4u)!=0u,(p->relations&8u)!=0u);
    for(unsigned i=0;i<p->count;++i) {
        const MgrNode *n=&p->node[i];
        unsigned role=n->widget==rph20_historical_target?1u:n->widget==s->layout.node[MRW_WINDOW].widget?2u:
            n->widget==s->layout.view.window?3u:n->widget==s->layout.view.root?4u:0u;
        printf("RPH20_EDGE round=%u kind=%u index=%u role=%u vt_rva=%X flags=%X count=%u capacity=%u context_same=1 unique_member=%u root=%u\n",
            round,kind,i,role,rph20_rva(n->vtable),n->flags,n->count,n->capacity,i!=0u,n->widget==s->layout.view.root);
    }
}
static BOOL rph20_measure(unsigned round,const Rph20Source *expected,LARGE_INTEGER frequency) {
    rph20_reset();BOOL complete=FALSE,coherent=FALSE;LARGE_INTEGER start,end;QueryPerformanceCounter(&start);
    Rph20Source *pair=calloc(2u,sizeof(*pair));Rph20Metadata *m=calloc(2u,sizeof(*m));
    if(!pair || !m)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    __try {
        if(!rph20_source_sample(1u,&expected->map,&expected->layout,&pair[0]) || !pair[0].layout.shown ||
           !rph20_hit_metadata(&pair[0],&m[0]) || !rph20_hit_metadata(&pair[0],&m[1]) ||
           memcmp(&m[0],&m[1],sizeof(*m)) ||
           !rph20_source_sample(1u,&expected->map,&expected->layout,&pair[1]) ||
           !rph20_source_equal(&pair[0],&pair[1]))__leave;
        complete=TRUE;
    } __finally {coherent=mrr_finish(scope,complete,expected->layout.view.context);}
done:
    QueryPerformanceCounter(&end);
    printf("RPH20_METADATA round=%u observations_complete=%u coherent=%u final2=%u stage=%u view_stage=%ld busy=%u elapsed_us=%llu ranges=%u bytes=%u reason=%u failure_index=%u pass=%u foreground_proof=0 native_pick_proof=0 historical_request_proof=0\n",
        round,complete,coherent,coherent,m?m[0].stage:0u,(long)mgr_view_failure_stage,mgr_view_busy,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(coherent && m[0].partial) {
        ++rph20_partial_ready;
        printf("RPH20_PARTIAL round=%u coherent_refusal=1 source_ready=0 target_proof=0 hit_proof=0 hit_present=1 first_vt_rva=%X path_reason=%u failure_depth=%u unknown_class_followed=0 geometry_published=0 native_pick_proof=0 historical_request_proof=0\n",
            round,rph20_rva(m[0].hit_path.first_vtable),m[0].hit_path.reason,m[0].hit_path.failure_depth);
    } else if(coherent && m[0].full) {
        ++rph20_full_ready;
        printf("RPH20_CURRENT round=%u source_ready=1 target_matches_close=1 binding=%u enabled=%u surface=%u hit_present=%u hit_matches_target=%u seed_is_permission=0 current_metadata_only=1\n",
            round,m[0].binding,m[0].enabled,m[0].surface,m[0].hit_present,m[0].hit_present && rph20_historical_hit==rph20_historical_target);
        rph20_print_path(round,1u,&m[0].target_path,&pair[0]);rph20_print_node(round,1u,0u,&m[0].target_node);
        if(m[0].hit_present) {
            rph20_print_path(round,2u,&m[0].hit_path,&pair[0]);rph20_print_node(round,2u,0u,&m[0].hit_node);
        } else printf("RPH20_HIT round=%u present=0 dereferenced=0\n",round);
    }
    if(pair){SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);}
    if(m){SecureZeroMemory(m,2u*sizeof(*m));free(m);}return coherent;
}
static BOOL rph20_number(const char *text,unsigned base,uint64_t *out) {
    if(!text || !*text || !out)return FALSE;
    for(const char *p=text;*p;++p)
        if(!(*p>='0' && *p<='9') && !(base==16u && ((*p>='a' && *p<='f') || (*p>='A' && *p<='F'))))return FALSE;
    if(strlen(text)>(base==16u?16u:20u))return FALSE;
    char *end=NULL;errno=0;uint64_t value=_strtoui64(text,&end,(int)base);
    if(errno || !end || *end)return FALSE;*out=value;return TRUE;
}
static BOOL rph20_bits(const char *text,uint32_t *out,unsigned count) {
    if(!text || strlen(text)!=(size_t)count*9u-1u)return FALSE;
    for(unsigned i=0;i<count;++i) {
        char word[9]={0};uint64_t value=0;memcpy(word,text+i*9u,8u);
        if(!rph20_number(word,16u,&value) || value>UINT32_MAX ||
           (i+1u<count && text[i*9u+8u]!=','))return FALSE;
        out[i]=(uint32_t)value;
    }
    return TRUE;
}
int main(int argc,char **argv) {
    if(argc!=11 || strcmp(argv[3],"--preset-pick-hit-v1"))return 1;
    uint64_t pid=0,creation=0,target=0,hit=0,root=0;
    if(!rph20_number(argv[1],10u,&pid) || pid!=RPH20_PID ||
       !rph20_number(argv[2],10u,&creation) || creation!=RPH20_CREATION ||
       !rph20_number(argv[4],16u,&target) || !ld_pointer((uintptr_t)target) ||
       !rph20_number(argv[5],16u,&hit) || (hit && !ld_pointer((uintptr_t)hit)) ||
       !rph20_number(argv[6],10u,&rph20_historical_token) || !rph20_historical_token ||
       !rph20_number(argv[7],16u,&root) || !ld_pointer((uintptr_t)root) ||
       !rph20_bits(argv[8],rph20_screen,4u) || !rph20_bits(argv[9],rph20_point,2u) ||
       !rph20_bits(argv[10],rph20_local,2u))return 1;
    rph20_historical_target=(uintptr_t)target;rph20_historical_hit=(uintptr_t)hit;rph20_historical_root=(uintptr_t)root;
    target_id=RPH20_PID;target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !rph20_modules() || !exact_game_hash())goto done;
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0)goto done;
    printf("RPH20_BEGIN session_pinned=1 installed_core=76DA cycles=3 max_ms=15000 max_reads=3000000 max_bytes=100663296 historical_token=%llu historical_target=%llx historical_hit=%llx historical_root=%llx active_variant_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 helper_local_ticket=1 resident_ticket_proof=0 generation_proof=0 historical_request_proof=0 pdb=0 own_layout=0 editor_payload_fields=0 title=0 preset_name=0 native_calls=0 native_pick=0 input=0 target_writes=0\n",
        (unsigned long long)rph20_historical_token,(unsigned long long)target,(unsigned long long)hit,(unsigned long long)root);
    printf("RPH20_LOG_ARGUMENTS screen=%08X,%08X,%08X,%08X point=%08X,%08X local=%08X,%08X geometry_from_log=1 computed_native_rect=0 historical_only=1\n",
        rph20_screen[0],rph20_screen[1],rph20_screen[2],rph20_screen[3],rph20_point[0],rph20_point[1],rph20_local[0],rph20_local[1]);
    unsigned cycles=0,metadata_ready=0;Rph20Source *source=calloc(1u,sizeof(*source)),*out=calloc(1u,sizeof(*out));
    if(!source || !out){free(source);free(out);goto done;}
    for(;cycles<3u && GetTickCount()-probe_started<14000u;++cycles) {
        MapDocument anchor={0};MrwLayout layout={0};rph20_reset();BOOL ready=rph20_bootstrap(&anchor,&layout);
        printf("RPH20_BOOTSTRAP round=%u ready=%u stage=%u view_stage=%ld busy=%u reason=%u index=%u pass=%u\n",
            cycles,ready,rph20_stage,(long)mgr_view_failure_stage,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
        if(ready) {
            MrwNavigation before={0},after={0};MrwReadDisplay display={0};rph20_reset();
            BOOL valid=rph20_read(1u,&anchor,&layout,source) &&
                rph20_navigation_read(1u,source,&before,NAV_BACK,out,&after,&display) &&
                out->layout.shown && !display.title[0] && !display.name[0];
            printf("RPH20_RETURN round=%u ready=%u final2=%u stage=%u view_stage=%ld busy=%u reason=%u index=%u pass=%u foreground_proof=0 native_pick_proof=0\n",
                cycles,valid,valid,rph20_stage,(long)mgr_view_failure_stage,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
            if(valid && rph20_measure(cycles,out,frequency))++metadata_ready;
            SecureZeroMemory(&display,sizeof(display));SecureZeroMemory(&after,sizeof(after));
        }
        SecureZeroMemory(source,sizeof(*source));SecureZeroMemory(out,sizeof(*out));SecureZeroMemory(&mgr_job,sizeof(mgr_job));
        SecureZeroMemory(&anchor,sizeof(anchor));SecureZeroMemory(&layout,sizeof(layout));
        if(cycles<2u && GetTickCount()-probe_started<14000u)Sleep(25u);
    }
    SecureZeroMemory(source,sizeof(*source));SecureZeroMemory(out,sizeof(*out));free(source);free(out);
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !rph20_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("RPH20_END cycles=%u metadata_coherent=%u full_metadata_ready=%u partial_coherent_refusals=%u elapsed_ms=%lu reads=%llu bytes=%llu budget_refused=%u own_core_read_refused=%u session_post=1 exact_exe_post=1 loaded_core_post=1 native_calls=0 input=0 target_writes=0\n",
        cycles,metadata_ready,rph20_full_ready,rph20_partial_ready,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes,
        probe_budget_refused,probe_own_core_refused);
    result=metadata_ready && !probe_budget_refused && !probe_own_core_refused?0:3;
done:CloseHandle(target_handle);return result;
}

