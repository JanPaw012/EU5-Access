/* Include after the existing engine fixture helpers, before main. The caller
 * invokes test_tooltip_natural_read(&count,&failures). This is pure own-process
 * RPM: the saved frontier is synthetic, no native frame/Show/Hide is executed. */
#include "../native/tooltip_canvas_state.inc"
#include "../native/tooltip_natural_frame.inc"

static BOOL tnrf_slots;
static uintptr_t tnrf_container_apply;
static uintptr_t tnrf_scroll_apply,tnrf_scroll_unreadable;
static uintptr_t tnrf_image_apply;
static unsigned tnrf_renderer_reads;
static BOOL tnrf_renderer_race;
static uintptr_t tnrf_title_desc_vtable,tnrf_model_payload;
static uint32_t tnrf_title_desc_type;
static uintptr_t tnrf_block_list_vtable;
static uint32_t tnrf_block_list_type;
static uintptr_t tnrf_religion_ref_vtable,tnrf_religion_database;
static uint32_t tnrf_religion_type;
static unsigned tnrf_model_payload_reads;
static uintptr_t tnrf_private_raw;
static unsigned tnrf_private_reads;
static uintptr_t tnrf_public_raw;
static unsigned tnrf_public_reads;
static uintptr_t tnrf_change_frame;
static uintptr_t tnrf_fail_read,tnrf_failure_frame,tnrf_failure_processing;
static BOOL tnrf_read_exact(uintptr_t at,void *out,SIZE_T bytes) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(tnrf_scroll_unreadable && at==tnrf_scroll_unreadable && bytes==8u)return FALSE;
    if(tnrf_model_payload && at>=tnrf_model_payload && at<tnrf_model_payload+16u)
        ++tnrf_model_payload_reads;
    if(tnrf_private_raw && at>=tnrf_private_raw && at<tnrf_private_raw+16u)
        ++tnrf_private_reads;
    if(tnrf_public_raw && at>=tnrf_public_raw && at<tnrf_public_raw+16u)
        ++tnrf_public_reads;
    /* Fail a real public CString read at a deterministic boundary and mutate
     * only own frame metadata. No timing or actual GUI thread is assumed. */
    if(tnrf_fail_read && at==tnrf_fail_read && bytes==16u) {
        tnrf_fail_read=0;
        if(tnrf_failure_frame) {
            uint16_t tick=0;memcpy(&tick,(const void *)tnrf_failure_frame,2);++tick;
            memcpy((void *)tnrf_failure_frame,&tick,2);tnrf_failure_frame=0;
        }
        if(tnrf_failure_processing) {*(unsigned char *)tnrf_failure_processing=8u;tnrf_failure_processing=0;}
        return FALSE;
    }
    if(tnrf_slots && bytes==8u) {
        if(at==base+0x75EE000u){memcpy(out,&tnrf_title_desc_vtable,8);return TRUE;}
        if(at==base+0x75EE0E8u){memcpy(out,&tnrf_block_list_vtable,8);return TRUE;}
        if(at==base+0x75ED540u){memcpy(out,&tnrf_religion_ref_vtable,8);return TRUE;}
        if(at==base+0x83515E0u){memcpy(out,&tnrf_religion_database,8);return TRUE;}
        /* Synthetic module slot, not a claim about the game's renderer VT. */
        if(at==base+0x8800010u) {
            uintptr_t value=base+0x3283D10u;
            if(tnrf_renderer_race && ++tnrf_renderer_reads>1u)++value;
            memcpy(out,&value,8);return TRUE;
        }
        static const struct {uint32_t vt,slot,function;} slots[]={
            {0x65824E0u,0x10u,0x32B4500u},
            {0x630FE00u,0x70u,0x30E1E90u},{0x630FE00u,0x78u,0xE10470u},
            {0x630FE00u,0xC8u,0xAE3000u},
            {0x630F7E0u,0x70u,0x30E1E90u},{0x630F7E0u,0x78u,0xE10DF0u},
            {0x630F7E0u,0xC8u,0xAE3000u},
            {0x630CA38u,0x70u,0x30E1E90u},{0x630CA38u,0x78u,0xDB2240u},
            {0x630CA38u,0xC8u,0xAE3000u},
            {0x6315CE8u,0x70u,0x30E1E90u},{0x6315CE8u,0x78u,0xE09DE0u},
            {0x6315CE8u,0xC8u,0xAE3000u},
            {0x656D6E8u,0x70u,0x30E1E90u},{0x656D6E8u,0x78u,0x312F780u},
            {0x656D6E8u,0xC8u,0xAE3000u},
            {0x657F3A8u,0x70u,0x30E1E90u},{0x657F3A8u,0x78u,0x32832B0u},
            {0x657F3A8u,0xC8u,0xAE3000u},
            {TEXT_VTABLE_RVA,0x70u,0x30E1E90u},{TEXT_VTABLE_RVA,0x78u,0xE0DA10u},
            {TEXT_VTABLE_RVA,0xC8u,0xAE3000u},
            {TEXT_VTABLE_RVA,0x260u,0x6C4F40u},{TEXT_VTABLE_RVA,0x278u,0x3163520u},
            {0x6578178u,0x10u,0x3265290u}
        };
        for(unsigned i=0;i<sizeof(slots)/sizeof(slots[0]);++i)
            if(at==base+slots[i].vt+slots[i].slot) {
                uintptr_t value=base+slots[i].function;
                if(slots[i].vt==0x656D6E8u && slots[i].slot==0x78u)value=tnrf_container_apply;
                if(slots[i].vt==0x630CA38u && slots[i].slot==0x78u)value=tnrf_scroll_apply;
                if(slots[i].vt==0x65824E0u)value=tnrf_image_apply;
                memcpy(out,&value,8);return TRUE;
            }
    }
    if(tnrf_slots && bytes==4u && at==base+0x8417404u) {
        memcpy(out,&tnrf_title_desc_type,4);return TRUE;
    }
    if(tnrf_slots && bytes==4u && at==base+0x84175E4u) {
        memcpy(out,&tnrf_block_list_type,4);return TRUE;
    }
    if(tnrf_slots && bytes==4u && at==base+0x8355E44u) {
        memcpy(out,&tnrf_religion_type,4);return TRUE;
    }
    if(tnrf_slots && bytes==4u && (at==base+0x8350D08u || at==base+0x83521A4u)) {
        uint32_t value=at==base+0x8350D08u?1u:UINT32_MAX;memcpy(out,&value,4);return TRUE;
    }
    if(tnrf_change_frame && at==tnrf_change_frame && bytes==2u) {
        BOOL result=read_exact(at,out,bytes);uint16_t value=0;
        if(result) {memcpy(&value,out,2);++value;memcpy((void *)at,&value,2);}
        tnrf_change_frame=0;return result;
    }
    return read_exact(at,out,bytes);
}
/* Only new reader code sees these exact EXE metadata substitutions. Existing
 * Tte cache, source, model, property and member helpers retain actual RPM. */
#define read_exact tnrf_read_exact
#include "../native/tooltip_natural_read.inc"
#undef read_exact

typedef struct TnrFixture {
    Fixture common;
    unsigned char public_text[0x420],hidden[0x300],private_text[0x420],anchor[0x300],sibling[0x300];
    unsigned char text_supply[0x108],self[64],listener[0x48],callback[0x20];
    unsigned char request[0xD0],main[0x60],models[8],property[0x1D8];
    unsigned char religion_database[0x40],religion_slots[32],religion_object[32],state_text[0x420];
    unsigned char image_renderer[0x98];
    uintptr_t root_children[2],hidden_children[1],anchor_children[3],relocated_children[4],bool_type;
    char raw[128],identifier[64];
    TteSource source;TnfOrigin origin;TnrContext reader;
    TnfObserver observer;TnfProof frontier;TnrDocument document,scratch;
    unsigned once_calls,once_samples,once_phase;
    BOOL once_fail;
} TnrFixture;

/* A seam for the production reader wrapper, not an RDS/runtime proof. The
 * callback may run once only; the closing boundary can refuse its result. */
static BOOL tnrf_read_once(void *opaque,unsigned phase,TteReadBoundarySample sample,void *sample_opaque) {
    TnrFixture *f=opaque;++f->once_calls;f->once_phase=phase;++f->once_samples;
    BOOL okay=sample(sample_opaque);return okay && !f->once_fail;
}
static BOOL tnrf_zero(const void *buffer,size_t bytes) {
    const unsigned char *p=buffer;for(size_t i=0;i<bytes;++i)if(p[i])return FALSE;
    return TRUE;
}

static BOOL tnrf_source_current(void *opaque,const TteSource *source) {
    TnrFixture *f=opaque;uintptr_t vt=0,context=0,definition=0;
    return source && source->source==(uintptr_t)f->common.source &&
        source->context==(uintptr_t)f->common.context && source->generation==17u &&
        !source->actual_text && !source->manager && !source->owned_cache && !source->cache_depth &&
        read_exact(source->source,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA &&
        read_exact(source->source+0xE0,&context,8) && context==source->context &&
        read_exact(source->source+0x1D8,&definition,8) && definition==(uintptr_t)f->common.definition;
}
static BOOL tnrf_prefab_bound(void *opaque,const TteSource *source,uintptr_t prefab) {
    TnrFixture *f=opaque;
    return prefab==(uintptr_t)f->common.root && tnrf_source_current(opaque,source) &&
        tte_root_prefab_bound(source,prefab);
}
static int tnrf_read(void *opaque,uintptr_t at,void *out,size_t bytes) {
    (void)opaque;return tnrf_read_exact(at,out,bytes);
}
static uint32_t tnrf_thread(void *opaque) {(void)opaque;return GetCurrentThreadId();}
static int tnrf_identity(void *opaque,const TnfOrigin *origin) {
    TnrContext *c=opaque;return tnf_origin_same(origin,&c->origin) && tnr_identity_current(c);
}
static int tnrf_canvas(void *opaque,uintptr_t context,uintptr_t widget,int visible) {
    TncState state={0};return tnc_current(tnrf_read,opaque,context,widget,visible,&state)==TNC_OK;
}
static void tnrf_cstring(void *widget,const char *value,char *storage,size_t capacity) {
    unsigned length=(unsigned)strlen(value);memset((unsigned char *)widget+0x3C8,0,16);
    if(length<=14u) {
        memcpy((unsigned char *)widget+0x3C8,value,length+1u);
        ((unsigned char *)widget)[0x3D7]=(unsigned char)length;
    } else {
        memcpy(storage,value,length+1u);ptr(widget,0x3C8,(uintptr_t)storage);
        u32(widget,0x3D0,length);u32(widget,0x3D4,0x80000000u|(uint32_t)capacity);
    }
}
static void tnrf_name(void *widget,const char *value,char *heap) {
    unsigned length=(unsigned)strlen(value);memset((unsigned char *)widget+0x198,0,16);
    if(heap) {
        memcpy(heap,value,length+1u);ptr(widget,0x198,(uintptr_t)heap);
        u32(widget,0x1A0,length);u32(widget,0x1A4,0x80000000u|(length+1u));
    } else {
        memcpy((unsigned char *)widget+0x198,value,length+1u);
        ((unsigned char *)widget)[0x1A7]=(unsigned char)length;
    }
}
static void tnrf_setup(TnrFixture *f) {
    ZeroMemory(f,sizeof(*f));setup(&f->common);setup_extra(&f->common);
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),context=(uintptr_t)f->common.context;
    uintptr_t root=(uintptr_t)f->common.root,text_widget=(uintptr_t)f->public_text;
    ptr(f->common.source,0,base+TEXT_VTABLE_RVA);ptr(f->common.source,0xE0,context);
    ptr(f->common.context,0xD8,root);
    ptr(f->common.root,0,base+0x6315CE8u);ptr(f->common.root,0xF8,(uintptr_t)f->root_children);
    u32(f->common.root,0x100,2);u32(f->common.root,0x104,2);
    f->root_children[0]=text_widget;f->root_children[1]=(uintptr_t)f->hidden;
    ptr(f->public_text,0,base+TEXT_VTABLE_RVA);ptr(f->public_text,0xE0,context);
    ptr(f->public_text,0xF0,root);u32(f->public_text,0x244,UINT32_MAX);
    ptr(f->public_text,0xE8,(uintptr_t)f->text_supply);
    ptr(f->text_supply,0x90,(uintptr_t)f->self);u32(f->text_supply,0x98,1);u32(f->text_supply,0x9C,1);
    ptr(f->self,0,text_widget);f->self[0x30]=1;u32(f->self,0x38,77u);
    memcpy(f->public_text+0x198,"TooltipText",11);f->public_text[0x1A7]=11;
    tnrf_cstring(f->public_text,"Naglowek\n#TOOLTIP:TYPE,item Odnosnik#!",f->raw,sizeof(f->raw));
    ptr(f->hidden,0,base+0x6315CE8u);ptr(f->hidden,0xE0,context);ptr(f->hidden,0xF0,root);
    u32(f->hidden,0xD8,0x18u);u32(f->hidden,0x244,UINT32_MAX);
    ptr(f->hidden,0xF8,(uintptr_t)f->hidden_children);u32(f->hidden,0x100,1);u32(f->hidden,0x104,1);
    f->hidden_children[0]=(uintptr_t)f->private_text;
    ptr(f->private_text,0,base+TEXT_VTABLE_RVA);ptr(f->private_text,0xE0,context);
    ptr(f->private_text,0xF0,(uintptr_t)f->hidden);u32(f->private_text,0x244,UINT32_MAX);
    memcpy(f->private_text+0x198,"sdk_editbox",12);f->private_text[0x1A7]=11;
    tnrf_cstring(f->private_text,"PRIVATE",NULL,0);
    u32(f->common.root,0x244,UINT32_MAX);
    f->source.source=(uintptr_t)f->common.source;f->source.context=context;f->source.generation=17;
    f->origin=(TnfOrigin){f->source.source,context,root,(uintptr_t)f->common.definition,11u,17u,GetCurrentThreadId()};
    TteOps ops={0};ops.source_current=tnrf_source_current;ops.prefab_bound=tnrf_prefab_bound;ops.opaque=f;
    tnr_initialize(&f->reader,&ops,&f->source,&f->origin,root);
    tnr_set_canvas(&f->reader,tnrf_canvas,&f->reader);
    TnfOps frame_ops={tnrf_read,tnrf_thread,tnrf_identity,tnr_semantic_sample,tnrf_canvas,&f->reader,NULL,NULL,NULL};
    tnf_initialize(&f->observer,&frame_ops);f->observer.origin=f->origin;
    f->frontier.epoch=1;f->frontier.frame.origin=f->origin;
    f->frontier.frame.root[0]=root;f->frontier.frame.thread=GetCurrentThreadId();
    tnrf_slots=TRUE;tnrf_private_raw=(uintptr_t)f->private_text+0x3C8u;tnrf_private_reads=0;
    tnrf_container_apply=base+0x312F780u;
    tnrf_scroll_apply=base+0xDB2240u;tnrf_scroll_unreadable=0;
    tnrf_image_apply=base+0x32B4500u;
    tnrf_renderer_reads=0;tnrf_renderer_race=FALSE;
    tnrf_title_desc_vtable=base+0x6325760u;tnrf_title_desc_type=393u;
    tnrf_block_list_vtable=base+0x6325900u;tnrf_block_list_type=399u;
    tnrf_religion_ref_vtable=base+0x62CA300u;tnrf_religion_type=86u;
    tnrf_religion_database=(uintptr_t)f->religion_database;
    tnrf_model_payload=0;tnrf_model_payload_reads=0;
    tnrf_public_raw=(uintptr_t)f->public_text+0x3C8u;tnrf_public_reads=0;tnrf_change_frame=0;
    tnrf_fail_read=tnrf_failure_frame=tnrf_failure_processing=0;
}
static TnfResult tnrf_capture(TnrFixture *f) {
    return tnf_walk(&f->observer,&f->frontier.frame,(uintptr_t)f->common.root,0,0,1,NULL);
}
static TnfResult tnrf_anchored_capture(TnrFixture *f) {
    uintptr_t context=(uintptr_t)f->common.context,anchor=(uintptr_t)f->anchor;
    ptr(f->anchor,0,(uintptr_t)GetModuleHandleW(NULL)+0x6315CE8u);ptr(f->anchor,0xE0,context);
    ptr(f->anchor,0xF8,(uintptr_t)f->anchor_children);u32(f->anchor,0x100,1);u32(f->anchor,0x104,1);
    u32(f->anchor,0x244,UINT32_MAX);f->anchor_children[0]=(uintptr_t)f->common.root;
    ptr(f->sibling,0,(uintptr_t)GetModuleHandleW(NULL)+0x6315CE8u);
    ptr(f->sibling,0xE0,context);ptr(f->sibling,0xF0,anchor);
    ptr(f->common.context,0xD8,anchor);ptr(f->common.root,0xF0,anchor);
    f->frontier.frame.root[0]=anchor;f->frontier.frame.path_count=1;
    TnfResult r=tnf_node_read(&f->observer,anchor,0,0,&f->frontier.frame.path[0]);
    if(r!=TNF_OK)return r;
    return tnf_walk(&f->observer,&f->frontier.frame,(uintptr_t)f->common.root,anchor,0,1,NULL);
}
static void tnrf_hide(TnrFixture *f) {
    /* Simulate only the observed metadata after an external Hide has drained. */
    u32(f->common.root,0xD8,0x18u);u32(f->public_text,0xD8,8u);
}
static void tnrf_captured(TnrFixture *f) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget=(uintptr_t)f->public_text;
    ptr(f->public_text,0x2D0,(uintptr_t)f->listener);u32(f->public_text,0x2D8,1);u32(f->public_text,0x2DC,1);
    ptr(f->listener,0x40,(uintptr_t)f->callback);ptr(f->callback,0,base+0x6578178u);
    ptr(f->callback,8,widget);ptr(f->callback,0x10,(uintptr_t)f->request);f->text_supply[0x101]=1;
    ptr(f->request,0,(uintptr_t)f->main);u32(f->request,8,1);u32(f->request,0xC,1);
    ptr(f->request,0xB8,(uintptr_t)f->models);u32(f->request,0xC0,1);u32(f->request,0xC4,1);
    u32(f->models,0,77u);u32(f->request,0x38,3);ptr(f->request,0x40,base+0x791520u);
    u32(f->request,0x58,UINT32_MAX);u32(f->request,0x64,UINT32_MAX);
    u32(f->main,0x20,1);ptr(f->main,0x28,base+0x3113BE0u);u32(f->main,0x40,77u);
}
static void tnrf_uber_string(TnrFixture *f,unsigned property,unsigned indirect) {
    tnrf_setup(f);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    ptr(f->public_text,0,base+0x6315CE8u);
    ptr(f->public_text,0xF8,(uintptr_t)f->anchor_children);
    u32(f->public_text,0x100,1);u32(f->public_text,0x104,1);
    f->anchor_children[0]=(uintptr_t)f->state_text;
    ptr(f->state_text,0,base+TEXT_VTABLE_RVA);
    ptr(f->state_text,0xE0,(uintptr_t)f->common.context);ptr(f->state_text,0xF0,(uintptr_t)f->public_text);
    u32(f->state_text,0x244,UINT32_MAX);tnrf_name(f->state_text,"TooltipText",NULL);
    tnrf_cstring(f->state_text,"Public body",NULL,0);
    ptr(f->text_supply,0,(uintptr_t)f->property);u32(f->text_supply,8,1);u32(f->text_supply,0xC,1);
    u32(f->property,0x20,property);f->bool_type=base+0x6292C58u;
    ptr(f->property,0x30,(uintptr_t)&f->bool_type);
    ZeroMemory(f->public_text+0x368u,16);
    if(indirect) {
        memcpy(f->identifier,"long_applied_state",19);
        ptr(f->public_text,0x368,(uintptr_t)f->identifier);
        u32(f->public_text,0x370,18u);u32(f->public_text,0x374,0x80000000u|64u);
    } else {memcpy(f->public_text+0x368,"state",6);f->public_text[0x377]=5u;}
    tnrf_public_raw=(uintptr_t)f->state_text+0x3C8u;
}
#define TNR_CHECK(c) do {++*checked;if(!(c)){++*failed;fprintf(stderr,"FAIL natural_read line%d\n",__LINE__);}}while(0)
static void test_tooltip_natural_read(unsigned *checked,unsigned *failed) {
    TnrFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));
    TNR_CHECK(f!=NULL);if(!f)return;
    tnrf_setup(f);
    TNR_CHECK(tnrf_capture(f)==TNF_OK);
    TNR_CHECK(f->frontier.frame.node_count==3u && !f->frontier.frame.node[0].hidden &&
        !f->frontier.frame.node[1].hidden && f->frontier.frame.node[2].hidden && !tnrf_private_reads);
    tnrf_hide(f);
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK);
    TNR_CHECK(f->document.document.loaded && f->document.document.segment_count==1u &&
        f->document.document.node_count==3u &&
        f->document.document.segment[0].widget==(uintptr_t)f->public_text &&
        !wcscmp(f->document.document.raw,L"Naglowek\n#TOOLTIP:TYPE,item Odnosnik#!") &&
        !tnrf_private_reads && tnrf_public_reads);
    TNR_CHECK(tnr_document_current(&f->reader,&f->document));
    /* Exactly one hidden read, and no provisional document survives final2.
     * A different synthetic HWND owner tests phase selection without claiming
     * that this fixture executes the game's real HWND/worker handoff. */
    f->reader.ops.read_once_boundary=tnrf_read_once;
    TnrCurrent once_status=TNR_CHANGED;
    TNR_CHECK(tnr_read_hidden_with_status(&f->reader,&f->frontier,&f->scratch,&once_status)==TTE_OK &&
        once_status==TNR_CURRENT && f->once_calls==1u && f->once_samples==1u &&
        f->once_phase==TTE_READ_ACTOR && f->scratch.document.loaded);
    f->once_fail=TRUE;memset(&f->scratch,0xA5,sizeof(f->scratch));
    TNR_CHECK(tnr_read_hidden_with_status(&f->reader,&f->frontier,&f->scratch,&once_status)==TTE_UNCONFIRMED &&
        once_status==TNR_CHANGED && f->once_calls==2u && f->once_samples==2u &&
        tnrf_zero(&f->scratch,sizeof(f->scratch)));
    f->once_fail=FALSE;f->reader.origin.hwnd_thread=GetCurrentThreadId()==1u?2u:1u;
    f->frontier.frame.origin.hwnd_thread=f->reader.origin.hwnd_thread;
    f->frontier.frame.thread=f->reader.origin.hwnd_thread;
    TNR_CHECK(tnr_read_hidden_with_status(&f->reader,&f->frontier,&f->scratch,&once_status)==TTE_OK &&
        once_status==TNR_CURRENT && f->once_calls==3u && f->once_samples==3u &&
        f->once_phase==TTE_READ_WORKER);
    f->reader.origin.hwnd_thread=f->origin.hwnd_thread;
    f->frontier.frame.origin.hwnd_thread=f->frontier.frame.thread=f->origin.hwnd_thread;
    f->reader.ops.read_once_boundary=NULL;
    /* This reader uses the saved frontier after observer/list disarm. */
    f->observer.active=1;TNR_CHECK(tnf_disarm(&f->observer)==TNF_OK);
    ptr(f->common.context,0x430,(uintptr_t)f->private_text);
    u32(f->private_text,0x18,19u);u32(f->private_text,0x1C,19u);
    TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads);
    /* A short inline ID must never be treated as its ASCII integer pointer. */
    tnrf_setup(f);tnrf_name(f->public_text,"text",NULL);
    TNR_CHECK(tnrf_capture(f)==TNF_OK && tnrf_public_reads);
    tnrf_setup(f);tnrf_name(f->common.root,"Name",NULL);
    TNR_CHECK(tnrf_capture(f)==TNF_OK && tnrf_public_reads);
    tnrf_setup(f);tnrf_name(f->public_text,"public_name",f->identifier);
    TNR_CHECK(tnrf_capture(f)==TNF_OK && tnrf_public_reads);
    tnrf_setup(f);tnrf_name(f->public_text,"sdk_editbox",NULL);
    TNR_CHECK(tnrf_capture(f)!=TNF_OK && f->reader.reason==TNR_REASON_PRIVATE && !tnrf_public_reads);
    tnrf_setup(f);tnrf_name(f->public_text,"sdk_editbox",f->identifier);
    TNR_CHECK(tnrf_capture(f)!=TNF_OK && f->reader.reason==TNR_REASON_PRIVATE && !tnrf_public_reads);
    tnrf_setup(f);f->public_text[0x1A7]=0x7Fu;
    TNR_CHECK(tnrf_capture(f)!=TNF_OK && f->reader.reason==TNR_REASON_CLASS && !tnrf_public_reads);
    tnrf_setup(f);tnrf_name(f->public_text,"public_name",f->identifier);
    u32(f->public_text,0x1A4,0x80000000u|11u);
    TNR_CHECK(tnrf_capture(f)!=TNF_OK && f->reader.reason==TNR_REASON_CLASS && !tnrf_public_reads);
    /* Recreate the original saved public document for the freshness cases. */
    tnrf_setup(f);TNR_CHECK(tnrf_capture(f)==TNF_OK);tnrf_hide(f);
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK);
    u32(f->common.context,0x4C4,23u);
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_CURRENT &&
        tnr_document_current(&f->reader,&f->document));
    unsigned before_busy=tnrf_public_reads;
    f->common.context[0x168]=8;
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_BUSY &&
        !tnr_document_current(&f->reader,&f->document) && tnrf_public_reads==before_busy);
    memset(&f->scratch,0xA5,sizeof(f->scratch));
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->scratch)==TTE_UNCONFIRMED &&
        !f->scratch.document.loaded && !f->scratch.document.length && tnrf_public_reads==before_busy);
    f->common.context[0x168]=0;
    InterlockedExchange(&f->reader.reason,TNR_REASON_TEXT);InterlockedExchange(&f->reader.lock,1);
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_BUSY &&
        !tnr_document_current(&f->reader,&f->document) && f->reader.reason==TNR_REASON_TEXT &&
        tnrf_public_reads==before_busy);
    InterlockedExchange(&f->reader.lock,0);
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_CURRENT);
    tnrf_change_frame=(uintptr_t)f->common.context+0x4C4u;
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_BUSY && !tnrf_change_frame);
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_CURRENT);
    /* A failed collect still samples the closing frame. An ordinary update
     * must not be reported as a stable source/content change. */
    tnrf_fail_read=tnrf_public_raw;tnrf_failure_frame=(uintptr_t)f->common.context+0x4C4u;
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_BUSY &&
        !tnrf_fail_read && !tnrf_failure_frame && f->reader.reason==TNR_REASON_FRAME);
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_CURRENT);
    tnrf_fail_read=tnrf_public_raw;tnrf_failure_processing=(uintptr_t)f->common.context+0x168u;
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_BUSY &&
        !tnrf_fail_read && !tnrf_failure_processing && f->common.context[0x168]==8u);
    f->common.context[0x168]=0;
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_CURRENT);
    f->private_text[0x3C8]='X';
    TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads);
    /* Borrowed model identity is fresh even when the returned raw TEXT is
     * byte-for-byte unchanged and there is no captured listener. */
    ptr(f->self,0,(uintptr_t)f->private_text);
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_CHANGED &&
        !strcmp(f->raw,"Naglowek\n#TOOLTIP:TYPE,item Odnosnik#!"));
    ptr(f->self,0,(uintptr_t)f->public_text);TNR_CHECK(tnr_document_current(&f->reader,&f->document));
    f->self[0x30]=3;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));f->self[0x30]=1;
    f->raw[0]='X';TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_CHANGED &&
        !tnr_document_current(&f->reader,&f->document));f->raw[0]='N';
    TNR_CHECK(tnr_document_status(&f->reader,&f->document)==TNR_CURRENT);
    ptr(f->common.extra_widget_functor,8,(uintptr_t)GetModuleHandleW(NULL)+0xE8E780u+1u);
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    ptr(f->common.extra_widget_functor,8,(uintptr_t)GetModuleHandleW(NULL)+0xE8E780u);
    ptr(f->common.source,0xE0,(uintptr_t)f->hidden);
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    ptr(f->common.source,0xE0,(uintptr_t)f->common.context);
    ptr(f->common.definition,0x58,(uintptr_t)f->hidden);
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    ptr(f->common.definition,0x58,(uintptr_t)f->common.root);
    f->root_children[0]=(uintptr_t)f->private_text;
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));f->root_children[0]=(uintptr_t)f->public_text;
    TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads);
    /* A nested native cache is a sibling under the saved tooltip anchor.
     * Its content is irrelevant to this document, but reciprocal ownership
     * of the saved prefab must stay unique in the fresh bounded vector. */
    tnrf_setup(f);TNR_CHECK(tnrf_anchored_capture(f)==TNF_OK);tnrf_hide(f);
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK);
    f->anchor_children[1]=(uintptr_t)f->sibling;u32(f->anchor,0x100,3);u32(f->anchor,0x104,2);
    TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads);
    f->relocated_children[0]=(uintptr_t)f->common.root;f->relocated_children[1]=(uintptr_t)f->sibling;
    ptr(f->anchor,0xF8,(uintptr_t)f->relocated_children);u32(f->anchor,0x100,4);
    TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads);
    f->relocated_children[0]=(uintptr_t)f->sibling;
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    f->relocated_children[0]=f->relocated_children[1]=(uintptr_t)f->common.root;
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    f->relocated_children[1]=(uintptr_t)f->sibling;
    TNR_CHECK(tnr_document_current(&f->reader,&f->document));
    /* Originally public private editors, unknown families and properties are
     * refused before returning any body, rather than silently pruned. */
    tnrf_setup(f);u32(f->hidden,0xD8,0);
    TNR_CHECK(tnrf_capture(f)!=TNF_OK && !tnrf_private_reads);
    tnrf_setup(f);ptr(f->public_text,0,(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA+8u);
    TNR_CHECK(tnrf_capture(f)!=TNF_OK);
    tnrf_setup(f);ptr(f->text_supply,0,(uintptr_t)f->property);u32(f->text_supply,8,1);u32(f->text_supply,0xC,1);
    u32(f->property,0x20,UINT32_MAX);
    TNR_CHECK(tnrf_capture(f)!=TNF_OK && f->reader.reason==TNR_REASON_PROPERTY);
    tnrf_setup(f);ptr(f->text_supply,0x18,(uintptr_t)f->property);
    u32(f->text_supply,0x20,1);u32(f->text_supply,0x24,1);u32(f->property,0x20,0x306u);
    f->bool_type=(uintptr_t)GetModuleHandleW(NULL)+0x6292C58u;
    ptr(f->property,0x30,(uintptr_t)&f->bool_type);f->property[0x38]=1;
    TNR_CHECK(tnrf_capture(f)==TNF_OK);tnrf_hide(f);
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
        f->document.document.node[1].has_visibility_expression &&
        tnr_document_current(&f->reader,&f->document));
    f->property[0x38]=0;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    f->property[0x38]=2;memset(&f->scratch,0xA5,sizeof(f->scratch));
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->scratch)==TTE_UNCONFIRMED &&
        f->reader.reason==TNR_REASON_BOOL && !f->scratch.document.loaded && !f->scratch.document.length);
    /* Natural observed captured visibility has no manual hidden/leaf/no381
     * dispatch gate. Its request identity and exact callees still stay fresh. */
    tnrf_setup(f);tnrf_captured(f);
    TNR_CHECK(tnrf_capture(f)==TNF_OK);tnrf_hide(f);
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
        tnr_document_current(&f->reader,&f->document));
    ptr(f->request,0x40,(uintptr_t)GetModuleHandleW(NULL)+0x791521u);
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    ptr(f->request,0x40,(uintptr_t)GetModuleHandleW(NULL)+0x791520u);
    TNR_CHECK(tnr_document_current(&f->reader,&f->document));
    memcpy(f->common.captured_request_clone,f->request,sizeof(f->request));
    ptr(f->callback,0x10,(uintptr_t)f->common.captured_request_clone);
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    /* The retained outside path admits the measured lobby layer size, while
     * no sibling content/model is read and the owned subtree remains256. */
    uintptr_t wide_anchor[513];for(unsigned i=0;i<513u;++i)wide_anchor[i]=0x20000u+(uintptr_t)i*8u;
    tnrf_setup(f);TNR_CHECK(tnrf_anchored_capture(f)==TNF_OK);
    wide_anchor[292]=(uintptr_t)f->common.root;ptr(f->anchor,0xF8,(uintptr_t)wide_anchor);
    u32(f->anchor,0x100,512u);u32(f->anchor,0x104,293u);tnrf_hide(f);
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK);
    TNR_CHECK(tnr_document_current(&f->reader,&f->document));
    u32(f->anchor,0x104,512u);TNR_CHECK(tnr_document_current(&f->reader,&f->document));
    u32(f->anchor,0x100,513u);u32(f->anchor,0x104,513u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    u32(f->anchor,0x100,293u);u32(f->anchor,0x104,293u);wide_anchor[0]=(uintptr_t)f->common.root;
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    /* Real reader over the newly recognized class: capture/read/current,
     * then a valid-to-valid VT change must still invalidate its document. */
    tnrf_setup(f);ptr(f->common.root,0,(uintptr_t)GetModuleHandleW(NULL)+0x656D6E8u);
    TNR_CHECK(tnrf_capture(f)==TNF_OK);tnrf_hide(f);
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
        f->document.document.loaded && tnr_document_current(&f->reader,&f->document));
    ptr(f->common.root,0,(uintptr_t)GetModuleHandleW(NULL)+0x6315CE8u);
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    tnrf_setup(f);ptr(f->common.root,0,(uintptr_t)GetModuleHandleW(NULL)+0x656D6E8u);
    ++tnrf_container_apply;
    TnfSemantic typed_sample={0};
    TNR_CHECK(tnf_semantic_status(tnr_semantic_sample_typed(&f->reader,(uintptr_t)f->common.root,
        (uintptr_t)GetModuleHandleW(NULL)+0x656D6E8u,0,&typed_sample))==TNF_UNSUPPORTED);
    /* The container extension does not admit its extra unknown property. */
    tnrf_setup(f);ptr(f->common.root,0,(uintptr_t)GetModuleHandleW(NULL)+0x656D6E8u);
    ptr(f->text_supply,0,(uintptr_t)f->property);u32(f->text_supply,8,1);u32(f->text_supply,0xC,1);
    u32(f->property,0x20,0x3CAu);
    TNR_CHECK(tnrf_capture(f)!=TNF_OK && !f->document.document.loaded);
    /* The same common class also occurs as a visible inner layout. Exercise
     * the whole saved-frontier reader there, without a tooltip/country name
     * exception, and retain exact identity at both container positions. */
    tnrf_setup(f);
    uintptr_t container_vt=(uintptr_t)GetModuleHandleW(NULL)+0x656D6E8u;
    ptr(f->common.root,0,container_vt);
    ptr(f->anchor,0,container_vt);ptr(f->anchor,0xE0,(uintptr_t)f->common.context);
    ptr(f->anchor,0xF0,(uintptr_t)f->common.root);u32(f->anchor,0x244,UINT32_MAX);
    ptr(f->anchor,0xF8,(uintptr_t)f->anchor_children);u32(f->anchor,0x100,1);u32(f->anchor,0x104,1);
    f->root_children[0]=(uintptr_t)f->anchor;f->anchor_children[0]=(uintptr_t)f->public_text;
    ptr(f->public_text,0xF0,(uintptr_t)f->anchor);
    TNR_CHECK(tnrf_capture(f)==TNF_OK && f->frontier.frame.node_count==4u && !tnrf_private_reads);
    tnrf_hide(f);u32(f->anchor,0xD8,8u);
    TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
        f->document.document.loaded && f->document.document.segment_count==1u &&
        tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads);
    ptr(f->anchor,0,(uintptr_t)GetModuleHandleW(NULL)+0x6315CE8u);
    TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    tnrf_setup(f);f->self[0x30]=2u;
    static TtdTrace model_trace;ZeroMemory(&model_trace,sizeof(model_trace));model_trace.serial=97;
    TtdContext trace_saved=ttd_enter(&model_trace,TTD_POST,TTD_FRAME,1);
    TNR_CHECK(tnf_semantic_status(tnr_semantic_sample_typed(&f->reader,(uintptr_t)f->public_text,
        (uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA,0,&typed_sample))==TNF_UNSUPPORTED);
    TtdBucket *model_bucket=ttd_bucket();
    TNR_CHECK(model_bucket->last.clause==TTD_MODEL_DETAIL && model_bucket->last.detail==38u &&
        model_bucket->last.category==77u && model_bucket->last.result==2u && !tnrf_private_reads);
    TNR_CHECK(model_bucket->first.clause==TTD_MODEL_DETAIL && model_bucket->first.detail==38u &&
        model_bucket->first.category==77u && model_bucket->first.result==2u);
    ttd_fail(TTD_ENV,12u,0,0,0,0);
    TNR_CHECK(model_bucket->last.clause==TTD_MODEL_DETAIL);
    ttd_leave(trace_saved);
    /* The shared pointer model works both at the root and inside the natural
     * frontier. Only its active inline/indirect identity is read; no pointed
     * payload and no converter is executed. A later identity change revokes
     * the document, including under a stable tree/vector header. */
    for(unsigned family=0;family<2u;++family)
    for(unsigned placement=0;placement<2u;++placement)for(unsigned indirect=0;indirect<2u;++indirect) {
        tnrf_setup(f);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        uintptr_t descriptor=base+(family?0x75EE0E8u:0x75EE000u);
        uintptr_t getter=base+(family?0xEB3120u:0xEB33C0u);
        uint32_t *registered=family?&tnrf_block_list_type:&tnrf_title_desc_type;
        uintptr_t *model_vtable=family?&tnrf_block_list_vtable:&tnrf_title_desc_vtable;
        unsigned char *record=placement?f->self:f->common.root_models[0];
        unsigned char *supply=placement?f->text_supply:f->common.supply;
        ptr(supply,0x90,(uintptr_t)record);u32(supply,0x98,1);u32(supply,0x9C,1);
        ptr(record,0,descriptor+indirect);ptr(record,0x28,getter);
        record[0x30]=2u;record[0x3C]=1u;u32(record,0x38,*registered);
        uintptr_t *value=indirect?(uintptr_t *)f->models:(uintptr_t *)(record+8u);
        if(indirect)ptr(record,8,(uintptr_t)value);
        *value=(uintptr_t)f->anchor;tnrf_model_payload=(uintptr_t)f->anchor;
        TNR_CHECK(tnrf_capture(f)==TNF_OK && !tnrf_model_payload_reads && !tnrf_private_reads);
        tnrf_hide(f);
        TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
            f->document.document.loaded && tnr_document_current(&f->reader,&f->document) && !tnrf_model_payload_reads);
        *value=(uintptr_t)f->sibling;
        TNR_CHECK(!tnr_document_current(&f->reader,&f->document));*value=(uintptr_t)f->anchor;
        ++*registered;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));--*registered;
        ++*model_vtable;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));--*model_vtable;
        ptr(record,0x28,getter+1u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        ptr(record,0x28,base+(family?0xEB33C0u:0xEB3120u));
        TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        ptr(record,0x28,getter);TNR_CHECK(tnr_document_current(&f->reader,&f->document));
        ptr(record,0,descriptor+8u+indirect);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        TNR_CHECK(!tnrf_model_payload_reads && !tnrf_private_reads);
    }
    /* The measured TPdxRef converter is shared by every use of that model,
     * at a root or an inner node. Only full-reference/database metadata is
     * read; bytes after the full ID and all private text remain untouched. */
    for(unsigned placement=0;placement<2u;++placement)for(unsigned indirect=0;indirect<2u;++indirect) {
        tnrf_setup(f);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        unsigned char *record=placement?f->self:f->common.root_models[0];
        unsigned char *supply=placement?f->text_supply:f->common.supply;
        ptr(supply,0x90,(uintptr_t)record);u32(supply,0x98,1);u32(supply,0x9C,1);
        ptr(record,0,base+0x75ED540u+indirect);ptr(record,0x28,base+0x41AD770u);
        record[0x30]=3u;record[0x3C]=1u;u32(record,0x38,86u);
        unsigned char *value=indirect?f->models:record+8u;
        if(indirect)ptr(record,8,(uintptr_t)value);
        u32(value,0,0xAB000001u);
        ptr(f->religion_database,0x30,(uintptr_t)f->religion_slots);u32(f->religion_database,0x3C,2u);
        ptr(f->religion_slots,24,(uintptr_t)f->religion_object);u32(f->religion_object,8,0xAB000001u);
        tnrf_model_payload=(uintptr_t)f->religion_object+12u;
        TNR_CHECK(tnrf_capture(f)==TNF_OK && !tnrf_model_payload_reads && !tnrf_private_reads);
        tnrf_hide(f);
        TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
            f->document.document.loaded && tnr_document_current(&f->reader,&f->document));
        u32(value,0,0xAC000001u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        u32(value,0,0xAB000001u);
        u32(f->religion_object,8,0xAC000001u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        u32(f->religion_object,8,0xAB000001u);
        ptr(f->religion_slots,24,(uintptr_t)f->sibling);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        ptr(f->religion_slots,24,(uintptr_t)f->religion_object);
        ++tnrf_religion_type;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));--tnrf_religion_type;
        ++tnrf_religion_ref_vtable;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));--tnrf_religion_ref_vtable;
        tnrf_religion_database=0;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        tnrf_religion_database=(uintptr_t)f->religion_database;
        u32(f->religion_database,0x3C,1u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        u32(f->religion_database,0x3C,2u);
        u32(value,0,UINT32_MAX);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        u32(value,0,0xAB000001u);
        ptr(record,0x28,base+0x41AD770u+1u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        ptr(record,0x28,base+0x41AD770u);
        TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_model_payload_reads && !tnrf_private_reads);
        ptr(record,0,base+0x75ED540u+8u+indirect);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    }
    /* Both declared aliases use one exact consumer/layout. The state itself
     * is metadata only: a change revokes the document even when its public
     * body and tree do not change; it is never appended to speech/text. */
    for(unsigned family=0;family<4u;++family)for(unsigned alias=0;alias<2u;++alias)for(unsigned indirect=0;indirect<2u;++indirect) {
        tnrf_uber_string(f,alias?0x3310u:0x3A2Fu,indirect);
        unsigned state_at=family?0x3B0u:0x368u,controller_at=family?0x3E0u:0x398u,pending_at=family?0x400u:0x3B8u;
        if(family) {
            ptr(f->public_text,0,(uintptr_t)GetModuleHandleW(NULL)+
                (family==1u?0x630FE00u:family==2u?0x630F7E0u:0x630CA38u));
            memcpy(f->public_text+state_at,f->public_text+0x368u,16);ZeroMemory(f->public_text+0x368u,16);
        }
        TNR_CHECK(tnrf_capture(f)==TNF_OK && !tnrf_private_reads);
        tnrf_hide(f);u32(f->state_text,0xD8,8u);
        TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
            !wcscmp(f->document.document.raw,L"Public body") && tnr_document_current(&f->reader,&f->document));
        unsigned char *state=indirect?(unsigned char *)f->identifier:f->public_text+state_at;
        unsigned char saved=state[0];state[0]='X';
        TNR_CHECK(!tnr_document_current(&f->reader,&f->document));state[0]=saved;
        TNR_CHECK(tnr_document_current(&f->reader,&f->document));
        f->public_text[pending_at]^=2u;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        f->public_text[pending_at]^=2u;
        ptr(f->public_text,controller_at,(uintptr_t)f->callback);ptr(f->callback,0,(uintptr_t)GetModuleHandleW(NULL)+0x8800000u);
        TNR_CHECK(!tnr_document_current(&f->reader,&f->document));ptr(f->public_text,controller_at,0);
        TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads);
        ptr(f->public_text,0,(uintptr_t)GetModuleHandleW(NULL)+0x656D6E8u);
        TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    }
    tnrf_uber_string(f,0x3A2Fu,0);f->public_text[0x377]=0x7Fu;
    TNR_CHECK(tnrf_capture(f)!=TNF_OK && !f->document.document.loaded);
    /* ScrollVBox is admitted at either frontier position, not by GUI name,
     * body text or RTTI. Parent/child bindings and private pruning stay live. */
    for(unsigned inner=0;inner<2u;++inner) {
        tnrf_setup(f);void *scroll=inner?(void *)f->hidden:(void *)f->common.root;
        ptr(scroll,0,(uintptr_t)GetModuleHandleW(NULL)+0x630CA38u);
        TNR_CHECK(tnrf_capture(f)==TNF_OK && !tnrf_private_reads);
        tnrf_hide(f);
        TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
            f->document.document.segment_count==1u && tnr_document_current(&f->reader,&f->document));
        ++tnrf_scroll_apply;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));--tnrf_scroll_apply;
        TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads);
    }
    /* Each own property observes applied fields only, including both float
     * components and null/non-null borrowed pointers. No pointee reads. The
     * inner buffer is420 bytes; common.root is deliberately only300 bytes. */
    static const unsigned scroll_properties[]={0x32Cu,0x32Du,0x3EBu,0x615u,0x35Bu};
    for(unsigned p=0;p<sizeof(scroll_properties)/sizeof(scroll_properties[0]);++p)
    for(unsigned empty=0;empty<2u;++empty) {
        tnrf_uber_string(f,scroll_properties[p],0);
        uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        ptr(f->public_text,0,base+0x630CA38u);
        u32(f->public_text,0x414,0x3F800000u);u32(f->public_text,0x418,0x40000000u);
        uintptr_t original=empty?0:(uintptr_t)f->religion_object;
        ptr(f->public_text,0x408,original);tnrf_model_payload=(uintptr_t)f->religion_object;
        TNR_CHECK(tnrf_capture(f)==TNF_OK && !tnrf_private_reads && !tnrf_model_payload_reads);
        tnrf_hide(f);u32(f->state_text,0xD8,8u);
        TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
            !wcscmp(f->document.document.raw,L"Public body") && tnr_document_current(&f->reader,&f->document));
        if(scroll_properties[p]==0x35Bu) {
            ptr(f->public_text,0x408,empty?(uintptr_t)f->religion_object:0);
            TNR_CHECK(!tnr_document_current(&f->reader,&f->document));ptr(f->public_text,0x408,original);
            ptr(f->public_text,0x408,7u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
            ptr(f->public_text,0x408,original);
        } else {
            f->public_text[0x414]^=1u;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));f->public_text[0x414]^=1u;
            f->public_text[0x418]^=1u;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));f->public_text[0x418]^=1u;
        }
        tnrf_scroll_unreadable=(uintptr_t)f->public_text+(scroll_properties[p]==0x35Bu?0x408u:0x414u);
        TNR_CHECK(!tnr_document_current(&f->reader,&f->document) && f->reader.failure_result==TNF_SEMANTIC_CHANGED);
        tnrf_scroll_unreadable=0;
        ++tnrf_scroll_apply;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));--tnrf_scroll_apply;
        TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads && !tnrf_model_payload_reads);
        f->reader.ops.read_once_boundary=tnrf_read_once;f->once_fail=TRUE;
        memset(&f->scratch,0xA5,sizeof(f->scratch));
        TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->scratch)==TTE_UNCONFIRMED &&
            f->once_calls==1u && f->once_samples==1u && tnrf_zero(&f->scratch,sizeof(f->scratch)));
        f->reader.ops.read_once_boundary=NULL;
        ptr(f->public_text,0,base+0x630FE00u);
        /* A saved frontier rejects the changed VT before its property proof.
         * Separately verify the unsupported-property result on a fresh node. */
        TNR_CHECK(!tnr_document_current(&f->reader,&f->document) && f->reader.reason==TNR_REASON_FRONTIER);
        TNR_CHECK(tnf_semantic_status(tnr_semantic_sample_typed(&f->reader,(uintptr_t)f->public_text,
            base+0x630FE00u,0,&typed_sample))==TNF_UNSUPPORTED);
        ptr(f->public_text,0,base+0x630CA38u);tnrf_name(f->public_text,"sdk_editbox",NULL);
        TNR_CHECK(!tnr_document_current(&f->reader,&f->document) && !tnrf_private_reads && !tnrf_model_payload_reads);
    }
    for(unsigned p=0;p<sizeof(scroll_properties)/sizeof(scroll_properties[0]);++p) {
        tnrf_uber_string(f,scroll_properties[p],0);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        ptr(f->public_text,0,base+0x630CA38u);
        ptr(f->property,0x1C8,(uintptr_t)f->callback);ptr(f->callback,0,base+TTE_VT_TEXTURE_CALLBACK);
        ptr(f->callback,8,(uintptr_t)f->request);ptr(f->callback,0x10,(uintptr_t)f->public_text);
        ptr(f->request,0,(uintptr_t)f->image_renderer);u32(f->request,8,1u);u32(f->request,0xC,1u);
        TtePropertyTarget scoped={0};
        TNR_CHECK(tte_property_target((uintptr_t)f->public_text,(uintptr_t)f->property,&scoped) &&
            scoped.scope==TTE_PROPERTY_TEXTURE);
        TNR_CHECK(tnrf_capture(f)!=TNF_OK && !f->document.document.loaded && !tnrf_private_reads);
    }
    tnrf_uber_string(f,0x32Bu,0);ptr(f->public_text,0,(uintptr_t)GetModuleHandleW(NULL)+0x630CA38u);
    TNR_CHECK(tnrf_capture(f)==TNF_UNSUPPORTED && !f->document.document.loaded && !tnrf_private_reads);
    /* Same applied image contract at root and inner Icon. The texture is
     * borrowed identity only: no payload, resource path or native getter.
     * Both null and non-null applied pointers are real consumer states. */
    for(unsigned inner=0;inner<2u;++inner)for(unsigned empty=0;empty<2u;++empty) {
        tnrf_setup(f);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        void *icon=inner?(void *)f->public_text:(void *)f->common.root;
        void *supply=inner?(void *)f->text_supply:(void *)f->common.supply;
        ptr(icon,0,base+0x657F3A8u);ptr(icon,0xD0,(uintptr_t)f->image_renderer);
        ptr(f->image_renderer,0,base+0x65824E0u);
        ptr(f->image_renderer,0x90,empty?0:(uintptr_t)f->religion_object);
        ptr(supply,0,(uintptr_t)f->property);u32(supply,8,1);u32(supply,0xC,1);
        u32(f->property,0x20,0x19Fu);f->bool_type=base+0x6292C58u;
        ptr(f->property,0x30,(uintptr_t)&f->bool_type);
        if(inner) {
            ptr(f->public_text,0xF8,(uintptr_t)f->anchor_children);
            u32(f->public_text,0x100,1);u32(f->public_text,0x104,1);
            f->anchor_children[0]=(uintptr_t)f->state_text;
            ptr(f->state_text,0,base+TEXT_VTABLE_RVA);ptr(f->state_text,0xE0,(uintptr_t)f->common.context);
            ptr(f->state_text,0xF0,(uintptr_t)f->public_text);u32(f->state_text,0x244,UINT32_MAX);
            tnrf_name(f->state_text,"TooltipText",NULL);tnrf_cstring(f->state_text,"Public body",NULL,0);
            tnrf_public_raw=(uintptr_t)f->state_text+0x3C8u;
        }
        tnrf_model_payload=(uintptr_t)f->religion_object;
        TNR_CHECK(tnrf_capture(f)==TNF_OK && !tnrf_private_reads && !tnrf_model_payload_reads);
        tnrf_hide(f);if(inner)u32(f->state_text,0xD8,8u);
        TNR_CHECK(tnr_read_hidden(&f->reader,&f->frontier,&f->document)==TTE_OK &&
            f->document.document.segment_count==1u && tnr_document_current(&f->reader,&f->document));
        uintptr_t original=empty?0:(uintptr_t)f->religion_object;
        ptr(f->image_renderer,0x90,empty?(uintptr_t)f->religion_object:0);
        TNR_CHECK(!tnr_document_current(&f->reader,&f->document));ptr(f->image_renderer,0x90,original);
        ++tnrf_image_apply;TNR_CHECK(!tnr_document_current(&f->reader,&f->document));--tnrf_image_apply;
        ptr(f->image_renderer,0,base+0x65824E8u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        ptr(f->image_renderer,0,base+0x65824E0u);
        ptr(icon,0xD0,0);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        ptr(icon,0xD0,(uintptr_t)f->image_renderer);
        TNR_CHECK(tnr_document_current(&f->reader,&f->document) && !tnrf_model_payload_reads && !tnrf_private_reads);
        ptr(f->image_renderer,0x90,7u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
        ptr(f->image_renderer,0x90,original);
        ptr(icon,0,base+0x6315CE8u);TNR_CHECK(!tnr_document_current(&f->reader,&f->document));
    }
    /* An unhandled model keeps its descriptor/getter metadata even when a
     * later callback reports missing PRE. It remains unsupported: logging
     * a recognized image pair is not a new tag3 admission. */
    tnrf_setup(f);f->self[0x30]=3u;f->self[0x3C]=1u;u32(f->self,0x38,86u);
    ptr(f->self,0,(uintptr_t)GetModuleHandleW(NULL)+0x75EE000u);
    ptr(f->self,0x28,(uintptr_t)GetModuleHandleW(NULL)+0xEB33C0u);
    ZeroMemory(&model_trace,sizeof(model_trace));model_trace.serial=199u;
    trace_saved=ttd_enter(&model_trace,TTD_POST,TTD_FRAME,2u);
    TNR_CHECK(tnf_semantic_status(tnr_semantic_sample_typed(&f->reader,(uintptr_t)f->public_text,
        (uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA,0,&typed_sample))==TNF_UNSUPPORTED);
    model_bucket=ttd_bucket();
    TNR_CHECK(model_bucket->first.clause==TTD_MODEL_ROUTE && model_bucket->first.category==86u &&
        model_bucket->first.detail==259u && model_bucket->first.result==0xEB33C0u &&
        model_bucket->first.vtable==(uintptr_t)GetModuleHandleW(NULL)+0x75EE000u &&
        model_bucket->first.reader_step==42u && !tnrf_private_reads && !tnrf_public_reads);
    ++ttd_context.frame;ttd_fail(TTD_FRAME_PRE_MISSING,0,9u,0,0,0);
    TNR_CHECK(model_bucket->last.clause==TTD_FRAME_PRE_MISSING && model_bucket->first.clause==TTD_MODEL_ROUTE);
    ttd_leave(trace_saved);
    /* Captures a numeric receiver only at a real unsupported-property
     * refusal. No new property admission or texture payload read. */
    for(unsigned race=0;race<2u;++race) {
        tnrf_setup(f);tnrf_renderer_race=!!race;
        uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        ptr(f->common.root,0,base+0x657F3A8u);ptr(f->common.root,0xD0,(uintptr_t)f->listener);
        ptr(f->listener,0,base+0x8800000u);
        /* Retain the root supply's original source/cache owner. */
        ptr(f->common.supply,0,(uintptr_t)f->property);u32(f->common.supply,8,1);u32(f->common.supply,0xC,1);
        u32(f->property,0x20,0x19Fu);
        ZeroMemory(&model_trace,sizeof(model_trace));model_trace.serial=98u+race;
        trace_saved=ttd_enter(&model_trace,TTD_POST,TTD_FRAME,1);
        TNR_CHECK(tnf_semantic_status(tnr_semantic_sample_typed(&f->reader,(uintptr_t)f->common.root,
            base+0x657F3A8u,0,&typed_sample))==TNF_UNSUPPORTED);
        model_bucket=ttd_bucket();
        TNR_CHECK(model_bucket->first.clause==TTD_PROPERTY_ROUTE &&
            model_bucket->last.clause==TTD_PROPERTY_ROUTE && model_bucket->last.property==0x19Fu &&
            model_bucket->last.detail==(race?7u:15u) && !tnrf_private_reads && !tnrf_public_reads &&
            model_bucket->last.vtable==(race?0:base+0x8800000u) &&
            model_bucket->last.result==(race?0u:0x3283D10u));
        ttd_leave(trace_saved);
    }
    tnrf_slots=FALSE;tnrf_private_raw=tnrf_public_raw=tnrf_change_frame=0;
    tnrf_fail_read=tnrf_failure_frame=tnrf_failure_processing=0;
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
}
#undef TNR_CHECK
