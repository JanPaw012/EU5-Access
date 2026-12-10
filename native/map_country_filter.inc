#ifndef EU5ACCESS_MAP_COUNTRY_FILTER
#define EU5ACCESS_MAP_COUNTRY_FILTER
/* Local projection only. Country indices/captions remain native-source based.
 * Geography is prepared only on explicit filter entry, sixteen pure RPM rows
 * at a time. Existing GROUPS mailbox supplies public localized labels; no
 * formatter, callback, country selection or native filter is called here.
 * Completed caches owe narrow member/geography/locale proof on every use.
 */
#define MPFILTER_GROUP_LIMIT (MPCT_CONTINENT_LIMIT+MPCT_SUBCONTINENT_LIMIT+2u)
#define MPFILTER_PREPARE_MS 15000u
enum {MPFILTER_FAILED=0,MPFILTER_BUSY,MPFILTER_READY};
enum {MPFILTER_ALL=0,MPFILTER_CONTINENT,MPFILTER_SUBCONTINENT,MPFILTER_UNKNOWN};
enum {MPFILTER_PHASE_FAILED=0,MPFILTER_PHASE_GEOGRAPHY,MPFILTER_PHASE_LABELS,
      MPFILTER_PHASE_VERIFY,MPFILTER_PHASE_READY};
typedef struct MpCountryFilterGroup {
    uintptr_t database,array,continent,continent_vtable,subcontinent,subcontinent_vtable;
    int32_t location_count;
    unsigned kind,parent,representative,country_count;
    WCHAR name[MPCT_NAME_CAP];
    BOOL label_ready;
} MpCountryFilterGroup;
typedef struct MpCountryFilter {
    MpCountrySource *source;
    MpCountryGeography *geography;
    MpCountryFilterGroup *group;
    unsigned *native_indices;
    MpCountryLocaleIdentity locale;
    unsigned representative[MPCT_SUBCONTINENT_LIMIT];
    unsigned group_count,representative_count,label_cursor,cursor,selected,visible_count,phase;
    unsigned request_first,request_count;
    ULONG_PTR serial;
    DWORD deadline;
    LONG generation;
    BOOL loaded,pending,cancelled;
} MpCountryFilter;
static BOOL mpfilter_environment(void) {
    return own_window_foreground() && !InterlockedCompareExchange(&navigation_paused,0,0);
}
static BOOL mpfilter_preparing(const MpCountryFilter *f) {
    return f && !f->loaded && f->phase>=MPFILTER_PHASE_GEOGRAPHY && f->phase<=MPFILTER_PHASE_VERIFY &&
        !f->cancelled && mpfilter_environment() &&
        f->generation==InterlockedCompareExchange(&pause_generation,0,0) &&
        (LONG)(GetTickCount()-f->deadline)<0;
}
static BOOL mpfilter_ready(const MpCountryFilter *f) {
    return f && f->loaded && !f->pending && !f->cancelled && f->phase==MPFILTER_PHASE_READY;
}
static BOOL mpfilter_needs_labels(const MpCountryFilter *f) {
    return f && f->phase==MPFILTER_PHASE_LABELS && !f->pending &&
        f->label_cursor<f->representative_count && !f->cancelled;
}
static void mpfilter_fail(MpCountryFilter *f) {
    if(f){f->loaded=FALSE;f->phase=MPFILTER_PHASE_FAILED;f->visible_count=0;}
}
static void mpfilter_suspend(MpCountryFilter *f) {
    if(!f || mpfilter_ready(f))return; /* Completed criterion survives pause. */
    f->cancelled=TRUE;mpfilter_fail(f); /* Serial/pending remain drain-owned. */
}
static BOOL mpfilter_clear(MpCountryFilter *f) {
    if(!f)return TRUE;
    if(f->pending){mpfilter_suspend(f);return FALSE;}
    if(f->source){SecureZeroMemory(f->source,sizeof(*f->source));HeapFree(GetProcessHeap(),0,f->source);}
    if(f->geography){SecureZeroMemory(f->geography,sizeof(*f->geography)*MP_COUNTRY_LIMIT);HeapFree(GetProcessHeap(),0,f->geography);}
    if(f->group){SecureZeroMemory(f->group,sizeof(*f->group)*MPFILTER_GROUP_LIMIT);HeapFree(GetProcessHeap(),0,f->group);}
    if(f->native_indices){SecureZeroMemory(f->native_indices,sizeof(*f->native_indices)*MP_COUNTRY_LIMIT);HeapFree(GetProcessHeap(),0,f->native_indices);}
    ZeroMemory(f,sizeof(*f));return TRUE;
}
static BOOL mpfilter_text(const WCHAR *text) {
    if(!text)return FALSE;for(unsigned i=0;i<MPCT_NAME_CAP;++i)if(!text[i])return i!=0;return FALSE;
}
static BOOL mpfilter_header(const MpCountryFilter *f,const MapDocument *doc) {
    return f && f->source && f->source->loaded && f->source->count>=0 &&
        (unsigned)f->source->count<=MP_COUNTRY_LIMIT && mpfilter_environment() &&
        mp_country_source_header_current(doc,f->source) && mpc_locale_current(&f->locale);
}
static BOOL mpfilter_source_same(const MpCountryFilter *f,const MpCountrySource *source) {
    return f && f->source && source && source->loaded && source->count>=0 &&
        (unsigned)source->count<=MP_COUNTRY_LIMIT &&
        !memcmp(f->source,source,sizeof(MpCountrySourceHeader));
}
static BOOL mpfilter_matches(const MpCountryFilterGroup *p,const MpCountryGeography *g) {
    if(!p || !g)return FALSE;
    if(p->kind==MPFILTER_ALL)return TRUE;
    if(p->kind==MPFILTER_UNKNOWN)return !g->known;
    return g->known && p->database==g->database && p->array==g->array &&
        p->location_count==g->location_count && p->continent==g->continent &&
        p->continent_vtable==g->continent_vtable &&
        (p->kind==MPFILTER_CONTINENT || (p->kind==MPFILTER_SUBCONTINENT &&
         p->subcontinent==g->subcontinent && p->subcontinent_vtable==g->subcontinent_vtable));
}
static MpCountryFilterGroup mpfilter_group_from(const MpCountryGeography *g,unsigned kind,unsigned index,unsigned parent) {
    MpCountryFilterGroup p={0};p.kind=kind;p.representative=index;p.parent=parent;
    if(g){p.database=g->database;p.array=g->array;p.location_count=g->location_count;
        p.continent=g->continent;p.continent_vtable=g->continent_vtable;
        if(kind==MPFILTER_SUBCONTINENT){p.subcontinent=g->subcontinent;p.subcontinent_vtable=g->subcontinent_vtable;}}
    return p;
}
static BOOL mpfilter_groups(MpCountryFilter *f) {
    unsigned continents[MPCT_CONTINENT_LIMIT],continent_count=0,unknown=UINT32_MAX;
    ZeroMemory(f->group,sizeof(*f->group)*MPFILTER_GROUP_LIMIT);f->group_count=1;f->representative_count=0;
    f->group[0].kind=MPFILTER_ALL;f->group[0].representative=UINT32_MAX;
    f->group[0].country_count=(unsigned)f->source->count;
    wcscpy(f->group[0].name,L"Wszystkie kraje");f->group[0].label_ready=TRUE;
    for(unsigned i=0;i<(unsigned)f->source->count;++i) {
        const MpCountryGeography *g=&f->geography[i];if(!g->known){if(unknown==UINT32_MAX)unknown=i;continue;}
        BOOL found=FALSE;
        for(unsigned j=0;j<continent_count;++j){MpCountryFilterGroup c=mpfilter_group_from(&f->geography[continents[j]],MPFILTER_CONTINENT,0,0);
            if(mpfilter_matches(&c,g)){found=TRUE;break;}}
        if(!found){if(continent_count==MPCT_CONTINENT_LIMIT)return FALSE;continents[continent_count++]=i;}
    }
    for(unsigned c=0;c<continent_count;++c) {
        if(f->group_count==MPFILTER_GROUP_LIMIT)return FALSE;
        unsigned parent=f->group_count++;f->group[parent]=mpfilter_group_from(&f->geography[continents[c]],MPFILTER_CONTINENT,continents[c],0);
        for(unsigned i=0;i<(unsigned)f->source->count;++i) {
            const MpCountryGeography *g=&f->geography[i];if(!mpfilter_matches(&f->group[parent],g))continue;
            ++f->group[parent].country_count;unsigned sub=parent+1u;
            while(sub<f->group_count && !mpfilter_matches(&f->group[sub],g))++sub;
            if(sub==f->group_count) {
                if(f->group_count==MPFILTER_GROUP_LIMIT || f->representative_count==MPCT_SUBCONTINENT_LIMIT)return FALSE;
                f->group[sub]=mpfilter_group_from(g,MPFILTER_SUBCONTINENT,i,parent);++f->group_count;
                f->representative[f->representative_count++]=i;
            }
            ++f->group[sub].country_count;
        }
    }
    if(unknown!=UINT32_MAX) {
        if(f->group_count==MPFILTER_GROUP_LIMIT)return FALSE;
        MpCountryFilterGroup *p=&f->group[f->group_count++];*p=mpfilter_group_from(NULL,MPFILTER_UNKNOWN,unknown,0);
        wcscpy(p->name,L"Nieustalone");p->label_ready=TRUE;
        for(unsigned i=0;i<(unsigned)f->source->count;++i)if(!f->geography[i].known)++p->country_count;
    }
    return TRUE;
}
static BOOL mpfilter_begin(MpCountryFilter *f,const MapDocument *doc,const MpCountrySource *source) {
    if(!f || f->pending || !source || !source->loaded || source->count<0 ||
       (unsigned)source->count>MP_COUNTRY_LIMIT || !mpfilter_environment())return FALSE;
    if(!mpfilter_clear(f))return FALSE;
    f->generation=InterlockedCompareExchange(&pause_generation,0,0);f->deadline=GetTickCount()+MPFILTER_PREPARE_MS;
    f->phase=MPFILTER_PHASE_GEOGRAPHY;
    f->source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f->source));
    f->geography=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f->geography)*MP_COUNTRY_LIMIT);
    f->group=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f->group)*MPFILTER_GROUP_LIMIT);
    f->native_indices=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f->native_indices)*MP_COUNTRY_LIMIT);
    if(!f->source || !f->geography || !f->group || !f->native_indices ||
       !mp_country_source_header_current(doc,source) || !mpc_locale_read(&f->locale))goto failed;
    *f->source=*source;
    if(!mpfilter_header(f,doc) || !mpfilter_preparing(f))goto failed;
    f->phase=MPFILTER_PHASE_GEOGRAPHY;return TRUE;
failed:mpfilter_clear(f);return FALSE;
}
/* Each independent pure scope ends before any worker yield or formatter.
 * Capacity alone may restart the whole chunk plain; mutations never do. */
static BOOL mpfilter_chunk_plain(const MpCountryFilter *f,const MapDocument *doc,const MpCountrySource *source,
                                 const MpCountryGeography *expected,unsigned first,unsigned count,
                                 MpCountryGeography *out) {
    if(!f || !source || !source->loaded || !count || count>MPC_BATCH_LIMIT ||
       first>=(unsigned)source->count || count>(unsigned)source->count-first ||
       !mp_country_source_header_current(doc,source) || !mpc_locale_current(&f->locale))return FALSE;
    for(unsigned j=0;j<count;++j) {
        unsigned i=first+j;
        if(!mp_country_member_current(doc,source,i) ||
           (expected?!mp_country_geography_current(&source->country[i],&expected[i]):
                     !mp_country_geography_read(&source->country[i],&out[j])) ||
           !mp_country_member_current(doc,source,i))return FALSE;
    }
    return mp_country_source_header_current(doc,source) && mpc_locale_current(&f->locale);
}
static BOOL mpfilter_chunk(const MpCountryFilter *f,const MapDocument *doc,const MpCountrySource *source,
                           const MpCountryGeography *expected,unsigned first,unsigned count,MpCountryGeography *out,DWORD deadline) {
    if((LONG)(GetTickCount()-deadline)>=0 || !mpfilter_environment())return FALSE;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL provisional=FALSE,valid=FALSE;
    __try {provisional=mpfilter_chunk_plain(f,doc,source,expected,first,count,out);}
    __finally {valid=rds_finish(scope,provisional);}
    if(valid)return (LONG)(GetTickCount()-deadline)<0 && mpfilter_environment();
    if(out)SecureZeroMemory(out,sizeof(*out)*count);
    return rds_last.reason==2u && (LONG)(GetTickCount()-deadline)<0 && mpfilter_environment()?
        mpfilter_chunk_plain(f,doc,source,expected,first,count,out) &&
        (LONG)(GetTickCount()-deadline)<0 && mpfilter_environment():FALSE;
#else
    return mpfilter_chunk_plain(f,doc,source,expected,first,count,out) &&
        (LONG)(GetTickCount()-deadline)<0 && mpfilter_environment();
#endif
}
static unsigned mpfilter_prepare_step(MpCountryFilter *f,const MapDocument *doc) {
    if(mpfilter_ready(f))return MPFILTER_READY;
    if(!f || !f->source || !f->geography || !f->group || !f->native_indices ||
       f->phase==MPFILTER_PHASE_FAILED || !mpfilter_preparing(f)) {mpfilter_fail(f);return MPFILTER_FAILED;}
    if(f->pending || f->phase==MPFILTER_PHASE_LABELS)return MPFILTER_BUSY;
    if(f->phase!=MPFILTER_PHASE_GEOGRAPHY && f->phase!=MPFILTER_PHASE_VERIFY){mpfilter_fail(f);return MPFILTER_FAILED;}
    unsigned count=(unsigned)f->source->count-f->cursor;if(count>MPC_BATCH_LIMIT)count=MPC_BATCH_LIMIT;
    MpCountryGeography next[MPC_BATCH_LIMIT]={0};
    BOOL valid=!count?mpfilter_header(f,doc):mpfilter_chunk(f,doc,f->source,
        f->phase==MPFILTER_PHASE_VERIFY?f->geography:NULL,f->cursor,count,next,f->deadline);
    if(!valid || !mpfilter_preparing(f)){mpfilter_fail(f);return MPFILTER_FAILED;}
    if(f->phase==MPFILTER_PHASE_GEOGRAPHY && count)
        memcpy(f->geography+f->cursor,next,sizeof(*next)*count);
    SecureZeroMemory(next,sizeof(next));f->cursor+=count;
    if(f->cursor<(unsigned)f->source->count)return MPFILTER_BUSY;
    f->cursor=0;
    if(f->phase==MPFILTER_PHASE_GEOGRAPHY) {
        if(!mpfilter_groups(f)){mpfilter_fail(f);return MPFILTER_FAILED;}
        f->phase=f->representative_count?MPFILTER_PHASE_LABELS:MPFILTER_PHASE_VERIFY;return MPFILTER_BUSY;
    }
    for(unsigned i=0;i<f->group_count;++i)if(!f->group[i].label_ready || !mpfilter_text(f->group[i].name)) {
        mpfilter_fail(f);return MPFILTER_FAILED;
    }
    for(unsigned i=0;i<(unsigned)f->source->count;++i)f->native_indices[i]=i;
    f->selected=0;f->visible_count=(unsigned)f->source->count;f->phase=MPFILTER_PHASE_READY;f->loaded=TRUE;
    return MPFILTER_READY;
}
static BOOL mpfilter_request_labels(MpCountryFilter *f,HMODULE self,const MapDocument *doc,ULONG_PTR *serial) {
    if(!serial)return FALSE;*serial=0;
    if(!mpfilter_needs_labels(f) || !mpfilter_preparing(f) || !mpfilter_header(f,doc))return FALSE;
    unsigned count=f->representative_count-f->label_cursor;if(count>MPC_BATCH_LIMIT)count=MPC_BATCH_LIMIT;
    MpCountryGeography expected[MPC_BATCH_LIMIT]={0};
    for(unsigned i=0;i<count;++i)expected[i]=f->geography[f->representative[f->label_cursor+i]];
    ULONG_PTR next=0;
    BOOL valid=request_mpc_read_indices(self,doc,f->source,MPC_READ_GROUPS,
        f->representative+f->label_cursor,expected,count,&f->locale,&next);
    SecureZeroMemory(expected,sizeof(expected));if(!valid)return FALSE;
    f->serial=next;f->request_first=f->label_cursor;f->request_count=count;f->pending=TRUE;*serial=next;return TRUE;
}
static BOOL mpfilter_labels_sample(const MpCountryFilter *f,const MapDocument *doc,ULONG_PTR serial,int code) {
    if(!mpfilter_preparing(f) || !mpfilter_header(f,doc) || code!=ACT_MAP_READ ||
       !mpc_batch.ready || mpc_batch.serial!=serial || mpc_batch.mode!=MPC_READ_GROUPS ||
       f->request_first!=f->label_cursor || !f->request_count || f->request_count>MPC_BATCH_LIMIT ||
       f->request_count>f->representative_count-f->label_cursor || mpc_batch.count!=f->request_count ||
       !mpc_batch.completed || mpc_batch.completed>f->request_count ||
       mpc_batch.first!=f->representative[f->label_cursor] ||
       memcmp(f->source,&mpc_batch.header,sizeof(mpc_batch.header)) ||
       memcmp(&f->locale,&mpc_batch.locale,sizeof(f->locale)))return FALSE;
    for(unsigned j=0;j<mpc_batch.completed;++j) {
        unsigned i=f->representative[f->label_cursor+j];const MpCountryCaption *caption=&mpc_batch.caption[j];
        if(mpc_batch.index[j]!=i || memcmp(&mpc_batch.member[j],&f->source->country[i],sizeof(MpCountryMember)) ||
           memcmp(&caption->geography,&f->geography[i],sizeof(MpCountryGeography)) ||
           !mp_country_member_current(doc,f->source,i) ||
           !mp_country_geography_current(&f->source->country[i],&f->geography[i]) ||
           !mpfilter_text(caption->continent_name) || !mpfilter_text(caption->subcontinent_name))return FALSE;
        for(unsigned g=1;g<f->group_count;++g)if(mpfilter_matches(&f->group[g],&caption->geography) && f->group[g].label_ready) {
            const WCHAR *name=f->group[g].kind==MPFILTER_CONTINENT?caption->continent_name:caption->subcontinent_name;
            if(wcscmp(f->group[g].name,name))return FALSE;
        }
    }
    return mpfilter_header(f,doc);
}
static BOOL mpfilter_labels_result(MpCountryFilter *f,const MapDocument *doc,ULONG_PTR serial,int code) {
    if(!f || !f->pending || serial!=f->serial)return FALSE;
    f->pending=FALSE; /* Matching completion drains even a cancelled/null source. */
    BOOL valid=FALSE;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    RdsScope *scope=rds_begin();if(scope) {
        BOOL provisional=FALSE;__try {provisional=mpfilter_labels_sample(f,doc,serial,code);}
        __finally {valid=rds_finish(scope,provisional);}
    }
#else
    valid=mpfilter_labels_sample(f,doc,serial,code);
#endif
    if(!valid || !mpfilter_preparing(f)){mpfilter_fail(f);return FALSE;}
    for(unsigned j=0;j<mpc_batch.completed;++j) {
        const MpCountryCaption *caption=&mpc_batch.caption[j];
        for(unsigned g=1;g<f->group_count;++g)if(mpfilter_matches(&f->group[g],&caption->geography)) {
            const WCHAR *name=f->group[g].kind==MPFILTER_CONTINENT?caption->continent_name:caption->subcontinent_name;
            memcpy(f->group[g].name,name,sizeof(f->group[g].name));f->group[g].label_ready=TRUE;
        }
    }
    f->label_cursor+=mpc_batch.completed;
    if(f->label_cursor==f->representative_count){f->phase=MPFILTER_PHASE_VERIFY;f->cursor=0;}
    return TRUE;
}
static BOOL mpfilter_group_current_plain(const MpCountryFilter *f,const MapDocument *doc,unsigned group) {
    if(!mpfilter_ready(f) || group>=f->group_count || !mpfilter_header(f,doc) ||
       !f->group[group].label_ready || !mpfilter_text(f->group[group].name))return FALSE;
    if(f->group[group].kind==MPFILTER_ALL)return TRUE;
    unsigned rep=f->group[group].representative;
    return rep<(unsigned)f->source->count && mp_country_member_current(doc,f->source,rep) &&
        mp_country_geography_current(&f->source->country[rep],&f->geography[rep]) &&
        mpfilter_matches(&f->group[group],&f->geography[rep]) && mpfilter_header(f,doc);
}
static BOOL mpfilter_group_info(const MpCountryFilter *f,const MapDocument *doc,unsigned group,MpCountryFilterGroup *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
    BOOL valid=FALSE;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL provisional=FALSE;
    __try {provisional=mpfilter_group_current_plain(f,doc,group);} __finally {valid=rds_finish(scope,provisional);}
#else
    valid=mpfilter_group_current_plain(f,doc,group);
#endif
    if(!valid || !mpfilter_environment() || generation!=InterlockedCompareExchange(&pause_generation,0,0))return FALSE;
    *out=f->group[group];return TRUE;
}
static BOOL mpfilter_group_format(const MpCountryFilter *f,const MapDocument *doc,unsigned group,WCHAR *out,unsigned cap) {
    if(!out || cap<2u)return FALSE;out[0]=0;MpCountryFilterGroup p={0};
    if(!mpfilter_group_info(f,doc,group,&p))return FALSE;
    int n=swprintf(out,cap,L"%ls. Liczba krajów: %u.%ls",p.name,p.country_count,
        group==f->selected?L" Wybrany filtr.":L"");
    if(n<=0 || n>=(int)cap){out[0]=0;return FALSE;}return TRUE;
}
static BOOL mpfilter_selected_label(const MpCountryFilter *f,const MapDocument *doc,WCHAR *out,unsigned cap) {
    if(!out || cap<2u)return FALSE;out[0]=0;
    if(!f || !f->selected){const WCHAR *all=L"Wszystkie kraje";if(wcslen(all)>=cap)return FALSE;wcscpy(out,all);return TRUE;}
    MpCountryFilterGroup p={0};if(!mpfilter_group_info(f,doc,f->selected,&p) || wcslen(p.name)>=cap)return FALSE;
    wcscpy(out,p.name);return TRUE;
}
static unsigned mpfilter_view_count(const MpCountryFilter *f,const MpCountrySource *source) {
    if(!source || !source->loaded || source->count<0 || (unsigned)source->count>MP_COUNTRY_LIMIT)return 0;
    return !f || !f->selected?(unsigned)source->count:mpfilter_ready(f) && mpfilter_source_same(f,source)?f->visible_count:0;
}
static BOOL mpfilter_source_index(const MpCountryFilter *f,const MpCountrySource *source,unsigned ordinal,unsigned *native) {
    if(!native)return FALSE;*native=UINT32_MAX;unsigned count=mpfilter_view_count(f,source);
    if(ordinal>=count)return FALSE;unsigned i=f && f->selected?f->native_indices[ordinal]:ordinal;
    if(i>=(unsigned)source->count)return FALSE;*native=i;return TRUE;
}
static BOOL mpfilter_ordinal(const MpCountryFilter *f,const MpCountrySource *source,unsigned native,unsigned *ordinal) {
    if(!ordinal)return FALSE;*ordinal=UINT32_MAX;unsigned count=mpfilter_view_count(f,source);
    if(native>=(source && source->count>=0?(unsigned)source->count:0u))return FALSE;
    if(!f || !f->selected){*ordinal=native;return native<count;}
    for(unsigned i=0;i<count;++i)if(f->native_indices[i]==native){*ordinal=i;return TRUE;}return FALSE;
}
static BOOL mpfilter_view_current(const MpCountryFilter *f,const MapDocument *doc,const MpCountrySource *source) {
    if(!mpfilter_environment() || !source || !source->loaded || !mp_country_source_header_current(doc,source))return FALSE;
    if(!f || !f->selected)return TRUE; /* ALL survives an unusable geo cache. */
    MpCountryFilterGroup p={0};return mpfilter_source_same(f,source) && mpfilter_group_info(f,doc,f->selected,&p);
}
static BOOL mpfilter_sourceindex_current(const MpCountryFilter *f,const MapDocument *doc,const MpCountrySource *source,unsigned native) {
    unsigned ordinal=0;
    if(!mpfilter_view_current(f,doc,source) || !mpfilter_ordinal(f,source,native,&ordinal) ||
       !mp_country_member_current(doc,source,native))return FALSE;
    if(!f || f->selected==0u)return TRUE; /* ALL never reads geography. */
    return !memcmp(&f->source->country[native],&source->country[native],sizeof(MpCountryMember)) &&
        mp_country_geography_current(&source->country[native],&f->geography[native]) &&
        mpfilter_matches(&f->group[f->selected],&f->geography[native]) && mpc_locale_current(&f->locale);
}
static BOOL mpfilter_move(const MpCountryFilter *f,const MpCountrySource *source,unsigned native,int action,unsigned *next) {
    if(!next)return FALSE;*next=UINT32_MAX;unsigned count=mpfilter_view_count(f,source),ordinal=0;
    if(!count)return FALSE;
    if(action==NAV_FIRST)ordinal=0;
    else if(action==NAV_LAST)ordinal=count-1u;
    else if(!mpfilter_ordinal(f,source,native,&ordinal))return FALSE;
    else if(action==NAV_PREVIOUS){if(ordinal)--ordinal;}
    else if(action==NAV_NEXT){if(ordinal+1u<count)++ordinal;}
    else return FALSE;
    return mpfilter_source_index(f,source,ordinal,next);
}
static BOOL mpfilter_family(const MpCountrySource *a,const MpCountrySource *b) {
    if(!a || !b || !a->loaded || !b->loaded || a->count!=b->count || b->count<0 ||
       (unsigned)b->count>MP_COUNTRY_LIMIT)return FALSE;
    MpCountrySourceHeader x={0},y={0};memcpy(&x,a,sizeof(x));memcpy(&y,b,sizeof(y));
    x.array=y.array=0;x.allocator=y.allocator=0;x.capacity_metadata=y.capacity_metadata=0;
    return !memcmp(&x,&y,sizeof(x));
}
static unsigned mpfilter_projection(const MpCountryFilterGroup *group,const MpCountryGeography *geo,unsigned count,unsigned *out) {
    unsigned visible=0;for(unsigned i=0;i<count;++i)if(mpfilter_matches(group,&geo[i]))out[visible++]=i;return visible;
}
/* Pure synchronous ACK helper, OUTSIDE the sort reader's scope. Every row is
 * re-proved in independent bounded scopes, then the full geography is checked
 * again before commit. Caller checks the original sort deadline before/after.
 * Labels/criterion survive only an identical full member+geography set/locale;
 * an unknown changed group never silently becomes ALL. */
static BOOL mpfilter_rebase(MpCountryFilter *f,const MapDocument *doc,const MpCountrySource *source,DWORD deadline) {
    if(!mpfilter_ready(f) || !mpfilter_family(f->source,source) || !mpfilter_environment() ||
       (LONG)(GetTickCount()-deadline)>=0){mpfilter_fail(f);return FALSE;}
    LONG generation=InterlockedCompareExchange(&pause_generation,0,0);BOOL valid=FALSE;
    MpCountryGeography *next=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*next)*MP_COUNTRY_LIMIT);
    unsigned *projection=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*projection)*MP_COUNTRY_LIMIT);
    unsigned representative[MPFILTER_GROUP_LIMIT]={0};
    if(!next || !projection)goto done;
    if(!mp_country_source_header_current(doc,source) || !mpc_locale_current(&f->locale))goto done;
    for(unsigned i=0;i<(unsigned)source->count;++i) {
        unsigned matches=0;
        for(unsigned j=0;j<(unsigned)f->source->count;++j)
            if(!memcmp(&source->country[i],&f->source->country[j],sizeof(MpCountryMember))){next[i]=f->geography[j];++matches;}
        if(matches!=1u)goto done;
    }
    for(unsigned pass=0;pass<2u;++pass)for(unsigned i=0;i<(unsigned)source->count;i+=MPC_BATCH_LIMIT) {
        unsigned count=(unsigned)source->count-i;if(count>MPC_BATCH_LIMIT)count=MPC_BATCH_LIMIT;
        if(!mpfilter_chunk(f,doc,source,next,i,count,NULL,deadline) || !mpfilter_environment() ||
           generation!=InterlockedCompareExchange(&pause_generation,0,0))goto done;
    }
    for(unsigned g=0;g<f->group_count;++g) {
        representative[g]=UINT32_MAX;if(!g)continue;
        for(unsigned i=0;i<(unsigned)source->count;++i)if(mpfilter_matches(&f->group[g],&next[i])){representative[g]=i;break;}
        if(representative[g]==UINT32_MAX)goto done;
    }
    if(!mp_country_source_header_current(doc,source) || !mpc_locale_current(&f->locale) ||
       !mpfilter_environment() || generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       (LONG)(GetTickCount()-deadline)>=0)goto done;
    unsigned visible=mpfilter_projection(&f->group[f->selected],next,(unsigned)source->count,projection);
    *f->source=*source;memcpy(f->geography,next,sizeof(*next)*MP_COUNTRY_LIMIT);
    memcpy(f->native_indices,projection,sizeof(*projection)*MP_COUNTRY_LIMIT);f->visible_count=visible;
    for(unsigned g=0;g<f->group_count;++g)f->group[g].representative=representative[g];valid=TRUE;
done:
    if(next){SecureZeroMemory(next,sizeof(*next)*MP_COUNTRY_LIMIT);HeapFree(GetProcessHeap(),0,next);}
    if(projection){SecureZeroMemory(projection,sizeof(*projection)*MP_COUNTRY_LIMIT);HeapFree(GetProcessHeap(),0,projection);}
    if(!valid)mpfilter_fail(f);return valid;
}
static BOOL mpfilter_apply(MpCountryFilter *f,const MapDocument *doc,const MpCountrySource *source,unsigned group,unsigned *native_focus) {
    DWORD deadline=GetTickCount()+MPFILTER_PREPARE_MS;
    if(!native_focus || !f || f->pending || !source || !source->loaded || source->count<0 ||
       (unsigned)source->count>MP_COUNTRY_LIMIT)return FALSE;
    if(!group) {
        LONG generation=InterlockedCompareExchange(&pause_generation,0,0);
        if(!mpfilter_environment() || !mp_country_source_header_current(doc,source) ||
           !mpc_locale_current(&f->locale))return FALSE;
        unsigned focus=*native_focus<(unsigned)source->count?*native_focus:0u;
        if(source->count && !mp_country_member_current(doc,source,focus))return FALSE;
        if(!mp_country_source_header_current(doc,source) || !mpc_locale_current(&f->locale) ||
           !mpfilter_environment() || generation!=InterlockedCompareExchange(&pause_generation,0,0))return FALSE;
        f->selected=0;mpfilter_fail(f);f->visible_count=(unsigned)source->count;
        *native_focus=source->count?focus:UINT32_MAX;return TRUE;
    }
    if(!mpfilter_ready(f) || group>=f->group_count)return FALSE;
    MpCountryFilterGroup item={0};
    if(!mpfilter_group_info(f,doc,group,&item) || !mpfilter_rebase(f,doc,source,deadline))return FALSE;
    unsigned visible=mpfilter_projection(&f->group[group],f->geography,(unsigned)f->source->count,f->native_indices);
    BOOL retained=FALSE;for(unsigned i=0;i<visible;++i)if(f->native_indices[i]==*native_focus){retained=TRUE;break;}
    if(!retained)*native_focus=visible?f->native_indices[0]:UINT32_MAX;
    f->selected=group;f->visible_count=visible;return TRUE;
}
#endif
