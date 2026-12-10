#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
static __declspec(noinline) void native_call_fixture(volatile int *address) { *address=1; }
int main(void) {
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    volatile int *invalid = VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_NOACCESS);
    if(!invalid) return 2;
    int caught=0;
    __try { native_call_fixture(invalid); }
    __except(EXCEPTION_EXECUTE_HANDLER) { caught=1; }
    printf("NATIVE_CALL_EXCEPTION_GUARD caught=%d\n",caught);
    VirtualFree((void *)invalid,0,MEM_RELEASE);
    return caught?0:1;
}
