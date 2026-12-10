#ifndef EU5ACCESS_TOOLTIP_KEY_READ_DIAGNOSTIC
#define EU5ACCESS_TOOLTIP_KEY_READ_DIAGNOSTIC
/* A key owns this receipt before queuing HWND work. No provider serial/profile
 * is borrowed. Inclusive timings are not additive. Only the worker formats or
 * writes after callback0, including a rejected or late operation. No text. */
static unsigned tta_key_read_cost_format(char *line,size_t capacity,const TtAccess *a,
                                         uint64_t frequency,TtResult result) {
    if(line && capacity)line[0]=0;
    if(!line || !capacity || !a || !frequency || !a->key_cost.intent)return 0;
    const TtaChildReadCost *c=&a->key_cost;const TtStack *stack=a->ui.stack;
    unsigned depth=stack?stack->depth:0u;const TtFrame *frame=depth && depth<=TT_STACK_LIMIT?&stack->frames[depth-1u]:NULL;
    int n=snprintf(line,capacity,
        "v=1 stage=panel_key intent=%llu action=%u committed=%u samples=%u computed=%u result=%u job_state=%u abandoned=%u invalidated=%u depth_before=%u depth_after=%u area_before=%u area_after=%u content_before=%u content_after=%u link_before=%u link_after=%u proofs=%llu unscoped=%llu memo=%llu scopes=%llu max_proofs=%llu read_us=%llu final_us=%llu total_us=%llu job_wait_ms=%u clause=%u detail=%u reason=%u native_calls=0\r\n",
        (unsigned long long)c->intent,(unsigned)a->ui_job_action,(unsigned)c->outcome.committed,
        c->outcome.samples,(unsigned)c->outcome.computed,(unsigned)result,(unsigned)a->ui_job_transport,
        (unsigned)a->ui_job_abandoned,(unsigned)a->ui_job_invalidate,a->ui_job_previous_depth,depth,
        (unsigned)a->ui_job_previous_area,frame?(unsigned)frame->area:0u,
        a->ui_job_previous_selection[0],frame?frame->selection[0]:0u,
        a->ui_job_previous_selection[1],frame?frame->selection[1]:0u,
        (unsigned long long)c->proofs,(unsigned long long)c->unscoped,(unsigned long long)c->memo,
        (unsigned long long)c->scopes,(unsigned long long)c->max_proofs,
        (unsigned long long)tt_transport_microseconds(c->read_ticks,frequency),
        (unsigned long long)tt_transport_microseconds(c->final_ticks,frequency),
        (unsigned long long)tt_transport_microseconds(c->total_ticks,frequency),
        a->ui_job_ms-a->key_job_previous_ms,c->first_clause,c->first_detail,c->first_result);
    if(n<=0 || (size_t)n>=capacity){line[0]=0;return 0;}return (unsigned)n;
}
static void tta_key_read_cost_log(TtAccess *a,TtResult result) {
    static unsigned receipts;LARGE_INTEGER frequency={0};char line[1024];WCHAR path[MAX_PATH];DWORD written=0;
    if(!a || !a->exact_verified || !a->key_cost.pending || receipts>=128u || a->key_read_running ||
       thu_busy() || rds_current || GetCurrentThreadId()==a->thread)return;
    a->key_cost.pending=FALSE;QueryPerformanceFrequency(&frequency);if(frequency.QuadPart<=0)return;
    unsigned length=tta_key_read_cost_format(line,sizeof(line),a,(uint64_t)frequency.QuadPart,result);
    if(!length)return;
    DWORD size=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH);
    if(!size || size>=MAX_PATH-80u)return;
    int used=swprintf(path+size,MAX_PATH-size,L"\\EU5Access\\tooltip-panel-key-%lu.txt",(unsigned long)GetCurrentProcessId());
    if(used<=0 || used>=(int)(MAX_PATH-size))return;
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return;
    ++receipts;WriteFile(file,line,length,&written,NULL);CloseHandle(file);
}
#endif
