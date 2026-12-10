#ifndef EU5ACCESS_MAP_RULES_PRESET_CONTENT
#define EU5ACCESS_MAP_RULES_PRESET_CONTENT
/* Metadata-only preset window reader. The CLOSED path/editor/footer were
 * measured in PID38748 with final2,20261018-v2. Opening must independently
 * prove shown byte E0, current canvas/ancestry and the exact modal surface.
 * This file never reads TEXT, a name, an edit buffer or a callback payload.
 * A caller-supplied MgrView is an identity input, not a surface permission. */
#include "map_rules_preset_types.h"
static BOOL mrw_child(MrwLayout *l,unsigned parent,unsigned slot,unsigned vt,unsigned count,
                       BOOL active,unsigned target) {
    uintptr_t at=0,again=0;MgrNode first={0},second={0};
    if(!l || parent>=target || target>=MRW_NODE_COUNT)return FALSE;
    const MgrNode *p=&l->node[parent];
    /* Keep the FULL flags consumed by mgr_membership. V5 measured stable
     * high bits in this very path; MRC's public-width node is a different
     * representation and must not be supplied to the exact parent proof. */
    if(slot>=p->count || !read_exact(p->children+(uintptr_t)slot*8u,&at,8) ||
       !mgr_node(at,p->context,&first) || first.parent!=p->widget ||
       first.vtable!=(uintptr_t)GetModuleHandleW(NULL)+vt || first.count!=count ||
       (active && (first.flags&0x18u)) ||
       !read_exact(p->children+(uintptr_t)slot*8u,&again,8) || again!=at ||
       !mgr_node(at,p->context,&second) || memcmp(&first,&second,sizeof(first)) ||
       !mgr_membership(p,at))return FALSE;
    for(unsigned i=0;i<target;++i)if(l->node[i].widget==at)return FALSE;
    l->node[target]=first;return TRUE;
}
static BOOL mrw_layout_sample(const MgrView *view,MrwLayout *out) {
    MrwLayout l={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);unsigned char again=0;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!view || view->state!=MGR_OPEN || !ld_pointer(view->controller) || !view->type ||
       view->type==UINT32_MAX || !mgr_node(view->window,view->context,&l.node[MRW_RULE_WINDOW]) ||
       l.node[MRW_RULE_WINDOW].vtable!=view->window_vtable ||
       (l.node[MRW_RULE_WINDOW].flags&0x18u) ||
       !read_exact(view->controller+0xE0u,&l.shown,1) || l.shown>1u)return FALSE;
    l.view=*view;
    if(!mrw_child(&l,MRW_RULE_WINDOW,0u,0x630FE00u,2u,TRUE,MRW_BODY0) ||
       !mrw_child(&l,MRW_BODY0,1u,0x630FE00u,2u,TRUE,MRW_BODY1) ||
       !mrw_child(&l,MRW_BODY1,1u,0x6315CE8u,3u,TRUE,MRW_HOLDER) ||
       !mrw_child(&l,MRW_HOLDER,1u,0x6565C10u,2u,FALSE,MRW_WINDOW) ||
       !object_name_is(l.node[MRW_WINDOW].widget,"game_rules_preset") ||
       (l.node[MRW_WINDOW].flags&0x18u)!=(l.shown?0u:0x18u))return FALSE;
    BOOL active=l.shown!=0;
    if(!mrw_child(&l,MRW_WINDOW,0u,0x630FE00u,2u,active,MRW_WRAP) ||
       !mrw_child(&l,MRW_WRAP,0u,0x630FE00u,1u,active,MRW_TITLE_HOLDER) ||
       !mrw_child(&l,MRW_TITLE_HOLDER,0u,TEXT_VTABLE_RVA,0u,active,MRW_TITLE) ||
       !mrw_child(&l,MRW_WRAP,1u,0x630FE00u,3u,active,MRW_CONTENT) ||
       !mrw_child(&l,MRW_CONTENT,0u,0x656DE80u,1u,active,MRW_EDITOR) ||
       !object_name_is(l.node[MRW_EDITOR].widget,"preset_name_edit") ||
       !mrw_child(&l,MRW_CONTENT,1u,0x6319C88u,2u,active,MRW_LIST) ||
       !mrw_child(&l,MRW_CONTENT,2u,TESTER_ROW_VTABLE_RVA,3u,active,MRW_FOOTER) ||
       !mrw_child(&l,MRW_FOOTER,0u,BUTTON_VTABLE_RVA,1u,FALSE,MRW_DELETE_BUTTON) ||
       !mrw_child(&l,MRW_FOOTER,1u,BUTTON_VTABLE_RVA,1u,FALSE,MRW_SAVE_BUTTON) ||
       !mrw_child(&l,MRW_FOOTER,2u,BUTTON_VTABLE_RVA,1u,FALSE,MRW_OVERWRITE_BUTTON) ||
       !mrw_child(&l,MRW_WINDOW,1u,BUTTON_VTABLE_RVA,0u,active,MRW_CLOSE_BUTTON) ||
       !read_exact(base+0x656DE80u+0x248u,&l.setter,8) || l.setter!=base+0x323AFE0u ||
       !read_exact(base+0x656DE80u+0x260u,&l.getter,8) || l.getter!=base+0x3163500u)return FALSE;
    for(unsigned i=MRW_DELETE_BUTTON;i<=MRW_OVERWRITE_BUTTON;++i) {
        unsigned hidden=l.node[i].flags&0x18u;
        /* V41b confirmed partial-hidden footer buttons in the CLOSED
         * prefab. This is metadata only: active-window/target surface
         * checks remain independent and never accept these buttons. */
        BOOL closed_footer8=!l.shown &&
            (l.node[MRW_WINDOW].flags&0x18u)==0x18u && hidden==8u;
        if(hidden && hidden!=0x18u && !closed_footer8)return FALSE;
    }
    for(unsigned i=0;i<MRW_NODE_COUNT;++i) {
        MgrNode repeat={0};
        if(!mgr_node(l.node[i].widget,view->context,&repeat) ||
           memcmp(&l.node[i],&repeat,sizeof(repeat)) ||
           tnc_current(mgr_canvas_read,NULL,view->context,l.node[i].widget,
                       !(l.node[i].flags&8u),&l.node[i].canvas)!=TNC_OK)return FALSE;
    }
    if(!read_exact(view->controller+0xE0u,&again,1) || again!=l.shown)return FALSE;
    l.loaded=TRUE;*out=l;return TRUE;
}
static BOOL mrw_layout_snapshot(const MgrView *view,MrwLayout *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    MrwLayout first={0},second={0};
    if(!mrw_layout_sample(view,&first) || !mrw_layout_sample(view,&second) ||
       memcmp(&first,&second,sizeof(first)))return FALSE;
    *out=second;return TRUE;
}
static BOOL mrw_layout_identity(const MrwLayout *a,const MrwLayout *b) {
    if(!a || !b || !a->loaded || !b->loaded || !mgr_view_same_identity(&a->view,&b->view) ||
       a->setter!=b->setter || a->getter!=b->getter)return FALSE;
    for(unsigned i=0;i<MRW_NODE_COUNT;++i)
        if(a->node[i].widget!=b->node[i].widget || a->node[i].vtable!=b->node[i].vtable ||
           a->node[i].parent!=b->node[i].parent || a->node[i].context!=b->node[i].context ||
           a->node[i].count!=b->node[i].count)return FALSE;
    return TRUE;
}
#endif
