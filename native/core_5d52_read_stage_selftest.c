#define EU5ACCESS_5D52_READ_SELFTEST
#include "core_5d52_read_stage.c"

static unsigned checks;
#define CHECK(expr) do { ++checks; if (!(expr)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr);return 1;} } while(0)

#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
typedef struct FrontendFixtureWidget {
    uintptr_t memory[0xA80/8];
    uintptr_t children[6];
} FrontendFixtureWidget;

static void frontend_fixture_node(FrontendFixtureWidget *item,FrontendFixtureWidget *parent,unsigned type,
                                  const char *name,uint32_t flags) {
    unsigned char *data=(unsigned char *)item->memory;
    uintptr_t vt=(uintptr_t)GetModuleHandleW(NULL)+type;
    uintptr_t owner=(uintptr_t)0x400000u,up=parent?(uintptr_t)parent->memory:0;
    uintptr_t array=(uintptr_t)item->children;
    const float dimensions[]={1.0f,1.0f};
    memcpy(data,&vt,8);
    memcpy(data+0xD8,&flags,4);
    memcpy(data+0xE0,&owner,8);
    memcpy(data+0xF0,&up,8);
    memcpy(data+0xF8,&array,8);
    memcpy(data+0x110,dimensions,8);
    memcpy(data+0x130,dimensions,8);
    const uint32_t length=(uint32_t)strlen(name);
    if(length<=14){
        memcpy(data+0x198,name,length);
        data[0x1A7]=(unsigned char)length;
    }else{
        const uintptr_t value=(uintptr_t)name;
        const uint32_t capacity=0x80000000u|(length+1u);
        memcpy(data+0x198,&value,8);
        memcpy(data+0x1A0,&length,4);
        memcpy(data+0x1A4,&capacity,4);
    }
    if(parent){
        unsigned char *header=(unsigned char *)parent->memory;
        uint32_t count=0;
        memcpy(&count,header+0x104,4);
        parent->children[count++]=(uintptr_t)item->memory;
        memcpy(header+0x104,&count,4);
    }
}

static BOOL frontend_fixture_collect(R52ContentList *list,R52WidgetContent *visitor) {
    static FrontendFixtureWidget nodes[10];
    ZeroMemory(nodes,sizeof(nodes));
    frontend_fixture_node(&nodes[0],NULL,R52_VBOX,"",0);
    frontend_fixture_node(&nodes[1],&nodes[0],R52_WIDGET,"decoration",0);
    frontend_fixture_node(&nodes[2],&nodes[1],R52_TEXT,"unused_caption",0);
    frontend_fixture_node(&nodes[3],&nodes[0],R52_VBOX,"new_container",0);
    frontend_fixture_node(&nodes[4],&nodes[3],R52_FLOW,"settings_grouping",0);
    frontend_fixture_node(&nodes[5],&nodes[4],R52_ICON,"",0);
    frontend_fixture_node(&nodes[6],&nodes[5],R52_TEXT,"",0);
    frontend_fixture_node(&nodes[7],&nodes[4],R52_FLOW,"",0);
    frontend_fixture_node(&nodes[8],&nodes[7],R52_GRID,"grouping_gridbox",0);
    frontend_fixture_node(&nodes[9],&nodes[8],R52_TEXT,"setting_title",0);
    const R52ObservedSurface body={.address=(uintptr_t)nodes[0].memory,.owner=0x400000u};
    RdsScope *proof=rds_begin();
    return proof && rds_finish(proof,r52_widget_collect(&body,&body,R52_WIDGET_SETTINGS,list,visitor)) &&
        list->count==2 && list->items[0].label==(uintptr_t)nodes[6].memory &&
        list->items[1].label==(uintptr_t)nodes[9].memory && list->items[1].role==R52_LINE_SETTING;
}

static BOOL frontend_fixture_caption(void) {
    FrontendFixtureWidget button={0},label={0},unapplied={0};
    frontend_fixture_node(&button,NULL,R52_BUTTON,"",0);
    frontend_fixture_node(&label,&button,R52_TEXT,"",0);
    frontend_fixture_node(&unapplied,&button,R52_TEXT,"",0);
    unsigned char *string=(unsigned char *)label.memory+DB67_TEXT_STRING_HEADER_OFFSET;
    memcpy(string,"Zamknij",7);
    string[15]=7;
    const uintptr_t preferred=(uintptr_t)unapplied.memory;
    memcpy((unsigned char *)button.memory+DB67_BUTTON_CAPTION_OFFSET,&preferred,8);
    const R52ObservedSurface scope={.owner=0x400000u};
    R52ContentLine line={.role=R52_LINE_BUTTON,.control=(uintptr_t)button.memory};
    line.label=r52_widget_caption(&scope,line.control);
    WCHAR output[MAX_TESTER_SPEECH];
    return line.label==(uintptr_t)label.memory && r52_content_format(&scope,&line,output) && !wcscmp(output,L"Zamknij");
}
#ifdef EU5ACCESS_5D52_ADAPTIVE_READ
static BOOL frontend_fixture_registries(void) {
    FrontendFixtureWidget roots[2][2]={0};
    uintptr_t contexts[2][(0xE0+8)/8]={0};
    uintptr_t registry[DB67_ROOT_SLOTS][2]={0};
    const uintptr_t type=(uintptr_t)GetModuleHandleW(NULL)+R52_TEXT;
    for(unsigned i=0;i<2;++i){
        frontend_fixture_node(&roots[i][0],NULL,R52_TEXT,"_root_",0);
        frontend_fixture_node(&roots[i][1],NULL,R52_TEXT,"_tooltip_root_",0);
        registry[i][0]=(uintptr_t)contexts[i];
        registry[i][1]=1;
        for(unsigned j=0;j<2;++j){
            roots[i][j].memory[0xE0/8]=registry[i][0];
            contexts[i][0xD8/8+j]=(uintptr_t)roots[i][j].memory;
        }
    }
    registry[3][0]=42; /* An unused slot may contain a stale pointer. */
    if(!r52_adaptive_registry_at((uintptr_t)registry,type))return FALSE;
    roots[1][1].memory[0xE0/8]=registry[0][0];
    return !r52_adaptive_registry_at((uintptr_t)registry,type);
}

static BOOL frontend_fixture_empty_dialog(void) {
    FrontendFixtureWidget root={0},tools={0},child={0};
    frontend_fixture_node(&root,NULL,R52_TEXT,"_root_",0);
    frontend_fixture_node(&tools,&root,R52_TEXT,"_tools_dialog_",0);
    Found found={.tool_dialog_count=1};
    found.tool_dialogs[0]=(Candidate){(uintptr_t)tools.memory,(uintptr_t)root.memory,0};
    uintptr_t type=(uintptr_t)GetModuleHandleW(NULL)+R52_TEXT;
    if(tool_dialogs_empty(&found) || !tool_dialogs_state_with_type(&found,0,type))return FALSE;
    frontend_fixture_node(&child,&tools,DB67_VT_WINDOW_RVA,"",0);
    return !tool_dialogs_state_with_type(&found,0,type);
}
#endif
#endif

int main(void) {
#ifdef EU5ACCESS_5D52_ADAPTIVE_READ
    WCHAR test_image[MAX_PATH];
    DWORD image_length=GetEnvironmentVariableW(L"EU5_ADAPTIVE_FIXTURE_EXE",test_image,MAX_PATH);
    CHECK(image_length && image_length<MAX_PATH);
    HANDLE image_file=CreateFileW(test_image,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    CHECK(image_file!=INVALID_HANDLE_VALUE);
    HANDLE image_map=CreateFileMappingW(image_file,NULL,PAGE_READONLY|SEC_IMAGE_NO_EXECUTE,0,0,NULL);
    CHECK(image_map!=NULL);
    const unsigned char *image=MapViewOfFile(image_map,FILE_MAP_READ,0,0,0);
    CHECK(image!=NULL);
    CHECK(r52_adaptive_profile(image,TRUE,&r52_adaptive));
    CHECK(!r52_adaptive.root_table && r52_adaptive.registry_count==3);
    CHECK(r52_adaptive.registries[0]==0xFBE5B28u && r52_adaptive.registries[1]==0xFC16F90u &&
          r52_adaptive.registries[2]==0xFC62AB0u);
    CHECK(r52_reader_rva(DB67_VT_WIDGET_RVA)==0xCF22728u);
    CHECK(r52_reader_rva(DB67_VT_BUTTON_RVA)==0xCD4ADB8u);
    CHECK(r52_reader_type(0xCD4C468u)==DB67_VT_TEXT_RVA);
    CHECK(r52_reader_type(DB67_VT_TEXT_RVA)==0);
    CHECK(r52_reader_rva(123)==UINT32_MAX && r52_reader_type(123)==0);
    CHECK(frontend_fixture_registries());
    CHECK(frontend_fixture_empty_dialog());
    unsigned locales=MENU_LOCALE_POLISH|MENU_LOCALE_ENGLISH;
    for(unsigned id=1;id<MENU_COUNT;++id)locales&=s67r_caption_locales(id,menu_labels_english[id]);
    CHECK(locales==MENU_LOCALE_ENGLISH);
    CHECK(!(locales&s67r_caption_locales(7,"Ustawienia")));
    CHECK(!s67r_caption_locales(8,"Settings"));
    CHECK(s67t_caption_locale(L"Hardware checker",L"The following errors have been found:\n\nVRAM",L"Ok",TRUE)==MENU_LOCALE_ENGLISH);
    CHECK(s67t_caption_locale(L"Hardware checker",L"The following errors have been found:\n\nVRAM",L"OK",TRUE)==MENU_LOCALE_ENGLISH);
    CHECK(!s67t_caption_locale(L"Hardware checker",L"Znaleziono następujące błędy: VRAM",L"Ok",TRUE));
    CHECK(s67t_caption_locale(L"Tester sprzętu",L"Znaleziono następujące błędy: VRAM",L"OK",TRUE)==MENU_LOCALE_POLISH);
    FrontendFixtureWidget text_box={0};
    unsigned char *text_bytes=(unsigned char *)text_box.memory+DB67_TEXT_STRING_HEADER_OFFSET;
    memcpy(text_bytes,"Settings",8);
    text_bytes[15]=8;
    WCHAR label[64];
    CHECK(s67r_label_in_locale((uintptr_t)text_box.memory,"Ustawienia","Settings",label,&locales) &&
          locales==MENU_LOCALE_ENGLISH && !wcscmp(label,L"Settings"));
    CHECK(!s67r_label_in_locale((uintptr_t)text_box.memory,"Osiągnięcia","Achievements",label,&locales) &&
          !locales && !label[0]);
    r52_english=TRUE;
    static Read52State english_state;
    english_state.mode=READ52_MENU;
    english_state.snapshot.menu.count=1;
    english_state.snapshot.menu.order[0]=1;
    wcscpy(english_state.snapshot.labels[1],L"New Game");
    WCHAR spoken[MAX_TESTER_SPEECH];
    CHECK(r52_render(&english_state,NAV_FIRST,spoken) && wcsstr(spoken,L"Main menu. New Game. 1 of 1."));
    r52_english=FALSE;
    ZeroMemory(&r52_adaptive,sizeof(r52_adaptive));
    UnmapViewOfFile(image);
    CloseHandle(image_map);
    CloseHandle(image_file);
#endif
    const unsigned positive[]={VK_UP,VK_DOWN,VK_HOME,VK_END};
    const unsigned negative[]={VK_F12,VK_TAB,VK_SHIFT,VK_SPACE,'A'};
    for (unsigned i=0;i<sizeof(positive)/sizeof(*positive);++i) {
        CHECK(s67_navigation_key(positive[i],FALSE));
        CHECK(s67_navigation_key(positive[i],TRUE));
    }
    for (unsigned i=0;i<sizeof(negative)/sizeof(*negative);++i) {
        CHECK(!s67_navigation_key(negative[i],FALSE));
        CHECK(!s67_navigation_key(negative[i],TRUE));
    }
    CHECK(!s67_navigation_key(VK_RETURN,0));
    CHECK(!s67_navigation_key(VK_ESCAPE,0));
    CHECK(!s67_navigation_key(VK_RETURN,1));
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
    CHECK(s67_navigation_key(VK_RETURN,2));
    CHECK(s67_navigation_key(VK_ESCAPE,1) && s67_navigation_key(VK_ESCAPE,2));
#else
    CHECK(!s67_navigation_key(VK_RETURN,2));
    CHECK(!s67_navigation_key(VK_ESCAPE,1) && !s67_navigation_key(VK_ESCAPE,2));
#endif
    CHECK(!r52_image());
    S67Surface surface={.view={.state=S67_SHOWN},.document={.state=S67_SHOWN}};
    CHECK(r52_menu_or_credits(&surface,FALSE,9)==READ52_CREDITS);
    surface.document.state=S67_HIDDEN;
    CHECK(r52_menu_or_credits(&surface,FALSE,9)==READ52_NONE);
    surface.view.state=S67_HIDDEN;
    CHECK(r52_menu_or_credits(&surface,FALSE,9)==READ52_NONE);
    CHECK(r52_menu_or_credits(&surface,TRUE,9)==READ52_MENU);
    static Read52State state;
    WCHAR output[MAX_TESTER_SPEECH]={0};
    state.mode=READ52_MENU;
    state.snapshot.menu.count=2;
    state.snapshot.menu.order[0]=1;
    state.snapshot.menu.order[1]=8;
    wcscpy(state.snapshot.labels[1],L"Nowa gra");
    wcscpy(state.snapshot.labels[8],L"Twórcy");
    CHECK(r52_render(&state,NAV_FIRST,output) && wcsstr(output,L"Nowa gra") && wcsstr(output,L"1 z 2"));
    CHECK(r52_render(&state,NAV_NEXT,output) && wcsstr(output,L"Twórcy") && wcsstr(output,L"2 z 2"));
#ifdef EU5ACCESS_5D52_MENU_REPAIR
    state.public_trial=TRUE;
    CHECK(r52_render(&state,NAV_FIRST,output) && wcsstr(output,L"Nowa gra"));
    CHECK(r52_menu_open_profile(S67_OPEN_LOAD)->result==R52_CONTENT_LOAD);
    CHECK(r52_menu_open_profile(S67_OPEN_ACHIEVEMENTS)->result==R52_CONTENT_ACHIEVEMENTS);
    CHECK(r52_menu_open_profile(S67_OPEN_SETTINGS)->result==R52_CONTENT_SETTINGS);
    CHECK(!r52_menu_open_profile(1) && !r52_menu_open_profile(8));
    state.public_trial=FALSE;
    state.menu_selection=1;
#endif
    state.snapshot.menu.order[1]=0;
    CHECK(!r52_render(&state,0,output));
    state.mode=READ52_NONE;
    CHECK(!r52_render(&state,NAV_NEXT,output));
    state.mode=READ52_TESTER;
    wcscpy(state.tester.text.message_text,L"Publiczny komunikat testera");
    wcscpy(state.tester.text.button_text,L"OK");
    CHECK(r52_render(&state,NAV_FIRST,output) && wcsstr(output,L"Publiczny komunikat testera"));
    CHECK(r52_render(&state,NAV_LAST,output) && wcsstr(output,L"OK") && !wcsstr(output,L"Enter"));
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
    float centre[2]={0};
    CHECK(s67t_rect_centre((float[]){800,400,80,30},centre) && centre[0]==840 && centre[1]==415);
    CHECK(!s67t_rect_centre((float[]){-800,-400,80,30},centre) && centre[0]==840 && centre[1]==415);
    CHECK(!s67t_rect_centre((float[]){800,400,0,30},centre));
    CHECK(!s67t_rect_centre((float[]){NAN,400,80,30},centre));
    state.ready=TRUE;
    state.tester_actions_ready=TRUE;
    CHECK(r52_render(&state,NAV_FIRST,output) && r52_key_context(&state)==1 && wcsstr(output,L"Escape"));
    CHECK(r52_render(&state,NAV_LAST,output) && r52_key_context(&state)==2 && wcsstr(output,L"Enter"));
    state.mode=READ52_CREDITS;
    CHECK(r52_key_context(&state)==0);
    state.mode=READ52_MENU;
    state.tester_returned=TRUE;
    CHECK(r52_render(&state,NAV_FIRST,output) && wcsstr(output,L"Tester zamknięty. "));
#endif
#ifdef EU5ACCESS_5D52_MENU_VALUES
    S67MenuValues extras={0};
    extras.entries=(MenuEntries){.ids={0,1,MENU_ENTRY_MODS_ID,MENU_ENTRY_SOCIAL_PROFILE_ID,MENU_ENTRY_VERSION_ID,MENU_ENTRY_CHECKSUM_ID},.count=6};
    wcscpy(extras.cont,L"Kontynuuj");wcscpy(extras.account[1],L"Profil spo\x0142" L"eczny");
    wcscpy(extras.version,L"Fixture");wcscpy(extras.checksum,L"1234");
    state.ready=FALSE;
    state.menu_entry_known=FALSE;
    CHECK(r52_format_menu(&state,&extras,NAV_FIRST,output) && state.menu_entry_id==0 && wcsstr(output,L"Kontynuuj"));
    CHECK(wcsstr(output,L"Niedost\x0119" L"pny") && !wcsstr(output,L"Enter"));
    CHECK(r52_format_menu(&state,&extras,NAV_NEXT,output) && state.menu_entry_id==1 && wcsstr(output,L"Nowa gra"));
    CHECK(r52_format_menu(&state,&extras,NAV_LAST,output) && state.menu_entry_id==MENU_ENTRY_CHECKSUM_ID &&
        wcsstr(output,L"1234") && !wcsstr(output,L"Enter"));
    CHECK(!r52_key_context(&state) && !s67_navigation_key(VK_RETURN,0));
#endif
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
    state.public_trial=TRUE;
    state.mode=READ52_TESTER;
    state.tester_selection=1;
    state.tester_actions_ready=TRUE;
    CHECK(r52_key_context(&state)==1 && !r52_public_nominated(&state));
    state.public_buttons.count=1;
    state.public_buttons.items[0]=(PublicButtonPosition){11,12,10};
    state.spoken_button=(PublicButtonPosition){11,12,10};
    CHECK(r52_key_context(&state)==2 && r52_public_nominated(&state));
    state.public_buttons.items[0].caption=13;
    CHECK(r52_key_context(&state)==1 && !r52_public_nominated(&state));
    r52_public_clear(&state);
    CHECK(!r52_public_nominated(&state));
    state.public_buttons.count=2;
    state.public_ids[0]=8;
    state.public_ids[1]=7;
    MenuEntries presented={.ids={0,7,8,MENU_ENTRY_VERSION_ID},.count=4};
    CHECK(r52_public_order(&state,&presented));
    CHECK(presented.ids[0]==0 && presented.ids[1]==8 && presented.ids[2]==7 &&
          presented.ids[3]==MENU_ENTRY_VERSION_ID);
    state.public_buttons.count=1;
    CHECK(!r52_public_order(&state,&presented));
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
    CHECK(s67_navigation_key(VK_RETURN,3) && !s67_navigation_key(VK_ESCAPE,3));
    CHECK(!s67_navigation_key(VK_RETURN,4) && s67_navigation_key(VK_ESCAPE,4));
    CHECK(s67_navigation_key(VK_RETURN,5) && s67_navigation_key(VK_ESCAPE,5));
    state.public_trial=TRUE;
    state.mode=READ52_MENU;
    state.public_surface=READ52_MENU;
    state.menu_entry_known=TRUE;
    state.menu_entry_id=S67_OPEN_CREDITS;
    CHECK(r52_key_context(&state)==3);
    state.menu_entry_id=7;
#ifdef EU5ACCESS_5D52_MENU_REPAIR
    CHECK(r52_key_context(&state)==3);
    state.menu_entry_id=1;
#endif
    CHECK(r52_key_context(&state)==0);
    S67Request route={.operation=S67_OPEN_CREDITS,.before={
        .view={.address=1,.context=4,.state=S67_HIDDEN},
        .document={.address=2,.context=4,.state=S67_HIDDEN}}};
    S67Surface seen=route.before;
    seen.view.state=S67_SHOWN;
    CHECK(!r52_credits_pair_matches(&route,&seen,TRUE));
    seen.document.state=S67_SHOWN;
    CHECK(r52_credits_pair_matches(&route,&seen,TRUE));
    CHECK(!r52_credits_pair_matches(&route,&seen,FALSE));
    seen.document.context=9;
    CHECK(!r52_credits_pair_matches(&route,&seen,TRUE));
    seen.document.context=4;
    route.operation=S67_BACK_CREDITS;
    route.before=seen;
    seen.view.state=seen.document.state=S67_HIDDEN;
    CHECK(r52_credits_pair_matches(&route,&seen,TRUE));
#endif
#ifdef EU5ACCESS_5D52_OVERLAY_NAVIGATION
    R52SurfaceSurvey survey={.count=3,.menu_anchors=1,.selection_complete=TRUE,.competing_input=TRUE};
    survey.items[0]=(R52ObservedSurface){.layer=R52_LAYER_VIEW,.type=DB67_VT_UBER_WIDGET_RVA,
        .name_id=r52_surface_name_id("mainmenu_panel"),.state=R52_PRESENTATION_CANDIDATE,.has_bounds=TRUE};
    survey.items[1]=(R52ObservedSurface){.layer=R52_LAYER_WINDOWS,.type=DB67_VT_WINDOW_RVA,
        .state=R52_PRESENTATION_CANDIDATE,.has_bounds=TRUE};
    survey.items[2]=(R52ObservedSurface){.layer=R52_LAYER_LOADSAVE,.state=R52_PRESENTATION_CANDIDATE};
    CHECK(r52_overlay_candidate(&survey)==&survey.items[1]);
    survey.items[2].has_bounds=TRUE;
    CHECK(!r52_overlay_candidate(&survey));
    survey.items[2].has_bounds=FALSE;
    survey.items[2].matches_priority=TRUE;
    CHECK(!r52_overlay_candidate(&survey));
    survey.items[2].matches_priority=FALSE;
    survey.items[1].state=R52_PRESENTATION_UNKNOWN;
    CHECK(!r52_overlay_candidate(&survey));
    survey.items[1].state=R52_PRESENTATION_CANDIDATE;
    survey.items[0].has_bounds=FALSE;
    CHECK(!r52_overlay_candidate(&survey));

    state.mode=READ52_OVERLAY;
    state.ready=FALSE;
    state.overlay=(R52OverlayLabels){.window=1,.title=L"Ustawienia",.tabs={L"Obraz",L"Dźwięk"},.count=2};
    CHECK(r52_render(&state,NAV_FIRST,output) && wcsstr(output,L"Ustawienia") && wcsstr(output,L"1 z 3"));
    CHECK(r52_render(&state,NAV_NEXT,output) && wcsstr(output,L"Obraz") && wcsstr(output,L"Zakładka"));
    CHECK(r52_render(&state,NAV_LAST,output) && wcsstr(output,L"Dźwięk") && wcsstr(output,L"3 z 3"));
    CHECK(!r52_key_context(&state) && !s67_navigation_key(VK_RETURN,0) && !s67_navigation_key(VK_ESCAPE,0));
#endif
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
    survey.items[0].state=R52_PRESENTATION_HIDDEN;
    survey.items[1].layer=R52_LAYER_VIEW;
    survey.items[1].type=DB67_VT_UBER_WIDGET_RVA;
    survey.items[1].name_id=r52_surface_name_id("mainmenu_load");
    survey.competing_input=FALSE;
    CHECK(r52_frontend_candidate(&survey,TRUE)==&survey.items[1] &&
        r52_content_kind(&survey.items[1])==R52_CONTENT_LOAD);
    CHECK(!r52_overlay_candidate(&survey));
    survey.competing_input=TRUE;
    CHECK(!r52_frontend_candidate(&survey,TRUE));
    survey.competing_input=FALSE;
    survey.items[0].state=R52_PRESENTATION_UNKNOWN;
    CHECK(!r52_frontend_candidate(&survey,TRUE));

    state.frontend=(R52ObservedSurface){.layer=R52_LAYER_WINDOWS,.type=DB67_VT_WINDOW_RVA,
        .name_id=r52_surface_name_id("jomini_settings_window")};
    CHECK(r52_key_context(&state)==S67_FRONTEND_AREAS_CONTEXT && s67_navigation_key(VK_TAB,S67_FRONTEND_AREAS_CONTEXT));
    CHECK(!s67_navigation_key(VK_RETURN,S67_FRONTEND_AREAS_CONTEXT) && !s67_navigation_key(VK_ESCAPE,S67_FRONTEND_AREAS_CONTEXT));
    CHECK(r52_next_frontend_area(R52_CONTENT_SETTINGS,0,NAV_AREA_PREV)==R52_BODY_FOOTER);
    CHECK(r52_next_frontend_area(R52_CONTENT_SETTINGS,R52_BODY_OPTIONS,NAV_AREA_NEXT)==R52_BODY_FOOTER);
    CHECK(r52_next_frontend_area(R52_CONTENT_ACHIEVEMENTS,R52_BODY_OPTIONS,NAV_AREA_NEXT)==0);
    CHECK(r52_content_format(NULL,&(R52ContentLine){.role=R52_LINE_LOAD_LIST},output) && wcsstr(output,L"Brak grup"));
    CHECK(r52_content_format(NULL,&(R52ContentLine){.role=R52_LINE_LOAD_LIST,.number=7},output) && wcsstr(output,L"7"));
    state.mode=READ52_REPLACEMENT;
    CHECK(!r52_key_context(&state) && !s67_navigation_key(VK_TAB,0));
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    state.mode=READ52_OVERLAY;
    state.spoken_settings_control=1;
    CHECK(r52_key_context(&state)==S67_SETTINGS_CLOSE_CONTEXT);
    CHECK(s67_navigation_key(VK_TAB,S67_SETTINGS_CLOSE_CONTEXT) && s67_navigation_key(VK_RETURN,S67_SETTINGS_CLOSE_CONTEXT));
    CHECK(!s67_navigation_key(VK_ESCAPE,S67_SETTINGS_CLOSE_CONTEXT));
    state.spoken_settings_control=0;
    CHECK(r52_key_context(&state)==S67_FRONTEND_AREAS_CONTEXT);
    CHECK(!s67_navigation_key(VK_RETURN,S67_FRONTEND_AREAS_CONTEXT));
    CHECK(s67_settings_action(S67_SETTINGS_TAB) && s67_settings_action(S67_CLOSE_CLEAN_SETTINGS) &&
          !s67_settings_action(S67_OPEN_CREDITS));
    CHECK(s67p_kind((uintptr_t)0x140000000u,(uintptr_t)0x140000000u+S67_PICK_SCROLLBAR_RVA)==1u);
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    S67Target save={.entry_id=S67_SETTINGS_SAVE,.button=1,.textbox=2,.callback=3,.expression=4,.depth=1,.label=L"Zapisz"};
    CHECK(s67_settings_action(S67_SETTINGS_SAVE) && s67_settings_action(S67_SETTINGS_RESTORE));
    CHECK(s67_settings_unmanaged(S67_SETTINGS_SAVE) && !s67_settings_unmanaged(S67_SETTINGS_RESTORE));
    state.spoken_settings_control=1;
    state.spoken_settings_operation=S67_SETTINGS_CHECKBOX;
    state.frontend_area=R52_BODY_OPTIONS;
    CHECK(r52_key_context(&state)==S67_SETTINGS_CHECKBOX_CONTEXT);
    CHECK(s67_navigation_key(VK_SPACE,S67_SETTINGS_CHECKBOX_CONTEXT) &&
          !s67_navigation_key(VK_RETURN,S67_SETTINGS_CHECKBOX_CONTEXT) &&
          !s67_navigation_key(VK_SPACE,S67_SETTINGS_CLOSE_CONTEXT));
    CHECK(s67p_kind(0x140000000u,0x140000000u+S67_PICK_CHECK_RVA)==2u &&
          s67p_kind(0x140000000u,0x140000000u+S67_PICK_GRID_RVA)==1u);
    state.mode=READ52_REPLACEMENT;
    state.spoken_settings_operation=S67_FRONTEND_BACK;
    CHECK(r52_key_context(&state)==S67_FRONTEND_BUTTON_CONTEXT &&
          s67_navigation_key(VK_RETURN,S67_FRONTEND_BUTTON_CONTEXT) &&
          !s67_navigation_key(VK_TAB,S67_FRONTEND_BUTTON_CONTEXT));
    state.spoken_settings_control=0;
    CHECK(!r52_key_context(&state));
    CHECK(!r52_settings_confirmation(&state,&save,100u));
    CHECK(!r52_settings_confirmation(&state,&save,100u));
    CHECK(r52_settings_confirmation(&state,&save,101u) && !state.settings_confirmation_tick);
    CHECK(!r52_settings_confirmation(&state,&save,200u));
    CHECK(!r52_settings_confirmation(&state,&save,200u+R52_SETTINGS_CONFIRM_MS));
    S67Target changed=save;
    ++changed.expression;
    CHECK(!r52_settings_confirmation(&state,&changed,201u+R52_SETTINGS_CONFIRM_MS));
    r52_settings_disarm(&state);
    CHECK(!r52_settings_confirmation(&state,&changed,202u+R52_SETTINGS_CONFIRM_MS));
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    const R52ContentLine group={.role=R52_LINE_GROUP,.control=1};
    const R52ContentLine card={.role=R52_LINE_CARD,.control=1};
    CHECK(r52_widget_operation(&group)==S67_WIDGET_GROUP && r52_widget_operation(&card)==S67_WIDGET_SCENARIO);
    CHECK(r52_widget_action_for(S67_WIDGET_OUTDATED)->unmanaged && !r52_widget_action_for(S67_WIDGET_SCENARIO)->unmanaged);
    CHECK(r52_widget_operation(&(R52ContentLine){.role=R52_LINE_SAVED_GAME,.control=1})==S67_OPERATION_NONE);
    CHECK(r52_widget_operation(&(R52ContentLine){.role=R52_LINE_CARD})==S67_OPERATION_NONE);
    R52ContentList unified_content={0};
    R52WidgetContent visitor={0};
    CHECK(frontend_fixture_collect(&unified_content,&visitor) && visitor.found==R52_WIDGET_SETTINGS);
    CHECK(frontend_fixture_caption());
    uint32_t next_bits=0;
    float next=0;
    CHECK(r52_next_float(0.75f,0.0f,1.0f,0.5f,TRUE,&next_bits));
    memcpy(&next,&next_bits,4);
    CHECK(next==1.0f && !r52_next_float(next,0.0f,1.0f,0.5f,TRUE,&next_bits));
    CHECK(!r52_next_float(0.5f,0.0f,1.0f,0.0f,FALSE,&next_bits));
    CHECK(s67_navigation_key(VK_LEFT,S67_FRONTEND_VALUE_CONTEXT) &&
          s67_navigation_key(VK_RIGHT,S67_FRONTEND_VALUE_CONTEXT) &&
          !s67_navigation_key(VK_LEFT,S67_FRONTEND_AREAS_CONTEXT));
#endif
#endif
#endif
    printf("PASS core_5d52_read_stage checks=%u game_calls=0\n",checks);
    return 0;
}
