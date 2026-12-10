#ifndef EU5ACCESS_MAP_CONTENT
#define EU5ACCESS_MAP_CONTENT
/* Lobby-map entrance only; no country enumeration, native getters/calls or
 * private text. Resource paths: map-access-gui-contract-20261003. Actual
 * path, types/counts and closed list flags: map-access-tree-6848-20261003.
 * ng_lobby_ready supplies the fresh typed handler/model/owner/root proof and
 * rejects an active modal. Both measured path states also require the fresh
 * public GameLobby Vars.HasValue(tab,country_list) equivalent RPM proof.
 * This is a structural state read, not proof from alpha or a label alone.
 */
#define MP_PATH_LIMIT 19u
#define MP_CHILD_LIMIT 18u
#define MP_ITEM_COUNT 3u
enum { MP_INFO,MP_LIST,MP_BACK };
enum {
    MPP_OWNER,MPP_TOP,MPP_TOP_ROW,MPP_LEFT,MPP_LEFT_ROW,MPP_BACK_OUTER,MPP_BACK,
    MPP_RIGHT,MPP_TAB_ROW,MPP_TAB,MPP_TAB_ICON,MPP_TAB_CAPTION,
    MPP_RIGHT_PANEL,MPP_RIGHT_BOX,MPP_LIST_CONTAINER,MPP_LIST_WINDOW,
    MPP_LIST_BODY,MPP_LIST_CONTENT,MPP_LIST
};
typedef struct MpPathNode {
    uintptr_t address,vtable,parent,context,array;
    uintptr_t child[MP_CHILD_LIMIT];
    uint32_t flags,alpha[2],count;
} MpPathNode;
typedef struct MapLayout {
    NgLobbyProof proof;
    uintptr_t back,back_outer,tab,tab_outer,tab_caption,list,list_container;
    MpPathNode path[MP_PATH_LIMIT];
} MapLayout;
#include "map_vars.inc"
typedef struct MapDocument {
    MapLayout layout;
    MpVarsState vars;
    BOOL list_visible,list_known,loaded;
    unsigned count;
} MapDocument;

/* Only child headers and pointer identities are retained. All slots are
 * unique and reciprocally linked, but sibling text/model payloads are not
 * examined. Full 20-bit flags are normalized, padding is not stamped. */
static BOOL mp_path_node(uintptr_t at,uintptr_t parent,uintptr_t context,unsigned vt,
                         unsigned expected,MpPathNode *out) {
    MpPathNode n={0};uintptr_t again[MP_CHILD_LIMIT]={0},array=0;uint32_t count=0,raw=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(expected>MP_CHILD_LIMIT || !ld_pointer(at) || at>UINTPTR_MAX-0x118u ||
       !read_exact(at,&n.vtable,8) || n.vtable!=(uintptr_t)GetModuleHandleW(NULL)+vt ||
       !read_exact(at+0xF0,&n.parent,8) || n.parent!=parent ||
       !read_exact(at+0xE0,&n.context,8) || n.context!=context ||
       !read_exact(at+0xD8,&raw,4) ||
       !read_exact(at+0x110,n.alpha,8) || n.alpha[0]!=0x3F800000u || n.alpha[1]!=0x3F800000u ||
       !read_exact(at+0xF8,&n.array,8) || !read_exact(at+0x104,&n.count,4) || n.count!=expected ||
       (n.count && (!ld_pointer(n.array) || n.array>UINTPTR_MAX-(uintptr_t)n.count*8u ||
        !read_exact(n.array,n.child,(SIZE_T)n.count*8u)))) return FALSE;
    n.address=at;n.flags=raw&0xFFFFFu;
    for(unsigned i=0;i<n.count;++i) {
        uintptr_t owner=0,child_vt=0;
        if(!ld_pointer(n.child[i]) || n.child[i]>UINTPTR_MAX-0xF8u ||
           !read_exact(n.child[i],&child_vt,8) || !child_vt ||
           !read_exact(n.child[i]+0xF0,&owner,8) || owner!=at) return FALSE;
        for(unsigned j=0;j<i;++j) if(n.child[j]==n.child[i]) return FALSE;
    }
    if(!read_exact(at+0xF8,&array,8) || array!=n.array ||
       !read_exact(at+0x104,&count,4) || count!=n.count ||
       (count && (!read_exact(array,again,(SIZE_T)count*8u) ||
        memcmp(again,n.child,(SIZE_T)count*8u)))) return FALSE;
    *out=n;return TRUE;
}
static BOOL mp_path_child(MapLayout *layout,unsigned target,unsigned parent,unsigned slot,
                          unsigned vt,unsigned expected,uint32_t flags) {
    if(!layout || target>=MP_PATH_LIMIT || parent>=target || slot>=layout->path[parent].count ||
       !mp_path_node(layout->path[parent].child[slot],layout->path[parent].address,
                     layout->proof.context,vt,expected,&layout->path[target])) return FALSE;
    return layout->path[target].flags==flags;
}
/* This independent proof deliberately does not look into the list subtree.
 * It permits fresh Back validation when a newly opened list is not yet
 * recognized. Unread list fields stay zero; this is not a list-state sample. */
static BOOL mp_controls_sample(MapLayout *out) {
    MapLayout layout={0};MapLayout *l=&layout;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ng_lobby_ready(&l->proof) ||
       !mp_path_node(l->proof.owner,l->proof.layer,l->proof.context,UBER_WIDGET_VTABLE_RVA,18,&l->path[MPP_OWNER]) ||
       l->path[MPP_OWNER].flags!=0x6020u ||
       !mp_path_child(l,MPP_TOP,MPP_OWNER,14,UBER_WIDGET_VTABLE_RVA,1,0x6000u) ||
       !mp_path_child(l,MPP_TOP_ROW,MPP_TOP,0,TESTER_ROW_VTABLE_RVA,5,0x4020u) ||
       !mp_path_child(l,MPP_LEFT,MPP_TOP_ROW,0,UBER_WIDGET_VTABLE_RVA,1,0x4020u) ||
       !mp_path_child(l,MPP_LEFT_ROW,MPP_LEFT,0,TESTER_ROW_VTABLE_RVA,7,0x4020u) ||
       !mp_path_child(l,MPP_BACK_OUTER,MPP_LEFT_ROW,0,BUTTON_VTABLE_RVA,2,0x4000u) ||
       !mp_path_child(l,MPP_BACK,MPP_BACK_OUTER,0,BUTTON_VTABLE_RVA,0,0x6000u) ||
       !mp_path_child(l,MPP_RIGHT,MPP_TOP_ROW,4,UBER_WIDGET_VTABLE_RVA,1,0x4020u) ||
       !mp_path_child(l,MPP_TAB_ROW,MPP_RIGHT,0,TESTER_ROW_VTABLE_RVA,4,0x4020u) ||
       !mp_path_child(l,MPP_TAB,MPP_TAB_ROW,2,BUTTON_VTABLE_RVA,2,0x4000u) ||
       !mp_path_child(l,MPP_TAB_ICON,MPP_TAB,0,0x657F3A8u,0,0x4020u) ||
       !mp_path_child(l,MPP_TAB_CAPTION,MPP_TAB,1,TEXT_VTABLE_RVA,0,0x4020u)) return FALSE;
    l->back_outer=l->path[MPP_BACK_OUTER].address;l->back=l->path[MPP_BACK].address;
    l->tab_outer=l->tab=l->path[MPP_TAB].address;l->tab_caption=l->path[MPP_TAB_CAPTION].address;
    *out=layout;return TRUE;
}
static BOOL mp_controls_snapshot(MapLayout *out) {
    MapLayout first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mp_controls_sample(&first) || !mp_controls_sample(&second) || memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}
/* Preserve list identities only after proving the complete fresh path. A
 * structurally valid new state may be retained as metadata, but is explicitly
 * unknown. It cannot assign an open/closed state or a toggle ACK. Both
 * controls are authorized by their own fresh typed bindings and surface;
 * a broken list path leaves its fields zero without guessing a panel state. */
static BOOL mp_list_sample(MapLayout *out,BOOL *known,BOOL *visible,const MpVarsState *vars) {
    MapLayout l;
    static const unsigned parent[7]={MPP_OWNER,MPP_RIGHT_PANEL,MPP_RIGHT_BOX,
        MPP_LIST_CONTAINER,MPP_LIST_WINDOW,MPP_LIST_BODY,MPP_LIST_CONTENT};
    static const unsigned slot[7]={1,0,3,0,0,1,0};
    static const unsigned count[7]={1,4,1,2,3,1,1};
    static const unsigned vt[7]={UBER_WIDGET_VTABLE_RVA,0x630FE00u,0x630FE00u,
        UBER_WIDGET_VTABLE_RVA,0x630FE00u,0x630FE00u,UBER_WIDGET_VTABLE_RVA};
    static const uint32_t closed[7]={0x6020u,0x4020u,0x4038u,0x4008u,0x4028u,0x4028u,0x4028u};
    static const uint32_t open[7]={0x6020u,0x4020u,0x4020u,0x4000u,0x4020u,0x4020u,0x4020u};
    if(!out || !known || !visible) return FALSE;
    *known=FALSE;*visible=FALSE;l=*out;
    for(unsigned i=0;i<7;++i) {
        unsigned target=MPP_RIGHT_PANEL+i;
        if(slot[i]>=l.path[parent[i]].count ||
           !mp_path_node(l.path[parent[i]].child[slot[i]],l.path[parent[i]].address,
                         l.proof.context,vt[i],count[i],&l.path[target])) return FALSE;
    }
    if(!object_name_is(l.path[MPP_LIST].address,"lobby_country_list")) return FALSE;
    l.list=l.path[MPP_LIST].address;l.list_container=l.path[MPP_LIST_CONTAINER].address;
    if(vars && vars->known) {
        *known=TRUE;
        const uint32_t *expected=vars->selected?open:closed;
        for(unsigned i=0;i<7;++i) if(l.path[MPP_RIGHT_PANEL+i].flags!=expected[i]) *known=FALSE;
        *visible=*known && vars->selected;
    }
    *out=l;return TRUE;
}
static BOOL mp_sample(MapDocument *out) {
    MapDocument doc={0};MapLayout *l=&doc.layout;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mp_controls_sample(l)) return FALSE;
    (void)mp_vars_sample(&l->proof,&doc.vars);
    (void)mp_list_sample(l,&doc.list_known,&doc.list_visible,&doc.vars);
    /* The graph itself is narrow and reciprocally attached to the freshly
     * recognized typed owner; caption payloads do not assign either action. */
    doc.count=MP_ITEM_COUNT;doc.loaded=TRUE;*out=doc;return TRUE;
}
static BOOL mp_snapshot(MapDocument *out) {
    MapDocument first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mp_sample(&first) || !mp_sample(&second) || memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}
static BOOL mp_document_current(const MapDocument *doc) {
    MapDocument current={0};
    return doc && doc->loaded && doc->count==MP_ITEM_COUNT &&
        mp_snapshot(&current) && !memcmp(doc,&current,sizeof(current));
}
static BOOL mp_format(const MapDocument *doc,unsigned index,WCHAR out[MAX_TESTER_SPEECH]) {
    if(!out) return FALSE;
    out[0]=0;
    if(!doc || !doc->loaded || doc->count!=MP_ITEM_COUNT || index>=doc->count ||
       (doc->list_visible!=FALSE && doc->list_visible!=TRUE) ||
       (doc->list_known!=FALSE && doc->list_known!=TRUE) ||
       !doc->layout.proof.owner || !doc->layout.proof.model || !doc->layout.back || !doc->layout.tab ||
       (doc->list_known && (!doc->layout.list || !doc->layout.list_container))) return FALSE;
    if(index==MP_INFO) wcscpy(out,L"Lobby wyboru kraju na mapie. Dostępne są lista krajów i Wstecz. Odczyt samej mapy nie jest jeszcze dostępny.");
    else if(index==MP_LIST) wcscpy(out,L"Przycisk. Lista krajów. Enter otwiera listę gry w wybranej prezentacji dostępności; nie zmienia wyboru kraju.");
    else wcscpy(out,L"Przycisk. Wstecz do menu głównego. Naciśnij Enter dwa razy w ciągu 15 sekund. Gra może wyświetlić dodatkowe potwierdzenie.");
    return TRUE;
}
#endif
