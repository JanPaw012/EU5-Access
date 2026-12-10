#ifndef EU5ACCESS_TOOLTIP_NATURAL_NESTED_PREPARE
#define EU5ACCESS_TOOLTIP_NATURAL_NESTED_PREPARE
/* Derived EU5 canonical request preparation, separate from the legacy reader.
 * Include after tooltip_engine.inc and tooltip_natural_prepare.inc.
 * C35DC0/TypedBind are the requested native tooltip operation, not a manual
 * expression refresh. Their ordinary model/property/geometry effects are
 * permitted by this route. No native updater, direct callback, Show or Hide
 * is invoked here. The provider still waits for initial hidden, binds once,
 * observes the natural frame and drains Hide before publishing a document.
 *
 * Request/Data/header objects finish in one HWND callback. The private cache,
 * native borrowed models and this ledger remain resident. Quarantine starts
 * BEFORE the builder, and is released only by explicit hidden settle. Faults
 * belong to the outer actor's permanent native-disable/quarantine boundary. */
#ifndef EU5ACCESS_TOOLTIP_NATURAL_PREPARE
#error Include tooltip_natural_prepare.inc before tooltip_natural_nested_prepare.inc
#endif

typedef struct TnpNestedApi {
    TnpRootApi data;
    TteNativeVectorInit vector_init;
    TteNativeCString string_assign;
    TteNativeGameBuild build;
    TteNativeRequestDestroy request_destroy;
    TteNativeStringFree string_free;
    TteNativeInfoBind info_bind;
    TteRootFactoryApi owner;
} TnpNestedApi;
typedef struct TnpNestedLedger {
    TteSource parent,source;
    TteMetadata manager;
    TteInfoSnapshot sentinel;
    TteEffectiveExtra before,after;
    TteTypedBinding typed;
    uintptr_t prefab;
    char header[TTE_HEADER_LIMIT+1u];
    unsigned header_length;
    BOOL build_attempted,after_proved,prepared,bind_attempted;
    BOOL info_attempted,factory_attempted,bound,settled;
} TnpNestedLedger;
static TnpNestedLedger tnp_nested_ledger[TTE_LAYER_LIMIT];

static TnpNestedApi tnp_nested_native_api(void) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);TnpNestedApi a={0};
    a.data.init=(TteNativeInit)(base+TTE_RVA_DATA_INIT);
    a.data.base_request=(TteNativeBaseRequest)(base+TTE_RVA_BASE_REQUEST);
    a.data.destroy=(TteNativeDestroy)(base+TTE_RVA_DATA_DESTROY);
    a.vector_init=(TteNativeVectorInit)(base+TTE_RVA_VECTOR_INIT);
    a.string_assign=(TteNativeCString)(base+TTE_RVA_CSTRING_ASSIGN);
    a.build=(TteNativeGameBuild)(base+TTE_RVA_GAME_BUILD);
    a.request_destroy=(TteNativeRequestDestroy)(base+TTE_RVA_REQUEST_DESTROY);
    a.string_free=(TteNativeStringFree)(base+TTE_RVA_STRING_FREE);
    a.info_bind=(TteNativeInfoBind)(base+TTE_RVA_INFO_BIND);
    a.owner.vector_init=a.vector_init;
    a.owner.remove=(TteNativeGameRemove)(base+TTE_RVA_GAME_REMOVE);
    a.owner.factory=(TteNativeGameFactory)(base+TTE_RVA_GAME_FACTORY);
    return a;
}
typedef struct TnpNestedBoundarySample {
    const TteOps *ops;
    const TnpNestedLedger *ledger;
    const TnpPrepared *prepared;
} TnpNestedBoundarySample;
static BOOL tnp_nested_boundary_sample(void *opaque) {
    const TnpNestedBoundarySample *sample=opaque;
    const TteOps *ops=sample->ops;const TnpNestedLedger *l=sample->ledger;
    return ops && l && ops->link_current && tte_native_ready(ops,&l->parent) &&
        ops->link_current(ops->opaque,&l->parent,l->source.actual_text,l->header) &&
        tte_native_tooltips_idle(l->source.context) && tte_native_ready(ops,&l->parent);
}
/* Only pure reads live inside this runner. Its context is callback-local;
 * every constructor/builder/binder/factory/destructor remains outside it. */
static BOOL tnp_nested_boundary_run(const TteOps *ops,TteReadBoundarySample sample,void *context) {
    LARGE_INTEGER before={0},after={0};BOOL started=QueryPerformanceCounter(&before);
    BOOL result=ops && ops->read_boundary?
        ops->read_boundary(ops->opaque,sample,context):sample(context);
    BOOL finished=QueryPerformanceCounter(&after);
    if(started && finished && after.QuadPart>=before.QuadPart)
        tte_boundary_profile_record(FALSE,after.QuadPart-before.QuadPart);
    return result;
}
static BOOL tnp_nested_boundary(const TteOps *ops,const TnpNestedLedger *l) {
    TnpNestedBoundarySample sample={ops,l,NULL};
    return tnp_nested_boundary_run(ops,tnp_nested_boundary_sample,&sample);
}
static TnpNestedLedger *tnp_nested_state(const TnpPrepared *p) {
    if(!p || !p->custom || !p->source.actual_text || !p->source.cache_depth ||
       p->source.cache_depth>=TTE_LAYER_LIMIT || p->source.game_mode!=TTE_GAME_TYPED ||
       p->source.game_slot || p->cache_key!=p->source.owned_cache)return NULL;
    TnpNestedLedger *l=&tnp_nested_ledger[p->source.cache_depth];
    TteCachePool *pool=&tte_cache_pool[p->source.cache_depth];
    return l->build_attempted && l->prefab==p->prefab &&
        !memcmp(&l->source,&p->source,sizeof(p->source)) &&
        pool->context==p->source.context && pool->manager==p->source.manager &&
        p->source.owned_cache==(uintptr_t)&pool->vector &&
        (uint64_t)InterlockedCompareExchange64(&pool->serial,0,0)==p->source.cache_serial?l:NULL;
}
/* Pure ownership proof: no focus/pause/deadline, GUI evaluator or parent
 * document callback. It complements the provider's complete own subtree and
 * thread/EXE proof; it is not a standalone permission to Show or dispatch. */
static BOOL tnp_nested_cache_current(const TnpPrepared *p) {
    TnpNestedLedger *l=tnp_nested_state(p);TteEffectiveExtra current={0};
    TteMetadata manager={0};TteTypedBinding typed={0};uintptr_t vt=0,context=0;
    if(!l || !l->after_proved || memcmp(&p->extra,&l->after.selected,sizeof(p->extra)) ||
       !read_exact(p->source.actual_text,&vt,8) || vt!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA ||
       !read_exact(p->source.actual_text+0xE0,&context,8) || context!=p->source.context ||
       !tte_typed_prefab_bound(&p->source,p->prefab) ||
       !tte_candidate_excluded(p->source.context,p->prefab) ||
       !tte_manager_sample(p->source.context,&manager) || manager.manager!=l->manager.manager ||
       manager.manager_vtable!=l->manager.manager_vtable || manager.manager_vtable!=(uintptr_t)GetModuleHandleW(NULL)+TTE_VT_EU5_MANAGER ||
       !tte_info_sentinel(p->source.manager,p->source.native_info,NULL,NULL) ||
       !tte_effective_extra_sample(p->source.actual_text,FALSE,&current) ||
       memcmp(&current,&l->after,sizeof(current)))return FALSE;
    /* Section registration may legitimately grow/rehash the outer Any table.
     * The parser's actual typed target/value rows must remain the same. */
    if(l->prepared && (!tte_typed_binding_sample(p->prefab,&typed) ||
       typed.count!=l->typed.count || typed.allocator!=l->typed.allocator ||
       memcmp(typed.entry,l->typed.entry,(SIZE_T)typed.count*16u)))return FALSE;
    return tnp_nested_state(p)==l && tte_typed_prefab_bound(&p->source,p->prefab);
}
static BOOL tnp_nested_no_action(const TnpPrepared *p) {
    TteAnyWitness action={0};uintptr_t vt=0,context=0;
    return p && read_exact(p->source.actual_text,&vt,8) &&
        vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA &&
        read_exact(p->source.actual_text+0xE0,&context,8) && context==p->source.context &&
        tte_any_sample(p->prefab,(uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_GAME_ACTION_ANY,0,&action) && !action.entry;
}
static BOOL tnp_nested_hidden_boundary_sample(void *opaque) {
    const TnpNestedBoundarySample *context=opaque;
    const TteOps *ops=context->ops;const TnpPrepared *p=context->prepared;
    TnpNestedLedger *l=tnp_nested_state(p);uint32_t flags=0;
    TnpNestedBoundarySample sample={ops,l,NULL};
    return l && tnp_nested_cache_current(p) && tnp_nested_no_action(p) &&
        read_exact(p->prefab+0xD8,&flags,4) && (flags&0x18u)==0x18u &&
        tnp_nested_boundary_sample(&sample);
}
static BOOL tnp_nested_hidden_boundary(const TteOps *ops,const TnpPrepared *p) {
    TnpNestedBoundarySample sample={ops,NULL,p};
    return tnp_nested_boundary_run(ops,tnp_nested_hidden_boundary_sample,&sample);
}
static void tnp_nested_copy(TnpNestedLedger *l,TnpPrepared *out) {
    out->source=l->source;out->prefab=l->prefab;out->cache_key=l->source.owned_cache;
    out->extra=l->after_proved?l->after.selected:l->before.selected;out->custom=TRUE;
}

static TteResult tnp_nested_prepare_with_api_hwnd(const TteOps *ops,const TteSource *parent,
    uintptr_t actual_text,const char *raw_header,const TnpNestedApi *api,TnpPrepared *out,TteDocument *plain_out) {
    _Alignas(16) unsigned char request[0xD8]={0},header_string[16]={0};
    TteData data={0};TteEvent event={0};TteSource nested={0};TteMetadata metadata={0};
    TteEffectiveExtra before={0};TteInfoSnapshot sentinel={0};TteHeader parsed={0};
    TteResult result=TTE_UNCONFIRMED;TnpNestedLedger *l=NULL;TteCachePool *pool=NULL;
    TteDocument *visited=NULL;char *body=NULL;unsigned length=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,context=0,info=0,registry=0,again=0;
    uint32_t registry_capacity=0,registry_count=0,repeat=0;
    BOOL data_initialized=FALSE,request_initialized=FALSE;
    if(out)SecureZeroMemory(out,sizeof(*out));
    if(plain_out)SecureZeroMemory(plain_out,sizeof(*plain_out));
    tte_stage(TTE_STAGE_NESTED_READY);
    if(!out || !plain_out || !parent || !raw_header || !ops || !ops->link_current || !api ||
       !api->data.init || !api->data.destroy || !api->vector_init || !api->string_assign ||
       !api->build || !api->request_destroy || !api->string_free)return TTE_UNCONFIRMED;
    if(!tte_native_ready(ops,parent))return TTE_STALE;
    if(!tte_pointer(actual_text) || actual_text>UINTPTR_MAX-0x1E0u ||
       !read_exact(actual_text,&vt,8) || vt!=base+TEXT_VTABLE_RVA ||
       !read_exact(actual_text+0xE0,&context,8) || context!=parent->context ||
       !ops->link_current(ops->opaque,parent,actual_text,raw_header))return TTE_STALE;
    while(length<=TTE_HEADER_LIMIT && raw_header[length])++length;
    if(!length || length>TTE_HEADER_LIMIT)return TTE_LIMIT;
    result=tte_header_parse(raw_header,&parsed);if(result!=TTE_OK)return result;
    tte_stage(TTE_STAGE_NESTED_METADATA);
    result=tte_metadata_result(ops,parent,&metadata);if(result!=TTE_OK)return result;
    /* This exact-EXE implementation uses the complete native EU5 parser.
     * The separate base CJomini route is deliberately not guessed here. */
    if(metadata.manager_vtable!=base+TTE_VT_EU5_MANAGER || !metadata.manager)return TTE_UNCONFIRMED;
    if(!tte_effective_extra_sample(actual_text,TRUE,&before) ||
       !tte_info_sentinel(metadata.manager,0,&info,&sentinel) ||
       !tte_native_tooltips_idle(parent->context))return TTE_UNCONFIRMED;
    if(!read_exact(metadata.manager+0x10,&registry,8) || !tte_pointer(registry) ||
       !read_exact(metadata.manager+0x18,&registry_capacity,4) ||
       !read_exact(metadata.manager+0x1C,&registry_count,4) || !registry_count ||
       registry_count>1024u || registry_capacity<registry_count || registry_capacity>4096u)return TTE_UNCONFIRMED;
    nested=*parent;nested.actual_text=actual_text;nested.manager=metadata.manager;nested.native_info=info;
    nested.conditions_evaluated=FALSE;nested.evaluated_prefab=0;nested.game_info=0;
    nested.game_mode=TTE_GAME_TYPED;nested.game_slot=0;nested.native_body=nested.native_body_expression=0;
    if(!tte_native_ready(ops,parent))return TTE_STALE;
    if(!tte_private_cache_next(parent,&nested))return TTE_UNCONFIRMED;
    pool=&tte_cache_pool[nested.cache_depth];l=&tnp_nested_ledger[nested.cache_depth];
    SecureZeroMemory(l,sizeof(*l));l->parent=*parent;l->source=nested;l->manager=metadata;
    l->sentinel=sentinel;l->before=before;l->header_length=length;memcpy(l->header,raw_header,length+1u);
    ZeroMemory(pool->builder,sizeof(pool->builder));
    memcpy(pool->builder+0x10,&registry,8);memcpy(pool->builder+0x18,&registry_capacity,4);
    memcpy(pool->builder+0x1C,&registry_count,4);memcpy(pool->builder+0x28,&nested.owned_cache,8);
    body=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,TTE_HEADER_LIMIT+1u);
    visited=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*visited));
    if(!body || !visited) {result=TTE_LIMIT;goto done;}
    if(!tnp_nested_boundary(ops,l)) {result=TTE_STALE;goto done;}
    api->data.init(&data);data_initialized=TRUE;
    event.type=0x1D;event.control[2]=1;event.control[4]=1;event.data=(uintptr_t)&data;
    memcpy(request,&actual_text,8);uintptr_t event_pointer=(uintptr_t)&event;memcpy(request+8,&event_pointer,8);
    if(!tnp_nested_boundary(ops,l)) {result=TTE_STALE;goto done;}
    api->vector_init(request+0xC0);request_initialized=TRUE;
    if(!tnp_nested_boundary(ops,l)) {result=TTE_STALE;goto done;}
    api->string_assign(request+0x10,"DefaultTooltipWidget",20);
    if(!tnp_nested_boundary(ops,l)) {result=TTE_STALE;goto done;}
    api->string_assign(request+0x30,"gui/tooltip.gui",15);
    if(!tnp_nested_boundary(ops,l)) {result=TTE_STALE;goto done;}
    api->string_assign(header_string,l->header,(int32_t)length);
    TteEffectiveExtra check={0};TteMetadata current_manager={0};
    if(!tte_effective_extra_sample(actual_text,TRUE,&check) || memcmp(&before,&check,sizeof(check)) ||
       !tte_manager_sample(parent->context,&current_manager) || current_manager.manager!=metadata.manager ||
       current_manager.manager_vtable!=metadata.manager_vtable ||
       !read_exact(metadata.manager+0x10,&again,8) || again!=registry ||
       !read_exact(metadata.manager+0x18,&repeat,4) || repeat!=registry_capacity ||
       !read_exact(metadata.manager+0x1C,&repeat,4) || repeat!=registry_count ||
       !tnp_nested_boundary(ops,l)) {result=TTE_STALE;goto done;}
    pool->quarantined=TRUE;l->build_attempted=TRUE;tte_stage(TTE_STAGE_GAME_BUILD);
    unsigned char built=api->build((uintptr_t)pool->builder,request,header_string);
    tte_stage(TTE_STAGE_GAME_AFTER_BUILD);l->prefab=data.widget;result=TTE_UNCONFIRMED;
    /* Preserve a proved private prefab even on later refusal. No success is
     * inferred from this identity; provider drain/settle owns the obligation. */
    if(l->prefab && tte_typed_prefab_bound(&l->source,l->prefab) &&
       tte_candidate_excluded(parent->context,l->prefab))tnp_nested_copy(l,out);
    if(!tnp_nested_boundary(ops,l)) {result=TTE_STALE;goto done;}
    if(!built || !out->custom || data.text ||
       !tte_effective_extra_sample(actual_text,FALSE,&l->after) ||
       !tte_effective_extra_after(&before,&l->after) || data.callback!=l->after.selected.ref)goto done;
    l->after_proved=TRUE;tnp_nested_copy(l,out);
    if(!tte_cstring_utf8((uintptr_t)request+0x40,body,TTE_HEADER_LIMIT+1u))goto done;
    if(*body) {
        uintptr_t parent_widget=0,target=0;TteLiteralProof literal={0};
        if(!read_exact(l->prefab+0xF0,&parent_widget,8) ||
           tte_body_find(l->prefab,parent_widget,parent->context,0,visited,&target)!=TTE_OK || !target ||
           !tte_literal_sample(target,0,&literal))goto done;
        l->source.native_body=target;l->source.native_body_expression=literal.expression;
        unsigned slot=0;
        while(slot<TTE_CACHE_LIMIT && pool->literal_prefab[slot] && pool->literal_prefab[slot]!=l->prefab)++slot;
        if(slot==TTE_CACHE_LIMIT) {result=TTE_LIMIT;goto done;}
        pool->literal_prefab[slot]=l->prefab;tnp_nested_copy(l,out);
    } else for(unsigned i=0;i<TTE_CACHE_LIMIT;++i)if(pool->literal_prefab[i]==l->prefab)goto done;
    if(!tte_typed_binding_sample(l->prefab,&l->typed) || !tnp_nested_no_action(out))goto done;
    l->prepared=TRUE;result=TTE_OK;
done:
    /* Only our local initialized objects are destroyed, even after ordinary
     * cancellation. No prefab/widget method is used by this local cleanup. */
    if(request_initialized)api->request_destroy(request);
    if((signed char)header_string[15]<0) {
        uintptr_t bytes=0;memcpy(&bytes,header_string,8);if(bytes)api->string_free(bytes);
    }
    if(data_initialized)api->data.destroy(&data);
    if(result==TTE_OK && (!tnp_nested_cache_current(out) || !tnp_nested_boundary(ops,l)))result=TTE_STALE;
    if(l && !l->build_attempted)SecureZeroMemory(l,sizeof(*l));
    SecureZeroMemory(request,sizeof(request));SecureZeroMemory(header_string,sizeof(header_string));
    SecureZeroMemory(&data,sizeof(data));SecureZeroMemory(&event,sizeof(event));
    if(body) {SecureZeroMemory(body,TTE_HEADER_LIMIT+1u);HeapFree(GetProcessHeap(),0,body);}
    if(visited) {SecureZeroMemory(visited,sizeof(*visited));HeapFree(GetProcessHeap(),0,visited);}
    if(!l || !l->build_attempted)SecureZeroMemory(out,sizeof(*out));
    return result;
}
static TteResult tnp_nested_prepare_hwnd(const TteOps *ops,const TteSource *parent,
    uintptr_t actual_text,const char *header,TnpPrepared *out,TteDocument *plain_out) {
    TnpNestedApi api=tnp_nested_native_api();
    return tnp_nested_prepare_with_api_hwnd(ops,parent,actual_text,header,&api,out,plain_out);
}

static TteResult tnp_nested_bind_once_with_api_hwnd(const TteOps *ops,TnpPrepared *p,const TnpNestedApi *api) {
    TnpNestedLedger *l=tnp_nested_state(p);TteResult result=TTE_UNCONFIRMED;
    if(!l || !l->prepared || l->bind_attempted || l->settled || !api || !api->info_bind ||
       !api->owner.vector_init || !api->owner.remove || !api->owner.factory)return TTE_UNCONFIRMED;
    TteCachePool *pool=&tte_cache_pool[p->source.cache_depth];
    /* Provider owns the complete current hidden/canvas proof in this same
     * HWND phase. Recheck storage, native idle, source/header and root18 before
     * each canonical GUI boundary, without a headless event4 no-op rule. */
    if(!tnp_nested_hidden_boundary(ops,p))return TTE_STALE;
    l->bind_attempted=TRUE;l->info_attempted=TRUE;
    api->info_bind(p->prefab,p->source.native_info,0);
    if(!tnp_nested_hidden_boundary(ops,p))return TTE_STALE;
    TteInfoBinding info_binding={0};
    if(!tte_info_binding_sample(p->prefab,p->source.native_info,&info_binding))return TTE_UNCONFIRMED;
    if(!pool->owner_initialized) {
        if(!tnp_nested_hidden_boundary(ops,p))return TTE_STALE;
        api->owner.vector_init(pool->owner+0x98);
        if(!tnp_nested_hidden_boundary(ops,p))return TTE_STALE;
        api->owner.vector_init(pool->owner+0xB0);pool->owner_initialized=TRUE;
    }
    if(pool->game_record) {
        uintptr_t old=0,owned=0;uint32_t flags=0;
        if(!read_exact(pool->game_record+0x20,&old,8) || !old ||
           !tte_game_owner_record(pool,old,&owned) || owned!=pool->game_record ||
           !read_exact(old+0xD8,&flags,4) || (flags&0x18u)!=0x18u ||
           !tte_candidate_excluded(p->source.context,old))return TTE_UNCONFIRMED;
        if(!tnp_nested_hidden_boundary(ops,p))return TTE_STALE;
        api->owner.remove((uintptr_t)pool->owner,old);
    }
    if(!tnp_nested_hidden_boundary(ops,p))return TTE_STALE;
    l->factory_attempted=TRUE;tte_stage(TTE_STAGE_GAME_FACTORY);
    LARGE_INTEGER factory_before={0},factory_after={0};
    BOOL factory_started=QueryPerformanceCounter(&factory_before);
    api->owner.factory((uintptr_t)pool->owner,p->prefab,0);
    BOOL factory_finished=QueryPerformanceCounter(&factory_after);
    tte_stage(TTE_STAGE_GAME_MODEL);
    if(factory_started && factory_finished && factory_after.QuadPart>=factory_before.QuadPart)
        tte_boundary_profile_record(TRUE,factory_after.QuadPart-factory_before.QuadPart);
    uintptr_t record=0;
    if(!tte_game_owner_record(pool,p->prefab,&record))return TTE_UNCONFIRMED;
    pool->game_record=record;l->source.game_info=record;tnp_nested_copy(l,p);
    if(!tnp_nested_hidden_boundary(ops,p))return TTE_STALE;
    TteDelayProof delay={0};
    if(!tte_delay_sample(&delay) || !tnp_nested_no_action(p))return TTE_UNCONFIRMED;
    if(!tnp_nested_hidden_boundary(ops,p))return TTE_STALE;
    /* Native-owned private record, canonical noAction + explicit-extra state.
     * No candidate, game timer, selection, public widget flag or body is set. */
    memcpy((void *)(record+4),&delay.value,4);*(uint16_t *)(record+0x18)=0;
    *(unsigned char *)(record+0x1A)=1;memcpy((void *)(record+0x28),&l->source.actual_text,8);
    TteGameBinding game={0};
    if(!tte_game_binding_sample(&p->source,p->prefab,&game) ||
       memcmp(&game.extra,&l->after,sizeof(game.extra)))return TTE_UNCONFIRMED;
    if(!tnp_nested_hidden_boundary(ops,p))return TTE_STALE;
    l->bound=TRUE;result=TTE_OK;return result;
}
static TteResult tnp_nested_bind_once_hwnd(const TteOps *ops,TnpPrepared *p) {
    TnpNestedApi api=tnp_nested_native_api();return tnp_nested_bind_once_with_api_hwnd(ops,p,&api);
}

static BOOL tnp_nested_pool_hidden(const TnpPrepared *p) {
    if(!tte_private_cache_idle(p->source.owned_cache,p->source.context))return FALSE;
    TteCachePool *pool=&tte_cache_pool[p->source.cache_depth];
    for(unsigned i=0;i<pool->vector.count;++i) {
        uintptr_t wrapper=0,prefab=0;uint32_t first=0,repeat=0;
        if(!read_exact((uintptr_t)pool->row[i]+8,&wrapper,8) ||
           !read_exact(wrapper+0x28,&prefab,8) || !read_exact(prefab+0xD8,&first,4) ||
           (first&0x18u)!=0x18u || !read_exact(prefab+0xD8,&repeat,4) || first!=repeat)return FALSE;
    }
    return tte_private_cache_idle(p->source.owned_cache,p->source.context);
}
/* Pure settle after the provider proved complete owned subtree + hidden/
 * canvas + callback retirement. It releases no native allocation/ref/model.
 * Identity loss, partial factory readback or unknown state keeps quarantine. */
static BOOL tnp_nested_settle(const TnpPrepared *p,TteResult result,const TteDocument *document) {
    TnpNestedLedger *l=tnp_nested_state(p);
    if(!l || l->settled || !tnp_nested_cache_current(p) || !tnp_nested_pool_hidden(p) ||
       !tnp_nested_no_action(p))return FALSE;
    TteCachePool *pool=&tte_cache_pool[p->source.cache_depth];
    if(l->factory_attempted && (!p->source.game_info || pool->game_record!=p->source.game_info))return FALSE;
    if(pool->owner_initialized) {
        uintptr_t prefab=0,record=0;
        if(!pool->game_record || !read_exact(pool->game_record+0x20,&prefab,8) ||
           !tte_game_owner_record(pool,prefab,&record) || record!=pool->game_record)return FALSE;
    }
    if(result==TTE_OK) {
        /* tnr_collect_saved adds exactly these two source fields after the
         * natural witness. Prepared keeps its pre-read source unchanged. */
        TteSource read_source=p->source;
        read_source.conditions_evaluated=TRUE;read_source.evaluated_prefab=p->prefab;
        if(!l->bound || !document || !document->loaded || !document->conditions_evaluated ||
           document->prefab!=p->prefab || !document->source.conditions_evaluated ||
           document->source.evaluated_prefab!=p->prefab ||
           memcmp(&document->source,&read_source,sizeof(read_source)) ||
           !tte_game_binding_current(&p->source,p->prefab,&document->game))return FALSE;
    }
    if(!tnp_nested_cache_current(p) || !tnp_nested_pool_hidden(p))return FALSE;
    pool->quarantined=FALSE;l->settled=TRUE;return TRUE;
}
#endif
