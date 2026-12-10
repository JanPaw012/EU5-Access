/* Session60, 542F, clause16 after confirmed country selection. Derives only
 * from own V2 metadata scaffold; adds public widget-ID hashes and partial
 * current row-proof metadata. The existing Country proof may read its typed
 * reference identity; no other model payload, text, writes or native calls. */
/* V2: only the current map popup and its origin's physical ancestry.
 * Numeric metadata only; no TEXT/editor/model values, native calls, input,
 * target writes, PDB, heap scan, game start, install or production changes.
 * Known base-widget/data/record and tooltip cache offsets are from existing
 * LSP metadata and tte_root_prefab_bound contracts. VT is sufficient here;
 * static RTTI can be resolved separately against the exact EXE. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define MPO_PID 33068u
#define MPO_CREATION UINT64_C(134372727812195154)
#define MPO_MAX_MS 10000u
#define MPO_MAX_READS 200000u
#define MPO_MAX_BYTES (8u*1024u*1024u)
#define MPO_DEPTH_LIMIT 24u
#define MPO60_RECORD_LIMIT 16u
static HANDLE mpo_process;
static uintptr_t mpo_base;
static DWORD mpo_started;
static uint64_t mpo_reads,mpo_bytes;
static BOOL mpo_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if(++mpo_reads>MPO_MAX_READS || bytes>MPO_MAX_BYTES-mpo_bytes ||
       GetTickCount()-mpo_started>=MPO_MAX_MS)return FALSE;
    mpo_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD mpo_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(mpo_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() mpo_process
#define GetCurrentProcessId() MPO_PID
#define GetModuleHandleW(x) ((HMODULE)mpo_base)
#define GetModuleFileNameW(m,p,c) mpo_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(mpo_process,a,b,c)
#define ReadProcessMemory mpo_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
typedef struct MpoRecord {uint32_t type;unsigned char tag,supplied;} MpoRecord;
typedef struct MpoNode {
    uintptr_t address,vtable,parent,context,data,redirect;
    uint32_t flags,alpha[2];LoadGameVector children;
    AmBindingVector records,callbacks[6];MpoRecord record[MPO60_RECORD_LIMIT];
    unsigned matches,path_mask;unsigned char initialized;
    BOOL structure,edge,metadata,callback_schema,callback_metadata;
} MpoNode;
typedef struct MpoChain {MpoNode node[MPO_DEPTH_LIMIT];unsigned count,terminal;BOOL complete;} MpoChain;
typedef struct MpoSample {
    MapDocument document;
    LoadGameVector popup,special_children;
    uintptr_t special,window,origin,text_ref,definition,cached_widget,window_supply,supply_redirect;
    unsigned char explicit_candidate;
    MpoChain chain[2];unsigned special_matches;
    LwdSample identity[2];MpListPopupStamp row;BOOL row_ready;
    BOOL snapshot,popup_shape,special_member,cache_metadata,cache_equals_popup,supply_metadata,supply_equals_origin;
} MpoSample;
static unsigned long long mpo_rva(uintptr_t p) {return p>=mpo_base && p-mpo_base<0x10000000u?(unsigned long long)(p-mpo_base):0;}
/* Counts/headers only. No union values, callback functors/arguments, literals
 * or text are followed. Known BUTTON-only vectors are never guessed on UBER. */
static BOOL mpo_metadata(MpoNode *n) {
    if(!read_exact(n->address+0xE8u,&n->data,8))return FALSE;
    if(n->data) {
        if(!ld_pointer(n->data) || n->data>UINTPTR_MAX-0x102u ||
           !read_exact(n->data+0xF8u,&n->redirect,8) || !read_exact(n->data+0x101u,&n->initialized,1) ||
           !am_binding_vector(n->data+0x90u,MPO60_RECORD_LIMIT,64,-1,&n->records))return FALSE;
        for(int32_t i=0;i<n->records.count;++i) {
            uintptr_t at=n->records.array+(uintptr_t)i*64u;
            if(!read_exact(at+0x38u,&n->record[i].type,4) || !read_exact(at+0x30u,&n->record[i].tag,1) ||
               !read_exact(at+0x3Cu,&n->record[i].supplied,1))return FALSE;
        }
    }
    n->callback_schema=n->vtable==mpo_base+BUTTON_VTABLE_RVA;
    if(n->callback_schema) {
        const unsigned offsets[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
        for(unsigned i=0;i<6u;++i)if(!am_binding_vector(n->address+offsets[i],8u,72,-1,&n->callbacks[i]))return FALSE;
        n->callback_metadata=TRUE;
    }
    return TRUE;
}
/* Validate the full bounded sibling set and exactly one reciprocal edge.
 * Parent context is independently read by the next chain node. */
static BOOL mpo_edge(uintptr_t parent,uintptr_t child,LoadGameVector *vector,unsigned *matches) {
    NgLobbyChildren proof={0};*matches=0;
    if(!ng_lobby_children(parent,child,&proof) || !ld_vector(parent+0xF8u,NG_LOBBY_CHILD_LIMIT,8,vector) ||
       vector->array!=proof.array || (uint32_t)vector->count!=proof.count)return FALSE;
    for(unsigned i=0;i<proof.count;++i)if(proof.child[i]==child)++*matches;
    return *matches==1u;
}
static BOOL mpo_chain(const MapDocument *doc,uintptr_t first,MpoChain *out) {
    const NgLobbyProof *p=&doc->layout.proof;uintptr_t at=first;
    for(unsigned depth=0;depth<MPO_DEPTH_LIMIT && at;++depth) {
        for(unsigned i=0;i<out->count;++i)if(out->node[i].address==at){out->terminal=5u;return FALSE;}
        MpoNode *n=&out->node[out->count++];n->address=at;
        n->structure=ld_pointer(at) && at<=UINTPTR_MAX-0x118u && read_exact(at,&n->vtable,8) && mpo_rva(n->vtable) &&
            read_exact(at+0xF0u,&n->parent,8) && read_exact(at+0xE0u,&n->context,8) &&
            read_exact(at+0xD8u,&n->flags,4) && read_exact(at+0x110u,n->alpha,8);
        if(!n->structure){out->terminal=1u;return FALSE;}
        for(unsigned i=0;i<MP_PATH_LIMIT;++i)if(at==doc->layout.path[i].address)n->path_mask|=1u<<i;
        if(n->context!=p->context){out->terminal=2u;return FALSE;}
        n->metadata=mpo_metadata(n); /* Refusal retained as numeric metadata. */
        if(!n->parent){out->terminal=at==p->root?6u:7u;out->complete=TRUE;return TRUE;}
        n->edge=mpo_edge(n->parent,at,&n->children,&n->matches);
        if(!n->edge){out->terminal=3u;return FALSE;}
        if(at==p->owner){out->terminal=8u;out->complete=TRUE;return TRUE;}
        at=n->parent;
    }
    out->terminal=4u;return FALSE;
}
static int mpo_identity_read(void *opaque,uintptr_t at,void *out,size_t size) {
    (void)opaque;return read_exact(at,out,size);
}
static BOOL mpo_sample(MpoSample *s) {
    s->snapshot=mp_snapshot(&s->document);
    if(!s->snapshot || !s->document.loaded || s->document.count!=MP_ITEM_COUNT)return FALSE;
    const NgLobbyProof *p=&s->document.layout.proof;
    s->popup_shape=ld_vector(p->context+0x1C0u,1,32,&s->popup) && s->popup.count==1 && s->popup.capacity==1 &&
        read_exact(s->popup.array,&s->window,8) && ld_pointer(s->window) &&
        read_exact(s->popup.array+8u,&s->origin,8) && ld_pointer(s->origin) &&
        read_exact(s->popup.array+0x10u,&s->explicit_candidate,1) &&
        read_exact(p->context+0xE0u,&s->special,8) && ld_pointer(s->special);
    if(!s->popup_shape)return FALSE;
    s->special_member=mpo_edge(s->special,s->window,&s->special_children,&s->special_matches);
    (void)mpo_chain(&s->document,s->window,&s->chain[0]);
    (void)mpo_chain(&s->document,s->origin,&s->chain[1]);
    lwd_sample(mpo_identity_read,NULL,s->window,0,&s->identity[0]);
    lwd_sample(mpo_identity_read,NULL,s->origin,0,&s->identity[1]);
    s->row_ready=mp_lp_sample(&s->document,&s->row);
    /* Base widget tooltip metadata. The pointers themselves are never
     * dereferenced for text or serialized as model values. */
    s->cache_metadata=s->chain[1].count && s->chain[1].node[0].structure && s->chain[1].node[0].context==p->context &&
        s->origin<=UINTPTR_MAX-0x1E0u && read_exact(s->origin+0x1D0u,&s->text_ref,8) &&
        read_exact(s->origin+0x1D8u,&s->definition,8) &&
        (!s->definition || (ld_pointer(s->definition) && s->definition<=UINTPTR_MAX-0x60u &&
         read_exact(s->definition+0x58u,&s->cached_widget,8)));
    s->cache_equals_popup=s->cache_metadata && s->definition && s->cached_widget==s->window;
    s->supply_metadata=s->chain[0].count && s->chain[0].node[0].structure && s->chain[0].node[0].context==p->context &&
        s->window<=UINTPTR_MAX-0xF0u && read_exact(s->window+0xE8u,&s->window_supply,8) &&
        ld_pointer(s->window_supply) && s->window_supply<=UINTPTR_MAX-0x100u && read_exact(s->window_supply+0xF8u,&s->supply_redirect,8);
    s->supply_equals_origin=s->supply_metadata && s->supply_redirect==s->origin;
    return mp_document_current(&s->document); /* final2 belongs to outer scope */
}
static void mpo_print(unsigned sample,const MpoSample *s,BOOL provisional,BOOL coherent) {
    const MapLayout *l=&s->document.layout;
    printf("MPO60_SAMPLE sample=%u provisional=%u coherent=%u snapshot=%u popup_shape=%u popup_count=%d popup_capacity=%d explicit=%u special_member=%u special_matches=%u window=%llx origin=%llx special=%llx owner=%llx list=%llx list_container=%llx ranges=%u bytes=%u reason=%u index=%u pass=%u final_checks_required=2 activation_proof=0 foreground_proof=0 pause_proof=0\n",
        sample,provisional,coherent,s->snapshot,s->popup_shape,s->popup.count,s->popup.capacity,s->explicit_candidate,
        s->special_member,s->special_matches,(unsigned long long)s->window,(unsigned long long)s->origin,(unsigned long long)s->special,
        (unsigned long long)l->proof.owner,(unsigned long long)l->list,(unsigned long long)l->list_container,
        rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    printf("MPO60_CACHE sample=%u metadata=%u text_ref_present=%u definition_present=%u cached_present=%u cached_equals_popup=%u supply_metadata=%u supply_present=%u supply_redirect_present=%u supply_redirect_equals_origin=%u payloads=0\n",
        sample,s->cache_metadata,!!s->text_ref,!!s->definition,!!s->cached_widget,s->cache_equals_popup,
        s->supply_metadata,!!s->window_supply,!!s->supply_redirect,s->supply_equals_origin);
    unsigned path_count=0,data_count=0;
    for(unsigned i=0;i<MP_LP_PATH_COUNT;++i){path_count+=!!s->row.path[i].address;data_count+=!!s->row.data[i].data;}
    printf("MPO60_ROW sample=%u ready=%u source_header=%u special=%u window=%u origin=%u physical_nodes=%u data_nodes=%u window_vt=%llx window_flags=%x origin_vt=%llx origin_flags=%x window_data=%u country_reference=%u definition=%u cache_equal=%u special_children=%u typed_country_reference_only=1 values_exported=0\n",
        sample,s->row_ready,!!s->row.header.source,!!s->row.special,!!s->row.window,!!s->row.origin,path_count,data_count,
        mpo_rva(s->row.window_node.vtable),s->row.window_node.flags_raw,mpo_rva(s->row.path[0].vtable),s->row.path[0].flags_raw,
        !!s->row.window_data.data,!!s->row.reference.country,!!s->row.definition,
        !!s->row.cached && s->row.cached==s->row.window,s->row.special_children.count);
    for(unsigned role=0;role<2u;++role) {
        const LwdSample *id=&s->identity[role];
        printf("MPO60_ID sample=%u role=%u state=%u count=%u name_known=%u name_length=%u name_id=%llx vt_rva=%llx flags=%x parent=%llx context_equal=%u widget_text=0\n",
            sample,role,id->state,id->count,id->name_known,id->name_length,(unsigned long long)id->name_id,
            mpo_rva(id->node[0].vt),id->node[0].flags,(unsigned long long)id->node[0].parent,id->node[0].context==l->proof.context);
    }
    for(unsigned role=0;role<2u;++role) {
        const MpoChain *c=&s->chain[role];
        printf("MPO60_CHAIN sample=%u role=%u count=%u complete=%u terminal=%u role0_popup_role1_origin=1\n",sample,role,c->count,c->complete,c->terminal);
        for(unsigned i=0;i<c->count;++i) {
            const MpoNode *n=&c->node[i];
            printf("MPO60_NODE sample=%u role=%u depth=%u structure=%u address=%llx vt_rva=%llx parent=%llx context_equal=%u flags_raw=%x flags20=%x alpha0=%x alpha1=%x edge=%u edge_matches=%u parent_children=%d path_mask=%x is_owner=%u is_list=%u is_list_container=%u is_special=%u is_root=%u metadata=%u data_present=%u data_initialized=%u redirect_present=%u redirect_is_parent=%u redirect_is_origin=%u records=%d callback_schema=%u callback_metadata=%u\n",
                sample,role,i,n->structure,(unsigned long long)n->address,mpo_rva(n->vtable),(unsigned long long)n->parent,
                n->context==l->proof.context,n->flags,n->flags&0xFFFFFu,n->alpha[0],n->alpha[1],n->edge,n->matches,n->children.count,
                n->path_mask,n->address==l->proof.owner,n->address==l->list,n->address==l->list_container,n->address==s->special,
                n->address==l->proof.root,n->metadata,!!n->data,n->initialized,!!n->redirect,n->redirect==n->parent,n->redirect==s->origin,
                n->records.count,n->callback_schema,n->callback_metadata);
            if(n->metadata)for(int32_t r=0;r<n->records.count;++r)printf("MPO60_RECORD sample=%u role=%u depth=%u index=%d type=%u tag=%u supplied=%u values_read=0\n",
                sample,role,i,r,n->record[r].type,n->record[r].tag,n->record[r].supplied);
            if(n->callback_metadata)for(unsigned group=0;group<6u;++group)
                printf("MPO60_CALLBACK_COUNT sample=%u role=%u depth=%u group=%u count=%d bodies_read=0\n",sample,role,i,group,n->callbacks[group].count);
        }
    }
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--popup-origin-60"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=MPO_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=MPO_CREATION || *end)return 1;
    mpo_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,MPO_PID);
    if(!mpo_process)return 2;mpo_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(mpo_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,MPO_PID);if(modules==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(modules);if(!matched)goto done;mpo_base=(uintptr_t)module.modBaseAddr;if(!exact_game_hash())goto done;
    mpo_started=GetTickCount();unsigned samples=0,coherent_count=0;
    printf("MPO60_BEGIN pid=%u creation=%llu exact_exe=1 max_samples=2 max_depth=%u max_parent_children=%u max_records=%u max_ms=%u max_reads=%u max_bytes=%u text_payloads=0 typed_country_reference_only=1 model_payloads_exported=0 native_calls=0 target_writes=0 input=0 heap_scan=0\n",
        MPO_PID,(unsigned long long)creation,MPO_DEPTH_LIMIT,NG_LOBBY_CHILD_LIMIT,MPO60_RECORD_LIMIT,MPO_MAX_MS,MPO_MAX_READS,MPO_MAX_BYTES);
    for(unsigned i=0;i<2u && GetTickCount()-mpo_started<9000u;++i) {
        MpoSample *s=calloc(1,sizeof(*s));if(!s)goto done;
        RdsScope *scope=rds_begin();BOOL provisional=FALSE,coherent=FALSE;
        if(scope){__try {provisional=mpo_sample(s);} __finally {coherent=rds_finish(scope,provisional);}}
        ++samples;if(coherent)++coherent_count;mpo_print(i,s,provisional,coherent);
        SecureZeroMemory(s,sizeof(*s));free(s);if(i==0u)Sleep(100u);
    }
    if(WaitForSingleObject(mpo_process,0)!=WAIT_TIMEOUT || !exact_game_hash() ||
       !GetProcessTimes(mpo_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("MPO60_END samples=%u coherent=%u elapsed_ms=%lu reads=%llu bytes=%llu exact_exe_post=1 session_post=1 payloads=0 native_calls=0 target_writes=0\n",
        samples,coherent_count,(unsigned long)(GetTickCount()-mpo_started),(unsigned long long)mpo_reads,(unsigned long long)mpo_bytes);
    result=samples?0:2;
done:CloseHandle(mpo_process);return result;
}
