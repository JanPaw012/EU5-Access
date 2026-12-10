/* Logical lines of the measured GetCredits text. The scroll viewport is not
 * the boundary of this document. No OCR, file fallback or graphical scrolling.
 * Sources: credits_window.gui and Ghidra reports, 2026-10-01. */
#define CREDITS_TEXT_LIMIT (512u*1024u)
#define CREDITS_LINE_LIMIT 4096u
typedef struct CreditsNode { uintptr_t address,parent,vt; } CreditsNode;
typedef struct CreditsLayout {
    uintptr_t window,scroll,text,button[3],caption[3];
    CreditsTarget back;
    CreditsNode nodes[64]; unsigned count;
} CreditsLayout;
typedef struct CreditsState { unsigned visible,enabled; WCHAR label[3][64]; } CreditsState;
typedef struct CreditsLine { unsigned offset; BOOL heading; } CreditsLine;
typedef struct CreditsDocument {
    CreditsLayout layout; unsigned char header[16];
    WCHAR *text; CreditsLine lines[CREDITS_LINE_LIMIT]; unsigned count;
    int selection; BOOL loaded;
} CreditsDocument;
static const char *credits_control_names[3]={"slower_button","toggle_pause_button","faster_button"};
static BOOL credits_parent_chain(uintptr_t at,uintptr_t context,uintptr_t root,BOOL active) {
    uintptr_t visited[32]; unsigned count=0;
    while(at) {
        uintptr_t parent,owner; uint32_t flags; float alpha[2];
        if(count>=32 || !read_exact(at+0xF0,&parent,8) || !read_exact(at+0xE0,&owner,8) || owner!=context ||
           !read_exact(at+0xD8,&flags,4) || (active && (flags&(8u|2u|16u))) ||
           !read_exact(at+0x110,alpha,8) || (active && (alpha[0]!=1 || alpha[1]!=1)) ||
           (parent && !linked_child(parent,at))) return FALSE;
        for(unsigned i=0;i<count;++i) if(visited[i]==at) return FALSE;
        visited[count++]=at;
        if(!parent) return at==root;
        at=parent;
    }
    return FALSE;
}
static BOOL credits_layout_discover(const Menu *menu,const CreditsTarget *back,CreditsLayout *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),window=0;
    ZeroMemory(out,sizeof(*out));
    /* The named window is a direct child of a known root's _layer_. */
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t layers[256]; uint32_t layer_count;
        if(!gui_tree_children(menu->found.tool_dialogs[r].parent,layers,&layer_count)) return FALSE;
        for(unsigned i=0;i<layer_count;++i) if(object_name_is(layers[i],"_layer_")) {
            uintptr_t children[256]; uint32_t count;
            if(!gui_tree_children(layers[i],children,&count)) return FALSE;
            for(unsigned j=0;j<count;++j) if(object_name_is(children[j],"JominiCreditsWindow")) {
                if(window || menu->found.tool_dialogs[r].parent!=back->root) return FALSE;
                window=children[j];
            }
        }
    }
    uintptr_t window_vt;
    if(!window || !read_exact(window,&window_vt,8) || window_vt!=base+UBER_WIDGET_VTABLE_RVA ||
       !credits_parent_chain(window,back->context,back->root,TRUE)) return FALSE;
    GuiTreeNode queue[64]; unsigned head=0,tail=1; queue[0]=(GuiTreeNode){window,0,0};
    while(head<tail) {
        GuiTreeNode node=queue[head++]; uintptr_t children[256],vt,parent,context; uint32_t count;
        if(!read_exact(node.address,&vt,8) || !read_exact(node.address+0xF0,&parent,8) ||
           (node.depth && parent!=node.parent) || !read_exact(node.address+0xE0,&context,8) || context!=back->context ||
           !gui_tree_children(node.address,children,&count) || tail+count>64 || (count && node.depth>=16)) return FALSE;
        out->nodes[out->count++]=(CreditsNode){node.address,parent,vt};
        if(object_name_is(node.address,"credits_scroll_area")) {
            if(out->scroll || vt!=base+0x6319C88u) return FALSE;
            out->scroll=node.address;
        }
        for(unsigned c=0;c<3;++c) if(object_name_is(node.address,credits_control_names[c])) {
            if(out->button[c] || vt!=base+BUTTON_VTABLE_RVA) return FALSE;
            out->button[c]=node.address;
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].address==children[i]) return FALSE;
            queue[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    for(unsigned i=0;i<out->count;++i) if(out->nodes[i].vt==base+TEXT_VTABLE_RVA) {
        CreditsNode node=out->nodes[i];
        if(node.parent==out->scroll) { if(out->text) return FALSE; out->text=node.address; }
        for(unsigned c=0;c<3;++c) if(node.parent==out->button[c]) {
            if(out->caption[c]) return FALSE; out->caption[c]=node.address;
        }
    }
    for(unsigned c=0;c<3;++c) if(!out->button[c] || !out->caption[c]) return FALSE;
    if(!out->scroll || !out->text) return FALSE;
    out->window=window; out->back=*back; return TRUE;
}
static BOOL credits_control_callback(uintptr_t button) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),array,callback,vt,owner,function;
    int32_t count,capacity,custom;
    if(!read_exact(button+0x3DC,&custom,4) || custom || !read_exact(button+0x310,&array,8) ||
       !read_exact(button+0x318,&capacity,4) || !read_exact(button+0x31C,&count,4) ||
       count!=1 || capacity<count || capacity>256 || !read_exact(array+64,&callback,8) ||
       !read_exact(callback,&vt,8) || vt!=base+0x657D1B0u ||
       !read_exact(callback+8,&owner,8) || owner!=button ||
       !read_exact(vt+0x10,&function,8) || function!=base+0x329F550u) return FALSE;
    return TRUE;
}
static BOOL credits_layout_read(const CreditsLayout *layout,CreditsState *out) {
    ZeroMemory(out,sizeof(*out));
    if(!layout->count || layout->count>64 || !object_name_is(layout->window,"JominiCreditsWindow") ||
       !object_name_is(layout->scroll,"credits_scroll_area") ||
       !credits_parent_chain(layout->window,layout->back.context,layout->back.root,TRUE) ||
       !credits_parent_chain(layout->text,layout->back.context,layout->back.root,TRUE)) return FALSE;
    for(unsigned i=0;i<layout->count;++i) {
        CreditsNode node=layout->nodes[i]; uintptr_t vt,parent,context;
        if(!read_exact(node.address,&vt,8) || vt!=node.vt || !read_exact(node.address+0xF0,&parent,8) || parent!=node.parent ||
           !read_exact(node.address+0xE0,&context,8) || context!=layout->back.context ||
           (parent && !linked_child(parent,node.address))) return FALSE;
    }
    for(unsigned c=0;c<3;++c) {
        uint32_t flags; float alpha[2];
        if(!object_name_is(layout->button[c],credits_control_names[c]) ||
           !read_exact(layout->button[c]+0xD8,&flags,4) || (flags&16) ||
           !read_exact(layout->button[c]+0x110,alpha,8) || alpha[0]!=1 || alpha[1]!=1 ||
           !menu_info_stable_text(layout->caption[c],out->label[c]) || !credits_control_callback(layout->button[c])) return FALSE;
        if((c==0 && wcscmp(out->label[c],L"Wolniej")) || (c==2 && wcscmp(out->label[c],L"Szybciej")) ||
           (c==1 && wcscmp(out->label[c],L"Wstrzymaj") && wcscmp(out->label[c],L"Kontynuuj"))) return FALSE;
        if(!(flags&8)) out->visible|=1u<<c;
        if(!(flags&2)) out->enabled|=1u<<c;
    }
    return TRUE;
}
static void credits_document_clear(CreditsDocument *document) {
    if(document->text) HeapFree(GetProcessHeap(),0,document->text);
    ZeroMemory(document,sizeof(*document));
}
/* Strip only the engine's measured 0x15 style tokens. Preserve ordinary
 * punctuation and hashes. Reject unknown markup rather than speaking garbage. */
static BOOL credits_parse_lines(CreditsDocument *document,const WCHAR *source,unsigned length) {
    unsigned written=0,start=0; BOOL heading=FALSE;
    document->count=0;
    for(unsigned i=0;i<=length;++i) {
        WCHAR ch=i<length?source[i]:L'\n';
        if(ch==0x15) {
            if(i+1<length && source[i+1]==L'!') { ++i; continue; }
            unsigned begin=i+1,end=begin;
            while(end<length && source[end]!=L' ' && source[end]!=L'\n' && source[end]!=0x15) ++end;
            const WCHAR *styles[4]={L"credits_title",L"credits_studio",L"credits_role",L"credits_discipline"};
            BOOL known=FALSE;
            for(unsigned s=0;s<4;++s) if(end-begin==wcslen(styles[s]) && !wcsncmp(source+begin,styles[s],end-begin)) known=TRUE;
            if(!known || end>=length || source[end]!=L' ') return FALSE;
            heading=TRUE; i=end; continue;
        }
        if(ch==L'\n' || ch==L'\r') {
            while(written>start && (document->text[written-1]==L' ' || document->text[written-1]==L'\t')) --written;
            if(written>start) {
                if(document->count>=CREDITS_LINE_LIMIT || written-start>4096) return FALSE;
                document->lines[document->count++]=(CreditsLine){start,heading};
                document->text[written++]=0;
            }
            start=written; heading=FALSE;
            if(ch==L'\r' && i+1<length && source[i+1]==L'\n') ++i;
        } else {
            if(ch<32 && ch!=L'\t') return FALSE;
            if(written==start && (ch==L' ' || ch==L'\t')) continue;
            document->text[written++]=ch;
        }
    }
    return document->count>0;
}
static BOOL credits_document_load(CreditsDocument *document,const CreditsLayout *layout) {
    char *bytes=NULL,*repeat=NULL; WCHAR *wide=NULL; unsigned length; BOOL result=FALSE;
    credits_document_clear(document);
    bytes=HeapAlloc(GetProcessHeap(),0,CREDITS_TEXT_LIMIT+1);
    repeat=HeapAlloc(GetProcessHeap(),0,CREDITS_TEXT_LIMIT+1);
    if(!bytes || !repeat || !read_exact(layout->text+C0DB_TEXTBOX_APPLIED_TEXT_OFFSET,document->header,16) ||
       !pdx_read_utf8(layout->text+C0DB_TEXTBOX_APPLIED_TEXT_OFFSET,bytes,repeat,CREDITS_TEXT_LIMIT,&length) || !length) goto cleanup;
    int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,(int)length,NULL,0);
    if(count<=0) goto cleanup;
    wide=HeapAlloc(GetProcessHeap(),0,((SIZE_T)count+1)*sizeof(WCHAR));
    document->text=HeapAlloc(GetProcessHeap(),0,((SIZE_T)count+2)*sizeof(WCHAR));
    if(!wide || !document->text || MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,(int)length,wide,count)!=count ||
       !credits_parse_lines(document,wide,(unsigned)count)) goto cleanup;
    unsigned char header[16];
    if(!read_exact(layout->text+C0DB_TEXTBOX_APPLIED_TEXT_OFFSET,header,16) || memcmp(header,document->header,16)) goto cleanup;
    document->layout=*layout; document->loaded=TRUE; result=TRUE;
cleanup:
    if(bytes) HeapFree(GetProcessHeap(),0,bytes);
    if(repeat) HeapFree(GetProcessHeap(),0,repeat);
    if(wide) HeapFree(GetProcessHeap(),0,wide);
    if(!result) credits_document_clear(document);
    return result;
}
static BOOL credits_document_current(const CreditsDocument *document,const CreditsTarget *back,CreditsState *state) {
    unsigned char header[16];
    return document->loaded && !memcmp(back,&document->layout.back,sizeof(*back)) &&
        credits_layout_read(&document->layout,state) && read_exact(document->layout.text+C0DB_TEXTBOX_APPLIED_TEXT_OFFSET,header,16) &&
        !memcmp(header,document->header,16);
}
/* User decision 2026-10-02: visual scrolling controls add no value to this
 * complete logical document. Only its actual Back button is exposed. */
static unsigned credits_total(const CreditsDocument *document) { return document->count+1; }
static BOOL credits_format_item(const CreditsDocument *document,BOOL opening,WCHAR out[MAX_TESTER_SPEECH]) {
    unsigned selected=(unsigned)document->selection,total=credits_total(document);
    const WCHAR *label,*kind;
    if(selected>=total) return FALSE;
    if(selected<document->count) {
        label=document->text+document->lines[selected].offset;
        kind=document->lines[selected].heading?L"Nagłówek":L"Tekst";
    } else {
        label=L"Wstecz"; kind=L"Przycisk";
    }
    int written=swprintf(out,MAX_TESTER_SPEECH,L"%ls%ls. %ls, %u z %u.%ls",
        opening?L"Twórcy. ":L"",label,kind,selected+1,total,
        opening?L" Strzałki czytają kolejne wiersze. Home: początek. End: Wstecz. Enter aktywuje przycisk. Escape wraca do menu.":L"");
    return written>0 && written<(int)MAX_TESTER_SPEECH;
}
