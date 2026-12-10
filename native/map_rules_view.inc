#ifndef EU5ACCESS_MAP_RULES_VIEW
#define EU5ACCESS_MAP_RULES_VIEW
/* Include after map content/vars and the common GUI-root helpers. Pure RPM.
 * Ghidra 1E33010:151 supplies the primary CJominiGameRulesGui to its window;
 * 1E36450:1DE owns dynamic type83529A8. The installed game_rules.gui declares
 * a window named game_rules. WINDOW is the normal family; an UBER fallback
 * is deliberately marked runtime-unconfirmed until the live route is read.
 * No model getter, setter, native Show/Hide, rule value or profile is read.
 * Actor focus/modal/capture/picker and selected-Country pins remain separate.
 */
#include "tooltip_canvas_state.inc"
#define MGR_PATH_LIMIT 32u
#define MGR_CHILD_LIMIT 512u
enum {MGR_UNKNOWN=0,MGR_CLOSED=1,MGR_OPEN=2};
enum {MGR_VIEW_INPUT=1,MGR_VIEW_SESSION,MGR_VIEW_CONTROLLER,MGR_VIEW_WINDOW,
    MGR_VIEW_ROOTS,MGR_VIEW_SUPPLY,MGR_VIEW_LOBBY,MGR_VIEW_VARS,MGR_VIEW_VISIBILITY,
    MGR_VIEW_PATH,MGR_VIEW_CANVAS,MGR_VIEW_FINAL,MGR_VIEW_PAIR,MGR_VIEW_OK};
static volatile LONG mgr_view_failure_stage;
/* A GUI update/frame boundary is a refused sample, not an identity loss.
 * Thread-local: the HWND actor cannot overwrite the worker's read reason. */
static _Thread_local BOOL mgr_view_busy;
static void mgr_view_stage(unsigned value) {InterlockedExchange(&mgr_view_failure_stage,(LONG)value);}
typedef struct MgrNode {
    uintptr_t widget,vtable,parent,context,children;
    uint32_t capacity,count,flags;
    TncState canvas;
} MgrNode;
typedef struct MgrView {
    NgSessionIdentity session;
    uintptr_t controller,controller_vtable,secondary,window,window_vtable,context,root,layer;
    uintptr_t lobby,owner,data,record;
    LoadGameVector records;
    MpVarsState vars;
    MgrNode path[MGR_PATH_LIMIT];
    unsigned char roots[GUI_ROOT_SLOTS*16u];
    uint32_t type;
    unsigned state,path_count,gui_index;
    uint16_t frame;
    BOOL window_standard_family;
} MgrView;
static int mgr_canvas_read(void *opaque,uintptr_t at,void *out,size_t size) {
    (void)opaque;return read_exact(at,out,size);
}
/* Same proved dictionary lookup as map_vars, comparing only the public
 * constants tab/GameRules. No unrelated value bytes are materialized. */
static BOOL mgr_vars_sample(const NgLobbyProof *proof,MpVarsState *out) {
    MpVarsState s={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!proof || proof->records.count!=2 || proof->records.capacity!=2 ||
       !ld_pointer(proof->records.array) || proof->records.array>UINTPTR_MAX-128u ||
       !read_exact(base+0x8416A04u,&s.type,4) || !s.type || s.type>0xFFFFu || s.type==proof->type)return FALSE;
    for(unsigned i=0;i<2u;++i) {
        uintptr_t at=proof->records.array+(uintptr_t)i*64u;uint32_t type=0;
        unsigned char tag=0,final=0;
        if(!read_exact(at+0x38u,&type,4) || type!=proof->record_type[i])return FALSE;
        if(type!=s.type)continue;
        if(s.record || !read_exact(at+0x30u,&tag,1) || tag!=1u ||
           !read_exact(at+0x3Cu,&final,1) || final!=1u || !read_exact(at,&s.model,8) ||
           !ld_pointer(s.model) || s.model>UINTPTR_MAX-0x529u ||
           !read_exact(s.model,&s.vtable,8) || s.vtable!=base+0x6319598u)return FALSE;
        s.record=at;
    }
    if(!s.record || !read_exact(s.model+0x508u,&s.generation,4) ||
       !read_exact(s.model+0x518u,&s.array,8) || !ld_pointer(s.array) ||
       !read_exact(s.model+0x520u,&s.count,4) || !read_exact(s.model+0x524u,&s.mask,4) ||
       s.mask>4095u || ((s.mask+1u)&s.mask) || s.count>s.mask+1u ||
       !read_exact(s.model+0x528u,&s.max_probe,1) || s.max_probe==255u ||
       s.array>UINTPTR_MAX-(uintptr_t)(s.mask+s.max_probe+2u)*40u)return FALSE;
    unsigned index=mp_vars_tab_hash()&s.mask;BOOL ended=FALSE;
    for(unsigned probe=1u;probe<=255u;++probe,++index) {
        unsigned char distance=0;BOOL key=FALSE;
        if(index>=s.mask+s.max_probe+1u ||
           !read_exact(s.array+(uintptr_t)index*40u+4u,&distance,1) || distance==255u)return FALSE;
        if(distance<probe){ended=TRUE;break;}
        if(!mp_vars_literal(s.array+(uintptr_t)index*40u+8u,"tab",3u,&key))return FALSE;
        if(key) {
            if(!mp_vars_literal(s.array+(uintptr_t)index*40u+24u,"GameRules",9u,&s.selected))return FALSE;
            ended=TRUE;break;
        }
    }
    if(!ended)return FALSE;s.known=TRUE;*out=s;return TRUE;
}
static BOOL mgr_direct_model(MgrView *s) {
    LoadGameVector again={0};uintptr_t data=0,value=0;uint32_t type=0;
    unsigned char tag=0,final=0;
    mgr_view_stage(MGR_VIEW_SUPPLY);
    if(!read_exact(s->window+0xE8u,&s->data,8) || !ld_pointer(s->data) ||
       !ld_vector(s->data+0x90u,32u,64u,&s->records))return FALSE;
    for(int32_t i=0;i<s->records.count;++i) {
        uintptr_t at=s->records.array+(uintptr_t)(unsigned)i*64u;
        if(!read_exact(at+0x38u,&type,4))return FALSE;
        if(type!=s->type)continue;
        if(s->record || !read_exact(at+0x30u,&tag,1) || tag!=1u ||
           !read_exact(at+0x3Cu,&final,1) || final!=1u ||
           !read_exact(at,&value,8) || value!=s->controller)return FALSE;
        s->record=at;
    }
    return s->record && read_exact(s->window+0xE8u,&data,8) && data==s->data &&
        ld_vector(s->data+0x90u,32u,64u,&again) && !memcmp(&again,&s->records,sizeof(again)) &&
        read_exact(s->record,&value,8) && value==s->controller &&
        read_exact(s->record+0x38u,&type,4) && type==s->type &&
        read_exact(s->record+0x30u,&tag,1) && tag==1u &&
        read_exact(s->record+0x3Cu,&final,1) && final==1u;
}
static BOOL mgr_node(uintptr_t at,uintptr_t context,MgrNode *out) {
    MgrNode n={0};
    if(!ld_pointer(at) || at>UINTPTR_MAX-0x248u ||
       !read_exact(at,&n.vtable,8) || !ld_pointer(n.vtable) ||
       !read_exact(at+0xF0u,&n.parent,8) ||
       !read_exact(at+0xE0u,&n.context,8) || n.context!=context ||
       !read_exact(at+0xD8u,&n.flags,4) || !read_exact(at+0xF8u,&n.children,8) ||
       !read_exact(at+0x100u,&n.capacity,4) || !read_exact(at+0x104u,&n.count,4) ||
       n.count>MGR_CHILD_LIMIT || n.capacity<n.count || n.capacity>4096u ||
       (n.count && (!ld_pointer(n.children) || n.children>UINTPTR_MAX-(uintptr_t)n.count*8u)))return FALSE;
    n.widget=at;*out=n;return TRUE;
}
static BOOL mgr_membership(const MgrNode *parent,uintptr_t child) {
    MgrNode again={0};unsigned matches=0;
    for(unsigned i=0;i<parent->count;++i) {
        uintptr_t at=0;
        if(!read_exact(parent->children+(uintptr_t)i*8u,&at,8) || !ld_pointer(at))return FALSE;
        if(at==child)++matches;
    }
    return matches==1u && mgr_node(parent->widget,parent->context,&again) &&
        again.vtable==parent->vtable && again.parent==parent->parent &&
        again.children==parent->children && again.capacity==parent->capacity &&
        again.count==parent->count && again.flags==parent->flags;
}
static BOOL mgr_path(MgrView *s) {
    uintptr_t at=s->window,child=0,base=(uintptr_t)GetModuleHandleW(NULL);
    for(unsigned depth=0;depth<MGR_PATH_LIMIT;++depth) {
        MgrNode *n=&s->path[depth];
        mgr_view_stage(MGR_VIEW_PATH);
        for(unsigned i=0;i<depth;++i)if(s->path[i].widget==at)return FALSE;
        if(!mgr_node(at,s->context,n) || (depth && ((n->flags&0x18u) || !mgr_membership(n,child))))return FALSE;
        mgr_view_stage(MGR_VIEW_CANVAS);
        if(tnc_current(mgr_canvas_read,NULL,s->context,at,depth?1:s->state==MGR_OPEN,&n->canvas)!=TNC_OK)return FALSE;
        ++s->path_count;
        mgr_view_stage(MGR_VIEW_PATH);
        if(at==s->root) {
            if(n->parent || n->vtable!=base+WIDGET_VTABLE_RVA || !object_name_is(at,"_root_") || depth<1u)return FALSE;
            s->layer=s->path[depth-1u].widget;return TRUE;
        }
        if(!n->parent)return FALSE;child=at;at=n->parent;
    }
    return FALSE;
}
static BOOL mgr_view_sample(const MapDocument *doc,MgrView *out) {
    MgrView s={0};NgLobbyProof lobby={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),app=0,again=0;
    unsigned char updating=8,repeat_roots[GUI_ROOT_SLOTS*16u];uint16_t frame=0;
    uint32_t type=0;unsigned matches=0;
    mgr_view_stage(MGR_VIEW_INPUT);
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded)return FALSE;
    mgr_view_stage(MGR_VIEW_SESSION);
    if(!ng_session_identity(&s.session) || s.session.phase!=1u ||
       memcmp(&s.session,&doc->layout.proof.session,sizeof(s.session)) ||
       !read_exact(base+0x8382498u,&app,8) || app!=s.session.app)return FALSE;
    mgr_view_stage(MGR_VIEW_CONTROLLER);
    if(!read_exact(app+0x558u,&s.controller,8) || !ld_pointer(s.controller) ||
       s.controller>UINTPTR_MAX-0x30u ||
       !read_exact(s.controller,&s.controller_vtable,8) || s.controller_vtable!=base+0x641E1F8u ||
       !read_exact(s.controller+0x10u,&s.secondary,8) || s.secondary!=base+0x641E638u)return FALSE;
    mgr_view_stage(MGR_VIEW_WINDOW);
    if(!read_exact(s.controller+0x28u,&s.window,8) || !ld_pointer(s.window) || s.window>UINTPTR_MAX-0x248u ||
       !read_exact(s.window,&s.window_vtable,8) ||
       (s.window_vtable!=base+WINDOW_VTABLE_RVA && s.window_vtable!=base+UBER_WIDGET_VTABLE_RVA) ||
       !object_name_is(s.window,"game_rules") ||
       !read_exact(s.window+0xE0u,&s.context,8) || s.context!=doc->layout.proof.context)return FALSE;
    if(!read_exact(s.context+0x168u,&updating,1))return FALSE;
    if(updating&8u){mgr_view_busy=TRUE;return FALSE;}
    if(!read_exact(s.context+0x4C4u,&s.frame,2) ||
       !read_exact(s.context+0xD8u,&s.root,8) || s.root!=doc->layout.proof.root)return FALSE;
    mgr_view_stage(MGR_VIEW_ROOTS);
    if(!read_exact(base+GUI_ROOT_TABLE_RVA,s.roots,sizeof(s.roots)) ||
       !read_exact(base+0x83529A8u,&s.type,4) || !s.type || s.type==UINT32_MAX)return FALSE;
    s.window_standard_family=s.window_vtable==base+WINDOW_VTABLE_RVA;
    for(unsigned i=0;i<GUI_ROOT_SLOTS;++i) {
        uintptr_t context=0;
        if(!gui_root_slot_context(s.roots+i*16u,&context))return FALSE;
        if(context==s.context){++matches;s.gui_index=i;}
        if(context)for(unsigned j=0;j<i;++j) {uintptr_t old=0;
            if(!gui_root_slot_context(s.roots+j*16u,&old) || old==context)return FALSE;}
    }
    if(matches!=1u || !mgr_direct_model(&s))return FALSE;
    lobby=doc->layout.proof;
    mgr_view_stage(MGR_VIEW_LOBBY);
    if(!read_exact(s.session.handler+0x10u,&s.lobby,8) || s.lobby!=lobby.model ||
       !ng_session_typed(s.lobby,0x647BAA0u,&again) || !ng_session_typed(s.lobby+0x10u,0x647C570u,&again) ||
       !read_exact(s.lobby+0x60u,&again,8) || again!=s.session.handler ||
       !read_exact(s.lobby+0x28u,&s.owner,8) || s.owner!=lobby.owner ||
       !read_exact(base+0x8432B6Cu,&type,4) || type!=lobby.type ||
       !ng_lobby_record(&lobby))return FALSE;
    mgr_view_stage(MGR_VIEW_VARS);
    if(!mgr_vars_sample(&lobby,&s.vars) ||
       s.vars.model!=doc->vars.model || s.vars.type!=doc->vars.type)return FALSE;
    uint32_t flags=0;
    mgr_view_stage(MGR_VIEW_VISIBILITY);
    if(!read_exact(s.window+0xD8u,&flags,4))return FALSE;
    if((flags&0x18u)==0u && s.vars.selected)s.state=MGR_OPEN;
    else if((flags&0x18u)==0x18u && !s.vars.selected)s.state=MGR_CLOSED;
    else return FALSE;
    if(!mgr_path(&s))return FALSE;
    mgr_view_stage(MGR_VIEW_FINAL);
    if(!read_exact(s.context+0x4C4u,&frame,2) || !read_exact(s.context+0x168u,&updating,1))return FALSE;
    if(frame!=s.frame || (updating&8u)){mgr_view_busy=TRUE;return FALSE;}
    if(!read_exact(base+0x8382498u,&again,8) || again!=s.session.app ||
       !read_exact(again+0x558u,&again,8) || again!=s.controller ||
       !read_exact(s.controller+0x28u,&again,8) || again!=s.window ||
       !read_exact(base+0x83529A8u,&type,4) || type!=s.type ||
       !read_exact(base+GUI_ROOT_TABLE_RVA,repeat_roots,sizeof(repeat_roots)) ||
       memcmp(s.roots,repeat_roots,sizeof(s.roots)))return FALSE;
    *out=s;mgr_view_stage(MGR_VIEW_OK);return TRUE;
}
static BOOL mgr_view_snapshot(const MapDocument *doc,MgrView *out) {
    MgrView first={0},second={0};
    mgr_view_stage(MGR_VIEW_INPUT);
    mgr_view_busy=FALSE;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!mgr_view_sample(doc,&first) || !mgr_view_sample(doc,&second))return FALSE;
    /* Each sample must stay within one idle frame. Separate complete samples
     * may observe two normal frames without a semantic/identity change. */
    first.frame=second.frame;mgr_view_stage(MGR_VIEW_PAIR);
    if(memcmp(&first,&second,sizeof(first)))return FALSE;
    *out=second;mgr_view_stage(MGR_VIEW_OK);return TRUE;
}
/* ACK identity tolerates legitimate visibility, frame, Vars generation and
 * vector relocation. Each separate snapshot still proves fresh membership. */
static BOOL mgr_view_same_identity(const MgrView *a,const MgrView *b) {
    if(!a || !b || (a->state!=MGR_CLOSED && a->state!=MGR_OPEN) ||
       (b->state!=MGR_CLOSED && b->state!=MGR_OPEN) || a->controller!=b->controller || a->window!=b->window ||
       a->controller_vtable!=b->controller_vtable || a->secondary!=b->secondary ||
       a->window_vtable!=b->window_vtable || a->context!=b->context || a->root!=b->root || a->layer!=b->layer ||
       a->lobby!=b->lobby || a->owner!=b->owner || a->type!=b->type || a->gui_index!=b->gui_index ||
       a->vars.model!=b->vars.model || a->vars.type!=b->vars.type || a->path_count!=b->path_count ||
       !a->path_count || a->path_count>MGR_PATH_LIMIT || memcmp(&a->session,&b->session,sizeof(a->session)))return FALSE;
    for(unsigned i=0;i<a->path_count;++i)if(a->path[i].widget!=b->path[i].widget ||
       a->path[i].vtable!=b->path[i].vtable || a->path[i].parent!=b->path[i].parent ||
       a->path[i].context!=b->path[i].context)return FALSE;
    return TRUE;
}
#endif
