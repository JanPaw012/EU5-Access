#ifndef EU5ACCESS_TOOLTIP_READ_COST
#define EU5ACCESS_TOOLTIP_READ_COST
/* Terminal numeric counters only. A live or different request has no cost
 * receipt. No widget, document, title or user text is inspected here. */
typedef struct TtaReadCost {
    uint64_t serial,full_proofs,memo_hits,final_us;
    uint32_t wait_samples,wait_skipped,wait_result,wait_stage,wait_reader_reason,pre_result,post_result;
    uint32_t registration_polls,registration_skipped;
} TtaReadCost;
static BOOL tta_read_cost_capture(TtAccess *access,TtaReadCost *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!tta_issued_diagnostic_identity(access) || tt_transport_busy())return FALSE;
    uint64_t serial=access->issued.serial;
    if((uint64_t)InterlockedCompareExchange64(&access->read_cost_serial,0,0)!=serial)return FALSE;
    const TnpTxn *p=access->issued_provider;
    if(!p || p->serial!=serial || (p->phase!=TNP_DONE && p->phase!=TNP_QUARANTINE))return FALSE;
    LARGE_INTEGER frequency={0};QueryPerformanceFrequency(&frequency);
    if(frequency.QuadPart<=0)return FALSE;
    out->serial=serial;
    out->full_proofs=(uint64_t)InterlockedCompareExchange64(&access->read_full_proofs,0,0);
    out->memo_hits=(uint64_t)InterlockedCompareExchange64(&access->read_memo_hits,0,0);
    out->final_us=tt_transport_microseconds((uint64_t)InterlockedCompareExchange64(&access->read_final_ticks,0,0),(uint64_t)frequency.QuadPart);
    out->wait_samples=p->wait_samples;out->wait_skipped=p->wait_skipped;out->wait_result=p->wait_result;
    out->wait_stage=p->wait_stage;out->wait_reader_reason=p->wait_reader_reason;
    out->pre_result=p->failure_callback_result[0];out->post_result=p->failure_callback_result[1];
    out->registration_polls=p->registration_polls;out->registration_skipped=p->registration_skipped;return TRUE;
}
static unsigned tta_read_cost_format(char *line,size_t capacity,const TtaReadCost *c) {
    if(line && capacity)line[0]=0;
    if(!line || !capacity || !c || !c->serial)return 0;
    int used=snprintf(line,capacity,"stage=read_cost serial=%llu valid=1 full_proofs=%llu memo_hits=%llu final_us=%llu wait_samples=%u wait_skipped=%u wait_result=%u wait_stage=%u wait_reader_reason=%u pre_result=%u post_result=%u registration_schema=1 registration_polls=%u registration_skipped=%u\r\n",
        (unsigned long long)c->serial,(unsigned long long)c->full_proofs,(unsigned long long)c->memo_hits,
        (unsigned long long)c->final_us,c->wait_samples,c->wait_skipped,c->wait_result,c->wait_stage,
        c->wait_reader_reason,c->pre_result,c->post_result,c->registration_polls,c->registration_skipped);
    if(used<=0 || (size_t)used>=capacity){line[0]=0;return 0;}return (unsigned)used;
}
static void tta_read_cost_log(TtAccess *access) {
    static unsigned records;TtaReadCost cost={0};char line[512];WCHAR path[MAX_PATH];DWORD written=0;
    if(!access->exact_verified || records>=64u || access->read_cost_logged || !tta_read_cost_capture(access,&cost))return;
    unsigned length=tta_read_cost_format(line,sizeof(line),&cost);if(!length)return;
    tta_trace_log(access,access->issued_provider);
    DWORD size=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH);
    if(!size || size>=MAX_PATH-64u)return;
    int used=swprintf(path+size,MAX_PATH-size,L"\\EU5Access\\tooltip-read-cost-%lu.txt",(unsigned long)GetCurrentProcessId());
    if(used<=0 || used>=(int)(MAX_PATH-size))return;
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return;
    access->read_cost_logged=TRUE;++records;WriteFile(file,line,length,&written,NULL);CloseHandle(file);
}
#endif
