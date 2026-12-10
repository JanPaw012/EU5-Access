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
static BOOL test_raw(uintptr_t at,void *out,SIZE_T size,SIZE_T *got) {
    static const unsigned private_nodes[]={32,34,35,36};
    for(unsigned i=22;i<=30;++i)if(fp_overlap(at,size,fp_at(i)+0x3C0,64) || fp_overlap(at,size,(uintptr_t)fp_captions[i],64))++fp_caption_reads;
    if(fp_overlap(at,size,(uintptr_t)fp_private,sizeof(fp_private))){++fp_private_reads;return FALSE;}
    for(unsigned i=0;i<4;++i)if(fp_overlap(at,size,fp_at(private_nodes[i])+0x3C0,64)){++fp_private_reads;return FALSE;}
    if(at==test_base+DB67_ROOT_TABLE_RVA && size==sizeof(fp_table)){memcpy(out,fp_table,size);*got=size;return TRUE;}
    if(!fp_inside(at,size,fp_nodes,sizeof(fp_nodes)) && !fp_inside(at,size,fp_context,sizeof(fp_context)) &&
       !fp_inside(at,size,fp_names,sizeof(fp_names)) && !fp_inside(at,size,fp_captions,sizeof(fp_captions)) &&
       !fp_inside(at,size,fp_children,sizeof(fp_children)))return FALSE;
    memcpy(out,(const void *)at,size);*got=size;
    if(fp_mutate==100 && at==fp_at(82)+0x3C0 && size==16){fp_mutate=0;fp_u64(fp_nodes[82],0xE0,(uintptr_t)fp_context[1]);}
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
int main(void) {
    S67Snapshot snapshot;S67Target target,current;S67Surface surface;S67Request request={0};WCHAR labels[MENU_COUNT][64];
    (void)s67_request_fresh;(void)s67_actor_post;(void)s67_actor_poll;(void)s67_actor_pending;(void)s67_actor_stop;
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));LP_CHECK(snapshot.menu_context==CONTEXT_MENU && snapshot.menu.count==9);
    LP_CHECK(snapshot.surface.view.state==S67_HIDDEN && snapshot.surface.document.state==S67_HIDDEN);
    for(unsigned i=1;i<10;++i)LP_CHECK(snapshot.labels[i][0]);LP_CHECK(!snapshot.labels[0][0] && !fp_private_reads);
    LP_CHECK(s67_prepare_target(&snapshot,8,&target));LP_CHECK(target.entry_id==8 && target.button==fp_at(20) && target.textbox==fp_at(29));
    LP_CHECK(target.chain[0].address==target.textbox && target.chain[1].address==target.button && !target.inner);
    request.operation=8;request.menu=snapshot.menu;request.before=snapshot.surface;request.target=target;
    LP_CHECK(s67_target_current(&request,&current));LP_CHECK(s67r_target_equal(&target,&current));
    request.target.chain[1].parent++;LP_CHECK(!s67_target_current(&request,&current));LP_CHECK(fp_zero(&current,sizeof(current)));
    fp_target_refused(&snapshot,16);fp_target_refused(&snapshot,1);
    fp_stage_setup(TRUE);LP_CHECK(s67_discover(&snapshot));LP_CHECK(snapshot.surface.view.state==S67_SHOWN && snapshot.surface.document.state==S67_SHOWN);
    LP_CHECK(s67_prepare_target(&snapshot,16,&target));LP_CHECK(target.depth==9 && target.inner==fp_at(43) && target.button==fp_at(42) && target.textbox==fp_at(44));
    request=(S67Request){.operation=16,.menu=snapshot.menu,.before=snapshot.surface,.target=target};
    LP_CHECK(s67_target_current(&request,&current));fp_target_refused(&snapshot,8);
    fp_u32(fp_nodes[37],0xD8,0x206038);LP_CHECK(s67_surface_read(&snapshot.menu,&surface));LP_CHECK(surface.view.state==S67_HIDDEN && surface.document.state==S67_SHOWN);
    LP_CHECK(!s67_target_current(&request,&current));LP_CHECK(fp_zero(&current,sizeof(current)));fp_target_refused(&snapshot,16);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u32(fp_nodes[5],0xD8,0x204000);
    memset(labels,0xA5,sizeof(labels));LP_CHECK(s67_read_menu(&snapshot.menu,labels)==CONTEXT_BLOCKED);LP_CHECK(fp_zero(labels,sizeof(labels)));
    LP_CHECK(s67_discover(&snapshot));LP_CHECK(snapshot.menu_context==CONTEXT_BLOCKED && fp_zero(snapshot.labels,sizeof(snapshot.labels)));
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));snapshot.menu.order[0]=0;
    memset(labels,0xA5,sizeof(labels));LP_CHECK(s67_read_menu(&snapshot.menu,labels)==CONTEXT_LOST);LP_CHECK(fp_zero(labels,sizeof(labels)));LP_CHECK(!fp_private_reads);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));snapshot.menu.found.textbox[1].address=fp_at(35);
    LP_CHECK(s67_read_menu(&snapshot.menu,labels)==CONTEXT_LOST);LP_CHECK(!fp_private_reads && fp_zero(labels,sizeof(labels)));
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));snapshot.menu.depths[1]=33;LP_CHECK(s67_read_menu(&snapshot.menu,labels)==CONTEXT_LOST);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_table[24]=0;LP_CHECK(s67_read_menu(&snapshot.menu,labels)==CONTEXT_LOST);
    fp_stage_setup(FALSE);fp_u64(fp_table,32,(uintptr_t)fp_private);LP_CHECK(s67_discover(&snapshot));LP_CHECK(!fp_private_reads);
    fp_stage_setup(FALSE);fp_string(20,0x198,"settings_button",FALSE);LP_CHECK(!s67_discover(&snapshot));LP_CHECK(fp_zero(&snapshot,sizeof(snapshot)));
    fp_stage_setup(FALSE);fp_object(50,DB67_VT_TEXT_RVA,13,0,"");fp_link(13,50);fp_string(50,0x3C0,"Extra",TRUE);
    LP_CHECK(!s67_discover(&snapshot));LP_CHECK(fp_zero(&snapshot,sizeof(snapshot)));LP_CHECK(fp_caption_reads==0 && !fp_private_reads);
    fp_stage_setup(FALSE);fp_string(22,0x3C0,"New game",TRUE);LP_CHECK(!s67_discover(&snapshot));LP_CHECK(fp_zero(&snapshot,sizeof(snapshot)));
    fp_stage_setup(FALSE);fp_nodes[22][0x3CF]=15;LP_CHECK(!s67_discover(&snapshot));LP_CHECK(fp_zero(&snapshot,sizeof(snapshot)));
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u32(fp_context[0],0x2FC,1);fp_target_refused(&snapshot,8);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u32(fp_context[1],0x1CC,1);fp_target_refused(&snapshot,8);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u64(fp_context[0],0x118,(uintptr_t)fp_private);fp_target_refused(&snapshot,8);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u64(fp_context[1],0x130,(uintptr_t)fp_private);fp_target_refused(&snapshot,8);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u64(fp_context[0],0x118,fp_at(13));LP_CHECK(s67_prepare_target(&snapshot,8,&target));
    fp_stage_setup(TRUE);LP_CHECK(s67_discover(&snapshot));fp_u64(fp_context[0],0x120,fp_at(43));LP_CHECK(s67_prepare_target(&snapshot,16,&target));
    fp_stage_setup(TRUE);LP_CHECK(s67_discover(&snapshot));fp_u64(fp_context[0],0x120,fp_at(20));fp_target_refused(&snapshot,16);
    fp_stage_setup(TRUE);LP_CHECK(s67_discover(&snapshot));fp_u64(fp_nodes[43],0xE0,(uintptr_t)fp_context[1]);fp_target_refused(&snapshot,16);
    fp_stage_setup(TRUE);LP_CHECK(s67_discover(&snapshot));fp_string(43,0x198,"other_button",FALSE);fp_target_refused(&snapshot,16);
    fp_stage_setup(TRUE);LP_CHECK(s67_discover(&snapshot));fp_u32(fp_nodes[43],0xD8,0x4022);fp_target_refused(&snapshot,16);
    fp_stage_setup(TRUE);LP_CHECK(s67_discover(&snapshot));fp_string(44,0x3C0,"Different",TRUE);fp_target_refused(&snapshot,16);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u64(fp_nodes[47],0x10,fp_at(42));fp_target_refused(&snapshot,8);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u64(fp_nodes[46],0x10,fp_at(49));fp_target_refused(&snapshot,8);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u32(fp_nodes[20],0xD8,0x4022);fp_target_refused(&snapshot,8);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));float half=0.5f;memcpy(fp_nodes[20]+0x110,&half,4);fp_target_refused(&snapshot,8);
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_mutate=1;memset(labels,0xA5,sizeof(labels));
    LP_CHECK(s67_read_menu(&snapshot.menu,labels)==CONTEXT_LOST);LP_CHECK(fp_zero(labels,sizeof(labels)));LP_CHECK(!fp_private_reads);
    fp_stage_setup(FALSE);fp_string(37,0x198,"other_surface",FALSE);LP_CHECK(s67_discover(&snapshot));LP_CHECK(snapshot.surface.view.state==S67_ABSENT);
    fp_stage_setup(FALSE);fp_string(45,0x198,"JominiFrontEndCreditsView",FALSE);LP_CHECK(!s67_discover(&snapshot));LP_CHECK(fp_zero(&snapshot,sizeof(snapshot)));
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));Link geometry[32];unsigned geometry_depth=0;
    RdsScope *geometry_scope=rds_begin();LP_CHECK(geometry_scope);
    LP_CHECK(s67r_geometry_chain(&snapshot.menu,fp_at(54),geometry,&geometry_depth) && geometry_depth==1 && !geometry[0].parent);
    LP_CHECK(rds_finish(geometry_scope,TRUE));
    geometry_scope=rds_begin();LP_CHECK(s67r_geometry_chain(&snapshot.menu,fp_at(55),geometry,&geometry_depth) && geometry_depth==1);LP_CHECK(rds_finish(geometry_scope,TRUE));
    geometry_scope=rds_begin();LP_CHECK(s67r_geometry_chain(&snapshot.menu,fp_at(20),geometry,&geometry_depth) && geometry_depth==5);LP_CHECK(rds_finish(geometry_scope,TRUE));
    fp_u64(fp_nodes[54],0xF0,fp_at(0));geometry_scope=rds_begin();LP_CHECK(!s67r_geometry_chain(&snapshot.menu,fp_at(54),geometry,&geometry_depth));LP_CHECK(!geometry_depth);LP_CHECK(!rds_finish(geometry_scope,FALSE));
    fp_stage_setup(FALSE);LP_CHECK(s67_discover(&snapshot));fp_u64(fp_nodes[55],0xE0,(uintptr_t)fp_context[0]);
    geometry_scope=rds_begin();LP_CHECK(!s67r_geometry_chain(&snapshot.menu,fp_at(55),geometry,&geometry_depth));LP_CHECK(!rds_finish(geometry_scope,FALSE));
    fp_stage_setup(TRUE);fp_object(56,DB67_VT_UBER_WIDGET_RVA,54,0,"");fp_link(54,56);fp_u32(fp_nodes[56],0xD8,0x204000);
    fp_u64(fp_context[0],0x1C0,fp_at(57));fp_u32(fp_context[0],0x1C8,1);fp_u32(fp_context[0],0x1CC,1);
    fp_u64(fp_nodes[57],0,fp_at(56));fp_u64(fp_nodes[57],8,fp_at(42));fp_nodes[57][16]=1;
    LP_CHECK(s67_discover(&snapshot));LP_CHECK(s67_prepare_target(&snapshot,16,&target));LP_CHECK(!fp_private_reads);
    fp_u64(fp_nodes[57],8,(uintptr_t)fp_private);fp_target_refused(&snapshot,16);
    fp_u64(fp_nodes[57],8,fp_at(42));fp_nodes[57][16]=0;fp_target_refused(&snapshot,16);
    fp_nodes[57][16]=1;fp_u64(fp_nodes[56],0xE0,(uintptr_t)fp_context[1]);fp_target_refused(&snapshot,16);
    fp_u64(fp_nodes[56],0xE0,(uintptr_t)fp_context[0]);fp_u64(fp_nodes[56],0xF0,fp_at(0));fp_target_refused(&snapshot,16);
    fp_u64(fp_nodes[56],0xF0,fp_at(54));fp_u32(fp_context[0],0x1CC,2);fp_target_refused(&snapshot,16);
    fp_u32(fp_context[0],0x1CC,1);fp_u32(fp_context[0],0x2FC,1);fp_target_refused(&snapshot,16);
    printf("PASS db67_stage_reader checks=%u private_payload_reads=0 id0_payload_reads=0 game_calls=0 hooks=0 input=0\n",fp_checks);return 0;
}
