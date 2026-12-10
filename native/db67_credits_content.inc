/* DB67 logical Credits document. Only the uniquely owned Textbox directly
 * under credits_scroll_area supplies text. No model call or scrolling action.
 * Reuse the reviewed PdxString decoder and pure line parser unchanged. */
#ifndef S67_PUBLIC_ICON_RVA
#define S67_PUBLIC_ICON_RVA 0xCCF8168u
#endif
#ifndef S67_CREDITS_SCROLLBAR_RVA
#define S67_CREDITS_SCROLLBAR_RVA 0xCABCCD8u
#endif
typedef struct S67CreditsLayout {
    S67Surface surface;S67Target back;
    Link nodes[64];unsigned children[64],count;
    uintptr_t scroll,text;
} S67CreditsLayout;
typedef struct S67CreditsDocument {
    CreditsDocument lines;S67CreditsLayout layout;
    char *source;unsigned bytes;unsigned char header[16];
} S67CreditsDocument;
static BOOL s67c_chunked_exact(uintptr_t at,void *out,SIZE_T size){
    if(at>UINTPTR_MAX-size)return FALSE;
    for(SIZE_T done=0;done<size;){SIZE_T n=size-done;if(n>4096u)n=4096u;
        if(!read_exact(at+done,(unsigned char *)out+done,n))return FALSE;done+=n;}
    return TRUE;
}
#define read_exact s67c_chunked_exact
#define pdx_read_utf8 s67c_pdx_read_utf8
#include "pdx_string.inc"
#undef pdx_read_utf8
#undef read_exact
static void s67c_clear(S67CreditsDocument *d){
    if(d->source)HeapFree(GetProcessHeap(),0,d->source);
    credits_document_clear(&d->lines);SecureZeroMemory(d,sizeof(*d));
}
static BOOL s67c_surfaces(const S67CreditsLayout *l){
    const S67SurfaceNode *pair[2]={&l->surface.view,&l->surface.document};
    const char *names[2]={"JominiFrontEndCreditsView","JominiCreditsWindow"};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    for(unsigned i=0;i<2;++i){const S67SurfaceNode *n=pair[i];Link chain[32];unsigned depth=0;char name[64];
        if(!n->address || n->state!=S67_SHOWN || !s67r_string(n->address+0x198,1,name) || strcmp(name,names[i]) ||
           !s67r_chain(n->address,n->context,n->root,TRUE,chain,&depth) || depth!=3 ||
           chain[0].vtable!=base+S67_READ_RVA(DB67_VT_UBER_WIDGET_RVA) || chain[0].parent!=n->parent)return FALSE;
    }
    return l->surface.view.context==l->surface.document.context && l->surface.view.root==l->surface.document.root;
}
static BOOL s67c_layout(const S67Snapshot *s,S67CreditsLayout *out){
    ZeroMemory(out,sizeof(*out));out->surface=s->surface;
    if(!s67r_roots(&s->menu) || !s67r_tool_dialogs_empty(&s->menu.found) || !s67c_surfaces(out) ||
       !s67r_back(&s->surface,&out->back))return FALSE;
    GuiTreeNode queue[64]={{s->surface.document.address,s->surface.document.parent,0}};unsigned head=0,tail=1;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    while(head<tail){GuiTreeNode n=queue[head++];uintptr_t vt=0,parent=0,owner=0,ch[256];uint32_t count=0;char name[64];
        if(!read_exact(n.address,&vt,8) || (!s67r_type(vt) && vt!=base+S67_READ_RVA(S67_CREDITS_SCROLLBAR_RVA) && vt!=base+S67_READ_RVA(S67_PUBLIC_ICON_RVA)) ||
           !read_exact(n.address+0xF0,&parent,8) || parent!=n.parent || !linked_child(parent,n.address) ||
           !read_exact(n.address+0xE0,&owner,8) || owner!=s->surface.document.context ||
           !s67r_string(n.address+0x198,1,name) || !gui_tree_children(n.address,ch,&count) || tail+count>64 || (count && n.depth>=16))return FALSE;
        out->nodes[out->count]=(Link){n.address,vt,parent};out->children[out->count++]=count;
        if(!strcmp(name,"credits_scroll_area")){if(out->scroll || vt!=base+S67_READ_RVA(DB67_VT_SCROLL_RVA))return FALSE;out->scroll=n.address;}
        if(vt==base+S67_READ_RVA(DB67_VT_TEXT_RVA) && count)return FALSE;
        for(unsigned i=0;i<count;++i){for(unsigned j=0;j<tail;++j)if(queue[j].address==ch[i])return FALSE;
            queue[tail++]=(GuiTreeNode){ch[i],n.address,n.depth+1};}
    }
    for(unsigned i=0;i<out->count;++i)if(out->nodes[i].parent==out->scroll && out->nodes[i].vtable==base+S67_READ_RVA(DB67_VT_TEXT_RVA)){
        if(out->text)return FALSE;out->text=out->nodes[i].address;}
    return out->scroll && out->text;
}
static BOOL s67c_identity(const Menu *menu,const S67CreditsLayout *l){
    if(!l->count || l->count>64 || !s67r_roots(menu) || !s67r_tool_dialogs_empty(&menu->found) || !s67c_surfaces(l))return FALSE;
    for(unsigned i=0;i<l->count;++i){const Link *n=&l->nodes[i];uintptr_t vt=0,parent=0,owner=0;uint32_t count=0;
        if(!read_exact(n->address,&vt,8) || vt!=n->vtable || !read_exact(n->address+0xF0,&parent,8) || parent!=n->parent ||
           !linked_child(parent,n->address) || !read_exact(n->address+0xE0,&owner,8) || owner!=l->surface.document.context ||
           !read_exact(n->address+0x104,&count,4) || count!=l->children[i])return FALSE;
    }
    Link chain[32],inner_chain[32];unsigned depth=0,inner_depth=0;uint32_t count=0;WCHAR label[64];
    if(!s67r_chain(l->text,l->surface.document.context,l->surface.document.root,TRUE,chain,&depth) ||
       !s67r_chain(l->back.textbox,l->back.context,l->back.root,TRUE,chain,&depth) || depth!=l->back.depth ||
       !s67r_chain(l->back.inner,l->back.context,l->back.root,TRUE,inner_chain,&inner_depth) || inner_depth!=depth ||
       inner_chain[0].vtable!=(uintptr_t)GetModuleHandleW(NULL)+S67_READ_RVA(BUTTON_VTABLE_RVA) || inner_chain[0].parent!=l->back.button ||
       !read_exact(l->back.button+0x104,&count,4) || count!=2 ||
       !s67r_back_label(l->back.textbox,label) || wcscmp(label,l->back.label))return FALSE;
    for(unsigned i=0;i<depth;++i)if(chain[i].address!=l->back.chain[i].address || chain[i].parent!=l->back.chain[i].parent ||
                                  chain[i].vtable!=l->back.chain[i].vtable)return FALSE;
    for(unsigned i=1;i<depth;++i)if(inner_chain[i].address!=chain[i].address || inner_chain[i].parent!=chain[i].parent ||
                                  inner_chain[i].vtable!=chain[i].vtable)return FALSE;
    return TRUE;
}
static BOOL s67c_load(const S67Snapshot *s,S67CreditsDocument *d){
    s67c_clear(d);S67CreditsLayout layout={0};RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL okay=s67c_layout(s,&layout);if(!rds_finish(scope,okay))return FALSE;
    char *bytes=HeapAlloc(GetProcessHeap(),0,CREDITS_TEXT_LIMIT+1),*repeat=HeapAlloc(GetProcessHeap(),0,CREDITS_TEXT_LIMIT+1);
    WCHAR *wide=NULL;unsigned length=0;okay=FALSE;
    scope=rds_begin();if(!scope)goto cleanup;
    if(!bytes || !repeat || !s67c_identity(&s->menu,&layout) || !read_exact(layout.text+DB67_TEXT_STRING_HEADER_OFFSET,d->header,16) ||
       !s67c_pdx_read_utf8(layout.text+DB67_TEXT_STRING_HEADER_OFFSET,bytes,repeat,CREDITS_TEXT_LIMIT,&length) || !length)goto finish;
    int units=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,(int)length,NULL,0);
    if(units<=0)goto finish;
    wide=HeapAlloc(GetProcessHeap(),0,((SIZE_T)units+1)*sizeof(WCHAR));d->lines.text=HeapAlloc(GetProcessHeap(),0,((SIZE_T)units+2)*sizeof(WCHAR));
    if(!wide || !d->lines.text || MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,(int)length,wide,units)!=units ||
       !credits_parse_lines(&d->lines,wide,(unsigned)units))goto finish;
    okay=s67c_identity(&s->menu,&layout);
 finish:okay=rds_finish(scope,okay);
 cleanup:if(repeat)HeapFree(GetProcessHeap(),0,repeat);if(wide)HeapFree(GetProcessHeap(),0,wide);
    if(okay){d->layout=layout;d->source=bytes;d->bytes=length;d->lines.loaded=TRUE;}
    else {if(bytes)HeapFree(GetProcessHeap(),0,bytes);s67c_clear(d);}return okay;
}
static BOOL s67c_current(const Menu *menu,const S67CreditsDocument *d){
    if(!d->lines.loaded || !d->source || !d->bytes || d->bytes>CREDITS_TEXT_LIMIT)return FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;unsigned char header[16];BOOL okay=FALSE;
    if(!s67c_identity(menu,&d->layout) || !read_exact(d->layout.text+DB67_TEXT_STRING_HEADER_OFFSET,header,16) || memcmp(header,d->header,16))goto done;
    if(header[15]&0x80u){uintptr_t at=0;memcpy(&at,header,8);char bytes[4096];
        for(unsigned offset=0;offset<=d->bytes;){unsigned n=d->bytes+1u-offset;if(n>sizeof(bytes))n=sizeof(bytes);
            if(!read_exact(at+offset,bytes,n) || memcmp(bytes,d->source+offset,n))goto done;offset+=n;}
    }else if(d->bytes>14 || memcmp(header,d->source,d->bytes+1))goto done;
    okay=TRUE;
 done:return rds_finish(scope,okay);
}
static BOOL s67c_format(const S67CreditsDocument *d,BOOL opening,WCHAR out[MAX_TESTER_SPEECH]){
    out[0]=0;
    unsigned selected=(unsigned)d->lines.selection,total=credits_total(&d->lines);if(!d->lines.loaded || selected>=total)return FALSE;
    const WCHAR *label=selected<d->lines.count?d->lines.text+d->lines.lines[selected].offset:d->layout.back.label;
    const WCHAR *kind=selected==d->lines.count?L". Przycisk":d->lines.lines[selected].heading?L". Nagłówek":L"";
    int n=swprintf(out,MAX_TESTER_SPEECH,L"%ls%ls%ls. %u z %u.%ls",opening?L"Twórcy. ":L"",label,kind,selected+1u,total,
        opening?L" Strzałki czytają kolejne wiersze. Home: początek. End: Wstecz. Escape wraca do menu.":L"");
    return n>0 && n<(int)MAX_TESTER_SPEECH;
}
