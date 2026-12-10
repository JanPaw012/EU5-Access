#ifndef EU5ACCESS_MAP_RULES_PRESET_ACTIVATION
#define EU5ACCESS_MAP_RULES_PRESET_ACTIVATION
/* Include after the Rules edit/panel actor and preset content/binding/source.
 * Integrator routes mre_job.kind via mrw_kind into mrw_menu_state before the
 * ordinary Rules route. Full open2/close1 events remain on native HWND and
 * the common actor retains enabled/native mode, occlusion and picker gates.
 * Save/overwrite/delete are intentionally not authorized by this actor yet:
 * their exact footer binding alone is not a name/backend/result contract. */
#define MRE_PRESET_BASE 200u
#include "map_rules_preset_admission.h"
#include "lobby_read_diagnostic.h"
typedef struct MrwJob {
    MrwSource before;
    MrpBinding open;
    MrwBinding close;
    ULONG_PTR serial,owner;
    unsigned kind;
} MrwJob;
static MrwJob *mrw_job;
static BOOL mrw_kind(unsigned kind) {return kind==MRE_PRESET_BASE+MRW_OPEN || kind==MRE_PRESET_BASE+MRW_CLOSE;}
/* Own actor descriptor only: no game read, native call or freshness change. */
static BOOL mrw_pick_diagnostic_kind(void) {return mrw_kind(mre_job.kind);}
static void mrw_free(MrwJob *job) {
    if(job){SecureZeroMemory(job,sizeof(*job));HeapFree(GetProcessHeap(),0,job);}
}
static BOOL mrw_current_request(const ActivationRequest *r) {
    return r && mrw_job && mrw_kind(mre_job.kind) &&
        mre_job.serial==mrw_job->serial && mre_job.owner==mrw_job->owner &&
        mre_job.kind==MRE_PRESET_BASE+mrw_job->kind && r->map_read_serial==mrw_job->serial &&
        r->menu_action && r->map_action && r->map_rules_control && !r->map_rules_action &&
        !r->map_start_action && !r->map_panel_action && !r->map_select_action && !r->map_read_action &&
        !r->map_overview_read && !r->map_content_category_action && !r->confirmed &&
        r->map_kind==MP_LIST && r->entry_id==118u && !wcscmp(r->label,L"Kontrolka Zasad gry") &&
        mp_country_name_thread_ready(r->generation) && activation_window_ready(r->window,r->thread) &&
        !activation_modifiers() && !activation_freshness_reason(r);
}
static BOOL mrw_closed_surface(const MrwSource *s,uintptr_t target) {
    if(!s || !s->loaded || s->layout.shown || !target)return FALSE;
    uintptr_t focus[2]={target,target};
    /* A close event may leave focus on that SAME now-hidden close control.
     * Only this retained, newly revalidated identity is admitted on return. */
    if(mrw_job && mrw_job->kind==MRW_CLOSE &&
       mrw_layout_identity(&mrw_job->before.layout,&s->layout) &&
       s->layout.node[MRW_CLOSE_BUTTON].widget==mrw_job->close.button)
        focus[1]=focus[0]=mrw_job->close.button;
    return mp_surface_ready_extra(&s->map,MP_BACK,focus);
}
static BOOL mrw_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,
                           uintptr_t *root,uintptr_t *special) {
    if(!button || !context || !root || !special || !mrw_current_request(r))return FALSE;
    MrwSource *now=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*now));if(!now)return FALSE;
    BOOL valid=FALSE;MrpBinding open={0};MrwBinding close={0};
    __try {
        valid=mrw_read(mrw_job->owner,&mrw_job->before.map,&mrw_job->before.layout,now) &&
            mrw_source_equal(&mrw_job->before,now) && mp_request_matches(r,&now->map) &&
            gui_roots_match_found(&r->found) && tool_dialogs_empty(&r->found);
        if(valid && mrw_job->kind==MRW_OPEN) {
            valid=!now->layout.shown && mrp_binding(&now->root,MRP_OPEN_PRESET_MANAGER,&open) &&
                open.enabled && !memcmp(&open,&mrw_job->open,sizeof(open)) &&
                mrw_closed_surface(now,open.button);
            if(valid)*button=open.button;
        } else if(valid && mrw_job->kind==MRW_CLOSE) {
            valid=now->layout.shown && mrw_binding(&now->layout,MRW_CLOSE,&close) && close.enabled &&
                !memcmp(&close,&mrw_job->close,sizeof(close)) && mrw_surface(now,close.button);
            if(valid)*button=close.button;
        } else valid=FALSE;
        if(valid) {
            *context=now->root.view.context;*root=now->root.view.root;
            valid=*button==r->tester.ok_button && mrw_current_request(r) &&
                read_exact(*context+0xE0u,special,8) && object_name_is(*special,"_tooltip_root_");
        }
    } __finally {SecureZeroMemory(now,sizeof(*now));HeapFree(GetProcessHeap(),0,now);}
    return valid;
}
static unsigned mrw_admit_action(HMODULE self,ULONG_PTR owner,const MrwSource *expected,
                                 unsigned kind,ULONG_PTR *serial,unsigned *stage,
                                 MrwAdmissionCurrent current,void *opaque) {
    if(!stage)return MRW_ADMIT_REFUSED;
    *stage=MRW_ADMIT_ARGUMENT;
    if(!serial || !expected || !expected->loaded || (kind!=MRW_OPEN && kind!=MRW_CLOSE) ||
       ok_activation_pending() || activation_modifiers())return MRW_ADMIT_REFUSED;
    *serial=0;*stage=MRW_ADMIT_STORAGE;
    MrwJob *next=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*next));if(!next)return MRW_ADMIT_REFUSED;
    *stage=MRW_ADMIT_SOURCE;
    if(!mrw_read(owner,&expected->map,&expected->layout,&next->before)) {
        unsigned result=mgr_view_busy?MRW_ADMIT_BUSY:MRW_ADMIT_REFUSED;
        mrw_free(next);return result;
    }
    *stage=MRW_ADMIT_IDENTITY;
    if(!mrw_source_equal(expected,&next->before)){mrw_free(next);return MRW_ADMIT_REFUSED;}
    *stage=MRW_ADMIT_BINDING;
    BOOL valid=FALSE;
    if(kind==MRW_OPEN)
        valid=!next->before.layout.shown && mrp_binding(&next->before.root,MRP_OPEN_PRESET_MANAGER,&next->open) &&
            next->open.enabled;
    else if(kind==MRW_CLOSE)
        valid=next->before.layout.shown && mrw_binding(&next->before.layout,MRW_CLOSE,&next->close) &&
            next->close.enabled;
    if(!valid){mrw_free(next);return MRW_ADMIT_REFUSED;}
    *stage=MRW_ADMIT_SURFACE;
    if(!(kind==MRW_OPEN?mrw_closed_surface(&next->before,next->open.button):
                         mrw_surface(&next->before,next->close.button))) {
        mrw_free(next);return MRW_ADMIT_REFUSED;
    }
    next->kind=kind;next->owner=owner;next->serial=++mre_serial;if(!next->serial)next->serial=++mre_serial;
    MreJob descriptor={0};descriptor.map=next->before.map;descriptor.root=next->before.root;
    descriptor.owner=owner;descriptor.serial=next->serial;descriptor.kind=MRE_PRESET_BASE+kind;
    ActivationRequest r={0};const MapLayout *l=&next->before.map.layout;const NgLobbyProof *p=&l->proof;
    r.menu_action=TRUE;r.map_action=TRUE;r.map_rules_control=TRUE;r.map_kind=MP_LIST;
    r.map_read_serial=next->serial;r.entry_id=118u;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=l->back;r.map_tab=l->tab;r.map_list=l->list;r.map_game_lobby=next->before.map.vars.model;
    r.tester.ok_button=kind==MRW_OPEN?next->open.button:next->close.button;
    wcscpy(r.label,L"Kontrolka Zasad gry");
    *stage=MRW_ADMIT_ROOTS;
    if(!discover_gui_dialogs_from_roots(&r.found) || !gui_roots_match_found(&r.found) ||
       !tool_dialogs_empty(&r.found)){mrw_free(next);return MRW_ADMIT_REFUSED;}
    *stage=MRW_ADMIT_INTENT;
    if(current && !current(opaque)){mrw_free(next);return MRW_ADMIT_REFUSED;}
    MrwJob *previous=mrw_job;MreJob old=mre_job;mrw_job=next;mre_job=descriptor;
    *stage=MRW_ADMIT_POST;
    if(!post_activation(self,&r,last_input_tick)){mrw_job=previous;mre_job=old;mrw_free(next);return MRW_ADMIT_REFUSED;}
    mrw_free(previous);*serial=next->serial;*stage=MRW_ADMIT_DONE;return MRW_ADMIT_POSTED;
}
static unsigned request_mrw_admission(HMODULE self,ULONG_PTR owner,const MrwSource *expected,
                                      unsigned kind,ULONG_PTR *serial,
                                      MrwAdmissionCurrent current,void *opaque) {
    unsigned stage=0,result=mrw_admit_action(self,owner,expected,kind,serial,&stage,current,opaque);
    /* Fixed numeric metadata only. BUSY is not an action attempt and can be
     * frequent during a frame; log only the eventual post or hard refusal. */
    if(result!=MRW_ADMIT_BUSY)
        activation_log(result==MRW_ADMIT_POSTED?L"preset_admission_posted":L"preset_admission_refused",NULL,NULL,(int)stage);
#ifdef EU5ACCESS_LOBBY_DIAGNOSTICS
    if(result!=MRW_ADMIT_BUSY)
        ldy_log(result==MRW_ADMIT_POSTED?3u:2u,result==MRW_ADMIT_POSTED?*serial:0u,
            stage,!!mgr_view_busy,0,0,InterlockedCompareExchange(&pause_generation,0,0));
#endif
    return result;
}
static BOOL request_mrw_action(HMODULE self,ULONG_PTR owner,const MrwSource *expected,
                               unsigned kind,ULONG_PTR *serial) {
    return request_mrw_admission(self,owner,expected,kind,serial,NULL,NULL)==MRW_ADMIT_POSTED;
}
static BOOL mrw_ack_sample(ULONG_PTR serial,MrwSource *out) {
    if(!out || !mrw_job || !serial || serial!=mrw_job->serial || ok_activation_pending() ||
       mre_job.serial!=serial || mre_job.owner!=mrw_job->owner ||
       mre_job.kind!=MRE_PRESET_BASE+mrw_job->kind)return FALSE;
    if(!mrw_read(mrw_job->owner,&mrw_job->before.map,&mrw_job->before.layout,out) ||
       out->layout.shown!=(mrw_job->kind==MRW_OPEN) ||
       !mrc_root_identity(&out->root,&mrw_job->before.root) ||
       out->root.page_index!=mrw_job->before.root.page_index ||
       !mrp_model_settings_same(&mrw_job->before.model,&out->model) ||
       out->model.ironman!=mrw_job->before.model.ironman ||
       out->model.selected!=mrw_job->before.model.selected ||
       memcmp(&out->presets,&mrw_job->before.presets,sizeof(out->presets)) ||
       memcmp(out->preset,mrw_job->before.preset,sizeof(out->preset)))return FALSE;
    if(mrw_job->kind==MRW_OPEN) {
        MrwBinding close={0};
        return mrw_binding(&out->layout,MRW_CLOSE,&close) && close.enabled && mrw_surface(out,close.button);
    }
    return mrw_closed_surface(out,out->map.layout.back);
}
static BOOL mrw_ack(ULONG_PTR serial,MrwSource *out) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));
    BOOL valid=mrw_ack_sample(serial,out);if(!valid)SecureZeroMemory(out,sizeof(*out));return valid;
}
/* Optional hook for ordinary mre_surface AFTER close ACK. It proves only
 * that same hidden close widget; no active preset acquires Rules permission. */
static BOOL mrw_focus_current(const MrcRoot *root,uintptr_t *button) {
    MrwLayout l={0};
    if(!root || !button || !mrw_job || mrw_job->kind!=MRW_CLOSE ||
       mre_job.serial!=mrw_job->serial || mre_job.owner!=mrw_job->owner ||
       !mrc_root_identity(root,&mrw_job->before.root) || !mrw_layout_snapshot(&root->view,&l) ||
       l.shown || !mrw_layout_identity(&mrw_job->before.layout,&l) ||
       l.node[MRW_CLOSE_BUTTON].widget!=mrw_job->close.button)return FALSE;
    *button=l.node[MRW_CLOSE_BUTTON].widget;return TRUE;
}
#endif
