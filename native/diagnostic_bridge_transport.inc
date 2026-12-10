/* Local diagnostic protocol. The transport thread never reads GUI/model data. */
#include <sddl.h>
#ifndef DB_CORE_BUILD
#define DB_CORE_BUILD "542F-diagnostic-v1-20261028"
#endif
#define DB_RECEIPTS 128u
enum { DB_NONE,DB_STATUS,DB_METADATA,DB_OPEN,DB_BACK,DB_FOCUS,DB_POLL };
enum { DB_EMPTY,DB_QUEUED,DB_VALIDATING,DB_DISPATCHED,DB_ACKED,DB_REJECTED,DB_TIMEOUT,DB_CANCELLED };
typedef struct DbRecord {char id[33];unsigned op,state;const char *reason;DWORD accepted,changed;LONG generation;unsigned observed_phases,foreground_phases;} DbRecord;
typedef struct DbMetadata {unsigned menu,view,document;BOOL paused,focused,busy,ready;DWORD sampled;} DbMetadata;
static _Thread_local unsigned db_public_scope;
static SRWLOCK db_lock=SRWLOCK_INIT;
static DbRecord db_records[DB_RECEIPTS];static unsigned db_count,db_active;
static DbMetadata db_metadata;static char db_session[33];static uint64_t db_nonce,db_creation;
static DWORD db_pid,db_worker_thread;static volatile LONG db_started,db_stopping,db_refresh_requested;
static HANDLE db_pipe_thread_handle,db_stop_event,db_refresh_event,db_pipe=INVALID_HANDLE_VALUE;
static BYTE db_user_sid[SECURITY_MAX_SID_SIZE];
/* Numeric evidence only. No file I/O, input or game call at this boundary. */
static void db_trace_foreground(unsigned serial,unsigned phase,HWND window) {
    AcquireSRWLockExclusive(&db_lock);
    if(serial && serial==db_active && serial<=db_count) {
        db_records[serial-1u].observed_phases|=phase;
        if(window && GetForegroundWindow()==window)db_records[serial-1u].foreground_phases|=phase;
    }
    ReleaseSRWLockExclusive(&db_lock);
}
static const char *db_op_name(unsigned op) {
    switch(op){case DB_STATUS:return "status";case DB_METADATA:return "metadata";case DB_OPEN:return "open_credits";
    case DB_BACK:return "back_from_credits";case DB_FOCUS:return "focus_game";case DB_POLL:return "request_status";default:return "invalid";}
}
static const char *db_state_name(unsigned state) {
    switch(state){case DB_QUEUED:return "queued";case DB_VALIDATING:return "validating";case DB_DISPATCHED:return "dispatched";
    case DB_ACKED:return "acked";case DB_REJECTED:return "rejected";case DB_TIMEOUT:return "timeout";
    case DB_CANCELLED:return "cancelled";default:return "snapshot";}
}
static BOOL db_hex(char *value) {
    if(strlen(value)!=32u)return FALSE;
    for(unsigned i=0;i<32u;++i){char c=value[i];if(c>='A' && c<='F')c=(char)(c-'A'+'a');
        if(!((c>='0' && c<='9') || (c>='a' && c<='f')))return FALSE;value[i]=c;}
    return TRUE;
}
static unsigned db_parse(char *line,size_t size,char **id,char **session,char **target) {
    char *part[5];unsigned count=1;part[0]=line;
    if(!size || size>=512u || line[size-1]!='\n')return DB_NONE;
    line[--size]=0;
    for(size_t i=0;i<size;++i){unsigned char c=(unsigned char)line[i];
        if(c=='\t'){if(count==5u)return DB_NONE;line[i]=0;part[count++]=line+i+1u;}
        else if(c<32u || c>126u)return DB_NONE;
    }
    if(count!=5u || strcmp(part[0],"EUD1") || !db_hex(part[1]))return DB_NONE;
    *id=part[1];*session=part[2];*target=part[4];
    if(strcmp(*session,"-") && !db_hex(*session))return DB_NONE;
    unsigned op=DB_NONE;for(unsigned i=DB_STATUS;i<=DB_POLL;++i)if(!strcmp(part[3],db_op_name(i)))op=i;
    if(op==DB_POLL){if(!db_hex(*target))return DB_NONE;}else if(strcmp(*target,"-"))return DB_NONE;
    return op;
}
/* Under db_lock. Every accepted mutating ID, including a busy refusal, is
 * retained for this session. Exhaustion never evicts an executable ID. */
static DbRecord db_submit(const char *id,unsigned op) {
    for(unsigned i=0;i<db_count;++i)if(!strcmp(db_records[i].id,id)) {
        DbRecord prior=db_records[i];if(prior.op!=op){prior.op=op;prior.state=DB_REJECTED;prior.reason="request_id_conflict";}return prior;
    }
    DbRecord result={0};strcpy(result.id,id);result.op=op;result.accepted=result.changed=GetTickCount();
    result.generation=InterlockedCompareExchange(&pause_generation,0,0);
    result.state=DB_REJECTED;result.reason="invalid_request";
    if(op!=DB_OPEN && op!=DB_BACK && op!=DB_FOCUS)return result;
    result.reason="session_exhausted";
    if(db_count==DB_RECEIPTS)return result;
    result.reason="busy";
    if(!db_active){result.state=DB_QUEUED;result.reason="accepted";db_active=db_count+1u;}
    db_records[db_count++]=result;return result;
}
static void db_exchange(char *line,size_t size,char out[1024],BOOL wait_refresh) {
    char *id=NULL,*session=NULL,*target=NULL;unsigned op=db_parse(line,size,&id,&session,&target);
    const char *response_id=id?id:"00000000000000000000000000000000";
    DbRecord record={0};const char *state="rejected",*reason="invalid_request";
    DWORD age=0;DbMetadata metadata;
    if(op && (op==DB_STATUS || op==DB_METADATA) &&
       (!strcmp(session,"-") || !strcmp(session,db_session)) && wait_refresh && db_refresh_event) {
        ResetEvent(db_refresh_event);InterlockedExchange(&db_refresh_requested,1);
        HANDLE events[2]={db_stop_event,db_refresh_event};WaitForMultipleObjects(2,events,FALSE,750u);
    }
    AcquireSRWLockExclusive(&db_lock);
    metadata=db_metadata;
    if(op && !InterlockedCompareExchange(&db_stopping,0,0) && !InterlockedCompareExchange(&stop_requested,0,0)) {
        if(strcmp(session,db_session) && !((op==DB_STATUS || op==DB_METADATA) && !strcmp(session,"-")))reason="wrong_session";
        else if(op==DB_STATUS || op==DB_METADATA){state="snapshot";age=GetTickCount()-metadata.sampled;
            reason=metadata.sampled && age<2000u?"fresh":"stale";}
        else if(op==DB_POLL){state="not_found";reason="unknown_request";
            for(unsigned i=0;i<db_count;++i)if(!strcmp(db_records[i].id,target)){record=db_records[i];break;}}
        else record=db_submit(id,op);
    }else if(op)reason="stopping";
    if(record.state){state=db_state_name(record.state);reason=record.reason;op=record.op;age=GetTickCount()-record.accepted;}
    unsigned busy=db_active!=0u || metadata.busy;
    int written=snprintf(out,1024,"EUD1\t%s\t%s\t%s\t%s\t%s\t%lu\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%lu\t%016llx\t%s\n",
        response_id,db_session,state,reason,db_op_name(op),(unsigned long)age,metadata.menu,metadata.view,metadata.document,
        metadata.paused!=FALSE,metadata.focused!=FALSE,busy,metadata.ready!=FALSE,(unsigned long)db_pid,
        (unsigned long long)db_creation,DB_CORE_BUILD);
    ReleaseSRWLockExclusive(&db_lock);
    if(written<=0 || written>=1024)out[0]=0;
}
static BOOL db_wait_io(HANDLE pipe,OVERLAPPED *overlap,DWORD timeout,DWORD *bytes) {
    HANDLE events[2]={db_stop_event,overlap->hEvent};DWORD wait=WaitForMultipleObjects(2,events,FALSE,timeout);
    if(wait==WAIT_OBJECT_0+1u)return GetOverlappedResult(pipe,overlap,bytes,FALSE);
    CancelIoEx(pipe,overlap);GetOverlappedResult(pipe,overlap,bytes,TRUE);return FALSE;
}
static BOOL db_same_user(HANDLE pipe) {
    BOOL okay=FALSE;HANDLE token=NULL;BYTE storage[1024];DWORD length=0;
    if(!ImpersonateNamedPipeClient(pipe))return FALSE;
    if(OpenThreadToken(GetCurrentThread(),TOKEN_QUERY,TRUE,&token)) {
        if(GetTokenInformation(token,TokenUser,storage,sizeof(storage),&length))
            okay=EqualSid(((TOKEN_USER *)storage)->User.Sid,db_user_sid);
        CloseHandle(token);
    }
    if(!RevertToSelf()){InterlockedExchange(&db_stopping,1);if(db_stop_event)SetEvent(db_stop_event);return FALSE;}return okay;
}
static DWORD WINAPI db_pipe_thread(void *unused) {
    (void)unused;HANDLE pipe=db_pipe;OVERLAPPED overlap={0};overlap.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!overlap.hEvent)return 1;
    while(WaitForSingleObject(db_stop_event,0)==WAIT_TIMEOUT) {
        DWORD bytes=0;ResetEvent(overlap.hEvent);
        BOOL connected=ConnectNamedPipe(pipe,&overlap);DWORD error=connected?ERROR_SUCCESS:GetLastError();
        if(!connected && error==ERROR_IO_PENDING)connected=db_wait_io(pipe,&overlap,INFINITE,&bytes);
        else if(error==ERROR_PIPE_CONNECTED)connected=TRUE;
        if(!connected){DisconnectNamedPipe(pipe);continue;}
        char input[512]={0},output[1024]={0};ResetEvent(overlap.hEvent);
        BOOL read=ReadFile(pipe,input,sizeof(input)-1u,&bytes,&overlap);
        if(!read && GetLastError()==ERROR_IO_PENDING)read=db_wait_io(pipe,&overlap,1000u,&bytes);
        if(read && bytes && bytes<sizeof(input) && db_same_user(pipe)) {
            db_exchange(input,bytes,output,TRUE);DWORD length=(DWORD)strlen(output);ResetEvent(overlap.hEvent);
            BOOL wrote=WriteFile(pipe,output,length,&bytes,&overlap);
            if(!wrote && GetLastError()==ERROR_IO_PENDING)wrote=db_wait_io(pipe,&overlap,750u,&bytes);
            /* Keep the connection alive until the client closes after reading.
             * Disconnect immediately after a buffered write can discard it. */
            if(wrote){char ignored;ResetEvent(overlap.hEvent);
                BOOL ended=ReadFile(pipe,&ignored,1,&bytes,&overlap);
                if(!ended && GetLastError()==ERROR_IO_PENDING)(void)db_wait_io(pipe,&overlap,750u,&bytes);}

        }
        DisconnectNamedPipe(pipe);
    }
    CloseHandle(overlap.hEvent);return 0;
}
static BOOL db_start(void) {
    HANDLE token=NULL;BYTE storage[1024],random[16];DWORD length;HCRYPTPROV provider=0;
    LPWSTR sid_text=NULL;PSECURITY_DESCRIPTOR descriptor=NULL;WCHAR sddl[256],name[128];BOOL okay=FALSE;
    FILETIME created,ended,kernel,user;HMODULE pinned=NULL;
    if(InterlockedCompareExchange(&db_started,0,0) || InterlockedCompareExchange(&db_stopping,0,0))return FALSE;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return FALSE;
    if(!GetTokenInformation(token,TokenUser,storage,sizeof(storage),&length) ||
       !CopySid(sizeof(db_user_sid),db_user_sid,((TOKEN_USER *)storage)->User.Sid))goto done;
    if(!ConvertSidToStringSidW(db_user_sid,&sid_text) ||
       swprintf(sddl,256,L"D:P(A;;GA;;;%ls)",sid_text)<=0 ||
       !ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl,SDDL_REVISION_1,&descriptor,NULL) ||
       !GetProcessTimes(GetCurrentProcess(),&created,&ended,&kernel,&user) ||
       !CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptGenRandom(provider,sizeof(random),random))goto done;
    db_pid=GetCurrentProcessId();db_creation=((uint64_t)created.dwHighDateTime<<32)|created.dwLowDateTime;
    memcpy(&db_nonce,random,8);if(!db_nonce)goto done;
    for(unsigned i=0;i<16u;++i)snprintf(db_session+i*2u,3,"%02x",random[i]);
    db_worker_thread=GetCurrentThreadId();
    if(swprintf(name,128,L"\\\\.\\pipe\\EU5Access.Diagnostic.v1.%lu",(unsigned long)db_pid)<=0)goto done;
    SECURITY_ATTRIBUTES security={sizeof(security),descriptor,FALSE};
    db_pipe=CreateNamedPipeW(name,PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED|FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_MESSAGE|PIPE_READMODE_MESSAGE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,1,1024,512,1000,&security);
    if(db_pipe==INVALID_HANDLE_VALUE)goto done;
    db_stop_event=CreateEventW(NULL,TRUE,FALSE,NULL);db_refresh_event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!db_stop_event || !db_refresh_event || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|
        GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)(uintptr_t)&db_pipe_thread,&pinned))goto done;
    db_pipe_thread_handle=CreateThread(NULL,0,db_pipe_thread,NULL,0,NULL);
    if(!db_pipe_thread_handle)goto done;
    InterlockedExchange(&db_started,1);okay=TRUE;
done:
    if(provider)CryptReleaseContext(provider,0);if(token)CloseHandle(token);
    if(sid_text)LocalFree(sid_text);if(descriptor)LocalFree(descriptor);SecureZeroMemory(storage,sizeof(storage));
    if(!okay){if(db_pipe!=INVALID_HANDLE_VALUE){CloseHandle(db_pipe);db_pipe=INVALID_HANDLE_VALUE;}
        if(db_stop_event){CloseHandle(db_stop_event);db_stop_event=NULL;}if(db_refresh_event){CloseHandle(db_refresh_event);db_refresh_event=NULL;}}
    return okay;
}
static void db_stop(void) {
    InterlockedExchange(&db_stopping,1);if(db_stop_event)SetEvent(db_stop_event);
    if(db_pipe!=INVALID_HANDLE_VALUE)CancelIoEx(db_pipe,NULL);
    if(db_pipe_thread_handle && WaitForSingleObject(db_pipe_thread_handle,2000u)==WAIT_OBJECT_0) {
        CloseHandle(db_pipe_thread_handle);db_pipe_thread_handle=NULL;
        if(db_pipe!=INVALID_HANDLE_VALUE){CloseHandle(db_pipe);db_pipe=INVALID_HANDLE_VALUE;}
        CloseHandle(db_stop_event);db_stop_event=NULL;CloseHandle(db_refresh_event);db_refresh_event=NULL;
    }
    InterlockedExchange(&db_started,0);
}
