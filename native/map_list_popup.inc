#ifndef EU5ACCESS_MAP_LIST_POPUP
#define EU5ACCESS_MAP_LIST_POPUP
/* Measured native Country-row TEXT tooltip metadata.
 * Sources: map-popup-origin-39928-134367591758204574-5860-20261018-v2;
 * tooltip_engine_root-model-contract-20261008; map-country-ref-ghidra.
 * The supplied candidate/source/cache relationship is not modal ownership.
 * This proves one physical live row and its typed Country DB reference,
 * NOT unique membership in the logical Country source. The MPC consumer
 * independently proves that source and its requested member. No text,
 * native getter/callback, dismissal, focus lease or activation is provided.
 * READ uses this proof directly; the separate MLS precondition must still
 * pass native point picks and the complete button event before any action.
 * The caller keeps all other surface/focus/capture/tool/pause gates and any
 * enclosing read-dependency scope. Only fixed metadata/one DB slot is read.
 */
#define MP_LP_DEPTH_LIMIT 24u
#define MP_LP_PATH_COUNT 14u
#define MP_LP_RECORD_LIMIT 16u
#define MP_LP_CHILD_LIMIT 512u

typedef struct MpListPopupNode {
    uintptr_t address,vtable,parent,context;
    uint32_t flags_raw,alpha[2];
} MpListPopupNode;
typedef struct MpListPopupRecord {
    uint32_t type;
    unsigned char tag,supplied;
} MpListPopupRecord;
typedef struct MpListPopupData {
    uintptr_t data,redirect,country_record,empty_country;
    LoadGameVector records;
    MpListPopupRecord record[MP_LP_RECORD_LIMIT];
    unsigned char initialized;
} MpListPopupData;
typedef struct MpListPopupReference {
    uintptr_t descriptor,getter,database,database_vtable,array,fallback,country,vtable,secondary;
    uint32_t reference,count,fullref;
} MpListPopupReference;
typedef struct MpListPopupStamp {
    MpCountrySourceHeader header;
    uintptr_t context_root,special,window,origin,text_ref,definition,cached,window_supply;
    LoadGameVector popups,modals,special_list,edge_list[MP_LP_PATH_COUNT-1u];
    NgLobbyChildren special_children,edge[MP_LP_PATH_COUNT-1u];
    MpListPopupNode root_node,special_node,window_node,modal_node,path[MP_LP_PATH_COUNT];
    MpListPopupData window_data,data[MP_LP_PATH_COUNT];
    MpListPopupReference reference;
    uint32_t other_counts[3],special_child_flags[MP_LP_CHILD_LIMIT];
    unsigned char explicit_candidate;
} MpListPopupStamp;
/* Immutable identity for the separate Select preparation. A pin is not
 * permission to Clear: its consumer also proves unique logical membership,
 * original request, transport ownership and the full surface on HWND. */
typedef struct MpListPopupPin {
    MpCountrySourceHeader header;
    MpCountryMember member;
    uintptr_t context,special,window,origin,definition,window_data,candidate_array;
} MpListPopupPin;

static BOOL mp_lp_node(uintptr_t at,uintptr_t context,unsigned vt,uint32_t flags,
                        MpListPopupNode *out) {
    MpListPopupNode n={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));n.address=at;
    if(!ld_pointer(at) || at>UINTPTR_MAX-0x118u ||
       !read_exact(at,&n.vtable,8) || n.vtable!=base+vt ||
       !read_exact(at+0xF0u,&n.parent,8) ||
       !read_exact(at+0xE0u,&n.context,8) || n.context!=context ||
       !read_exact(at+0xD8u,&n.flags_raw,4) || (n.flags_raw&0xFFFFFu)!=flags ||
       !read_exact(at+0x110u,n.alpha,8) ||
       n.alpha[0]!=0x3F800000u || n.alpha[1]!=0x3F800000u) return FALSE;
    *out=n;return TRUE;
}
static BOOL mp_lp_children(uintptr_t parent,uintptr_t context,uintptr_t expected,
                            LoadGameVector *vector,NgLobbyChildren *out) {
    LoadGameVector v={0};NgLobbyChildren children={0};
    if(!vector || !out || !ng_lobby_children(parent,expected,&children) ||
       !ld_vector(parent+0xF8u,MP_LP_CHILD_LIMIT,8,&v) ||
       v.array!=children.array || v.count!=(int32_t)children.count) return FALSE;
    for(unsigned i=0;i<children.count;++i) {
        uintptr_t child_context=0;
        if(!read_exact(children.child[i]+0xE0u,&child_context,8) || child_context!=context) return FALSE;
    }
    *vector=v;*out=children;return TRUE;
}
/* Inspect only numeric record metadata. Only the proven Country variants
 * access the union: tag0/non-supplied/null inheritance, or tag2/supplied row.
 * Other record payloads (including tag3 getters) are never dereferenced. */
static BOOL mp_lp_data(uintptr_t widget,uint32_t country_type,BOOL row,
                        uintptr_t redirect,MpListPopupData *out) {
    MpListPopupData d={0};unsigned matches=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!read_exact(widget+0xE8u,&d.data,8) || !ld_pointer(d.data) ||
       d.data>UINTPTR_MAX-0x102u ||
       !read_exact(d.data+0x101u,&d.initialized,1) || d.initialized!=1 ||
       !read_exact(d.data+0xF8u,&d.redirect,8) || d.redirect!=redirect ||
       !ld_vector(d.data+0x90u,MP_LP_RECORD_LIMIT,64,&d.records)) return FALSE;
    for(int32_t i=0;i<d.records.count;++i) {
        uintptr_t at=d.records.array+(uintptr_t)i*64u;
        MpListPopupRecord *r=&d.record[i];
        if(!read_exact(at+0x38u,&r->type,4) ||
           !read_exact(at+0x30u,&r->tag,1) || !read_exact(at+0x3Cu,&r->supplied,1)) return FALSE;
        if(r->type!=country_type) continue;
        if(++matches!=1 || r->tag!=(row?2u:0u) || r->supplied!=(row?1u:0u)) return FALSE;
        d.country_record=at;
        if(!row && (!read_exact(at,&d.empty_country,8) || d.empty_country)) return FALSE;
    }
    if(row && matches!=1) return FALSE;
    *out=d;return TRUE;
}
/* Bounded RPM equivalent of the confirmed inline 393BB60/745470 branch.
 * Reference zero is valid. No native getter or logical-source enumeration. */
static BOOL mp_lp_reference(uintptr_t record,MpListPopupReference *out) {
    MpListPopupReference r={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(record) || record>UINTPTR_MAX-0x40u ||
       !read_exact(record,&r.descriptor,8) || r.descriptor!=base+0x75C47E8u || (r.descriptor&1u) ||
       !read_exact(record+0x28u,&r.getter,8) || r.getter!=base+0x393BB60u ||
       !read_exact(record+8u,&r.reference,4) || r.reference==UINT32_MAX ||
       !read_exact(base+0x83B3E58u,&r.database,8) || !ld_pointer(r.database) ||
       r.database>UINTPTR_MAX-0x40u ||
       !read_exact(r.database,&r.database_vtable,8) || r.database_vtable!=base+0x65E5DF8u ||
       !read_exact(r.database+0x30u,&r.array,8) || !ld_pointer(r.array) ||
       !read_exact(r.database+0x3Cu,&r.count,4) || !r.count || r.count>65536u ||
       (r.reference&0xFFFFFFu)>=r.count || r.array>UINTPTR_MAX-(uintptr_t)r.count*16u ||
       !read_exact(base+0x8354508u,&r.fallback,8) ||
       !read_exact(r.array+(uintptr_t)(r.reference&0xFFFFFFu)*16u+8u,&r.country,8) ||
       !ld_pointer(r.country) || r.country>UINTPTR_MAX-0x14u ||
       r.country==base+0x8354508u || r.country==r.fallback ||
       !read_exact(r.country,&r.vtable,8) || r.vtable!=base+0x65E5DD0u ||
       !read_exact(r.country+8u,&r.secondary,8) || r.secondary!=base+0x65E7AA8u ||
       !read_exact(r.country+0x10u,&r.fullref,4) || r.fullref!=r.reference) return FALSE;
    *out=r;return TRUE;
}
static BOOL mp_lp_roots(const MapDocument *doc,MpListPopupStamp *s) {
    const NgLobbyProof *p=&doc->layout.proof;uintptr_t at=0;
    static const unsigned other_lists[3]={0x2FCu,0x314u,0x2E4u};
    if(!ld_pointer(p->context) || p->context>UINTPTR_MAX-0x318u ||
       !read_exact(p->context+0xD8u,&s->context_root,8) || s->context_root!=p->root ||
       !mp_lp_node(p->root,p->context,WIDGET_VTABLE_RVA,0x4120u,&s->root_node) ||
       s->root_node.parent || !object_name_is(p->root,"_root_") ||
       !read_exact(p->context+0xE0u,&s->special,8) || s->special==p->root ||
       !mp_lp_node(s->special,p->context,WIDGET_VTABLE_RVA,0x4120u,&s->special_node) ||
       s->special_node.parent || !object_name_is(s->special,"_tooltip_root_") ||
       !ld_vector(p->context+0x2C0u,1,8,&s->modals) ||
       memcmp(&s->modals,&p->modals,sizeof(s->modals)) ||
       (uint32_t)s->modals.count!=p->modal_count || p->modal_count>1u) return FALSE;
    /* Unchanged lobby exception: only the measured hidden preparation
     * confirmation is permitted. A visible/new modal is never accepted. */
    if(s->modals.count &&
       (!read_exact(s->modals.array,&at,8) || at!=p->modal ||
        !mp_lp_node(at,p->context,UBER_WIDGET_VTABLE_RVA,0x40B8u,&s->modal_node) ||
        s->modal_node.parent!=p->layer ||
        !object_name_is(at,"JominiMultiplayerEndPreparationConfirmation"))) return FALSE;
    for(unsigned i=0;i<3;++i)
        if(!read_exact(p->context+other_lists[i],&s->other_counts[i],4) || s->other_counts[i]) return FALSE;
    return TRUE;
}
static BOOL mp_lp_sample(const MapDocument *doc,MpListPopupStamp *out) {
    /* Exact observed bottom-content TEXT path. The grid's row population
     * may vary within the existing 512-sibling bound; it is not enumerated
     * as Country objects. A different caption/tooltip family is refused. */
    static const unsigned vt[MP_LP_PATH_COUNT]={TEXT_VTABLE_RVA,TESTER_ROW_VTABLE_RVA,
        UBER_WIDGET_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA,0x630FE00u,UBER_WIDGET_VTABLE_RVA,
        0x630FE00u,UBER_WIDGET_VTABLE_RVA,0x6582C28u,UBER_WIDGET_VTABLE_RVA,
        0x6319C88u,0x630FE00u,0x630FE00u,UBER_WIDGET_VTABLE_RVA};
    static const uint32_t flags[MP_LP_PATH_COUNT]={0x4020u,0x4020u,0x6020u,0x4020u,
        0x4020u,0x4020u,0x4020u,0x4020u,0x4020u,0x4060u,0x4040u,0x4020u,0x4020u,0x4020u};
    static const unsigned parent_count[MP_LP_PATH_COUNT-1u]={6,1,1,2,1,1,2,0,1,4,1,3,1};
    uintptr_t current=0;const NgLobbyProof *p;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || !doc->list_known || !doc->list_visible ||
       !doc->vars.known || !doc->vars.selected || !doc->layout.list ||
       MP_LP_PATH_COUNT>MP_LP_DEPTH_LIMIT ||
       !mp_country_source_header_read(doc,&out->header) || !mp_lp_roots(doc,out)) return FALSE;
    p=&doc->layout.proof;
    if(!ld_vector(p->context+0x1C0u,1,32,&out->popups) ||
       out->popups.count!=1 || out->popups.capacity!=1 ||
       !read_exact(out->popups.array,&out->window,8) ||
       !read_exact(out->popups.array+8u,&out->origin,8) ||
       !read_exact(out->popups.array+0x10u,&out->explicit_candidate,1) || out->explicit_candidate!=1 ||
       out->window==p->root || out->window==out->special || out->origin==out->window ||
       out->origin==p->root || out->origin==out->special ||
       !mp_lp_node(out->window,p->context,UBER_WIDGET_VTABLE_RVA,0x4000u,&out->window_node) ||
       out->window_node.parent!=out->special ||
       !mp_lp_children(out->special,p->context,out->window,&out->special_list,&out->special_children) ||
       !mp_lp_data(out->window,out->header.country_type,FALSE,out->origin,&out->window_data)) return FALSE;
    /* A single candidate record does not hide another special-root child.
     * Keep the same explicit hidden-bit rule as the settings tooltip proof;
     * alpha alone never exempts a foreign visible popup from this surface. */
    for(unsigned i=0;i<out->special_children.count;++i) {
        uintptr_t child=out->special_children.child[i];
        if(!read_exact(child+0xD8u,&out->special_child_flags[i],4) ||
           (child!=out->window && !(out->special_child_flags[i]&0x18u))) return FALSE;
    }
    current=out->origin;
    for(unsigned i=0;i<MP_LP_PATH_COUNT;++i) {
        for(unsigned j=0;j<i;++j) if(out->path[j].address==current) return FALSE;
        if(!mp_lp_node(current,p->context,vt[i],flags[i],&out->path[i]) ||
           !mp_lp_data(current,out->header.country_type,i==7u,0,&out->data[i])) return FALSE;
        /* Only the sampled descendants inherit Country/tag0; the row is
         * supplied/tag2. No nearer or higher supplied Country is admitted. */
        if((i==0u || i==5u || i==7u)!=(out->data[i].country_record!=0)) return FALSE;
        if(i && (!mp_lp_children(current,p->context,out->path[i-1u].address,
                                 &out->edge_list[i-1u],&out->edge[i-1u]) ||
                 (parent_count[i-1u] && out->edge[i-1u].count!=parent_count[i-1u]))) return FALSE;
        current=out->path[i].parent;
    }
    if(out->path[13].address!=doc->layout.list ||
       out->path[13].parent!=doc->layout.path[MPP_LIST_CONTENT].address ||
       out->path[12].address!=out->header.list_box.address ||
       out->data[12].data!=out->header.sort_data ||
       !mp_lp_reference(out->data[7].country_record,&out->reference) ||
       out->origin>UINTPTR_MAX-0x1E0u ||
       !read_exact(out->origin+0x1D0u,&out->text_ref,8) || out->text_ref ||
       !read_exact(out->origin+0x1D8u,&out->definition,8) || !ld_pointer(out->definition) ||
       out->definition>UINTPTR_MAX-0x60u ||
       !read_exact(out->definition+0x58u,&out->cached,8) || out->cached!=out->window ||
       !read_exact(out->window+0xE8u,&out->window_supply,8) ||
       out->window_supply!=out->window_data.data || !mp_document_current(doc)) return FALSE;
    return TRUE;
}
static BOOL mp_list_popup_pin(const MapDocument *doc,MpListPopupPin *out) {
    BOOL ready=FALSE;MpListPopupStamp *sample;
    if(out)ZeroMemory(out,sizeof(*out));
    if(!doc) return FALSE;
    /* Bounded sibling stamps live on the heap, not the hook/worker stack. */
    sample=(MpListPopupStamp *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*sample));
    if(!sample) return FALSE;
    ready=mp_lp_sample(doc,&sample[0]) && mp_lp_sample(doc,&sample[1]) &&
        !memcmp(&sample[0],&sample[1],sizeof(*sample));
    if(ready && out) {
        const MpListPopupStamp *s=&sample[0];
        out->header=s->header;out->context=doc->layout.proof.context;
        out->special=s->special;out->window=s->window;out->origin=s->origin;
        out->definition=s->definition;out->window_data=s->window_data.data;
        out->candidate_array=s->popups.array;
        out->member.pointer=s->reference.country;out->member.vtable=s->reference.vtable;
        out->member.secondary=s->reference.secondary;out->member.fullref=s->reference.fullref;
    }
    HeapFree(GetProcessHeap(),0,sample);return ready;
}
static BOOL mp_list_popup_ready(const MapDocument *doc) {return mp_list_popup_pin(doc,NULL);}
#endif
