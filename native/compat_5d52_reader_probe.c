/* Bounded validation of the real front-end readers against a live 5D52
 * session. The research TU never includes any callable game actor. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

static HANDLE p52_process;
static uintptr_t p52_base;
static DWORD p52_started;
static unsigned p52_reads, p52_bytes;
static unsigned p52_read_limit=50000u;
static unsigned p52_byte_limit=4u*1024u*1024u;

static DWORD p52_path(HMODULE ignored, WCHAR *out, DWORD cap) {
    (void)ignored;
    return QueryFullProcessImageNameW(p52_process, 0, out, &cap) ? cap : 0;
}

static BOOL WINAPI p52_rpm(HANDLE process, LPCVOID at, LPVOID out, SIZE_T length, SIZE_T *got) {
    if (++p52_reads > p52_read_limit || length > p52_byte_limit-p52_bytes ||
        GetTickCount()-p52_started > 5000u) {
        *got=0;
        return FALSE;
    }
    p52_bytes+=(unsigned)length;
    return ReadProcessMemory(process,at,out,length,got);
}

#define GetCurrentProcess() p52_process
#define GetModuleHandleW(x) ((HMODULE)p52_base)
#define GetModuleFileNameW p52_path
#define VirtualQuery(a,b,c) VirtualQueryEx(p52_process,a,b,c)
#define ReadProcessMemory p52_rpm
#define EU5ACCESS_READONLY_RESEARCH
#define EU5_COMPAT_5D52_RESEARCH
#define EU5ACCESS_5D52_SETTINGS_CLOSE
#include "compat_5d52_probe_profile.h"
#include "compat_5d52_tester_profile.h"
#include "compat_5d52_credits_probe_profile.h"
#define DB67_VT_WINDOW_RVA 0xCF17D88u
#define S67_PUBLIC_ICON_RVA 0xCD412B8u
#define S67_CREDITS_SCROLLBAR_RVA 0xCB05D08u
#define EU5ACCESS_COMPAT_C0DB_PROFILE_H
#define C0DB_BUTTON_VTABLE_RVA DB67_VT_BUTTON_RVA
#define C0DB_TEXT_VTABLE_RVA DB67_VT_TEXT_RVA
#define C0DB_WINDOW_VTABLE_RVA DB67_VT_WINDOW_RVA
#define C0DB_WIDGET_VTABLE_RVA DB67_VT_WIDGET_RVA
#define C0DB_UBER_WIDGET_VTABLE_RVA DB67_VT_UBER_WIDGET_RVA
#define C0DB_TESTER_ROW_VTABLE_RVA DB67_VT_HBOX_RVA
#define C0DB_GUI_ROOT_TABLE_RVA DB67_ROOT_TABLE_RVA
#define C0DB_TEXTBOX_APPLIED_TEXT_OFFSET DB67_TEXT_STRING_HEADER_OFFSET
#define C0DB_EXE_SHA256_HEX "5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE"
#define C0DB_EXE_SHA256_BYTES DB67_EXE_SHA256_BYTES
#include "eu5access_inprocess.c"
#include "db67_stage.h"
static unsigned p52_credits_stage;
#define S67_TARGET_OBSERVE(stage) (p52_credits_stage=(stage))
#include "db67_stage_reader.inc"
#include "db67_credits_content.inc"
static unsigned p52_tester_binding_phase;
static unsigned p52_tester_key, p52_tester_callback, p52_tester_type, p52_tester_registered;
static unsigned p52_image_rva(uintptr_t pointer) {
    return pointer>=p52_base && pointer-p52_base<DB67_SIZE_OF_IMAGE ? (unsigned)(pointer-p52_base) : 0;
}
static void p52_binding_observe(unsigned stage,uintptr_t a,uintptr_t b) {
    if(stage==2)p52_tester_key=p52_image_rva(a);
    if(stage==4){p52_tester_type=(unsigned)a;p52_tester_registered=(unsigned)b;}
    if(stage==6)p52_tester_callback=p52_image_rva(a);
}
#define S67_TESTER_BIND_OBSERVE(stage) (p52_tester_binding_phase=(stage))
#define S67_TESTER_BIND_DETAIL(stage,a,b) p52_binding_observe((stage),(a),(b))
#include "db67_tester_reader.inc"
#include "compat_5d52_public_buttons.inc"
#include "compat_5d52_frontend_surfaces.inc"
#include "compat_5d52_overlay_chrome.inc"
#include "compat_5d52_frontend_content.inc"
#include "compat_5d52_settings_close.inc"
#include "db67_native_preflight.inc"
static uintptr_t p52_point_node;
static unsigned p52_point_stage,mp_transforms;
#define S67_POINT_OBSERVE(node,stage) (p52_point_node=(node),p52_point_stage=(stage))
#include "db67_stage_picker_point.inc"
#include "db67_probe_point_geometry.inc"
#include "db67_input_readiness.inc"
#include "db67_tester_readiness.inc"
#define S67_MENU_FLOW_RVA S67_PICK_FLOW_RVA
#include "db67_menu_extras.inc"

typedef struct P52MenuMetadata {
    BOOL continue_visible,mods_visible,account_visible,version_checksum;
} P52MenuMetadata;

static BOOL p52_menu_metadata(const S67Snapshot *snap,P52MenuMetadata *out) {
    S67MenuExtras extras;
    if(!s67m_discover(snap,&extras))return FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    P52MenuMetadata result={0};
    uintptr_t caption=0,top=0;
    if(extras.cont && s67m_continue_layout(extras.cont,&caption,&top) &&
       caption==extras.caption && top==extras.continue_top) {
        BOOL fallback=s67m_chain(caption,extras.context,extras.root,extras.cont);
        BOOL primary=s67m_chain(top,extras.context,extras.root,extras.cont);
        result.continue_visible=fallback!=primary;
    }
    for(unsigned i=0;i<extras.mods_count;++i)
        if(s67m_chain(extras.mods[i],extras.context,extras.root,0))result.mods_visible=TRUE;
    S67MenuAccountGui account;
    result.account_visible=s67m_account_gui(&extras,&account);
    WCHAR version[64],checksum[64];
    result.version_checksum=extras.info_valid &&
        s67m_chain(extras.info.chain[0].address,extras.context,extras.root,0);
    for(unsigned i=MI_LEFT_TEXT_0;result.version_checksum && i<=MI_RIGHT_TEXT_1;++i)
        result.version_checksum=s67m_chain(extras.info.layout[i].address,extras.context,extras.root,0);
    result.version_checksum=result.version_checksum && menu_info_read(&extras.info,version,checksum);
    SecureZeroMemory(version,sizeof(version));SecureZeroMemory(checksum,sizeof(checksum));
    if(!rds_finish(scope,s67m_menu(snap)))return FALSE;
    *out=result;
    return TRUE;
}

static BOOL p52_tester_material(const S67Tester *dialog) {
    uintptr_t button=dialog->text.ok_button,base=(uintptr_t)GetModuleHandleW(NULL);
    Db67NativeWidgetTarget target={base,button,dialog->context,base+DB67_VT_BUTTON_RVA};
    Db67NativeWidgetMetadata metadata;
    Db67NativeReadOps reader={NULL,s67p_read};
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL okay=db67_native_widget_check(&reader,&target,&metadata)==DB67_NATIVE_METADATA_OBSERVED &&
        metadata.method58==base+S67_PICK_BUTTON_HIT_RVA &&
        metadata.material_mask_observed && !metadata.material_mask238 &&
        s67pp_window_material(base,dialog->text.window) && s67pp_text_plain(base,dialog->text.ok_text);
    return rds_finish(scope,okay);
}

typedef struct P52TesterGeometry {
    BOOL forward_bounds, inverse_rejected;
    unsigned picker_paths, failed_phase, failed_vtable, plain_phase;
} P52TesterGeometry;

static BOOL p52_geometry_current(void *unused) {
    (void)unused;
    return GetTickCount()-p52_started<5000u;
}

static P52TesterGeometry p52_button_geometry(const Menu *menu,uintptr_t button,
                                            const uintptr_t roots[3],uintptr_t target_context) {
    P52TesterGeometry result={0};
    float position[2],size[2],scale[2],centre[2];
    RdsScope *scope=rds_begin();if(!scope)return result;
    BOOL okay=mp_screen(menu,button,position) && read_exact(button+0x130,size,8) &&
        read_exact(button+0x118,scale,8);
    if(!rds_finish(scope,okay))return result;
    float factor=scale[0]*scale[1];
    if(!isfinite(factor) || factor<=0)return result;
    result.forward_bounds=TRUE;
    for(unsigned i=0;i<2;++i){
        float side=size[i]*factor;
        if(position[i]<0 || position[i]>=16384 || !isfinite(side) || side<=0 || side>=16384)
            result.forward_bounds=FALSE;
        centre[i]=position[i]+side*0.5f;
        if(-position[i]/factor<0) result.inverse_rejected=TRUE;
    }
    if(!result.forward_bounds)return result;
    S67PointOps ops={NULL,p52_geometry_current,mp_transform};
    for(unsigned i=0;i<3;++i){
        uintptr_t root=roots[i],context=0,parent=0;
        float origin[2],local[2],root_scale[2];
        scope=rds_begin();if(!scope)break;
        okay=mp_screen(menu,root,origin) && read_exact(root+0xE0,&context,8) &&
            read_exact(root+0x118,root_scale,8) && read_exact(root+0xF0,&parent,8);
        if(i<2){
            uintptr_t special=0,owner=0;
            okay=okay && s67r_tooltip_root(menu,i,&special,&owner) && special==root && owner==context;
        }else okay=okay && context==target_context;
        if(!rds_finish(scope,okay))break;
        float divisor=root_scale[0]*(parent?root_scale[1]:1.0f);
        if(!isfinite(divisor) || divisor<=0)break;
        for(unsigned j=0;j<2;++j)local[j]=(centre[j]-origin[j])/divisor;
        p52_point_stage=0;p52_point_node=0;s67pp_plain_phase=0;
        if(!s67_pick_point_tree(root,context,local,&ops)){
            uintptr_t vtable=0;
            result.failed_phase=p52_point_stage;result.plain_phase=s67pp_plain_phase;
            if(p52_point_node && read_exact(p52_point_node,&vtable,8))
                result.failed_vtable=p52_image_rva(vtable);
            break;
        }
        ++result.picker_paths;
    }
    return result;
}

#include "compat_5d52_credits_action_probe.inc"

static BOOL p52_identity(uint64_t expected) {
    FILETIME creation, exit_time, kernel, user;
    return WaitForSingleObject(p52_process,0)==WAIT_TIMEOUT &&
        GetProcessTimes(p52_process,&creation,&exit_time,&kernel,&user) &&
        (((uint64_t)creation.dwHighDateTime<<32)|creation.dwLowDateTime)==expected;
}

static BOOL p52_number(const char *text, uint64_t *value) {
    if (!text || !*text) return FALSE;
    for (const char *p=text;*p;++p) if (*p<'0' || *p>'9') return FALSE;
    char *end=NULL;
    *value=strtoull(text,&end,10);
    return *value && *value!=ULLONG_MAX && end && !*end;
}

typedef struct P52ContentNode {
    uintptr_t address;
    unsigned parent,ordinal,type,flags,count;
    BOOL bounds;
    const char *role;
} P52ContentNode;
typedef struct P52ContentShape {
    P52ContentNode nodes[750];
    unsigned count,public_lines,verified_lines,verified_footer,verified_details;
    R52ContentKind kind;
    BOOL stable,limited;
} P52ContentShape;
#include "compat_5d52_settings_probe.inc"

static const char *p52_content_role(uint64_t id) {
    static const char *const names[]={"settings","settings_grouping","grouping_gridbox","back_button",
        "load_window_container","mainmenu_load_window","select_button","country_name","playstyle_name",
        "option_title","setting_title","sett_title","is_empty","filter","show_outdated_check","group_icon","content"};
    for(unsigned i=0;i<sizeof(names)/sizeof(*names);++i)
        if(id==r52_surface_name_id(names[i]))return names[i];
    return "";
}

static BOOL p52_content_nodes(const R52ObservedSurface *scope,const R52ObservedSurface *node,unsigned parent,
                              unsigned ordinal,unsigned depth,P52ContentShape *shape) {
    if(shape->count==sizeof(shape->nodes)/sizeof(*shape->nodes)){shape->limited=TRUE;return TRUE;}
    for(unsigned i=0;i<shape->count;++i)if(shape->nodes[i].address==node->address)return FALSE;
    unsigned index=shape->count++;
    P52ContentNode *item=&shape->nodes[index];
    *item=(P52ContentNode){node->address,parent,ordinal,node->type,node->flags,0,node->has_bounds,p52_content_role(node->name_id)};
    if(node->state!=R52_PRESENTATION_CANDIDATE || node->type==DB67_VT_TEXT_RVA)return TRUE;
    uintptr_t children[256];uint32_t count=0;
    if(!gui_tree_children(node->address,children,&count))return FALSE;
    item->count=count;
    if(count && depth==14){shape->limited=TRUE;return TRUE;}
    for(unsigned i=0;i<count && shape->count<sizeof(shape->nodes)/sizeof(*shape->nodes);++i){
        R52ObservedSurface child={0};
        if(!r52_read_member(scope,children[i],node->address,&child) ||
           !p52_content_nodes(scope,&child,index,i,depth+1,shape))return FALSE;
        if(i+1<count && shape->count==sizeof(shape->nodes)/sizeof(*shape->nodes))shape->limited=TRUE;
    }
    return TRUE;
}

static void p52_content_survey(const R52SurfaceSurvey *survey,P52ContentShape *shape) {
    const R52ObservedSurface *surface=r52_overlay_candidate(survey);
    if(!surface)surface=r52_frontend_candidate(survey,TRUE);
    shape->kind=r52_content_kind(surface);
    if(!shape->kind)return;
    RdsScope *proof=rds_begin();if(!proof)return;
    R52ObservedSurface root={0};
    shape->stable=rds_finish(proof,r52_content_root(surface,&root) &&
        p52_content_nodes(surface,&root,UINT32_MAX,0,0,shape));
    if(!shape->stable)shape->count=0;
}

static void p52_content_check(const R52SurfaceSurvey *survey,P52ContentShape *shape) {
    const R52ObservedSurface *surface=r52_overlay_candidate(survey);
    if(!surface)surface=r52_frontend_candidate(survey,TRUE);
    shape->kind=r52_content_kind(surface);
    if(!shape->kind)return;
    RdsScope *proof=rds_begin();if(!proof)return;
    R52ContentList list;
    WCHAR text[MAX_TESTER_SPEECH];
    BOOL okay=r52_content_list(surface,R52_BODY_OPTIONS,&list) && list.count;
    unsigned checked=0,details=0;
    if(okay){
        shape->public_lines=list.count;
        unsigned indices[]={0,list.count>1?1u:0u,list.count-1};
        for(unsigned i=0;i<sizeof(indices)/sizeof(*indices);++i){
            if(i && indices[i]==indices[i-1])continue;
            const R52ContentLine *line=&list.items[indices[i]];
            if(!r52_content_format(surface,line,text))continue;
            ++checked;
            if(line->role==R52_LINE_SETTING && r52_setting_caption(surface,line->label,line->detail))++details;
        }
    }
    shape->stable=rds_finish(proof,okay);
    if(shape->stable){shape->verified_lines=checked;shape->verified_details=details;}
    if(shape->kind==R52_CONTENT_SETTINGS && (proof=rds_begin())!=NULL){
        okay=r52_content_list(surface,R52_BODY_FOOTER,&list) && list.count==2 &&
            r52_content_format(surface,&list.items[0],text) && r52_content_format(surface,&list.items[1],text);
        if(rds_finish(proof,okay))shape->verified_footer=list.count;
    }
    SecureZeroMemory(text,sizeof(text));
}

static void p52_emit_surface_survey(const R52SurfaceSurvey *survey,const R52ChromeShape *chrome,unsigned overlay_tabs,
                                    const P52ContentShape *content,const P52SettingsControls *settings,
                                    BOOL okay,const char *reason,
                                    uint64_t pid, uint64_t creation) {
    printf("{\"kind\":\"EU55D52FrontendSurfaceSurvey\",\"identity\":%s,\"reason\":\"%s\","
           "\"pid\":%llu,\"creation\":%llu,\"roots\":%u,\"menu_anchors\":%u,"
           "\"priority_covered\":%s,\"competing_input\":%s,\"button_attempts\":%u,\"surfaces\":[",
           okay ? "true" : "false", reason, (unsigned long long)pid, (unsigned long long)creation,
           okay ? survey->roots : 0, okay ? survey->menu_anchors : 0,
           okay && survey->selection_complete ? "true" : "false",
           okay && survey->competing_input ? "true" : "false", okay ? survey->button_attempts : 0);
    for (unsigned i = 0; okay && i < survey->count; ++i) {
        const R52ObservedSurface *item = &survey->items[i];
        const char *state = item->state == R52_PRESENTATION_HIDDEN ? "hidden" :
                            item->state == R52_PRESENTATION_CANDIDATE ? "candidate" : "unknown";
        uint64_t object_id = ((uint64_t)item->address ^ creation) * UINT64_C(0x9E3779B185EBCA87);
        printf("%s{\"slot\":%u,\"layer\":\"%s\",\"ordinal\":%u,\"name_id\":\"%016llx\",\"object_id\":\"%016llx\","
               "\"vtable_rva\":\"%x\",\"flags\":%u,\"state\":\"%s\",\"priority_member\":%s,"
               "\"single_priority_candidate\":%s,\"positive_bounds\":%s,"
               "\"buttons_collected\":%s,\"button_count\":%u,\"composite_button_count\":%u}",
               i ? "," : "", item->slot, r52_surface_layers[item->layer], item->ordinal,
               (unsigned long long)item->name_id, (unsigned long long)object_id, item->type, item->flags, state,
               item->matches_priority ? "true" : "false", survey->lone_priority == i + 1 ? "true" : "false",
               item->has_bounds ? "true" : "false", item->collected ? "true" : "false", item->buttons, item->composite_buttons);
    }
    printf("],\"chrome_overlay\":\"%016llx\",\"public_tabs_verified\":%u,\"chrome\":[",
           okay?(unsigned long long)chrome->overlay_name:0,okay?overlay_tabs:0);
    for(unsigned i=0;okay && i<chrome->count;++i){
        const R52ChromeNode *node=&chrome->nodes[i];
        printf("%s{\"parent\":%u,\"order\":%u,\"kind\":%u,\"name_id\":\"%016llx\",\"shown\":%s,\"children\":%u}",
               i?",":"",node->parent_index,node->ordinal,node->kind,(unsigned long long)node->name_id,
               node->shown?"true":"false",node->count);
    }
    printf("],\"content_kind\":%u,\"content_stable\":%s,\"content_limited\":%s,\"public_lines\":%u,"
           "\"verified_lines\":%u,\"verified_footer\":%u,\"verified_details\":%u,\"content\":[",
           (unsigned)content->kind,content->stable?"true":"false",content->limited?"true":"false",
           content->public_lines,content->verified_lines,content->verified_footer,content->verified_details);
    for(unsigned i=0;okay && i<content->count;++i){
        const P52ContentNode *node=&content->nodes[i];
        printf("%s{\"parent\":%u,\"order\":%u,\"rva\":\"%x\",\"role\":\"%s\",\"flags\":%u,"
               "\"positive_bounds\":%s,\"children\":%u}",i?",":"",node->parent,node->ordinal,node->type,node->role,
               node->flags,node->bounds?"true":"false",node->count);
    }
    printf("],\"active_settings_page\":%u,\"settings_controls_stable\":%s,\"settings_tabs_bound\":%u,"
        "\"settings_clean_close_bound\":%s,\"settings_close_preflight\":%u,\"settings_tab_preflight\":%u,"
        "\"settings_close_guards\":%u,\"settings_tab_guards\":%u,\"settings_close_material\":\"%x\","
        "\"settings_tab_material\":\"%x\",\"settings_close_contains\":\"%x\",\"settings_tab_contains\":\"%x\","
        "\"settings_close_observer\":\"%x\",\"settings_close_observer_entry\":\"%x\","
        "\"settings_point_stage\":%u,\"settings_point_type\":\"%x\",\"settings_point_method\":\"%x\","
        "\"settings_point_plain\":%u,\"settings_controls\":[",
        settings->active_page,settings->stable?"true":"false",settings->tabs_bound,
        settings->clean_close_bound?"true":"false",settings->close_preflight,settings->tab_preflight,
        settings->close_guards,settings->tab_guards,settings->close_material,settings->tab_material,
        settings->close_contains,settings->tab_contains,settings->close_observer,settings->close_observer_entry,
        settings->point_stage,settings->point_type,settings->point_method,settings->point_plain);
    for(unsigned i=0;okay && i<settings->count;++i){
        const P52SettingsControl *c=&settings->item[i];
        printf("%s{\"kind\":%u,\"index\":%u,\"valid\":%s,\"vtable\":\"%x\",\"flags\":\"%x\",\"state\":\"%x\","
               "\"manager\":%u,\"actions\":%u,\"callback\":\"%x\",\"function\":\"%x\",\"wrapper\":\"%x\","
               "\"compiled_kind\":%u,\"contexts\":%u,\"required_type\":%u,\"entry_type\":%u,\"model_vt\":\"%x\",\"model_owns_window\":%u,\"active\":%u,"
               "\"setting_type\":\"%x\",\"check_slots\":[\"%x\",\"%x\"],\"lists\":[%u,%u,%u,%u,%u,%u],"
               "\"first_callback\":[\"%x\",\"%x\",\"%x\"],\"extra_callback\":[\"%x\",\"%x\",\"%x\"],"
               "\"edit_bound\":%d,\"left_bound\":%d,\"right_bound\":%d,\"captured\":%d,"
               "\"point\":[%d,%u,\"%x\",\"%x\"],\"ancestor\":[\"%x\",\"%x\"],"
               "\"viewport\":[\"%x\",\"%x\",\"%x\",%u,%u]}",
            i?",":"",c->kind,c->index,c->valid?"true":"false",c->vtable,c->flags,c->state,c->manager,c->records,
            c->callback,c->function,c->wrapper,c->compiled_kind,c->contexts,c->required_type,c->entry_type,c->model_type,c->model_owner,c->active,
            c->setting_type,c->check_slot,c->check_method,c->count[0],c->count[1],c->count[2],c->count[3],c->count[4],c->count[5],
            c->first_callback,c->first_invoke,c->first_wrapper,c->extra_callback,c->extra_invoke,c->extra_wrapper,
            c->edit_bound,c->left_bound,c->right_bound,c->captured,
            c->point_covered,c->point_stage,c->point_type,c->point_method,c->ancestor_type,c->ancestor_flags,
            c->viewport_type,c->viewport_flags,c->viewport_method,c->viewport_owner,c->viewport_parent);
    }
    printf("],\"reads\":%u,\"bytes\":%u,\"private_payload_reads\":0,\"text_logged\":false,"
           "\"game_calls\":0,\"action_ready\":false}\n", p52_reads, p52_bytes);
}

int main(int argc, char **argv) {
    uint64_t pid=0, creation=0;
    BOOL content_mode=argc==4 && !strcmp(argv[3],"content-survey");
    BOOL content_read=argc==4 && !strcmp(argv[3],"content-read");
    BOOL settings_mode=argc==4 && !strcmp(argv[3],"settings-controls");
    BOOL point_mode=argc==4 && !strcmp(argv[3],"settings-point");
    BOOL controls_mode=argc==4 && !strcmp(argv[3],"frontend-controls");
    BOOL survey_mode=content_mode || content_read || settings_mode || point_mode || controls_mode ||
        (argc==4 && !strcmp(argv[3],"surface-survey"));
    BOOL credits_route=argc==4 && !strcmp(argv[3],"credits-route");
    if ((argc!=3 && argc!=4) || (argc==4 && !survey_mode && !credits_route && strcmp(argv[3],"credits-action")) ||
        !p52_number(argv[1],&pid) || pid>UINT32_MAX || !p52_number(argv[2],&creation)) return 1;
    const char *reason="process_identity";
    p52_process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    BOOL okay=FALSE, menu=FALSE, tester=FALSE, tester_binding=FALSE, credits=FALSE, declared=FALSE;
    BOOL tester_input=FALSE,tester_button=FALSE,tester_material=FALSE;
    BOOL menu_metadata=FALSE, public_buttons_match=FALSE;
    PublicButtonList public_buttons={0};
    P52MenuMetadata supplemental={0};
    P52TesterGeometry geometry={0};
    P52CreditsAction action={0};
    R52SurfaceSurvey survey={0};
    R52ChromeShape chrome={0};
    P52ContentShape body={0};
    P52SettingsControls settings={0};
    unsigned overlay_tabs=0;
    BOOL scope_observed=FALSE, view_priority=FALSE, document_priority=FALSE, credits_composite=FALSE;
    BOOL view_in_scope=FALSE, document_in_scope=FALSE;
    unsigned phase=0, lines=0, labels_count=0, view=0, document=0, expected_count=0, observed_count=0, context_offset=0;
    S67Snapshot current={0};
    S67Tester dialog={0};
    S67CreditsDocument content={0};
    if (!p52_process || !p52_identity(creation)) goto done;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    MODULEENTRY32W module={.dwSize=sizeof(module)};
    WCHAR path[32768];
    BOOL found=snapshot!=INVALID_HANDLE_VALUE && Module32FirstW(snapshot,&module) &&
        !_wcsicmp(module.szModule,L"eu5.exe") && module.modBaseSize==DB67_SIZE_OF_IMAGE &&
        p52_path(NULL,path,32768) && !_wcsicmp(module.szExePath,path);
    if (snapshot!=INVALID_HANDLE_VALUE) CloseHandle(snapshot);
    if (!found || !exact_game_hash()) goto done;
    p52_base=(uintptr_t)module.modBaseAddr;
    if(settings_mode){p52_read_limit=160000u;p52_byte_limit=8u*1024u*1024u;}
    p52_started=GetTickCount();
    IMAGE_DOS_HEADER dos; IMAGE_NT_HEADERS64 nt;
    if (!read_exact(p52_base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew<=0 || dos.e_lfanew>0x10000 ||
        !read_exact(p52_base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) ||
        nt.Signature!=IMAGE_NT_SIGNATURE || nt.FileHeader.Machine!=DB67_PE_MACHINE ||
        nt.FileHeader.TimeDateStamp!=DB67_COFF_TIMESTAMP || nt.OptionalHeader.Magic!=DB67_PE_OPTIONAL_MAGIC ||
        nt.OptionalHeader.SizeOfImage!=DB67_SIZE_OF_IMAGE) goto done;
    if (survey_mode) {
        reason="surface_snapshot";
        if (!r52_surface_survey(&survey)) goto done;
        const R52ObservedSurface *overlay=r52_overlay_candidate(&survey);
        R52OverlayLabels labels;
        r52_overlay_chrome(overlay,&chrome);
        if(r52_overlay_labels(overlay,&labels))overlay_tabs=labels.count;
        SecureZeroMemory(&labels,sizeof(labels));
        r52_survey_buttons(&survey);
        if(content_mode)p52_content_survey(&survey,&body);
        if(content_read)p52_content_check(&survey,&body);
        if(settings_mode)p52_settings_controls(&survey,&settings);
        if(point_mode)p52_settings_point(&survey,&settings);
        if(controls_mode){
            p52_other_controls(&survey,&settings);
            if(!settings.count && s67_discover(&current) && current.menu_context==CONTEXT_MENU &&
               (current.surface.view.state==S67_HIDDEN || current.surface.view.state==S67_ABSENT) &&
               (current.surface.document.state==S67_HIDDEN || current.surface.document.state==S67_ABSENT)){
                RdsScope *proof=rds_begin();
                if(proof){
                    R52ObservedSurface scope={.address=current.menu.panel};
                    BOOL bound=TRUE;
                    static const unsigned ids[]={1,2,6,7,8};
                    for(unsigned i=0;bound && i<sizeof(ids)/sizeof(*ids);++i){
                        uintptr_t button=current.menu.found.button[ids[i]].address;
                        if(button)bound=p52_s_add(&scope,button,10,ids[i],&settings);
                    }
                    settings.stable=rds_finish(proof,bound);
                }
            }
        }
        reason="final_process_identity";
        if (!p52_identity(creation) || !exact_game_hash() || !p52_identity(creation)) goto done;
        okay=TRUE;
        reason="none";
        goto done;
    }
    reason="frontend_discovery";
    if (!s67_discover(&current)) goto done;
    declared=TRUE;
    view=current.surface.view.state;document=current.surface.document.state;
    menu=current.menu_context==CONTEXT_MENU &&
        (view==S67_HIDDEN || view==S67_ABSENT) && (document==S67_HIDDEN || document==S67_ABSENT);
    if (menu) {
        labels_count=current.menu.count;
        menu_metadata=p52_menu_metadata(&current,&supplemental);
        public_buttons_match=r52_public_menu(&current.menu,&public_buttons) &&
            r52_public_menu_matches(&current.menu,&public_buttons);
    }
    if (current.menu_context==CONTEXT_BLOCKED) {
        tester=s67t_read(&current.menu,&dialog);
        phase=s67t_read_phase;expected_count=s67t_context_expected;observed_count=s67t_context_count;
        if (phase==12) context_offset=s67t_context_offset;
        public_buttons_match=tester && r52_public_tester(&current.menu,&dialog,&public_buttons) &&
            r52_public_tester_matches(&dialog,&public_buttons);
        S67TesterBinding binding;
        tester_binding=tester && s67t_binding(&dialog,&binding);
        SecureZeroMemory(&binding,sizeof(binding));
        tester_button=tester && s67t_button_ready(&current.menu,&dialog);
        tester_input=tester && s67t_input_ready();
        tester_material=tester && p52_tester_material(&dialog);
        if(tester && tester_binding){
            const uintptr_t roots[3]={dialog.special[0],dialog.special[1],dialog.text.window};
            geometry=p52_button_geometry(&current.menu,dialog.text.ok_button,roots,dialog.context);
        }
    }
    if (view==S67_SHOWN && document==S67_SHOWN) {
        credits=s67c_load(&current,&content);
        if (credits) lines=content.lines.count;
    }
    if (argc==4 && current.menu_context==CONTEXT_MENU){
        if(menu)action=p52_credits_action(&current,S67_OPEN_CREDITS);
        else if(view==S67_SHOWN && document==S67_SHOWN)action=p52_credits_action(&current,S67_BACK_CREDITS);
    }
    if (credits_route) {
        if((scope_observed=r52_surface_survey(&survey))){
            for(unsigned i=0;i<survey.count;++i){
                const R52ObservedSurface *candidate=&survey.items[i];
                if(candidate->address==current.surface.view.address){
                    view_in_scope=TRUE;
                    view_priority=candidate->matches_priority;
                }
                if(candidate->address==current.surface.document.address){
                    document_in_scope=TRUE;
                    document_priority=candidate->matches_priority;
                }
            }
        }
        if(credits){
            const S67SurfaceNode *surface=&current.surface.view;
            R52PublicScope scope={(uintptr_t)GetModuleHandleW(NULL),surface->context};
            RdsScope *proof=rds_begin();
            PublicButtonList buttons={0};
            if(proof){
                BOOL collected=public_button_collect(r52_public_node,&scope,surface->address,surface->parent,&buttons);
                if(rds_finish(proof,collected) && buttons.count==1 && buttons.composite_count==1 &&
                   buttons.items[0].control==content.layout.back.button &&
                   buttons.items[0].caption==content.layout.back.textbox)credits_composite=TRUE;
            }
        }
    }
    reason="final_process_identity";
    if (!p52_identity(creation) || !exact_game_hash() || !p52_identity(creation)) goto done;
    okay=TRUE;reason="none";
 done:
    if (survey_mode) {
        p52_emit_surface_survey(&survey,&chrome,overlay_tabs,&body,&settings,okay,reason,pid,creation);
        if (p52_process) CloseHandle(p52_process);
        return okay?0:2;
    }
    printf("{\"kind\":\"EU55D52FrontendReaderProbe\",\"identity\":%s,\"reason\":\"%s\","
           "\"pid\":%llu,\"creation\":%llu,\"frontend_discovered\":%s,"
           "\"menu_context\":%u,\"menu_read\":%s,\"public_menu_count\":%u,"
           "\"public_button_scan_count\":%u,\"public_button_scan_matches\":%s,"
           "\"menu_metadata\":%s,\"continue_visible\":%s,\"mods_visible\":%s,\"account_visible\":%s,\"version_checksum_read\":%s,"
           "\"tester_read\":%s,\"tester_ok_binding\":%s,\"tester_binding_phase\":%u,\"tester_phase\":%u,\"tester_expected_count\":%u,\"tester_observed_count\":%u,"
           "\"tester_context_offset\":%u,"
           "\"tester_key_rva\":\"%X\",\"tester_callback_vtable_rva\":\"%X\",\"tester_record_type\":%u,\"tester_registered_type\":%u,"
           "\"tester_button_ready\":%s,\"tester_input_ready\":%s,\"tester_material_ready\":%s,"
           "\"tester_forward_bounds\":%s,\"tester_inverse_rejected\":%s,\"tester_picker_paths\":%u,"
           "\"tester_picker_stage\":%u,\"tester_picker_vtable_rva\":\"%X\",\"tester_picker_plain_phase\":%u,"
           "\"credits_view_state\":%u,\"credits_document_state\":%u,\"credits_read\":%s,\"credits_lines\":%u,"
           "\"credits_operation\":%u,\"credits_target_refusal_stage\":%u,\"credits_action_bound\":%s,"
           "\"credits_action_caption\":%s,\"credits_event_slots\":%s,\"credits_descriptor_checked\":%s,"
           "\"credits_descriptor_reason\":%u,\"credits_descriptor_count\":%u,\"credits_single_plain\":%s,"
           "\"credits_forward_bounds\":%s,\"credits_picker_paths\":%u,\"credits_picker_stage\":%u,"
           "\"credits_picker_vtable_rva\":\"%X\",\"credits_picker_plain_phase\":%u,"
           "\"credits_preflight_checked\":%s,\"credits_preflight_reason\":%u,\"credits_propagation_reason\":%u,"
           "\"credits_press_shape\":%s,\"credits_animation_checked\":%s,\"credits_animation_reason\":%u,"
           "\"credits_hwnd_bound\":%s,\"credits_tls_checked\":%s,\"credits_tls_reason\":%u,"
           "\"credits_tls_context_matches\":%s,\"credits_input_ready\":%s,"
           "\"scope_observed\":%s,\"credits_view_priority\":%s,\"credits_document_priority\":%s,"
           "\"credits_view_in_scope\":%s,\"credits_document_in_scope\":%s,\"credits_composite_match\":%s,"
           "\"reads\":%u,\"bytes\":%u,\"private_payload_reads\":0,\"text_logged\":false,\"game_calls\":0,\"action_ready\":false}\n",
           okay?"true":"false",reason,(unsigned long long)pid,(unsigned long long)creation,okay&&declared?"true":"false",
           okay?current.menu_context:0,okay&&menu?"true":"false",okay?labels_count:0,
           okay?public_buttons.count:0,okay&&public_buttons_match?"true":"false",
           okay&&menu_metadata?"true":"false",okay&&supplemental.continue_visible?"true":"false",
           okay&&supplemental.mods_visible?"true":"false",okay&&supplemental.account_visible?"true":"false",
           okay&&supplemental.version_checksum?"true":"false",
           okay&&tester?"true":"false",okay&&tester_binding?"true":"false",okay?p52_tester_binding_phase:0,okay?phase:0,okay?expected_count:0,okay?observed_count:0,
           okay?context_offset:0,
           okay?p52_tester_key:0,okay?p52_tester_callback:0,okay?p52_tester_type:0,okay?p52_tester_registered:0,
           okay&&tester_button?"true":"false",okay&&tester_input?"true":"false",okay&&tester_material?"true":"false",
           okay&&geometry.forward_bounds?"true":"false",okay&&geometry.inverse_rejected?"true":"false",
           okay?geometry.picker_paths:0,okay?geometry.failed_phase:0,okay?geometry.failed_vtable:0,okay?geometry.plain_phase:0,
           okay?view:0,okay?document:0,okay&&credits?"true":"false",okay?lines:0,
           okay?action.operation:0,okay?action.refusal_stage:0,okay&&action.bound?"true":"false",
           okay&&action.caption_link?"true":"false",okay&&action.event_slots?"true":"false",
           okay&&action.descriptor_checked?"true":"false",okay?action.descriptor_reason:0,
           okay?action.descriptor_count:0,okay&&action.single_plain?"true":"false",
           okay&&action.geometry.forward_bounds?"true":"false",okay?action.geometry.picker_paths:0,
           okay?action.geometry.failed_phase:0,okay?action.geometry.failed_vtable:0,okay?action.geometry.plain_phase:0,
           okay&&action.preflight_checked?"true":"false",okay?action.preflight_reason:0,okay?action.propagation_reason:0,
           okay&&action.press_shape?"true":"false",okay&&action.animation_checked?"true":"false",okay?action.animation_reason:0,
           okay&&action.window_bound?"true":"false",okay&&action.tls_checked?"true":"false",okay?action.tls_reason:0,
           okay&&action.tls_context_matches?"true":"false",okay&&action.input_ready?"true":"false",
           okay&&scope_observed?"true":"false",okay&&view_priority?"true":"false",okay&&document_priority?"true":"false",
           okay&&view_in_scope?"true":"false",okay&&document_in_scope?"true":"false",okay&&credits_composite?"true":"false",
           p52_reads,p52_bytes);
    s67c_clear(&content);
    SecureZeroMemory(&dialog,sizeof(dialog));SecureZeroMemory(&current,sizeof(current));
    if (p52_process) CloseHandle(p52_process);
    return okay?0:2;
}
