/* DB67 stage reader. Bounded root/public-menu discovery, then cached reads.
 * No historical scanner/controller, ID0/account/news payload or native call.
 * RDS scopes pin every dependency and repeat all reads twice before publish. */
#include "db67_mode.h"
#ifndef S67_READ_RVA
#define S67_READ_RVA(ROLE) (ROLE)
#define S67_READ_TYPE(RVA) (RVA)
#define S67_READ_ROOT_RVA DB67_ROOT_TABLE_RVA
#define S67_READ_IMAGE_SIZE DB67_SIZE_OF_IMAGE
#endif
#ifndef S67_READ_ADAPTIVE
#define S67_READ_ADAPTIVE FALSE
#endif
#ifndef S67_FRONTEND_WORDS
#define S67_FRONTEND_WORDS(EN,PL) (PL)
#endif
#define S67_NODE_LIMIT 1024u
static BOOL s67r_pointer(uintptr_t at){return at>=0x10000u && at<=UINT64_C(0x00007fffffffffff);}
static BOOL s67r_fail(const char *reason){(void)reason;return FALSE;}
typedef struct S67Node {
    uintptr_t address,vt,parent,context,array;uint32_t flags,count,capacity;
    char name[64];unsigned depth;
} S67Node;
typedef struct S67Graph {
    Menu menu;S67Node nodes[S67_NODE_LIMIT];unsigned nodes_count;
    uintptr_t roots[2],contexts[2],public_button[10];unsigned root_count;
} S67Graph;
static BOOL s67r_string(uintptr_t field,unsigned kind,char value[64]) {(void)kind;
    unsigned char header[16];unsigned length=0;char repeat[64];uintptr_t payload=0;uint32_t n=0,capacity=0;
    ZeroMemory(value,64);
    if(!read_exact(field,header,16))return s67r_fail("string_header");
    if(header[15]&0x80u) {
        memcpy(&payload,header,8);memcpy(&n,header+8,4);memcpy(&capacity,header+12,4);capacity&=0x7fffffffu;
        if(n>63u || capacity<=n || !s67r_pointer(payload))return s67r_fail("string_bounds");
    }
    BOOL okay=pdx_read_utf8(field,value,repeat,63,&length);
    SecureZeroMemory(repeat,sizeof(repeat));SecureZeroMemory(header,sizeof(header));
    return okay || s67r_fail("string_invalid");
}
static S67Node *s67r_find(S67Graph *s,uintptr_t at) {
    for(unsigned i=0;i<s->nodes_count;++i)if(s->nodes[i].address==at)return &s->nodes[i];return NULL;
}
static S67Node *s67r_node(S67Graph *s,uintptr_t at,uintptr_t parent,uintptr_t context,unsigned depth) {
    S67Node *old=s67r_find(s,at);if(old)return old->parent==parent && old->context==context?old:NULL;
    if(s->nodes_count==S67_NODE_LIMIT || depth>32 || !s67r_pointer(at)){s67r_fail("node_budget");return NULL;}
    S67Node value={0};value.address=at;value.depth=depth;
    if(!read_exact(at,&value.vt,8) || value.vt<((uintptr_t)GetModuleHandleW(NULL)) || value.vt>=((uintptr_t)GetModuleHandleW(NULL))+S67_READ_IMAGE_SIZE ||
       !read_exact(at+0xD8,&value.flags,4) || !read_exact(at+0xE0,&value.context,8) ||
       !read_exact(at+0xF0,&value.parent,8) || value.parent!=parent || value.context!=context ||
       !read_exact(at+0xF8,&value.array,8) || !read_exact(at+0x100,&value.capacity,4) ||
       !read_exact(at+0x104,&value.count,4) || value.count>256 || value.capacity<value.count ||
       value.capacity>65536 || (value.count && !s67r_pointer(value.array)) ||
       !s67r_string(at+0x198,1,value.name)){s67r_fail("node_identity");return NULL;}
    s->nodes[s->nodes_count]=value;return &s->nodes[s->nodes_count++];
}
static BOOL s67r_children(S67Graph *s,S67Node *node,uintptr_t children[256],uint32_t *count) {
    if(!child_list(node->address,children,count) || *count!=node->count)return s67r_fail("children_changed");
    for(unsigned i=0;i<*count;++i) {
        for(unsigned j=0;j<i;++j)if(children[i]==children[j])return s67r_fail("duplicate_child");
        S67Node *known=s67r_find(s,children[i]);
        if(known && known->parent!=node->address)return s67r_fail("child_owner");
        if(!s67r_node(s,children[i],node->address,node->context,node->depth+1))return FALSE;
    }
    return gui_tree_children(node->address,children,count) || s67r_fail("child_links");
}
static void s67r_inspect_metadata(uintptr_t address,uintptr_t vt,Found *found) {
    /* This entry never passes Button or Textbox to legacy inspect_object. */
    if(vt==((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(WINDOW_VTABLE_RVA) || vt==((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(WIDGET_VTABLE_RVA))
        inspect_object(address,vt,found,((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(BUTTON_VTABLE_RVA),((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(TEXT_VTABLE_RVA),
                       ((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(WINDOW_VTABLE_RVA),((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(WIDGET_VTABLE_RVA));
}
static BOOL s67r_discover(S67Graph *s) {
    unsigned char table[256];Found *f=&s->menu.found;
    if(!read_exact(((uintptr_t)GetModuleHandleW(NULL))+S67_READ_ROOT_RVA,table,sizeof(table)))return s67r_fail("root_table");
    for(unsigned slot=0;slot<16;++slot) {
        uintptr_t context=0,root=0;if(!gui_root_slot_context(table+slot*16,&context))return s67r_fail("root_slot");
        if(!context)continue;if(s->root_count==2)return s67r_fail("root_count");
        if(!read_exact(context+0xD8,&root,8))return s67r_fail("context_root");
        for(unsigned j=0;j<s->root_count;++j)if(s->roots[j]==root || s->contexts[j]==context)return s67r_fail("duplicate_root");
        S67Node *r=s67r_node(s,root,0,context,0);if(!r || r->vt!=((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(WIDGET_VTABLE_RVA) || strcmp(r->name,"_root_"))return s67r_fail("root_identity");
        s->roots[s->root_count]=root;s->contexts[s->root_count++]=context;
        uintptr_t children[256];uint32_t count=0;unsigned tools=0;
        if(!s67r_children(s,r,children,&count))return FALSE;
        for(unsigned i=0;i<count;++i) {
            S67Node *n=s67r_find(s,children[i]);
            if(!strcmp(n->name,"_tools_dialog_")) {
                if(n->vt!=((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(WIDGET_VTABLE_RVA))return s67r_fail("tool_type");
                s67r_inspect_metadata(n->address,n->vt,f);++tools;
                /* Must register children as metadata, without reading dialog text. */
                uintptr_t ch[256];uint32_t cn=0;if(!s67r_children(s,n,ch,&cn))return FALSE;
            } else if(!strcmp(n->name,"windows_layer") || !strcmp(n->name,"_layer_")) {
                if(n->vt!=((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(WIDGET_VTABLE_RVA))return s67r_fail("layer_type");
                uintptr_t ch[256];uint32_t cn=0;if(!s67r_children(s,n,ch,&cn))return FALSE;
                for(unsigned j=0;j<cn;++j) {
                    S67Node *w=s67r_find(s,ch[j]);
                    if(!strcmp(n->name,"windows_layer"))s67r_inspect_metadata(w->address,w->vt,f);
                    else if(!strcmp(w->name,"mainmenu_panel")) {
                        if(f->panels || w->vt!=((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(UBER_WIDGET_VTABLE_RVA) || !read_candidate(w->address,w->vt,&f->panel))return s67r_fail("panel_identity");
                        ++f->panels;
                    }
                }
            }
        }
        if(tools!=1)return s67r_fail("tool_count");
    }
    if(s->root_count!=2 || f->tool_dialog_count!=2 || f->panels!=1 || !gui_roots_match_found_at((uintptr_t)GetModuleHandleW(NULL)+S67_READ_ROOT_RVA,f))return s67r_fail("root_panel_count");
    return TRUE;
}
static unsigned s67r_caption_locales(unsigned id,const char *caption) {
    return (!strcmp(caption,label_texts[id])?MENU_LOCALE_POLISH:0u) |
        (!strcmp(caption,menu_labels_english[id])?MENU_LOCALE_ENGLISH:0u);
}

static BOOL s67r_panel_for_locales(S67Graph *s,unsigned locales) {
    Found *f=&s->menu.found;uintptr_t queue[S67_NODE_LIMIT];unsigned head=0,tail=1;queue[0]=f->panel.address;
    while(head<tail) {
        S67Node *n=s67r_find(s,queue[head++]);if(!n)return s67r_fail("panel_node_missing");
        if(n->vt==((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(BUTTON_VTABLE_RVA)) {
            unsigned id=0;for(unsigned j=1;j<10;++j)if(button_names[j] && !strcmp(n->name,button_names[j]))id=j;
            if(id){if(++f->buttons[id]!=1 || !read_candidate(n->address,n->vt,&f->button[id]))return s67r_fail("duplicate_button");s->public_button[id]=n->address;}
            /* Non-public buttons (including Continue) cannot expose child text. */
            if(!id && n->name[0])continue;
        }
        if(n->vt==((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(TEXT_VTABLE_RVA))continue;
        uintptr_t children[256];uint32_t count=0;if(!s67r_children(s,n,children,&count) || tail+count>S67_NODE_LIMIT)return s67r_fail("panel_budget");
        for(unsigned i=0;i<count;++i){for(unsigned j=0;j<tail;++j)if(queue[j]==children[i])return s67r_fail("panel_cycle");queue[tail++]=children[i];}
    }
    if(f->buttons[7]!=1)return s67r_fail("settings_button_missing");
    for(unsigned i=0;i<tail;++i) {
        S67Node *n=s67r_find(s,queue[i]);
        if(n->vt==((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(BUTTON_VTABLE_RVA) && !n->name[0] && n->parent==f->button[7].parent &&
           directly_before(n->parent,n->address,f->button[7].address)) {
            if(s->public_button[6])return s67r_fail("anonymous_duplicate");s->public_button[6]=n->address;
        }
    }
    /* Complete public shape admission precedes EVERY caption payload read. */
    for(unsigned id=1;id<10;++id)if(s->public_button[id]) {
        S67Node *button=s67r_find(s,s->public_button[id]);uintptr_t children[256];uint32_t count=0;
        if(!button || !s67r_children(s,button,children,&count) || count!=1)return FALSE;
        S67Node *text=s67r_find(s,children[0]);
        if(!text || text->vt!=(uintptr_t)GetModuleHandleW(NULL)+S67_READ_RVA(TEXT_VTABLE_RVA) ||
           text->parent!=button->address || text->context!=button->context)return FALSE;
    }
    unsigned captions[10]={0};
    for(unsigned i=0;i<tail;++i) {
        S67Node *n=s67r_find(s,queue[i]);if(n->vt!=((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(TEXT_VTABLE_RVA))continue;
        uintptr_t owner=owning_button(n->parent,((uintptr_t)GetModuleHandleW(NULL))+S67_READ_RVA(BUTTON_VTABLE_RVA));unsigned id=0;
        for(unsigned j=1;j<10;++j)if(s->public_button[j] && s->public_button[j]==owner)id=j;
        if(!id)continue;
        if(++captions[id]!=1)return s67r_fail("duplicate_public_textbox");
        char value[64];
        if(!s67r_string(n->address+C0DB_TEXTBOX_APPLIED_TEXT_OFFSET,2,value))return FALSE;
        locales&=s67r_caption_locales(id,value);SecureZeroMemory(value,sizeof(value));
        if(!locales)return s67r_fail("public_literal_mismatch");
        Candidate text;if(!read_candidate(n->address,n->vt,&text))return s67r_fail("caption_identity");
        f->textbox_candidates[f->textbox_candidate_count++]=text;
    }
    if(locales!=MENU_LOCALE_POLISH && locales!=MENU_LOCALE_ENGLISH)return FALSE;
    s->menu.public_locale=locales;
    return TRUE;
}

static BOOL s67r_panel(S67Graph *s) {
    return s67r_panel_for_locales(s,MENU_LOCALE_POLISH);
}

static BOOL s67r_roots(const Menu *menu) {
    unsigned char table[256];uintptr_t roots[2]={0},contexts[2]={0};unsigned used=0;
    if(!menu || !menu->root_snapshot || menu->found.tool_dialog_count!=2 ||
       !read_exact((uintptr_t)GetModuleHandleW(NULL)+S67_READ_ROOT_RVA,table,sizeof(table)))return FALSE;
    for(unsigned i=0;i<16;++i){uintptr_t context=0,root=0;char name[64];
        if(!gui_root_slot_context(table+16*i,&context))return FALSE;if(!context)continue;
        if(used==2 || !read_exact(context+0xD8,&root,8) || !s67r_string(root+0x198,1,name) || strcmp(name,"_root_"))return FALSE;
        for(unsigned j=0;j<used;++j)if(root==roots[j] || context==contexts[j])return FALSE;
        unsigned matches=0;for(unsigned j=0;j<2;++j)if(menu->found.tool_dialogs[j].parent==root)++matches;
        if(matches!=1)return FALSE;roots[used]=root;contexts[used++]=context;
    }
    return used==2 && gui_roots_match_found_at((uintptr_t)GetModuleHandleW(NULL)+S67_READ_ROOT_RVA,&menu->found);
}

static BOOL s67r_tool_dialogs_empty(const Found *found) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    return tool_dialogs_state_with_type(found,0,base+S67_READ_RVA(WIDGET_VTABLE_RVA));
}
static BOOL s67r_label_in_locale(uintptr_t text,const char *polish,const char *english,
                                WCHAR out[64],unsigned *locale) {
    char bytes[64];ZeroMemory(out,64*sizeof(WCHAR));
    *locale=0;
    if(!s67r_string(text+C0DB_TEXTBOX_APPLIED_TEXT_OFFSET,2,bytes))return FALSE;
    unsigned match=!strcmp(bytes,polish)?MENU_LOCALE_POLISH:
        english && !strcmp(bytes,english)?MENU_LOCALE_ENGLISH:0u;
    BOOL okay=match &&
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,out,64)>0;
    SecureZeroMemory(bytes,sizeof(bytes));
    if(okay)*locale=match;else SecureZeroMemory(out,64*sizeof(WCHAR));
    return okay;
}

static BOOL s67r_label(uintptr_t text,const char *expected,WCHAR out[64]) {
    unsigned locale=0;
    return s67r_label_in_locale(text,expected,NULL,out,&locale);
}

static BOOL s67r_back_label(uintptr_t text,WCHAR out[64]) {
    unsigned locale=0;
    return s67r_label_in_locale(text,"Wstecz",S67_READ_ADAPTIVE?"Back":NULL,out,&locale);
}
/* Validate cached bounds and public ownership BEFORE the legacy reader can
 * access its stored Textbox. Missing optional entries retain542F semantics. */
static BOOL s67r_public_menu_cache(const Menu *menu) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),context=0;
    if(!s67r_roots(menu) ||
       !menu_panel_attached_to_root(menu,base+S67_READ_RVA(UBER_WIDGET_VTABLE_RVA),base+S67_READ_RVA(WIDGET_VTABLE_RVA)) ||
       menu->count<3 || menu->count>9 || menu->found.buttons[0] || menu->found.textboxes[0])return FALSE;
    unsigned seen=0;
    if(!read_exact(menu->panel+0xE0,&context,8) || !s67r_pointer(context))return FALSE;
    for(unsigned i=0;i<menu->count;++i){unsigned id=menu->order[i],depth;Candidate button,text;Link chain[32];char name[64];WCHAR label[64];uintptr_t owner;
        if(!id || id>=10 || (seen&(1u<<id)) || (i && id<=menu->order[i-1]) ||
           menu->found.buttons[id]!=1 || menu->found.textboxes[id]!=1 || menu->depths[id]<3 || menu->depths[id]>32)return FALSE;
        seen|=1u<<id;
        if(!read_candidate(menu->found.button[id].address,base+S67_READ_RVA(BUTTON_VTABLE_RVA),&button) || button.parent!=menu->found.button[id].parent ||
           !s67r_string(button.address+0x198,1,name) ||
           (button_names[id]?strcmp(name,button_names[id]):name[0]!=0) ||
           !read_candidate(menu->found.textbox[id].address,base+S67_READ_RVA(TEXT_VTABLE_RVA),&text) || text.parent!=button.address ||
           text.parent!=menu->found.textbox[id].parent || !linked_child(button.address,text.address) ||
           !read_exact(button.address+0xE0,&owner,8) || owner!=context || !read_exact(text.address+0xE0,&owner,8) || owner!=context)return FALSE;
        uintptr_t children[256];uint32_t count=0;
        if(!gui_tree_children(button.address,children,&count) || count!=1 || children[0]!=text.address ||
           !read_chain(text.address,chain,&depth) || depth!=menu->depths[id] || chain[depth-1].address!=menu->panel)return FALSE;
        for(unsigned j=0;j<depth;++j)if(chain[j].address!=menu->chain[id][j].address || chain[j].parent!=menu->chain[id][j].parent ||
           chain[j].vtable!=menu->chain[id][j].vtable || !read_exact(chain[j].address+0xE0,&owner,8) || owner!=context)return FALSE;
        if(id==6 && (button.parent!=menu->found.button[7].parent || !directly_before(button.parent,button.address,menu->found.button[7].address)))return FALSE;
        if(!s67r_label(text.address,menu_public_labels(menu->public_locale)[id],label))return FALSE;
        SecureZeroMemory(label,sizeof(label));
    }
    return (seen&((1u<<1)|(1u<<7)|(1u<<9)))==((1u<<1)|(1u<<7)|(1u<<9));
}

static BOOL s67r_menu_cache(const Menu *menu) {
    return menu->found.settings_windows==1 && menu->found.achievements_windows &&
        menu->found.achievements_windows<=32 && menu->found.achievements_candidate_count<=32 &&
        s67r_public_menu_cache(menu);
}
static Context s67r_menu_read(const Menu *menu,WCHAR labels[MENU_COUNT][64]) {
    ZeroMemory(labels,MENU_COUNT*64*sizeof(WCHAR));
    if(!s67r_menu_cache(menu))return CONTEXT_LOST;
    Context result=read_menu(menu,labels);
    if(result!=CONTEXT_MENU)SecureZeroMemory(labels,MENU_COUNT*64*sizeof(WCHAR));return result;
}
static Context s67_read_menu(const Menu *menu,WCHAR labels[MENU_COUNT][64]) {
    if(!labels)return CONTEXT_LOST;ZeroMemory(labels,MENU_COUNT*64*sizeof(WCHAR));
    RdsScope *scope=rds_begin();if(!scope)return CONTEXT_LOST;
    Context result=s67r_menu_read(menu,labels);
    if(!rds_finish(scope,result!=CONTEXT_LOST)){result=CONTEXT_LOST;SecureZeroMemory(labels,MENU_COUNT*64*sizeof(WCHAR));}
    return result;
}
static BOOL s67r_type(uintptr_t vt) {
    static const unsigned types[]={DB67_VT_WIDGET_RVA,DB67_VT_WINDOW_RVA,DB67_VT_BUTTON_RVA,DB67_VT_TEXT_RVA,
        DB67_VT_UBER_WIDGET_RVA,DB67_VT_HBOX_RVA,DB67_VT_VBOX_RVA,DB67_VT_SCROLL_RVA
#if defined(EU5ACCESS_5D52_SETTINGS_EDIT) && defined(S67_PICK_TESTER_5D52)
        ,S67_PICK_FLOW_RVA,S67_PICK_GRID_RVA,S67_PICK_CHECK_RVA
#endif
#if defined(EU5ACCESS_5D52_UNIFIED_FRONTEND) && defined(S67_PICK_TESTER_5D52)
        ,S67_PICK_SCROLLBAR_RVA,0xCBB4148u,0xCBB13B8u
#endif
    };
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);for(unsigned i=0;i<sizeof(types)/sizeof(types[0]);++i)if(vt==base+S67_READ_RVA(types[i]))return TRUE;return FALSE;
}
static BOOL s67r_chain(uintptr_t start,uintptr_t context,uintptr_t root,BOOL visible,Link links[32],unsigned *depth) {
    *depth=0;uintptr_t at=start;char name[64];
    for(unsigned i=0;i<32;++i){Link value={.address=at};uintptr_t owner;uint32_t flags;float alpha[2];
        if(!s67r_pointer(at))return FALSE;for(unsigned j=0;j<i;++j)if(links[j].address==at)return FALSE;
        if(!read_exact(at,&value.vtable,8) || !s67r_type(value.vtable) || !read_exact(at+0xF0,&value.parent,8) ||
           !read_exact(at+0xE0,&owner,8) || owner!=context || !read_exact(at+0xD8,&flags,4) || !read_exact(at+0x110,alpha,8))return FALSE;
        if(visible && ((flags&(8u|16u)) || (value.vtable!=(uintptr_t)GetModuleHandleW(NULL)+S67_READ_RVA(TEXT_VTABLE_RVA) && (flags&2u)) ||
           alpha[0]!=1.0f || alpha[1]!=1.0f))return FALSE;
        links[i]=value;
        if(!value.parent){*depth=i+1;return at==root && value.vtable==(uintptr_t)GetModuleHandleW(NULL)+S67_READ_RVA(WIDGET_VTABLE_RVA) &&
            s67r_string(at+0x198,1,name) && !strcmp(name,"_root_");}
        if(!linked_child(value.parent,at))return FALSE;at=value.parent;
    }return FALSE;
}
/* A context has two independent roots: D8 (_root_) and E0
 * (_tooltip_root_). The latter is not a child of the former. */
static BOOL s67r_tooltip_root(const Menu *menu,unsigned slot,uintptr_t *special,uintptr_t *context) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),root,actual=0,vt=0,parent=0,owner=0;char name[64];
    *special=*context=0;
    if(!menu || !menu->root_snapshot || menu->found.tool_dialog_count!=2 || slot>=2)return FALSE;
    root=menu->found.tool_dialogs[slot].parent;
    if(!read_exact(root+0xE0,context,8) || !s67r_pointer(*context) || !read_exact(*context+0xD8,&actual,8) || actual!=root ||
       !read_exact(*context+0xE0,special,8) || !s67r_pointer(*special) ||
       !read_exact(*special,&vt,8) || vt!=base+S67_READ_RVA(DB67_VT_WIDGET_RVA) || !read_exact(*special+0xF0,&parent,8) || parent ||
       !read_exact(*special+0xE0,&owner,8) || owner!=*context ||
       !s67r_string(*special+0x198,1,name) || strcmp(name,"_tooltip_root_")){*special=*context=0;return FALSE;}
    return TRUE;
}
/* Metadata only; the caller owns the surrounding RDS scope and native-call
 * admission. Never broadens ordinary menu ancestry or visibility matching. */
static BOOL s67r_geometry_chain(const Menu *menu,uintptr_t widget,Link out[32],unsigned *depth) {
    Link chain[32];unsigned n=0;uintptr_t context=0,root=0;BOOL known=FALSE;
    *depth=0;ZeroMemory(out,32*sizeof(*out));
    if(!menu || !menu->root_snapshot || menu->found.tool_dialog_count!=2 ||
       !read_exact(widget+0xE0,&context,8) || !read_exact(context+0xD8,&root,8))return FALSE;
    for(unsigned i=0;i<2;++i)if(root==menu->found.tool_dialogs[i].parent){
        uintptr_t special=0,owner=0;if(!s67r_tooltip_root(menu,i,&special,&owner) || owner!=context)return FALSE;
        known=TRUE;if(widget==special){chain[0]=(Link){widget,(uintptr_t)GetModuleHandleW(NULL)+S67_READ_RVA(DB67_VT_WIDGET_RVA),0};n=1;}
    }
    if(!known || (!n && !s67r_chain(widget,context,root,FALSE,chain,&n)))return FALSE;
    memcpy(out,chain,n*sizeof(*out));*depth=n;return TRUE;
}
static BOOL s67r_surface_node(const S67Node *node,uintptr_t root,S67SurfaceNode *out) {
    Link chain[32];unsigned depth=0;ZeroMemory(out,sizeof(*out));
    if(!node)return TRUE;
    if(node->vt!=(uintptr_t)GetModuleHandleW(NULL)+S67_READ_RVA(UBER_WIDGET_VTABLE_RVA) ||
       !s67r_chain(node->address,node->context,root,FALSE,chain,&depth) || depth!=3 ||
       !read_exact(node->address+0x110,out->alpha,8))return FALSE;
    out->address=node->address;out->parent=node->parent;out->context=node->context;out->root=root;out->flags=node->flags;
    out->state=S67_UNRESOLVED;
    if(node->flags&8u)out->state=S67_HIDDEN;
    else if(!(node->flags&(2u|16u)) && out->alpha[0]==1.0f && out->alpha[1]==1.0f &&
        s67r_chain(node->address,node->context,root,TRUE,chain,&depth))out->state=S67_SHOWN;
    return TRUE;
}
static BOOL s67r_surface_graph(const S67Graph *graph,S67Surface *out) {
    const S67Node *role[2]={0};uintptr_t roots[2]={0};ZeroMemory(out,sizeof(*out));
    for(unsigned i=0;i<graph->nodes_count;++i){const S67Node *n=&graph->nodes[i];unsigned kind;
        if(!strcmp(n->name,"JominiFrontEndCreditsView"))kind=0;
        else if(!strcmp(n->name,"JominiCreditsWindow"))kind=1;else continue;
        if(role[kind])return FALSE;
        const S67Node *parent=NULL;for(unsigned j=0;j<graph->nodes_count;++j)if(graph->nodes[j].address==n->parent)parent=&graph->nodes[j];
        if(!parent || strcmp(parent->name,"_layer_"))return FALSE;
        unsigned matches=0;for(unsigned j=0;j<2;++j)if(parent->parent==graph->roots[j] && n->context==graph->contexts[j]){roots[kind]=graph->roots[j];++matches;}
        if(matches!=1)return FALSE;role[kind]=n;
    }
    if(!s67r_surface_node(role[0],roots[0],&out->view) || !s67r_surface_node(role[1],roots[1],&out->document))return FALSE;
    return !role[0] || !role[1] || (roots[0]==roots[1] && role[0]->context==role[1]->context);
}
static BOOL s67r_surface(const Menu *menu,S67Surface *out) {
    ZeroMemory(out,sizeof(*out));if(!s67r_roots(menu) || !menu_panel_attached_to_known_root(menu) || !tool_dialogs_empty(&menu->found))return FALSE;
    S67Graph *graph=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*graph));if(!graph)return FALSE;
    BOOL okay=s67r_discover(graph) && graph->menu.found.panel.address==menu->panel && s67r_surface_graph(graph,out);
    SecureZeroMemory(graph,sizeof(*graph));HeapFree(GetProcessHeap(),0,graph);if(!okay)ZeroMemory(out,sizeof(*out));return okay;
}
static BOOL s67_surface_read(const Menu *menu,S67Surface *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL okay=s67r_surface(menu,out);if(!rds_finish(scope,okay)){ZeroMemory(out,sizeof(*out));return FALSE;}return TRUE;
}
static BOOL s67r_surface_identity(const S67SurfaceNode *a,const S67SurfaceNode *b) {
    return a->address==b->address && a->parent==b->parent && a->context==b->context && a->root==b->root;
}
static BOOL s67_surface_same_identity(const S67Surface *a,const S67Surface *b) {
    return a && b && s67r_surface_identity(&a->view,&b->view) && s67r_surface_identity(&a->document,&b->document);
}
static BOOL s67_discover(S67Snapshot *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));RdsScope *scope=rds_begin();if(!scope)return FALSE;
    S67Graph *graph=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*graph));BOOL okay=FALSE;
    if(!graph)goto done;
    if(!s67r_discover(graph) || !s67r_panel(graph) || !resolve_achievements_window(&graph->menu.found) ||
       !build_menu_from_found(&graph->menu))goto done;
    graph->menu.root_snapshot=TRUE;out->menu=graph->menu;
    out->menu_context=s67r_menu_read(&out->menu,out->labels);if(out->menu_context==CONTEXT_LOST)goto done;
    if(!s67r_surface_graph(graph,&out->surface))goto done;okay=TRUE;
 done:
    if(graph){SecureZeroMemory(graph,sizeof(*graph));HeapFree(GetProcessHeap(),0,graph);}
    if(!rds_finish(scope,okay)){SecureZeroMemory(out,sizeof(*out));return FALSE;}return TRUE;
}
/* A single direct candidate owned by a verified public menu/Back source is
 * an ordinary tooltip, not a modal. NativePick must still reject occlusion.
 * 1C0/stride20/direct16: existing C0DB contract plus DB67 runtime152927. */
static BOOL s67r_owned_tooltip(const Menu *menu,const S67Target *target,uintptr_t context){
    struct {uintptr_t array;uint32_t capacity,count;} list;
    uintptr_t window=0,source=0,vt=0,parent=0,owner=0;unsigned char direct=0;uint32_t flags=0;float alpha[2];
    if(context!=target->context || !read_exact(context+0x1C0,&list,sizeof(list)) || list.count!=1 ||
       list.capacity<1 || list.capacity>16 || !s67r_pointer(list.array) || list.array>UINT64_C(0x00007fffffffffdf) ||
       !read_exact(list.array,&window,8) || !read_exact(list.array+8,&source,8) || !read_exact(list.array+16,&direct,1) || direct!=1)return FALSE;
    BOOL known=FALSE;
    if(target->entry_id==16)known=source==target->button || source==target->inner || source==target->textbox;
    else if(target->entry_id==8)for(unsigned i=0;i<menu->count;++i){unsigned id=menu->order[i];
        if(id && id<10 && (source==menu->found.button[id].address || source==menu->found.textbox[id].address))known=TRUE;}
    if(!known || !s67r_pointer(window) || !read_exact(window,&vt,8) || vt!=(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_UBER_WIDGET_RVA ||
       !read_exact(window+0xF0,&parent,8) || parent!=target->special || !linked_child(parent,window) ||
       !read_exact(window+0xE0,&owner,8) || owner!=context || !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4000u ||
       !read_exact(window+0x110,alpha,8) || alpha[0]!=1 || alpha[1]!=1)return FALSE;
    for(unsigned r=0;r<2;++r){uintptr_t special=0,actual=0;if(!s67r_tooltip_root(menu,r,&special,&actual))return FALSE;
        if(actual==context)return special==target->special;}
    return FALSE;
}
/* Foreign focus/capture, all four priority lists and unowned popups refuse. */
static BOOL s67r_contexts(const Menu *menu,S67Target *target) {
    static const unsigned counts[]={0x2CC,0x2FC,0x314,0x2E4,0x1CC},focuses[]={0x118,0x120},captures[]={0x130,0x148,0x150};
    uintptr_t pointer;char name[64];
    if(!read_exact(target->context+0xD8,&pointer,8) || pointer!=target->root ||
       !read_exact(target->context+0xE0,&target->special,8) || !s67r_pointer(target->special) ||
       !s67r_string(target->special+0x198,1,name) || strcmp(name,"_tooltip_root_"))return FALSE;
    for(unsigned r=0;r<2;++r){uintptr_t context,root=menu->found.tool_dialogs[r].parent;
        if(!read_exact(root+0xE0,&context,8) || !s67r_pointer(context))return FALSE;
        for(unsigned i=0;i<5;++i){uint32_t count;if(!read_exact(context+counts[i],&count,4))return FALSE;
            if(count && (i!=4 || !s67r_owned_tooltip(menu,target,context)))return FALSE;}
        for(unsigned i=0;i<3;++i)if(!read_exact(context+captures[i],&pointer,8) || pointer)return FALSE;
        for(unsigned i=0;i<2;++i){if(!read_exact(context+focuses[i],&pointer,8))return FALSE;if(!pointer)continue;
            if(context!=target->context)return FALSE;
            if(target->entry_id==16){if(pointer!=target->button && pointer!=target->inner)return FALSE;}
            else {BOOL known=FALSE;for(unsigned j=0;j<menu->count;++j)if(pointer==menu->found.button[menu->order[j]].address)known=TRUE;if(!known)return FALSE;}
        }
    }return TRUE;
}
static BOOL s67r_model(S67Target *target) {
    uintptr_t vt,owner;uint32_t primary;
    return read_exact(target->button+0x9F8,&target->manager,8) && s67r_pointer(target->manager) &&
        read_exact(target->manager+0x88,&target->single,8) && s67r_pointer(target->single) &&
        read_exact(target->manager+0x10,&target->confirm,8) && !target->confirm &&
        read_exact(target->single,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_MODE_ACTION_VTABLE_RVA &&
        read_exact(target->single+0x10,&owner,8) && owner==target->button &&
        read_exact(target->single+0x18,&primary,4) && !primary;
}
#ifndef S67_BACK_OBSERVE
#define S67_BACK_OBSERVE(stage,node) ((void)0)
#endif
static BOOL s67r_back(const S67Surface *surface,S67Target *target) {
    GuiTreeNode queue[64]={{surface->view.address,surface->view.parent,0}};unsigned head=0,tail=1;char name[64];
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),inner=0,button=0,text=0;
    while(head<tail){GuiTreeNode n=queue[head++];uintptr_t children[256],vt;uint32_t count;
        S67_BACK_OBSERVE(1,n.address);
        if(!s67r_string(n.address+0x198,1,name) || !read_exact(n.address,&vt,8))return FALSE;
        if(!strcmp(name,"back_button")){if(inner || vt!=base+S67_READ_RVA(BUTTON_VTABLE_RVA))return FALSE;inner=n.address;}
        if(vt==base+S67_READ_RVA(TEXT_VTABLE_RVA))continue;
        if(!gui_tree_children(n.address,children,&count) || tail+count>64 || (count && n.depth>=12))return FALSE;
        for(unsigned i=0;i<count;++i){for(unsigned j=0;j<tail;++j)if(children[i]==queue[j].address)return FALSE;queue[tail++]=(GuiTreeNode){children[i],n.address,n.depth+1};}
    }
    S67_BACK_OBSERVE(2,inner);
    if(!inner || !read_exact(inner+0xF0,&button,8))return FALSE;
    uintptr_t children[256],vt,parent;uint32_t count;
    if(!read_exact(button,&vt,8) || vt!=base+S67_READ_RVA(BUTTON_VTABLE_RVA) || !gui_tree_children(button,children,&count) || count!=2)return FALSE;
    unsigned matched=0;for(unsigned i=0;i<2;++i){if(children[i]==inner){++matched;continue;}
        if(text || !read_exact(children[i],&vt,8) || vt!=base+S67_READ_RVA(TEXT_VTABLE_RVA))return FALSE;text=children[i];}
    if(matched!=1 || !text || !read_exact(inner+0xE0,&parent,8) || parent!=surface->view.context)return FALSE;
    Link inner_chain[32];unsigned inner_depth=0;
    S67_BACK_OBSERVE(3,inner);
    if(!s67r_chain(inner,surface->view.context,surface->view.root,TRUE,inner_chain,&inner_depth) || inner_depth!=9 || inner_chain[1].address!=button)return FALSE;
    target->button=button;target->textbox=text;target->inner=inner;target->context=surface->view.context;target->root=surface->view.root;
    S67_BACK_OBSERVE(4,text);
    if(!s67r_chain(text,target->context,target->root,TRUE,target->chain,&target->depth) || target->depth!=9)return FALSE;
    for(unsigned i=1;i<9;++i)if(inner_chain[i].address!=target->chain[i].address || inner_chain[i].parent!=target->chain[i].parent || inner_chain[i].vtable!=target->chain[i].vtable)return FALSE;
    const unsigned types[9]={TEXT_VTABLE_RVA,BUTTON_VTABLE_RVA,DB67_VT_HBOX_RVA,DB67_VT_VBOX_RVA,
        UBER_WIDGET_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA,WIDGET_VTABLE_RVA,WIDGET_VTABLE_RVA};
    for(unsigned i=0;i<9;++i){S67_BACK_OBSERVE(5,target->chain[i].address);if(target->chain[i].vtable!=base+types[i])return FALSE;}
    S67_BACK_OBSERVE(6,target->chain[5].address);
    if(target->chain[1].address!=button || target->chain[6].address!=surface->view.address ||
       target->chain[7].address!=surface->view.parent || !s67r_string(target->chain[5].address+0x198,1,name) || strcmp(name,"mainmenu_load"))return FALSE;
    /* Read only the uniquely owned public caption, never the document. */
    S67_BACK_OBSERVE(7,text);return s67r_back_label(text,target->label);
}
#ifndef S67_TARGET_OBSERVE
#define S67_TARGET_OBSERVE(stage) ((void)0)
#endif
static BOOL s67r_target(const Menu *menu,unsigned operation,S67Target *out) {
    WCHAR labels[MENU_COUNT][64]={{0}};S67Surface surface={0};BOOL okay=FALSE;ZeroMemory(out,sizeof(*out));
    S67_TARGET_OBSERVE(1);
    if((operation!=8 && operation!=16) || s67r_menu_read(menu,labels)!=CONTEXT_MENU || !s67r_surface(menu,&surface))goto done;
    S67_TARGET_OBSERVE(2);
    out->entry_id=operation;
    if(operation==8){
        if((surface.view.state!=S67_ABSENT && surface.view.state!=S67_HIDDEN) ||
           (surface.document.state!=S67_ABSENT && surface.document.state!=S67_HIDDEN))goto done;
        BOOL found=FALSE;for(unsigned i=0;i<menu->count;++i)if(menu->order[i]==8)found=TRUE;if(!found)goto done;
        out->button=menu->found.button[8].address;out->textbox=menu->found.textbox[8].address;
        if(!read_exact(out->button+0xE0,&out->context,8) || !read_exact(out->context+0xD8,&out->root,8) ||
           !s67r_chain(out->textbox,out->context,out->root,TRUE,out->chain,&out->depth))goto done;
        wcscpy(out->label,labels[8]);
    } else if(surface.view.state!=S67_SHOWN || surface.document.state!=S67_SHOWN || !s67r_back(&surface,out))goto done;
    S67_TARGET_OBSERVE(3);
    if(!s67r_contexts(menu,out))goto done;
    S67_TARGET_OBSERVE(4);
    okay=s67r_model(out);
    if(okay)S67_TARGET_OBSERVE(0);
 done:SecureZeroMemory(labels,sizeof(labels));if(!okay)SecureZeroMemory(out,sizeof(*out));return okay;
}
static BOOL s67_prepare_target(const S67Snapshot *snapshot,unsigned operation,S67Target *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));if(!snapshot)return FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL okay=s67r_target(&snapshot->menu,operation,out);
    if(!rds_finish(scope,okay)){SecureZeroMemory(out,sizeof(*out));return FALSE;}return TRUE;
}
static BOOL s67r_target_equal(const S67Target *a,const S67Target *b) {
    if(a->entry_id!=b->entry_id || a->button!=b->button || a->textbox!=b->textbox || a->inner!=b->inner ||
       a->context!=b->context || a->root!=b->root || a->special!=b->special || a->manager!=b->manager ||
       a->single!=b->single || a->confirm!=b->confirm || a->depth!=b->depth || !a->depth || a->depth>32 ||
       !wmemchr(a->label,0,64) || !wmemchr(b->label,0,64) || wcscmp(a->label,b->label))return FALSE;
    for(unsigned i=0;i<a->depth;++i) {
        if(a->chain[i].address!=b->chain[i].address || a->chain[i].parent!=b->chain[i].parent ||
           a->chain[i].vtable!=b->chain[i].vtable)return FALSE;
    }
    return TRUE;
}
static BOOL s67_target_current(const S67Request *request,S67Target *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));if(!request)return FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;S67Surface surface;
    BOOL okay=s67r_target(&request->menu,request->operation,out) && s67r_target_equal(out,&request->target) &&
        s67r_surface(&request->menu,&surface) && s67_surface_same_identity(&surface,&request->before) &&
        surface.view.state==request->before.view.state && surface.document.state==request->before.document.state;
    if(!rds_finish(scope,okay)){SecureZeroMemory(out,sizeof(*out));return FALSE;}return TRUE;
}
