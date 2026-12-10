/* One bounded, read-only public caption measurement. No game calls/input. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static HANDLE target_handle;
static uintptr_t target_base;
static DWORD probe_started;
static uint64_t probe_reads,probe_bytes;
static BOOL caption_probe_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if(++probe_reads>3000000u || probe_bytes+bytes>96u*1024u*1024u || GetTickCount()-probe_started>=15000u)return FALSE;
    probe_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD caption_probe_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;return QueryFullProcessImageNameW(target_handle,0,out,&size)?size:0;
}
#define GetCurrentProcess() target_handle
#define GetModuleHandleW(x) ((HMODULE)target_base)
#define GetModuleFileNameW(m,p,c) caption_probe_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(target_handle,a,b,c)
#define ReadProcessMemory caption_probe_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory

typedef struct CaptionProbeRow {uintptr_t button,text,context,parent,vt,children[256];uint32_t count;BOOL text_ok;} CaptionProbeRow;
static BOOL caption_probe_row(uintptr_t button,uintptr_t expected,CaptionProbeRow *out) {
    CaptionProbeRow row={0};uintptr_t vt=0,context=0,parent=0;WCHAR text[64]={0};
    row.button=button;
    if(!read_exact(button,&vt,8) || vt!=target_base+BUTTON_VTABLE_RVA ||
       !read_exact(button+0x908,&row.text,8) || !row.text || (expected && row.text!=expected) ||
       !read_exact(button+0xE0,&row.context,8) || !row.context ||
       !read_exact(button+0xF0,&row.parent,8) ||
       !read_exact(row.text,&row.vt,8) || row.vt!=target_base+TEXT_VTABLE_RVA ||
       !read_exact(row.text+0xF0,&parent,8) || parent!=button ||
       !read_exact(row.text+0xE0,&context,8) || context!=row.context ||
       !gui_tree_children(button,row.children,&row.count))return FALSE;
    unsigned matches=0;for(unsigned i=0;i<row.count;++i)matches+=row.children[i]==row.text;
    if(matches!=1)return FALSE;
    row.text_ok=menu_info_stable_text(row.text,text);SecureZeroMemory(text,sizeof(text));
    if(!row.text_ok)return FALSE;*out=row;return TRUE;
}
static BOOL caption_probe_pair(const char *role,uintptr_t button,uintptr_t expected) {
    CaptionProbeRow a={0},b={0};BOOL first=caption_probe_row(button,expected,&a);
    BOOL second=first && caption_probe_row(button,expected,&b);BOOL stable=second && !memcmp(&a,&b,sizeof(a));
    printf("CAPTION_ROW role=%s first=%d second=%d stable=%d button=%llx text=%llx expected_match=%d children=%u context=%llx vt_rva=%llx\n",
        role,first,second,stable,(unsigned long long)button,(unsigned long long)a.text,
        first && a.text==expected,a.count,(unsigned long long)a.context,(unsigned long long)(a.vt?a.vt-target_base:0));
    return stable;
}
int main(int argc,char **argv) {
    if(argc!=4)return 1;BOOL menu_mode=!strcmp(argv[3],"menu"),opened=!strcmp(argv[3],"credits-open");
    if(!menu_mode && !opened && strcmp(argv[3],"credits-closed"))return 1;
    char *end=NULL;DWORD pid=(DWORD)strtoul(argv[1],&end,10);if(!pid || *end)return 1;
    ULONGLONG expected=strtoull(argv[2],&end,10);if(!expected || *end)return 1;
    probe_started=GetTickCount();int result=2;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    if(!target_handle)return 2;FILETIME c,e,k,u;
    if(!GetProcessTimes(target_handle,&c,&e,&k,&u) || (((ULONGLONG)c.dwHighDateTime<<32)|c.dwLowDateTime)!=expected)goto done;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);if(snap==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);BOOL module=Module32FirstW(snap,&mod) && !_wcsicmp(mod.szModule,L"eu5.exe");CloseHandle(snap);
    if(!module)goto done;target_base=(uintptr_t)mod.modBaseAddr;if(!exact_game_hash()){result=3;goto done;}
    Menu menu={0};BOOL roots=discover_gui_from_roots(&menu.found,NULL);
    BOOL built=roots && resolve_achievements_window(&menu.found) && build_menu_from_found(&menu);
    menu.root_snapshot=TRUE;WCHAR labels[MENU_COUNT][64]={0};Context state=built?read_menu(&menu,labels):CONTEXT_LOST;
    SecureZeroMemory(labels,sizeof(labels));
    printf("CAPTION_BEGIN pid=%lu creation=%llu mode=%s exact_exe=1 roots=%d built=%d menu_state=%u count=%u\n",
        (unsigned long)pid,(unsigned long long)expected,argv[3],roots,built,(unsigned)state,menu.count);
    if(!built){result=4;goto done;}
    BOOL ok=TRUE;
    if(menu_mode){
        for(unsigned id=1;id<MENU_COUNT;++id){
            if(menu.found.buttons[id]!=1 || menu.found.textboxes[id]!=1){ok=FALSE;continue;}
            char role[24];snprintf(role,sizeof(role),"menu-%u",id);
            if(!caption_probe_pair(role,menu.found.button[id].address,menu.found.textbox[id].address))ok=FALSE;
        }
        ok=ok && state==CONTEXT_MENU;
    }else{
        CreditsTarget back={0},again={0};BOOL found=credits_snapshot(&menu,&back,FALSE);
        BOOL active=credits_snapshot(&menu,&again,TRUE);uint32_t flags=0;
        if(found)read_exact(back.view+0xD8,&flags,4);
        printf("CAPTION_CREDITS found=%d visible_snapshot=%d flags=%x view=%llx button=%llx inner=%llx\n",
            found,active,flags&0xFFFFFu,(unsigned long long)back.view,(unsigned long long)back.button,(unsigned long long)back.inner);
        ok=found && caption_probe_pair("credits-back",back.button,back.text);
        if(found){uintptr_t inner_caption=0;BOOL field=read_exact(back.inner+0x908,&inner_caption,8);
            printf("CAPTION_INNER readable=%d caption_present=%d shares_outer_caption=%d\n",field,inner_caption!=0,inner_caption==back.text);
            ok=ok && field && linked_child(back.button,back.inner);
        }
        ok=ok && (opened?active:(!active && (flags&(8u|2u|16u))));
        ok=ok && credits_snapshot(&menu,&again,FALSE) && !memcmp(&back,&again,sizeof(back));
    }
    ok=ok && gui_roots_match_found(&menu.found) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("CAPTION_END pass=%d elapsed_ms=%lu reads=%llu bytes=%llu game_calls=0 private_payloads_exported=0\n",
        ok,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes);
    result=ok?0:5;
done:CloseHandle(target_handle);target_handle=NULL;return result;
}
