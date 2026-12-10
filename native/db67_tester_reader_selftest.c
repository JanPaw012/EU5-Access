/* Own-process graph only. No EU5, input, hooks, pipe, speech or native calls. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uintptr_t test_base=UINT64_C(0x140000000);static HANDLE test_process;
static BOOL test_raw(uintptr_t,void *,SIZE_T,SIZE_T *);
static BOOL WINAPI test_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got){(void)process;*got=0;return test_raw((uintptr_t)address,out,size,got);}
#define GetModuleHandleW(x) ((HMODULE)test_base)
#define ReadProcessMemory test_rpm
#define EU5ACCESS_READONLY_RESEARCH
#define EU5ACCESS_DB67_STAGE_CORE
#define EU5ACCESS_DB67_STAGE_SELFTEST
#include "db67_stage_profile.h"
#include "eu5access_inprocess.c"
#include "db67_stage.h"
#include "db67_stage_reader.inc"
#include "db67_tester_reader.inc"
/* Header also describes the separate actor/broker; this reader fixture cannot
 * execute either. Definitions satisfy the full translation-unit declarations. */
static BOOL s67_request_fresh(const S67Request *r,BOOL after){(void)r;(void)after;return FALSE;}
static BOOL s67_actor_post(HMODULE h,const S67Request *r){(void)h;(void)r;return FALSE;}
static BOOL s67_actor_poll(S67ActorResult *out){ZeroMemory(out,sizeof(*out));return FALSE;}
static BOOL s67_actor_pending(void){return FALSE;}
static void s67_actor_stop(void){}
static unsigned char fp_nodes[128][0xB00],fp_context[2][0x500],fp_names[128][64],fp_captions[128][64],fp_table[256],fp_private[256];
static uintptr_t fp_children[128][16];static unsigned fp_private_reads,fp_mutate,fp_checks,fp_caption_reads;
#define LP_CHECK(test) do{++fp_checks;if(!(test)){fprintf(stderr,"FAIL line=%u check=%s reason=%s\n",(unsigned)__LINE__,#test,"none");exit(1);}}while(0)
static uintptr_t fp_at(unsigned i){return (uintptr_t)fp_nodes[i];}
static void fp_u32(void *p,unsigned off,uint32_t n){memcpy((unsigned char *)p+off,&n,4);}
static void fp_u64(void *p,unsigned off,uintptr_t n){memcpy((unsigned char *)p+off,&n,8);}
static BOOL fp_overlap(uintptr_t a,SIZE_T n,uintptr_t b,SIZE_T m){return a<b+m && b<a+n;}
static BOOL fp_inside(uintptr_t a,SIZE_T n,const void *p,SIZE_T m){uintptr_t b=(uintptr_t)p;return a>=b && a-b<=m && n<=m-(a-b);}
static uintptr_t tr_mutation_at;static unsigned tr_mutation,tr_payload;
static BOOL test_raw(uintptr_t at,void *out,SIZE_T size,SIZE_T *got) {
    uint32_t registered=1558;uintptr_t method=test_base+0x9ED9710u;
    if(at==test_base+0xFBFBC74u && size==4){memcpy(out,&registered,4);*got=4;return TRUE;}
    if(at==test_base+0xCFA9F68u+0x10 && size==8){memcpy(out,&method,8);*got=8;return TRUE;}
    for(unsigned i=70;i<96;++i)if(fp_overlap(at,size,fp_at(i)+0x3C0,16) || fp_overlap(at,size,(uintptr_t)fp_captions[i],64))++tr_payload;
    static const unsigned private_nodes[]={32,34,35,36};
    for(unsigned i=22;i<=30;++i)if(fp_overlap(at,size,fp_at(i)+0x3C0,64) || fp_overlap(at,size,(uintptr_t)fp_captions[i],64))++fp_caption_reads;
    if(fp_overlap(at,size,(uintptr_t)fp_private,sizeof(fp_private))){++fp_private_reads;return FALSE;}
    for(unsigned i=0;i<4;++i)if(fp_overlap(at,size,fp_at(private_nodes[i])+0x3C0,64)){++fp_private_reads;return FALSE;}
    if(at==test_base+DB67_ROOT_TABLE_RVA && size==sizeof(fp_table)){memcpy(out,fp_table,size);*got=size;return TRUE;}
    if(!fp_inside(at,size,fp_nodes,sizeof(fp_nodes)) && !fp_inside(at,size,fp_context,sizeof(fp_context)) &&
       !fp_inside(at,size,fp_names,sizeof(fp_names)) && !fp_inside(at,size,fp_captions,sizeof(fp_captions)) &&
       !fp_inside(at,size,fp_children,sizeof(fp_children)))return FALSE;
    memcpy(out,(const void *)at,size);*got=size;
    if(tr_mutation && at==tr_mutation_at){*(unsigned char *)tr_mutation_at^=1;tr_mutation=0;}
    if(fp_mutate && at==fp_at(22)+0x3C0 && size==16 && fp_mutate++==2){fp_mutate=0;fp_nodes[22][0x3C0]='X';}
    return TRUE;
}
static void fp_string(unsigned i,unsigned offset,const char *text,BOOL caption) {
    size_t length=strlen(text);unsigned char *field=fp_nodes[i]+offset;
    memset(field,0,64);if(length<=14){memcpy(field,text,length+1);field[15]=(unsigned char)length;}
    else {unsigned char *payload=caption?fp_captions[i]:fp_names[i];memcpy(payload,text,length+1);fp_u64(field,0,(uintptr_t)payload);fp_u32(field,8,(uint32_t)length);fp_u32(field,12,0x80000040u);}
}
static void fp_object(unsigned i,unsigned type,int parent,unsigned context,const char *name) {
    fp_u64(fp_nodes[i],0,test_base+type);fp_u64(fp_nodes[i],0xF0,parent<0?0:fp_at((unsigned)parent));
    fp_u64(fp_nodes[i],0xE0,(uintptr_t)fp_context[context]);fp_u32(fp_nodes[i],0xD8,0x4020);
    float alpha[2]={1.0f,1.0f};memcpy(fp_nodes[i]+0x110,alpha,8);fp_u64(fp_nodes[i],0xF8,(uintptr_t)fp_children[i]);fp_u32(fp_nodes[i],0x100,16);fp_string(i,0x198,name,FALSE);
}
static void fp_link(unsigned parent,unsigned child) {
    uint32_t count=0;memcpy(&count,fp_nodes[parent]+0x104,4);if(count==16)abort();fp_children[parent][count++]=fp_at(child);fp_u32(fp_nodes[parent],0x104,count);
}
static void fp_setup(void) {
    test_base=UINT64_C(0x140000000);test_process=(HANDLE)(uintptr_t)1;
    ZeroMemory(fp_nodes,sizeof(fp_nodes));ZeroMemory(fp_context,sizeof(fp_context));ZeroMemory(fp_names,sizeof(fp_names));
    ZeroMemory(fp_captions,sizeof(fp_captions));ZeroMemory(fp_table,sizeof(fp_table));ZeroMemory(fp_children,sizeof(fp_children));
    memset(fp_private,0xA5,sizeof(fp_private));fp_private_reads=fp_mutate=fp_caption_reads=0;
    fp_object(0,DB67_VT_WIDGET_RVA,-1,0,"_root_");fp_object(1,DB67_VT_WIDGET_RVA,0,0,"_tools_dialog_");
    fp_object(2,DB67_VT_WIDGET_RVA,0,0,"_layer_");fp_object(3,DB67_VT_UBER_WIDGET_RVA,2,0,"mainmenu_panel");
    fp_object(4,DB67_VT_WIDGET_RVA,0,0,"windows_layer");fp_object(5,DB67_VT_WINDOW_RVA,4,0,"jomini_settings_window");
    fp_object(6,DB67_VT_WINDOW_RVA,4,0,"achievements_window");
    fp_object(7,DB67_VT_WIDGET_RVA,-1,1,"_root_");fp_object(8,DB67_VT_WIDGET_RVA,7,1,"_tools_dialog_");
    fp_object(9,DB67_VT_WIDGET_RVA,7,1,"windows_layer");fp_object(10,DB67_VT_WINDOW_RVA,9,1,"achievements_window");
    fp_object(11,DB67_VT_VBOX_RVA,3,0,"");fp_object(12,DB67_VT_HBOX_RVA,3,0,"");
    fp_link(0,1);fp_link(0,2);fp_link(0,4);fp_link(2,3);fp_link(4,5);fp_link(4,6);
    fp_link(7,8);fp_link(7,9);fp_link(9,10);fp_link(3,11);fp_link(3,12);
    for(unsigned id=1;id<10;++id) {
        unsigned button=id+12,text=id+21,parent=id<6?11:12;
        fp_object(button,DB67_VT_BUTTON_RVA,(int)parent,0,button_names[id]?button_names[id]:"");fp_link(parent,button);
        fp_object(text,DB67_VT_TEXT_RVA,(int)button,0,"");fp_link(button,text);fp_string(text,0x3C0,label_texts[id],TRUE);
    }
    fp_object(31,DB67_VT_BUTTON_RVA,11,0,"continue_button");fp_object(32,DB67_VT_TEXT_RVA,31,0,"");fp_link(11,31);fp_link(31,32);
    fp_object(33,DB67_VT_BUTTON_RVA,3,0,"login_button");fp_object(34,DB67_VT_TEXT_RVA,33,0,"");fp_link(3,33);fp_link(33,34);
    fp_object(35,DB67_VT_TEXT_RVA,3,0,"profile_text");fp_object(36,DB67_VT_TEXT_RVA,3,0,"news_text");fp_link(3,35);fp_link(3,36);
    for(unsigned i=32;i<=36;++i){fp_u64(fp_nodes[i],0x3C0,(uintptr_t)fp_private);fp_u32(fp_nodes[i],0x3C8,24);fp_u32(fp_nodes[i],0x3CC,0x80000100u);}
    fp_u32(fp_nodes[5],0xD8,0x204018);fp_u32(fp_nodes[6],0xD8,0x224018);fp_u32(fp_nodes[10],0xD8,0x224018);
    fp_u64(fp_context[0],0xD8,fp_at(0));fp_u64(fp_context[1],0xD8,fp_at(7));
    fp_u64(fp_table,0,(uintptr_t)fp_context[0]);fp_table[8]=1;fp_u64(fp_table,16,(uintptr_t)fp_context[1]);fp_table[24]=1;
}

static void fp_stage_setup(BOOL opened) {
    fp_setup();
    fp_object(37,DB67_VT_UBER_WIDGET_RVA,2,0,"JominiFrontEndCreditsView");fp_link(2,37);
    fp_object(38,DB67_VT_UBER_WIDGET_RVA,37,0,"mainmenu_load");fp_link(37,38);
    fp_object(39,DB67_VT_UBER_WIDGET_RVA,38,0,"");fp_link(38,39);
    fp_object(40,DB67_VT_VBOX_RVA,39,0,"");fp_link(39,40);
    fp_object(41,DB67_VT_HBOX_RVA,40,0,"");fp_link(40,41);
    fp_object(42,DB67_VT_BUTTON_RVA,41,0,"");fp_link(41,42);
    fp_object(43,DB67_VT_BUTTON_RVA,42,0,"back_button");fp_link(42,43);
    fp_object(44,DB67_VT_TEXT_RVA,42,0,"");fp_link(42,44);fp_string(44,0x3C0,"Wstecz",TRUE);
    fp_object(45,DB67_VT_UBER_WIDGET_RVA,2,0,"JominiCreditsWindow");fp_link(2,45);
    fp_object(54,DB67_VT_WIDGET_RVA,-1,0,"_tooltip_root_");fp_u64(fp_context[0],0xE0,fp_at(54));
    fp_object(55,DB67_VT_WIDGET_RVA,-1,1,"_tooltip_root_");fp_u64(fp_context[1],0xE0,fp_at(55));
    for(unsigned i=0;i<2;++i){unsigned button=i?42:20,manager=i?48:46,model=i?49:47;
        fp_u64(fp_nodes[button],0x9F8,fp_at(manager));fp_u64(fp_nodes[manager],0x88,fp_at(model));
        fp_u64(fp_nodes[model],0,test_base+0xCCEE658);fp_u64(fp_nodes[model],0x10,fp_at(button));
    }
    fp_u32(fp_nodes[37],0xD8,opened?0x206020:0x206038);fp_u32(fp_nodes[45],0xD8,opened?0x206000:0x206018);
    if(!opened){float alpha[2]={0.0f,1.0f};memcpy(fp_nodes[37]+0x110,alpha,8);}
}
static BOOL fp_zero(const void *ptr,SIZE_T bytes){const unsigned char *p=ptr;for(SIZE_T i=0;i<bytes;++i)if(p[i])return FALSE;return TRUE;}
static void fp_target_refused(const S67Snapshot *snapshot,unsigned op) {
    S67Target target;memset(&target,0xA5,sizeof(target));LP_CHECK(!s67_prepare_target(snapshot,op,&target));LP_CHECK(fp_zero(&target,sizeof(target)));LP_CHECK(!fp_private_reads);
}

static Menu tr_menu;
static void tr_setup(void){
    fp_setup();tr_mutation=tr_payload=0;tr_mutation_at=0;
    const unsigned types[26]={DB67_VT_WINDOW_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,0xCCF8168,DB67_VT_BUTTON_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_VBOX_RVA,DB67_VT_VBOX_RVA,DB67_VT_HBOX_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_BUTTON_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_HBOX_RVA,DB67_VT_HBOX_RVA,DB67_VT_TEXT_RVA,DB67_VT_TEXT_RVA,0xCCF8168,0xCCF8168,0xCCF8168,DB67_VT_TEXT_RVA};
    const unsigned parents[26]={0,0,0,1,1,2,2,5,6,6,7,8,8,9,10,10,10,10,10,11,13,18,19,19,19,19};
    for(unsigned i=0;i<26;++i){unsigned parent=i?70+parents[i]:1;fp_object(70+i,types[i],(int)parent,0,i==11?"contents":"");fp_link(parent,70+i);}
    fp_string(91,0x3C0,"Tester sprz\xc4\x99tu",TRUE);fp_string(90,0x3C0,"OK",TRUE);
    fp_string(95,0x3C0,"Znaleziono nast\xc4\x99puj\xc4\x85" "ce b\xc5\x82\xc4\x99" "dy: Niski RAM.",TRUE);
    fp_u64(fp_nodes[83],0x900,fp_at(90));
    fp_children[111][0]=fp_at(70);fp_u64(fp_context[0],0x2F0,(uintptr_t)fp_children[111]);fp_u32(fp_context[0],0x2F8,1);fp_u32(fp_context[0],0x2FC,1);
    fp_u64(fp_nodes[79],0x1B0,fp_at(100));fp_u32(fp_nodes[79],0x1BC,3);
    fp_nodes[100][4]=1;fp_u64(fp_nodes[100],8,test_base+0xF556070u);fp_u64(fp_nodes[100],16,test_base+0xF556070u);fp_u64(fp_nodes[100],24,fp_at(102));
    fp_u64(fp_nodes[102],0x90,fp_at(103));fp_u32(fp_nodes[102],0x98,1);fp_u32(fp_nodes[102],0x9C,1);
    fp_u64(fp_nodes[103],0,fp_at(83));fp_u64(fp_nodes[103],8,fp_at(104));fp_nodes[103][0x38]=1;fp_u32(fp_nodes[103],0x40,1558);
    fp_string(104,0,"OK",FALSE);fp_u64(fp_nodes[104],0x48,fp_at(105));
    fp_u64(fp_nodes[105],0,test_base+0xCFA9F68u);fp_u64(fp_nodes[105],8,fp_at(70));
    fp_object(96,DB67_VT_WIDGET_RVA,-1,0,"_tooltip_root_");fp_u64(fp_context[0],0xE0,fp_at(96));
    fp_object(97,DB67_VT_WIDGET_RVA,-1,1,"_tooltip_root_");fp_u64(fp_context[1],0xE0,fp_at(97));
    fp_object(98,DB67_VT_UBER_WIDGET_RVA,96,0,"");fp_link(96,98);fp_u32(fp_nodes[98],0xD8,0x4018);
    fp_object(99,DB67_VT_UBER_WIDGET_RVA,97,1,"");fp_link(97,99);fp_u32(fp_nodes[99],0xD8,0x4010);
    S67Graph *g=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*g));LP_CHECK(g && s67r_discover(g));
    tr_menu=g->menu;tr_menu.root_snapshot=TRUE;tr_menu.panel=tr_menu.found.panel.address;HeapFree(GetProcessHeap(),0,g);
    tr_payload=0;
}
static void tr_refused(BOOL before_payload){S67Tester t;memset(&t,0xA5,sizeof(t));LP_CHECK(!s67t_read(&tr_menu,&t));LP_CHECK(fp_zero(&t,sizeof(t)));LP_CHECK(!fp_private_reads);if(before_payload)LP_CHECK(!tr_payload);}
static void tr_bind_refused(void){S67Tester t;S67TesterBinding b;LP_CHECK(s67t_read(&tr_menu,&t));memset(&b,0xA5,sizeof(b));LP_CHECK(!s67t_binding(&t,&b));LP_CHECK(fp_zero(&b,sizeof(b)));LP_CHECK(!fp_private_reads);}
int main(void){
    S67Tester t,repeat;S67TesterBinding b;tr_setup();LP_CHECK(s67t_read(&tr_menu,&t));LP_CHECK(t.depth==8 && t.chain[5].address==t.text.window);
    LP_CHECK(s67t_binding(&t,&b) && b.callback==fp_at(105));LP_CHECK(s67t_input_context(&tr_menu,&t));
    LP_CHECK(s67t_read(&tr_menu,&repeat) && s67t_same(&t,&repeat));
    LP_CHECK(t.special[0]==fp_at(96) && t.special[1]==fp_at(97)); /* nonempty roots admitted, never assumed unobstructed */
    tr_setup();fp_u64(fp_nodes[96],0xE0,(uintptr_t)fp_context[1]);tr_refused(TRUE);
    tr_setup();fp_u64(fp_nodes[97],0xF0,fp_at(0));tr_refused(TRUE);
    tr_setup();fp_u64(fp_context[0],0xE0,fp_at(35));tr_refused(TRUE);
    tr_setup();fp_object(120,DB67_VT_TEXT_RVA,98,0,"");fp_link(98,120);fp_u64(fp_nodes[120],0x3C0,(uintptr_t)fp_private);
    LP_CHECK(s67t_read(&tr_menu,&t));LP_CHECK(!fp_private_reads); /* no tooltip text in public reader */
    for(unsigned i=0;i<26;++i){tr_setup();fp_u64(fp_nodes[70+i],0xE0,(uintptr_t)fp_context[1]);tr_refused(TRUE);}
    for(unsigned i=0;i<26;++i){tr_setup();fp_u64(fp_nodes[70+i],0xF0,fp_at(7));tr_refused(TRUE);}
    for(unsigned i=0;i<26;++i){tr_setup();fp_u64(fp_nodes[70+i],0,test_base+0x1234);tr_refused(TRUE);}
    tr_setup();fp_children[70][1]=fp_children[70][0];tr_refused(TRUE);
    tr_setup();fp_u32(fp_nodes[83],0x104,2);tr_refused(TRUE);
    tr_setup();fp_u64(fp_nodes[83],0x900,fp_at(35));tr_refused(TRUE);
    tr_setup();fp_nodes[91][0x3CF]=15;tr_refused(FALSE);
    tr_setup();fp_string(91,0x3C0,"Other dialog",TRUE);tr_refused(FALSE);
    tr_setup();fp_string(95,0x3C0,"Unrecognized warning",TRUE);tr_refused(FALSE);
    tr_setup();fp_string(90,0x3C0,"Cancel",TRUE);tr_refused(FALSE);
    tr_setup();tr_mutation_at=fp_at(91)+0x3C0;tr_mutation=1;tr_refused(FALSE);
    tr_setup();fp_u32(fp_context[0],0x314,1);tr_refused(TRUE);
    tr_setup();fp_children[111][0]=fp_at(5);tr_refused(TRUE);
    tr_setup();fp_u32(fp_context[1],0x2FC,1);tr_refused(TRUE);
    tr_setup();fp_u64(fp_context[0],0x118,(uintptr_t)fp_private);LP_CHECK(s67t_read(&tr_menu,&t));
    RdsScope *scope=rds_begin();LP_CHECK(scope);LP_CHECK(!rds_finish(scope,s67t_input_context(&tr_menu,&t)));LP_CHECK(!fp_private_reads);
    tr_setup();fp_u64(fp_context[0],0x118,fp_at(95));LP_CHECK(s67t_read(&tr_menu,&t));scope=rds_begin();LP_CHECK(rds_finish(scope,s67t_input_context(&tr_menu,&t)));
    tr_setup();fp_u64(fp_nodes[100],16,test_base+0x1234);tr_bind_refused();
    tr_setup();memcpy(fp_nodes[100]+56,fp_nodes[100],56);tr_bind_refused();
    tr_setup();fp_u32(fp_nodes[102],0x9C,2);tr_bind_refused();
    tr_setup();fp_u64(fp_nodes[103],0,fp_at(74));tr_bind_refused();
    tr_setup();fp_nodes[103][0x38]=2;tr_bind_refused();
    tr_setup();fp_u32(fp_nodes[103],0x40,1559);tr_bind_refused();
    tr_setup();fp_nodes[104][0]='X';tr_bind_refused();
    tr_setup();fp_u64(fp_nodes[105],0,test_base+0x1234);tr_bind_refused();
    tr_setup();fp_u64(fp_nodes[105],8,fp_at(5));tr_bind_refused();
    tr_setup();fp_u64(fp_nodes[105],0x48,(uintptr_t)fp_private);tr_bind_refused();
    tr_setup();LP_CHECK(s67t_read(&tr_menu,&t));tr_mutation_at=fp_at(105)+8;tr_mutation=1;LP_CHECK(!s67t_binding(&t,&b));LP_CHECK(fp_zero(&b,sizeof(b)));
    tr_setup();LP_CHECK(s67t_read(&tr_menu,&t));fp_u32(fp_nodes[1],0x104,0);fp_u32(fp_context[0],0x2FC,0);fp_u64(fp_nodes[70],0,0);
    scope=rds_begin();LP_CHECK(rds_finish(scope,s67t_context(&tr_menu,&t,FALSE))); /* no closed-object dereference */
    LP_CHECK(!fp_private_reads);
    printf("PASS db67_tester_reader checks=%u game_calls=0 private_payload_reads=0 text_logged=0 game_start=0 installed=0\n",fp_checks);return 0;
}
