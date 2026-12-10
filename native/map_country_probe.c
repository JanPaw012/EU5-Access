/* One bounded RPM-only pass over the live lobby countries source.
 * Exact PID+creation and EXE are mandatory. No game/native getter calls,
 * TEXT/EDIT/private payloads, input, hooks, writes, scans or persistent loop.
 * Sources: map-country-list-{api,descriptor}-contract-20261003 plus the
 * recorded open list path. The CPdxGuiDataModelCreation24 ABI proves the
 * container GetCountries result, NOT an arbitrary Country/tag2 record.
 * Country reference proof: map-country-ref-ghidra-20261003. Only the measured
 * inline descriptor75C47E8/getter393BB60 is resolved through DB83B3E58 with
 * exact full-ref equality and membership in the actual source array. Heap,
 * zero/UINT_MAX refs, unknown descriptors and default-country fallback are
 * outside this diagnostic scope. The native general resolver may accept a
 * zero ref; this tool deliberately does not extend the measured subset.
 * The dormant mcp_caption helper below is a separate, reviewable draft for
 * the resource-proven public Country.GetLongNameWithNoTooltip TEXT. main
 * does not invoke it: the current command still reads no TEXT/EDIT payload.
 * It cannot infer geography, playability, selection or viewport visibility.
 * Raw48 remains classified diagnostic metadata, not a container/view ABI.
 */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"

#define MCP_COUNTRY_LIMIT 4096u
#define MCP_GUI_LIMIT 256u
#define MCP_RECORD_LIMIT 32u
#define MCP_PATH_COUNT 6u
#define MCP_DATABASE_LIMIT 65536u
#define MCP_CAPTION_PATH_COUNT 8u
#define MCP_CAPTION_BYTES 1024u
enum { MCP_LISTBOX,MCP_SCROLLBOX,MCP_SCROLL,MCP_VIEWPORT,MCP_GRID,MCP_ROW };

typedef struct McpNode {
    uintptr_t address,vtable,parent,context,data,array,child[MCP_GUI_LIMIT];
    uint32_t flags,alpha[2],capacity,count;
} McpNode;
typedef struct McpRecord {
    uintptr_t data,record;
    LoadGameVector records;
    uint32_t types[MCP_RECORD_LIMIT],type;
    unsigned char tag,supplied;
    uint64_t word[6];
} McpRecord;
typedef struct McpCountry {
    uintptr_t address,vtable,secondary;
} McpCountry;
typedef struct McpReference {
    uintptr_t descriptor,getter,database,slots,slot,country,vtable,secondary,fallback;
    uint32_t reference,index,slot_count,full_reference,source_index;
    BOOL verified;
} McpReference;
typedef struct McpSnapshot {
    MapDocument map;
    McpNode path[MCP_PATH_COUNT];
    McpRecord sort,row;
    uintptr_t source,source_vtable,array,allocator;
    int32_t capacity_metadata,count;
    uint32_t context_type,result_type,country_type,sort_type;
    McpCountry country[MCP_COUNTRY_LIMIT];
    McpReference reference;
    BOOL row_present;
} McpSnapshot;
/* Public caption only, after exact row/ref/source membership. Kept separate
 * from the metadata command until parent review authorizes its invocation.
 * UTF8/raw UTF16 are not a speech formatter or a guessed markup grammar. */
typedef struct McpCaption {
    McpNode path[MCP_CAPTION_PATH_COUNT];
    McpRecord context[MCP_CAPTION_PATH_COUNT];
    McpReference reference;
    uintptr_t field;
    unsigned char header[16];
    unsigned length,utf16_length;
    char bytes[MCP_CAPTION_BYTES];
    WCHAR raw[MCP_CAPTION_BYTES];
    BOOL verified;
} McpCaption;

static SIZE_T mcp_image_size;
static BOOL mcp_number(const char *text,ULONGLONG limit,ULONGLONG *out) {
    ULONGLONG value=0;
    if(!text || !*text || !out) return FALSE;
    for(const char *p=text;*p;++p) {
        unsigned digit=(unsigned)(*p-'0');
        if(*p<'0' || *p>'9' || digit>limit || value>(limit-digit)/10u) return FALSE;
        value=value*10u+digit;
    }
    if(!value) return FALSE;
    *out=value;return TRUE;
}
static BOOL mcp_process(ULONGLONG creation) {
    FILETIME made,ended,kernel,user;
    return WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT &&
        GetProcessTimes(target_handle,&made,&ended,&kernel,&user) &&
        (((ULONGLONG)made.dwHighDateTime<<32)|made.dwLowDateTime)==creation;
}
static uintptr_t mcp_rva(uintptr_t value) {
    return value>=target_base && value-target_base<mcp_image_size?value-target_base:0;
}
/* Local child reader. Reads/stamps reciprocal structural metadata only;
 * unrelated siblings' caption/data/model payloads are never inspected. */
static BOOL mcp_node(uintptr_t address,uintptr_t parent,uintptr_t context,
                     unsigned vt,int expected,McpNode *out) {
    McpNode n={0};uint32_t raw=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(address) || address>UINTPTR_MAX-0x118u ||
       !read_exact(address,&n.vtable,8) || n.vtable!=target_base+vt ||
       !read_exact(address+0xF0,&n.parent,8) || n.parent!=parent ||
       !read_exact(address+0xE0,&n.context,8) || n.context!=context ||
       !read_exact(address+0xD8,&raw,4) || !read_exact(address+0x110,n.alpha,8) ||
       !read_exact(address+0xE8,&n.data,8) ||
       !read_exact(address+0xF8,&n.array,8) ||
       !read_exact(address+0x100,&n.capacity,4) ||
       !read_exact(address+0x104,&n.count,4) || n.count>MCP_GUI_LIMIT ||
       n.capacity<n.count || n.capacity>4096u ||
       (expected>=0 && n.count!=(uint32_t)expected) ||
       (n.array && !ld_pointer(n.array)) ||
       (n.count && (!n.array || n.array>UINTPTR_MAX-(uintptr_t)n.count*8u ||
        !read_exact(n.array,n.child,(SIZE_T)n.count*8u)))) return FALSE;
    n.address=address;n.flags=raw&0xFFFFFu;
    for(unsigned i=0;i<n.count;++i) {
        uintptr_t owner=0,child_vt=0;
        if(!ld_pointer(n.child[i]) || n.child[i]>UINTPTR_MAX-0xF8u ||
           !read_exact(n.child[i],&child_vt,8) || !child_vt ||
           !read_exact(n.child[i]+0xF0,&owner,8) || owner!=address) return FALSE;
        for(unsigned j=0;j<i;++j) if(n.child[i]==n.child[j]) return FALSE;
    }
    *out=n;return TRUE;
}
static BOOL mcp_child(const McpNode *parent,unsigned slot,uintptr_t context,
                      unsigned vt,int expected,McpNode *out) {
    return parent && slot<parent->count &&
        mcp_node(parent->child[slot],parent->address,context,vt,expected,out);
}
/* Only known record fields. Other records contribute numeric type IDs only.
 * For exact tag2 supplied Country, raw 0..2F is bounded diagnostic metadata,
 * with no pointee reads and no guessed packing/padding semantics. */
static BOOL mcp_record(const McpNode *node,uint32_t type,unsigned tag,McpRecord *out) {
    McpRecord record={0};unsigned matches=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!node || !type || !ld_pointer(node->data) || node->data>UINTPTR_MAX-0xA0u ||
       !ld_vector(node->data+0x90,MCP_RECORD_LIMIT,64,&record.records)) return FALSE;
    record.data=node->data;
    for(unsigned i=0;i<(unsigned)record.records.count;++i) {
        uintptr_t at=record.records.array+(uintptr_t)i*64u;
        if(!read_exact(at+0x38,&record.types[i],4)) return FALSE;
        if(record.types[i]!=type) continue;
        if(++matches!=1 || !read_exact(at+0x30,&record.tag,1) || record.tag!=tag ||
           !read_exact(at+0x3C,&record.supplied,1) || record.supplied!=1) return FALSE;
        record.record=at;record.type=type;
        if(tag==2) {
            if(!read_exact(at,record.word,sizeof(record.word))) return FALSE;
        } else if(!read_exact(at,&record.word[0],8) ||
                  !read_exact(at+0x28,&record.word[5],8)) return FALSE;
    }
    if(matches!=1) return FALSE;
    *out=record;return TRUE;
}
/* Mirrors only the proven inline branch of393BB60 and bounded numeric lookup
 * of745470, using RPM. Nothing calls either function. Slot+0 and descriptor
 * helpers are not evaluated; no Country fields beyond VTs/full ref+10 read.
 * A matching pointer alone does not prove a name or a playable country. */
static BOOL mcp_reference(const McpSnapshot *snapshot,McpReference *out) {
    McpReference r={0};uintptr_t again=0;uint32_t repeat=0;unsigned matches=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!snapshot || !snapshot->row_present || snapshot->row.tag!=2 ||
       snapshot->row.supplied!=1 || snapshot->row.type!=snapshot->country_type ||
       !read_exact(snapshot->row.record,&r.descriptor,8) ||
       r.descriptor!=target_base+0x75C47E8u || (r.descriptor&1u) ||
       r.descriptor!=(uintptr_t)snapshot->row.word[0] ||
       !read_exact(snapshot->row.record+0x28,&r.getter,8) ||
       r.getter!=target_base+0x393BB60u || r.getter!=(uintptr_t)snapshot->row.word[5] ||
       !read_exact(snapshot->row.record+8,&r.reference,4) || !r.reference ||
       r.reference==UINT32_MAX || r.reference!=(uint32_t)snapshot->row.word[1] ||
       !read_exact(target_base+0x83B3E58u,&r.database,8) || !ld_pointer(r.database) ||
       r.database>UINTPTR_MAX-0x40u ||
       !read_exact(r.database+0x30,&r.slots,8) || !ld_pointer(r.slots) ||
       !read_exact(r.database+0x3C,&r.slot_count,4) || !r.slot_count ||
       r.slot_count>MCP_DATABASE_LIMIT ||
       r.slots>UINTPTR_MAX-(uintptr_t)r.slot_count*16u ||
       !read_exact(target_base+0x8354508u,&r.fallback,8)) return FALSE;
    r.index=r.reference&0xFFFFFFu;
    if(r.index>=r.slot_count) return FALSE;
    r.slot=r.slots+(uintptr_t)r.index*16u;
    if(!read_exact(r.slot+8,&r.country,8) || !ld_pointer(r.country) ||
       r.country==r.fallback || r.country==target_base+0x8354508u ||
       r.country>UINTPTR_MAX-0x14u ||
       !read_exact(r.country,&r.vtable,8) || r.vtable!=target_base+0x65E5DD0u ||
       !read_exact(r.country+8,&r.secondary,8) || r.secondary!=target_base+0x65E7AA8u ||
       !read_exact(r.country+0x10,&r.full_reference,4) || r.full_reference!=r.reference) return FALSE;
    for(unsigned i=0;i<(unsigned)snapshot->count;++i) if(snapshot->country[i].address==r.country) {
        if(++matches!=1 || snapshot->country[i].vtable!=r.vtable ||
           snapshot->country[i].secondary!=r.secondary) return FALSE;
        r.source_index=i;
    }
    if(matches!=1 ||
       !read_exact(snapshot->row.record,&again,8) || again!=r.descriptor ||
       !read_exact(snapshot->row.record+8,&repeat,4) || repeat!=r.reference ||
       !read_exact(snapshot->row.record+0x28,&again,8) || again!=r.getter ||
       !read_exact(target_base+0x83B3E58u,&again,8) || again!=r.database ||
       !read_exact(r.database+0x30,&again,8) || again!=r.slots ||
       !read_exact(r.database+0x3C,&repeat,4) || repeat!=r.slot_count ||
       !read_exact(r.slot+8,&again,8) || again!=r.country ||
       !read_exact(r.country,&again,8) || again!=r.vtable ||
       !read_exact(r.country+8,&again,8) || again!=r.secondary ||
       !read_exact(r.country+0x10,&repeat,4) || repeat!=r.full_reference ||
       !read_exact(target_base+0x8354508u,&again,8) || again!=r.fallback) return FALSE;
    r.verified=TRUE;*out=r;return TRUE;
}
/* Only exact Country records are inspected beyond their type field. The
 * measured descendant records are tag0/non-supplied/null, inheriting the
 * supplied Country/tag2 from this same row. A nearer or foreign supplied
 * Country is refused; unrelated model payloads/getters are never read. */
static BOOL mcp_caption_context(const McpNode *node,uint32_t type,
                                unsigned expected,BOOL country_record,McpRecord *out) {
    McpRecord r={0};unsigned matches=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!node || !type || expected>MCP_RECORD_LIMIT) return FALSE;
    if(!node->data) return !expected && !country_record;
    if(!ld_pointer(node->data) || node->data>UINTPTR_MAX-0xA0u ||
       !ld_vector(node->data+0x90,MCP_RECORD_LIMIT,64,&r.records) ||
       (unsigned)r.records.count!=expected) return FALSE;
    r.data=node->data;
    for(unsigned i=0;i<(unsigned)r.records.count;++i) {
        uintptr_t at=r.records.array+(uintptr_t)i*64u;
        if(!read_exact(at+0x38,&r.types[i],4)) return FALSE;
        if(r.types[i]!=type) continue;
        if(++matches!=1 || !country_record ||
           !read_exact(at+0x30,&r.tag,1) || r.tag!=0 ||
           !read_exact(at+0x3C,&r.supplied,1) || r.supplied!=0 ||
           !read_exact(at,&r.word[0],8) || r.word[0]!=0) return FALSE;
        r.record=at;r.type=type;
    }
    if(matches!=(country_record?1u:0u)) return FALSE;
    *out=r;return TRUE;
}
/* Recorded public role: multiplayer_lobby.gui Country.GetLongNameWithNoTooltip
 * (resource header text), first actual TEXT1950 in the PID4688 tree.
 * row->0 VBOX->0 UBER->0 VBOX->0 UBER->0 BUTTON->1 UBER->0 ROW->0 TEXT.
 * Counts/VT/flags below are the measured structure, not a guessed search by
 * text and not an assertion about clipping. The generic BUTTON child0 TEXT
 * and other conditional fields are deliberately outside the read scope. */
static BOOL mcp_caption_sample(const McpSnapshot *snapshot,McpCaption *out) {
    static const unsigned slot[MCP_CAPTION_PATH_COUNT]={0,0,0,0,0,1,0,0};
    static const unsigned vt[MCP_CAPTION_PATH_COUNT]={
        0x630FE00u,0x6315CE8u,0x630FE00u,0x6315CE8u,
        0x631BF20u,0x6315CE8u,0x630F7E0u,0x630BC60u};
    static const unsigned count[MCP_CAPTION_PATH_COUNT]={1,1,2,1,2,1,2,1};
    static const unsigned flags[MCP_CAPTION_PATH_COUNT]={
        0x4020u,0x4020u,0x4020u,0x4020u,0x6000u,0x6020u,0x4020u,0x4020u};
    static const unsigned records[MCP_CAPTION_PATH_COUNT]={0,2,0,0,2,0,0,1};
    static const unsigned parent_slot[MCP_PATH_COUNT]={0,2,0,0,0,0};
    static const unsigned parent_vt[MCP_PATH_COUNT]={
        0x630FE00u,0x630FE00u,0x6319C88u,0x6315CE8u,0x6582C28u,0x6315CE8u};
    static const int parent_count[MCP_PATH_COUNT]={3,1,4,1,-1,2};
    McpReference repeat_ref={0};McpNode parent={0},fresh={0};McpRecord row={0};
    uintptr_t current_source=0,current_array=0,current_member=0;
    uint32_t current_type=0;int32_t current_count=0;
    unsigned char repeat_header[16];char repeat[MCP_CAPTION_BYTES];
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));ZeroMemory(repeat,sizeof(repeat));
    if(!snapshot || !snapshot->row_present || !snapshot->reference.verified ||
       !mp_document_current(&snapshot->map) ||
       !mcp_reference(snapshot,&out->reference) ||
       memcmp(&snapshot->reference,&out->reference,sizeof(out->reference)) ||
       !read_exact(snapshot->map.layout.proof.session.handler+0xF88,&current_source,8) ||
       current_source!=snapshot->source ||
       !read_exact(snapshot->source+0x3F8,&current_array,8) || current_array!=snapshot->array ||
       !read_exact(snapshot->source+0x404,&current_count,4) || current_count!=snapshot->count ||
       !read_exact(snapshot->array+(uintptr_t)out->reference.source_index*8u,&current_member,8) ||
       current_member!=out->reference.country ||
       !read_exact(target_base+0x835206Cu,&current_type,4) || current_type!=snapshot->country_type)
        return FALSE;
    const MpPathNode *list=&snapshot->map.layout.path[MPP_LIST];
    if(list->count!=1) return FALSE;
    for(unsigned i=0;i<MCP_PATH_COUNT;++i) {
        BOOL ok=i?mcp_child(&parent,parent_slot[i],snapshot->map.layout.proof.context,
                            parent_vt[i],parent_count[i],&fresh):
            mcp_node(list->child[0],list->address,snapshot->map.layout.proof.context,
                      parent_vt[i],parent_count[i],&fresh);
        if(!ok || memcmp(&fresh,&snapshot->path[i],sizeof(fresh))) return FALSE;
        parent=fresh;
    }
    if(!mcp_record(&parent,snapshot->country_type,2,&row) ||
       memcmp(&row,&snapshot->row,sizeof(row))) return FALSE;
    for(unsigned i=0;i<MCP_CAPTION_PATH_COUNT;++i) {
        BOOL inherited=i==1u || i==4u || i==7u;
        if(!mcp_child(&parent,slot[i],snapshot->map.layout.proof.context,vt[i],
                      (int)count[i],&out->path[i]) ||
           out->path[i].flags!=flags[i] ||
           !mcp_caption_context(&out->path[i],snapshot->country_type,records[i],
                                 inherited,&out->context[i])) return FALSE;
        parent=out->path[i];
    }
    if(parent.address>UINTPTR_MAX-0x3D8u) return FALSE;
    out->field=parent.address+0x3C8u;
    if(!read_exact(out->field,out->header,sizeof(out->header)) ||
       !pdx_read_utf8(out->field,out->bytes,repeat,MCP_CAPTION_BYTES-1u,&out->length) ||
       !out->length ||
       !read_exact(out->field,repeat_header,sizeof(repeat_header)) ||
       memcmp(out->header,repeat_header,sizeof(repeat_header))) return FALSE;
    int written=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,out->bytes,-1,
                                    out->raw,MCP_CAPTION_BYTES);
    if(written<2 || (unsigned)written>MCP_CAPTION_BYTES ||
       !mcp_reference(snapshot,&repeat_ref) ||
       memcmp(&out->reference,&repeat_ref,sizeof(repeat_ref)) ||
       !read_exact(snapshot->source+0x3F8,&current_array,8) || current_array!=snapshot->array ||
       !read_exact(snapshot->source+0x404,&current_count,4) || current_count!=snapshot->count ||
       !read_exact(snapshot->array+(uintptr_t)out->reference.source_index*8u,&current_member,8) ||
       current_member!=out->reference.country ||
       !mp_document_current(&snapshot->map)) return FALSE;
    out->utf16_length=(unsigned)written-1u;out->verified=TRUE;return TRUE;
}
/* Dormant comparative-probe draft: two complete structural/caption samples.
 * No call to a Country name getter, capital getter or geography method.
 * The source must already have passed the metadata command's two samples. */
static BOOL mcp_caption(const McpSnapshot *snapshot,McpCaption *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    McpCaption *sample=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*sample));
    if(!sample) return FALSE;
    BOOL ok=mcp_caption_sample(snapshot,&sample[0]) &&
            mcp_caption_sample(snapshot,&sample[1]) &&
            !memcmp(&sample[0],&sample[1],sizeof(*sample));
    if(ok) *out=sample[0];
    SecureZeroMemory(sample,2u*sizeof(*sample));HeapFree(GetProcessHeap(),0,sample);
    return ok;
}
static BOOL mcp_sample(McpSnapshot *out,const char **stage) {
    uintptr_t base=target_base;MapDocument again={0};
    if(!out || !stage) return FALSE;
    ZeroMemory(out,sizeof(*out));*stage="map_snapshot";
    if(!mp_snapshot(&out->map) || !out->map.loaded ||
       !out->map.layout.proof.owner || !out->map.layout.proof.session.handler ||
       !out->map.layout.list || !out->map.layout.list_container ||
       out->map.layout.path[MPP_LIST].address!=out->map.layout.list ||
       !object_name_is(out->map.layout.list,"lobby_country_list")) return FALSE;
    *stage="runtime_types";
    if(!read_exact(base+0x8352BA8u,&out->context_type,4) || !out->context_type ||
       !read_exact(base+0x8354A54u,&out->result_type,4) || !out->result_type ||
       !read_exact(base+0x835206Cu,&out->country_type,4) || !out->country_type ||
       !read_exact(base+0x83B48A8u,&out->sort_type,4) || !out->sort_type) return FALSE;
    *stage="handler_source";
    uintptr_t handler=out->map.layout.proof.session.handler;
    if(handler>UINTPTR_MAX-0xF90u || !read_exact(handler+0xF88,&out->source,8) ||
       !ld_pointer(out->source) || out->source==base+0x8404990u ||
       out->source>UINTPTR_MAX-0x410u || !read_exact(out->source,&out->source_vtable,8) ||
       out->source_vtable!=base+0x6390B08u) return FALSE;
    *stage="list_source_record";
    const MpPathNode *list=&out->map.layout.path[MPP_LIST];
    if(list->count!=1 || !mcp_node(list->child[0],list->address,list->context,
                                  0x630FE00u,3,&out->path[MCP_LISTBOX]) ||
       !mcp_record(&out->path[MCP_LISTBOX],out->sort_type,1,&out->sort) ||
       out->sort.word[0]!=(uint64_t)out->source) return FALSE;
    *stage="country_array_header";
    /* +400 is only stamped; no cap>=count guard until its specific semantics
     * are proved. RPM of the bounded contiguous range must succeed in full. */
    if(!read_exact(out->source+0x3F8,&out->array,8) ||
       !read_exact(out->source+0x400,&out->capacity_metadata,4) ||
       !read_exact(out->source+0x404,&out->count,4) || out->count<0 ||
       (unsigned)out->count>MCP_COUNTRY_LIMIT ||
       !read_exact(out->source+0x408,&out->allocator,8) ||
       (out->array && !ld_pointer(out->array)) ||
       (out->count && (!out->array || out->array>UINTPTR_MAX-(uintptr_t)out->count*8u))) return FALSE;
    *stage="country_members";
    for(unsigned i=0;i<(unsigned)out->count;++i) {
        McpCountry *country=&out->country[i];
        if(!read_exact(out->array+(uintptr_t)i*8u,&country->address,8) ||
           !ld_pointer(country->address) || country->address>UINTPTR_MAX-0x10u ||
           !read_exact(country->address,&country->vtable,8) || country->vtable!=base+0x65E5DD0u ||
           !read_exact(country->address+8,&country->secondary,8) || country->secondary!=base+0x65E7AA8u)
            return FALSE;
    }
    *stage="materialized_grid";
    uintptr_t context=out->map.layout.proof.context;
    if(!mcp_child(&out->path[MCP_LISTBOX],2,context,0x630FE00u,1,&out->path[MCP_SCROLLBOX]) ||
       !mcp_child(&out->path[MCP_SCROLLBOX],0,context,0x6319C88u,4,&out->path[MCP_SCROLL]) ||
       !mcp_child(&out->path[MCP_SCROLL],0,context,UBER_WIDGET_VTABLE_RVA,1,&out->path[MCP_VIEWPORT]) ||
       !mcp_child(&out->path[MCP_VIEWPORT],0,context,0x6582C28u,-1,&out->path[MCP_GRID])) return FALSE;
    if(out->path[MCP_GRID].count) {
        *stage="first_country_record";
        if(!mcp_child(&out->path[MCP_GRID],0,context,UBER_WIDGET_VTABLE_RVA,2,&out->path[MCP_ROW]) ||
           !mcp_record(&out->path[MCP_ROW],out->country_type,2,&out->row)) return FALSE;
        out->row_present=TRUE;
        *stage="first_country_inline_reference";
        if(!mcp_reference(out,&out->reference)) return FALSE;
    }
    *stage="repeat_source_headers";
    uintptr_t pointer=0;int32_t integer=0;uint32_t type=0;
    if(!read_exact(handler+0xF88,&pointer,8) || pointer!=out->source ||
       !read_exact(out->source,&pointer,8) || pointer!=out->source_vtable ||
       !read_exact(out->source+0x3F8,&pointer,8) || pointer!=out->array ||
       !read_exact(out->source+0x400,&integer,4) || integer!=out->capacity_metadata ||
       !read_exact(out->source+0x404,&integer,4) || integer!=out->count ||
       !read_exact(out->source+0x408,&pointer,8) || pointer!=out->allocator ||
       !read_exact(base+0x8352BA8u,&type,4) || type!=out->context_type ||
       !read_exact(base+0x8354A54u,&type,4) || type!=out->result_type ||
       !read_exact(base+0x835206Cu,&type,4) || type!=out->country_type ||
       !read_exact(base+0x83B48A8u,&type,4) || type!=out->sort_type) return FALSE;
    *stage="same_fresh_map";
    if(!mp_snapshot(&again) || memcmp(&out->map,&again,sizeof(again))) return FALSE;
    *stage="complete";return TRUE;
}
static void mcp_print_record(const char *kind,const McpRecord *record) {
    printf("MAP_COUNTRY_RECORD kind=%s data=%llx array=%llx capacity=%d count=%d record=%llx type=%u tag=%u supplied=%u\n",
        kind,(unsigned long long)record->data,(unsigned long long)record->records.array,
        record->records.capacity,record->records.count,(unsigned long long)record->record,
        record->type,record->tag,record->supplied);
    for(unsigned i=0;i<(unsigned)record->records.count;++i)
        printf("MAP_COUNTRY_RECORD_TYPE kind=%s index=%u type=%u other_payloads=0\n",kind,i,record->types[i]);
}
/* A failed supplied GUI record may leave a fully initialized typed source.
 * Diagnostic metadata only: do not evaluate a tag0 union or its getter. */
static void mcp_failure_source(const McpSnapshot *s) {
    if(!s || !s->source || s->source_vtable!=target_base+0x6390B08u)return;
    uintptr_t array=0,allocator=0;int32_t count=-1,capacity=0;
    BOOL header=read_exact(s->source+0x3F8,&array,8) && read_exact(s->source+0x400,&capacity,4) &&
        read_exact(s->source+0x404,&count,4) && read_exact(s->source+0x408,&allocator,8);
    printf("MAP_SOURCE_DIAGNOSTIC header_read=%d source=%llx vt_rva=%llx array=%llx count=%d capacity_metadata=%d allocator=%llx trusted_load=0\n",
        header,(unsigned long long)s->source,(unsigned long long)mcp_rva(s->source_vtable),
        (unsigned long long)array,count,capacity,(unsigned long long)allocator);
    const MpPathNode *list=&s->map.layout.path[MPP_LIST];MpPathNode box={0};uintptr_t data=0;
    LoadGameVector records={0};
    BOOL path=list->count==1 && mp_path_node(list->child[0],list->address,list->context,0x630FE00u,3,&box);
    BOOL vector=path && read_exact(box.address+0xE8,&data,8) && ld_pointer(data) &&
        ld_vector(data+0x90,MCP_RECORD_LIMIT,64,&records);
    printf("MAP_SORT_DIAGNOSTIC path=%d vector=%d type=%u record_count=%d payload_read=0\n",path,vector,s->sort_type,records.count);
    if(vector)for(int32_t i=0;i<records.count;++i) {
        uintptr_t record=records.array+(uintptr_t)i*64u;uint32_t type=0;unsigned char tag=255,supplied=255;
        if(!read_exact(record+0x38,&type,4) || type!=s->sort_type)continue;
        BOOL flags=read_exact(record+0x30,&tag,1) && read_exact(record+0x3C,&supplied,1);
        printf("MAP_SORT_FLAGS index=%d read=%d type=%u tag=%u supplied=%u payload_read=0 native_calls=0\n",i,flags,type,tag,supplied);
    }
}
/* Raw words are not a resolved view or an ID. Classification never follows
 * a pointer; no ASCII/UTF8 decoding or private/string payload is performed. */
static void mcp_print_packed(const McpSnapshot *snapshot) {
    const McpRecord *record=&snapshot->row;
    printf("MAP_COUNTRY_PACKED_BEGIN bytes=48 exact_element_type=1 supplied_country_tag2=1 interpreted_view=0 padding_semantics=unknown pointee_reads=0\n");
    for(unsigned i=0;i<6;++i) {
        uintptr_t value=(uintptr_t)record->word[i],rva=mcp_rva(value);
        const char *classification=rva?"exe_rva":ld_pointer(value)?"aligned_pointer":
            value<=UINT32_MAX?"numeric_u32":"opaque_u64";
        int member=-1;
        for(unsigned c=0;c<(unsigned)snapshot->count;++c)
            if(snapshot->country[c].address==value) {member=(int)c;break;}
        printf("MAP_COUNTRY_PACKED_WORD offset=%x class=%s value=%llx rva=%llx array_pointer_equal_index=%d\n",
            i*8u,classification,(unsigned long long)value,(unsigned long long)rva,member);
    }
    uintptr_t first=(uintptr_t)record->word[0];
    printf("MAP_COUNTRY_PACKED_END firstword_exact_container_descriptor=%d firstword_exact_creation_anytype=%d packed_view_abi_confirmed=0 native_calls=0\n",
        first==target_base+0x6245590u,(first&~(uintptr_t)1)==target_base+0x75C49B8u);
}
int main(int argc,char **argv) {
    ULONGLONG pid=0,creation=0;const char *stage="arguments";
    if(argc!=3 || !mcp_number(argv[1],UINT32_MAX,&pid) ||
       !mcp_number(argv[2],UINT64_MAX,&creation)) return 1;
    int result=2;McpSnapshot *snapshot=NULL;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle) return 2;
    stage="process";
    if(!mcp_process(creation)) goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(modules==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    if(matched) {target_base=(uintptr_t)module.modBaseAddr;mcp_image_size=module.modBaseSize;}
    CloseHandle(modules);stage="exact_exe";
    if(!matched || !exact_game_hash()) {result=4;goto done;}
    snapshot=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*snapshot));
    if(!snapshot) {result=5;goto done;}
    result=6;
    if(!mcp_process(creation) || !mcp_sample(&snapshot[0],&stage) ||
       !mcp_process(creation) || !mcp_sample(&snapshot[1],&stage)) goto done;
    stage="two_samples_stable";
    if(memcmp(&snapshot[0],&snapshot[1],sizeof(*snapshot)) || !mcp_process(creation)) {result=7;goto done;}
    const McpSnapshot *s=&snapshot[0];
    printf("MAP_COUNTRY_PROBE pid=%llu creation=%llu exact_exe=1 stable=1 samples=2 owner=%llx model=%llx handler=%llx root=%llx context=%llx list=%llx list_known=%d list_visible=%d native_calls=0 text_payloads=0 private_payloads=0 heap_scan=0\n",
        pid,creation,(unsigned long long)s->map.layout.proof.owner,(unsigned long long)s->map.layout.proof.model,
        (unsigned long long)s->map.layout.proof.session.handler,(unsigned long long)s->map.layout.proof.root,
        (unsigned long long)s->map.layout.proof.context,(unsigned long long)s->map.layout.list,
        s->map.list_known,s->map.list_visible);
    printf("MAP_COUNTRY_GLOBAL_TYPES context_8352BA8=%u result_8354A54=%u element_835206C=%u sort_83B48A8=%u\n",
        s->context_type,s->result_type,s->country_type,s->sort_type);
    printf("MAP_COUNTRY_SOURCE source=%llx vt_rva=%llx handler_F88_same=1 supplied_sort_same=1 fallback_used=0 array=%llx count=%d capacity_metadata=%d capacity_semantics_guard=0 allocator=%llx stride=8\n",
        (unsigned long long)s->source,(unsigned long long)mcp_rva(s->source_vtable),
        (unsigned long long)s->array,s->count,s->capacity_metadata,(unsigned long long)s->allocator);
    mcp_print_record("sort",&s->sort);
    for(unsigned i=0;i<(unsigned)s->count;++i)
        printf("MAP_COUNTRY_MEMBER index=%u address=%llx primary_rva=%llx secondary8_rva=%llx identity_only=1\n",
            i,(unsigned long long)s->country[i].address,(unsigned long long)mcp_rva(s->country[i].vtable),
            (unsigned long long)mcp_rva(s->country[i].secondary));
    for(unsigned i=0;i<MCP_PATH_COUNT;++i) if(s->path[i].address) {
        const McpNode *n=&s->path[i];
        printf("MAP_COUNTRY_PATH index=%u widget=%llx parent=%llx context=%llx vt_rva=%llx flags=%x alpha=%x,%x array=%llx capacity=%u count=%u\n",
            i,(unsigned long long)n->address,(unsigned long long)n->parent,(unsigned long long)n->context,
            (unsigned long long)mcp_rva(n->vtable),n->flags,n->alpha[0],n->alpha[1],
            (unsigned long long)n->array,n->capacity,n->count);
    }
    printf("MAP_COUNTRY_ROWS materialized=%u first_record_present=%d total_not_inferred_from_grid=1\n",
        s->path[MCP_GRID].count,s->row_present);
    if(s->row_present) {
        const McpReference *ref=&s->reference;
        mcp_print_record("first_country",&s->row);mcp_print_packed(s);
        printf("MAP_COUNTRY_REFERENCE verified=%d descriptor_rva=%llx getter_rva=%llx inline=1 ref=%x index=%u database=%llx slots=%llx slot_count=%u slot=%llx country=%llx primary_rva=%llx secondary8_rva=%llx full_ref=%x source_index=%u source_member_unique=1 fallback_used=0 names_read=0 playability_not_inferred=1 native_calls=0\n",
            ref->verified,(unsigned long long)mcp_rva(ref->descriptor),(unsigned long long)mcp_rva(ref->getter),
            ref->reference,ref->index,(unsigned long long)ref->database,(unsigned long long)ref->slots,
            ref->slot_count,(unsigned long long)ref->slot,(unsigned long long)ref->country,
            (unsigned long long)mcp_rva(ref->vtable),(unsigned long long)mcp_rva(ref->secondary),
            ref->full_reference,ref->source_index);
    }
    stage="final_process";
    result=mcp_process(creation)?0:8;
    printf("MAP_COUNTRY_END stable=1 process_same=%d native_calls=0 text_payloads=0 private_payloads=0 heap_scan=0\n",result==0);
done:
    if(result && snapshot && !strcmp(stage,"list_source_record"))mcp_failure_source(&snapshot[0]);
    if(result) printf("MAP_COUNTRY_FAILED stage=%s code=%d native_calls=0 text_payloads=0 private_payloads=0\n",stage,result);
    if(snapshot) {SecureZeroMemory(snapshot,2u*sizeof(*snapshot));HeapFree(GetProcessHeap(),0,snapshot);}
    CloseHandle(target_handle);target_handle=NULL;return result;
}
