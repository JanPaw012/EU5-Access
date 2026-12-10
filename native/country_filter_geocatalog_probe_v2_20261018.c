/* Pure geography-catalog analogue on Start34/Core7F9E. Every step first
 * admits the actual MLS dependency sample through the new READ finalizer.
 * Only its BUSY result waits10ms; the cursor/deadline never advance/renew.
 * Actual filter chunks/groups, own heaps and independent final2 scopes.
 * No UI/environment bypass: mpfilter_begin/prepare/environment are not
 * called. No labels, names, getters, native calls, input, target writes/PDB. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define MFG_PID 39060u
#define MFG_CREATION UINT64_C(134367664495427022)
#define MFG_MAX_MS 15000u
#define MFG_MAX_READS 4000000u
#define MFG_MAX_BYTES (96u*1024u*1024u)
#define MFG_MAX_STEPS 1000u
static HANDLE mfg_process;
static uintptr_t mfg_base;
static DWORD mfg_started;
static uint64_t mfg_reads,mfg_bytes;
static BOOL mfg_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if(++mfg_reads>MFG_MAX_READS || bytes>MFG_MAX_BYTES-mfg_bytes ||
       GetTickCount()-mfg_started>=MFG_MAX_MS)return FALSE;
    mfg_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD mfg_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(mfg_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() mfg_process
#define GetCurrentProcessId() MFG_PID
#define GetModuleHandleW(x) ((HMODULE)mfg_base)
#define GetModuleFileNameW(m,p,c) mfg_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(mfg_process,a,b,c)
#define ReadProcessMemory mfg_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include "map_country_filter.inc"
enum {MFG_SEED=0,MFG_GEOGRAPHY,MFG_GROUPS,MFG_VERIFY,MFG_FINAL,MFG_COMPLETE};
static BOOL mfg_live(DWORD deadline) {return (LONG)(GetTickCount()-deadline)<0;}
static unsigned mfg_mls(const MpCountrySource *source,MapDocument *doc) {
    MlsSnapshot out={0};BOOL provisional=FALSE;unsigned state=MLS_READ_UNCONFIRMED;
    mgr_view_busy=FALSE;mgr_view_stage(MGR_VIEW_INPUT);mls_read_failure=MLS_READ_UNCONFIRMED;
    ZeroMemory(&rds_last,sizeof(rds_last));
    if(!mp_snapshot(doc))return state;
    RdsScope *scope=rds_begin();if(!scope)return state;
    __try {provisional=mls_snapshot_sample(doc,source,0u,&out,TRUE);}
    __finally {state=mls_read_scope_finish(scope,provisional,doc->layout.proof.context,mgr_view_busy);}
    SecureZeroMemory(&out,sizeof(out));return state;
}
static BOOL mfg_current(const MpCountryFilter *f,const MapDocument *doc) {
    return mp_country_source_header_current(doc,f->source) && mpc_locale_current(&f->locale);
}
static BOOL mfg_chunk(MpCountryFilter *f,const MapDocument *doc,unsigned phase,unsigned cursor,unsigned count) {
    MpCountryGeography temporary[MPC_BATCH_LIMIT]={0};BOOL provisional=FALSE,valid=FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    __try {provisional=mpfilter_chunk_plain(f,doc,f->source,phase==MFG_VERIFY?f->geography:NULL,cursor,count,temporary);}
    __finally {valid=rds_finish(scope,provisional);}
    if(valid && phase==MFG_GEOGRAPHY)memcpy(f->geography+cursor,temporary,sizeof(*temporary)*count);
    SecureZeroMemory(temporary,sizeof(temporary));return valid;
}
static BOOL mfg_groups(MpCountryFilter *f,const MapDocument *doc) {
    BOOL provisional=FALSE,valid=FALSE;RdsScope *scope=rds_begin();if(!scope)return FALSE;
    __try {provisional=mfg_current(f,doc) && mpfilter_groups(f) && mfg_current(f,doc);}
    __finally {valid=rds_finish(scope,provisional);}
    return valid;
}
static BOOL mfg_final(const MpCountryFilter *f,const MapDocument *doc) {
    BOOL provisional=FALSE,valid=FALSE;RdsScope *scope=rds_begin();if(!scope)return FALSE;
    __try {provisional=mfg_current(f,doc);} __finally {valid=rds_finish(scope,provisional);}
    return valid;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--geocatalog-v2"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=MFG_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=MFG_CREATION || *end)return 1;
    mfg_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,MFG_PID);
    if(!mfg_process)return 2;mfg_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    MpCountryFilter f={0};MapDocument *doc=NULL;
    if(!GetProcessTimes(mfg_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,MFG_PID);if(modules==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(modules);if(!matched)goto done;mfg_base=(uintptr_t)module.modBaseAddr;if(!exact_game_hash())goto done;
    mfg_started=GetTickCount();const DWORD deadline=mfg_started+MFG_MAX_MS;
    f.source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f.source));
    f.geography=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f.geography)*MP_COUNTRY_LIMIT);
    f.group=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f.group)*MPFILTER_GROUP_LIMIT);
    doc=calloc(1,sizeof(*doc));if(!f.source || !f.geography || !f.group || !doc)goto done;
    printf("MFG_BEGIN pid=%u creation=%llu exact_exe=1 max_ms=%u max_steps=%u max_reads=%u max_bytes=%u chunk_limit=%u mls_key=0 source_seed_expected=1714 pure_model_analogue=1 foreground_proof=0 pause_proof=0 controller_ticket_proof=0 activation_proof=0 groups_requested=0 labels_requested=0 name_getters=0 native_calls=0 input=0 target_writes=0 payloads=0\n",
        MFG_PID,(unsigned long long)creation,MFG_MAX_MS,MFG_MAX_STEPS,MFG_MAX_READS,MFG_MAX_BYTES,MPC_BATCH_LIMIT);
    BOOL provisional=FALSE,seed=FALSE;RdsScope *scope=rds_begin();
    if(scope){__try {provisional=mp_snapshot(doc) && mp_country_source_load(doc,f.source) && f.source->count==1714 &&
        mpc_locale_read(&f.locale) && mfg_current(&f,doc);}
        __finally {seed=rds_finish(scope,provisional);}}
    printf("MFG_SEED provisional=%u ready=%u countries=%d elapsed_ms=%lu ranges=%u bytes=%u reason=%u index=%u pass=%u final_checks_required=2\n",
        provisional,seed,f.source->count,(unsigned long)(GetTickCount()-mfg_started),rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    unsigned phase=seed?MFG_GEOGRAPHY:MFG_SEED,cursor=0,steps=0,busy=0,chunks=0,verified=0;BOOL failed=!seed,complete=FALSE;
    while(!failed && phase!=MFG_COMPLETE && steps<MFG_MAX_STEPS && mfg_live(deadline)) {
        ++steps;DWORD started=GetTickCount();uint64_t reads=mfg_reads,bytes=mfg_bytes;
        unsigned state=mfg_mls(f.source,doc);RdsDiagnostic mls_diag=rds_last;
        BOOL view_busy=mgr_view_busy;unsigned view_stage=(unsigned)InterlockedCompareExchange(&mgr_view_failure_stage,0,0);
        if(!mfg_live(deadline))break;
        if(state==MLS_READ_BUSY) {
            ++busy;printf("MFG_MLS step=%u phase=%u cursor=%u state=%u view_stage=%u view_busy=%u ranges=%u reason=%u index=%u pass=%u progress=0 wait_ms=10\n",
                steps,phase,cursor,state,view_stage,view_busy,mls_diag.ranges,mls_diag.reason,mls_diag.index,mls_diag.pass);
            if(mfg_live(deadline))Sleep(10u);continue;
        }
        if(state!=MLS_READ_READY) {
            failed=TRUE;printf("MFG_MLS step=%u phase=%u cursor=%u state=%u view_stage=%u view_busy=%u ranges=%u reason=%u index=%u pass=%u progress=0 stopped=1\n",
                steps,phase,cursor,state,view_stage,view_busy,mls_diag.ranges,mls_diag.reason,mls_diag.index,mls_diag.pass);break;
        }
        unsigned count=phase==MFG_GEOGRAPHY || phase==MFG_VERIFY?(unsigned)f.source->count-cursor:0u;
        if(count>MPC_BATCH_LIMIT)count=MPC_BATCH_LIMIT;
        BOOL valid=phase==MFG_GROUPS?mfg_groups(&f,doc):phase==MFG_FINAL?mfg_final(&f,doc):mfg_chunk(&f,doc,phase,cursor,count);
        RdsDiagnostic geo_diag=rds_last;
        if(!mfg_live(deadline))valid=FALSE;
        printf("MFG_STEP step=%u phase=%u cursor=%u count=%u mls_state=%u mls_reason=%u valid=%u elapsed_ms=%lu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2\n",
            steps,phase,cursor,count,state,mls_diag.reason,valid,(unsigned long)(GetTickCount()-started),
            (unsigned long long)(mfg_reads-reads),(unsigned long long)(mfg_bytes-bytes),geo_diag.ranges,geo_diag.bytes,geo_diag.reason,geo_diag.index,geo_diag.pass);
        if(!valid){failed=TRUE;break;}
        if(phase==MFG_GROUPS) {
            unsigned continents=0,subcontinents=0,unknown=0;
            for(unsigned i=0;i<f.group_count;++i){continents+=f.group[i].kind==MPFILTER_CONTINENT;subcontinents+=f.group[i].kind==MPFILTER_SUBCONTINENT;unknown+=f.group[i].kind==MPFILTER_UNKNOWN;}
            printf("MFG_GROUPS count=%u continents=%u subcontinents=%u unknown=%u representatives=%u all_countries=%u labels_ready=0 names_read=0\n",
                f.group_count,continents,subcontinents,unknown,f.representative_count,f.group[0].country_count);
            phase=MFG_VERIFY;cursor=0;
        } else if(phase==MFG_FINAL) {phase=MFG_COMPLETE;complete=TRUE;}
        else {
            if(phase==MFG_GEOGRAPHY)++chunks;else verified+=count;
            cursor+=count;if(cursor==(unsigned)f.source->count){phase=phase==MFG_GEOGRAPHY?MFG_GROUPS:MFG_FINAL;cursor=0;}
        }
    }
    if(WaitForSingleObject(mfg_process,0)!=WAIT_TIMEOUT || !exact_game_hash() ||
       !GetProcessTimes(mfg_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("MFG_END seed=%u complete=%u failed=%u phase=%u cursor=%u steps=%u busy_waits=%u geography_chunks=%u verified=%u groups=%u deadline_expired=%u elapsed_ms=%lu reads=%llu bytes=%llu session_post=1 exact_exe_post=1 pure_model_analogue=1 foreground_proof=0 activation_proof=0 groups_requested=0 labels_requested=0 name_getters=0 native_calls=0 target_writes=0 payloads=0\n",
        seed,complete,failed,phase,cursor,steps,busy,chunks,verified,f.group_count,!mfg_live(deadline),(unsigned long)(GetTickCount()-mfg_started),
        (unsigned long long)mfg_reads,(unsigned long long)mfg_bytes);result=0;
done:mpfilter_clear(&f);if(doc){SecureZeroMemory(doc,sizeof(*doc));free(doc);}CloseHandle(mfg_process);return result;
}
