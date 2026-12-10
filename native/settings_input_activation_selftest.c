/* Synthetic actor preflight and ownership fixtures. No EU5, game calls,
 * editors, key injection, receiving-byte writes, speech or config files. */
#define WIN32_LEAN_AND_MEAN
#define EU5ACCESS_READONLY_RESEARCH
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,fixture_profile,fixture_notify,change_address;
static unsigned change_reads,change_after;static SIZE_T change_size;
static unsigned char change_value[8];
static BOOL input_actor_fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address,actual=at;BOOL ok;
    if(at==fixture_base+0x83FF680u && size==8) {actual=(uintptr_t)&fixture_profile;memcpy(out,&fixture_profile,8);*got=8;ok=TRUE;}
    else if(at==fixture_base+0x8355660u && size==8) {actual=(uintptr_t)&fixture_notify;memcpy(out,&fixture_notify,8);*got=8;ok=TRUE;}
    else ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && at==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)actual,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory input_actor_fixture_read
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}} while(0)
static void put_ptr(unsigned char *a,unsigned at,uintptr_t value) {memcpy(a+at,&value,8);}
static void put_u32(unsigned char *a,unsigned at,uint32_t value) {memcpy(a+at,&value,4);}
static void change_on_read(uintptr_t at,const void *value,SIZE_T size,unsigned after) {
    change_address=at;change_size=size;change_reads=0;change_after=after;memcpy(change_value,value,size);
}
static void disable_change(void) {change_address=0;change_size=0;change_reads=change_after=0;}
static StInputValue absent(void) {StInputValue value={0};value.type=-1;return value;}
static StInputValue present(int type,unsigned char data) {
    StInputValue value={0};value.present=1;value.type=type;
    unsigned active=type==0?16u:type==1?36u:28u;
    memset(value.payload,data,active);return value;
}
static void set_slot(unsigned char action[0xB8],unsigned slot,const StInputValue *value) {
    unsigned char record[40]={0};CHECK(si_encode_union(value,record));
    memcpy(action+0x34u+slot*0x2Cu,record,40);action[0x34u+slot*0x2Cu+0x28u]=value->present;
}
static void graph_tests(void) {
    SettingsModel a={0},b;
    a.address=1;a.window=2;a.data=3;a.record=4;a.records=5;a.pages=6;a.page_count=2;a.selected=10;
    a.page[0].address=10;a.page[0].groups=100;a.page[0].group_count=3;a.page[0].id_valid=1;a.page[0].id_hash=ST_INPUT_PAGE_HASH;a.page[0].selected=1;
    a.page[1].address=20;a.page[1].groups=200;a.page[1].group_count=2;a.page[1].id_valid=1;a.page[1].id_hash=30;
    b=a;CHECK(si_same_graph(&a,&b));
    b.selected=20;b.selected_index=1;b.page[0].selected=0;b.page[1].selected=1;CHECK(si_same_graph(&a,&b));
    b.page[1].groups++;CHECK(!si_same_graph(&a,&b));b=a;b.page[0].group_count++;CHECK(!si_same_graph(&a,&b));
    b=a;b.page[1].address++;CHECK(!si_same_graph(&a,&b));b=a;b.page[0].id_hash++;CHECK(!si_same_graph(&a,&b));
    b=a;b.records++;CHECK(!si_same_graph(&a,&b));b=a;b.record++;CHECK(!si_same_graph(&a,&b));
    b=a;b.page_count=ST_PAGE_LIMIT+1;CHECK(!si_same_graph(&a,&b));
    b=a;b.page_count=0;CHECK(!si_same_graph(&b,&b));CHECK(!si_same_graph(NULL,&a));
    SettingsLayout layout={0},other={0};layout.window=7;layout.context=8;layout.root=9;other=layout;
    CHECK(si_same_layout(&layout,&other));other.context++;CHECK(!si_same_layout(&layout,&other));
}
static void union_tests(void) {
    unsigned char record[40];StInputValue empty=absent(),value=present(0,0x42);
    CHECK(si_value_restorable(&empty));CHECK(si_encode_union(&empty,record));CHECK(record[0x24]==0xFF);
    for(unsigned i=0;i<0x24;++i) CHECK(!record[i]);
    CHECK(si_value_restorable(&value));CHECK(si_encode_union(&value,record));CHECK(record[0]==0x42 && record[0x24]==0);
    CHECK(!record[16]);value.payload[16]=1;CHECK(!si_value_restorable(&value));CHECK(!si_encode_union(&value,record));
    value=present(1,0x51);CHECK(si_encode_union(&value,record));CHECK(record[35]==0x51 && record[0x24]==1);
    value=present(2,0x61);CHECK(si_encode_union(&value,record));CHECK(record[27]==0x61 && !record[28] && record[0x24]==2);
    value.payload[28]=1;CHECK(!si_value_restorable(&value));value=absent();value.payload[0]=1;CHECK(!si_value_restorable(&value));
    value=absent();value.type=0;CHECK(!si_value_restorable(&value));value=absent();value.present=1;CHECK(!si_value_restorable(&value));
    value=present(0,0);value.present=2;CHECK(!si_value_restorable(&value));value=present(0,0);value.type=3;CHECK(!si_value_restorable(&value));
    /* A present type0 variant may have no public formatted name. Neither
     * empty text nor a zero active payload changes its actual presence. */
    value=present(0,0);CHECK(si_value_restorable(&value));CHECK(!st_input_equal(&value,&empty));
}
static void snapshot_tests(void) {
    SiGlobalSnapshot *a=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*a));
    SiGlobalSnapshot *b=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*b));CHECK(a && b);
    a->count=2;a->action[0].id=101;a->action[1].id=202;
    for(unsigned i=0;i<2;++i) for(unsigned s=0;s<3;++s) a->action[i].slot[s]=absent();
    a->action[0].slot[0]=present(0,4);a->action[1].slot[2]=present(2,5);*b=*a;
    CHECK(si_snapshot_unique(a));CHECK(si_snapshot_membership(a,b));CHECK(si_snapshot_values_equal(a,b));
    /* A native profile replacement/reordering is keyed by ID, not allocation
     * or array position; this also tests hidden slot2 in whole-profile undo. */
    b->profile=123;b->array=456;b->action[0]=a->action[1];b->action[1]=a->action[0];
    CHECK(si_snapshot_membership(a,b));CHECK(si_snapshot_values_equal(a,b));
    b->action[0].slot[2]=present(2,7);CHECK(si_snapshot_membership(a,b));CHECK(!si_snapshot_values_equal(a,b));
    b->action[0].id=b->action[1].id;CHECK(!si_snapshot_unique(b));CHECK(!si_snapshot_membership(a,b));
    *b=*a;b->action[1].id=303;CHECK(!si_snapshot_membership(a,b));CHECK(!si_snapshot_values_equal(a,b));
    *b=*a;b->count=1;CHECK(!si_snapshot_membership(a,b));b->count=SI_GLOBAL_ACTION_LIMIT+1;CHECK(!si_snapshot_unique(b));
    b->count=-1;CHECK(!si_snapshot_unique(b));CHECK(si_snapshot_id(a,101)==&a->action[0]);CHECK(!si_snapshot_id(a,999));
    SecureZeroMemory(a,sizeof(*a));SecureZeroMemory(b,sizeof(*b));HeapFree(GetProcessHeap(),0,a);HeapFree(GetProcessHeap(),0,b);
}
static void global_read_tests(void) {
    unsigned char profile[0x48]={0},notify[16]={0},actions[2][0xB8];uintptr_t contexts[4]={0};
    memset(actions,0xAB,sizeof(actions));fixture_profile=(uintptr_t)profile;fixture_notify=(uintptr_t)notify;
    put_ptr(profile,0x20,(uintptr_t)actions);put_u32(profile,0x28,2);put_u32(profile,0x2C,2);
    put_ptr(profile,0x38,(uintptr_t)contexts);put_u32(profile,0x40,0);put_u32(profile,0x44,0);
    StInputValue empty=absent(),key=present(0,3);
    for(unsigned i=0;i<2;++i) {put_u32(actions[i],0,100+i);for(unsigned s=0;s<3;++s)set_slot(actions[i],s,&empty);}
    set_slot(actions[0],0,&key);
    SiGlobalSnapshot *snapshot=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*snapshot));CHECK(snapshot!=NULL);
    CHECK(si_global_snapshot(snapshot));CHECK(snapshot->count==2 && snapshot->action[0].id==100);
    CHECK(st_input_equal(&snapshot->action[0].slot[0],&key));CHECK(snapshot->action[1].slot[2].type==-1);
    put_u32(actions[1],0,100);CHECK(!si_global_snapshot(snapshot));put_u32(actions[1],0,101);
    put_u32(profile,0x28,1);CHECK(!si_global_snapshot(snapshot));put_u32(profile,0x28,2);
    put_u32(profile,0x2C,SI_GLOBAL_ACTION_LIMIT+1);CHECK(!si_global_snapshot(snapshot));put_u32(profile,0x2C,2);
    put_u32(profile,0x40,1);put_u32(profile,0x44,2);CHECK(!si_global_snapshot(snapshot));put_u32(profile,0x40,0);put_u32(profile,0x44,0);
    uintptr_t saved_notify=fixture_notify;fixture_notify=0;CHECK(!si_global_snapshot(snapshot));fixture_notify=saved_notify;
    unsigned char unknown=3;actions[0][0x34+0x24]=unknown;CHECK(!si_global_snapshot(snapshot));set_slot(actions[0],0,&key);
    uint32_t changed_id=999;change_on_read((uintptr_t)actions[0],&changed_id,4,1);
    CHECK(!si_global_snapshot(snapshot));disable_change();put_u32(actions[0],0,100);
    uint32_t changed_count=1;change_on_read((uintptr_t)profile+0x2C,&changed_count,4,1);
    CHECK(!si_global_snapshot(snapshot));disable_change();put_u32(profile,0x2C,2);
    CHECK(si_global_snapshot(snapshot));SecureZeroMemory(snapshot,sizeof(*snapshot));HeapFree(GetProcessHeap(),0,snapshot);
    SecureZeroMemory(profile,sizeof(profile));SecureZeroMemory(actions,sizeof(actions));fixture_profile=fixture_notify=0;
}
static void manager_tests(void) {
    unsigned char manager[0x500]={0};StInputNativeStamp stamp={0};unsigned char state;
    stamp.verified=TRUE;stamp.manager=(uintptr_t)manager;stamp.id=77;stamp.slot=1;stamp.original=present(1,0x31);
    put_u32(manager,0x4C8,77);put_u32(manager,0x4F4,1);memcpy(manager+0x4CC,stamp.original.payload,36);manager[0x4F0]=1;
    CHECK(si_manager_matches((uintptr_t)manager,&stamp,&state) && state==0);
    manager[0x4F8]=1;CHECK(si_manager_matches((uintptr_t)manager,&stamp,&state) && state==1);
    manager[0x4F8]=2;CHECK(!si_manager_matches((uintptr_t)manager,&stamp,&state));manager[0x4F8]=0;
    put_u32(manager,0x4F4,0);CHECK(!si_manager_matches((uintptr_t)manager,&stamp,&state));put_u32(manager,0x4F4,1);
    put_u32(manager,0x4C8,78);CHECK(!si_manager_matches((uintptr_t)manager,&stamp,&state));put_u32(manager,0x4C8,77);
    manager[0x4CC]++;CHECK(!si_manager_matches((uintptr_t)manager,&stamp,&state));manager[0x4CC]--;
    manager[0x4F0]=0;CHECK(!si_manager_matches((uintptr_t)manager,&stamp,&state));manager[0x4F0]=1;
    uint32_t newslot=0;change_on_read((uintptr_t)manager+0x4F4,&newslot,4,1);
    CHECK(!si_manager_matches((uintptr_t)manager,&stamp,&state));disable_change();put_u32(manager,0x4F4,1);
    stamp.original=absent();manager[0x4F0]=0xFF;memset(manager+0x4CC,0xAD,36);
    CHECK(si_manager_matches((uintptr_t)manager,&stamp,&state)); /* inactive backup padding is not data */
    stamp.manager++;CHECK(!si_manager_matches((uintptr_t)manager,&stamp,&state));stamp.manager--;
    stamp.verified=FALSE;CHECK(!si_manager_matches((uintptr_t)manager,&stamp,&state));
    SecureZeroMemory(manager,sizeof(manager));SecureZeroMemory(&stamp,sizeof(stamp));
}
static void capture_timeout_tests(void) {
    CHECK(!si_capture_due(SI_CAPTURE_KEY,1000,1499,TRUE,TRUE));CHECK(si_capture_due(SI_CAPTURE_KEY,1000,1500,TRUE,TRUE));
    CHECK(!si_capture_due(SI_CAPTURE_ARMED,1000,15999,TRUE,TRUE));CHECK(si_capture_due(SI_CAPTURE_ARMED,1000,16000,TRUE,TRUE));
    CHECK(si_capture_due(SI_CAPTURE_IDLE,0,1,TRUE,TRUE));CHECK(si_capture_due(SI_CAPTURE_STOP,0,1,TRUE,TRUE));
    CHECK(si_capture_due(99,0,1,TRUE,TRUE));CHECK(si_capture_due(SI_CAPTURE_ARMED,0,1,TRUE,FALSE));
    CHECK(!si_capture_due(SI_CAPTURE_STOP,0,1,FALSE,FALSE));
    CHECK(si_capture_due(SI_CAPTURE_KEY,0xFFFFFF00u,244u,TRUE,TRUE));
    CHECK(!si_capture_due(SI_CAPTURE_KEY,0xFFFFFF00u,243u,TRUE,TRUE));
}
static void filename_baseline_tests(void) {
    CHECK(si_filename_valid(L"fixture-profile.txt"));CHECK(si_filename_valid(L"profil-żąć"));
    CHECK(!si_filename_valid(L""));CHECK(!si_filename_valid(L".."));CHECK(!si_filename_valid(L"a/b"));
    CHECK(!si_filename_valid(L"a\\b"));CHECK(!si_filename_valid(L"C:profile"));CHECK(!si_filename_valid(L"trailing. "));
    CHECK(!si_filename_valid(L"CON.txt"));CHECK(!si_filename_valid(L"lpt1"));CHECK(!si_filename_valid(L"NUL"));
    CHECK(si_filename_restorable(L""));CHECK(si_filename_restorable(L"unchanged-original"));
    /* Undo copies an original form draft, without interpreting it as a path
     * or opening a file. Creation/edit validation is intentionally stricter. */
    CHECK(si_filename_restorable(L"old/opaque-draft"));CHECK(!si_filename_valid(L"old/opaque-draft"));
    WCHAR text[ST_TEXT_LIMIT]={0};for(unsigned i=0;i<SI_FILENAME_LIMIT;++i) text[i]=L'a';
    CHECK(si_filename_restorable(text));CHECK(si_filename_valid(text));text[SI_FILENAME_LIMIT]=L'a';
    CHECK(!si_filename_restorable(text));CHECK(!si_filename_valid(text));
    WCHAR malformed[2]={0xD800,0};CHECK(!si_filename_restorable(malformed));CHECK(!si_filename_valid(malformed));
    SettingsModel model={0},current;SettingsLayout layout={0};SiFilenameBaseline baseline={0};
    model.address=10;model.window=20;model.data=30;model.record=40;model.records=50;model.pages=60;
    model.page_count=2;model.selected=70;model.page[0].address=70;model.page[0].groups=80;model.page[0].group_count=1;
    model.page[1].address=90;model.page[1].groups=100;model.page[1].group_count=1;
    layout.window=20;layout.context=110;layout.root=120;
    baseline.layout=layout;baseline.model=model;baseline.verified=TRUE;wcscpy(baseline.draft,L"original-fixture");
    CHECK(si_filename_baseline_matches(&baseline,&layout,&model));
    current=model;current.selected=90;current.selected_index=1;current.page[0].selected=0;current.page[1].selected=1;
    CHECK(si_filename_baseline_matches(&baseline,&layout,&current)); /* Bindings -> Audio -> Restore */
    current.pages++;CHECK(!si_filename_baseline_matches(&baseline,&layout,&current));current=model;current.page[1].groups++;
    CHECK(!si_filename_baseline_matches(&baseline,&layout,&current));current=model;current.address++;
    CHECK(!si_filename_baseline_matches(&baseline,&layout,&current));
    SettingsLayout wrong=layout;wrong.context++;CHECK(!si_filename_baseline_matches(&baseline,&wrong,&model));
    baseline.verified=FALSE;CHECK(!si_filename_baseline_matches(&baseline,&layout,&model));baseline.verified=TRUE;
    baseline.draft[0]=0;CHECK(si_filename_baseline_matches(&baseline,&layout,&model)); /* exact original empty */
    /* Clear owns only memory. Even when a capture-receiving obligation must
     * survive, the private filename baseline is erased and not retained. */
    wcscpy(baseline.draft,L"synthetic-private-draft");si_filename_baseline=baseline;
    si_native_session.hwnd=(HWND)(uintptr_t)0x1234;si_native_session.owns_popup=TRUE;
    si_native_session.stamp.capturing=TRUE;si_native_session.stamp.generation=8;
    si_session_clear();SiFilenameBaseline zero={0};
    CHECK(!memcmp(&si_filename_baseline,&zero,sizeof(zero)));
    CHECK(si_native_session.owns_popup && si_native_session.stamp.capturing && !si_native_session.stamp.native_valid);
    CHECK(si_capture.blocked && si_capture.phase==SI_CAPTURE_STOP);
    /* Fixture teardown changes our synthetic hook/session memory only. */
    SecureZeroMemory(&si_native_session,sizeof(si_native_session));SecureZeroMemory(&si_capture,sizeof(si_capture));
    SecureZeroMemory(&baseline,sizeof(baseline));SecureZeroMemory(text,sizeof(text));SecureZeroMemory(malformed,sizeof(malformed));
}
static void undo_tests(void) {
    SiGlobalSnapshot *baseline=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*baseline));
    SiGlobalSnapshot *current=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*current));CHECK(baseline && current);
    BOOL available=TRUE;SiFilenameBaseline filename={0};WCHAR malformed[2]={0xD800,0};
    CHECK(!si_undo_available(NULL,&available) && !available);CHECK(!si_undo_available(NULL,NULL));
    CHECK(si_undo_values(NULL,NULL,NULL,NULL,&available) && !available);
    CHECK(!si_undo_values(NULL,NULL,NULL,NULL,NULL));
    baseline->count=2;baseline->action[0].id=11;baseline->action[1].id=22;
    for(unsigned i=0;i<2;++i) for(unsigned s=0;s<3;++s) baseline->action[i].slot[s]=absent();
    baseline->action[0].slot[0]=present(0,0);*current=*baseline;
    CHECK(si_undo_values(baseline,current,NULL,NULL,&available) && !available);
    current->action[1].slot[2]=present(2,7);
    CHECK(si_undo_values(baseline,current,NULL,NULL,&available) && available);
    CHECK(!si_undo_values(baseline,NULL,NULL,NULL,&available) && !available);
    *current=*baseline;current->action[1].id=11;
    CHECK(!si_undo_values(baseline,current,NULL,NULL,&available) && !available);
    *current=*baseline;current->action[1].id=33;
    CHECK(!si_undo_values(baseline,current,NULL,NULL,&available) && !available);
    *current=*baseline;current->action[0].slot[1].type=3;
    CHECK(!si_undo_values(baseline,current,NULL,NULL,&available) && !available);
    filename.verified=TRUE;wcscpy(filename.draft,L"original-fixture");
    CHECK(si_undo_values(NULL,NULL,&filename,L"original-fixture",&available) && !available);
    CHECK(si_undo_values(NULL,NULL,&filename,L"edited-fixture",&available) && available);
    CHECK(!si_undo_values(NULL,NULL,&filename,NULL,&available) && !available);
    CHECK(!si_undo_values(NULL,NULL,&filename,malformed,&available) && !available);
    *current=*baseline;current->action[0].slot[0]=absent();
    CHECK(!si_undo_values(baseline,current,&filename,malformed,&available) && !available);
    filename.draft[0]=0;CHECK(si_undo_values(NULL,NULL,&filename,L"",&available) && !available);
    CHECK(si_undo_values(NULL,NULL,&filename,L"new-fixture",&available) && available);
    /* All baseline reads are private memory. Unknown graph/values never
     * turn the own button into an enabled native Restore. */
    SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));CHECK(doc);
    doc->loaded=TRUE;doc->layout.window=101;doc->layout.button[ST_RESTORE]=102;
    doc->model.address=103;doc->model.pages=104;doc->model.records=105;doc->model.selected=106;
    doc->footer_count=3;doc->footer_extra[0].kind=ST_INPUT_RESTORE;
    doc->footer_extra[0].control=101;doc->footer_extra[0].page=106;
    ActivationRequest request={0};request.settings_input_action=TRUE;request.settings_input_operation=SI_OP_RESTORE;
    request.settings_window=101;request.settings_model=103;request.settings_pages=104;
    request.settings_records=105;request.settings_page=106;request.settings_area=ST_AREA_FOOTER;
    request.settings_index=1;request.settings_kind=ST_INPUT_RESTORE;request.settings_control=101;
    CHECK(si_restore_request_identity(&request,doc));CHECK(!doc->footer_enabled[0]);
    request.tester.ok_button=102;CHECK(!si_restore_request_identity(&request,doc));request.tester.ok_button=0;
    request.settings_action=TRUE;CHECK(!si_restore_request_identity(&request,doc));request.settings_action=FALSE;
    request.settings_input_operation=SI_OP_SHOW;CHECK(!si_restore_request_identity(&request,doc));request.settings_input_operation=SI_OP_RESTORE;
    request.settings_page++;CHECK(!si_restore_request_identity(&request,doc));request.settings_page--;
    request.settings_control++;CHECK(!si_restore_request_identity(&request,doc));request.settings_control--;
    doc->footer_extra[0].control++;CHECK(!si_restore_request_identity(&request,doc));doc->footer_extra[0].control--;
    doc->footer_count=6;doc->footer_extra[3]=doc->footer_extra[0];request.settings_index=4;
    CHECK(si_restore_request_identity(&request,doc));doc->footer_count=5;CHECK(!si_restore_request_identity(&request,doc));
    doc->footer_count=3;request.settings_input_action=FALSE;request.settings_action=TRUE;
    request.settings_index=ST_RESTORE;request.tester.ok_button=102;
    CHECK(!si_restore_request_identity(&request,doc));doc->footer_enabled[0]=TRUE;
    CHECK(si_restore_request_identity(&request,doc));request.settings_index=1;CHECK(!si_restore_request_identity(&request,doc));
    SecureZeroMemory(&si_native_session,sizeof(si_native_session));SecureZeroMemory(&si_capture,sizeof(si_capture));
    CHECK(si_restore_idle());si_native_session.stamp.capturing=TRUE;CHECK(!si_restore_idle());
    si_native_session.stamp.capturing=FALSE;si_capture.phase=SI_CAPTURE_STOP;CHECK(!si_restore_idle());
    SecureZeroMemory(&si_native_session,sizeof(si_native_session));SecureZeroMemory(&si_capture,sizeof(si_capture));
    SecureZeroMemory(&request,sizeof(request));SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);
    SecureZeroMemory(&filename,sizeof(filename));SecureZeroMemory(malformed,sizeof(malformed));
    SecureZeroMemory(baseline,sizeof(*baseline));SecureZeroMemory(current,sizeof(*current));
    HeapFree(GetProcessHeap(),0,baseline);HeapFree(GetProcessHeap(),0,current);
}
int main(void) {
    graph_tests();union_tests();snapshot_tests();global_read_tests();manager_tests();capture_timeout_tests();filename_baseline_tests();undo_tests();
    printf("settings input activation self-test: PASS (%u checks)\n",checks);return 0;
}
