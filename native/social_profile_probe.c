/* Bounded read-only GUI/model/script metadata for the social profile form.
 * No field values, account payloads, game calls, input, writes or heap scan. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
static BOOL sp_probe_parent(uintptr_t button,uintptr_t window) {
    uintptr_t at=button,visited[32]; unsigned depth=0;
    while(at && depth<32) {
        uintptr_t data,parent,redirect=0,array=0; int32_t count=0;
        for(unsigned i=0;i<depth;++i) if(visited[i]==at) return FALSE;
        visited[depth++]=at;
        if(!read_exact(at+0xE8,&data,8) || !read_exact(at+0xF0,&parent,8) ||
           (data && (!read_exact(data+0xF8,&redirect,8) || !ach_vector(data+0x90,32,64,&array,&count)))) return FALSE;
        printf("PROFILE_TYPED_PARENT depth=%u widget=%llx data=%llx parent=%llx redirect=%llx count=%d\n",
            depth,(unsigned long long)at,(unsigned long long)data,(unsigned long long)parent,(unsigned long long)redirect,count);
        for(int32_t i=0;i<count;++i) {
            uintptr_t record=array+(uintptr_t)i*64,model=0,getter=0; uint32_t type; unsigned char tag,final;
            if(!read_exact(record+0x38,&type,4) || !read_exact(record+0x30,&tag,1) ||
               !read_exact(record+0x3C,&final,1) || !read_exact(record+0x28,&getter,8)) return FALSE;
            if(type==1464 && tag==1 && !read_exact(record,&model,8)) return FALSE;
            printf("PROFILE_TYPED_RECORD widget=%llx type=%u tag=%u final=%u getter=%llx model_pointer=%llx same_window=%d\n",
                (unsigned long long)at,type,tag,final,(unsigned long long)getter,(unsigned long long)model,at==window);
        }
        if(at==window) return TRUE;
        if(!parent || !linked_child(parent,at)) return FALSE;
        at=redirect?redirect:parent;
    }
    return FALSE;
}
int main(int argc,char **argv) {
    if(argc!=3) return 1;
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10); ULONGLONG expected=strtoull(argv[2],NULL,10);
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    FILETIME created,ended,kernel,user;
    if(!target_handle || !GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) return 2;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    MODULEENTRY32W module={0}; module.dwSize=sizeof(module);
    if(snap==INVALID_HANDLE_VALUE || !Module32FirstW(snap,&module) || _wcsicmp(module.szModule,L"eu5.exe")) return 3;
    target_base=(uintptr_t)module.modBaseAddr; CloseHandle(snap);
    if(!exact_game_hash()) return 4;
    Menu menu={0}; uintptr_t login=0,window=0; unsigned logins=0,matches=0;
    if(!login_state_roots(&menu,&login,&logins)) return 5;
    for(unsigned r=0;r<menu.found.tool_dialog_count;++r) {
        uintptr_t layers[256]; uint32_t count;
        if(!gui_tree_children(menu.found.tool_dialogs[r].parent,layers,&count)) return 6;
        for(unsigned i=0;i<count;++i) if(object_name_is(layers[i],"windows_layer")) {
            uintptr_t windows[256]; uint32_t n;
            if(!gui_tree_children(layers[i],windows,&n)) return 6;
            for(unsigned j=0;j<n;++j) if(ach_vt(windows[j],WINDOW_VTABLE_RVA) &&
                object_name_is(windows[j],"create_social_profile_window")) { window=windows[j]; ++matches; }
        }
    }
    printf("SOCIAL_PROFILE_METADATA pid=%lu creation=%llu matches=%u window=%llx game_calls=0 field_values_read=0\n",
        (unsigned long)pid,(unsigned long long)expected,matches,(unsigned long long)window);
    if(matches!=1 || !login_profile_tree(window,3)) return 7;
    SocialProfileLayout layout={0}; SocialProfileModel model={0}; Menu production=menu;
    BOOL built=resolve_achievements_window(&production.found) && build_menu_from_found(&production);
    BOOL active=sp_active_window(&production,window,TRUE),hidden=sp_active_window(&production,window,FALSE);
    BOOL layout_ok=active && sp_layout(&production,window,&layout);
    if(!active) layout.window=window;
    BOOL model_ok=sp_model(&layout,&model); SocialProfileLayout snapshot_layout; SocialProfileModel snapshot_model;
    printf("PROFILE_PRODUCTION built=%d active=%d hidden=%d layout=%d model=%d snapshot=%d\n",built,active,hidden,
        layout_ok,model_ok,active && sp_snapshot(&production,window,&snapshot_layout,&snapshot_model));
    uintptr_t data=0,record_array=0,raw_model=0,raw_api=0,raw_backend=0,raw_owner=0; int32_t record_count=0,raw_error=0;
    uintptr_t raw_stored_api=0; uint32_t registered=0,raw_phase=0,raw_auth=0; unsigned char raw_requested=0;
    read_exact(target_base+0x8443E00u,&registered,4);
    if(read_exact(window+0xE8,&data,8) && ach_vector(data+0x90,32,64,&record_array,&record_count)) {
        for(int32_t i=0;i<record_count;++i) {
            uint32_t type=0; read_exact(record_array+(uintptr_t)i*64+0x38,&type,4);
            if(type==1464) read_exact(record_array+(uintptr_t)i*64,&raw_model,8);
        }
    }
    if(raw_model) {
        read_exact(raw_model+0x70,&raw_api,8); read_exact(raw_model+0x28,&raw_owner,8);
        read_exact(raw_model+0x78,&raw_requested,1);
        if(raw_api) { read_exact(raw_api+0x38,&raw_phase,4); read_exact(raw_api+0x3C,&raw_error,4); }
    }
    lg_backend(&raw_backend); if(raw_backend) {
        read_exact(raw_backend+0xF28,&raw_auth,4); read_exact(raw_backend+0xF10,&raw_stored_api,8);
    }
    printf("PROFILE_SCHEMA registered=%u model=%llx owner_same=%d vt=%d interface=%d internal_name_match=%d api=%llx backend=%llx api_same=%d profile_phase=%u error=%d requested=%u auth=%u\n",
        registered,(unsigned long long)raw_model,raw_owner==window,ach_vt(raw_model,0x650DEE8u),ach_vt(raw_model+0x10,0x650D5C0u),
        ach_pdx_equals(raw_model+0x40,"create_social_profile_window"),(unsigned long long)raw_api,(unsigned long long)raw_backend,
        raw_api==raw_stored_api,raw_phase,raw_error,raw_requested,raw_auth);
    if(model_ok) printf("PROFILE_MODEL_STATE at=%llx backend=%llx api=%llx creating=%u error=%d requested=%u auth=%u\n",
        (unsigned long long)model.address,(unsigned long long)model.backend,(unsigned long long)model.api,
        model.creating,model.error_code,model.requested,model.phase);
    uintptr_t widget=0,controller=0,records=0,backend=0,owned=0;
    BOOL controller_ok=built && menu_account_widget_resolve(production.panel,&widget) &&
        menu_account_signed_in_model(widget,&controller,&records,&backend) && read_exact(controller+0x20,&owned,8);
    printf("PROFILE_STATUS_OWNER valid=%d same_model=%d same_backend=%d\n",controller_ok,
        controller_ok && model_ok && owned==model.address,controller_ok && model_ok && backend==model.backend);
    if(layout_ok) {
        for(unsigned i=0;i<2;++i) {
            uintptr_t manager=0; uint32_t counts[6]={0}; const unsigned offsets[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
            read_exact(layout.button[i]+0xA00,&manager,8);
            for(unsigned j=0;j<6;++j) read_exact(layout.button[i]+offsets[j]+12,&counts[j],4);
            printf("PROFILE_ACTION slot=%u binding=%d manager=%llx counts=%u,%u,%u,%u,%u,%u\n",i,
                model_ok && sp_button_binding(&layout,&model,i),(unsigned long long)manager,
                counts[0],counts[1],counts[2],counts[3],counts[4],counts[5]);
            if(!sp_probe_parent(layout.button[i],window)) return 10;
        }
    }
    for(unsigned r=0;r<menu.found.tool_dialog_count;++r)
        if(!login_state_context(menu.found.tool_dialogs[r].parent)) return 8;
    BOOL stable=gui_roots_match_found(&menu.found);
    printf("SOCIAL_PROFILE_END roots_stable=%d\n",stable);
    CloseHandle(target_handle); return stable?0:9;
}
