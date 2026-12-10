#include "frontend_widget_walk.h"

typedef struct R52WidgetContent {
    const R52ObservedSurface *scope;
    R52ContentList *list;
    unsigned families;
    unsigned found;
    R52ContentLine back;
} R52WidgetContent;

enum {
    R52_WIDGET_SETTINGS=1u, R52_WIDGET_COLLAPSIBLE=2u, R52_WIDGET_SAVE_LIST=4u, R52_WIDGET_SCENARIO_CARD=8u
};

static BOOL r52_named(const R52ObservedSurface *node,const char *name) {
    return node->name_id==r52_surface_name_id(name);
}

static BOOL r52_widget_container(unsigned type) {
    switch(type){
    case R52_WIDGET: case DB67_VT_WIDGET_RVA: case R52_VBOX: case R52_HBOX:
    case R52_FLOW: case R52_GRID: case R52_SCROLL: return TRUE;
    }
    return FALSE;
}

/* A composite Button can own a Textbox reserved for an unapplied caption.
 * Admit only leaves with current public text. */
static uintptr_t r52_widget_caption(const R52ObservedSurface *scope,uintptr_t button) {
    uintptr_t children[256],caption=0,preferred=0;
    uint32_t count=0;
    if(!read_exact(button+DB67_BUTTON_CAPTION_OFFSET,&preferred,8) ||
       !gui_tree_children(button,children,&count))return 0;
    unsigned candidates=0;
    for(unsigned i=0;i<count;++i){
        R52ObservedSurface node={0};
        WCHAR text[MAX_TESTER_TEXT];
        if(!r52_read_member(scope,children[i],button,&node))return 0;
        if(node.type!=R52_TEXT || node.state!=R52_PRESENTATION_CANDIDATE || !node.has_bounds ||
           !read_text_field(node.address,text))continue;
        if(node.address==preferred)return preferred;
        caption=node.address;
        ++candidates;
    }
    return candidates==1?caption:0;
}

static BOOL r52_widget_setting_group(R52WidgetContent *walk,const R52ObservedSurface *group) {
    static const R52ContentStep title_path[]={{0,R52_ICON,NULL},{0,R52_TEXT,NULL}};
    static const R52ContentStep grid_path[]={{1,R52_FLOW,NULL},{0,R52_GRID,"grouping_gridbox"}};
    uintptr_t title=R52_PATH(walk->scope,group->address,title_path);
    uintptr_t grid=R52_PATH(walk->scope,group->address,grid_path),children[256];
    uint32_t count=0;
    if(!title || !grid || !r52_content_add(walk->list,(R52ContentLine){.label=title}) ||
       !gui_tree_children(grid,children,&count))return FALSE;
    for(unsigned i=0;i<count;++i){
        R52ObservedSurface row={0};
        if(!r52_read_member(walk->scope,children[i],grid,&row))return FALSE;
        if(row.type!=R52_TEXT || !r52_named(&row,"setting_title") || row.state==R52_PRESENTATION_HIDDEN)continue;
        if(row.state!=R52_PRESENTATION_CANDIDATE ||
           !r52_content_add(walk->list,(R52ContentLine){.label=row.address,.detail=i+1u<count?children[i+1]:0,
               .role=R52_LINE_SETTING,.group=group->address}))return FALSE;
    }
    walk->found|=R52_WIDGET_SETTINGS;
    return TRUE;
}

/* Recognize the collapsible heading and its rows inside a repeated
 * container. Indices below are relative to the reusable composite. */
static BOOL r52_widget_collapsible(R52WidgetContent *walk,const R52ObservedSurface *group,BOOL *matched) {
    static const R52ContentStep header_path[]={{0,R52_VBOX,NULL},{0,R52_WIDGET,NULL},{0,R52_HBOX,NULL}};
    static const R52ContentStep title_path[]={{2,R52_TEXT,NULL}};
    static const R52ContentStep counter_path[]={{4,R52_HBOX,NULL},{1,R52_TEXT,NULL}};
    static const R52ContentStep toggle_path[]={{5,R52_BUTTON,NULL}};
    static const R52ContentStep rows_path[]={{0,R52_VBOX,NULL}};
    *matched=FALSE;
    if(group->type!=R52_HBOX)return TRUE;
    uintptr_t header=R52_PATH(walk->scope,group->address,header_path);
    if(!header)return TRUE;
    uintptr_t title=R52_PATH(walk->scope,header,title_path),counter=R52_PATH(walk->scope,header,counter_path);
    if(!title || !counter)return TRUE;
    R52ObservedSurface column={0},display={0};
    if(!r52_content_child(walk->scope,group->address,(R52ContentStep){0,R52_VBOX,NULL},&column) ||
       !r52_content_child(walk->scope,column.address,(R52ContentStep){1,R52_VBOX,NULL},&display))return FALSE;
    *matched=TRUE;
    walk->found|=R52_WIDGET_COLLAPSIBLE;
    if(!r52_content_add(walk->list,(R52ContentLine){.label=title,.detail=counter,.role=R52_LINE_GROUP,
        .control=R52_PATH(walk->scope,header,toggle_path),.group=group->address}))return FALSE;
    if(display.state==R52_PRESENTATION_HIDDEN)return TRUE;
    if(display.state!=R52_PRESENTATION_CANDIDATE)return FALSE;
    uintptr_t rows=R52_PATH(walk->scope,display.address,rows_path),entries[256];uint32_t count=0;
    if(!rows || !gui_tree_children(rows,entries,&count))return FALSE;
    for(unsigned i=0;i<count;++i)
        if(!r52_content_add(walk->list,(R52ContentLine){.label=entries[i],.detail=rows,
            .role=R52_LINE_ACHIEVEMENT,.group=group->address}))return FALSE;
    return TRUE;
}

static BOOL r52_widget_card(R52WidgetContent *walk,const R52ObservedSurface *button) {
    static const R52ContentStep labels_path[]={{1,R52_WIDGET,NULL},{0,R52_VBOX,NULL},{2,R52_VBOX,NULL}};
    static const R52ContentStep title_path[]={{1,R52_TEXT,NULL}},value_path[]={{2,R52_TEXT,NULL}};
    uintptr_t labels=R52_PATH(walk->scope,button->address,labels_path);
    uintptr_t title=labels?R52_PATH(walk->scope,labels,title_path):0;
    uintptr_t value=labels?R52_PATH(walk->scope,labels,value_path):0;
    if(!title || !value)return TRUE;
    walk->found|=R52_WIDGET_SCENARIO_CARD;
    return r52_content_add(walk->list,(R52ContentLine){.label=title,.detail=value,.role=R52_LINE_CARD,
        .control=button->address});
}

static BOOL r52_widget_save_list(R52WidgetContent *walk,const R52ObservedSurface *node) {
    static const R52ContentStep rows_path[]={{0,R52_VBOX,NULL}};
    static const R52ContentStep group_button[]={{0,R52_WIDGET,NULL},{1,R52_BUTTON,NULL}};
    uintptr_t rows=R52_PATH(walk->scope,node->address,rows_path),children[256];
    uint32_t count=0;
    if(!rows || !gui_tree_children(rows,children,&count) ||
       !r52_content_add(walk->list,(R52ContentLine){.role=R52_LINE_LOAD_LIST,.number=count}))return FALSE;
    walk->found|=R52_WIDGET_SAVE_LIST;
    for(unsigned i=0;i<count;++i){
        R52ObservedSurface group={0};
        if(!r52_read_member(walk->scope,children[i],rows,&group))return FALSE;
        if(group.state==R52_PRESENTATION_HIDDEN)continue;
        uintptr_t nested[256];uint32_t nested_count=0;
        R52ObservedSurface saves={0};
        if(group.state!=R52_PRESENTATION_CANDIDATE || !gui_tree_children(group.address,nested,&nested_count))return FALSE;
        for(unsigned j=0;j<nested_count;++j){
            R52ObservedSurface candidate={0};
            if(!r52_read_member(walk->scope,nested[j],group.address,&candidate))return FALSE;
            if(candidate.type!=R52_VBOX || !r52_named(&candidate,"savegame_grid_saves"))continue;
            if(saves.address)return FALSE;
            saves=candidate;
        }
        if(!saves.address ||
           !r52_content_add(walk->list,(R52ContentLine){.label=group.address,.role=R52_LINE_SAVE_GROUP,
               .number=i+1,.group=group.address,.detail=saves.address,
               .control=R52_PATH(walk->scope,group.address,group_button)}))return FALSE;
        if(saves.state==R52_PRESENTATION_HIDDEN)continue;
        if(saves.state!=R52_PRESENTATION_CANDIDATE || !gui_tree_children(saves.address,nested,&nested_count))return FALSE;
        for(unsigned j=0;j<nested_count;++j){
            R52ObservedSurface save={0};
            if(!r52_read_member(walk->scope,nested[j],saves.address,&save))return FALSE;
            if(save.state==R52_PRESENTATION_HIDDEN)continue;
            if(save.state!=R52_PRESENTATION_CANDIDATE ||
               !r52_content_add(walk->list,(R52ContentLine){.label=save.address,.role=R52_LINE_SAVED_GAME,
                   .number=j+1,.group=group.address}))return FALSE;
        }
    }
    return TRUE;
}

static BOOL r52_widget_load_filter(const R52ObservedSurface *scope,const R52ObservedSurface *button) {
    R52ObservedSurface holder={0},container={0};
    uintptr_t ancestor=0,owner=0;
    if(!read_exact(button->parent+0xF0,&ancestor,8) ||
       !read_exact(ancestor+0xF0,&owner,8) ||
       !r52_read_member(scope,button->parent,ancestor,&holder) || holder.type!=R52_WIDGET ||
       !r52_read_member(scope,ancestor,owner,&container) ||
       !r52_named(&container,"mainmenu_load_window"))return FALSE;
    const R52ContentStep marker[]={{2,R52_WIDGET,NULL},{0,R52_BUTTON,NULL}};
    return button->address==R52_PATH(scope,container.address,marker);
}

static FrontendWalkVisit r52_widget_visit(void *opaque,uintptr_t address,uintptr_t parent) {
    R52WidgetContent *walk=opaque;
    R52ObservedSurface node={0};
    if(!r52_read_member(walk->scope,address,parent,&node))return FRONTEND_WALK_STOP;
    if(node.state==R52_PRESENTATION_HIDDEN)return FRONTEND_WALK_LEAF;
    if(node.state!=R52_PRESENTATION_CANDIDATE)return FRONTEND_WALK_STOP;
    if(node.type==R52_BUTTON){
        if(r52_named(&node,"back_button")){
            uintptr_t label=r52_widget_caption(walk->scope,address);
            if(!label || walk->back.control)return FRONTEND_WALK_STOP;
            walk->back=(R52ContentLine){.label=label,.control=address};
        }else if((walk->families&R52_WIDGET_SCENARIO_CARD) && !r52_widget_card(walk,&node))return FRONTEND_WALK_STOP;
        else if((walk->families&R52_WIDGET_SAVE_LIST) && r52_widget_load_filter(walk->scope,&node) &&
                !r52_content_add(walk->list,(R52ContentLine){.label=address,.role=R52_LINE_OUTDATED,.control=address}))
            return FRONTEND_WALK_STOP;
        return FRONTEND_WALK_LEAF;
    }
    if((walk->families&R52_WIDGET_SETTINGS) && node.type==R52_FLOW && r52_named(&node,"settings_grouping"))
        return r52_widget_setting_group(walk,&node)?FRONTEND_WALK_LEAF:FRONTEND_WALK_STOP;
    if((walk->families&R52_WIDGET_SAVE_LIST) && node.type==R52_VBOX && r52_named(&node,"savegame_grid"))
        return r52_widget_save_list(walk,&node)?FRONTEND_WALK_LEAF:FRONTEND_WALK_STOP;
    if(walk->families&R52_WIDGET_COLLAPSIBLE){
        BOOL matched=FALSE;
        if(!r52_widget_collapsible(walk,&node,&matched))return FRONTEND_WALK_STOP;
        if(matched)return FRONTEND_WALK_LEAF;
    }
    return r52_widget_container(node.type)?FRONTEND_WALK_DESCEND:FRONTEND_WALK_LEAF;
}

static bool r52_widget_children(void *opaque,uintptr_t address,uintptr_t children[256],unsigned *count) {
    (void)opaque;
    uint32_t size=0;
    if(!gui_tree_children(address,children,&size))return false;
    *count=size;
    return true;
}

static uintptr_t r52_achievement_close(const R52ObservedSurface *scope) {
    static const R52ContentStep close[]={{0,R52_WIDGET,NULL},{1,R52_BUTTON,NULL}};
    return R52_PATH(scope,scope->address,close);
}

static BOOL r52_widget_footer(const R52ObservedSurface *scope,uintptr_t body,R52ContentList *list) {
    static const R52ContentStep footer_path[]={{3,R52_HBOX,NULL}};
    uintptr_t footer=R52_PATH(scope,body,footer_path),children[256];uint32_t count=0;
    if(!footer || !gui_tree_children(footer,children,&count))return FALSE;
    for(unsigned i=0;i<count;++i){
        R52ObservedSurface node={0};
        if(!r52_read_member(scope,children[i],footer,&node))return FALSE;
        if(node.type!=R52_BUTTON || node.state==R52_PRESENTATION_HIDDEN)continue;
        uintptr_t caption=r52_widget_caption(scope,node.address);
        if(!caption || !r52_content_add(list,(R52ContentLine){.label=caption,
            .role=R52_LINE_BUTTON,.control=node.address}))return FALSE;
    }
    return list->count==2;
}

static BOOL r52_widget_collect(const R52ObservedSurface *scope,const R52ObservedSurface *body,
                               unsigned families,R52ContentList *list,R52WidgetContent *result) {
    *result=(R52WidgetContent){.scope=scope,.list=list,.families=families};
    FrontendWalk walk={.context=result,.visit=r52_widget_visit,.children=r52_widget_children};
    return frontend_walk_subtree(&walk,body->address,body->parent,0);
}

static BOOL r52_content_list(const R52ObservedSurface *scope,unsigned area,R52ContentList *list) {
    static const unsigned families[]={
        [R52_CONTENT_SETTINGS]=R52_WIDGET_SETTINGS,[R52_CONTENT_ACHIEVEMENTS]=R52_WIDGET_COLLAPSIBLE,
        [R52_CONTENT_LOAD]=R52_WIDGET_SAVE_LIST,[R52_CONTENT_RECOMMENDED]=R52_WIDGET_SCENARIO_CARD
    };
    list->count=0;
    R52ObservedSurface body={0};
    if(!r52_content_root(scope,&body))return FALSE;
    if(area==R52_BODY_FOOTER)return r52_widget_footer(scope,body.address,list);
    const R52ContentKind kind=r52_content_kind(scope);
    if(!kind)return FALSE;
    const BOOL replacement=kind==R52_CONTENT_LOAD || kind==R52_CONTENT_RECOMMENDED;
    if(replacement){
        const R52ContentRole role=kind==R52_CONTENT_LOAD?R52_LINE_LOAD:R52_LINE_RECOMMENDED;
        if(!r52_content_add(list,(R52ContentLine){.role=role}))return FALSE;
    }
    R52WidgetContent content;
    if(!r52_widget_collect(scope,&body,families[kind],list,&content))return FALSE;
    if(replacement){
        if(!content.back.control || !(content.found&families[kind]))return FALSE;
        return r52_content_add(list,content.back);
    }
    if(kind==R52_CONTENT_ACHIEVEMENTS){
        if(!list->count && !r52_content_add(list,(R52ContentLine){.role=R52_LINE_ACHIEVEMENTS_EMPTY}))return FALSE;
        uintptr_t close=r52_achievement_close(scope);
        if(close && !r52_content_add(list,(R52ContentLine){.label=close,.role=R52_LINE_ACHIEVEMENTS_CLOSE}))return FALSE;
    }
    return list->count!=0;
}
