#ifndef EU5ACCESS_MAP_COUNTRY_FLAT
#define EU5ACCESS_MAP_COUNTRY_FLAT
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
#define MPCF_OPEN_WORKER_SCOPED 1u
#else
#define MPCF_OPEN_WORKER_SCOPED 0u
#endif
/* Flat presentation data for the actual AccessLobbyCountryList.GetCountries
 * source. The source reader preserves its array order. No geography, local
 * comparator, database order or eager native-name enumeration is used.
 * Callers still own the input/focus lease and drain the common transport.
 * The mailbox owns value copies, never any pointer into these heap buffers.
 */
typedef struct MpCountryFlatName {
    WCHAR text[MPCT_NAME_CAP];
    BOOL ready;
} MpCountryFlatName;
typedef struct MpCountryFlat {
    MpCountrySource *source;
    MpCountryFlatName *name;
    MpCountryLocaleIdentity locale;
    ULONG_PTR serial;
    unsigned count,request_first,request_count;
    BOOL loaded,pending;
} MpCountryFlat;

static void mpcf_clear(MpCountryFlat *flat) {
    if(!flat) return;
    if(flat->source) {
        SecureZeroMemory(flat->source,sizeof(*flat->source));
        HeapFree(GetProcessHeap(),0,flat->source);
    }
    if(flat->name) {
        SecureZeroMemory(flat->name,sizeof(*flat->name)*MP_COUNTRY_LIMIT);
        HeapFree(GetProcessHeap(),0,flat->name);
    }
    ZeroMemory(flat,sizeof(*flat));
}
static BOOL mpcf_open_plain(MpCountryFlat *flat,const MapDocument *doc) {
    if(!flat || flat->pending) return FALSE;
    mpcf_clear(flat);
    flat->source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*flat->source));
    flat->name=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*flat->name)*MP_COUNTRY_LIMIT);
    if(!flat->source || !flat->name || !mp_country_source_load(doc,flat->source) ||
       flat->source->count<0 || (unsigned)flat->source->count>MP_COUNTRY_LIMIT ||
       !mpc_locale_read(&flat->locale) ||
       !mp_country_source_header_current(doc,flat->source) || !mpc_locale_current(&flat->locale)) {
        mpcf_clear(flat);return FALSE;
    }
    flat->count=(unsigned)flat->source->count;flat->loaded=TRUE;return TRUE;
}
/* Pure source/locale reads only. An existing outer owner (e.g. the bounded
 * diagnostic analogy) receives a provisional value and alone finalizes it.
 * A worker-owned scope checks every dependency twice before publishing.
 * Capacity is the sole reason for a fresh full unscoped read; no partial
 * source, member, locale or name buffer survives that failed attempt.
 */
static BOOL mpcf_open(MpCountryFlat *flat,const MapDocument *doc) {
    if(!flat || flat->pending)return FALSE;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    if(rds_current)return mpcf_open_plain(flat,doc);
    RdsScope *scope=rds_begin();BOOL valid=FALSE,checked=FALSE;
    if(!scope){mpcf_clear(flat);return FALSE;}
    __try {valid=mpcf_open_plain(flat,doc);}
    __finally {checked=rds_finish(scope,valid);}
    if(checked)return TRUE;
    mpcf_clear(flat);
    return rds_last.reason==2u?mpcf_open_plain(flat,doc):FALSE;
#else
    return mpcf_open_plain(flat,doc);
#endif
}
/* A narrow check includes exact pointer/primary/secondary/full DWORD ref at
 * this source index. An in-place native reorder cannot authorize the old
 * name at a moved index merely because its array header stayed unchanged.
 */
static BOOL mpcf_position_current(const MpCountryFlat *flat,const MapDocument *doc,unsigned index) {
    return flat && flat->loaded && flat->source && flat->name &&
        flat->source->loaded && flat->source->count>=0 &&
        flat->count==(unsigned)flat->source->count && flat->count<=MP_COUNTRY_LIMIT &&
        index<flat->count && mpc_locale_current(&flat->locale) &&
        mp_country_member_current(doc,flat->source,index) && mpc_locale_current(&flat->locale);
}
static const WCHAR *mpcf_name(const MpCountryFlat *flat,const MapDocument *doc,unsigned index) {
    if(!mpcf_position_current(flat,doc,index) || !flat->name[index].ready) return NULL;
    const WCHAR *text=flat->name[index].text;
    for(unsigned i=0;i<MPCT_NAME_CAP;++i) if(!text[i]) return i?text:NULL;
    return NULL;
}
static BOOL mpcf_member(const MpCountryFlat *flat,const MapDocument *doc,unsigned index,MpCountryMember *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mpcf_position_current(flat,doc,index)) return FALSE;
    *out=flat->source->country[index];return TRUE;
}
/* Only the requested index's block, at most sixteen entries. Completed
 * prefixes survive a cooperative HWND yield; no idle routine advances to
 * another block or formats another name. Ready rows are not formatted again.
 */
static BOOL mpcf_request_names(MpCountryFlat *flat,HMODULE self,const MapDocument *doc,
                               unsigned index,ULONG_PTR *serial) {
    if(!serial || !flat || flat->pending) return FALSE;
    *serial=0;
    if(!mpcf_position_current(flat,doc,index) || flat->name[index].ready)
        return FALSE;
    unsigned first=index-index%MPC_BATCH_LIMIT,end=first+MPC_BATCH_LIMIT;
    if(end>flat->count) end=flat->count;
    while(first<end && flat->name[first].ready) ++first;
    unsigned count=0;
    while(first+count<end && !flat->name[first+count].ready) ++count;
    ULONG_PTR request_serial=0;
    if(!count || !request_mpc_read_flat(self,doc,flat->source,first,count,&flat->locale,&request_serial))
        return FALSE;
    flat->serial=request_serial;flat->request_first=first;flat->request_count=count;
    flat->pending=TRUE;*serial=request_serial;return TRUE;
}
/* The controller calls this only for the completed common transport result.
 * A foreign serial does not consume this view's pending operation. On a
 * matching failure no returned prefix is published; old captions are still
 * subject to fresh source/member/locale proof whenever they are requested.
 */
static BOOL mpcf_names_result(MpCountryFlat *flat,const MapDocument *doc,ULONG_PTR serial,int code) {
    if(!flat || !flat->pending || serial!=flat->serial) return FALSE;
    flat->pending=FALSE;
    if(!flat->loaded || !flat->source || !flat->name || !flat->source->loaded ||
       flat->source->count<0 || flat->count!=(unsigned)flat->source->count ||
       flat->count>MP_COUNTRY_LIMIT || code!=ACT_MAP_READ ||
       !mpc_batch.ready || mpc_batch.serial!=serial || mpc_batch.mode!=MPC_READ_FLAT ||
       !flat->request_count || flat->request_count>MPC_BATCH_LIMIT ||
       flat->request_first>=flat->count || flat->request_count>flat->count-flat->request_first ||
       mpc_batch.first!=flat->request_first || mpc_batch.count!=flat->request_count ||
       !mpc_batch.completed || mpc_batch.completed>mpc_batch.count ||
       memcmp(flat->source,&mpc_batch.header,sizeof(mpc_batch.header)) ||
       memcmp(&flat->locale,&mpc_batch.locale,sizeof(flat->locale)) ||
       !mp_country_source_header_current(doc,flat->source) || !mpc_locale_current(&flat->locale))
        return FALSE;
    for(unsigned i=0;i<mpc_batch.completed;++i) {
        unsigned index=flat->request_first+i,n=0;
        if(mpc_batch.index[i]!=index ||
           memcmp(&mpc_batch.member[i],&flat->source->country[index],sizeof(MpCountryMember)) ||
           !mp_country_member_current(doc,flat->source,index)) return FALSE;
        while(n<MPCT_NAME_CAP && mpc_batch.caption[i].name[n]) ++n;
        if(!n || n==MPCT_NAME_CAP) return FALSE;
    }
    if(!mp_country_source_header_current(doc,flat->source) || !mpc_locale_current(&flat->locale))
        return FALSE;
    for(unsigned i=0;i<mpc_batch.completed;++i) {
        unsigned index=flat->request_first+i;
        memcpy(flat->name[index].text,mpc_batch.caption[i].name,sizeof(flat->name[index].text));
        flat->name[index].ready=TRUE;
    }
    return TRUE;
}
#endif
