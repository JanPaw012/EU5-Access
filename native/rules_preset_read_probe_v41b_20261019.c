/* Start41/E136: bounded PDB-free pure MRW source/admission metadata.
 * No request, post, native callback, input, target write or installed state.
 * Actual MRC root reads its three public tab captions privately; all source
 * buffers are erased. Preset names/values/editor buffers are never read.
 * The helper-local owner is NOT an installed controller ticket/history. */
#define main rules_preset_read_v41b_unused_legacy_main
#include "tooltip_map_source_probe.c"
#undef main

/* The old scaffold compiles MRW before its foreground diagnostic macro.
 * Reinclude the SAME source file under local names after that macro. This
 * removes only the foreground prerequisite for this pure diagnostic reader;
 * no installed owner/ticket/pause/TTL/activation proof is claimed. */
#undef EU5ACCESS_MAP_RULES_PRESET_SOURCE
#define MrwSource Rp41LocalSource
#define MrwParentClosed Rp41LocalParentClosed
#define mrw_modal_stamp rp41_full_modal_stamp
#define mrw_lobby_sample rp41_full_lobby_sample
#define mrw_active_map rp41_full_active_map
#define mrw_source_sample rp41_full_source_sample
#define mrw_source_equal rp41_full_source_equal
#define mrw_read rp41_full_read
#define mrw_parent_closed_sample rp41_full_parent_closed_sample
#define mrw_parent_closed rp41_full_parent_closed
#define mrw_target_path rp41_full_target_path
#define mrw_surface rp41_full_surface
#include "map_rules_preset_source.inc"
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

#define RP41B_PID 38388u
#define RP41B_CREATION UINT64_C(134368328510748134)
#define RP41B_CORE_BASE UINT64_C(140714750050304)
#define RP41B_CORE_SIZE 8466432u
typedef struct Rp41Stage {unsigned stage,node;uint32_t flags;unsigned char shown;int canvas;} Rp41Stage;
typedef struct Rp41Bindings {
    BOOL open,ironman,reset,close,close_widget_known,open_enabled,ironman_enabled,reset_enabled,close_enabled;
    BOOL closed_surface,strict_back,read_back,roots,roots_match,tools_empty;
    BOOL focus_read[2],focus_zero[2],focus_open[2],focus_ironman[2],focus_reset[2],focus_close[2];
} Rp41Bindings;
static BOOL rp41_modules(void) {
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,target_id);
    if(snap==INVALID_HANDLE_VALUE)return FALSE;
    MODULEENTRY32W m={0};m.dwSize=sizeof(m);unsigned exe=0,core=0;uintptr_t base=0;BOOL valid=TRUE;
    if(Module32FirstW(snap,&m))do {
        if(!_wcsicmp(m.szModule,L"eu5.exe")){++exe;base=(uintptr_t)m.modBaseAddr;}
        if(!_wcsicmp(m.szModule,L"EU5AccessCore.dll")) {
            ++core;if((uint64_t)(uintptr_t)m.modBaseAddr!=RP41B_CORE_BASE || m.modBaseSize!=RP41B_CORE_SIZE)valid=FALSE;
        }
    }while(Module32NextW(snap,&m));
    CloseHandle(snap);
    if(!valid || exe!=1u || core!=1u || !base || (target_base && target_base!=base))return FALSE;
    target_base=base;return TRUE;
}
static void rp41_reset(void) {
    mgr_view_busy=FALSE;mrc_failure_stage=0u;mrc_panel_stage=0u;
    InterlockedExchange(&mgr_view_failure_stage,0);ZeroMemory(&rds_last,sizeof(rds_last));
}
static BOOL rp41_pin(MapDocument *map,unsigned *stage) {
    MgrJob local={0};MapDocument after={0};MgrView repeat={0};BOOL valid=FALSE,checked=FALSE;
    rp41_reset();*stage=1u;RdsScope *scope=rds_begin();if(!scope)return FALSE;
    __try {
        if(!mp_snapshot(&local.document))__leave;
        *stage=2u;if(!mgr_view_snapshot(&local.document,&local.view) || local.view.state!=MGR_OPEN)__leave;
        *stage=3u;if(!mgr_selection(&local.document,&local.selection,&local.country))__leave;
        *stage=4u;if(!mp_snapshot(&after) || memcmp(&after,&local.document,sizeof(after)) ||
            !mgr_view_snapshot(&after,&repeat) || !mgr_view_same_identity(&local.view,&repeat))__leave;
        valid=TRUE;*stage=0u;
    } __finally {checked=mrr_finish(scope,valid,local.document.layout.proof.context);}
    if(checked){local.serial=local.family=1u;mgr_job=local;*map=local.document;}
    SecureZeroMemory(&local,sizeof(local));SecureZeroMemory(&after,sizeof(after));SecureZeroMemory(&repeat,sizeof(repeat));
    return checked;
}
/* Diagnostic copy of the fixed MRW layout sequence. The actual mrw_read
 * below remains unmodified. These numeric stages only localize its refusal. */
static BOOL rp41_layout(const MgrView *view,MrwLayout *out,Rp41Stage *d,BOOL candidate) {
    MrwLayout l={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);unsigned char again=0;
    d->stage=100u;d->node=MRW_RULE_WINDOW;
    if(!view || view->state!=MGR_OPEN || !ld_pointer(view->controller) || !view->type ||
       view->type==UINT32_MAX || !mgr_node(view->window,view->context,&l.node[MRW_RULE_WINDOW]) ||
       l.node[MRW_RULE_WINDOW].vtable!=view->window_vtable || (l.node[MRW_RULE_WINDOW].flags&0x18u) ||
       !read_exact(view->controller+0xE0u,&l.shown,1) || l.shown>1u)return FALSE;
    l.view=*view;d->shown=l.shown;
#define RP41B_CHILD(p,s,v,c,a,t) do {d->stage=101u;d->node=(t);if(!mrw_child(&l,(p),(s),(v),(c),(a),(t)))return FALSE;} while(0)
    RP41B_CHILD(MRW_RULE_WINDOW,0u,0x630FE00u,2u,TRUE,MRW_BODY0);
    RP41B_CHILD(MRW_BODY0,1u,0x630FE00u,2u,TRUE,MRW_BODY1);
    RP41B_CHILD(MRW_BODY1,1u,0x6315CE8u,3u,TRUE,MRW_HOLDER);
    RP41B_CHILD(MRW_HOLDER,1u,0x6565C10u,2u,FALSE,MRW_WINDOW);
    d->stage=102u;if(!object_name_is(l.node[MRW_WINDOW].widget,"game_rules_preset") ||
        (l.node[MRW_WINDOW].flags&0x18u)!=(l.shown?0u:0x18u))return FALSE;
    BOOL active=l.shown!=0;
    RP41B_CHILD(MRW_WINDOW,0u,0x630FE00u,2u,active,MRW_WRAP);
    RP41B_CHILD(MRW_WRAP,0u,0x630FE00u,1u,active,MRW_TITLE_HOLDER);
    RP41B_CHILD(MRW_TITLE_HOLDER,0u,TEXT_VTABLE_RVA,0u,active,MRW_TITLE);
    RP41B_CHILD(MRW_WRAP,1u,0x630FE00u,3u,active,MRW_CONTENT);
    RP41B_CHILD(MRW_CONTENT,0u,0x656DE80u,1u,active,MRW_EDITOR);
    d->stage=103u;if(!object_name_is(l.node[MRW_EDITOR].widget,"preset_name_edit"))return FALSE;
    RP41B_CHILD(MRW_CONTENT,1u,0x6319C88u,2u,active,MRW_LIST);
    RP41B_CHILD(MRW_CONTENT,2u,TESTER_ROW_VTABLE_RVA,3u,active,MRW_FOOTER);
    RP41B_CHILD(MRW_FOOTER,0u,BUTTON_VTABLE_RVA,1u,FALSE,MRW_DELETE_BUTTON);
    RP41B_CHILD(MRW_FOOTER,1u,BUTTON_VTABLE_RVA,1u,FALSE,MRW_SAVE_BUTTON);
    RP41B_CHILD(MRW_FOOTER,2u,BUTTON_VTABLE_RVA,1u,FALSE,MRW_OVERWRITE_BUTTON);
    RP41B_CHILD(MRW_WINDOW,1u,BUTTON_VTABLE_RVA,0u,active,MRW_CLOSE_BUTTON);
#undef RP41B_CHILD
    d->stage=104u;if(!read_exact(base+0x656DE80u+0x248u,&l.setter,8) || l.setter!=base+0x323AFE0u ||
        !read_exact(base+0x656DE80u+0x260u,&l.getter,8) || l.getter!=base+0x3163500u)return FALSE;
    for(unsigned i=MRW_DELETE_BUTTON;i<=MRW_OVERWRITE_BUTTON;++i) {
        d->stage=105u;d->node=i;d->flags=l.node[i].flags;unsigned hidden=l.node[i].flags&0x18u;
        /* Diagnostic variant only: the measured CLOSED preset may hide
         * these footer children with bit8 alone. No active gate is changed. */
        BOOL closed_footer8=candidate && !l.shown &&
            (l.node[MRW_WINDOW].flags&0x18u)==0x18u && hidden==8u;
        if(hidden && hidden!=0x18u && !closed_footer8)return FALSE;
    }
    for(unsigned i=0;i<MRW_NODE_COUNT;++i) {
        MgrNode repeat={0};d->stage=106u;d->node=i;d->flags=l.node[i].flags;
        if(!mgr_node(l.node[i].widget,view->context,&repeat) || memcmp(&l.node[i],&repeat,sizeof(repeat)))return FALSE;
        d->stage=107u;d->canvas=tnc_current(mgr_canvas_read,NULL,view->context,l.node[i].widget,
            !(l.node[i].flags&8u),&l.node[i].canvas);
        if(d->canvas!=TNC_OK)return FALSE;
    }
    d->stage=108u;if(!read_exact(view->controller+0xE0u,&again,1) || again!=l.shown)return FALSE;
    l.loaded=TRUE;*out=l;return TRUE;
}
static BOOL rp41_layout_pair(const MgrView *view,MrwLayout *out,Rp41Stage *d,BOOL candidate) {
    MrwLayout a={0},b={0};
    if(!rp41_layout(view,&a,d,candidate) || !rp41_layout(view,&b,d,candidate))return FALSE;
    d->stage=109u;if(memcmp(&a,&b,sizeof(a)))return FALSE;*out=b;return TRUE;
}
static BOOL rp41_source(const MapDocument *anchor,MrwSource *out,Rp41Stage *d,BOOL candidate) {
    MgrView discovery={0};MrwLayout path={0};ZeroMemory(out,sizeof(*out));ZeroMemory(d,sizeof(*d));
    d->stage=1u;if(!mgr_view_snapshot(anchor,&discovery))return FALSE;
    if(!rp41_layout_pair(&discovery,&path,d,candidate))return FALSE;
    d->stage=3u;if(path.shown) {if(!mrw_active_map(anchor,&path,&out->map))return FALSE;}
    else if(!mp_snapshot(&out->map))return FALSE;
    d->stage=4u;if(!mrc_root_sample(&out->map,&out->root))return FALSE;
    d->stage=5u;if(!mgr_job_identity(&out->map,&out->root.view))return FALSE;
    if(!rp41_layout_pair(&out->root.view,&out->layout,d,candidate))return FALSE;
    d->stage=7u;if(!mrw_layout_identity(&path,&out->layout) || path.shown!=out->layout.shown)return FALSE;
    d->stage=8u;if(!mrp_model_sample(&out->root,&out->model))return FALSE;
    d->stage=9u;if(!ld_vector(out->root.view.controller+0x80u,MRC_PRESET_LIMIT,8u,&out->presets) ||
        (out->model.selected>=0 && out->model.selected>=out->presets.count) ||
        (out->presets.count && !read_exact(out->presets.array,out->preset,(SIZE_T)out->presets.count*8u)))return FALSE;
    for(unsigned i=0;i<(unsigned)out->presets.count;++i) {
        d->stage=10u;if(!ld_pointer(out->preset[i]))return FALSE;
        for(unsigned j=0;j<i;++j)if(out->preset[i]==out->preset[j])return FALSE;
    }
    out->loaded=TRUE;d->stage=0u;d->node=0u;d->canvas=0;return TRUE;
}
static void rp41_split(unsigned sample,const MapDocument *anchor,LARGE_INTEGER frequency,BOOL candidate) {
    MrwSource *pair=calloc(2u,sizeof(*pair));if(!pair)return;
    Rp41Stage d[2]={{0}};BOOL result[2]={0},complete=FALSE,coherent=FALSE;
    LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;rp41_reset();QueryPerformanceCounter(&start);
    RdsScope *scope=rds_begin();if(scope) {
        __try {
            for(unsigned i=0;i<2u;++i)result[i]=rp41_source(anchor,&pair[i],&d[i],candidate);
            complete=result[0]==result[1] && !memcmp(&d[0],&d[1],sizeof(d[0])) &&
                (!result[0] || mrw_source_equal(&pair[0],&pair[1]));
        } __finally {coherent=mrr_finish(scope,complete,anchor->layout.proof.context);}
    }
    QueryPerformanceCounter(&end);
    printf("RP41B_SPLIT sample=%u candidate_variant=%u allow_closed_footer8=%u observations_complete=%u coherent=%u first=%u second=%u stage_first=%u stage_second=%u node_first=%u node_second=%u flags_first=%u flags_second=%u shown_first=%u shown_second=%u canvas_first=%d canvas_second=%d busy=%u view_stage=%ld content_stage=%u elapsed_us=%llu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2 diagnostic_equivalent_only=1 foreground_proof=0 ticket_proof=0 request_proof=0 payloads=0\n",
        sample,candidate,candidate,complete,coherent,result[0],result[1],d[0].stage,d[1].stage,d[0].node,d[1].node,d[0].flags,d[1].flags,d[0].shown,d[1].shown,d[0].canvas,d[1].canvas,
        mgr_view_busy,(long)mgr_view_failure_stage,mrc_failure_stage,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.ranges,rds_last.bytes,
        rds_last.reason,rds_last.index,rds_last.pass);
    SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);
}
static BOOL rp41_bindings_sample(const MapDocument *anchor,Rp41Bindings *out) {
    MapDocument map={0};MrcRoot root={0};MrwSource *s=calloc(1u,sizeof(*s));
    MrpBinding open={0},ironman={0},reset={0};MrwBinding close={0};Found roots={0};BOOL complete=FALSE;
    if(!s)return FALSE;
    if(!mp_snapshot(&map) || !mrc_root_sample(&map,&root) || !mgr_job_identity(&map,&root.view))goto done;
    out->open=mrp_binding(&root,MRP_OPEN_PRESET_MANAGER,&open);out->open_enabled=out->open && open.enabled;
    out->ironman=mrp_binding(&root,MRP_IRONMAN,&ironman);out->ironman_enabled=out->ironman && ironman.enabled;
    out->reset=mrp_binding(&root,MRP_RESET,&reset);out->reset_enabled=out->reset && reset.enabled;
    if(mrw_layout_snapshot(&root.view,&s->layout)) {
        s->map=map;s->root=root;s->loaded=TRUE;
        out->close_widget_known=TRUE;
        out->close=mrw_binding(&s->layout,MRW_CLOSE,&close);out->close_enabled=out->close && close.enabled;
        if(out->open)out->closed_surface=mrw_closed_surface(s,open.button);
    }
    out->strict_back=mp_surface_ready(&map,MP_BACK);out->read_back=mp_read_surface_ready(&map,MP_BACK);
    for(unsigned i=0;i<2u;++i) {
        uintptr_t at=0;out->focus_read[i]=read_exact(root.view.context+(i?0x120u:0x118u),&at,8);
        out->focus_zero[i]=out->focus_read[i] && !at;
        out->focus_open[i]=out->focus_read[i] && out->open && at==open.button;
        out->focus_ironman[i]=out->focus_read[i] && out->ironman && at==ironman.button;
        out->focus_reset[i]=out->focus_read[i] && out->reset && at==reset.button;
        /* The active Close binder correctly refuses a hidden window. Its
         * physical identity is still known from the fresh full layout. */
        out->focus_close[i]=out->focus_read[i] && out->close_widget_known &&
            at==s->layout.node[MRW_CLOSE_BUTTON].widget;
    }
    out->roots=discover_gui_dialogs_from_roots(&roots);
    if(out->roots){out->roots_match=gui_roots_match_found(&roots);out->tools_empty=tool_dialogs_empty(&roots);}
    MapDocument after={0};MgrView view={0};
    complete=mgr_owner_matches(anchor,&map) && mp_snapshot(&after) && !memcmp(&map,&after,sizeof(map)) &&
        mgr_view_snapshot(&after,&view) && mgr_view_same_identity(&root.view,&view);
done:
    SecureZeroMemory(&root,sizeof(root));SecureZeroMemory(s,sizeof(*s));free(s);
    SecureZeroMemory(&open,sizeof(open));SecureZeroMemory(&ironman,sizeof(ironman));SecureZeroMemory(&reset,sizeof(reset));
    SecureZeroMemory(&close,sizeof(close));return complete;
}
static void rp41_bindings(unsigned sample,const MapDocument *anchor,LARGE_INTEGER frequency) {
    Rp41Bindings a={0},b={0};BOOL complete=FALSE,coherent=FALSE;rp41_reset();
    LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;QueryPerformanceCounter(&start);
    RdsScope *scope=rds_begin();if(scope) {
        __try {complete=rp41_bindings_sample(anchor,&a) && rp41_bindings_sample(anchor,&b) && !memcmp(&a,&b,sizeof(a));}
        __finally {coherent=mrr_finish(scope,complete,anchor->layout.proof.context);}
    }
    QueryPerformanceCounter(&end);
    printf("RP41B_BIND sample=%u observations_complete=%u coherent=%u open=%u ironman=%u reset=%u close=%u close_widget_known=%u open_enabled=%u ironman_enabled=%u reset_enabled=%u close_enabled=%u closed_surface=%u strict_back=%u read_back=%u roots=%u roots_match=%u tools_empty=%u busy=%u view_stage=%ld content_stage=%u elapsed_us=%llu reads=%llu bytes=%llu reason=%u index=%u pass=%u final_checks_required=2 foreground_proof=0 previous_job_proof=0 request_proof=0\n",
        sample,complete,coherent,a.open,a.ironman,a.reset,a.close,a.close_widget_known,a.open_enabled,a.ironman_enabled,a.reset_enabled,a.close_enabled,
        a.closed_surface,a.strict_back,a.read_back,a.roots,a.roots_match,a.tools_empty,mgr_view_busy,(long)mgr_view_failure_stage,mrc_failure_stage,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),(unsigned long long)(probe_reads-reads),
        (unsigned long long)(probe_bytes-bytes),rds_last.reason,rds_last.index,rds_last.pass);
    for(unsigned i=0;i<2u;++i)printf("RP41B_FOCUS sample=%u slot=%u coherent=%u readable=%u zero=%u is_open=%u is_ironman=%u is_reset=%u is_close=%u values_printed=0 activation_focus_proof=0\n",
        sample,i,coherent,a.focus_read[i],a.focus_zero[i],a.focus_open[i],a.focus_ironman[i],a.focus_reset[i],a.focus_close[i]);
}
static BOOL rp41_probe(void) {
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0)return FALSE;
    unsigned cycles=0,pins=0,ready=0;Rp41LocalSource *source=calloc(1u,sizeof(*source));if(!source)return FALSE;
    for(unsigned sample=0;sample<8u && GetTickCount()-probe_started<14000u;++sample) {
        MapDocument map={0};unsigned stage=0;LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;
        QueryPerformanceCounter(&start);BOOL pinned=rp41_pin(&map,&stage);QueryPerformanceCounter(&end);++cycles;
        printf("RP41B_PIN sample=%u ready=%u stage=%u busy=%u view_stage=%ld elapsed_us=%llu reads=%llu bytes=%llu reason=%u index=%u pass=%u final_checks_required=2 helper_local_owner=1 foreground_proof=0 ticket_proof=0\n",
            sample,pinned,stage,mgr_view_busy,(long)mgr_view_failure_stage,
            (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
            (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.reason,rds_last.index,rds_last.pass);
        if(pinned) {
            ++pins;rp41_reset();reads=probe_reads;bytes=probe_bytes;QueryPerformanceCounter(&start);
            BOOL read=rp41_full_read(1u,&map,NULL,source);QueryPerformanceCounter(&end);if(read)++ready;
            printf("RP41B_ACTUAL sample=%u ready=%u busy=%u view_stage=%ld content_stage=%u shown_known=%u shown=%u rules_count=%d presets_count=%d elapsed_us=%llu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2 actual_mrw_read_source_reinclude=1 diagnostic_foreground_stub=1 expected_layout_null=1 foreground_proof=0 ticket_proof=0 ttl_proof=0 request_proof=0 native_calls=0 payloads=0\n",
                sample,read,mgr_view_busy,(long)mgr_view_failure_stage,mrc_failure_stage,read,read?source->layout.shown:0u,
                read?source->model.model.count:0,read?source->presets.count:0,
                (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
                (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.ranges,rds_last.bytes,
                rds_last.reason,rds_last.index,rds_last.pass);
            SecureZeroMemory(source,sizeof(*source));
            rp41_split(sample,&map,frequency,FALSE);rp41_split(sample,&map,frequency,TRUE);rp41_bindings(sample,&map,frequency);
        }
        SecureZeroMemory(&mgr_job,sizeof(mgr_job));SecureZeroMemory(&map,sizeof(map));
        if(sample<7u && GetTickCount()-probe_started<14000u)Sleep(25u);
    }
    SecureZeroMemory(source,sizeof(*source));free(source);
    printf("RP41B_END cycles=%u pins=%u actual_ready=%u elapsed_ms=%lu reads=%llu bytes=%llu installed_state_read=0 pdb=0 native_calls=0 input=0 target_writes=0 private_payloads=0 historical_cause_proof=0\n",
        cycles,pins,ready,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes);
    return pins!=0u;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--preset-read-v41b"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=RP41B_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=RP41B_CREATION || *end)return 1;
    target_id=RP41B_PID;target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !rp41_modules() || !exact_game_hash())goto done;
    printf("RP41B_BEGIN pid=%lu creation=%llu session_pinned=1 loaded_core_pinned=1 exact_exe=1 diagnostic_foreground_stub=1 max_cycles=8 max_ms=15000 max_reads=3000000 max_bytes=100663296 foreground_proof=0 ticket_proof=0 pause_proof=0 ttl_proof=0 request_proof=0 previous_job_proof=0 pdb=0 own_layout=0 native_calls=0 input=0 target_writes=0 private_payloads=0\n",
        (unsigned long)target_id,(unsigned long long)creation);
    BOOL measured=rp41_probe();
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !rp41_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("RP41B_POST session=1 loaded_core_pinned=1 exact_exe=1 measured=%u native_calls=0 input=0 target_writes=0\n",measured);
    result=measured?0:2;
done:CloseHandle(target_handle);return result;
}

