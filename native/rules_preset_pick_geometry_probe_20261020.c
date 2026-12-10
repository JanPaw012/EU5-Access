/* One new metadata experiment over the already reviewed MRW scaffold.
 * The old main/measure are NOT called. No production or old probe is edited. */
#define main rpg20_unexecuted_frozen_rph20_main
#include "rules_preset_pick_hit_probe_20261020.c"
#undef main

#define RPG20_PATH_COUNT 8u
#define RPG20_PRIORITY_LIMIT 8u
typedef struct Rpg20Node {
    MgrNode node;
    float position[2],size[2],scale[2];
    unsigned char mode[2];
    uintptr_t point_test,material,material_vtable,material_method,material_mask,material_owner;
    unsigned slot,canvas_source,canvas_result,material_kind,material_read_mask;
} Rpg20Node;
typedef struct Rpg20Context {
    LoadGameVector vector[3];
    uintptr_t entry[3][RPG20_PRIORITY_LIMIT],focus[2],capture[3],special;
    uint32_t flags[3][RPG20_PRIORITY_LIMIT],counts[4];
    unsigned role[3][RPG20_PRIORITY_LIMIT],modal_fallback_role;
    MgrNode special_node;
} Rpg20Context;
typedef struct Rpg20Metadata {
    Rph20Path path[2];
    Rpg20Node node[2][RPG20_PATH_COUNT];
    Rpg20Context context;
    unsigned root_lobby_slot,root_mrw_slot,stage,kind,index,reason,observed_rva;
    BOOL binding,enabled,surface,full;
} Rpg20Metadata;
static unsigned rpg20_metadata_ready;
enum {RPG20_INPUT=1,RPG20_PATH,RPG20_CLASS,RPG20_HEADER,RPG20_READ,
    RPG20_CANVAS,RPG20_MEMBERSHIP,RPG20_MATERIAL,RPG20_VECTOR,RPG20_UNKNOWN_ROLE};
static BOOL rpg20_fail(Rpg20Metadata *m,unsigned reason) {m->reason=reason;return FALSE;}
static unsigned rpg20_role(const Rph20Source *s,uintptr_t at) {
    if(!at)return 0u;
    if(at==s->layout.node[MRW_CLOSE_BUTTON].widget)return 1u;
    if(at==s->layout.node[MRW_WINDOW].widget)return 2u;
    if(at==s->layout.view.window)return 3u;
    if(at==s->layout.view.root)return 4u;
    if(at==s->layout.view.layer)return 5u;
    if(at==s->map.layout.proof.layer)return 6u;
    if(at==s->map.layout.proof.owner)return 7u;
    if(at==s->map.layout.proof.modal)return 8u;
    if(at==s->map.layout.proof.tool)return 9u;
    return 0u;
}
static BOOL rpg20_class(uintptr_t vt) {
    return vt==target_base+WIDGET_VTABLE_RVA || vt==target_base+UBER_WIDGET_VTABLE_RVA ||
        vt==target_base+WINDOW_VTABLE_RVA || vt==target_base+BUTTON_VTABLE_RVA ||
        vt==target_base+0x630FE00u || vt==target_base+0x630F7E0u;
}
static BOOL rpg20_slot(const MgrNode *parent,uintptr_t child,unsigned *out) {
    unsigned matches=0,slot=UINT32_MAX;
    for(unsigned i=0;i<parent->count;++i) {
        uintptr_t at=0;if(!read_exact(parent->children+(uintptr_t)i*8u,&at,8))return FALSE;
        if(at==child){++matches;slot=i;}
    }
    if(matches!=1u)return FALSE;*out=slot;return TRUE;
}
/* The full source already read canvas for all MRW nodes and the Rules/root
 * ancestry. Reuse that exact current sample inside this outer dependency
 * scope; only the separately typed lobby-hit ancestors need a new TNC read. */
static BOOL rpg20_canvas(const Rph20Source *s,Rpg20Node *out) {
    const MgrNode *current=NULL;
    for(unsigned i=0;i<MRW_NODE_COUNT;++i)
        if(s->layout.node[i].widget==out->node.widget){current=&s->layout.node[i];out->canvas_source=1u;break;}
    if(!current)for(unsigned i=0;i<s->layout.view.path_count;++i)
        if(s->layout.view.path[i].widget==out->node.widget){current=&s->layout.view.path[i];out->canvas_source=2u;break;}
    if(current) {
        const TncState *c=&current->canvas;
        if(current->vtable!=out->node.vtable || current->parent!=out->node.parent ||
           current->context!=out->node.context || current->flags!=out->node.flags ||
           c->widget!=out->node.widget || c->vtable!=out->node.vtable ||
           c->context!=out->node.context || c->flags!=out->node.flags)return FALSE;
        out->node.canvas=*c;out->canvas_result=TNC_OK;return TRUE;
    }
    out->canvas_source=3u;
    out->canvas_result=tnc_current(mgr_canvas_read,NULL,s->layout.view.context,out->node.widget,
                                  !(out->node.flags&8u),&out->node.canvas);
    return out->canvas_result==TNC_OK;
}
static BOOL rpg20_node(const Rph20Source *s,const MgrNode *header,Rpg20Node *out,Rpg20Metadata *m) {
    out->node=*header;out->slot=UINT32_MAX;
    m->observed_rva=rph20_rva(header->vtable);
    if(!rpg20_class(header->vtable))return rpg20_fail(m,RPG20_CLASS);
    uintptr_t at=header->widget;
    if(!read_exact(at+0x118u,out->scale,8) || !read_exact(at+0x120u,out->position,8) ||
       !read_exact(at+0x130u,out->size,8) || !read_exact(at+0x151u,out->mode,2) ||
       !read_exact(header->vtable+0x58u,&out->point_test,8))return rpg20_fail(m,RPG20_READ);
    BOOL material_point=header->vtable==target_base+BUTTON_VTABLE_RVA || header->vtable==target_base+WINDOW_VTABLE_RVA;
    if(out->point_test!=target_base+(material_point?0x30EA0C0u:0xDBAB20u))return rpg20_fail(m,RPG20_CLASS);
    if(!rpg20_canvas(s,out))return rpg20_fail(m,RPG20_CANVAS);
    /* Only the actual two leaf BUTTONs need this material query. Ancestor
     * Window tests cannot stop child traversal when their 20000 bit is set;
     * record their geometry/point-test method, without following material. */
    if(m->index!=0u || header->vtable!=target_base+BUTTON_VTABLE_RVA)return TRUE;
    if(!read_exact(at+0xD0u,&out->material,8))return rpg20_fail(m,RPG20_READ);
    out->material_read_mask=1u;
    if(!ld_pointer(out->material) || !read_exact(out->material,&out->material_vtable,8) ||
       !rph20_rva(out->material_vtable) || out->material_vtable>target_base+rph20_image_size-0x38u ||
       !read_exact(out->material_vtable+0x30u,&out->material_method,8))return rpg20_fail(m,RPG20_MATERIAL);
    out->material_read_mask|=6u;
    const uintptr_t mask_offset=0x238u,owner_offset=0xA0u;
    if(out->material_method!=target_base+0x32BDEC0u) {
        m->observed_rva=rph20_rva(out->material_method);return rpg20_fail(m,RPG20_MATERIAL);
    }
    out->material_kind=1u;
    /* Read only the two known pointer slots. Never follow either pointer,
     * sample a texture, read material payload, or invoke the predicate. */
    if(out->material>UINTPTR_MAX-mask_offset || out->material>UINTPTR_MAX-owner_offset ||
       !read_exact(out->material+mask_offset,&out->material_mask,8) ||
       !read_exact(out->material+owner_offset,&out->material_owner,8))return rpg20_fail(m,RPG20_READ);
    out->material_read_mask|=24u;return TRUE;
}
static BOOL rpg20_context(const Rph20Source *s,Rpg20Metadata *m) {
    Rpg20Context *c=&m->context;uintptr_t context=s->layout.view.context;
    const unsigned count_offset[4]={0x2FCu,0x314u,0x2E4u,0x1CCu};
    const unsigned vector_offset[3]={0x2F0u,0x308u,0x2C0u};
    for(unsigned i=0;i<4u;++i)
        if(!read_exact(context+count_offset[i],&c->counts[i],4))return rpg20_fail(m,RPG20_READ);
    for(unsigned i=0;i<3u;++i) {
        m->index=i;
        if(!ld_vector(context+vector_offset[i],i==2u?2u:RPG20_PRIORITY_LIMIT,8u,&c->vector[i]))return rpg20_fail(m,RPG20_VECTOR);
        if(i<2u && (uint32_t)c->vector[i].count!=c->counts[i])return rpg20_fail(m,RPG20_VECTOR);
        if(i==2u && memcmp(&c->vector[i],&s->map.layout.proof.modals,sizeof(c->vector[i])))return rpg20_fail(m,RPG20_VECTOR);
        for(unsigned j=0;j<(unsigned)c->vector[i].count;++j) {
            uintptr_t entry=0;
            if(!read_exact(c->vector[i].array+(uintptr_t)j*8u,&entry,8) || !ld_pointer(entry))return rpg20_fail(m,RPG20_READ);
            for(unsigned k=0;k<j;++k)if(c->entry[i][k]==entry)return rpg20_fail(m,RPG20_VECTOR);
            c->entry[i][j]=entry;c->role[i][j]=rpg20_role(s,entry);
            if(!c->role[i][j])return rpg20_fail(m,RPG20_UNKNOWN_ROLE);
            if(!read_exact(entry+0xD8u,&c->flags[i][j],4))return rpg20_fail(m,RPG20_READ);
        }
    }
    c->modal_fallback_role=4u;
    for(int32_t j=c->vector[2].count-1;j>=0;--j)
        if(!(c->flags[2][j]&8u)){c->modal_fallback_role=c->role[2][j];break;}
    if(!read_exact(context+0x118u,&c->focus[0],8) || !read_exact(context+0x120u,&c->focus[1],8) ||
       !read_exact(context+0x130u,&c->capture[0],8) || !read_exact(context+0x148u,&c->capture[1],8) ||
       !read_exact(context+0x150u,&c->capture[2],8) || !read_exact(context+0xE0u,&c->special,8))return rpg20_fail(m,RPG20_READ);
    uintptr_t vt=0;
    if(!ld_pointer(c->special) || !read_exact(c->special,&vt,8) || vt!=target_base+WIDGET_VTABLE_RVA ||
       !mgr_node(c->special,context,&c->special_node))return rpg20_fail(m,RPG20_CLASS);
    return TRUE;
}
static BOOL rpg20_metadata(const Rph20Source *s,Rpg20Metadata *m) {
    MrwBinding close={0};m->stage=1u;
    if(!s->loaded || !s->layout.shown || s->layout.view.root!=rph20_historical_root ||
       !mrw_binding(&s->layout,MRW_CLOSE,&close) || close.button!=rph20_historical_target ||
       !rph20_historical_hit)return rpg20_fail(m,RPG20_INPUT);
    m->binding=TRUE;m->enabled=close.enabled;m->surface=rph20_surface(s,close.button);
    m->stage=2u;
    if(!rph20_target_path(&s->layout,close.button) ||
       !rph20_path(s,close.button,&m->path[0]) || !rph20_path(s,rph20_historical_hit,&m->path[1]))return rpg20_fail(m,RPG20_PATH);
    if(m->path[0].count!=RPG20_PATH_COUNT || m->path[1].count!=RPG20_PATH_COUNT)return rpg20_fail(m,RPG20_PATH);
    m->stage=3u;
    for(unsigned kind=0;kind<2u;++kind)for(unsigned i=0;i<RPG20_PATH_COUNT;++i) {
        m->kind=kind+1u;m->index=i;
        if(!rpg20_node(s,&m->path[kind].node[i],&m->node[kind][i],m))return FALSE;
        if(i+1u<RPG20_PATH_COUNT &&
           !rpg20_slot(&m->path[kind].node[i+1u],m->path[kind].node[i].widget,&m->node[kind][i].slot))return rpg20_fail(m,RPG20_MEMBERSHIP);
    }
    m->stage=4u;m->kind=0u;m->index=0u;
    const NgLobbyChildren *root=&s->map.layout.proof.root_children;
    const MgrNode *header=&m->path[0].node[RPG20_PATH_COUNT-1u];
    if(root->array!=header->children || root->count!=header->count ||
       memcmp(header,&m->path[1].node[RPG20_PATH_COUNT-1u],sizeof(*header)))return rpg20_fail(m,RPG20_HEADER);
    unsigned lobby=0,mrw=0;m->root_lobby_slot=m->root_mrw_slot=UINT32_MAX;
    for(unsigned i=0;i<root->count;++i) {
        if(root->child[i]==s->map.layout.proof.layer){++lobby;m->root_lobby_slot=i;}
        if(root->child[i]==s->layout.view.layer){++mrw;m->root_mrw_slot=i;}
    }
    if(lobby!=1u || mrw!=1u)return rpg20_fail(m,RPG20_MEMBERSHIP);
    m->stage=5u;
    if(!rpg20_context(s,m))return FALSE;
    m->full=TRUE;m->stage=m->kind=m->index=m->reason=m->observed_rva=0u;return TRUE;
}
static void rpg20_print_node(unsigned round,unsigned kind,unsigned index,const Rpg20Node *n) {
    uint32_t position[2],size[2],scale[2];
    memcpy(position,n->position,8);memcpy(size,n->size,8);memcpy(scale,n->scale,8);
    const TncState *c=&n->node.canvas;
    printf("RPG20_NODE round=%u kind=%u index=%u role_source=1 vt_rva=%X flags=%X parent_slot=%u count=%u capacity=%u raw_position=%08X,%08X raw_size=%08X,%08X raw_scale=%08X,%08X mode151=%u mode152=%u point_test_rva=%X canvas_source=%u canvas_result=%u canvas_index=%d transition0=%d transition1=%d active00=%u active01=%u active10=%u active11=%u material_queried=%u material_kind=%u material_read_mask=%u material_present=%u material_vt_rva=%X material_method_rva=%X mask_present=%u owner_equals_widget=%u owner_pointer_followed=0 mask_pointer_followed=0 computed_native_rect=0 material_hit_proof=0\n",
        round,kind,index,rph20_rva(n->node.vtable),n->node.flags,n->slot,n->node.count,n->node.capacity,
        position[0],position[1],size[0],size[1],scale[0],scale[1],n->mode[0],n->mode[1],rph20_rva(n->point_test),
        n->canvas_source,n->canvas_result,c->index,c->transition[0],c->transition[1],c->active[0][0],c->active[0][1],c->active[1][0],c->active[1][1],
        (n->material_read_mask&1u)!=0u,n->material_kind,n->material_read_mask,n->material!=0,rph20_rva(n->material_vtable),rph20_rva(n->material_method),n->material_mask!=0,n->material_owner==n->node.widget);
}
static void rpg20_print(unsigned round,const Rph20Source *s,const Rpg20Metadata *m) {
    const Rpg20Context *c=&m->context;
    printf("RPG20_CURRENT round=%u source_ready=1 binding=%u enabled=%u surface=%u target_path_count=%u hit_path_count=%u root_count=%u root_lobby_slot=%u root_mrw_slot=%u target_layer_is_mrw=%u hit_layer_is_lobby=%u native_order_reverse=1 current_classification_only=1 historical_atomic_proof=0 native_pick_proof=0\n",
        round,m->binding,m->enabled,m->surface,m->path[0].count,m->path[1].count,m->path[0].node[7].count,m->root_lobby_slot,m->root_mrw_slot,
        m->path[0].node[6].widget==s->layout.view.layer,m->path[1].node[6].widget==s->map.layout.proof.layer);
    printf("RPG20_CONTEXT round=%u priority2F0=%d priority308=%d modal_count=%d modal_capacity=%d modal_fallback_role=%u counter2E4=%u popup_count=%u focus118_present=%u focus118_role=%u focus120_present=%u focus120_role=%u capture130_present=%u capture148_present=%u capture150_present=%u special_vt_rva=%X special_flags=%X special_count=%u special_parent_is_root=%u special_pick_proof=0 context_dispatch_proof=0\n",
        round,c->vector[0].count,c->vector[1].count,c->vector[2].count,c->vector[2].capacity,c->modal_fallback_role,c->counts[2],c->counts[3],
        c->focus[0]!=0,rpg20_role(s,c->focus[0]),c->focus[1]!=0,rpg20_role(s,c->focus[1]),c->capture[0]!=0,c->capture[1]!=0,c->capture[2]!=0,
        rph20_rva(c->special_node.vtable),c->special_node.flags,c->special_node.count,c->special_node.parent==s->layout.view.root);
    for(unsigned vector=0;vector<3u;++vector)for(unsigned i=0;i<(unsigned)c->vector[vector].count;++i)
        printf("RPG20_PRIORITY round=%u vector=%u index=%u role=%u flags=%X hidden=%u pointer_payload=0\n",round,vector,i,c->role[vector][i],c->flags[vector][i],(c->flags[vector][i]&8u)!=0u);
    for(unsigned kind=0;kind<2u;++kind)for(unsigned i=0;i<RPG20_PATH_COUNT;++i)rpg20_print_node(round,kind+1u,i,&m->node[kind][i]);
}
static BOOL rpg20_measure(unsigned round,const Rph20Source *expected,LARGE_INTEGER frequency) {
    rph20_reset();BOOL complete=FALSE,coherent=FALSE;LARGE_INTEGER start,end;QueryPerformanceCounter(&start);
    Rph20Source *pair=calloc(2u,sizeof(*pair));Rpg20Metadata *m=calloc(2u,sizeof(*m));
    if(!pair || !m)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    __try {
        if(!rph20_source_sample(1u,&expected->map,&expected->layout,&pair[0]) || !pair[0].layout.shown ||
           !rpg20_metadata(&pair[0],&m[0]) || !rpg20_metadata(&pair[0],&m[1]) || memcmp(&m[0],&m[1],sizeof(*m)) ||
           !rph20_source_sample(1u,&expected->map,&expected->layout,&pair[1]) || !rph20_source_equal(&pair[0],&pair[1]))__leave;
        complete=TRUE;
    } __finally {coherent=mrr_finish(scope,complete,expected->layout.view.context);}
done:
    QueryPerformanceCounter(&end);
    printf("RPG20_METADATA round=%u observations_complete=%u coherent=%u final2=%u stage=%u kind=%u index=%u metadata_reason=%u observed_rva=%X target_path_reason=%u hit_path_reason=%u view_stage=%ld busy=%u elapsed_us=%llu ranges=%u bytes=%u reason=%u failure_index=%u pass=%u foreground_proof=0 native_pick_proof=0 historical_request_proof=0\n",
        round,complete,coherent,coherent,m?m[0].stage:0u,m?m[0].kind:0u,m?m[0].index:0u,m?m[0].reason:0u,m?m[0].observed_rva:0u,
        m?m[0].path[0].reason:0u,m?m[0].path[1].reason:0u,(long)mgr_view_failure_stage,mgr_view_busy,
        (unsigned long long)((end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart),rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(coherent && m[0].full){++rpg20_metadata_ready;rpg20_print(round,&pair[0],&m[0]);}
    if(pair){SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);}
    if(m){SecureZeroMemory(m,2u*sizeof(*m));free(m);}return coherent;
}
int main(int argc,char **argv) {
    if(argc!=11 || strcmp(argv[3],"--preset-pick-geometry-v1"))return 1;
    uint64_t pid=0,creation=0,target=0,hit=0,root=0;
    if(!rph20_number(argv[1],10u,&pid) || pid!=RPH20_PID ||
       !rph20_number(argv[2],10u,&creation) || creation!=RPH20_CREATION ||
       !rph20_number(argv[4],16u,&target) || !ld_pointer((uintptr_t)target) ||
       !rph20_number(argv[5],16u,&hit) || !ld_pointer((uintptr_t)hit) ||
       !rph20_number(argv[6],10u,&rph20_historical_token) || !rph20_historical_token ||
       !rph20_number(argv[7],16u,&root) || !ld_pointer((uintptr_t)root) ||
       !rph20_bits(argv[8],rph20_screen,4u) || !rph20_bits(argv[9],rph20_point,2u) || !rph20_bits(argv[10],rph20_local,2u))return 1;
    rph20_historical_target=(uintptr_t)target;rph20_historical_hit=(uintptr_t)hit;rph20_historical_root=(uintptr_t)root;
    target_id=RPH20_PID;target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !rph20_modules() || !exact_game_hash())goto done;
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0)goto done;
    printf("RPG20_BEGIN session_pinned=1 installed_core=76DA max_cycles=8 stop_coherent=2 max_ms=15000 max_reads=3000000 max_bytes=100663296 historical_token=%llu historical_target=%llx historical_hit=%llx historical_root=%llx active_variant_only=1 ordinary_snapshot_fallback=0 diagnostic_foreground_stub=1 foreground_proof=0 resident_ticket_proof=0 generation_proof=0 historical_request_proof=0 pdb=0 own_layout=0 title=0 preset_name=0 private_payload=0 native_calls=0 native_pick=0 input=0 target_writes=0\n",
        (unsigned long long)rph20_historical_token,(unsigned long long)target,(unsigned long long)hit,(unsigned long long)root);
    printf("RPG20_LOG_ARGUMENTS screen=%08X,%08X,%08X,%08X point=%08X,%08X local=%08X,%08X historical_only=1 current_geometry_below=1 computed_native_rect=0\n",
        rph20_screen[0],rph20_screen[1],rph20_screen[2],rph20_screen[3],rph20_point[0],rph20_point[1],rph20_local[0],rph20_local[1]);
    unsigned cycles=0;Rph20Source *source=calloc(1u,sizeof(*source)),*out=calloc(1u,sizeof(*out));
    if(!source || !out){free(source);free(out);goto done;}
    for(;cycles<8u && rpg20_metadata_ready<2u && GetTickCount()-probe_started<14000u;++cycles) {
        MapDocument anchor={0};MrwLayout layout={0};rph20_reset();BOOL ready=rph20_bootstrap(&anchor,&layout);
        printf("RPG20_BOOTSTRAP round=%u ready=%u stage=%u view_stage=%ld busy=%u reason=%u index=%u pass=%u\n",cycles,ready,rph20_stage,(long)mgr_view_failure_stage,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
        if(ready) {
            MrwNavigation before={0},after={0};MrwReadDisplay display={0};rph20_reset();
            BOOL valid=rph20_read(1u,&anchor,&layout,source) && rph20_navigation_read(1u,source,&before,NAV_BACK,out,&after,&display) &&
                out->layout.shown && !display.title[0] && !display.name[0];
            printf("RPG20_RETURN round=%u ready=%u final2=%u view_stage=%ld busy=%u reason=%u index=%u pass=%u private_payload=0 native_calls=0\n",cycles,valid,valid,(long)mgr_view_failure_stage,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
            if(valid)(void)rpg20_measure(cycles,out,frequency);
            SecureZeroMemory(&display,sizeof(display));SecureZeroMemory(&after,sizeof(after));
        }
        SecureZeroMemory(source,sizeof(*source));SecureZeroMemory(out,sizeof(*out));SecureZeroMemory(&mgr_job,sizeof(mgr_job));
        SecureZeroMemory(&anchor,sizeof(anchor));SecureZeroMemory(&layout,sizeof(layout));
        if(cycles+1u<8u && rpg20_metadata_ready<2u && GetTickCount()-probe_started<14000u)Sleep(25u);
    }
    SecureZeroMemory(source,sizeof(*source));SecureZeroMemory(out,sizeof(*out));free(source);free(out);
    if(WaitForSingleObject(target_handle,0)!=WAIT_TIMEOUT || !rph20_modules() || !exact_game_hash() ||
       !GetProcessTimes(target_handle,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("RPG20_END cycles=%u full_metadata_ready=%u elapsed_ms=%lu reads=%llu bytes=%llu budget_refused=%u own_core_read_refused=%u session_post=1 exact_exe_post=1 loaded_core_post=1 native_calls=0 input=0 target_writes=0\n",
        cycles,rpg20_metadata_ready,(unsigned long)(GetTickCount()-probe_started),(unsigned long long)probe_reads,(unsigned long long)probe_bytes,probe_budget_refused,probe_own_core_refused);
    result=rpg20_metadata_ready && !probe_budget_refused && !probe_own_core_refused?0:3;
done:CloseHandle(target_handle);return result;
}
