/* Reused own HWND/TLS and profile value metadata only. No priority list, game call or target write. */
#define MRG20_PROFILE_LIMIT 4096u
typedef struct Mrg20ThreadBasic {
    LONG status;uintptr_t teb,pid,tid,affinity;LONG priority,base_priority;
} Mrg20ThreadBasic;
_Static_assert(sizeof(Mrg20ThreadBasic)==48u,"Win64 THREAD_BASIC_INFORMATION");
typedef LONG (WINAPI *Mrg20QueryThread)(HANDLE,ULONG,void *,ULONG,ULONG *);
typedef struct Mrg20Window {HWND window;DWORD thread;unsigned count;} Mrg20Window;
typedef struct Mrg20Thread {
    uintptr_t hwnd,teb,tls_array,tls_block,record,context;
    uint32_t thread,gui_init,gui_index,primary_init;
    unsigned char primary,secondary,record_initialized;
} Mrg20Thread;
static BOOL CALLBACK mrg20_window_visit(HWND window,LPARAM opaque) {
    Mrg20Window *out=(Mrg20Window *)opaque;DWORD pid=0,tid=GetWindowThreadProcessId(window,&pid);
    if(pid==target_id && IsWindowVisible(window) && !GetWindow(window,GW_OWNER)) {
        ++out->count;out->window=window;out->thread=tid;
    }
    return TRUE;
}
/* Resolve the getter through the actual HWND thread. No guessed TLS index,
 * current helper TEB, initializer, suspend, context write or game call. */
static BOOL mrg20_thread_sample(uintptr_t expected,Mrg20Thread *out) {
    Mrg20Window first={0},last={0};Mrg20ThreadBasic a={0},b={0};ULONG returned=0;
    if(!EnumWindows(mrg20_window_visit,(LPARAM)&first) || first.count!=1u || !first.thread)return FALSE;
    HMODULE ntdll=GetModuleHandleW(L"ntdll.dll");
    Mrg20QueryThread query=ntdll?(Mrg20QueryThread)(void *)GetProcAddress(ntdll,"NtQueryInformationThread"):NULL;
    if(!query)return FALSE;
    HANDLE thread=OpenThread(THREAD_QUERY_INFORMATION|SYNCHRONIZE,FALSE,first.thread);
    if(!thread)return FALSE;BOOL ready=FALSE;
    if(WaitForSingleObject(thread,0)!=WAIT_TIMEOUT || query(thread,0,&a,sizeof(a),&returned)!=0 ||
       returned!=sizeof(a) || a.status!=STILL_ACTIVE || a.pid!=target_id || a.tid!=first.thread || !ld_pointer(a.teb))goto done;
    out->hwnd=(uintptr_t)first.window;out->thread=first.thread;out->teb=a.teb;
    if(!read_exact(a.teb+0x58u,&out->tls_array,8) || !ld_pointer(out->tls_array) ||
       !read_exact(out->tls_array,&out->tls_block,8) || !ld_pointer(out->tls_block) ||
       !read_exact(out->tls_block+0x49E0u,&out->primary_init,4) || !(out->primary_init&1u) ||
       !read_exact(out->tls_block+0x49ACu,&out->primary,1) || out->primary!=1u ||
       !read_exact(out->tls_block+0x49ADu,&out->secondary,1) || out->secondary ||
       !read_exact(out->tls_block+0x4A28u,&out->gui_init,4) || !(out->gui_init&1u) ||
       !read_exact(out->tls_block+0x47A8u,&out->gui_index,4) || out->gui_index>=16u)goto done;
    out->record=target_base+0x75DE0A8u+(uintptr_t)out->gui_index*16u;
    if(!read_exact(out->record,&out->context,8) || out->context!=expected ||
       !read_exact(out->record+8u,&out->record_initialized,1) || out->record_initialized!=1u ||
       !EnumWindows(mrg20_window_visit,(LPARAM)&last) || last.count!=1u ||
       last.window!=first.window || last.thread!=first.thread ||
       query(thread,0,&b,sizeof(b),&returned)!=0 || returned!=sizeof(b) || b.status!=STILL_ACTIVE ||
       b.teb!=a.teb || b.pid!=a.pid || b.tid!=a.tid || WaitForSingleObject(thread,0)!=WAIT_TIMEOUT)goto done;
    ready=TRUE;
done:CloseHandle(thread);return ready;
}
typedef struct Mrg20Slot {
    unsigned char present; signed char tag; unsigned char keyboard[16];
} Mrg20Slot;
typedef struct Mrg20Action {uint32_t id;Mrg20Slot slot[3];} Mrg20Action;
