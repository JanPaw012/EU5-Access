/* Synthetic preset literals, registry and typed settings. No EU5, SDK,
 * native setters, input, speech or configuration. Parent runs one chosen pass. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,fixture_registry;
static uintptr_t fixture_method=0x10000000u+0x36CCF10u;
static uintptr_t change_address;static unsigned change_reads,change_after;
static SIZE_T change_size;static unsigned char change_value[8];
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    if(size==8 && (uintptr_t)address==fixture_base+0x8350120u) {
        memcpy(out,&fixture_registry,8);*got=8;return TRUE;
    }
    if(size==8 && (uintptr_t)address==fixture_base+0x65C0828u+0x80u) {
        memcpy(out,&fixture_method,8);*got=8;return TRUE;
    }
    BOOL ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && (uintptr_t)address==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#include "eu5access_inprocess.c"
#include "settings_content.inc"
#include "settings_preset.inc"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned checks;
#define CHECK(x) do { ++checks;if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1); } } while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t value) { memcpy(a+off,&value,8); }
static void word(unsigned char *a,unsigned off,uint32_t value) { memcpy(a+off,&value,4); }
static void vec(unsigned char *a,unsigned off,uintptr_t value,unsigned count) {
    ptr(a,off,value);word(a,off+8,count);word(a,off+12,count);
}
static void variant(unsigned char *a,unsigned off,unsigned descriptor,uint32_t value) {
    ptr(a,off,fixture_base+descriptor);ptr(a,off+8,value);
}
static BOOL zeroed(const void *a,size_t size) {
    const unsigned char *bytes=a;for(size_t i=0;i<size;++i) if(bytes[i]) return FALSE;return TRUE;
}
static const char bool_yes[]="{\n\tversion=0\n\tenabled=yes\n}";
static const char bool_no[]="{\n\tversion=0\n\tenabled=no\n}";
static const char enum_medium[]="{\n\tversion=0\n\tvalue=\"medium\"\n}";
static const char enum_high[]="{\n\tversion=0\n\tvalue=\"high\"\n}";
static const char resolution[]="{\n\tversion=0\n\tvalue=\"1920x1080\"\n}";
static unsigned char window[0x420],data[0x110],record[64],model[0xB0],page[0x48],group[0x60];
static unsigned char entries[4][0x50],setting[4][0x1C0],presets[3][0x40],deps[3][0x98];
static unsigned char ownkeys[4][3][16],registry[0x40],category[2][0x30];
static uintptr_t page_ptr[1],group_ptr[1],entry_ptr[4],targets[4],categories[2],registered[4];
static unsigned condition_calls;static BOOL condition_result=TRUE,condition_ok=TRUE;
static BOOL fixture_condition(void *context,uintptr_t condition,uintptr_t expected,BOOL *matches) {
    (void)context;++condition_calls;
    if(condition!=(uintptr_t)deps[1]+0x38 || expected!=(uintptr_t)setting[3] || !matches) return FALSE;
    *matches=condition_result;return condition_ok;
}
static void make_setting(unsigned n,unsigned vt,const char *key,const char *label,unsigned event,unsigned bits) {
    ptr(setting[n],0,fixture_base+vt);fixture_pdx(setting[n]+0x78,key);fixture_pdx(setting[n]+0x88,label);
    setting[n][0xB0]=(unsigned char)event;
    unsigned descriptor=vt==0x65C01A8u?0x75C4980u:0x75C4750u;
    variant(setting[n],0x100,descriptor,bits);variant(setting[n],0xE8,descriptor,bits);
}
static void make_dep(unsigned n,const char *key,const char *bytes) {
    fixture_pdx(deps[n],key);fixture_pdx(deps[n]+0x10,"Graphics");
    vec(deps[n],0x20,(uintptr_t)bytes,(unsigned)strlen(bytes));
}
static void fixture(SettingsDocument *doc,SettingsItem *item) {
    ZeroMemory(window,sizeof(window));ZeroMemory(data,sizeof(data));ZeroMemory(record,sizeof(record));
    ZeroMemory(model,sizeof(model));ZeroMemory(page,sizeof(page));ZeroMemory(group,sizeof(group));
    ZeroMemory(entries,sizeof(entries));ZeroMemory(setting,sizeof(setting));ZeroMemory(presets,sizeof(presets));
    ZeroMemory(deps,sizeof(deps));ZeroMemory(ownkeys,sizeof(ownkeys));ZeroMemory(registry,sizeof(registry));
    ZeroMemory(category,sizeof(category));ZeroMemory(doc,sizeof(*doc));ZeroMemory(item,sizeof(*item));
    fixture_method=fixture_base+0x36CCF10u;change_address=0;condition_calls=0;condition_result=TRUE;condition_ok=TRUE;
    ptr(window,0,fixture_base+WINDOW_VTABLE_RVA);strcpy((char *)window+0x198,"jomini_settings_window");
    ptr(window,0xE8,(uintptr_t)data);vec(data,0x90,(uintptr_t)record,1);
    ptr(record,0,(uintptr_t)model);record[0x30]=1;word(record,0x38,1491);record[0x3C]=1;
    ptr(model,0,fixture_base+0x650F480u);ptr(model,0x10,fixture_base+0x650ED88u);ptr(model,0x28,(uintptr_t)window);
    page_ptr[0]=(uintptr_t)page;group_ptr[0]=(uintptr_t)group;
    ptr(model,0x60,(uintptr_t)page);vec(model,0x68,(uintptr_t)page_ptr,1);
    ptr(page,0,fixture_base+0x650FFD0u);ptr(page,8,(uintptr_t)model);page[0x40]=1;
    vec(page,0x20,(uintptr_t)group_ptr,1);vec(group,0x48,(uintptr_t)entry_ptr,4);
    for(unsigned i=0;i<4;++i) { entry_ptr[i]=(uintptr_t)entries[i];ptr(entries[i],0x30,(uintptr_t)setting[i]);registered[i]=(uintptr_t)setting[i]; }
    make_setting(0,0x65C0828u,"quality","SETTING_QUALITY",1,1);
    make_setting(1,0x65C01A8u,"mesh_lod_fade","SETTING_MESH_LOD_FADE",0,0);
    make_setting(2,0x62F8C00u,"anti_aliasing","SETTING_ANTI_ALIASING",1,0);
    make_setting(3,0x6542B78u,"resolution","SETTING_RESOLUTION",1,1);
    fixture_pdx(ownkeys[0][0],"custom");fixture_pdx(ownkeys[0][1],"low");fixture_pdx(ownkeys[0][2],"high");
    fixture_pdx(ownkeys[2][0],"low");fixture_pdx(ownkeys[2][1],"medium");fixture_pdx(ownkeys[2][2],"high");
    fixture_pdx(ownkeys[3][0],"1920x1080");fixture_pdx(ownkeys[3][1],"2560x1440");fixture_pdx(ownkeys[3][2],"3840x2160");
    vec(setting[0],0x150,(uintptr_t)ownkeys[0],3);vec(setting[2],0x150,(uintptr_t)ownkeys[2],3);vec(setting[3],0x150,(uintptr_t)ownkeys[3],3);
    fixture_pdx(presets[0]+8,"");fixture_pdx(presets[1]+8,"low");fixture_pdx(presets[2]+8,"high");
    vec(setting[0],0x190,(uintptr_t)presets,3);vec(presets[2],0x28,(uintptr_t)deps,3);
    targets[0]=(uintptr_t)setting[1];targets[1]=(uintptr_t)setting[2];targets[2]=(uintptr_t)setting[2];
    vec(setting[0],0x1A8,(uintptr_t)targets,3);
    fixture_registry=(uintptr_t)registry;categories[0]=(uintptr_t)category[0];categories[1]=(uintptr_t)category[1];
    fixture_pdx(category[0],"Graphics");fixture_pdx(category[1],"Terrain");vec(category[0],0x10,(uintptr_t)registered,4);vec(registry,0x18,(uintptr_t)categories,2);
    make_dep(0,"mesh_lod_fade",bool_yes);make_dep(1,"anti_aliasing",enum_medium);make_dep(2,"anti_aliasing",enum_high);
    deps[1][0x90]=1;fixture_pdx(deps[1]+0x40,"resolution");fixture_pdx(deps[1]+0x50,"Graphics");
    vec(deps[1],0x68,(uintptr_t)resolution,(unsigned)strlen(resolution));ptr(deps[1],0x80,(uintptr_t)setting[3]);deps[1][0x88]=1;
    doc->layout.window=(uintptr_t)window;doc->loaded=TRUE;
    CHECK(st_model(&doc->layout,&doc->model));
    item->kind=ST_ENUM;item->page=(uintptr_t)page;item->group=(uintptr_t)group;item->entry=(uintptr_t)entries[0];item->setting=(uintptr_t)setting[0];
}
static BOOL parse(const char *text,StPresetLiteral *value) { return stp_parse_literal((const unsigned char *)text,(unsigned)strlen(text),value); }
int main(void) {
    StPresetLiteral literal;
    CHECK(parse(bool_yes,&literal) && literal.kind==ST_BOOL && literal.version==0 && literal.bits==1);
    CHECK(parse(bool_no,&literal) && literal.kind==ST_BOOL && literal.bits==0);
    CHECK(parse("{ version=2 value=\"32 x 32\" } \r\n",&literal) && literal.version==2 && !strcmp(literal.key,"32 x 32"));
    CHECK(!parse("{version=0 enabled=yes} extra",&literal) && zeroed(&literal,sizeof(literal)));
    CHECK(!parse("{version=0 enabled=yes value=\"high\"}",&literal));
    CHECK(!parse("{version=4294967296 enabled=yes}",&literal));
    CHECK(!parse("{version=00 enabled=yes}",&literal));
    CHECK(!parse("{version=0 enabled=yesno}",&literal));
    CHECK(!parse("{version=0 value=\"\"}",&literal));
    CHECK(!parse("{version=0 value=\"x\\\"y\"}",&literal));
    CHECK(!parse("{version=0 value=0.5}",&literal));
    CHECK(!parse("{version=0 enabled=yes #comment\n}",&literal));
    CHECK(!stp_parse_literal((const unsigned char *)bool_yes,(unsigned)strlen(bool_yes)-1u,&literal));
    SettingsDocument *doc=calloc(1,sizeof(*doc));StPresetPlan *plan=calloc(1,sizeof(*plan));SettingsItem item;
    CHECK(doc && plan);
    fixture(doc,&item);
    CHECK(st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    CHECK(plan->target_vector_count==3 && plan->target_count==2 && condition_calls==1);
    CHECK(plan->dependency[0].applied && plan->dependency[1].applied && !plan->dependency[2].applied);
    CHECK(plan->target[0].expected_bits==1 && plan->target[1].expected_bits==1);
    CHECK(st_preset_plan_current(doc,&item,plan));
    /* Changing only the preset index cannot acknowledge dependent settings. */
    variant(setting[0],0x100,0x75C4750u,2);CHECK(!st_preset_ack(doc,&item,plan));
    variant(setting[1],0x100,0x75C4980u,1);variant(setting[1],0xE8,0x75C4980u,1);
    variant(setting[2],0x100,0x75C4750u,1);CHECK(st_preset_ack(doc,&item,plan));
    CHECK(!st_preset_plan_current(doc,&item,plan));
    variant(setting[1],0xE8,0x75C4980u,0);CHECK(!st_preset_ack(doc,&item,plan));
    variant(setting[1],0xE8,0x75C4980u,1);variant(setting[2],0x100,0x75C4750u,2);CHECK(!st_preset_ack(doc,&item,plan));
    fixture(doc,&item);condition_result=FALSE;
    CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan) && zeroed(plan,sizeof(*plan)));
    fixture(doc,&item);variant(setting[3],0x100,0x75C4750u,0);variant(setting[3],0xE8,0x75C4750u,0);condition_result=FALSE;
    CHECK(st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    CHECK(!plan->dependency[1].applied && plan->dependency[2].applied && plan->target[1].expected_bits==2);
    fixture(doc,&item);condition_ok=FALSE;CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture(doc,&item);CHECK(!st_preset_plan(doc,&item,2,NULL,NULL,plan));
    fixture(doc,&item);word(setting[2],0x98,1);CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture(doc,&item);fixture_pdx(ownkeys[2][2],"medium");CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture(doc,&item);ptr(deps[1],0x80,(uintptr_t)setting[1]);CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture(doc,&item);deps[1][0x88]=2;CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture(doc,&item);ptr(setting[3],0,fixture_base+0x62F3EE0u);setting[3][0xB0]=0;targets[0]=(uintptr_t)setting[3];
    make_dep(0,"resolution",resolution);
    CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan) && condition_calls==0); /* Earlier immediate write would alter the later condition. */
    fixture(doc,&item);ptr(setting[1],0,fixture_base+0x65413B8u);CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture(doc,&item);targets[1]=(uintptr_t)setting[3];targets[2]=(uintptr_t)setting[3];CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture(doc,&item);fixture_pdx(category[1],"Graphics");CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture(doc,&item);fixture_method=fixture_base+0x36CDBE0u;CHECK(!st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture(doc,&item);CHECK(st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture_pdx(presets[2]+8,"other");CHECK(!st_preset_plan_current(doc,&item,plan));
    fixture(doc,&item);CHECK(st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    fixture_pdx(setting[0]+0x78,"other");CHECK(!st_preset_plan_current(doc,&item,plan));
    fixture(doc,&item);CHECK(st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    SettingsItem alias=item;alias.entry=(uintptr_t)entries[1];ptr(entries[1],0x30,(uintptr_t)setting[0]);
    CHECK(!st_preset_plan_current(doc,&alias,plan));
    fixture(doc,&item);CHECK(st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    ptr(model,0x60,0);CHECK(!st_preset_plan_current(doc,&item,plan));
    fixture(doc,&item);CHECK(st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    vec(deps[0],0x20,(uintptr_t)bool_no,(unsigned)strlen(bool_no));CHECK(!st_preset_plan_current(doc,&item,plan));
    fixture(doc,&item);CHECK(st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    uintptr_t changed=(uintptr_t)setting[3];change_address=(uintptr_t)targets;change_size=8;change_reads=0;change_after=1;memcpy(change_value,&changed,8);
    CHECK(!st_preset_plan_current(doc,&item,plan));
    fixture(doc,&item);CHECK(st_preset_plan(doc,&item,0,NULL,NULL,plan));
    CHECK(plan->dependency_count==0 && !condition_calls);
    variant(setting[0],0x100,0x75C4750u,0);CHECK(st_preset_ack(doc,&item,plan));
    variant(setting[1],0x100,0x75C4980u,1);CHECK(!st_preset_ack(doc,&item,plan));
    fixture(doc,&item);setting[1][0xB0]=2;CHECK(st_preset_plan(doc,&item,2,fixture_condition,NULL,plan));
    variant(setting[0],0x100,0x75C4750u,2);variant(setting[1],0x100,0x75C4980u,1);variant(setting[2],0x100,0x75C4750u,1);
    CHECK(st_preset_ack(doc,&item,plan)); /* Deferred current remains unchanged. */
    free(plan);free(doc);printf("SettingsPresetSelfTest: %u PASS\n",checks);return 0;
}
