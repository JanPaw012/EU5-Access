#ifndef EU5ACCESS_DLC_MODS_BINDING
#define EU5ACCESS_DLC_MODS_BINDING
/* Exact-build Ghidra EFC670/F09870 and read-only PID38316. This icon button
 * has no textbox. Identify its complete compiled event and typed MainView,
 * not a translated caption. Readers call no game code. No playset/DLC writes. */
typedef struct DlcModsSnapshot {
    uintptr_t panel,button,context,root,front_model,mods,window,manager;
    uintptr_t data,records,record;
    uint32_t type,window_flags;
    int32_t record_count;
    BOOL open;
} DlcModsSnapshot;
static BOOL dm_transition(const DlcModsSnapshot *a,const DlcModsSnapshot *b) {
    return a && b && a->front_model==b->front_model && a->mods==b->mods && a->window==b->window &&
        a->panel==b->panel && a->button==b->button && a->root==b->root && a->context==b->context && a->open!=b->open;
}
static BOOL dm_snapshot_sample(const Menu *menu,DlcModsSnapshot *out) {
    DlcModsSnapshot s={0};uintptr_t owner=0,c=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!menu || menu->found.mods_buttons!=1 || !ng_panel(menu,&s.panel,&s.context,&s.root) ||
       s.panel!=menu->panel || !(s.button=menu->found.mods_button.address) ||
       !ach_vt(s.button,BUTTON_VTABLE_RVA) || !object_name_is(s.button,"mods_gui_button") ||
       !credits_parent_chain(s.button,s.context,s.root,TRUE) ||
       !read_exact(base+0x84179B8u,&s.type,4) || !s.type ||
       !ld_direct_record(s.panel,s.type,&s.data,&s.records,&s.record,&s.front_model,&s.record_count) ||
       !ach_vt(s.front_model,0x6328AA8u) || !ach_vt(s.front_model+0x10,0x6329508u) ||
       !read_exact(s.front_model+0x28,&owner,8) || owner!=s.panel || !ach_pdx_equals(s.front_model+0x40,"mainmenu_panel") ||
       !read_exact(s.front_model+0x60,&s.manager,8) || !ld_pointer(s.manager) ||
       !read_exact(s.front_model+0x80,&s.mods,8) || !ld_pointer(s.mods) ||
       !ach_vt(s.mods,0x6509548u) || !ach_vt(s.mods+0x10,0x6508BB0u) ||
       !read_exact(s.mods+0x28,&s.window,8) || !ld_pointer(s.window) ||
       !ach_vt(s.window,WINDOW_VTABLE_RVA) || !object_name_is(s.window,"mods_gui") ||
       !read_exact(s.window+0xE0,&c,8) || c!=s.context ||
       !credits_parent_chain(s.window,s.context,s.root,FALSE) ||
       !read_exact(s.window+0xD8,&s.window_flags,4))return FALSE;
    s.window_flags&=0xFFFFFu;
    /* Hidden26038 measured; Show/Hide and IsModsOpen operate on hidden bit8.
     * Refuse intermediate/disabled states; active26020 must be checked live. */
    if(s.window_flags!=0x26038u && s.window_flags!=0x26020u)return FALSE;
    s.open=s.window_flags==0x26020u;
    if(s.open && !credits_parent_chain(s.window,s.context,s.root,TRUE))return FALSE;
    if(!gui_roots_match_found(&menu->found))return FALSE;
    *out=s;return TRUE;
}
static BOOL dm_snapshot(const Menu *menu,DlcModsSnapshot *out) {
    DlcModsSnapshot a={0},b={0};if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!dm_snapshot_sample(menu,&a) || !dm_snapshot_sample(menu,&b) || memcmp(&a,&b,sizeof(a)))return FALSE;
    *out=a;return TRUE;
}
typedef struct DlcModsBinding {
    uintptr_t button,target,manager,single,confirm,before,pending,owner,callback,expression,wrapper,action_record;
    AmBindingVector actions,callbacks,contexts,nested,args,literals,dependencies,other[6];
    StBindingNode node[ST_BINDING_DEPTH];
    uint32_t descriptor,dependency,required,codes[3];
    unsigned depth,resolved,panel_depth;
    unsigned char tag,flag,enabled;
    int32_t passed,kind,index;
} DlcModsBinding;
static BOOL dm_binding_sample(const DlcModsSnapshot *s,DlcModsBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),side=0,global=0,vt=0,function=0,widget,child=0;
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!s || !s->button || !s->front_model || !s->type)return FALSE;
    out->button=s->button;out->target=s->front_model;out->wrapper=base+0xF09870u;
    if(!read_exact(s->button+0xA00,&out->manager,8) || !ld_pointer(out->manager) ||
       !read_exact(out->manager+0x88,&out->single,8) || !ld_pointer(out->single) ||
       !ach_vt(out->single,0x631D9B8u) || !read_exact(out->single+0x10,&out->owner,8) || out->owner!=s->button ||
       !read_exact(out->single+0x18,&out->descriptor,4) || out->descriptor ||
       !read_exact(out->manager+0x10,&out->confirm,8) || out->confirm ||
       !read_exact(out->manager+0x130,&out->before,8) || out->before ||
       !read_exact(out->manager+0x170,&out->pending,8) || out->pending ||
       !am_binding_vector(s->button+0xA08,1,0x270,1,&out->actions))return FALSE;
    for(unsigned i=0;i<6;++i)if(!am_binding_vector(s->button+groups[i],0,72,0,&out->other[i]))return FALSE;
    out->action_record=out->actions.array;uintptr_t a=out->action_record;
    if(!read_exact(a+0x268,&out->tag,1) || out->tag || !read_exact(a+0xD0,&out->enabled,1) ||
       !read_exact(a+0xB4,out->codes,12) || out->codes[0] || out->codes[1] || out->codes[2] ||
       !read_exact(a+0xC0,&side,8) || side || !read_exact(a+0xC8,&global,8) || global ||
       !am_binding_vector(a,1,72,1,&out->callbacks) || !am_binding_vector(a+0x20,0,8,0,&out->contexts) ||
       !read_exact(out->callbacks.array+0x40,&out->callback,8) || !ld_pointer(out->callback) ||
       !read_exact(out->callback,&vt,8) || vt!=base+0x630B4B0u ||
       !read_exact(vt+0x10,&function,8) || function!=base+0xE75C20u ||
       !read_exact(out->callback+8,&out->owner,8) || out->owner!=s->button ||
       !read_exact(out->callback+0x10,&out->expression,8) || !ld_pointer(out->expression))return FALSE;
    uintptr_t e=out->expression,wrapper=0;
    if(!am_binding_vector(e,0,96,0,&out->nested) || !am_binding_vector(e+0x18,0,32,0,&out->args) ||
       !am_binding_vector(e+0xA0,0,48,0,&out->literals) || !am_binding_vector(e+0xB8,1,8,1,&out->dependencies) ||
       !read_exact(e+0x34,&out->passed,4) || out->passed || !read_exact(e+0x38,&out->kind,4) || out->kind!=3 ||
       !read_exact(e+0x40,&wrapper,8) || wrapper!=out->wrapper || !read_exact(e+0x58,&out->required,4) || out->required!=s->type ||
       !read_exact(e+0x5C,&out->flag,1) || out->flag || !read_exact(e+0x64,&out->index,4) || out->index ||
       !read_exact(out->dependencies.array,&out->dependency,4) || out->dependency!=s->type)return FALSE;
    widget=s->button;
    while(out->depth<ST_BINDING_DEPTH) {
        for(unsigned i=0;i<out->depth;++i)if(out->node[i].widget==widget)return FALSE;
        StBindingNode *n=&out->node[out->depth++];
        if(!st_binding_node(widget,child,s->type,n) || n->context!=s->context ||
           (n->flags&(8u|2u|16u)) || (n->redirect && n->redirect!=n->parent))return FALSE;
        n->flags&=0xFFFFFu;
        if(!out->panel_depth && !out->resolved && n->supplied) {
            if(n->value!=s->front_model)return FALSE;out->resolved=out->depth;
        }
        if(widget==s->panel) {
            if(out->panel_depth || !out->resolved || n->vtable!=base+UBER_WIDGET_VTABLE_RVA ||
               n->data!=s->data || n->records.array!=s->records || n->records.count!=s->record_count ||
               n->record!=s->record || n->tag!=1 || n->supplied!=1 || n->value!=s->front_model)return FALSE;
            out->panel_depth=out->depth;
        }
        if(widget==s->root)return out->panel_depth && !n->parent && n->vtable==base+WIDGET_VTABLE_RVA;
        if(!n->parent || (!child && !n->record))return FALSE;
        child=widget;widget=n->parent;
    }
    return FALSE;
}
static BOOL dm_binding(const DlcModsSnapshot *s) {
    DlcModsBinding a,b;return dm_binding_sample(s,&a) && dm_binding_sample(s,&b) && !memcmp(&a,&b,sizeof(a));
}
static BOOL dm_menu_entries(const Menu *menu,BOOL version,BOOL checksum,BOOL loading,unsigned account,MenuEntries *out) {
    DlcModsSnapshot s;
    if(!menu_entries_build(menu,version,checksum,loading,account,out))return FALSE;
    return !dm_snapshot(menu,&s) || s.open || !dm_binding(&s) || menu_entries_add_mods(out);
}
#endif
