/* All game mutations are dispatched on the measured HWND thread. Standard
 * editor Save is a separate explicit commit with a fresh time/focus check. */
static BOOL ca_surface(const ActivationRequest *request,CreateLayout *l,CreateModel *m) {
    uintptr_t context,root,special;
    return ca_snapshot(&request->menu,request->create_window,l,m) && m->address==request->create_model &&
        native_surface(&request->menu,l->window,l->button[4],l->inner,&context,&root,&special) &&
        credits_other_contexts(&request->menu,context);
}
static BOOL ca_commit_ready(const ActivationRequest *request,DWORD committed) {
    return GetCurrentThreadId()==request->thread && GetTickCount()-committed<500 &&
        activation_window_ready(request->window,request->thread) && !activation_modifiers() &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        InterlockedCompareExchange(&pause_generation,0,0)==request->generation;
}
static BOOL ca_digest(const CreateModel *model,unsigned char out[32]) {
    HCRYPTPROV provider=0; HCRYPTHASH hash=0; WCHAR field[256]={0}; DWORD length=32; BOOL ok=FALSE;
    if(!CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)) goto done;
    for(unsigned i=0;i<2;++i) {
        if(!ca_field(model,i,field) || !CryptHashData(hash,(BYTE *)field,(DWORD)((wcslen(field)+1)*2),0)) goto done;
        SecureZeroMemory(field,sizeof(field));
    }
    for(unsigned i=0;i<4;++i) {
        if(!ca_choice(model,i,model->selected[i],field) || !CryptHashData(hash,(BYTE *)field,(DWORD)((wcslen(field)+1)*2),0)) goto done;
    }
    if(!CryptHashData(hash,(BYTE *)model->selected,sizeof(model->selected),0) ||
       !CryptHashData(hash,&model->marketing,1,0)) goto done;
    ok=CryptGetHashParam(hash,HP_HASHVAL,out,&length,0) && length==32;
done:
    SecureZeroMemory(field,sizeof(field)); if(hash) CryptDestroyHash(hash); if(provider) CryptReleaseContext(provider,0); return ok;
}
/* Check the actual widget and its screen rectangle through the already
 * verified engine picker. A dropdown may return its attached child. */
static BOOL ca_visible_widget(const Menu *menu,uintptr_t context,uintptr_t root,uintptr_t control) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),at,parent;
    float size[2],rect[4]={0},screen[4],point[2],local[2];
    typedef void (*Rect)(uintptr_t,float *,const float *);
    typedef uintptr_t (*Pick)(uintptr_t,const float *,uintptr_t,unsigned,unsigned);
    Rect to_screen=(Rect)(base+0x30DC670u),to_local=(Rect)(base+0x30DC420u); Pick pick=(Pick)(base+0x30DE7A0u);
    if(!credits_parent_chain(control,context,root,TRUE) ||
       !read_exact(control+0x130,size,8) || !(size[0]>0 && size[0]<8192 && size[1]>0 && size[1]<8192) ||
       !menu_pick_tree(root,context)) return FALSE;
#ifndef EU5ACCESS_READONLY_RESEARCH
    rect[2]=size[0]; rect[3]=size[1]; to_screen(control,screen,rect);
    if(!(screen[0]>=0 && screen[0]<16384 && screen[1]>=0 && screen[1]<16384 &&
         screen[2]>0 && screen[2]<16384 && screen[3]>0 && screen[3]<16384)) return FALSE;
    point[0]=screen[0]+screen[2]*0.5f; point[1]=screen[1]+screen[3]*0.5f;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) {
        uintptr_t other,special;
        if(!read_exact(menu->found.tool_dialogs[i].parent+0xE0,&other,8) ||
           !read_exact(other+0xE0,&special,8) || !object_name_is(special,"_tooltip_root_") ||
           !menu_pick_tree(special,other)) return FALSE;
        to_local(special,local,point); if(pick(special,local,UINT64_MAX,0,0)) return FALSE;
    }
    to_local(root,local,point); at=pick(root,local,UINT64_MAX,0,0);
    for(unsigned i=0;i<8 && at;++i) {
        if(at==control) return TRUE;
        if(!read_exact(at+0xF0,&parent,8) || !parent || !linked_child(parent,at)) return FALSE;
        at=parent;
    }
#else
    (void)menu; (void)at; (void)parent; (void)rect; (void)screen; (void)point; (void)local;
    (void)to_screen; (void)to_local; (void)pick;
#endif
    return FALSE;
}
static BOOL ca_visible_control(const ActivationRequest *r,const CreateLayout *l) {
    unsigned kind=r->create_kind; if(kind>CA_MARKETING) return FALSE;
    uintptr_t control=kind<CA_YEAR?l->edit[kind]:kind<=CA_COUNTRY?l->dropdown[kind-CA_YEAR]:l->marketing;
    return ca_visible_widget(&r->menu,l->context,l->root,control);
}
static int ca_checked_call(const ActivationRequest *request,OkBinding *binding) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL); CreateLayout l,again; CreateModel m,repeat;
    if(!ca_surface(request,&l,&m) || !ca_commit_ready(request,request->sent)) return ACT_STATE_REJECTED;
    binding->model=m.address; binding->context=l.context; binding->base_root=l.root;
    if(m.creating || request->create_kind>CA_MARKETING) return ACT_DISABLED;
#ifndef EU5ACCESS_READONLY_RESEARCH
    CreateEditor editor={0}; CreateDialogTemplate t; int result=ACT_CA_CANCELLED;
    char utf8[1024]={0}; unsigned char pdx[16]={0},before_digest[32]={0},after_digest[32]={0}; WCHAR check[256]={0};
    editor.model=&m; editor.kind=request->create_kind;
    if((editor.kind<CA_YEAR && !ca_field(&m,editor.kind,editor.value)) || !ca_digest(&m,before_digest)) {
        SecureZeroMemory(&editor,sizeof(editor)); SecureZeroMemory(before_digest,sizeof(before_digest)); return ACT_STATE_REJECTED;
    }
    __try {
        if(!ca_visible_control(request,&l)) result=ACT_OCCLUDED;
        else if(editor.kind==CA_MARKETING) {
            typedef void (*Toggle)(uintptr_t);
            if(!ca_commit_ready(request,request->sent) || !ca_surface(request,&again,&repeat) || memcmp(&l,&again,sizeof(l)) ||
               memcmp(&m,&repeat,sizeof(m))) result=ACT_EXPIRED;
            else { ((Toggle)(base+0x2B93CD0u))(m.address);
                result=ca_model(&l,&repeat) && repeat.marketing==!m.marketing?ACT_CA_EDITED:ACT_CALL_FAILED; }
        } else if(!ca_dialog_template(&t,editor.kind)) result=ACT_CALL_FAILED;
        else {
            HMODULE own=NULL; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                               (LPCWSTR)(uintptr_t)&ca_editor_proc,&own);
            INT_PTR dialog=DialogBoxIndirectParamW(own,(DLGTEMPLATE *)t.data,request->window,ca_editor_proc,(LPARAM)&editor);
            if(dialog==-1) result=ACT_CALL_FAILED;
            else if(dialog==IDOK && editor.valid) {
                if(!ca_commit_ready(request,editor.committed) || !ca_surface(request,&again,&repeat) ||
                   memcmp(&l,&again,sizeof(l)) || memcmp(&m,&repeat,sizeof(m)) || !ca_digest(&repeat,after_digest) ||
                   memcmp(before_digest,after_digest,32) || !ca_visible_control(request,&again) ||
                   !ca_commit_ready(request,editor.committed)) result=ACT_EXPIRED;
                else if(editor.kind<CA_YEAR) {
                    int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,editor.value,-1,utf8,sizeof(utf8),NULL,NULL);
                    if(size<=0 || size>1024) result=ACT_CALL_FAILED;
                    else {
                        uintptr_t pointer=(uintptr_t)utf8; uint32_t length=(uint32_t)size-1,capacity=(uint32_t)size|0x80000000u;
                        memcpy(pdx,&pointer,8); memcpy(pdx+8,&length,4); memcpy(pdx+12,&capacity,4);
                        typedef void (*SetText)(uintptr_t,const void *);
                        ((SetText)(base+(editor.kind==CA_EMAIL?0x2B93D70u:0x2B93DA0u)))(m.address,pdx);
                        result=ca_field(&m,editor.kind,check) && !wcscmp(check,editor.value)?ACT_CA_EDITED:ACT_CALL_FAILED;
                    }
                } else {
                    const unsigned rva[4]={0x2B93D00u,0x2B93D10u,0x2B93D20u,0x2B93CF0u};
                    typedef void (*SetChoice)(uintptr_t,int);
                    ((SetChoice)(base+rva[editor.kind-CA_YEAR]))(m.address,editor.choice);
                    result=ca_model(&l,&repeat) && repeat.selected[editor.kind-CA_YEAR]==editor.choice?ACT_CA_EDITED:ACT_CALL_FAILED;
                }
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { InterlockedExchange(&activation_disabled,1); result=ACT_FAULT; }
    SecureZeroMemory(utf8,sizeof(utf8)); SecureZeroMemory(pdx,sizeof(pdx)); SecureZeroMemory(check,sizeof(check));
    SecureZeroMemory(before_digest,sizeof(before_digest)); SecureZeroMemory(after_digest,sizeof(after_digest));
    SecureZeroMemory(&editor,sizeof(editor)); SecureZeroMemory(&t,sizeof(t)); return result;
#else
    (void)base; (void)again; (void)repeat; return ACT_STATE_REJECTED;
#endif
}
static BOOL request_ca_action(HMODULE self,const Menu *menu,const CreateLayout *layout,const CreateModel *model,
                              unsigned kind,BOOL confirmed,const unsigned char digest[32],DWORD key_tick) {
    ActivationRequest r={0};
    if(kind>=CA_COUNT || kind==CA_LEGAL || kind==CA_ERROR) return FALSE;
    r.create_action=TRUE; r.menu=*menu; r.found=menu->found; r.create_window=layout->window; r.create_model=model->address;
    r.create_kind=kind; r.confirmed=confirmed; r.entry_id=32+kind;
    if(digest) memcpy(r.create_digest,digest,32);
    if(kind>=CA_AGREEMENT && kind!=CA_ERROR) {
        unsigned slot=kind==CA_AGREEMENT?0:kind==CA_PRIVACY?1:kind==CA_SUBMIT?2:kind==CA_LOGIN?3:4;
        r.menu_action=TRUE; r.tester.ok_button=layout->button[slot];
    }
    wcscpy(r.label,kind==CA_EMAIL?L"Adres e-mail":kind==CA_PASSWORD?L"Hasło":kind==CA_YEAR?L"Rok urodzenia":
        kind==CA_MONTH?L"Miesiąc urodzenia":kind==CA_DAY?L"Dzień urodzenia":kind==CA_COUNTRY?L"Państwo":
        kind==CA_MARKETING?L"Zgoda marketingowa":kind==CA_AGREEMENT?L"Umowa użytkownika":kind==CA_PRIVACY?L"Polityka prywatności":
        kind==CA_SUBMIT?L"Utwórz konto":kind==CA_LOGIN?L"Zaloguj się":L"Anuluj");
    return post_activation(self,&r,key_tick);
}
