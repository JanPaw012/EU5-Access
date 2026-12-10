/* V3: invoke the actual new read-only surface/helper beside unchanged strict
 * Back/List checks. Reuse only our bounded V1 RPM scaffold, never its main.
 * No caption/model payloads, native calls, input, writes, PDB or GUI actions.
 * This is the compiled candidate reader against installed Core5860's game
 * state, not evidence that the installed DLL already contains that reader. */
#define main mpr_legacy_surface_gate_main
#include "map_surface_gate_probe_20261018.c"
#undef main
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--read-surface-v3"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=MSP_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=MSP_CREATION || *end)return 1;
    msp_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,MSP_PID);
    if(!msp_process)return 2;msp_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(msp_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,MSP_PID);if(modules==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(modules);if(!matched)goto done;msp_base=(uintptr_t)module.modBaseAddr;if(!exact_game_hash())goto done;
    msp_started=GetTickCount();unsigned samples=0,coherent_count=0,read_ready=0;
    printf("MPR_BEGIN pid=%u creation=%llu exact_exe=1 max_samples=2 max_ms=%u max_reads=%u max_bytes=%u candidate_reader=1 installed_core_reader_claim=0 text_payloads=0 private_payloads=0 native_calls=0 target_writes=0 input=0 heap_scan=0 foreground_proof=0 pause_proof=0 activation_proof=0\n",
        MSP_PID,(unsigned long long)creation,MSP_MAX_MS,MSP_MAX_READS,MSP_MAX_BYTES);
    for(unsigned i=0;i<2u && GetTickCount()-msp_started<14000u;++i) {
        MapDocument *doc=calloc(1,sizeof(*doc));if(!doc)goto done;
        DWORD started=GetTickCount();uint64_t reads=msp_reads,bytes=msp_bytes;
        BOOL snapshot=FALSE,helper=FALSE,strict_back=FALSE,strict_list=FALSE,read_back=FALSE,read_list=FALSE;
        MpListPopupStamp *diagnostic=NULL;BOOL split=FALSE;
        RdsScope *scope=rds_begin();BOOL provisional=FALSE,coherent=FALSE;
        if(scope) {
            __try {
                snapshot=mp_snapshot(doc);if(!snapshot || !doc->loaded || doc->count!=MP_ITEM_COUNT)__leave;
                strict_back=mp_surface_ready(doc,MP_BACK);strict_list=mp_surface_ready(doc,MP_LIST);
                helper=mp_list_popup_ready(doc);
                if(!helper) {
                    diagnostic=calloc(1,sizeof(*diagnostic));
                    if(diagnostic)split=mp_lp_sample(doc,diagnostic);
                }
                read_back=mp_read_surface_ready(doc,MP_BACK);read_list=mp_read_surface_ready(doc,MP_LIST);
                provisional=TRUE; /* Complete observations, not action proof. */
            } __finally {coherent=rds_finish(scope,provisional);}
        }
        ++samples;if(coherent)++coherent_count;if(coherent && read_back && read_list)++read_ready;
        printf("MPR_SAMPLE sample=%u snapshot=%u loaded=%u count=%u list_known=%u list_visible=%u new_popup_helper=%u strict_back=%u strict_list=%u read_back=%u read_list=%u provisional=%u coherent=%u elapsed_ms=%lu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2 foreground_proof=0 pause_proof=0 activation_proof=0 native_calls=0 target_writes=0 payloads=0\n",
            i,snapshot,doc->loaded,doc->count,doc->list_known,doc->list_visible,helper,strict_back,strict_list,read_back,read_list,provisional,coherent,
            (unsigned long)(GetTickCount()-started),(unsigned long long)(msp_reads-reads),(unsigned long long)(msp_bytes-bytes),
            rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
        if(diagnostic) {
            unsigned path_count=0,data_count=0,other_visible=0;
            for(unsigned j=0;j<MP_LP_PATH_COUNT;++j){path_count+=!!diagnostic->path[j].address;data_count+=!!diagnostic->data[j].data;}
            for(unsigned j=0;j<diagnostic->special_children.count;++j)
                if(diagnostic->special_children.child[j]!=diagnostic->window && !(diagnostic->special_child_flags[j]&0x18u))++other_visible;
            printf("MPR_REFUSAL sample=%u split=%u source_header=%u special=%u window=%u origin=%u physical_nodes=%u data_nodes=%u country_reference=%u definition=%u cache_equal=%u special_children=%u other_visible=%u text_payloads=0 private_payloads=0\n",
                i,split,!!diagnostic->header.source,!!diagnostic->special,!!diagnostic->window,!!diagnostic->origin,
                path_count,data_count,!!diagnostic->reference.country,!!diagnostic->definition,
                diagnostic->cached && diagnostic->cached==diagnostic->window,diagnostic->special_children.count,other_visible);
            SecureZeroMemory(diagnostic,sizeof(*diagnostic));free(diagnostic);
        }
        SecureZeroMemory(doc,sizeof(*doc));free(doc);if(i==0u)Sleep(100u);
    }
    if(WaitForSingleObject(msp_process,0)!=WAIT_TIMEOUT || !exact_game_hash() ||
       !GetProcessTimes(msp_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("MPR_END samples=%u coherent=%u read_ready=%u elapsed_ms=%lu reads=%llu bytes=%llu exact_exe_post=1 session_post=1 activation_proof=0 native_calls=0 target_writes=0\n",
        samples,coherent_count,read_ready,(unsigned long)(GetTickCount()-msp_started),(unsigned long long)msp_reads,(unsigned long long)msp_bytes);
    result=samples?0:2;
done:CloseHandle(msp_process);return result;
}
