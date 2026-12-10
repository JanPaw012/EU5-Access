/* One bounded RPM measurement of the already proved visible country page.
 * Unknown context records expose only type/tag/supplied metadata, never their
 * payload union. --content-text-proof additionally exports the two public
 * TEXT columns of exact visible Item rows after independent double metadata
 * and raw-text proof. --content-models reads only the bounded current-country
 * Category/Item source metadata, independently of GUI expansion. No Item+10
 * body, public name, callback, predicate, tooltip body, EDIT or scan. */
#define MPP_PROBE_HELPERS_ONLY
#include "map_country_panel_probe.c"
#include "map_country_locale.inc"
static BOOL mpcp_hidden_metadata;
static BOOL mpcp_content_items;
static BOOL mpcp_content_proof;
static BOOL mpcp_content_text_proof;
static void mpcp_path(const MpCountryPanelDocument *d,unsigned node);
typedef struct MpcpExpansionDiagnostic {
    MccExpansionStamp state;
    unsigned stage,item_count;
    BOOL vars_read,vars_document,metadata_valid,flags_valid,root_current,layout_current,source_current;
} MpcpExpansionDiagnostic;
/* Isolate a state-policy refusal from unreadable/changed metadata. The first
 *39124 binary proved retained hidden children before the policy correction;
 * later builds report the current production predicate. No body, native
 * getter or unknown Vars value is read or exported. */
static void mpcp_expansion_sample(const MapDocument *doc,const MpCountrySource *source,
                                 const MpContentCategoryBinding *cached,MpcpExpansionDiagnostic *out,
                                 MpContentCategoryBinding *fresh,char *raw_name,char *repeat) {
    MpcpExpansionDiagnostic s={0};unsigned length=0u;uintptr_t at=0u;
    ZeroMemory(out,sizeof(*out));ZeroMemory(fresh,sizeof(*fresh));s.stage=1u;
    do {
        if(!mcc_binding_current(doc,source,cached,fresh) || !mcc_binding_matches(cached,fresh)) break;
        s.root_current=mp_document_current(doc);
        s.source_current=mp_country_source_header_current(doc,source);
        s.layout_current=!memcmp(&cached->panel,&fresh->panel,sizeof(fresh->panel));
        if(!s.root_current || !s.source_current || !s.layout_current || fresh->category_depth!=3u ||
           fresh->path[2].count!=2u || fresh->row.count!=6u) break;
        s.item_count=(unsigned)fresh->model.items.count;
        s.stage=2u;
        if(!pdx_read_utf8(fresh->label.widget+0x3C8u,raw_name,repeat,MCC_PUBLIC_NAME_LIMIT,&length) || !length) break;
        s.stage=3u;
        if(!mcc_vars_category_sample(fresh->model.game,raw_name,length,&s.state.vars)) break;
        s.vars_read=TRUE;s.stage=4u;
        s.vars_document=s.state.vars.generation==doc->vars.generation && s.state.vars.array==doc->vars.array &&
            s.state.vars.mask==doc->vars.mask && s.state.vars.count==doc->vars.count && s.state.vars.max_probe==doc->vars.max_probe;
        if(!s.vars_document) break;
        s.stage=5u;
        if(!read_exact(fresh->row.array+4u*8u,&at,8) ||
           !mpp_node_read(at,fresh->row.widget,fresh->row.context,4u,&s.state.expanded_arrow) ||
           !read_exact(fresh->row.array+5u*8u,&at,8) ||
           !mpp_node_read(at,fresh->row.widget,fresh->row.context,5u,&s.state.collapsed_arrow) ||
           !read_exact(fresh->path[2].array+8u,&at,8) ||
           !mpp_node_read(at,fresh->category_owner,fresh->row.context,1u,&s.state.list)) break;
        s.stage=6u;
        if(s.state.expanded_arrow.vtable!=target_base+0x657F3A8u || s.state.collapsed_arrow.vtable!=target_base+0x657F3A8u ||
           s.state.list.vtable!=target_base+0x630FE00u || s.state.expanded_arrow.count || s.state.collapsed_arrow.count ||
           s.state.expanded_arrow.alpha[0]!=0x3F800000u || s.state.expanded_arrow.alpha[1]!=0x3F800000u ||
           s.state.collapsed_arrow.alpha[0]!=0x3F800000u || s.state.collapsed_arrow.alpha[1]!=0x3F800000u ||
           s.state.list.alpha[0]!=0x3F800000u || s.state.list.alpha[1]!=0x3F800000u ||
           s.state.list.count>MPP_CHILD_LIMIT) break;
        s.stage=7u;
        BOOL children_current=TRUE;
        for(unsigned i=0;i<s.state.list.count;++i) {
            uintptr_t parent=0u,context=0u;
            if(!read_exact(s.state.list.array+(uintptr_t)i*8u,&s.state.child[i],8) || !ld_pointer(s.state.child[i]) ||
               s.state.child[i]>UINTPTR_MAX-0xF8u ||
               !read_exact(s.state.child[i]+0xF0u,&parent,8) || parent!=s.state.list.widget ||
               !read_exact(s.state.child[i]+0xE0u,&context,8) || context!=s.state.list.context) {children_current=FALSE;break;}
            for(unsigned j=0;j<i;++j) if(s.state.child[j]==s.state.child[i]) {children_current=FALSE;break;}
            if(!children_current) break;
        }
        if(!children_current) break;
        s.stage=9u;
        MpCountryPanelLayout after={0};
        s.root_current=mp_document_current(doc);
        s.source_current=mp_country_source_header_current(doc,source);
        s.layout_current=mpp_panel_layout(doc,source,&after) && !memcmp(&after,&fresh->panel,sizeof(after));
        if(!s.root_current || !s.source_current || !s.layout_current) break;
        s.metadata_valid=TRUE;
        s.flags_valid=mcc_expanded_flags(s.state.expanded_arrow.flags,s.state.collapsed_arrow.flags,s.state.list.flags,
            s.state.list.count,s.item_count,s.state.vars.selected,&s.state.expanded);
        s.stage=s.flags_valid?0u:8u;
    } while(0);
    *out=s;
}
static void mpcp_expansion_diagnostic(const MapDocument *doc,const MpCountrySource *source,
                                     const MpContentCategoryBinding *binding,unsigned item) {
    MpcpExpansionDiagnostic *sample=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*sample));
    MpContentCategoryBinding *fresh=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*fresh));
    SIZE_T text_bytes=(MCC_PUBLIC_NAME_LIMIT+1u)*3u;
    char *text=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,text_bytes);
    if(sample && fresh && text) {
        char *second_name=text+MCC_PUBLIC_NAME_LIMIT+1u,*repeat=second_name+MCC_PUBLIC_NAME_LIMIT+1u;
        mpcp_expansion_sample(doc,source,binding,&sample[0],&fresh[0],text,repeat);
        mpcp_expansion_sample(doc,source,binding,&sample[1],&fresh[1],second_name,repeat);
        BOOL stable=sample[0].metadata_valid && sample[1].metadata_valid &&
            !memcmp(&sample[0],&sample[1],sizeof(*sample)) && !memcmp(&fresh[0],&fresh[1],sizeof(*fresh)) &&
            !strcmp(text,second_name) && mp_document_current(doc) && mp_country_source_header_current(doc,source);
        for(unsigned i=0;i<2u;++i) {
            const MpcpExpansionDiagnostic *s=&sample[i];
            printf("CONTENT_EXPANSION item=%u sample=%u stage=%u metadata=%d stable=%d vars_read=%d vars_document=%d vars_found=%d vars_selected=%d expanded_flags=%x collapsed_flags=%x list_flags=%x list_count=%u model_items=%u flags_valid=%d expanded=%d root_current=%d layout_current=%d source_current=%d native_calls=0 name_exported=0\n",
                item,i,s->stage,s->metadata_valid,stable,s->vars_read,s->vars_document,s->state.vars.found,s->state.vars.selected,
                s->state.expanded_arrow.flags,s->state.collapsed_arrow.flags,s->state.list.flags,s->state.list.count,s->item_count,
                s->flags_valid,s->state.expanded,s->root_current,s->layout_current,s->source_current);
        }
    } else printf("CONTENT_EXPANSION item=%u stage=10 metadata=0 stable=0 native_calls=0 name_exported=0\n",item);
    if(text) {SecureZeroMemory(text,text_bytes);HeapFree(GetProcessHeap(),0,text);}
    if(fresh) {SecureZeroMemory(fresh,2u*sizeof(*fresh));HeapFree(GetProcessHeap(),0,fresh);}
    if(sample) {SecureZeroMemory(sample,2u*sizeof(*sample));HeapFree(GetProcessHeap(),0,sample);}
}
/* Historical header read envelope, retained only for one bounded comparison
 * with the new read-only transaction. These are production metadata readers,
 * never HWND actors. No caption or public text is exported. */
static BOOL mpcp_legacy_header_read(const MapDocument *doc,const MpCountrySource *source,
                                   const MpCountryPanelDocument *panel,unsigned index,WCHAR *out) {
    MpContentCategoryBinding before={0},after={0};BOOL expanded=FALSE,again=FALSE;
    return mpp_item_path_current(panel,index) &&
        mcc_button_binding_sample(doc,source,panel,index,&before) &&
        mcc_expansion_state(doc,source,&before,&expanded) &&
        mpp_panel_item_current(doc,source,panel,index,out,MPP_TEXT_CAPACITY) &&
        mcc_binding_current(doc,source,&before,&after) && mcc_binding_matches(&before,&after) &&
        mcc_expansion_state(doc,source,&after,&again) && expanded==again;
}
static void mpcp_read_diagnostic(const MapDocument *doc,const MpCountrySource *source,
                                 const MpCountryPanelDocument *panel,unsigned index,BOOL baseline) {
    SIZE_T bytes=2u*MPP_TEXT_CAPACITY*sizeof(WCHAR);
    WCHAR *text=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);
    if(!text) {printf("CONTENT_READ item=%u allocated=0 native_calls=0 text_exported=0\n",index);return;}
    WCHAR *old=text+MPP_TEXT_CAPACITY;BOOL expanded=FALSE,legacy=FALSE;
    DWORD begin=GetTickCount();
    BOOL readable=mcc_read_item_current(doc,source,panel,index,index,text,MPP_TEXT_CAPACITY,&expanded);
    DWORD elapsed=GetTickCount()-begin,legacy_elapsed=0;
    if(baseline) {
        begin=GetTickCount();legacy=mpcp_legacy_header_read(doc,source,panel,index,old);
        legacy_elapsed=GetTickCount()-begin;
    }
    printf("CONTENT_READ item=%u allocated=1 readable=%d expanded=%d elapsed_ms=%lu baseline=%d legacy_readable=%d legacy_elapsed_ms=%lu equal_text=%d remote_rpm=1 native_calls=0 text_exported=0\n",
        index,readable,expanded,(unsigned long)elapsed,baseline,legacy,(unsigned long)legacy_elapsed,
        baseline && readable && legacy && !wcscmp(text,old));
    SecureZeroMemory(text,bytes);HeapFree(GetProcessHeap(),0,text);
}
static BOOL mpcp_visit_failed(const MpCountryPanelDocument *d,unsigned node,unsigned slot,unsigned reason) {
    printf("CATEGORY_VISIT_FAILURE reason=%u node=%u slot=%u total_nodes=%u",reason,node,slot,d->node_count);
    if(node<d->node_count) mpcp_path(d,node);
    putchar('\n');return FALSE;
}
static BOOL mpcp_path_current(const MpCountryPanelDocument *d,unsigned node) {
    if(!mpcp_hidden_metadata) return mpp_node_path_current(d,node);
    unsigned steps=0;
    while(node!=UINT32_MAX && steps++<MPP_DEPTH_LIMIT) {
        if(node>=d->node_count) return FALSE;
        const MpCountryPanelCachedNode *cached=&d->node[node];MpCountryPanelNode now={0};uintptr_t child=0;
        if(!mpp_node_read(cached->identity.widget,cached->identity.parent,cached->identity.context,cached->identity.slot,&now) ||
           memcmp(&now,&cached->identity,sizeof(now))) return FALSE;
        if(cached->parent_node!=UINT32_MAX) {
            if(cached->parent_node>=d->node_count) return FALSE;
            const MpCountryPanelNode *parent=&d->node[cached->parent_node].identity;
            if(now.slot>=parent->count || !read_exact(parent->array+(uintptr_t)now.slot*8u,&child,8) || child!=now.widget) return FALSE;
        } else if(now.widget!=d->layout.page[MPP_CONTENT].widget) return FALSE;
        node=cached->parent_node;
    }
    return node==UINT32_MAX;
}
static BOOL mpcp_visit_metadata(MpCountryPanelDocument *d,const MpCountryPanelNode *identity,unsigned parent,unsigned depth) {
    if(depth>=MPP_DEPTH_LIMIT || d->node_count>=MPP_NODE_LIMIT) return mpcp_visit_failed(d,parent,identity->slot,1u);
    for(unsigned i=0;i<d->node_count;++i) if(d->node[i].identity.widget==identity->widget) return mpcp_visit_failed(d,parent,identity->slot,2u);
    unsigned node=d->node_count++;d->node[node].identity=*identity;d->node[node].parent_node=parent;d->node[node].depth=depth;
    /* Expanded category entries may contain thousands of hidden variants.
     * This measurement needs only the bounded category-list header, never
     * hidden item bodies. The production visible-text probe handles entries. */
    if(depth==8u && identity->slot==1u && parent<d->node_count) {
        static const unsigned prefix[]={2u,0u,0u,2u,0u,0u,0u};
        unsigned path[MPP_DEPTH_LIMIT],n=0,at=parent;
        while(at!=UINT32_MAX && at<d->node_count && n<MPP_DEPTH_LIMIT) {path[n++]=d->node[at].identity.slot;at=d->node[at].parent_node;}
        BOOL category_list=at==UINT32_MAX && n==8u;
        for(unsigned i=0;category_list && i<7u;++i) if(path[n-1u-i]!=prefix[i]) category_list=FALSE;
        if(category_list) return mpcp_path_current(d,node);
    }
    if(mpp_container(identity->vtable) || identity->vtable==target_base+BUTTON_VTABLE_RVA) {
        for(unsigned i=0;i<identity->count;++i) {
            uintptr_t at=0;MpCountryPanelNode child={0};
            if(!read_exact(identity->array+(uintptr_t)i*8u,&at,8)) return mpcp_visit_failed(d,node,i,3u);
            if(!mpp_node_read(at,identity->widget,identity->context,i,&child)) return mpcp_visit_failed(d,node,i,4u);
            if(!mpcp_visit_metadata(d,&child,node,depth+1u)) return FALSE;
        }
    }
    return mpcp_path_current(d,node) || mpcp_visit_failed(d,node,identity->slot,5u);
}
static void mpcp_path(const MpCountryPanelDocument *d,unsigned node) {
    unsigned path[MPP_DEPTH_LIMIT],n=0,root=node;
    while(node!=UINT32_MAX && node<d->node_count && n<MPP_DEPTH_LIMIT) {
        root=node;path[n++]=d->node[node].identity.slot;node=d->node[node].parent_node;
    }
    if(node!=UINT32_MAX) return;
    printf(" root=%s path=",d->node[root].identity.widget==d->layout.header.widget?"header":"page");
    for(unsigned i=n;i;--i) printf("%s%u",i==n?"":"/",path[i-1u]);
}
/* Independent metadata-only proof for the same Name/Type row. Production
 * mcc_child_binding_sample additionally requires readable/cached caption;
 * this diagnostic must isolate that parser gate without changing it. */
static unsigned mpcp_text_child_sample(const MapDocument *doc,const MpCountrySource *source,
                                      const MpCountryPanelDocument *panel,unsigned index,
                                      const MpContentCategoryBinding *category,MpContentCategoryChildBinding *out) {
    MpContentCategoryChildBinding b={0};MpContentCategoryBinding current={0};BOOL expanded=FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mcc_binding_current(doc,source,category,&current) || memcmp(&panel->layout,&current.panel,sizeof(current.panel))) return 1u;
    if(!mcc_expansion_state(doc,source,&current,&expanded) || !expanded) return 2u;
    if(index>=panel->count || !mpp_item_path_current(panel,index)) return 3u;
    const MpCountryPanelItem *item=&panel->item[index];
    if(item->page_notice || item->offset || !item->label_node_plus1 || item->node>=panel->node_count ||
       item->label_node_plus1>panel->node_count) return 4u;
    unsigned name_index=item->label_node_plus1-1u;
    const MpCountryPanelCachedNode *name=&panel->node[name_index],*type=&panel->node[item->node];
    unsigned char name_path[13]={2u,0u,0u,2u,0u,0u,0u},type_path[13];
    unsigned reverse[MPP_DEPTH_LIMIT],n=0u,at=name_index;
    while(at!=UINT32_MAX && at<panel->node_count && n<MPP_DEPTH_LIMIT) {
        reverse[n++]=panel->node[at].identity.slot;at=panel->node[at].parent_node;
    }
    if(at!=UINT32_MAX || n!=13u || reverse[5]>255u || reverse[3]>255u) return 5u;
    name_path[7]=(unsigned char)reverse[5];name_path[8]=1u;
    name_path[9]=(unsigned char)reverse[3];name_path[10]=1u;name_path[11]=1u;
    memcpy(type_path,name_path,sizeof(type_path));type_path[12]=1u;
    if(!mpp_path_slots(panel,name_index,name_path,13u) || !mpp_path_slots(panel,item->node,type_path,13u) ||
       name->parent_node!=type->parent_node || name->parent_node>=panel->node_count ||
       name->identity.count || type->identity.count) return 6u;
    uintptr_t widget=name->identity.widget,child=0u;
    const unsigned vt[4]={TEXT_VTABLE_RVA,0x630FE00u,TESTER_ROW_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA};
    const unsigned counts[4]={0u,2u,6u,2u},slots[3]={0u,1u,1u};
    for(unsigned i=0;i<4u;++i) {
        StBindingNode *node=&b.node[i];MpCountryPanelNode *path=&b.path[i];
        if(!st_binding_node(widget,child,current.game_type,node) || node->context!=doc->layout.proof.context || node->supplied ||
           (node->redirect && node->redirect!=node->parent) ||
           !mpp_node_read(widget,node->parent,node->context,0u,path) || path->vtable!=target_base+vt[i] ||
           path->count!=counts[i] || path->flags!=0x4020u || !mpp_node_visible(path) ||
           !mcc_item_record(&node->records,node->types,current.model.item_type,&b.record[i]) ||
           (i<3u && b.record[i].supplied) || (i==3u && !b.record[i].supplied)) return 10u+i;
        if(i) {if(node->child_index!=(int32_t)slots[i-1u]) return 14u+i;b.path[i-1u].slot=slots[i-1u];}
        for(unsigned j=0;j<i;++j) if(b.path[j].widget==widget) return 18u;
        child=widget;widget=node->parent;
    }
    uintptr_t list=0u,linked=0u;unsigned matches=0u;
    if(!read_exact(current.path[2].array+8u,&list,8) || widget!=list ||
       !mpp_node_read(list,current.category_owner,current.row.context,1u,&b.list) || b.list.flags!=0x4020u ||
       b.list.vtable!=target_base+0x630FE00u || !mpp_node_visible(&b.list) ||
       b.list.count!=(unsigned)current.model.items.count) return 20u;
    for(unsigned i=0;i<b.list.count;++i) {
        if(!read_exact(b.list.array+(uintptr_t)i*8u,&linked,8)) return 21u;
        if(linked==b.path[3].widget) {b.entry_slot=i;++matches;}
    }
    if(matches!=1u) return 22u;
    b.path[3].slot=b.entry_slot;
    if(!mcc_item_model_sample(current.model.category,b.record[3].value,current.model.item_type,&b.model) ||
       memcmp(&b.model.items,&current.model.items,sizeof(b.model.items))) return 23u;
    if(!mpp_node_read(type->identity.widget,b.path[1].widget,b.path[1].context,1u,&b.type) ||
       memcmp(&b.type,&type->identity,sizeof(b.type)) || b.type.vtable!=target_base+TEXT_VTABLE_RVA ||
       b.type.flags!=0x4020u || !mpp_node_visible(&b.type) ||
       !read_exact(b.path[1].array+8u,&linked,8) || linked!=b.type.widget) return 24u;
    if(!mpp_item_path_current(panel,index) || !mp_document_current(doc) || !mp_country_source_header_current(doc,source)) return 25u;
    b.name=b.path[0];b.category_owner=current.category_owner;b.item_index=index;*out=b;return 0u;
}
/* Syntax diagnostics only. The production parser's BOOL is authoritative;
 * this walker identifies the first rejected marker in the same grammar.
 * Reasons: 1 UTF16, 2 reset, 3 tooltip header, 4 style/depth, 5 unknown style,
 * 6 icon, 7 control, 8 unclosed wrapper, 9 empty, 10 capacity. */
static unsigned mpcp_text_parse_reason(const WCHAR *text,unsigned *failure_offset,unsigned *style_count) {
    WCHAR markers[MPP_PUBLIC_STYLE_DEPTH];unsigned kinds[MPP_PUBLIC_STYLE_DEPTH];
    unsigned length=(unsigned)wcslen(text),source=0u,dest=0u,depth=0u;
    *failure_offset=0u;*style_count=0u;
    for(unsigned i=0;i<length;++i) {
        unsigned ch=(unsigned)text[i];
        if(ch>=0xD800u && ch<=0xDBFFu) {
            if(i+1u==length || text[i+1u]<0xDC00u || text[i+1u]>0xDFFFu) {*failure_offset=i;return 1u;}
            ++i;
        } else if(ch>=0xDC00u && ch<=0xDFFFu) {*failure_offset=i;return 1u;}
    }
    while(source<length) {
        WCHAR marker=text[source];unsigned available=length-source-1u;
        *failure_offset=source;
        if(marker==L'#' || marker==0x15) {
            const WCHAR *p=text+source+1u;unsigned token=0u,kind=MPP_PUBLIC_STYLE_OTHER;
            if(available && p[0]==L'!') {
                if(!depth || markers[depth-1u]!=marker) return 2u;
                --depth;source+=2u;continue;
            }
            if(available>=8u && !wmemcmp(p,L"TOOLTIP:",8)) {
                kind=MPP_PUBLIC_TOOLTIP;
                if(!mpp_public_tooltip(p,available,&token,&kind)) return 3u;
            } else {
                token=mpp_public_style(p,available);
                if(!token && marker==0x15 && available>=2u && p[0]==L'L' && p[1]==L' ') token=2u;
                if(token && p[0]==L'L' && (token==2u || token==3u)) kind=MPP_PUBLIC_STYLE_LINK;
            }
            if(token) {
                if(depth==MPP_PUBLIC_STYLE_DEPTH) return 4u;
                ++*style_count;kinds[depth]=kind;markers[depth++]=marker;source+=token+1u;continue;
            }
            if(marker==0x15) return 5u;
            unsigned word=0u;
            while(word<available && ((p[word]>=L'a' && p[word]<=L'z') ||
                  (p[word]>=L'A' && p[word]<=L'Z') || p[word]==L'_')) ++word;
            if(word && word<available && (p[word]==L' ' || p[word]==L';' || p[word]==L':')) return 5u;
            if(word==available && (mpp_public_token_equal(p,word,L"italic") ||
               mpp_public_token_equal(p,word,L"nickname") || mpp_public_token_equal(p,word,L"character_name") ||
               mpp_public_token_equal(p,word,L"W") || mpp_public_token_equal(p,word,L"T"))) return 5u;
        } else if(marker==0x16) {
            if(depth>=2u && markers[depth-1u]==0x15 && markers[depth-2u]==0x15 &&
               kinds[depth-1u]==MPP_PUBLIC_STYLE_LINK && kinds[depth-2u]==MPP_PUBLIC_TOOLTIP_NOBLES) {
                unsigned decoration=mpp_public_labelled_nobles_icon(text+source+1u,available);
                if(decoration) {source+=decoration+1u;continue;}
            }
            if(available<6u || wmemcmp(text+source+1u,L"power!",6u)) return 6u;
            unsigned label_length=(unsigned)(sizeof(L"Wpływy stanowe")/sizeof(WCHAR)-1u);
            if(label_length>=MPP_TEXT_CAPACITY-dest) return 10u;
            dest+=label_length;source+=7u;continue;
        } else if((marker<0x20 && marker!=L'\t' && marker!=L'\n' && marker!=L'\r') ||
                  (marker>=0x7F && marker<=0x9F)) return 7u;
        if(dest+1u>=MPP_TEXT_CAPACITY) return 10u;
        ++dest;++source;
    }
    *failure_offset=source;
    return depth?8u:dest?0u:9u;
}
static BOOL mpcp_text_child(const MapDocument *doc,const MpCountrySource *source,
                            const MpCountryPanelDocument *panel,unsigned index,
                            const MpContentCategoryBinding *category) {
    MpContentCategoryChildBinding first={0},second={0};MpCountryPanelLayout layout={0};
    unsigned stage=mpcp_text_child_sample(doc,source,panel,index,category,&first);
    if(stage) {printf("CONTENT_TEXT_CHILD item=%u metadata=0 stage=%u public_exported=0\n",index,stage);return FALSE;}
    WCHAR raw[2][MPP_TEXT_CAPACITY]={{0}},repeat[2][MPP_TEXT_CAPACITY]={{0}},plain[2][MPP_TEXT_CAPACITY]={{0}};
    const uintptr_t widget[2]={first.name.widget,first.type.widget};
    BOOL read[2]={FALSE,FALSE},parsed[2]={FALSE,FALSE};unsigned reason[2]={0},offset[2]={0},styles[2]={0};
    for(unsigned i=0;i<2u;++i) {
        BOOL empty=FALSE;
        read[i]=mpp_text_read(widget[i],raw[i],&empty);
        if(read[i]) {
            wcscpy(plain[i],raw[i]);parsed[i]=mpp_plain_public_text(plain[i],MPP_TEXT_CAPACITY);
            reason[i]=mpcp_text_parse_reason(raw[i],&offset[i],&styles[i]);
        }
    }
    BOOL stable=TRUE;
    for(unsigned i=0;i<2u;++i) {
        BOOL empty=FALSE;
        stable=stable && read[i] && mpp_text_read(widget[i],repeat[i],&empty) && !wcscmp(raw[i],repeat[i]);
    }
    unsigned repeat_stage=mpcp_text_child_sample(doc,source,panel,index,category,&second);
    stable=stable && !repeat_stage && !memcmp(&first,&second,sizeof(first));
    stable=stable && mpp_item_path_current(panel,index) && mpp_panel_layout(doc,source,&layout) &&
        !memcmp(&layout,&panel->layout,sizeof(layout)) && mp_document_current(doc) && mp_country_source_header_current(doc,source);
    printf("CONTENT_TEXT_CHILD item=%u metadata=1 repeat_stage=%u stable=%d entry=%u model_index=%u item_type=%u model_items=%d production_readable=%d public_exported=%d\n",
        index,repeat_stage,stable,first.entry_slot,first.model.index,first.model.type,first.model.items.count,panel->item[index].readable,stable);
    if(stable) for(unsigned i=0;i<2u;++i) {
        printf("CONTENT_TEXT_COLUMN item=%u column=%s read=%d raw_count=%u parsed=%d reason=%u offset=%u styles=%u raw=",
            index,i?"type":"name",read[i],(unsigned)wcslen(raw[i]),parsed[i],reason[i],offset[i],styles[i]);
        mppp_public(raw[i]);fputs(" plain=",stdout);if(parsed[i]) mppp_public(plain[i]);putchar('\n');
    }
    SecureZeroMemory(raw,sizeof(raw));SecureZeroMemory(repeat,sizeof(repeat));SecureZeroMemory(plain,sizeof(plain));return stable;
}
static BOOL mpcp_records(const MpCountryPanelDocument *d,unsigned index) {
    const MpCountryPanelNode *node=&d->node[index].identity;
    uintptr_t data=0,again=0;LoadGameVector records={0},repeat={0};
    if(!mpcp_path_current(d,index) || !read_exact(node->widget+0xE8u,&data,8)) return FALSE;
    if(!data) return TRUE;
    if(!ld_pointer(data) || data>UINTPTR_MAX-0xA0u || !ld_vector(data+0x90u,32u,64u,&records)) return FALSE;
    uintptr_t data_vt=0,redirect=0;unsigned char initialized=0;
    if(!read_exact(data,&data_vt,8) || !read_exact(data+0xF8u,&redirect,8) || !read_exact(data+0x101u,&initialized,1)) return FALSE;
    printf("CONTEXT node=%u widget=%llx vt_rva=%llx data=%llx count=%d flags=%x alpha=%x,%x children=%u data_vt_rva=%llx initialized=%u redirect=%llx",index,
        (unsigned long long)node->widget,(unsigned long long)mppp_rva(node->vtable),
        (unsigned long long)data,records.count,node->flags,node->alpha[0],node->alpha[1],node->count,
        (unsigned long long)mppp_rva(data_vt),initialized,(unsigned long long)redirect);mpcp_path(d,index);putchar('\n');
    for(int32_t i=0;i<records.count;++i) {
        uintptr_t at=records.array+(uintptr_t)i*64u;uint32_t type=0;unsigned char tag=0,supplied=0;
        if(!read_exact(at+0x38u,&type,4) || !read_exact(at+0x30u,&tag,1) || !read_exact(at+0x3Cu,&supplied,1)) return FALSE;
        printf("CONTEXT_RECORD node=%u record_index=%d address=%llx type=%u tag=%u supplied=%u payload_read=0\n",
            index,i,(unsigned long long)at,type,tag,supplied);
        uint32_t public_type[3]={0};static const unsigned globals[]={0x83B4DF8u,0x83B8858u,0x83B4F9Cu};
        for(unsigned k=0;k<3u;++k) if(!read_exact(target_base+globals[k],&public_type[k],4)) return FALSE;
        if(tag==3u && supplied==1u && (type==public_type[0] || type==public_type[1] || type==public_type[2])) {
            uintptr_t fields[6]={0},second[6]={0};
            if(!read_exact(at,&fields[0],8) || !read_exact(at+8u,&fields[1],8) || !read_exact(at+0x28u,&fields[5],8) ||
               !read_exact(at,&second[0],8) || !read_exact(at+8u,&second[1],8) || !read_exact(at+0x28u,&second[5],8) ||
               memcmp(fields,second,sizeof(fields))) return FALSE;
            printf("PUBLIC_CATEGORY_RECORD node=%u index=%d type=%u tag=%u supplied=%u descriptor_rva=%llx q8=%llx getter_rva=%llx\n",
                index,i,type,tag,supplied,(unsigned long long)mppp_rva(fields[0]&~(uintptr_t)1),
                (unsigned long long)fields[1],(unsigned long long)mppp_rva(fields[5]));
            if(type==public_type[0] && tag==3u && supplied==1u &&
               (fields[0]&~(uintptr_t)1)==target_base+0x75EFA00u && fields[5]==target_base+0x15824B0u) {
                uintptr_t representation=at+8u,model=0,vt=0;
                if((fields[0]&1u) && !read_exact(at+8u,&representation,8)) return FALSE;
                if(!ld_pointer(representation) || !read_exact(representation,&model,8) ||
                   !ld_pointer(model) || !read_exact(model,&vt,8)) return FALSE;
                printf("PUBLIC_TYPE_CATEGORY node=%u model=%llx vt_rva=%llx\n",index,(unsigned long long)model,(unsigned long long)mppp_rva(vt));
            }
        }
    }
    return read_exact(node->widget+0xE8u,&again,8) && again==data &&
        ld_vector(data+0x90u,32u,64u,&repeat) && !memcmp(&records,&repeat,sizeof(records)) &&
        mpcp_path_current(d,index);
}
static BOOL mpcp_expression(uintptr_t expression,unsigned node,unsigned callback_index) {
    AmBindingVector nested={0},args={0},literals={0},deps={0};
    int32_t passed=0,kind=0,dep=0;uintptr_t wrapper=0;uint32_t type=0;unsigned char flag=0;
    if(!ld_pointer(expression) || !am_binding_vector(expression,8u,96u,-1,&nested) ||
       !am_binding_vector(expression+0x18u,8u,32u,-1,&args) ||
       !am_binding_vector(expression+0xA0u,8u,48u,-1,&literals) ||
       !am_binding_vector(expression+0xB8u,8u,8u,-1,&deps) ||
       !read_exact(expression+0x34u,&passed,4) || !read_exact(expression+0x38u,&kind,4) ||
       !read_exact(expression+0x40u,&wrapper,8) || !read_exact(expression+0x58u,&type,4) ||
       !read_exact(expression+0x5Cu,&flag,1) || !read_exact(expression+0x64u,&dep,4)) return FALSE;
    printf("EXPRESSION node=%u callback=%u address=%llx passed=%d kind=%d wrapper_rva=%llx type=%u flag=%u dependency=%d nested=%u args=%u literals=%u deps=%u\n",
        node,callback_index,(unsigned long long)expression,passed,kind,(unsigned long long)mppp_rva(wrapper),type,flag,dep,nested.count,args.count,literals.count,deps.count);
    for(unsigned i=0;i<(unsigned)nested.count;++i) {
        uintptr_t at=nested.array+(uintptr_t)i*96u;AmBindingVector n_args={0};uint32_t arg_index=0;
        if(!am_binding_vector(at,8u,32u,-1,&n_args) || !read_exact(at+0x1Cu,&passed,4) ||
           !read_exact(at+0x20u,&kind,4) || !read_exact(at+0x28u,&wrapper,8) ||
           !read_exact(at+0x40u,&type,4) || !read_exact(at+0x44u,&flag,1) ||
           !read_exact(at+0x48u,&arg_index,4) || !read_exact(at+0x4Cu,&dep,4)) return FALSE;
        printf("NESTED node=%u callback=%u index=%u passed=%d kind=%d wrapper_rva=%llx type=%u flag=%u argument=%u dependency=%d args=%u\n",
            node,callback_index,i,passed,kind,(unsigned long long)mppp_rva(wrapper),type,flag,arg_index,dep,n_args.count);
        for(unsigned k=0;k<(unsigned)n_args.count;++k) {
            uintptr_t arg=n_args.array+(uintptr_t)k*32u;
            if(!read_exact(arg,&type,4) || !read_exact(arg+4u,&kind,4) || !read_exact(arg+8u,&wrapper,8)) return FALSE;
            printf("NESTED_ARGUMENT node=%u callback=%u nested=%u index=%u type=%u kind=%d wrapper_rva=%llx\n",node,callback_index,i,k,type,kind,(unsigned long long)mppp_rva(wrapper));
        }
    }
    for(unsigned i=0;i<(unsigned)args.count;++i) {
        uintptr_t at=args.array+(uintptr_t)i*32u;
        if(!read_exact(at,&type,4) || !read_exact(at+4u,&kind,4) || !read_exact(at+8u,&wrapper,8)) return FALSE;
        printf("ARGUMENT node=%u callback=%u index=%u type=%u kind=%d wrapper_rva=%llx\n",node,callback_index,i,type,kind,(unsigned long long)mppp_rva(wrapper));
    }
    for(unsigned i=0;i<(unsigned)literals.count;++i) {
        uintptr_t at=literals.array+(uintptr_t)i*48u,descriptor=0;uint32_t arg_index=0;
        if(!read_exact(at,&descriptor,8) || !read_exact(at+0x28u,&arg_index,4)) return FALSE;
        printf("LITERAL_METADATA node=%u callback=%u index=%u descriptor_rva=%llx indirect=%u argument=%u payload_read=0\n",node,callback_index,i,(unsigned long long)mppp_rva(descriptor&~(uintptr_t)1),(unsigned)(descriptor&1u),arg_index);
        if((descriptor&~(uintptr_t)1)==target_base+0x75C46C8u && arg_index==0u) {
            uintptr_t representation=at+8u;BOOL matches=FALSE;
            if((descriptor&1u) && !read_exact(at+8u,&representation,8)) return FALSE;
            if(!mp_vars_literal(representation,"category",8u,&matches)) return FALSE;
            printf("PUBLIC_LITERAL node=%u callback=%u index=%u exact_category=%d\n",node,callback_index,i,matches);
        }
    }
    for(unsigned i=0;i<(unsigned)deps.count;++i) {
        if(!read_exact(deps.array+(uintptr_t)i*8u,&type,4)) return FALSE;
        printf("DEPENDENCY node=%u callback=%u index=%u type=%u\n",node,callback_index,i,type);
    }
    return TRUE;
}
static BOOL mpcp_button(const MpCountryPanelDocument *d,unsigned index) {
    const MpCountryPanelNode *node=&d->node[index].identity;AmBindingVector actions={0},callbacks={0};
    if(node->vtable!=target_base+BUTTON_VTABLE_RVA) return TRUE;
    /* Only the category subtree. Search/dropdown buttons have separate ABI
     * contracts and are not accepted as category events by this probe. */
    static const unsigned prefix[]={2u,0u,0u,2u,0u,0u,0u};
    unsigned path[MPP_DEPTH_LIMIT],n=0,at_node=index;
    while(at_node!=UINT32_MAX && at_node<d->node_count && n<MPP_DEPTH_LIMIT) {
        path[n++]=d->node[at_node].identity.slot;at_node=d->node[at_node].parent_node;
    }
    if(at_node!=UINT32_MAX || n<=sizeof(prefix)/sizeof(prefix[0])) return TRUE;
    for(unsigned i=0;i<sizeof(prefix)/sizeof(prefix[0]);++i) if(path[n-1u-i]!=prefix[i]) return TRUE;
    if(!am_binding_vector(node->widget+0xA08u,1u,0x270u,1,&actions) ||
       !am_binding_vector(actions.array,8u,72u,-1,&callbacks)) return FALSE;
    printf("CATEGORY_BUTTON node=%u widget=%llx actions=%u callbacks=%u",index,
        (unsigned long long)node->widget,actions.count,callbacks.count);mpcp_path(d,index);putchar('\n');
    static const unsigned groups[]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    uintptr_t manager=0,single=0,confirm=0,before=0,pending=0,owner=0,vt=0;uint32_t mode=0,codes[3]={0};
    uintptr_t side=0,global=0;unsigned char tag=0;
    if(!read_exact(node->widget+0xA00u,&manager,8) || !ld_pointer(manager) || !read_exact(manager,&vt,8) ||
       !read_exact(manager+0x88u,&single,8) || !ld_pointer(single) || !read_exact(manager+0x10u,&confirm,8) ||
       !read_exact(manager+0x130u,&before,8) || !read_exact(manager+0x170u,&pending,8) ||
       !read_exact(single+0x10u,&owner,8) || !read_exact(single+0x18u,&mode,4) ||
       !read_exact(actions.array+0xB4u,codes,12) || !read_exact(actions.array+0xC0u,&side,8) ||
       !read_exact(actions.array+0xC8u,&global,8) || !read_exact(actions.array+0x268u,&tag,1)) return FALSE;
    printf("EVENT_STATE node=%u manager_vt_rva=%llx owner_match=%u mode=%u confirm=%llx before=%llx pending=%llx codes=%u,%u,%u side=%llx global=%llx tag=%u\n",index,(unsigned long long)mppp_rva(vt),owner==node->widget,mode,(unsigned long long)confirm,(unsigned long long)before,(unsigned long long)pending,codes[0],codes[1],codes[2],(unsigned long long)side,(unsigned long long)global,tag);
    if(!read_exact(single,&vt,8)) return FALSE;
    printf("EVENT_MODE node=%u vt_rva=%llx\n",index,(unsigned long long)mppp_rva(vt));
    for(unsigned i=0;i<6u;++i) {
        AmBindingVector group={0};if(!am_binding_vector(node->widget+groups[i],8u,72u,-1,&group)) return FALSE;
        printf("EVENT_GROUP node=%u offset=%x count=%u\n",index,groups[i],group.count);
    }
    for(unsigned i=0;i<(unsigned)callbacks.count;++i) {
        uintptr_t at=callbacks.array+(uintptr_t)i*72u,callback=0,expression=0,fn=0;
        if(!read_exact(at+0x40u,&callback,8) || !ld_pointer(callback) || !read_exact(callback,&vt,8) ||
           vt!=target_base+0x630B4B0u || !read_exact(vt+0x10u,&fn,8) || fn!=target_base+0xE75C20u ||
           !read_exact(callback+8u,&owner,8) || owner!=node->widget || !read_exact(callback+0x10u,&expression,8)) return FALSE;
        printf("CATEGORY_CALLBACK node=%u index=%u address=%llx callback=%llx expression=%llx\n",index,i,(unsigned long long)at,(unsigned long long)callback,(unsigned long long)expression);
        if(!mpcp_expression(expression,index,i)) return FALSE;
    }
    return mpcp_path_current(d,index);
}
static BOOL mpcp_category_sources(const MapDocument *doc) {
    static const unsigned offset[]={0x560u,0x590u};
    for(unsigned k=0;k<2u;++k) {
        LoadGameVector source={0},again={0};uintptr_t at=doc->vars.model+offset[k];
        if(!ld_vector(at,64u,8u,&source)) return FALSE;
        printf("CATEGORY_SOURCE offset=%x model=%llx array=%llx count=%d capacity=%u\n",offset[k],(unsigned long long)doc->vars.model,(unsigned long long)source.array,source.count,source.capacity);
        for(int32_t i=0;i<source.count;++i) {
            uintptr_t model=0,vt=0;if(!read_exact(source.array+(uintptr_t)i*8u,&model,8) || !ld_pointer(model) || !read_exact(model,&vt,8)) return FALSE;
            printf("CATEGORY_SOURCE_MEMBER offset=%x index=%d model=%llx vt_rva=%llx\n",offset[k],i,(unsigned long long)model,(unsigned long long)mppp_rva(vt));
            if(offset[k]==0x560u && vt==target_base+0x639ECB8u) {
                LoadGameVector items={0};
                if(!ld_vector(model+0x10u,1024u,8u,&items)) return FALSE;
                printf("TYPE_CATEGORY_ITEMS index=%d array=%llx count=%d capacity=%u\n",i,(unsigned long long)items.array,items.count,items.capacity);
                for(int32_t j=0;j<items.count;++j) {
                    uintptr_t item=0,item_vt=0;
                    if(!read_exact(items.array+(uintptr_t)j*8u,&item,8) || !ld_pointer(item) || !read_exact(item,&item_vt,8)) return FALSE;
                    printf("TYPE_CATEGORY_ITEM category=%d index=%d model=%llx vt_rva=%llx\n",i,j,(unsigned long long)item,(unsigned long long)mppp_rva(item_vt));
                }
            } else if(offset[k]==0x590u && vt==target_base+0x639D8E8u) {
                LoadGameVector items={0};uintptr_t refptr=0;uint32_t fullref=0,kind=0;
                if(!read_exact(model+0x10u,&refptr,8) || !ld_pointer(refptr) || !read_exact(refptr,&fullref,4) ||
                   !read_exact(model+0x18u,&kind,4) || !ld_vector(model+0x20u,1024u,8u,&items)) return FALSE;
                printf("CONTENT_CATEGORY_MODEL category=%d fullref=%x kind=%u array=%llx count=%d capacity=%u\n",i,fullref,kind,(unsigned long long)items.array,items.count,items.capacity);
                for(int32_t j=0;j<items.count;++j) {
                    uintptr_t item=0,item_vt=0;
                    if(!read_exact(items.array+(uintptr_t)j*8u,&item,8) || !ld_pointer(item) || !read_exact(item,&item_vt,8)) return FALSE;
                    printf("CONTENT_CATEGORY_ITEM category=%d index=%d model=%llx vt_rva=%llx\n",i,j,(unsigned long long)item,(unsigned long long)mppp_rva(item_vt));
                }
            }
        }
        if(!ld_vector(at,64u,8u,&again) || memcmp(&source,&again,sizeof(source))) return FALSE;
    }
    return TRUE;
}
/* Separate model-only proof: the source includes empty categories absent from
 * the visible six headers. A model/type/count proof is not a name or GUI proof.
 * Keep every ordered member in two complete samples; vector-header equality
 * alone cannot detect an in-place member replacement. Do not read Item+10. */
typedef struct MpcpModelCategory {
    uintptr_t category,vtable,country_reference;
    uint32_t fullref,discriminator;
    LoadGameVector items;
    uintptr_t member[MCC_ITEM_LIMIT];
} MpcpModelCategory;
typedef struct MpcpModelCatalogue {
    uintptr_t game;
    uint32_t category_type,item_type;
    LoadGameVector categories;
    uintptr_t member[MCC_CATEGORY_LIMIT];
    MpcpModelCategory category[MCC_CATEGORY_LIMIT];
    unsigned item_count,empty_count;
} MpcpModelCatalogue;
typedef struct MpcpModelDiagnostic {
    unsigned stage,pass,category,item;
} MpcpModelDiagnostic;
static int mpcp_model_pointer_compare(const void *left,const void *right) {
    uintptr_t a=*(const uintptr_t *)left,b=*(const uintptr_t *)right;
    return a<b?-1:(a>b?1:0);
}
static BOOL mpcp_model_envelope(const MapDocument *doc,const MpCountrySource *source,
                                const MpCountryPanelLayout *layout,
                                const MpCountryLocaleIdentity *locale,ULONGLONG creation) {
    MpCountryPanelLayout current={0};
    return mppp_process(creation) && mp_document_current(doc) &&
        mp_country_source_header_current(doc,source) &&
        mpp_panel_layout(doc,source,&current) && !memcmp(layout,&current,sizeof(current)) &&
        mpc_locale_current(locale);
}
static BOOL mpcp_model_catalogue_sample(const MapDocument *doc,const MpCountryPanelLayout *layout,
                                       MpcpModelCatalogue *out,uintptr_t *sorted,MpcpModelDiagnostic *diag) {
    LoadGameVector repeat={0};
    ZeroMemory(out,sizeof(*out));out->game=doc->vars.model;
    diag->category=UINT32_MAX;diag->item=UINT32_MAX;diag->stage=10u;
    if(!ld_pointer(out->game) || out->game>UINTPTR_MAX-0x5A0u ||
       !ach_vt(out->game,0x6319598u) || target_base>UINTPTR_MAX-0x83B8860u ||
       !read_exact(target_base+0x83B8858u,&out->category_type,4) ||
       !out->category_type || out->category_type>0xFFFFu ||
       !read_exact(target_base+0x83B4F9Cu,&out->item_type,4) ||
       !out->item_type || out->item_type>0xFFFFu || out->category_type==out->item_type ||
       !ld_vector(out->game+0x590u,MCC_CATEGORY_LIMIT,8u,&out->categories) || out->categories.count<=0 ||
       !read_exact(out->categories.array,out->member,(SIZE_T)out->categories.count*8u)) return FALSE;
    for(unsigned i=0;i<(unsigned)out->categories.count;++i) {
        MpcpModelCategory *c=&out->category[i];c->category=out->member[i];
        diag->category=i;diag->item=UINT32_MAX;diag->stage=11u;
        if(!ld_pointer(c->category) || c->category>UINTPTR_MAX-0x30u ||
           !read_exact(c->category,&c->vtable,8) || c->vtable!=target_base+0x639D8E8u) return FALSE;
        for(unsigned j=0;j<i;++j) if(out->member[j]==c->category) return FALSE;
        diag->stage=12u;
        if(!read_exact(c->category+0x10u,&c->country_reference,8) || !mcc_reference_pointer(c->country_reference) ||
           c->country_reference>UINTPTR_MAX-4u || !read_exact(c->country_reference,&c->fullref,4) ||
           c->fullref!=layout->fullref || !read_exact(c->category+0x18u,&c->discriminator,4) ||
           !ld_vector(c->category+0x20u,MCC_ITEM_LIMIT,8u,&c->items)) return FALSE;
        diag->stage=13u;
        if(c->items.count && !read_exact(c->items.array,c->member,(SIZE_T)c->items.count*8u)) return FALSE;
        for(unsigned j=0;j<(unsigned)c->items.count;++j) {
            uintptr_t vtable=0;diag->item=j;diag->stage=14u;
            if(!ld_pointer(c->member[j]) || c->member[j]>UINTPTR_MAX-8u ||
               !read_exact(c->member[j],&vtable,8) || vtable!=target_base+0x639CB00u) return FALSE;
            sorted[j]=c->member[j];
        }
        diag->item=UINT32_MAX;diag->stage=15u;
        qsort(sorted,(size_t)c->items.count,sizeof(*sorted),mpcp_model_pointer_compare);
        for(unsigned j=1u;j<(unsigned)c->items.count;++j) if(sorted[j-1u]==sorted[j]) return FALSE;
        SecureZeroMemory(sorted,MCC_ITEM_LIMIT*sizeof(*sorted));
        diag->stage=16u;
        if(!ld_vector(c->category+0x20u,MCC_ITEM_LIMIT,8u,&repeat) || memcmp(&c->items,&repeat,sizeof(repeat))) return FALSE;
        out->item_count+=(unsigned)c->items.count;out->empty_count+=(unsigned)(c->items.count==0);
    }
    diag->category=UINT32_MAX;diag->item=UINT32_MAX;diag->stage=17u;
    return ld_vector(out->game+0x590u,MCC_CATEGORY_LIMIT,8u,&repeat) &&
        !memcmp(&out->categories,&repeat,sizeof(repeat));
}
static BOOL mpcp_content_models(const MapDocument *doc,const MpCountrySource *source,
                                 const MpCountryPanelLayout *layout,ULONGLONG creation) {
    MpcpModelDiagnostic diag={0,0,UINT32_MAX,UINT32_MAX};MpCountryLocaleIdentity locale={0};
    MpcpModelCatalogue *sample=NULL;uintptr_t *sorted=NULL;BOOL ok=FALSE;
    diag.stage=1u;
    if(!mpc_locale_read(&locale) || !mpcp_model_envelope(doc,source,layout,&locale,creation)) goto done;
    diag.stage=2u;
    sample=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*sample));
    sorted=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,MCC_ITEM_LIMIT*sizeof(*sorted));
    if(!sample || !sorted) goto done;
    for(unsigned pass=0;pass<2u;++pass) {
        diag.pass=pass+1u;diag.stage=3u;
        if(!mpcp_model_envelope(doc,source,layout,&locale,creation) ||
           !mpcp_model_catalogue_sample(doc,layout,&sample[pass],sorted,&diag)) goto done;
        diag.stage=4u;
        if(!mpcp_model_envelope(doc,source,layout,&locale,creation)) goto done;
    }
    diag.stage=5u;
    if(memcmp(&sample[0],&sample[1],sizeof(*sample))) goto done;
    diag.stage=6u;
    if(!mpcp_model_envelope(doc,source,layout,&locale,creation)) goto done;
    printf("CONTENT_MODELS_SOURCE game=%llx country=%llx provider=%llx fullref=%x source_index=%u page=%u array=%llx capacity=%d categories=%d nonempty=%u empty=%u items=%u category_type=%u item_type=%u locale_version=%u stable=1 native_calls=0 payloads=0 public_names=0 heap_scan=0\n",
        (unsigned long long)sample[0].game,(unsigned long long)layout->country,(unsigned long long)layout->provider,
        layout->fullref,layout->source_index,layout->selected_tab,(unsigned long long)sample[0].categories.array,
        sample[0].categories.capacity,sample[0].categories.count,
        (unsigned)sample[0].categories.count-sample[0].empty_count,sample[0].empty_count,sample[0].item_count,
        sample[0].category_type,sample[0].item_type,locale.version);
    for(unsigned i=0;i<(unsigned)sample[0].categories.count;++i) {
        const MpcpModelCategory *c=&sample[0].category[i];
        printf("CONTENT_MODEL index=%u model=%llx vt_rva=%llx ref_pointer=%llx fullref=%x fullref_match=1 kind=%u array=%llx count=%d capacity=%d empty=%d stable=1\n",
            i,(unsigned long long)c->category,(unsigned long long)mppp_rva(c->vtable),
            (unsigned long long)c->country_reference,c->fullref,c->discriminator,(unsigned long long)c->items.array,
            c->items.count,c->items.capacity,c->items.count==0);
        for(unsigned j=0;j<(unsigned)c->items.count;++j)
            printf("CONTENT_MODEL_ITEM category=%u index=%u model=%llx vt_rva=639cb00 ordered=1 unique_in_category=1 stable=1\n",
                i,j,(unsigned long long)c->member[j]);
    }
    diag.stage=0u;ok=TRUE;
done:
    printf("CONTENT_MODELS_END success=%d stage=%u pass=%u category=%u item=%u native_calls=0 payloads=0 public_names=0 heap_scan=0\n",
        ok,diag.stage,diag.pass,diag.category,diag.item);
    if(sorted) {SecureZeroMemory(sorted,MCC_ITEM_LIMIT*sizeof(*sorted));HeapFree(GetProcessHeap(),0,sorted);}
    if(sample) {SecureZeroMemory(sample,2u*sizeof(*sample));HeapFree(GetProcessHeap(),0,sample);}
    SecureZeroMemory(&locale,sizeof(locale));return ok;
}
int main(int argc,char **argv) {
    printf("CATEGORY_PREFLIGHT argc=%d native_calls=0\n",argc);fflush(stdout);
    ULONGLONG pid=0,creation=0;int result=2;MpCountrySource *source=NULL;MpCountryPanelDocument *panel=NULL;
    BOOL option=argc==4 && (!strcmp(argv[3],"--content-metadata") || !strcmp(argv[3],"--content-items") || !strcmp(argv[3],"--content-proof") || !strcmp(argv[3],"--content-focus") || !strcmp(argv[3],"--content-text-proof") || !strcmp(argv[3],"--content-models"));
    if((argc!=3 && !option) ||
       !mppp_number(argv[1],MAXDWORD,&pid) || !mppp_number(argv[2],UINT64_MAX,&creation)) return 1;
    mpcp_hidden_metadata=argc==4 && !strcmp(argv[3],"--content-metadata");
    mpcp_content_items=argc==4 && !strcmp(argv[3],"--content-items");
    mpcp_content_text_proof=argc==4 && !strcmp(argv[3],"--content-text-proof");
    mpcp_content_proof=mpcp_content_text_proof || (argc==4 && (!strcmp(argv[3],"--content-proof") || !strcmp(argv[3],"--content-focus")));
    BOOL models_only=argc==4 && !strcmp(argv[3],"--content-models");
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle || !mppp_process(creation)) goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(modules==INVALID_HANDLE_VALUE) goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL found=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");CloseHandle(modules);
    if(!found) goto done;target_base=(uintptr_t)module.modBaseAddr;
    if(!exact_game_hash()) {result=3;goto done;}
    source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*source));
    panel=models_only?NULL:HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*panel));MapDocument doc={0};MpCountryPanelLayout after={0};
    if(!source || (!models_only && !panel)) {result=4;goto done;}
    BOOL map_ready=mp_snapshot(&doc),source_ready=map_ready && mp_country_source_load(&doc,source);
    if(models_only) {
        MpCountryPanelLayout layout={0};BOOL layout_ready=source_ready && mpp_panel_layout(&doc,source,&layout);
        printf("CONTENT_MODELS_BEGIN pid=%llu creation=%llu exact_exe=1 map=%d source=%d layout=%d layout_stage=%u native_calls=0 payloads=0 public_names=0 heap_scan=0\n",
            pid,creation,map_ready,source_ready,layout_ready,mpp_panel_failure_stage);
        result=layout_ready && mpcp_content_models(&doc,source,&layout,creation)?0:10;goto done;
    }
    BOOL panel_ready=source_ready && mpp_panel_snapshot(&doc,source,panel);
    if(!panel_ready) {
        MpCountryPanelLayout layout={0};BOOL layout_ready=source_ready && mpp_panel_layout(&doc,source,&layout);
        printf("CATEGORY_FAILURE map=%d source=%d panel=%d layout=%d stage=%u page=%u fullref=%x native_calls=0\n",
            map_ready,source_ready,panel_ready,layout_ready,mpp_panel_failure_stage,layout.selected_tab,layout.fullref);
        if(!mpcp_hidden_metadata || !layout_ready) {result=4;goto done;}
        ZeroMemory(panel,sizeof(*panel));panel->layout=layout;panel->loaded=TRUE;
    }
    if(mpcp_hidden_metadata) {
        panel->node_count=0;ZeroMemory(panel->node,sizeof(panel->node));
        if(!mpcp_visit_metadata(panel,&panel->layout.page[MPP_CONTENT],UINT32_MAX,0u)) {result=8;goto done;}
    }
    printf("CATEGORY_PANEL pid=%llu creation=%llu exact_exe=1 page=%u nodes=%u source=%d native_calls=0 private_payloads=0 heap_scan=0\n",
        pid,creation,panel->layout.selected_tab,panel->node_count,source->count);
    printf("CONTENT_METADATA hidden_allowed=%d outer_visible=%d text_payloads=%d activation_proof=0\n",mpcp_hidden_metadata,panel->layout.visible[MPP_CONTENT],mpcp_content_text_proof);
    MpCountryLocaleIdentity locale={0};BOOL locale_read=mpc_locale_read(&locale);
    printf("LOCALE_IDENTITY known=%d version=%u transaction=%llu observer=%d native_calls=0 key_payload_exported=0\n",
        locale_read,locale_read?locale.version:0u,(unsigned long long)(locale_read?locale.transaction:0u),locale_read && locale.observer_callback!=0);
    if(mpcp_content_proof) {
        unsigned headers=0u,valid=0u,children=0u,child_valid=0u,expanded_headers=0u,expected_children=0u;
        if(mpcp_content_text_proof && (panel->layout.selected_tab!=MPP_CONTENT || !panel->layout.visible[MPP_CONTENT])) {result=9;goto done;}
        printf("CONTENT_SURFACE back=%d\n",mp_surface_ready(&doc,MP_BACK));
        for(unsigned k=0;k<2u;++k) {
            uintptr_t focus=0;BOOL known=read_exact(doc.layout.proof.context+(k?0x120u:0x118u),&focus,8);
            unsigned node=UINT32_MAX;
            for(unsigned n=0;known && n<panel->node_count;++n) if(panel->node[n].identity.widget==focus) node=n;
            printf("CONTENT_FOCUS slot=%u known=%d null=%d node=%u",k,known,focus==0,node);
            if(node<panel->node_count) mpcp_path(panel,node);
            putchar('\n');
            if(known && focus) {
                MccFocusHeader header={0};MpContentCategoryBinding binding={0};uint32_t type=0;
                BOOL typed=read_exact(target_base+0x83B8858u,&type,4);
                BOOL bootstrap=typed && mcc_focus_header_sample(doc.vars.model,panel->layout.fullref,type,doc.layout.proof.context,focus,&header);
                BOOL bound=mcc_focus_button_sample(&doc,source,focus,&binding);
                printf("CONTENT_FOCUS_PROOF slot=%u bootstrap=%d binding=%d fallback=%d\n",k,bootstrap,bound,mcc_map_focus_allowed(&doc,focus));
                for(unsigned i=0;i<panel->count;++i) {
                    MpContentCategoryBinding fresh={0};
                    if(!mcc_button_binding_sample(&doc,source,panel,i,&fresh) || fresh.event.button!=focus) continue;
                    printf("CONTENT_FOCUS_PATH depth=%u page_at9=%d page_at10=%d actor_surface=%d\n",fresh.depth,
                        fresh.depth>9u && fresh.path[9].widget==fresh.panel.page[MPP_CONTENT].widget,
                        fresh.depth>10u && fresh.path[10].widget==fresh.panel.page[MPP_CONTENT].widget,
                        mcc_surface_ready(&doc,source,&fresh));
                    break;
                }
            }
        }
        if(!strcmp(argv[3],"--content-focus")) {result=0;goto done;}
        for(unsigned i=0;i<panel->count;++i) {
            unsigned name=panel->item[i].label_node_plus1;
            if(!name || name>panel->node_count || panel->item[i].node>=panel->node_count || panel->node[panel->item[i].node].identity.slot!=3u) continue;
            MpContentCategoryBinding binding={0};BOOL expanded=FALSE;
            BOOL bound=mcc_button_binding_sample(&doc,source,panel,i,&binding);
            BOOL state=bound && mcc_expansion_state(&doc,source,&binding,&expanded);
            if(bound && !strcmp(argv[3],"--content-proof")) mpcp_expansion_diagnostic(&doc,source,&binding,i);
            ++headers;valid+=state;
            printf("CONTENT_HEADER item=%u binding=%d state=%d expanded=%d items=%d\n",i,bound,state,expanded,bound?binding.model.items.count:0);
            if(state && !mpcp_content_text_proof) mpcp_read_diagnostic(&doc,source,panel,i,headers==1u);
            if(state && expanded) {++expanded_headers;expected_children+=(unsigned)binding.model.items.count;}
            if(state && expanded) for(unsigned j=i+1u;j<panel->count;++j) {
                unsigned label=panel->item[j].label_node_plus1;
                if(!label || label>panel->node_count || panel->item[j].node>=panel->node_count) continue;
                if(panel->node[label-1u].identity.slot!=0u || panel->node[panel->item[j].node].identity.slot!=1u) continue;
                MpContentCategoryChildBinding child={0};
                BOOL current=mpcp_content_text_proof?mpcp_text_child(&doc,source,panel,j,&binding):
                    mcc_child_binding_sample(&doc,source,panel,j,&binding,&child);
                ++children;child_valid+=current;
                if(!mpcp_content_text_proof) printf("CONTENT_CHILD item=%u current=%d entry=%u\n",j,current,current?child.entry_slot:UINT32_MAX);
            }
        }
        BOOL stable=mpp_panel_layout(&doc,source,&after) && !memcmp(&panel->layout,&after,sizeof(after)) && mppp_process(creation);
        printf("CONTENT_PROOF headers=%u valid=%u children=%u child_valid=%u stable=%d text_diagnostic=%d expanded_headers=%u expected_children=%u native_calls=0\n",
            headers,valid,children,child_valid,stable,mpcp_content_text_proof,expanded_headers,expected_children);
        result=stable && headers && headers==valid && children==child_valid &&
            (!mpcp_content_text_proof || (expanded_headers==1u && children==expected_children))?0:9;goto done;
    }
    if(!mpcp_category_sources(&doc)) {result=7;goto done;}
    for(unsigned i=0;i<panel->node_count;++i) {
        if(mpcp_content_items) {
            unsigned path[MPP_DEPTH_LIMIT],n=0,at=i;
            while(at!=UINT32_MAX && at<panel->node_count && n<MPP_DEPTH_LIMIT) {path[n++]=panel->node[at].identity.slot;at=panel->node[at].parent_node;}
            static const unsigned prefix[]={2u,0u,0u,2u,0u,0u,0u};
            BOOL entry=at==UINT32_MAX && n>=10u && path[n-9u]==1u;
            for(unsigned k=0;entry && k<7u;++k) if(path[n-1u-k]!=prefix[k]) entry=FALSE;
            if(!entry) continue;
        }
        if(!mpcp_hidden_metadata && !mpp_node_visible(&panel->node[i].identity)) continue;
        unsigned root=i;while(panel->node[root].parent_node!=UINT32_MAX) root=panel->node[root].parent_node;
        if(panel->node[root].identity.widget==panel->layout.header.widget) continue;
        if(!mpcp_records(panel,i) || !mpcp_button(panel,i)) {result=5;goto done;}
    }
    BOOL stable=mpp_panel_layout(&doc,source,&after) && !memcmp(&panel->layout,&after,sizeof(after)) && mppp_process(creation);
    printf("CATEGORY_END stable=%d native_calls=0 private_payloads=0 heap_scan=0\n",stable);result=stable?0:6;
done:
    printf("CATEGORY_EXIT code=%d win32_error=%lu\n",result,(unsigned long)GetLastError());
    if(panel) {SecureZeroMemory(panel,sizeof(*panel));HeapFree(GetProcessHeap(),0,panel);}
    if(source) {SecureZeroMemory(source,sizeof(*source));HeapFree(GetProcessHeap(),0,source);}
    if(target_handle) CloseHandle(target_handle);return result;
}
