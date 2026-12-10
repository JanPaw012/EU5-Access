/* Profile field mutation belongs to the captured game HWND thread. The
 * actual Create/Hide script is dispatched only through the native button
 * after its inherited typed expression and full surface are checked. */
static BOOL sp_surface(const ActivationRequest *request,SocialProfileLayout *layout,SocialProfileModel *model) {
    uintptr_t context,root,special,widget,controller,records,backend,owned;
    return sp_snapshot(&request->menu,request->profile_window,layout,model) && model->address==request->profile_model &&
        menu_account_widget_resolve(request->menu.panel,&widget) &&
        menu_account_signed_in_model(widget,&controller,&records,&backend) && backend==model->backend &&
        read_exact(controller+0x20,&owned,8) && owned==model->address &&
        native_surface(&request->menu,layout->window,layout->button[1],layout->inner,&context,&root,&special) &&
        credits_other_contexts(&request->menu,context);
}
static BOOL sp_dialog_template(CreateDialogTemplate *t) {
    const WCHAR *title=L"Nazwa użytkownika profilu społecznościowego";
    ZeroMemory(t,sizeof(*t)); t->valid=TRUE;
    ca_dword(t,WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_SETFONT|DS_CENTER);
    ca_dword(t,0); ca_word(t,4); ca_word(t,0); ca_word(t,0); ca_word(t,260); ca_word(t,90);
    ca_word(t,0); ca_word(t,0); ca_string(t,title); ca_word(t,10); ca_string(t,L"MS Shell Dlg");
    ca_dialog_item(t,0,8,8,244,18,100,0x82,title);
    ca_dialog_item(t,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,8,28,244,18,101,0x81,L"");
    ca_dialog_item(t,WS_TABSTOP|BS_DEFPUSHBUTTON,90,61,78,20,IDOK,0x80,L"&Zapisz");
    ca_dialog_item(t,WS_TABSTOP|BS_PUSHBUTTON,174,61,78,20,IDCANCEL,0x80,L"&Anuluj");
    return t->valid;
}
static int sp_checked_call(const ActivationRequest *request,OkBinding *binding) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL); SocialProfileLayout layout,again; SocialProfileModel model,repeat;
    if(request->profile_kind!=SP_NAME || !sp_surface(request,&layout,&model) ||
       !ca_commit_ready(request,request->sent)) return ACT_STATE_REJECTED;
    binding->model=model.address; binding->context=layout.context; binding->base_root=layout.root;
    if(sp_busy(&model)) return ACT_DISABLED;
#ifndef EU5ACCESS_READONLY_RESEARCH
    CreateEditor editor={0}; CreateDialogTemplate dialog_template; int result=ACT_CA_CANCELLED;
    char utf8[1024]={0}; unsigned char pdx[16]={0},before_digest[32]={0},after_digest[32]={0}; WCHAR check[256]={0};
    editor.kind=CA_EMAIL; /* Plain text, shared editor's 255-character limit. */
    if(!sp_name(&model,editor.value,256) || !sp_digest(&model,before_digest)) {
        SecureZeroMemory(&editor,sizeof(editor)); SecureZeroMemory(before_digest,sizeof(before_digest)); return ACT_STATE_REJECTED;
    }
    __try {
        if(!ca_visible_widget(&request->menu,layout.context,layout.root,layout.edit)) result=ACT_OCCLUDED;
        else if(!sp_dialog_template(&dialog_template)) result=ACT_CALL_FAILED;
        else {
            HMODULE own=NULL;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              (LPCWSTR)(uintptr_t)&ca_editor_proc,&own);
            INT_PTR dialog=DialogBoxIndirectParamW(own,(DLGTEMPLATE *)dialog_template.data,request->window,ca_editor_proc,(LPARAM)&editor);
            if(dialog==-1) result=ACT_CALL_FAILED;
            else if(dialog==IDOK && editor.valid) {
                if(!ca_commit_ready(request,editor.committed) || !sp_surface(request,&again,&repeat) ||
                   memcmp(&layout,&again,sizeof(layout)) || memcmp(&model,&repeat,sizeof(model)) || sp_busy(&repeat) ||
                   !sp_digest(&repeat,after_digest) || memcmp(before_digest,after_digest,32) ||
                   !ca_visible_widget(&request->menu,again.context,again.root,again.edit) ||
                   !ca_commit_ready(request,editor.committed)) result=ACT_EXPIRED;
                else {
                    int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,editor.value,-1,utf8,sizeof(utf8),NULL,NULL);
                    if(size<=0 || size>1024) result=ACT_CALL_FAILED;
                    else {
                        uintptr_t pointer=(uintptr_t)utf8; uint32_t length=(uint32_t)size-1,capacity=(uint32_t)size|0x80000000u;
                        memcpy(pdx,&pointer,8); memcpy(pdx+8,&length,4); memcpy(pdx+12,&capacity,4);
                        typedef void (*SetText)(uintptr_t,const void *);
                        ((SetText)(base+0x2B984D0u))(model.address,pdx);
                        result=sp_name(&model,check,256) && !wcscmp(check,editor.value)?ACT_CA_EDITED:ACT_CALL_FAILED;
                    }
                }
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { InterlockedExchange(&activation_disabled,1); result=ACT_FAULT; }
    SecureZeroMemory(utf8,sizeof(utf8)); SecureZeroMemory(pdx,sizeof(pdx)); SecureZeroMemory(check,sizeof(check));
    SecureZeroMemory(before_digest,sizeof(before_digest)); SecureZeroMemory(after_digest,sizeof(after_digest));
    SecureZeroMemory(&editor,sizeof(editor)); SecureZeroMemory(&dialog_template,sizeof(dialog_template)); return result;
#else
    (void)base; (void)again; (void)repeat; return ACT_STATE_REJECTED;
#endif
}
static BOOL request_sp_action(HMODULE self,const Menu *menu,const SocialProfileLayout *layout,const SocialProfileModel *model,
                              unsigned kind,BOOL confirmed,const unsigned char digest[32],DWORD key_tick) {
    ActivationRequest request={0}; BOOL sent=FALSE;
    if(kind!=SP_NAME && kind!=SP_CREATE && kind!=SP_CANCEL) return FALSE;
    request.profile_action=TRUE; request.menu=*menu; request.found=menu->found;
    request.profile_window=layout->window; request.profile_model=model->address; request.profile_kind=kind;
    request.entry_id=64+kind; request.confirmed=confirmed;
    if(kind!=SP_NAME) {
        request.menu_action=TRUE; request.tester.ok_button=layout->button[kind==SP_CREATE?0:1];
        if(kind==SP_CREATE) {
            if(!confirmed || !digest || !sp_submit_ready(model)) goto done;
            memcpy(request.profile_digest,digest,32);
        }
    }
    wcscpy(request.label,kind==SP_NAME?L"Nazwa użytkownika":kind==SP_CREATE?L"Utwórz profil":L"Anuluj");
    sent=post_activation(self,&request,key_tick);
done:
    SecureZeroMemory(request.profile_digest,sizeof(request.profile_digest)); return sent;
}
