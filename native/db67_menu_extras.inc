/* Read-only supplemental menu entries. GUI values stay in private speech
 * storage; this module never logs, calls account SDK, loads saves or acts.
 * The original Menu stays ID1..9; presentation may add independently proved
 * Continue, Mods, account GUI and version/checksum entries. */
#ifndef S67_MENU_FLOW_RVA
#define S67_MENU_FLOW_RVA 0xD00F5D8u
#endif
typedef struct S67MenuExtras {
    uintptr_t panel,context,root,cont,caption,continue_top,account,mods[2];unsigned mods_count;
    MenuInfo info;BOOL info_valid;
} S67MenuExtras;
typedef struct S67MenuValues {
    MenuEntries entries;WCHAR cont[64],account[3][64],version[64],checksum[64];
    unsigned account_state;BOOL continue_valid,continue_enabled,mods_valid,info_valid;
} S67MenuValues;
typedef struct S67MenuAccountGui {uintptr_t status,buttons[2],texts[2];unsigned state;} S67MenuAccountGui;
static BOOL s67m_chain(uintptr_t at,uintptr_t context,uintptr_t root,uintptr_t disabled){
    Link links[32];unsigned depth=0;
    if(!s67r_chain(at,context,root,FALSE,links,&depth))return FALSE;
    BOOL below=disabled!=0;
    for(unsigned i=0;i<depth;++i){uint32_t flags=0;float alpha[2];
        if(!read_exact(links[i].address+0xD8,&flags,4) || (flags&0x18u) ||
           ((flags&2u) && !below && links[i].vtable!=(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_TEXT_RVA) ||
           !read_exact(links[i].address+0x110,alpha,8) || alpha[0]!=1 || alpha[1]!=1)return FALSE;
        if(links[i].address==disabled)below=FALSE;
    }
    return !below;
}
static BOOL s67m_menu(const S67Snapshot *s){
    if(s->menu_context!=CONTEXT_MENU || !s67r_roots(&s->menu) || !tool_dialogs_empty(&s->menu.found))return FALSE;
    const S67SurfaceNode *pair[2]={&s->surface.view,&s->surface.document};
    for(unsigned i=0;i<2;++i){uint32_t flags=0;uintptr_t parent=0,owner=0;
        if(!pair[i]->address || pair[i]->state!=S67_HIDDEN || !read_exact(pair[i]->address+0xD8,&flags,4) || !(flags&8u) ||
           !read_exact(pair[i]->address+0xF0,&parent,8) || parent!=pair[i]->parent || !linked_child(parent,pair[i]->address) ||
           !read_exact(pair[i]->address+0xE0,&owner,8) || owner!=pair[i]->context)return FALSE;}
    uintptr_t context=0,root=0;
    return read_exact(s->menu.panel+0xE0,&context,8) && read_exact(context+0xD8,&root,8) && s67m_chain(s->menu.panel,context,root,0);
}
static BOOL s67m_text(uintptr_t text,uintptr_t button,uintptr_t context,uintptr_t root,WCHAR out[64]){
    uintptr_t vt=0,parent=0;ZeroMemory(out,64*sizeof(WCHAR));
    return read_exact(text,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_TEXT_RVA &&
        (!button || (read_exact(text+0xF0,&parent,8) && parent==button && linked_child(button,text))) &&
        s67m_chain(text,context,root,button) && menu_info_stable_text(text,out);
}
/* Continue has an unused default caption and two separate declared HBox
 * branches. Select the uniquely active branch; never the first Textbox or
 * button+908. Flow/icon/save details remain unread. */
static BOOL s67m_continue_layout(uintptr_t button,uintptr_t *fallback,uintptr_t *top){
    uintptr_t children[256],vt=0,rows[256],texts[256];uint32_t count=0,n=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);*fallback=*top=0;
    const unsigned types[4]={S67_MENU_FLOW_RVA,DB67_VT_HBOX_RVA,DB67_VT_VBOX_RVA,DB67_VT_TEXT_RVA};
    if(!gui_tree_children(button,children,&count) || count!=4)return FALSE;
    for(unsigned i=0;i<4;++i)if(!read_exact(children[i],&vt,8) || vt!=base+types[i] || !linked_child(button,children[i]))return FALSE;
    if(!gui_tree_children(children[1],texts,&n) || n!=1 || !read_exact(texts[0],&vt,8) || vt!=base+DB67_VT_TEXT_RVA)return FALSE;
    *fallback=texts[0];
    if(!gui_tree_children(children[2],rows,&n) || n!=4 || !read_exact(rows[1],&vt,8) || vt!=base+DB67_VT_HBOX_RVA ||
       !gui_tree_children(rows[1],texts,&n) || n!=2 || !read_exact(texts[0],&vt,8) || vt!=base+DB67_VT_TEXT_RVA)return FALSE;
    *top=texts[0];return TRUE;
}
static BOOL s67m_discover(const S67Snapshot *s,S67MenuExtras *out){
    ZeroMemory(out,sizeof(*out));RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL okay=FALSE;
    if(!s67m_menu(s))goto done;
    out->panel=s->menu.panel;
    if(!read_exact(out->panel+0xE0,&out->context,8) || !read_exact(out->context+0xD8,&out->root,8))goto done;
    GuiTreeNode nodes[512]={{out->panel,s->menu.found.panel.parent,0}};unsigned head=0,tail=1,cont_seen=0,account_seen=0,mods_seen=0;
    while(head<tail){GuiTreeNode n=nodes[head++];uintptr_t vt=0,owner=0,parent=0,ch[256];uint32_t count=0;char name[64];
        if(!read_exact(n.address,&vt,8) || !read_exact(n.address+0xE0,&owner,8) || owner!=out->context ||
           !read_exact(n.address+0xF0,&parent,8) || parent!=n.parent || !linked_child(parent,n.address) ||
           !s67r_string(n.address+0x198,1,name))goto done;
        if(!strcmp(name,"continue_button")){
            ++cont_seen;
            if(cont_seen==1 && vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_BUTTON_RVA && s67m_continue_layout(n.address,&out->caption,&out->continue_top))out->cont=n.address;
            else out->cont=out->caption=out->continue_top=0;}
        if(!strcmp(name,"mods_gui_button")){
            ++mods_seen;
            if(mods_seen<=2 && out->mods_count<2 && vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_BUTTON_RVA)out->mods[out->mods_count++]=n.address;
            else out->mods_count=3;}
        if(!strcmp(name,"account_test")){++account_seen;out->account=account_seen==1 && vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_UBER_WIDGET_RVA?n.address:0;}
        if(vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_TEXT_RVA || vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_BUTTON_RVA)continue;
        if(!gui_tree_children(n.address,ch,&count) || tail+count>512 || (count && n.depth>=24))goto done;
        for(unsigned i=0;i<count;++i){for(unsigned j=0;j<tail;++j)if(nodes[j].address==ch[i])goto done;nodes[tail++]=(GuiTreeNode){ch[i],n.address,n.depth+1};}
    }
    if(out->mods_count>2){out->mods_count=0;ZeroMemory(out->mods,sizeof(out->mods));}
    out->info_valid=menu_info_discover(out->panel,&out->info);okay=TRUE;
 done:if(!rds_finish(scope,okay)){SecureZeroMemory(out,sizeof(*out));return FALSE;}return TRUE;
}
/* Classify the displayed GUI variant before reading login_status. No SDK
 * identity/phase claims and no hidden create/login/profile caption reads. */
static BOOL s67m_account_gui(const S67MenuExtras *e,S67MenuAccountGui *g){
    ZeroMemory(g,sizeof(*g));
    uintptr_t widget=0,body=0,status_row=0,row=0,status=0,buttons[4],texts[4],vt=0;uint32_t states[4],count=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!e->account || !menu_account_widget_resolve(e->panel,&widget) || widget!=e->account ||
       !s67m_chain(widget,e->context,e->root,0) || !menu_account_child(widget,4,&body) ||
       !menu_account_child(body,2,&status_row) || !menu_account_child(body,3,&row) ||
       !menu_account_child(status_row,2,&status) || !object_name_is(status,"login_status") ||
       !gui_tree_children(row,buttons,&count) || count!=4)return FALSE;
    for(unsigned i=0;i<4;++i){uintptr_t parent=0;
        if(!read_exact(buttons[i],&vt,8) || vt!=base+DB67_VT_BUTTON_RVA || !read_exact(buttons[i]+0xF0,&parent,8) || parent!=row ||
           !read_exact(buttons[i]+0xD8,&states[i],4) || !menu_account_child(buttons[i],1,&texts[i]) ||
           !read_exact(texts[i],&vt,8) || vt!=base+DB67_VT_TEXT_RVA)return FALSE;
        states[i]&=0xFFFFFu;
    }
    BOOL signed_in=(states[0]==0x18u && states[1]==0x18u && !states[2] && !states[3]);
    BOOL signed_out=!(states[0]&0x18u) && !(states[1]&0x18u) && (states[2]&8u) && (states[3]&8u);
    if(signed_in==signed_out)return FALSE;unsigned first=signed_in?2u:0u;
    if(!read_exact(status,&vt,8) || vt!=base+DB67_VT_TEXT_RVA || !s67m_chain(status,e->context,e->root,0) ||
       !s67m_chain(texts[first],e->context,e->root,buttons[first]) || !s67m_chain(texts[first+1],e->context,e->root,buttons[first+1]))return FALSE;
    *g=(S67MenuAccountGui){status,{buttons[first],buttons[first+1]},{texts[first],texts[first+1]},signed_in?MENU_ACCOUNT_SIGNED_IN:MENU_ACCOUNT_SIGNED_OUT};return TRUE;
}
static BOOL s67m_account(const S67MenuExtras *e,S67MenuValues *v){
    S67MenuAccountGui g;
    if(!s67m_account_gui(e,&g) || !s67m_text(g.status,0,e->context,e->root,v->account[0]) ||
       !s67m_text(g.texts[0],g.buttons[0],e->context,e->root,v->account[1]) ||
       !s67m_text(g.texts[1],g.buttons[1],e->context,e->root,v->account[2]))return FALSE;
    if(g.state==MENU_ACCOUNT_SIGNED_IN?(wcscmp(v->account[1],L"Profil społeczny") || wcscmp(v->account[2],L"Wyloguj się")):
                 (wcscmp(v->account[0],L"Nie zalogowano się") || wcscmp(v->account[1],L"Stwórz konto") || wcscmp(v->account[2],L"Zaloguj się")))return FALSE;
    v->account_state=g.state;return TRUE;
}
static BOOL s67m_read(const S67Snapshot *s,const S67MenuExtras *e,S67MenuValues *out){
    SecureZeroMemory(out,sizeof(*out));
    S67MenuValues v={0};Menu presentation=s->menu;RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL okay=FALSE;
    uintptr_t owner=0,root=0,vt=0;
    if(e->panel!=s->menu.panel || e->mods_count>2 || !s67m_menu(s) || !read_exact(e->panel+0xE0,&owner,8) || owner!=e->context ||
       !read_exact(owner+0xD8,&root,8) || root!=e->root)goto done;
    if(e->cont && read_exact(e->cont,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_BUTTON_RVA && object_name_is(e->cont,"continue_button")){
        uintptr_t caption=0,top=0;uint32_t flags=0;
        if(!s67m_continue_layout(e->cont,&caption,&top) || caption!=e->caption || top!=e->continue_top || !read_exact(e->cont+0xD8,&flags,4))goto done;
        BOOL fallback=s67m_chain(caption,e->context,e->root,e->cont),primary=s67m_chain(top,e->context,e->root,e->cont);
        if(fallback==primary)goto continue_done;
        if(!menu_info_stable_text(fallback?caption:top,v.cont) || wcsncmp(v.cont,L"Kontynuuj",9))goto continue_done;
        v.continue_valid=TRUE;v.continue_enabled=!(flags&2u);
        if(presentation.count>=MENU_COUNT)goto done;
        memmove(presentation.order+1,presentation.order,presentation.count*sizeof(presentation.order[0]));presentation.order[0]=0;++presentation.count;
    }
 continue_done:
    if(!v.continue_valid)SecureZeroMemory(v.cont,sizeof(v.cont));
    for(unsigned i=0;i<e->mods_count && i<2;++i)if(read_exact(e->mods[i],&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+DB67_VT_BUTTON_RVA &&
        object_name_is(e->mods[i],"mods_gui_button") && s67m_chain(e->mods[i],e->context,e->root,e->mods[i]))v.mods_valid=TRUE;
    if(!s67m_account(e,&v)){SecureZeroMemory(v.account,sizeof(v.account));v.account_state=0;}
    BOOL info=e->info_valid && s67m_chain(e->info.chain[0].address,e->context,e->root,0);
    for(unsigned i=MI_LEFT_TEXT_0;info && i<=MI_RIGHT_TEXT_1;++i)info=s67m_chain(e->info.layout[i].address,e->context,e->root,0);
    if(info)v.info_valid=menu_info_read(&e->info,v.version,v.checksum);
    if(!v.info_valid){SecureZeroMemory(v.version,sizeof(v.version));SecureZeroMemory(v.checksum,sizeof(v.checksum));}
    if(!menu_entries_build(&presentation,v.info_valid,v.info_valid,FALSE,v.account_state,&v.entries) ||
       (v.mods_valid && !menu_entries_add_mods(&v.entries)))goto done;
    okay=s67m_menu(s);
 done:okay=rds_finish(scope,okay);if(okay)*out=v;else SecureZeroMemory(out,sizeof(*out));SecureZeroMemory(&v,sizeof(v));return okay;
}
static BOOL s67m_format_display(const S67MenuValues *v,WCHAR labels[MENU_COUNT][64],unsigned index,BOOL opening,
                                BOOL actions,const WCHAR *lead,WCHAR out[MAX_TESTER_SPEECH]){
    if(!out)return FALSE;out[0]=0;
    if(!v || index>=v->entries.count || v->entries.count>MENU_ENTRY_CAPACITY)return FALSE;
    unsigned id=v->entries.ids[index];const WCHAR *value=NULL,*prefix=L"",*kind=L"Przycisk",*detail=L"";
    if(id<10){value=id?labels[id]:v->cont;if(!id && !v->continue_enabled)detail=L" Niedostępny.";}
    else if(id==MENU_ENTRY_MODS_ID)value=L"Mody i DLC";
    else if(id==MENU_ENTRY_ACCOUNT_STATUS_ID){value=v->account[0];prefix=L"Konto: ";kind=L"Informacja";}
    else if(id==MENU_ENTRY_CREATE_ACCOUNT_ID || id==MENU_ENTRY_SOCIAL_PROFILE_ID)value=v->account[1];
    else if(id==MENU_ENTRY_LOGIN_ID || id==MENU_ENTRY_LOGOUT_ID)value=v->account[2];
    else if(id==MENU_ENTRY_VERSION_ID || id==MENU_ENTRY_CHECKSUM_ID){
        value=id==MENU_ENTRY_VERSION_ID?v->version:v->checksum;
        prefix=id==MENU_ENTRY_VERSION_ID?L"Wersja gry: ":L"Suma kontrolna: ";
        if(actions)detail=L" Enter kopiuje do schowka.";else kind=L"Informacja";
    }
    if(!value || !value[0] || !wmemchr(value,0,64))return FALSE;
    int n=swprintf(out,MAX_TESTER_SPEECH,L"%ls%ls%ls%ls. %ls, %u z %u.%ls%ls%ls",lead,opening?L"Menu główne. ":L"",
        prefix,value,kind,index+1,v->entries.count,detail,
        opening?L" Strzałki zmieniają wybór. Home: początek. End: koniec.":L"",
        opening && actions?L" Enter na Twórcach otwiera panel.":L"");
    return n>0 && n<(int)MAX_TESTER_SPEECH;
}
static BOOL s67m_format(const S67MenuValues *v,WCHAR labels[MENU_COUNT][64],unsigned index,BOOL opening,WCHAR out[MAX_TESTER_SPEECH]){
    return s67m_format_display(v,labels,index,opening,TRUE,L"",out);
}
