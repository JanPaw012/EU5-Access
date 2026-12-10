/* Current Start34/Core7F9E: bounded RPM-only MLS read diagnostics.
 * Calls actual mls_snapshot_sample(read_surface=TRUE), plain and outer-RDS.
 * The foreground/pause wrapper is deliberately not called or bypassed: these
 * results describe its pure dependency reader, not full production admission.
 * No names, group formatter, native calls, input, target writes or PDB. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define MSO_PID 39060u
#define MSO_CREATION UINT64_C(134367664495427022)
#define MSO_MAX_MS 10000u
#define MSO_MAX_READS 2000000u
#define MSO_MAX_BYTES (32u*1024u*1024u)
static HANDLE mso_process;
static uintptr_t mso_base;
static DWORD mso_started;
static uint64_t mso_reads,mso_bytes;
static BOOL mso_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if(++mso_reads>MSO_MAX_READS || bytes>MSO_MAX_BYTES-mso_bytes ||
       GetTickCount()-mso_started>=MSO_MAX_MS)return FALSE;
    mso_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD mso_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(mso_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() mso_process
#define GetCurrentProcessId() MSO_PID
#define GetModuleHandleW(x) ((HMODULE)mso_base)
#define GetModuleFileNameW(m,p,c) mso_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(mso_process,a,b,c)
#define ReadProcessMemory mso_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
typedef struct MsoSplit {
    unsigned stage,view_stage,rules_state;
    uint32_t dirty,active,direction;
    BOOL busy;
} MsoSplit;
typedef struct MsoRange {uintptr_t at;unsigned bytes;} MsoRange;
/* Exact ordered predicates of current mls_snapshot_sample. Diagnostic-only
 * first refusal, without changing the actual production source or result. */
static BOOL mso_split(const MapDocument *expected,const MpCountrySource *source,unsigned index,MsoSplit *d) {
    MapDocument doc={0};MgrView rules={0};MleSelected selected={0};MlsState state={0};MlsBinding binding={0};
    mgr_view_busy=FALSE;mgr_view_stage(MGR_VIEW_INPUT);
#define MSO_GUARD(n,x) do{d->stage=(n);if(!(x))return FALSE;}while(0)
    MSO_GUARD(1u,expected && source && source->loaded && index<MLS_KEY_COUNT);
    MSO_GUARD(2u,mp_snapshot(&doc));
    MSO_GUARD(3u,!memcmp(expected,&doc,sizeof(doc)));
    MSO_GUARD(4u,doc.list_known);MSO_GUARD(5u,doc.list_visible);
    MSO_GUARD(6u,doc.vars.known);MSO_GUARD(7u,doc.vars.selected);
    MSO_GUARD(8u,mps_single_player(&doc));
    d->stage=9u;BOOL view= mgr_view_snapshot(&doc,&rules);
    d->view_stage=(unsigned)InterlockedCompareExchange(&mgr_view_failure_stage,0,0);d->busy=mgr_view_busy;d->rules_state=rules.state;
    if(!view)return FALSE;
    MSO_GUARD(10u,rules.state==MGR_CLOSED);
    MSO_GUARD(11u,mp_country_source_header_current(&doc,source));
    MSO_GUARD(12u,mle_selected(&doc,source,&selected));
    d->stage=13u;BOOL have_state=mls_state((const MpCountrySourceHeader *)source,&state);
    d->dirty=state.dirty;d->active=state.active.key;d->direction=state.direction;if(!have_state)return FALSE;
    MSO_GUARD(14u,!state.dirty);
    MSO_GUARD(15u,mls_binding_sample(&doc,(const MpCountrySourceHeader *)source,index,&binding));
    MSO_GUARD(16u,mls_key_member(&state,&binding));
    uintptr_t focus[2]={binding.button,binding.button};
    MSO_GUARD(17u,mp_read_surface_ready_extra(&doc,MP_LIST,focus));
    d->stage=18u;return TRUE;
#undef MSO_GUARD
}
static void mso_context(uintptr_t context,BOOL *read,unsigned char *updating,uint16_t *frame) {
    *updating=255u;*frame=UINT16_MAX;
    *read=ld_pointer(context) && context<=UINTPTR_MAX-0x4C6u &&
        read_exact(context+0x168u,updating,1) && read_exact(context+0x4C4u,frame,2);
}
static void mso_measure(unsigned round,unsigned key,BOOL scoped,const MpCountrySource *source) {
    MapDocument doc={0};MlsSnapshot out={0};MsoSplit split={0};
    BOOL expected=mp_snapshot(&doc),pre_read=FALSE,post_read=FALSE;unsigned char pre_update=255,post_update=255;uint16_t pre_frame=UINT16_MAX,post_frame=UINT16_MAX;
    if(expected)mso_context(doc.layout.proof.context,&pre_read,&pre_update,&pre_frame);
    uint64_t reads=mso_reads,bytes=mso_bytes;DWORD started=GetTickCount();
    BOOL actual=FALSE,checked=FALSE,split_ok=FALSE,busy=FALSE;unsigned view_stage=0;
    DWORD actual_ms=0,split_ms=0;if(!expected)split.stage=2u;
    RdsDiagnostic diagnostic={0};uintptr_t failure_at=0;unsigned failure_bytes=0;
    MsoRange *ranges=scoped?calloc(RDS_RANGE_LIMIT,sizeof(*ranges)):NULL;unsigned range_count=0;
    RdsScope *scope=scoped?rds_begin():NULL;
    __try {
        if(!expected || (scoped && (!scope || !ranges)))__leave;
        mgr_view_busy=FALSE;mgr_view_stage(MGR_VIEW_INPUT);
        DWORD call_started=GetTickCount();
        actual=mls_snapshot_sample(&doc,source,key,&out,TRUE);
        actual_ms=GetTickCount()-call_started;
        busy=mgr_view_busy;view_stage=(unsigned)InterlockedCompareExchange(&mgr_view_failure_stage,0,0);
        if(!actual){call_started=GetTickCount();split_ok=mso_split(&doc,source,key,&split);split_ms=GetTickCount()-call_started;}
        else {split_ok=TRUE;split.stage=18u;split.rules_state=MGR_CLOSED;split.view_stage=view_stage;
            split.dirty=out.state.dirty;split.active=out.state.active.key;split.direction=out.state.direction;}
    } __finally {
        if(scope) {
            range_count=scope->count;
            if(ranges)for(unsigned i=0;i<range_count;++i){ranges[i].at=scope->range[i].at;ranges[i].bytes=scope->range[i].bytes;}
            checked=rds_finish(scope,actual);diagnostic=rds_last;
            if(ranges && diagnostic.reason==6u && diagnostic.index<range_count){failure_at=ranges[diagnostic.index].at;failure_bytes=ranges[diagnostic.index].bytes;}
        } else checked=!scoped && actual;
    }
    DWORD elapsed=GetTickCount()-started;
    if(expected)mso_context(doc.layout.proof.context,&post_read,&post_update,&post_frame);
    uintptr_t context=doc.layout.proof.context;
    printf("MSO_READ round=%u key=%u scoped=%u expected_snapshot=%u actual_sample=%u accepted=%u split_ok=%u split_stage=%u actual_view_stage=%u actual_busy=%u split_view_stage=%u split_busy=%u rules_state=%u dirty=%u active_key=%u direction=%u actual_ms=%lu split_ms=%lu elapsed_ms=%lu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u failure_at=%llx failure_bytes=%u failure_update168=%u failure_frame4c4=%u final_checks_required=%u foreground_proof=0 pause_proof=0 controller_ticket_proof=0 activation_proof=0 native_calls=0 payloads=0\n",
        round,key,scoped,expected,actual,checked,split_ok,split.stage,view_stage,busy,split.view_stage,split.busy,split.rules_state,
        split.dirty,split.active,split.direction,(unsigned long)actual_ms,(unsigned long)split_ms,(unsigned long)elapsed,(unsigned long long)(mso_reads-reads),(unsigned long long)(mso_bytes-bytes),
        diagnostic.ranges,diagnostic.bytes,diagnostic.reason,diagnostic.index,diagnostic.pass,(unsigned long long)failure_at,failure_bytes,
        failure_at==context+0x168u && failure_bytes==1u,failure_at==context+0x4C4u && failure_bytes==2u,scoped?2u:0u);
    printf("MSO_CONTEXT round=%u key=%u scoped=%u pre_read=%u pre_update=%u pre_frame=%u post_read=%u post_update=%u post_frame=%u diagnostic_only=1 source_countries=%d\n",
        round,key,scoped,pre_read,pre_update,pre_frame,post_read,post_update,post_frame,source->count);
    if(ranges){SecureZeroMemory(ranges,sizeof(*ranges)*RDS_RANGE_LIMIT);free(ranges);}
    SecureZeroMemory(&out,sizeof(out));SecureZeroMemory(&doc,sizeof(doc));
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--sort-read-diagnostics"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=MSO_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=MSO_CREATION || *end)return 1;
    mso_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,MSO_PID);
    if(!mso_process)return 2;mso_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    MpCountrySource *source=NULL;MapDocument *doc=NULL;
    if(!GetProcessTimes(mso_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,MSO_PID);if(modules==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(modules);if(!matched)goto done;mso_base=(uintptr_t)module.modBaseAddr;if(!exact_game_hash())goto done;
    mso_started=GetTickCount();source=calloc(1,sizeof(*source));doc=calloc(1,sizeof(*doc));if(!source || !doc)goto done;
    printf("MSO_BEGIN pid=%u creation=%llu exact_exe=1 max_rounds=3 keys=%u modes=2 max_ms=%u max_reads=%u max_bytes=%u actual_sample_api=1 foreground_wrapper_called=0 filter_catalogue_built=0 groups_requested=0 name_getters=0 native_calls=0 input=0 target_writes=0 payloads=0\n",
        MSO_PID,(unsigned long long)creation,MLS_KEY_COUNT,MSO_MAX_MS,MSO_MAX_READS,MSO_MAX_BYTES);
    BOOL provisional=FALSE,source_ready=FALSE;MpCountryLocaleIdentity locale={0};RdsScope *scope=rds_begin();
    if(scope){__try {provisional=mp_snapshot(doc) && mp_country_source_load(doc,source) && mpc_locale_read(&locale) && mp_country_source_header_current(doc,source) && mpc_locale_current(&locale);}
        __finally {source_ready=rds_finish(scope,provisional);}}
    printf("MSO_SOURCE provisional=%u ready=%u countries=%d ranges=%u bytes=%u reason=%u index=%u pass=%u final_checks_required=2 names=0 geography=0\n",
        provisional,source_ready,source->count,rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(source_ready)for(unsigned round=0;round<3u && GetTickCount()-mso_started<9000u;++round)for(unsigned key=0;key<MLS_KEY_COUNT && GetTickCount()-mso_started<9000u;++key) {
        mso_measure(round,key,FALSE,source);if(GetTickCount()-mso_started>=9000u)break;mso_measure(round,key,TRUE,source);Sleep(25u);
    }
    if(WaitForSingleObject(mso_process,0)!=WAIT_TIMEOUT || !exact_game_hash() ||
       !GetProcessTimes(mso_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("MSO_END source_ready=%u elapsed_ms=%lu reads=%llu bytes=%llu exact_exe_post=1 session_post=1 foreground_proof=0 activation_proof=0 native_calls=0 target_writes=0 payloads=0\n",
        source_ready,(unsigned long)(GetTickCount()-mso_started),(unsigned long long)mso_reads,(unsigned long long)mso_bytes);result=0;
done:
    if(source){SecureZeroMemory(source,sizeof(*source));free(source);}if(doc){SecureZeroMemory(doc,sizeof(*doc));free(doc);}
    CloseHandle(mso_process);return result;
}
