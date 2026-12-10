/* Only the measured Polish FrontEndCreditsView and its real Back button.
 * Sources: frontend_credits.gui; measured model, ownership and reverse state.
 * This does not read or navigate credits content. */
typedef struct CreditsTarget { uintptr_t view,button,inner,text,context,root; } CreditsTarget;
static BOOL credits_snapshot(const Menu *menu,CreditsTarget *out,BOOL visible) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),view=0,root=0,layer=0;
    ZeroMemory(out,sizeof(*out));
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found) ||
       !menu_panel_attached_to_known_root(menu) || !tool_dialogs_empty(&menu->found)) return FALSE;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t children[256]; uint32_t count;
        uintptr_t candidate_root=menu->found.tool_dialogs[r].parent;
        if(!object_name_is(candidate_root,"_root_") || !gui_tree_children(candidate_root,children,&count)) return FALSE;
        for(unsigned i=0;i<count;++i) if(object_name_is(children[i],"_layer_")) {
            uintptr_t candidates[256]; uint32_t candidate_count;
            if(!gui_tree_children(children[i],candidates,&candidate_count)) return FALSE;
            for(unsigned j=0;j<candidate_count;++j) if(object_name_is(candidates[j],"JominiFrontEndCreditsView")) {
                if(view) return FALSE;
                view=candidates[j]; root=candidate_root; layer=children[i];
            }
        }
    }
    if(!view) return FALSE;
    GuiTreeNode nodes[64]; unsigned head=0,tail=1;
    nodes[0]=(GuiTreeNode){view,layer,0};
    uintptr_t inner=0,button=0,text=0;
    while(head<tail) {
        GuiTreeNode node=nodes[head++]; uintptr_t children[256]; uint32_t count;
        if(object_name_is(node.address,"back_button")) {
            if(inner) return FALSE;
            inner=node.address;
        }
        if(!gui_tree_children(node.address,children,&count) || tail+count>64 || (count && node.depth>=16)) return FALSE;
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(nodes[j].address==children[i]) return FALSE;
            nodes[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    if(!inner || !read_exact(inner+0xF0,&button,8)) return FALSE;
    uintptr_t at=inner,parent,vt,context=0;
    const unsigned vtables[9]={BUTTON_VTABLE_RVA,BUTTON_VTABLE_RVA,TESTER_ROW_VTABLE_RVA,0x630FE00u,
        UBER_WIDGET_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA,WIDGET_VTABLE_RVA,WIDGET_VTABLE_RVA};
    for(unsigned i=0;i<9;++i) {
        uintptr_t current_context;
        if(!read_exact(at,&vt,8) || vt!=base+vtables[i] || !read_exact(at+0xF0,&parent,8) ||
           !read_exact(at+0xE0,&current_context,8) || !current_context || (context && context!=current_context) ||
           (i<8 && (!parent || !linked_child(parent,at))) || (i==8 && parent) ||
           (i==5 && !object_name_is(at,"mainmenu_load")) || (i==6 && at!=view) ||
           (i==7 && at!=layer) || (i==8 && at!=root)) return FALSE;
        context=current_context; at=parent;
    }
    uintptr_t children[256]; uint32_t count,flags;
    if(!gui_tree_children(button,children,&count)) return FALSE;
    for(unsigned i=0;i<count;++i) {
        WCHAR label[64];
        if(!read_exact(children[i],&vt,8)) return FALSE;
        if(vt==base+TEXT_VTABLE_RVA && menu_info_stable_text(children[i],label) && !wcscmp(label,L"Wstecz")) {
            if(text || owning_button(children[i],base+BUTTON_VTABLE_RVA)!=button) return FALSE;
            text=children[i];
        }
    }
    if(!text || !read_exact(view+0xD8,&flags,4) || (visible && (flags&(8u|2u|16u)))) return FALSE;
    out->view=view; out->button=button; out->inner=inner; out->text=text; out->context=context; out->root=root;
    return gui_roots_match_found(&menu->found);
}
