/* Start45/91C9, PDB-free structural source metadata only. No TEXT/EDIT/body,
 * source model payload, native getter/call, input or target write. The typed
 * selected Country is proved by the production source/layout reader. New
 * relation/organization rows remain diagnostic candidates, not authorized
 * tooltip sources, until their separate logical membership is proved.
 * No result here certifies foreground, NativePick or a historical request. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define CDS45_PID 45604u
#define CDS45_CREATION UINT64_C(134368441771887268)
#define CDS45_EXE_BASE UINT64_C(140700125233152)
#define CDS45_EXE_SIZE 144310272u
#define CDS45_CORE_BASE UINT64_C(140714561568768)
#define CDS45_CORE_SIZE 8478720u
#define CDS45_MAX_MS 15000u
#define CDS45_MAX_READS 3000000u
#define CDS45_MAX_BYTES (96u*1024u*1024u)
#define CDS45_RECORD_LIMIT 32u
#define CDS45_CATEGORY_LIMIT 64u
static HANDLE cds45_process;
static uintptr_t cds45_base;
static DWORD cds45_started;
static uint64_t cds45_reads,cds45_bytes;
static BOOL cds45_budget_refused,cds45_own_read_refused;
static unsigned cds45_stage,cds45_failed_node;
static BOOL cds45_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;
    if(bytes && (at>UINTPTR_MAX-bytes ||
       (at<CDS45_CORE_BASE+CDS45_CORE_SIZE && at+bytes>CDS45_CORE_BASE))) {
        cds45_own_read_refused=TRUE;return FALSE;
    }
    if(++cds45_reads>CDS45_MAX_READS || bytes>CDS45_MAX_BYTES-cds45_bytes ||
       GetTickCount()-cds45_started>=CDS45_MAX_MS) {cds45_budget_refused=TRUE;return FALSE;}
    cds45_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD cds45_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(cds45_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() cds45_process
#define GetCurrentProcessId() CDS45_PID
#define GetModuleHandleW(x) ((HMODULE)cds45_base)
#define GetModuleFileNameW(m,p,c) cds45_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(cds45_process,a,b,c)
#define ReadProcessMemory cds45_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory

static BOOL cds45_modules(void) {
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,CDS45_PID);
    if(snapshot==INVALID_HANDLE_VALUE)return FALSE;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    unsigned games=0,cores=0;BOOL matched=TRUE;
    if(Module32FirstW(snapshot,&module))do {
        if(!_wcsicmp(module.szModule,L"eu5.exe")) {
            ++games;
            if((uint64_t)(uintptr_t)module.modBaseAddr!=CDS45_EXE_BASE ||
               module.modBaseSize!=CDS45_EXE_SIZE)matched=FALSE;
        }
        if(!_wcsicmp(module.szModule,L"EU5AccessCore.dll")) {
            ++cores;
            if((uint64_t)(uintptr_t)module.modBaseAddr!=CDS45_CORE_BASE ||
               module.modBaseSize!=CDS45_CORE_SIZE)matched=FALSE;
        }
    }while(Module32NextW(snapshot,&module));
    CloseHandle(snapshot);return matched && games==1u && cores==1u;
}
static unsigned cds45_rva(uintptr_t at) {
    return at>=cds45_base && at-cds45_base<CDS45_EXE_SIZE?(unsigned)(at-cds45_base):0u;
}
enum {CDS45_CLASS_UNKNOWN,CDS45_CLASS_CONTAINER,CDS45_CLASS_TEXT,CDS45_CLASS_IMAGE};
typedef struct Cds45Record {
    uint32_t type,descriptor_rva,getter_rva;
    unsigned char tag,supplied,descriptor_indirect,padding;
    BOOL descriptor_read,ui_action_type;unsigned known_type;
} Cds45Record;
typedef struct Cds45Node {
    MpCountryPanelNode identity;
    uintptr_t data,plain,definition;
    LoadGameVector records;
    Cds45Record record[CDS45_RECORD_LIMIT];
    unsigned parent,depth,kind;
    uint32_t raw_flags;
    BOOL structurally_visible,properties_read,record_headers_read;
} Cds45Node;
typedef struct Cds45Graph {
    uint32_t type[4]; /* GameLobby, RelationTypeItem, RelationDescItem, IO */
    uint32_t action_type;BOOL action_type_read;
    LoadGameVector organizations; /* header only: element stride not asserted */
    LoadGameVector categories,relations[CDS45_CATEGORY_LIMIT];
    uintptr_t category[CDS45_CATEGORY_LIMIT];
    Cds45Node node[MPP_NODE_LIMIT];
    unsigned count,candidates,record_count;
} Cds45Graph;
/* E305F0 and13B9DF0 return borrowed array wrappers over GameLobby+90 and
 * RelationTypeItem+50. Read only their headers and category member identities;
 * no getter is invoked. Country3891AD0's transient global result is NOT used.
 * The native row's union still needs an independently proved descriptor. */
static BOOL cds45_owner(const MapDocument *doc,Cds45Graph *graph) {
    static const unsigned globals[]={0x8416A04u,0x83B844Cu,0x841B4F8u,0x8350A50u};
    cds45_stage=10u;
    for(unsigned i=0;i<4u;++i) {
        if(!read_exact(cds45_base+globals[i],&graph->type[i],4) ||
           !graph->type[i] || graph->type[i]==UINT32_MAX)return FALSE;
        for(unsigned j=0;j<i;++j)if(graph->type[i]==graph->type[j])return FALSE;
    }
    graph->action_type_read=read_exact(cds45_base+0x8415CB8u,&graph->action_type,4);
    if(doc->vars.type!=graph->type[0] || !ach_vt(doc->vars.model,0x6319598u) ||
       doc->vars.model>UINTPTR_MAX-0x128u ||
       !ld_vector(doc->vars.model+0x90u,CDS45_CATEGORY_LIMIT,8u,&graph->categories))return FALSE;
    /* C2E770:8 independently returns model+108. Until the collection wrapper
     * contract is complete, inspect only its numeric vector header; stride1
     * is a minimal range check, NOT a claim about the native element type. */
    if(!ld_vector(doc->vars.model+0x108u,4096u,1u,&graph->organizations))return FALSE;
    if(graph->categories.count && !read_exact(graph->categories.array,graph->category,
        (SIZE_T)graph->categories.count*8u))return FALSE;
    for(int32_t i=0;i<graph->categories.count;++i) {
        uintptr_t model=graph->category[i];cds45_stage=11u;
        if(!ld_pointer(model) || model>UINTPTR_MAX-0x70u ||
           !ld_vector(model+0x50u,4096u,8u,&graph->relations[i]))return FALSE;
        for(int32_t j=0;j<i;++j)if(model==graph->category[j])return FALSE;
    }
    return TRUE;
}
static unsigned cds45_class(uintptr_t vtable) {
    if(vtable==cds45_base+TEXT_VTABLE_RVA)return CDS45_CLASS_TEXT;
    if(vtable==cds45_base+0x657F3A8u)return CDS45_CLASS_IMAGE;
    return mpp_container(vtable)?CDS45_CLASS_CONTAINER:CDS45_CLASS_UNKNOWN;
}
/* Only base-widget metadata is read. Unknown classes and every TEXT/EDIT
 * payload are leaves. Record unions are never interpreted or dereferenced. */
static BOOL cds45_metadata(Cds45Node *n,const Cds45Graph *graph) {
    cds45_stage=21u;
    if(!read_exact(n->identity.widget+0xD8u,&n->raw_flags,4))return FALSE;
    n->kind=cds45_class(n->identity.vtable);
    n->structurally_visible=mpp_node_visible(&n->identity);
    if(!n->structurally_visible || n->kind==CDS45_CLASS_UNKNOWN || n->kind==CDS45_CLASS_TEXT)return TRUE;
    cds45_stage=22u;
    if(!read_exact(n->identity.widget+0x1D0u,&n->plain,8) ||
       !read_exact(n->identity.widget+0x1D8u,&n->definition,8) ||
       !read_exact(n->identity.widget+0xE8u,&n->data,8))return FALSE;
    n->properties_read=TRUE;
    if(!n->data) {n->record_headers_read=TRUE;return TRUE;}
    cds45_stage=23u;
    if(!ld_pointer(n->data) || n->data>UINTPTR_MAX-0xA0u ||
       !ld_vector(n->data+0x90u,CDS45_RECORD_LIMIT,64u,&n->records))return FALSE;
    for(int32_t i=0;i<n->records.count;++i) {
        uintptr_t at=n->records.array+(uintptr_t)i*64u;Cds45Record *r=&n->record[i];
        cds45_stage=24u;
        if(!read_exact(at+0x38u,&r->type,4) || !read_exact(at+0x30u,&r->tag,1) ||
           !read_exact(at+0x3Cu,&r->supplied,1))return FALSE;
        for(unsigned k=0;k<4u;++k)if(r->type==graph->type[k])r->known_type=k+1u;
        r->ui_action_type=graph->action_type_read && graph->action_type &&
            graph->action_type!=UINT32_MAX && r->type==graph->action_type;
        if(r->tag==2u || r->tag==3u) {
            uintptr_t descriptor=0,getter=0;
            if(!read_exact(at,&descriptor,8) || !read_exact(at+0x28u,&getter,8))return FALSE;
            r->descriptor_rva=cds45_rva(descriptor&~(uintptr_t)1u);
            r->descriptor_indirect=(unsigned char)(descriptor&1u);
            r->getter_rva=cds45_rva(getter);r->descriptor_read=TRUE;
        }
    }
    n->record_headers_read=TRUE;return TRUE;
}
static BOOL cds45_walk(Cds45Graph *graph,const MpCountryPanelNode *identity,unsigned parent,unsigned depth) {
    uintptr_t children[MPP_CHILD_LIMIT]={0},repeat[MPP_CHILD_LIMIT]={0};MpCountryPanelNode after={0};
    cds45_stage=20u;
    if(!graph || !identity || depth>=MPP_DEPTH_LIMIT || graph->count>=MPP_NODE_LIMIT)return FALSE;
    for(unsigned i=0;i<graph->count;++i)if(graph->node[i].identity.widget==identity->widget)return FALSE;
    unsigned index=graph->count++;cds45_failed_node=index;
    Cds45Node *n=&graph->node[index];n->identity=*identity;n->parent=parent;n->depth=depth;
    if(!cds45_metadata(n,graph))return FALSE;
    graph->record_count+=(unsigned)n->records.count;
    if(n->properties_read && (n->plain || n->definition))++graph->candidates;
    if(n->structurally_visible && n->kind==CDS45_CLASS_CONTAINER) {
        cds45_stage=25u;
        if(identity->count && !read_exact(identity->array,children,(SIZE_T)identity->count*8u))return FALSE;
        for(unsigned i=0;i<identity->count;++i) {
            MpCountryPanelNode child={0};
            if(!mpp_node_read(children[i],identity->widget,identity->context,i,&child))return FALSE;
            for(unsigned j=0;j<i;++j)if(children[i]==children[j])return FALSE;
            if(!cds45_walk(graph,&child,index,depth+1u))return FALSE;
        }
        cds45_stage=26u;
        if(identity->count && (!read_exact(identity->array,repeat,(SIZE_T)identity->count*8u) ||
           memcmp(children,repeat,(SIZE_T)identity->count*8u)))return FALSE;
    }
    cds45_stage=27u;
    return mpp_node_read(identity->widget,identity->parent,identity->context,identity->slot,&after) &&
           !memcmp(identity,&after,sizeof(after));
}
static void cds45_print_path(const Cds45Graph *graph,unsigned index) {
    unsigned slots[MPP_DEPTH_LIMIT]={0},count=0;
    while(index!=UINT32_MAX && index<graph->count && count<MPP_DEPTH_LIMIT) {
        slots[count++]=graph->node[index].identity.slot;index=graph->node[index].parent;
    }
    for(unsigned i=count;i;--i)printf("%s%u",i==count?"":"/",slots[i-1]);
}
static BOOL cds45_round(unsigned round) {
    BOOL provisional=FALSE,coherent=FALSE;unsigned source_count=0;
    cds45_stage=1u;cds45_failed_node=UINT32_MAX;
    ZeroMemory(&rds_last,sizeof(rds_last));
    Cds45Graph *pair=calloc(2u,sizeof(*pair));MpCountrySource *source=calloc(1,sizeof(*source));
    MapDocument doc={0};MpCountryPanelLayout layout={0},after={0};MpCountryLocaleIdentity locale={0};
    if(!pair || !source)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    cds45_stage=2u;
    if(!mp_snapshot(&doc))goto finish;
    cds45_stage=3u;
    if(!mp_country_source_load(&doc,source) || !mpc_locale_read(&locale))goto finish;
    source_count=(unsigned)source->count;
    cds45_stage=4u;
    if(!mpp_panel_layout(&doc,source,&layout) || layout.selected_tab!=MPP_DIPLOMACY ||
       layout.native_page!=3u || !layout.visible[MPP_DIPLOMACY])goto finish;
    if(!cds45_owner(&doc,&pair[0]) || !cds45_owner(&doc,&pair[1]) ||
       memcmp(&pair[0],&pair[1],sizeof(*pair)))goto finish;
    if(!cds45_walk(&pair[0],&layout.page[MPP_DIPLOMACY],UINT32_MAX,0u) ||
       !cds45_walk(&pair[1],&layout.page[MPP_DIPLOMACY],UINT32_MAX,0u) ||
       memcmp(&pair[0],&pair[1],sizeof(*pair)))goto finish;
    cds45_stage=30u;
    if(!mp_document_current(&doc) || !mp_country_source_header_current(&doc,source) ||
       !mpc_locale_current(&locale) || !mpp_panel_layout(&doc,source,&after) ||
       memcmp(&layout,&after,sizeof(layout)))goto finish;
    provisional=TRUE;
finish:coherent=rds_finish(scope,provisional);
done:
    printf("CDS45_ROUND index=%u stage=%u node=%u observations_complete=%u coherent=%u final2=%u source_count=%u nodes=%u candidates=%u records=%u ranges=%u reason=%u pass=%u index_failure=%u logical_row_membership_proof=0 foreground_proof=0 activation_proof=0\n",
        round,cds45_stage,cds45_failed_node,provisional,coherent,coherent,source_count,
        pair?pair[0].count:0u,pair?pair[0].candidates:0u,pair?pair[0].record_count:0u,
        rds_last.ranges,rds_last.reason,rds_last.pass,rds_last.index);
    if(coherent) {
        printf("CDS45_OWNER round=%u game_type=%u relation_type=%u description_type=%u organization_type=%u categories=%d capacity=%d category_array_members=1 relation_headers_only=1 row_union_decoded=0\n",
            round,pair[0].type[0],pair[0].type[1],pair[0].type[2],pair[0].type[3],
            pair[0].categories.count,pair[0].categories.capacity);
        printf("CDS45_ORGANIZATIONS round=%u count=%d capacity=%d header_only=1 element_stride_proof=0 members_read=0 action_type_read=%u action_type=%u\n",
            round,pair[0].organizations.count,pair[0].organizations.capacity,pair[0].action_type_read,pair[0].action_type);
        for(int32_t i=0;i<pair[0].categories.count;++i)
            printf("CDS45_CATEGORY round=%u index=%d relations=%d capacity=%d full_relation_membership_read=0\n",
                round,i,pair[0].relations[i].count,pair[0].relations[i].capacity);
    }
    if(coherent)for(unsigned i=0;i<pair[0].count;++i) {
        const Cds45Node *n=&pair[0].node[i];
        printf("CDS45_NODE round=%u node=%u parent=%u kind=%u vt_rva=%X flags=%X masked_flags=%X alpha1=%u alpha2=%u count=%u capacity=%u structurally_visible=%u property_read=%u plain_present=%u custom_present=%u record_headers_read=%u records=%d path=",
            round,i,n->parent,n->kind,cds45_rva(n->identity.vtable),n->raw_flags,n->identity.flags,
            n->identity.alpha[0]==0x3F800000u,n->identity.alpha[1]==0x3F800000u,
            n->identity.count,n->identity.capacity,n->structurally_visible,n->properties_read,
            n->plain!=0,n->definition!=0,n->record_headers_read,n->records.count);
        cds45_print_path(&pair[0],i);putchar('\n');
        for(int32_t j=0;j<n->records.count;++j) {
            const Cds45Record *r=&n->record[j];
            printf("CDS45_RECORD round=%u node=%u slot=%d type=%u known_type=%u ui_action_type=%u tag=%u supplied=%u descriptor_read=%u descriptor_rva=%X indirect=%u getter_rva=%X payload_read=0\n",
                round,i,j,r->type,r->known_type,r->ui_action_type,r->tag,r->supplied,r->descriptor_read,r->descriptor_rva,
                r->descriptor_indirect,r->getter_rva);
        }
    }
    if(pair){SecureZeroMemory(pair,2u*sizeof(*pair));free(pair);}
    if(source){SecureZeroMemory(source,sizeof(*source));free(source);}
    SecureZeroMemory(&doc,sizeof(doc));SecureZeroMemory(&layout,sizeof(layout));SecureZeroMemory(&after,sizeof(after));
    return coherent;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--diplomacy-source-v45"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=CDS45_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=CDS45_CREATION || *end)return 1;
    cds45_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,CDS45_PID);
    if(!cds45_process)return 2;
    cds45_started=GetTickCount();cds45_base=(uintptr_t)CDS45_EXE_BASE;int result=2;
    FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(cds45_process,0)!=WAIT_TIMEOUT || !GetProcessTimes(cds45_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !cds45_modules() || !exact_game_hash())goto done;
    printf("CDS45_BEGIN session_pinned=1 installed_core=91C9 max_ms=%u max_reads=%u max_bytes=%u max_rounds=8 stop_coherent=2 max_nodes=%u max_records=%u page_slot=5 native_page=3 pdb=0 own_layout=0 text=0 editors=0 model_payload=0 tooltip_body=0 getters=0 native_calls=0 input=0 target_writes=0 foreground_proof=0 activation_proof=0\n",
        CDS45_MAX_MS,CDS45_MAX_READS,CDS45_MAX_BYTES,MPP_NODE_LIMIT,CDS45_RECORD_LIMIT);
    unsigned rounds=0,coherent=0;
    for(;rounds<8u && coherent<2u && GetTickCount()-cds45_started<CDS45_MAX_MS;++rounds) {
        if(cds45_round(rounds))++coherent;
        if(coherent<2u && rounds<7u)Sleep(25u);
    }
    if(WaitForSingleObject(cds45_process,0)!=WAIT_TIMEOUT || !cds45_modules() || !exact_game_hash() ||
       !GetProcessTimes(cds45_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("CDS45_END rounds=%u coherent=%u budget_refused=%u own_core_read_refused=%u elapsed_ms=%lu reads=%llu bytes=%llu session_post=1 exact_exe_post=1 loaded_core_post=1 logical_row_membership_proof=0 native_calls=0 input=0 target_writes=0\n",
        rounds,coherent,cds45_budget_refused,cds45_own_read_refused,(unsigned long)(GetTickCount()-cds45_started),
        (unsigned long long)cds45_reads,(unsigned long long)cds45_bytes);
    result=coherent==2u && !cds45_budget_refused && !cds45_own_read_refused?0:3;
done:CloseHandle(cds45_process);return result;
}
