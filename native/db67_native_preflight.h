#ifndef EU5ACCESS_DB67_NATIVE_PREFLIGHT_H
#define EU5ACCESS_DB67_NATIVE_PREFLIGHT_H
#include "db67_mode.h"
/* Read-only metadata for the pinned DB67 ABI. Not action/native-call approval.
 * Caller owns EXE/session, public role/graph, HWND/thread and fresh state proof.
 * No IPC accepts these bindings. No default OS or native callbacks exist.
 * Owner evidence: build/reports/compat-policy-cache-20261111.md.
 */
#define DB67_NATIVE_MAX_CALLBACKS 32u
#define DB67_NATIVE_MAX_RANGES 768u
#ifndef DB67_NATIVE_BUTTON_VTABLE_RVA
#define DB67_NATIVE_BUTTON_VTABLE_RVA 0xCCF7358u
#define DB67_NATIVE_BUTTON_CONTAINS_RVA 0xA0B8E10u
#endif
#ifndef DB67_NATIVE_POLICY_GLOBAL_RVA
#define DB67_NATIVE_POLICY_GLOBAL_RVA 0xFBA3108u
#define DB67_NATIVE_POLICY_VTABLE_RVA 0xC467F98u
#define DB67_NATIVE_POLICY_SECONDARY_RVA 0xC468080u
#endif
#ifndef DB67_NATIVE_CACHE_LOCK_RVA
#define DB67_NATIVE_CACHE_LOCK_RVA 0xFB899ACu
#define DB67_NATIVE_FRAMED_MATERIAL_RVA 0xD010818u
#define DB67_NATIVE_PUSH_MATERIAL_RVA 0xD010798u
#define DB67_NATIVE_MATERIAL_CONTAINS_RVA 0xA435880u
#endif
#ifndef DB67_NATIVE_BUTTON_CLICK_RVA
#define DB67_NATIVE_BUTTON_CLICK_RVA 0xA0B8CC0u
#define DB67_NATIVE_BUTTON_PROPAGATE_RVA 0xA0B9BB0u
#endif

enum Db67NativeMetadataReason {
    DB67_NATIVE_METADATA_OBSERVED=0,DB67_NATIVE_ARGUMENT,DB67_NATIVE_UNREADABLE,
    DB67_NATIVE_BUDGET,DB67_NATIVE_IDENTITY,DB67_NATIVE_VECTOR_BOUNDS,
    DB67_NATIVE_POLICY_IDENTITY,DB67_NATIVE_POLICY_INDEX,DB67_NATIVE_POLICY_VARIANT,
    DB67_NATIVE_CACHE_BUSY,DB67_NATIVE_CACHE_WIDGET_INDEX,DB67_NATIVE_CACHE_ANIMATION_INDEX,
    DB67_NATIVE_MATERIAL_METADATA,DB67_NATIVE_CALLBACK_METADATA,DB67_NATIVE_LIST_BOUNDS,
    DB67_NATIVE_CHANGED
};
typedef struct Db67NativeReadOps {
    void *opaque;
    /* Complete bounded read only, faults contained; return 0 for partial reads. */
    int (*read)(void *,uintptr_t,void *,size_t);
} Db67NativeReadOps;
typedef struct Db67NativeVector {uintptr_t array;int32_t capacity,count;} Db67NativeVector;
typedef struct Db67NativeCallback {uintptr_t pointer,vtable,method10;} Db67NativeCallback;
typedef struct Db67NativeList {
    Db67NativeVector vector;int32_t iterator,end;
    Db67NativeCallback callback[DB67_NATIVE_MAX_CALLBACKS];
} Db67NativeList;
typedef struct Db67NativeCache {
    uintptr_t pointer;Db67NativeVector widgets,animations;
    int32_t widget_index,animation_index;uint32_t lock_word;
    unsigned char excluded,mapped;
} Db67NativeCache;
typedef struct Db67NativeWidgetTarget {uintptr_t image_base,widget,context,vtable;} Db67NativeWidgetTarget;
typedef struct Db67NativeWidgetMetadata {
    Db67NativeWidgetTarget binding;uintptr_t method58,material,material_vtable,material_method30;
    uintptr_t material_mask238;unsigned material_mask_observed;
    Db67NativeCache cache;
} Db67NativeWidgetMetadata;
typedef struct Db67NativePolicy {
    uintptr_t pointer,vtable,secondary,index_pointer;uint64_t value_tag;
    Db67NativeVector options;int32_t index,value;
} Db67NativePolicy;
typedef struct Db67NativePreflightTarget {
    Db67ModeTarget action;uintptr_t context,inner;
} Db67NativePreflightTarget;
enum Db67NativeEventCacheRoute {
    DB67_EVENT_CACHE_UNOBSERVED=0,DB67_EVENT_CACHE_NULL=1,
    DB67_EVENT_CACHE_NO_WIDGET_INDEX=2,DB67_EVENT_CACHE_NO_ARENA=3,
    DB67_EVENT_CACHE_INDICES=4
};
typedef struct Db67NativeEventMetadata {
    uintptr_t method50,method240,click_observer8d0;unsigned char propagate8f8;
    unsigned cache_route;int32_t animation_index[5]; /* slot30,34,40,44,48 */
} Db67NativeEventMetadata;
typedef struct Db67NativePreflightMetadata {
    Db67NativePreflightTarget binding;Db67NativePolicy policy;Db67NativeEventMetadata events;
    Db67NativeWidgetMetadata widget,inner;Db67NativeCallback before;
    Db67NativeList lists[6];uintptr_t pending,model_vtable,model_owner;
    uint32_t model_primary,lateral,primary_mask,blocked_masks[2];unsigned char state;
} Db67NativePreflightMetadata;
/* Implemented as static functions in .inc:
 * unsigned db67_native_preflight_check(ops,target,out);
 * unsigned db67_native_widget_check(ops,widget_target,out);
 * unsigned db67_native_widget_cache_check(ops,widget_target,out);
 * OBSERVED means stable metadata only. Each performs a captured read followed
 * by reverse and forward complete validation. Failure zeros all output.
 * No native memory synchronization is implied. Inputs and out must not alias.
 *
 * Cache-only validates the exact geometric Widget/Textbox families and their
 * exact methods58; it never reads material D0 or a material object. It refuses
 * Button/Window/unknown families. Textbox early-path approval is still external.
 * The full widget function is for an already classified node in the validated
 * picker graph. A nonnull material with an in-image VT30 is NOT an approved
 * family. material_mask_observed is set only for the two exact button material
 * VTs and exact A435880 method; this samples +238 without dereferencing it.
 * The minimal native path requires observed==1 and mask238==0. Nonnull mask
 * is NOT approved. Caller must prove callback semantics separately.
 * Material NULL, cache exclusion, nonempty lists, before/pending and nonzero
 * iterator are observable, NOT automatically admissible. The action reader
 * binds only IDs8/16 and static single-model identity; Mode remains separate.
 * Event cache routes distinguish sampled five indices from native bypass
 * (NULL cache, widget index==-1, or NULL arena). Default -1 in a bypass route
 * is a derived sentinel, NOT a claim that the five slot fields were sampled.
 * Caller must require a known route and indices==-1 for INDICES, plus
 * click_observer8d0==0 and propagate8f8!=1 before dispatch. Other values are
 * observed metadata, never callback/animation approval.
 */
#endif
