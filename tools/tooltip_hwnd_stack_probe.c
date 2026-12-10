/* One bounded helper. Its DLL hook is an explicit diagnostic injection.
 * No remote allocation/thread, game call, input or game-file write.
 * Disk SHA256/source guards are also enforced by the reviewed PS wrapper. */
#define TTSP_ABI_ONLY
#include "tooltip_hwnd_stack_probe_hook.c"
#include <psapi.h>
#include <bcrypt.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>

#define TTSP_PID 49684u
#define TTSP_CREATION UINT64_C(134359596515819373)
#define TTSP_EXE L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Europa Universalis V\\binaries\\eu5.exe"
#define TTSP_CORE L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Europa Universalis V\\binaries\\EU5AccessCore.dll"

typedef struct TtProbeIdentity {
    HMODULE game,core;
    DWORD game_size,core_size,tid;
    HWND window;
    unsigned section_count;
    TtStackProbeRange section[TTSP_SECTION_LIMIT];
} TtProbeIdentity;
typedef struct TtProbeWindows {HWND window;DWORD tid,count;} TtProbeWindows;

static BOOL CALLBACK ttsp_find_window(HWND window,LPARAM opaque) {
    TtProbeWindows *found=(TtProbeWindows *)opaque;
    DWORD pid=0,tid=GetWindowThreadProcessId(window,&pid);
    if(pid==TTSP_PID && tid && IsWindowVisible(window) && IsWindowEnabled(window) &&
       !GetWindow(window,GW_OWNER) && GetAncestor(window,GA_ROOT)==window) {
        WCHAR klass[128];
        if(GetClassNameW(window,klass,128)>0 && wcscmp(klass,L"#32770")) {
            ++found->count;found->window=window;found->tid=tid;
        }
    }
    return TRUE;
}
static BOOL ttsp_read(HANDLE process,uintptr_t at,void *out,SIZE_T bytes) {
    SIZE_T read=0;
    return bytes && bytes<=16384 && ReadProcessMemory(process,(LPCVOID)at,out,bytes,&read) && read==bytes;
}
static BOOL ttsp_remote_sections(HANDLE process,TtProbeIdentity *out) {
    IMAGE_DOS_HEADER dos;
    IMAGE_NT_HEADERS64 nt;
    IMAGE_SECTION_HEADER sections[96];
    uintptr_t base=(uintptr_t)out->game;
    if(!ttsp_read(process,base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE ||
       dos.e_lfanew<64 || dos.e_lfanew>1048576 || !ttsp_read(process,base+(uintptr_t)dos.e_lfanew,&nt,sizeof(nt)) ||
       nt.Signature!=IMAGE_NT_SIGNATURE || nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
       nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC || nt.OptionalHeader.SizeOfImage!=out->game_size ||
       nt.FileHeader.SizeOfOptionalHeader!=sizeof(IMAGE_OPTIONAL_HEADER64) ||
       !nt.FileHeader.NumberOfSections || nt.FileHeader.NumberOfSections>96)return FALSE;
    uintptr_t section_at=base+(uintptr_t)dos.e_lfanew+offsetof(IMAGE_NT_HEADERS64,OptionalHeader)+nt.FileHeader.SizeOfOptionalHeader;
    if(!ttsp_read(process,section_at,sections,nt.FileHeader.NumberOfSections*sizeof(sections[0])))return FALSE;
    for(unsigned i=0;i<nt.FileHeader.NumberOfSections;++i) {
        if(!(sections[i].Characteristics&IMAGE_SCN_MEM_EXECUTE))continue;
        DWORD size=sections[i].Misc.VirtualSize;
        if(!size || sections[i].VirtualAddress>=out->game_size || size>out->game_size-sections[i].VirtualAddress ||
           out->section_count==TTSP_SECTION_LIMIT)return FALSE;
        out->section[out->section_count++]=(TtStackProbeRange){sections[i].VirtualAddress,size};
    }
    return out->section_count!=0;
}
static BOOL ttsp_identity(HANDLE process,TtProbeIdentity *out) {
    FILETIME made,exit_time,kernel,user;
    DWORD active=0,length=32768,needed=0;
    WCHAR path[32768];
    HMODULE modules[512];
    SecureZeroMemory(out,sizeof(*out));
    if(!GetProcessTimes(process,&made,&exit_time,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32)|made.dwLowDateTime)!=TTSP_CREATION ||
       !GetExitCodeProcess(process,&active) || active!=STILL_ACTIVE ||
       !QueryFullProcessImageNameW(process,0,path,&length) || _wcsicmp(path,TTSP_EXE) ||
       !EnumProcessModulesEx(process,modules,sizeof(modules),&needed,LIST_MODULES_64BIT) ||
       !needed || needed>sizeof(modules) || needed%sizeof(modules[0]))return FALSE;
    for(unsigned i=0;i<needed/sizeof(modules[0]);++i) {
        DWORD got=GetModuleFileNameExW(process,modules[i],path,32768);
        if(!got || got>=32768)return FALSE;
        BOOL game=!_wcsicmp(path,TTSP_EXE),core=!_wcsicmp(path,TTSP_CORE);
        if(game || core) {
            MODULEINFO info;
            if(!GetModuleInformation(process,modules[i],&info,sizeof(info)) || !info.SizeOfImage ||
               info.lpBaseOfDll!=(LPVOID)modules[i])return FALSE;
            if(game) {if(out->game)return FALSE;out->game=modules[i];out->game_size=info.SizeOfImage;}
            if(core) {if(out->core)return FALSE;out->core=modules[i];out->core_size=info.SizeOfImage;}
        }
    }
    TtProbeWindows found={0};
    if(!out->game || !out->core || !EnumWindows(ttsp_find_window,(LPARAM)&found) || found.count!=1)return FALSE;
    out->window=found.window;out->tid=found.tid;
    return ttsp_remote_sections(process,out);
}

int wmain(int argc,WCHAR **argv) {
    HANDLE process=NULL,mapping=NULL;
    HMODULE hook_module=NULL;
    HHOOK hook=NULL;
    TtStackProbeIpc *ipc=NULL;
    TtProbeIdentity before={0},after={0};
    BOOL completed=FALSE,unhooked=TRUE;
    int result=1;
    const char *failure="arguments";
    uint64_t token=0;
    if(argc!=2 || wcslen(argv[1])>=32768 || !((argv[1][0]>=L'A' && argv[1][0]<=L'Z') ||
       (argv[1][0]>=L'a' && argv[1][0]<=L'z')) || argv[1][1]!=L':' || argv[1][2]!=L'\\')goto finish;
    process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,TTSP_PID);
    failure="session_before";
    if(!process || !ttsp_identity(process,&before))goto finish;
    failure="random_token";
    if(BCryptGenRandom(NULL,(PUCHAR)&token,sizeof(token),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0 || !token)goto finish;
    WCHAR name[96];ttsp_mapping_name(name,TTSP_PID,before.tid,token);
    failure="mapping_create";
    SetLastError(ERROR_SUCCESS);
    mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,sizeof(*ipc),name);
    if(!mapping || GetLastError()==ERROR_ALREADY_EXISTS)goto finish;
    ipc=MapViewOfFile(mapping,FILE_MAP_READ|FILE_MAP_WRITE,0,0,sizeof(*ipc));
    if(!ipc)goto finish;
    SecureZeroMemory(ipc,sizeof(*ipc));
    ipc->magic=TTSP_MAGIC;ipc->version=TTSP_VERSION;ipc->bytes=sizeof(*ipc);
    ipc->target_pid=TTSP_PID;ipc->target_tid=before.tid;ipc->token=token;ipc->creation=TTSP_CREATION;
    ipc->window=(uint64_t)(uintptr_t)before.window;
    ipc->game_base=(uint64_t)(uintptr_t)before.game;ipc->core_base=(uint64_t)(uintptr_t)before.core;
    ipc->game_size=before.game_size;ipc->core_size=before.core_size;ipc->section_count=before.section_count;
    memcpy(ipc->section,before.section,sizeof(ipc->section));
    failure="private_message";
    ipc->message=RegisterWindowMessageW(TTSP_MESSAGE_NAME);
    if(!ipc->message)goto finish;
    failure="load_own_diagnostic_dll";
    hook_module=LoadLibraryExW(argv[1],NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!hook_module)goto finish;
    union {FARPROC raw;HOOKPROC hook;} callback;
    callback.raw=GetProcAddress(hook_module,"EU5TooltipHwndStackProbeHook");
    if(!callback.raw)goto finish;
    failure="install_exact_thread_hook";
    hook=SetWindowsHookExW(WH_GETMESSAGE,callback.hook,hook_module,before.tid);
    if(!hook)goto finish;
    ipc->deadline=GetTickCount64()+5000u;
    MemoryBarrier();
    failure="post_private_message";
    if(!PostMessageW(before.window,ipc->message,(WPARAM)token,0))goto finish;
    failure="timeout_or_game_exit";
    for(;;) {
        ULONGLONG now=GetTickCount64();
        if(now>=ipc->deadline)break;
        if(InterlockedCompareExchange(&ipc->state,0,0)==TTSP_COMPLETE) {completed=TRUE;break;}
        DWORD wait=(DWORD)(ipc->deadline-now);if(wait>10u)wait=10u;
        if(WaitForSingleObject(process,wait)!=WAIT_TIMEOUT)break;
    }
    if(!completed)goto finish;
    failure="callback_result";
    if(ipc->error || !ipc->pinned || ipc->actual_pid!=TTSP_PID || ipc->actual_tid!=before.tid ||
       ipc->captured>TTSP_FRAME_LIMIT || !ipc->game_count || ipc->game_count>ipc->captured ||
       ipc->game_count+ipc->outside_count!=ipc->captured)goto finish;
    failure="session_after";
    if(!ttsp_identity(process,&after) || memcmp(&before,&after,sizeof(before)))goto finish;
    result=0;failure="none";
finish:
    if(ipc && result)InterlockedExchange(&ipc->cancel,1);
    if(hook)unhooked=UnhookWindowsHookEx(hook);
    if(!unhooked) {result=1;failure="unhook_failed";}
    /* Only metadata and executable EU5 RVAs reach stdout; no absolute
     * captured addresses, symbols, strings, stack words or model payload. */
    printf("TT_HWND_STACK pid=%u creation=%llu helper_pid=%lu target_tid=%lu actual_tid=%u token=%016llX completed=%u pinned=%u hook_removed=%u result=%s reason=%s\n",
        TTSP_PID,(unsigned long long)TTSP_CREATION,GetCurrentProcessId(),before.tid,ipc?ipc->actual_tid:0u,
        (unsigned long long)token,completed?1u:0u,ipc?ipc->pinned:0u,unhooked?1u:0u,result?"REFUSED":"PASS",failure);
    printf("SCOPE explicit_diagnostic_dll_load=1 game_calls=0 function_list_add=0 input_events=0 game_files_changed=0 stack_payloads=0 helper_wait_max_ms=5000 capture_limit=32\n");
    if(ipc)printf("IPC version=%u bytes=%u state=%ld error=%u captured=%u game_code_frames=%u outside_game_frames=%u before_after_loaded_module_match=%u\n",
        TTSP_VERSION,(unsigned)sizeof(*ipc),InterlockedCompareExchange(&ipc->state,0,0),ipc->error,ipc->captured,
        ipc->game_count,ipc->outside_count,result?0u:1u);
    if(!result)for(unsigned i=0;i<ipc->game_count;++i)printf("GAME_FRAME order=%u stack_index=%u rva=%08X\n",i,ipc->frame[i].stack_index,ipc->frame[i].rva);
    if(ipc)UnmapViewOfFile(ipc);
    if(mapping)CloseHandle(mapping);
    if(hook_module)FreeLibrary(hook_module); /* Only this helper's local load. */
    if(process)CloseHandle(process);
    return result;
}
