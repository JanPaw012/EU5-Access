/* Bounded read-only preparation timing. Baseline is the current pure
 * mpcf_open path; the second measurement explicitly supplies an outer RDS
 * owner. The output flag identifies the compiled production wrapper; the
 * historical report with flag0 predates the scoped-worker implementation.
 * Neither path requests names, invokes a native getter or reads TEXT/editor
 * captions. It never opens the game list or changes a target model.
 */
#define main country_flat_open_legacy_probe_main
#include "tooltip_map_source_probe.c"
#undef main

enum {CFT_MAP=1,CFT_OPEN,CFT_EMPTY_NAMES,CFT_COMPLETE};
static BOOL cft_measure(unsigned sample,BOOL scoped,LARGE_INTEGER frequency) {
    MapDocument *map=calloc(1,sizeof(*map));MpCountryFlat flat={0};
    if(!map)return FALSE;
    LARGE_INTEGER start,opened,end;uint64_t reads=probe_reads,bytes=probe_bytes;
    unsigned stage=CFT_MAP,count=0;BOOL provisional=FALSE,ready=FALSE,names_empty=TRUE;
    BOOL measured_scope=scoped || MPCF_OPEN_WORKER_SCOPED;
    RdsScope *scope=NULL;
    QueryPerformanceCounter(&start);opened=start;
    if(scoped)scope=rds_begin();
    __try {
        if(scoped && !scope)__leave;
#ifdef EU5ACCESS_COUNTRY_FLAT_TIMING_SPLIT_MAP
        stage=101u;if(!mp_snapshot(map))__leave;
        stage=102u;if(!map->loaded)__leave;
        stage=103u;if(!map->list_known)__leave;
        stage=104u;if(!map->list_visible)__leave;
        stage=105u;if(!map->vars.known)__leave;
        stage=106u;if(!map->vars.selected)__leave;
#else
        if(!mp_snapshot(map) || !map->loaded || !map->list_known || !map->list_visible ||
           !map->vars.known || !map->vars.selected)__leave;
#endif
        stage=CFT_OPEN;QueryPerformanceCounter(&opened);
        if(!mpcf_open(&flat,map))__leave;
        stage=CFT_EMPTY_NAMES;count=flat.count;
        for(unsigned i=0;i<count;++i)
            if(flat.name[i].ready || flat.name[i].text[0]){names_empty=FALSE;__leave;}
        stage=CFT_COMPLETE;provisional=TRUE;
    } __finally {
        ready=scope?rds_finish(scope,provisional):(!scoped && provisional);
    }
    QueryPerformanceCounter(&end);
    printf("COUNTRY_FLAT_OPEN_TIMING sample=%u scoped_analogy=%u production_worker_scoped=%u ready=%u provisional=%u stage=%u countries=%u names_empty=%u total_us=%llu snapshot_us=%llu open_and_finish_us=%llu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=%u native_calls=0 name_getters=0 geography_reads=0 input=0 target_writes=0 payloads=0 foreground_proof=0 pause_proof=0 controller_ticket_proof=0\n",
        sample,scoped,MPCF_OPEN_WORKER_SCOPED,ready,provisional,stage,ready?count:0u,names_empty,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)((opened.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)((end.QuadPart-opened.QuadPart)*1000000/frequency.QuadPart),
        (unsigned long long)(probe_reads-reads),(unsigned long long)(probe_bytes-bytes),
        measured_scope?rds_last.ranges:0u,measured_scope?rds_last.bytes:0u,measured_scope?rds_last.reason:0u,
        measured_scope?rds_last.index:0u,measured_scope?rds_last.pass:0u,measured_scope?2u:0u);
    mpcf_clear(&flat);SecureZeroMemory(map,sizeof(*map));free(map);return ready;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--flat-open-timing"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);
    if(!pid || pid>MAXDWORD || *end)return 1;target_id=(DWORD)pid;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(!creation || *end)return 1;
    target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;
    FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,target_id);
    if(snapshot==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(snapshot,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(snapshot);if(!matched)goto done;target_base=(uintptr_t)module.modBaseAddr;
    if(!exact_game_hash())goto done;
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0)goto done;
    printf("COUNTRY_FLAT_OPEN_SCOPE pid=%lu creation=%llu exact_exe=1 max_pairs=4 max_ms=15000 max_reads=3000000 names_requested=0 native_calls=0 geography_reads=0 input=0 target_writes=0 payloads=0 fresh_tree_benchmark=0\n",
        (unsigned long)target_id,(unsigned long long)creation);
    unsigned baseline=0,scoped=0,pairs=0;
    for(unsigned i=0;i<4u && GetTickCount()-probe_started<14000u;++i) {
        if(cft_measure(i,FALSE,frequency))++baseline;
        if(GetTickCount()-probe_started>=14000u)break;
        if(cft_measure(i,TRUE,frequency))++scoped;
        ++pairs;if(i<3u)Sleep(25u);
    }
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT)goto done;
    printf("COUNTRY_FLAT_OPEN_END pairs=%u baseline_ready=%u scoped_analogy_ready=%u reads=%llu bytes=%llu elapsed_ms=%lu native_calls=0 name_getters=0 payloads=0\n",
        pairs,baseline,scoped,(unsigned long long)probe_reads,(unsigned long long)probe_bytes,
        (unsigned long)(GetTickCount()-probe_started));
    result=baseline && scoped?0:2;
done:CloseHandle(target_handle);return result;
}
