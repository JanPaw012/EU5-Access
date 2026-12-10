/* Time-bounded read-only binding metadata for one already identified GUI
 * context. No tree/heap scan, text/account/profile filename read, game call,
 * remap/capture, input, remote thread or target-memory write. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <wincrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "tooltip_key_bindings.inc"

static HANDLE target;
static int probe_read(uintptr_t at,void *out,size_t size,void *unused) {
    SIZE_T got=0;(void)unused;
    return ReadProcessMemory(target,(LPCVOID)at,out,size,&got) && got==size;
}
static int pin_hash(const WCHAR *path) {
    static const unsigned char expected[32]={0xC0,0xDB,0x88,0x8D,0xA5,0xE1,0x32,0xCD,
        0x6A,0xB5,0x0C,0x2C,0x53,0x1C,0x7C,0xAE,0x41,0x94,0x88,0xBE,0xA0,0x05,0x4C,0xF8,
        0xAC,0x34,0x86,0x16,0x33,0x26,0x83,0xEF};
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,NULL);
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;unsigned char block[65536],digest[32];DWORD got=0,length=32;
    int okay=0;
    if(file==INVALID_HANDLE_VALUE)return 0;
    if(!CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash))goto done;
    for(;;) {
        if(!ReadFile(file,block,sizeof(block),&got,NULL))goto done;
        if(!got)break;
        if(!CryptHashData(hash,block,got,0))goto done;
    }
    okay=CryptGetHashParam(hash,HP_HASHVAL,digest,&length,0) && length==32 && !memcmp(digest,expected,32);
done:
    if(hash)CryptDestroyHash(hash);if(provider)CryptReleaseContext(provider,0);CloseHandle(file);
    SecureZeroMemory(block,sizeof(block));SecureZeroMemory(digest,sizeof(digest));return okay;
}
static int creation_matches(ULONGLONG expected) {
    FILETIME created,ended,kernel,user;
    return WaitForSingleObject(target,0)==WAIT_TIMEOUT &&
        GetProcessTimes(target,&created,&ended,&kernel,&user) &&
        (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)==expected;
}
int main(int argc,char **argv) {
    if(argc!=4) {fprintf(stderr,"Usage: TooltipKeyBindingsProbe PID creation contextHEX\n");return 1;}
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10);
    ULONGLONG expected=strtoull(argv[2],NULL,10);
    uintptr_t context=(uintptr_t)strtoull(argv[3],NULL,16),base=0,root=0;
    target=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    if(!target || !creation_matches(expected))return 2;
    WCHAR path[32768];DWORD capacity=32768;
    static const WCHAR installed[]=L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Europa Universalis V\\binaries\\eu5.exe";
    if(!QueryFullProcessImageNameW(target,0,path,&capacity) || _wcsicmp(path,installed) || !pin_hash(path))return 3;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    if(snap==INVALID_HANDLE_VALUE || !Module32FirstW(snap,&module) || _wcsicmp(module.szModule,L"eu5.exe") ||
       _wcsicmp(module.szExePath,path))return 4;
    base=(uintptr_t)module.modBaseAddr;CloseHandle(snap);
    if(!context || !probe_read(context+0xD8,&root,8,NULL) || !root)return 5;
    TtBindingsSnapshot state={0};
    unsigned result=tt_bindings_current(base,context,root,probe_read,NULL,&state);
    if(!creation_matches(expected))return 6;
    printf("TOOLTIP_REGISTERED_BINDINGS pid=%lu creation=%llu context=%llx root=%llx state=%u stage=%u native_focus_present=%u profile_actions=%u keyboard_slots=%u profile_conflicts=%u gui_conflicts=%u gui_entries=%u gui_mask=%u gui_probe=%u keymap_t_verified=%u game_calls=0 target_writes=0 text_payloads=0 profile_filename_reads=0\n",
        (unsigned long)pid,(unsigned long long)expected,(unsigned long long)context,(unsigned long long)root,
        result,state.stage,state.native_focus!=0,state.profile_count,state.keyboard_slots,state.profile_conflicts,
        state.gui_conflicts,state.used,state.mask,state.probe,state.keycode=='t');
    CloseHandle(target);return 0;
}
