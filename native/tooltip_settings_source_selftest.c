/* Own memory only. No EU5 process, getter, expression, HWND or NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,forbidden,change_address,change_destination;
static unsigned char fixture_roots[16u*16u],change_bytes[44];
static SIZE_T change_size;
static unsigned change_after,change_reads,reads,forbidden_reads;
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address,table=fixture_base+0x75DE0A8u;BOOL ok=FALSE;++reads;
    if(forbidden && at>=forbidden && at-forbidden<0x50u) {++forbidden_reads;return FALSE;}
    if(at>=table && at-table<=sizeof(fixture_roots) && size<=sizeof(fixture_roots)-(at-table)) {
        memcpy(out,fixture_roots+(at-table),size);if(got)*got=size;ok=TRUE;
    } else ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && at==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)(change_destination?change_destination:change_address),change_bytes,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include "tooltip_settings_source.inc"
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
static void ptr(unsigned char *a,unsigned offset,uintptr_t value) {memcpy(a+offset,&value,8);}
static void word(unsigned char *a,unsigned offset,uint32_t value) {memcpy(a+offset,&value,4);}
static void vec(unsigned char *a,unsigned offset,uintptr_t values,unsigned count) {
    ptr(a,offset,values);word(a,offset+8,count);word(a,offset+12,count);
}
static void string(unsigned char *a,unsigned offset,const char *value) {
    unsigned length=(unsigned)strlen(value);memset(a+offset,0,16);
    if(length<=14u) {memcpy(a+offset,value,length+1u);a[offset+15]=(unsigned char)length;}
    else {ptr(a,offset,(uintptr_t)value);word(a,offset+8,length);word(a,offset+12,(length+1u)|0x80000000u);}
}
static void node(unsigned char *a,unsigned vt,uintptr_t context,uintptr_t parent,const char *name) {
    float alpha[2]={1,1};ptr(a,0,fixture_base+vt);ptr(a,0xE0,context);ptr(a,0xF0,parent);
    memcpy(a+0x110,alpha,sizeof(alpha));string(a,0x198,name);
}
static void supply(unsigned char *widget,unsigned char *data,unsigned char *record,unsigned type,uintptr_t value) {
    ptr(widget,0xE8,(uintptr_t)data);data[0x101]=1;vec(data,0x90,(uintptr_t)record,1);
    ptr(record,0,value);record[0x30]=1;record[0x3C]=1;word(record,0x38,type);
}
typedef struct Fixture {
    unsigned char context[0x500],root[0x500],window[0x500],tools[0x500],special[0x500];
    unsigned char title[0x500],control[0x500],check[0x500],value[0x500];
    unsigned char model[0x110],page[2][0x50],group[0x60],entry[0x40],setting[0x180];
    unsigned char data[3][0x110],record[3][128],body[0x80];
    unsigned char input_button[2][0xB00],input_caption[2][0x500];
    unsigned char input_data[0x110],input_record[128],input_datasource[0xE8],input_action[2][0xB8];
    uintptr_t input_provider,input_representation,input_flow_children[3],input_grid_children[1],input_caption_children[2][1];
    char tooltip[64];
    uintptr_t root_children[3],window_children[3],control_children[1],pages[2],groups[1],entries[1];
    Menu menu;SettingsDocument *doc;SettingsItem item;TtsSettingsProof *proof;
} Fixture;
static Fixture *setup(void) {
    Fixture *f=calloc(1,sizeof(*f));CHECK(f!=NULL);
    f->doc=calloc(1,sizeof(*f->doc));f->proof=calloc(1,sizeof(*f->proof));CHECK(f->doc && f->proof);
    uintptr_t ctx=(uintptr_t)f->context,root=(uintptr_t)f->root,window=(uintptr_t)f->window;
    node(f->root,WIDGET_VTABLE_RVA,ctx,0,"_root_");
    node(f->window,WINDOW_VTABLE_RVA,ctx,root,"jomini_settings_window");
    node(f->tools,WIDGET_VTABLE_RVA,ctx,root,"_tools_dialog_");
    node(f->special,WIDGET_VTABLE_RVA,ctx,root,"_tooltip_root_");
    node(f->title,TEXT_VTABLE_RVA,ctx,window,"title");string(f->title,0x3C8,"Opcja");
    node(f->control,0x6315CE8u,ctx,window,"setting_bool");
    node(f->check,0x65728D0u,ctx,(uintptr_t)f->control,"setting_bool_cb");
    node(f->value,TEXT_VTABLE_RVA,ctx,window,"value");string(f->value,0x3C8,"Tak");
    f->root_children[0]=window;f->root_children[1]=(uintptr_t)f->tools;f->root_children[2]=(uintptr_t)f->special;
    vec(f->root,0xF8,(uintptr_t)f->root_children,3);
    f->window_children[0]=(uintptr_t)f->title;f->window_children[1]=(uintptr_t)f->control;f->window_children[2]=(uintptr_t)f->value;
    vec(f->window,0xF8,(uintptr_t)f->window_children,3);
    f->control_children[0]=(uintptr_t)f->check;vec(f->control,0xF8,(uintptr_t)f->control_children,1);
    ptr(f->context,0xD8,root);ptr(f->context,0xE0,(uintptr_t)f->special);
    ptr(f->model,0,fixture_base+0x650F480u);ptr(f->model,0x10,fixture_base+0x650ED88u);ptr(f->model,0x28,window);
    f->pages[0]=(uintptr_t)f->page[0];f->pages[1]=(uintptr_t)f->page[1];
    ptr(f->model,0x60,f->pages[0]);vec(f->model,0x68,(uintptr_t)f->pages,2);
    for(unsigned i=0;i<2u;++i) {ptr(f->page[i],0,fixture_base+0x650FFD0u);ptr(f->page[i],8,(uintptr_t)f->model);}
    f->page[0][0x40]=1;f->groups[0]=(uintptr_t)f->group;vec(f->page[0],0x20,(uintptr_t)f->groups,1);
    f->entries[0]=(uintptr_t)f->entry;vec(f->group,0x48,(uintptr_t)f->entries,1);ptr(f->entry,0x30,(uintptr_t)f->setting);
    string(f->entry,0x20,"");
    ptr(f->setting,0,fixture_base+0x65C01A8u);ptr(f->setting,0x100,fixture_base+0x75C4980u);f->setting[0x108]=1;
    supply(f->window,f->data[0],f->record[0],1491,(uintptr_t)f->model);
    supply(f->title,f->data[1],f->record[1],1532,(uintptr_t)f->entry);
    supply(f->control,f->data[2],f->record[2],1532,(uintptr_t)f->entry);
    f->menu.root_snapshot=TRUE;f->menu.panel=window;f->menu.found.tool_dialog_count=1;
    f->menu.found.tool_dialogs[0].address=(uintptr_t)f->tools;f->menu.found.tool_dialogs[0].parent=root;
    memset(fixture_roots,0,sizeof(fixture_roots));ptr(fixture_roots,0,ctx);fixture_roots[8]=1;
    f->doc->loaded=TRUE;f->doc->count=1;f->doc->tab_count=2;
    f->doc->layout.window=window;f->doc->layout.context=ctx;f->doc->layout.root=root;
    f->doc->model.address=(uintptr_t)f->model;f->doc->model.window=window;f->doc->model.data=(uintptr_t)f->data[0];
    f->doc->model.record=f->doc->model.records=(uintptr_t)f->record[0];f->doc->model.pages=(uintptr_t)f->pages;
    f->doc->model.selected=f->pages[0];f->doc->model.page_count=2;f->doc->model.selected_index=0;
    f->item.kind=ST_BOOL;f->item.page=f->pages[0];f->item.group=(uintptr_t)f->group;f->item.entry=(uintptr_t)f->entry;
    f->item.setting=(uintptr_t)f->setting;f->item.title=(uintptr_t)f->title;f->item.control=(uintptr_t)f->control;
    f->item.value_widget=(uintptr_t)f->value;f->item.enabled=TRUE;wcscpy(f->item.label,L"Opcja");wcscpy(f->item.display,L"Tak");
    CHECK(st_value(f->item.setting,ST_BOOL,0x100,&f->item.value));f->doc->item[0]=f->item;
    forbidden=(uintptr_t)f->page[1];forbidden_reads=0;return f;
}
static BOOL capture(Fixture *f) {
    return tts_settings_capture(&f->menu,f->doc,&f->item,ST_AREA_OPTIONS,0,f->item.title,f->proof);
}
static BOOL current(Fixture *f) {
    return tts_settings_current(&f->menu,f->doc,&f->item,ST_AREA_OPTIONS,0,f->item.title,f->proof);
}
static void mutations(Fixture *f) {
    CHECK(capture(f));CHECK(current(f));CHECK(forbidden_reads==0u);
    reads=0;CHECK(current(f));CHECK(reads<1000u);
    /* The builder owns these mutations. They must not invalidate our source. */
    ptr(f->title,0x1D8,(uintptr_t)f->body);ptr(f->body,0x58,(uintptr_t)f->special);
    ptr(f->title,0x1A8,(uintptr_t)f->body);word(f->setting,8,33);word(f->title,0xDC,0x1234);
    vec(f->special,0xF8,(uintptr_t)f->control_children,1);CHECK(current(f));
    f->record[1][0x30]=0;CHECK(!current(f));f->record[1][0x30]=1;
    ptr(f->record[1],0,(uintptr_t)f->group);CHECK(!current(f));ptr(f->record[1],0,f->item.entry);
    ptr(f->model,0x60,f->pages[1]);CHECK(!current(f));ptr(f->model,0x60,f->pages[0]);
    word(f->group,0x54,0);CHECK(!current(f));word(f->group,0x54,1);
    f->entries[0]=(uintptr_t)f->group;CHECK(!current(f));f->entries[0]=f->item.entry;
    f->setting[0x108]=0;CHECK(!current(f));f->setting[0x108]=1;
    word(f->control,0xD8,0x10);CHECK(!current(f));word(f->control,0xD8,0);
    word(f->context,0x2CC,1);CHECK(!current(f));word(f->context,0x2CC,0);
    ptr(f->context,0x130,(uintptr_t)f->control);CHECK(!current(f));ptr(f->context,0x130,0);
    ptr(f->context,0x118,(uintptr_t)f->control);CHECK(!current(f));ptr(f->context,0x118,0);
    fixture_roots[24]=1;CHECK(!current(f));fixture_roots[24]=0;
    string(f->value,0x3C8,"Nie");CHECK(!current(f));string(f->value,0x3C8,"Tak");
    string(f->entry,0x20,"Nowa rada");CHECK(!current(f));string(f->entry,0x20,"");
    f->window_children[0]=(uintptr_t)f->value;CHECK(!current(f));f->window_children[0]=f->item.title;
    ptr(f->title,0xF0,(uintptr_t)f->root);CHECK(!current(f));ptr(f->title,0xF0,(uintptr_t)f->window);
    CHECK(current(f));
    strcpy(f->tooltip,"Dokladna podpowiedz z modelu");string(f->entry,0x20,f->tooltip);
    CHECK(capture(f));CHECK(current(f));f->tooltip[0]='X';CHECK(!current(f));f->tooltip[0]='D';CHECK(current(f));
    string(f->entry,0x20,"");CHECK(capture(f));
    change_address=(uintptr_t)f->model+0x60;change_size=8;change_after=1;change_reads=0;
    memcpy(change_bytes,&f->pages[1],8);CHECK(!current(f));change_address=0;ptr(f->model,0x60,f->pages[0]);
    CHECK(current(f));
    /* A payload changed between st_value and its watched capture must refuse,
     * even if the type pointer itself stayed unchanged. */
    change_address=(uintptr_t)f->setting+0x100;change_destination=(uintptr_t)f->setting+0x108;
    change_size=8;change_after=3;change_reads=0;memset(change_bytes,0,8);
    CHECK(!capture(f));CHECK(!f->proof->valid);change_address=change_destination=0;f->setting[0x108]=1;
    CHECK(capture(f));
    SettingsItem unsupported=f->item;unsupported.kind=ST_BINDING;
    CHECK(!tts_settings_capture(&f->menu,f->doc,&unsupported,ST_AREA_OPTIONS,0,f->item.title,f->proof));CHECK(!f->proof->valid);
    CHECK(capture(f));
    CHECK(!tts_settings_current(&f->menu,f->doc,&f->item,ST_AREA_OPTIONS,1,f->item.title,f->proof));
    CHECK(!tts_settings_current(&f->menu,f->doc,&f->item,ST_AREA_OPTIONS,0,(uintptr_t)f->control,f->proof));
    f->proof->range_count=TTS_RANGE_LIMIT+1u;CHECK(!current(f));CHECK(capture(f));
    f->proof->range[0].length=TTS_RANGE_BYTES+1u;CHECK(!current(f));CHECK(capture(f));
    CHECK(forbidden_reads==0u);
}
static void bounds(void) {
    TtsSettingsProof *p=calloc(1,sizeof(*p));unsigned char values[513]={0};CHECK(p!=NULL);
    for(unsigned i=0;i<TTS_RANGE_LIMIT;++i)CHECK(tts_watch(p,(uintptr_t)values+i,NULL,1));
    CHECK(!tts_watch(p,(uintptr_t)values+TTS_RANGE_LIMIT,NULL,1));
    SecureZeroMemory(p,sizeof(*p));
    unsigned char *large=calloc(1,TTS_BYTES_LIMIT+TTS_RANGE_BYTES);CHECK(large!=NULL);
    for(unsigned i=0;i<TTS_BYTES_LIMIT/TTS_RANGE_BYTES;++i)
        CHECK(tts_watch(p,(uintptr_t)large+(uintptr_t)i*TTS_RANGE_BYTES,NULL,TTS_RANGE_BYTES));
    CHECK(!tts_watch(p,(uintptr_t)large+TTS_BYTES_LIMIT,NULL,TTS_RANGE_BYTES));
    CHECK(!tts_watch(p,0,NULL,1));CHECK(!tts_watch(p,(uintptr_t)large,NULL,0));
    CHECK(!tts_watch(p,UINTPTR_MAX-1u,NULL,8));free(large);free(p);
}
static Fixture *setup_input(void) {
    Fixture *f=setup();uintptr_t ctx=(uintptr_t)f->context;
    forbidden=0; /* Production row sampling validates bounded page vectors. */
    node(f->control,0x656D6E8u,ctx,(uintptr_t)f->window,"setting_input_binding");
    node(f->check,0x656BE68u,ctx,(uintptr_t)f->control,"setting_input_actions_gridbox");
    node(f->value,0x6582930u,ctx,(uintptr_t)f->check,"");
    node(f->title,TEXT_VTABLE_RVA,ctx,(uintptr_t)f->value,"action_name");string(f->title,0x3C8,"Zamknij");
    f->window_children[0]=(uintptr_t)f->control;vec(f->window,0xF8,(uintptr_t)f->window_children,1);
    f->control_children[0]=(uintptr_t)f->check;vec(f->control,0xF8,(uintptr_t)f->control_children,1);
    f->input_grid_children[0]=(uintptr_t)f->value;vec(f->check,0xF8,(uintptr_t)f->input_grid_children,1);
    f->input_flow_children[0]=(uintptr_t)f->title;
    for(unsigned i=0;i<2u;++i) {
        node(f->input_button[i],BUTTON_VTABLE_RVA,ctx,(uintptr_t)f->value,i?"input_hotkey_2":"input_hotkey_1");
        node(f->input_caption[i],TEXT_VTABLE_RVA,ctx,(uintptr_t)f->input_button[i],"key_name");
        string(f->input_caption[i],0x3C8,i?"":"ESCAPE");
        f->input_flow_children[1u+i]=(uintptr_t)f->input_button[i];
        f->input_caption_children[i][0]=(uintptr_t)f->input_caption[i];
        vec(f->input_button[i],0xF8,(uintptr_t)f->input_caption_children[i],1);
    }
    vec(f->value,0xF8,(uintptr_t)f->input_flow_children,3);
    ptr(f->setting,0,fixture_base+0x65C0630u);vec(f->setting,0x130,(uintptr_t)f->input_action,1);
    word(f->input_action[0],0,71);f->input_action[0][0x34]=7;
    f->input_action[0][0x34+0x24]=0;f->input_action[0][0x34+0x28]=1;
    word(f->page[0],0x38,ST_INPUT_PAGE_HASH);f->page[0][0x3C]=1;
    /* Source unresolved1494 and flow's supplied plain1494 are distinct from
     * the wrapper's Entry1532 and recognized dynamic1493 setting. */
    memset(f->record[1],0,sizeof(f->record[1]));word(f->record[1],0x38,1494);
    supply(f->value,f->input_data,f->input_record,1494,(uintptr_t)f->input_action);
    f->input_record[0x30]=0;
    unsigned char *dynamic=f->record[2]+64;ptr(dynamic,0,fixture_base+0x75F34B0u);
    ptr(dynamic,8,(uintptr_t)f->setting);ptr(dynamic,0x28,fixture_base+0x2BA7010u);
    dynamic[0x30]=3;dynamic[0x3C]=1;word(dynamic,0x38,1493);
    vec(f->data[2],0x90,(uintptr_t)f->record[2],2);
    f->input_provider=(uintptr_t)f->input_datasource;
    ptr(f->check,0x378,(uintptr_t)&f->input_provider);
    ptr(f->input_datasource,0,fixture_base+0x65101E8u);
    ptr(f->input_datasource,0xD8,(uintptr_t)f->setting+0x130);
    CHECK(st_model(&f->doc->layout,&f->doc->model));f->doc->count=2;
    for(unsigned i=0;i<2u;++i) {
        SettingsItem item={0},fresh={0};StInputStamp stamp={0};
        item.kind=ST_INPUT_SLOT;item.page=(uintptr_t)f->page[0];item.group=(uintptr_t)f->group;
        item.entry=(uintptr_t)f->entry;item.setting=(uintptr_t)f->setting;item.title=(uintptr_t)f->title;
        item.control=(uintptr_t)f->input_button[i];item.value_widget=(uintptr_t)f->input_caption[i];
        item.input_action=(uintptr_t)f->input_action;item.input_slot=i;
        CHECK(st_input_item_sample(f->doc,&item,&fresh,&stamp));f->doc->item[i]=fresh;
    }
    f->item=f->doc->item[0];return f;
}
static BOOL input_capture(Fixture *f,unsigned index) {
    return tts_settings_capture(&f->menu,f->doc,&f->doc->item[index],ST_AREA_OPTIONS,index,
                                f->doc->item[index].title,f->proof);
}
static BOOL input_current(Fixture *f,unsigned index) {
    return tts_settings_current(&f->menu,f->doc,&f->doc->item[index],ST_AREA_OPTIONS,index,
                                f->doc->item[index].title,f->proof);
}
static void input_mutations(Fixture *f) {
    unsigned char *key=f->input_action[0]+0x34,*dynamic=f->record[2]+64;
    CHECK(SI_INPUT_ACTIONS_ENABLED==0);
    CHECK(!wcscmp(f->doc->item[0].label,L"Zamknij. Przypisanie 1") &&
          !wcscmp(f->doc->item[1].label,L"Zamknij. Przypisanie 2"));
    CHECK(input_capture(f,0) && input_current(f,0));
    CHECK(f->proof->input_stamp.action==(uintptr_t)f->input_action && f->proof->input_stamp.slot==0 &&
          f->proof->input_stamp.present==1 && f->proof->input_stamp.tag==0 &&
          f->proof->input_stamp.bytes[0]==7);
    /* Same full SettingsItem/public captions, different live typed payload. */
    key[0]=8;CHECK(!input_current(f,0));key[0]=7;CHECK(input_current(f,0));
    key[0x20]=99;CHECK(input_current(f,0));key[0x20]=0; /* inactive tag0 storage */
    word(f->input_action[0],0,72);CHECK(!input_current(f,0));word(f->input_action[0],0,71);
    key[0x24]=2;CHECK(!input_current(f,0));key[0x24]=0;
    key[0x28]=0;CHECK(!input_current(f,0));key[0x28]=1;
    string(f->title,0x3C8,"Inna akcja");CHECK(!input_current(f,0));string(f->title,0x3C8,"Zamknij");
    string(f->input_caption[0],0x3C8,"ENTER");CHECK(!input_current(f,0));string(f->input_caption[0],0x3C8,"ESCAPE");
    f->doc->item[0].input_slot=1;CHECK(!input_current(f,0));f->doc->item[0]=f->item;
    SettingsItem foreign=f->item;foreign.input_slot=2;
    CHECK(!tts_settings_capture(&f->menu,f->doc,&foreign,ST_AREA_OPTIONS,0,foreign.title,f->proof) && !f->proof->valid);
    f->doc->item[0]=foreign;CHECK(!input_capture(f,0));f->doc->item[0]=f->item;
    CHECK(input_capture(f,0));
    f->doc->item[0].input_action=(uintptr_t)f->input_action[1];CHECK(!input_current(f,0));f->doc->item[0]=f->item;
    f->doc->item[0].control=(uintptr_t)f->input_button[1];CHECK(!input_current(f,0));f->doc->item[0]=f->item;
    CHECK(!tts_settings_current(&f->menu,f->doc,&f->item,ST_AREA_OPTIONS,1,f->item.title,f->proof));
    CHECK(!tts_settings_capture(&f->menu,f->doc,&f->item,ST_AREA_OPTIONS,0,f->item.control,f->proof));
    CHECK(input_capture(f,0));
    ptr(f->input_record,0,(uintptr_t)f->input_action[1]);CHECK(!input_current(f,0));
    ptr(f->input_record,0,(uintptr_t)f->input_action);
    f->input_record[0x30]=1;CHECK(!input_current(f,0));f->input_record[0x30]=0;
    ptr(f->data[1],0xF8,(uintptr_t)f->input_button[1]);CHECK(!input_current(f,0));
    CHECK(!input_capture(f,0));ptr(f->data[1],0xF8,0);
    CHECK(input_capture(f,0));
    /* A nearer unknown/foreign/final-null or duplicate model cannot be
     * bypassed just because the ancestor flow still names the right action. */
    ptr(f->record[1],0,(uintptr_t)f->input_action[1]);f->record[1][0x3C]=1;
    CHECK(!input_capture(f,0));ptr(f->record[1],0,0);CHECK(!input_capture(f,0));
    f->record[1][0x3C]=0;f->record[1][0x30]=3;CHECK(!input_capture(f,0));f->record[1][0x30]=0;
    memcpy(f->record[1]+64,f->record[1],64);vec(f->data[1],0x90,(uintptr_t)f->record[1],2);
    CHECK(!input_capture(f,0));vec(f->data[1],0x90,(uintptr_t)f->record[1],1);
    ptr(f->data[1],0xF8,(uintptr_t)f->value);CHECK(input_capture(f,0) && input_current(f,0));
    ptr(f->data[1],0xF8,0);CHECK(!input_current(f,0));CHECK(input_capture(f,0));
    ptr(dynamic,0x28,fixture_base+0x2BA7011u);CHECK(!input_current(f,0));ptr(dynamic,0x28,fixture_base+0x2BA7010u);
    ptr(dynamic,8,(uintptr_t)f->group);CHECK(!input_current(f,0));ptr(dynamic,8,(uintptr_t)f->setting);
    f->input_representation=(uintptr_t)f->setting;
    ptr(dynamic,0,(fixture_base+0x75F34B0u)|1u);ptr(dynamic,8,(uintptr_t)&f->input_representation);
    CHECK(input_capture(f,0) && input_current(f,0));
    f->input_representation=(uintptr_t)f->group;CHECK(!input_current(f,0));f->input_representation=(uintptr_t)f->setting;
    ptr(dynamic,0,fixture_base+0x75F34B0u);ptr(dynamic,8,(uintptr_t)f->setting);
    CHECK(input_capture(f,0));
    ptr(f->input_datasource,0xD8,(uintptr_t)f->setting+0x128);CHECK(!input_current(f,0));
    ptr(f->input_datasource,0xD8,(uintptr_t)f->setting+0x130);
    f->input_datasource[0xE0]=1;CHECK(!input_current(f,0));f->input_datasource[0xE0]=0;
    f->input_grid_children[0]=(uintptr_t)f->control;CHECK(!input_current(f,0));f->input_grid_children[0]=(uintptr_t)f->value;
    ptr(f->title,0xF0,(uintptr_t)f->window);CHECK(!input_current(f,0));ptr(f->title,0xF0,(uintptr_t)f->value);
    ptr(f->model,0x60,(uintptr_t)f->page[1]);CHECK(!input_current(f,0));ptr(f->model,0x60,(uintptr_t)f->page[0]);
    word(f->page[0],0x38,0);CHECK(!input_current(f,0));CHECK(!input_capture(f,0));word(f->page[0],0x38,ST_INPUT_PAGE_HASH);
    CHECK(input_capture(f,0));
    f->entries[0]=(uintptr_t)f->group;CHECK(!input_current(f,0));f->entries[0]=(uintptr_t)f->entry;
    CHECK(input_capture(f,0) && input_current(f,0));
    /* Mutation between the actual production row samples, with no public
     * text change, must fail both capture and a previously valid current. */
    change_address=(uintptr_t)key;change_size=16;change_after=1;change_reads=0;
    memcpy(change_bytes,key,16);change_bytes[0]=8;
    CHECK(!input_capture(f,0) && !f->proof->valid);change_address=0;key[0]=7;
    CHECK(input_capture(f,0));change_address=(uintptr_t)key;change_reads=0;
    CHECK(!input_current(f,0));change_address=0;key[0]=7;CHECK(input_current(f,0));
    CHECK(input_capture(f,1) && input_current(f,1));
    f->input_action[0][0x60]=83;CHECK(input_current(f,1));f->input_action[0][0x60]=0;
    f->input_action[0][0x60+0x28]=1;CHECK(!input_current(f,1));f->input_action[0][0x60+0x28]=0;
    CHECK(input_current(f,1));
    SettingsItem unsupported=f->doc->item[1];
    const unsigned excluded[]={ST_BINDING,ST_UNSUPPORTED,ST_INPUT_FILENAME,ST_INPUT_SAVE,ST_INPUT_LOAD,ST_INPUT_DEFAULT,ST_INPUT_RESTORE};
    for(unsigned i=0;i<sizeof(excluded)/sizeof(excluded[0]);++i) {
        unsupported.kind=excluded[i];
        CHECK(!tts_settings_capture(&f->menu,f->doc,&unsupported,ST_AREA_OPTIONS,1,unsupported.title,f->proof) && !f->proof->valid);
    }
    CHECK(SI_INPUT_ACTIONS_ENABLED==0);
}
static void release_fixture(Fixture *f) {
    SecureZeroMemory(f->proof,sizeof(*f->proof));free(f->proof);free(f->doc);free(f);
}
int main(void) {
    Fixture *f=setup();mutations(f);bounds();forbidden=0;
    release_fixture(f);f=setup_input();input_mutations(f);release_fixture(f);
    printf("tooltip settings source: PASS %u/0\n",checks);return 0;
}
