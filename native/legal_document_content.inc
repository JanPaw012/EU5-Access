/* The SDK document viewer, measured in PID12520. Its OK marks a document
 * as viewed; the separate model Hide method does not perform that SDK call. */
typedef struct LegalLayout { uintptr_t window,context,root,model,title,text,ok,controller,backend; } LegalLayout;
/* The account widget's typed controller owns the legal view. Validate this
 * link, but do not use its Logout command to dismiss a document. */
static BOOL legal_owner_at(uintptr_t widget,uintptr_t model,uint32_t registered,uintptr_t backend,uintptr_t *out) {
    uintptr_t data,array,owner=0,again; int32_t count,repeat;
    if(registered!=1462 || !backend || !read_exact(widget+0xE8,&data,8) || !ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t at,service,linked_widget,linked_model; uint32_t type; unsigned char tag;
        if(!read_exact(array+64u*i+0x38,&type,4)) return FALSE;
        if(type!=registered) continue;
        if(owner || !read_exact(array+64u*i+0x30,&tag,1) || tag!=1 || !read_exact(array+64u*i,&at,8) ||
           !read_exact(at,&service,8) || service!=backend || !read_exact(at+0x10,&linked_widget,8) || linked_widget!=widget ||
           !read_exact(at+0x30,&linked_model,8) || linked_model!=model) return FALSE;
        owner=at;
    }
    if(!owner || !read_exact(widget+0xE8,&again,8) || again!=data ||
       !ach_vector(data+0x90,32,64,&again,&repeat) || again!=array || repeat!=count) return FALSE;
    *out=owner; return TRUE;
}
static uintptr_t legal_find(const Menu *menu) {
    uintptr_t found=0;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found)) return 0;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t layers[256]; uint32_t count;
        if(!gui_tree_children(menu->found.tool_dialogs[r].parent,layers,&count)) return 0;
        for(unsigned i=0;i<count;++i) if(object_name_is(layers[i],"windows_layer")) {
            uintptr_t windows[256]; uint32_t n;
            if(!gui_tree_children(layers[i],windows,&n)) return 0;
            for(unsigned j=0;j<n;++j) if(object_name_is(windows[j],"legal_docs_viewer")) {
                uint32_t flags;
                if(!read_exact(windows[j]+0xD8,&flags,4)) return 0;
                if(!(flags&(8u|16u))) { if(found) return 0; found=windows[j]; }
            }
        }
    }
    return found;
}
static BOOL legal_model_at(uintptr_t window,uint32_t registered,uintptr_t *out) {
    uintptr_t data,array,model=0,base=(uintptr_t)GetModuleHandleW(NULL); int32_t count;
    if(registered!=1463 || !read_exact(window+0xE8,&data,8) || !ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t at,owner; uint32_t type; unsigned char tag;
        if(!read_exact(array+64u*i,&at,8)) return FALSE;
        if(!ach_vt(at,0x650D160u)) continue;
        if(model || !ach_vt(at+0x10,0x650E888u) || !read_exact(at+0x28,&owner,8) || owner!=window ||
           !ach_pdx_equals(at+0x40,"legal_docs_viewer") || !read_exact(array+64u*i+0x30,&tag,1) || tag!=1 ||
           !read_exact(array+64u*i+0x38,&type,4) || type!=registered) return FALSE;
        model=at;
    }
    uintptr_t hide; if(!model || !read_exact(base+0x650D160u+0x20,&hide,8) || hide!=base+0x975650u) return FALSE;
    *out=model; return TRUE;
}
static BOOL legal_layout(const Menu *menu,uintptr_t window,LegalLayout *out) {
    LegalLayout l={0}; uint32_t flags,type; uintptr_t at,layer,parent; WCHAR caption[256];
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found) || !tool_dialogs_empty(&menu->found) ||
       !ach_vt(window,WINDOW_VTABLE_RVA) || !object_name_is(window,"legal_docs_viewer") ||
       !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x24000u ||
       !read_exact(window+0xE0,&l.context,8) || !read_exact(l.context+0xD8,&l.root,8) ||
       !read_exact(window+0xF0,&layer,8) || !ach_vt(layer,WIDGET_VTABLE_RVA) || !object_name_is(layer,"windows_layer") ||
       !read_exact(layer+0xF0,&parent,8) || parent!=l.root || !object_name_is(l.root,"_root_") ||
       !linked_child(layer,window) || !linked_child(l.root,layer) ||
       !credits_parent_chain(window,l.context,l.root,TRUE) ||
       !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8443EBCu,&type,4) || !legal_model_at(window,type,&l.model)) return FALSE;
    unsigned matched=0; for(unsigned r=0;r<menu->found.tool_dialog_count;++r) if(menu->found.tool_dialogs[r].parent==l.root) ++matched;
    if(matched!=1) return FALSE;
    l.window=window;
    uintptr_t body=ach_child(window,1,2,0x630FE00u);
    at=ach_child(body,0,2,UBER_WIDGET_VTABLE_RVA); at=ach_child(at,0,1,0x630FE00u);
    at=ach_child(at,0,1,UBER_WIDGET_VTABLE_RVA); at=ach_child(at,4,5,0x630F7E0u);
    l.title=ach_child(at,0,1,TEXT_VTABLE_RVA);
    body=ach_child(body,1,2,0x630FE00u);
    at=ach_child(body,0,2,0x6319C88u); at=ach_child(at,0,4,UBER_WIDGET_VTABLE_RVA);
    at=ach_child(at,0,1,0x630FE00u); l.text=ach_child(at,0,1,TEXT_VTABLE_RVA);
    l.ok=ach_child(body,1,2,BUTTON_VTABLE_RVA);
    at=ach_child(l.ok,0,2,TEXT_VTABLE_RVA);
    if(!l.title || !l.text || !l.ok || !ca_widget_text(l.title,caption,256,FALSE) || wcscmp(caption,L"Przeczytaj dokument prawny") ||
       !ca_widget_text(at,caption,256,FALSE) || wcscmp(caption,L"OK") ||
       !credits_parent_chain(l.ok,l.context,l.root,TRUE)) return FALSE;
    uintptr_t account_widget,global,services;
    if(!menu_account_widget_resolve(menu->panel,&account_widget) ||
       !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8382498u,&global,8) ||
       !read_exact(global+0x198,&services,8) || !read_exact(services+0x50,&l.backend,8) ||
       !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8443E70u,&type,4) ||
       !legal_owner_at(account_widget,l.model,type,l.backend,&l.controller)) return FALSE;
    *out=l; return TRUE;
}
/* Preserve every word while splitting long paragraphs at whitespace. Only
 * the measured SDK bold/size controls are stripped; other markup fails closed. */
static BOOL legal_parse(CreditsDocument *d,const WCHAR *source,unsigned length) {
    unsigned written=0,start=0,last_space=0; BOOL heading=FALSE;
    d->count=0;
    for(unsigned i=0;i<=length;++i) {
        WCHAR ch=i<length?source[i]:L'\n';
        if(ch==0x15) {
            if(i+1<length && source[i+1]==L'!') { ++i; continue; }
            const WCHAR prefix[]=L"BOLD;SIZE:"; unsigned end=i+1;
            while(end<length && source[end]!=L' ' && source[end]!=L'\n' && source[end]!=0x15) ++end;
            if(end>=length || source[end]!=L' ' || end-i-1<11 || end-i-1>12 ||
               wcsncmp(source+i+1,prefix,10)) return FALSE;
            unsigned size=0;
            for(unsigned j=i+11;j<end;++j) { if(source[j]<L'0' || source[j]>L'9') return FALSE; size=size*10+source[j]-L'0'; }
            if(size<8 || size>48) return FALSE;
            heading=TRUE; i=end; continue;
        }
        if(ch==L'\r' || ch==L'\n') {
            while(written>start && (d->text[written-1]==L' ' || d->text[written-1]==L'\t')) --written;
            if(written>start) {
                if(d->count>=CREDITS_LINE_LIMIT) return FALSE;
                d->lines[d->count++]=(CreditsLine){start,heading}; d->text[written++]=0;
            }
            start=written; last_space=start; heading=FALSE;
            if(ch==L'\r' && i+1<length && source[i+1]==L'\n') ++i;
            continue;
        }
        if(ch<32 && ch!=L'\t') return FALSE;
        if(written==start && (ch==L' ' || ch==L'\t')) continue;
        if(ch==L' ' || ch==L'\t') last_space=written;
        d->text[written++]=ch;
        if(written-start>=600) {
            if(last_space<=start || d->count>=CREDITS_LINE_LIMIT) return FALSE;
            d->text[last_space]=0; d->lines[d->count++]=(CreditsLine){start,heading};
            start=last_space+1; last_space=start; heading=FALSE;
        }
    }
    return TRUE;
}
static BOOL legal_load(const LegalLayout *l,CreditsDocument *d) {
    char *bytes=NULL,*repeat=NULL,*gui=NULL,*gui_repeat=NULL; WCHAR *wide=NULL; unsigned length,gui_length; BOOL ok=FALSE;
    credits_document_clear(d);
    bytes=HeapAlloc(GetProcessHeap(),0,CREDITS_TEXT_LIMIT+1); repeat=HeapAlloc(GetProcessHeap(),0,CREDITS_TEXT_LIMIT+1);
    gui=HeapAlloc(GetProcessHeap(),0,CREDITS_TEXT_LIMIT+1); gui_repeat=HeapAlloc(GetProcessHeap(),0,CREDITS_TEXT_LIMIT+1);
    if(!bytes || !repeat || !gui || !gui_repeat || !read_exact(l->text+0x3C8,d->header,16) ||
       !pdx_read_utf8(l->model+0x78,bytes,repeat,CREDITS_TEXT_LIMIT,&length) ||
       !pdx_read_utf8(l->text+0x3C8,gui,gui_repeat,CREDITS_TEXT_LIMIT,&gui_length) || length!=gui_length || memcmp(bytes,gui,length)) goto done;
    int n=length?MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,(int)length,NULL,0):0;
    if(length && n<=0) goto done;
    wide=HeapAlloc(GetProcessHeap(),0,((SIZE_T)n+1)*2); d->text=HeapAlloc(GetProcessHeap(),0,((SIZE_T)n+2)*2);
    if(!wide || !d->text || (n && MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,(int)length,wide,n)!=n) ||
       !legal_parse(d,wide,(unsigned)n)) goto done;
    unsigned char header[16]; if(!read_exact(l->text+0x3C8,header,16) || memcmp(header,d->header,16)) goto done;
    d->loaded=TRUE; ok=TRUE;
done:
    if(bytes) HeapFree(GetProcessHeap(),0,bytes); if(repeat) HeapFree(GetProcessHeap(),0,repeat);
    if(gui) HeapFree(GetProcessHeap(),0,gui); if(gui_repeat) HeapFree(GetProcessHeap(),0,gui_repeat); if(wide) HeapFree(GetProcessHeap(),0,wide);
    if(!ok) credits_document_clear(d); return ok;
}
