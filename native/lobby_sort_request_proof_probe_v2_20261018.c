/* Start35/CoreEFE6: actual MLS READ vs strict dependency proofs for key0.
 * No request/post/dispatch, focus/modifier emulation, names, getters, native
 * calls, input, target writes or PDB. Full request admission is not measured.
 * Each accepted actual sample has its own RDS final2. A separate coherent
 * metadata sample compares strict/READ surfaces even if strict is FALSE. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define MSR_PID 42536u
#define MSR_CREATION UINT64_C(134368159116270358)
#define MSR_CORE_BASE UINT64_C(140714751950848)
#define MSR_CORE_SIZE 8421376u
#define MSR_MAX_MS 10000u
#define MSR_MAX_READS 2000000u
#define MSR_MAX_BYTES (32u*1024u*1024u)
static HANDLE msr_process;
static uintptr_t msr_base;
static DWORD msr_started;
static uint64_t msr_reads,msr_bytes;
static BOOL msr_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if(++msr_reads>MSR_MAX_READS || bytes>MSR_MAX_BYTES-msr_bytes || GetTickCount()-msr_started>=MSR_MAX_MS)return FALSE;
    msr_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD msr_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;return QueryFullProcessImageNameW(msr_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() msr_process
#define GetCurrentProcessId() MSR_PID
#define GetModuleHandleW(x) ((HMODULE)msr_base)
#define GetModuleFileNameW(m,p,c) msr_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(msr_process,a,b,c)
#define ReadProcessMemory msr_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
static BOOL msr_modules(void) {
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,MSR_PID);
    if(snapshot==INVALID_HANDLE_VALUE)return FALSE;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);unsigned games=0,cores=0;BOOL matched=TRUE;
    if(Module32FirstW(snapshot,&module))do {
        if(!_wcsicmp(module.szModule,L"eu5.exe")) {
            ++games;if(msr_base && msr_base!=(uintptr_t)module.modBaseAddr)matched=FALSE;msr_base=(uintptr_t)module.modBaseAddr;
        }
        if(!_wcsicmp(module.szModule,L"EU5AccessCore.dll")) {
            ++cores;if((uint64_t)(uintptr_t)module.modBaseAddr!=MSR_CORE_BASE || module.modBaseSize!=MSR_CORE_SIZE)matched=FALSE;
        }
    }while(Module32NextW(snapshot,&module));
    CloseHandle(snapshot);return matched && games==1u && cores==1u;
}
static BOOL msr_actual(unsigned round,BOOL read_surface,const MapDocument *expected,const MpCountrySource *source,MlsSnapshot *out) {
    BOOL provisional=FALSE,ready=FALSE,busy=FALSE;unsigned view_stage=0;
    mgr_view_busy=FALSE;mgr_view_stage(MGR_VIEW_INPUT);ZeroMemory(out,sizeof(*out));
    ZeroMemory(&rds_last,sizeof(rds_last));
    DWORD started=GetTickCount();uint64_t reads=msr_reads,bytes=msr_bytes;RdsScope *scope=rds_begin();
    if(scope) {
        __try {provisional=mls_snapshot_sample(expected,source,0u,out,read_surface);busy=mgr_view_busy;
            view_stage=(unsigned)InterlockedCompareExchange(&mgr_view_failure_stage,0,0);}
        __finally {ready=rds_finish(scope,provisional);}
    }
    if(!ready)SecureZeroMemory(out,sizeof(*out));
    /* This probe owns its generation; zero is not a remote DLL ticket. */
    if(ready)out->generation=0;
    printf("MSR_ACTUAL round=%u read_surface=%u key=0 provisional=%u ready=%u view_stage=%u busy=%u elapsed_ms=%lu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u own_generation=%ld final_checks_required=2 foreground_proof=0 pause_proof=0 request_admission_proof=0 activation_proof=0 native_calls=0 payloads=0\n",
        round,read_surface,provisional,ready,view_stage,busy,(unsigned long)(GetTickCount()-started),
        (unsigned long long)(msr_reads-reads),(unsigned long long)(msr_bytes-bytes),rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass,(long)out->generation);
    return ready;
}
static void msr_surfaces(unsigned round,const MpCountrySource *source) {
    MapDocument doc={0};MlsBinding binding={0};BOOL snapshot=FALSE,bound=FALSE,strict=FALSE,read=FALSE,provisional=FALSE,coherent=FALSE;
    ZeroMemory(&rds_last,sizeof(rds_last));
    RdsScope *scope=rds_begin();if(scope) {
        __try {
            snapshot=mp_snapshot(&doc);if(!snapshot || !mp_country_source_header_current(&doc,source))__leave;
            bound=mls_binding_sample(&doc,(const MpCountrySourceHeader *)source,0u,&binding);if(!bound)__leave;
            uintptr_t focus[2]={binding.button,binding.button};
            strict=mls_surface(&doc,binding.button);
            read=mp_read_surface_ready_extra(&doc,MP_LIST,focus);
            provisional=TRUE; /* Coherence of observations, not strict admission. */
        } __finally {coherent=rds_finish(scope,provisional);}
    }
    printf("MSR_SURFACES round=%u key=0 snapshot=%u binding=%u strict_mls_surface=%u read_surface=%u observations_complete=%u coherent=%u ranges=%u bytes=%u reason=%u index=%u pass=%u final_checks_required=2 foreground_proof=0 activation_proof=0 request_admission_proof=0\n",
        round,snapshot,bound,strict,read,provisional,coherent,rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    SecureZeroMemory(&doc,sizeof(doc));SecureZeroMemory(&binding,sizeof(binding));
}
static void msr_compare(unsigned round,const MlsSnapshot *read,const MlsSnapshot *strict,BOOL read_ready,BOOL strict_ready) {
    if(!read_ready || !strict_ready){printf("MSR_COMPARE round=%u comparable=0 read_ready=%u strict_ready=%u request_memcmp_proof=0\n",round,read_ready,strict_ready);return;}
    unsigned first=UINT32_MAX;
    for(unsigned i=0;i<sizeof(*read);++i)if(((const unsigned char *)read)[i]!=((const unsigned char *)strict)[i]){first=i;break;}
    printf("MSR_COMPARE round=%u comparable=1 exact_equal=%u first_difference_offset=%u document_equal=%u source_equal=%u binding_equal=%u state_equal=%u selected_equal=%u index_equal=%u expected_direction_equal=%u generation_equal=%u own_generation=0 request_memcmp_only=1 full_request_proof=0\n",
        round,first==UINT32_MAX,first,!memcmp(&read->document,&strict->document,sizeof(read->document)),
        !memcmp(&read->source,&strict->source,sizeof(read->source)),!memcmp(&read->binding,&strict->binding,sizeof(read->binding)),
        !memcmp(&read->state,&strict->state,sizeof(read->state)),!memcmp(&read->selected,&strict->selected,sizeof(read->selected)),
        read->index==strict->index,read->expected_direction==strict->expected_direction,read->generation==strict->generation);
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--request-proof-v2"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=MSR_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=MSR_CREATION || *end)return 1;
    msr_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,MSR_PID);
    if(!msr_process)return 2;msr_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    MpCountrySource *source=NULL;MapDocument *doc=NULL;MlsSnapshot *sample=NULL;
    if(!GetProcessTimes(msr_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation ||
       !msr_modules() || !exact_game_hash())goto done;
    msr_started=GetTickCount();source=calloc(1,sizeof(*source));doc=calloc(1,sizeof(*doc));sample=calloc(2,sizeof(*sample));
    if(!source || !doc || !sample)goto done;
    printf("MSR_BEGIN pid=%u creation=%llu loaded_core_base=%llu loaded_core_size=%u exact_exe=1 max_rounds=3 key=0 max_ms=%u max_reads=%u max_bytes=%u request_called=0 post_called=0 modifiers_read=0 foreground_emulated=0 names_read=0 getters=0 native_calls=0 input=0 target_writes=0 payloads=0\n",
        MSR_PID,(unsigned long long)creation,(unsigned long long)MSR_CORE_BASE,MSR_CORE_SIZE,MSR_MAX_MS,MSR_MAX_READS,MSR_MAX_BYTES);
    BOOL provisional=FALSE,seed=FALSE;MpCountryLocaleIdentity locale={0};RdsScope *scope=rds_begin();
    if(scope){__try {provisional=mp_snapshot(doc) && mp_country_source_load(doc,source) && mpc_locale_read(&locale) &&
        mp_country_source_header_current(doc,source) && mpc_locale_current(&locale);}
        __finally {seed=rds_finish(scope,provisional);}}
    printf("MSR_SOURCE provisional=%u ready=%u countries=%d ranges=%u bytes=%u reason=%u index=%u pass=%u final_checks_required=2 names=0 geography=0\n",
        provisional,seed,source->count,rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(seed)for(unsigned round=0;round<3u && GetTickCount()-msr_started<9000u;++round) {
        BOOL snapshot=mp_snapshot(doc),read=FALSE,strict=FALSE;
        if(snapshot) {
            read=msr_actual(round,TRUE,doc,source,&sample[0]);
            /* Same expected document as the admitted READ, as in the first
             * request comparison. This never invokes request_mls_action. */
            strict=msr_actual(round,FALSE,read?&sample[0].document:doc,source,&sample[1]);
            msr_compare(round,&sample[0],&sample[1],read,strict);msr_surfaces(round,source);
        } else printf("MSR_ROUND round=%u snapshot=0 request_admission_proof=0\n",round);
        SecureZeroMemory(sample,2u*sizeof(*sample));if(round<2u)Sleep(25u);
    }
    if(WaitForSingleObject(msr_process,0)!=WAIT_TIMEOUT || !msr_modules() || !exact_game_hash() ||
       !GetProcessTimes(msr_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("MSR_END seed=%u elapsed_ms=%lu reads=%llu bytes=%llu session_post=1 loaded_core_post=1 exact_exe_post=1 request_called=0 post_called=0 foreground_proof=0 activation_proof=0 native_calls=0 input=0 target_writes=0 payloads=0\n",
        seed,(unsigned long)(GetTickCount()-msr_started),(unsigned long long)msr_reads,(unsigned long long)msr_bytes);result=0;
done:
    if(source){SecureZeroMemory(source,sizeof(*source));free(source);}if(doc){SecureZeroMemory(doc,sizeof(*doc));free(doc);}
    if(sample){SecureZeroMemory(sample,2u*sizeof(*sample));free(sample);}CloseHandle(msr_process);return result;
}
