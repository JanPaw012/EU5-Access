/* Own-process diagnostic bridge fixtures. No EU5, hooks, input, focus or NVDA.
 * Only the fixed game root table and vtable code slots are substituted; all
 * widget, ownership, parent/child, flags and public-label reads use real RPM.
 * The foreground remains a foreign HWND. A separate WinAPI fixture pins the game
 * HWND; the real message-only test window is never shown or focused. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned char test_table[256],test_nodes[46][0xA00],test_contexts[2][0x500];
static uintptr_t test_children[46][16];
static unsigned test_reads,test_private_reads,test_mutation_hits;
static uintptr_t test_mutation_address;
static unsigned test_mutation_after;
static uint32_t test_mutation_value;
static volatile LONG *test_mutation_stop;
static DWORD test_tick=10000;
static HWND test_foreground,test_game_window;
static HWND test_get_foreground(void) {return test_foreground;}
static BOOL test_is_visible(HWND window) {return window && window==test_game_window;}
static void test_code(void) {}
static DWORD test_get_tick(void) { return test_tick; }
static BOOL test_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t address=(uintptr_t)at,base=(uintptr_t)GetModuleHandleW(NULL);
    ++test_reads;
    if(address>=(uintptr_t)test_nodes[45] && address<(uintptr_t)test_nodes[45]+sizeof(test_nodes[45]))++test_private_reads;
    if(process==GetCurrentProcess() && address==base+0x75DE0A8u && size==sizeof(test_table)) {
        memcpy(out,test_table,size);if(got)*got=size;return TRUE;
    }
    if(process==GetCurrentProcess() && size==8u &&
       (address==base+0x6566B50u+0x58u || address==base+0x6315CE8u+0x58u)) {
        uintptr_t function=(uintptr_t)&test_code;memcpy(out,&function,8);if(got)*got=8;return TRUE;
    }
    BOOL okay=ReadProcessMemory(process,at,out,size,got);
    if(okay && address==test_mutation_address && size==4u && ++test_mutation_hits==test_mutation_after) {
        if(test_mutation_stop)InterlockedExchange(test_mutation_stop,1);
        else memcpy((void *)test_mutation_address,&test_mutation_value,4);
    }
    return okay;
}
#define GetTickCount test_get_tick
#define GetForegroundWindow test_get_foreground
#define IsWindowVisible test_is_visible
#define ReadProcessMemory test_rpm
#define EU5ACCESS_ACTIVATION_SELFTEST
#define EU5ACCESS_DIAGNOSTIC_WINDOW_SELFTEST
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#undef GetTickCount
#undef GetForegroundWindow
#undef IsWindowVisible
#include "pdx_string_fixture.inc"
static unsigned checks;
static BOOL test_window_ready=TRUE,test_modifiers;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line %u: %s\n",(unsigned)__LINE__,#x);exit(1);}}while(0)
static BOOL activation_fixture_window_ready(HWND window,DWORD thread) {return test_window_ready && window==test_foreground && thread==GetCurrentThreadId();}
static BOOL activation_fixture_modifiers(void) {return test_modifiers;}
static int activation_fixture_call(const ActivationRequest *request,OkBinding *binding) {(void)request;(void)binding;CHECK(FALSE);return ACT_FAULT;}
/* Explicit WinAPI double: no real OS foreground, activation, hooks or input. */
typedef struct TestOsWindow {
    HWND window,owner,ancestor;DWORD pid,thread;BOOL exists,visible,enabled,iconic;
    LONG_PTR style,exstyle;WCHAR class_name[64];
} TestOsWindow;
static TestOsWindow test_windows[2];
static unsigned test_window_count,test_info_calls,test_info_mutate;
static BOOL test_enum_fail,test_info_fail,test_class_fail;
static GUITHREADINFO test_gui_info;
static TestOsWindow *test_os_find(HWND window) {
    for(unsigned i=0;i<test_window_count;++i)if(test_windows[i].window==window)return &test_windows[i];
    return NULL;
}
static BOOL WINAPI test_os_enumerate(WNDENUMPROC callback,LPARAM context) {
    if(test_enum_fail)return FALSE;
    for(unsigned i=0;i<test_window_count;++i)if(!callback(test_windows[i].window,context))return FALSE;
    return TRUE;
}
static BOOL WINAPI test_os_exists(HWND window) {TestOsWindow *p=test_os_find(window);return p && p->exists;}
static BOOL WINAPI test_os_visible(HWND window) {TestOsWindow *p=test_os_find(window);return p && p->visible;}
static BOOL WINAPI test_os_enabled(HWND window) {TestOsWindow *p=test_os_find(window);return p && p->enabled;}
static BOOL WINAPI test_os_iconic(HWND window) {TestOsWindow *p=test_os_find(window);return p && p->iconic;}
static DWORD WINAPI test_os_thread(HWND window,LPDWORD pid) {
    TestOsWindow *p=test_os_find(window);if(pid)*pid=p?p->pid:0;return p?p->thread:0;
}
static HWND WINAPI test_os_get_window(HWND window,UINT command) {
    TestOsWindow *p=test_os_find(window);return p && command==GW_OWNER?p->owner:NULL;
}
static HWND WINAPI test_os_ancestor(HWND window,UINT command) {
    TestOsWindow *p=test_os_find(window);return p && command==GA_ROOT?p->ancestor:NULL;
}
static LONG_PTR WINAPI test_os_long(HWND window,int command) {
    TestOsWindow *p=test_os_find(window);return !p?0:command==GWL_STYLE?p->style:p->exstyle;
}
static int WINAPI test_os_class(HWND window,LPWSTR name,int capacity) {
    TestOsWindow *p=test_os_find(window);if(!p || test_class_fail || capacity<(int)wcslen(p->class_name)+1)return 0;
    wcscpy(name,p->class_name);return (int)wcslen(name);
}
static BOOL WINAPI test_os_thread_info(DWORD thread,PGUITHREADINFO info) {
    if(test_info_fail || thread!=test_windows[0].thread || info->cbSize!=sizeof(*info))return FALSE;
    *info=test_gui_info;info->cbSize=sizeof(*info);
    if(++test_info_calls==test_info_mutate)test_windows[0].enabled=FALSE;
    return TRUE;
}
static const DbWindowApi test_os_api={test_os_enumerate,test_os_exists,test_os_visible,test_os_enabled,test_os_iconic,
    test_os_thread,test_os_get_window,test_os_ancestor,test_os_long,test_os_class,test_os_thread_info,GetCurrentProcessId};
static void reset_os_windows(void) {
    ZeroMemory(test_windows,sizeof(test_windows));ZeroMemory(&test_gui_info,sizeof(test_gui_info));
    test_window_count=1;test_info_calls=test_info_mutate=0;test_enum_fail=test_info_fail=test_class_fail=FALSE;
    test_windows[0].window=test_game_window;test_windows[0].ancestor=test_game_window;
    test_windows[0].pid=GetCurrentProcessId();test_windows[0].thread=GetCurrentThreadId();
    test_windows[0].exists=test_windows[0].visible=test_windows[0].enabled=TRUE;
    wcscpy(test_windows[0].class_name,L"OwnFixture");
    db_window_test_api=&test_os_api;test_foreground=(HWND)(uintptr_t)0xF00D;
}
static void test_background_window(void) {
    DbWindowPin pin={0},current={0};reset_os_windows();unsigned reads=test_reads;
    CHECK(test_foreground!=test_game_window && !own_window_foreground());
    CHECK(db_window_pick_with(&test_os_api,&pin) && pin.window==test_game_window && pin.thread==GetCurrentThreadId());
    CHECK(db_window_pin_current_with(&test_os_api,&pin));
    CHECK(!db_window_pick_with(NULL,&current) && !current.window && !current.thread);
    CHECK(!db_window_pick_with(&test_os_api,NULL));
    current=pin;current.window=(HWND)(uintptr_t)2;CHECK(!db_window_pin_current_with(&test_os_api,&current));
    current=pin;++current.thread;CHECK(!db_window_pin_current_with(&test_os_api,&current));
    test_windows[0].pid++;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_windows[0].thread++;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_windows[0].window=(HWND)(uintptr_t)2;test_windows[0].ancestor=test_windows[0].window;
    CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    BOOL *properties[]={&test_windows[0].exists,&test_windows[0].visible,&test_windows[0].enabled};
    for(unsigned i=0;i<sizeof(properties)/sizeof(properties[0]);++i) {
        *properties[i]=FALSE;CHECK(!db_window_pick_with(&test_os_api,&current) && !current.window && !current.thread);*properties[i]=TRUE;
    }
    test_windows[0].iconic=TRUE;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_windows[0].owner=(HWND)(uintptr_t)2;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_windows[0].ancestor=(HWND)(uintptr_t)2;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_windows[0].style=WS_CHILD;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_windows[0].exstyle=WS_EX_TOOLWINDOW;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    wcscpy(test_windows[0].class_name,L"#32770");CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_enum_fail=TRUE;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_info_fail=TRUE;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_class_fail=TRUE;CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_windows[1]=test_windows[0];test_windows[1].window=(HWND)(uintptr_t)2;test_windows[1].ancestor=test_windows[1].window;
    test_window_count=2;CHECK(!db_window_pin_current_with(&test_os_api,&pin));
    test_windows[1].pid++;CHECK(db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    test_gui_info.hwndActive=test_game_window;test_gui_info.hwndFocus=test_game_window;test_gui_info.hwndCaret=test_game_window;
    test_gui_info.flags=GUI_CARETBLINKING;CHECK(db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    HWND *foreign[]={&test_gui_info.hwndActive,&test_gui_info.hwndFocus,&test_gui_info.hwndCaret};
    for(unsigned i=0;i<sizeof(foreign)/sizeof(foreign[0]);++i) {
        *foreign[i]=(HWND)(uintptr_t)2;CHECK(!db_window_pin_current_with(&test_os_api,&pin));*foreign[i]=NULL;
    }
    HWND *blocked[]={&test_gui_info.hwndCapture,&test_gui_info.hwndMenuOwner,&test_gui_info.hwndMoveSize};
    for(unsigned i=0;i<sizeof(blocked)/sizeof(blocked[0]);++i) {
        *blocked[i]=test_game_window;CHECK(!db_window_pin_current_with(&test_os_api,&pin));*blocked[i]=NULL;
    }
    DWORD modes[]={GUI_INMENUMODE,GUI_INMOVESIZE,GUI_POPUPMENUMODE,GUI_SYSTEMMENUMODE,0x80000000u};
    for(unsigned i=0;i<sizeof(modes)/sizeof(modes[0]);++i) {
        test_gui_info.flags=modes[i];CHECK(!db_window_pin_current_with(&test_os_api,&pin));test_gui_info.flags=0;
    }
    /* An owned modal dialog is not a new primary; its activation still refuses. */
    test_windows[1]=test_windows[0];test_windows[1].window=(HWND)(uintptr_t)2;
    test_windows[1].owner=test_game_window;test_windows[1].ancestor=test_windows[1].window;
    wcscpy(test_windows[1].class_name,L"#32770");test_window_count=2;test_gui_info.hwndActive=test_windows[1].window;
    CHECK(!db_window_pin_current_with(&test_os_api,&pin));reset_os_windows();
    /* Final pass must detect loss of readiness during the first GUI snapshot. */
    test_info_mutate=1;CHECK(!db_window_pick_with(&test_os_api,&current) && !current.window && !current.thread);
    CHECK(test_info_calls==1);reset_os_windows();
    CHECK(test_reads==reads && test_foreground!=test_game_window);
}
static uintptr_t node(unsigned i) {return (uintptr_t)test_nodes[i];}
static void putp(void *p,unsigned offset,uintptr_t value) {memcpy((char *)p+offset,&value,8);}
static void test_put_u32(void *p,unsigned offset,uint32_t value) {memcpy((char *)p+offset,&value,4);}
static void object(unsigned i,unsigned rva,uintptr_t parent,const char *name,unsigned count,unsigned context) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);float alpha[2]={1,1};
    putp(test_nodes[i],0,base+rva);putp(test_nodes[i],0xF0,parent);
    putp(test_nodes[i],0xF8,(uintptr_t)test_children[i]);test_put_u32(test_nodes[i],0x104,count);
    putp(test_nodes[i],0xE0,(uintptr_t)test_contexts[context]);
    memcpy(test_nodes[i]+0x110,alpha,8);if(name)strcpy((char *)test_nodes[i]+0x198,name);
}
static void setup_graph(Menu *menu,BOOL present,BOOL shown) {
    ZeroMemory(test_nodes,sizeof(test_nodes));ZeroMemory(test_children,sizeof(test_children));
    ZeroMemory(test_contexts,sizeof(test_contexts));ZeroMemory(test_table,sizeof(test_table));
    ZeroMemory(menu,sizeof(*menu));test_mutation_address=0;test_mutation_hits=0;
    object(0,WIDGET_VTABLE_RVA,0,"_root_",3,0);
    object(1,WIDGET_VTABLE_RVA,node(0),"_tools_dialog_",0,0);
    object(2,WIDGET_VTABLE_RVA,node(0),"_layer_",present?3:1,0);
    object(3,WIDGET_VTABLE_RVA,node(0),"windows_layer",2,0);
    object(4,WIDGET_VTABLE_RVA,0,"_root_",1,1);
    object(5,WIDGET_VTABLE_RVA,node(4),"_tools_dialog_",0,1);
    object(6,WIDGET_VTABLE_RVA,0,"_tooltip_root_",0,0);
    object(7,WIDGET_VTABLE_RVA,0,"_tooltip_root_",0,1);
    test_children[0][0]=node(1);test_children[0][1]=node(2);test_children[0][2]=node(3);
    test_children[4][0]=node(5);test_children[2][0]=node(8);
    test_children[3][0]=node(31);test_children[3][1]=node(32);
    for(unsigned i=0;i<2;++i) {
        putp(test_contexts[i],0xD8,node(i?4:0));putp(test_contexts[i],0xE0,node(i?7:6));
        putp(test_table,i*16u,(uintptr_t)test_contexts[i]);test_table[i*16u+8u]=1;
    }
    object(8,UBER_WIDGET_VTABLE_RVA,node(2),"mainmenu_panel",2,0);
    object(9,WIDGET_VTABLE_RVA,node(8),"main_buttons",6,0);
    object(10,WIDGET_VTABLE_RVA,node(8),"other_buttons",4,0);
    test_children[8][0]=node(9);test_children[8][1]=node(10);
    for(unsigned i=0;i<MENU_COUNT;++i) {
        unsigned button=11+i,label=21+i,group=i<6?9:10;
        object(button,BUTTON_VTABLE_RVA,node(group),button_names[i],1,0);
        object(label,TEXT_VTABLE_RVA,node(button),"label",0,0);
        test_children[group][i<6?i:i-6]=node(button);test_children[button][0]=node(label);
        fixture_pdx(test_nodes[label]+0x3C8,label_texts[i]);
    }
    object(31,WINDOW_VTABLE_RVA,node(3),"jomini_settings_window",0,0);
    object(32,WINDOW_VTABLE_RVA,node(3),"achievements_window",0,0);
    test_put_u32(test_nodes[31],0xD8,0x4018);test_put_u32(test_nodes[32],0xD8,0x24018);
    object(33,UBER_WIDGET_VTABLE_RVA,node(2),"JominiFrontEndCreditsView",1,0);
    object(34,UBER_WIDGET_VTABLE_RVA,node(33),"mainmenu_load",1,0);
    object(35,UBER_WIDGET_VTABLE_RVA,node(34),NULL,1,0);
    object(36,0x630FE00u,node(35),NULL,1,0);
    object(37,TESTER_ROW_VTABLE_RVA,node(36),NULL,1,0);
    object(38,BUTTON_VTABLE_RVA,node(37),NULL,2,0);
    object(39,BUTTON_VTABLE_RVA,node(38),"back_button",0,0);
    object(40,TEXT_VTABLE_RVA,node(38),NULL,0,0);
    object(41,UBER_WIDGET_VTABLE_RVA,node(2),"JominiCreditsWindow",1,0);
    object(45,TEXT_VTABLE_RVA,node(41),"fixture_unread_payload",0,0);
    fixture_pdx(test_nodes[40]+0x3C8,"Wstecz");
    fixture_pdx(test_nodes[45]+0x3C8,"PRIVATE_MUST_NOT_READ");
    for(unsigned i=33;i<38;++i)test_children[i][0]=node(i+1);
    test_children[38][0]=node(39);test_children[38][1]=node(40);test_children[41][0]=node(45);
    if(present){test_children[2][1]=node(33);test_children[2][2]=node(41);}
    test_put_u32(test_nodes[33],0xD8,shown?0x6020u:0x6038u);
    test_put_u32(test_nodes[41],0xD8,shown?0x6000u:0x6018u);
    CHECK(discover_gui_from_roots_at((uintptr_t)test_table,(uintptr_t)GetModuleHandleW(NULL),&menu->found,NULL));
    menu->root_snapshot=TRUE;CHECK(resolve_achievements_window(&menu->found));CHECK(build_menu_from_found(menu));
    CHECK(menu->panel==node(8) && menu->count==MENU_COUNT);
    test_private_reads=0;
}
static void reset_broker(void) {
    ZeroMemory(db_records,sizeof(db_records));ZeroMemory(&db_metadata,sizeof(db_metadata));
    ZeroMemory(&db_expected_request,sizeof(db_expected_request));ZeroMemory(&db_job_surface,sizeof(db_job_surface));
    db_count=db_active=0;db_started=1;db_stopping=0;db_nonce=0x1234567812345678ULL;
    strcpy(db_session,"00112233445566778899aabbccddeeff");db_pid=GetCurrentProcessId();db_creation=123;
    db_worker_thread=GetCurrentThreadId();navigation_paused=pause_generation=stop_requested=0;
    db_waiting_result=FALSE;db_owned_serial=0;db_ack_started=0;db_refresh_requested=0;
    db_interrupted=FALSE;
    activation_phase=ACT_IDLE;activation_result_code=0;activation_disabled=0;
    test_tick=10000;test_window_ready=TRUE;test_modifiers=FALSE;reset_os_windows();
    test_mutation_address=0;test_mutation_stop=NULL;test_mutation_hits=0;
}
static unsigned parse(const char *wire) {
    char text[512],*id=NULL,*session=NULL,*target=NULL;size_t size=strlen(wire);
    CHECK(size<sizeof(text));memcpy(text,wire,size);return db_parse(text,size,&id,&session,&target);
}
static void test_protocol(void) {
    reset_broker();
    CHECK(parse("EUD1\t00112233445566778899AABBCCDDEEFF\t-\tstatus\t-\n")==DB_STATUS);
    const char *bad[]={"","EUD1\ta\t-\tstatus\t-\n",
        "BAD1\t00112233445566778899aabbccddeeff\t-\tstatus\t-\n",
        "EUD1\t00112233445566778899aabbccddeeff\t-\tinvoke\t-\n",
        "EUD1\t00112233445566778899aabbccddeeff\tbad\tstatus\t-\n",
        "EUD1\t00112233445566778899aabbccddeeff\t-\tstatus\t-\textra\n",
        "EUD1\t00112233445566778899aabbccddeeff\t-\tstatus\t-\r\n",
        "EUD1\t00112233445566778899aabbccddeeff\t-\trequest_status\t-\n"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);++i)CHECK(parse(bad[i])==DB_NONE);
    char embedded[]="EUD1\t00112233445566778899aabbccddeeff\t-\tstatus\t-\n";
    char *a,*b,*c;embedded[8]=0;CHECK(db_parse(embedded,sizeof(embedded)-1,&a,&b,&c)==DB_NONE);
    char line[512],out[1024];
    strcpy(line,"EUD1\t11112233445566778899aabbccddeeff\t-\topen_credits\t-\n");
    db_exchange(line,strlen(line),out,FALSE);CHECK(!db_count && !db_active && strstr(out,"\trejected\twrong_session\t"));
    strcpy(line,"EUD1\t11112233445566778899aabbccddeeff\t00112233445566778899aabbccddeeff\trequest_status\t22222222222222222222222222222222\n");
    db_exchange(line,strlen(line),out,FALSE);CHECK(!db_count && strstr(out,"\tnot_found\tunknown_request\t"));
    DbRecord first=db_submit("11111111111111111111111111111111",DB_OPEN);
    CHECK(first.state==DB_QUEUED && db_count==1 && db_active==1);
    DbRecord same=db_submit(first.id,DB_OPEN);CHECK(db_count==1 && same.state==DB_QUEUED);
    DbRecord conflict=db_submit(first.id,DB_BACK);
    CHECK(db_count==1 && conflict.state==DB_REJECTED && conflict.op==DB_BACK && !strcmp(conflict.reason,"request_id_conflict") && db_records[0].op==DB_OPEN);
    DbRecord busy=db_submit("22222222222222222222222222222222",DB_BACK);
    CHECK(busy.state==DB_REJECTED && !strcmp(busy.reason,"busy") && db_count==2);
    for(unsigned i=2;i<DB_RECEIPTS;++i){char id[33];snprintf(id,sizeof(id),"%032x",i);(void)db_submit(id,DB_FOCUS);}
    CHECK(db_count==DB_RECEIPTS);
    DbRecord full=db_submit("ffffffffffffffffffffffffffffffff",DB_OPEN);
    CHECK(full.state==DB_REJECTED && !strcmp(full.reason,"session_exhausted") && db_count==DB_RECEIPTS);
    same=db_submit(first.id,DB_OPEN);CHECK(same.state==DB_QUEUED && db_active==1);
}
static void admit(ActivationRequest *request,const Menu *menu,unsigned op,const DbSurface *surface) {
    reset_broker();DbRecord r=db_submit("11111111111111111111111111111111",op);CHECK(r.state==DB_QUEUED);
    db_records[0].state=DB_VALIDATING;ZeroMemory(request,sizeof(*request));
    request->menu=*menu;request->found=menu->found;request->menu_action=TRUE;
    request->entry_id=op==DB_BACK?16u:8u;request->credits_back=op==DB_BACK;
    request->credits_view=op==DB_BACK?node(33):0;request->tester.ok_button=op==DB_BACK?node(38):node(19);
    wcscpy(request->label,op==DB_BACK?L"Wstecz":L"Twórcy");
    request->diagnostic_serial=1;request->diagnostic_session=db_nonce;
    CHECK(db_prepare_window(request));
    request->sent=test_tick;request->generation=0;request->window=request->diagnostic_window;request->thread=request->diagnostic_thread;
    memcpy(&db_expected_request,request,sizeof(*request));db_job_surface=*surface;
}
static void test_authorization(void) {
    static Menu menu;static ActivationRequest request;DbSurface surface;
    setup_graph(&menu,FALSE,FALSE);CHECK(db_surface_read(&menu,&surface));admit(&request,&menu,DB_OPEN,&surface);
    CHECK(db_ticket_authorized(&request));
    WCHAR probe_labels[MENU_COUNT][64]={{0}};uintptr_t probe_context=0,probe_root=0,probe_special=0;
    CHECK(read_menu(&menu,probe_labels)==CONTEXT_MENU);
    CHECK(menu_native_surface(&menu,&probe_context,&probe_root,&probe_special));
    CHECK(db_menu_current(&menu));CHECK(diagnostic_surface_current(&request));
    CHECK(db_actor_authorized(&request));CHECK(db_post_authorized(&request));
    unsigned reads_before_trace=test_reads;
    db_trace_foreground(0,1u,request.window);db_trace_foreground(2,1u,request.window);
    CHECK(!db_records[0].observed_phases && !db_records[0].foreground_phases);
    db_trace_foreground(1,1u,request.window);db_trace_foreground(1,2u,request.window);db_trace_foreground(1,4u,request.window);
    CHECK(db_records[0].observed_phases==7u && !db_records[0].foreground_phases && test_reads==reads_before_trace);
    CHECK(db_ticket_authorized(&request) && db_records[0].state==DB_VALIDATING);
    /* Positive observer control uses the foreign foreground handle, not a focus change. */
    db_trace_foreground(1,2u,test_foreground);db_trace_foreground(1,2u,request.window);
    CHECK(db_records[0].observed_phases==7u && db_records[0].foreground_phases==2u && test_reads==reads_before_trace);
    CHECK(db_ticket_authorized(&request) && test_foreground!=request.window);
    CHECK(activation_freshness_reason(&request)==0);
    CHECK(test_foreground!=request.window && !own_window_foreground() && activation_request_window_ready(&request));
    static ActivationRequest physical;physical=request;physical.diagnostic_serial=0;physical.diagnostic_session=0;
    CHECK(!activation_request_window_ready(&physical) && activation_freshness_reason(&physical)==1);
    CHECK(!post_activation(NULL,&physical,test_tick) && !activation_hook && activation_phase==ACT_IDLE);
    HWND pinned=request.diagnostic_window;DWORD pinned_thread=request.diagnostic_thread;
    request.diagnostic_window=(HWND)(uintptr_t)2;CHECK(!db_ticket_authorized(&request));request.diagnostic_window=pinned;
    ++request.diagnostic_thread;CHECK(!db_ticket_authorized(&request));request.diagnostic_thread=pinned_thread;
    request.window=(HWND)(uintptr_t)2;CHECK(!db_ticket_authorized(&request) && !activation_request_window_ready(&request));request.window=pinned;
    ++request.thread;CHECK(!db_ticket_authorized(&request) && !activation_request_window_ready(&request));request.thread=pinned_thread;
    request.window=NULL;CHECK(!activation_request_window_ready(&request));request.window=pinned;
    request.thread=0;CHECK(!activation_request_window_ready(&request));request.thread=pinned_thread;
    test_windows[0].enabled=FALSE;CHECK(!db_actor_authorized(&request) && activation_freshness_reason(&request)==1);test_windows[0].enabled=TRUE;
    test_windows[0].thread++;CHECK(!db_actor_authorized(&request));test_windows[0].thread=pinned_thread;
    CHECK(db_actor_authorized(&request));
    request.diagnostic_serial=2;CHECK(!db_ticket_authorized(&request));request.diagnostic_serial=1;
    ++request.diagnostic_session;CHECK(!db_ticket_authorized(&request));request.diagnostic_session=db_nonce;
    request.label[0]=L'X';CHECK(!db_ticket_authorized(&request));request.label[0]=L'T';
    unsigned original=request.entry_id;request.entry_id=1;CHECK(!db_ticket_authorized(&request));request.entry_id=original;
    BOOL *forbidden[]={&request.confirmed,&request.dlc_mods_action,&request.dlc_warning_action,&request.achievements_action,
        &request.create_action,&request.login_action,&request.profile_action,&request.settings_action,&request.load_game_action,
        &request.new_game_action,&request.recommended_action,&request.map_action,&request.map_read_action,&request.map_overview_read,
        &request.map_content_category_action,&request.map_select_action,&request.map_list_close_action,&request.map_panel_action,
        &request.map_start_action,&request.map_rules_action,&request.map_rules_control,&request.settings_input_action,&request.legal_action,&request.am_action};
    for(unsigned i=0;i<sizeof(forbidden)/sizeof(forbidden[0]);++i) {
        *forbidden[i]=TRUE;memcpy(&db_expected_request,&request,sizeof(request));CHECK(!db_ticket_authorized(&request));*forbidden[i]=FALSE;
    }
    memcpy(&db_expected_request,&request,sizeof(request));test_tick+=2000;CHECK(!db_ticket_authorized(&request));test_tick-=2000;
    navigation_paused=1;CHECK(!db_ticket_authorized(&request));navigation_paused=0;
    pause_generation=1;CHECK(!db_ticket_authorized(&request));pause_generation=0;
    db_stopping=1;CHECK(!db_ticket_authorized(&request));db_stopping=0;
    stop_requested=1;CHECK(!db_ticket_authorized(&request));stop_requested=0;
    db_started=0;CHECK(!db_ticket_authorized(&request));db_started=1;
    db_records[0].state=DB_DISPATCHED;CHECK(!db_ticket_authorized(&request));db_records[0].state=DB_VALIDATING;
    test_modifiers=TRUE;CHECK(activation_freshness_reason(&request)==2);test_modifiers=FALSE;
    test_window_ready=FALSE;CHECK(activation_freshness_reason(&request)==0);
    CHECK(activation_freshness_reason(&physical)==1);test_window_ready=TRUE;
    test_tick+=500;CHECK(activation_freshness_reason(&request)==8);
    /* Only this separate physical control case models a foreground game. */
    HWND foreign_foreground=test_foreground;test_foreground=physical.window;
    CHECK(activation_freshness_reason(&physical)==5);test_foreground=foreign_foreground;test_tick-=500;
    CHECK(!test_private_reads);
}
static BOOL all_zero(const void *p,size_t n) {const unsigned char *b=p;for(size_t i=0;i<n;++i)if(b[i])return FALSE;return TRUE;}
static void test_name_roles(void) {
    unsigned role=99;unsigned char object_bytes[0x240]={0};
    strcpy((char *)object_bytes+0x198,"debug");
    CHECK(db_name_role((uintptr_t)object_bytes,"_layer_",NULL,&role) && role==0);
    memset(object_bytes+0x198,0,64);putp(object_bytes,0x198,0x4141414141ULL);
    CHECK(!db_name_role((uintptr_t)object_bytes,"_layer_",NULL,&role));
    static char indirect[64]="JominiCreditsWindow";
    putp(object_bytes,0x198,(uintptr_t)indirect);
    CHECK(db_name_role((uintptr_t)object_bytes,"JominiFrontEndCreditsView","JominiCreditsWindow",&role) && role==2);
}
static void test_surfaces(void) {
    static Menu menu;static ActivationRequest request;DbSurface surface;CreditsTarget back;
    setup_graph(&menu,FALSE,FALSE);CHECK(db_surface_read(&menu,&surface) && surface.view.state==0 && surface.document.state==0 && !surface.document.address);
    CHECK(db_menu_current(&menu));
    putp(test_contexts[0],0x118,node(45));CHECK(!db_menu_current(&menu) && !test_private_reads && !db_public_scope);
    putp(test_contexts[0],0x118,0);
    admit(&request,&menu,DB_OPEN,&surface);CHECK(diagnostic_surface_current(&request));
    setup_graph(&menu,TRUE,FALSE);CHECK(db_surface_read(&menu,&surface) && surface.view.state==1 && surface.document.state==1);
    admit(&request,&menu,DB_OPEN,&surface);CHECK(diagnostic_surface_current(&request));
    test_put_u32(test_nodes[33],0xD8,0x6020);CHECK(!diagnostic_surface_current(&request));
    CHECK(db_surface_read(&menu,&surface) && surface.view.state==2 && surface.document.state==1);
    CHECK(!db_credits_current(&menu,&surface,&back));
    setup_graph(&menu,TRUE,TRUE);CHECK(db_surface_read(&menu,&surface));CHECK(db_credits_current(&menu,&surface,&back));
    putp(test_contexts[0],0x118,node(39));CHECK(db_credits_current(&menu,&surface,&back) && !db_public_scope);
    putp(test_contexts[0],0x118,node(45));CHECK(!db_credits_current(&menu,&surface,&back) && !test_private_reads && !db_public_scope);
    putp(test_contexts[0],0x118,0);
    test_put_u32(test_contexts[0],0x2CC,1);CHECK(!db_credits_current(&menu,&surface,&back) && !test_private_reads && !db_public_scope);
    test_put_u32(test_contexts[0],0x2CC,0);
    admit(&request,&menu,DB_BACK,&surface);CHECK(diagnostic_surface_current(&request));
    test_put_u32(test_nodes[41],0xD8,0x6018);CHECK(!diagnostic_surface_current(&request));test_put_u32(test_nodes[41],0xD8,0x6000);
    putp(test_nodes[41],0xE0,(uintptr_t)test_contexts[1]);memset(&surface,0xA5,sizeof(surface));
    CHECK(!db_surface_read(&menu,&surface) && all_zero(&surface,sizeof(surface)));putp(test_nodes[41],0xE0,(uintptr_t)test_contexts[0]);
    putp(test_nodes[41],0xF0,node(4));CHECK(!db_surface_read(&menu,&surface));putp(test_nodes[41],0xF0,node(2));
    object(42,UBER_WIDGET_VTABLE_RVA,node(2),"JominiCreditsWindow",0,0);
    test_children[2][3]=node(42);test_put_u32(test_nodes[2],0x104,4);CHECK(!db_surface_read(&menu,&surface));test_put_u32(test_nodes[2],0x104,3);
    test_mutation_address=node(41)+0xD8;test_mutation_after=3;test_mutation_value=0x6018;test_mutation_hits=0;
    memset(&surface,0xA5,sizeof(surface));CHECK(!db_surface_read(&menu,&surface) && all_zero(&surface,sizeof(surface)));
    CHECK(test_mutation_hits>=test_mutation_after);test_mutation_address=0;
    test_put_u32(test_nodes[41],0xD8,0x6000);test_put_u32(test_nodes[1],0x104,1);test_children[1][0]=node(45);
    CHECK(!db_surface_read(&menu,&surface));test_put_u32(test_nodes[1],0x104,0);
    CHECK(!test_private_reads);
}
static void test_worker_and_ack(void) {
    static Menu menu;static ActivationRequest request;DbSurface before,opened;
    setup_graph(&menu,FALSE,FALSE);reset_broker();int result=ACT_OK;
    unsigned reads=test_reads;
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && result==ACT_OK && test_reads==reads);
    db_started=0;db_refresh_requested=1;
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && test_reads==reads);reset_broker();
    (void)db_submit("11111111111111111111111111111111",DB_OPEN);test_tick+=2000;result=0;reads=test_reads;
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && !db_active && db_records[0].state==DB_REJECTED &&
        !strcmp(db_records[0].reason,"expired") && test_reads==reads);
    reset_broker();(void)db_submit("11111111111111111111111111111111",DB_OPEN);navigation_paused=1;reads=test_reads;
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && !db_active &&
        !strcmp(db_records[0].reason,"paused_or_generation_changed") && test_reads==reads);
    reset_broker();(void)db_submit("11111111111111111111111111111111",DB_OPEN);result=ACT_OK;reads=test_reads;
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && result==ACT_OK && !db_active &&
        !strcmp(db_records[0].reason,"busy") && test_reads==reads);
    CHECK(db_surface_read(&menu,&before));admit(&request,&menu,DB_OPEN,&before);
    db_waiting_result=TRUE;db_owned_serial=1;ZeroMemory(&activation_request,sizeof(activation_request));
    activation_phase=ACT_DONE;activation_result_code=ACT_OK;result=poll_ok_activation();
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && result==ACT_OK && !db_active &&
        !strcmp(db_records[0].reason,"result_owner_mismatch"));
    admit(&request,&menu,DB_OPEN,&before);db_waiting_result=TRUE;db_owned_serial=1;
    memcpy(&activation_request,&request,sizeof(request));activation_phase=ACT_DONE;activation_result_code=ACT_EXPIRED;
    result=poll_ok_activation();CHECK(result==ACT_EXPIRED);
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && !result && !db_active && db_records[0].state==DB_REJECTED);
    CHECK(poll_ok_activation()==0);
    /* A dispatched event alone is pending: both real parts must change. */
    admit(&request,&menu,DB_OPEN,&before);db_waiting_result=TRUE;db_owned_serial=1;
    memcpy(&activation_request,&request,sizeof(request));activation_phase=ACT_DONE;activation_result_code=ACT_MENU_DISPATCHED;
    result=poll_ok_activation();CHECK(db_worker_tick(NULL,&menu,FALSE,&result) && !result && db_active==1 && db_records[0].state==DB_DISPATCHED);
    CHECK(!db_ack_current(&menu,DB_OPEN));
    test_children[2][1]=node(33);test_children[2][2]=node(41);test_put_u32(test_nodes[2],0x104,3);
    test_put_u32(test_nodes[33],0xD8,0x6020);CHECK(!db_ack_current(&menu,DB_OPEN));
    test_put_u32(test_nodes[41],0xD8,0x6000);CHECK(db_ack_current(&menu,DB_OPEN));
    result=0;CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && db_records[0].state==DB_ACKED && !db_active);
    CHECK(db_records[0].observed_phases==4u && !db_records[0].foreground_phases);
    CHECK(db_surface_read(&menu,&opened));admit(&request,&menu,DB_BACK,&opened);
    CHECK(!db_ack_current(&menu,DB_BACK));test_put_u32(test_nodes[33],0xD8,0x6038);CHECK(!db_ack_current(&menu,DB_BACK));
    test_put_u32(test_nodes[41],0xD8,0x6018);CHECK(db_ack_current(&menu,DB_BACK));
    /* Hidden replacement is not proof that the original document closed. */
    object(42,UBER_WIDGET_VTABLE_RVA,node(2),"JominiCreditsWindow",0,0);test_put_u32(test_nodes[42],0xD8,0x6018);
    test_children[2][2]=node(42);CHECK(!db_ack_current(&menu,DB_BACK));test_children[2][2]=node(41);
    db_records[0].state=DB_DISPATCHED;db_ack_started=test_tick-3000;result=0;
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && !db_active && db_records[0].state==DB_TIMEOUT &&
        !strcmp(db_records[0].reason,"gui_ack_timeout") && activation_disabled);
    /* Background is allowed; the original view and document are both hidden. */
    admit(&request,&menu,DB_BACK,&opened);db_records[0].state=DB_DISPATCHED;db_ack_started=test_tick;
    CHECK(test_foreground!=request.window && !own_window_foreground());
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && db_records[0].state==DB_ACKED && !db_active);
    /* Pause, generation or HWND identity changes still cancel background ACK. */
    for(unsigned condition=0;condition<3u;++condition) {
        admit(&request,&menu,DB_BACK,&opened);db_records[0].state=DB_DISPATCHED;db_ack_started=test_tick;
        if(condition==0)navigation_paused=1;
        else if(condition==1)pause_generation=1;
        else ++test_windows[0].thread;
        CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && db_records[0].state==DB_TIMEOUT &&
            !strcmp(db_records[0].reason,"ack_interrupted") && !db_active && activation_disabled);
    }
    /* Stop arrives during a real GUI metadata read, after the first ACK gate. */
    for(unsigned condition=0;condition<2u;++condition) {
        admit(&request,&menu,DB_BACK,&opened);db_records[0].state=DB_DISPATCHED;db_ack_started=test_tick;
        test_mutation_address=node(41)+0xD8;test_mutation_after=1;test_mutation_hits=0;
        test_mutation_stop=condition?&db_stopping:&stop_requested;
        CHECK(db_worker_tick(NULL,&menu,FALSE,&result) && test_mutation_hits>=1u && *test_mutation_stop==1 &&
            db_records[0].state==DB_DISPATCHED && !db_records[0].observed_phases);
        test_mutation_address=0;test_mutation_stop=NULL;
        CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && db_records[0].state==DB_TIMEOUT &&
            !strcmp(db_records[0].reason,"ack_interrupted") && !db_active);
    }
    /* A still-running actor owns the slot even after interruption. No replay. */
    admit(&request,&menu,DB_BACK,&opened);db_waiting_result=TRUE;db_owned_serial=1;
    memcpy(&activation_request,&request,sizeof(request));activation_phase=ACT_EXECUTING;
    test_tick+=2500;result=0;reads=test_reads;
    CHECK(db_worker_tick(NULL,&menu,FALSE,&result) && db_waiting_result && db_active==1 &&
        db_records[0].state==DB_TIMEOUT && test_reads==reads);
    activation_phase=ACT_DONE;activation_result_code=ACT_MENU_DISPATCHED;result=poll_ok_activation();
    CHECK(!db_worker_tick(NULL,&menu,FALSE,&result) && !result && !db_active && activation_disabled);
    CHECK(!test_private_reads);
}
static BOOL client_io(HANDLE pipe,void *buffer,DWORD length,BOOL writing,DWORD *transferred) {
    OVERLAPPED overlap={0};overlap.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);if(!overlap.hEvent)return FALSE;
    BOOL okay=writing?WriteFile(pipe,buffer,length,transferred,&overlap):ReadFile(pipe,buffer,length,transferred,&overlap);
    if(!okay && GetLastError()==ERROR_IO_PENDING) {
        DWORD wait=WaitForSingleObject(overlap.hEvent,2500);
        if(wait==WAIT_OBJECT_0)okay=GetOverlappedResult(pipe,&overlap,transferred,FALSE);
        else {CancelIoEx(pipe,&overlap);GetOverlappedResult(pipe,&overlap,transferred,TRUE);okay=FALSE;}
    }
    CloseHandle(overlap.hEvent);return okay;
}
static void test_same_user_transport(void) {
    reset_broker();db_started=0;unsigned reads=test_reads;
    CHECK(db_start());CHECK(db_started && db_pipe_thread_handle && db_pipe!=INVALID_HANDLE_VALUE);
    WCHAR name[128];CHECK(swprintf(name,128,L"\\\\.\\pipe\\EU5Access.Diagnostic.v1.%lu",(unsigned long)GetCurrentProcessId())>0);
    CHECK(WaitNamedPipeW(name,2500));
    HANDLE client=CreateFileW(name,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,
        FILE_FLAG_OVERLAPPED|SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION,NULL);
    CHECK(client!=INVALID_HANDLE_VALUE);ULONG server=0;
    CHECK(GetNamedPipeServerProcessId(client,&server) && server==GetCurrentProcessId());
    char request[]="EUD1\t11111111111111111111111111111111\t-\tstatus\t-\n",response[1024]={0};DWORD count=0;
    CHECK(client_io(client,request,(DWORD)strlen(request),TRUE,&count) && count==strlen(request));
    CHECK(client_io(client,response,sizeof(response)-1,FALSE,&count) && count>0 && count<sizeof(response));
    response[count]=0;
    CHECK(strstr(response,"EUD1\t11111111111111111111111111111111\t")==response &&
        strstr(response,"\tsnapshot\tstale\tstatus\t") && response[count-1]=='\n');
    CloseHandle(client);db_stop();
    CHECK(!db_started && !db_pipe_thread_handle && db_pipe==INVALID_HANDLE_VALUE);
    CHECK(test_reads==reads && !test_private_reads);
}
int main(void) {
    test_game_window=CreateWindowExW(0,L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,NULL,GetModuleHandleW(NULL),NULL);
    CHECK(test_game_window!=NULL);
    test_background_window();test_protocol();test_authorization();test_name_roles();test_surfaces();test_worker_and_ack();test_same_user_transport();
    CHECK(DestroyWindow(test_game_window));
    printf("PASS diagnostic_bridge checks=%u private_payload_reads=%u game_calls=0 hooks=0 input=0 NVDA=0\n",checks,test_private_reads);
    return 0;
}