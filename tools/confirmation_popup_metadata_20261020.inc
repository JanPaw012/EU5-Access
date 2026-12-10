#ifndef EU5ACCESS_CONFIRMATION_POPUP_METADATA_20261020
#define EU5ACCESS_CONFIRMATION_POPUP_METADATA_20261020
/* Own read-only diagnostic, included only by the bounded external probe.
 * Caller supplies a fresh root/context and owns TWO samples plus RDS final2.
 * No native call, action permission, text, caption, edit value or callback
 * payload is read. Only the exact public resource name is compared privately.
 *
 * Exact C0DB: CDEA60 creates CUIActionMessagePopup, +110 ActionManager;
 * DA9F20 stores canonical+70=self. DAA250 receives canonical+10, uses
 * [this+28] (canonical+38) as window and supplies &canonical+70 with the
 * runtime DialogConfig type8416C54. PE RTTI confirms all three vtables.
 * Ghidra lobby-global-close-and-confirmation-20261020-54b79d.txt in TEMP.
 * Scope is this root and its direct generic layers, not every GUI context.
 */
#define CFP20_INVENTORY_LIMIT 2048u
enum {CFP20_NONE,CFP20_TYPED_HIDDEN,CFP20_TYPED_VISIBLE};
enum {CFP20_STAGE_INPUT=1,CFP20_STAGE_ENVIRONMENT,CFP20_STAGE_ROOT,
    CFP20_STAGE_LAYER,CFP20_STAGE_WINDOW,CFP20_STAGE_SUPPLY,CFP20_STAGE_MODEL,
    CFP20_STAGE_CANVAS,CFP20_STAGE_CONTEXT,CFP20_STAGE_FINAL};
typedef struct Cfp20Metadata {
    uintptr_t root,context,layer,window,model,manager,manager_vtable,rules_manager;
    uintptr_t window_backlink,self,data,record,record_holder,focus,focus_secondary,capture[3];
    LoadGameVector records,modals;
    MgrNode root_node,layer_node,window_node;
    uint64_t inventory_stamp,modal_stamp;
    uint32_t type,stage,state,inventory_count,candidates,visible_modals;
    uint32_t manager_match,modal_role,canvas_result[3];
    uint16_t frame;
    unsigned char blocked,processing,receiving,manager_condition,tag,final;
    BOOL complete;
} Cfp20Metadata;
static void cfp20_mix(uint64_t *hash,const void *value,size_t size) {
    const unsigned char *p=value;for(size_t i=0;i<size;++i)*hash=(*hash^p[i])*UINT64_C(1099511628211);
}
static BOOL cfp20_public_name(uintptr_t widget,BOOL *matches) {
    static const char wanted[]="basic_confirmation_popup";
    unsigned char raw[16]={0};uint32_t length=0,capacity=0;uintptr_t text=0;
    *matches=FALSE;
    if(!read_exact(widget+0x198u,raw,sizeof(raw)))return FALSE;
    if(!(raw[15]&0x80u))return raw[15]<=14u; /* Target is never an inline string. */
    memcpy(&text,raw,8);memcpy(&length,raw+8,4);memcpy(&capacity,raw+12,4);capacity&=0x7FFFFFFFu;
    if(length>4096u || capacity<=length || capacity>4096u || (length && !ld_pointer(text)))return FALSE;
    if(length!=sizeof(wanted)-1u)return TRUE;
    char actual[sizeof(wanted)]={0};
    BOOL read=read_exact(text,actual,sizeof(actual));
    if(read)*matches=!memcmp(actual,wanted,sizeof(actual));
    SecureZeroMemory(actual,sizeof(actual));return read;
}
static BOOL cfp20_inventory_node(uintptr_t widget,uintptr_t parent,uintptr_t context,
                                  Cfp20Metadata *out,MgrNode *node) {
    if(++out->inventory_count>CFP20_INVENTORY_LIMIT || !mgr_node(widget,context,node) || node->parent!=parent)return FALSE;
    cfp20_mix(&out->inventory_stamp,node,sizeof(*node));return TRUE;
}
static BOOL cfp20_candidate(const MgrNode *node,const MgrNode *layer,Cfp20Metadata *out) {
    BOOL named=FALSE;
    if(!cfp20_public_name(node->widget,&named))return FALSE;
    if(!named)return TRUE;
    if(++out->candidates!=1u || node->vtable!=target_base+WINDOW_VTABLE_RVA)return FALSE;
    out->window=node->widget;out->window_node=*node;
    if(layer){out->layer=layer->widget;out->layer_node=*layer;}
    return TRUE;
}
static BOOL cfp20_sample(uintptr_t root,uintptr_t context,uintptr_t rules_manager,Cfp20Metadata *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));out->stage=CFP20_STAGE_INPUT;
    out->root=root;out->context=context;out->rules_manager=rules_manager;
    out->inventory_stamp=out->modal_stamp=UINT64_C(14695981039346656037);
    uintptr_t current_root=0;
    if(!ld_pointer(root) || !ld_pointer(context) || !rds_current)return FALSE;
    out->stage=CFP20_STAGE_ENVIRONMENT;
    if(!read_exact(target_base+0x83570CCu,&out->blocked,1) || out->blocked>1u ||
       !read_exact(context+0x168u,&out->processing,1) || (out->processing&8u) ||
       !read_exact(context+0x4C4u,&out->frame,2) ||
       !read_exact(context+0xD8u,&current_root,8) || current_root!=root)return FALSE;
    out->stage=CFP20_STAGE_ROOT;
    if(!cfp20_inventory_node(root,0,context,out,&out->root_node) ||
       out->root_node.vtable!=target_base+WIDGET_VTABLE_RVA)return FALSE;
    for(unsigned i=0;i<out->root_node.count;++i) {
        uintptr_t child=0;MgrNode layer={0};out->stage=CFP20_STAGE_LAYER;
        if(!read_exact(out->root_node.children+(uintptr_t)i*8u,&child,8) ||
           !cfp20_inventory_node(child,root,context,out,&layer))return FALSE;
        if(layer.vtable==target_base+WINDOW_VTABLE_RVA) {
            if(!cfp20_candidate(&layer,NULL,out))return FALSE;
            continue;
        }
        if(layer.vtable!=target_base+WIDGET_VTABLE_RVA)continue;
        for(unsigned j=0;j<layer.count;++j) {
            uintptr_t widget=0;MgrNode node={0};out->stage=CFP20_STAGE_WINDOW;
            if(!read_exact(layer.children+(uintptr_t)j*8u,&widget,8) ||
               !cfp20_inventory_node(widget,layer.widget,context,out,&node))return FALSE;
            if(node.vtable==target_base+WINDOW_VTABLE_RVA && !cfp20_candidate(&node,&layer,out))return FALSE;
        }
    }
    if(out->window) {
        out->stage=CFP20_STAGE_SUPPLY;
        if(!read_exact(target_base+0x8416C54u,&out->type,4) || !out->type || out->type>0xFFFFu ||
           !read_exact(out->window+0xE8u,&out->data,8) || !ld_pointer(out->data) ||
           !ld_vector(out->data+0x90u,32u,64u,&out->records))return FALSE;
        for(unsigned i=0;i<(unsigned)out->records.count;++i) {
            uintptr_t record=out->records.array+(uintptr_t)i*64u;uint32_t type=0;
            if(!read_exact(record+0x38u,&type,4))return FALSE;
            if(type!=out->type)continue;
            if(out->record || !read_exact(record,&out->record_holder,8) || !ld_pointer(out->record_holder) ||
               !read_exact(out->record_holder,&out->model,8) || !ld_pointer(out->model) ||
               !read_exact(record+0x30u,&out->tag,1) || out->tag!=1u ||
               !read_exact(record+0x3Cu,&out->final,1) || out->final!=1u)return FALSE;
            out->record=record;
        }
        out->stage=CFP20_STAGE_MODEL;
        if(!out->record || !ach_vt(out->model,0x630A140u) || !ach_vt(out->model+0x10u,0x62FD5D0u) ||
           !ach_vt(out->model+0x20u,0x62F5DA0u) ||
           !read_exact(out->model+0x38u,&out->window_backlink,8) || out->window_backlink!=out->window ||
           !read_exact(out->model+0x70u,&out->self,8) || out->self!=out->model ||
           out->record_holder!=out->model+0x70u ||
           !read_exact(out->model+0x110u,&out->manager,8) || !ld_pointer(out->manager) ||
           !read_exact(out->manager,&out->manager_vtable,8) || out->manager_vtable!=target_base+0x62FA988u ||
           !read_exact(out->manager+0x200u,&out->manager_condition,1))return FALSE;
        out->manager_match=rules_manager?(rules_manager==out->manager?1u:2u):0u;
        BOOL visible=!(out->window_node.flags&0x18u) && !(out->root_node.flags&0x18u) &&
            (!out->layer || !(out->layer_node.flags&0x18u));
        out->stage=CFP20_STAGE_CANVAS;
        MgrNode *path[3]={&out->root_node,out->layer?&out->layer_node:NULL,&out->window_node};
        for(unsigned i=0;i<3u;++i)if(path[i]) {
            out->canvas_result[i]=(uint32_t)tnc_current(mgr_canvas_read,NULL,context,path[i]->widget,
                !(path[i]->flags&8u),&path[i]->canvas);
            if(out->canvas_result[i]!=TNC_OK)return FALSE;
        }
        out->state=visible?CFP20_TYPED_VISIBLE:CFP20_TYPED_HIDDEN;
    }
    out->stage=CFP20_STAGE_CONTEXT;
    if(!read_exact(context+0x118u,&out->focus,8) || !read_exact(context+0x120u,&out->focus_secondary,8) ||
       !read_exact(context+0x130u,&out->capture[0],8) || !read_exact(context+0x148u,&out->capture[1],8) ||
       !read_exact(context+0x150u,&out->capture[2],8) || !read_exact(context+0x4F8u,&out->receiving,1) ||
       !ld_vector(context+0x2C0u,32u,8u,&out->modals))return FALSE;
    for(unsigned i=0;i<(unsigned)out->modals.count;++i) {
        uintptr_t widget=0;MgrNode modal={0};
        if(!read_exact(out->modals.array+(uintptr_t)i*8u,&widget,8) || !mgr_node(widget,context,&modal))return FALSE;
        cfp20_mix(&out->modal_stamp,&modal,sizeof(modal));
        if(!(modal.flags&8u)){++out->visible_modals;out->modal_role=widget==out->window?1u:2u;}
    }
    out->stage=CFP20_STAGE_FINAL;
    unsigned char blocked=0,processing=0;uint16_t frame=0;
    if(!read_exact(target_base+0x83570CCu,&blocked,1) || blocked!=out->blocked ||
       !read_exact(context+0x168u,&processing,1) || processing!=out->processing || (processing&8u) ||
       !read_exact(context+0x4C4u,&frame,2) || frame!=out->frame ||
       !read_exact(context+0xD8u,&current_root,8) || current_root!=root)return FALSE;
    out->complete=TRUE;out->stage=0u;return TRUE;
}
static void cfp20_print(unsigned round,const Cfp20Metadata *out) {
    printf("CFP20_METADATA round=%u complete=%u stage=%u state=%u blocked=%u candidates=%u inventory=%u typed_model=%u manager_match=%u manager_condition=%u canvas_root=%u canvas_layer=%u canvas_window=%u modals=%d visible_modals=%u modal_role=%u focus_present=%u secondary_focus_present=%u capture_present=%u receiving=%u scope_current_root_only=1 active_contract=0 decline_binding=0 winner_proof=0 names=0 text=0 native_calls=0 target_writes=0\n",
        round,out->complete!=FALSE,out->stage,out->state,out->blocked,out->candidates,out->inventory_count,
        out->state!=CFP20_NONE,out->manager_match,out->manager_condition,
        out->canvas_result[0],out->canvas_result[1],out->canvas_result[2],out->modals.count,
        out->visible_modals,out->modal_role,out->focus!=0,out->focus_secondary!=0,
        (out->capture[0]|out->capture[1]|out->capture[2])!=0,out->receiving);
}
#endif
