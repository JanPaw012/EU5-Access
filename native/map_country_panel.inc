#ifndef EU5ACCESS_MAP_COUNTRY_PANEL
#define EU5ACCESS_MAP_COUNTRY_PANEL
/* RPM only. Exact EXE C0DB...3683EF; multiplayer_lobby.gui1822/1851,
 * tabs2460..2549 and selected-tree22292/selected-panel-path20261004.
 * The structural visibility proof is tied to typed LobbyView selection,
 * CountryDB/full reference/source membership and GameLobby's page enum.
 * No native predicate, callback, formatter, EDIT payload or heap scan.
 * The small layout is suitable for a resident actor mailbox. The document
 * is heap-owned and never passed to a callback/hook. */
#define MPP_TAB_COUNT 5u
#define MPP_NODE_LIMIT 4096u /* one expanded Content list may exceed 1024 visible widgets */
#define MPP_TEXT_LIMIT 512u
#define MPP_TEXT_CAPACITY 4096u
#define MPP_CHILD_LIMIT 512u
#define MPP_DEPTH_LIMIT 32u
#define MPP_SPEECH_FRAGMENT 1800u
/* Numeric last attempted gate for the one-shot probe; never a payload. */
static unsigned mpp_panel_failure_stage;
enum { MPP_OVERVIEW,MPP_DIPLOMACY,MPP_COUNTRY_INFO,MPP_CONTENT,MPP_DESCRIPTION };
typedef struct MpCountryPanelNode {
    uintptr_t widget,vtable,parent,context,array;
    uint32_t flags,alpha[2],capacity,count;
    unsigned slot;
} MpCountryPanelNode;
#include "map_country_diplomacy_types.h"
typedef struct MpCountryPanelTab {
    uintptr_t widget,caption;
    MpCountryPanelNode button,row,text;
} MpCountryPanelTab;
typedef struct MpCountryPanelLayout {
    MpCountryPanelNode rootpath[6],header,tab_outer,tab_row,page[MPP_TAB_COUNT];
    MpCountryPanelTab tab[MPP_TAB_COUNT];
    MpCountrySourceHeader source;
    MpCountryMember member;
    uintptr_t country,provider,provider_vtable,resolve,database,database_array;
    uintptr_t country_data,country_record,descriptor,representation,getter;
    LoadGameVector country_records;
    uint32_t fullref,database_count,native_page;
    unsigned source_index,selected_tab;
    BOOL visible[MPP_TAB_COUNT],loaded;
} MpCountryPanelLayout;
typedef struct MpCountryPanelCachedNode {
    MpCountryPanelNode identity;
    unsigned parent_node,depth;
} MpCountryPanelCachedNode;
typedef struct MpCountryPanelItem {
    unsigned node,offset,length;
    unsigned label_node_plus1; /* zero = exact resource-bound static label */
    BOOL page_notice; /* owned explanation, guarded by the current page */
    BOOL overview_category; /* typed public caption supplied by the HWND reader */
    BOOL diplomacy_owner; /* exact non-TEXT carrier and typed model member */
    MpdItemProof diplomacy;
    unsigned category_index;
    BOOL readable;
    WCHAR label[96],text[MPP_TEXT_CAPACITY];
} MpCountryPanelItem;
typedef struct MpCountryPanelDocument {
    MpCountryPanelLayout layout;
    MpCountryPanelCachedNode node[MPP_NODE_LIMIT];
    MpCountryPanelItem item[MPP_TEXT_LIMIT];
    WCHAR tab_caption[MPP_TAB_COUNT][256];
    unsigned node_count,count,header_count,omitted_category_counts;
    BOOL loaded;
} MpCountryPanelDocument;

/* Read just the widget header; reciprocal child/slot is checked separately.
 * Capacity is the real GUI vector capacity, unlike Country-source+400. */
static BOOL mpp_node_read(uintptr_t at,uintptr_t parent,uintptr_t context,
                          unsigned slot,MpCountryPanelNode *out) {
    MpCountryPanelNode n={0};uint32_t raw=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(at) || at>UINTPTR_MAX-0x118u ||
       !read_exact(at,&n.vtable,8) || !n.vtable ||
       !read_exact(at+0xF0u,&n.parent,8) || n.parent!=parent ||
       !read_exact(at+0xE0u,&n.context,8) || n.context!=context ||
       !read_exact(at+0xD8u,&raw,4) ||
       !read_exact(at+0x110u,n.alpha,8) ||
       !read_exact(at+0xF8u,&n.array,8) ||
       !read_exact(at+0x100u,&n.capacity,4) ||
       !read_exact(at+0x104u,&n.count,4) || n.count>MPP_CHILD_LIMIT ||
       n.capacity<n.count || n.capacity>4096u ||
       (n.count && (!ld_pointer(n.array) || n.array>UINTPTR_MAX-(uintptr_t)n.count*8u))) return FALSE;
    n.widget=at;n.flags=raw&0xFFFFFu;n.slot=slot;*out=n;return TRUE;
}
static BOOL mpp_node_visible(const MpCountryPanelNode *n) {
    return n && !(n->flags&8u) && n->alpha[0]==0x3F800000u && n->alpha[1]==0x3F800000u;
}
static BOOL mpp_child(const MpCountryPanelNode *parent,unsigned slot,unsigned vt,
                      unsigned count,uint32_t flags,MpCountryPanelNode *out) {
    uintptr_t at=0,again=0;MpCountryPanelNode n={0},repeat={0};
    if(!parent || slot>=parent->count ||
       !read_exact(parent->array+(uintptr_t)slot*8u,&at,8) ||
       !mpp_node_read(at,parent->widget,parent->context,slot,&n) ||
       n.vtable!=(uintptr_t)GetModuleHandleW(NULL)+vt || n.count!=count || n.flags!=flags ||
       n.alpha[0]!=0x3F800000u || n.alpha[1]!=0x3F800000u ||
       !read_exact(parent->array+(uintptr_t)slot*8u,&again,8) || again!=at ||
       !mpp_node_read(at,parent->widget,parent->context,slot,&repeat) || memcmp(&n,&repeat,sizeof(n))) return FALSE;
    *out=n;return TRUE;
}
/* No arbitrary record union is read. The one Country/tag2/supplied record
 * must contain the exact TPdxRef<CCountry> descriptor and known getter.
 * Both inline and indirect representations follow the proved393BB60 ABI. */
static BOOL mpp_country_context(MpCountryPanelLayout *l) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),again=0;uint32_t reference=UINT32_MAX;
    unsigned char tag=0,supplied=0;LoadGameVector repeat={0};
    mpp_panel_failure_stage=4u;
    if(!read_exact(l->rootpath[5].widget+0xE8u,&l->country_data,8) ||
       !ld_pointer(l->country_data) || l->country_data>UINTPTR_MAX-0xA0u ||
       !ld_vector(l->country_data+0x90u,32u,64u,&l->country_records) || l->country_records.count!=4) return FALSE;
    for(int32_t i=0;i<l->country_records.count;++i) {
        uintptr_t record=l->country_records.array+(uintptr_t)i*64u;uint32_t type=0;
        if(!read_exact(record+0x38u,&type,4)) return FALSE;
        if(type!=l->source.country_type) continue;
        mpp_panel_failure_stage=5u;
        if(l->country_record || !read_exact(record+0x30u,&tag,1) || tag!=2u ||
           !read_exact(record+0x3Cu,&supplied,1) || supplied!=1u ||
           !read_exact(record,&l->descriptor,8) || (l->descriptor&~(uintptr_t)1)!=base+0x75C47E8u ||
           !read_exact(record+0x28u,&l->getter,8) || l->getter!=base+0x393BB60u) return FALSE;
        l->country_record=record;l->representation=record+8u;
        mpp_panel_failure_stage=6u;
        if((l->descriptor&1u) && (!read_exact(record+8u,&l->representation,8) ||
            !ld_pointer(l->representation) || l->representation>UINTPTR_MAX-4u)) return FALSE;
        if(!read_exact(l->representation,&reference,4) || reference!=l->fullref) return FALSE;
    }
    return l->country_record && read_exact(l->rootpath[5].widget+0xE8u,&again,8) && again==l->country_data &&
        ld_vector(l->country_data+0x90u,32u,64u,&repeat) && !memcmp(&l->country_records,&repeat,sizeof(repeat));
}
static BOOL mpp_selection_sample(const MapDocument *doc,const MpCountrySource *source,
                                 MpCountryPanelLayout *l) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),locations=0,storage=0,resolved=0;
    MpCountrySelection selected={0};MpCountryMember member={0};unsigned matches=0;
    if(!doc || !source || !source->loaded || source->count<=0 ||
       (unsigned)source->count>MP_COUNTRY_LIMIT ||
       !mp_country_source_header_current(doc,source) ||
       !mpcs_selection_read(doc->layout.proof.model,&selected) || selected.fullref==UINT32_MAX ||
       !read_exact(base+0x7601780u,&locations,8) || !ld_pointer(locations) || locations>UINTPTR_MAX-0x110u ||
       !read_exact(locations+0x108u,&storage,8) || !ld_pointer(storage) || storage>UINTPTR_MAX-0x21E08u ||
       selected.provider!=storage+0x21DF8u ||
       !read_exact(selected.provider,&l->provider_vtable,8) || l->provider_vtable!=base+0x65FBB28u ||
       !read_exact(l->provider_vtable+8u,&l->resolve,8) || l->resolve!=base+0x38AA340u ||
       !read_exact(base+0x83B3E58u,&l->database,8) ||
       !mpcs_resolve(l->database,selected.fullref,&resolved) ||
       !read_exact(l->database+0x30u,&l->database_array,8) ||
       !read_exact(l->database+0x3Cu,&l->database_count,4)) return FALSE;
    for(unsigned i=0;i<(unsigned)source->count;++i) {
        if(source->country[i].pointer!=resolved && source->country[i].fullref!=selected.fullref) continue;
        if(source->country[i].pointer!=resolved || source->country[i].fullref!=selected.fullref || ++matches!=1u) return FALSE;
        l->source_index=i;l->member=source->country[i];
    }
    if(matches!=1u || !mp_country_member_read((const MpCountrySourceHeader *)source,l->source_index,&member) ||
       memcmp(&member,&l->member,sizeof(member))) return FALSE;
    memcpy(&l->source,source,sizeof(l->source));
    l->country=resolved;l->provider=selected.provider;l->fullref=selected.fullref;return TRUE;
}
static BOOL mpp_layout_sample(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelLayout *out) {
    MpCountryPanelLayout l={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    static const unsigned page_slot[5]={1u,5u,4u,2u,3u};
    static const unsigned enum_tab[5]={MPP_OVERVIEW,MPP_CONTENT,MPP_DESCRIPTION,MPP_DIPLOMACY,MPP_COUNTRY_INFO};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    mpp_panel_failure_stage=1u;
    if(!doc || !doc->loaded || !mpp_selection_sample(doc,source,&l) ||
       (mpp_panel_failure_stage=2u,!mpp_node_read(doc->layout.proof.owner,doc->layout.proof.layer,doc->layout.proof.context,0,&l.rootpath[0])) ||
       l.rootpath[0].vtable!=base+UBER_WIDGET_VTABLE_RVA || l.rootpath[0].count!=18u ||
       l.rootpath[0].flags!=0x6020u || !mpp_node_visible(&l.rootpath[0]) ||
       !mpp_child(&l.rootpath[0],0,UBER_WIDGET_VTABLE_RVA,1,0x6020u,&l.rootpath[1]) ||
       !mpp_child(&l.rootpath[1],0,0x630FE00u,1,0x4020u,&l.rootpath[2]) ||
       !mpp_child(&l.rootpath[2],0,0x630FE00u,1,0x4020u,&l.rootpath[3]) ||
       !object_name_is(l.rootpath[3].widget,"lobby_left_panel") ||
       !mpp_child(&l.rootpath[3],0,UBER_WIDGET_VTABLE_RVA,2,0x4000u,&l.rootpath[4]) ||
       !mpp_child(&l.rootpath[4],0,0x630FE00u,7,0x4020u,&l.rootpath[5]) ||
       (mpp_panel_failure_stage=3u,!mpp_country_context(&l)) ||
       (mpp_panel_failure_stage=7u,FALSE) ||
       !read_exact(doc->vars.model+8u,&l.native_page,4) || l.native_page>=MPP_TAB_COUNT ||
       !mpp_child(&l.rootpath[5],0,0x630FE00u,3,0x4020u,&l.header)) return FALSE;
    l.selected_tab=enum_tab[l.native_page];
    unsigned visible=0;
    for(unsigned i=0;i<MPP_TAB_COUNT;++i) {
        mpp_panel_failure_stage=8u+i;
        BOOL scroll=i==MPP_OVERVIEW || i==MPP_CONTENT;BOOL active=i==l.selected_tab;
        uint32_t flags=scroll?(active?0x4040u:0x4058u):(active?0x4020u:0x4038u);
        if(!mpp_child(&l.rootpath[5],page_slot[i],scroll?0x6319C88u:0x630FE00u,
                      scroll?2u:1u,flags,&l.page[i])) return FALSE;
        l.visible[i]=mpp_node_visible(&l.page[i]);visible+=(unsigned)l.visible[i];
        if(l.visible[i]!=active) return FALSE;
    }
    mpp_panel_failure_stage=13u;
    if(visible!=1u ||
       !mpp_child(&l.header,2,UBER_WIDGET_VTABLE_RVA,1,0x4020u,&l.tab_outer) ||
       !mpp_child(&l.tab_outer,0,TESTER_ROW_VTABLE_RVA,5,0x4020u,&l.tab_row)) return FALSE;
    for(unsigned i=0;i<MPP_TAB_COUNT;++i) {
        mpp_panel_failure_stage=14u+i;
        MpCountryPanelTab *tab=&l.tab[i];
        if(!mpp_child(&l.tab_row,i,BUTTON_VTABLE_RVA,3,0x4000u,&tab->button) ||
           !mpp_child(&tab->button,0,TESTER_ROW_VTABLE_RVA,1,0x4020u,&tab->row) ||
           !mpp_child(&tab->row,0,TEXT_VTABLE_RVA,0,0x4020u,&tab->text)) return FALSE;
        tab->widget=tab->button.widget;tab->caption=tab->text.widget;
    }
    mpp_panel_failure_stage=19u;
    if(!mp_document_current(doc) || !mp_country_source_header_current(doc,source)) return FALSE;
    mpp_panel_failure_stage=20u;
    l.loaded=TRUE;*out=l;return TRUE;
}
static BOOL mpp_panel_layout(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelLayout *out) {
    MpCountryPanelLayout first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mpp_layout_sample(doc,source,&first) || !mpp_layout_sample(doc,source,&second) ||
       memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}

/* Only these observed/resource-bound containers are traversed. Chart slices,
 * scenes, images and editors are deliberately leaves for this TEXT reader. */
static BOOL mpp_container(uintptr_t vt) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    static const unsigned kinds[]={0x630F7E0u,0x630FE00u,0x6315CE8u,0x6319C88u,
        0x631BF20u,0x656D6E8u,0x6572E40u,0x6582930u,0x6582C28u};
    for(unsigned i=0;i<sizeof(kinds)/sizeof(kinds[0]);++i) if(vt==base+kinds[i]) return TRUE;
    return FALSE;
}
static BOOL mpp_text_read(uintptr_t widget,WCHAR out[MPP_TEXT_CAPACITY],BOOL *empty) {
    char bytes[8193],repeat[8193];unsigned length=0;BOOL ok=FALSE;
    if(!out || !empty) return FALSE;
    out[0]=0;*empty=FALSE;
    if(ach_vt(widget,TEXT_VTABLE_RVA) && pdx_read_utf8(widget+0x3C8u,bytes,repeat,8192u,&length) &&
       MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,out,MPP_TEXT_CAPACITY)>0) {
        *empty=!length;ok=TRUE;
    }
    SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(repeat,sizeof(repeat));return ok;
}
static BOOL mpp_path_slots(const MpCountryPanelDocument *d,unsigned node,const unsigned char *path,unsigned count) {
    unsigned current=node;
    if(count>MPP_DEPTH_LIMIT) return FALSE;
    for(unsigned i=count;i;--i) {
        if(current>=d->node_count || d->node[current].identity.slot!=path[i-1]) return FALSE;
        current=d->node[current].parent_node;
    }
    return current==UINT32_MAX;
}
/* These labels are backed by the exact subheader content path and its five
 * resource expressions2240/2262/2332/2361/2391. No guessed icon values. */
static void mpp_item_label(const MpCountryPanelDocument *d,unsigned node,WCHAR label[96]) {
    static const unsigned char path[]={0,1,3,0,0,1,0,5,2,0,0,0,0,0,0,1};
    static const WCHAR *const names[]={L"Posiadane lokacje",L"Ludność",L"Baza podatkowa",
        L"Siła armii i potencjalnych poborów",L"Siła floty"};
    unsigned char match[sizeof(path)];memcpy(match,path,sizeof(path));label[0]=0;
    for(unsigned i=0;i<5u;++i) {
        match[14]=(unsigned char)i;
        if(mpp_path_slots(d,node,match,(unsigned)sizeof(match))) {wcscpy(label,names[i]);return;}
    }
    /* Lobby2052-2070: this exact third relation branch is vassalizing,
     * showing its first five flags and +[size-5] in extra_list's TEXT.
     * It is overflow, not the total relation count or an Overview category.
     * Other relation branches are deliberately not inferred from +N. */
    static const unsigned char extra_subjects[]={0,0,1,1,0,0,4,1,0,2,0,0,1,0,1,0,0};
    if(mpp_path_slots(d,node,extra_subjects,(unsigned)sizeof(extra_subjects))) {
        wcscpy(label,L"Dodatkowe państwa zależne");return;
    }
    /* country_header.gui94 supplies country_government_character; this
     * slot is its actual ruler-or-regent card. Lobby overrides2176/2181
     * supply the public name and age, never a private character payload. */
    static const unsigned char ruler[]={0,1,3,0,0,1,0,5,1,0,0,0,0,0,0};
    unsigned char character[sizeof(ruler)];memcpy(character,ruler,sizeof(ruler));
    if(mpp_path_slots(d,node,character,(unsigned)sizeof(character))) {wcscpy(label,L"Władca lub regent");return;}
    character[14]=1u;
    if(mpp_path_slots(d,node,character,(unsigned)sizeof(character))) {wcscpy(label,L"Wiek władcy lub regenta");return;}
    /* character_tooltips.gui329/395/415/435: named adm/dip/mil ROW,
     * count2, child1 TEXT = Character.GetAbility('adm'/'dip'/'mil'). */
    static const unsigned char ability[]={0,1,3,0,0,1,0,5,1,0,0,0,0,0,4,0,1};
    static const char *const ability_name[]={"adm","dip","mil"};
    static const WCHAR *const ability_label[]={L"Zdolności administracyjne",L"Zdolności dyplomatyczne",L"Zdolności wojskowe"};
    unsigned char ability_path[sizeof(ability)];memcpy(ability_path,ability,sizeof(ability));
    for(unsigned i=0;i<3u;++i) {
        ability_path[15]=(unsigned char)i;
        if(!mpp_path_slots(d,node,ability_path,(unsigned)sizeof(ability_path))) continue;
        unsigned parent=d->node[node].parent_node;
        if(parent<d->node_count && d->node[parent].identity.vtable==(uintptr_t)GetModuleHandleW(NULL)+TESTER_ROW_VTABLE_RVA &&
           d->node[parent].identity.count==2u && object_name_is(d->node[parent].identity.widget,ability_name[i]))
            wcscpy(label,ability_label[i]);
        return;
    }
    /* The fixed first showcase row is separately overridden by the resource
     * GetEventsAmountUniqueContent. Dynamic type825 category counts have no
     * public caption here and are deliberately not assigned guessed labels. */
    static const unsigned char events[]={1,0,4,1,0,0,1};
    if(mpp_path_slots(d,node,events,(unsigned)sizeof(events))) wcscpy(label,L"Wydarzenia krajowe");
    static const unsigned char flavor[]={1,0,1,0,0,1};
    if(mpp_path_slots(d,node,flavor,(unsigned)sizeof(flavor))) wcscpy(label,L"Premie krajowe");
}
/* The resource's dynamic type-category cards expose just a count; their
 * category names are hidden tooltip content. Omit those counts rather than
 * treating a bare number as a named piece of country information. Only the
 * exact Overview path is affected; the fixed event card at slot0 is kept. */
static BOOL mpp_unlabelled_category(const MpCountryPanelDocument *d,unsigned node) {
    unsigned char path[]={1,0,4,1,0,0,1};
    for(unsigned i=1u;i<MPP_CHILD_LIMIT;++i) {
        path[4]=(unsigned char)i;
        if(i>255u) break; /* Measured category strip is bounded to a byte slot. */
        if(mpp_path_slots(d,node,path,(unsigned)sizeof(path))) return TRUE;
    }
    return FALSE;
}
/* A TEXT remains one cached identity, with slices of its complete parsed
 * content. Nonempty lines keep order; long lines split at a word boundary
 * when possible. Never cut a UTF16 surrogate pair or invent punctuation. */
static BOOL mpp_append_text(MpCountryPanelDocument *d,unsigned node,const WCHAR *text,BOOL readable) {
    unsigned offset=0,total=readable?(unsigned)wcslen(text):0u;BOOL first=TRUE;
    do {
        while(offset<total && (text[offset]==L'\r' || text[offset]==L'\n')) ++offset;
        if(readable && offset==total) break;
        unsigned end=offset;
        while(end<total && text[end]!=L'\r' && text[end]!=L'\n' && end-offset<MPP_SPEECH_FRAGMENT) ++end;
        if(end<total && text[end]!=L'\r' && text[end]!=L'\n') {
            if(end>offset && text[end-1]>=0xD800 && text[end-1]<=0xDBFF) --end;
            unsigned boundary=end;
            while(boundary>offset && text[boundary-1]!=L' ' && text[boundary-1]!=L'\t') --boundary;
            if(boundary>offset) end=boundary;
        }
        BOOL nonempty=!readable;
        for(unsigned i=offset;i<end;++i) if(text[i]!=L' ' && text[i]!=L'\t') {nonempty=TRUE;break;}
        if(nonempty) {
            if(d->count>=MPP_TEXT_LIMIT) return FALSE;
            MpCountryPanelItem *item=&d->item[d->count++];
            item->node=node;item->offset=offset;item->length=end-offset;item->readable=readable;
            if(readable) wcscpy(item->text,text);
            if(first) {mpp_item_label(d,node,item->label);first=FALSE;}
        }
        offset=end;
    } while(readable && offset<total);
    return TRUE;
}
static BOOL mpp_visit(MpCountryPanelDocument *d,const MpCountryPanelNode *identity,
                      unsigned parent_node,unsigned depth,BOOL header) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),children[MPP_CHILD_LIMIT]={0},again[MPP_CHILD_LIMIT]={0};
    MpCountryPanelNode repeat={0};unsigned node;
    if(!mpp_node_visible(identity)) return TRUE; /* No hidden descendant/payload read. */
    if(depth>=MPP_DEPTH_LIMIT || d->node_count>=MPP_NODE_LIMIT) return FALSE;
    for(unsigned i=0;i<d->node_count;++i) if(d->node[i].identity.widget==identity->widget) return FALSE;
    node=d->node_count++;d->node[node].identity=*identity;
    d->node[node].parent_node=parent_node;d->node[node].depth=depth;
    if(identity->vtable==base+TEXT_VTABLE_RVA) {
        if(mpp_unlabelled_category(d,node)) {
            ++d->omitted_category_counts;
            return mpp_node_read(identity->widget,identity->parent,identity->context,identity->slot,&repeat) &&
                !memcmp(identity,&repeat,sizeof(repeat));
        }
        BOOL empty=FALSE;WCHAR text[MPP_TEXT_CAPACITY]={0};
        if(identity->count) return FALSE;
        BOOL read=mpp_text_read(identity->widget,text,&empty);
        if(!read || !empty) {
            BOOL readable=read && mpp_plain_public_text(text,MPP_TEXT_CAPACITY);
            if(!mpp_append_text(d,node,text,readable)) {SecureZeroMemory(text,sizeof(text));return FALSE;}
        }
        SecureZeroMemory(text,sizeof(text));
    } else if(mpp_container(identity->vtable)) {
        if(identity->count && !read_exact(identity->array,children,(SIZE_T)identity->count*8u)) return FALSE;
        for(unsigned i=0;i<identity->count;++i) {
            MpCountryPanelNode child={0};
            if(!mpp_node_read(children[i],identity->widget,identity->context,i,&child)) return FALSE;
            for(unsigned j=0;j<i;++j) if(children[i]==children[j]) return FALSE;
            /* Header's tab bar belongs to the separate tabs area. */
            if(header && depth==0u && i==2u) continue;
            if(!mpp_visit(d,&child,node,depth+1u,FALSE)) return FALSE;
        }
        if(identity->count && (!read_exact(identity->array,again,(SIZE_T)identity->count*8u) ||
           memcmp(children,again,(SIZE_T)identity->count*8u))) return FALSE;
    }
    return mpp_node_read(identity->widget,identity->parent,identity->context,identity->slot,&repeat) &&
        !memcmp(identity,&repeat,sizeof(repeat));
}
/* Pair only resource/measurement-bound paths, never neighboring strings in
 * the flattened list. Keep both TEXT identities, including a failed field. */
static BOOL mpp_pair_items(MpCountryPanelDocument *d,unsigned label_node,unsigned value_node) {
    unsigned label_index=UINT32_MAX,value_index=UINT32_MAX,label_last=0,value_last=0,label_count=0,value_count=0;
    if(!d || label_node>=d->node_count || value_node>=d->node_count || label_node==value_node ||
       d->count>MPP_TEXT_LIMIT ||
       d->node[label_node].identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA ||
       d->node[value_node].identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA ||
       d->node[label_node].identity.count || d->node[value_node].identity.count) return FALSE;
    for(unsigned i=0;i<d->count;++i) {
        if(d->item[i].node==label_node || d->item[i].node==value_node) {
            BOOL is_label=d->item[i].node==label_node;
            unsigned *first=is_label?&label_index:&value_index,*last=is_label?&label_last:&value_last;
            if(*first!=UINT32_MAX && (!d->item[i].readable || !d->item[*last].readable ||
               d->item[i].offset<d->item[*last].offset+d->item[*last].length ||
               !d->item[i].offset || wcscmp(d->item[i].text,d->item[*first].text))) return FALSE;
            if(*first==UINT32_MAX) *first=i;
            *last=i;if(is_label) ++label_count;else ++value_count;
        }
    }
    if(label_index==UINT32_MAX || value_index==UINT32_MAX) return FALSE;
    MpCountryPanelItem *label=&d->item[label_index],*value=&d->item[value_index];
    if(label->label_node_plus1 || value->label_node_plus1 || label->label[0] ||
       (value->label[0] && wcscmp(value->label,label->text))) return FALSE;
    BOOL valid=label_count==1u && value_count==1u && label->readable && value->readable && !label->offset && !value->offset &&
        label->length==wcslen(label->text) && value->length==wcslen(value->text) &&
        label->length>0u && label->length<96u && !wcschr(label->text,L'\r') && !wcschr(label->text,L'\n');
    value->label_node_plus1=label_node+1u;value->readable=valid;
    if(valid) wcscpy(value->label,label->text);
    else {value->label[0]=0;value->length=0;}
    /* Normally caption precedes value. An omitted empty caption is appended
     * as unreadable; retain the pair's original first visible position. */
    MpCountryPanelItem paired=*value;
    unsigned first=label_index<value_index?label_index:value_index,write=0;
    for(unsigned read=0;read<d->count;++read) {
        if(read==first) d->item[write++]=paired;
        if(d->item[read].node!=label_node && d->item[read].node!=value_node) d->item[write++]=d->item[read];
    }
    ZeroMemory(&d->item[write],(SIZE_T)(d->count-write)*sizeof(d->item[0]));d->count=write;return TRUE;
}
static unsigned mpp_path_node(const MpCountryPanelDocument *d,const unsigned char *path,unsigned length) {
    unsigned found=UINT32_MAX;
    for(unsigned n=0;n<d->node_count;++n) if(mpp_path_slots(d,n,path,length)) {
        if(found!=UINT32_MAX) return UINT32_MAX;found=n;
    }
    return found;
}
#include "map_country_diplomacy.inc"
/* direct: one two-TEXT vbox; split: two two-child rows in one vbox;
 * category: the six-child category header row, TEXT slots1 and3. */
static BOOL mpp_pair_paths(MpCountryPanelDocument *d,const unsigned char *label_path,
                           const unsigned char *value_path,unsigned length,unsigned schema) {
    unsigned label=mpp_path_node(d,label_path,length),value=mpp_path_node(d,value_path,length);
    if(label==UINT32_MAX && value==UINT32_MAX) return TRUE; /* Both branches hidden/absent. */
    if(label==UINT32_MAX || value==UINT32_MAX) return FALSE;
    unsigned lp=d->node[label].parent_node,vp=d->node[value].parent_node;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(lp>=d->node_count || vp>=d->node_count) return FALSE;
    if(schema==0u || schema==2u || schema==3u) {
        if(lp!=vp || d->node[lp].identity.count!=(schema==0u?2u:schema==2u?6u:3u) ||
           d->node[lp].identity.vtable!=base+(schema==0u?0x630FE00u:TESTER_ROW_VTABLE_RVA)) return FALSE;
    } else {
        unsigned common=d->node[lp].parent_node;
        if(common>=d->node_count || common!=d->node[vp].parent_node ||
           d->node[common].identity.vtable!=base+0x630FE00u || d->node[common].identity.count!=2u ||
           d->node[lp].identity.vtable!=base+TESTER_ROW_VTABLE_RVA || d->node[lp].identity.count!=2u ||
           d->node[vp].identity.vtable!=base+TESTER_ROW_VTABLE_RVA || d->node[vp].identity.count!=2u) return FALSE;
    }
    /* Empty/failed public TEXT still occupies one guarded unreadable pair. */
    BOOL has_label=FALSE,has_value=FALSE;
    for(unsigned i=0;i<d->count;++i) {has_label|=d->item[i].node==label;has_value|=d->item[i].node==value;}
    if((!has_label && !mpp_append_text(d,label,L"",FALSE)) ||
       (!has_value && !mpp_append_text(d,value,L"",FALSE))) return FALSE;
    return mpp_pair_items(d,label,value);
}
/* Visible UniqueContentItem name/type vbox, measured Romańska21. Match
 * complete paths and the two-TEXT parent, never neighboring flat strings.
 * Hidden descendants remain absent; model membership is checked by MCC. */
static BOOL mpp_pair_content_entries(MpCountryPanelDocument *d) {
    static const unsigned char prefix[]={2u,0u,0u,2u,0u,0u,0u};
    for(unsigned n=0;n<d->node_count;++n) {
        if(d->node[n].identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA ||
           d->node[n].identity.slot!=0u) continue;
        unsigned reverse[MPP_DEPTH_LIMIT],length=0,at=n;
        while(at!=UINT32_MAX && at<d->node_count && length<MPP_DEPTH_LIMIT) {
            reverse[length++]=d->node[at].identity.slot;at=d->node[at].parent_node;
        }
        if(at!=UINT32_MAX || length!=13u) continue;
        unsigned char label[13],value[13];BOOL exact=TRUE;
        for(unsigned k=0;k<13u;++k) {
            if(reverse[12u-k]>255u) {exact=FALSE;break;}
            label[k]=(unsigned char)reverse[12u-k];
        }
        if(!exact || memcmp(label,prefix,sizeof(prefix)) || label[8]!=1u || label[10]!=1u || label[11]!=1u) continue;
        memcpy(value,label,sizeof(value));value[12]=1u;
        if(!mpp_pair_paths(d,label,value,13u,0u)) return FALSE;
    }
    return TRUE;
}
static BOOL mpp_pair_document(MpCountryPanelDocument *d) {
    if(d->layout.selected_tab==MPP_OVERVIEW) {
        /* Compact visible population cards; no hover body is followed. */
        unsigned char label[]={1,0,0,0,0,1,0,0,1,0},value[sizeof(label)];
        for(unsigned i=0;i<3u;++i) {
            label[3]=(unsigned char)i;memcpy(value,label,sizeof(value));value[9]=1u;
            if(!mpp_pair_paths(d,label,value,(unsigned)sizeof(label),0u)) return FALSE;
        }
        static const unsigned char flavor_label[]={1,0,1,0,0,2},flavor_value[]={1,0,1,0,0,1};
        if(!mpp_pair_paths(d,flavor_label,flavor_value,(unsigned)sizeof(flavor_label),3u)) return FALSE;
    } else if(d->layout.selected_tab==MPP_COUNTRY_INFO) {
        /* Live Kraj20748 and Lobby3027..3995 / shared/windows956. */
        static const struct {unsigned char path[16],length,branch,schema;} fields[]={
            {{4,0,0,0,0,1,0},7,6,0},{{4,0,0,0,0,3,0,0},8,7,0},
            {{4,0,0,1,0,0,2,0,0},9,7,1},{{4,0,0,1,0,2,1,0,0},9,7,1},
            {{4,0,0,2,0,0,0,0,0,0,0,1,0,0},14,12,1},
            {{4,0,0,2,0,0,0,0,0,0,2,1,0,0},14,12,1},
            {{4,0,0,3,0,0,1,0,0},9,7,1},{{4,0,0,3,0,2,1,0,0},9,7,1},
            {{4,0,0,4,0,0,1,0,0},9,7,1},{{4,0,0,4,0,2,1,0,0},9,7,1},
            {{4,0,0,5,0,1,0},7,6,0},{{4,0,0,5,0,4,0,0},8,7,0},
            {{4,0,0,6,0,0,0,0,1,0},10,9,0},{{4,0,0,6,0,1,0,0,1,0},10,9,0}
        };
        for(unsigned i=0;i<sizeof(fields)/sizeof(fields[0]);++i) {
            unsigned char value[16];memcpy(value,fields[i].path,sizeof(value));value[fields[i].branch]=1u;
            if(!mpp_pair_paths(d,fields[i].path,value,fields[i].length,fields[i].schema)) return FALSE;
        }
    } else if(d->layout.selected_tab==MPP_CONTENT) {
        /* The dynamic category's public name/count are slots1/3 of the
         * same header row. Hidden category descendants remain unread. */
        unsigned char label[]={2,0,0,2,0,0,0,0,0,1,1},value[sizeof(label)];
        for(unsigned i=0;i<256u;++i) {
            label[7]=(unsigned char)i;memcpy(value,label,sizeof(value));value[10]=3u;
            if(!mpp_pair_paths(d,label,value,(unsigned)sizeof(label),2u)) return FALSE;
        }
        if(!mpp_pair_content_entries(d)) return FALSE;
    }
    /* Restore preorder for pairs whose two empty TEXT were omitted by visit.
     * Fragments of unrelated long TEXT retain their offset/order. */
    for(unsigned i=1;i<d->count;++i) {
        MpCountryPanelItem item=d->item[i];unsigned key=item.node,j=i;
        if(item.label_node_plus1 && item.label_node_plus1-1u<key) key=item.label_node_plus1-1u;
        while(j) {
            const MpCountryPanelItem *before=&d->item[j-1u];unsigned prior=before->node;
            if(before->label_node_plus1 && before->label_node_plus1-1u<prior) prior=before->label_node_plus1-1u;
            if(prior<=key) break;
            d->item[j]=*before;--j;
        }
        d->item[j]=item;
    }
    return TRUE;
}
static const WCHAR mpp_diplomacy_notice[]=L"Brak rozpoznanych pozycji Dyplomacji w tej zakładce.";
static BOOL mpp_add_page_notice(MpCountryPanelDocument *d) {
    if(d->layout.selected_tab!=MPP_DIPLOMACY || d->count!=d->header_count) return TRUE;
    static const unsigned char path[]={5};unsigned node=mpp_path_node(d,path,1u),index=d->count;
    if(node>=d->node_count || d->node[node].identity.widget!=d->layout.page[MPP_DIPLOMACY].widget ||
       !mpp_append_text(d,node,mpp_diplomacy_notice,TRUE) || d->count!=index+1u) return FALSE;
    d->item[index].page_notice=TRUE;return TRUE;
}
static BOOL mpp_document_sample(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelDocument *out) {
    MpCountryPanelLayout after={0};BOOL empty=FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mpp_panel_layout(doc,source,&out->layout)) return FALSE;
    for(unsigned i=0;i<MPP_TAB_COUNT;++i) {
        WCHAR text[MPP_TEXT_CAPACITY]={0};
        BOOL ok=mpp_text_read(out->layout.tab[i].caption,text,&empty) && !empty &&
            mpp_plain_public_text(text,MPP_TEXT_CAPACITY) && wcslen(text)<256u;
        if(ok) wcscpy(out->tab_caption[i],text);
        SecureZeroMemory(text,sizeof(text));if(!ok) return FALSE;
    }
    if(!mpp_visit(out,&out->layout.header,UINT32_MAX,0u,TRUE)) return FALSE;
    out->header_count=out->count;
    if(!mpp_visit(out,&out->layout.page[out->layout.selected_tab],UINT32_MAX,0u,FALSE) ||
       !mpd_append(out,doc->vars.model) || !mpp_pair_document(out) || !mpp_add_page_notice(out) ||
       !mpp_panel_layout(doc,source,&after) || memcmp(&out->layout,&after,sizeof(after))) return FALSE;
    out->loaded=TRUE;return TRUE;
}
static BOOL mpp_panel_document_pair(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelDocument *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    MpCountryPanelDocument *samples=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*samples));
    if(!samples) return FALSE;
    BOOL ok=mpp_document_sample(doc,source,&samples[0]) && mpp_document_sample(doc,source,&samples[1]) &&
        !memcmp(&samples[0],&samples[1],sizeof(*samples));
    if(ok) *out=samples[0];
    SecureZeroMemory(samples,2u*sizeof(*samples));HeapFree(GetProcessHeap(),0,samples);return ok;
}
/* Each arrow checks only its cached ancestry and one slot in each ancestor;
 * it does not traverse the panel or reread unrelated TEXT/model payloads. */
static BOOL mpp_node_path_current(const MpCountryPanelDocument *d,unsigned node) {
    if(!d || !d->loaded || d->count>MPP_TEXT_LIMIT || d->node_count>MPP_NODE_LIMIT) return FALSE;
    unsigned steps=0;
    while(node!=UINT32_MAX && steps++<MPP_DEPTH_LIMIT) {
        if(node>=d->node_count) return FALSE;
        const MpCountryPanelCachedNode *cached=&d->node[node];MpCountryPanelNode now={0};uintptr_t child=0;
        if(!mpp_node_read(cached->identity.widget,cached->identity.parent,cached->identity.context,cached->identity.slot,&now) ||
           memcmp(&now,&cached->identity,sizeof(now)) || !mpp_node_visible(&now)) return FALSE;
        if(cached->parent_node!=UINT32_MAX) {
            if(cached->parent_node>=d->node_count) return FALSE;
            const MpCountryPanelNode *parent=&d->node[cached->parent_node].identity;
            if(now.slot>=parent->count || !read_exact(parent->array+(uintptr_t)now.slot*8u,&child,8) || child!=now.widget) return FALSE;
        } else if(now.widget!=d->layout.header.widget && now.widget!=d->layout.page[d->layout.selected_tab].widget) return FALSE;
        node=cached->parent_node;
    }
    return node==UINT32_MAX;
}
static BOOL mpp_item_path_current(const MpCountryPanelDocument *d,unsigned index) {
    if(!d || index>=d->count || !mpp_node_path_current(d,d->item[index].node)) return FALSE;
    return !d->item[index].label_node_plus1 || mpp_node_path_current(d,d->item[index].label_node_plus1-1u);
}
static BOOL mpp_pair_caption_current(const MpCountryPanelDocument *d,const MpCountryPanelItem *item,
                                     WCHAR *out,unsigned capacity) {
    WCHAR text[MPP_TEXT_CAPACITY]={0};BOOL empty=FALSE,ok=FALSE;
    if(!d || !item || !out || capacity<96u) return FALSE;
    out[0]=0;
    if(!item->label_node_plus1) {
        if(item->offset) return !item->label[0];
        mpp_item_label(d,item->node,out);return !wcscmp(out,item->label);
    }
    unsigned node=item->label_node_plus1-1u;
    if(node<d->node_count && mpp_node_path_current(d,node) &&
       mpp_text_read(d->node[node].identity.widget,text,&empty) && !empty &&
       mpp_plain_public_text(text,MPP_TEXT_CAPACITY) && wcslen(text)<96u &&
       !wcscmp(text,item->label) && mpp_node_path_current(d,node)) {wcscpy(out,text);ok=TRUE;}
    SecureZeroMemory(text,sizeof(text));return ok;
}
static BOOL mpp_panel_item_sample(const MapDocument *doc,const MpCountrySource *source,
                                  const MpCountryPanelDocument *d,unsigned index,WCHAR *out,unsigned capacity) {
    MpCountryPanelLayout current={0},after={0};WCHAR text[MPP_TEXT_CAPACITY]={0},label[96]={0};BOOL empty=FALSE,ok=FALSE;
    if(!out || capacity<2u) return FALSE;
    out[0]=0;
    if(!d || !d->loaded || index>=d->count || !d->item[index].readable ||
       !mpp_panel_layout(doc,source,&current) || memcmp(&current,&d->layout,sizeof(current)) ||
       !mpp_item_path_current(d,index)) goto done;
    if(d->item[index].page_notice) {
        const MpCountryPanelItem *notice=&d->item[index];
        if(current.selected_tab!=MPP_DIPLOMACY || index!=d->header_count || d->count!=index+1u ||
           notice->offset || notice->label_node_plus1 || notice->label[0] ||
           wcscmp(notice->text,mpp_diplomacy_notice) ||
           d->node[notice->node].identity.widget!=current.page[MPP_DIPLOMACY].widget ||
           wcslen(mpp_diplomacy_notice)>=capacity || !mpp_item_path_current(d,index) ||
           !mpp_panel_layout(doc,source,&after) || memcmp(&current,&after,sizeof(current))) goto done;
        wcscpy(out,mpp_diplomacy_notice);ok=TRUE;goto done;
    }
    if(d->item[index].diplomacy_owner) {
        const MpdItemProof *owner=&d->item[index].diplomacy;
        if(doc->vars.model!=owner->lobby || !mpd_item_current(d,index) || !mpd_label(owner,label,96u) ||
           wcscmp(label,d->item[index].label) || !mpp_panel_layout(doc,source,&after) ||
           memcmp(&current,&after,sizeof(current)))goto done;
        int n=swprintf(out,capacity,L"%ls. Alt+T odczytuje podpowiedź.",label);
        ok=n>0 && (unsigned)n<capacity;goto done;
    }
    if(!mpp_text_read(d->node[d->item[index].node].identity.widget,text,&empty) || empty ||
       !mpp_plain_public_text(text,MPP_TEXT_CAPACITY) || wcscmp(text,d->item[index].text) ||
       !mpp_pair_caption_current(d,&d->item[index],label,96u) ||
       !mpp_item_path_current(d,index) ||
       !mpp_panel_layout(doc,source,&after) || memcmp(&current,&after,sizeof(current))) goto done;
    const MpCountryPanelItem *item=&d->item[index];unsigned total=(unsigned)wcslen(text);
    if(item->offset>total || item->length>total-item->offset || !item->length || item->length>MPP_SPEECH_FRAGMENT) goto done;
    text[item->offset+item->length]=0;
    if(item->label[0]) {
        int written=swprintf(out,capacity,L"%ls: %ls",item->label,text+item->offset);
        ok=written>0 && (unsigned)written<capacity;
    } else if(item->length<capacity) {wcscpy(out,text+item->offset);ok=TRUE;}
done:SecureZeroMemory(text,sizeof(text));if(!ok) out[0]=0;return ok;
}
static BOOL mpp_panel_tab_sample(const MapDocument *doc,const MpCountrySource *source,
                                 const MpCountryPanelDocument *d,unsigned tab,WCHAR *out,unsigned capacity) {
    MpCountryPanelLayout current={0},after={0};WCHAR text[MPP_TEXT_CAPACITY]={0};BOOL empty=FALSE,ok=FALSE;
    if(!out || capacity<2u) return FALSE;
    out[0]=0;
    if(!d || !d->loaded || tab>=MPP_TAB_COUNT ||
       !mpp_panel_layout(doc,source,&current) || memcmp(&current,&d->layout,sizeof(current)) ||
       !mpp_text_read(current.tab[tab].caption,text,&empty) || empty ||
       !mpp_plain_public_text(text,MPP_TEXT_CAPACITY) || wcscmp(text,d->tab_caption[tab]) || wcslen(text)>=capacity ||
       !mpp_panel_layout(doc,source,&after) || memcmp(&current,&after,sizeof(current))) goto done;
    wcscpy(out,text);ok=TRUE;
done:SecureZeroMemory(text,sizeof(text));if(!ok) out[0]=0;return ok;
}
#include "map_country_panel_read_scope.inc"
#endif
