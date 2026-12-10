#ifndef EU5ACCESS_DLC_WARNING_CONTENT
#define EU5ACCESS_DLC_WARNING_CONTENT
/* Exact-build playset_warning_message, measured PID24024. The callback pair
 * distinguishes Save from Apply; the window name/caption alone never does.
 * Ghidra + instructions: dlc-warning-actions / callback-instructions-20261006.
 * Only public visible text is read, never the ROWLIST tooltip payload. */
#include "map_country_public_text.inc"
enum { DW_TITLE,DW_BODY,DW_OPTION,DW_CANCEL,DW_ACCEPT,DW_COUNT };
enum { DW_SAVE=1,DW_APPLY };
typedef struct DlcWarningLayout {
    DlcModsSnapshot source;
    uintptr_t window,context,root,parent,model,controller,records;
    uintptr_t title,text,option,checkbox,cancel,ok,hidden_ok,caption[2];
    uintptr_t accept,decline;
    uint32_t type;unsigned origin;
} DlcWarningLayout;
typedef struct DlcWarningBinding {
    AmAcceptBinding event;
    StBindingNode node[ST_BINDING_DEPTH];unsigned depth,resolved;
} DlcWarningBinding;
/* PID29264 has unresolved tag0/null/final0 records in the buttons. Resolve
 * the nearest supplied dependency through the physical parents, as the
 * measured engine 3142B40 does. Stop at this exact warning window; no getters,
 * unrelated redirects or skipping a shadowing/final-null record. */
static BOOL dw_binding_sample(const DlcWarningLayout *l,uintptr_t button,BOOL accept,DlcWarningBinding *out) {
    if(!l || !l->window || !l->model || !l->context || !out)return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!am_notification_event_sample(button,l->type,accept,&out->event))return FALSE;
    uintptr_t at=button,child=0;
    while(out->depth<ST_BINDING_DEPTH) {
        for(unsigned i=0;i<out->depth;++i)if(out->node[i].widget==at)return FALSE;
        StBindingNode *n=&out->node[out->depth++];
        if(!st_binding_node(at,child,l->type,n) || n->context!=l->context ||
           (n->redirect && n->redirect!=n->parent) || (!child && !n->record))return FALSE;
        if(!out->resolved && n->supplied) {
            if(n->value!=l->model)return FALSE;
            out->resolved=out->depth;
        }
        if(at==l->window)return out->resolved && n->vtable==(uintptr_t)GetModuleHandleW(NULL)+WINDOW_VTABLE_RVA &&
            n->record && n->tag==1 && n->supplied==1 && n->value==l->model;
        if(!n->parent)return FALSE;
        child=at;at=n->parent;
    }
    return FALSE;
}
static BOOL dw_button_binding(const DlcWarningLayout *l,uintptr_t button,BOOL accept) {
    DlcWarningBinding a,b;
    return dw_binding_sample(l,button,accept,&a) && dw_binding_sample(l,button,accept,&b) && !memcmp(&a,&b,sizeof(a));
}
static BOOL dw_model_at(uintptr_t window,const DlcModsSnapshot *source,DlcWarningLayout *out) {
    DlcWarningLayout l={0};uintptr_t data=0,array=0,owner=0,notification=0,function=0,base=(uintptr_t)GetModuleHandleW(NULL);
    int32_t count=0;unsigned char tag=0,closed=0;
    if(!source || !source->open || !ach_vt(window,WINDOW_VTABLE_RVA) || !object_name_is(window,"playset_warning_message") ||
       !read_exact(base+0x8443EACu,&l.type,4) || !l.type || l.type>0xFFFFu ||
       !read_exact(window+0xE8,&data,8) || !data || !ach_vector(data+0x90,32,64,&array,&count))return FALSE;
    for(int32_t i=0;i<count;++i) {
        uint32_t type=0;uintptr_t row=array+64u*i;
        if(!read_exact(row+0x38,&type,4))return FALSE;
        if(type!=l.type)continue;
        if(l.model || !read_exact(row+0x30,&tag,1) || tag!=1 || !read_exact(row,&l.model,8) || !l.model)return FALSE;
    }
    if(!l.model || !read_exact(l.model+0xE10,&l.controller,8) || !ach_vt(l.controller,0x650E908u) ||
       !ach_vt(l.controller+0x10,0x650F4D0u) || !read_exact(l.controller+0x28,&owner,8) || owner!=window ||
       !read_exact(l.controller+0x58,&notification,8) || notification!=l.model ||
       !read_exact(l.model+0xE08,&closed,1) || closed || !read_exact(l.model+0xCD8,&l.accept,8) ||
       !read_exact(l.model+0xD18,&l.decline,8) || !l.accept || !l.decline)return FALSE;
    if(ach_vt(l.accept,0x65087B8u) && ach_vt(l.decline,0x6508E30u))l.origin=DW_SAVE;
    else if(ach_vt(l.accept,0x6508908u) && ach_vt(l.decline,0x65081D8u))l.origin=DW_APPLY;
    else return FALSE;
    uintptr_t vt=0;
    if(!read_exact(l.accept+8,&owner,8) || owner!=source->mods || !read_exact(l.accept,&vt,8) ||
       !read_exact(vt+0x10,&function,8) || function!=base+(l.origin==DW_SAVE?0x2B88F40u:0x2B88EE0u) ||
       !read_exact(l.decline,&vt,8) || !read_exact(vt+0x10,&function,8) || function!=base+0x6AC920u)return FALSE;
    l.source=*source;l.window=window;l.records=array;*out=l;return TRUE;
}
static uintptr_t dw_find(const Menu *menu) {
    uintptr_t found=0;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found))return 0;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) {
        uintptr_t ctx=0,w=0;
        if(!read_exact(menu->found.tool_dialogs[i].parent+0xE0,&ctx,8) || !read_exact(ctx+0x110,&w,8))return 0;
        if(!w || !ach_vt(w,WINDOW_VTABLE_RVA) || !object_name_is(w,"playset_warning_message"))continue;
        if(found)return 0;found=w;
    }
    return found;
}
/* Replace only the measured ROWLIST header with a known style opener. The
 * visible linked word stays; no base64 tooltip content is decoded or spoken. */
static BOOL dw_plain_body(WCHAR *text,unsigned capacity) {
    WCHAR next[MPP_PUBLIC_TEXT_LIMIT];unsigned at=0,n=0,length=0;
    const WCHAR header[]=L"TOOLTIP:ROWLIST,";unsigned size=(unsigned)wcslen(header);
    if(!capacity || capacity>MPP_PUBLIC_TEXT_LIMIT)return FALSE;
    while(length<capacity && text[length])++length;if(length==capacity)return FALSE;
    while(at<length) {
        if(text[at]==0x15 && length-at>size && !wmemcmp(text+at+1,header,size)) {
            unsigned first=at+size+1u,end=first,padding=0;
            while(end<length && text[end]!=L' ') {
                WCHAR ch=text[end++];
                if(ch==L'='){if(++padding>2)return FALSE;}
                else if(padding || !((ch>=L'A' && ch<=L'Z') || (ch>=L'a' && ch<=L'z') ||
                                    (ch>=L'0' && ch<=L'9') || ch==L'+' || ch==L'/'))return FALSE;
            }
            if(end==length || end==first || (end-first)%4u || n+3u>=capacity)return FALSE;
            next[n++]=0x15;next[n++]=L'W';next[n++]=L' ';at=end+1u;
        } else {if(n+1u>=capacity)return FALSE;next[n++]=text[at++];}
    }
    next[n]=0;wmemcpy(text,next,n+1u);return mpp_plain_public_text_mode(text,capacity,FALSE);
}
static void dw_trim(WCHAR *text) {
    size_t n=wcslen(text);while(n && text[n-1]==L' ')text[--n]=0;
}
static BOOL dw_public_layout(DlcWarningLayout *l) {
    GuiTreeNode queue[128];unsigned head=0,tail=1;WCHAR text[MPP_PUBLIC_TEXT_LIMIT];
    queue[0]=(GuiTreeNode){l->window,0,0};
    while(head<tail) {
        GuiTreeNode node=queue[head++];uintptr_t children[256],vt=0;uint32_t count=0,flags=0;
        if(!read_exact(node.address,&vt,8) || !read_exact(node.address+0xD8,&flags,4) ||
           !gui_tree_children(node.address,children,&count) || tail+count>128 || (count && node.depth>=24))return FALSE;
        if(vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA && !(flags&(8u|16u)) &&
           ca_widget_text(node.address,text,MPP_PUBLIC_TEXT_LIMIT,FALSE)) {
            dw_trim(text);uintptr_t button=owning_button(node.address,(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA);
            if(button && credits_parent_chain(button,l->context,l->root,TRUE)) {
                BOOL accept=dw_button_binding(l,button,TRUE);
                BOOL cancel=dw_button_binding(l,button,FALSE);
                if(accept && !wcscmp(text,L"OK")){if(l->ok)return FALSE;l->ok=button;l->caption[1]=node.address;}
                else if(cancel && (!wcscmp(text,L"Anuluj") || !wcscmp(text,L"Cancel"))) {
                    if(l->cancel)return FALSE;l->cancel=button;l->caption[0]=node.address;
                }
            } else if(!button) {
                if(!wcscmp(text,L"Problemy z zestawem modów") || !wcscmp(text,L"Playset issues")) {
                    if(l->title)return FALSE;l->title=node.address;
                } else if(!wcscmp(text,L"Pokazuj to ostrzeżenie") || !wcscmp(text,L"Keep showing this warning")) {
                    if(l->option)return FALSE;l->option=node.address;
                } else if(dw_plain_body(text,MPP_PUBLIC_TEXT_LIMIT) &&
                    (!wcscmp(text,L"Występują problemy z zestawem modów. Czy chcesz kontynuować mimo to?") ||
                     !wcscmp(text,L"There are some issues with the playset. Do you want to continue anyway?"))) {
                    if(l->text)return FALSE;l->text=node.address;
                }
            }
        }
        for(unsigned i=0;i<count;++i) {
            uintptr_t parent=0;
            if(!read_exact(children[i]+0xF0,&parent,8) || parent!=node.address)return FALSE;
            for(unsigned j=0;j<tail;++j)if(queue[j].address==children[i])return FALSE;
            queue[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    if(!l->title || !l->text || !l->option || !l->cancel || !l->ok)return FALSE;
    uintptr_t row=0,other=0,children[256];uint32_t count=0,flags=0;
    if(!read_exact(l->ok+0xF0,&row,8) || !read_exact(l->cancel+0xF0,&other,8) || other!=row ||
       !gui_tree_children(row,children,&count) || count!=6 || children[0]!=l->option || children[3]!=l->cancel || children[5]!=l->ok ||
       !ach_vt(children[1],BUTTON_VTABLE_RVA) || !ach_vt(children[4],BUTTON_VTABLE_RVA) ||
       !read_exact(children[4]+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x18u ||
       !dw_button_binding(l,children[4],TRUE))return FALSE;
    l->checkbox=children[1];l->hidden_ok=children[4];
    return credits_parent_chain(l->title,l->context,l->root,TRUE) &&
           credits_parent_chain(l->text,l->context,l->root,TRUE) &&
           credits_parent_chain(l->option,l->context,l->root,TRUE);
}
static BOOL dw_modal_context(const DlcWarningLayout *l) {
    uintptr_t p=0,array=0,again=0;int32_t n=0,repeat=0;
    if(!read_exact(l->context+0x110,&p,8) || p!=l->window ||
       !ach_vector(l->context+0x2C0,32,8,&array,&n) || n!=1 || !read_exact(array,&p,8) || p!=l->window)return FALSE;
    const unsigned counts[]={0x2FC,0x314,0x2E4,0x1CC},focus[]={0x118,0x120},capture[]={0x130,0x148,0x150};
    for(unsigned i=0;i<4;++i){uint32_t count=0;if(!read_exact(l->context+counts[i],&count,4) || count)return FALSE;}
    for(unsigned i=0;i<2;++i)if(!read_exact(l->context+focus[i],&p,8) ||
        (p && p!=l->window && p!=l->cancel && p!=l->ok && p!=l->checkbox))return FALSE;
    for(unsigned i=0;i<3;++i)if(!read_exact(l->context+capture[i],&p,8) || p)return FALSE;
    return ach_vector(l->context+0x2C0,32,8,&again,&repeat) && again==array && repeat==n &&
        read_exact(array,&p,8) && p==l->window;
}
/* GUI layer=confirmation, independently confirmed in PID29264. This is not
 * the ordinary windows_layer used by account/profile forms. */
static BOOL dw_confirmation_layer(uintptr_t layer,uintptr_t context,uintptr_t root) {
    uintptr_t parent=0,owner=0,known=0;
    return ach_vt(layer,WIDGET_VTABLE_RVA) && object_name_is(layer,"confirmation") &&
        read_exact(layer+0xE0,&owner,8) && owner==context && read_exact(layer+0xF0,&parent,8) && parent==root &&
        ach_vt(root,WIDGET_VTABLE_RVA) && object_name_is(root,"_root_") &&
        read_exact(root+0xE0,&owner,8) && owner==context && read_exact(root+0xF0,&parent,8) && !parent &&
        read_exact(context+0xD8,&known,8) && known==root && linked_child(root,layer);
}
static BOOL dw_snapshot_diagnostic(const Menu *menu,uintptr_t window,DlcWarningLayout *out,unsigned *stage) {
    DlcWarningLayout l={0},again={0};DlcModsSnapshot source={0},repeat={0};uint32_t flags=0;
    *stage=1;
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found) || !tool_dialogs_empty(&menu->found) ||
       !dm_snapshot(menu,&source) || !source.open || !dw_model_at(window,&source,&l))return FALSE;
    *stage=2;
    if(!read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4080u ||
       !read_exact(window+0xE0,&l.context,8) || !read_exact(l.context+0xD8,&l.root,8) ||
       !read_exact(window+0xF0,&l.parent,8) || !dw_confirmation_layer(l.parent,l.context,l.root) ||
       !linked_child(l.parent,window) ||
       !credits_parent_chain(window,l.context,l.root,TRUE))return FALSE;
    *stage=3;
    if(!dw_public_layout(&l) || !dw_modal_context(&l))return FALSE;
    *stage=4;
    if(!dm_snapshot(menu,&repeat) || memcmp(&source,&repeat,sizeof(source)) ||
       !dw_model_at(window,&repeat,&again) || again.model!=l.model || again.controller!=l.controller ||
       again.records!=l.records || again.accept!=l.accept || again.decline!=l.decline || again.origin!=l.origin ||
       !gui_roots_match_found(&menu->found))return FALSE;
    *out=l;*stage=0;return TRUE;
}
static BOOL dw_snapshot(const Menu *menu,uintptr_t window,DlcWarningLayout *out) {
    unsigned stage=0;return dw_snapshot_diagnostic(menu,window,out,&stage);
}
static BOOL dw_modal_window(const Menu *menu,uintptr_t context,uintptr_t window) {
    DlcWarningLayout l;return dw_snapshot(menu,window,&l) && l.context==context;
}
static BOOL dw_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    DlcWarningLayout l;return focus && dw_snapshot(menu,surface,&l) &&
        (focus==l.cancel || focus==l.ok || focus==l.checkbox);
}
static BOOL dw_draft(const DlcWarningLayout *l,BOOL guard,unsigned char digest[32]) {
    DmcDocument d={0};return dmc_sources(&l->source,&d) && dap_digest(&d,guard,digest);
}
/* Warning OK has its own native enabled predicate. Save can legitimately
 * warn when CanApply is false. Pin the exact draft and state without turning
 * that Apply predicate into permission for this different callback. */
static BOOL dw_guard(const DlcWarningLayout *l,unsigned char digest[32]) {
    DmcDocument d={0},repeat={0};DapState state={0},again={0};
    unsigned char a[32]={0},b[32]={0};HCRYPTPROV provider=0;HCRYPTHASH hash=0;DWORD size=32;BOOL ok=FALSE;
    SecureZeroMemory(digest,32);
    if(!dmc_sources(&l->source,&d) || !dap_state(&d,&state) || state.busy || !dap_digest(&d,FALSE,a) ||
       !dmc_sources(&l->source,&repeat) || !dap_state(&repeat,&again) || memcmp(&state,&again,sizeof(state)) ||
       d.id!=repeat.id || d.playset!=repeat.playset || d.backend_playset!=repeat.backend_playset ||
       !dap_digest(&repeat,FALSE,b) || memcmp(a,b,32))goto done;
    if(!CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) || !CryptHashData(hash,a,32,0) ||
       !CryptHashData(hash,(BYTE *)&d.id,sizeof(d.id),0) ||
       !CryptHashData(hash,(BYTE *)&state,sizeof(state),0))goto done;
    ok=CryptGetHashParam(hash,HP_HASHVAL,digest,&size,0) && size==32;
done:
    SecureZeroMemory(a,32);SecureZeroMemory(b,32);if(!ok)SecureZeroMemory(digest,32);
    if(hash)CryptDestroyHash(hash);if(provider)CryptReleaseContext(provider,0);return ok;
}
static BOOL dw_format(const DlcWarningLayout *l,unsigned item,WCHAR text[MAX_TESTER_SPEECH]) {
    WCHAR caption[MPP_PUBLIC_TEXT_LIMIT];uintptr_t at=item==DW_TITLE?l->title:item==DW_BODY?l->text:
        item==DW_OPTION?l->option:item==DW_CANCEL?l->caption[0]:item==DW_ACCEPT?l->caption[1]:0;
    if(!at || !ca_widget_text(at,caption,MPP_PUBLIC_TEXT_LIMIT,FALSE))return FALSE;dw_trim(caption);
    if(item==DW_BODY){if(!dw_plain_body(caption,MPP_PUBLIC_TEXT_LIMIT))return FALSE;wcscpy(text,caption);}
    else if(item==DW_OPTION)_snwprintf(text,MAX_TESTER_SPEECH,L"%ls. Opcja odczytowa; zmiana tego ustawienia nie jest jeszcze obsługiwana.",caption);
    else if(item==DW_ACCEPT)_snwprintf(text,MAX_TESTER_SPEECH,L"%ls. Przycisk. Kontynuuje %ls mimo ostrzeżenia. Wymaga drugiego Entera.",caption,l->origin==DW_SAVE?L"zapis zestawów":L"Zastosuj i przeładowanie zasobów");
    else if(item==DW_CANCEL)_snwprintf(text,MAX_TESTER_SPEECH,L"%ls. Przycisk. Enter lub Escape zamyka ostrzeżenie bez kontynuowania operacji.",caption);
    else _snwprintf(text,MAX_TESTER_SPEECH,L"%ls. Ostrzeżenie przed %ls.",caption,l->origin==DW_SAVE?L"zapisem zestawów":L"Zastosuj");
    text[MAX_TESTER_SPEECH-1]=0;return TRUE;
}
#endif
