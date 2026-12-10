/* Exact description-row grammar and stale-model fixtures. No game or writes
 * outside these synthetic structures; no callbacks, speech or config. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,change_address;
static unsigned change_reads,change_after;
static SIZE_T change_size;
static unsigned char change_value[8];
static BOOL description_fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    BOOL ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && (uintptr_t)address==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory description_fixture_read
#include "eu5access_inprocess.c"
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
static unsigned char widgets[32][0x420],data[32][0x110],records[32][128];
static uintptr_t children[32][8];
static unsigned nodes;
static unsigned node_index(uintptr_t address) { return (unsigned)((address-(uintptr_t)widgets)/sizeof(widgets[0])); }
static uintptr_t node(unsigned vt,const char *name,unsigned count) {
    unsigned i=nodes++;CHECK(i<32 && count<=8);
    ptr(widgets[i],0,fixture_base+vt);word(widgets[i],0xD8,0x4020);
    ptr(widgets[i],0xE0,0x123400u);ptr(widgets[i],0xF8,(uintptr_t)children[i]);word(widgets[i],0x104,(int32_t)count);
    float alpha[2]={1,1};memcpy(widgets[i]+0x110,alpha,8);
    if(name) strcpy((char *)widgets[i]+0x198,name);
    return (uintptr_t)widgets[i];
}
static void link(uintptr_t parent,unsigned slot,uintptr_t child) {
    children[node_index(parent)][slot]=child;ptr((unsigned char *)child,0xF0,parent);
}
static void supplied(uintptr_t target,unsigned type,unsigned tag,uintptr_t model) {
    unsigned i=node_index(target);ptr((unsigned char *)target,0xE8,(uintptr_t)data[i]);
    vec(data[i],0x90,(uintptr_t)records[i],1);ptr(records[i],0,model);
    records[i][0x30]=(unsigned char)tag;word(records[i],0x38,(int32_t)type);records[i][0x3C]=1;
}
static void row_layout(uintptr_t grid,const uintptr_t *nodes_in,unsigned count) {
    memset(children[node_index(grid)],0,sizeof(children[0]));word((unsigned char *)grid,0x104,(int32_t)count);
    for(unsigned i=0;i<count;++i) link(grid,i,nodes_in[i]);
}
static void fresh_doc(SettingsDocument *doc,const SettingsLayout *layout) {
    ZeroMemory(doc,sizeof(*doc));doc->layout=*layout;doc->loaded=TRUE;
    CHECK(st_model(layout,&doc->model));
}
int main(void) {
    unsigned char model[0xB0]={0},page[0x48]={0},group_model[0x60]={0},entry[2][0x40]={{0}},setting[2][0x180]={{0}};
    uintptr_t pages[1]={(uintptr_t)page},groups[1]={(uintptr_t)group_model},entries[2]={(uintptr_t)entry[0],(uintptr_t)entry[1]};
    uintptr_t root=node(WIDGET_VTABLE_RVA,"_root_",1),window=node(WINDOW_VTABLE_RVA,"jomini_settings_window",1);
    link(root,0,window);ptr(model,0,fixture_base+0x650F480u);ptr(model,0x10,fixture_base+0x650ED88u);
    ptr(model,0x28,window);ptr(model,0x60,(uintptr_t)page);vec(model,0x68,(uintptr_t)pages,1);
    supplied(window,1491,1,(uintptr_t)model);ptr(page,0,fixture_base+0x650FFD0u);ptr(page,8,(uintptr_t)model);
    page[0x40]=1;vec(page,0x20,(uintptr_t)groups,1);vec(group_model,0x48,(uintptr_t)entries,2);
    for(unsigned i=0;i<2;++i) {
        ptr(setting[i],0,fixture_base+0x65C01A8u);ptr(setting[i],0x100,fixture_base+0x75C4980u);
        ptr(setting[i],0x108,i);ptr(entry[i],0x30,(uintptr_t)setting[i]);
    }
    uintptr_t grid=node(0x656BE68u,"settings",1),group=node(0x6582930u,"settings_grouping",2);
    link(window,0,grid);link(grid,0,group);supplied(group,1489,0,(uintptr_t)group_model);
    uintptr_t icon=node(0x657F3A8u,NULL,1),header=node(TEXT_VTABLE_RVA,NULL,0),flow=node(0x6582930u,NULL,1);
    uintptr_t rows=node(0x656BE68u,"grouping_gridbox",3);
    link(group,0,icon);link(icon,0,header);fixture_pdx((unsigned char *)header+0x3C8,"Fixture group");
    link(group,1,flow);link(flow,0,rows);
    uintptr_t title=node(TEXT_VTABLE_RVA,"setting_title",0),description=node(TEXT_VTABLE_RVA,"setting_desc",0);
    uintptr_t control=node(0x6315CE8u,"setting_bool",1),cb=node(0x65728D0u,"setting_bool_cb",0);
    uintptr_t second_title=node(TEXT_VTABLE_RVA,"setting_title",0),second_control=node(0x6315CE8u,"setting_bool",1);
    uintptr_t second_cb=node(0x65728D0u,"setting_bool_cb",0),second_description=node(TEXT_VTABLE_RVA,"setting_desc",0);
    link(control,0,cb);link(second_control,0,second_cb);
    supplied(title,1532,1,(uintptr_t)entry[0]);supplied(description,1532,1,(uintptr_t)entry[0]);
    supplied(control,1532,1,(uintptr_t)entry[0]);supplied(second_title,1532,1,(uintptr_t)entry[1]);
    supplied(second_control,1532,1,(uintptr_t)entry[1]);supplied(second_description,1532,1,(uintptr_t)entry[0]);
    fixture_pdx((unsigned char *)title+0x3C8,"First option");fixture_pdx((unsigned char *)second_title+0x3C8,"Second option");
    fixture_pdx((unsigned char *)description+0x3C8,"A separate public description.");
    fixture_pdx((unsigned char *)second_description+0x3C8,"Unexpected duplicate.");
    SettingsLayout layout={0};layout.root=root;layout.window=window;layout.context=0x123400u;layout.groups=grid;
    SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));CHECK(doc!=NULL);
    const uintptr_t pair[]={title,control},triple[]={title,description,control},two_rows[]={title,description,control,second_title,second_control};
    row_layout(rows,pair,2);fresh_doc(doc,&layout);CHECK(st_load_rows(doc) && doc->count==2 && doc->item[1].kind==ST_BOOL);
    row_layout(rows,triple,3);fresh_doc(doc,&layout);
    CHECK(st_load_rows(doc) && doc->count==3 && doc->item[1].kind==ST_BOOL && doc->item[2].kind==ST_DESC);
    CHECK(doc->item[2].title==description && doc->item[2].control==description && doc->item[2].entry==(uintptr_t)entry[0]);
    CHECK(doc->item[2].setting==(uintptr_t)setting[0] && !wcscmp(doc->item[2].label,L"A separate public description."));
    WCHAR speech[4096];SettingsItem fresh;
    CHECK(st_format(doc,ST_AREA_OPTIONS,2,speech,4096) && !wcscmp(speech,L"A separate public description."));
    CHECK(!wcsstr(speech,L"Tekst") && !wcsstr(speech,L"Enter"));
    row_layout(rows,two_rows,5);fresh_doc(doc,&layout);
    CHECK(st_load_rows(doc) && doc->count==4 && doc->item[3].entry==(uintptr_t)entry[1] && doc->item[3].kind==ST_BOOL);
    row_layout(rows,triple,3);fresh_doc(doc,&layout);CHECK(st_load_rows(doc));
    word((unsigned char *)description,0xD8,0x4038);CHECK(!st_item_current(doc,2,&fresh));
    fresh_doc(doc,&layout);CHECK(st_load_rows(doc) && doc->count==2);
    word((unsigned char *)title,0xD8,0x4038);word((unsigned char *)control,0xD8,0x4038);
    fresh_doc(doc,&layout);CHECK(st_load_rows(doc) && doc->count==1);
    word((unsigned char *)description,0xD8,0x4020);fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));
    word((unsigned char *)title,0xD8,0x4020);word((unsigned char *)control,0xD8,0x4020);
    unsigned di=node_index(description),ci=node_index(control);
    records[di][0x30]=2;fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));records[di][0x30]=1;
    records[di][0x3C]=0;fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));records[di][0x3C]=1;
    ptr(records[di],0,(uintptr_t)entry[1]);fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));ptr(records[di],0,(uintptr_t)entry[0]);
    memcpy(records[di]+64,records[di],64);word(data[di],0x98,2);word(data[di],0x9C,2);
    fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));word(data[di],0x98,1);word(data[di],0x9C,1);
    ptr(records[ci],0,(uintptr_t)entry[1]);fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));ptr(records[ci],0,(uintptr_t)entry[0]);
    ptr((unsigned char *)description,0xE0,0x765400u);fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));ptr((unsigned char *)description,0xE0,layout.context);
    ptr((unsigned char *)description,0xF0,group);fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));ptr((unsigned char *)description,0xF0,rows);
    ptr((unsigned char *)description,0,fixture_base+TEXT_VTABLE_RVA+1u);fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));ptr((unsigned char *)description,0,fixture_base+TEXT_VTABLE_RVA);
    fixture_pdx((unsigned char *)description+0x3C8,"");fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));
    fixture_pdx((unsigned char *)description+0x3C8,"A separate public description.");
    change_address=(uintptr_t)records[di];change_size=8;change_after=1;change_reads=0;
    uintptr_t changed=(uintptr_t)entry[1];memcpy(change_value,&changed,8);
    fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));change_address=0;ptr(records[di],0,(uintptr_t)entry[0]);
    entries[0]=(uintptr_t)entry[1];entries[1]=(uintptr_t)entry[0];fresh_doc(doc,&layout);
    CHECK(st_load_rows(doc) && doc->item[2].entry_index==1); /* Membership, not static order. */
    entries[1]=(uintptr_t)entry[1];SettingsModel malformed;
    CHECK(!st_model(&layout,&malformed)); /* Duplicate model entries cannot support a row. */
    entries[0]=(uintptr_t)entry[0];entries[1]=(uintptr_t)entry[1];
    const uintptr_t trailing[]={title},orphan[]={description,control},duplicate[]={title,description,second_description,control};
    row_layout(rows,trailing,1);fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));
    row_layout(rows,orphan,2);fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));
    row_layout(rows,duplicate,4);fresh_doc(doc,&layout);CHECK(!st_load_rows(doc));
    row_layout(rows,triple,3);fresh_doc(doc,&layout);CHECK(st_load_rows(doc) && doc->count==3);
    HeapFree(GetProcessHeap(),0,doc);
    printf("settings description selftest: %u checks PASS; no EU5, callbacks, speech or config\n",checks);
    return 0;
}
