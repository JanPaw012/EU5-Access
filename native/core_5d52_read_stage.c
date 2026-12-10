/* Isolated front end. The optional tester actor has its own exact 5D52
 * contract. Menu and Credits retain the public reader. */
#define EU5ACCESS_READONLY_RESEARCH
#define EU5ACCESS_5D52_READ_CORE
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
#define S67_TESTER_ACTION_KEYS
#else
#define S67_READ_ONLY_KEYS
#endif
#include "compat_5d52_probe_profile.h"
#define DB67_VT_WINDOW_RVA 0xCF17D88u
#define S67_PUBLIC_ICON_RVA 0xCD412B8u
#define S67_CREDITS_SCROLLBAR_RVA 0xCB05D08u
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
#include "compat_5d52_tester_profile.h"
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
#include "compat_5d52_credits_actor_profile.h"
#endif
#define EU5ACCESS_COMPAT_C0DB_PROFILE_H
#define C0DB_BUTTON_VTABLE_RVA DB67_VT_BUTTON_RVA
#define C0DB_TEXT_VTABLE_RVA DB67_VT_TEXT_RVA
#define C0DB_WINDOW_VTABLE_RVA DB67_VT_WINDOW_RVA
#define C0DB_WIDGET_VTABLE_RVA DB67_VT_WIDGET_RVA
#define C0DB_UBER_WIDGET_VTABLE_RVA DB67_VT_UBER_WIDGET_RVA
#define C0DB_TESTER_ROW_VTABLE_RVA DB67_VT_HBOX_RVA
#define C0DB_GUI_ROOT_TABLE_RVA DB67_ROOT_TABLE_RVA
#define C0DB_TEXTBOX_APPLIED_TEXT_OFFSET DB67_TEXT_STRING_HEADER_OFFSET
#define C0DB_EXE_SHA256_HEX "5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE"
#define C0DB_EXE_SHA256_BYTES DB67_EXE_SHA256_BYTES
#include "eu5access_inprocess.c"
#include "db67_stage.h"
#ifdef EU5ACCESS_5D52_ADAPTIVE_READ
#include "compat_5d52_adaptive_profile.inc"
static _Thread_local BOOL r52_english;
#define S67_FRONTEND_WORDS(EN,PL) (r52_english?(EN):(PL))
#endif
#include "db67_stage_reader.inc"
#include "db67_tester_reader.inc"
#include "db67_credits_content.inc"
#include "db67_stage_keyhook.inc"
#ifdef EU5ACCESS_5D52_MENU_VALUES
#ifndef EU5ACCESS_5D52_TESTER_ACTIONS
#error The 5D52 menu values stage includes the verified tester
#endif
#define S67_MENU_FLOW_RVA S67_PICK_FLOW_RVA
#include "db67_menu_extras.inc"
#endif
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
#ifndef EU5ACCESS_5D52_MENU_VALUES
#error The public-navigation trial uses the verified tester and menu build
#endif
#include "compat_5d52_public_buttons.inc"
#endif
#if defined(EU5ACCESS_5D52_CREDITS_ACTIONS) && !defined(EU5ACCESS_5D52_PUBLIC_NAVIGATION)
#error The Credits actor accepts only selections from public navigation
#endif
#ifdef EU5ACCESS_5D52_OVERLAY_NAVIGATION
#ifndef EU5ACCESS_5D52_CREDITS_ACTIONS
#error Overlay navigation builds on the verified frontend stage
#endif
#include "compat_5d52_frontend_surfaces.inc"
#include "compat_5d52_overlay_chrome.inc"
#endif
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
#ifndef EU5ACCESS_5D52_OVERLAY_NAVIGATION
#error Frontend content uses the verified overlay navigation
#endif
#include "compat_5d52_frontend_content.inc"
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
#ifndef EU5ACCESS_5D52_FRONTEND_CONTENT
#error Closing settings requires frontend content
#endif
#include "compat_5d52_settings_close.inc"
#endif

enum Read52Surface { READ52_NONE, READ52_TESTER, READ52_MENU, READ52_CREDITS, READ52_OVERLAY, READ52_REPLACEMENT };
typedef struct Read52State {
    S67Snapshot snapshot;
    S67CreditsDocument credits;
    S67Tester tester;
    HWND window;
    DWORD updated;
    LONG generation;
    enum Read52Surface mode;
    BOOL ready, discovered;
    int menu_selection, tester_selection;
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
    BOOL public_trial;
    enum Read52Surface public_surface;
    uintptr_t public_root;
    PublicButtonList public_buttons;
    unsigned public_ids[9];
    PublicButtonPosition spoken_button;
#endif
#ifdef EU5ACCESS_5D52_MENU_VALUES
    S67MenuExtras menu_extras;
    uintptr_t menu_extras_attempted;
    unsigned menu_entry_id;
    BOOL menu_entry_known;
#endif
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
    HMODULE self;
    BOOL tester_actions_ready, tester_returned;
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
    unsigned credits_notice;
#endif
#ifdef EU5ACCESS_5D52_OVERLAY_NAVIGATION
    R52OverlayLabels overlay;
    int overlay_selection;
#endif
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
    R52ObservedSurface frontend;
    unsigned frontend_area;
    int frontend_selection[2];
    uint64_t frontend_stamps[2];
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    uintptr_t frontend_anchor[2];
#endif
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    uintptr_t spoken_settings_control;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    unsigned spoken_settings_operation;
    S67Target settings_confirmation;
    DWORD settings_confirmation_tick;
#endif
#endif
} Read52State;

static BOOL r52_image(void) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER dos;
    IMAGE_NT_HEADERS64 nt;
    return base && exact_game_hash() && read_exact(base,&dos,sizeof(dos)) &&
        dos.e_magic==IMAGE_DOS_SIGNATURE && dos.e_lfanew>0 && dos.e_lfanew<=0x10000 &&
        read_exact(base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) && nt.Signature==IMAGE_NT_SIGNATURE &&
        nt.FileHeader.Machine==DB67_PE_MACHINE && nt.FileHeader.TimeDateStamp==DB67_COFF_TIMESTAMP &&
        nt.OptionalHeader.Magic==DB67_PE_OPTIONAL_MAGIC && nt.OptionalHeader.SizeOfImage==DB67_SIZE_OF_IMAGE;
}

static BOOL r52_closed(const S67SurfaceNode *node) {
    return node->state==S67_HIDDEN || node->state==S67_ABSENT;
}

#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
#include "db67_stage_actor.inc"
#else
#include "db67_native_preflight.inc"
#include "db67_stage_picker_point.inc"
#include "db67_input_readiness.inc"
#endif
static volatile LONG s67_actions_disabled;
#define S67_TESTER_MESSAGE_NAME L"EU5Access.5D52.HardwareTester.20261202.v1"
#define s67_closed r52_closed
#include "db67_tester_control.inc"
#undef s67_closed
#endif

#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
static BOOL r52_same_frontend(const R52ObservedSurface *first,const R52ObservedSurface *second) {
    return second && second->address==first->address && second->parent==first->parent &&
        second->owner==first->owner && second->name_id==first->name_id && second->type==first->type;
}

static void r52_set_frontend(Read52State *state,const R52ObservedSurface *candidate) {
    if(!r52_same_frontend(&state->frontend,candidate)){
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
        state->spoken_settings_control=0;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        state->spoken_settings_operation=0;
        state->settings_confirmation_tick=0;
#endif
#endif
        state->frontend_area=0;
        ZeroMemory(state->frontend_selection,sizeof(state->frontend_selection));
        ZeroMemory(state->frontend_stamps,sizeof(state->frontend_stamps));
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        ZeroMemory(state->frontend_anchor,sizeof(state->frontend_anchor));
#endif
        state->ready=FALSE;
    }
    state->frontend=*candidate;
}

static enum Read52Surface r52_try_replacement(Read52State *state) {
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey))return READ52_NONE;
    const R52ObservedSurface *candidate=r52_frontend_candidate(&survey,TRUE);
    if(!r52_content_kind(candidate))return READ52_NONE;
    r52_set_frontend(state,candidate);
    return READ52_REPLACEMENT;
}
#endif

#ifdef EU5ACCESS_5D52_OVERLAY_NAVIGATION
static BOOL r52_read_overlay(Read52State *state) {
    R52SurfaceSurvey survey;
    R52OverlayLabels labels;
    if(!r52_surface_survey(&survey))return FALSE;
    const R52ObservedSurface *candidate=r52_overlay_candidate(&survey);
    if(!candidate)return FALSE;
    R52ObservedSurface first=*candidate;
    if(!r52_overlay_labels(&first,&labels) || !r52_surface_survey(&survey))return FALSE;
    candidate=r52_overlay_candidate(&survey);
    if(!candidate || candidate->address!=first.address || candidate->parent!=first.parent ||
       candidate->owner!=first.owner || candidate->name_id!=first.name_id)return FALSE;
    if(state->mode!=READ52_OVERLAY || state->overlay.window!=labels.window)state->overlay_selection=0;
    state->overlay=labels;
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
    r52_set_frontend(state,candidate);
#endif
    return TRUE;
}
#endif

static enum Read52Surface r52_menu_or_credits(const S67Surface *surface,BOOL menu_visible,unsigned menu_count) {
    if(surface->view.state==S67_SHOWN && surface->document.state==S67_SHOWN)return READ52_CREDITS;
    if(menu_visible && menu_count && r52_closed(&surface->view) && r52_closed(&surface->document))return READ52_MENU;
    return READ52_NONE;
}

static enum Read52Surface r52_refresh(Read52State *state) {
    S67Snapshot *snap=&state->snapshot;
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
    if(state->mode==READ52_REPLACEMENT){
        enum Read52Surface replacement=r52_try_replacement(state);
        if(replacement!=READ52_NONE)return replacement;
    }
    uint32_t panel_flags=0;
    if(state->discovered && read_exact(snap->menu.panel+DB67_WIDGET_FLAGS_OFFSET,&panel_flags,sizeof(panel_flags)) &&
       (panel_flags&8u)){
        enum Read52Surface replacement=r52_try_replacement(state);
        if(replacement!=READ52_NONE)return replacement;
    }
#endif
    if (!state->discovered) {
        state->discovered=s67_discover(snap);
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
        if(!state->discovered)return r52_try_replacement(state);
        if(read_exact(snap->menu.panel+DB67_WIDGET_FLAGS_OFFSET,&panel_flags,sizeof(panel_flags)) &&
           (panel_flags&8u)){
            enum Read52Surface replacement=r52_try_replacement(state);
            if(replacement!=READ52_NONE)return replacement;
        }
#else
        if (!state->discovered) return READ52_NONE;
#endif
    } else {
        snap->menu_context=s67_read_menu(&snap->menu,snap->labels);
        if (snap->menu_context==CONTEXT_LOST) {
            state->discovered=FALSE;
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
            return r52_try_replacement(state);
#else
            return READ52_NONE;
#endif
        }
    }
    SecureZeroMemory(&state->tester,sizeof(state->tester));
    if (snap->menu_context==CONTEXT_BLOCKED) {
        if(s67t_read(&snap->menu,&state->tester))return READ52_TESTER;
#ifdef EU5ACCESS_5D52_OVERLAY_NAVIGATION
        if(r52_read_overlay(state))return READ52_OVERLAY;
        ZeroMemory(&state->overlay,sizeof(state->overlay));
#endif
        return READ52_NONE;
    }
    if (snap->menu_context!=CONTEXT_MENU || !s67_surface_read(&snap->menu,&snap->surface))
        return READ52_NONE;
    const BOOL menu_visible=
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
        read_exact(snap->menu.panel+DB67_WIDGET_FLAGS_OFFSET,&panel_flags,sizeof(panel_flags)) && !(panel_flags&8u);
#else
        TRUE;
#endif
    return r52_menu_or_credits(&snap->surface,menu_visible,snap->menu.count);
}

static BOOL r52_focus(HWND window) {
    return window && window==GetForegroundWindow() && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0);
}

static BOOL r52_speak(const Read52State *state, Speech *speech, const WCHAR *text) {
    return text[0] && r52_focus(state->window) && speech->test()==0 &&
        speech->cancel()==0 && r52_focus(state->window) && speech->speak(text)==0;
}

#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
static void r52_public_clear(Read52State *state) {
    state->public_root=0;
    state->public_surface=READ52_NONE;
    state->public_buttons.count=0;
    state->spoken_button=(PublicButtonPosition){0};
}

static BOOL r52_public_prepare(Read52State *state) {
    const Menu *menu=&state->snapshot.menu;
    BOOL tester=state->mode==READ52_TESTER;
    uintptr_t root=tester ? state->tester.text.window : menu->panel;
    if (state->public_root!=root || state->public_surface!=state->mode) {
        r52_public_clear(state);
        BOOL okay=tester ? r52_public_tester(menu,&state->tester,&state->public_buttons) :
                          r52_public_menu(menu,&state->public_buttons);
        if (!okay) return FALSE;
        state->public_root=root;
        state->public_surface=state->mode;
    }
    BOOL matches=tester ? r52_public_tester_matches(&state->tester,&state->public_buttons) :
                         r52_public_menu_matches(menu,&state->public_buttons);
    if (!matches) {
        r52_public_clear(state);
        return FALSE;
    }
    if (!tester) {
        for (unsigned i=0;i<state->public_buttons.count;++i) {
            uintptr_t control=state->public_buttons.items[i].control;
            for (unsigned id=1;id<=9;++id)
                if (menu->found.button[id].address==control) state->public_ids[i]=id;
        }
    }
    return TRUE;
}

static BOOL r52_public_order(const Read52State *state, MenuEntries *entries) {
    unsigned used=0;
    for (unsigned i=0;i<entries->count;++i) {
        if (!entries->ids[i] || entries->ids[i]>9) continue;
        if (used==state->public_buttons.count) return FALSE;
        entries->ids[i]=state->public_ids[used++];
    }
    return used==state->public_buttons.count;
}

static BOOL r52_public_menu_caption(Read52State *state,unsigned id) {
    uintptr_t context=0;
    if (!read_exact(state->public_root+DB67_WIDGET_CONTEXT_OFFSET,&context,sizeof(context))) return FALSE;
    for (unsigned i=0;i<state->public_buttons.count;++i)
        if (state->public_ids[i]==id){
            WCHAR caption[64];
            if(!r52_public_caption(&state->public_buttons.items[i],context,label_texts[id],caption))return FALSE;
            wcscpy(state->snapshot.labels[id],caption);
            return TRUE;
        }
    return FALSE;
}

static BOOL r52_public_nominated(const Read52State *state) {
    const PublicButtonPosition *position=&state->spoken_button;
    const PublicButtonList *current=&state->public_buttons;
    return position->control && current->count==1 &&
           current->items[0].control==position->control && current->items[0].caption==position->caption &&
           current->items[0].group==position->group;
}
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
#include "core_5d52_credits_control.inc"
#endif

#ifdef EU5ACCESS_5D52_MENU_VALUES
static BOOL r52_format_menu(Read52State *state,const S67MenuValues *values,int direction,WCHAR out[MAX_TESTER_SPEECH]) {
    int before=-1;
    if(state->menu_entry_known)
        before=menu_entries_index_of(&values->entries,(int)state->menu_entry_id);
    int position=move_selection(before<0?0:before,direction,values->entries.count);
    const WCHAR *lead=state->tester_returned?L"Tester zamknięty. ":L"";
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
    if(state->credits_notice==S67_BACK_CREDITS)lead=L"Zamknięto Twórców. ";
#endif
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
    if (state->public_trial) {
        if (position<0 || (unsigned)position>=values->entries.count) return FALSE;
        unsigned id=values->entries.ids[position];
        if (id && id<=9 && state->public_surface==READ52_MENU)(void)r52_public_menu_caption(state,id);
    }
#endif
    if(!s67m_format_display(values,state->snapshot.labels,(unsigned)position,!state->ready,FALSE,lead,out))
        return FALSE;
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
    if(state->public_trial && r52_credits_available() && values->entries.ids[position]==S67_OPEN_CREDITS){
        const WCHAR hint[]=L" Enter otwiera Twórców.";
        size_t used=wcslen(out);
        if(used+sizeof(hint)/sizeof(*hint)>MAX_TESTER_SPEECH)return FALSE;
        memcpy(out+used,hint,sizeof(hint));
    }
#ifdef EU5ACCESS_5D52_MENU_REPAIR
    if(state->public_trial && r52_credits_available() && state->public_surface==READ52_MENU &&
       s67_menu_open_action(values->entries.ids[position])){
        const WCHAR hint[]=L" Enter otwiera okno.";
        size_t used=wcslen(out);
        if(used+sizeof(hint)/sizeof(*hint)>MAX_TESTER_SPEECH)return FALSE;
        memcpy(out+used,hint,sizeof(hint));
    }
#endif
#endif
    state->menu_entry_id=values->entries.ids[position];
    state->menu_entry_known=TRUE;
    const Menu *menu=&state->snapshot.menu;
    for(unsigned i=0;i<menu->count;++i)if(menu->order[i]==state->menu_entry_id)state->menu_selection=(int)i;
    return TRUE;
}

static BOOL r52_render_menu_values(Read52State *state,int direction,WCHAR out[MAX_TESTER_SPEECH]) {
#ifdef EU5ACCESS_5D52_ADAPTIVE_READ
    if(r52_adaptive.type_count)return FALSE;
#endif
    uintptr_t panel=state->snapshot.menu.panel;
    if(!panel)return FALSE;
    if(state->menu_extras_attempted!=panel){
        state->menu_extras_attempted=panel;
        s67m_discover(&state->snapshot,&state->menu_extras);
    }
    if(state->menu_extras.panel!=panel)return FALSE;
    S67MenuValues values;
    BOOL okay=s67m_read(&state->snapshot,&state->menu_extras,&values);
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
    if (okay && state->public_trial && state->public_surface==READ52_MENU) {
        MenuEntries ordered=values.entries;
        if(r52_public_order(state,&ordered))values.entries=ordered;
    }
#endif
    if (okay) okay=r52_format_menu(state,&values,direction,out);
    SecureZeroMemory(&values,sizeof(values));
    return okay;
}
#endif

#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
static unsigned r52_next_frontend_area(R52ContentKind kind,unsigned area,int direction) {
    unsigned count=kind==R52_CONTENT_SETTINGS?3u:2u;
    return (area+(direction==NAV_AREA_PREV?count-1u:1u))%count;
}

static BOOL r52_render_frontend(Read52State *state,int direction,BOOL area_changed,WCHAR out[MAX_TESTER_SPEECH]) {
    const BOOL replacement=state->mode==READ52_REPLACEMENT;
    unsigned area=replacement?R52_BODY_OPTIONS:state->frontend_area;
    int *selection=&state->frontend_selection[area-1];
    uint64_t *previous_stamp=&state->frontend_stamps[area-1];
    BOOL opening=!state->ready || area_changed;
    const WCHAR *prefix=opening && !replacement?
        (area==R52_BODY_FOOTER?S67_FRONTEND_WORDS(L"Panel buttons. ",L"Przyciski panelu. "):
            S67_FRONTEND_WORDS(L"Panel contents. ",L"Treść panelu. ")):L"";
    R52ContentList content;
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    WCHAR line[MAX_TESTER_SPEECH];
    BOOL collected=r52_content_list(&state->frontend,area,&content);
    BOOL known=FALSE;
    int next=0;
    uint64_t stamp=0;
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    uintptr_t close=0,close_status=0;
    state->spoken_settings_control=0;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    state->spoken_settings_operation=0;
#endif
    if(collected && area==R52_BODY_FOOTER && r52_credits_available())
        r52_settings_close_button(&state->frontend,&close,&close_status);
#endif
    if(collected){
        stamp=content.count;
        for(unsigned i=0;i<content.count;++i){
            const R52ContentLine *item=&content.items[i];
            stamp=(stamp^(uint64_t)item->label)*UINT64_C(1099511628211);
        }
        int current=stamp==*previous_stamp?*selection:0;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        if(stamp!=*previous_stamp && state->frontend_anchor[area-1]){
            for(unsigned i=0;i<content.count;++i)
                if(content.items[i].label==state->frontend_anchor[area-1]){current=(int)i;break;}
        }
#endif
        next=move_selection(current,direction,content.count);
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
        if(close && content.items[next].label==close_status){
            wcscpy(line,L"Zamknij panel. Enter zamyka bez zmiany ustawień");
            known=TRUE;
        }else
#endif
        known=r52_content_format(&state->frontend,&content.items[next],line);
    }
    BOOL stable=rds_finish(proof,collected);
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey) ||
       !r52_same_frontend(&state->frontend,r52_frontend_candidate(&survey,replacement)))return FALSE;
    if(stable){
        *previous_stamp=stamp;
        *selection=next;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        state->frontend_anchor[area-1]=content.items[next].label;
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
        if(close && content.items[next].label==close_status){
            state->spoken_settings_control=close;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
            state->spoken_settings_operation=S67_CLOSE_CLEAN_SETTINGS;
#endif
        }
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        else if(known && r52_credits_available() && area==R52_BODY_FOOTER && next<2){
            S67Target target={0};
            const unsigned operation=next==0?S67_SETTINGS_RESTORE:S67_SETTINGS_SAVE;
            RdsScope *footer_proof=rds_begin();
            if(footer_proof && rds_finish(footer_proof,r52_settings_footer_target(&state->frontend,operation,&target)) &&
               target.textbox==content.items[next].label && target.button==content.items[next].control){
                state->spoken_settings_control=target.button;
                state->spoken_settings_operation=operation;
            }
        }
        else if(known && r52_credits_available() && area==R52_BODY_OPTIONS){
            const R52ContentLine *item=&content.items[next];
            unsigned operation=S67_SETTINGS_CHECKBOX;
            if(replacement)operation=S67_FRONTEND_BACK;
            else if(item->role==R52_LINE_ACHIEVEMENTS_CLOSE)operation=S67_ACHIEVEMENT_CLOSE;
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
            unsigned widget_operation=r52_widget_operation(item);
            if(widget_operation)operation=widget_operation;
#endif
            S67Target target={.entry_id=operation};
            RdsScope *control_proof=rds_begin();
            BOOL bound=FALSE;
            if(control_proof){
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
                if(widget_operation)bound=r52_widget_action_line(&state->frontend,item,(unsigned)next,&target,TRUE);
                else
#endif
                if(operation==S67_SETTINGS_CHECKBOX)bound=r52_settings_checkbox_line(&state->frontend,item,&target) &&
                    r52_settings_unmanaged_binding(&target);
                else if((unsigned)next+1u==content.count)bound=r52_frontend_control(&state->frontend,0,&target,TRUE);
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
                if(!bound && operation==S67_SETTINGS_CHECKBOX && item->role==R52_LINE_SETTING){
                    target=(S67Target){.entry_id=S67_WIDGET_VALUE_NEXT};
                    bound=r52_adjust_line(&state->frontend,item,(unsigned)next,&target,FALSE);
                }
#endif
            }
            if(control_proof && rds_finish(control_proof,bound) &&
               target.textbox==item->label){
                state->spoken_settings_control=
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
                    s67_widget_value_action(target.entry_id)?target.page:
#endif
                    target.button;
                state->spoken_settings_operation=target.entry_id;
            }
        }
#endif
#endif
    }
    if(!stable || !known){
        const WCHAR *reason=stable?S67_FRONTEND_WORDS(L"This item is unavailable.",L"Nie można teraz odczytać tej pozycji."):
            S67_FRONTEND_WORDS(L"The panel contents could not be verified.",L"Nie można teraz potwierdzić treści.");
        int written=swprintf(out,MAX_TESTER_SPEECH,L"%ls%ls",prefix,reason);
        return written>0 && written<(int)MAX_TESTER_SPEECH;
    }
    const WCHAR *hint=L"";
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(state->spoken_settings_control && state->spoken_settings_operation!=S67_CLOSE_CLEAN_SETTINGS)
        hint=state->spoken_settings_operation==S67_SETTINGS_CHECKBOX?L" Spacja zmienia stan.":L" Enter aktywuje.";
    if(state->credits_notice==S67_SETTINGS_RESTORE)prefix=L"Odrzucono zmiany. ";
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(state->credits_notice==S67_WIDGET_SCENARIO)prefix=L"Wybrano kraj. ";
    if(state->credits_notice==S67_WIDGET_SAVE_GROUP)prefix=L"Otwarta grupa zapisów. ";
    if(state->credits_notice==S67_WIDGET_GROUP)prefix=L"Zmieniono rozwinięcie grupy. ";
    if(state->credits_notice==S67_WIDGET_OUTDATED)prefix=L"Zmieniono filtr zapisów. ";
    if(s67_widget_value_action(state->spoken_settings_operation))hint=L" Lewa i prawa zmieniają wartość.";
#endif
#endif
    int written=swprintf(out,MAX_TESTER_SPEECH,S67_FRONTEND_WORDS(L"%ls%ls. %u of %u.%ls",L"%ls%ls. %u z %u.%ls"),
        prefix,line,(unsigned)next+1,content.count,hint);
    return written>0 && written<(int)MAX_TESTER_SPEECH;
}
#endif

static BOOL r52_render(Read52State *state, int direction, WCHAR text[MAX_TESTER_SPEECH]) {
    const WCHAR *label=NULL, *heading=L"", *suffix=L"", *result=L"";
    unsigned position=0,count=0;
    BOOL opening=!state->ready;
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
    BOOL area_changed=state->mode==READ52_OVERLAY && (direction==NAV_AREA_NEXT || direction==NAV_AREA_PREV);
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    state->spoken_settings_control=0;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    state->spoken_settings_operation=0;
#endif
#endif
    if(area_changed){
        state->frontend_area=r52_next_frontend_area(r52_content_kind(&state->frontend),state->frontend_area,direction);
        direction=0;
    }
    if(state->mode==READ52_REPLACEMENT || (state->mode==READ52_OVERLAY && state->frontend_area))
        return r52_render_frontend(state,direction,area_changed,text);
#endif
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
    WCHAR public_caption[64];
#endif
    if (state->mode==READ52_TESTER) {
        state->tester_selection=move_selection(state->tester_selection,direction,2);
        count=2;position=(unsigned)state->tester_selection;
        heading=position?L"":S67_FRONTEND_WORDS(L"Hardware checker. ",L"Tester sprzętu. ");
        label=position ? state->tester.text.button_text : state->tester.text.message_text;
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
        if (state->public_trial) {
            state->spoken_button=(PublicButtonPosition){0};
            if (position) {
                if (state->public_buttons.count!=1 ||
                    !r52_public_caption(&state->public_buttons.items[0],state->tester.context,"OK",public_caption)) return FALSE;
                state->spoken_button=state->public_buttons.items[0];
                label=public_caption;
            }
        }
#endif
    } else if (state->mode==READ52_MENU) {
#ifdef EU5ACCESS_5D52_MENU_VALUES
        if(r52_render_menu_values(state,direction,text))return TRUE;
#endif
        count=state->snapshot.menu.count;
        state->menu_selection=move_selection(state->menu_selection,direction,count);
        position=(unsigned)state->menu_selection;
        if (position>=count) return FALSE;
        unsigned id=state->snapshot.menu.order[position];
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
        if (state->public_trial && state->public_surface==READ52_MENU && id && id<=9)
            (void)r52_public_menu_caption(state,id);
#endif
        if (!id || id>9) return FALSE;
#ifdef EU5ACCESS_5D52_MENU_VALUES
        state->menu_entry_id=id;
        state->menu_entry_known=TRUE;
#endif
        label=state->snapshot.labels[id];heading=opening?S67_FRONTEND_WORDS(L"Main menu. ",L"Menu główne. "):L"";
    } else if (state->mode==READ52_CREDITS) {
        S67CreditsDocument *content=&state->credits;
        if (content->lines.loaded && !s67c_current(&state->snapshot.menu,content))
            s67c_clear(content);
        if (!content->lines.loaded && !s67c_load(&state->snapshot,content)) return FALSE;
#ifdef EU5ACCESS_5D52_ADAPTIVE_READ
        if(S67_READ_ADAPTIVE)r52_english=!wcscmp(content->layout.back.label,L"Back");
#endif
        count=credits_total(&content->lines);
        content->lines.selection=move_selection(content->lines.selection,direction,count);
        position=(unsigned)content->lines.selection;
        if (position>=count) return FALSE;
        label=position<content->lines.count ? content->lines.text+content->lines.lines[position].offset :
                                             content->layout.back.label;
        heading=opening?S67_FRONTEND_WORDS(L"Credits. ",L"Twórcy. "):L"";
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
        if(state->public_trial && r52_credits_scope(state) && position==content->lines.count){
            if(!r52_public_caption(&state->public_buttons.items[0],content->layout.back.context,"Wstecz",public_caption))
                return FALSE;
            label=public_caption;
        }
#endif
#ifdef EU5ACCESS_5D52_OVERLAY_NAVIGATION
    } else if (state->mode==READ52_OVERLAY) {
        if(!state->overlay.window || !state->overlay.count || state->overlay.count>R52_OVERLAY_TABS)return FALSE;
        count=state->overlay.count+1;
        state->overlay_selection=move_selection(state->overlay_selection,direction,count);
        position=(unsigned)state->overlay_selection;
        if(position>=count)return FALSE;
        label=position?state->overlay.tabs[position-1]:state->overlay.title;
#endif
    }
    if (!label || !label[0]) return FALSE;
    if (opening) suffix=S67_FRONTEND_WORDS(L" Use Up, Down, Home and End to read.",L" Strzałki, Home i End służą do odczytu.");
#ifdef EU5ACCESS_5D52_OVERLAY_NAVIGATION
    if(state->mode==READ52_OVERLAY) {
        if(position)suffix=S67_FRONTEND_WORDS(L" Tab.",L" Zakładka.");
        else if(opening)suffix=S67_FRONTEND_WORDS(L" Use Up and Down to read the tabs.",L" Strzałki czytają nazwy zakładek.");
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
        if(area_changed)suffix=S67_FRONTEND_WORDS(L" Tabs.",L" Zakładki.");
        else if(opening && !position)suffix=S67_FRONTEND_WORDS(L" Use Up and Down to read the tabs. Press Tab for panel contents.",
            L" Strzałki czytają nazwy zakładek. Tab przechodzi do treści.");
#endif
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
        if(position && r52_credits_available() && r52_content_kind(&state->frontend)==R52_CONTENT_SETTINGS){
            state->spoken_settings_control=state->overlay.controls[position-1];
            suffix=L" Zakładka. Enter przełącza.";
        }
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        else if(position && r52_credits_available() && r52_content_kind(&state->frontend)==R52_CONTENT_ACHIEVEMENTS){
            S67Target filter={.entry_id=S67_ACHIEVEMENT_FILTER};
            RdsScope *proof=rds_begin();
            if(proof && rds_finish(proof,r52_frontend_control(&state->frontend,(unsigned)position-1,&filter,FALSE)) &&
               filter.button==state->overlay.controls[position-1]){
                if(filter.value_before==filter.page_index*2u)suffix=L" Filtr aktywny.";
                else{
                    state->spoken_settings_control=filter.button;
                    state->spoken_settings_operation=S67_ACHIEVEMENT_FILTER;
                    suffix=L" Enter wybiera filtr.";
                }
            }
        }
#endif
#endif
    }
#endif
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
    if (state->mode==READ52_TESTER && state->tester_actions_ready)
        suffix=position?L" Enter lub Escape zamyka tester.":L" Dół lub End wybiera OK. Escape zamyka tester.";
    if (state->mode==READ52_MENU && state->tester_returned) result=L"Tester zamknięty. ";
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
    if(state->mode==READ52_MENU && state->credits_notice==S67_BACK_CREDITS)result=L"Zamknięto Twórców. ";
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    if(state->mode==READ52_MENU && state->credits_notice==S67_CLOSE_CLEAN_SETTINGS)result=L"Zamknięto Ustawienia. ";
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(state->mode==READ52_MENU && state->credits_notice==S67_SETTINGS_SAVE)
        result=L"Gra zapisała plik ustawień i zamknęła panel. ";
    if(state->mode==READ52_MENU && state->credits_notice==S67_ACHIEVEMENT_CLOSE)result=L"Zamknięto Osiągnięcia. ";
    if(state->mode==READ52_MENU && state->credits_notice==S67_FRONTEND_BACK)result=L"Powrót do menu głównego. ";
#endif
    if(state->mode==READ52_OVERLAY && state->credits_notice==S67_SETTINGS_TAB)result=L"Zakładka aktywna. ";
#endif
    if(state->public_trial && r52_credits_available()){
        if(r52_credits_menu_selected(state))suffix=L" Enter otwiera Twórców.";
#ifdef EU5ACCESS_5D52_MENU_REPAIR
        if(state->mode==READ52_MENU && state->public_surface==READ52_MENU &&
           state->menu_entry_known && s67_menu_open_action(state->menu_entry_id))suffix=L" Enter otwiera okno.";
#endif
        if(state->mode==READ52_CREDITS && state->public_surface==READ52_CREDITS && state->public_buttons.count==1){
            if(r52_credits_selected(state))suffix=L" Enter lub Escape wraca do menu.";
            else if(opening)suffix=L" Strzałki czytają dokument. End wybiera Wstecz. Escape wraca do menu.";
        }
    }
#endif
    int n=swprintf(text,MAX_TESTER_SPEECH,S67_FRONTEND_WORDS(L"%ls%ls%ls. %u of %u.%ls",L"%ls%ls%ls. %u z %u.%ls"),
        result,heading,label,position+1,count,suffix);
    return n>0 && n<(int)MAX_TESTER_SPEECH;
}

static unsigned r52_key_context(const Read52State *state) {
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
    if(state->mode==READ52_OVERLAY && state->frontend_area==R52_BODY_OPTIONS &&
       state->spoken_settings_control && s67_widget_value_action(state->spoken_settings_operation))
        return S67_FRONTEND_VALUE_CONTEXT;
#endif
    if(state->mode==READ52_REPLACEMENT && (state->spoken_settings_operation==S67_FRONTEND_BACK
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
       || r52_widget_view_action(state->spoken_settings_operation)
#endif
       ) &&
       state->spoken_settings_control)return S67_FRONTEND_BUTTON_CONTEXT;
    if(state->mode==READ52_OVERLAY && state->frontend_area==R52_BODY_OPTIONS &&
       state->spoken_settings_control && state->spoken_settings_operation==S67_SETTINGS_CHECKBOX)
        return S67_SETTINGS_CHECKBOX_CONTEXT;
#endif
    if(state->mode==READ52_OVERLAY && state->spoken_settings_control)
        return S67_SETTINGS_CLOSE_CONTEXT;
#endif
    if(state->mode==READ52_OVERLAY && r52_content_kind(&state->frontend))return S67_FRONTEND_AREAS_CONTEXT;
#endif
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
    if (state->mode==READ52_TESTER && state->tester_actions_ready) {
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
        if (state->public_trial) return r52_public_nominated(state) ? 2u : 1u;
#endif
        return state->tester_selection==1 ? 2u : 1u;
    }
#else
    (void)state;
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
    if(state->public_trial && r52_credits_available()){
        if(r52_credits_menu_selected(state) && state->public_surface==READ52_MENU)return 3u;
#ifdef EU5ACCESS_5D52_MENU_REPAIR
        if(state->mode==READ52_MENU && state->public_surface==READ52_MENU &&
           state->menu_entry_known && s67_menu_open_action(state->menu_entry_id))return 3u;
#endif
        if(state->mode==READ52_CREDITS && state->public_surface==READ52_CREDITS && state->public_buttons.count==1)
            return r52_credits_selected(state)?5u:4u;
    }
#endif
    return 0;
}

static void r52_tick(Read52State *state, Speech *speech) {
    HWND foreground=GetForegroundWindow();
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
    if(r52_credits_poll(state,speech))return;
#endif
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
    BOOL success=FALSE,finished=FALSE;
    if (s67t_poll(&success,&finished)) {
        if (finished) {
            state->updated=0;
            state->ready=FALSE;
            state->tester_actions_ready=FALSE;
            state->tester_returned=success;
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
            r52_public_clear(state);
#endif
            if (success) {
                state->discovered=FALSE;
                state->menu_selection=0;
#ifdef EU5ACCESS_5D52_MENU_VALUES
                state->menu_entry_known=FALSE;
#endif
            } else {
                s67t_speak(speech,L"Nie można potwierdzić zamknięcia testera.");
            }
            WCHAR status[192];
            S67TesterOutcome outcome=s67t_last_result;
            if (swprintf(status,192,L"5d52_tester_close_%ls phase=%u called=%u returned=%u fault=%u terminal=%u",
                success?L"ack":L"refused",outcome.phase,outcome.called,outcome.returned,outcome.fault,outcome.terminal)>0)
                core_status(status);
        }
        return;
    }
#endif
    if (!r52_focus(foreground) || speech->test()!=0) {
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        r52_settings_disarm(state);
#endif
        s67_gate(FALSE,FALSE,NULL);
        state->ready=FALSE;
        state->window=NULL;
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
        r52_public_clear(state);
#endif
        return;
    }
    if (state->window!=foreground || state->generation!=generation) {
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        r52_settings_disarm(state);
#endif
        s67_gate(FALSE,FALSE,NULL);
        state->window=foreground;
        state->generation=generation;
        state->ready=FALSE;
        state->updated=0;
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
        r52_public_clear(state);
#endif
#ifdef EU5ACCESS_5D52_MENU_VALUES
        state->menu_extras_attempted=0;
#endif
    }
    int direction=state->ready ? take_input() : 0;
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
    if(direction && direction!=NAV_ACTIVATE)r52_settings_disarm(state);
#endif
    DWORD key_tick=last_input_tick;
    if (direction && GetTickCount()-key_tick>=S67_PHYSICAL_TTL_MS) direction=0;
    if (!direction && GetTickCount()-state->updated<300u) {
        if (state->ready) s67_gate(TRUE,r52_key_context(state),state->window);
        return;
    }
    state->updated=GetTickCount();
    enum Read52Surface previous=state->mode;
    state->mode=r52_refresh(state);
    if (previous!=state->mode) {
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        r52_settings_disarm(state);
#endif
        s67_gate(FALSE,FALSE,NULL);
        if (previous==READ52_CREDITS) s67c_clear(&state->credits);
#ifdef EU5ACCESS_5D52_OVERLAY_NAVIGATION
        if(previous==READ52_OVERLAY)ZeroMemory(&state->overlay,sizeof(state->overlay));
#endif
#ifdef EU5ACCESS_5D52_FRONTEND_CONTENT
        if(state->mode!=READ52_OVERLAY && state->mode!=READ52_REPLACEMENT)
            ZeroMemory(&state->frontend,sizeof(state->frontend));
#endif
#ifdef EU5ACCESS_5D52_MENU_VALUES
        if(previous==READ52_MENU)state->menu_extras_attempted=0;
#endif
        state->ready=FALSE;
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
        state->spoken_settings_control=0;
#endif
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
        r52_public_clear(state);
        if (state->public_trial && direction==NAV_ACTIVATE && previous==READ52_TESTER)
            s67t_speak(speech,L"Nie można teraz potwierdzić działania OK testera.");
#endif
        direction=0;
    }
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
    /* A failed discovery of optional action targets is not a failure of
     * the menu captions that s67_read_menu already verified this tick. */
    if (state->public_trial && (state->mode==READ52_TESTER || state->mode==READ52_MENU) &&
        !r52_public_prepare(state) && state->mode==READ52_TESTER) {
        BOOL announce=state->ready || direction==NAV_ACTIVATE;
        r52_public_clear(state);
        s67_gate(FALSE,FALSE,NULL);
        state->ready=FALSE;
        if (announce) s67t_speak(speech,L"Nie można teraz potwierdzić pozycji w tym oknie.");
        SecureZeroMemory(&state->tester,sizeof(state->tester));
        return;
    }
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
#ifdef EU5ACCESS_5D52_SETTINGS_CLOSE
    if((state->mode==READ52_OVERLAY
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        || state->mode==READ52_REPLACEMENT
#endif
       ) && state->spoken_settings_control && (direction==NAV_ACTIVATE
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
       || (direction==NAV_TOGGLE && state->frontend_area==R52_BODY_OPTIONS && state->spoken_settings_operation==S67_SETTINGS_CHECKBOX)
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
       || ((direction==NAV_LEFT || direction==NAV_RIGHT) && s67_widget_value_action(state->spoken_settings_operation))
#endif
#endif
       )){
        s67_gate(FALSE,FALSE,NULL);
        if(!r52_settings_post(state,speech,key_tick,direction)){
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
            if(state->spoken_settings_operation==S67_FRONTEND_BACK)
                s67t_speak(speech,L"Nie można teraz potwierdzić przycisku Wstecz.");
            else if(state->spoken_settings_operation==S67_ACHIEVEMENT_FILTER ||
                    state->spoken_settings_operation==S67_ACHIEVEMENT_CLOSE)
                s67t_speak(speech,L"Nie można teraz aktywować kontrolki Osiągnięć.");
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
            else if(r52_widget_action_for(state->spoken_settings_operation))
                s67t_speak(speech,L"Nie można teraz potwierdzić tej kontrolki.");
#endif
            else
#endif
            s67t_speak(speech,state->frontend_area==R52_BODY_FOOTER?
                L"Nie można teraz aktywować przycisku Ustawień.":state->frontend_area==R52_BODY_OPTIONS?
                L"Nie można teraz zmienić wartości.":L"Nie można teraz przełączyć zakładki.");
        }
#ifdef EU5ACCESS_5D52_SETTINGS_EDIT
        if(state->settings_confirmation_tick)s67_gate(TRUE,r52_key_context(state),state->window);
#endif
        return;
    }
#endif
    unsigned operation=S67_OPERATION_NONE;
    if(state->public_trial && direction==NAV_ACTIVATE && r52_credits_menu_selected(state))operation=S67_OPEN_CREDITS;
#ifdef EU5ACCESS_5D52_MENU_REPAIR
    if(state->public_trial && direction==NAV_ACTIVATE && state->mode==READ52_MENU &&
       state->public_surface==READ52_MENU && state->menu_entry_known && s67_menu_open_action(state->menu_entry_id))
        operation=state->menu_entry_id;
#endif
    if(state->public_trial && state->mode==READ52_CREDITS &&
       (direction==NAV_BACK || (direction==NAV_ACTIVATE && r52_credits_selected(state))))operation=S67_BACK_CREDITS;
    if(operation){
        s67_gate(FALSE,FALSE,NULL);
        BOOL nominated=operation==S67_OPEN_CREDITS ||
#ifdef EU5ACCESS_5D52_MENU_REPAIR
            s67_menu_open_action(operation) ||
#endif
            r52_credits_scope(state);
        if(!nominated || !r52_credits_post(state,operation,key_tick)){
#ifdef EU5ACCESS_5D52_MENU_REPAIR
            if(s67_menu_open_action(operation)){
                s67t_speak(speech,L"Nie można teraz potwierdzić otwarcia wybranego okna.");
                core_status(L"5d52_menu_open_post_refused");
                return;
            }
#endif
            s67t_speak(speech,L"Nie można teraz potwierdzić przycisku Twórców.");
            core_status(L"5d52_credits_post_refused");
        }
        return;
    }
#endif
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
    state->tester_actions_ready=FALSE;
    if (state->mode==READ52_TESTER && !s67t_failed &&
        !InterlockedCompareExchange(&s67_actions_disabled,0,0)) {
        S67TesterBinding binding;
        state->tester_actions_ready=s67t_binding(&state->tester,&binding);
        SecureZeroMemory(&binding,sizeof(binding));
    }
    if (direction==NAV_ACTIVATE || direction==NAV_BACK) {
        BOOL nominated=state->mode==READ52_TESTER &&
            (direction==NAV_BACK || state->tester_selection==1);
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
        if (state->public_trial && direction==NAV_ACTIVATE && state->mode==READ52_TESTER) {
            WCHAR caption[64];
            nominated=r52_public_nominated(state) && state->spoken_button.control==state->tester.text.ok_button &&
                r52_public_caption(&state->spoken_button,state->tester.context,"OK",caption);
            if (!nominated) s67t_speak(speech,L"Nie można teraz potwierdzić działania OK testera.");
        }
#endif
        s67_gate(FALSE,FALSE,NULL);
        if (nominated && (!state->tester_actions_ready ||
            !s67t_post(state->self,&state->snapshot.menu,&state->tester))) {
            s67t_speak(speech,L"Nie można teraz potwierdzić działania OK testera.");
            WCHAR status[112];
            if (swprintf(status,112,L"5d52_tester_post_refused bound=%u reason=%u error=%u",
                (unsigned)state->tester_actions_ready,s67t_last_post_reason,s67t_last_post_error)>0)
                core_status(status);
        }
        SecureZeroMemory(&state->tester,sizeof(state->tester));
        return;
    }
#endif
    if (state->mode==READ52_NONE) {
        s67_gate(FALSE,FALSE,NULL);
        return;
    }
    if (!state->ready || direction) {
        WCHAR text[MAX_TESTER_SPEECH]={0};
        state->ready=r52_render(state,direction,text) && r52_speak(state,speech,text);
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
        if (!state->ready) state->spoken_button=(PublicButtonPosition){0};
#endif
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
        if (state->ready && state->mode==READ52_MENU) state->tester_returned=FALSE;
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
        if(state->ready)state->credits_notice=0;
#endif
        SecureZeroMemory(text,sizeof(text));
        SecureZeroMemory(&state->tester,sizeof(state->tester));
    }
    s67_gate(state->ready && r52_focus(state->window),r52_key_context(state),state->window);
}

#ifdef EU5ACCESS_5D52_ADAPTIVE_READ
#include "compat_5d52_adaptive_read.inc"
#endif

#ifndef EU5ACCESS_5D52_READ_SELFTEST
__declspec(dllexport) DWORD WINAPI EU5AccessAutoRun(void *unused) {
    (void)unused;
    if (!r52_image()) {
#ifdef EU5ACCESS_5D52_ADAPTIVE_READ
        WCHAR path[MAX_PATH];
        DWORD length=GetModuleFileNameW(NULL,path,MAX_PATH);
        WCHAR *name=length && length<MAX_PATH?wcsrchr(path,L'\\'):NULL;
        if(!name || _wcsicmp(name+1,L"eu5.exe") ||
           !r52_adaptive_profile((const unsigned char *)GetModuleHandleW(NULL),FALSE,&r52_adaptive)){
            core_status(L"adaptive_profile_refused");
            return 1;
        }
        r52_english=TRUE;
        core_status(L"adaptive_profile_found");
#else
        return 1;
#endif
    }
    HMODULE self=NULL;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                            (const WCHAR *)(uintptr_t)&EU5AccessAutoRun,&self)) return 2;
    Speech speech={0};
    if (!load_speech(self,&speech)) {
        if (speech.dll) FreeLibrary(speech.dll);
        return 3;
    }
    Read52State *state=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*state));
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
    if (state) state->self=self;
#endif
#ifdef EU5ACCESS_5D52_PUBLIC_NAVIGATION
    if (state) state->public_trial=TRUE;
#endif
    s67_hook_started=CreateEventW(NULL,TRUE,FALSE,NULL);
    DWORD thread_id=0;
    HANDLE thread=state && s67_hook_started ? CreateThread(NULL,0,s67_input_thread,self,0,&thread_id) : NULL;
    DWORD result=4;
    if (thread && WaitForSingleObject(s67_hook_started,2000u)==WAIT_OBJECT_0 && s67_keyboard_hook) {
        result=0;
        while (!InterlockedCompareExchange(&stop_requested,0,0)) {
#ifdef EU5ACCESS_5D52_ADAPTIVE_READ
            if(r52_adaptive.type_count)r52_adaptive_tick(state,&speech);
            else
#endif
            r52_tick(state,&speech);
            Sleep(25u);
        }
    }
    InterlockedExchange(&stop_requested,1);
    s67_gate(FALSE,FALSE,NULL);
#ifdef EU5ACCESS_5D52_TESTER_ACTIONS
    s67t_stop();
#endif
#ifdef EU5ACCESS_5D52_CREDITS_ACTIONS
    s67_actor_stop();
#endif
    BOOL joined=!thread;
    if (thread) {
        PostThreadMessageW(thread_id,WM_QUIT,0,0);
        joined=WaitForSingleObject(thread,2000u)==WAIT_OBJECT_0;
        CloseHandle(thread);
    }
    if (joined && s67_hook_started) CloseHandle(s67_hook_started);
    if (state) {
        s67c_clear(&state->credits);
        SecureZeroMemory(state,sizeof(*state));
        HeapFree(GetProcessHeap(),0,state);
    }
    FreeLibrary(speech.dll);
    return result;
}
#endif
