#ifndef EU5ACCESS_TOOLTIP_MAP_SOURCE
#define EU5ACCESS_TOOLTIP_MAP_SOURCE
/* Include after tooltip_engine.inc and map_controller.inc. This is a source
 * adapter only: no native calls, activation, formatter/body guesses, GUI scan
 * or tooltip-type resolver. Existing guarded readers establish live lobby,
 * selected Country, page, item membership/expansion, paths, focus and modal
 * conditions. The engine still owes source->prefab binding, full conditional
 * public-body proof and body freshness; these pins do not prove that body.
 * Worker calls are serialized with MapUi navigation. HWND validation uses an
 * owned frozen proof, never pointers into the worker's MapUi/cache heap. */
#include "tooltip_document.h"
#include "tooltip_trace.h"
#include "tooltip_map_layer.inc"
#define TTM_PIN_TAG UINT64_C(0x54544D0000000000)
enum {TTM_TAB=1,TTM_VALUE,TTM_CONTENT_NAME,TTM_CATEGORY,TTM_START,TTM_LIST,TTM_BACK,TTM_DIPLOMACY_OWNER};
typedef struct TtmFrozenProof {
    MapUi *view; /* Constructed readonly view; every non-NULL cache is owned. */
    TteSource source;
    WCHAR label[TT_TITLE_CAPACITY];
    BOOL loaded;
} TtmFrozenProof;

/* The engine may enrich actual_text/manager/evaluated_prefab and conditional
 * evaluation fields for a child/body. Those fields belong to its fresh body
 * proof, not this adapter's root identity. Compare only our owned prefix. */
static BOOL ttm_source_matches(const TteSource *left,const TteSource *right) {
    return left && right && left->source==right->source && left->context==right->context &&
        left->boundary==right->boundary && left->generation==right->generation &&
        !memcmp(left->pin,right->pin,sizeof(left->pin));
}

static uint64_t ttm_stamp(uint64_t value,const void *data,SIZE_T size) {
    const unsigned char *bytes=(const unsigned char *)data;
    for(SIZE_T i=0;i<size;++i){value^=bytes[i];value*=UINT64_C(1099511628211);}
    return value;
}
static TteResult ttm_label(const WCHAR *value,WCHAR *out,unsigned capacity) {
    unsigned size=0;
    if(!value || !out || capacity<2u)return TTE_UNCONFIRMED;
    while(size<TT_TEXT_CAPACITY && value[size])++size;
    if(!size)return TTE_UNCONFIRMED;
    if(size==TT_TEXT_CAPACITY || size>=capacity)return TTE_LIMIT;
    wmemcpy(out,value,size+1u);return TTE_OK;
}
static BOOL ttm_idle(const MapUi *ui) {
    return ui && ui->document && ui->document->loaded && ui->workspace.initialized &&
        !mgr_ui_owned(&ui->rules) && !ui->rules.returned &&
        ui->workspace.area<MPW_AREA_COUNT && !ui->pending && !ui->awaiting && !ui->awaiting_menu &&
        !ui->awaiting_modal && !ui->workspace.pending && !ui->workspace.awaiting &&
        !ui->workspace.pending_start && !ui->workspace.start_waiting && !ui->workspace.overview_preparing &&
        !ui->workspace.content.pending && !ui->workspace.content.awaiting &&
        !ui->countries.pending && !ui->countries.building && !ui->countries.naming &&
        !ui->countries.selecting && !ui->countries.validating && !ui->countries.selection_result;
}
/* A complete double-stable public raw TEXT is stamped, including tooltip
 * metadata stripped from ordinary panel speech. No payload is logged. */
static BOOL ttm_text_stamp(uintptr_t text,uint64_t *stamp) {
    WCHAR raw[MPP_TEXT_CAPACITY]={0};BOOL empty=FALSE;
    BOOL ok=text && mpp_text_read(text,raw,&empty) && !empty;
    if(ok)*stamp=ttm_stamp(*stamp,raw,(wcslen(raw)+1u)*sizeof(WCHAR));
    SecureZeroMemory(raw,sizeof(raw));return ok;
}
static TteResult ttm_source_sample(const MapUi *ui,uint64_t generation,TteSource *out,
                                   WCHAR *label,unsigned capacity) {
    /* Provisional pure reads only; ttm_source_snapshot owns finalization. */
    if(!rds_current)return TTE_UNCONFIRMED;
    TteSource source={0};uint64_t stamp=UINT64_C(14695981039346656037);
    unsigned kind=0,position=0;uintptr_t caption=0,other=0;TteResult result=TTE_UNCONFIRMED;
    if(out)ZeroMemory(out,sizeof(*out));if(label && capacity)label[0]=0;
#define TTM_SOURCE_CHECK(expr,detail) do {if(!(expr)){ttd_fail(TTD_SOURCE_DETAIL,detail,TTE_STALE,0,0,0);return TTE_STALE;}}while(0)
    TTM_SOURCE_CHECK(out && label && capacity>=2u && generation,1u);
    TTM_SOURCE_CHECK(ttm_idle(ui),2u);
    TTM_SOURCE_CHECK(own_window_foreground(),3u);
    TTM_SOURCE_CHECK(mp_document_current(ui->document),4u);
    TTM_SOURCE_CHECK(mp_surface_ready(ui->document,MP_BACK),5u);
#undef TTM_SOURCE_CHECK
    const MapDocument *doc=ui->document;const MpWorkspace *w=&ui->workspace;
    const MpCountryPanelDocument *panel=w->document;const MpCountrySource *countries=ui->countries.source;
    source.context=doc->layout.proof.context;source.boundary=doc->layout.proof.owner;source.generation=generation;
    source.pin[1]=doc->layout.proof.model;source.pin[2]=doc->vars.model;
    if(w->area==MPW_TREE) {
        /* Continent/subcontinent/Country are our own complete model rows.
         * There is no actual source widget/header in MpCountryTreeNode. */
        return TTE_UNCONFIRMED;
    }
    if(w->area==MPW_BUTTONS) {
        position=w->button_position;
        if(position==MPW_BUTTON_BACK)position=3u; /* Stable logical tooltip position. */
        else if(position!=MPW_BUTTON_START && position!=MPW_BUTTON_LIST)return TTE_UNCONFIRMED;
        if(position==0u) {
            MpStartBinding before={0},after={0};
            if(!mps_single_player(doc) || !mps_button_binding_sample(doc,&before) ||
               !mps_start_caption(doc,label,capacity) || !mps_button_binding_sample(doc,&after) ||
               !mps_binding_matches(&before,&after))return TTE_UNCONFIRMED;
            kind=TTM_START;source.source=before.button;caption=before.caption;
            stamp=ttm_stamp(stamp,&before,sizeof(before));
        } else if(position==1u) {
            WCHAR text[MPP_TEXT_CAPACITY]={0};BOOL empty=FALSE;
            if(!mp_surface_ready(doc,MP_LIST) || !mpp_text_read(doc->layout.tab_caption,text,&empty) || empty ||
               !mpp_plain_public_text(text,MPP_TEXT_CAPACITY))return TTE_UNCONFIRMED;
            result=ttm_label(text,label,capacity);SecureZeroMemory(text,sizeof(text));
            if(result!=TTE_OK)return result;
            kind=TTM_LIST;source.source=doc->layout.tab;caption=doc->layout.tab_caption;
        } else {
            /* This exact event has no TEXT child in the measured path. The
             * label is the established accessibility caption, not a getter. */
            result=ttm_label(L"Wstecz do menu głównego",label,capacity);if(result!=TTE_OK)return result;
            kind=TTM_BACK;source.source=doc->layout.back;
            stamp=ttm_stamp(stamp,&doc->layout.path[MPP_BACK],sizeof(MpPathNode));
        }
    } else {
        if(!countries || !countries->loaded || !panel || !panel->loaded ||
           panel->layout.selected_tab>=MPP_TAB_COUNT)return TTE_UNCONFIRMED;
        MpCountryPanelLayout current={0};
        if(!mpp_panel_layout(doc,countries,&current) || memcmp(&current,&panel->layout,sizeof(current)))return TTE_STALE;
        source.boundary=current.rootpath[5].widget;
        source.pin[3]=current.country;source.pin[4]=current.provider;
        source.pin[5]=(uint64_t)current.fullref|((uint64_t)current.selected_tab<<32u);
        if(w->area==MPW_TABS) {
            MpCountryTabBinding before={0},after={0};position=w->tab_position;
            if(position>=MPP_TAB_COUNT || !mpp_panel_tab_sample(doc,countries,panel,position,label,capacity) ||
               !mpt_button_binding_sample(doc,current.tab[position].widget,position,&before) ||
               !mpt_button_binding_sample(doc,current.tab[position].widget,position,&after) ||
               !mpt_binding_matches(&before,&after))return TTE_UNCONFIRMED;
            kind=TTM_TAB;source.source=current.tab[position].widget;caption=current.tab[position].caption;
            stamp=ttm_stamp(stamp,&before,sizeof(before));
        } else if(w->area==MPW_CONTENT) {
            position=w->content_position;
            if(position>=panel->count || panel->count>MPP_TEXT_LIMIT || panel->node_count>MPP_NODE_LIMIT)return TTE_UNCONFIRMED;
            const MpCountryPanelItem *item=&panel->item[position];
            if(!item->readable || item->page_notice || item->node>=panel->node_count)return TTE_UNCONFIRMED;
            WCHAR spoken[MPP_TEXT_CAPACITY]={0};
            if(item->diplomacy_owner) {
                MpdItemProof owner={0};
                if(doc->vars.model!=item->diplomacy.lobby || !mpd_item_sample(panel,position,&owner) ||
                   memcmp(&owner,&item->diplomacy,sizeof(owner)) || !mpd_label(&owner,label,capacity) ||
                   wcscmp(label,item->label))return TTE_UNCONFIRMED;
                kind=TTM_DIPLOMACY_OWNER;source.source=owner.path[0].widget;
                result=TTE_OK;stamp=ttm_stamp(stamp,&owner,sizeof(owner));
            } else if(item->overview_category) {
                if(!mpwo_item_sample((MpWorkspace *)w,doc,countries,position,spoken,MPP_TEXT_CAPACITY))return TTE_UNCONFIRMED;
                unsigned category=item->category_index;
                if(!w->overview || category>=w->overview->count || category>=MCO_CATEGORY_LIMIT)return TTE_UNCONFIRMED;
                result=ttm_label(w->overview_name[category],label,capacity);
                stamp=ttm_stamp(stamp,&w->overview->entry[category],sizeof(McoCategoryProof));
            } else if(current.selected_tab==MPP_CONTENT) {
                unsigned header=mpwc_item_header(panel,position);BOOL expanded=FALSE;
                if(header!=UINT32_MAX) {
                    MpContentCategoryBinding binding={0};MpContentCategoryChildBinding child={0};
                    if(!mcc_button_binding_sample(doc,countries,panel,header,&binding) ||
                       !mcc_surface_ready(doc,countries,&binding) ||
                       !mcc_read_item_current(doc,countries,panel,header,position,spoken,MPP_TEXT_CAPACITY,&expanded))return TTE_UNCONFIRMED;
                    stamp=ttm_stamp(stamp,&binding,sizeof(binding));stamp=ttm_stamp(stamp,&expanded,sizeof(expanded));
                    if(header==position) {
                        kind=TTM_CATEGORY;source.source=binding.event.button;caption=binding.label.widget;other=binding.count.widget;
                        result=ttm_label(binding.caption,label,capacity);
                    } else {
                        if(!expanded || !mcc_child_binding_sample(doc,countries,panel,position,&binding,&child))return TTE_STALE;
                        /* Name rather than Type is proved by the supplied
                         * Item801 record and exact two-TEXT resource path. */
                        kind=TTM_CONTENT_NAME;source.source=child.name.widget;caption=child.name.widget;other=child.type.widget;
                        result=ttm_label(item->label,label,capacity);stamp=ttm_stamp(stamp,&child,sizeof(child));
                    }
                } else {
                    if(!mpp_panel_item_sample(doc,countries,panel,position,spoken,MPP_TEXT_CAPACITY))return TTE_UNCONFIRMED;
                    result=ttm_label(item->label[0]?item->label:spoken,label,capacity);
                }
            } else {
                if(!mpp_panel_item_sample(doc,countries,panel,position,spoken,MPP_TEXT_CAPACITY))return TTE_UNCONFIRMED;
                result=ttm_label(item->label[0]?item->label:spoken,label,capacity);
            }
            if(!kind) {
                kind=TTM_VALUE;source.source=panel->node[item->node].identity.widget;caption=source.source;
                if(item->label_node_plus1) {
                    unsigned name=item->label_node_plus1-1u;if(name>=panel->node_count)return TTE_STALE;
                    other=panel->node[name].identity.widget;
                }
                /* A long document fragment is labelled by the actual game
                 * tab caption, never by truncating or guessing a heading. */
                if(result==TTE_LIMIT && !item->label[0])
                    result=mpp_panel_tab_sample(doc,countries,panel,current.selected_tab,label,capacity)?TTE_OK:TTE_LIMIT;
            }
            SecureZeroMemory(spoken,sizeof(spoken));if(result!=TTE_OK)return result;
            stamp=ttm_stamp(stamp,item,sizeof(*item));
        } else return TTE_UNCONFIRMED;
    }
    if(!kind || !source.source || !label[0] || (caption && !ttm_text_stamp(caption,&stamp)) ||
       (other && !ttm_text_stamp(other,&stamp)) || !mp_document_current(doc) ||
       !mp_surface_ready(doc,MP_BACK))return TTE_STALE;
    source.pin[0]=TTM_PIN_TAG|kind;source.pin[6]=((uint64_t)w->area<<32u)|position;source.pin[7]=stamp;
    *out=source;return TTE_OK;
}
/* NULL owns its complete proof. A non-NULL token is an explicit pure-read
 * loan from the current boundary owner: the result is PROVISIONAL until that
 * owner finishes both live passes and discards/zeros every failed output.
 * Pointer identity is the only accepted loan; ordinary callers never inherit
 * an arbitrary outer scope implicitly. This API does not span native calls. */
static inline TteResult ttm_source_snapshot_at_scope(const MapUi *ui,uint64_t generation,TteSource *out,
                                                    WCHAR *label,unsigned capacity,RdsScope *borrowed) {
    TteSource first={0},second={0};WCHAR a[TT_TITLE_CAPACITY]={0},b[TT_TITLE_CAPACITY]={0};
    if(out)ZeroMemory(out,sizeof(*out));if(label && capacity)label[0]=0;
    if(!out || !label || capacity<2u)return TTE_UNCONFIRMED;
    /* The transitive source readers revisit the same lobby paths thousands
     * of times. One scoped dependency sample retains every guard; two final
     * live passes detect mutations before any source may be used/published. */
    RdsScope *scope=borrowed;
    if(borrowed) {if(borrowed!=rds_current)return TTE_UNCONFIRMED;}
    else {scope=rds_begin();if(!scope)return TTE_UNCONFIRMED;}
    TteResult result=TTE_UNCONFIRMED;BOOL matches=FALSE,checked=FALSE;
    MapDocument current={0};MapUi current_view={0};
    __try {
        /* Use a freshly proved document for all transitive readers. The
         * frozen source is never rewritten, and unrelated graph differences
         * still refuse. This scope cannot cross any native call or frame. */
        if(ui && ui->document && mp_snapshot(&current) &&
           ttm_map_document_compatible(ui->document,&current)) {
            current_view=*ui;current_view.document=&current;
            result=ttm_source_sample(&current_view,generation,&first,a,TT_TITLE_CAPACITY);
            if(result==TTE_OK)result=ttm_source_sample(&current_view,generation,&second,b,TT_TITLE_CAPACITY);
        } else result=TTE_STALE;
        matches=result==TTE_OK && ttm_source_matches(&first,&second) && !wcscmp(a,b);
    } __finally {checked=borrowed?matches && rds_current==borrowed:rds_finish(scope,matches);}
    SecureZeroMemory(&current,sizeof(current));SecureZeroMemory(&current_view,sizeof(current_view));
    if(!checked)return result==TTE_OK?TTE_STALE:result;
    result=ttm_label(a,label,capacity);if(result==TTE_OK)*out=first;return result;
}
static inline TteResult ttm_source_snapshot(const MapUi *ui,uint64_t generation,TteSource *out,
                                           WCHAR *label,unsigned capacity) {
    return ttm_source_snapshot_at_scope(ui,generation,out,label,capacity,NULL);
}
static inline BOOL ttm_source_current(const MapUi *ui,const TteSource *expected) {
    TteSource now={0};WCHAR label[TT_TITLE_CAPACITY]={0};
    return expected && ttm_source_snapshot(ui,expected->generation,&now,label,TT_TITLE_CAPACITY)==TTE_OK &&
        ttm_source_matches(&now,expected);
}
static inline void ttm_snapshot_destroy(TtmFrozenProof *proof) {
    if(!proof)return;
    if(proof->view) {
        MapUi *view=proof->view;
        if(view->document){SecureZeroMemory(view->document,sizeof(*view->document));HeapFree(GetProcessHeap(),0,view->document);}
        if(view->countries.source){SecureZeroMemory(view->countries.source,sizeof(*view->countries.source));HeapFree(GetProcessHeap(),0,view->countries.source);}
        if(view->workspace.document){SecureZeroMemory(view->workspace.document,sizeof(*view->workspace.document));HeapFree(GetProcessHeap(),0,view->workspace.document);}
        if(view->workspace.overview){SecureZeroMemory(view->workspace.overview,sizeof(*view->workspace.overview));HeapFree(GetProcessHeap(),0,view->workspace.overview);}
        SecureZeroMemory(view,sizeof(*view));HeapFree(GetProcessHeap(),0,view);
    }
    ZeroMemory(proof,sizeof(*proof));
}
/* The output must start zeroed or have been destroyed. Keep this proof alive
 * until the resident HWND mailbox has delivered/consumed its result. */
static inline TteResult ttm_snapshot_copy(const MapUi *ui,const TteSource *expected,TtmFrozenProof *out) {
    TteSource before={0},after={0};WCHAR label[TT_TITLE_CAPACITY]={0},repeat[TT_TITLE_CAPACITY]={0};
    if(!ui || !expected || !out || out->view || out->loaded)return TTE_UNCONFIRMED;
    TteResult result=ttm_source_snapshot(ui,expected->generation,&before,label,TT_TITLE_CAPACITY);
    if(result!=TTE_OK || !ttm_source_matches(&before,expected))return TTE_STALE;
    MapUi *view=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*view));if(!view)return TTE_LIMIT;
    out->view=view;
    view->document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*view->document));
    if(!view->document)goto limit;*view->document=*ui->document;
    view->selection=ui->selection;view->workspace.initialized=TRUE;view->workspace.announced=TRUE;view->workspace.readable=TRUE;
    view->workspace.area=ui->workspace.area;view->workspace.tab_position=ui->workspace.tab_position;
    view->workspace.content_position=ui->workspace.content_position;view->workspace.button_position=ui->workspace.button_position;
    if(ui->workspace.area==MPW_TABS || ui->workspace.area==MPW_CONTENT) {
        if(!ui->countries.source || !ui->workspace.document)goto stale;
        view->countries.source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*view->countries.source));
        view->workspace.document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*view->workspace.document));
        if(!view->countries.source || !view->workspace.document)goto limit;
        *view->countries.source=*ui->countries.source;*view->workspace.document=*ui->workspace.document;
        unsigned position=ui->workspace.content_position;
        if(ui->workspace.area==MPW_CONTENT && position<ui->workspace.document->count && ui->workspace.document->item[position].overview_category) {
            if(!ui->workspace.overview)goto stale;
            view->workspace.overview=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*view->workspace.overview));
            if(!view->workspace.overview)goto limit;
            *view->workspace.overview=*ui->workspace.overview;view->workspace.overview_locale=ui->workspace.overview_locale;
            memcpy(view->workspace.overview_name,ui->workspace.overview_name,sizeof(view->workspace.overview_name));
            view->workspace.overview_ready=ui->workspace.overview_ready;
        }
    }
    result=ttm_source_snapshot(ui,expected->generation,&after,repeat,TT_TITLE_CAPACITY);
    if(result!=TTE_OK || !ttm_source_matches(&before,&after) || wcscmp(label,repeat) || !ttm_source_current(view,expected))goto stale;
    out->source=*expected;wcscpy(out->label,label);out->loaded=TRUE;return TTE_OK;
limit:ttm_snapshot_destroy(out);return TTE_LIMIT;
stale:ttm_snapshot_destroy(out);return TTE_STALE;
}
/* current_generation comes from the adapter's atomic navigation/focus/pause
 * generation, not from the frozen copy. This catches worker position changes
 * before any HWND source/model read and excludes stale completions. */
static inline BOOL ttm_frozen_current_at_scope(const TtmFrozenProof *proof,const TteSource *expected,
                                              uint64_t current_generation,RdsScope *borrowed) {
    TteSource now={0};WCHAR label[TT_TITLE_CAPACITY]={0};
    BOOL admitted=proof && proof->loaded && proof->view && expected && current_generation &&
        current_generation==expected->generation && proof->source.generation==current_generation &&
        ttm_source_matches(&proof->source,expected);
    if(!admitted){ttd_early(1u);return FALSE;}
    uint64_t started=ttd_proof_begin();
    BOOL okay=ttm_source_snapshot_at_scope(proof->view,expected->generation,&now,label,TT_TITLE_CAPACITY,borrowed)==TTE_OK &&
        ttm_source_matches(&now,expected);
    ttd_proof_end(started,okay);return okay;
}
static inline BOOL ttm_frozen_current(const TtmFrozenProof *proof,const TteSource *expected,
                                     uint64_t current_generation) {
    return ttm_frozen_current_at_scope(proof,expected,current_generation,NULL);
}
#endif
