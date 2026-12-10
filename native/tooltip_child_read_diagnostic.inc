#ifndef EU5ACCESS_TOOLTIP_CHILD_READ_DIAGNOSTIC
#define EU5ACCESS_TOOLTIP_CHILD_READ_DIAGNOSTIC
/* Separate intent receipt: no provider or transport profile is borrowed.
 * read_us/total_us/final_us are inclusive, not additive. Format/write only
 * on the navigation worker after the own-UI HWND lease has fully drained. */
static unsigned tta_child_read_cost_format(char *line,size_t capacity,const TtaChildReadCost *c,
                                           uint64_t frequency,BOOL queued,TtResult result) {
    if(line && capacity)line[0]=0;
    if(!line || !capacity || !c || !c->intent || !frequency)return 0;
    int n=snprintf(line,capacity,
        "v=1 stage=child_prepare intent=%llu planned_serial=%llu committed=%u samples=%u computed=%u result=%u queued=%u key_age_ms=%lu proofs=%llu unscoped=%llu memo=%llu scopes=%llu max_proofs=%llu read_us=%llu final_us=%llu total_us=%llu clause=%u detail=%u reason=%u native_calls=0\r\n",
        (unsigned long long)c->intent,(unsigned long long)c->queue_serial,(unsigned)c->outcome.committed,
        c->outcome.samples,(unsigned)c->outcome.computed,(unsigned)result,(unsigned)queued,(unsigned long)c->key_age_ms,
        (unsigned long long)c->proofs,(unsigned long long)c->unscoped,(unsigned long long)c->memo,
        (unsigned long long)c->scopes,(unsigned long long)c->max_proofs,
        (unsigned long long)tt_transport_microseconds(c->read_ticks,frequency),
        (unsigned long long)tt_transport_microseconds(c->final_ticks,frequency),
        (unsigned long long)tt_transport_microseconds(c->total_ticks,frequency),
        c->first_clause,c->first_detail,c->first_result);
    if(n<=0 || (size_t)n>=capacity){line[0]=0;return 0;}return (unsigned)n;
}
static void tta_child_read_cost_log(TtAccess *access,TtResult result) {
    static unsigned receipts;LARGE_INTEGER frequency={0};char line[768];WCHAR path[MAX_PATH];DWORD written=0;
    if(!access || !access->exact_verified || !access->child_cost.pending || receipts>=64u ||
       access->child_read_running || thu_busy() || rds_current || GetCurrentThreadId()==access->thread)return;
    access->child_cost.pending=FALSE;
    QueryPerformanceFrequency(&frequency);if(frequency.QuadPart<=0)return;
    BOOL queued=access->child_cost.outcome.committed && access->child_cost.queue_serial &&
        access->issued_active && access->issued.serial==access->child_cost.queue_serial;
    unsigned length=tta_child_read_cost_format(line,sizeof(line),&access->child_cost,
        (uint64_t)frequency.QuadPart,queued,result);
    if(!length)return;
    DWORD size=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH);
    if(!size || size>=MAX_PATH-80u)return;
    int used=swprintf(path+size,MAX_PATH-size,L"\\EU5Access\\tooltip-child-preparation-%lu.txt",
        (unsigned long)GetCurrentProcessId());
    if(used<=0 || used>=(int)(MAX_PATH-size))return;
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return;
    ++receipts;WriteFile(file,line,length,&written,NULL);CloseHandle(file);
}
#endif
