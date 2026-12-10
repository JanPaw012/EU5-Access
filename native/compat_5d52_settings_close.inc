/* Clean close is the real upper-right button. Admit it only alongside the
 * game's "Zamknij" footer and its disabled "Odrzuć" control. */
static BOOL r52_settings_close_button(const R52ObservedSurface *scope,uintptr_t *button,uintptr_t *status) {
    static const R52ContentStep close[]={{1,R52_WIDGET,NULL},{1,R52_BUTTON,NULL}};
    R52ContentList footer;
    WCHAR label[64];
    if(r52_content_kind(scope)!=R52_CONTENT_SETTINGS ||
       !r52_content_list(scope,R52_BODY_FOOTER,&footer) || footer.count!=2 ||
       !s67r_label(footer.items[1].label,"Zamknij",label))return FALSE;
    uintptr_t restore=footer.items[0].control;
    uint32_t flags=0;
    if(!restore || !read_exact(restore+DB67_WIDGET_FLAGS_OFFSET,&flags,4) || !(flags&2u))return FALSE;
    *status=footer.items[1].label;
    *button=R52_PATH(scope,scope->address,close);
    return *button!=0;
}

/* The evaluator follows a widget's data redirect before physical ancestry.
 * The measured page records carry an already supplied pointer (tag 1). */
static uintptr_t r52_settings_model(uintptr_t button,uintptr_t window,unsigned type) {
    for(unsigned depth=0;depth<16;++depth){
        uintptr_t data=0,parent=0,redirect=0;
        if(!read_exact(button+0xE8,&data,8) || !read_exact(button+0xF0,&parent,8))return 0;
        if(data){
            uintptr_t records=0,model=0;uint32_t count=0,capacity=0;
            if(!s67r_pointer(data) || !read_exact(data+0x110,&redirect,8) || (redirect && redirect!=parent) ||
               !read_exact(data+0x90,&records,8) || !read_exact(data+0x98,&capacity,4) ||
               !read_exact(data+0x9C,&count,4) || count>32 || count>capacity ||
               (count && !s67r_pointer(records)))return 0;
            for(unsigned i=0;i<count;++i){
                uintptr_t record=records+(uintptr_t)i*64u;
                uint32_t id=0;unsigned char tag=0;
                if(!read_exact(record+0x38,&id,4))return 0;
                if(id!=type)continue;
                if(model || !read_exact(record+0x30,&tag,1) || tag!=1 ||
                   !read_exact(record,&model,8) || !s67r_pointer(model))return 0;
            }
            if(model)return model;
        }
        if(button==window || !parent || !linked_child(parent,button))return 0;
        button=parent;
    }
    return 0;
}

static uintptr_t r52_settings_window_model(const R52ObservedSurface *scope) {
    uintptr_t model=r52_settings_model(scope->address,scope->address,1599),owner=0,vt=0;
    return model && read_exact(model,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+0xCEF3768u &&
        read_exact(model+0x28,&owner,8) && owner==scope->address?model:0;
}

static BOOL r52_settings_pages(const R52ObservedSurface *scope,unsigned selected,S67Target *target) {
    R52ChromeShape shape;
    uintptr_t title=0,tabs[R52_OVERLAY_TABS],buttons[R52_OVERLAY_TABS],owners[7]={0};
    unsigned count=0,active=0;
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(selected>=7 || r52_content_kind(scope)!=R52_CONTENT_SETTINGS ||
       !r52_overlay_shape(scope,&shape) || !r52_chrome_sources(&shape,&title,tabs,buttons,&count) || count!=7)return FALSE;
    uintptr_t window_model=r52_settings_window_model(scope),vt=0;
    if(!window_model)return FALSE;
    for(unsigned i=0;i<count;++i){
        uintptr_t owner=0;
        unsigned char current=0;
        owners[i]=r52_settings_model(buttons[i],scope->address,1598);
        if(!owners[i] || !read_exact(owners[i],&vt,8) || vt!=base+0xCEF4A88u ||
           !read_exact(owners[i]+8,&owner,8) || owner!=window_model ||
           !read_exact(owners[i]+0x40,&current,1) || current>1)return FALSE;
        for(unsigned j=0;j<i;++j)if(owners[j]==owners[i])return FALSE;
        if(current){++active;target->previous_page=owners[i];}
    }
    if(active!=1)return FALSE;
    WCHAR name[MAX_TESTER_TEXT];
    if(!read_text_field(tabs[selected],name) || wcslen(name)>=64)return FALSE;
    wcscpy(target->label,name);
    target->button=buttons[selected];target->textbox=tabs[selected];
    target->page=owners[selected];target->page_index=selected;
    return TRUE;
}

static BOOL r52_settings_expression(S67Target *out,uintptr_t callback,unsigned vt_rva,unsigned invoke_rva,
                                    unsigned wrapper_rva,unsigned type) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,method=0,owner=0,inputs=0,wrapper=0;
    uint32_t count=0;
    if(!s67r_pointer(callback) || !read_exact(callback,&vt,8) || vt!=base+vt_rva ||
       !read_exact(vt+0x10,&method,8) || method!=base+invoke_rva ||
       !read_exact(callback+8,&owner,8) || owner!=out->button ||
       !read_exact(callback+0x10,&out->expression,8) || !s67r_pointer(out->expression) ||
       !read_exact(out->expression+0x474,&count,4) || count!=(type?
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
           (out->entry_id==S67_WIDGET_SCENARIO?2u:1u)
#else
           1u
#endif
           :0u) ||
       (type && (!read_exact(out->expression+0x468,&inputs,8) || !s67r_pointer(inputs) ||
                 !read_exact(inputs,&count,4) ||
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
                 (type==UINT32_MAX?(!count || count>=4096u):count!=type)
#else
                 count!=type
#endif
       )) ||
       !read_exact(out->expression+0x31C,&count,4) || count!=3 ||
       !read_exact(out->expression+0x320,&wrapper,8) || wrapper!=base+wrapper_rva)return FALSE;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(type==UINT32_MAX && !read_exact(inputs,&out->context_type,4))return FALSE;
#endif
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(out->entry_id==S67_WIDGET_SCENARIO){
        out->argument_type=out->context_type;
        if(!read_exact(inputs+8,&out->context_type,4) || !out->context_type ||
           out->context_type>=4096u || out->context_type==out->argument_type)return FALSE;
    }
#endif
    out->callback=callback;
    return TRUE;
}

static BOOL r52_managed_callback(S67Target *out,unsigned wrapper,unsigned type) {
    uintptr_t list=0,callbacks=0,callback=0;
    uint32_t count=0,codes[3],enabled=0,additional=0;
    unsigned char tag=0;
    uintptr_t side=0,global=0;
    return s67r_model(out) && read_exact(out->button+0xA00,&list,8) && s67r_pointer(list) &&
        read_exact(out->button+0xA0C,&count,4) && count==1 && read_exact(list+0x268,&tag,1) && !tag &&
        read_exact(list+0xB4,codes,sizeof(codes)) && !codes[0] && !codes[1] && !codes[2] &&
        read_exact(list+0xD0,&enabled,4) && (enabled&1u) &&
        read_exact(list+0xC0,&side,8) && !side && read_exact(list+0xC8,&global,8) && !global &&
        read_exact(list+0x2C,&additional,4) && !additional &&
        read_exact(list,&callbacks,8) && s67r_pointer(callbacks) && read_exact(list+12,&count,4) && count==1 &&
        read_exact(callbacks+0x40,&callback,8) &&
        r52_settings_expression(out,callback,0xCD3D088u,0x7403000u,wrapper,type);
}

static BOOL r52_settings_callback(S67Target *out) {
    BOOL tab=out->entry_id==S67_SETTINGS_TAB;
    BOOL restore=out->entry_id==S67_SETTINGS_RESTORE;
    return r52_managed_callback(out,tab?0x8F36FB0u:restore?0x8F375D0u:0x1B2D80u,tab?1598u:restore?1599u:0u);
}

#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
#include "compat_5d52_settings_edit.inc"
#include "compat_5d52_frontend_controls.inc"
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
#include "compat_5d52_widget_actions.inc"
#include "compat_5d52_value_actions.inc"
#endif
#endif

static BOOL r52_settings_capture(const Menu *menu,const R52ObservedSurface *scope,unsigned operation,
                                 unsigned index,S67Target *target) {
    ZeroMemory(target,sizeof(*target));
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    target->entry_id=operation;
    target->context=scope->owner;
    uintptr_t special=0,owner=0;
    BOOL okay=FALSE;
    switch(operation){
    case S67_SETTINGS_TAB:
        okay=r52_settings_pages(scope,index,target) && target->page!=target->previous_page;break;
    case S67_CLOSE_CLEAN_SETTINGS:
        okay=r52_settings_close_button(scope,&target->button,&target->textbox);break;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    case S67_SETTINGS_RESTORE:
    case S67_SETTINGS_SAVE:
        okay=r52_settings_footer_target(scope,operation,target);break;
    case S67_SETTINGS_CHECKBOX:
        okay=r52_settings_checkbox_target(scope,index,target);break;
    case S67_ACHIEVEMENT_FILTER:
    case S67_ACHIEVEMENT_CLOSE:
    case S67_FRONTEND_BACK:
        okay=r52_frontend_control(scope,index,target,TRUE);break;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    case S67_WIDGET_GROUP:
    case S67_WIDGET_SAVE_GROUP:
    case S67_WIDGET_SCENARIO:
    case S67_WIDGET_OUTDATED:
        okay=r52_widget_action_target(scope,index,target,TRUE);break;
    case S67_WIDGET_VALUE_PREV:
    case S67_WIDGET_VALUE_NEXT:
        okay=r52_adjust_target(scope,index,target,TRUE);break;
#endif
#endif
    }
    okay=okay && s67r_roots(menu) && tool_dialogs_empty(&menu->found);
    for(unsigned i=0;okay && i<2;++i){
        if(!s67r_tooltip_root(menu,i,&special,&owner)){okay=FALSE;break;}
        if(owner==target->context){target->root=menu->found.tool_dialogs[i].parent;target->special=special;}
    }
    if(okay)okay=target->root && s67r_chain(target->button,target->context,target->root,TRUE,target->chain,&target->depth);
    if(okay){
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        if(r52_widget_action_for(operation) || s67_widget_value_action(operation))
            okay=target->callback && target->expression;
        else
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        if(s67_settings_unmanaged(operation))okay=r52_settings_unmanaged_binding(target);
        else if(operation==S67_ACHIEVEMENT_FILTER || operation==S67_FRONTEND_BACK || operation==S67_ACHIEVEMENT_CLOSE)
            okay=target->callback && target->expression;
        else
#endif
        okay=r52_settings_callback(target);
    }
    if(okay && operation==S67_CLOSE_CLEAN_SETTINGS)wcscpy(target->label,L"Zamknij panel");
    if(!rds_finish(proof,okay)){ZeroMemory(target,sizeof(*target));return FALSE;}
    return TRUE;
}

static BOOL r52_settings_target_current(const S67Request *request,S67Target *out) {
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey))return FALSE;
    const R52ObservedSurface *scope=r52_overlay_candidate(&survey);
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(request->operation==S67_FRONTEND_BACK)scope=r52_frontend_candidate(&survey,TRUE);
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(r52_widget_view_action(request->operation))scope=r52_frontend_candidate(&survey,TRUE);
#endif
#endif
    return scope && scope->address==request->before.view.address && scope->parent==request->before.view.parent &&
        scope->owner==request->before.view.context &&
        r52_settings_capture(&request->menu,scope,request->operation,request->target.page_index,out) &&
        s67r_target_equal(out,&request->target) && out->callback==request->target.callback &&
        out->expression==request->target.expression && out->page==request->target.page &&
        out->previous_page==request->target.previous_page
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        && out->setting==request->target.setting && out->value_before==request->target.value_before &&
           out->context_type==request->target.context_type
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        && out->previous_value==request->target.previous_value && out->argument_type==request->target.argument_type &&
           out->expected_value==request->target.expected_value
#endif
#endif
        ;
}

static BOOL r52_settings_tab_seen(const S67Request *request) {
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey))return FALSE;
    const R52ObservedSurface *scope=r52_overlay_candidate(&survey);
    if(!scope || scope->address!=request->before.view.address || scope->parent!=request->before.view.parent ||
       scope->owner!=request->before.view.context)return FALSE;
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    S67Target current={0};
    return rds_finish(proof,r52_settings_pages(scope,request->target.page_index,&current) &&
        current.page==request->target.page && current.previous_page==request->target.page &&
        !wcscmp(current.label,request->target.label));
}

static BOOL r52_frontend_menu_seen(const S67Request *request,R52ContentKind kind,BOOL allow_absent) {
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey) || !survey.selection_complete || survey.menu_anchors!=1 ||
       (allow_absent && survey.competing_input))return FALSE;
    BOOL menu_shown=FALSE,window_hidden=allow_absent;
    const uint64_t menu_name=r52_surface_name_id("mainmenu_panel");
    for(unsigned i=0;i<survey.count;++i){
        const R52ObservedSurface *item=&survey.items[i];
        if(item->matches_priority)return FALSE;
        if(item->address==request->before.view.address){
            if(item->parent!=request->before.view.parent || item->owner!=request->before.view.context ||
               r52_content_kind(item)!=kind || item->state!=R52_PRESENTATION_HIDDEN)return FALSE;
            window_hidden=TRUE;
        }
        if(item->state==R52_PRESENTATION_HIDDEN || !item->has_bounds)continue;
        if(item->address!=request->menu.panel || item->layer!=R52_LAYER_VIEW || item->name_id!=menu_name ||
           item->state!=R52_PRESENTATION_CANDIDATE)return FALSE;
        menu_shown=TRUE;
    }
    WCHAR labels[MENU_COUNT][64];
    return menu_shown && window_hidden && s67_read_menu(&request->menu,labels)==CONTEXT_MENU;
}

static BOOL r52_settings_close_seen(const S67Request *request) {
    return r52_frontend_menu_seen(request,R52_CONTENT_SETTINGS,FALSE);
}

#ifdef EU5ACCESS_5D52_MENU_REPAIR
#include "compat_5d52_menu_open.inc"
#endif
