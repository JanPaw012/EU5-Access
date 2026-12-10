#ifndef EU5ACCESS_TOOLTIP_ENGINE
#define EU5ACCESS_TOOLTIP_ENGINE
/* Shared exact-EXE engine contract. Ghidra + independent instructions are
 * recorded in build/reports/tooltip_engine_contract-20261008.md.
 * Requests and expression evaluation run only through the HWND actor and
 * caller's exact-EXE guard. No candidate is inserted and no mouse event is used.
 * Caller owns HWND transport, exact-EXE pin, focus/modal/model freshness,
 * document parser and speech. No coordinates or memory scan are used here. */
#define TTE_DATA_SIZE 0x48u
#define TTE_EVENT_SIZE 0x20u
#define TTE_NODE_LIMIT 1024u
#define TTE_TEXT_LIMIT 8192u
#define TTE_RAW_LIMIT 32768u
#define TTE_SEGMENT_LIMIT 128u
#define TTE_DEPTH_LIMIT 32u
#define TTE_CHILD_LIMIT 256u
#define TTE_ANCESTOR_CHILD_LIMIT 512u
#define TTE_CALLBACK_LIMIT 32u
#define TTE_HEADER_LIMIT 16384u
#define TTE_EXPRESSION_LIMIT 128u
#define TTE_TYPED_LIMIT 128u
#define TTE_GROUP_LIMIT 32u
#define TTE_LAYER_LIMIT 16u
#define TTE_CACHE_LIMIT 8u
#define TTE_ROOT_OWNER_LIMIT 256u

typedef enum TteResult {
    TTE_OK,TTE_NO_TOOLTIP,TTE_STALE,TTE_UNCONFIRMED,TTE_LIMIT,TTE_UNREADABLE
} TteResult;
/* Metadata only. The serialized HWND actor writes this scalar; workers/logging
 * may read it atomically after transport completion. No text or address. */
enum {TTE_STAGE_IDLE,TTE_STAGE_ROOT_READY=10,TTE_STAGE_ROOT_METADATA=20,
      TTE_STAGE_ROOT_EXTRA=25,TTE_STAGE_ROOT_PREFLIGHT=30,TTE_STAGE_ROOT_BASE=40,
      TTE_STAGE_ROOT_AFTER_BASE=41,TTE_STAGE_ROOT_EXTRA_AFTER=42,
      TTE_STAGE_ROOT_CUSTOM=50,TTE_STAGE_ROOT_PLAIN=51,TTE_STAGE_PREPARE_BOUND=60,
      TTE_STAGE_EXPRESSION_BEFORE=70,TTE_STAGE_EXPRESSION_AFTER=71,
      TTE_STAGE_EXPRESSION_PROOF=72,
      TTE_STAGE_PREPARE_HIDE=80,TTE_STAGE_READ_FIRST=90,TTE_STAGE_READ_SECOND=91,
      TTE_STAGE_READ_COMPARE=92,TTE_STAGE_PREPARE_FINAL=95,TTE_STAGE_ROOT_DONE=99,
      TTE_STAGE_NESTED_READY=110,TTE_STAGE_NESTED_METADATA=120,
      TTE_STAGE_NESTED_MANAGER=121,TTE_STAGE_GAME_EXTRA=125,
      TTE_STAGE_GAME_BUILD=130,TTE_STAGE_GAME_AFTER_BUILD=131,
      TTE_STAGE_GAME_FACTORY=140,TTE_STAGE_GAME_MODEL=141,
      TTE_STAGE_GAME_CONDITIONS=150,TTE_STAGE_GAME_DONE=159,
      TTE_STAGE_REFRESH_ENTER=200,TTE_STAGE_REFRESH_CALLBACK=210,
      TTE_STAGE_REFRESH_ROOT_VISIBLE=211,TTE_STAGE_REFRESH_TEXT=212,
      TTE_STAGE_REFRESH_PROGRESS=213,TTE_STAGE_REFRESH_MODEL_EVENT=214,
      TTE_STAGE_REFRESH_PENDING=215,TTE_STAGE_REFRESH_HEADERS=216,
      TTE_STAGE_REFRESH_HIDDEN=217,
      TTE_STAGE_REFRESH_INIT=220,TTE_STAGE_REFRESH_LIST0=230,
      TTE_STAGE_REFRESH_FLUSH=240,TTE_STAGE_REFRESH_CLEANUP=250,
      TTE_STAGE_REFRESH_DONE=260,TTE_STAGE_TEXT_RENDERER=270,
      TTE_STAGE_TEXT_VALIDATOR=271,TTE_STAGE_TEXT_REENTRANT=272,
      TTE_STAGE_TEXT_LISTENERS=273,TTE_STAGE_TEXT_CURSOR=274,
      TTE_STAGE_TEXT_GEOMETRY=275,TTE_STAGE_ROOT_MODELS=280,
      TTE_STAGE_ROOT_FACTORY=281,TTE_STAGE_ROOT_MODEL_READBACK=282,
      TTE_STAGE_ROOT_OWNER_RELEASE=283,TTE_STAGE_TEXT_CAPTURED=290,
      TTE_STAGE_ROOT_BIND_SOURCE=300,TTE_STAGE_ROOT_BIND_CURRENT=301,
      TTE_STAGE_ROOT_BIND_TEXT=302,TTE_STAGE_ROOT_BIND_NATIVE_IDLE=303,
      TTE_STAGE_ROOT_BIND_NODE=304,TTE_STAGE_ROOT_BIND_HIDDEN=305,
      TTE_STAGE_ROOT_BIND_PROCESSING=306,TTE_STAGE_ROOT_BIND_EXTRA=307,
      TTE_STAGE_ROOT_BIND_IDS=308,TTE_STAGE_ROOT_BIND_MODELS=309,
      TTE_STAGE_ROOT_BIND_ACTION=310,TTE_STAGE_ROOT_BIND_EVENT=311,
      TTE_STAGE_ROOT_BIND_LAST=312,TTE_STAGE_GEOMETRY_TEXT_FIELDS=330,
      TTE_STAGE_GEOMETRY_FILTER=331,TTE_STAGE_GEOMETRY_BOX_IDENTITY=332,
      TTE_STAGE_GEOMETRY_BOX_FIELDS=333,TTE_STAGE_GEOMETRY_BOX_CHILDREN=334,
      TTE_STAGE_GEOMETRY_BOX_SIZES=335,TTE_STAGE_GEOMETRY_TEXT_PROPERTIES=336,
      TTE_STAGE_GEOMETRY_BOX_REPEAT=337,
      TTE_STAGE_ROOT_MODEL_INVALID_OUTPUT=350,TTE_STAGE_ROOT_MODEL_EXTRA_UINTMAX=351,
      TTE_STAGE_ROOT_MODEL_MENU_UINTMAX=352,TTE_STAGE_ROOT_MODEL_EQUAL_IDS=353,
      TTE_STAGE_ROOT_MODEL_HEADER=354,TTE_STAGE_ROOT_MODEL_ENTRY=355,
      TTE_STAGE_ROOT_MODEL_DUP_EXTRA=356,TTE_STAGE_ROOT_MODEL_DUP_MENU=357,
      TTE_STAGE_ROOT_MODEL_EXTRA_UNOWNED=358,TTE_STAGE_ROOT_MODEL_EXTRA_TAG=359,
      TTE_STAGE_ROOT_MODEL_EXTRA_FINAL=360,TTE_STAGE_ROOT_MODEL_EXTRA_POINTER=361,
      TTE_STAGE_ROOT_MODEL_MENU_UNOWNED=362,TTE_STAGE_ROOT_MODEL_MENU_TAG=363,
      TTE_STAGE_ROOT_MODEL_MENU_FINAL=364,TTE_STAGE_ROOT_MODEL_MENU_POINTER=365,
      TTE_STAGE_ROOT_MODEL_HEADER_CHANGED=366,TTE_STAGE_ROOT_MODEL_DOUBLE_CHANGED=367,
      TTE_STAGE_ROOT_BIND_STORAGE=380,TTE_STAGE_ROOT_BIND_FLAGS=381};
static volatile LONG tte_native_stage;
static void tte_stage(LONG stage){InterlockedExchange(&tte_native_stage,stage);}
/* Metadata-only timing of each completed widget refresh (native dispatch and
 * flush time, excluding our freshness checks). Reset is performed by
 * the serialized HWND actor before a request; snapshots may be read by a
 * worker. The sequence protects the four atomic scalars as one observation. */
typedef struct TteExpressionProfile {
    uint64_t call_count,total_ticks,max_ticks,frequency;
} TteExpressionProfile;
static volatile LONG tte_expression_profile_sequence;
static volatile LONG64 tte_expression_profile_count,tte_expression_profile_total;
static volatile LONG64 tte_expression_profile_max,tte_expression_profile_frequency;
static inline void tte_expression_profile_reset(void) {
    LARGE_INTEGER frequency={0};QueryPerformanceFrequency(&frequency);
    InterlockedIncrement(&tte_expression_profile_sequence);
    InterlockedExchange64(&tte_expression_profile_count,0);
    InterlockedExchange64(&tte_expression_profile_total,0);
    InterlockedExchange64(&tte_expression_profile_max,0);
    InterlockedExchange64(&tte_expression_profile_frequency,frequency.QuadPart>0?frequency.QuadPart:0);
    InterlockedIncrement(&tte_expression_profile_sequence);
}
static inline BOOL tte_expression_profile_snapshot(TteExpressionProfile *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    for(unsigned attempt=0;attempt<4u;++attempt) {
        LONG before=InterlockedCompareExchange(&tte_expression_profile_sequence,0,0);
        if(before&1)continue;
        TteExpressionProfile sample={0};
        sample.call_count=(uint64_t)InterlockedCompareExchange64(&tte_expression_profile_count,0,0);
        sample.total_ticks=(uint64_t)InterlockedCompareExchange64(&tte_expression_profile_total,0,0);
        sample.max_ticks=(uint64_t)InterlockedCompareExchange64(&tte_expression_profile_max,0,0);
        sample.frequency=(uint64_t)InterlockedCompareExchange64(&tte_expression_profile_frequency,0,0);
        if(before==InterlockedCompareExchange(&tte_expression_profile_sequence,0,0)) {
            if(!sample.frequency)return FALSE;*out=sample;return TRUE;
        }
    }
    return FALSE;
}
static void tte_expression_profile_record(LONG64 ticks) {
    if(ticks<0)ticks=0;
    InterlockedIncrement(&tte_expression_profile_sequence);
    InterlockedIncrement64(&tte_expression_profile_count);
    InterlockedExchangeAdd64(&tte_expression_profile_total,ticks);
    LONG64 previous=InterlockedCompareExchange64(&tte_expression_profile_max,0,0);
    while(previous<ticks) {
        LONG64 observed=InterlockedCompareExchange64(&tte_expression_profile_max,ticks,previous);
        if(observed==previous)break;previous=observed;
    }
    InterlockedIncrement(&tte_expression_profile_sequence);
}
/* Numeric timing only. Serialized HWND producers record completed pure read
 * boundaries and canonical factory calls; the worker may take a coherent
 * snapshot. These counters never authorize a read or extend a deadline. */
typedef struct TteBoundaryProfile {
    uint64_t boundary_calls,boundary_ticks,boundary_max_ticks;
    uint64_t factory_calls,factory_ticks,factory_max_ticks,frequency;
} TteBoundaryProfile;
static volatile LONG tte_boundary_profile_sequence;
static volatile LONG64 tte_boundary_profile_boundary_calls,tte_boundary_profile_boundary_ticks;
static volatile LONG64 tte_boundary_profile_boundary_max,tte_boundary_profile_factory_calls;
static volatile LONG64 tte_boundary_profile_factory_ticks,tte_boundary_profile_factory_max,tte_boundary_profile_frequency;
static inline void tte_boundary_profile_reset(void) {
    LARGE_INTEGER frequency={0};QueryPerformanceFrequency(&frequency);
    InterlockedIncrement(&tte_boundary_profile_sequence);
    InterlockedExchange64(&tte_boundary_profile_boundary_calls,0);
    InterlockedExchange64(&tte_boundary_profile_boundary_ticks,0);
    InterlockedExchange64(&tte_boundary_profile_boundary_max,0);
    InterlockedExchange64(&tte_boundary_profile_factory_calls,0);
    InterlockedExchange64(&tte_boundary_profile_factory_ticks,0);
    InterlockedExchange64(&tte_boundary_profile_factory_max,0);
    InterlockedExchange64(&tte_boundary_profile_frequency,frequency.QuadPart>0?frequency.QuadPart:0);
    InterlockedIncrement(&tte_boundary_profile_sequence);
}
static inline BOOL tte_boundary_profile_snapshot(TteBoundaryProfile *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    for(unsigned attempt=0;attempt<4u;++attempt) {
        LONG before=InterlockedCompareExchange(&tte_boundary_profile_sequence,0,0);
        if(before&1)continue;
        TteBoundaryProfile sample={0};
        sample.boundary_calls=(uint64_t)InterlockedCompareExchange64(&tte_boundary_profile_boundary_calls,0,0);
        sample.boundary_ticks=(uint64_t)InterlockedCompareExchange64(&tte_boundary_profile_boundary_ticks,0,0);
        sample.boundary_max_ticks=(uint64_t)InterlockedCompareExchange64(&tte_boundary_profile_boundary_max,0,0);
        sample.factory_calls=(uint64_t)InterlockedCompareExchange64(&tte_boundary_profile_factory_calls,0,0);
        sample.factory_ticks=(uint64_t)InterlockedCompareExchange64(&tte_boundary_profile_factory_ticks,0,0);
        sample.factory_max_ticks=(uint64_t)InterlockedCompareExchange64(&tte_boundary_profile_factory_max,0,0);
        sample.frequency=(uint64_t)InterlockedCompareExchange64(&tte_boundary_profile_frequency,0,0);
        if(before==InterlockedCompareExchange(&tte_boundary_profile_sequence,0,0)) {
            if(!sample.frequency)return FALSE;*out=sample;return TRUE;
        }
    }
    return FALSE;
}
static inline void tte_boundary_profile_record(BOOL factory,LONG64 ticks) {
    if(ticks<0)ticks=0;
    volatile LONG64 *count=factory?&tte_boundary_profile_factory_calls:&tte_boundary_profile_boundary_calls;
    volatile LONG64 *total=factory?&tte_boundary_profile_factory_ticks:&tte_boundary_profile_boundary_ticks;
    volatile LONG64 *maximum=factory?&tte_boundary_profile_factory_max:&tte_boundary_profile_boundary_max;
    InterlockedIncrement(&tte_boundary_profile_sequence);
    InterlockedIncrement64(count);InterlockedExchangeAdd64(total,ticks);
    LONG64 previous=InterlockedCompareExchange64(maximum,0,0);
    while(previous<ticks) {
        LONG64 observed=InterlockedCompareExchange64(maximum,ticks,previous);
        if(observed==previous)break;previous=observed;
    }
    InterlockedIncrement(&tte_boundary_profile_sequence);
}
typedef struct TteData {
    uintptr_t text,callback;
    unsigned char position[8];
    uintptr_t widget;
    unsigned char anchor[16],template_name[16];
    unsigned char flags,padding[7];
} TteData;
/* +C is intentionally unaligned in the engine. Use bytes, not a C pointer
 * member whose compiler would add four bytes of padding before +18. */
typedef struct TteEvent {
    uint32_t type;
    unsigned char control[8],point[8],padding[4];
    uintptr_t data;
} TteEvent;
_Static_assert(sizeof(TteData)==TTE_DATA_SIZE,"EU5 STooltipData ABI");
_Static_assert(offsetof(TteData,widget)==0x18,"EU5 tooltip widget ABI");
_Static_assert(offsetof(TteData,template_name)==0x30,"EU5 tooltip template ABI");
_Static_assert(offsetof(TteEvent,point)==0xC,"EU5 tooltip event point ABI");
_Static_assert(offsetof(TteEvent,data)==0x18,"EU5 tooltip event data ABI");
_Static_assert(sizeof(TteEvent)==TTE_EVENT_SIZE,"EU5 tooltip event ABI");

typedef struct TteSource {
    uintptr_t source,context,boundary;
    uint64_t generation,pin[8]; /* Opaque caller-owned UI/model identity. */
    uintptr_t actual_text,manager,evaluated_prefab;
    BOOL conditions_evaluated;
    uintptr_t owned_cache;
    uint64_t cache_serial;
    unsigned cache_depth;
    uintptr_t native_info;
    uintptr_t game_info; /* Native borrowed ExtraTooltipInfo owned by this depth. */
    uintptr_t native_body,native_body_expression;
    unsigned game_mode,game_slot; /* Root keeps its original definition cache. */
} TteSource;
enum {TTE_GAME_NONE,TTE_GAME_ROOT,TTE_GAME_TYPED};
typedef struct TteMetadata {
    uintptr_t text_ref,creation_record,record_head,cached_widget;
    uintptr_t source_vtable,cached_vtable,cached_parent,cached_context;
    uint32_t source_flags,cached_flags;
    uintptr_t manager,manager_vtable,callbacks,functor;
    uint32_t callback_capacity,callback_count;
} TteMetadata;
typedef struct TteNode {
    uintptr_t widget,vtable,parent,context,children;
    uint32_t flags,alpha[2],capacity,count;
    unsigned depth;
    uintptr_t supply,expressions;
    uint32_t expression_capacity,expression_count;
    BOOL has_visibility_expression;
    BOOL condition_visible;
    uint64_t expression_stamp;
    uint64_t section_stamp;
    uint64_t captured_stamp;
} TteNode;
typedef struct TteCapturedVisibilityProof {
    uintptr_t callback,request,main_node;
    uint32_t self_type;
    uint64_t stamp;
} TteCapturedVisibilityProof;
typedef struct TteSegment {uintptr_t widget;unsigned offset,length;} TteSegment;
typedef struct TteTypedBinding {
    uintptr_t table,tag,payload,array,allocator;
    uint32_t used,mask,capacity,count;
    unsigned char probe,padding[7];
    unsigned char entry[TTE_TYPED_LIMIT][16];
} TteTypedBinding;
typedef struct TteInfoSnapshot {uint32_t index,padding;uintptr_t widget,manager;} TteInfoSnapshot;
_Static_assert(sizeof(TteInfoSnapshot)==24,"EU5 TooltipInfo sentinel ABI");
typedef struct TteInfoBinding {
    uintptr_t supply,array,record;
    uint32_t capacity,count,type,index;
    unsigned char value[64];
} TteInfoBinding;
typedef enum TteRootModels {
    TTE_ROOT_MODELS_UNCONFIRMED,TTE_ROOT_MODELS_NEEDS_OWN,TTE_ROOT_MODELS_OWN_READY
} TteRootModels;
/* Reasons carry only a diagnostic stage, never a model ID or payload. */
typedef enum TteRootModelsReason {
    TTE_ROOT_MODEL_REASON_NONE=0,
    TTE_ROOT_MODEL_REASON_INVALID_OUTPUT=TTE_STAGE_ROOT_MODEL_INVALID_OUTPUT,
    TTE_ROOT_MODEL_REASON_EXTRA_UINTMAX=TTE_STAGE_ROOT_MODEL_EXTRA_UINTMAX,
    TTE_ROOT_MODEL_REASON_MENU_UINTMAX=TTE_STAGE_ROOT_MODEL_MENU_UINTMAX,
    TTE_ROOT_MODEL_REASON_EQUAL_IDS=TTE_STAGE_ROOT_MODEL_EQUAL_IDS,
    TTE_ROOT_MODEL_REASON_HEADER=TTE_STAGE_ROOT_MODEL_HEADER,
    TTE_ROOT_MODEL_REASON_ENTRY=TTE_STAGE_ROOT_MODEL_ENTRY,
    TTE_ROOT_MODEL_REASON_DUP_EXTRA=TTE_STAGE_ROOT_MODEL_DUP_EXTRA,
    TTE_ROOT_MODEL_REASON_DUP_MENU=TTE_STAGE_ROOT_MODEL_DUP_MENU,
    TTE_ROOT_MODEL_REASON_EXTRA_UNOWNED=TTE_STAGE_ROOT_MODEL_EXTRA_UNOWNED,
    TTE_ROOT_MODEL_REASON_EXTRA_TAG=TTE_STAGE_ROOT_MODEL_EXTRA_TAG,
    TTE_ROOT_MODEL_REASON_EXTRA_FINAL=TTE_STAGE_ROOT_MODEL_EXTRA_FINAL,
    TTE_ROOT_MODEL_REASON_EXTRA_POINTER=TTE_STAGE_ROOT_MODEL_EXTRA_POINTER,
    TTE_ROOT_MODEL_REASON_MENU_UNOWNED=TTE_STAGE_ROOT_MODEL_MENU_UNOWNED,
    TTE_ROOT_MODEL_REASON_MENU_TAG=TTE_STAGE_ROOT_MODEL_MENU_TAG,
    TTE_ROOT_MODEL_REASON_MENU_FINAL=TTE_STAGE_ROOT_MODEL_MENU_FINAL,
    TTE_ROOT_MODEL_REASON_MENU_POINTER=TTE_STAGE_ROOT_MODEL_MENU_POINTER,
    TTE_ROOT_MODEL_REASON_HEADER_CHANGED=TTE_STAGE_ROOT_MODEL_HEADER_CHANGED,
    TTE_ROOT_MODEL_REASON_DOUBLE_CHANGED=TTE_STAGE_ROOT_MODEL_DOUBLE_CHANGED
} TteRootModelsReason;
typedef struct TteRootModelProof {
    TteInfoBinding extra,menu;
    unsigned extra_matches,menu_matches;
} TteRootModelProof;
/* The source Any is a distinct model from TooltipInfo. Refcount+8 and the
 * default callback's geometry Any+90 are deliberately absent: the native
 * builder changes those without changing the document's content contract. */
typedef struct TteExtraBinding {
    uintptr_t table,entry,tag,payload,ref,ref_vtable;
    uintptr_t widget_functor,widget_vtable,widget_function;
    uintptr_t text_functor,text_vtable,text_function;
    uint32_t used,mask;
    unsigned char probe,padding[7];
    unsigned char value[24];
} TteExtraBinding;
typedef struct TteAnyWitness {
    uintptr_t table,entry,tag,payload;
    uint32_t used,mask;
    unsigned char probe,padding[7],value[8];
} TteAnyWitness;
typedef struct TteEffectiveExtra {
    TteExtraBinding source,selected;
    unsigned mode; /* 1 source Any, 2 initialized native fallback, 3 known init. */
    unsigned char initialized,padding[3];
    uintptr_t default_ref,registry,registry_ref;
    uint32_t registry_used,registry_mask;
    unsigned char registry_probe,padding2[7];
} TteEffectiveExtra;
typedef struct TteDelayProof {
    uintptr_t config,payload;
    uint32_t value;
    unsigned char mode,tag,padding[6];
} TteDelayProof;
typedef struct TteLiteralProof {
    uintptr_t text,supply,array[4],entry,expression;
    uint32_t capacity[4],count[4];
} TteLiteralProof;
typedef struct TteGameBinding {
    TteEffectiveExtra extra;
    TteInfoBinding model,menu;
    TteAnyWitness action,section;
    TteDelayProof delay;
    TteLiteralProof literal;
    unsigned char record[0x38];
    uintptr_t source_vtable; /* Exact retained class, including ROOT allowed-to-allowed changes. */
} TteGameBinding;
typedef struct TteDocument {
    TteSource source;
    uintptr_t prefab;
    uintptr_t text_ref;
    TteNode node[TTE_NODE_LIMIT];
    TteSegment segment[TTE_SEGMENT_LIMIT];
    unsigned node_count,segment_count,length;
    WCHAR raw[TTE_RAW_LIMIT];
    BOOL loaded;
    BOOL conditions_evaluated,root_has_visibility_expression;
    TteTypedBinding binding;
    TteInfoSnapshot info;
    TteInfoBinding info_binding;
    TteExtraBinding extra;
    BOOL extra_proved;
    TteGameBinding game;
} TteDocument;

typedef enum TtePublicState {
    TTE_PUBLIC_UNCONFIRMED,TTE_PUBLIC_HIDDEN,TTE_PUBLIC_CONTAINER,TTE_PUBLIC_TEXT
} TtePublicState;
typedef BOOL (*TteReadBoundarySample)(void *sample_opaque);
typedef enum TteReadPhase {TTE_READ_ACTOR,TTE_READ_PRE,TTE_READ_POST,TTE_READ_WORKER} TteReadPhase;
typedef struct TteOps {
    /* Both callbacks must use actual game/model state; alpha/parent/name
     * alone are explicitly insufficient. No always-TRUE production stub. */
    BOOL (*hwnd_thread)(void *opaque);
    BOOL (*source_current)(void *opaque,const TteSource *source);
    BOOL (*prefab_bound)(void *opaque,const TteSource *source,uintptr_t prefab);
    TtePublicState (*node_public)(void *opaque,const TteSource *source,
                                 uintptr_t prefab,const TteNode *node);
    BOOL (*text_read)(void *opaque,uintptr_t actual_text,WCHAR *out,unsigned capacity);
    void *opaque;
    BOOL (*native_verified)(void *opaque);
    BOOL (*text_ref_read)(void *opaque,uintptr_t text_ref,WCHAR *out,unsigned capacity);
    BOOL (*link_current)(void *opaque,const TteSource *source,uintptr_t actual_text,const char *raw_header);
    /* Optional synchronous pure-read scope. sample and sample_opaque are
     * borrowed only for this call and must never be retained. The sample
     * performs no native game call, action, wait, speech or publication;
     * the adapter owns final validation before returning TRUE. NULL keeps
     * the original complete live read. This is not an activation lease. */
    BOOL (*read_boundary)(void *opaque,TteReadBoundarySample sample,void *sample_opaque);
    /* Exactly one provisional operation, followed by two fresh dependency
     * passes. Callers commit state/output only after TRUE. No native call. */
    BOOL (*read_once_boundary)(void *opaque,unsigned phase,TteReadBoundarySample sample,void *sample_opaque);
} TteOps;

/* Exact native signatures, callable only by the guarded HWND actor below.
 * Native constructors/destructors own their allocations. */
typedef TteData *(*TteNativeInit)(TteData *);
typedef void (*TteNativeDestroy)(TteData *);
typedef uintptr_t (*TteNativeEvaluate)(uintptr_t,uintptr_t,uintptr_t,TteEvent *);
typedef void (*TteNativeBaseRequest)(uintptr_t,TteEvent *);
typedef unsigned char (*TteNativeNested)(uintptr_t,uintptr_t,TteEvent *,const void *);
typedef uint64_t (*TteNativeExpression)(uintptr_t,uintptr_t);
typedef void (*TteNativeVisibility)(uintptr_t,unsigned char,unsigned char);
typedef struct TteView {const char *bytes;uint32_t length;unsigned char bounded,padding[3];} TteView;
typedef struct TteVector {uintptr_t array;uint32_t capacity,count;uintptr_t allocator;} TteVector;
typedef struct TtePropertyLists {
    uintptr_t supply;
    TteVector list[4];
} TtePropertyLists;
typedef enum TtePropertyScope {TTE_PROPERTY_WIDGET,TTE_PROPERTY_TEXTURE,TTE_PROPERTY_MODIFIER} TtePropertyScope;
typedef struct TtePropertyTarget {
    TtePropertyScope scope;
    uintptr_t callback,vtable,owner,vector,array,inner,inner_vtable;
    uint32_t capacity,count,index;
} TtePropertyTarget;
enum {TTE_SCRATCH_DEP,TTE_SCRATCH_CTX,TTE_SCRATCH_ANY};
/* Internal injection seam for own fixtures. Production always supplies the
 * exact native implementation below; this is not part of caller TteOps. */
typedef struct TteRefreshApi {
    void (*init)(void *buffer,unsigned kind);
    void (*clear)(void *buffer,unsigned kind);
    uint64_t (*dispatch)(uintptr_t supply,uintptr_t widget,const TteVector *list,
                         void *dep,void *ctx,void *any);
    unsigned char (*flush)(uintptr_t widget);
    BOOL (*preflight)(const TteSource *,uintptr_t prefab,uintptr_t widget,unsigned depth);
} TteRefreshApi;
typedef struct TteRefreshScratch {
    struct TteRefreshScratch *next;
    unsigned initialized;
    _Alignas(16) unsigned char dep[0x168],ctx[0xA8],any[0x30];
} TteRefreshScratch;
/* A fault can interrupt a self-relative SBO constructor/destructor. Keep its
 * heap address alive; the serialized actor refuses subsequent refreshes. */
static TteRefreshScratch *tte_refresh_retained;
static volatile LONG tte_refresh_poisoned;
typedef struct TteCachePool {
    TteVector vector;uintptr_t row[TTE_CACHE_LIMIT][2];
    uintptr_t context,manager;volatile LONG64 serial;
    _Alignas(16) unsigned char builder[0x98],owner[0xC8];
    uintptr_t game_record;
    uintptr_t literal_prefab[TTE_CACHE_LIMIT];
    BOOL owner_initialized,quarantined;
} TteCachePool;
/* DLL-resident ownership: row refs stay alive until the game process exits.
 * Separate vectors prevent a hidden parent prefab from being reused by its
 * child. Only the serial HWND actor writes pools; workers only validate. */
static TteCachePool tte_cache_pool[TTE_LAYER_LIMIT];
/* One owner per root cache identity. Its borrowed records are never recycled
 * into a different prefab. Slots and native vectors remain resident to exit. */
typedef struct TteRootOwner {
    TteCachePool state;
    uintptr_t source,definition,prefab;
} TteRootOwner;
static TteRootOwner tte_root_owner[TTE_ROOT_OWNER_LIMIT];
_Static_assert(sizeof(TteView)==16,"EU5 bounded string view ABI");
_Static_assert(sizeof(TteVector)==24,"EU5 typed vector ABI");
typedef uintptr_t (*TteNativeCache)(uintptr_t,uintptr_t,const char *,const char *);
typedef void (*TteNativeBind)(uintptr_t,const TteVector *);
typedef void (*TteNativeGenerate)(uintptr_t,const TteVector *,TteVector *);
typedef void (*TteNativeFreeVector)(uintptr_t,uintptr_t);
typedef void (*TteNativeInfoBind)(uintptr_t,uintptr_t,unsigned char);
typedef void (*TteNativeVectorInit)(void *);
typedef void (*TteNativeCString)(void *,const char *,int32_t);
typedef void (*TteNativeRequestDestroy)(void *);
typedef void (*TteNativeStringFree)(uintptr_t);
typedef unsigned char (*TteNativeGameBuild)(uintptr_t,void *,const void *);
typedef void (*TteNativeGameFactory)(uintptr_t,uintptr_t,uint32_t);
typedef void (*TteNativeGameRemove)(uintptr_t,uintptr_t);
typedef struct TteRootFactoryApi {
    TteNativeVectorInit vector_init;
    TteNativeGameRemove remove;
    TteNativeGameFactory factory;
} TteRootFactoryApi;
enum {
    TTE_RVA_DATA_INIT=0xDA9D70u,TTE_RVA_DATA_DESTROY=0xDA9DD0u,
    TTE_RVA_EVALUATE=0x3134A90u,TTE_RVA_BASE_REQUEST=0x30DF7A0u,
    TTE_RVA_NESTED=0x1F4BB10u,TTE_RVA_TYPE_LOOKUP=0x1F4D170u,
    TTE_RVA_EXPRESSION=0x3141440u,TTE_RVA_VISIBILITY=0x30DCEA0u,
    TTE_RVA_TYPED_CACHE=0x1F4AAA0u,TTE_RVA_TYPED_BIND=0x1F4D970u,
    TTE_RVA_TYPED_ANY=0x75F1138u,TTE_RVA_ALLOCATOR=0x75C4660u,
    TTE_RVA_INFO_BIND=0x1F4E6D0u,TTE_RVA_INFO_TYPE=0x8427410u,
    TTE_RVA_EXTRA_ANY=0x75ED6E8u,TTE_VT_EXTRA_REF=0x6324378u,
    TTE_VT_EXTRA_WIDGET=0x6325F58u,TTE_VT_EXTRA_TEXT=0x6327CF8u,
    TTE_RVA_EXTRA_WIDGET_FUNCTION=0xE8E780u,TTE_RVA_EXTRA_TEXT_FUNCTION=0xE8E850u,
    TTE_RVA_GAME_BUILD=0xC35DC0u,TTE_RVA_REQUEST_DESTROY=0xC35700u,
    TTE_RVA_VECTOR_INIT=0x6AC960u,TTE_RVA_CSTRING_ASSIGN=0x371EA90u,
    TTE_RVA_STRING_FREE=0x5B09350u,TTE_RVA_GAME_FACTORY=0xC348E0u,
    TTE_RVA_GAME_REMOVE=0xC34B70u,TTE_RVA_GAME_INFO_TYPE=0x8415C18u,
    TTE_RVA_GAME_MENU_TYPE=0x8415A24u,TTE_RVA_GAME_ACTION_ANY=0x75ED660u,
    TTE_RVA_GAME_SECTION_ANY=0x75ED6D8u,
    TTE_VT_MANAGER=0x642D7C0u,TTE_VT_EU5_MANAGER=0x62F0648u,TTE_VT_NESTED_FUNCTOR=0x642DB60u,
    TTE_VT_TYPED_WRAPPER=0x642DB10u,TTE_VISIBLE_PROPERTY=0x306u,
    TTE_VT_TEXTURE_CALLBACK=0x657DF50u,TTE_VT_WIDGET_CALLBACK=0x6565690u,
    TTE_VT_PROPERTY_MODIFIER=0x65831C0u
};
static BOOL tte_pointer(uintptr_t at);
static BOOL tte_property_lists(uintptr_t widget,TtePropertyLists *out);
/* A property's callback changes its target scope. Only the two common native
 * routes measured in the representative prefab are accepted. A texture or
 * modifier's `visible` is never used as its owning widget's visibility. */
static BOOL tte_property_target(uintptr_t widget,uintptr_t entry,TtePropertyTarget *out) {
    TtePropertyTarget t={0},again={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out || !read_exact(entry+0x1C8u,&t.callback,8))return FALSE;
    if(!t.callback) {*out=t;return TRUE;}
    if(!tte_pointer(t.callback) || !read_exact(t.callback,&t.vtable,8))return FALSE;
    if(t.vtable==base+TTE_VT_TEXTURE_CALLBACK) {
        t.scope=TTE_PROPERTY_TEXTURE;
        if(!read_exact(t.callback+8,&t.vector,8) || !read_exact(t.callback+0x10,&t.owner,8) ||
           !read_exact(t.callback+0x18,&t.index,4) || t.owner!=widget || !tte_pointer(t.vector))return FALSE;
    } else if(t.vtable==base+TTE_VT_WIDGET_CALLBACK) {
        t.scope=TTE_PROPERTY_MODIFIER;t.owner=widget;t.vector=widget+0x1F8u;
        if(!read_exact(t.callback+8,&again.owner,8) || again.owner!=widget ||
           !read_exact(t.callback+0x10,&t.index,4))return FALSE;
    } else return FALSE;
    if(!read_exact(t.vector,&t.array,8) || !read_exact(t.vector+8,&t.capacity,4) ||
       !read_exact(t.vector+0xC,&t.count,4) || t.index>=t.count || t.count>TTE_CHILD_LIMIT ||
       t.capacity<t.count || t.capacity>4096u || !tte_pointer(t.array) ||
       t.array>UINTPTR_MAX-(uintptr_t)t.count*(t.scope==TTE_PROPERTY_TEXTURE?0xB8u:8u))return FALSE;
    if(t.scope==TTE_PROPERTY_MODIFIER &&
       (!read_exact(t.array+(uintptr_t)t.index*8u,&t.inner,8) || !tte_pointer(t.inner) ||
        !read_exact(t.inner,&t.inner_vtable,8) || t.inner_vtable!=base+TTE_VT_PROPERTY_MODIFIER))return FALSE;
    if(!read_exact(t.vector,&again.array,8) || !read_exact(t.vector+8,&again.capacity,4) ||
       !read_exact(t.vector+0xC,&again.count,4) || t.array!=again.array ||
       t.capacity!=again.capacity || t.count!=again.count ||
       !read_exact(entry+0x1C8u,&again.callback,8) || t.callback!=again.callback)return FALSE;
    *out=t;return TRUE;
}
static BOOL tte_bool_any(uintptr_t any,unsigned char *value) {
    uintptr_t tag=0,vt=0,payload=any+8;unsigned char result=2;
    if(!value || !read_exact(any,&tag,8) || !tte_pointer(tag&~(uintptr_t)1) ||
       !read_exact(tag&~(uintptr_t)1,&vt,8) ||
       vt!=(uintptr_t)GetModuleHandleW(NULL)+0x6292C58u)return FALSE;
    if((tag&1u) && !read_exact(payload,&payload,8))return FALSE;
    if(!tte_pointer(payload) || !read_exact(payload,&result,1) || result>1u)return FALSE;
    *value=result;return TRUE;
}
/* Only an unconditional literal FALSE may be applied to a direct root
 * visibility target. A computed direct root condition could call Show, so it
 * is refused before any list dispatch. Scoped texture/modifier306 is separate. */
static BOOL tte_root_visibility_safe(uintptr_t widget) {
    TtePropertyLists lists={0};unsigned direct=0;
    if(!tte_property_lists(widget,&lists))return FALSE;
    for(unsigned list=0;list<4u;++list)for(unsigned i=0;i<lists.list[list].count;++i) {
        uintptr_t entry=lists.list[list].array+(uintptr_t)i*0x1D8u,expression=0;
        uint32_t property=0,count=0;unsigned char value=2;TtePropertyTarget target={0};
        if(!read_exact(entry+0x20,&property,4))return FALSE;
        if(property!=TTE_VISIBLE_PROPERTY)continue;
        if(!tte_property_target(widget,entry,&target))return FALSE;
        if(target.scope!=TTE_PROPERTY_WIDGET)continue;
        if(++direct>1u || !read_exact(entry+0x188,&expression,8) || expression ||
           !read_exact(entry+0xC,&count,4) || count ||
           !read_exact(entry+0x64,&count,4) || count ||
           !read_exact(entry+0x104,&count,4) || count ||
           !tte_bool_any(entry+0xD0,&value) || value)return FALSE;
    }
    return TRUE;
}
/* A typed BOOL Any compares exactly one payload byte (905730). The tag's
 * low bit chooses indirect storage; its type object's VT is MSVC BOOL RTTI. */
static BOOL tte_expression_sample(uintptr_t widget,TteNode *node) {
    TtePropertyLists lists={0},repeat={0};
    uint64_t stamp=1469598103934665603ULL;unsigned visible=0;
    node->condition_visible=!(node->flags&0x10u);
    if(!tte_property_lists(widget,&lists))return FALSE;
    if(!lists.supply) {if(!node->depth)node->condition_visible=TRUE;return TRUE;}
    const unsigned char *head=(const unsigned char *)&lists;
    for(unsigned i=0;i<sizeof(lists);++i)stamp=(stamp^head[i])*1099511628211ULL;
    for(unsigned list=0;list<4u;++list)for(unsigned i=0;i<lists.list[list].count;++i) {
        uintptr_t entry=lists.list[list].array+(uintptr_t)i*0x1D8u,expression=0;
        uint32_t property=0;TtePropertyTarget target={0};
        if(!read_exact(entry+0x20,&property,4) || !read_exact(entry+0x188,&expression,8) ||
           !tte_property_target(widget,entry,&target))return FALSE;
        stamp=(stamp^property)*1099511628211ULL;stamp=(stamp^expression)*1099511628211ULL;
        head=(const unsigned char *)&target;
        for(unsigned j=0;j<sizeof(target);++j)stamp=(stamp^head[j])*1099511628211ULL;
        if(property==TTE_VISIBLE_PROPERTY && target.scope==TTE_PROPERTY_WIDGET) {
            uintptr_t tag=0,vt=0,payload=entry+0x38;unsigned char value=2;
            if(++visible!=1u || !read_exact(entry+0x30,&tag,8) ||
               !tte_pointer(tag&~(uintptr_t)1) || !read_exact(tag&~(uintptr_t)1,&vt,8) ||
               vt!=(uintptr_t)GetModuleHandleW(NULL)+0x6292C58u)return FALSE;
            if((tag&1u) && !read_exact(payload,&payload,8))return FALSE;
            if(!tte_pointer(payload) || !read_exact(payload,&value,1) || value>1u)return FALSE;
            node->condition_visible=value!=0;stamp=(stamp^tag)*1099511628211ULL;
            stamp=(stamp^value)*1099511628211ULL;
        }
    }
    if(!tte_property_lists(widget,&repeat) || memcmp(&lists,&repeat,sizeof(lists)))return FALSE;
    node->supply=lists.supply;node->expressions=lists.list[3].array;
    node->expression_capacity=lists.list[3].capacity;
    node->expression_count=lists.list[3].count;node->has_visibility_expression=visible!=0;
    node->expression_stamp=stamp;
    /* Declarative ontextchanged may adjust its own requested visibility after
     * list18. Descendants use the final native state, with the BOOL expression
     * still retained as a typed proof and part of the freshness stamp. */
    if(node->depth)node->condition_visible=!(node->flags&0x10u);
    if(!node->depth && (!visible || (!node->condition_visible && tte_root_visibility_safe(widget))))
        node->condition_visible=TRUE;
    return TRUE;
}
static BOOL tte_pointer(uintptr_t at) {
    return at>=0x10000u && at<=0x00007FFFFFFFFFFFULL;
}
/* The manager's +88 is its native zero sentinel, distinct from per-candidate
 * {index,widget,manager} records. Only the three initialized semantic fields
 * must be zero. +4 is padding: preserve stability but never interpret it. */
static BOOL tte_info_sentinel(uintptr_t manager,uintptr_t expected,uintptr_t *address,TteInfoSnapshot *out) {
    uintptr_t at=0,again=0;TteInfoSnapshot first={0},repeat={0};
    if(!tte_pointer(manager) || !read_exact(manager+0x88,&at,8) || !tte_pointer(at) ||
       (expected && at!=expected) || !read_exact(at,&first,sizeof(first)) ||
       first.index || first.widget || first.manager ||
       !read_exact(at,&repeat,sizeof(repeat)) || memcmp(&first,&repeat,sizeof(first)) ||
       !read_exact(manager+0x88,&again,8) || at!=again)return FALSE;
    if(address)*address=at;if(out)*out=first;return TRUE;
}
/* Read back the model actually assigned by 3141900 -> 3141670. The supply
 * vector uses 64-byte variants, typeID+38, tag+30. Only the proved borrowed
 * pointer variant (tag1) is accepted. Any-converted tag3 is refused whole;
 * the worker never invokes a converter or a native model getter. */
static BOOL tte_info_binding_at(uintptr_t prefab,uintptr_t expected,uint32_t type,TteInfoBinding *out) {
    TteInfoBinding sample={0};uintptr_t again=0;uint32_t repeated=0;unsigned matches=0;
    unsigned char record[64],repeat[64];
    if(!out || !tte_pointer(prefab) || !tte_pointer(expected) || type==UINT32_MAX ||
       !read_exact(prefab+0xE8,&sample.supply,8) || !tte_pointer(sample.supply) ||
       !read_exact(sample.supply+0x90,&sample.array,8) ||
       !read_exact(sample.supply+0x98,&sample.capacity,4) ||
       !read_exact(sample.supply+0x9C,&sample.count,4) ||
       sample.count>TTE_TYPED_LIMIT || sample.capacity<sample.count || sample.capacity>1024u ||
       (sample.count && (!tte_pointer(sample.array) ||
        sample.array>UINTPTR_MAX-(uintptr_t)sample.count*64u)))return FALSE;
    sample.type=type;
    for(unsigned i=0;i<sample.count;++i) {
        uintptr_t at=sample.array+(uintptr_t)i*64u,pointer=0;uint32_t registered=0;
        if(!read_exact(at,record,sizeof(record)))return FALSE;
        memcpy(&registered,record+0x38,4);if(registered!=type)continue;
        memcpy(&pointer,record,8);
        if(++matches!=1u || record[0x30]!=1u || pointer!=expected ||
           !read_exact(at,repeat,sizeof(repeat)) || memcmp(record,repeat,sizeof(record)))return FALSE;
        sample.record=at;sample.index=i;memcpy(sample.value,record,sizeof(record));
    }
    if(matches!=1u || !read_exact(prefab+0xE8,&again,8) || sample.supply!=again ||
       !read_exact(sample.supply+0x90,&again,8) || sample.array!=again ||
       !read_exact(sample.supply+0x98,&repeated,4) || sample.capacity!=repeated ||
       !read_exact(sample.supply+0x9C,&repeated,4) || sample.count!=repeated)return FALSE;
    /* Recheck all IDs so an insertion/duplicate cannot hide behind a stable
     * vector header while the selected record is being copied. */
    for(unsigned i=0;i<sample.count;++i) {
        uint32_t registered=0;if(!read_exact(sample.array+(uintptr_t)i*64u+0x38,&registered,4) ||
           ((registered==type)!=(i==sample.index)))return FALSE;
    }
    if(!read_exact(sample.record,repeat,sizeof(repeat)) || memcmp(sample.value,repeat,sizeof(repeat)))return FALSE;
    *out=sample;return TRUE;
}
static BOOL tte_info_binding_sample(uintptr_t prefab,uintptr_t expected,TteInfoBinding *out) {
    uintptr_t id=(uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_INFO_TYPE;uint32_t type=UINT32_MAX,again=UINT32_MAX;
    return read_exact(id,&type,4) && tte_info_binding_at(prefab,expected,type,out) &&
           read_exact(id,&again,4) && type==again;
}
static TteRootModels tte_root_models_once_reason(uintptr_t prefab,uint32_t extra_type,uint32_t menu_type,
                                                uintptr_t expected,TteRootModelProof *out,
                                                TteRootModelsReason *reason) {
    TteRootModelProof p={0};uintptr_t supply=0,array=0,again=0;
    uint32_t capacity=0,count=0,repeated=0;BOOL needs=FALSE;
    if(reason)*reason=TTE_ROOT_MODEL_REASON_NONE;
    if(!out || extra_type==UINT32_MAX || menu_type==UINT32_MAX || extra_type==menu_type) {
        if(reason)*reason=!out?TTE_ROOT_MODEL_REASON_INVALID_OUTPUT:
            extra_type==UINT32_MAX?TTE_ROOT_MODEL_REASON_EXTRA_UINTMAX:
            menu_type==UINT32_MAX?TTE_ROOT_MODEL_REASON_MENU_UINTMAX:TTE_ROOT_MODEL_REASON_EQUAL_IDS;
        return TTE_ROOT_MODELS_UNCONFIRMED;
    }
    if(!read_exact(prefab+0xE8,&supply,8) || !tte_pointer(supply) ||
       !read_exact(supply+0x90,&array,8) || !read_exact(supply+0x98,&capacity,4) ||
       !read_exact(supply+0x9C,&count,4) || count>TTE_TYPED_LIMIT || capacity<count || capacity>1024u ||
       (count && (!tte_pointer(array) || array>UINTPTR_MAX-(uintptr_t)count*64u))) {
        if(reason)*reason=TTE_ROOT_MODEL_REASON_HEADER;return TTE_ROOT_MODELS_UNCONFIRMED;
    }
    p.extra.supply=p.menu.supply=supply;p.extra.array=p.menu.array=array;
    p.extra.capacity=p.menu.capacity=capacity;p.extra.count=p.menu.count=count;
    p.extra.type=extra_type;p.menu.type=menu_type;
    for(unsigned i=0;i<count;++i) {
        unsigned char value[64];uint32_t type=0;uintptr_t pointer=0;
        if(!read_exact(array+(uintptr_t)i*64u,value,sizeof(value))) {
            if(reason)*reason=TTE_ROOT_MODEL_REASON_ENTRY;return TTE_ROOT_MODELS_UNCONFIRMED;
        }
        memcpy(&type,value+0x38,4);
        if(type!=extra_type && type!=menu_type)continue;
        TteInfoBinding *binding=type==extra_type?&p.extra:&p.menu;
        unsigned *matches=type==extra_type?&p.extra_matches:&p.menu_matches;
        if(++*matches!=1u) {
            if(reason)*reason=type==extra_type?TTE_ROOT_MODEL_REASON_DUP_EXTRA:TTE_ROOT_MODEL_REASON_DUP_MENU;
            return TTE_ROOT_MODELS_UNCONFIRMED;
        }
        memcpy(&pointer,value,8);
        uintptr_t wanted=expected+(type==menu_type?0x18u:0u);
        if(value[0x30]==0u && !value[0x3C] && !pointer)needs=TRUE;
        else if(!expected || value[0x30]!=1u || value[0x3C]!=1u || pointer!=wanted) {
            if(reason) {
                if(type==extra_type)*reason=!expected?TTE_ROOT_MODEL_REASON_EXTRA_UNOWNED:
                    value[0x30]!=1u?TTE_ROOT_MODEL_REASON_EXTRA_TAG:
                    value[0x3C]!=1u?TTE_ROOT_MODEL_REASON_EXTRA_FINAL:TTE_ROOT_MODEL_REASON_EXTRA_POINTER;
                else *reason=!expected?TTE_ROOT_MODEL_REASON_MENU_UNOWNED:
                    value[0x30]!=1u?TTE_ROOT_MODEL_REASON_MENU_TAG:
                    value[0x3C]!=1u?TTE_ROOT_MODEL_REASON_MENU_FINAL:TTE_ROOT_MODEL_REASON_MENU_POINTER;
            }
            return TTE_ROOT_MODELS_UNCONFIRMED;
        }
        binding->record=array+(uintptr_t)i*64u;binding->index=i;
        memcpy(binding->value,value,sizeof(value));
    }
    if(!p.extra_matches || !p.menu_matches)needs=TRUE;
    if(!read_exact(prefab+0xE8,&again,8) || again!=supply ||
       !read_exact(supply+0x90,&again,8) || again!=array ||
       !read_exact(supply+0x98,&repeated,4) || repeated!=capacity ||
       !read_exact(supply+0x9C,&repeated,4) || repeated!=count) {
        if(reason)*reason=TTE_ROOT_MODEL_REASON_HEADER_CHANGED;return TTE_ROOT_MODELS_UNCONFIRMED;
    }
    *out=p;return needs?TTE_ROOT_MODELS_NEEDS_OWN:TTE_ROOT_MODELS_OWN_READY;
}
static inline TteRootModels tte_root_models_once(uintptr_t prefab,uint32_t extra_type,uint32_t menu_type,
                                                uintptr_t expected,TteRootModelProof *out) {
    return tte_root_models_once_reason(prefab,extra_type,menu_type,expected,out,NULL);
}
/* Native factory may replace only absent/unresolved models or the exact
 * record previously assigned by this root slot. Foreign pointers, converters
 * and duplicate IDs are unsupported, even when their storage is readable. */
static TteRootModels tte_root_models_sample_reason(uintptr_t prefab,uint32_t extra_type,uint32_t menu_type,
                                                  uintptr_t expected,TteRootModelProof *out,
                                                  TteRootModelsReason *reason) {
    TteRootModelProof a={0},b={0};TteRootModels first,second;
    TteRootModelsReason first_reason=TTE_ROOT_MODEL_REASON_NONE,second_reason=TTE_ROOT_MODEL_REASON_NONE;
    if(reason)*reason=TTE_ROOT_MODEL_REASON_NONE;
    if(!out) {
        if(reason)*reason=TTE_ROOT_MODEL_REASON_INVALID_OUTPUT;return TTE_ROOT_MODELS_UNCONFIRMED;
    }
    ZeroMemory(out,sizeof(*out));
    first=tte_root_models_once_reason(prefab,extra_type,menu_type,expected,&a,&first_reason);
    second=tte_root_models_once_reason(prefab,extra_type,menu_type,expected,&b,&second_reason);
    if(first==TTE_ROOT_MODELS_UNCONFIRMED || first!=second || memcmp(&a,&b,sizeof(a))) {
        if(reason)*reason=first==TTE_ROOT_MODELS_UNCONFIRMED?first_reason:
            second==TTE_ROOT_MODELS_UNCONFIRMED?second_reason:TTE_ROOT_MODEL_REASON_DOUBLE_CHANGED;
        return TTE_ROOT_MODELS_UNCONFIRMED;
    }
    *out=a;return first;
}
static TteRootModels tte_root_models_sample(uintptr_t prefab,uint32_t extra_type,uint32_t menu_type,
                                           uintptr_t expected,TteRootModelProof *out) {
    return tte_root_models_sample_reason(prefab,extra_type,menu_type,expected,out,NULL);
}
/* 1F4D970 stores the exact generated {data,property,flag} list in a typed Any
 * at widget+1A8. A cache key alone cannot detect reuse for another link. */
static BOOL tte_typed_binding_sample(uintptr_t prefab,TteTypedBinding *out) {
    TteTypedBinding b={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),table=0;
    uint32_t used=0,mask=0;unsigned char probe=0;unsigned matches=0;
    if(!out || !tte_pointer(prefab) || prefab>UINTPTR_MAX-0x1C1u ||
       !read_exact(prefab+0x1B0,&b.table,8) || !tte_pointer(b.table) ||
       !read_exact(prefab+0x1B8,&b.used,4) || !read_exact(prefab+0x1BC,&b.mask,4) ||
       !read_exact(prefab+0x1C0,&b.probe,1) || b.mask>=1024u ||
       ((b.mask+1u)&b.mask) || b.used>b.mask+1u || b.probe>128u ||
       b.mask+1u+b.probe>1024u)return FALSE;
    unsigned slots=b.mask+1u+b.probe;
    if(b.table>UINTPTR_MAX-(uintptr_t)slots*0x30u)return FALSE;
    for(unsigned i=0;i<slots;++i) {
        uintptr_t entry=b.table+(uintptr_t)i*0x30u,tag=0;unsigned char occupied=0;
        if(!read_exact(entry+4,&occupied,1))return FALSE;
        if(!occupied || occupied==0xFFu)continue;
        if(!read_exact(entry+8,&tag,8))return FALSE;
        if((tag&~(uintptr_t)1u)!=base+TTE_RVA_TYPED_ANY)continue;
        if(++matches!=1u)return FALSE;
        b.tag=tag;b.payload=entry+0x10;
        if((tag&1u) && !read_exact(b.payload,&b.payload,8))return FALSE;
        if(!tte_pointer(b.payload) || !read_exact(b.payload,&b.array,8) ||
           !read_exact(b.payload+8,&b.capacity,4) || !read_exact(b.payload+0xC,&b.count,4) ||
           !read_exact(b.payload+0x10,&b.allocator,8) ||
           b.count>TTE_TYPED_LIMIT || b.capacity<b.count || b.capacity>4096u ||
           (b.count && (!tte_pointer(b.array) || b.array>UINTPTR_MAX-(uintptr_t)b.count*16u)) ||
           (b.count && !read_exact(b.array,b.entry,(SIZE_T)b.count*16u)))return FALSE;
    }
    if(matches!=1u || !read_exact(prefab+0x1B0,&table,8) || table!=b.table ||
       !read_exact(prefab+0x1B8,&used,4) || used!=b.used ||
       !read_exact(prefab+0x1BC,&mask,4) || mask!=b.mask ||
       !read_exact(prefab+0x1C0,&probe,1) || probe!=b.probe)return FALSE;
    *out=b;return TRUE;
}
static BOOL tte_extra_default(const TteExtraBinding *binding) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    return binding && (!binding->ref ||
        (binding->ref_vtable==base+TTE_VT_EXTRA_REF &&
         binding->widget_functor && binding->widget_vtable==base+TTE_VT_EXTRA_WIDGET &&
         binding->widget_function==base+TTE_RVA_EXTRA_WIDGET_FUNCTION &&
         binding->text_functor && binding->text_vtable==base+TTE_VT_EXTRA_TEXT &&
         binding->text_function==base+TTE_RVA_EXTRA_TEXT_FUNCTION));
}
/* C50460/C696A0 identify the source's 48-byte Any entry. For the two exact
 * default function-pointer wrappers, EC5E10/EC5DD0 invoke only the stored
 * function at instance+8. E8E780/E8E850 supply geometry and positioning;
 * neither supplies body text or content models. Unknown callbacks are refused
 * BEFORE the native base request, which already invokes the widget callback.
 * The worker repeats this bounded memory proof without calling a model getter. */
static BOOL tte_extra_binding_once(uintptr_t source,TteExtraBinding *out) {
    TteExtraBinding b={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),again=0;
    uint32_t repeat=0;unsigned char probe=0;unsigned matches=0;
    if(!out || !tte_pointer(source) || source>UINTPTR_MAX-0x1C1u ||
       !read_exact(source+0x1B0,&b.table,8) || !read_exact(source+0x1B8,&b.used,4) ||
       !read_exact(source+0x1BC,&b.mask,4) || !read_exact(source+0x1C0,&b.probe,1))return FALSE;
    if(!b.table) {
        if(b.used || b.mask || b.probe)return FALSE;
    } else {
        if(!tte_pointer(b.table) || b.mask>=1024u || ((b.mask+1u)&b.mask) ||
           b.used>b.mask+1u || b.probe>128u || b.mask+1u+b.probe>1024u)return FALSE;
        unsigned slots=b.mask+1u+b.probe;
        if(b.table>UINTPTR_MAX-(uintptr_t)slots*0x30u)return FALSE;
        for(unsigned i=0;i<slots;++i) {
            uintptr_t entry=b.table+(uintptr_t)i*0x30u,tag=0;unsigned char occupied=0;
            if(!read_exact(entry+4,&occupied,1))return FALSE;
            if(!occupied || occupied==0xFFu)continue;
            if(!read_exact(entry+8,&tag,8))return FALSE;
            if((tag&~(uintptr_t)1u)!=base+TTE_RVA_EXTRA_ANY)continue;
            if(++matches!=1u)return FALSE;
            b.entry=entry;b.tag=tag;b.payload=entry+0x10;
            if((tag&1u) && !read_exact(b.payload,&b.payload,8))return FALSE;
            /* Only the fields actually consumed by 30DF7A0/C35DC0. Other
             * bytes in this payload may be padding and are not compared. */
            if(!tte_pointer(b.payload) || b.payload>UINTPTR_MAX-24u ||
               !read_exact(b.payload+4,b.value+4,8) ||
               !read_exact(b.payload+0x10,b.value+0x10,8))return FALSE;
            memcpy(&b.ref,b.value+0x10,8);
            if(b.ref && (!tte_pointer(b.ref) || b.ref>UINTPTR_MAX-0x90u ||
               !read_exact(b.ref,&b.ref_vtable,8) ||
               !read_exact(b.ref+0x48,&b.widget_functor,8) ||
               !read_exact(b.ref+0x88,&b.text_functor,8) ||
               !tte_pointer(b.widget_functor) || !tte_pointer(b.text_functor) ||
               !read_exact(b.widget_functor,&b.widget_vtable,8) ||
               !read_exact(b.widget_functor+8,&b.widget_function,8) ||
               !read_exact(b.text_functor,&b.text_vtable,8) ||
               !read_exact(b.text_functor+8,&b.text_function,8)))return FALSE;
        }
    }
    if(!tte_extra_default(&b) || !read_exact(source+0x1B0,&again,8) || again!=b.table ||
       !read_exact(source+0x1B8,&repeat,4) || repeat!=b.used ||
       !read_exact(source+0x1BC,&repeat,4) || repeat!=b.mask ||
       !read_exact(source+0x1C0,&probe,1) || probe!=b.probe)return FALSE;
    *out=b;return TRUE;
}
static BOOL tte_extra_binding_sample(uintptr_t source,TteExtraBinding *out) {
    TteExtraBinding first={0},repeat={0};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!tte_extra_binding_once(source,&first) || !tte_extra_binding_once(source,&repeat) ||
       memcmp(&first,&repeat,sizeof(first)))return FALSE;
    *out=first;return TRUE;
}
static BOOL tte_extra_binding_current(uintptr_t source,const TteExtraBinding *expected) {
    TteExtraBinding current={0};
    return expected && tte_extra_binding_sample(source,&current) &&
           !memcmp(&current,expected,sizeof(current));
}
/* Distinct game Any keys use the same 48-byte hash slots. A witness records
 * absence as well as a selected value; the two full bounded passes reject a
 * concurrent insertion even when the hash table header stays unchanged. */
static BOOL tte_any_once(uintptr_t widget,uintptr_t key,unsigned size,TteAnyWitness *out) {
    TteAnyWitness w={0};uintptr_t again=0;uint32_t repeat=0;unsigned matches=0;
    unsigned char probe=0;
    if(!out || size>sizeof(w.value) || !tte_pointer(widget) ||
       !read_exact(widget+0x1B0,&w.table,8) || !read_exact(widget+0x1B8,&w.used,4) ||
       !read_exact(widget+0x1BC,&w.mask,4) || !read_exact(widget+0x1C0,&w.probe,1))return FALSE;
    if(!w.table) {if(w.used || w.mask || w.probe)return FALSE;}
    else {
        if(!tte_pointer(w.table) || w.mask>=1024u || ((w.mask+1u)&w.mask) ||
           w.used>w.mask+1u || w.probe>128u || w.mask+1u+w.probe>1024u)return FALSE;
        unsigned slots=w.mask+1u+w.probe;
        if(w.table>UINTPTR_MAX-(uintptr_t)slots*0x30u)return FALSE;
        for(unsigned i=0;i<slots;++i) {
            uintptr_t at=w.table+(uintptr_t)i*0x30u,tag=0;unsigned char occupied=0;
            if(!read_exact(at+4,&occupied,1))return FALSE;
            if(!occupied || occupied==0xFFu)continue;
            if(!read_exact(at+8,&tag,8))return FALSE;
            if((tag&~(uintptr_t)1u)!=key)continue;
            if(++matches!=1u)return FALSE;
            w.entry=at;w.tag=tag;w.payload=at+0x10;
            if((tag&1u) && !read_exact(w.payload,&w.payload,8))return FALSE;
            if(!tte_pointer(w.payload) || (size && !read_exact(w.payload,w.value,size)))return FALSE;
        }
    }
    if(!read_exact(widget+0x1B0,&again,8) || again!=w.table ||
       !read_exact(widget+0x1B8,&repeat,4) || repeat!=w.used ||
       !read_exact(widget+0x1BC,&repeat,4) || repeat!=w.mask ||
       !read_exact(widget+0x1C0,&probe,1) || probe!=w.probe)return FALSE;
    *out=w;return TRUE;
}
static BOOL tte_any_sample(uintptr_t widget,uintptr_t key,unsigned size,TteAnyWitness *out) {
    TteAnyWitness a={0},b={0};
    if(!out || !tte_any_once(widget,key,size,&a) || !tte_any_once(widget,key,size,&b) ||
       memcmp(&a,&b,sizeof(a)))return FALSE;
    *out=a;return TRUE;
}
static BOOL tte_ref_default_sample(uintptr_t ref,TteExtraBinding *out) {
    TteExtraBinding b={0};b.ref=ref;
    if(ref && (!tte_pointer(ref) || ref>UINTPTR_MAX-0x90u ||
       !read_exact(ref,&b.ref_vtable,8) || !read_exact(ref+0x48,&b.widget_functor,8) ||
       !read_exact(ref+0x88,&b.text_functor,8) || !tte_pointer(b.widget_functor) ||
       !tte_pointer(b.text_functor) || !read_exact(b.widget_functor,&b.widget_vtable,8) ||
       !read_exact(b.widget_functor+8,&b.widget_function,8) ||
       !read_exact(b.text_functor,&b.text_vtable,8) ||
       !read_exact(b.text_functor+8,&b.text_function,8)))return FALSE;
    if(!tte_extra_default(&b))return FALSE;*out=b;return TRUE;
}
static BOOL tte_cstring_utf8(uintptr_t at,char *out,unsigned capacity);
static BOOL tte_custom_registry(TteEffectiveExtra *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),again=0;uint32_t n=0;
    unsigned char p=0;unsigned matches=0;char key[128];
    if(!read_exact(base+0x8398FE8u,&out->registry,8) ||
       !read_exact(base+0x8398FF0u,&out->registry_used,4) ||
       !read_exact(base+0x8398FF4u,&out->registry_mask,4) ||
       !read_exact(base+0x8398FF8u,&out->registry_probe,1))return FALSE;
    if(!out->registry) {
        if(out->registry_used || out->registry_mask || out->registry_probe)return FALSE;
    } else {
        if(!tte_pointer(out->registry) || out->registry_mask>=1024u ||
           ((out->registry_mask+1u)&out->registry_mask) ||
           out->registry_used>out->registry_mask+1u || out->registry_probe>128u ||
           out->registry_mask+1u+out->registry_probe>1024u)return FALSE;
        unsigned slots=out->registry_mask+1u+out->registry_probe;
        if(out->registry>UINTPTR_MAX-(uintptr_t)slots*0x20u)return FALSE;
        for(unsigned i=0;i<slots;++i) {
            uintptr_t at=out->registry+(uintptr_t)i*0x20u;unsigned char occupied=0;
            if(!read_exact(at+4,&occupied,1))return FALSE;
            if(!occupied || occupied==0xFFu)continue;
            if(!tte_cstring_utf8(at+8,key,sizeof(key)))return FALSE;
            for(unsigned j=0;key[j];++j)if(key[j]>='A' && key[j]<='Z')key[j]=(char)(key[j]+32);
            if(strcmp(key,"custom"))continue;
            if(++matches!=1u || !read_exact(at+0x18,&out->registry_ref,8))return FALSE;
        }
    }
    SecureZeroMemory(key,sizeof(key));
    return read_exact(base+0x8398FE8u,&again,8) && again==out->registry &&
           read_exact(base+0x8398FF0u,&n,4) && n==out->registry_used &&
           read_exact(base+0x8398FF4u,&n,4) && n==out->registry_mask &&
           read_exact(base+0x8398FF8u,&p,1) && p==out->registry_probe;
}
/* 31A09C0 is a TLS GUI-instance getter with a lazy constructor branch. The
 * HWND preflight permits only its already initialized path, so that an absent
 * source Any cannot initialize an unexamined callback registry on our behalf.
 * The worker never needs this thread-local check. */
static BOOL tte_gui_instance_ready(void) {
    uintptr_t teb=(uintptr_t)NtCurrentTeb(),array=0,tls=0,instance=0,again=0;
    uint32_t flag=0;int32_t index=-1;unsigned char initialized=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!read_exact(teb+0x58,&array,8) || !tte_pointer(array) ||
       !read_exact(array,&tls,8) || !tte_pointer(tls) ||
       !read_exact(tls+0x4A28,&flag,4) || !(flag&1u) ||
       !read_exact(tls+0x47A8,&index,4) || index<0 || index>=1024)return FALSE;
    uintptr_t record=base+0x75DE0A8u+(uintptr_t)(uint32_t)index*16u;
    return read_exact(record+8,&initialized,1) && initialized &&
           read_exact(record,&instance,8) && tte_pointer(instance) &&
           read_exact(record,&again,8) && again==instance;
}
/* C35DC0's fallback is selected before it invokes any source callback. A
 * first initialization may select only a proved default callback or the
 * constant E8E9B0 constructor path. Published documents require initialized
 * fallback and pin its post-init fields and actual stored functions. */
static BOOL tte_effective_extra_once(uintptr_t text,BOOL initializing,TteEffectiveExtra *out) {
    TteEffectiveExtra e={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),ref=0;
    if(!tte_extra_binding_sample(text,&e.source))return FALSE;
    if(e.source.entry) {e.mode=1;e.selected=e.source;*out=e;return TRUE;}
    if(initializing && !tte_gui_instance_ready())return FALSE;
    if(!read_exact(base+0x83B67DEu,&e.initialized,1) || e.initialized>1u)return FALSE;
    if(e.initialized) {
        e.mode=2;
        if(!read_exact(base+0x75ED844u,e.selected.value+4,8) ||
           !read_exact(base+0x75ED850u,&ref,8) || !ref ||
           !tte_ref_default_sample(ref,&e.selected))return FALSE;
        /* The ref sampler clears its destination; copy semantic metadata last. */
        if(!read_exact(base+0x75ED844u,e.selected.value+4,8))return FALSE;
        memcpy(e.selected.value+0x10,&ref,8);
    } else {
        if(!initializing || !tte_custom_registry(&e) ||
           !read_exact(base+0x84171D0u,&e.default_ref,8) ||
           !read_exact(base+0x75ED850u,&ref,8) || ref)return FALSE;
        e.mode=3;ref=e.registry_ref?e.registry_ref:e.default_ref;
        if(!tte_ref_default_sample(ref,&e.selected))return FALSE;
    }
    *out=e;return TRUE;
}
static BOOL tte_effective_extra_sample(uintptr_t text,BOOL initializing,TteEffectiveExtra *out) {
    TteEffectiveExtra a={0},b={0};
    if(!out || !tte_effective_extra_once(text,initializing,&a) ||
       !tte_effective_extra_once(text,initializing,&b) || memcmp(&a,&b,sizeof(a)))return FALSE;
    *out=a;return TRUE;
}
static BOOL tte_effective_extra_after(const TteEffectiveExtra *before,const TteEffectiveExtra *after) {
    if(!before || !after)return FALSE;
    if(before->mode!=3u)return !memcmp(before,after,sizeof(*before));
    return after->mode==2u && !memcmp(&before->source,&after->source,sizeof(before->source)) &&
           tte_extra_default(&after->selected) && after->selected.ref &&
           (!before->selected.ref || before->selected.ref==after->selected.ref);
}
static BOOL tte_delay_once(TteDelayProof *out) {
    TteDelayProof d={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!read_exact(base+0x838B218u,&d.config,8) || !tte_pointer(d.config) ||
       !read_exact(d.config+0xB0,&d.mode,1))return FALSE;
    uintptr_t at=d.config+(d.mode==2u?0xB8u:0xE8u);
    if(!read_exact(at,&d.tag,1))return FALSE;d.payload=at+8u;
    if((d.tag&1u) && !read_exact(d.payload,&d.payload,8))return FALSE;
    if(!tte_pointer(d.payload) || !read_exact(d.payload,&d.value,4) ||
       (d.value&0x80000000u) || (d.value&0x7F800000u)==0x7F800000u)return FALSE;
    *out=d;return TRUE;
}
static BOOL tte_delay_sample(TteDelayProof *out) {
    TteDelayProof a={0},b={0};
    if(!out || !tte_delay_once(&a) || !tte_delay_once(&b) || memcmp(&a,&b,sizeof(a)))return FALSE;
    *out=a;return TRUE;
}
static BOOL tte_literal_once(uintptr_t text,uintptr_t expected,TteLiteralProof *out) {
    TteLiteralProof p={0};uintptr_t vt=0,again=0;unsigned matches=0;char name[128];
    if(!out || !tte_pointer(text) || !read_exact(text,&vt,8) ||
       vt!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA ||
       !tte_cstring_utf8(text+0x198,name,sizeof(name)) || strcmp(name,"TooltipText") ||
       !read_exact(text+0xE8,&p.supply,8) || !tte_pointer(p.supply))return FALSE;
    p.text=text;
    for(unsigned list=0;list<4u;++list) {
        uintptr_t head=p.supply+(uintptr_t)list*0x18u;
        if(!read_exact(head,&p.array[list],8) || !read_exact(head+8,&p.capacity[list],4) ||
           !read_exact(head+0xC,&p.count[list],4) || p.count[list]>TTE_EXPRESSION_LIMIT ||
           p.capacity[list]<p.count[list] || p.capacity[list]>4096u ||
           (p.count[list] && (!tte_pointer(p.array[list]) ||
            p.array[list]>UINTPTR_MAX-(uintptr_t)p.count[list]*0x1D8u)))return FALSE;
        for(unsigned i=0;i<p.count[list];++i) {
            uintptr_t entry=p.array[list]+(uintptr_t)i*0x1D8u;uint32_t property=0;
            if(!read_exact(entry+0x20,&property,4))return FALSE;
            if(property!=0x917u)continue;
            if(++matches!=1u || !read_exact(entry+0x188,&p.expression,8) ||
               !tte_pointer(p.expression) || (expected && expected!=p.expression))return FALSE;
            p.entry=entry;
        }
    }
    if(matches!=1u || !read_exact(text+0xE8,&again,8) || p.supply!=again)return FALSE;
    *out=p;return TRUE;
}
static BOOL tte_literal_sample(uintptr_t text,uintptr_t expected,TteLiteralProof *out) {
    TteLiteralProof a={0},b={0};
    if(!out || !tte_literal_once(text,expected,&a) || !tte_literal_once(text,expected,&b) ||
       memcmp(&a,&b,sizeof(a)))return FALSE;
    *out=a;return TRUE;
}
static BOOL tte_root_prefab_bound(const TteSource *source,uintptr_t prefab);
static BOOL tte_game_owner_record(TteCachePool *pool,uintptr_t prefab,uintptr_t *record);
static TteCachePool *tte_root_owner_state(const TteSource *source,uintptr_t prefab) {
    uintptr_t definition=0;
    if(!source || source->game_mode!=TTE_GAME_ROOT || source->actual_text || source->manager ||
       source->owned_cache || source->cache_depth || !source->game_slot ||
       source->game_slot>TTE_ROOT_OWNER_LIMIT || !source->game_info)return NULL;
    TteRootOwner *slot=&tte_root_owner[source->game_slot-1u];
    if(slot->source!=source->source || slot->prefab!=prefab || slot->state.context!=source->context ||
       slot->state.game_record!=source->game_info ||
       (uint64_t)InterlockedCompareExchange64(&slot->state.serial,0,0)!=source->cache_serial ||
       !read_exact(source->source+0x1D8,&definition,8) || definition!=slot->definition ||
       !tte_root_prefab_bound(source,prefab))return NULL;
    return &slot->state;
}
/* C33590 first casts the source Widget to PushButton. Exact-EXE complete
 * RTTI proves one Widget and no PushButton base for these two ROOT classes
 * (6315CE8 UberWidget,656D6E8 Container; object/CD offsets zero). Together
 * with the separately required absent prefab GameTooltipActionAny this is
 * the same noAction route as TEXT. No RTTI/callback/getter is invoked here.
 * A typed child still requires its actual inline-link TEXT, without exception. */
static BOOL tte_game_source_vtable(BOOL root,uintptr_t vtable) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    return vtable==base+TEXT_VTABLE_RVA ||
        (root && (vtable==base+0x6315CE8u || vtable==base+0x656D6E8u));
}
static BOOL tte_game_binding_sample(const TteSource *source,uintptr_t prefab,TteGameBinding *out) {
    TteGameBinding g={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),p=0;
    uint32_t type=UINT32_MAX,menu=UINT32_MAX;unsigned char rgba[16];
    if(!source || !source->game_info || !out)return FALSE;
    BOOL root=source->game_mode==TTE_GAME_ROOT;
    uintptr_t actual_text=root?source->source:source->actual_text;
    TteCachePool *pool=NULL;
    if(root)pool=tte_root_owner_state(source,prefab);
    else if(source->game_mode==TTE_GAME_TYPED && source->actual_text &&
            source->cache_depth && source->cache_depth<TTE_LAYER_LIMIT)
        pool=&tte_cache_pool[source->cache_depth];
    if(!pool)return FALSE;
    if(pool->game_record!=source->game_info || !pool->owner_initialized ||
       !read_exact(actual_text,&g.source_vtable,8) || !tte_game_source_vtable(root,g.source_vtable) ||
       !read_exact(source->game_info,g.record,0x1Bu) ||
       !read_exact(source->game_info+0x20,g.record+0x20,0x18u))return FALSE;
    uint32_t index=1,timer=0;uint16_t selection=1;
    memcpy(&index,g.record,4);memcpy(&timer,g.record+4,4);memcpy(&selection,g.record+0x18,2);
    if(index || selection || g.record[0x1A]!=1u ||
       !read_exact(base+0x65216A0u,rgba,sizeof(rgba)) || memcmp(g.record+8,rgba,sizeof(rgba)) ||
       !tte_delay_sample(&g.delay) || timer!=g.delay.value)return FALSE;
    memcpy(&p,g.record+0x20,8);if(p!=prefab)return FALSE;
    memcpy(&p,g.record+0x28,8);if(p!=actual_text)return FALSE;
    memcpy(&p,g.record+0x30,8);if(p!=(uintptr_t)pool->owner)return FALSE;
    if(!read_exact(base+TTE_RVA_GAME_INFO_TYPE,&type,4) ||
       !read_exact(base+TTE_RVA_GAME_MENU_TYPE,&menu,4) ||
       !tte_info_binding_at(prefab,source->game_info,type,&g.model) ||
       !tte_info_binding_at(prefab,source->game_info+0x18,menu,&g.menu) ||
       !tte_any_sample(prefab,base+TTE_RVA_GAME_ACTION_ANY,0,&g.action) || g.action.entry ||
       !tte_any_sample(prefab,base+TTE_RVA_GAME_SECTION_ANY,4,&g.section))return FALSE;
    if(root) {
        /* Root pins only its original source Any. Native global fallback is a
         * separate typed-builder contract and is not consulted here. */
        if(!tte_extra_binding_sample(actual_text,&g.extra.source))return FALSE;
        g.extra.mode=1;g.extra.selected=g.extra.source;
    } else if(!tte_effective_extra_sample(actual_text,FALSE,&g.extra))return FALSE;
    if(source->native_body && (!source->native_body_expression ||
       !tte_literal_sample(source->native_body,source->native_body_expression,&g.literal)))return FALSE;
    uint16_t count=0;memcpy(&count,g.section.value+2,2);
    /* A multi-section tooltip needs a separate complete-content traversal.
     * Never silently read only its initial closed section. */
    if(count>1u)return FALSE;
    *out=g;return TRUE;
}
static BOOL tte_game_binding_current(const TteSource *source,uintptr_t prefab,const TteGameBinding *expected) {
    TteGameBinding current={0};
    return expected && tte_game_binding_sample(source,prefab,&current) &&
           !memcmp(&current,expected,sizeof(current));
}
typedef enum TteRootKind {
    TTE_ROOT_UNCONFIRMED,TTE_ROOT_CUSTOM,TTE_ROOT_PLAIN,TTE_ROOT_ABSENT
} TteRootKind;
static TteRootKind tte_root_kind(const TteData *data,const TteExtraBinding *extra) {
    if(!data || !tte_extra_default(extra) || data->callback!=extra->ref ||
       (data->widget && data->text))return TTE_ROOT_UNCONFIRMED;
    return data->widget?TTE_ROOT_CUSTOM:(data->text?TTE_ROOT_PLAIN:TTE_ROOT_ABSENT);
}
static TteRootKind tte_root_event_kind(const TteData *data,const TteExtraBinding *extra,const TteEvent *event) {
    TteRootKind kind=tte_root_kind(data,extra);
    /* Base30DF7A0 clears handled6 when neither an own custom widget nor
     * nonempty own text exists. It skips assigning Extra's callback in that
     * branch. A non-NULL source Extra ref therefore does not imply output.
     * Keep the ordinary callback check for every produced/handled result.
     * The caller still requires fresh absent own properties and known VT;
     * an actual TEXT's inline links are a separate, honestly named document. */
    if(kind==TTE_ROOT_UNCONFIRMED && data && extra && event && tte_extra_default(extra) &&
       event->type==0x1Du && event->data==(uintptr_t)data && !event->control[2] &&
       !data->text && !data->widget && !data->callback)return TTE_ROOT_ABSENT;
    return kind;
}
static BOOL tte_manager_sample(uintptr_t context,TteMetadata *metadata) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),array=0,again=0;
    uint32_t capacity=0,count=0,capacity_again=0,count_again=0;unsigned matches=0;
    if(!tte_pointer(context) || context>UINTPTR_MAX-0x26Cu ||
       !read_exact(context+0x260,&array,8) ||
       !read_exact(context+0x268,&capacity,4) || !read_exact(context+0x26C,&count,4) ||
       count>TTE_CALLBACK_LIMIT || capacity<count || capacity>256u ||
       (count && (!tte_pointer(array) || array>UINTPTR_MAX-(uintptr_t)count*0x50u)))return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t record=array+(uintptr_t)i*0x50u,owner=0,functor=0,vt=0,bound_owner=0;
        if(!read_exact(record,&owner,8) || !read_exact(record+0x40,&functor,8))return FALSE;
        if(!functor)continue;
        if(!tte_pointer(functor) || !read_exact(functor,&vt,8))return FALSE;
        if(vt!=base+TTE_VT_NESTED_FUNCTOR)continue;
        if(!tte_pointer(owner) || !read_exact(owner,&vt,8) ||
           (vt!=base+TTE_VT_MANAGER && vt!=base+TTE_VT_EU5_MANAGER) ||
           !read_exact(functor+8,&bound_owner,8) || owner!=bound_owner || ++matches!=1u)return FALSE;
        metadata->manager=owner;metadata->manager_vtable=vt;metadata->functor=functor;
    }
    if(!read_exact(context+0x260,&again,8) || array!=again ||
       !read_exact(context+0x268,&capacity_again,4) || capacity!=capacity_again ||
       !read_exact(context+0x26C,&count_again,4) || count!=count_again)return FALSE;
    metadata->callbacks=array;metadata->callback_capacity=capacity;
    metadata->callback_count=count;return TRUE;
}
static BOOL tte_metadata_sample(const TteSource *source,TteMetadata *out) {
    TteMetadata m={0};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!source || !tte_pointer(source->source) || !tte_pointer(source->context) ||
       source->source>UINTPTR_MAX-0x1E0u || !read_exact(source->source,&m.source_vtable,8) ||
       !read_exact(source->source+0xD8,&m.source_flags,4) ||
       !read_exact(source->source+0x1D0,&m.text_ref,8) ||
       !read_exact(source->source+0x1D8,&m.creation_record,8))return FALSE;
    if(m.creation_record) {
        if(!tte_pointer(m.creation_record) || m.creation_record>UINTPTR_MAX-0x60u ||
           !read_exact(m.creation_record,&m.record_head,8) ||
           !read_exact(m.creation_record+0x58,&m.cached_widget,8))return FALSE;
        /* record_head remains unclassified; it is not labelled as a VT. */
        if(m.cached_widget && (!tte_pointer(m.cached_widget) || m.cached_widget>UINTPTR_MAX-0xF8u ||
           !read_exact(m.cached_widget,&m.cached_vtable,8) ||
           !read_exact(m.cached_widget+0xE0,&m.cached_context,8) ||
           !read_exact(m.cached_widget+0xF0,&m.cached_parent,8) ||
           !read_exact(m.cached_widget+0xD8,&m.cached_flags,4)))return FALSE;
    }
    if(!tte_manager_sample(source->context,&m))return FALSE;
    *out=m;return TRUE;
}
static TteResult tte_metadata_result(const TteOps *ops,const TteSource *source,TteMetadata *out) {
    TteMetadata a={0},b={0};
    if(out)ZeroMemory(out,sizeof(*out));
    if(!ops || !ops->source_current || !ops->source_current(ops->opaque,source))return TTE_STALE;
    if(!tte_metadata_sample(source,&a) || !tte_metadata_sample(source,&b))
        return ops->source_current(ops->opaque,source)?TTE_UNCONFIRMED:TTE_STALE;
    if(memcmp(&a,&b,sizeof(a)) || !ops->source_current(ops->opaque,source))return TTE_STALE;
    if(out)*out=a;return TTE_OK;
}
static BOOL tte_metadata(const TteOps *ops,const TteSource *source,TteMetadata *out) {
    return tte_metadata_result(ops,source,out)==TTE_OK;
}
static BOOL tte_node_structure_bounded(uintptr_t at,uintptr_t parent,uintptr_t context,
                                      unsigned depth,unsigned child_limit,TteNode *out) {
    TteNode n={0};
    if(!out || !child_limit || child_limit>TTE_ANCESTOR_CHILD_LIMIT || !tte_pointer(at) || at>UINTPTR_MAX-0x118u || depth>TTE_DEPTH_LIMIT ||
       !read_exact(at,&n.vtable,8) || !n.vtable ||
       !read_exact(at+0xF0,&n.parent,8) || n.parent!=parent ||
       !read_exact(at+0xE0,&n.context,8) || n.context!=context ||
       !read_exact(at+0xD8,&n.flags,4) || !read_exact(at+0x110,n.alpha,8) ||
       !read_exact(at+0xF8,&n.children,8) || !read_exact(at+0x100,&n.capacity,4) ||
       !read_exact(at+0x104,&n.count,4) || n.count>child_limit || n.capacity<n.count ||
       n.capacity>4096u || (n.count && (!tte_pointer(n.children) ||
       n.children>UINTPTR_MAX-(uintptr_t)n.count*8u)))return FALSE;
    n.widget=at;n.depth=depth;*out=n;return TRUE;
}
static BOOL tte_node_structure(uintptr_t at,uintptr_t parent,uintptr_t context,
                               unsigned depth,TteNode *out) {
    return tte_node_structure_bounded(at,parent,context,depth,TTE_CHILD_LIMIT,out);
}
static BOOL tte_node_sample(uintptr_t at,uintptr_t parent,uintptr_t context,unsigned depth,TteNode *out) {
    return tte_node_structure(at,parent,context,depth,out) && tte_expression_sample(at,out);
}
static TteResult tte_evaluated_node_result(uintptr_t at,uintptr_t parent,uintptr_t context,
                                          unsigned depth,TteNode *out) {
    if(!tte_node_structure(at,parent,context,depth,out))return TTE_STALE;
    tte_stage(TTE_STAGE_EXPRESSION_PROOF);
    return tte_expression_sample(at,out)?TTE_OK:TTE_UNCONFIRMED;
}
static BOOL tte_node_section_sample(const TteSource *source,TteNode *node) {
    if(!source->game_info)return TRUE;
    TteAnyWitness w={0};uint64_t hash=1469598103934665603ULL;
    if(!tte_any_sample(node->widget,(uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_GAME_SECTION_ANY,4,&w))return FALSE;
    const unsigned char *bytes=(const unsigned char *)&w;
    for(unsigned i=0;i<sizeof(w);++i)hash=(hash^bytes[i])*1099511628211ULL;
    node->section_stamp=hash;return TRUE;
}
static BOOL tte_node_captured_sample(const TteSource *source,uintptr_t prefab,TteNode *node);
static TteResult tte_collect(const TteOps *ops,TteDocument *document,uintptr_t at,
                             uintptr_t parent,unsigned depth,WCHAR *text) {
    TteNode node={0},repeat={0};TteResult result=TTE_UNREADABLE;
    ZeroMemory(text,TTE_TEXT_LIMIT*sizeof(WCHAR));
    if(document->node_count==TTE_NODE_LIMIT)return TTE_LIMIT;
    for(unsigned i=0;i<document->node_count;++i)if(document->node[i].widget==at)return TTE_STALE;
    if(!tte_node_sample(at,parent,document->source.context,depth,&node) ||
       !tte_node_section_sample(&document->source,&node) ||
       !tte_node_captured_sample(&document->source,document->prefab,&node))goto done;
    TtePublicState public_state=ops->node_public(ops->opaque,&document->source,document->prefab,&node);
    if(public_state==TTE_PUBLIC_UNCONFIRMED) {result=TTE_UNCONFIRMED;goto done;}
    document->node[document->node_count++]=node;
    if(public_state==TTE_PUBLIC_TEXT) {
        if(node.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA ||
           !ops->text_read(ops->opaque,at,text,TTE_TEXT_LIMIT))goto done;
        unsigned length=0;while(length<TTE_TEXT_LIMIT && text[length])++length;
        if(length==TTE_TEXT_LIMIT) {result=TTE_LIMIT;goto done;}
        if(length) {
            unsigned separator=document->length?1u:0u;
            if(document->segment_count==TTE_SEGMENT_LIMIT ||
               length+separator>=TTE_RAW_LIMIT-document->length) {result=TTE_LIMIT;goto done;}
            if(separator)document->raw[document->length++]=L'\n';
            TteSegment *segment=&document->segment[document->segment_count++];
            segment->widget=at;segment->offset=document->length;segment->length=length;
            wmemcpy(document->raw+document->length,text,length);document->length+=length;
            document->raw[document->length]=0;
        }
    }
    if(public_state!=TTE_PUBLIC_HIDDEN)for(unsigned i=0;i<node.count;++i) {
        uintptr_t child=0,again=0;
        if(!read_exact(node.children+(uintptr_t)i*8u,&child,8))goto done;
        result=tte_collect(ops,document,child,at,depth+1u,text);
        if(result!=TTE_OK)goto done;
        if(!read_exact(node.children+(uintptr_t)i*8u,&again,8) || child!=again) {
            result=TTE_STALE;goto done;
        }
    }
    if(!tte_node_sample(at,parent,document->source.context,depth,&repeat) ||
       !tte_node_section_sample(&document->source,&repeat) ||
       !tte_node_captured_sample(&document->source,document->prefab,&repeat) ||
       memcmp(&node,&repeat,sizeof(node))) {result=TTE_STALE;goto done;}
    if(public_state!=ops->node_public(ops->opaque,&document->source,document->prefab,&repeat)) {
        result=TTE_STALE;goto done;
    }
    result=TTE_OK;
done:SecureZeroMemory(text,TTE_TEXT_LIMIT*sizeof(WCHAR));return result;
}
/* Full public tree only AFTER caller proves this exact prefab has the current
 * source model and visibility conditions. Contains raw formatting and each
 * actual TEXT source; the caller can map parsed links back to a live widget.
 * Unknown visibility, private controls, changing tree and size limits refuse.
 * Two complete samples also reject changes to text with a stable tree. */
static TteResult tte_read_prefab(const TteOps *ops,const TteSource *source,
                                uintptr_t prefab,TteDocument *out) {
    TteResult result=TTE_UNCONFIRMED;uintptr_t parent=0;
    TteDocument *repeat=NULL;WCHAR *text=NULL;
    if(!out)return TTE_UNREADABLE;SecureZeroMemory(out,sizeof(*out));
    if(!ops || !ops->hwnd_thread || !ops->source_current || !ops->prefab_bound ||
       !ops->node_public || !ops->text_read || !source ||
       !ops->hwnd_thread(ops->opaque) || !ops->source_current(ops->opaque,source) ||
       !ops->prefab_bound(ops->opaque,source,prefab))return TTE_UNCONFIRMED;
    repeat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*repeat));
    if(!repeat)return TTE_LIMIT;
    text=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,TTE_TEXT_LIMIT*sizeof(WCHAR));
    if(!text) {result=TTE_LIMIT;goto done;}
    if(!tte_pointer(prefab) || prefab>UINTPTR_MAX-0xF8u ||
       !read_exact(prefab+0xF0,&parent,8))goto done;
    out->source=*source;out->prefab=prefab;
    out->conditions_evaluated=source->conditions_evaluated;
    if(!source->actual_text) {
        if(!tte_extra_binding_sample(source->source,&out->extra))goto done;
        out->extra_proved=TRUE;
    }
    if(source->actual_text && !tte_typed_binding_sample(prefab,&out->binding))goto done;
    if(source->actual_text && !tte_info_sentinel(source->manager,source->native_info,NULL,&out->info))goto done;
    if(source->actual_text && !tte_info_binding_sample(prefab,source->native_info,&out->info_binding))goto done;
    if(source->game_info && !tte_game_binding_sample(source,prefab,&out->game))goto done;
    tte_stage(TTE_STAGE_READ_FIRST);
    result=tte_collect(ops,out,prefab,parent,0,text);
    if(result!=TTE_OK)goto done;
    if(out->extra_proved && !tte_extra_binding_current(source->source,&out->extra)) {result=TTE_STALE;goto done;}
    repeat->source=*source;repeat->prefab=prefab;
    repeat->conditions_evaluated=source->conditions_evaluated;
    if(!source->actual_text) {
        if(!tte_extra_binding_sample(source->source,&repeat->extra)) {result=TTE_STALE;goto done;}
        repeat->extra_proved=TRUE;
    }
    if(source->actual_text && !tte_typed_binding_sample(prefab,&repeat->binding)) {result=TTE_STALE;goto done;}
    if(source->actual_text && !tte_info_sentinel(source->manager,source->native_info,NULL,&repeat->info)) {result=TTE_STALE;goto done;}
    if(source->actual_text && !tte_info_binding_sample(prefab,source->native_info,&repeat->info_binding)) {result=TTE_STALE;goto done;}
    if(source->game_info && !tte_game_binding_sample(source,prefab,&repeat->game)) {result=TTE_STALE;goto done;}
    tte_stage(TTE_STAGE_READ_SECOND);
    result=tte_collect(ops,repeat,prefab,parent,0,text);
    if(result!=TTE_OK)goto done;
    tte_stage(TTE_STAGE_READ_COMPARE);
    if(memcmp(out,repeat,sizeof(*out)) || !ops->source_current(ops->opaque,source) ||
       !ops->prefab_bound(ops->opaque,source,prefab) ||
       (source->game_info && !tte_game_binding_current(source,prefab,&out->game)) ||
       (out->extra_proved && !tte_extra_binding_current(source->source,&out->extra))) {result=TTE_STALE;goto done;}
    if(!out->segment_count) {result=TTE_UNREADABLE;goto done;}
    if(source->native_body) {
        BOOL included=FALSE;
        for(unsigned i=0;i<out->segment_count;++i)if(out->segment[i].widget==source->native_body)included=TRUE;
        if(!included) {result=TTE_UNCONFIRMED;goto done;}
    }
    out->root_has_visibility_expression=out->node[0].has_visibility_expression;
    out->loaded=TRUE;
done:
    if(text) {SecureZeroMemory(text,TTE_TEXT_LIMIT*sizeof(WCHAR));HeapFree(GetProcessHeap(),0,text);}
    SecureZeroMemory(repeat,sizeof(*repeat));HeapFree(GetProcessHeap(),0,repeat);
    if(result!=TTE_OK)SecureZeroMemory(out,sizeof(*out));return result;
}
/* Read-only proof that the manager's generic cache currently owns the exact
 * prefab for the actual TEXT source. The shared builder uses 16-byte rows and
 * a ref-counted wrapper whose +28 is the actual widget. Never write this cache. */
static BOOL tte_typed_prefab_bound(const TteSource *source,uintptr_t prefab) {
    TteMetadata manager={0};uintptr_t vector=0,array=0,again=0;
    uint32_t capacity=0,count=0,capacity_again=0,count_again=0;unsigned matches=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!source || !source->actual_text || !source->manager || !prefab ||
       !source->owned_cache || !source->cache_depth || source->cache_depth>=TTE_LAYER_LIMIT ||
       !source->native_info || !tte_info_sentinel(source->manager,source->native_info,NULL,NULL))return FALSE;
    TteCachePool *pool=&tte_cache_pool[source->cache_depth];
    if(source->owned_cache!=(uintptr_t)&pool->vector || pool->context!=source->context ||
       pool->manager!=source->manager ||
       (source->game_info && source->game_info!=pool->game_record) ||
       (uint64_t)InterlockedCompareExchange64(&pool->serial,0,0)!=source->cache_serial ||
       pool->vector.array!=(uintptr_t)pool->row || pool->vector.capacity!=TTE_CACHE_LIMIT ||
       pool->vector.count>TTE_CACHE_LIMIT ||
       !tte_manager_sample(source->context,&manager) || manager.manager!=source->manager ||
       !(vector=source->owned_cache) ||
       !read_exact(vector,&array,8) || !read_exact(vector+8,&capacity,4) ||
       !read_exact(vector+0xC,&count,4) || count>128u || capacity<count || capacity>1024u ||
       (count && (!tte_pointer(array) || array>UINTPTR_MAX-(uintptr_t)count*16u)))return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t text=0,wrapper=0,vt=0,widget=0;
        if(!read_exact(array+(uintptr_t)i*16u,&text,8) ||
           !read_exact(array+(uintptr_t)i*16u+8,&wrapper,8))return FALSE;
        if(text!=source->actual_text)continue;
        if(!tte_pointer(wrapper) || !read_exact(wrapper,&vt,8) || vt!=base+TTE_VT_TYPED_WRAPPER ||
           !read_exact(wrapper+0x28,&widget,8))return FALSE;
        if(widget==prefab && ++matches!=1u)return FALSE;
    }
    return matches==1u && (uint64_t)InterlockedCompareExchange64(&pool->serial,0,0)==source->cache_serial &&
           read_exact(vector,&again,8) && array==again &&
           read_exact(vector+8,&capacity_again,4) && capacity==capacity_again &&
           read_exact(vector+0xC,&count_again,4) && count==count_again;
}
static BOOL tte_root_prefab_bound(const TteSource *source,uintptr_t prefab) {
    uintptr_t definition=0,cache=0,supply=0,bound=0,context=0;
    return source && !source->actual_text && tte_pointer(prefab) &&
           read_exact(source->source+0x1D8,&definition,8) && tte_pointer(definition) &&
           read_exact(definition+0x58,&cache,8) && cache==prefab &&
           read_exact(prefab+0xE0,&context,8) && context==source->context &&
           read_exact(prefab+0xE8,&supply,8) && tte_pointer(supply) &&
           read_exact(supply+0xF8,&bound,8) && bound==source->source;
}
/* Refuse a cache already managed by native hover/candidate UI. Our reader
 * owns no candidate and must not Hide another currently displayed tooltip. */
static BOOL tte_candidate_excluded(uintptr_t context,uintptr_t prefab) {
    uintptr_t array=0,again=0;uint32_t capacity=0,count=0,repeat_count=0;
    if(!read_exact(context+0x1C0,&array,8) || !read_exact(context+0x1C8,&capacity,4) ||
       !read_exact(context+0x1CC,&count,4) || count>32u || capacity<count || capacity>256u ||
       (count && (!tte_pointer(array) || array>UINTPTR_MAX-(uintptr_t)count*32u)))return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t widget=0;if(!read_exact(array+(uintptr_t)i*32u,&widget,8) || widget==prefab)return FALSE;
    }
    return read_exact(context+0x1C0,&again,8) && array==again &&
           read_exact(context+0x1CC,&repeat_count,4) && count==repeat_count;
}
static BOOL tte_native_tooltips_idle(uintptr_t context) {
    uint32_t count=1,again=1;
    return tte_pointer(context) && read_exact(context+0x1CC,&count,4) && count==0u &&
           read_exact(context+0x1CC,&again,4) && again==0u;
}
static BOOL tte_plain_extra_empty(uintptr_t ref) {
    unsigned char a[16],b[16];int32_t length=0;
    if(!tte_pointer(ref) || !read_exact(ref+0x20,a,sizeof(a)) ||
       !read_exact(ref+0x20,b,sizeof(b)) || memcmp(a,b,sizeof(a)))return FALSE;
    if((signed char)a[15]<0)memcpy(&length,a+8,4);else length=a[15];
    return length==0;
}
static BOOL tte_cache_owned(const TteSource *source,uintptr_t prefab) {
    return source && tte_candidate_excluded(source->context,prefab) &&
           (source->actual_text ? tte_typed_prefab_bound(source,prefab) : tte_root_prefab_bound(source,prefab)) &&
           (source->game_mode!=TTE_GAME_ROOT || tte_root_owner_state(source,prefab)!=NULL);
}
static BOOL tte_native_ready(const TteOps *ops,const TteSource *source) {
    return ops && ops->native_verified && ops->hwnd_thread && ops->source_current &&
           ops->native_verified(ops->opaque) && ops->hwnd_thread(ops->opaque) &&
           ops->source_current(ops->opaque,source);
}
static BOOL tte_property_lists(uintptr_t widget,TtePropertyLists *out) {
    TtePropertyLists p={0},again={0};
    if(!out || !tte_pointer(widget) || !read_exact(widget+0xE8,&p.supply,8))return FALSE;
    if(p.supply) {
        if(!tte_pointer(p.supply) || p.supply>UINTPTR_MAX-0x108u)return FALSE;
        for(unsigned i=0;i<4u;++i) {
            if(!read_exact(p.supply+(uintptr_t)i*0x18u,&p.list[i],sizeof(TteVector)) ||
               p.list[i].count>TTE_EXPRESSION_LIMIT || p.list[i].capacity<p.list[i].count ||
               p.list[i].capacity>1024u || (p.list[i].count &&
               (!tte_pointer(p.list[i].array) ||
                p.list[i].array>UINTPTR_MAX-(uintptr_t)p.list[i].count*0x1D8u)))return FALSE;
        }
        if(!read_exact(p.supply,again.list,sizeof(again.list)) ||
           memcmp(p.list,again.list,sizeof(p.list)))return FALSE;
    }
    if(!read_exact(widget+0xE8,&again.supply,8) || p.supply!=again.supply)return FALSE;
    *out=p;return TRUE;
}
static BOOL tte_refresh_storage_owned(const TteSource *source,uintptr_t prefab,
                                      const TteNode *original,uintptr_t supply) {
    uintptr_t current_supply=0;TteNode current={0};
    if(!original || !tte_cache_owned(source,prefab) ||
       !tte_node_structure(original->widget,original->parent,source->context,original->depth,&current) ||
       current.vtable!=original->vtable ||
       !read_exact(original->widget+0xE8,&current_supply,8) || current_supply!=supply)return FALSE;
    /* Compensation may run after focus/deadline loss. Its ownership proof is
     * structural: every parent still reciprocally owns this exact subtree. */
    for(unsigned steps=0;current.widget!=prefab;++steps) {
        uintptr_t parent_parent=0;TteNode parent={0};unsigned matches=0;
        if(steps>=TTE_DEPTH_LIMIT || !tte_pointer(current.parent) ||
           !read_exact(current.parent+0xF0,&parent_parent,8) ||
           !tte_node_structure(current.parent,parent_parent,source->context,0,&parent))return FALSE;
        for(unsigned i=0;i<parent.count;++i) {
            uintptr_t child=0;
            if(!read_exact(parent.children+(uintptr_t)i*8u,&child,8))return FALSE;
            if(child==current.widget)++matches;
        }
        if(matches!=1u)return FALSE;current=parent;
    }
    return TRUE;
}
static BOOL tte_refresh_hidden_owned(const TteSource *source,uintptr_t prefab,
                                     const TteNode *node,uintptr_t supply) {
    uint32_t flags=0;uintptr_t at=node?node->widget:0;
    if(!tte_refresh_storage_owned(source,prefab,node,supply) ||
       !read_exact(prefab+0xD8,&flags,4) || (flags&0x18u)!=0x18u)return FALSE;
    for(unsigned steps=0;;++steps) {
        if(steps>TTE_DEPTH_LIMIT || !read_exact(at+0xD8,&flags,4) || !(flags&8u))return FALSE;
        if(at==prefab)return TRUE;
        if(!read_exact(at+0xF0,&at,8) || !tte_pointer(at))return FALSE;
    }
}
static BOOL tte_refresh_idle(uintptr_t widget,uintptr_t supply,unsigned char processing) {
    uint32_t added=0,removed=0,pending=0;unsigned char flag=2;
    return read_exact(supply+0x100u,&flag,1) && flag==processing &&
           read_exact(supply+0x6Cu,&added,4) && !added &&
           read_exact(supply+0x84u,&removed,4) && !removed &&
           read_exact(widget+0x274u,&pending,4) && !pending;
}
static BOOL tte_refresh_member_owned(const TteSource *source,uintptr_t prefab,uintptr_t widget) {
    uintptr_t parent=0,supply=0;TteNode node={0};
    return read_exact(widget+0xF0,&parent,8) && read_exact(widget+0xE8,&supply,8) &&
           tte_node_structure(widget,parent,source->context,0,&node) &&
           tte_refresh_storage_owned(source,prefab,&node,supply);
}
enum {TTE_LISTENER_TEXT,TTE_LISTENER_PROGRESS};
typedef struct TteCaptureHead {uintptr_t array;uint32_t capacity,count;} TteCaptureHead;
static void tte_capture_hash(uint64_t *stamp,const void *data,SIZE_T size) {
    const unsigned char *bytes=data;
    for(SIZE_T i=0;i<size;++i)*stamp=(*stamp^bytes[i])*1099511628211ULL;
}
static BOOL tte_capture_head(uintptr_t at,unsigned limit,unsigned stride,TteCaptureHead *out) {
    TteCaptureHead head={0};
    if(!read_exact(at,&head,sizeof(head)) || head.count>limit || head.capacity<head.count ||
       head.capacity>1024u || (head.count && (!tte_pointer(head.array) ||
       head.array>UINTPTR_MAX-(uintptr_t)head.count*stride)))return FALSE;
    *out=head;return TRUE;
}
/* Read metadata only. Non-final ancestor variants are ignored by3142B40;
 * their opaque payload is neither inspected nor treated as a model target. */
static BOOL tte_capture_model(uintptr_t supply,uint32_t type,uintptr_t widget,BOOL local,
                              BOOL *final,uint64_t *stamp) {
    TteCaptureHead head={0};unsigned matches=0;uintptr_t selected=0;
    unsigned char tag=0,terminal=0;uint32_t registered=0;
    *final=FALSE;
    if(!supply)return !local;
    if(!tte_capture_head(supply+0x90u,TTE_TYPED_LIMIT,64u,&head))return FALSE;
    tte_capture_hash(stamp,&head,sizeof(head));
    for(unsigned i=0;i<head.count;++i) {
        uintptr_t at=head.array+(uintptr_t)i*64u;
        if(!read_exact(at+0x38,&registered,4))return FALSE;
        tte_capture_hash(stamp,&registered,4);
        if(registered!=type)continue;
        if(++matches!=1u || !read_exact(at+0x30,&tag,1) ||
           !read_exact(at+0x3C,&terminal,1) || terminal>1u)return FALSE;
        selected=at;
    }
    tte_capture_hash(stamp,&selected,8);tte_capture_hash(stamp,&tag,1);
    tte_capture_hash(stamp,&terminal,1);
    if(local || terminal) {
        uintptr_t pointer=0;
        if(matches!=1u || tag!=1u || !read_exact(selected,&pointer,8) || pointer!=widget)return FALSE;
        tte_capture_hash(stamp,&pointer,8);
    }
    TteCaptureHead repeat={0};
    if(!tte_capture_head(supply+0x90u,TTE_TYPED_LIMIT,64u,&repeat) ||
       memcmp(&head,&repeat,sizeof(head)))return FALSE;
    *final=terminal!=0;return TRUE;
}
/* The local borrowed self may be final0. Follow the actual native redirect
 * before the physical parent, stopping only at a final borrowed self or NULL.
 * No converter/getter is invoked by this bounded worker-safe witness. */
static BOOL tte_capture_resolve(const TteSource *source,uintptr_t widget,uint32_t type,
                                uint64_t *stamp) {
    uintptr_t visited[64]={0},at=widget;unsigned count=0;BOOL local=TRUE;
    while(at) {
        uintptr_t vt=0,context=0,supply=0,parent=0,redirect=0;BOOL final=FALSE;
        if(count==64u || !tte_pointer(at))return FALSE;
        for(unsigned i=0;i<count;++i)if(visited[i]==at)return FALSE;
        visited[count++]=at;
        if(!read_exact(at,&vt,8) || !tte_pointer(vt) ||
           !read_exact(at+0xE0,&context,8) || context!=source->context ||
           !read_exact(at+0xE8,&supply,8) || (supply && !tte_pointer(supply)) ||
           !read_exact(at+0xF0,&parent,8) || (parent && !tte_pointer(parent)) ||
           (supply && !read_exact(supply+0xF8,&redirect,8)) ||
           (redirect && !tte_pointer(redirect)))return FALSE;
        uintptr_t identity[]={at,vt,context,supply,parent,redirect};
        tte_capture_hash(stamp,identity,sizeof(identity));
        if(!tte_capture_model(supply,type,widget,local,&final,stamp))return FALSE;
        if(final)return TRUE;
        uintptr_t next=redirect?redirect:parent;
        if(!redirect && parent) {
            TteCaptureHead children={0};unsigned matches=0;
            if(!tte_capture_head(parent+0xF8,TTE_CHILD_LIMIT,8u,&children))return FALSE;
            tte_capture_hash(stamp,&children,sizeof(children));
            for(unsigned i=0;i<children.count;++i) {
                uintptr_t child=0;
                if(!read_exact(children.array+(uintptr_t)i*8u,&child,8))return FALSE;
                tte_capture_hash(stamp,&child,8);if(child==at)++matches;
            }
            if(matches!=1u)return FALSE;
        }
        local=FALSE;at=next;
    }
    return TRUE;
}
static BOOL tte_capture_hidden(const TteSource *source,uintptr_t prefab,uintptr_t widget,
                               uint64_t *stamp) {
    uintptr_t at=widget;unsigned steps=0;
    if(widget==prefab || !tte_refresh_member_owned(source,prefab,widget))return FALSE;
    for(;;) {
        uintptr_t parent=0;TteNode node={0};
        if(steps++>TTE_DEPTH_LIMIT || !read_exact(at+0xF0,&parent,8) ||
           !tte_node_structure(at,parent,source->context,0,&node) || !(node.flags&8u) ||
           (at==widget && node.count))return FALSE;
        uintptr_t identity[]={at,node.vtable,node.parent,node.context,node.children};
        tte_capture_hash(stamp,identity,sizeof(identity));
        tte_capture_hash(stamp,&node.capacity,4);tte_capture_hash(stamp,&node.count,4);
        if(at==prefab)return (node.flags&0x18u)==0x18u;
        if(!tte_pointer(parent))return FALSE;at=parent;
    }
}
static BOOL tte_captured_visibility_once(const TteSource *source,uintptr_t prefab,uintptr_t widget,
                                        uintptr_t callback,TteCapturedVisibilityProof *out) {
    TteCapturedVisibilityProof proof={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    uintptr_t vt=0,owner=0,supply=0,canvas=0,text_getter=0,layout_callback=0;
    uint32_t kind=0,expected=0,argument=1,slot=1;
    int32_t guard=0,index=0,canvas_index=0;unsigned char optional=1,enabled=0;
    TteCaptureHead main={0},aux={0},models={0},primary={0},node_chain={0};
    uint64_t stamp=1469598103934665603ULL;uintptr_t function=0;
    if(!source || !out || !tte_pointer(callback) ||
       !read_exact(widget,&vt,8) || vt!=base+TEXT_VTABLE_RVA ||
       !read_exact(vt+0x260u,&text_getter,8) || text_getter!=base+0x6C4F40u ||
       !read_exact(vt+0x278u,&layout_callback,8) || layout_callback!=base+0x3163520u ||
       !read_exact(callback,&vt,8) || vt!=base+0x6578178u ||
       !read_exact(callback+8,&owner,8) || owner!=widget ||
       !read_exact(callback+0x10,&proof.request,8) || !tte_pointer(proof.request) ||
       proof.request>UINTPTR_MAX-0xC8u ||
       !read_exact(widget+0xE8,&supply,8) || !tte_pointer(supply) ||
       !read_exact(supply+0x101,&enabled,1) || enabled!=1u ||
       !read_exact(widget+0x244,&canvas_index,4) ||
       !read_exact(source->context+0xC8,&canvas,8) || (canvas && canvas_index!=-1) ||
       !tte_capture_hidden(source,prefab,widget,&stamp) ||
       !read_exact(base+0x8350D08u,&guard,4) || !guard || guard==-1 ||
       !read_exact(base+0x83521A4u,&expected,4) || expected!=UINT32_MAX)return FALSE;
    proof.callback=callback;
    tte_capture_hash(&stamp,&supply,8);tte_capture_hash(&stamp,&canvas,8);
    tte_capture_hash(&stamp,&canvas_index,4);tte_capture_hash(&stamp,&guard,4);
    tte_capture_hash(&stamp,&expected,4);
    /* A datacontext apply can replace self with a final model inside the
     * same native dispatch. Ancestors finish before this fresh child proof;
     * this TEXT's own381 route is unsupported before any callback executes. */
    TtePropertyLists properties={0};
    if(!tte_property_lists(widget,&properties))return FALSE;
    tte_capture_hash(&stamp,&properties,sizeof(properties));
    for(unsigned list=0;list<4u;++list)for(unsigned i=0;i<properties.list[list].count;++i) {
        uint32_t property=0;
        if(!read_exact(properties.list[list].array+(uintptr_t)i*0x1D8u+0x20,&property,4) ||
           property==0x381u)return FALSE;
        tte_capture_hash(&stamp,&property,4);
    }
    if(!tte_capture_head(proof.request,1u,0x60u,&main) || main.count!=1u ||
       !tte_capture_head(proof.request+0xA0,0u,0x30u,&aux) ||
       !tte_capture_head(proof.request+0xB8,1u,8u,&models) || models.count!=1u ||
       !tte_capture_head(proof.request+0x18,0u,0x20u,&primary) ||
       !read_exact(models.array,&proof.self_type,4) || proof.self_type==UINT32_MAX ||
       !read_exact(proof.request+0x34,&argument,4) || argument ||
       !read_exact(proof.request+0x38,&kind,4) || kind!=3u ||
       !read_exact(proof.request+0x40,&function,8) || function!=base+0x791520u ||
       !read_exact(proof.request+0x58,&kind,4) || kind!=expected ||
       !read_exact(proof.request+0x5C,&optional,1) || optional ||
       !read_exact(proof.request+0x64,&index,4) || index!=-1)return FALSE;
    proof.main_node=main.array;
    tte_capture_hash(&stamp,&main,sizeof(main));tte_capture_hash(&stamp,&aux,sizeof(aux));
    tte_capture_hash(&stamp,&models,sizeof(models));tte_capture_hash(&stamp,&primary,sizeof(primary));
    if(!tte_capture_head(proof.main_node,0u,0x20u,&node_chain) ||
       !read_exact(proof.main_node+0x1C,&argument,4) || argument ||
       !read_exact(proof.main_node+0x20,&kind,4) || kind!=1u ||
       !read_exact(proof.main_node+0x28,&function,8) || function!=base+0x3113BE0u ||
       !read_exact(proof.main_node+0x40,&expected,4) || expected!=proof.self_type ||
       !read_exact(proof.main_node+0x44,&optional,1) || optional ||
       !read_exact(proof.main_node+0x48,&slot,4) || slot ||
       !read_exact(proof.main_node+0x4C,&index,4) || index ||
       !tte_capture_resolve(source,widget,proof.self_type,&stamp))return FALSE;
    tte_capture_hash(&stamp,&node_chain,sizeof(node_chain));
    tte_capture_hash(&stamp,&proof.callback,8);tte_capture_hash(&stamp,&proof.request,8);
    tte_capture_hash(&stamp,&proof.main_node,8);tte_capture_hash(&stamp,&proof.self_type,4);
    /* All accepted control values are exact constants or fields retained in
     * proof. No debug string, literal, arbitrary Any or AST is read. */
    proof.stamp=stamp;*out=proof;return TRUE;
}
static BOOL tte_captured_visibility_sample(const TteSource *source,uintptr_t prefab,uintptr_t widget,
                                          uintptr_t callback,TteCapturedVisibilityProof *out) {
    TteCapturedVisibilityProof first={0},repeat={0};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!tte_captured_visibility_once(source,prefab,widget,callback,&first) ||
       !tte_captured_visibility_once(source,prefab,widget,callback,&repeat) ||
       memcmp(&first,&repeat,sizeof(first)))return FALSE;
    *out=first;return TRUE;
}
/* Both exact renderer classes use native property apply32BEB80 at VT+10.
 * Text properties delegate to D0 even when the ontextchanged list is empty. */
static BOOL tte_text_renderer_owned(uintptr_t widget) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),renderer=0,vt=0,owner=0;
    uintptr_t again=0,vt_again=0,owner_again=0;
    return tte_pointer(widget) && read_exact(widget+0xD0,&renderer,8) &&
           tte_pointer(renderer) && read_exact(renderer,&vt,8) &&
           (vt==base+0x65818B0u || vt==base+0x6582F60u) &&
           read_exact(renderer+0x18,&owner,8) && owner==widget &&
           read_exact(widget+0xD0,&again,8) && again==renderer &&
           read_exact(renderer,&vt_again,8) && vt_again==vt &&
           read_exact(renderer+0x18,&owner_again,8) && owner_again==owner;
}
/* Read-only production predicate, also exercised with synthetic own objects.
 * Wrapper identity alone is insufficient: pin its real callee and reciprocal
 * native receiver. No function is invoked by this helper. */
static BOOL tte_listener_allowed(const TteSource *source,uintptr_t prefab,uintptr_t widget,
                                 uintptr_t callback,unsigned kind) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,function=0,receiver=0;
    uintptr_t renderer=0,owner=0,receiver_vt=0;int32_t adjustment=0;
    if(!tte_pointer(callback) || !read_exact(callback,&vt,8) ||
       !tte_refresh_member_owned(source,prefab,widget))return FALSE;
    if(kind==TTE_LISTENER_TEXT && vt==base+0x65830C0u) {
        if(!read_exact(callback+8,&function,8) || function!=base+0x32BEB70u ||
           !read_exact(callback+0x18,&receiver,8) || !tte_pointer(receiver) ||
           !read_exact(widget+0xD0,&renderer,8) || receiver!=renderer ||
           !tte_text_renderer_owned(widget))return FALSE;
    } else if(kind==TTE_LISTENER_TEXT && vt==base+0x6578178u) {
        uintptr_t supply=0;unsigned char captured_layout_enabled=2;
        if(!read_exact(callback+8,&receiver,8) || receiver!=widget ||
           !read_exact(widget,&receiver_vt,8) || receiver_vt!=base+TEXT_VTABLE_RVA ||
           !read_exact(widget+0xE8,&supply,8) || !tte_pointer(supply) ||
           !read_exact(supply+0x101,&captured_layout_enabled,1) || captured_layout_enabled>1u)return FALSE;
        /* With101=0 the native callback does not read its captured request.
         * Enabled101 permits only the exact owned-leaf visibility route. */
        if(captured_layout_enabled) {
            TteCapturedVisibilityProof proof={0};tte_stage(TTE_STAGE_TEXT_CAPTURED);
            if(!tte_captured_visibility_sample(source,prefab,widget,callback,&proof))return FALSE;
        }
    } else if(kind==TTE_LISTENER_PROGRESS && vt==base+0x65793B0u) {
        uintptr_t a=0,b=0,content=0;
        if(!read_exact(callback+8,&function,8) || function!=base+0x32275D0u ||
           !read_exact(callback+0x10,&adjustment,4) || adjustment ||
           !read_exact(callback+0x20,&receiver,8) || !tte_pointer(receiver) ||
           !read_exact(receiver,&receiver_vt,8) || receiver_vt!=base+0x6319C88u ||
           !tte_refresh_member_owned(source,prefab,receiver) ||
           !read_exact(receiver+0x300,&a,8) || !read_exact(receiver+0x308,&b,8) ||
           (a!=widget && b!=widget) || !read_exact(receiver+0x2F0,&content,8) ||
           (content && !tte_refresh_member_owned(source,prefab,content)))return FALSE;
    } else return FALSE;
    uintptr_t repeat_vt=0,repeat_receiver=0,repeat_function=0;
    unsigned receiver_offset=kind==TTE_LISTENER_PROGRESS?0x20u:
        (vt==base+0x6578178u?8u:0x18u);
    if(!read_exact(callback,&repeat_vt,8) || repeat_vt!=vt ||
       !read_exact(callback+receiver_offset,&repeat_receiver,8) || repeat_receiver!=receiver)return FALSE;
    if(function && (!read_exact(callback+8,&repeat_function,8) || repeat_function!=function))return FALSE;
    if(kind==TTE_LISTENER_TEXT && vt==base+0x65830C0u &&
       (!read_exact(widget+0xD0,&owner,8) || owner!=receiver ||
        !tte_text_renderer_owned(widget)))return FALSE;
    return TRUE;
}
static BOOL tte_listener_list_safe(const TteSource *source,uintptr_t prefab,uintptr_t widget,
                                  unsigned offset,unsigned kind,BOOL empty_only) {
    uintptr_t array=0,again=0;uint32_t capacity=0,count=0,cap_again=0,count_again=0;
    if(!read_exact(widget+offset,&array,8) || !read_exact(widget+offset+8,&capacity,4) ||
       !read_exact(widget+offset+0xC,&count,4) || count>TTE_CALLBACK_LIMIT || capacity<count ||
       capacity>4096u || (empty_only && count) ||
       (count && (!tte_pointer(array) || array>UINTPTR_MAX-(uintptr_t)count*0x48u)))return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t callback=0;
        if(!read_exact(array+(uintptr_t)i*0x48u+0x40u,&callback,8) ||
           !tte_listener_allowed(source,prefab,widget,callback,kind))return FALSE;
    }
    return read_exact(widget+offset,&again,8) && read_exact(widget+offset+8,&cap_again,4) &&
           read_exact(widget+offset+0xC,&count_again,4) &&
           array==again && capacity==cap_again && count==count_again;
}
/* A loaded document retains this proof even on TEXT without property306.
 * The same pure sampler runs during collection and worker DocCurrent; a
 * changed captured callee, resolver edge or model target invalidates it. */
static BOOL tte_node_captured_sample(const TteSource *source,uintptr_t prefab,TteNode *node) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),supply=0;
    uint64_t stamp=1469598103934665603ULL;unsigned char enabled=0;
    TteCaptureHead list={0},repeat={0};
    node->captured_stamp=0;
    if(node->vtable!=base+TEXT_VTABLE_RVA)return TRUE;
    if(!tte_capture_head(node->widget+0x2D0,TTE_CALLBACK_LIMIT,0x48u,&list) ||
       !read_exact(node->widget+0xE8,&supply,8) ||
       (supply && (!tte_pointer(supply) || !read_exact(supply+0x101,&enabled,1))) || enabled>1u)return FALSE;
    tte_capture_hash(&stamp,&list,sizeof(list));tte_capture_hash(&stamp,&supply,8);
    tte_capture_hash(&stamp,&enabled,1);
    for(unsigned i=0;i<list.count;++i) {
        uintptr_t callback=0,vt=0,receiver=0,function=0;
        if(!read_exact(list.array+(uintptr_t)i*0x48u+0x40u,&callback,8) ||
           !tte_pointer(callback) || !read_exact(callback,&vt,8))return FALSE;
        tte_capture_hash(&stamp,&callback,8);tte_capture_hash(&stamp,&vt,8);
        if(vt==base+0x6578178u) {
            if(!read_exact(callback+8,&receiver,8) || receiver!=node->widget)return FALSE;
            tte_capture_hash(&stamp,&receiver,8);
            if(enabled) {
                TteCapturedVisibilityProof proof={0};
                if(!tte_captured_visibility_sample(source,prefab,node->widget,callback,&proof))return FALSE;
                tte_capture_hash(&stamp,&proof,sizeof(proof));
            }
        } else {
            if(!tte_listener_allowed(source,prefab,node->widget,callback,TTE_LISTENER_TEXT) ||
               !read_exact(callback+8,&function,8) ||
               !read_exact(callback+0x18,&receiver,8))return FALSE;
            tte_capture_hash(&stamp,&function,8);tte_capture_hash(&stamp,&receiver,8);
        }
    }
    if(!tte_capture_head(node->widget+0x2D0,TTE_CALLBACK_LIMIT,0x48u,&repeat) ||
       memcmp(&list,&repeat,sizeof(list)))return FALSE;
    node->captured_stamp=stamp;return TRUE;
}
typedef struct TteBoxLayoutProof {
    TteNode box,parent;
    uintptr_t supply,parent_supply,query[3],parent_query;
    TteCaptureHead listeners;
    uint64_t children_stamp;
    int32_t counter;
    uint32_t direction;
    unsigned char skip,mode,flags,reserved;
    float size[2],measured[2],minimum[2],maximum[2],padding[4];
    float parent_size[2],parent_measured[2],parent_minimum[2],parent_maximum[2];
} TteBoxLayoutProof;
static BOOL tte_layout_finite(float value) {
    uint32_t bits=0;memcpy(&bits,&value,4);
    return (bits&0x7F800000u)!=0x7F800000u;
}
static BOOL tte_layout_pair(uintptr_t at,float out[2]) {
    return read_exact(at,out,8) && tte_layout_finite(out[0]) && tte_layout_finite(out[1]);
}
static float tte_layout_clamp(float value,float minimum,float maximum) {
    return minimum<=value?(maximum<value?maximum:value):minimum;
}
/* Pure proof for the common Box layout reached by event5. Hidden children
 * with skip2F0 are excluded by both31BF460 and31BE5B0, including child virtual
 * getters, size/position setters and Any removal. Exact no-change size/minimum
 * predicates also exclude events8/7/5 in3286F90/3286DF0. No layout is invoked. */
static BOOL tte_box_layout_once(const TteSource *source,uintptr_t prefab,uintptr_t layout,
                                TteBoxLayoutProof *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),parent=0,parent_parent=0;
    TteBoxLayoutProof p={0};
    tte_stage(TTE_STAGE_GEOMETRY_BOX_IDENTITY);
    if(!source || !out || !read_exact(layout+0xF0,&parent,8) || !tte_pointer(parent) ||
       !read_exact(parent+0xF0,&parent_parent,8) ||
       !tte_node_structure(layout,parent,source->context,0,&p.box) ||
       (p.box.vtable!=base+0x630F7E0u && p.box.vtable!=base+0x630FE00u) ||
       !tte_node_structure(parent,parent_parent,source->context,0,&p.parent) ||
       p.parent.vtable!=base+0x6315CE8u ||
       !read_exact(layout+0xE8,&p.supply,8) ||
       !read_exact(parent+0xE8,&p.parent_supply,8) ||
       !tte_refresh_hidden_owned(source,prefab,&p.box,p.supply) ||
       !tte_refresh_hidden_owned(source,prefab,&p.parent,p.parent_supply))return FALSE;
    tte_stage(TTE_STAGE_GEOMETRY_BOX_FIELDS);
    if(!read_exact(p.box.vtable+0x30,&p.query[0],8) || p.query[0]!=base+0x31BF6B0u ||
       !read_exact(p.box.vtable+0x40,&p.query[1],8) || p.query[1]!=base+0x31BF790u ||
       !read_exact(p.box.vtable+0x248,&p.query[2],8) || p.query[2]!=base+0x31BE5B0u ||
       !read_exact(p.parent.vtable+0x40,&p.parent_query,8) || p.parent_query!=base+0x30DE0E0u ||
       !read_exact(layout+0x2F0,&p.skip,1) || !(p.skip&1u) ||
       !read_exact(layout+0x2F4,&p.counter,4) || p.counter ||
       !read_exact(layout+0x2F8,&p.mode,1) || (p.mode!=0u && p.mode!=3u) ||
       !read_exact(layout+0x2F9,&p.flags,1) || (p.flags!=0u && p.flags!=4u) ||
       !read_exact(layout+0x314,&p.direction,4) ||
       !read_exact(layout+0x2D0,&p.listeners,sizeof(p.listeners)) || p.listeners.count ||
       p.listeners.capacity>4096u ||
       !tte_listener_list_safe(source,prefab,layout,0x2D0u,0,TRUE) ||
       !tte_layout_pair(layout+0x130,p.size) || !tte_layout_pair(layout+0x170,p.measured) ||
       !tte_layout_pair(layout+0x178,p.minimum) || !tte_layout_pair(layout+0x180,p.maximum) ||
       !tte_layout_pair(layout+0x300,p.padding) || !tte_layout_pair(layout+0x308,p.padding+2) ||
       !tte_layout_pair(parent+0x130,p.parent_size) ||
       !tte_layout_pair(parent+0x170,p.parent_measured) ||
       !tte_layout_pair(parent+0x178,p.parent_minimum) ||
       !tte_layout_pair(parent+0x180,p.parent_maximum) ||
       (p.box.flags&0x2000u) || (p.parent.flags&0x2000u))return FALSE;
    tte_stage(TTE_STAGE_GEOMETRY_BOX_CHILDREN);
    p.children_stamp=1469598103934665603ULL;
    for(unsigned i=0;i<p.box.count;++i) {
        uintptr_t child=0,supply=0;TteNode node={0};
        if(!read_exact(p.box.children+(uintptr_t)i*8u,&child,8) ||
           !tte_node_structure(child,layout,source->context,0,&node) || !(node.flags&8u) ||
           !read_exact(child+0xE8,&supply,8) ||
           !tte_refresh_storage_owned(source,prefab,&node,supply))return FALSE;
        tte_capture_hash(&p.children_stamp,&node,sizeof(node));
        tte_capture_hash(&p.children_stamp,&supply,8);
    }
    tte_stage(TTE_STAGE_GEOMETRY_BOX_SIZES);
    float padding[2]={p.padding[0]+p.padding[1],p.padding[2]+p.padding[3]};
    for(unsigned axis=0;axis<2u;++axis) {
        if(!tte_layout_finite(padding[axis]))return FALSE;
        float preferred=p.minimum[axis]<padding[axis]?padding[axis]:p.minimum[axis];
        float maximum=p.maximum[axis]<padding[axis]?padding[axis]:p.maximum[axis];
        float requested=p.mode==3u?preferred:p.parent_size[axis];
        if(p.size[axis]!=tte_layout_clamp(requested,preferred,maximum) ||
           p.measured[axis]!=p.size[axis])return FALSE;
        if(p.mode==3u &&
           (p.parent_minimum[axis]!=(preferred>0.0f?preferred:0.0f) ||
            p.parent_size[axis]!=tte_layout_clamp(preferred,p.parent_minimum[axis],p.parent_maximum[axis]) ||
            p.parent_measured[axis]!=p.parent_size[axis]))return FALSE;
    }
    *out=p;return TRUE;
}
static BOOL tte_box_layout_unchanged(const TteSource *source,uintptr_t prefab,uintptr_t layout) {
    TteBoxLayoutProof first={0},repeat={0};
    if(!tte_box_layout_once(source,prefab,layout,&first) ||
       !tte_box_layout_once(source,prefab,layout,&repeat))return FALSE;
    tte_stage(TTE_STAGE_GEOMETRY_BOX_REPEAT);
    return !memcmp(&first,&repeat,sizeof(first));
}
/* Events4/5/8 share the context filter's bounded ancestor Any lookup. Event4
 * is a no-op in the common container filter. Geometry permits only own leaf
 * TEXT and a no-op filter or the proved unchanged hidden Box route above. */
static BOOL tte_refresh_events_safe(const TteSource *source,uintptr_t prefab,
                                   uintptr_t widget,BOOL geometry) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(geometry) {
        uintptr_t vt=0,event=0,parent=0;TteNode node={0};
        unsigned char size_mode=0,axis[2]={0};
        tte_stage(TTE_STAGE_GEOMETRY_TEXT_FIELDS);
        if(!read_exact(widget,&vt,8) || vt!=base+TEXT_VTABLE_RVA ||
           !read_exact(vt+0xE8,&event,8) || event!=base+0x3239760u ||
           !read_exact(widget+0xF0,&parent,8) ||
           !tte_node_structure(widget,parent,source->context,0,&node) || node.count ||
           !tte_refresh_member_owned(source,prefab,widget) ||
           !read_exact(widget+0x152,&size_mode,1) || size_mode!=0x11u ||
           (node.flags&0x2000u) || !read_exact(widget+0x156,axis,2) ||
           ((!axis[0])!=(!axis[1])))return FALSE;
    }
    for(unsigned scope=0;scope<2u;++scope) {
        uintptr_t header=scope?widget+0x138u:source->context+0x290u;
        TteVector list={0},repeat={0};
        if(!read_exact(header,&list,sizeof(list)) || list.count>TTE_CALLBACK_LIMIT ||
           list.capacity<list.count || list.capacity>4096u ||
           (list.count && (!tte_pointer(list.array) || list.array>UINTPTR_MAX-(uintptr_t)list.count*0x18u)))return FALSE;
        for(unsigned i=0;i<list.count;++i) {
            uintptr_t record=list.array+(uintptr_t)i*0x18u,callback=0,vt=0,function=0,parent=0;
            unsigned char muted=0,flags=0;
            if(!read_exact(record+0x10,&muted,1))return FALSE;
            if(muted)continue;
            if(!read_exact(record,&callback,8) || !tte_pointer(callback) ||
               !read_exact(callback,&vt,8) || !read_exact(vt+8,&function,8))return FALSE;
            if(!scope) {
                if(vt!=base+0x656F140u || function!=base+0x31526C0u)return FALSE;
            } else if(!geometry && vt==base+0x6563ED0u && function==base+0x328D870u) {
                /* Size-percent helper: event4 skips both event1/event8
                 * callbacks and owner fields. This object is not a Widget. */
            } else {
                if(geometry)tte_stage(TTE_STAGE_GEOMETRY_FILTER);
                if(function!=base+0x3286BF0u || !tte_refresh_member_owned(source,prefab,callback))return FALSE;
                if(geometry) {
                    if(!read_exact(callback+0x2F9,&flags,1) ||
                       !read_exact(callback+0xF0,&parent,8))return FALSE;
                    /* Equality only suppresses event5; event8 then performs
                     * active parent sizing. It is not a geometry no-op. */
                    if(!(flags&1u) && (parent==widget ||
                       !tte_box_layout_unchanged(source,prefab,callback)))return FALSE;
                }
            }
        }
        if(!read_exact(header,&repeat,sizeof(repeat)) || memcmp(&list,&repeat,sizeof(list)))return FALSE;
    }
    uintptr_t vt=0,event=0;
    if(!read_exact(widget,&vt,8) || !read_exact(vt+0x68,&event,8) ||
       (event!=base+0x30DEE30u && event!=base+0x3286960u))return FALSE;
    /* Event4 reaches widget+10; event5 has no virtual body. For event8 the
     * exact TEXT E8 guard above excludes renderer recursion. */
    return geometry || tte_listener_list_safe(source,prefab,widget,0x10u,0,TRUE);
}
static BOOL tte_progress_unchanged(uintptr_t widget) {
    float value=0,current=0,minimum=0,maximum=0;unsigned char full=0;
    if(!read_exact(widget+0x330,&value,4) || !read_exact(widget+0x334,&current,4) ||
       !read_exact(widget+0x338,&minimum,4) || !read_exact(widget+0x33C,&maximum,4) ||
       !read_exact(widget+0x371,&full,1))return FALSE;
    float next=full?maximum:(minimum<=value?(maximum<value?maximum:value):minimum);
    return current==next;
}
static BOOL tte_refresh_native_preflight(const TteSource *source,uintptr_t prefab,uintptr_t widget,unsigned depth) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,dispatch=0,apply=0,flush=0;
    TtePropertyLists lists={0};BOOL text=FALSE,datacontext=FALSE,geometry_unproved=FALSE;
    tte_stage(TTE_STAGE_REFRESH_CALLBACK);
    if(!tte_property_lists(widget,&lists) || !read_exact(widget,&vt,8) ||
       !read_exact(vt+0x70,&dispatch,8) || dispatch!=base+0x30E1E90u ||
       !read_exact(vt+0x78,&apply,8) || !read_exact(vt+0xC8,&flush,8) ||
       (flush!=base+0xAE3000u && flush!=base+0x322A970u))return FALSE;
    const uint32_t apply_rva[]={0xE0DA10u,0xE10DF0u,0xE10470u,0xE09DE0u,0xE0C490u,0xE0AFC0u,
        0xDB3650u,0x322A2F0u,0x328EC50u,0x328DF00u,0x32832B0u,0x30E1EB0u,0x3237E40u};
    BOOL known=FALSE;for(unsigned i=0;i<sizeof(apply_rva)/sizeof(apply_rva[0]);++i)
        if(apply==base+apply_rva[i])known=TRUE;
    if(!known)return FALSE;
    for(unsigned list=0;list<4u;++list)for(unsigned i=0;i<lists.list[list].count;++i) {
        uintptr_t entry=lists.list[list].array+(uintptr_t)i*0x1D8u;uint32_t property=0;
        TtePropertyTarget target={0};
        if(!read_exact(entry+0x20,&property,4) || !tte_property_target(widget,entry,&target))return FALSE;
        if(target.scope==TTE_PROPERTY_TEXTURE) {if(property!=0x306u)return FALSE;continue;}
        if(target.scope==TTE_PROPERTY_MODIFIER) {
            uintptr_t owner=0;
            if((property!=0x306u && property!=0x3E8u) || !read_exact(target.inner+0x18,&owner,8) || owner!=widget)return FALSE;
            continue;
        }
        if(property!=0x8Fu && property!=0x917u && property!=0x2E0u && property!=0x3E7u)
            geometry_unproved=TRUE;
        /* The generic3EA branch invokes an evaluated object's VT+8. Its
         * callback is not covered by the widget/event/listener witnesses. */
        if(property==0x3EAu) {tte_stage(TTE_STAGE_GEOMETRY_TEXT_PROPERTIES);return FALSE;}
        /* Common declarative content/layout properties. High game-specific
         * properties may install actions and are not part of this read route. */
        switch(property) {
        case 0x8F:case 0x917:text=TRUE;break;
        case 0x381:datacontext=TRUE;break;
        case 0x2D2:case 0x2E0:case 0x305:case 0x306:case 0x3E7:case 0x3E8:case 0x3FB:break;
        default:return FALSE;
        }
    }
    tte_stage(TTE_STAGE_REFRESH_ROOT_VISIBLE);
    if(!depth && !tte_root_visibility_safe(widget))return FALSE;
    if(text || vt==base+TEXT_VTABLE_RVA) {
        uintptr_t validator=0,supply=lists.supply;unsigned char flags=0,captured_layout_enabled=2;
        tte_stage(TTE_STAGE_REFRESH_TEXT);
        if(vt!=base+TEXT_VTABLE_RVA)return FALSE;
        tte_stage(TTE_STAGE_TEXT_RENDERER);
        if(!tte_text_renderer_owned(widget))return FALSE;
        tte_stage(TTE_STAGE_TEXT_VALIDATOR);
        if(!read_exact(widget+0x408,&validator,8) || validator ||
           !read_exact(widget+0x410,&flags,1) || (flags&0x20u))return FALSE;
        /* A list is one native boundary: an earlier property must not change
         * the no-change geometry proof before a later text setter. The exact
         * TEXT wrapper delegates these four direct properties to the reviewed
         * text/font paths; other direct properties (notably3EA's virtualcall)
         * remain unsupported here. Scoped texture/modifier targets stay separate.
         * Hidden-parent captured visibility preserves effectiveHidden8 before
         * either member-listener or the final VT250 geometry refresh. */
        if(flags&0x10u) {
            tte_stage(TTE_STAGE_GEOMETRY_TEXT_PROPERTIES);
            if(geometry_unproved || apply!=base+0xE0DA10u)return FALSE;
        }
        tte_stage(TTE_STAGE_TEXT_REENTRANT);
        if(!supply || !read_exact(supply+0x101,&captured_layout_enabled,1) || captured_layout_enabled>1u)return FALSE;
        tte_stage(TTE_STAGE_TEXT_LISTENERS);
        if(!tte_listener_list_safe(source,prefab,widget,0x2D0u,TTE_LISTENER_TEXT,FALSE))return FALSE;
        tte_stage(TTE_STAGE_TEXT_CURSOR);
        if(!tte_listener_list_safe(source,prefab,widget,0x2F0u,0,TRUE))return FALSE;
        tte_stage(TTE_STAGE_TEXT_GEOMETRY);
        if((flags&0x10u) && !tte_refresh_events_safe(source,prefab,widget,TRUE))return FALSE;
    }
    if(flush==base+0x322A970u) {
        tte_stage(TTE_STAGE_REFRESH_PROGRESS);
        if(!tte_listener_list_safe(source,prefab,widget,0x2D0u,TTE_LISTENER_PROGRESS,FALSE) ||
           !tte_progress_unchanged(widget))return FALSE;
    }
    if(datacontext) {
        tte_stage(TTE_STAGE_REFRESH_MODEL_EVENT);
        if(!tte_refresh_events_safe(source,prefab,widget,FALSE))return FALSE;
    }
    return TRUE;
}
typedef uintptr_t (*TteNativeEmptyAny)(void);
typedef void (*TteNativeAnyClear)(uintptr_t type,uintptr_t value);
typedef uint64_t (*TteNativeListDispatch)(uintptr_t,uintptr_t,const TteVector *,void *,void *,void *);
typedef unsigned char (*TteNativeFlush)(uintptr_t);
static void tte_refresh_native_init(void *buffer,unsigned kind) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(kind==TTE_SCRATCH_ANY) *(uintptr_t *)buffer=((TteNativeEmptyAny)(base+0x749A50u))();
    else ((TteNativeVectorInit)(base+(kind==TTE_SCRATCH_DEP?0x3166140u:0x3166070u)))(buffer);
}
static void tte_refresh_native_clear(void *buffer,unsigned kind) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(kind==TTE_SCRATCH_ANY) {
        uintptr_t *any=buffer,tag=any[0],type=tag&~(uintptr_t)1;
        uintptr_t empty=((TteNativeEmptyAny)(base+0x749A50u))();
        if(type!=empty) {
            uintptr_t vtable=*(uintptr_t *)type,value=(tag&1u)?any[1]:(uintptr_t)&any[1];
            ((TteNativeAnyClear)(*(uintptr_t *)(vtable+0x18u)))(type,value);
            any[0]=empty|(tag&1u);
        }
        if((tag&1u) && any[1])((TteNativeStringFree)(base+TTE_RVA_STRING_FREE))(any[1]);
        SecureZeroMemory(buffer,0x30u);
    } else {
        TteVector *vector=buffer;
        if(vector->array) {
            uintptr_t vtable=*(uintptr_t *)vector->allocator;
            vector->count=0;
            ((TteNativeFreeVector)(*(uintptr_t *)(vtable+0x10u)))(vector->allocator,vector->array);
            vector->array=0;vector->capacity=0;
        }
    }
}
static uint64_t tte_refresh_native_dispatch(uintptr_t supply,uintptr_t widget,const TteVector *list,
                                            void *dep,void *ctx,void *any) {
    return ((TteNativeListDispatch)((uintptr_t)GetModuleHandleW(NULL)+0x31409E0u))
        (supply,widget,list,dep,ctx,any);
}
static unsigned char tte_refresh_native_flush(uintptr_t widget) {
    uintptr_t vtable=*(uintptr_t *)widget;
    return ((TteNativeFlush)(*(uintptr_t *)(vtable+0xC8u)))(widget);
}
static const TteRefreshApi tte_refresh_native_api={tte_refresh_native_init,tte_refresh_native_clear,
    tte_refresh_native_dispatch,tte_refresh_native_flush,tte_refresh_native_preflight};
/* Lower-list dispatch changes property values but must not invalidate its own
 * entry storage. Match the native full updater's processing100 scope, keeping
 * all scratch on one heap address until matched cleanup has returned. */
static TteResult tte_refresh_widget(const TteOps *ops,const TteSource *source,
                                    uintptr_t prefab,uintptr_t at,uintptr_t parent,unsigned depth,
                                    const TteRefreshApi *api,BOOL *modified) {
    TteResult result=TTE_UNCONFIRMED;TteNode node={0};TtePropertyLists properties={0};
    TteRefreshScratch *scratch=NULL;BOOL processing=FALSE,restored=FALSE;
    LONG64 timed_ticks=0;BOOL timed=FALSE;
    tte_stage(TTE_STAGE_REFRESH_ENTER);
    if(!modified || !api || !api->init || !api->clear || !api->dispatch || !api->flush ||
       !api->preflight || InterlockedCompareExchange(&tte_refresh_poisoned,0,0))return TTE_UNCONFIRMED;
    if(!tte_native_ready(ops,source) || !tte_cache_owned(source,prefab) ||
       !tte_node_structure(at,parent,source->context,depth,&node))return TTE_STALE;
    tte_stage(TTE_STAGE_REFRESH_HEADERS);
    if(!tte_property_lists(at,&properties) || !api->preflight(source,prefab,at,depth))return TTE_UNCONFIRMED;
    if(!properties.supply)return TTE_OK;
    tte_stage(TTE_STAGE_REFRESH_PENDING);
    if(!tte_refresh_idle(at,properties.supply,0))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_REFRESH_HIDDEN);
    if(!tte_refresh_hidden_owned(source,prefab,&node,properties.supply))return TTE_STALE;
    scratch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*scratch));
    if(!scratch)return TTE_LIMIT;
    scratch->next=tte_refresh_retained;tte_refresh_retained=scratch;
    __try {
        tte_stage(TTE_STAGE_REFRESH_INIT);
        api->init(scratch->dep,TTE_SCRATCH_DEP);scratch->initialized|=1u<<TTE_SCRATCH_DEP;
        api->init(scratch->ctx,TTE_SCRATCH_CTX);scratch->initialized|=1u<<TTE_SCRATCH_CTX;
        api->init(scratch->any,TTE_SCRATCH_ANY);scratch->initialized|=1u<<TTE_SCRATCH_ANY;
        if(!tte_native_ready(ops,source) ||
           !tte_refresh_hidden_owned(source,prefab,&node,properties.supply))result=TTE_STALE;
        else if(!tte_refresh_idle(at,properties.supply,0) || !api->preflight(source,prefab,at,depth))result=TTE_UNCONFIRMED;
        else {
            *(volatile unsigned char *)(properties.supply+0x100u)=1;processing=TRUE;
            result=TTE_OK;
            for(unsigned list=0;list<4u && result==TTE_OK;++list) {
                TtePropertyLists current={0};
                if(!tte_native_ready(ops,source) ||
                   !tte_refresh_hidden_owned(source,prefab,&node,properties.supply)) {result=TTE_STALE;break;}
                if(!tte_refresh_idle(at,properties.supply,1) || !tte_property_lists(at,&current) ||
                   memcmp(&current,&properties,sizeof(current)) ||
                   !api->preflight(source,prefab,at,depth)) {
                    result=TTE_UNCONFIRMED;break;
                }
                if(!tte_native_ready(ops,source) ||
                   !tte_refresh_hidden_owned(source,prefab,&node,properties.supply)) {
                    result=TTE_STALE;break;
                }
                LARGE_INTEGER begin={0},end={0};BOOL started=QueryPerformanceCounter(&begin);
                tte_stage(TTE_STAGE_REFRESH_LIST0+(LONG)list);
                *modified=TRUE;
                api->dispatch(properties.supply,at,(const TteVector *)(properties.supply+list*0x18u),
                              scratch->dep,scratch->ctx,scratch->any);
                BOOL finished=QueryPerformanceCounter(&end);
                if(started && finished && end.QuadPart>=begin.QuadPart)timed_ticks+=end.QuadPart-begin.QuadPart;
                timed=TRUE;
                if(!tte_native_ready(ops,source) ||
                   !tte_refresh_hidden_owned(source,prefab,&node,properties.supply))result=TTE_STALE;
            }
            if(result==TTE_OK) {
                TtePropertyLists current={0};tte_stage(TTE_STAGE_REFRESH_HEADERS);
                if(!tte_refresh_idle(at,properties.supply,1) || !tte_property_lists(at,&current) ||
                   memcmp(&current,&properties,sizeof(current)) ||
                   !api->preflight(source,prefab,at,depth))result=TTE_UNCONFIRMED;
            }
            if(result==TTE_OK) {
                if(!tte_native_ready(ops,source) ||
                   !tte_refresh_hidden_owned(source,prefab,&node,properties.supply))result=TTE_STALE;
                else {
                    tte_stage(TTE_STAGE_REFRESH_FLUSH);
                    LARGE_INTEGER begin={0},end={0};BOOL started=QueryPerformanceCounter(&begin);
                    *modified=TRUE;api->flush(at);
                    BOOL finished=QueryPerformanceCounter(&end);
                    if(started && finished && end.QuadPart>=begin.QuadPart)timed_ticks+=end.QuadPart-begin.QuadPart;
                    timed=TRUE;
                    if(!tte_native_ready(ops,source) ||
                       !tte_refresh_hidden_owned(source,prefab,&node,properties.supply))result=TTE_STALE;
                }
            }
        }
    } __finally {
        BOOL storage_owned=tte_refresh_storage_owned(source,prefab,&node,properties.supply);
        if(processing && storage_owned) {
            unsigned char flag=0;
            if(read_exact(properties.supply+0x100u,&flag,1) && flag==1u) {
                *(volatile unsigned char *)(properties.supply+0x100u)=0;restored=TRUE;
            }
        } else if(!processing && storage_owned)restored=TRUE;
        if(AbnormalTermination() || !restored)InterlockedExchange(&tte_refresh_poisoned,1);
        else {
            /* Keep the resident link until all destructors have returned. A
             * destructor fault must leave its self-relative storage resident. */
            LONG prior_stage=InterlockedCompareExchange(&tte_native_stage,0,0);
            tte_stage(TTE_STAGE_REFRESH_CLEANUP);
            InterlockedExchange(&tte_refresh_poisoned,1);
            if(scratch->initialized&(1u<<TTE_SCRATCH_ANY))api->clear(scratch->any,TTE_SCRATCH_ANY);
            if(scratch->initialized&(1u<<TTE_SCRATCH_CTX))api->clear(scratch->ctx,TTE_SCRATCH_CTX);
            if(scratch->initialized&(1u<<TTE_SCRATCH_DEP))api->clear(scratch->dep,TTE_SCRATCH_DEP);
            tte_refresh_retained=scratch->next;
            SecureZeroMemory(scratch,sizeof(*scratch));HeapFree(GetProcessHeap(),0,scratch);scratch=NULL;
            InterlockedExchange(&tte_refresh_poisoned,0);
            tte_stage(prior_stage);
        }
    }
    if(timed)tte_expression_profile_record(timed_ticks);
    if(scratch || !restored)return TTE_UNCONFIRMED;
    if(result==TTE_OK) {
        TtePropertyLists current={0};tte_stage(TTE_STAGE_REFRESH_HEADERS);
        if(!tte_native_ready(ops,source) || !tte_refresh_hidden_owned(source,prefab,&node,properties.supply))
            result=TTE_STALE;
        else if(!tte_refresh_idle(at,properties.supply,0) || !tte_property_lists(at,&current) ||
                memcmp(&current,&properties,sizeof(current)) || !api->preflight(source,prefab,at,depth))
            result=TTE_UNCONFIRMED;
    }
    if(result==TTE_OK)tte_stage(TTE_STAGE_REFRESH_DONE);
    return result;
}
static TteResult tte_expression_tree(const TteOps *ops,const TteSource *source,
                                    uintptr_t prefab,uintptr_t at,uintptr_t parent,
                                    unsigned depth,TteDocument *visited,BOOL *modified) {
    TteNode node={0};
    tte_stage(TTE_STAGE_EXPRESSION_BEFORE);
    if(visited->node_count==TTE_NODE_LIMIT || depth>TTE_DEPTH_LIMIT)return TTE_LIMIT;
    for(unsigned i=0;i<visited->node_count;++i)if(visited->node[i].widget==at)return TTE_STALE;
    if(!tte_native_ready(ops,source) || !tte_cache_owned(source,prefab) ||
       !tte_node_structure(at,parent,source->context,depth,&node))return TTE_STALE;
    /* Native values may be absent before first use. Evaluate all four actual
     * property lists under the same native batch scope, with exact side-effect
     * routes checked before every dispatch and flush. */
    TteResult refresh_result=tte_refresh_widget(ops,source,prefab,at,parent,depth,&tte_refresh_native_api,modified);
    if(refresh_result!=TTE_OK)return refresh_result;
    tte_stage(TTE_STAGE_EXPRESSION_AFTER);
    if(!tte_native_ready(ops,source) || !tte_cache_owned(source,prefab))return TTE_STALE;
    TteResult sampled=tte_evaluated_node_result(at,parent,source->context,depth,&node);
    if(sampled!=TTE_OK)return sampled;
    if(!tte_node_section_sample(source,&node))return TTE_UNCONFIRMED;
    if(node.vtable==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA)tte_stage(TTE_STAGE_TEXT_CAPTURED);
    if(!tte_node_captured_sample(source,prefab,&node))return TTE_UNCONFIRMED;
    visited->node[visited->node_count++]=node;
    for(unsigned i=0;i<node.count;++i) {
        uintptr_t child=0,again=0;if(!read_exact(node.children+(uintptr_t)i*8u,&child,8))return TTE_UNREADABLE;
        TteResult result=tte_expression_tree(ops,source,prefab,child,at,depth+1u,visited,modified);
        if(result!=TTE_OK)return result;
        if(!read_exact(node.children+(uintptr_t)i*8u,&again,8) || child!=again)return TTE_STALE;
    }
    return TTE_OK;
}
static TteResult tte_prepare_read(const TteOps *ops,const TteSource *source,
                                 uintptr_t prefab,TteDocument *out) {
    TteSource evaluated=*source;TteResult result=TTE_UNCONFIRMED;uintptr_t parent=0;
    TteDocument *visited=NULL,*prior=NULL;uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    BOOL needs_cleanup=FALSE;
    tte_stage(TTE_STAGE_PREPARE_BOUND);
    if(!tte_native_ready(ops,source) || !ops->prefab_bound ||
       !ops->prefab_bound(ops->opaque,source,prefab) || !tte_cache_owned(source,prefab))return TTE_UNCONFIRMED;
    visited=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*visited));
    if(!visited)return TTE_LIMIT;
    if(source->game_info) {
        prior=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*prior));
        if(!prior) {HeapFree(GetProcessHeap(),0,visited);return TTE_LIMIT;}
    }
    if(read_exact(prefab+0xF0,&parent,8)) {
        result=tte_expression_tree(ops,source,prefab,prefab,parent,0,visited,&needs_cleanup);
        if(result==TTE_OK && source->game_info) {
            /* Native GetSectionIndex registers metadata on owned subtree
             * nodes. Stabilize conditions after registration, with a bounded
             * third pass proving the second pass's complete tree unchanged. */
            tte_stage(TTE_STAGE_GAME_CONDITIONS);
            SecureZeroMemory(visited,sizeof(*visited));
            result=tte_expression_tree(ops,source,prefab,prefab,parent,0,visited,&needs_cleanup);
            if(result==TTE_OK) {
                memcpy(prior,visited,sizeof(*prior));SecureZeroMemory(visited,sizeof(*visited));
                result=tte_expression_tree(ops,source,prefab,prefab,parent,0,visited,&needs_cleanup);
                if(result==TTE_OK && (prior->node_count!=visited->node_count ||
                   memcmp(prior->node,visited->node,(SIZE_T)visited->node_count*sizeof(TteNode))))result=TTE_STALE;
            }
        }
        if(result==TTE_OK) {
            evaluated.conditions_evaluated=TRUE;evaluated.evaluated_prefab=prefab;
            /* Hide before copying. Conditional visibility comes from evaluated
             * BOOL Any values, so the forced native root hide is not misread. */
            tte_stage(TTE_STAGE_PREPARE_HIDE);
            if(tte_native_ready(ops,source) && tte_cache_owned(&evaluated,prefab)) {
                ((TteNativeVisibility)(base+TTE_RVA_VISIBILITY))(prefab,0,0);
                needs_cleanup=FALSE;
                result=tte_read_prefab(ops,&evaluated,prefab,out);
            } else result=TTE_STALE;
        }
    }
    /* Compensating cleanup only after an expression call. Like destruction of
     * our STooltipData, this must restore our temporary GUI state even after
     * focus/deadline cancellation. Fresh structural cache ownership and native
     * candidate exclusion remain mandatory; never Hide a stale/reused address.
     * A completed Hide before the snapshot clears this cleanup obligation. */
    if(needs_cleanup && tte_cache_owned(source,prefab))
        ((TteNativeVisibility)(base+TTE_RVA_VISIBILITY))(prefab,0,0);
    if(result==TTE_OK) {
        tte_stage(TTE_STAGE_PREPARE_FINAL);
        if(!tte_native_ready(ops,source) || !tte_cache_owned(source,prefab))result=TTE_STALE;
    }
    if(result!=TTE_OK && out)SecureZeroMemory(out,sizeof(*out));
    if(prior) {SecureZeroMemory(prior,sizeof(*prior));HeapFree(GetProcessHeap(),0,prior);}
    SecureZeroMemory(visited,sizeof(*visited));HeapFree(GetProcessHeap(),0,visited);return result;
}
static TteResult tte_root_game_bind_hwnd(const TteOps *,const TteSource *,uintptr_t,
                                        const TteExtraBinding *,uint32_t,uint32_t,
                                        const TteDelayProof *,const TteRootFactoryApi *,TteSource *);
static TteResult tte_root_game_prepare(const TteOps *,const TteSource *,uintptr_t,
                                      const TteExtraBinding *,TteSource *);
static BOOL tte_root_game_release(const TteOps *,const TteSource *,uintptr_t,
                                   const TteExtraBinding *,TteResult,const TteDocument *);
static TteResult tte_root_hwnd(const TteOps *ops,const TteSource *source,TteDocument *out) {
    TteMetadata metadata={0};TteData data={0};TteEvent event={0};TteResult result=TTE_UNCONFIRMED;
    TteExtraBinding extra={0};TteRootKind kind=TTE_ROOT_UNCONFIRMED;
    TteSource root_owned={0};uintptr_t root_prefab=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(out)SecureZeroMemory(out,sizeof(*out));
    tte_stage(TTE_STAGE_ROOT_READY);
    if(!out || !source || !ops || !ops->native_verified || !ops->native_verified(ops->opaque))return TTE_UNCONFIRMED;
    if(!tte_native_ready(ops,source))return TTE_STALE;
    if(source->actual_text)return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_METADATA);
    result=tte_metadata_result(ops,source,&metadata);if(result!=TTE_OK)return result;
    tte_stage(TTE_STAGE_ROOT_EXTRA);
    if(!tte_extra_binding_sample(source->source,&extra))
        return ops->source_current(ops->opaque,source)?TTE_UNCONFIRMED:TTE_STALE;
    result=TTE_UNCONFIRMED;tte_stage(TTE_STAGE_ROOT_PREFLIGHT);
    if(!tte_native_tooltips_idle(source->context))return TTE_UNCONFIRMED;
    if(!tte_native_ready(ops,source) || !tte_extra_binding_current(source->source,&extra))return TTE_STALE;
    ((TteNativeInit)(base+TTE_RVA_DATA_INIT))(&data);
    event.type=0x1D;event.control[2]=1;event.data=(uintptr_t)&data;
    if(!tte_native_ready(ops,source) || !tte_extra_binding_current(source->source,&extra)) {
        result=TTE_STALE;goto destroy;
    }
    /* Base own-property route excludes TEXT's coordinate-driven inline path.
     * A subclass-specific root with no own property remains unconfirmed. */
    tte_stage(TTE_STAGE_ROOT_BASE);
    ((TteNativeBaseRequest)(base+TTE_RVA_BASE_REQUEST))(source->source,&event);
    tte_stage(TTE_STAGE_ROOT_AFTER_BASE);
    if(!tte_native_ready(ops,source))result=TTE_STALE;
    else if(!tte_extra_binding_current(source->source,&extra)) {
        tte_stage(TTE_STAGE_ROOT_EXTRA_AFTER);result=TTE_STALE;
    }
    else if((kind=tte_root_event_kind(&data,&extra,&event))==TTE_ROOT_CUSTOM) {
        tte_stage(TTE_STAGE_ROOT_CUSTOM);
        /* Combined plain/custom data normally gets assigned to TooltipText by
         * candidate update3138610. This actor inserts no candidate; without
         * that binding its prefab alone would be an incomplete document. */
        root_prefab=data.widget;
        result=tte_root_game_prepare(ops,source,root_prefab,&extra,&root_owned);
        if(result==TTE_OK)result=tte_prepare_read(ops,&root_owned,root_prefab,out);
        if(result==TTE_OK && (!out->extra_proved || memcmp(&extra,&out->extra,sizeof(extra))))result=TTE_STALE;
    }
    else if(kind==TTE_ROOT_PLAIN && ops->text_ref_read) {
        tte_stage(TTE_STAGE_ROOT_PLAIN);
        TteMetadata current={0};
        if(tte_metadata(ops,source,&current) && current.text_ref==data.text &&
           tte_plain_extra_empty(data.text) &&
           ops->text_ref_read(ops->opaque,data.text,out->raw,TTE_RAW_LIMIT) &&
           tte_native_ready(ops,source) && tte_extra_binding_current(source->source,&extra)) {
            out->source=*source;out->text_ref=data.text;out->length=(unsigned)wcslen(out->raw);
            out->extra=extra;out->extra_proved=TRUE;
            out->loaded=out->length!=0;result=out->loaded?TTE_OK:TTE_UNREADABLE;
            /* A plain root source supplies a real TEXT only when its VT is TEXT.
             * Other sources still read correctly but their links need a model
             * carrying actual TEXT from a rendered prefab. */
            if(metadata.source_vtable==base+TEXT_VTABLE_RVA) {
                out->segment[0]=(TteSegment){source->source,0,out->length};out->segment_count=1;
            }
        } else result=TTE_UNREADABLE;
    } else if(kind==TTE_ROOT_ABSENT) {
        TteMetadata current={0};
        uintptr_t builder=0;
        BOOL own_base=metadata.source_vtable==base+TEXT_VTABLE_RVA ||
                      (read_exact(metadata.source_vtable+0x190,&builder,8) && builder==base+TTE_RVA_BASE_REQUEST);
        if(own_base && tte_metadata(ops,source,&current) && !current.creation_record && !current.text_ref &&
           tte_extra_binding_current(source->source,&extra))result=TTE_NO_TOOLTIP;
    }
destroy:
    ((TteNativeDestroy)(base+TTE_RVA_DATA_DESTROY))(&data);
    if(root_owned.game_info && !tte_root_game_release(ops,&root_owned,root_prefab,&extra,result,out) && result==TTE_OK)
        result=TTE_STALE;
    if(result==TTE_OK || result==TTE_NO_TOOLTIP)tte_stage(TTE_STAGE_ROOT_DONE);
    if(result!=TTE_OK)SecureZeroMemory(out,sizeof(*out));return result;
}
typedef struct TteHeaderGroup {unsigned first,count;uintptr_t descriptor,vtable,generate;} TteHeaderGroup;
typedef struct TteHeader {
    TteView token[TTE_TYPED_LIMIT];TteHeaderGroup group[TTE_GROUP_LIMIT];
    unsigned token_count,group_count;
} TteHeader;
static BOOL tte_view_is(const TteView *view,const char *literal) {
    SIZE_T n=strlen(literal);return n==view->length && !memcmp(view->bytes,literal,n);
}
/* Preserve native compound groups and every comma token. Native omits the
 * final empty token, but retains empty tokens between two delimiters. */
static TteResult tte_header_parse(const char *raw,TteHeader *out) {
    unsigned length=0,start=0;
    if(!out || !raw)return TTE_UNREADABLE;ZeroMemory(out,sizeof(*out));
    while(length<=TTE_HEADER_LIMIT && raw[length])++length;
    if(!length || length>TTE_HEADER_LIMIT)return TTE_LIMIT;
    for(unsigned end=0;end<=length;++end)if(end==length || raw[end]=='|') {
        if(end==start || out->group_count==TTE_GROUP_LIMIT)return TTE_UNCONFIRMED;
        TteHeaderGroup *group=&out->group[out->group_count++];group->first=out->token_count;
        unsigned token_start=start;
        for(unsigned at=start;at<=end;++at)if(at==end || raw[at]==',') {
            if(at==end && token_start==end)break;
            if(out->token_count==TTE_TYPED_LIMIT)return TTE_LIMIT;
            TteView *view=&out->token[out->token_count++];
            view->bytes=raw+token_start;view->length=at-token_start;view->bounded=1;
            ++group->count;token_start=at+1u;
        }
        if(group->count<2u || !out->token[group->first].length)return TTE_UNCONFIRMED;
        if(tte_view_is(&out->token[group->first],"DATA"))return TTE_UNCONFIRMED;
        start=end+1u;
    }
    return TTE_OK;
}
static BOOL tte_cstring_utf8(uintptr_t at,char *out,unsigned capacity) {
    unsigned char first[16],again[16];uintptr_t bytes=at;int32_t length=0;
    if(!out || capacity<2 || !read_exact(at,first,16))return FALSE;
    if((signed char)first[15]<0) {memcpy(&bytes,first,8);memcpy(&length,first+8,4);}
    else length=first[15];
    if(length<0 || (unsigned)length>=capacity || (length && !tte_pointer(bytes)) ||
       (length && !read_exact(bytes,out,(SIZE_T)length)) ||
       !read_exact(at,again,16) || memcmp(first,again,16))return FALSE;
    out[length]=0;return !memchr(out,0,(SIZE_T)length);
}
static BOOL tte_native_code(uintptr_t address) {
    MEMORY_BASIC_INFORMATION info={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    return VirtualQuery((const void *)address,&info,sizeof(info))==sizeof(info) &&
           info.State==MEM_COMMIT && info.Type==MEM_IMAGE &&
           (uintptr_t)info.AllocationBase==base && !(info.Protect&(PAGE_GUARD|PAGE_NOACCESS)) &&
           (info.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
static BOOL tte_type_descriptor(uintptr_t manager,const TteView *type,TteHeaderGroup *group) {
    uintptr_t array=0,again=0;uint32_t capacity=0,count=0,repeat_count=0;unsigned matches=0;
    char name[1024];
    if(!read_exact(manager+0x10,&array,8) || !read_exact(manager+0x18,&capacity,4) ||
       !read_exact(manager+0x1C,&count,4) || count>1024u || capacity<count || capacity>4096u ||
       (count && (!tte_pointer(array) || array>UINTPTR_MAX-(uintptr_t)count*8u)))return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t descriptor=0,vt=0,generate=0;
        if(!read_exact(array+(uintptr_t)i*8u,&descriptor,8) || !tte_pointer(descriptor) ||
           !tte_cstring_utf8(descriptor+0x28,name,sizeof(name)))return FALSE;
        if(strlen(name)!=type->length || memcmp(name,type->bytes,type->length))continue;
        if(++matches!=1u || !read_exact(descriptor,&vt,8) || !tte_pointer(vt) ||
           !read_exact(vt+8,&generate,8) || !tte_native_code(generate))return FALSE;
        group->descriptor=descriptor;group->vtable=vt;group->generate=generate;
    }
    SecureZeroMemory(name,sizeof(name));
    return matches==1u && read_exact(manager+0x10,&again,8) && again==array &&
           read_exact(manager+0x1C,&repeat_count,4) && repeat_count==count;
}
static BOOL tte_view_copy(const TteView *view,char *out,unsigned capacity) {
    if(view->length>=capacity)return FALSE;
    memcpy(out,view->bytes,view->length);out[view->length]=0;return TRUE;
}
/* This common resolver uses the same dynamic descriptors as 1F4BB10 but never
 * enters its display/position/TooltipInfo branch. Nonempty TooltipText body
 * needs a separately confirmed localization binding and is refused whole. */
static TteResult tte_header_resolve(uintptr_t manager,TteHeader *header,char *file,char *prefab) {
    char value[1024];BOOL secondary=FALSE;
    strcpy(file,"gui/tooltip.gui");strcpy(prefab,"DefaultTooltipWidget");
    for(unsigned i=0;i<header->group_count;++i) {
        TteHeaderGroup *group=&header->group[i];TteView *token=&header->token[group->first];
        if(!tte_type_descriptor(manager,token,group))return TTE_UNCONFIRMED;
        if(!tte_cstring_utf8(group->descriptor+8,value,sizeof(value)))return TTE_UNREADABLE;
        if(*value) {strcpy(prefab,value);strcpy(file,"gui/cooltip.gui");}
        if(!tte_cstring_utf8(group->descriptor+0x18,value,sizeof(value)))return TTE_UNREADABLE;
        if(*value)secondary=TRUE;
        if(group->count>2u && token[2].length)secondary=TRUE;
        if(group->count>3u && token[3].length) {
            if(tte_view_is(&token[3],"-")) {strcpy(prefab,"DefaultTooltipWidget");strcpy(file,"gui/tooltip.gui");}
            else if(!tte_view_copy(&token[3],prefab,1024))return TTE_LIMIT;
            else strcpy(file,"gui/cooltip.gui");
        }
    }
    SecureZeroMemory(value,sizeof(value));return secondary?TTE_UNCONFIRMED:TTE_OK;
}
static BOOL tte_private_cache_idle(uintptr_t vector,uintptr_t context) {
    uintptr_t array=0;uint32_t capacity=0,count=0;
    if(!tte_native_tooltips_idle(context) || !tte_pointer(vector) ||
       !read_exact(vector,&array,8) || !read_exact(vector+8,&capacity,4) ||
       !read_exact(vector+0xC,&count,4) || count>TTE_CACHE_LIMIT || capacity!=TTE_CACHE_LIMIT ||
       (count && (!tte_pointer(array) || array>UINTPTR_MAX-(uintptr_t)count*16u)))return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t wrapper=0,vt=0,widget=0,ctx=0;uint32_t flags=0;
        if(!read_exact(array+(uintptr_t)i*16u+8,&wrapper,8) || !tte_pointer(wrapper) ||
           !read_exact(wrapper,&vt,8) || vt!=(uintptr_t)GetModuleHandleW(NULL)+TTE_VT_TYPED_WRAPPER ||
           !read_exact(wrapper+0x28,&widget,8) || !tte_pointer(widget) ||
           !read_exact(widget+0xE0,&ctx,8) || ctx!=context ||
           !read_exact(widget+0xD8,&flags,4) || !(flags&0x10u) ||
           !tte_candidate_excluded(context,widget))return FALSE;
    }
    return TRUE;
}
static BOOL tte_private_cache_next(const TteSource *parent,TteSource *nested) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!parent || !nested || parent->cache_depth>=TTE_LAYER_LIMIT-1u)return FALSE;
    unsigned depth=parent->cache_depth+1u;TteCachePool *pool=&tte_cache_pool[depth];
    if(!pool->context) {
        pool->context=nested->context;pool->manager=nested->manager;
        pool->vector.array=(uintptr_t)pool->row;pool->vector.capacity=TTE_CACHE_LIMIT;
        pool->vector.allocator=base+TTE_RVA_ALLOCATOR;
    }
    if(pool->quarantined || pool->context!=nested->context || pool->manager!=nested->manager ||
       pool->vector.array!=(uintptr_t)pool->row || pool->vector.capacity!=TTE_CACHE_LIMIT ||
       pool->vector.count>=TTE_CACHE_LIMIT ||
       pool->vector.allocator!=base+TTE_RVA_ALLOCATOR ||
       InterlockedCompareExchange64(&pool->serial,0,0)==INT64_MAX ||
       !tte_private_cache_idle((uintptr_t)&pool->vector,nested->context))return FALSE;
    nested->cache_depth=depth;nested->owned_cache=(uintptr_t)&pool->vector;
    nested->cache_serial=(uint64_t)InterlockedIncrement64(&pool->serial);return TRUE;
}
static TteResult tte_body_find(uintptr_t widget,uintptr_t parent,uintptr_t context,
                               unsigned depth,TteDocument *visited,uintptr_t *body) {
    TteNode n={0};char name[128];
    if(visited->node_count==TTE_NODE_LIMIT)return TTE_LIMIT;
    for(unsigned i=0;i<visited->node_count;++i)if(visited->node[i].widget==widget)return TTE_STALE;
    if(!tte_node_structure(widget,parent,context,depth,&n) ||
       !tte_cstring_utf8(widget+0x198,name,sizeof(name)))return TTE_UNCONFIRMED;
    visited->node[visited->node_count++]=n;
    if(!strcmp(name,"TooltipText")) {
        if(*body || n.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA)return TTE_UNCONFIRMED;
        *body=widget;
    }
    for(unsigned i=0;i<n.count;++i) {
        uintptr_t child=0,again=0;
        if(!read_exact(n.children+(uintptr_t)i*8u,&child,8))return TTE_UNREADABLE;
        TteResult r=tte_body_find(child,widget,context,depth+1u,visited,body);
        if(r!=TTE_OK)return r;
        if(!read_exact(n.children+(uintptr_t)i*8u,&again,8) || child!=again)return TTE_STALE;
    }
    return TTE_OK;
}
static BOOL tte_game_owner_record(TteCachePool *pool,uintptr_t prefab,uintptr_t *record) {
    uintptr_t array=0,value=0,widget=0,owner=0;uint32_t capacity=0,count=0,free_count=0;
    if(!pool || !record || !pool->owner_initialized ||
       !read_exact((uintptr_t)pool->owner+0x98,&array,8) || !tte_pointer(array) ||
       !read_exact((uintptr_t)pool->owner+0xA0,&capacity,4) || !capacity || capacity>16u ||
       !read_exact((uintptr_t)pool->owner+0xA4,&count,4) || count!=1u ||
       !read_exact((uintptr_t)pool->owner+0xBC,&free_count,4) || free_count ||
       !read_exact(array,&value,8) || !tte_pointer(value) ||
       !read_exact(value+0x20,&widget,8) || widget!=prefab ||
       !read_exact(value+0x30,&owner,8) || owner!=(uintptr_t)pool->owner)return FALSE;
    *record=value;return TRUE;
}
static TteResult tte_root_game_preflight(const TteOps *ops,const TteSource *source,uintptr_t prefab,
                                         const TteExtraBinding *extra,uint32_t extra_type,uint32_t menu_type,
                                         uintptr_t expected,TteRootModelProof *models) {
    uintptr_t vt=0,parent=0,supply=0,base=(uintptr_t)GetModuleHandleW(NULL);
    uint32_t current_extra=UINT32_MAX,current_menu=UINT32_MAX,flags=0;
    TteNode node={0};TteAnyWitness action={0};TteRootModelsReason model_reason=TTE_ROOT_MODEL_REASON_NONE;
    tte_stage(TTE_STAGE_ROOT_BIND_SOURCE);
    if(!models || !source || !extra || source->actual_text || source->manager || source->owned_cache ||
       source->cache_depth || source->game_info || source->game_mode || source->game_slot)return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_CURRENT);
    if(!tte_native_ready(ops,source) || !tte_root_prefab_bound(source,prefab) ||
       !ops->prefab_bound || !ops->prefab_bound(ops->opaque,source,prefab))return TTE_STALE;
    tte_stage(TTE_STAGE_ROOT_BIND_TEXT);
    if(!read_exact(source->source,&vt,8) || !tte_game_source_vtable(TRUE,vt))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_NATIVE_IDLE);
    if(!tte_native_tooltips_idle(source->context))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_NODE);
    if(!read_exact(prefab+0xF0,&parent,8) || !read_exact(prefab+0xE8,&supply,8) ||
       !tte_node_structure(prefab,parent,source->context,0,&node))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_HIDDEN);
    tte_stage(TTE_STAGE_ROOT_BIND_STORAGE);
    if(!tte_refresh_storage_owned(source,prefab,&node,supply))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_FLAGS);
    /* node.widget is this exact root. Preserve hidden_owned's two flag reads;
     * its ancestor loop returns at this root without another edge read. */
    if(!read_exact(prefab+0xD8,&flags,4) || (flags&0x18u)!=0x18u ||
       !read_exact(node.widget+0xD8,&flags,4) || !(flags&8u))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_PROCESSING);
    if(!tte_refresh_idle(prefab,supply,0))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_EXTRA);
    if(!tte_extra_binding_current(source->source,extra))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_IDS);
    if(!read_exact(base+TTE_RVA_GAME_INFO_TYPE,&current_extra,4) || current_extra!=extra_type ||
       !read_exact(base+TTE_RVA_GAME_MENU_TYPE,&current_menu,4) || current_menu!=menu_type)return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_MODELS);
    if(tte_root_models_sample_reason(prefab,extra_type,menu_type,expected,models,&model_reason)==TTE_ROOT_MODELS_UNCONFIRMED) {
        tte_stage((LONG)model_reason);return TTE_UNCONFIRMED;
    }
    tte_stage(TTE_STAGE_ROOT_BIND_ACTION);
    if(!tte_any_sample(prefab,base+TTE_RVA_GAME_ACTION_ANY,0,&action) || action.entry)return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_EVENT);
    if(!tte_refresh_events_safe(source,prefab,prefab,FALSE))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_BIND_LAST);
    return tte_native_ready(ops,source)?TTE_OK:TTE_STALE;
}
/* Fixture injection replaces only the native vector/factory boundaries.
 * Ownership, model classification, event4 guards and readback are production
 * code. Root ownership never switches to the typed-cache route. */
static TteResult tte_root_game_bind_hwnd(const TteOps *ops,const TteSource *source,uintptr_t prefab,
                                        const TteExtraBinding *extra,uint32_t extra_type,uint32_t menu_type,
                                        const TteDelayProof *delay,const TteRootFactoryApi *api,TteSource *out) {
    TteRootModelProof models={0};TteResult result=TTE_UNCONFIRMED;TteRootOwner *slot=NULL;
    uintptr_t definition=0,owned=0;unsigned selected=TTE_ROOT_OWNER_LIMIT;
    if(!out)return TTE_UNCONFIRMED;ZeroMemory(out,sizeof(*out));
    if(!source || !extra || !delay || !api || !api->vector_init || !api->remove || !api->factory ||
       !read_exact(source->source+0x1D8,&definition,8) || !definition)return TTE_UNCONFIRMED;
    for(unsigned i=0;i<TTE_ROOT_OWNER_LIMIT;++i) {
        TteRootOwner *candidate=&tte_root_owner[i];
        if(candidate->source==source->source && candidate->definition==definition && candidate->prefab==prefab &&
           candidate->state.context==source->context) {slot=candidate;selected=i;break;}
    }
    if(!slot)for(unsigned i=0;i<TTE_ROOT_OWNER_LIMIT;++i)if(!tte_root_owner[i].source) {
        slot=&tte_root_owner[i];selected=i;break;
    }
    if(!slot)return TTE_LIMIT;
    TteCachePool *pool=&slot->state;
    if(pool->quarantined || InterlockedCompareExchange64(&pool->serial,0,0)==INT64_MAX)return TTE_UNCONFIRMED;
    if(pool->game_record && (!tte_game_owner_record(pool,prefab,&owned) || owned!=pool->game_record))return TTE_UNCONFIRMED;
    tte_stage(TTE_STAGE_ROOT_MODELS);
    result=tte_root_game_preflight(ops,source,prefab,extra,extra_type,menu_type,pool->game_record,&models);
    if(result!=TTE_OK)return result;
    /* Reserve this exact cache identity before any native mutation. A fault
     * cannot make its borrowed records eligible for a different root. */
    if(!slot->source) {slot->source=source->source;slot->definition=definition;slot->prefab=prefab;pool->context=source->context;}
    uint64_t serial=(uint64_t)InterlockedIncrement64(&pool->serial);pool->quarantined=TRUE;
    tte_stage(TTE_STAGE_ROOT_FACTORY);
    if(!pool->owner_initialized) {
        api->vector_init(pool->owner+0x98);api->vector_init(pool->owner+0xB0);pool->owner_initialized=TRUE;
    }
    if(pool->game_record) {
        result=tte_root_game_preflight(ops,source,prefab,extra,extra_type,menu_type,pool->game_record,&models);
        if(result!=TTE_OK)return result;
        api->remove((uintptr_t)pool->owner,prefab);
    }
    /* Each native bind emits event4. Recheck immediately before the factory,
     * independently of whether this prefab declares a datacontext property. */
    result=tte_root_game_preflight(ops,source,prefab,extra,extra_type,menu_type,pool->game_record,&models);
    if(result!=TTE_OK)return result;
    api->factory((uintptr_t)pool->owner,prefab,0);
    tte_stage(TTE_STAGE_ROOT_MODEL_READBACK);
    if(!tte_native_ready(ops,source) || !tte_root_prefab_bound(source,prefab))return TTE_STALE;
    if(!tte_game_owner_record(pool,prefab,&pool->game_record) ||
       tte_root_models_sample(prefab,extra_type,menu_type,pool->game_record,&models)!=TTE_ROOT_MODELS_OWN_READY ||
       !tte_extra_binding_current(source->source,extra))return TTE_UNCONFIRMED;
    TteSource bound=*source;bound.game_info=pool->game_record;bound.game_mode=TTE_GAME_ROOT;
    bound.game_slot=selected+1u;bound.cache_serial=serial;
    bound.conditions_evaluated=FALSE;bound.evaluated_prefab=0;
    TteAnyWitness action={0};uintptr_t parent=0,supply=0;TteNode node={0};
    if(!tte_any_sample(prefab,(uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_GAME_ACTION_ANY,0,&action) || action.entry ||
       !read_exact(prefab+0xF0,&parent,8) || !read_exact(prefab+0xE8,&supply,8) ||
       !tte_node_structure(prefab,parent,source->context,0,&node) ||
       !tte_refresh_hidden_owned(&bound,prefab,&node,supply) || !tte_refresh_idle(prefab,supply,0))return TTE_UNCONFIRMED;
    if(!tte_native_ready(ops,source))return TTE_STALE;
    /* Same native no-action/full-extra state as typed children. Only our own
     * resident record changes; no source/candidate or visibility flag writes. */
    memcpy((void *)(bound.game_info+4),&delay->value,4);
    *(uint16_t *)(bound.game_info+0x18)=0;*(unsigned char *)(bound.game_info+0x1A)=1;
    memcpy((void *)(bound.game_info+0x28),&source->source,8);
    if(!tte_native_ready(ops,source) || !tte_root_prefab_bound(source,prefab))return TTE_STALE;
    if(tte_root_models_sample(prefab,extra_type,menu_type,bound.game_info,&models)!=TTE_ROOT_MODELS_OWN_READY ||
       !tte_extra_binding_current(source->source,extra))return TTE_UNCONFIRMED;
    *out=bound;return TTE_OK;
}
static void tte_root_native_vector(void *at) {
    ((TteNativeVectorInit)((uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_VECTOR_INIT))(at);
}
static void tte_root_native_remove(uintptr_t owner,uintptr_t prefab) {
    ((TteNativeGameRemove)((uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_GAME_REMOVE))(owner,prefab);
}
static void tte_root_native_factory(uintptr_t owner,uintptr_t prefab,uint32_t index) {
    ((TteNativeGameFactory)((uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_GAME_FACTORY))(owner,prefab,index);
}
static const TteRootFactoryApi tte_root_factory_native={tte_root_native_vector,tte_root_native_remove,tte_root_native_factory};
static TteResult tte_root_game_prepare(const TteOps *ops,const TteSource *source,uintptr_t prefab,
                                      const TteExtraBinding *extra,TteSource *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);uint32_t type=UINT32_MAX,menu=UINT32_MAX;
    TteDelayProof delay={0};TteGameBinding proof={0};
    if(!read_exact(base+TTE_RVA_GAME_INFO_TYPE,&type,4) || !read_exact(base+TTE_RVA_GAME_MENU_TYPE,&menu,4) ||
       !tte_delay_sample(&delay))return TTE_UNCONFIRMED;
    TteResult result=tte_root_game_bind_hwnd(ops,source,prefab,extra,type,menu,&delay,&tte_root_factory_native,out);
    if(result!=TTE_OK)return result;
    if(!tte_game_binding_sample(out,prefab,&proof) ||
       memcmp(extra,&proof.extra.source,sizeof(*extra)) || memcmp(extra,&proof.extra.selected,sizeof(*extra)))return TTE_UNCONFIRMED;
    return tte_native_ready(ops,source)?TTE_OK:TTE_STALE;
}
static BOOL tte_root_game_release(const TteOps *ops,const TteSource *source,uintptr_t prefab,
                                   const TteExtraBinding *extra,TteResult result,const TteDocument *document) {
    if(result!=TTE_OK && result!=TTE_UNCONFIRMED)return FALSE;
    TteCachePool *pool=tte_root_owner_state(source,prefab);uintptr_t owned=0,parent=0,supply=0;TteNode node={0};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);uint32_t type=UINT32_MAX,menu=UINT32_MAX;
    TteRootModelProof models={0};
    if(!pool || !pool->quarantined || !tte_native_ready(ops,source) ||
       !tte_game_owner_record(pool,prefab,&owned) || owned!=source->game_info ||
       !tte_extra_binding_current(source->source,extra) || !tte_native_tooltips_idle(source->context) ||
       !read_exact(prefab+0xF0,&parent,8) || !read_exact(prefab+0xE8,&supply,8) ||
       !tte_node_structure(prefab,parent,source->context,0,&node) ||
       !tte_refresh_hidden_owned(source,prefab,&node,supply) || !tte_refresh_idle(prefab,supply,0))return FALSE;
    if(!read_exact(base+TTE_RVA_GAME_INFO_TYPE,&type,4) || !read_exact(base+TTE_RVA_GAME_MENU_TYPE,&menu,4) ||
       tte_root_models_sample(prefab,type,menu,source->game_info,&models)!=TTE_ROOT_MODELS_OWN_READY)return FALSE;
    if(result==TTE_OK && (!document || !tte_game_binding_current(&document->source,prefab,&document->game)))return FALSE;
    if(!tte_native_ready(ops,source) || !tte_root_prefab_bound(source,prefab) || !tte_native_ready(ops,source))return FALSE;
    pool->quarantined=FALSE;return TRUE;
}
static TteResult tte_game_nested_hwnd(const TteOps *ops,const TteSource *source,
                                     uintptr_t actual_text,const char *raw_header,
                                     const TteMetadata *metadata,TteDocument *out) {
    _Alignas(16) unsigned char request[0xD8]={0},header_string[16]={0};
    TteData data={0};TteEvent event={0};TteSource nested=*source;
    TteEffectiveExtra before={0},after={0};TteInfoSnapshot sentinel={0};TteDelayProof delay={0};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),info=0,prefab=0,registry=0,again=0;
    uint32_t registry_capacity=0,registry_count=0,repeat=0;TteResult result=TTE_UNCONFIRMED;
    TteCachePool *pool=NULL;TteDocument *visited=NULL;BOOL data_initialized=FALSE,request_initialized=FALSE;
    char *body=NULL;unsigned length=0;TteHeader parsed={0};
    tte_stage(TTE_STAGE_GAME_EXTRA);
    while(length<=TTE_HEADER_LIMIT && raw_header[length])++length;
    if(!length || length>TTE_HEADER_LIMIT)return TTE_LIMIT;
    result=tte_header_parse(raw_header,&parsed);if(result!=TTE_OK)return result;
    result=TTE_UNCONFIRMED;
    if(!tte_effective_extra_sample(actual_text,TRUE,&before) ||
       !tte_info_sentinel(metadata->manager,0,&info,&sentinel) ||
       !tte_delay_sample(&delay) || !tte_native_tooltips_idle(source->context))return TTE_UNCONFIRMED;
    /* Snapshot the exact dynamic descriptor registry copied into the narrow
     * view. C36320 -> 1F4D170 reads only +10/+1C; C35DC0 additionally reads +28
     * and writes +60/+90. No private-view pointer escapes that call. */
    if(!read_exact(metadata->manager+0x10,&registry,8) || !tte_pointer(registry) ||
       !read_exact(metadata->manager+0x18,&registry_capacity,4) ||
       !read_exact(metadata->manager+0x1C,&registry_count,4) || !registry_count ||
       registry_count>1024u || registry_capacity<registry_count || registry_capacity>4096u)return TTE_UNCONFIRMED;
    nested.actual_text=actual_text;nested.manager=metadata->manager;nested.native_info=info;
    nested.conditions_evaluated=FALSE;nested.evaluated_prefab=0;nested.game_info=0;
    nested.game_mode=TTE_GAME_TYPED;nested.game_slot=0;
    nested.native_body=nested.native_body_expression=0;
    if(!tte_native_ready(ops,source) || !tte_private_cache_next(source,&nested))return TTE_UNCONFIRMED;
    pool=&tte_cache_pool[nested.cache_depth];
    ZeroMemory(pool->builder,sizeof(pool->builder));
    memcpy(pool->builder+0x10,&registry,8);memcpy(pool->builder+0x18,&registry_capacity,4);
    memcpy(pool->builder+0x1C,&registry_count,4);memcpy(pool->builder+0x28,&nested.owned_cache,8);
    body=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,TTE_HEADER_LIMIT+1u);
    visited=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*visited));
    if(!body || !visited) {result=TTE_LIMIT;goto done;}
    ((TteNativeInit)(base+TTE_RVA_DATA_INIT))(&data);data_initialized=TRUE;
    event.type=0x1D;event.control[2]=1;event.control[4]=1;event.data=(uintptr_t)&data;
    memcpy(request,&actual_text,8);uintptr_t event_pointer=(uintptr_t)&event;memcpy(request+8,&event_pointer,8);
    ((TteNativeVectorInit)(base+TTE_RVA_VECTOR_INIT))(request+0xC0);request_initialized=TRUE;
    ((TteNativeCString)(base+TTE_RVA_CSTRING_ASSIGN))(request+0x10,"DefaultTooltipWidget",20);
    ((TteNativeCString)(base+TTE_RVA_CSTRING_ASSIGN))(request+0x30,"gui/tooltip.gui",15);
    ((TteNativeCString)(base+TTE_RVA_CSTRING_ASSIGN))(header_string,raw_header,(int32_t)length);
    TteEffectiveExtra check={0};
    if(!tte_native_ready(ops,source) || !ops->link_current(ops->opaque,source,actual_text,raw_header) ||
       !tte_native_tooltips_idle(source->context) ||
       !tte_effective_extra_sample(actual_text,TRUE,&check) || memcmp(&before,&check,sizeof(check)) ||
       !read_exact(metadata->manager+0x10,&again,8) || again!=registry ||
       !read_exact(metadata->manager+0x1C,&repeat,4) || repeat!=registry_count ||
       !tte_native_ready(ops,source)) {result=TTE_STALE;goto done;}
    /* A fault/cancellation after this point quarantines this private depth.
     * It is never reused automatically after partially completed bindings. */
    pool->quarantined=TRUE;tte_stage(TTE_STAGE_GAME_BUILD);
    unsigned char built=((TteNativeGameBuild)(base+TTE_RVA_GAME_BUILD))((uintptr_t)pool->builder,request,header_string);
    tte_stage(TTE_STAGE_GAME_AFTER_BUILD);prefab=data.widget;
    if(!tte_native_ready(ops,source) || !ops->link_current(ops->opaque,source,actual_text,raw_header)) {result=TTE_STALE;goto done;}
    /* Native FALSE means neither literal body nor custom-widget mode was
     * selected, even though a cache may already exist. It is not NoTooltip. */
    if(!built || !prefab || data.text || !tte_typed_prefab_bound(&nested,prefab) ||
       !tte_candidate_excluded(source->context,prefab) ||
       !tte_effective_extra_sample(actual_text,FALSE,&after) ||
       !tte_effective_extra_after(&before,&after) || data.callback!=after.selected.ref ||
       !tte_cstring_utf8((uintptr_t)request+0x40,body,TTE_HEADER_LIMIT+1u))goto done;
    if(*body) {
        uintptr_t parent=0,target=0;TteLiteralProof literal={0};
        if(!read_exact(prefab+0xF0,&parent,8))goto done;
        TteResult found=tte_body_find(prefab,parent,source->context,0,visited,&target);
        if(found!=TTE_OK || !target || !tte_literal_sample(target,0,&literal)) {result=TTE_UNCONFIRMED;goto done;}
        nested.native_body=target;nested.native_body_expression=literal.expression;
        unsigned slot=0;
        while(slot<TTE_CACHE_LIMIT && pool->literal_prefab[slot] && pool->literal_prefab[slot]!=prefab)++slot;
        if(slot==TTE_CACHE_LIMIT) {result=TTE_LIMIT;goto done;}
        pool->literal_prefab[slot]=prefab;
    } else {
        /* C35DC0 intentionally skips literal assignment for an empty body.
         * Refuse a reused prefab carrying a body assigned by our previous
         * request, rather than publish its old literal under a new header. */
        for(unsigned i=0;i<TTE_CACHE_LIMIT;++i)if(pool->literal_prefab[i]==prefab)goto done;
    }
    if(!tte_native_ready(ops,source) || !tte_info_sentinel(metadata->manager,info,NULL,NULL)) {result=TTE_STALE;goto done;}
    if(!tte_refresh_events_safe(&nested,prefab,prefab,FALSE))goto done;
    if(!tte_native_ready(ops,source) || !ops->link_current(ops->opaque,source,actual_text,raw_header) ||
       !tte_native_ready(ops,source)) {result=TTE_STALE;goto done;}
    ((TteNativeInfoBind)(base+TTE_RVA_INFO_BIND))(prefab,info,0);
    tte_stage(TTE_STAGE_GAME_FACTORY);
    if(!tte_native_ready(ops,source) || !tte_cache_owned(&nested,prefab)) {result=TTE_STALE;goto done;}
    if(!pool->owner_initialized) {
        ((TteNativeVectorInit)(base+TTE_RVA_VECTOR_INIT))(pool->owner+0x98);
        ((TteNativeVectorInit)(base+TTE_RVA_VECTOR_INIT))(pool->owner+0xB0);
        pool->owner_initialized=TRUE;
    }
    if(pool->game_record) {
        uintptr_t old=0,owned=0;
        if(!read_exact(pool->game_record+0x20,&old,8) || !old ||
           !tte_game_owner_record(pool,old,&owned) || owned!=pool->game_record ||
           !tte_candidate_excluded(source->context,old))goto done;
        if(!tte_native_ready(ops,source)) {result=TTE_STALE;goto done;}
        ((TteNativeGameRemove)(base+TTE_RVA_GAME_REMOVE))((uintptr_t)pool->owner,old);
    }
    if(!tte_native_ready(ops,source) || !tte_native_tooltips_idle(source->context)) {result=TTE_STALE;goto done;}
    if(!tte_refresh_events_safe(&nested,prefab,prefab,FALSE))goto done;
    if(!tte_native_ready(ops,source) || !ops->link_current(ops->opaque,source,actual_text,raw_header) ||
       !tte_native_ready(ops,source)) {result=TTE_STALE;goto done;}
    ((TteNativeGameFactory)(base+TTE_RVA_GAME_FACTORY))((uintptr_t)pool->owner,prefab,0);
    if(!tte_native_ready(ops,source) || !tte_game_owner_record(pool,prefab,&pool->game_record))goto done;
    nested.game_info=pool->game_record;tte_stage(TTE_STAGE_GAME_MODEL);
    TteAnyWitness action={0};
    if(!tte_any_sample(prefab,base+TTE_RVA_GAME_ACTION_ANY,0,&action) || action.entry ||
       !tte_delay_sample(&delay))goto done;
    if(!tte_native_ready(ops,source)) {result=TTE_STALE;goto done;}
    /* Only our newly owned record changes. This is the native no-action,
     * explicit-extra reading state: current source, Ready and exact delay.
     * The game candidate arrays, mouse, timer and display state are untouched. */
    memcpy((void *)(nested.game_info+4),&delay.value,4);
    *(uint16_t *)(nested.game_info+0x18)=0;
    *(unsigned char *)(nested.game_info+0x1A)=1;
    memcpy((void *)(nested.game_info+0x28),&actual_text,8);
    TteGameBinding proof={0};
    if(!tte_game_binding_sample(&nested,prefab,&proof) ||
       memcmp(&after,&proof.extra,sizeof(after)))goto done;
    if(!tte_native_ready(ops,source) || !ops->link_current(ops->opaque,source,actual_text,raw_header)) {result=TTE_STALE;goto done;}
    result=tte_prepare_read(ops,&nested,prefab,out);
    if(result==TTE_OK && (!tte_game_binding_current(&out->source,prefab,&out->game) ||
       !ops->link_current(ops->opaque,source,actual_text,raw_header)))result=TTE_STALE;
done:
    if(request_initialized)((TteNativeRequestDestroy)(base+TTE_RVA_REQUEST_DESTROY))(request);
    if((signed char)header_string[15]<0) {
        uintptr_t bytes=0;memcpy(&bytes,header_string,8);
        if(bytes)((TteNativeStringFree)(base+TTE_RVA_STRING_FREE))(bytes);
    }
    if(data_initialized)((TteNativeDestroy)(base+TTE_RVA_DATA_DESTROY))(&data);
    /* Do not clear quarantine before native cleanup: its interruption is part
     * of the same mutation. A normal unsupported result may release a fully
     * hidden, structurally owned pool only after those destructors returned.
     * Cancellation, unreadable state and faults never permit automatic reuse. */
    if(pool && pool->quarantined && (result==TTE_OK || result==TTE_UNCONFIRMED)) {
        TteEffectiveExtra final_extra={0};TteMetadata final_manager={0};BOOL owner_safe=TRUE;
        if(pool->owner_initialized) {
            uintptr_t old=0,owned=0;
            owner_safe=pool->game_record && read_exact(pool->game_record+0x20,&old,8) && old &&
                tte_game_owner_record(pool,old,&owned) && owned==pool->game_record;
        }
        BOOL clean=owner_safe && tte_native_ready(ops,source) &&
            ops->link_current(ops->opaque,source,actual_text,raw_header) &&
            tte_manager_sample(source->context,&final_manager) &&
            final_manager.manager==metadata->manager && final_manager.manager_vtable==base+TTE_VT_EU5_MANAGER &&
            tte_effective_extra_sample(actual_text,FALSE,&final_extra) &&
            tte_effective_extra_after(&before,&final_extra) &&
            tte_private_cache_idle(nested.owned_cache,source->context);
        if(clean && result==TTE_OK)
            clean=tte_game_binding_current(&out->source,prefab,&out->game);
        if(clean)clean=tte_native_ready(ops,source) &&
            ops->link_current(ops->opaque,source,actual_text,raw_header) &&
            tte_native_ready(ops,source);
        if(clean)pool->quarantined=FALSE;
        else if(result==TTE_OK)result=TTE_STALE;
    }
    if(result==TTE_OK)tte_stage(TTE_STAGE_GAME_DONE);
    SecureZeroMemory(request,sizeof(request));SecureZeroMemory(header_string,sizeof(header_string));
    if(body) {SecureZeroMemory(body,TTE_HEADER_LIMIT+1u);HeapFree(GetProcessHeap(),0,body);}
    if(visited) {SecureZeroMemory(visited,sizeof(*visited));HeapFree(GetProcessHeap(),0,visited);}
    if(result!=TTE_OK)SecureZeroMemory(out,sizeof(*out));return result;
}
static TteResult tte_nested_hwnd(const TteOps *ops,const TteSource *source,
                                uintptr_t actual_text,const char *raw_header,TteDocument *out) {
    TteMetadata metadata={0};TteHeader *header=NULL;TteVector bindings={0};TteSource nested;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,context=0,prefab_widget=0,cache=0,info=0;
    TteInfoSnapshot initial_info={0};
    TteResult result=TTE_UNCONFIRMED;char file[1024],prefab[1024];
    unsigned char generated[TTE_TYPED_LIMIT][16]={0};
    if(out)SecureZeroMemory(out,sizeof(*out));
    tte_stage(TTE_STAGE_NESTED_READY);
    if(!out || !source || !tte_native_ready(ops,source) || !ops->link_current || !raw_header)return TTE_UNCONFIRMED;
    if(!tte_pointer(actual_text) || !read_exact(actual_text,&vt,8) || vt!=base+TEXT_VTABLE_RVA ||
       !read_exact(actual_text+0xE0,&context,8) || context!=source->context ||
       !ops->link_current(ops->opaque,source,actual_text,raw_header))return TTE_STALE;
    tte_stage(TTE_STAGE_NESTED_METADATA);
    result=tte_metadata_result(ops,source,&metadata);if(result!=TTE_OK)return result;
    tte_stage(TTE_STAGE_NESTED_MANAGER);
    if(!metadata.manager)return TTE_UNCONFIRMED;
    if(metadata.manager_vtable==base+TTE_VT_EU5_MANAGER)
        return tte_game_nested_hwnd(ops,source,actual_text,raw_header,&metadata,out);
    if(metadata.manager_vtable!=base+TTE_VT_MANAGER)return TTE_UNCONFIRMED;
    if(!tte_native_tooltips_idle(source->context))return TTE_UNCONFIRMED;
    if(!tte_info_sentinel(metadata.manager,0,&info,&initial_info))return TTE_UNCONFIRMED;
    header=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*header));if(!header)return TTE_LIMIT;
    result=tte_header_parse(raw_header,header);if(result!=TTE_OK)goto done;
    result=tte_header_resolve(metadata.manager,header,file,prefab);if(result!=TTE_OK)goto done;
    bindings.allocator=base+TTE_RVA_ALLOCATOR;
    if(!read_exact(bindings.allocator,&vt,8) || vt!=base+0x6281260u) {result=TTE_UNCONFIRMED;goto done;}
    nested=*source;nested.actual_text=actual_text;nested.manager=metadata.manager;
    nested.conditions_evaluated=FALSE;nested.evaluated_prefab=0;
    nested.native_info=info;nested.game_info=0;nested.game_mode=TTE_GAME_NONE;nested.game_slot=0;
    nested.native_body=nested.native_body_expression=0;
    for(unsigned i=0;i<header->group_count;++i) {
        TteHeaderGroup *group=&header->group[i];TteVector tokens={0};uintptr_t generate=0;
        tokens.array=(uintptr_t)&header->token[group->first];tokens.capacity=tokens.count=group->count;
        tokens.allocator=base+TTE_RVA_ALLOCATOR;
        if(!tte_native_ready(ops,source) || !ops->link_current(ops->opaque,source,actual_text,raw_header) ||
           !read_exact(group->descriptor,&vt,8) || vt!=group->vtable ||
           !read_exact(vt+8,&generate,8) || generate!=group->generate) {result=TTE_STALE;goto done;}
        ((TteNativeGenerate)group->generate)(group->descriptor,&tokens,&bindings);
        if(!tte_native_ready(ops,source)) {result=TTE_STALE;goto done;}
        if(bindings.allocator!=base+TTE_RVA_ALLOCATOR || bindings.count>TTE_TYPED_LIMIT ||
           bindings.capacity<bindings.count || bindings.capacity>4096u ||
           (bindings.count && !tte_pointer(bindings.array))) {result=TTE_LIMIT;goto done;}
    }
    if(!tte_native_ready(ops,source) || !tte_private_cache_next(source,&nested)) {result=TTE_UNCONFIRMED;goto done;}
    cache=nested.owned_cache;
    prefab_widget=((TteNativeCache)(base+TTE_RVA_TYPED_CACHE))(cache,actual_text,file,prefab);
    if(!prefab_widget || !tte_native_ready(ops,source) || !tte_typed_prefab_bound(&nested,prefab_widget) ||
       !tte_candidate_excluded(source->context,prefab_widget)) {result=TTE_STALE;goto done;}
    if(bindings.count && !read_exact(bindings.array,generated,(SIZE_T)bindings.count*16u)) {result=TTE_UNREADABLE;goto done;}
    ((TteNativeBind)(base+TTE_RVA_TYPED_BIND))(prefab_widget,&bindings);
    if(!tte_native_ready(ops,source) || !tte_info_sentinel(nested.manager,info,NULL,NULL)) {result=TTE_STALE;goto done;}
    if(!tte_refresh_events_safe(&nested,prefab_widget,prefab_widget,FALSE)) {result=TTE_UNCONFIRMED;goto done;}
    if(!tte_native_ready(ops,source) || !ops->link_current(ops->opaque,source,actual_text,raw_header) ||
       !tte_native_ready(ops,source)) {result=TTE_STALE;goto done;}
    ((TteNativeInfoBind)(base+TTE_RVA_INFO_BIND))(prefab_widget,info,0);
    if(!tte_native_ready(ops,source) || !ops->link_current(ops->opaque,source,actual_text,raw_header)) {result=TTE_STALE;goto done;}
    {TteInfoBinding info_binding={0};
     if(!tte_info_binding_sample(prefab_widget,info,&info_binding)) {result=TTE_UNCONFIRMED;goto done;}}
    result=tte_prepare_read(ops,&nested,prefab_widget,out);
    if(result==TTE_OK && (out->binding.count!=bindings.count ||
       memcmp(out->binding.entry,generated,(SIZE_T)bindings.count*16u) ||
       memcmp(&out->info,&initial_info,sizeof(initial_info))))result=TTE_STALE;
done:
    /* Exact native allocator cleanup of our local output vector remains valid
     * after cancellation. No source/widget method is called by this cleanup. */
    if(bindings.array && bindings.allocator==base+TTE_RVA_ALLOCATOR)
        ((TteNativeFreeVector)(base+0x6AC630u))(bindings.allocator,bindings.array);
    if(header){SecureZeroMemory(header,sizeof(*header));HeapFree(GetProcessHeap(),0,header);}
    SecureZeroMemory(file,sizeof(file));SecureZeroMemory(prefab,sizeof(prefab));
    SecureZeroMemory(generated,sizeof(generated));
    if(result!=TTE_OK)SecureZeroMemory(out,sizeof(*out));return result;
}
/* Existing public TEXT can expose inline links even without an own tooltip.
 * The adapter decides whether its parsed document contains any links and names
 * this view accordingly. This copies actual text; it never fabricates a body. */
static TteResult tte_text_source_document(const TteOps *ops,const TteSource *source,TteDocument *out) {
    uintptr_t vt=0,context=0;WCHAR *repeat=NULL;TteResult result=TTE_STALE;
    if(!out)return TTE_UNREADABLE;SecureZeroMemory(out,sizeof(*out));
    if(!ops || !source || !ops->source_current || !ops->text_read ||
       !ops->source_current(ops->opaque,source) || !read_exact(source->source,&vt,8) ||
       vt!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA ||
       !read_exact(source->source+0xE0,&context,8) || context!=source->context)return TTE_STALE;
    if(!tte_extra_binding_sample(source->source,&out->extra))return TTE_UNCONFIRMED;
    out->extra_proved=TRUE;
    repeat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,TTE_RAW_LIMIT*sizeof(WCHAR));
    if(!repeat) {SecureZeroMemory(out,sizeof(*out));return TTE_LIMIT;}
    if(!ops->text_read(ops->opaque,source->source,out->raw,TTE_RAW_LIMIT) ||
       !ops->text_read(ops->opaque,source->source,repeat,TTE_RAW_LIMIT))result=TTE_UNREADABLE;
    else if(wcscmp(out->raw,repeat) || !ops->source_current(ops->opaque,source) ||
            !tte_extra_binding_current(source->source,&out->extra))result=TTE_STALE;
    else {
        out->length=(unsigned)wcslen(out->raw);out->source=*source;
        out->segment[0]=(TteSegment){source->source,0,out->length};out->segment_count=1;
        out->loaded=out->length!=0;result=out->loaded?TTE_OK:TTE_NO_TOOLTIP;
    }
    SecureZeroMemory(repeat,TTE_RAW_LIMIT*sizeof(WCHAR));HeapFree(GetProcessHeap(),0,repeat);
    if(result!=TTE_OK)SecureZeroMemory(out,sizeof(*out));return result;
}
/* Navigation-thread verification: never calls native GUI functions and never
 * requires HWND execution. Compare the complete bounded post-Hide document,
 * public conditions, raw text, source model and generic cache binding. */
static BOOL tte_document_current(const TteOps *ops,const TteDocument *document) {
    if(!ops || !document || !document->loaded || !ops->source_current ||
       !ops->source_current(ops->opaque,&document->source) ||
       (!document->source.actual_text && !document->extra_proved) ||
       (document->extra_proved && !tte_extra_binding_current(document->source.source,&document->extra)))return FALSE;
    if(document->source.game_info) {
        TteCachePool *pool=NULL;
        if(document->source.game_mode==TTE_GAME_ROOT)pool=tte_root_owner_state(&document->source,document->prefab);
        else if(document->source.game_mode==TTE_GAME_TYPED && document->source.cache_depth &&
                document->source.cache_depth<TTE_LAYER_LIMIT)pool=&tte_cache_pool[document->source.cache_depth];
        if(!pool || pool->quarantined ||
           !tte_game_binding_current(&document->source,document->prefab,&document->game))return FALSE;
    }
    if(!document->prefab) {
        TteMetadata metadata={0};BOOL same=FALSE;
        WCHAR *plain=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,TTE_RAW_LIMIT*sizeof(WCHAR));
        if(plain && !document->text_ref && document->segment_count==1 &&
           document->segment[0].widget==document->source.source && ops->text_read) {
            uintptr_t vt=0,context=0;
            same=read_exact(document->source.source,&vt,8) &&
                 vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA &&
                 read_exact(document->source.source+0xE0,&context,8) && context==document->source.context &&
                 ops->text_read(ops->opaque,document->source.source,plain,TTE_RAW_LIMIT) &&
                 !wcscmp(plain,document->raw) && ops->source_current(ops->opaque,&document->source);
        } else if(plain && document->text_ref && ops->text_ref_read &&
           tte_metadata(ops,&document->source,&metadata) && metadata.text_ref==document->text_ref &&
           tte_plain_extra_empty(document->text_ref) &&
           ops->text_ref_read(ops->opaque,document->text_ref,plain,TTE_RAW_LIMIT) &&
           !wcscmp(plain,document->raw) && ops->source_current(ops->opaque,&document->source))same=TRUE;
        if(same && document->extra_proved)
            same=tte_extra_binding_current(document->source.source,&document->extra);
        if(plain){SecureZeroMemory(plain,TTE_RAW_LIMIT*sizeof(WCHAR));HeapFree(GetProcessHeap(),0,plain);}return same;
    }
    if(!document->conditions_evaluated || !ops->prefab_bound || !ops->node_public || !ops->text_read ||
       !tte_cache_owned(&document->source,document->prefab) ||
       !ops->prefab_bound(ops->opaque,&document->source,document->prefab))return FALSE;
    TteDocument *repeat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*repeat));
    WCHAR *text=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,TTE_TEXT_LIMIT*sizeof(WCHAR));
    uintptr_t parent=0;BOOL current=FALSE;
    if(!repeat || !text)goto done;
    repeat->source=document->source;repeat->prefab=document->prefab;
    repeat->conditions_evaluated=document->conditions_evaluated;
    if(document->extra_proved) {
        if(!tte_extra_binding_sample(document->source.source,&repeat->extra))goto done;
        repeat->extra_proved=TRUE;
    }
    if(document->source.actual_text && !tte_typed_binding_sample(document->prefab,&repeat->binding))goto done;
    if(document->source.actual_text && !tte_info_sentinel(document->source.manager,document->source.native_info,NULL,&repeat->info))goto done;
    if(document->source.actual_text && !tte_info_binding_sample(document->prefab,document->source.native_info,&repeat->info_binding))goto done;
    if(document->source.game_info && !tte_game_binding_sample(&document->source,document->prefab,&repeat->game))goto done;
    if(!read_exact(document->prefab+0xF0,&parent,8) ||
       tte_collect(ops,repeat,document->prefab,parent,0,text)!=TTE_OK)goto done;
    repeat->loaded=TRUE;repeat->root_has_visibility_expression=repeat->node[0].has_visibility_expression;
    current=!memcmp(repeat,document,sizeof(*repeat)) && ops->source_current(ops->opaque,&document->source) &&
            tte_cache_owned(&document->source,document->prefab) &&
            ops->prefab_bound(ops->opaque,&document->source,document->prefab) &&
            (!document->source.game_info || tte_game_binding_current(&document->source,document->prefab,&document->game)) &&
            (!document->extra_proved || tte_extra_binding_current(document->source.source,&document->extra));
done:
    if(text){SecureZeroMemory(text,TTE_TEXT_LIMIT*sizeof(WCHAR));HeapFree(GetProcessHeap(),0,text);}
    if(repeat){SecureZeroMemory(repeat,sizeof(*repeat));HeapFree(GetProcessHeap(),0,repeat);}return current;
}
#endif
