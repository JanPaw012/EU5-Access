/* Fresh MRW/global-input and confirmation metadata. Reuses our reviewed return scaffold and exact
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

/* Metadata only. The complete bucket is read, including hidden listeners
 * and global callbacks. No callback, input conversion or selector is called.
 * A first candidate is not proof that its callback will consume the event. */
#define MRK20_GROUP_LIMIT 16u
#define MRK20_LISTENER_LIMIT 128u
#define MRK20_PATH_LIMIT 16u
typedef struct Mrk20Path {MgrNode node[MRK20_PATH_LIMIT];unsigned count;} Mrk20Path;
typedef struct Mrk20Listener {
    uintptr_t address,callback,callback_vt,invoke,body,captured_listener,captured_registry,widget;
    uint32_t token,flags;
    unsigned group,kind,close_action,path_ready,role,callback_known;
    Mrk20Path path;
} Mrk20Listener;
typedef struct Mrk20Group {
    uintptr_t address;
    LoadGameVector widgets,globals;
    BOOL close_action;
} Mrk20Group;
typedef struct Mrk20Keys {
    uintptr_t registry,buckets,allocator,owner,focus,focus_secondary,modal,capture[3];
    uint64_t lock;
    uint32_t key,used,mask;
    unsigned char probe,receiving;
    LoadGameVector groups,modals;
    Mrk20Group group[MRK20_GROUP_LIMIT];
    Mrk20Listener listener[MRK20_LISTENER_LIMIT];
    unsigned count,stage,index,found,winner,winner_known,visible,close_count,unknown_callbacks;
    BOOL full;
} Mrk20Keys;
static unsigned mrk20_rva(uintptr_t at) {
    return at>=target_base && at-target_base<mrk20_image_size?(unsigned)(at-target_base):0u;
}
static BOOL mrk20_class(uintptr_t vt) {
    return vt==target_base+WIDGET_VTABLE_RVA || vt==target_base+UBER_WIDGET_VTABLE_RVA ||
        vt==target_base+WINDOW_VTABLE_RVA || vt==target_base+BUTTON_VTABLE_RVA ||
        vt==target_base+TEXT_VTABLE_RVA || mpp_container(vt);
}
static unsigned mrk20_role(const Mrk20Source *s,uintptr_t widget) {
    if(widget==s->layout.node[MRW_CLOSE_BUTTON].widget)return 1u;
    if(widget==s->layout.node[MRW_WINDOW].widget)return 2u;
    if(widget==s->layout.view.window)return 3u;
    if(widget==s->layout.view.root)return 4u;
    return 0u;
}
static BOOL mrk20_path(const Mrk20Source *s,uintptr_t at,Mrk20Path *out) {
    uintptr_t child=0;
    for(unsigned i=0;i<MRK20_PATH_LIMIT;++i) {
        uintptr_t vt=0;
        if(!ld_pointer(at) || !read_exact(at,&vt,8) || !mrk20_class(vt))return FALSE;
        for(unsigned j=0;j<i;++j)if(out->node[j].widget==at)return FALSE;
        MgrNode *n=&out->node[i];
        if(!mgr_node(at,s->layout.view.context,n) || n->vtable!=vt ||
           (child && !mgr_membership(n,child)))return FALSE;
        out->count=i+1u;
        if(at==s->layout.view.root)return !n->parent;
        if(!n->parent)return FALSE;child=at;at=n->parent;
    }
    return FALSE;
}
/* 30DED30 ancestry and 322D530 common-root reverse-child selector. The
 * initial diagnostic refuses unrelated roots and nonzero native focus. */
static BOOL mrk20_choose(const Mrk20Path *a,const Mrk20Path *b,BOOL *second) {
    if(!a->count || !b->count || a->node[a->count-1u].widget!=b->node[b->count-1u].widget)return FALSE;
    *second=FALSE;
    for(unsigned i=0;i<b->count;++i)if(b->node[i].widget==a->node[0].widget){*second=TRUE;return TRUE;}
    for(unsigned i=0;i<a->count;++i)if(a->node[i].widget==b->node[0].widget)return TRUE;
    unsigned x=a->count-1u,y=b->count-1u;
    while(x && y && a->node[x-1u].widget==b->node[y-1u].widget){--x;--y;}
    if(!x || !y)return FALSE;
    const MgrNode *parent=&a->node[x];
    if(parent->widget!=b->node[y].widget || memcmp(parent,&b->node[y],sizeof(*parent)))return FALSE;
    uintptr_t left=a->node[x-1u].widget,right=b->node[y-1u].widget;
    for(unsigned i=parent->count;i>0;--i) {
        uintptr_t child=0;if(!read_exact(parent->children+(uintptr_t)(i-1u)*8u,&child,8))return FALSE;
        if(child==left)return TRUE;
        if(child==right){*second=TRUE;return TRUE;}
    }
    return FALSE;
}
static BOOL mrk20_listener(const Mrk20Source *s,Mrk20Keys *m,uintptr_t at,unsigned group,unsigned kind) {
    if(m->count>=MRK20_LISTENER_LIMIT || !ld_pointer(at))return FALSE;
    Mrk20Listener *l=&m->listener[m->count++];l->address=at;l->group=group;l->kind=kind;
    l->close_action=m->group[group].close_action;
    if(!read_exact(at+0x38u,&l->callback,8) || !ld_pointer(l->callback) ||
       !read_exact(at+0x40u,&l->token,4) || !read_exact(l->callback,&l->callback_vt,8) ||
       !mrk20_rva(l->callback_vt) || !read_exact(l->callback_vt+0x10u,&l->invoke,8) || !mrk20_rva(l->invoke))return FALSE;
    if(l->callback_vt==target_base+0x657A948u) {
        /* 322CCF0 local lambda: vtable at stack148, body140,
         * listener138, registry120; 148-120 = 28, not30. */
        if(!read_exact(l->callback+8u,&l->body,8) || !read_exact(l->callback+0x10u,&l->captured_listener,8) ||
           !read_exact(l->callback+0x28u,&l->captured_registry,8))return FALSE;
        l->callback_known=l->body==target_base+0x322D410u && l->captured_listener==at && l->captured_registry==m->registry;
    }
    if(!l->callback_known)++m->unknown_callbacks;
    if(kind==2u)return TRUE; /* A global listener is not assumed to own a widget. */
    if(!read_exact(at+0x48u,&l->widget,8) || !ld_pointer(l->widget) ||
       !read_exact(l->widget+0xD8u,&l->flags,4))return FALSE;
    l->role=mrk20_role(s,l->widget);
    if(l->flags&8u)return TRUE;
    ++m->visible;
    l->path_ready=mrk20_path(s,l->widget,&l->path);
    if(!l->path_ready)return FALSE;
    return TRUE;
}
static BOOL mrk20_keys(const Mrk20Source *s,Mrk20Keys *m) {
    uintptr_t context=s->layout.view.context,scan=0,keyfunc=0;uint32_t initialized=0;
    m->stage=1u;m->winner=UINT32_MAX;
    if(!s->loaded || !s->layout.shown ||
       !read_exact(target_base+0x82F2C34u,&initialized,4) || initialized!=1u ||
       !read_exact(target_base+0x75A0ED8u,&scan,8) || scan!=target_base+0x59B2540u ||
       !read_exact(target_base+0x75A0EE0u,&keyfunc,8) || keyfunc!=target_base+0x59B2870u ||
       !read_exact(target_base+0x82F3C7Cu+41u*4u,&m->key,4) || m->key!=27u)return FALSE;
    m->stage=2u;
    if(!read_exact(context+0x118u,&m->focus,8) || !read_exact(context+0x120u,&m->focus_secondary,8) ||
       !read_exact(context+0x130u,&m->capture[0],8) || !read_exact(context+0x148u,&m->capture[1],8) ||
       !read_exact(context+0x150u,&m->capture[2],8) ||
       !read_exact(context+0x4F8u,&m->receiving,1) || m->receiving ||
       !ld_vector(context+0x2C0u,8u,8u,&m->modals))return FALSE;
    for(int32_t i=m->modals.count-1;i>=0;--i) {
        uintptr_t at=0;uint32_t flags=0;
        if(!read_exact(m->modals.array+(uintptr_t)i*8u,&at,8) || !ld_pointer(at) || !read_exact(at+0xD8u,&flags,4))return FALSE;
        if(!(flags&8u)){m->modal=at;break;}
    }
    m->stage=3u;
    if(!read_exact(context+0x448u,&m->registry,8) || !ld_pointer(m->registry) ||
       !read_exact(m->registry,&m->owner,8) || m->owner!=context ||
       !read_exact(m->registry+8u,&m->lock,8) || m->lock ||
       !read_exact(m->registry+0x48u,&m->buckets,8) || !ld_pointer(m->buckets) ||
       !read_exact(m->registry+0x50u,&m->used,4) ||
       !read_exact(m->registry+0x54u,&m->mask,4) || m->mask>=TT_BINDING_BUCKET_LIMIT || ((m->mask+1u)&m->mask) ||
       m->used>m->mask+1u || !read_exact(m->registry+0x58u,&m->probe,1) || m->probe>TT_BINDING_PROBE_LIMIT ||
       !read_exact(m->registry+0x60u,&m->allocator,8) || m->allocator!=target_base+0x75C4660u)return FALSE;
    m->stage=4u;
    uint32_t bucket=tt_bindings_gui_hash(m->key,0u)&m->mask;
    for(unsigned distance=1u;distance<=(unsigned)m->probe+1u;++distance,++bucket) {
        unsigned char occupancy=0;uint32_t key=0,mods=0;
        if((uint64_t)bucket>(uint64_t)m->mask+1u+m->probe || m->buckets>UINTPTR_MAX-40u*(uintptr_t)(bucket+1u))return FALSE;
        uintptr_t at=m->buckets+40u*(uintptr_t)bucket;
        if(!read_exact(at+4u,&occupancy,1))return FALSE;
        if(!occupancy || distance>occupancy)break;
        if(!read_exact(at+8u,&key,4) || !read_exact(at+12u,&mods,4))return FALSE;
        if(key==m->key && !mods) {
            if(!ld_vector(at+0x10u,MRK20_GROUP_LIMIT,8u,&m->groups))return FALSE;
            m->found=1u;break;
        }
    }
    m->stage=5u;
    for(unsigned i=0;i<(unsigned)m->groups.count;++i) {
        Mrk20Group *g=&m->group[i];m->index=i;
        if(!read_exact(m->groups.array+(uintptr_t)i*8u,&g->address,8) || !ld_pointer(g->address) ||
           !ld_vector(g->address+0x30u,MRK20_LISTENER_LIMIT,8u,&g->widgets) ||
           !ld_vector(g->address+0x18u,MRK20_LISTENER_LIMIT,8u,&g->globals))return FALSE;
        g->close_action=ach_pdx_equals(g->address+0x48u,"close_window");
        m->close_count+=g->close_action!=FALSE;
        for(unsigned kind=1u;kind<=2u;++kind) {
            const LoadGameVector *v=kind==1u?&g->widgets:&g->globals;
            for(unsigned j=0;j<(unsigned)v->count;++j) {
                uintptr_t at=0;if(!read_exact(v->array+(uintptr_t)j*8u,&at,8) || !mrk20_listener(s,m,at,i,kind))return FALSE;
            }
        }
    }
    m->stage=6u;
    if(!m->focus && !m->focus_secondary) {
        for(unsigned i=0;i<m->count;++i) {
            const Mrk20Listener *l=&m->listener[i];if(l->kind!=1u || (l->flags&8u))continue;
            if(m->winner==UINT32_MAX){m->winner=i;continue;}
            BOOL second=FALSE;
            if(!mrk20_choose(&m->listener[m->winner].path,&l->path,&second))return FALSE;
            if(second)m->winner=i;
        }
        m->winner_known=1u;
    }
    m->full=TRUE;m->stage=m->index=0u;return TRUE;
}
static void mrk20_print(unsigned round,const Mrk20Keys *m) {
    printf("MRK20_CURRENT round=%u metadata_ready=1 key=%u modifiers=0 groups=%d close_groups=%u listeners=%u visible=%u unknown_callbacks=%u focus_present=%u secondary_focus_present=%u capture_present=%u receiving=%u modal_present=%u winner_known=%u winner_index=%u native_calls=0 native_dispatch_proof=0 callback_result_proof=0\n",
        round,m->key,m->groups.count,m->close_count,m->count,m->visible,m->unknown_callbacks,m->focus!=0,m->focus_secondary!=0,
        m->capture[0]!=0 || m->capture[1]!=0 || m->capture[2]!=0,m->receiving,m->modal!=0,m->winner_known,m->winner);
    for(unsigned i=0;i<(unsigned)m->groups.count;++i)
        printf("MRK20_GROUP round=%u index=%u close_window=%u widgets=%d globals=%d arbitrary_identifier=0\n",
            round,i,m->group[i].close_action,m->group[i].widgets.count,m->group[i].globals.count);
    for(unsigned i=0;i<m->count;++i) {
        const Mrk20Listener *l=&m->listener[i];
        printf("MRK20_LISTENER round=%u index=%u group=%u kind=%u close_window=%u token=%u role=%u flags=%X path_ready=%u path_count=%u callback_vt_rva=%X invoke_rva=%X body_rva=%X callback_known=%u first_candidate=%u native_winner_proof=0\n",
            round,i,l->group,l->kind,l->close_action,l->token,l->role,l->flags,l->path_ready,l->path.count,
            mrk20_rva(l->callback_vt),mrk20_rva(l->invoke),mrk20_rva(l->body),l->callback_known,m->winner_known && m->winner==i);
        for(unsigned j=0;j<l->path.count;++j)
            printf("MRK20_PATH round=%u listener=%u index=%u vt_rva=%X flags=%X child_count=%u context_same=1 member_verified=1 names_read=0\n",
                round,i,j,mrk20_rva(l->path.node[j].vtable),l->path.node[j].flags,l->path.node[j].count);
    }
}
#undef GetModuleHandleW
#include "../tools/rules_preset_global_metadata_20261020.inc"
#include "../tools/confirmation_popup_metadata_20261020.inc"

static BOOL mrk20_measure(unsigned round,const MapDocument *anchor,const MrwLayout *layout) {
    Mrk20Source *s=calloc(2u,sizeof(*s));Mrk20Keys *m=calloc(2u,sizeof(*m));BOOL ready=FALSE,coherent=FALSE;
    if(!s || !m)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    __try {
        if(!mrk20_source_sample(1u,anchor,layout,&s[0]) || !s[0].layout.shown ||
           !mrk20_keys(&s[0],&m[0]) || !mrk20_keys(&s[0],&m[1]) || memcmp(&m[0],&m[1],sizeof(*m)) ||
           !mrk20_source_sample(1u,anchor,layout,&s[1]) || !mrk20_source_equal(&s[0],&s[1]))__leave;
        ready=TRUE;
    } __finally {coherent=mrr_finish(scope,ready,layout->view.context);}
done:
    printf("MRK20_METADATA round=%u complete=%u coherent=%u final2=%u stage=%u index=%u view_stage=%ld busy=%u ranges=%u bytes=%u reason=%u pass=%u foreground_proof=0\n",
        round,ready,coherent,coherent,m?m[0].stage:0u,m?m[0].index:0u,(long)mgr_view_failure_stage,mgr_view_busy,
        rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.pass);
    if(coherent)mrk20_print(round,m);
    if(s){SecureZeroMemory(s,2u*sizeof(*s));free(s);}if(m){SecureZeroMemory(m,2u*sizeof(*m));free(m);}return coherent;
}
static BOOL mrk20_global_measure(unsigned round) {
    MapDocument *d=calloc(2u,sizeof(*d));Mrg20Metadata *g=calloc(2u,sizeof(*g));
    Cfp20Metadata *p=calloc(2u,sizeof(*p));BOOL ready=FALSE,coherent=FALSE;unsigned segment=0u;
    if(!d || !g || !p)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    __try {
        segment=1u;if(!mrk20_discovery(&d[0]))__leave;
        segment=2u;if(!mrg20_sample(d[0].layout.proof.context,&g[0]))__leave;
        segment=3u;if(!cfp20_sample(d[0].layout.proof.root,d[0].layout.proof.context,0,&p[0]))__leave;
        segment=4u;if(!mrg20_sample(d[0].layout.proof.context,&g[1]))__leave;
        segment=5u;if(!cfp20_sample(d[0].layout.proof.root,d[0].layout.proof.context,0,&p[1]))__leave;
        segment=6u;if(memcmp(&g[0],&g[1],sizeof(*g)))__leave;
        segment=7u;if(memcmp(&p[0],&p[1],sizeof(*p)))__leave;
        segment=8u;if(!mrk20_discovery(&d[1]))__leave;
        segment=9u;if(memcmp(&d[0],&d[1],sizeof(*d)))__leave;
        segment=10u;
        ready=TRUE;
    } __finally {coherent=mrr_finish(scope,ready,d[0].layout.proof.context);}
done:
    printf("MRG20_METADATA round=%u complete=%u coherent=%u final2=%u segment=%u stage=%u popup_stage=%u popup_complete=%u popup_sample_complete=%u discovery_stage=%u reason=%u pass=%u active_mrw_proof=0 native_calls=0\n",
        round,coherent,coherent,coherent,segment,g?g[0].stage:0u,p?p[0].stage:0u,
        coherent && p && p[0].complete,p && p[0].complete,mrk20_stage,rds_last.reason,rds_last.pass);
    if(coherent){mrg20_print(round,g);cfp20_print(round,p);}
    if(d){SecureZeroMemory(d,2u*sizeof(*d));free(d);}if(g){SecureZeroMemory(g,2u*sizeof(*g));free(g);}
    if(p){SecureZeroMemory(p,2u*sizeof(*p));free(p);}return coherent;
}
int main(int argc,char **argv) {
    if(argc!=2 || strcmp(argv[1],"--preset-global-resolver-session49-v1"))return 1;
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
    printf("MRG20_END global_metadata_coherent=%u metadata_coherent=%u elapsed_ms=%lu reads=%llu bytes=%llu budget_refused=%u own_core_read_refused=%u session_post=1 exact_exe_post=1 loaded_core_post=1 native_calls=0 input=0 target_writes=0\n",
        global_count,ready_count,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes,probe_budget_refused,probe_own_core_refused);
    result=global_count && !probe_budget_refused && !probe_own_core_refused?0:3;
done:CloseHandle(target_handle);return result;
}


