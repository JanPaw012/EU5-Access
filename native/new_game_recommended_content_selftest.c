/* Syntetyczne metadane/publiczne podpisy, bez EU5, callbacków, wyboru kraju,
 * kampanii, NVDA, konfiguracji i RPM innego procesu. Graf uzupełniony pustymi
 * węzłami do zmierzonej liczby316 nie zastępuje próby produkcyjnej. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,cached_skip,null_scenario,change_address,change_memory,old_view;
static uint32_t registered_main=409,registered_single=414,registered_scenario=412;
static unsigned char root_table[256],registry[16*16],change_value[8];
static unsigned change_reads,change_after,old_reads,private_reads;
static SIZE_T change_size;
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;BOOL ok=FALSE;
    if(at==fixture_base+0x84179B8u && size==4) {memcpy(out,&registered_main,4);ok=TRUE;}
    else if(at==fixture_base+0x8417994u && size==4) {memcpy(out,&registered_single,4);ok=TRUE;}
    else if(at==fixture_base+0x8417844u && size==4) {memcpy(out,&registered_scenario,4);ok=TRUE;}
    else if(at==fixture_base+0x838BCA0u && size==8) {memcpy(out,&cached_skip,8);ok=TRUE;}
    else if(at==fixture_base+0x83B81C8u && size==8) {memcpy(out,&null_scenario,8);ok=TRUE;}
    else if(at==fixture_base+0x75DE0A8u && size==sizeof(root_table)) {memcpy(out,root_table,size);ok=TRUE;}
    else if(at>=fixture_base+0x7609B68u && at+size<=fixture_base+0x7609B68u+sizeof(registry)) {
        memcpy(out,registry+at-fixture_base-0x7609B68u,size);ok=TRUE;
    }
    if(ok) {if(got) *got=size;} else ok=ReadProcessMemory(process,address,out,size,got);
    if(old_view && at>=old_view && at<old_view+0x420u) ++old_reads;
    if(at==fixture_base+0x838BD90u || at==fixture_base+0x838BD98u) ++private_reads;
    if(ok && at==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_memory,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#include "new_game_content.inc"
#include "new_game_recommended_content.inc"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
#define FIXTURE_REQUIRE(x) do {if(!(x)) {fprintf(stderr,"BAD FIXTURE line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t p) {memcpy(a+off,&p,8);}
static void word(unsigned char *a,unsigned off,int32_t value) {memcpy(a+off,&value,4);}
static BOOL all_zero(const void *p,size_t n) {const unsigned char *b=p;for(size_t i=0;i<n;++i) if(b[i]) return FALSE;return TRUE;}
static void change_on_read(uintptr_t at,uintptr_t memory,const void *value,SIZE_T size,unsigned after) {
    change_address=at;change_memory=memory;change_size=size;change_reads=0;change_after=after;memcpy(change_value,value,size);
}
static void stop_change(void) {change_address=change_memory=0;SecureZeroMemory(change_value,sizeof(change_value));}
typedef struct FixtureGraph {
    _Alignas(8) unsigned char widget[324][0x420];
    uintptr_t children[324][256];unsigned count;
} FixtureGraph;
static FixtureGraph *g;
_Alignas(8) static unsigned char context[0xE0],main_model[0x140],single_model[0x78],manager[0x68];
_Alignas(8) static unsigned char scenario_model[6][0x78],null_model[0x78],setting[0x120];
_Alignas(8) static unsigned char data[9][0xB0],record[9][128],database[2][0xB0];
static uintptr_t database_rows[2][8];
static unsigned root,layer,panel,tools,view,preload_inner,padding,details,play,skip,title,back_caption,any_button,any_row,any_caption,play_caption;
static unsigned selected_name,description,style_description,skip_caption,style_group[3],style_text[3],country[6],country_caption[6];
static unsigned country_outer[6],country_branch[6][2],country_inner_parent[6][2],country_inner[6][2];
static const char scenario_description[]="#italic Synthetic public country description.#!\n#W Details#!: italic, #literal!";
static unsigned add_node(unsigned vt,const char *name) {
    unsigned i=g->count++;FIXTURE_REQUIRE(i<324);
    ptr(g->widget[i],0,fixture_base+vt);word(g->widget[i],0xD8,0x4020);
    ptr(g->widget[i],0xE0,(uintptr_t)context);ptr(g->widget[i],0xF8,(uintptr_t)g->children[i]);
    float alpha[2]={1,1};memcpy(g->widget[i]+0x110,alpha,8);
    if(name) strcpy((char *)g->widget[i]+0x198,name);
    return i;
}
static void expand(unsigned i,unsigned count) {
    FIXTURE_REQUIRE(count<=256);word(g->widget[i],0x104,(int32_t)count);
    for(unsigned c=0;c<count;++c) {
        unsigned child=add_node(UBER_WIDGET_VTABLE_RVA,NULL);g->children[i][c]=(uintptr_t)g->widget[child];
        ptr(g->widget[child],0xF0,(uintptr_t)g->widget[i]);
    }
}
static unsigned child(unsigned i,unsigned slot) {
    uintptr_t at=g->children[i][slot];return (unsigned)((at-(uintptr_t)g->widget)/sizeof(g->widget[0]));
}
static unsigned branch(unsigned parent,unsigned slot,unsigned vt,unsigned count) {
    unsigned i=child(parent,slot);ptr(g->widget[i],0,fixture_base+vt);expand(i,count);return i;
}
static void text(unsigned i,const char *value) {ptr(g->widget[i],0,fixture_base+TEXT_VTABLE_RVA);fixture_pdx(g->widget[i]+0x3C8,value);}
static void typed(unsigned i,unsigned d,uint32_t type,unsigned char tag,uintptr_t model) {
    ptr(g->widget[i],0xE8,(uintptr_t)data[d]);ptr(data[d],0x90,(uintptr_t)record[d]);word(data[d],0x98,2);word(data[d],0x9C,1);
    ptr(record[d],0,model);record[d][0x30]=tag;word(record[d],0x38,(int32_t)type);record[d][0x3C]=1;
    ptr(record[d],0x28,UINTPTR_MAX); /* nieaktywny union */
}
static void bool_variant(unsigned field,BOOL heap,unsigned char *p,unsigned char value) {
    ptr(setting,field,fixture_base+0x75C4980u+(heap?1u:0u));
    if(heap) {ptr(setting,field+8,(uintptr_t)p);p[0]=value;}
    else {memset(setting+field+8,0xAD,8);setting[field+8]=value;}
}
static void selected_state(int index) {
    ptr(single_model,0x70,index<0?0:(uintptr_t)scenario_model[index]);word(single_model,0x68,index<0?777:100+index);
    ptr(record[8],0,index<0?(uintptr_t)null_model:(uintptr_t)scenario_model[index]);
    word(g->widget[details],0xD8,index<0?0x6038:0x6020);word(g->widget[play],0xD8,index<0?0x4018:0x4000);
    word(g->widget[skip],0xD8,index<0?0x4008:0x4000);word(g->widget[skip_caption],0xD8,index<0?0x4008:0x4000);
    word(g->widget[play_caption],0xD8,index<0?0x4028:0x4020);
    word(g->widget[selected_name],0xD8,index<0?0x4028:0x4020);
    word(g->widget[description],0xD8,index<0?0x4008:0x4000);word(g->widget[style_description],0xD8,index<0?0x4008:0x4000);
    for(unsigned s=0;s<3;++s) word(g->widget[style_group[s]],0xD8,index<0 || s!=0?0x4038:0x4020);
    for(unsigned c=0;c<6;++c) for(unsigned variant=0;variant<2;++variant) {
        BOOL active=variant==(index==(int)c?1u:0u);
        word(g->widget[country_branch[c][variant]],0xD8,active?0x4020:0x4038);
        word(g->widget[country_inner_parent[c][variant]],0xD8,active?0x6020:0x6028);
        word(g->widget[child(country_branch[c][variant],1)],0xD8,active?0x6020:0x6028);
        word(g->widget[child(country_inner_parent[c][variant],0)],0xD8,active?0x2020:0x2028);
        word(g->widget[country_inner[c][variant]],0xD8,active?0x2000:0x2008);
    }
}
static void hidden_state(BOOL hidden) {
    word(g->widget[view],0xD8,hidden?0x6038:0x6020);float alpha[2]={hidden?0.0f:1.0f,1};
    memcpy(g->widget[view]+0x110,alpha,8);word(manager,8,hidden?0:1);
}
static Menu construct(void) {
    g=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*g));FIXTURE_REQUIRE(g!=NULL);
    root=add_node(WIDGET_VTABLE_RVA,"_root_");layer=add_node(WIDGET_VTABLE_RVA,"_layer_");
    panel=add_node(UBER_WIDGET_VTABLE_RVA,"mainmenu_panel");tools=add_node(WIDGET_VTABLE_RVA,"_tools_dialog_");
    view=add_node(UBER_WIDGET_VTABLE_RVA,"mainmenu_single_player");
    g->children[root][0]=(uintptr_t)g->widget[layer];g->children[root][1]=(uintptr_t)g->widget[tools];word(g->widget[root],0x104,2);
    g->children[layer][0]=(uintptr_t)g->widget[panel];g->children[layer][1]=(uintptr_t)g->widget[view];word(g->widget[layer],0x104,2);
    ptr(g->widget[layer],0xF0,(uintptr_t)g->widget[root]);ptr(g->widget[tools],0xF0,(uintptr_t)g->widget[root]);
    ptr(g->widget[panel],0xF0,(uintptr_t)g->widget[layer]);ptr(g->widget[view],0xF0,(uintptr_t)g->widget[layer]);
    word(g->widget[root],0xD8,0x4120);word(g->widget[layer],0xD8,0x4120);word(g->widget[panel],0xD8,0x6038);
    word(g->widget[view],0xD8,0x6020);expand(view,13);
    unsigned preload=branch(view,0,UBER_WIDGET_VTABLE_RVA,1);preload_inner=child(preload,0);word(g->widget[preload_inner],0xD8,0x4038);
    padding=child(view,1);
    for(unsigned c=0;c<6;++c) {
        country[c]=branch(view,c+6,UBER_WIDGET_VTABLE_RVA,1);word(g->widget[country[c]],0xD8,0x25020);
        unsigned button=branch(country[c],0,BUTTON_VTABLE_RVA,2);country_outer[c]=button;word(g->widget[button],0xD8,0x24000);
        unsigned label=branch(button,1,UBER_WIDGET_VTABLE_RVA,1),vbox=branch(label,0,0x630FE00u,4);
        word(g->widget[child(button,0)],0xD8,0x6038);
        for(unsigned variant=0;variant<2;++variant) {
            country_branch[c][variant]=branch(vbox,variant,UBER_WIDGET_VTABLE_RVA,2);
            country_inner_parent[c][variant]=branch(country_branch[c][variant],0,UBER_WIDGET_VTABLE_RVA,2);
            country_inner[c][variant]=branch(country_inner_parent[c][variant],1,BUTTON_VTABLE_RVA,0);
            unsigned icon=branch(country_inner_parent[c][variant],0,UBER_WIDGET_VTABLE_RVA,2);
            for(unsigned k=0;k<2;++k) ptr(g->widget[child(icon,k)],0,fixture_base+0x657F3A8u);
        }
        unsigned names=branch(vbox,2,0x630FE00u,4);country_caption[c]=child(names,1);
        static const char *const country_name[6]={"Country A","Country B","Country C","Country D","Country E","Country F"};
        text(country_caption[c],country_name[c]);text(child(names,2),"#W Synthetic style#!");
        typed(country[c],c+2,registered_scenario,0,(uintptr_t)scenario_model[c]);
    }
    unsigned ui=branch(view,12,UBER_WIDGET_VTABLE_RVA,2),box=branch(ui,0,0x630FE00u,3);
    unsigned header=branch(box,0,UBER_WIDGET_VTABLE_RVA,2),row=branch(header,0,TESTER_ROW_VTABLE_RVA,3);
    title=child(header,1);text(title,"#italic Synthetic recommendation title#!!");word(g->widget[title],0xD8,0x6020);
    unsigned back=branch(row,0,BUTTON_VTABLE_RVA,2);strcpy((char *)g->widget[back]+0x198,"back_button");word(g->widget[back],0xD8,0x4000);
    back_caption=child(back,1);text(back_caption,"Wstecz");word(g->widget[back_caption],0xD8,0x6020);
    any_button=branch(row,2,BUTTON_VTABLE_RVA,2);word(g->widget[any_button],0xD8,0x4000);
    /* Actual caption is inside child0 ROW; child1 TEXT stays empty. */
    any_row=branch(any_button,0,TESTER_ROW_VTABLE_RVA,2);
    ptr(g->widget[child(any_row,0)],0,fixture_base+0x657F3A8u);
    any_caption=child(any_row,1);text(any_caption,"Wybierz dowolny kraj");text(child(any_button,1),"");
    play=branch(ui,1,BUTTON_VTABLE_RVA,1);play_caption=child(play,0);text(play_caption,"Graj");
    unsigned body=branch(box,1,TESTER_ROW_VTABLE_RVA,3),wrap=branch(body,0,0x630FE00u,1);
    unsigned detailwrap=branch(wrap,0,UBER_WIDGET_VTABLE_RVA,1);details=branch(detailwrap,0,UBER_WIDGET_VTABLE_RVA,2);
    unsigned detailbox=branch(details,0,0x630FE00u,2),flagbox=branch(detailbox,0,UBER_WIDGET_VTABLE_RVA,5);
    unsigned countryrow=branch(flagbox,0,TESTER_ROW_VTABLE_RVA,4);selected_name=child(countryrow,2);
    /* Exact public style/name shape from the selected-country RPM. */
    text(selected_name,"\x15" "T Bejlik Osmanów \x15" "!");
    unsigned detailbody=branch(detailbox,1,0x630FE00u,1),inner=branch(detailbody,0,0x630FE00u,5);
    unsigned descwrap=branch(inner,1,0x630FE00u,1),stylewrap=branch(inner,2,0x630FE00u,1);
    unsigned descbox=branch(descwrap,0,0x630FE00u,4),stylebox=branch(stylewrap,0,0x630FE00u,4);
    description=child(descbox,3);text(description,scenario_description);
    style_description=child(stylebox,3);text(style_description,"\x15" "W Synthetic public playstyle description.\x15" "!");
    for(unsigned s=0;s<3;++s) {
        style_group[s]=branch(stylebox,s,UBER_WIDGET_VTABLE_RVA,1);unsigned style_row=branch(style_group[s],0,TESTER_ROW_VTABLE_RVA,4);
        style_text[s]=child(style_row,2);text(style_text[s],"Synthetic selected style");
    }
    unsigned skiprow=branch(inner,4,TESTER_ROW_VTABLE_RVA,2);skip=branch(skiprow,0,BUTTON_VTABLE_RVA,0);
    skip_caption=child(skiprow,1);text(skip_caption,"Pomiń podstawowy samouczek");
    /* Węzły poza view: root/layer/panel/tools. Pozostałe należą do view. */
    FIXTURE_REQUIRE(g->count-4<=316);expand(padding,316-(g->count-4));FIXTURE_REQUIRE(g->count-4==316);
    ptr(context,0xD8,(uintptr_t)g->widget[root]);ptr(root_table,0,(uintptr_t)context);root_table[8]=1;
    typed(view,0,registered_single,1,(uintptr_t)single_model);typed(panel,1,registered_main,1,(uintptr_t)main_model);
    typed(details,8,registered_scenario,0,(uintptr_t)null_model);
    ptr(single_model,0,fixture_base+0x6329138u);ptr(single_model,0x10,fixture_base+0x6328830u);
    ptr(single_model,0x28,(uintptr_t)g->widget[view]);fixture_pdx(single_model+0x40,"mainmenu_single_player");ptr(single_model,0x60,(uintptr_t)manager);
    ptr(main_model,0,fixture_base+0x6328AA8u);ptr(main_model,0x10,fixture_base+0x6329508u);
    ptr(main_model,0x28,(uintptr_t)g->widget[panel]);fixture_pdx(main_model+0x40,"mainmenu_panel");ptr(main_model,0x60,(uintptr_t)manager);
    ptr(manager,0,fixture_base+0x63289E8u);ptr(manager,0x60,fixture_base+0x6328858u);word(manager,8,1);word(manager,0xC,9);
    ptr(manager,0x10,(uintptr_t)main_model);ptr(manager,0x18,(uintptr_t)single_model);
    for(unsigned c=0;c<6;++c) {
        ptr(scenario_model[c],0,fixture_base+0x6739888u);ptr(scenario_model[c],0x60,fixture_base+0x673A140u);word(scenario_model[c],0x50,100+c);
        database_rows[0][c]=database_rows[1][c]=(uintptr_t)scenario_model[c];
    }
    for(unsigned d=0;d<2;++d) {
        ptr(database[d],0,fixture_base+0x630EDB0u);ptr(database[d],0x38,fixture_base+0x631A318u);
        ptr(database[d],0x98,(uintptr_t)database_rows[d]);word(database[d],0xA0,8);word(database[d],0xA4,6);
    }
    ptr(registry,0,(uintptr_t)database[0]);registry[8]=1;
    ptr(null_model,0,fixture_base+0x6311968u);ptr(null_model,0x60,fixture_base+0x631A720u);null_scenario=(uintptr_t)null_model;
    cached_skip=(uintptr_t)setting;ptr(setting,0,fixture_base+0x65C01A8u);bool_variant(0xE8,FALSE,NULL,0);bool_variant(0xB8,FALSE,NULL,1);
    selected_state(-1);
    Menu menu={0};menu.root_snapshot=TRUE;menu.found.panels=1;menu.found.panel.address=(uintptr_t)g->widget[panel];
    menu.found.tool_dialog_count=1;menu.found.tool_dialogs[0].address=(uintptr_t)g->widget[tools];menu.found.tool_dialogs[0].parent=(uintptr_t)g->widget[root];
    return menu;
}
int main(void) {
    Menu menu=construct();uintptr_t found=0;NewGameRecommendedDocument doc,changed;NewGameRecommendedModel model;
    NewGameRecommendedLayout layout;WCHAR speech[MAX_TESTER_SPEECH];
    CHECK(nr_find_checked(&menu,&found) && found==(uintptr_t)g->widget[view]);
    CHECK(nr_document_load(&menu,found,&doc) && doc.loaded && doc.count==9 && !doc.model.selected && doc.model.selected_index==-1);
    layout=doc.layout;CHECK(nr_recognized(&menu) && nr_document_current(&menu,&doc));
    CHECK(doc.item[0].kind==NR_TITLE && doc.item[7].kind==NR_ANY && doc.item[8].kind==NR_BACK);
    for(unsigned i=0;i<6;++i) {
        CHECK(doc.item[i+1].kind==NR_SELECT && doc.item[i+1].index==i && doc.model.scenario[i].id==100+i);
        CHECK(doc.layout.outer_button[i]==(uintptr_t)g->widget[country_outer[i]] &&
            doc.layout.button[i]==(uintptr_t)g->widget[country_inner[i][0]] &&
            doc.layout.inner_button[i][1]==(uintptr_t)g->widget[country_inner[i][1]] &&
            doc.layout.button[i]!=doc.layout.outer_button[i]);
    }
    CHECK(nr_format(&doc,0,speech) && !wcscmp(speech,L"Nagłówek. Synthetic recommendation title!"));
    CHECK(nr_format(&doc,1,speech) && wcsstr(speech,L"Country A") && wcsstr(speech,L"Synthetic style") &&
        !wcsstr(speech,L"#W") && wcsstr(speech,L"Niewybrany") && wcsstr(speech,L"nie rozpoczyna"));
    CHECK(doc.layout.any_caption==(uintptr_t)g->widget[any_caption] &&
        doc.layout.any_caption!=g->children[any_button][1]);
    CHECK(nr_format(&doc,7,speech) && wcsstr(speech,L"Wybierz dowolny kraj"));
    CHECK(nr_format(&doc,8,speech) && wcsstr(speech,L"Wstecz") && wcsstr(speech,L"Escape"));
    /* Existing public text and reciprocal parents cannot make another
     * row order/type or child count the measured caption path. */
    uintptr_t decoration=g->children[any_row][0];
    g->children[any_row][0]=g->children[any_row][1];g->children[any_row][1]=decoration;
    CHECK(!nr_document_load(&menu,found,&changed) && all_zero(&changed,sizeof(changed)));
    g->children[any_row][1]=g->children[any_row][0];g->children[any_row][0]=decoration;
    ptr(g->widget[any_row],0,fixture_base+UBER_WIDGET_VTABLE_RVA);
    CHECK(!nr_document_load(&menu,found,&changed) && all_zero(&changed,sizeof(changed)));
    ptr(g->widget[any_row],0,fixture_base+TESTER_ROW_VTABLE_RVA);
    ptr(g->widget[any_caption],0,fixture_base+UBER_WIDGET_VTABLE_RVA);
    CHECK(!nr_document_load(&menu,found,&changed) && all_zero(&changed,sizeof(changed)));
    ptr(g->widget[any_caption],0,fixture_base+TEXT_VTABLE_RVA);word(g->widget[any_row],0x104,1);
    CHECK(!nr_document_load(&menu,found,&changed) && all_zero(&changed,sizeof(changed)));
    word(g->widget[any_row],0x104,2);
    CHECK(nr_document_load(&menu,found,&changed) && changed.layout.any_caption==doc.layout.any_caption);
    changed=doc;changed.item[1].kind=NR_PLAY;CHECK(!nr_format(&changed,1,speech) && !*speech && !nr_document_current(&menu,&changed));
    changed=doc;changed.item[1].index=5;CHECK(!nr_format(&changed,1,speech));
    changed=doc;changed.count=0;CHECK(!nr_format(&changed,0,speech));CHECK(!nr_format(&doc,9,speech));
    /* ID z poprzedniego wyboru jest nieaktywny przy pointerzeNULL. */
    word(single_model,0x68,-123);CHECK(nr_model(&layout,&model) && !model.selected && !model.selected_id);
    selected_state(0);CHECK(!nr_document_current(&menu,&doc) && !nr_format(&doc,1,speech));
    CHECK(nr_document_load(&menu,found,&doc) && doc.count==15 && doc.model.selected==(uintptr_t)scenario_model[0] && doc.model.selected_id==100);
    CHECK(doc.layout.button[0]==(uintptr_t)g->widget[country_inner[0][1]] &&
        doc.layout.inner_button[0][0]==(uintptr_t)g->widget[country_inner[0][0]]);
    for(unsigned i=1;i<6;++i) CHECK(doc.layout.button[i]==(uintptr_t)g->widget[country_inner[i][0]]);
    CHECK(doc.item[7].kind==NR_NAME && doc.item[8].kind==NR_DESCRIPTION && doc.item[9].kind==NR_STYLE && doc.item[10].kind==NR_STYLE_DESCRIPTION);
    CHECK(doc.item[11].kind==NR_SKIP && doc.item[12].kind==NR_ANY && doc.item[13].kind==NR_PLAY && doc.item[14].kind==NR_BACK);
    CHECK(nr_format(&doc,1,speech) && wcsstr(speech,L"Wybrany"));
    CHECK(nr_format(&doc,7,speech) && !wcscmp(speech,L"Nagłówek. Bejlik Osmanów "));
    text(selected_name,"T remains a word #Title");
    CHECK(nr_format(&doc,7,speech) && !wcscmp(speech,L"Nagłówek. T remains a word #Title"));
    text(selected_name,"\x15" "T Bejlik Osmanów \x15" "!");
    CHECK(nr_format(&doc,8,speech) &&
        !wcscmp(speech,L"Synthetic public country description.\nDetails: italic, #literal!") && !wcsstr(speech,L"Tekst"));
    CHECK(nr_format(&doc,10,speech) && !wcscmp(speech,L"Synthetic public playstyle description."));
    text(description,"\x15" "italic Engine scenario\x15" "!!\nitalic and #literal");
    CHECK(nr_format(&doc,8,speech) && !wcscmp(speech,L"Engine scenario!\nitalic and #literal"));
    text(description,"Unknown \x15" "Q engine control");
    CHECK(!nr_format(&doc,8,speech) && !*speech);
    text(description,scenario_description);
    CHECK(nr_format(&doc,11,speech) && wcsstr(speech,L"Niezaznaczone") && wcsstr(speech,L"zapisuje"));
    CHECK(nr_format(&doc,13,speech) && wcsstr(speech,L"drugi Enter"));
    /* Only the measured active variant for this selected Scenario is usable.
     * A plausible button from a hidden/foreign branch must not replace it. */
    word(g->widget[country_inner[0][1]],0xD8,0x2008);
    CHECK(!nr_document_load(&menu,found,&changed) && all_zero(&changed,sizeof(changed)));selected_state(0);
    ptr(g->widget[country_inner[0][1]],0,fixture_base+UBER_WIDGET_VTABLE_RVA);
    CHECK(!nr_document_load(&menu,found,&changed));ptr(g->widget[country_inner[0][1]],0,fixture_base+BUTTON_VTABLE_RVA);
    ptr(g->widget[country_inner[0][1]],0xE0,(uintptr_t)manager);
    CHECK(!nr_document_load(&menu,found,&changed));ptr(g->widget[country_inner[0][1]],0xE0,(uintptr_t)context);
    ptr(g->widget[country_inner[0][1]],0xF0,(uintptr_t)g->widget[country_inner_parent[1][1]]);
    CHECK(!nr_document_load(&menu,found,&changed));ptr(g->widget[country_inner[0][1]],0xF0,(uintptr_t)g->widget[country_inner_parent[0][1]]);
    word(g->widget[country_branch[0][0]],0xD8,0x4020);word(g->widget[country_inner[0][0]],0xD8,0x2000);
    CHECK(!nr_document_load(&menu,found,&changed));selected_state(0);
    selected_state(1);ptr(single_model,0x70,(uintptr_t)scenario_model[0]);word(single_model,0x68,100);
    ptr(record[8],0,(uintptr_t)scenario_model[0]);
    CHECK(!nr_document_load(&menu,found,&changed));selected_state(0);
    CHECK(nr_document_load(&menu,found,&changed) && changed.layout.button[0]==doc.layout.button[0]);
    for(unsigned s=0;s<3;++s) {
        for(unsigned j=0;j<3;++j) word(g->widget[style_group[j]],0xD8,s==j?0x4020:0x4038);
        CHECK(nr_document_load(&menu,found,&changed) && changed.layout.style_name==(uintptr_t)g->widget[style_text[s]]);
    }
    selected_state(0);word(g->widget[style_group[1]],0xD8,0x4020);CHECK(!nr_document_load(&menu,found,&changed));selected_state(0);
    word(g->widget[style_group[0]],0xD8,0x4038);CHECK(!nr_document_load(&menu,found,&changed));selected_state(0);
    word(single_model,0x68,101);CHECK(!nr_model(&layout,&model));selected_state(0);
    ptr(single_model,0x70,(uintptr_t)null_model);CHECK(!nr_model(&layout,&model));selected_state(0);
    ptr(record[8],0,(uintptr_t)scenario_model[1]);CHECK(!nr_document_load(&menu,found,&changed));selected_state(0);
    word(g->widget[details],0xD8,0x6038);CHECK(!nr_document_load(&menu,found,&changed));selected_state(0);
    word(g->widget[play],0xD8,0x4002);CHECK(!nr_document_load(&menu,found,&changed));selected_state(0);
    word(g->widget[skip],0xD8,0x4008);CHECK(!nr_document_load(&menu,found,&changed));selected_state(0);
    word(g->widget[preload_inner],0xD8,0x4020);CHECK(!nr_document_load(&menu,found,&changed));word(g->widget[preload_inner],0xD8,0x4038);
    /* Typy globalne i pełna tożsamość manager/owner, nie same napisy. */
    registered_single=0;CHECK(!nr_model(&layout,&model));registered_single=414;
    registered_scenario=413;CHECK(!nr_model(&layout,&model));registered_scenario=412;
    registered_main=410;CHECK(!nr_model(&layout,&model));registered_main=409;
    ptr(single_model,0x10,fixture_base+0x6328831u);CHECK(!nr_model(&layout,&model));ptr(single_model,0x10,fixture_base+0x6328830u);
    ptr(single_model,0x28,(uintptr_t)g->widget[panel]);CHECK(!nr_model(&layout,&model));ptr(single_model,0x28,(uintptr_t)g->widget[view]);
    ptr(manager,0x18,(uintptr_t)main_model);CHECK(!nr_model(&layout,&model));ptr(manager,0x18,(uintptr_t)single_model);
    ptr(manager,0x60,fixture_base+0x6328859u);CHECK(!nr_model(&layout,&model));ptr(manager,0x60,fixture_base+0x6328858u);
    word(manager,8,2);CHECK(!nr_model(&layout,&model));word(manager,8,1);
    word(manager,0xC,8);CHECK(!nr_model(&layout,&model));word(manager,0xC,9);
    ptr(main_model,0x60,(uintptr_t)single_model);CHECK(!nr_model(&layout,&model));ptr(main_model,0x60,(uintptr_t)manager);
    fixture_pdx(single_model+0x40,"wrong_single");CHECK(!nr_model(&layout,&model));fixture_pdx(single_model+0x40,"mainmenu_single_player");
    Menu wrong=menu;wrong.found.panel.address=(uintptr_t)g->widget[view];CHECK(!nr_document_load(&wrong,found,&changed));
    for(unsigned tag=1;tag<=3;++tag) {record[2][0x30]=(unsigned char)tag;CHECK(!nr_model(&layout,&model));}record[2][0x30]=0;
    record[2][0x3C]=0;CHECK(!nr_model(&layout,&model));record[2][0x3C]=1;
    ptr(record[2],0,0);CHECK(!nr_model(&layout,&model));ptr(record[2],0,(uintptr_t)scenario_model[0]);
    memcpy(record[2]+64,record[2],64);word(data[2],0x9C,2);CHECK(!nr_model(&layout,&model));word(data[2],0x9C,1);
    record[0][0x30]=0;CHECK(!nr_model(&layout,&model));record[0][0x30]=1;
    ptr(scenario_model[0],0x60,fixture_base+0x673A141u);CHECK(!nr_model(&layout,&model));ptr(scenario_model[0],0x60,fixture_base+0x673A140u);
    word(scenario_model[1],0x50,100);CHECK(nr_model(&layout,&model) && model.scenario[0].id==model.scenario[1].id);
    selected_state(1);word(single_model,0x68,100);CHECK(nr_model(&layout,&model) && model.selected_index==1 && model.selected_id==100);
    word(scenario_model[1],0x50,101);selected_state(0);
    ptr(record[3],0,(uintptr_t)scenario_model[0]);CHECK(!nr_model(&layout,&model));ptr(record[3],0,(uintptr_t)scenario_model[1]);
    /* Registry: aliasy jednego DB legalne, dwa pasujące DB nie. */
    ptr(registry,16,(uintptr_t)database[0]);registry[24]=1;CHECK(nr_model(&layout,&model));
    ptr(registry,16,(uintptr_t)database[1]);CHECK(!nr_model(&layout,&model));registry[24]=0;
    ptr(registry,16,UINTPTR_MAX);CHECK(nr_model(&layout,&model));registry[24]=2;CHECK(!nr_model(&layout,&model));registry[24]=0;
    database_rows[0][5]=(uintptr_t)null_model;CHECK(!nr_model(&layout,&model));database_rows[0][5]=(uintptr_t)scenario_model[5];
    database_rows[0][6]=(uintptr_t)scenario_model[0];word(database[0],0xA4,7);CHECK(!nr_model(&layout,&model));word(database[0],0xA4,6);
    word(database[0],0xA0,5);CHECK(!nr_model(&layout,&model));word(database[0],0xA0,8);
    ptr(database[0],0x38,fixture_base+0x631A319u);CHECK(!nr_model(&layout,&model));ptr(database[0],0x38,fixture_base+0x631A318u);
    registry[8]=0;CHECK(!nr_model(&layout,&model));registry[8]=1;
    /* Getter preference: requirement jest BYTE, heap tylko po exactdescriptor. */
    for(unsigned r=0;r<3;++r) {setting[0xB0]=(unsigned char)r;CHECK(nr_model(&layout,&model) && model.skip==(r==2));}setting[0xB0]=0;
    setting[0xB1]=0xFF;CHECK(nr_model(&layout,&model) && !model.skip);
    _Alignas(8) unsigned char heap_bool[8]={1};bool_variant(0xE8,TRUE,heap_bool,1);CHECK(nr_model(&layout,&model) && model.skip);
    heap_bool[0]=2;CHECK(!nr_model(&layout,&model));bool_variant(0xE8,FALSE,NULL,0);
    ptr(setting,0xE8,fixture_base+0x75C4750u);CHECK(!nr_model(&layout,&model));bool_variant(0xE8,FALSE,NULL,0);
    setting[0xB0]=3;CHECK(!nr_model(&layout,&model));setting[0xB0]=0;
    selected_state(-1);ptr(null_model,0x60,fixture_base+0x631A721u);CHECK(!nr_model(&layout,&model));ptr(null_model,0x60,fixture_base+0x631A720u);
    /* Zmiana między dwoma próbkami nie daje częściowego modelu. */
    unsigned char altered=1;change_on_read((uintptr_t)setting+0xF0,(uintptr_t)setting+0xF0,&altered,1,1);
    CHECK(!nr_model(&layout,&model) && all_zero(&model,sizeof(model)));stop_change();setting[0xF0]=0;
    uint32_t new_type=415;change_on_read(fixture_base+0x8417994u,(uintptr_t)&registered_single,&new_type,4,1);
    CHECK(!nr_model(&layout,&model));stop_change();registered_single=414;
    uintptr_t replacement=(uintptr_t)scenario_model[1];change_on_read((uintptr_t)record[2],(uintptr_t)record[2],&replacement,8,1);
    CHECK(!nr_model(&layout,&model));stop_change();ptr(record[2],0,(uintptr_t)scenario_model[0]);
    CHECK(nr_document_load(&menu,found,&doc));
    /* Graf, widoczność, modal i odbudowa zamiast korzystania ze starego view. */
    word(g->widget[country_caption[0]],0xD8,0x4028);CHECK(!nr_document_load(&menu,found,&changed));word(g->widget[country_caption[0]],0xD8,0x4020);
    ptr(g->widget[country[0]],0xE0,(uintptr_t)manager);CHECK(!nr_document_load(&menu,found,&changed));ptr(g->widget[country[0]],0xE0,(uintptr_t)context);
    uintptr_t saved=g->children[view][5];g->children[view][5]=g->children[view][4];CHECK(!nr_document_load(&menu,found,&changed));g->children[view][5]=saved;
    ptr(g->widget[country[0]],0xF0,(uintptr_t)g->widget[country[0]]);CHECK(!nr_document_load(&menu,found,&changed));ptr(g->widget[country[0]],0xF0,(uintptr_t)g->widget[view]);
    word(g->widget[tools],0x104,1);g->children[tools][0]=(uintptr_t)g->widget[panel];CHECK(!nr_document_load(&menu,found,&changed));word(g->widget[tools],0x104,0);
    unsigned duplicate=add_node(UBER_WIDGET_VTABLE_RVA,"mainmenu_single_player");word(g->widget[duplicate],0xD8,0x6020);
    g->children[layer][2]=(uintptr_t)g->widget[duplicate];word(g->widget[layer],0x104,3);CHECK(!nr_find_checked(&menu,&found) && !found);word(g->widget[layer],0x104,2);
    found=(uintptr_t)g->widget[view];hidden_state(TRUE);
    for(unsigned c=0;c<6;++c) for(unsigned variant=0;variant<2;++variant) {
        word(g->widget[country_branch[c][variant]],0xD8,0x4038);word(g->widget[country_inner[c][variant]],0xD8,0x2008);
    }
    CHECK(nr_hidden(&menu,found,(uintptr_t)single_model));
    CHECK(!nr_recognized(&menu) && !nr_document_current(&menu,&doc) && !nr_format(&doc,1,speech) && !*speech);
    word(manager,8,1);CHECK(!nr_hidden(&menu,found,(uintptr_t)single_model));word(manager,8,0);
    CHECK(!nr_hidden(&menu,found,(uintptr_t)main_model));
    memcpy(g->widget[duplicate],g->widget[view],sizeof(g->widget[duplicate]));g->children[layer][1]=(uintptr_t)g->widget[duplicate];old_view=found;old_reads=0;
    CHECK(!nr_hidden(&menu,old_view,(uintptr_t)single_model) && !old_reads);old_view=0;g->children[layer][1]=(uintptr_t)g->widget[view];
    hidden_state(FALSE);selected_state(-1);CHECK(nr_document_load(&menu,found,&doc));
    text(country_caption[0],"");CHECK(!nr_format(&doc,1,speech) && !*speech);text(country_caption[0],"Country A");
    CHECK(!private_reads);HeapFree(GetProcessHeap(),0,g);printf("NewGameRecommendedContentSelfTest: %u PASS\n",checks);return 0;
}
