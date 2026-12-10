/* One bounded read following the actual AD9C RulesClose/Mode refusal token29.
 * Reuse only our exact-session RPM scaffold. Its old main is never called.
 * No text, callback payload, input, native call, installation or target write. */
#define main cfp52_unused_preset_main
#include "rules_preset_context_gates52_probe_20261020.c"
#undef main
#include "../tools/confirmation_popup_owner_metadata_20261020.inc"
#define CFP52_CONTEXT UINT64_C(0x396B7D1A100)
#define CFP52_ROOT UINT64_C(0x395DCA65700)
#define CFP52_REQUEST_BUTTON UINT64_C(0x397F798CC00)
static BOOL cfp52_measure(unsigned round) {
    Cpo20Metadata *p=calloc(2u,sizeof(*p));BOOL sample=FALSE,checked=FALSE;
    unsigned segment=0;uintptr_t root=0,manager=0,manager_vt=0,button_vt=0,context=0;
    if(!p)return FALSE;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    __try {
        segment=1u;
        if(!read_exact(CFP52_CONTEXT+0xD8u,&root,8) || root!=CFP52_ROOT ||
           !read_exact(CFP52_REQUEST_BUTTON,&button_vt,8) || button_vt!=target_base+BUTTON_VTABLE_RVA ||
           !read_exact(CFP52_REQUEST_BUTTON+0xE0u,&context,8) || context!=CFP52_CONTEXT ||
           !read_exact(CFP52_REQUEST_BUTTON+0xA00u,&manager,8) || !ld_pointer(manager) ||
           !read_exact(manager,&manager_vt,8) ||
           manager_vt!=target_base+0x62FA988u)__leave;
        segment=2u;if(!cpo20_sample(CFP52_CONTEXT,manager,&p[0]))__leave;
        segment=3u;if(!cpo20_sample(CFP52_CONTEXT,manager,&p[1]))__leave;
        segment=4u;if(memcmp(&p[0],&p[1],sizeof(*p)))__leave;
        sample=TRUE;
    } __finally {checked=mrr_finish(scope,sample,CFP52_CONTEXT);}
done:
    printf("CFP52_SAMPLE round=%u complete=%u coherent=%u final2=%u segment=%u stage=%u index=%u reason=%u pass=%u ranges=%u bytes=%u request_token=29 activation_proof=0\n",
        round,sample,checked,checked,segment,p[0].stage,p[0].index,rds_last.reason,rds_last.pass,rds_last.ranges,rds_last.bytes);
    if(checked)cpo20_print(round,&p[0]);
    SecureZeroMemory(p,2u*sizeof(*p));free(p);return checked;
}
int main(int argc,char **argv) {
    if(argc!=2 || strcmp(argv[1],"--confirmation-owner-session52-token29-v2"))return 1;
    target_id=MRK20_PID;
    target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;
    probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=MRK20_CREATION || !mrk20_modules() || !exact_game_hash())goto done;
    printf("CFP52_BEGIN session_pinned=1 installed_core=AD9C request_token=29 actual_mode_refusal=1 max_cycles=4 max_ms=15000 max_reads=3000000 max_bytes=100663296 own_core_reads=0 names=0 text=0 callback_payload=0 native_calls=0 input=0 target_writes=0\n");
    unsigned complete=0;
    for(unsigned cycle=0;cycle<4u && GetTickCount()-probe_started<14000u;++cycle) {
        mrk20_reset();if(cfp52_measure(cycle)){complete=1;break;}
        if(probe_budget_refused || probe_own_core_refused)break;
        if(cycle<3u)Sleep(25u);
    }
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !mrk20_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=MRK20_CREATION)goto done;
    printf("CFP52_END coherent=%u elapsed_ms=%lu reads=%llu bytes=%llu budget_refused=%u own_core_read_refused=%u session_post=1 exact_exe_post=1 loaded_core_post=1 native_calls=0 input=0 target_writes=0\n",
        complete,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,
        (unsigned long long)probe_bytes,probe_budget_refused,probe_own_core_refused);
    result=complete && !probe_budget_refused && !probe_own_core_refused?0:3;
done:CloseHandle(target_handle);return result;
}
