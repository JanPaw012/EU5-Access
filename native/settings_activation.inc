/* Exact-build setting mutations. Native setters run only on the captured
 * game HWND thread. A logical row can be outside the scroll viewport: its
 * typed page/group/entry, actual GUI state and native predicates still must
 * agree. We do not fabricate a click or scroll position for those rows. */
typedef struct StRestoreStamp {
    uintptr_t window,model,pages,records; DWORD tick; BOOL verified;
    SettingsModel graph;
} StRestoreStamp;
static SRWLOCK st_stamp_lock=SRWLOCK_INIT;
static StRestoreStamp st_restore_stamp;
typedef struct StValueStamp {
    uintptr_t window,model,page,entry,setting;uint64_t bits;unsigned kind;DWORD tick;BOOL verified;
    BOOL formatted;WCHAR display[ST_TEXT_LIMIT];
    WCHAR text[ST_TEXT_LIMIT]; /* Exact string readback; not a hash or log value. */
} StValueStamp;
static StValueStamp st_value_stamp;
static BOOL st_stamp_matches(const StValueStamp *stamp,const SettingsDocument *doc,const SettingsItem *item) {
    return doc && doc->loaded && item && stamp->verified && GetTickCount()-stamp->tick<5000 &&
        stamp->window==doc->layout.window && stamp->model==doc->model.address && stamp->page==item->page &&
        stamp->entry==item->entry && stamp->setting==item->setting && stamp->kind==item->kind && stamp->bits==item->value.bits &&
        (item->kind!=ST_STRING || !wcscmp(stamp->text,item->display));
}
static BOOL st_value_confirmed(const SettingsDocument *doc,const SettingsItem *item) {
    StValueStamp stamp;
    AcquireSRWLockShared(&st_stamp_lock);stamp=st_value_stamp;ReleaseSRWLockShared(&st_stamp_lock);
    BOOL confirmed=st_stamp_matches(&stamp,doc,item);
    SecureZeroMemory(&stamp,sizeof(stamp));return confirmed;
}
static BOOL st_value_display(const SettingsDocument *doc,const SettingsItem *item,WCHAR *out,unsigned cap) {
    StValueStamp stamp;
    if(!out || cap<2) return FALSE;out[0]=0;
    AcquireSRWLockShared(&st_stamp_lock);stamp=st_value_stamp;ReleaseSRWLockShared(&st_stamp_lock);
    BOOL confirmed=st_stamp_matches(&stamp,doc,item) && stamp.formatted && *stamp.display && wcslen(stamp.display)<cap;
    if(confirmed) wcscpy(out,stamp.display);
    SecureZeroMemory(&stamp,sizeof(stamp));return confirmed;
}
static BOOL st_action_kind(unsigned kind,int action) {
    return action==NAV_TOGGLE?kind==ST_BOOL:
        (action==NAV_LEFT || action==NAV_RIGHT)?(kind==ST_FLOAT || kind==ST_INT):
        action==NAV_ACTIVATE && (kind==ST_BOOL || kind==ST_FLOAT || kind==ST_INT || kind==ST_ENUM || kind==ST_STRING);
}

static BOOL st_document_surface(const Menu *menu,const SettingsDocument *doc) {
    SettingsModel model; uintptr_t context,root,special;
    return doc && doc->loaded && st_model_current(doc,&model) && model.selected==doc->model.selected &&
        model.pages==doc->model.pages && model.records==doc->model.records &&
        native_surface(menu,doc->layout.window,doc->layout.button[ST_SAVE_CLOSE],0,&context,&root,&special) &&
        context==doc->layout.context && root==doc->layout.root && credits_other_contexts(menu,context);
}
static BOOL st_document_hidden(const Menu *menu,const SettingsDocument *doc) {
    SettingsModel model;
    return doc && doc->loaded && st_active_window(menu,doc->layout.window,FALSE) &&
        st_model(&doc->layout,&model) && model.address==doc->model.address && model.pages==doc->model.pages &&
        model.records==doc->model.records;
}
static BOOL st_restore_confirmed(const SettingsDocument *doc) {
    StRestoreStamp stamp; SettingsModel model;
    AcquireSRWLockShared(&st_stamp_lock); stamp=st_restore_stamp; ReleaseSRWLockShared(&st_stamp_lock);
    /* The aggregate native getter was evaluated on HWND after Restore.
     * Its stamp belongs to this exact model graph and expires promptly. */
    if(!(stamp.verified && GetTickCount()-stamp.tick<5000 && doc && doc->loaded &&
        st_model_current(doc,&model) && model.window==stamp.window && model.address==stamp.model &&
        model.pages==stamp.pages && model.records==stamp.records && !memcmp(&model,&stamp.graph,sizeof(model)))) return FALSE;
    /* Re-read all scalar/enum variants, including nonselected pages. Exotic
     * types remain covered by the bounded HWND aggregate observation. */
    for(unsigned p=0;p<model.page_count;++p) for(int32_t g=0;g<model.page[p].group_count;++g) {
        uintptr_t group,entries;int32_t count;
        if(!read_exact(model.page[p].groups+8u*(unsigned)g,&group,8) || !st_pointer_vector(group+0x48,ST_ENTRY_LIMIT,&entries,&count)) return FALSE;
        for(int32_t e=0;e<count;++e) {
            uintptr_t entry,setting;unsigned kind=ST_UNSUPPORTED;StValue pending,current,saved;
            if(!read_exact(entries+8u*(unsigned)e,&entry,8) || !read_exact(entry+0x30,&setting,8) || !setting) return FALSE;
            if(st_bool_type(setting))kind=ST_BOOL;else if(ach_vt(setting,0x6328DA8u))kind=ST_INT;
            else if(ach_vt(setting,0x62E08A8u))kind=ST_FLOAT;else if(st_enum_type(setting))kind=ST_ENUM;
            if(ach_vt(setting,0x65C0570u)) {
                WCHAR p[ST_TEXT_LIMIT],c[ST_TEXT_LIMIT],s[ST_TEXT_LIMIT];
                BOOL same=st_string(setting,0x100,p,ST_TEXT_LIMIT) && st_string(setting,0xE8,c,ST_TEXT_LIMIT) &&
                    st_string(setting,0xD0,s,ST_TEXT_LIMIT) && !wcscmp(p,c) && !wcscmp(p,s);
                SecureZeroMemory(p,sizeof(p));SecureZeroMemory(c,sizeof(c));SecureZeroMemory(s,sizeof(s));
                if(!same) return FALSE;
            }
            if(kind!=ST_UNSUPPORTED && (!st_value(setting,kind,0x100,&pending) || !st_value(setting,kind,0xE8,&current) ||
               !st_value(setting,kind,0xD0,&saved) || pending.bits!=current.bits || pending.bits!=saved.bits)) return FALSE;
        }
    }
    SettingsModel repeat;
    return st_model_current(doc,&repeat) && !memcmp(&model,&repeat,sizeof(model));
}
static BOOL st_request_matches(const ActivationRequest *request,const SettingsDocument *doc) {
    if(!doc || !doc->loaded || doc->layout.window!=request->settings_window ||
       doc->model.address!=request->settings_model || doc->model.pages!=request->settings_pages ||
       doc->model.records!=request->settings_records || doc->model.selected!=request->settings_page) return FALSE;
    if(request->settings_area==ST_AREA_OPTIONS) {
        SettingsItem item;
        return st_item_current(doc,request->settings_index,&item) && st_action_kind(item.kind,request->settings_input) && item.kind==request->settings_kind &&
            item.entry==request->settings_entry && item.setting==request->settings_setting &&
            item.control==request->settings_control && item.value.bits==request->settings_before &&
            (item.kind!=ST_STRING || !wcscmp(item.display,request->settings_before_text));
    }
    return request->settings_area<ST_AREA_COUNT && request->settings_index<st_area_count(doc,request->settings_area) &&
        (request->settings_area!=ST_AREA_TABS || doc->tab[request->settings_index].page==request->settings_target_page);
}
static BOOL st_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc)); BOOL ok=FALSE;
    if(!doc || request->settings_area==ST_AREA_OPTIONS || !st_load(&request->menu,doc) ||
       !st_request_matches(request,doc) || !st_button_binding(doc,request->settings_area,request->settings_index)) goto done;
    int footer_index=st_footer_native_index(doc,request->settings_index);
    *button=request->settings_area==ST_AREA_TABS?doc->tab[request->settings_index].widget:
        footer_index>=0?doc->layout.button[footer_index]:0;
    ok=*button==request->tester.ok_button && st_document_surface(&request->menu,doc) &&
        native_surface(&request->menu,doc->layout.window,doc->layout.button[ST_SAVE_CLOSE],0,context,root,special);
done:
    if(doc) {SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);} return ok;
}
static BOOL st_tooltips_clear(const Menu *menu) {
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t context,special,children[256]; uint32_t count;
        if(!read_exact(menu->found.tool_dialogs[r].parent+0xE0,&context,8) ||
           !read_exact(context+0xE0,&special,8) || !object_name_is(special,"_tooltip_root_") ||
           !gui_tree_children(special,children,&count)) return FALSE;
        for(unsigned i=0;i<count;++i) {
            uint32_t flags; float alpha[2];
            if(!read_exact(children[i]+0xD8,&flags,4) || !read_exact(children[i]+0x110,alpha,8)) return FALSE;
            if(!(flags&0x18u) && (alpha[0]!=0 || alpha[1]!=0)) return FALSE;
        }
    }
    return TRUE;
}
static BOOL st_item_gate(const Menu *menu,const SettingsDocument *doc,const SettingsItem *item) {
    return item->enabled && st_document_surface(menu,doc) && st_tooltips_clear(menu);
}
/* Only an explicit settings action may dismiss the one verified row tooltip.
 * This is the context's native removal path, not a click or raw flag write.
 * The same model/request and the cleared stack are required after the call. */
static BOOL st_prepare_tooltip(const ActivationRequest *request,SettingsDocument *doc) {
    int32_t count=0;StTooltip tooltip={0};
    if(!ca_commit_ready(request,request->sent) || !st_request_matches(request,doc) ||
       !read_exact(doc->layout.context+0x1CC,&count,4))return FALSE;
    if(!count)return st_tooltips_clear(&request->menu);
    if(count!=1 || !st_owned_tooltip(&request->menu,doc->layout.window,doc->layout.context,&tooltip))return FALSE;
#ifndef EU5ACCESS_READONLY_RESEARCH
    typedef void (*ClearCandidates)(uintptr_t);
    ((ClearCandidates)((uintptr_t)GetModuleHandleW(NULL)+0x3136970u))(tooltip.context);
    /* Removal can destroy a transient tooltip widget. Do not dereference its
     * old pointer; prove the empty stack and fresh tooltip-root children. */
    BOOL cleared=read_exact(tooltip.context+0x1CC,&count,4) && !count &&
        st_update(&request->menu,doc) && st_request_matches(request,doc) &&
        st_document_surface(&request->menu,doc) && st_tooltips_clear(&request->menu) &&
        ca_commit_ready(request,request->sent);
    activation_log(L"settings_owned_tooltip_dismissed",request,NULL,cleared);
    return cleared;
#else
    return FALSE;
#endif
}
static BOOL st_desired_bits(const StValue *value,int action,double edited,uint64_t *out) {
    double next=action==NAV_LEFT?value->value-value->step:action==NAV_RIGHT?value->value+value->step:edited;
    if(!st_finite(next)) return FALSE;
    if(next<value->min) next=value->min;
    if(next>value->max) next=value->max;
    if(value->kind==ST_BOOL) { *out=!value->bits; return TRUE; }
    if(value->kind==ST_FLOAT) { float number=(float)next; uint32_t bits; memcpy(&bits,&number,4); *out=bits; return TRUE; }
    if(value->kind==ST_INT || value->kind==ST_ENUM) {
        if(next<-2147483648.0 || next>2147483647.0 || (double)(int32_t)next!=next) return FALSE;
        *out=(uint32_t)(int32_t)next; return TRUE;
    }
    return FALSE;
}
#ifndef EU5ACCESS_READONLY_RESEARCH
typedef struct StEditor {
    const StChoices *choices; WCHAR title[ST_TEXT_LIMIT],value[ST_TEXT_LIMIT],hint[256];
    int choice; double number,min,max; DWORD committed; BOOL valid,text;
} StEditor;
static BOOL st_editor_template(CreateDialogTemplate *t,const StEditor *e) {
    BOOL list=e->choices!=NULL; ZeroMemory(t,sizeof(*t)); t->valid=TRUE;
    ca_dword(t,WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_SETFONT|DS_CENTER);
    ca_dword(t,0); ca_word(t,4); ca_word(t,0);ca_word(t,0);ca_word(t,300);ca_word(t,list?220:105);
    ca_word(t,0);ca_word(t,0);ca_string(t,e->title);ca_word(t,10);ca_string(t,L"MS Shell Dlg");
    ca_dialog_item(t,0,8,8,284,26,100,0x82,list?e->title:e->hint);
    ca_dialog_item(t,WS_TABSTOP|WS_BORDER|(list?LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL:ES_AUTOHSCROLL),
        8,38,284,list?140:18,101,list?0x83:0x81,L"");
    ca_dialog_item(t,WS_TABSTOP|BS_DEFPUSHBUTTON,130,list?188:70,78,20,IDOK,0x80,L"&Wybierz");
    ca_dialog_item(t,WS_TABSTOP|BS_PUSHBUTTON,214,list?188:70,78,20,IDCANCEL,0x80,L"&Anuluj");
    return t->valid;
}
static INT_PTR CALLBACK st_editor_proc(HWND dialog,UINT message,WPARAM wp,LPARAM lp) {
    StEditor *e=(StEditor *)GetWindowLongPtrW(dialog,DWLP_USER);
    if(message==WM_INITDIALOG) {
        e=(StEditor *)lp; SetWindowLongPtrW(dialog,DWLP_USER,(LONG_PTR)e); HWND control=GetDlgItem(dialog,101);
        if(e->choices) {
            for(unsigned i=0;i<e->choices->count;++i) if(SendMessageW(control,LB_ADDSTRING,0,(LPARAM)e->choices->label[i])<0) {
                EndDialog(dialog,IDCANCEL); return TRUE;
            }
            SendMessageW(control,LB_SETCURSEL,e->choices->selected,0);
        } else {
            SendMessageW(control,EM_SETLIMITTEXT,255,0);SetWindowTextW(control,e->value);SendMessageW(control,EM_SETSEL,0,-1);
        }
        SetFocus(control); return FALSE;
    }
    if(message==WM_COMMAND && e && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL)) {
        if(LOWORD(wp)==IDOK) {
            if(e->choices) {
                LRESULT index=SendDlgItemMessageW(dialog,101,LB_GETCURSEL,0,0);
                if(index<0 || (unsigned)index>=e->choices->count) return TRUE; e->choice=(int)index;
            } else if(e->text) {
                unsigned n=GetDlgItemTextW(dialog,101,e->value,ST_TEXT_LIMIT);
                if(n>255) {
                    MessageBoxW(dialog,L"Tekst jest zbyt długi. Maksymalnie255 znaków.",e->title,MB_OK|MB_ICONINFORMATION);return TRUE;
                }
                for(unsigned i=0;i<n;++i) if(e->value[i]<32) return TRUE;
            } else {
                WCHAR *end; unsigned n=GetDlgItemTextW(dialog,101,e->value,256);
                if(!n || n>254) return TRUE;
                for(unsigned i=0;i<n;++i) if(e->value[i]==L',') e->value[i]=L'.';
                e->number=wcstod(e->value,&end);
                while(*end==L' ') ++end;
                if(*end || !st_finite(e->number) || e->number<e->min || e->number>e->max) {
                    MessageBoxW(dialog,L"Wpisz liczbę w podanym zakresie.",e->title,MB_OK|MB_ICONINFORMATION); return TRUE;
                }
            }
            e->committed=GetTickCount();e->valid=TRUE;
        }
        EndDialog(dialog,LOWORD(wp));return TRUE;
    }
    if(message==WM_CLOSE) {EndDialog(dialog,IDCANCEL);return TRUE;}
    return FALSE;
}
/* These two predicates are exact-build pure getters, not setters. They
 * execute on HWND with the entry still in its selected page and group. */
static BOOL st_native_enabled(const SettingsItem *item) {
    typedef unsigned char (*Predicate)(uintptr_t); uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    return ((Predicate)(base+0x2B98E50u))(item->entry) && !((Predicate)(base+0x6F3910u))(item->entry);
}
static BOOL st_fresh_scalar_display(const SettingsItem *item,uint64_t bits,WCHAR *out,unsigned cap) {
    char bytes[8193],repeat[8193];unsigned length=0;unsigned char view[16]={0},owned[16]={0};BOOL ok=FALSE;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);StValue pending;float number;
    typedef void *(*Format)(void *,const void *,uintptr_t,const float *);
    typedef void (*FreeOwned)(void *);
    if(!out || cap<2) return FALSE;out[0]=0;
    if((item->kind!=ST_FLOAT && item->kind!=ST_INT) || !st_value(item->setting,item->kind,0x100,&pending) || pending.bits!=bits ||
       !pdx_read_utf8(item->setting+0x130,bytes,repeat,8192,&length) || !length) return FALSE;
    uintptr_t pointer=(uintptr_t)bytes;memcpy(view,&pointer,8);memcpy(view+8,&length,4);
    if(item->kind==ST_FLOAT) {uint32_t raw=(uint32_t)bits;memcpy(&number,&raw,4);}else number=(float)(int32_t)(uint32_t)bits;
    __try {
        ok=((Format)(base+0x7938B0u))(owned,view,0,&number)==owned && ca_text((uintptr_t)owned,out,cap,FALSE) &&
            st_clean_label(out) && st_value(item->setting,item->kind,0x100,&pending) && pending.bits==bits;
    } __finally {
        if((signed char)owned[15]<0) {
            void *allocation=NULL;memcpy(&allocation,owned,8);if(allocation)((FreeOwned)(base+0x5B09350u))(allocation);
        }
        SecureZeroMemory(owned,sizeof(owned));SecureZeroMemory(view,sizeof(view));
        SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(repeat,sizeof(repeat));
    }
    if(!ok)out[0]=0;return ok;
}
static BOOL st_set_value(const SettingsItem *item,uint64_t bits) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL); uint32_t raw=(uint32_t)bits;
    if(item->kind==ST_BOOL) {
        typedef void (*SetBool)(uintptr_t,unsigned char,unsigned char);
        ((SetBool)(base+0x36C9AC0u))(item->setting,(unsigned char)bits,1);
    } else if(item->kind==ST_FLOAT || item->kind==ST_INT) {
        typedef void (*SetScalar)(uintptr_t,const void *,unsigned char);
        ((SetScalar)(base+(item->kind==ST_FLOAT?0x74E6A0u:0x74E4B0u)))(item->setting,&raw,1);
    } else if(item->kind==ST_ENUM && st_enum_type(item->setting)) {
        uintptr_t vt,fn; typedef void (*SetIndex)(uintptr_t,int32_t,unsigned char);
        /* Compound dispatch requires a complete pre/post plan. It must never
         * fall through to the base Enum setter. */
        if(st_preset_type(item->setting)) return FALSE;
        if(!read_exact(item->setting,&vt,8) || !read_exact(vt+0x80,&fn,8) || fn!=base+0x36CDBE0u) return FALSE;
        ((SetIndex)fn)(item->setting,(int32_t)raw,1);
    } else return FALSE;
    StValue check,current;
    return st_value(item->setting,item->kind,0x100,&check) && check.bits==bits &&
        (check.event_requirement || (st_value(item->setting,item->kind,0xE8,&current) && current.bits==bits));
}
typedef struct StPresetDispatch { const ActivationRequest *request; DWORD committed; } StPresetDispatch;
static BOOL st_preset_native_condition(void *opaque,uintptr_t condition,uintptr_t target,BOOL *matches) {
    const StPresetDispatch *dispatch=opaque;uintptr_t before,after;
    if(!dispatch || !dispatch->request || !matches || !condition || !target ||
       GetCurrentThreadId()!=dispatch->request->thread || !ca_commit_ready(dispatch->request,dispatch->committed) ||
       !read_exact(condition+0x48,&before,8) || before!=target) return FALSE;
    typedef unsigned char (*Predicate)(uintptr_t);
    unsigned char answer=((Predicate)((uintptr_t)GetModuleHandleW(NULL)+0x36CB710u))(condition);
    if(answer>1 || !read_exact(condition+0x48,&after,8) || after!=before ||
       !ca_commit_ready(dispatch->request,dispatch->committed)) return FALSE;
    *matches=answer!=0;return TRUE;
}
static BOOL st_set_preset(const ActivationRequest *request,const SettingsDocument *doc,
                          const SettingsItem *item,uint64_t bits,DWORD committed) {
    BOOL ok=FALSE;StPresetPlan *plan=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*plan));
    StPresetDispatch dispatch={request,committed};uintptr_t vt,fn;
    if(!plan || !request || bits>INT32_MAX || !st_preset_type(item->setting) ||
       !st_preset_plan(doc,item,(unsigned)bits,st_preset_native_condition,&dispatch,plan) ||
       !st_item_gate(&request->menu,doc,item) || !st_native_enabled(item) ||
       !st_preset_plan_current(doc,item,plan) || !ca_commit_ready(request,committed) ||
       !read_exact(item->setting,&vt,8) || !read_exact(vt+0x80,&fn,8) ||
       fn!=(uintptr_t)GetModuleHandleW(NULL)+0x36CCF10u) goto done;
    typedef void (*SetIndex)(uintptr_t,int32_t,unsigned char);
    ((SetIndex)fn)(item->setting,(int32_t)bits,1);
    /* Index alone is insufficient: all typed target values and the exact
     * dependency graph must agree with the precomputed application. */
    ok=st_preset_ack(doc,item,plan);
done:
    if(plan) {SecureZeroMemory(plan,sizeof(*plan));HeapFree(GetProcessHeap(),0,plan);}return ok;
}
static BOOL st_set_string(const SettingsItem *item,const WCHAR *text) {
    char bytes[ST_TEXT_LIMIT*4];unsigned char view[16]={0};WCHAR pending[ST_TEXT_LIMIT],current[ST_TEXT_LIMIT];BOOL ok=FALSE;
    if(!item || item->kind!=ST_STRING || !text || !ach_vt(item->setting,0x65C0570u) || wcslen(text)>255) return FALSE;
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,-1,bytes,sizeof(bytes),NULL,NULL);
    if(n<=0) goto done;
    uintptr_t pointer=(uintptr_t)bytes;uint32_t length=(uint32_t)n-1;
    memcpy(view,&pointer,8);memcpy(view+8,&length,4);
    typedef void (*SetString)(uintptr_t,const void *,unsigned char);
    ((SetString)((uintptr_t)GetModuleHandleW(NULL)+0x36D5C60u))(item->setting,view,1);
    ok=st_string(item->setting,0x100,pending,ST_TEXT_LIMIT) && !wcscmp(text,pending) &&
        (item->value.event_requirement || (st_string(item->setting,0xE8,current,ST_TEXT_LIMIT) && !wcscmp(text,current)));
done:
    SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(view,sizeof(view));
    SecureZeroMemory(pending,sizeof(pending));SecureZeroMemory(current,sizeof(current));return ok;
}
#endif
static int st_checked_call(const ActivationRequest *request,OkBinding *binding) {
    int result=ACT_STATE_REJECTED; SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));
    if(!doc || !st_load(&request->menu,doc) || !st_request_matches(request,doc) ||
       !st_document_surface(&request->menu,doc) || !ca_commit_ready(request,request->sent)) goto done;
    binding->model=doc->model.address;binding->context=doc->layout.context;binding->base_root=doc->layout.root;
    AcquireSRWLockExclusive(&st_stamp_lock);ZeroMemory(&st_value_stamp,sizeof(st_value_stamp));ReleaseSRWLockExclusive(&st_stamp_lock);
#ifndef EU5ACCESS_READONLY_RESEARCH
    __try {
        if(!st_prepare_tooltip(request,doc)){result=ACT_OCCLUDED;goto native_done;}
        if(request->settings_area!=ST_AREA_OPTIONS) {
            AcquireSRWLockExclusive(&st_stamp_lock);ZeroMemory(&st_restore_stamp,sizeof(st_restore_stamp));ReleaseSRWLockExclusive(&st_stamp_lock);
            result=menu_checked_call(request,binding);
            if(result==ACT_MENU_DISPATCHED && request->settings_area==ST_AREA_FOOTER && request->settings_index==ST_RESTORE) {
                typedef unsigned char (*HasChanged)(uintptr_t); SettingsModel model;
                if(st_model(&doc->layout,&model) && model.address==request->settings_model && model.pages==request->settings_pages &&
                   !((HasChanged)((uintptr_t)GetModuleHandleW(NULL)+0x2B9C950u))(model.address)) {
                    StRestoreStamp stamp={0};
                    stamp.window=model.window;stamp.model=model.address;stamp.pages=model.pages;stamp.records=model.records;
                    stamp.tick=GetTickCount();stamp.verified=TRUE;stamp.graph=model;
                    AcquireSRWLockExclusive(&st_stamp_lock);st_restore_stamp=stamp;ReleaseSRWLockExclusive(&st_stamp_lock);
                }
            }
        } else {
            SettingsItem item; uint64_t desired=0; DWORD commit=request->sent; StChoices *choices=NULL,*repeat=NULL;
            WCHAR desired_text[ST_TEXT_LIMIT]={0};
            if(!st_item_current(doc,request->settings_index,&item) || !st_item_gate(&request->menu,doc,&item)) {result=ACT_OCCLUDED;goto action_done;}
            if(!st_native_enabled(&item)) {result=ACT_DISABLED;goto action_done;}
            double edited=item.value.value;
            if(request->settings_input==NAV_ACTIVATE && item.kind!=ST_BOOL) {
                StEditor editor={0};CreateDialogTemplate t; HMODULE own=NULL;
                editor.min=item.value.min;editor.max=item.value.max;wcscpy(editor.title,item.label);
                if(item.kind==ST_ENUM) {
                    choices=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*choices));
                    if(!choices || !st_choices(&doc->model,&item,choices)) goto editor_done;
                    editor.choices=choices;
                } else if(item.kind==ST_STRING) {
                    editor.text=TRUE;wcscpy(editor.value,item.display);
                    wcscpy(editor.hint,L"Wpisz tekst. Enter zapisuje do ustawienia, Escape anuluje edycję.");
                } else if(item.kind==ST_INT || item.kind==ST_FLOAT) {
                    swprintf(editor.value,256,L"%.9g",item.value.value);
                    swprintf(editor.hint,256,L"Wartość od %.9g do %.9g. Krok %.9g.",item.value.min,item.value.max,item.value.step);
                } else goto editor_done;
                GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)(uintptr_t)&st_editor_proc,&own);
                if(!own || !st_editor_template(&t,&editor)) {result=ACT_CALL_FAILED;goto editor_done;}
                INT_PTR answer=DialogBoxIndirectParamW(own,(DLGTEMPLATE *)t.data,request->window,st_editor_proc,(LPARAM)&editor);
                if(answer==-1) {result=ACT_CALL_FAILED;goto editor_done;}
                if(answer!=IDOK || !editor.valid) {result=ACT_CA_CANCELLED;goto editor_done;}
                commit=editor.committed;edited=item.kind==ST_ENUM?(double)editor.choice:editor.number;
                if(!ca_commit_ready(request,commit) || !st_update(&request->menu,doc) || !st_request_matches(request,doc) ||
                   !st_item_current(doc,request->settings_index,&item)) {result=ACT_EXPIRED;goto editor_done;}
                if(item.kind==ST_ENUM) {
                    repeat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*repeat));
                    if(!repeat || !st_choices(&doc->model,&item,repeat) || memcmp(choices,repeat,sizeof(*choices))) {result=ACT_EXPIRED;goto editor_done;}
                }
                if(item.kind==ST_STRING) wcscpy(desired_text,editor.value);
                else if(!st_desired_bits(&item.value,NAV_ACTIVATE,edited,&desired)) {result=ACT_STATE_REJECTED;goto editor_done;}
                result=ACT_IDLE;
editor_done:
                SecureZeroMemory(&editor,sizeof(editor));SecureZeroMemory(&t,sizeof(t));
                if(choices) HeapFree(GetProcessHeap(),0,choices);if(repeat) HeapFree(GetProcessHeap(),0,repeat);
                if(result!=ACT_IDLE) goto action_done;
            } else if(!st_desired_bits(&item.value,request->settings_input,edited,&desired)) goto action_done;
            if(!st_item_gate(&request->menu,doc,&item) || !ca_commit_ready(request,commit) || !st_native_enabled(&item) ||
               !ca_commit_ready(request,commit)) {result=ACT_EXPIRED;goto action_done;}
            SettingsItem final;
            if(!st_item_current(doc,request->settings_index,&final) || final.entry!=item.entry || final.setting!=item.setting ||
               final.control!=item.control || final.kind!=item.kind || memcmp(&final.value,&item.value,sizeof(item.value)) ||
               (final.kind==ST_STRING && wcscmp(final.display,item.display)) ||
               !final.enabled || !ca_commit_ready(request,commit)) {result=ACT_EXPIRED;goto action_done;}
            BOOL changed=final.kind==ST_STRING?st_set_string(&final,desired_text):
                final.kind==ST_ENUM && st_preset_type(final.setting)?st_set_preset(request,doc,&final,desired,commit):
                st_set_value(&final,desired);
            result=changed?ACT_CA_EDITED:ACT_CALL_FAILED;
            if(result==ACT_CA_EDITED) {
                StValueStamp stamp={0};
                stamp.window=doc->layout.window;stamp.model=doc->model.address;stamp.page=final.page;stamp.entry=final.entry;
                stamp.setting=final.setting;stamp.bits=desired;stamp.kind=final.kind;stamp.tick=GetTickCount();stamp.verified=TRUE;
                if(final.kind==ST_STRING) wcscpy(stamp.text,desired_text);
                if(final.kind==ST_FLOAT || final.kind==ST_INT) stamp.formatted=st_fresh_scalar_display(&final,desired,stamp.display,ST_TEXT_LIMIT);
                AcquireSRWLockExclusive(&st_stamp_lock);st_value_stamp=stamp;ReleaseSRWLockExclusive(&st_stamp_lock);
            }
action_done:
            SecureZeroMemory(desired_text,sizeof(desired_text));
        }
native_done:;
    } __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&activation_disabled,1);result=ACT_FAULT;}
#endif
done:
    if(doc) {SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);}return result;
}
static BOOL request_st_action(HMODULE self,const Menu *menu,const SettingsDocument *doc,unsigned area,unsigned index,int action,DWORD key_tick) {
    ActivationRequest request={0};SettingsModel model;
    if(!doc || area>=ST_AREA_COUNT || index>=st_area_count(doc,area) || !st_model_current(doc,&model) ||
       model.selected!=doc->model.selected || !st_document_surface(menu,doc)) return FALSE;
    request.settings_action=TRUE;request.menu=*menu;request.found=menu->found;
    request.settings_window=doc->layout.window;request.settings_model=model.address;
    request.settings_pages=model.pages;request.settings_records=model.records;request.settings_page=model.selected;
    request.settings_area=area;request.settings_index=index;request.settings_input=action;request.entry_id=72+area;
    if(area==ST_AREA_OPTIONS) {
        SettingsItem item;
        if(!st_item_current(doc,index,&item) || !item.enabled || !st_action_kind(item.kind,action) ||
           (item.kind!=ST_BOOL && item.kind!=ST_INT && item.kind!=ST_FLOAT && item.kind!=ST_ENUM && item.kind!=ST_STRING)) return FALSE;
        request.settings_kind=item.kind;request.settings_entry=item.entry;request.settings_setting=item.setting;
        request.settings_control=item.control;request.settings_before=item.value.bits;
        if(item.kind==ST_STRING) wcscpy(request.settings_before_text,item.display);
        wcscpy(request.label,L"Ustawienie");
    } else {
        if(action!=NAV_ACTIVATE || !st_button_binding(doc,area,index)) return FALSE;
        int footer_index=st_footer_native_index(doc,index);
        request.menu_action=TRUE;request.tester.ok_button=area==ST_AREA_TABS?doc->tab[index].widget:
            footer_index>=0?doc->layout.button[footer_index]:0;
        if(area==ST_AREA_TABS) request.settings_target_page=doc->tab[index].page;
        wcscpy(request.label,area==ST_AREA_TABS?L"Zakładka":index==ST_RESTORE?L"Odrzuć":L"Zapisz i zamknij");
    }
    return post_activation(self,&request,key_tick);
}
