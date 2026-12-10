/* Worker-only diagnostic broker. No GUI reads unless a diagnostic request exists.
 * Actor surface validation is independent of the full Credits document parser. */
typedef struct DbWindow {
    uintptr_t address,parent,context,root;
    uint32_t flags;
    float alpha[2];
    unsigned state; /* 1 = proven hidden, 2 = shown, 0 = unresolved/transition */
} DbWindow;
typedef struct DbSurface { DbWindow view,document; } DbSurface;
static DbSurface db_job_surface;
static BOOL db_waiting_result;
static unsigned db_owned_serial;
static DWORD db_ack_started;
static BOOL db_interrupted;


static BOOL db_window_read(uintptr_t address,uintptr_t parent,uintptr_t root,DbWindow *out) {
    uintptr_t vt,owner,actual_parent;
    ZeroMemory(out,sizeof(*out));
    if(!address)return TRUE; /* A missed name is not a proof of absence/hidden state. */
    if(!read_exact(address,&vt,8) || vt!=(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA ||
       !read_exact(address+0xF0,&actual_parent,8) || actual_parent!=parent ||
       !read_exact(root+0xE0,&owner,8) || !owner ||
       !read_exact(address+0xE0,&out->context,8) || out->context!=owner ||
       !read_exact(address+0xD8,&out->flags,4) || !read_exact(address+0x110,out->alpha,8) ||
       !credits_parent_chain(address,owner,root,FALSE))return FALSE;
    out->address=address;out->parent=parent;out->root=root;
    if(out->flags&8u)out->state=1;
    else if(!(out->flags&(2u|16u)) && out->alpha[0]==1.0f && out->alpha[1]==1.0f &&
            credits_parent_chain(address,owner,root,TRUE))out->state=2;
    return TRUE;
}
/* Tri-state counterpart of the existing inline/indirect field_equals contract.
 * A failed name read cannot prove a missing lazy-created window. Exact known
 * inline names are tested first, as in the existing reader. Ambiguous other
 * short inline names may conservatively refuse rather than guess a pointer. */
static BOOL db_name_role(uintptr_t address,const char *first,const char *second,unsigned *role) {
    unsigned char field[64],again[64];char bytes[64],repeat[64];uintptr_t pointer=0;
    *role=0;
    if(!read_exact(address+0x198,field,sizeof(field)))return FALSE;
    if(!memcmp(field,first,strlen(first)+1u))*role=1u;
    else if(second && !memcmp(field,second,strlen(second)+1u))*role=2u;
    else {
        /* Exact known root siblings from the two complete September menu
         * samples. Never infer an arbitrary short inline name from a bad pointer. */
        static const char *siblings[]={"topbar","bottom","middle","top","debug"};
        BOOL known_sibling=FALSE;
        if(!second && !strcmp(first,"_layer_"))
            for(unsigned i=0;i<sizeof(siblings)/sizeof(siblings[0]);++i)
                if(!memcmp(field,siblings[i],strlen(siblings[i])+1u))known_sibling=TRUE;
        if(known_sibling)
            return read_exact(address+0x198,again,sizeof(again)) && !memcmp(field,again,sizeof(field));
        memcpy(&pointer,field,8);
        if(pointer>=0x10000u && pointer<=0x00007FFFFFFFFFFFULL) {
            unsigned length=0;
            for(;length<sizeof(bytes);++length) {
                if(!read_exact(pointer+length,bytes+length,1))return FALSE;
                if(!bytes[length])break;
            }
            if(length==sizeof(bytes) || !read_exact(pointer,repeat,length+1u) ||
               memcmp(bytes,repeat,length+1u))return FALSE;
        } else {
            memcpy(bytes,field,sizeof(bytes));
            if(!memchr(bytes,0,sizeof(bytes)))return FALSE;
        }
        if(!strcmp(bytes,first))*role=1u;else if(second && !strcmp(bytes,second))*role=2u;
    }
    return read_exact(address+0x198,again,sizeof(again)) && !memcmp(field,again,sizeof(field));
}
static BOOL db_surface_once(const Menu *menu,DbSurface *out) {
    uintptr_t address[2]={0},parent[2]={0},root[2]={0};
    unsigned visited=0;
    ZeroMemory(out,sizeof(*out));
    if(!menu || !menu->root_snapshot || !menu->panel ||
       !gui_roots_match_found(&menu->found) || !menu_panel_attached_to_known_root(menu) ||
       !tool_dialogs_empty(&menu->found) || !menu->found.tool_dialog_count ||
       menu->found.tool_dialog_count>GUI_ROOT_SLOTS)return FALSE;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t owner=menu->found.tool_dialogs[r].parent,children[256];uint32_t count;
        unsigned role;
        if(!db_name_role(owner,"_root_",NULL,&role) || role!=1u || !gui_tree_children(owner,children,&count))return FALSE;
        for(unsigned i=0;i<count;++i) {
            if(!db_name_role(children[i],"_layer_",NULL,&role))return FALSE;
            if(role!=1u)continue;
            uintptr_t windows[256];uint32_t total;
            if(!gui_tree_children(children[i],windows,&total) || visited+total>2048u)return FALSE;
            visited+=total;
            for(unsigned j=0;j<total;++j) {
                if(!db_name_role(windows[j],"JominiFrontEndCreditsView","JominiCreditsWindow",&role))return FALSE;
                if(!role)continue;
                unsigned kind=role-1u;
                if(address[kind])return FALSE;
                address[kind]=windows[j];parent[kind]=children[i];root[kind]=owner;
            }
        }
    }
    if(!db_window_read(address[0],parent[0],root[0],&out->view) ||
       !db_window_read(address[1],parent[1],root[1],&out->document) ||
       (address[0] && address[1] && (root[0]!=root[1] || out->view.context!=out->document.context)) ||
       !gui_roots_match_found(&menu->found)) {
        ZeroMemory(out,sizeof(*out));return FALSE;
    }
    return TRUE;
}
static BOOL db_surface_read(const Menu *menu,DbSurface *out) {
    DbSurface first={0},last={0};
    ZeroMemory(out,sizeof(*out));
    if(!db_surface_once(menu,&first) || !db_surface_once(menu,&last) ||
       memcmp(&first,&last,sizeof(first)))return FALSE;
    *out=last;return TRUE;
}
static BOOL db_menu_current(const Menu *menu) {
    WCHAR labels[MENU_COUNT][64]={{0}};uintptr_t context,root,special;
    ++db_public_scope;
    BOOL okay=read_menu(menu,labels)==CONTEXT_MENU && menu_native_surface(menu,&context,&root,&special);
    --db_public_scope;return okay;
}
static BOOL db_credits_current(const Menu *menu,const DbSurface *surface,CreditsTarget *back) {
    uintptr_t context,root,special;WCHAR labels[MENU_COUNT][64]={{0}};
    ZeroMemory(back,sizeof(*back));
    ++db_public_scope;
    BOOL okay=surface->view.state==2u && surface->document.state==2u &&
        credits_snapshot(menu,back,TRUE) && back->view==surface->view.address &&
        back->root==surface->document.root && back->context==surface->document.context &&
        read_menu(menu,labels)==CONTEXT_MENU &&
        native_surface(menu,back->view,back->button,back->inner,&context,&root,&special) &&
        context==back->context && root==back->root && credits_other_contexts(menu,context);
    --db_public_scope;return okay;
}
static BOOL diagnostic_surface_current(const ActivationRequest *request) {
    DbSurface expected,current;unsigned op;
    AcquireSRWLockShared(&db_lock);
    BOOL valid=request && request->diagnostic_serial && request->diagnostic_serial==db_active &&
        request->diagnostic_serial<=db_count;
    op=valid?db_records[request->diagnostic_serial-1u].op:DB_NONE;
    expected=db_job_surface;
    ReleaseSRWLockShared(&db_lock);
    if(!valid || !db_surface_read(&request->menu,&current) || memcmp(&expected,&current,sizeof(current)))return FALSE;
    if(op==DB_OPEN)return (!current.view.address || current.view.state==1u) && (!current.document.address || current.document.state==1u) && db_menu_current(&request->menu);
    if(op==DB_BACK){CreditsTarget back;return db_credits_current(&request->menu,&current,&back) &&
        back.view==request->credits_view && back.button==request->tester.ok_button;}
    return FALSE;
}
static void db_finish(unsigned serial,unsigned state,const char *reason) {
#ifndef EU5ACCESS_ACTIVATION_SELFTEST
    unsigned observed=0,foreground=0;BOOL changed=FALSE;
#endif
    AcquireSRWLockExclusive(&db_lock);
    if(serial && serial<=db_count && db_active==serial) {
#ifndef EU5ACCESS_ACTIVATION_SELFTEST
        changed=db_records[serial-1u].state!=state || db_records[serial-1u].reason!=reason;
        observed=db_records[serial-1u].observed_phases;foreground=db_records[serial-1u].foreground_phases;
#endif
        db_records[serial-1u].state=state;db_records[serial-1u].reason=reason;
        db_records[serial-1u].changed=GetTickCount();
        if(!db_waiting_result)db_active=0;
    }
    ReleaseSRWLockExclusive(&db_lock);
#ifndef EU5ACCESS_ACTIVATION_SELFTEST
    /* Numeric evidence is written after the outcome, never between native gates
     * and press/release. Bits1/2/4 are admission/callback-entry/GUI-ACK samples. */
    if(changed && observed) {
        WCHAR summary[128];
        if(swprintf(summary,128,L"diagnostic_result serial=%u state=%u observed=%u foreground=%u",
                    serial,state,observed,foreground)>0)
            activation_log(summary,&db_expected_request,NULL,(int)state);
    }
#endif
}
static void db_publish_metadata(const Menu *menu,BOOL other_busy) {
    DbMetadata value={0};DbSurface surface={0};CreditsTarget back;
    value.paused=InterlockedCompareExchange(&navigation_paused,0,0)!=0;
    value.focused=own_window_foreground();value.busy=other_busy || ok_activation_pending();
    AcquireSRWLockShared(&db_lock);value.busy=value.busy || db_active!=0;ReleaseSRWLockShared(&db_lock);
    if(menu && db_surface_read(menu,&surface)) {
        value.view=surface.view.state;value.document=surface.document.state;
        if(db_menu_current(menu))value.menu=2;
        value.ready=value.menu==2u || db_credits_current(menu,&surface,&back);
    }
    value.sampled=GetTickCount();
    AcquireSRWLockExclusive(&db_lock);db_metadata=value;ReleaseSRWLockExclusive(&db_lock);
    SetEvent(db_refresh_event);
}
typedef struct DbHwndSearch {HWND window;unsigned count;} DbHwndSearch;
static BOOL CALLBACK db_find_window(HWND window,LPARAM opaque) {
    DbHwndSearch *search=(DbHwndSearch *)opaque;DWORD pid=0;WCHAR name[64];
    GetWindowThreadProcessId(window,&pid);
    if(pid==GetCurrentProcessId() && IsWindowVisible(window) && IsWindowEnabled(window) &&
       !GetWindow(window,GW_OWNER) && !(GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_TOOLWINDOW) &&
       GetClassNameW(window,name,64)>0 && wcscmp(name,L"#32770")) {
        search->window=window;++search->count;
    }
    return TRUE;
}
static BOOL db_focus_game(LONG generation,DWORD accepted) {
    DbHwndSearch search={0};
    if(!EnumWindows(db_find_window,(LPARAM)&search) || search.count!=1u)return FALSE;
    DWORD pid=0,thread=GetWindowThreadProcessId(search.window,&pid);
    if(pid!=GetCurrentProcessId() || !thread)return FALSE;
    if(InterlockedCompareExchange(&navigation_paused,0,0) ||
       InterlockedCompareExchange(&pause_generation,0,0)!=generation || GetTickCount()-accepted>=2000u ||
       InterlockedCompareExchange(&db_stopping,0,0) || InterlockedCompareExchange(&stop_requested,0,0) ||
       activation_modifiers())return FALSE;
    /* One attempt only. No synthetic input, AttachThreadInput or timeout changes. */
    if(GetForegroundWindow()!=search.window)(void)SetForegroundWindow(search.window);
    return activation_window_ready(search.window,thread);
}
static BOOL db_same_window_identity(const DbWindow *a,const DbWindow *b) {
    return a->address==b->address && a->parent==b->parent && a->context==b->context && a->root==b->root;
}
static BOOL db_ack_current(const Menu *menu,unsigned op) {
    DbSurface now;CreditsTarget back;
    if(!db_surface_read(menu,&now))return FALSE;
    if(op==DB_OPEN) {
        if((db_job_surface.view.address && !db_same_window_identity(&db_job_surface.view,&now.view)) ||
           (db_job_surface.document.address && !db_same_window_identity(&db_job_surface.document,&now.document)))return FALSE;
        return db_credits_current(menu,&now,&back);
    }
    return op==DB_BACK && db_job_surface.view.address && db_job_surface.document.address &&
        now.view.state==1u && now.document.state==1u &&
        db_same_window_identity(&db_job_surface.view,&now.view) &&
        db_same_window_identity(&db_job_surface.document,&now.document) && db_menu_current(menu);
}
static BOOL db_result_is_owned(unsigned serial) {
    AcquireSRWLockShared(&activation_lock);
    BOOL owned=activation_request.diagnostic_serial==serial && activation_request.diagnostic_session==db_nonce;
    ReleaseSRWLockShared(&activation_lock);return owned;
}
static ActivationRequest db_prepared_request;
/* Called immediately after the worker's only poll_ok_activation. A diagnostic
 * result is consumed here; every other result remains available to the UI. */
static BOOL db_worker_tick(HMODULE self,const Menu *menu,BOOL other_busy,int *activation_result) {
    unsigned serial;DbRecord record={0};BOOL refresh;
    if(!InterlockedCompareExchange(&db_started,0,0))return FALSE;
    refresh=InterlockedExchange(&db_refresh_requested,0)!=0;
    AcquireSRWLockShared(&db_lock);
    serial=db_active;if(serial && serial<=db_count)record=db_records[serial-1u];
    ReleaseSRWLockShared(&db_lock);
    if(!serial){if(refresh)db_publish_metadata(menu,other_busy);return FALSE;}
    DWORD now=GetTickCount();
    BOOL paused=InterlockedCompareExchange(&navigation_paused,0,0)!=0;
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(db_waiting_result) {
        if(serial!=db_owned_serial || !db_result_is_owned(serial)) {
            /* Never eat a physical Enter's result. Keep an unknown outcome. */
            db_waiting_result=FALSE;db_finish(serial,DB_TIMEOUT,"result_owner_mismatch");
            InterlockedExchange(&activation_disabled,1);
            if(refresh)db_publish_metadata(menu,other_busy);
            return FALSE;
        }
        if(paused || generation!=record.generation || !db_window_current(&db_expected_request) ||
           now-record.accepted>=2500u || (InterlockedCompareExchange(&stop_requested,0,0) || InterlockedCompareExchange(&db_stopping,0,0))) {
            db_interrupted=TRUE;
            db_finish(serial,DB_TIMEOUT,"interrupted_outcome_unconfirmed");
        }
        if(!*activation_result) {
            if(refresh)db_publish_metadata(menu,other_busy);
            return TRUE; /* Resident pin survives a slow actor; no keyboard capture. */
        }
        int result=*activation_result;*activation_result=0;db_waiting_result=FALSE;
        if(result==ACT_MENU_DISPATCHED) {
            if(db_interrupted) {
                db_finish(serial,DB_TIMEOUT,"interrupted_after_dispatch");
                InterlockedExchange(&activation_disabled,1);
            } else {
                db_ack_started=now;
                AcquireSRWLockExclusive(&db_lock);
                db_records[serial-1u].state=DB_DISPATCHED;db_records[serial-1u].reason="awaiting_gui";
                db_records[serial-1u].changed=now;record=db_records[serial-1u];
                ReleaseSRWLockExclusive(&db_lock);
            }
        } else if(result==ACT_FAULT || result==ACT_CALL_FAILED) {
            db_finish(serial,DB_TIMEOUT,"native_outcome_unconfirmed");
            InterlockedExchange(&activation_disabled,1);
        } else {
            db_finish(serial,db_interrupted?DB_CANCELLED:DB_REJECTED,
                result==ACT_EXPIRED?"activation_expired":result==ACT_OCCLUDED?"occluded":
                result==ACT_DISABLED?"disabled":"activation_refused");
        }
        if(result!=ACT_MENU_DISPATCHED || db_interrupted) {
            if(refresh)db_publish_metadata(menu,other_busy);
            return FALSE;
        }
    }
    if(record.state==DB_DISPATCHED) {
        BOOL changed=paused || generation!=record.generation || !db_window_current(&db_expected_request) ||
            (InterlockedCompareExchange(&stop_requested,0,0) || InterlockedCompareExchange(&db_stopping,0,0));
        if(changed || now-db_ack_started>=3000u) {
            db_finish(serial,DB_TIMEOUT,changed?"ack_interrupted":"gui_ack_timeout");
            InterlockedExchange(&activation_disabled,1);
        } else if(db_ack_current(&db_expected_request.menu,record.op) &&
                  !InterlockedCompareExchange(&navigation_paused,0,0) &&
                  InterlockedCompareExchange(&pause_generation,0,0)==record.generation &&
                  db_window_current(&db_expected_request) &&
                  !InterlockedCompareExchange(&stop_requested,0,0) &&
                  !InterlockedCompareExchange(&db_stopping,0,0)) {
            db_trace_foreground(serial,4u,db_expected_request.diagnostic_window);
            db_finish(serial,DB_ACKED,"confirmed");
        } else {
            if(refresh)db_publish_metadata(menu,other_busy);
            return TRUE;
        }
        if(refresh)db_publish_metadata(menu,other_busy);
        return FALSE;
    }
    if(record.state!=DB_QUEUED) {
        /* Only an unposted terminal record can reach this branch. */
        db_finish(serial,record.state,record.reason);
        if(refresh)db_publish_metadata(menu,other_busy);
        return FALSE;
    }
    const char *refusal=NULL;
    if(InterlockedCompareExchange(&stop_requested,0,0) || InterlockedCompareExchange(&db_stopping,0,0))refusal="stopping";
    else if(paused || generation!=record.generation)refusal="paused_or_generation_changed";
    else if(now-record.accepted>=2000u)refusal="expired";
    else if(InterlockedCompareExchange(&activation_disabled,0,0))refusal="activation_disabled";
    else if(activation_modifiers())refusal="modifiers_active";
    else if(other_busy || *activation_result || ok_activation_pending() || input_pending())refusal="busy";
    if(refusal){db_finish(serial,DB_REJECTED,refusal);if(refresh)db_publish_metadata(menu,other_busy);return FALSE;}
    if(record.op==DB_FOCUS) {
        BOOL focused=db_focus_game(record.generation,record.accepted) &&
            !InterlockedCompareExchange(&navigation_paused,0,0) &&
            InterlockedCompareExchange(&pause_generation,0,0)==record.generation &&
            !InterlockedCompareExchange(&db_stopping,0,0) && !InterlockedCompareExchange(&stop_requested,0,0);
        db_finish(serial,focused?DB_ACKED:DB_REJECTED,focused?"focused":"needs_user_focus");
        db_publish_metadata(menu,other_busy);return FALSE;
    }
    DbSurface surface;CreditsTarget back;WCHAR labels[MENU_COUNT][64]={{0}};uintptr_t button=0;
    ZeroMemory(&db_prepared_request,sizeof(db_prepared_request));
    if(!db_prepare_window(&db_prepared_request))refusal="game_window_unavailable";
    else if(!menu || !db_surface_read(menu,&surface))refusal="surface_unavailable";
    else if(record.op==DB_OPEN) {
        if((surface.view.address && surface.view.state!=1u) || (surface.document.address && surface.document.state!=1u) || !db_menu_current(menu) ||
           read_menu(menu,labels)!=CONTEXT_MENU || !menu_entry_button(menu,NULL,8u,&button) ||
           !labels[8][0])refusal="menu_or_credits_not_ready";
        else {db_prepared_request.entry_id=8u;db_prepared_request.tester.ok_button=button;
            wcscpy(db_prepared_request.label,labels[8]);}
    } else if(record.op==DB_BACK) {
        if(!db_credits_current(menu,&surface,&back))refusal="credits_not_ready";
        else {db_prepared_request.entry_id=16u;db_prepared_request.credits_back=TRUE;
            db_prepared_request.credits_view=back.view;db_prepared_request.tester.ok_button=back.button;
            wcscpy(db_prepared_request.label,L"Wstecz");}
    } else refusal="unsupported_operation";
    if(refusal){db_finish(serial,DB_REJECTED,refusal);if(refresh)db_publish_metadata(menu,other_busy);return FALSE;}
    db_prepared_request.menu_action=TRUE;db_prepared_request.menu=*menu;db_prepared_request.found=menu->found;
    db_prepared_request.diagnostic_serial=serial;db_prepared_request.diagnostic_session=db_nonce;
    AcquireSRWLockExclusive(&db_lock);
    db_expected_request=db_prepared_request;db_job_surface=surface;
    db_records[serial-1u].state=DB_VALIDATING;db_records[serial-1u].reason="validating";
    db_records[serial-1u].changed=GetTickCount();
    ReleaseSRWLockExclusive(&db_lock);
    db_interrupted=FALSE;db_owned_serial=serial;
    /* This origin deliberately carries no physical key timestamp. */
    db_trace_foreground(serial,1u,db_prepared_request.diagnostic_window);
    if(!post_activation(self,&db_prepared_request,0)) {
        db_finish(serial,DB_REJECTED,"post_refused");
        if(refresh)db_publish_metadata(menu,other_busy);
        return FALSE;
    }
    db_waiting_result=TRUE;
    if(refresh)db_publish_metadata(menu,other_busy);
    return TRUE;
}
