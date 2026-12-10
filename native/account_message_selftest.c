/* Synthetic notification identity/modal exception checks only. No EU5,
 * native GUI event, profile, SDK, NVDA, transport or network operation. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base;
static uintptr_t change_address;
static SIZE_T change_size;
static unsigned change_after,change_reads;
static unsigned char change_value[8];
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    BOOL ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && (uintptr_t)address==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t value) { memcpy(a+off,&value,8); }
static void word(unsigned char *a,unsigned off,int value) { memcpy(a+off,&value,4); }
static void change_on_read(uintptr_t at,const void *value,SIZE_T size,unsigned after) {
    change_address=at; change_size=size; change_after=after; change_reads=0; memcpy(change_value,value,size);
}
static void stop_change(void) { change_address=0; SecureZeroMemory(change_value,sizeof(change_value)); }
static void direct_binding_tests(void) {
    unsigned char button[0xA10]={0},callback[24]={0},vtable[24]={0},expression[0xD0]={0},expression2[0xD0]={0};
    unsigned char data[0x110]={0},records[128]={0},dependencies[8]={0},dependencies2[8]={0};
    unsigned char actions[72]={0},actions2[72]={0},notification[8]={0},other_model[8]={0};
    uintptr_t saved_base=fixture_base,at=(uintptr_t)button,model=(uintptr_t)notification; uint32_t type=1450;
    fixture_base=(uintptr_t)vtable-0x657D1B0u; ptr(vtable,0x10,fixture_base+0x329F550u);
    ptr(button,0,fixture_base+BUTTON_VTABLE_RVA); ptr(button,0xE8,(uintptr_t)data);
    ptr(button,0x310,(uintptr_t)actions); word(button,0x318,1); word(button,0x31C,1);
    ptr(actions,64,(uintptr_t)callback); ptr(callback,0,(uintptr_t)vtable); ptr(callback,8,at); ptr(callback,0x10,(uintptr_t)expression);
    word(expression,0x38,3); ptr(expression,0x40,fixture_base+0x2BA0AD0u); word(expression,0x58,(int)type);
    ptr(expression,0xB8,(uintptr_t)dependencies); word(expression,0xC0,1); word(expression,0xC4,1); word(dependencies,0,(int)type);
    ptr(data,0x90,(uintptr_t)records); word(data,0x98,2); word(data,0x9C,1); data[0x101]=1;
    ptr(records,0,model); records[0x30]=1; word(records,0x38,(int)type);
    CHECK(am_direct_accept_binding(at,model,type));
    word(expression,0x38,4); CHECK(am_direct_accept_binding(at,model,type)); word(expression,0x38,3);
    CHECK(!am_direct_accept_binding(0,model,type)); CHECK(!am_direct_accept_binding(at,0,type));
    CHECK(!am_direct_accept_binding(at,model,0)); CHECK(!am_direct_accept_binding(at,model,65536));
    ptr(button,0,fixture_base+BUTTON_VTABLE_RVA+1); CHECK(!am_direct_accept_binding(at,model,type)); ptr(button,0,fixture_base+BUTTON_VTABLE_RVA);
    ptr(button,0xA00,(uintptr_t)other_model); CHECK(!am_direct_accept_binding(at,model,type)); ptr(button,0xA00,0);
    ptr(callback,0,0); CHECK(!am_direct_accept_binding(at,model,type)); ptr(callback,0,(uintptr_t)vtable);
    ptr(vtable,0x10,fixture_base+0x329F551u); CHECK(!am_direct_accept_binding(at,model,type)); ptr(vtable,0x10,fixture_base+0x329F550u);
    ptr(callback,8,(uintptr_t)other_model); CHECK(!am_direct_accept_binding(at,model,type)); ptr(callback,8,at);
    ptr(callback,0x10,0); CHECK(!am_direct_accept_binding(at,model,type)); ptr(callback,0x10,(uintptr_t)expression);
    ptr(button,0xE8,0); CHECK(!am_direct_accept_binding(at,model,type)); ptr(button,0xE8,(uintptr_t)data);
    ptr(button,0x310,0); CHECK(!am_direct_accept_binding(at,model,type)); ptr(button,0x310,(uintptr_t)actions);
    word(button,0x31C,2); CHECK(!am_direct_accept_binding(at,model,type)); word(button,0x31C,1);
    word(button,0x318,0); CHECK(!am_direct_accept_binding(at,model,type)); word(button,0x318,1);
    word(button,0x328,1); CHECK(!am_direct_accept_binding(at,model,type)); word(button,0x328,0);
    word(button,0x32C,2); CHECK(!am_direct_accept_binding(at,model,type)); word(button,0x32C,0);
    const unsigned groups[5]={0x470,0x2D0,0x510,0x2F0,0x3D0};
    for(unsigned i=0;i<5;++i) { word(button,groups[i]+12,1); CHECK(!am_direct_accept_binding(at,model,type)); word(button,groups[i]+12,0); }
    const unsigned counts[4]={0x0C,0x24,0xAC,0x34};
    for(unsigned i=0;i<4;++i) { word(expression,counts[i],1); CHECK(!am_direct_accept_binding(at,model,type)); word(expression,counts[i],0); }
    word(expression,0x38,2); CHECK(!am_direct_accept_binding(at,model,type)); word(expression,0x38,3);
    ptr(expression,0x40,fixture_base+0x2BA0AF0u); CHECK(!am_direct_accept_binding(at,model,type)); ptr(expression,0x40,fixture_base+0x2BA0AD0u);
    word(expression,0x58,(int)type+1); CHECK(!am_direct_accept_binding(at,model,type)); word(expression,0x58,(int)type);
    expression[0x5C]=1; CHECK(!am_direct_accept_binding(at,model,type)); expression[0x5C]=0;
    word(expression,0x64,-1); CHECK(!am_direct_accept_binding(at,model,type)); word(expression,0x64,0);
    word(expression,0x64,1); CHECK(!am_direct_accept_binding(at,model,type)); word(expression,0x64,0);
    word(expression,0xC4,0); CHECK(!am_direct_accept_binding(at,model,type)); word(expression,0xC4,1);
    word(expression,0xC4,2); CHECK(!am_direct_accept_binding(at,model,type)); word(expression,0xC4,1);
    word(dependencies,0,(int)type+1); CHECK(!am_direct_accept_binding(at,model,type)); word(dependencies,0,(int)type);
    data[0x101]=0; CHECK(!am_direct_accept_binding(at,model,type)); data[0x101]=1;
    data[0x101]=2; CHECK(!am_direct_accept_binding(at,model,type)); data[0x101]=1;
    records[0x30]=0; CHECK(!am_direct_accept_binding(at,model,type)); records[0x30]=1;
    records[0x30]=2; CHECK(!am_direct_accept_binding(at,model,type)); records[0x30]=1;
    ptr(records,0,(uintptr_t)other_model); CHECK(!am_direct_accept_binding(at,model,type)); ptr(records,0,model);
    word(records,0x38,(int)type+1); CHECK(!am_direct_accept_binding(at,model,type)); word(records,0x38,(int)type);
    memcpy(records+64,records,64); word(data,0x9C,2); CHECK(!am_direct_accept_binding(at,model,type)); word(data,0x9C,1);
    word(data,0x9C,33); CHECK(!am_direct_accept_binding(at,model,type)); word(data,0x9C,1);
    word(data,0x98,0); CHECK(!am_direct_accept_binding(at,model,type)); word(data,0x98,2);
    memcpy(expression2,expression,sizeof(expression)); uintptr_t change=(uintptr_t)expression2;
    change_on_read((uintptr_t)callback+0x10,&change,8,1); CHECK(!am_direct_accept_binding(at,model,type)); stop_change(); ptr(callback,0x10,(uintptr_t)expression);
    memcpy(dependencies2,dependencies,sizeof(dependencies)); change=(uintptr_t)dependencies2;
    change_on_read((uintptr_t)expression+0xB8,&change,8,1); CHECK(!am_direct_accept_binding(at,model,type)); stop_change(); ptr(expression,0xB8,(uintptr_t)dependencies);
    memcpy(actions2,actions,sizeof(actions)); change=(uintptr_t)actions2;
    change_on_read(at+0x310,&change,8,1); CHECK(!am_direct_accept_binding(at,model,type)); stop_change(); ptr(button,0x310,(uintptr_t)actions);
    int capacity=2; change_on_read(at+0x318,&capacity,4,1);
    CHECK(!am_direct_accept_binding(at,model,type)); stop_change(); word(button,0x318,1);
    capacity=1; change_on_read((uintptr_t)data+0x98,&capacity,4,1);
    CHECK(!am_direct_accept_binding(at,model,type)); stop_change(); word(data,0x98,2);
    change=(uintptr_t)other_model; change_on_read((uintptr_t)records,&change,8,1);
    CHECK(!am_direct_accept_binding(at,model,type)); stop_change(); ptr(records,0,model);
    unsigned char tag=0; change_on_read((uintptr_t)records+0x30,&tag,1,1);
    CHECK(!am_direct_accept_binding(at,model,type)); stop_change(); records[0x30]=1;
    change=fixture_base+0x2BA0AF0u; change_on_read((uintptr_t)expression+0x40,&change,8,1);
    CHECK(!am_direct_accept_binding(at,model,type)); stop_change(); ptr(expression,0x40,fixture_base+0x2BA0AD0u);
    change=(uintptr_t)other_model; change_on_read(at+0xA00,&change,8,1);
    CHECK(!am_direct_accept_binding(at,model,type)); stop_change(); ptr(button,0xA00,0);
    CHECK(am_direct_accept_binding(at,model,type)); fixture_base=saved_base;
}
int main(void) {
    unsigned char window[0x210]={0},data[0xB0]={0},records[128]={0},notification[0xE20]={0},dialog[0x70]={0};
    unsigned char context[0x330]={0},root[8]={0},ok[8]={0},modal_entries[16]={0};
    unsigned char title[0x400]={0},body[0x400]={0},caption[0x400]={0};
    fixture_base=0x140000000u;
    ptr(window,0,fixture_base+WINDOW_VTABLE_RVA); fixture_pdx(window+0x198,"jomini_message");
    word(window,0xD8,0x4080); ptr(window,0xE8,(uintptr_t)data); ptr(window,0xE0,(uintptr_t)context);
    ptr(data,0x90,(uintptr_t)records); word(data,0x98,2); word(data,0x9C,1);
    ptr(records,0,(uintptr_t)notification); records[0x30]=1; word(records,0x38,1450);
    ptr(notification,0xE10,(uintptr_t)dialog); ptr(dialog,0,fixture_base+0x650E908u);
    ptr(dialog,0x10,fixture_base+0x650F4D0u); ptr(dialog,0x28,(uintptr_t)window); ptr(dialog,0x58,(uintptr_t)notification);
    AccountMessageLayout l;
    CHECK(am_model_at((uintptr_t)window,1450,&l) && l.model==(uintptr_t)notification && l.controller==(uintptr_t)dialog);
    CHECK(!am_model_at((uintptr_t)window,0,&l)); CHECK(!am_model_at((uintptr_t)window,65536,&l));
    CHECK(!am_model_at((uintptr_t)window,1451,&l));
    records[0x30]=0; CHECK(!am_model_at((uintptr_t)window,1450,&l)); records[0x30]=1;
    records[0x30]=2; CHECK(!am_model_at((uintptr_t)window,1450,&l)); records[0x30]=1;
    ptr(dialog,0,fixture_base+0x650E909u); CHECK(!am_model_at((uintptr_t)window,1450,&l)); ptr(dialog,0,fixture_base+0x650E908u);
    ptr(dialog,0x10,fixture_base+0x650F4D1u); CHECK(!am_model_at((uintptr_t)window,1450,&l)); ptr(dialog,0x10,fixture_base+0x650F4D0u);
    ptr(dialog,0x28,0); CHECK(!am_model_at((uintptr_t)window,1450,&l)); ptr(dialog,0x28,(uintptr_t)window);
    ptr(dialog,0x58,0); CHECK(!am_model_at((uintptr_t)window,1450,&l)); ptr(dialog,0x58,(uintptr_t)notification);
    ptr(notification,0xE10,0); CHECK(!am_model_at((uintptr_t)window,1450,&l)); ptr(notification,0xE10,(uintptr_t)dialog);
    ptr(notification,0xCD8,(uintptr_t)ok); CHECK(!am_model_at((uintptr_t)window,1450,&l)); ptr(notification,0xCD8,0);
    ptr(notification,0xD18,(uintptr_t)ok); CHECK(!am_model_at((uintptr_t)window,1450,&l)); ptr(notification,0xD18,0);
    notification[0xE08]=1; CHECK(!am_model_at((uintptr_t)window,1450,&l)); notification[0xE08]=0;
    notification[0xE08]=2; CHECK(!am_model_at((uintptr_t)window,1450,&l)); notification[0xE08]=0;
    memcpy(records+64,records,64); word(data,0x9C,2); CHECK(!am_model_at((uintptr_t)window,1450,&l)); word(data,0x9C,1);
    word(data,0x9C,33); CHECK(!am_model_at((uintptr_t)window,1450,&l)); word(data,0x9C,1);
    word(data,0x98,0); CHECK(!am_model_at((uintptr_t)window,1450,&l)); word(data,0x98,2);
    fixture_pdx(window+0x198,"other_window"); CHECK(!am_model_at((uintptr_t)window,1450,&l)); fixture_pdx(window+0x198,"jomini_message");
    unsigned char changed_tag=0; change_on_read((uintptr_t)records+0x30,&changed_tag,1,1);
    CHECK(!am_model_at((uintptr_t)window,1450,&l)); stop_change(); records[0x30]=1;
    int changed_count=2; change_on_read((uintptr_t)data+0x9C,&changed_count,4,1);
    CHECK(!am_model_at((uintptr_t)window,1450,&l)); stop_change(); word(data,0x9C,1);
    CHECK(am_model_at((uintptr_t)window,1450,&l));
    l.context=(uintptr_t)context; l.root=(uintptr_t)root; l.ok=(uintptr_t)ok;
    ptr(context,0xD8,l.root); ptr(context,0x110,l.window); ptr(context,0x2C0,(uintptr_t)modal_entries);
    word(context,0x2C8,2); word(context,0x2CC,1); ptr(modal_entries,0,l.window);
    CHECK(am_modal_context(&l));
    word(context,0x2CC,0); CHECK(!am_modal_context(&l)); word(context,0x2CC,1);
    word(context,0x2CC,2); CHECK(!am_modal_context(&l)); word(context,0x2CC,1);
    ptr(modal_entries,0,l.ok); CHECK(!am_modal_context(&l)); ptr(modal_entries,0,l.window);
    ptr(context,0x110,l.ok); CHECK(!am_modal_context(&l)); ptr(context,0x110,l.window);
    word(window,0xD8,0x4098); CHECK(!am_modal_context(&l)); word(window,0xD8,0x4080);
    const unsigned counts[4]={0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned i=0;i<4;++i) { word(context,counts[i],1); CHECK(!am_modal_context(&l)); word(context,counts[i],0); }
    const unsigned focuses[2]={0x118,0x120};
    for(unsigned i=0;i<2;++i) {
        ptr(context,focuses[i],l.window); CHECK(am_modal_context(&l));
        ptr(context,focuses[i],l.ok); CHECK(am_modal_context(&l));
        ptr(context,focuses[i],l.root); CHECK(!am_modal_context(&l)); ptr(context,focuses[i],0);
    }
    const unsigned captures[3]={0x130,0x148,0x150};
    for(unsigned i=0;i<3;++i) { ptr(context,captures[i],l.ok); CHECK(!am_modal_context(&l)); ptr(context,captures[i],0); }
    changed_count=0; change_on_read((uintptr_t)context+0x2CC,&changed_count,4,1);
    CHECK(!am_modal_context(&l)); stop_change(); word(context,0x2CC,1);
    uintptr_t changed_pointer=l.ok; change_on_read((uintptr_t)modal_entries,&changed_pointer,8,1);
    CHECK(!am_modal_context(&l)); stop_change(); ptr(modal_entries,0,l.window);
    CHECK(am_modal_context(&l));
    ptr(title,0,fixture_base+TEXT_VTABLE_RVA); ptr(body,0,fixture_base+TEXT_VTABLE_RVA); ptr(caption,0,fixture_base+TEXT_VTABLE_RVA);
    char title_utf8[256],body_utf8[1024];
    CHECK(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,am_title,-1,title_utf8,sizeof(title_utf8),NULL,NULL)>0);
    CHECK(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,am_body,-1,body_utf8,sizeof(body_utf8),NULL,NULL)>0);
    fixture_pdx(title+0x3C8,title_utf8); fixture_pdx(body+0x3C8,body_utf8); fixture_pdx(caption+0x3C8,"Pon\xC3\xB3w");
    l.title=(uintptr_t)title; l.text=(uintptr_t)body; l.caption=(uintptr_t)caption; WCHAR speech[MAX_TESTER_SPEECH];
    CHECK(am_format(&l,AM_TITLE,speech) && wcsstr(speech,am_title));
    CHECK(am_format(&l,AM_TEXT,speech) && !wcscmp(speech,am_body));
    CHECK(am_format(&l,AM_ACCEPT,speech) && wcsstr(speech,L"Ponów") && wcsstr(speech,L"nie następuje"));
    CHECK(!am_format(&l,AM_COUNT,speech));
    fixture_pdx(body+0x3C8,"Unexpected public notification"); CHECK(!am_format(&l,AM_TEXT,speech));
    direct_binding_tests();
    CHECK(InterlockedCompareExchange(&activation_phase,0,0)==ACT_IDLE && activation_request.token==0);
    printf("ACCOUNT_MESSAGE_SELFTEST checks=%u PASS; no EU5/profile/SDK/NVDA/network\n",checks); return 0;
}
