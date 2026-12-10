/* Actual root preparation and pure classification with substituted native
 * Init/Base/Destroy only. No EU5, native callbacks, hooks, mouse or NVDA. */
#define main root_absent_fixture_previous_main
#include "tooltip_engine_selftest.c"
#undef main
#include "../native/tooltip_natural_prepare.inc"
#include "../native/tooltip_document.c"
static Fixture *active;
static unsigned initializations,requests,destructions,violations,variant;
static TteData *own_init(TteData *out) {++initializations;ZeroMemory(out,sizeof(*out));return out;}
static void own_destroy(TteData *out) {++destructions;SecureZeroMemory(out,sizeof(*out));}
static void own_base(uintptr_t source,TteEvent *event) {
    ++requests;if(source!=(uintptr_t)active->source || event->type!=0x1Du || !event->control[2] || !event->data)++violations;
    TteData *data=(TteData *)event->data;
    event->control[2]=0; /* The exact no-own-content branch of Base. */
    if(variant==1u)event->control[2]=1;
    if(variant==2u)data->callback=(uintptr_t)active->root; /* Foreign callback. */
    if(variant==3u)ptr(active->source,0x1D8,(uintptr_t)active->definition);
    if(variant==4u)active->fresh=FALSE;
    if(variant==5u)ptr(active->extra_text_functor,8,(uintptr_t)GetModuleHandleW(NULL)+0xE8E851u);
}
static unsigned total,failures;
#define RCHECK(x) do {++total;if(!(x)){++failures;printf("FAIL root_absent line=%u: %s\n",(unsigned)__LINE__,#x);}}while(0)
static void fresh(Fixture *f) {
    setup(f);setup_extra(f);active=f;variant=0;
    ptr(f->source,0,(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA);
    ptr(f->source,0xE0,(uintptr_t)f->context);u32(f->source,0xD8,0x4020u);ptr(f->source,0x1D8,0);
    initializations=requests=destructions=violations=0;
}
int main(void) {
    Fixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));
    TteDocument *document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*document));
    TtDocument *parsed=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*parsed));
    if(!f || !document || !parsed)return 1;
    TnpRootApi api={own_init,own_base,own_destroy};TnpPrepared prepared={0};TteSource source={0};TteOps ops={0};
    source.source=(uintptr_t)f->source;source.context=(uintptr_t)f->context;source.generation=1;
    ops.opaque=f;ops.hwnd_thread=hwnd;ops.native_verified=verified;ops.source_current=current;ops.text_read=text;
    fresh(f);RCHECK(tnp_root_prepare_with_api_hwnd(&ops,&source,&api,&prepared,document)==TTE_NO_TOOLTIP);
    RCHECK(initializations==1 && requests==1 && destructions==1 && !violations && !document->loaded && !prepared.custom);
    RCHECK(tte_text_source_document(&ops,&source,document)==TTE_OK);
    RCHECK(tt_document_parse(parsed,document->raw,TTE_RAW_LIMIT)==TT_OK && parsed->link_count==1);
    RCHECK(tte_document_current(&ops,document));f->fresh=FALSE;RCHECK(!tte_document_current(&ops,document));
    for(unsigned failure=1;failure<=5u;++failure) {
        fresh(f);variant=failure;TteResult result=tnp_root_prepare_with_api_hwnd(&ops,&source,&api,&prepared,document);
        RCHECK(result==(failure<=2u?TTE_UNCONFIRMED:TTE_STALE));
        RCHECK(!document->loaded && !prepared.custom && initializations==1 && requests==1 && destructions==1 && !violations);
    }
    fresh(f);ptr(f->source,0x1D8,(uintptr_t)f->definition);
    RCHECK(tnp_root_prepare_with_api_hwnd(&ops,&source,&api,&prepared,document)==TTE_UNCONFIRMED);
    RCHECK(requests==1 && destructions==1 && !document->loaded);
    fresh(f);f->hwnd=FALSE;RCHECK(tnp_root_prepare_with_api_hwnd(&ops,&source,&api,&prepared,document)==TTE_UNCONFIRMED);
    RCHECK(!initializations && !requests && !destructions);
    fresh(f);u32(f->context,0x1CC,1u);
    RCHECK(tnp_root_prepare_with_api_hwnd(&ops,&source,&api,&prepared,document)==TTE_UNCONFIRMED);
    RCHECK(!initializations && !requests && !destructions);
    fresh(f);TteExtraBinding extra={0};RCHECK(tte_extra_binding_sample(source.source,&extra) && extra.ref);
    TteData data={0};TteEvent event={0};event.type=0x1D;event.data=(uintptr_t)&data;
    RCHECK(tte_root_kind(&data,&extra)==TTE_ROOT_UNCONFIRMED);
    RCHECK(tte_root_event_kind(&data,&extra,&event)==TTE_ROOT_ABSENT);
    for(unsigned failure=0;failure<6u;++failure) {
        TteData changed=data;TteEvent altered=event;
        if(failure==0)altered.type=0x1C;if(failure==1)altered.control[2]=1;
        if(failure==2)altered.data=0;if(failure==3)changed.text=(uintptr_t)f->text;
        if(failure==4)changed.widget=(uintptr_t)f->root;if(failure==5)changed.callback=(uintptr_t)f->root;
        if(failure>=3u)altered.data=(uintptr_t)&changed;
        RCHECK(tte_root_event_kind(&changed,&extra,&altered)==TTE_ROOT_UNCONFIRMED);
    }
    ptr(f->extra_text_functor,8,(uintptr_t)GetModuleHandleW(NULL)+0xE8E851u);
    extra.text_function++;RCHECK(tte_root_event_kind(&data,&extra,&event)==TTE_ROOT_UNCONFIRMED);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    SecureZeroMemory(document,sizeof(*document));HeapFree(GetProcessHeap(),0,document);
    SecureZeroMemory(parsed,sizeof(*parsed));HeapFree(GetProcessHeap(),0,parsed);
    printf("root_absent checks=%u failures=%u\n",total,failures);return failures?1:0;
}
