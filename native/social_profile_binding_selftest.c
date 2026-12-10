/* Synthetic compiled-expression and inherited typed-context checks only.
 * No EU5, SDK, profile name, native GUI event, NVDA or network operation. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base,change_address;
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
#include "social_profile_binding.inc"
#undef ReadProcessMemory
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t value) { memcpy(a+off,&value,8); }
static void word(unsigned char *a,unsigned off,int value) { memcpy(a+off,&value,4); }
static void change_on_read(uintptr_t at,const void *value,SIZE_T size,unsigned after) {
    change_address=at; change_size=size; change_after=after; change_reads=0; memcpy(change_value,value,size);
}
static void stop_change(void) { change_address=0; SecureZeroMemory(change_value,sizeof(change_value)); }
static void typed_data(unsigned char *widget,unsigned char *data,unsigned char *record,BOOL supplied,uintptr_t value) {
    ptr(widget,0xE8,(uintptr_t)data); data[0x101]=1;
    ptr(data,0x90,(uintptr_t)record); word(data,0x98,2); word(data,0x9C,1);
    ptr(record,0,value); record[0x30]=(unsigned char)supplied; record[0x3C]=(unsigned char)supplied; word(record,0x38,1464);
}
static void bind(unsigned char *button,unsigned char *callback,unsigned char *expression,unsigned char *actions,
                 unsigned char *dependencies,unsigned char *vtable,unsigned slot) {
    ptr(button,0,fixture_base+BUTTON_VTABLE_RVA); ptr(button,0x310,(uintptr_t)actions); word(button,0x318,1); word(button,0x31C,1);
    ptr(actions,64,(uintptr_t)callback); ptr(callback,0,(uintptr_t)vtable); ptr(callback,8,(uintptr_t)button);
    ptr(callback,0x10,(uintptr_t)expression); word(expression,0x38,3);
    ptr(expression,0x40,fixture_base+(slot?0xE32F00u:0x2BA2BE0u)); word(expression,0x58,1464);
    ptr(expression,0xB8,(uintptr_t)dependencies); word(expression,0xC0,1); word(expression,0xC4,1); word(dependencies,0,1464);
}
int main(void) {
    unsigned char button[2][0xA10]={{0}},callback[2][24]={{0}},expression[2][0xD0]={{0}},actions[2][72]={{0}},dependencies[2][8]={{0}};
    unsigned char data[4][0x110]={{0}},record[4][128]={{0}},vtable[24]={0},row[0x210]={0},window[0x210]={0},context[8]={0};
    unsigned char profile[0x80]={0},backend[0xF60]={0},api[0x60]={0},other_api[0x60]={0},other[0x210]={0},row_children[16]={0},window_children[8]={0};
    unsigned char other_expression[0xD0]={0},other_actions[72]={0},other_record[128]={0};
    uintptr_t b=(uintptr_t)button[0],model=(uintptr_t)profile,r=(uintptr_t)row,w=(uintptr_t)window;
    fixture_base=(uintptr_t)vtable-0x657D1B0u; ptr(vtable,0x10,fixture_base+0x329F550u);
    SocialProfileLayout layout={0}; SocialProfileModel m={0};
    layout.window=w; layout.context=(uintptr_t)context; layout.button[0]=b; layout.button[1]=(uintptr_t)button[1];
    m.address=model; m.window=w; m.type=1464; m.record=(uintptr_t)record[3]; m.records=(uintptr_t)record[3];
    m.backend=(uintptr_t)backend; m.api=(uintptr_t)api; m.creating=7; m.phase=4;
    ptr(profile,0,fixture_base+0x650DEE8u); ptr(profile,0x10,fixture_base+0x650D5C0u); ptr(profile,0x28,w); ptr(profile,0x70,m.api);
    ptr(backend,0xF10,m.api); word(api,0x38,7); word(backend,0xF28,4);
    for(unsigned i=0;i<2;++i) {
        bind(button[i],callback[i],expression[i],actions[i],dependencies[i],vtable,i);
        ptr(button[i],0xF0,r); ptr(button[i],0xE0,layout.context); typed_data(button[i],data[i],record[i],FALSE,0);
    }
    ptr(row,0,fixture_base+0x630F7E0u); ptr(row,0xE0,layout.context); ptr(row,0xF0,w);
    ptr(row,0xF8,(uintptr_t)row_children); word(row,0x100,2); word(row,0x104,2);
    ptr(row_children,0,b); ptr(row_children,8,layout.button[1]);
    typed_data(row,data[2],record[2],FALSE,0);
    ptr(window,0,fixture_base+WINDOW_VTABLE_RVA); ptr(window,0xE0,layout.context);
    ptr(window,0xF8,(uintptr_t)window_children); word(window,0x100,1); word(window,0x104,1); ptr(window_children,0,r);
    typed_data(window,data[3],record[3],TRUE,model);
    CHECK(sp_button_binding(&layout,&m,0)); CHECK(sp_button_binding(&layout,&m,1));
    word(button[0],0xD8,6); CHECK(sp_button_binding(&layout,&m,0)); word(button[0],0xD8,0);
    CHECK(!sp_button_binding(NULL,&m,0)); CHECK(!sp_button_binding(&layout,NULL,0)); CHECK(!sp_button_binding(&layout,&m,2));
    layout.button[0]=0; CHECK(!sp_button_binding(&layout,&m,0)); layout.button[0]=b;
    m.window=r; CHECK(!sp_button_binding(&layout,&m,0)); m.window=w;
    m.type=1463; CHECK(!sp_button_binding(&layout,&m,0)); m.type=1464;
    ptr(expression[0],0x40,fixture_base+0xE32F00u); CHECK(!sp_button_binding(&layout,&m,0)); ptr(expression[0],0x40,fixture_base+0x2BA2BE0u);
    word(expression[0],0x38,4); CHECK(!sp_button_binding(&layout,&m,0)); word(expression[0],0x38,3);
    word(expression[0],0x58,1463); CHECK(!sp_button_binding(&layout,&m,0)); word(expression[0],0x58,1464);
    expression[0][0x5C]=1; CHECK(!sp_button_binding(&layout,&m,0)); expression[0][0x5C]=0;
    word(expression[0],0x64,1); CHECK(!sp_button_binding(&layout,&m,0)); word(expression[0],0x64,0);
    word(dependencies[0],0,1463); CHECK(!sp_button_binding(&layout,&m,0)); word(dependencies[0],0,1464);
    const unsigned counts[5]={0xC,0x24,0x34,0xAC,0xC4};
    for(unsigned i=0;i<5;++i) { int old=i==4?1:0; word(expression[0],counts[i],old+1); CHECK(!sp_button_binding(&layout,&m,0)); word(expression[0],counts[i],old); }
    ptr(button[0],0xA00,(uintptr_t)other); CHECK(!sp_button_binding(&layout,&m,0)); ptr(button[0],0xA00,0);
    const unsigned groups[5]={0x470,0x2D0,0x510,0x2F0,0x3D0};
    for(unsigned i=0;i<5;++i) { word(button[0],groups[i]+12,1); CHECK(!sp_button_binding(&layout,&m,0)); word(button[0],groups[i]+12,0); }
    ptr(callback[0],8,(uintptr_t)other); CHECK(!sp_button_binding(&layout,&m,0)); ptr(callback[0],8,b);
    ptr(vtable,0x10,fixture_base+0x329F551u); CHECK(!sp_button_binding(&layout,&m,0)); ptr(vtable,0x10,fixture_base+0x329F550u);
    word(button[0],0x318,0); CHECK(!sp_button_binding(&layout,&m,0)); word(button[0],0x318,1);
    word(button[0],0x328,1); CHECK(!sp_button_binding(&layout,&m,0)); word(button[0],0x328,0);
    word(button[0],0x32C,2); CHECK(!sp_button_binding(&layout,&m,0)); word(button[0],0x32C,0);
    data[0][0x101]=0; CHECK(!sp_button_binding(&layout,&m,0)); data[0][0x101]=1;
    word(record[0],0x38,1463); CHECK(!sp_button_binding(&layout,&m,0)); word(record[0],0x38,1464);
    memcpy(record[0]+64,record[0],64); word(data[0],0x9C,2); CHECK(!sp_button_binding(&layout,&m,0)); word(data[0],0x9C,1);
    word(data[0],0x98,0); CHECK(!sp_button_binding(&layout,&m,0)); word(data[0],0x98,2);
    word(data[0],0x9C,33); CHECK(!sp_button_binding(&layout,&m,0)); word(data[0],0x9C,1);
    record[0][0x30]=2; CHECK(!sp_button_binding(&layout,&m,0)); record[0][0x30]=0;
    ptr(record[0],0x28,(uintptr_t)other); CHECK(!sp_button_binding(&layout,&m,0)); ptr(record[0],0x28,0);
    record[2][0x3C]=1; CHECK(!sp_button_binding(&layout,&m,0)); record[2][0x3C]=0; /* closest explicit NULL blocks window */
    ptr(record[2],0,model); record[2][0x30]=1; record[2][0x3C]=1;
    CHECK(!sp_button_binding(&layout,&m,0)); ptr(record[2],0,0); record[2][0x30]=0; record[2][0x3C]=0;
    record[2][0x30]=2; CHECK(!sp_button_binding(&layout,&m,0)); record[2][0x30]=0;
    ptr(data[0],0xF8,r); CHECK(sp_button_binding(&layout,&m,0)); ptr(data[0],0xF8,0);
    ptr(data[0],0xF8,(uintptr_t)other); CHECK(!sp_button_binding(&layout,&m,0)); ptr(data[0],0xF8,0);
    ptr(button[0],0xF0,b); CHECK(!sp_button_binding(&layout,&m,0)); ptr(button[0],0xF0,r);
    ptr(row,0xF0,b); CHECK(!sp_button_binding(&layout,&m,0)); ptr(row,0xF0,w);
    ptr(row_children,0,(uintptr_t)other); CHECK(!sp_button_binding(&layout,&m,0)); ptr(row_children,0,b);
    ptr(row_children,8,b); CHECK(!sp_button_binding(&layout,&m,0)); ptr(row_children,8,layout.button[1]);
    ptr(row,0xE0,(uintptr_t)other); CHECK(!sp_button_binding(&layout,&m,0)); ptr(row,0xE0,layout.context);
    word(row,0xD8,0x4028); CHECK(!sp_button_binding(&layout,&m,0)); word(row,0xD8,0);
    record[3][0x3C]=0; CHECK(!sp_button_binding(&layout,&m,0)); record[3][0x3C]=1;
    record[3][0x30]=0; CHECK(!sp_button_binding(&layout,&m,0)); record[3][0x30]=1;
    ptr(record[3],0,(uintptr_t)other); CHECK(!sp_button_binding(&layout,&m,0)); ptr(record[3],0,model);
    ptr(profile,0,fixture_base+0x650DEE9u); CHECK(!sp_button_binding(&layout,&m,0)); ptr(profile,0,fixture_base+0x650DEE8u);
    ptr(profile,0x10,fixture_base+0x650D5C1u); CHECK(!sp_button_binding(&layout,&m,0)); ptr(profile,0x10,fixture_base+0x650D5C0u);
    ptr(profile,0x28,r); CHECK(!sp_button_binding(&layout,&m,0)); ptr(profile,0x28,w);
    ptr(profile,0x70,(uintptr_t)other); CHECK(!sp_button_binding(&layout,&m,0)); ptr(profile,0x70,m.api);
    ptr(backend,0xF10,0); CHECK(!sp_button_binding(&layout,&m,0)); ptr(backend,0xF10,m.api);
    memcpy(other_api,api,sizeof(api)); ptr(backend,0xF10,(uintptr_t)other_api);
    CHECK(!sp_button_binding(&layout,&m,0)); ptr(backend,0xF10,m.api);
    uintptr_t saved_api=m.api; m.api=m.backend+0xF10; ptr(profile,0x70,m.api);
    CHECK(!sp_button_binding(&layout,&m,0)); m.api=saved_api; ptr(profile,0x70,m.api);
    word(backend,0xF28,2); CHECK(!sp_button_binding(&layout,&m,0)); word(backend,0xF28,4);
    word(api,0x38,2); CHECK(!sp_button_binding(&layout,&m,0)); word(api,0x38,7);
    profile[0x78]=1; CHECK(!sp_button_binding(&layout,&m,0)); profile[0x78]=0;
    uintptr_t changed; int changed_int; unsigned char changed_byte;
    memcpy(other_expression,expression[0],sizeof(other_expression)); changed=(uintptr_t)other_expression;
    change_on_read((uintptr_t)callback[0]+0x10,&changed,8,1); CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); ptr(callback[0],0x10,(uintptr_t)expression[0]);
    memcpy(other_actions,actions[0],sizeof(other_actions)); changed=(uintptr_t)other_actions;
    change_on_read(b+0x310,&changed,8,1); CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); ptr(button[0],0x310,(uintptr_t)actions[0]);
    memcpy(other_record,record[3],sizeof(other_record)); changed=(uintptr_t)other_record;
    change_on_read((uintptr_t)data[3]+0x90,&changed,8,1); CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); ptr(data[3],0x90,(uintptr_t)record[3]);
    changed=fixture_base+0xE32F00u; change_on_read((uintptr_t)expression[0]+0x40,&changed,8,1);
    CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); ptr(expression[0],0x40,fixture_base+0x2BA2BE0u);
    changed_int=1; change_on_read((uintptr_t)data[3]+0x98,&changed_int,4,1);
    CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); word(data[3],0x98,2);
    changed_byte=0; change_on_read((uintptr_t)record[3]+0x3C,&changed_byte,1,1);
    CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); record[3][0x3C]=1;
    changed=(uintptr_t)other; change_on_read((uintptr_t)record[3],&changed,8,1);
    CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); ptr(record[3],0,model);
    changed=(uintptr_t)other; change_on_read((uintptr_t)data[0]+0xF8,&changed,8,1);
    CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); ptr(data[0],0xF8,0);
    changed_int=2; change_on_read((uintptr_t)api+0x38,&changed_int,4,1);
    CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); word(api,0x38,7);
    changed=(uintptr_t)other_api; change_on_read((uintptr_t)backend+0xF10,&changed,8,1);
    CHECK(!sp_button_binding(&layout,&m,0)); stop_change(); ptr(backend,0xF10,m.api);
    CHECK(sp_button_binding(&layout,&m,0)); CHECK(sp_button_binding(&layout,&m,1));
    printf("SOCIAL_PROFILE_BINDING_SELFTEST checks=%u PASS; no EU5/profile/SDK/NVDA/network\n",checks);
    return 0;
}
