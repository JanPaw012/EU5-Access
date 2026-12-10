/* On an unfamiliar executable only the shared public read path is reachable.
 * The player retains ordinary game input for activating its controls. */
static BOOL r52_adaptive_root(uintptr_t root,uintptr_t owner,uintptr_t type,const char *name) {
    uintptr_t actual=0,parent=0,context=0;
    char name_buffer[64];
    return s67r_pointer(root) && read_exact(root,&actual,8) && actual==type &&
        read_exact(root+DB67_WIDGET_PARENT_OFFSET,&parent,8) && !parent &&
        read_exact(root+DB67_WIDGET_CONTEXT_OFFSET,&context,8) && context==owner &&
        s67r_string(root+DB67_WIDGET_NAME_OFFSET,1,name_buffer) && !strcmp(name_buffer,name);
}

static BOOL r52_adaptive_registry_at(uintptr_t at,uintptr_t type) {
    RdsScope *proof=rds_begin();
    if(!proof)return FALSE;
    unsigned char table[DB67_ROOT_SLOTS*DB67_ROOT_RECORD_BYTES];
    uintptr_t previous_owner=0;
    unsigned roots=0;
    BOOL okay=read_exact(at,table,sizeof(table));
    for(unsigned i=0;okay && i<DB67_ROOT_SLOTS;++i){
        uintptr_t owner=0,root=0,tooltip=0;
        okay=gui_root_slot_context(table+i*DB67_ROOT_RECORD_BYTES,&owner);
        if(!okay || !owner)continue;
        okay=roots<2 && owner!=previous_owner &&
            read_exact(owner+DB67_CONTEXT_ROOT_OFFSET,&root,8) &&
            read_exact(owner+DB67_CONTEXT_ROOT_OFFSET+8u,&tooltip,8) &&
            r52_adaptive_root(root,owner,type,"_root_") &&
            r52_adaptive_root(tooltip,owner,type,"_tooltip_root_");
        previous_owner=owner;
        ++roots;
    }
    return rds_finish(proof,okay && roots==2);
}

static BOOL r52_adaptive_bind_registry(void) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),type=base+S67_READ_RVA(DB67_VT_WIDGET_RVA);
    unsigned match=0;
    for(unsigned i=0;i<r52_adaptive.registry_count;++i){
        unsigned rva=r52_adaptive.registries[i];
        if(!r52_adaptive_registry_at(base+rva,type))continue;
        if(match)return FALSE;
        match=rva;
    }
    r52_adaptive.root_table=match;
    return match!=0;
}

static BOOL r52_adaptive_snapshot(Read52State *state,uintptr_t panel,enum Read52Surface mode) {
    RdsScope *proof=rds_begin();
    if(!proof)return FALSE;
    S67Graph *graph=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*graph));
    BOOL okay=graph && s67r_discover(graph) && graph->menu.found.panel.address==panel;
    if(okay){
        graph->menu.root_snapshot=TRUE;
        graph->menu.panel=panel;
        if(mode==READ52_MENU){
            uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
            okay=s67r_panel_for_locales(graph,MENU_LOCALE_ENGLISH|MENU_LOCALE_POLISH) &&
                build_menu_from_found_with_type(&graph->menu,base+S67_READ_RVA(BUTTON_VTABLE_RVA),graph->menu.public_locale);
        }else if(mode==READ52_CREDITS){
            okay=s67r_surface_graph(graph,&state->snapshot.surface) &&
                state->snapshot.surface.view.state==S67_SHOWN && state->snapshot.surface.document.state==S67_SHOWN;
        }
    }
    okay=rds_finish(proof,okay);
    if(okay)state->snapshot.menu=graph->menu;
    if(graph)HeapFree(GetProcessHeap(),0,graph);
    return okay;
}

static BOOL r52_adaptive_menu_labels(Read52State *state) {
    RdsScope *proof=rds_begin();
    if(!proof)return FALSE;
    Menu *menu=&state->snapshot.menu;
    const char *const *captions=menu_public_labels(menu->public_locale);
    BOOL okay=s67r_public_menu_cache(menu) && s67r_tool_dialogs_empty(&menu->found);
    for(unsigned i=0;okay && i<menu->count;++i){
        unsigned id=menu->order[i];
        okay=s67r_label(menu->found.textbox[id].address,captions[id],state->snapshot.labels[id]);
    }
    return rds_finish(proof,okay);
}

static enum Read52Surface r52_adaptive_surface(Read52State *state) {
    R52SurfaceSurvey survey;
    if(!r52_adaptive.root_table && !r52_adaptive_bind_registry())return READ52_NONE;
    if(!r52_surface_survey(&survey) || survey.roots!=2 || survey.menu_anchors!=1 || !survey.selection_complete)return READ52_NONE;
    const uint64_t menu_name=r52_surface_name_id("mainmenu_panel");
    const uint64_t credits_name=r52_surface_name_id("JominiFrontEndCreditsView");
    const uint64_t document_name=r52_surface_name_id("JominiCreditsWindow");
    const R52ObservedSurface *menu=NULL;
    unsigned other=0,credits=0;
    for(unsigned i=0;i<survey.count;++i){
        const R52ObservedSurface *item=&survey.items[i];
        if(item->layer==R52_LAYER_VIEW && item->type==DB67_VT_UBER_WIDGET_RVA && item->name_id==menu_name){
            menu=item;
            continue;
        }
        if(item->state==R52_PRESENTATION_HIDDEN || !item->has_bounds)continue;
        ++other;
        if(item->layer==R52_LAYER_VIEW && item->type==DB67_VT_UBER_WIDGET_RVA &&
           item->state==R52_PRESENTATION_CANDIDATE && (item->name_id==credits_name || item->name_id==document_name))
            ++credits;
    }
    if(!menu)return READ52_NONE;
    if(survey.lone_priority){
        if(r52_adaptive_snapshot(state,menu->address,READ52_TESTER) &&
           s67t_read(&state->snapshot.menu,&state->tester) &&
           state->tester.text.window==survey.items[survey.lone_priority-1].address)return READ52_TESTER;
        return READ52_NONE;
    }
    if(survey.competing_input)return READ52_NONE;
    for(unsigned i=0;i<survey.count;++i)if(survey.items[i].matches_priority)return READ52_NONE;
    const R52ObservedSurface *foreground=r52_overlay_candidate(&survey);
    if(r52_content_kind(foreground)==R52_CONTENT_SETTINGS || r52_content_kind(foreground)==R52_CONTENT_ACHIEVEMENTS){
        if(!r52_overlay_labels(foreground,&state->overlay))return READ52_NONE;
        r52_set_frontend(state,foreground);
        return READ52_OVERLAY;
    }
    foreground=r52_frontend_candidate(&survey,TRUE);
    if(r52_content_kind(foreground)==R52_CONTENT_LOAD || r52_content_kind(foreground)==R52_CONTENT_RECOMMENDED){
        r52_set_frontend(state,foreground);
        return READ52_REPLACEMENT;
    }
    if(menu->state==R52_PRESENTATION_HIDDEN && other==2 && credits==2){
        if(r52_adaptive_snapshot(state,menu->address,READ52_CREDITS))return READ52_CREDITS;
        return READ52_NONE;
    }
    if(other || menu->state!=R52_PRESENTATION_CANDIDATE || !menu->has_bounds)return READ52_NONE;
    if(state->mode==READ52_MENU && state->snapshot.menu.panel==menu->address && r52_adaptive_menu_labels(state))return READ52_MENU;
    return r52_adaptive_snapshot(state,menu->address,READ52_MENU) && r52_adaptive_menu_labels(state)?READ52_MENU:READ52_NONE;
}

static void r52_adaptive_tick(Read52State *state,Speech *speech) {
    HWND foreground=GetForegroundWindow();
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(!r52_focus(foreground) || speech->test()!=0){
        state->window=NULL;
        state->ready=FALSE;
        s67_gate(FALSE,0,NULL);
        return;
    }
    if(state->window!=foreground || state->generation!=generation){
        state->window=foreground;
        state->generation=generation;
        state->ready=FALSE;
        state->updated=0;
        s67_gate(FALSE,0,NULL);
    }
    int direction=state->ready?take_input():0;
    if(!direction && GetTickCount()-state->updated<300u){
        if(state->ready)s67_gate(TRUE,state->mode==READ52_OVERLAY?S67_FRONTEND_AREAS_CONTEXT:0,foreground);
        return;
    }
    state->updated=GetTickCount();
    enum Read52Surface previous=state->mode;
    state->mode=r52_adaptive_surface(state);
    const BOOL was_english=r52_english;
    if(state->mode==READ52_MENU)r52_english=state->snapshot.menu.public_locale==MENU_LOCALE_ENGLISH;
    if(state->mode==READ52_TESTER)r52_english=state->tester.locale==MENU_LOCALE_ENGLISH;
    if(state->mode==READ52_OVERLAY)r52_english=state->overlay.locale==MENU_LOCALE_ENGLISH;
    if(previous!=state->mode || was_english!=r52_english){
        if(previous==READ52_CREDITS)s67c_clear(&state->credits);
        state->ready=FALSE;
        state->menu_selection=0;
        state->tester_selection=0;
        state->overlay_selection=0;
        direction=0;
        s67_gate(FALSE,0,NULL);
    }
    if(state->mode==READ52_NONE){s67_gate(FALSE,0,NULL);return;}
    if(!state->ready || direction){
        WCHAR line[MAX_TESTER_SPEECH];
        if(r52_render(state,direction,line) && r52_speak(state,speech,line)){
            if(!state->ready){
                WCHAR status[96];
                if(swprintf(status,96,L"adaptive_read_ready surface=%u",state->mode)>0)core_status(status);
            }
            state->ready=TRUE;
        }else state->ready=FALSE;
    }
    s67_gate(state->ready && r52_focus(foreground),state->mode==READ52_OVERLAY?S67_FRONTEND_AREAS_CONTEXT:0,foreground);
}
