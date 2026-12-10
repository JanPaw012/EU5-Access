#ifndef EU5ACCESS_NEW_GAME_CONTENT
#define EU5ACCESS_NEW_GAME_CONTENT
/* Anonymous welcome window under the actual mainmenu_panel. MainView and
 * cached preference ABI: targeted exact-build Ghidra plus instructions.
 * Window structure/reverse state: PID31788 open/closed and details reports.
 * Only public GUI text and known metadata are read. No native getter,
 * preference write, route dispatch, campaign start or input capture. */
#define NG_NODE_LIMIT 64u
#define NG_DEPTH_LIMIT 16u
#define NG_ITEM_LIMIT 6u
enum { NG_ANY,NG_RECOMMENDED,NG_SKIP,NG_CLOSE,NG_TITLE,NG_BODY };
typedef struct NewGameLayout {
    uintptr_t window,panel,root,context,button[4],caption[4],title,body;
} NewGameLayout;
typedef struct NewGameModel {
    uintptr_t address,panel,manager,data,records,record;
    uintptr_t skip_setting,skip_descriptor,skip_representation,skip_pointer;
    uint32_t type;
    int32_t record_count;
    unsigned skip_field;
    unsigned char showing,skip,skip_requirement;
} NewGameModel;
typedef struct NewGameItem { unsigned kind; } NewGameItem;
typedef struct NewGameDocument {
    NewGameLayout layout;NewGameModel model;NewGameItem item[NG_ITEM_LIMIT];
    unsigned count;BOOL loaded;
} NewGameDocument;
static BOOL ng_skip_sample(NewGameModel *out) {
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out || !read_exact(base+0x838BD90u,&out->skip_setting,8) || !ld_pointer(out->skip_setting) ||
       !ach_vt(out->skip_setting,0x65C01A8u) ||
       !read_exact(out->skip_setting+0xB0,&out->skip_requirement,1) || out->skip_requirement>2) return FALSE;
    out->skip_field=out->skip_requirement==2?0xB8u:0xE8u;
    if(!read_exact(out->skip_setting+out->skip_field,&out->skip_descriptor,8) ||
       (out->skip_descriptor&~(uintptr_t)1)!=base+0x75C4980u) return FALSE;
    out->skip_representation=out->skip_setting+out->skip_field+8;
    if(out->skip_descriptor&1u) {
        if(!read_exact(out->skip_representation,&out->skip_pointer,8) || !ld_pointer(out->skip_pointer)) return FALSE;
        out->skip_representation=out->skip_pointer;
    }
    return read_exact(out->skip_representation,&out->skip,1) && out->skip<=1;
}
static BOOL ng_model_sample(uintptr_t panel,NewGameModel *out) {
    NewGameModel m={0};uintptr_t owner=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(panel) || !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x84179B8u,&m.type,4) || !m.type ||
       !ld_direct_record(panel,m.type,&m.data,&m.records,&m.record,&m.address,&m.record_count) ||
       !ach_vt(m.address,0x6328AA8u) || !ach_vt(m.address+0x10,0x6329508u) ||
       !read_exact(m.address+0x28,&owner,8) || owner!=panel ||
       !ach_pdx_equals(m.address+0x40,"mainmenu_panel") ||
       !read_exact(m.address+0x60,&m.manager,8) || !ld_pointer(m.manager) ||
       !read_exact(m.address+0x121,&m.showing,1) || m.showing>1 || !ng_skip_sample(&m)) return FALSE;
    m.panel=panel;*out=m;return TRUE;
}
static BOOL ng_model(const NewGameLayout *layout,NewGameModel *out) {
    NewGameModel first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!layout || !ng_model_sample(layout->panel,&first) ||
       !ng_model_sample(layout->panel,&second) || memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}
static BOOL ng_panel(const Menu *menu,uintptr_t *panel,uintptr_t *context,uintptr_t *root) {
    uintptr_t p=0,c=0,r=0,layer=0,owner=0;unsigned roots=0;
    if(!panel || !context || !root) return FALSE;
    *panel=*context=*root=0;
    if(!menu || !menu->root_snapshot || menu->found.panels!=1 ||
       !gui_roots_match_found(&menu->found) || !(p=menu->found.panel.address) ||
       !ach_vt(p,UBER_WIDGET_VTABLE_RVA) || !object_name_is(p,"mainmenu_panel") || !ld_flags(p,0x6020u) ||
       !read_exact(p+0xE0,&c,8) || !ld_pointer(c) || !read_exact(c+0xD8,&r,8) ||
       !ach_vt(r,WIDGET_VTABLE_RVA) || !object_name_is(r,"_root_") ||
       !read_exact(p+0xF0,&layer,8) || !ach_vt(layer,WIDGET_VTABLE_RVA) || !object_name_is(layer,"_layer_") ||
       !read_exact(layer+0xF0,&owner,8) || owner!=r || !linked_child(r,layer) || !linked_child(layer,p) ||
       !credits_parent_chain(p,c,r,TRUE)) return FALSE;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) if(menu->found.tool_dialogs[i].parent==r) ++roots;
    if(roots!=1 || !gui_roots_match_found(&menu->found)) return FALSE;
    *panel=p;*context=c;*root=r;return TRUE;
}
/* Check only the current MainView and its unique direct window. Showing0 is
 * a valid state, not a failure or permission to bypass a later modal/view. */
static BOOL ng_find_checked(const Menu *menu,uintptr_t *window,NewGameModel *out) {
    uintptr_t panel=0,context=0,root=0,found=0,children[256];uint32_t count=0;
    NewGameLayout l={0};NewGameModel first={0},second={0};
    if(!window || !out) return FALSE;
    *window=0;ZeroMemory(out,sizeof(*out));
    if(!ng_panel(menu,&panel,&context,&root)) return FALSE;
    l.panel=panel;
    if(!ng_model(&l,&first) || !gui_tree_children(panel,children,&count)) return FALSE;
    for(unsigned i=0;i<count;++i) if(ach_vt(children[i],WINDOW_VTABLE_RVA)) {
        uintptr_t c=0;
        if(found || !read_exact(children[i]+0xE0,&c,8) || c!=context) return FALSE;
        found=children[i];
    }
    if(!found || !ng_model(&l,&second) || memcmp(&first,&second,sizeof(first)) ||
       !gui_roots_match_found(&menu->found)) return FALSE;
    *window=found;*out=first;return TRUE;
}
static BOOL ng_alpha(uintptr_t window,BOOL active) {
    float first[2]={0},second[2]={0};
    return read_exact(window+0x110,first,8) && first[0]==(active?1.0f:0.0f) && first[1]==1.0f &&
        read_exact(window+0x110,second,8) && !memcmp(first,second,sizeof(first));
}
/* Structure is the measured 23-node welcome subtree, excluding its panel.
 * Label content alone
 * cannot assign an action; activation also requires ng_button_binding. */
static BOOL ng_layout_state(const Menu *menu,uintptr_t window,BOOL active,NewGameLayout *out) {
    NewGameLayout l={0};NewGameModel main={0};uintptr_t current=0,children[256];uint32_t count=0;
    GuiTreeNode *queue=NULL;unsigned head=0,tail=1;BOOL ok=FALSE;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!menu || !ng_find_checked(menu,&current,&main) || current!=window || main.showing!=(active?1u:0u) ||
       !tool_dialogs_empty(&menu->found) || !ng_panel(menu,&l.panel,&l.context,&l.root) ||
       !ld_flags(window,active?0x4000u:0x4018u) || !ng_alpha(window,active)) return FALSE;
    l.window=window;
    uintptr_t vbox=ach_child(window,0,1,0x630FE00u);
    uintptr_t header=ach_child(vbox,0,2,TESTER_ROW_VTABLE_RVA),bodybox=ach_child(vbox,1,2,0x630FE00u);
    l.title=ach_child(header,2,3,TEXT_VTABLE_RVA);l.body=ach_child(bodybox,0,2,TEXT_VTABLE_RVA);
    uintptr_t controls=ach_child(bodybox,1,2,0x630FE00u);
    uintptr_t routes=ach_child(controls,0,2,TESTER_ROW_VTABLE_RVA),footer=ach_child(controls,1,2,TESTER_ROW_VTABLE_RVA);
    l.button[NG_ANY]=ach_child(routes,0,2,BUTTON_VTABLE_RVA);l.button[NG_RECOMMENDED]=ach_child(routes,1,2,BUTTON_VTABLE_RVA);
    l.button[NG_SKIP]=ach_child(footer,0,3,BUTTON_VTABLE_RVA);l.caption[NG_SKIP]=ach_child(footer,1,3,TEXT_VTABLE_RVA);
    l.button[NG_CLOSE]=ach_child(footer,2,3,BUTTON_VTABLE_RVA);
    if(!l.title || !l.body || !l.button[NG_ANY] || !l.button[NG_RECOMMENDED] || !l.button[NG_SKIP] ||
       !l.caption[NG_SKIP] || !l.button[NG_CLOSE]) return FALSE;
    for(unsigned i=0;i<4;++i) if(i!=NG_SKIP) {
        l.caption[i]=ach_child(l.button[i],0,1,TEXT_VTABLE_RVA);
        if(!l.caption[i] || !ld_flags(l.button[i],active?0x4000u:0x4008u)) return FALSE;
    }
    if(!ld_flags(l.button[NG_SKIP],active?0u:8u) || !gui_tree_children(l.button[NG_SKIP],children,&count) || count) return FALSE;
    queue=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,NG_NODE_LIMIT*sizeof(*queue));
    if(!queue) return FALSE;
    queue[0]=(GuiTreeNode){window,l.panel,0};
    while(head<tail) {
        GuiTreeNode n=queue[head++];uintptr_t ctx=0,parent=0,vt=0;
        if(!read_exact(n.address,&vt,8) || !vt || !read_exact(n.address+0xE0,&ctx,8) || ctx!=l.context ||
           !read_exact(n.address+0xF0,&parent,8) || parent!=n.parent ||
           !gui_tree_children(n.address,children,&count) || count>NG_NODE_LIMIT-tail ||
           (count && n.depth>=NG_DEPTH_LIMIT)) goto done;
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].address==children[i]) goto done;
            queue[tail++]=(GuiTreeNode){children[i],n.address,n.depth+1};
        }
    }
    if(tail!=23 || !credits_parent_chain(window,l.context,l.root,active)) goto done;
    for(unsigned i=0;i<4;++i) if(!credits_parent_chain(l.button[i],l.context,l.root,active) ||
        !credits_parent_chain(l.caption[i],l.context,l.root,active)) goto done;
    if(!credits_parent_chain(l.title,l.context,l.root,active) || !credits_parent_chain(l.body,l.context,l.root,active) ||
       !ng_find_checked(menu,&current,&main) || current!=window || main.showing!=(active?1u:0u)) goto done;
    *out=l;ok=TRUE;
done:HeapFree(GetProcessHeap(),0,queue);return ok;
}
static BOOL ng_layout(const Menu *menu,uintptr_t window,NewGameLayout *out) {
    return ng_layout_state(menu,window,TRUE,out);
}
static BOOL ng_snapshot(const Menu *menu,uintptr_t window,NewGameLayout *layout,NewGameModel *model) {
    NewGameLayout first={0},second={0};NewGameModel before={0},after={0};
    if(!layout || !model) return FALSE;
    ZeroMemory(layout,sizeof(*layout));ZeroMemory(model,sizeof(*model));
    if(!ng_layout(menu,window,&first) || !ng_model(&first,&before) || !before.showing ||
       !ng_layout(menu,window,&second) || memcmp(&first,&second,sizeof(first)) ||
       !ng_model(&second,&after) || memcmp(&before,&after,sizeof(before))) return FALSE;
    *layout=first;*model=before;return TRUE;
}
static BOOL ng_hidden(const Menu *menu,uintptr_t window,uintptr_t address) {
    NewGameLayout layout={0};NewGameModel main={0};uintptr_t fresh=0;
    /* Re-find the physical graph before reading any prior window pointer. */
    return window && address && ng_find_checked(menu,&fresh,&main) && fresh==window && main.address==address &&
        !main.showing && ng_layout_state(menu,fresh,FALSE,&layout) && ng_model(&layout,&main) &&
        main.address==address && !main.showing;
}
static BOOL ng_document_load(const Menu *menu,uintptr_t window,NewGameDocument *out) {
    NewGameDocument doc={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ng_snapshot(menu,window,&doc.layout,&doc.model)) return FALSE;
    doc.item[0].kind=NG_TITLE;doc.item[1].kind=NG_BODY;
    for(unsigned i=0;i<4;++i) doc.item[i+2].kind=i;
    doc.count=NG_ITEM_LIMIT;doc.loaded=TRUE;*out=doc;return TRUE;
}
static BOOL ng_document_current(const Menu *menu,const NewGameDocument *doc) {
    NewGameLayout layout={0};NewGameModel model={0};
    return doc && doc->loaded && ng_snapshot(menu,doc->layout.window,&layout,&model) &&
        !memcmp(&layout,&doc->layout,sizeof(layout)) && !memcmp(&model,&doc->model,sizeof(model));
}
/* Scoped public NG/NR presentation only. The measured localization uses
 * exactly #italic <text>#! and #W <text>#!; the engine may replace # by
 * U+0015. Public RPM, not Ghidra, also proved U+0015 T space <name> U+0015 !:
 * new-game-recommended-public-title-diag-12112-20261003.txt.
 * Keep ordinary hashes, words, punctuation and line breaks intact.
 * Unknown engine controls or an incomplete known style fail closed. */
static BOOL ng_plain_rich_text(WCHAR *text,unsigned capacity) {
    unsigned length=0,source=0,dest=0,depth=0;
    if(!text || !capacity) return FALSE;
    while(length<capacity && text[length]) ++length;
    if(length==capacity) goto fail;
    while(source<length) {
        WCHAR marker=text[source];
        if(marker==L'#' || marker==0x15) {
            unsigned token=0;
            if(length-source>=8 && !wmemcmp(text+source+1,L"italic ",7)) token=8;
            else if(length-source>=3 && (text[source+1]==L'W' || text[source+1]==L'T') && text[source+2]==L' ') token=3;
            if(token) {++depth;source+=token;continue;}
            if(length-source>=2 && text[source+1]==L'!' && depth) {
                --depth;source+=2;continue;
            }
            if(marker==0x15) goto fail;
        }
        text[dest++]=text[source++];
    }
    if(depth) goto fail;
    text[dest]=0;return dest!=0;
fail:text[0]=0;return FALSE;
}
static BOOL ng_format(const NewGameDocument *doc,unsigned index,WCHAR out[MAX_TESTER_SPEECH]) {
    NewGameModel fresh={0};WCHAR text[MAX_TESTER_SPEECH]={0};BOOL ok=FALSE;int n=0;
    if(!out) return FALSE;
    out[0]=0;
    if(!doc || !doc->loaded || doc->count!=NG_ITEM_LIMIT || index>=doc->count ||
       !ng_model(&doc->layout,&fresh) || !fresh.showing || memcmp(&fresh,&doc->model,sizeof(fresh)) ||
       !ld_flags(doc->layout.window,0x4000u) || !ng_alpha(doc->layout.window,TRUE) ||
       !credits_parent_chain(doc->layout.window,doc->layout.context,doc->layout.root,TRUE)) goto done;
    unsigned kind=doc->item[index].kind;
    if(kind!=(index==0?NG_TITLE:index==1?NG_BODY:index-2)) goto done;
    uintptr_t text_widget=kind==NG_TITLE?doc->layout.title:kind==NG_BODY?doc->layout.body:doc->layout.caption[kind];
    if(!credits_parent_chain(text_widget,doc->layout.context,doc->layout.root,TRUE) ||
       !ca_widget_text(text_widget,text,MAX_TESTER_SPEECH,FALSE) ||
       !ng_plain_rich_text(text,MAX_TESTER_SPEECH)) goto done;
    if(kind==NG_BODY) {wcscpy(out,text);ok=TRUE;goto done;}
    if(kind==NG_TITLE) n=swprintf(out,MAX_TESTER_SPEECH,L"Nagłówek. %ls",text);
    else if(kind==NG_SKIP) n=swprintf(out,MAX_TESTER_SPEECH,
        L"Pole wyboru. %ls. %ls. Spacja lub Enter zmienia opcję i od razu zapisuje ustawienie pomijania tego okna przy kolejnej nowej grze.",
        text,fresh.skip?L"Zaznaczone":L"Niezaznaczone");
    else if(kind==NG_CLOSE) n=swprintf(out,MAX_TESTER_SPEECH,L"Przycisk. %ls. Enter lub Escape zamyka powitanie i wraca do menu.",text);
    else n=swprintf(out,MAX_TESTER_SPEECH,L"Przycisk. %ls. Enter przygotowuje dalsze przejście; drugi Enter potwierdza.",text);
    ok=n>0 && (unsigned)n<MAX_TESTER_SPEECH;
done:SecureZeroMemory(text,sizeof(text));if(!ok) out[0]=0;return ok;
}
#endif
