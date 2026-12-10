/* Własna pamięć i substytuty dwóch getterów. Bez EU5, hoveru, callbacków,
 * wyboru kraju lub payloadów konta. Ten test nie zastępuje próby NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define EU5ACCESS_MAP_OVERVIEW_SELFTEST
#define TEXT_VTABLE_RVA 0x630BC60u
typedef struct LoadGameVector {uintptr_t array;int32_t capacity,count;} LoadGameVector;
typedef struct MpCountrySource {BOOL loaded;} MpCountrySource;
typedef struct MapDocument {BOOL loaded;struct {uintptr_t model,record;uint32_t type;}vars;} MapDocument;
enum {MPP_OVERVIEW,MPP_DIPLOMACY,MPP_COUNTRY_INFO,MPP_CONTENT,MPP_DESCRIPTION};
typedef struct MpCountryPanelNode {
    uintptr_t widget,vtable,parent,context,array;
    uint32_t flags,alpha[2],capacity,count;unsigned slot;
} MpCountryPanelNode;
typedef struct MpCountryPanelLayout {uintptr_t country;uint32_t fullref;unsigned selected_tab;BOOL visible[5];} MpCountryPanelLayout;
typedef struct MpCountryPanelDocument {
    MpCountryPanelLayout layout;
    struct {MpCountryPanelNode identity;} node[6];
    unsigned node_count,count,omitted_category_counts;BOOL loaded;
} MpCountryPanelDocument;
typedef struct Fixture {
    _Alignas(8) unsigned char lobby[0x580],category[2][0x28],item[5][0x30];
    _Alignas(8) unsigned char widget[5][0x120],data[2][0xA0],records[2][64],concept[0x100],aux[0x60],payload[0x58];
    uintptr_t category_array[2],item_array[2][3],representation[2];
    MpCountryPanelLayout current_layout;
    MapDocument document;MpCountrySource source;MpCountryPanelDocument panel;
    _Alignas(8) char heap_name[1200],private_payload[64];
} Fixture;
static Fixture *fixture;
static const uintptr_t fixture_base=0x140000000ULL;
static unsigned checks,private_reads,concept_calls,name_calls,frees,mode,source_reads,change_source_read;
static BOOL document_ready,layout_ready,paths_ready,focused;
static BOOL change_second_source;
static LONG activation_disabled,pause_generation,navigation_paused;
static DWORD activation_thread;
static uint32_t category_type=825u,lobby_type=375u;
static uintptr_t validator;
static int32_t vb_adjustment=-8,vb_secondary=0xD0;
static void putp(void *at,uintptr_t value) {memcpy(at,&value,8);}
static void put32(void *at,uint32_t value) {memcpy(at,&value,4);}
static BOOL ld_pointer(uintptr_t p) {return p>=0x10000u && !(p&7u) && p<UINTPTR_MAX-0x10000u;}
static BOOL fixture_read_raw(uintptr_t at,void *out,SIZE_T size) {
    if(size==4 && at==fixture_base+0x83B4DF8u) {memcpy(out,&category_type,4);return TRUE;}
    if(size==4 && at==fixture_base+0x8416A04u) {memcpy(out,&lobby_type,4);return TRUE;}
    if(size==8 && at==fixture_base+0x6719DC0u) {memcpy(out,&validator,8);return TRUE;}
    if(size==4 && at==fixture_base+0x631B640u) {memcpy(out,&vb_adjustment,4);return TRUE;}
    if(size==4 && at==fixture_base+0x631B644u) {memcpy(out,&vb_secondary,4);return TRUE;}
    if(at>=fixture_base && at<fixture_base+0x9000000u) return FALSE;
    if(fixture && at>=(uintptr_t)fixture->private_payload &&
       at<(uintptr_t)fixture->private_payload+sizeof(fixture->private_payload)) {++private_reads;return FALSE;}
    SIZE_T got=0;BOOL ok=ReadProcessMemory(GetCurrentProcess(),(const void *)at,out,size,&got) && got==size;
    if(ok && fixture && at==(uintptr_t)fixture->lobby+0x560u && size==16u) {
        ++source_reads;
        if((change_second_source && source_reads==2u) || source_reads==change_source_read) {
            LoadGameVector v;memcpy(&v,out,16);v.count=1;memcpy(out,&v,16);
        }
    }
    return ok;
}
static BOOL fixture_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T size,SIZE_T *got) {
    (void)process;BOOL okay=fixture_read_raw((uintptr_t)at,out,size);if(got)*got=okay?size:0u;return okay;
}
#define ReadProcessMemory fixture_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {return rds_read(at,out,size);}
static BOOL ach_vt(uintptr_t model,unsigned rva) {uintptr_t vt=0;return read_exact(model,&vt,8) && vt==fixture_base+rva;}
static BOOL ok_game_code(uintptr_t p) {return p>=fixture_base && p<fixture_base+0x6000000u;}
static BOOL ld_vector(uintptr_t at,unsigned limit,unsigned stride,LoadGameVector *out) {
    LoadGameVector v={0};
    if(!out || !read_exact(at,&v,16) || v.count<0 || (unsigned)v.count>limit ||
       v.capacity<v.count || (v.count && (!ld_pointer(v.array) || v.array>UINTPTR_MAX-(uintptr_t)v.count*stride))) return FALSE;
    *out=v;return TRUE;
}
static BOOL mp_document_current(const MapDocument *doc) {
    return document_ready && doc && doc->loaded && doc->vars.model==(uintptr_t)fixture->lobby &&
        doc->vars.type==lobby_type && doc->vars.record==fixture->document.vars.record;
}
static BOOL mpp_panel_layout(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelLayout *out) {
    if(!layout_ready || !source || !source->loaded || !mp_document_current(doc)) return FALSE;
    *out=fixture->current_layout;return TRUE;
}
static unsigned mpp_path_node(const MpCountryPanelDocument *panel,const unsigned char *path,unsigned count) {
    static const unsigned char prefix[]={1,0,4,1};
    if(!panel || !panel->loaded || count<4u || memcmp(path,prefix,4)) return UINT32_MAX;
    if(count==4u) return 0u;
    if(path[4]<1u || path[4]>2u) return UINT32_MAX;
    if(count==5u) return 1u+2u*(path[4]-1u);
    if(count==7u && path[5]==0u && path[6]==1u) return 2u+2u*(path[4]-1u);
    return UINT32_MAX;
}
static BOOL mpp_node_path_current(const MpCountryPanelDocument *panel,unsigned node) {
    if(!paths_ready || !panel || !panel->loaded || node>=panel->node_count || node>=5u) return FALSE;
    const MpCountryPanelNode *n=&panel->node[node].identity;uintptr_t vt=0;uint32_t flags=0;
    return n->widget==(uintptr_t)fixture->widget[node] && read_exact(n->widget,&vt,8) && vt==n->vtable &&
        read_exact(n->widget+0xD8u,&flags,4) && flags==n->flags && !(flags&8u);
}
static BOOL mp_country_name_thread_ready(LONG generation) {
    return activation_thread==GetCurrentThreadId() && focused && !activation_disabled && !navigation_paused && pause_generation==generation;
}
static uintptr_t mco_fixture_concept(uintptr_t model) {
    if(rds_current)exit(3);
    if(model!=(uintptr_t)fixture->category[0] && model!=(uintptr_t)fixture->category[1]) exit(3);
    ++concept_calls;
    if(mode==10u) focused=FALSE;
    if(mode==15u) RaiseException(0xE0425505u,0,0,NULL);
    return mode==2u?0:(uintptr_t)fixture->concept;
}
static void *mco_fixture_name(uintptr_t model,unsigned char owned[16]) {
    if(rds_current)exit(3);
    if(model!=(uintptr_t)fixture->concept) exit(3);
    ++name_calls;
    if(!mode) {memcpy(owned,"Reformy",8);owned[15]=7;}
    else {
        const char *text=mode==4u?"":mode==5u?"\xC0\xAF":mode==6u?"\x15unknown":
            "Kategorie publiczne";
        strcpy(fixture->heap_name,text);uintptr_t pointer=(uintptr_t)fixture->heap_name;
        uint32_t length=(uint32_t)strlen(text),capacity=0x80000000u|sizeof(fixture->heap_name);
        if(mode==7u) capacity=0x80000001u;
        putp(owned,pointer);put32(owned+8u,length);put32(owned+12u,capacity);
    }
    if(mode==8u) InterlockedIncrement(&pause_generation);
    if(mode==9u) focused=FALSE;
    if(mode==11u) fixture->records[0][0x30u]=2u;
    if(mode==12u) putp(fixture->concept,0);
    if(mode==16u) RaiseException(0xE0425505u,0,0,NULL);
    return mode==3u?(void *)1:owned;
}
static void mco_fixture_free(void *pointer) {
    if(rds_current)exit(3);
    if(pointer!=fixture->heap_name) exit(3);
    ++frees;if(mode==13u) focused=FALSE;
}
static HMODULE fixture_module(const WCHAR *unused) {(void)unused;return(HMODULE)fixture_base;}
#define GetModuleHandleW fixture_module
#include "pdx_string.inc"
#include "map_country_public_text.inc"
#include "map_overview_categories.inc"
#undef GetModuleHandleW
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %u %s\n",__LINE__,#x);exit(1);}}while(0)
static void vector(void *at,uintptr_t array,int32_t capacity,int32_t count) {
    putp(at,array);put32((unsigned char *)at+8u,(uint32_t)capacity);put32((unsigned char *)at+12u,(uint32_t)count);
}
static void reset(void) {
    ZeroMemory(fixture,sizeof(*fixture));concept_calls=name_calls=frees=private_reads=source_reads=mode=change_source_read=0;
    activation_disabled=pause_generation=navigation_paused=0;activation_thread=GetCurrentThreadId();
    focused=document_ready=layout_ready=paths_ready=TRUE;change_second_source=FALSE;
    category_type=825u;lobby_type=375u;validator=fixture_base+0x6B3090u;vb_adjustment=-8;vb_secondary=0xD0;
    fixture->document.loaded=TRUE;fixture->document.vars.model=(uintptr_t)fixture->lobby;
    fixture->document.vars.record=(uintptr_t)fixture->lobby+0x100u;fixture->document.vars.type=lobby_type;
    fixture->source.loaded=TRUE;putp(fixture->lobby,fixture_base+0x6319598u);
    vector(fixture->lobby+0x560u,(uintptr_t)fixture->category_array,2,2);
    fixture->panel.loaded=TRUE;fixture->panel.node_count=5u;fixture->panel.count=3u;
    fixture->panel.omitted_category_counts=2u;fixture->panel.layout.country=0xAB000u;
    fixture->panel.layout.fullref=12u;fixture->panel.layout.visible[0]=TRUE;
    fixture->current_layout=fixture->panel.layout;
    for(unsigned n=0;n<5u;++n) {
        MpCountryPanelNode *node=&fixture->panel.node[n].identity;
        node->widget=(uintptr_t)fixture->widget[n];node->context=0x110000u;node->flags=0x4020u;
        node->alpha[0]=node->alpha[1]=0x3F800000u;
        node->vtable=fixture_base+(n && !(n&1u)?TEXT_VTABLE_RVA:0x6315CE8u);
        node->count=!n?3u:(n&1u)?1u:0u;
        putp(fixture->widget[n],node->vtable);put32(fixture->widget[n]+0xD8u,node->flags);
    }
    for(unsigned i=0;i<2u;++i) {
        fixture->category_array[i]=(uintptr_t)fixture->category[i];
        putp(fixture->category[i],fixture_base+0x639ECB8u);
        vector(fixture->category[i]+0x10u,(uintptr_t)fixture->item_array[i],(int32_t)i+2,(int32_t)i+2);
        for(unsigned j=0;j<i+2u;++j) {
            unsigned k=i?j+2u:j;fixture->item_array[i][j]=(uintptr_t)fixture->item[k];
            putp(fixture->item[k],fixture_base+0x639CB00u);fixture->item[k][0x18u]=(unsigned char)(i+1u);
        }
        putp(fixture->widget[1u+2u*i]+0xE8u,(uintptr_t)fixture->data[i]);
        vector(fixture->data[i]+0x90u,(uintptr_t)fixture->records[i],1,1);
        putp(fixture->records[i],fixture_base+0x75EFA00u);putp(fixture->records[i]+8u,(uintptr_t)fixture->category[i]);
        putp(fixture->records[i]+0x28u,fixture_base+0x15824B0u);
        fixture->records[i][0x30u]=3u;fixture->records[i][0x3Cu]=1u;put32(fixture->records[i]+0x38u,category_type);
    }
    putp(fixture->concept,fixture_base+0x6719DC0u);putp(fixture->concept+8u,fixture_base+0x631B640u);
    putp(fixture->concept+0xD8u,fixture_base+0x6722358u);
}
static BOOL snapshot(McoCatalogue *catalogue) {return mco_snapshot(&fixture->document,&fixture->source,&fixture->panel,catalogue);}
static BOOL current(const McoCatalogue *catalogue,unsigned index) {return mco_entry_current(&fixture->document,&fixture->source,&fixture->panel,catalogue,index);}
static BOOL name(const McoCatalogue *catalogue,WCHAR out[256]) {
    return mco_name_hwnd(&fixture->document,&fixture->source,&fixture->panel,catalogue,0,0,out);
}
int main(void) {
    fixture=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*fixture));
    McoCatalogue *catalogue=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*catalogue));
    if(!fixture || !catalogue) return 2;
    WCHAR out[256];reset();CHECK(snapshot(catalogue));CHECK(catalogue->loaded && catalogue->count==2u);
    CHECK(catalogue->entry[0].items.count==2 && catalogue->entry[1].items.count==3 && !concept_calls && !name_calls && !private_reads);
    CHECK(current(catalogue,0) && current(catalogue,1));CHECK(!current(catalogue,2));
    /* Dodanie publicznych pozycji do panelu nie zmienia wierszy/tożsamości. */
    fixture->panel.count=5u;fixture->panel.omitted_category_counts=0u;CHECK(current(catalogue,0));
    CHECK(name(catalogue,out));CHECK(!wcscmp(out,L"Reformy") && concept_calls==1u && name_calls==1u && !frees);
    CHECK(mco_name_diagnostic.failure==MCO_NAME_OK && mco_name_diagnostic.length==7u);
    reset();fixture->representation[0]=(uintptr_t)fixture->category[0];
    putp(fixture->records[0],fixture_base+0x75EFA00u+1u);putp(fixture->records[0]+8u,(uintptr_t)&fixture->representation[0]);
    CHECK(snapshot(catalogue) && current(catalogue,0));
    reset();fixture->item[0][0x18u]=4u;putp(fixture->item[0]+0x10u,(uintptr_t)fixture->payload);
    putp(fixture->payload+0x50u,(uintptr_t)fixture->aux);put32(fixture->aux+0x58u,1u);
    CHECK(snapshot(catalogue) && current(catalogue,0));put32(fixture->aux+0x58u,2u);CHECK(!current(catalogue,0));
    /* Brak dowodu, zły typ lub zmiana źródła nigdy nie wywołuje getterów. */
    for(unsigned failure=0;failure<21u;++failure) {
        reset();
        switch(failure) {
            case 0: document_ready=FALSE;break;
            case 1: layout_ready=FALSE;break;
            case 2: paths_ready=FALSE;break;
            case 3: fixture->current_layout.selected_tab=1u;break;
            case 4: category_type=0;break;
            case 5: putp(fixture->lobby,fixture_base+0x6329138u);break;
            case 6: put32(fixture->lobby+0x56Cu,0);break;
            case 7: put32(fixture->lobby+0x56Cu,33);break;
            case 8: fixture->category_array[1]=fixture->category_array[0];break;
            case 9: putp(fixture->records[0]+8u,(uintptr_t)fixture->category[1]);break;
            case 10: fixture->records[0][0x30u]=2u;break;
            case 11: fixture->records[0][0x3Cu]=0;break;
            case 12: putp(fixture->records[0],fixture_base+0x75EFB10u);break;
            case 13: putp(fixture->records[0]+0x28u,fixture_base+0x15803A0u);break;
            case 14: put32(fixture->records[0]+0x38u,826);break;
            case 15: put32(fixture->category[0]+0x1Cu,0);break;
            case 16: putp(fixture->item[0],fixture_base+0x639D8E8u);break;
            case 17: fixture->item[0][0x18u]=22u;break;
            case 18: change_second_source=TRUE;break;
            case 19: fixture->panel.node[0].identity.count=2u;break;
            default: put32(fixture->widget[2]+0xD8u,0x4038u);break;
        }
        CHECK(!snapshot(catalogue));CHECK(!catalogue->loaded && !catalogue->count && !concept_calls && !name_calls && !private_reads);
    }
    reset();CHECK(snapshot(catalogue));uintptr_t swap=fixture->category_array[0];
    fixture->category_array[0]=fixture->category_array[1];fixture->category_array[1]=swap;CHECK(!current(catalogue,0));
    reset();CHECK(snapshot(catalogue));fixture->item_array[0][1]=(uintptr_t)fixture->item[4];CHECK(!current(catalogue,0));
    reset();CHECK(snapshot(catalogue));fixture->panel.layout.fullref=13;CHECK(!current(catalogue,0));
    reset();CHECK(snapshot(catalogue));fixture->source.loaded=FALSE;CHECK(!current(catalogue,0));
    reset();CHECK(snapshot(catalogue));mode=1u;CHECK(name(catalogue,out));
    CHECK(!wcscmp(out,L"Kategorie publiczne") && concept_calls==1 && name_calls==1 && frees==1);
    const unsigned expected[]={MCO_NAME_CONCEPT,MCO_NAME_CALL_RETURN,MCO_NAME_EMPTY,MCO_NAME_UTF8,MCO_NAME_MARKUP,
        MCO_NAME_PDX,MCO_NAME_POST_THREAD,MCO_NAME_POST_THREAD,MCO_NAME_CURRENT,MCO_NAME_POST_CURRENT,
        MCO_NAME_POST_CURRENT,MCO_NAME_POST_THREAD};
    for(unsigned failure=2u;failure<=13u;++failure) {
        reset();CHECK(snapshot(catalogue));mode=failure;wcscpy(out,L"STARE");CHECK(!name(catalogue,out));
        CHECK(!out[0] && concept_calls==1u && mco_name_diagnostic.failure==expected[failure-2u]);
        CHECK(name_calls==(failure==2u || failure==10u?0u:1u));CHECK(frees==name_calls && !private_reads);
    }
    for(unsigned failure=0;failure<5u;++failure) {
        reset();CHECK(snapshot(catalogue));
        switch(failure) {
            case 0: putp(fixture->concept,fixture_base+0x6719DE0u);break;
            case 1: putp(fixture->concept+8u,fixture_base+0x631B648u);break;
            case 2: vb_adjustment=0;break;
            case 3: vb_secondary=0xD8;break;
            default: putp(fixture->concept+0xD8u,fixture_base+0x6722360u);break;
        }
        CHECK(!name(catalogue,out));CHECK(concept_calls==1u && !name_calls && !out[0] && mco_name_diagnostic.failure==MCO_NAME_CONCEPT);
    }
    for(unsigned failure=0;failure<4u;++failure) {
        reset();CHECK(snapshot(catalogue));
        if(failure==0) activation_thread=0;
        if(failure==1) navigation_paused=1;
        if(failure==2) focused=FALSE;
        if(failure==3) pause_generation=1;
        CHECK(!name(catalogue,out));CHECK(!out[0] && !concept_calls && !name_calls && mco_name_diagnostic.failure==MCO_NAME_THREAD);
    }
    reset();CHECK(snapshot(catalogue));mode=15u;CHECK(!name(catalogue,out));CHECK(activation_disabled && !name_calls && !frees && !out[0]);
    reset();CHECK(snapshot(catalogue));mode=16u;CHECK(!name(catalogue,out));CHECK(activation_disabled && name_calls==1 && frees==1 && !out[0]);
    reset();CHECK(snapshot(catalogue));validator=fixture_base+0x6B30A0u;CHECK(!name(catalogue,out) && !name_calls);
    CHECK(!mco_snapshot(&fixture->document,&fixture->source,&fixture->panel,NULL));
    CHECK(!mco_name_hwnd(&fixture->document,&fixture->source,&fixture->panel,catalogue,0,0,NULL));
    for(unsigned pass=1u;pass<=2u;++pass) {
        reset();change_source_read=pass+1u;memset(catalogue,0xCC,sizeof(*catalogue));
        CHECK(!snapshot(catalogue) && !catalogue->loaded && !catalogue->count && !rds_current);
        CHECK(rds_last.reason==6u && rds_last.pass==pass && !concept_calls && !name_calls);
        reset();CHECK(snapshot(catalogue));source_reads=0u;change_source_read=pass+1u;
        CHECK(!current(catalogue,0u) && !rds_current && rds_last.reason==6u && rds_last.pass==pass);
    }
    reset();CHECK(snapshot(catalogue));RdsScope *outer=rds_begin();CHECK(outer!=NULL);
    CHECK(!current(catalogue,0u) && rds_current==outer);CHECK(!snapshot(catalogue) && rds_current==outer);
    CHECK(!rds_finish(outer,FALSE) && !rds_current);
    printf("MAP_OVERVIEW_CATEGORIES checks=%u PASS; owned memory/native substitutes only\n",checks);
    SecureZeroMemory(catalogue,sizeof(*catalogue));HeapFree(GetProcessHeap(),0,catalogue);
    SecureZeroMemory(fixture,sizeof(*fixture));HeapFree(GetProcessHeap(),0,fixture);return 0;
}
