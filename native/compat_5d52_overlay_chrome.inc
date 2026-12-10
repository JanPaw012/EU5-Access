/* Metadata-only view of the shared window header and tab strip. The main
 * body, editors, dynamic lists and their payloads are left to their owners. */
typedef struct R52ChromeNode {
    uintptr_t address, parent;
    uint64_t name_id;
    unsigned kind, parent_index, ordinal, count;
    BOOL shown;
} R52ChromeNode;

enum R52ChromeKind {
    R52_CHROME_OPAQUE, R52_CHROME_WIDGET, R52_CHROME_VBOX, R52_CHROME_HBOX,
    R52_CHROME_SCROLL, R52_CHROME_BUTTON, R52_CHROME_TEXT, R52_CHROME_WINDOW
};

typedef struct R52ChromeShape {
    R52ChromeNode nodes[128];
    unsigned count;
    uint64_t overlay_name;
} R52ChromeShape;

enum { R52_OVERLAY_TABS = 12 };
typedef struct R52OverlayLabels {
    uintptr_t window;
    uintptr_t controls[R52_OVERLAY_TABS];
    WCHAR title[64];
    WCHAR tabs[R52_OVERLAY_TABS][64];
    unsigned count,locale;
} R52OverlayLabels;

static unsigned r52_chrome_kind(uint32_t type) {
    switch(type){
    case DB67_VT_WIDGET_RVA: case DB67_VT_UBER_WIDGET_RVA: return R52_CHROME_WIDGET;
    case DB67_VT_VBOX_RVA: return R52_CHROME_VBOX;
    case DB67_VT_HBOX_RVA: return R52_CHROME_HBOX;
    case DB67_VT_SCROLL_RVA: return R52_CHROME_SCROLL;
    case DB67_VT_BUTTON_RVA: return R52_CHROME_BUTTON;
    case DB67_VT_TEXT_RVA: return R52_CHROME_TEXT;
    case DB67_VT_WINDOW_RVA: return R52_CHROME_WINDOW;
    default: return R52_CHROME_OPAQUE;
    }
}

static BOOL r52_chrome_walk(R52PublicScope *scope,R52ChromeShape *shape,uintptr_t address,uintptr_t parent,
                            unsigned parent_index,unsigned ordinal,unsigned depth,unsigned limit,BOOL visible) {
    R52ObservedSurface raw={0};
    char name[64];
    if(shape->count>=sizeof(shape->nodes)/sizeof(*shape->nodes) || depth>10 ||
       !r52_observe_window(scope->base,address,parent,scope->context,&raw,name))return FALSE;
    for(unsigned i=0;i<shape->count;++i)if(shape->nodes[i].address==address)return FALSE;
    unsigned index=shape->count++;
    R52ChromeNode *node=&shape->nodes[index];
    *node=(R52ChromeNode){address,parent,raw.name_id,r52_chrome_kind(raw.type),parent_index,ordinal,0,
        visible && raw.state==R52_PRESENTATION_CANDIDATE};
    if(!node->shown || node->kind==R52_CHROME_OPAQUE || node->kind==R52_CHROME_TEXT)return TRUE;
    uintptr_t children[256];uint32_t count=0;
    if(!gui_tree_children(address,children,&count))return FALSE;
    node->count=count;
    if(limit && count>limit)count=limit;
    for(unsigned i=0;i<count;++i)
        if(!r52_chrome_walk(scope,shape,children[i],address,index,i,depth+1,0,node->shown))return FALSE;
    return TRUE;
}

/* The public shell uses the first direct VBox. Only its first two branches
 * are the measured window_header_alt and header_main_tabs. */
static BOOL r52_overlay_shape(const R52ObservedSurface *overlay,R52ChromeShape *shape) {
    ZeroMemory(shape,sizeof(*shape));
    if(!overlay || !rds_current)return FALSE;
    R52PublicScope scope={(uintptr_t)GetModuleHandleW(NULL),overlay->owner};
    R52ObservedSurface window={0};
    char name[64];uintptr_t children[256];uint32_t count=0;
    BOOL okay=r52_observe_window(scope.base,overlay->address,overlay->parent,overlay->owner,&window,name) &&
        window.type==DB67_VT_WINDOW_RVA && window.state==R52_PRESENTATION_CANDIDATE && window.has_bounds &&
        window.name_id==overlay->name_id && linked_child(overlay->parent,overlay->address) &&
        gui_tree_children(overlay->address,children,&count);
    uintptr_t shell=0;
    for(unsigned i=0;okay && i<count;++i){uintptr_t vt=0;
        okay=read_exact(children[i],&vt,8);
        if(okay && vt==scope.base+S67_READ_RVA(DB67_VT_VBOX_RVA)){shell=children[i];break;}
    }
    shape->overlay_name=overlay->name_id;
    return okay && shell && r52_chrome_walk(&scope,shape,shell,overlay->address,UINT32_MAX,0,0,2,TRUE);
}

static BOOL r52_overlay_chrome(const R52ObservedSurface *overlay,R52ChromeShape *shape) {
    ZeroMemory(shape,sizeof(*shape));
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    if(!rds_finish(proof,r52_overlay_shape(overlay,shape))){ZeroMemory(shape,sizeof(*shape));return FALSE;}
    return TRUE;
}

typedef struct R52ChromeStep { unsigned ordinal,kind; } R52ChromeStep;

static int r52_chrome_path(const R52ChromeShape *shape,unsigned parent,const R52ChromeStep *steps,unsigned count) {
    for(unsigned i=0;i<count;++i){
        unsigned found=shape->count;
        for(unsigned j=parent+1;j<shape->count;++j){
            const R52ChromeNode *node=&shape->nodes[j];
            if(node->parent_index==parent && node->ordinal==steps[i].ordinal && node->kind==steps[i].kind && node->shown){
                found=j;break;
            }
        }
        if(found==shape->count)return -1;
        parent=found;
    }
    return (int)parent;
}

static int r52_tab_caption(const R52ChromeShape *shape,unsigned button_index) {
    int found=-1;
    const R52ChromeStep text={0,R52_CHROME_TEXT};
    for(unsigned i=button_index+1;i<shape->count;++i){
        const R52ChromeNode *child=&shape->nodes[i];
        if(child->parent_index!=button_index || child->kind!=R52_CHROME_HBOX || !child->shown || child->count!=1)continue;
        int candidate=r52_chrome_path(shape,i,&text,1);
        if(candidate<0)continue;
        if(found>=0)return -1;
        found=candidate;
    }
    return found;
}

/* Proven public sources in window_header_alt and button_main_tab_alt.
 * A Textbox directly under the tab button is an auxiliary caption; the
 * selected source is the one visible Textbox under a content HBox. */
static BOOL r52_chrome_sources(const R52ChromeShape *shape,uintptr_t *title,
                               uintptr_t tabs[R52_OVERLAY_TABS],uintptr_t buttons[R52_OVERLAY_TABS],unsigned *count) {
    static const R52ChromeStep heading[]={{0,R52_CHROME_WIDGET},{0,R52_CHROME_VBOX},{0,R52_CHROME_WIDGET},
                                           {4,R52_CHROME_HBOX},{0,R52_CHROME_TEXT}};
    static const R52ChromeStep strip[]={{1,R52_CHROME_WIDGET},{0,R52_CHROME_HBOX},{0,R52_CHROME_SCROLL},
                                         {0,R52_CHROME_WIDGET},{0,R52_CHROME_HBOX}};
    *title=0;*count=0;
    if(!shape->count || shape->count>sizeof(shape->nodes)/sizeof(*shape->nodes) || shape->nodes[0].kind!=R52_CHROME_VBOX ||
       !shape->nodes[0].shown)return FALSE;
    int head=r52_chrome_path(shape,0,heading,sizeof(heading)/sizeof(*heading));
    int row=r52_chrome_path(shape,0,strip,sizeof(strip)/sizeof(*strip));
    if(head<0 || row<0 || shape->nodes[head].count)return FALSE;
    for(unsigned i=(unsigned)row+1;i<shape->count;++i){
        const R52ChromeNode *slot=&shape->nodes[i];
        if(slot->parent_index!=(unsigned)row || !slot->shown)continue;
        int button=slot->kind==R52_CHROME_BUTTON?(int)i:-1;
        if(slot->kind==R52_CHROME_HBOX && slot->count==1){
            const R52ChromeStep nested={0,R52_CHROME_BUTTON};
            button=r52_chrome_path(shape,i,&nested,1);
        }
        if(button<0)return FALSE;
        int caption=r52_tab_caption(shape,(unsigned)button);
        if(caption<0 || shape->nodes[caption].count || *count==R52_OVERLAY_TABS)return FALSE;
        if(buttons)buttons[*count]=shape->nodes[button].address;
        tabs[(*count)++]=shape->nodes[caption].address;
    }
    if(!*count)return FALSE;
    *title=shape->nodes[head].address;
    return TRUE;
}

static BOOL r52_overlay_labels(const R52ObservedSurface *overlay,R52OverlayLabels *out) {
    ZeroMemory(out,sizeof(*out));
    if(!overlay)return FALSE;
    /* Each entry identifies a verified public declaration of the same shell.
     * Unclassified windows can be surveyed without opening text payloads. */
    static const struct { const char *window,*polish,*english; unsigned tabs; } sources[]={
        {"jomini_settings_window","Ustawienia","Settings",7},
        {"achievements_window","Osi\xC4\x85" "gni\xC4\x99" "cia","Achievements",2}
    };
    const char *polish=NULL,*english=NULL;
    unsigned expected_count=0;
    for(unsigned i=0;i<sizeof(sources)/sizeof(*sources);++i)if(overlay->name_id==r52_surface_name_id(sources[i].window)){
        polish=sources[i].polish;
        english=S67_READ_ADAPTIVE?sources[i].english:NULL;
        expected_count=sources[i].tabs;
        break;
    }
    if(!polish)return FALSE;
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    R52ChromeShape shape;
    uintptr_t title=0,tabs[R52_OVERLAY_TABS];
    BOOL okay=r52_overlay_shape(overlay,&shape) && r52_chrome_sources(&shape,&title,tabs,out->controls,&out->count) &&
        out->count==expected_count && s67r_label_in_locale(title,polish,english,out->title,&out->locale);
    for(unsigned i=0;okay && i<out->count;++i){
        char text[64];
        okay=s67r_string(tabs[i]+DB67_TEXT_STRING_HEADER_OFFSET,2,text) && *text &&
            MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,-1,out->tabs[i],64)>0;
        SecureZeroMemory(text,sizeof(text));
    }
    if(!rds_finish(proof,okay)){ZeroMemory(out,sizeof(*out));return FALSE;}
    out->window=overlay->address;
    return TRUE;
}
