/* Production content/parser/panel reader with synthetic layout services and
 * own-process vectors/UTF8 strings. No EU5, native calls, speech or user data. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#define BUTTON_VTABLE_RVA 0x631BF20u
#define TEXT_VTABLE_RVA 0x630BC60u
#define TESTER_ROW_VTABLE_RVA 0x630F7E0u
#define GetModuleHandleW(x) ((HMODULE)(uintptr_t)0x140000000ULL)
typedef struct LoadGameVector {uintptr_t array;int32_t capacity,count;} LoadGameVector;
typedef struct MgrNode {uintptr_t widget,vtable,parent,context,children;uint32_t capacity,count,flags;} MgrNode;
typedef struct MgrView {uintptr_t context,controller,window;unsigned state;uint16_t frame;} MgrView;
typedef struct MapDocument {BOOL loaded;} MapDocument;
enum {MGR_OPEN=2};
static MgrNode nodes[40];static uintptr_t children[40][5];static const WCHAR *text[40];
static unsigned char control[0x100],context[8],presets[2][32];static uintptr_t preset_vector[2];
static unsigned text_reads,preset_model_reads;static BOOL changing;
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {
    SIZE_T got=0;if(at==(uintptr_t)control+0x80u || at==(uintptr_t)control+0xC0u)++preset_model_reads;
    return ReadProcessMemory(GetCurrentProcess(),(const void *)at,out,size,&got) && got==size;
}
static BOOL ld_pointer(uintptr_t p){return p>=0x10000u && p<=0x7FFFFFFFFFFFULL && !(p&7u);}
static BOOL ld_vector(uintptr_t at,unsigned limit,unsigned stride,LoadGameVector *out) {
    LoadGameVector a={0},b={0};
    if(!read_exact(at,&a,sizeof(a)) || !read_exact(at,&b,sizeof(b)) || memcmp(&a,&b,sizeof(a)) ||
       a.count<0 || (unsigned)a.count>limit || a.capacity<a.count || a.capacity>4096 ||
       (a.count && (!ld_pointer(a.array) || a.array>UINTPTR_MAX-(uintptr_t)a.count*stride)))return FALSE;
    *out=a;return TRUE;
}
#include "pdx_string.inc"
static BOOL mgr_node(uintptr_t at,uintptr_t ctx,MgrNode *out) {
    for(unsigned i=0;i<40u;++i)if(at==(uintptr_t)&nodes[i] && nodes[i].context==ctx){*out=nodes[i];return TRUE;}
    return FALSE;
}
static BOOL mgr_view_snapshot(const MapDocument *unused,MgrView *out){(void)unused;(void)out;return FALSE;}
static BOOL mgr_view_same_identity(const MgrView *a,const MgrView *b){return !memcmp(a,b,sizeof(*a));}
static BOOL mpp_text_read(uintptr_t at,WCHAR *out,BOOL *empty) {
    for(unsigned i=0;i<40u;++i)if(at==(uintptr_t)&nodes[i] && text[i]) {
        const WCHAR *value=changing && (++text_reads&1u)?L"Inna treść":text[i];
        wcscpy(out,value);*empty=!value[0];return TRUE;
    }
    return FALSE;
}
#include "map_rules_content.inc"
#include "tooltip_document.c"
static MrcRoot root;
static MrcPanel output,zero;
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;printf("FAIL line=%u: %s\n",__LINE__,#x);}}while(0)
static void node(unsigned i,unsigned vt,unsigned count) {
    nodes[i]=(MgrNode){(uintptr_t)&nodes[i],(uintptr_t)GetModuleHandleW(NULL)+vt,0,(uintptr_t)context,(uintptr_t)children[i],count,count,0x4020u};
}
static void link(unsigned parent,unsigned slot,unsigned child) {children[parent][slot]=(uintptr_t)&nodes[child];nodes[child].parent=(uintptr_t)&nodes[parent];}
static void name_utf8(unsigned i,const char *name) {
    ZeroMemory(presets[i],sizeof(presets[i]));size_t n=strlen(name);memcpy(presets[i]+8u,name,n+1u);presets[i][23]=(unsigned char)n;
    preset_vector[i]=(uintptr_t)presets[i];
}
static void model(unsigned count,int32_t selected) {
    LoadGameVector vector={(uintptr_t)preset_vector,(int32_t)count,(int32_t)count};
    memcpy(control+0x80u,&vector,sizeof(vector));memcpy(control+0xC0u,&selected,4);
}
static void setup(void) {
    ZeroMemory(nodes,sizeof(nodes));ZeroMemory(children,sizeof(children));ZeroMemory(text,sizeof(text));
    ZeroMemory(control,sizeof(control));ZeroMemory(&root,sizeof(root));ZeroMemory(&output,sizeof(output));
    text_reads=preset_model_reads=0;changing=FALSE;
    node(0,0x630FE00u,5);node(1,0x630FE00u,3);link(0,0,1);
    node(2,0x6315CE8u,1);node(3,TESTER_ROW_VTABLE_RVA,2);link(1,0,2);link(2,0,3);
    node(4,0x6315CE8u,1);node(5,TESTER_ROW_VTABLE_RVA,3);node(6,0x630FE00u,3);link(3,0,4);link(4,0,5);link(5,2,6);
    node(7,TEXT_VTABLE_RVA,0);node(8,TEXT_VTABLE_RVA,0);link(6,0,7);link(6,1,8);text[7]=L"Ironman";text[8]=L"Wyłączone";
    node(10,0x6315CE8u,1);node(11,TESTER_ROW_VTABLE_RVA,3);node(12,0x630FE00u,2);link(3,1,10);link(10,0,11);link(11,0,12);
    node(13,TEXT_VTABLE_RVA,0);node(14,TEXT_VTABLE_RVA,0);link(12,0,13);link(12,1,14);text[13]=L"Osiągnięcia";text[14]=L"Włączone";
    node(15,0x6315CE8u,1);node(16,TESTER_ROW_VTABLE_RVA,2);link(1,1,15);link(15,0,16);
    node(17,0x656ECF8u,2);node(18,0x6315CE8u,2);node(19,TESTER_ROW_VTABLE_RVA,2);node(20,TESTER_ROW_VTABLE_RVA,2);
    link(16,0,17);link(17,1,18);link(18,1,19);link(19,0,20);node(21,TEXT_VTABLE_RVA,0);link(20,1,21);text[21]=L"Nie wybrano";
    node(23,BUTTON_VTABLE_RVA,2);node(24,TEXT_VTABLE_RVA,0);link(16,1,23);link(23,0,24);text[24]=L"Domyślne";
    node(26,0x6315CE8u,1);node(27,TESTER_ROW_VTABLE_RVA,2);link(1,2,26);link(26,0,27);
    node(28,BUTTON_VTABLE_RVA,2);node(29,TEXT_VTABLE_RVA,0);link(27,0,28);link(28,1,29);text[29]=L"Zapisz";
    node(30,BUTTON_VTABLE_RVA,2);node(31,TEXT_VTABLE_RVA,0);link(27,1,30);link(30,1,31);text[31]=L"Usuń";
    root.loaded=TRUE;root.view.controller=(uintptr_t)control;root.view.context=(uintptr_t)context;root.body[3]=nodes[0];
    name_utf8(0,"Zestaw A");name_utf8(1,"Zestaw B");model(0,-1);
}
static void refused(void){memset(&output,0xA5,sizeof(output));CHECK(!mrc_panel_snapshot(&root,&output));CHECK(!memcmp(&output,&zero,sizeof(output)));}
int main(void) {
    setup();CHECK(mrc_panel_snapshot(&root,&output));CHECK(output.loaded && output.count==6u && output.selected== -1);
    CHECK(!wcscmp(output.item[0].value,L"Wyłączone") && output.item[3].kind==MRC_RESET);
    setup();model(2,1);text[21]=L"Zestaw B";CHECK(mrc_panel_snapshot(&root,&output));CHECK(output.count==8u);
    CHECK(output.item[3].kind==MRC_PRESET && !wcscmp(output.item[3].name,L"Zestaw A") && !wcscmp(output.item[4].value,L"Wybrany"));
    setup();model(2,0);text[21]=L"Zestaw A";preset_vector[1]=preset_vector[0];refused();
    setup();model(2,2);refused();setup();model(0,-2);refused();setup();model(129,-1);refused();
    setup();model(2,0);text[21]=L"Niezgodne";refused();
    setup();model(2,0);text[21]=L"Zestaw A";presets[1][8]=0xFFu;refused();
    setup();nodes[21].parent=0;refused();setup();nodes[7].vtable++;refused();
    setup();nodes[13].context=0;refused();setup();nodes[7].flags|=8u;refused();
    setup();nodes[30].flags|=6u;nodes[31].flags|=2u;CHECK(mrc_panel_snapshot(&root,&output));CHECK(output.count==6u);
    setup();nodes[15].flags|=0x18u;nodes[26].flags|=0x18u;model(129,-2);
    CHECK(mrc_panel_snapshot(&root,&output));CHECK(output.count==2u && !preset_model_reads);
    setup();changing=TRUE;refused();
    setup();text[7]=L"";refused();WCHAR empty[16]=L"old";CHECK(mrc_text_mode((uintptr_t)&nodes[7],empty,16u,TRUE) && !empty[0]);
    WCHAR rich[512]=L"\x15TOOLTIP:DISEASE,bubonic_plague Dżuma\x15! i \x15TOOLTIP:SITUATION,black_death czarna śmierć\x15!.\n\x15italic Kolejny akapit\x15!";
    CHECK(mrc_plain(rich,512u));CHECK(!wcscmp(rich,L"Dżuma i czarna śmierć.\nKolejny akapit"));
    wcscpy(rich,L"\x15TOOLTIP:DISEASE,bubonic_plague Brak resetu");CHECK(!mrc_plain(rich,512u) && !rich[0]);
    wcscpy(rich,L"\x16unknown!");CHECK(!mrc_plain(rich,512u) && !rich[0]);
    printf("map_rules_panel: %u checks, %u failures; no game or private payloads\n",checks,failures);return failures?1:0;
}
