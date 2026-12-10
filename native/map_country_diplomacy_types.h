#ifndef EU5ACCESS_MAP_COUNTRY_DIPLOMACY_TYPES
#define EU5ACCESS_MAP_COUNTRY_DIPLOMACY_TYPES
/* Included after MpCountryPanelNode. Entirely by-value: game addresses are
 * retained identities, never pointers into a worker-owned allocation. The
 * surrounding panel owns the complete cached physical path as well. */
#define MPD_CATEGORY_LIMIT 64u
#define MPD_MEMBER_LIMIT 4096u
enum {MPD_ORGANIZATION=1u,MPD_CATEGORY,MPD_RELATION};
typedef struct MpdRecordProof {
    uintptr_t widget,data,record,descriptor,getter,representation,model;
    LoadGameVector records;
    uint64_t resolution_stamp;
    uint32_t type,fullref;
    unsigned char tag,supplied;
    unsigned hops;
} MpdRecordProof;
typedef struct MpdItemProof {
    MpCountryPanelNode path[MPP_DEPTH_LIMIT]; /* carrier first, page last */
    unsigned path_count,source_node,category_node;
    unsigned role,category_index,position,category_member_index,member_index;
    uintptr_t lobby,category_model,model,plain,definition;
    LoadGameVector categories,relations,organizations;
    MpdRecordProof category_record,record;
    uintptr_t database,database_array,sentinel;
    uint32_t type[4],database_count;
    BOOL loaded;
} MpdItemProof;
#endif
