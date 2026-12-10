#ifndef EU5ACCESS_MAP_COUNTRY_CONTENT
#define EU5ACCESS_MAP_COUNTRY_CONTENT
/* Read-only lobby Country source. Exact EXE contracts: targeted Ghidra
 * map-country-list-{api,descriptor}-contract and map-country-ref-ghidra,
 * corroborated by map-country-source-4688 and its reference/source proof.
 * Handler+F88 is the real source; the global8404990 fallback is not used.
 * No captions, account/editor payloads, native getters, selection or calls.
 * Each load takes two full samples; a navigation check reads one member.
 * Neither array membership nor these VTs establish country playability.
 */
#define MP_COUNTRY_LIMIT 4096u
#define MP_COUNTRY_RECORD_LIMIT 32u
/* The isolated fixture must intercept the first include through the real
 * Core include graph. Production still uses the unchanged RPM helper. */
#ifdef EU5ACCESS_MAP_COUNTRY_CONTENT_SELFTEST
static BOOL mpc_fixture_read_exact(uintptr_t address,void *out,SIZE_T size);
#define MPC_PREFIX_READ_EXACT mpc_fixture_read_exact
#else
#define MPC_PREFIX_READ_EXACT read_exact
#endif
typedef struct MpCountryMember {
    uintptr_t pointer,vtable,secondary;
    uint32_t fullref;
} MpCountryMember;
/* Identical prefix permits a small header stamp without putting the large
 * country array on the stack or reading it again on each arrow. +400 stays
 * metadata: capacity>=count is deliberately not inferred for this source. */
#define MP_COUNTRY_SOURCE_HEADER_FIELDS \
    uintptr_t handler,source,source_vtable,array,allocator; \
    uintptr_t owner,model,root,context,list,list_container; \
    uintptr_t sort_data,sort_record; \
    LoadGameVector sort_records; \
    MpPathNode list_box; \
    int32_t count,capacity_metadata; \
    uint32_t context_type,result_type,country_type,sort_type
typedef struct MpCountrySourceHeader { MP_COUNTRY_SOURCE_HEADER_FIELDS; } MpCountrySourceHeader;
typedef struct MpCountrySource {
    MP_COUNTRY_SOURCE_HEADER_FIELDS;
    MpCountryMember country[MP_COUNTRY_LIMIT];
    BOOL loaded;
} MpCountrySource;
#undef MP_COUNTRY_SOURCE_HEADER_FIELDS
_Static_assert(offsetof(MpCountrySource,country)==sizeof(MpCountrySourceHeader),
               "Country source header prefix");

static BOOL mp_country_type(uintptr_t field,uint32_t *out) {
    return out && read_exact(field,out,4) && *out && *out!=UINT32_MAX;
}
/* Direct supplied sort model only. Unknown records contribute their type
 * IDs to the search; their payload/tag/getter union is never evaluated. */
static BOOL mp_country_sort_record(const MpPathNode *node,uint32_t type,
                                   uintptr_t source,MpCountrySourceHeader *out) {
    uintptr_t data=0,again=0,record=0,value=0;LoadGameVector vector={0},repeat={0};
    unsigned char tag=0,supplied=0;
    if(!node || !out || !type || !read_exact(node->address+0xE8,&data,8) ||
       !ld_pointer(data) || data>UINTPTR_MAX-0xA0u ||
       !ld_vector(data+0x90,MP_COUNTRY_RECORD_LIMIT,64,&vector)) return FALSE;
    for(int32_t i=0;i<vector.count;++i) {
        uintptr_t at=vector.array+(uintptr_t)i*64u;uint32_t current=0;
        if(!read_exact(at+0x38,&current,4)) return FALSE;
        if(current!=type) continue;
        if(record || !read_exact(at+0x30,&tag,1) || tag!=1 ||
           !read_exact(at+0x3C,&supplied,1) || supplied!=1 ||
           !read_exact(at,&value,8) || value!=source) return FALSE;
        record=at;
    }
    uint32_t current=0;
    if(!record || !read_exact(node->address+0xE8,&again,8) || again!=data ||
       !ld_vector(data+0x90,MP_COUNTRY_RECORD_LIMIT,64,&repeat) ||
       memcmp(&vector,&repeat,sizeof(vector)) ||
       !read_exact(record+0x38,&current,4) || current!=type ||
       !read_exact(record+0x30,&tag,1) || tag!=1 ||
       !read_exact(record+0x3C,&supplied,1) || supplied!=1 ||
       !read_exact(record,&again,8) || again!=source) return FALSE;
    out->sort_data=data;out->sort_record=record;out->sort_records=vector;
    return TRUE;
}
/* Fresh complete controls/list path; unknown list visibility is acceptable
 * for this metadata source. No source header is trusted from stale GUI
 * addresses. The incoming document must still be the exact fresh document. */
static BOOL mp_country_source_header_read(const MapDocument *doc,MpCountrySourceHeader *out) {
    MpCountrySourceHeader h={0};MapDocument current={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    uintptr_t pointer=0;uint32_t type=0;unsigned char values[24]={0},repeat_values[24]={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || doc->count!=MP_ITEM_COUNT ||
       !mp_snapshot(&current) || memcmp(doc,&current,sizeof(current)) ||
       !current.layout.list || !current.layout.list_container ||
       current.layout.path[MPP_LIST].address!=current.layout.list ||
       !object_name_is(current.layout.list,"lobby_country_list")) return FALSE;
    h.handler=current.layout.proof.session.handler;
    h.owner=current.layout.proof.owner;h.model=current.layout.proof.model;
    h.root=current.layout.proof.root;h.context=current.layout.proof.context;
    h.list=current.layout.list;h.list_container=current.layout.list_container;
    if(!ld_pointer(h.handler) || h.handler>UINTPTR_MAX-0xF90u ||
       !mp_country_type(base+0x8352BA8u,&h.context_type) ||
       !mp_country_type(base+0x8354A54u,&h.result_type) ||
       !mp_country_type(base+0x835206Cu,&h.country_type) ||
       !mp_country_type(base+0x83B48A8u,&h.sort_type) ||
       h.context_type==h.result_type || h.context_type==h.country_type ||
       h.context_type==h.sort_type || h.result_type==h.country_type ||
       h.result_type==h.sort_type || h.country_type==h.sort_type ||
       !read_exact(h.handler+0xF88,&h.source,8) || !ld_pointer(h.source) ||
       h.source==base+0x8404990u || h.source>UINTPTR_MAX-0x410u ||
       !read_exact(h.source,&h.source_vtable,8) || h.source_vtable!=base+0x6390B08u)
        return FALSE;
    const MpPathNode *list=&current.layout.path[MPP_LIST];
    if(list->count!=1 ||
       !mp_path_node(list->child[0],h.list,h.context,0x630FE00u,3,&h.list_box) ||
       !mp_country_sort_record(&h.list_box,h.sort_type,h.source,&h) ||
       !MPC_PREFIX_READ_EXACT(h.source+0x3F8,values,sizeof(values))) return FALSE;
    /* Exactly the four public metadata fields, with no struct padding or
     * neighbouring payload. The second bounded read below checks all 24 bytes. */
    memcpy(&h.array,values,8);memcpy(&h.capacity_metadata,values+8,4);
    memcpy(&h.count,values+12,4);memcpy(&h.allocator,values+16,8);
    if(h.count<0 ||
       (unsigned)h.count>MP_COUNTRY_LIMIT ||
       (h.array && !ld_pointer(h.array)) ||
       (h.count && (!h.array || h.array>UINTPTR_MAX-(uintptr_t)h.count*8u))) return FALSE;
    if(!read_exact(h.handler+0xF88,&pointer,8) || pointer!=h.source ||
       !read_exact(h.source,&pointer,8) || pointer!=h.source_vtable ||
       !MPC_PREFIX_READ_EXACT(h.source+0x3F8,repeat_values,sizeof(repeat_values)) ||
       memcmp(values,repeat_values,sizeof(values)) ||
       !read_exact(base+0x8352BA8u,&type,4) || type!=h.context_type ||
       !read_exact(base+0x8354A54u,&type,4) || type!=h.result_type ||
       !read_exact(base+0x835206Cu,&type,4) || type!=h.country_type ||
       !read_exact(base+0x83B48A8u,&type,4) || type!=h.sort_type ||
       !mp_document_current(&current)) return FALSE;
    *out=h;return TRUE;
}
static BOOL mp_country_source_ready(const MapDocument *doc) {
    MpCountrySourceHeader first={0},second={0};
    return doc && doc->list_known && doc->list_visible && doc->vars.known && doc->vars.selected &&
        mp_country_source_header_read(doc,&first) && mp_country_source_header_read(doc,&second) &&
        !memcmp(&first,&second,sizeof(first));
}
static BOOL mp_country_member_read(const MpCountrySourceHeader *header,unsigned index,MpCountryMember *out) {
    MpCountryMember member={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);unsigned char prefix[20]={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));ZeroMemory(&member,sizeof(member));
    if(!header || header->count<0 || (unsigned)header->count>MP_COUNTRY_LIMIT ||
       index>=(unsigned)header->count || !ld_pointer(header->array) ||
       header->array>UINTPTR_MAX-(uintptr_t)header->count*8u ||
       !read_exact(header->array+(uintptr_t)index*8u,&member.pointer,8) ||
       !ld_pointer(member.pointer) || member.pointer>UINTPTR_MAX-0x14u ||
       !MPC_PREFIX_READ_EXACT(member.pointer,prefix,sizeof(prefix))) return FALSE;
    /* The full DWORD reference ends at byte 20; the following bytes are not
     * identity fields and are deliberately excluded from this RPM read. */
    memcpy(&member.vtable,prefix,8);memcpy(&member.secondary,prefix+8,8);
    memcpy(&member.fullref,prefix+16,4);
    if(member.vtable!=base+0x65E5DD0u || member.secondary!=base+0x65E7AA8u ||
       member.fullref==UINT32_MAX) return FALSE;
    /* Full ref zero is legal in this metadata contract; only UINT_MAX is the
     * confirmed invalid sentinel. Generation bits are never truncated. */
    *out=member;return TRUE;
}
static BOOL mp_country_source_sample(const MapDocument *doc,MpCountrySource *out) {
    MpCountrySourceHeader header={0},repeat={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mp_country_source_header_read(doc,&header)) return FALSE;
    memcpy(out,&header,sizeof(header));
    for(unsigned i=0;i<(unsigned)header.count;++i) {
        if(!mp_country_member_read(&header,i,&out->country[i])) return FALSE;
        for(unsigned j=0;j<i;++j)
            if(out->country[j].pointer==out->country[i].pointer ||
               out->country[j].fullref==out->country[i].fullref) return FALSE;
    }
    if(!mp_country_source_header_read(doc,&repeat) || memcmp(&header,&repeat,sizeof(header))) return FALSE;
    out->loaded=TRUE;return TRUE;
}
static BOOL mp_country_source_load(const MapDocument *doc,MpCountrySource *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc) return FALSE;
    MpCountrySource *sample=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*sample));
    if(!sample) return FALSE;
    BOOL ok=mp_country_source_sample(doc,&sample[0]) && mp_country_source_sample(doc,&sample[1]) &&
            !memcmp(&sample[0],&sample[1],sizeof(*sample));
    if(ok) *out=sample[0];
    SecureZeroMemory(sample,2u*sizeof(*sample));HeapFree(GetProcessHeap(),0,sample);
    return ok;
}
static BOOL mp_country_source_header_current(const MapDocument *doc,const MpCountrySource *source) {
    MpCountrySourceHeader first={0},second={0};
    return source && source->loaded && source->count>=0 && (unsigned)source->count<=MP_COUNTRY_LIMIT &&
        mp_country_source_header_read(doc,&first) && !memcmp(source,&first,sizeof(first)) &&
        mp_country_source_header_read(doc,&second) && !memcmp(&first,&second,sizeof(first));
}
static BOOL mp_country_member_current(const MapDocument *doc,const MpCountrySource *source,unsigned index) {
    MpCountrySourceHeader first={0},second={0};MpCountryMember member={0},again={0};
    return source && source->loaded && source->count>=0 && (unsigned)source->count<=MP_COUNTRY_LIMIT &&
        index<(unsigned)source->count && mp_country_source_header_read(doc,&first) &&
        !memcmp(source,&first,sizeof(first)) && mp_country_member_read(&first,index,&member) &&
        !memcmp(&member,&source->country[index],sizeof(member)) &&
        mp_country_member_read(&first,index,&again) && !memcmp(&member,&again,sizeof(member)) &&
        mp_country_source_header_read(doc,&second) && !memcmp(&first,&second,sizeof(first));
}
#undef MPC_PREFIX_READ_EXACT
#endif
