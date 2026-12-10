#ifndef EU5ACCESS_DB67_PROPAGATION_METADATA_H
#define EU5ACCESS_DB67_PROPAGATION_METADATA_H
#include "db67_native_preflight.h"
/* DB67-only, read-only proof of the two public propagation graph shapes.
 * Caller owns exact EXE, live public role binding, state, HWND/thread and TTL.
 * This API never calls an engine function and never admits an action.
 * Owner: build/reports/compat-state-propagation-20261111.md. */
#define DB67_PROPAGATION_ANCESTORS 7u
#define DB67_PROPAGATION_RANGES 96u
enum Db67PropagationReason {
    DB67_PROPAGATION_OBSERVED=0,DB67_PROPAGATION_ARGUMENT,DB67_PROPAGATION_UNREADABLE,
    DB67_PROPAGATION_IDENTITY,DB67_PROPAGATION_SHAPE,DB67_PROPAGATION_CHANGED,
    DB67_PROPAGATION_BUDGET
};
typedef struct Db67PropagationTarget {
    uintptr_t image_base,button,textbox,inner,context;
    uintptr_t ancestors[DB67_PROPAGATION_ANCESTORS]; /* immediate parent -> root */
    unsigned entry_id; /* exactly menu Credits8 or outer Back16 */
} Db67PropagationTarget;
typedef struct Db67PropagationNode {
    uintptr_t address,vtable,parent,context,children;int32_t capacity,count;
} Db67PropagationNode;
typedef struct Db67PropagationButton {
    uintptr_t method240;unsigned char state8f0,propagate8f8,receive8f9;
} Db67PropagationButton;
typedef struct Db67PropagationMetadata {
    Db67PropagationTarget binding;
    Db67PropagationNode button,textbox,inner,ancestors[DB67_PROPAGATION_ANCESTORS];
    Db67PropagationButton outer_state,inner_state;
    uintptr_t child[2];unsigned direct_child_count;
} Db67PropagationMetadata;
/* db67_propagation_check(ops,target,out): final reverse+forward validation;
 * failure zeros the whole output. Inputs/out must not alias. Returned metadata
 * closes only A0B9BB0/A0B3930 kind0 path. No visibility, enabled, animation,
 * native callback or action approval follows. The seven exact ancestors are
 * proven non-PushButton by pinned PE RTTI; their siblings are never read.
 * Textbox and inner Button must have no children. No names/text/model fields. */
#endif