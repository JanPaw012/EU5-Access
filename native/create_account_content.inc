/* Exact supported CreateAccount view. Text data is for speech/editor only;
 * never send field contents to diagnostics. Window state measured in both
 * directions in PID22836; typed context/ABI from targeted Ghidra. */
enum { CA_EMAIL,CA_PASSWORD,CA_YEAR,CA_MONTH,CA_DAY,CA_COUNTRY,CA_MARKETING,
       CA_LEGAL,CA_AGREEMENT,CA_PRIVACY,CA_ERROR,CA_SUBMIT,CA_LOGIN,CA_CANCEL,CA_COUNT };
typedef struct CreateLayout {
    uintptr_t window,inner,context,root,title,entry[2],edit[2],field_title[2];
    uintptr_t dropdown[4],choice_text[4],marketing,marketing_text,legal,error;
    uintptr_t button[5],caption[5]; /* agreement/privacy/submit/login/cancel */
} CreateLayout;
typedef struct CreateModel {
    uintptr_t address,records; uint32_t type;
    uintptr_t choices[4]; int32_t count[4],selected[4]; /* year/month/day/country */
    unsigned char marketing,creating;
} CreateModel;
static BOOL ca_text(uintptr_t at,WCHAR *out,unsigned capacity,BOOL empty) {
    char bytes[8193],repeat[8193]; unsigned length; BOOL ok=FALSE;
    if(!out || capacity<2) return FALSE;
    out[0]=0;
    if(pdx_read_utf8(at,bytes,repeat,8192,&length) && (empty || length) &&
       MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,out,(int)capacity)>0) ok=TRUE;
    SecureZeroMemory(bytes,sizeof(bytes)); SecureZeroMemory(repeat,sizeof(repeat)); return ok;
}
static BOOL ca_widget_text(uintptr_t at,WCHAR *out,unsigned capacity,BOOL empty) {
    return ach_vt(at,TEXT_VTABLE_RVA) && ca_text(at+0x3C8,out,capacity,empty);
}
static BOOL ca_active_window(const Menu *menu,uintptr_t window,BOOL active) {
    uintptr_t ctx,root,layer,parent,pointer; uint32_t flags,inner_flags; uintptr_t children[256]; uint32_t count;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found) || !tool_dialogs_empty(&menu->found) ||
       !ach_vt(window,WINDOW_VTABLE_RVA) || !object_name_is(window,"create_container") ||
       !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=(active?0x6000u:0x6018u) ||
       !read_exact(window+0xE0,&ctx,8) || !ctx || !read_exact(ctx+0xD8,&root,8) ||
       !read_exact(window+0xF0,&layer,8) || !ach_vt(layer,WIDGET_VTABLE_RVA) || !object_name_is(layer,"windows_layer") ||
       !read_exact(layer+0xF0,&parent,8) || parent!=root || !object_name_is(root,"_root_") ||
       !linked_child(root,layer) || !linked_child(layer,window) ||
       !gui_tree_children(window,children,&count) || count!=1 || !ach_vt(children[0],WINDOW_VTABLE_RVA) ||
       !object_name_is(children[0],"create_container_inner") || !read_exact(children[0]+0xD8,&inner_flags,4) ||
       (inner_flags&0xFFFFFu)!=(active?0x24000u:0x24008u) || !read_exact(ctx+0x110,&pointer,8) ||
       (active ? pointer!=window : pointer==window)) return FALSE;
    unsigned roots=0;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) if(menu->found.tool_dialogs[i].parent==root) ++roots;
    return roots==1 && (!active || credits_parent_chain(window,ctx,root,TRUE));
}
static uintptr_t ca_find_window(const Menu *menu) {
    uintptr_t match=0;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found)) return 0;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) {
        uintptr_t ctx,at;
        if(!read_exact(menu->found.tool_dialogs[i].parent+0xE0,&ctx,8) || !read_exact(ctx+0x110,&at,8)) return 0;
        if(at && object_name_is(at,"create_container")) { if(match) return 0; match=at; }
    }
    return match;
}
static BOOL ca_model_at(const CreateLayout *layout,uint32_t registered,CreateModel *out) {
    uintptr_t data,array,again,base=(uintptr_t)GetModuleHandleW(NULL); int32_t count,record_count; uintptr_t record_array;
    CreateModel m={0};
    if(!read_exact(layout->window+0xE8,&data,8) || !data || !ach_vector(data+0x90,32,64,&array,&count) ||
       registered!=1460) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t at,vt,owner; unsigned char tag; uint32_t type;
        if(!read_exact(array+64u*i,&at,8) || !read_exact(at,&vt,8)) return FALSE;
        if(vt!=base+0x650B6E0u) continue;
        if(m.address || !read_exact(array+64u*i+0x30,&tag,1) || tag!=1 ||
           !read_exact(array+64u*i+0x38,&type,4) || type!=registered || !ach_vt(at+0x10,0x650E7C0u) ||
           !read_exact(at+0x28,&owner,8) || owner!=layout->window || !ach_pdx_equals(at+0x40,"create_container")) return FALSE;
        m.address=at; m.records=array; m.type=type;
    }
    if(!m.address || !ach_vector(m.address+0x78,150,4,&m.choices[0],&m.count[0]) || m.count[0]!=150 ||
       !ach_vector(m.address+0x90,12,4,&m.choices[1],&m.count[1]) || m.count[1]!=12 ||
       !ach_vector(m.address+0xA8,31,4,&m.choices[2],&m.count[2]) || !m.count[2] ||
       !ach_vector(m.address+0x60,256,24,&m.choices[3],&m.count[3]) || m.count[3]<2 ||
       !read_exact(m.address+0xF4,&m.selected[0],4) || !read_exact(m.address+0xF0,&m.selected[1],4) ||
       !read_exact(m.address+0xEC,&m.selected[2],4) || !read_exact(m.address+0xE8,&m.selected[3],4) ||
       !read_exact(m.address+0xF8,&m.marketing,1) || m.marketing>1 ||
       !read_exact(m.address+0xF9,&m.creating,1) || m.creating>1 ||
       !read_exact(layout->window+0xE8,&again,8) || again!=data ||
       !ach_vector(data+0x90,32,64,&record_array,&record_count) || record_array!=array || record_count!=count) return FALSE;
    for(unsigned i=0;i<4;++i) if(m.selected[i]<0 || m.selected[i]>=m.count[i]) return FALSE;
    *out=m; return TRUE;
}
static BOOL ca_model(const CreateLayout *layout,CreateModel *out) {
    uint32_t registered;
    return read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8443BDCu,&registered,4) && ca_model_at(layout,registered,out);
}
static BOOL ca_choice(const CreateModel *model,unsigned kind,int index,WCHAR out[256]) {
    if(kind>=4 || index<0 || index>=model->count[kind]) return FALSE;
    if(kind==3) return ca_text(model->choices[kind]+24u*index+8,out,256,FALSE);
    uint32_t value;
    if(!read_exact(model->choices[kind]+4u*index,&value,4) ||
       (kind==0 && (value<1800 || value>2200)) || (kind==1 && (value<1 || value>12)) ||
       (kind==2 && (value<1 || value>31))) return FALSE;
    return swprintf(out,256,L"%u",value)>0;
}
static BOOL ca_named_add(uintptr_t at,const char *name,unsigned vt,uintptr_t *out) {
    if(!object_name_is(at,name)) return TRUE;
    if(*out || !ach_vt(at,vt)) return FALSE; *out=at; return TRUE;
}
static uintptr_t ca_descendant(uintptr_t at,const char *name,unsigned vt) {
    GuiTreeNode q[32]={{at,0,0}}; unsigned head=0,tail=1; uintptr_t result=0;
    while(head<tail) {
        GuiTreeNode n=q[head++]; uintptr_t children[256]; uint32_t count;
        if(object_name_is(n.address,name)) { if(result || !ach_vt(n.address,vt)) return 0; result=n.address; }
        if(!gui_tree_children(n.address,children,&count) || tail+count>32 || (count && n.depth>=8)) return 0;
        for(unsigned i=0;i<count;++i) q[tail++]=(GuiTreeNode){children[i],n.address,n.depth+1};
    }
    return result;
}
static BOOL ca_callback(uintptr_t button,int expected) {
    uintptr_t array,base=(uintptr_t)GetModuleHandleW(NULL); int32_t count,custom;
    if(!read_exact(button+0x3DC,&custom,4) || custom || !ach_vector(button+0x310,2,72,&array,&count) || count!=expected) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t callback,owner,function;
        if(!read_exact(array+72u*i+64u,&callback,8) || !ach_vt(callback,0x657D1B0u) ||
           !read_exact(callback+8,&owner,8) || owner!=button ||
           !read_exact(base+0x657D1B0u+0x10,&function,8) || function!=base+0x329F550u) return FALSE;
    }
    return TRUE;
}
static BOOL ca_layout(const Menu *menu,uintptr_t window,CreateLayout *out) {
    CreateLayout l={0}; GuiTreeNode q[256]={{window,0,0}}; unsigned head=0,tail=1;
    const char *drop_names[4]={"year_dropdown","month_dropdown","day_dropdown","country_dropdown"};
    WCHAR text[4096];
    if(!ca_active_window(menu,window,TRUE) || !read_exact(window+0xE0,&l.context,8) ||
       !read_exact(l.context+0xD8,&l.root,8)) return FALSE;
    l.window=window;
    while(head<tail) {
        GuiTreeNode n=q[head++]; uintptr_t children[256]; uint32_t count;
        if(!gui_tree_children(n.address,children,&count) || tail+count>256 || (count && n.depth>=16)) return FALSE;
        if(!ca_named_add(n.address,"create_container_inner",WINDOW_VTABLE_RVA,&l.inner) ||
           !ca_named_add(n.address,"entry_create_email",0x630F7E0u,&l.entry[0]) ||
           !ca_named_add(n.address,"entry_create_password",0x630F7E0u,&l.entry[1]) ||
           !ca_named_add(n.address,"create_lbl_error_message",TEXT_VTABLE_RVA,&l.error) ||
           !ca_named_add(n.address,"create_btn_cancel",BUTTON_VTABLE_RVA,&l.button[4]) ||
           !ca_named_add(n.address,"create_btn_create",BUTTON_VTABLE_RVA,&l.button[2])) return FALSE;
        for(unsigned i=0;i<4;++i) if(!ca_named_add(n.address,drop_names[i],0x656ECF8u,&l.dropdown[i])) return FALSE;
        if(ach_vt(n.address,TEXT_VTABLE_RVA)) {
            /* Editboxes have their own vtable and no child text; only public
             * labels are considered here. Never read their payload. */
            if(n.address!=l.error && ca_widget_text(n.address,text,4096,TRUE)) {
                uintptr_t parent=0; read_exact(n.address+0xF0,&parent,8);
                if(!wcscmp(text,L"Utwórz konto Paradox")) { if(l.title) return FALSE; l.title=n.address; }
                else if(!wcscmp(text,L"Zaloguj się") && ach_vt(parent,BUTTON_VTABLE_RVA)) { if(l.button[3]) return FALSE; l.button[3]=parent; l.caption[3]=n.address; }
                else if(!wcscmp(text,L"Chcę otrzymywać wiadomości i oferty od firmy Paradox Interactive")) {
                    if(l.marketing_text) return FALSE; l.marketing_text=n.address;
                    l.marketing=ach_child(parent,0,2,0x65728D0u);
                } else if(!wcscmp(text,L"Klikając „Utwórz konto”, potwierdzasz, że nasza umowa użytkownika i polityka prywatności została przeczytana, zrozumiana i zaakceptowana.")) {
                    if(l.legal) return FALSE; l.legal=n.address;
                } else if(!wcscmp(text,L"\x15L Umowa użytkownika\x15!")) { if(l.button[0]) return FALSE; l.button[0]=parent; l.caption[0]=n.address; }
                else if(!wcscmp(text,L"\x15L Polityka prywatności\x15!")) { if(l.button[1]) return FALSE; l.button[1]=parent; l.caption[1]=n.address; }
            }
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(q[j].address==children[i]) return FALSE;
            q[tail++]=(GuiTreeNode){children[i],n.address,n.depth+1};
        }
    }
    for(unsigned i=0;i<2;++i) {
        l.edit[i]=ca_descendant(l.entry[i],"sdk_editbox",0x656DE80u);
        l.field_title[i]=ach_child(l.entry[i],2,4,TEXT_VTABLE_RVA);
        if(!l.edit[i] || !ca_widget_text(l.field_title[i],text,4096,FALSE) ||
           wcscmp(text,i?L"Hasło":L"Adres e-mail")) return FALSE;
    }
    for(unsigned i=0;i<4;++i) {
        uintptr_t at=ach_child(l.dropdown[i],1,2,UBER_WIDGET_VTABLE_RVA);
        at=ach_child(at,1,2,0x630F7E0u); l.choice_text[i]=ach_child(at,0,2,TEXT_VTABLE_RVA);
        if(!l.choice_text[i]) return FALSE;
    }
    l.caption[4]=ach_child(l.button[4],0,1,TEXT_VTABLE_RVA);
    l.caption[2]=ach_child(l.button[2],1,2,TEXT_VTABLE_RVA);
    if(!l.title || !l.legal || !l.error || !l.marketing || !l.marketing_text ||
       !ca_widget_text(l.caption[4],text,4096,FALSE) || wcscmp(text,L"Anuluj") ||
       !ca_widget_text(l.caption[2],text,4096,FALSE) || wcscmp(text,L"Utwórz")) return FALSE;
    /* Login intentionally has Hide followed by ToggleLogin. */
    for(unsigned i=0;i<5;++i) if(!ach_vt(l.button[i],BUTTON_VTABLE_RVA) || !ca_callback(l.button[i],i==3?2:1)) return FALSE;
    if(!ca_active_window(menu,window,TRUE)) return FALSE; *out=l; return TRUE;
}
static BOOL ca_snapshot(const Menu *menu,uintptr_t window,CreateLayout *l,CreateModel *m) {
    WCHAR gui[256],value[256]; CreateModel repeat;
    if(!ca_layout(menu,window,l) || !ca_model(l,m)) return FALSE;
    for(unsigned i=0;i<4;++i) if(!ca_choice(m,i,m->selected[i],value) ||
       !ca_widget_text(l->choice_text[i],gui,256,FALSE) || wcscmp(gui,value)) return FALSE;
    return ca_model(l,&repeat) && !memcmp(m,&repeat,sizeof(*m));
}
static BOOL ca_field(const CreateModel *m,unsigned kind,WCHAR out[256]) {
    return kind<2 && ca_text(m->address+(kind?0xD0:0xC0),out,256,TRUE);
}
static BOOL ca_format(const CreateLayout *l,const CreateModel *m,unsigned kind,WCHAR out[MAX_TESTER_SPEECH]) {
    WCHAR value[4096]={0}; uint32_t flags; BOOL ok=TRUE;
    if(kind>=CA_COUNT) return FALSE;
    if(kind==CA_EMAIL) {
        ok=ca_field(m,0,value); if(ok) swprintf(out,MAX_TESTER_SPEECH,L"E-mail. Pole edycyjne, wymagane. %ls. Enter edytuje.",*value?value:L"Puste");
    } else if(kind==CA_PASSWORD) {
        ok=ca_field(m,1,value); if(ok) swprintf(out,MAX_TESTER_SPEECH,L"Hasło. Chronione pole edycyjne, wymagane. %ls. Enter edytuje.",*value?L"Wypełnione":L"Puste");
    } else if(kind>=CA_YEAR && kind<=CA_COUNTRY) {
        unsigned i=kind-CA_YEAR; ok=ca_choice(m,i,m->selected[i],value);
        if(ok) swprintf(out,MAX_TESTER_SPEECH,L"%ls. Lista rozwijana. %ls. Enter wybiera.",
          i==0?L"Rok urodzenia":i==1?L"Miesiąc urodzenia":i==2?L"Dzień urodzenia":L"Państwo",value);
    } else if(kind==CA_MARKETING) {
        ok=ca_widget_text(l->marketing_text,value,4096,FALSE);
        if(ok) swprintf(out,MAX_TESTER_SPEECH,L"%ls. Opcjonalne pole wyboru, %ls. Spacja przełącza.",value,m->marketing?L"zaznaczone":L"niezaznaczone");
    } else if(kind==CA_LEGAL) { ok=ca_widget_text(l->legal,out,MAX_TESTER_SPEECH,FALSE); }
    else if(kind==CA_ERROR) {
        ok=ca_widget_text(l->error,value,4096,TRUE);
        if(ok) swprintf(out,MAX_TESTER_SPEECH,L"Stan formularza. %ls",*value?value:m->creating?L"Tworzenie konta w toku.":L"Brak komunikatu błędu.");
    } else if(kind==CA_SUBMIT) {
        ok=read_exact(l->button[2]+0xD8,&flags,4);
        if(ok) swprintf(out,MAX_TESTER_SPEECH,L"Utwórz konto. Przycisk, %ls. Wysyła formularz i oznacza akceptację umowy oraz polityki prywatności. Wymaga potwierdzenia drugim Enterem.",(flags&2u)?L"nieaktywny":L"aktywny");
    } else wcscpy(out,kind==CA_AGREEMENT?L"Umowa użytkownika. Przycisk.":kind==CA_PRIVACY?L"Polityka prywatności. Przycisk.":kind==CA_LOGIN?L"Zaloguj się. Przycisk, otwiera inne okno.":L"Anuluj. Przycisk.");
    SecureZeroMemory(value,sizeof(value)); return ok;
}
