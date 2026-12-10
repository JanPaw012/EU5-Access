/* Query/RPM only, exact EXE/PID/creation. Two stable samples of already
 * established native engine globals and their vtable identities. No private
 * strings, option/state payloads, calls, writes, hooks, launch or scan.
 * Optional --gui-whitelist visits only stable attached known GUI layers and
 * reports four constant object names, never TEXT/EDIT/account payloads.
 * --lobby-owner follows the typed model's owner and bounded parent chain only. */
#define NEW_GAME_MODEL_PROBE_TREE_ONLY
#include "new_game_model_probe.c"

typedef struct NgRouteLobby {
    uintptr_t model,vt,secondary,owner,owner_vt,handler,handler_vt,handler_view;
    unsigned typed,name_expected,handler_known,handler_backlink,same_handler;
} NgRouteLobby;
typedef struct NgRouteSnapshot {
    uintptr_t app,app_vt,app_virtual80,app_virtual140;
    uintptr_t idler,idler_vt,idler_state,idler_state_vt;
    uintptr_t app_state,app_state_vt;
    uintptr_t gfx,gfx_vt,handler_raw,handler_raw_vt,handler,handler_vt,handler_secondary_vt;
    uint32_t handler_phase;
    unsigned handler_typed;
    uint32_t lobby_type,game_lobby_type;
    NgRouteLobby lobby;
} NgRouteSnapshot;

#define NG_ROUTE_GUI_LIMIT 8192u
typedef struct NgRouteGuiNode {
    uintptr_t address,parent,root,context,vt;
    uint32_t flags,children;
    unsigned depth,name,hidden_chain,children_read;
    unsigned ancestor_first,ancestor_count;
} NgRouteGuiNode;
typedef struct NgRouteGuiRecord {
    uintptr_t address,value,value_vt;
    uint32_t type;
    unsigned char tag,supplied;
    unsigned active_pointer_read;
    NgRouteLobby lobby;
} NgRouteGuiRecord;
typedef struct NgRouteGuiAncestor {
    uintptr_t address,parent,context,vt,data,records;
    uint32_t flags,alpha_bits[2];
    int32_t record_count,record_capacity;
    unsigned name,root_member;
    NgRouteGuiRecord record[32];
} NgRouteGuiAncestor;
typedef struct NgRouteGui {
    Found roots;
    NgRouteGuiNode node[NG_ROUTE_GUI_LIMIT];
    NgRouteGuiAncestor ancestor[1024];
    unsigned count,matches[4],visited,ancestors;
} NgRouteGui;

/* Diagnostic-only reader for the measured 274-child in-game layer. The
 * shared 256-child reader and production gates remain unchanged. */
static BOOL ng_route_gui_children(uintptr_t parent,uintptr_t children[512],uint32_t *count) {
    uintptr_t array=0,again=0,repeat[512];uint32_t capacity=0,capacity_again=0,count_again=0;
    *count=0;
    if(!read_exact(parent+0xF8,&array,8) || !read_exact(parent+0x100,&capacity,4) ||
       !read_exact(parent+0x104,count,4) || *count>512u || capacity<*count || capacity>4096u ||
       (array && !load_probe_pointer(array)) || (*count && !array) ||
       (*count && array>0x00007FFFFFFFFFFFULL-(uintptr_t)*count*8u) ||
       (*count && !read_exact(array,children,(SIZE_T)*count*8u))) return FALSE;
    for(uint32_t i=0;i<*count;++i) {
        uintptr_t owner=0,vt=0;
        if(!load_probe_pointer(children[i]) || !read_exact(children[i],&vt,8) || !load_probe_rva(vt) ||
           !read_exact(children[i]+0xF0,&owner,8) || owner!=parent) return FALSE;
        for(uint32_t j=0;j<i;++j) if(children[j]==children[i]) return FALSE;
    }
    return read_exact(parent+0xF8,&again,8) && again==array &&
        read_exact(parent+0x100,&capacity_again,4) && capacity_again==capacity &&
        read_exact(parent+0x104,&count_again,4) && count_again==*count &&
        (!*count || (read_exact(array,repeat,(SIZE_T)*count*8u) &&
         !memcmp(children,repeat,(SIZE_T)*count*8u)));
}

static BOOL ng_route_identity(uintptr_t object,uintptr_t *vt) {
    if(!object) {*vt=0;return TRUE;}
    return load_probe_pointer(object) && read_exact(object,vt,8) && load_probe_rva(*vt)!=0;
}
static BOOL ng_route_lobby(uintptr_t model,uintptr_t canonical,NgRouteLobby *out) {
    NgRouteLobby s={0};s.model=model;
    if(!ng_route_identity(model,&s.vt)) return FALSE;
    /* Unknown classes stay identity-only. In particular GameLobby+40 is
     * not a PdxString and its +28 is not a proved widget owner. */
    if(s.vt==target_base+0x647BAA0u) {
        if(!read_exact(model+0x10,&s.secondary,8) ||
           !read_exact(model+0x28,&s.owner,8) || !ng_route_identity(s.owner,&s.owner_vt) ||
           !read_exact(model+0x60,&s.handler,8) || !ng_route_identity(s.handler,&s.handler_vt)) return FALSE;
        s.name_expected=ach_pdx_equals(model+0x40,"lobbyview");
        s.typed=s.secondary==target_base+0x647C570u && s.name_expected;
        /* B9D280 calls 2362BE0 on the unadjusted canonical this, then
         * installs the derived primary/secondary vtables. Keep both known
         * handler identities distinct in diagnostics. */
        if(s.handler_vt==target_base+0x647CFC8u || s.handler_vt==target_base+0x62D21D8u) {
            if(!read_exact(s.handler+0x10,&s.handler_view,8) ||
               (s.handler_view && !load_probe_pointer(s.handler_view))) return FALSE;
            s.handler_known=1;s.handler_backlink=s.handler_view==model;
        }
        s.same_handler=canonical && s.handler==canonical;
    }
    *out=s;return TRUE;
}
static unsigned ng_route_gui_name(uintptr_t widget) {
    if(object_name_is(widget,"lobby_country_list")) return 1;
    if(object_name_is(widget,"lobby_left_panel")) return 2;
    if(object_name_is(widget,"HUD TopBar")) return 3;
    if(object_name_is(widget,"lobbyview")) return 4;
    return 0;
}
static BOOL ng_route_sample(NgRouteSnapshot *out,const char **stage) {
    NgRouteSnapshot s={0};
    *stage="app_global";
    if(!read_exact(target_base+0x8382498u,&s.app,8) || !s.app ||
       !ng_route_identity(s.app,&s.app_vt)) return FALSE;
    *stage="app_methods";
    if(!read_exact(s.app_vt+0x80,&s.app_virtual80,8) ||
       !read_exact(s.app_vt+0x140,&s.app_virtual140,8) ||
       !load_probe_rva(s.app_virtual80) || !ok_game_code(s.app_virtual80) ||
       !load_probe_rva(s.app_virtual140) || !ok_game_code(s.app_virtual140)) return FALSE;
    *stage="idler_global";
    if(!read_exact(target_base+0x83823E0u,&s.idler,8) ||
       !ng_route_identity(s.idler,&s.idler_vt)) return FALSE;
    if(s.idler) {
        *stage="idler_state_identity";
        if(!read_exact(s.idler+8,&s.idler_state,8) ||
           !ng_route_identity(s.idler_state,&s.idler_state_vt)) return FALSE;
        /* Common Idler's Gfx pointer is established by IsLobbyOpen's typed
         * cast path. Unknown idler classes remain identity-only. */
        if(s.idler_vt==target_base+0x62BD958u || s.idler_vt==target_base+0x62DBCF0u) {
            *stage="idler_gfx_identity";
            if(!read_exact(s.idler+0x10,&s.gfx,8) || !ng_route_identity(s.gfx,&s.gfx_vt)) return FALSE;
            if(s.gfx_vt==target_base+0x62DEFB8u) {
                *stage="ingame_handler_identity";
                if(!read_exact(s.gfx+0x70,&s.handler_raw,8) ||
                   !ng_route_identity(s.handler_raw,&s.handler_raw_vt)) return FALSE;
                if(s.handler_raw_vt==target_base+0x62EB0D0u && s.handler_raw>=0x10040u)
                    s.handler=s.handler_raw-0x40u;
                else if(s.handler_raw_vt==target_base+0x62D21D8u)
                    s.handler=s.handler_raw;
                if(s.handler) {
                    if(!ng_route_identity(s.handler,&s.handler_vt) || s.handler_vt!=target_base+0x62D21D8u ||
                       !read_exact(s.handler+0x40,&s.handler_secondary_vt,8) ||
                       s.handler_secondary_vt!=target_base+0x62EB0D0u ||
                       !read_exact(s.handler+8,&s.handler_phase,4)) return FALSE;
                    s.handler_typed=1;
                    *stage="ingame_lobby_owner_identity";
                    uintptr_t view=0;
                    if(!read_exact(s.handler+0x10,&view,8) ||
                       !ng_route_lobby(view,s.handler,&s.lobby)) return FALSE;
                }
            }
        }
    }
    *stage="app_state_identity";
    if(!read_exact(s.app+0xA8,&s.app_state,8) ||
       !ng_route_identity(s.app_state,&s.app_state_vt)) return FALSE;
    *stage="lobby_type_globals";
    if(!read_exact(target_base+0x8432B6Cu,&s.lobby_type,4) ||
       !read_exact(target_base+0x8416A04u,&s.game_lobby_type,4) ||
       !s.lobby_type || s.lobby_type==s.game_lobby_type || s.lobby_type>65535u ||
       !s.game_lobby_type || s.game_lobby_type>65535u) return FALSE;
    *out=s;return TRUE;
}

static BOOL ng_route_gui_ancestor(NgRouteGui *out,NgRouteGuiNode *node,
                                  const NgRouteSnapshot *native,const char **stage) {
    uintptr_t current=node->address,expected_context=0;
    node->ancestor_first=out->ancestors;
    for(unsigned depth=0;depth<=48u;++depth) {
        *stage="gui_ancestor_bound";
        if(out->ancestors>=1024u || !load_probe_pointer(current)) return FALSE;
        for(unsigned i=node->ancestor_first;i<out->ancestors;++i)
            if(out->ancestor[i].address==current) return FALSE;
        NgRouteGuiAncestor *a=&out->ancestor[out->ancestors++];a->address=current;
        ++node->ancestor_count;
        *stage="gui_ancestor_identity";
        if(!ng_route_identity(current,&a->vt) || !read_exact(current+0xF0,&a->parent,8) ||
           !read_exact(current+0xE0,&a->context,8) || !load_probe_pointer(a->context) ||
           !read_exact(current+0xD8,&a->flags,4) ||
           !read_exact(current+0x110,a->alpha_bits,sizeof(a->alpha_bits)) ||
           !read_exact(current+0xE8,&a->data,8)) return FALSE;
        a->flags&=0xFFFFFu;a->name=ng_route_gui_name(current);
        if(!expected_context) expected_context=a->context;
        if(a->context!=expected_context) return FALSE;
        *stage="gui_ancestor_typed_records";
        if(a->data) {
            if(!load_probe_pointer(a->data) ||
               !ach_vector(a->data+0x90,32,64,&a->records,&a->record_count) ||
               !read_exact(a->data+0x98,&a->record_capacity,4) ||
               a->record_capacity<a->record_count || a->record_capacity>4096) return FALSE;
            for(int32_t i=0;i<a->record_count;++i) {
                NgRouteGuiRecord *r=&a->record[i];r->address=a->records+(uintptr_t)i*64u;
                if(!read_exact(r->address+0x38,&r->type,4) ||
                   !read_exact(r->address+0x30,&r->tag,1) ||
                   !read_exact(r->address+0x3C,&r->supplied,1)) return FALSE;
                /* Read no unknown union/getter payload. Tag0/1 bare pointers
                 * are sampled only for these two registered model types. */
                if((r->type==native->lobby_type || r->type==native->game_lobby_type) &&
                   r->supplied==1 && (r->tag==0 || r->tag==1)) {
                    if(!read_exact(r->address,&r->value,8) ||
                       !ng_route_identity(r->value,&r->value_vt)) return FALSE;
                    r->active_pointer_read=1;
                    if(r->type==native->lobby_type &&
                       !ng_route_lobby(r->value,native->handler,&r->lobby)) return FALSE;
                }
            }
        }
        for(unsigned i=0;i<out->roots.tool_dialog_count;++i)
            if(current==out->roots.tool_dialogs[i].parent) ++a->root_member;
        if(a->root_member) {
            if(a->root_member!=1 || a->parent || !object_name_is(current,"_root_")) return FALSE;
            node->root=current;node->context=expected_context;return TRUE;
        }
        *stage="gui_ancestor_reciprocal_parent";
        uintptr_t children[512];uint32_t count=0;unsigned members=0;
        if(!load_probe_pointer(a->parent) || !ng_route_gui_children(a->parent,children,&count)) return FALSE;
        for(uint32_t i=0;i<count;++i) if(children[i]==current) ++members;
        if(members!=1) return FALSE;
        current=a->parent;
    }
    return FALSE;
}

static BOOL ng_route_gui_sample(NgRouteGui *out,const NgRouteSnapshot *native,const char **stage) {
    *stage="gui_roots";
    if(!discover_gui_from_roots_at_mode(target_base+GUI_ROOT_TABLE_RVA,target_base,&out->roots,NULL,TRUE)) return FALSE;
    for(unsigned r=0;r<out->roots.tool_dialog_count;++r) {
        uintptr_t root=out->roots.tool_dialogs[r].parent,context=0,children[512];uint32_t count=0;
        if(!read_exact(root+0xE0,&context,8) || !load_probe_pointer(context) ||
           !ng_route_gui_children(root,children,&count)) return FALSE;
        for(uint32_t i=0;i<count;++i) {
            if(!object_name_is(children[i],"_layer_") && !object_name_is(children[i],"windows_layer")) continue;
            if(out->count>=NG_ROUTE_GUI_LIMIT) return FALSE;
            NgRouteGuiNode *n=&out->node[out->count++];
            n->address=children[i];n->parent=root;n->root=root;n->context=context;
        }
    }
    *stage="gui_attached_layers";
    for(unsigned at=0;at<out->count;++at) {
        out->visited=at+1;
        NgRouteGuiNode *n=&out->node[at];uintptr_t parent=0,context=0,children[512];uint32_t count=0;
        *stage="gui_node_address";
        if(n->depth>48u || !load_probe_pointer(n->address)) return FALSE;
        *stage="gui_node_vtable";
        if(!read_exact(n->address,&n->vt,8) || !load_probe_rva(n->vt)) return FALSE;
        *stage="gui_node_parent";
        if(!read_exact(n->address+0xF0,&parent,8) || parent!=n->parent) return FALSE;
        *stage="gui_node_context";
        if(!read_exact(n->address+0xE0,&context,8) || context!=n->context) return FALSE;
        *stage="gui_node_flags";
        if(!read_exact(n->address+0xD8,&n->flags,4)) return FALSE;
        n->flags&=0xFFFFFu;n->hidden_chain|=(n->flags&8u)!=0;
        n->name=ng_route_gui_name(n->address);
        if(n->name) {
            if(++out->matches[n->name-1]>16u ||
               !ng_route_gui_ancestor(out,n,native,stage)) return FALSE;
        }
        /* The node itself is still sampled and may match a known name.
         * Explicit hidden branches contribute no descendant payloads. */
        if(n->hidden_chain) continue;
        *stage="gui_node_children";
        if(!ng_route_gui_children(n->address,children,&count)) return FALSE;
        n->children=count;n->children_read=1;
        *stage="gui_node_limit";
        if((count && n->depth>=48u) || count>NG_ROUTE_GUI_LIMIT-out->count) return FALSE;
        for(uint32_t i=0;i<count;++i) {
            *stage="gui_node_duplicate";
            for(unsigned j=0;j<out->count;++j) if(out->node[j].address==children[i]) return FALSE;
            NgRouteGuiNode *child=&out->node[out->count++];
            child->address=children[i];child->parent=n->address;child->root=n->root;child->context=n->context;
            child->depth=n->depth+1;child->hidden_chain=n->hidden_chain;
        }
    }
    return gui_roots_match_found_at(target_base+GUI_ROOT_TABLE_RVA,&out->roots);
}

static BOOL ng_route_gui_owner_sample(NgRouteGui *out,const NgRouteSnapshot *native,const char **stage) {
    *stage="lobby_owner_roots";
    if(!native->lobby.typed || !native->lobby.owner ||
       !discover_gui_from_roots_at_mode(target_base+GUI_ROOT_TABLE_RVA,target_base,&out->roots,NULL,TRUE)) return FALSE;
    NgRouteGuiNode *n=&out->node[0];out->count=out->visited=1;n->address=native->lobby.owner;
    *stage="lobby_owner_parent";
    if(!read_exact(n->address+0xF0,&n->parent,8) ||
       !ng_route_gui_ancestor(out,n,native,stage)) return FALSE;
    const NgRouteGuiAncestor *a=&out->ancestor[0];
    n->vt=a->vt;n->flags=a->flags;n->name=a->name;
    *stage="lobby_owner_supplied_record";
    unsigned supplied_matches=0;
    for(int32_t i=0;i<a->record_count;++i) {
        const NgRouteGuiRecord *r=&a->record[i];
        if(r->type!=native->lobby_type) continue;
        if(++supplied_matches!=1 || r->tag!=1 || r->supplied!=1 ||
           !r->active_pointer_read || r->value!=native->lobby.model ||
           !r->lobby.typed || r->lobby.owner!=n->address) return FALSE;
    }
    if(supplied_matches!=1) return FALSE;
    if(n->name) ++out->matches[n->name-1];
    for(unsigned i=0;i<n->ancestor_count;++i) n->hidden_chain|=(out->ancestor[i].flags&8u)!=0;
    return gui_roots_match_found_at(target_base+GUI_ROOT_TABLE_RVA,&out->roots);
}

static void ng_route_print_lobby(const char *label,const NgRouteLobby *lobby,uintptr_t widget) {
    printf("%s model=%llx primary_vt_rva=%llx secondary_vt_rva=%llx typed=%u expected_name=%u owner=%llx owner_vt_rva=%llx owner_widget_compared=%d owner_same_widget=%d handler=%llx handler_vt_rva=%llx handler_known=%u handler_view=%llx backlink=%u same_canonical_handler=%u arbitrary_payloads_printed=0\n",
        label,(unsigned long long)lobby->model,(unsigned long long)load_probe_rva(lobby->vt),
        (unsigned long long)load_probe_rva(lobby->secondary),lobby->typed,lobby->name_expected,
        (unsigned long long)lobby->owner,(unsigned long long)load_probe_rva(lobby->owner_vt),
        widget!=0,widget && lobby->owner==widget,(unsigned long long)lobby->handler,
        (unsigned long long)load_probe_rva(lobby->handler_vt),lobby->handler_known,
        (unsigned long long)lobby->handler_view,lobby->handler_backlink,lobby->same_handler);
}

int main(int argc,char **argv) {
    ULONGLONG parsed_pid=0,expected=0;int result=1;const char *stage="args";
    NgRouteSnapshot sample[2]={0};NgRouteGui *gui=NULL;
    BOOL owner_only=argc==4 && !strcmp(argv[3],"--lobby-owner");
    BOOL with_gui=owner_only || (argc==4 && !strcmp(argv[3],"--gui-whitelist"));
    if((argc!=3 && !with_gui) || !load_probe_number(argv[1],UINT32_MAX,&parsed_pid) ||
       !parsed_pid || !load_probe_number(argv[2],UINT64_MAX,&expected) || !expected) return 1;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)parsed_pid);
    if(!target_handle) return 2;
    if(!load_probe_same_process(expected)) {result=2;goto done;}
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)parsed_pid);
    if(snap==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL ok=Module32FirstW(snap,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    if(ok) {target_base=(uintptr_t)module.modBaseAddr;load_probe_image_size=module.modBaseSize;}
    CloseHandle(snap);
    if(!ok || !load_probe_image_size || !exact_game_hash()) {result=4;goto done;}
    if(!ng_route_sample(&sample[0],&stage) || !ng_route_sample(&sample[1],&stage)) {result=5;goto failure;}
    stage="stable_identity";
    if(memcmp(&sample[0],&sample[1],sizeof(sample[0])) || !load_probe_same_process(expected)) {result=6;goto failure;}
    if(with_gui) {
        gui=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*gui));
        if(!gui) {result=7;goto done;}
        if(!(owner_only?ng_route_gui_owner_sample(&gui[0],&sample[0],&stage):ng_route_gui_sample(&gui[0],&sample[0],&stage)) ||
           !(owner_only?ng_route_gui_owner_sample(&gui[1],&sample[0],&stage):ng_route_gui_sample(&gui[1],&sample[0],&stage)) ||
           memcmp(&gui[0],&gui[1],sizeof(gui[0])) ||
           !ng_route_sample(&sample[1],&stage) || memcmp(&sample[0],&sample[1],sizeof(sample[0])) ||
           !load_probe_same_process(expected)) {result=8;goto failure;}
    }
    const NgRouteSnapshot *s=&sample[0];
    printf("NEW_GAME_ROUTE pid=%llu creation=%llu app=%llx app_vt_rva=%llx app_virtual80_rva=%llx app_virtual140_rva=%llx idler=%llx idler_vt_rva=%llx idler_state=%llx idler_state_vt_rva=%llx app_state=%llx app_state_vt_rva=%llx exact_exe=1 stable=1 samples=2 ready_gui_not_inferred=1 native_calls=0 payloads_read=0 gui_read=%d heap_scan=0\n",
        parsed_pid,expected,(unsigned long long)s->app,(unsigned long long)load_probe_rva(s->app_vt),
        (unsigned long long)load_probe_rva(s->app_virtual80),(unsigned long long)load_probe_rva(s->app_virtual140),
        (unsigned long long)s->idler,(unsigned long long)load_probe_rva(s->idler_vt),
        (unsigned long long)s->idler_state,(unsigned long long)load_probe_rva(s->idler_state_vt),
        (unsigned long long)s->app_state,(unsigned long long)load_probe_rva(s->app_state_vt),with_gui);
    printf("NEW_GAME_ROUTE_LOBBY_MODEL gfx=%llx gfx_vt_rva=%llx raw_handler=%llx raw_handler_vt_rva=%llx canonical_handler=%llx primary_vt_rva=%llx secondary_vt_rva=%llx typed=%u phase=%u native_IsLobbyOpen_equivalent=%d ready_gui_not_inferred=1 payloads_read=0 native_calls=0\n",
        (unsigned long long)s->gfx,(unsigned long long)load_probe_rva(s->gfx_vt),
        (unsigned long long)s->handler_raw,(unsigned long long)load_probe_rva(s->handler_raw_vt),
        (unsigned long long)s->handler,(unsigned long long)load_probe_rva(s->handler_vt),
        (unsigned long long)load_probe_rva(s->handler_secondary_vt),s->handler_typed,s->handler_phase,
        s->handler_typed && s->handler_phase==1);
    printf("NEW_GAME_ROUTE_LOBBY_TYPES lobby_type=%u lobby_global_rva=8432b6c game_lobby_type=%u game_lobby_global_rva=8416a04 samples=2\n",s->lobby_type,s->game_lobby_type);
    ng_route_print_lobby("NEW_GAME_ROUTE_LOBBY_VIEW",&s->lobby,0);
    if(gui) {
        static const char *names[4]={"lobby_country_list","lobby_left_panel","HUD TopBar","lobbyview"};
        printf("NEW_GAME_ROUTE_GUI roots=%u nodes=%u country_list_matches=%u left_panel_matches=%u topbar_matches=%u lobby_view_matches=%u ancestors=%u owner_only=%d stable=1 names_whitelisted=1 text_payloads_read=0 ready_ui_not_inferred=1\n",
            gui[0].roots.tool_dialog_count,gui[0].count,gui[0].matches[0],gui[0].matches[1],gui[0].matches[2],gui[0].matches[3],gui[0].ancestors,owner_only);
        for(unsigned i=0;i<gui[0].count;++i) {
            const NgRouteGuiNode *n=&gui[0].node[i];if(!n->name && !owner_only) continue;
            const char *match_name=n->name?names[n->name-1]:"typed_lobby_owner";
            printf("NEW_GAME_ROUTE_GUI_MATCH name=%s widget=%llx parent=%llx root=%llx context=%llx vt_rva=%llx flags=%x ancestor_hidden_bit8=%u children=%u children_read=%u typed_model_not_assumed=1\n",
                match_name,(unsigned long long)n->address,(unsigned long long)n->parent,
                (unsigned long long)n->root,(unsigned long long)n->context,(unsigned long long)load_probe_rva(n->vt),
                n->flags,n->hidden_chain,n->children,n->children_read);
            for(unsigned d=0;d<n->ancestor_count;++d) {
                const NgRouteGuiAncestor *a=&gui[0].ancestor[n->ancestor_first+d];
                printf("NEW_GAME_ROUTE_GUI_ANCESTOR match=%s depth=%u widget=%llx parent=%llx context=%llx vt_rva=%llx flags=%x alpha_bits=%x,%x name_match=%u root_member=%u data=%llx records=%llx count=%d capacity=%d text_payloads_read=0\n",
                    match_name,d,(unsigned long long)a->address,(unsigned long long)a->parent,
                    (unsigned long long)a->context,(unsigned long long)load_probe_rva(a->vt),a->flags,
                    a->alpha_bits[0],a->alpha_bits[1],a->name,a->root_member,(unsigned long long)a->data,
                    (unsigned long long)a->records,a->record_count,a->record_capacity);
                for(int32_t r=0;r<a->record_count;++r) {
                    const NgRouteGuiRecord *rec=&a->record[r];
                    printf("NEW_GAME_ROUTE_GUI_RECORD widget=%llx index=%d record=%llx type=%u tag=%u supplied=%u active_pointer_read=%u model=%llx model_vt_rva=%llx same_native_lobby_model=%d private_payloads_read=0\n",
                        (unsigned long long)a->address,r,(unsigned long long)rec->address,rec->type,
                        rec->tag,rec->supplied,rec->active_pointer_read,(unsigned long long)rec->value,
                        (unsigned long long)load_probe_rva(rec->value_vt),rec->active_pointer_read && rec->value==s->lobby.model);
                    if(rec->active_pointer_read && rec->type==s->lobby_type)
                        ng_route_print_lobby("NEW_GAME_ROUTE_GUI_RECORD_LOBBY",&rec->lobby,a->address);
                }
            }
        }
    }
    result=0;goto done;
failure:
    printf("NEW_GAME_ROUTE_FAIL stage=%s stable=0 ready_gui_not_inferred=1 native_calls=0 payloads_read=0 gui_requested=%d\n",stage,with_gui);
    {
        NgRouteSnapshot diagnostic[2]={0};const char *native_stage="native_diagnostic";
        BOOL a=ng_route_sample(&diagnostic[0],&native_stage);
        BOOL b=a && ng_route_sample(&diagnostic[1],&native_stage);
        BOOL stable=a && b && !memcmp(&diagnostic[0],&diagnostic[1],sizeof(diagnostic[0])) && load_probe_same_process(expected);
        const NgRouteSnapshot *d=&diagnostic[0];
        printf("NEW_GAME_ROUTE_MODEL_DIAGNOSTIC success=%d native_identity_stable=%d gui_identity_stable=0 app=%llx app_vt_rva=%llx idler=%llx idler_vt_rva=%llx idler_state_vt_rva=%llx gfx=%llx gfx_vt_rva=%llx handler_raw=%llx raw_handler_vt_rva=%llx handler=%llx primary_vt_rva=%llx secondary_vt_rva=%llx typed=%u phase=%u native_IsLobbyOpen_equivalent=%d ready_ui_not_inferred=1\n",
            a && b,stable,(unsigned long long)d->app,(unsigned long long)load_probe_rva(d->app_vt),
            (unsigned long long)d->idler,(unsigned long long)load_probe_rva(d->idler_vt),
            (unsigned long long)load_probe_rva(d->idler_state_vt),(unsigned long long)d->gfx,
            (unsigned long long)load_probe_rva(d->gfx_vt),(unsigned long long)d->handler_raw,
            (unsigned long long)load_probe_rva(d->handler_raw_vt),(unsigned long long)d->handler,
            (unsigned long long)load_probe_rva(d->handler_vt),(unsigned long long)load_probe_rva(d->handler_secondary_vt),
            d->handler_typed,d->handler_phase,d->handler_typed && d->handler_phase==1);
        ng_route_print_lobby("NEW_GAME_ROUTE_LOBBY_VIEW_DIAGNOSTIC",&d->lobby,0);
        SecureZeroMemory(diagnostic,sizeof(diagnostic));
    }
    if(gui) for(unsigned g=0;g<2;++g) {
        unsigned at=gui[g].visited?gui[g].visited-1:0;
        const NgRouteGuiNode *n=&gui[g].node[at];
        uintptr_t parent=0,context=0,children[512];uint32_t flags=0,count=0;
        BOOL p=load_probe_pointer(n->address) && read_exact(n->address+0xF0,&parent,8);
        BOOL c=load_probe_pointer(n->address) && read_exact(n->address+0xE0,&context,8);
        BOOL f=load_probe_pointer(n->address) && read_exact(n->address+0xD8,&flags,4);
        BOOL k=load_probe_pointer(n->address) && ng_route_gui_children(n->address,children,&count);
        printf("NEW_GAME_ROUTE_GUI_FAIL sample=%u roots=%u nodes=%u visited=%u current=%llx expected_parent=%llx actual_parent=%llx parent_read=%d root=%llx expected_context=%llx actual_context=%llx context_read=%d vt_rva=%llx flags=%x flags_read=%d bounded_children=%u children_read=%d depth=%u public_text_payloads_read=0\n",
            g,gui[g].roots.tool_dialog_count,gui[g].count,gui[g].visited,
            (unsigned long long)n->address,(unsigned long long)n->parent,(unsigned long long)parent,p,
            (unsigned long long)n->root,(unsigned long long)n->context,(unsigned long long)context,c,
            (unsigned long long)load_probe_rva(n->vt),flags&0xFFFFFu,f,count,k,n->depth);
    }
done:
    if(gui) {SecureZeroMemory(gui,2u*sizeof(*gui));HeapFree(GetProcessHeap(),0,gui);}
    SecureZeroMemory(sample,sizeof(sample));CloseHandle(target_handle);target_handle=NULL;return result;
}
