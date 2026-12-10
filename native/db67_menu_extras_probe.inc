/* Metadata-only inventory of the retained public mainmenu_panel. Never reads
 * applied Textbox strings, editors, E8 controllers or account SDK values. */
static void mp_menu_metadata(const Menu *menu){
    S67Node nodes[512];unsigned head=0,tail=1;BOOL okay=FALSE;
    ZeroMemory(nodes,sizeof(nodes));nodes[0].address=menu->panel;
    if(!read_exact(menu->panel+0xF0,&nodes[0].parent,8))goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    while(head<tail){S67Node *n=&nodes[head++];uintptr_t parent=0,ch[256];uint32_t count=0;
        if(!read_exact(n->address,&n->vt,8) || n->vt<tester_base || n->vt>=tester_base+DB67_SIZE_OF_IMAGE ||
           !read_exact(n->address+0xF0,&parent,8) || parent!=n->parent || !linked_child(parent,n->address) ||
           !read_exact(n->address+0xE0,&n->context,8) || !read_exact(n->address+0xD8,&n->flags,4) ||
           !s67r_string(n->address+0x198,1,n->name) || !gui_tree_children(n->address,ch,&count) || tail+count>512 || (count && n->depth>=24))goto finish;
        n->count=count;
        if(head>1 && n->context!=nodes[0].context)goto finish;
        for(unsigned i=0;i<count;++i){for(unsigned j=0;j<tail;++j)if(nodes[j].address==ch[i])goto finish;
            nodes[tail++]=(S67Node){.address=ch[i],.parent=n->address,.depth=n->depth+1};}
    }
    okay=TRUE;
 finish:okay=rds_finish(scope,okay);
 done:printf(",\"menu_metadata\":{\"complete\":%s,\"nodes\":[",okay?"true":"false");
    if(okay)for(unsigned i=0;i<tail;++i){S67Node *n=&nodes[i];int parent=-1;for(unsigned j=0;j<i;++j)if(nodes[j].address==n->parent)parent=(int)j;
        printf("%s{\"id\":%u,\"parent\":%d,\"address\":\"%llx\",\"vt_rva\":\"%llx\",\"flags\":%u,\"children\":%u,\"name\":\"",i?",":"",i,parent,(unsigned long long)n->address,(unsigned long long)(n->vt-tester_base),n->flags,n->count);
        for(const unsigned char *p=(const unsigned char *)n->name;*p;++p){if(*p=='"' || *p=='\\')putchar('\\');if(*p>=32 && *p<127)putchar(*p);else printf("\\u%04x",*p);}
        printf("\"}");}
    printf("],\"applied_text_reads\":0,\"controller_reads\":0,\"sdk_reads\":0}");
}
