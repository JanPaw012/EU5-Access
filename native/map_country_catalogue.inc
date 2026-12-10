#ifndef EU5ACCESS_MAP_COUNTRY_CATALOGUE
#define EU5ACCESS_MAP_COUNTRY_CATALOGUE
/* A bounded read-only job on the game's HWND thread. The static mailbox
 * remains resident with the pinned Core: clearing a view cannot free data
 * underneath an executing hook. Only the worker prepares it while the common
 * transport is idle; outputs are consumed only after its completed result.
 * No country selection, input injection or campaign action is performed. */
#define MPC_BATCH_LIMIT 16u
enum { MPC_READ_FULL=0,MPC_READ_GROUPS=1,MPC_READ_COUNTRIES=2,MPC_READ_FLAT=3 };
/* Numeric diagnostics only. Each marker precedes its original guard and
 * retains the first failing gate; no additional state/native read is made. */
enum {
    MPC_READ_STAGE_NONE=0,MPC_READ_STAGE_REQUEST,MPC_READ_STAGE_ACTION,
    MPC_READ_STAGE_SERIAL,MPC_READ_STAGE_COUNT,MPC_READ_STAGE_LIMIT,
    MPC_READ_STAGE_FIRST,MPC_READ_STAGE_RANGE,MPC_READ_STAGE_REQUEST_MATCH,
    MPC_READ_STAGE_SURFACE,MPC_READ_STAGE_HEADER,
    MPC_READ_STAGE_GENERATION,MPC_READ_STAGE_PAUSED,MPC_READ_STAGE_MODIFIERS,
    MPC_READ_STAGE_WINDOW,MPC_READ_STAGE_MEMBER,MPC_READ_STAGE_GEOGRAPHY,
    MPC_READ_STAGE_COUNTRY_NAME,MPC_READ_STAGE_CONTINENT_NAME,MPC_READ_STAGE_SUBCONTINENT_NAME,
    MPC_READ_STAGE_GEOGRAPHY_CURRENT,MPC_READ_STAGE_MEMBER_CURRENT,
    MPC_READ_STAGE_FINAL_HEADER,MPC_READ_STAGE_FINAL_GENERATION,
    MPC_READ_STAGE_FINAL_PAUSED,MPC_READ_STAGE_FINAL_WINDOW,MPC_READ_STAGE_COMPLETE,
    MPC_READ_STAGE_MODE,MPC_READ_STAGE_INDEX,MPC_READ_STAGE_LOCALE,
    MPC_READ_STAGE_EXPECTED_GEOGRAPHY,MPC_READ_STAGE_FINAL_LOCALE,MPC_READ_STAGE_FINAL_SURFACE
};
typedef struct MpCountryCaption {
    MpCountryGeography geography;
    WCHAR name[MPCT_NAME_CAP],continent_name[MPCT_NAME_CAP],subcontinent_name[MPCT_NAME_CAP];
} MpCountryCaption;
typedef struct MpCountryReadBatch {
    MapDocument document;
    MpCountrySourceHeader header;
    MpCountryMember member[MPC_BATCH_LIMIT];
    MpCountryCaption caption[MPC_BATCH_LIMIT];
    ULONG_PTR serial;
    unsigned first,count,completed;
    BOOL ready;
    /* Last attempted name kind; MPC_NAME_COUNT means no formatter attempted. */
    unsigned stage,name_kind;
    unsigned mode,index[MPC_BATCH_LIMIT];
    MpCountryGeography expected_geography[MPC_BATCH_LIMIT];
    MpCountryLocaleIdentity locale;
} MpCountryReadBatch;
static MpCountryReadBatch mpc_batch;
static ULONG_PTR mpc_serial;
static BOOL mpc_header_matches(const MapDocument *doc,const MpCountrySourceHeader *expected) {
    MpCountrySourceHeader now={0};
    return expected && mp_country_source_header_read(doc,&now) && !memcmp(&now,expected,sizeof(now));
}
static BOOL mpc_member_matches(const MpCountrySourceHeader *header,unsigned index,const MpCountryMember *expected) {
    MpCountryMember now={0};
    return expected && mp_country_member_read(header,index,&now) && !memcmp(&now,expected,sizeof(now));
}
/* Reuse tylko w jednym synchronicznym wywołaniu aktora. completed jest
 * zerowane po bramkach wejścia; nieukończony wiersz nigdy nie jest źródłem.
 * Bieżąca geografia/member są nadal odczytywane i sprawdzane przed i po
 * nazwach. Nie zachowujemy tego cache między żądaniami ani sesjami. */
static BOOL mpc_geography_name(unsigned kind,const MpCountryGeography *geography,
                               WCHAR out[MPCT_NAME_CAP]) {
    if(!geography || !out || !geography->known ||
       (kind!=MPC_NAME_CONTINENT && kind!=MPC_NAME_SUBCONTINENT)) return FALSE;
    for(unsigned j=0;j<mpc_batch.completed;++j) {
        const MpCountryCaption *previous=&mpc_batch.caption[j];
        const MpCountryGeography *g=&previous->geography;
        if(!g->known || g->database!=geography->database || g->array!=geography->array ||
           g->location_count!=geography->location_count) continue;
        const WCHAR *name=NULL;
        if(kind==MPC_NAME_CONTINENT && g->continent==geography->continent &&
           g->continent_vtable==geography->continent_vtable) name=previous->continent_name;
        else if(kind==MPC_NAME_SUBCONTINENT && g->subcontinent==geography->subcontinent &&
                g->subcontinent_vtable==geography->subcontinent_vtable &&
                g->continent==geography->continent && g->continent_vtable==geography->continent_vtable)
            name=previous->subcontinent_name;
        if(name && name[0]) {memcpy(out,name,sizeof(previous->continent_name));return TRUE;}
    }
    mpc_batch.name_kind=kind;
    return mp_country_name_hwnd(kind,kind==MPC_NAME_CONTINENT?geography->continent:geography->subcontinent,out);
}
static int mpc_checked_read(const ActivationRequest *r) {
    mpc_batch.ready=FALSE; /* An early refusal cannot republish an older batch. */
    mpc_batch.name_kind=MPC_NAME_COUNT;
#define MPC_READ_GUARD(marker,condition) (mpc_batch.stage=(marker),(condition))
    if(MPC_READ_GUARD(MPC_READ_STAGE_REQUEST,!r) ||
       MPC_READ_GUARD(MPC_READ_STAGE_ACTION,!r->map_read_action) ||
       MPC_READ_GUARD(MPC_READ_STAGE_SERIAL,r->map_read_serial!=mpc_batch.serial) ||
       MPC_READ_GUARD(MPC_READ_STAGE_COUNT,!mpc_batch.count) ||
       MPC_READ_GUARD(MPC_READ_STAGE_LIMIT,mpc_batch.count>MPC_BATCH_LIMIT) ||
       MPC_READ_GUARD(MPC_READ_STAGE_MODE,mpc_batch.mode>MPC_READ_FLAT || r->map_read_mode!=mpc_batch.mode) ||
       MPC_READ_GUARD(MPC_READ_STAGE_FIRST,mpc_batch.first>=(unsigned)mpc_batch.header.count) ||
       MPC_READ_GUARD(MPC_READ_STAGE_RANGE,mpc_batch.mode==MPC_READ_FULL && mpc_batch.count>(unsigned)mpc_batch.header.count-mpc_batch.first) ||
       MPC_READ_GUARD(MPC_READ_STAGE_REQUEST_MATCH,!mp_request_matches(r,&mpc_batch.document)) ||
       MPC_READ_GUARD(MPC_READ_STAGE_SURFACE,!mp_read_surface_ready(&mpc_batch.document,MP_LIST)) ||
       MPC_READ_GUARD(MPC_READ_STAGE_HEADER,!mpc_header_matches(&mpc_batch.document,&mpc_batch.header)) ||
       MPC_READ_GUARD(MPC_READ_STAGE_LOCALE,mpc_batch.mode!=MPC_READ_FULL && !mpc_locale_hwnd_current(&mpc_batch.locale))) return ACT_STATE_REJECTED;
    DWORD begin=GetTickCount();mpc_batch.ready=FALSE;mpc_batch.completed=0;
    for(unsigned i=0;i<mpc_batch.count;++i) {
        const MpCountryMember *member=&mpc_batch.member[i];
        MpCountryCaption *caption=&mpc_batch.caption[i];
        unsigned index=mpc_batch.index[i];
        if(MPC_READ_GUARD(MPC_READ_STAGE_GENERATION,InterlockedCompareExchange(&pause_generation,0,0)!=r->generation) ||
           MPC_READ_GUARD(MPC_READ_STAGE_PAUSED,InterlockedCompareExchange(&navigation_paused,0,0)) ||
           MPC_READ_GUARD(MPC_READ_STAGE_MODIFIERS,activation_modifiers()) ||
           MPC_READ_GUARD(MPC_READ_STAGE_WINDOW,!activation_window_ready(r->window,r->thread)) ||
           MPC_READ_GUARD(MPC_READ_STAGE_INDEX,index>=(unsigned)mpc_batch.header.count) ||
           MPC_READ_GUARD(MPC_READ_STAGE_LOCALE,mpc_batch.mode!=MPC_READ_FULL && !mpc_locale_hwnd_current(&mpc_batch.locale)) ||
           MPC_READ_GUARD(MPC_READ_STAGE_MEMBER,!mpc_member_matches(&mpc_batch.header,index,member)) ||
           MPC_READ_GUARD(MPC_READ_STAGE_GEOGRAPHY,mpc_batch.mode!=MPC_READ_FLAT &&
               !mp_country_geography_read(member,&caption->geography)) ||
           MPC_READ_GUARD(MPC_READ_STAGE_EXPECTED_GEOGRAPHY,mpc_batch.mode!=MPC_READ_FULL && mpc_batch.mode!=MPC_READ_FLAT &&
               memcmp(&caption->geography,&mpc_batch.expected_geography[i],sizeof(caption->geography))) ||
           MPC_READ_GUARD(MPC_READ_STAGE_COUNTRY_NAME,mpc_batch.mode!=MPC_READ_GROUPS &&
               (mpc_batch.name_kind=MPC_NAME_COUNTRY,!mp_country_name_hwnd(MPC_NAME_COUNTRY,member->pointer,caption->name))))
            return InterlockedCompareExchange(&activation_disabled,0,0)?ACT_FAULT:ACT_STATE_REJECTED;
        if(mpc_batch.mode!=MPC_READ_COUNTRIES && mpc_batch.mode!=MPC_READ_FLAT && caption->geography.known &&
           (MPC_READ_GUARD(MPC_READ_STAGE_CONTINENT_NAME,
                !mpc_geography_name(MPC_NAME_CONTINENT,&caption->geography,caption->continent_name)) ||
            MPC_READ_GUARD(MPC_READ_STAGE_SUBCONTINENT_NAME,
                !mpc_geography_name(MPC_NAME_SUBCONTINENT,&caption->geography,caption->subcontinent_name))))
            return InterlockedCompareExchange(&activation_disabled,0,0)?ACT_FAULT:ACT_STATE_REJECTED;
        if(MPC_READ_GUARD(MPC_READ_STAGE_GEOGRAPHY_CURRENT,mpc_batch.mode!=MPC_READ_FLAT &&
               !mp_country_geography_current(member,&caption->geography)) ||
           MPC_READ_GUARD(MPC_READ_STAGE_MEMBER_CURRENT,!mpc_member_matches(&mpc_batch.header,index,member)) ||
           MPC_READ_GUARD(MPC_READ_STAGE_FINAL_LOCALE,mpc_batch.mode!=MPC_READ_FULL && !mpc_locale_hwnd_current(&mpc_batch.locale))) return ACT_STATE_REJECTED;
        ++mpc_batch.completed;
        /* Yield between countries. A formatter itself cannot be preempted;
         * measured duration belongs in the user trial, not a claimed bound. */
        if(GetTickCount()-begin>=25u) break;
    }
    if(MPC_READ_GUARD(MPC_READ_STAGE_FINAL_SURFACE,!mp_read_surface_ready(&mpc_batch.document,MP_LIST)) ||
       MPC_READ_GUARD(MPC_READ_STAGE_FINAL_HEADER,!mpc_header_matches(&mpc_batch.document,&mpc_batch.header)) ||
       MPC_READ_GUARD(MPC_READ_STAGE_FINAL_GENERATION,InterlockedCompareExchange(&pause_generation,0,0)!=r->generation) ||
       MPC_READ_GUARD(MPC_READ_STAGE_FINAL_PAUSED,InterlockedCompareExchange(&navigation_paused,0,0)) ||
       MPC_READ_GUARD(MPC_READ_STAGE_FINAL_WINDOW,!activation_window_ready(r->window,r->thread)) ||
       MPC_READ_GUARD(MPC_READ_STAGE_FINAL_LOCALE,mpc_batch.mode!=MPC_READ_FULL && !mpc_locale_hwnd_current(&mpc_batch.locale))) return ACT_STATE_REJECTED;
    mpc_batch.ready=TRUE;mpc_batch.stage=MPC_READ_STAGE_COMPLETE;return ACT_MAP_READ;
#undef MPC_READ_GUARD
}
static inline BOOL request_mpc_read(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                             unsigned first,ULONG_PTR *serial) {
    if(!serial || !source || !source->loaded || first>=(unsigned)source->count ||
       ok_activation_pending() || !mp_country_source_header_current(doc,source) ||
       !mp_read_surface_ready(doc,MP_LIST)) return FALSE;
    SecureZeroMemory(&mpc_batch,sizeof(mpc_batch));mpc_batch.document=*doc;
    mpc_batch.name_kind=MPC_NAME_COUNT;
    memcpy(&mpc_batch.header,source,sizeof(mpc_batch.header));mpc_batch.first=first;
    mpc_batch.count=(unsigned)source->count-first;
    if(mpc_batch.count>MPC_BATCH_LIMIT) mpc_batch.count=MPC_BATCH_LIMIT;
    for(unsigned i=0;i<mpc_batch.count;++i) {
        mpc_batch.index[i]=first+i;mpc_batch.member[i]=source->country[first+i];
    }
    mpc_batch.serial=++mpc_serial;if(!mpc_batch.serial) mpc_batch.serial=++mpc_serial;
    ActivationRequest r={0};const NgLobbyProof *p=&doc->layout.proof;
    r.map_action=TRUE;r.map_read_action=TRUE;r.map_kind=MP_LIST;r.map_read_serial=mpc_batch.serial;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=doc->layout.back;r.map_tab=doc->layout.tab;r.entry_id=107u;
    r.map_list=doc->layout.list;r.map_game_lobby=doc->vars.model;
    wcscpy(r.label,L"Odczyt nazw krajów");
    if(!post_activation(self,&r,GetTickCount())) return FALSE;
    *serial=mpc_batch.serial;return TRUE;
}
/* Indices/expected geography/locale are immutable value copies in the static
 * mailbox. No worker heap pointer crosses into the HWND hook. */
static BOOL request_mpc_read_indices(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                                    unsigned mode,const unsigned *indices,const MpCountryGeography *expected,
                                    unsigned count,const MpCountryLocaleIdentity *locale,ULONG_PTR *serial) {
    if(!serial || !source || !source->loaded || !indices || !expected || !locale ||
       (mode!=MPC_READ_GROUPS && mode!=MPC_READ_COUNTRIES) || !count || count>MPC_BATCH_LIMIT ||
       ok_activation_pending() || !mp_country_source_header_current(doc,source) ||
       !mp_read_surface_ready(doc,MP_LIST) || !mpc_locale_current(locale)) return FALSE;
    for(unsigned i=0;i<count;++i) {
        if(indices[i]>=(unsigned)source->count) return FALSE;
        for(unsigned j=0;j<i;++j) if(indices[i]==indices[j]) return FALSE;
    }
    SecureZeroMemory(&mpc_batch,sizeof(mpc_batch));mpc_batch.document=*doc;
    mpc_batch.name_kind=MPC_NAME_COUNT;mpc_batch.mode=mode;mpc_batch.locale=*locale;
    memcpy(&mpc_batch.header,source,sizeof(mpc_batch.header));
    mpc_batch.first=indices[0];mpc_batch.count=count;
    for(unsigned i=0;i<count;++i) {
        mpc_batch.index[i]=indices[i];mpc_batch.member[i]=source->country[indices[i]];
        mpc_batch.expected_geography[i]=expected[i];
    }
    mpc_batch.serial=++mpc_serial;if(!mpc_batch.serial) mpc_batch.serial=++mpc_serial;
    ActivationRequest r={0};const NgLobbyProof *p=&doc->layout.proof;
    r.map_action=TRUE;r.map_read_action=TRUE;r.map_kind=MP_LIST;
    r.map_read_serial=mpc_batch.serial;r.map_read_mode=mode;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=doc->layout.back;r.map_tab=doc->layout.tab;r.entry_id=107u;
    r.map_list=doc->layout.list;r.map_game_lobby=doc->vars.model;
    wcscpy(r.label,mode==MPC_READ_GROUPS?L"Odczyt nazw grup krajów":L"Odczyt nazw krajów wybranej podgrupy");
    if(!post_activation(self,&r,GetTickCount())) return FALSE;
    *serial=mpc_batch.serial;return TRUE;
}
/* A separate read variant for one requested flat block. It shares all
 * source/member/fullref/locale/HWND guards and formatter ownership with the
 * tree actor; only geography and its unrelated group names are omitted.
 * Inputs remain immutable value copies in the same resident mailbox.
 */
static inline BOOL request_mpc_read_flat(HMODULE self,const MapDocument *doc,const MpCountrySource *source,
                                 unsigned first,unsigned count,const MpCountryLocaleIdentity *locale,
                                 ULONG_PTR *serial) {
    if(!serial) return FALSE;
    *serial=0;
    if(!source || !source->loaded || source->count<0 || (unsigned)source->count>MP_COUNTRY_LIMIT ||
       !locale || !count || count>MPC_BATCH_LIMIT || first>=(unsigned)source->count ||
       count>(unsigned)source->count-first || first/MPC_BATCH_LIMIT!=(first+count-1u)/MPC_BATCH_LIMIT ||
       ok_activation_pending() || !mp_country_source_header_current(doc,source) ||
       !mp_read_surface_ready(doc,MP_LIST) || !mpc_locale_current(locale)) return FALSE;
    SecureZeroMemory(&mpc_batch,sizeof(mpc_batch));mpc_batch.document=*doc;
    mpc_batch.name_kind=MPC_NAME_COUNT;mpc_batch.mode=MPC_READ_FLAT;mpc_batch.locale=*locale;
    memcpy(&mpc_batch.header,source,sizeof(mpc_batch.header));
    mpc_batch.first=first;mpc_batch.count=count;
    for(unsigned i=0;i<count;++i) {
        mpc_batch.index[i]=first+i;mpc_batch.member[i]=source->country[first+i];
    }
    mpc_batch.serial=++mpc_serial;if(!mpc_batch.serial) mpc_batch.serial=++mpc_serial;
    ActivationRequest r={0};const NgLobbyProof *p=&doc->layout.proof;
    r.map_action=TRUE;r.map_read_action=TRUE;r.map_kind=MP_LIST;
    r.map_read_serial=mpc_batch.serial;r.map_read_mode=MPC_READ_FLAT;
    r.map_owner=p->owner;r.map_model=p->model;r.map_handler=p->session.handler;
    r.map_layer=p->layer;r.map_root=p->root;r.map_context=p->context;
    r.map_back=doc->layout.back;r.map_tab=doc->layout.tab;r.entry_id=107u;
    r.map_list=doc->layout.list;r.map_game_lobby=doc->vars.model;
    wcscpy(r.label,L"Odczyt nazw krajów");
    if(!post_activation(self,&r,GetTickCount())) return FALSE;
    *serial=mpc_batch.serial;return TRUE;
}
#endif
