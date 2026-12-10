/* Synthetic GUI/model/variant fixtures. No EU5, UI, speech or configuration. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,change_address;
static unsigned change_reads,change_after;
static SIZE_T change_size;
static unsigned char change_value[8];
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    BOOL ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && (uintptr_t)address==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#include "eu5access_inprocess.c"
#include "settings_content.inc"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t p) { memcpy(a+off,&p,8); }
static void word(unsigned char *a,unsigned off,int32_t n) { memcpy(a+off,&n,4); }
static void vec(unsigned char *a,unsigned off,uintptr_t values,int count) {
    ptr(a,off,values);word(a,off+8,count);word(a,off+12,count);
}
static BOOL all_zero(const void *value,size_t length) {
    const unsigned char *b=value; for(size_t i=0;i<length;++i) if(b[i]) return FALSE; return TRUE;
}
static void change_on_read(uintptr_t address,const void *value,SIZE_T size,unsigned after) {
    change_address=address;change_size=size;change_reads=0;change_after=after;memcpy(change_value,value,size);
}
static void stop_change(void) { change_address=0; }
static void variant(unsigned char *setting,unsigned field,unsigned descriptor,uint32_t bits) {
    ptr(setting,field,fixture_base+descriptor);ptr(setting,field+8,bits);
}
static unsigned char widget[40][0x420],data[40][0x110],record[40][128];
static uintptr_t children[40][8]; static unsigned nodes;
static uintptr_t node(unsigned vt,const char *name,unsigned child_count) {
    unsigned i=nodes++; CHECK(i<40 && child_count<=8);
    ptr(widget[i],0,fixture_base+vt);word(widget[i],0xD8,0x4020);
    ptr(widget[i],0xE0,0x123400u);ptr(widget[i],0xF8,(uintptr_t)children[i]);word(widget[i],0x104,(int32_t)child_count);
    float alpha[2]={1,1};memcpy(widget[i]+0x110,alpha,8);
    if(name) strcpy((char *)widget[i]+0x198,name);
    return (uintptr_t)widget[i];
}
static void link(uintptr_t parent,unsigned slot,uintptr_t child) {
    unsigned index=(unsigned)((parent-(uintptr_t)widget)/sizeof(widget[0]));
    children[index][slot]=child;ptr((unsigned char *)child,0xF0,parent);
}
static void supplied(uintptr_t target,unsigned type,unsigned tag,uintptr_t model) {
    unsigned i=(unsigned)((target-(uintptr_t)widget)/sizeof(widget[0]));
    ptr((unsigned char *)target,0xE8,(uintptr_t)data[i]);vec(data[i],0x90,(uintptr_t)record[i],1);
    ptr(record[i],0,model);record[i][0x30]=(unsigned char)tag;word(record[i],0x38,(int32_t)type);record[i][0x3C]=1;
}
int main(void) {
    unsigned char model[0xB0]={0},pages[2][0x48]={{0}},groups[2][0x60]={{0}},entry[0x40]={0},setting[0x180]={0};
    uintptr_t page_ptr[2]={(uintptr_t)pages[0],(uintptr_t)pages[1]},group_ptr[2]={(uintptr_t)groups[0],(uintptr_t)groups[1]},entry_ptr[1]={(uintptr_t)entry};
    uintptr_t root=node(WIDGET_VTABLE_RVA,"_root_",1),window=node(WINDOW_VTABLE_RVA,"jomini_settings_window",1);
    link(root,0,window);ptr(model,0,fixture_base+0x650F480u);ptr(model,0x10,fixture_base+0x650ED88u);ptr(model,0x28,window);
    ptr(model,0x60,(uintptr_t)pages[0]);vec(model,0x68,(uintptr_t)page_ptr,2);supplied(window,1491,1,(uintptr_t)model);
    for(unsigned i=0;i<2;++i) { ptr(pages[i],0,fixture_base+0x650FFD0u);ptr(pages[i],8,(uintptr_t)model); }
    pages[0][0x40]=1;vec(pages[0],0x20,(uintptr_t)group_ptr,2);vec(groups[0],0x48,(uintptr_t)entry_ptr,1);
    SettingsLayout layout={0}; layout.window=window;layout.root=root;layout.context=0x123400u;
    SettingsModel value;
    CHECK(st_model(&layout,&value) && value.address==(uintptr_t)model && value.page_count==2 && value.selected_index==0);
    CHECK(!value.page[0].id_valid); /* Ordinary pages legitimately have no ID. */
    pages[0][0x40]=0;pages[1][0x40]=1;ptr(model,0x60,(uintptr_t)pages[1]);
    CHECK(st_model(&layout,&value) && value.selected_index==1);
    pages[0][0x40]=1; CHECK(!st_model(&layout,&value) && all_zero(&value,sizeof(value)));pages[0][0x40]=0;
    ptr(pages[1],8,window);CHECK(!st_model(&layout,&value));ptr(pages[1],8,(uintptr_t)model);
    page_ptr[1]=page_ptr[0];CHECK(!st_model(&layout,&value));page_ptr[1]=(uintptr_t)pages[1];
    word(model,0x74,17);CHECK(!st_model(&layout,&value));word(model,0x74,2);
    word(model,0x70,1);CHECK(!st_model(&layout,&value));word(model,0x70,2);
    ptr(pages[1],0,fixture_base+0x650FFD1u);CHECK(!st_model(&layout,&value));ptr(pages[1],0,fixture_base+0x650FFD0u);
    ptr(model,0x10,fixture_base+0x650ED89u);CHECK(!st_model(&layout,&value));ptr(model,0x10,fixture_base+0x650ED88u);
    unsigned wi=(unsigned)((window-(uintptr_t)widget)/sizeof(widget[0]));
    record[wi][0x30]=2;CHECK(!st_model(&layout,&value));record[wi][0x30]=1;
    record[wi][0x3C]=0;CHECK(!st_model(&layout,&value));record[wi][0x3C]=1;
    ptr(record[wi],0x28,0xFFFF80139BD30000ULL);CHECK(st_model(&layout,&value)); /* Supplied tag1 ignores getter union. */
    memcpy(record[wi]+64,record[wi],64);word(data[wi],0x98,2);word(data[wi],0x9C,2);CHECK(!st_model(&layout,&value));word(data[wi],0x9C,1);
    pages[0][0x40]=1;pages[1][0x40]=0;ptr(model,0x60,(uintptr_t)pages[0]);
    uintptr_t changed=(uintptr_t)pages[1];change_on_read((uintptr_t)model+0x60,&changed,8,1);
    CHECK(!st_model(&layout,&value));stop_change();ptr(model,0x60,(uintptr_t)pages[0]);
    uintptr_t original_group=group_ptr[1];group_ptr[1]=group_ptr[0];CHECK(!st_model(&layout,&value));group_ptr[1]=original_group;
    word(groups[0],0x54,257);CHECK(!st_model(&layout,&value));word(groups[0],0x54,1);
    CHECK(st_member((uintptr_t)groups[0]+0x48,ST_ENTRY_LIMIT,(uintptr_t)entry,NULL));
    CHECK(!st_member((uintptr_t)groups[0]+0x48,ST_ENTRY_LIMIT,(uintptr_t)model,NULL));

    /* A settings-row tooltip must not be confused with a blocking popup.
     * Unknown sources, modal/window widgets, multiple candidates and broken
     * reciprocal ownership retain the refusal. No native removal is called. */
    {
        unsigned char context[0x500]={0},stack[64]={0};
        uintptr_t source=node(TEXT_VTABLE_RVA,"setting_title",0);
        uintptr_t tiproot=node(WIDGET_VTABLE_RVA,"_tooltip_root_",2);
        uintptr_t tooltip=node(0x6315CE8u,"tooltip_fixture",0);
        uintptr_t dormant=node(0x6315CE8u,"dormant_fixture",0);
        uintptr_t old_context=layout.context;layout.context=(uintptr_t)context;
        const uintptr_t same_context[]={root,window,source,tiproot,tooltip,dormant};
        for(unsigned i=0;i<sizeof(same_context)/sizeof(same_context[0]);++i)
            ptr((unsigned char *)same_context[i],0xE0,layout.context);
        link(window,0,source);link(tiproot,0,tooltip);link(tiproot,1,dormant);
        word((unsigned char *)tooltip,0xD8,0x4000);word((unsigned char *)dormant,0xD8,0x4018);
        supplied(source,1532,1,(uintptr_t)entry);
        ptr(context,0xE0,tiproot);vec(context,0x1C0,(uintptr_t)stack,1);
        ptr(stack,0,tooltip);ptr(stack,8,source);stack[16]=1;
        SettingsModel graph={0};StTooltip tip={0};CHECK(st_model(&layout,&graph));
        CHECK(st_tooltip_layout_sample(&layout,&graph,&tip) && tip.entry==(uintptr_t)entry && tip.window==tooltip);
        stack[16]=0;CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip) && all_zero(&tip,sizeof(tip)));stack[16]=1;
        word(context,0x1C8,2);word(context,0x1CC,2);CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip));word(context,0x1CC,1);
        ptr((unsigned char *)tooltip,0,fixture_base+WINDOW_VTABLE_RVA);CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip));
        ptr((unsigned char *)tooltip,0,fixture_base+0x6315CE8u);
        word((unsigned char *)dormant,0xD8,0x4000);CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip));word((unsigned char *)dormant,0xD8,0x4018);
        ptr((unsigned char *)tooltip,0xF0,window);CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip));ptr((unsigned char *)tooltip,0xF0,tiproot);
        ptr((unsigned char *)source,0xE0,old_context);CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip));ptr((unsigned char *)source,0xE0,layout.context);
        word((unsigned char *)source,0xD8,0x4018);CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip));word((unsigned char *)source,0xD8,0x4020);
        supplied(source,1532,1,(uintptr_t)model);CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip));supplied(source,1532,1,(uintptr_t)entry);
        graph.selected_index=1;CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip));graph.selected_index=0;
        children[(window-(uintptr_t)widget)/sizeof(widget[0])][0]=0;CHECK(!st_tooltip_layout_sample(&layout,&graph,&tip));link(window,0,source);
        CHECK(st_tooltip_layout_sample(&layout,&graph,&tip));
        for(unsigned i=0;i<sizeof(same_context)/sizeof(same_context[0]);++i)
            ptr((unsigned char *)same_context[i],0xE0,old_context);
        layout.context=old_context;
    }

    StValue v;ptr(setting,0,fixture_base+0x65C01A8u);variant(setting,0x100,0x75C4980u,1);
    CHECK(st_value((uintptr_t)setting,ST_BOOL,0x100,&v) && v.value==1 && v.enabled);
    variant(setting,0x100,0x75C4980u,2);CHECK(!st_value((uintptr_t)setting,ST_BOOL,0x100,&v) && all_zero(&v,sizeof(v)));
    variant(setting,0x100,0x75C4750u,1);CHECK(!st_value((uintptr_t)setting,ST_BOOL,0x100,&v));
    unsigned char indirect=0;ptr(setting,0x100,(fixture_base+0x75C4980u)|1u);ptr(setting,0x108,(uintptr_t)&indirect);
    CHECK(st_value((uintptr_t)setting,ST_BOOL,0x100,&v) && v.value==0);
    unsigned char one=1;change_on_read((uintptr_t)&indirect,&one,1,1);CHECK(!st_value((uintptr_t)setting,ST_BOOL,0x100,&v));stop_change();
    ptr(setting,0x108,0);CHECK(!st_value((uintptr_t)setting,ST_BOOL,0x100,&v));
    ptr(setting,0,fixture_base+0x6328DA8u);word(setting,0x120,3);word(setting,0x128,-10);word(setting,0x12C,20);variant(setting,0x100,0x75C4750u,(uint32_t)-4);
    CHECK(st_value((uintptr_t)setting,ST_INT,0x100,&v) && v.value==-4 && v.min==-10 && v.max==20 && v.step==3);
    variant(setting,0x100,0x75C4750u,21);CHECK(!st_value((uintptr_t)setting,ST_INT,0x100,&v));
    variant(setting,0x100,0x75C4750u,10);word(setting,0x120,0);CHECK(!st_value((uintptr_t)setting,ST_INT,0x100,&v));word(setting,0x120,3);
    word(setting,0x128,30);CHECK(!st_value((uintptr_t)setting,ST_INT,0x100,&v));word(setting,0x128,-10);
    word(setting,0xB0,3);CHECK(!st_value((uintptr_t)setting,ST_INT,0x100,&v));word(setting,0xB0,2);
    ptr(setting,0xA8,(uintptr_t)entry);CHECK(st_value((uintptr_t)setting,ST_INT,0x100,&v) && !v.enabled && v.event_requirement==2);ptr(setting,0xA8,0);word(setting,0xB0,0);
    setting[0xB1]=0xAA;setting[0xB2]=0xBB;setting[0xB3]=0xCC;
    CHECK(st_value((uintptr_t)setting,ST_INT,0x100,&v) && v.event_requirement==0); /* B0 is a byte, not padding. */
    ptr(setting,0,fixture_base+0x62E08A8u);float step=.05f,min=0,max=1,pending=.5f;uint32_t fbits;
    memcpy(setting+0x120,&step,4);memcpy(setting+0x128,&min,4);memcpy(setting+0x12C,&max,4);memcpy(&fbits,&pending,4);variant(setting,0x100,0x75C46E0u,fbits);
    CHECK(st_value((uintptr_t)setting,ST_FLOAT,0x100,&v) && v.value==.5 && v.step>0 && v.max==1);
    variant(setting,0x100,0x75C46E0u,0x7FC00000u);CHECK(!st_value((uintptr_t)setting,ST_FLOAT,0x100,&v));
    variant(setting,0x100,0x75C46E0u,0x7F800000u);CHECK(!st_value((uintptr_t)setting,ST_FLOAT,0x100,&v));
    variant(setting,0x100,0x75C46E0u,fbits);word(setting,0x120,(int32_t)0x7F800000u);CHECK(!st_value((uintptr_t)setting,ST_FLOAT,0x100,&v));memcpy(setting+0x120,&step,4);
    variant(setting,0xD0,0x75C46E0u,fbits);CHECK(st_value((uintptr_t)setting,ST_FLOAT,0xD0,&v));
    ptr(setting,0,fixture_base+0x62F3EE0u);unsigned char enum_keys[32]={0};vec(setting,0x150,(uintptr_t)enum_keys,2);variant(setting,0x100,0x75C4750u,1);
    CHECK(st_value((uintptr_t)setting,ST_ENUM,0x100,&v) && v.value==1 && v.max==1);
    variant(setting,0x100,0x75C4750u,2);CHECK(!st_value((uintptr_t)setting,ST_ENUM,0x100,&v));
    variant(setting,0x100,0x75C4750u,1);ptr(setting,0,fixture_base+0x6574830u);
    CHECK(st_value((uintptr_t)setting,ST_ENUM,0x100,&v) && v.bits==1);
    ptr(setting,0,fixture_base+0x65C0828u);CHECK(st_value((uintptr_t)setting,ST_ENUM,0x100,&v) && v.bits==1);
    ptr(setting,0,fixture_base+0x6574838u);CHECK(!st_value((uintptr_t)setting,ST_ENUM,0x100,&v));
    ptr(setting,0,fixture_base+0x65413B8u);variant(setting,0x100,0x75C4980u,1);
    CHECK(st_value((uintptr_t)setting,ST_BOOL,0x100,&v) && v.bits==1);
    ptr(setting,0,fixture_base+0x65C01A8u);variant(setting,0x100,0x75C4980u,0);ptr(entry,0x30,(uintptr_t)setting);

    uintptr_t grid=node(0x656BE68u,"settings",2);link(window,0,grid);layout.groups=grid;
    uintptr_t group=node(0x6582930u,"settings_grouping",2),hidden=node(0x6582930u,"settings_grouping",0);
    link(grid,0,group);link(grid,1,hidden);word((unsigned char *)hidden,0xD8,0x4038);
    supplied(group,1489,0,(uintptr_t)groups[0]);supplied(hidden,1489,0,(uintptr_t)groups[1]);
    uintptr_t icon=node(0x657F3A8u,NULL,1),header=node(TEXT_VTABLE_RVA,NULL,0),flow=node(0x6582930u,NULL,1),rows=node(0x656BE68u,"grouping_gridbox",2);
    link(group,0,icon);link(icon,0,header);fixture_pdx((unsigned char *)header+0x3C8,"Synthetic group");
    link(group,1,flow);link(flow,0,rows);
    uintptr_t title=node(TEXT_VTABLE_RVA,"setting_title",0),control=node(0x6315CE8u,"setting_bool",1),cb=node(0x65728D0u,"setting_bool_cb",0);
    link(rows,0,title);link(rows,1,control);link(control,0,cb);supplied(title,1532,1,(uintptr_t)entry);supplied(control,1532,1,(uintptr_t)entry);
    fixture_pdx((unsigned char *)title+0x3C8,"\x16setting_immediatly!Synthetic option");
    SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));CHECK(doc!=NULL);
    doc->layout=layout;CHECK(st_model(&layout,&doc->model));doc->loaded=TRUE;
    CHECK(st_load_rows(doc) && doc->count==2 && doc->item[0].kind==ST_GROUP && doc->item[1].kind==ST_BOOL);
    CHECK(!wcscmp(doc->item[1].label,L"Synthetic option"));
    WCHAR speech[4096];SettingsItem fresh;
    CHECK(st_item_current(doc,1,&fresh) && fresh.value.bits==0);
    CHECK(st_format(doc,ST_AREA_OPTIONS,1,speech,4096) && wcsstr(speech,L"Niezaznaczone") && !wcsstr(speech,L"setting_immediatly"));
    CHECK(st_format(doc,ST_AREA_OPTIONS,0,speech,4096) && wcsstr(speech,L"Grupa. Synthetic group"));
    variant(setting,0x100,0x75C4980u,1);CHECK(st_item_current(doc,1,&fresh) && fresh.value.bits==1);
    CHECK(st_format(doc,ST_AREA_OPTIONS,1,speech,4096) && wcsstr(speech,L"Zaznaczone"));
    CHECK(!st_format(doc,ST_AREA_OPTIONS,1,speech,5) && !*speech);
    CHECK(!st_format(doc,ST_AREA_COUNT,0,speech,4096) && !*speech);
    ptr(entry,0x30,(uintptr_t)groups);CHECK(!st_item_current(doc,1,&fresh) && all_zero(&fresh,sizeof(fresh)));ptr(entry,0x30,(uintptr_t)setting);
    unsigned ti=(unsigned)((title-(uintptr_t)widget)/sizeof(widget[0]));ptr(record[ti],0,(uintptr_t)model);CHECK(!st_item_current(doc,1,&fresh));ptr(record[ti],0,(uintptr_t)entry);
    word((unsigned char *)cb,0xD8,2);CHECK(st_item_current(doc,1,&fresh) && !fresh.enabled);word((unsigned char *)cb,0xD8,0);
    word((unsigned char *)control,0xD8,0x4038);CHECK(!st_item_current(doc,1,&fresh));word((unsigned char *)control,0xD8,0x4020);
    pages[0][0x40]=0;pages[1][0x40]=1;ptr(model,0x60,(uintptr_t)pages[1]);CHECK(!st_item_current(doc,1,&fresh));
    pages[0][0x40]=1;pages[1][0x40]=0;ptr(model,0x60,(uintptr_t)pages[0]);
    doc->count=0;word((unsigned char *)rows,0x104,1);CHECK(!st_load_rows(doc));word((unsigned char *)rows,0x104,2);
    /* Live Map row86 showed present=1/tag0 with an empty public caption.
     * Keep its source header and typed presence, and refuse the stale inverse. */
    unsigned char input_action[0xB8]={0},input_datasource[0xE8]={0};uintptr_t input_provider=(uintptr_t)input_datasource;
    ptr(setting,0,fixture_base+0x65C0630u);vec(setting,0x130,(uintptr_t)input_action,1);
    ptr((unsigned char *)control,0,fixture_base+0x656D6E8u);strcpy((char *)control+0x198,"setting_input_binding");
    unsigned ci=(unsigned)((control-(uintptr_t)widget)/sizeof(widget[0]));
    ptr(record[ci]+64,0,fixture_base+0x75F34B0u);ptr(record[ci]+64,8,(uintptr_t)setting);
    ptr(record[ci]+64,0x28,fixture_base+0x2BA7010u);record[ci][64+0x30]=3;word(record[ci]+64,0x38,1493);record[ci][64+0x3C]=1;
    word(data[ci],0x98,2);word(data[ci],0x9C,2);
    uintptr_t input_grid=node(0x656BE68u,"setting_input_actions_gridbox",1),input_flow=node(0x6582930u,NULL,3);
    link(control,0,input_grid);link(input_grid,0,input_flow);supplied(input_flow,1494,0,(uintptr_t)input_action);
    ptr((unsigned char *)input_grid,0x378,(uintptr_t)&input_provider);ptr(input_datasource,0,fixture_base+0x65101E8u);
    ptr(input_datasource,0xD8,(uintptr_t)setting+0x130);
    uintptr_t input_title=node(TEXT_VTABLE_RVA,NULL,0),input_button[2],input_caption[2];
    link(input_flow,0,input_title);fixture_pdx((unsigned char *)input_title+0x3C8,"Synthetic action");
    for(unsigned i=0;i<2;++i) {
        input_button[i]=node(BUTTON_VTABLE_RVA,i?"input_hotkey_2":"input_hotkey_1",1);
        input_caption[i]=node(TEXT_VTABLE_RVA,NULL,0);link(input_flow,i+1,input_button[i]);link(input_button[i],0,input_caption[i]);
        fixture_pdx((unsigned char *)input_caption[i]+0x3C8,"");
    }
    input_action[0x34+0x28]=1;input_action[0x34+0x24]=0;input_action[0x34]=7;
    pages[0][0x3C]=1;word(pages[0],0x38,ST_INPUT_PAGE_HASH);
    CHECK(st_model(&layout,&doc->model) && doc->model.page[0].id_hash==ST_INPUT_PAGE_HASH);
    doc->count=0;CHECK(st_load_rows(doc) && doc->count==4 && doc->item[1].kind==ST_BINDING);
    CHECK(st_format(doc,ST_AREA_OPTIONS,1,speech,4096) && wcsstr(speech,L"Grupa przypisań. Synthetic option"));
    CHECK(st_item_current(doc,2,&fresh) && fresh.kind==ST_INPUT_SLOT && fresh.input_present && !fresh.display[0]);
    CHECK(st_format(doc,ST_AREA_OPTIONS,2,speech,4096) && wcsstr(speech,L"Przypisanie istnieje, gra nie podała nazwy") && !wcsstr(speech,L"Brak przypisania"));
    CHECK(st_item_current(doc,3,&fresh) && !fresh.input_present && !fresh.display[0]);
    CHECK(st_format(doc,ST_AREA_OPTIONS,3,speech,4096) && wcsstr(speech,L"Brak przypisania"));
    input_action[0x34+0x28]=0;fixture_pdx((unsigned char *)input_caption[0]+0x3C8,"ESCAPE");
    CHECK(!st_item_current(doc,2,&fresh) && all_zero(&fresh,sizeof(fresh)));
    CHECK(!st_format(doc,ST_AREA_OPTIONS,2,speech,4096) && !speech[0]);
    doc->count=0;CHECK(!st_load_rows(doc));
    input_action[0x34+0x28]=1;
    doc->count=0;CHECK(st_load_rows(doc) && st_format(doc,ST_AREA_OPTIONS,2,speech,4096) && wcsstr(speech,L"ESCAPE"));
    /* Own undo remains distinct from the disabled native Restore. SaveClose
     * stays last on an ordinary page and on the bindings page. */
    doc->footer_count=2;wcscpy(doc->footer[0],L"Native restore");wcscpy(doc->footer[1],L"Native save");
    doc->footer_enabled[0]=FALSE;doc->footer_enabled[1]=TRUE;
    CHECK(st_footer_native_index(doc,0)==ST_RESTORE && st_footer_native_index(doc,1)==ST_SAVE_CLOSE);
    CHECK(st_footer_add_restore(doc) && doc->footer_count==3 && st_footer_undo_index(doc)==1);
    CHECK(!doc->footer_enabled[0] && !doc->footer_enabled[1] && doc->footer_enabled[2] && !wcscmp(doc->footer[2],L"Native save"));
    CHECK(st_footer_native_index(doc,0)==ST_RESTORE && st_footer_native_index(doc,1)== -1 && st_footer_native_index(doc,2)==ST_SAVE_CLOSE);
    CHECK(st_footer_extra_current(doc,1,&fresh) && fresh.kind==ST_INPUT_RESTORE && fresh.control==window && !fresh.enabled);
    CHECK(st_format(doc,ST_AREA_FOOTER,1,speech,4096) && wcsstr(speech,L"Przycisk warstwy dostępności") && wcsstr(speech,L"Cofnij przypisania i nazwę pliku"));
    CHECK(wcsstr(speech,L"tymczasowo wyłączona") && !wcsstr(speech,L"Enter aktywuje"));
    doc->footer_extra[0].control=root;CHECK(!st_footer_extra_current(doc,1,&fresh) && all_zero(&fresh,sizeof(fresh)));
    doc->footer_extra[0].control=window;doc->footer_extra[0].page=(uintptr_t)pages[1];CHECK(!st_footer_extra_current(doc,1,&fresh));
    doc->footer_count=5;wcscpy(doc->footer[4],L"Native save");doc->footer_enabled[4]=TRUE;
    for(unsigned i=0;i<3;++i) {ZeroMemory(&doc->footer_extra[i],sizeof(doc->footer_extra[i]));doc->footer_extra[i].kind=ST_INPUT_SAVE+i;doc->footer_extra[i].control=10+i;}
    CHECK(st_footer_native_index(doc,4)==ST_SAVE_CLOSE && st_footer_undo_index(doc)== -1);
    CHECK(st_footer_add_restore(doc) && doc->footer_count==6 && st_footer_undo_index(doc)==4);
    CHECK(!doc->footer_enabled[0] && !doc->footer_enabled[4] && doc->footer_enabled[5] && !wcscmp(doc->footer[5],L"Native save"));
    CHECK(doc->footer_extra[0].control==10 && doc->footer_extra[1].control==11 && doc->footer_extra[2].control==12);
    CHECK(st_footer_native_index(doc,0)==ST_RESTORE && st_footer_native_index(doc,4)== -1 && st_footer_native_index(doc,5)==ST_SAVE_CLOSE);
    CHECK(st_footer_extra_current(doc,4,&fresh) && fresh.kind==ST_INPUT_RESTORE);
    CHECK(!st_footer_add_restore(doc) && doc->footer_count==6);
    WCHAR label[256]=L"\x16" L"setting_immediatly!First \x16" L"setting_restart!second";
    CHECK(st_clean_label(label) && !wcscmp(label,L"First second"));
    wcscpy(label,L"\x16missing terminator");CHECK(!st_clean_label(label) && !*label);
    wcscpy(label,L"\x15style text");CHECK(!st_clean_label(label) && !*label);
    wcscpy(label,L"\x15X; 2048×1536\x15!");CHECK(st_clean_label(label) && !wcscmp(label,L"2048×1536"));
    wcscpy(label,L"Before \x15X; 1680×1050\x15! after; punctuation!");
    CHECK(st_clean_label(label) && !wcscmp(label,L"Before 1680×1050 after; punctuation!"));
    wcscpy(label,L"\x15X; outer \x15X; inner\x15! value\x15!");
    CHECK(st_clean_label(label) && !wcscmp(label,L"outer inner value"));
    wcscpy(label,L"\x15X; 2048×1536");CHECK(!st_clean_label(label) && !*label);
    wcscpy(label,L"2048×1536\x15!");CHECK(!st_clean_label(label) && !*label);
    wcscpy(label,L"\x15X 2048×1536\x15!");CHECK(!st_clean_label(label) && !*label);

    unsigned char enum_cache[72]={0},enum_vector[24]={0},enum_entries[2][0x38]={{0}};
    ptr(setting,0,fixture_base+0x62F3EE0u);variant(setting,0x100,0x75C4750u,1);
    fixture_pdx(enum_keys,"first_key");fixture_pdx(enum_keys+16,"second_key");
    vec(setting,0x150,(uintptr_t)enum_keys,2);
    for(unsigned i=0;i<2;++i) {
        fixture_pdx(enum_entries[i],i?"second_key":"first_key");
        fixture_pdx(enum_entries[i]+0x10,i?"Second public label":"First public label");ptr(enum_entries[i],0x30,(uintptr_t)setting);
    }
    vec(enum_vector,0,(uintptr_t)enum_entries,2);
    ptr(model,0x88,(uintptr_t)enum_cache);word(model,0x90,1);word(model,0x94,1);model[0x98]=1;
    uint32_t hash=0x811C9DC5u;uintptr_t setting_pointer=(uintptr_t)setting;
    for(unsigned i=0;i<8;++i) hash=(hash^((setting_pointer>>(i*8u))&255u))*0x1000193u;
    unsigned bucket=(hash&1u)*24u;enum_cache[bucket+4]=1;ptr(enum_cache,bucket+8,setting_pointer);ptr(enum_cache,bucket+16,(uintptr_t)enum_vector);
    SettingsItem choice_item=doc->item[1];choice_item.kind=ST_ENUM;StChoices *choices=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*choices));CHECK(choices!=NULL);
    CHECK(st_choices(&doc->model,&choice_item,choices) && choices->count==2 && choices->selected==1);
    CHECK(!wcscmp(choices->label[0],L"First public label") && !strcmp(choices->key[1],"second_key"));
    CHECK(st_enum_label(&doc->model,&choice_item,label,256) && !wcscmp(label,L"Second public label"));
    fixture_pdx(enum_entries[1]+0x10,"\x15X; 2048×1536\x15!");
    CHECK(st_choices(&doc->model,&choice_item,choices) && !wcscmp(choices->label[1],L"2048×1536"));
    fixture_pdx(enum_entries[1]+0x10,"Second public label");
    ptr(enum_entries[1],0x30,(uintptr_t)model);CHECK(!st_choices(&doc->model,&choice_item,choices) && all_zero(choices,sizeof(*choices)));ptr(enum_entries[1],0x30,(uintptr_t)setting);
    fixture_pdx(enum_entries[1],"wrong_key");CHECK(!st_choices(&doc->model,&choice_item,choices));fixture_pdx(enum_entries[1],"second_key");
    word(enum_vector,0xC,1);CHECK(!st_choices(&doc->model,&choice_item,choices));word(enum_vector,0xC,2);
    enum_cache[bucket+4]=0;CHECK(!st_choices(&doc->model,&choice_item,choices));enum_cache[bucket+4]=1;
    word(model,0x94,2);CHECK(!st_choices(&doc->model,&choice_item,choices));word(model,0x94,1);
    word(model,0x90,0);CHECK(!st_choices(&doc->model,&choice_item,choices));word(model,0x90,1);
    uintptr_t wrong=0;change_on_read((uintptr_t)enum_vector,&wrong,8,1);
    CHECK(!st_choices(&doc->model,&choice_item,choices));stop_change();ptr(enum_vector,0,(uintptr_t)enum_entries);
    /* Measured ColorBlind index0 is an equal empty key with a public label.
     * The exception must not permit another index/type or a missing owner. */
    ptr(setting,0,fixture_base+0x6574830u);variant(setting,0x100,0x75C4750u,0);
    fixture_pdx(enum_keys,"");fixture_pdx(enum_entries[0],"");fixture_pdx(enum_entries[0]+0x10,"Domyślnie");
    CHECK(st_choices(&doc->model,&choice_item,choices) && choices->selected==0 && !choices->key[0][0] && !wcscmp(choices->label[0],L"Domyślnie"));
    CHECK(st_enum_label(&doc->model,&choice_item,label,256) && !wcscmp(label,L"Domyślnie"));
    fixture_pdx(enum_entries[0],"mismatch");CHECK(!st_choices(&doc->model,&choice_item,choices) && all_zero(choices,sizeof(*choices)));fixture_pdx(enum_entries[0],"");
    fixture_pdx(enum_keys,"mismatch");CHECK(!st_choices(&doc->model,&choice_item,choices));fixture_pdx(enum_keys,"");
    ptr(enum_entries[0],0x30,0);CHECK(!st_choices(&doc->model,&choice_item,choices));ptr(enum_entries[0],0x30,(uintptr_t)setting);
    ptr(setting,0x150,0);CHECK(!st_choices(&doc->model,&choice_item,choices));ptr(setting,0x150,(uintptr_t)enum_keys);
    ptr(setting,0,fixture_base+0x62F3EE0u);CHECK(!st_choices(&doc->model,&choice_item,choices));ptr(setting,0,fixture_base+0x6574830u);
    fixture_pdx(enum_keys,"first_key");fixture_pdx(enum_entries[0],"first_key");
    fixture_pdx(enum_keys+16,"");fixture_pdx(enum_entries[1],"");
    CHECK(!st_choices(&doc->model,&choice_item,choices) && all_zero(choices,sizeof(*choices)));
    fixture_pdx(enum_keys+16,"second_key");fixture_pdx(enum_entries[1],"second_key");
    fixture_pdx(enum_entries[0]+0x10,"First public label");ptr(setting,0,fixture_base+0x62F3EE0u);variant(setting,0x100,0x75C4750u,1);
    HeapFree(GetProcessHeap(),0,choices);
    ptr(setting,0,fixture_base+0x65C0570u);ptr(setting,0x100,fixture_base+0x75C46C8u);fixture_pdx(setting+0x108,"Synthetic");
    CHECK(st_string((uintptr_t)setting,0x100,label,256) && !wcscmp(label,L"Synthetic"));
    unsigned char indirect_string[16];fixture_pdx(indirect_string,"Synthetic indirect setting");
    ptr(setting,0x100,(fixture_base+0x75C46C8u)|1u);ptr(setting,0x108,(uintptr_t)indirect_string);
    CHECK(st_string((uintptr_t)setting,0x100,label,256) && !wcscmp(label,L"Synthetic indirect setting"));
    ptr(setting,0x108,0);CHECK(!st_string((uintptr_t)setting,0x100,label,256) && !*label);
    ptr(setting,0x100,fixture_base+0x75C4750u);CHECK(!st_string((uintptr_t)setting,0x100,label,256));
#ifdef EU5ACCESS_SETTINGS_CONTROLLER
    SettingsUi ui={0};ui.document=doc;doc->count=5;doc->tab_count=2;doc->footer_count=2;
    ui.selection[0]=1;ui.selection[1]=4;ui.selection[2]=1;ui.area=1;
    CHECK(st_next_area(ST_AREA_FOOTER,NAV_AREA_NEXT)==ST_AREA_TABS);
    CHECK(st_next_area(ST_AREA_TABS,NAV_AREA_PREV)==ST_AREA_FOOTER);
    st_reconcile_positions(&ui);CHECK(ui.selection[0]==1 && ui.selection[1]==4 && ui.selection[2]==1 && ui.area==1);
    doc->count=2;st_reconcile_positions(&ui);CHECK(ui.selection[1]==1 && ui.selection[0]==1);
    doc->count=0;st_reconcile_positions(&ui);CHECK(ui.selection[1]==-1);
    doc->count=3;st_reconcile_positions(&ui);CHECK(ui.selection[1]==0);
    SettingsModel alternate=doc->model;alternate.selected=(uintptr_t)pages[1];alternate.selected_index=1;
    CHECK(st_same_graph(&doc->model,&alternate));alternate.page[0].groups=0;CHECK(!st_same_graph(&doc->model,&alternate));
    ui.awaiting=ST_WAIT_ITEM;ui.deadline=100;ui.issued_model=doc->model;ui.issued_item=choice_item;ui.issued_page=choice_item.page;
    CHECK(!st_expire_wait(&ui,99) && ui.awaiting==ST_WAIT_ITEM);
    CHECK(st_expire_wait(&ui,100) && ui.awaiting==ST_WAIT_NONE && !ui.issued_page && all_zero(&ui.issued_model,sizeof(ui.issued_model)));
    ui.awaiting=ST_WAIT_TAB;ui.deadline=3;CHECK(!st_expire_wait(&ui,0xFFFFFFFFu));CHECK(st_expire_wait(&ui,3));
    ui.document=NULL;
#endif
    HeapFree(GetProcessHeap(),0,doc);
    printf("settings content selftest: %u checks PASS; no EU5, settings writes, speech or config\n",checks);
    return 0;
}
