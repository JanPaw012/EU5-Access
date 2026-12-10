typedef struct R52MenuOpenAction {
    unsigned id,wrapper;
    R52ContentKind result;
} R52MenuOpenAction;

static const R52MenuOpenAction r52_menu_open_actions[]={
    {S67_OPEN_LOAD,0x6B1CCB0u,R52_CONTENT_LOAD},
    {S67_OPEN_ACHIEVEMENTS,0x6B1C560u,R52_CONTENT_ACHIEVEMENTS},
    {S67_OPEN_SETTINGS,0x6B1C4C0u,R52_CONTENT_SETTINGS}
};

static const R52MenuOpenAction *r52_menu_open_profile(unsigned id) {
    for(unsigned i=0;i<sizeof(r52_menu_open_actions)/sizeof(*r52_menu_open_actions);++i)
        if(r52_menu_open_actions[i].id==id)return &r52_menu_open_actions[i];
    return NULL;
}

static const R52ObservedSurface *r52_menu_only(const R52SurfaceSurvey *survey,uintptr_t panel) {
    if(!survey->selection_complete || survey->menu_anchors!=1 || survey->competing_input)return NULL;
    const uint64_t menu_name=r52_surface_name_id("mainmenu_panel");
    const R52ObservedSurface *chosen=NULL;
    for(unsigned i=0;i<survey->count;++i){
        const R52ObservedSurface *item=&survey->items[i];
        if(item->matches_priority)return NULL;
        if(item->state==R52_PRESENTATION_HIDDEN || !item->has_bounds)continue;
        if(item->address!=panel || item->layer!=R52_LAYER_VIEW || item->name_id!=menu_name ||
           item->state!=R52_PRESENTATION_CANDIDATE || chosen)return NULL;
        chosen=item;
    }
    return chosen;
}

static BOOL r52_menu_open_capture(const Menu *menu,unsigned id,S67Target *out) {
    ZeroMemory(out,sizeof(*out));
    const R52MenuOpenAction *action=r52_menu_open_profile(id);
    R52SurfaceSurvey survey;
    if(!action || !menu->found.button[id].address || !menu->found.textbox[id].address || !r52_surface_survey(&survey))
        return FALSE;
    const R52ObservedSurface *visible=r52_menu_only(&survey,menu->panel);
    if(!visible)return FALSE;
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    out->entry_id=id;
    out->button=menu->found.button[id].address;
    out->textbox=menu->found.textbox[id].address;
    out->context=visible->owner;
    BOOL okay=s67r_menu_cache(menu) && tool_dialogs_empty(&menu->found) &&
        s67r_label(out->textbox,label_texts[id],out->label) &&
        read_exact(out->context+0xD8,&out->root,8) && s67r_contexts(menu,out) &&
        s67r_chain(out->button,out->context,out->root,TRUE,out->chain,&out->depth) &&
        r52_managed_callback(out,action->wrapper,983u);
    uintptr_t vt=0;
    if(okay){
        out->page=r52_settings_model(menu->panel,menu->panel,983u);
        okay=out->page && r52_settings_model(out->button,menu->panel,983u)==out->page &&
            read_exact(out->page,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+0xCCBB288u;
    }
    if(!rds_finish(proof,okay)){ZeroMemory(out,sizeof(*out));return FALSE;}
    return TRUE;
}

static BOOL r52_menu_open_current(const S67Request *request,S67Target *out) {
    return r52_menu_open_capture(&request->menu,request->operation,out) &&
        s67r_target_equal(out,&request->target) && out->callback==request->target.callback &&
        out->expression==request->target.expression && out->page==request->target.page;
}

static BOOL r52_menu_open_seen(const S67Request *request) {
    const R52MenuOpenAction *action=r52_menu_open_profile(request->operation);
    R52SurfaceSurvey survey;
    if(!action || !r52_surface_survey(&survey))return FALSE;
    const BOOL replacement=action->result==R52_CONTENT_LOAD;
    const R52ObservedSurface *scope=r52_frontend_candidate(&survey,replacement);
    if(!scope || scope->owner!=request->target.context || r52_content_kind(scope)!=action->result ||
       scope->address==request->menu.panel)return FALSE;
    if(replacement){
        R52ContentList list;
        RdsScope *proof=rds_begin();if(!proof)return FALSE;
        return rds_finish(proof,r52_content_list(scope,R52_BODY_OPTIONS,&list));
    }
    R52OverlayLabels labels;
    return r52_overlay_labels(scope,&labels);
}
