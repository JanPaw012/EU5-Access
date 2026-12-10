#ifndef EU5ACCESS_DB67_MODE_H
#define EU5ACCESS_DB67_MODE_H
#include <stdint.h>
#include <stddef.h>
/* Isolated future-stage adapter, not executable/profile admission.
 * Source contract: build/reports/compat-mode-contract-20261111.md.
 * All addresses come from an internal, freshly validated binding. No IPC API
 * accepts this structure. No default native operations are supplied here.
 */
#define DB67_MODE_MAX_DESCRIPTORS 16u
#ifndef DB67_MODE_IMAGE_SIZE
#define DB67_MODE_IMAGE_SIZE 0x10562000u
#endif
#ifndef DB67_MODE_CURRENT_GUI_RVA
#define DB67_MODE_CURRENT_GUI_RVA 0x5AB76E0u
#define DB67_MODE_INPUT_MASK_RVA 0x47ADA40u
#endif
#ifndef DB67_MODE_INPUT_ROOT_RVA
#define DB67_MODE_INPUT_ROOT_RVA 0xFABFF30u
#endif
#ifndef DB67_MODE_GLOBAL_BLOCK_RVA
#define DB67_MODE_GLOBAL_BLOCK_RVA 0xFBA39D0u
#endif
#ifndef DB67_MODE_TLS_INDEX_RVA
#define DB67_MODE_TLS_INDEX_RVA 0xFA490B8u
#define DB67_MODE_REGISTRY_RVA 0xFB86328u
#endif
#ifndef DB67_MODE_ACTION_VTABLE_RVA
#define DB67_MODE_ACTION_VTABLE_RVA 0xCCEE658u
#define DB67_MODE_POSSIBLE_RVA 0x7341C10u
#define DB67_MODE_VALID_RVA 0x7341C30u
#endif
#define DB67_MODE_BUTTON_MANAGER_OFFSET 0x9F8u
#define DB67_MODE_DESCRIPTOR_POINTER_OFFSET 0xA00u
#define DB67_MODE_DESCRIPTOR_COUNT_OFFSET 0xA0Cu
#define DB67_MODE_DESCRIPTOR_STRIDE 0x270u
/* No value means runtime admission. The stage supplies STATIC_TAG0 only after
 * the particular public role's complete bounded descriptor family is proved.
 */
enum Db67ModeFamily { DB67_MODE_UNCONFIRMED=0, DB67_MODE_STATIC_TAG0=1 };
enum Db67ModeStatus { DB67_MODE_REFUSED=0, DB67_MODE_COMPLETE=1, DB67_MODE_FAULT=2 };
enum Db67ModeReason {
    DB67_MODE_REASON_NONE=0, DB67_MODE_ARGUMENT, DB67_MODE_FAMILY_UNCONFIRMED,
    DB67_MODE_WRONG_ACTOR, DB67_MODE_UNREADABLE, DB67_MODE_TLS_UNREADY,
    DB67_MODE_TLS_CHANGED, DB67_MODE_BINDING_INVALID, DB67_MODE_BINDING_CHANGED,
    DB67_MODE_DESCRIPTOR_INVALID, DB67_MODE_DESCRIPTOR_UNSUPPORTED,
    DB67_MODE_NO_CURRENT_GUI, DB67_MODE_INPUT_INVALID, DB67_MODE_GLOBAL_BLOCKED,
    DB67_MODE_MODEL_ABSENT, DB67_MODE_PREDICATE_FALSE, DB67_MODE_NATIVE_FAILURE,
    DB67_MODE_CURRENT_GUI_CHANGED, DB67_MODE_INPUT_UNREADY, DB67_MODE_INPUT_CHANGED
};
typedef struct Db67ModeTarget {
    uintptr_t image_base,button,manager,single_model,confirm_model;
    uintptr_t actor_window;
    uint32_t actor_thread,entry_id;
    unsigned credits_back,family;
} Db67ModeTarget;
typedef struct Db67ModeResult {
    unsigned status,reason,enabled,native_calls,predicate_calls;
} Db67ModeResult;
typedef struct Db67ModeInput {
    uintptr_t root,backend,vtable,method[3]; /* slots20,30,28 in native order */
} Db67ModeInput;
typedef struct Db67ModeOps {
    void *opaque;
    /* Safe bounded read. Return0 on any incomplete read. */
    int (*read)(void *,uintptr_t,void *,size_t);
    /* Fresh session/ticket or physical origin, HWND, pause/deadline proof.
     * Must also report the actual current thread id and its own TEB, not the
     * worker's saved TEB. Never initializes/changes TLS or window focus. */
    int (*actor)(void *,const Db67ModeTarget *,uint32_t *,uintptr_t *);
    /* Mandatory provider proof of the specific approved backend family and
     * method identities. Read-only metadata, no native calls, init or input.
     * Nonnull pointers alone are insufficient. No default approval exists. */
    int (*input_approved)(void *,const Db67ModeTarget *,const Db67ModeInput *);
    /* These providers must contain faults and return0 on an exception/fault.
     * The adapter chooses the exact fixed target addresses. Providers neither
     * retry nor translate false AL to success. No callbacks occur on bad TLS.
     * Callbacks model native ABI; values themselves are never logged here. */
    int (*current_gui)(void *,uintptr_t,uintptr_t *);
    int (*input_mask)(void *,uintptr_t,uint32_t *);
    int (*predicate)(void *,uintptr_t,uintptr_t,uint32_t [4],unsigned char *);
} Db67ModeOps;
/* Implementation in db67_mode.inc:
 * static Db67ModeResult db67_mode_check(const Db67ModeOps *,
 *     const Db67ModeTarget *, unsigned primary, unsigned kind);
 * Result enabled is1 only with COMPLETE/NONE and both true native predicates.
 */
#endif
