/* The route owns the allowed content subtree. The same document collector
 * can then work with exact child paths for the public widget families. */
typedef enum R52ContentKind {
    R52_CONTENT_NONE, R52_CONTENT_SETTINGS, R52_CONTENT_ACHIEVEMENTS,
    R52_CONTENT_LOAD, R52_CONTENT_RECOMMENDED
} R52ContentKind;

static R52ContentKind r52_content_kind(const R52ObservedSurface *surface) {
    if(!surface)return R52_CONTENT_NONE;
    if(surface->layer==R52_LAYER_WINDOWS && surface->type==DB67_VT_WINDOW_RVA){
        if(surface->name_id==r52_surface_name_id("jomini_settings_window"))return R52_CONTENT_SETTINGS;
        if(surface->name_id==r52_surface_name_id("achievements_window"))return R52_CONTENT_ACHIEVEMENTS;
    }
    if(surface->layer==R52_LAYER_VIEW && surface->type==DB67_VT_UBER_WIDGET_RVA){
        if(surface->name_id==r52_surface_name_id("mainmenu_load"))return R52_CONTENT_LOAD;
        if(surface->name_id==r52_surface_name_id("mainmenu_single_player"))return R52_CONTENT_RECOMMENDED;
    }
    return R52_CONTENT_NONE;
}

static BOOL r52_read_member(const R52ObservedSurface *scope,uintptr_t address,uintptr_t parent,
                            R52ObservedSurface *out) {
    char name[64];
    return r52_observe_window((uintptr_t)GetModuleHandleW(NULL),address,parent,scope->owner,out,name);
}

static BOOL r52_content_surface_current(const R52ObservedSurface *surface) {
    R52ObservedSurface now={0};
    return r52_read_member(surface,surface->address,surface->parent,&now) &&
        now.state==R52_PRESENTATION_CANDIDATE && now.has_bounds && now.type==surface->type &&
        now.name_id==surface->name_id && linked_child(surface->parent,surface->address);
}

static BOOL r52_content_root(const R52ObservedSurface *surface,R52ObservedSurface *root) {
    R52ContentKind kind=r52_content_kind(surface);
    if(!kind || !r52_content_surface_current(surface))return FALSE;
    *root=*surface;
    if(kind==R52_CONTENT_LOAD || kind==R52_CONTENT_RECOMMENDED)return TRUE;
    /* The shared window shell begins with header, tabs and body in that order. */
    uintptr_t children[256];uint32_t count=0;
    if(!gui_tree_children(surface->address,children,&count) || count!=2)return FALSE;
    R52ObservedSurface shell={0};
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    for(unsigned i=0;i<count;++i){
        R52ObservedSurface next={0};
        if(!r52_read_member(surface,children[i],surface->address,&next))return FALSE;
        if(next.type!=DB67_VT_VBOX_RVA || next.state!=R52_PRESENTATION_CANDIDATE)continue;
        if(shell.address)return FALSE;
        shell=next;
    }
    if(!shell.address || !gui_tree_children(shell.address,children,&count) || count!=3)return FALSE;
#else
    unsigned index=kind==R52_CONTENT_SETTINGS?0:1;
    if(!r52_read_member(surface,children[index],surface->address,&shell) ||
       shell.type!=DB67_VT_VBOX_RVA || shell.state!=R52_PRESENTATION_CANDIDATE ||
       !gui_tree_children(shell.address,children,&count) || count!=3)return FALSE;
#endif
    return r52_read_member(surface,children[2],shell.address,root) &&
        root->type==DB67_VT_VBOX_RVA && root->state==R52_PRESENTATION_CANDIDATE;
}

typedef struct R52ContentStep { unsigned index,type; const char *name; } R52ContentStep;
#define R52_WIDGET DB67_VT_UBER_WIDGET_RVA
#define R52_VBOX DB67_VT_VBOX_RVA
#define R52_HBOX DB67_VT_HBOX_RVA
#define R52_SCROLL DB67_VT_SCROLL_RVA
#define R52_BUTTON DB67_VT_BUTTON_RVA
#define R52_TEXT DB67_VT_TEXT_RVA
#define R52_GRID 0xCBB4418u
#define R52_FLOW 0xD059638u
#define R52_ICON 0xCD412B8u

static BOOL r52_content_child(const R52ObservedSurface *scope,uintptr_t parent,R52ContentStep step,
                              R52ObservedSurface *out) {
    uintptr_t children[256];uint32_t count=0;
    return gui_tree_children(parent,children,&count) && step.index<count &&
        r52_read_member(scope,children[step.index],parent,out) &&
        (!step.type || out->type==step.type) && (!step.name || out->name_id==r52_surface_name_id(step.name));
}

static uintptr_t r52_content_path(const R52ObservedSurface *scope,uintptr_t parent,
                                 const R52ContentStep *steps,unsigned count) {
    for(unsigned i=0;i<count;++i){
        R52ObservedSurface child={0};
        if(!r52_content_child(scope,parent,steps[i],&child) || child.state!=R52_PRESENTATION_CANDIDATE)return 0;
        if(child.type==R52_TEXT && !child.has_bounds)return 0;
        parent=child.address;
    }
    return parent;
}
#define R52_PATH(scope,parent,path) r52_content_path(scope,parent,path,sizeof(path)/sizeof(*(path)))

typedef enum R52ContentRole {
    R52_LINE_TEXT, R52_LINE_SETTING, R52_LINE_ACHIEVEMENT, R52_LINE_LOAD,
    R52_LINE_LOAD_LIST, R52_LINE_RECOMMENDED, R52_LINE_ACHIEVEMENTS_EMPTY,
    R52_LINE_ACHIEVEMENTS_CLOSE, R52_LINE_GROUP, R52_LINE_CARD, R52_LINE_SAVE_GROUP,
    R52_LINE_SAVED_GAME, R52_LINE_OUTDATED, R52_LINE_BUTTON
} R52ContentRole;
enum { R52_BODY_OPTIONS=1,R52_BODY_FOOTER=2,R52_BODY_LIMIT=512 };
typedef struct R52ContentLine {
    uintptr_t label,detail;
    R52ContentRole role;
    unsigned number;
    uintptr_t control;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    uintptr_t group;
#endif
} R52ContentLine;
typedef struct R52ContentList {
    R52ContentLine items[R52_BODY_LIMIT];
    unsigned count;
} R52ContentList;

static BOOL r52_content_add(R52ContentList *list,R52ContentLine line) {
    if(list->count==R52_BODY_LIMIT)return FALSE;
    list->items[list->count++]=line;
    return TRUE;
}

#ifndef EU5ACCESS_5D52_UNIFIED_FRONTEND
static BOOL r52_settings_lines(const R52ObservedSurface *scope,uintptr_t body,unsigned area,R52ContentList *list) {
    static const R52ContentStep groups_path[]={{1,R52_SCROLL,NULL},{0,R52_WIDGET,NULL},{0,R52_GRID,"settings"}};
    static const R52ContentStep group_title[]={{0,R52_ICON,NULL},{0,R52_TEXT,NULL}};
    static const R52ContentStep group_grid[]={{1,R52_FLOW,NULL},{0,R52_GRID,"grouping_gridbox"}};
    static const R52ContentStep discard[]={{3,R52_HBOX,NULL},{0,R52_BUTTON,NULL},{0,R52_TEXT,NULL}};
    static const R52ContentStep apply[]={{3,R52_HBOX,NULL},{2,R52_BUTTON,NULL},{0,R52_TEXT,NULL}};
    if(area==R52_BODY_FOOTER){
        uintptr_t first=R52_PATH(scope,body,discard),last=R52_PATH(scope,body,apply);
        uintptr_t first_button=0,last_button=0;
        return first && last && read_exact(first+DB67_WIDGET_PARENT_OFFSET,&first_button,8) &&
            read_exact(last+DB67_WIDGET_PARENT_OFFSET,&last_button,8) &&
            r52_content_add(list,(R52ContentLine){.label=first,.role=R52_LINE_BUTTON,.control=first_button}) &&
            r52_content_add(list,(R52ContentLine){.label=last,.role=R52_LINE_BUTTON,.control=last_button});
    }
    uintptr_t groups=R52_PATH(scope,body,groups_path),group_children[256];
    uint32_t count=0;
    if(!groups || !gui_tree_children(groups,group_children,&count) || count>32)return FALSE;
    for(unsigned i=0;i<count;++i){
        R52ObservedSurface group={0};
        if(!r52_read_member(scope,group_children[i],groups,&group) || group.type!=R52_FLOW ||
           group.name_id!=r52_surface_name_id("settings_grouping"))return FALSE;
        if(group.state==R52_PRESENTATION_HIDDEN)continue;
        if(group.state!=R52_PRESENTATION_CANDIDATE)return FALSE;
        uintptr_t title=R52_PATH(scope,group.address,group_title),grid=R52_PATH(scope,group.address,group_grid);
        uintptr_t children[256];uint32_t rows=0;
        if(!title || !grid || !r52_content_add(list,(R52ContentLine){.label=title}) ||
           !gui_tree_children(grid,children,&rows))return FALSE;
        for(unsigned j=0;j<rows;++j){
            uintptr_t vt=0;
            if(!read_exact(children[j],&vt,8))return FALSE;
            if(vt!=(uintptr_t)GetModuleHandleW(NULL)+R52_TEXT || !object_name_is(children[j],"setting_title"))continue;
            R52ObservedSurface option={0};
            if(!r52_read_member(scope,children[j],grid,&option))return FALSE;
            if(option.state==R52_PRESENTATION_HIDDEN)continue;
            if(option.state!=R52_PRESENTATION_CANDIDATE)return FALSE;
            if(!r52_content_add(list,(R52ContentLine){.label=option.address,
                .detail=j+1<rows?children[j+1]:0,.role=R52_LINE_SETTING}))return FALSE;
        }
    }
    return list->count!=0;
}

#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
static uintptr_t r52_achievement_close(const R52ObservedSurface *scope) {
    static const R52ContentStep close[]={{0,R52_WIDGET,NULL},{1,R52_BUTTON,NULL}};
    return R52_PATH(scope,scope->address,close);
}
#endif

static BOOL r52_achievement_lines(const R52ObservedSurface *scope,uintptr_t body,R52ContentList *list) {
    static const R52ContentStep groups_path[]={{0,R52_SCROLL,NULL},{0,R52_WIDGET,NULL},{0,R52_VBOX,NULL},{0,R52_VBOX,NULL}};
    static const R52ContentStep group_header[]={{0,R52_VBOX,NULL},{0,R52_WIDGET,NULL},{0,R52_HBOX,NULL}};
    static const R52ContentStep group_title[]={{2,R52_TEXT,NULL}};
    static const R52ContentStep group_counter[]={{4,R52_HBOX,NULL},{1,R52_TEXT,NULL}};
    static const R52ContentStep rows_path[]={{0,R52_VBOX,NULL}};
    uintptr_t groups=R52_PATH(scope,body,groups_path),children[256];uint32_t count=0;
    if(!groups || !gui_tree_children(groups,children,&count) || count>5)return FALSE;
    for(unsigned i=0;i<count;++i){
        R52ObservedSurface group={0},column={0},display={0};
        if(!r52_read_member(scope,children[i],groups,&group) || group.type!=R52_HBOX)return FALSE;
        if(group.state==R52_PRESENTATION_HIDDEN)continue;
        if(group.state!=R52_PRESENTATION_CANDIDATE)return FALSE;
        uintptr_t header=R52_PATH(scope,group.address,group_header);
        uintptr_t title=header?R52_PATH(scope,header,group_title):0;
        uintptr_t counter=header?R52_PATH(scope,header,group_counter):0;
        if(!title || !counter || !r52_content_add(list,(R52ContentLine){.label=title,.detail=counter}) ||
           !r52_content_child(scope,group.address,(R52ContentStep){0,R52_VBOX,NULL},&column) ||
           !r52_content_child(scope,column.address,(R52ContentStep){1,R52_VBOX,NULL},&display))return FALSE;
        if(display.state==R52_PRESENTATION_HIDDEN)continue;
        if(display.state!=R52_PRESENTATION_CANDIDATE)return FALSE;
        uintptr_t rows=R52_PATH(scope,display.address,rows_path),entries[256];uint32_t row_count=0;
        if(!rows || !gui_tree_children(rows,entries,&row_count))return FALSE;
        for(unsigned j=0;j<row_count;++j)
            if(!r52_content_add(list,(R52ContentLine){.label=entries[j],.detail=rows,.role=R52_LINE_ACHIEVEMENT}))return FALSE;
    }
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(!list->count && !r52_content_add(list,(R52ContentLine){.role=R52_LINE_ACHIEVEMENTS_EMPTY}))return FALSE;
    uintptr_t close=r52_achievement_close(scope);
    if(close && !r52_content_add(list,(R52ContentLine){.label=close,.role=R52_LINE_ACHIEVEMENTS_CLOSE}))return FALSE;
#endif
    return list->count!=0;
}

static BOOL r52_replacement_lines(const R52ObservedSurface *scope,uintptr_t view,R52ContentKind kind,R52ContentList *list) {
    static const R52ContentStep load_list[]={{2,R52_WIDGET,NULL},{3,R52_VBOX,NULL},
        {1,R52_WIDGET,"load_window_container"},{0,R52_WIDGET,"mainmenu_load_window"},
        {0,R52_SCROLL,NULL},{0,R52_WIDGET,NULL},{0,R52_VBOX,"savegame_grid"},{0,R52_VBOX,NULL}};
    static const R52ContentStep load_back[]={{2,R52_WIDGET,NULL},{3,R52_VBOX,NULL},{2,R52_WIDGET,NULL},
        {0,R52_VBOX,NULL},{0,R52_BUTTON,"back_button"},{0,R52_TEXT,NULL}};
    static const R52ContentStep cards_text[]={{0,R52_BUTTON,NULL},{1,R52_WIDGET,NULL},{0,R52_VBOX,NULL},{2,R52_VBOX,NULL}};
    static const R52ContentStep country[]={{1,R52_TEXT,NULL}},style[]={{2,R52_TEXT,NULL}};
    static const R52ContentStep recommended_back[]={{12,R52_WIDGET,NULL},{0,R52_VBOX,NULL},{0,R52_WIDGET,NULL},
        {0,R52_HBOX,NULL},{0,R52_BUTTON,"back_button"},{1,R52_TEXT,NULL}};
    uintptr_t back;
    if(kind==R52_CONTENT_LOAD){
        uintptr_t rows=R52_PATH(scope,view,load_list),children[256];uint32_t count=0;
        if(!rows || !gui_tree_children(rows,children,&count) ||
           !r52_content_add(list,(R52ContentLine){.role=R52_LINE_LOAD}) ||
           !r52_content_add(list,(R52ContentLine){.role=R52_LINE_LOAD_LIST,.number=count}))return FALSE;
        back=R52_PATH(scope,view,load_back);
    }else{
        if(!r52_content_add(list,(R52ContentLine){.role=R52_LINE_RECOMMENDED}))return FALSE;
        uintptr_t children[256];uint32_t count=0;
        if(!gui_tree_children(view,children,&count) || count!=13)return FALSE;
        for(unsigned i=6;i<12;++i){
            R52ObservedSurface card={0};
            if(!r52_read_member(scope,children[i],view,&card) || card.type!=R52_WIDGET ||
               card.state!=R52_PRESENTATION_CANDIDATE)return FALSE;
            uintptr_t labels=R52_PATH(scope,card.address,cards_text);
            uintptr_t name=labels?R52_PATH(scope,labels,country):0;
            uintptr_t playstyle=labels?R52_PATH(scope,labels,style):0;
            if(!name || !playstyle || !r52_content_add(list,(R52ContentLine){.label=name,.detail=playstyle}))return FALSE;
        }
        back=R52_PATH(scope,view,recommended_back);
    }
    return back && r52_content_add(list,(R52ContentLine){.label=back});
}

static BOOL r52_content_list(const R52ObservedSurface *scope,unsigned area,R52ContentList *list) {
    list->count=0;
    R52ObservedSurface body={0};
    if(!r52_content_root(scope,&body))return FALSE;
    R52ContentKind kind=r52_content_kind(scope);
    if(kind==R52_CONTENT_SETTINGS)return r52_settings_lines(scope,body.address,area,list);
    if(kind==R52_CONTENT_ACHIEVEMENTS)return r52_achievement_lines(scope,body.address,list);
    return r52_replacement_lines(scope,body.address,kind,list);
}
#else
#include "compat_5d52_widget_content.inc"
#endif

static uintptr_t r52_setting_caption(const R52ObservedSurface *scope,uintptr_t label,uintptr_t control) {
    static const R52ContentStep slider[]={{0,R52_HBOX,NULL},{1,R52_TEXT,NULL}};
    static const R52ContentStep dropdown[]={{0,0xCBB4148u,"setting_enum_dropdown"},{1,R52_WIDGET,NULL},
        {1,R52_HBOX,NULL},{0,R52_TEXT,NULL}};
    R52ObservedSurface value={0};
    uintptr_t parent=0;
    if(!control || !read_exact(label+DB67_WIDGET_PARENT_OFFSET,&parent,8) ||
       !r52_read_member(scope,control,parent,&value) || value.state!=R52_PRESENTATION_CANDIDATE)return 0;
    if(value.type==R52_WIDGET && value.name_id==r52_surface_name_id("setting_value"))
        return R52_PATH(scope,control,slider);
    if(value.type==0xCBB13B8u && value.name_id==r52_surface_name_id("setting_enum"))
        return R52_PATH(scope,control,dropdown);
    return 0;
}

#if defined(EU5ACCESS_5D52_CONTROL_STATES) || defined(EU5_COMPAT_5D52_RESEARCH)
/* Only the materialized checked property of the measured CheckButton.
 * The property can change independently of its hover or pressed flags. */
static BOOL r52_checkbox_read(const R52ObservedSurface *scope,uintptr_t label,uintptr_t control,
                              uintptr_t *button,unsigned *value) {
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    R52ObservedSurface row={0},box={0};
    uintptr_t parent=0,property_reader=0;
    unsigned char checked=0;
    if(!control || !read_exact(label+DB67_WIDGET_PARENT_OFFSET,&parent,8) ||
       !r52_read_member(scope,control,parent,&row) || row.type!=R52_WIDGET ||
       row.name_id!=r52_surface_name_id("setting_bool"))return FALSE;
    if(row.state!=R52_PRESENTATION_CANDIDATE ||
       !r52_content_child(scope,control,(R52ContentStep){0,0xCB9EA98u,"setting_bool_cb"},&box) ||
       box.state!=R52_PRESENTATION_CANDIDATE ||
       S67_READ_ADAPTIVE || !read_exact(base+box.type+0x248,&property_reader,8) || property_reader!=base+0x5B30420u ||
       !read_exact(box.address+0x930,&checked,1) || checked>1)return FALSE;
    *button=box.address;*value=checked;
    return TRUE;
}

static const WCHAR *r52_checkbox_value(const R52ObservedSurface *scope,uintptr_t label,uintptr_t control) {
    uintptr_t button=0,vt=0;
    unsigned value=0;
    if(!control || !read_exact(control,&vt,8) || vt!=(uintptr_t)GetModuleHandleW(NULL)+S67_READ_RVA(R52_WIDGET) ||
       !object_name_is(control,"setting_bool"))return NULL;
    if(!r52_checkbox_read(scope,label,control,&button,&value))return S67_FRONTEND_WORDS(L"State unavailable",L"Stan niedostępny");
    return value?S67_FRONTEND_WORDS(L"Checked",L"Zaznaczone"):S67_FRONTEND_WORDS(L"Unchecked",L"Niezaznaczone");
}
#endif

static BOOL r52_content_format(const R52ObservedSurface *scope,const R52ContentLine *line,WCHAR out[MAX_TESTER_SPEECH]) {
    if(line->role==R52_LINE_SAVE_GROUP)
        return swprintf(out,MAX_TESTER_SPEECH,S67_FRONTEND_WORDS(L"Save group %u",L"Grupa zapisów %u"),line->number)>0;
    if(line->role==R52_LINE_SAVED_GAME)
        return swprintf(out,MAX_TESTER_SPEECH,S67_FRONTEND_WORDS(L"Save %u in group",L"Zapis %u w grupie"),line->number)>0;
    if(line->role==R52_LINE_OUTDATED){
        wcscpy(out,S67_FRONTEND_WORDS(L"Hide saves from other versions",L"Ukryj zapisy z innych wersji"));
        return TRUE;
    }
    if(line->role==R52_LINE_ACHIEVEMENTS_EMPTY){wcscpy(out,S67_FRONTEND_WORDS(L"No achievements in this view",L"Brak osiągnięć w tym widoku"));return TRUE;}
    if(line->role==R52_LINE_ACHIEVEMENTS_CLOSE){wcscpy(out,S67_FRONTEND_WORDS(L"Close panel",L"Zamknij panel"));return TRUE;}
    if(line->role==R52_LINE_LOAD){wcscpy(out,S67_FRONTEND_WORDS(L"Load Game",L"Wczytaj grę"));return TRUE;}
    if(line->role==R52_LINE_RECOMMENDED){wcscpy(out,S67_FRONTEND_WORDS(L"Recommended countries",L"Rekomendowane kraje"));return TRUE;}
    if(line->role==R52_LINE_LOAD_LIST){
        if(!line->number){wcscpy(out,S67_FRONTEND_WORDS(L"No save groups in the list",L"Brak grup zapisów na liście"));return TRUE;}
        return swprintf(out,MAX_TESTER_SPEECH,S67_FRONTEND_WORDS(L"Save groups in the list: %u",L"Liczba grup zapisów na liście: %u"),line->number)>0;
    }
    uintptr_t label=line->label,detail=line->detail;
    const WCHAR *checked=NULL;
    if(line->role==R52_LINE_ACHIEVEMENT){
        static const R52ContentStep heading[]={{1,R52_HBOX,NULL},{0,R52_VBOX,NULL},{0,R52_TEXT,NULL}};
        static const R52ContentStep description[]={{1,R52_HBOX,NULL},{0,R52_VBOX,NULL},
            {1,R52_SCROLL,NULL},{0,R52_VBOX,NULL},{0,R52_TEXT,NULL}};
        R52ObservedSurface row={0};
        if(!r52_read_member(scope,label,detail,&row) || row.type!=R52_WIDGET ||
           row.state!=R52_PRESENTATION_CANDIDATE)return FALSE;
        label=R52_PATH(scope,row.address,heading);
        detail=R52_PATH(scope,row.address,description);
        if(!detail)return FALSE;
    }
    if(line->role==R52_LINE_SETTING){
#if defined(EU5ACCESS_5D52_CONTROL_STATES) || defined(EU5_COMPAT_5D52_RESEARCH)
        checked=r52_checkbox_value(scope,label,detail);
#endif
        detail=checked?0:r52_setting_caption(scope,label,detail);
    }
    WCHAR name[MAX_TESTER_TEXT],value[MAX_TESTER_TEXT];
    if(!label || !read_text_field(label,name) || (detail && !read_text_field(detail,value)))return FALSE;
    const WCHAR *suffix=checked?checked:detail?value:L"";
    int written=swprintf(out,MAX_TESTER_SPEECH,L"%ls%ls%ls",name,*suffix?L". ":L"",suffix);
    return written>0 && written<(int)MAX_TESTER_SPEECH;
}
