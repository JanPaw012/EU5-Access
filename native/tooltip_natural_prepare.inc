#ifndef EU5ACCESS_TOOLTIP_NATURAL_PREPARE
#define EU5ACCESS_TOOLTIP_NATURAL_PREPARE
/* Optional preparation boundary for the natural-frame provider. Include after
 * tooltip_engine.inc. This module is not wired to legacy tooltip access.
 *
 * The guarded HWND caller owns the exact EXE, thread, focus/model freshness,
 * serial and original deadline. Only STooltipData Init/BaseRequest/Destroy run
 * here. BaseRequest itself may create/cache a prefab and request its initial
 * Hide; this module adds no Show, Hide, expression refresh or model factory.
 * Custom results must wait for initial hidden before root_game_prepare.
 * A normal refusal clears the copied identity: no provider bind/Show/register
 * has begun, and BaseRequest owns its initial Hide. A fault is handled by the
 * outer actor's quarantine; matched Destroy is not claimed across a fault.
 * No callback-local ops, event or STooltipData pointer survives the call. */
#ifndef EU5ACCESS_TOOLTIP_ENGINE
#error Include tooltip_engine.inc before tooltip_natural_prepare.inc
#endif

#ifndef TNP_PREPARED_DEFINED
#define TNP_PREPARED_DEFINED
typedef struct TnpPrepared {
    TteSource source;
    uintptr_t prefab,cache_key; /* ROOT: exact source+1D8 definition. */
    TteExtraBinding extra;
    BOOL custom;
} TnpPrepared;
#endif

/* Injection replaces only the three native lifetime boundaries. Production
 * uses the exact-EXE addresses below, never a function pointer read from GUI. */
typedef struct TnpRootApi {
    TteNativeInit init;
    TteNativeBaseRequest base_request;
    TteNativeDestroy destroy;
} TnpRootApi;

typedef struct TnpRootCacheIdentity {
    uintptr_t source_vtable,source_context,definition,cache;
    uintptr_t prefab_vtable,prefab_context,supply,bound_source;
} TnpRootCacheIdentity;

static BOOL tnp_root_cache_once(const TnpPrepared *prepared,TnpRootCacheIdentity *out) {
    TnpRootCacheIdentity p={0};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!prepared || !prepared->custom || prepared->source.actual_text ||
       !tte_pointer(prepared->source.source) || prepared->source.source>UINTPTR_MAX-0x1E0u ||
       !tte_pointer(prepared->source.context) || !tte_pointer(prepared->cache_key) ||
       prepared->cache_key>UINTPTR_MAX-0x60u || !tte_pointer(prepared->prefab) ||
       prepared->prefab>UINTPTR_MAX-0xF8u ||
       !read_exact(prepared->source.source,&p.source_vtable,8) || !tte_pointer(p.source_vtable) ||
       !read_exact(prepared->source.source+0xE0,&p.source_context,8) ||
       p.source_context!=prepared->source.context ||
       !read_exact(prepared->source.source+0x1D8,&p.definition,8) ||
       p.definition!=prepared->cache_key ||
       !read_exact(p.definition+0x58,&p.cache,8) || p.cache!=prepared->prefab ||
       !read_exact(p.cache,&p.prefab_vtable,8) || !tte_pointer(p.prefab_vtable) ||
       !read_exact(p.cache+0xE0,&p.prefab_context,8) ||
       p.prefab_context!=prepared->source.context ||
       !read_exact(p.cache+0xE8,&p.supply,8) || !tte_pointer(p.supply) ||
       p.supply>UINTPTR_MAX-0x100u ||
       !read_exact(p.supply+0xF8,&p.bound_source,8) || p.bound_source!=prepared->source.source ||
       !tte_candidate_excluded(prepared->source.context,p.cache) ||
       !tte_extra_binding_current(prepared->source.source,&prepared->extra))return FALSE;
    *out=p;return TRUE;
}

/* Ownership-only RPM proof for a copied custom ROOT. It deliberately does not
 * require focus, an ordinary deadline or hidden flags, so a provider may use
 * it as part of its cleanup guard. It is not a substitute for that provider's
 * serial, exact EXE/thread, saved origin/rootpath or current UI proof. */
static BOOL tnp_root_cache_current(const TnpPrepared *prepared) {
    TnpRootCacheIdentity first={0},repeat={0};
    return tnp_root_cache_once(prepared,&first) &&
           tnp_root_cache_once(prepared,&repeat) && !memcmp(&first,&repeat,sizeof(first));
}

static BOOL tnp_root_source_context(const TteSource *source) {
    uintptr_t first=0,repeat=0;
    return source && tte_pointer(source->source) && source->source<=UINTPTR_MAX-0x1E0u &&
           tte_pointer(source->context) && read_exact(source->source+0xE0,&first,8) &&
           first==source->context && read_exact(source->source+0xE0,&repeat,8) && first==repeat;
}

/* Cache+58 and the prefab's flags may change as intended during BaseRequest.
 * The source's own property definition and plain reference must not switch. */
static BOOL tnp_root_metadata_identity(const TteMetadata *before,const TteMetadata *after) {
    return before && after && before->source_vtable==after->source_vtable &&
           before->creation_record==after->creation_record && before->text_ref==after->text_ref;
}

static TteResult tnp_root_prepare_with_api_hwnd(const TteOps *ops,const TteSource *source,
                                               const TnpRootApi *api,TnpPrepared *out,
                                               TteDocument *plain_out) {
    TteMetadata before={0},after={0};TteExtraBinding extra={0};
    TteData data={0};TteEvent event={0};TnpPrepared prepared={0};
    TteResult result=TTE_UNCONFIRMED;TteRootKind kind=TTE_ROOT_UNCONFIRMED;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(out)SecureZeroMemory(out,sizeof(*out));
    if(plain_out)SecureZeroMemory(plain_out,sizeof(*plain_out));
    tte_stage(TTE_STAGE_ROOT_READY);
    if(!out || !plain_out || !source || !ops || !ops->native_verified ||
       !api || !api->init || !api->base_request || !api->destroy ||
       !ops->native_verified(ops->opaque))return TTE_UNCONFIRMED;
    if(!tte_native_ready(ops,source))return TTE_STALE;
    if(source->actual_text)return TTE_UNCONFIRMED;
    if(!tnp_root_source_context(source))return TTE_STALE;
    tte_stage(TTE_STAGE_ROOT_METADATA);
    result=tte_metadata_result(ops,source,&before);if(result!=TTE_OK)return result;
    tte_stage(TTE_STAGE_ROOT_EXTRA);
    if(!tte_extra_binding_sample(source->source,&extra))
        return ops->source_current(ops->opaque,source)?TTE_UNCONFIRMED:TTE_STALE;
    tte_stage(TTE_STAGE_ROOT_PREFLIGHT);
    if(!tte_native_tooltips_idle(source->context))return TTE_UNCONFIRMED;
    if(!tnp_root_source_context(source) || !tte_extra_binding_current(source->source,&extra) ||
       !tte_native_ready(ops,source))return TTE_STALE;

    api->init(&data);
    event.type=0x1D;event.control[2]=1;event.data=(uintptr_t)&data;
    if(!tnp_root_source_context(source) || !tte_extra_binding_current(source->source,&extra) ||
       !tte_native_tooltips_idle(source->context) || !tte_native_ready(ops,source)) {
        result=TTE_STALE;goto destroy;
    }
    /* The own-property base route has no coordinate-driven inline TEXT hit
     * test and inserts no native tooltip candidate. */
    tte_stage(TTE_STAGE_ROOT_BASE);
    api->base_request(source->source,&event);
    tte_stage(TTE_STAGE_ROOT_AFTER_BASE);
    if(!tte_native_ready(ops,source) || !tnp_root_source_context(source)) {
        result=TTE_STALE;goto destroy;
    }
    if(!tte_extra_binding_current(source->source,&extra)) {
        tte_stage(TTE_STAGE_ROOT_EXTRA_AFTER);result=TTE_STALE;goto destroy;
    }
    result=tte_metadata_result(ops,source,&after);if(result!=TTE_OK)goto destroy;
    if(!tnp_root_metadata_identity(&before,&after)) {result=TTE_STALE;goto destroy;}
    kind=tte_root_event_kind(&data,&extra,&event);result=TTE_UNCONFIRMED;
    if(kind==TTE_ROOT_CUSTOM) {
        tte_stage(TTE_STAGE_ROOT_CUSTOM);
        prepared.source=*source;prepared.prefab=data.widget;
        prepared.cache_key=after.creation_record;prepared.extra=extra;prepared.custom=TRUE;
        if(!ops->prefab_bound) {result=TTE_UNCONFIRMED;goto destroy;}
        if(!prepared.cache_key || after.cached_widget!=prepared.prefab ||
           !tnp_root_cache_current(&prepared) ||
           !ops->prefab_bound(ops->opaque,source,prepared.prefab)) {
            result=TTE_STALE;goto destroy;
        }
        result=TTE_OK;
    } else if(kind==TTE_ROOT_PLAIN && ops->text_ref_read) {
        tte_stage(TTE_STAGE_ROOT_PLAIN);
        if(after.text_ref==data.text && tte_plain_extra_empty(data.text) &&
           ops->text_ref_read(ops->opaque,data.text,plain_out->raw,TTE_RAW_LIMIT) &&
           wmemchr(plain_out->raw,L'\0',TTE_RAW_LIMIT) &&
           tte_native_ready(ops,source) && tte_extra_binding_current(source->source,&extra)) {
            plain_out->source=*source;plain_out->text_ref=data.text;
            plain_out->length=(unsigned)wcslen(plain_out->raw);
            plain_out->extra=extra;plain_out->extra_proved=TRUE;
            plain_out->loaded=plain_out->length!=0;
            if(before.source_vtable==base+TEXT_VTABLE_RVA) {
                plain_out->segment[0]=(TteSegment){source->source,0,plain_out->length};
                plain_out->segment_count=1;
            }
            prepared.source=*source;prepared.extra=extra;
            result=plain_out->loaded?TTE_OK:TTE_UNREADABLE;
        } else result=tte_native_ready(ops,source)?TTE_UNREADABLE:TTE_STALE;
    } else if(kind==TTE_ROOT_ABSENT) {
        uintptr_t builder=0;
        BOOL own_base=before.source_vtable==base+TEXT_VTABLE_RVA ||
            (tte_pointer(before.source_vtable) && before.source_vtable<=UINTPTR_MAX-0x198u &&
             read_exact(before.source_vtable+0x190,&builder,8) && builder==base+TTE_RVA_BASE_REQUEST);
        if(own_base && !after.creation_record && !after.text_ref)result=TTE_NO_TOOLTIP;
    }
destroy:
    /* Local native data must be destroyed once after Init even when an
     * ordinary deadline/focus guard failed. The outer HWND actor owns SEH;
     * this function does not retry a faulted constructor, request or cleanup. */
    api->destroy(&data);
    SecureZeroMemory(&data,sizeof(data));SecureZeroMemory(&event,sizeof(event));
    if(result==TTE_OK || result==TTE_NO_TOOLTIP) {
        TteMetadata final={0};
        TteResult metadata_result=tte_metadata_result(ops,source,&final);
        if(metadata_result!=TTE_OK || !tnp_root_metadata_identity(&before,&final) ||
           !tnp_root_source_context(source) || !tte_extra_binding_current(source->source,&extra) ||
           !tte_native_tooltips_idle(source->context))result=TTE_STALE;
        else if(result==TTE_OK && prepared.custom &&
                (final.cached_widget!=prepared.prefab || !tnp_root_cache_current(&prepared) ||
                 !ops->prefab_bound(ops->opaque,source,prepared.prefab)))result=TTE_STALE;
        else if(result==TTE_OK && !prepared.custom &&
                !tte_document_current(ops,plain_out))result=TTE_STALE;
        else if(result==TTE_NO_TOOLTIP && (final.creation_record || final.text_ref))result=TTE_STALE;
        if(!tte_native_ready(ops,source))result=TTE_STALE;
    }
    if(result==TTE_OK) {
        *out=prepared;tte_stage(TTE_STAGE_ROOT_DONE);
        if(prepared.custom)SecureZeroMemory(plain_out,sizeof(*plain_out));
    } else {
        SecureZeroMemory(out,sizeof(*out));SecureZeroMemory(plain_out,sizeof(*plain_out));
        if(result==TTE_NO_TOOLTIP)tte_stage(TTE_STAGE_ROOT_DONE);
    }
    SecureZeroMemory(&prepared,sizeof(prepared));SecureZeroMemory(&extra,sizeof(extra));
    return result;
}

static TteResult tnp_root_prepare_hwnd(const TteOps *ops,const TteSource *source,
                                      TnpPrepared *out,TteDocument *plain_out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    const TnpRootApi api={(TteNativeInit)(base+TTE_RVA_DATA_INIT),
                         (TteNativeBaseRequest)(base+TTE_RVA_BASE_REQUEST),
                         (TteNativeDestroy)(base+TTE_RVA_DATA_DESTROY)};
    return tnp_root_prepare_with_api_hwnd(ops,source,&api,out,plain_out);
}
#endif
