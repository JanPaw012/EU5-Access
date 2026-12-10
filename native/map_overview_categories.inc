#ifndef EU5ACCESS_MAP_OVERVIEW_CATEGORIES
#define EU5ACCESS_MAP_OVERVIEW_CATEGORIES
/* Podsumowanie, dokładny EXE C0DB...3683EF. Źródło GameLobby+560:
 * E30490 -> DCAB80; nie inny namespace z getterem E32C60/+90.
 * Rekord tag3: wyłącznie CPdxPtr/75EFA00 i ekstraktor15824B0.
 * RPM nie wywołuje getterów. GetConcept1573D10 oraz zwykła nazwa CB97B0
 * działają tylko na potwierdzonym wątku HWND, bez body tooltipu/hoveru.
 * Dowody: overview-unique-* i country-categories-overview-source560.
 */
#define MCO_LIMIT 32u
#define MCO_CATEGORY_LIMIT MCO_LIMIT
#define MCO_ITEM_LIMIT 1024u
#define MCO_NAME_CAPACITY 256u
#define MCO_UTF8_LIMIT 1023u
typedef struct McoCategoryProof {
    uintptr_t model,data,record,descriptor,representation,getter;
    LoadGameVector records,items;
    uintptr_t first_item,first_item_vtable,first_payload,kind_aux;
    uint64_t items_hash;
    uint32_t type,kind_aux_value;
    unsigned source_index,row_node,text_node;
    unsigned char kind;
    MpCountryPanelNode row,text;
} McoCategoryProof;
typedef struct McoCatalogue {
    MpCountryPanelLayout panel;
    uintptr_t game_lobby,game_lobby_record,game_lobby_vtable;
    uint32_t game_lobby_type,category_type;
    LoadGameVector source;
    McoCategoryProof entry[MCO_LIMIT];
    unsigned count;
    BOOL loaded;
} McoCatalogue;
/* Walidacja pojedynczej pozycji nie umieszcza całego katalogu na stosie. */
typedef struct McoOwnerProof {
    MpCountryPanelLayout panel;
    uintptr_t game_lobby,game_lobby_record,game_lobby_vtable;
    uint32_t game_lobby_type,category_type;
    LoadGameVector source;
    unsigned count;
} McoOwnerProof;
typedef struct McoConceptIdentity {
    uintptr_t model,primary,vbtable,secondary,validator,member;
    int32_t adjustment,secondary_offset;
} McoConceptIdentity;
enum { MCO_NAME_OK,MCO_NAME_THREAD,MCO_NAME_CURRENT,MCO_NAME_CONCEPT,
       MCO_NAME_CALL_RETURN,MCO_NAME_PDX,MCO_NAME_EMPTY,MCO_NAME_UTF8,
       MCO_NAME_MARKUP,MCO_NAME_POST_CURRENT,MCO_NAME_POST_THREAD,MCO_NAME_FAULT };
typedef struct McoNameDiagnostic { unsigned failure,length,tag15; } McoNameDiagnostic;
#ifndef MCO_HELPERS_ONLY
static McoNameDiagnostic mco_name_diagnostic;
#endif

/* Cały źródłowy wektor jest ograniczony, bez obcinania i bez stale ownera. */
static BOOL mco_owner_sample(const MapDocument *doc,const MpCountrySource *source,
                             const MpCountryPanelDocument *panel,McoOwnerProof *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),registered=0;
    uint32_t type=0;unsigned container;
    static const unsigned char path[]={1,0,4,1};
    if(!doc || !source || !panel || !out || !doc->loaded || !panel->loaded ||
       !mp_document_current(doc) || !mpp_panel_layout(doc,source,&out->panel) ||
       memcmp(&out->panel,&panel->layout,sizeof(out->panel)) ||
       out->panel.selected_tab!=MPP_OVERVIEW || !out->panel.visible[MPP_OVERVIEW] ||
       !read_exact(base+0x8416A04u,&type,4) || !type || type!=doc->vars.type ||
       !read_exact(base+0x83B4DF8u,&out->category_type,4) || !out->category_type ||
       out->category_type>0xFFFFu || out->category_type==type ||
       !ld_pointer(doc->vars.model) || doc->vars.model>UINTPTR_MAX-0x570u ||
       !read_exact(doc->vars.model,&registered,8) || registered!=base+0x6319598u ||
       !ld_vector(doc->vars.model+0x560u,MCO_LIMIT,8u,&out->source) ||
       out->source.count<=0 || out->source.capacity>4096 ||
       (container=mpp_path_node(panel,path,(unsigned)sizeof(path)))==UINT32_MAX ||
       !mpp_node_path_current(panel,container) ||
       panel->node[container].identity.count!=(unsigned)out->source.count+1u) return FALSE;
    out->game_lobby=doc->vars.model;out->game_lobby_record=doc->vars.record;
    out->game_lobby_vtable=registered;out->game_lobby_type=type;
    out->count=(unsigned)out->source.count;return TRUE;
}
static BOOL mco_category_sample(const MpCountryPanelDocument *panel,const McoOwnerProof *owner,
                                unsigned index,McoCategoryProof *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),again=0,model=0;
    unsigned char row_path[]={1,0,4,1,0},text_path[]={1,0,4,1,0,0,1};
    McoCategoryProof p={0};LoadGameVector repeat={0};unsigned char tag=0,supplied=0;
    if(!panel || !owner || !out || index>=owner->count || index>=MCO_LIMIT) return FALSE;
    ZeroMemory(out,sizeof(*out));row_path[4]=text_path[4]=(unsigned char)(index+1u);
    p.source_index=index;p.type=owner->category_type;
    p.row_node=mpp_path_node(panel,row_path,(unsigned)sizeof(row_path));
    p.text_node=mpp_path_node(panel,text_path,(unsigned)sizeof(text_path));
    if(p.row_node==UINT32_MAX || p.text_node==UINT32_MAX ||
       !mpp_node_path_current(panel,p.row_node) || !mpp_node_path_current(panel,p.text_node) ||
       !read_exact(owner->source.array+(uintptr_t)index*8u,&p.model,8) ||
       !ld_pointer(p.model) || p.model>UINTPTR_MAX-0x20u ||
       !ach_vt(p.model,0x639ECB8u)) return FALSE;
    p.row=panel->node[p.row_node].identity;p.text=panel->node[p.text_node].identity;
    if(p.row.vtable!=base+0x6315CE8u || p.row.count!=1u ||
       p.text.vtable!=base+TEXT_VTABLE_RVA || p.text.count ||
       !read_exact(p.row.widget+0xE8u,&p.data,8) || !ld_pointer(p.data) || p.data>UINTPTR_MAX-0xA0u ||
       !ld_vector(p.data+0x90u,1u,64u,&p.records) || p.records.count!=1) return FALSE;
    p.record=p.records.array;
    /* Najpierw tag/typ. +28 jest kodem tylko w tym potwierdzonym wariancie. */
    uint32_t type=0;
    if(!read_exact(p.record+0x38u,&type,4) || type!=p.type ||
       !read_exact(p.record+0x30u,&tag,1) || tag!=3u ||
       !read_exact(p.record+0x3Cu,&supplied,1) || supplied!=1u ||
       !read_exact(p.record,&p.descriptor,8) ||
       (p.descriptor&~(uintptr_t)1u)!=base+0x75EFA00u ||
       !read_exact(p.record+0x28u,&p.getter,8) || p.getter!=base+0x15824B0u) return FALSE;
    p.representation=p.record+8u;
    if((p.descriptor&1u) && (!read_exact(p.record+8u,&p.representation,8) ||
       !ld_pointer(p.representation) || p.representation>UINTPTR_MAX-8u)) return FALSE;
    if(!read_exact(p.representation,&model,8) || model!=p.model ||
       !ld_vector(p.model+0x10u,MCO_ITEM_LIMIT,8u,&p.items) || p.items.count<=0 ||
       p.items.capacity>4096) return FALSE;
    p.items_hash=0xCBF29CE484222325ULL;
    for(int32_t i=0;i<p.items.count;++i) {
        uintptr_t item=0;
        if(!read_exact(p.items.array+(uintptr_t)i*8u,&item,8) ||
           !ld_pointer(item) || item>UINTPTR_MAX-0x20u || !ach_vt(item,0x639CB00u)) return FALSE;
        p.items_hash=(p.items_hash^(uint64_t)item)*0x100000001B3ULL;
        if(!i) p.first_item=item;
    }
    /* Key switch1597C40 jest indeksowany signedBYTE bez bounds wewnętrznych. */
    if(!read_exact(p.first_item,&p.first_item_vtable,8) ||
       !read_exact(p.first_item+0x10u,&p.first_payload,8) ||
       !read_exact(p.first_item+0x18u,&p.kind,1) || p.kind>21u) return FALSE;
    if(p.kind==4u && (!ld_pointer(p.first_payload) || p.first_payload>UINTPTR_MAX-0x58u ||
       !read_exact(p.first_payload+0x50u,&p.kind_aux,8) || !ld_pointer(p.kind_aux) ||
       p.kind_aux>UINTPTR_MAX-0x5Cu || !read_exact(p.kind_aux+0x58u,&p.kind_aux_value,4))) return FALSE;
    if(!read_exact(p.row.widget+0xE8u,&again,8) || again!=p.data ||
       !ld_vector(p.data+0x90u,1u,64u,&repeat) || memcmp(&p.records,&repeat,sizeof(repeat)) ||
       !ld_vector(p.model+0x10u,MCO_ITEM_LIMIT,8u,&repeat) || memcmp(&p.items,&repeat,sizeof(repeat)) ||
       !mpp_node_path_current(panel,p.row_node) || !mpp_node_path_current(panel,p.text_node)) return FALSE;
    *out=p;return TRUE;
}
static BOOL mco_sample(const MapDocument *doc,const MpCountrySource *source,
                       const MpCountryPanelDocument *panel,McoCatalogue *out) {
    McoOwnerProof owner={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mco_owner_sample(doc,source,panel,&owner)) return FALSE;
    out->panel=owner.panel;out->game_lobby=owner.game_lobby;out->game_lobby_record=owner.game_lobby_record;
    out->game_lobby_vtable=owner.game_lobby_vtable;out->game_lobby_type=owner.game_lobby_type;
    out->category_type=owner.category_type;out->source=owner.source;out->count=owner.count;
    for(unsigned i=0;i<out->count;++i) {
        if(!mco_category_sample(panel,&owner,i,&out->entry[i])) return FALSE;
        for(unsigned j=0;j<i;++j) if(out->entry[j].model==out->entry[i].model) return FALSE;
    }
    MpCountryPanelLayout current={0};LoadGameVector again={0};
    if(!mp_document_current(doc) || !mpp_panel_layout(doc,source,&current) ||
       memcmp(&current,&out->panel,sizeof(current)) ||
       !ld_vector(out->game_lobby+0x560u,MCO_LIMIT,8u,&again) ||
       memcmp(&again,&out->source,sizeof(again))) return FALSE;
    out->loaded=TRUE;return TRUE;
}
static BOOL mco_catalogue_pair(const MapDocument *doc,const MpCountrySource *source,
                         const MpCountryPanelDocument *panel,McoCatalogue *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    McoCatalogue *samples=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*samples));
    if(!samples) return FALSE;
    BOOL ok=mco_sample(doc,source,panel,&samples[0]) && mco_sample(doc,source,panel,&samples[1]) &&
        !memcmp(&samples[0],&samples[1],sizeof(*samples));
    if(ok) *out=samples[0];
    SecureZeroMemory(samples,2u*sizeof(*samples));HeapFree(GetProcessHeap(),0,samples);return ok;
}
/* Strzałka: pełny owner/source order + wyłącznie bieżący wiersz/model, bez
 * budowy panelu i bez odczytu tekstów innych kategorii. */
static BOOL mco_entry_sample(const MapDocument *doc,const MpCountrySource *source,
                              const MpCountryPanelDocument *panel,const McoCatalogue *catalogue,
                              unsigned index) {
    McoOwnerProof owner={0},after={0};McoCategoryProof first={0},second={0};
    if(!catalogue || !catalogue->loaded || index>=catalogue->count || catalogue->count>MCO_LIMIT ||
       !mco_owner_sample(doc,source,panel,&owner) || owner.count!=catalogue->count ||
       owner.game_lobby!=catalogue->game_lobby || owner.game_lobby_record!=catalogue->game_lobby_record ||
       owner.game_lobby_vtable!=catalogue->game_lobby_vtable || owner.game_lobby_type!=catalogue->game_lobby_type ||
       owner.category_type!=catalogue->category_type || memcmp(&owner.source,&catalogue->source,sizeof(owner.source)) ||
       memcmp(&owner.panel,&catalogue->panel,sizeof(owner.panel))) return FALSE;
    for(unsigned i=0;i<catalogue->count;++i) {
        uintptr_t model=0;
        if(!read_exact(owner.source.array+(uintptr_t)i*8u,&model,8) || model!=catalogue->entry[i].model) return FALSE;
    }
    if(!mco_category_sample(panel,&owner,index,&first) ||
       memcmp(&first,&catalogue->entry[index],sizeof(first)) ||
       !mco_category_sample(panel,&owner,index,&second) || memcmp(&first,&second,sizeof(first)) ||
       !mco_owner_sample(doc,source,panel,&after) || memcmp(&owner,&after,sizeof(owner))) return FALSE;
    for(unsigned i=0;i<catalogue->count;++i) {
        uintptr_t model=0;
        if(!read_exact(after.source.array+(uintptr_t)i*8u,&model,8) || model!=catalogue->entry[i].model) return FALSE;
    }
    return mp_document_current(doc);
}
#include "map_overview_read_scope.inc"
#ifndef MCO_HELPERS_ONLY
/* Sonda RPM dołącza wyłącznie powyższe czytniki; nie kompiluje adapterów
 * native GetConcept/GetName ani ich cleanupu i predykatów wątku. */
static BOOL mco_concept_sample(uintptr_t model,McoConceptIdentity *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);McoConceptIdentity p={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));p.model=model;
    if(!ld_pointer(model) || model>UINTPTR_MAX-0xE0u ||
       !read_exact(model,&p.primary,8) || p.primary!=base+0x6719DC0u ||
       !read_exact(p.primary,&p.validator,8) || p.validator!=base+0x6B3090u ||
       !read_exact(model+8u,&p.vbtable,8) || p.vbtable!=base+0x631B640u ||
       !read_exact(p.vbtable,&p.adjustment,4) || p.adjustment!=-8 ||
       !read_exact(p.vbtable+4u,&p.secondary_offset,4) || p.secondary_offset!=0xD0 ||
       !read_exact(model+0xD8u,&p.secondary,8) || p.secondary!=base+0x6722358u ||
       !ok_game_code(p.validator) || !ok_game_code(base+0x1573D10u) ||
       !ok_game_code(base+0xCB97B0u) || !ok_game_code(base+0x5B09350u)) return FALSE;
    /* AdapterA6C160: canonical+8+vbtable[0], nie secondaryD8. */
    p.member=model+8u+(intptr_t)p.adjustment;*out=p;return TRUE;
}
static uintptr_t mco_concept_call(uintptr_t model) {
#ifdef EU5ACCESS_MAP_OVERVIEW_SELFTEST
    return mco_fixture_concept(model);
#else
    typedef void *(__fastcall *GetConcept)(void *);
    return (uintptr_t)((GetConcept)((uintptr_t)GetModuleHandleW(NULL)+0x1573D10u))((void *)model);
#endif
}
static void *mco_plain_name_call(uintptr_t model,unsigned char owned[16]) {
#ifdef EU5ACCESS_MAP_OVERVIEW_SELFTEST
    return mco_fixture_name(model,owned);
#else
    typedef void *(__fastcall *GetName)(void *,unsigned char *);
    return ((GetName)((uintptr_t)GetModuleHandleW(NULL)+0xCB97B0u))((void *)model,owned);
#endif
}
static void mco_name_free(void *allocation) {
#ifdef EU5ACCESS_MAP_OVERVIEW_SELFTEST
    mco_fixture_free(allocation);
#else
    typedef void (__fastcall *FreeOwned)(void *);
    ((FreeOwned)((uintptr_t)GetModuleHandleW(NULL)+0x5B09350u))(allocation);
#endif
}
static BOOL mco_name_hwnd(const MapDocument *doc,const MpCountrySource *source,
                          const MpCountryPanelDocument *panel,const McoCatalogue *catalogue,
                          unsigned index,LONG generation,WCHAR out[MCO_NAME_CAPACITY]) {
    _Alignas(16) unsigned char owned[16]={0};char bytes[MCO_UTF8_LIMIT+1u]={0},repeat[MCO_UTF8_LIMIT+1u]={0};
    WCHAR text[MCO_NAME_CAPACITY]={0};McoConceptIdentity before={0},after={0};
    uintptr_t concept=0;BOOL ok=FALSE;unsigned length=0;
    ZeroMemory(&mco_name_diagnostic,sizeof(mco_name_diagnostic));
    if(!out) return FALSE;
    out[0]=0;mco_name_diagnostic.failure=MCO_NAME_THREAD;
    if(!mp_country_name_thread_ready(generation)) return FALSE;
    mco_name_diagnostic.failure=MCO_NAME_CURRENT;
    if(!mco_entry_current(doc,source,panel,catalogue,index)) return FALSE;
    __try {
        __try {
            do {
                mco_name_diagnostic.failure=MCO_NAME_CONCEPT;
                concept=mco_concept_call(catalogue->entry[index].model);
                if(!mco_concept_sample(concept,&before) || !mco_concept_sample(concept,&after) ||
                   memcmp(&before,&after,sizeof(before))) break;
                mco_name_diagnostic.failure=MCO_NAME_CURRENT;
                if(!mp_country_name_thread_ready(generation) ||
                   !mco_entry_current(doc,source,panel,catalogue,index)) break;
                mco_name_diagnostic.failure=MCO_NAME_CALL_RETURN;
                if(mco_plain_name_call(before.member,owned)!=owned) break;
                mco_name_diagnostic.tag15=owned[15];mco_name_diagnostic.failure=MCO_NAME_PDX;
                if(!pdx_read_utf8((uintptr_t)owned,bytes,repeat,MCO_UTF8_LIMIT,&length)) break;
                mco_name_diagnostic.length=length;mco_name_diagnostic.failure=MCO_NAME_EMPTY;
                if(!length) break;
                mco_name_diagnostic.failure=MCO_NAME_UTF8;
                int written=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,text,MCO_NAME_CAPACITY);
                if(written<=1 || (unsigned)written>MCO_NAME_CAPACITY) break;
                mco_name_diagnostic.failure=MCO_NAME_MARKUP;
                if(!mpp_plain_public_text(text,MCO_NAME_CAPACITY) || !text[0]) break;
                mco_name_diagnostic.failure=MCO_NAME_POST_CURRENT;
                if(!mco_entry_current(doc,source,panel,catalogue,index) ||
                   !mco_concept_sample(concept,&after) || memcmp(&before,&after,sizeof(before))) break;
                mco_name_diagnostic.failure=MCO_NAME_POST_THREAD;
                if(!mp_country_name_thread_ready(generation)) break;
                ok=TRUE;
            } while(0);
        } __finally {
            mco_name_diagnostic.tag15=owned[15];
            if((signed char)owned[15]<0) {
                void *allocation=NULL;memcpy(&allocation,owned,8);
                if(allocation) mco_name_free(allocation);
            }
            SecureZeroMemory(owned,sizeof(owned));SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(repeat,sizeof(repeat));
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&activation_disabled,1);ok=FALSE;mco_name_diagnostic.failure=MCO_NAME_FAULT;
        SecureZeroMemory(owned,sizeof(owned));SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(repeat,sizeof(repeat));
    }
    if(ok && !mp_country_name_thread_ready(generation)) {ok=FALSE;mco_name_diagnostic.failure=MCO_NAME_POST_THREAD;}
    if(ok) {memcpy(out,text,(wcslen(text)+1u)*sizeof(*out));mco_name_diagnostic.failure=MCO_NAME_OK;}
    SecureZeroMemory(text,sizeof(text));return ok;
}
#endif /* !MCO_HELPERS_ONLY */
#endif
