/* Optional account area of the confirmed main-menu panel. The original
 * Polish signed-out layout and independently measured signed-in layout are
 * distinct states. No SDK commands or private diagnostic output occur here. */
#define MENU_ACCOUNT_LABEL_COUNT 3u
enum { MENU_ACCOUNT_NONE, MENU_ACCOUNT_SIGNED_OUT, MENU_ACCOUNT_SIGNED_IN };

typedef struct MenuAccount {
    uintptr_t panel, widget, status, create_button, create_text;
    uintptr_t login_button, login_text;
    uintptr_t profile_button,profile_text,logout_button,logout_text;
    uintptr_t controller,controller_records,backend;
    unsigned state;
} MenuAccount;

/* A caller may require the same service it observed before an action. Read
 * only the verified SDK phase; do not infer logout from a GUI label alone. */
static BOOL menu_account_backend_phase(uintptr_t expected_backend,int *out) {
    uintptr_t module=(uintptr_t)GetModuleHandleW(NULL),global,services,backend,again; int phase,repeat;
    if(!out || !read_exact(module+0x8382498u,&global,8) || !global || !read_exact(global+0x198,&services,8) || !services ||
       !read_exact(services+0x50,&backend,8) || !backend || (expected_backend && backend!=expected_backend) ||
       !read_exact(backend+0xF28,&phase,4) || !read_exact(backend+0xF28,&repeat,4) || phase!=repeat ||
       !read_exact(module+0x8382498u,&again,8) || again!=global || !read_exact(global+0x198,&again,8) || again!=services ||
       !read_exact(services+0x50,&again,8) || again!=backend) return FALSE;
    *out=phase; return TRUE;
}

/* StatusWidget is an owner/controller whose first qword is the backend,
 * not a vtable. Validate its typed GUI record and independently known SDK
 * service; never interpret a login_status fallback as a profile name. */
static BOOL menu_account_signed_in_model(uintptr_t widget,uintptr_t *controller,uintptr_t *records,uintptr_t *backend) {
    uintptr_t module=(uintptr_t)GetModuleHandleW(NULL),data,array,owner=0,owner_record=0,service,global,services,again;
    int32_t capacity,count,repeat; uint32_t registered,repeated_type; unsigned char repeated_tag; int phase,repeated_phase;
    if(!controller || !records || !backend || !read_exact(module+0x8443E70u,&registered,4) || registered!=1462 ||
       !read_exact(widget+0xE8,&data,8) || !data || !read_exact(data+0x90,&array,8) ||
       !read_exact(data+0x98,&capacity,4) || !read_exact(data+0x9C,&count,4) || count<1 || count>32 ||
       capacity<count || capacity>4096 || !array || array>UINTPTR_MAX-(uintptr_t)count*64u ||
       !read_exact(module+0x8382498u,&global,8) || !global || !read_exact(global+0x198,&services,8) || !services ||
       !read_exact(services+0x50,&service,8) || !service || !read_exact(service+0xF28,&phase,4) || phase!=4) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t at,linked_widget,linked_backend; uint32_t type; unsigned char tag;
        if(!read_exact(array+64u*i+0x38,&type,4)) return FALSE;
        if(type!=registered) continue;
        if(owner || !read_exact(array+64u*i+0x30,&tag,1) || tag!=1 || !read_exact(array+64u*i,&at,8) ||
           !read_exact(at,&linked_backend,8) || linked_backend!=service ||
           !read_exact(at+0x10,&linked_widget,8) || linked_widget!=widget) return FALSE;
        owner=at; owner_record=array+64u*i;
    }
    if(!owner || !read_exact(widget+0xE8,&again,8) || again!=data || !read_exact(data+0x90,&again,8) || again!=array ||
       !read_exact(data+0x98,&repeat,4) || repeat!=capacity || !read_exact(data+0x9C,&repeat,4) || repeat!=count ||
       !read_exact(owner_record,&again,8) || again!=owner || !read_exact(owner_record+0x30,&repeated_tag,1) || repeated_tag!=1 ||
       !read_exact(owner_record+0x38,&repeated_type,4) || repeated_type!=registered ||
       !read_exact(module+0x8443E70u,&repeated_type,4) || repeated_type!=registered ||
       !read_exact(owner,&again,8) || again!=service || !read_exact(owner+0x10,&again,8) || again!=widget ||
       !read_exact(module+0x8382498u,&again,8) || again!=global || !read_exact(global+0x198,&again,8) || again!=services ||
       !read_exact(services+0x50,&again,8) || again!=service || !read_exact(service+0xF28,&repeated_phase,4) || repeated_phase!=phase) return FALSE;
    *controller=owner; *records=array; *backend=service; return TRUE;
}
static BOOL menu_account_status_text(uintptr_t address,WCHAR out[64]) {
    WCHAR first[MAX_TESTER_TEXT]={0},second[MAX_TESTER_TEXT]={0}; BOOL ok=FALSE;
    if(read_text_field(address,first) && read_text_field(address,second) && !wcscmp(first,second)) {
        size_t length=wcslen(first); BOOL content=FALSE,valid=length>0 && length<64;
        for(size_t i=0;i<length && valid;++i) {
            if(first[i]<L' ' || first[i]==0x7F) valid=FALSE;
            if(first[i]!=L' ') content=TRUE;
        }
        if(valid && content) { wcscpy(out,first); ok=TRUE; }
    }
    SecureZeroMemory(first,sizeof(first)); SecureZeroMemory(second,sizeof(second)); return ok;
}

static BOOL menu_account_child(uintptr_t parent, unsigned one_based,
                               uintptr_t *out) {
    uintptr_t children[256], actual_parent;
    uint32_t count;
    if (!out || !one_based || !child_list(parent, children, &count) ||
        count < one_based || !children[one_based - 1] ||
        !read_exact(children[one_based - 1] + 0xF0u,
                    &actual_parent, sizeof(actual_parent)) ||
        actual_parent != parent ||
        !linked_child(parent, children[one_based - 1])) return FALSE;
    *out = children[one_based - 1];
    return TRUE;
}

/* Resolve the already measured structural account widget independently of
 * its public signed-out labels. Consumers still validate their own typed
 * model/owner links; this does not establish account state or visibility. */
static BOOL menu_account_widget_resolve(uintptr_t panel, uintptr_t *out) {
    static const unsigned account_path[] = {4, 4, 3, 2};
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t address = panel;
    Candidate panel_record, widget;
    unsigned i;
    if (!out ||
        !read_candidate(panel, module + UBER_WIDGET_VTABLE_RVA, &panel_record) ||
        !object_name_is(panel, "mainmenu_panel") ||
        !object_name_is(panel_record.parent, "_layer_") ||
        !linked_child(panel_record.parent, panel)) return FALSE;
    for (i = 0; i < sizeof(account_path) / sizeof(account_path[0]); ++i)
        if (!menu_account_child(address, account_path[i], &address)) return FALSE;
    if (!read_candidate(address, module + UBER_WIDGET_VTABLE_RVA, &widget) ||
        !object_name_is(address, "account_test")) return FALSE;
    *out = widget.address;
    return TRUE;
}

static BOOL menu_account_resolve_inner(uintptr_t panel, MenuAccount *out,
                                       WCHAR labels[MENU_ACCOUNT_LABEL_COUNT][64]) {
    uintptr_t module = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t address, body, status_row, buttons_row;
    Candidate status, create_button, login_button, create_text, login_text;
    MenuAccount candidate;
    if (!out || !labels || !menu_account_widget_resolve(panel, &address) ||
        !menu_account_child(address, 4, &body) ||
        !menu_account_child(body, 2, &status_row) ||
        !menu_account_child(body, 3, &buttons_row)) return FALSE;
    ZeroMemory(&candidate, sizeof(candidate));
    candidate.panel = panel;
    candidate.widget = address;
    if (!menu_account_child(status_row, 2, &candidate.status) ||
        !read_candidate(candidate.status, module + TEXT_VTABLE_RVA, &status) ||
        !object_name_is(candidate.status, "login_status") ||
        !menu_account_status_text(candidate.status, labels[0])) return FALSE;
    if (!menu_account_child(buttons_row, 1, &candidate.create_button) ||
        !menu_account_child(buttons_row, 2, &candidate.login_button) ||
        !read_candidate(candidate.create_button, module + BUTTON_VTABLE_RVA,
                        &create_button) ||
        !read_candidate(candidate.login_button, module + BUTTON_VTABLE_RVA,
                        &login_button) ||
        create_button.parent != buttons_row || login_button.parent != buttons_row ||
        !directly_before(buttons_row, candidate.create_button,
                         candidate.login_button) ||
        !menu_account_child(candidate.create_button, 1,
                            &candidate.create_text) ||
        !menu_account_child(candidate.login_button, 1,
                            &candidate.login_text) ||
        !read_candidate(candidate.create_text, module + TEXT_VTABLE_RVA,
                        &create_text) ||
        !read_candidate(candidate.login_text, module + TEXT_VTABLE_RVA,
                        &login_text) ||
        owning_button(candidate.create_text, module + BUTTON_VTABLE_RVA) !=
            candidate.create_button ||
        owning_button(candidate.login_text, module + BUTTON_VTABLE_RVA) !=
            candidate.login_button) return FALSE;
    if(!wcscmp(labels[0],L"Nie zalogowano się")) {
        if(!menu_info_stable_text(candidate.create_text,labels[1]) ||
           !menu_info_stable_text(candidate.login_text,labels[2]) ||
           wcscmp(labels[1],L"Stwórz konto") || wcscmp(labels[2],L"Zaloguj się")) return FALSE;
        candidate.state=MENU_ACCOUNT_SIGNED_OUT;
    }
    else {
        Candidate widget,profile_button,logout_button,profile_text,logout_text;
        uintptr_t children[256]; uint32_t count;
        /* Hidden Create/Login captions are cleared in PID50580. Validate
         * their structure and flags, without reading unused text payloads.
         * Only the two actual signed-in buttons supply output captions. */
        /* PID12056 and the visible, reverse-confirmed menu in PID50580:
         * hidden signed-out buttons/captions differ as complete pairs.
         * Do not accept a partially updated or unknown combination. */
        BOOL hidden_original=(create_button.state&0xFFFFFu)==0x1Eu && (login_button.state&0xFFFFFu)==0x1Eu &&
            (create_text.state&0xFFFFFu)==0x402Au && (login_text.state&0xFFFFFu)==0x402Au;
        BOOL hidden_current=(create_button.state&0xFFFFFu)==0x18u && (login_button.state&0xFFFFFu)==0x18u &&
            (create_text.state&0xFFFFFu)==0x4028u && (login_text.state&0xFFFFFu)==0x4028u;
        if(!read_candidate(address,module+UBER_WIDGET_VTABLE_RVA,&widget) || (widget.state&0xFFFFFu)!=0x4020u ||
           (status.state&0xFFFFFu)!=0x4000u || (!hidden_original && !hidden_current) ||
           !child_list(buttons_row,children,&count) || count!=4 ||
           !menu_account_child(buttons_row,3,&candidate.profile_button) || !menu_account_child(buttons_row,4,&candidate.logout_button) ||
           !read_candidate(candidate.profile_button,module+BUTTON_VTABLE_RVA,&profile_button) ||
           !read_candidate(candidate.logout_button,module+BUTTON_VTABLE_RVA,&logout_button) ||
           profile_button.parent!=buttons_row || logout_button.parent!=buttons_row ||
           (profile_button.state&0xFFFFFu) || (logout_button.state&0xFFFFFu) ||
           !directly_before(buttons_row,candidate.login_button,candidate.profile_button) ||
           !directly_before(buttons_row,candidate.profile_button,candidate.logout_button) ||
           !menu_account_child(candidate.profile_button,1,&candidate.profile_text) ||
           !menu_account_child(candidate.logout_button,1,&candidate.logout_text) ||
           !read_candidate(candidate.profile_text,module+TEXT_VTABLE_RVA,&profile_text) ||
           !read_candidate(candidate.logout_text,module+TEXT_VTABLE_RVA,&logout_text) ||
           (profile_text.state&0xFFFFFu)!=0x4020u || (logout_text.state&0xFFFFFu)!=0x4020u ||
           owning_button(candidate.profile_text,module+BUTTON_VTABLE_RVA)!=candidate.profile_button ||
           owning_button(candidate.logout_text,module+BUTTON_VTABLE_RVA)!=candidate.logout_button ||
           !menu_info_stable_text(candidate.profile_text,labels[1]) || !menu_info_stable_text(candidate.logout_text,labels[2]) ||
           wcscmp(labels[1],L"Profil społeczny") || wcscmp(labels[2],L"Wyloguj się") ||
           !menu_account_signed_in_model(address,&candidate.controller,&candidate.controller_records,&candidate.backend)) return FALSE;
        candidate.state=MENU_ACCOUNT_SIGNED_IN;
    }
    *out = candidate;
    return TRUE;
}

static BOOL menu_account_resolve(uintptr_t panel,MenuAccount *out,WCHAR labels[MENU_ACCOUNT_LABEL_COUNT][64]) {
    MenuAccount candidate={0}; WCHAR current[MENU_ACCOUNT_LABEL_COUNT][64]={{0}}; BOOL ok;
    if(!out || !labels) return FALSE;
    ok=menu_account_resolve_inner(panel,&candidate,current);
    if(ok) { *out=candidate; memcpy(labels,current,sizeof(current)); }
    else { ZeroMemory(out,sizeof(*out)); SecureZeroMemory(labels,sizeof(current)); }
    SecureZeroMemory(current,sizeof(current)); return ok;
}

static BOOL menu_account_discover(uintptr_t panel, MenuAccount *out) {
    WCHAR labels[MENU_ACCOUNT_LABEL_COUNT][64]; BOOL ok=menu_account_resolve(panel,out,labels);
    SecureZeroMemory(labels,sizeof(labels)); return ok;
}

static BOOL menu_account_read(const MenuAccount *saved,
                              WCHAR labels[MENU_ACCOUNT_LABEL_COUNT][64]) {
    MenuAccount current; BOOL ok=labels && saved && saved->panel &&
        menu_account_resolve(saved->panel,&current,labels) && !memcmp(&current,saved,sizeof(current));
    if(!ok && labels) SecureZeroMemory(labels,MENU_ACCOUNT_LABEL_COUNT*64*sizeof(WCHAR));
    return ok;
}
