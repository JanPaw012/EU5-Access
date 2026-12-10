#ifndef EU5ACCESS_DB67_ANIMATION_CONTRACT_H
#define EU5ACCESS_DB67_ANIMATION_CONTRACT_H
#include "db67_native_preflight.h"
/* Narrow native-event input contract, never an animation implementation.
 * Full EU5 NativeEvent owns locks, allocation, copy/move/delete and evaluation.
 * No function here invokes engine code or dereferences statement payloads.
 * Exact DB67/GUI binding/actor/TTL and outer RDS final2 belong to the caller. */
#define DB67_ANIMATION_MAX_LIST 128u
#define DB67_ANIMATION_MAX_RANGES 1024u
#define DB67_ANIMATION_SOURCE_TAG 0xA671C04Du
#ifndef DB67_ANIMATION_CALLBACK_VT
#define DB67_ANIMATION_CALLBACK_VT 0xCB665F8u
#define DB67_ANIMATION_CALLBACK_COL 0xCB66630u
#define DB67_ANIMATION_CALLBACK_METHODS {0x5B769B0u,0x5B769D0u,0x5B769F0u,0x5B76A00u,0x5B76A10u}
#define DB67_ANIMATION_ALLOCATOR 0xEC427A8u
#define DB67_ANIMATION_ALLOCATOR_VT 0xC3B5BF8u
#endif
enum Db67AnimationPhase {DB67_ANIMATION_INITIAL=0,DB67_ANIMATION_RELEASE=1};
enum Db67AnimationReason {
    DB67_ANIMATION_READY=0,DB67_ANIMATION_ARGUMENT,DB67_ANIMATION_UNREADABLE,
    DB67_ANIMATION_BOUNDS,DB67_ANIMATION_IDENTITY,DB67_ANIMATION_SOURCE_CHANGED,
    DB67_ANIMATION_CALLBACK,DB67_ANIMATION_STATE,DB67_ANIMATION_QUEUE,
    DB67_ANIMATION_ALIAS,DB67_ANIMATION_CHANGED,DB67_ANIMATION_BUDGET
};
typedef struct Db67AnimationTarget {uintptr_t image_base,button,context,parent;unsigned entry_id;} Db67AnimationTarget;
typedef struct Db67AnimationCallback {uintptr_t entry,callable,owner,statement;} Db67AnimationCallback;
typedef struct Db67AnimationRecord {
    uintptr_t address;int32_t index;Db67NativeVector start,stop;
    uintptr_t start_allocator;uint32_t start_iterator,start_end,stop_iterator,stop_end,policy,field28c;
    unsigned char name_tag,flags290;Db67AnimationCallback callback;
} Db67AnimationRecord;
typedef struct Db67AnimationSource {
    unsigned tag;Db67AnimationTarget target;uintptr_t cache,widget_array,slot,record_array;
    Db67AnimationRecord record[2];
} Db67AnimationSource;
typedef struct Db67AnimationQueue {Db67NativeVector vector;int32_t index[DB67_ANIMATION_MAX_LIST];unsigned stop_matches;} Db67AnimationQueue;
typedef struct Db67AnimationResult {
    Db67AnimationSource source;Db67NativeVector widgets,records;
    Db67AnimationQueue queues[6]; /* E0,F8,110,128,140,158 */
    unsigned phase;uint32_t cache_guard,reader_lock,owner_flags,parent_flags;
    unsigned char active[2],queued[2];
    uintptr_t queue_allocator,clone_row,clone_allocator;Db67NativeVector clone_list;
    Db67AnimationCallback clone;
} Db67AnimationResult;
/* db67_animation_check(ops,target,phase,expected_source,out).
 * RELEASE requires the source proof from this request's INITIAL validation.
 * INITIAL can also compare an existing proof before the actual press.
 * Mutable active/queued/queue addresses/counts are not source identity.
 * Both phases use fresh bounds, no target hits in F8/110/E0, only STOP hits
 * in primitive128/140 and at most one last STOP batch158 with exact copy.
 * The getter never copies a live queue or writes to the game. Failure zeros
 * all output; inputs/output must not alias. READY is only this local input
 * contract, never GUI state, whole-event success, callback execution or ACK.
 */
#endif
