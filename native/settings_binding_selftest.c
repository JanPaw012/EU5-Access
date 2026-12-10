/* Synthetic compiled bindings and scalar payloads only. No EU5, native
 * callback/setter, HWND, NVDA, setting write or user configuration. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,change_address;
static SIZE_T change_size;
static unsigned change_after,change_reads;
static unsigned char change_value[8];
static unsigned char callback_vtable[2][24];
static DWORD fixture_tick=10000;
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    BOOL ok=FALSE;uintptr_t at=(uintptr_t)address;
    const unsigned vtable_rva[2]={0x630B4B0u,0x657D1B0u};
    for(unsigned i=0;i<2;++i) {
        uintptr_t first=fixture_base+vtable_rva[i];
        if(at>=first && at-first<=sizeof(callback_vtable[i]) && size<=sizeof(callback_vtable[i])-(at-first)) {
            memcpy(out,callback_vtable[i]+(at-first),size);if(got) *got=size;ok=TRUE;break;
        }
    }
    if(!ok) ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && (uintptr_t)address==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define GetTickCount() fixture_tick
#define ReadProcessMemory fixture_read
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t value) { memcpy(a+off,&value,8); }
static void word(unsigned char *a,unsigned off,int32_t value) { memcpy(a+off,&value,4); }
static void vec(unsigned char *a,unsigned off,uintptr_t values,int count) {
    ptr(a,off,values);word(a,off+8,count);word(a,off+12,count);
}
static void change_on_read(uintptr_t at,const void *value,SIZE_T size,unsigned after) {
    change_address=at;change_size=size;change_after=after;change_reads=0;memcpy(change_value,value,size);
}
static void stop_change(void) { change_address=0;SecureZeroMemory(change_value,sizeof(change_value)); }
static uint32_t float_bits(float number) { uint32_t bits;memcpy(&bits,&number,4);return bits; }
static void desired_payloads(void) {
    uint64_t bits=0; StValue value={0};
    value.kind=ST_BOOL;value.bits=0;value.value=0;value.min=0;value.max=1;value.step=1;
    CHECK(st_desired_bits(&value,NAV_TOGGLE,0,&bits) && bits==1);
    value.bits=1;value.value=1;
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,1,&bits) && bits==0);
    value.kind=ST_INT;value.bits=7;value.value=7;value.min=-10;value.max=10;value.step=4;
    CHECK(st_desired_bits(&value,NAV_RIGHT,0,&bits) && bits==10);
    CHECK(st_desired_bits(&value,NAV_LEFT,0,&bits) && bits==3);
    value.value=-9;
    CHECK(st_desired_bits(&value,NAV_LEFT,0,&bits) && (int32_t)bits==-10);
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,-4,&bits) && (int32_t)bits==-4);
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,200,&bits) && bits==10);
    bits=0x12345678u;CHECK(!st_desired_bits(&value,NAV_ACTIVATE,3.5,&bits) && bits==0x12345678u);
    value.min=-2147483648.0;value.max=2147483647.0;
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,-2147483648.0,&bits) && (int32_t)bits==INT32_MIN);
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,2147483647.0,&bits) && bits==INT32_MAX);
    value.kind=ST_ENUM;value.value=1;value.min=0;value.max=3;value.step=1;
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,2,&bits) && bits==2);
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,-1,&bits) && bits==0);
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,8,&bits) && bits==3);
    CHECK(!st_desired_bits(&value,NAV_ACTIVATE,1.25,&bits));
    value.kind=ST_FLOAT;value.value=0.75;value.min=0;value.max=1;value.step=0.5;
    CHECK(st_desired_bits(&value,NAV_RIGHT,0,&bits) && bits==float_bits(1.0f));
    CHECK(st_desired_bits(&value,NAV_LEFT,0,&bits) && bits==float_bits(0.25f));
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,0.125,&bits) && bits==float_bits(0.125f));
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,-5,&bits) && bits==float_bits(0.0f));
    CHECK(st_desired_bits(&value,NAV_ACTIVATE,5,&bits) && bits==float_bits(1.0f));
    value.min=-3.4028234663852886e38;value.max=3.4028234663852886e38;value.value=value.max;value.step=value.max;
    CHECK(st_desired_bits(&value,NAV_RIGHT,0,&bits) && bits==float_bits(3.4028234663852886e38f));
    const uint64_t special_bits[3]={0x7FF8000000000000ull,0x7FF0000000000000ull,0xFFF0000000000000ull};
    const unsigned scalar_kind[3]={ST_FLOAT,ST_INT,ST_ENUM};
    for(unsigned k=0;k<3;++k) {
        value.kind=scalar_kind[k];value.value=1;value.min=0;value.max=10;value.step=1;
        for(unsigned i=0;i<3;++i) {
            double special;memcpy(&special,&special_bits[i],8);bits=0x55;
            CHECK(!st_desired_bits(&value,NAV_ACTIVATE,special,&bits) && bits==0x55);
        }
    }
    value.kind=ST_STRING;CHECK(!st_desired_bits(&value,NAV_ACTIVATE,1,&bits));
    CHECK(st_action_kind(ST_BOOL,NAV_TOGGLE));CHECK(st_action_kind(ST_BOOL,NAV_ACTIVATE));
    CHECK(!st_action_kind(ST_BOOL,NAV_RIGHT));CHECK(!st_action_kind(ST_INT,NAV_TOGGLE));
    CHECK(st_action_kind(ST_INT,NAV_RIGHT));CHECK(st_action_kind(ST_FLOAT,NAV_LEFT));
    CHECK(st_action_kind(ST_ENUM,NAV_ACTIVATE));CHECK(!st_action_kind(ST_ENUM,NAV_RIGHT));
    CHECK(st_action_kind(ST_STRING,NAV_ACTIVATE));CHECK(!st_action_kind(ST_STRING,NAV_TOGGLE));
    CHECK(!st_action_kind(ST_STRING,NAV_LEFT));CHECK(!st_action_kind(ST_STRING,NAV_RIGHT));
    CHECK(!st_action_kind(ST_GROUP,NAV_ACTIVATE));
}
static void value_acknowledgements(void) {
    SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));CHECK(doc!=NULL);
    doc->loaded=TRUE;doc->layout.window=1;doc->model.address=2;
    SettingsItem item={0};item.page=3;item.group=4;item.entry=5;item.setting=6;item.kind=ST_FLOAT;
    item.value.kind=ST_FLOAT;item.value.bits=float_bits(1.25f);item.value.value=1.25;item.value.min=0;item.value.max=2;
    wcscpy(item.label,L"Synthetic setting");wcscpy(item.display,L"50 percent stale display");
    st_value_stamp=(StValueStamp){0};st_value_stamp.window=1;st_value_stamp.model=2;st_value_stamp.page=3;
    st_value_stamp.entry=5;st_value_stamp.setting=6;st_value_stamp.bits=item.value.bits;st_value_stamp.kind=ST_FLOAT;
    st_value_stamp.tick=fixture_tick;st_value_stamp.verified=TRUE;
    CHECK(st_value_confirmed(doc,&item));CHECK(!st_value_confirmed(NULL,&item));CHECK(!st_value_confirmed(doc,NULL));
    doc->loaded=FALSE;CHECK(!st_value_confirmed(doc,&item));doc->loaded=TRUE;
    st_value_stamp.verified=FALSE;CHECK(!st_value_confirmed(doc,&item));st_value_stamp.verified=TRUE;
    doc->layout.window=8;CHECK(!st_value_confirmed(doc,&item));doc->layout.window=1;
    doc->model.address=8;CHECK(!st_value_confirmed(doc,&item));doc->model.address=2;
    item.page=8;CHECK(!st_value_confirmed(doc,&item));item.page=3;
    item.entry=8;CHECK(!st_value_confirmed(doc,&item));item.entry=5;
    item.setting=8;CHECK(!st_value_confirmed(doc,&item));item.setting=6;
    item.kind=ST_INT;CHECK(!st_value_confirmed(doc,&item));item.kind=ST_FLOAT;
    item.value.bits=float_bits(1.0f);CHECK(!st_value_confirmed(doc,&item));item.value.bits=float_bits(1.25f);
    fixture_tick=14999;CHECK(st_value_confirmed(doc,&item));fixture_tick=15000;CHECK(!st_value_confirmed(doc,&item));
    fixture_tick=0x100;st_value_stamp.tick=0xFFFFF800u;CHECK(st_value_confirmed(doc,&item));
    st_value_stamp.tick=fixture_tick-5000;CHECK(!st_value_confirmed(doc,&item));
    st_value_stamp.tick=fixture_tick+1;CHECK(!st_value_confirmed(doc,&item));
    fixture_tick=10000;st_value_stamp.tick=fixture_tick;
    WCHAR native_display[ST_TEXT_LIMIT],native_text[2048];
    CHECK(!st_value_display(doc,&item,native_display,ST_TEXT_LIMIT) && !*native_display);
    st_value_stamp.formatted=TRUE;wcscpy(st_value_stamp.display,L"125%");
    CHECK(st_value_display(doc,&item,native_display,ST_TEXT_LIMIT) && !wcscmp(native_display,L"125%"));
    CHECK(st_scalar_caption_format(&item,native_display,native_text,2048) && wcsstr(native_text,L"125%") &&
        wcsstr(native_text,L"Synthetic setting") && !wcsstr(native_text,L"50 percent"));
    CHECK(!st_value_display(doc,&item,native_display,4) && !*native_display);
    doc->layout.window=7;CHECK(!st_value_display(doc,&item,native_display,ST_TEXT_LIMIT) && !*native_display);doc->layout.window=1;
    item.value.bits=float_bits(1.0f);CHECK(!st_value_display(doc,&item,native_display,ST_TEXT_LIMIT) && !*native_display);item.value.bits=float_bits(1.25f);
    fixture_tick=14999;CHECK(st_value_display(doc,&item,native_display,ST_TEXT_LIMIT));
    fixture_tick=15000;CHECK(!st_value_display(doc,&item,native_display,ST_TEXT_LIMIT) && !*native_display);
    fixture_tick=10000;st_value_stamp.display[0]=0;CHECK(!st_value_display(doc,&item,native_display,ST_TEXT_LIMIT) && !*native_display);
    CHECK(!st_scalar_caption_format(&item,L"",native_text,2048) && !*native_text);
    CHECK(!st_scalar_caption_format(&item,L"125%",native_text,10) && !*native_text);
    st_value_stamp.formatted=FALSE;
    SettingsUi ui={0};ui.issued_item=item;ui.issued_item.value.bits=float_bits(0.5f);ui.deadline=15000;
    CHECK(st_item_ack_mode(&ui,&item,TRUE,14999)==ST_ITEM_ACK_WAIT);
    CHECK(st_item_ack_mode(&ui,&item,TRUE,15000)==ST_ITEM_ACK_RAW);
    CHECK(st_item_ack_mode(&ui,&item,FALSE,15000)==ST_ITEM_ACK_WAIT);
    CHECK(st_item_ack_mode(NULL,&item,TRUE,15000)==ST_ITEM_ACK_WAIT);
    CHECK(st_item_ack_mode(&ui,NULL,TRUE,15000)==ST_ITEM_ACK_WAIT);
    item.entry=7;CHECK(st_item_ack_mode(&ui,&item,TRUE,15000)==ST_ITEM_ACK_WAIT);item.entry=5;
    wcscpy(item.display,L"125 percent current display");CHECK(st_item_ack_mode(&ui,&item,TRUE,14000)==ST_ITEM_ACK_GUI);
    wcscpy(item.display,ui.issued_item.display);item.value.bits=ui.issued_item.value.bits;
    CHECK(st_item_ack_mode(&ui,&item,TRUE,14000)==ST_ITEM_ACK_GUI);item.value.bits=float_bits(1.25f);
    ui.deadline=0x20;CHECK(st_item_ack_mode(&ui,&item,TRUE,0xFFFFFFF0u)==ST_ITEM_ACK_WAIT);
    CHECK(st_item_ack_mode(&ui,&item,TRUE,0x20u)==ST_ITEM_ACK_RAW);
    WCHAR text[2048];CHECK(st_numeric_fallback_format(&item,text,2048));
    CHECK(wcsstr(text,L"Synthetic setting") && wcsstr(text,L"1.25") && !wcsstr(text,L"percent") && !wcsstr(text,L"50"));
    CHECK(!st_numeric_fallback_format(&item,text,8) && !*text);
    CHECK(!st_numeric_fallback_format(NULL,text,2048) && !*text);
    CHECK(!st_numeric_fallback_format(&item,NULL,2048));CHECK(!st_numeric_fallback_format(&item,text,0));
    item.kind=ST_BOOL;CHECK(!st_numeric_fallback_format(&item,text,2048) && !*text);item.kind=ST_FLOAT;
    uint64_t nan_bits=0x7FF8000000000000ull;memcpy(&item.value.value,&nan_bits,8);
    CHECK(!st_numeric_fallback_format(&item,text,2048) && !*text);item.value.value=1.25;
    item.value.min=3;CHECK(!st_numeric_fallback_format(&item,text,2048) && !*text);item.value.min=0;
    item.label[0]=0;CHECK(!st_numeric_fallback_format(&item,text,2048) && !*text);
    item.kind=ST_STRING;item.value.bits=0;st_value_stamp.kind=ST_STRING;st_value_stamp.bits=0;
    wcscpy(item.display,L"Original draft");wcscpy(st_value_stamp.text,L"Original draft");
    CHECK(st_value_confirmed(doc,&item));
    wcscpy(item.display,L"Different draft");CHECK(!st_value_confirmed(doc,&item));
    item.display[0]=0;CHECK(!st_value_confirmed(doc,&item));
    st_value_stamp.text[0]=0;CHECK(st_value_confirmed(doc,&item));
    item.kind=ST_ENUM;CHECK(!st_value_confirmed(doc,&item));
    st_value_stamp.verified=FALSE;SecureZeroMemory(&ui,sizeof(ui));SecureZeroMemory(&item,sizeof(item));SecureZeroMemory(text,sizeof(text));
    SecureZeroMemory(native_display,sizeof(native_display));SecureZeroMemory(native_text,sizeof(native_text));
    SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);
}

static void typed_data(unsigned char *widget,unsigned char *data,unsigned char *record,unsigned type,BOOL final,uintptr_t value) {
    ptr(widget,0xE8,(uintptr_t)data);data[0x101]=1;vec(data,0x90,(uintptr_t)record,1);
    ptr(record,0,value);word(record,0x38,(int32_t)type);record[0x30]=(unsigned char)final;record[0x3C]=(unsigned char)final;
}
static void bindings(void) {
    unsigned char button[3][0xA20]={{0}},callback[3][24]={{0}},expression[3][0xD0]={{0}},actions[3][72]={{0}},deps[3][8]={{0}};
    unsigned char manager[2][0x180]={{0}},single[2][0x20]={{0}},action[2][0x270]={{0}};
    unsigned char data[5][0x110]={{0}},record[5][128]={{0}},row[0x210]={0},window[0x210]={0},other[0x210]={0};
    unsigned char model[0x80]={0},page[2][0x48]={{0}},extra_expression[0xD0]={0},extra_actions[72]={0},extra_record[128]={0};
    uintptr_t pages[2]={(uintptr_t)page[0],(uintptr_t)page[1]},row_children[3],window_children[1];
    uintptr_t w=(uintptr_t)window,r=(uintptr_t)row,m=(uintptr_t)model,ctx=(uintptr_t)other;
    SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));CHECK(doc!=NULL);
    ptr(callback_vtable[0],0x10,fixture_base+0xE75C20u);ptr(callback_vtable[1],0x10,fixture_base+0x329F550u);
    ptr(model,0,fixture_base+0x650F480u);ptr(model,0x10,fixture_base+0x650ED88u);ptr(model,0x28,w);
    ptr(model,0x60,pages[0]);vec(model,0x68,(uintptr_t)pages,2);
    for(unsigned i=0;i<2;++i) {ptr(page[i],0,fixture_base+0x650FFD0u);ptr(page[i],8,m);}
    page[0][0x40]=1;
    ptr(window,0,fixture_base+WINDOW_VTABLE_RVA);ptr(window,0xE0,ctx);vec(window,0xF8,(uintptr_t)window_children,1);window_children[0]=r;
    typed_data(window,data[4],record[4],1491,TRUE,m);
    ptr(row,0,fixture_base+WIDGET_VTABLE_RVA);ptr(row,0xE0,ctx);ptr(row,0xF0,w);vec(row,0xF8,(uintptr_t)row_children,3);
    typed_data(row,data[3],record[3],1490,TRUE,pages[0]);
    word(record[3],64+0x38,1491);word(data[3],0x98,2);word(data[3],0x9C,2);
    const unsigned wrappers[3]={0x2BA5430u,0x2BA55E0u,0x2BA56A0u};
    for(unsigned i=0;i<3;++i) {
        unsigned type=i?1491:1490;row_children[i]=(uintptr_t)button[i];
        ptr(button[i],0,fixture_base+BUTTON_VTABLE_RVA);ptr(button[i],0xE0,ctx);ptr(button[i],0xF0,r);
        typed_data(button[i],data[i],record[i],type,FALSE,0);
        ptr(callback[i],0,fixture_base+(i<2?0x630B4B0u:0x657D1B0u));ptr(callback[i],8,(uintptr_t)button[i]);
        ptr(callback[i],0x10,(uintptr_t)expression[i]);ptr(actions[i],0x40,(uintptr_t)callback[i]);
        word(expression[i],0x38,3);ptr(expression[i],0x40,fixture_base+wrappers[i]);word(expression[i],0x58,(int32_t)type);
        vec(expression[i],0xB8,(uintptr_t)deps[i],1);word(deps[i],0,(int32_t)type);
        if(i<2) {
            ptr(button[i],0xA00,(uintptr_t)manager[i]);ptr(manager[i],0x88,(uintptr_t)single[i]);
            ptr(single[i],0,fixture_base+0x631D9B8u);ptr(single[i],0x10,(uintptr_t)button[i]);
            vec(button[i],0xA08,(uintptr_t)action[i],1);vec(action[i],0,(uintptr_t)actions[i],1);word(action[i],0xD0,1);
        } else vec(button[i],0x310,(uintptr_t)actions[i],1);
    }
    doc->loaded=TRUE;doc->layout.window=w;doc->layout.context=ctx;doc->layout.button[0]=(uintptr_t)button[1];doc->layout.button[1]=(uintptr_t)button[2];
    doc->tab_count=2;doc->footer_count=2;doc->tab[0].page=pages[0];doc->tab[1].page=pages[1];doc->tab[0].widget=(uintptr_t)button[0];
    CHECK(st_model(&doc->layout,&doc->model));
    CHECK(st_button_binding(doc,ST_AREA_TABS,0));CHECK(st_button_binding(doc,ST_AREA_FOOTER,ST_RESTORE));CHECK(st_button_binding(doc,ST_AREA_FOOTER,ST_SAVE_CLOSE));
    /* Own rollback occupies a presentation slot, never a native callback. */
    doc->footer_count=3;
    CHECK(st_button_binding(doc,ST_AREA_FOOTER,0));CHECK(!st_button_binding(doc,ST_AREA_FOOTER,1));
    CHECK(st_button_binding(doc,ST_AREA_FOOTER,2));CHECK(st_footer_undo_index(doc)==1);
    doc->footer_count=6;
    CHECK(st_button_binding(doc,ST_AREA_FOOTER,0));CHECK(st_button_binding(doc,ST_AREA_FOOTER,5));
    for(unsigned i=1;i<5;++i) CHECK(!st_button_binding(doc,ST_AREA_FOOTER,i));
    CHECK(st_footer_undo_index(doc)==4);doc->footer_count=2;
    CHECK(!st_button_binding(NULL,ST_AREA_TABS,0));CHECK(!st_button_binding(doc,ST_AREA_OPTIONS,0));CHECK(!st_button_binding(doc,ST_AREA_TABS,2));CHECK(!st_button_binding(doc,ST_AREA_FOOTER,2));
    doc->loaded=FALSE;CHECK(!st_button_binding(doc,ST_AREA_TABS,0));doc->loaded=TRUE;
    doc->tab[0].page=pages[1];CHECK(!st_button_binding(doc,ST_AREA_TABS,0));doc->tab[0].page=pages[0];
    ptr(page[0],8,w);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(page[0],8,m);
    pages[1]=pages[0];CHECK(!st_button_binding(doc,ST_AREA_TABS,0));pages[1]=(uintptr_t)page[1];
    ptr(expression[0],0x40,fixture_base+wrappers[1]);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(expression[0],0x40,fixture_base+wrappers[0]);
    const unsigned expression_counts[4]={0xC,0x24,0x34,0xAC};
    for(unsigned i=0;i<4;++i) {word(expression[0],expression_counts[i],1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(expression[0],expression_counts[i],0);}
    word(expression[0],0xC4,2);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(expression[0],0xC4,1);
    word(expression[0],0x38,4);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(expression[0],0x38,3);
    word(expression[0],0x58,1491);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(expression[0],0x58,1490);
    word(deps[0],0,1491);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(deps[0],0,1490);
    expression[0][0x5C]=1;CHECK(!st_button_binding(doc,ST_AREA_TABS,0));expression[0][0x5C]=0;
    word(expression[0],0x64,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(expression[0],0x64,0);
    ptr(callback[0],8,r);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(callback[0],8,(uintptr_t)button[0]);
    ptr(callback_vtable[0],0x10,fixture_base+0xE75C21u);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(callback_vtable[0],0x10,fixture_base+0xE75C20u);
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    for(unsigned i=0;i<6;++i) {word(button[0],groups[i]+12,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(button[0],groups[i]+12,0);}
    word(button[0],0xA14,2);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(button[0],0xA14,1);
    ptr(manager[0],0x10,(uintptr_t)other);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(manager[0],0x10,0);
    ptr(manager[0],0x130,(uintptr_t)other);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(manager[0],0x130,0);
    ptr(manager[0],0x170,(uintptr_t)other);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(manager[0],0x170,0);
    ptr(single[0],0x10,r);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(single[0],0x10,(uintptr_t)button[0]);
    word(single[0],0x18,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(single[0],0x18,0);
    action[0][0x268]=1;CHECK(!st_button_binding(doc,ST_AREA_TABS,0));action[0][0x268]=0;
    word(action[0],0xD0,2);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(action[0],0xD0,1);
    for(unsigned off=0xB4;off<=0xBC;off+=4) {word(action[0],off,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(action[0],off,0);}
    word(action[0],0x2C,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(action[0],0x2C,0);
    ptr(action[0],0xC0,r);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(action[0],0xC0,0);
    ptr(action[0],0xC8,r);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(action[0],0xC8,0);
    ptr(button[2],0xA00,(uintptr_t)manager[0]);CHECK(!st_button_binding(doc,ST_AREA_FOOTER,ST_SAVE_CLOSE));ptr(button[2],0xA00,0);
    word(button[2],0x31C,2);CHECK(!st_button_binding(doc,ST_AREA_FOOTER,ST_SAVE_CLOSE));word(button[2],0x31C,1);
    word(button[2],0x328,1);CHECK(!st_button_binding(doc,ST_AREA_FOOTER,ST_SAVE_CLOSE));word(button[2],0x328,0);
    ptr(expression[2],0x40,fixture_base+wrappers[1]);CHECK(!st_button_binding(doc,ST_AREA_FOOTER,ST_SAVE_CLOSE));ptr(expression[2],0x40,fixture_base+wrappers[2]);
    /* The closest typed record controls resolution; it cannot be skipped. */
    record[0][0x30]=2;CHECK(!st_button_binding(doc,ST_AREA_TABS,0));record[0][0x30]=0;
    record[0][0x3C]=1;CHECK(!st_button_binding(doc,ST_AREA_TABS,0));record[0][0x3C]=0;
    ptr(record[0],0,pages[1]);record[0][0x30]=1;record[0][0x3C]=1;CHECK(!st_button_binding(doc,ST_AREA_TABS,0));
    ptr(record[0],0,0);record[0][0x30]=0;record[0][0x3C]=0;
    /* Tag0's inactive getter union and unrelated getter records are ignored. */
    ptr(record[0],0x28,UINTPTR_MAX);CHECK(st_button_binding(doc,ST_AREA_TABS,0));ptr(record[0],0x28,0);
    word(record[0],64+0x38,9999);record[0][64+0x30]=2;record[0][64+0x3C]=1;ptr(record[0],64,UINTPTR_MAX);ptr(record[0],64+0x28,UINTPTR_MAX);
    word(data[0],0x98,2);word(data[0],0x9C,2);CHECK(st_button_binding(doc,ST_AREA_TABS,0));
    memcpy(record[0]+64,record[0],64);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(data[0],0x9C,1);
    data[0][0x101]=0;CHECK(!st_button_binding(doc,ST_AREA_TABS,0));data[0][0x101]=1;
    ptr(data[0],0xF8,r);CHECK(st_button_binding(doc,ST_AREA_TABS,0));ptr(data[0],0xF8,w);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(data[0],0xF8,0);
    ptr(button[0],0xF0,(uintptr_t)button[0]);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(button[0],0xF0,r);
    row_children[0]=(uintptr_t)other;CHECK(!st_button_binding(doc,ST_AREA_TABS,0));row_children[0]=(uintptr_t)button[0];
    row_children[1]=row_children[0];CHECK(!st_button_binding(doc,ST_AREA_TABS,0));row_children[1]=(uintptr_t)button[1];
    ptr(row,0xE0,w);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(row,0xE0,ctx);
    word(row,0xD8,8);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));word(row,0xD8,0);
    ptr(record[3],0,pages[1]);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));ptr(record[3],0,pages[0]);
    ptr(record[4],0,r);CHECK(!st_button_binding(doc,ST_AREA_FOOTER,ST_RESTORE));ptr(record[4],0,m);
    /* Equal contents at a new address still invalidate the two-sample proof. */
    uintptr_t changed;int32_t count;unsigned char tag;
    memcpy(extra_expression,expression[0],sizeof(extra_expression));changed=(uintptr_t)extra_expression;
    change_on_read((uintptr_t)callback[0]+0x10,&changed,8,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));stop_change();ptr(callback[0],0x10,(uintptr_t)expression[0]);
    memcpy(extra_actions,actions[0],sizeof(extra_actions));changed=(uintptr_t)extra_actions;
    change_on_read((uintptr_t)action[0],&changed,8,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));stop_change();ptr(action[0],0,(uintptr_t)actions[0]);
    memcpy(extra_record,record[3],sizeof(extra_record));changed=(uintptr_t)extra_record;
    change_on_read((uintptr_t)data[3]+0x90,&changed,8,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));stop_change();ptr(data[3],0x90,(uintptr_t)record[3]);
    changed=fixture_base+wrappers[1];change_on_read((uintptr_t)expression[0]+0x40,&changed,8,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));stop_change();ptr(expression[0],0x40,fixture_base+wrappers[0]);
    count=2;change_on_read((uintptr_t)button[0]+0xA14,&count,4,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));stop_change();word(button[0],0xA14,1);
    tag=2;change_on_read((uintptr_t)record[0]+0x30,&tag,1,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));stop_change();record[0][0x30]=0;
    changed=pages[1];change_on_read((uintptr_t)record[3],&changed,8,1);CHECK(!st_button_binding(doc,ST_AREA_TABS,0));stop_change();ptr(record[3],0,pages[0]);
    CHECK(st_button_binding(doc,ST_AREA_TABS,0));CHECK(st_button_binding(doc,ST_AREA_FOOTER,ST_RESTORE));CHECK(st_button_binding(doc,ST_AREA_FOOTER,ST_SAVE_CLOSE));
    SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);
}

int main(void) {
    desired_payloads();
    value_acknowledgements();
    bindings();
    printf("SETTINGS_BINDING_SELFTEST checks=%u PASS; no EU5/native callback/setter/NVDA/config\n",checks);
    return 0;
}
