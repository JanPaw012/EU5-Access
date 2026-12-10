/* Native primary events for DLC/mod/create/save. The two independently
 * proved setters are used only by the owned accessible playset selector;
 * they preserve the GUI's SetSelectedId -> SetActiveId order on HWND. */
typedef struct DmePlaysets {
    uintptr_t front,backend;int32_t front_count,backend_count,active;
    unsigned count;int32_t id[DMC_ROWS];WCHAR name[DMC_ROWS][256];
} DmePlaysets;
static BOOL dme_playsets(const DmcDocument *d,DmePlaysets *out) {
    DmePlaysets p={0};unsigned char blocked=0;
    if(!d || !d->loaded || !read_exact(d->snapshot.mods+0x148,&blocked,1) || blocked ||
       !ach_vector(d->snapshot.mods+0xC0,DMC_ROWS,0xA8,&p.front,&p.front_count) ||
       !ach_vector(d->backend+0xC0,DMC_ROWS,0x70,&p.backend,&p.backend_count) ||
       !read_exact(d->backend+0xF0,&p.active,4))return FALSE;
    for(int32_t i=0;i<p.front_count;++i) {
        int32_t id=0;if(!read_exact(p.front+0xA8u*i+0x68,&id,4) || id<1)return FALSE;
        if(id==1)continue; /* IsEditable2B7E720: backend ID1 is reserved. */
        for(unsigned j=0;j<p.count;++j)if(p.id[j]==id)return FALSE;
        unsigned matches=0;uintptr_t model=0;
        for(int32_t j=0;j<p.backend_count;++j){int32_t other=0;uintptr_t at=p.backend+0x70u*j;
            if(!read_exact(at+0x1C,&other,4))return FALSE;if(other==id){++matches;model=at;}}
        if(matches!=1 || p.count>=DMC_ROWS || !ach_plain_text(model,p.name[p.count],256))return FALSE;
        p.id[p.count++]=id;
    }
    if(!p.count)return FALSE;*out=p;SecureZeroMemory(&p,sizeof(p));return TRUE;
}
static BOOL dme_source(const ActivationRequest *r,DmcDocument *d) {
    unsigned char blocked=0;
    return r->dlc_mods_action && dm_snapshot(&r->menu,&d->snapshot) && d->snapshot.open &&
        d->snapshot.front_model==r->dlc_mods_main && d->snapshot.mods==r->dlc_mods_model &&
        d->snapshot.window==r->dlc_mods_window && dmc_sources(&d->snapshot,d) &&
        (d->loaded=TRUE) && d->id==r->dlc_mods_id && d->playset==r->dlc_mods_playset &&
        read_exact(d->snapshot.mods+0x148,&blocked,1) && !blocked;
}
static BOOL dme_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    DmcDocument d={0};DmcRow row={0},state={0};unsigned kind=r->dlc_mods_kind;
    if(!r->menu_action || !dme_source(r,&d))return FALSE;
    if(kind==DME_DLC || kind==DME_MOD) {
        unsigned g=kind==DME_MOD;row.model=r->dlc_mods_target;row.anchor=r->dlc_mods_anchor;row.text=r->dlc_mods_text;
        row.button=r->tester.ok_button;row.type=g?(r->dlc_mods_before?102:168):101;
        uintptr_t at=row.text;BOOL linked=row.type==102;
        if(!linked)for(unsigned i=0;at && i<16;++i){if(at==row.button){linked=TRUE;break;}if(!read_exact(at+0xF0,&at,8))return FALSE;}
        if(!linked || !dmc_row_state(&d,g,&row,&state) || !state.enabled ||
           (g?state.selected:state.checked)!=r->dlc_mods_before)return FALSE;
    } else if(kind==DME_CREATE) {
        WCHAR name[256]={0};d.create_button=r->tester.ok_button;d.create_edit=r->dlc_mods_text;
        BOOL same=dme_name(&d,name) && *name && !wcscmp(name,r->settings_before_text);
        SecureZeroMemory(name,sizeof(name));if(!same)return FALSE;
    } else if(kind==DME_SAVE)d.footer[0]=r->tester.ok_button;
    else if(kind==DME_APPLY) {
        unsigned char digest[32];d.footer[1]=r->tester.ok_button;
        BOOL same=r->confirmed && GetTickCount()-r->dlc_mods_apply_armed<15000u &&
            dap_digest(&d,TRUE,digest) && !memcmp(digest,r->dlc_mods_apply_digest,32);
        SecureZeroMemory(digest,sizeof(digest));if(!same)return FALSE;
    }
    else return FALSE;
    if(!dme_binding(&d,kind,(kind==DME_DLC || kind==DME_MOD)?&row:NULL) ||
       !native_surface(&r->menu,d.snapshot.window,d.snapshot.button,d.snapshot.window,context,root,special) ||
       !credits_other_contexts(&r->menu,*context))return FALSE;
    *button=r->tester.ok_button;return TRUE;
}
typedef struct DmeEditor { const DmePlaysets *sets;BOOL list,valid;WCHAR value[256];int choice;DWORD committed; } DmeEditor;
static INT_PTR CALLBACK dme_editor_proc(HWND dialog,UINT message,WPARAM wp,LPARAM lp) {
    DmeEditor *e=(DmeEditor *)GetWindowLongPtrW(dialog,DWLP_USER);
    if(message==WM_INITDIALOG) {
        e=(DmeEditor *)lp;SetWindowLongPtrW(dialog,DWLP_USER,(LONG_PTR)e);HWND control=GetDlgItem(dialog,101);
        if(e->list) {
            for(unsigned i=0;i<e->sets->count;++i){if(SendMessageW(control,LB_ADDSTRING,0,(LPARAM)e->sets->name[i])<0){EndDialog(dialog,IDCANCEL);return TRUE;}}
            SendMessageW(control,LB_SETCURSEL,e->choice,0);
        } else {SendMessageW(control,EM_SETLIMITTEXT,255,0);SetWindowTextW(control,e->value);SendMessageW(control,EM_SETSEL,0,-1);}
        SetFocus(control);return FALSE;
    }
    if(message==WM_COMMAND && e && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL)) {
        if(LOWORD(wp)==IDOK) {
            if(e->list){LRESULT choice=SendDlgItemMessageW(dialog,101,LB_GETCURSEL,0,0);if(choice<0 || (unsigned)choice>=e->sets->count)return TRUE;e->choice=(int)choice;}
            else {int length=GetWindowTextLengthW(GetDlgItem(dialog,101));if(length<0 || length>255 || GetDlgItemTextW(dialog,101,e->value,256)!=(UINT)length)return TRUE;}
            e->valid=TRUE;e->committed=GetTickCount();
        }
        EndDialog(dialog,LOWORD(wp));return TRUE;
    }
    if(message==WM_CLOSE){EndDialog(dialog,IDCANCEL);return TRUE;}return FALSE;
}
static BOOL dme_editor_template(CreateDialogTemplate *t,BOOL list) {
    const WCHAR *title=list?L"Wybierz zestaw":L"Nazwa nowego zestawu";ZeroMemory(t,sizeof(*t));t->valid=TRUE;
    ca_dword(t,WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_SETFONT|DS_CENTER);ca_dword(t,0);
    ca_word(t,4);ca_word(t,0);ca_word(t,0);ca_word(t,260);ca_word(t,list?205:90);ca_word(t,0);ca_word(t,0);
    ca_string(t,title);ca_word(t,10);ca_string(t,L"MS Shell Dlg");
    ca_dialog_item(t,0,8,8,244,18,100,0x82,title);
    ca_dialog_item(t,WS_TABSTOP|WS_BORDER|(list?LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL:ES_AUTOHSCROLL),8,28,244,list?135:18,101,list?0x83:0x81,L"");
    ca_dialog_item(t,WS_TABSTOP|BS_DEFPUSHBUTTON,90,list?176:61,78,20,IDOK,0x80,list?L"&Wybierz":L"&Zapisz pole");
    ca_dialog_item(t,WS_TABSTOP|BS_PUSHBUTTON,174,list?176:61,78,20,IDCANCEL,0x80,L"&Anuluj");return t->valid;
}
static BOOL dme_editor_surface(const ActivationRequest *r,DmcDocument *d) {
    uintptr_t c=0,root=0,special=0;
    if(!dme_source(r,d))return FALSE;
    d->dropdown=r->dlc_mods_header;d->create_edit=r->dlc_mods_text;d->create_button=r->dlc_mods_target;
    if(r->dlc_mods_kind==DME_NAME && !dme_create_pair(d))return FALSE;
    if(r->dlc_mods_kind==DME_SELECT && (!ach_vt(d->dropdown,0x656ECF8u) || !object_name_is(d->dropdown,"playset_dropdown") ||
       !dmc_inside(&d->snapshot,d->dropdown,TRUE)))return FALSE;
    return native_surface(&r->menu,d->snapshot.window,d->snapshot.button,d->snapshot.window,&c,&root,&special) &&
        credits_other_contexts(&r->menu,c);
}
static int dme_checked_call(const ActivationRequest *r,OkBinding *binding) {
    DmcDocument d={0},again={0};BOOL list=r->dlc_mods_kind==DME_SELECT;unsigned kind=r->dlc_mods_kind;
    if((kind!=DME_NAME && !list) || !ca_commit_ready(r,r->sent) || !dme_editor_surface(r,&d))return ACT_STATE_REJECTED;
    binding->model=d.snapshot.mods;binding->context=d.snapshot.context;binding->base_root=d.snapshot.root;
#ifndef EU5ACCESS_READONLY_RESEARCH
    int result=ACT_CA_CANCELLED;DmeEditor editor={0};CreateDialogTemplate t;uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    DmePlaysets *sets=NULL,*repeat=NULL;WCHAR before[256]={0},check[256]={0};char utf8[1024]={0};unsigned char pdx[16]={0};
    if(list){sets=(DmePlaysets *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*sets));repeat=(DmePlaysets *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*repeat));}
    editor.list=list;editor.sets=sets;editor.choice=0;
    __try {
        uintptr_t control=list?d.dropdown:d.create_edit;
        if(!ca_visible_widget(&r->menu,d.snapshot.context,d.snapshot.root,control))result=ACT_OCCLUDED;
        else if((list && (!sets || !repeat || !dme_playsets(&d,sets))) || (!list && !dme_name(&d,before)))result=ACT_STATE_REJECTED;
        else if(!dme_editor_template(&t,list))result=ACT_CALL_FAILED;
        else {
            if(list){for(unsigned i=0;i<sets->count;++i)if(sets->id[i]==d.id)editor.choice=(int)i;}else wcscpy(editor.value,before);
            HMODULE own=NULL;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)(uintptr_t)&dme_editor_proc,&own);
            INT_PTR dialog=DialogBoxIndirectParamW(own,(DLGTEMPLATE *)t.data,r->window,dme_editor_proc,(LPARAM)&editor);
            if(dialog==-1)result=ACT_CALL_FAILED;
            else if(dialog==IDOK && editor.valid) {
                if(!ca_commit_ready(r,editor.committed) || !dme_editor_surface(r,&again) ||
                   !ca_visible_widget(&r->menu,again.snapshot.context,again.snapshot.root,control))result=ACT_EXPIRED;
                else if(list) {
                    if(!dme_playsets(&again,repeat) || memcmp(sets,repeat,sizeof(*sets)) || editor.choice<0 || (unsigned)editor.choice>=sets->count ||
                       !ca_commit_ready(r,editor.committed))result=ACT_EXPIRED;
                    else {
                        int32_t id=sets->id[editor.choice];typedef void (*SetId)(uintptr_t,int32_t);
                        /* ABI and effects proved in Ghidra/instructions. The
                         * selector mirrors only the enabled editable row. */
                        ((SetId)(base+0x2B7A820u))(d.snapshot.mods,id);
                        ((SetId)(base+0x2B7A700u))(d.snapshot.mods,id);
                        DmcDocument current={0};DmePlaysets after={0};
                        result=dm_snapshot(&r->menu,&current.snapshot) && current.snapshot.open &&
                            current.snapshot.mods==d.snapshot.mods && dmc_sources(&current.snapshot,&current) && (current.loaded=TRUE) &&
                            current.id==id && dme_playsets(&current,&after) && after.active==id?ACT_CA_EDITED:ACT_CALL_FAILED;
                        SecureZeroMemory(&after,sizeof(after));
                    }
                } else {
                    if(!dme_name(&again,check) || wcscmp(check,before) || !ca_commit_ready(r,editor.committed))result=ACT_EXPIRED;
                    else {
                        int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,editor.value,-1,utf8,sizeof(utf8),NULL,NULL);
                        if(size<1)result=ACT_CALL_FAILED;
                        else {
                            uintptr_t p=(uintptr_t)utf8;uint32_t length=(unsigned)size-1,capacity=(unsigned)size|0x80000000u;
                            memcpy(pdx,&p,8);memcpy(pdx+8,&length,4);memcpy(pdx+12,&capacity,4);
                            typedef void (*SetText)(uintptr_t,const void *);
                            ((SetText)(base+0x323AFE0u))(d.create_edit,pdx);
                            result=dme_name(&again,check) && !wcscmp(check,editor.value)?ACT_CA_EDITED:ACT_CALL_FAILED;
                        }
                    }
                }
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER){InterlockedExchange(&activation_disabled,1);result=ACT_FAULT;}
    SecureZeroMemory(&editor,sizeof(editor));SecureZeroMemory(&t,sizeof(t));SecureZeroMemory(before,sizeof(before));SecureZeroMemory(check,sizeof(check));
    SecureZeroMemory(utf8,sizeof(utf8));SecureZeroMemory(pdx,sizeof(pdx));
    if(sets){SecureZeroMemory(sets,sizeof(*sets));HeapFree(GetProcessHeap(),0,sets);}if(repeat){SecureZeroMemory(repeat,sizeof(*repeat));HeapFree(GetProcessHeap(),0,repeat);}return result;
#else
    (void)again;(void)list;return ACT_STATE_REJECTED;
#endif
}
static BOOL request_dme(HMODULE self,const Menu *menu,const DmcDocument *d,unsigned kind,unsigned index,DWORD tick) {
    ActivationRequest r={0};DmcRow row={0};if(!dmc_current(menu,d) || kind<DME_DLC || kind>DME_SELECT)return FALSE;
    r.dlc_mods_action=TRUE;r.menu=*menu;r.found=menu->found;r.entry_id=MENU_ENTRY_MODS_ID;r.dlc_mods_kind=kind;
    r.dlc_mods_main=d->snapshot.front_model;r.dlc_mods_model=d->snapshot.mods;r.dlc_mods_window=d->snapshot.window;
    r.dlc_mods_playset=d->playset;r.dlc_mods_id=d->id;r.menu_action=kind<DME_NAME;
    if(kind==DME_DLC || kind==DME_MOD) {
        unsigned g=kind==DME_MOD;if(index>=d->rows[g] || !dmc_row_state(d,g,&d->row[g][index],&row) || !row.enabled || !dme_binding(d,kind,&row))return FALSE;
        r.tester.ok_button=row.button;r.dlc_mods_target=row.model;r.dlc_mods_anchor=row.anchor;r.dlc_mods_text=row.text;
        r.dlc_mods_before=g?row.selected:row.checked;wcscpy(r.label,g?L"Przełącz mod":L"Przełącz DLC");
    } else if(kind==DME_CREATE || kind==DME_SAVE) {
        r.tester.ok_button=kind==DME_CREATE?d->create_button:d->footer[0];
        if(!dme_binding(d,kind,NULL))return FALSE;
        if(kind==DME_CREATE){r.dlc_mods_text=d->create_edit;WCHAR text[256]={0};BOOL ok=dme_name(d,text) && *text;
            if(ok)wcscpy(r.settings_before_text,text);SecureZeroMemory(text,sizeof(text));if(!ok)return FALSE;}
        wcscpy(r.label,kind==DME_CREATE?L"Utwórz zestaw":L"Zapisz zestawy");
    } else {
        r.dlc_mods_header=d->dropdown;r.dlc_mods_text=d->create_edit;r.dlc_mods_target=d->create_button;
        wcscpy(r.label,kind==DME_SELECT?L"Wybierz zestaw":L"Nazwa nowego zestawu");
    }
    BOOL ok=post_activation(self,&r,tick);SecureZeroMemory(&r,sizeof(r));return ok;
}
static BOOL request_dap(HMODULE self,const Menu *menu,const DmcDocument *d,const unsigned char digest[32],DWORD armed,DWORD tick) {
    ActivationRequest r={0};unsigned char fresh[32];DapState state;
    BOOL valid=dmc_current(menu,d) && dap_state(d,&state) && dap_can_apply(d,&state) &&
        dap_digest(d,TRUE,fresh) && !memcmp(digest,fresh,32) && GetTickCount()-armed<15000u &&
        dme_binding(d,DME_APPLY,NULL);
    SecureZeroMemory(fresh,sizeof(fresh));if(!valid)return FALSE;
    r.dlc_mods_action=TRUE;r.menu_action=TRUE;r.confirmed=TRUE;r.menu=*menu;r.found=menu->found;
    r.entry_id=MENU_ENTRY_MODS_ID;r.dlc_mods_kind=DME_APPLY;
    r.dlc_mods_main=d->snapshot.front_model;r.dlc_mods_model=d->snapshot.mods;r.dlc_mods_window=d->snapshot.window;
    r.dlc_mods_playset=d->playset;r.dlc_mods_id=d->id;r.tester.ok_button=d->footer[1];
    memcpy(r.dlc_mods_apply_digest,digest,32);r.dlc_mods_apply_armed=armed;wcscpy(r.label,L"Zastosuj zestaw");
    BOOL ok=post_activation(self,&r,tick);SecureZeroMemory(&r,sizeof(r));return ok;
}
