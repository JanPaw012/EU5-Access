/* Exact LoginView and normal login branch measured in PID49444, in both
 * directions and from CreateAccount. Private PdxString payloads are read
 * only for speech/editor validation, never for diagnostics. */
enum { LG_EMAIL,LG_PASSWORD,LG_ERROR,LG_RESET,LG_CREATE,LG_SUBMIT,LG_CANCEL,LG_COUNT };
typedef struct LoginLayout {
    uintptr_t window,inner,context,root,title,switcher,normal,entry[2],edit[2],field_title[2],error;
    uintptr_t button[4],caption[4]; /* reset/create/submit/cancel */
} LoginLayout;
typedef struct LoginModel {
    uintptr_t address,records,backend; uint32_t type,state,phase,cached_phase;
} LoginModel;
static BOOL lg_backend(uintptr_t *out) {
    uintptr_t global,services,backend;
    if(!out || !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8382498u,&global,8) || !global ||
       !read_exact(global+0x198,&services,8) || !services || !read_exact(services+0x50,&backend,8) || !backend) return FALSE;
    *out=backend; return TRUE;
}
static BOOL lg_active_window(const Menu *menu,uintptr_t window,BOOL active) {
    uintptr_t ctx,root,layer,parent,pointer; uint32_t flags,inner_flags; uintptr_t children[256]; uint32_t count;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found) || !tool_dialogs_empty(&menu->found) ||
       !ach_vt(window,WINDOW_VTABLE_RVA) || !object_name_is(window,"login_window") ||
       !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=(active?0x6000u:0x6018u) ||
       !read_exact(window+0xE0,&ctx,8) || !ctx || !read_exact(ctx+0xD8,&root,8) ||
       !read_exact(window+0xF0,&layer,8) || !ach_vt(layer,WIDGET_VTABLE_RVA) || !object_name_is(layer,"windows_layer") ||
       !read_exact(layer+0xF0,&parent,8) || parent!=root || !object_name_is(root,"_root_") ||
       !linked_child(root,layer) || !linked_child(layer,window) ||
       !gui_tree_children(window,children,&count) || count!=1 || !ach_vt(children[0],WINDOW_VTABLE_RVA) ||
       !object_name_is(children[0],"login_window_inner") || !read_exact(children[0]+0xD8,&inner_flags,4) ||
       (inner_flags&0xFFFFFu)!=(active?0x24000u:0x24008u) || !read_exact(ctx+0x110,&pointer,8) ||
       (active ? (pointer && pointer!=window) : pointer==window)) return FALSE;
    unsigned roots=0;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) if(menu->found.tool_dialogs[i].parent==root) ++roots;
    return roots==1 && (!active || credits_parent_chain(window,ctx,root,TRUE));
}
/* Login is not always the context's active-window pointer. Enumerate only
 * direct windows_layer children of the already verified root snapshot. */
static uintptr_t lg_find_window(const Menu *menu) {
    uintptr_t found=0;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found)) return 0;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t layers[256]; uint32_t count;
        if(!gui_tree_children(menu->found.tool_dialogs[r].parent,layers,&count)) return 0;
        for(unsigned i=0;i<count;++i) if(object_name_is(layers[i],"windows_layer")) {
            uintptr_t windows[256]; uint32_t n;
            if(!gui_tree_children(layers[i],windows,&n)) return 0;
            for(unsigned j=0;j<n;++j) if(object_name_is(windows[j],"login_window")) {
                uint32_t flags;
                if(!read_exact(windows[j]+0xD8,&flags,4)) return 0;
                if(!(flags&(8u|16u))) { if(found) return 0; found=windows[j]; }
            }
        }
    }
    return found;
}
static BOOL lg_model_at(const LoginLayout *layout,uint32_t registered,LoginModel *out) {
    uintptr_t data,array,again,base=(uintptr_t)GetModuleHandleW(NULL); int32_t count,repeat; LoginModel m={0};
    if(registered!=1461 || !read_exact(layout->window+0xE8,&data,8) || !data ||
       !ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t at,vt,owner; uint32_t type; unsigned char tag;
        if(!read_exact(array+64u*i,&at,8) || !read_exact(at,&vt,8)) return FALSE;
        if(vt!=base+0x650ED38u) continue;
        if(m.address || !read_exact(array+64u*i+0x30,&tag,1) || tag!=1 ||
           !read_exact(array+64u*i+0x38,&type,4) || type!=registered || !ach_vt(at+0x10,0x650DDE0u) ||
           !read_exact(at+0x28,&owner,8) || owner!=layout->window || !ach_pdx_equals(at+0x40,"login_window")) return FALSE;
        m.address=at; m.records=array; m.type=type;
    }
    uintptr_t backend,repeated_backend; uint32_t state,phase,cached_phase;
    if(!m.address || !read_exact(m.address+0x98,&m.backend,8) || !lg_backend(&backend) || m.backend!=backend ||
       !read_exact(m.address+0xA8,&m.state,4) || m.state>4 ||
       !read_exact(m.address+0xAC,&m.cached_phase,4) || !read_exact(m.backend+0xF28,&m.phase,4) ||
       !read_exact(layout->window+0xE8,&again,8) || again!=data ||
       !ach_vector(data+0x90,32,64,&again,&repeat) || again!=array || repeat!=count ||
       !read_exact(m.address+0x98,&repeated_backend,8) || repeated_backend!=backend || !lg_backend(&repeated_backend) || repeated_backend!=backend ||
       !read_exact(m.address+0xA8,&state,4) || state!=m.state ||
       !read_exact(m.address+0xAC,&cached_phase,4) || cached_phase!=m.cached_phase ||
       !read_exact(m.backend+0xF28,&phase,4) || phase!=m.phase) return FALSE;
    *out=m; return TRUE;
}
static BOOL lg_model(const LoginLayout *layout,LoginModel *out) {
    uint32_t type;
    return read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8443E84u,&type,4) && lg_model_at(layout,type,out);
}
/* Match the verified StatusIsLoggedIn source without invoking SDK commands.
 * A failed or changing read is unknown, never an authentication result. */
static BOOL lg_backend_phase(const LoginModel *model,int *out) {
    uintptr_t backend,again; int phase,repeat;
    if(!model || !out || !lg_backend(&backend) || backend!=model->backend ||
       !read_exact(model->address+0x98,&again,8) || again!=backend ||
       !read_exact(backend+0xF28,&phase,4) || !read_exact(backend+0xF28,&repeat,4) || phase!=repeat ||
       !lg_backend(&again) || again!=backend || !read_exact(model->address+0x98,&again,8) || again!=backend) return FALSE;
    *out=phase; return TRUE;
}
/* Both observed phases are kept: a stale cached phase must never enable a
 * duplicate request while the SDK is already processing the preceding one. */
static BOOL lg_busy(const LoginModel *model) {
    int phase;
    return !lg_backend_phase(model,&phase) || phase==2 || model->cached_phase==2;
}
static BOOL lg_layout(const Menu *menu,uintptr_t window,LoginLayout *out) {
    LoginLayout l={0}; uintptr_t content,at,row,normal_wrap; WCHAR text[4096];
    if(!lg_active_window(menu,window,TRUE) || !read_exact(window+0xE0,&l.context,8) || !read_exact(l.context+0xD8,&l.root,8)) return FALSE;
    l.window=window; l.inner=ach_child(window,0,1,WINDOW_VTABLE_RVA);
    content=ach_child(l.inner,0,3,0x630FE00u);
    at=ach_child(content,0,2,0x6315CE8u); at=ach_child(at,0,1,0x630FE00u);
    at=ach_child(at,0,1,0x6315CE8u); at=ach_child(at,0,1,0x630F7E0u); l.title=ach_child(at,0,1,TEXT_VTABLE_RVA);
    at=ach_child(content,1,2,0x630F7E0u); l.switcher=ach_child(at,0,1,0x656D6E8u);
    if(!l.switcher || !object_name_is(l.switcher,"sdk_login_layout")) return FALSE;
    normal_wrap=ach_child(l.switcher,0,5,0x6315CE8u);
    if(!normal_wrap) return FALSE;
    for(unsigned i=1;i<5;++i) {
        uintptr_t other=ach_child(l.switcher,i,5,0x6315CE8u); uint32_t flags;
        if(!other || !read_exact(other+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4038u) return FALSE;
    }
    at=ach_child(normal_wrap,0,1,0x630F7E0u); at=ach_child(at,0,2,0x6315CE8u);
    l.normal=ach_child(at,0,1,0x630FE00u);
    if(!l.normal || !credits_parent_chain(l.normal,l.context,l.root,TRUE)) return FALSE;
    l.entry[0]=ach_child(l.normal,0,5,0x630F7E0u); l.entry[1]=ach_child(l.normal,1,5,0x630F7E0u);
    l.error=ach_child(l.normal,3,5,TEXT_VTABLE_RVA);
    for(unsigned i=0;i<2;++i) {
        if(!object_name_is(l.entry[i],i?"login_entry_password":"login_entry_email")) return FALSE;
        l.edit[i]=ca_descendant(l.entry[i],"sdk_editbox",0x656DE80u);
        at=ach_child(l.entry[i],0,2,0x6315CE8u); at=ach_child(at,0,1,0x630F7E0u);
        l.field_title[i]=ach_child(at,1,2,TEXT_VTABLE_RVA);
        if(!l.edit[i] || !ca_widget_text(l.field_title[i],text,4096,FALSE) || wcscmp(text,i?L"Hasło":L"Adres e-mail")) return FALSE;
    }
    row=ach_child(l.normal,2,5,0x630F7E0u); l.button[0]=ach_child(row,1,2,BUTTON_VTABLE_RVA);
    l.button[1]=ach_child(l.inner,2,3,BUTTON_VTABLE_RVA);
    row=ach_child(l.normal,4,5,0x630F7E0u);
    l.button[2]=ach_child(row,2,3,BUTTON_VTABLE_RVA); l.button[3]=ach_child(row,0,3,BUTTON_VTABLE_RVA);
    l.caption[0]=ach_child(l.button[0],0,1,TEXT_VTABLE_RVA); l.caption[1]=ach_child(l.button[1],0,1,TEXT_VTABLE_RVA);
    l.caption[2]=ach_child(l.button[2],1,2,TEXT_VTABLE_RVA); l.caption[3]=ach_child(l.button[3],0,1,TEXT_VTABLE_RVA);
    const WCHAR *captions[4]={L"Resetuj hasło",L"Utwórz",L"Zaloguj się",L"Anuluj"};
    if(!l.title || !l.error || !ca_widget_text(l.title,text,4096,FALSE) || wcscmp(text,L"Zaloguj się do konta Paradox")) return FALSE;
    for(unsigned i=0;i<4;++i) if(!l.button[i] || !l.caption[i] || !ca_callback(l.button[i],i==1?2:1) ||
       !ca_widget_text(l.caption[i],text,4096,FALSE) || wcscmp(text,captions[i])) return FALSE;
    if(!lg_active_window(menu,window,TRUE)) return FALSE;
    *out=l; return TRUE;
}
static BOOL lg_snapshot(const Menu *menu,uintptr_t window,LoginLayout *layout,LoginModel *model) {
    LoginModel repeat; WCHAR gui[4096]={0},value[4096]={0}; BOOL ok=FALSE;
    if(lg_layout(menu,window,layout) && lg_model(layout,model) && model->state==0 &&
       ca_widget_text(layout->error,gui,4096,TRUE) && ca_text(model->address+0x58,value,4096,TRUE) && !wcscmp(gui,value) &&
       lg_model(layout,&repeat) && !memcmp(model,&repeat,sizeof(*model))) ok=TRUE;
    SecureZeroMemory(gui,sizeof(gui)); SecureZeroMemory(value,sizeof(value)); return ok;
}
static BOOL lg_field(const LoginModel *model,unsigned kind,WCHAR out[256]) {
    return kind<2 && ca_text(model->address+(kind==LG_PASSWORD?0x78:0x68),out,256,TRUE);
}
static BOOL lg_submit_ready(const LoginModel *model) {
    WCHAR email[256]={0},password[256]={0}; int phase=-1;
    BOOL ok=model->state==0 && !lg_busy(model) && lg_backend_phase(model,&phase) &&
        (phase==0 || phase==3 || phase==5) && lg_field(model,LG_EMAIL,email) && *email &&
        lg_field(model,LG_PASSWORD,password) && *password;
    SecureZeroMemory(email,sizeof(email)); SecureZeroMemory(password,sizeof(password)); return ok;
}
static BOOL lg_format(const LoginLayout *layout,const LoginModel *model,unsigned kind,WCHAR out[MAX_TESTER_SPEECH]) {
    WCHAR value[4096]={0}; uint32_t flags; BOOL ok=TRUE;
    if(kind>=LG_COUNT) return FALSE;
    if(kind==LG_EMAIL) {
        ok=lg_field(model,LG_EMAIL,value); if(ok) swprintf(out,MAX_TESTER_SPEECH,L"Adres e-mail. Pole edycyjne, wymagane. %ls. Enter edytuje.",*value?value:L"Puste");
    } else if(kind==LG_PASSWORD) {
        ok=lg_field(model,LG_PASSWORD,value); if(ok) swprintf(out,MAX_TESTER_SPEECH,L"Hasło. Chronione pole edycyjne, wymagane. %ls. Enter edytuje.",*value?L"Wypełnione":L"Puste");
    } else if(kind==LG_ERROR) {
        ok=ca_text(model->address+0x58,value,4096,TRUE);
        if(ok) swprintf(out,MAX_TESTER_SPEECH,L"Stan logowania. %ls",*value?value:lg_busy(model)?L"Logowanie w toku.":L"Brak komunikatu błędu.");
    } else if(kind==LG_SUBMIT) {
        ok=read_exact(layout->button[2]+0xD8,&flags,4);
        if(ok) swprintf(out,MAX_TESTER_SPEECH,L"Zaloguj się. Przycisk, %ls. Enter wysyła dane logowania.",((flags&2u) || !lg_submit_ready(model))?L"nieaktywny":L"aktywny");
    } else wcscpy(out,kind==LG_RESET?L"Resetuj hasło. Przycisk. Obsługa kolejnego widoku nie jest jeszcze dostępna.":
         kind==LG_CREATE?L"Utwórz konto. Przycisk, otwiera formularz tworzenia konta.":L"Anuluj. Przycisk.");
    SecureZeroMemory(value,sizeof(value)); return ok;
}
