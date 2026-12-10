/* DB67 hardware tester: exact measured public template, not a generic dialog
 * text collector. Admission of all 26 nodes precedes the three payload reads.
 * All dependencies belong to one RDS proof; failures publish a zero result. */
#ifndef S67_PUBLIC_ICON_RVA
#define S67_PUBLIC_ICON_RVA 0xCCF8168u
#endif
#ifndef S67_TESTER_PROPERTY_KEY_RVA
#define S67_TESTER_PROPERTY_KEY_RVA 0xF556070u
#define S67_TESTER_MODEL_TYPE_RVA 0xFBFBC74u
#define S67_TESTER_CALLBACK_VTABLE_RVA 0xCFA9F68u
#define S67_TESTER_CALLBACK_INVOKE_RVA 0x9ED9710u
#endif
typedef struct S67Tester {
    Tester text;
    uintptr_t nodes[26],context,root,special[2];
    Link chain[32];unsigned depth,locale;
} S67Tester;
static unsigned s67t_caption_locale(const WCHAR *title,const WCHAR *message,const WCHAR *button,BOOL adaptive) {
    const unsigned indices[]={TESTER_LOCALE_POLISH,TESTER_LOCALE_ENGLISH};
    for(unsigned i=0;i<(adaptive?2u:1u);++i){
        const TesterLocale *locale=&tester_locales[indices[i]];
        BOOL button_matches=i?!_wcsicmp(button,locale->button):!wcscmp(button,locale->button);
        if(!wcscmp(title,locale->title) && button_matches &&
           !wcsncmp(message,locale->intro,wcslen(locale->intro)))
            return i?MENU_LOCALE_ENGLISH:MENU_LOCALE_POLISH;
    }
    return 0;
}
static _Thread_local unsigned s67t_read_phase;
static _Thread_local unsigned s67t_context_count,s67t_context_expected,s67t_context_offset;
static BOOL s67t_context(const Menu *menu,const S67Tester *t,BOOL active) {
    const unsigned counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    s67t_read_phase=10;if(!s67r_roots(menu))return FALSE;
    unsigned matches=0;
    for(unsigned r=0;r<2;++r){
        uintptr_t context=0,root=menu->found.tool_dialogs[r].parent,tools=menu->found.tool_dialogs[r].address;
        uintptr_t ch[256];uint32_t count=0;
        if(!read_exact(root+0xE0,&context,8) || !gui_tree_children(tools,ch,&count))return FALSE;
        BOOL owner=context==t->context;
        if(owner){++matches;if(root!=t->root || tools!=t->text.root)return FALSE;}
        s67t_read_phase=11;if(count!=(active && owner?1u:0u) || (count && ch[0]!=t->text.window))return FALSE;
        s67t_read_phase=12;for(unsigned i=0;i<5;++i){uint32_t n;
            s67t_context_offset=counts[i];s67t_context_expected=active && owner && i==1?1u:0u;
            if(!read_exact(context+counts[i],&n,4))return FALSE;s67t_context_count=n;
            if(n!=s67t_context_expected)return FALSE;
        }
        if(active && owner){uintptr_t array=0,window=0;uint32_t cap=0;
            if(!read_exact(context+0x2F0,&array,8) || !read_exact(context+0x2F8,&cap,4) || cap<1 || cap>65536 ||
               !s67r_pointer(array) || !read_exact(array,&window,8) || window!=t->text.window)return FALSE;
        }
    }
    return matches==1;
}
/* Input gates belong to activation, not public reading. A focused child of
 * this exact modal is permitted; capture/drag and foreign focus are refused. */
static BOOL s67t_input_context(const Menu *menu,const S67Tester *t) {
    const unsigned offsets[5]={0x118,0x120,0x130,0x148,0x150};
    for(unsigned r=0;r<2;++r){uintptr_t context=0,pointer=0;
        if(!read_exact(menu->found.tool_dialogs[r].parent+0xE0,&context,8))return FALSE;
        for(unsigned i=0;i<5;++i){
            if(!read_exact(context+offsets[i],&pointer,8))return FALSE;
            if(!pointer)continue;if(i>=2 || context!=t->context)return FALSE;
            BOOL known=FALSE;for(unsigned j=0;j<26;++j)if(t->nodes[j]==pointer)known=TRUE;
            if(!known)return FALSE;
        }
    }
    return TRUE;
}
/* Tooltip roots remain populated by native templates even without a popup.
 * Bind exact roots here; only the native picker decides current occlusion. */
static BOOL s67t_special_roots(const Menu *menu,S67Tester *t) {
    for(unsigned r=0;r<2;++r){uintptr_t context=0,special=0;
        if(!s67r_tooltip_root(menu,r,&special,&context))return FALSE;
        t->special[r]=special;
    }
    return t->special[0]!=t->special[1];
}
static BOOL s67t_read_inner(const Menu *menu,S67Tester *out) {
    static const unsigned type[26]={DB67_VT_WINDOW_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,
        S67_PUBLIC_ICON_RVA,DB67_VT_BUTTON_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_VBOX_RVA,
        DB67_VT_VBOX_RVA,DB67_VT_HBOX_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,
        DB67_VT_UBER_WIDGET_RVA,DB67_VT_BUTTON_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_UBER_WIDGET_RVA,
        DB67_VT_UBER_WIDGET_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_HBOX_RVA,DB67_VT_HBOX_RVA,
        DB67_VT_TEXT_RVA,DB67_VT_TEXT_RVA,S67_PUBLIC_ICON_RVA,S67_PUBLIC_ICON_RVA,S67_PUBLIC_ICON_RVA,DB67_VT_TEXT_RVA};
    static const unsigned parent[26]={0,0,0,1,1,2,2,5,6,6,7,8,8,9,10,10,10,10,10,11,13,18,19,19,19,19};
    static const unsigned children[26]={2,2,2,0,0,1,2,1,2,1,5,1,0,1,0,0,0,0,1,4,0,0,0,0,0,0};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);unsigned found=0;
    s67t_read_phase=1;if(!s67r_roots(menu))return FALSE;
    for(unsigned r=0;r<2;++r){uintptr_t ch[256];uint32_t count=0;
        if(!gui_tree_children(menu->found.tool_dialogs[r].address,ch,&count) || count>1)return FALSE;
        if(!count)continue;if(++found!=1)return FALSE;
        out->text.root=menu->found.tool_dialogs[r].address;out->text.window=ch[0];out->root=menu->found.tool_dialogs[r].parent;
    }
    s67t_read_phase=2;if(found!=1 || !read_exact(out->root+0xE0,&out->context,8))return FALSE;
    out->nodes[0]=out->text.window;unsigned tail=1;
    for(unsigned i=0;i<26;++i){s67t_read_phase=100+i;uintptr_t at=out->nodes[i],vt,owner,up,ch[256];uint32_t count=0;char name[64];
        if(i>=tail || !read_exact(at,&vt,8) || vt!=base+S67_READ_RVA(type[i]) || !read_exact(at+0xE0,&owner,8) || owner!=out->context ||
           !read_exact(at+0xF0,&up,8) || up!=(i?out->nodes[parent[i]]:out->text.root) ||
           !s67r_string(at+0x198,1,name) || strcmp(name,i==11?"contents":"") ||
           !gui_tree_children(at,ch,&count) || count!=children[i] || tail+count>26)return FALSE;
        for(unsigned j=0;j<count;++j){for(unsigned k=0;k<tail;++k)if(ch[j]==out->nodes[k])return FALSE;out->nodes[tail++]=ch[j];}
    }
    s67t_read_phase=3;if(tail!=26)return FALSE;
    out->text.ok_button=out->nodes[13];out->text.ok_text=out->nodes[20];out->text.title=out->nodes[21];out->text.message=out->nodes[25];
    uintptr_t caption=0;
    if(!read_exact(out->text.ok_button+DB67_BUTTON_CAPTION_OFFSET,&caption,8) || caption!=out->text.ok_text ||
       !s67t_context(menu,out,TRUE) || !s67t_special_roots(menu,out) ||
       !s67r_chain(out->text.ok_text,out->context,out->root,TRUE,out->chain,&out->depth) || out->depth!=8 || out->chain[5].address!=out->text.window)return FALSE;
    s67t_read_phase=4;Link chain[32];unsigned depth=0;
    if(!s67r_chain(out->text.title,out->context,out->root,TRUE,chain,&depth) ||
       !s67r_chain(out->text.message,out->context,out->root,TRUE,chain,&depth))return FALSE;
    s67t_read_phase=5;WCHAR title[MAX_TESTER_TEXT],button[MAX_TESTER_TEXT];
    BOOL okay=read_text_field(out->text.title,title) && read_text_field(out->text.ok_text,button) &&
        read_text_field(out->text.message,out->text.message_text);
    if(okay)out->locale=s67t_caption_locale(title,out->text.message_text,button,S67_READ_ADAPTIVE);
    okay=okay && out->locale!=0;
    if(okay){wcscpy(out->text.title_text,title);wcscpy(out->text.button_text,button);}
    SecureZeroMemory(title,sizeof(title));SecureZeroMemory(button,sizeof(button));if(okay)s67t_read_phase=0;return okay;
}
static BOOL s67t_read(const Menu *menu,S67Tester *out) {
    if(!menu || !out)return FALSE;ZeroMemory(out,sizeof(*out));RdsScope *scope=rds_begin();if(!scope)return FALSE;
    if(!rds_finish(scope,s67t_read_inner(menu,out))){SecureZeroMemory(out,sizeof(*out));return FALSE;}return TRUE;
}
typedef struct S67TesterBinding {uintptr_t list,records,model,callback;} S67TesterBinding;
/* Ghidra 79AAE50/90D56B0: 38h dictionary entries, key+8, SAny+10,
 * payload+18. Old 30h entries cannot be used with this EXE. */
#ifndef S67_TESTER_BIND_OBSERVE
#define S67_TESTER_BIND_OBSERVE(stage) ((void)0)
#endif
#ifndef S67_TESTER_BIND_DETAIL
#define S67_TESTER_BIND_DETAIL(stage,a,b) ((void)0)
#endif
static BOOL s67t_binding_inner(const S67Tester *t,S67TesterBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),row=t->nodes[9],table=0,property=0;
    uint32_t mask=0,count=0,capacity=0,type=0,registered=0;unsigned char overflow=0,tag=0,label[16];
    S67_TESTER_BIND_OBSERVE(1);
    if(!read_exact(row+0x1B0,&table,8) || !s67r_pointer(table) || !read_exact(row+0x1BC,&mask,4) ||
       mask>63 || ((mask+1u)&mask) || !read_exact(row+0x1C0,&overflow,1) || overflow>16)return FALSE;
    S67_TESTER_BIND_OBSERVE(2);
    for(unsigned i=0;i<mask+1u+overflow;++i){unsigned char h[16];uintptr_t key=0,kind=0;
        if(!read_exact(table+56u*i,h,16))return FALSE;
        if(!h[4] || h[4]==255)continue;memcpy(&key,h+8,8);
        S67_TESTER_BIND_DETAIL(2,key,0);
        if(key!=base+S67_TESTER_PROPERTY_KEY_RVA)continue;if(property)return FALSE;
        if(!read_exact(table+56u*i+0x10,&kind,8) || (kind&~(uintptr_t)1)!=key)return FALSE;
        property=table+56u*i+0x18;
        if((kind&1) && !read_exact(property,&property,8))return FALSE;
    }
    uintptr_t widget=0,vt=0,method=0,owner=0,nested=0;
    if(!property)return FALSE;
    S67_TESTER_BIND_OBSERVE(3);
    if(!read_exact(property,&out->list,8) || !s67r_pointer(out->list) ||
       !read_exact(out->list+0x90,&out->records,8) || !s67r_pointer(out->records) ||
       !read_exact(out->list+0x98,&capacity,4) || !read_exact(out->list+0x9C,&count,4) || count!=1 || capacity<count || capacity>128 ||
       !read_exact(out->records,&widget,8) || widget!=t->text.ok_button)return FALSE;
    S67_TESTER_BIND_OBSERVE(4);
    if(!read_exact(out->records+0x38,&tag,1) || !read_exact(out->records+0x40,&type,4) ||
       !read_exact(base+S67_TESTER_MODEL_TYPE_RVA,&registered,4))return FALSE;
    S67_TESTER_BIND_DETAIL(4,type,registered);
    if(tag!=1 || !registered || type!=registered)return FALSE;
    S67_TESTER_BIND_OBSERVE(5);
    if(!read_exact(out->records+8,&out->model,8) || !s67r_pointer(out->model) || !read_exact(out->model,label,16) ||
       label[0]!='O' || label[1]!='K' || label[2] || label[15]!=2 ||
       !read_exact(out->model+0x48,&out->callback,8) || !s67r_pointer(out->callback))return FALSE;
    S67_TESTER_BIND_OBSERVE(6);
    if(!read_exact(out->callback,&vt,8))return FALSE;
    S67_TESTER_BIND_DETAIL(6,vt,0);
    if(vt!=base+S67_TESTER_CALLBACK_VTABLE_RVA ||
       !read_exact(vt+0x10,&method,8) || method!=base+S67_TESTER_CALLBACK_INVOKE_RVA ||
       !read_exact(out->callback+8,&owner,8) || owner!=t->text.window ||
       !read_exact(out->callback+0x48,&nested,8) || nested)return FALSE;
    S67_TESTER_BIND_OBSERVE(0);
    return TRUE;
}
static BOOL s67t_binding(const S67Tester *t,S67TesterBinding *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));if(!t)return FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    if(!rds_finish(scope,s67t_binding_inner(t,out))){SecureZeroMemory(out,sizeof(*out));return FALSE;}return TRUE;
}
static BOOL s67t_same(const S67Tester *a,const S67Tester *b) {
    return a->text.root==b->text.root && a->text.window==b->text.window && a->context==b->context && a->root==b->root &&
        a->text.title==b->text.title && a->text.message==b->text.message && a->text.ok_button==b->text.ok_button &&
        a->text.ok_text==b->text.ok_text && !memcmp(a->nodes,b->nodes,sizeof(a->nodes)) &&
        a->special[0]==b->special[0] && a->special[1]==b->special[1] &&
        !wcscmp(a->text.title_text,b->text.title_text) && !wcscmp(a->text.message_text,b->text.message_text) && !wcscmp(a->text.button_text,b->text.button_text);
}
static BOOL s67t_binding_same(const S67TesterBinding *a,const S67TesterBinding *b) {
    return a->list==b->list && a->records==b->records && a->model==b->model && a->callback==b->callback;
}
