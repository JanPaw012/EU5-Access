/* Bounded model/ownership/text/filter checks, without EU5, input or NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
static uintptr_t fixture_base;
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#include "eu5access_inprocess.c"
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
#include "pdx_string_fixture.inc"
static void set_pointer(unsigned char *at,unsigned offset,uintptr_t pointer) { memcpy(at+offset,&pointer,8); }
static void set_word(unsigned char *at,unsigned offset,int32_t value) { memcpy(at+offset,&value,4); }
#include "achievements_tree_selftest.inc"
int main(void) {
    unsigned char api_vt[0x50]={0},api[0x50]={0},achievement[0x30]={0},row[0x50]={0};
    fixture_base=(uintptr_t)api_vt-0x65459F0u;
    set_pointer(api,0,(uintptr_t)api_vt); set_pointer(api_vt,0x28,fixture_base+0x19636D0u);
    set_pointer(achievement,0x10,(uintptr_t)api); set_pointer(row,0,(uintptr_t)achievement);
    fixture_pdx(row+8,"Name"); fixture_pdx(row+0x18,"Full description.");
    WCHAR name[256],description[2048],speech[MAX_TESTER_SPEECH]; BOOL unlocked;
    CHECK(ach_row_read((uintptr_t)row,name,description,&unlocked) && !unlocked);
    CHECK(!wcscmp(name,L"Name") && !wcscmp(description,L"Full description."));
    api[0x40]=1; CHECK(ach_row_read((uintptr_t)row,name,description,&unlocked) && unlocked);
    api[0x40]=2; CHECK(!ach_row_read((uintptr_t)row,name,description,&unlocked)); api[0x40]=0;
    set_pointer(api_vt,0x28,fixture_base+0x19636D1u); CHECK(!ach_row_read((uintptr_t)row,name,description,&unlocked));
    set_pointer(api_vt,0x28,fixture_base+0x19636D0u);
    fixture_pdx(row+8,"\xFF"); CHECK(!ach_row_read((uintptr_t)row,name,description,&unlocked));
    fixture_pdx(row+8,"Name"); fixture_pdx(row+0x18,"A\x15! B");
    CHECK(!ach_row_read((uintptr_t)row,name,description,&unlocked));
    fixture_pdx(row+0x18,"Line one\nLine two"); CHECK(ach_row_read((uintptr_t)row,name,description,&unlocked));
    CHECK(!wcscmp(description,L"Line one Line two")); fixture_pdx(row+0x18,"Full description.");
    unsigned char manager[0x80]={0},records[144]={0},model[0x90]={0};
    uintptr_t groups[1]={0}; AchLayout layout={0}; AchModel resolved;
    layout.window=(uintptr_t)achievement;
    set_pointer(manager,0x60,(uintptr_t)records); set_word(manager,0x68,2); set_word(manager,0x6C,1);
    set_pointer(records,0,(uintptr_t)model); set_pointer(records,8,fixture_base+0x642F588u); set_pointer(records,16,(uintptr_t)model);
    set_pointer(model,0,fixture_base+0x642FD80u); set_pointer(model,0x10,fixture_base+0x642F560u);
    set_pointer(model,0x28,layout.window); fixture_pdx(model+0x40,"achievements_window");
    set_pointer(model,0x58,fixture_base+0x642FB58u); set_pointer(model,0x60,(uintptr_t)groups);
    set_word(model,0x68,5); set_word(model,0x6C,5);
    CHECK(ach_model_at((uintptr_t)manager,&layout,&resolved) && resolved.filter==0 && resolved.address==(uintptr_t)model);
    set_word(model,0x78,2); CHECK(ach_model_at((uintptr_t)manager,&layout,&resolved) && resolved.filter==2);
    set_word(model,0x78,1); CHECK(!ach_model_at((uintptr_t)manager,&layout,&resolved)); set_word(model,0x78,0);
    set_pointer(records,16,(uintptr_t)row); CHECK(!ach_model_at((uintptr_t)manager,&layout,&resolved));
    set_pointer(records,16,(uintptr_t)model);
    memcpy(records+72,records,72); set_word(manager,0x6C,2); CHECK(!ach_model_at((uintptr_t)manager,&layout,&resolved));
    set_word(manager,0x6C,1); set_word(model,0x6C,6); CHECK(!ach_model_at((uintptr_t)manager,&layout,&resolved));
    set_word(model,0x6C,5); set_word(manager,0x6C,9); CHECK(!ach_model_at((uintptr_t)manager,&layout,&resolved));
    set_word(manager,0x6C,1); fixture_pdx(model+0x40,"wrong_window"); CHECK(!ach_model_at((uintptr_t)manager,&layout,&resolved));
    fixture_pdx(model+0x40,"achievements_window"); set_pointer(model,0x28,0);
    CHECK(!ach_model_at((uintptr_t)manager,&layout,&resolved));
    AchDocument doc={0}; uintptr_t visible[1]={(uintptr_t)row};
    doc.loaded=TRUE; doc.count=5; doc.view_count=5; for(unsigned i=0;i<5;++i) doc.view[i]=i;
    doc.rows=1; doc.model.group[0].visible=(uintptr_t)visible; doc.model.group[0].visible_count=1;
    doc.items[0]=(AchItem){ACH_FILTER_ALL,0,0,0}; doc.items[1]=(AchItem){ACH_FILTER_UNLOCKED,0,0,0};
    doc.items[2]=(AchItem){ACH_EMPTY,0,0,0}; doc.items[3]=(AchItem){ACH_ROW,0,(uintptr_t)row,0}; doc.items[4]=(AchItem){ACH_CLOSE,0,0,0};
    CHECK(ach_format_item(&doc,TRUE,speech) && wcsstr(speech,L"Filtr, wybrany"));
    doc.selection=1; CHECK(ach_format_item(&doc,FALSE,speech) && !wcsstr(speech,L"wybrany"));
    doc.model.filter=2; CHECK(ach_format_item(&doc,FALSE,speech) && wcsstr(speech,L"wybrany"));
    doc.selection=2; CHECK(ach_format_item(&doc,FALSE,speech) && wcsstr(speech,L"Brak osiągnięć"));
    doc.selection=3; CHECK(!ach_format_item(&doc,FALSE,speech)); /* Locked never read under unlocked filter. */
    doc.model.filter=0; CHECK(ach_format_item(&doc,FALSE,speech) && wcsstr(speech,L"niezdobyte") && wcsstr(speech,L"Full description."));
    api[0x40]=1; CHECK(ach_format_item(&doc,FALSE,speech) && wcsstr(speech,L"Osiągnięcie, zdobyte"));
    visible[0]=0; CHECK(!ach_format_item(&doc,FALSE,speech)); visible[0]=(uintptr_t)row;
    doc.items[3].slot=1; CHECK(!ach_format_item(&doc,FALSE,speech));
    doc.selection=move_selection(0,NAV_LAST,doc.count); CHECK(doc.selection==4 && ach_format_item(&doc,FALSE,speech) && wcsstr(speech,L"Zamknij. Przycisk"));
    doc.selection=move_selection(4,NAV_FIRST,doc.count); CHECK(doc.selection==0);
    doc.selection=5; CHECK(!ach_format_item(&doc,FALSE,speech));
    unsigned char rows[2*ACH_MODEL_ROW_STRIDE]={0}; AchGroup group={0};
    group.all=(uintptr_t)rows; group.all_count=2;
    CHECK(ach_row_member(&group,(uintptr_t)rows));
    CHECK(ach_row_member(&group,(uintptr_t)rows+128));
    CHECK(!ach_row_member(&group,(uintptr_t)rows+80));
    CHECK(!ach_row_member(&group,(uintptr_t)rows+256));
    CHECK(!ach_row_member(&group,(uintptr_t)rows-1));
    group.all_count=0; CHECK(!ach_row_member(&group,(uintptr_t)rows));
    test_tree();
    printf("ACHIEVEMENTS_SELFTEST checks=%u PASS\n",checks); return 0;
}
