#ifndef EU5ACCESS_TOOLTIP_NATURAL_READ
#define EU5ACCESS_TOOLTIP_NATURAL_READ
_Static_assert(TTE_ANCESTOR_CHILD_LIMIT==TNF_PATH_CHILD_LIMIT,"same bounded natural ancestor path");
/* Include after tooltip_engine.inc and tooltip_natural_frame.inc. Pure RPM:
 * no observer registration, native evaluator, getter, setter, Show or Hide.
 * A document is a saved natural-frame frontier, not a new hidden-tree prune.
 * TteOps.source_current/prefab_bound and the canvas callback must be resident,
 * pure read adapters usable by the worker; do not retain callback-local guarded
 * transport ops here. Completion/publication is owned by the transaction. */
typedef struct TnrContext {
    TteOps ops;TteSource source;TnfOrigin origin;uintptr_t prefab;
    int (*canvas_ready)(void *,uintptr_t,uintptr_t,int);void *canvas_opaque;
    volatile LONG lock,reason;
    TnfResult failure_result; /* Accessed only by the admitted semantic read. */
    char bytes[TTE_TEXT_LIMIT+1u],repeat[TTE_TEXT_LIMIT+1u];
    WCHAR text[TTE_TEXT_LIMIT];
} TnrContext;
typedef struct TnrDocument {TteDocument document;TnfProof proof;} TnrDocument;
typedef enum TnrCurrent {TNR_CURRENT,TNR_BUSY,TNR_CHANGED} TnrCurrent;
enum {TNR_REASON_NONE,TNR_REASON_SOURCE,TNR_REASON_CLASS,TNR_REASON_PRIVATE,
    TNR_REASON_PROPERTY,TNR_REASON_BOOL,TNR_REASON_MODEL,TNR_REASON_CAPTURED,
    TNR_REASON_TEXT,TNR_REASON_FRONTIER,TNR_REASON_SEMANTIC,TNR_REASON_LIMIT,TNR_REASON_FRAME};
typedef enum TnrClass {TNR_CLASS_UNKNOWN,TNR_CLASS_CONTAINER,TNR_CLASS_TEXT} TnrClass;
typedef struct TnrBindings {
    TteTypedBinding typed;TteInfoSnapshot info;TteInfoBinding info_binding;
    TteExtraBinding extra;BOOL extra_proved;TteGameBinding game;
} TnrBindings;
static BOOL tnr_fail_as(TnrContext *c,LONG reason,TnfResult result) {
    ttd_fail(TTD_READER_REASON,(unsigned)reason,0,0,0,0);
    c->failure_result=result;InterlockedExchange(&c->reason,reason);return FALSE;
}
static BOOL tnr_fail(TnrContext *c,LONG reason) {
    TnfResult result=reason==TNR_REASON_LIMIT?TNF_LIMIT:
        reason==TNR_REASON_PRIVATE?TNF_UNSUPPORTED:
        reason==TNR_REASON_FRONTIER?TNF_GRAPH_CHANGED:
        reason==TNR_REASON_SOURCE?TNF_IDENTITY:TNF_SEMANTIC_CHANGED;
    return tnr_fail_as(c,reason,result);
}
static BOOL tnr_enter(TnrContext *c) {return InterlockedCompareExchange(&c->lock,1,0)==0;}
static void tnr_leave(TnrContext *c) {
    SecureZeroMemory(c->bytes,sizeof(c->bytes));SecureZeroMemory(c->repeat,sizeof(c->repeat));
    SecureZeroMemory(c->text,sizeof(c->text));InterlockedExchange(&c->lock,0);
}
static void tnr_initialize(TnrContext *c,const TteOps *ops,const TteSource *source,
                           const TnfOrigin *origin,uintptr_t prefab) {
    ZeroMemory(c,sizeof(*c));c->ops=*ops;c->source=*source;c->origin=*origin;c->prefab=prefab;
}
static void tnr_set_canvas(TnrContext *c,int (*ready)(void *,uintptr_t,uintptr_t,int),void *opaque) {
    c->canvas_ready=ready;c->canvas_opaque=opaque;
}
static BOOL tnr_identity_current(TnrContext *c) {
    return c && c->ops.source_current && c->ops.prefab_bound &&
        c->origin.serial && c->origin.hwnd_thread &&
        c->origin.source==c->source.source && c->origin.context==c->source.context &&
        c->origin.prefab==c->prefab && c->origin.generation==c->source.generation &&
        c->ops.source_current(c->ops.opaque,&c->source) &&
        tte_cache_owned(&c->source,c->prefab) &&
        tte_native_tooltips_idle(c->source.context) &&
        c->ops.prefab_bound(c->ops.opaque,&c->source,c->prefab);
}
/* A worker may read a later completed frame. It must not span an active
 * natural update, nor require that the historical completion tick persist. */
static TnrCurrent tnr_frame_status(TnrContext *c,uint16_t *frame) {
    unsigned char before=8,after=8;
    if(!read_exact(c->source.context+0x168,&before,1))return TNR_CHANGED;
    if(before&8u)return TNR_BUSY;
    if(!read_exact(c->source.context+0x4C4,frame,2) ||
       !read_exact(c->source.context+0x168,&after,1))return TNR_CHANGED;
    return after&8u?TNR_BUSY:TNR_CURRENT;
}
static BOOL tnr_node_idle(TnrContext *c,uintptr_t widget,uintptr_t supply) {
    uint32_t pending=1;
    return (read_exact(widget+0x274,&pending,4) && !pending &&
        (!supply || tte_refresh_idle(widget,supply,0))) || tnr_fail(c,TNR_REASON_FRONTIER);
}
static BOOL tnr_bindings_sample(TnrContext *c,TnrBindings *out) {
    TnrBindings b={0};
    if(!tnr_identity_current(c))return tnr_fail(c,TNR_REASON_SOURCE);
    if(!c->source.actual_text) {
        if(!tte_extra_binding_sample(c->source.source,&b.extra))return tnr_fail(c,TNR_REASON_MODEL);
        b.extra_proved=TRUE;
    } else if(!tte_typed_binding_sample(c->prefab,&b.typed) ||
              !tte_info_sentinel(c->source.manager,c->source.native_info,NULL,&b.info) ||
              !tte_info_binding_sample(c->prefab,c->source.native_info,&b.info_binding))
        return tnr_fail(c,TNR_REASON_MODEL);
    if(c->source.game_info && !tte_game_binding_sample(&c->source,c->prefab,&b.game))
        return tnr_fail(c,TNR_REASON_MODEL);
    *out=b;return TRUE;
}
/* Widget+198 is a GUI identifier, never the editor/body at+3C8. Follow the
 * same 16-byte tagged CString contract as pdx_string.inc (371EA90/2BD86A0):
 * byte15 selects inline/heap, heap8 is length and heap12 tagged capacity.
 * Validate both samples in resident scratch; only the private ID is compared,
 * no identifier is returned/logged, and tnr_leave clears these buffers. */
static BOOL tnr_not_private(TnrContext *c,uintptr_t widget) {
    static const char denied[]="sdk_editbox";unsigned char head[16],again[16];
    uintptr_t pointer=0;uint32_t length=0,capacity=0;
    if(!read_exact(widget+0x198u,head,sizeof(head)))return tnr_fail(c,TNR_REASON_CLASS);
    if(!(head[15]&0x80u)) {
        length=head[15];
        if(length>14u || head[length] || (length && memchr(head,0,length)))
            return tnr_fail(c,TNR_REASON_CLASS);
        memcpy(c->bytes,head,(SIZE_T)length+1u);
    } else {
        memcpy(&pointer,head,8);memcpy(&length,head+8,4);memcpy(&capacity,head+12,4);
        capacity&=0x7FFFFFFFu;
        if(length>TTE_TEXT_LIMIT || capacity<=length || !tte_pointer(pointer) ||
           pointer>0x00007FFFFFFFFFFFULL-(uintptr_t)length-1u ||
           !read_exact(pointer,c->bytes,(SIZE_T)length+1u) || c->bytes[length] ||
           (length && memchr(c->bytes,0,length)) ||
           !read_exact(pointer,c->repeat,(SIZE_T)length+1u) ||
           memcmp(c->bytes,c->repeat,(SIZE_T)length+1u))return tnr_fail(c,TNR_REASON_CLASS);
    }
    if(!read_exact(widget+0x198u,again,sizeof(again)) || memcmp(head,again,sizeof(head)))
        return tnr_fail(c,TNR_REASON_CLASS);
    if(length==sizeof(denied)-1u && !memcmp(c->bytes,denied,sizeof(denied)))
        return tnr_fail(c,TNR_REASON_PRIVATE);
    return TRUE;
}
/* These are reviewed common dispatch families, not tooltip/body-name lists.
 * Matching a random non-TEXT vtable or a code-looking slot is insufficient. */
static TnrClass tnr_classify(TnrContext *c,uintptr_t widget,uintptr_t vt,uint64_t *stamp) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),dispatch=0,apply=0,flush=0,again=0;
    static const uint32_t apply_rva[]={0xE0DA10u,0xE10DF0u,0xE10470u,0xE09DE0u,
        0xE0C490u,0xE0AFC0u,0xDB3650u,0x322A2F0u,0x328EC50u,0x328DF00u,
        0x32832B0u,0x30E1EB0u,0x3237E40u};
    BOOL known=FALSE;TnfResult refusal=TNF_IDENTITY;
    ttd_context.reader_step=1;
    if(!tnr_not_private(c,widget))return TNR_CLASS_UNKNOWN;
#define TNR_CLASS_CHECK(expr,step,result) do {ttd_context.reader_step=step;if(!(expr)){refusal=result;goto unknown;}}while(0)
    TNR_CLASS_CHECK(read_exact(widget,&again,8),2u,TNF_SEMANTIC_CHANGED);
    TNR_CLASS_CHECK(again==vt,3u,TNF_IDENTITY);
    TNR_CLASS_CHECK(read_exact(vt+0x70,&dispatch,8),4u,TNF_SEMANTIC_CHANGED);
    TNR_CLASS_CHECK(dispatch==base+0x30E1E90u,5u,TNF_UNSUPPORTED);
    TNR_CLASS_CHECK(read_exact(vt+0x78,&apply,8),6u,TNF_SEMANTIC_CHANGED);
    TNR_CLASS_CHECK(read_exact(vt+0xC8,&flush,8),7u,TNF_SEMANTIC_CHANGED);
    TNR_CLASS_CHECK(flush==base+0xAE3000u || flush==base+0x322A970u,8u,TNF_UNSUPPORTED);
    for(unsigned i=0;i<sizeof(apply_rva)/sizeof(apply_rva[0]);++i)
        if(apply==base+apply_rva[i])known=TRUE;
    /* Exact CPdxGuiContainer contract: Ghidra312F780/pdata1C4 and independent
     * instructions, 20261020. It delegates ordinary widget properties to
     * 30E1EB0. Its extra2F/3CA properties remain unsupported below. We never
     * call this method, and do not admit arbitrary VTs sharing that slot. */
    if(vt==base+0x656D6E8u && apply==base+0x312F780u)known=TRUE;
    /* C0DB ScrollVBox DB2240:2E9, full Ghidra + instructions, 20261021.
     * Ordinary properties delegate unchanged-this to reviewed VBox E10470.
     * The five extra properties have a separate passive applied-state proof
     * below. This exact pair does not admit other scroll/RTTI families. */
    if(vt==base+0x630CA38u && apply==base+0xDB2240u)known=TRUE;
    TNR_CLASS_CHECK(known,9u,TNF_UNSUPPORTED);
    if(vt==base+TEXT_VTABLE_RVA) {
        TNR_CLASS_CHECK(apply==base+0xE0DA10u || apply==base+0x3237E40u,10u,TNF_UNSUPPORTED);
        if(stamp) {uintptr_t route[]={vt,dispatch,apply,flush};tte_capture_hash(stamp,route,sizeof(route));}
        return TNR_CLASS_TEXT;
    }
    TNR_CLASS_CHECK(apply!=base+0xE0DA10u && apply!=base+0x3237E40u,11u,TNF_UNSUPPORTED);
#undef TNR_CLASS_CHECK
    if(stamp) {uintptr_t route[]={vt,dispatch,apply,flush};tte_capture_hash(stamp,route,sizeof(route));}
    return TNR_CLASS_CONTAINER;
unknown:tnr_fail_as(c,TNR_REASON_CLASS,refusal);return TNR_CLASS_UNKNOWN;
}
/* Exact tagged CString at actual TEXT+3C8, retained only in resident scratch.
 * Both bytes and header are sampled twice before UTF-8 decoding. */
static BOOL tnr_text_read(TnrContext *c,uintptr_t widget,unsigned *length) {
    unsigned char head[16],again[16];uintptr_t pointer=0,vt=0;uint32_t size=0,capacity=0;
    *length=0;ZeroMemory(c->text,sizeof(c->text));
    if(!read_exact(widget,&vt,8) || vt!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA ||
       !read_exact(widget+0x3C8u,head,16))return tnr_fail(c,TNR_REASON_TEXT);
    if(!(head[15]&0x80u)) {
        size=head[15];if(size>14u || head[size] || (size && memchr(head,0,size)))return tnr_fail(c,TNR_REASON_TEXT);
        memcpy(c->bytes,head,size+1u);
    } else {
        memcpy(&pointer,head,8);memcpy(&size,head+8,4);memcpy(&capacity,head+12,4);capacity&=0x7FFFFFFFu;
        if(size>TTE_TEXT_LIMIT || capacity<=size || !tte_pointer(pointer) ||
           pointer>UINTPTR_MAX-size-1u || !read_exact(pointer,c->bytes,(SIZE_T)size+1u) ||
           c->bytes[size] || (size && memchr(c->bytes,0,size)) ||
           !read_exact(pointer,c->repeat,(SIZE_T)size+1u) || memcmp(c->bytes,c->repeat,(SIZE_T)size+1u))
            return tnr_fail(c,TNR_REASON_TEXT);
    }
    if(!read_exact(widget+0x3C8u,again,16) || memcmp(head,again,16))return tnr_fail(c,TNR_REASON_TEXT);
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,c->bytes,-1,c->text,TTE_TEXT_LIMIT);
    if(n<=0)return tnr_fail(c,TNR_REASON_TEXT);*length=(unsigned)n-1u;return TRUE;
}
/* MODEL_DETAIL uses property=entry index, category=public model type,
 * result=tag | final<<8. No model pointer, payload or string is exported. */
static BOOL tnr_model_failure(TnrContext *c,unsigned step,unsigned index,uint32_t type,
                               unsigned tag,unsigned final,TnfResult result) {
    (void)tnr_fail_as(c,TNR_REASON_MODEL,result);
    unsigned property=ttd_context.property,category=ttd_context.category;
    ttd_context.property=index;ttd_context.category=type;ttd_context.reader_step=step;
    ttd_fail(TTD_MODEL_DETAIL,step,tag|(final<<8u),0,0,0);
    ttd_context.property=property;ttd_context.category=category;return FALSE;
}
/* Fill the remaining unknown-model diagnostic without touching its payload.
 * Emit only a repeated pair of image descriptor/getter metadata. It neither
 * admits this model nor invokes its getter. Clause22: vt=descriptor,
 * result=getter RVA, detail=tag|final<<8, category=type, property=index.
 * The exact refusal step is preserved. Incomplete metadata leaves clause20. */
static void tnr_model_route(uintptr_t entry,unsigned index,uint32_t type,unsigned tag,unsigned final) {
    if(!ttd_bucket() || (tag!=2u && tag!=3u))return;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),descriptor=0,getter=0,again=0,repeat=0;
    if(!read_exact(entry,&descriptor,8) || !read_exact(entry+0x28u,&getter,8) ||
       (descriptor&~(uintptr_t)1u)<base || (descriptor&~(uintptr_t)1u)-base>144310272u-8u ||
       ((descriptor&~(uintptr_t)1u)&7u) || getter<base || getter-base>=144310272u ||
       !read_exact(entry,&again,8) || again!=descriptor ||
       !read_exact(entry+0x28u,&repeat,8) || repeat!=getter)return;
    TtdContext saved=ttd_context;
    ttd_context.vtable=descriptor&~(uintptr_t)1u;
    ttd_context.property=index;ttd_context.category=type;
    ttd_fail(TTD_MODEL_ROUTE,tag|(final<<8u),(unsigned)(getter-base),0,0,0);
    ttd_context=saved;
}
/* Reviewed CPdxPtr tooltip model family, not icon/country exceptions.
 * C0DB full extract/descriptor/registration Ghidra + instructions:
 * TitleDesc EB33C0:6D/EDB980:5B/1259E0:F7 (20261020), BlockList
 * EB3120:6D/EDBAA0:5B/128C90:F7 (20261021, session56 model399).
 * Each registration pins its own dynamic type to the exact extractor and
 * SAnyType descriptor. The common inline/indirect representation is proved
 * by both full extractors, never inferred from RTTI or the tag alone.
 * We only stamp its active pointer representation. No getter, evaluator,
 * reference-count operation, pointed-to strings or payload is accessed.
 * Unknown tag2 families still refuse; the separate exact TPdxRef variant
 * below does not reuse CPdxPtr semantics. */
static BOOL tnr_owned_tooltip_model_stamp(TnrContext *c,uintptr_t entry,unsigned index,
                                       uint32_t type,unsigned final,uint64_t *stamp) {
    static const struct {uint32_t descriptor,getter,vtable,type;} routes[]={
        {0x75EE000u,0xEB33C0u,0x6325760u,0x8417404u},
        {0x75EE0E8u,0xEB3120u,0x6325900u,0x84175E4u}
    };
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),descriptor=0,getter=0,vt=0;
    uintptr_t representation=entry+8u,pointer=0;uint32_t registered=0;unsigned route=0;
    if(!read_exact(entry,&descriptor,8) || !read_exact(entry+0x28u,&getter,8))
        return tnr_model_failure(c,38u,index,type,2u,final,TNF_SEMANTIC_CHANGED);
    for(;route<sizeof(routes)/sizeof(routes[0]);++route)
        if((descriptor&~(uintptr_t)1u)==base+routes[route].descriptor && getter==base+routes[route].getter)break;
    if(route==sizeof(routes)/sizeof(routes[0]))
        return tnr_model_failure(c,38u,index,type,2u,final,TNF_UNSUPPORTED);
    if(!read_exact(base+routes[route].type,&registered,4) || !read_exact(base+routes[route].descriptor,&vt,8))
        return tnr_model_failure(c,39u,index,type,2u,final,TNF_SEMANTIC_CHANGED);
    if(type!=registered || vt!=base+routes[route].vtable)
        return tnr_model_failure(c,39u,index,type,2u,final,TNF_UNSUPPORTED);
    if((descriptor&1u) && (!read_exact(entry+8u,&representation,8) || !tte_pointer(representation)))
        return tnr_model_failure(c,40u,index,type,2u,final,TNF_SEMANTIC_CHANGED);
    if(!read_exact(representation,&pointer,8) || (pointer && !tte_pointer(pointer)))
        return tnr_model_failure(c,41u,index,type,2u,final,TNF_SEMANTIC_CHANGED);
    tte_capture_hash(stamp,&descriptor,8);tte_capture_hash(stamp,&getter,8);
    tte_capture_hash(stamp,&vt,8);tte_capture_hash(stamp,&registered,4);tte_capture_hash(stamp,&representation,8);
    tte_capture_hash(stamp,&pointer,8);return TRUE;
}
/* C0DB full Ghidra/instructions:41AD770:6A -> B46AF0:5B and943F50:B6;
 * registration54DD20:F7 pins the output type at8355E44. This is the
 * TPdxRef<CReligion> conversion, not arbitrary tag3. Resolve only its public
 * full-reference identity in the typed database; never invoke the converter,
 * touch fallback objects, strings, formatters, or payload beyond full ID+8.
 * The source/frontier scope and final2 own freshness across these reads. */
static BOOL tnr_religion_ref_model_stamp(TnrContext *c,uintptr_t entry,unsigned index,
                                         uint32_t type,unsigned final,uint64_t *stamp) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),descriptor=0,getter=0,vt=0;
    uintptr_t representation=entry+8u,database=0,array=0,object=0;
    uint32_t registered=0,reference=0,count=0,full=0;
    if(!read_exact(entry,&descriptor,8) || !read_exact(entry+0x28u,&getter,8))
        return tnr_model_failure(c,42u,index,type,3u,final,TNF_SEMANTIC_CHANGED);
    if((descriptor&~(uintptr_t)1u)!=base+0x75ED540u || getter!=base+0x41AD770u)
        return tnr_model_failure(c,42u,index,type,3u,final,TNF_UNSUPPORTED);
    if(!read_exact(base+0x8355E44u,&registered,4) || !read_exact(base+0x75ED540u,&vt,8))
        return tnr_model_failure(c,43u,index,type,3u,final,TNF_SEMANTIC_CHANGED);
    if(type!=registered || vt!=base+0x62CA300u)
        return tnr_model_failure(c,43u,index,type,3u,final,TNF_UNSUPPORTED);
    if((descriptor&1u) && (!read_exact(entry+8u,&representation,8) || !tte_pointer(representation)))
        return tnr_model_failure(c,44u,index,type,3u,final,TNF_SEMANTIC_CHANGED);
    if(!read_exact(representation,&reference,4) || reference==UINT32_MAX ||
       !read_exact(base+0x83515E0u,&database,8) || !tte_pointer(database) ||
       !read_exact(database+0x30u,&array,8) || !tte_pointer(array) ||
       !read_exact(database+0x3Cu,&count,4) || count>0x1000000u ||
       (reference&0xFFFFFFu)>=count ||
       array>UINTPTR_MAX-(uintptr_t)count*16u ||
       !read_exact(array+(uintptr_t)(reference&0xFFFFFFu)*16u+8u,&object,8) || !tte_pointer(object) ||
       !read_exact(object+8u,&full,4) || full!=reference)
        return tnr_model_failure(c,45u,index,type,3u,final,TNF_SEMANTIC_CHANGED);
    tte_capture_hash(stamp,&descriptor,8);tte_capture_hash(stamp,&getter,8);
    tte_capture_hash(stamp,&vt,8);tte_capture_hash(stamp,&registered,4);
    tte_capture_hash(stamp,&representation,8);tte_capture_hash(stamp,&reference,4);
    tte_capture_hash(stamp,&database,8);tte_capture_hash(stamp,&array,8);
    tte_capture_hash(stamp,&count,4);tte_capture_hash(stamp,&object,8);
    tte_capture_hash(stamp,&full,4);return TRUE;
}
static BOOL tnr_models_stamp(TnrContext *c,uintptr_t supply,uint64_t *stamp) {
    TteCaptureHead head={0},again={0};
    if(!supply)return TRUE;
    if(!tte_capture_head(supply+0x90u,TTE_TYPED_LIMIT,64u,&head))
        return tnr_model_failure(c,31u,0,0,0,0,TNF_SEMANTIC_CHANGED);
    tte_capture_hash(stamp,&head,sizeof(head));
    for(unsigned i=0;i<head.count;++i) {
        uintptr_t entry=head.array+(uintptr_t)i*64u,pointer=0;uint32_t type=0;unsigned char tag=0,final=0;
        if(!read_exact(entry+0x38,&type,4))return tnr_model_failure(c,32u,i,0,0,0,TNF_SEMANTIC_CHANGED);
        if(!read_exact(entry+0x30,&tag,1))return tnr_model_failure(c,33u,i,type,0,0,TNF_SEMANTIC_CHANGED);
        if(!read_exact(entry+0x3C,&final,1))return tnr_model_failure(c,34u,i,type,tag,0,TNF_SEMANTIC_CHANGED);
        if(final>1u || tag>3u) {
            BOOL result=tnr_model_failure(c,35u,i,type,tag,final,TNF_UNSUPPORTED);
            tnr_model_route(entry,i,type,tag,final);return result;
        }
        tte_capture_hash(stamp,&type,4);tte_capture_hash(stamp,&tag,1);tte_capture_hash(stamp,&final,1);
        /* Borrowed pointer identity is public model metadata, not its payload.
         * Unknown converters/owned variants cannot be observed as passively
         * equivalent models. Never dereference these model targets here. */
        if(tag==1u) {
            if(!read_exact(entry,&pointer,8) || (pointer && !tte_pointer(pointer)))
                return tnr_model_failure(c,36u,i,type,tag,final,TNF_SEMANTIC_CHANGED);
            tte_capture_hash(stamp,&pointer,8);
        }
        if(tag==2u && !tnr_owned_tooltip_model_stamp(c,entry,i,type,final,stamp)) {
            tnr_model_route(entry,i,type,tag,final);return FALSE;
        }
        if(tag==3u && !tnr_religion_ref_model_stamp(c,entry,i,type,final,stamp)) {
            tnr_model_route(entry,i,type,tag,final);return FALSE;
        }
    }
    return (tte_capture_head(supply+0x90u,TTE_TYPED_LIMIT,64u,&again) &&
        !memcmp(&head,&again,sizeof(head))) || tnr_model_failure(c,37u,0,0,0,0,TNF_SEMANTIC_CHANGED);
}
/* One diagnostic at the measured Icon/19F refusal. IconApply32832B0 forwards
 * to widget+D0.VT10 after the common widget route. This records only that
 * receiver's identity and method, never a model/texture/string payload or a
 * call. It cannot admit the property. A complete sample is repeated locally;
 * a changed/unreadable route exports no pointer or method as confirmed. */
static void tnr_icon_property_route(uintptr_t widget,uint32_t property,unsigned scope) {
    if(property!=0x19Fu || scope!=TTE_PROPERTY_WIDGET || !ttd_bucket())return;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,renderer=0,renderer_vt=0,method=0;
    uintptr_t again=0,again_vt=0,again_method=0;unsigned detail=0;
    if(!read_exact(widget,&vt,8) || vt!=base+0x657F3A8u)return;
    if(read_exact(widget+0xD0u,&renderer,8) && tte_pointer(renderer)) {
        detail=1u;
        if(read_exact(renderer,&renderer_vt,8) && renderer_vt>=base && renderer_vt-base<144310272u) {
            detail=3u;
            if(read_exact(renderer_vt+0x10u,&method,8) && method>=base && method-base<144310272u) {
                detail=7u;
                if(read_exact(widget+0xD0u,&again,8) && again==renderer &&
                   read_exact(renderer,&again_vt,8) && again_vt==renderer_vt &&
                   read_exact(renderer_vt+0x10u,&again_method,8) && again_method==method &&
                   read_exact(widget,&again,8) && again==vt)detail=15u;
            }
        }
    }
    uintptr_t saved_vt=ttd_context.vtable;unsigned saved_step=ttd_context.reader_step;
    ttd_context.vtable=detail==15u?renderer_vt:0;ttd_context.reader_step=40u;
    ttd_fail(TTD_PROPERTY_ROUTE,detail,detail==15u?(unsigned)(method-base):0u,0,0,0);
    ttd_context.vtable=saved_vt;ttd_context.reader_step=saved_step;
}
/* Exact Uber string family3310/3A2F: declaration DBBB50:227E.
 * Widget E09DE0:414 -> E25690:145 uses368/398/3B8. VBox E10470:414
 * and HBox E10DF0:414 -> E26310:145 use3B0/3E0/400. ScrollVBox
 * DB2240:2E9 delegates unchanged-this to E10470 (call DB2502), same layout.
 * Full Ghidra and
 * independent instructions confirm each route/layout; RTTI alone does not.
 * Observe applied CString/controller/dirty byte, never invoke setters,
 * controller callbacks or expressions. Semantic samples/final2 reject
 * changed state even with an identical visible body. Unknown VTs refuse. */
static BOOL tnr_uber_string_stamp(TnrContext *c,uintptr_t widget,uint64_t *stamp) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,apply=0,controller=0,controller_vt=0;
    uintptr_t state=0,controller_at=0,pending_at=0,expected_apply=0;
    unsigned char head[16],again[16],pending=0;unsigned length=0;uint32_t capacity=0;
    ttd_context.reader_step=26u;
    if(!read_exact(widget,&vt,8))
        return tnr_fail(c,TNR_REASON_PROPERTY);
    if(vt==base+0x6315CE8u) {
        expected_apply=base+0xE09DE0u;state=widget+0x368u;controller_at=widget+0x398u;pending_at=widget+0x3B8u;
    } else if(vt==base+0x630FE00u || vt==base+0x630F7E0u || vt==base+0x630CA38u) {
        expected_apply=base+(vt==base+0x630FE00u?0xE10470u:
            vt==base+0x630F7E0u?0xE10DF0u:0xDB2240u);
        state=widget+0x3B0u;controller_at=widget+0x3E0u;pending_at=widget+0x400u;
    } else return tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
    if(!read_exact(vt+0x78u,&apply,8))return tnr_fail(c,TNR_REASON_PROPERTY);
    if(apply!=expected_apply)
        return tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
    if(!read_exact(state,head,16) || !read_exact(controller_at,&controller,8) ||
       !read_exact(pending_at,&pending,1) || (controller &&
       (!tte_pointer(controller) || !read_exact(controller,&controller_vt,8) || !tte_pointer(controller_vt))))
        return tnr_fail(c,TNR_REASON_PROPERTY);
    if(!(head[15]&0x80u)) {
        length=head[15];
        if(length>14u || head[length] || (length && memchr(head,0,length)))
            return tnr_fail(c,TNR_REASON_PROPERTY);
        memcpy(c->bytes,head,(SIZE_T)length+1u);
    } else {
        uintptr_t pointer=0;memcpy(&pointer,head,8);memcpy(&length,head+8,4);memcpy(&capacity,head+12,4);
        capacity&=0x7FFFFFFFu;
        if(length>TTE_TEXT_LIMIT || capacity<=length || !tte_pointer(pointer) ||
           pointer>0x00007FFFFFFFFFFFULL-(uintptr_t)length-1u ||
           !read_exact(pointer,c->bytes,(SIZE_T)length+1u) || c->bytes[length] ||
           (length && memchr(c->bytes,0,length)))return tnr_fail(c,TNR_REASON_PROPERTY);
    }
    if(!read_exact(state,again,16) || memcmp(head,again,16))
        return tnr_fail(c,TNR_REASON_PROPERTY);
    tte_capture_hash(stamp,&vt,8);tte_capture_hash(stamp,&apply,8);
    tte_capture_hash(stamp,head,16);tte_capture_hash(stamp,c->bytes,(SIZE_T)length+1u);
    tte_capture_hash(stamp,&controller,8);tte_capture_hash(stamp,&controller_vt,8);
    tte_capture_hash(stamp,&pending,1);return TRUE;
}
/* ScrollVBox's own applied state, not expression/Any conversion. Full C0DB
 * DB2240:2E9 Ghidra and independent instructions: 32C/32D use E2BD80,
 * 3EB/615 use B0AA10 and apply float components at414/418. 35B uses E403D0
 * and stores a borrowed scrollbar at408 before callback/visibility work.
 * Observe those fields only; never invoke any converter, getter, callback
 * registration or setter. The borrowed pointer is identity, not authority
 * to dereference/activate its target. Other classes and scopes refuse. */
static BOOL tnr_scroll_layout_stamp(TnrContext *c,uintptr_t widget,unsigned property,uint64_t *stamp) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,apply=0,scrollbar=0;
    uint64_t applied=0;
    ttd_context.reader_step=43u;
    if(!read_exact(widget,&vt,8))return tnr_fail(c,TNR_REASON_PROPERTY);
    if(vt!=base+0x630CA38u)return tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
    if(!read_exact(vt+0x78u,&apply,8))return tnr_fail(c,TNR_REASON_PROPERTY);
    if(apply!=base+0xDB2240u)return tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
    ttd_context.reader_step=44u;
    if(property==0x35Bu) {
        if(!read_exact(widget+0x408u,&scrollbar,8) || (scrollbar && !tte_pointer(scrollbar)))
            return tnr_fail(c,TNR_REASON_PROPERTY);
        tte_capture_hash(stamp,&scrollbar,8);
    } else if(property==0x32Cu || property==0x32Du || property==0x3EBu || property==0x615u) {
        if(!read_exact(widget+0x414u,&applied,8))return tnr_fail(c,TNR_REASON_PROPERTY);
        tte_capture_hash(stamp,&applied,8);
    } else return tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
    tte_capture_hash(stamp,&vt,8);tte_capture_hash(stamp,&apply,8);
    tte_capture_hash(stamp,&property,sizeof(property));return TRUE;
}
/* C0DB, measured receiver in session54 twice: Icon -> D0/VT10 ->
 * ImageSprite32B4500:BC -> common3283D10:7CC -> getter3237320:27C.
 * Complete Ghidra flow + independent instructions confirm that19F applies
 * a ref-counted texture pointer at renderer+60+30. Stamp only that applied
 * pointer and exact receiver route. Do not invoke the getter (which can
 * allocate/retain), read resource payload or interpret arbitrary Any data.
 * This is not the similarly named scoped texture-property callback route. */
static BOOL tnr_icon_texture_stamp(TnrContext *c,uintptr_t widget,uint64_t *stamp) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,apply=0,renderer=0,renderer_vt=0,method=0,texture=0;
    ttd_context.reader_step=41u;
    if(!read_exact(widget,&vt,8) || !read_exact(widget+0xD0u,&renderer,8) || !tte_pointer(renderer) ||
       renderer>UINTPTR_MAX-0x98u || !read_exact(renderer,&renderer_vt,8))
        return tnr_fail(c,TNR_REASON_PROPERTY);
    if(vt!=base+0x657F3A8u || renderer_vt!=base+0x65824E0u)
        return tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
    if(!read_exact(vt+0x78u,&apply,8) || !read_exact(renderer_vt+0x10u,&method,8))
        return tnr_fail(c,TNR_REASON_PROPERTY);
    if(apply!=base+0x32832B0u || method!=base+0x32B4500u)
        return tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
    ttd_context.reader_step=42u;
    if(!read_exact(renderer+0x90u,&texture,8) || (texture && !tte_pointer(texture)))
        return tnr_fail(c,TNR_REASON_PROPERTY);
    uintptr_t state[]={widget,vt,apply,renderer,renderer_vt,method,texture};
    tte_capture_hash(stamp,state,sizeof(state));return TRUE;
}
static BOOL tnr_properties_stamp(TnrContext *c,uintptr_t widget,uint64_t *stamp,BOOL *direct_visible) {
    TtePropertyLists lists={0},again={0};unsigned visible=0;
    if(!tte_property_lists(widget,&lists))return tnr_fail(c,TNR_REASON_PROPERTY);
    tte_capture_hash(stamp,&lists,sizeof(lists));
    for(unsigned l=0;l<4u;++l)for(unsigned i=0;i<lists.list[l].count;++i) {
        uintptr_t entry=lists.list[l].array+(uintptr_t)i*0x1D8u,expression=0,tag=0,vt=0;
        uint32_t property=0;TtePropertyTarget target={0};unsigned char value=2;
        ttd_context.reader_step=20u;ttd_context.property=0;ttd_context.category=0;
        if(!read_exact(entry+0x20,&property,4))return tnr_fail(c,TNR_REASON_PROPERTY);
        ttd_context.property=property;ttd_context.reader_step=21u;
        if(!read_exact(entry+0x188,&expression,8) || !tte_property_target(widget,entry,&target))
            return tnr_fail(c,TNR_REASON_PROPERTY);
        ttd_context.category=target.scope;ttd_context.reader_step=22u;
        if(target.scope==TTE_PROPERTY_TEXTURE && property!=0x306u)return tnr_fail(c,TNR_REASON_PROPERTY);
        if(target.scope==TTE_PROPERTY_MODIFIER && property!=0x306u && property!=0x3E8u)
            return tnr_fail(c,TNR_REASON_PROPERTY);
        if(target.scope==TTE_PROPERTY_MODIFIER) {uintptr_t owner=0;
            if(!read_exact(target.inner+0x18,&owner,8) || owner!=widget)return tnr_fail(c,TNR_REASON_PROPERTY);
            tte_capture_hash(stamp,&owner,8);
        }
        ttd_context.reader_step=23u;
        switch(property) {
        case 0x8F:case 0x917:case 0x381:case 0x2D2:case 0x2E0:case 0x305:
        case 0x306:case 0x3E7:case 0x3E8:case 0x3EA:case 0x3FB:break;
        case 0x3310:case 0x3A2F:
            if(!tnr_uber_string_stamp(c,widget,stamp))return FALSE;
            break;
        case 0x32C:case 0x32D:case 0x3EB:case 0x615:case 0x35B:
            if(target.scope!=TTE_PROPERTY_WIDGET)
                return tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
            if(!tnr_scroll_layout_stamp(c,widget,property,stamp))return FALSE;
            break;
        case 0x19F:
            if(target.scope!=TTE_PROPERTY_WIDGET || !tnr_icon_texture_stamp(c,widget,stamp)) {
                if(target.scope!=TTE_PROPERTY_WIDGET)(void)tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
                tnr_icon_property_route(widget,property,target.scope);return FALSE;
            }
            break;
        default:
            (void)tnr_fail_as(c,TNR_REASON_PROPERTY,TNF_UNSUPPORTED);
            tnr_icon_property_route(widget,property,target.scope);return FALSE;
        }
        ttd_context.reader_step=24u;
        if(!read_exact(entry+0x30,&tag,8) || !tte_pointer(tag&~(uintptr_t)1) ||
           !read_exact(tag&~(uintptr_t)1,&vt,8) || !tte_pointer(vt))return tnr_fail(c,TNR_REASON_PROPERTY);
        tte_capture_hash(stamp,&property,4);tte_capture_hash(stamp,&expression,8);
        tte_capture_hash(stamp,&target,sizeof(target));tte_capture_hash(stamp,&tag,8);tte_capture_hash(stamp,&vt,8);
        if(property==0x306u) {
            ttd_context.reader_step=25u;
            if(!tte_bool_any(entry+0x30,&value))return tnr_fail(c,TNR_REASON_BOOL);
            tte_capture_hash(stamp,&value,1);
            if(target.scope==TTE_PROPERTY_WIDGET && ++visible>1u)return tnr_fail(c,TNR_REASON_BOOL);
        }
    }
    if(!tte_property_lists(widget,&again) || memcmp(&lists,&again,sizeof(lists)))return tnr_fail(c,TNR_REASON_PROPERTY);
    if(direct_visible)*direct_visible=visible!=0;return TRUE;
}
/* Read only the already-established control/resolve shape. Geometry safety
 * gates of manual dispatch (hidden, noCanvas, leaf, no381) do not apply to
 * observing a returned natural updater; no captured function is called here. */
static BOOL tnr_captured_control(TnrContext *c,uintptr_t widget,uintptr_t callback,uint64_t *stamp) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,owner=0,request=0,function=0,supply=0;
    unsigned char enabled=2;
    uint32_t expected=0,type=0,kind=0,arg=1,slot=1;int32_t guard=0,index=0;unsigned char optional=1;
    TteCaptureHead main={0},aux={0},models={0},primary={0},chain={0};
    if(!read_exact(callback,&vt,8) || vt!=base+0x6578178u ||
       !read_exact(callback+8,&owner,8) || owner!=widget || !read_exact(callback+0x10,&request,8) ||
       !read_exact(widget+0xE8,&supply,8) || !tte_pointer(supply) ||
       !read_exact(supply+0x101,&enabled,1) || enabled>1u)return tnr_fail(c,TNR_REASON_CAPTURED);
    tte_capture_hash(stamp,&callback,8);tte_capture_hash(stamp,&request,8);
    tte_capture_hash(stamp,&supply,8);tte_capture_hash(stamp,&enabled,1);
    /* Native31421C0 returns before consuming its request when101 is zero. */
    if(!enabled)return TRUE;
    if(!tte_pointer(request) || !read_exact(base+0x8350D08u,&guard,4) || !guard || guard==-1 ||
       !read_exact(base+0x83521A4u,&expected,4) || expected!=UINT32_MAX ||
       !read_exact(base+TEXT_VTABLE_RVA+0x260u,&function,8) || function!=base+0x6C4F40u ||
       !read_exact(base+TEXT_VTABLE_RVA+0x278u,&function,8) || function!=base+0x3163520u ||
       !tte_capture_head(request,1u,0x60u,&main) || main.count!=1u ||
       !tte_capture_head(request+0xA0,0u,0x30u,&aux) ||
       !tte_capture_head(request+0xB8,1u,8u,&models) || models.count!=1u ||
       !tte_capture_head(request+0x18,0u,0x20u,&primary) ||
       !read_exact(models.array,&type,4) || type==UINT32_MAX ||
       !read_exact(request+0x34,&arg,4) || arg || !read_exact(request+0x38,&kind,4) || kind!=3u ||
       !read_exact(request+0x40,&function,8) || function!=base+0x791520u ||
       !read_exact(request+0x58,&kind,4) || kind!=expected ||
       !read_exact(request+0x5C,&optional,1) || optional || !read_exact(request+0x64,&index,4) || index!=-1 ||
       !tte_capture_head(main.array,0u,0x20u,&chain) ||
       !read_exact(main.array+0x1C,&arg,4) || arg || !read_exact(main.array+0x20,&kind,4) || kind!=1u ||
       !read_exact(main.array+0x28,&function,8) || function!=base+0x3113BE0u ||
       !read_exact(main.array+0x40,&expected,4) || expected!=type ||
       !read_exact(main.array+0x44,&optional,1) || optional ||
       !read_exact(main.array+0x48,&slot,4) || slot || !read_exact(main.array+0x4C,&index,4) || index ||
       !tte_capture_resolve(&c->source,widget,type,stamp))return tnr_fail(c,TNR_REASON_CAPTURED);
    uintptr_t identity[]={callback,request,main.array};
    tte_capture_hash(stamp,identity,sizeof(identity));tte_capture_hash(stamp,&type,4);
    tte_capture_hash(stamp,&guard,4);tte_capture_hash(stamp,&main,sizeof(main));
    tte_capture_hash(stamp,&aux,sizeof(aux));tte_capture_hash(stamp,&models,sizeof(models));
    tte_capture_hash(stamp,&primary,sizeof(primary));tte_capture_hash(stamp,&chain,sizeof(chain));
    return TRUE;
}
static BOOL tnr_captured_stamp(TnrContext *c,uintptr_t widget,uint64_t *stamp) {
    TteVector list={0},again={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!read_exact(widget+0x2D0,&list,sizeof(list)) || list.count>TTE_TYPED_LIMIT ||
       list.capacity<list.count || list.capacity>1024u || (list.count &&
       (!tte_pointer(list.array) || list.array>UINTPTR_MAX-(uintptr_t)list.count*0x48u)))
        return tnr_fail(c,TNR_REASON_CAPTURED);
    tte_capture_hash(stamp,&list,sizeof(list));
    for(unsigned i=0;i<list.count;++i) {
        uintptr_t callback=0,vt=0,invoke=0;
        if(!read_exact(list.array+(uintptr_t)i*0x48u+0x40,&callback,8) || !tte_pointer(callback) ||
           !read_exact(callback,&vt,8) || !read_exact(vt+0x10,&invoke,8))return tnr_fail(c,TNR_REASON_CAPTURED);
        tte_capture_hash(stamp,&callback,8);tte_capture_hash(stamp,&vt,8);tte_capture_hash(stamp,&invoke,8);
        if(vt==base+0x6578178u) {
            if(invoke!=base+0x3265290u || !tnr_captured_control(c,widget,callback,stamp))return FALSE;
        } else if(vt==base+0x65830C0u) {
            uintptr_t function=0,receiver=0;
            if(invoke!=base+0xC54440u || !tte_listener_allowed(&c->source,c->prefab,widget,callback,TTE_LISTENER_TEXT) ||
               !read_exact(callback+8,&function,8) || !read_exact(callback+0x18,&receiver,8))return tnr_fail(c,TNR_REASON_CAPTURED);
            tte_capture_hash(stamp,&function,8);tte_capture_hash(stamp,&receiver,8);
        } else return tnr_fail(c,TNR_REASON_CAPTURED);
    }
    return (read_exact(widget+0x2D0,&again,sizeof(again)) && !memcmp(&list,&again,sizeof(list))) ||
        tnr_fail(c,TNR_REASON_CAPTURED);
}
static BOOL tnr_semantic_once(TnrContext *c,uintptr_t widget,uintptr_t vt,int boundary,TnfSemantic *out) {
    ttd_context.property=ttd_context.category=ttd_context.reader_step=0;
    TnfSemantic s={1469598103934665603ULL,1469598103934665603ULL,1469598103934665603ULL,
        1469598103934665603ULL,1469598103934665603ULL};
    TnrClass kind=tnr_classify(c,widget,vt,&s.model);TtePropertyLists lists={0};TteNode section={0};
    if(kind==TNR_CLASS_UNKNOWN)return FALSE;
    if(!tte_refresh_member_owned(&c->source,c->prefab,widget))return tnr_fail(c,TNR_REASON_FRONTIER);
    if(!tte_property_lists(widget,&lists) || lists.list[3].count)return tnr_fail(c,TNR_REASON_PROPERTY);
    if(!tnr_models_stamp(c,lists.supply,&s.model) || !tnr_properties_stamp(c,widget,&s.condition,NULL))return FALSE;
    if(widget==c->prefab) {TnrBindings binding={0};
        if(!tnr_bindings_sample(c,&binding))return FALSE;
        tte_capture_hash(&s.model,&binding,sizeof(binding));
    }
    section.widget=widget;
    if(!tte_node_section_sample(&c->source,&section))return tnr_fail(c,TNR_REASON_MODEL);
    s.section=section.section_stamp;
    if(!boundary && kind==TNR_CLASS_TEXT) {unsigned length=0;
        if(!tnr_captured_stamp(c,widget,&s.captured) || !tnr_text_read(c,widget,&length))return FALSE;
        tte_capture_hash(&s.content,c->text,((SIZE_T)length+1u)*sizeof(WCHAR));
    }
    *out=s;return TRUE;
}
/* Direct TnfOps semantic seam. Origin/cache/source are still checked before
 * and after the complete frame by its identity adapter and this reader. */
static int tnr_semantic_sample_typed(void *opaque,uintptr_t widget,uintptr_t vt,int boundary,TnfSemantic *out) {
    TnrContext *c=opaque;TnfSemantic a={0},b={0};BOOL okay=FALSE;
    if(!c || !out)return -((int)TNF_IDENTITY+1);
    if(!tnr_enter(c)){ttd_fail(TTD_READER_LOCK,0,0,0,0,0);return -((int)TNF_BUSY+1);}
    uint64_t started=ttd_clock();
    InterlockedExchange(&c->reason,TNR_REASON_NONE);
    c->failure_result=TNF_IDENTITY;
    if(tnr_semantic_once(c,widget,vt,boundary,&a) && tnr_semantic_once(c,widget,vt,boundary,&b) &&
       !memcmp(&a,&b,sizeof(a))) {*out=a;okay=TRUE;}
    if(!okay && !c->reason)tnr_fail(c,TNR_REASON_SEMANTIC);
    TnfResult result=c->failure_result;tnr_leave(c);
    TtdBucket *bucket=ttd_bucket();if(bucket)ttd_add(&bucket->semantic_ticks,ttd_clock()-started);
    return okay?1:-((int)result+1);
}
static inline int tnr_semantic_sample(void *opaque,uintptr_t widget,uintptr_t vt,int boundary,TnfSemantic *out) {
    return tnr_semantic_sample_typed(opaque,widget,vt,boundary,out)==1;
}
static BOOL tnr_frontier_node(TnrContext *c,const TnfFrame *frame,unsigned at,TteNode *out) {
    const TnfNode *expected=&frame->node[at];TteNode n={0};uint32_t mask=8u|(at?0u:0x10u);
    if(!tte_node_structure(expected->widget,expected->parent,c->source.context,expected->depth,&n) ||
       n.widget!=expected->widget || n.vtable!=expected->vtable || n.parent!=expected->parent ||
       n.context!=expected->context || n.children!=expected->children || n.capacity!=expected->capacity ||
       n.count!=expected->count || ((n.flags^expected->flags)&~mask) ||
       memcmp(n.alpha,expected->alpha,sizeof(n.alpha)) || !(n.flags&8u) || (!at && !(n.flags&0x10u)))
        return tnr_fail(c,TNR_REASON_FRONTIER);
    TtePropertyLists lists={0};TnfSemantic semantic={0};
    if(!tte_property_lists(n.widget,&lists) || lists.supply!=expected->supply ||
       memcmp(lists.list,expected->property,sizeof(expected->property)) ||
       !tnr_node_idle(c,n.widget,lists.supply) || !c->canvas_ready ||
       !c->canvas_ready(c->canvas_opaque,c->source.context,n.widget,0) ||
       !tnr_semantic_once(c,n.widget,n.vtable,expected->hidden,&semantic))return FALSE;
    if(memcmp(&semantic,&expected->semantic,sizeof(semantic)))return tnr_fail(c,TNR_REASON_SEMANTIC);
    if(!expected->hidden) {
        unsigned j=at+1u;
        for(unsigned child=0;child<n.count;++child) {uintptr_t address=0;
            if(j>=frame->node_count || frame->node[j].depth!=expected->depth+1u ||
               !read_exact(n.children+(uintptr_t)child*8u,&address,8) || address!=frame->node[j].widget)
                return tnr_fail(c,TNR_REASON_FRONTIER);
            ++j;while(j<frame->node_count && frame->node[j].depth>expected->depth+1u)++j;
        }
        if(j<frame->node_count && frame->node[j].depth>expected->depth)return tnr_fail(c,TNR_REASON_FRONTIER);
    }
    n.supply=lists.supply;n.condition_visible=!expected->hidden;
    n.expression_stamp=semantic.condition;n.section_stamp=semantic.section;n.captured_stamp=semantic.captured;
    n.expressions=lists.list[3].array;n.expression_capacity=lists.list[3].capacity;n.expression_count=lists.list[3].count;
    uint64_t condition=1469598103934665603ULL;
    if(!tnr_properties_stamp(c,n.widget,&condition,&n.has_visibility_expression) ||
       condition!=semantic.condition)return tnr_fail(c,TNR_REASON_SEMANTIC);
    *out=n;return TRUE;
}
/* Only the saved reciprocal anchor path is inspected, never sibling content.
 * A native child tooltip can add a sibling or relocate an ancestor's children
 * vector; fresh bounded membership, not its historical header, owns the path.
 * Callback-list/update-owner lifetime is not document lifetime. */
static BOOL tnr_path_current(TnrContext *c,const TnfFrame *frame) {
    uintptr_t roots[2]={0};
    if(frame->path_count>TNF_DEPTH_LIMIT ||
       !read_exact(c->source.context+0xD8,roots,8) ||
       !read_exact(c->source.context+0xE0,&roots[1],8) ||
       roots[0]!=frame->root[0] || roots[1]!=frame->root[1])return tnr_fail(c,TNR_REASON_FRONTIER);
    uintptr_t anchor=frame->path_count?frame->path[0].widget:c->prefab;
    if(anchor!=roots[0] && anchor!=roots[1])return tnr_fail(c,TNR_REASON_FRONTIER);
    for(unsigned i=0;i<frame->path_count;++i) {
        const TnfNode *expected=&frame->path[i];TteNode node={0},repeat={0};TtePropertyLists lists={0};unsigned matches=0;
        uintptr_t child=i+1u<frame->path_count?frame->path[i+1u].widget:c->prefab;
        if(!tte_node_structure_bounded(expected->widget,expected->parent,c->source.context,expected->depth,TTE_ANCESTOR_CHILD_LIMIT,&node) ||
           node.vtable!=expected->vtable ||
           node.flags!=expected->flags || (node.flags&8u) || memcmp(node.alpha,expected->alpha,sizeof(node.alpha)) ||
           !tte_property_lists(node.widget,&lists) || lists.supply!=expected->supply ||
           memcmp(lists.list,expected->property,sizeof(expected->property)) ||
           !tnr_node_idle(c,node.widget,lists.supply) || !c->canvas_ready ||
           !c->canvas_ready(c->canvas_opaque,c->source.context,node.widget,1) ||
           (i && node.parent!=frame->path[i-1u].widget))return tnr_fail(c,TNR_REASON_FRONTIER);
        for(unsigned j=0;j<node.count;++j) {uintptr_t actual=0;
            if(!read_exact(node.children+(uintptr_t)j*8u,&actual,8))return tnr_fail(c,TNR_REASON_FRONTIER);
            if(actual==child)++matches;
        }
        if(matches!=1u || !tte_node_structure_bounded(expected->widget,expected->parent,c->source.context,expected->depth,TTE_ANCESTOR_CHILD_LIMIT,&repeat) ||
           repeat.vtable!=node.vtable || repeat.children!=node.children || repeat.capacity!=node.capacity ||
           repeat.count!=node.count || repeat.flags!=node.flags || memcmp(repeat.alpha,node.alpha,sizeof(node.alpha)))
            return tnr_fail(c,TNR_REASON_FRONTIER);
    }
    if(frame->path_count && frame->node[0].parent!=frame->path[frame->path_count-1u].widget)
        return tnr_fail(c,TNR_REASON_FRONTIER);
    return TRUE;
}
static BOOL tnr_append(TnrContext *c,TteDocument *doc,uintptr_t widget) {
    unsigned length=0;if(!tnr_text_read(c,widget,&length))return FALSE;
    if(!length)return TRUE;
    unsigned separator=doc->length?1u:0u;
    if(doc->segment_count==TTE_SEGMENT_LIMIT || length+separator>=TTE_RAW_LIMIT-doc->length)
        return tnr_fail(c,TNR_REASON_LIMIT);
    if(separator)doc->raw[doc->length++]=L'\n';
    TteSegment *s=&doc->segment[doc->segment_count++];s->widget=widget;s->offset=doc->length;s->length=length;
    wmemcpy(doc->raw+doc->length,c->text,length);doc->length+=length;doc->raw[doc->length]=0;return TRUE;
}
static BOOL tnr_collect_saved(TnrContext *c,const TnfProof *proof,TteDocument *out) {
    const TnfFrame *frame=&proof->frame;TnrBindings b={0};unsigned ancestor[TTE_DEPTH_LIMIT+1u]={0};
    if(!proof->epoch || !tnf_origin_same(&frame->origin,&c->origin) ||
       !frame->thread || frame->thread!=c->origin.hwnd_thread ||
       !frame->node_count || frame->node_count>TTE_NODE_LIMIT || frame->node[0].widget!=c->prefab ||
       frame->node[0].depth || frame->node[0].hidden)return tnr_fail(c,TNR_REASON_FRONTIER);
    if(!tnr_bindings_sample(c,&b) || !tnr_path_current(c,frame))return FALSE;
    out->source=c->source;out->source.conditions_evaluated=TRUE;out->source.evaluated_prefab=c->prefab;
    out->prefab=c->prefab;out->conditions_evaluated=TRUE;
    out->binding=b.typed;out->info=b.info;out->info_binding=b.info_binding;
    out->extra=b.extra;out->extra_proved=b.extra_proved;out->game=b.game;
    for(unsigned i=0;i<frame->node_count;++i) {
        unsigned depth=frame->node[i].depth;
        if(frame->node[i].hidden>1u || (i && (!depth || depth>TTE_DEPTH_LIMIT || depth>frame->node[i-1u].depth+1u ||
           frame->node[ancestor[depth-1u]].hidden ||
           frame->node[i].parent!=frame->node[ancestor[depth-1u]].widget)))return tnr_fail(c,TNR_REASON_FRONTIER);
        ancestor[depth]=i;
        TteNode n={0};if(!tnr_frontier_node(c,frame,i,&n))return FALSE;
        for(unsigned j=0;j<i;++j)if(frame->node[j].widget==n.widget)return tnr_fail(c,TNR_REASON_FRONTIER);
        if(i && (!n.depth || n.depth>TTE_DEPTH_LIMIT))return tnr_fail(c,TNR_REASON_FRONTIER);
        out->node[out->node_count++]=n;
        if(!frame->node[i].hidden) {
            TnrClass kind=tnr_classify(c,n.widget,n.vtable,NULL);
            if(kind==TNR_CLASS_UNKNOWN || (kind==TNR_CLASS_TEXT && !tnr_append(c,out,n.widget)))return FALSE;
        }
    }
    if(c->source.native_body) {
        BOOL found=FALSE;for(unsigned i=0;i<out->segment_count;++i)
            if(out->segment[i].widget==c->source.native_body)found=TRUE;
        if(!found)return tnr_fail(c,TNR_REASON_FRONTIER);
    }
    out->root_has_visibility_expression=out->node[0].has_visibility_expression;out->loaded=TRUE;
    return tnr_path_current(c,frame) && tnr_identity_current(c);
}
/* Consumer after the transaction has separately observed Hide/canvas drain.
 * No active observer or callback-list identity is required by this reader. */
static TteResult tnr_read_hidden_sample(TnrContext *c,const TnfProof *proof,TnrDocument *out,
                                            TnrCurrent *current) {
    if(current)*current=TNR_CHANGED;
    if(!c || !proof || !out)return TTE_UNCONFIRMED;SecureZeroMemory(out,sizeof(*out));
    /* A concurrent reader owns both scratch and reason. Return a local BUSY
     * result without reading or changing that reader's diagnostic state. */
    if(!tnr_enter(c)) {if(current)*current=TNR_BUSY;return TTE_UNCONFIRMED;}
    TteResult result=TTE_UNCONFIRMED;TteDocument *repeat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*repeat));
    uint16_t frame=0,after=0;TnrCurrent status=TNR_CHANGED;
    InterlockedExchange(&c->reason,TNR_REASON_NONE);
    if(!repeat){tnr_fail(c,TNR_REASON_LIMIT);result=TTE_LIMIT;goto done;}
    status=tnr_frame_status(c,&frame);
    if(status!=TNR_CURRENT) {tnr_fail(c,TNR_REASON_FRAME);goto done;}
    BOOL collected=tnr_collect_saved(c,proof,&out->document) && tnr_collect_saved(c,proof,repeat);
    if(collected && memcmp(&out->document,repeat,sizeof(*repeat))) {
        tnr_fail(c,TNR_REASON_SEMANTIC);collected=FALSE;
    }
    /* A normal GUI update may invalidate any intermediate read. Even after
     * collect failed, observe its closing boundary before calling it changed.
     * A changed tick or an active frame never accepts or publishes a document. */
    status=tnr_frame_status(c,&after);
    if(status==TNR_BUSY || (status==TNR_CURRENT && after!=frame)) {
        status=TNR_BUSY;tnr_fail(c,TNR_REASON_FRAME);goto done;
    }
    if(status!=TNR_CURRENT) {tnr_fail(c,TNR_REASON_FRAME);goto done;}
    status=TNR_CHANGED;
    if(!collected)goto done;
    if(!out->document.segment_count){result=TTE_UNREADABLE;goto done;}
    out->proof=*proof;result=TTE_OK;status=TNR_CURRENT;
done:
    if(repeat){SecureZeroMemory(repeat,sizeof(*repeat));HeapFree(GetProcessHeap(),0,repeat);}
    if(result!=TTE_OK)SecureZeroMemory(out,sizeof(*out));tnr_leave(c);
    if(current)*current=status;return result;
}
typedef struct TnrHiddenRead {
    TnrContext *reader;const TnfProof *proof;TnrDocument *out;TnrCurrent current;TteResult result;
} TnrHiddenRead;
static BOOL tnr_hidden_once(void *opaque) {
    TnrHiddenRead *sample=opaque;
    sample->result=tnr_read_hidden_sample(sample->reader,sample->proof,sample->out,&sample->current);
    return sample->result==TTE_OK;
}
static TteResult tnr_read_hidden_with_status(TnrContext *c,const TnfProof *proof,TnrDocument *out,
                                            TnrCurrent *current) {
    if(current)*current=TNR_CHANGED;
    if(!c || !proof || !out)return TTE_UNCONFIRMED;
    if(!c->ops.read_once_boundary)return tnr_read_hidden_sample(c,proof,out,current);
    TnrHiddenRead sample={c,proof,out,TNR_CHANGED,TTE_UNCONFIRMED};
    unsigned phase=GetCurrentThreadId()==c->origin.hwnd_thread?TTE_READ_ACTOR:TTE_READ_WORKER;
    unsigned site=ttd_site(TTD_HIDDEN);
    BOOL valid=c->ops.read_once_boundary(c->ops.opaque,phase,tnr_hidden_once,&sample);
    ttd_site(site);
    if(!valid) {
        SecureZeroMemory(out,sizeof(*out));
        if(sample.result==TTE_OK) {sample.result=TTE_UNCONFIRMED;sample.current=TNR_CHANGED;}
    }
    if(current)*current=sample.current;return sample.result;
}
static TteResult tnr_read_hidden(TnrContext *c,const TnfProof *proof,TnrDocument *out) {
    return tnr_read_hidden_with_status(c,proof,out,NULL);
}
/* Worker-safe pure RPM. A completed transaction may already be disarmed and
 * its native listeners removed. BUSY defers the decision; it neither accepts
 * the document nor claims that its source changed. Never derive this status
 * from shared last_reason after releasing the reader lock. */
static TnrCurrent tnr_document_status(TnrContext *c,const TnrDocument *document) {
    if(!c || !document || !document->document.loaded)return TNR_CHANGED;
    if(InterlockedCompareExchange(&c->lock,0,0))return TNR_BUSY;
    TnrDocument *repeat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*repeat));
    TnrCurrent status=TNR_CHANGED;
    if(repeat && tnr_read_hidden_with_status(c,&document->proof,repeat,&status)==TTE_OK &&
       memcmp(document,repeat,sizeof(*repeat)))status=TNR_CHANGED;
    if(repeat){SecureZeroMemory(repeat,sizeof(*repeat));HeapFree(GetProcessHeap(),0,repeat);}return status;
}
/* Strict HWND/provider compatibility: BUSY is not success. */
static BOOL tnr_document_current(TnrContext *c,const TnrDocument *document) {
    return tnr_document_status(c,document)==TNR_CURRENT;
}
#endif
