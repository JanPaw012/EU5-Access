/* D0C4 bounded RPM-only Rules diagnostic. No own PDB/symbol reads, calls into
 * EU5, input, target writes or payload output. This extends the historical
 * --rules-timing mode with all pure pair dependencies of state/item/panel.
 * Helper-local job pins replace only controller ticket/foreground ownership;
 * they do not certify either property and are never sent to the game. */
#define main rules_read_timing_legacy_main
#include "tooltip_map_source_probe.c"
#undef main

enum {RRT_STATE,RRT_ITEM,RRT_PANEL};
typedef struct RrtPins {MrcRoot root;MrcItem item;MrcPanel *panel;} RrtPins;

/* Same live source/member/surface reads as production mre_live. The caller's
 * fresh helper-local job is not the installed DLL's serial or input state.
 * In particular no value here claims current focus or unpaused navigation. */
static BOOL rrt_live(MapDocument *map,MrcRoot *root) {
    MpButtonBinding back={0};
    return mgr_job.serial && mp_snapshot(map) && mrc_root_sample(map,root) &&
        mgr_job_identity(map,&root->view) && mgr_button_binding_sample(map,TRUE,&back) &&
        mre_surface(map,&root->view,back.button);
}
static BOOL rrt_pin_pair(RrtPins *pins) {
    MapDocument map={0},after_map={0};MrcRoot root={0},after_root={0};
    MgrJob job={0};MrcItem again={0};BOOL found=FALSE;
    if(!pins || !pins->panel || !mp_snapshot(&map) || !mrc_root_sample(&map,&root) ||
       !mgr_selection(&map,&job.selection,&job.country))return FALSE;
    /* Choose the first actual visible model row, never a guessed name/index. */
    for(unsigned i=0;i<(unsigned)root.model.count;++i) {
        MgrNode row={0};
        if(!mrc_child(&root.list,i,0x6315CE8u,1u,FALSE,&row))return FALSE;
        unsigned hidden=row.flags&0x18u;
        if(hidden==0x18u)continue;if(hidden)return FALSE;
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
static BOOL rrt_pin(RrtPins *pins) {
    RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL valid=FALSE,checked=FALSE;
    mgr_view_busy=FALSE;
    __try {valid=rrt_pin_pair(pins);}
    __finally {checked=mrr_finish(scope,valid,valid?pins->root.view.context:0u);}
    if(!checked){SecureZeroMemory(&mgr_job,sizeof(mgr_job));SecureZeroMemory(&pins->root,sizeof(pins->root));
        SecureZeroMemory(&pins->item,sizeof(pins->item));SecureZeroMemory(pins->panel,sizeof(*pins->panel));}
    return checked;
}
/* These are the unmodified pure dependency sequences of mgr_state_read_sample,
 * mre_item_read_pair and mre_panel_read_pair. Only process-local input ownership
 * tests are intentionally omitted and reported as unproved. Native actor and
 * controller-ticket code is not called. Each result requires scope final2. */
static BOOL rrt_pair(unsigned kind,const RrtPins *pins,MrcItem *item,MrcPanel *panel,unsigned *state) {
    MapDocument map={0},after_map={0};MrcRoot root={0},after_root={0};
    if(kind==RRT_STATE) {
        MgrView view={0};MpButtonBinding binding={0};
        if(!mp_snapshot(&map) || !mgr_view_snapshot(&map,&view) || !mgr_job_identity(&map,&view) ||
           !mgr_button_binding_sample(&map,view.state==MGR_OPEN,&binding) ||
           !mgr_action_surface(&map,&view,binding.button,FALSE))return FALSE;
        *state=view.state;return view.state==MGR_OPEN;
    }
    if(!rrt_live(&map,&root) || !mre_root_current(&pins->root,&root))return FALSE;
    if(kind==RRT_ITEM) {
        if(!mrc_item_current(&root,&pins->item,item))return FALSE;
    } else if(kind==RRT_PANEL) {
        if(!mrc_panel_snapshot(&root,panel) || !mrc_panel_identity(pins->panel,panel))return FALSE;
    } else return FALSE;
    return rrt_live(&after_map,&after_root) && !memcmp(&map,&after_map,sizeof(map)) &&
        mre_root_current(&root,&after_root);
}
static BOOL rrt_measure(unsigned sample,unsigned kind,const RrtPins *pins,LARGE_INTEGER frequency) {
    static const char *const names[]={"state","item","panel"};
    MrcItem *item=calloc(1,sizeof(*item));MrcPanel *panel=calloc(1,sizeof(*panel));
    if(!item || !panel){free(item);free(panel);return FALSE;}
    LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;
    unsigned state=0u;BOOL valid=FALSE,checked=FALSE;mgr_view_busy=FALSE;
    QueryPerformanceCounter(&start);RdsScope *scope=rds_begin();
    if(scope) {
        __try {valid=rrt_pair(kind,pins,item,panel,&state);}
        __finally {checked=mrr_finish(scope,valid,pins->root.view.context);}
    }
    QueryPerformanceCounter(&end);
    printf("RULES_FULL_READ_TIMING sample=%u kind=%s ready=%u provisional=%u state=%u busy=%u elapsed_us=%llu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u content_stage=%u view_stage=%ld panel_stage=%u item_index=%u panel_count=%u presets=%d final_checks_required=2 native_calls=0 foreground_proof=0 controller_ticket_proof=0 pause_proof=0 private_payloads=0\n",
        sample,names[kind],checked,valid,state,mgr_view_busy,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),
        scope?rds_last.ranges:0u,scope?rds_last.bytes:0u,scope?rds_last.reason:0u,
        scope?rds_last.index:0u,scope?rds_last.pass:0u,mrc_failure_stage,(long)mgr_view_failure_stage,
        mrc_panel_stage,pins->item.index,checked && kind==RRT_PANEL?panel->count:0u,
        checked && kind==RRT_PANEL?panel->presets.count:0);
    SecureZeroMemory(item,sizeof(*item));free(item);SecureZeroMemory(panel,sizeof(*panel));free(panel);return checked;
}
static BOOL rrt_probe(void) {
    RrtPins pins={0};pins.panel=calloc(1,sizeof(*pins.panel));
    LARGE_INTEGER frequency;if(!pins.panel || !QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0){free(pins.panel);return FALSE;}
    unsigned successes[3]={0},cycles=0u;
    for(unsigned sample=0;sample<8u && GetTickCount()-probe_started<14000u;++sample) {
        LARGE_INTEGER start,end;uint64_t reads=probe_reads,bytes=probe_bytes;
        QueryPerformanceCounter(&start);BOOL pinned=rrt_pin(&pins);QueryPerformanceCounter(&end);++cycles;
        printf("RULES_FULL_READ_PIN sample=%u ready=%u busy=%u elapsed_us=%llu reads=%llu bytes=%llu ranges=%u reason=%u index=%u pass=%u final_checks_required=2 helper_local_job=1 foreground_proof=0 controller_ticket_proof=0 private_payloads=0\n",
            sample,pinned,mgr_view_busy,(unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
            (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),
            rds_last.ranges,rds_last.reason,rds_last.index,rds_last.pass);
        if(pinned)for(unsigned kind=RRT_STATE;kind<=RRT_PANEL;++kind)
            if(rrt_measure(sample,kind,&pins,frequency))++successes[kind];
        SecureZeroMemory(&mgr_job,sizeof(mgr_job));SecureZeroMemory(&pins.root,sizeof(pins.root));
        SecureZeroMemory(&pins.item,sizeof(pins.item));SecureZeroMemory(pins.panel,sizeof(*pins.panel));
        /* No scope or borrowed sample crosses this interval. These are fresh
         * diagnostic reads, never automatic retries of a user/game action. */
        if(sample<7u)Sleep(25u);
    }
    printf("RULES_FULL_READ_END samples=%u state_ready=%u item_ready=%u panel_ready=%u game_calls=0 input=0 target_writes=0 payloads=0\n",cycles,successes[RRT_STATE],successes[RRT_ITEM],successes[RRT_PANEL]);
    SecureZeroMemory(pins.panel,sizeof(*pins.panel));free(pins.panel);return successes[0] && successes[1] && successes[2];
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--rules-timing"))return 1;
    char *end=NULL;target_id=(DWORD)strtoul(argv[1],&end,10);if(!target_id || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(!creation || *end)return 1;
    target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();
    int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,target_id);
    if(snapshot==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(snapshot,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(snapshot);if(!matched)goto done;target_base=(uintptr_t)module.modBaseAddr;
    if(!exact_game_hash())goto done;
    printf("RULES_FULL_READ_SCOPE pid=%lu creation=%llu exact_exe=1 max_samples=8 max_ms=15000 max_reads=3000000 game_calls=0 input=0 target_writes=0 private_payloads=0 foreground_proof=0 controller_ticket_proof=0 pause_proof=0\n",(unsigned long)target_id,(unsigned long long)creation);
    result=rrt_probe()?0:2;
done:CloseHandle(target_handle);return result;
}
