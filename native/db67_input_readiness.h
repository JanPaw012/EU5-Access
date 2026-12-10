#ifndef EU5ACCESS_DB67_INPUT_READINESS_H
#define EU5ACCESS_DB67_INPUT_READINESS_H
#include "db67_mode.h"
/* Research-only implementation of the read-only input_approved proof.
 * Requires the caller's verified DB67 image/session and current actor proof.
 * Does not verify an EXE hash, initialize SDL, call native functions, inspect
 * keyboard state, or admit the image/action. No production integration.
 * Evidence: build/reports/compat-input-context-20261111.md.
 */
#ifndef DB67_INPUT_VTABLE_RVA
#define DB67_INPUT_VTABLE_RVA 0xC45DE38u
#define DB67_INPUT_KEY_METHOD_RVA 0xBEDA10u
#define DB67_INPUT_SHIFT_METHOD_RVA 0xBEDA90u
#define DB67_INPUT_CTRL_METHOD_RVA 0xBEDAD0u
#define DB67_INPUT_ALT_METHOD_RVA 0xBEDB50u
#define DB67_INPUT_STATE_DISPATCH_RVA 0xEBFD5B0u
#define DB67_INPUT_INDEX_DISPATCH_RVA 0xEBFD5D0u
#define DB67_INPUT_STATE_TARGET_RVA 0xB0AF440u
#define DB67_INPUT_INDEX_TARGET_RVA 0xB0AF500u
#define DB67_INPUT_INITIALIZED_RVA 0xFA3FD78u
#endif

enum Db67InputReadinessReason {
    DB67_INPUT_READY=0, DB67_INPUT_ARGUMENT, DB67_INPUT_UNREADABLE,
    DB67_INPUT_BINDING_MISMATCH, DB67_INPUT_WRONG_BACKEND,
    DB67_INPUT_WRONG_METHOD, DB67_INPUT_NOT_INITIALIZED,
    DB67_INPUT_WRONG_DISPATCH, DB67_INPUT_CHANGED
};
typedef struct Db67InputReadOps {
    void *opaque;
    /* Safe, bounded, complete read only. Return 0 after any partial read.
     * Provider contains faults. The module never dereferences a game pointer. */
    int (*read)(void *,uintptr_t,void *,size_t);
} Db67InputReadOps;
typedef struct Db67InputReadiness {
    Db67ModeInput binding;
    uintptr_t key_method,dispatch[2];
    uint32_t initialized;
} Db67InputReadiness;
/* db67_input_readiness_check(ops,target,expected,out), in the .inc:
 * returns READY only after two matching snapshots and a full final snapshot.
 * All output bytes are zero on refusal. An input_approved provider may return
 * (check(...) == DB67_INPUT_READY); it must retain all caller provenance/actor
 * gates. Inputs/out are caller-owned and must not alias or change during check.
 * This is bounded observation, not synchronization of the game's memory.
 */
#endif
