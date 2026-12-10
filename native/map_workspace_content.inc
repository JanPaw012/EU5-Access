#ifndef EU5ACCESS_MAP_WORKSPACE_CONTENT
#define EU5ACCESS_MAP_WORKSPACE_CONTENT
/* Presentation/transport only. The reader supplies a bounded visible panel;
 * binder/actor prove the physical category and its complete HWND event.
 * Public Item name/type are read-only; this file never follows tooltip or
 * link callbacks and never invokes a native getter from the worker. */
enum {MPWC_PASS,MPWC_HANDLED,MPWC_POSTED,MPWC_WAITING,MPWC_REFRESH};
enum {MPWC_ITEM_OTHER,MPWC_ITEM_HEADER,MPWC_ITEM_CHILD,MPWC_ITEM_BAD};
typedef struct MpWorkspaceContent {
    MpContentCategoryBinding *expected; /* worker-owned, actor copies values */
    ULONG_PTR serial;
    DWORD deadline;
    uintptr_t country,provider,focus_widget,focus_label_widget,category_owner;
    uint32_t fullref;
    unsigned focus_offset;
    BOOL bookmark,pending,awaiting,cancelled,desired,refresh_ready,readable,announced;
    int area_request; /* consumed exactly once by the four-area owner */
} MpWorkspaceContent;
/* A delivered action response already owns this presentation turn. The
 * workspace keeps navigation enabled instead of immediately replacing the
 * response with an automatic area/header announcement. Explicit movement
 * or an area change still reads its freshly validated position normally. */
static BOOL mpwc_notice(MpWorkspaceContent *c,Speech *speech,const WCHAR *text) {
    if(!c)return FALSE;
    c->announced=ca_say(speech,text);return c->announced;
}
static void mpwc_invalidate(MpWorkspaceContent *c) {
    if(!c) return;
    c->awaiting=FALSE;c->refresh_ready=FALSE;c->cancelled=c->pending;
    c->readable=FALSE;c->announced=FALSE;c->area_request=0;
    /* Pending serial/storage remain owned until the common result arrives. */
}
static void mpwc_clear(MpWorkspaceContent *c) {
    if(!c) return;
    if(c->expected) {SecureZeroMemory(c->expected,sizeof(*c->expected));HeapFree(GetProcessHeap(),0,c->expected);}
    ZeroMemory(c,sizeof(*c));
}
/* Only the already proved Content header pair shape/path is a candidate.
 * Shape alone never authorizes an action: preflight obtains a fresh binder. */
static unsigned mpwc_header_owner(const MpCountryPanelDocument *p,unsigned item) {
    static const unsigned char prefix[]={2u,0u,0u,2u,0u,0u,0u};
    unsigned char path[8]={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!p || !p->loaded || p->layout.selected_tab!=MPP_CONTENT ||
       p->count>MPP_TEXT_LIMIT || p->node_count>MPP_NODE_LIMIT || item>=p->count) return UINT32_MAX;
    const MpCountryPanelItem *r=&p->item[item];
    if(r->page_notice || r->offset || !r->label_node_plus1 || r->node>=p->node_count ||
       r->label_node_plus1-1u>=p->node_count) return UINT32_MAX;
    const MpCountryPanelCachedNode *value=&p->node[r->node],*label=&p->node[r->label_node_plus1-1u];
    if(value->parent_node!=label->parent_node || value->parent_node>=p->node_count ||
       label->identity.slot!=1u || value->identity.slot!=3u ||
       label->identity.vtable!=base+TEXT_VTABLE_RVA || value->identity.vtable!=base+TEXT_VTABLE_RVA ||
       label->identity.count || value->identity.count) return UINT32_MAX;
    unsigned row=value->parent_node,header=p->node[row].parent_node;
    if(header>=p->node_count || p->node[row].identity.slot!=1u || p->node[row].identity.count!=6u ||
       p->node[row].identity.vtable!=base+TESTER_ROW_VTABLE_RVA || p->node[header].identity.slot ||
       p->node[header].identity.vtable!=base+UBER_WIDGET_VTABLE_RVA) return UINT32_MAX;
    unsigned owner=p->node[header].parent_node;
    if(owner>=p->node_count || p->node[owner].identity.slot>=MCC_CATEGORY_LIMIT) return UINT32_MAX;
    memcpy(path,prefix,sizeof(prefix));path[7]=(unsigned char)p->node[owner].identity.slot;
    return mpp_path_slots(p,owner,path,(unsigned)sizeof(path))?owner:UINT32_MAX;
}
static unsigned mpwc_item_header(const MpCountryPanelDocument *p,unsigned item) {
    unsigned found=UINT32_MAX,matches=0;
    if(!p || !p->loaded || item>=p->count || p->count>MPP_TEXT_LIMIT ||
       p->node_count>MPP_NODE_LIMIT || p->item[item].node>=p->node_count) return UINT32_MAX;
    for(unsigned i=0;i<p->count;++i) {
        unsigned owner=mpwc_header_owner(p,i);if(owner==UINT32_MAX) continue;
        BOOL inside=i==item;unsigned node=p->item[item].node;
        for(unsigned depth=0;!inside && node<p->node_count && depth<MPP_DEPTH_LIMIT;++depth) {
            const MpCountryPanelCachedNode *n=&p->node[node];
            if(n->parent_node==owner) {inside=n->identity.slot==1u;break;} /* the proved list child */
            node=n->parent_node;
        }
        if(inside) {found=i;if(++matches>1u) return UINT32_MAX;}
    }
    return matches==1u?found:UINT32_MAX;
}
static void mpwc_remember(MpWorkspaceContent *c,const MpCountryPanelDocument *p,unsigned position) {
    c->bookmark=FALSE;c->focus_widget=c->focus_label_widget=c->category_owner=0;
    c->country=p->layout.country;c->provider=p->layout.provider;c->fullref=p->layout.fullref;
    if(position>=p->count || p->item[position].node>=p->node_count) return;
    const MpCountryPanelItem *i=&p->item[position];
    c->focus_widget=p->node[i->node].identity.widget;c->focus_offset=i->offset;
    if(i->label_node_plus1 && i->label_node_plus1-1u<p->node_count)
        c->focus_label_widget=p->node[i->label_node_plus1-1u].identity.widget;
    unsigned header=mpwc_item_header(p,position),owner=mpwc_header_owner(p,header);
    if(owner!=UINT32_MAX)c->category_owner=p->node[owner].identity.widget;
    c->bookmark=TRUE;
}
/* Fresh metadata, including supplied Item identity for a basic child. No
 * name/body formatter or unbounded re-enumeration is done on navigation. */
static unsigned mpwc_preflight_item(MpWorkspaceContent *c,const MapDocument *doc,const MpCountrySource *source,
                                const MpCountryPanelDocument *p,unsigned position,
                                MpContentCategoryBinding *binding,unsigned *header,BOOL *expanded,
                                MpContentCategoryChildBinding *child_out) {
    if(!c || !binding || !header || !expanded) return MPWC_ITEM_BAD;
    ZeroMemory(binding,sizeof(*binding));*header=UINT32_MAX;*expanded=FALSE;
    if(!p || !p->loaded || p->layout.selected_tab!=MPP_CONTENT || !p->layout.visible[MPP_CONTENT] ||
       p->count>MPP_TEXT_LIMIT || p->node_count>MPP_NODE_LIMIT || position>=p->count ||
       p->item[position].node>=p->node_count || !mpp_item_path_current(p,position)) return MPWC_ITEM_BAD;
    mpwc_remember(c,p,position);*header=mpwc_item_header(p,position);
    if(*header==UINT32_MAX) return MPWC_ITEM_OTHER;
    unsigned owner=mpwc_header_owner(p,*header);
    if(owner==UINT32_MAX || !mcc_button_binding_sample(doc,source,p,*header,binding) ||
       binding->category_owner!=p->node[owner].identity.widget ||
       !mcc_expansion_state(doc,source,binding,expanded)) return MPWC_ITEM_BAD;
    if(*header==position)return MPWC_ITEM_HEADER;
    MpContentCategoryChildBinding child={0};
    if(!*expanded || !mcc_child_binding_sample(doc,source,p,position,binding,&child))return MPWC_ITEM_BAD;
    if(child_out)*child_out=child;return MPWC_ITEM_CHILD;
}
static unsigned mpwc_preflight(MpWorkspaceContent *c,const MapDocument *doc,const MpCountrySource *source,
                                const MpCountryPanelDocument *p,unsigned position,
                                MpContentCategoryBinding *binding,unsigned *header,BOOL *expanded) {
    return mpwc_preflight_item(c,doc,source,p,position,binding,header,expanded,NULL);
}
static BOOL mpwc_speak(MpWorkspaceContent *c,const MapDocument *doc,const MpCountrySource *source,
                       const MpCountryPanelDocument *p,unsigned position,WCHAR *out,unsigned capacity) {
    WCHAR text[MAX_TESTER_SPEECH]={0};unsigned header=UINT32_MAX,kind=MPWC_ITEM_OTHER;BOOL expanded=FALSE,ok=FALSE;
    if(!c || !out || capacity<2u)return FALSE;
    out[0]=0;c->readable=FALSE;
    if(!p || !p->loaded || p->layout.selected_tab!=MPP_CONTENT || !p->layout.visible[MPP_CONTENT] ||
       p->count>MPP_TEXT_LIMIT || p->node_count>MPP_NODE_LIMIT || position>=p->count ||
       p->item[position].node>=p->node_count || !mpp_item_path_current(p,position)) goto done;
    mpwc_remember(c,p,position);header=mpwc_item_header(p,position);
    if(header==UINT32_MAX) {
        if(!mpp_panel_item_current(doc,source,p,position,text,MAX_TESTER_SPEECH)) goto done;
    } else {
        kind=header==position?MPWC_ITEM_HEADER:MPWC_ITEM_CHILD;
        if(mpwc_header_owner(p,header)==UINT32_MAX ||
           !mcc_read_item_current(doc,source,p,header,position,text,MAX_TESTER_SPEECH,&expanded)) goto done;
    }
    int n=kind==MPWC_ITEM_HEADER?swprintf(out,capacity,L"%ls. %ls. Enter przełącza; Prawa rozwija; Lewa zwija.",
        text,expanded?L"rozwinięte":L"zwinięte"):swprintf(out,capacity,L"%ls",text);
    ok=n>0 && (unsigned)n<capacity;
done:
    if(!ok)out[0]=0;c->readable=ok;SecureZeroMemory(text,sizeof(text));return ok;
}
/* Apply a newly built, bounded reader panel. Keep the public line by widget,
 * label widget and fragment offset; if its closed list removed that child,
 * fall back to its exact category header. Different selected country resets. */
static BOOL mpwc_refresh(MpWorkspaceContent *c,const MapDocument *doc,const MpCountrySource *source,
                         const MpCountryPanelDocument *p,unsigned *position) {
    if(!c || !position || !p || !p->loaded || p->count>MPP_TEXT_LIMIT || p->node_count>MPP_NODE_LIMIT)return FALSE;
    BOOL same=c->country==p->layout.country && c->provider==p->layout.provider && c->fullref==p->layout.fullref;
    BOOL ack=c->refresh_ready;unsigned chosen=UINT32_MAX,fallback=UINT32_MAX;
    if(c->bookmark && same)for(unsigned i=0;i<p->count;++i) {
        const MpCountryPanelItem *r=&p->item[i];if(r->node>=p->node_count)continue;
        uintptr_t label=0;
        if(r->label_node_plus1 && r->label_node_plus1-1u<p->node_count)label=p->node[r->label_node_plus1-1u].identity.widget;
        if(p->node[r->node].identity.widget==c->focus_widget && label==c->focus_label_widget && r->offset==c->focus_offset)chosen=i;
        unsigned owner=mpwc_header_owner(p,i);
        if(owner!=UINT32_MAX && p->node[owner].identity.widget==c->category_owner)fallback=i;
    }
    if(!same && c->country) {mpwc_invalidate(c);*position=0;}
    else if(chosen!=UINT32_MAX)*position=chosen;
    else if(fallback!=UINT32_MAX)*position=fallback;
    else if(*position>=p->count)*position=0;
    if(ack) {
        MpContentCategoryBinding binding={0};unsigned header=UINT32_MAX;BOOL expanded=FALSE;
        c->refresh_ready=FALSE;
        if(!same || !c->expected || mpwc_preflight(c,doc,source,p,*position,&binding,&header,&expanded)!=MPWC_ITEM_HEADER ||
           expanded!=c->desired) {c->readable=FALSE;c->announced=FALSE;return FALSE;}
        /* The new bounded panel can reindex the same physical header after
         * children appeared/disappeared. Only these presentation indices
         * may differ; widget paths, model, complete event and caption must
         * still equal the consciously requested binding. */
        binding.item_index=c->expected->item_index;binding.button_node=c->expected->button_node;
        binding.label_node=c->expected->label_node;binding.count_node=c->expected->count_node;
        if(!mcc_binding_matches(c->expected,&binding)) {c->readable=FALSE;c->announced=FALSE;return FALSE;}
    }
    mpwc_remember(c,p,*position);c->announced=FALSE;return TRUE;
}
static unsigned mpwc_key(MpWorkspaceContent *c,HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                         const MpCountryPanelDocument *p,unsigned *position,int action,Speech *speech) {
    if(!c || !position || !p || p->layout.selected_tab!=MPP_CONTENT)return MPWC_PASS;
    if(action!=NAV_ACTIVATE && action!=NAV_RIGHT && action!=NAV_LEFT)return MPWC_PASS;
    if(c->pending || c->awaiting || c->refresh_ready)return MPWC_HANDLED;
    if(!own_window_foreground()) {mpwc_invalidate(c);gate_input(FALSE);return MPWC_HANDLED;}
    c->announced=FALSE;
    ULONG_PTR intent=0;
    /* Only an action on a cached category header needs HWND input admission.
     * Child Left/Enter remain read-only presentation. Admission precedes the
     * fresh preflight and preserves the physical input timestamp. */
    if(mpwc_header_owner(p,*position)!=UINT32_MAX &&
       (!mcc_admit_input(doc,source,p,*position,action,last_input_tick,&intent) || !intent)) {
        if(intent)mcc_cancel_input(intent);
        c->readable=FALSE;
        mpwc_notice(c,speech,L"Nie potwierdzono żądania kategorii. Akcji nie ponawiam automatycznie.");return MPWC_HANDLED;
    }
    MpContentCategoryBinding binding={0};unsigned header=UINT32_MAX;BOOL expanded=FALSE;
    unsigned kind=mpwc_preflight(c,doc,source,p,*position,&binding,&header,&expanded);
    if(kind==MPWC_ITEM_BAD || (kind==MPWC_ITEM_HEADER && !intent)) {
        if(intent)mcc_cancel_input(intent);
        c->readable=FALSE;mpwc_notice(c,speech,L"Nie potwierdzono tej kategorii lub wpisu. Strzałki wybierają kolejne pozycje; akcji nie wykonano.");return MPWC_HANDLED;
    }
    if(kind==MPWC_ITEM_CHILD && action==NAV_LEFT) {
        if(intent)mcc_cancel_input(intent);
        *position=header;mpwc_remember(c,p,header);c->announced=FALSE;return MPWC_HANDLED;
    }
    if(kind!=MPWC_ITEM_HEADER) {
        if(intent)mcc_cancel_input(intent);
        mpwc_notice(c,speech,L"Pozycja odczytowa. Linków i szczegółów nie aktywuję; Lewa na wpisie kategorii wraca do jej nagłówka.");return MPWC_HANDLED;
    }
    BOOL desired=action==NAV_ACTIVATE?!expanded:action==NAV_RIGHT;
    if(expanded==desired) {mcc_cancel_input(intent);c->announced=FALSE;return MPWC_HANDLED;}
    if(!c->expected)c->expected=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*c->expected));
    if(!c->expected) {mcc_cancel_input(intent);mpwc_notice(c,speech,L"Nie przygotowano żądania kategorii. Akcji nie wykonano.");return MPWC_HANDLED;}
    gate_input(FALSE);*c->expected=binding;c->desired=desired;c->cancelled=FALSE;c->refresh_ready=FALSE;
    if(!request_mcc_action(self,doc,source,&binding,desired,intent,&c->serial)) {
        mpwc_notice(c,speech,L"Nie potwierdzono żądania kategorii. Akcji nie ponawiam automatycznie.");return MPWC_HANDLED;
    }
    c->pending=TRUE;c->announced=FALSE;return MPWC_POSTED;
}
static BOOL mpwc_result(MpWorkspaceContent *c,int *result,Speech *speech) {
    if(!c || !result || !c->pending || !*result)return FALSE;
    int code=*result;*result=0;c->pending=FALSE;c->announced=FALSE;
    if(c->cancelled) {c->cancelled=FALSE;return TRUE;}
    if(code==ACT_MAP_CONTENT_CATEGORY) {c->awaiting=TRUE;c->deadline=GetTickCount()+3000u;return TRUE;}
    c->awaiting=FALSE;c->refresh_ready=FALSE;c->announced=FALSE;
    mpwc_notice(c,speech,L"Nie potwierdzono zmiany kategorii. Akcji nie ponawiam automatycznie; pozostałe pozycje pozostają dostępne.");return TRUE;
}
static unsigned mpwc_step(MpWorkspaceContent *c,const MapDocument *doc,const MpCountrySource *source,Speech *speech) {
    if(!c)return MPWC_PASS;
    if(c->pending) {if(!own_window_foreground())mpwc_invalidate(c);gate_input(FALSE);return MPWC_WAITING;}
    if(!c->awaiting)return MPWC_PASS;
    if(!own_window_foreground()) {mpwc_invalidate(c);gate_input(FALSE);return MPWC_HANDLED;}
    gate_input_mode(TRUE,INPUT_MODE_MAP_CONTENT);int action=take_input();
    if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV || action==NAV_BACK) {
        mpwc_invalidate(c);c->area_request=action;gate_input(FALSE);return MPWC_HANDLED;
    }
    if((LONG)(GetTickCount()-c->deadline)>=0) {
        c->awaiting=FALSE;c->announced=FALSE;gate_input(FALSE);
        mpwc_notice(c,speech,L"Nie potwierdzono zmiany kategorii w ciągu trzech sekund. Akcji nie ponawiam automatycznie.");return MPWC_HANDLED;
    }
    BOOL actual=FALSE;
    if(mcc_result_current(doc,source,c->serial,&actual) && actual==c->desired) {
        c->awaiting=FALSE;c->refresh_ready=TRUE;c->announced=FALSE;gate_input(FALSE);return MPWC_REFRESH;
    }
    return MPWC_WAITING;
}
#endif
