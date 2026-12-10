/* Start45/91C9. Narrow known-path/model-member proof, not another GUI walk.
 * The three scalar representations follow the exact descriptor/getter
 * contracts in diplomacy-record-getters-20261019 (TEMP), independently
 * bounded by PE metadata. No getter/converter, UI action, text, name, body,
 * editor, own Core/PDB layout, input or target write is used. */
#define main cds45_shape_main_unused
#include "country_diplomacy_source_probe_v45_20261019.c"
#undef main

#define CDS45C_ITEM_LIMIT (CDS45_CATEGORY_LIMIT*12u+12u)
#define CDS45C_VECTOR_LIMIT 4096u
enum {CDS45C_ORGANIZATION=1u,CDS45C_CATEGORY,CDS45C_RELATION};
typedef struct Cds45bRecord {
    uintptr_t widget,data,record,descriptor,getter,representation,model;
    LoadGameVector records;
    uint32_t fullref,type;
    unsigned char tag,supplied;
    unsigned hops;
    BOOL found,valid,redirect_known;
} Cds45bRecord;
typedef struct Cds45bItem {
    MpCountryPanelNode source;
    Cds45bRecord record;
    uintptr_t plain,definition,database,database_array,sentinel;
    uint32_t database_count;
    unsigned role,category,position,member_index,matches;
    BOOL member_valid,same_ordinal,database_valid;
} Cds45bItem;
typedef struct Cds45bSample {
    uint32_t type[4];
    LoadGameVector categories,organizations,relations[CDS45_CATEGORY_LIMIT];
    uintptr_t category[CDS45_CATEGORY_LIMIT];
    MpCountryPanelNode group,organizations_list;
    Cds45bItem item[CDS45C_ITEM_LIMIT];
    unsigned count,ready,organization_items,category_items,relation_items;
} Cds45bSample;
static unsigned cds45c_stage,cds45c_item;

/* Retain the same physical child and prove unique reciprocal membership.
 * This helper reads only recognized structural widgets, never child text. */
static BOOL cds45c_child(const MpCountryPanelNode *parent,unsigned slot,
                         unsigned vt,MpCountryPanelNode *out) {
    MpCountryPanelNode child={0},again={0};uintptr_t members[MPP_CHILD_LIMIT]={0},at=0;
    unsigned matches=0;
    if(!parent || !out || !mpp_node_visible(parent) || slot>=parent->count ||
       parent->count>MPP_CHILD_LIMIT || !read_exact(parent->array,members,(SIZE_T)parent->count*8u))return FALSE;
    at=members[slot];
    for(unsigned i=0;i<parent->count;++i)if(members[i]==at)++matches;
    if(matches!=1u || !mpp_node_read(at,parent->widget,parent->context,slot,&child) ||
       child.vtable!=cds45_base+vt || !mpp_node_visible(&child) ||
       !mpp_node_read(parent->widget,parent->parent,parent->context,parent->slot,&again) ||
       memcmp(parent,&again,sizeof(again)))return FALSE;
    *out=child;return TRUE;
}
static BOOL cds45c_path(const MpCountryPanelNode *root,const unsigned *slots,
                        const unsigned *vts,unsigned count,MpCountryPanelNode *out) {
    MpCountryPanelNode node=*root,next={0};
    for(unsigned i=0;i<count;++i) {
        if(!cds45c_child(&node,slots[i],vts[i],&next))return FALSE;
        node=next;
    }
    *out=node;return TRUE;
}
/* The first supplied record is terminal. A borrowed source redirect precedes
 * its physical parent, exactly as native31427D0. For this narrow sample a
 * redirect may name only a fresh ancestor in the recognized source path;
 * foreign/cyclic redirects are coherent refusals, never guessed fallbacks. */
static BOOL cds45c_record(const MpCountryPanelNode *chain,unsigned count,uint32_t type,
                          unsigned tag,unsigned descriptor,unsigned getter,Cds45bRecord *out) {
    Cds45bRecord r={0};unsigned current=count-1u,visited=0;BOOL seen[MPP_DEPTH_LIMIT]={0};
    r.fullref=UINT32_MAX;r.type=type;r.redirect_known=TRUE;
    if(!count || count>MPP_DEPTH_LIMIT)return FALSE;
    for(;;) {
        const MpCountryPanelNode *node=&chain[current];uintptr_t supply=0,redirect=0,selected=0;
        LoadGameVector records={0};unsigned matches=0;
        if(seen[current] || ++visited>count){r.redirect_known=FALSE;break;}
        seen[current]=TRUE;++r.hops;
        if(!read_exact(node->widget+0xE8u,&supply,8))return FALSE;
        if(supply) {
            if(!ld_pointer(supply) || supply>UINTPTR_MAX-0x100u ||
               !read_exact(supply+0xF8u,&redirect,8) ||
               !ld_vector(supply+0x90u,CDS45_RECORD_LIMIT,64u,&records))return FALSE;
            for(int32_t i=0;i<records.count;++i) {
                uintptr_t at=records.array+(uintptr_t)i*64u;uint32_t actual=0;unsigned char supplied=0;
                if(!read_exact(at+0x38u,&actual,4) || !read_exact(at+0x3Cu,&supplied,1))return FALSE;
                if(actual!=type)continue;
                if(++matches!=1u){r.redirect_known=FALSE;goto done;}
                if(supplied==1u)selected=at;
                else if(supplied!=0u){r.redirect_known=FALSE;goto done;}
            }
        }
        if(selected) {
            r.widget=node->widget;r.data=supply;r.record=selected;r.records=records;r.found=TRUE;
            if(!read_exact(selected+0x30u,&r.tag,1) || !read_exact(selected+0x3Cu,&r.supplied,1) ||
               !read_exact(selected,&r.descriptor,8) || !read_exact(selected+0x28u,&r.getter,8))return FALSE;
            if(r.tag!=tag || r.supplied!=1u || (r.descriptor&~(uintptr_t)1u)!=cds45_base+descriptor ||
               r.getter!=cds45_base+getter)break;
            r.representation=selected+8u;
            if((r.descriptor&1u) && !read_exact(selected+8u,&r.representation,8))return FALSE;
            if(!ld_pointer(r.representation) || r.representation>UINTPTR_MAX-8u)break;
            if(tag==2u) {
                if(!read_exact(r.representation,&r.fullref,4))return FALSE;
                r.valid=r.fullref!=UINT32_MAX;
            } else {
                if(!read_exact(r.representation,&r.model,8))return FALSE;
                r.valid=ld_pointer(r.model);
            }
            break;
        }
        if(!current)break;
        if(!redirect) {--current;continue;}
        BOOL known=FALSE;
        for(unsigned i=0;i<current;++i)if(chain[i].widget==redirect){current=i;known=TRUE;break;}
        if(!known){r.redirect_known=FALSE;break;}
    }
done:*out=r;return TRUE;
}
static BOOL cds45c_unique(const LoadGameVector *vector,uintptr_t model,
                          unsigned *matches,unsigned *index) {
    uintptr_t members[128]={0};*matches=0;*index=UINT32_MAX;
    for(unsigned offset=0;offset<(unsigned)vector->count;) {
        unsigned count=(unsigned)vector->count-offset;if(count>128u)count=128u;
        if(!read_exact(vector->array+(uintptr_t)offset*8u,members,(SIZE_T)count*8u))return FALSE;
        for(unsigned i=0;i<count;++i)if(members[i]==model){++*matches;*index=offset+i;}
        offset+=count;
    }
    return TRUE;
}
/* Mirror only the passive scalar conditions of9A2310. The typed global,
 * slot16, full DWORD at object+130 and sentinel are retained in final2.
 * No resolver/getter call and no database scan. */
static BOOL cds45c_io_resolve(Cds45bItem *item) {
    uint32_t actual=UINT32_MAX;uintptr_t object=0;Cds45bRecord *r=&item->record;
    if(!r->valid)return TRUE;
    if(!read_exact(cds45_base+0x8351290u,&item->database,8) ||
       !read_exact(cds45_base+0x8354818u,&item->sentinel,8))return FALSE;
    if(!ld_pointer(item->database) || item->database>UINTPTR_MAX-0x40u)return TRUE;
    if(!read_exact(item->database+0x30u,&item->database_array,8) ||
       !read_exact(item->database+0x3Cu,&item->database_count,4))return FALSE;
    unsigned slot=r->fullref&0xFFFFFFu;
    if(slot>=item->database_count || !ld_pointer(item->database_array) ||
       item->database_array>UINTPTR_MAX-((uintptr_t)slot*16u+16u))return TRUE;
    if(!read_exact(item->database_array+(uintptr_t)slot*16u+8u,&object,8))return FALSE;
    if(!ld_pointer(object) || object==item->sentinel || object>UINTPTR_MAX-0x134u)return TRUE;
    if(!read_exact(object+0x130u,&actual,4))return FALSE;
    if(actual==r->fullref){r->model=object;item->database_valid=TRUE;}
    return TRUE;
}
static BOOL cds45c_add(Cds45bSample *sample,unsigned role,unsigned category,unsigned position,
                       const MpCountryPanelNode *chain,unsigned chain_count,const LoadGameVector *members) {
    if(sample->count>=CDS45C_ITEM_LIMIT)return FALSE;
    Cds45bItem *item=&sample->item[sample->count++];cds45c_item=sample->count-1u;
    item->role=role;item->category=category;item->position=position;item->member_index=UINT32_MAX;
    item->source=chain[chain_count-1u];cds45c_stage=40u;
    if(!read_exact(item->source.widget+0x1D0u,&item->plain,8) ||
       !read_exact(item->source.widget+0x1D8u,&item->definition,8))return FALSE;
    unsigned type_index=role==CDS45C_ORGANIZATION?3u:role==CDS45C_CATEGORY?1u:2u;
    unsigned descriptor=role==CDS45C_ORGANIZATION?0x75EF2D8u:role==CDS45C_CATEGORY?0x75EF2C8u:0x75EF2B8u;
    unsigned getter=role==CDS45C_ORGANIZATION?0x3B6B0C0u:role==CDS45C_CATEGORY?0x13BD5F0u:0x13BD510u;
    cds45c_stage=41u;
    if(!cds45c_record(chain,chain_count,sample->type[type_index],
                      role==CDS45C_ORGANIZATION?2u:3u,descriptor,getter,&item->record))return FALSE;
    cds45c_stage=42u;
    if(role==CDS45C_ORGANIZATION && !cds45c_io_resolve(item))return FALSE;
    if(item->record.valid && item->record.model &&
       !cds45c_unique(members,item->record.model,&item->matches,&item->member_index))return FALSE;
    item->member_valid=item->record.valid && item->record.redirect_known && item->matches==1u &&
        (role!=CDS45C_ORGANIZATION || item->database_valid);
    item->same_ordinal=item->member_valid && item->member_index==position;
    if(item->member_valid && item->definition && !item->plain)++sample->ready;
    if(role==CDS45C_ORGANIZATION)++sample->organization_items;
    else if(role==CDS45C_CATEGORY)++sample->category_items;
    else ++sample->relation_items;
    return TRUE;
}
static BOOL cds45c_sample(const MapDocument *doc,const MpCountryPanelLayout *layout,Cds45bSample *sample) {
    static const unsigned globals[]={0x8416A04u,0x83B844Cu,0x841B4F8u,0x8350A50u};
    static const unsigned slots[]={0u,2u,0u,0u,0u,0u};
    static const unsigned vts[]={0x630FE00u,0x630FE00u,0x6319C88u,0x6315CE8u,0x630FE00u,0x630FE00u};
    cds45c_stage=10u;
    for(unsigned i=0;i<4u;++i) {
        if(!read_exact(cds45_base+globals[i],&sample->type[i],4) ||
           !sample->type[i] || sample->type[i]==UINT32_MAX)return FALSE;
        for(unsigned j=0;j<i;++j)if(sample->type[i]==sample->type[j])return FALSE;
    }
    cds45c_stage=11u;
    if(doc->vars.type!=sample->type[0] || !ach_vt(doc->vars.model,0x6319598u) ||
       doc->vars.model>UINTPTR_MAX-0x128u)return FALSE;
    cds45c_stage=12u;
    if(!ld_vector(doc->vars.model+0x90u,CDS45_CATEGORY_LIMIT,8u,&sample->categories))return FALSE;
    cds45c_stage=13u;
    if(!ld_vector(doc->vars.model+0x108u,CDS45C_VECTOR_LIMIT,8u,&sample->organizations))return FALSE;
    cds45c_stage=14u;
    if(!cds45c_path(&layout->page[MPP_DIPLOMACY],slots,vts,6u,&sample->group))return FALSE;
    cds45c_stage=15u;
    if(sample->group.count!=(unsigned)sample->categories.count+1u)return FALSE;
    cds45c_stage=16u;
    if(sample->categories.count && !read_exact(sample->categories.array,sample->category,
       (SIZE_T)sample->categories.count*8u))return FALSE;
    cds45c_stage=20u;
    if(sample->organizations.count) {
        static const unsigned oslots[]={0u,0u,0u,1u,0u,0u};
        static const unsigned ovts[]={0x630F7E0u,0x6315CE8u,0x630F7E0u,0x6315CE8u,0x630F7E0u,0x630F7E0u};
        if(!cds45c_path(&sample->group,oslots,ovts,6u,&sample->organizations_list) ||
           sample->organizations_list.count!=((unsigned)sample->organizations.count<12u?
             (unsigned)sample->organizations.count:12u))return FALSE;
        for(unsigned j=0;j<sample->organizations_list.count;++j) {
            MpCountryPanelNode node={0};
            if(!cds45c_child(&sample->organizations_list,j,0x656D6E8u,&node) ||
               !cds45c_add(sample,CDS45C_ORGANIZATION,0u,j,&node,1u,&sample->organizations))return FALSE;
        }
    }
    for(unsigned i=0;i<(unsigned)sample->categories.count;++i) {
        MpCountryPanelNode chain[4]={{0}},list={0};uintptr_t model=sample->category[i];cds45c_stage=30u;
        if(!ld_pointer(model) || model>UINTPTR_MAX-0x70u ||
           !ld_vector(model+0x50u,CDS45C_VECTOR_LIMIT,8u,&sample->relations[i]) ||
           !cds45c_child(&sample->group,i+1u,0x6315CE8u,&chain[0]) ||
           !cds45c_child(&chain[0],0u,0x630F7E0u,&chain[1]) ||
           !cds45c_child(&chain[1],0u,0x6315CE8u,&chain[2]) ||
           !cds45c_child(&chain[2],1u,0x6315CE8u,&chain[3]) ||
           !cds45c_add(sample,CDS45C_CATEGORY,i,i,chain,4u,&sample->categories))return FALSE;
        static const unsigned rslots[]={1u,0u,0u,1u};
        static const unsigned rvts[]={0x6315CE8u,0x630F7E0u,0x630F7E0u,0x630F7E0u};
        cds45c_stage=31u;
        if(!cds45c_path(&chain[1],rslots,rvts,4u,&list) ||
           list.count!=((unsigned)sample->relations[i].count<11u?(unsigned)sample->relations[i].count:11u))return FALSE;
        for(unsigned j=0;j<list.count;++j) {
            MpCountryPanelNode node={0};
            if(!cds45c_child(&list,j,0x656D6E8u,&node) ||
               !cds45c_add(sample,CDS45C_RELATION,i,j,&node,1u,&sample->relations[i]))return FALSE;
        }
    }
    return TRUE;
}
static BOOL cds45c_round(unsigned round) {
    cds45c_stage=1u;cds45c_item=UINT32_MAX;ZeroMemory(&rds_last,sizeof(rds_last));
    BOOL complete=FALSE,coherent=FALSE;unsigned source_count=0;
    Cds45bSample *pair=calloc(2u,sizeof(*pair));MpCountrySource *source=calloc(1u,sizeof(*source));
    MapDocument doc={0};MpCountryPanelLayout layout={0},after={0};MpCountryLocaleIdentity locale={0};
    if(!pair || !source)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    cds45c_stage=2u;
    if(!mp_snapshot(&doc))goto finish;
    cds45c_stage=3u;
    if(!mp_country_source_load(&doc,source) || !mpc_locale_read(&locale))goto finish;
    source_count=(unsigned)source->count;cds45c_stage=4u;
    if(!mpp_panel_layout(&doc,source,&layout) || layout.selected_tab!=MPP_DIPLOMACY ||
       layout.native_page!=3u || !layout.visible[MPP_DIPLOMACY])goto finish;
    if(!cds45c_sample(&doc,&layout,&pair[0]) || !cds45c_sample(&doc,&layout,&pair[1]) ||
       memcmp(&pair[0],&pair[1],sizeof(*pair)))goto finish;
    cds45c_stage=50u;
    if(!mp_document_current(&doc) || !mp_country_source_header_current(&doc,source) ||
       !mpc_locale_current(&locale) || !mpp_panel_layout(&doc,source,&after) ||
       memcmp(&layout,&after,sizeof(layout)))goto finish;
    complete=TRUE;
finish:coherent=rds_finish(scope,complete);
done:
    printf("CDS45C_ROUND index=%u stage=%u item=%u observations_complete=%u coherent=%u final2=%u source_count=%u items=%u members_ready=%u organizations=%u categories=%u relations=%u ranges=%u reason=%u pass=%u failure_index=%u foreground_proof=0 activation_proof=0\n",
        round,cds45c_stage,cds45c_item,complete,coherent,coherent,source_count,pair?pair[0].count:0u,
        pair?pair[0].ready:0u,pair?pair[0].organization_items:0u,pair?pair[0].category_items:0u,
        pair?pair[0].relation_items:0u,rds_last.ranges,rds_last.reason,rds_last.pass,rds_last.index);
    if(coherent)for(unsigned i=0;i<pair[0].count;++i) {
        const Cds45bItem *item=&pair[0].item[i];const Cds45bRecord *r=&item->record;
        printf("CDS45C_ITEM round=%u index=%u role=%u category=%u position=%u source_vt_rva=%X custom_present=%u plain_present=%u supplied_found=%u record_valid=%u tag=%u descriptor_rva=%X getter_rva=%X indirect=%u hops=%u redirect_known=%u matches=%u member_valid=%u same_ordinal=%u database_scalar_valid=%u io_vector_stride_hypothesis=%u fullref_equal_only=1 names=0 tooltip_body=0\n",
            round,i,item->role,item->category,item->position,cds45_rva(item->source.vtable),
            item->definition!=0,item->plain!=0,r->found,r->valid,r->tag,
            cds45_rva(r->descriptor&~(uintptr_t)1u),cds45_rva(r->getter),(unsigned)(r->descriptor&1u),
            r->hops,r->redirect_known,item->matches,item->member_valid,item->same_ordinal,item->database_valid,
            item->role==CDS45C_ORGANIZATION?8u:0u);
    }
    if(pair){SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);}
    if(source){SecureZeroMemory(source,sizeof(*source));free(source);}
    SecureZeroMemory(&doc,sizeof(doc));SecureZeroMemory(&layout,sizeof(layout));SecureZeroMemory(&after,sizeof(after));
    return coherent;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--diplomacy-member-v45c"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=CDS45_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=CDS45_CREATION || *end)return 1;
    cds45_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,CDS45_PID);
    if(!cds45_process)return 2;
    cds45_started=GetTickCount();cds45_base=(uintptr_t)CDS45_EXE_BASE;int result=2;
    FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(cds45_process,0)!=WAIT_TIMEOUT || !GetProcessTimes(cds45_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !cds45_modules() || !exact_game_hash())goto done;
    printf("CDS45C_BEGIN session_pinned=1 installed_core=91C9 max_ms=%u max_reads=%u max_bytes=%u max_rounds=8 stop_coherent=2 known_paths_only=1 io_vector_stride_hypothesis=8 io_vector_stride_static_proof=0 pdb=0 own_layout=0 model_identity_scalars_only=1 text=0 editors=0 tooltip_body=0 getters=0 native_calls=0 input=0 target_writes=0 foreground_proof=0 activation_proof=0 hidden_overflow_proof=0\n",
        CDS45_MAX_MS,CDS45_MAX_READS,CDS45_MAX_BYTES);
    unsigned rounds=0,coherent=0;
    for(;rounds<8u && coherent<2u && GetTickCount()-cds45_started<CDS45_MAX_MS;++rounds) {
        if(cds45c_round(rounds))++coherent;
        if(coherent<2u && rounds<7u)Sleep(25u);
    }
    if(WaitForSingleObject(cds45_process,0)!=WAIT_TIMEOUT || !cds45_modules() || !exact_game_hash() ||
       !GetProcessTimes(cds45_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("CDS45C_END rounds=%u coherent=%u budget_refused=%u own_core_read_refused=%u elapsed_ms=%lu reads=%llu bytes=%llu session_post=1 exact_exe_post=1 loaded_core_post=1 hidden_overflow_proof=0 native_calls=0 input=0 target_writes=0\n",
        rounds,coherent,cds45_budget_refused,cds45_own_read_refused,(unsigned long)(GetTickCount()-cds45_started),
        (unsigned long long)cds45_reads,(unsigned long long)cds45_bytes);
    result=coherent==2u && !cds45_budget_refused && !cds45_own_read_refused?0:3;
done:CloseHandle(cds45_process);return result;
}
