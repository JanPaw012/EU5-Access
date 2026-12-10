/* Actual presentation helper with synthetic reader/binder/transport services.
 * No EU5, RPM, native callbacks, keyboard hooks, tooltip or link activation. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define MAX_TESTER_SPEECH 2048u
#define MPP_NODE_LIMIT 32u
#define MPP_TEXT_LIMIT 8u
#define MPP_DEPTH_LIMIT 32u
#define MPP_TEXT_CAPACITY 256u
#define MPP_SPEECH_FRAGMENT 1800u
#define MCC_CATEGORY_LIMIT 64u
#define MCC_PUBLIC_NAME_LIMIT 64u
#define TEXT_VTABLE_RVA 0x100u
#define TESTER_ROW_VTABLE_RVA 0x200u
#define UBER_WIDGET_VTABLE_RVA 0x300u
enum {MPP_CONTENT=3,INPUT_MODE_MAP_CONTENT=9};
enum {NAV_PREVIOUS=-1,NAV_NEXT=1,NAV_FIRST=-2,NAV_LAST=2,NAV_ACTIVATE=3,NAV_BACK=4,
      NAV_RIGHT=5,NAV_LEFT=6,NAV_AREA_NEXT=8,NAV_AREA_PREV=9};
enum {ACT_STATE_REJECTED=2,ACT_FAULT=6,ACT_MAP_CONTENT_CATEGORY=17};
typedef struct Speech {unsigned unused;}Speech;
typedef struct MapDocument {uint32_t fullref;BOOL loaded;}MapDocument;
typedef struct MpCountrySource {uint32_t fullref;BOOL loaded;}MpCountrySource;
typedef struct MpCountryPanelNode {uintptr_t widget,vtable;unsigned slot,count;}MpCountryPanelNode;
typedef struct MpCountryPanelCachedNode {MpCountryPanelNode identity;unsigned parent_node;}MpCountryPanelCachedNode;
typedef struct MpCountryPanelItem {
    unsigned node,offset,length,label_node_plus1;BOOL page_notice,readable;WCHAR label[96],text[128];
}MpCountryPanelItem;
typedef struct MpCountryPanelLayout {
    uintptr_t country,provider;uint32_t fullref;unsigned selected_tab;BOOL visible[5];
}MpCountryPanelLayout;
typedef struct MpCountryPanelDocument {
    MpCountryPanelLayout layout;
    MpCountryPanelCachedNode node[MPP_NODE_LIMIT];MpCountryPanelItem item[MPP_TEXT_LIMIT];
    unsigned count,node_count;BOOL loaded;
}MpCountryPanelDocument;
typedef struct MpContentCategoryBinding {
    MpCountryPanelLayout panel;
    uintptr_t category_owner;struct{uintptr_t category;}model;
    unsigned stamp,item_index,button_node,label_node,count_node;
}MpContentCategoryBinding;
typedef struct MpContentCategoryChildBinding {uintptr_t owner,item;unsigned stamp;}MpContentCategoryChildBinding;
typedef struct MccExpansionStamp {unsigned stamp;BOOL expanded;}MccExpansionStamp;
static MapDocument doc;
static MpCountrySource source;
static MpCountryPanelDocument panel;
static Speech speech;
static DWORD ticks,last_input_tick,admitted_tick;
static unsigned checks,gate_mode,posts,text_calls,child_calls,result_calls,binding_epoch,child_epoch,snapshot_index_bias,speech_calls;
static unsigned admission_calls,cancel_calls,consume_calls,request_calls,path_calls,service_order,admission_order,first_path_order,bad_intent_calls;
static unsigned binding_calls,expansion_calls,expansion_epoch,read_mutation,seed_calls;
static WCHAR public_value[MPP_NODE_LIMIT][128],public_label[MPP_NODE_LIMIT][96];
static char public_raw_name[64];
static ULONG_PTR posted_serial;
static ULONG_PTR active_intent,intent_serial;
static uint32_t posted_fullref;
static BOOL focused,path_ok,proof_ok,state_ok,child_ok,text_ok,request_ok,result_ok,actual_expanded,posted_desired;
static BOOL mutate_on_text;
static BOOL speech_ok;
static BOOL admission_ok,heap_fail;
static int input;
static WCHAR spoken[2048];
static MpContentCategoryBinding posted_binding;
static const uintptr_t fixture_base=0x100000u;
#define GetTickCount() ticks
#define GetModuleHandleW(name) ((HMODULE)fixture_base)
static BOOL own_window_foreground(void){return focused;}
static void gate_input(BOOL ready){gate_mode=ready?1u:0u;if(!ready)input=0;}
static void gate_input_mode(BOOL ready,unsigned mode){gate_mode=ready?mode:0u;if(!ready)input=0;}
static int take_input(void){int action=input;input=0;return action;}
static BOOL ca_say(Speech *s,const WCHAR *text){(void)s;++speech_calls;if(!speech_ok)return FALSE;wcscpy(spoken,text);return TRUE;}
static LPVOID fixture_heap_alloc(HANDLE heap,DWORD flags,SIZE_T size){return heap_fail?NULL:HeapAlloc(heap,flags,size);}
#define HeapAlloc fixture_heap_alloc
static BOOL mpp_path_slots(const MpCountryPanelDocument *p,unsigned node,const unsigned char *path,unsigned count){
    for(unsigned i=count;i;--i){if(node>=p->node_count || p->node[node].identity.slot!=path[i-1u])return FALSE;node=p->node[node].parent_node;}
    return node==UINT32_MAX;
}
static BOOL mpp_item_path_current(const MpCountryPanelDocument *p,unsigned item){
    ++path_calls;unsigned order=++service_order;if(!first_path_order)first_path_order=order;
    return path_ok && p && p->loaded && item<p->count;
}
static BOOL mcc_admit_input(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,
                            unsigned position,int action,DWORD physical_tick,ULONG_PTR *intent){
    ++admission_calls;admission_order=++service_order;first_path_order=0;*intent=0;admitted_tick=physical_tick;
    if(!admission_ok || !focused || active_intent || !d->loaded || !s->loaded || !p->loaded ||
       d->fullref!=s->fullref || d->fullref!=p->layout.fullref || position>=p->count || !p->item[position].readable ||
       (action!=NAV_ACTIVATE && action!=NAV_RIGHT && action!=NAV_LEFT) || (DWORD)(ticks-physical_tick)>=300u)return FALSE;
    active_intent=++intent_serial;*intent=active_intent;return TRUE;
}
static void mcc_cancel_input(ULONG_PTR intent){
    if(!intent || intent!=active_intent){++bad_intent_calls;return;}
    ++cancel_calls;active_intent=0;
}
static BOOL mcc_button_binding_sample(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,
                                      unsigned item,MpContentCategoryBinding *out){
    ZeroMemory(out,sizeof(*out));
    if(!proof_ok || !path_ok || !d->loaded || !s->loaded || d->fullref!=s->fullref || d->fullref!=p->layout.fullref ||
       item>=p->count || p->item[item].node!=11u || !p->item[item].readable)return FALSE;
    out->category_owner=p->node[7].identity.widget;out->model.category=0x500000u;out->stamp=binding_epoch;
    out->panel=p->layout;
    out->item_index=item+snapshot_index_bias;out->button_node=8u+snapshot_index_bias;
    out->label_node=10u+snapshot_index_bias;out->count_node=11u+snapshot_index_bias;return TRUE;
}
static BOOL mcc_button_binding_seed(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,
                                    unsigned item,MpContentCategoryBinding *out){
    ++seed_calls;return mcc_button_binding_sample(d,s,p,item,out);
}
static BOOL mcc_binding_current(const MapDocument *d,const MpCountrySource *s,const MpContentCategoryBinding *before,
                               MpContentCategoryBinding *out){
    ++binding_calls;ZeroMemory(out,sizeof(*out));
    if(!proof_ok || !d->loaded || !s->loaded || d->fullref!=s->fullref || before->stamp!=binding_epoch ||
       d->fullref!=panel.layout.fullref || memcmp(&before->panel,&panel.layout,sizeof(panel.layout)))return FALSE;
    *out=*before;return TRUE;
}
static BOOL mcc_binding_matches(const MpContentCategoryBinding *a,const MpContentCategoryBinding *b){return !memcmp(a,b,sizeof(*a));}
static BOOL mcc_expansion_state(const MapDocument *d,const MpCountrySource *s,const MpContentCategoryBinding *b,BOOL *expanded){
    *expanded=FALSE;if(!state_ok || !proof_ok || !d->loaded || !s->loaded || d->fullref!=s->fullref || b->stamp!=binding_epoch)return FALSE;
    *expanded=actual_expanded;return TRUE;
}
static BOOL mcc_child_binding_sample(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,
                                    unsigned item,const MpContentCategoryBinding *b,MpContentCategoryChildBinding *out){
    ++child_calls;ZeroMemory(out,sizeof(*out));
    if(!child_ok || !proof_ok || !actual_expanded || !d->loaded || !s->loaded || d->fullref!=s->fullref ||
       item>=p->count || p->item[item].node!=16u || !p->item[item].readable || b->stamp!=binding_epoch)return FALSE;
    out->owner=b->category_owner;out->item=0x600000u;out->stamp=child_epoch;return TRUE;
}
static BOOL mcc_expansion_sample(const MapDocument *d,const MpContentCategoryBinding *b,MccExpansionStamp *out,
                                 char *raw_name,char *repeat){
    ++expansion_calls;ZeroMemory(out,sizeof(*out));
    if(!state_ok || !proof_ok || !d->loaded || d->fullref!=panel.layout.fullref || b->stamp!=binding_epoch)return FALSE;
    out->stamp=expansion_epoch;out->expanded=actual_expanded;strcpy(raw_name,public_raw_name);strcpy(repeat,raw_name);return TRUE;
}
static BOOL mcc_child_identity_sample(const MapDocument *d,const MpCountryPanelDocument *p,unsigned item,
                                      const MpContentCategoryBinding *b,MpContentCategoryChildBinding *out){
    return mcc_child_binding_sample(d,&source,p,item,b,out);
}
static BOOL mpp_text_read(uintptr_t widget,WCHAR out[MPP_TEXT_CAPACITY],BOOL *empty){
    ++text_calls;out[0]=0;*empty=FALSE;
    if(!text_ok || !path_ok)return FALSE;
    unsigned item=UINT32_MAX;
    for(unsigned i=0;i<panel.count;++i)if(panel.node[panel.item[i].node].identity.widget==widget){item=i;break;}
    if(item==UINT32_MAX)return FALSE;
    wcscpy(out,public_value[panel.item[item].node]);*empty=!out[0];
    if(mutate_on_text)++child_epoch;
    switch(read_mutation){
    case 1:++binding_epoch;break;case 2:actual_expanded=!actual_expanded;break;
    case 3:++doc.fullref;break;case 4:++source.fullref;break;case 5:++panel.layout.country;break;
    case 6:++panel.layout.provider;break;case 7:++panel.layout.fullref;break;
    case 8:panel.layout.visible[MPP_CONTENT]=FALSE;break;case 9:++expansion_epoch;break;
    case 10:strcpy(public_raw_name,"Monarchia");break;case 11:wcscpy(public_label[panel.item[item].node],L"Zmieniona nazwa");break;
    case 12:path_ok=FALSE;break;default:break;
    }
    return TRUE;
}
static BOOL mpp_plain_public_text(WCHAR *text,unsigned capacity){return capacity && text && text[0];}
static BOOL mpp_pair_caption_current(const MpCountryPanelDocument *p,const MpCountryPanelItem *item,
                                     WCHAR *out,unsigned capacity){
    unsigned index=(unsigned)(item-p->item);out[0]=0;
    if(!path_ok || index>=p->count || item->node>=MPP_NODE_LIMIT || capacity<96u || wcscmp(public_label[item->node],item->label))return FALSE;
    wcscpy(out,public_label[item->node]);return TRUE;
}
static BOOL mpp_panel_item_current(const MapDocument *d,const MpCountrySource *s,const MpCountryPanelDocument *p,
                                  unsigned item,WCHAR *out,unsigned capacity){
    ++text_calls;if(!text_ok || !path_ok || !d->loaded || !s->loaded || d->fullref!=s->fullref ||
       d->fullref!=p->layout.fullref || item>=p->count || !p->item[item].readable){out[0]=0;return FALSE;}
    int n=p->item[item].label[0]?swprintf(out,capacity,L"%ls: %ls",p->item[item].label,p->item[item].text):
        swprintf(out,capacity,L"%ls",p->item[item].text);
    if(mutate_on_text)++child_epoch;return n>0 && (unsigned)n<capacity;
}
static BOOL request_mcc_action(HMODULE self,const MapDocument *d,const MpCountrySource *s,
                               const MpContentCategoryBinding *b,BOOL desired,ULONG_PTR intent,ULONG_PTR *serial){
    (void)self;(void)d;(void)s;
    ++request_calls;if(!intent || intent!=active_intent){++bad_intent_calls;return FALSE;}
    ++consume_calls;active_intent=0;
    if(!request_ok || !focused)return FALSE;
    ++posts;posted_serial=100u+posts;*serial=posted_serial;posted_binding=*b;posted_desired=desired;posted_fullref=d->fullref;return TRUE;
}
static BOOL mcc_result_current(const MapDocument *d,const MpCountrySource *s,ULONG_PTR serial,BOOL *actual){
    ++result_calls;*actual=FALSE;
    if(!result_ok || !proof_ok || !state_ok || !focused || !d->loaded || !s->loaded || d->fullref!=s->fullref ||
       d->fullref!=posted_fullref || serial!=posted_serial || posted_binding.stamp!=binding_epoch)return FALSE;
    *actual=actual_expanded;return TRUE;
}
#define MCC_READ_TRANSACTION_ONLY
#include "map_content_category_binding.inc"
#undef MCC_READ_TRANSACTION_ONLY
#include "map_workspace_content.inc"
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %u %s\n",__LINE__,#x);exit(1);}}while(0)
static void node(unsigned i,unsigned parent,unsigned slot,uintptr_t vt,unsigned count){
    panel.node[i].parent_node=parent;panel.node[i].identity=(MpCountryPanelNode){0x200000u+i*0x100u,fixture_base+vt,slot,count};
}
static void make_panel(void){
    ZeroMemory(&panel,sizeof(panel));panel.loaded=TRUE;panel.layout.country=0xABC000u;panel.layout.provider=0xDEF000u;
    panel.layout.fullref=doc.fullref;panel.layout.selected_tab=MPP_CONTENT;panel.layout.visible[MPP_CONTENT]=TRUE;
    static const unsigned char path[8]={2,0,0,2,0,0,0,2};
    for(unsigned i=0;i<8u;++i)node(i,i?i-1u:UINT32_MAX,path[i],0x400u,1u);
    node(8,7,0,UBER_WIDGET_VTABLE_RVA,2);node(9,8,1,TESTER_ROW_VTABLE_RVA,6);
    node(10,9,1,TEXT_VTABLE_RVA,0);node(11,9,3,TEXT_VTABLE_RVA,0);
    node(12,7,1,0x400u,2);node(13,12,0,UBER_WIDGET_VTABLE_RVA,2);node(14,13,1,TESTER_ROW_VTABLE_RVA,2);
    node(15,14,0,TEXT_VTABLE_RVA,0);node(16,14,1,TEXT_VTABLE_RVA,0);
    node(17,UINT32_MAX,0,TEXT_VTABLE_RVA,0);node(18,UINT32_MAX,1,TEXT_VTABLE_RVA,0);panel.node_count=19;
    panel.item[0].node=17;panel.item[0].readable=TRUE;wcscpy(panel.item[0].text,L"Bizancjum");
    panel.item[1].node=11;panel.item[1].label_node_plus1=11;panel.item[1].readable=TRUE;
    wcscpy(panel.item[1].label,L"Romańska");wcscpy(panel.item[1].text,L"21");
    MpCountryPanelItem entry={0};entry.node=16;entry.label_node_plus1=16;entry.readable=TRUE;
    wcscpy(entry.label,L"Legion");wcscpy(entry.text,L"Armia");
    MpCountryPanelItem next={0};next.node=18;next.readable=TRUE;wcscpy(next.text,L"Dalsza informacja");
    if(actual_expanded){panel.item[2]=entry;panel.item[3]=next;panel.count=4;}
    else {panel.item[2]=next;panel.count=3;}
    for(unsigned i=0;i<panel.count;++i){
        panel.item[i].length=(unsigned)wcslen(panel.item[i].text);
        wcscpy(public_value[panel.item[i].node],panel.item[i].text);wcscpy(public_label[panel.item[i].node],panel.item[i].label);
    }
}
static void reset(MpWorkspaceContent *c){
    mpwc_clear(c);focused=path_ok=proof_ok=state_ok=child_ok=text_ok=request_ok=result_ok=TRUE;
    actual_expanded=posted_desired=mutate_on_text=FALSE;speech_ok=TRUE;
    admission_ok=TRUE;heap_fail=FALSE;
    ticks=last_input_tick=100u;admitted_tick=0;input=0;gate_mode=posts=text_calls=child_calls=result_calls=speech_calls=0;
    admission_calls=cancel_calls=consume_calls=request_calls=path_calls=service_order=admission_order=first_path_order=bad_intent_calls=0;
    active_intent=intent_serial=0;
    binding_epoch=child_epoch=1;snapshot_index_bias=0;posted_serial=0;posted_fullref=0;
    binding_calls=expansion_calls=read_mutation=seed_calls=0;expansion_epoch=1;strcpy(public_raw_name,"Romanska");
    ZeroMemory(&posted_binding,sizeof(posted_binding));spoken[0]=0;
    doc=(MapDocument){203,TRUE};source=(MpCountrySource){203,TRUE};make_panel();
}
static void request_open(MpWorkspaceContent *c,unsigned *position){
    CHECK(mpwc_refresh(c,&doc,&source,&panel,position));
    CHECK(mpwc_key(c,NULL,&doc,&source,&panel,position,NAV_RIGHT,&speech)==MPWC_POSTED);
    CHECK(c->pending && !c->awaiting && posts==1 && posted_desired && !gate_mode);
}
static void dispatched(MpWorkspaceContent *c){
    int result=ACT_MAP_CONTENT_CATEGORY;CHECK(mpwc_result(c,&result,&speech));
    CHECK(!result && !c->pending && c->awaiting && c->deadline==ticks+3000u);
}
static void nav_and_ack(void){
    MpWorkspaceContent c={0};unsigned position=1;WCHAR text[2048];reset(&c);
    CHECK(mpwc_refresh(&c,&doc,&source,&panel,&position));
    CHECK(mpwc_speak(&c,&doc,&source,&panel,position,text,2048u) && wcsstr(text,L"Romańska: 21") && wcsstr(text,L"zwinięte"));
    CHECK(!wcsstr(text,L"Tekst") && c.readable && !posts);
    const int navigation[]={NAV_PREVIOUS,NAV_NEXT,NAV_FIRST,NAV_LAST,NAV_AREA_NEXT,NAV_AREA_PREV,NAV_BACK};
    for(unsigned i=0;i<sizeof(navigation)/sizeof(navigation[0]);++i)
        CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,navigation[i],&speech)==MPWC_PASS && position==1 && !posts);
    request_open(&c,&position);int zero=0;CHECK(!mpwc_result(&c,&zero,&speech) && c.pending);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_HANDLED && posts==1);
    dispatched(&c);CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_WAITING && gate_mode==INPUT_MODE_MAP_CONTENT);
    CHECK(c.awaiting && !c.refresh_ready);input=NAV_ACTIVATE;
    CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_WAITING && !input && posts==1);
    actual_expanded=TRUE;CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_REFRESH && c.refresh_ready && !c.awaiting && !gate_mode);
    make_panel();MpCountryPanelItem swap=panel.item[1];panel.item[1]=panel.item[2];panel.item[2]=swap;
    snapshot_index_bias=32u; /* new snapshot indices, same physical binding */
    CHECK(mpwc_refresh(&c,&doc,&source,&panel,&position) && position==2 && !c.refresh_ready);
    CHECK(mpwc_speak(&c,&doc,&source,&panel,position,text,2048u) && wcsstr(text,L"rozwinięte"));
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_RIGHT,&speech)==MPWC_HANDLED && posts==1);
    position=1;unsigned before_text=text_calls,before_child=child_calls;
    CHECK(mpwc_speak(&c,&doc,&source,&panel,position,text,2048u) && !wcscmp(text,L"Legion: Armia"));
    CHECK(text_calls==before_text+1u && child_calls==before_child+2u); /* before/after only */
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_HANDLED && posts==1 && position==1);
    CHECK(wcsstr(spoken,L"Pozycja odczytowa"));
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_LEFT,&speech)==MPWC_HANDLED && position==2 && posts==1);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_LEFT,&speech)==MPWC_POSTED && posts==2 && !posted_desired);
    dispatched(&c);actual_expanded=FALSE;CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_REFRESH);
    make_panel();snapshot_index_bias=64u;
    CHECK(mpwc_refresh(&c,&doc,&source,&panel,&position) && position==1 && !c.refresh_ready);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_LEFT,&speech)==MPWC_HANDLED && posts==2);
    mpwc_clear(&c);
}
static void failures_and_bookmarks(void){
    MpWorkspaceContent c={0};unsigned position=1;WCHAR text[2048];
    for(unsigned kind=0;kind<5u;++kind){
        reset(&c);position=1;
        if(kind==0)proof_ok=FALSE;if(kind==1)state_ok=FALSE;if(kind==2)path_ok=FALSE;
        if(kind==3)panel.item[1].readable=FALSE;if(kind==4)focused=FALSE;
        CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_HANDLED && !posts && !c.pending);
    }
    reset(&c);position=1;request_ok=FALSE;
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_RIGHT,&speech)==MPWC_HANDLED && !posts && !c.pending);
    for(unsigned kind=0;kind<3u;++kind){
        reset(&c);position=1;request_open(&c,&position);
        int result=kind==0?ACT_STATE_REJECTED:kind==1?ACT_FAULT:99;
        CHECK(mpwc_result(&c,&result,&speech) && !result && !c.pending && !c.awaiting && !c.refresh_ready);
        CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_PASS && posts==1 && wcsstr(spoken,L"nie ponawiam"));
    }
    reset(&c);actual_expanded=TRUE;make_panel();position=2;
    CHECK(mpwc_speak(&c,&doc,&source,&panel,position,text,2048u));actual_expanded=FALSE;make_panel();
    CHECK(mpwc_refresh(&c,&doc,&source,&panel,&position) && position==1); /* vanished child -> header */
    actual_expanded=TRUE;make_panel();position=2;CHECK(mpwc_speak(&c,&doc,&source,&panel,position,text,2048u));
    ++doc.fullref;++source.fullref;make_panel();CHECK(mpwc_refresh(&c,&doc,&source,&panel,&position) && position==0);
    reset(&c);actual_expanded=TRUE;make_panel();position=2;child_ok=FALSE;
    CHECK(!mpwc_speak(&c,&doc,&source,&panel,position,text,2048u) && !text[0] && !c.readable && !posts);
    child_ok=TRUE;panel.item[2].readable=FALSE;CHECK(!mpwc_speak(&c,&doc,&source,&panel,2,text,2048u));
    CHECK(mpwc_speak(&c,&doc,&source,&panel,3,text,2048u) && !wcscmp(text,L"Dalsza informacja"));
    panel.item[2].readable=TRUE;mutate_on_text=TRUE;
    CHECK(!mpwc_speak(&c,&doc,&source,&panel,2,text,2048u) && !text[0]);mutate_on_text=FALSE;
    CHECK(mpwc_speak(&c,&doc,&source,&panel,2,text,2048u));
    CHECK(!mpwc_speak(&c,&doc,&source,&panel,2,text,3u) && !text[0]);
    panel.count=MPP_TEXT_LIMIT+1u;unsigned before_text=text_calls;
    CHECK(!mpwc_speak(&c,&doc,&source,&panel,0,text,2048u) && !text[0] && text_calls==before_text);
    CHECK(!mpwc_refresh(&c,&doc,&source,&panel,&position));make_panel();
    panel.node_count=MPP_NODE_LIMIT+1u;
    CHECK(!mpwc_speak(&c,&doc,&source,&panel,0,text,2048u) && !text[0] && text_calls==before_text);
    CHECK(!mpwc_refresh(&c,&doc,&source,&panel,&position));
    mpwc_clear(&c);
}
static void cancellation_and_deadline(void){
    MpWorkspaceContent c={0};unsigned position=1;
    for(unsigned kind=0;kind<3u;++kind){
        reset(&c);position=1;request_open(&c,&position);
        MpContentCategoryBinding *owned=c.expected;ULONG_PTR serial=c.serial;
        if(kind==0)mpwc_invalidate(&c);
        else if(kind==1){focused=FALSE;CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_WAITING);}
        else {mpwc_invalidate(&c);mpwc_invalidate(&c);}
        CHECK(c.pending && c.cancelled && !c.awaiting && c.expected==owned && c.serial==serial && posts==1);
        int result=ACT_MAP_CONTENT_CATEGORY;CHECK(mpwc_result(&c,&result,&speech) && !result && !c.pending && !c.cancelled && !c.awaiting);
        focused=TRUE;actual_expanded=TRUE;CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_PASS && posts==1 && !result_calls);
    }
    for(unsigned kind=0;kind<4u;++kind){
        reset(&c);position=1;request_open(&c,&position);dispatched(&c);
        if(kind<3u)input=kind==0u?NAV_AREA_NEXT:kind==1u?NAV_AREA_PREV:NAV_BACK;else focused=FALSE;
        CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_HANDLED && !c.awaiting && !c.refresh_ready && !gate_mode && posts==1);
        if(kind<3u)CHECK(c.area_request==(kind==0u?NAV_AREA_NEXT:kind==1u?NAV_AREA_PREV:NAV_BACK));
        else CHECK(!c.area_request);
        CHECK(!result_calls && posts==1);focused=TRUE;input=NAV_ACTIVATE;
        CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_PASS && posts==1);input=0;
    }
    reset(&c);position=1;request_open(&c,&position);dispatched(&c);result_ok=FALSE;
    ticks=c.deadline-1u;CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_WAITING && c.awaiting);
    unsigned sampled=result_calls;actual_expanded=TRUE;result_ok=TRUE;ticks=c.deadline;
    CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_HANDLED && !c.awaiting && !c.refresh_ready && result_calls==sampled);
    CHECK(wcsstr(spoken,L"trzech sekund") && posts==1);
    reset(&c);position=1;request_open(&c,&position);ticks=UINT32_MAX-1000u;dispatched(&c);
    CHECK(c.deadline==1999u);ticks=1998u;CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_WAITING);
    ticks=1999u;CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_HANDLED && !c.awaiting);
    reset(&c);position=1;request_open(&c,&position);dispatched(&c);actual_expanded=TRUE;
    CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_REFRESH);make_panel();++binding_epoch;
    CHECK(!mpwc_refresh(&c,&doc,&source,&panel,&position) && !c.refresh_ready && !c.readable);
    reset(&c);position=1;request_open(&c,&position);dispatched(&c);actual_expanded=TRUE;
    ++doc.fullref;++source.fullref;
    CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_WAITING && c.awaiting && !c.refresh_ready && posts==1);
    mpwc_clear(&c);
}
static void quiet_idle(MpWorkspaceContent *c,unsigned calls){
    unsigned reads=text_calls;
    for(unsigned i=0;i<3u;++i)
        CHECK(mpwc_step(c,&doc,&source,&speech)==MPWC_PASS && c->announced && speech_calls==calls && text_calls==reads);
}
static void enter_toggle(void){
    MpWorkspaceContent c={0};unsigned position=1;WCHAR text[2048];reset(&c);
    CHECK(mpwc_refresh(&c,&doc,&source,&panel,&position));
    CHECK(mpwc_speak(&c,&doc,&source,&panel,position,text,2048u) && wcsstr(text,L"Enter przełącza; Prawa rozwija; Lewa zwija.")!=NULL);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_POSTED && posted_desired && posts==1u);
    dispatched(&c);actual_expanded=TRUE;CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_REFRESH);make_panel();
    CHECK(mpwc_refresh(&c,&doc,&source,&panel,&position) && position==1u);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_POSTED && !posted_desired && posts==2u);
    dispatched(&c);actual_expanded=FALSE;CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_REFRESH);make_panel();
    CHECK(mpwc_refresh(&c,&doc,&source,&panel,&position) && position==1u);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_LEFT,&speech)==MPWC_HANDLED && posts==2u);
    mpwc_clear(&c);
}
static void scoped_input_admission(void){
    MpWorkspaceContent c={0};unsigned position=1;
    reset(&c);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_RIGHT,&speech)==MPWC_POSTED);
    CHECK(admission_calls==1u && admission_order<first_path_order && path_calls==1u &&
          request_calls==1u && consume_calls==1u && !cancel_calls && !active_intent && !bad_intent_calls);
    CHECK(admitted_tick==100u && last_input_tick==100u && posts==1u);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_HANDLED &&
          admission_calls==1u && path_calls==1u && request_calls==1u);
    for(unsigned failure=0;failure<3u;++failure){
        reset(&c);position=1;
        if(failure==0u)admission_ok=FALSE;else if(failure==1u)ticks=400u;else ++source.fullref;
        CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_RIGHT,&speech)==MPWC_HANDLED && c.announced);
        CHECK(admission_calls==1u && !path_calls && !request_calls && !consume_calls && !cancel_calls &&
              !active_intent && !posts && !c.pending && !bad_intent_calls);
        CHECK(wcsstr(spoken,L"Nie potwierdzono żądania")!=NULL && last_input_tick==100u);
    }
    for(unsigned failure=0;failure<4u;++failure){
        reset(&c);position=1;
        if(failure==0u)proof_ok=FALSE;else if(failure==1u)state_ok=FALSE;
        else if(failure==2u)path_ok=FALSE;else heap_fail=TRUE;
        CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_RIGHT,&speech)==MPWC_HANDLED && c.announced);
        CHECK(admission_calls==1u && admission_order<first_path_order && path_calls==1u && cancel_calls==1u &&
              !request_calls && !consume_calls && !active_intent && !posts && !c.pending && !bad_intent_calls);
    }
    for(unsigned open=0;open<2u;++open){
        reset(&c);position=1;actual_expanded=open!=0u;make_panel();
        int action=open?NAV_RIGHT:NAV_LEFT;
        CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,action,&speech)==MPWC_HANDLED && !c.announced);
        CHECK(admission_calls==1u && cancel_calls==1u && !request_calls && !consume_calls &&
              !active_intent && !posts && !bad_intent_calls);
    }
    reset(&c);position=1;request_ok=FALSE;
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_RIGHT,&speech)==MPWC_HANDLED && c.announced);
    CHECK(admission_calls==1u && request_calls==1u && consume_calls==1u && !cancel_calls &&
          !active_intent && !posts && !c.pending && !bad_intent_calls);
    reset(&c);actual_expanded=TRUE;make_panel();position=2;
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_HANDLED && c.announced);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_LEFT,&speech)==MPWC_HANDLED && position==1u && !c.announced);
    position=0;CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_HANDLED && c.announced);
    CHECK(!admission_calls && !cancel_calls && !request_calls && !consume_calls && !posts && !bad_intent_calls);
    reset(&c);position=1;focused=FALSE;
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_RIGHT,&speech)==MPWC_HANDLED);
    CHECK(!admission_calls && !path_calls && !request_calls && !posts);
    reset(&c);position=1;last_input_tick=UINT32_MAX-50u;ticks=20u;
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_POSTED && posts==1u);
    CHECK(admitted_tick==UINT32_MAX-50u && last_input_tick==UINT32_MAX-50u &&
          consume_calls==1u && !active_intent && !bad_intent_calls);
    mpwc_clear(&c);
}
static void notice_lifecycle(void){
    MpWorkspaceContent c={0};unsigned position=1;WCHAR text[2048];
    for(unsigned failure=0;failure<3u;++failure){
        reset(&c);position=1;
        if(failure==0u)request_ok=FALSE;else if(failure==1u)proof_ok=FALSE;else state_ok=FALSE;
        CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_RIGHT,&speech)==MPWC_HANDLED &&
              c.announced && speech_calls==1u && !c.pending && !posts);
        CHECK(wcsstr(spoken,L"Nie potwierdzono")!=NULL);quiet_idle(&c,1u);
        proof_ok=state_ok=TRUE;position=2;
        CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_NEXT,&speech)==MPWC_PASS);
        CHECK(mpwc_speak(&c,&doc,&source,&panel,position,text,2048u) && ca_say(&speech,text));
        CHECK(speech_calls==2u && !wcscmp(spoken,L"Dalsza informacja") && !posts);
    }
    reset(&c);actual_expanded=TRUE;make_panel();position=2;
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_ACTIVATE,&speech)==MPWC_HANDLED && c.announced && speech_calls==1u);
    quiet_idle(&c,1u);
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_LEFT,&speech)==MPWC_HANDLED && position==1u && !c.announced && !posts);
    CHECK(mpwc_speak(&c,&doc,&source,&panel,position,text,2048u) && ca_say(&speech,text) && speech_calls==2u);
    reset(&c);position=1;request_open(&c,&position);int result=ACT_FAULT;
    CHECK(mpwc_result(&c,&result,&speech) && !result && c.announced && !c.awaiting && speech_calls==1u && posts==1u);
    quiet_idle(&c,1u);
    reset(&c);position=1;request_open(&c,&position);dispatched(&c);ticks=c.deadline;
    CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_HANDLED && c.announced && speech_calls==1u && !c.awaiting);
    CHECK(wcsstr(spoken,L"trzech sekund")!=NULL);quiet_idle(&c,1u);
    reset(&c);position=1;request_open(&c,&position);dispatched(&c);actual_expanded=TRUE;
    CHECK(mpwc_step(&c,&doc,&source,&speech)==MPWC_REFRESH && !speech_calls);make_panel();
    CHECK(mpwc_refresh(&c,&doc,&source,&panel,&position) && !c.announced);
    CHECK(mpwc_notice(&c,&speech,L"Kategoria rozwinięta. Dół wybiera jej wpisy.") && c.announced && speech_calls==1u);
    quiet_idle(&c,1u);position=2;
    CHECK(mpwc_speak(&c,&doc,&source,&panel,position,text,2048u) && ca_say(&speech,text));
    CHECK(speech_calls==2u && !wcscmp(spoken,L"Legion: Armia") && posts==1u);
    reset(&c);position=1;request_ok=speech_ok=FALSE;
    CHECK(mpwc_key(&c,NULL,&doc,&source,&panel,&position,NAV_RIGHT,&speech)==MPWC_HANDLED && !c.announced && !c.pending && speech_calls==1u);
    /* A rejected speech delivery does not falsely mark the area announced. */
    speech_ok=TRUE;CHECK(mpwc_notice(&c,&speech,L"Odmowa akcji.") && c.announced && speech_calls==2u);
    mpwc_invalidate(&c);CHECK(!c.announced);mpwc_clear(&c);
}
static void fast_read_transaction(void){
    MpWorkspaceContent c={0};WCHAR text[2048];reset(&c);actual_expanded=TRUE;make_panel();
    CHECK(mpwc_speak(&c,&doc,&source,&panel,2u,text,2048u) && !wcscmp(text,L"Legion: Armia") && c.readable);
    CHECK(binding_calls==2u && expansion_calls==2u && child_calls==2u && seed_calls==1u && text_calls==1u);
    CHECK(!posts && !request_calls && !admission_calls && !result_calls);
    CHECK(mpwc_speak(&c,&doc,&source,&panel,2u,text,2048u));
    CHECK(binding_calls==4u && expansion_calls==4u && child_calls==4u && seed_calls==2u && text_calls==2u);
    CHECK(mpwc_speak(&c,&doc,&source,&panel,1u,text,2048u) && wcsstr(text,L"Romańska: 21") && wcsstr(text,L"rozwinięte"));
    CHECK(binding_calls==6u && expansion_calls==6u && child_calls==4u && seed_calls==3u && text_calls==3u);
    /* The real transaction, with outer metadata services substituted above:
     * source/country/provider/page, raw Vars/caption, Item and path changes
     * between samples must never publish the previously cached public line. */
    for(unsigned mutation=1u;mutation<=12u;++mutation){
        reset(&c);actual_expanded=TRUE;make_panel();read_mutation=mutation;wcscpy(text,L"stary wynik");
        CHECK(!mpwc_speak(&c,&doc,&source,&panel,2u,text,2048u) && !text[0] && !c.readable);
        CHECK(!posts && !request_calls && !admission_calls && !result_calls);
    }
    reset(&c);actual_expanded=TRUE;make_panel();wcscpy(public_value[16],L"Inny typ");
    CHECK(!mpwc_speak(&c,&doc,&source,&panel,2u,text,2048u) && !text[0] && !c.readable);
    CHECK(mpwc_speak(&c,&doc,&source,&panel,3u,text,2048u) && !wcscmp(text,L"Dalsza informacja"));
    reset(&c);actual_expanded=TRUE;make_panel();wcscpy(public_label[16],L"Inna nazwa");
    CHECK(!mpwc_speak(&c,&doc,&source,&panel,2u,text,2048u) && !text[0]);
    reset(&c);actual_expanded=TRUE;make_panel();heap_fail=TRUE;
    CHECK(!mpwc_speak(&c,&doc,&source,&panel,2u,text,2048u) && !text[0] && !c.readable && !binding_calls);
    heap_fail=FALSE;CHECK(mpwc_speak(&c,&doc,&source,&panel,2u,text,2048u));
    CHECK(!mpwc_speak(&c,&doc,&source,&panel,2u,text,3u) && !text[0]);
    mpwc_clear(&c);
}
int main(void){
    nav_and_ack();failures_and_bookmarks();cancellation_and_deadline();notice_lifecycle();enter_toggle();scoped_input_admission();
    fast_read_transaction();
    printf("MAP_WORKSPACE_CONTENT checks=%u PASS; presentation substitutes only\n",checks);return 0;
}
