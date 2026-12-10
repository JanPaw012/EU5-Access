#ifndef EU5ACCESS_TOOLTIP_MAP_SOURCE_MEMO
#define EU5ACCESS_TOOLTIP_MAP_SOURCE_MEMO
/* Derived read result, never a permission after the boundary. The caller
 * supplies the exact live TLS/RDS epoch and owns an immutable frozen view
 * and all of its private caches until this synchronous pure read returns.
 * Game dependencies of the first COMPLETE double proof remain in RDS and
 * all pass final2. No memo spans a native call, wait, frame or publication. */
typedef struct TtmSourceMemo {
    RdsScope *scope;
    uint64_t epoch,generation;
    const TtmFrozenProof *proof;
    const MapUi *view;
    MapUi *view_copy;
    TteSource source,frozen_source;
    WCHAR label[TT_TITLE_CAPACITY];
    BOOL ready,poisoned;
    uint64_t full_proofs,memo_hits;
} TtmSourceMemo;
static void ttm_source_memo_clear(TtmSourceMemo *memo) {
    if(!memo)return;
    if(memo->view_copy) {
        SecureZeroMemory(memo->view_copy,sizeof(*memo->view_copy));
        HeapFree(GetProcessHeap(),0,memo->view_copy);
    }
    SecureZeroMemory(memo,sizeof(*memo));
}
static BOOL ttm_source_memo_key(const TtmSourceMemo *memo,const TtmFrozenProof *proof,
    const TteSource *expected,uint64_t generation,RdsScope *scope,uint64_t epoch) {
    return memo->scope==scope && memo->epoch==epoch && memo->generation==generation &&
        memo->proof==proof && memo->view==proof->view && memo->view_copy &&
        /* Body/cache fields belong to individual tooltip ancestors. Only
         * this adapter's exact origin/pins identify the frozen map proof. */
        ttm_source_matches(&memo->source,expected) &&
        !memcmp(&memo->frozen_source,&proof->source,sizeof(proof->source)) &&
        !memcmp(memo->label,proof->label,sizeof(memo->label)) &&
        !memcmp(memo->view_copy,proof->view,sizeof(*proof->view));
}
static BOOL ttm_frozen_current_memo(const TtmFrozenProof *proof,const TteSource *expected,
    uint64_t generation,RdsScope *scope,TtmSourceMemo *memo,uint64_t epoch) {
    if(!memo)return ttm_frozen_current_at_scope(proof,expected,generation,scope);
    /* Cheap live/local guards remain on EVERY call, including a hit. The
     * adapter also retains its foreground/pause/generation/transport guards. */
    BOOL current=scope && scope==rds_current && epoch && proof && proof->loaded && proof->view &&
        expected && generation && generation==expected->generation &&
        proof->source.generation==generation && ttm_source_matches(&proof->source,expected) &&
        ttm_idle(proof->view) && own_window_foreground();
    if(memo->poisoned || !current) {ttd_early(memo->poisoned?2u:3u);memo->poisoned=TRUE;return FALSE;}
    if(memo->ready) {
        if(ttm_source_memo_key(memo,proof,expected,generation,scope,epoch)){++memo->memo_hits;ttd_memo();return TRUE;}
        ttd_early(4u);
        memo->poisoned=TRUE;return FALSE; /* No alias/fresh-proof fallback. */
    }
    memo->scope=scope;memo->epoch=epoch;memo->generation=generation;
    memo->proof=proof;memo->view=proof->view;memo->source=*expected;memo->frozen_source=proof->source;
    memcpy(memo->label,proof->label,sizeof(memo->label));
    memo->view_copy=HeapAlloc(GetProcessHeap(),0,sizeof(*memo->view_copy));
    if(!memo->view_copy) {memo->poisoned=TRUE;return FALSE;}
    *memo->view_copy=*proof->view;
    ++memo->full_proofs;
    if(!ttm_frozen_current_at_scope(proof,expected,generation,scope) ||
       !ttm_source_memo_key(memo,proof,expected,generation,scope,epoch)) {
        memo->poisoned=TRUE;return FALSE;
    }
    memo->ready=TRUE;return TRUE; /* Provisional until the owner's final2. */
}
#endif
