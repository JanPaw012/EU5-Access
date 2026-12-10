#ifndef EU5ACCESS_NEW_GAME_TRANSITION_LOBBY
#define EU5ACCESS_NEW_GAME_TRANSITION_LOBBY
/* Narrow lobby-view proof after the frontend route, exact EXE C0DB...3683EF.
 * Sources: new-game-route-lobby-owner-31788-20261003 plus the native session
 * type/handler contracts. This proves the measured public lobbyview/model
 * graph, not a launched campaign or accessibility of its descendant controls.
 * Modal evidence: new-game-route-production-modal-name-31788-20261003.
 * Native picker3134BA0 skips entries with hidden bit8. Only an empty list or
 * the exact measured hidden preparation-confirmation sibling is accepted;
 * list count alone does not prove an active modal. Alpha is not this skip.
 * No native getter, callback, private text or other typed-record payload is
 * evaluated. The private GameLobby record is skipped by type alone.
 */
#define NG_LOBBY_CHILD_LIMIT 512u
typedef struct NgLobbyNode {
    uintptr_t address,vtable,parent,context;
    uint32_t flags,alpha[2];
} NgLobbyNode;
typedef struct NgLobbyChildren {
    uintptr_t array,child[NG_LOBBY_CHILD_LIMIT];
    uint32_t count;
} NgLobbyChildren;
typedef struct NgLobbyProof {
    NgSessionIdentity session;
    uintptr_t model,model_vtable,model_secondary,handler_backlink;
    uintptr_t owner,layer,root,context,context_root,tool,tool_parent;
    uintptr_t data,record;
    LoadGameVector records,modals;
    uintptr_t modal,modal_vtable,modal_parent,modal_context;
    NgLobbyNode node[3];
    NgLobbyChildren layer_children,root_children;
    unsigned char root_table[GUI_ROOT_SLOTS*16u];
    uint32_t type,record_type[2],tool_flags,modal_count,modal_flags;
    unsigned char tag,supplied;
} NgLobbyProof;

/* Local larger bound for the measured 274-child lobby layer; the shared
 * 256-child menu reader is intentionally unchanged. Every sibling is unique
 * and reciprocally linked, but no sibling's name/text/model is read. */
static BOOL ng_lobby_children(uintptr_t parent,uintptr_t expected,NgLobbyChildren *out) {
    NgLobbyChildren children={0};uintptr_t again[NG_LOBBY_CHILD_LIMIT],array=0;
    uint32_t count=0;unsigned matches=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(parent) || parent>UINTPTR_MAX-0x108u ||
       !read_exact(parent+0xF8,&children.array,8) ||
       !read_exact(parent+0x104,&children.count,4) || children.count>NG_LOBBY_CHILD_LIMIT ||
       (children.count && (!ld_pointer(children.array) ||
        children.array>UINTPTR_MAX-(uintptr_t)children.count*8u ||
        !read_exact(children.array,children.child,(SIZE_T)children.count*8u)))) return FALSE;
    for(unsigned i=0;i<children.count;++i) {
        uintptr_t child=children.child[i],owner=0,vt=0;
        if(!ld_pointer(child) || child>UINTPTR_MAX-0xF8u || !read_exact(child,&vt,8) || !vt ||
           !read_exact(child+0xF0,&owner,8) || owner!=parent) return FALSE;
        for(unsigned j=0;j<i;++j) if(children.child[j]==child) return FALSE;
        if(child==expected) ++matches;
    }
    if(matches!=1 || !read_exact(parent+0xF8,&array,8) || array!=children.array ||
       !read_exact(parent+0x104,&count,4) || count!=children.count ||
       (count && (!read_exact(array,again,(SIZE_T)count*8u) ||
        memcmp(again,children.child,(SIZE_T)count*8u)))) return FALSE;
    *out=children;return TRUE;
}
static BOOL ng_lobby_node(uintptr_t widget,unsigned vt,const char *name,uint32_t flags,NgLobbyNode *out) {
    NgLobbyNode node={0};uint32_t raw=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));node.address=widget;
    if(!ld_pointer(widget) || widget>UINTPTR_MAX-0x1D8u ||
       !ng_session_typed(widget,vt,&node.vtable) || !object_name_is(widget,name) ||
       !read_exact(widget+0xF0,&node.parent,8) || !read_exact(widget+0xE0,&node.context,8) ||
       !ld_pointer(node.context) || !read_exact(widget+0xD8,&raw,4) || (raw&0xFFFFFu)!=flags ||
       !read_exact(widget+0x110,node.alpha,8) || node.alpha[0]!=0x3F800000u || node.alpha[1]!=0x3F800000u) return FALSE;
    node.flags=raw&0xFFFFFu;*out=node;return TRUE;
}
static BOOL ng_lobby_record(NgLobbyProof *proof) {
    uintptr_t raw=0;uint32_t type=0;unsigned matches=0;
    if(!proof || !read_exact(proof->owner+0xE8,&proof->data,8) || !ld_pointer(proof->data) ||
       proof->data>UINTPTR_MAX-0xA0u || !ld_vector(proof->data+0x90,2,64,&proof->records) ||
       proof->records.count!=2 || proof->records.capacity!=2) return FALSE;
    for(unsigned i=0;i<2;++i) {
        uintptr_t at=proof->records.array+(uintptr_t)i*64u;
        if(!read_exact(at+0x38,&proof->record_type[i],4)) return FALSE;
        if(proof->record_type[i]!=proof->type) continue;
        if(++matches!=1 || !read_exact(at+0x30,&proof->tag,1) || proof->tag!=1 ||
           !read_exact(at+0x3C,&proof->supplied,1) || proof->supplied!=1 ||
           !read_exact(at,&raw,8) || raw!=proof->model) return FALSE;
        proof->record=at;
    }
    return matches==1 && read_exact(proof->record+0x38,&type,4) && type==proof->type;
}
static BOOL ng_lobby_modal(NgLobbyProof *proof) {
    uint32_t raw=0;unsigned matches=0;
    if(!proof || !ld_vector(proof->context+0x2C0u,1,8,&proof->modals) ||
       (proof->modals.array && !ld_pointer(proof->modals.array))) return FALSE;
    proof->modal_count=(uint32_t)proof->modals.count;
    if(!proof->modal_count) return TRUE;
    if(!read_exact(proof->modals.array,&proof->modal,8) || !ld_pointer(proof->modal) ||
       proof->modal==proof->owner || proof->modal>UINTPTR_MAX-0x1D8u ||
       !ng_session_typed(proof->modal,UBER_WIDGET_VTABLE_RVA,&proof->modal_vtable) ||
       !object_name_is(proof->modal,"JominiMultiplayerEndPreparationConfirmation") ||
       !read_exact(proof->modal+0xD8,&raw,4) || (raw&0xFFFFFu)!=0x40B8u ||
       !read_exact(proof->modal+0xF0,&proof->modal_parent,8) || proof->modal_parent!=proof->layer ||
       !read_exact(proof->modal+0xE0,&proof->modal_context,8) || proof->modal_context!=proof->context) return FALSE;
    proof->modal_flags=raw&0xFFFFFu;
    for(unsigned i=0;i<proof->layer_children.count;++i)
        if(proof->layer_children.child[i]==proof->modal) ++matches;
    return matches==1;
}
static BOOL ng_lobby_ready_sample(NgLobbyProof *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),model_owner=0;
    NgLobbyProof proof={0};Found roots={0};unsigned char repeat[GUI_ROOT_SLOTS*16u];
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ng_session_identity_sample(&proof.session) || proof.session.phase!=1 ||
       !read_exact(proof.session.handler+0x10,&proof.model,8) || !ld_pointer(proof.model) ||
       proof.model>UINTPTR_MAX-0x68u || !ng_session_typed(proof.model,0x647BAA0u,&proof.model_vtable) ||
       !ng_session_typed(proof.model+0x10,0x647C570u,&proof.model_secondary) ||
       !ach_pdx_equals(proof.model+0x40,"lobbyview") ||
       !read_exact(proof.model+0x60,&proof.handler_backlink,8) || proof.handler_backlink!=proof.session.handler ||
       !read_exact(proof.model+0x28,&model_owner,8) ||
       !ng_lobby_node(model_owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",0x6020u,&proof.node[0])) return FALSE;
    proof.owner=model_owner;proof.layer=proof.node[0].parent;proof.context=proof.node[0].context;
    if(!ng_lobby_node(proof.layer,WIDGET_VTABLE_RVA,"_layer_",0x4120u,&proof.node[1])) return FALSE;
    proof.root=proof.node[1].parent;
    if(proof.layer==proof.owner || proof.root==proof.layer || proof.root==proof.owner ||
       !ng_lobby_node(proof.root,WIDGET_VTABLE_RVA,"_root_",0x4120u,&proof.node[2]) || proof.node[2].parent ||
       proof.node[1].context!=proof.context || proof.node[2].context!=proof.context ||
       proof.context>UINTPTR_MAX-0x2D0u || !read_exact(proof.context+0xD8,&proof.context_root,8) ||
       proof.context_root!=proof.root ||
       !ng_lobby_children(proof.layer,proof.owner,&proof.layer_children) ||
       !ng_lobby_children(proof.root,proof.layer,&proof.root_children) ||
       !ng_lobby_modal(&proof) ||
       !discover_gui_dialogs_from_roots(&roots) || roots.tool_dialog_count!=1 ||
       roots.tool_dialogs[0].parent!=proof.root || !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots)) return FALSE;
    proof.tool=roots.tool_dialogs[0].address;proof.tool_parent=roots.tool_dialogs[0].parent;
    proof.tool_flags=roots.tool_dialogs[0].state&0xFFFFFu;
    if(!read_exact(base+GUI_ROOT_TABLE_RVA,proof.root_table,sizeof(proof.root_table)) ||
       !read_exact(base+0x8432B6Cu,&proof.type,4) || !proof.type || !ng_lobby_record(&proof) ||
       !gui_roots_match_found(&roots) || !tool_dialogs_empty(&roots) ||
       !read_exact(base+GUI_ROOT_TABLE_RVA,repeat,sizeof(repeat)) || memcmp(proof.root_table,repeat,sizeof(repeat))) return FALSE;
    *out=proof;return TRUE;
}
static BOOL ng_lobby_ready(NgLobbyProof *out) {
    NgLobbyProof before,after;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ng_lobby_ready_sample(&before) || !ng_lobby_ready_sample(&after) || memcmp(&before,&after,sizeof(before))) return FALSE;
    *out=before;return TRUE;
}
#endif
