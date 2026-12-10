#ifndef EU5ACCESS_DB67_STAGE_H
#define EU5ACCESS_DB67_STAGE_H
#include "db67_animation_contract.h"
/* Include after the shared Core compiled with READONLY_RESEARCH. This stage
 * has its own worker, key hook and actor; old navigation/action receivers are
 * unreachable. Types contain only public menu/Back identity and metadata.
 * No IPC message accepts an address, target, key tick or this structure. */
#define S67_CHAIN_LIMIT 32u
#define S67_REQUEST_TTL_MS 2000u
#define S67_ACK_TTL_MS 2500u
#define S67_PHYSICAL_TTL_MS 300u
#define S67_PHYSICAL_TOTAL_MS 800u
#define S67_CORE_BUILD "DB67-stage-tester-v2-20261112"
enum S67Origin {S67_ORIGIN_NONE=0,S67_ORIGIN_PHYSICAL=1,S67_ORIGIN_DIAGNOSTIC=2};
enum S67Operation {S67_OPERATION_NONE=0,S67_OPEN_CREDITS=8,S67_BACK_CREDITS=16,
    S67_OPEN_LOAD=2,S67_OPEN_ACHIEVEMENTS=6,S67_OPEN_SETTINGS=7,
    S67_CLOSE_CLEAN_SETTINGS=32,S67_SETTINGS_TAB=33,
    S67_SETTINGS_RESTORE=34,S67_SETTINGS_SAVE=35,S67_SETTINGS_CHECKBOX=36,
    S67_ACHIEVEMENT_FILTER=37,S67_FRONTEND_BACK=38,S67_ACHIEVEMENT_CLOSE=39,
    S67_WIDGET_GROUP=40,S67_WIDGET_SAVE_GROUP=41,S67_WIDGET_SCENARIO=42,S67_WIDGET_OUTDATED=43,
    S67_WIDGET_VALUE_PREV=44,S67_WIDGET_VALUE_NEXT=45};
#ifdef EU5ACCESS_5D52_MENU_REPAIR
static BOOL s67_menu_open_action(unsigned id){
    return id==S67_OPEN_LOAD || id==S67_OPEN_ACHIEVEMENTS || id==S67_OPEN_SETTINGS;
}
#endif
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
static BOOL s67_widget_value_action(unsigned operation){
    return operation==S67_WIDGET_VALUE_PREV || operation==S67_WIDGET_VALUE_NEXT;
}
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
static BOOL s67_settings_action(unsigned operation) {
    return operation==S67_CLOSE_CLEAN_SETTINGS || operation==S67_SETTINGS_TAB
#ifdef EU5ACCESS_5D52_MENU_REPAIR
        || s67_menu_open_action(operation)
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        || operation==S67_SETTINGS_RESTORE || operation==S67_SETTINGS_SAVE || operation==S67_SETTINGS_CHECKBOX ||
           operation==S67_ACHIEVEMENT_FILTER || operation==S67_FRONTEND_BACK || operation==S67_ACHIEVEMENT_CLOSE
#endif
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        || (operation>=S67_WIDGET_GROUP && operation<=S67_WIDGET_OUTDATED) || s67_widget_value_action(operation)
#endif
        ;
}
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
static BOOL s67_settings_unmanaged(unsigned operation) {
    return operation==S67_SETTINGS_SAVE || operation==S67_SETTINGS_CHECKBOX
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        || operation==S67_WIDGET_GROUP || operation==S67_WIDGET_OUTDATED || s67_widget_value_action(operation)
#endif
        ;
}
#endif
#endif
enum S67Visibility {S67_ABSENT=0,S67_HIDDEN=1,S67_SHOWN=2,S67_UNRESOLVED=3};
typedef struct S67SurfaceNode {
    uintptr_t address,parent,context,root;
    uint32_t flags;float alpha[2];unsigned state;
} S67SurfaceNode;
typedef struct S67Surface {S67SurfaceNode view,document;} S67Surface;
typedef struct S67Snapshot {
    Menu menu;WCHAR labels[MENU_COUNT][64];S67Surface surface;
    unsigned menu_context; /* unchanged read_menu result; never action readiness */
} S67Snapshot;
typedef struct S67Target {
    unsigned entry_id;
    uintptr_t button,textbox,inner,context,root,special,manager,single,confirm;
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    uintptr_t callback,expression,page,previous_page;
    unsigned page_index;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    uintptr_t setting;
    unsigned value_before,context_type;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    uintptr_t previous_value;
    unsigned argument_type,expected_value;
#endif
#endif
#endif
    Link chain[S67_CHAIN_LIMIT];unsigned depth;
    WCHAR label[64];
} S67Target;
typedef struct S67Request {
    unsigned origin,operation,serial,diagnostic_serial;
    uint64_t ticket,diagnostic_session;
    LONG generation;DWORD accepted,key_tick;
    HWND window;DWORD thread;
    Menu menu;S67Surface before;S67Target target;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    FILETIME settings_write_before;
#endif
} S67Request;
enum S67ActorState {S67_ACTOR_NONE=0,S67_ACTOR_REFUSED=1,S67_ACTOR_COMPLETED=2,
    S67_ACTOR_FAULT=3,S67_ACTOR_TIMEOUT=4,S67_ACTOR_CANCELLED=5};
typedef struct S67ActorResult {
    unsigned serial,state,native_phase; /* 0 none,1 press entered,2 release entered */
    uint64_t ticket;BOOL dispatched;DWORD finished;const char *reason;
} S67ActorResult;
/* Reader owner: db67_stage_reader.inc. Discovery is bounded metadata plus
 * public captions1..9; no ID0/account/news text. Existing read_menu542F is
 * called unchanged with the compile-time DB67 research values. */
static BOOL s67_discover(S67Snapshot *out);
static Context s67_read_menu(const Menu *menu,WCHAR labels[MENU_COUNT][64]);
static BOOL s67_surface_read(const Menu *menu,S67Surface *out);
static BOOL s67_surface_same_identity(const S67Surface *a,const S67Surface *b);
static BOOL s67_prepare_target(const S67Snapshot *snapshot,unsigned operation,S67Target *out);
/* Fresh full state/identity comparison to request->target, no native calls. */
static BOOL s67_target_current(const S67Request *request,S67Target *out);
/* Worker owner: db67_stage_worker.inc. Resident ticket+origin+session+pause+
 * deadline proof; after_dispatch is only for ACK/cancellation, never a route
 * to re-execute. Physical origin requires actual key_tick; diagnostic has0. */
static BOOL s67_request_fresh(const S67Request *request,BOOL after_dispatch);
/* Actor owner: db67_stage_actor.inc. Exactly one pending request and one worker
 * consumer. Result COMPLETED/native_phase2 is dispatch evidence only. GUI ACK
 * of both Credits surfaces is performed independently by the worker. */
static BOOL s67_actor_post(HMODULE self,const S67Request *request);
static BOOL s67_actor_poll(S67ActorResult *out);
static BOOL s67_actor_pending(void);
static void s67_actor_stop(void);
#endif
