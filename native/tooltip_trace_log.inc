#ifndef EU5ACCESS_TOOLTIP_TRACE_LOG
#define EU5ACCESS_TOOLTIP_TRACE_LOG
#include "tooltip_trace_format.inc"
static BOOL ttd_write(HANDLE file,const char *line,unsigned length) {
    DWORD written=0;
    return length && WriteFile(file,line,length,&written,NULL) && written==length;
}
static void tta_trace_log(TtAccess *access,const TnpTxn *provider) {
    static unsigned receipts;
    if(!access || !provider || receipts>=16u || access->trace_logged ||
       !access->trace.serial || access->trace.serial!=access->issued.serial ||
       provider->serial!=access->trace.serial || tt_transport_busy() ||
       (provider->phase!=TNP_DONE && provider->phase!=TNP_QUARANTINE) ||
       InterlockedCompareExchange((volatile LONG *)&provider->observer.active,0,0) ||
       InterlockedCompareExchange((volatile LONG *)&provider->observer.lock,0,0))return;
    TtdTrace *trace=&access->trace;unsigned buckets=0;
    for(unsigned p=0;p<TTD_PHASES;++p)for(unsigned s=0;s<TTD_SITES;++s) {
        TtdBucket *b=&trace->bucket[p][s];if(b->lock)return;
        if(b->calls || b->proofs || b->failures || b->memo || b->nested)++buckets;
    }
    LARGE_INTEGER frequency={0};QueryPerformanceFrequency(&frequency);if(frequency.QuadPart<=0)return;
    WCHAR path[MAX_PATH];DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH);
    if(!length || length>=MAX_PATH-64u)return;
    int n=swprintf(path+length,MAX_PATH-length,L"\\EU5Access\\tooltip-detail-%lu.txt",(unsigned long)GetCurrentProcessId());
    if(n<=0 || n>=(int)(MAX_PATH-length))return;
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return;
    access->trace_logged=TRUE;++receipts;
    char line[TTD_LINE_CAPACITY];unsigned lines=0;uint64_t serial=trace->serial;
    n=snprintf(line,sizeof(line),"v=2 stage=begin serial=%llu frequency=%llu buckets=%u\r\n",
        (unsigned long long)serial,(unsigned long long)frequency.QuadPart,buckets);
    BOOL okay=n>0 && n<(int)sizeof(line) && ttd_write(file,line,(unsigned)n);
    for(unsigned p=0;okay && p<TTD_PHASES;++p)for(unsigned s=0;okay && s<TTD_SITES;++s) {
        TtdBucket *b=&trace->bucket[p][s];if(!b->calls && !b->proofs && !b->failures && !b->memo && !b->nested)continue;
        okay=ttd_write(file,line,ttd_bucket_format(line,sizeof(line),serial,p,s,b));++lines;
        if(okay && b->first.clause) {
            okay=ttd_write(file,line,ttd_failure_format(line,sizeof(line),serial,p,s,0,&b->first));++lines;
            if(okay){okay=ttd_write(file,line,ttd_failure_format(line,sizeof(line),serial,p,s,1,&b->last));++lines;}
        }
        if(okay && b->boundary_first.clause) {
            okay=ttd_write(file,line,ttd_failure_format(line,sizeof(line),serial,p,s,2,&b->boundary_first));++lines;
            if(okay){okay=ttd_write(file,line,ttd_failure_format(line,sizeof(line),serial,p,s,3,&b->boundary_last));++lines;}
        }
    }
    for(unsigned p=0;okay && p<=TNP_SYNC_PAIR;++p) {
        n=snprintf(line,sizeof(line),"v=2 stage=provider serial=%llu phase=%u ticks=%llu\r\n",
            (unsigned long long)serial,p,(unsigned long long)provider->phase_ticks[p]);
        okay=n>0 && n<(int)sizeof(line) && ttd_write(file,line,(unsigned)n);++lines;
    }
    if(okay) {
        n=snprintf(line,sizeof(line),"v=2 stage=end serial=%llu lines=%u\r\n",(unsigned long long)serial,lines);
        if(n>0 && n<(int)sizeof(line))(void)ttd_write(file,line,(unsigned)n);
    }
    CloseHandle(file); /* Missing END is an explicitly incomplete receipt. */
}
#endif
