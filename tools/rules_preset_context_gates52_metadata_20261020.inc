/* Supplemental pure-RPM gates from35159C0/3515A20/3515A90/3515B00.
 * The old stack sampler is retained unchanged for provenance. Neither its
 * membership nor these context gates certify a widget/listener or winner. */
#include "rules_preset_input_stack_metadata_20261020.inc"
typedef struct Mri52Gate {
    LONG guard;
    uint32_t initialized,id,found,index,close_members,escape_members;
    LoadGameVector actions;
    uint64_t membership_hash;
} Mri52Gate;
typedef struct Mri52Metadata {
    Mri20Metadata base;
    Mri52Gate before,after;
    unsigned stage,after_blocked;
} Mri52Metadata;
static BOOL mri52_gate(const Mri20Metadata *m,unsigned guard_rva,unsigned id_rva,Mri52Gate *g) {
    if(!read_exact(target_base+guard_rva,&g->guard,4))return FALSE;
    /* MSVC static guards:0 uninitialized,-1 initializer in progress.
     * A published negative epoch is observed, never initialized by us. */
    if(g->guard>=-1)return TRUE;
    g->initialized=1u;BOOL found=FALSE;
    if(!read_exact(target_base+id_rva,&g->id,4) ||
       !mri20_context_index(m,g->id,&g->index,&found))return FALSE;
    g->found=!!found;if(!found)return TRUE;
    uintptr_t definition=m->definition[g->index].address;
    if(!ld_vector(definition+8u,MRG20_PROFILE_LIMIT,4u,&g->actions))return FALSE;
    uint32_t ids[MRG20_PROFILE_LIMIT]={0};
    if(g->actions.count && !read_exact(g->actions.array,ids,(SIZE_T)g->actions.count*4u))return FALSE;
    g->membership_hash=UINT64_C(14695981039346656037);
    for(unsigned i=0;i<(unsigned)g->actions.count;++i) {
        for(unsigned j=0;j<i;++j)if(ids[j]==ids[i])return FALSE;
        const Mrg20Action *action=NULL;
        for(unsigned j=0;j<(unsigned)m->actions.count;++j)if(m->action[j].id==ids[i]){action=&m->action[j];break;}
        if(!action)return FALSE;
        if(ids[i]==MRI20_CLOSE_ID)++g->close_members;
        for(unsigned slot=0;slot<3u;++slot) {
            const Mrg20Slot *s=&action->slot[slot];uint32_t key=0,mods=0;
            if(!s->present || s->tag!=0)continue;
            memcpy(&key,s->keyboard,4);memcpy(&mods,s->keyboard+4u,4);
            if(key==27u && !mods)++g->escape_members;
        }
        for(unsigned byte=0;byte<4u;++byte){g->membership_hash^=(ids[i]>>(byte*8u))&255u;g->membership_hash*=UINT64_C(1099511628211);}
    }
    SecureZeroMemory(ids,sizeof(ids));return TRUE;
}
static BOOL mri52_sample(uintptr_t context,Mri52Metadata *m) {
    m->stage=1u;if(!mri20_sample(context,&m->base))return FALSE;
    m->stage=2u;if(!mri52_gate(&m->base,0x845CD2Cu,0x845CD30u,&m->before))return FALSE;
    m->stage=3u;if(!mri52_gate(&m->base,0x845CD38u,0x845CD28u,&m->after))return FALSE;
    for(unsigned i=0;i<(unsigned)m->base.stack.count;++i)if(m->base.entry[i].flags&1u)m->after_blocked=1u;
    m->stage=0u;return TRUE;
}
static void mri52_print(unsigned round,const Mri52Metadata *m) {
    mri20_print(round,&m->base);
    for(unsigned kind=0;kind<2u;++kind) {
        const Mri52Gate *g=kind?&m->after:&m->before;
        printf("MRI52_CONTEXT_GATE round=%u kind=%u guard=%ld initialized=%u context_id=%u found=%u index=%u actions=%d close_members=%u escape_key_slots=%u after_blocked=%u membership=%llu native_winner_proof=0 callback_result_proof=0\n",
            round,kind,(long)g->guard,g->initialized,g->id,g->found,g->index,g->actions.count,
            g->close_members,g->escape_members,kind?m->after_blocked:0u,(unsigned long long)g->membership_hash);
    }
    /* Raw keyboard metadata only; SDL key normalization/state/repeat and
     * receiver routing have not been called or certified by this count. */
    for(unsigned i=0;i<(unsigned)m->base.actions.count;++i) {
        const Mrg20Action *a=&m->base.action[i];
        for(unsigned j=0;j<3u;++j) {
            const Mrg20Slot *s=&a->slot[j];uint32_t fields[3]={0};
            if(!s->present || s->tag!=0)continue;
            memcpy(fields,s->keyboard,sizeof(fields));
            if(fields[0]!=27u || fields[1])continue;
            printf("MRI52_ESCAPE_SLOT round=%u action_id=%u slot=%u key=%u mods=%u state=%u repeat=%u close_id=%u native_match_proof=0\n",
                round,a->id,j,fields[0],fields[1],fields[2],(unsigned)s->keyboard[12],a->id==MRI20_CLOSE_ID);
        }
    }
}
