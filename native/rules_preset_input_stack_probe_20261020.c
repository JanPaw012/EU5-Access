/* Fresh MRW/input-stack and confirmation-owner metadata. Reuses our reviewed return scaffold and exact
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
    if(bytes && (at>UINTPTR_MAX-bytes || (at<UINT64_C(140714560323584)+9752576u &&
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
static BOOL mrk20_ordinary_snapshot_refused(MapDocument *out) {
    if(out)SecureZeroMemory(out,sizeof(*out));return FALSE;
}

/* Reuse the exact source AFTER the diagnostic foreground macro. The old
 * scaffold included it before that macro. No production source is edited. */
#undef EU5ACCESS_MAP_RULES_PRESET_SOURCE
#define MrwSource Mrk20Source
#define MrwParentClosed Mrk20ParentClosed
#define mrw_modal_stamp mrk20_modal_stamp
#define mrw_lobby_sample mrk20_lobby_sample
#define mrw_active_map mrk20_active_map
#define mrw_source_sample mrk20_source_sample
#define mrw_source_equal mrk20_source_equal
#define mrw_read mrk20_read
#define mrw_parent_closed_sample mrk20_parent_closed_sample
#define mrw_parent_closed mrk20_parent_closed
#define mrw_target_path mrk20_target_path
#define mrw_modal_current mrk20_modal_current
#define mrw_surface mrk20_surface
#define mp_snapshot mrk20_ordinary_snapshot_refused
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

#define MRK20_PID 41124u
#define MRK20_CREATION UINT64_C(134369316560886153)
#define MRK20_EXE_BASE UINT64_C(140700125233152)
#define MRK20_EXE_SIZE 144310272u
#define MRK20_CORE_BASE UINT64_C(140714560323584)
#define MRK20_CORE_SIZE 9752576u
static DWORD mrk20_image_size;
static unsigned mrk20_stage;
static BOOL mrk20_modules(void) {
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
                ++core;if((uint64_t)(uintptr_t)m.modBaseAddr!=MRK20_CORE_BASE || m.modBaseSize!=MRK20_CORE_SIZE ||
                   _wcsicmp(m.szExePath,L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Europa Universalis V\\binaries\\EU5AccessCore.dll"))valid=FALSE;
            }
        }while(Module32NextW(snap,&m));
    }
    CloseHandle(snap);
    if(!valid || exe!=1u || core!=1u || (uint64_t)base!=MRK20_EXE_BASE || size!=MRK20_EXE_SIZE ||
       (target_base && target_base!=base) ||
       (mrk20_image_size && mrk20_image_size!=size))return FALSE;
    target_base=base;mrk20_image_size=size;return TRUE;
}
static void mrk20_reset(void) {
    mrk20_stage=0;mgr_view_busy=FALSE;mrc_failure_stage=0u;InterlockedExchange(&mgr_view_failure_stage,0);
    ZeroMemory(&rds_last,sizeof(rds_last));
}
/* A fresh, unexported identity prefix. This helper never substitutes an
 * ordinary ng_lobby_ready/mp_snapshot for the active preset source and
 * grants no permission from the partial prefix. */
static BOOL mrk20_discovery(MapDocument *out) {
    MapDocument d={0};NgLobbyProof *p=&d.layout.proof;Found roots={0};uintptr_t owner=0;
    unsigned char repeat[GUI_ROOT_SLOTS*16u];
    mrk20_stage=101u;
    if(!ng_session_identity_sample(&p->session) || p->session.phase!=1u ||
       !read_exact(p->session.handler+0x10u,&p->model,8) ||
       !ng_session_typed(p->model,0x647BAA0u,&p->model_vtable) ||
       !ng_session_typed(p->model+0x10u,0x647C570u,&p->model_secondary) ||
       !ach_pdx_equals(p->model+0x40u,"lobbyview") ||
       !read_exact(p->model+0x60u,&p->handler_backlink,8) || p->handler_backlink!=p->session.handler ||
       !read_exact(p->model+0x28u,&owner,8) ||
       !ng_lobby_node(owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",0x6020u,&p->node[0]))return FALSE;
    p->owner=owner;p->layer=p->node[0].parent;p->context=p->node[0].context;
    mrk20_stage=102u;
    if(!ng_lobby_node(p->layer,WIDGET_VTABLE_RVA,"_layer_",0x4120u,&p->node[1]))return FALSE;
    p->root=p->node[1].parent;
    if(p->owner==p->layer || p->root==p->owner || p->root==p->layer ||
       !ng_lobby_node(p->root,WIDGET_VTABLE_RVA,"_root_",0x4120u,&p->node[2]) || p->node[2].parent ||
       p->node[1].context!=p->context || p->node[2].context!=p->context ||
       !read_exact(p->context+0xD8u,&p->context_root,8) || p->context_root!=p->root ||
       !ng_lobby_children(p->layer,p->owner,&p->layer_children) ||
       !ng_lobby_children(p->root,p->layer,&p->root_children))return FALSE;
    mrk20_stage=103u;
    if(!discover_gui_dialogs_from_roots(&roots) || roots.tool_dialog_count!=1u ||
       roots.tool_dialogs[0].parent!=p->root || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots))return FALSE;
    p->tool=roots.tool_dialogs[0].address;p->tool_parent=roots.tool_dialogs[0].parent;p->tool_flags=roots.tool_dialogs[0].state&0xFFFFFu;
    if(!read_exact(target_base+GUI_ROOT_TABLE_RVA,p->root_table,sizeof(p->root_table)) ||
       !read_exact(target_base+0x8432B6Cu,&p->type,4) || !p->type || p->type==UINT32_MAX || !ng_lobby_record(p) ||
       !mp_vars_sample(p,&d.vars) || !d.vars.known || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots) ||
       !read_exact(target_base+GUI_ROOT_TABLE_RVA,repeat,sizeof(repeat)) || memcmp(p->root_table,repeat,sizeof(repeat)))return FALSE;
    d.loaded=TRUE;d.count=MP_ITEM_COUNT;*out=d;return TRUE;
}
static BOOL mrk20_bootstrap(MapDocument *anchor,MrwLayout *layout) {
    MapDocument discovery={0},active={0};MgrView view={0},again={0};MrwLayout path={0};MgrJob local={0};
    mrk20_reset(); /* No stale diagnostics on allocation/scope failure. */
    Mrk20Source *pair=calloc(2u,sizeof(*pair));if(!pair)return FALSE;
    BOOL provisional=FALSE,checked=FALSE;RdsScope *scope=rds_begin();if(!scope){free(pair);return FALSE;}
    __try {
        if(!mrk20_discovery(&discovery))__leave;
        mrk20_stage=104u;if(!mgr_view_snapshot(&discovery,&view) || view.state!=MGR_OPEN)__leave;
        mrk20_stage=105u;if(!mrw_layout_snapshot(&view,&path) || !path.shown)__leave;
        mrk20_stage=106u;if(!mrk20_active_map(&discovery,&path,&active) || !active.loaded)__leave;
        mrk20_stage=107u;if(!mgr_view_snapshot(&active,&again) || !mgr_view_same_identity(&view,&again) ||
            !mgr_selection(&active,&local.selection,&local.country))__leave;
        local.document=active;local.view=again;local.serial=local.family=1u;mgr_job=local;
        mrk20_stage=108u;
        if(!mrk20_source_sample(1u,&active,&path,&pair[0]) || !pair[0].layout.shown ||
           !mrk20_source_sample(1u,&active,&path,&pair[1]) || !pair[1].layout.shown ||
           !mrk20_source_equal(&pair[0],&pair[1]))__leave;
        provisional=TRUE;mrk20_stage=0u;
    } __finally {checked=mrr_finish(scope,provisional,discovery.layout.proof.context);}
    if(checked){*anchor=pair[1].map;*layout=pair[1].layout;}
    else SecureZeroMemory(&mgr_job,sizeof(mgr_job));
    SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);SecureZeroMemory(&local,sizeof(local));
    SecureZeroMemory(&discovery,sizeof(discovery));SecureZeroMemory(&active,sizeof(active));
    SecureZeroMemory(&view,sizeof(view));SecureZeroMemory(&again,sizeof(again));SecureZeroMemory(&path,sizeof(path));return checked;
}

static unsigned mrk20_rva(uintptr_t at) {
    return at>=target_base && at-target_base<mrk20_image_size?(unsigned)(at-target_base):0u;
}
#undef GetModuleHandleW
#include "../tools/rules_input_thread_metadata_20261020.inc"
#include "../tools/confirmation_popup_owner_metadata_20261020.inc"
#include "../tools/rules_preset_input_stack_metadata_20261020.inc"

static BOOL mrk20_measure(unsigned round,const MapDocument *anchor,const MrwLayout *layout) {
    Mrk20Source *s=calloc(2u,sizeof(*s));Mri20Widget *m=calloc(2u,sizeof(*m));BOOL ready=FALSE,coherent=FALSE;
    if(!s || !m)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    __try {
        if(!mrk20_source_sample(1u,anchor,layout,&s[0]) || !s[0].layout.shown ||
           !mri20_widget_sample(&s[0].layout,&m[0]) || !mri20_widget_sample(&s[0].layout,&m[1]) || memcmp(&m[0],&m[1],sizeof(*m)) ||
           !mrk20_source_sample(1u,anchor,layout,&s[1]) || !mrk20_source_equal(&s[0],&s[1]))__leave;
        ready=TRUE;
    } __finally {coherent=mrr_finish(scope,ready,layout->view.context);}
done:
    printf("MRI20_WIDGET_METADATA round=%u complete=%u coherent=%u final2=%u stage=%u index=%u view_stage=%ld busy=%u ranges=%u bytes=%u reason=%u pass=%u foreground_proof=0\n",
        round,ready,coherent,coherent,m?m[0].stage:0u,m?m[0].index:0u,(long)mgr_view_failure_stage,mgr_view_busy,
        rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.pass);
    if(coherent)mri20_widget_print(round,m);
    if(s){SecureZeroMemory(s,2u*sizeof(*s));free(s);}if(m){SecureZeroMemory(m,2u*sizeof(*m));free(m);}return coherent;
}
static BOOL mrk20_global_measure(unsigned round) {
    MapDocument *d=calloc(2u,sizeof(*d));Mri20Metadata *g=calloc(2u,sizeof(*g));
    Cpo20Metadata *p=calloc(2u,sizeof(*p));BOOL ready=FALSE,coherent=FALSE;unsigned segment=0u;
    if(!d || !g || !p)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    __try {
        segment=1u;if(!mrk20_discovery(&d[0]))__leave;
        segment=2u;if(!mri20_sample(d[0].layout.proof.context,&g[0]))__leave;
        segment=3u;if(!cpo20_sample(d[0].layout.proof.context,0,&p[0]))__leave;
        segment=4u;if(!mri20_sample(d[0].layout.proof.context,&g[1]))__leave;
        segment=5u;if(!cpo20_sample(d[0].layout.proof.context,0,&p[1]))__leave;
        segment=6u;if(memcmp(&g[0],&g[1],sizeof(*g)))__leave;
        segment=7u;if(memcmp(&p[0],&p[1],sizeof(*p)))__leave;
        segment=8u;if(!mrk20_discovery(&d[1]))__leave;
        segment=9u;if(memcmp(&d[0],&d[1],sizeof(*d)))__leave;
        segment=10u;
        ready=TRUE;
    } __finally {coherent=mrr_finish(scope,ready,d[0].layout.proof.context);}
done:
    printf("MRI20_METADATA round=%u complete=%u coherent=%u final2=%u segment=%u stage=%u popup_stage=%u popup_complete=%u popup_sample_complete=%u discovery_stage=%u reason=%u pass=%u active_mrw_proof=0 native_calls=0\n",
        round,coherent,coherent,coherent,segment,g?g[0].stage:0u,p?p[0].stage:0u,
        coherent && p && p[0].complete,p && p[0].complete,mrk20_stage,rds_last.reason,rds_last.pass);
    if(coherent){mri20_print(round,g);cpo20_print(round,p);}
    if(d){SecureZeroMemory(d,2u*sizeof(*d));free(d);}if(g){SecureZeroMemory(g,2u*sizeof(*g));free(g);}
    if(p){SecureZeroMemory(p,2u*sizeof(*p));free(p);}return coherent;
}
int main(int argc,char **argv) {
    if(argc!=2 || strcmp(argv[1],"--preset-input-stack-session49-v1"))return 1;
    target_id=MRK20_PID;target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=MRK20_CREATION || !mrk20_modules() || !exact_game_hash())goto done;
    printf("MRK20_BEGIN session_pinned=1 installed_core=94AD cycles=4 max_ms=15000 max_reads=3000000 max_bytes=100663296 active_variant_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 helper_local_ticket=1 resident_ticket_proof=0 generation_proof=0 names=0 titles=0 native_calls=0 input=0 target_writes=0\n");
    unsigned cycles=0,ready_count=0,global_count=0;
    for(;cycles<4u && GetTickCount()-probe_started<14000u;++cycles) {
        MapDocument anchor={0};MrwLayout layout={0};mrk20_reset();
        if(mrk20_global_measure(cycles))++global_count;
        mrk20_reset();BOOL ready=mrk20_bootstrap(&anchor,&layout);
        printf("MRK20_BOOTSTRAP round=%u ready=%u stage=%u view_stage=%ld busy=%u reason=%u index=%u pass=%u\n",
            cycles,ready,mrk20_stage,(long)mgr_view_failure_stage,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
        if(ready && mrk20_measure(cycles,&anchor,&layout))++ready_count;
        SecureZeroMemory(&mgr_job,sizeof(mgr_job));SecureZeroMemory(&anchor,sizeof(anchor));SecureZeroMemory(&layout,sizeof(layout));
        if(global_count && ready_count)break;
        if(cycles<3u && GetTickCount()-probe_started<14000u)Sleep(25u);
    }
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !mrk20_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=MRK20_CREATION)goto done;
    printf("MRI20_END global_metadata_coherent=%u metadata_coherent=%u elapsed_ms=%lu reads=%llu bytes=%llu budget_refused=%u own_core_read_refused=%u session_post=1 exact_exe_post=1 loaded_core_post=1 native_calls=0 input=0 target_writes=0\n",
        global_count,ready_count,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes,probe_budget_refused,probe_own_core_refused);
    result=global_count && !probe_budget_refused && !probe_own_core_refused?0:3;
done:CloseHandle(target_handle);return result;
}


