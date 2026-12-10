#ifndef EU5ACCESS_MAP_WORKSPACE_OVERVIEW
#define EU5ACCESS_MAP_WORKSPACE_OVERVIEW
/* Wyłącznie liczby z istniejących bramek publikacji. Bez dodatkowych
 * odczytów, getterów, tekstów kategorii lub automatycznych ponowień. */
enum {
    MPWO_APPLY_NONE,MPWO_APPLY_CATALOGUE,MPWO_APPLY_LOCALE,MPWO_APPLY_NODE,
    MPWO_APPLY_CURRENT,MPWO_APPLY_TEXT,MPWO_APPLY_EMPTY,MPWO_APPLY_PARSE,
    MPWO_APPLY_EXPECTED,MPWO_APPLY_VALUE,MPWO_APPLY_APPEND,MPWO_APPLY_DELTA,
    MPWO_APPLY_FINAL_LOCALE,MPWO_APPLY_COMPLETE
};
typedef struct MpOverviewApplyDiagnostic {
    unsigned stage,index,raw_length,plain_length,before,after,completed;
    int expected_count;
    uint32_t numeric_value;
    BOOL numeric_valid,name_present;
} MpOverviewApplyDiagnostic;
static MpOverviewApplyDiagnostic mpwo_apply_diagnostic;
/* Ta liczba służy diagnozie; nadal obowiązuje dokładne wcscmp z GUI. */
static BOOL mpwo_diagnostic_number(const WCHAR *text,uint32_t *out) {
    uint32_t value=0;unsigned length=0;
    if(!text || !out || !text[0]) return FALSE;
    while(text[length]) {
        if(length==10u || text[length]<L'0' || text[length]>L'9') return FALSE;
        unsigned digit=(unsigned)(text[length++]-L'0');
        if(value>(UINT32_MAX-digit)/10u) return FALSE;
        value=value*10u+digit;
    }
    *out=value;return TRUE;
}
static void mpwo_apply_report(void) {
    const MpOverviewApplyDiagnostic *d=&mpwo_apply_diagnostic;WCHAR event[320]={0};
    int count=swprintf(event,320u,L"map_overview_apply stage=%u index=%u raw_length=%u plain_length=%u expected_count=%d numeric_valid=%d numeric_value=%u name_present=%d before=%u after=%u completed=%u",
        d->stage,d->index,d->raw_length,d->plain_length,d->expected_count,d->numeric_valid,d->numeric_value,
        d->name_present,d->before,d->after,d->completed);
    if(count>0 && count<320) activation_log(event,NULL,NULL,(int)d->stage);
}
#ifndef MPWO_APPLY_HELPERS_ONLY
enum {MPWO_ABORT_INVALIDATE=1,MPWO_ABORT_FOCUS,MPWO_ABORT_STATE,MPWO_ABORT_RESULT,MPWO_ABORT_REQUEST};
/* INVALIDATE nie zgaduje powodu callera. Foreground oraz stan przygotowania
 * pozwalają oddzielić przerwany odczyt od zachowanego committed cache. */
static void mpwo_abort_report(const MpWorkspace *w,unsigned reason,int result) {
    WCHAR event[240]={0};unsigned count=w->overview?w->overview->count:0u;
    int n=swprintf(event,240u,L"map_overview_abort reason=%u result=%d foreground=%d preparing=%d ready=%d cached=%d pending=%d pending_read=%d next=%u count=%u",
        reason,result,own_window_foreground(),w->overview_preparing,w->overview_ready,w->overview_cached,
        w->pending,w->pending_overview,w->overview_next,count);
    if(n>0 && n<240) activation_log(event,NULL,NULL,(int)reason);
}
static void mpwo_suspend(MpWorkspace *w) {
    if(w->overview_preparing || w->overview_ready) mpwo_abort_report(w,MPWO_ABORT_INVALIDATE,0);
    w->overview_preparing=FALSE;w->overview_ready=FALSE;
    if(w->pending_overview) w->overview_cancelled=TRUE;
}
static void mpwo_cancel(MpWorkspace *w) {
    mpwo_suspend(w);
    /* Nawet bez pending nie wznawiamy częściowego przygotowania. */
    w->overview_cancelled=TRUE;w->overview_attempted=TRUE;
}
static void mpwo_announce(MpWorkspace *w,Speech *speech) {
    w->announced=ca_say(speech,L"Przygotowywanie podpisów liczników. Tab lub Shift Tab zmienia obszar i przerywa przygotowanie. Escape wraca do drzewa.");
}
/* Nie rusza własności pending transportu ani jego buforów. Brak flagi
 * uniemożliwia ponowne zastosowanie nazw ze zmienionego ownera/świata. */
static void mpwo_forget_cache(MpWorkspace *w) {
    w->overview_cached=FALSE;w->overview_ready=FALSE;
}
static BOOL mpwo_begin(MpWorkspace *w,const MapDocument *doc,const MpCountrySource *source) {
    mpwo_forget_cache(w);w->overview_preparing=FALSE;w->overview_next=0;
    w->overview_attempted=TRUE;w->overview_cancelled=FALSE;
    SecureZeroMemory(w->overview_name,sizeof(w->overview_name));
    if(!w->overview) w->overview=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*w->overview));
    if(!w->overview || !mpc_locale_read(&w->overview_locale) ||
       !mco_snapshot(doc,source,w->document,w->overview) || !w->overview->count) return FALSE;
    w->overview_preparing=TRUE;return TRUE;
}
#endif
static BOOL mpwo_apply(MpWorkspace *w,const MapDocument *doc,const MpCountrySource *source) {
    /* Cache jest committed dopiero po pełnym apply. Odmowa któregokolwiek
     * current/locale/GUI-count usuwa prawo jego dalszego użycia. */
    w->overview_cached=FALSE;w->overview_ready=FALSE;
    ZeroMemory(&mpwo_apply_diagnostic,sizeof(mpwo_apply_diagnostic));
    mpwo_apply_diagnostic.stage=MPWO_APPLY_CATALOGUE;
    if(!w->overview || w->overview_next!=w->overview->count) {mpwo_apply_report();return FALSE;}
    mpwo_apply_diagnostic.stage=MPWO_APPLY_LOCALE;
    if(!mpc_locale_current(&w->overview_locale)) {mpwo_apply_report();return FALSE;}
    MpCountryPanelDocument *d=w->document;
    unsigned before=d->count;mpwo_apply_diagnostic.before=mpwo_apply_diagnostic.after=before;
    for(unsigned i=0;i<w->overview->count;++i) {
        unsigned node=w->overview->entry[i].text_node;BOOL empty=FALSE;WCHAR text[MPP_TEXT_CAPACITY]={0},expected[32]={0};
        mpwo_apply_diagnostic.index=i;mpwo_apply_diagnostic.raw_length=mpwo_apply_diagnostic.plain_length=0u;
        mpwo_apply_diagnostic.numeric_valid=FALSE;mpwo_apply_diagnostic.numeric_value=0u;
        mpwo_apply_diagnostic.expected_count=w->overview->entry[i].items.count;
        mpwo_apply_diagnostic.name_present=w->overview_name[i][0]!=0;
        mpwo_apply_diagnostic.stage=MPWO_APPLY_NODE;
        if(node>=d->node_count) goto row_failed;
        mpwo_apply_diagnostic.stage=MPWO_APPLY_CURRENT;
        if(!mco_entry_current(doc,source,d,w->overview,i)) goto row_failed;
        mpwo_apply_diagnostic.stage=MPWO_APPLY_TEXT;
        if(!mpp_text_read(d->node[node].identity.widget,text,&empty)) goto row_failed;
        mpwo_apply_diagnostic.raw_length=(unsigned)wcslen(text);mpwo_apply_diagnostic.stage=MPWO_APPLY_EMPTY;
        if(empty) goto row_failed;
        mpwo_apply_diagnostic.stage=MPWO_APPLY_PARSE;
        if(!mpp_plain_public_text(text,MPP_TEXT_CAPACITY)) goto row_failed;
        mpwo_apply_diagnostic.plain_length=(unsigned)wcslen(text);
        mpwo_apply_diagnostic.numeric_valid=mpwo_diagnostic_number(text,&mpwo_apply_diagnostic.numeric_value);
        mpwo_apply_diagnostic.stage=MPWO_APPLY_EXPECTED;
        if(swprintf(expected,32u,L"%d",w->overview->entry[i].items.count)<=0) goto row_failed;
        mpwo_apply_diagnostic.stage=MPWO_APPLY_VALUE;
        if(wcscmp(text,expected)) goto row_failed;
        mpwo_apply_diagnostic.stage=MPWO_APPLY_APPEND;
        if(!mpp_append_text(d,node,text,w->overview_name[i][0]!=0)) goto row_failed;
        mpwo_apply_diagnostic.after=d->count;mpwo_apply_diagnostic.stage=MPWO_APPLY_DELTA;
        if(d->count!=before+i+1u) goto row_failed;
        d->item[before+i].overview_category=TRUE;d->item[before+i].category_index=i;
        ++mpwo_apply_diagnostic.completed;SecureZeroMemory(text,sizeof(text));continue;
row_failed:
        mpwo_apply_diagnostic.after=d->count;
        ZeroMemory(&d->item[before],(SIZE_T)(d->count-before)*sizeof(d->item[0]));d->count=before;
        SecureZeroMemory(text,sizeof(text));mpwo_apply_report();return FALSE;
    }
    mpwo_apply_diagnostic.stage=MPWO_APPLY_FINAL_LOCALE;
    if(!mpc_locale_current(&w->overview_locale)) {
        ZeroMemory(&d->item[before],(SIZE_T)(d->count-before)*sizeof(d->item[0]));d->count=before;
        mpwo_apply_report();return FALSE;
    }
    d->omitted_category_counts=0;w->overview_ready=TRUE;w->overview_cached=TRUE;mpwo_apply_diagnostic.stage=MPWO_APPLY_COMPLETE;
    mpwo_apply_report();return TRUE;
}
#ifndef MPWO_APPLY_HELPERS_ONLY
/* Tryb sondy obejmuje wyłącznie publikację do własnego dokumentu;
 * nie kompiluje transportu, mowy ani workera dostępności. */
static void mpwo_result(MpWorkspace *w,int code,Speech *speech) {
    w->pending_overview=FALSE;
    if(w->overview_cancelled) {
        w->overview_cancelled=FALSE;w->overview_preparing=FALSE;w->announced=FALSE;
        /* Tylko konsumpcja: bez kopiowania częściowych nazw i bez kolejnej partii. */
        return;
    }
    if(code==ACT_MAP_OVERVIEW_READ && w->overview && mco_job.ready && mco_job.serial==w->serial &&
       mco_job.first==w->overview_next && mco_job.completed && mco_job.completed<=mco_job.count &&
       w->overview_next<=w->overview->count && mco_job.completed<=w->overview->count-w->overview_next &&
       !memcmp(&mco_job.catalogue,w->overview,sizeof(*w->overview)) &&
       !memcmp(&mco_job.locale,&w->overview_locale,sizeof(w->overview_locale))) {
        for(unsigned i=0;i<mco_job.completed;++i) {
            unsigned index=w->overview_next+i;memcpy(w->overview_name[index],mco_job.name[index],sizeof(w->overview_name[index]));
        }
        w->overview_next+=mco_job.completed;return;
    }
    mpwo_abort_report(w,MPWO_ABORT_RESULT,code);
    w->overview_preparing=FALSE;mpwo_forget_cache(w);
    w->announced=ca_say(speech,L"Nie potwierdzono podpisów liczników Podsumowania. Pozostałe pozycje pozostają dostępne; odczytu nie ponawiam automatycznie.");
    /* Do not automatically enter the same failing read on announcement. */
}
static void mpwo_step(MpWorkspace *w,HMODULE self,const MapDocument *doc,MpCountryUi *countries,Speech *speech) {
    if(!own_window_foreground()) {
        mpwo_abort_report(w,MPWO_ABORT_FOCUS,0);
        w->overview_preparing=FALSE;w->overview_ready=FALSE;w->announced=FALSE;return;
    }
    if(!w->overview || !w->document || !w->document->loaded) {
        mpwo_abort_report(w,MPWO_ABORT_STATE,0);
        w->overview_preparing=FALSE;w->overview_ready=FALSE;w->announced=FALSE;return;
    }
    if(w->overview_next==w->overview->count) {
        w->overview_preparing=FALSE;w->announced=FALSE;
        if(!mpwo_apply(w,doc,countries->source)) {
            w->overview_ready=FALSE;
            w->announced=ca_say(speech,L"Nie potwierdzono aktualnych liczników Podsumowania. Pozostałe pozycje pozostają dostępne.");
        }
        return;
    }
    if(request_mco_read(self,doc,countries->source,w->document,w->overview,&w->overview_locale,w->overview_next,&w->serial)) {
        w->pending=TRUE;w->pending_overview=TRUE;
    } else {
        mpwo_abort_report(w,MPWO_ABORT_REQUEST,0);
        w->overview_preparing=FALSE;mpwo_forget_cache(w);
        w->announced=ca_say(speech,L"Nie potwierdzono odczytu podpisów Podsumowania. Pozostałe pozycje pozostają dostępne.");
    }
}
static BOOL mpwo_item_read(MpWorkspace *w,const MapDocument *doc,const MpCountrySource *source,
                            unsigned index,WCHAR *out,unsigned capacity,BOOL scoped) {
    WCHAR value[64]={0};
    if(!w || !w->overview_ready || !w->overview || !w->document || index>=w->document->count || !out || capacity<2u) return FALSE;
    unsigned category=w->document->item[index].category_index;
    if(category>=w->overview->count || !w->overview_name[category][0] ||
       !mpc_locale_current(&w->overview_locale) ||
       !(scoped?mco_entry_sample(doc,source,w->document,w->overview,category):mco_entry_current(doc,source,w->document,w->overview,category)) ||
       !(scoped?mpp_panel_item_sample(doc,source,w->document,index,value,64u):mpp_panel_item_current(doc,source,w->document,index,value,64u)) ||
       !mpc_locale_current(&w->overview_locale)) return FALSE;
    int n=swprintf(out,capacity,L"%ls: %ls",w->overview_name[category],value);
    SecureZeroMemory(value,sizeof(value));return n>0 && (unsigned)n<capacity;
}
static BOOL mpwo_item_current(MpWorkspace *w,const MapDocument *doc,const MpCountrySource *source,
                               unsigned index,WCHAR *out,unsigned capacity) {
    return mpwo_item_read(w,doc,source,index,out,capacity,FALSE);
}
/* Provisional worker used only inside ttm_source_snapshot's wider proof. */
static BOOL mpwo_item_sample(MpWorkspace *w,const MapDocument *doc,const MpCountrySource *source,
                              unsigned index,WCHAR *out,unsigned capacity) {
    return mpwo_item_read(w,doc,source,index,out,capacity,TRUE);
}
#endif /* !MPWO_APPLY_HELPERS_ONLY */
#endif
