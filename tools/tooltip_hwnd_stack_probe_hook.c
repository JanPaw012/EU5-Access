/* One-use diagnostic DLL, not part of EU5 Access production.
 * No game functions, input, UI, private values, FunctionList registration or
 * ordinary-message mutation. A successful callback pins this DLL until exit.
 * The helper includes only the shared ABI below; keep it in this one file. */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0602
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>

#define TTSP_MESSAGE_NAME L"EU5Access.TooltipHwndStackProbe.20261008.v1"
#define TTSP_MAGIC UINT32_C(0x53505454)
#define TTSP_VERSION 1u
#define TTSP_FRAME_LIMIT 32u
#define TTSP_SECTION_LIMIT 16u
enum {TTSP_READY,TTSP_RUNNING,TTSP_COMPLETE};
enum {TTSP_OK,TTSP_PIN_FAILED,TTSP_IDENTITY,TTSP_EXPIRED,TTSP_EXCEPTION};

typedef struct TtStackProbeRange {uint32_t rva,size;} TtStackProbeRange;
typedef struct TtStackProbeFrame {uint32_t rva,stack_index;} TtStackProbeFrame;
typedef struct TtStackProbeIpc {
    uint32_t magic,version,bytes,target_pid,target_tid,message;
    uint64_t token,creation,window,game_base,core_base,deadline;
    uint32_t game_size,core_size,section_count;
    volatile LONG cancel,state;
    uint32_t actual_pid,actual_tid,error,pinned,captured,game_count,outside_count;
    uint32_t reserved[2];
    TtStackProbeRange section[TTSP_SECTION_LIMIT];
    TtStackProbeFrame frame[TTSP_FRAME_LIMIT];
} TtStackProbeIpc;
_Static_assert(sizeof(void *)==8,"x64 only");
_Static_assert(sizeof(TtStackProbeIpc)==512,"shared ABI size");
_Static_assert(offsetof(TtStackProbeIpc,state)==88,"shared atomic offset");
_Static_assert(offsetof(TtStackProbeIpc,frame)==256,"shared output offset");

static void ttsp_mapping_name(WCHAR out[96],DWORD pid,DWORD tid,uint64_t token) {
    static const WCHAR prefix[]=L"Local\\EU5Access.TooltipHwndStack.";
    static const WCHAR hex[]=L"0123456789ABCDEF";
    unsigned pos=0;
    for(unsigned i=0;prefix[i];++i)out[pos++]=prefix[i];
    for(int i=7;i>=0;--i)out[pos++]=hex[(pid>>(i*4))&15u];
    out[pos++]=L'.';
    for(int i=7;i>=0;--i)out[pos++]=hex[(tid>>(i*4))&15u];
    out[pos++]=L'.';
    for(int i=15;i>=0;--i)out[pos++]=hex[(token>>(i*4))&15u];
    out[pos]=0;
}

#ifndef TTSP_ABI_ONLY
static volatile LONG ttsp_message;

static BOOL ttsp_local_identity(const TtStackProbeIpc *ipc) {
    FILETIME made,exit_time,kernel,user;
    DWORD pid=0;
    if(ipc->target_pid!=GetCurrentProcessId() || ipc->target_tid!=GetCurrentThreadId() ||
       !GetProcessTimes(GetCurrentProcess(),&made,&exit_time,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32)|made.dwLowDateTime)!=ipc->creation ||
       GetWindowThreadProcessId((HWND)(uintptr_t)ipc->window,&pid)!=ipc->target_tid ||
       pid!=ipc->target_pid || !IsWindow((HWND)(uintptr_t)ipc->window))return FALSE;
    HMODULE game=GetModuleHandleW(NULL),core=GetModuleHandleW(L"EU5AccessCore.dll");
    if((uint64_t)(uintptr_t)game!=ipc->game_base ||
       (uint64_t)(uintptr_t)core!=ipc->core_base || !game || !core)return FALSE;
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER *)game;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<64 || dos->e_lfanew>1048576)return FALSE;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64 *)((const BYTE *)game+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
       nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
       nt->OptionalHeader.SizeOfImage!=ipc->game_size || !nt->FileHeader.NumberOfSections ||
       nt->FileHeader.NumberOfSections>96 || ipc->section_count>TTSP_SECTION_LIMIT)return FALSE;
    const IMAGE_SECTION_HEADER *section=IMAGE_FIRST_SECTION(nt);
    unsigned found=0;
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i) {
        if(!(section[i].Characteristics&IMAGE_SCN_MEM_EXECUTE))continue;
        uint32_t size=section[i].Misc.VirtualSize;
        if(!size || section[i].VirtualAddress>=ipc->game_size ||
           size>ipc->game_size-section[i].VirtualAddress || found>=ipc->section_count ||
           ipc->section[found].rva!=section[i].VirtualAddress || ipc->section[found].size!=size)return FALSE;
        ++found;
    }
    if(!found || found!=ipc->section_count)return FALSE;
    dos=(const IMAGE_DOS_HEADER *)core;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<64 || dos->e_lfanew>1048576)return FALSE;
    nt=(const IMAGE_NT_HEADERS64 *)((const BYTE *)core+dos->e_lfanew);
    return nt->Signature==IMAGE_NT_SIGNATURE && nt->OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR64_MAGIC &&
        nt->OptionalHeader.SizeOfImage==ipc->core_size;
}

__declspec(dllexport) LRESULT CALLBACK EU5TooltipHwndStackProbeHook(int code,WPARAM removed,LPARAM parameter) {
    UINT message=(UINT)InterlockedCompareExchange(&ttsp_message,0,0);
    if(!message) {
        message=RegisterWindowMessageW(TTSP_MESSAGE_NAME);
        if(message)InterlockedCompareExchange(&ttsp_message,(LONG)message,0);
    }
    HANDLE mapping=NULL;
    TtStackProbeIpc *ipc=NULL;
    BOOL claimed=FALSE;
    if(code==HC_ACTION && removed==PM_REMOVE && message && parameter) {
        MSG *msg=(MSG *)parameter;
        if(msg->message==message && msg->wParam && !msg->lParam) {
            WCHAR name[96];
            ttsp_mapping_name(name,GetCurrentProcessId(),GetCurrentThreadId(),(uint64_t)msg->wParam);
            mapping=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,name);
            if(mapping)ipc=MapViewOfFile(mapping,FILE_MAP_READ|FILE_MAP_WRITE,0,0,sizeof(*ipc));
            if(ipc && ipc->magic==TTSP_MAGIC && ipc->version==TTSP_VERSION && ipc->bytes==sizeof(*ipc) &&
               ipc->target_pid==GetCurrentProcessId() && ipc->target_tid==GetCurrentThreadId() &&
               ipc->message==message && ipc->token==(uint64_t)msg->wParam &&
               ipc->window==(uint64_t)(uintptr_t)msg->hwnd &&
               InterlockedCompareExchange(&ipc->state,TTSP_RUNNING,TTSP_READY)==TTSP_READY) {
                claimed=TRUE;
                /* This is the sole message we own. No ordinary keyboard,
                 * mouse, application or system message is changed. */
                msg->message=WM_NULL;msg->wParam=0;msg->lParam=0;
                ipc->actual_pid=GetCurrentProcessId();ipc->actual_tid=GetCurrentThreadId();
                HMODULE pinned=NULL;
                if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                     (LPCWSTR)(uintptr_t)&EU5TooltipHwndStackProbeHook,&pinned))ipc->error=TTSP_PIN_FAILED;
                else {
                    ipc->pinned=1;
                    __try {
                        if(!ttsp_local_identity(ipc))ipc->error=TTSP_IDENTITY;
                        else if(InterlockedCompareExchange(&ipc->cancel,0,0) ||
                                !ipc->deadline || GetTickCount64()>=ipc->deadline)ipc->error=TTSP_EXPIRED;
                        else {
                            void *frames[TTSP_FRAME_LIMIT]={0};
                            USHORT count=CaptureStackBackTrace(0,TTSP_FRAME_LIMIT,frames,NULL);
                            ipc->captured=count;
                            for(unsigned i=0;i<count;++i) {
                                uintptr_t address=(uintptr_t)frames[i];BOOL game_code=FALSE;
                                if(address>=(uintptr_t)ipc->game_base && address-(uintptr_t)ipc->game_base<ipc->game_size) {
                                    uint32_t rva=(uint32_t)(address-(uintptr_t)ipc->game_base);
                                    for(unsigned j=0;j<ipc->section_count;++j) {
                                        if(rva>=ipc->section[j].rva && rva-ipc->section[j].rva<ipc->section[j].size) {
                                            ipc->frame[ipc->game_count++]=(TtStackProbeFrame){rva,i};game_code=TRUE;break;
                                        }
                                    }
                                }
                                if(!game_code)++ipc->outside_count;
                            }
                            SecureZeroMemory(frames,sizeof(frames));
                            BOOL identity_current=ttsp_local_identity(ipc);
                            if(!identity_current || InterlockedCompareExchange(&ipc->cancel,0,0) ||
                               GetTickCount64()>=ipc->deadline) {
                                SecureZeroMemory(ipc->frame,sizeof(ipc->frame));ipc->game_count=0;
                                ipc->error=identity_current?TTSP_EXPIRED:TTSP_IDENTITY;
                            }
                        }
                    } __except(EXCEPTION_EXECUTE_HANDLER) {
                        SecureZeroMemory(ipc->frame,sizeof(ipc->frame));ipc->game_count=0;
                        ipc->error=TTSP_EXCEPTION;
                    }
                }
            }
        }
    }
    LRESULT next=CallNextHookEx(NULL,code,removed,parameter);
    /* Output is published only after the remaining hook chain returned.
     * Our mapping view and pinned module survive helper timeout/unhook. */
    if(claimed)InterlockedExchange(&ipc->state,TTSP_COMPLETE);
    if(ipc)UnmapViewOfFile(ipc);
    if(mapping)CloseHandle(mapping);
    return next;
}

BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved) {
    (void)reserved;
    if(reason==DLL_PROCESS_ATTACH)DisableThreadLibraryCalls(instance);
    return TRUE;
}
#endif
