/* Only the previously observed missing-social-profile notification after successful
 * authentication. This is not a generic notification or confirmation reader.
 * GUI/getter evidence: login-jomini-message-confirmed-ghidra-20261002.txt.
 * OnAccept with both callbacks null only marks the notification for removal. */
enum { AM_TITLE,AM_TEXT,AM_ACCEPT,AM_COUNT };
typedef struct AccountMessageLayout {
    uintptr_t window,context,root,model,controller,title,text,ok,parent,records,row,caption,backend;
    uint32_t type;
} AccountMessageLayout;
static const WCHAR am_title[]=L"Nie znaleziono profilu społecznościowego";
static const WCHAR am_body[]=L"Twoje konto nie ma profilu społecznościowego Paradox, który jest wymagany do korzystania z funkcji sieciowych. Utwórz profil i spróbuj ponownie.";

/* Static exact-build expression contract, not a live binding measurement.
 * The generic callback alone cannot distinguish OnAccept from another script.
 * Require a direct non-null notification, no nested calls/arguments/literals,
 * and the concrete OnAccept wrapper. Kinds3/4 both call that wrapper with the
 * same non-null model (351CF30); all other forms fail closed. */
typedef struct AmBindingVector { uintptr_t array; int32_t capacity,count; } AmBindingVector;
typedef struct AmAcceptBinding {
    uintptr_t callback,expression,data,record,wrapper,owner,manager;
    AmBindingVector actions,nested,args,literals,dependencies,records,other[5];
    int32_t iterator[2],index,kind,wrapper_args;
    uint32_t dependency_type,required_type,record_type;
    unsigned char flag,initialized,tag;
} AmAcceptBinding;
static BOOL am_binding_vector(uintptr_t field,unsigned limit,unsigned stride,int expected,AmBindingVector *out) {
    return read_exact(field,&out->array,8) && read_exact(field+8,&out->capacity,4) &&
        read_exact(field+12,&out->count,4) && out->count>=0 && (unsigned)out->count<=limit &&
        (expected<0 || out->count==expected) && out->capacity>=out->count && out->capacity<=4096 &&
        (!out->count || (out->array && out->array<=UINTPTR_MAX-(uintptr_t)out->count*stride));
}
/* Event identity is shared with the playset warning. Its inherited dependency
 * is resolved separately; the account-message wrapper below stays direct. */
static BOOL am_notification_event_sample(uintptr_t button,uint32_t type,BOOL accept,AmAcceptBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),function; const unsigned groups[5]={0x470,0x2D0,0x510,0x2F0,0x3D0};
    if(!button || button>UINTPTR_MAX-0xA08u || !type || type>0xFFFFu || !out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ach_vt(button,BUTTON_VTABLE_RVA) || !read_exact(button+0xA00,&out->manager,8) || out->manager ||
       !am_binding_vector(button+0x310,1,72,1,&out->actions) ||
       !read_exact(button+0x328,out->iterator,8) || out->iterator[0] ||
       out->iterator[1]<0 || out->iterator[1]>out->actions.capacity ||
       !read_exact(out->actions.array+64,&out->callback,8) || out->callback>UINTPTR_MAX-0x18u || !ach_vt(out->callback,0x657D1B0u) ||
       !read_exact(base+0x657D1B0u+0x10,&function,8) || function!=base+0x329F550u ||
       !read_exact(out->callback+8,&out->owner,8) || out->owner!=button ||
       !read_exact(out->callback+0x10,&out->expression,8) || !out->expression || out->expression>UINTPTR_MAX-0xC8u ||
       !read_exact(button+0xE8,&out->data,8) || !out->data || out->data>UINTPTR_MAX-0x102u ||
       !read_exact(out->data+0x101,&out->initialized,1) || out->initialized!=1) return FALSE;
    /* The native primary event runs widget lists. No additional list is
     * permitted to contain an action beside this one validated OnAccept. */
    for(unsigned i=0;i<5;++i) if(!am_binding_vector(button+groups[i],0,72,0,&out->other[i])) return FALSE;
    uintptr_t e=out->expression;
    if(!am_binding_vector(e,0,96,0,&out->nested) || !am_binding_vector(e+0x18,0,32,0,&out->args) ||
       !am_binding_vector(e+0xA0,0,48,0,&out->literals) || !am_binding_vector(e+0xB8,1,8,1,&out->dependencies) ||
       !read_exact(e+0x34,&out->wrapper_args,4) || out->wrapper_args ||
       !read_exact(e+0x38,&out->kind,4) || (out->kind!=3 && out->kind!=4) ||
       !read_exact(e+0x40,&out->wrapper,8) || out->wrapper!=base+(accept?0x2BA0AD0u:0x2BA0AF0u) ||
       !read_exact(e+0x58,&out->required_type,4) || out->required_type!=type ||
       !read_exact(e+0x5C,&out->flag,1) || out->flag ||
       !read_exact(e+0x64,&out->index,4) || out->index ||
       !read_exact(out->dependencies.array,&out->dependency_type,4) || out->dependency_type!=type ||
       !am_binding_vector(out->data+0x90,32,64,-1,&out->records)) return FALSE;
    return TRUE;
}
static BOOL am_notification_binding_sample(uintptr_t button,uintptr_t notification,uint32_t type,BOOL accept,AmAcceptBinding *out) {
    uintptr_t model=0;
    if(!notification || !am_notification_event_sample(button,type,accept,out))return FALSE;
    for(int32_t i=0;i<out->records.count;++i) {
        uintptr_t record=out->records.array+(uintptr_t)i*64; uint32_t record_type;
        if(!read_exact(record+0x38,&record_type,4)) return FALSE;
        if(record_type!=type) continue;
        if(out->record || !read_exact(record+0x30,&out->tag,1) || out->tag!=1 ||
           !read_exact(record,&model,8) || model!=notification) return FALSE;
        out->record=record; out->record_type=record_type;
    }
    return out->record!=0;
}
static BOOL am_accept_binding_sample(uintptr_t button,uintptr_t notification,uint32_t type,AmAcceptBinding *out) {
    return am_notification_binding_sample(button,notification,type,TRUE,out);
}
static BOOL am_direct_accept_binding(uintptr_t button,uintptr_t notification,uint32_t type) {
    AmAcceptBinding before,after;
    return am_accept_binding_sample(button,notification,type,&before) &&
        am_accept_binding_sample(button,notification,type,&after) && !memcmp(&before,&after,sizeof(before));
}

/* The typed value is notification data, not the dialog itself. Validate the
 * reciprocal notification->dialog->notification and dialog->window links. */
static BOOL am_model_at(uintptr_t window,uint32_t registered,AccountMessageLayout *out) {
    uintptr_t data,array,again,selected=0; int32_t count,repeat;
    AccountMessageLayout l={0};
    if(!out || !registered || registered>0xFFFFu || !ach_vt(window,WINDOW_VTABLE_RVA) ||
       !object_name_is(window,"jomini_message") || !read_exact(window+0xE8,&data,8) || !data ||
       !ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t model,controller,owner,notification,accept,decline; uint32_t type; unsigned char tag,closed;
        if(!read_exact(array+64u*i+0x38,&type,4)) return FALSE;
        if(type!=registered) continue;
        if(l.model || !read_exact(array+64u*i+0x30,&tag,1) || tag!=1 ||
           !read_exact(array+64u*i,&model,8) || !model || !read_exact(model+0xE10,&controller,8) ||
           !ach_vt(controller,0x650E908u) || !ach_vt(controller+0x10,0x650F4D0u) ||
           !read_exact(controller+0x28,&owner,8) || owner!=window ||
           !read_exact(controller+0x58,&notification,8) || notification!=model ||
           !read_exact(model+0xCD8,&accept,8) || accept || !read_exact(model+0xD18,&decline,8) || decline ||
           !read_exact(model+0xE08,&closed,1) || closed) return FALSE;
        l.model=model; l.controller=controller; l.type=type; l.records=array; selected=array+64u*i;
    }
    uintptr_t controller,owner,notification,accept,decline,value; unsigned char closed,tag; uint32_t type;
    if(!l.model || !read_exact(window+0xE8,&again,8) || again!=data ||
       !ach_vector(data+0x90,32,64,&again,&repeat) || again!=array || repeat!=count ||
       !read_exact(l.model+0xE10,&controller,8) || controller!=l.controller ||
       !ach_vt(controller,0x650E908u) || !ach_vt(controller+0x10,0x650F4D0u) ||
       !read_exact(controller+0x28,&owner,8) || owner!=window ||
       !read_exact(controller+0x58,&notification,8) || notification!=l.model ||
       !read_exact(l.model+0xCD8,&accept,8) || accept || !read_exact(l.model+0xD18,&decline,8) || decline ||
       !read_exact(l.model+0xE08,&closed,1) || closed ||
       !read_exact(selected,&value,8) || value!=l.model ||
       !read_exact(selected+0x30,&tag,1) || tag!=1 ||
       !read_exact(selected+0x38,&type,4) || type!=registered) return FALSE;
    l.window=window; *out=l; return TRUE;
}

static uintptr_t am_find(const Menu *menu) {
    uintptr_t found=0;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found)) return 0;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t root=menu->found.tool_dialogs[r].parent,ctx,window,parent,layer; uint32_t flags;
        if(!read_exact(root+0xE0,&ctx,8) || !read_exact(ctx+0x110,&window,8)) return 0;
        if(!window || !ach_vt(window,WINDOW_VTABLE_RVA) || !object_name_is(window,"jomini_message")) continue;
        if(found || !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4080u ||
           !read_exact(window+0xF0,&layer,8) || !ach_vt(layer,WIDGET_VTABLE_RVA) ||
           !object_name_is(layer,"windows_layer") || !read_exact(layer+0xF0,&parent,8) || parent!=root ||
           !linked_child(root,layer) || !linked_child(layer,window)) return 0;
        found=window;
    }
    return found;
}

/* This exception is for one reciprocal typed notification and its one actual
 * modal window only. It never relaxes a list count for the main menu. */
static BOOL am_modal_context(const AccountMessageLayout *l) {
    uintptr_t pointer,array,repeat_array; int32_t count,repeat; AccountMessageLayout model; uint32_t flags;
    if(!l || !l->context || !l->root || !am_model_at(l->window,l->type,&model) ||
       model.model!=l->model || model.controller!=l->controller || model.records!=l->records ||
       !read_exact(l->window+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4080u ||
       !read_exact(l->window+0xE0,&pointer,8) || pointer!=l->context ||
       !read_exact(l->context+0xD8,&pointer,8) || pointer!=l->root ||
       !read_exact(l->context+0x110,&pointer,8) || pointer!=l->window ||
       !ach_vector(l->context+0x2C0,32,8,&array,&count) || count!=1 ||
       !read_exact(array,&pointer,8) || pointer!=l->window ||
       !ach_vector(l->context+0x2C0,32,8,&repeat_array,&repeat) || repeat_array!=array || repeat!=count ||
       !read_exact(array,&pointer,8) || pointer!=l->window) return FALSE;
    const unsigned counts[4]={0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned i=0;i<4;++i) { uint32_t n; if(!read_exact(l->context+counts[i],&n,4) || n) return FALSE; }
    const unsigned focus[2]={0x118,0x120},capture[3]={0x130,0x148,0x150};
    for(unsigned i=0;i<2;++i) if(!read_exact(l->context+focus[i],&pointer,8) ||
        (pointer && pointer!=l->window && pointer!=l->ok)) return FALSE;
    for(unsigned i=0;i<3;++i) if(!read_exact(l->context+capture[i],&pointer,8) || pointer) return FALSE;
    return read_exact(l->context+0x110,&pointer,8) && pointer==l->window;
}

static BOOL am_public_layout(AccountMessageLayout *l) {
    GuiTreeNode queue[256]; unsigned head=0,tail=1; WCHAR text[2048];
    queue[0]=(GuiTreeNode){l->window,0,0};
    while(head<tail) {
        GuiTreeNode node=queue[head++]; uintptr_t children[256],vt; uint32_t count;
        if(!read_exact(node.address,&vt,8) || !gui_tree_children(node.address,children,&count) ||
           tail+count>256 || (count && node.depth>=24)) return FALSE;
        if(vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA && ca_widget_text(node.address,text,2048,FALSE)) {
            if(!wcscmp(text,am_title)) { if(l->title) return FALSE; l->title=node.address; }
            else if(!wcscmp(text,am_body)) { if(l->text) return FALSE; l->text=node.address; }
            else if(!wcscmp(text,L"Ponów")) {
                uintptr_t button=owning_button(node.address,(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA); uint32_t flags;
                if(button && read_exact(button+0xD8,&flags,4) && (flags&0xFFFFFu)==0) {
                    if(l->ok) return FALSE; l->ok=button; l->caption=node.address;
                }
            }
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].address==children[i]) return FALSE;
            queue[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    if(!l->title || !l->text || !l->ok || !am_direct_accept_binding(l->ok,l->model,l->type) ||
       !credits_parent_chain(l->title,l->context,l->root,TRUE) ||
       !credits_parent_chain(l->text,l->context,l->root,TRUE) ||
       !credits_parent_chain(l->ok,l->context,l->root,TRUE) || !read_exact(l->ok+0xF0,&l->row,8)) return FALSE;
    uintptr_t children[256]; uint32_t count; unsigned buttons=0,active=0;
    if(!gui_tree_children(l->row,children,&count) || count!=4) return FALSE;
    for(unsigned i=0;i<count;++i) {
        if(!ach_vt(children[i],BUTTON_VTABLE_RVA)) continue;
        uint32_t flags;
        if(!read_exact(children[i]+0xD8,&flags,4)) return FALSE;
        flags&=0xFFFFFu;
        if(buttons==1) { if(children[i]!=l->ok || flags) return FALSE; ++active; }
        else if(flags!=0x18u) return FALSE;
        ++buttons;
    }
    return buttons==3 && active==1;
}

static BOOL am_snapshot(const Menu *menu,uintptr_t window,AccountMessageLayout *out) {
    AccountMessageLayout l={0},repeat; uintptr_t layer,parent,pointer,backend; uint32_t flags,type,phase,again;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found) || !tool_dialogs_empty(&menu->found) ||
       !ach_vt(window,WINDOW_VTABLE_RVA) || !object_name_is(window,"jomini_message") ||
       !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4080u ||
       !read_exact(window+0xE0,&l.context,8) || !l.context || !read_exact(l.context+0xD8,&l.root,8) ||
       !read_exact(window+0xF0,&layer,8) || !ach_vt(layer,WIDGET_VTABLE_RVA) || !object_name_is(layer,"windows_layer") ||
       !read_exact(layer+0xF0,&parent,8) || parent!=l.root || !object_name_is(l.root,"_root_") ||
       !linked_child(l.root,layer) || !linked_child(layer,window) ||
       !credits_parent_chain(window,l.context,l.root,TRUE) || !lg_backend(&backend) ||
       !read_exact(backend+0xF28,&phase,4) || phase!=4 ||
       !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8443EACu,&type,4) || !am_model_at(window,type,&repeat)) return FALSE;
    unsigned roots=0; for(unsigned i=0;i<menu->found.tool_dialog_count;++i) if(menu->found.tool_dialogs[i].parent==l.root) ++roots;
    if(roots!=1) return FALSE;
    l.window=window; l.parent=layer; l.backend=backend; l.model=repeat.model; l.controller=repeat.controller;
    l.records=repeat.records; l.type=type;
    if(!am_public_layout(&l) || !am_modal_context(&l) || !am_model_at(window,type,&repeat) ||
       repeat.model!=l.model || repeat.controller!=l.controller || repeat.records!=l.records ||
       !read_exact(window+0xE0,&pointer,8) || pointer!=l.context ||
       !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4080u ||
       !lg_backend(&pointer) || pointer!=backend || !read_exact(backend+0xF28,&again,4) || again!=phase ||
       !gui_roots_match_found(&menu->found)) return FALSE;
    *out=l; return TRUE;
}

static BOOL am_modal_window(const Menu *menu,uintptr_t context,uintptr_t window) {
    AccountMessageLayout layout;
    return am_snapshot(menu,window,&layout) && layout.context==context && am_modal_context(&layout);
}

static BOOL am_format(const AccountMessageLayout *l,unsigned kind,WCHAR out[MAX_TESTER_SPEECH]) {
    WCHAR text[2048];
    if(kind==AM_TITLE) {
        if(!ca_widget_text(l->title,text,2048,FALSE) || wcscmp(text,am_title)) return FALSE;
        swprintf(out,MAX_TESTER_SPEECH,L"%ls. Komunikat konta.",text);
    } else if(kind==AM_TEXT) {
        if(!ca_widget_text(l->text,text,2048,FALSE) || wcscmp(text,am_body)) return FALSE;
        wcscpy(out,text);
    } else if(kind==AM_ACCEPT) {
        if(!ca_widget_text(l->caption,text,2048,FALSE) || wcscmp(text,L"Ponów")) return FALSE;
        wcscpy(out,L"Ponów. Przycisk. Enter zamyka ten komunikat; utworzenie profilu nie następuje.");
    } else return FALSE;
    return TRUE;
}
