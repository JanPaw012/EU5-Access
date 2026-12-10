/* Main-menu action dispatch only; opened-window reading is a later stage.
 * Evidence: docs/aktywacja-menu-ghidra-20261001.md. No OS input is injected.
 * Button primary events preserve the engine's ordinary action-tooltip and
 * onclick order. The confirm-only mode requires a separate explicit Enter;
 * that replaces the game's mouse hold, with fresh native condition checks. */
typedef struct MenuActionBinding {
    uintptr_t button,context,root,special,manager,single,confirm,large_layer;
    uintptr_t parents[32]; unsigned depth;
} MenuActionBinding;
typedef struct MenuPrimaryEvent {
    uint32_t type,flags;
    float point[2];
    uint32_t device,button,modifiers,padding;
    uintptr_t original;
} MenuPrimaryEvent;
typedef struct MenuConfirmation {
    BOOL valid,roots; unsigned id; uintptr_t button,panel;
    Link chain[32]; unsigned depth;
    LONG generation; DWORD armed; WCHAR label[64];
} MenuConfirmation;
static void menu_confirmation_arm(MenuConfirmation *confirmation,const Menu *menu,unsigned id,
                                  const WCHAR *label,LONG generation,DWORD now) {
    ZeroMemory(confirmation,sizeof(*confirmation));
    if(id>=MENU_COUNT || !label || wcslen(label)>=64) return;
    confirmation->valid=TRUE; confirmation->id=id; confirmation->button=menu->found.button[id].address;
    confirmation->panel=menu->panel; confirmation->roots=menu->root_snapshot;
    confirmation->generation=generation; confirmation->armed=now; wcscpy(confirmation->label,label);
    confirmation->depth=menu->depths[id];
    memcpy(confirmation->chain,menu->chain[id],sizeof(confirmation->chain));
}
static BOOL menu_confirmation_matches(const MenuConfirmation *confirmation,const Menu *menu,unsigned id,
                                     const WCHAR *label,LONG generation,DWORD now) {
    return confirmation->valid && id<MENU_COUNT && id==confirmation->id && label &&
        now-confirmation->armed<5000 && generation==confirmation->generation &&
        menu->panel==confirmation->panel && menu->root_snapshot==confirmation->roots &&
        menu->found.button[id].address==confirmation->button && menu->depths[id]==confirmation->depth &&
        !memcmp(menu->chain[id],confirmation->chain,sizeof(confirmation->chain)) && !wcscmp(label,confirmation->label);
}
_Static_assert(offsetof(MenuPrimaryEvent,button)==0x14,"EU5 primary event ABI");
_Static_assert(offsetof(MenuPrimaryEvent,modifiers)==0x18,"EU5 modifiers ABI");
static BOOL menu_entry_button(const Menu *menu,const MenuAccount *account,unsigned id,uintptr_t *out) {
    *out=0;
    if(id<MENU_COUNT) {
        for(unsigned i=0;i<menu->count;++i) if(menu->order[i]==id) {
            if(menu->found.buttons[id]!=1) return FALSE;
            *out=menu->found.button[id].address; return *out!=0;
        }
    } else if(account && (id==MENU_ENTRY_CREATE_ACCOUNT_ID || id==MENU_ENTRY_LOGIN_ID ||
                         id==MENU_ENTRY_SOCIAL_PROFILE_ID || id==MENU_ENTRY_LOGOUT_ID)) {
        WCHAR labels[MENU_ACCOUNT_LABEL_COUNT][64];
        if(account->panel!=menu->panel || !menu_account_read(account,labels)) return FALSE;
        if(id==MENU_ENTRY_CREATE_ACCOUNT_ID || id==MENU_ENTRY_LOGIN_ID) {
            if(account->state!=1) return FALSE;
            *out=id==MENU_ENTRY_CREATE_ACCOUNT_ID ? account->create_button : account->login_button;
        } else {
            if(account->state!=2) return FALSE;
            *out=id==MENU_ENTRY_SOCIAL_PROFILE_ID ? account->profile_button : account->logout_button;
        }
        return *out!=0;
    }
    return FALSE;
}
static BOOL menu_label_matches(const ActivationRequest *request) {
    WCHAR labels[MENU_COUNT][64],account[MENU_ACCOUNT_LABEL_COUNT][64];
    if(read_menu(&request->menu,labels)!=CONTEXT_MENU) return FALSE;
    if(request->entry_id<MENU_COUNT) return !wcscmp(labels[request->entry_id],request->label);
    BOOL first=request->entry_id==MENU_ENTRY_CREATE_ACCOUNT_ID || request->entry_id==MENU_ENTRY_SOCIAL_PROFILE_ID;
    BOOL second=request->entry_id==MENU_ENTRY_LOGIN_ID || request->entry_id==MENU_ENTRY_LOGOUT_ID;
    return (first || second) && menu_account_read(&request->account,account) &&
        !wcscmp(account[first?1:2],request->label);
}
static BOOL menu_focus_known(const Menu *menu,uintptr_t focus) {
    if(!focus) return TRUE;
    WCHAR labels[MENU_COUNT][64];
    if(read_menu(menu,labels)!=CONTEXT_MENU) return FALSE;
    for(unsigned i=0;i<menu->count;++i) {
        unsigned id=menu->order[i];
        if(id<MENU_COUNT && menu->found.buttons[id]==1 && focus==menu->found.button[id].address) return TRUE;
    }
    if(db_public_scope)return FALSE; /* Diagnostic public focus boundary. */
    if(menu->found.mods_buttons==1 && focus==menu->found.mods_button.address) {
        DlcModsSnapshot current;
        if(dm_snapshot(menu,&current) && current.button==focus && dm_binding(&current)) return TRUE;
    }
    DlcModsSnapshot closed_mods;
    if(dm_snapshot(menu,&closed_mods) && dmc_closed_focus_member(&closed_mods,focus) && dm_binding(&closed_mods))
        return TRUE;
    MenuAccount account; WCHAR account_labels[MENU_ACCOUNT_LABEL_COUNT][64];
    return menu_account_discover(menu->panel,&account) && menu_account_read(&account,account_labels) &&
        (account.state==1 ? (focus==account.create_button || focus==account.login_button) :
         account.state==2 && (focus==account.profile_button || focus==account.logout_button));
}
static BOOL credits_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    CreditsTarget back; CreditsLayout layout; CreditsState state;
    if(!focus || !credits_snapshot(menu,&back,TRUE) || !credits_layout_discover(menu,&back,&layout) ||
       (surface!=back.view && surface!=layout.window) || !credits_layout_read(&layout,&state)) return FALSE;
    if(focus==back.button || focus==back.inner) return TRUE;
    for(unsigned i=0;i<3;++i) if(focus==layout.button[i] && (state.visible&(1u<<i)) && (state.enabled&(1u<<i))) return TRUE;
    return FALSE;
}
static BOOL ach_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    AchLayout layout;
    return focus && ach_layout(menu,&layout) && surface==layout.window &&
        (focus==layout.close || focus==layout.tabs[0] || focus==layout.tabs[1]);
}
static BOOL ca_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    CreateLayout layout;
    if(!focus || !object_name_is(surface,"create_container") || !ca_layout(menu,surface,&layout)) return FALSE;
    for(unsigned i=0;i<2;++i) if(focus==layout.edit[i]) return TRUE;
    for(unsigned i=0;i<4;++i) if(focus==layout.dropdown[i]) return TRUE;
    for(unsigned i=0;i<5;++i) if(focus==layout.button[i]) return TRUE;
    return focus==layout.marketing;
}
static BOOL lg_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    LoginLayout layout;
    if(!focus || !object_name_is(surface,"login_window") || !lg_layout(menu,surface,&layout)) return FALSE;
    for(unsigned i=0;i<2;++i) if(focus==layout.edit[i]) return TRUE;
    for(unsigned i=0;i<4;++i) if(focus==layout.button[i]) return TRUE;
    return FALSE;
}
static BOOL sp_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    SocialProfileLayout layout;
    return focus && object_name_is(surface,"create_social_profile_window") && sp_layout(menu,surface,&layout) &&
        (focus==layout.edit || focus==layout.button[0] || focus==layout.button[1]);
}
static BOOL st_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    SettingsLayout layout; SettingsModel model;
    /* The context may focus a child of a slider/dropdown. Accept only its
     * validated physical chain inside this exact active settings window. */
    return focus && st_layout(menu,&layout) && surface==layout.window && st_model(&layout,&model) &&
        st_attached(&layout,focus);
}
static BOOL ng_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    NewGameLayout layout;NewGameModel model;
    if(!focus || !ng_layout(menu,surface,&layout) || !ng_model(&layout,&model) || !model.showing) return FALSE;
    for(unsigned i=0;i<4;++i) if(focus==layout.button[i]) return TRUE;
    /* PromptNewGame leaves the initiating menu button focused. This is the
     * measured same-context, attached New Game button, not arbitrary focus. */
    return menu->found.buttons[1]==1 && focus==menu->found.button[1].address &&
        ach_vt(focus,BUTTON_VTABLE_RVA) && object_name_is(focus,"single_player_button") &&
        credits_parent_chain(focus,layout.context,layout.root,TRUE) && parent_chain_contains(focus,"mainmenu_panel");
}
static BOOL nr_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    NewGameRecommendedLayout layout;NewGameRecommendedModel model;
    if(!focus || !nr_snapshot(menu,surface,&layout,&model) || model.current!=1) return FALSE;
    for(unsigned i=0;i<NR_SCENARIO_COUNT;++i) if(focus==layout.button[i]) return TRUE;
    return focus==layout.back || focus==layout.any ||
        (model.selected && (focus==layout.play || focus==layout.skip));
}
static BOOL dmc_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    DlcModsSnapshot s;
    if(!focus || !dm_snapshot(menu,&s))return FALSE;
    if(!s.open)return surface==s.panel && dmc_closed_focus_member(&s,focus) && dm_binding(&s);
    return (surface==s.window || surface==s.panel) && (focus==s.button || dmc_inside(&s,focus,TRUE));
}
static BOOL native_surface(const Menu *menu,uintptr_t surface,uintptr_t focus_button,uintptr_t focus_inner,
                           uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    uintptr_t at=surface,parent=0,vt,pointer; uint32_t flags,count;
    uintptr_t visited[32]; unsigned depth=0;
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
    if(!read_exact(*context+0xD8,&pointer,8) || pointer!=*root ||
       !object_name_is(*root,"_root_") || !read_exact(*context+0xE0,special,8) ||
       !object_name_is(*special,"_tooltip_root_")) return FALSE;
    const unsigned lists[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned i=0;i<5;++i) {
        if(!read_exact(*context+lists[i],&count,4)) return FALSE;
        if(db_public_scope && count)return FALSE; /* Diagnostic modal boundary. */
        if(count && !(lists[i]==0x1CC && count==1 && focus_button &&
                     st_owned_tooltip(menu,surface,*context,NULL)) &&
                    (lists[i]!=0x2CC || count!=1 || !focus_button ||
                     (!am_modal_window(menu,*context,surface) && !si_modal_window(menu,*context,surface) &&
                      !dw_modal_window(menu,*context,surface)))) return FALSE;
    }
    const unsigned focuses[2]={0x118,0x120},captures[3]={0x130,0x148,0x150};
    for(unsigned i=0;i<2;++i) if(!read_exact(*context+focuses[i],&pointer,8) ||
        (focus_button ? (pointer && pointer!=focus_button && pointer!=focus_inner &&
            (db_public_scope || (!credits_focus_extra(menu,surface,pointer) && !ach_focus_extra(menu,surface,pointer) &&
            !ca_focus_extra(menu,surface,pointer) && !lg_focus_extra(menu,surface,pointer) &&
            !sp_focus_extra(menu,surface,pointer) && !st_focus_extra(menu,surface,pointer) &&
            !si_focus_extra(menu,surface,pointer) && !ng_focus_extra(menu,surface,pointer) &&
            !nr_focus_extra(menu,surface,pointer) && !dmc_focus_extra(menu,surface,pointer) &&
            !dw_focus_extra(menu,surface,pointer)))) :
                       !menu_focus_known(menu,pointer))) return FALSE;
    for(unsigned i=0;i<3;++i) if(!read_exact(*context+captures[i],&pointer,8) || pointer) return FALSE;
    return TRUE;
}
static BOOL menu_native_surface(const Menu *menu,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    return native_surface(menu,menu->panel,0,0,context,root,special);
}
/* A view and the main menu may share one context. Check the remaining
 * enumerated roots, rather than treating menu.panel as a second context. */
static BOOL credits_other_contexts(const Menu *menu,uintptr_t active) {
    const unsigned counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    const unsigned focuses[2]={0x118,0x120},captures[3]={0x130,0x148,0x150};
    unsigned matched=0;
    if(!active || !menu->found.tool_dialog_count || menu->found.tool_dialog_count>GUI_ROOT_SLOTS) return FALSE;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t root=menu->found.tool_dialogs[r].parent,context,recorded,pointer;
        uint32_t count;
        if(!read_exact(root+0xE0,&context,8) || !context ||
           !read_exact(context+0xD8,&recorded,8) || recorded!=root) return FALSE;
        if(context==active) { ++matched; continue; }
        for(unsigned i=0;i<5;++i) if(!read_exact(context+counts[i],&count,4) || count) return FALSE;
        for(unsigned i=0;i<2;++i) if(!read_exact(context+focuses[i],&pointer,8) || !menu_focus_known(menu,pointer)) return FALSE;
        for(unsigned i=0;i<3;++i) if(!read_exact(context+captures[i],&pointer,8) || pointer) return FALSE;
    }
    return matched==1;
}
static BOOL menu_action_list(uintptr_t group,unsigned *total) {
    uintptr_t array,again; int32_t count,capacity,repeat,iterator[2];
    if(!read_exact(group,&array,8) || !read_exact(group+8,&capacity,4) ||
       !read_exact(group+12,&count,4) || count<0 || count>32 || capacity<count || capacity>256 ||
       !read_exact(group+0x18,iterator,8) || iterator[0] || iterator[1]<0 || iterator[1]>capacity) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t callback,vt,function;
        if(!read_exact(array+72u*i+64u,&callback,8) || !callback ||
           !read_exact(callback,&vt,8) || !read_exact(vt+0x10,&function,8) || !ok_game_code(function)) return FALSE;
    }
    if(!read_exact(group,&again,8) || again!=array || !read_exact(group+12,&repeat,4) || repeat!=count) return FALSE;
    *total+=(unsigned)count; return TRUE;
}
/* The map's exact typed layer exceeds the menu bound. No other parent gets
 * the exception, and every sibling is still unique and reciprocally linked. */
static BOOL menu_action_link(uintptr_t parent,uintptr_t child,uintptr_t large_layer) {
    if(large_layer && parent==large_layer) {
        NgLobbyChildren children={0};return ng_lobby_children(parent,child,&children);
    }
    return linked_child(parent,child);
}
static BOOL menu_action_state(const ActivationRequest *request,MenuActionBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),button,at,vt,parent,context;
    uint32_t flags; unsigned char state; unsigned total=0;
    ZeroMemory(out,sizeof(*out));
    if(request->dlc_warning_action) {
        DlcWarningLayout l;unsigned kind=request->dlc_warning_kind;
        if((kind!=DW_CANCEL && kind!=DW_ACCEPT) || !dw_snapshot(&request->menu,request->dlc_warning_window,&l) ||
           l.model!=request->dlc_warning_model || l.origin!=request->dlc_warning_origin ||
           l.source.mods!=request->dlc_mods_model || l.source.front_model!=request->dlc_mods_main ||
           l.source.window!=request->dlc_mods_window)return FALSE;
        button=kind==DW_ACCEPT?l.ok:l.cancel;
        if(button!=request->tester.ok_button || !dw_button_binding(&l,button,kind==DW_ACCEPT) ||
           !native_surface(&request->menu,l.window,button,l.window,&out->context,&out->root,&out->special) ||
           !credits_other_contexts(&request->menu,out->context))return FALSE;
        if(kind==DW_ACCEPT) {
            unsigned char digest[32];BOOL valid=request->confirmed &&
                GetTickCount()-request->dlc_warning_armed<15000u && dw_guard(&l,digest) &&
                !memcmp(digest,request->dlc_warning_digest,32);
            SecureZeroMemory(digest,sizeof(digest));if(!valid)return FALSE;
        }
    } else if(request->dlc_mods_action) {
        if(!dm_menu_state(request,&button,&out->context,&out->root,&out->special)) return FALSE;
    } else if(request->map_action) {
        if(!mp_menu_state(request,&button,&out->context,&out->root,&out->special)) return FALSE;
        out->large_layer=request->map_layer;
    } else if(request->recommended_action) {
        if(!nr_menu_state(request,&button,&out->context,&out->root,&out->special)) return FALSE;
    } else if(request->new_game_action) {
        if(!ng_menu_state(request,&button,&out->context,&out->root,&out->special)) return FALSE;
    } else if(request->load_game_action) {
        if(!ld_menu_state(request,&button,&out->context,&out->root,&out->special)) return FALSE;
    } else if(request->settings_action) {
        if(!st_menu_state(request,&button,&out->context,&out->root,&out->special)) return FALSE;
    } else if(request->am_action) {
        AccountMessageLayout layout;
        if(!am_snapshot(&request->menu,request->am_window,&layout) || layout.model!=request->am_model ||
           layout.ok!=request->tester.ok_button ||
           !native_surface(&request->menu,layout.window,layout.ok,layout.window,&out->context,&out->root,&out->special) ||
           !credits_other_contexts(&request->menu,out->context)) return FALSE;
        button=layout.ok;
    } else if(request->legal_action) {
        LegalLayout layout;
        if(!legal_layout(&request->menu,request->legal_window,&layout) || layout.model!=request->legal_model ||
           layout.ok!=request->tester.ok_button ||
           !native_surface(&request->menu,layout.window,layout.ok,layout.window,&out->context,&out->root,&out->special) ||
           !credits_other_contexts(&request->menu,out->context)) return FALSE;
        button=layout.ok;
    } else if(request->profile_action) {
        SocialProfileLayout layout; SocialProfileModel model;
        uintptr_t widget,controller,records,backend,owned;
        unsigned kind=request->profile_kind,slot=kind==SP_CREATE?0:1;
        if((kind!=SP_CREATE && kind!=SP_CANCEL) ||
           !sp_snapshot(&request->menu,request->profile_window,&layout,&model) || model.address!=request->profile_model ||
           !menu_account_widget_resolve(request->menu.panel,&widget) ||
           !menu_account_signed_in_model(widget,&controller,&records,&backend) || backend!=model.backend ||
           !read_exact(controller+0x20,&owned,8) || owned!=model.address ||
           !sp_button_binding(&layout,&model,slot)) return FALSE;
        button=layout.button[slot];
        if(button!=request->tester.ok_button || wcscmp(request->label,kind==SP_CREATE?L"Utwórz profil":L"Anuluj") ||
           !native_surface(&request->menu,layout.window,layout.button[1],layout.inner,&out->context,&out->root,&out->special) ||
           !credits_other_contexts(&request->menu,out->context)) return FALSE;
        if(kind==SP_CREATE) {
            unsigned char digest[32]; BOOL same=request->confirmed && sp_submit_ready(&model) && sp_digest(&model,digest) &&
                !memcmp(digest,request->profile_digest,32);
            SecureZeroMemory(digest,sizeof(digest)); if(!same) return FALSE;
        }
    } else if(request->login_action) {
        LoginLayout layout; LoginModel model;
        unsigned kind=request->login_kind,slot;
        if(kind!=LG_RESET && kind!=LG_CREATE && kind!=LG_SUBMIT && kind!=LG_CANCEL) return FALSE;
        if(!lg_snapshot(&request->menu,request->login_window,&layout,&model) || model.address!=request->login_model) return FALSE;
        slot=kind==LG_RESET?0:kind==LG_CREATE?1:kind==LG_SUBMIT?2:3;
        button=layout.button[slot];
        if(button!=request->tester.ok_button ||
           !native_surface(&request->menu,layout.window,layout.button[3],layout.inner,&out->context,&out->root,&out->special) ||
           !credits_other_contexts(&request->menu,out->context)) return FALSE;
        if(kind==LG_SUBMIT) {
            unsigned char digest[32]; BOOL same=lg_submit_ready(&model) && lg_digest(&model,digest) &&
                !memcmp(digest,request->login_digest,32);
            SecureZeroMemory(digest,sizeof(digest)); if(!same) return FALSE;
        }
    } else if(request->create_action) {
        CreateLayout layout; CreateModel model; unsigned slot;
        if(!ca_snapshot(&request->menu,request->create_window,&layout,&model) || model.address!=request->create_model ||
           (request->create_kind!=CA_AGREEMENT && request->create_kind!=CA_PRIVACY && request->create_kind!=CA_SUBMIT &&
            request->create_kind!=CA_LOGIN && request->create_kind!=CA_CANCEL)) return FALSE;
        slot=request->create_kind==CA_AGREEMENT?0:request->create_kind==CA_PRIVACY?1:request->create_kind==CA_SUBMIT?2:
             request->create_kind==CA_LOGIN?3:4;
        button=layout.button[slot];
        if(button!=request->tester.ok_button ||
           !native_surface(&request->menu,layout.window,layout.button[4],layout.inner,&out->context,&out->root,&out->special) ||
           !credits_other_contexts(&request->menu,out->context)) return FALSE;
        if(request->create_kind==CA_SUBMIT) {
            unsigned char digest[32]; BOOL same=request->confirmed && !model.creating && ca_digest(&model,digest) &&
                !memcmp(digest,request->create_digest,32); SecureZeroMemory(digest,sizeof(digest)); if(!same) return FALSE;
        }
    } else if(request->achievements_action) {
        AchLayout layout; AchModel model;
        unsigned kind=request->achievements_kind;
        if((kind!=ACH_FILTER_ALL && kind!=ACH_FILTER_UNLOCKED && kind!=ACH_CLOSE) ||
           !ach_layout(&request->menu,&layout) || layout.window!=request->achievements_window ||
           !ach_model_read(&layout,&model) || model.address!=request->achievements_model ||
           wcscmp(request->label,kind==ACH_CLOSE ? L"Zamknij" : ach_filter_labels[kind])) return FALSE;
        button=kind==ACH_CLOSE ? layout.close : layout.tabs[kind];
        if(button!=request->tester.ok_button ||
           !native_surface(&request->menu,layout.window,layout.close,button,&out->context,&out->root,&out->special) ||
           !credits_other_contexts(&request->menu,out->context)) return FALSE;
    } else if(request->credits_back) {
        CreditsTarget current; WCHAR labels[MENU_COUNT][64];
        if(!credits_snapshot(&request->menu,&current,TRUE) || current.view!=request->credits_view ||
           current.button!=request->tester.ok_button || wcscmp(request->label,L"Wstecz") ||
           read_menu(&request->menu,labels)!=CONTEXT_MENU ||
           !native_surface(&request->menu,current.view,current.button,current.inner,&out->context,&out->root,&out->special)) return FALSE;
        button=current.button;
        if(!credits_other_contexts(&request->menu,out->context)) return FALSE;
    } else if(!menu_entry_button(&request->menu,&request->account,request->entry_id,&button) ||
              button!=request->tester.ok_button || !menu_label_matches(request) ||
              !menu_native_surface(&request->menu,&out->context,&out->root,&out->special)) return FALSE;
    if(!read_exact(button,&vt,8) || vt!=base+BUTTON_VTABLE_RVA ||
       !read_exact(button+0x8F8,&state,1) || !(state&1) || (state&12) ||
       !read_exact(button+0xA00,&out->manager,8)) return FALSE;
    out->button=button; at=button;
    do {
        float alpha[2];
        if(out->depth>=32 || !read_exact(at+0xD8,&flags,4) || (flags&(8u|2u|16u)) ||
           !read_exact(at+0x110,alpha,8) || alpha[0]!=1 || alpha[1]!=1 ||
           !read_exact(at+0xE0,&context,8) || context!=out->context ||
           !read_exact(at+0xF0,&parent,8)) return FALSE;
        for(unsigned i=0;i<out->depth;++i) if(out->parents[i]==at) return FALSE;
        out->parents[out->depth++]=at;
        if(parent && !menu_action_link(parent,at,out->large_layer)) return FALSE;
        at=parent;
    } while(at);
    if(out->parents[out->depth-1]!=out->root) return FALSE;
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    for(unsigned i=0;i<6;++i) if(!menu_action_list(button+groups[i],&total)) return FALSE;
    if(out->manager) {
        if(!read_exact(out->manager+0x88,&out->single,8) || !read_exact(out->manager+0x10,&out->confirm,8)) return FALSE;
        const uintptr_t models[2]={out->single,out->confirm};
        for(unsigned i=0;i<2;++i) if(models[i]) {
            uintptr_t owner;
            if(!read_exact(models[i],&vt,8) || vt!=base+0x631D9B8u ||
               !read_exact(models[i]+0x10,&owner,8) || owner!=button) return FALSE;
            const unsigned slots[6]={0x80,0x90,0x98,0xD8,0xE0,0xE8};
            for(unsigned j=0;j<6;++j) { uintptr_t function;
                if(!read_exact(vt+slots[j],&function,8) || !ok_game_code(function)) return FALSE;
            }
        }
        uintptr_t pending,before,function;
        if(!read_exact(out->manager+0x170,&pending,8) || pending ||
           !read_exact(out->manager+0x130,&before,8) ||
           (before && (!read_exact(before,&vt,8) || !read_exact(vt+0x10,&function,8) || !ok_game_code(function)))) return FALSE;
        if(!out->single && !out->confirm) return FALSE;
    }
    if(request->achievements_action) {
        uint32_t descriptor;
        if(!out->manager || !out->single || out->confirm || total ||
           !read_exact(out->single+0x18,&descriptor,4) || descriptor) return FALSE;
    }
    return total || out->manager;
}
#include "menu_picker.inc"
#include "map_picker.inc"
/* After an action can change visibility, require ownership/identity rather
 * than the old visible state before continuing that same native sequence. */
static BOOL menu_action_identity(const MenuActionBinding *binding) {
    uintptr_t vt,manager,parent,context,model;
    if(!read_exact(binding->button,&vt,8) || vt!=(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA ||
       !read_exact(binding->button+0xA00,&manager,8) || manager!=binding->manager) return FALSE;
    if(manager && (!read_exact(manager+0x88,&model,8) || model!=binding->single ||
                   !read_exact(manager+0x10,&model,8) || model!=binding->confirm)) return FALSE;
    const uintptr_t models[2]={binding->single,binding->confirm};
    for(unsigned i=0;i<2;++i) if(models[i] &&
       (!read_exact(models[i],&vt,8) || vt!=(uintptr_t)GetModuleHandleW(NULL)+0x631D9B8u ||
        !read_exact(models[i]+0x10,&parent,8) || parent!=binding->button)) return FALSE;
    for(unsigned i=0;i<binding->depth;++i) {
        if(!read_exact(binding->parents[i]+0xE0,&context,8) || context!=binding->context ||
           !read_exact(binding->parents[i]+0xF0,&parent,8) ||
           parent!=(i+1<binding->depth?binding->parents[i+1]:0) ||
           (parent && !menu_action_link(parent,binding->parents[i],binding->large_layer))) return FALSE;
    }
    unsigned total=0;
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    for(unsigned i=0;i<6;++i) if(!menu_action_list(binding->button+groups[i],&total)) return FALSE;
    return TRUE;
}
#include "menu_pick_diagnostic.inc"
#include "menu_mode_diagnostic.inc"
#include "menu_mode_popup_diagnostic.h"
#include "lobby_widget_diagnostic.h"
/* Raw observer reads must not borrow or modify a caller's source RDS. Its
 * small private dependency set is finalized before/after Mode separately. */
static int menu_mode_raw_read(void *opaque,uintptr_t at,void *out,size_t size) {
    SIZE_T got=0;(void)opaque;
    return ReadProcessMemory(GetCurrentProcess(),(LPCVOID)at,out,size,&got) && got==size;
}
static uint32_t menu_mode_clock(void *opaque) {(void)opaque;return GetTickCount();}
/* The MRW actor is included later by tester_activation.inc. Keep the exact
 * family test there rather than broadening telemetry to other id118 jobs. */
static BOOL mrw_pick_diagnostic_kind(void);
typedef struct MenuActionTiming {
    DWORD entered,state,tree,native,repeat,dispatch;
    /* UINT_MAX unmeasured; 1 blocked, 2 no mode, 3 other-context pick,
     * 4 special pick, 5 root pick mismatch, 0 passed. No extra native call. */
    unsigned expired_reason,native_rejection;
    BOOL dispatch_started,confirm;
    MenuPickDiagnostic root_pick;
    MenuModeDiagnostic rules_mode;
    MmpSample rules_popup;
    LwdSample picked_widget;
} MenuActionTiming;
static int menu_checked_call_inner(const ActivationRequest *request,OkBinding *log_binding,MenuActionTiming *timing) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL); MenuActionBinding binding,repeat;
    typedef unsigned char (*NativeMode)(uintptr_t,int,int);
    typedef unsigned char (*NativeBlock)(uintptr_t,MenuPrimaryEvent *);
    typedef void (*NativeEvent)(uintptr_t,MenuPrimaryEvent *);
    typedef uint32_t (*NativeTick)(void);
    typedef void (*NativeLists)(uintptr_t,uintptr_t,uintptr_t,const unsigned *,unsigned);
    NativeMode mode=(NativeMode)(base+0xCE0110);
    NativeBlock blocked=(NativeBlock)(base+0x32921B0);
    NativeEvent event=(NativeEvent)(base+0x3291E20);
    NativeTick tick=(NativeTick)(base+0xBA4760);
    NativeLists lists=(NativeLists)(base+0x328F3F0);
    NativeRect to_screen=(NativeRect)(base+0x30DC670),to_local=(NativeRect)(base+0x30DC420);
    NativePick pick=(NativePick)(base+0x30DE7A0);
    MenuPrimaryEvent primary={0}; float size[2],rect[4]={0},screen[4],point[2],local[2];
    unsigned single=0,confirm=0,mask,modifiers=0;
    uintptr_t button; uint32_t flags;
    if(menu_entry_button(&request->menu,&request->account,request->entry_id,&button) &&
       read_exact(button+0xD8,&flags,4) && (flags&2)) return ACT_DISABLED;
    if(!menu_action_state(request,&binding)) {
        activation_log(L"menu_state_rejected",request,NULL,ACT_STATE_REJECTED); return ACT_STATE_REJECTED;
    }
    log_binding->model=binding.single?binding.single:binding.confirm;
    log_binding->callback=binding.manager;
    timing->state=GetTickCount()-request->sent;
    if(!(request->map_action?map_pick_tree(binding.root,binding.context,binding.large_layer):menu_pick_tree(binding.root,binding.context)) ||
       !menu_pick_tree(binding.special,binding.context) ||
       !read_exact(binding.button+0x130,size,8) || !(size[0]>0 && size[0]<8192 && size[1]>0 && size[1]<8192) ||
       !read_exact(binding.button+0x8F0,&mask,4) || !(mask&1)) {
        activation_log(L"menu_picker_preflight_rejected",request,log_binding,ACT_STATE_REJECTED);
        return ACT_STATE_REJECTED;
    }
    timing->tree=GetTickCount()-request->sent;
    primary.type=12; primary.flags=1; primary.button=2; rect[2]=size[0]; rect[3]=size[1];
#ifndef EU5ACCESS_READONLY_RESEARCH
    typedef void (*NativeAction)(uintptr_t,const uint32_t *);
    typedef void (*NativeBefore)(uintptr_t);
    __try {
        to_screen(binding.button,screen,rect);
        if(!(screen[0]>=0 && screen[0]<16384 && screen[1]>=0 && screen[1]<16384 &&
             screen[2]>0 && screen[2]<16384 && screen[3]>0 && screen[3]<16384)) return ACT_STATE_REJECTED;
        point[0]=screen[0]+screen[2]*0.5f; point[1]=screen[1]+screen[3]*0.5f;
        if(request->dlc_warning_action || request->dlc_mods_action || request->map_action || request->recommended_action || request->new_game_action || request->load_game_action || request->settings_action || request->credits_back || request->achievements_action || request->create_action || request->login_action || request->profile_action || request->legal_action || request->am_action) {
            const Found *action_roots=request->map_action?&request->found:&request->menu.found;
            for(unsigned r=0;r<action_roots->tool_dialog_count;++r) {
                uintptr_t other_context,other_special;
                if(!read_exact(action_roots->tool_dialogs[r].parent+0xE0,&other_context,8)) return ACT_STATE_REJECTED;
                if(other_context==binding.context) continue;
                if(!read_exact(other_context+0xE0,&other_special,8) || !object_name_is(other_special,"_tooltip_root_") ||
                   !menu_pick_tree(other_special,other_context)) return ACT_STATE_REJECTED;
                to_local(other_special,local,point);
                if(pick(other_special,local,UINT64_MAX,0,0)) {timing->native_rejection=3u;return ACT_OCCLUDED;}
            }
        }
        to_local(binding.special,local,point);
        if(pick(binding.special,local,UINT64_MAX,0,0)) {timing->native_rejection=4u;return ACT_OCCLUDED;}
        to_local(binding.root,local,point);
        BOOL trace_pick=request->map_action && request->map_rules_control && request->entry_id==118u && mrw_pick_diagnostic_kind();
        if(trace_pick)menu_pick_diagnostic_begin(&timing->root_pick,TRUE,binding.button,binding.root,screen,point,local);
        uintptr_t picked=pick(binding.root,local,UINT64_MAX,0,0);
        if(trace_pick)menu_pick_diagnostic_complete(&timing->root_pick,picked);
        if(picked!=binding.button) {
            timing->native_rejection=5u;
            if(trace_pick)lwd_sample(menu_mode_raw_read,NULL,picked,binding.root,&timing->picked_widget);
            return ACT_OCCLUDED;
        }
        if(blocked(binding.button,&primary)) {
            /* Record the already evaluated native refusal, with no extra
             * call or retry. In particular, Rules close can otherwise
             * look identical to a temporarily empty native Mode. */
            timing->native_rejection=1u;
            return ACT_DISABLED;
        }
        if(request->map_list_close_action && !binding.manager)return ACT_STATE_REJECTED;
        if(binding.manager) {
            /* Exact RulesClose only, after the same successful Pick/Block.
             * menu_action_state already proved the complete Rules job. The
             * observer is never an activation guard and invokes no getter,
             * initializer, predicate, additional Mode or native event. */
            BOOL trace_mode=request->menu_action && request->map_action && request->map_rules_action &&
                !request->map_rules_control && !request->map_list_close_action &&
                !request->dlc_warning_action && !request->dlc_mods_action &&
                !request->map_start_action && !request->map_panel_action && !request->map_select_action &&
                !request->map_read_action && !request->map_overview_read && !request->map_content_category_action &&
                request->entry_id==117u && request->map_kind==MP_LIST &&
                request->map_read_serial && !request->confirmed &&
                GetCurrentThreadId()==request->thread;
            MenuModeOps mode_ops={menu_mode_raw_read,menu_mode_clock,NULL};
            MenuModeTarget mode_target={0};
            if(trace_mode) {
                /* C0DB's verified image profile. No PE, text or payload scan. */
                /* Read the same TIB Self as the SDK NtCurrentTeb inline.
                 * Its external inline name is not linkable in this large
                 * SEH caller with the bundled C11 MinGW toolchain. */
                mode_target=(MenuModeTarget){base,(uintptr_t)__readgsqword(FIELD_OFFSET(NT_TIB,Self)),binding.button,
                    binding.manager,binding.single,binding.confirm,144310272u};
                menu_mode_diagnostic_before(&timing->rules_mode,TRUE,&mode_ops,&mode_target);
            }
            single=mode(binding.manager,0,0)!=0;
            menu_mode_diagnostic_result(&timing->rules_mode,0u,single);
            confirm=mode(binding.manager,0,1)!=0;
            menu_mode_diagnostic_result(&timing->rules_mode,1u,confirm);
            menu_mode_diagnostic_after(&timing->rules_mode,&mode_ops,&mode_target);
            if(request->map_list_close_action && (!single || confirm))return ACT_STATE_REJECTED;
            if((request->dlc_warning_action || request->dlc_mods_action || request->new_game_action || request->load_game_action || request->settings_action || request->credits_back || request->achievements_action || request->am_action) && (!single || confirm)) return ACT_STATE_REJECTED;
            if(request->recommended_action && request->recommended_kind!=NR_ANY && (!single || confirm)) return ACT_STATE_REJECTED;
            if(single && confirm) return ACT_STATE_REJECTED;
            if(!single && !confirm) {
                timing->native_rejection=2u;
                /* A bounded read AFTER a refused action, never a replacement
                 * for Mode or evidence of the state inside its call. */
                if(trace_mode && timing->rules_mode.after.state && timing->rules_mode.after.block==1u) {
                    MmpOps popup_ops={menu_mode_raw_read,menu_mode_clock,NULL};
                    MmpTarget popup_target={base,binding.manager,binding.context,144310272u,1u};
                    mmp_sample(&popup_ops,&popup_target,&timing->rules_popup);
                }
                return ACT_DISABLED;
            }
            if(confirm && !request->confirmed) return ACT_CONFIRM_REQUIRED;
        }
        timing->native_rejection=0u;timing->native=GetTickCount()-request->sent;
        timing->expired_reason=activation_freshness_reason(request);
        if(timing->expired_reason) return ACT_EXPIRED;
        if(!menu_action_state(request,&repeat) || memcmp(&binding,&repeat,sizeof(binding))) {
            timing->expired_reason=6; return ACT_EXPIRED;
        }
        timing->repeat=GetTickCount()-request->sent;
        primary.point[0]=point[0]; primary.point[1]=point[1];
        timing->expired_reason=activation_freshness_reason(request);
        if(timing->expired_reason) return ACT_EXPIRED;
        /* No synchronous file I/O between the final gates and native events.
         * Capture the dispatch age now; emit this diagnostic after the call. */
        timing->dispatch=GetTickCount()-request->sent;
        timing->dispatch_started=TRUE; timing->confirm=confirm!=0;
        if(confirm) {
            /* Explicit second Enter replaces only the native mouse hold.
             * Native mode predicates and complete unmodified action lists
             * still run on this widget's own bound model. No timer fields
             * or input/pressed flags are fabricated. */
            lists(binding.button,binding.button+0x470,binding.button+0x2D0,&modifiers,mask);
            if(!menu_action_identity(&binding) || !mode(binding.manager,0,1)) return ACT_DISABLED;
            uintptr_t before,pending,vt,function; uint32_t native_context[4]={0,1,0,0};
            if(!read_exact(binding.manager+0x170,&pending,8) || pending ||
               !read_exact(binding.manager+0x130,&before,8) ||
               !read_exact(binding.manager+0xA0,&native_context[3],4)) return ACT_STATE_REJECTED;
            native_context[2]=tick();
            if(before) {
                if(!read_exact(before,&vt,8) || !read_exact(vt+0x10,&function,8) || !ok_game_code(function)) return ACT_STATE_REJECTED;
                ((NativeBefore)function)(before);
            }
            if(!menu_action_identity(&binding) || !mode(binding.manager,0,1) ||
               !read_exact(binding.confirm,&vt,8) || !read_exact(vt+0xE8,&function,8) || !ok_game_code(function)) return ACT_DISABLED;
            ((NativeAction)function)(binding.confirm,native_context);
            if(!menu_action_identity(&binding)) return ACT_MENU_DISPATCHED;
            lists(binding.button,binding.button+0x510,binding.button+0x2F0,&modifiers,mask);
            if(!menu_action_identity(&binding)) return ACT_MENU_DISPATCHED;
            lists(binding.button,binding.button+0x3D0,binding.button+0x310,&modifiers,mask);
        } else {
            event(binding.button,&primary);
            if(!((unsigned char *)&primary)[6]) return ACT_DISABLED;
            if(!menu_action_identity(&binding)) return ACT_MENU_DISPATCHED;
            primary.type=13;
            ((unsigned char *)&primary)[6]=0;
            event(binding.button,&primary);
            if(!((unsigned char *)&primary)[6]) return ACT_DISABLED;
        }
        return ACT_MENU_DISPATCHED;
    } __except(EXCEPTION_EXECUTE_HANDLER) { InterlockedExchange(&activation_disabled,1); return ACT_FAULT; }
#else
    (void)mode; (void)blocked; (void)event; (void)tick; (void)lists; (void)to_screen; (void)to_local;
    (void)pick; (void)primary; (void)rect; (void)screen; (void)point; (void)local; (void)single;
    (void)confirm; (void)modifiers; (void)repeat; return ACT_STATE_REJECTED;
#endif
}
static int menu_checked_call(const ActivationRequest *request,OkBinding *log_binding) {
    MenuActionTiming timing={.entered=GetTickCount()-request->sent,.state=UINT32_MAX,.tree=UINT32_MAX,
                            .native=UINT32_MAX,.repeat=UINT32_MAX,.dispatch=UINT32_MAX,.native_rejection=UINT32_MAX};
    int result=menu_checked_call_inner(request,log_binding,&timing);
    WCHAR reason[MENU_PICK_DIAGNOSTIC_REASON_CAPACITY];
    if(timing.dispatch_started) activation_log(L"menu_action_begin",request,log_binding,timing.confirm?2:1);
    int length=swprintf(reason,MENU_PICK_DIAGNOSTIC_REASON_CAPACITY,L"menu_validation entered=%lu state=%lu tree=%lu native=%lu repeat=%lu dispatch=%lu expired_reason=%u native_rejection=%u",
                (unsigned long)timing.entered,(unsigned long)timing.state,(unsigned long)timing.tree,
                (unsigned long)timing.native,(unsigned long)timing.repeat,(unsigned long)timing.dispatch,
                timing.expired_reason,timing.native_rejection);
    if(length>0 && (unsigned)length<MENU_PICK_DIAGNOSTIC_REASON_CAPACITY) {
        (void)menu_pick_diagnostic_format(&timing.root_pick,reason+length,MENU_PICK_DIAGNOSTIC_REASON_CAPACITY-(unsigned)length);
        activation_log(reason,request,log_binding,result);
    }
    /* Numeric diagnostic I/O is after the complete native call, never between
     * the final freshness/repeat guards and press/release. Existing validation
     * and MRW Pick telemetry retain their original format and return paths. */
    if(menu_mode_diagnostic_format(&timing.rules_mode,reason,MENU_MODE_DIAGNOSTIC_TEXT))
        activation_log(reason,request,log_binding,result);
    if(mmp_format(&timing.rules_popup,reason,MENU_PICK_DIAGNOSTIC_REASON_CAPACITY))
        activation_log(reason,request,log_binding,result);
    if(request->map_rules_action || request->map_rules_control) {
        int n=swprintf(reason,MENU_PICK_DIAGNOSTIC_REASON_CAPACITY,
            L"lobby_actor v=2 request=%llu control=%u entry=%u result=%d pick_state=%u pick_nodes=%u name_known=%u name_length=%u name_id=%llx",
            (unsigned long long)request->map_read_serial,(unsigned)!!request->map_rules_control,request->entry_id,result,
            timing.picked_widget.state,timing.picked_widget.count,timing.picked_widget.name_known,
            timing.picked_widget.name_length,(unsigned long long)timing.picked_widget.name_id);
        if(n>0 && (unsigned)n<MENU_PICK_DIAGNOSTIC_REASON_CAPACITY)activation_log(reason,request,log_binding,result);
        for(unsigned i=0;i<timing.picked_widget.count;++i) {
            const LwdNode *node=&timing.picked_widget.node[i];
            n=swprintf(reason,MENU_PICK_DIAGNOSTIC_REASON_CAPACITY,
                L"lobby_pick_node v=2 request=%llu index=%u at=%llx vt=%llx context=%llx parent=%llx flags=%x",
                (unsigned long long)request->map_read_serial,i,(unsigned long long)node->at,
                (unsigned long long)node->vt,(unsigned long long)node->context,(unsigned long long)node->parent,node->flags);
            if(n>0 && (unsigned)n<MENU_PICK_DIAGNOSTIC_REASON_CAPACITY)activation_log(reason,request,log_binding,result);
        }
    }
    return result;
}
