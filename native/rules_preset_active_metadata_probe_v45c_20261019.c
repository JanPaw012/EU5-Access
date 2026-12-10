/* Exact Start45/91C9, V45c: corrected workspace MRW source plus an exact numeric
 * split of the CURRENT modal/surface refusal. No editor/closure/backend
 * values, callback payload, PDB, getter/native invocation, input or writes.
 * A coherent FALSE is diagnostic evidence only, never read permission.
 * Metadata requires a complete source pair and both raw final passes.
 * Installed Core remains91C9. This does not execute its internal helper
 * or claim that the corrected helper has been installed or activated. */
/* One bounded RPM-only observation of the active preset source path.
 * Public selected-country TEXT stays in private buffers and is erased.
 * No game calls, input, hooks, target writes, suspension or memory scan. */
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
static BOOL probe_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if(++probe_reads>3000000u || probe_bytes+bytes>96u*1024u*1024u ||
       GetTickCount()-probe_started>=15000u)return FALSE;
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
static BOOL rp45c_ordinary_snapshot_refused(MapDocument *out) {
    if(out)SecureZeroMemory(out,sizeof(*out));return FALSE;
}

/* Reuse the exact source AFTER the diagnostic foreground macro. The old
 * scaffold included it before that macro. No production source is edited. */
#undef EU5ACCESS_MAP_RULES_PRESET_SOURCE
#define MrwSource Rp45cSource
#define MrwParentClosed Rp45cParentClosed
#define mrw_modal_stamp rp45c_modal_stamp
#define mrw_lobby_sample rp45c_lobby_sample
#define mrw_active_map rp45c_active_map
#define mrw_source_sample rp45c_source_sample
#define mrw_source_equal rp45c_source_equal
#define mrw_read rp45c_read
#define mrw_parent_closed_sample rp45c_parent_closed_sample
#define mrw_parent_closed rp45c_parent_closed
#define mrw_target_path rp45c_target_path
#define mrw_modal_current rp45c_modal_current
#define mrw_surface rp45c_surface
#define mp_snapshot rp45c_ordinary_snapshot_refused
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

#define RP45C_PID 45604u
#define RP45C_CREATION UINT64_C(134368441771887268)
#define RP45C_EXE_BASE UINT64_C(140700125233152)
#define RP45C_EXE_SIZE 144310272u
#define RP45C_CORE_BASE UINT64_C(140714561568768)
#define RP45C_CORE_SIZE 8478720u
static DWORD rp45c_image_size;
static unsigned rp45c_stage;
typedef struct Rp45cSurface {
    unsigned modal_stage,surface_stage;
    BOOL complete,actual_modal,split_modal,modal_agreement,surface,split_surface,agreement;
    BOOL input,context_equal,root_equal,layer_equal,view_layer_zero,view_layer_rules,view_layer_root;
    BOOL vector_read,header_same,count_same,header_repeat_read,header_repeat_same;
    int32_t capacity,count,pin_capacity,pin_count;
    unsigned pin_modal_count,preset,hidden,entry_reads[2],entry_checks[2];
    uint32_t entry_flags[2],entry_expected_flags[2];
    BOOL layer_read;unsigned layer_checks;
    uint32_t layer_flags,layer_expected_flags,layer_count,layer_capacity,pin_layer_count;
    unsigned count_reads,focus_reads,capture_reads;uint32_t counts[4];
    BOOL focus_zero[2],focus_allowed[2],capture_zero[3];
    BOOL target_path,roots,tool_count_one,tool_same,tool_parent,roots_match,tools_empty;
} Rp45cSurface;
static BOOL rp45c_modules(void) {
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
                ++core;if((uint64_t)(uintptr_t)m.modBaseAddr!=RP45C_CORE_BASE || m.modBaseSize!=RP45C_CORE_SIZE ||
                   _wcsicmp(m.szExePath,L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Europa Universalis V\\binaries\\EU5AccessCore.dll"))valid=FALSE;
            }
        }while(Module32NextW(snap,&m));
    }
    CloseHandle(snap);
    if(!valid || exe!=1u || core!=1u || (uint64_t)base!=RP45C_EXE_BASE || size!=RP45C_EXE_SIZE ||
       (target_base && target_base!=base) ||
       (rp45c_image_size && rp45c_image_size!=size))return FALSE;
    target_base=base;rp45c_image_size=size;return TRUE;
}
static void rp45c_reset(void) {
    rp45c_stage=0;mgr_view_busy=FALSE;mrc_failure_stage=0u;InterlockedExchange(&mgr_view_failure_stage,0);
    ZeroMemory(&rds_last,sizeof(rds_last));
}
/* A fresh, unexported identity prefix. This helper never substitutes an
 * ordinary ng_lobby_ready/mp_snapshot for the active preset source and
 * grants no permission from the partial prefix. */
static BOOL rp45c_discovery(MapDocument *out) {
    MapDocument d={0};NgLobbyProof *p=&d.layout.proof;Found roots={0};uintptr_t owner=0;
    unsigned char repeat[GUI_ROOT_SLOTS*16u];
    rp45c_stage=101u;
    if(!ng_session_identity_sample(&p->session) || p->session.phase!=1u ||
       !read_exact(p->session.handler+0x10u,&p->model,8) ||
       !ng_session_typed(p->model,0x647BAA0u,&p->model_vtable) ||
       !ng_session_typed(p->model+0x10u,0x647C570u,&p->model_secondary) ||
       !ach_pdx_equals(p->model+0x40u,"lobbyview") ||
       !read_exact(p->model+0x60u,&p->handler_backlink,8) || p->handler_backlink!=p->session.handler ||
       !read_exact(p->model+0x28u,&owner,8) ||
       !ng_lobby_node(owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",0x6020u,&p->node[0]))return FALSE;
    p->owner=owner;p->layer=p->node[0].parent;p->context=p->node[0].context;
    rp45c_stage=102u;
    if(!ng_lobby_node(p->layer,WIDGET_VTABLE_RVA,"_layer_",0x4120u,&p->node[1]))return FALSE;
    p->root=p->node[1].parent;
    if(p->owner==p->layer || p->root==p->owner || p->root==p->layer ||
       !ng_lobby_node(p->root,WIDGET_VTABLE_RVA,"_root_",0x4120u,&p->node[2]) || p->node[2].parent ||
       p->node[1].context!=p->context || p->node[2].context!=p->context ||
       !read_exact(p->context+0xD8u,&p->context_root,8) || p->context_root!=p->root ||
       !ng_lobby_children(p->layer,p->owner,&p->layer_children) ||
       !ng_lobby_children(p->root,p->layer,&p->root_children))return FALSE;
    rp45c_stage=103u;
    if(!discover_gui_dialogs_from_roots(&roots) || roots.tool_dialog_count!=1u ||
       roots.tool_dialogs[0].parent!=p->root || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots))return FALSE;
    p->tool=roots.tool_dialogs[0].address;p->tool_parent=roots.tool_dialogs[0].parent;p->tool_flags=roots.tool_dialogs[0].state&0xFFFFFu;
    if(!read_exact(target_base+GUI_ROOT_TABLE_RVA,p->root_table,sizeof(p->root_table)) ||
       !read_exact(target_base+0x8432B6Cu,&p->type,4) || !p->type || p->type==UINT32_MAX || !ng_lobby_record(p) ||
       !mp_vars_sample(p,&d.vars) || !d.vars.known || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots) ||
       !read_exact(target_base+GUI_ROOT_TABLE_RVA,repeat,sizeof(repeat)) || memcmp(p->root_table,repeat,sizeof(repeat)))return FALSE;
    d.loaded=TRUE;d.count=MP_ITEM_COUNT;*out=d;return TRUE;
}
static BOOL rp45c_bootstrap(MapDocument *anchor,MrwLayout *layout) {
    MapDocument discovery={0},active={0};MgrView view={0},again={0};MrwLayout path={0};MgrJob local={0};
    rp45c_reset(); /* No stale diagnostics on allocation/scope failure. */
    Rp45cSource *pair=calloc(2u,sizeof(*pair));if(!pair)return FALSE;
    BOOL provisional=FALSE,checked=FALSE;RdsScope *scope=rds_begin();if(!scope){free(pair);return FALSE;}
    __try {
        if(!rp45c_discovery(&discovery))__leave;
        rp45c_stage=104u;if(!mgr_view_snapshot(&discovery,&view) || view.state!=MGR_OPEN)__leave;
        rp45c_stage=105u;if(!mrw_layout_snapshot(&view,&path) || !path.shown)__leave;
        rp45c_stage=106u;if(!rp45c_active_map(&discovery,&path,&active) || !active.loaded)__leave;
        rp45c_stage=107u;if(!mgr_view_snapshot(&active,&again) || !mgr_view_same_identity(&view,&again) ||
            !mgr_selection(&active,&local.selection,&local.country))__leave;
        local.document=active;local.view=again;local.serial=local.family=1u;mgr_job=local;
        rp45c_stage=108u;
        if(!rp45c_source_sample(1u,&active,&path,&pair[0]) || !pair[0].layout.shown ||
           !rp45c_source_sample(1u,&active,&path,&pair[1]) || !pair[1].layout.shown ||
           !rp45c_source_equal(&pair[0],&pair[1]))__leave;
        provisional=TRUE;rp45c_stage=0u;
    } __finally {checked=mrr_finish(scope,provisional,discovery.layout.proof.context);}
    if(checked){*anchor=pair[1].map;*layout=pair[1].layout;}
    else SecureZeroMemory(&mgr_job,sizeof(mgr_job));
    SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);SecureZeroMemory(&local,sizeof(local));
    SecureZeroMemory(&discovery,sizeof(discovery));SecureZeroMemory(&active,sizeof(active));
    SecureZeroMemory(&view,sizeof(view));SecureZeroMemory(&again,sizeof(again));SecureZeroMemory(&path,sizeof(path));return checked;
}
/* Stage table: modal1=input,2=context,3=root,5=vector; layer equality is
 * diagnostic only, so historical stage4 is no longer an active guard.
 * 6=header,7=count. Entries use base100/200: +0..6 read/shape,
 * +20..25 preset, +30..46 hidden/layer/member, +50..53 repeat.
 * 400=hidden-set,401=variant,402/403=header-repeat,404/405=entries.
 * Surface1100+2*i=count,1200+2*i=focus,1300+2*i=capture,
 * 1400=path,1401..1406=roots/tool. No stage grants permission. */
#define RP45C_MC(stage,condition) do {if(!(condition)){out->modal_stage=(stage);return FALSE;}}while(0)
#define RP45C_ENTRY(stage,bit,condition) do {RP45C_MC(stage,condition);out->entry_checks[i]|=1u<<(bit);}while(0)
static BOOL rp45c_modal_split(const NgLobbyProof *pin,const MrwLayout *l,Rp45cSurface *out) {
    LoadGameVector modals={0},again={0};uintptr_t entries[2]={0};
    unsigned preset=0,hidden=0;
    out->input=pin && l && l->loaded && l->shown;
    RP45C_MC(1u,out->input);
    out->context_equal=l->view.context==pin->context;out->root_equal=l->view.root==pin->root;
    out->layer_equal=l->view.layer==pin->layer;out->view_layer_zero=!l->view.layer;
    out->view_layer_rules=l->view.layer==l->view.window;out->view_layer_root=l->view.layer==pin->root;
    out->pin_capacity=pin->modals.capacity;out->pin_count=pin->modals.count;
    out->pin_modal_count=pin->modal_count;out->pin_layer_count=pin->layer_children.count;
    RP45C_MC(2u,out->context_equal);RP45C_MC(3u,out->root_equal);
    out->vector_read=ld_vector(pin->context+0x2C0u,2u,8u,&modals);
    RP45C_MC(5u,out->vector_read);out->capacity=modals.capacity;out->count=modals.count;
    out->header_same=!memcmp(&modals,&pin->modals,sizeof(modals));RP45C_MC(6u,out->header_same);
    out->count_same=pin->modal_count==(uint32_t)modals.count;RP45C_MC(7u,out->count_same);
    for(unsigned i=0;i<(unsigned)modals.count;++i) {
        unsigned stage=100u+100u*i;
        uintptr_t at=0,vt=0,parent=0,context=0,repeat=0;uint32_t flags=0,raw=0;
        RP45C_MC(stage,read_exact(modals.array+(uintptr_t)i*8u,&at,8));out->entry_reads[i]|=1u;
        RP45C_ENTRY(stage+1u,0u,ld_pointer(at) && at<=UINTPTR_MAX-0xF8u);
        RP45C_MC(stage+2u,read_exact(at,&vt,8));out->entry_reads[i]|=2u;
        RP45C_MC(stage+3u,read_exact(at+0xF0u,&parent,8));out->entry_reads[i]|=4u;
        RP45C_MC(stage+4u,read_exact(at+0xE0u,&context,8));out->entry_reads[i]|=8u;
        RP45C_ENTRY(stage+5u,1u,context==pin->context);
        RP45C_MC(stage+6u,read_exact(at+0xD8u,&flags,4));out->entry_reads[i]|=16u;
        entries[i]=at;out->entry_flags[i]=flags;
        if(at==l->node[MRW_WINDOW].widget) {
            out->preset=++preset;out->entry_expected_flags[i]=l->node[MRW_WINDOW].flags;
            RP45C_ENTRY(stage+20u,2u,preset==1u);
            RP45C_ENTRY(stage+21u,3u,vt==l->node[MRW_WINDOW].vtable);
            RP45C_ENTRY(stage+22u,4u,parent==l->node[MRW_WINDOW].parent);
            RP45C_ENTRY(stage+23u,5u,flags==l->node[MRW_WINDOW].flags);
            RP45C_ENTRY(stage+24u,6u,!(flags&0x18u));
            RP45C_ENTRY(stage+25u,7u,object_name_is(at,"game_rules_preset"));
        } else {
            MgrNode layer={0};out->hidden=++hidden;out->entry_expected_flags[i]=pin->modal_flags;
            RP45C_ENTRY(stage+30u,2u,hidden==1u);RP45C_ENTRY(stage+31u,3u,at==pin->modal);
            RP45C_ENTRY(stage+32u,4u,vt==(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA);
            RP45C_ENTRY(stage+33u,5u,vt==pin->modal_vtable);
            RP45C_ENTRY(stage+34u,6u,parent==pin->layer);RP45C_ENTRY(stage+35u,7u,parent==pin->modal_parent);
            RP45C_ENTRY(stage+36u,8u,context==pin->modal_context);
            RP45C_ENTRY(stage+37u,9u,(flags&0xFFFFFu)==0x40B8u);
            RP45C_ENTRY(stage+38u,10u,(flags&0xFFFFFu)==pin->modal_flags);
            RP45C_ENTRY(stage+39u,11u,object_name_is(at,"JominiMultiplayerEndPreparationConfirmation"));
            out->layer_read=mgr_node(pin->layer,pin->context,&layer);RP45C_MC(stage+40u,out->layer_read);
            out->layer_flags=layer.flags;out->layer_expected_flags=pin->node[1].flags;
            out->layer_count=layer.count;out->layer_capacity=layer.capacity;
            RP45C_MC(stage+41u,layer.vtable==pin->node[1].vtable);out->layer_checks|=1u;
            RP45C_MC(stage+42u,layer.parent==pin->root);out->layer_checks|=2u;
            RP45C_MC(stage+43u,(layer.flags&0xFFFFFu)==pin->node[1].flags);out->layer_checks|=4u;
            RP45C_MC(stage+44u,layer.children==pin->layer_children.array);out->layer_checks|=8u;
            RP45C_MC(stage+45u,layer.count==pin->layer_children.count);out->layer_checks|=16u;
            RP45C_MC(stage+46u,mgr_membership(&layer,at));out->layer_checks|=32u;
        }
        RP45C_MC(stage+50u,read_exact(at,&repeat,8) && repeat==vt);out->entry_reads[i]|=32u;
        RP45C_MC(stage+51u,read_exact(at+0xF0u,&repeat,8) && repeat==parent);out->entry_reads[i]|=64u;
        RP45C_MC(stage+52u,read_exact(at+0xE0u,&repeat,8) && repeat==context);out->entry_reads[i]|=128u;
        RP45C_MC(stage+53u,read_exact(at+0xD8u,&raw,4) && raw==flags);out->entry_reads[i]|=256u;
    }
    RP45C_MC(400u,hidden==(pin->modal?1u:0u));
    RP45C_MC(401u,preset==1u || (preset==0u && hidden==1u && modals.count==1));
    out->header_repeat_read=ld_vector(pin->context+0x2C0u,2u,8u,&again);RP45C_MC(402u,out->header_repeat_read);
    out->header_repeat_same=!memcmp(&again,&modals,sizeof(again));RP45C_MC(403u,out->header_repeat_same);
    for(unsigned i=0;i<(unsigned)modals.count;++i) {
        uintptr_t at=0;RP45C_MC(404u+i,read_exact(modals.array+(uintptr_t)i*8u,&at,8) && at==entries[i]);
    }
    return TRUE;
}
#undef RP45C_ENTRY
#undef RP45C_MC
#define RP45C_SC(stage,condition) do {if(!(condition)){out->surface_stage=(stage);return FALSE;}}while(0)
static BOOL rp45c_surface_split(const Rp45cSource *s,uintptr_t button,Rp45cSurface *out) {
    RP45C_SC(1000u,s && s->loaded && s->layout.shown && button);
    const MrwLayout *l=&s->layout;uintptr_t window=l->node[MRW_WINDOW].widget,at=0;
    out->split_modal=rp45c_modal_split(&s->map.layout.proof,l,out);
    if(!out->split_modal){out->surface_stage=out->modal_stage;return FALSE;}
    const unsigned counts[]={0x2FCu,0x314u,0x2E4u,0x1CCu},focus[]={0x118u,0x120u},capture[]={0x130u,0x148u,0x150u};
    for(unsigned i=0;i<4u;++i) {
        RP45C_SC(1100u+2u*i,read_exact(l->view.context+counts[i],&out->counts[i],4));out->count_reads|=1u<<i;
        RP45C_SC(1101u+2u*i,!out->counts[i]);
    }
    for(unsigned i=0;i<2u;++i) {
        RP45C_SC(1200u+2u*i,read_exact(l->view.context+focus[i],&at,8));out->focus_reads|=1u<<i;
        out->focus_zero[i]=!at;
        BOOL allowed=!at || at==window || at==l->node[MRW_EDITOR].widget || at==l->node[MRW_CLOSE_BUTTON].widget;
        for(unsigned j=MRW_DELETE_BUTTON;j<=MRW_OVERWRITE_BUTTON;++j)
            if(!(l->node[j].flags&0x18u) && at==l->node[j].widget)allowed=TRUE;
        out->focus_allowed[i]=allowed;RP45C_SC(1201u+2u*i,allowed);
    }
    for(unsigned i=0;i<3u;++i) {
        RP45C_SC(1300u+2u*i,read_exact(l->view.context+capture[i],&at,8));out->capture_reads|=1u<<i;
        out->capture_zero[i]=!at;RP45C_SC(1301u+2u*i,!at);
    }
    out->target_path=rp45c_target_path(l,button);RP45C_SC(1400u,out->target_path);
    Found roots={0};out->roots=discover_gui_dialogs_from_roots(&roots);RP45C_SC(1401u,out->roots);
    out->tool_count_one=roots.tool_dialog_count==1u;RP45C_SC(1402u,out->tool_count_one);
    out->tool_same=roots.tool_dialogs[0].address==s->map.layout.proof.tool;RP45C_SC(1403u,out->tool_same);
    out->tool_parent=roots.tool_dialogs[0].parent==l->view.root;RP45C_SC(1404u,out->tool_parent);
    out->roots_match=gui_roots_match_found(&roots);RP45C_SC(1405u,out->roots_match);
    out->tools_empty=tool_dialogs_empty(&roots);RP45C_SC(1406u,out->tools_empty);
    return TRUE;
}
#undef RP45C_SC
static BOOL rp45c_metadata_sample(const Rp45cSource *s,Rp45cSurface *out) {
    if(!s || !s->loaded || !s->layout.loaded || !s->layout.shown || !out)return FALSE;
    ZeroMemory(out,sizeof(*out));
    uintptr_t close=s->layout.node[MRW_CLOSE_BUTTON].widget;
    out->actual_modal=rp45c_modal_current(&s->map.layout.proof,&s->layout);
    out->surface=rp45c_surface(s,close);
    out->split_surface=rp45c_surface_split(s,close,out);
    out->modal_agreement=out->actual_modal==out->split_modal;
    out->agreement=out->surface==out->split_surface;
    out->complete=out->modal_agreement && out->agreement;
    return out->complete;
}

static BOOL rp45c_measure(unsigned attempt,const MapDocument *anchor,const MrwLayout *layout,LARGE_INTEGER frequency,BOOL *surface_ready) {
    rp45c_reset();
    if(surface_ready)*surface_ready=FALSE; /* Reset before any allocation. */
    Rp45cSource *pair=calloc(2u,sizeof(*pair));Rp45cSurface metadata[2]={{0}};if(!pair)return FALSE;
    BOOL complete=FALSE,checked=FALSE;LARGE_INTEGER start,end;
    uint64_t reads=probe_reads,bytes=probe_bytes;QueryPerformanceCounter(&start);RdsScope *scope=rds_begin();
    if(scope) {
        __try {
            rp45c_stage=301u;if(!rp45c_source_sample(1u,anchor,layout,&pair[0]) || !pair[0].layout.shown)__leave;
            if(!rp45c_metadata_sample(&pair[0],&metadata[0]) || !rp45c_metadata_sample(&pair[0],&metadata[1]))__leave;
            rp45c_stage=302u;if(memcmp(&metadata[0],&metadata[1],sizeof(metadata[0])) ||
                !rp45c_source_sample(1u,anchor,layout,&pair[1]) || !pair[1].layout.shown ||
                !rp45c_source_equal(&pair[0],&pair[1]))__leave;
            complete=TRUE;rp45c_stage=0u;
        } __finally {checked=mrr_finish(scope,complete,anchor->layout.proof.context);}
    }
    QueryPerformanceCounter(&end);
    printf("RPA45C_SAMPLE attempt=%u observations_complete=%u coherent=%u stage=%u busy=%u view_stage=%ld content_stage=%u elapsed_us=%llu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2 foreground_proof=0 ticket_proof=0 activation_proof=0 private_payload_bytes_read=0\n",
        attempt,complete,checked,rp45c_stage,mgr_view_busy,(long)mgr_view_failure_stage,mrc_failure_stage,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.ranges,rds_last.bytes,
        rds_last.reason,rds_last.index,rds_last.pass);
    if(checked) {
        const Rp45cSurface *m=&metadata[1];
        if(surface_ready)*surface_ready=m->surface;
        printf("RPA45C_SURFACE attempt=%u observations_complete=%u source_ready=1 coherent=1 coherent_refusal=%u actual=%u split=%u agreement=%u actual_modal=%u split_modal=%u modal_agreement=%u modal_first=%u surface_first=%u source_final2=1 foreground_proof=0 activation_proof=0\n",
            attempt,m->complete,!m->surface,m->surface,m->split_surface,m->agreement,
            m->actual_modal,m->split_modal,m->modal_agreement,m->modal_stage,m->surface_stage);
        printf("RPA45C_MODAL attempt=%u context_equal=%u root_equal=%u layer_equal=%u view_layer_zero=%u view_layer_rules=%u view_layer_root=%u vector_read=%u header_same=%u count_same=%u capacity=%d count=%d pin_capacity=%d pin_count=%d pin_modal_count=%u preset=%u hidden=%u header_repeat_read=%u header_repeat_same=%u source_final2=1 pointer_values=0\n",
            attempt,m->context_equal,m->root_equal,m->layer_equal,m->view_layer_zero,m->view_layer_rules,m->view_layer_root,
            m->vector_read,m->header_same,m->count_same,m->capacity,m->count,m->pin_capacity,m->pin_count,m->pin_modal_count,
            m->preset,m->hidden,m->header_repeat_read,m->header_repeat_same);
        for(unsigned i=0;i<2u;++i)
            printf("RPA45C_MODAL_ENTRY attempt=%u index=%u reads=%u checks=%u raw_flags=%u expected_flags=%u source_final2=1 pointer_values=0\n",
                attempt,i,m->entry_reads[i],m->entry_checks[i],m->entry_flags[i],m->entry_expected_flags[i]);
        printf("RPA45C_LAYER attempt=%u read=%u checks=%u raw_flags=%u expected_flags=%u count=%u capacity=%u pin_count=%u source_final2=1 pointer_values=0\n",
            attempt,m->layer_read,m->layer_checks,m->layer_flags,m->layer_expected_flags,m->layer_count,m->layer_capacity,m->pin_layer_count);
        printf("RPA45C_REST attempt=%u count_reads=%u count2FC=%u count314=%u count2E4=%u count1CC=%u focus_reads=%u focus0_zero=%u focus0_allowed=%u focus1_zero=%u focus1_allowed=%u capture_reads=%u capture0_zero=%u capture1_zero=%u capture2_zero=%u target_path=%u roots=%u tool_count_one=%u tool_same=%u tool_parent=%u roots_match=%u tools_empty=%u source_final2=1 pointer_values=0\n",
            attempt,m->count_reads,m->counts[0],m->counts[1],m->counts[2],m->counts[3],m->focus_reads,
            m->focus_zero[0],m->focus_allowed[0],m->focus_zero[1],m->focus_allowed[1],m->capture_reads,
            m->capture_zero[0],m->capture_zero[1],m->capture_zero[2],m->target_path,m->roots,m->tool_count_one,
            m->tool_same,m->tool_parent,m->roots_match,m->tools_empty);
    }

    SecureZeroMemory(metadata,sizeof(metadata));SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);return checked;
}
static BOOL rp45c_probe(void) {
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0)return FALSE;
    unsigned attempts=0,coherent=0,sources_ready=0,surfaces_ready=0;Rp45cSource *actual=calloc(1u,sizeof(*actual));if(!actual)return FALSE;
    for(unsigned i=0;i<8u && coherent<2u && GetTickCount()-probe_started<14000u;++i) {
        ++attempts;MapDocument anchor={0};MrwLayout layout={0};rp45c_reset();
        BOOL pinned=rp45c_bootstrap(&anchor,&layout);
        printf("RPA45C_BOOTSTRAP attempt=%u ready=%u stage=%u busy=%u view_stage=%ld reason=%u index=%u pass=%u final_checks_required=2 discovery_published=0 helper_local_owner=1 foreground_proof=0\n",
            i,pinned,rp45c_stage,mgr_view_busy,(long)mgr_view_failure_stage,rds_last.reason,rds_last.index,rds_last.pass);
        if(pinned) {
            rp45c_reset();LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;
            QueryPerformanceCounter(&start);BOOL ready=rp45c_read(1u,&anchor,&layout,actual);QueryPerformanceCounter(&end);
            printf("RPA45C_ACTUAL attempt=%u ready=%u busy=%u view_stage=%ld content_stage=%u elapsed_us=%llu reads=%llu bytes=%llu reason=%u index=%u pass=%u final_checks_required=2 same_source_reinclude=1 active_branch_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 ticket_proof=0\n",
                i,ready,mgr_view_busy,(long)mgr_view_failure_stage,mrc_failure_stage,
                (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
                (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.reason,rds_last.index,rds_last.pass);
            if(ready && actual->layout.shown) {
                ++sources_ready;BOOL surface_ready=FALSE;
                if(rp45c_measure(i,&actual->map,&actual->layout,frequency,&surface_ready)){++coherent;if(surface_ready)++surfaces_ready;}
            }
        }
        SecureZeroMemory(actual,sizeof(*actual));SecureZeroMemory(&mgr_job,sizeof(mgr_job));
        SecureZeroMemory(&anchor,sizeof(anchor));SecureZeroMemory(&layout,sizeof(layout));
        if(i<7u && coherent<2u && GetTickCount()-probe_started<14000u)Sleep(25u);
    }
    SecureZeroMemory(actual,sizeof(*actual));free(actual);
    printf("RPA45C_END attempts=%u metadata_coherent=%u full_source_reads_ready=%u surface_rpm_ready=%u elapsed_ms=%lu reads=%llu bytes=%llu private_payloads=0 native_calls=0 input=0 target_writes=0\n",
        attempts,coherent,sources_ready,surfaces_ready,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes);
    return coherent!=0u;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--preset-active-metadata-v45c"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=RP45C_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=RP45C_CREATION || *end)return 1;
    target_id=RP45C_PID;target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !rp45c_modules() || !exact_game_hash())goto done;
    printf("RPA45C_BEGIN pid=%lu creation=%llu session_pinned=1 loaded_core_pinned=1 exact_exe=1 max_attempts=8 stop_coherent=2 max_ms=15000 max_reads=3000000 max_bytes=100663296 active_variant_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 ticket_proof=0 historical_cause_proof=0 current_surface_helper=1 current_surface_split=1 candidate_workspace_helper=1 installed_runtime_helper_proof=0 layer_equality_guard=0 legacy_surface_split=0 pdb=0 own_layout=0 native_calls=0 input=0 target_writes=0 private_payloads=0\n",
        (unsigned long)target_id,(unsigned long long)creation);
    BOOL measured=rp45c_probe();
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !rp45c_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("RPA45C_POST session=1 loaded_core_pinned=1 exact_exe=1 measured=%u native_calls=0 input=0 target_writes=0\n",measured);
    result=measured?0:2;
done:CloseHandle(target_handle);return result;
}
