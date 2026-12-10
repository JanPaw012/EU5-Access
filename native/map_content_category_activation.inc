#ifndef EU5ACCESS_MAP_CONTENT_CATEGORY_ACTIVATION
#define EU5ACCESS_MAP_CONTENT_CATEGORY_ACTIVATION
/* Rezydentna kopia wartości. Pełne zdarzenie przycisku wykonuje istniejący
 * menu_checked_call na HWND; ten plik nie wywołuje GetName, HasValue ani
 * samego SetOrToggle. Dispatch i odczyt potwierdzający są osobnymi etapami. */
/* The physical key is admitted before the expensive read-only preflight.
 * This is a single-use Category-only intent, never a refreshed key timestamp.
 * All model/surface/native gates still run before the actual button event. */
#define MCC_INPUT_LIFETIME 3000u
typedef struct MccInputIntent {
    MapDocument document;
    MpCountrySource source;
    MpCountryPanelLayout panel;
    uintptr_t label,count,row;
    uintptr_t focus[2];
    WCHAR caption[96];
    ULONG_PTR serial;
    HWND window;
    DWORD thread,physical_tick,admitted_tick;
    LONG generation;
    unsigned item_index,shown_count;
    int action;
} MccInputIntent;
typedef struct MccRequestTiming {
    DWORD elapsed,key_age,admitted,preflight,binding,surface,state,roots,post;
    unsigned stage;
    BOOL desired,actual;
} MccRequestTiming;
static void mcc_numeric_log(const MccRequestTiming *t,int result) {
    WCHAR reason[384];
    if(t && swprintf(reason,384,L"mcc_request stage=%u elapsed_ms=%lu key_age_ms=%lu admission_age_ms=%lu preflight_age_ms=%lu binding_age_ms=%lu surface_age_ms=%lu state_age_ms=%lu roots_age_ms=%lu post_age_ms=%lu desired=%d actual=%d",
       t->stage,(unsigned long)t->elapsed,(unsigned long)t->key_age,(unsigned long)t->admitted,
       (unsigned long)t->preflight,(unsigned long)t->binding,(unsigned long)t->surface,(unsigned long)t->state,
       (unsigned long)t->roots,(unsigned long)t->post,t->desired,t->actual)>0)
        activation_log(reason,NULL,NULL,result);
}
static MccInputIntent mcc_input;
static ULONG_PTR mcc_input_serial;
static volatile LONG mcc_input_ready;
static DWORD mcc_last_physical_tick;
static BOOL mcc_last_physical_seen;
static BOOL mcc_input_live(const MccInputIntent *intent) {
    uintptr_t current=0;
    if(!(intent && intent->serial && GetTickCount()-intent->physical_tick<MCC_INPUT_LIFETIME &&
        !InterlockedCompareExchange(&activation_disabled,0,0) &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        InterlockedCompareExchange(&pause_generation,0,0)==intent->generation &&
        !activation_modifiers() && activation_window_ready(intent->window,intent->thread))) return FALSE;
    for(unsigned i=0;i<2u;++i)
        if(!read_exact(intent->document.layout.proof.context+(i?0x120u:0x118u),&current,8u) ||
           current!=intent->focus[i]) return FALSE;
    return TRUE;
}
static BOOL mcc_admission_refused(unsigned reason,DWORD physical_tick) {
    WCHAR text[144];
    if(swprintf(text,144,L"mcc_input_rejected reason=%u key_age_ms=%lu",reason,
                (unsigned long)(GetTickCount()-physical_tick))>0)
        activation_log(text,NULL,NULL,ACT_STATE_REJECTED);
    return FALSE;
}
static void mcc_cancel_input(ULONG_PTR intent) {
    if(intent && intent==mcc_input.serial) InterlockedExchange(&mcc_input_ready,0);
}
static BOOL mcc_admit_input(const MapDocument *doc,const MpCountrySource *source,
                           const MpCountryPanelDocument *panel,unsigned position,int action,
                           DWORD physical_tick,ULONG_PTR *intent) {
    DWORD pid=0,now=GetTickCount();HWND window=GetForegroundWindow();
    DWORD thread=GetWindowThreadProcessId(window,&pid);
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    unsigned count_node=0,label_node=0,row_node=0,shown_count=0;
    InterlockedExchange(&mcc_input_ready,0);
    if(!intent) return mcc_admission_refused(1u,physical_tick);
    *intent=0;
    if(physical_tick!=last_input_tick) return mcc_admission_refused(2u,physical_tick);
    if(now-physical_tick>=300u) return mcc_admission_refused(3u,physical_tick);
    if(mcc_last_physical_seen && physical_tick==mcc_last_physical_tick)
        return mcc_admission_refused(4u,physical_tick);
    if(action!=NAV_ACTIVATE && action!=NAV_RIGHT && action!=NAV_LEFT)
        return mcc_admission_refused(5u,physical_tick);
    /* A refused/cancelled admission cannot replay the same consumed key. */
    mcc_last_physical_seen=TRUE;mcc_last_physical_tick=physical_tick;
    if(!doc || !doc->loaded || !doc->vars.known || !source || !source->loaded ||
       !panel || !panel->loaded || panel->count>MPP_TEXT_LIMIT || panel->node_count>MPP_NODE_LIMIT ||
       position>=panel->count || panel->layout.selected_tab!=MPP_CONTENT || !panel->layout.visible[MPP_CONTENT] ||
       !panel->item[position].readable || panel->item[position].page_notice || panel->item[position].offset ||
       !panel->item[position].label_node_plus1 ||
       (count_node=panel->item[position].node)>=panel->node_count ||
       (label_node=panel->item[position].label_node_plus1-1u)>=panel->node_count ||
       (row_node=panel->node[count_node].parent_node)>=panel->node_count ||
       panel->node[label_node].parent_node!=row_node ||
       panel->node[count_node].identity.slot!=3u || panel->node[label_node].identity.slot!=1u ||
       !panel->item[position].label[0] ||
       !mcc_count_text(panel->item[position].text,&shown_count) || ok_activation_pending() ||
       pid!=GetCurrentProcessId() || !activation_window_ready(window,thread) || activation_modifiers() ||
       InterlockedCompareExchange(&activation_disabled,0,0) ||
       InterlockedCompareExchange(&navigation_paused,0,0)) return mcc_admission_refused(6u,physical_tick);
    SecureZeroMemory(&mcc_input,sizeof(mcc_input));
    mcc_input.document=*doc;mcc_input.source=*source;mcc_input.panel=panel->layout;
    mcc_input.label=panel->node[label_node].identity.widget;mcc_input.count=panel->node[count_node].identity.widget;
    mcc_input.row=panel->node[row_node].identity.widget;mcc_input.item_index=position;mcc_input.shown_count=shown_count;
    memcpy(mcc_input.caption,panel->item[position].label,sizeof(mcc_input.caption));
    mcc_input.window=window;mcc_input.thread=thread;mcc_input.generation=generation;
    mcc_input.physical_tick=physical_tick;mcc_input.admitted_tick=now;mcc_input.action=action;
    mcc_input.serial=++mcc_input_serial;if(!mcc_input.serial)mcc_input.serial=++mcc_input_serial;
    for(unsigned i=0;i<2u;++i) {
        uintptr_t repeat=0;unsigned field=i?0x120u:0x118u;
        if(!read_exact(doc->layout.proof.context+field,&mcc_input.focus[i],8u) ||
           !read_exact(doc->layout.proof.context+field,&repeat,8u) || repeat!=mcc_input.focus[i])
            return mcc_admission_refused(8u,physical_tick);
    }
    if(GetTickCount()-physical_tick>=300u || !mcc_input_live(&mcc_input))
        return mcc_admission_refused(7u,physical_tick);
    InterlockedExchange(&mcc_input_ready,1);*intent=mcc_input.serial;return TRUE;
}
typedef struct MccActionJob {
    MapDocument document;
    MpCountrySource source;
    MpContentCategoryBinding binding;
    ULONG_PTR serial;
    LONG generation;
    HWND window;
    DWORD thread;
    MccInputIntent intent;
    MccRequestTiming timing;
    /* Resident evidence of the one request dequeued on HWND within500ms.
     * No request field can supply or renew this marker. */
    struct {
        ULONG_PTR token,serial,intent;
        HWND window;
        DWORD thread,sent,physical_tick;
        LONG generation;
    } entered;
    BOOL before_expanded,expected_expanded;
    /* entry_phase:0 unused,1 admitted,2 reserved or finished. */
    volatile LONG validated,dispatched,post_ready,post_authorized,diagnostic_pending,entry_phase;
} MccActionJob;
static MccActionJob mcc_job;
static ULONG_PTR mcc_serial;
/* Znany fokus kategorii jest osobnym dowodem fizycznego przycisku w tym
 * samym panelu. Nie dopuszczamy obcego widgetu przez sam adres/klasę. */
static BOOL mcc_surface_ready(const MapDocument *doc,const MpCountrySource *source,
                              const MpContentCategoryBinding *binding) {
    uintptr_t focus[2]={0},again=0;const unsigned field[2]={0x118u,0x120u};
    if(!doc || !doc->loaded || !source || !binding) return FALSE;
    for(unsigned i=0;i<2u;++i) {
        if(!read_exact(doc->layout.proof.context+field[i],&focus[i],8)) return FALSE;
        if(focus[i] && focus[i]!=doc->layout.back && focus[i]!=doc->layout.back_outer && focus[i]!=doc->layout.tab &&
           !mcc_focus_allowed(doc,source,binding,focus[i])) return FALSE;
    }
    if(!mp_surface_ready_extra(doc,MP_BACK,focus)) return FALSE;
    for(unsigned i=0;i<2u;++i) {
        if(!read_exact(doc->layout.proof.context+field[i],&again,8) || again!=focus[i]) return FALSE;
        if(again && again!=doc->layout.back && again!=doc->layout.back_outer && again!=doc->layout.tab &&
           !mcc_focus_allowed(doc,source,binding,again)) return FALSE;
    }
    return mp_document_current(doc);
}
static BOOL mcc_request_identity(const ActivationRequest *r) {
    return r && r->menu_action && r->map_action && r->map_content_category_action &&
        !r->map_read_action && !r->map_overview_read && !r->map_select_action &&
        !r->map_panel_action && !r->map_start_action && r->map_kind==MP_LIST &&
        !r->credits_back && !r->achievements_action && !r->create_action && !r->login_action &&
        !r->profile_action && !r->settings_action && !r->settings_input_action && !r->load_game_action &&
        !r->new_game_action && !r->recommended_action && !r->legal_action && !r->am_action &&
        r->entry_id==115u && r->map_read_serial && r->map_read_serial==mcc_job.serial &&
        r->map_content_intent==mcc_job.intent.serial && r->map_content_key_tick==mcc_job.intent.physical_tick &&
        r->tester.ok_button==mcc_job.binding.event.button &&
        !wcscmp(r->label,L"Kategoria Zawartości");
}
/* Called only by the common transport for this exact resident job. Consume
 * the posting permit even on a failed attempt; generic requests keep 300 ms. */
static BOOL mcc_post_authorized(const ActivationRequest *r,DWORD physical_tick,HWND window,DWORD thread) {
    BOOL ready=InterlockedCompareExchange(&mcc_job.post_ready,0,1)==1;
    if(!ready || !mcc_request_identity(r) || physical_tick!=mcc_job.intent.physical_tick ||
       window!=mcc_job.intent.window || thread!=mcc_job.intent.thread ||
       !mp_request_matches(r,&mcc_job.document) || !mcc_input_live(&mcc_job.intent)) return FALSE;
    InterlockedExchange(&mcc_job.post_authorized,1);return TRUE;
}
/* The immutable physical deadline remains checked throughout validation.
 * The acknowledged result may arrive later; it cannot authorize a callback. */
static BOOL mcc_callback_authorized(const ActivationRequest *r) {
    return mcc_request_identity(r) && InterlockedCompareExchange(&mcc_job.post_authorized,0,0) &&
        r->generation==mcc_job.intent.generation && r->window==mcc_job.intent.window &&
        r->thread==mcc_job.intent.thread && mcc_input_live(&mcc_job.intent);
}
static BOOL mcc_entered_matches(const ActivationRequest *r) {
    return mcc_request_identity(r) && r->token &&
        mcc_job.entered.token==r->token && mcc_job.entered.serial==r->map_read_serial &&
        mcc_job.entered.intent==r->map_content_intent && mcc_job.entered.sent==r->sent &&
        mcc_job.entered.physical_tick==r->map_content_key_tick &&
        mcc_job.entered.window==r->window && mcc_job.entered.thread==r->thread &&
        mcc_job.entered.generation==r->generation && mp_request_matches(r,&mcc_job.document);
}
/* The common dequeue envelope must admit this request within500ms. A
 * reservation is single-use even if the final entry proof races or fails. */
static BOOL mcc_validation_enter(const ActivationRequest *r) {
    if(!r || !r->token || GetCurrentThreadId()!=r->thread || GetTickCount()-r->sent>=500u ||
       !mcc_callback_authorized(r) || !mp_request_matches(r,&mcc_job.document) ||
       InterlockedCompareExchange(&mcc_job.entry_phase,2,0)!=0) return FALSE;
    mcc_job.entered.token=r->token;mcc_job.entered.serial=r->map_read_serial;
    mcc_job.entered.intent=r->map_content_intent;mcc_job.entered.window=r->window;
    mcc_job.entered.thread=r->thread;mcc_job.entered.sent=r->sent;
    mcc_job.entered.physical_tick=r->map_content_key_tick;mcc_job.entered.generation=r->generation;
    if(GetTickCount()-r->sent>=500u || !mcc_entered_matches(r) || !mcc_callback_authorized(r)) return FALSE;
    InterlockedExchange(&mcc_job.entry_phase,1);return TRUE;
}
static BOOL mcc_validation_authorized(const ActivationRequest *r) {
    return InterlockedCompareExchange(&mcc_job.entry_phase,0,0)==1 &&
        mcc_entered_matches(r) && GetCurrentThreadId()==r->thread && mcc_callback_authorized(r);
}
static void mcc_validation_finish(const ActivationRequest *r) {
    if(mcc_entered_matches(r)) InterlockedCompareExchange(&mcc_job.entry_phase,2,1);
}
static void mcc_completion_log(const ActivationRequest *r,int result) {
    if(mcc_request_identity(r) && InterlockedExchange(&mcc_job.diagnostic_pending,0))
        mcc_numeric_log(&mcc_job.timing,result);
}
static BOOL mcc_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    MapDocument doc={0};MpContentCategoryBinding current={0};BOOL expanded=FALSE;
    if(!button || !context || !root || !special || !mcc_validation_authorized(r) ||
       r->generation!=mcc_job.generation || !mp_country_name_thread_ready(r->generation) ||
       !activation_window_ready(r->window,r->thread) || activation_modifiers() ||
       !mp_snapshot(&doc) || memcmp(&doc,&mcc_job.document,sizeof(doc)) ||
       !mp_request_matches(r,&doc) ||
       !mcc_binding_current(&doc,&mcc_job.source,&mcc_job.binding,&current) ||
       !mcc_binding_matches(&mcc_job.binding,&current) ||
       !mcc_surface_ready(&doc,&mcc_job.source,&current) ||
       !mcc_expansion_state(&doc,&mcc_job.source,&current,&expanded) ||
       (expanded!=FALSE && expanded!=TRUE) ||
       expanded!=mcc_job.before_expanded || expanded==mcc_job.expected_expanded ||
       !gui_roots_match_found(&r->found) || !tool_dialogs_empty(&r->found) ||
       !mp_country_name_thread_ready(r->generation) || activation_modifiers() ||
       !activation_window_ready(r->window,r->thread) || !mcc_validation_authorized(r)) return FALSE;
    *button=current.event.button;*context=doc.layout.proof.context;*root=doc.layout.proof.root;
    if(*button!=r->tester.ok_button || !read_exact(*context+0xE0u,special,8) ||
       !object_name_is(*special,"_tooltip_root_")) return FALSE;
    mcc_job.window=r->window;mcc_job.thread=r->thread;
    InterlockedExchange(&mcc_job.validated,1);return TRUE;
}
static BOOL request_mcc_action(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                               const MpContentCategoryBinding *binding,BOOL desired_expanded,
                               ULONG_PTR intent,ULONG_PTR *serial) {
    ActivationRequest r={0};MpContentCategoryBinding current={0};BOOL expanded=FALSE,posted=FALSE;
    DWORD start=GetTickCount(),key_age=UINT32_MAX,admitted=UINT32_MAX,preflight=UINT32_MAX;
    DWORD binding_age=UINT32_MAX,surface_age=UINT32_MAX,state_age=UINT32_MAX,roots_age=UINT32_MAX,post_age=UINT32_MAX;
    unsigned stage=1u;
    do {
        if(!intent || intent!=mcc_input.serial ||
           InterlockedCompareExchange(&mcc_input_ready,0,1)!=1) break;
        key_age=start-mcc_input.physical_tick;admitted=mcc_input.admitted_tick-mcc_input.physical_tick;preflight=key_age;
        if(!doc || !source || !binding || !serial || ok_activation_pending() ||
           (desired_expanded!=FALSE && desired_expanded!=TRUE) || !mcc_input_live(&mcc_input)) break;
        stage=2u;
        if(memcmp(doc,&mcc_input.document,sizeof(*doc)) || memcmp(source,&mcc_input.source,sizeof(*source)) ||
           memcmp(&binding->panel,&mcc_input.panel,sizeof(binding->panel)) ||
           binding->item_index!=mcc_input.item_index || binding->label.widget!=mcc_input.label ||
           binding->count.widget!=mcc_input.count || binding->row.widget!=mcc_input.row ||
           binding->shown_count!=mcc_input.shown_count || wcscmp(binding->caption,mcc_input.caption)) break;
        stage=3u;
        if(!mcc_binding_current(doc,source,binding,&current) || !mcc_binding_matches(binding,&current)) break;
        binding_age=GetTickCount()-mcc_input.physical_tick;
        stage=4u;if(!mcc_surface_ready(doc,source,&current)) break;
        surface_age=GetTickCount()-mcc_input.physical_tick;
        stage=5u;
        if(!mcc_expansion_state(doc,source,&current,&expanded) ||
           (expanded!=FALSE && expanded!=TRUE) || expanded==desired_expanded ||
           desired_expanded!=(mcc_input.action==NAV_ACTIVATE?!expanded:mcc_input.action==NAV_RIGHT) ||
           !mcc_input_live(&mcc_input)) break;
        state_age=GetTickCount()-mcc_input.physical_tick;
        SecureZeroMemory(&mcc_job,sizeof(mcc_job));mcc_job.intent=mcc_input;
        mcc_job.document=*doc;mcc_job.source=*source;mcc_job.binding=current;
        mcc_job.before_expanded=expanded;mcc_job.expected_expanded=desired_expanded;
        mcc_job.generation=mcc_input.generation;mcc_job.serial=++mcc_serial;
        if(!mcc_job.serial)mcc_job.serial=++mcc_serial;
        const NgLobbyProof *p=&doc->layout.proof;
        r.menu_action=TRUE;r.map_action=TRUE;r.map_content_category_action=TRUE;r.map_kind=MP_LIST;
        r.map_read_serial=mcc_job.serial;r.entry_id=115u;
        r.map_content_intent=mcc_input.serial;r.map_content_key_tick=mcc_input.physical_tick;
        r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
        r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
        r.map_back=doc->layout.back;r.map_tab=doc->layout.tab;r.map_list=doc->layout.list;
        r.map_game_lobby=doc->vars.model;r.tester.ok_button=current.event.button;
        wcscpy(r.label,L"Kategoria Zawartości");
        stage=6u;if(!discover_gui_dialogs_from_roots(&r.found)) break;
        stage=7u;if(!gui_roots_match_found(&r.found)) break;
        stage=8u;if(!tool_dialogs_empty(&r.found) || !mcc_input_live(&mcc_job.intent)) break;
        roots_age=GetTickCount()-mcc_input.physical_tick;
        stage=9u;post_age=GetTickCount()-mcc_input.physical_tick;
        mcc_job.timing=(MccRequestTiming){GetTickCount()-start,key_age,admitted,preflight,
            binding_age,surface_age,state_age,roots_age,post_age,0u,desired_expanded,expanded};
        InterlockedExchange(&mcc_job.diagnostic_pending,1);
        InterlockedExchange(&mcc_job.post_ready,1);
        posted=post_activation(self,&r,mcc_input.physical_tick);
        InterlockedExchange(&mcc_job.post_ready,0);
        if(!posted) {InterlockedExchange(&mcc_job.diagnostic_pending,0);break;}
        *serial=mcc_job.serial;stage=0u;
    } while(0);
    /* No success log after PostMessage: HWND queue entry still has500ms.
     * Emit success/final failure only after the owned result. Prepost refusal
     * is safe to log now because no callback can still be authorized. */
    if(!posted) {
        MccRequestTiming timing={GetTickCount()-start,key_age,admitted,preflight,binding_age,
            surface_age,state_age,roots_age,post_age,stage,desired_expanded,expanded};
        mcc_numeric_log(&timing,ACT_STATE_REJECTED);
    }
    return posted;
}
/* Hook transportu wywołuje to dopiero po pełnym menu_checked_call. Kod
 * potwierdza własne wykonanie, a nie rozwinięcie. Nie uruchamia callbacku. */
static int mcc_dispatched(const ActivationRequest *r,int result) {
    if(!r || !r->map_content_category_action) return result;
    if(!mcc_request_identity(r)) return ACT_STATE_REJECTED;
    if(result!=ACT_MENU_DISPATCHED) return result;
    if(InterlockedCompareExchange(&mcc_job.entry_phase,0,0)!=1 || !mcc_entered_matches(r) ||
       !InterlockedCompareExchange(&mcc_job.validated,0,0) ||
       r->generation!=mcc_job.generation || r->window!=mcc_job.window || r->thread!=mcc_job.thread)
        return ACT_STATE_REJECTED;
    InterlockedExchange(&mcc_job.dispatched,1);return ACT_MAP_CONTENT_CATEGORY;
}
/* Worker przekazuje świeży doc, ponieważ Toggle zmienia publiczną generację
 * Vars. Pozostała tożsamość sesji, źródła, wybranego kraju i kategorii musi
 * pozostać zgodna. Ponowienia tej funkcji są wyłącznie odczytami. */
static BOOL mcc_result_current(const MapDocument *doc,const MpCountrySource *source,
                               ULONG_PTR serial,BOOL *actual_expanded) {
    MpContentCategoryBinding current={0};BOOL expanded=FALSE;
    if(!actual_expanded) return FALSE;
    *actual_expanded=FALSE;
    if(!doc || !source || !serial || serial!=mcc_job.serial ||
       !InterlockedCompareExchange(&mcc_job.dispatched,0,0) ||
       InterlockedCompareExchange(&activation_disabled,0,0) ||
       InterlockedCompareExchange(&navigation_paused,0,0) ||
       InterlockedCompareExchange(&pause_generation,0,0)!=mcc_job.generation ||
       !activation_window_ready(mcc_job.window,mcc_job.thread) ||
       !mp_document_current(doc) || !mp_country_source_header_current(doc,source) ||
       !mp_country_source_header_current(doc,&mcc_job.source) ||
       memcmp(&doc->layout.proof,&mcc_job.document.layout.proof,sizeof(NgLobbyProof)) ||
       doc->vars.model!=mcc_job.document.vars.model || doc->vars.type!=mcc_job.document.vars.type ||
       doc->vars.record!=mcc_job.document.vars.record || doc->vars.vtable!=mcc_job.document.vars.vtable ||
       !mcc_binding_current(doc,source,&mcc_job.binding,&current) ||
       memcmp(&current.panel,&mcc_job.binding.panel,sizeof(current.panel)) ||
       memcmp(&current.model,&mcc_job.binding.model,sizeof(current.model)) ||
       current.event.button!=mcc_job.binding.event.button ||
       !mcc_expansion_state(doc,source,&current,&expanded) ||
       (expanded!=FALSE && expanded!=TRUE) || expanded!=mcc_job.expected_expanded ||
       expanded==mcc_job.before_expanded || !mp_document_current(doc) ||
       !mp_country_source_header_current(doc,source) ||
       InterlockedCompareExchange(&pause_generation,0,0)!=mcc_job.generation ||
       InterlockedCompareExchange(&activation_disabled,0,0) ||
       InterlockedCompareExchange(&navigation_paused,0,0) ||
       !activation_window_ready(mcc_job.window,mcc_job.thread)) return FALSE;
    *actual_expanded=expanded;return TRUE;
}
#endif
