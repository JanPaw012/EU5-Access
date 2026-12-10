/* All LoginView setters and native actions run on the captured HWND thread.
 * The standard private editor is shared with CreateAccount, but every model,
 * surface and commit validation below belongs to LoginView. */
static BOOL lg_surface(const ActivationRequest *request,LoginLayout *layout,LoginModel *model) {
    uintptr_t context,root,special;
    return lg_snapshot(&request->menu,request->login_window,layout,model) && model->address==request->login_model &&
        native_surface(&request->menu,layout->window,layout->button[3],layout->inner,&context,&root,&special) &&
        credits_other_contexts(&request->menu,context);
}
static BOOL lg_digest(const LoginModel *model,unsigned char out[32]) {
    HCRYPTPROV provider=0; HCRYPTHASH hash=0; WCHAR field[256]={0}; DWORD length=32; BOOL ok=FALSE;
    if(!CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)) goto done;
    for(unsigned i=0;i<2;++i) {
        if(!lg_field(model,i,field) || !CryptHashData(hash,(BYTE *)field,(DWORD)((wcslen(field)+1)*2),0)) goto done;
        SecureZeroMemory(field,sizeof(field));
    }
    ok=CryptGetHashParam(hash,HP_HASHVAL,out,&length,0) && length==32;
done:
    SecureZeroMemory(field,sizeof(field)); if(hash) CryptDestroyHash(hash); if(provider) CryptReleaseContext(provider,0); return ok;
}
static int lg_checked_call(const ActivationRequest *request,OkBinding *binding) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL); LoginLayout layout,again; LoginModel model,repeat;
    if(request->login_kind>LG_PASSWORD || !lg_surface(request,&layout,&model) || !ca_commit_ready(request,request->sent)) return ACT_STATE_REJECTED;
    binding->model=model.address; binding->context=layout.context; binding->base_root=layout.root;
    if(lg_busy(&model)) return ACT_DISABLED;
#ifndef EU5ACCESS_READONLY_RESEARCH
    CreateEditor editor={0}; CreateDialogTemplate dialog_template; int result=ACT_CA_CANCELLED;
    char utf8[1024]={0}; unsigned char pdx[16]={0},before_digest[32]={0},after_digest[32]={0}; WCHAR check[256]={0};
    editor.kind=request->login_kind;
    if(!lg_field(&model,editor.kind,editor.value) || !lg_digest(&model,before_digest)) {
        SecureZeroMemory(&editor,sizeof(editor)); SecureZeroMemory(before_digest,sizeof(before_digest)); return ACT_STATE_REJECTED;
    }
    __try {
        if(!ca_visible_widget(&request->menu,layout.context,layout.root,layout.edit[editor.kind])) result=ACT_OCCLUDED;
        else if(!ca_dialog_template(&dialog_template,editor.kind)) result=ACT_CALL_FAILED;
        else {
            HMODULE own=NULL;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              (LPCWSTR)(uintptr_t)&ca_editor_proc,&own);
            INT_PTR dialog=DialogBoxIndirectParamW(own,(DLGTEMPLATE *)dialog_template.data,request->window,ca_editor_proc,(LPARAM)&editor);
            if(dialog==-1) result=ACT_CALL_FAILED;
            else if(dialog==IDOK && editor.valid) {
                if(!ca_commit_ready(request,editor.committed) || !lg_surface(request,&again,&repeat) ||
                   memcmp(&layout,&again,sizeof(layout)) || memcmp(&model,&repeat,sizeof(model)) || lg_busy(&repeat) ||
                   !lg_digest(&repeat,after_digest) || memcmp(before_digest,after_digest,32) ||
                   !ca_visible_widget(&request->menu,again.context,again.root,again.edit[editor.kind]) ||
                   !ca_commit_ready(request,editor.committed)) result=ACT_EXPIRED;
                else {
                    int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,editor.value,-1,utf8,sizeof(utf8),NULL,NULL);
                    if(size<=0 || size>1024) result=ACT_CALL_FAILED;
                    else {
                        uintptr_t pointer=(uintptr_t)utf8; uint32_t length=(uint32_t)size-1,capacity=(uint32_t)size|0x80000000u;
                        memcpy(pdx,&pointer,8); memcpy(pdx+8,&length,4); memcpy(pdx+12,&capacity,4);
                        typedef void (*SetText)(uintptr_t,const void *);
                        ((SetText)(base+(editor.kind==LG_EMAIL?0x2B94F90u:0x2B94FC0u)))(model.address,pdx);
                        result=lg_field(&model,editor.kind,check) && !wcscmp(check,editor.value)?ACT_CA_EDITED:ACT_CALL_FAILED;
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
static BOOL request_login_action(HMODULE self,const Menu *menu,const LoginLayout *layout,const LoginModel *model,unsigned kind,DWORD key_tick) {
    ActivationRequest request={0}; BOOL sent=FALSE;
    /* Reset needs its own measured state-2 view before it can be exposed as
     * an action. Do not switch into an inaccessible intermediate screen. */
    if(kind>=LG_COUNT || kind==LG_ERROR || kind==LG_RESET) return FALSE;
    request.login_action=TRUE; request.menu=*menu; request.found=menu->found;
    request.login_window=layout->window; request.login_model=model->address; request.login_kind=kind; request.entry_id=56+kind;
    if(kind>=LG_RESET) {
        unsigned slot=kind==LG_CREATE?1:kind==LG_SUBMIT?2:3;
        request.menu_action=TRUE; request.tester.ok_button=layout->button[slot];
        if(kind==LG_SUBMIT && (!lg_submit_ready(model) || !lg_digest(model,request.login_digest))) goto done;
    }
    wcscpy(request.label,kind==LG_EMAIL?L"Adres e-mail":kind==LG_PASSWORD?L"Hasło":
           kind==LG_CREATE?L"Utwórz konto":kind==LG_SUBMIT?L"Zaloguj się":L"Anuluj");
    sent=post_activation(self,&request,key_tick);
done:
    SecureZeroMemory(request.login_digest,sizeof(request.login_digest)); return sent;
}
