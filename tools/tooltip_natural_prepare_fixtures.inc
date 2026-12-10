/* Include after the existing Fixture/setup/setup_extra helpers and invoke
 * test_tooltip_natural_prepare(&count,&failures). Only Init/Base/Destroy are
 * fixture functions. All source, definition, cache, extra and plain-reference
 * proofs use production code and own-process RPM. No native game call runs. */
#include "../native/tooltip_natural_prepare.inc"

typedef enum TnpFixtureMode {TNPF_CUSTOM,TNPF_PLAIN,TNPF_ABSENT} TnpFixtureMode;
typedef struct TnpFixture {
    Fixture common;
    TteSource source;
    TteOps ops;
    unsigned char plain_ref[0x30];
    uintptr_t expected_vtable,expected_definition,expected_text_ref;
    TteData *local_data;
    TnpFixtureMode mode;
    unsigned inits,bases,destroys,plain_reads,errors;
    BOOL initialized,lose_after_init,lose_after_base,lose_after_destroy;
    BOOL change_cache_on_destroy,change_plain_on_destroy;
} TnpFixture;
static TnpFixture *tnpf_active;

static BOOL tnpf_source_current(void *opaque,const TteSource *source) {
    TnpFixture *f=opaque;uintptr_t vt=0,context=0,definition=0,plain=0;
    return f && f->common.fresh && source && source->source==(uintptr_t)f->common.source &&
           source->context==(uintptr_t)f->common.context && source->generation==17u &&
           read_exact(source->source,&vt,8) && vt==f->expected_vtable &&
           read_exact(source->source+0xE0,&context,8) && context==source->context &&
           read_exact(source->source+0x1D8,&definition,8) && definition==f->expected_definition &&
           read_exact(source->source+0x1D0,&plain,8) && plain==f->expected_text_ref;
}
static BOOL tnpf_hwnd(void *opaque) {return ((TnpFixture *)opaque)->common.hwnd;}
static BOOL tnpf_prefab_bound(void *opaque,const TteSource *source,uintptr_t prefab) {
    TnpFixture *f=opaque;
    return f->common.bound && prefab==(uintptr_t)f->common.root &&
           tnpf_source_current(opaque,source) && tte_root_prefab_bound(source,prefab);
}
static BOOL tnpf_plain_read(void *opaque,uintptr_t ref,WCHAR *out,unsigned capacity) {
    TnpFixture *f=opaque;char text[64]={0};BOOL result=FALSE;
    ++f->plain_reads;
    if(ref==(uintptr_t)f->plain_ref && out && capacity &&
       tte_cstring_utf8(ref+0x10,text,sizeof(text)))
        result=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,-1,out,(int)capacity)>0;
    SecureZeroMemory(text,sizeof(text));return result;
}
static void tnpf_plain_value(TnpFixture *f,const char *text) {
    size_t length=strlen(text);
    if(length>14u) {++f->errors;return;}
    ZeroMemory(f->plain_ref+0x10,16);memcpy(f->plain_ref+0x10,text,length);
    f->plain_ref[0x1F]=(unsigned char)length;
}
static void tnpf_setup(TnpFixture *f,TnpFixtureMode mode) {
    ZeroMemory(f,sizeof(*f));setup(&f->common);setup_extra(&f->common);
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    f->mode=mode;f->expected_vtable=base+TEXT_VTABLE_RVA;
    ptr(f->common.source,0,f->expected_vtable);
    ptr(f->common.source,0xE0,(uintptr_t)f->common.context);
    /* A new custom cache may have requested/effective visibility still
     * pending. Preparation must not demand the later root18 proof. */
    u32(f->common.root,0xD8,0x4000u);
    ptr(f->common.definition,0x58,0);
    if(mode!=TNPF_CUSTOM)ptr(f->common.source,0x1D8,0);
    if(mode==TNPF_PLAIN) {
        ptr(f->common.source,0x1D0,(uintptr_t)f->plain_ref);
        tnpf_plain_value(f,"Plain tooltip");
    }
    f->expected_definition=mode==TNPF_CUSTOM?(uintptr_t)f->common.definition:0;
    f->expected_text_ref=mode==TNPF_PLAIN?(uintptr_t)f->plain_ref:0;
    f->source.source=(uintptr_t)f->common.source;f->source.context=(uintptr_t)f->common.context;
    f->source.generation=17u;
    f->ops.hwnd_thread=tnpf_hwnd;f->ops.native_verified=tnpf_hwnd;
    f->ops.source_current=tnpf_source_current;f->ops.prefab_bound=tnpf_prefab_bound;
    f->ops.text_ref_read=tnpf_plain_read;f->ops.opaque=f;
    tnpf_active=f;
}
static TteData *tnpf_init(TteData *data) {
    TnpFixture *f=tnpf_active;++f->inits;
    if(f->initialized || !data)++f->errors;
    f->initialized=TRUE;f->local_data=data;ZeroMemory(data,sizeof(*data));
    if(f->lose_after_init)f->common.fresh=FALSE;
    return data;
}
static void tnpf_base(uintptr_t source,TteEvent *event) {
    TnpFixture *f=tnpf_active;++f->bases;
    if(!f->initialized || source!=f->source.source || !event || event->type!=0x1Du ||
       event->control[2]!=1u || event->data!=(uintptr_t)f->local_data) {
        ++f->errors;return;
    }
    TteData *data=(TteData *)event->data;
    data->callback=(uintptr_t)f->common.extra_ref;
    if(f->mode==TNPF_CUSTOM) {
        ptr(f->common.definition,0x58,(uintptr_t)f->common.root);
        data->widget=(uintptr_t)f->common.root;
    } else if(f->mode==TNPF_PLAIN)data->text=(uintptr_t)f->plain_ref;
    if(f->lose_after_base)f->common.fresh=FALSE;
}
static void tnpf_destroy(TteData *data) {
    TnpFixture *f=tnpf_active;++f->destroys;
    if(!f->initialized || data!=f->local_data)++f->errors;
    f->initialized=FALSE;
    if(f->change_cache_on_destroy)
        ptr(f->common.definition,0x58,(uintptr_t)f->common.text);
    if(f->change_plain_on_destroy)tnpf_plain_value(f,"Changed");
    if(f->lose_after_destroy)f->common.fresh=FALSE;
    /* Any copied custom/plain result must survive destruction of the local
     * request object rather than read its fields after this boundary. */
    memset(data,0xA5,sizeof(*data));
}
static const TnpRootApi tnpf_api={tnpf_init,tnpf_base,tnpf_destroy};

static void test_tooltip_natural_prepare(unsigned *checked,unsigned *failed) {
    TnpFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));
    TteDocument *plain=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*plain));
    TnpPrepared prepared={0},zero={0};
#define TNP_CHECK(c) do{++*checked;if(!(c)){++*failed;fprintf(stderr,"FAIL natural_prepare line%d\n",__LINE__);}}while(0)
    TNP_CHECK(f && plain);if(!f || !plain)goto done;
    tnpf_setup(f,TNPF_CUSTOM);
    TNP_CHECK(tnp_root_prepare_with_api_hwnd(&f->ops,&f->source,&tnpf_api,&prepared,plain)==TTE_OK);
    TNP_CHECK(f->inits==1u && f->bases==1u && f->destroys==1u && !f->initialized && !f->errors);
    TNP_CHECK(prepared.custom && prepared.source.source==f->source.source &&
        prepared.source.context==f->source.context && prepared.source.generation==17u &&
        prepared.prefab==(uintptr_t)f->common.root && prepared.cache_key==(uintptr_t)f->common.definition &&
        prepared.extra.ref==(uintptr_t)f->common.extra_ref && !plain->loaded && !plain->length &&
        !prepared.source.actual_text && !prepared.source.owned_cache && !prepared.source.game_info);
    TNP_CHECK(!(f->common.root[0xD8]&0x18u) && tnp_root_cache_current(&prepared));
    /* Same prefab under a replacement definition is insufficient ownership. */
    ptr(f->common.foreign_definition,0x58,prepared.prefab);
    ptr(f->common.source,0x1D8,(uintptr_t)f->common.foreign_definition);
    TNP_CHECK(tte_root_prefab_bound(&prepared.source,prepared.prefab) && !tnp_root_cache_current(&prepared));
    ptr(f->common.source,0x1D8,(uintptr_t)f->common.definition);
    TNP_CHECK(tnp_root_cache_current(&prepared));
    ptr(f->common.definition,0x58,(uintptr_t)f->common.text);
    TNP_CHECK(!tnp_root_cache_current(&prepared));

    /* Source loss before Base, during Base and during Destroy all preserve
     * the one local destructor obligation and publish no partial result. */
    for(unsigned at=0;at<3u;++at) {
        tnpf_setup(f,TNPF_CUSTOM);
        f->lose_after_init=at==0u;f->lose_after_base=at==1u;f->lose_after_destroy=at==2u;
        memset(&prepared,0xA5,sizeof(prepared));
        TNP_CHECK(tnp_root_prepare_with_api_hwnd(&f->ops,&f->source,&tnpf_api,&prepared,plain)==TTE_STALE);
        TNP_CHECK(f->inits==1u && f->bases==(at?1u:0u) && f->destroys==1u &&
            !f->initialized && !f->errors && !memcmp(&prepared,&zero,sizeof(zero)) && !plain->loaded);
    }
    tnpf_setup(f,TNPF_CUSTOM);f->ops.prefab_bound=NULL;
    TNP_CHECK(tnp_root_prepare_with_api_hwnd(&f->ops,&f->source,&tnpf_api,&prepared,plain)==TTE_UNCONFIRMED &&
        f->inits==1u && f->bases==1u && f->destroys==1u && !f->errors && !prepared.custom && !plain->loaded);
    tnpf_setup(f,TNPF_CUSTOM);f->change_cache_on_destroy=TRUE;
    TNP_CHECK(tnp_root_prepare_with_api_hwnd(&f->ops,&f->source,&tnpf_api,&prepared,plain)==TTE_STALE &&
        f->destroys==1u && !f->errors && !memcmp(&prepared,&zero,sizeof(zero)) && !plain->loaded);

    tnpf_setup(f,TNPF_PLAIN);
    TNP_CHECK(tnp_root_prepare_with_api_hwnd(&f->ops,&f->source,&tnpf_api,&prepared,plain)==TTE_OK);
    TNP_CHECK(!prepared.custom && !prepared.prefab && !prepared.cache_key && plain->loaded &&
        plain->text_ref==(uintptr_t)f->plain_ref && !wcscmp(plain->raw,L"Plain tooltip") &&
        plain->extra_proved && plain->segment_count==1u && plain->segment[0].widget==f->source.source &&
        f->plain_reads>=2u && f->destroys==1u && !f->errors);
    TNP_CHECK(tte_document_current(&f->ops,plain));
    tnpf_setup(f,TNPF_PLAIN);f->change_plain_on_destroy=TRUE;
    TNP_CHECK(tnp_root_prepare_with_api_hwnd(&f->ops,&f->source,&tnpf_api,&prepared,plain)==TTE_STALE &&
        f->destroys==1u && !f->errors && !plain->loaded && !memcmp(&prepared,&zero,sizeof(zero)));
    tnpf_setup(f,TNPF_ABSENT);
    TNP_CHECK(tnp_root_prepare_with_api_hwnd(&f->ops,&f->source,&tnpf_api,&prepared,plain)==TTE_NO_TOOLTIP &&
        f->inits==1u && f->bases==1u && f->destroys==1u && !f->errors &&
        !plain->loaded && !memcmp(&prepared,&zero,sizeof(zero)));

    /* Unknown source callback and active native candidate fail before Init. */
    tnpf_setup(f,TNPF_CUSTOM);
    ptr(f->common.extra_widget_functor,8,(uintptr_t)GetModuleHandleW(NULL)+0xE8E850u);
    TNP_CHECK(tnp_root_prepare_with_api_hwnd(&f->ops,&f->source,&tnpf_api,&prepared,plain)==TTE_UNCONFIRMED &&
        !f->inits && !f->bases && !f->destroys && !f->errors);
    tnpf_setup(f,TNPF_CUSTOM);u32(f->common.context,0x1CC,1);
    TNP_CHECK(tnp_root_prepare_with_api_hwnd(&f->ops,&f->source,&tnpf_api,&prepared,plain)==TTE_UNCONFIRMED &&
        !f->inits && !f->bases && !f->destroys && !f->errors);
done:
    tnpf_active=NULL;
    if(plain) {SecureZeroMemory(plain,sizeof(*plain));HeapFree(GetProcessHeap(),0,plain);}
    if(f) {SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);}
#undef TNP_CHECK
}
