/* Research-only public widget metadata. No applied text, editors, account
 * context, SDK, calls or action admission. Shared with the bounded probe. */
typedef struct S67ModsMetadata {
    uintptr_t panel,root,context,layer,window,button[2];unsigned buttons;
    S67Node nodes[512];unsigned count;
} S67ModsMetadata;
static BOOL s67dm_collect(uintptr_t root,uintptr_t parent,uintptr_t context,S67ModsMetadata *out){
    unsigned head=0,tail=1;out->count=0;out->nodes[0]=(S67Node){.address=root,.parent=parent};
    while(head<tail){S67Node *n=&out->nodes[head++];uintptr_t owner=0,actual_parent=0,ch[256];uint32_t count=0;
        if(!read_exact(n->address,&n->vt,8) || n->vt<(uintptr_t)GetModuleHandleW(NULL) || n->vt>=(uintptr_t)GetModuleHandleW(NULL)+DB67_SIZE_OF_IMAGE ||
           !read_exact(n->address+0xE0,&owner,8) || owner!=context || !read_exact(n->address+0xF0,&actual_parent,8) || actual_parent!=n->parent ||
           !linked_child(n->parent,n->address) || !read_exact(n->address+0xD8,&n->flags,4) || !s67r_string(n->address+0x198,1,n->name) ||
           !gui_tree_children(n->address,ch,&count) || tail+count>512 || (count && n->depth>=24))return FALSE;
        n->context=owner;n->count=count;
        for(unsigned i=0;i<count;++i){for(unsigned j=0;j<tail;++j)if(out->nodes[j].address==ch[i])return FALSE;
            out->nodes[tail++]=(S67Node){.address=ch[i],.parent=n->address,.depth=n->depth+1};}
    }
    out->count=tail;return TRUE;
}
static BOOL s67dm_discover(S67Graph *g,S67ModsMetadata *out){
    ZeroMemory(out,sizeof(*out));RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL okay=FALSE;
    if(!s67r_discover(g))goto done;
    out->panel=g->menu.found.panel.address;
    S67Node *panel=s67r_find(g,out->panel);if(!panel)goto done;
    out->context=panel->context;
    for(unsigned r=0;r<g->root_count;++r)if(g->contexts[r]==out->context)out->root=g->roots[r];
    if(!out->root)goto done;
    uintptr_t queue[512]={out->panel};unsigned head=0,tail=1;
    while(head<tail){S67Node *n=s67r_find(g,queue[head++]);uintptr_t ch[256];uint32_t count=0;
        if(!n)goto done;
        if(n->vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_BUTTON_RVA){
            if(!strcmp(n->name,"mods_gui_button")){if(out->buttons==2)goto done;out->button[out->buttons++]=n->address;}
            continue;
        }
        if(n->vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_TEXT_RVA)continue;
        if(!s67r_children(g,n,ch,&count) || tail+count>512)goto done;
        for(unsigned i=0;i<count;++i){for(unsigned j=0;j<tail;++j)if(queue[j]==ch[i])goto done;queue[tail++]=ch[i];}
    }
    for(unsigned i=0;i<g->nodes_count;++i){S67Node *layer=&g->nodes[i];
        if(strcmp(layer->name,"loadsave") || layer->context!=out->context || layer->parent!=out->root)continue;
        if(out->layer || layer->vt!=(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_WIDGET_RVA)goto done;
        out->layer=layer->address;uintptr_t ch[256];uint32_t count=0;
        if(!s67r_children(g,layer,ch,&count))goto done;
        for(unsigned j=0;j<count;++j){S67Node *n=s67r_find(g,ch[j]);
            if(!n || strcmp(n->name,"mods_gui"))continue;
            if(out->window || n->vt!=(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_WINDOW_RVA)goto done;out->window=n->address;
        }
    }
    if(!out->window || !out->buttons || !s67dm_collect(out->window,out->layer,out->context,out))goto done;
    okay=TRUE;
 done:if(!rds_finish(scope,okay)){SecureZeroMemory(out,sizeof(*out));return FALSE;}return TRUE;
}
