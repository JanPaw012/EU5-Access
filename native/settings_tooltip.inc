/* A single ordinary settings-row tooltip is not a modal dialog. Its exact
 * context stack (1C0/stride20), window and typed source are checked twice.
 * All other candidates remain blocking. No tooltip text is inspected.
 * Evidence: Ghidra ContextPushWindowCandidate/ContextClearWindowCandidates,
 * exact instructions and PID50060 open/mouse-out inverse, 7 Oct 2026. */
typedef struct StTooltip {
    uintptr_t context,root,special,window,source,entry,array;
    int32_t capacity;
    unsigned char direct;
    SettingsModel model;
} StTooltip;
static BOOL st_tooltip_layout_sample(const SettingsLayout *layout,const SettingsModel *model,StTooltip *out) {
    StTooltip t={0};uintptr_t parent=0,entry=0;int32_t count=0;
    uint32_t flags=0;float alpha[2]={0};unsigned matches=0;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!layout || !model || !layout->context || model->window!=layout->window ||
       !model->page_count || model->selected_index>=model->page_count)return FALSE;
    uintptr_t context=layout->context;
    t.model=*model;
    if(!ach_vector(context+0x1C0,16,32,&t.array,&count) || count!=1 ||
       !read_exact(context+0x1C8,&t.capacity,4) ||
       !read_exact(t.array,&t.window,8) || !read_exact(t.array+8,&t.source,8) ||
       !read_exact(t.array+16,&t.direct,1) || t.direct!=1 ||
       !read_exact(context+0xE0,&t.special,8) || !object_name_is(t.special,"_tooltip_root_") ||
       !read_exact(t.special+0xE0,&parent,8) || parent!=context ||
       !ach_vt(t.window,0x6315CE8u) || !read_exact(t.window+0xF0,&parent,8) || parent!=t.special ||
       !linked_child(t.special,t.window) || !read_exact(t.window+0xE0,&parent,8) || parent!=context ||
       !read_exact(t.window+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4000u ||
       !read_exact(t.window+0x110,alpha,8) || alpha[0]!=1 || alpha[1]!=1 ||
       !ach_vt(t.source,TEXT_VTABLE_RVA) ||
       (!object_name_is(t.source,"setting_title") && !object_name_is(t.source,"setting_desc")) ||
       !st_attached(layout,t.source) || !st_record(t.source,1532,1,&entry))return FALSE;
    const SettingsPage *page=&t.model.page[t.model.selected_index];
    for(int32_t g=0;g<page->group_count;++g) {
        uintptr_t group=0;
        if(!read_exact(page->groups+8u*g,&group,8))return FALSE;
        if(st_member(group+0x48,ST_ENTRY_LIMIT,entry,NULL))++matches;
    }
    if(matches!=1)return FALSE;
    /* Every other tooltip child must be hidden. Do not accept an unrelated
     * visible tooltip, a second popup, or an unlinked/rebuilt stack. */
    uintptr_t children[256];uint32_t children_count=0;
    if(!gui_tree_children(t.special,children,&children_count))return FALSE;
    for(unsigned i=0;i<children_count;++i)if(children[i]!=t.window) {
        if(!read_exact(children[i]+0xF0,&parent,8) || parent!=t.special ||
           !read_exact(children[i]+0xE0,&parent,8) || parent!=context ||
           !read_exact(children[i]+0xD8,&flags,4) || !(flags&0x18u))return FALSE;
    }
    t.context=context;t.root=layout->root;t.entry=entry;*out=t;return TRUE;
}
static BOOL st_tooltip_sample(const Menu *menu,uintptr_t surface,uintptr_t context,StTooltip *out) {
    SettingsLayout layout={0};SettingsModel model={0};
    if(out)ZeroMemory(out,sizeof(*out));
    return surface && context && object_name_is(surface,"jomini_settings_window") &&
        st_layout(menu,&layout) && layout.window==surface && layout.context==context &&
        st_model(&layout,&model) && st_tooltip_layout_sample(&layout,&model,out);
}
static BOOL st_owned_tooltip(const Menu *menu,uintptr_t surface,uintptr_t context,StTooltip *out) {
    StTooltip a={0},b={0};
    if(out)ZeroMemory(out,sizeof(*out));
    if(!st_tooltip_sample(menu,surface,context,&a) || !st_tooltip_sample(menu,surface,context,&b) ||
       memcmp(&a,&b,sizeof(a)))return FALSE;
    if(out)*out=a;return TRUE;
}
