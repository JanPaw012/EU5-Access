/* Synthetic object graph. No EU5 launch, hook installation, input injection or NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
/* Substitute only the fixed root-table read. All object/model/identity reads
 * below still use real RPM of our own synthetic storage. Production code and
 * discover_context itself are unchanged by this test-only boundary. */
static unsigned char navigation_root_table[16u*16u];
static BOOL navigation_root_table_enabled;
static unsigned navigation_root_table_reads,navigation_root_table_mutate_after;
static uintptr_t navigation_wait_mutation;
static BOOL navigation_read_process_memory(HANDLE process,LPCVOID address,LPVOID out,
                                           SIZE_T length,SIZE_T *got) {
    if(navigation_root_table_enabled && process==GetCurrentProcess() &&
       (uintptr_t)address==(uintptr_t)GetModuleHandleW(NULL)+0x75DE0A8u &&
       length==sizeof(navigation_root_table)) {
        memcpy(out,navigation_root_table,length);if(got)*got=length;
        ++navigation_root_table_reads;
        if(navigation_root_table_reads==navigation_root_table_mutate_after)
            navigation_root_table[24]=0; /* Change after the first returned snapshot. */
        return TRUE;
    }
    BOOL okay=ReadProcessMemory(process,address,out,length,got);
    if(okay && navigation_wait_mutation==(uintptr_t)address && length==4u) {
        *(uint32_t *)navigation_wait_mutation=0;navigation_wait_mutation=0;
    }
    return okay;
}
#define ReadProcessMemory navigation_read_process_memory
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
/* Only the metadata boundary is synthetic. Route selection and both complete
 * thread/session witnesses are the production implementations. */
#define TT_ROUTE_BASE ((uintptr_t)0x140000000ULL)
#define TT_ROUTE_TEB ((uintptr_t)0x30000000u)
#define TT_ROUTE_TLS_ARRAY ((uintptr_t)0x31000000u)
#define TT_ROUTE_TLS_BLOCK ((uintptr_t)0x32000000u)
#define TT_ROUTE_CONTEXT ((uintptr_t)0x33000000u)
#define TT_ROUTE_APP ((uintptr_t)0x34000000u)
#define TT_ROUTE_IDLER ((uintptr_t)0x35000000u)
#define TT_ROUTE_LOGIC ((uintptr_t)0x36000000u)
#define TT_ROUTE_GFX ((uintptr_t)0x37000000u)
#define TT_ROUTE_HANDLER ((uintptr_t)0x38000000u)
#define TT_ROUTE_LOBBY ((uintptr_t)0x39000000u)
#define TT_ROUTE_OWNER ((uintptr_t)0x3A000000u)
typedef struct TtRouteCell {uintptr_t at;uint64_t value;size_t size;} TtRouteCell;
typedef struct TtRouteFixture {
    TtRouteCell cell[48];unsigned count,reads,source_calls;
    uint32_t thread;BOOL loading;TtoOps ops;TtoTarget target;
} TtRouteFixture;
static TtRouteFixture tt_route;
static void tt_route_set(uintptr_t at,size_t size,uint64_t value) {
    for(unsigned i=0;i<tt_route.count;++i)if(tt_route.cell[i].at==at) {
        tt_route.cell[i].size=size;tt_route.cell[i].value=value;return;
    }
    if(tt_route.count>=48u) {fprintf(stderr,"Route fixture overflow\n");exit(1);}
    tt_route.cell[tt_route.count++]=(TtRouteCell){at,value,size};
}
static int tt_route_read(void *opaque,uintptr_t at,void *out,size_t size) {
    TtRouteFixture *f=opaque;++f->reads;
    for(unsigned i=0;i<f->count;++i)if(f->cell[i].at==at && f->cell[i].size==size) {
        memcpy(out,&f->cell[i].value,size);return 1;
    }
    return 0;
}
static uint32_t tt_route_thread(void *opaque) {return ((TtRouteFixture *)opaque)->thread;}
static uintptr_t tt_route_teb(void *opaque) {(void)opaque;return TT_ROUTE_TEB;}
static int tt_route_source(void *opaque,const TtoTarget *target) {
    TtRouteFixture *f=opaque;++f->source_calls;
    return !f->loading && tto_target_same(target,&f->target);
}
static void tt_route_setup(BOOL lobby) {
    ZeroMemory(&tt_route,sizeof(tt_route));tt_route.thread=77;
    tt_route.target=(TtoTarget){TT_ROUTE_BASE,TT_ROUTE_CONTEXT,77};
    tt_route.ops=(TtoOps){tt_route_read,tt_route_thread,tt_route_teb,tt_route_source,&tt_route};
    tt_route_set(TT_ROUTE_TEB+0x58u,8,TT_ROUTE_TLS_ARRAY);
    tt_route_set(TT_ROUTE_TLS_ARRAY,8,TT_ROUTE_TLS_BLOCK);
    tt_route_set(TT_ROUTE_TLS_BLOCK+0x49E0u,4,1);tt_route_set(TT_ROUTE_TLS_BLOCK+0x49ACu,1,1);
    tt_route_set(TT_ROUTE_TLS_BLOCK+0x49ADu,1,0);tt_route_set(TT_ROUTE_TLS_BLOCK+0x4A28u,4,1);
    tt_route_set(TT_ROUTE_TLS_BLOCK+0x47A8u,4,0);
    tt_route_set(TT_ROUTE_BASE+0x75DE0A8u,8,TT_ROUTE_CONTEXT);tt_route_set(TT_ROUTE_BASE+0x75DE0B0u,1,1);
    tt_route_set(TT_ROUTE_BASE+0x8382498u,8,TT_ROUTE_APP);
    tt_route_set(TT_ROUTE_APP,8,TT_ROUTE_BASE+0x62914B0u);
    tt_route_set(TT_ROUTE_BASE+0x62914F8u,8,TT_ROUTE_BASE+0x4072D60u);
    tt_route_set(TT_ROUTE_BASE+0x6291528u,8,TT_ROUTE_BASE+0x2C41AD0u);
    /* Keep this cell readable in both fixtures: MAP on FrontEnd must refuse
     * its different idler, rather than fail on missing synthetic storage. */
    tt_route_set(TT_ROUTE_APP+0x4B8u,4,4);
    tt_route_set(TT_ROUTE_APP+0x1A0u,8,TT_ROUTE_IDLER);
    tt_route_set(TT_ROUTE_BASE+0x83823E0u,8,TT_ROUTE_IDLER);
    tt_route_set(TT_ROUTE_IDLER+0x10u,8,TT_ROUTE_GFX);
    if(lobby) {
        tt_route_set(TT_ROUTE_IDLER,8,TT_ROUTE_BASE+0x62DBCF0u);
        tt_route_set(TT_ROUTE_IDLER+8u,8,TT_ROUTE_LOGIC);
        tt_route_set(TT_ROUTE_LOGIC,8,TT_ROUTE_BASE+0x669D440u);
        tt_route_set(TT_ROUTE_GFX,8,TT_ROUTE_BASE+0x62DEFB8u);
        tt_route_set(TT_ROUTE_GFX+0x70u,8,TT_ROUTE_HANDLER+0x40u);
        tt_route_set(TT_ROUTE_HANDLER,8,TT_ROUTE_BASE+0x62D21D8u);
        tt_route_set(TT_ROUTE_HANDLER+0x40u,8,TT_ROUTE_BASE+0x62EB0D0u);
        tt_route_set(TT_ROUTE_HANDLER+8u,4,1);tt_route_set(TT_ROUTE_HANDLER+0x10u,8,TT_ROUTE_LOBBY);
        tt_route_set(TT_ROUTE_LOBBY,8,TT_ROUTE_BASE+0x647BAA0u);
        tt_route_set(TT_ROUTE_LOBBY+0x10u,8,TT_ROUTE_BASE+0x647C570u);
        tt_route_set(TT_ROUTE_LOBBY+0x60u,8,TT_ROUTE_HANDLER);
        tt_route_set(TT_ROUTE_LOBBY+0x28u,8,TT_ROUTE_OWNER);
        tt_route_set(TT_ROUTE_OWNER+0xE0u,8,TT_ROUTE_CONTEXT);
    } else {
        tt_route_set(TT_ROUTE_IDLER,8,TT_ROUTE_BASE+0x62BD958u);
        tt_route_set(TT_ROUTE_GFX,8,TT_ROUTE_BASE+0x6329780u);
        tt_route_set(TT_ROUTE_BASE+0x63297A0u,8,TT_ROUTE_BASE+0xEF92F0u);
        tt_route_set(TT_ROUTE_GFX+0x10u,8,TT_ROUTE_HANDLER);
        tt_route_set(TT_ROUTE_HANDLER,8,TT_ROUTE_BASE+0x63289E8u);
        tt_route_set(TT_ROUTE_HANDLER+0x60u,8,TT_ROUTE_BASE+0x6328858u);
        tt_route_set(TT_ROUTE_BASE+0x6328890u,8,TT_ROUTE_BASE+0xEF9050u);
    }
}
static void test_tooltip_route_owner(void) {
    tt_route_setup(TRUE);
    CHECK(ttn_route_owner(&tt_route.ops,&tt_route.target,TTA_MAP) &&
        tt_route.reads==64u && tt_route.source_calls==4u);
    CHECK(!ttn_route_owner(&tt_route.ops,&tt_route.target,TTA_MENU));
    CHECK(!ttn_route_owner(&tt_route.ops,&tt_route.target,TTA_SETTINGS));
    tt_route_setup(FALSE);
    CHECK(ttn_route_owner(&tt_route.ops,&tt_route.target,TTA_MENU) &&
        tt_route.reads==46u && tt_route.source_calls==4u);
    tt_route_setup(FALSE);
    CHECK(ttn_route_owner(&tt_route.ops,&tt_route.target,TTA_SETTINGS) &&
        tt_route.reads==46u && tt_route.source_calls==4u);
    CHECK(!ttn_route_owner(&tt_route.ops,&tt_route.target,TTA_MAP));
    static const unsigned kinds[]={TTA_MAP,TTA_MENU,TTA_SETTINGS};
    for(unsigned i=0;i<3u;++i) {
        tt_route_setup(kinds[i]==TTA_MAP);tt_route.thread=78;
        CHECK(!ttn_route_owner(&tt_route.ops,&tt_route.target,kinds[i]) &&
            !tt_route.reads && !tt_route.source_calls);
        /* Loading is refused by the mandatory source predicate, before any
         * session read. No unmeasured Loading vtable is invented here. */
        tt_route_setup(kinds[i]==TTA_MAP);tt_route.loading=TRUE;
        CHECK(!ttn_route_owner(&tt_route.ops,&tt_route.target,kinds[i]) &&
            !tt_route.reads && tt_route.source_calls==1u);
    }
    tt_route_setup(TRUE);
    CHECK(!ttn_route_owner(&tt_route.ops,&tt_route.target,TTA_NONE) &&
        !tt_route.reads && !tt_route.source_calls);
    CHECK(!ttn_route_owner(&tt_route.ops,&tt_route.target,~0u) &&
        !tt_route.reads && !tt_route.source_calls);
    tt_route_setup(TRUE);tt_route_set(TT_ROUTE_HANDLER+8u,4,0);
    CHECK(!ttn_route_owner(&tt_route.ops,&tt_route.target,TTA_MAP));
    tt_route_setup(TRUE);tt_route_set(TT_ROUTE_HANDLER+8u,4,2);
    CHECK(!ttn_route_owner(&tt_route.ops,&tt_route.target,TTA_MAP));

    /* No game callback: the existing resident slot exercises only tnp_begin
     * and route pinning. Busy cannot redirect a late callback/cleanup. */
    BOOL empty=TRUE;
    for(unsigned i=0;i<TTN_CONTEXT_LIMIT;++i)
        if(ttn_runtime[i].context || ttn_runtime[i].transaction)empty=FALSE;
    CHECK(empty && !InterlockedCompareExchange(&ttn_native_disabled,0,0));
    CHECK(!ttn_acquire(TT_ROUTE_CONTEXT,TTA_NONE) && !ttn_runtime[0].context &&
        !ttn_runtime[0].transaction);
    TnpTxn *txn=calloc(1,sizeof(*txn));CHECK(txn!=NULL);
    TtnRuntime *runtime=&ttn_runtime[0];runtime->context=TT_ROUTE_CONTEXT;
    runtime->transaction=txn;runtime->origin_kind=TTA_MENU;runtime->maintenance=2u;
    runtime->maintenance_add_confirmed=TRUE;
    txn->phase=TNP_WAIT_WITNESS;txn->started=TRUE;
    CHECK(!ttn_acquire(TT_ROUTE_CONTEXT,TTA_MAP) && runtime->origin_kind==TTA_MENU &&
        runtime->transaction==txn && runtime->context==TT_ROUTE_CONTEXT && runtime->maintenance==2u);
    txn->phase=TNP_START;txn->started=FALSE;
    unsigned saved_origin_kind=tt_access.origin_kind;tt_access.origin_kind=TTA_MAP;
    CHECK(ttn_acquire(TT_ROUTE_CONTEXT,TTA_MAP)==runtime && runtime->origin_kind==TTA_MAP &&
        runtime->transaction==txn && runtime->maintenance==2u);
    CHECK(txn->read_ops.read_boundary==tta_read_boundary && txn->read_ops.read_once_boundary==tta_read_once_boundary);
    tt_access.origin_kind=TTA_SETTINGS;
    CHECK(ttn_acquire(TT_ROUTE_CONTEXT,TTA_SETTINGS)==runtime && !txn->read_ops.read_boundary && !txn->read_ops.read_once_boundary);
    tt_access.origin_kind=saved_origin_kind;
    SecureZeroMemory(txn,sizeof(*txn));free(txn);ZeroMemory(runtime,sizeof(*runtime));
}
/* Exercise the actual outer controller barrier: keys owned by a tooltip
 * must not leak to the source view after Escape or pending cancellation. */
static BOOL tt_navigation_validate(const TtToken *token,void *unused) {(void)unused;return token->value[1]!=0;}
static BOOL tt_navigation_speak(const WCHAR *text,BOOL interrupt,void *unused) {(void)text;(void)interrupt;(void)unused;return TRUE;}
static TtResult tt_navigation_return(const TtOrigin *origin,void *unused) {(void)origin;(void)unused;return TT_OK;}
static TtResult tt_navigation_root(const TtUiTicket *ticket,void *unused) {(void)ticket;(void)unused;return TT_PENDING;}
static void test_tooltip_alt_observation(void) {
    KBDLLHOOKSTRUCT key={0};key.vkCode=VK_LMENU;key.scanCode=0x38;
    tt_input_observe_alt(&key,TRUE,FALSE,FALSE);
    CHECK(tt_left_alt_physical==TT_ALT_DOWN);
    tt_input_observe_alt(&key,FALSE,TRUE,FALSE);
    CHECK(tt_left_alt_physical==TT_ALT_RELEASED);
    tt_input_observe_alt(&key,TRUE,FALSE,TRUE);
    CHECK(tt_left_alt_physical==TT_ALT_UNKNOWN);
    tt_input_observe_alt(&key,TRUE,FALSE,FALSE);
    key.flags=LLKHF_INJECTED;tt_input_observe_alt(&key,FALSE,TRUE,FALSE);
    CHECK(tt_left_alt_physical==TT_ALT_UNKNOWN);
    key.flags=LLKHF_LOWER_IL_INJECTED;tt_input_observe_alt(&key,TRUE,FALSE,FALSE);
    CHECK(tt_left_alt_physical==TT_ALT_UNKNOWN);
    key.flags=LLKHF_EXTENDED;tt_input_observe_alt(&key,TRUE,FALSE,FALSE);
    CHECK(tt_left_alt_physical==TT_ALT_UNKNOWN);
    key.flags=0;key.vkCode=VK_RMENU;tt_input_observe_alt(&key,TRUE,FALSE,FALSE);
    CHECK(tt_left_alt_physical==TT_ALT_UNKNOWN);
    key.vkCode=VK_LMENU;key.scanCode=0;tt_input_observe_alt(&key,TRUE,FALSE,FALSE);
    CHECK(tt_left_alt_physical==TT_ALT_UNKNOWN);
    key.scanCode=0x38;tt_input_observe_alt(&key,FALSE,TRUE,FALSE);
    key.vkCode=TT_KEY_VK_T;tt_input_observe_alt(&key,TRUE,FALSE,FALSE);
    CHECK(tt_left_alt_physical==TT_ALT_RELEASED); /* Unrelated events cannot renew provenance. */
    TtKeyGate gate={1,1,TT_KEY_BINDINGS_FREE,1000,3,0x1234,0x5678};
    TtKeyModifiers modifiers={TT_ALT_DOWN,0,0,0,0};
    CHECK(tt_key_allowed(&gate,0x1234,TRUE,1000,3,FALSE,&modifiers));
    modifiers.left_alt=TT_ALT_RELEASED;
    CHECK(!tt_key_allowed(&gate,0x1234,TRUE,1000,3,FALSE,&modifiers));
    modifiers.left_alt=TT_ALT_UNKNOWN;
    CHECK(!tt_key_allowed(&gate,0x1234,TRUE,1000,3,FALSE,&modifiers));

    /* Exercise the production hook branch; no hook is installed and no
     * events are injected. Alt itself always forwards, including its up. */
    ZeroMemory(&si_capture,sizeof(si_capture));input_ready=FALSE;input_credits_mode=0;
    tt_input_key.held=tt_input_key.owned=1;
    key.vkCode=VK_LMENU;key.flags=0;
    CHECK(keyboard_proc(HC_ACTION,WM_SYSKEYDOWN,(LPARAM)&key)==0 &&
          tt_left_alt_physical==TT_ALT_DOWN);
    CHECK(keyboard_proc(HC_ACTION,WM_SYSKEYUP,(LPARAM)&key)==0 &&
          tt_left_alt_physical==TT_ALT_RELEASED);
    key.flags=LLKHF_INJECTED;
    CHECK(keyboard_proc(HC_ACTION,WM_SYSKEYDOWN,(LPARAM)&key)==0 &&
          tt_left_alt_physical==TT_ALT_UNKNOWN);
    CHECK(keyboard_proc(HC_ACTION,WM_SYSKEYUP,(LPARAM)&key)==0 &&
          tt_left_alt_physical==TT_ALT_UNKNOWN);
    CHECK(tt_input_key.held && tt_input_key.owned && !si_capture.owned[VK_LMENU]);
    tt_input_key.held=tt_input_key.owned=0;
    InterlockedExchange(&tt_left_alt_physical,TT_ALT_UNKNOWN);
}
static void test_tooltip_unstable_classification(void) {
    TnpTxn *provider=calloc(1,sizeof(*provider));CHECK(provider!=NULL);
    provider->serial=97u;provider->phase=TNP_DONE;provider->failure_witness_result=TNF_LIST_CHANGED;
    CHECK(tta_provider_unstable(TT_TRANSPORT_COMPLETE,TTE_UNCONFIRMED,FALSE,provider,97u));
    CHECK(!tta_provider_unstable(TT_TRANSPORT_COMPLETE,TTE_UNCONFIRMED,TRUE,(TnpTxn *)(uintptr_t)1u,97u));
    CHECK(!tta_provider_unstable(TT_TRANSPORT_TIMEOUT,TTE_UNCONFIRMED,FALSE,(TnpTxn *)(uintptr_t)1u,97u));
    CHECK(!tta_provider_unstable(TT_TRANSPORT_COMPLETE,TTE_UNREADABLE,FALSE,(TnpTxn *)(uintptr_t)1u,97u));
    CHECK(!tta_provider_unstable(TT_TRANSPORT_COMPLETE,TTE_UNCONFIRMED,FALSE,NULL,97u));
    CHECK(!tta_provider_unstable(TT_TRANSPORT_COMPLETE,TTE_UNCONFIRMED,FALSE,provider,96u));
    provider->phase=TNP_WAIT_WITNESS;
    CHECK(!tta_provider_unstable(TT_TRANSPORT_COMPLETE,TTE_UNCONFIRMED,FALSE,provider,97u));
    provider->phase=TNP_DONE;provider->failure_witness_result=TNF_IDENTITY;
    CHECK(!tta_provider_unstable(TT_TRANSPORT_COMPLETE,TTE_UNCONFIRMED,FALSE,provider,97u));
    provider->failure_witness_result=TNF_UNSUPPORTED;
    CHECK(!tta_provider_unstable(TT_TRANSPORT_COMPLETE,TTE_UNCONFIRMED,FALSE,provider,97u));
    provider->failure_witness_result=TNF_THREAD;
    CHECK(tta_provider_unstable(TT_TRANSPORT_COMPLETE,TTE_UNCONFIRMED,FALSE,provider,97u));
    SecureZeroMemory(provider,sizeof(*provider));free(provider);
}
/* Actual readback helpers over owned memory. No registration, callback,
 * native Remove/Add, HWND, timer or game process is invoked here. */
static void test_tooltip_registered_callback_readback(void) {
    _Alignas(8) unsigned char entry[2][0x48]={{0}},functor[24]={0},vtable[24]={0},list[0x38]={0};
    TnfObserver *observer=calloc(1,sizeof(*observer));CHECK(observer!=NULL);
    uint64_t id=0x12348u,other=0x12350u;uintptr_t pointer=(uintptr_t)functor;
    memcpy(entry[0],&id,8u);memcpy(entry[0]+0x40u,&pointer,8u);
    pointer=(uintptr_t)vtable;memcpy(functor,&pointer,8u);
    TnfRoute route={(uintptr_t)vtable,tnf_function(1u)};
    memcpy(vtable+0x10u,&route.invoke,8u);
    pointer=tnf_function(0u);memcpy(functor+8u,&pointer,8u);
    pointer=(uintptr_t)&observer->callback[0];memcpy(functor+0x10u,&pointer,8u);
    CHECK(ttn_callback_current((uintptr_t)entry[0],id,0u,observer,&route));
    CHECK(!ttn_callback_current((uintptr_t)entry[0],other,0u,observer,&route));
    CHECK(!ttn_callback_current((uintptr_t)entry[0],id,1u,observer,&route));
    pointer=(uintptr_t)&observer->callback[1];memcpy(functor+0x10u,&pointer,8u);
    CHECK(!ttn_callback_current((uintptr_t)entry[0],id,0u,observer,&route));
    pointer=(uintptr_t)&observer->callback[0];memcpy(functor+0x10u,&pointer,8u);
    CHECK(!ttn_callback_current(0u,id,0u,observer,&route));
    uintptr_t found=0;BOOL last=FALSE;uint32_t count=1u,capacity=2u,pending=1u;
    pointer=(uintptr_t)entry;memcpy(list,&pointer,8u);memcpy(list+8u,&capacity,4u);memcpy(list+0xCu,&count,4u);
    CHECK(ttn_entry((uintptr_t)list,id,&found,&last) && found==(uintptr_t)entry[0] && last);
    count=2u;memcpy(list+0xCu,&count,4u);memcpy(entry[1],&other,8u);
    CHECK(ttn_entry((uintptr_t)list,id,&found,&last) && found==(uintptr_t)entry[0] && !last);
    memcpy(entry[1],&id,8u);CHECK(!ttn_entry((uintptr_t)list,id,&found,&last));
    memcpy(entry[1],&other,8u);memcpy(list+0x30u,&pending,4u);
    CHECK(!ttn_entry((uintptr_t)list,id,&found,&last));
    pending=0;memcpy(list+0x30u,&pending,4u);pending=1u;memcpy(list+0x1Cu,&pending,4u);
    CHECK(!ttn_entry((uintptr_t)list,id,&found,&last));
    SecureZeroMemory(observer,sizeof(*observer));free(observer);
}
static void test_tooltip_outer_barrier(void) {
    Menu menu={0};SettingsUi settings={0};MapUi map={0};
    /* Exercise the real hook branch without installing a hook or injecting
     * input. A previously owned physical release survives disabled capture. */
    KBDLLHOOKSTRUCT key={0};key.vkCode=TT_KEY_VK_T;key.scanCode=0x14;
    tt_input_key.held=tt_input_key.owned=1;si_capture.shield=TRUE;
    CHECK(keyboard_proc(HC_ACTION,WM_KEYUP,(LPARAM)&key)==1);
    CHECK(!tt_input_key.held && !tt_input_key.owned);si_capture.shield=FALSE;
    TtUiCallbacks callbacks={tt_navigation_validate,tt_navigation_root,NULL,tt_navigation_speak,tt_navigation_return};
    TtOrigin origin={{{0,1,0,0}},0,0};TtToken source={{1,1,0,0}};
    CHECK(!tt_access.initialized);
    CHECK(tt_ui_init(&tt_access.ui,&callbacks,NULL)==TT_OK);tt_access.initialized=TRUE;
    CHECK(tt_stack_open(tt_access.ui.stack,&origin,&source,L"Źródło",L"Pierwszy\nDrugi",15)==TT_OK);
    queue_count=2;queue[0]=NAV_BACK;queue[1]=NAV_ACTIVATE;
    queue_ticks[0]=queue_ticks[1]=GetTickCount();input_ready=TRUE;
    CHECK(tta_step(NULL,&menu,&settings,&map,-1,FALSE,NULL,0));
    CHECK(!tt_ui_active(&tt_access.ui) && !tt_ui_pending(&tt_access.ui) && !queue_count && !input_ready);
    CHECK(tt_access.ui.last.returned);
    CHECK(tt_ui_step(&tt_access.ui,TT_UI_OPEN)==TT_PENDING && tt_ui_pending(&tt_access.ui));
    queue_count=2;queue[0]=NAV_BACK;queue[1]=NAV_ACTIVATE;
    queue_ticks[0]=queue_ticks[1]=GetTickCount();input_ready=TRUE;
    CHECK(tta_step(NULL,&menu,&settings,&map,-1,FALSE,NULL,0));
    CHECK(!tt_ui_pending(&tt_access.ui) && !queue_count && !input_ready);
    tt_ui_destroy(&tt_access.ui);ZeroMemory(&tt_access,sizeof(tt_access));
}
/* Presentation and resident ownership have different lifetimes. Only the
 * transport metadata boundary is synthetic; real tta_poll/step/action/stop
 * and the real controller run without a hook, HWND call or NVDA. */
static TteDocument tt_drain_result,tt_drain_resident;
static SettingsDocument tt_drain_settings;
static unsigned tt_drain_voices,tt_drain_requests,tt_drain_callbacks;
static BOOL tt_drain_speak(const WCHAR *text,BOOL interrupt,void *unused) {
    (void)text;(void)interrupt;(void)unused;++tt_drain_voices;return TRUE;
}
static TtResult tt_drain_root(const TtUiTicket *ticket,void *unused) {
    (void)ticket;(void)unused;++tt_drain_requests;return TT_PENDING;
}
static TtResult tt_drain_child(const TtUiTicket *ticket,const TtToken *parent,
                              const WCHAR *header,const WCHAR *caption,void *unused) {
    (void)ticket;(void)parent;(void)header;(void)caption;(void)unused;
    ++tt_drain_requests;return TT_PENDING;
}
static TtTransportStepResult tt_drain_step(void *opaque,const TtTransportStepCall *call) {
    (void)opaque;(void)call;++tt_drain_callbacks;return TT_STEP_QUARANTINED;
}
static void tt_drain_setup(BOOL child,TtTransportResult result) {
    static const WCHAR body[]=L"Jeden\nDwa\n#TOOLTIP:TYPE,item Link#!";
    TtUiCallbacks callbacks={tt_navigation_validate,tt_drain_root,tt_drain_child,tt_drain_speak,tt_navigation_return};
    TtOrigin origin={{{0,77,0,0}},0,0};TtToken source={{1,77,0,0}};
    CHECK(!tt_access.initialized && !tt_transport_callbacks && !tt_transport_hook);
    ZeroMemory(&tt_access,sizeof(tt_access));ZeroMemory(&tt_transport_state,sizeof(tt_transport_state));
    ZeroMemory(&tt_drain_result,sizeof(tt_drain_result));ZeroMemory(&tt_drain_resident,sizeof(tt_drain_resident));
    ZeroMemory(&tt_drain_settings,sizeof(tt_drain_settings));
    tt_transport_disabled=tt_transport_stopping=0;
    tt_transport_cancelled=result!=TT_TRANSPORT_PENDING;
    tt_transport_environment_reason=TT_ENV_NONE;
    tt_drain_voices=tt_drain_requests=tt_drain_callbacks=0;
    CHECK(tt_ui_init(&tt_access.ui,&callbacks,NULL)==TT_OK);
    tt_access.initialized=TRUE;tt_access.result=&tt_drain_result;tt_access.settings=&tt_drain_settings;
    tt_access.origin=origin;tt_access.origin_token=origin.token;tt_access.serial=77;
    tt_access.generation=9;tt_access.menu.panel=0x12340;tt_access.origin_source.source=0x12350;
    tt_access.origin_source.context=0x12360;tt_access.offer.source=0x12370;
    tt_access.request_tick=GetTickCount();
    tt_drain_resident.loaded=TRUE;tt_drain_resident.length=1;tt_drain_resident.raw[0]=L'R';
    tt_access.frame[0].document=&tt_drain_resident;
    if(child) {
        CHECK(tt_stack_open(tt_access.ui.stack,&origin,&source,L"Źródło",body,(unsigned)wcslen(body)+1u)==TT_OK);
        CHECK(tt_stack_set_area(tt_access.ui.stack,TT_AREA_LINKS)==TT_OK);
        tt_access.ui.stack->frames[0].selection[TT_AREA_CONTENT]=1;
        CHECK(tt_ui_step(&tt_access.ui,TT_UI_ENTER)==TT_PENDING);
    } else CHECK(tt_ui_step(&tt_access.ui,TT_UI_OPEN)==TT_PENDING);
    tt_access.issued=tt_access.ui.pending;tt_access.issued_active=TRUE;
    tt_transport_state.request.serial=tt_access.issued.serial;
    tt_transport_state.request.step=tt_drain_step;
    tt_transport_state.request.step_opaque=&tt_drain_callbacks;
    tt_transport_state.request.step_resident=TRUE;
    tt_transport_state.phase=TT_TRANSPORT_WAITING;
    tt_transport_state.result=result;tt_transport_state.abort_reason=result;
    tt_transport_state.engine_result=TTE_UNCONFIRMED;
}
static void tt_drain_finish(TtTransportResult result) {
    tt_transport_state.phase=TT_TRANSPORT_DONE;tt_transport_state.result=result;
    tt_transport_state.engine_result=TTE_OK;tt_transport_state.document.loaded=TRUE;
    tt_transport_state.document.raw[0]=L'X';tt_transport_state.document.length=1;
    tta_poll();
}
static void tt_drain_clear(void) {
    CHECK(!tt_transport_callbacks && !tt_transport_hook && !tt_drain_callbacks);
    tt_ui_destroy(&tt_access.ui);ZeroMemory(&tt_access,sizeof(tt_access));
    ZeroMemory(&tt_transport_state,sizeof(tt_transport_state));
    tt_transport_disabled=tt_transport_stopping=tt_transport_cancelled=0;
    AcquireSRWLockExclusive(&input_lock);
    input_ready=FALSE;queue_count=0;tt_input_invalidate_locked();
    ReleaseSRWLockExclusive(&input_lock);
}
static void test_tooltip_abort_drain(void) {
    Menu menu={0};SettingsUi settings={0};MapUi map={0};
    tt_drain_setup(FALSE,TT_TRANSPORT_TIMEOUT);
    queue_count=2;queue[0]=NAV_BACK;queue[1]=NAV_ACTIVATE;
    queue_ticks[0]=queue_ticks[1]=GetTickCount();input_ready=TRUE;
    tt_input_key.held=tt_input_key.owned=1;
    CHECK(tta_step(NULL,&menu,&settings,&map,-1,FALSE,NULL,9));
    CHECK(!tt_ui_active(&tt_access.ui) && !tt_ui_pending(&tt_access.ui) &&
          tt_access.issued_active && tt_transport_busy() && !input_ready && !queue_count);
    CHECK(tt_access.ui.last.model_result==TT_TIMEOUT && tt_drain_voices==1u && !tt_drain_result.loaded);
    CHECK(tt_input_key.held && tt_input_key.owned); /* Keep the owned T release only. */
    TteSource frozen=tt_access.origin_source;uintptr_t panel=tt_access.menu.panel;
    input_ready=TRUE;queue_count=1;queue[0]=NAV_NEXT;queue_ticks[0]=GetTickCount();
    tt_input_gate.ready=TRUE;
    CHECK(!tta_step(NULL,&menu,&settings,&map,-1,FALSE,NULL,123));
    CHECK(input_ready && queue_count==1u && take_input()==NAV_NEXT && !tt_input_gate.ready);
    CHECK(tt_access.generation==9 && tt_access.menu.panel==panel &&
          !memcmp(&frozen,&tt_access.origin_source,sizeof(frozen)) && tt_access.offer.source==0x12370u &&
          tt_access.frame[0].document==&tt_drain_resident && tt_drain_resident.raw[0]==L'R');
    CHECK(tt_drain_voices==1u && tt_access.issued_active && tt_transport_busy());
    tt_drain_finish(TT_TRANSPORT_TIMEOUT);
    CHECK(!tt_access.issued_active && !tt_transport_busy() && !tt_ui_active(&tt_access.ui) &&
          !tt_ui_pending(&tt_access.ui) && tt_drain_voices==1u && !tt_drain_result.loaded);
    tt_input_key.held=tt_input_key.owned=0;tt_drain_clear();

    /* A legacy synchronous refusal may still be in CallNextHookEx. UI can
     * release its keys, but poll must not clear callback-owned actor storage. */
    tt_drain_setup(FALSE,TT_TRANSPORT_TIMEOUT);
    tt_transport_state.request.step=NULL;tt_transport_state.phase=TT_TRANSPORT_DONE;
    tt_transport_callbacks=1;queue_count=1;queue[0]=NAV_ACTIVATE;input_ready=TRUE;
    CHECK(tta_step(NULL,&menu,&settings,&map,-1,FALSE,NULL,9));
    CHECK(tt_access.issued_active && tt_transport_callbacks==1 && tt_transport_state.phase==TT_TRANSPORT_DONE &&
          tt_transport_busy() && !tt_ui_pending(&tt_access.ui) && !input_ready && !queue_count && tt_drain_voices==1u);
    tt_transport_callbacks=0;tta_poll();
    CHECK(!tt_access.issued_active && !tt_transport_busy() && tt_drain_voices==1u && !tt_drain_result.loaded);
    tt_drain_clear();

    /* A failed child preserves the parent's two positions and area. Enter
     * cannot start another provider while its old request still owns storage. */
    tt_drain_setup(TRUE,TT_TRANSPORT_TIMEOUT);tta_poll();
    CHECK(!tt_ui_pending(&tt_access.ui) && tt_ui_active(&tt_access.ui) && tt_access.issued_active &&
          tt_access.ui.stack->depth==1u && tt_access.ui.stack->frames[0].area==TT_AREA_LINKS &&
          tt_access.ui.stack->frames[0].selection[TT_AREA_CONTENT]==1u &&
          tt_access.ui.stack->frames[0].selection[TT_AREA_LINKS]==0u && tt_drain_voices==1u);
    CHECK(tta_ui_action(TT_UI_ENTER)==TT_PENDING && !tt_ui_pending(&tt_access.ui) &&
          tt_drain_requests==1u && tt_drain_voices==2u);
    tt_drain_finish(TT_TRANSPORT_TIMEOUT);
    CHECK(!tt_access.issued_active && tt_ui_active(&tt_access.ui) &&
          tt_access.ui.stack->depth==1u && tt_drain_voices==2u && tt_drain_resident.raw[0]==L'R');
    tt_drain_clear();

    tt_drain_setup(FALSE,TT_TRANSPORT_PENDING);
    CHECK(tta_ui_action(TT_UI_ESCAPE)==TT_CLOSED && !tt_ui_pending(&tt_access.ui) &&
          tt_access.issued_active && tt_transport_busy() &&
          tt_transport_state.abort_reason==TT_TRANSPORT_CANCELLED && tt_drain_voices==1u);
    tta_poll();CHECK(tt_access.issued_active && tt_drain_voices==1u);
    tt_drain_finish(TT_TRANSPORT_CANCELLED);
    CHECK(!tt_access.issued_active && !tt_ui_active(&tt_access.ui) && tt_drain_voices==1u);
    tt_drain_clear();

    /* Focus/pause invalidation and worker stop do not free borrowed source
     * storage. Stop is tested while EXECUTING, so no message is posted. */
    tt_drain_setup(FALSE,TT_TRANSPORT_PENDING);tta_invalidate();tta_poll();
    CHECK(!tt_ui_pending(&tt_access.ui) && !tt_ui_active(&tt_access.ui) &&
          tt_access.issued_active && tt_transport_busy() && !tt_drain_voices &&
          tt_drain_resident.loaded && tt_access.settings==&tt_drain_settings);
    tt_drain_finish(TT_TRANSPORT_CANCELLED);CHECK(!tt_access.issued_active && !tt_drain_voices);
    tt_drain_clear();
    tt_drain_setup(FALSE,TT_TRANSPORT_PENDING);tt_transport_state.phase=TT_TRANSPORT_EXECUTING;tta_stop();
    CHECK(tt_transport_stopping && tt_transport_busy() && tt_access.issued_active &&
          !tt_ui_pending(&tt_access.ui) && !tt_drain_voices && tt_drain_resident.loaded);
    tt_drain_finish(TT_TRANSPORT_CANCELLED);CHECK(!tt_access.issued_active && !tt_drain_voices);
    tt_drain_clear();
}
/* Exercise the production worker/transport ownership seam without an OS
 * window or a game source. Only the full source/environment boundary is
 * synthetic: BUSY is granted solely by tta_worker_graph_owned(), including
 * its locked comparison with the resident immutable request. It never means
 * that the saved text or the origin has passed the full source proof. */
static TtValidation tt_graph_full_state;
static unsigned tt_graph_full_calls,tt_graph_content_voices,tt_graph_returns,tt_graph_provider;
static LONG tt_graph_saved_pause,tt_graph_saved_generation;
static TtValidation tt_graph_validate(const TtToken *token,void *unused) {
    (void)unused;
    if(!token || token->value[1]!=tt_access.serial)return TT_VALIDATION_CHANGED;
    if(tta_worker_graph_owned(&tt_access))return TT_VALIDATION_BUSY;
    ++tt_graph_full_calls;return tt_graph_full_state;
}
static BOOL tt_graph_speak(const WCHAR *text,BOOL interrupt,void *unused) {
    (void)interrupt;(void)unused;++tt_drain_voices;
    if(!wcscmp(text,L"Jeden") || !wcscmp(text,L"Dwa") || !wcscmp(text,L"Link"))
        ++tt_graph_content_voices;
    return TRUE;
}
static TtResult tt_graph_return(const TtOrigin *origin,void *unused) {
    (void)origin;(void)unused;++tt_graph_returns;return TT_OK;
}
static void tt_graph_setup(void) {
    tt_drain_setup(TRUE,TT_TRANSPORT_PENDING);
    tt_graph_saved_pause=InterlockedCompareExchange(&navigation_paused,0,0);
    tt_graph_saved_generation=InterlockedCompareExchange(&pause_generation,0,0);
    InterlockedExchange(&navigation_paused,0);InterlockedExchange(&pause_generation,9);
    tt_graph_full_calls=tt_graph_content_voices=tt_graph_returns=tt_graph_provider=0;
    tt_graph_full_state=TT_VALIDATION_CHANGED; /* Cache publication may be incomplete. */
    tt_access.origin_kind=TTA_MAP;tt_access.exact_verified=TRUE;
    tt_access.module=GetModuleHandleW(NULL);tt_access.window=(HWND)(uintptr_t)0x12340u;
    DWORD worker=GetCurrentThreadId();tt_access.thread=worker==MAXDWORD?worker-1u:worker+1u;
    tt_access.origin_source.generation=10u;tt_access.origin_source.boundary=0x12380u;
    tt_access.origin_source.pin[0]=TTM_PIN_TAG|TTM_VALUE;
    tt_access.origin_source.pin[4]=0x12390u;
    tt_access.ui.stack->validate_state=tt_graph_validate;
    tt_access.ui.callbacks.speak_private=tt_graph_speak;
    tt_access.ui.callbacks.returned=tt_graph_return;
    tt_access.frame[0].token=tt_access.ui.stack->frames[0].source;
    strcpy(tt_access.issued_header,"TYPE,item");
    TtTransportRequest request={0};request.module=tt_access.module;request.window=tt_access.window;
    request.thread=tt_access.thread;request.key_tick=tt_access.request_tick;
    request.generation=tt_access.generation;request.serial=tt_access.issued.serial;
    request.kind=TT_TRANSPORT_NESTED;request.source=tt_access.origin_source;
    request.actual_text=request.source.source;request.raw_header=tt_access.issued_header;
    request.ops=tta_ops();request.source_proof=tta_source_full;request.opaque_resident=TRUE;
    request.paused=&navigation_paused;request.generation_state=&pause_generation;
    request.left_alt_physical=&tt_left_alt_physical;
    request.step=tt_drain_step;request.step_opaque=&tt_graph_provider;request.step_resident=TRUE;
    tt_access.issued_request=request;tt_access.issued_request_pinned=TRUE;
    tt_transport_state.request=request;
    strcpy(tt_transport_state.header,tt_access.issued_header);
    tt_transport_state.request.raw_header=tt_transport_state.header;
    tt_transport_state.actor_started=TRUE;tt_transport_state.actor_tick=tt_access.request_tick;
}
static void tt_graph_clear(void) {
    /* No callback is run by this fixture. Drain consumes only resident
     * metadata; do not produce a real process diagnostic from this test. */
    tt_access.exact_verified=FALSE;
    tt_transport_callbacks=0;tt_drain_finish(TT_TRANSPORT_CANCELLED);
    CHECK(!tt_access.issued_active && !tt_transport_busy() && !tt_graph_provider);
    tt_drain_clear();
    InterlockedExchange(&navigation_paused,tt_graph_saved_pause);
    InterlockedExchange(&pause_generation,tt_graph_saved_generation);
}
static void test_tooltip_background_child_lease(void) {
    tt_graph_setup();
    TtUiTicket ticket=tt_access.ui.pending;uint64_t serial=tt_access.ui.stack->serial;
    DWORD request_tick=tt_access.request_tick,actor_tick=tt_transport_state.actor_tick;
    CHECK(tta_worker_graph_owned(&tt_access));
    /* Ownership cannot make an invalid token CURRENT/BUSY. The real
     * adapter also refuses our deliberately nonexistent HWND even for the
     * exact tokens; only the controller seam below substitutes that OS
     * boundary. There is no live focus/window claim in this test. */
    TtToken token=tt_access.origin_token;
    CHECK(tta_validate_state(NULL,&tt_access)==TT_VALIDATION_CHANGED);
    ++token.value[1];CHECK(tta_validate_state(&token,&tt_access)==TT_VALIDATION_CHANGED);
    token=tt_access.origin_token;++token.value[2];
    CHECK(tta_validate_state(&token,&tt_access)==TT_VALIDATION_CHANGED);
    token=tt_access.frame[0].token;++token.value[2];
    CHECK(tta_validate_state(&token,&tt_access)==TT_VALIDATION_CHANGED);
    token=tt_access.frame[0].token;token.value[0]=TT_STACK_LIMIT+1u;
    CHECK(tta_validate_state(&token,&tt_access)==TT_VALIDATION_CHANGED);
    CHECK(tta_validate_state(&tt_access.origin_token,&tt_access)==TT_VALIDATION_CHANGED);
    CHECK(tta_validate_state(&tt_access.frame[0].token,&tt_access)==TT_VALIDATION_CHANGED);
    CHECK(tta_worker_graph_owned(&tt_access) && !tt_graph_full_calls && !tt_drain_voices);
    CHECK(tt_stack_validate_token(tt_access.ui.stack,&tt_access.ui.stack->origin.token)==TT_PENDING);
    CHECK(!tt_graph_full_calls && tt_access.issued_active && tt_ui_pending(&tt_access.ui));
    static const TtUiAction actions[]={TT_UI_NEXT_AREA,TT_UI_NEXT,TT_UI_ENTER};
    for(unsigned i=0;i<sizeof(actions)/sizeof(actions[0]);++i) {
        CHECK(tt_ui_step(&tt_access.ui,actions[i])==TT_PENDING);
        CHECK(tt_ui_active(&tt_access.ui) && tt_access.ui.stack->depth==1u &&
              tt_access.ui.stack->serial==serial && tt_access.ui.stack->frames[0].area==TT_AREA_LINKS &&
              tt_access.ui.stack->frames[0].selection[TT_AREA_CONTENT]==1u &&
              tt_access.ui.stack->frames[0].selection[TT_AREA_LINKS]==0u);
        CHECK(!memcmp(&ticket,&tt_access.ui.pending,sizeof(ticket)) && !tt_graph_full_calls &&
              !tt_drain_voices && !tt_graph_content_voices && tt_drain_requests==1u && !tt_graph_provider);
    }
    /* Cleanup ownership outlives the deadline/cancel result. This cannot
     * renew either timestamp, publish text or retry the native operation. */
    request_tick=GetTickCount()-TT_TRANSPORT_PUBLICATION_MS;
    actor_tick=request_tick;
    tt_access.request_tick=tt_access.issued_request.key_tick=request_tick;
    tt_transport_state.request.key_tick=request_tick;tt_transport_state.actor_tick=actor_tick;
    tt_transport_state.result=tt_transport_state.abort_reason=TT_TRANSPORT_TIMEOUT;
    InterlockedExchange(&tt_transport_cancelled,1);
    CHECK(tta_worker_graph_owned(&tt_access));
    CHECK(tt_stack_validate_token(tt_access.ui.stack,&tt_access.ui.stack->origin.token)==TT_PENDING);
    tt_transport_state.result=tt_transport_state.abort_reason=TT_TRANSPORT_CANCELLED;
    CHECK(tta_worker_graph_owned(&tt_access));
    CHECK(tt_access.request_tick==request_tick && tt_access.issued_request.key_tick==request_tick &&
          tt_transport_state.actor_tick==actor_tick && !tt_drain_voices && tt_drain_requests==1u);
    /* DONE still owns its fields until callback0. After that, the very same
     * source must pass the full callback, rather than inherit CURRENT. */
    tt_transport_state.phase=TT_TRANSPORT_DONE;tt_transport_callbacks=1;
    CHECK(tta_worker_graph_owned(&tt_access));
    CHECK(tt_stack_validate_token(tt_access.ui.stack,&tt_access.ui.stack->origin.token)==TT_PENDING &&
          !tt_graph_full_calls);
    tt_transport_callbacks=0;tt_graph_full_state=TT_VALIDATION_CURRENT;
    CHECK(!tta_worker_graph_owned(&tt_access));
    CHECK(tt_stack_validate_token(tt_access.ui.stack,&tt_access.ui.stack->origin.token)==TT_OK &&
          tt_graph_full_calls==1u);
    CHECK(tt_ui_step(&tt_access.ui,TT_UI_NEXT)==TT_OK && tt_graph_full_calls>1u &&
          tt_graph_content_voices==1u && tt_drain_requests==1u && !tt_graph_returns);
    tt_graph_clear();

    tt_graph_setup();tt_transport_state.phase=TT_TRANSPORT_DONE;
    CHECK(!tta_worker_graph_owned(&tt_access));
    CHECK(tt_ui_step(&tt_access.ui,TT_UI_NEXT)==TT_STALE && tt_graph_full_calls &&
          !tt_ui_active(&tt_access.ui) && !tt_ui_pending(&tt_access.ui) &&
          !tt_graph_content_voices && !tt_graph_returns && tt_drain_requests==1u);
    tt_graph_clear();

    /* Closing the accessibility layer while its source is BUSY is allowed;
     * it must not call the origin-return callback or leak Escape to EU5. */
    tt_graph_setup();tt_transport_state.phase=TT_TRANSPORT_EXECUTING;
    CHECK(tta_ui_action_local(TT_UI_ESCAPE)==TT_PENDING && !tt_ui_active(&tt_access.ui) &&
          !tt_ui_pending(&tt_access.ui) && !tt_access.ui.last.returned && !tt_graph_returns);
    CHECK(tt_access.issued_active && tt_transport_busy() &&
          tt_transport_state.abort_reason==TT_TRANSPORT_CANCELLED &&
          tt_drain_voices==1u && !tt_graph_content_voices && tt_drain_requests==1u);
    tt_graph_clear();

    /* The deferral is not a blanket rule for any pending tooltip. Every
     * changed field below must fall through to a real full-source decision. */
    for(unsigned bad=0;bad<14u;++bad) {
        tt_graph_setup();
        switch(bad) {
            case 0:tt_access.issued.kind=TT_UI_REQUEST_ROOT;break;
            case 1:++tt_access.issued_request.serial;break;
            case 2:++tt_access.issued_request.source.source;break;
            case 3:++tt_access.issued_request.source.pin[4];break;
            case 4:++tt_access.issued_request.generation;break;
            case 5:tt_access.ui_hwnd_running=TRUE;break;
            case 6:tt_access.issued_request_pinned=FALSE;break;
            case 7:tt_access.origin_kind=TTA_SETTINGS;break;
            case 8:tt_access.thread=GetCurrentThreadId();break;
            case 9:tt_access.issued_request.source_proof=NULL;break;
            case 10:tt_access.issued_request.ops.opaque=NULL;break;
            case 11:tt_access.issued_request.raw_header=tt_transport_state.header;break;
            case 12:tt_access.issued_active=FALSE;break;
            case 13:tt_access.exact_verified=FALSE;break;
        }
        CHECK(!tta_worker_graph_owned(&tt_access));
        CHECK(tt_stack_validate_token(tt_access.ui.stack,&tt_access.ui.stack->origin.token)==TT_STALE &&
              tt_graph_full_calls==1u && !tt_graph_content_voices && !tt_graph_returns && tt_drain_requests==1u);
        tt_access.ui_hwnd_running=FALSE;
        /* Restore only the adapter receipt needed to consume our synthetic
         * transport. No caller observes it as a new request or valid source. */
        tt_access.issued_active=TRUE;tt_access.issued.kind=TT_UI_REQUEST_CHILD;
        tt_access.issued.serial=tt_transport_state.request.serial;
        tt_graph_clear();
    }
}
/* Terminal transport storage has already been consumed here. Exercise the
 * real publication/controller path with a synthetic validation overlap;
 * no native read, game callback or speech channel is substituted as success. */
static TtValidation tt_publication_state;
static unsigned tt_publication_index;
static BOOL tt_publication_parent_busy;
static unsigned tt_publication_calls,tt_publication_expire_at;
static TtValidation tt_publication_validate(const TtToken *token,void *unused) {
    (void)unused;
    ++tt_publication_calls;
    if(tt_publication_calls==tt_publication_expire_at) {
        tt_access.request_tick=GetTickCount()-TT_TRANSPORT_PUBLICATION_MS;
        return TT_VALIDATION_BUSY;
    }
    if(tt_publication_parent_busy && token->value[0]==1u)return TT_VALIDATION_BUSY;
    return token->value[0]==tt_publication_index?tt_publication_state:TT_VALIDATION_CURRENT;
}
static void tt_publication_setup(BOOL child) {
    tt_drain_setup(child,TT_TRANSPORT_PENDING);
    ZeroMemory(&tt_transport_state,sizeof(tt_transport_state));
    tt_transport_state.phase=TT_TRANSPORT_IDLE;
    tt_access.publication_ready=TRUE;tt_access.publication_transport=TT_TRANSPORT_COMPLETE;
    tt_access.publication_engine=TTE_OK;tt_access.publication_result=TT_OK;
    tt_access.ui.stack->validate_state=tt_publication_validate;
    tt_publication_index=child?2u:1u;tt_publication_state=TT_VALIDATION_BUSY;
    tt_publication_parent_busy=FALSE;
    tt_publication_calls=tt_publication_expire_at=0;
    wcscpy(tt_access.title,L"Źródło");
    tt_drain_result.loaded=TRUE;tt_drain_result.length=1u;wcscpy(tt_drain_result.raw,L"X");
}
static void tt_publication_clear(void) {
    /* Root uses the synthetic resident document; only child publication
     * allocates independent legacy storage in this fixture. */
    if(tt_access.frame[1].legacy)HeapFree(GetProcessHeap(),0,tt_access.frame[1].legacy);
    tt_drain_clear();
}
static void test_tooltip_busy_publication(void) {
    tt_publication_setup(FALSE);TtUiTicket ticket=tt_access.issued;
    uint64_t serial=tt_access.ui.serial;tta_poll();
    CHECK(tt_access.issued_active && tt_access.publication_ready && tt_access.publication_prepared &&
          tt_ui_ticket_matches(&tt_access.ui,&ticket,TT_UI_REQUEST_ROOT) &&
          tt_access.ui.serial==serial && !tt_ui_active(&tt_access.ui) && !tt_drain_voices);
    CHECK(tt_access.result->loaded && tt_access.result->raw[0]==L'X' &&
          tt_access.validation_attempts==1u && tt_access.validation_busy==1u);
    tta_poll();
    CHECK(tt_access.result->loaded && tt_access.result->raw[0]==L'X' &&
          tt_access.validation_attempts==2u && tt_access.validation_busy==2u &&
          tt_transport_state.phase==TT_TRANSPORT_IDLE && tt_drain_requests==1u);
    tt_publication_state=TT_VALIDATION_CURRENT;tta_poll();
    CHECK(!tt_access.issued_active && !tt_access.publication_ready && !tt_ui_pending(&tt_access.ui) &&
          tt_ui_active(&tt_access.ui) && tt_access.ui.stack->depth==1u && tt_access.ui.last.opened &&
          tt_access.ui.stack->frames[0].document.text[0]==L'X' && !tt_access.result->loaded);
    unsigned voices=tt_drain_voices;tta_poll();CHECK(tt_drain_voices==voices && tt_drain_requests==1u);
    tt_publication_clear();

    tt_publication_setup(FALSE);tta_poll();
    CHECK(tta_ui_action(TT_UI_ESCAPE)==TT_CLOSED && !tt_ui_pending(&tt_access.ui));
    tt_publication_state=TT_VALIDATION_CURRENT;tta_poll();
    CHECK(!tt_access.issued_active && !tt_ui_active(&tt_access.ui) && !tt_access.result->loaded &&
          tt_drain_voices==1u && tt_drain_requests==1u);
    tt_publication_clear();

    tt_publication_setup(FALSE);tta_poll();
    tt_access.request_tick=GetTickCount()-TT_TRANSPORT_PUBLICATION_MS;tta_poll();
    CHECK(!tt_access.issued_active && !tt_ui_pending(&tt_access.ui) && !tt_ui_active(&tt_access.ui) &&
          tt_access.ui.last.model_result==TT_TIMEOUT && tt_drain_voices==1u && tt_drain_requests==1u);
    tt_publication_clear();

    tt_publication_setup(TRUE);ticket=tt_access.issued;serial=tt_access.ui.stack->serial;tta_poll();
    CHECK(tt_access.issued_active && tt_ui_ticket_matches(&tt_access.ui,&ticket,TT_UI_REQUEST_CHILD) &&
          tt_access.ui.stack->depth==1u && tt_access.ui.stack->serial==serial &&
          tt_access.ui.stack->frames[0].area==TT_AREA_LINKS &&
          tt_access.ui.stack->frames[0].selection[TT_AREA_CONTENT]==1u && !tt_drain_voices);
    tt_publication_state=TT_VALIDATION_CURRENT;tta_poll();
    CHECK(!tt_access.issued_active && tt_access.ui.stack->depth==2u && tt_access.ui.last.opened &&
          tt_access.ui.stack->frames[0].area==TT_AREA_LINKS &&
          tt_access.ui.stack->frames[0].selection[TT_AREA_CONTENT]==1u && tt_drain_requests==1u);
    TtToken committed=tt_access.ui.stack->frames[1].source;
    tt_publication_state=TT_VALIDATION_CHANGED;tta_publication_rollback(&tt_access,1u,&committed);
    CHECK(tt_access.ui.stack->depth==1u && tt_access.ui.stack->frames[0].area==TT_AREA_LINKS &&
          tt_access.ui.stack->frames[0].selection[TT_AREA_CONTENT]==1u &&
          tt_access.ui.stack->frames[1].document.text_length==0u);
    tt_publication_clear();

    tt_publication_setup(TRUE);tta_poll();tt_publication_state=TT_VALIDATION_CHANGED;tta_poll();
    CHECK(!tt_access.issued_active && !tt_ui_pending(&tt_access.ui) && tt_access.ui.stack->depth==1u &&
          tt_access.ui.last.model_result==TT_STALE && tt_drain_voices==1u && tt_drain_requests==1u);
    tt_publication_clear();

    tt_publication_setup(TRUE);tta_poll();tt_publication_parent_busy=TRUE;
    tt_access.request_tick=GetTickCount()-TT_TRANSPORT_PUBLICATION_MS;tta_poll();
    CHECK(!tt_access.issued_active && !tt_ui_pending(&tt_access.ui) && tt_access.ui.stack->depth==1u &&
          tt_access.ui.last.model_result==TT_TIMEOUT && tt_drain_voices==1u && tt_drain_requests==1u &&
          tt_access.ui.stack->frames[0].selection[TT_AREA_CONTENT]==1u);
    tt_publication_clear();

    /* Deadline expires after CURRENT preflight, during the controller's
     * pre-commit proof. It must retire the retained ticket without an actor. */
    tt_publication_setup(FALSE);tt_publication_state=TT_VALIDATION_CURRENT;
    tt_publication_expire_at=4u;tta_poll();
    CHECK(!tt_access.issued_active && !tt_ui_pending(&tt_access.ui) && !tt_ui_active(&tt_access.ui) &&
          tt_access.ui.last.model_result==TT_TIMEOUT && tt_drain_voices==1u && tt_drain_requests==1u);
    tt_publication_clear();
}
static void test_tooltip_hwnd_read_storage_pin(void) {
    Menu menu={0};SettingsUi settings={0};MapUi map={0};
    tt_drain_setup(FALSE,TT_TRANSPORT_PENDING);
    ZeroMemory(&tt_transport_state,sizeof(tt_transport_state));tt_transport_state.phase=TT_TRANSPORT_IDLE;
    tt_ui_cancel_pending(&tt_access.ui);tt_access.issued_active=FALSE;
    ZeroMemory(&tth_state,sizeof(tth_state));tth_state.phase=TTH_EXECUTING;
    tth_state.request.opaque=&tt_access.frame[0];InterlockedExchange(&tth_callbacks,1);
    TteSource source=tt_access.origin_source;TteDocument *doc=tt_access.frame[0].document;
    tta_frame_clear(&tt_access.frame[0]);
    CHECK(tt_access.frame[0].document==doc && doc->loaded && doc->raw[0]==L'R');
    CHECK(!tta_step(NULL,&menu,&settings,&map,-1,FALSE,NULL,123));
    CHECK(tt_access.generation==9 && !memcmp(&source,&tt_access.origin_source,sizeof(source)) &&
          tt_access.menu.panel==0x12340u && tt_access.offer.source==0x12370u &&
          tt_access.frame[0].document==doc && tth_state.request.opaque==&tt_access.frame[0]);
    CHECK(tta_ui_action(TT_UI_ESCAPE)==TT_CLOSED && tth_state.cancelled && tth_busy());
    tta_invalidate();
    CHECK(tth_busy() && tth_state.phase==TTH_EXECUTING && tt_access.frame[0].document==doc && doc->loaded);
    tth_state.phase=TTH_DONE;InterlockedExchange(&tth_callbacks,0);
    CHECK(!tth_busy());tt_drain_clear();
}
/* No HWND dispatch here: simulate ownership through a timed-out operation.
 * The worker must not inspect/reset UI until the complete hook chain drains. */
static void test_tooltip_hwnd_ui_storage_pin(void) {
    Menu menu={0};SettingsUi settings={0};MapUi map={0};
    tt_publication_setup(FALSE);
    ZeroMemory(&thu_state,sizeof(thu_state));thu_state.phase=THU_EXECUTING;
    thu_state.request.opaque=&tt_access;InterlockedExchange(&thu_callbacks,1);
    tt_access.ui_job_owned=tt_access.ui_job_abandoned=TRUE;
    tt_access.ui_job_kind=TTA_UI_JOB_PUBLICATION;tt_access.ui_job_ticket=tt_access.issued;
    tt_access.ui_job_token=(TtToken){{1u,77u,tt_access.issued.serial,0u}};
    tt_access.ui_job_transport=TT_VALIDATION_BUSY;
    TtUiTicket ticket=tt_access.ui.pending;uint64_t serial=tt_access.ui.serial;
    TteSource source=tt_access.origin_source;TteDocument *doc=tt_access.frame[0].document;
    tta_frame_clear(&tt_access.frame[0]);
    CHECK(doc->loaded && doc->raw[0]==L'R');
    CHECK(tta_step(NULL,&menu,&settings,&map,-1,FALSE,NULL,9));
    CHECK(tt_access.ui_job_owned && tt_access.generation==9 &&
          !memcmp(&source,&tt_access.origin_source,sizeof(source)) &&
          !memcmp(&ticket,&tt_access.ui.pending,sizeof(ticket)) && tt_access.ui.serial==serial &&
          tt_access.result->loaded && !tt_drain_voices);
    tta_invalidate();
    CHECK(thu_busy() && thu_state.cancelled && tt_access.ui_job_invalidate &&
          !memcmp(&ticket,&tt_access.ui.pending,sizeof(ticket)) && tt_access.ui.serial==serial);
    thu_state.phase=THU_DONE;InterlockedExchange(&thu_callbacks,0);
    CHECK(!thu_busy());
    CHECK(tta_step(NULL,&menu,&settings,&map,-1,FALSE,NULL,9));
    CHECK(!tt_access.ui_job_owned && !tt_access.issued_active && !tt_ui_pending(&tt_access.ui) &&
          !tt_ui_active(&tt_access.ui) && tt_access.ui.last.model_result==TT_STALE && tt_drain_voices==1u);
    tt_publication_clear();

    /* Late committed child is rolled back once; the parent keeps both
     * positions and a deferred child command/return can never escape. */
    tt_publication_setup(TRUE);tt_publication_state=TT_VALIDATION_CURRENT;tta_poll();
    CHECK(tt_access.ui.stack->depth==2u);
    tt_access.ui_job_owned=tt_access.ui_job_abandoned=TRUE;
    tt_access.ui_job_kind=TTA_UI_JOB_PUBLICATION;tt_access.ui_job_previous_depth=1u;
    tt_access.ui_job_token=tt_access.ui.stack->frames[1].source;
    tt_access.ui_job_transport=TT_VALIDATION_BUSY;
    tt_access.ui_job_child=tt_access.ui_job_return=TRUE;
    unsigned requests=tt_drain_requests,voices=tt_drain_voices;
    CHECK(tta_ui_job_finish(&tt_access)==TT_TIMEOUT);
    CHECK(tt_access.ui.stack->depth==1u && !tt_access.ui_job_owned &&
          !tt_access.ui_job_child && !tt_access.ui_job_return &&
          tt_access.ui.stack->frames[0].area==TT_AREA_LINKS &&
          tt_access.ui.stack->frames[0].selection[TT_AREA_CONTENT]==1u &&
          tt_drain_requests==requests && tt_drain_voices==voices+1u && !tt_access.ui.last.opened);
    CHECK(tta_ui_job_finish(&tt_access)==TT_PENDING && tt_drain_voices==voices+1u);
    tt_publication_clear();
}
/* Publication/current seam only. The real natural reader is deliberately
 * refused by a source callback, so this does not claim a positive GUI frame,
 * native updater, HWND transport or NVDA result. Reader fixtures cover the
 * complete synthetic positive frontier separately. */
typedef struct TtChildReadFixture {
    TtUi ui;BOOL inside,reject,twice,changed,speech_failed,busy,stale;
    unsigned stages,voices,validations,dependency;
    TtResult child_result;
} TtChildReadFixture;
static BOOL tt_child_validate(const TtToken *token,void *opaque) {
    TtChildReadFixture *f=opaque;unsigned value=0;++f->validations;
    return read_exact((uintptr_t)&f->dependency,&value,4) && value==7u && token->value[0] && !f->stale;
}
static TtValidation tt_child_validate_state(const TtToken *token,void *opaque) {
    TtChildReadFixture *f=opaque;
    return !tt_child_validate(token,opaque)?TT_VALIDATION_CHANGED:f->busy?TT_VALIDATION_BUSY:TT_VALIDATION_CURRENT;
}
static TtResult tt_child_stage(const TtUiTicket *ticket,const TtToken *parent,
                                const WCHAR *header,const WCHAR *caption,void *opaque) {
    TtChildReadFixture *f=opaque;++f->stages;
    CHECK(f->inside && ticket->kind==TT_UI_REQUEST_CHILD && parent->value[0]==2u);
    CHECK(!wcscmp(header,L"TYPE,b") && !wcscmp(caption,L"B"));
    return f->child_result;
}
static BOOL tt_child_voice(const WCHAR *text,BOOL interrupt,void *opaque) {
    TtChildReadFixture *f=opaque;(void)interrupt;++f->voices;
    CHECK(!f->inside && !rds_current && text && text[0]);return !f->speech_failed;
}
typedef struct TtChildReadSample {TtChildReadFixture *f;BOOL (*sample)(void *);void *opaque;} TtChildReadSample;
static BOOL tt_child_env(void *opaque) {(void)opaque;return TRUE;}
static BOOL tt_child_sample(void *opaque) {
    TtChildReadSample *s=opaque;BOOL result=s->sample(s->opaque);
    if(s->f->changed)++s->f->dependency;return result;
}
static BOOL tt_child_boundary(void *opaque,BOOL (*sample)(void *),void *context) {
    TtChildReadFixture *f=opaque;BOOL result=FALSE;f->inside=TRUE;
    __try {
        if(f->reject)result=FALSE;
        else if(f->twice) {result=sample(context);result=sample(context) && result;}
        else {TtChildReadSample s={f,sample,context};
            result=tta_map_boundary_run_once(f,tt_child_env,tt_child_sample,&s,NULL,NULL);}
    } __finally {f->inside=FALSE;}
    return result;
}
static void test_tooltip_child_read_scope(void) {
    TtChildReadFixture *f=calloc(1,sizeof(*f));TtStack *saved=calloc(1,sizeof(*saved));
    static const WCHAR child_body[]=L"First\n#TOOLTIP:TYPE,a A#! #TOOLTIP:TYPE,b B#!";
    CHECK(f && saved);
    for(unsigned variant=0;variant<7u;++variant) {
        ZeroMemory(f,sizeof(*f));f->dependency=7u;f->child_result=TT_PENDING;
        TtUiCallbacks cb={tt_child_validate,NULL,tt_child_stage,tt_child_voice,NULL};
        CHECK(tt_ui_init(&f->ui,&cb,f)==TT_OK);
        TtOrigin origin={{{1u,0,0,0}},2u,7u};TtToken source={{2u,0,0,0}};
        CHECK(tt_stack_open(f->ui.stack,&origin,&source,L"Parent",child_body,sizeof(child_body)/sizeof(WCHAR))==TT_OK);
        f->ui.stack->validate_state=tt_child_validate_state;
        CHECK(tt_stack_move(f->ui.stack,TT_MOVE_LAST)==TT_OK && tt_stack_set_area(f->ui.stack,TT_AREA_LINKS)==TT_OK);
        CHECK(tt_stack_move(f->ui.stack,TT_MOVE_LAST)==TT_OK);
        *saved=*f->ui.stack;TtStack *original=f->ui.stack;uint64_t serial=f->ui.serial;
        f->reject=variant==1u;f->changed=variant==2u;f->twice=variant==3u;
        f->busy=variant==4u;f->stale=variant==5u;
        if(variant==6u){f->child_result=TT_UNSUPPORTED;f->speech_failed=TRUE;}
        TtcReadOutcome out={0};TtResult result=ttc_read_enter(&f->ui,tt_child_boundary,f,&out);
        CHECK(f->ui.stack==original && f->ui.context==f && f->ui.callbacks.request_child==tt_child_stage &&
            f->ui.callbacks.speak_private==tt_child_voice && !rds_current && !f->inside);
        if(variant>=1u && variant<=3u) {
            CHECK(result==TT_UNSTABLE && !out.committed && !memcmp(saved,f->ui.stack,sizeof(*saved)) &&
                !tt_ui_pending(&f->ui) && f->ui.serial==serial && !f->voices);
            CHECK(out.samples==(variant==1u?0u:variant==2u?1u:2u) && f->stages==(variant==1u?0u:1u));
        } else if(variant==4u) {
            CHECK(result==TT_PENDING && out.committed && out.samples==1u && !f->stages && !f->voices &&
                !memcmp(saved,f->ui.stack,sizeof(*saved)) && !tt_ui_pending(&f->ui));
        } else if(variant==5u) {
            CHECK(result==TT_STALE && out.committed && !f->stages && f->voices==1u && !tt_ui_active(&f->ui));
        } else if(variant==6u) {
            CHECK(result==TT_SPEECH_FAILED && out.committed && f->stages==1u && f->voices==1u &&
                !f->ui.last.speech_accepted && !tt_ui_pending(&f->ui) && !memcmp(saved,f->ui.stack,sizeof(*saved)));
        } else {
            CHECK(result==TT_PENDING && out.committed && out.samples==1u && f->stages==1u && !f->voices &&
                tt_ui_pending(&f->ui) && f->ui.serial!=serial && !memcmp(saved,f->ui.stack,sizeof(*saved)));
        }
        tt_ui_destroy(&f->ui);
    }
    SecureZeroMemory(saved,sizeof(*saved));free(saved);SecureZeroMemory(f,sizeof(*f));free(f);
    TtaChildReadCost c={0};char line[768],short_line[8];
    c.intent=42;c.queue_serial=12;c.outcome=(TtcReadOutcome){TRUE,1u,0u,TT_PENDING};
    c.proofs=1;c.memo=17;c.scopes=c.max_proofs=1;c.read_ticks=500;c.total_ticks=600;c.final_ticks=100;
    CHECK(tta_child_read_cost_format(line,sizeof(line),&c,10000u,TRUE,TT_PENDING)>0 &&
        strstr(line,"intent=42 planned_serial=12 committed=1 samples=1 computed=10 result=10 queued=1") &&
        strstr(line,"proofs=1 unscoped=0 memo=17 scopes=1 max_proofs=1 read_us=50000 final_us=10000 total_us=60000") &&
        strstr(line,"native_calls=0\r\n"));
    CHECK(!tta_child_read_cost_format(short_line,sizeof(short_line),&c,10000u,FALSE,TT_TIMEOUT) && !short_line[0]);
    c.intent=0;CHECK(!tta_child_read_cost_format(line,sizeof(line),&c,10000u,FALSE,TT_TIMEOUT) && !line[0]);
}
static void test_tooltip_panel_key_receipt(void) {
    TtAccess *a=calloc(1,sizeof(*a));char line[1024],short_line[8];CHECK(a!=NULL);if(!a)return;
    a->key_cost.intent=42u;a->key_cost.outcome=(TtcReadOutcome){TRUE,1u,2u,TT_OK};
    a->key_cost.proofs=1u;a->key_cost.memo=19u;a->key_cost.scopes=a->key_cost.max_proofs=1u;
    a->key_cost.read_ticks=500u;a->key_cost.final_ticks=100u;a->key_cost.total_ticks=600u;
    a->ui_job_action=TT_UI_NEXT_AREA;a->ui_job_previous_depth=1u;
    a->ui_job_ms=800u;a->key_job_previous_ms=706u;
    CHECK(tta_key_read_cost_format(line,sizeof(line),a,10000u,TT_OK)>0 &&
        strstr(line,"v=1 stage=panel_key intent=42 action=5 committed=1 samples=1 computed=0 result=0") &&
        strstr(line,"proofs=1 unscoped=0 memo=19 scopes=1 max_proofs=1 read_us=50000 final_us=10000 total_us=60000 job_wait_ms=94") &&
        !strstr(line,"serial=") && !strstr(line,"provider") && strstr(line,"native_calls=0\r\n"));
    CHECK(!tta_key_read_cost_format(short_line,sizeof(short_line),a,10000u,TT_OK) && !short_line[0]);
    a->key_cost.intent=0;CHECK(!tta_key_read_cost_format(line,sizeof(line),a,10000u,TT_OK) && !line[0]);
    SecureZeroMemory(a,sizeof(*a));free(a);
}
static void test_tooltip_registration_wait(void) {
    unsigned char source[0x100]={0},context[0x440]={0},owner[0x90]={0};
    unsigned char entries[2][0x48]={{0}},functor[24]={0},route[24]={0};
    TnfCallback callback={0};uintptr_t invoke=(uintptr_t)&callback;
#define TT_WAIT_PTR(p,o,v) do {uintptr_t value=(uintptr_t)(v);memcpy((p)+(o),&value,8);}while(0)
#define TT_WAIT_U32(p,o,v) do {uint32_t value=(v);memcpy((p)+(o),&value,4);}while(0)
    TT_WAIT_PTR(source,0xE0,context);TT_WAIT_PTR(context,0x430,owner);
    TT_WAIT_U32(owner,0x30,1u);TT_WAIT_PTR(owner,0x48,entries);
    TT_WAIT_U32(owner,0x50,2u);TT_WAIT_U32(owner,0x54,2u);
    TT_WAIT_PTR(entries[1],0,41u);TT_WAIT_PTR(entries[1],0x40,functor);
    TT_WAIT_PTR(functor,0,route);TT_WAIT_PTR(route,0x10,invoke);
    TT_WAIT_PTR(functor,8,tnf_function(1));TT_WAIT_PTR(functor,0x10,&callback);
    TtrWaitTarget target={(uintptr_t)source,(uintptr_t)context,(uintptr_t)owner,(uintptr_t)entries[1],
        41u,{(uintptr_t)route,invoke},&callback};
    for(unsigned i=0;i<100u;++i)CHECK(ttr_pending_remove(&target));
    TT_WAIT_U32(owner,0x30,0u);CHECK(!ttr_pending_remove(&target));TT_WAIT_U32(owner,0x30,1u);
    navigation_wait_mutation=(uintptr_t)owner+0x30u;
    CHECK(!ttr_pending_remove(&target) && !navigation_wait_mutation);TT_WAIT_U32(owner,0x30,1u);
    TT_WAIT_PTR(context,0x430,source);CHECK(!ttr_pending_remove(&target));TT_WAIT_PTR(context,0x430,owner);
    TT_WAIT_PTR(source,0xE0,owner);CHECK(!ttr_pending_remove(&target));TT_WAIT_PTR(source,0xE0,context);
    TT_WAIT_U32(owner,0x18,1u);CHECK(!ttr_pending_remove(&target));TT_WAIT_U32(owner,0x18,0u);
    context[0x168]=8u;CHECK(!ttr_pending_remove(&target));context[0x168]=0;
    TT_WAIT_U32(owner,0x54,1u);CHECK(!ttr_pending_remove(&target));TT_WAIT_U32(owner,0x54,2u);
    TT_WAIT_PTR(functor,8,tnf_function(0));CHECK(!ttr_pending_remove(&target));TT_WAIT_PTR(functor,8,tnf_function(1));
    TT_WAIT_PTR(functor,0x10,source);CHECK(!ttr_pending_remove(&target));TT_WAIT_PTR(functor,0x10,&callback);
    TT_WAIT_PTR(entries[1],0,42u);CHECK(!ttr_pending_remove(&target));TT_WAIT_PTR(entries[1],0,41u);
    CHECK(ttr_pending_remove(&target) && !rds_current);
#undef TT_WAIT_PTR
#undef TT_WAIT_U32
}
static unsigned tt_frame_source_calls;
static unsigned char tt_frame_context[0x500],tt_frame_prefab[0x300];
static BOOL tt_frame_source_refused(void *opaque,const TteSource *source) {
    unsigned *calls=opaque;(void)source;++*calls;return FALSE;
}
static BOOL tt_frame_bound_unused(void *opaque,const TteSource *source,uintptr_t prefab) {
    (void)opaque;(void)source;(void)prefab;return TRUE;
}
static int tt_frame_canvas_unused(void *opaque,uintptr_t context,uintptr_t widget,int visible) {
    (void)opaque;(void)context;(void)widget;(void)visible;return 1;
}
static void test_tooltip_natural_frame_publication(void) {
    CHECK(!tt_access.initialized && !tt_transport_busy());
    TnpTxn *txn=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*txn));CHECK(txn!=NULL);
    ZeroMemory(&tt_access,sizeof(tt_access));ZeroMemory(tt_frame_context,sizeof(tt_frame_context));
    ZeroMemory(tt_frame_prefab,sizeof(tt_frame_prefab));tt_frame_source_calls=0;
    txn->phase=TNP_DONE;txn->serial=19;txn->result=TTE_OK;
    txn->settled=txn->natural_ready=txn->pair_safe=TRUE;txn->prepared.custom=TRUE;
    txn->prepared.prefab=(uintptr_t)tt_frame_prefab;txn->prepared.cache_key=0x12340u;
    txn->prepared.source.source=0x12350u;txn->prepared.source.context=(uintptr_t)tt_frame_context;
    txn->prepared.source.generation=7;
    txn->origin=(TnfOrigin){0x12350u,(uintptr_t)tt_frame_context,(uintptr_t)tt_frame_prefab,
        0x12340u,19u,7u,GetCurrentThreadId()};
    txn->read_ops.source_current=tt_frame_source_refused;txn->read_ops.prefab_bound=tt_frame_bound_unused;
    txn->read_ops.opaque=&tt_frame_source_calls;
    txn->natural.document.loaded=TRUE;txn->natural.document.prefab=txn->prepared.prefab;
    txn->natural.document.source=txn->prepared.source;txn->natural.document.length=3;
    wcscpy(txn->natural.document.raw,L"ABC");
    txn->natural.proof.epoch=1;txn->natural.proof.frame.origin=txn->origin;
    txn->natural.proof.frame.thread=txn->origin.hwnd_thread;
    txn->natural.proof.frame.node_count=1;txn->natural.proof.frame.node[0].widget=txn->prepared.prefab;
    tt_access.thread=GetCurrentThreadId();tt_access.natural_canvas_ready=tt_frame_canvas_unused;
    tt_access.natural_canvas_opaque=&tt_frame_source_calls;
    TtToken token={{1u,77u,19u,0u}};
    CHECK(tta_frame_publish(&tt_access,0,&token,&txn->natural.document,txn)==TT_OK);
    TtaFrame *frame=&tt_access.frame[0];
    CHECK(frame->route==TTA_FRAME_NATURAL && frame->document==&frame->natural->document &&
          frame->natural!=&txn->natural && frame->reader[0]!=&txn->reader &&
          frame->reader[1]!=&txn->reader && frame->reader[0]!=frame->reader[1]);
    CHECK(frame->reader[0]->canvas_ready==tt_frame_canvas_unused &&
          frame->reader[0]->canvas_opaque==&tt_frame_source_calls &&
          frame->reader[1]->canvas_opaque==&tt_frame_source_calls &&
          !memcmp(&frame->token,&token,sizeof(token)));
    /* Provider reuse cannot replace the saved certificate, source or scratch. */
    txn->natural.document.raw[0]=L'X';txn->reader.canvas_opaque=NULL;
    txn->prepared.source.generation=8;txn->origin.serial=20;
    CHECK(frame->document->raw[0]==L'A' && frame->reader[0]->source.generation==7u &&
          frame->reader[1]->origin.serial==19u);
    CHECK(!tta_frame_current(&tt_access,frame) && tt_frame_source_calls==1u &&
          frame->reader[1]->reason==TNR_REASON_SOURCE && frame->reader[0]->reason==TNR_REASON_NONE);
    frame->reader[1]->lock=1;
    CHECK(tta_frame_status(&tt_access,frame)==TT_VALIDATION_BUSY && tt_frame_source_calls==1u &&
          frame->reader[0]->reason==TNR_REASON_NONE && frame->reader[1]->lock==1);
    frame->reader[1]->lock=0;
    tt_access.thread=GetCurrentThreadId()+1u;
    /* The worker cannot fall back to a direct full read when HWND/env is
     * absent. The separate bridge fixtures cover positive delivery. */
    CHECK(tta_frame_status(&tt_access,frame)==TT_VALIDATION_CHANGED && tt_frame_source_calls==1u);
    TthStamp receipt={(uintptr_t)tt_frame_context,0u,GetTickCount()};
    CHECK(tta_frame_receipt(frame,&receipt)==TNR_CURRENT);
    tt_frame_context[0x168]=8u;CHECK(tta_frame_receipt(frame,&receipt)==TNR_BUSY);
    tt_frame_context[0x168]=0u;tt_frame_context[0x4C4]=1u;
    CHECK(tta_frame_receipt(frame,&receipt)==TNR_BUSY);
    tt_frame_context[0x4C4]=0u;receipt.tick=GetTickCount()-51u;
    CHECK(tta_frame_receipt(frame,&receipt)==TNR_BUSY);
    receipt.tick=GetTickCount();receipt.context++;
    CHECK(tta_frame_receipt(frame,&receipt)==TNR_BUSY);
    /* The same frame can later hold a plain/inline document, while the own
     * natural buffers remain resident and never masquerade as legacy proof. */
    CHECK(tta_frame_publish(&tt_access,0,&token,&txn->natural.document,NULL)==TT_OK);
    CHECK(frame->route==TTA_FRAME_LEGACY && frame->document==frame->legacy &&
          frame->document!=&frame->natural->document && frame->document->raw[0]==L'X');
    txn->origin.serial=19;txn->prepared.source.generation=7;
    txn->aborted=TRUE;CHECK(tta_frame_publish(&tt_access,0,&token,&txn->natural.document,txn)==TT_STALE);
    txn->aborted=FALSE;txn->phase=TNP_WAIT_HIDDEN;
    CHECK(tta_frame_publish(&tt_access,0,&token,&txn->natural.document,txn)==TT_STALE);
    txn->phase=TNP_DONE;txn->pair_safe=FALSE;
    CHECK(tta_frame_publish(&tt_access,0,&token,&txn->natural.document,txn)==TT_STALE);
    txn->pair_safe=TRUE;tt_access.natural_canvas_ready=NULL;
    CHECK(tta_frame_publish(&tt_access,0,&token,&txn->natural.document,txn)==TT_STALE);
    CHECK(frame->route==TTA_FRAME_LEGACY && frame->document->raw[0]==L'X');
    tta_frame_clear(frame);
    CHECK(frame->route==TTA_FRAME_LEGACY && frame->document==frame->legacy &&
          !frame->document->loaded && !frame->natural->document.loaded &&
          !frame->reader[0]->lock && !frame->reader[1]->lock && !frame->token.value[0]);
    HeapFree(GetProcessHeap(),0,frame->legacy);HeapFree(GetProcessHeap(),0,frame->natural);
    HeapFree(GetProcessHeap(),0,frame->reader[0]);HeapFree(GetProcessHeap(),0,frame->reader[1]);
    SecureZeroMemory(txn,sizeof(*txn));HeapFree(GetProcessHeap(),0,txn);
    ZeroMemory(&tt_access,sizeof(tt_access));
}
/* Actual Core predicates, own resident state only. No foreground override,
 * actual HWND/hook, native Clear, provider callback or country action. The
 * pure ownership helper is not a certificate for a current game window. */
static void test_tooltip_select_clear_guard(void) {
    const LONG generation=47;uintptr_t context=(uintptr_t)tt_frame_context;
    volatile LONG *enabled[]={&navigation_paused,&stop_requested,&activation_disabled,
        &tt_transport_disabled,&tt_transport_stopping,&tth_disabled,&tth_stopping,
        &thu_disabled,&thu_stopping,&ttn_native_disabled,&tte_refresh_poisoned};
    LONG saved[sizeof(enabled)/sizeof(enabled[0])];
    LONG saved_generation=InterlockedExchange(&pause_generation,generation);
    for(unsigned i=0;i<sizeof(enabled)/sizeof(enabled[0]);++i)saved[i]=InterlockedExchange(enabled[i],0);
    CHECK(!tt_access.initialized && !tt_access.ui.stack && !tt_transport_hook && !tth_hook && !thu_hook);
    CHECK(!tte_refresh_retained && !ttn_actor_runtime);
    CHECK(tta_select_clear_worker_ready(context,generation));
    CHECK(tta_select_clear_hwnd_ownership_ready(generation));
    CHECK(!tta_select_clear_worker_ready(0,generation) && !tta_select_clear_worker_ready(1u,generation));
    CHECK(!tta_select_clear_worker_ready(context,generation+1) &&
        !tta_select_clear_hwnd_ownership_ready(generation+1));
    for(unsigned i=0;i<sizeof(enabled)/sizeof(enabled[0]);++i) {
        InterlockedExchange(enabled[i],1);
        CHECK(!tta_select_clear_worker_ready(context,generation) &&
            !tta_select_clear_hwnd_ownership_ready(generation));
        CHECK(InterlockedCompareExchange(enabled[i],0,0)==1); /* Never heal/reset a refusal. */
        InterlockedExchange(enabled[i],0);
    }
    BOOL *worker_owned[]={&tt_access.issued_active,&tt_access.issued_request_pinned,
        &tt_access.publication_ready,&tt_access.publication_prepared,&tt_access.publishing,
        &tt_access.ui_job_owned,&tt_access.ui_hwnd_running};
    for(unsigned i=0;i<sizeof(worker_owned)/sizeof(worker_owned[0]);++i) {
        *worker_owned[i]=TRUE;CHECK(!tta_select_clear_worker_ready(context,generation));
        CHECK(*worker_owned[i]);*worker_owned[i]=FALSE;
    }
    tt_access.issued_provider=(TnpTxn *)(uintptr_t)1u;
    CHECK(!tta_select_clear_worker_ready(context,generation));tt_access.issued_provider=NULL;
    TtStack *stack=calloc(1,sizeof(*stack));CHECK(stack!=NULL);tt_access.ui.stack=stack;
    stack->depth=1u;CHECK(!tta_select_clear_worker_ready(context,generation));stack->depth=0u;
    tt_access.ui.pending.kind=TT_UI_REQUEST_ROOT;CHECK(!tta_select_clear_worker_ready(context,generation));
    tt_access.ui.pending.kind=TT_UI_REQUEST_CHILD;CHECK(!tta_select_clear_worker_ready(context,generation));
    tt_access.ui.pending.kind=TT_UI_REQUEST_NONE;
    /* An HWND operation owns presentation: do not dereference even its stack. */
    tt_access.ui.stack=(TtStack *)(uintptr_t)1u;tt_access.ui_job_owned=TRUE;
    CHECK(!tta_select_clear_worker_ready(context,generation));tt_access.ui_job_owned=FALSE;
    tt_access.ui_hwnd_running=TRUE;CHECK(!tta_select_clear_worker_ready(context,generation));
    tt_access.ui_hwnd_running=FALSE;tt_access.ui.stack=NULL;free(stack);
    unsigned *phase[]={&tt_transport_state.phase,&tth_state.phase,&thu_state.phase};
    SRWLOCK *locks[]={&tt_transport_lock,&tth_lock,&thu_lock};
    volatile LONG *callbacks[]={&tt_transport_callbacks,&tth_callbacks,&thu_callbacks};
    const unsigned stages[3][4]={{TT_TRANSPORT_QUEUED,TT_TRANSPORT_EXECUTING,TT_TRANSPORT_WAITING,TT_TRANSPORT_DONE},
        {TTH_QUEUED,TTH_EXECUTING,TTH_DONE,TTH_DONE},{THU_QUEUED,THU_EXECUTING,THU_DONE,THU_DONE}};
    for(unsigned i=0;i<3u;++i) {
        CHECK(!*phase[i] && !InterlockedCompareExchange(callbacks[i],0,0));
        for(unsigned j=0;j<4u;++j) {
            AcquireSRWLockExclusive(locks[i]);*phase[i]=stages[i][j];ReleaseSRWLockExclusive(locks[i]);
            CHECK(!tta_select_clear_worker_ready(context,generation) &&
                !tta_select_clear_hwnd_ownership_ready(generation));
            CHECK(*phase[i]==stages[i][j]); /* DONE is not reaped by this guard. */
        }
        AcquireSRWLockExclusive(locks[i]);*phase[i]=0u;ReleaseSRWLockExclusive(locks[i]);
        InterlockedExchange(callbacks[i],1);
        CHECK(!tta_select_clear_worker_ready(context,generation) &&
            !tta_select_clear_hwnd_ownership_ready(generation));
        CHECK(InterlockedCompareExchange(callbacks[i],0,0)==1);InterlockedExchange(callbacks[i],0);
        CHECK(TryAcquireSRWLockExclusive(locks[i]));ReleaseSRWLockExclusive(locks[i]);
    }
    /* Drain alone cannot release an interrupted native factory/cache owner.
     * Test both ends of each resident table, including an unrelated root. */
    const unsigned layers[]={0u,TTE_LAYER_LIMIT-1u},roots[]={0u,TTE_ROOT_OWNER_LIMIT-1u};
    for(unsigned i=0;i<2u;++i) {
        unsigned at=layers[i];CHECK(!tte_cache_pool[at].quarantined);
        tte_cache_pool[at].quarantined=TRUE;
        CHECK(tta_select_clear_worker_ready(context,generation) &&
            !tta_select_clear_hwnd_ownership_ready(generation) && tte_cache_pool[at].quarantined);
        tte_cache_pool[at].quarantined=FALSE;
        CHECK(!tte_root_owner[roots[i]].state.quarantined);tte_root_owner[roots[i]].state.quarantined=TRUE;
        CHECK(tta_select_clear_worker_ready(context,generation) &&
            !tta_select_clear_hwnd_ownership_ready(generation) && tte_root_owner[roots[i]].state.quarantined);
        tte_root_owner[roots[i]].state.quarantined=FALSE;
        BOOL built=tnp_nested_ledger[at].build_attempted,settled=tnp_nested_ledger[at].settled;
        tnp_nested_ledger[at].build_attempted=TRUE;tnp_nested_ledger[at].settled=FALSE;
        CHECK(!tta_select_clear_hwnd_ownership_ready(generation) && tnp_nested_ledger[at].build_attempted);
        tnp_nested_ledger[at].settled=TRUE;CHECK(tta_select_clear_hwnd_ownership_ready(generation));
        tnp_nested_ledger[at].build_attempted=built;tnp_nested_ledger[at].settled=settled;
    }
    tte_refresh_retained=(TteRefreshScratch *)(uintptr_t)1u;
    CHECK(tta_select_clear_worker_ready(context,generation) && !tta_select_clear_hwnd_ownership_ready(generation));
    CHECK(tte_refresh_retained==(TteRefreshScratch *)(uintptr_t)1u);tte_refresh_retained=NULL;
    ttn_actor_runtime=&ttn_runtime[0];
    CHECK(tta_select_clear_worker_ready(context,generation) && !tta_select_clear_hwnd_ownership_ready(generation));
    ttn_actor_runtime=NULL;
    for(unsigned i=0;i<TTN_CONTEXT_LIMIT;++i) {
        TtnRuntime *runtime=&ttn_runtime[i];
        CHECK(!runtime->transaction && !runtime->quarantined && !runtime->timer && !runtime->maintenance);
        runtime->quarantined=TRUE;CHECK(!tta_select_clear_hwnd_ownership_ready(generation));runtime->quarantined=FALSE;
        runtime->timer=1u;CHECK(!tta_select_clear_hwnd_ownership_ready(generation));runtime->timer=0u;
        runtime->maintenance=1u;CHECK(!tta_select_clear_hwnd_ownership_ready(generation));runtime->maintenance=0u;
        runtime->maintenance=3u;CHECK(!tta_select_clear_hwnd_ownership_ready(generation));runtime->maintenance=0u;
        runtime->maintenance=5u;CHECK(!tta_select_clear_hwnd_ownership_ready(generation));runtime->maintenance=0u;
        runtime->maintenance=4u;CHECK(!tta_select_clear_hwnd_ownership_ready(generation));
        runtime->maintenance_add_confirmed=TRUE;CHECK(tta_select_clear_hwnd_ownership_ready(generation));
        runtime->maintenance=0u;runtime->maintenance_add_confirmed=FALSE;
    }
    TnpTxn *transaction=calloc(1,sizeof(*transaction));CHECK(transaction!=NULL);
    TtnRuntime *runtime=&ttn_runtime[TTN_CONTEXT_LIMIT-1u];runtime->context=context;
    runtime->transaction=(TnpTxn *)(uintptr_t)1u;
    CHECK(tta_select_clear_worker_ready(context,generation)); /* Worker never touches this owned pointer. */
    runtime->transaction=transaction;transaction->pair_safe=TRUE;transaction->phase=TNP_START;
    CHECK(tta_select_clear_hwnd_ownership_ready(generation));
    transaction->started=TRUE;CHECK(!tta_select_clear_hwnd_ownership_ready(generation));transaction->started=FALSE;
    for(unsigned phase_value=TNP_WAIT_INITIAL_HIDDEN;phase_value<TNP_DONE;++phase_value) {
        transaction->phase=(TnpPhase)phase_value;
        CHECK(!tta_select_clear_hwnd_ownership_ready(generation) && transaction->phase==(TnpPhase)phase_value);
    }
    transaction->phase=TNP_QUARANTINE;
    CHECK(!tta_select_clear_hwnd_ownership_ready(generation) && tta_select_clear_transports_idle());
    transaction->phase=TNP_SYNC_PAIR;
    CHECK(!tta_select_clear_hwnd_ownership_ready(generation) && tta_select_clear_transports_idle());
    transaction->phase=TNP_DONE;transaction->started=TRUE;transaction->prepared.custom=TRUE;
    CHECK(!tta_select_clear_hwnd_ownership_ready(generation));transaction->settled=TRUE;
    runtime->registered=TRUE;runtime->list_owner=context;runtime->maintenance=2u;
    runtime->maintenance_add_confirmed=TRUE;
    transaction->pair.pre_id=101u;transaction->pair.post_id=102u;transaction->aborted=TRUE;
    transaction->result=TTE_STALE;transaction->abort_reason=TT_TRANSPORT_CANCELLED;
    CHECK(tta_select_clear_hwnd_ownership_ready(generation)); /* Healthy historical inactive registered pair. */
    CHECK(runtime->registered && runtime->maintenance==2u && transaction->pair.pre_id==101u && transaction->settled);
    volatile LONG *transaction_busy[]={&transaction->observer.active,&transaction->observer.lock,
        &transaction->reader.lock,&transaction->wake_enabled};
    for(unsigned i=0;i<4u;++i) {
        InterlockedExchange(transaction_busy[i],1);
        CHECK(!tta_select_clear_hwnd_ownership_ready(generation) && InterlockedCompareExchange(transaction_busy[i],0,0)==1);
        InterlockedExchange(transaction_busy[i],0);
    }
    transaction->faulted=TRUE;CHECK(!tta_select_clear_hwnd_ownership_ready(generation) && transaction->faulted);transaction->faulted=FALSE;
    transaction->armed=TRUE;CHECK(!tta_select_clear_hwnd_ownership_ready(generation) && transaction->armed);transaction->armed=FALSE;
    transaction->pair_safe=FALSE;CHECK(!tta_select_clear_hwnd_ownership_ready(generation));transaction->pair_safe=TRUE;
    transaction->prepared.custom=FALSE;transaction->settled=FALSE;
    CHECK(tta_select_clear_hwnd_ownership_ready(generation)); /* Plain DONE needs no custom-cache settlement. */
    ZeroMemory(runtime,sizeof(*runtime));SecureZeroMemory(transaction,sizeof(*transaction));free(transaction);
    CHECK(tta_select_clear_worker_ready(context,generation) && tta_select_clear_hwnd_ownership_ready(generation));
    /* A native Clear fault poisons both action routes, including independent
     * Alt+T. The setter must leave interrupted ownership and transport alone. */
    tt_access.publication_ready=TRUE;tte_cache_pool[TTE_LAYER_LIMIT-1u].quarantined=TRUE;
    AcquireSRWLockExclusive(&tt_transport_lock);tt_transport_state.phase=TT_TRANSPORT_WAITING;ReleaseSRWLockExclusive(&tt_transport_lock);
    tta_select_clear_faulted();
    CHECK(InterlockedCompareExchange(&activation_disabled,0,0)==1 &&
        InterlockedCompareExchange(&ttn_native_disabled,0,0)==1 &&
        InterlockedCompareExchange(&tt_transport_disabled,0,0)==1);
    CHECK(tt_access.publication_ready && tte_cache_pool[TTE_LAYER_LIMIT-1u].quarantined &&
        tt_transport_state.phase==TT_TRANSPORT_WAITING);
    for(unsigned i=0;i<sizeof(enabled)/sizeof(enabled[0]);++i)
        if(enabled[i]!=&activation_disabled && enabled[i]!=&ttn_native_disabled && enabled[i]!=&tt_transport_disabled)
            CHECK(!InterlockedCompareExchange(enabled[i],0,0));
    tt_access.publication_ready=FALSE;tte_cache_pool[TTE_LAYER_LIMIT-1u].quarantined=FALSE;
    AcquireSRWLockExclusive(&tt_transport_lock);tt_transport_state.phase=TT_TRANSPORT_IDLE;ReleaseSRWLockExclusive(&tt_transport_lock);
    CHECK(!tta_select_clear_worker_ready(context,generation) && !tta_select_clear_hwnd_ownership_ready(generation));
    for(unsigned i=0;i<sizeof(enabled)/sizeof(enabled[0]);++i)InterlockedExchange(enabled[i],saved[i]);
    InterlockedExchange(&pause_generation,saved_generation);
}
static void test_tooltip_select_clear_request_owner(void) {
    ActivationRequest *request=calloc(1,sizeof(*request)),*saved=malloc(sizeof(*saved));CHECK(request && saved);
    request->map_action=request->map_select_action=TRUE;request->map_kind=MP_LIST;request->entry_id=108u;
    request->token=17u;request->map_read_serial=19u;request->map_context=(uintptr_t)tt_frame_context;
    request->window=(HWND)(uintptr_t)1u;request->thread=GetCurrentThreadId();request->generation=47;
    request->sent=GetTickCount();request->map_model=0x12340u;request->map_owner=0x12350u;
    wcscpy(request->label,L"Wybór kraju");
    AcquireSRWLockExclusive(&activation_lock);*saved=activation_request;LONG saved_phase=activation_phase;
    activation_request=*request;activation_phase=ACT_EXECUTING;ReleaseSRWLockExclusive(&activation_lock);
    CHECK(tta_select_clear_request_owned(request));
    CHECK(TryAcquireSRWLockExclusive(&activation_lock));ReleaseSRWLockExclusive(&activation_lock);
    const LONG phases[]={ACT_IDLE,ACT_QUEUED,ACT_DONE};
    for(unsigned i=0;i<3u;++i) {
        AcquireSRWLockExclusive(&activation_lock);activation_phase=phases[i];ReleaseSRWLockExclusive(&activation_lock);
        CHECK(!tta_select_clear_request_owned(request));
    }
    AcquireSRWLockExclusive(&activation_lock);activation_phase=ACT_EXECUTING;ReleaseSRWLockExclusive(&activation_lock);
    BOOL *other[]={&request->menu_action,&request->confirmed,&request->dlc_mods_action,&request->dlc_mods_open,
        &request->dlc_warning_action,&request->credits_back,&request->achievements_action,&request->create_action,
        &request->login_action,&request->profile_action,&request->settings_action,&request->settings_input_action,
        &request->load_game_action,&request->new_game_action,&request->recommended_action,&request->legal_action,
        &request->am_action,&request->map_read_action,&request->map_overview_read,&request->map_content_category_action,
        &request->map_panel_action,&request->map_start_action,&request->map_rules_action,&request->map_rules_control,
        &request->map_list_close_action};
    for(unsigned i=0;i<sizeof(other)/sizeof(other[0]);++i) {
        *other[i]=TRUE;
        CHECK(!tta_select_clear_family(request) && !tta_select_clear_hwnd_ready(request));*other[i]=FALSE;
    }
    request->map_kind=MP_BACK;CHECK(!tta_select_clear_hwnd_ready(request));request->map_kind=MP_LIST;
    request->map_action=FALSE;CHECK(!tta_select_clear_hwnd_ready(request));request->map_action=TRUE;
    request->map_select_action=FALSE;CHECK(!tta_select_clear_hwnd_ready(request));request->map_select_action=TRUE;
    request->token=0;CHECK(!tta_select_clear_hwnd_ready(request));request->token=17u;
    request->map_read_serial=0;CHECK(!tta_select_clear_hwnd_ready(request));request->map_read_serial=19u;
    request->map_context=0;CHECK(!tta_select_clear_hwnd_ready(request));request->map_context=(uintptr_t)tt_frame_context;
    request->window=NULL;CHECK(!tta_select_clear_hwnd_ready(request));request->window=(HWND)(uintptr_t)1u;
    request->thread=0;CHECK(!tta_select_clear_hwnd_ready(request));request->thread=GetCurrentThreadId();
    CHECK(!tta_select_clear_hwnd_ready(NULL));
    /* The local family remains valid: only one field in its resident owner
     * changes. Full-copy equality must reject each mismatch, not just serial. */
    for(unsigned i=0;i<9u;++i) {
        AcquireSRWLockExclusive(&activation_lock);activation_request=*request;
        switch(i) {
            case 0:++activation_request.token;break;
            case 1:++activation_request.map_read_serial;break;
            case 2:++activation_request.map_context;break;
            case 3:activation_request.window=(HWND)(uintptr_t)2u;break;
            case 4:++activation_request.thread;break;
            case 5:++activation_request.generation;break;
            case 6:++activation_request.sent;break;
            case 7:++activation_request.map_model;break;
            default:++activation_request.map_owner;break;
        }
        ReleaseSRWLockExclusive(&activation_lock);CHECK(!tta_select_clear_request_owned(request));
    }
    ++request->thread;AcquireSRWLockExclusive(&activation_lock);activation_request=*request;ReleaseSRWLockExclusive(&activation_lock);
    CHECK(tta_select_clear_request_owned(request) && !tta_select_clear_hwnd_ready(request)); /* Wrong caller thread, no HWND needed. */
    AcquireSRWLockExclusive(&activation_lock);activation_request=*saved;activation_phase=saved_phase;ReleaseSRWLockExclusive(&activation_lock);
    SecureZeroMemory(request,sizeof(*request));SecureZeroMemory(saved,sizeof(*saved));free(request);free(saved);
}
#include "pdx_string_fixture.inc"
#include "menu_info_selftest.inc"
#include "credits_content_selftest.inc"
static unsigned char objects[26][0x500];
static uintptr_t children[26][8];
static unsigned char tester_objects[11][0x500];
static uintptr_t tester_children[11][8];
static unsigned char loading_objects[9][0x500];
static uintptr_t loading_children[9][8];
static void word(unsigned n, unsigned offset, uint32_t value) { memcpy(objects[n] + offset, &value, 4); }
static void ptr(unsigned n, unsigned offset, uintptr_t value) { memcpy(objects[n] + offset, &value, 8); }
static uintptr_t address(unsigned n) { return (uintptr_t)objects[n]; }
static uintptr_t tester_address(unsigned n) { return (uintptr_t)tester_objects[n]; }
static uintptr_t loading_address(unsigned n) { return (uintptr_t)loading_objects[n]; }
static void init_object(unsigned n, uintptr_t vt, uintptr_t parent, const char *name) {
    ptr(n, 0, vt); ptr(n, 0xF0, parent); ptr(n, 0xF8, (uintptr_t)children[n]);
    if (name) strcpy((char *)objects[n] + 0x198, name);
}
static void init_tester_object(unsigned n, uintptr_t vt, uintptr_t parent, const char *name) {
    memcpy(tester_objects[n], &vt, 8);
    memcpy(tester_objects[n] + 0xF0, &parent, 8);
    uintptr_t array = (uintptr_t)tester_children[n];
    memcpy(tester_objects[n] + 0xF8, &array, 8);
    if (name) strcpy((char *)tester_objects[n] + 0x198, name);
}
static void tester_count(unsigned n, uint32_t count) {
    memcpy(tester_objects[n] + 0x104, &count, 4);
}
static void set_tester_text(unsigned n, const WCHAR *value, char *storage, size_t capacity) {
    int count = WideCharToMultiByte(CP_UTF8, 0, value, -1, storage, (int)capacity, NULL, NULL);
    CHECK(count > 0 && (size_t)count <= capacity);
    fixture_pdx(tester_objects[n]+0x3C8,storage);
}
static void init_loading_object(unsigned n, uintptr_t vt, uintptr_t parent,
                                const char *name, uint32_t count) {
    uintptr_t array = (uintptr_t)loading_children[n];
    memcpy(loading_objects[n], &vt, sizeof(vt));
    memcpy(loading_objects[n] + 0xF0, &parent, sizeof(parent));
    memcpy(loading_objects[n] + 0xF8, &array, sizeof(array));
    memcpy(loading_objects[n] + 0x104, &count, sizeof(count));
    if (name) strcpy((char *)loading_objects[n] + 0x198, name);
}
static unsigned char frontend_objects[7][0x500],frontend_contexts[2][0x500];
static uintptr_t frontend_children[7][4];
static uintptr_t frontend_address(unsigned index) {return (uintptr_t)frontend_objects[index];}
static void frontend_ptr(void *object,unsigned offset,uintptr_t value) {memcpy((char *)object+offset,&value,8);}
static void frontend_word(void *object,unsigned offset,uint32_t value) {memcpy((char *)object+offset,&value,4);}
static void frontend_object(unsigned index,uintptr_t vt,uintptr_t parent,const char *name,unsigned count) {
    frontend_ptr(frontend_objects[index],0,vt);frontend_ptr(frontend_objects[index],0xF0,parent);
    frontend_ptr(frontend_objects[index],0xF8,(uintptr_t)frontend_children[index]);
    frontend_word(frontend_objects[index],0x104,count);strcpy((char *)frontend_objects[index]+0x198,name);
}
static void setup_frontend_roots(uintptr_t base) {
    memset(objects,0,sizeof(objects));memset(children,0,sizeof(children));
    memset(frontend_objects,0,sizeof(frontend_objects));memset(frontend_contexts,0,sizeof(frontend_contexts));
    memset(frontend_children,0,sizeof(frontend_children));memset(navigation_root_table,0,sizeof(navigation_root_table));
    navigation_root_table_enabled=TRUE;navigation_root_table_reads=navigation_root_table_mutate_after=0;
    frontend_object(0,base+WIDGET_VTABLE_RVA,0,"_root_",3);
    frontend_object(1,base+WIDGET_VTABLE_RVA,frontend_address(0),"_tools_dialog_",0);
    frontend_object(2,base+WIDGET_VTABLE_RVA,frontend_address(0),"_layer_",1);
    frontend_object(3,base+WIDGET_VTABLE_RVA,frontend_address(0),"windows_layer",2);
    frontend_object(4,base+WIDGET_VTABLE_RVA,0,"_root_",1);
    frontend_object(5,base+WIDGET_VTABLE_RVA,frontend_address(4),"_tools_dialog_",0);
    frontend_object(6,base+WINDOW_VTABLE_RVA,frontend_address(1),"unknown_modal",0);
    frontend_children[0][0]=frontend_address(1);frontend_children[0][1]=frontend_address(2);
    frontend_children[0][2]=frontend_address(3);frontend_children[2][0]=address(0);
    frontend_children[3][0]=address(23);frontend_children[3][1]=address(24);
    frontend_children[4][0]=frontend_address(5);
    for(unsigned i=0;i<2u;++i) {
        uintptr_t root=frontend_address(i?4u:0u),context=(uintptr_t)frontend_contexts[i];
        frontend_ptr(frontend_contexts[i],0xD8,root);frontend_ptr((void *)root,0xE0,context);
        frontend_ptr(navigation_root_table,i*16u,context);navigation_root_table[i*16u+8u]=1;
    }
    init_object(0,base+UBER_WIDGET_VTABLE_RVA,frontend_address(2),"mainmenu_panel");
    init_object(1,base+WIDGET_VTABLE_RVA,address(0),"main_buttons");
    init_object(2,base+WIDGET_VTABLE_RVA,address(0),"other_buttons");
    children[0][0]=address(1);children[0][1]=address(2);word(0,0x104,2);
    word(1,0x104,6);word(2,0x104,4);
    for(unsigned i=0;i<MENU_COUNT;++i) {
        unsigned button=i+3u,label=i+13u,group=i<6u?1u:2u;
        children[group][i<6u?i:i-6u]=address(button);
        init_object(button,base+BUTTON_VTABLE_RVA,address(group),button_names[i]);
        children[button][0]=address(label);word(button,0x104,1);
        init_object(label,base+TEXT_VTABLE_RVA,address(button),"label");
        fixture_pdx(objects[label]+0x3C8,label_texts[i]);
    }
    init_object(23,base+WINDOW_VTABLE_RVA,frontend_address(3),"jomini_settings_window");
    init_object(24,base+WINDOW_VTABLE_RVA,frontend_address(3),"achievements_window");
    word(23,0xD8,0x4018u);word(24,0xD8,0x24018u);
}
static unsigned long __stdcall frontend_speech_unavailable(void) {return 1;}
/* Real discovery and ld error reservation, plus the worker's production ACK
 * predicate. AutoRun, HWND activation and NVDA remain outside this fixture. */
static void test_frontend_recovery(uintptr_t base) {
    static Menu fresh;Tester tester={0};LoadingProbe probe={0};BOOL empty=TRUE;
    WCHAR labels[MENU_COUNT][64];uintptr_t view=1;
    setup_frontend_roots(base);
    CHECK(discover_context(&fresh,&tester,&probe,&empty,FALSE)==DISCOVERY_MENU);
    CHECK(fresh.root_snapshot && fresh.count==MENU_COUNT && fresh.found.tool_dialog_count==2u && !empty);
    CHECK(gui_roots_match_found(&fresh.found) && read_menu(&fresh,labels)==CONTEXT_MENU && !scan_last_bytes);
    CHECK(ld_find_view_checked(&fresh,&view) && !view);
    word(23,0xD8,0x4000u); /* Open Settings is a supported blocked frontend. */
    CHECK(discover_context(&fresh,&tester,&probe,&empty,FALSE)==DISCOVERY_MENU);
    CHECK(fresh.root_snapshot && gui_roots_match_found(&fresh.found) &&
          read_menu(&fresh,labels)==CONTEXT_BLOCKED && !scan_last_bytes);
    LoadGameUi load={0};BOOL returned=TRUE;
    Speech silent={0};silent.test=frontend_speech_unavailable;silent.cancel=frontend_speech_unavailable;
    CHECK(!ld_step(&load,NULL,&fresh,&silent,&returned) && !returned && !load.notice);
    CHECK(!menu_load_game_ack(7u,&load));
    /* A changed root invalidates an existing snapshot and a new narrow read. */
    frontend_ptr(frontend_contexts[1],0xD8,frontend_address(0));
    CHECK(!gui_roots_match_found(&fresh.found) && read_menu(&fresh,labels)==CONTEXT_LOST);
    view=1;CHECK(!ld_find_view_checked(&fresh,&view) && !view);
    CHECK(discover_context(&fresh,&tester,&probe,&empty,FALSE)==DISCOVERY_NONE && !fresh.root_snapshot && !fresh.count);
    setup_frontend_roots(base);navigation_root_table_mutate_after=1;
    CHECK(discover_context(&fresh,&tester,&probe,&empty,FALSE)==DISCOVERY_NONE && !fresh.root_snapshot && !scan_last_bytes);
    CHECK(navigation_root_table_reads>=2u);
    /* An unknown tools modal blocks the prior menu and cannot become a tester. */
    setup_frontend_roots(base);
    CHECK(discover_context(&fresh,&tester,&probe,&empty,FALSE)==DISCOVERY_MENU);
    frontend_children[1][0]=frontend_address(6);frontend_word(frontend_objects[1],0x104,1);
    CHECK(gui_roots_match_found(&fresh.found) && !tool_dialogs_empty(&fresh.found) &&
          read_menu(&fresh,labels)==CONTEXT_BLOCKED);
    CHECK(discover_context(&fresh,&tester,&probe,&empty,FALSE)==DISCOVERY_NONE && !fresh.root_snapshot && !scan_last_bytes);
    /* A load graph refusal may reserve input, but cannot acknowledge Settings
     * or even Load until its own successful current presentation exists. */
    LoadGameDocument document={0};load=(LoadGameUi){0};load.document=&document;
    load.view=address(0);load.model=address(1);load.list=address(2);load.announced=TRUE;
    document.loaded=TRUE;document.layout.view=load.view;
    document.model.address=load.model;document.model.list=load.list;
    CHECK(menu_load_game_ack(2u,&load) && !menu_load_game_ack(7u,&load));
    load.pending=TRUE;CHECK(!menu_load_game_ack(2u,&load));load.pending=FALSE;
    load.awaiting=TRUE;CHECK(!menu_load_game_ack(2u,&load));load.awaiting=FALSE;
    load.notice=TRUE;CHECK(!menu_load_game_ack(2u,&load));load.notice=FALSE;
    document.loaded=FALSE;CHECK(!menu_load_game_ack(2u,&load));document.loaded=TRUE;
    ++document.layout.view;CHECK(!menu_load_game_ack(2u,&load));document.layout.view=load.view;
    ++document.model.address;CHECK(!menu_load_game_ack(2u,&load));document.model.address=load.model;
    ++document.model.list;CHECK(!menu_load_game_ack(2u,&load));document.model.list=load.list;
    fresh.root_snapshot=FALSE;input_ready=TRUE;returned=TRUE;
    CHECK(ld_step(&load,NULL,&fresh,&silent,&returned));
    CHECK(!load.announced && !input_ready && !returned &&
          !menu_load_game_ack(7u,&load) && !menu_load_game_ack(2u,&load));
    navigation_root_table_enabled=FALSE;navigation_root_table_mutate_after=0;
}
static void set_loading_phase_fields(const uint16_t low[LOADING_PROBE_OBJECTS],
                                     uint32_t alpha) {
    static const unsigned object[LOADING_PROBE_OBJECTS] = {3, 4, 6, 5, 8};
    static const uint32_t high[LOADING_PROBE_OBJECTS] = {
        0xF8C00000u, 0u, 0xE7C00000u, 0u, 0x46100000u
    };
    unsigned i;
    for (i = 0; i < LOADING_PROBE_OBJECTS; ++i) {
        uint32_t state = high[i] | low[i];
        memcpy(loading_objects[object[i]] + 0xD8, &state, sizeof(state));
        memcpy(loading_objects[object[i]] + (i == 0 ? 0x110 : 0x114),
               &alpha, sizeof(alpha));
    }
}
static void test_early_loading_probe(uintptr_t base) {
    static const uint16_t early[LOADING_PROBE_OBJECTS] = {
        0x4022u, 0x4022u, 0x4022u, 0x403Au, 0x402Au
    };
    static const uint16_t active[LOADING_PROBE_OBJECTS] = {
        0x4020u, 0x4020u, 0x4020u, 0x4038u, 0x4028u
    };
    static const uint16_t ready[LOADING_PROBE_OBJECTS] = {
        0x4020u, 0x4038u, 0x4028u, 0x4020u, 0x4020u
    };
    static const uint16_t absent[LOADING_PROBE_OBJECTS] = {
        0x4038u, 0x4038u, 0x4028u, 0x4028u, 0x4028u
    };
    LoadingProbe probe, phase_probe;
    uintptr_t wrong;
    uint32_t state;
    init_loading_object(0, base + 0x1234, 0, "_root_", 1);
    init_loading_object(1, base + 0x1234, loading_address(0), "_layer_", 1);
    init_loading_object(2, base + LOADING_PROBE_UBER_WIDGET_RVA,
                        loading_address(1), "mainmenu_panel", 1);
    init_loading_object(3, base + LOADING_PROBE_UBER_WIDGET_RVA,
                        loading_address(2), "preloading_widget", 2);
    init_loading_object(4, base + LOADING_PROBE_HBOX_RVA,
                        loading_address(3), NULL, 2);
    init_loading_object(5, base + LOADING_PROBE_VBOX_RVA,
                        loading_address(3), NULL, 1);
    init_loading_object(6, base + TEXT_VTABLE_RVA,
                        loading_address(4), "loading_ingame_resources", 0);
    init_loading_object(7, base + 0x1234,
                        loading_address(4), "loading_indicator", 0);
    init_loading_object(8, base + TEXT_VTABLE_RVA,
                        loading_address(5), "transition_ready_to_commit", 0);
    loading_children[0][0] = loading_address(1);
    loading_children[1][0] = loading_address(2);
    loading_children[2][0] = loading_address(3);
    loading_children[3][0] = loading_address(4);
    loading_children[3][1] = loading_address(5);
    loading_children[4][0] = loading_address(7);
    loading_children[4][1] = loading_address(6);
    loading_children[5][0] = loading_address(8);
    fixture_pdx(loading_objects[6]+0x3C8,"loading");
    /* The adjacent ready label has no bytes yet. Structural identity is enough
     * to begin a diagnostic trace while the loading label is stable. */
    CHECK(loading_probe_discover(loading_address(2), &probe));
    CHECK(probe.loading_text == loading_address(6) &&
          probe.ready_text == loading_address(8) &&
          wcscmp(probe.loading_label, L"loading") == 0);
    CHECK(loading_probe_validate(&probe));
    fixture_pdx(loading_objects[8]+0x3C8,"Ready");
    CHECK(loading_probe_validate(&probe)); /* Ready text may arrive later. */
    wrong = 1;
    memset(loading_objects[8] + 0x3C8, 0, 64);
    memcpy(loading_objects[8] + 0x3C8, &wrong, sizeof(wrong));
    CHECK(loading_probe_validate(&probe)); /* Or be temporarily unreadable. */
    wrong = 0;
    memcpy(loading_objects[8], &wrong, sizeof(wrong));
    CHECK(!loading_probe_validate(&probe)); /* The ready node's type is required. */
    wrong = base + TEXT_VTABLE_RVA;
    memcpy(loading_objects[8], &wrong, sizeof(wrong));
    loading_children[5][0] = loading_address(6);
    CHECK(!loading_probe_validate(&probe)); /* Reciprocal child link is required. */
    loading_children[5][0] = loading_address(8);
    memset(loading_objects[6] + 0x3C8, 0, 64);
    CHECK(!loading_probe_validate(&probe)); /* Empty loading label is rejected. */
    fixture_pdx(loading_objects[6]+0x3C8,"changed");
    CHECK(!loading_probe_validate(&probe)); /* Stable loading label is identity. */
    fixture_pdx(loading_objects[6]+0x3C8,"loading");
    CHECK(loading_probe_validate(&probe));
    /* Bind the per-object high bits in the observed early, unknown state.
     * Only the three paired screen states may later produce a known phase. */
    set_loading_phase_fields(early, 0x3F800000u);
    CHECK(loading_probe_discover(loading_address(2), &phase_probe));
    CHECK(loading_probe_phase(&phase_probe) == LOADING_PHASE_UNKNOWN);
    set_loading_phase_fields(active, 0x3F800000u);
    CHECK(loading_probe_phase(&phase_probe) == LOADING_PHASE_ACTIVE);
    set_loading_phase_fields(ready, 0x3F800000u);
    CHECK(loading_probe_phase(&phase_probe) == LOADING_PHASE_UNKNOWN);
    fixture_pdx(loading_objects[8]+0x3C8,"Ready");
    CHECK(loading_probe_phase(&phase_probe) == LOADING_PHASE_READY);
    set_loading_phase_fields(absent, 0u);
    CHECK(loading_probe_phase(&phase_probe) == LOADING_PHASE_ABSENT);
    set_loading_phase_fields(active, 0x3F800000u);
    CHECK(loading_probe_phase(&phase_probe) == LOADING_PHASE_ACTIVE);
    state = 0u;
    memcpy(loading_objects[4] + 0x114, &state, sizeof(state));
    CHECK(loading_probe_phase(&phase_probe) == LOADING_PHASE_UNKNOWN);
    set_loading_phase_fields(active, 0x3F800000u);
    state = 0xE7C14020u;
    memcpy(loading_objects[6] + 0xD8, &state, sizeof(state));
    CHECK(loading_probe_phase(&phase_probe) == LOADING_PHASE_UNKNOWN);
    set_loading_phase_fields(active, 0x3F800000u);
    fixture_pdx(loading_objects[6]+0x3C8,"changed");
    CHECK(loading_probe_phase(&phase_probe) == LOADING_PHASE_UNKNOWN);
}
static Menu menu;
static Found initial;
static Found cached_snapshot;
/* Run the real queue/held decoder and unavailable-Enter boundary without
 * installing a hook or reading real key state. Only those scalar inputs
 * normally sampled by the hook are supplied by this fixture. */
static BOOL unavailable_input_event(DWORD key,BOOL down,BOOL up,BOOL game_foreground,
    BOOL window_match,BOOL paused,BOOL modifiers,DWORD age,BOOL injected) {
    AcquireSRWLockExclusive(&input_lock);
    BOOL context=input_context_key(key,input_credits_mode);
    BOOL allowed=input_allowed(input_ready && !paused,window_match,modifiers,age) && context;
    InputUnavailableSnapshot sample=input_unavailable_sample(input_ready,window_match,
        context,input_credits_mode,age,injected);
    BOOL was_held=held[4];
    BOOL consume=navigation_event(key,down,up,allowed);
    if(input_unavailable_event_locked(key,down,game_foreground,paused,modifiers,allowed,was_held,&sample))consume=TRUE;
    ReleaseSRWLockExclusive(&input_lock);return consume;
}
static void test_unavailable_enter_snapshot(void) {
    InputUnavailableSnapshot sample={0},first={0};
    ZeroMemory(held,sizeof(held));ZeroMemory(swallowed,sizeof(swallowed));queue_count=0;
    enter_unavailable_notice=0;ZeroMemory(&enter_unavailable_snapshot,sizeof(enter_unavailable_snapshot));
    input_ready=TRUE;input_credits_mode=INPUT_MODE_RULES;input_tick=1234u;
    last_input_tick=5678u;
    CHECK(unavailable_input_event(VK_RETURN,TRUE,FALSE,TRUE,TRUE,FALSE,FALSE,299u,FALSE));
    CHECK(queue_count==1 && take_input()==NAV_ACTIVATE && !input_unavailable_take(&sample));
    CHECK(unavailable_input_event(VK_RETURN,FALSE,TRUE,TRUE,TRUE,FALSE,FALSE,300u,FALSE));
    DWORD original_tick=input_tick,original_key_tick=last_input_tick;
    CHECK(unavailable_input_event(VK_RETURN,TRUE,FALSE,TRUE,TRUE,FALSE,FALSE,300u,FALSE));
    CHECK(!queue_count && !take_input() && input_tick==original_tick && last_input_tick==original_key_tick);
    CHECK(input_unavailable_take(&sample) && sample.reason_bits==INPUT_UNAVAILABLE_AGE &&
        sample.mode==INPUT_MODE_RULES && sample.age_ms==300u && !sample.injected);
    CHECK(!enter_unavailable_notice && !enter_unavailable_snapshot.reason_bits &&
        !enter_unavailable_snapshot.mode && !enter_unavailable_snapshot.age_ms);
    first=sample;
    CHECK(unavailable_input_event(VK_RETURN,TRUE,FALSE,TRUE,TRUE,FALSE,FALSE,450u,TRUE));
    CHECK(!input_unavailable_take(&sample)); /* Held repeats do not report or enqueue again. */
    CHECK(unavailable_input_event(VK_RETURN,FALSE,TRUE,TRUE,TRUE,FALSE,FALSE,450u,TRUE));
    CHECK(!held[4] && !swallowed[4]);
    CHECK(unavailable_input_event(VK_RETURN,TRUE,FALSE,TRUE,TRUE,FALSE,FALSE,700u,TRUE));
    CHECK(unavailable_input_event(VK_RETURN,FALSE,TRUE,TRUE,TRUE,FALSE,FALSE,700u,TRUE));
    input_ready=FALSE;input_credits_mode=0;
    CHECK(unavailable_input_event(VK_RETURN,TRUE,FALSE,TRUE,FALSE,FALSE,FALSE,900u,FALSE));
    CHECK(input_unavailable_take(&sample) && sample.reason_bits==INPUT_UNAVAILABLE_AGE &&
        sample.mode==INPUT_MODE_RULES && sample.age_ms==700u && sample.injected);
    /* A second down before the worker takes the notice cannot replace the
     * first snapshot with a different gate failure or synthetic marker. */
    CHECK(unavailable_input_event(VK_RETURN,FALSE,TRUE,TRUE,FALSE,FALSE,FALSE,900u,FALSE));
    CHECK(unavailable_input_event(VK_RETURN,TRUE,FALSE,TRUE,FALSE,FALSE,FALSE,901u,FALSE));
    CHECK(input_unavailable_take(&sample) && sample.reason_bits==
        (INPUT_UNAVAILABLE_NOT_READY|INPUT_UNAVAILABLE_AGE|INPUT_UNAVAILABLE_WINDOW) &&
        sample.mode==0u && sample.age_ms==901u && !sample.injected);
    CHECK(input_unavailable_rules_poll(&sample,TRUE) && !input_unavailable_rules_poll(&sample,FALSE));
    CHECK(unavailable_input_event(VK_RETURN,FALSE,TRUE,TRUE,FALSE,FALSE,FALSE,901u,FALSE));
    sample=input_unavailable_sample(FALSE,FALSE,FALSE,0u,500u,FALSE);
    CHECK(sample.reason_bits==15u && !input_unavailable_take(&sample));
    CHECK(!input_unavailable_take(NULL));
    /* Modifiers, pause, another foreground and key-up retain their existing
     * forwarding/ownership rules and never produce an unavailable notice. */
    input_ready=TRUE;input_credits_mode=INPUT_MODE_RULES;
    for(unsigned kind=0;kind<3u;++kind) {
        BOOL modifiers=input_key_modifiers(VK_RETURN,INPUT_MODE_RULES,kind==0u,kind==1u,kind==2u);
        CHECK(modifiers && !unavailable_input_event(VK_RETURN,TRUE,FALSE,TRUE,TRUE,FALSE,modifiers,400u,FALSE));
        CHECK(!input_unavailable_take(&sample) && !queue_count);
        CHECK(!unavailable_input_event(VK_RETURN,FALSE,TRUE,TRUE,TRUE,FALSE,modifiers,400u,FALSE));
    }
    CHECK(!unavailable_input_event(VK_RETURN,TRUE,FALSE,TRUE,TRUE,TRUE,FALSE,400u,FALSE));
    CHECK(!input_unavailable_take(&sample) && !queue_count);
    CHECK(!unavailable_input_event(VK_RETURN,FALSE,TRUE,TRUE,TRUE,TRUE,FALSE,400u,FALSE));
    CHECK(!unavailable_input_event(VK_RETURN,TRUE,FALSE,FALSE,FALSE,FALSE,FALSE,400u,FALSE));
    CHECK(!input_unavailable_take(&sample) && !queue_count);
    CHECK(!unavailable_input_event(VK_RETURN,FALSE,TRUE,FALSE,FALSE,FALSE,FALSE,400u,FALSE));
    CHECK(input_unavailable_rules_poll(&first,TRUE));first.injected=TRUE;
    CHECK(input_unavailable_rules_poll(&first,TRUE));
    first.mode=INPUT_MODE_TOOLTIP;CHECK(!input_unavailable_rules_poll(&first,TRUE));
    first.mode=INPUT_MODE_MAP;CHECK(!input_unavailable_rules_poll(&first,TRUE));
    first.mode=INPUT_MODE_RULES;CHECK(!input_unavailable_rules_poll(&first,FALSE));
    CHECK(!input_unavailable_rules_poll(NULL,TRUE));
    CHECK(!queue_count && !take_input() && input_tick==original_tick && last_input_tick==original_key_tick);
    input_ready=FALSE;input_credits_mode=0;
}
int main(void) {
    test_credits_content();
    WCHAR labels[MENU_COUNT][64];
    static char warning[] = "Znaleziono nast\xC4\x99puj\xC4\x85" "ce b\xC5\x82\xC4\x99" "dy: 369 MB.";
    Found tester_found = {0};
    Tester tester, tester_again;
    WCHAR tester_speech[MAX_TESTER_SPEECH];
    WCHAR variant_message[MAX_TESTER_TEXT + 64];
    WCHAR decoded[MAX_TESTER_TEXT];
    char variant_title_bytes[256], variant_message_bytes[MAX_TESTER_TEXT + 64];
    char variant_button_bytes[256];
    uintptr_t base = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t layer_addr, array, window_children[3];
    uint32_t two = 2;
    static unsigned char layer[0x500];
    static unsigned char menu_layer[0x500];
    static unsigned char other_layer[0x500];
    uintptr_t other_child = address(25);
    uintptr_t menu_child = address(0);
    unsigned i;
    layer_addr = (uintptr_t)layer;
    window_children[0] = address(23); window_children[1] = address(24);
    array = (uintptr_t)window_children;
    memcpy(layer + 0xF8, &array, 8); memcpy(layer + 0x104, &two, 4);
    strcpy((char *)layer + 0x198, "windows_layer");
    array = (uintptr_t)&menu_child;
    memcpy(menu_layer + 0xF8, &array, 8);
    memcpy(menu_layer + 0x104, &(uint32_t){1}, 4);
    strcpy((char *)menu_layer + 0x198, "_layer_");
    init_tester_object(0, base + WIDGET_VTABLE_RVA, 0, "_root_");
    init_tester_object(1, base + WIDGET_VTABLE_RVA,
                       tester_address(0), "_tools_dialog_");
    tester_children[0][0] = tester_address(1);
    tester_children[0][1] = (uintptr_t)menu_layer;
    tester_count(0, 2);
    tester_count(1, 0);
    memcpy(menu_layer + 0xF0, &(uintptr_t){tester_address(0)}, sizeof(uintptr_t));
    init_object(0, base + UBER_WIDGET_VTABLE_RVA,
                (uintptr_t)menu_layer, "mainmenu_panel");
    init_object(1, base + 0x1234, address(0), "main_buttons");
    init_object(2, base + 0x1234, address(0), "other_buttons");
    children[0][0] = address(1); children[0][1] = address(2); word(0, 0x104, 2);
    word(1, 0x104, 6); word(2, 0x104, 4);
    for (i = 0; i < MENU_COUNT; ++i) {
        unsigned b = i + 3, t = i + 13, group = i < 6 ? 1 : 2;
        children[group][i < 6 ? i : i - 6] = address(b);
        init_object(b, base + BUTTON_VTABLE_RVA, address(group), button_names[i]);
        children[b][0] = address(t); word(b, 0x104, 1);
        init_object(t, base + TEXT_VTABLE_RVA, address(b), "label");
        fixture_pdx(objects[t]+0x3C8,label_texts[i]);
        if (i != 6) {
            CHECK(read_candidate(address(b), base + BUTTON_VTABLE_RVA, &menu.found.button[i]));
            menu.found.buttons[i] = 1;
        }
        CHECK(read_candidate(address(t), base + TEXT_VTABLE_RVA,
            &menu.found.textbox_candidates[menu.found.textbox_candidate_count++]));
    }
    init_object(23, base + WINDOW_VTABLE_RVA, layer_addr, "jomini_settings_window");
    init_object(24, base + WINDOW_VTABLE_RVA, layer_addr, "achievements_window");
    word(23, 0xD8, 0x4018); word(24, 0xD8, 0x24018);
    CHECK(read_candidate(address(23), base + WINDOW_VTABLE_RVA, &menu.found.settings));
    CHECK(read_candidate(address(24), base + WINDOW_VTABLE_RVA, &menu.found.achievements_candidates[0]));
    init_object(25, base + WINDOW_VTABLE_RVA, (uintptr_t)other_layer, "achievements_window");
    array = (uintptr_t)&other_child;
    memcpy(other_layer + 0xF8, &array, 8);
    memcpy(other_layer + 0x104, &(uint32_t){1}, 4);
    strcpy((char *)other_layer + 0x198, "windows_layer");
    CHECK(read_candidate(address(25), base + WINDOW_VTABLE_RVA, &menu.found.achievements_candidates[1]));
    menu.found.settings_windows = 1;
    menu.found.achievements_candidate_count = 2;
    CHECK(read_candidate(tester_address(1), base + WIDGET_VTABLE_RVA,
                         &menu.found.tool_dialogs[0]));
    menu.found.tool_dialog_count = 1;
    CHECK(resolve_achievements_window(&menu.found));
    CHECK(menu.found.achievements_windows == 1 && menu.found.achievements.address == address(24));
    menu.found.achievements_windows = 0;
    menu.found.achievements_candidates[1] = menu.found.achievements_candidates[0];
    CHECK(!resolve_achievements_window(&menu.found));
    menu.found.achievements_windows = 0;
    CHECK(read_candidate(address(25), base + WINDOW_VTABLE_RVA, &menu.found.achievements_candidates[1]));
    CHECK(resolve_achievements_window(&menu.found));
    CHECK(read_candidate(address(0), base + UBER_WIDGET_VTABLE_RVA,
                         &menu.found.panel));
    menu.found.panels = 1;
    initial = menu.found;
    CHECK(build_menu_from_found(&menu));
    CHECK(menu.count == MENU_COUNT && menu.order[0] == 0 && menu.order[6] == 6);
    CHECK(menu.found.buttons[6] == 1 && menu.found.textboxes[6] == 1);
    CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    /* A retained second hidden window after map return must neither block
     * menu nor become an arbitrary action target. Unknown siblings block. */
    ptr(25,0xF0,layer_addr);word(25,0xD8,0x24018);
    window_children[2]=address(25);memcpy(layer+0x104,&(uint32_t){3},4);
    CHECK(read_candidate(address(25),base+WINDOW_VTABLE_RVA,&menu.found.achievements_candidates[1]));
    CHECK(resolve_achievements_window(&menu.found) && menu.found.achievements_windows==2);
    uintptr_t visible=0;
    CHECK(achievements_family_state(&menu.found,&visible)==2 && visible==0);
    CHECK(read_menu(&menu,labels)==CONTEXT_MENU);
    CHECK(achievements_closed_member(&menu.found,address(25)));
    CHECK(!achievements_closed_member(&menu.found,address(23)));
    word(25,0xD8,0x24000);
    CHECK(achievements_family_state(&menu.found,&visible)==1 && visible==address(25));
    CHECK(read_menu(&menu,labels)==CONTEXT_BLOCKED);
    word(24,0xD8,0x24000);
    CHECK(achievements_family_state(&menu.found,&visible)==1 && visible==0);
    word(24,0xD8,17);
    CHECK(achievements_family_state(&menu.found,&visible)==1 && visible==0);
    CHECK(read_menu(&menu,labels)==CONTEXT_BLOCKED);
    word(24,0xD8,0x24018);word(25,0xD8,17);
    CHECK(achievements_family_state(&menu.found,&visible)==1 && visible==0);
    word(24,0xD8,0x24000);
    CHECK(achievements_family_state(&menu.found,&visible)==1 && visible==0);
    CHECK(!achievements_closed_member(&menu.found,address(25)));
    word(24,0xD8,0x24018);
    word(25,0xD8,0x24018);
    menu.found.achievements_windows=1;
    CHECK(achievements_family_state(&menu.found,&visible)==0);
    menu.found.achievements_windows=2;window_children[2]=address(24);
    CHECK(achievements_family_state(&menu.found,&visible)==0);
    window_children[2]=address(25);memcpy(layer+0x104,&two,4);
    CHECK(achievements_family_state(&menu.found,&visible)==0);
    ptr(25,0xF0,(uintptr_t)other_layer);
    CHECK(read_candidate(address(25),base+WINDOW_VTABLE_RVA,&menu.found.achievements_candidates[1]));
    CHECK(resolve_achievements_window(&menu.found) && menu.found.achievements_windows==1);
    CHECK(read_menu(&menu,labels)==CONTEXT_MENU);
    tester_count(1, 1);
    CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    tester_count(1, 0);
    menu_child = 0;
    CHECK(read_menu(&menu, labels) == CONTEXT_LOST);
    menu_child = address(0);
    CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    CHECK(wcscmp(labels[0], L"Kontynuuj") == 0 && wcscmp(labels[2], L"Wczytaj grę") == 0);
    CHECK(wcscmp(labels[6], L"Osiągnięcia") == 0 && wcscmp(labels[9], L"Wyjdź") == 0);
    word(23, 0xD8, 0x4000); CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    word(23, 0xD8, 0xFF304018); CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(23, 0xD8, 0xFF604018); CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(23, 0xD8, 0xFF604000); CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    word(23, 0xD8, 0xFF604018);
    word(24, 0xD8, 0x81e24018); CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(23, 0xD8, 0x4018); word(24, 0xD8, 0x24000); CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    word(24, 0xD8, 17); CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    word(24, 0xD8, 0x24018); CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(24, 0xD8, 0x81e24018); CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(24, 0xD8, 0x81e24000); CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    word(24, 0xD8, 0x81a24018); CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(24, 0xD8, 0x81a24000); CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    word(24, 0xD8, 0xc2724018); CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(24, 0xD8, 0xc2724000); CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    word(24, 0xD8, 0xc1724018); CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(24, 0xD8, 0xc1724000); CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    word(23, 0xD8, 0xff604018); word(24, 0xD8, 0xc1724018);
    CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(23, 0xD8, 0xff004018); word(24, 0xD8, 0x24018);
    CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    word(23, 0xD8, 0xff004000); CHECK(read_menu(&menu, labels) == CONTEXT_BLOCKED);
    word(23, 0xD8, 0xff004018); word(24, 0xD8, 0x81a24018);
    CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    /* Padding variation must not change context; every real flag still does. */
    for (unsigned bit = 0; bit < 32; ++bit) {
        word(23, 0xD8, 0x4018u ^ (1u << bit)); word(24, 0xD8, 0x24018);
        CHECK(read_menu(&menu, labels) == (bit < 20 ? CONTEXT_BLOCKED : CONTEXT_MENU));
        word(23, 0xD8, 0x4018); word(24, 0xD8, 0x24018u ^ (1u << bit));
        CHECK(read_menu(&menu, labels) == (bit < 20 ? CONTEXT_BLOCKED : CONTEXT_MENU));
    }
    word(23, 0xD8, 0x4018);
    word(24, 0xD8, 0x24018);
    ptr(4, 0, 0); CHECK(read_menu(&menu, labels) == CONTEXT_LOST); ptr(4, 0, base + BUTTON_VTABLE_RVA);
    ptr(13, 0xF0, address(4)); CHECK(read_menu(&menu, labels) == CONTEXT_LOST); ptr(13, 0xF0, address(3));
    children[1][0] = address(4); CHECK(read_menu(&menu, labels) == CONTEXT_LOST); children[1][0] = address(3);
    word(3, 0x104, 257); CHECK(read_menu(&menu, labels) == CONTEXT_LOST); word(3, 0x104, 1);
    fixture_pdx(objects[13]+0x3C8,"stale"); CHECK(read_menu(&menu, labels) == CONTEXT_LOST);
    fixture_pdx(objects[13]+0x3C8,label_texts[0]);
    ptr(0, 0, base + 0x9999); CHECK(read_menu(&menu, labels) == CONTEXT_LOST);
    ptr(0, 0, base + UBER_WIDGET_VTABLE_RVA);
    menu.found.buttons[0] = 2; CHECK(read_menu(&menu, labels) == CONTEXT_LOST); menu.found.buttons[0] = 1;
    children[2][0] = address(10); CHECK(read_menu(&menu, labels) == CONTEXT_LOST); children[2][0] = address(9);
    memset(objects[10] + 0x198, 0, 64); ptr(10, 0x198, (uintptr_t)button_names[7]);
    memset(objects[22] + 0x3C8, 0, 64); fixture_pdx_heap(objects[22]+0x3C8,label_texts[9]);
    CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    ptr(22, 0x3C8, 1); CHECK(read_menu(&menu, labels) == CONTEXT_LOST);
    fixture_pdx_heap(objects[22]+0x3C8,label_texts[9]);
    ZeroMemory(&menu, sizeof(menu)); menu.found = initial;
    menu.found.buttons[0] = 0;
    menu.found.textbox_candidates[0] = menu.found.textbox_candidates[9];
    menu.found.textbox_candidate_count = 9;
    CHECK(build_menu_from_found(&menu));
    CHECK(menu.count == 9 && menu.order[0] == 1 && menu.order[5] == 6);
    CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
    ZeroMemory(&menu, sizeof(menu)); menu.found = initial;
    menu.found.buttons[1] = 0;
    CHECK(!build_menu_from_found(&menu)); /* The previously heard core label is mandatory. */
    init_tester_object(0, base + WIDGET_VTABLE_RVA, 0, "_root_");
    init_tester_object(1, base + WIDGET_VTABLE_RVA, tester_address(0), "_tools_dialog_");
    init_tester_object(2, base + WINDOW_VTABLE_RVA, tester_address(1), NULL);
    init_tester_object(3, base + TEXT_VTABLE_RVA, tester_address(2), NULL);
    init_tester_object(4, base + TEXT_VTABLE_RVA, tester_address(2), NULL);
    init_tester_object(5, base + BUTTON_VTABLE_RVA, tester_address(10), NULL);
    init_tester_object(6, base + TEXT_VTABLE_RVA, tester_address(5), NULL);
    init_tester_object(10, base + TESTER_ROW_VTABLE_RVA, tester_address(2), NULL);
    tester_children[0][0] = tester_address(1);
    tester_children[0][1] = (uintptr_t)menu_layer; tester_count(0, 2);
    tester_children[1][0] = tester_address(2); tester_count(1, 1);
    tester_children[2][0] = tester_address(3);
    tester_children[2][1] = tester_address(4);
    tester_children[2][2] = tester_address(10); tester_count(2, 3);
    tester_children[10][0] = tester_address(5); tester_count(10, 1);
    tester_children[5][0] = tester_address(6); tester_count(5, 1);
    fixture_pdx(tester_objects[3]+0x3C8,"Tester sprz\xC4\x99tu");
    uintptr_t warning_address = (uintptr_t)warning;
    fixture_pdx_heap(tester_objects[4]+0x3C8,(const char *)warning_address);
    fixture_pdx(tester_objects[6]+0x3C8,"OK");
    CHECK(read_candidate(tester_address(1), base + WIDGET_VTABLE_RVA,
                         &tester_found.tool_dialogs[0]));
    tester_found.tool_dialog_count = 1;
    CHECK(!tool_dialogs_empty(&tester_found));
    CHECK(find_tester(&tester_found, &tester));
    CHECK(tester.ok_button == tester_address(5) && tester.window == tester_address(2));
    CHECK(wcscmp(tester.title_text, L"Tester sprzętu") == 0);
    CHECK(wcsstr(tester.message_text, L"369 MB") != NULL);
    CHECK(wcscmp(tester.button_text, L"OK") == 0);
    CHECK(tool_dialogs_state(&tester_found, tester.root));
    CHECK(read_tester(&tester, &tester_again));
    CHECK(tester_context(&tester_found, &tester, &tester_again));
    CHECK(format_tester_item(&tester, 0, TRUE, FALSE, 0, tester_speech));
    CHECK(wcsstr(tester_speech, L"Komunikat, 1 z 2") != NULL &&
          wcsstr(tester_speech, L"369 MB") != NULL);
    CHECK(format_tester_item(&tester, 1, FALSE, FALSE, 0, tester_speech));
    CHECK(wcsstr(tester_speech, L"OK. Przycisk, 2 z 2") != NULL &&
          wcsstr(tester_speech, L"369 MB") == NULL);
    CHECK(format_tester_item(&tester, 0, FALSE, TRUE, -1, tester_speech));
    CHECK(wcsstr(tester_speech, L"Nawigacja EU5 wznowiona. Początek listy.") != NULL);
    CHECK(format_tester_item(&tester, 1, FALSE, FALSE, 1, tester_speech));
    CHECK(wcsstr(tester_speech, L"Koniec listy. OK.") != NULL);
    for (i = 0; i < TESTER_LOCALE_COUNT; ++i) {
        CHECK(swprintf(variant_message, MAX_TESTER_TEXT,
              L"%ls Wariant RAM, GPU i VRAM: 1234567890 MB.", tester_locales[i].intro) > 0);
        set_tester_text(3, tester_locales[i].title, variant_title_bytes, sizeof(variant_title_bytes));
        set_tester_text(4, variant_message, variant_message_bytes, sizeof(variant_message_bytes));
        set_tester_text(6, tester_locales[i].button, variant_button_bytes, sizeof(variant_button_bytes));
        CHECK(read_text_field(tester_address(3), decoded));
        CHECK(wcscmp(decoded, tester_locales[i].title) == 0);
        CHECK(read_text_field(tester_address(4), decoded));
        if(wcscmp(decoded,variant_message)) fprintf(stderr,"TEXT_FIXTURE_MISMATCH locale=%u pointer=%llx decoded0=%x length=%zu expected=%zu\n",
            i,(unsigned long long)(uintptr_t)variant_message_bytes,(unsigned)decoded[0],wcslen(decoded),wcslen(variant_message));
        CHECK(wcscmp(decoded, variant_message) == 0);
        CHECK(read_text_field(tester_address(6), decoded));
        CHECK(wcscmp(decoded, tester_locales[i].button) == 0);
        CHECK(build_tester_at_root(tester_address(1), &tester_again));
        CHECK(wcscmp(tester_again.title_text, tester_locales[i].title) == 0 &&
              wcscmp(tester_again.button_text, tester_locales[i].button) == 0 &&
              wcsstr(tester_again.message_text, L"1234567890 MB") != NULL);
    }
    CHECK(TESTER_LOCALE_COUNT == 11);
    CHECK(wcscmp(tester_locales[9].button, L"Aceptar") == 0);
    CHECK(wcscmp(tester_locales[5].button, L"확인") == 0);
    set_tester_text(3, tester_locales[6].title, variant_title_bytes, sizeof(variant_title_bytes));
    CHECK(!build_tester_at_root(tester_address(1), &tester_again)); /* Mixed languages. */
    memset(tester_objects[3] + 0x3C8, 0, 64);
    fixture_pdx(tester_objects[3]+0x3C8,"Tester sprz\xC4\x99tu");
    fixture_pdx_heap(tester_objects[4]+0x3C8,(const char *)warning_address);
    memset(tester_objects[6] + 0x3C8, 0, 64);
    fixture_pdx(tester_objects[6]+0x3C8,"OK");
    CHECK(read_tester(&tester, &tester_again));
    {
        size_t prefix = wcslen(tester_locales[6].intro), j;
        wcscpy(variant_message, tester_locales[6].intro);
        for (j = prefix; j < MAX_TESTER_TEXT - 20; ++j) variant_message[j] = L'X';
        variant_message[MAX_TESTER_TEXT - 20] = 0;
        set_tester_text(4, variant_message, variant_message_bytes, sizeof(variant_message_bytes));
        CHECK(build_tester_at_root(tester_address(1), &tester_again));
        CHECK(format_tester_item(&tester_again, 0, TRUE, FALSE, 0, tester_speech));
        for (j = MAX_TESTER_TEXT - 20; j < MAX_TESTER_TEXT + 20; ++j)
            variant_message[j] = L'Y';
        variant_message[MAX_TESTER_TEXT + 20] = 0;
        set_tester_text(4, variant_message, variant_message_bytes, sizeof(variant_message_bytes));
        CHECK(!build_tester_at_root(tester_address(1), &tester_again)); /* Bound, no truncation. */
    }
    fixture_pdx_heap(tester_objects[4]+0x3C8,(const char *)warning_address);
    tester_count(10, 2);
    CHECK(!build_tester_at_root(tester_address(1), &tester_again));
    tester_count(10, 1);
    char *last_digit = strstr(warning, "369 MB") + 2;
    *last_digit = '0';
    CHECK(!read_tester(&tester, &tester_again));
    *last_digit = '9';
    tester_children[2][0] = tester_address(4);
    CHECK(!build_tester_at_root(tester_address(1), &tester_again));
    tester_children[2][0] = tester_address(3);
    tester_count(1, 0);
    CHECK(tool_dialogs_empty(&tester_found) && !find_tester(&tester_found, &tester_again));
    CHECK(empty_pre_menu_snapshot(&tester_found));
    tester_found.buttons[7] = 1;
    CHECK(!empty_pre_menu_snapshot(&tester_found));
    tester_found.buttons[7] = 0;
    tester_found.settings_windows = 1;
    CHECK(!empty_pre_menu_snapshot(&tester_found));
    tester_found.settings_windows = 0;
    cached_snapshot = initial;
    cached_snapshot.achievements_windows = 0;
    ZeroMemory(&cached_snapshot.achievements, sizeof(cached_snapshot.achievements));
    cached_snapshot.tool_dialogs[0] = tester_found.tool_dialogs[0];
    cached_snapshot.tool_dialog_count = 1;
    ZeroMemory(&menu, sizeof(menu)); menu.found = cached_snapshot;
    CHECK(restore_menu_after_tester(&menu));
    CHECK(menu.count == MENU_COUNT && read_menu(&menu, labels) == CONTEXT_MENU);
    ZeroMemory(&menu, sizeof(menu)); menu.found = cached_snapshot;
    menu.found.buttons[1] = 0;
    CHECK(!restore_menu_after_tester(&menu)); /* Incomplete snapshot. */
    menu.found.buttons[1] = 1;
    tester_count(1, 1);
    CHECK(!restore_menu_after_tester(&menu)); /* Tester still open. */
    tester_count(1, 0);
    ptr(4, 0, 0);
    CHECK(!restore_menu_after_tester(&menu)); /* Button identity changed. */
    ptr(4, 0, base + BUTTON_VTABLE_RVA);
    fixture_pdx(objects[13]+0x3C8,"stale");
    CHECK(!restore_menu_after_tester(&menu)); /* Label changed. */
    fixture_pdx(objects[13]+0x3C8,label_texts[0]);
    word(24, 0xD8, 0x24000);
    CHECK(!restore_menu_after_tester(&menu)); /* Unknown window state. */
    word(24, 0xD8, 0x24018);
    init_tester_object(7, base + 0x1234, 0, "_root_");
    init_tester_object(8, base + WIDGET_VTABLE_RVA, tester_address(7), "_tools_dialog_");
    tester_children[7][0] = tester_address(8); tester_count(7, 1);
    CHECK(read_candidate(tester_address(8), base + WIDGET_VTABLE_RVA,
                         &tester_found.tool_dialogs[1]));
    tester_found.tool_dialog_count = 2;
    CHECK(tool_dialogs_empty(&tester_found)); /* Separate GUI roots after Escape. */
    tester_count(1, 1);
    tester_children[8][0] = tester_address(2); tester_count(8, 1);
    CHECK(!tool_dialogs_state(&tester_found, tester_address(1))); /* Second active dialog. */
    tester_count(8, 0);
    CHECK(tool_dialogs_state(&tester_found, tester_address(1)));
    init_tester_object(9, base + WIDGET_VTABLE_RVA, tester_address(0), "_tools_dialog_");
    tester_children[0][1] = tester_address(9); tester_count(0, 2);
    CHECK(!tool_dialogs_empty(&tester_found)); /* A newly attached dialog was not cached. */
    CHECK(!tool_dialogs_state(&tester_found, tester_address(1)));
    tester_count(0, 1);
    tester_count(1, 1);
    CHECK(move_selection(0, -1, 10) == 0 && move_selection(9, 1, 10) == 9);
    CHECK(move_selection(0, 1, 10) == 1 && move_selection(5, -1, 10) == 4);
    CHECK(move_selection(8, 1, 9) == 8);
    CHECK(move_selection(0, -1, 2) == 0 && move_selection(0, 1, 2) == 1);
    CHECK(move_selection(1, 1, 2) == 1 && move_selection(1, -1, 2) == 0);
    CHECK(move_selection(5, NAV_FIRST, 13) == 0 &&
          move_selection(5, NAV_LAST, 13) == 12);
    CHECK(move_selection(1, NAV_FIRST, 2) == 0 &&
          move_selection(0, NAV_LAST, 2) == 1);
    CHECK(move_selection(0, NAV_FIRST, 0) == -1);
    CHECK(input_allowed(TRUE, TRUE, FALSE, 299));
    CHECK(!input_context_key(VK_RIGHT,0) && !input_context_key(VK_LEFT,0));
    CHECK(!input_context_key(VK_RIGHT,1) && !input_context_key(VK_LEFT,2));
    CHECK(input_context_key(VK_RIGHT,3) && input_context_key(VK_LEFT,3));
    CHECK(input_context_key(VK_ESCAPE,3) && input_context_key(VK_DOWN,3));
    CHECK(!input_context_key(VK_SPACE,0) && !input_context_key(VK_SPACE,1) && !input_context_key(VK_SPACE,3));
    CHECK(input_context_key(VK_SPACE,4) && input_context_key(VK_ESCAPE,4));
    CHECK(!input_context_key(VK_RIGHT,4));
    CHECK(input_context_key(VK_SPACE,INPUT_MODE_RULES) && !input_context_key(VK_SPACE,INPUT_MODE_MAP_TREE));
    CHECK(input_context_key(VK_TAB,INPUT_MODE_RULES) && input_context_key(VK_LEFT,INPUT_MODE_RULES));
    CHECK(!input_key_modifiers(VK_TAB,INPUT_MODE_RULES,FALSE,TRUE,FALSE));
    CHECK(input_key_modifiers(VK_SPACE,INPUT_MODE_RULES,TRUE,FALSE,FALSE));
    CHECK(input_key_modifiers(VK_DOWN,INPUT_MODE_RULES,FALSE,FALSE,TRUE));
    CHECK(input_key_modifiers(VK_RETURN,INPUT_MODE_RULES,FALSE,TRUE,FALSE));
    CHECK(navigation_event(VK_SPACE,TRUE,FALSE,TRUE));
    CHECK(navigation_event(VK_SPACE,TRUE,FALSE,TRUE));
    CHECK(queue_count==1 && take_input()==NAV_TOGGLE);
    CHECK(navigation_event(VK_SPACE,FALSE,TRUE,FALSE));
    CHECK(!navigation_event(VK_SPACE,TRUE,FALSE,FALSE));
    CHECK(!navigation_event(VK_SPACE,TRUE,FALSE,TRUE));
    CHECK(!navigation_event(VK_SPACE,FALSE,TRUE,FALSE));
    CHECK(navigation_event(VK_RIGHT,TRUE,FALSE,TRUE));
    CHECK(navigation_event(VK_RIGHT,TRUE,FALSE,TRUE));
    CHECK(queue_count==1 && take_input()==NAV_RIGHT);
    CHECK(navigation_event(VK_RIGHT,FALSE,TRUE,FALSE));
    CHECK(!navigation_event(VK_LEFT,TRUE,FALSE,FALSE));
    CHECK(!navigation_event(VK_LEFT,TRUE,FALSE,TRUE));
    CHECK(!navigation_event(VK_LEFT,FALSE,TRUE,FALSE));
    CHECK(navigation_event(VK_LEFT,TRUE,FALSE,TRUE));
    CHECK(take_input()==NAV_LEFT && !queue_count);
    CHECK(navigation_event(VK_LEFT,FALSE,TRUE,FALSE));
    CHECK(!input_allowed(TRUE, TRUE, FALSE, 300));
    CHECK(!input_allowed(TRUE, FALSE, FALSE, 0));
    CHECK(!input_allowed(FALSE, TRUE, FALSE, 0));
    CHECK(!input_allowed(TRUE, TRUE, TRUE, 0));
    CHECK(navigation_event(VK_RETURN, TRUE, FALSE, TRUE));
    CHECK(navigation_event(VK_RETURN, TRUE, FALSE, TRUE));
    CHECK(queue_count==1 && take_input()==NAV_ACTIVATE && queue_count==0);
    CHECK(navigation_event(VK_RETURN, FALSE, TRUE, FALSE));
    CHECK(!navigation_event(VK_RETURN, TRUE, FALSE, FALSE));
    CHECK(!navigation_event(VK_RETURN, TRUE, FALSE, TRUE));
    CHECK(!navigation_event(VK_RETURN, FALSE, TRUE, FALSE));
    CHECK(!navigation_event(VK_DOWN, TRUE, FALSE, FALSE));
    CHECK(!navigation_event(VK_DOWN, TRUE, FALSE, TRUE));
    CHECK(queue_count == 0);
    CHECK(!navigation_event(VK_DOWN, FALSE, TRUE, TRUE));
    CHECK(navigation_event(VK_DOWN, TRUE, FALSE, TRUE));
    CHECK(navigation_event(VK_DOWN, TRUE, FALSE, TRUE));
    CHECK(queue_count == 1 && take_input() == 1 && take_input() == 0);
    CHECK(navigation_event(VK_DOWN, FALSE, TRUE, FALSE));
    CHECK(navigation_event(VK_UP, TRUE, FALSE, TRUE));
    CHECK(navigation_event(VK_UP, FALSE, TRUE, TRUE));
    CHECK(navigation_event(VK_DOWN, TRUE, FALSE, TRUE));
    CHECK(navigation_event(VK_DOWN, FALSE, TRUE, TRUE));
    CHECK(take_input() == -1 && take_input() == 1);
    CHECK(navigation_event(VK_HOME, TRUE, FALSE, TRUE));
    CHECK(navigation_event(VK_HOME, TRUE, FALSE, TRUE)); /* Held: one jump. */
    CHECK(take_input() == NAV_FIRST && take_input() == 0);
    CHECK(navigation_event(VK_HOME, FALSE, TRUE, FALSE));
    CHECK(navigation_event(VK_END, TRUE, FALSE, TRUE));
    CHECK(take_input() == NAV_LAST && take_input() == 0);
    CHECK(navigation_event(VK_END, FALSE, TRUE, TRUE));
    CHECK(!navigation_event(VK_HOME, TRUE, FALSE, FALSE));
    CHECK(!navigation_event(VK_HOME, TRUE, FALSE, TRUE)); /* No mid-hold capture. */
    CHECK(!navigation_event(VK_HOME, FALSE, TRUE, FALSE));
    CHECK(take_input() == 0);
    CHECK(!navigation_event(VK_END, TRUE, FALSE,
        input_allowed(TRUE, TRUE, TRUE, 0))); /* Modified key passes through. */
    CHECK(!navigation_event(VK_END, FALSE, TRUE, FALSE));
    navigation_event(VK_DOWN, TRUE, FALSE, TRUE); gate_input(FALSE);
    CHECK(take_input() == 0);
    CHECK(navigation_event(VK_DOWN, FALSE, TRUE, FALSE));
    CHECK(!pause_event(TRUE, FALSE, TRUE, FALSE)); /* Other foreground app. */
    CHECK(!pause_event(FALSE, TRUE, FALSE, FALSE));
    CHECK(navigation_paused == 0);
    gate_input(TRUE);
    CHECK(navigation_event(VK_DOWN, TRUE, FALSE, TRUE) && queue_count == 1);
    CHECK(pause_event(TRUE, FALSE, TRUE, TRUE));
    CHECK(navigation_paused == 1 && pause_generation == 1);
    CHECK(!input_ready && queue_count == 0 && take_input() == 0);
    CHECK(pause_event(TRUE, FALSE, TRUE, TRUE) && navigation_paused == 1); /* Repeat. */
    CHECK(pause_event(FALSE, TRUE, FALSE, FALSE));
    CHECK(navigation_event(VK_DOWN, FALSE, TRUE, FALSE));
    gate_input(TRUE);
    CHECK(!input_ready && !navigation_event(VK_DOWN, TRUE, FALSE,
        input_allowed(input_ready && !navigation_paused, TRUE, FALSE, 0)));
    CHECK(!navigation_event(VK_DOWN, FALSE, TRUE, FALSE));
    CHECK(!navigation_event(VK_HOME, TRUE, FALSE,
        input_allowed(input_ready && !navigation_paused, TRUE, FALSE, 0)));
    CHECK(!navigation_event(VK_HOME, FALSE, TRUE, FALSE));
    CHECK(queue_count == 0);
    CHECK(pause_event(TRUE, FALSE, TRUE, TRUE));
    CHECK(navigation_paused == 0 && pause_generation == 2);
    CHECK(pause_event(FALSE, TRUE, FALSE, TRUE));
    gate_input(TRUE);
    CHECK(input_ready && navigation_event(VK_DOWN, TRUE, FALSE,
        input_allowed(input_ready && !navigation_paused, TRUE, FALSE, 0)));
    CHECK(take_input() == 1 && take_input() == 0);
    CHECK(navigation_event(VK_DOWN, FALSE, TRUE, FALSE));
    CHECK(navigation_event(VK_HOME, TRUE, FALSE,
        input_allowed(input_ready && !navigation_paused, TRUE, FALSE, 0)));
    CHECK(take_input() == NAV_FIRST && take_input() == 0);
    CHECK(navigation_event(VK_HOME, FALSE, TRUE, FALSE));
    gate_input(FALSE);
    tester_children[0][1] = (uintptr_t)menu_layer;
    tester_count(0, 2);
    tester_count(1, 0);
    {
        MenuEntries plain, loading, missing, partial, with_account;
        WCHAR presented[1024];
        WCHAR account[MENU_ACCOUNT_LABEL_COUNT][64] = {
            L"Nie zalogowano się", L"Stwórz konto", L"Zaloguj się"
        };
        int selected_id, selected_index;
        ZeroMemory(&menu, sizeof(menu));
        menu.found = initial;
        CHECK(build_menu_from_found(&menu));
        CHECK(read_menu(&menu, labels) == CONTEXT_MENU);
        CHECK(menu_entries_build(&menu, TRUE, TRUE, FALSE, FALSE, &plain));
        CHECK(plain.count == 12 && plain.ids[0] == 0 &&
              plain.ids[9] == 9 && plain.ids[10] == MENU_ENTRY_VERSION_ID &&
              plain.ids[11] == MENU_ENTRY_CHECKSUM_ID && plain.missing_info == 0);
        CHECK(menu_entries_format(&plain, 10, labels, NULL, L"1.3.11(Pavia)", L"b08d",
            L"Wczytywanie zasobów gry w toku", FALSE, FALSE, 0,
            presented, sizeof(presented) / sizeof(presented[0])));
        CHECK(wcsstr(presented, L"Wersja gry: 1.3.11(Pavia). Przycisk, 11 z 12.") != NULL);
        CHECK(wcsstr(presented, L"Enter kopiuje wersję do schowka.") != NULL);
        CHECK(menu_entries_format(&plain, 11, labels, NULL, L"1.3.11(Pavia)", L"b08d",
            L"Wczytywanie zasobów gry w toku", FALSE, FALSE, 0,
            presented, sizeof(presented) / sizeof(presented[0])));
        CHECK(wcsstr(presented, L"Suma kontrolna: b08d. Przycisk, 12 z 12.") != NULL);
        CHECK(wcsstr(presented, L"Enter kopiuje sumę kontrolną do schowka.") != NULL);
        CHECK(menu_entries_build(&menu, TRUE, TRUE, TRUE, FALSE, &loading));
        CHECK(loading.count == 13 && loading.ids[0] == MENU_ENTRY_LOADING_ID &&
              loading.ids[1] == 0 && loading.ids[11] == MENU_ENTRY_VERSION_ID &&
              loading.ids[12] == MENU_ENTRY_CHECKSUM_ID);
        CHECK(loading.ids[move_selection(8, NAV_FIRST, loading.count)] == MENU_ENTRY_LOADING_ID &&
              loading.ids[move_selection(0, NAV_LAST, loading.count)] == MENU_ENTRY_CHECKSUM_ID);
        CHECK(plain.ids[move_selection(8, NAV_FIRST, plain.count)] == 0 &&
              plain.ids[move_selection(0, NAV_LAST, plain.count)] == MENU_ENTRY_CHECKSUM_ID);
        CHECK(!menu_entries_same(&loading, &plain));
        CHECK(menu_entries_format(&loading, 0, labels, NULL, L"1.3.11(Pavia)", L"b08d",
            L"Wczytywanie zasobów gry w toku", TRUE, FALSE, 0,
            presented, sizeof(presented) / sizeof(presented[0])));
        CHECK(wcsstr(presented, L"Lista 13 elementów menu z pamięci EU5.") != NULL);
        CHECK(wcsstr(presented, L"Wczytywanie zasobów gry w toku. Komunikat, 1 z 13.") != NULL);
        CHECK(wcsstr(presented, L"Przycisk") == NULL);
        /* The loading row remains informational while the new menu is
         * readable. No early copy/open/activation instruction is offered. */
        CHECK(menu_entries_format_mode(&loading,0,labels,NULL,L"1.3.11(Pavia)",L"b08d",
            L"Wczytywanie zasobów gry w toku",TRUE,FALSE,0,presented,1024,TRUE));
        CHECK(wcsstr(presented,L"Menu przejściowe.") && wcsstr(presented,L"Wczytywanie zasobów gry w toku. Komunikat"));
        CHECK(!wcsstr(presented,L"Enter aktywuje") && !wcsstr(presented,L"Przycisk"));
        CHECK(menu_entries_format_mode(&loading,1,labels,NULL,L"1.3.11(Pavia)",L"b08d",
            L"Wczytywanie zasobów gry w toku",FALSE,FALSE,0,presented,1024,TRUE));
        CHECK(wcsstr(presented,L"Kontynuuj. Przycisk") && wcsstr(presented,L"Aktywacja chwilowo niedostępna"));
        CHECK(menu_entries_format_mode(&loading,11,labels,NULL,L"1.3.11(Pavia)",L"b08d",
            L"Wczytywanie zasobów gry w toku",FALSE,FALSE,0,presented,1024,TRUE));
        CHECK(wcsstr(presented,L"Wersja gry:") && !wcsstr(presented,L"Enter kopiuje"));
        CHECK(menu_entries_format_mode(&plain,0,labels,NULL,L"1.3.11(Pavia)",L"b08d",
            NULL,TRUE,FALSE,0,presented,1024,TRUE));
        CHECK(wcsstr(presented,L"Oczekuję na zakończenie Zastosuj") && !wcsstr(presented,L"Wczytywanie zasobów"));
        CHECK(menu_entries_index_of(&loading, MENU_ENTRY_LOADING_ID) == 0);
        CHECK(menu_entries_reconcile(&plain, MENU_ENTRY_LOADING_ID, 0) == 0);
        CHECK(plain.ids[menu_entries_reconcile(&plain, MENU_ENTRY_LOADING_ID, 0)] == 0);
        CHECK(menu_entries_index_of(&plain, MENU_ENTRY_LOADING_ID) == -1);
        selected_id = 7; /* Ustawienia, retained through loading removal. */
        selected_index = menu_entries_index_of(&loading, selected_id);
        CHECK(selected_index == 8);
        CHECK(pause_event(TRUE, FALSE, TRUE, TRUE));
        CHECK(navigation_paused == 1);
        CHECK(pause_event(FALSE, TRUE, FALSE, TRUE));
        CHECK(menu_entries_reconcile(&plain, selected_id, selected_index) == 7);
        CHECK(pause_event(TRUE, FALSE, TRUE, TRUE));
        CHECK(navigation_paused == 0);
        CHECK(pause_event(FALSE, TRUE, FALSE, TRUE));
        CHECK(menu_entries_format(&plain, 7, labels, NULL, L"1.3.11(Pavia)", L"b08d",
            L"Wczytywanie zasobów gry w toku", TRUE, TRUE, 0,
            presented, sizeof(presented) / sizeof(presented[0])));
        CHECK(wcsstr(presented, L"Nawigacja EU5 wznowiona.") != NULL &&
              wcsstr(presented, L"Ustawienia. Przycisk, 8 z 12.") != NULL);
        CHECK(menu_entries_build(&menu, FALSE, FALSE, FALSE, FALSE, &missing));
        CHECK(missing.count == 10 &&
              missing.missing_info == (MENU_ENTRY_MISSING_VERSION | MENU_ENTRY_MISSING_CHECKSUM));
        CHECK(menu_entries_index_of(&missing, MENU_ENTRY_VERSION_ID) == -1 &&
              menu_entries_index_of(&missing, MENU_ENTRY_CHECKSUM_ID) == -1);
        CHECK(menu_entries_format(&missing, 0, labels, NULL, L"", L"", L"", TRUE, FALSE, 0,
            presented, sizeof(presented) / sizeof(presented[0])));
        CHECK(wcsstr(presented, L"Lista 10 elementów menu") != NULL &&
              wcsstr(presented, L"Nie potwierdzono wersji gry ani sumy kontrolnej.") != NULL &&
              wcsstr(presented, L"Kontynuuj. Przycisk, 1 z 10.") != NULL);
        CHECK(menu_entries_build(&menu, TRUE, FALSE, FALSE, FALSE, &partial));
        CHECK(partial.count == 11 && partial.missing_info == MENU_ENTRY_MISSING_CHECKSUM);
        CHECK(menu_entries_index_of(&partial, MENU_ENTRY_VERSION_ID) == 10 &&
              menu_entries_index_of(&partial, MENU_ENTRY_CHECKSUM_ID) == -1);
        CHECK(menu_entries_build(&menu, TRUE, TRUE, FALSE, TRUE, &with_account));
        CHECK(with_account.count == 15 &&
              with_account.ids[10] == MENU_ENTRY_ACCOUNT_STATUS_ID &&
              with_account.ids[11] == MENU_ENTRY_CREATE_ACCOUNT_ID &&
              with_account.ids[12] == MENU_ENTRY_LOGIN_ID &&
              with_account.ids[14] == MENU_ENTRY_CHECKSUM_ID);
        CHECK(menu_entries_format(&with_account, 10, labels, account,
            L"1.3.11(Pavia)", L"b08d", NULL, FALSE, FALSE, 0,
            presented, sizeof(presented) / sizeof(presented[0])));
        CHECK(wcsstr(presented, L"Konto: Nie zalogowano się. Informacja, 11 z 15.") != NULL);
        CHECK(menu_entries_format(&with_account, 12, labels, account,
            L"1.3.11(Pavia)", L"b08d", NULL, FALSE, FALSE, 0,
            presented, sizeof(presented) / sizeof(presented[0])));
        CHECK(wcsstr(presented, L"Zaloguj się. Przycisk, 13 z 15.") != NULL);
        CHECK(wcsstr(presented, L"Widoczność i aktywność nieustalone.") != NULL);
        CHECK(menu_entries_index_of(&with_account, MENU_ENTRY_CHECKSUM_ID) == 14);
        CHECK(menu_entries_reconcile(&with_account, MENU_ENTRY_ACCOUNT_STATUS_ID, 10) == 10);
        CHECK(!menu_entries_format(&with_account, 11, labels, NULL,
            L"1.3.11(Pavia)", L"b08d", NULL, FALSE, FALSE, 0,
            presented, sizeof(presented) / sizeof(presented[0])));
        CHECK(!menu_entries_format(&loading, 0, labels, NULL, L"1.3.11(Pavia)", L"b08d", L"",
            FALSE, FALSE, 0, presented, sizeof(presented) / sizeof(presented[0])));
    }
    test_early_loading_probe(base);
    test_menu_info();
    {
        Menu early_menu;
        Tester early_tester;
        LoadingProbe early_probe = {0};
        BOOL early_empty = TRUE;
        memset(&early_menu, 0xAA, sizeof(early_menu));
        scan_last_bytes = 123;
        /* This self-test executable has no EU5 root table. The early mode
         * must decline discovery and clear old state without scanning its
         * heap. This exercises the actual discovery path, not a mock timer. */
        CHECK(discover_context(&early_menu, &early_tester, &early_probe,
                               &early_empty, FALSE) == DISCOVERY_NONE);
        CHECK(scan_last_bytes == 0 && early_menu.count == 0 &&
              early_menu.found.tool_dialog_count == 0 && !early_empty);
    }
    test_frontend_recovery(base);
    test_unavailable_enter_snapshot();
    test_tooltip_route_owner();
    test_tooltip_alt_observation();
    test_tooltip_unstable_classification();
    test_tooltip_registered_callback_readback();
    test_tooltip_outer_barrier();
    test_tooltip_abort_drain();
    test_tooltip_background_child_lease();
    test_tooltip_busy_publication();
    test_tooltip_hwnd_read_storage_pin();
    test_tooltip_hwnd_ui_storage_pin();
    test_tooltip_child_read_scope();
    test_tooltip_registration_wait();test_tooltip_panel_key_receipt();
    test_tooltip_natural_frame_publication();
    test_tooltip_select_clear_guard();
    test_tooltip_select_clear_request_owner();
    EU5AccessRequestStop(); CHECK(stop_requested == 1);
    printf("PASS: %u checks; menu, tester dialog and dynamic text, identity, keyboard pause policy; no NVDA or game.\n", checks);
    return 0;
}
