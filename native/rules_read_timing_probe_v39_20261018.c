/* Exact Start39/ECFF, PDB-free RPM-only Rules timing and binding metadata.
 * Reuses the pure state/item/panel sequence of the earlier timing probe.
 * No installed-DLL state, source title, rule name/value, getter, native call,
 * picker, input, target write or reconstruction of a historical request. */
#define main rules_read_timing_v39_unused_legacy_main
#include "tooltip_map_source_probe.c"
#undef main

#define RR39_PID 41724u
#define RR39_CREATION UINT64_C(134368291466873127)
#define RR39_CORE_BASE UINT64_C(140713219522560)
#define RR39_CORE_SIZE 8458240u
enum {RR39_STATE,RR39_ITEM,RR39_PANEL};
typedef struct Rr39Pins {MrcRoot root;MrcItem item;MrcPanel *panel;} Rr39Pins;

static BOOL rr39_modules(void) {
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,target_id);
    if(snapshot==INVALID_HANDLE_VALUE)return FALSE;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    unsigned exe=0,core=0;uintptr_t base=0;BOOL valid=TRUE;
    if(Module32FirstW(snapshot,&module))do {
        if(!_wcsicmp(module.szModule,L"eu5.exe")){++exe;base=(uintptr_t)module.modBaseAddr;}
        if(!_wcsicmp(module.szModule,L"EU5AccessCore.dll")) {
            ++core;if((uint64_t)(uintptr_t)module.modBaseAddr!=RR39_CORE_BASE || module.modBaseSize!=RR39_CORE_SIZE)valid=FALSE;
        }
    }while(Module32NextW(snapshot,&module));
    CloseHandle(snapshot);
    if(!valid || exe!=1u || core!=1u || !base || (target_base && target_base!=base))return FALSE;
    target_base=base;return TRUE;
}
static BOOL rr39_live(MapDocument *map,MrcRoot *root) {
    MpButtonBinding back={0};
    return mgr_job.serial && mp_snapshot(map) && mrc_root_sample(map,root) &&
        mgr_job_identity(map,&root->view) && mgr_button_binding_sample(map,TRUE,&back) &&
        mre_surface(map,&root->view,back.button);
}
static void rr39_stages_reset(void) {
    mgr_view_busy=FALSE;mrc_failure_stage=0u;mrc_panel_stage=0u;
    InterlockedExchange(&mgr_view_failure_stage,0);ZeroMemory(&rds_last,sizeof(rds_last));
}
static BOOL rr39_pin_pair(Rr39Pins *pins,uintptr_t *context) {
    MapDocument map={0},after_map={0};MrcRoot root={0},after_root={0};
    MgrJob job={0};MrcItem again={0};BOOL found=FALSE;
    if(!pins || !pins->panel || !context || !mp_snapshot(&map))return FALSE;
    *context=map.layout.proof.context;
    if(!mrc_root_sample(&map,&root) || !mgr_selection(&map,&job.selection,&job.country))return FALSE;
    /* A helper-selected representative, never the accessibility highlight. */
    for(unsigned i=0;i<(unsigned)root.model.count;++i) {
        MgrNode row={0};
        if(!mrc_child(&root.list,i,0x6315CE8u,1u,FALSE,&row))return FALSE;
        unsigned hidden=row.flags&0x18u;if(hidden==0x18u)continue;if(hidden)return FALSE;
        if(!mrc_item_sample(&root,i,&pins->item) || !mrc_item_sample(&root,i,&again) ||
           memcmp(&pins->item,&again,sizeof(again)))return FALSE;
        found=TRUE;break;
    }
    if(!found || !mrc_panel_snapshot(&root,pins->panel) || !mp_snapshot(&after_map) ||
       memcmp(&map,&after_map,sizeof(map)) || !mrc_root_sample(&after_map,&after_root) ||
       !mre_root_current(&root,&after_root))return FALSE;
    job.document=map;job.view=root.view;job.serial=job.family=1u;
    mgr_job=job;pins->root=root;return TRUE;
}
static BOOL rr39_pin(Rr39Pins *pins) {
    rr39_stages_reset();uintptr_t context=0;RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL valid=FALSE,checked=FALSE;
    __try {valid=rr39_pin_pair(pins,&context);}
    __finally {checked=mrr_finish(scope,valid,context);}
    if(!checked) {
        SecureZeroMemory(&mgr_job,sizeof(mgr_job));SecureZeroMemory(&pins->root,sizeof(pins->root));
        SecureZeroMemory(&pins->item,sizeof(pins->item));SecureZeroMemory(pins->panel,sizeof(*pins->panel));
    }
    return checked;
}
static BOOL rr39_pair(unsigned kind,const Rr39Pins *pins,MrcItem *item,MrcPanel *panel,unsigned *state) {
    MapDocument map={0},after_map={0};MrcRoot root={0},after_root={0};
    if(kind==RR39_STATE) {
        MgrView view={0};MpButtonBinding binding={0};
        if(!mp_snapshot(&map) || !mgr_view_snapshot(&map,&view) || !mgr_job_identity(&map,&view) ||
           !mgr_button_binding_sample(&map,view.state==MGR_OPEN,&binding) ||
           !mgr_action_surface(&map,&view,binding.button,FALSE))return FALSE;
        *state=view.state;return view.state==MGR_OPEN;
    }
    if(!rr39_live(&map,&root) || !mre_root_current(&pins->root,&root))return FALSE;
    if(kind==RR39_ITEM) {if(!mrc_item_current(&root,&pins->item,item))return FALSE;}
    else if(kind==RR39_PANEL) {if(!mrc_panel_snapshot(&root,panel) || !mrc_panel_identity(pins->panel,panel))return FALSE;}
    else return FALSE;
    return rr39_live(&after_map,&after_root) && !memcmp(&map,&after_map,sizeof(map)) && mre_root_current(&root,&after_root);
}
static BOOL rr39_measure(unsigned sample,unsigned kind,const Rr39Pins *pins,LARGE_INTEGER frequency) {
    static const char *const names[]={"state","item","panel"};
    MrcItem *item=calloc(1,sizeof(*item));MrcPanel *panel=calloc(1,sizeof(*panel));
    if(!item || !panel){free(item);free(panel);return FALSE;}
    LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;
    unsigned state=0u;BOOL valid=FALSE,checked=FALSE;rr39_stages_reset();QueryPerformanceCounter(&start);
    RdsScope *scope=rds_begin();if(scope) {
        __try {valid=rr39_pair(kind,pins,item,panel,&state);}
        __finally {checked=mrr_finish(scope,valid,pins->root.view.context);}
    }
    QueryPerformanceCounter(&end);
    printf("RR39_READ sample=%u kind=%s ready=%u provisional=%u state=%u busy=%u elapsed_us=%llu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u content_stage=%u view_stage=%ld panel_stage=%u representative_index=%u panel_count=%u presets=%d final_checks_required=2 native_calls=0 foreground_proof=0 controller_ticket_proof=0 pause_proof=0 payloads=0\n",
        sample,names[kind],checked,valid,state,mgr_view_busy,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),
        scope?rds_last.ranges:0u,scope?rds_last.bytes:0u,scope?rds_last.reason:0u,
        scope?rds_last.index:0u,scope?rds_last.pass:0u,mrc_failure_stage,(long)mgr_view_failure_stage,mrc_panel_stage,
        pins->item.index,checked && kind==RR39_PANEL?panel->count:0u,checked && kind==RR39_PANEL?panel->presets.count:0);
    SecureZeroMemory(item,sizeof(*item));free(item);SecureZeroMemory(panel,sizeof(*panel));free(panel);return checked;
}
typedef struct Rr39Binding {
    BOOL attempted,previous[2],next[2],previous_equal,next_equal;
} Rr39Binding;
static BOOL rr39_binding_pair(const Rr39Pins *pins,Rr39Binding *out) {
    MapDocument map={0},after_map={0};MrcRoot root={0},after_root={0};MrcItem item={0},again={0};
    MrbBinding previous[2]={{0}},next[2]={{0}};
    if(!rr39_live(&map,&root) || !mre_root_current(&pins->root,&root) || !mrc_item_current(&root,&pins->item,&item))return FALSE;
    /* FALSE binding observations still owe final2. Do not stop before the
     * other direction/sample; no native predicate or event is evaluated. */
    out->attempted=TRUE;
    for(unsigned i=0;i<2u;++i) {
        out->previous[i]=mrb_binding_sample(&root,&item,MRE_PREVIOUS,0u,&previous[i]);
        out->next[i]=mrb_binding_sample(&root,&item,MRE_NEXT,0u,&next[i]);
    }
    out->previous_equal=out->previous[0] && out->previous[1] && !memcmp(&previous[0],&previous[1],sizeof(previous[0]));
    out->next_equal=out->next[0] && out->next[1] && !memcmp(&next[0],&next[1],sizeof(next[0]));
    BOOL complete=mrc_item_current(&root,&pins->item,&again) && mre_item_equal(&item,&again) &&
        rr39_live(&after_map,&after_root) && !memcmp(&map,&after_map,sizeof(map)) && mre_root_current(&root,&after_root);
    SecureZeroMemory(&item,sizeof(item));SecureZeroMemory(&again,sizeof(again));
    SecureZeroMemory(previous,sizeof(previous));SecureZeroMemory(next,sizeof(next));return complete;
}
static BOOL rr39_binding(unsigned sample,const Rr39Pins *pins,LARGE_INTEGER frequency) {
    Rr39Binding out={0};LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;
    BOOL complete=FALSE,coherent=FALSE;rr39_stages_reset();QueryPerformanceCounter(&start);RdsScope *scope=rds_begin();
    if(scope) {
        __try {complete=rr39_binding_pair(pins,&out);}
        __finally {coherent=mrr_finish(scope,complete,pins->root.view.context);}
    }
    QueryPerformanceCounter(&end);
    printf("RR39_BINDING sample=%u observations_complete=%u coherent=%u attempted=%u previous_first=%u previous_second=%u previous_equal=%u next_first=%u next_second=%u next_equal=%u representative_index=%u choices=%d busy=%u content_stage=%u view_stage=%ld elapsed_us=%llu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2 first_visible_representative=1 highlighted_item_proof=0 request_admission_proof=0 historical_cause_proof=0 predicate_calls=0 native_calls=0 payloads=0\n",
        sample,complete,coherent,out.attempted,out.previous[0],out.previous[1],out.previous_equal,out.next[0],out.next[1],out.next_equal,
        pins->item.index,pins->item.choices.count,mgr_view_busy,mrc_failure_stage,(long)mgr_view_failure_stage,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),
        scope?rds_last.ranges:0u,scope?rds_last.bytes:0u,scope?rds_last.reason:0u,scope?rds_last.index:0u,scope?rds_last.pass:0u);
    SecureZeroMemory(&out,sizeof(out));return coherent;
}
static BOOL rr39_probe(void) {
    Rr39Pins pins={0};pins.panel=calloc(1,sizeof(*pins.panel));LARGE_INTEGER frequency;
    if(!pins.panel || !QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0){free(pins.panel);return FALSE;}
    unsigned successes[3]={0},bindings=0,cycles=0;
    for(unsigned sample=0;sample<8u && GetTickCount()-probe_started<14000u;++sample) {
        LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;
        QueryPerformanceCounter(&start);BOOL pinned=rr39_pin(&pins);QueryPerformanceCounter(&end);++cycles;
        printf("RR39_PIN sample=%u ready=%u busy=%u elapsed_us=%llu reads=%llu bytes=%llu ranges=%u reason=%u index=%u pass=%u content_stage=%u view_stage=%ld panel_stage=%u final_checks_required=2 helper_local_job=1 foreground_proof=0 controller_ticket_proof=0 payloads=0\n",
            sample,pinned,mgr_view_busy,(unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
            (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),rds_last.ranges,rds_last.reason,rds_last.index,
            rds_last.pass,mrc_failure_stage,(long)mgr_view_failure_stage,mrc_panel_stage);
        if(pinned) {
            for(unsigned kind=RR39_STATE;kind<=RR39_PANEL;++kind)if(rr39_measure(sample,kind,&pins,frequency))++successes[kind];
            if(rr39_binding(sample,&pins,frequency))++bindings;
        }
        SecureZeroMemory(&mgr_job,sizeof(mgr_job));SecureZeroMemory(&pins.root,sizeof(pins.root));
        SecureZeroMemory(&pins.item,sizeof(pins.item));SecureZeroMemory(pins.panel,sizeof(*pins.panel));
        if(sample<7u && GetTickCount()-probe_started<14000u)Sleep(25u); /* No scope crosses this read-only interval. */
    }
    printf("RR39_END samples=%u state_ready=%u item_ready=%u panel_ready=%u binding_coherent=%u elapsed_ms=%lu reads=%llu bytes=%llu native_calls=0 input=0 target_writes=0 payloads=0\n",
        cycles,successes[0],successes[1],successes[2],bindings,(unsigned long)(GetTickCount()-probe_started),
        (unsigned long long)probe_reads,(unsigned long long)probe_bytes);
    SecureZeroMemory(pins.panel,sizeof(*pins.panel));free(pins.panel);return successes[0] && successes[1] && successes[2] && bindings;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--rules-timing-v39"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=RR39_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=RR39_CREATION || *end)return 1;
    target_id=RR39_PID;target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !rr39_modules() || !exact_game_hash())goto done;
    printf("RR39_BEGIN pid=%lu creation=%llu session_pinned=1 loaded_core_base_size_pinned=1 exact_exe=1 max_cycles=8 max_ms=15000 max_reads=3000000 max_bytes=100663296 pdb=0 own_layout=0 native_calls=0 input=0 target_writes=0 payloads=0 foreground_proof=0 controller_ticket_proof=0 pause_proof=0 request_admission_proof=0 historical_cause_proof=0\n",
        (unsigned long)target_id,(unsigned long long)creation);
    BOOL measured=rr39_probe();
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !rr39_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("RR39_POST session=1 loaded_core_base_size=1 exact_exe=1 measured=%u native_calls=0 input=0 target_writes=0\n",measured);
    result=measured?0:2;
done:CloseHandle(target_handle);return result;
}
