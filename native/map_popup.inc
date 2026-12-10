#ifndef EU5ACCESS_MAP_POPUP
#define EU5ACCESS_MAP_POPUP
/* Only the recorded terrain tooltip under this lobby's current special root.
 * Sources: map-list-open-popup-4688 and map-terrain-tooltip-rtti (20261003),
 * public cooltip.gui4153, and ContextPushWindowCandidate31365E0 instructions.
 * The 32-byte popup record's active fields are pointer+0, origin+8, byte+10;
 * byte+10 records an explicit supplied candidate, not a modal classification.
 * CPdxGuiContainer656D6E8 is NOT inherently transparent: public ancestry has
 * alwaystransparent=no/filter_mouse=all. Never hide it, invoke its callbacks,
 * or skip NativePick(special)==NULL before the real target's HWND event.
 * Caller independently supplies a fresh typed NgLobbyProof and all ordinary
 * focus/capture/tool/surface gates. This helper reads metadata only.
 */
#define MP_POPUP_CHILD_LIMIT 256u
#include "map_popup_diagnostic.inc"
typedef struct MpPopupNode {
    uintptr_t address,vtable,parent,context;
    uint32_t flags;
} MpPopupNode;
typedef struct MpPopupStamp {
    uintptr_t context_root,special,window,origin;
    LoadGameVector popup_list,special_list,window_list,modals;
    MpPopupNode root_node,special_node,window_node;
    uintptr_t special_children[MP_POPUP_CHILD_LIMIT],window_child,window_child_vtable;
    uint32_t other_counts[3];
    unsigned char explicit_candidate;
} MpPopupStamp;
/* Preserve object_name_is' exact comparison and reads, but do not label a
 * failed read as an observed different name. Only numeric clauses leave
 * this helper; no widget name or string payload enters diagnostics. */
static BOOL mp_popup_name_is(uintptr_t at,const char *expected) {
    unsigned char field[64];char indirect[64];uintptr_t pointer=0;
    if(!expected)return mp_popup_refused(MP_POPUP_DIAG_ARGUMENT);
    size_t length=strlen(expected)+1u;
    if(length>sizeof(indirect))return mp_popup_refused(MP_POPUP_DIAG_ARGUMENT);
    if(!read_exact(at+0x198u,field,sizeof(field)))
        return mp_popup_refused(MP_POPUP_DIAG_NODE_NAME_FIELD_READ);
    if(!memcmp(field,expected,length))return TRUE;
    memcpy(&pointer,field,sizeof(pointer));
    if(pointer<0x10000u || pointer>0x00007FFFFFFFFFFFULL)
        return mp_popup_refused(MP_POPUP_DIAG_NODE_NAME_REPRESENTATION);
    if(!read_exact(pointer,indirect,length))
        return mp_popup_refused(MP_POPUP_DIAG_NODE_NAME_INDIRECT_READ);
    if(memcmp(indirect,expected,length))return mp_popup_refused(MP_POPUP_DIAG_NODE_NAME);
    return TRUE;
}
static BOOL mp_popup_node(uintptr_t at,uintptr_t parent,uintptr_t context,unsigned vt,
                          const char *name,uint32_t flags,MpPopupNode *out) {
    MpPopupNode n={0};uint32_t raw=0;
    if(!out) return mp_popup_refused(MP_POPUP_DIAG_ARGUMENT);
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(at) || at>UINTPTR_MAX-0x1D8u)return mp_popup_refused(MP_POPUP_DIAG_NODE_POINTER);
    if(!ng_session_typed(at,vt,&n.vtable))return mp_popup_refused(MP_POPUP_DIAG_NODE_TYPE);
    if(!mp_popup_name_is(at,name))return FALSE;
    if(!read_exact(at+0xF0,&n.parent,8))return mp_popup_refused(MP_POPUP_DIAG_NODE_PARENT_READ);
    if(n.parent!=parent)return mp_popup_refused(MP_POPUP_DIAG_NODE_PARENT);
    if(!read_exact(at+0xE0,&n.context,8))return mp_popup_refused(MP_POPUP_DIAG_NODE_CONTEXT_READ);
    if(n.context!=context)return mp_popup_refused(MP_POPUP_DIAG_NODE_CONTEXT);
    if(!read_exact(at+0xD8,&raw,4))return mp_popup_refused(MP_POPUP_DIAG_NODE_FLAGS_READ);
    if(mp_popup_diagnostic.node==MP_POPUP_NODE_ROOT) {
        mp_popup_diagnostic.root_flags=raw;mp_popup_diagnostic.known|=MP_POPUP_KNOWN_ROOT_FLAGS;
    } else if(mp_popup_diagnostic.node==MP_POPUP_NODE_SPECIAL) {
        mp_popup_diagnostic.special_flags=raw;mp_popup_diagnostic.known|=MP_POPUP_KNOWN_SPECIAL_FLAGS;
    } else if(mp_popup_diagnostic.node==MP_POPUP_NODE_WINDOW) {
        mp_popup_diagnostic.window_flags=raw;mp_popup_diagnostic.known|=MP_POPUP_KNOWN_WINDOW_FLAGS;
    }
    n.address=at;n.flags=raw&0xFFFFFu;
    /* Special-root state is stamped, not guessed from a transparency label.
     * The exact popup and base-root states are separate measured contracts. */
    if((flags!=UINT32_MAX && n.flags!=flags) || (n.flags&8u))return mp_popup_refused(MP_POPUP_DIAG_NODE_FLAGS);
    *out=n;return TRUE;
}
static BOOL mp_popup_children(uintptr_t parent,uintptr_t context,uintptr_t expected,
                              LoadGameVector *list,uintptr_t child[MP_POPUP_CHILD_LIMIT]) {
    LoadGameVector current={0},again={0};uintptr_t repeat[MP_POPUP_CHILD_LIMIT]={0};
    unsigned matches=0;
    if(!list || !child)return mp_popup_refused(MP_POPUP_DIAG_ARGUMENT);
    if(!ld_vector(parent+0xF8u,MP_POPUP_CHILD_LIMIT,8,&current) ||
       !current.count || !ld_pointer(current.array))return mp_popup_refused(MP_POPUP_DIAG_CHILD_HEADER);
    if(!read_exact(current.array,child,(SIZE_T)current.count*8u))return mp_popup_refused(MP_POPUP_DIAG_CHILD_ARRAY);
    for(int32_t i=0;i<current.count;++i) {
        uintptr_t vt=0,owner=0,current_context=0;
        mp_popup_diagnostic.child=(unsigned)i;
        if(!ld_pointer(child[i]) || child[i]>UINTPTR_MAX-0xF8u)return mp_popup_refused(MP_POPUP_DIAG_CHILD_POINTER);
        if(!read_exact(child[i],&vt,8) || !vt)return mp_popup_refused(MP_POPUP_DIAG_CHILD_TYPE);
        if(!read_exact(child[i]+0xF0u,&owner,8))return mp_popup_refused(MP_POPUP_DIAG_CHILD_PARENT_READ);
        if(owner!=parent)return mp_popup_refused(MP_POPUP_DIAG_CHILD_PARENT);
        if(!read_exact(child[i]+0xE0u,&current_context,8))return mp_popup_refused(MP_POPUP_DIAG_CHILD_CONTEXT_READ);
        if(current_context!=context)return mp_popup_refused(MP_POPUP_DIAG_CHILD_CONTEXT);
        for(int32_t j=0;j<i;++j)if(child[j]==child[i])return mp_popup_refused(MP_POPUP_DIAG_CHILD_DUPLICATE);
        if(child[i]==expected) ++matches;
    }
    if(matches!=1)return mp_popup_refused(MP_POPUP_DIAG_CHILD_MEMBER);
    if(!ld_vector(parent+0xF8u,MP_POPUP_CHILD_LIMIT,8,&again) ||
       memcmp(&current,&again,sizeof(current)))return mp_popup_refused(MP_POPUP_DIAG_CHILD_HEADER_REPEAT);
    if(!read_exact(current.array,repeat,(SIZE_T)current.count*8u) ||
       memcmp(child,repeat,(SIZE_T)current.count*8u))return mp_popup_refused(MP_POPUP_DIAG_CHILD_ARRAY_REPEAT);
    *list=current;return TRUE;
}
static BOOL mp_popup_sample(const NgLobbyProof *proof,MpPopupStamp *out) {
    MpPopupStamp s={0};uintptr_t root=0;uint32_t raw=0;
    static const unsigned other_lists[3]={0x2FCu,0x314u,0x2E4u};
    ZeroMemory(&mp_popup_diagnostic,sizeof(mp_popup_diagnostic));
    if(!out)return mp_popup_refused(MP_POPUP_DIAG_ARGUMENT);
    ZeroMemory(out,sizeof(*out));
    if(!proof || !ld_pointer(proof->context) || proof->context>UINTPTR_MAX-0x318u ||
       !ld_pointer(proof->root))return mp_popup_refused(MP_POPUP_DIAG_ARGUMENT);
    if(!read_exact(proof->context+0xD8u,&s.context_root,8))return mp_popup_refused(MP_POPUP_DIAG_CONTEXT_ROOT_READ);
    if(s.context_root!=proof->root)return mp_popup_refused(MP_POPUP_DIAG_CONTEXT_ROOT);
    mp_popup_diagnostic.node=MP_POPUP_NODE_ROOT;
    if(!mp_popup_node(proof->root,0,proof->context,WIDGET_VTABLE_RVA,"_root_",0x4120u,&s.root_node))return FALSE;
    if(!read_exact(proof->context+0xE0u,&s.special,8))return mp_popup_refused(MP_POPUP_DIAG_SPECIAL_READ);
    if(s.special==proof->root)return mp_popup_refused(MP_POPUP_DIAG_SPECIAL_ROOT);
    mp_popup_diagnostic.node=MP_POPUP_NODE_SPECIAL;
    if(!mp_popup_node(s.special,0,proof->context,WIDGET_VTABLE_RVA,"_tooltip_root_",UINT32_MAX,&s.special_node))return FALSE;
    mp_popup_diagnostic.node=MP_POPUP_NODE_NONE;
    if(!ld_vector(proof->context+0x2C0u,1,8,&s.modals))return mp_popup_refused(MP_POPUP_DIAG_MODAL_HEADER);
    mp_popup_diagnostic.modal_count=(uint32_t)s.modals.count;mp_popup_diagnostic.known|=MP_POPUP_KNOWN_MODALS;
    if(memcmp(&s.modals,&proof->modals,sizeof(s.modals)) ||
       (uint32_t)s.modals.count!=proof->modal_count || proof->modal_count>1u)return mp_popup_refused(MP_POPUP_DIAG_MODAL_PROOF);
    /* Existing hidden preparation-confirmation exception is unchanged.
     * A new or active modal is not admitted by this terrain-tooltip rule. */
    if(s.modals.count &&
       (!read_exact(s.modals.array,&root,8) || root!=proof->modal ||
        !ng_session_typed(root,UBER_WIDGET_VTABLE_RVA,&root) || root!=proof->modal_vtable ||
        !object_name_is(proof->modal,"JominiMultiplayerEndPreparationConfirmation") ||
        !read_exact(proof->modal+0xD8u,&raw,4) || (raw&0xFFFFFu)!=0x40B8u ||
        !read_exact(proof->modal+0xF0u,&root,8) || root!=proof->layer ||
        !read_exact(proof->modal+0xE0u,&root,8) || root!=proof->context))return mp_popup_refused(MP_POPUP_DIAG_MODAL);
    for(unsigned i=0;i<3;++i) {
        mp_popup_diagnostic.other_index=i;mp_popup_diagnostic.known&=~MP_POPUP_KNOWN_OTHER;
        if(!read_exact(proof->context+other_lists[i],&s.other_counts[i],4))return mp_popup_refused(MP_POPUP_DIAG_OTHER_READ);
        mp_popup_diagnostic.other_count=s.other_counts[i];mp_popup_diagnostic.known|=MP_POPUP_KNOWN_OTHER;
        if(s.other_counts[i])return mp_popup_refused(MP_POPUP_DIAG_OTHER_NONEMPTY);
    }
    if(!ld_vector(proof->context+0x1C0u,1,32,&s.popup_list))return mp_popup_refused(MP_POPUP_DIAG_HEADER);
    mp_popup_diagnostic.popup_count=(uint32_t)s.popup_list.count;
    mp_popup_diagnostic.popup_capacity=(uint32_t)s.popup_list.capacity;mp_popup_diagnostic.known|=MP_POPUP_KNOWN_HEADER;
    if(s.popup_list.array && !ld_pointer(s.popup_list.array))return mp_popup_refused(MP_POPUP_DIAG_ARRAY);
    if(!s.popup_list.count) {*out=s;return TRUE;}
    if(s.popup_list.capacity!=1)return mp_popup_refused(MP_POPUP_DIAG_CAPACITY);
    if(!read_exact(s.popup_list.array,&s.window,8))return mp_popup_refused(MP_POPUP_DIAG_WINDOW_READ);
    mp_popup_diagnostic.window=s.window;
    if(!read_exact(s.popup_list.array+8u,&s.origin,8))return mp_popup_refused(MP_POPUP_DIAG_ORIGIN_READ);
    mp_popup_diagnostic.origin=s.origin;
    if(s.origin)return mp_popup_refused(MP_POPUP_DIAG_ORIGIN);
    if(!read_exact(s.popup_list.array+0x10u,&s.explicit_candidate,1))return mp_popup_refused(MP_POPUP_DIAG_CANDIDATE_READ);
    mp_popup_diagnostic.candidate=s.explicit_candidate;mp_popup_diagnostic.known|=MP_POPUP_KNOWN_CANDIDATE;
    if(s.explicit_candidate!=1)return mp_popup_refused(MP_POPUP_DIAG_CANDIDATE);
    if(s.window==proof->root || s.window==s.special)return mp_popup_refused(MP_POPUP_DIAG_WINDOW_ALIAS);
    mp_popup_diagnostic.node=MP_POPUP_NODE_WINDOW;
    if(!mp_popup_node(s.window,s.special,proof->context,0x656D6E8u,"CountryMapTooltip_terrain",0x4000u,&s.window_node))return FALSE;
    mp_popup_diagnostic.node=MP_POPUP_NODE_NONE;
    if(!mp_popup_children(s.special,proof->context,s.window,&s.special_list,s.special_children))return FALSE;
    if(!ld_vector(s.window+0xF8u,1,8,&s.window_list) || s.window_list.count!=1)return mp_popup_refused(MP_POPUP_DIAG_WINDOW_CHILD_HEADER);
    if(!read_exact(s.window_list.array,&s.window_child,8))return mp_popup_refused(MP_POPUP_DIAG_WINDOW_CHILD_READ);
    if(!ld_pointer(s.window_child) || s.window_child==s.window || s.window_child==s.special ||
       s.window_child==proof->root || s.window_child>UINTPTR_MAX-0xF8u)return mp_popup_refused(MP_POPUP_DIAG_WINDOW_CHILD_POINTER);
    if(!read_exact(s.window_child,&s.window_child_vtable,8) || !s.window_child_vtable)return mp_popup_refused(MP_POPUP_DIAG_WINDOW_CHILD_TYPE);
    if(!read_exact(s.window_child+0xF0u,&root,8) || root!=s.window)return mp_popup_refused(MP_POPUP_DIAG_WINDOW_CHILD_PARENT);
    if(!read_exact(s.window_child+0xE0u,&root,8) || root!=proof->context)return mp_popup_refused(MP_POPUP_DIAG_WINDOW_CHILD_CONTEXT);
    *out=s;return TRUE;
}
static BOOL mp_popup_ready(const NgLobbyProof *proof) {
    MpPopupStamp first={0},second={0};
    if(!mp_popup_sample(proof,&first)){mp_popup_diagnostic.sample=1u;return FALSE;}
    if(!mp_popup_sample(proof,&second)){mp_popup_diagnostic.sample=2u;return FALSE;}
    mp_popup_diagnostic.sample=2u;
    if(memcmp(&first,&second,sizeof(first)))return mp_popup_refused(MP_POPUP_DIAG_SAMPLE_REPEAT);
    return TRUE;
}
#endif
