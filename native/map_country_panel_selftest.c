/* Targeted owned-memory fixture for public TEXT traversal/slicing/ancestry.
 * The outer LobbyView/provider/source API is a separate existing contract;
 * its stubs refuse layout discovery here. No EU5/native callback or input. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <stdlib.h>
#define MP_COUNTRY_LIMIT 4096u
#define UBER_WIDGET_VTABLE_RVA 0x6315CE8u
#define TESTER_ROW_VTABLE_RVA 0x630F7E0u
#define BUTTON_VTABLE_RVA 0x631BF20u
#define TEXT_VTABLE_RVA 0x630BC60u
typedef struct LoadGameVector {uintptr_t array;int32_t capacity,count;} LoadGameVector;
typedef struct MpCountryMember {uintptr_t pointer,vtable,secondary;uint32_t fullref;} MpCountryMember;
typedef struct MpCountrySourceHeader {uint32_t country_type;int count;} MpCountrySourceHeader;
typedef struct MpCountrySource {uint32_t country_type;int count;MpCountryMember country[2];BOOL loaded;} MpCountrySource;
typedef struct MapDocument {struct {struct {uintptr_t owner,layer,context,model;}proof;}layout;struct {uintptr_t model;}vars;BOOL loaded;} MapDocument;
typedef struct MpCountrySelection {uintptr_t provider;uint32_t fullref;} MpCountrySelection;
static const uintptr_t fixture_base=0x140000000ULL;
typedef struct Fixture {
    _Alignas(8) unsigned char widget[12][0x1000];
    uintptr_t children[4],hidden_child[1],edit_child[1],chart_child[1];
    char public_text[4096],private_text[64];
    uintptr_t pair_children[3];
    char pair_caption[256],pair_value[4096],pair_tail[64];
} Fixture;
static Fixture *fixture;
static unsigned checks,private_reads,caption_reads;
static BOOL change_caption_flags_after_read;
static BOOL ld_pointer(uintptr_t p) {return p>=0x10000u && p<UINTPTR_MAX-0x10000u;}
static BOOL fixture_read_raw(uintptr_t at,void *out,SIZE_T size) {
    uintptr_t start=(uintptr_t)fixture;
    if(!fixture || at<start || size>sizeof(*fixture) || at-start>sizeof(*fixture)-size) return FALSE;
    for(unsigned i=5u;i<8u;++i) if(at>=(uintptr_t)fixture->widget[i]+0x3C8u &&
       at<(uintptr_t)fixture->widget[i]+0x3D8u) ++private_reads;
    if(at>=(uintptr_t)fixture->private_text && at<(uintptr_t)fixture->private_text+sizeof(fixture->private_text)) ++private_reads;
    memcpy(out,(const void *)at,size);
    if(at==(uintptr_t)fixture->widget[1]+0x3C8u && size==16u) {
        ++caption_reads;
        if(change_caption_flags_after_read) {
            uint32_t hidden=0x4038u;
            memcpy(fixture->widget[1]+0xD8u,&hidden,4);
            change_caption_flags_after_read=FALSE;
        }
    }
    return TRUE;
}
static BOOL fixture_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T size,SIZE_T *got) {
    (void)process;BOOL valid=fixture_read_raw((uintptr_t)at,out,size);
    if(got)*got=valid?size:0;return valid;
}
#define ReadProcessMemory fixture_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {return rds_read(at,out,size);}
static HMODULE fixture_module(const WCHAR *unused) {(void)unused;return(HMODULE)fixture_base;}
#define GetModuleHandleW fixture_module
static BOOL ach_vt(uintptr_t p,unsigned rva) {uintptr_t vt=0;return read_exact(p,&vt,8) && vt==fixture_base+rva;}
static BOOL ld_vector(uintptr_t a,unsigned limit,unsigned stride,LoadGameVector *out) {(void)a;(void)limit;(void)stride;(void)out;return FALSE;}
static BOOL object_name_is(uintptr_t a,const char *s) {
    char name[32]={0};return read_exact(a+0x198u,name,sizeof(name)) && !strcmp(name,s);
}
static BOOL mp_country_source_header_current(const MapDocument *d,const MpCountrySource *s) {(void)d;(void)s;return FALSE;}
static BOOL mp_country_member_read(const MpCountrySourceHeader *h,unsigned i,MpCountryMember *m) {(void)h;(void)i;(void)m;return FALSE;}
static BOOL mpcs_selection_read(uintptr_t m,MpCountrySelection *s) {(void)m;(void)s;return FALSE;}
static BOOL mpcs_resolve(uintptr_t db,uint32_t ref,uintptr_t *p) {(void)db;(void)ref;(void)p;return FALSE;}
static BOOL mp_document_current(const MapDocument *d) {(void)d;return FALSE;}
/* The actual parser also exercises the reader's Name/Type pairing: rejecting
 * one public column must retain one unreadable pair, never a bare Type. */
#include "map_country_public_text.inc"
#include "pdx_string.inc"
#include "map_country_panel.inc"
#define CHECK(condition) do {++checks;if(!(condition)){fprintf(stderr,"FAIL line=%u\n",__LINE__);exit(1);}} while(0)
static void putp(void *at,uintptr_t value) {memcpy(at,&value,8);}
static void put32(void *at,uint32_t value) {memcpy(at,&value,4);}
static void widget(unsigned index,unsigned vt,uintptr_t parent,uint32_t flags,uintptr_t array,unsigned count) {
    unsigned char *n=fixture->widget[index];
    putp(n,fixture_base+vt);putp(n+0xF0u,parent);putp(n+0xE0u,0x123400u);put32(n+0xD8u,flags);
    putp(n+0xF8u,array);put32(n+0x100u,count);put32(n+0x104u,count);
    put32(n+0x110u,0x3F800000u);put32(n+0x114u,0x3F800000u);
}
static void text(unsigned index,char *value) {
    unsigned char *p=fixture->widget[index]+0x3C8u;unsigned length=(unsigned)strlen(value);
    if(length<=14u) {memcpy(p,value,length+1u);p[15]=(unsigned char)length;}
    else {putp(p,(uintptr_t)value);put32(p+8u,length);put32(p+12u,0x80000000u|((unsigned)length+1u));}
}
static void init(void) {
    ZeroMemory(fixture,sizeof(*fixture));private_reads=0;caption_reads=0;change_caption_flags_after_read=FALSE;
    uintptr_t root=(uintptr_t)fixture->widget[0];
    widget(0,0x630FE00u,0,0x4020u,(uintptr_t)fixture->children,4);
    widget(1,TEXT_VTABLE_RVA,root,0x4020u,0,0);
    widget(2,UBER_WIDGET_VTABLE_RVA,root,0x4038u,(uintptr_t)fixture->hidden_child,1);
    widget(3,0x656DE80u,root,0x4020u,(uintptr_t)fixture->edit_child,1);
    widget(4,0x657EBF0u,root,0x6020u,(uintptr_t)fixture->chart_child,1);
    for(unsigned i=0;i<4u;++i) fixture->children[i]=(uintptr_t)fixture->widget[i+1u];
    fixture->hidden_child[0]=(uintptr_t)fixture->widget[5];
    fixture->edit_child[0]=(uintptr_t)fixture->widget[6];
    fixture->chart_child[0]=(uintptr_t)fixture->widget[7];
    for(unsigned i=5u;i<8u;++i) widget(i,TEXT_VTABLE_RVA,(uintptr_t)fixture->widget[i-3u],0x4020u,0,0);
    strcpy(fixture->private_text,"SHOULD NEVER BE READ");
    for(unsigned i=5u;i<8u;++i) text(i,fixture->private_text);
    strcpy(fixture->public_text,"Naglowek\n\nWiersz drugi");text(1,fixture->public_text);
}
static BOOL visit(MpCountryPanelDocument *d) {
    MpCountryPanelNode root={0};ZeroMemory(d,sizeof(*d));
    BOOL ok=mpp_node_read((uintptr_t)fixture->widget[0],0,0x123400u,0,&root) && mpp_visit(d,&root,UINT32_MAX,0u,FALSE);
    if(ok) {d->layout.header=root;d->loaded=TRUE;}return ok;
}
/* Pair fixtures use only public owned TEXT. The caller supplies the exact
 * cached node IDs; adjacency, a number's spelling and localized wording do
 * not identify a field. order1 puts an unrelated item between caption/value;
 * order2 puts the value first; order3 is the complete two-child vbox. */
static void pair_init(unsigned order,const char *caption,const char *value) {
    ZeroMemory(fixture,sizeof(*fixture));private_reads=0;caption_reads=0;change_caption_flags_after_read=FALSE;
    uintptr_t root=(uintptr_t)fixture->widget[0];
    widget(0,0x630FE00u,0,0x4020u,(uintptr_t)fixture->pair_children,order==3u?2u:3u);
    widget(1,TEXT_VTABLE_RVA,root,0x4020u,0,0);
    widget(8,TEXT_VTABLE_RVA,root,0x4020u,0,0);
    widget(9,TEXT_VTABLE_RVA,root,0x4020u,0,0);
    strcpy(fixture->pair_caption,caption);strcpy(fixture->pair_value,value);strcpy(fixture->pair_tail,"Inny element");
    text(1,fixture->pair_caption);text(8,fixture->pair_value);text(9,fixture->pair_tail);
    fixture->pair_children[0]=(uintptr_t)fixture->widget[order==2u?8u:1u];
    fixture->pair_children[1]=(uintptr_t)fixture->widget[order==1u?9u:order==2u?1u:8u];
    fixture->pair_children[2]=(uintptr_t)fixture->widget[order==1u?8u:9u];
}
static unsigned pair_node(const MpCountryPanelDocument *d,unsigned widget_index) {
    for(unsigned i=0;i<d->node_count;++i) if(d->node[i].identity.widget==(uintptr_t)fixture->widget[widget_index]) return i;
    return UINT32_MAX;
}
static uint64_t document_stamp(const MpCountryPanelDocument *d) {
    const unsigned char *bytes=(const unsigned char *)d;uint64_t stamp=UINT64_C(14695981039346656037);
    for(SIZE_T i=0;i<sizeof(*d);++i) {stamp^=bytes[i];stamp*=UINT64_C(1099511628211);}
    return stamp;
}
static void header_extra_subjects_label(MpCountryPanelDocument *d) {
    /* Runtime Header40996 plus the exact Lobby2052-2070/extra_list branch.
     * Only the proved path labels overflow; a bare +1 elsewhere does not. */
    static const unsigned char path[]={0,0,1,1,0,0,4,1,0,2,0,0,1,0,1,0,0};
    ZeroMemory(d,sizeof(*d));d->node_count=(unsigned)sizeof(path);
    for(unsigned i=0u;i<d->node_count;++i) {
        d->node[i].identity.slot=path[i];d->node[i].parent_node=i?i-1u:UINT32_MAX;
    }
    unsigned last=d->node_count-1u;WCHAR label[96];
    CHECK(!mpp_unlabelled_category(d,last));
    CHECK(mpp_append_text(d,last,L"+1",TRUE) && d->count==1u && d->item[0].readable &&
          !wcscmp(d->item[0].label,L"Dodatkowe państwa zależne") &&
          !wcscmp(d->item[0].text,L"+1") && d->item[0].length==2u);
    CHECK(mpp_pair_caption_current(d,&d->item[0],label,96u) &&
          !wcscmp(label,L"Dodatkowe państwa zależne"));
    /* Every ancestry slot matters, including the sibling first-three-flags
     * branch (slot9=1), which has not been labelled by this change. */
    for(unsigned i=0u;i<d->node_count;++i) {
        d->node[i].identity.slot=99u;mpp_item_label(d,last,label);CHECK(!label[0]);
        CHECK(!mpp_pair_caption_current(d,&d->item[0],label,96u));
        d->node[i].identity.slot=path[i];
    }
    d->node[9].identity.slot=1u;mpp_item_label(d,last,label);CHECK(!label[0]);
    d->node[9].identity.slot=path[9];
    mpp_item_label(d,last,label);CHECK(!wcscmp(label,L"Dodatkowe państwa zależne") && !private_reads);
}
static void pair_refused_unchanged(MpCountryPanelDocument *d,unsigned label,unsigned value) {
    uint64_t before=document_stamp(d);
    CHECK(!mpp_pair_items(d,label,value));CHECK(document_stamp(d)==before);
}
static void pair_readable_and_order(MpCountryPanelDocument *d) {
    for(unsigned order=0u;order<3u;++order) {
        pair_init(order,"Agresywnosc","42");CHECK(visit(d) && d->count==3u);
        unsigned label=pair_node(d,1),value=pair_node(d,8),tail=pair_node(d,9);
        CHECK(mpp_pair_items(d,label,value) && d->count==2u);
        CHECK(d->item[0].node==value && d->item[0].label_node_plus1==label+1u && d->item[0].readable);
        CHECK(!wcscmp(d->item[0].label,L"Agresywnosc") && !wcscmp(d->item[0].text,L"42") &&
              d->item[0].offset==0u && d->item[0].length==2u);
        CHECK(d->item[1].node==tail && !d->item[1].label_node_plus1 &&
              !wcscmp(d->item[1].text,L"Inny element") && !private_reads);
        /* A second pair must not consume an already guarded item. */
        pair_refused_unchanged(d,label,value);
    }
    char longest[96];memset(longest,'a',95u);longest[95]=0;
    pair_init(0u,longest,"42");CHECK(visit(d));unsigned label=pair_node(d,1),value=pair_node(d,8);
    CHECK(mpp_pair_items(d,label,value) && d->item[0].readable && wcslen(d->item[0].label)==95u);
}
static void pair_invalid_field_is_one_item(MpCountryPanelDocument *d) {
    for(unsigned bad=0u;bad<6u;++bad) {
        pair_init(0u,"Agresywnosc","42");
        if(bad<2u) {
            char *s=bad?fixture->pair_value:fixture->pair_caption;s[0]=0x15;s[1]='?';s[2]=0;
            text(bad?8u:1u,s);
        } else if(bad==2u) {
            memset(fixture->pair_caption,'a',96u);fixture->pair_caption[96]=0;text(1,fixture->pair_caption);
        }
        CHECK(visit(d) && d->count==3u);unsigned label=pair_node(d,1),value=pair_node(d,8);
        if(bad==3u) d->item[0].offset=1u;
        if(bad==4u) d->item[1].length=1u;
        if(bad==5u) {wcscpy(d->item[0].text,L"Nazwa\n");d->item[0].length=6u;}
        CHECK(mpp_pair_items(d,label,value) && d->count==2u);
        CHECK(d->item[0].node==value && d->item[0].label_node_plus1==label+1u &&
              !d->item[0].readable && !d->item[0].length && !d->item[0].label[0]);
        CHECK(d->item[1].node==pair_node(d,9) && d->item[1].readable && !private_reads);
    }
}
static void pair_ambiguous_or_missing_is_refused(MpCountryPanelDocument *d) {
    for(unsigned missing=0u;missing<2u;++missing) {
        pair_init(0u,missing?"Agresywnosc":"",missing?"":"42");CHECK(visit(d));
        pair_refused_unchanged(d,pair_node(d,1),pair_node(d,8));
    }
    for(unsigned duplicate=0u;duplicate<2u;++duplicate) {
        pair_init(0u,"Agresywnosc","42");CHECK(visit(d));
        d->item[d->count]=d->item[duplicate];++d->count;
        pair_refused_unchanged(d,pair_node(d,1),pair_node(d,8));
    }
    /* Repeated cached nodes are valid only for actual, ordered fragments
     * of the same full public TEXT. Overlap, payload drift or unreadable
     * repeated records remain ambiguous and must not mutate the document. */
    for(unsigned bad=0u;bad<3u;++bad) {
        pair_init(0u,"Nazwa\nDruga nazwa","42");CHECK(visit(d) && d->count==4u);
        if(bad==0u) d->item[1].offset=1u;
        else if(bad==1u) wcscpy(d->item[1].text,L"Inna tresc");
        else d->item[1].readable=FALSE;
        pair_refused_unchanged(d,pair_node(d,1),pair_node(d,8));
    }
    pair_init(0u,"Agresywnosc","42");CHECK(visit(d));
    unsigned label=pair_node(d,1),value=pair_node(d,8);
    pair_refused_unchanged(d,label,label);pair_refused_unchanged(d,d->node_count,value);
    d->node[label].identity.vtable=fixture_base+UBER_WIDGET_VTABLE_RVA;pair_refused_unchanged(d,label,value);
    d->node[label].identity.vtable=fixture_base+TEXT_VTABLE_RVA;d->node[label].identity.count=1u;
    pair_refused_unchanged(d,label,value);
    d->node[label].identity.count=0u;wcscpy(d->item[0].label,L"Inny podpis");pair_refused_unchanged(d,label,value);
}
static void pair_multiline_is_one_unreadable(MpCountryPanelDocument *d) {
    for(unsigned lines=0u;lines<3u;++lines) {
        pair_init(1u,"Agresywnosc","42");CHECK(visit(d));
        unsigned label=pair_node(d,1),value=pair_node(d,8),tail=pair_node(d,9);
        /* Exercise the real fragment producer, with unrelated TEXT between
         * the two fields. Each fragment caches the same complete text. */
        ZeroMemory(d->item,sizeof(d->item));d->count=0u;
        CHECK(mpp_append_text(d,label,lines==1u?L"Agresywnosc":L"Nazwa\nDruga nazwa",TRUE));
        CHECK(mpp_append_text(d,tail,L"Inny element",TRUE));
        CHECK(mpp_append_text(d,value,lines==0u?L"42":L"42\n43",TRUE));
        CHECK(d->count==(lines==2u?5u:4u));
        if(lines!=1u) CHECK(d->item[0].offset==0u && d->item[0].length==5u &&
                          d->item[1].offset==6u && d->item[1].length==11u &&
                          !wcscmp(d->item[0].text,d->item[1].text));
        unsigned old_count=d->count;
        CHECK(mpp_pair_items(d,label,value) && d->count==2u);
        CHECK(d->item[0].node==value && d->item[0].label_node_plus1==label+1u &&
              !d->item[0].readable && !d->item[0].length && !d->item[0].label[0]);
        CHECK(d->item[1].node==tail && d->item[1].readable && !d->item[1].label_node_plus1 &&
              !wcscmp(d->item[1].text,L"Inny element"));
        for(unsigned i=d->count;i<old_count;++i) {
            MpCountryPanelItem zero;ZeroMemory(&zero,sizeof(zero));CHECK(!memcmp(&d->item[i],&zero,sizeof(zero)));
        }
        CHECK(!private_reads);
    }
}
static void pair_current_caption_and_paths(MpCountryPanelDocument *d) {
    WCHAR caption[96];
    pair_init(0u,"Agresywnosc","42");CHECK(visit(d));
    unsigned label=pair_node(d,1),value=pair_node(d,8);
    CHECK(mpp_pair_items(d,label,value));CHECK(mpp_item_path_current(d,0u));
    caption_reads=0;CHECK(mpp_pair_caption_current(d,&d->item[0],caption,96u) && !wcscmp(caption,L"Agresywnosc"));
    CHECK(caption_reads>=2u && !private_reads);
    strcpy(fixture->pair_caption,"Inny podpis");text(1,fixture->pair_caption);
    CHECK(mpp_item_path_current(d,0u));CHECK(!mpp_pair_caption_current(d,&d->item[0],caption,96u) && !caption[0]);
    strcpy(fixture->pair_caption,"Agresywnosc");text(1,fixture->pair_caption);
    fixture->pair_caption[0]=0x15;fixture->pair_caption[1]='?';fixture->pair_caption[2]=0;text(1,fixture->pair_caption);
    CHECK(!mpp_pair_caption_current(d,&d->item[0],caption,96u) && !caption[0]);
    strcpy(fixture->pair_caption,"Agresywnosc");text(1,fixture->pair_caption);
    fixture->pair_children[0]=(uintptr_t)fixture->widget[9];
    CHECK(mpp_node_path_current(d,value));CHECK(!mpp_item_path_current(d,0u));
    CHECK(!mpp_pair_caption_current(d,&d->item[0],caption,96u));
    fixture->pair_children[0]=(uintptr_t)fixture->widget[1];put32(fixture->widget[1]+0xD8u,0x4038u);
    CHECK(mpp_node_path_current(d,value));CHECK(!mpp_item_path_current(d,0u));
    put32(fixture->widget[1]+0xD8u,0x4020u);fixture->pair_children[1]=(uintptr_t)fixture->widget[9];
    CHECK(mpp_node_path_current(d,label));CHECK(!mpp_item_path_current(d,0u));
    fixture->pair_children[1]=(uintptr_t)fixture->widget[8];put32(fixture->widget[8]+0xD8u,0x4038u);
    CHECK(mpp_node_path_current(d,label));CHECK(!mpp_item_path_current(d,0u));
    put32(fixture->widget[8]+0xD8u,0x4020u);CHECK(mpp_item_path_current(d,0u));
    change_caption_flags_after_read=TRUE;
    CHECK(!mpp_pair_caption_current(d,&d->item[0],caption,96u) && !caption[0] && !change_caption_flags_after_read);
    CHECK(!mpp_item_path_current(d,0u) && !private_reads);
}
static void pair_schema_is_complete(MpCountryPanelDocument *d) {
    static const unsigned char label_path[]={0,0},value_path[]={0,1};
    pair_init(3u,"Agresywnosc","42");CHECK(visit(d));
    CHECK(mpp_pair_paths(d,label_path,value_path,2u,0u) && d->count==1u && d->item[0].readable);
    pair_init(0u,"Agresywnosc","42");CHECK(visit(d));uint64_t before=document_stamp(d);
    CHECK(!mpp_pair_paths(d,label_path,value_path,2u,0u) && document_stamp(d)==before);
    pair_init(3u,"Agresywnosc","42");CHECK(visit(d));
    d->node[0].identity.vtable=fixture_base+TESTER_ROW_VTABLE_RVA;before=document_stamp(d);
    CHECK(!mpp_pair_paths(d,label_path,value_path,2u,0u) && document_stamp(d)==before);
    pair_init(3u,"Agresywnosc","42");CHECK(visit(d));
    d->node[2].identity.slot=2u;before=document_stamp(d);
    CHECK(!mpp_pair_paths(d,label_path,value_path,2u,0u) && document_stamp(d)==before);
    pair_init(3u,"Agresywnosc","42");CHECK(visit(d));
    d->node[d->node_count]=d->node[1];++d->node_count;before=document_stamp(d);
    CHECK(!mpp_pair_paths(d,label_path,value_path,2u,0u) && document_stamp(d)==before);
}
static void pair_content_entry_paths(MpCountryPanelDocument *d) {
    static const unsigned char path[]={2,0,0,2,0,0,0,2,1,20,1,1,0};
    for(unsigned mismatch=0;mismatch<3u;++mismatch) {
        ZeroMemory(d,sizeof(*d));d->node_count=14u;d->count=2u;
        for(unsigned i=0;i<13u;++i) {d->node[i].identity.slot=path[i];d->node[i].parent_node=i?i-1u:UINT32_MAX;}
        d->node[13].parent_node=11u;d->node[13].identity.slot=1u;
        d->node[11].identity.count=2u;d->node[11].identity.vtable=fixture_base+0x630FE00u;
        d->node[12].identity.vtable=fixture_base+TEXT_VTABLE_RVA;
        d->node[13].identity.vtable=fixture_base+TEXT_VTABLE_RVA;
        d->item[0].node=12u;d->item[0].readable=TRUE;wcscpy(d->item[0].text,L"Duch oporu");d->item[0].length=10u;
        d->item[1].node=13u;d->item[1].readable=TRUE;wcscpy(d->item[1].text,L"Postęp");d->item[1].length=6u;
        if(mismatch==1u) d->node[8].identity.slot=0u;
        if(mismatch==2u) d->node[11].identity.count=3u;
        if(mismatch==2u) CHECK(!mpp_pair_content_entries(d));
        else if(mismatch==1u) CHECK(mpp_pair_content_entries(d) && d->count==2u && !d->item[1].label_node_plus1);
        else CHECK(mpp_pair_content_entries(d) && d->count==1u && d->item[0].readable &&
                   d->item[0].label_node_plus1==13u && !wcscmp(d->item[0].label,L"Duch oporu") && !wcscmp(d->item[0].text,L"Postęp"));
    }
}
static void pair_content_typed_public_text(MpCountryPanelDocument *d) {
    static const struct {const char *name,*type;const WCHAR *caption,*value;} rows[]={
        {"\x15" "TOOLTIP:COUNTRY_INTERACTION,demand_additional_tribute \x15" "L; "
         "\xC5\xBB" "ądanie dodatkowej daniny\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,country_interaction Interakcja\xC2\xA0" "krajowa\x15!\x15!",
         L"Żądanie dodatkowej daniny",L"Interakcja\x00A0" L"krajowa"},
        {"\x15" "TOOLTIP:GENERIC_ACTION,learn_from_foreigners \x15" "L; Nauka od obcych\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,action Działanie\x15!\x15!",
         L"Nauka od obcych",L"Działanie"},
        /* content-text-grec-33080: typed Item801, two stable public columns. */
        {"\x15" "TOOLTIP:HEIRSELECTION,byzantine_succession \x15" "L; Sukcesja bizantyjska\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,heir_selection Porządek\xC2\xA0" "sukcesji\x15!\x15!",
         L"Sukcesja bizantyjska",L"Porządek\x00A0" L"sukcesji"},
        /* 66/66 Item801 metadata stable; exact Name and Type spellings. */
        {"\x15" "TOOLTIP:BUILDING_TYPE,aqueduct_system \x15" "L; System akweduktów\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,building_type Typ\xC2\xA0" "budowli\x15!\x15!",
         L"System akweduktów",L"Typ\x00A0" L"budowli"},
        {"\x15" "TOOLTIP:DISASTER_TYPE,byzantine_succession_crisis \x15" "L; Bizantyjskieka sukcesja\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,disaster Katastrofa\x15!\x15!",
         L"Bizantyjskieka sukcesja",L"Katastrofa"},
        {"\x15" "TOOLTIP:BUREAUCRACY_TYPE,nomos_empsychos_bureaucracy \x15" "L; Nómos Émpsychos\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,bureaucracy Biurokracja\x15!\x15!",
         L"Nómos Émpsychos",L"Biurokracja"},
        {"\x15" "TOOLTIP:CHARACTER_INTERACTION,assign_despot \x15" "L; Przypisz jako Despótēs\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,character_interaction Interakcja\xC2\xA0" "postaci\x15!\x15!",
         L"Przypisz jako Despótēs",L"Interakcja\x00A0" L"postaci"},
        {"\x15" "TOOLTIP:SOCIETAL_VALUE,latinization_vs_hellenization \x15" "L; Latinitas kontra Rōmanismós\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,societal_value Wartość\xC2\xA0" "społeczna\x15!\x15!",
         L"Latinitas kontra Rōmanismós",L"Wartość\x00A0" L"społeczna"},
        {"\x15" "TOOLTIP:SUBJECT_TYPE,pronoia \x15" "L; Pronoia\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,subject_type Typ\xC2\xA0" "poddanego\x15!\x15!",
         L"Pronoia",L"Typ\x00A0" L"poddanego"},
        /* Prawosławie33080: all47 actual Item metadata stable. */
        {"\x15" "TOOLTIP:LAW,patriarchate_law \x15" "L; Rola patriarchatu\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,law Prawo\x15!\x15!",L"Rola patriarchatu",L"Prawo"},
        {"\x15" "TOOLTIP:BUILDING_TYPE,orthodox_monastery \x15" "L; Klasztor prawosławny\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,building_type Typ\xC2\xA0" "budowli\x15!\x15!",
         L"Klasztor prawosławny",L"Typ\x00A0" L"budowli"},
        {"\x15" "TOOLTIP:CABINET_ACTION,support_patriarchate \x15" "L; Poparcie dla patriarchatu\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,cabinet_action Działanie\xC2\xA0" "gabinetu\x15!\x15!",
         L"Poparcie dla patriarchatu",L"Działanie\x00A0" L"gabinetu"},
        /* Synthetic substitutions in six statically proved GetName
         * templates. No runtime Item, Type mapping or hidden-name claim. */
        {"\x15" "TOOLTIP:LEVY_SETUP,synthetic_levy_setup \x15" "L; Przykładowy pobór\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,synthetic_type Typ próbny\x15!\x15!",L"Przykładowy pobór",L"Typ próbny"},
        {"\x15" "TOOLTIP:ESTATE_PRIVILEGE,synthetic_estate_privilege \x15" "L; Przykładowy przywilej\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,synthetic_type Typ próbny\x15!\x15!",L"Przykładowy przywilej",L"Typ próbny"},
        {"\x15" "TOOLTIP:SITUATION,synthetic_situation \x15" "L; Przykładowa sytuacja\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,synthetic_type Typ próbny\x15!\x15!",L"Przykładowa sytuacja",L"Typ próbny"},
        {"\x15" "TOOLTIP:FORMABLE_COUNTRY,synthetic_formable_country \x15" "L; Przykładowy kraj\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,synthetic_type Typ próbny\x15!\x15!",L"Przykładowy kraj",L"Typ próbny"},
        {"\x15" "TOOLTIP:RELIGIOUS_ASPECT,synthetic_religious_aspect \x15" "L; Przykładowy aspekt\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,synthetic_type Typ próbny\x15!\x15!",L"Przykładowy aspekt",L"Typ próbny"},
        {"\x15" "TOOLTIP:OMEN,synthetic_omen \x15" "L; Przykładowy omen\x15!\x15!",
         "\x15" "e; \x15" "TOOLTIP:GAME_CONCEPT,synthetic_type Typ próbny\x15!\x15!",L"Przykładowy omen",L"Typ próbny"}
    };
    static const unsigned char name_path[]={0,0},type_path[]={0,1};
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);++i) {
        pair_init(3u,rows[i].name,rows[i].type);CHECK(visit(d) && d->count==2u);
        unsigned name=pair_node(d,1u),type=pair_node(d,8u);WCHAR caption[96]={0};
        CHECK(mpp_pair_paths(d,name_path,type_path,2u,0u) && d->count==1u && d->item[0].readable);
        CHECK(d->item[0].node==type && d->item[0].label_node_plus1==name+1u &&
              !wcscmp(d->item[0].label,rows[i].caption) && !wcscmp(d->item[0].text,rows[i].value) &&
              !d->item[0].offset && d->item[0].length==wcslen(rows[i].value));
        CHECK(mpp_item_path_current(d,0u) && mpp_pair_caption_current(d,&d->item[0],caption,96u) &&
              !wcscmp(caption,rows[i].caption) && !private_reads);
        strcpy(fixture->pair_caption,"Inny podpis");text(1u,fixture->pair_caption);
        CHECK(mpp_item_path_current(d,0u) && !mpp_pair_caption_current(d,&d->item[0],caption,96u) && !caption[0]);
        /* Same Name with its outer reset missing: one unreadable
         * Name:Type entry survives; the already readable Type is not exposed. */
        pair_init(3u,rows[i].name,rows[i].type);
        fixture->pair_caption[strlen(fixture->pair_caption)-2u]=0;text(1u,fixture->pair_caption);
        CHECK(visit(d) && d->count==2u);
        CHECK(mpp_pair_paths(d,name_path,type_path,2u,0u) && d->count==1u && !d->item[0].readable &&
              !d->item[0].label[0] && !d->item[0].length && d->item[0].label_node_plus1==name+1u && !private_reads);
    }
}
static void pair_empty_fields_and_preorder(MpCountryPanelDocument *d) {
    static const unsigned char label_path[]={0,0,0},value_path[]={0,0,1};
    for(unsigned empty=0u;empty<3u;++empty) {
        pair_init(3u,empty==1u?"Agresywnosc":"",empty==0u?"42":"");
        uintptr_t root=(uintptr_t)fixture->widget[0],box=(uintptr_t)fixture->widget[2];
        /* The complete field vbox precedes an unrelated public TEXT. Empty
         * strings have cached nodes but no items until pair_paths appends
         * the guarded placeholders. No widget or payload is fabricated. */
        widget(0,0x630FE00u,0,0x4020u,(uintptr_t)fixture->children,2u);
        widget(2,0x630FE00u,root,0x4020u,(uintptr_t)fixture->pair_children,2u);
        widget(1,TEXT_VTABLE_RVA,box,0x4020u,0,0);text(1,fixture->pair_caption);
        widget(8,TEXT_VTABLE_RVA,box,0x4020u,0,0);text(8,fixture->pair_value);
        fixture->children[0]=box;fixture->children[1]=(uintptr_t)fixture->widget[9];
        CHECK(visit(d) && d->count==(empty==2u?1u:2u));
        unsigned label=pair_node(d,1),value=pair_node(d,8),tail=pair_node(d,9);
        CHECK(mpp_pair_paths(d,label_path,value_path,3u,0u) && d->count==2u);
        if(empty==2u) CHECK(d->item[0].node==tail && d->item[1].node==value);
        d->layout.selected_tab=MPP_DESCRIPTION; /* No additional schema pairs. */
        CHECK(mpp_pair_document(d) && d->count==2u);
        CHECK(d->item[0].node==value && d->item[0].label_node_plus1==label+1u &&
              !d->item[0].readable && !d->item[0].length && !d->item[0].label[0]);
        CHECK(d->item[1].node==tail && d->item[1].readable &&
              !wcscmp(d->item[1].text,L"Inny element"));
        CHECK(mpp_item_path_current(d,0u) && mpp_item_path_current(d,1u) && !private_reads);
        uint64_t before=document_stamp(d);
        CHECK(mpp_pair_document(d) && document_stamp(d)==before);
    }
}
int main(void) {
    fixture=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*fixture));
    MpCountryPanelDocument *d=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*d));
    CHECK(fixture && d);init();CHECK(visit(d));
    header_extra_subjects_label(d);init();CHECK(visit(d));
    CHECK(!private_reads && d->count==2u && d->node_count==4u);
    CHECK(d->item[0].readable && d->item[0].offset==0u && d->item[0].length==8u);
    CHECK(d->item[1].readable && d->item[1].offset==10u && d->item[1].length==12u);
    CHECK(mpp_item_path_current(d,0));
    fixture->children[0]=(uintptr_t)fixture->widget[5];CHECK(!mpp_item_path_current(d,0));
    init();CHECK(visit(d));put32(fixture->widget[1]+0xD8u,0x4038u);CHECK(!mpp_item_path_current(d,0));
    init();memset(fixture->public_text,'a',3605u);fixture->public_text[3605]=0;text(1,fixture->public_text);
    CHECK(visit(d) && d->count==3u);
    CHECK(d->item[0].length==1800u && d->item[1].offset==1800u && d->item[1].length==1800u &&
          d->item[2].offset==3600u && d->item[2].length==5u && !private_reads);
    init();fixture->public_text[0]=0x15;fixture->public_text[1]='?';fixture->public_text[2]=0;text(1,fixture->public_text);
    CHECK(visit(d) && d->count==1u && !d->item[0].readable && !private_reads);
    init();fixture->widget[1][0x3C8u+15u]=15u;
    CHECK(visit(d) && d->count==1u && !d->item[0].readable && !private_reads);
    init();fixture->children[1]=fixture->children[0];CHECK(!visit(d));
    init();put32(fixture->widget[0]+0x104u,MPP_CHILD_LIMIT+1u);CHECK(!visit(d));
    init();put32(fixture->widget[0]+0x100u,3u);CHECK(!visit(d));
    ZeroMemory(d,sizeof(*d));d->node_count=1u;d->node[0].identity.slot=0u;d->node[0].parent_node=UINT32_MAX;
    WCHAR pair[MPP_TEXT_CAPACITY];for(unsigned i=0;i<1801u;++i) pair[i]=L'x';
    pair[1799]=0xD83D;pair[1800]=0xDE00;pair[1801]=0;
    CHECK(mpp_append_text(d,0,pair,TRUE) && d->count==2u && d->item[0].length==1799u && d->item[1].offset==1799u);
    static const unsigned char ability[]={0,1,3,0,0,1,0,5,1,0,0,0,0,0,4,0,1};
    ZeroMemory(d,sizeof(*d));d->node_count=(unsigned)sizeof(ability);
    for(unsigned i=0;i<d->node_count;++i) {
        d->node[i].identity.slot=ability[i];d->node[i].parent_node=i?i-1u:UINT32_MAX;
    }
    unsigned parent=d->node_count-2u,last=d->node_count-1u;
    d->node[parent].identity.widget=(uintptr_t)fixture->widget[0];
    d->node[parent].identity.vtable=fixture_base+TESTER_ROW_VTABLE_RVA;d->node[parent].identity.count=2u;
    strcpy((char *)fixture->widget[0]+0x198u,"adm");WCHAR label[96];mpp_item_label(d,last,label);
    CHECK(!wcscmp(label,L"Zdolności administracyjne"));
    MpCountryPanelItem static_item={0};static_item.node=last;wcscpy(static_item.label,label);
    CHECK(mpp_pair_caption_current(d,&static_item,label,96u) && !wcscmp(label,L"Zdolności administracyjne"));
    strcpy((char *)fixture->widget[0]+0x198u,"dip");mpp_item_label(d,last,label);CHECK(!label[0]);
    CHECK(!mpp_pair_caption_current(d,&static_item,label,96u));
    d->node[parent].identity.slot=1u;mpp_item_label(d,last,label);CHECK(!wcscmp(label,L"Zdolności dyplomatyczne"));
    d->node[parent].identity.count=3u;mpp_item_label(d,last,label);CHECK(!label[0]);
    static const unsigned char category[]={1,0,4,1,1,0,1};
    ZeroMemory(d,sizeof(*d));d->node_count=(unsigned)sizeof(category);
    for(unsigned i=0;i<d->node_count;++i) {
        d->node[i].identity.slot=category[i];d->node[i].parent_node=i?i-1u:UINT32_MAX;
    }
    CHECK(mpp_unlabelled_category(d,d->node_count-1u));
    d->node[4].identity.slot=0u;CHECK(!mpp_unlabelled_category(d,d->node_count-1u));
    mpp_item_label(d,d->node_count-1u,label);CHECK(!wcscmp(label,L"Wydarzenia krajowe"));
    d->node[0].identity.slot=2u;CHECK(!mpp_unlabelled_category(d,d->node_count-1u));
    CHECK(mpp_panel_layout(NULL,NULL,&d->layout)==FALSE && !d->layout.loaded);
    pair_readable_and_order(d);pair_invalid_field_is_one_item(d);pair_ambiguous_or_missing_is_refused(d);
    pair_multiline_is_one_unreadable(d);pair_current_caption_and_paths(d);pair_schema_is_complete(d);
    pair_empty_fields_and_preorder(d);pair_content_entry_paths(d);pair_content_typed_public_text(d);
    printf("map_country_panel_selftest: %u checks PASS; native_calls=0 private_reads=%u\n",checks,private_reads);
    SecureZeroMemory(d,sizeof(*d));HeapFree(GetProcessHeap(),0,d);
    SecureZeroMemory(fixture,sizeof(*fixture));HeapFree(GetProcessHeap(),0,fixture);return 0;
}
