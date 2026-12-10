/* Include after tooltip_natural_prepare_fixtures.inc, before main; call
 * test_tooltip_natural_nested_prepare(&count,&failures). The harness forwards
 * read_exact's exact module metadata reads to tnpnf_module_read (declared
 * before read_exact). All source/cache/models/owners remain real own-process
 * RPM. Only native constructors/builder/binders/destructors are substituted.
 * No native callback, expression updater, Show or Hide is executed. */
#include "../native/tooltip_natural_nested_prepare.inc"

typedef struct TnpNestedFixture {
    Fixture common;
    unsigned char manager[0xA0],functor[16],child[0x300],supply[0x108],wrapper[0x30];
    unsigned char properties[0x60],typed[16],models[3][64],record[0x38],config[0x100];
    uintptr_t registry[1],owner_row[1];
    TteSource parent;TteOps ops;TteData *data;
    unsigned inits,destroys,vectors,builds,request_destroys,allocations,frees;
    unsigned info_binds,factories,removes,links,errors;
    unsigned boundary_runs,boundary_samples;
    BOOL initialized,lose_after_build,lose_after_factory,incomplete_factory;
    BOOL boundary_active,boundary_mutate,expect_remove;
} TnpNestedFixture;
static TnpNestedFixture *tnpnf_active;
static const char tnpnf_header[]="TYPE,42|OtherType,17,override";

/* These three measured globals are the complete additional EXE seam. Game
 * model IDs are provided by the harness's existing scoped root_test_ids. */
static BOOL tnpnf_module_read(uintptr_t at,void *out,SIZE_T bytes) {
    TnpNestedFixture *f=tnpnf_active;uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!f)return FALSE;
    if(at==base+TTE_RVA_INFO_TYPE && bytes==4u) {
        uint32_t type=211u;memcpy(out,&type,4);return TRUE;
    }
    if(at==base+0x838B218u && bytes==8u) {
        uintptr_t config=(uintptr_t)f->config;memcpy(out,&config,8);return TRUE;
    }
    if(at==base+0x65216A0u && bytes==16u) {ZeroMemory(out,16);return TRUE;}
    return FALSE;
}
static BOOL tnpnf_source_current(void *opaque,const TteSource *source) {
    TnpNestedFixture *f=opaque;uintptr_t vt=0,context=0,definition=0;
    return f->common.fresh && source && !memcmp(source,&f->parent,sizeof(*source)) &&
        read_exact(source->source,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA &&
        read_exact(source->source+0xE0,&context,8) && context==source->context &&
        read_exact(source->source+0x1D8,&definition,8) && definition==(uintptr_t)f->common.definition &&
        tte_root_prefab_bound(source,(uintptr_t)f->common.root);
}
static BOOL tnpnf_hwnd(void *opaque) {return ((TnpNestedFixture *)opaque)->common.hwnd;}
static BOOL tnpnf_link_current(void *opaque,const TteSource *source,uintptr_t text,const char *header) {
    TnpNestedFixture *f=opaque;uintptr_t vt=0,context=0,parent=0;++f->links;
    if(!source || memcmp(source,&f->parent,sizeof(*source)) ||
       text!=(uintptr_t)f->common.text || !header || strcmp(header,tnpnf_header)) {
        ++f->errors;return FALSE;
    }
    return tnpnf_source_current(f,source) && read_exact(text,&vt,8) &&
        vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA &&
        read_exact(text+0xE0,&context,8) && context==source->context &&
        read_exact(text+0xF0,&parent,8) && parent==(uintptr_t)f->common.root &&
        f->common.child[0]==text;
}
/* Synthetic pure runner: both samples must pass. The mutation is in an
 * actual reciprocal link used by the production boundary, not a fake proof.
 * This tests the seam; the real dependency scope is tested by its owner. */
static BOOL tnpnf_read_boundary(void *opaque,TteReadBoundarySample sample,void *sample_context) {
    TnpNestedFixture *f=opaque;
    if(f->boundary_active || !sample) {++f->errors;return FALSE;}
    ++f->boundary_runs;f->boundary_active=TRUE;
    BOOL first=sample(sample_context);++f->boundary_samples;
    if(f->boundary_mutate) {f->common.child[0]=0;f->boundary_mutate=FALSE;}
    BOOL second=sample(sample_context);++f->boundary_samples;
    f->boundary_active=FALSE;return first && second;
}
static void tnpnf_native_outside(void) {
    if(tnpnf_active->boundary_active)++tnpnf_active->errors;
}
static void tnpnf_setup(TnpNestedFixture *f) {
    ZeroMemory(f,sizeof(*f));setup(&f->common);setup_extra(&f->common);
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),context=(uintptr_t)f->common.context;
    /* Only this fixture's private depth is reset; no native allocation exists
     * in the substituted boundary, and all its storage remains in f. */
    ZeroMemory(&tte_cache_pool[1],sizeof(tte_cache_pool[1]));
    ZeroMemory(&tnp_nested_ledger[1],sizeof(tnp_nested_ledger[1]));
    ptr(f->common.source,0,base+TEXT_VTABLE_RVA);ptr(f->common.source,0xE0,context);
    memcpy(f->common.text+0x1B0,f->common.source+0x1B0,17);
    ptr(f->common.context,0x260,(uintptr_t)f->common.manager_callback);
    u32(f->common.context,0x268,1);u32(f->common.context,0x26C,1);
    ptr(f->common.manager_callback,0,(uintptr_t)f->manager);
    ptr(f->common.manager_callback,0x40,(uintptr_t)f->functor);
    ptr(f->functor,0,base+TTE_VT_NESTED_FUNCTOR);ptr(f->functor,8,(uintptr_t)f->manager);
    ptr(f->manager,0,base+TTE_VT_EU5_MANAGER);ptr(f->manager,0x88,(uintptr_t)&f->common.info);
    ptr(f->manager,0x10,(uintptr_t)f->registry);u32(f->manager,0x18,1);u32(f->manager,0x1C,1);
    ptr(f->child,0,base+0x6315CE8u);ptr(f->child,0xE0,context);
    ptr(f->child,0xE8,(uintptr_t)f->supply);u32(f->child,0xD8,0x4000u);
    ptr(f->child,0x1B0,(uintptr_t)f->properties);u32(f->child,0x1B8,1);u32(f->child,0x1BC,1);
    f->properties[4]=1;ptr(f->properties,8,base+TTE_RVA_TYPED_ANY);
    ptr(f->properties,0x10,(uintptr_t)f->typed);u32(f->properties,0x18,1);u32(f->properties,0x1C,1);
    ptr(f->properties,0x20,base+TTE_RVA_ALLOCATOR);u32(f->typed,0,77u);
    ptr(f->typed,8,(uintptr_t)f->common.info_model);
    ptr(f->supply,0x90,(uintptr_t)f->models);u32(f->supply,0x98,3);
    ptr(f->wrapper,0,base+TTE_VT_TYPED_WRAPPER);ptr(f->wrapper,0x28,(uintptr_t)f->child);
    f->parent.source=(uintptr_t)f->common.source;f->parent.context=context;
    f->parent.generation=17u;f->parent.boundary=(uintptr_t)f->common.root;
    f->parent.pin[0]=123u;f->parent.pin[7]=456u;
    f->ops.source_current=tnpnf_source_current;f->ops.link_current=tnpnf_link_current;
    f->ops.hwnd_thread=tnpnf_hwnd;f->ops.native_verified=tnpnf_hwnd;f->ops.opaque=f;
    f->ops.read_boundary=tnpnf_read_boundary;
    root_test_ids=TRUE;tnpnf_active=f;
}
static TteData *tnpnf_init(TteData *data) {
    tnpnf_native_outside();
    TnpNestedFixture *f=tnpnf_active;++f->inits;
    if(f->initialized || !data)++f->errors;
    f->initialized=TRUE;f->data=data;ZeroMemory(data,sizeof(*data));return data;
}
static void tnpnf_destroy(TteData *data) {
    tnpnf_native_outside();
    TnpNestedFixture *f=tnpnf_active;++f->destroys;
    if(!f->initialized || data!=f->data)++f->errors;
    f->initialized=FALSE;memset(data,0xA5,sizeof(*data));
}
static void tnpnf_vector_init(void *vector) {
    tnpnf_native_outside();
    ++tnpnf_active->vectors;ZeroMemory(vector,sizeof(TteVector));
}
static void tnpnf_string_assign(void *out,const char *text,int32_t length) {
    tnpnf_native_outside();
    TnpNestedFixture *f=tnpnf_active;ZeroMemory(out,16);
    if(length<0 || !text) {++f->errors;return;}
    if(length<=14) {memcpy(out,text,(SIZE_T)length);((unsigned char *)out)[15]=(unsigned char)length;}
    else {
        uintptr_t bytes=(uintptr_t)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,(SIZE_T)length+1u);
        if(!bytes) {++f->errors;return;}
        ++f->allocations;memcpy((void *)bytes,text,(SIZE_T)length);
        ptr(out,0,bytes);u32(out,8,(uint32_t)length);u32(out,12,0x80000000u|(uint32_t)length);
    }
}
static void tnpnf_string_free(uintptr_t at) {
    tnpnf_native_outside();
    if(at) {++tnpnf_active->frees;HeapFree(GetProcessHeap(),0,(void *)at);}
}
static void tnpnf_request_destroy(void *request) {
    tnpnf_native_outside();
    TnpNestedFixture *f=tnpnf_active;++f->request_destroys;
    for(unsigned offset=0x10;offset<=0x70;offset+=0x10) {
        unsigned char *string=(unsigned char *)request+offset;
        if((signed char)string[15]<0) {uintptr_t bytes=0;memcpy(&bytes,string,8);tnpnf_string_free(bytes);}
    }
    memset(request,0xA5,0xD8);
}
static unsigned char tnpnf_build(uintptr_t builder,void *request,const void *header) {
    tnpnf_native_outside();
    TnpNestedFixture *f=tnpnf_active;TteCachePool *pool=&tte_cache_pool[1];
    uintptr_t text=0,event=0,cache=0;char value[128]={0};++f->builds;
    memcpy(&text,request,8);memcpy(&event,(unsigned char *)request+8,8);memcpy(&cache,(void *)(builder+0x28),8);
    TteEvent *ev=(TteEvent *)event;
    if(builder!=(uintptr_t)pool->builder || cache!=(uintptr_t)&pool->vector || !pool->quarantined ||
       text!=(uintptr_t)f->common.text || !f->initialized || !ev || ev->type!=0x1Du ||
       ev->control[2]!=1u || ev->control[4]!=1u || ev->data!=(uintptr_t)f->data ||
       !tte_cstring_utf8((uintptr_t)header,value,sizeof(value)) || strcmp(value,tnpnf_header))++f->errors;
    pool->row[0][0]=text;pool->row[0][1]=(uintptr_t)f->wrapper;pool->vector.count=1;
    f->data->widget=(uintptr_t)f->child;f->data->callback=(uintptr_t)f->common.extra_ref;
    if(f->lose_after_build)f->common.fresh=FALSE;
    SecureZeroMemory(value,sizeof(value));return 1u;
}
static void tnpnf_model(TnpNestedFixture *f,unsigned index,uint32_t type,uintptr_t pointer) {
    ZeroMemory(f->models[index],64);ptr(f->models[index],0,pointer);
    f->models[index][0x30]=1u;f->models[index][0x3C]=1u;u32(f->models[index],0x38,type);
}
static void tnpnf_info_bind(uintptr_t prefab,uintptr_t info,unsigned char event) {
    tnpnf_native_outside();
    TnpNestedFixture *f=tnpnf_active;++f->info_binds;
    if(prefab!=(uintptr_t)f->child || info!=(uintptr_t)&f->common.info || event)++f->errors;
    tnpnf_model(f,0,211u,info);u32(f->supply,0x9C,1);
}
static void tnpnf_remove(uintptr_t owner,uintptr_t prefab) {
    tnpnf_native_outside();
    TnpNestedFixture *f=tnpnf_active;++f->removes;
    if(!f->expect_remove || owner!=(uintptr_t)tte_cache_pool[1].owner || prefab!=(uintptr_t)f->child)
        ++f->errors;
    u32((void *)owner,0xA4,0);ptr(f->record,0x20,0);
}
static void tnpnf_factory(uintptr_t owner,uintptr_t prefab,uint32_t index) {
    tnpnf_native_outside();
    TnpNestedFixture *f=tnpnf_active;TteCachePool *pool=&tte_cache_pool[1];++f->factories;
    if(owner!=(uintptr_t)pool->owner || prefab!=(uintptr_t)f->child || index || !pool->quarantined)++f->errors;
    if(!f->incomplete_factory) {
        f->owner_row[0]=(uintptr_t)f->record;ptr(pool->owner,0x98,(uintptr_t)f->owner_row);
        u32(pool->owner,0xA0,1);u32(pool->owner,0xA4,1);
        ptr(f->record,0x20,prefab);ptr(f->record,0x30,owner);
        tnpnf_model(f,1,208u,(uintptr_t)f->record);tnpnf_model(f,2,205u,(uintptr_t)f->record+0x18);
        u32(f->supply,0x9C,3);
    }
    if(f->lose_after_factory)f->common.fresh=FALSE;
}
static const TnpNestedApi tnpnf_api={
    {tnpnf_init,NULL,tnpnf_destroy},tnpnf_vector_init,tnpnf_string_assign,tnpnf_build,
    tnpnf_request_destroy,tnpnf_string_free,tnpnf_info_bind,
    {tnpnf_vector_init,tnpnf_remove,tnpnf_factory}
};
static TteResult tnpnf_prepare(TnpNestedFixture *f,TnpPrepared *out,TteDocument *plain) {
    return tnp_nested_prepare_with_api_hwnd(&f->ops,&f->parent,(uintptr_t)f->common.text,
                                          tnpnf_header,&tnpnf_api,out,plain);
}
static void test_tooltip_natural_nested_prepare(unsigned *checked,unsigned *failed) {
    TnpNestedFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));
    TteDocument *document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*document));
    TnpPrepared p={0};
#define TNPN_CHECK(c) do{++*checked;if(!(c)){++*failed;fprintf(stderr,"FAIL natural_nested_prepare line%d\n",__LINE__);}}while(0)
    TNPN_CHECK(f && document);if(!f || !document)goto done;
    tnpnf_setup(f);
    TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_OK);
    TNPN_CHECK(p.custom && p.prefab==(uintptr_t)f->child && p.cache_key==p.source.owned_cache &&
        p.source.cache_depth==1u && p.source.cache_serial==1u && p.source.game_mode==TTE_GAME_TYPED &&
        p.source.actual_text==(uintptr_t)f->common.text && p.source.native_info==(uintptr_t)&f->common.info &&
        !p.source.game_info && !p.source.game_slot && !p.source.conditions_evaluated && !p.source.evaluated_prefab &&
        p.extra.ref==(uintptr_t)f->common.extra_ref && !document->loaded);
    TNPN_CHECK(f->inits==1u && f->builds==1u && f->request_destroys==1u && f->destroys==1u &&
        f->allocations==3u && f->frees==3u && !f->initialized && !f->errors && f->links>1u &&
        !f->info_binds && !f->factories && tte_cache_pool[1].quarantined &&
        f->boundary_runs && f->boundary_samples==2u*f->boundary_runs && !f->boundary_active);
    TNPN_CHECK(tnp_nested_cache_current(&p));
    /* Bind is deferred until actual hidden; a refusal before that phase has
     * no one-shot effect and leaves the same prepared identity usable. */
    TNPN_CHECK(tnp_nested_bind_once_with_api_hwnd(&f->ops,&p,&tnpnf_api)==TTE_STALE &&
        !f->info_binds && !f->factories && !tnp_nested_ledger[1].bind_attempted);
    u32(f->child,0xD8,0x4018u);
    TNPN_CHECK(tnp_nested_bind_once_with_api_hwnd(&f->ops,&p,&tnpnf_api)==TTE_OK);
    TNPN_CHECK(f->info_binds==1u && f->factories==1u && f->vectors==3u && !f->removes && !f->errors &&
        p.source.game_info==(uintptr_t)f->record && tte_cache_pool[1].game_record==p.source.game_info &&
        p.source.cache_serial==1u && tnp_nested_cache_current(&p) && !f->boundary_active);
    TNPN_CHECK(InterlockedCompareExchange(&tte_native_stage,0,0)==TTE_STAGE_GAME_MODEL);
    TNPN_CHECK(tnp_nested_bind_once_with_api_hwnd(&f->ops,&p,&tnpnf_api)==TTE_UNCONFIRMED &&
        f->info_binds==1u && f->factories==1u);
    document->source=p.source;document->source.conditions_evaluated=TRUE;
    document->source.evaluated_prefab=p.prefab;document->prefab=p.prefab;
    document->conditions_evaluated=TRUE;document->loaded=TRUE;
    TNPN_CHECK(tte_game_binding_sample(&p.source,p.prefab,&document->game));
    document->source.conditions_evaluated=FALSE;
    TNPN_CHECK(!tnp_nested_settle(&p,TTE_OK,document) && tte_cache_pool[1].quarantined);
    document->source.conditions_evaluated=TRUE;document->source.evaluated_prefab=(uintptr_t)f->common.root;
    TNPN_CHECK(!tnp_nested_settle(&p,TTE_OK,document) && tte_cache_pool[1].quarantined);
    document->source.evaluated_prefab=p.prefab;++document->source.generation;
    TNPN_CHECK(!tnp_nested_settle(&p,TTE_OK,document) && tte_cache_pool[1].quarantined);
    --document->source.generation;f->common.fresh=FALSE;f->common.hwnd=FALSE;
    TNPN_CHECK(tnp_nested_settle(&p,TTE_OK,document) && !tte_cache_pool[1].quarantined &&
        !p.source.conditions_evaluated && !p.source.evaluated_prefab);
    TNPN_CHECK(!tnp_nested_settle(&p,TTE_OK,document));

    /* Cancellation after preparation needs no input/focus permission to
     * release hidden ownership; source/cache identity still uses real RPM. */
    tnpnf_setup(f);TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_OK);
    u32(f->child,0xD8,0x4018u);f->common.fresh=FALSE;f->common.hwnd=FALSE;
    TNPN_CHECK(tnp_nested_settle(&p,TTE_STALE,NULL) && !tte_cache_pool[1].quarantined &&
        !f->info_binds && !f->factories && !f->errors);

    tnpnf_setup(f);TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_OK);
    InterlockedIncrement64(&tte_cache_pool[1].serial);
    TNPN_CHECK(!tnp_nested_cache_current(&p) && !tnp_nested_settle(&p,TTE_STALE,NULL));
    tnpnf_setup(f);TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_OK);
    ptr(f->common.extra_text_functor,8,(uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_EXTRA_WIDGET_FUNCTION);
    TNPN_CHECK(!tnp_nested_cache_current(&p) && tte_cache_pool[1].quarantined);

    /* A normal source loss after the builder does not erase the copied own
     * cache; local destructors still run once. Unknown post-build state stays Q. */
    tnpnf_setup(f);f->lose_after_build=TRUE;
    TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_STALE && p.custom &&
        p.prefab==(uintptr_t)f->child && p.source.game_mode==TTE_GAME_TYPED && !p.source.game_info);
    TNPN_CHECK(f->request_destroys==1u && f->destroys==1u && f->allocations==f->frees &&
        !f->errors && tte_cache_pool[1].quarantined && !tnp_nested_cache_current(&p));
    tnpnf_setup(f);TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_OK);
    u32(f->child,0xD8,0x4018u);f->lose_after_factory=TRUE;
    TNPN_CHECK(tnp_nested_bind_once_with_api_hwnd(&f->ops,&p,&tnpnf_api)==TTE_STALE &&
        p.source.game_info==(uintptr_t)f->record && tnp_nested_cache_current(&p));
    TNPN_CHECK(tnp_nested_settle(&p,TTE_STALE,NULL) && !tte_cache_pool[1].quarantined &&
        f->factories==1u && !f->errors);
    tnpnf_setup(f);TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_OK);
    u32(f->child,0xD8,0x4018u);f->incomplete_factory=TRUE;
    TNPN_CHECK(tnp_nested_bind_once_with_api_hwnd(&f->ops,&p,&tnpnf_api)==TTE_UNCONFIRMED &&
        f->factories==1u && !p.source.game_info && !tnp_nested_settle(&p,TTE_STALE,NULL) &&
        tte_cache_pool[1].quarantined);

    /* NULL preserves the full legacy sample. A hidden runner invokes its
     * inner boundary sample directly, never a second/nested runner. */
    tnpnf_setup(f);TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_OK);
    u32(f->child,0xD8,0x4018u);
    unsigned runs=f->boundary_runs,samples=f->boundary_samples;
    f->ops.read_boundary=NULL;
    TNPN_CHECK(tnp_nested_boundary(&f->ops,&tnp_nested_ledger[1]) &&
        tnp_nested_hidden_boundary(&f->ops,&p) && f->boundary_runs==runs && !f->errors);
    f->ops.read_boundary=tnpnf_read_boundary;
    TNPN_CHECK(tnp_nested_hidden_boundary(&f->ops,&p) && f->boundary_runs==runs+1u &&
        f->boundary_samples==samples+2u && !f->boundary_active && !f->errors);
    f->boundary_mutate=TRUE;
    TNPN_CHECK(tnp_nested_bind_once_with_api_hwnd(&f->ops,&p,&tnpnf_api)==TTE_STALE &&
        !tnp_nested_ledger[1].bind_attempted && !f->info_binds && !f->factories &&
        f->vectors==1u && !f->boundary_active && !f->errors && tte_cache_pool[1].quarantined);

    /* Exercise the actual remove branch too; every substituted native
     * boundary checks that the pure runner has already returned. */
    tnpnf_setup(f);TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_OK);
    u32(f->child,0xD8,0x4018u);f->expect_remove=TRUE;
    tte_cache_pool[1].owner_initialized=TRUE;tte_cache_pool[1].game_record=(uintptr_t)f->record;
    f->owner_row[0]=(uintptr_t)f->record;
    ptr(tte_cache_pool[1].owner,0x98,(uintptr_t)f->owner_row);
    u32(tte_cache_pool[1].owner,0xA0,1);u32(tte_cache_pool[1].owner,0xA4,1);
    ptr(f->record,0x20,(uintptr_t)f->child);ptr(f->record,0x30,(uintptr_t)tte_cache_pool[1].owner);
    TNPN_CHECK(tnp_nested_bind_once_with_api_hwnd(&f->ops,&p,&tnpnf_api)==TTE_OK &&
        f->info_binds==1u && f->removes==1u && f->factories==1u && f->vectors==1u &&
        !f->errors && !f->boundary_active && tnp_nested_cache_current(&p));
    TNPN_CHECK(tnp_nested_settle(&p,TTE_STALE,NULL) && !tte_cache_pool[1].quarantined);

    tnpnf_setup(f);ptr(f->manager,0,(uintptr_t)GetModuleHandleW(NULL)+TTE_VT_MANAGER);
    TNPN_CHECK(tnpnf_prepare(f,&p,document)==TTE_UNCONFIRMED && !p.custom &&
        !f->inits && !f->builds && !f->destroys && !f->errors);
done:
    tnpnf_active=NULL;root_test_ids=FALSE;
    ZeroMemory(&tte_cache_pool[1],sizeof(tte_cache_pool[1]));
    ZeroMemory(&tnp_nested_ledger[1],sizeof(tnp_nested_ledger[1]));
    if(document) {SecureZeroMemory(document,sizeof(*document));HeapFree(GetProcessHeap(),0,document);}
    if(f) {SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);}
#undef TNPN_CHECK
}
