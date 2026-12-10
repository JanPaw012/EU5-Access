/* Own read-only metadata for the actual CPdxInputContextManager stack.
 * Sources: 35145B0/35144C0/350B000 and 3245D30/3258E70, targeted Ghidra
 * 20261020 plus exact PE instructions. No event, callback or property getter
 * is invoked. A separate reviewed helper supplies only HWND/TLS and value
 * types. There is no context+1D8 sampler in this diagnostic.
 * Stack metadata/property intent is NOT a native listener or winner proof. */
#define MRI20_STACK_LIMIT 128u
#define MRI20_CONTEXT_LIMIT 256u
#define MRI20_CLOSE_ID 0x97935129u
typedef struct Mri20Stack {
    uint32_t id,flags;uintptr_t instance;
    uint32_t context_index,context_found,stop_after_context;
} Mri20Stack;
typedef struct Mri20Context {
    uintptr_t address;uint32_t id,stack_members,close_members;
    LoadGameVector actions;uint64_t membership_hash;
} Mri20Context;
typedef struct Mri20Metadata {
    uintptr_t context,manager,context_buckets;Mrg20Thread thread;
    uint32_t context_mask;unsigned char context_probe;
    LoadGameVector stack,actions,contexts;
    Mri20Stack entry[MRI20_STACK_LIMIT];
    Mri20Context definition[MRI20_CONTEXT_LIMIT];
    Mrg20Action action[MRG20_PROFILE_LIMIT];
    unsigned stage,index,escape_slots,close_actions,close_escape_slots;
} Mri20Metadata;
typedef struct Mri20Widget {
    uintptr_t widget,context;TtePropertyLists properties;
    uintptr_t entry,expression,callback;
    uint32_t property_key,entries,list,index,counts[3];
    unsigned stage;unsigned char literal;
    BOOL literal_known;
} Mri20Widget;
static BOOL mri20_context_index(const Mri20Metadata *m,uint32_t id,uint32_t *out,BOOL *found) {
    uint32_t hash=2166136261u;*found=FALSE;*out=UINT32_MAX;
    for(unsigned byte=0;byte<4u;++byte)hash=(hash^((id>>(8u*byte))&255u))*16777619u;
    uintptr_t slot=m->context_buckets+(uintptr_t)(hash&m->context_mask)*12u;
    for(unsigned distance=1u;distance<=(unsigned)m->context_probe+1u;++distance,slot+=12u) {
        unsigned char occupancy=0;uint32_t actual=0;int32_t index=-1;
        if(!read_exact(slot,&occupancy,1))return FALSE;
        if(distance>occupancy)return TRUE;
        if(distance>m->context_probe || !read_exact(slot+4u,&actual,4))return FALSE;
        if(actual!=id)continue;
        if(!read_exact(slot+8u,&index,4) || index<0 || index>=m->contexts.count ||
           m->definition[index].id!=id)return FALSE;
        *out=(uint32_t)index;*found=TRUE;return TRUE;
    }
    return FALSE;
}
static BOOL mri20_sample(uintptr_t context,Mri20Metadata *m) {
    m->context=context;m->stage=1u;
    if(!ld_pointer(context) || !mrg20_thread_sample(context,&m->thread) ||
       !read_exact(target_base+0x83FF680u,&m->manager,8) || !ld_pointer(m->manager) ||
       m->manager>UINTPTR_MAX-0x100u ||
       !ld_vector(m->manager,MRI20_STACK_LIMIT,16u,&m->stack) ||
       !ld_vector(m->manager+0x20u,MRG20_PROFILE_LIMIT,0xB8u,&m->actions) ||
       !ld_vector(m->manager+0x38u,MRI20_CONTEXT_LIMIT,32u,&m->contexts) ||
       !read_exact(m->manager+0x80u,&m->context_buckets,8) || !ld_pointer(m->context_buckets) ||
       !read_exact(m->manager+0x8Cu,&m->context_mask,4) || m->context_mask>16383u ||
       ((m->context_mask+1u)&m->context_mask) ||
       !read_exact(m->manager+0x90u,&m->context_probe,1) ||
       m->context_buckets>UINTPTR_MAX-((uintptr_t)m->context_mask+1u+m->context_probe+1u)*12u)return FALSE;
    m->stage=2u;
    for(unsigned i=0;i<(unsigned)m->actions.count;++i) {
        Mrg20Action *a=&m->action[i];uintptr_t at=m->actions.array+(uintptr_t)i*0xB8u;m->index=i;
        if(!read_exact(at,&a->id,4))return FALSE;
        for(unsigned j=0;j<i;++j)if(m->action[j].id==a->id)return FALSE;
        if(a->id==MRI20_CLOSE_ID)++m->close_actions;
        for(unsigned j=0;j<3u;++j) {
            Mrg20Slot *s=&a->slot[j];uintptr_t field=at+0x34u+(uintptr_t)j*0x2Cu;
            if(!read_exact(field+0x28u,&s->present,1) || s->present>1u)return FALSE;
            if(!s->present)continue;
            if(!read_exact(field+0x24u,&s->tag,1) || s->tag< -1 || s->tag>2)return FALSE;
            if(s->tag!=0)continue;
            if(!read_exact(field,s->keyboard,sizeof(s->keyboard)))return FALSE;
            uint32_t key=0,mods=0;memcpy(&key,s->keyboard,4);memcpy(&mods,s->keyboard+4u,4);
            if(key==27u && !mods){++m->escape_slots;if(a->id==MRI20_CLOSE_ID)++m->close_escape_slots;}
        }
    }
    if(m->close_actions!=1u)return FALSE;
    m->stage=3u;
    for(unsigned i=0;i<(unsigned)m->contexts.count;++i) {
        Mri20Context *c=&m->definition[i];c->address=m->contexts.array+(uintptr_t)i*32u;m->index=i;
        if(!read_exact(c->address,&c->id,4))return FALSE;
        for(unsigned j=0;j<i;++j)if(m->definition[j].id==c->id)return FALSE;
    }
    m->stage=4u;
    for(unsigned i=0;i<(unsigned)m->stack.count;++i) {
        Mri20Stack *s=&m->entry[i];uintptr_t at=m->stack.array+(uintptr_t)i*16u;m->index=i;
        if(!read_exact(at,&s->id,4) || !read_exact(at+4u,&s->flags,4) ||
           !read_exact(at+8u,&s->instance,8) || (s->instance && !ld_pointer(s->instance)))return FALSE;
        BOOL found=FALSE;
        if(!mri20_context_index(m,s->id,&s->context_index,&found))return FALSE;
        s->context_found=found!=FALSE;
        if(found)++m->definition[s->context_index].stack_members;
        /* Native visitor tests this bit only after resolving the context.
         * This records the condition; it does not evaluate event matching. */
        s->stop_after_context=s->context_found && (s->flags&2u)!=0;
    }
    m->stage=5u;
    for(unsigned i=0;i<(unsigned)m->contexts.count;++i) {
        Mri20Context *c=&m->definition[i];m->index=i;
        if(!c->stack_members)continue;
        if(!ld_vector(c->address+8u,MRG20_PROFILE_LIMIT,4u,&c->actions))return FALSE;
        uint32_t ids[MRG20_PROFILE_LIMIT]={0};
        if(c->actions.count && !read_exact(c->actions.array,ids,(size_t)c->actions.count*4u))return FALSE;
        c->membership_hash=UINT64_C(14695981039346656037);
        for(unsigned j=0;j<(unsigned)c->actions.count;++j) {
            for(unsigned k=0;k<j;++k)if(ids[k]==ids[j])return FALSE;
            BOOL defined=FALSE;for(unsigned k=0;k<(unsigned)m->actions.count;++k)if(m->action[k].id==ids[j]){defined=TRUE;break;}
            if(!defined)return FALSE;
            if(ids[j]==MRI20_CLOSE_ID)++c->close_members;
            for(unsigned byte=0;byte<4u;++byte){c->membership_hash^=(ids[j]>>(byte*8u))&255u;c->membership_hash*=UINT64_C(1099511628211);}
        }
        SecureZeroMemory(ids,sizeof(ids));
    }
    m->stage=m->index=0u;return TRUE;
}
static BOOL mri20_widget_sample(const MrwLayout *layout,Mri20Widget *out) {
    out->stage=1u;
    if(!layout || !layout->loaded || !layout->shown)return FALSE;
    out->widget=layout->node[MRW_CLOSE_BUTTON].widget;out->context=layout->view.context;
    if(!read_exact(target_base+0x83C7454u,&out->property_key,4) || !out->property_key ||
       out->property_key>0x10000u || !tte_property_lists(out->widget,&out->properties))return FALSE;
    out->stage=2u;
    for(unsigned list=0;list<4u;++list)for(unsigned i=0;i<out->properties.list[list].count;++i) {
        uintptr_t at=out->properties.list[list].array+(uintptr_t)i*0x1D8u;uint32_t key=0;
        if(!read_exact(at+0x20u,&key,4))return FALSE;
        if(key!=out->property_key)continue;
        if(++out->entries!=1u)return FALSE;
        out->entry=at;out->list=list;out->index=i;
        if(!read_exact(at+0x188u,&out->expression,8) || !read_exact(at+0x1C8u,&out->callback,8) ||
           !read_exact(at+0xCu,&out->counts[0],4) || !read_exact(at+0x64u,&out->counts[1],4) ||
           !read_exact(at+0x104u,&out->counts[2],4))return FALSE;
        if(!out->expression && !out->callback && !out->counts[0] && !out->counts[1] && !out->counts[2])
            out->literal_known=tte_bool_any(at+0xD0u,&out->literal);
    }
    out->stage=0u;return TRUE;
}
static void mri20_widget_print(unsigned round,const Mri20Widget *m) {
    printf("MRI20_CLOSE_PROPERTY round=%u property_key=%u entries=%u literal_known=%u literal_value=%u expression_present=%u callback_present=%u input_registration_proof=0 native_winner_proof=0 native_calls=0\n",
        round,m->property_key,m->entries,m->literal_known,m->literal_known?m->literal:0u,m->expression!=0,m->callback!=0);
}
static void mri20_print(unsigned round,const Mri20Metadata *m) {
    printf("MRI20_CURRENT round=%u stack_count=%d context_count=%d profile_actions=%d escape_slots=%u close_actions=%u close_escape_slots=%u hwnd_thread=%u gui_index=%u getter_context_equal=1 thread_query_pre_post=1 native_winner_proof=0 callback_result_proof=0 names=0\n",
        round,m->stack.count,m->contexts.count,m->actions.count,m->escape_slots,m->close_actions,m->close_escape_slots,m->thread.thread,m->thread.gui_index);
    for(unsigned i=0;i<(unsigned)m->stack.count;++i) {
        const Mri20Stack *s=&m->entry[i];
        printf("MRI20_STACK round=%u index=%u visit_order=%u context_id=%u flags=%u instance_present=%u context_found=%u context_index=%u stop_after_context=%u native_winner_proof=0\n",
            round,i,(unsigned)m->stack.count-1u-i,s->id,s->flags,s->instance!=0,s->context_found,s->context_index,s->stop_after_context);
    }
    for(unsigned i=0;i<(unsigned)m->contexts.count;++i) {
        const Mri20Context *c=&m->definition[i];if(!c->stack_members)continue;
        printf("MRI20_STACK_CONTEXT round=%u index=%u context_id=%u stack_members=%u actions=%d close_members=%u raw_names=0\n",
            round,i,c->id,c->stack_members,c->actions.count,c->close_members);
    }
    for(unsigned i=0;i<(unsigned)m->actions.count;++i)for(unsigned j=0;j<3u;++j) {
        const Mrg20Slot *s=&m->action[i].slot[j];uint32_t key=0,mods=0;
        if(!s->present || s->tag!=0)continue;memcpy(&key,s->keyboard,4);memcpy(&mods,s->keyboard+4u,4);
        if(key==27u && !mods)printf("MRI20_ESCAPE_SLOT round=%u action_id=%u slot=%u close_window_id=%u key=27 modifiers=0\n",round,m->action[i].id,j,m->action[i].id==MRI20_CLOSE_ID);
    }
}
