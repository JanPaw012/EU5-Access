/* Synthetic read-only Load graph fixtures. No EU5 attachment, native call,
 * window, speech, save payload, configuration or input capture. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base,change_address,private_descriptor;
static unsigned change_reads,change_after,private_reads;
static SIZE_T change_size;
static unsigned char change_value[8];
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;
    if(private_descriptor && at<private_descriptor+0x110u && size && at+size>private_descriptor) ++private_reads;
    BOOL ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && at==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#include "eu5access_inprocess.c"
#include "load_game_content.inc"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t p) { memcpy(a+off,&p,8); }
static void word(unsigned char *a,unsigned off,int32_t value) { memcpy(a+off,&value,4); }
static void vec(unsigned char *a,unsigned off,uintptr_t array,int32_t count) {
    ptr(a,off,array);word(a,off+8,count);word(a,off+12,count);
}
static void typed(unsigned char *a,unsigned off,uintptr_t model,uint32_t type) {
    ptr(a,off,model);a[off+0x30]=1;word(a,off+0x38,(int32_t)type);a[off+0x3C]=1;
}
static BOOL all_zero(const void *value,size_t length) {
    const unsigned char *b=value;for(size_t i=0;i<length;++i) if(b[i]) return FALSE;return TRUE;
}
static void change_on_read(uintptr_t at,const void *value,SIZE_T size,unsigned after) {
    change_address=at;change_size=size;change_reads=0;change_after=after;memcpy(change_value,value,size);
}
static void stop_change(void) { change_address=0;SecureZeroMemory(change_value,sizeof(change_value)); }
int main(void) {
    _Alignas(8) static unsigned char global_slots[0xD6AC0]={0};
    _Alignas(8) unsigned char outer[0x100]={0},inner[0x100]={0},container[0x100]={0},placeholder[0x100]={0};
    _Alignas(8) unsigned char outer_data[0xB0]={0},inner_data[0xB0]={0},outer_records[128]={0},inner_records[192]={0};
    _Alignas(8) unsigned char front[0x78]={0},list[0x1A8]={0},other_list[0x1A8]={0},job[0x20]={0},worker[0x68]={0};
    _Alignas(8) unsigned char group[0x90]={0},other_group[0x90]={0},save[0x80]={0},descriptor[0x110]={0};
    uintptr_t group_array[2]={(uintptr_t)group,(uintptr_t)other_group};
    const unsigned offsets[5]={0xC6FE0u,0xD69F4u,0xD6ABCu,0,0x5500u};
    const uint32_t types[5]={406,1171,1170,8,7};
    fixture_base=(uintptr_t)global_slots-0x8350924u;
    for(unsigned i=0;i<5;++i) word(global_slots,offsets[i],(int32_t)types[i]);
    ptr(outer,0xE8,(uintptr_t)outer_data);vec(outer_data,0x90,(uintptr_t)outer_records,1);
    ptr(inner,0xE8,(uintptr_t)inner_data);vec(inner_data,0x90,(uintptr_t)inner_records,3);
    typed(outer_records,0,(uintptr_t)front,types[0]);
    typed(inner_records,0,(uintptr_t)list,types[1]);typed(inner_records,64,(uintptr_t)list,types[2]);
    typed(inner_records,128,(uintptr_t)front,types[0]);
    ptr(front,0,fixture_base+0x6328FF8u);ptr(front,0x10,fixture_base+0x6329CD0u);
    ptr(front,0x28,(uintptr_t)outer);fixture_pdx(front+0x40,"mainmenu_load");
    ptr(front,0x68,(uintptr_t)container);ptr(front,0x70,(uintptr_t)list);
    ptr(list,0,fixture_base+0x642C8D0u);ptr(list,0x10,fixture_base+0x642C898u);ptr(list,0x28,(uintptr_t)inner);
    LoadGameLayout layout={0};LoadGameModel value;
    layout.view=(uintptr_t)outer;layout.inner=(uintptr_t)inner;layout.container=(uintptr_t)container;
    CHECK(ld_model(&layout,&value) && value.address==(uintptr_t)front && value.list==(uintptr_t)list &&
          value.inner==(uintptr_t)inner && value.group_count==0 && value.total_saves==0 && value.enabled);
    CHECK(value.type==406 && value.list_type==1171 && value.load_type==1170 && value.group_type==8 && value.save_type==7);
    /* Runtime IDs are read dynamically, not matched to this session's numbers. */
    for(unsigned i=0;i<5;++i) word(global_slots,offsets[i],(int32_t)(types[i]+2000u));
    word(outer_records,0x38,2406);word(inner_records,0x38,3171);word(inner_records,64+0x38,3170);word(inner_records,128+0x38,2406);
    CHECK(ld_model(&layout,&value) && value.type==2406 && value.list_type==3171 && value.group_type==2008);
    for(unsigned i=0;i<5;++i) word(global_slots,offsets[i],(int32_t)types[i]);
    word(outer_records,0x38,406);word(inner_records,0x38,1171);word(inner_records,64+0x38,1170);word(inner_records,128+0x38,406);
    for(unsigned i=0;i<5;++i) {word(global_slots,offsets[i],0);CHECK(!ld_model(&layout,&value) && all_zero(&value,sizeof(value)));word(global_slots,offsets[i],(int32_t)types[i]);}
    word(global_slots,offsets[2],1171);CHECK(!ld_model(&layout,&value));word(global_slots,offsets[2],1170);
    /* A separate mainmenu_load_window placeholder must never substitute for
     * the inner widget owned by FrontEndLoadView's actual list. */
    ptr(list,0x28,(uintptr_t)placeholder);CHECK(!ld_model(&layout,&value));ptr(list,0x28,(uintptr_t)inner);
    ptr(front,0x70,(uintptr_t)other_list);CHECK(!ld_model(&layout,&value));ptr(front,0x70,(uintptr_t)list);
    ptr(inner_records,64,(uintptr_t)other_list);CHECK(!ld_model(&layout,&value));ptr(inner_records,64,(uintptr_t)list);
    ptr(inner_records,128,(uintptr_t)other_list);CHECK(!ld_model(&layout,&value));ptr(inner_records,128,(uintptr_t)front);
    ptr(front,0x28,(uintptr_t)inner);CHECK(!ld_model(&layout,&value));ptr(front,0x28,(uintptr_t)outer);
    ptr(front,0x68,(uintptr_t)inner);CHECK(!ld_model(&layout,&value));ptr(front,0x68,(uintptr_t)container);
    fixture_pdx(front+0x40,"different_view");CHECK(!ld_model(&layout,&value));fixture_pdx(front+0x40,"mainmenu_load");
    ptr(front,0x10,fixture_base+0x6329CD1u);CHECK(!ld_model(&layout,&value));ptr(front,0x10,fixture_base+0x6329CD0u);
    ptr(list,0x10,fixture_base+0x642C899u);CHECK(!ld_model(&layout,&value));ptr(list,0x10,fixture_base+0x642C898u);
    for(unsigned tag=0;tag<4;++tag) if(tag!=1) {inner_records[0x30]=(unsigned char)tag;CHECK(!ld_model(&layout,&value));}
    inner_records[0x30]=1;inner_records[0x3C]=0;CHECK(!ld_model(&layout,&value));inner_records[0x3C]=1;
    ptr(inner_records,0x28,UINTPTR_MAX);CHECK(ld_model(&layout,&value)); /* Direct tag1 ignores getter overlap. */
    memcpy(outer_records+64,outer_records,64);vec(outer_data,0x90,(uintptr_t)outer_records,2);
    CHECK(!ld_model(&layout,&value));vec(outer_data,0x90,(uintptr_t)outer_records,1);
    word(inner_data,0x9C,33);CHECK(!ld_model(&layout,&value));word(inner_data,0x9C,3);
    word(inner_data,0x98,2);CHECK(!ld_model(&layout,&value));word(inner_data,0x98,3);
    list[0x18B]=1;CHECK(ld_model(&layout,&value) && value.pending && !value.enabled);list[0x18B]=0;
    list[0x18B]=2;CHECK(!ld_model(&layout,&value));list[0x18B]=0;
    list[0x189]=1;CHECK(ld_model(&layout,&value) && value.disabled && !value.enabled);list[0x189]=0;
    list[0x189]=2;CHECK(!ld_model(&layout,&value));list[0x189]=0;
    word(list,0x1A0,1);CHECK(ld_model(&layout,&value) && !value.enabled);word(list,0x1A0,-1);
    CHECK(ld_model(&layout,&value) && value.enabled);word(list,0x1A0,0);
    ptr(list,0x180,(uintptr_t)job);CHECK(ld_model(&layout,&value) && value.enabled);
    ptr(job,0x18,(uintptr_t)worker);
    for(unsigned phase=0;phase<5;++phase) {word(worker,0x60,(int32_t)phase);CHECK(ld_model(&layout,&value) && value.enabled==(phase==2 || phase==3));}
    ptr(list,0x180,0);
    vec(list,0x168,(uintptr_t)group_array,1);ptr(group,0,fixture_base+0x642C528u);
    vec(group,0x70,(uintptr_t)save,1);word(group,0x88,17);ptr(save,0x60,(uintptr_t)descriptor);word(save,0x68,23);
    private_descriptor=(uintptr_t)descriptor;
    CHECK(ld_model(&layout,&value) && value.group_count==1 && value.total_saves==1 && value.enabled);
    CHECK(private_reads==0); /* Metadata never touches save labels, paths or dates. */
    group[0x8C]=2;CHECK(!ld_model(&layout,&value));group[0x8C]=0;
    save[0x6C]=2;CHECK(!ld_model(&layout,&value));save[0x6C]=0;
    ptr(save,0x60,0);CHECK(!ld_model(&layout,&value));ptr(save,0x60,(uintptr_t)descriptor);
    word(group,0x7C,0);CHECK(!ld_model(&layout,&value));word(group,0x7C,1);
    ptr(group,0,fixture_base+0x642C529u);CHECK(!ld_model(&layout,&value));ptr(group,0,fixture_base+0x642C528u);
    vec(list,0x168,(uintptr_t)group_array,2);group_array[1]=group_array[0];CHECK(!ld_model(&layout,&value));group_array[1]=(uintptr_t)other_group;
    memcpy(other_group,group,sizeof(group));CHECK(!ld_model(&layout,&value));word(other_group,0x88,18);
    CHECK(ld_model(&layout,&value) && value.total_saves==2);vec(list,0x168,(uintptr_t)group_array,1);
    word(list,0x174,257);CHECK(!ld_model(&layout,&value));word(list,0x174,1);
    word(list,0x170,4097);CHECK(!ld_model(&layout,&value));word(list,0x170,1);
    int32_t changed_count=0;change_on_read((uintptr_t)list+0x174,&changed_count,4,1);
    CHECK(!ld_model(&layout,&value) && all_zero(&value,sizeof(value)));stop_change();word(list,0x174,1);
    unsigned char changed_pending=1;change_on_read((uintptr_t)list+0x18B,&changed_pending,1,1);
    CHECK(!ld_model(&layout,&value));stop_change();list[0x18B]=0;
    uintptr_t changed_list=(uintptr_t)other_list;change_on_read((uintptr_t)front+0x70,&changed_list,8,1);
    CHECK(!ld_model(&layout,&value));stop_change();ptr(front,0x70,(uintptr_t)list);
    int32_t changed_type=407;change_on_read((uintptr_t)global_slots+offsets[0],&changed_type,4,1);
    CHECK(!ld_model(&layout,&value));stop_change();word(global_slots,offsets[0],406);
    CHECK(private_reads==0 && ld_model(&layout,&value));
    LoadGameVector vector;word(list,0x170,-1);word(list,0x174,-1);
    CHECK(!ld_vector((uintptr_t)list+0x168,LD_GROUP_LIMIT,8,&vector) && all_zero(&vector,sizeof(vector)));
    vec(list,0x168,0,0);CHECK(ld_model(&layout,&value) && !value.group_count && !value.total_saves && value.enabled);
    printf("load_game_content_selftest: %u checks PASS\n",checks);return 0;
}
