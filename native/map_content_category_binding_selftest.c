/* Owned-memory tests of Category/Item/Vars, public compiled operands and the
 * actual speech transaction with its raw expansion/child stamps. No EU5,
 * native evaluation, live read, input or configuration. The outer selected
 * Country/provider/session envelope is substituted, not a live proof. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MPP_DEPTH_LIMIT 32u
#define MPP_NODE_LIMIT 32u
#define MPP_TEXT_LIMIT 4u
#define MPP_CHILD_LIMIT 512u
#define MPP_TEXT_CAPACITY 128u
#define MPP_SPEECH_FRAGMENT 1800u
#define ST_BINDING_RECORDS 32
#define BUTTON_VTABLE_RVA 0x631BF20u
#define TEXT_VTABLE_RVA 0x630BC60u
#define TESTER_ROW_VTABLE_RVA 0x630F7E0u
#define UBER_WIDGET_VTABLE_RVA 0x6315CE8u
typedef struct LoadGameVector {uintptr_t array;int32_t capacity,count;} LoadGameVector;
typedef struct AmBindingVector {uintptr_t array;int32_t capacity,count;} AmBindingVector;
typedef struct StBindingNode {
    uintptr_t widget,vtable,context,parent,data,redirect,record,value;
    AmBindingVector children,records;uint32_t flags,types[ST_BINDING_RECORDS];
    int32_t child_index;unsigned char tag,supplied,initialized;
}StBindingNode;
typedef struct MpCountryPanelNode {
    uintptr_t widget,vtable,parent,context,array;uint32_t flags,alpha[2],capacity,count;unsigned slot;
}MpCountryPanelNode;
typedef struct MpCountryPanelLayout {uintptr_t country,provider;uint32_t fullref;}MpCountryPanelLayout;
typedef struct MpCountryPanelCachedNode {MpCountryPanelNode identity;unsigned parent_node;}MpCountryPanelCachedNode;
typedef struct MpCountryPanelItem {
    unsigned node,offset,length,label_node_plus1;BOOL page_notice,readable;WCHAR label[96],text[MPP_TEXT_CAPACITY];
}MpCountryPanelItem;
typedef struct MpCountryPanelDocument {
    MpCountryPanelLayout layout;MpCountryPanelCachedNode node[MPP_NODE_LIMIT];MpCountryPanelItem item[MPP_TEXT_LIMIT];
    unsigned count,node_count;BOOL loaded;
}MpCountryPanelDocument;
typedef struct MapDocument {
    struct{struct{uintptr_t context;}proof;}layout;
    struct{uintptr_t model,array;uint32_t generation,mask,count,type;unsigned char max_probe;}vars;
    uint32_t fullref;BOOL loaded;
}MapDocument;
typedef struct MpCountrySource {uintptr_t country,provider;uint32_t fullref;BOOL loaded;}MpCountrySource;
static const uintptr_t mcc_fixture_base=0x140000000ULL;
typedef struct MccFixture {
    _Alignas(8) unsigned char game[0x5A8],category[3][0x38],literal[48],indirect[16],string[16];
    uintptr_t category_array[3],item_array[4];
    uint32_t reference[3];
    _Alignas(8) unsigned char item[4][0x20];
    unsigned char private_payload[64];
    _Alignas(8) unsigned char button[0xA20],manager[0x180],mode[0x20],action[0x270];
    _Alignas(8) unsigned char callback_record[72],callback[24],expression[0xD0],nested[96],argument[32],dependency[16];
    _Alignas(8) unsigned char record[2][64],record_indirect[8];
    uint32_t record_types[2];
    _Alignas(8) unsigned char bucket[24][40],public_name[64];
    _Alignas(8) unsigned char focus_node[19][0x400],focus_data[0x110];
    uintptr_t focus_child[4][6];
    _Alignas(8) unsigned char entry_data[0x110],entry_record[2][64];
    uintptr_t entry_children[3][6],list_children[2];
    _Alignas(8) unsigned char retained_node[15][0x120];
    uintptr_t retained_child[15];
} MccFixture;
static MccFixture *mcc_fixture;
static uint32_t mcc_fixture_category_type=100u,mcc_fixture_item_type=101u;
static unsigned mcc_checks,mcc_private_reads;
static unsigned mcc_inactive_reads;
static uintptr_t mcc_callback_function;
static uintptr_t mcc_fail_address,mcc_race_trigger,mcc_race_target;
static SIZE_T mcc_race_size;
static unsigned mcc_race_after;
static unsigned char mcc_race_value[8];
static BOOL mcc_fixture_read(uintptr_t address,void *out,SIZE_T size) {
    if(address==mcc_fail_address) return FALSE;
    if(address==mcc_fixture_base+0x83B8858u && size==4u) {memcpy(out,&mcc_fixture_category_type,4u);return TRUE;}
    if(address==mcc_fixture_base+0x83B4F9Cu && size==4u) {memcpy(out,&mcc_fixture_item_type,4u);return TRUE;}
    if(address==mcc_fixture_base+0x630B4B0u+0x10u && size==8u) {memcpy(out,&mcc_callback_function,8u);return TRUE;}
    uintptr_t first=(uintptr_t)mcc_fixture;
    if(!mcc_fixture || address<first || size>sizeof(*mcc_fixture) ||
       address-first>sizeof(*mcc_fixture)-size) return FALSE;
    uintptr_t private_first=(uintptr_t)mcc_fixture->private_payload;
    if(address<private_first+sizeof(mcc_fixture->private_payload) && address+size>private_first) {
        ++mcc_private_reads;return FALSE;
    }
    uintptr_t inactive=(uintptr_t)mcc_fixture->record[0]+8u;
    if(!mcc_fixture->record[0][0x30u] && address<inactive+40u && address+size>inactive) ++mcc_inactive_reads;
    memcpy(out,(const void *)address,size);
    if(address==mcc_race_trigger && mcc_race_after && !--mcc_race_after) {
        memcpy((void *)mcc_race_target,mcc_race_value,mcc_race_size);mcc_race_trigger=0;
    }
    return TRUE;
}
static HMODULE mcc_fixture_module(const WCHAR *unused) {(void)unused;return(HMODULE)mcc_fixture_base;}
#define GetModuleHandleW mcc_fixture_module
#define read_exact mcc_fixture_read
static BOOL ld_pointer(uintptr_t p) {return p>=0x10000u && p<=0x00007FFFFFFFFFFFULL && !(p&7u);}
static BOOL ach_vt(uintptr_t p,unsigned rva) {uintptr_t vt=0;return read_exact(p,&vt,8u) && vt==mcc_fixture_base+rva;}
/* The resident vector convention, including stable active fields. No model
 * discovery stub is substituted for the helpers under test. */
static BOOL ld_vector(uintptr_t field,unsigned limit,unsigned stride,LoadGameVector *out) {
    LoadGameVector first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(field) || !stride ||
       !read_exact(field,&first.array,8u) || !read_exact(field+8u,&first.capacity,4u) ||
       !read_exact(field+12u,&first.count,4u) || first.count<0 || first.capacity<first.count ||
       (unsigned)first.count>limit || first.capacity>4096 ||
       (first.count && (!ld_pointer(first.array) || first.array>UINTPTR_MAX-(uintptr_t)first.count*stride)) ||
       !read_exact(field,&second.array,8u) || !read_exact(field+8u,&second.capacity,4u) ||
       !read_exact(field+12u,&second.count,4u) || memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}
static BOOL am_binding_vector(uintptr_t field,unsigned limit,unsigned stride,int expected,AmBindingVector *out) {
    return read_exact(field,&out->array,8u) && read_exact(field+8u,&out->capacity,4u) &&
        read_exact(field+12u,&out->count,4u) && out->count>=0 && (unsigned)out->count<=limit &&
        (expected<0 || out->count==expected) && out->capacity>=out->count && out->capacity<=4096 &&
        (!out->count || (out->array && out->array<=UINTPTR_MAX-(uintptr_t)out->count*stride));
}
/* Only the outside session/selection envelope is substituted. Actual raw
 * expansion, Item/record/path stamps and the speech transaction run below. */
struct MpContentCategoryBinding;
static BOOL mpp_node_read(uintptr_t,uintptr_t,uintptr_t,unsigned,MpCountryPanelNode *);
static BOOL mpp_node_visible(const MpCountryPanelNode *);
static BOOL st_binding_node(uintptr_t,uintptr_t,uint32_t,StBindingNode *);
static BOOL pdx_read_utf8(uintptr_t,char *,char *,unsigned,unsigned *);
static BOOL mpp_text_read(uintptr_t,WCHAR [MPP_TEXT_CAPACITY],BOOL *);
static BOOL mpp_plain_public_text(WCHAR *,unsigned);
static BOOL mpp_item_path_current(const MpCountryPanelDocument *,unsigned);
static BOOL mpp_pair_caption_current(const MpCountryPanelDocument *,const MpCountryPanelItem *,WCHAR *,unsigned);
static BOOL mcc_button_binding_seed(const MapDocument *,const MpCountrySource *,const MpCountryPanelDocument *,unsigned,struct MpContentCategoryBinding *);
static BOOL mcc_binding_current(const MapDocument *,const MpCountrySource *,const struct MpContentCategoryBinding *,struct MpContentCategoryBinding *);
static BOOL mcc_binding_matches(const struct MpContentCategoryBinding *,const struct MpContentCategoryBinding *);
#define MCC_HELPERS_ONLY
#define MCC_READ_STAMPS_TEST
#include "map_content_category_binding.inc"
#undef MCC_HELPERS_ONLY
#undef MCC_READ_STAMPS_TEST
#define CHECK(condition) do {++mcc_checks;if(!(condition)){fprintf(stderr,"FAIL line=%u\n",__LINE__);exit(1);}} while(0)
static void mcc_putp(void *address,uintptr_t value) {memcpy(address,&value,8u);}
static void mcc_put32(void *address,uint32_t value) {memcpy(address,&value,4u);}
static void mcc_vector(unsigned char *at,uintptr_t array,unsigned count,unsigned capacity) {
    mcc_putp(at,array);mcc_put32(at+8u,capacity);mcc_put32(at+12u,count);
}
static BOOL mcc_zero(const void *p,SIZE_T size) {
    const unsigned char *bytes=p;for(SIZE_T i=0;i<size;++i) if(bytes[i]) return FALSE;return TRUE;
}
static void mcc_init(void) {
    ZeroMemory(mcc_fixture,sizeof(*mcc_fixture));mcc_fail_address=mcc_race_trigger=mcc_race_target=0;
    mcc_race_after=0;mcc_race_size=0;mcc_private_reads=0;mcc_inactive_reads=0;
    mcc_fixture_category_type=100u;mcc_fixture_item_type=101u;mcc_callback_function=mcc_fixture_base+0xE75C20u;
    mcc_putp(mcc_fixture->game,mcc_fixture_base+0x6319598u);
    for(unsigned i=0;i<3u;++i) {
        mcc_fixture->category_array[i]=(uintptr_t)mcc_fixture->category[i];
        mcc_putp(mcc_fixture->category[i],mcc_fixture_base+0x639D8E8u);
        mcc_fixture->reference[i]=0x010000CBu;
        mcc_putp(mcc_fixture->category[i]+0x10u,(uintptr_t)&mcc_fixture->reference[i]);
        mcc_put32(mcc_fixture->category[i]+0x18u,i);
        mcc_vector(mcc_fixture->category[i]+0x20u,(uintptr_t)mcc_fixture->item_array,2u,4u);
    }
    for(unsigned i=0;i<4u;++i) {
        mcc_fixture->item_array[i]=(uintptr_t)mcc_fixture->item[i];
        mcc_putp(mcc_fixture->item[i],mcc_fixture_base+0x639CB00u);
    }
    mcc_vector(mcc_fixture->game+0x590u,(uintptr_t)mcc_fixture->category_array,3u,3u);
    mcc_putp(mcc_fixture->literal,mcc_fixture_base+0x75C46C8u);
    memcpy(mcc_fixture->literal+8u,"category",8u);mcc_fixture->literal[23u]=8u;
    uintptr_t button=(uintptr_t)mcc_fixture->button;
    mcc_putp(mcc_fixture->button,mcc_fixture_base+BUTTON_VTABLE_RVA);
    mcc_putp(mcc_fixture->button+0xA00u,(uintptr_t)mcc_fixture->manager);
    mcc_putp(mcc_fixture->manager,mcc_fixture_base+0x62FA988u);
    mcc_putp(mcc_fixture->manager+0x88u,(uintptr_t)mcc_fixture->mode);
    mcc_putp(mcc_fixture->mode,mcc_fixture_base+0x631D9B8u);mcc_putp(mcc_fixture->mode+0x10u,button);
    mcc_vector(mcc_fixture->button+0xA08u,(uintptr_t)mcc_fixture->action,1u,1u);
    mcc_vector(mcc_fixture->action,(uintptr_t)mcc_fixture->callback_record,1u,1u);
    mcc_fixture->action[0xD0u]=3u;
    mcc_putp(mcc_fixture->callback_record+0x40u,(uintptr_t)mcc_fixture->callback);
    mcc_putp(mcc_fixture->callback,mcc_fixture_base+0x630B4B0u);mcc_putp(mcc_fixture->callback+8u,button);
    mcc_putp(mcc_fixture->callback+0x10u,(uintptr_t)mcc_fixture->expression);
    mcc_vector(mcc_fixture->expression,(uintptr_t)mcc_fixture->nested,1u,1u);
    mcc_vector(mcc_fixture->expression+0x18u,(uintptr_t)mcc_fixture->argument,1u,1u);
    mcc_vector(mcc_fixture->expression+0xA0u,(uintptr_t)mcc_fixture->literal,1u,1u);
    mcc_vector(mcc_fixture->expression+0xB8u,(uintptr_t)mcc_fixture->dependency,2u,2u);
    mcc_put32(mcc_fixture->expression+0x38u,3u);mcc_putp(mcc_fixture->expression+0x40u,mcc_fixture_base+0x1848560u);
    mcc_put32(mcc_fixture->expression+0x58u,375u);mcc_put32(mcc_fixture->expression+0x64u,1u);
    mcc_put32(mcc_fixture->dependency,100u);mcc_put32(mcc_fixture->dependency+8u,375u);
    mcc_put32(mcc_fixture->argument+4u,1u);mcc_putp(mcc_fixture->argument+8u,mcc_fixture_base+0xE301E0u);
    mcc_put32(mcc_fixture->nested+0x20u,2u);mcc_putp(mcc_fixture->nested+0x28u,mcc_fixture_base+0x1580500u);
    mcc_put32(mcc_fixture->nested+0x40u,100u);mcc_fixture->nested[0x44u]=1u;mcc_put32(mcc_fixture->nested+0x48u,1u);
    mcc_putp(mcc_fixture->record[0],mcc_fixture_base+0x75EFA98u);
    mcc_putp(mcc_fixture->record[0]+8u,(uintptr_t)mcc_fixture->category[0]);
    mcc_putp(mcc_fixture->record[0]+0x28u,mcc_fixture_base+0x15823D0u);
    mcc_fixture->record[0][0x30u]=3u;mcc_fixture->record[0][0x3Cu]=1u;
    mcc_put32(mcc_fixture->record[0]+0x38u,100u);mcc_put32(mcc_fixture->record[1]+0x38u,24u);
    mcc_fixture->record_types[0]=100u;mcc_fixture->record_types[1]=24u;
}
static void mcc_race(uintptr_t trigger,uintptr_t target,const void *value,SIZE_T size,unsigned after) {
    CHECK(size<=sizeof(mcc_race_value) && after>0u);mcc_race_trigger=trigger;mcc_race_target=target;
    memcpy(mcc_race_value,value,size);mcc_race_size=size;mcc_race_after=after;
}
#define MCC_MODEL_REJECT() do {MpContentCategoryModel refused;memset(&refused,0xCC,sizeof(refused)); \
    CHECK(!mcc_category_model((uintptr_t)mcc_fixture->game,(uintptr_t)mcc_fixture->category[0],0x010000CBu,&refused)); \
    CHECK(mcc_zero(&refused,sizeof(refused)));CHECK(!mcc_private_reads);mcc_init();} while(0)
#define MCC_LITERAL_REJECT() do {MpContentCategoryLiteral refused;memset(&refused,0xCC,sizeof(refused)); \
    CHECK(!mcc_literal_binding((uintptr_t)mcc_fixture->literal,&refused)); \
    CHECK(mcc_zero(&refused,sizeof(refused)));CHECK(!mcc_private_reads);mcc_init();} while(0)
static void mcc_model_tests(void) {
    MpContentCategoryModel a={0},b={0};
    CHECK(mcc_category_model((uintptr_t)mcc_fixture->game,(uintptr_t)mcc_fixture->category[0],0x010000CBu,&a));
    CHECK(a.fullref==0x010000CBu && a.country_reference==(uintptr_t)&mcc_fixture->reference[0]);
    CHECK(a.categories.count==3 && a.items.count==2 && a.index==0u && a.category_type==100u && a.item_type==101u);
    CHECK(mcc_category_model((uintptr_t)mcc_fixture->game,(uintptr_t)mcc_fixture->category[1],0x010000CBu,&b));
    CHECK(b.index==1u && b.country_reference==(uintptr_t)&mcc_fixture->reference[1]);
    mcc_fixture->reference[0]=0u;
    CHECK(mcc_category_model((uintptr_t)mcc_fixture->game,(uintptr_t)mcc_fixture->category[0],0u,&b));
    CHECK(b.fullref==0u);mcc_init();
    /* Other source categories may be empty; Items may overlap between groups.
     * The target has actual visible nonempty items, not disjoint itemsets. */
    mcc_vector(mcc_fixture->category[1]+0x20u,0,0u,0u);
    CHECK(mcc_category_model((uintptr_t)mcc_fixture->game,(uintptr_t)mcc_fixture->category[0],0x010000CBu,&b));
    CHECK(!memcmp(&a,&b,sizeof(a)));mcc_init();
    mcc_putp(mcc_fixture->game,mcc_fixture_base+0x647BAA0u);MCC_MODEL_REJECT();
    mcc_putp(mcc_fixture->category[0],mcc_fixture_base+0x639ECB8u);MCC_MODEL_REJECT();
    mcc_putp(mcc_fixture->category[2],mcc_fixture_base+0x639CB00u);MCC_MODEL_REJECT();
    mcc_fixture->category_array[1]=mcc_fixture->category_array[0];MCC_MODEL_REJECT();
    mcc_fixture->category_array[0]=(uintptr_t)mcc_fixture->item[0];MCC_MODEL_REJECT();
    mcc_fixture->reference[0]=0x020000CBu;MCC_MODEL_REJECT();
    mcc_putp(mcc_fixture->category[0]+0x10u,(uintptr_t)mcc_fixture->category[0]);MCC_MODEL_REJECT();
    mcc_putp(mcc_fixture->category[0]+0x10u,0u);MCC_MODEL_REJECT();
    mcc_put32(mcc_fixture->game+0x59Cu,0u);MCC_MODEL_REJECT();
    mcc_put32(mcc_fixture->game+0x59Cu,UINT32_MAX);MCC_MODEL_REJECT();
    mcc_put32(mcc_fixture->game+0x59Cu,MCC_CATEGORY_LIMIT+1u);MCC_MODEL_REJECT();
    mcc_put32(mcc_fixture->game+0x598u,2u);MCC_MODEL_REJECT();
    mcc_put32(mcc_fixture->game+0x598u,4097u);MCC_MODEL_REJECT();
    mcc_vector(mcc_fixture->category[0]+0x20u,0u,0u,0u);MCC_MODEL_REJECT();
    mcc_put32(mcc_fixture->category[0]+0x2Cu,MCC_ITEM_LIMIT+1u);MCC_MODEL_REJECT();
    mcc_fixture_category_type=0u;MCC_MODEL_REJECT();
    mcc_fixture_item_type=0x10000u;MCC_MODEL_REJECT();
    mcc_fixture_item_type=mcc_fixture_category_type;MCC_MODEL_REJECT();
    mcc_fail_address=(uintptr_t)mcc_fixture->category[0]+0x18u;MCC_MODEL_REJECT();
    CHECK(!mcc_category_model(0u,(uintptr_t)mcc_fixture->category[0],0u,&a));
    CHECK(!mcc_category_model((uintptr_t)mcc_fixture->game,(uintptr_t)mcc_fixture->category[0],UINT32_MAX,&a));
    CHECK(!mcc_category_model((uintptr_t)mcc_fixture->game,(uintptr_t)mcc_fixture->category[0],0u,NULL));
    uint32_t other=0x020000CBu;
    mcc_race((uintptr_t)&mcc_fixture->reference[0],(uintptr_t)&mcc_fixture->reference[0],&other,4u,1u);MCC_MODEL_REJECT();
    uintptr_t pointer=(uintptr_t)mcc_fixture->category[1];
    mcc_race((uintptr_t)&mcc_fixture->category_array[0],(uintptr_t)&mcc_fixture->category_array[0],&pointer,8u,1u);MCC_MODEL_REJECT();
    uint32_t kind=3u;
    mcc_race((uintptr_t)mcc_fixture->category[0]+0x18u,(uintptr_t)mcc_fixture->category[0]+0x18u,&kind,4u,1u);MCC_MODEL_REJECT();
}
static void mcc_literal_tests(void) {
    MpContentCategoryLiteral a={0},b={0};
    CHECK(mcc_literal_binding((uintptr_t)mcc_fixture->literal,&a));
    CHECK(a.length==8u && a.tag==8 && a.argument_index==0u && !memcmp(a.bytes,"category",8u));
    /* The inline capacity/padding bytes aren't part of active PdxString. */
    memset(mcc_fixture->literal+16u,0xCC,7u);memcpy(mcc_fixture->literal+8u,"category",8u);
    CHECK(mcc_literal_binding((uintptr_t)mcc_fixture->literal,&b));
    CHECK(!memcmp(&a,&b,sizeof(a)));mcc_init();
    mcc_putp(mcc_fixture->literal,mcc_fixture_base+0x75C46C9u);
    mcc_putp(mcc_fixture->literal+8u,(uintptr_t)mcc_fixture->indirect);
    memcpy(mcc_fixture->indirect,"category",8u);mcc_fixture->indirect[15u]=8u;
    CHECK(mcc_literal_binding((uintptr_t)mcc_fixture->literal,&a));CHECK(a.indirect==(uintptr_t)mcc_fixture->indirect);
    mcc_putp(mcc_fixture->indirect,(uintptr_t)mcc_fixture->string);
    mcc_put32(mcc_fixture->indirect+8u,8u);mcc_put32(mcc_fixture->indirect+12u,0x80000009u);
    memcpy(mcc_fixture->string,"category",8u);
    CHECK(mcc_literal_binding((uintptr_t)mcc_fixture->literal,&a));CHECK(a.tag<0 && a.length==8u);mcc_init();
    mcc_fixture->literal[8u]='C';MCC_LITERAL_REJECT();
    mcc_fixture->literal[23u]=7u;MCC_LITERAL_REJECT();
    mcc_fixture->literal[23u]=9u;MCC_LITERAL_REJECT();
    mcc_put32(mcc_fixture->literal+0x28u,1u);MCC_LITERAL_REJECT();
    mcc_putp(mcc_fixture->literal,mcc_fixture_base+0x75C4750u);MCC_LITERAL_REJECT();
    mcc_putp(mcc_fixture->literal,mcc_fixture_base+0x75C46C9u);mcc_putp(mcc_fixture->literal+8u,0u);MCC_LITERAL_REJECT();
    mcc_fail_address=(uintptr_t)mcc_fixture->literal+23u;MCC_LITERAL_REJECT();
    CHECK(!mcc_literal_binding(0u,&a));CHECK(!mcc_literal_binding((uintptr_t)mcc_fixture->literal,NULL));
    CHECK(!mcc_private_reads);
}
static AmBindingVector mcc_records(void) {
    AmBindingVector v={(uintptr_t)mcc_fixture->record,2,2};return v;
}
#define MCC_RECORD_REJECT() do {MccCategoryRecord refused;AmBindingVector records=mcc_records(); \
    memset(&refused,0xCC,sizeof(refused)); \
    CHECK(!mcc_category_record(&records,mcc_fixture->record_types,100u,&refused)); \
    CHECK(mcc_zero(&refused,sizeof(refused)));CHECK(!mcc_private_reads);mcc_init();} while(0)
#define MCC_EVENT_REJECT() do {MccEventBinding refused;memset(&refused,0xCC,sizeof(refused)); \
    CHECK(!mcc_event_sample((uintptr_t)mcc_fixture->button,100u,375u,&refused)); \
    CHECK(mcc_zero(&refused,sizeof(refused)));CHECK(!mcc_private_reads);mcc_init();} while(0)
static void mcc_record_tests(void) {
    AmBindingVector records=mcc_records();MccCategoryRecord a={0},b={0};
    CHECK(mcc_category_record(&records,mcc_fixture->record_types,100u,&a));
    CHECK(a.supplied==1u && a.tag==3u && a.value==(uintptr_t)mcc_fixture->category[0]);
    CHECK(a.representation==(uintptr_t)mcc_fixture->record[0]+8u);
    /* Unsupplied tag0 has inactive arbitrary bytes in +8..+2F. */
    memset(mcc_fixture->record[0],0,8u);memset(mcc_fixture->record[0]+8u,0xDB,40u);
    mcc_fixture->record[0][0x30u]=0u;mcc_fixture->record[0][0x3Cu]=0u;
    CHECK(mcc_category_record(&records,mcc_fixture->record_types,100u,&b));
    CHECK(b.record==(uintptr_t)mcc_fixture->record[0] && !b.value && !b.descriptor && !b.getter && !mcc_inactive_reads);
    mcc_init();records=mcc_records();
    mcc_putp(mcc_fixture->record[0],mcc_fixture_base+0x75EFA99u);
    mcc_putp(mcc_fixture->record[0]+8u,(uintptr_t)mcc_fixture->record_indirect);
    mcc_putp(mcc_fixture->record_indirect,(uintptr_t)mcc_fixture->category[0]);
    CHECK(mcc_category_record(&records,mcc_fixture->record_types,100u,&b));
    CHECK(b.indirect==(uintptr_t)mcc_fixture->record_indirect && b.value==a.value);mcc_init();
    mcc_fixture->record[0][0x30u]=2u;MCC_RECORD_REJECT();
    mcc_fixture->record[0][0x30u]=1u;MCC_RECORD_REJECT();
    mcc_fixture->record[0][0x3Cu]=2u;MCC_RECORD_REJECT();
    mcc_putp(mcc_fixture->record[0],mcc_fixture_base+0x75EFA00u);MCC_RECORD_REJECT();
    mcc_putp(mcc_fixture->record[0]+0x28u,mcc_fixture_base+0x15824B0u);MCC_RECORD_REJECT();
    mcc_putp(mcc_fixture->record[0]+8u,(uintptr_t)mcc_fixture->item[0]);MCC_RECORD_REJECT();
    mcc_put32(mcc_fixture->record[0]+0x38u,24u);MCC_RECORD_REJECT();
    mcc_fixture->record_types[1]=100u;mcc_put32(mcc_fixture->record[1]+0x38u,100u);MCC_RECORD_REJECT();
    memset(mcc_fixture->record[0],0,8u);mcc_fixture->record[0][0x30u]=0u;
    mcc_fixture->record[0][0x3Cu]=1u;MCC_RECORD_REJECT();
    mcc_fixture->record[0][0x30u]=0u;mcc_fixture->record[0][0x3Cu]=0u;MCC_RECORD_REJECT();
    records=mcc_records();CHECK(!mcc_category_record(&records,mcc_fixture->record_types,0u,&a));
    CHECK(!mcc_category_record(NULL,mcc_fixture->record_types,100u,&a));
    CHECK(!mcc_category_record(&records,NULL,100u,&a));
    CHECK(!mcc_category_record(&records,mcc_fixture->record_types,100u,NULL));
}
static void mcc_event_tests(void) {
    MccEventBinding a={0},b={0};
    CHECK(mcc_event_sample((uintptr_t)mcc_fixture->button,100u,375u,&a));
    CHECK(a.expression.name.flag==1u && a.expression.name.argument_index==1u && a.expression.dependency==1);
    CHECK(a.expression.name.wrapper==mcc_fixture_base+0x1580500u && a.expression.wrapper==mcc_fixture_base+0x1848560u);
    CHECK(a.expression.dependencies.count==2 && a.expression.dependency_type[0]==100u && a.expression.dependency_type[1]==375u);
    memset(mcc_fixture->action+0xD1u,0xEC,3u);memset(mcc_fixture->argument+16u,0xDB,16u);
    CHECK(mcc_event_sample((uintptr_t)mcc_fixture->button,100u,375u,&b));CHECK(!memcmp(&a,&b,sizeof(a)));
    mcc_fixture->action[0xD0u]=0u;
    CHECK(mcc_event_sample((uintptr_t)mcc_fixture->button,100u,375u,&b));CHECK(memcmp(&a,&b,sizeof(a))!=0);mcc_init();
    /* Each independent primary group is refused; no partial-event shortcut. */
    const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    for(unsigned i=0;i<6u;++i) {
        mcc_vector(mcc_fixture->button+groups[i],(uintptr_t)mcc_fixture->callback_record,1u,1u);MCC_EVENT_REJECT();
    }
    mcc_putp(mcc_fixture->manager+0x10u,(uintptr_t)mcc_fixture->mode);MCC_EVENT_REJECT();
    mcc_putp(mcc_fixture->manager+0x130u,(uintptr_t)mcc_fixture->mode);MCC_EVENT_REJECT();
    mcc_putp(mcc_fixture->manager+0x170u,(uintptr_t)mcc_fixture->mode);MCC_EVENT_REJECT();
    mcc_putp(mcc_fixture->mode+0x10u,(uintptr_t)mcc_fixture->category[0]);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->mode+0x18u,1u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->button+0xA14u,2u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->action+12u,2u);MCC_EVENT_REJECT();
    for(unsigned i=0;i<3u;++i) {mcc_put32(mcc_fixture->action+0xB4u+i*4u,1u);MCC_EVENT_REJECT();}
    mcc_fixture->action[0x268u]=1u;MCC_EVENT_REJECT();
    mcc_putp(mcc_fixture->action+0xC0u,(uintptr_t)mcc_fixture->mode);MCC_EVENT_REJECT();
    mcc_putp(mcc_fixture->action+0xC8u,(uintptr_t)mcc_fixture->mode);MCC_EVENT_REJECT();
    mcc_vector(mcc_fixture->action+0x20u,(uintptr_t)mcc_fixture->dependency,1u,1u);MCC_EVENT_REJECT();
    mcc_putp(mcc_fixture->callback+8u,(uintptr_t)mcc_fixture->category[0]);MCC_EVENT_REJECT();
    mcc_callback_function=mcc_fixture_base+0x329F550u;MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->expression+0x34u,1u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->expression+0x38u,4u);MCC_EVENT_REJECT();
    mcc_putp(mcc_fixture->expression+0x40u,mcc_fixture_base+0x1848520u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->expression+0x58u,100u);MCC_EVENT_REJECT();
    mcc_fixture->expression[0x5Cu]=1u;MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->expression+0x64u,0u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->dependency,375u);mcc_put32(mcc_fixture->dependency+8u,100u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->argument,100u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->argument+4u,2u);MCC_EVENT_REJECT();
    mcc_putp(mcc_fixture->argument+8u,mcc_fixture_base+0x1580500u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->nested+12u,1u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->nested+0x1Cu,1u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->nested+0x20u,3u);MCC_EVENT_REJECT();
    mcc_putp(mcc_fixture->nested+0x28u,mcc_fixture_base+0x157D610u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->nested+0x40u,101u);MCC_EVENT_REJECT();
    mcc_fixture->nested[0x44u]=0u;MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->nested+0x48u,0u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->nested+0x4Cu,1u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->expression+12u,2u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->expression+0x24u,2u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->expression+0xACu,2u);MCC_EVENT_REJECT();
    mcc_put32(mcc_fixture->expression+0xC4u,1u);MCC_EVENT_REJECT();
    mcc_fixture->literal[8u]='C';MCC_EVENT_REJECT();
    mcc_fail_address=(uintptr_t)mcc_fixture->callback+0x10u;MCC_EVENT_REJECT();
    unsigned char enabled=1u;
    mcc_race((uintptr_t)mcc_fixture->action+0xD0u,(uintptr_t)mcc_fixture->action+0xD0u,&enabled,1u,1u);
    CHECK(mcc_event_sample((uintptr_t)mcc_fixture->button,100u,375u,&a));
    CHECK(mcc_event_sample((uintptr_t)mcc_fixture->button,100u,375u,&b));CHECK(memcmp(&a,&b,sizeof(a))!=0);mcc_init();
    CHECK(!mcc_event_sample(0u,100u,375u,&a));
    CHECK(!mcc_event_sample((uintptr_t)mcc_fixture->button,100u,100u,&a));
    CHECK(!mcc_event_sample((uintptr_t)mcc_fixture->button,100u,375u,NULL));
    CHECK(!mcc_private_reads);
}
static void mcc_vars_init(void) {
    mcc_init();unsigned index=mcc_category_hash()&15u;
    mcc_putp(mcc_fixture->game+0x518u,(uintptr_t)mcc_fixture->bucket);
    mcc_put32(mcc_fixture->game+0x508u,9u);mcc_put32(mcc_fixture->game+0x520u,1u);
    mcc_put32(mcc_fixture->game+0x524u,15u);mcc_fixture->game[0x528u]=1u;
    unsigned char *bucket=mcc_fixture->bucket[index];bucket[4u]=1u;
    memcpy(bucket+8u,"category",8u);bucket[23u]=8u;
    memcpy(bucket+24u,"Roman",5u);bucket[39u]=5u;
}
static void mcc_vars_tests(void) {
    MccVarsCategoryState a={0},b={0};BOOL expanded=TRUE;
    mcc_vars_init();unsigned index=mcc_category_hash()&15u;unsigned char *bucket=mcc_fixture->bucket[index];
    CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));
    CHECK(a.selected && a.found && a.generation==9u && a.index==index);
    CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&b));CHECK(!memcmp(&a,&b,sizeof(a)));
    CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"roman",5u,&b));CHECK(b.found && !b.selected);
    /* Never substitute a cleaned caption for the raw public GetName. */
    memcpy(mcc_fixture->public_name,"\x15" "culture Roman\x15!",16u);mcc_fixture->public_name[16u]=0;
    mcc_putp(bucket+24u,(uintptr_t)mcc_fixture->public_name);mcc_put32(bucket+32u,16u);mcc_put32(bucket+36u,0x80000011u);
    CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"\x15" "culture Roman\x15!",16u,&b));CHECK(b.selected);
    CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&b));CHECK(!b.selected);
    mcc_fixture->public_name[0]='r';CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"\x15" "culture Roman\x15!",16u,&b));CHECK(!b.selected);
    mcc_vars_init();bucket=mcc_fixture->bucket[index];
    /* Unrelated values remain unread, even with a private poisoned pointer. */
    memcpy(bucket+8u,"unrelated",9u);bucket[23u]=9u;mcc_putp(bucket+24u,(uintptr_t)mcc_fixture->private_payload);
    mcc_put32(bucket+32u,5u);mcc_put32(bucket+36u,0x80000006u);
    CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));CHECK(!a.found && !a.selected && !mcc_private_reads);
    mcc_vars_init();bucket=mcc_fixture->bucket[index];
    /* A collision is followed with the proved Robin Hood distance bound. */
    memcpy(bucket+8u,"different",9u);bucket[23u]=9u;
    unsigned char *next=mcc_fixture->bucket[index+1u];next[4u]=2u;
    memcpy(next+8u,"category",8u);next[23u]=8u;memcpy(next+24u,"Roman",5u);next[39u]=5u;
    mcc_put32(mcc_fixture->game+0x520u,2u);mcc_fixture->game[0x528u]=2u;
    CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));CHECK(a.selected && a.probe==2u);
    next[4u]=1u;CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));CHECK(!a.found);
    mcc_vars_init();bucket=mcc_fixture->bucket[index];bucket[4u]=255u;
    CHECK(!mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));CHECK(mcc_zero(&a,sizeof(a)));
    mcc_vars_init();mcc_fixture->game[0x528u]=255u;CHECK(!mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));
    mcc_vars_init();mcc_put32(mcc_fixture->game+0x524u,14u);CHECK(!mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));
    mcc_vars_init();mcc_put32(mcc_fixture->game+0x520u,17u);CHECK(!mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));
    mcc_vars_init();bucket=mcc_fixture->bucket[index];bucket[29u]=1u;CHECK(!mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));
    mcc_vars_init();mcc_fail_address=(uintptr_t)mcc_fixture->game+0x518u;
    CHECK(!mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));mcc_vars_init();
    uint32_t generation=10u;mcc_race((uintptr_t)mcc_fixture->game+0x508u,(uintptr_t)mcc_fixture->game+0x508u,&generation,4u,1u);
    CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&a));
    CHECK(mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,&b));CHECK(memcmp(&a,&b,sizeof(a))!=0);
    CHECK(!mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"",0u,&a));CHECK(!mcc_vars_category_sample(0u,"Roman",5u,&a));
    CHECK(!mcc_vars_category_sample((uintptr_t)mcc_fixture->game,"Roman",5u,NULL));
    CHECK(mcc_expanded_flags(0x4038u,0x4020u,0x4038u,0u,21u,FALSE,&expanded));CHECK(!expanded);
    CHECK(mcc_expanded_flags(0x4038u,0x4020u,0x4038u,8u,8u,FALSE,&expanded) && !expanded);
    CHECK(mcc_expanded_flags(0x4038u,0x4020u,0x4038u,15u,15u,FALSE,&expanded) && !expanded);
    CHECK(!mcc_expanded_flags(0x4038u,0x4020u,0x4038u,7u,8u,FALSE,&expanded));
    CHECK(!mcc_expanded_flags(0x4038u,0x4020u,0x4038u,9u,8u,FALSE,&expanded));
    CHECK(!mcc_expanded_flags(0x4038u,0x4038u,0x4038u,8u,8u,FALSE,&expanded));
    CHECK(!mcc_expanded_flags(0x4038u,0x4020u,0x4020u,8u,8u,FALSE,&expanded));
    CHECK(!mcc_expanded_flags(0x4038u,0x4020u,0x4038u,8u,8u,TRUE,&expanded));
    CHECK(!mcc_expanded_flags(0x4038u,0x4020u,0x4038u,MCC_ITEM_LIMIT+1u,MCC_ITEM_LIMIT+1u,FALSE,&expanded));
    CHECK(mcc_expanded_flags(0x4020u,0x4038u,0x4020u,21u,21u,TRUE,&expanded));CHECK(expanded);
    CHECK(!mcc_expanded_flags(0x4020u,0x4038u,0x4020u,20u,21u,TRUE,&expanded));
    CHECK(!mcc_expanded_flags(0x4038u,0x4020u,0x4038u,0u,21u,TRUE,&expanded));
    CHECK(!mcc_expanded_flags(0x4020u,0x4020u,0x4020u,21u,21u,TRUE,&expanded));
    CHECK(!mcc_expanded_flags(0x4038u,0x4020u,0x4038u,1u,21u,FALSE,&expanded));
    CHECK(!mcc_expanded_flags(0x4020u,0x4038u,0x4020u,0u,0u,TRUE,&expanded));
    CHECK(!mcc_expanded_flags(0x4038u,0x4020u,0x4038u,0u,21u,2,&expanded));
    CHECK(!mcc_expanded_flags(0x4038u,0x4020u,0x4038u,0u,21u,FALSE,NULL));CHECK(!mcc_private_reads);mcc_init();
}
static void mcc_item_tests(void) {
    MccContentItemModel a={0},b={0};MccCategoryRecord r={0};AmBindingVector records=mcc_records();
    CHECK(mcc_item_model_sample((uintptr_t)mcc_fixture->category[0],(uintptr_t)mcc_fixture->item[1],101u,&a));
    CHECK(a.index==1u && a.item==(uintptr_t)mcc_fixture->item[1]);
    CHECK(mcc_item_model_sample((uintptr_t)mcc_fixture->category[0],(uintptr_t)mcc_fixture->item[1],101u,&b));CHECK(!memcmp(&a,&b,sizeof(a)));
    mcc_fixture->item_array[0]=(uintptr_t)mcc_fixture->item[1];
    CHECK(!mcc_item_model_sample((uintptr_t)mcc_fixture->category[0],(uintptr_t)mcc_fixture->item[1],101u,&b));CHECK(mcc_zero(&b,sizeof(b)));mcc_init();
    CHECK(!mcc_item_model_sample((uintptr_t)mcc_fixture->category[0],(uintptr_t)mcc_fixture->item[3],101u,&b));
    CHECK(!mcc_item_model_sample((uintptr_t)mcc_fixture->category[0],(uintptr_t)mcc_fixture->item[1],100u,&b));
    mcc_putp(mcc_fixture->item[1],mcc_fixture_base+0x639D8E8u);
    CHECK(!mcc_item_model_sample((uintptr_t)mcc_fixture->category[0],(uintptr_t)mcc_fixture->item[1],101u,&b));mcc_init();
    mcc_fixture->record_types[0]=101u;mcc_put32(mcc_fixture->record[0]+0x38u,101u);
    mcc_putp(mcc_fixture->record[0],mcc_fixture_base+0x75EF9E0u);mcc_putp(mcc_fixture->record[0]+8u,(uintptr_t)mcc_fixture->item[1]);
    mcc_putp(mcc_fixture->record[0]+0x28u,mcc_fixture_base+0x1582590u);
    CHECK(mcc_item_record(&records,mcc_fixture->record_types,101u,&r));CHECK(r.value==(uintptr_t)mcc_fixture->item[1]);
    mcc_putp(mcc_fixture->record[0],mcc_fixture_base+0x75EFA98u);CHECK(!mcc_item_record(&records,mcc_fixture->record_types,101u,&r));
    mcc_putp(mcc_fixture->record[0],mcc_fixture_base+0x75EF9E0u);mcc_putp(mcc_fixture->record[0]+0x28u,mcc_fixture_base+0x15823D0u);
    CHECK(!mcc_item_record(&records,mcc_fixture->record_types,101u,&r));
    mcc_putp(mcc_fixture->record[0]+0x28u,mcc_fixture_base+0x1582590u);mcc_putp(mcc_fixture->record[0]+8u,(uintptr_t)mcc_fixture->category[0]);
    CHECK(!mcc_item_record(&records,mcc_fixture->record_types,101u,&r));
    ZeroMemory(mcc_fixture->record[0],8u);memset(mcc_fixture->record[0]+8u,0xBD,40u);
    mcc_fixture->record[0][0x30u]=0u;mcc_fixture->record[0][0x3Cu]=0u;mcc_inactive_reads=0u;
    CHECK(mcc_item_record(&records,mcc_fixture->record_types,101u,&r));CHECK(!r.value && !r.supplied && !mcc_inactive_reads);
    CHECK(!mcc_item_record(NULL,mcc_fixture->record_types,101u,&r));CHECK(!mcc_item_record(&records,NULL,101u,&r));
    CHECK(!mcc_item_record(&records,mcc_fixture->record_types,101u,NULL));CHECK(!mcc_private_reads);mcc_init();
}
static uintptr_t mcc_focus_context(void) {return(uintptr_t)mcc_fixture->focus_node[11];}
static void mcc_focus_fixture_node(unsigned index,unsigned parent,unsigned vt,unsigned flags,unsigned count,uintptr_t array) {
    unsigned char *node=mcc_fixture->focus_node[index];
    mcc_putp(node,mcc_fixture_base+vt);mcc_putp(node+0xF0u,(uintptr_t)mcc_fixture->focus_node[parent]);
    mcc_putp(node+0xE0u,mcc_focus_context());mcc_put32(node+0xD8u,flags);
    mcc_put32(node+0x110u,0x3F800000u);mcc_put32(node+0x114u,0x3F800000u);
    mcc_putp(node+0xF8u,array);mcc_put32(node+0x100u,count);mcc_put32(node+0x104u,count);
}
static void mcc_focus_init(void) {
    mcc_init();
    for(unsigned i=0;i<13u;++i) mcc_focus_fixture_node(i,3u,0x657F3A8u,0x4020u,0u,0u);
    mcc_fixture->focus_child[0][0]=(uintptr_t)mcc_fixture->focus_node[0];
    mcc_fixture->focus_child[0][1]=(uintptr_t)mcc_fixture->focus_node[3];
    mcc_fixture->focus_child[1][0]=(uintptr_t)mcc_fixture->focus_node[1];
    mcc_fixture->focus_child[1][1]=(uintptr_t)mcc_fixture->focus_node[10];
    const unsigned row[6]={6u,4u,7u,5u,8u,9u};
    for(unsigned i=0;i<6u;++i) mcc_fixture->focus_child[2][i]=(uintptr_t)mcc_fixture->focus_node[row[i]];
    mcc_fixture->focus_child[3][0]=(uintptr_t)mcc_fixture->focus_node[12];
    mcc_focus_fixture_node(12u,0u,0x630BC60u,0x4020u,0u,0u);
    mcc_focus_fixture_node(0u,1u,0x631BF20u,0x6000u,1u,(uintptr_t)mcc_fixture->focus_child[3]);
    mcc_focus_fixture_node(1u,2u,0x6315CE8u,0x4020u,2u,(uintptr_t)mcc_fixture->focus_child[0]);
    mcc_focus_fixture_node(2u,11u,0x630FE00u,0x4020u,2u,(uintptr_t)mcc_fixture->focus_child[1]);
    mcc_focus_fixture_node(3u,1u,0x630F7E0u,0x4020u,6u,(uintptr_t)mcc_fixture->focus_child[2]);
    mcc_focus_fixture_node(4u,3u,0x630BC60u,0x4020u,0u,0u);
    mcc_focus_fixture_node(5u,3u,0x630BC60u,0x4020u,0u,0u);
    mcc_putp(mcc_fixture->focus_node[2]+0xE8u,(uintptr_t)mcc_fixture->focus_data);
    mcc_fixture->focus_data[0x101u]=1u;
    mcc_vector(mcc_fixture->focus_data+0x90u,(uintptr_t)mcc_fixture->record,2u,2u);
    mcc_putp(mcc_fixture->record[0]+8u,(uintptr_t)mcc_fixture->category[1]);
}
#define MCC_FOCUS_REJECT() do {MccFocusHeader rejected;memset(&rejected,0xCC,sizeof(rejected)); \
    CHECK(!mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(), \
          (uintptr_t)mcc_fixture->focus_node[0],&rejected));CHECK(mcc_zero(&rejected,sizeof(rejected))); \
    CHECK(!mcc_private_reads);mcc_focus_init();} while(0)
static void mcc_focus_tests(void) {
    MccFocusHeader a={0},b={0};mcc_focus_init();
    uintptr_t button=(uintptr_t)mcc_fixture->focus_node[0];
    /* Include the page root's own slot, matching actual mpp_path_slots. */
    uintptr_t widget[MCC_PATH_LIMIT]={0};unsigned slot[MCC_PATH_LIMIT]={0};
    for(unsigned i=0;i<13u;++i) widget[i]=(uintptr_t)mcc_fixture->focus_node[i];
    const unsigned measured[10]={0u,0u,2u,0u,0u,0u,2u,0u,0u,2u};memcpy(slot,measured,sizeof(measured));
    CHECK(mcc_focus_content_path(13u,widget[9],widget,slot));
    CHECK(mcc_focus_content_path(10u,widget[9],widget,slot));
    CHECK(!mcc_focus_content_path(13u,widget[10],widget,slot));
    CHECK(!mcc_focus_content_path(9u,widget[9],widget,slot));
    slot[9]=0u;CHECK(!mcc_focus_content_path(13u,widget[9],widget,slot));slot[9]=2u;
    slot[6]=0u;CHECK(!mcc_focus_content_path(13u,widget[9],widget,slot));slot[6]=2u;
    slot[2]=64u;CHECK(!mcc_focus_content_path(13u,widget[9],widget,slot));slot[2]=2u;
    CHECK(!mcc_focus_content_path(MCC_PATH_LIMIT+1u,widget[9],widget,slot));
    CHECK(!mcc_focus_content_path(13u,widget[9],NULL,slot));CHECK(!mcc_focus_content_path(13u,widget[9],widget,NULL));
    CHECK(mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),button,&a));
    CHECK(a.button.widget==button && a.model.category==(uintptr_t)mcc_fixture->category[1] && a.model.index==1u);
    CHECK(a.model.fullref==0x010000CBu && a.name.widget==(uintptr_t)mcc_fixture->focus_node[4]);
    CHECK(mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),button,&b));CHECK(!memcmp(&a,&b,sizeof(a)));
    /* Another source Category is legitimate focus; this is not target-only. */
    mcc_putp(mcc_fixture->record[0]+8u,(uintptr_t)mcc_fixture->category[2]);
    CHECK(mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),button,&b));CHECK(b.model.index==2u);
    mcc_focus_init();mcc_put32(mcc_fixture->focus_node[0]+0xD8u,0xDB006000u);
    CHECK(mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),button,&b));CHECK(!memcmp(&a,&b,sizeof(a)));
    mcc_focus_init();
    CHECK(!mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x020000CBu,100u,mcc_focus_context(),button,&b));
    CHECK(!mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,101u,mcc_focus_context(),button,&b));
    CHECK(!mcc_focus_header_sample((uintptr_t)mcc_fixture->category[0],0x010000CBu,100u,mcc_focus_context(),button,&b));
    CHECK(!mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),(uintptr_t)mcc_fixture->focus_node[1],&b));
    CHECK(!mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),(uintptr_t)mcc_fixture->focus_node[4],&b));
    CHECK(!mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),0u,&b));
    CHECK(!mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,0u,button,&b));
    mcc_put32(mcc_fixture->focus_node[0]+0xD8u,0x6008u);MCC_FOCUS_REJECT();
    mcc_put32(mcc_fixture->focus_node[1]+0xD8u,0x4038u);MCC_FOCUS_REJECT();
    mcc_put32(mcc_fixture->focus_node[2]+0xD8u,0x4038u);MCC_FOCUS_REJECT();
    mcc_put32(mcc_fixture->focus_node[4]+0x110u,0u);MCC_FOCUS_REJECT();
    mcc_putp(mcc_fixture->focus_node[0]+0xE0u,(uintptr_t)mcc_fixture->focus_node[10]);MCC_FOCUS_REJECT();
    mcc_fixture->focus_child[0][0]=(uintptr_t)mcc_fixture->focus_node[4];MCC_FOCUS_REJECT();
    mcc_fixture->focus_child[1][0]=(uintptr_t)mcc_fixture->focus_node[3];MCC_FOCUS_REJECT();
    mcc_fixture->focus_child[2][0]=mcc_fixture->focus_child[2][1];MCC_FOCUS_REJECT();
    mcc_fixture->focus_child[3][0]=button;MCC_FOCUS_REJECT();
    mcc_putp(mcc_fixture->focus_node[5]+0xF0u,(uintptr_t)mcc_fixture->focus_node[2]);MCC_FOCUS_REJECT();
    mcc_put32(mcc_fixture->focus_node[3]+0x104u,5u);MCC_FOCUS_REJECT();
    mcc_put32(mcc_fixture->focus_node[2]+0x100u,1u);MCC_FOCUS_REJECT();
    mcc_fixture->focus_data[0x101u]=0u;MCC_FOCUS_REJECT();
    mcc_putp(mcc_fixture->focus_data+0xF8u,(uintptr_t)mcc_fixture->focus_node[10]);MCC_FOCUS_REJECT();
    mcc_putp(mcc_fixture->record[0]+8u,(uintptr_t)mcc_fixture->item[0]);MCC_FOCUS_REJECT();
    mcc_put32(&mcc_fixture->reference[1],0x020000CBu);MCC_FOCUS_REJECT();
    mcc_fixture->category_array[1]=(uintptr_t)mcc_fixture->category[0];MCC_FOCUS_REJECT();
    mcc_fail_address=(uintptr_t)mcc_fixture->focus_data+0x90u;MCC_FOCUS_REJECT();
    uintptr_t redirect=(uintptr_t)mcc_fixture->focus_node[11];
    mcc_race((uintptr_t)mcc_fixture->focus_data+0xF8u,(uintptr_t)mcc_fixture->focus_data+0xF8u,&redirect,8u,1u);
    CHECK(mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),button,&a));
    CHECK(mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),button,&b));CHECK(memcmp(&a,&b,sizeof(a))!=0);
    CHECK(!mcc_focus_header_sample((uintptr_t)mcc_fixture->game,0x010000CBu,100u,mcc_focus_context(),button,NULL));
    CHECK(!mcc_private_reads);mcc_init();
}
static MapDocument mcc_read_doc;
static MpCountrySource mcc_read_source;
static MpCountryPanelDocument mcc_read_panel;
static MpContentCategoryBinding mcc_read_binding;
static unsigned mcc_read_binding_calls;
static BOOL mpp_node_read(uintptr_t at,uintptr_t parent,uintptr_t context,unsigned slot,MpCountryPanelNode *out) {
    MpCountryPanelNode n={0};uint32_t raw=0;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(at) || !read_exact(at,&n.vtable,8u) || !n.vtable ||
       !read_exact(at+0xF0u,&n.parent,8u) || n.parent!=parent ||
       !read_exact(at+0xE0u,&n.context,8u) || n.context!=context || !read_exact(at+0xD8u,&raw,4u) ||
       !read_exact(at+0x110u,n.alpha,8u) || !read_exact(at+0xF8u,&n.array,8u) ||
       !read_exact(at+0x100u,&n.capacity,4u) || !read_exact(at+0x104u,&n.count,4u) ||
       n.count>MPP_CHILD_LIMIT || n.capacity<n.count || n.capacity>4096u ||
       (n.count && (!ld_pointer(n.array) || n.array>UINTPTR_MAX-(uintptr_t)n.count*8u)))return FALSE;
    n.widget=at;n.slot=slot;n.flags=raw&0xFFFFFu;*out=n;return TRUE;
}
static BOOL mpp_node_visible(const MpCountryPanelNode *n) {
    return n && !(n->flags&8u) && n->alpha[0]==0x3F800000u && n->alpha[1]==0x3F800000u;
}
static BOOL st_binding_node(uintptr_t widget,uintptr_t child,uint32_t type,StBindingNode *out) {
    ZeroMemory(out,sizeof(*out));out->widget=widget;out->child_index=-1;
    if(!read_exact(widget,&out->vtable,8u) || !read_exact(widget+0xE0u,&out->context,8u) ||
       !read_exact(widget+0xD8u,&out->flags,4u) || !read_exact(widget+0xF0u,&out->parent,8u) ||
       !read_exact(widget+0xE8u,&out->data,8u))return FALSE;
    out->flags&=0xFFFFFu;
    if(child) {
        if(!am_binding_vector(widget+0xF8u,256u,8u,-1,&out->children))return FALSE;
        for(int32_t i=0;i<out->children.count;++i) {
            uintptr_t at=0;if(!read_exact(out->children.array+(uintptr_t)i*8u,&at,8u))return FALSE;
            if(at==child) {if(out->child_index>=0)return FALSE;out->child_index=i;}
        }
        if(out->child_index<0)return FALSE;
    }
    if(!out->data)return TRUE;
    if(!read_exact(out->data+0xF8u,&out->redirect,8u) || !read_exact(out->data+0x101u,&out->initialized,1u) ||
       out->initialized!=1u || !am_binding_vector(out->data+0x90u,ST_BINDING_RECORDS,64u,-1,&out->records))return FALSE;
    for(int32_t i=0;i<out->records.count;++i) {
        uintptr_t record=out->records.array+(uintptr_t)i*64u;
        if(!read_exact(record+0x38u,&out->types[i],4u))return FALSE;
        if(out->types[i]!=type)continue;
        if(out->record || !read_exact(record,&out->value,8u) || !read_exact(record+0x30u,&out->tag,1u) ||
           !read_exact(record+0x3Cu,&out->supplied,1u) || out->tag>1u || out->supplied>1u ||
           (out->supplied?(out->tag!=1u || !out->value):(out->tag || out->value)))return FALSE;
        out->record=record;
    }
    return TRUE;
}
static BOOL pdx_read_utf8(uintptr_t at,char *out,char *repeat,unsigned capacity,unsigned *length) {
    unsigned char a[16]={0},b[16]={0};
    if(!out || !repeat || !length || !read_exact(at,a,16u) || a[15]>15u || a[15]>capacity ||
       !read_exact(at,b,16u) || memcmp(a,b,sizeof(a)))return FALSE;
    memcpy(out,a,a[15]);out[a[15]]=0;memcpy(repeat,out,a[15]+1u);*length=a[15];return TRUE;
}
static BOOL mpp_text_read(uintptr_t widget,WCHAR out[MPP_TEXT_CAPACITY],BOOL *empty) {
    char bytes[32]={0},repeat[32]={0};unsigned length=0u;out[0]=0;*empty=FALSE;
    if(!ach_vt(widget,TEXT_VTABLE_RVA) || !pdx_read_utf8(widget+0x3C8u,bytes,repeat,31u,&length) ||
       MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,out,MPP_TEXT_CAPACITY)<=0)return FALSE;
    *empty=!length;return TRUE;
}
static BOOL mpp_plain_public_text(WCHAR *text,unsigned capacity) {return capacity && text && text[0];}
static BOOL mcc_read_node_path(const MpCountryPanelDocument *p,unsigned node) {
    unsigned depth=0u;
    while(node!=UINT32_MAX && depth++<MPP_DEPTH_LIMIT) {
        if(node>=p->node_count)return FALSE;
        const MpCountryPanelCachedNode *cached=&p->node[node];MpCountryPanelNode fresh={0};uintptr_t linked=0u;
        if(!mpp_node_read(cached->identity.widget,cached->identity.parent,cached->identity.context,cached->identity.slot,&fresh) ||
           memcmp(&fresh,&cached->identity,sizeof(fresh)) || !mpp_node_visible(&fresh))return FALSE;
        if(cached->parent_node!=UINT32_MAX) {
            if(cached->parent_node>=p->node_count)return FALSE;
            const MpCountryPanelNode *parent=&p->node[cached->parent_node].identity;
            if(fresh.slot>=parent->count || !read_exact(parent->array+(uintptr_t)fresh.slot*8u,&linked,8u) || linked!=fresh.widget)return FALSE;
        }
        node=cached->parent_node;
    }
    return node==UINT32_MAX;
}
static BOOL mpp_item_path_current(const MpCountryPanelDocument *p,unsigned index) {
    return p && p->loaded && index<p->count && mcc_read_node_path(p,p->item[index].node) &&
        (!p->item[index].label_node_plus1 || mcc_read_node_path(p,p->item[index].label_node_plus1-1u));
}
static BOOL mpp_pair_caption_current(const MpCountryPanelDocument *p,const MpCountryPanelItem *item,WCHAR *out,unsigned capacity) {
    WCHAR text[MPP_TEXT_CAPACITY]={0};BOOL empty=FALSE;out[0]=0;
    if(!item->label_node_plus1 || capacity<96u)return FALSE;
    unsigned node=item->label_node_plus1-1u;
    if(node>=p->node_count || !mcc_read_node_path(p,node) ||
       !mpp_text_read(p->node[node].identity.widget,text,&empty) || empty ||
       !mpp_plain_public_text(text,MPP_TEXT_CAPACITY) || wcslen(text)>=96u || wcscmp(text,item->label) ||
       !mcc_read_node_path(p,node))return FALSE;
    wcscpy(out,text);return TRUE;
}
static BOOL mcc_button_binding_seed(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,
                                    unsigned header,MpContentCategoryBinding *out) {
    (void)d;(void)s;if(p!=&mcc_read_panel || header || !mpp_item_path_current(p,header))return FALSE;
    *out=mcc_read_binding;return TRUE;
}
static BOOL mcc_binding_current(const MapDocument *d,const MpCountrySource *s,
                                const MpContentCategoryBinding *cached,MpContentCategoryBinding *out) {
    uint32_t generation=0u;++mcc_read_binding_calls;ZeroMemory(out,sizeof(*out));
    if(!d->loaded || !s->loaded || d->fullref!=s->fullref || d->fullref!=cached->panel.fullref ||
       s->country!=cached->panel.country || s->provider!=cached->panel.provider ||
       !read_exact(d->vars.model+0x508u,&generation,4u) || generation!=d->vars.generation)return FALSE;
    *out=*cached;
    return mcc_category_model(d->vars.model,cached->model.category,d->fullref,&out->model) &&
        mcc_event_sample(cached->event.button,out->model.category_type,cached->game_type,&out->event);
}
static BOOL mcc_binding_matches(const MpContentCategoryBinding *a,const MpContentCategoryBinding *b) {
    return !memcmp(a,b,sizeof(*a));
}
static void mcc_inline_public(unsigned node,const char *text) {
    unsigned char *at=mcc_fixture->focus_node[node]+0x3C8u;SIZE_T length=strlen(text);CHECK(length<16u);
    ZeroMemory(at,16u);memcpy(at,text,length);at[15]=(unsigned char)length;
}
static void mcc_read_init(void) {
    mcc_focus_init();ZeroMemory(&mcc_read_doc,sizeof(mcc_read_doc));ZeroMemory(&mcc_read_panel,sizeof(mcc_read_panel));
    ZeroMemory(&mcc_read_binding,sizeof(mcc_read_binding));mcc_read_binding_calls=0;
    unsigned index=mcc_category_hash()&15u;unsigned char *bucket=mcc_fixture->bucket[index];
    bucket[4]=1u;memcpy(bucket+8u,"category",8u);bucket[23]=8u;memcpy(bucket+24u,"Roman",5u);bucket[39]=5u;
    mcc_putp(mcc_fixture->game+0x518u,(uintptr_t)mcc_fixture->bucket);mcc_put32(mcc_fixture->game+0x508u,9u);
    mcc_put32(mcc_fixture->game+0x520u,1u);mcc_put32(mcc_fixture->game+0x524u,15u);mcc_fixture->game[0x528u]=1u;
    mcc_fixture->list_children[0]=(uintptr_t)mcc_fixture->focus_node[13];mcc_fixture->list_children[1]=(uintptr_t)mcc_fixture->focus_node[18];
    mcc_fixture->entry_children[0][0]=(uintptr_t)mcc_fixture->focus_node[18];mcc_fixture->entry_children[0][1]=(uintptr_t)mcc_fixture->focus_node[14];
    mcc_fixture->entry_children[0][2]=(uintptr_t)mcc_fixture->focus_node[2];
    for(unsigned i=0;i<6u;++i)mcc_fixture->entry_children[1][i]=(uintptr_t)mcc_fixture->focus_node[18];
    mcc_fixture->entry_children[1][1]=(uintptr_t)mcc_fixture->focus_node[15];
    mcc_fixture->entry_children[2][0]=(uintptr_t)mcc_fixture->focus_node[16];mcc_fixture->entry_children[2][1]=(uintptr_t)mcc_fixture->focus_node[17];
    mcc_focus_fixture_node(8u,3u,0x657F3A8u,0x4020u,0u,0u);mcc_focus_fixture_node(9u,3u,0x657F3A8u,0x4038u,0u,0u);
    mcc_focus_fixture_node(10u,2u,0x630FE00u,0x4020u,2u,(uintptr_t)mcc_fixture->list_children);
    mcc_focus_fixture_node(11u,3u,UBER_WIDGET_VTABLE_RVA,0x4020u,1u,(uintptr_t)&mcc_fixture->entry_children[0][2]);
    mcc_focus_fixture_node(13u,10u,UBER_WIDGET_VTABLE_RVA,0x4020u,2u,(uintptr_t)mcc_fixture->entry_children[0]);
    mcc_focus_fixture_node(14u,13u,TESTER_ROW_VTABLE_RVA,0x4020u,6u,(uintptr_t)mcc_fixture->entry_children[1]);
    mcc_focus_fixture_node(15u,14u,0x630FE00u,0x4020u,2u,(uintptr_t)mcc_fixture->entry_children[2]);
    mcc_focus_fixture_node(16u,15u,TEXT_VTABLE_RVA,0x4020u,0u,0u);mcc_focus_fixture_node(17u,15u,TEXT_VTABLE_RVA,0x4020u,0u,0u);
    mcc_focus_fixture_node(18u,10u,UBER_WIDGET_VTABLE_RVA,0x4020u,0u,0u);
    mcc_putp(mcc_fixture->focus_node[13]+0xE8u,(uintptr_t)mcc_fixture->entry_data);mcc_fixture->entry_data[0x101u]=1u;
    mcc_vector(mcc_fixture->entry_data+0x90u,(uintptr_t)mcc_fixture->entry_record,2u,2u);
    mcc_putp(mcc_fixture->entry_record[0],mcc_fixture_base+0x75EF9E0u);
    mcc_putp(mcc_fixture->entry_record[0]+8u,(uintptr_t)mcc_fixture->item[1]);
    mcc_putp(mcc_fixture->entry_record[0]+0x28u,mcc_fixture_base+0x1582590u);
    mcc_fixture->entry_record[0][0x30u]=3u;mcc_fixture->entry_record[0][0x3Cu]=1u;
    mcc_put32(mcc_fixture->entry_record[0]+0x38u,101u);mcc_put32(mcc_fixture->entry_record[1]+0x38u,24u);
    mcc_inline_public(4u,"Roman");mcc_inline_public(5u,"2");mcc_inline_public(16u,"Legion");mcc_inline_public(17u,"Army");
    mcc_read_doc.loaded=TRUE;mcc_read_doc.fullref=0x010000CBu;mcc_read_doc.layout.proof.context=mcc_focus_context();
    mcc_read_doc.vars.model=(uintptr_t)mcc_fixture->game;mcc_read_doc.vars.array=(uintptr_t)mcc_fixture->bucket;
    mcc_read_doc.vars.generation=9u;mcc_read_doc.vars.count=1u;mcc_read_doc.vars.mask=15u;mcc_read_doc.vars.max_probe=1u;mcc_read_doc.vars.type=375u;
    mcc_read_panel.layout=(MpCountryPanelLayout){0x100000u,0x200000u,0x010000CBu};mcc_read_panel.loaded=TRUE;mcc_read_panel.count=2u;mcc_read_panel.node_count=19u;
    mcc_read_source=(MpCountrySource){0x100000u,0x200000u,0x010000CBu,TRUE};
    const unsigned parent[19]={1u,2u,11u,1u,3u,3u,3u,3u,3u,3u,2u,UINT32_MAX,0u,10u,13u,14u,15u,15u,10u};
    const unsigned slot[19]={0u,0u,0u,1u,1u,3u,0u,2u,4u,5u,1u,0u,0u,0u,1u,1u,0u,1u,1u};
    for(unsigned i=0;i<19u;++i) {
        uintptr_t widget=(uintptr_t)mcc_fixture->focus_node[i],ancestor=0u;
        CHECK(read_exact(widget+0xF0u,&ancestor,8u));mcc_read_panel.node[i].parent_node=parent[i];
        CHECK(mpp_node_read(widget,ancestor,mcc_focus_context(),slot[i],&mcc_read_panel.node[i].identity));
    }
    mcc_read_panel.item[0]=(MpCountryPanelItem){.node=5u,.length=1u,.label_node_plus1=5u,.readable=TRUE,.label=L"Roman",.text=L"2"};
    mcc_read_panel.item[1]=(MpCountryPanelItem){.node=17u,.length=4u,.label_node_plus1=17u,.readable=TRUE,.label=L"Legion",.text=L"Army"};
    mcc_read_binding.panel=mcc_read_panel.layout;mcc_read_binding.game_type=375u;mcc_read_binding.depth=4u;mcc_read_binding.category_depth=3u;
    mcc_read_binding.category_owner=(uintptr_t)mcc_fixture->focus_node[2];mcc_read_binding.event.button=(uintptr_t)mcc_fixture->button;
    mcc_read_binding.path[2]=mcc_read_panel.node[2].identity;mcc_read_binding.row=mcc_read_panel.node[3].identity;
    mcc_read_binding.label=mcc_read_panel.node[4].identity;mcc_read_binding.count=mcc_read_panel.node[5].identity;
    CHECK(mcc_category_model((uintptr_t)mcc_fixture->game,(uintptr_t)mcc_fixture->category[1],0x010000CBu,&mcc_read_binding.model));
}
static void mcc_read_transaction_tests(void) {
    WCHAR text[128];BOOL expanded=FALSE;MpContentCategoryChildBinding child={0};MccExpansionStamp stamp={0};char raw[8193],repeat[8193];
    mcc_read_init();CHECK(mcc_expansion_sample(&mcc_read_doc,&mcc_read_binding,&stamp,raw,repeat) && stamp.expanded && stamp.list.count==2u);
    CHECK(mcc_child_identity_sample(&mcc_read_doc,&mcc_read_panel,1u,&mcc_read_binding,&child));
    CHECK(child.entry_slot==0u && child.model.index==1u && child.record[3].value==(uintptr_t)mcc_fixture->item[1]);
    CHECK(mcc_read_item_current(&mcc_read_doc,&mcc_read_source,&mcc_read_panel,0u,1u,text,128u,&expanded));
    CHECK(expanded && !wcscmp(text,L"Legion: Army") && mcc_read_binding_calls==2u && !mcc_private_reads);
    for(unsigned race=0u;race<10u;++race) {
        mcc_read_init();uintptr_t trigger=(uintptr_t)mcc_fixture->focus_node[17]+0x3C8u,target=0u,value=0u;SIZE_T size=8u;
        switch(race) {
        case 0:target=(uintptr_t)mcc_fixture->entry_record[0]+8u;value=(uintptr_t)mcc_fixture->item[0];break;
        case 1:target=(uintptr_t)mcc_fixture->item_array;value=(uintptr_t)mcc_fixture->item[1];break;
        case 2:target=(uintptr_t)mcc_fixture->item[1];value=mcc_fixture_base+0x639D8E8u;break;
        case 3:target=(uintptr_t)mcc_fixture->game+0x508u;value=10u;size=4u;break;
        case 4:target=(uintptr_t)mcc_fixture->focus_node[16]+0xF0u;value=(uintptr_t)mcc_fixture->focus_node[14];break;
        case 5:target=(uintptr_t)mcc_fixture->focus_node[16]+0x3C8u;value='X';size=1u;break;
        case 6:target=(uintptr_t)mcc_fixture->focus_node[17]+0x3C8u;value='X';size=1u;break;
        case 7:target=(uintptr_t)&mcc_read_source.fullref;value=0x020000CBu;size=4u;break;
        case 8:target=(uintptr_t)mcc_fixture->list_children;value=(uintptr_t)mcc_fixture->focus_node[18];break;
        default:target=(uintptr_t)mcc_fixture->bucket[mcc_category_hash()&15u]+24u;value='X';size=1u;break;
        }
        mcc_race(trigger,target,&value,size,1u);wcscpy(text,L"stary wynik");expanded=TRUE;
        CHECK(!mcc_read_item_current(&mcc_read_doc,&mcc_read_source,&mcc_read_panel,0u,1u,text,128u,&expanded));
        CHECK(!text[0] && !expanded && !mcc_private_reads);
    }
    mcc_read_init();mcc_fail_address=(uintptr_t)mcc_fixture->entry_record[0]+0x28u;
    wcscpy(text,L"stary wynik");expanded=TRUE;
    CHECK(!mcc_read_item_current(&mcc_read_doc,&mcc_read_source,&mcc_read_panel,0u,1u,text,128u,&expanded));
    CHECK(!text[0] && !expanded && !mcc_private_reads);
    mcc_read_init();CHECK(!mcc_read_item_current(&mcc_read_doc,&mcc_read_source,&mcc_read_panel,0u,1u,text,3u,&expanded) && !text[0]);
    mcc_init();
}
static void mcc_retained_expansion_tests(void) {
    MccExpansionStamp a={0},b={0};char first[8193],second[8193],repeat[8193];
    const unsigned count[2]={8u,15u};
    for(unsigned test=0u;test<2u;++test) {
        mcc_read_init();unsigned n=count[test],index=mcc_category_hash()&15u;
        unsigned char *bucket=mcc_fixture->bucket[index];memcpy(bucket+8u,"other",5u);bucket[23u]=5u;
        mcc_put32(mcc_fixture->focus_node[8]+0xD8u,0x4038u);mcc_put32(mcc_fixture->focus_node[9]+0xD8u,0x4020u);
        mcc_put32(mcc_fixture->focus_node[10]+0xD8u,0x4038u);
        mcc_vector(mcc_fixture->focus_node[10]+0xF8u,(uintptr_t)mcc_fixture->retained_child,n,n);
        mcc_read_binding.model.items.count=(int32_t)n;mcc_read_binding.model.items.capacity=(int32_t)n;
        for(unsigned i=0u;i<n;++i) {
            unsigned char *node=mcc_fixture->retained_node[i];mcc_fixture->retained_child[i]=(uintptr_t)node;
            mcc_putp(node,mcc_fixture_base+UBER_WIDGET_VTABLE_RVA);
            mcc_putp(node+0xF0u,(uintptr_t)mcc_fixture->focus_node[10]);mcc_putp(node+0xE0u,mcc_focus_context());
            mcc_put32(node+0xD8u,0x4038u);mcc_put32(node+0x110u,0x3F800000u);mcc_put32(node+0x114u,0x3F800000u);
        }
        CHECK(mcc_expansion_sample(&mcc_read_doc,&mcc_read_binding,&a,first,repeat));
        CHECK(mcc_expansion_sample(&mcc_read_doc,&mcc_read_binding,&b,second,repeat));
        CHECK(!a.expanded && !a.vars.found && !a.vars.selected && a.list.count==n && !memcmp(&a,&b,sizeof(a)) && !strcmp(first,second));
        mcc_putp(mcc_fixture->retained_node[n-1u]+0xF0u,(uintptr_t)mcc_fixture->focus_node[2]);
        CHECK(!mcc_expansion_sample(&mcc_read_doc,&mcc_read_binding,&b,second,repeat));CHECK(mcc_zero(&b,sizeof(b)));
        mcc_putp(mcc_fixture->retained_node[n-1u]+0xF0u,(uintptr_t)mcc_fixture->focus_node[10]);
        mcc_fixture->retained_child[n-1u]=mcc_fixture->retained_child[0];
        CHECK(!mcc_expansion_sample(&mcc_read_doc,&mcc_read_binding,&b,second,repeat));CHECK(!mcc_private_reads);
    }
    mcc_init();
}
int main(void) {
    mcc_fixture=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mcc_fixture));CHECK(mcc_fixture!=NULL);
    mcc_init();mcc_model_tests();mcc_literal_tests();mcc_record_tests();mcc_event_tests();mcc_vars_tests();mcc_item_tests();mcc_focus_tests();
    mcc_read_transaction_tests();
    mcc_retained_expansion_tests();
    SecureZeroMemory(mcc_fixture,sizeof(*mcc_fixture));HeapFree(GetProcessHeap(),0,mcc_fixture);
    printf("map_content_category_binding_selftest: %u checks PASS\n",mcc_checks);return 0;
}
