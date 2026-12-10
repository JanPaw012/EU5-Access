/* Synthetic public welcome/model/preference snapshots, not an EU5 run.
 * No callbacks, configuration write, window, NVDA, campaign or capture. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,cached_skip,change_address,change_memory,old_window;
static uint32_t registered_main=409;
static unsigned char root_table[256],change_value[8];
static unsigned change_reads,change_after,old_reads;
static SIZE_T change_size;
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;BOOL ok=FALSE;
    if(at==fixture_base+0x84179B8u && size==4) {memcpy(out,&registered_main,4);ok=TRUE;}
    else if(at==fixture_base+0x838BD90u && size==8) {memcpy(out,&cached_skip,8);ok=TRUE;}
    else if(at==fixture_base+0x75DE0A8u && size==sizeof(root_table)) {memcpy(out,root_table,size);ok=TRUE;}
    if(ok) {if(got) *got=size;} else ok=ReadProcessMemory(process,address,out,size,got);
    if(old_window && at>=old_window && at<old_window+0x420u) ++old_reads;
    if(ok && at==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_memory,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#include "new_game_content.inc"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t p) {memcpy(a+off,&p,8);}
static void word(unsigned char *a,unsigned off,int32_t value) {memcpy(a+off,&value,4);}
static BOOL all_zero(const void *value,size_t size) {const unsigned char *b=value;for(size_t i=0;i<size;++i) if(b[i]) return FALSE;return TRUE;}
static void change_on_read(uintptr_t at,uintptr_t memory,const void *value,SIZE_T size,unsigned after) {
    change_address=at;change_memory=memory;change_size=size;change_reads=0;change_after=after;memcpy(change_value,value,size);
}
static void stop_change(void) {change_address=change_memory=0;SecureZeroMemory(change_value,sizeof(change_value));}
_Alignas(8) static unsigned char widget[28][0x420],context[0xE0],main_model[0x140],model_data[0xB0],model_record[128],setting[0x120];
static uintptr_t children[28][3];
static void node(unsigned i,unsigned vt,const char *name,unsigned count) {
    ptr(widget[i],0,fixture_base+vt);word(widget[i],0xD8,0x4020);
    ptr(widget[i],0xE0,(uintptr_t)context);ptr(widget[i],0xF8,(uintptr_t)children[i]);word(widget[i],0x104,(int32_t)count);
    float alpha[2]={1,1};memcpy(widget[i]+0x110,alpha,8);if(name) strcpy((char *)widget[i]+0x198,name);
}
static void link(unsigned parent,unsigned slot,unsigned child) {children[parent][slot]=(uintptr_t)widget[child];ptr(widget[child],0xF0,(uintptr_t)widget[parent]);}
static void bool_variant(unsigned field,BOOL heap,unsigned char *representation,unsigned char value) {
    ptr(setting,field,(fixture_base+0x75C4980u)|(heap?1u:0u));
    if(heap) {ptr(setting,field+8,(uintptr_t)representation);representation[0]=value;}
    else {memset(setting+field+8,0xAD,8);setting[field+8]=value;}
}
static void hidden_state(BOOL hidden) {
    for(unsigned i=4;i<=26;++i) {
        uint32_t flags;memcpy(&flags,widget[i]+0xD8,4);flags=hidden?(flags|8u):(flags&~8u);word(widget[i],0xD8,(int32_t)flags);
        float alpha[2]={1,hidden?0.0f:1.0f};if(i==4) {alpha[0]=hidden?0.0f:1.0f;alpha[1]=1;word(widget[i],0xD8,hidden?0x4018:0x4000);}
        memcpy(widget[i]+0x110,alpha,8);
    }
    main_model[0x121]=(unsigned char)!hidden;
}
int main(void) {
    node(0,WIDGET_VTABLE_RVA,"_root_",2);node(1,WIDGET_VTABLE_RVA,"_layer_",1);
    node(2,UBER_WIDGET_VTABLE_RVA,"mainmenu_panel",1);node(3,WIDGET_VTABLE_RVA,"_tools_dialog_",0);
    node(4,WINDOW_VTABLE_RVA,NULL,1);node(5,0x630FE00u,NULL,2);node(6,TESTER_ROW_VTABLE_RVA,NULL,3);node(7,0x630FE00u,NULL,2);
    node(8,TEXT_VTABLE_RVA,NULL,0);node(9,UBER_WIDGET_VTABLE_RVA,NULL,2);node(10,UBER_WIDGET_VTABLE_RVA,NULL,2);
    node(11,TEXT_VTABLE_RVA,NULL,0);node(12,0x630FE00u,NULL,2);
    for(unsigned i=13;i<=16;++i) node(i,0x657F3A8u,NULL,0);
    node(17,TESTER_ROW_VTABLE_RVA,NULL,2);node(18,TESTER_ROW_VTABLE_RVA,NULL,3);
    node(19,BUTTON_VTABLE_RVA,NULL,1);node(20,BUTTON_VTABLE_RVA,NULL,1);node(21,BUTTON_VTABLE_RVA,NULL,0);
    node(22,TEXT_VTABLE_RVA,NULL,0);node(23,BUTTON_VTABLE_RVA,NULL,1);
    for(unsigned i=24;i<=26;++i) node(i,TEXT_VTABLE_RVA,NULL,0);
    link(0,0,1);link(0,1,3);link(1,0,2);link(2,0,4);link(4,0,5);link(5,0,6);link(5,1,7);
    /* Measured header order: two graphics, followed by the title TEXT. */
    link(6,0,9);link(6,1,10);link(6,2,8);link(9,0,13);link(9,1,14);link(10,0,15);link(10,1,16);
    link(7,0,11);link(7,1,12);link(12,0,17);link(12,1,18);link(17,0,19);link(17,1,20);
    link(18,0,21);link(18,1,22);link(18,2,23);link(19,0,24);link(20,0,25);link(23,0,26);
    word(widget[0],0xD8,0x4120);word(widget[1],0xD8,0x4120);word(widget[2],0xD8,0x6020);word(widget[4],0xD8,0x4000);
    word(widget[19],0xD8,0x4000);word(widget[20],0xD8,0x4000);word(widget[21],0xD8,0);word(widget[23],0xD8,0x4000);
    word(widget[11],0xD8,0x4000);word(widget[22],0xD8,0x4000);word(widget[26],0xD8,0x6020);
    word(widget[9],0xD8,0x86020);word(widget[10],0xD8,0x86020);
    ptr(context,0xD8,(uintptr_t)widget[0]);ptr(root_table,0,(uintptr_t)context);root_table[8]=1;
    ptr(widget[2],0xE8,(uintptr_t)model_data);ptr(model_data,0x90,(uintptr_t)model_record);word(model_data,0x98,2);word(model_data,0x9C,1);
    ptr(model_record,0,(uintptr_t)main_model);model_record[0x30]=1;word(model_record,0x38,(int32_t)registered_main);model_record[0x3C]=1;
    ptr(main_model,0,fixture_base+0x6328AA8u);ptr(main_model,0x10,fixture_base+0x6329508u);ptr(main_model,0x28,(uintptr_t)widget[2]);
    fixture_pdx(main_model+0x40,"mainmenu_panel");ptr(main_model,0x60,(uintptr_t)context);main_model[0x121]=1;
    cached_skip=(uintptr_t)setting;ptr(setting,0,fixture_base+0x65C01A8u);bool_variant(0xE8,FALSE,NULL,0);bool_variant(0xB8,FALSE,NULL,1);
    fixture_pdx(widget[8]+0x3C8,"#italic Synthetic welcome title#!!");
    char body[801],marked_body[832];memset(body,'a',800);body[800]=0;
    sprintf(marked_body,"#italic %s#!",body);fixture_pdx(widget[11]+0x3C8,marked_body);
    fixture_pdx(widget[22]+0x3C8,"Synthetic skip preference");fixture_pdx(widget[24]+0x3C8,"Any country");
    fixture_pdx(widget[25]+0x3C8,"Recommended country");fixture_pdx(widget[26]+0x3C8,"Close");
    Menu menu={0};menu.root_snapshot=TRUE;menu.found.panels=1;menu.found.panel.address=(uintptr_t)widget[2];
    menu.found.tool_dialog_count=1;menu.found.tool_dialogs[0].address=(uintptr_t)widget[3];menu.found.tool_dialogs[0].parent=(uintptr_t)widget[0];
    NewGameLayout layout={0};NewGameModel model;NewGameDocument document;uintptr_t window=0;WCHAR speech[MAX_TESTER_SPEECH];
    CHECK(ng_find_checked(&menu,&window,&model) && window==(uintptr_t)widget[4] && model.address==(uintptr_t)main_model && model.showing && !model.skip);
    CHECK(ng_document_load(&menu,window,&document) && document.loaded && document.count==6 && document.item[5].kind==NG_CLOSE);
    layout=document.layout;CHECK(layout.title==(uintptr_t)widget[8] && layout.button[NG_ANY]==(uintptr_t)widget[19] && layout.caption[NG_SKIP]==(uintptr_t)widget[22]);
    CHECK(ng_document_current(&menu,&document));
    CHECK(ng_format(&document,0,speech) && !wcscmp(speech,L"Nagłówek. Synthetic welcome title!"));
    CHECK(ng_format(&document,1,speech) && wcslen(speech)==800 && speech[0]==L'a' && !wcsstr(speech,L"Tekst"));
    fixture_pdx(widget[11]+0x3C8,"#W Synthetic introduction#!.\n#italic A sentence with italic and #literal#!!\nEnd #1.");
    CHECK(ng_format(&document,1,speech) &&
        !wcscmp(speech,L"Synthetic introduction.\nA sentence with italic and #literal!\nEnd #1."));
    fixture_pdx(widget[11]+0x3C8,"\x15" "W Engine body\x15" "!.\nitalic #literal");
    CHECK(ng_format(&document,1,speech) && !wcscmp(speech,L"Engine body.\nitalic #literal"));
    fixture_pdx(widget[11]+0x3C8,"Before \x15" "X; unknown engine style\x15" "!");
    CHECK(!ng_format(&document,1,speech) && !*speech);
    fixture_pdx(widget[11]+0x3C8,marked_body);
    WCHAR literal[128]=L"italic T #Title #literal #! #Wording 42#";
    CHECK(ng_plain_rich_text(literal,128) && !wcscmp(literal,L"italic T #Title #literal #! #Wording 42#"));
    WCHAR title_style[128]=L"#T Bejlik Osmanów #!";
    CHECK(ng_plain_rich_text(title_style,128) && !wcscmp(title_style,L"Bejlik Osmanów "));
    WCHAR engine_title_style[128]=L"\x0015T Bejlik Osmanów \x0015!";
    CHECK(ng_plain_rich_text(engine_title_style,128) && !wcscmp(engine_title_style,L"Bejlik Osmanów "));
    WCHAR engine[128]=L"\x0015italic Engine\x0015!!\n\x0015W italic #literal\x0015!";
    CHECK(ng_plain_rich_text(engine,128) && !wcscmp(engine,L"Engine!\nitalic #literal"));
    WCHAR incomplete[128]=L"#italic incomplete";
    CHECK(!ng_plain_rich_text(incomplete,128) && !*incomplete);
    WCHAR orphan_reset[3]={0x15,L'!',0};
    CHECK(!ng_plain_rich_text(orphan_reset,3) && !*orphan_reset);
    WCHAR unbounded[3]={L'a',L'b',L'c'};
    CHECK(!ng_plain_rich_text(unbounded,3) && !*unbounded);
    CHECK(ng_format(&document,4,speech) && wcsstr(speech,L"Niezaznaczone") && wcsstr(speech,L"od razu zapisuje"));
    CHECK(ng_format(&document,5,speech) && wcsstr(speech,L"Escape") && wcsstr(speech,L"Close"));
    document.item[0].kind=NG_ANY;CHECK(!ng_format(&document,0,speech) && !*speech);document.item[0].kind=NG_TITLE;
    CHECK(!ng_format(&document,6,speech) && !*speech);
    /* Reciprocal parent links and the title text are unchanged: moving it
     * ahead of the graphics must still reject this different structure. */
    children[6][0]=(uintptr_t)widget[8];children[6][2]=(uintptr_t)widget[9];
    CHECK(!ng_document_load(&menu,(uintptr_t)widget[4],&document) && all_zero(&document,sizeof(document)));
    children[6][0]=(uintptr_t)widget[9];children[6][2]=(uintptr_t)widget[8];
    ptr(widget[8],0,fixture_base+UBER_WIDGET_VTABLE_RVA);
    CHECK(!ng_document_load(&menu,(uintptr_t)widget[4],&document) && all_zero(&document,sizeof(document)));
    ptr(widget[8],0,fixture_base+TEXT_VTABLE_RVA);
    CHECK(ng_document_load(&menu,(uintptr_t)widget[4],&document) && document.layout.title==(uintptr_t)widget[8]);
    /* PromptNewGame may leave its same-context initiating button focused.
     * Exercise the production helper against the actual fixture graph. */
    node(27,BUTTON_VTABLE_RVA,"single_player_button",0);word(widget[27],0xD8,0x4000);
    link(2,1,27);word(widget[2],0x104,2);
    menu.found.buttons[1]=1;menu.found.button[1].address=(uintptr_t)widget[27];
    menu.found.button[1].parent=(uintptr_t)widget[2];
    CHECK(ng_focus_extra(&menu,(uintptr_t)widget[4],(uintptr_t)widget[27]));
    for(unsigned i=0;i<4;++i) CHECK(ng_focus_extra(&menu,(uintptr_t)widget[4],layout.button[i]));
    CHECK(!ng_focus_extra(&menu,(uintptr_t)widget[4],(uintptr_t)widget[8]));
    CHECK(!ng_focus_extra(&menu,(uintptr_t)widget[4],0));
    CHECK(!ng_focus_extra(&menu,(uintptr_t)widget[27],(uintptr_t)widget[27]));
    strcpy((char *)widget[27]+0x198,"foreign_button");
    CHECK(!ng_focus_extra(&menu,(uintptr_t)widget[4],(uintptr_t)widget[27]));
    strcpy((char *)widget[27]+0x198,"single_player_button");
    ptr(widget[27],0xE0,(uintptr_t)setting);
    CHECK(!ng_focus_extra(&menu,(uintptr_t)widget[4],(uintptr_t)widget[27]));
    ptr(widget[27],0xE0,(uintptr_t)context);
    word(widget[27],0xD8,0x4008);
    CHECK(!ng_focus_extra(&menu,(uintptr_t)widget[4],(uintptr_t)widget[27]));
    word(widget[27],0xD8,0x4000);word(widget[2],0x104,1);
    CHECK(!ng_focus_extra(&menu,(uintptr_t)widget[4],(uintptr_t)widget[27]));
    word(widget[2],0x104,2);menu.found.buttons[1]=2;
    CHECK(!ng_focus_extra(&menu,(uintptr_t)widget[4],(uintptr_t)widget[27]));
    menu.found.buttons[1]=1;
    CHECK(ng_focus_extra(&menu,(uintptr_t)widget[4],(uintptr_t)widget[27]));
    /* Keep the final replacement test's spare widget independent. */
    word(widget[2],0x104,1);children[2][1]=0;ZeroMemory(widget[27],sizeof(widget[27]));
    menu.found.buttons[1]=0;ZeroMemory(&menu.found.button[1],sizeof(menu.found.button[1]));
    /* The native getter chooses startup only for restart-required mode2;
     * pending and inactive variant bytes must never replace that value. */
    for(unsigned requirement=0;requirement<=2;++requirement) {setting[0xB0]=(unsigned char)requirement;CHECK(ng_model(&layout,&model) && model.skip==(requirement==2));}
    setting[0xB0]=0;setting[0xB1]=0xFF;setting[0xB2]=0xEE;setting[0xB3]=0xDD;CHECK(ng_model(&layout,&model) && !model.skip);
    _Alignas(8) unsigned char heap_bool[8]={1};bool_variant(0xE8,TRUE,heap_bool,1);
    CHECK(ng_model(&layout,&model) && model.skip && model.skip_pointer==(uintptr_t)heap_bool);
    heap_bool[0]=2;CHECK(!ng_model(&layout,&model) && all_zero(&model,sizeof(model)));heap_bool[0]=1;
    ptr(setting,0xF0,0);CHECK(!ng_model(&layout,&model));bool_variant(0xE8,FALSE,NULL,0);
    ptr(setting,0xE8,fixture_base+0x75C4750u);CHECK(!ng_model(&layout,&model));bool_variant(0xE8,FALSE,NULL,0);
    setting[0xB0]=3;CHECK(!ng_model(&layout,&model));setting[0xB0]=0;
    cached_skip=0;CHECK(!ng_model(&layout,&model));cached_skip=(uintptr_t)setting;
    ptr(setting,0,fixture_base+0x65C01A9u);CHECK(!ng_model(&layout,&model));ptr(setting,0,fixture_base+0x65C01A8u);
    registered_main=410;word(model_record,0x38,410);CHECK(ng_model(&layout,&model) && model.type==410);
    registered_main=409;word(model_record,0x38,409);
    registered_main=0;CHECK(!ng_model(&layout,&model));registered_main=409;
    ptr(main_model,0x28,(uintptr_t)widget[4]);CHECK(!ng_model(&layout,&model));ptr(main_model,0x28,(uintptr_t)widget[2]);
    ptr(main_model,0x10,fixture_base+0x6329509u);CHECK(!ng_model(&layout,&model));ptr(main_model,0x10,fixture_base+0x6329508u);
    ptr(main_model,0x60,0);CHECK(!ng_model(&layout,&model));ptr(main_model,0x60,(uintptr_t)context);
    model_record[0x30]=2;CHECK(!ng_model(&layout,&model));model_record[0x30]=1;
    model_record[0x3C]=0;CHECK(!ng_model(&layout,&model));model_record[0x3C]=1;
    ptr(model_record,0x28,UINTPTR_MAX);CHECK(ng_model(&layout,&model));
    memcpy(model_record+64,model_record,64);word(model_data,0x9C,2);CHECK(!ng_model(&layout,&model));word(model_data,0x9C,1);
    main_model[0x121]=2;CHECK(!ng_model(&layout,&model));main_model[0x121]=1;
    unsigned char changed=1;change_on_read((uintptr_t)setting+0xF0,(uintptr_t)setting+0xF0,&changed,1,1);
    CHECK(!ng_model(&layout,&model));stop_change();setting[0xF0]=0;
    uint32_t changed_type=410;change_on_read(fixture_base+0x84179B8u,(uintptr_t)&registered_main,&changed_type,4,1);
    CHECK(!ng_model(&layout,&model) && all_zero(&model,sizeof(model)));stop_change();registered_main=409;
    changed=0;change_on_read((uintptr_t)main_model+0x121,(uintptr_t)main_model+0x121,&changed,1,1);
    CHECK(!ng_model(&layout,&model));stop_change();main_model[0x121]=1;
    /* A modal blocks presentation even when the independent MainView state
     * reader can still report the current showing bit. */
    word(widget[3],0x104,1);children[3][0]=(uintptr_t)widget[4];
    CHECK(ng_find_checked(&menu,&window,&model) && model.showing);
    CHECK(!ng_document_load(&menu,window,&document) && all_zero(&document,sizeof(document)));word(widget[3],0x104,0);
    hidden_state(TRUE);
    CHECK(ng_find_checked(&menu,&window,&model) && !model.showing);
    CHECK(ng_hidden(&menu,(uintptr_t)widget[4],(uintptr_t)main_model));
    CHECK(!ng_document_load(&menu,window,&document));
    word(widget[4],0xD8,0x4000);CHECK(!ng_hidden(&menu,window,(uintptr_t)main_model));word(widget[4],0xD8,0x4018);
    float wrong_alpha[2]={1,1};memcpy(widget[4]+0x110,wrong_alpha,8);CHECK(!ng_hidden(&menu,window,(uintptr_t)main_model));hidden_state(TRUE);
    word(widget[19],0xD8,0x4000);CHECK(!ng_hidden(&menu,window,(uintptr_t)main_model));word(widget[19],0xD8,0x4008);
    CHECK(!ng_hidden(&menu,window,(uintptr_t)setting));
    /* Replacement is found fresh, and the old window is never dereferenced. */
    memcpy(widget[27],widget[4],sizeof(widget[4]));children[2][0]=(uintptr_t)widget[27];old_window=(uintptr_t)widget[4];old_reads=0;
    CHECK(!ng_hidden(&menu,old_window,(uintptr_t)main_model) && !old_reads);old_window=0;children[2][0]=(uintptr_t)widget[4];
    hidden_state(FALSE);CHECK(ng_document_load(&menu,(uintptr_t)widget[4],&document));
    word(widget[4],0xD8,0x4018);CHECK(!ng_document_current(&menu,&document) && !ng_format(&document,1,speech) && !*speech);hidden_state(FALSE);
    uintptr_t saved_caption=children[19][0];children[19][0]=(uintptr_t)widget[25];
    CHECK(!ng_document_load(&menu,(uintptr_t)widget[4],&document));children[19][0]=saved_caption;
    CHECK(ng_document_load(&menu,(uintptr_t)widget[4],&document));
    printf("new_game_content_selftest: %u checks PASS\n",checks);return 0;
}
