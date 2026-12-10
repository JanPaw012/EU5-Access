#ifndef EU5ACCESS_MAP_COUNTRY_UI
#define EU5ACCESS_MAP_COUNTRY_UI
#include "map_country_flat.inc"
#include "map_country_filter.inc"
typedef struct MpCountryUi {
    MpCountrySource *source;
    MpCountryFlat *flat; /* Owns source in flat mode; source is a borrowed alias. */
    MpCountryFilter *filter; /* Local projection; full source/native indices stay intact. */
    MpCountryCaption *caption;
    MpCountryTreeRow *rows;
    MpCountryTree *tree;
    MapDocument *validation_document;
    unsigned loaded;
    unsigned group_count,group_loaded,representative[MPCT_SUBCONTINENT_LIMIT];
    unsigned name_count,name_loaded,name_index[MP_COUNTRY_LIMIT];
    uint32_t name_group;
    MpCountryLocaleIdentity locale;
    unsigned read_batches;
    DWORD build_started;
    BOOL build_logged;
    unsigned validation_passes;
    DWORD validation_deadline;
    ULONG_PTR serial;
    BOOL open,building,pending,selecting,failed,announced;
    BOOL naming,cancelled_naming,name_error;
    BOOL validating,validation_finish;
    int selection_result;
    int area_request; /* Legacy local handoff; physical List exits use exit_action. */
    int exit_action; /* One key handed to the physical List-close controller. */
    DWORD exit_tick;
    LONG exit_generation;
    unsigned flat_position,flat_target;
    DWORD flat_deadline;
    LONG flat_generation;
    BOOL tree_mode,flat_intent,flat_initial,sort_requested,flat_filter_reset;
} MpCountryUi;
static BOOL mpc_ui_owned(const MpCountryUi *ui) {
    return ui && (ui->pending || (ui->filter && ui->filter->pending));
}
static void mpc_ui_exit_clear(MpCountryUi *ui) {
    if(!ui)return;
    ui->exit_action=0;ui->exit_tick=0;ui->exit_generation=0;
}
/* This is only an immutable intent for the outer controller. The List stays
 * open and its workspace area stays unchanged until a fresh native ACK. */
static BOOL mpc_ui_exit_request(MpCountryUi *ui,int action,Speech *speech) {
    if(action!=NAV_AREA_NEXT && action!=NAV_AREA_PREV && action!=NAV_BACK)return FALSE;
    gate_input(FALSE);
    if(ui->exit_action)return TRUE;
    if(!own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0))return TRUE;
    if(mpc_ui_owned(ui) || ui->selecting) {
        ca_say(speech,L"Lista krajów jest zajęta odczytem lub wyborem. Nie opuszczono listy. Po zakończeniu naciśnij Tab, Shift Tab lub Escape ponownie.");
        return TRUE;
    }
    ui->exit_action=action;ui->exit_tick=last_input_tick;
    ui->exit_generation=InterlockedCompareExchange(&pause_generation,0,0);
    if(ui->building) {ui->building=FALSE;ui->failed=TRUE;}
    ui->naming=FALSE;ui->name_error=FALSE;ui->flat_intent=FALSE;
    ui->validating=FALSE;ui->validation_passes=0;
    return TRUE;
}
static BOOL mpc_ui_exit_input(MpCountryUi *ui,Speech *speech) {
    gate_input_mode(own_window_foreground(),INPUT_MODE_MAP);
    return mpc_ui_exit_request(ui,take_input(),speech);
}
static unsigned mpc_ui_flat_count(const MpCountryUi *ui) {
    return ui && ui->flat?mpfilter_view_count(ui->filter,ui->source):0u;
}
static BOOL mpc_ui_flat_current(const MpCountryUi *ui,const MapDocument *doc,unsigned index) {
    return ui && ui->flat && mpcf_position_current(ui->flat,doc,index) &&
        mpfilter_sourceindex_current(ui->filter,doc,ui->source,index);
}
static const WCHAR *mpc_ui_flat_name(const MpCountryUi *ui,const MapDocument *doc,unsigned index) {
    if(!mpc_ui_flat_current(ui,doc,index))return NULL;
    const WCHAR *text=mpcf_name(ui->flat,doc,index);
    return text && mpc_ui_flat_current(ui,doc,index)?text:NULL;
}
static BOOL mpc_ui_flat_empty_current(const MpCountryUi *ui,const MapDocument *doc) {
    return ui && ui->flat && !mpc_ui_flat_count(ui) &&
        mp_country_source_header_current(doc,ui->source) && mpc_locale_current(&ui->flat->locale) &&
        mpfilter_view_current(ui->filter,doc,ui->source);
}
static BOOL mpc_ui_filter_apply_focus(MpCountryUi *ui,const MapDocument *doc,unsigned native_focus) {
    if(!ui || !ui->flat || ui->tree_mode || mpc_ui_owned(ui) || ui->naming || ui->selecting ||
       !own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0))return FALSE;
    unsigned total=mpc_ui_flat_count(ui);
    if(total?!mpc_ui_flat_current(ui,doc,native_focus):!mpc_ui_flat_empty_current(ui,doc))return FALSE;
    ui->flat_position=ui->flat_target=total?native_focus:UINT32_MAX;
    ui->flat_intent=ui->flat_initial=FALSE;ui->announced=FALSE;
    ui->name_error=ui->failed=ui->validating=ui->validation_finish=FALSE;
    ui->validation_passes=0;ui->selection_result=0;return TRUE;
}
static BOOL mpc_ui_speak(MpCountryUi *,const MapDocument *,Speech *,BOOL);
static void mpc_ui_validate_begin(MpCountryUi *,const MapDocument *,BOOL);
static BOOL mpc_ui_validate_step(MpCountryUi *,const MapDocument *,Speech *);
static BOOL mpc_ui_naming_exit(MpCountryUi *,Speech *);
#include "map_country_flat_ui.inc"
static void mpc_ui_clear(MpCountryUi *ui) {
    if(!ui) return;
    if(ui->filter) {
        if(!mpfilter_clear(ui->filter))return;
        HeapFree(GetProcessHeap(),0,ui->filter);ui->filter=NULL;
    }
    mp_country_tree_free(&ui->tree);
    if(ui->flat) {
        mpcf_clear(ui->flat);HeapFree(GetProcessHeap(),0,ui->flat);
        ui->flat=NULL;ui->source=NULL;
    }
    if(ui->source) {SecureZeroMemory(ui->source,sizeof(*ui->source));HeapFree(GetProcessHeap(),0,ui->source);}
    if(ui->caption) {SecureZeroMemory(ui->caption,sizeof(*ui->caption)*MP_COUNTRY_LIMIT);HeapFree(GetProcessHeap(),0,ui->caption);}
    if(ui->rows) HeapFree(GetProcessHeap(),0,ui->rows);
    if(ui->validation_document) {
        SecureZeroMemory(ui->validation_document,sizeof(*ui->validation_document));
        HeapFree(GetProcessHeap(),0,ui->validation_document);
    }
    ZeroMemory(ui,sizeof(*ui));
}
/* A CLOSED List has a different GUI stamp from its OPEN source. Prepare a
 * completely new source, never transplant a header onto cached members or
 * names. This pure read owns no native operation and does not open the List.
 * The outer controller rechecks its CLOSED/selection/focus lease before
 * committing this provisional view and handing off the area. */
static BOOL mpc_ui_exit_source_prepare(MpCountryUi *next,const MapDocument *doc) {
    if(!next || !doc || !doc->loaded || !doc->list_known || doc->list_visible ||
       !doc->vars.known || doc->vars.selected)return FALSE;
    next->flat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*next->flat));
    if(!next->flat || !mpcf_open(next->flat,doc)) {mpc_ui_clear(next);return FALSE;}
    next->source=next->flat->source;next->locale=next->flat->locale;
    next->loaded=next->flat->count;return TRUE;
}
static void mpc_ui_exit_source_commit(MpCountryUi *ui,MpCountryUi *next) {
    BOOL tree_mode=ui->tree_mode;unsigned position=ui->flat_position;
    mpc_ui_clear(ui);
    if(next) {*ui=*next;ZeroMemory(next,sizeof(*next));}
    ui->tree_mode=tree_mode;ui->flat_position=ui->flat_target=position;
    /* No old captions/filter/tree survive even when the fresh read failed.
     * Buttons remain available; panel readers require the new loaded source. */
    ui->open=FALSE;
}
static void mpc_ui_suspend(MpCountryUi *ui) {
    if(!ui) return;
    mpc_ui_exit_clear(ui);
    mpfilter_suspend(ui->filter);
    /* A pending mailbox remains transport-owned until completion. No heap
     * pointer is held by the hook; pausing never frees its input or output. */
    if(ui->building) {ui->building=FALSE;ui->failed=TRUE;}
    if(ui->naming) {ui->naming=FALSE;ui->cancelled_naming=ui->pending;ui->name_error=FALSE;}
    ui->flat_intent=FALSE;
    ui->validating=FALSE;ui->validation_passes=0;
    ui->selection_result=0;
    ui->announced=FALSE;
}
static BOOL mpc_ui_speak(MpCountryUi *ui,const MapDocument *doc,Speech *speech,BOOL opening) {
    if(!ui->tree_mode && ui->flat) return mpcf_ui_speak(ui,doc,speech,opening);
    WCHAR text[MAX_TESTER_SPEECH]={0},out[MAX_TESTER_SPEECH]={0};BOOL ok=FALSE;
    if(ui->tree && mp_country_tree_format(ui->tree,text,MAX_TESTER_SPEECH)) {
        int n=opening?swprintf(out,MAX_TESTER_SPEECH,
            L"Drzewo. Pozycji: %u. Prawa rozwija; przy pierwszym rozwinięciu podgrupy przygotowuje jej nazwy krajów. Lewa zwija lub wraca do rodzica. Enter wybiera kraj. Tab przechodzi do zakładek informacji; Shift Tab do przycisków. %ls",ui->tree->country_count,text):
            swprintf(out,MAX_TESTER_SPEECH,L"%ls",text);
        if(n>0 && n<(int)MAX_TESTER_SPEECH) ok=ca_say(speech,out);
    }
    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(out,sizeof(out));return ok;
}
static BOOL mpc_ui_same_group(const MpCountryGeography *a,const MpCountryGeography *b) {
    return a->known==b->known && a->database==b->database && a->array==b->array &&
        a->location_count==b->location_count && a->continent==b->continent &&
        a->continent_vtable==b->continent_vtable && a->subcontinent==b->subcontinent &&
        a->subcontinent_vtable==b->subcontinent_vtable;
}
static BOOL mpc_ui_open_tree(MpCountryUi *ui,const MapDocument *doc,Speech *speech) {
    if(ui->pending) return FALSE;
    DWORD started=GetTickCount();
    /* A new explicit opening refreshes native names. Arrows use the cache
     * and narrow identity/geography checks, rather than rebuilding it. */
    mpc_ui_clear(ui);
    ui->tree_mode=TRUE;
    ui->build_started=started;
    ui->source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->source));
    ui->caption=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->caption)*MP_COUNTRY_LIMIT);
    ui->rows=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->rows)*MP_COUNTRY_LIMIT);
    if(!ui->source || !ui->caption || !ui->rows || !mp_country_source_load(doc,ui->source) ||
       !mpc_locale_read(&ui->locale)) {
        mpc_ui_clear(ui);ca_say(speech,L"Nie potwierdzono pełnego źródła krajów. Drzewo nie zostało otwarte.");return FALSE;
    }
    /* Full source retains both original complete samples. Geography is RPM
     * only for every country now, then the complete chain is sampled again
     * before exposing the tree. No 1714-country native name preload. */
    for(unsigned i=0;i<(unsigned)ui->source->count;++i) {
        if(!mpc_member_matches((const MpCountrySourceHeader *)ui->source,i,&ui->source->country[i]) ||
           !mp_country_geography_read(&ui->source->country[i],&ui->caption[i].geography)) {
            mpc_ui_clear(ui);ca_say(speech,L"Nie potwierdzono pełnej geografii krajów. Drzewo nie zostało otwarte.");return FALSE;
        }
        BOOL found=FALSE;
        for(unsigned j=0;j<ui->group_count;++j)
            if(mpc_ui_same_group(&ui->caption[i].geography,&ui->caption[ui->representative[j]].geography)) {found=TRUE;break;}
        if(!found) {
            if(ui->group_count>=MPCT_SUBCONTINENT_LIMIT) {
                mpc_ui_clear(ui);ca_say(speech,L"Nie potwierdzono ograniczonego podziału pełnej listy krajów.");return FALSE;
            }
            ui->representative[ui->group_count++]=i;
        }
    }
    ui->loaded=(unsigned)ui->source->count;ui->name_group=MPCT_NONE;
    ui->open=TRUE;ui->building=TRUE;
    activation_log(L"map_tree_build_begin",NULL,NULL,ui->source->count);
    ca_say(speech,L"Przygotowuję pełny podział krajów i nazwy grup. Nazwy krajów pobiorę po rozwinięciu ich podgrupy. Pauza i skróty systemowe pozostają dostępne.");
    return TRUE;
}
static BOOL mpc_ui_open(MpCountryUi *ui,const MapDocument *doc,Speech *speech) {
    if(!ui || mpc_ui_owned(ui)) return FALSE;
    if(ui->tree_mode) {
        BOOL opened=mpc_ui_open_tree(ui,doc,speech);ui->tree_mode=TRUE;return opened;
    }
    BOOL reset_filter=ui->filter && ui->filter->selected;
    mpc_ui_clear(ui);BOOL opened=mpcf_ui_open(ui,doc,speech);
    if(opened)ui->flat_filter_reset=reset_filter;return opened;
}
static BOOL mpc_ui_ready(const MpCountryUi *ui) {
    return ui && ui->open && !ui->failed && ui->source && ui->source->loaded &&
        (ui->tree_mode?(ui->tree && ui->tree->loaded):(ui->flat && ui->flat->loaded));
}
static BOOL mpc_ui_sort_origin(const MpCountryUi *ui,const MapDocument *doc,unsigned *position,uint32_t *reference) {
    if(!ui || !position || !reference || ui->tree_mode || !mpc_ui_ready(ui) ||
       mpc_ui_owned(ui) || ui->naming || ui->selecting || ui->validating)return FALSE;
    *position=ui->flat_position;*reference=UINT32_MAX;
    if(!mpc_ui_flat_count(ui))return mpc_ui_flat_empty_current(ui,doc);
    MpCountryMember member={0};
    if(!mpc_ui_flat_current(ui,doc,ui->flat_position) || !mpcf_member(ui->flat,doc,ui->flat_position,&member))return FALSE;
    *reference=member.fullref;return TRUE;
}
static void mpc_ui_sort_invalidate(MpCountryUi *ui) {
    if(!ui || !ui->flat || ui->tree_mode)return;
    if(ui->flat->name)SecureZeroMemory(ui->flat->name,sizeof(*ui->flat->name)*MP_COUNTRY_LIMIT);
    ui->failed=TRUE;ui->announced=FALSE;ui->flat_intent=FALSE;ui->sort_requested=FALSE;
}
static BOOL mpc_ui_toggle_presentation(MpCountryUi *ui) {
    if(!ui || mpc_ui_owned(ui)) return FALSE;
    BOOL tree_mode=!ui->tree_mode;mpc_ui_clear(ui);ui->tree_mode=tree_mode;return TRUE;
}
static BOOL mpc_ui_finish(MpCountryUi *ui,const MapDocument *doc) {
    if(ui->loaded!=(unsigned)ui->source->count || ui->group_loaded!=ui->group_count ||
       !mpc_locale_current(&ui->locale) || !mp_country_source_header_current(doc,ui->source)) return FALSE;
    for(unsigned i=0;i<ui->loaded;++i) {
        MpCountryTreeRow *row=&ui->rows[i];const MpCountryCaption *caption=&ui->caption[i];
        const MpCountryMember *member=&ui->source->country[i];
        if(!mpc_member_matches((const MpCountrySourceHeader *)ui->source,i,member) ||
           !mp_country_geography_current(member,&caption->geography)) return FALSE;
        row->reference=member->fullref;row->model=member->pointer;row->name=caption->name;
        row->continent_known=row->subcontinent_known=caption->geography.known;
        row->continent=caption->geography.continent;row->subcontinent=caption->geography.subcontinent;
        row->continent_name=caption->continent_name;row->subcontinent_name=caption->subcontinent_name;
        row->name_pending=!caption->name[0];
    }
    BOOL ready=mp_country_source_header_current(doc,ui->source) && mpc_locale_current(&ui->locale) &&
        mp_country_tree_update(&ui->tree,doc->layout.proof.model,ui->rows,ui->loaded);
    if(ready && !ui->build_logged) {
        WCHAR metric[160];
        if(swprintf(metric,160,L"map_tree_build_complete elapsed_ms=%lu batches=%u countries=%u",
            (unsigned long)(GetTickCount()-ui->build_started),ui->read_batches,ui->loaded)>0)
            activation_log(metric,NULL,NULL,1);
        ui->build_logged=TRUE;
    }
    return ready;
}
static void mpc_ui_result(MpCountryUi *ui,const MapDocument *doc,int *result) {
    if(!ui->tree_mode && ui->flat) {mpcf_ui_result(ui,doc,result);return;}
    if(!ui->pending || !*result) return;
    int code=*result;*result=0;ui->pending=FALSE;
    if(ui->selecting) {ui->selecting=FALSE;ui->selection_result=code;return;}
    if(ui->cancelled_naming) {ui->cancelled_naming=FALSE;return;}
    unsigned cursor=ui->naming?ui->name_loaded:ui->group_loaded;
    unsigned total=ui->naming?ui->name_count:ui->group_count;
    const unsigned *indices=ui->naming?ui->name_index:ui->representative;
    BOOL valid=(ui->building || ui->naming) && code==ACT_MAP_READ && mpc_batch.ready &&
        ui->serial==mpc_batch.serial && mpc_batch.mode==(ui->naming?MPC_READ_COUNTRIES:MPC_READ_GROUPS) &&
        mpc_batch.completed && mpc_batch.completed<=mpc_batch.count && cursor<=total &&
        mpc_batch.completed<=total-cursor && mpc_batch.first==indices[cursor] &&
        !memcmp(&ui->locale,&mpc_batch.locale,sizeof(ui->locale));
    for(unsigned i=0;valid && i<mpc_batch.completed;++i)
        valid=mpc_batch.index[i]==indices[cursor+i] &&
            !memcmp(&mpc_batch.caption[i].geography,&ui->caption[indices[cursor+i]].geography,sizeof(MpCountryGeography));
    if(!valid) {
        if(ui->naming) {ui->naming=FALSE;ui->name_error=TRUE;ui->announced=FALSE;return;}
        ui->failed=TRUE;ui->building=FALSE;ui->announced=FALSE;return;
    }
    for(unsigned i=0;i<mpc_batch.completed;++i) {
        unsigned index=indices[cursor+i];const MpCountryCaption *caption=&mpc_batch.caption[i];
        if(ui->naming) memcpy(ui->caption[index].name,caption->name,sizeof(caption->name));
        else for(unsigned j=0;j<ui->loaded;++j) {
            if(!mpc_ui_same_group(&ui->caption[j].geography,&caption->geography)) continue;
            memcpy(ui->caption[j].continent_name,caption->continent_name,sizeof(caption->continent_name));
            memcpy(ui->caption[j].subcontinent_name,caption->subcontinent_name,sizeof(caption->subcontinent_name));
        }
    }
    if(ui->naming) ui->name_loaded+=mpc_batch.completed;else ui->group_loaded+=mpc_batch.completed;
    ++ui->read_batches;
}
static BOOL mpc_ui_position_current(const MpCountryUi *ui,const MapDocument *doc) {
    if(!ui->tree_mode && ui->flat) return !mpc_ui_flat_count(ui)?
        mpc_ui_flat_empty_current(ui,doc):mpc_ui_flat_current(ui,doc,ui->flat_position);
    const MpCountryTreeNode *node=mp_country_tree_selected(ui->tree);
    if(!mpc_locale_current(&ui->locale) || !mp_country_source_header_current(doc,ui->source)) return FALSE;
    if(!node) return ui->tree && ui->tree->loaded && !ui->tree->country_count;
    /* One representative country's full chain proves the group identity.
     * It is not a re-enumeration or a full memory scan on every arrow. */
    unsigned index=node->kind==MPCT_COUNTRY?node->source_index:MPCT_NONE;
    if(index==MPCT_NONE) {
        for(unsigned i=0;i<ui->loaded;++i) {
            const MpCountryGeography *g=&ui->caption[i].geography;
            if(g->known==node->continent_known && g->continent==node->continent &&
               (node->kind==MPCT_CONTINENT || (g->known==node->subcontinent_known && g->subcontinent==node->subcontinent))) {index=i;break;}
        }
    }
    return index<ui->loaded && mp_country_member_current(doc,ui->source,index) &&
        mp_country_geography_current(&ui->source->country[index],&ui->caption[index].geography);
}
/* A rejected worker sample must not permanently poison a complete cache.
 * Retry ONLY reads, with the original strict source/member/geography gates.
 * The fresh document may differ only in Vars generation: dictionary identity,
 * public selected value, session and every attached GUI path stay identical.
 * No cached header/name is replaced and no native request is replayed. */
static BOOL mpc_ui_validation_same(const MapDocument *a,const MapDocument *b) {
    MapDocument same=*a;
    same.vars.generation=b->vars.generation;
    return !memcmp(&same,b,sizeof(same));
}
static void mpc_ui_validate_begin(MpCountryUi *ui,const MapDocument *doc,BOOL finish) {
    gate_input(FALSE);ui->failed=TRUE;ui->announced=FALSE;
    ui->validation_passes=0;ui->validation_finish=finish;
    if(!ui->validation_document)
        ui->validation_document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));
    ui->validating=ui->validation_document!=NULL;
    if(ui->validating) {*ui->validation_document=*doc;ui->validation_deadline=GetTickCount()+2000u;}
    activation_log(L"map_tree_validation_begin",NULL,NULL,finish?1:2);
}
static BOOL mpc_ui_validate_step(MpCountryUi *ui,const MapDocument *doc,Speech *speech) {
    if(!ui->validating) return FALSE;
    /* Tab/Escape remain available during this bounded read-only wait. */
    gate_input_mode(own_window_foreground(),INPUT_MODE_MAP);
    int action=take_input();
    if(mpc_ui_exit_request(ui,action,speech))return TRUE;
    if((LONG)(GetTickCount()-ui->validation_deadline)>=0 ||
       !mpc_ui_validation_same(ui->validation_document,doc)) {
        ui->validating=FALSE;ui->validation_passes=0;ui->selection_result=0;
        activation_log(L"map_tree_validation_failed",NULL,NULL,
            (LONG)(GetTickCount()-ui->validation_deadline)>=0?1:2);
        ui->announced=FALSE;gate_input(FALSE);return TRUE;
    }
    BOOL valid=ui->validation_finish?mpc_ui_finish(ui,doc):mpc_ui_position_current(ui,doc);
    if(valid && ui->validation_finish) ui->validation_finish=FALSE;
    if(valid && ui->selection_result==ACT_MAP_SELECTED && ui->serial==mpc_select_job.serial &&
       mpc_select_job.dispatched && mpc_select_job.confirmed)
        valid=mpc_select_result_current(doc,ui->serial);
    if(valid) {
        /* Two complete consecutive samples, also agreeing on generation. */
        if(memcmp(ui->validation_document,doc,sizeof(*doc))) ui->validation_passes=0;
        *ui->validation_document=*doc;
        if(++ui->validation_passes>=2u) {
            ui->validating=FALSE;ui->failed=FALSE;ui->announced=FALSE;
            activation_log(L"map_tree_validation_recovered",NULL,NULL,1);
            gate_input(FALSE);
            /* The next step separately verifies/announces the owned Select
             * result; read-only recovery is never its success evidence. */
            if(!ui->selection_result) ui->announced=mpc_ui_speak(ui,doc,speech,TRUE);
        }
    } else ui->validation_passes=0;
    return TRUE;
}
static BOOL mpc_ui_names_begin(MpCountryUi *ui,const MapDocument *doc) {
    const MpCountryTreeNode *node=mp_country_tree_selected(ui->tree);
    if(!node || node->kind!=MPCT_SUBCONTINENT || !node->name_pending || node->expanded ||
       !mpc_ui_position_current(ui,doc)) return FALSE;
    ui->name_count=ui->name_loaded=0;ui->name_group=ui->tree->view[ui->tree->selection];
    for(uint32_t k=node->first_child;k!=MPCT_NONE;k=ui->tree->node[k].next_sibling) {
        unsigned index=ui->tree->node[k].source_index;
        if(ui->name_count>=MP_COUNTRY_LIMIT || index>=ui->loaded ||
           !mp_country_member_current(doc,ui->source,index) ||
           !mp_country_geography_current(&ui->source->country[index],&ui->caption[index].geography)) return FALSE;
        ui->name_index[ui->name_count++]=index;
    }
    if(ui->name_count!=node->country_count || !mpc_locale_current(&ui->locale) ||
       !mp_country_source_header_current(doc,ui->source)) return FALSE;
    for(unsigned i=0;i<ui->name_count;++i) {
        unsigned index=ui->name_index[i];ui->caption[index].name[0]=0;ui->rows[index].name_pending=TRUE;
    }
    ui->naming=TRUE;ui->name_error=FALSE;return TRUE;
}
static BOOL mpc_ui_names_finish(MpCountryUi *ui,const MapDocument *doc) {
    if(!ui->naming || ui->name_loaded!=ui->name_count || !mpc_ui_position_current(ui,doc) ||
       ui->name_group!=ui->tree->view[ui->tree->selection]) return FALSE;
    WCHAR checked[MPCT_NAME_CAP];
    for(unsigned i=0;i<ui->name_count;++i) {
        unsigned index=ui->name_index[i];
        if(!mp_country_member_current(doc,ui->source,index) ||
           !mp_country_geography_current(&ui->source->country[index],&ui->caption[index].geography) ||
           !mpct_text(checked,ui->caption[index].name)) return FALSE;
    }
    if(!mp_country_source_header_current(doc,ui->source) || !mpc_locale_current(&ui->locale)) return FALSE;
    for(unsigned i=0;i<ui->name_count;++i) ui->rows[ui->name_index[i]].name_pending=FALSE;
    if(!mp_country_tree_names_commit(ui->tree,ui->name_group,ui->rows,ui->loaded)) {
        for(unsigned i=0;i<ui->name_count;++i) ui->rows[ui->name_index[i]].name_pending=TRUE;
        return FALSE;
    }
    return mp_country_tree_move(ui->tree,MPCT_RIGHT);
}
static BOOL mpc_ui_read_next(MpCountryUi *ui,HMODULE self,const MapDocument *doc) {
    unsigned cursor=ui->naming?ui->name_loaded:ui->group_loaded;
    unsigned total=ui->naming?ui->name_count:ui->group_count;
    const unsigned *indices=ui->naming?ui->name_index:ui->representative;
    MpCountryGeography expected[MPC_BATCH_LIMIT];unsigned count=total-cursor;
    if(cursor>=total) return FALSE;
    if(count>MPC_BATCH_LIMIT) count=MPC_BATCH_LIMIT;
    for(unsigned i=0;i<count;++i) expected[i]=ui->caption[indices[cursor+i]].geography;
    return request_mpc_read_indices(self,doc,ui->source,ui->naming?MPC_READ_COUNTRIES:MPC_READ_GROUPS,
        &indices[cursor],expected,count,&ui->locale,&ui->serial);
}
static BOOL mpc_ui_naming_exit(MpCountryUi *ui,Speech *speech) {
    gate_input_mode(own_window_foreground(),INPUT_MODE_MAP_TREE);
    return mpc_ui_exit_request(ui,take_input(),speech);
}
static BOOL mpc_ui_step(MpCountryUi *ui,HMODULE self,const MapDocument *doc,Speech *speech) {
    if(!ui->tree_mode && ui->flat) return mpcf_ui_step(ui,self,doc,speech);
    if(!ui->open) return FALSE;
    if(ui->exit_action) {gate_input(FALSE);return TRUE;}
    if(!own_window_foreground() || InterlockedCompareExchange(&navigation_paused,0,0)) {
        gate_input(FALSE);mpc_ui_suspend(ui);return TRUE;
    }
    if(ui->naming) {if(mpc_ui_naming_exit(ui,speech))return TRUE;}
    else if((mpc_ui_owned(ui) || ui->selecting || (!ui->validating &&
            (ui->building || ui->selection_result || ui->name_error))) && mpc_ui_exit_input(ui,speech))return TRUE;
    if(mpc_ui_owned(ui) || ui->selecting) {
        if(ui->naming) gate_input_mode(own_window_foreground(),INPUT_MODE_MAP_TREE);
        else gate_input_mode(own_window_foreground(),INPUT_MODE_MAP);
        return TRUE;
    }
    if(mpc_ui_validate_step(ui,doc,speech)) return TRUE;
    if(ui->building) {
        gate_input(FALSE);
        if(ui->group_loaded==ui->group_count) {
            ui->building=FALSE;
            if(mpc_ui_finish(ui,doc)) ui->announced=mpc_ui_speak(ui,doc,speech,TRUE);
            else mpc_ui_validate_begin(ui,doc,TRUE);
        } else if(mpc_ui_read_next(ui,self,doc)) ui->pending=TRUE;
        else {ui->building=FALSE;ui->failed=TRUE;ui->announced=FALSE;}
        return TRUE;
    }
    if(ui->naming) {
        gate_input(FALSE);
        if(ui->name_loaded==ui->name_count) {
            BOOL ready=mpc_ui_names_finish(ui,doc);ui->naming=FALSE;
            if(ready && !mpc_ui_position_current(ui,doc)) mpc_ui_validate_begin(ui,doc,FALSE);
            else if(ready) ui->announced=mpc_ui_speak(ui,doc,speech,FALSE);
            else {ui->name_error=TRUE;ui->announced=FALSE;}
        } else if(mpc_ui_read_next(ui,self,doc)) {
            ui->pending=TRUE;gate_input_mode(own_window_foreground(),INPUT_MODE_MAP_TREE);
        } else {ui->naming=FALSE;ui->name_error=TRUE;ui->announced=FALSE;}
        return TRUE;
    }
    if(ui->name_error) {
        ui->name_error=FALSE;gate_input(FALSE);
        ca_say(speech,L"Nie potwierdzono pełnych nazw tej podgrupy. Pozostaje zwinięta; Prawa może ponownie zażądać odczytu, Tab zmienia obszar. Kraju nie wybrano.");
        return TRUE;
    }
    if(ui->selection_result) {
        int code=ui->selection_result;gate_input(FALSE);
        const MpCountryTreeNode *node=mp_country_tree_selected(ui->tree);
        if(!node || node->kind!=MPCT_COUNTRY || !mpc_ui_position_current(ui,doc)) {
            mpc_ui_validate_begin(ui,doc,FALSE);
            return TRUE;
        }
        ui->selection_result=0;
        BOOL same=ui->serial==mpc_select_job.serial;
        if(code==ACT_MAP_SELECTED && same && mpc_select_job.dispatched && mpc_select_job.confirmed &&
           mpc_select_result_current(doc,ui->serial)) {
            WCHAR message[MAX_TESTER_SPEECH]={0};
            int n=swprintf(message,MAX_TESTER_SPEECH,
                L"Wybrano kraj: %ls. Kampanii nie rozpoczęto. Tab przechodzi do zakładek informacji. Pozycja drzewa pozostaje zachowana.",node->name);
            ui->announced=n>0 && n<(int)MAX_TESTER_SPEECH && ca_say(speech,message);
            SecureZeroMemory(message,sizeof(message));
        } else if(code==ACT_MAP_SELECTION_UNCONFIRMED && same && mpc_select_job.dispatched) {
            ui->announced=ca_say(speech,L"Wywołano wybór kraju, ale nie potwierdzono jego wyniku. Nie ponawiam akcji automatycznie. Drzewo pozostaje w tej samej pozycji.");
        } else {
            ui->announced=ca_say(speech,
                code==ACT_DISABLED && same?L"Kraj nie jest dostępny do wyboru w bieżącym lobby. Drzewo pozostaje w tej samej pozycji.":
                code==ACT_EXPIRED && same?L"Żądanie wyboru wygasło lub zmienił się fokus. Wyniku wyboru nie potwierdzono; akcji nie ponawiam automatycznie.":
                code==ACT_FAULT && same?L"Błąd podczas wyboru kraju. Wyniku nie potwierdzono; akcji nie ponawiam automatycznie.":
                L"Nie potwierdzono wyniku wyboru kraju. Akcji nie ponawiam automatycznie; drzewo pozostaje w tej samej pozycji.");
        }
        return TRUE;
    }
    /* Leaving the physical List must not be dropped by a transient failure
     * of its local tree position. Native close has its own fresh proof. */
    gate_input_mode(TRUE,ui->failed?INPUT_MODE_MAP:INPUT_MODE_MAP_TREE);
    int action=take_input();
    if(mpc_ui_exit_request(ui,action,speech))return TRUE;
    if(!ui->failed && !mpc_ui_position_current(ui,doc)) {
        mpc_ui_validate_begin(ui,doc,FALSE);return TRUE;
    }
    if(ui->failed) {
        if(!ui->announced) ui->announced=ca_say(speech,L"Nie potwierdzono bieżącego drzewa krajów. Tab lub Shift Tab zmienia obszar. Escape wraca do kontrolek mapy; kolejnych wyborów nie wykonuję automatycznie.");
        /* Even an unreadable accessibility cache must first close the
         * physical List before its outer area can change. */
        gate_input_mode(ui->announced && own_window_foreground(),INPUT_MODE_MAP);
        return TRUE;
    }
    if(!ui->announced) {gate_input(FALSE);ui->announced=mpc_ui_speak(ui,doc,speech,TRUE);return TRUE;}
    gate_input_mode(own_window_foreground(),INPUT_MODE_MAP_TREE);
    if(!action) return TRUE;
    if(action==NAV_ACTIVATE) {
        const MpCountryTreeNode *node=mp_country_tree_selected(ui->tree);
        if(!node || node->kind!=MPCT_COUNTRY) {
            ca_say(speech,L"Grupa odczytowa. Prawa rozwija grupę; Enter wybiera dopiero kraj.");return TRUE;
        }
        if(!mpc_ui_position_current(ui,doc)) {
            mpc_ui_validate_begin(ui,doc,FALSE);return TRUE;
        }
        gate_input(FALSE);
        if(request_mpc_select(self,doc,ui->source,node->source_index,&ui->serial)) {
            ui->pending=TRUE;ui->selecting=TRUE;
        } else ca_say(speech,L"Nie potwierdzono żądania wyboru tego kraju. Akcji nie ponawiam automatycznie.");
        return TRUE;
    }
    unsigned move=action==NAV_PREVIOUS?MPCT_UP:action==NAV_NEXT?MPCT_DOWN:
        action==NAV_FIRST?MPCT_HOME:action==NAV_LAST?MPCT_END:action==NAV_LEFT?MPCT_LEFT:action==NAV_RIGHT?MPCT_RIGHT:0;
    const MpCountryTreeNode *selected=mp_country_tree_selected(ui->tree);
    if(move==MPCT_RIGHT && selected && selected->kind==MPCT_SUBCONTINENT && selected->name_pending) {
        gate_input(FALSE);
        if(mpc_ui_names_begin(ui,doc))
            ca_say(speech,L"Przygotowuję nazwy krajów tej podgrupy. Tab zmienia obszar, Escape wraca do kontrolek mapy.");
        else {ui->name_error=TRUE;ui->announced=FALSE;}
        return TRUE;
    }
    if(move && (!mp_country_tree_move(ui->tree,move) || !mpc_ui_position_current(ui,doc) || !mpc_ui_speak(ui,doc,speech,FALSE))) {
        mpc_ui_validate_begin(ui,doc,FALSE);
    }
    return TRUE;
}
#endif
