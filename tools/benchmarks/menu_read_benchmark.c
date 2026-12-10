/* Production read_menu/build_menu_from_found on an identical synthetic graph.
 * Real ReadProcessMemory of this process; no EU5, input, speech or DLL install.
 * Graph follows native/inprocess_navigation_selftest.c's admitted menu fixture.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint64_t bench_reads,bench_bytes,bench_failed;
static BOOL bench_counting;
static BOOL bench_rpm(HANDLE process,LPCVOID address,LPVOID output,SIZE_T size,SIZE_T *got) {
    BOOL result=ReadProcessMemory(process,address,output,size,got);
    if(bench_counting){++bench_reads;bench_bytes+=size;if(!result)++bench_failed;}
    return result;
}
#define ReadProcessMemory bench_rpm
#include "eu5access_inprocess.c"
#undef ReadProcessMemory

static unsigned char objects[29][0xA20];
static uintptr_t children[29][8];
static char text_storage[10][80];
static Menu seed,bound;
static volatile unsigned consumed;
static void require(BOOL value,const char *reason) {
    if(!value){fprintf(stderr,"BENCH_REFUSED %s\n",reason);exit(2);}
}
static uintptr_t addr(unsigned n){return (uintptr_t)objects[n];}
static void ptr(unsigned n,unsigned offset,uintptr_t value){memcpy(objects[n]+offset,&value,8);}
static void word(unsigned n,unsigned offset,uint32_t value){memcpy(objects[n]+offset,&value,4);}
static void object(unsigned n,unsigned vt,uintptr_t parent,const char *name,unsigned count) {
    ptr(n,0,(uintptr_t)GetModuleHandleW(NULL)+vt);ptr(n,0xF0,parent);
    ptr(n,0xF8,(uintptr_t)children[n]);ptr(n,0xE0,addr(0));word(n,0x104,count);
    if(name)strcpy((char *)objects[n]+0x198,name);
}
static void caption(unsigned i,BOOL force_heap) {
    unsigned n=13u+i,length=(unsigned)strlen(label_texts[i]);
    unsigned char *field=objects[n]+0x3C8;
    ZeroMemory(field,64);
    if(force_heap || length>14u){
        strcpy(text_storage[i],label_texts[i]);ptr(n,0x3C8,(uintptr_t)text_storage[i]);
        word(n,0x3D0,length);word(n,0x3D4,0x80000000u|80u);
    }else{memcpy(field,label_texts[i],length+1u);field[15]=(unsigned char)length;}
}
static void setup(BOOL force_heap) {
    ZeroMemory(objects,sizeof(objects));ZeroMemory(children,sizeof(children));ZeroMemory(&seed,sizeof(seed));
    object(26,WIDGET_VTABLE_RVA,0,"_root_",2);
    object(27,WIDGET_VTABLE_RVA,addr(26),"_tools_dialog_",0);
    object(28,WIDGET_VTABLE_RVA,addr(26),"_layer_",1);
    children[26][0]=addr(27);children[26][1]=addr(28);children[28][0]=addr(0);
    object(0,UBER_WIDGET_VTABLE_RVA,addr(28),"mainmenu_panel",2);
    object(1,TESTER_ROW_VTABLE_RVA,addr(0),"main_buttons",6);
    object(2,TESTER_ROW_VTABLE_RVA,addr(0),"other_buttons",4);
    children[0][0]=addr(1);children[0][1]=addr(2);
    for(unsigned i=0;i<10u;++i){
        unsigned b=3u+i,t=13u+i,g=i<6u?1u:2u;
        children[g][i<6u?i:i-6u]=addr(b);
        object(b,BUTTON_VTABLE_RVA,addr(g),button_names[i],1);
        children[b][0]=addr(t);ptr(b,0x908,addr(t));object(t,TEXT_VTABLE_RVA,addr(b),"label",0);
        caption(i,force_heap);
        if(i!=6u){require(read_candidate(addr(b),(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA,
                         &seed.found.button[i]),"button");seed.found.buttons[i]=1;}
        require(read_candidate(addr(t),(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA,
                    &seed.found.textbox_candidates[seed.found.textbox_candidate_count++]),"text");
    }
    object(25,WIDGET_VTABLE_RVA,0,"windows_layer",2);children[25][0]=addr(23);children[25][1]=addr(24);
    object(23,WINDOW_VTABLE_RVA,addr(25),"jomini_settings_window",0);word(23,0xD8,0x4018u);
    object(24,WINDOW_VTABLE_RVA,addr(25),"achievements_window",0);word(24,0xD8,0x24018u);
    require(read_candidate(addr(23),(uintptr_t)GetModuleHandleW(NULL)+WINDOW_VTABLE_RVA,&seed.found.settings),"settings");
    require(read_candidate(addr(24),(uintptr_t)GetModuleHandleW(NULL)+WINDOW_VTABLE_RVA,
                &seed.found.achievements_candidates[0]),"achievements");
    seed.found.settings_windows=1;seed.found.achievements_candidate_count=1;
    require(resolve_achievements_window(&seed.found),"resolve");
    require(read_candidate(addr(27),(uintptr_t)GetModuleHandleW(NULL)+WIDGET_VTABLE_RVA,
                &seed.found.tool_dialogs[0]),"tools");seed.found.tool_dialog_count=1;
    require(read_candidate(addr(0),(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA,&seed.found.panel),"panel");
    seed.found.panels=1;
    bound=seed;require(build_menu_from_found(&bound) && bound.count==10u,"bind");
    WCHAR labels[10][64];require(read_menu(&bound,labels)==CONTEXT_MENU,"read");
    for(unsigned i=0;i<10u;++i){WCHAR expected[64];
        require(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,label_texts[i],-1,expected,64)>0 &&
                    !wcscmp(labels[i],expected),"same_labels");}
    word(23,0xD8,0x4000u);require(read_menu(&bound,labels)==CONTEXT_BLOCKED,"blocked");word(23,0xD8,0x4018u);
    ptr(14,0xF0,addr(5));require(read_menu(&bound,labels)==CONTEXT_LOST,"foreign_parent");ptr(14,0xF0,addr(4));
    require(read_menu(&bound,labels)==CONTEXT_MENU,"restored");
}
static void operation(BOOL binding) {
    if(binding){Menu value=seed;require(build_menu_from_found(&value) && value.count==10u,"timed_bind");consumed+=value.count;}
    else{WCHAR labels[10][64];require(read_menu(&bound,labels)==CONTEXT_MENU,"timed_read");consumed+=(unsigned)labels[1][0];}
}
int main(int argc,char **argv) {
    unsigned iterations=argc>1?(unsigned)strtoul(argv[1],NULL,10):50u;
    require(argc==2 && iterations>=10u && iterations<=1000u,"arguments");
    LARGE_INTEGER frequency,start,end;require(QueryPerformanceFrequency(&frequency),"qpc");
    for(unsigned heap=0;heap<2u;++heap){setup(heap!=0u);
        for(unsigned phase=0;phase<2u;++phase){
            for(unsigned i=0;i<5u;++i)operation(phase!=0u);
            bench_reads=bench_bytes=bench_failed=0;bench_counting=TRUE;
            QueryPerformanceCounter(&start);
            for(unsigned i=0;i<iterations;++i)operation(phase!=0u);
            QueryPerformanceCounter(&end);bench_counting=FALSE;
            /* Legacy binding probes may return failed RPM while the complete
             * operation succeeds. Keep these attempts in the measured cost. */
            printf("{\"phase\":\"%s\",\"strings\":\"%s\",\"iterations\":%u,\"us_per_operation\":%.6f,"
                "\"reads_per_operation\":%.0f,\"bytes_per_operation\":%.0f,\"failed_reads\":%llu,"
                "\"root_snapshot\":false,\"labels_checked\":10,\"blocked_and_foreign_parent_checked\":true}\n",
                phase?"bind_from_found":"read_menu",heap?"all_heap":"natural_inline_heap",iterations,
                1000000.0*(double)(end.QuadPart-start.QuadPart)/(double)frequency.QuadPart/(double)iterations,
                (double)bench_reads/iterations,(double)bench_bytes/iterations,(unsigned long long)bench_failed);
        }
    }
    return consumed?0:3;
}
