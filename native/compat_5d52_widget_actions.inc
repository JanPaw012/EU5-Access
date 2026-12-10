typedef struct R52WidgetAction {
    R52ContentRole role;
    unsigned operation,wrapper,receiver,value_offset;
    BOOL unmanaged;
    const WCHAR *caption;
} R52WidgetAction;

static const R52WidgetAction r52_widget_actions[]={
    {R52_LINE_GROUP,S67_WIDGET_GROUP,0x9C5B010u,0xCFCB9E8u,8u,TRUE,L"Grupa osiągnięć"},
    {R52_LINE_SAVE_GROUP,S67_WIDGET_SAVE_GROUP,0x7C0D4F0u,0xCCBD1F0u,0x8Cu,FALSE,L"Grupa zapisów"},
    {R52_LINE_CARD,S67_WIDGET_SCENARIO,0x6B27B10u,0xCCBB808u,0,FALSE,L"Rekomendowany kraj"},
    {R52_LINE_OUTDATED,S67_WIDGET_OUTDATED,0x6B193B0u,0xCCBAE08u,0x89u,TRUE,L"Ukryj zapisy z innych wersji"}
};

static const R52WidgetAction *r52_widget_action_for(unsigned operation) {
    for(unsigned i=0;i<sizeof(r52_widget_actions)/sizeof(*r52_widget_actions);++i)
        if(r52_widget_actions[i].operation==operation)return &r52_widget_actions[i];
    return NULL;
}

static unsigned r52_widget_operation(const R52ContentLine *item) {
    if(item->control)for(unsigned i=0;i<sizeof(r52_widget_actions)/sizeof(*r52_widget_actions);++i)
        if(r52_widget_actions[i].role==item->role)return r52_widget_actions[i].operation;
    return S67_OPERATION_NONE;
}

static BOOL r52_widget_view_action(unsigned operation) {
    return operation==S67_WIDGET_SAVE_GROUP || operation==S67_WIDGET_SCENARIO || operation==S67_WIDGET_OUTDATED;
}

static BOOL r52_widget_scenario_argument(const S67Target *out) {
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    uintptr_t nested=0,wrapper=0;
    unsigned count=0,kind=0;
    /* A direct Scenario.Self produces one nested call and no arguments
     * to that conversion. A different expression is left inactive. */
    return read_exact(out->expression,&nested,8) && s67r_pointer(nested) &&
        read_exact(out->expression+0x0C,&count,4) && count==1u &&
        read_exact(nested+0xD0,&count,4) && !count &&
        read_exact(nested+0xD4,&kind,4) && (kind==2 || kind==3) &&
        read_exact(nested+0xD8,&wrapper,8) && wrapper==base+0x6B5AFD0u;
}

static BOOL r52_widget_action_line(const R52ObservedSurface *scope,const R52ContentLine *item,
                                   unsigned index,S67Target *out,BOOL require_change) {
    const R52WidgetAction *action=r52_widget_action_for(out->entry_id);
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!action || item->role!=action->role || !item->control || !item->label)return FALSE;
    out->button=item->control;
    out->textbox=item->label;
    out->page_index=index;
    wcscpy(out->label,action->caption);
    BOOL bound=action->unmanaged?r52_unmanaged_expression(out,action->wrapper,UINT32_MAX):
        r52_managed_callback(out,action->wrapper,UINT32_MAX);
    if(!bound)return FALSE;
    uintptr_t owner=item->group?item->group:scope->address,vt=0;
    out->page=r52_settings_model(owner,owner,out->context_type);
    if(!out->page || r52_settings_model(out->button,scope->address,out->context_type)!=out->page ||
       !read_exact(out->page,&vt,8) || vt!=base+action->receiver)return FALSE;
    if(out->entry_id==S67_WIDGET_SCENARIO){
        out->setting=r52_settings_model(out->button,scope->address,out->argument_type);
        unsigned selected=0;
        if(!out->setting || !r52_widget_scenario_argument(out) ||
           !read_exact(out->setting,&vt,8) || vt!=base+0xCA917F8u ||
           !read_exact(out->setting+0x60,&out->value_before,4) ||
           !read_exact(out->page+0x70,&selected,4) ||
           !read_exact(out->page+0x78,&out->previous_value,8))return FALSE;
        return require_change?out->previous_value!=out->setting:
            out->previous_value==out->setting && selected==out->value_before;
    }
    unsigned char value=0;
    if(!read_exact(out->page+action->value_offset,&value,1) || value>1)return FALSE;
    out->value_before=value;
    if(out->entry_id==S67_WIDGET_SAVE_GROUP && require_change && value)return FALSE;
    return TRUE;
}

static BOOL r52_widget_action_target(const R52ObservedSurface *scope,unsigned index,S67Target *out,BOOL require_change) {
    R52ContentList list;
    return r52_content_list(scope,R52_BODY_OPTIONS,&list) && index<list.count &&
        r52_widget_action_line(scope,&list.items[index],index,out,require_change);
}

static BOOL r52_widget_action_seen(const S67Request *request) {
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey))return FALSE;
    const R52ObservedSurface *scope=r52_frontend_candidate(&survey,r52_widget_view_action(request->operation));
    if(!scope || scope->address!=request->before.view.address || scope->parent!=request->before.view.parent ||
       scope->owner!=request->before.view.context)return FALSE;
    const S67Target *before=&request->target;
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    S67Target now={.entry_id=request->operation};
    R52ContentList list;
    BOOL seen=FALSE;
    if(r52_content_list(scope,R52_BODY_OPTIONS,&list)){
        for(unsigned i=0;i<list.count;++i){
            const R52ContentLine *item=&list.items[i];
            if(item->control!=before->button || item->label!=before->textbox)continue;
            if(r52_widget_action_line(scope,item,i,&now,FALSE) && now.page==before->page &&
               now.setting==before->setting && now.context_type==before->context_type &&
               now.callback==before->callback && now.expression==before->expression){
                seen=request->operation==S67_WIDGET_SCENARIO || now.value_before==(before->value_before^1u);
                if(seen && request->operation==S67_WIDGET_SAVE_GROUP){
                    R52ObservedSurface saves={0};
                    seen=item->detail && r52_read_member(scope,item->detail,item->group,&saves) &&
                        saves.state==R52_PRESENTATION_CANDIDATE;
                }
            }
            break;
        }
    }
    return rds_finish(proof,seen);
}
