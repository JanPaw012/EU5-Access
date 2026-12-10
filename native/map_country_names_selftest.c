/* Owned synthetic names and native-call substitutes. No EU5/getters/NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define EU5ACCESS_MAP_COUNTRY_NAMES_SELFTEST
static uintptr_t fixture_base=0x10000000u,fallback=0xABC000u;
static DWORD activation_thread;
static HWND activation_window=(HWND)1;
static LONG activation_disabled,navigation_paused,pause_generation;
static BOOL focused=TRUE;
static unsigned kind,mode,calls,frees,checks;
static _Alignas(8) unsigned char model[32];
static char heap_text[1200];
static BOOL ld_pointer(uintptr_t p) {return p>=0x10000u && !(p&7u);}
static BOOL ok_game_code(uintptr_t p) {return p>=fixture_base && p<fixture_base+0x6000000u;}
static BOOL activation_window_ready(HWND w,DWORD thread) {(void)w;return focused && thread==GetCurrentThreadId();}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {
    if(at==fixture_base+0x8354508u && size==8) {memcpy(out,&fallback,8);return TRUE;}
    uintptr_t value=0;
    if(size==8 && at==fixture_base+0x65E7AA8u+8u) value=fixture_base+0x6B3090u;
    else if(size==8 && (at==fixture_base+0x66B62E0u+0x60u || at==fixture_base+0x66B2880u+0x60u)) value=fixture_base+0x6B3090u;
    else if(size==8 && at==fixture_base+0x66B62E0u+0x88u) value=fixture_base+0x4B61E70u;
    else if(size==8 && at==fixture_base+0x66B2880u+0x88u) value=fixture_base+0x4B62AA0u;
    if(value) {memcpy(out,&value,8);return TRUE;}
    SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),(void *)at,out,size,&got) && got==size;
}
#include "pdx_string.inc"
static void *mp_country_names_fixture_call(uintptr_t function,uintptr_t object,unsigned char *out) {
    (void)function;(void)object;++calls;
    if(mode==0) {memcpy(out,"Norwegia",9);out[15]=8;}
    else {
        const char *s=mode==3?"":mode==4?"\xC0\xAF":mode==8?"\x15italic":
            kind==1?"Europa Zachodnia":kind==2?"Europa Środkowa":"Królestwo Norwegii";
        strcpy(heap_text,s);if(mode==5) {memset(heap_text,'a',256);heap_text[256]=0;}
        uintptr_t p=(uintptr_t)heap_text;uint32_t n=(uint32_t)strlen(heap_text),capacity=0x80000000u|sizeof(heap_text);
        if(mode==10) capacity=0x80000001u;
        memcpy(out,&p,8);memcpy(out+8,&n,4);memcpy(out+12,&capacity,4);
    }
    if(mode==6) InterlockedIncrement(&pause_generation);
    if(mode==7) focused=FALSE;
    if(mode==9) {uintptr_t wrong=0;memcpy(model,&wrong,8);}
    if(mode==11) RaiseException(0xE0425505u,0,0,NULL);
    return mode==2?(void *)1:out;
}
static void mp_country_names_fixture_free(uintptr_t function,void *p) {
    if(function!=fixture_base+0x5B09350u || p!=heap_text) exit(3);++frees;
    if(mode==12) focused=FALSE;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#include "map_country_names.inc"
#undef GetModuleHandleW
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);exit(1);}}while(0)
static void reset(unsigned k,unsigned m) {
    kind=k;mode=m;calls=frees=0;focused=TRUE;activation_disabled=navigation_paused=pause_generation=0;
    activation_thread=GetCurrentThreadId();ZeroMemory(model,sizeof(model));
    uintptr_t vt=fixture_base+(k==0?0x65E5DD0u:k==1?0x66B62E0u:0x66B2880u);memcpy(model,&vt,8);
    vt=fixture_base+0x65E7AA8u;memcpy(model+8,&vt,8);
}
int main(void) {
    WCHAR out[256];
    reset(0,0);CHECK(mp_country_name_hwnd(0,(uintptr_t)model,out));CHECK(!wcscmp(out,L"Norwegia") && calls==1 && !frees);
    CHECK(mp_country_name_diagnostic.kind==0 && mp_country_name_diagnostic.failure==MPC_NAME_OK &&
          mp_country_name_diagnostic.length==8 && mp_country_name_diagnostic.tag15==8);
    for(unsigned k=0;k<3;++k) {
        reset(k,1);CHECK(mp_country_name_hwnd(k,(uintptr_t)model,out));CHECK(out[0] && calls==1 && frees==1);
        CHECK(mp_country_name_diagnostic.kind==k && mp_country_name_diagnostic.failure==MPC_NAME_OK &&
              mp_country_name_diagnostic.length>0 && mp_country_name_diagnostic.tag15==0x80u);
    }
    const unsigned failure[]={MPC_NAME_CALL_RETURN,MPC_NAME_EMPTY,MPC_NAME_UTF8,MPC_NAME_UTF8,
        MPC_NAME_POST_THREAD,MPC_NAME_POST_THREAD,MPC_NAME_MARKUP,MPC_NAME_POST_IDENTITY,
        MPC_NAME_PDX,MPC_NAME_FAULT,MPC_NAME_POST_THREAD};
    /* Tryb8 nadal sprawdza izolowany fallback, a nie gramatykę produkcyjnego
     * ng_plain_rich_text. Diagnostyka odróżnia go od UTF-8 i tożsamości. */
    for(unsigned m=2;m<=12;++m) {
        reset(0,m);wcscpy(out,L"OLD");CHECK(!mp_country_name_hwnd(0,(uintptr_t)model,out));
        CHECK(!out[0] && calls==1 && frees==1);
        CHECK(mp_country_name_diagnostic.kind==0 && mp_country_name_diagnostic.failure==failure[m-2] &&
              mp_country_name_diagnostic.tag15==0x80u);
        if(m==2 || m==3 || m==10 || m==11) CHECK(mp_country_name_diagnostic.length==0);
        else CHECK(mp_country_name_diagnostic.length>0);
        CHECK(activation_disabled==(m==11));
    }
    reset(0,1);activation_thread=0;CHECK(!mp_country_name_hwnd(0,(uintptr_t)model,out) && !calls && !out[0]);
    CHECK(mp_country_name_diagnostic.failure==MPC_NAME_THREAD && !mp_country_name_diagnostic.length && !mp_country_name_diagnostic.tag15);
    reset(0,1);navigation_paused=1;CHECK(!mp_country_name_hwnd(0,(uintptr_t)model,out) && !calls);
    CHECK(mp_country_name_diagnostic.failure==MPC_NAME_THREAD);
    reset(0,1);activation_disabled=1;CHECK(!mp_country_name_hwnd(0,(uintptr_t)model,out) && !calls);
    CHECK(mp_country_name_diagnostic.failure==MPC_NAME_THREAD);
    reset(0,1);focused=FALSE;CHECK(!mp_country_name_hwnd(0,(uintptr_t)model,out) && !calls);
    CHECK(mp_country_name_diagnostic.failure==MPC_NAME_THREAD);
    reset(0,1);uintptr_t wrong=fixture_base+0x66B2880u;memcpy(model,&wrong,8);CHECK(!mp_country_name_hwnd(0,(uintptr_t)model,out) && !calls);
    CHECK(mp_country_name_diagnostic.failure==MPC_NAME_IDENTITY && !mp_country_name_diagnostic.length && !mp_country_name_diagnostic.tag15);
    reset(0,1);fallback=(uintptr_t)model;CHECK(!mp_country_name_hwnd(0,(uintptr_t)model,out) && !calls);
    CHECK(mp_country_name_diagnostic.failure==MPC_NAME_IDENTITY);
    fallback=0xABC000u;CHECK(!mp_country_name_hwnd(3,(uintptr_t)model,out));
    CHECK(mp_country_name_diagnostic.kind==3 && mp_country_name_diagnostic.failure==MPC_NAME_IDENTITY);
    CHECK(!mp_country_name_hwnd(0,(uintptr_t)model,NULL));CHECK(mp_country_name_diagnostic.failure==MPC_NAME_IDENTITY);
    reset(0,0);CHECK(mp_country_name_hwnd(0,(uintptr_t)model,out));
    CHECK(mp_country_name_diagnostic.failure==MPC_NAME_OK && mp_country_name_diagnostic.length==8 && mp_country_name_diagnostic.tag15==8);
    printf("MAP_COUNTRY_NAMES checks=%u PASS; native substitutes only\n",checks);return 0;
}
