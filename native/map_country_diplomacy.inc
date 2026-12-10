#ifndef EU5ACCESS_MAP_COUNTRY_DIPLOMACY
#define EU5ACCESS_MAP_COUNTRY_DIPLOMACY
/* Pure RPM; include after the panel types/node/path helpers. Exact resource
 * paths and typed scalar extractors are recorded by the19Oct V45/C45c
 * contracts. No model getter, name, texture, body or GUI action is called.
 * The outer MPP/TTM reader still owns selected Country/lobby/layout/final2.
 * Construction/current prove unique typed membership by bounded pointer
 * arrays, and only the retained physical path; never a full GUI walk. */
static uint64_t mpd_hash(uint64_t stamp,const void *data,SIZE_T size) {
    const unsigned char *p=data;
    for(SIZE_T i=0;i<size;++i){stamp^=p[i];stamp*=UINT64_C(1099511628211);}return stamp;
}
static BOOL mpd_path(const MpCountryPanelDocument *d,unsigned node,MpdItemProof *out) {
    while(node!=UINT32_MAX) {
        if(node>=d->node_count || out->path_count==MPP_DEPTH_LIMIT)return FALSE;
        const MpCountryPanelCachedNode *cached=&d->node[node];MpCountryPanelNode now={0};
        if(!mpp_node_read(cached->identity.widget,cached->identity.parent,cached->identity.context,cached->identity.slot,&now) ||
           memcmp(&now,&cached->identity,sizeof(now)) || !mpp_node_visible(&now))return FALSE;
        for(unsigned i=0;i<out->path_count;++i)if(out->path[i].widget==now.widget)return FALSE;
        out->path[out->path_count++]=now;
        if(cached->parent_node!=UINT32_MAX) {
            if(cached->parent_node>=d->node_count)return FALSE;
            const MpCountryPanelNode *parent=&d->node[cached->parent_node].identity;
            uintptr_t children[MPP_CHILD_LIMIT]={0};unsigned matches=0;
            if(now.slot>=parent->count || parent->count>MPP_CHILD_LIMIT ||
               !read_exact(parent->array,children,(SIZE_T)parent->count*8u) || children[now.slot]!=now.widget)return FALSE;
            for(unsigned i=0;i<parent->count;++i)if(children[i]==now.widget)++matches;
            if(matches!=1u)return FALSE;
        } else if(now.widget!=d->layout.page[MPP_DIPLOMACY].widget)return FALSE;
        node=cached->parent_node;
    }
    return out->path_count!=0;
}
static BOOL mpd_record(const MpdItemProof *p,uint32_t type,unsigned tag,unsigned descriptor,
                       unsigned getter,uintptr_t terminal,MpdRecordProof *out) {
    MpdRecordProof r={0};BOOL visited[MPP_DEPTH_LIMIT]={0};unsigned current=0;
    r.type=type;r.fullref=UINT32_MAX;r.resolution_stamp=UINT64_C(14695981039346656037);
    for(;;) {
        if(current>=p->path_count || visited[current])return FALSE;
        visited[current]=TRUE;++r.hops;
        uintptr_t at=p->path[current].widget,supply=0,redirect=0,selected=0;LoadGameVector records={0};unsigned matches=0;
        if(!read_exact(at+0xE8u,&supply,8))return FALSE;
        if(supply && (!ld_pointer(supply) || supply>UINTPTR_MAX-0x100u ||
           !read_exact(supply+0xF8u,&redirect,8) || !ld_vector(supply+0x90u,32u,64u,&records)))return FALSE;
        uintptr_t identity[]={at,supply,redirect};r.resolution_stamp=mpd_hash(r.resolution_stamp,identity,sizeof(identity));
        r.resolution_stamp=mpd_hash(r.resolution_stamp,&records,sizeof(records));
        for(int32_t i=0;i<records.count;++i) {
            uintptr_t record=records.array+(uintptr_t)i*64u;uint32_t actual=0;unsigned char supplied=0;
            if(!read_exact(record+0x38u,&actual,4) || !read_exact(record+0x3Cu,&supplied,1))return FALSE;
            r.resolution_stamp=mpd_hash(r.resolution_stamp,&actual,4);
            r.resolution_stamp=mpd_hash(r.resolution_stamp,&supplied,1);
            if(actual!=type)continue;
            if(++matches!=1u || supplied>1u)return FALSE;
            if(supplied)selected=record;
        }
        if(selected) {
            r.widget=at;r.data=supply;r.records=records;r.record=selected;r.representation=selected+8u;
            if(at!=terminal || !read_exact(selected,&r.descriptor,8) ||
               (r.descriptor&~(uintptr_t)1u)!=(uintptr_t)GetModuleHandleW(NULL)+descriptor ||
               !read_exact(selected+0x28u,&r.getter,8) || r.getter!=(uintptr_t)GetModuleHandleW(NULL)+getter ||
               !read_exact(selected+0x30u,&r.tag,1) || r.tag!=tag ||
               !read_exact(selected+0x3Cu,&r.supplied,1) || r.supplied!=1u ||
               ((r.descriptor&1u) && !read_exact(selected+8u,&r.representation,8)) ||
               !ld_pointer(r.representation) || r.representation>UINTPTR_MAX-8u)return FALSE;
            if(tag==2u) {
                if(!read_exact(r.representation,&r.fullref,4) || r.fullref==UINT32_MAX)return FALSE;
            } else if(!read_exact(r.representation,&r.model,8) || !ld_pointer(r.model))return FALSE;
            *out=r;return TRUE;
        }
        if(at==terminal || current+1u==p->path_count)return FALSE;
        if(!redirect){++current;continue;}
        BOOL found=FALSE;
        for(unsigned i=current+1u;i<p->path_count;++i)if(p->path[i].widget==redirect){current=i;found=TRUE;break;}
        if(!found)return FALSE; /* No foreign redirect/parent fallback. */
    }
}
static BOOL mpd_member(const LoadGameVector *v,uintptr_t model,const unsigned *saved,unsigned *out) {
    uintptr_t chunk[128]={0};unsigned matches=0,index=0;
    for(unsigned offset=0;offset<(unsigned)v->count;) {
        unsigned count=(unsigned)v->count-offset;if(count>128u)count=128u;
        if(!read_exact(v->array+(uintptr_t)offset*8u,chunk,(SIZE_T)count*8u))return FALSE;
        for(unsigned i=0;i<count;++i)if(chunk[i]==model){++matches;index=offset+i;}
        offset+=count;
    }
    if(matches!=1u || (saved && index!=*saved))return FALSE;*out=index;return TRUE;
}
static BOOL mpd_io(MpdItemProof *p) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);uint32_t ref=UINT32_MAX;unsigned slot=p->record.fullref&0xFFFFFFu;
    if(!read_exact(base+0x8351290u,&p->database,8) || !ld_pointer(p->database) || p->database>UINTPTR_MAX-0x40u ||
       !read_exact(base+0x8354818u,&p->sentinel,8) ||
       !read_exact(p->database+0x30u,&p->database_array,8) || !ld_pointer(p->database_array) ||
       !read_exact(p->database+0x3Cu,&p->database_count,4) || slot>=p->database_count ||
       p->database_array>UINTPTR_MAX-((uintptr_t)slot*16u+16u) ||
       !read_exact(p->database_array+(uintptr_t)slot*16u+8u,&p->model,8) ||
       !ld_pointer(p->model) || p->model==p->sentinel || p->model>UINTPTR_MAX-0x134u ||
       !read_exact(p->model+0x130u,&ref,4) || ref!=p->record.fullref)return FALSE;
    p->record.model=p->model;return TRUE;
}
static BOOL mpd_schema(const MpCountryPanelDocument *d,unsigned node,unsigned role,unsigned category,
                       unsigned position,unsigned category_node) {
    unsigned char path[]={5u,0u,2u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u};
    if(category>=MPD_CATEGORY_LIMIT || node>=d->node_count)return FALSE;
    unsigned count=0;
    if(role==MPD_ORGANIZATION && position<12u) {path[10]=1u;path[13]=(unsigned char)position;count=14u;}
    else {
        path[7]=(unsigned char)(category+1u);
        if(role==MPD_ORGANIZATION || category_node>=d->node_count || !mpp_path_slots(d,category_node,path,8u))return FALSE;
        if(role==MPD_CATEGORY) {path[10]=1u;count=11u;}
        else if(role==MPD_RELATION && position<11u) {path[9]=1u;path[12]=1u;path[13]=(unsigned char)position;count=14u;}
        else return FALSE;
    }
    uintptr_t vt=(uintptr_t)GetModuleHandleW(NULL)+(role==MPD_CATEGORY?0x6315CE8u:0x656D6E8u);
    return d->node[node].identity.vtable==vt && mpp_path_slots(d,node,path,count);
}
static BOOL mpd_classes(const MpdItemProof *p) {
    static const unsigned prefix[]={0x630FE00u,0x630FE00u,0x630FE00u,0x6319C88u,0x6315CE8u,0x630FE00u,0x630FE00u};
    static const unsigned organization[]={0x630F7E0u,0x6315CE8u,0x630F7E0u,0x6315CE8u,0x630F7E0u,0x630F7E0u,0x656D6E8u};
    static const unsigned category[]={0x6315CE8u,0x630F7E0u,0x6315CE8u,0x6315CE8u};
    static const unsigned relation[]={0x6315CE8u,0x630F7E0u,0x6315CE8u,0x630F7E0u,0x630F7E0u,0x630F7E0u,0x656D6E8u};
    const unsigned *suffix=p->role==MPD_ORGANIZATION?organization:p->role==MPD_CATEGORY?category:relation;
    unsigned suffix_count=p->role==MPD_CATEGORY?4u:7u;
    if(p->path_count!=7u+suffix_count)return FALSE;
    for(unsigned i=0;i<p->path_count;++i) {
        unsigned vt=i<7u?prefix[i]:suffix[i-7u];
        if(p->path[p->path_count-1u-i].vtable!=(uintptr_t)GetModuleHandleW(NULL)+vt)return FALSE;
    }
    return TRUE;
}
static BOOL mpd_build(const MpCountryPanelDocument *d,unsigned node,uintptr_t lobby,unsigned role,
                      unsigned category,unsigned position,unsigned category_node,const MpdItemProof *saved,MpdItemProof *out) {
    MpdItemProof p={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    static const unsigned globals[]={0x8416A04u,0x83B844Cu,0x841B4F8u,0x8350A50u};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!d || !d->layout.loaded || d->layout.selected_tab!=MPP_DIPLOMACY ||
       !d->layout.visible[MPP_DIPLOMACY] || d->node_count>MPP_NODE_LIMIT ||
       !mpd_schema(d,node,role,category,position,category_node) || !ach_vt(lobby,0x6319598u) ||
       !mpd_path(d,node,&p))return FALSE;
    p.source_node=node;p.category_node=category_node;p.lobby=lobby;p.role=role;p.category_index=category;p.position=position;
    if(!mpd_classes(&p))return FALSE;
    for(unsigned i=0;i<4u;++i) {
        if(!read_exact(base+globals[i],&p.type[i],4) || !p.type[i] || p.type[i]==UINT32_MAX)return FALSE;
        for(unsigned j=0;j<i;++j)if(p.type[i]==p.type[j])return FALSE;
    }
    if(lobby>UINTPTR_MAX-0x128u || !ld_vector(lobby+0x90u,MPD_CATEGORY_LIMIT,8u,&p.categories) ||
       !read_exact(p.path[0].widget+0x1D0u,&p.plain,8) || p.plain ||
       !read_exact(p.path[0].widget+0x1D8u,&p.definition,8) || !ld_pointer(p.definition))return FALSE;
    if(role==MPD_ORGANIZATION) {
        if(!ld_vector(lobby+0x108u,MPD_MEMBER_LIMIT,8u,&p.organizations) ||
           !mpd_record(&p,p.type[3],2u,0x75EF2D8u,0x3B6B0C0u,p.path[0].widget,&p.record) || !mpd_io(&p) ||
           !mpd_member(&p.organizations,p.model,saved?&saved->member_index:NULL,&p.member_index) || p.member_index!=position)return FALSE;
    } else {
        uintptr_t owner=d->node[category_node].identity.widget;
        if(!mpd_record(&p,p.type[1],3u,0x75EF2C8u,0x13BD5F0u,owner,&p.category_record))return FALSE;
        p.category_model=p.category_record.model;
        if(!mpd_member(&p.categories,p.category_model,saved?&saved->category_member_index:NULL,&p.category_member_index) ||
           p.category_member_index!=category ||
           p.category_model>UINTPTR_MAX-0x70u || !ld_vector(p.category_model+0x50u,MPD_MEMBER_LIMIT,8u,&p.relations))return FALSE;
        if(role==MPD_CATEGORY) {p.record=p.category_record;p.model=p.category_model;p.member_index=p.category_member_index;}
        else if(!mpd_record(&p,p.type[2],3u,0x75EF2B8u,0x13BD510u,p.path[0].widget,&p.record) ||
                !mpd_member(&p.relations,p.record.model,saved?&saved->member_index:NULL,&p.member_index) || p.member_index!=position)return FALSE;
        else p.model=p.record.model;
    }
    p.loaded=TRUE;*out=p;return TRUE;
}
/* Does not perform outer layout discovery or own/finalize an RDS scope. */
static BOOL mpd_item_sample(const MpCountryPanelDocument *d,unsigned index,MpdItemProof *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!d || !d->loaded || index>=d->count || d->count>MPP_TEXT_LIMIT ||
       !d->item[index].diplomacy_owner || !d->item[index].readable)return FALSE;
    const MpdItemProof *p=&d->item[index].diplomacy;
    return p->loaded && p->source_node==d->item[index].node &&
        mpd_build(d,p->source_node,p->lobby,p->role,p->category_index,p->position,p->category_node,p,out);
}
static BOOL mpd_item_current(const MpCountryPanelDocument *d,unsigned index) {
    MpdItemProof now={0};return mpd_item_sample(d,index,&now) && !memcmp(&now,&d->item[index].diplomacy,sizeof(now));
}
static BOOL mpd_label(const MpdItemProof *p,WCHAR *out,unsigned capacity) {
    if(!out || capacity<2u)return FALSE;out[0]=0;int n=0;
    if(!p)return FALSE;
    if(p->role==MPD_ORGANIZATION)n=swprintf(out,capacity,L"Organizacja międzynarodowa %u",p->position+1u);
    else if(p->role==MPD_CATEGORY)n=swprintf(out,capacity,L"Kategoria relacji %u",p->category_index+1u);
    else if(p->role==MPD_RELATION)n=swprintf(out,capacity,L"Relacja %u w kategorii %u",p->position+1u,p->category_index+1u);
    if(n<=0 || (unsigned)n>=capacity){out[0]=0;return FALSE;}return TRUE;
}
static BOOL mpd_append_owner(MpCountryPanelDocument *d,uintptr_t lobby,unsigned node,unsigned role,
                             unsigned category,unsigned position,unsigned category_node) {
    if(node>=d->node_count || d->count==MPP_TEXT_LIMIT)return FALSE;
    MpCountryPanelItem *item=&d->item[d->count++];ZeroMemory(item,sizeof(*item));
    item->node=node;item->diplomacy_owner=TRUE;
    item->readable=mpd_build(d,node,lobby,role,category,position,category_node,NULL,&item->diplomacy);
    if(!item->readable) {item->diplomacy.role=role;item->diplomacy.category_index=category;item->diplomacy.position=position;}
    return mpd_label(&item->diplomacy,item->label,96u);
}
static BOOL mpd_append(MpCountryPanelDocument *d,uintptr_t lobby) {
    if(d->layout.selected_tab!=MPP_DIPLOMACY)return TRUE;
    unsigned char g[]={5u,0u,2u,0u,0u,0u,0u};unsigned group=mpp_path_node(d,g,7u);
    if(group>=d->node_count || !d->node[group].identity.count ||
       d->node[group].identity.count>MPD_CATEGORY_LIMIT+1u)return FALSE;
    /* Enumerate only resource-bound visible carriers; TEXT/image children
     * are never promoted by a tooltip-property or by their appearance. */
    unsigned char path[]={5u,0u,2u,0u,0u,0u,0u,0u,0u,0u,1u,0u,0u,0u};
    unsigned list=mpp_path_node(d,path,13u);
    if(list<d->node_count)for(unsigned j=0;j<d->node[list].identity.count && j<12u;++j) {
        path[13]=(unsigned char)j;unsigned node=mpp_path_node(d,path,14u);
        if(!mpd_append_owner(d,lobby,node,MPD_ORGANIZATION,0u,j,UINT32_MAX))return FALSE;
    }
    for(unsigned i=0;i+1u<d->node[group].identity.count;++i) {
        unsigned char c[]={5u,0u,2u,0u,0u,0u,0u,0u,0u,0u,1u,0u,1u,0u};c[7]=(unsigned char)(i+1u);
        unsigned owner=mpp_path_node(d,c,8u),source=mpp_path_node(d,c,11u);
        if(!mpd_append_owner(d,lobby,source,MPD_CATEGORY,i,i,owner))return FALSE;
        c[9]=1u;c[10]=0u;list=mpp_path_node(d,c,13u);
        if(list>=d->node_count || d->node[list].identity.count>11u)return FALSE;
        for(unsigned j=0;j<d->node[list].identity.count;++j) {
            c[13]=(unsigned char)j;source=mpp_path_node(d,c,14u);
            if(!mpd_append_owner(d,lobby,source,MPD_RELATION,i,j,owner))return FALSE;
        }
    }
    return TRUE;
}
#endif
