#ifndef EU5ACCESS_MAP_RULES_CONTENT
#define EU5ACCESS_MAP_RULES_CONTENT
/* Pure RPM of the supplied Rules window and its GuiGameRule datamodel.
 * Paths/types are the game_rules.gui prefab, measured29588 on20261014.
 * GetSettings: controller+58 vector16. Each supplied row must point to its
 * exact member {GameRule*, GameRuleSetting*}; no guessed/localized rule list.
 * Only the active page and its public TEXT are read. Preset editors excluded. */
#define MRC_RULE_LIMIT 128u
#define MRC_CHOICE_LIMIT 128u
#define MRC_TEXT_LIMIT 4096u
#include "tooltip_document.h"
#include "map_rules_page.inc"
typedef struct MrcRoot {
    MgrView view;
    MrcPageState selected;
    MgrNode body[4],tabs_holder,tabs_row,tab[3],tab_label_row[3],tab_text[3],page[3],inside,list;
    LoadGameVector model;
    uint32_t rule_type;
    unsigned page_index;
    WCHAR tab_caption[3][256];
    BOOL loaded;
} MrcRoot;
typedef struct MrcItem {
    uintptr_t model,rule,setting,record,data;
    LoadGameVector records,choices;
    uintptr_t choice[MRC_CHOICE_LIMIT];
    MgrNode path[17],description;
    unsigned index,position,path_count,choice_index;
    WCHAR name[256],value[256],details[MRC_TEXT_LIMIT];
    BOOL loaded;
} MrcItem;
typedef struct MrcDocument {
    MrcRoot root;
    MrcItem item[MRC_RULE_LIMIT];
    unsigned count;
    BOOL loaded;
} MrcDocument;
static unsigned mrc_failure_stage;
static BOOL mrc_node(uintptr_t at,uintptr_t context,MgrNode *out) {
    if(!mgr_node(at,context,out))return FALSE;
    out->flags&=0xFFFFFu; /* Same public flag width as the other GUI readers. */
    return TRUE;
}
static BOOL mrc_child(const MgrNode *parent,unsigned slot,unsigned vtable,unsigned count,
                       BOOL active,MgrNode *out) {
    uintptr_t at=0,again=0;MgrNode first={0},second={0};
    if(!parent || slot>=parent->count || !read_exact(parent->children+(uintptr_t)slot*8u,&at,8) ||
       !mrc_node(at,parent->context,&first) || first.parent!=parent->widget ||
       first.vtable!=(uintptr_t)GetModuleHandleW(NULL)+vtable || first.count!=count ||
       (active && (first.flags&0x18u)) || !read_exact(parent->children+(uintptr_t)slot*8u,&again,8) || again!=at ||
       !mrc_node(at,parent->context,&second) || memcmp(&first,&second,sizeof(first)))return FALSE;
    *out=first;return TRUE;
}
static BOOL mrc_plain(WCHAR *text,unsigned capacity) {
    if(!text || capacity<2u || capacity>MRC_TEXT_LIMIT)return FALSE;
    TtDocument *parsed=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*parsed));if(!parsed){text[0]=0;return FALSE;}
    /* Proven public GameRule TEXT only. Link grammar preserves visible
     * captions; no tooltip target is resolved or made executable here. */
    BOOL valid=tt_document_parse(parsed,text,capacity)==TT_OK && parsed->text_length<capacity;
    if(valid)wmemcpy(text,parsed->text,parsed->text_length+1u);else text[0]=0;
    SecureZeroMemory(parsed,sizeof(*parsed));HeapFree(GetProcessHeap(),0,parsed);return valid;
}
static BOOL mrc_text_mode(uintptr_t widget,WCHAR *out,unsigned capacity,BOOL allow_empty) {
    WCHAR first[MRC_TEXT_LIMIT]={0},second[MRC_TEXT_LIMIT]={0};BOOL a=FALSE,b=FALSE;
    if(!out || capacity<2u)return FALSE;out[0]=0;
    BOOL okay=mpp_text_read(widget,first,&a) && (a?allow_empty && !first[0]:mrc_plain(first,MRC_TEXT_LIMIT)) &&
        mpp_text_read(widget,second,&b) && a==b && (b?allow_empty && !second[0]:mrc_plain(second,MRC_TEXT_LIMIT)) &&
        !wcscmp(first,second) && wcslen(first)<capacity;
    if(okay)wcscpy(out,first);SecureZeroMemory(first,sizeof(first));SecureZeroMemory(second,sizeof(second));return okay;
}
static BOOL mrc_text(uintptr_t widget,WCHAR *out,unsigned capacity) {return mrc_text_mode(widget,out,capacity,FALSE);}
static BOOL mrc_root_sample(const MapDocument *doc,MrcRoot *out) {
    MrcRoot r={0};MgrNode window={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    mrc_failure_stage=1u;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || !mgr_view_snapshot(doc,&r.view) || r.view.state!=MGR_OPEN ||
       !read_exact(base+0x842636Cu,&r.rule_type,4) || !r.rule_type || r.rule_type==UINT32_MAX ||
       !ld_vector(r.view.controller+0x58u,MRC_RULE_LIMIT,16u,&r.model) || r.model.count<=0 ||
       !mrc_node(r.view.window,r.view.context,&window))return FALSE;
    mrc_failure_stage=2u;
    if(!mrc_child(&window,0u,0x630FE00u,2u,TRUE,&r.body[0]) ||
       !mrc_child(&r.body[0],1u,0x630FE00u,2u,TRUE,&r.body[1]) ||
       !mrc_child(&r.body[1],1u,0x6315CE8u,3u,TRUE,&r.body[2]) ||
       !mrc_child(&r.body[2],0u,0x630FE00u,5u,TRUE,&r.body[3]) ||
       !mrc_child(&r.body[3],1u,0x6315CE8u,1u,TRUE,&r.tabs_holder) ||
       !mrc_child(&r.tabs_holder,0u,TESTER_ROW_VTABLE_RVA,3u,TRUE,&r.tabs_row))return FALSE;
    unsigned active=0;
    for(unsigned i=0;i<3u;++i) {
        mrc_failure_stage=3u+i;
        if(!mrc_child(&r.tabs_row,i,BUTTON_VTABLE_RVA,3u,TRUE,&r.tab[i]))return FALSE;
        mrc_failure_stage=30u+i;
        if(!mrc_child(&r.tab[i],0u,TESTER_ROW_VTABLE_RVA,1u,TRUE,&r.tab_label_row[i]) ||
           !mrc_child(&r.tab_label_row[i],0u,TEXT_VTABLE_RVA,0u,TRUE,&r.tab_text[i]))return FALSE;
        mrc_failure_stage=40u+i;
        if(!mrc_text(r.tab_text[i].widget,r.tab_caption[i],256u))return FALSE;
        mrc_failure_stage=50u+i;
        if(!mrc_child(&r.body[3],2u+i,0x6319C88u,4u,FALSE,&r.page[i]))return FALSE;
        unsigned hidden=r.page[i].flags&0x18u;
        if(hidden==0u){r.page_index=i;++active;}
        else if(hidden!=0x18u)return FALSE;
    }
    mrc_failure_stage=6u;
    if(active!=1u || !mrc_page_sample(&r.selected) || r.selected.page!=r.page_index ||
       !mrc_child(&r.page[r.page_index],0u,0x6315CE8u,1u,TRUE,&r.inside) ||
       !mrc_child(&r.inside,0u,0x630FE00u,(unsigned)r.model.count,TRUE,&r.list))return FALSE;
    LoadGameVector after={0};
    if(!ld_vector(r.view.controller+0x58u,MRC_RULE_LIMIT,16u,&after) || memcmp(&r.model,&after,sizeof(after)))return FALSE;
    r.loaded=TRUE;*out=r;mrc_failure_stage=0u;return TRUE;
}
static BOOL mrc_root_identity(const MrcRoot *a,const MrcRoot *b) {
    return a && b && a->loaded && b->loaded && mgr_view_same_identity(&a->view,&b->view) &&
        a->rule_type==b->rule_type && a->model.count==b->model.count;
}
static BOOL mrc_supplied(const MrcRoot *root,uintptr_t row,uintptr_t member,MrcItem *out) {
    LoadGameVector after={0};uintptr_t data=0,value=0;unsigned matches=0;
    if(!read_exact(row+0xE8u,&out->data,8) || !ld_pointer(out->data) ||
       !ld_vector(out->data+0x90u,32u,64u,&out->records))return FALSE;
    for(int32_t i=0;i<out->records.count;++i) {
        uintptr_t at=out->records.array+(uintptr_t)(unsigned)i*64u;uint32_t type=0;unsigned char tag=0,final=0;
        if(!read_exact(at+0x38u,&type,4))return FALSE;if(type!=root->rule_type)continue;
        if(++matches!=1u || !read_exact(at+0x30u,&tag,1) || tag!=1u ||
           !read_exact(at+0x3Cu,&final,1) || final!=1u || !read_exact(at,&value,8) || value!=member)return FALSE;
        out->record=at;
    }
    return matches==1u && read_exact(row+0xE8u,&data,8) && data==out->data &&
        ld_vector(data+0x90u,32u,64u,&after) && !memcmp(&out->records,&after,sizeof(after));
}
static BOOL mrc_item_sample(const MrcRoot *root,unsigned index,MrcItem *out) {
    MrcItem item={0};uintptr_t before[2]={0},after[2]={0};
    static const unsigned slot[]={0u,0u,0u,0u,0u,2u,0u};
    static const unsigned vt[]={0x630FE00u,0x6315CE8u,0x630FE00u,0x6315CE8u,0x630FE00u,0x6315CE8u,TESTER_ROW_VTABLE_RVA};
    static const unsigned count[]={1u,2u,2u,1u,3u,2u,3u};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));mrc_failure_stage=10u;
    if(!root || !root->loaded || index>=(unsigned)root->model.count ||
       !mrc_child(&root->list,index,0x6315CE8u,1u,TRUE,&item.path[0]))return FALSE;
    item.model=root->model.array+(uintptr_t)index*16u;item.index=index;
    if(!mrc_supplied(root,item.path[0].widget,item.model,&item) || !read_exact(item.model,before,sizeof(before)) ||
       !ld_pointer(before[0]) || !ld_pointer(before[1]))return FALSE;
    item.rule=before[0];item.setting=before[1];
    if(!ld_vector(item.rule+0x30u,MRC_CHOICE_LIMIT,8u,&item.choices) || item.choices.count<=0 ||
       !read_exact(item.choices.array,item.choice,(SIZE_T)item.choices.count*8u))return FALSE;
    unsigned selected=0;
    for(unsigned i=0;i<(unsigned)item.choices.count;++i) {
        if(!ld_pointer(item.choice[i]))return FALSE;
        for(unsigned j=0;j<i;++j)if(item.choice[i]==item.choice[j])return FALSE;
        if(item.choice[i]==item.setting){item.choice_index=i;++selected;}
    }
    if(selected!=1u)return FALSE;
    for(unsigned i=0;i<7u;++i) {
        mrc_failure_stage=11u+i;
        if(!mrc_child(&item.path[i],slot[i],vt[i],count[i],TRUE,&item.path[i+1u]))return FALSE;
    }
    /* Shared prefab: title/header and selected option, separate description. */
    if(!mrc_child(&item.path[5],0u,TEXT_VTABLE_RVA,0u,TRUE,&item.path[8]) ||
       !mrc_child(&item.path[7],0u,BUTTON_VTABLE_RVA,0u,TRUE,&item.path[9]) ||
       !mrc_child(&item.path[7],1u,TEXT_VTABLE_RVA,0u,TRUE,&item.path[10]) ||
       !mrc_child(&item.path[7],2u,BUTTON_VTABLE_RVA,0u,TRUE,&item.path[11]))return FALSE;
    MgrNode description_box={0};
    if(!mrc_child(&item.path[3],1u,0x6315CE8u,1u,TRUE,&description_box) ||
       !mrc_child(&description_box,0u,TEXT_VTABLE_RVA,0u,TRUE,&item.description) ||
       !mrc_text(item.path[8].widget,item.name,256u) || !mrc_text(item.path[10].widget,item.value,256u) ||
       !mrc_text_mode(item.description.widget,item.details,MRC_TEXT_LIMIT,TRUE) ||
       !read_exact(item.model,after,sizeof(after)) || memcmp(before,after,sizeof(after)))return FALSE;
    LoadGameVector choices={0};uintptr_t pointers[MRC_CHOICE_LIMIT]={0};
    if(!ld_vector(item.rule+0x30u,MRC_CHOICE_LIMIT,8u,&choices) || memcmp(&choices,&item.choices,sizeof(choices)) ||
       !read_exact(choices.array,pointers,(SIZE_T)choices.count*8u) ||
       memcmp(pointers,item.choice,(SIZE_T)choices.count*8u))return FALSE;
    item.path_count=12u;item.loaded=TRUE;*out=item;mrc_failure_stage=0u;return TRUE;
}
static BOOL mrc_item_current(const MrcRoot *root,const MrcItem *expected,MrcItem *out) {
    MrcItem first={0},second={0};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!expected || !expected->loaded || !mrc_item_sample(root,expected->index,&first) ||
       !mrc_item_sample(root,expected->index,&second) || memcmp(&first,&second,sizeof(first)) ||
       first.rule!=expected->rule || first.model!=expected->model ||
       first.path[0].widget!=expected->path[0].widget)return FALSE;
    first.position=expected->position;*out=first;return TRUE;
}
static BOOL mrc_document_sample(const MapDocument *map,MrcDocument *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!mrc_root_sample(map,&out->root))return FALSE;
    for(unsigned i=0;i<(unsigned)out->root.model.count;++i) {
        MgrNode row={0};
        if(!mrc_child(&out->root.list,i,0x6315CE8u,1u,FALSE,&row))return FALSE;
        unsigned hidden=row.flags&0x18u;
        if(hidden==0x18u)continue;if(hidden)return FALSE;
        if(out->count==MRC_RULE_LIMIT || !mrc_item_sample(&out->root,i,&out->item[out->count]))return FALSE;
        out->item[out->count].position=out->count;++out->count;
    }
    MrcRoot after={0};
    if(!mrc_root_sample(map,&after) || !mrc_root_identity(&out->root,&after) ||
       out->root.page_index!=after.page_index || out->root.list.widget!=after.list.widget ||
       memcmp(&out->root.model,&after.model,sizeof(after.model)))return FALSE;
    out->loaded=TRUE;return TRUE;
}
static BOOL mrc_snapshot(const MapDocument *map,MrcDocument *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    MrcDocument *sample=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*sample));if(!sample)return FALSE;
    BOOL okay=mrc_document_sample(map,&sample[0]) && mrc_document_sample(map,&sample[1]);
    if(okay) {
        sample[0].root.view.frame=sample[1].root.view.frame;
        /* Only public20-bit widget flags are semantic; frame counters are not. */
        okay=!memcmp(&sample[0],&sample[1],sizeof(*sample));
    }
    if(okay)*out=sample[1];SecureZeroMemory(sample,2u*sizeof(*sample));HeapFree(GetProcessHeap(),0,sample);return okay;
}
#include "map_rules_panel.inc"
#endif
