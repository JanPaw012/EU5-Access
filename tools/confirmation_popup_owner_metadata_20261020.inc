#ifndef EU5ACCESS_CONFIRMATION_POPUP_OWNER_METADATA_20261020
#define EU5ACCESS_CONFIRMATION_POPUP_OWNER_METADATA_20261020
/* Own bounded read-only diagnostic. Caller pins EXE/session, owns two samples,
 * memcmp and RDS final2 before printing. No native calls or target writes.
 * Exact lobby branch: global idler -> exact Ingame Gfx -> +40 owner -> +8
 * vector of canonical dialog models. No Frontend fallback or root scan.
 * Ghidra C450D0:BB/C42E40:D0, TEMP lobby-stack-action-and-popup-cancel-
 * 20261020.txt. Typed CUIActionMessagePopup uses the separate CFP contract.
 * Unknown owner entries expose only their image-vtable identity/count; no
 * guessed object fields, text, names, form values or callback payloads.
 * Presence and tree visibility are NOT activation or highest-layer proof.
 */
#include "confirmation_popup_metadata_20261020.inc"
#define CPO20_MODEL_LIMIT 32u
#define CPO20_PATH_LIMIT 32u
#define CPO20_IMAGE_SIZE 144310272u
enum {CPO20_STAGE_INPUT=1,CPO20_STAGE_SESSION,CPO20_STAGE_OWNER,
    CPO20_STAGE_LIST,CPO20_STAGE_MODEL,CPO20_STAGE_WINDOW,CPO20_STAGE_SUPPLY,
    CPO20_STAGE_CONTEXT,CPO20_STAGE_PATH,CPO20_STAGE_MODAL,CPO20_STAGE_FINAL};
typedef struct Cpo20Entry {
    uintptr_t model,vtable,secondary,tertiary,window,self,manager,manager_vtable;
    uintptr_t context,root,data,record,focus,focus_secondary,capture[3];
    LoadGameVector records,modals;
    MgrNode path[CPO20_PATH_LIMIT];
    uint64_t modal_stamp;
    uint32_t type,path_count,context_match,manager_match,visible_modals,modal_role;
    uint32_t canvas_result,canvas_index;
    uint16_t frame;
    unsigned char completed,manager_condition,processing,receiving,tag,final;
    BOOL typed,tree_visible;
} Cpo20Entry;
typedef struct Cpo20Metadata {
    NgSessionIdentity session;
    uintptr_t expected_context,rules_manager,owner;
    LoadGameVector models;
    Cpo20Entry entry[CPO20_MODEL_LIMIT];
    uint32_t stage,index,known,unknown,tree_visible,completed;
    unsigned char blocked;
    BOOL complete;
} Cpo20Metadata;
static BOOL cpo20_image_vtable(uintptr_t at) {
    return at>=target_base && at-target_base<CPO20_IMAGE_SIZE && !(at&7u);
}
static BOOL cpo20_entry_sample(Cpo20Metadata *out,Cpo20Entry *e) {
    out->stage=CPO20_STAGE_MODEL;
    if(!ld_pointer(e->model) || e->model>UINTPTR_MAX-0x118u ||
       !read_exact(e->model,&e->vtable,8) || !cpo20_image_vtable(e->vtable))return FALSE;
    if(e->vtable!=target_base+0x630A140u){++out->unknown;return TRUE;}
    if(!read_exact(e->model+0x10u,&e->secondary,8) || e->secondary!=target_base+0x62FD5D0u ||
       !read_exact(e->model+0x20u,&e->tertiary,8) || e->tertiary!=target_base+0x62F5DA0u ||
       !read_exact(e->model+0x38u,&e->window,8) || !ld_pointer(e->window) ||
       !read_exact(e->model+0x70u,&e->self,8) || e->self!=e->model ||
       !read_exact(e->model+0xC8u,&e->completed,1) || e->completed>1u ||
       !read_exact(e->model+0x110u,&e->manager,8) || !ld_pointer(e->manager) ||
       e->manager>UINTPTR_MAX-0x201u || !read_exact(e->manager,&e->manager_vtable,8) ||
       e->manager_vtable!=target_base+0x62FA988u ||
       !read_exact(e->manager+0x200u,&e->manager_condition,1))return FALSE;
    e->manager_match=out->rules_manager?(e->manager==out->rules_manager?1u:2u):0u;
    out->stage=CPO20_STAGE_WINDOW;BOOL named=FALSE;
    if(e->window>UINTPTR_MAX-0x248u || !read_exact(e->window+0xE0u,&e->context,8) ||
       !ld_pointer(e->context) || e->context>UINTPTR_MAX-0x500u ||
       !ach_vt(e->window,WINDOW_VTABLE_RVA) ||
       !cfp20_public_name(e->window,&named) || !named)return FALSE;
    e->context_match=e->context==out->expected_context?1u:2u;
    out->stage=CPO20_STAGE_SUPPLY;
    if(!read_exact(target_base+0x8416C54u,&e->type,4) || !e->type || e->type>0xFFFFu ||
       !read_exact(e->window+0xE8u,&e->data,8) || !ld_pointer(e->data) ||
       e->data>UINTPTR_MAX-0xA8u || !ld_vector(e->data+0x90u,32u,64u,&e->records))return FALSE;
    for(unsigned i=0;i<(unsigned)e->records.count;++i) {
        uintptr_t record=e->records.array+(uintptr_t)i*64u,value=0;uint32_t type=0;
        if(!read_exact(record+0x38u,&type,4))return FALSE;
        if(type!=e->type)continue;
        /* DAA250 supplies &canonical+70, not canonical. Session52 token29:
         * exact DialogConfig372/tag1/final1 points to that self-pointer.
         * Canonical+70 was independently checked above. No arbitrary unwrap. */
        if(e->record || !read_exact(record,&value,8) || value!=e->model+0x70u ||
           !read_exact(record+0x30u,&e->tag,1) || e->tag!=1u ||
           !read_exact(record+0x3Cu,&e->final,1) || e->final!=1u)return FALSE;
        e->record=record;
    }
    if(!e->record)return FALSE;
    out->stage=CPO20_STAGE_CONTEXT;
    if(!read_exact(e->context+0xD8u,&e->root,8) || !ld_pointer(e->root) ||
       !read_exact(e->context+0x168u,&e->processing,1) || (e->processing&8u) ||
       !read_exact(e->context+0x4C4u,&e->frame,2) ||
       !read_exact(e->context+0x118u,&e->focus,8) ||
       !read_exact(e->context+0x120u,&e->focus_secondary,8) ||
       !read_exact(e->context+0x130u,&e->capture[0],8) ||
       !read_exact(e->context+0x148u,&e->capture[1],8) ||
       !read_exact(e->context+0x150u,&e->capture[2],8) ||
       !read_exact(e->context+0x4F8u,&e->receiving,1))return FALSE;
    out->stage=CPO20_STAGE_PATH;
    uintptr_t at=e->window,child=0;e->tree_visible=TRUE;BOOL reached=FALSE;
    for(unsigned i=0;i<CPO20_PATH_LIMIT;++i) {
        for(unsigned j=0;j<i;++j)if(e->path[j].widget==at)return FALSE;
        MgrNode *n=&e->path[i];
        if(!mgr_node(at,e->context,n) || (i && !mgr_membership(n,child)))return FALSE;
        ++e->path_count;if(n->flags&0x18u)e->tree_visible=FALSE;
        e->canvas_index=i;e->canvas_result=(uint32_t)tnc_current(mgr_canvas_read,NULL,e->context,
            at,!(n->flags&8u),&n->canvas);
        if(e->canvas_result!=TNC_OK)return FALSE;
        if(at==e->root) {
            if(n->parent || n->vtable!=target_base+WIDGET_VTABLE_RVA)return FALSE;
            reached=TRUE;break;
        }
        if(!n->parent)return FALSE;child=at;at=n->parent;
    }
    if(!reached)return FALSE;
    out->stage=CPO20_STAGE_MODAL;e->modal_stamp=UINT64_C(14695981039346656037);
    if(!ld_vector(e->context+0x2C0u,32u,8u,&e->modals))return FALSE;
    for(unsigned i=0;i<(unsigned)e->modals.count;++i) {
        uintptr_t widget=0;MgrNode modal={0};
        if(!read_exact(e->modals.array+(uintptr_t)i*8u,&widget,8) || !mgr_node(widget,e->context,&modal))return FALSE;
        cfp20_mix(&e->modal_stamp,&modal,sizeof(modal));
        if(!(modal.flags&8u)){++e->visible_modals;e->modal_role=widget==e->window?1u:2u;}
    }
    out->stage=CPO20_STAGE_FINAL;
    uintptr_t root=0;uint16_t frame=0;unsigned char processing=0;
    if(!read_exact(e->context+0xD8u,&root,8) || root!=e->root ||
       !read_exact(e->context+0x4C4u,&frame,2) || frame!=e->frame ||
       !read_exact(e->context+0x168u,&processing,1) || processing!=e->processing || (processing&8u))return FALSE;
    e->typed=TRUE;++out->known;if(e->tree_visible)++out->tree_visible;if(e->completed)++out->completed;
    return TRUE;
}
static BOOL cpo20_sample(uintptr_t expected_context,uintptr_t rules_manager,Cpo20Metadata *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));out->stage=CPO20_STAGE_INPUT;
    if(!rds_current || !ld_pointer(expected_context))return FALSE;
    out->expected_context=expected_context;out->rules_manager=rules_manager;
    out->stage=CPO20_STAGE_SESSION;
    if(!ng_session_identity_sample(&out->session) || out->session.phase!=1u ||
       !read_exact(target_base+0x83570CCu,&out->blocked,1) || out->blocked>1u)return FALSE;
    out->stage=CPO20_STAGE_OWNER;
    if(!read_exact(out->session.gfx+0x40u,&out->owner,8) || !ld_pointer(out->owner) ||
       out->owner>UINTPTR_MAX-0x20u)return FALSE;
    out->stage=CPO20_STAGE_LIST;
    if(!ld_vector(out->owner+8u,CPO20_MODEL_LIMIT,8u,&out->models))return FALSE;
    for(unsigned i=0;i<(unsigned)out->models.count;++i) {
        out->index=i;Cpo20Entry *e=&out->entry[i];
        if(!read_exact(out->models.array+(uintptr_t)i*8u,&e->model,8))return FALSE;
        for(unsigned j=0;j<i;++j)if(e->model==out->entry[j].model)return FALSE;
        if(!cpo20_entry_sample(out,e))return FALSE;
    }
    out->stage=CPO20_STAGE_FINAL;NgSessionIdentity again={0};LoadGameVector models={0};
    uintptr_t owner=0;unsigned char blocked=0;
    if(!ng_session_identity_sample(&again) || memcmp(&again,&out->session,sizeof(again)) ||
       !read_exact(out->session.gfx+0x40u,&owner,8) || owner!=out->owner ||
       !ld_vector(owner+8u,CPO20_MODEL_LIMIT,8u,&models) || memcmp(&models,&out->models,sizeof(models)) ||
       !read_exact(target_base+0x83570CCu,&blocked,1) || blocked!=out->blocked)return FALSE;
    out->complete=TRUE;out->stage=0u;return TRUE;
}
/* Caller invokes only after two equal samples and successful RDS final2. */
static void cpo20_print(unsigned round,const Cpo20Metadata *out) {
    printf("CPO20_OWNER round=%u complete=%u phase=%u branch_lobby=1 owner_present=%u models=%d known=%u unknown=%u tree_visible=%u completed=%u blocked=%u active_contract=0 decline_binding=0 winner_proof=0 names=0 text=0 native_calls=0 target_writes=0\n",
        round,out->complete!=FALSE,out->session.phase,out->owner!=0,out->models.count,
        out->known,out->unknown,out->tree_visible,out->completed,out->blocked);
    for(unsigned i=0;i<(unsigned)out->models.count;++i) {
        const Cpo20Entry *e=&out->entry[i];
        printf("CPO20_ENTRY round=%u index=%u vtable_rva=%llX typed=%u context_match=%u manager_match=%u manager_condition=%u completed=%u path_count=%u tree_visible=%u canvas=%u modals=%d visible_modals=%u modal_role=%u focus_present=%u secondary_focus_present=%u capture_present=%u receiving=%u active_contract=0\n",
            round,i,(unsigned long long)(e->vtable-target_base),e->typed!=FALSE,e->context_match,
            e->manager_match,e->manager_condition,e->completed,e->path_count,e->tree_visible!=FALSE,
            e->canvas_result,e->modals.count,e->visible_modals,e->modal_role,e->focus!=0,
            e->focus_secondary!=0,(e->capture[0]|e->capture[1]|e->capture[2])!=0,e->receiving);
    }
}
#endif
