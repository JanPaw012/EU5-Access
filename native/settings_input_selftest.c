/* Synthetic identity/active-branch tests only. No EU5, I/O profile, keyboard,
 * capture byte writes, speech or game callbacks. Root runs the chosen batch. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,change_address;
static uintptr_t fixture_profile;
static unsigned change_reads,change_after;static SIZE_T change_size;
static unsigned char change_value[8];
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    BOOL ok;
    uintptr_t actual=(uintptr_t)address;
    if(actual==fixture_base+0x83FF680u && size==8) {
        memcpy(out,&fixture_profile,8);*got=8;ok=TRUE;actual=(uintptr_t)&fixture_profile;
    } else ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && (uintptr_t)address==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)actual,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#include "eu5access_inprocess.c"
#include "settings_input_content.inc"
#undef ReadProcessMemory
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1); } } while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t p) { memcpy(a+off,&p,8); }
static void u32(unsigned char *a,unsigned off,uint32_t p) { memcpy(a+off,&p,4); }
static BOOL all_zero(const void *p,size_t n) {
    const unsigned char *b=p;for(size_t i=0;i<n;++i) if(b[i]) return FALSE;return TRUE;
}
static void change_on_read(uintptr_t address,const void *value,SIZE_T size,unsigned after) {
    change_address=address;change_size=size;change_reads=0;change_after=after;memcpy(change_value,value,size);
}
int main(void) {
    unsigned char actions[3][0xB8]={{0}};unsigned index=99;
    CHECK(st_input_member((uintptr_t)actions,3,(uintptr_t)actions[0],&index) && index==0);
    CHECK(st_input_member((uintptr_t)actions,3,(uintptr_t)actions[2],&index) && index==2);
    CHECK(!st_input_member((uintptr_t)actions,3,(uintptr_t)actions+1,&index));
    CHECK(!st_input_member((uintptr_t)actions,3,(uintptr_t)actions+sizeof(actions),NULL));
    CHECK(!st_input_member((uintptr_t)actions,-1,(uintptr_t)actions,NULL));
    CHECK(!st_input_member((uintptr_t)actions,257,(uintptr_t)actions,NULL));
    CHECK(!st_input_member(UINTPTR_MAX-32u,1,UINTPTR_MAX-32u,NULL));
    CHECK(!st_input_member(0,3,(uintptr_t)actions,NULL));
    CHECK(!st_input_member((uintptr_t)actions,0,(uintptr_t)actions,NULL));

    StInputValue value,other;unsigned char *slot=actions[0]+0x34;
    memset(slot,0xDA,44);slot[0x28]=0;
    CHECK(st_input_value((uintptr_t)actions[0],0,&value) && !value.present && value.type== -1 && all_zero(value.payload,36));
    slot[0x28]=2;CHECK(!st_input_value((uintptr_t)actions[0],0,&value) && all_zero(&value,sizeof(value)));
    slot[0x28]=1;slot[0x24]=3;CHECK(!st_input_value((uintptr_t)actions[0],0,&value));
    slot[0x24]=0;slot[0x25]=1;slot[0x26]=0xAB;slot[0x27]=0xCD;
    for(unsigned i=0;i<16;++i) slot[i]=(unsigned char)(i+1);
    CHECK(st_input_value((uintptr_t)actions[0],0,&value) && value.present && value.type==0 && all_zero(value.payload+16,20));
    CHECK(st_input_caption_consistent(value.present!=0,L""));
    CHECK(!wcscmp(st_input_assignment_text(value.present!=0,L""),L"Przypisanie istnieje, gra nie podała nazwy"));
    CHECK(!st_input_caption_consistent(FALSE,L"ESCAPE"));
    CHECK(st_input_caption_consistent(FALSE,L"") && !wcscmp(st_input_assignment_text(FALSE,L""),L"Brak przypisania"));
    CHECK(!st_input_caption_consistent(2,L"") && !st_input_caption_consistent(TRUE,NULL));
    other=value;CHECK(st_input_equal(&value,&other));other.payload[1]^=1;CHECK(!st_input_equal(&value,&other));
    other=value;other.present=0;CHECK(!st_input_equal(&value,&other));
    other=value;other.type=1;CHECK(!st_input_equal(&value,&other));
    CHECK(!st_input_equal(NULL,&value));
    CHECK(st_input_value((uintptr_t)actions[0],2,&value) && !value.present && value.type==-1);
    CHECK(!st_input_value((uintptr_t)actions[0],3,&value));
    CHECK(!st_input_value(0,0,&value));
    slot[0x24]=1;CHECK(st_input_value((uintptr_t)actions[0],0,&value) && value.type==1 && !all_zero(value.payload+16,20));
    slot[0x24]=2;CHECK(st_input_value((uintptr_t)actions[0],0,&value) && value.type==2 && all_zero(value.payload+28,8));
    slot[0x24]=0xFF;CHECK(st_input_value((uintptr_t)actions[0],0,&value) && value.type== -1 && value.present && all_zero(value.payload,36));
    slot[0x24]=0;
    unsigned char present=0;change_on_read((uintptr_t)slot+0x28,&present,1,1);
    CHECK(!st_input_value((uintptr_t)actions[0],0,&value));change_address=0;

    unsigned char record[64]={0};uintptr_t output;
    ptr(record,0,fixture_base+0x75F34B0u);ptr(record,8,(uintptr_t)actions);
    CHECK(st_input_variant((uintptr_t)record,&output) && output==(uintptr_t)actions);
    uintptr_t representation=(uintptr_t)actions;ptr(record,0,(fixture_base+0x75F34B0u)|1u);ptr(record,8,(uintptr_t)&representation);
    CHECK(st_input_variant((uintptr_t)record,&output) && output==(uintptr_t)actions);
    ptr(record,0,fixture_base+0x75C4750u);CHECK(!st_input_variant((uintptr_t)record,&output) && output==0);
    ptr(record,0,(fixture_base+0x75F34B0u)|1u);ptr(record,8,0);CHECK(!st_input_variant((uintptr_t)record,&output));
    ptr(record,0,fixture_base+0x75F34B0u);ptr(record,8,0);CHECK(!st_input_variant((uintptr_t)record,&output));
    ptr(record,8,(uintptr_t)actions);uintptr_t replacement=(uintptr_t)actions[1];
    change_on_read((uintptr_t)record+8,&replacement,8,1);
    CHECK(!st_input_variant((uintptr_t)record,&output) && output==0);change_address=0;

    /* Global profile resolution rejects a copied address, duplicate IDs and
     * replaced backing storage. Only active union branches enter readback. */
    for(unsigned i=0;i<3;++i) u32(actions[i],0,101u+i);
    CHECK(st_input_find_id((uintptr_t)actions,3,102,&output,&index) && output==(uintptr_t)actions[1] && index==1);
    CHECK(!st_input_find_id((uintptr_t)actions,3,104,&output,NULL) && output==0);
    u32(actions[2],0,102);CHECK(!st_input_find_id((uintptr_t)actions,3,102,&output,NULL) && output==0);
    u32(actions[2],0,103);CHECK(!st_input_find_id(UINTPTR_MAX-40u,3,102,&output,NULL));
    unsigned char profile[0x70]={0},copy[0xB8]={0};uint32_t id=0;
    fixture_profile=(uintptr_t)profile;ptr(profile,0x20,(uintptr_t)actions);u32(profile,0x28,3);u32(profile,0x2C,3);u32(copy,0,102);
    CHECK(st_input_global_action((uintptr_t)copy,&output,&id) && output==(uintptr_t)actions[1] && id==102);
    u32(profile,0x28,2);CHECK(!st_input_global_action((uintptr_t)copy,&output,&id) && !output && !id);
    u32(profile,0x28,3);uintptr_t changed_array=(uintptr_t)actions[1];
    change_on_read((uintptr_t)profile+0x20,&changed_array,8,1);
    CHECK(!st_input_global_action((uintptr_t)copy,&output,&id) && !output && !id);change_address=0;
    ptr(profile,0x20,(uintptr_t)actions);fixture_profile=0;
    CHECK(!st_input_global_action((uintptr_t)copy,&output,&id));

    /* The native literal carries int32 only. Its inactive tail and padding
     * may contain arbitrary prior data, including bytes resembling text. */
    unsigned char literal[48];memset(literal,0xDA,sizeof(literal));StInputArgument argument;
    ptr(literal,0,fixture_base+0x75C4750u);u32(literal,8,1);u32(literal,0x28,2);
    CHECK(st_input_literal_index((uintptr_t)literal,1,&argument) && argument.value==1 && argument.argument_index==2);
    CHECK(!st_input_literal_index((uintptr_t)literal,0,&argument));
    u32(literal,8,2);CHECK(!st_input_literal_index((uintptr_t)literal,1,&argument));
    u32(literal,8,UINT32_MAX);CHECK(!st_input_literal_index((uintptr_t)literal,1,&argument));
    int32_t heap_value=0;ptr(literal,0,(fixture_base+0x75C4750u)|1u);ptr(literal,8,(uintptr_t)&heap_value);
    CHECK(st_input_literal_index((uintptr_t)literal,0,&argument));
    ptr(literal,8,0);CHECK(!st_input_literal_index((uintptr_t)literal,0,&argument));
    ptr(literal,0,fixture_base+0x75C46E0u);CHECK(!st_input_literal_index((uintptr_t)literal,0,&argument));
    ptr(literal,0,fixture_base+0x75C4750u);u32(literal,8,0);u32(literal,0x28,0);
    CHECK(!st_input_literal_index((uintptr_t)literal,0,&argument));u32(literal,0x28,2);
    uint32_t changed_index=3;change_on_read((uintptr_t)literal+0x28,&changed_index,4,1);
    CHECK(!st_input_literal_index((uintptr_t)literal,0,&argument));change_address=0;
    unsigned char nested[96]={0};u32(nested,0x20,2);u32(nested,0x24,0xFBDBDBDBu);
    ptr(nested,0x28,fixture_base+0x2BC3AB0u);u32(nested,0x40,1493);nested[0x44]=1;
    CHECK(st_input_self_argument((uintptr_t)nested,0,&argument));
    CHECK(!st_input_self_argument((uintptr_t)nested,1,&argument));
    u32(nested,0x4C,1);CHECK(!st_input_self_argument((uintptr_t)nested,0,&argument));
    u32(nested,0x4C,0);u32(nested,0x48,1);CHECK(!st_input_self_argument((uintptr_t)nested,0,&argument));
    u32(nested,0x48,0);nested[0x44]=0;CHECK(!st_input_self_argument((uintptr_t)nested,0,&argument));
    nested[0x44]=1;ptr(nested,0x28,fixture_base+0x2BC3DC0u);
    CHECK(!st_input_self_argument((uintptr_t)nested,0,&argument));

    /* A nearer final null or different typed model must never be skipped to
     * find a convenient parent. Supplied InputSetting uses its exact getter. */
    unsigned char records[128]={0};StBindingNode node={0};StInputDependency dependency;
    node.records.array=(uintptr_t)records;node.records.count=1;node.types[0]=1494;
    ptr(records,0,(uintptr_t)actions);records[0x3C]=1;
    CHECK(st_input_dependency(&node,1494,&dependency) && dependency.supplied && dependency.value==(uintptr_t)actions);
    ptr(records,0,0);CHECK(!st_input_dependency(&node,1494,&dependency));
    records[0x3C]=0;CHECK(st_input_dependency(&node,1494,&dependency) && !dependency.supplied);
    ptr(records,0,(uintptr_t)actions);CHECK(!st_input_dependency(&node,1494,&dependency));
    records[0x3C]=1;records[0x30]=1;CHECK(!st_input_dependency(&node,1494,&dependency));
    records[0x30]=0;node.records.count=2;node.types[1]=1494;
    CHECK(!st_input_dependency(&node,1494,&dependency));
    node.records.count=1;node.types[0]=1493;ZeroMemory(records,sizeof(records));
    ptr(records,0,fixture_base+0x75F34B0u);ptr(records,8,(uintptr_t)actions);
    ptr(records,0x28,fixture_base+0x2BA7010u);records[0x30]=3;records[0x3C]=1;
    CHECK(st_input_dependency(&node,1493,&dependency) && dependency.value==(uintptr_t)actions);
    ptr(records,0x28,fixture_base+0x2BA7011u);CHECK(!st_input_dependency(&node,1493,&dependency));
    ptr(records,0x28,fixture_base+0x2BA7010u);ptr(records,0,fixture_base+0x75C4750u);
    CHECK(!st_input_dependency(&node,1493,&dependency));
    printf("SETTINGS_INPUT_SELFTEST checks=%u PASS\n",checks);return 0;
}
