/* Applied public button text. Caller supplies an admitted button and owner;
 * this contract proves identity, never visibility or action permission. */
typedef enum PublicCaptionResult {
    PBC_OK, PBC_ARGUMENT, PBC_TYPE, PBC_POINTER, PBC_PARENT,
    PBC_CONTEXT, PBC_OWNER, PBC_TEXT, PBC_CHANGED
} PublicCaptionResult;
typedef struct PublicCaptionBinding {
    uintptr_t button,text,owner,context;
    Link chain[32]; unsigned depth;
} PublicCaptionBinding;
static BOOL public_caption_equal(const PublicCaptionBinding *a,const PublicCaptionBinding *b) {
    return a->button==b->button && a->text==b->text && a->owner==b->owner && a->context==b->context &&
        a->depth && a->depth<=32u && a->depth==b->depth &&
        !memcmp(a->chain,b->chain,a->depth*sizeof(Link));
}
static PublicCaptionResult public_caption_snapshot(uintptr_t button,uintptr_t owner,
                                                    PublicCaptionBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt,text,parent,context,at;
    PublicCaptionBinding value={0};
    if(!out)return PBC_ARGUMENT;
    ZeroMemory(out,sizeof(*out));
    if(!button || !owner || button==owner)return PBC_ARGUMENT;
    if(!read_exact(button,&vt,8) || vt!=base+BUTTON_VTABLE_RVA)return PBC_TYPE;
    if(!read_exact(button+0x908,&text,8) || text<0x10000u ||
       text>0x00007FFFFFFFFFFFULL || text==button)return PBC_POINTER;
    if(!read_exact(text,&vt,8) || vt!=base+TEXT_VTABLE_RVA)return PBC_TYPE;
    if(!read_exact(text+0xF0,&parent,8) || parent!=button ||
       !linked_child(button,text))return PBC_PARENT;
    if(!read_exact(button+0xE0,&context,8) || !context)return PBC_CONTEXT;
    value.button=button;value.text=text;value.owner=owner;value.context=context;
    at=text;
    for(unsigned i=0;i<32u;++i) {
        uintptr_t current_context;Link *link=&value.chain[i];
        for(unsigned j=0;j<i;++j)if(value.chain[j].address==at)return PBC_OWNER;
        link->address=at;
        if(!read_exact(at,&link->vtable,8) || !link->vtable ||
           !read_exact(at+0xF0,&link->parent,8))return PBC_OWNER;
        if(!read_exact(at+0xE0,&current_context,8) || current_context!=context)return PBC_CONTEXT;
        if(at==owner) {value.depth=i+1u;*out=value;return PBC_OK;}
        if(!link->parent || !linked_child(link->parent,at))return PBC_PARENT;
        at=link->parent;
    }
    return PBC_OWNER;
}
static PublicCaptionResult public_caption_text(uintptr_t text,WCHAR out[64]) {
    char bytes[253],repeat[253];unsigned length=0;WCHAR value[64]={0};
    ZeroMemory(out,64u*sizeof(*out));
    if(!pdx_read_utf8(text+0x3C8,bytes,repeat,252u,&length) || !length ||
       MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,value,64)<=0)return PBC_TEXT;
    BOOL content=FALSE;
    for(unsigned i=0;value[i];++i) {
        if(value[i]<L' ' || value[i]==0x7f)return PBC_TEXT;
        if(value[i]!=L' ')content=TRUE;
    }
    if(!content)return PBC_TEXT;
    memcpy(out,value,sizeof(value));return PBC_OK;
}
static PublicCaptionResult public_caption_read(const PublicCaptionBinding *saved,WCHAR out[64]) {
    PublicCaptionBinding first,after;WCHAR value[64],repeat[64];PublicCaptionResult result;
    if(!out)return PBC_ARGUMENT;
    ZeroMemory(out,64u*sizeof(*out));
    if(!saved || !saved->depth || saved->depth>32u)return PBC_ARGUMENT;
    result=public_caption_snapshot(saved->button,saved->owner,&first);
    if(result!=PBC_OK)return result;
    if(!public_caption_equal(saved,&first))return PBC_CHANGED;
    result=public_caption_text(first.text,value);if(result!=PBC_OK)return result;
    result=public_caption_text(first.text,repeat);if(result!=PBC_OK)return result;
    if(wcscmp(value,repeat))return PBC_CHANGED;
    result=public_caption_snapshot(saved->button,saved->owner,&after);
    if(result!=PBC_OK)return result;
    if(!public_caption_equal(&first,&after))return PBC_CHANGED;
    memcpy(out,value,sizeof(value));return PBC_OK;
}
static PublicCaptionResult public_caption_bind(uintptr_t button,uintptr_t owner,
                                                PublicCaptionBinding *out,WCHAR label[64]) {
    PublicCaptionBinding value;PublicCaptionResult result;
    if(!out || !label)return PBC_ARGUMENT;
    ZeroMemory(out,sizeof(*out));ZeroMemory(label,64u*sizeof(*label));
    result=public_caption_snapshot(button,owner,&value);if(result!=PBC_OK)return result;
    result=public_caption_read(&value,label);if(result!=PBC_OK)return result;
    *out=value;return PBC_OK;
}
