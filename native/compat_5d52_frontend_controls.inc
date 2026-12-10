/* Only actions with an exact compiled expression and a receiver owned by
 * the currently presented surface. No catalogue of caption-based clicks. */
static BOOL r52_frontend_control(const R52ObservedSurface *scope,unsigned index,S67Target *out,BOOL require_change) {
    const R52ContentKind kind=r52_content_kind(scope);
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    unsigned wrapper=0,receiver=0;
    if(out->entry_id==S67_ACHIEVEMENT_FILTER && kind==R52_CONTENT_ACHIEVEMENTS){
        R52ChromeShape shape;
        uintptr_t title=0,tabs[R52_OVERLAY_TABS],buttons[R52_OVERLAY_TABS];
        unsigned count=0;
        WCHAR label[MAX_TESTER_TEXT];
        if(index>=2 || !r52_overlay_shape(scope,&shape) ||
           !r52_chrome_sources(&shape,&title,tabs,buttons,&count) || count!=2 ||
           !read_text_field(tabs[index],label) || !label[0] || wcslen(label)>=64)return FALSE;
        out->button=buttons[index];
        out->textbox=tabs[index];
        wcscpy(out->label,label);
        wrapper=index?0x9C5B5E0u:0x9C5B560u;
        receiver=0xCFCB6C8u;
    }else if(out->entry_id==S67_ACHIEVEMENT_CLOSE && kind==R52_CONTENT_ACHIEVEMENTS){
        out->button=r52_achievement_close(scope);
        if(!out->button)return FALSE;
        out->textbox=out->button;
        wcscpy(out->label,L"Zamknij panel");
        wrapper=0x9C5BFB0u;
        receiver=0xCFCB6C8u;
    }else if(out->entry_id==S67_FRONTEND_BACK && (kind==R52_CONTENT_LOAD || kind==R52_CONTENT_RECOMMENDED)){
        R52ContentList list;
        if(!r52_content_list(scope,R52_BODY_OPTIONS,&list) || list.count<3)return FALSE;
        out->textbox=list.items[list.count-1].label;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        out->button=list.items[list.count-1].control;
        WCHAR label[MAX_TESTER_TEXT];
        if(!out->button || !object_name_is(out->button,"back_button") ||
           !read_text_field(out->textbox,label) || !label[0] || wcslen(label)>=64)return FALSE;
        wcscpy(out->label,label);
#else
        uintptr_t parent=out->textbox,vt=0;
        for(unsigned i=0;i<3 && parent!=scope->address;++i){
            if(!read_exact(parent+0xF0,&parent,8) || !parent || !read_exact(parent,&vt,8))return FALSE;
            if(vt==base+DB67_VT_BUTTON_RVA){out->button=parent;break;}
        }
        if(!out->button || !object_name_is(out->button,"back_button") ||
           !s67r_label(out->textbox,"Wstecz",out->label))return FALSE;
#endif
        wrapper=kind==R52_CONTENT_LOAD?0x6B18A10u:0x6B28860u;
        receiver=kind==R52_CONTENT_LOAD?0xCCBAE08u:0xCCBB808u;
    }else return FALSE;
    if(!r52_managed_callback(out,wrapper,UINT32_MAX))return FALSE;
    out->page=r52_settings_model(scope->address,scope->address,out->context_type);
    uintptr_t vt=0;
    if(!out->page || r52_settings_model(out->button,scope->address,out->context_type)!=out->page ||
       !read_exact(out->page,&vt,8) || vt!=base+receiver)return FALSE;
    out->page_index=out->entry_id==S67_FRONTEND_BACK?(unsigned)kind:index;
    if(kind==R52_CONTENT_ACHIEVEMENTS){
        uintptr_t owner=0;
        if(!read_exact(out->page+0x28,&owner,8) || owner!=scope->address)return FALSE;
    }
    if(out->entry_id==S67_ACHIEVEMENT_FILTER){
        if(!read_exact(out->page+0x80,&out->value_before,4) ||
           (out->value_before!=0 && out->value_before!=2) ||
           (require_change && out->value_before==index*2u))return FALSE;
    }
    return TRUE;
}

static BOOL r52_achievement_filter_seen(const S67Request *request) {
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey))return FALSE;
    const R52ObservedSurface *scope=r52_overlay_candidate(&survey);
    if(!scope || scope->address!=request->before.view.address || scope->parent!=request->before.view.parent ||
       scope->owner!=request->before.view.context)return FALSE;
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    S67Target now={.entry_id=S67_ACHIEVEMENT_FILTER};
    R52ContentList list;
    const S67Target *before=&request->target;
    return rds_finish(proof,r52_frontend_control(scope,before->page_index,&now,FALSE) &&
        before->page==now.page && before->button==now.button && before->textbox==now.textbox &&
        before->callback==now.callback && before->expression==now.expression && before->context_type==now.context_type &&
        now.value_before==before->page_index*2u && r52_content_list(scope,R52_BODY_OPTIONS,&list));
}

