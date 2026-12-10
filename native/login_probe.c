/* Bounded read-only metadata of an empty login form. Excludes editbox
 * payloads, performs no game calls, writes, input or heap scan. */
#define ACCOUNT_PROBE_TREE_ONLY
#include "create_account_probe.c"

/* --state may be used with a filled form or authenticated profile. Its
 * transitive reads are restricted to GUI structure, fixed main-menu captions
 * and LoginView identity/backend metadata. Do not add lg_layout/lg_snapshot,
 * account readers, TEXT dumps or PdxString payload readers to this path. */
static const char *login_state_object_name(uintptr_t at,uintptr_t vt) {
    static const char *names[]={"_root_","_layer_","windows_layer","_tooltip_root_","_tools_dialog_",
        "mainmenu_panel","login_window","login_window_inner","sdk_editbox","login_entry_email",
        "login_entry_password","create_container","legal_docs_viewer","account_test"};
    if(!at) return "null";
    if(vt!=target_base+BUTTON_VTABLE_RVA && vt!=target_base+TEXT_VTABLE_RVA &&
       vt!=target_base+WINDOW_VTABLE_RVA && vt!=target_base+WIDGET_VTABLE_RVA &&
       vt!=target_base+UBER_WIDGET_VTABLE_RVA && vt!=target_base+0x656DE80u &&
       vt!=target_base+0x630F7E0u) return "unknown";
    for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i) if(object_name_is(at,names[i])) return names[i];
    for(unsigned i=0;i<MENU_COUNT;++i) if(button_names[i] && object_name_is(at,button_names[i])) return button_names[i];
    return "unknown";
}

static BOOL login_state_panel(uintptr_t panel,Found *found) {
    GuiTreeNode queue[GUI_PANEL_NODE_LIMIT]; unsigned head=0,tail=1;
    queue[0]=(GuiTreeNode){panel,0,0};
    while(head<tail) {
        GuiTreeNode node=queue[head++]; uintptr_t vt,parent,children[256]; uint32_t count;
        if(!read_exact(node.address,&vt,8) || !read_exact(node.address+0xF0,&parent,8) ||
           (node.parent && parent!=node.parent)) return FALSE;
        /* Profile/login_status and every account descendant are excluded
         * before inspecting children or a textbox payload. */
        if(object_name_is(node.address,"account_test")) continue;
        if(vt==target_base+BUTTON_VTABLE_RVA)
            inspect_object(node.address,vt,found,target_base+BUTTON_VTABLE_RVA,target_base+TEXT_VTABLE_RVA,
                           target_base+WINDOW_VTABLE_RVA,target_base+WIDGET_VTABLE_RVA);
        if(!gui_tree_children(node.address,children,&count) || tail+count>GUI_PANEL_NODE_LIMIT ||
           (count && node.depth>=GUI_PANEL_DEPTH_LIMIT)) return FALSE;
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].address==children[i]) return FALSE;
            queue[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    /* Only captions owned by already identified ordinary menu buttons may be
     * read by build_menu_from_found/read_menu. No arbitrary TEXT is inspected. */
    for(unsigned n=0;n<tail;++n) {
        Candidate text; uintptr_t owner; BOOL known=FALSE;
        if(!ach_vt(queue[n].address,TEXT_VTABLE_RVA) ||
           !read_candidate(queue[n].address,target_base+TEXT_VTABLE_RVA,&text)) continue;
        owner=owning_button(text.parent,target_base+BUTTON_VTABLE_RVA);
        for(unsigned i=0;i<MENU_COUNT;++i)
            if(found->buttons[i]==1 && owner==found->button[i].address) known=TRUE;
        if(!known && found->buttons[7]==1 && owner) {
            Candidate button;
            known=read_candidate(owner,target_base+BUTTON_VTABLE_RVA,&button) &&
                button.parent==found->button[7].parent &&
                directly_before(button.parent,owner,found->button[7].address);
        }
        if(!known) continue;
        if(found->textbox_candidate_count>=MAX_TEXT_CANDIDATES) return FALSE;
        found->textbox_candidates[found->textbox_candidate_count++]=text;
    }
    return TRUE;
}

static BOOL login_state_roots(Menu *menu,uintptr_t *window,unsigned *matches) {
    if(!discover_gui_dialogs_from_roots(&menu->found) || !gui_roots_match_found(&menu->found)) return FALSE;
    menu->root_snapshot=TRUE;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t root=menu->found.tool_dialogs[r].parent,layers[256]; uint32_t count;
        if(!gui_tree_children(root,layers,&count)) return FALSE;
        for(unsigned i=0;i<count;++i) {
            uintptr_t children[256]; uint32_t n;
            if(object_name_is(layers[i],"windows_layer")) {
                if(!gui_windows_snapshot(layers[i],&menu->found) || !gui_tree_children(layers[i],children,&n)) return FALSE;
                for(unsigned j=0;j<n;++j) if(ach_vt(children[j],WINDOW_VTABLE_RVA) && object_name_is(children[j],"login_window")) {
                    *window=children[j]; ++*matches;
                }
            } else if(object_name_is(layers[i],"_layer_")) {
                if(!gui_tree_children(layers[i],children,&n)) return FALSE;
                for(unsigned j=0;j<n;++j) if(object_name_is(children[j],"mainmenu_panel")) {
                    Candidate panel;
                    if(menu->found.panels || !read_candidate(children[j],target_base+UBER_WIDGET_VTABLE_RVA,&panel) ||
                       panel.parent!=layers[i] || !login_state_panel(children[j],&menu->found)) return FALSE;
                    menu->found.panel=panel; menu->found.panels=1;
                }
            }
        }
    }
    return gui_roots_match_found(&menu->found);
}

/* Metadata-only counterpart of native_surface(menu,panel,0,0,...).
 * Production menu_focus_known may resolve account text for an unknown focus.
 * Avoid that fallback entirely, including a focus change between two reads. */
static BOOL login_state_native_surface(const Menu *menu,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    uintptr_t at=menu->panel,parent,vt,pointer,visited[32]; unsigned depth=0; uint32_t flags,count;
    *context=*root=*special=0;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found) ||
       !menu_panel_attached_to_known_root(menu) || !tool_dialogs_empty(&menu->found)) return FALSE;
    do {
        float alpha[2];
        if(depth>=32 || !read_exact(at,&vt,8) || !read_exact(vt+0x58,&pointer,8) || !ok_game_code(pointer) ||
           !read_exact(at+0xD8,&flags,4) || (flags&(8u|2u|16u)) ||
           !read_exact(at+0x110,alpha,8) || alpha[0]!=1 || alpha[1]!=1 ||
           !read_exact(at+0xE0,&pointer,8) || !pointer ||
           (*context && pointer!=*context) || !read_exact(at+0xF0,&parent,8)) return FALSE;
        *context=pointer;
        for(unsigned i=0;i<depth;++i) if(visited[i]==at) return FALSE;
        visited[depth++]=at;
        if(parent && !linked_child(parent,at)) return FALSE;
        if(!parent) *root=at;
        at=parent;
    } while(at);
    if(!read_exact(*context+0xD8,&pointer,8) || pointer!=*root || !object_name_is(*root,"_root_") ||
       !read_exact(*context+0xE0,special,8) || !object_name_is(*special,"_tooltip_root_")) return FALSE;
    const unsigned counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned i=0;i<5;++i) if(!read_exact(*context+counts[i],&count,4) || count) return FALSE;
    const unsigned offsets[2]={0x118,0x120};
    for(unsigned i=0;i<2;++i) {
        BOOL known=FALSE;
        if(!read_exact(*context+offsets[i],&pointer,8)) return FALSE;
        if(!pointer) continue;
        for(unsigned j=0;j<menu->count;++j) {
            unsigned id=menu->order[j];
            if(id<MENU_COUNT && menu->found.buttons[id]==1 && pointer==menu->found.button[id].address) known=TRUE;
        }
        if(!known) return FALSE;
    }
    const unsigned captures[3]={0x130,0x148,0x150};
    for(unsigned i=0;i<3;++i) if(!read_exact(*context+captures[i],&pointer,8) || pointer) return FALSE;
    return TRUE;
}

static BOOL login_state_context(uintptr_t root) {
    uintptr_t ctx,recorded;
    if(!read_exact(root+0xE0,&ctx,8) || !ctx || !read_exact(ctx+0xD8,&recorded,8) || recorded!=root) return FALSE;
    printf("LOGIN_STATE_CONTEXT context=%llx root=%llx\n",(unsigned long long)ctx,(unsigned long long)root);
    const unsigned pointers[8]={0xD8,0xE0,0x110,0x118,0x120,0x130,0x148,0x150};
    for(unsigned i=0;i<8;++i) {
        uintptr_t pointer=0,vt=0; BOOL vt_ok=FALSE;
        if(!read_exact(ctx+pointers[i],&pointer,8)) return FALSE;
        if(pointer) vt_ok=read_exact(pointer,&vt,8);
        printf("LOGIN_STATE_POINTER offset=%x at=%llx vt=%llx vt_read=%d static_name=%s\n",pointers[i],
            (unsigned long long)pointer,(unsigned long long)(vt_ok?vt-target_base:0),vt_ok,
            vt_ok?login_state_object_name(pointer,vt):pointer?"unknown":"null");
    }
    const unsigned counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned i=0;i<5;++i) {
        uint32_t count;
        if(!read_exact(ctx+counts[i],&count,4)) return FALSE;
        printf("LOGIN_STATE_COUNT offset=%x count=%u\n",counts[i],count);
    }
    return TRUE;
}

static int login_state_probe(DWORD pid,ULONGLONG creation) {
    Menu menu={0}; uintptr_t window=0,ctx=0,root=0,special=0; unsigned matches=0; WCHAR captions[MENU_COUNT][64];
    printf("LOGIN_STATE_METADATA pid=%lu creation=%llu base=%llx sha256=",(unsigned long)pid,
        (unsigned long long)creation,(unsigned long long)target_base);
    for(unsigned i=0;i<sizeof(expected_sha256);++i) printf("%02X",expected_sha256[i]);
    printf(" hash_verified=1 private_fields_read=0 game_calls=0\n");
    BOOL roots_ok=login_state_roots(&menu,&window,&matches);
    printf("LOGIN_STATE_ROOTS verified=%d count=%u window_matches=%u window=%llx\n",roots_ok,
        menu.found.tool_dialog_count,matches,(unsigned long long)window);
    if(!roots_ok) return 15;
    BOOL model_ok=FALSE;
    if(matches==1) {
        LoginLayout identity={.window=window}; LoginModel model;
        uintptr_t owner=0,vt=0,interface=0,children[256]; uint32_t flags=0,inner_flags=0,n=0;
        BOOL window_ok=read_exact(window+0xD8,&flags,4) && gui_tree_children(window,children,&n);
        BOOL inner_ok=window_ok && n==1 && ach_vt(children[0],WINDOW_VTABLE_RVA) &&
            object_name_is(children[0],"login_window_inner") && read_exact(children[0]+0xD8,&inner_flags,4);
        printf("LOGIN_STATE_WINDOW flags_read=%d flags=%x inner_read=%d inner_flags=%x child_count=%u\n",
            window_ok,flags&0xFFFFFu,inner_ok,inner_flags&0xFFFFFu,n);
        model_ok=lg_model(&identity,&model);
        if(model_ok && read_exact(model.address,&vt,8) && read_exact(model.address+0x10,&interface,8) &&
           read_exact(model.address+0x28,&owner,8))
            printf("LOGIN_STATE_MODEL verified=1 at=%llx records=%llx vt=%llx interface=%llx owner28=%llx type=%u backend=%llx state=%u phase=%u cached_phase=%u\n",
                (unsigned long long)model.address,(unsigned long long)model.records,(unsigned long long)(vt-target_base),
                (unsigned long long)(interface-target_base),(unsigned long long)owner,model.type,
                (unsigned long long)model.backend,model.state,model.phase,model.cached_phase);
        else { model_ok=FALSE; printf("LOGIN_STATE_MODEL verified=0\n"); }
    }
    BOOL built=menu.found.tool_dialog_count==GUI_ROOT_EXPECTED_CONTEXTS &&
        resolve_achievements_window(&menu.found) && build_menu_from_found(&menu);
    BOOL recognized=built && read_menu(&menu,captions)==CONTEXT_MENU;
    BOOL evaluated=recognized;
    BOOL surface=evaluated && login_state_native_surface(&menu,&ctx,&root,&special);
    printf("LOGIN_STATE_MENU built=%d recognized=%d menu_native_surface=%d evaluated=%d policy=standard_menu_focus_only context=%llx root=%llx special=%llx\n",
        built,recognized,surface,evaluated,(unsigned long long)ctx,(unsigned long long)root,(unsigned long long)special);
    BOOL contexts_ok=TRUE;
    for(unsigned i=0;i<menu.found.tool_dialog_count;++i)
        if(!login_state_context(menu.found.tool_dialogs[i].parent)) contexts_ok=FALSE;
    BOOL stable=gui_roots_match_found(&menu.found);
    printf("LOGIN_STATE_END roots_stable=%d contexts_read=%d model_verified=%d\n",stable,contexts_ok,model_ok);
    return stable && contexts_ok?0:16;
}

/* Bounded metadata for the menu account area and public notification.
 * Never print the actual login_status value, even when it is a profile name.
 * SDK/account fields and editbox contents are excluded. */
static BOOL login_callback_binding(uintptr_t button,uintptr_t callback,uintptr_t notification) {
    uintptr_t expression,wrapper,dependencies,data,records; int32_t nested,literals,args,passed,kind,index,n,count;
    uint32_t required; unsigned char flag,initialized;
    if(!read_exact(callback+0x10,&expression,8) || !expression ||
       !read_exact(expression+0x40,&wrapper,8) || !read_exact(expression+0x0C,&nested,4) ||
       !read_exact(expression+0xAC,&literals,4) || !read_exact(expression+0x24,&args,4) ||
       !read_exact(expression+0x34,&passed,4) || !read_exact(expression+0x38,&kind,4) ||
       !read_exact(expression+0x58,&required,4) || !read_exact(expression+0x5C,&flag,1) ||
       !read_exact(expression+0x64,&index,4) || !ach_vector(expression+0xB8,32,8,&dependencies,&n) ||
       !read_exact(button+0xE8,&data,8) || !data || !read_exact(data+0x101,&initialized,1) ||
       !ach_vector(data+0x90,32,64,&records,&count)) return FALSE;
    printf("PUBLIC_MESSAGE_BINDING button=%llx callback=%llx expression=%llx wrapper_rva=%llx nested=%d literals=%d args=%d passed=%d kind=%d required_type=%u flag=%u dependency_index=%d dependency_count=%d initialized=%u records=%d\n",
        (unsigned long long)button,(unsigned long long)callback,(unsigned long long)expression,
        (unsigned long long)(wrapper-target_base),nested,literals,args,passed,kind,required,flag,index,n,initialized,count);
    for(int32_t i=0;i<n;++i) {
        uint32_t type; if(!read_exact(dependencies+8u*i,&type,4)) return FALSE;
        printf("PUBLIC_MESSAGE_DEPENDENCY i=%d type=%u selected=%d\n",i,type,i==index);
    }
    for(int32_t i=0;i<count;++i) {
        uintptr_t model; uint32_t type; unsigned char tag;
        if(!read_exact(records+64u*i,&model,8) || !read_exact(records+64u*i+0x30,&tag,1) ||
           !read_exact(records+64u*i+0x38,&type,4)) return FALSE;
        printf("PUBLIC_MESSAGE_BINDING_RECORD i=%d type=%u tag=%u same_notification=%d\n",i,type,tag,notification && model==notification);
    }
    return TRUE;
}
static BOOL login_profile_tree(uintptr_t start,unsigned text_mode) {
    GuiTreeNode queue[1024]; unsigned head=0,tail=1;
    uintptr_t notification=0; uint32_t registered; AccountMessageLayout identity;
    if(text_mode==2 && read_exact(target_base+0x8443EACu,&registered,4) && am_model_at(start,registered,&identity)) notification=identity.model;
    queue[0]=(GuiTreeNode){start,0,0};
    while(head<tail) {
        GuiTreeNode n=queue[head++]; uintptr_t vt,parent,context,children[256]; uint32_t flags,count;
        char name[129],repeat[129]; unsigned length;
        if(!read_exact(n.address,&vt,8) || !read_exact(n.address+0xF0,&parent,8) ||
           (n.parent && parent!=n.parent) || !read_exact(n.address+0xE0,&context,8) ||
           !read_exact(n.address+0xD8,&flags,4) ||
           !pdx_read_utf8(n.address+0x198,name,repeat,128,&length) ||
           !gui_tree_children(n.address,children,&count) || tail+count>1024 || (count && n.depth>=24)) return FALSE;
        printf("PROFILE_NODE i=%u depth=%u at=%llx parent=%llx vt=%llx context=%llx flags=%x count=%u name=%s\n",
            head-1,n.depth,(unsigned long long)n.address,(unsigned long long)parent,
            (unsigned long long)(vt-target_base),(unsigned long long)context,flags&0xFFFFFu,count,name);
        if(vt==target_base+TEXT_VTABLE_RVA &&
           (text_mode==1 || (text_mode==2 && !(flags&(8u|16u))))) {
            WCHAR text[MAX_TESTER_TEXT]; char utf8[16384];
            if(read_text_field(n.address,text) &&
               WideCharToMultiByte(CP_UTF8,0,text,-1,utf8,sizeof(utf8),NULL,NULL)) {
                if(text_mode==1 && !strcmp(name,"login_status"))
                    printf("PROFILE_MENU_STATUS i=%u kind=%s length=%llu value_omitted=1\n",head-1,
                        wcschr(text,L'@')?"email_display":"other_display",(unsigned long long)wcslen(text));
                else printf("%s_TEXT i=%u value=%s\n",text_mode==1?"PROFILE_MENU":"PUBLIC_MESSAGE",head-1,utf8);
            }
            SecureZeroMemory(text,sizeof(text)); SecureZeroMemory(utf8,sizeof(utf8));
        }
        if((n.depth==0 && text_mode==1) || object_name_is(n.address,"jomini_message") ||
           (text_mode==3 && vt==target_base+WINDOW_VTABLE_RVA)) {
            uintptr_t data,records; int32_t number;
            if(!read_exact(n.address+0xE8,&data,8) || !ach_vector(data+0x90,32,64,&records,&number)) return FALSE;
            for(int32_t j=0;j<number;++j) {
                uintptr_t model,model_vt=0,owner10=0,owner28=0,notification=0; uint32_t type; unsigned char tag;
                if(!read_exact(records+64u*j,&model,8) || !read_exact(records+64u*j+0x30,&tag,1) ||
                   !read_exact(records+64u*j+0x38,&type,4)) return FALSE;
                read_exact(model,&model_vt,8); read_exact(model+0x10,&owner10,8);
                read_exact(model+0x28,&owner28,8);
                if(object_name_is(n.address,"jomini_message")) read_exact(model+0x58,&notification,8);
                printf("PROFILE_MODEL window=%llx at=%llx vt_or_backend=%llx owner10=%llx owner28=%llx tag=%u type=%u notification58=%llx\n",
                    (unsigned long long)n.address,(unsigned long long)model,(unsigned long long)(model_vt-target_base),
                    (unsigned long long)owner10,(unsigned long long)owner28,tag,type,(unsigned long long)notification);
                if(object_name_is(n.address,"jomini_message")) {
                    uintptr_t dialog=0,accept=0,decline=0,notification_at=model; unsigned char dismissed=0;
                    if(model_vt==target_base+0x650E908u) notification_at=notification;
                    read_exact(notification_at+0xE10,&dialog,8); read_exact(notification_at+0xCD8,&accept,8);
                    read_exact(notification_at+0xD18,&decline,8); read_exact(notification_at+0xE08,&dismissed,1);
                    printf("PUBLIC_MESSAGE_MODEL notification=%llx dialog=%llx accept=%llx decline=%llx dismissed=%u\n",
                        (unsigned long long)notification_at,(unsigned long long)dialog,(unsigned long long)accept,(unsigned long long)decline,dismissed);
                    if(dialog) {
                        uintptr_t dvt=0,dinterface=0,dwindow=0,dnotification=0;
                        read_exact(dialog,&dvt,8); read_exact(dialog+0x10,&dinterface,8);
                        read_exact(dialog+0x28,&dwindow,8); read_exact(dialog+0x58,&dnotification,8);
                        printf("PUBLIC_MESSAGE_DIALOG vt=%llx interface=%llx window=%llx notification=%llx\n",
                            (unsigned long long)(dvt-target_base),(unsigned long long)(dinterface-target_base),
                            (unsigned long long)dwindow,(unsigned long long)dnotification);
                    }
                }
            }
        }
        if(vt==target_base+BUTTON_VTABLE_RVA) {
            const unsigned groups[]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
            for(unsigned g=0;g<6;++g) {
            uintptr_t array; int32_t number;
            if(!read_exact(n.address+groups[g],&array,8) || !read_exact(n.address+groups[g]+12,&number,4) || number<0 || number>8) return FALSE;
            for(int32_t j=0;j<number;++j) {
                uintptr_t cb,cb_vt,fn,owner;
                if(!read_exact(array+72u*j+64u,&cb,8) || !read_exact(cb,&cb_vt,8) ||
                   !read_exact(cb_vt+0x10,&fn,8) || !read_exact(cb+8,&owner,8)) return FALSE;
                printf("PROFILE_CALLBACK button=%llx group=%x at=%llx vt=%llx fn=%llx owner=%llx\n",(unsigned long long)n.address,groups[g],
                    (unsigned long long)cb,(unsigned long long)(cb_vt-target_base),(unsigned long long)(fn-target_base),(unsigned long long)owner);
                if((text_mode==2 || text_mode==3) && groups[g]==0x310 && cb_vt==target_base+0x657D1B0u && owner==n.address &&
                   !login_callback_binding(n.address,cb,notification)) return FALSE;
            }
            }
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].address==children[i]) return FALSE;
            queue[tail++]=(GuiTreeNode){children[i],n.address,n.depth+1};
        }
    }
    printf("PROFILE_TREE_COMPLETE nodes=%u text_mode=%u credentials_read=0\n",tail,text_mode);
    return TRUE;
}
static int login_profile_probe(void) {
    Menu menu={0}; uintptr_t window=0,widget=0; unsigned matches=0;
    if(!login_state_roots(&menu,&window,&matches) || !menu.found.panels ||
       !menu_account_widget_resolve(menu.found.panel.address,&widget)) return 20;
    printf("PROFILE_READ_ONLY widget=%llx profile_menu_authorized=1 credentials_excluded=1 game_calls=0\n",(unsigned long long)widget);
    if(!login_profile_tree(widget,TRUE)) return 21;
    for(unsigned i=0;i<menu.found.tool_dialog_count;++i) {
        uintptr_t layers[256]; uint32_t count;
        if(!gui_tree_children(menu.found.tool_dialogs[i].parent,layers,&count)) return 22;
        for(unsigned j=0;j<count;++j) if(object_name_is(layers[j],"windows_layer")) {
            uintptr_t windows[256]; uint32_t n;
            if(!gui_tree_children(layers[j],windows,&n)) return 22;
            for(unsigned k=0;k<n;++k) if(object_name_is(windows[k],"jomini_message") &&
                !login_profile_tree(windows[k],2u)) return 23;
        }
    }
    for(unsigned i=0;i<menu.found.tool_dialog_count;++i) {
        uintptr_t context,active;
        if(!read_exact(menu.found.tool_dialogs[i].parent+0xE0,&context,8) || !read_exact(context+0x110,&active,8)) return 22;
        if(active && !object_name_is(active,"mainmenu_panel") && !object_name_is(active,"jomini_message") &&
           !login_profile_tree(active,object_name_is(active,"jomini_message")?2u:0u)) return 23;
    }
    BOOL built=resolve_achievements_window(&menu.found) && build_menu_from_found(&menu);
    MenuAccount account; WCHAR public_labels[MENU_ACCOUNT_LABEL_COUNT][64]; MenuEntries entries;
    BOOL account_ok=built && menu_account_discover(menu.panel,&account) && menu_account_read(&account,public_labels);
    BOOL entries_ok=account_ok && menu_entries_build(&menu,TRUE,TRUE,FALSE,account.state,&entries);
    printf("PROFILE_PRODUCTION menu=%d account=%d state=%u entries=%d status_present=%d profile_present=%d logout_present=%d\n",
        built,account_ok,account_ok?account.state:0,entries_ok,
        entries_ok && menu_entries_index_of(&entries,MENU_ENTRY_ACCOUNT_STATUS_ID)>=0,
        entries_ok && menu_entries_index_of(&entries,MENU_ENTRY_SOCIAL_PROFILE_ID)>=0,
        entries_ok && menu_entries_index_of(&entries,MENU_ENTRY_LOGOUT_ID)>=0);
    if(built) {
        uintptr_t controller=0,records=0,backend=0,context=0,root=0,special=0; int phase=-1;
        BOOL identity=menu_account_signed_in_model(widget,&controller,&records,&backend);
        BOOL phase_ok=identity && menu_account_backend_phase(backend,&phase);
        BOOL surface=menu_native_surface(&menu,&context,&root,&special);
        printf("PROFILE_MENU_STATE typed_identity=%d phase_verified=%d phase=%d surface=%d other_contexts=%d\n",
            identity,phase_ok,phase_ok?phase:-1,surface,surface && credits_other_contexts(&menu,context));
        uintptr_t body,row;
        if(menu_account_child(widget,4,&body) && menu_account_child(body,3,&row)) {
            const WCHAR *expected[2]={L"Stwórz konto",L"Zaloguj się"};
            for(unsigned i=0;i<2;++i) {
                uintptr_t button,caption; WCHAR value[64]={0};
                BOOL linked=menu_account_child(row,i+1,&button) && menu_account_child(button,1,&caption);
                BOOL readable=linked && ca_widget_text(caption,value,64,TRUE);
                printf("PROFILE_HIDDEN_CAPTION slot=%u readable=%d empty=%d expected_public_caption=%d\n",
                    i,readable,readable && !*value,readable && !wcscmp(value,expected[i]));
                SecureZeroMemory(value,sizeof(value));
            }
        }
    }
    SecureZeroMemory(public_labels,sizeof(public_labels));
    if(built) {
        uintptr_t active=am_find(&menu),context=0,root=0,special=0; AccountMessageLayout layout;
        BOOL layout_ok=active && am_snapshot(&menu,active,&layout);
        BOOL surface_ok=layout_ok && native_surface(&menu,layout.window,layout.ok,layout.window,&context,&root,&special);
        printf("PUBLIC_MESSAGE_PRODUCTION window=%llx layout=%d surface=%d other_contexts=%d\n",
            (unsigned long long)active,layout_ok,surface_ok,surface_ok && credits_other_contexts(&menu,context));
    }
    return gui_roots_match_found(&menu.found)?0:24;
}

#ifndef LOGIN_PROBE_TREE_ONLY
int main(int argc,char **argv) {
    BOOL state_only=argc==4 && !strcmp(argv[3],"--state");
    BOOL profile_only=argc==4 && !strcmp(argv[3],"--profile");
    if(argc!=3 && !state_only && !profile_only) return 1;
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10); ULONGLONG expected=strtoull(argv[2],NULL,10);
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    FILETIME created,ended,kernel,user;
    if(!target_handle || !GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) return 2;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    MODULEENTRY32W module={0}; module.dwSize=sizeof(module);
    if(snap==INVALID_HANDLE_VALUE || !Module32FirstW(snap,&module) || _wcsicmp(module.szModule,L"eu5.exe")) return 3;
    target_base=(uintptr_t)module.modBaseAddr; CloseHandle(snap); if(!exact_game_hash()) return 4;
    if(state_only) { int result=login_state_probe(pid,expected); CloseHandle(target_handle); return result; }
    if(profile_only) { int result=login_profile_probe(); CloseHandle(target_handle); return result; }
    Found f={0}; if(!discover_gui_from_roots(&f,NULL) || !gui_roots_match_found(&f) || !tool_dialogs_empty(&f)) return 5;
    GuiTreeNode *nodes=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,8192*sizeof(*nodes)); if(!nodes) return 6;
    unsigned head=0,tail=0,matches=0; uintptr_t window=0;
    for(unsigned i=0;i<f.tool_dialog_count;++i) nodes[tail++]=(GuiTreeNode){f.tool_dialogs[i].parent,0,0};
    while(head<tail) {
        GuiTreeNode node=nodes[head++]; uintptr_t children[256]; uint32_t count;
        if(ach_vt(node.address,WINDOW_VTABLE_RVA) && object_name_is(node.address,"login_window")) {
            window=node.address; ++matches; continue;
        }
        if(ach_vt(node.address,WINDOW_VTABLE_RVA) && object_name_is(node.address,"create_container")) {
            uint32_t flags=0; read_exact(node.address+0xD8,&flags,4);
            printf("LOGIN_SOURCE_CREATE at=%llx flags=%x\n",(unsigned long long)node.address,flags&0xFFFFFu);
        }
        if(!gui_tree_children(node.address,children,&count) || tail+count>8192 || (count && node.depth>=32)) return 7;
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(nodes[j].address==children[i]) return 8;
            nodes[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    HeapFree(GetProcessHeap(),0,nodes);
    printf("LOGIN_READ_ONLY pid=%lu creation=%llu base=%llx matches=%u window=%llx nodes=%u; private payloads excluded\n",
        (unsigned long)pid,(unsigned long long)expected,(unsigned long long)target_base,matches,(unsigned long long)window,tail);
    if(matches!=1) return 9;
    Menu production={0}; LoginLayout login_layout; LoginModel login_model; uintptr_t surface_context=0,root=0,special=0;
    production.found=f; production.root_snapshot=TRUE;
    BOOL menu_ok=build_menu_from_found(&production),layout_ok=menu_ok && lg_layout(&production,window,&login_layout);
    BOOL snapshot_ok=menu_ok && lg_snapshot(&production,window,&login_layout,&login_model);
    BOOL surface_ok=snapshot_ok && native_surface(&production,window,login_layout.button[3],login_layout.inner,&surface_context,&root,&special);
    printf("LOGIN_PRODUCTION menu=%d find=%llx layout=%d snapshot=%d surface=%d other_contexts=%d\n",menu_ok,
        (unsigned long long)(menu_ok?lg_find_window(&production):0),layout_ok,snapshot_ok,surface_ok,
        surface_ok && credits_other_contexts(&production,surface_context));
    for(uintptr_t at=window;at;) {
        uintptr_t parent=0,vt=0; uint32_t flags=0; char name[129],again[129]; unsigned length=0;
        if(!read_exact(at,&vt,8) || !read_exact(at+0xF0,&parent,8) || !read_exact(at+0xD8,&flags,4) ||
           !pdx_read_utf8(at+0x198,name,again,128,&length)) return 10;
        printf("LOGIN_PARENT at=%llx parent=%llx vt=%llx flags=%x name=%s linked=%d\n",(unsigned long long)at,
            (unsigned long long)parent,(unsigned long long)(vt-target_base),flags&0xFFFFFu,name,parent?linked_child(parent,at):1);
        at=parent;
    }
    uintptr_t data=0,records=0,context=0; int32_t count=0;
    if(!read_exact(window+0xE8,&data,8) || !ach_vector(data+0x90,32,64,&records,&count)) return 11;
    printf("LOGIN_CONTEXT data=%llx records=%llx count=%d\n",(unsigned long long)data,(unsigned long long)records,count);
    for(int32_t i=0;i<count;++i) {
        uintptr_t model=0,vt=0,interface=0,owner=0; uint32_t type=0; unsigned char tag=0;
        if(!read_exact(records+64u*i,&model,8) || !read_exact(model,&vt,8) || !read_exact(model+0x10,&interface,8) ||
           !read_exact(model+0x28,&owner,8) || !read_exact(records+64u*i+0x30,&tag,1) ||
           !read_exact(records+64u*i+0x38,&type,4)) return 12;
        printf("LOGIN_MODEL at=%llx vt=%llx interface=%llx owner28=%llx tag=%u type=%u\n",
            (unsigned long long)model,(unsigned long long)(vt-target_base),(unsigned long long)(interface-target_base),
            (unsigned long long)owner,tag,type);
        if(vt==target_base+0x650ED38u && tag==1 && type==1461) {
            uintptr_t backend=0,global=0,account=0,global_backend=0; int32_t state=-1,phase=-1,backend_phase=-1;
            if(!read_exact(model+0x98,&backend,8) || !read_exact(model+0xA8,&state,4) ||
               !read_exact(model+0xAC,&phase,4) || !read_exact(target_base+0x8382498u,&global,8) ||
               !read_exact(global+0x198,&account,8) || !read_exact(account+0x50,&global_backend,8) ||
               !read_exact(backend+0xF28,&backend_phase,4)) return 14;
            printf("LOGIN_PUBLIC_STATE state=%d cached_phase=%d backend=%llx global_backend=%llx backend_phase=%d\n",
                state,phase,(unsigned long long)backend,(unsigned long long)global_backend,backend_phase);
        }
    }
    if(read_exact(window+0xE0,&context,8)) metadata_block("login-context-pointers",context+0xD8,0x90);
    BOOL ok=account_probe_tree(window) && gui_roots_match_found(&f); CloseHandle(target_handle); return ok?0:13;
}
#endif
