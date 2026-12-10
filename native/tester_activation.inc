/* The first action is limited to the measured Polish hardware tester OK.
 * RVA evidence: docs/stan-ok-i-warstwy-ghidra-20261001.md.
 * No native keyboard input or mouse click is generated. The engine's picker
 * is only a final occlusion check at the centre of its own measured rectangle.
 */
enum { ACT_IDLE, ACT_QUEUED, ACT_EXECUTING, ACT_DONE };
enum { ACT_OK=1, ACT_STATE_REJECTED, ACT_OCCLUDED, ACT_EXPIRED, ACT_CALL_FAILED, ACT_FAULT,
       ACT_MENU_DISPATCHED, ACT_CONFIRM_REQUIRED, ACT_DISABLED, ACT_CA_EDITED, ACT_CA_CANCELLED, ACT_MAP_READ,
       ACT_MAP_SELECTED, ACT_MAP_SELECTION_UNCONFIRMED, ACT_MAP_OVERVIEW_READ, ACT_MAP_CONTENT_CATEGORY };
typedef struct OkBinding { uintptr_t model, callback, context, base_root, special_root; } OkBinding;
typedef struct ActivationRequest {
    Found found;
    Tester tester;
    Menu menu;
    MenuAccount account;
    unsigned entry_id;
    BOOL menu_action, confirmed;
    BOOL dlc_mods_action,dlc_mods_open;
    uintptr_t dlc_mods_main,dlc_mods_model,dlc_mods_window;
    unsigned dlc_mods_kind;
    uintptr_t dlc_mods_header,dlc_mods_playset;
    int32_t dlc_mods_id;
    BOOL dlc_mods_expanded;
    uintptr_t dlc_mods_target,dlc_mods_anchor,dlc_mods_text;
    BOOL dlc_mods_before;
    unsigned char dlc_mods_apply_digest[32];
    DWORD dlc_mods_apply_armed;
    BOOL dlc_warning_action;
    uintptr_t dlc_warning_window,dlc_warning_model;
    unsigned dlc_warning_origin,dlc_warning_kind;
    DWORD dlc_warning_armed;
    unsigned char dlc_warning_digest[32];
    BOOL credits_back;
    uintptr_t credits_view;
    BOOL achievements_action;
    uintptr_t achievements_window,achievements_model;
    unsigned achievements_kind;
    BOOL create_action;
    BOOL login_action;
    uintptr_t login_window,login_model;
    unsigned login_kind;
    unsigned char login_digest[32];
    BOOL profile_action;
    uintptr_t profile_window,profile_model;
    unsigned profile_kind;
    unsigned char profile_digest[32];
    BOOL settings_action;
    BOOL load_game_action;
    uintptr_t load_view,load_model,load_list,load_inner;
    BOOL new_game_action;
    uintptr_t new_game_window,new_game_panel,new_game_model,new_game_setting;
    unsigned new_game_kind;
    unsigned char new_game_skip;
    BOOL recommended_action;
    uintptr_t recommended_view,recommended_model,recommended_database,recommended_setting,recommended_selected,recommended_scenario;
    unsigned recommended_kind,recommended_index;
    unsigned char recommended_skip;
    BOOL map_action;
    BOOL map_read_action;
    BOOL map_overview_read;
    BOOL map_content_category_action;
    ULONG_PTR map_content_intent;
    DWORD map_content_key_tick;
    BOOL map_select_action;
    BOOL map_list_close_action;
    BOOL map_panel_action;
    BOOL map_start_action;
    BOOL map_rules_action;
    BOOL map_rules_control;
    ULONG_PTR map_read_serial;
    unsigned map_read_mode;
    unsigned map_kind;
    BOOL map_list_visible;
    uintptr_t map_owner,map_model,map_handler,map_layer,map_root,map_context,map_back,map_tab,map_list,map_game_lobby;
    uintptr_t settings_window,settings_model,settings_pages,settings_records,settings_page;
    uintptr_t settings_entry,settings_setting,settings_control;
    uint64_t settings_before;
    WCHAR settings_before_text[512]; /* Private settings payload: never logged. */
    uintptr_t settings_target_page;
    unsigned settings_area,settings_index,settings_kind;
    int settings_input;
    BOOL settings_input_action;
    uintptr_t settings_input_popup,settings_input_action_model;
    unsigned settings_input_operation,settings_input_slot;
    unsigned char settings_input_present,settings_input_payload[36];
    int32_t settings_input_type;
    unsigned char settings_input_digest[32];
    BOOL legal_action;
    uintptr_t legal_window,legal_model;
    BOOL am_action;
    uintptr_t am_window,am_model;
    uintptr_t create_window,create_model;
    unsigned create_kind;
    unsigned char create_digest[32];
    WCHAR label[64];
    unsigned diagnostic_serial;
    uint64_t diagnostic_session;
    HWND diagnostic_window;
    DWORD diagnostic_thread;
    HWND window;
    DWORD thread, sent;
    LONG generation;
    ULONG_PTR token;
} ActivationRequest;
#include "diagnostic_bridge_authorization.inc"
static BOOL post_activation(HMODULE,const ActivationRequest *,DWORD);
static BOOL ok_activation_pending(void);
static BOOL mco_read_only_request(const ActivationRequest *);
static BOOL mcc_post_authorized(const ActivationRequest *,DWORD,HWND,DWORD);
static BOOL mcc_callback_authorized(const ActivationRequest *);
static BOOL mcc_validation_enter(const ActivationRequest *);
static BOOL mcc_validation_authorized(const ActivationRequest *);
static void mcc_validation_finish(const ActivationRequest *);
static void mcc_completion_log(const ActivationRequest *,int);
#ifdef EU5ACCESS_ACTIVATION_SELFTEST
static int activation_fixture_call(const ActivationRequest *,OkBinding *);
static BOOL activation_fixture_window_ready(HWND,DWORD);
static BOOL activation_fixture_modifiers(void);
#endif
static SRWLOCK activation_lock=SRWLOCK_INIT;
static ActivationRequest activation_request;
static LONG activation_phase, activation_result_code, activation_disabled;
/* One owned read wake, resident with the pinned DLL until process exit.
 * Removing a hook does not prove its last callback has already returned. */
static HANDLE activation_read_completed;
static HHOOK activation_hook;
static HWND activation_window;
static DWORD activation_thread;
static UINT activation_message;
static ULONG_PTR activation_token;
static volatile LONG activation_log_lines;

static BOOL activation_modifiers(void) {
#ifdef EU5ACCESS_ACTIVATION_SELFTEST
    return activation_fixture_modifiers();
#else
    return ((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_SHIFT)|GetAsyncKeyState(VK_MENU)|
        GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN)|GetAsyncKeyState(VK_INSERT)|
        GetAsyncKeyState(VK_CAPITAL))&0x8000)!=0;
#endif
}
static BOOL activation_window_ready(HWND window,DWORD thread) {
#ifdef EU5ACCESS_ACTIVATION_SELFTEST
    return activation_fixture_window_ready(window,thread);
#else
    DWORD pid=0;
    GUITHREADINFO info;
    ZeroMemory(&info,sizeof(info)); info.cbSize=sizeof(info);
    return window && thread && GetForegroundWindow()==window && own_window_foreground() &&
        GetWindowThreadProcessId(window,&pid)==thread && pid==GetCurrentProcessId() &&
        !GetWindow(window,GW_OWNER) && GetGUIThreadInfo(thread,&info) &&
        info.hwndActive==window && info.hwndFocus==window && !info.hwndCapture &&
        !info.hwndMenuOwner && !info.hwndMoveSize &&
        !(info.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|GUI_POPUPMENUMODE|GUI_SYSTEMMENUMODE));
#endif
}
/* Only a resident named diagnostic intent may use its pinned background HWND.
 * The physical/MCC predicate above remains unchanged. */
static BOOL activation_request_window_ready(const ActivationRequest *request) {
    if(!request)return FALSE;
    if(!db_diagnostic_request(request))return activation_window_ready(request->window,request->thread);
    return request->window && request->thread && request->window==request->diagnostic_window &&
        request->thread==request->diagnostic_thread && db_ticket_authorized(request) &&
        db_window_current(request) && db_ticket_authorized(request);
}
/* Generic actions retain500ms through dispatch. Only a resident MCC request
 * already dequeued within500ms uses its original physical3s deadline during
 * the full validation; neither deadline is renewed by proof or logging. */
static unsigned activation_freshness_reason(const ActivationRequest *request) {
    if(!activation_request_window_ready(request)) return 1;
    if(activation_modifiers()) return 2;
    if(InterlockedCompareExchange(&navigation_paused,0,0)) return 3;
    if(InterlockedCompareExchange(&pause_generation,0,0)!=request->generation) return 4;
    if(db_diagnostic_request(request) && (!db_actor_authorized(request) || GetTickCount()-request->sent>=500u))return 8;
    if(request->map_content_category_action)
        return mcc_validation_authorized(request)?0u:7u;
    if(GetTickCount()-request->sent>=500) return 5;
    return 0;
}
static void activation_log(const WCHAR *reason,const ActivationRequest *request,
                           const OkBinding *binding,int result) {
    WCHAR directory[MAX_PATH],path[MAX_PATH],line[768]; SYSTEMTIME utc;
    DWORD size,written; HANDLE file; int length;
    if(InterlockedIncrement(&activation_log_lines)>192) return;
    size=GetEnvironmentVariableW(L"LOCALAPPDATA",directory,MAX_PATH);
    if(!size || size>MAX_PATH-64) return;
    wcscat(directory,L"\\EU5Access");
    CreateDirectoryW(directory,NULL);
    if(swprintf(path,MAX_PATH,L"%ls\\activation-%lu.txt",directory,(unsigned long)GetCurrentProcessId())<=0) return;
    GetSystemTime(&utc);
    length=swprintf(line,768,L"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ %ls token=%llu thread=%lu expected_thread=%lu window=%llx button=%llx model=%llx callback=%llx result=%d menu=%d id=%u age_ms=%lu\r\n",
        utc.wYear,utc.wMonth,utc.wDay,utc.wHour,utc.wMinute,utc.wSecond,utc.wMilliseconds,reason,
        request?(unsigned long long)request->token:0ULL,(unsigned long)GetCurrentThreadId(),
        request?(unsigned long)request->thread:0UL,request?(unsigned long long)(uintptr_t)request->window:0ULL,
        request?(unsigned long long)request->tester.ok_button:0ULL,
        binding?(unsigned long long)binding->model:0ULL,binding?(unsigned long long)binding->callback:0ULL,result,
        request?request->menu_action:0,request?request->entry_id:0,
        request?(unsigned long)(GetTickCount()-request->sent):0UL);
    if(length<=0 || length>=768) return;
    file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE) return;
    if(GetLastError()!=ERROR_ALREADY_EXISTS) { const WCHAR bom=0xFEFF; WriteFile(file,&bom,2,&written,NULL); }
    WriteFile(file,line,(DWORD)length*sizeof(WCHAR),&written,NULL); CloseHandle(file);
}
static BOOL tester_model_binding(uintptr_t base,const Tester *tester,OkBinding *out) {
    uintptr_t row,table,again,property=0,list,records,widget,vt,function,owner,nested;
    uint32_t mask,count,type,registered;
    unsigned char overflow,tag,label[16],repeat[16];
    if(!read_exact(tester->ok_button+0xF0u,&row,8) || !linked_child(row,tester->ok_button) ||
       !read_exact(row+0x1B0u,&table,8) || !table ||
       !read_exact(row+0x1BCu,&mask,4) || mask>63 || ((mask+1u)&mask) ||
       !read_exact(row+0x1C0u,&overflow,1) || overflow>16) return FALSE;
    for(unsigned i=0;i<mask+1u+overflow;++i) {
        unsigned char entry[48]; uintptr_t key;
        if(!read_exact(table+48u*i,entry,48)) return FALSE;
        if(!entry[4]) continue;
        memcpy(&key,entry+8,8);
        if((key&~(uintptr_t)1u)!=base+0x75ED470u) continue;
        if(property) return FALSE;
        property=table+48u*i+16u;
        if(key&1u) memcpy(&property,entry+16,8);
    }
    if(!property || !read_exact(row+0x1B0u,&again,8) || again!=table ||
       !read_exact(property,&list,8) || !read_exact(list+0x90u,&records,8) ||
       !read_exact(list+0x9Cu,&count,4) || count!=1 ||
       !read_exact(records,&widget,8) || widget!=tester->ok_button ||
       !read_exact(records+8u,&out->model,8) ||
       !read_exact(records+0x38u,&tag,1) || tag!=1 ||
       !read_exact(records+0x40u,&type,4) ||
       !read_exact(base+0x844E208u,&registered,4) || registered!=1558 || type!=registered ||
       !read_exact(out->model,label,16) || !read_exact(out->model,repeat,16) || memcmp(label,repeat,16) ||
       label[0]!='O' || label[1]!='K' || label[2] || label[15]!=2 ||
       !read_exact(out->model+0x48u,&out->callback,8) ||
       !read_exact(out->callback,&vt,8) || vt!=base+0x6563800u ||
       !read_exact(vt+0x10u,&function,8) || function!=base+0x311AB70u ||
       !read_exact(out->callback+8u,&owner,8) || owner!=tester->window ||
       !read_exact(out->callback+0x48u,&nested,8) || nested) return FALSE;
    return TRUE;
}
static BOOL ok_filter_measured(uint32_t flags,const unsigned char state[3],const int32_t counts[20]) {
    if((flags&0xFFFFFu)!=0x4000u || state[0] || state[1] || state[2]!=1) return FALSE;
    for(unsigned i=0;i<20;++i) if(counts[i]!=(i==1?1:0)) return FALSE;
    return TRUE;
}
static BOOL ok_native_state(uintptr_t base,const Found *found,const Tester *saved,OkBinding *out) {
    static const unsigned expected_vt[7]={BUTTON_VTABLE_RVA,TESTER_ROW_VTABLE_RVA,0x630FE00u,0x630FE00u,WINDOW_VTABLE_RVA,WIDGET_VTABLE_RVA,WIDGET_VTABLE_RVA};
    static const uint32_t expected_flags[7]={0x4000,0x4020,0x4020,0x4020,0x24900,0x4120,0x4120};
    static const unsigned count_offsets[20]={0x2DC,0x31C,0x33C,0x2FC,0x47C,0x49C,0x4BC,0x4DC,0x3DC,0x3FC,0x41C,0x43C,0x5BC,0x5DC,0x5FC,0x61C,0x51C,0x53C,0x55C,0x57C};
    Tester current; uintptr_t at=saved->ok_button,parent=0,vt,context;
    unsigned char state[3]; int32_t counts[20]; uint32_t flags,count;
    uintptr_t array,pointer,children[256];
    ZeroMemory(out,sizeof(*out));
    if(wcscmp(saved->title_text,L"Tester sprzętu") || wcscmp(saved->button_text,L"OK") ||
       !gui_roots_match_found(found) || !tester_context(found,saved,&current) ||
       !tester_model_binding(base,&current,out)) return FALSE;
    for(unsigned i=0;i<7;++i) {
        float alpha[2];
        if(!at || !read_exact(at,&vt,8) || vt!=base+expected_vt[i] ||
           !read_exact(at+0xD8u,&flags,4) || (flags&0xFFFFFu)!=expected_flags[i] ||
           !read_exact(at+0x110u,alpha,8) || alpha[0]!=1.0f || alpha[1]!=1.0f ||
           !read_exact(at+0xE0u,&context,8) ||
           !read_exact(at+0xF0u,&parent,8)) return FALSE;
        if(!i) out->context=context;
        if(context!=out->context || !context || (i==4 && at!=current.window) ||
           (i==5 && at!=current.root) || (i<6 && (!parent || !linked_child(parent,at))) ||
           (i==6 && parent)) return FALSE;
        if(i==6) out->base_root=at;
        at=parent;
    }
    if(!read_exact(current.ok_button+0x8E8u,&state[0],1) ||
       !read_exact(current.ok_button+0x8ECu,&state[1],1) ||
       !read_exact(current.ok_button+0x8F8u,&state[2],1)) return FALSE;
    for(unsigned i=0;i<20;++i)
        if(!read_exact(current.ok_button+count_offsets[i],&counts[i],4)) return FALSE;
    if(!ok_filter_measured(expected_flags[0],state,counts)) return FALSE;
    /* The measured single window is the only priority surface. Any modal,
     * extra priority layer, focus transfer, capture or dragging fails closed. */
    for(unsigned i=0;i<4;++i) {
        const unsigned zero_counts[4]={0x2CC,0x314,0x2E4,0x1CC};
        if(!read_exact(out->context+zero_counts[i],&count,4) || count) return FALSE;
    }
    for(unsigned i=0;i<5;++i) {
        const unsigned zero_pointers[5]={0x118,0x120,0x130,0x148,0x150};
        if(!read_exact(out->context+zero_pointers[i],&pointer,8) || pointer) return FALSE;
    }
    if(!read_exact(out->context+0xD8u,&pointer,8) || pointer!=out->base_root ||
       !read_exact(out->context+0x2F0u,&array,8) ||
       !read_exact(out->context+0x2FCu,&count,4) || count!=1 ||
       !read_exact(array,&pointer,8) || pointer!=current.window ||
       !read_exact(out->context+0xE0u,&out->special_root,8) ||
       !object_name_is(out->special_root,"_tooltip_root_") ||
       !read_exact(out->special_root,&vt,8) || vt!=base+WIDGET_VTABLE_RVA ||
       !read_exact(out->special_root+0xF0u,&parent,8) || parent ||
       !read_exact(out->special_root+0xE0u,&context,8) || context!=out->context ||
       !read_exact(out->special_root+0xD0u,&pointer,8) || pointer ||
       !read_exact(out->special_root+0xD8u,&flags,4) || (flags&0xFFFFFu)!=0x4120 ||
       !gui_tree_children(out->special_root,children,&count) || count!=1 ||
       !read_exact(children[0]+0xD8u,&flags,4) || !(flags&8)) return FALSE;
    return gui_roots_match_found(found) && tester_context(found,saved,&current);
}
static BOOL ok_game_code(uintptr_t function) {
    MEMORY_BASIC_INFORMATION region;
    return VirtualQuery((void *)function,&region,sizeof(region))==sizeof(region) &&
        region.AllocationBase==GetModuleHandleW(NULL) && region.State==MEM_COMMIT &&
        !(region.Protect&(PAGE_GUARD|PAGE_NOACCESS)) &&
        (region.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
static BOOL ok_pick_tree(uintptr_t root,uintptr_t context) {
    GuiTreeNode nodes[256]; unsigned head=0,tail=1;
    nodes[0]=(GuiTreeNode){root,0,0};
    while(head<tail) {
        GuiTreeNode node=nodes[head++]; uintptr_t children[256],actual_context,parent,vt,function,material; uint32_t count;
        if(!read_exact(node.address+0xE0u,&actual_context,8) || actual_context!=context ||
           !read_exact(node.address+0xF0u,&parent,8) || (node.depth && parent!=node.parent) ||
           !read_exact(node.address,&vt,8) || !read_exact(vt+0x58u,&function,8) || !ok_game_code(function) ||
           !read_exact(node.address+0xD0u,&material,8) ||
           (material && (!read_exact(material,&vt,8) || !read_exact(vt+0x30u,&function,8) || !ok_game_code(function))) ||
           !gui_tree_children(node.address,children,&count) || tail+count>256 ||
           (count && node.depth>=24)) return FALSE;
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(nodes[j].address==children[i]) return FALSE;
            nodes[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    return TRUE;
}
typedef float *(*NativeRect)(uintptr_t,float *,const float *);
typedef uintptr_t (*NativePick)(uintptr_t,const float *,uint64_t,unsigned char,unsigned char);
typedef unsigned char (*NativeOk)(uintptr_t);
static int ok_checked_call(const ActivationRequest *request,OkBinding *binding) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    OkBinding repeat; float size[2],local[4]={0},screen[4],centre[2],window_point[2],special_point[2];
    NativeRect to_screen=(NativeRect)(base+0x30DC670u), to_local=(NativeRect)(base+0x30DC420u);
    NativePick pick=(NativePick)(base+0x30DE7A0u);
    NativeOk callback=(NativeOk)(base+0x311AB70u);
    if(!ok_native_state(base,&request->found,&request->tester,binding)) {
        activation_log(L"native_state_rejected",request,binding,ACT_STATE_REJECTED); return ACT_STATE_REJECTED;
    }
    if(!ok_pick_tree(request->tester.window,binding->context) ||
       !read_exact(request->tester.ok_button+0x130u,size,8) ||
       !(size[0]>0 && size[0]<8192 && size[1]>0 && size[1]<8192)) {
        activation_log(L"picker_preflight_rejected",request,binding,ACT_STATE_REJECTED); return ACT_STATE_REJECTED;
    }
    local[2]=size[0]; local[3]=size[1];
#ifndef EU5ACCESS_READONLY_RESEARCH
    __try {
        to_screen(request->tester.ok_button,screen,local);
        if(!(screen[2]>0 && screen[2]<16384 && screen[3]>0 && screen[3]<16384 &&
             screen[0]>=0 && screen[0]<16384 && screen[1]>=0 && screen[1]<16384)) return ACT_STATE_REJECTED;
        centre[0]=screen[0]+screen[2]*0.5f; centre[1]=screen[1]+screen[3]*0.5f;
        to_local(binding->special_root,special_point,centre);
        if(pick(binding->special_root,special_point,UINT64_MAX,0,0)) {
            activation_log(L"special_layer_occludes",request,binding,ACT_OCCLUDED); return ACT_OCCLUDED;
        }
        to_local(request->tester.window,window_point,centre);
        if(pick(request->tester.window,window_point,UINT64_MAX,0,0)!=request->tester.ok_button) {
            activation_log(L"window_picker_mismatch",request,binding,ACT_OCCLUDED); return ACT_OCCLUDED;
        }
        if(!activation_window_ready(request->window,request->thread) || activation_modifiers() ||
           InterlockedCompareExchange(&navigation_paused,0,0) ||
           InterlockedCompareExchange(&pause_generation,0,0)!=request->generation ||
           GetTickCount()-request->sent>=500 ||
           !ok_native_state(base,&request->found,&request->tester,&repeat) ||
           memcmp(binding,&repeat,sizeof(repeat))) return ACT_STATE_REJECTED;
        activation_log(L"callback_begin",request,binding,0);
        if(!activation_window_ready(request->window,request->thread) || activation_modifiers() ||
           InterlockedCompareExchange(&navigation_paused,0,0) ||
           InterlockedCompareExchange(&pause_generation,0,0)!=request->generation ||
           GetTickCount()-request->sent>=500) return ACT_EXPIRED;
        return callback(binding->callback)?ACT_OK:ACT_CALL_FAILED;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&activation_disabled,1); return ACT_FAULT;
    }
#else
    (void)repeat; (void)to_screen; (void)to_local; (void)pick; (void)callback;
    (void)screen; (void)centre; (void)window_point; (void)special_point; (void)local;
    return ACT_STATE_REJECTED;
#endif
}

#include "credits_back.inc"
#include "credits_content.inc"
#include "achievements_content.inc"
#include "create_account_content.inc"
#include "login_content.inc"
#include "legal_document_content.inc"
#include "account_message_content.inc"
#include "social_profile_content.inc"
#include "social_profile_binding.inc"
#include "settings_content.inc"
#include "load_game_content.inc"
#include "new_game_content.inc"
#include "new_game_recommended_content.inc"
#include "new_game_transition.inc"
#include "map_content.inc"
#include "map_country_content.inc"
#include "map_country_tree.inc"
#include "map_country_geography.inc"
#include "settings_binding.inc"
#include "settings_input_binding.inc"
#include "settings_preset.inc"
#include "load_game_binding.inc"
#include "new_game_binding.inc"
#include "new_game_recommended_binding.inc"
#include "dlc_mods_binding.inc"
#include "dlc_mods_content.inc"
#include "dlc_mods_category_binding.inc"
#include "dlc_mods_edit_binding.inc"
#include "dlc_mods_apply.inc"
#include "dlc_warning_content.inc"
#include "map_binding.inc"
#include "map_lobby_extra_binding.inc"
#include "map_lobby_sort_binding.inc"
#include "map_country_tab_binding.inc"
#include "map_start_binding.inc"
#include "map_rules_binding.inc"
#include "map_rules_view.inc"
static BOOL ca_digest(const CreateModel *,unsigned char [32]);
static BOOL dm_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL dme_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL lg_digest(const LoginModel *,unsigned char [32]);
static BOOL st_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL ld_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL ng_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL nr_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL mp_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL mlc_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL mpl_close_request_family(const ActivationRequest *);
static BOOL mpt_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL mps_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL mle_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL mls_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL mgr_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
#ifndef EU5ACCESS_RULES_CONTENT_DISABLED
static BOOL mre_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL mre_surface(const MapDocument *,const MgrView *,uintptr_t);
#endif
static BOOL mcc_menu_state(const ActivationRequest *,uintptr_t *,uintptr_t *,uintptr_t *,uintptr_t *);
static BOOL mcc_map_focus_allowed(const MapDocument *,uintptr_t);
static BOOL si_modal_window(const Menu *,uintptr_t,uintptr_t);
static BOOL si_focus_extra(const Menu *,uintptr_t,uintptr_t);
static BOOL si_restore_bindings(const SettingsDocument *);
static BOOL si_restore_bindings_confirmed(const SettingsDocument *);
static BOOL si_undo_available(const SettingsDocument *,BOOL *);
static BOOL request_si_restore_action(HMODULE,const Menu *,const SettingsDocument *,DWORD);
#include "menu_activation.inc"
#include "create_account_editor.inc"
#include "create_account_activation.inc"
#include "login_activation.inc"
#include "social_profile_activation.inc"
#include "legal_document_activation.inc"
#include "account_message_activation.inc"
#include "settings_activation.inc"
#include "settings_input_activation.inc"
#include "load_game_activation.inc"
#include "dlc_mods_edit_activation.inc"
#include "dlc_mods_activation.inc"
#include "dlc_warning_activation.inc"
#include "new_game_activation.inc"
#include "new_game_recommended_activation.inc"
#include "map_popup.inc"
#include "map_list_popup.inc"
#include "map_activation.inc"
#include "map_country_names.inc"
#include "map_country_locale.inc"
#include "map_country_catalogue.inc"
static BOOL tta_select_clear_worker_ready(uintptr_t,LONG);
static BOOL tta_select_clear_hwnd_ready(const ActivationRequest *);
static void tta_select_clear_faulted(void);
#include "map_country_select.inc"
#include "map_country_public_text.inc"
#include "map_country_panel.inc"
#include "map_content_category_binding.inc"
#include "map_content_category_surface.inc"
#include "map_content_category_activation.inc"
#include "map_overview_categories.inc"
#include "map_overview_activation.inc"
#include "map_country_tab_activation.inc"
#include "map_start_activation.inc"
#include "map_rules_activation.inc"
#include "map_list_close.inc"
#include "map_lobby_extra_activation.inc"
#include "map_lobby_sort_activation.inc"
#ifndef EU5ACCESS_RULES_CONTENT_DISABLED
#include "map_rules_content.inc"
#include "map_rules_controls_binding.inc"
#include "map_rules_panel_binding.inc"
#include "map_rules_panel_state.inc"
#include "map_rules_preset_content.inc"
#include "map_rules_preset_binding.inc"
#include "map_rules_edit_activation.inc"
#endif
static LRESULT CALLBACK activation_message_proc(int code,WPARAM removed,LPARAM data) {
    MSG *message=(MSG *)data;
    if(code==HC_ACTION && removed==PM_REMOVE) si_capture_safety_on_hwnd();
    if(code==HC_ACTION && removed==PM_REMOVE && message->message==activation_message &&
       message->hwnd==activation_window) {
        ActivationRequest request; BOOL execute=FALSE;
        AcquireSRWLockExclusive(&activation_lock);
        if(activation_phase==ACT_QUEUED && message->wParam==activation_request.token && !message->lParam) {
            request=activation_request; activation_phase=ACT_EXECUTING; execute=TRUE;
        }
        ReleaseSRWLockExclusive(&activation_lock);
        message->message=WM_NULL; message->wParam=message->lParam=0;
        if(execute) {
            OkBinding binding={0}; int result=ACT_EXPIRED;
            unsigned previous_public_scope=db_public_scope;
            if(db_diagnostic_request(&request))++db_public_scope;
            __try {
            if(!InterlockedCompareExchange(&activation_disabled,0,0) &&
               (!request.map_list_close_action || mpl_close_request_family(&request)) &&
               GetCurrentThreadId()==request.thread && GetTickCount()-request.sent<500 &&
               (!db_diagnostic_request(&request) || db_actor_authorized(&request)) &&
               !InterlockedCompareExchange(&navigation_paused,0,0) &&
               InterlockedCompareExchange(&pause_generation,0,0)==request.generation &&
               (!activation_modifiers() || mco_read_only_request(&request)) && activation_request_window_ready(&request) &&
               (!request.map_content_category_action || mcc_validation_enter(&request))) {
                if(db_diagnostic_request(&request))db_trace_foreground(request.diagnostic_serial,2u,request.window);
#ifdef EU5ACCESS_ACTIVATION_SELFTEST
                result=activation_fixture_call(&request,&binding);
#else
                result=request.map_overview_read ? mco_checked_read(&request) :
                    request.map_select_action ? mpc_checked_select(&request) :
                    request.map_read_action ? mpc_checked_read(&request) :
                    request.settings_input_action ? si_checked_call(&request,&binding) :
                    request.settings_action ? st_checked_call(&request,&binding) :
                    request.profile_action && !request.menu_action ? sp_checked_call(&request,&binding) :
                    request.login_action && !request.menu_action ? lg_checked_call(&request,&binding) :
                    request.create_action && !request.menu_action ? ca_checked_call(&request,&binding) :
                    request.dlc_mods_action && !request.menu_action ? dme_checked_call(&request,&binding) :
                    request.menu_action ? menu_checked_call(&request,&binding) : ok_checked_call(&request,&binding);
                if(request.map_content_category_action) result=mcc_dispatched(&request,result);
#endif
            }
            } __finally { db_public_scope=previous_public_scope; }
#ifndef EU5ACCESS_ACTIVATION_SELFTEST
            if(request.map_read_action && request.map_read_serial==mpc_batch.serial && result!=ACT_MAP_READ) {
                WCHAR reason[256];
                unsigned failure=mpc_batch.name_kind<MPC_NAME_COUNT &&
                    mp_country_name_diagnostic.kind==mpc_batch.name_kind?mp_country_name_diagnostic.failure:0;
                unsigned length=mpc_batch.name_kind<MPC_NAME_COUNT &&
                    mp_country_name_diagnostic.kind==mpc_batch.name_kind?mp_country_name_diagnostic.length:0;
                unsigned tag=mpc_batch.name_kind<MPC_NAME_COUNT &&
                    mp_country_name_diagnostic.kind==mpc_batch.name_kind?mp_country_name_diagnostic.tag15:0;
                if(swprintf(reason,256,L"map_read_rejected serial=%llu stage=%u name_kind=%u name_failure=%u name_length=%u name_tag15=%u first=%u count=%u completed=%u ready=%d",
                    (unsigned long long)mpc_batch.serial,mpc_batch.stage,mpc_batch.name_kind,failure,length,tag,
                    mpc_batch.first,mpc_batch.count,mpc_batch.completed,mpc_batch.ready)>0)
                    activation_log(reason,&request,&binding,result);
            }
            if(request.map_select_action && request.map_read_serial==mpc_select_job.serial) {
                WCHAR reason[160];
                if(swprintf(reason,160,L"map_select_proof prepared=%u started=%u clear=%u dispatched=%u confirmed=%u",
                    (unsigned)mpc_select_job.clear_prepared,(unsigned)mpc_select_job.execution_started,
                    (unsigned)mpc_select_job.clear_attempted,(unsigned)mpc_select_job.dispatched,
                    (unsigned)mpc_select_job.confirmed)>0)
                    activation_log(reason,&request,&binding,result);
            }
#endif
            if(request.map_content_category_action) {
                mcc_validation_finish(&request);
                mcc_completion_log(&request,result);
            }
#ifndef EU5ACCESS_ACTIVATION_SELFTEST
            /* Hundreds of successful read batches must not consume the
             * bounded diagnostic log before a user's actual selection. */
            if(!request.map_read_action || result!=ACT_MAP_READ ||
               request.map_read_serial!=mpc_batch.serial || !mpc_batch.first ||
               mpc_batch.first+mpc_batch.completed==(unsigned)mpc_batch.header.count)
#endif
                activation_log(L"callback_result",&request,&binding,result);
            AcquireSRWLockExclusive(&activation_lock);
            activation_result_code=result; activation_phase=ACT_DONE;
            if((request.map_read_action || request.map_overview_read) && activation_read_completed) SetEvent(activation_read_completed);
            ReleaseSRWLockExclusive(&activation_lock);
        }
    }
    return CallNextHookEx(NULL,code,removed,data);
}
static BOOL post_activation(HMODULE self,const ActivationRequest *request,DWORD key_tick) {
    DWORD pid=0,thread=0; HWND window=NULL; BOOL sent;
    if(!request || InterlockedCompareExchange(&activation_disabled,0,0) ||
       (activation_modifiers() && !mco_read_only_request(request)) || InterlockedCompareExchange(&navigation_paused,0,0)) return FALSE;
    if(db_diagnostic_request(request)) {
        if(key_tick || !db_post_authorized(request))return FALSE;
        window=request->diagnostic_window;thread=request->diagnostic_thread;
    } else {
        window=GetForegroundWindow();thread=GetWindowThreadProcessId(window,&pid);
        if(pid!=GetCurrentProcessId() || !activation_window_ready(window,thread)) return FALSE;
        /* Physical300ms key admission and MCC's own deadline remain unchanged. */
        if(request->map_content_category_action) {
            if(!mcc_post_authorized(request,key_tick,window,thread)) return FALSE;
        } else if(GetTickCount()-key_tick>=300u) return FALSE;
    }
    if(activation_hook && (activation_window!=window || activation_thread!=thread)) return FALSE;
    if(!activation_hook) {
        activation_message=RegisterWindowMessageW(L"EU5Access.ToolDialog.OK.20261001.v1");
        if(!activation_message) return FALSE;
        activation_window=window; activation_thread=thread;
        activation_hook=SetWindowsHookExW(WH_GETMESSAGE,activation_message_proc,self,thread);
        if(!activation_hook) return FALSE;
        /* A removed hook can still be finishing on another thread. Keep
         * this own DLL resident until process exit, even after RequestStop. */
        HMODULE pinned=NULL;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                              (LPCWSTR)(uintptr_t)&activation_message_proc,&pinned)) {
            UnhookWindowsHookEx(activation_hook); activation_hook=NULL; return FALSE;
        }
    }
    AcquireSRWLockExclusive(&activation_lock);
    if(activation_phase!=ACT_IDLE) { ReleaseSRWLockExclusive(&activation_lock); return FALSE; }
    if(request->map_read_action || request->map_overview_read) {
        if(!activation_read_completed) activation_read_completed=CreateEventW(NULL,FALSE,FALSE,NULL);
        if(activation_read_completed) ResetEvent(activation_read_completed);
    }
    activation_request=*request;
    activation_request.window=window; activation_request.thread=thread;
    activation_request.sent=GetTickCount();
    activation_request.generation=InterlockedCompareExchange(&pause_generation,0,0);
    activation_request.token=++activation_token;
    activation_result_code=0; activation_phase=ACT_QUEUED;
    sent=(!db_diagnostic_request(request) || db_ticket_authorized(&activation_request)) &&
        (!request->map_content_category_action || mcc_callback_authorized(&activation_request)) &&
        PostMessageW(window,activation_message,activation_request.token,0);
    if(!sent) activation_phase=ACT_IDLE;
    ReleaseSRWLockExclusive(&activation_lock);
    return sent;
}
static BOOL request_ok_activation(HMODULE self,const Found *found,const Tester *tester,DWORD key_tick) {
    ActivationRequest request={0}; request.found=*found; request.tester=*tester;
    return post_activation(self,&request,key_tick);
}
static BOOL request_menu_activation(HMODULE self,const Menu *menu,const MenuAccount *account,
                                    unsigned id,const WCHAR *label,BOOL confirmed,DWORD key_tick) {
    ActivationRequest request={0}; uintptr_t button;
    if(!menu_entry_button(menu,account,id,&button) || !label || !*label || wcslen(label)>=64) return FALSE;
    request.menu_action=TRUE; request.menu=*menu; request.found=menu->found;
    if(account) request.account=*account;
    request.entry_id=id; request.confirmed=confirmed; wcscpy(request.label,label);
    request.tester.ok_button=button;
    return post_activation(self,&request,key_tick);
}
static BOOL request_credits_back(HMODULE self,const Menu *menu,const CreditsTarget *credits,DWORD key_tick) {
    ActivationRequest request={0}; CreditsTarget current;
    if(!credits_snapshot(menu,&current,TRUE) || memcmp(credits,&current,sizeof(current))) return FALSE;
    request.menu_action=TRUE; request.credits_back=TRUE; request.menu=*menu; request.found=menu->found;
    request.credits_view=current.view; request.tester.ok_button=current.button;
    request.entry_id=16; wcscpy(request.label,L"Wstecz");
    return post_activation(self,&request,key_tick);
}
static BOOL request_ach_action(HMODULE self,const Menu *menu,const AchDocument *doc,unsigned kind,DWORD key_tick) {
    ActivationRequest request={0}; AchLayout layout; AchModel model;
    if((kind!=ACH_FILTER_ALL && kind!=ACH_FILTER_UNLOCKED && kind!=ACH_CLOSE) ||
       !ach_layout(menu,&layout) || memcmp(&layout,&doc->layout,sizeof(layout)) ||
       !ach_model_read(&layout,&model) || model.address!=doc->model.address ||
       (kind!=ACH_CLOSE && !ach_document_current(doc,menu))) return FALSE;
    request.menu_action=TRUE; request.achievements_action=TRUE; request.menu=*menu; request.found=menu->found;
    request.achievements_window=doc->layout.window; request.achievements_model=doc->model.address;
    request.achievements_kind=kind;
    request.tester.ok_button=kind==ACH_CLOSE ? doc->layout.close : doc->layout.tabs[kind];
    request.entry_id=17+kind; wcscpy(request.label,kind==ACH_CLOSE ? L"Zamknij" : ach_filter_labels[kind]);
    return post_activation(self,&request,key_tick);
}
static int poll_ok_activation(void) {
    int result=0;
    AcquireSRWLockExclusive(&activation_lock);
    if(activation_phase==ACT_QUEUED && GetTickCount()-activation_request.sent>=500) {
        activation_result_code=ACT_EXPIRED; activation_phase=ACT_DONE;
    }
    if(activation_phase==ACT_DONE) {
        result=activation_result_code; activation_result_code=0; activation_phase=ACT_IDLE;
    }
    ReleaseSRWLockExclusive(&activation_lock);
    return result;
}
static BOOL ok_activation_pending(void) {
    BOOL pending;
    AcquireSRWLockShared(&activation_lock); pending=activation_phase!=ACT_IDLE;
    ReleaseSRWLockShared(&activation_lock); return pending;
}
/* A wake is not an ACK: only poll_ok_activation consumes the owned result.
 * Event creation failure retains bounded polling, without native replay. */
static void wait_map_read_activation(DWORD timeout) {
    HANDLE event=NULL;BOOL done=FALSE;
    AcquireSRWLockShared(&activation_lock);
    if(activation_request.map_read_action || activation_request.map_overview_read) {
        done=activation_phase==ACT_DONE;
        if(activation_phase==ACT_QUEUED || activation_phase==ACT_EXECUTING) event=activation_read_completed;
    }
    ReleaseSRWLockShared(&activation_lock);
    if(done) return;
    if(!event || WaitForSingleObject(event,timeout)==WAIT_FAILED) Sleep(timeout);
}
static void stop_ok_activation(void) {
    InterlockedExchange(&activation_disabled,1);
    AcquireSRWLockExclusive(&activation_lock);
    if(activation_phase==ACT_QUEUED) activation_phase=ACT_IDLE;
    ReleaseSRWLockExclusive(&activation_lock);
    if(activation_hook) { UnhookWindowsHookEx(activation_hook); activation_hook=NULL; }
}
