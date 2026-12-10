/* One finite metadata-only sample of five native SP country sort controls.
 * Uses the existing RPM scaffold, no PDB or foreign payload. No target
 * write, button event, getter invocation, input, game launch or retry. */
#define main lsort_legacy_main
#include "lobby_sp_extra_probe_20261018.c"
#undef main
typedef struct LsortKey {
    uintptr_t model,owner,string;uint32_t type;
    unsigned char tag,supplied,storage;
    unsigned public_key;
    BOOL name_match,owner_matches;
} LsortKey;
typedef struct LsortSample {
    MapDocument document;MpCountrySourceHeader source;
    MpPathNode holder,row;
    LspSample graph;
    LsortKey key[5];
    uintptr_t sort_function;
    unsigned active_key;uint32_t direction,dirty;
    uint64_t order_digest;
} LsortSample;
static const char *const lsort_names[5]={"name","difficulty","country_type","population","unique_content"};
/* Inspect bytes only at an exact public length, never emit string payload. */
static BOOL lsort_literal(uintptr_t at,const char *value,BOOL *equal) {
    signed char tag=0;uint32_t length=0;uintptr_t pointer=at;char bytes[16]={0};
    unsigned expected=(unsigned)strlen(value);*equal=FALSE;
    if(expected>=sizeof(bytes) || !ld_pointer(at) || at>UINTPTR_MAX-16u ||
       !read_exact(at+15u,&tag,1))return FALSE;
    if(tag>=0)length=(unsigned char)tag;
    else if(!read_exact(at,&pointer,8) || !read_exact(at+8u,&length,4) ||
            !ld_pointer(pointer) || length>4096u)return FALSE;
    if(length!=expected)return TRUE;
    if(pointer>UINTPTR_MAX-length-1u || !read_exact(pointer,bytes,length+1u) || bytes[length])return FALSE;
    *equal=!memcmp(bytes,value,length);return TRUE;
}
static BOOL lsort_public_key(uintptr_t string,unsigned *out) {
    for(unsigned i=0;i<6u;++i) {
        BOOL equal=FALSE;if(!lsort_literal(string,i<5u?lsort_names[i]:"",&equal))return FALSE;
        if(equal){*out=i;return TRUE;}
    }
    return FALSE;
}
static BOOL lsort_key(const LspNode *node,uintptr_t source,LsortKey *out) {
    if(!node || !out || !node->data)return FALSE;
    for(int32_t i=0;i<node->records.count;++i) {
        uintptr_t at=node->records.array+(uintptr_t)i*64u;uint32_t type=0;
        if(!read_exact(at+0x38u,&type,4))return FALSE;
        if(type!=155u)continue;
        if(out->type || !read_exact(at+0x30u,&out->tag,1) || !read_exact(at+0x3Cu,&out->supplied,1))return FALSE;
        out->type=type;
        if(out->tag==1u && out->supplied==1u) {
            uintptr_t reference=0;
            if(!read_exact(at,&out->model,8) || !ld_pointer(out->model) || out->model>UINTPTR_MAX-0x38u ||
               !read_exact(out->model+0x10u,&out->storage,1) || out->storage>1u ||
               !read_exact(out->model+0x30u,&out->owner,8))return FALSE;
            out->owner_matches=out->owner==source;out->string=out->model;
            if(out->storage==1u) {
                if(!read_exact(out->model,&reference,8) || !ld_pointer(reference) || reference>UINTPTR_MAX-0x28u)return FALSE;
                out->string=reference+0x18u;
            }
            if(!lsort_public_key(out->string,&out->public_key))return FALSE;
        }
    }
    return TRUE;
}
static BOOL lsort_sample(LsortSample *out) {
    MapDocument after={0};MpCountrySourceHeader source_after={0};uintptr_t pointers[1024]={0};
    if(!mp_snapshot(&out->document) || !mps_single_player(&out->document) ||
       !mp_country_source_header_read(&out->document,&out->source))return FALSE;
    if(out->source.source>UINTPTR_MAX-0x154u ||
       !read_exact(out->source.source_vtable+0x18u,&out->sort_function,8) || !lsp_in_image(out->sort_function) ||
       !lsort_public_key(out->source.source+0x128u,&out->active_key) ||
       !read_exact(out->source.source+0x138u,&out->direction,4) || out->direction>1u ||
       !read_exact(out->source.source+0x150u,&out->dirty,4))return FALSE;
    const MpPathNode *box=&out->source.list_box;
    if(box->count!=3u || !mp_path_node(box->child[1],box->address,out->source.context,
        UBER_WIDGET_VTABLE_RVA,2u,&out->holder) ||
       !mp_path_node(out->holder.child[1],out->holder.address,out->source.context,
        TESTER_ROW_VTABLE_RVA,5u,&out->row))return FALSE;
    out->graph.layout=out->document.layout;out->graph.vars=out->document.vars;
    out->graph.count=1u;LspNode *root=&out->graph.node[0];
    root->address=out->row.address;root->parent_index=UINT32_MAX;root->slot=1u;
    for(unsigned i=0;i<out->graph.count;++i) {
        LspNode *n=&out->graph.node[i];uintptr_t parent=i?out->graph.node[n->parent_index].address:out->holder.address;
        if(!lsp_node(&out->graph,n,parent))return FALSE;
        if(n->parent_index==0u) {
            if(n->slot>=5u || !n->button || !lsort_key(n,out->source.source,&out->key[n->slot]))return FALSE;
            out->key[n->slot].name_match=object_name_is(n->address,lsort_names[n->slot]);
            if(!out->key[n->slot].name_match)return FALSE;
        }
        if(!n->children_bounded || n->depth==LSP_DEPTH_LIMIT) {
            if(n->children.count)out->graph.limit_reached=TRUE;continue;
        }
        for(int32_t j=0;j<n->children.count;++j) {
            if(out->graph.count==LSP_NODE_LIMIT){out->graph.limit_reached=TRUE;break;}
            for(unsigned previous=0;previous<out->graph.count;++previous)
                if(out->graph.node[previous].address==n->child[j])return FALSE;
            LspNode *child=&out->graph.node[out->graph.count++];child->address=n->child[j];
            child->parent_index=i;child->slot=(unsigned)j;child->depth=n->depth+1u;
        }
    }
    out->order_digest=UINT64_C(14695981039346656037);
    for(unsigned first=0;first<(unsigned)out->source.count;) {
        unsigned count=(unsigned)out->source.count-first;if(count>1024u)count=1024u;
        if(!read_exact(out->source.array+(uintptr_t)first*8u,pointers,(SIZE_T)count*8u))return FALSE;
        for(unsigned i=0;i<count;++i) {
            if(!ld_pointer(pointers[i]))return FALSE;
            out->order_digest^=(uint64_t)pointers[i];out->order_digest*=UINT64_C(1099511628211);
        }
        first+=count;
    }
    SecureZeroMemory(pointers,sizeof(pointers));
    return mp_snapshot(&after) && !memcmp(&after,&out->document,sizeof(after)) &&
        mp_country_source_header_read(&after,&source_after) && !memcmp(&out->source,&source_after,sizeof(source_after));
}
#ifndef LSORT_METADATA_PROBE_NO_MAIN
int main(int argc,char **argv) {
    char *end=NULL;uint64_t creation=0;int result=2;FILETIME made,ended,kernel,user;
    HANDLE modules=INVALID_HANDLE_VALUE;MODULEENTRY32W module={0};LsortSample *sample=NULL;
    if(argc!=3)return 1;lsp_pid=(DWORD)strtoul(argv[1],&end,10);if(!lsp_pid || *end)return 1;
    creation=_strtoui64(argv[2],&end,10);if(!creation || *end)return 1;
    if(lsp_pid!=38748u || creation!=UINT64_C(134367496735580201))return 1;
    lsp_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,lsp_pid);
    if(!lsp_process)return 2;lsp_started=GetTickCount();
    if(!GetProcessTimes(lsp_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,lsp_pid);
    if(modules==INVALID_HANDLE_VALUE)goto done;module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(modules);modules=INVALID_HANDLE_VALUE;if(!matched)goto done;
    lsp_base=(uintptr_t)module.modBaseAddr;if(!exact_game_hash())goto done;lsp_started=GetTickCount();
    printf("LSORT_SCOPE pid=%lu creation=%llu input=0 native_calls=0 start=0 writes=0 symbols=0 private_payloads=0 max_ms=%u max_nodes=%u\n",
        (unsigned long)lsp_pid,(unsigned long long)creation,LSP_MAX_MS,LSP_NODE_LIMIT);
    sample=calloc(1,sizeof(*sample));if(!sample)goto done;RdsScope *scope=rds_begin();
    BOOL provisional=FALSE,valid=FALSE;if(!scope)goto done;
    __try {provisional=lsort_sample(sample);} __finally {valid=rds_finish(scope,provisional);}
    printf("LSORT_PROOF provisional=%u dependency_checked=%u ranges=%u bytes=%u reason=%u index=%u pass=%u\n",
        provisional,valid,rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(!valid || WaitForSingleObject(lsp_process,0)!=WAIT_TIMEOUT)goto done;
    printf("LSORT_SOURCE count=%d vt_rva=%llx order_digest=%llx list_known=%u list_visible=%u actor_permission=0\n",
        sample->source.count,lsp_rva(sample->source.source_vtable),(unsigned long long)sample->order_digest,
        sample->document.list_known,sample->document.list_visible);
    printf("LSORT_STATE active_public_key=%u direction=%u dirty=%u sort_target_rva=%llx\n",
        sample->active_key,sample->direction,sample->dirty,lsp_rva(sample->sort_function));
    for(unsigned i=0;i<5u;++i)printf("LSORT_KEY index=%u type=%u tag=%u supplied=%u model_present=%u storage=%u public_key=%u owner_matches_source=%u public_name_match=%u\n",
        i,sample->key[i].type,sample->key[i].tag,sample->key[i].supplied,!!sample->key[i].model,
        sample->key[i].storage,sample->key[i].public_key,sample->key[i].owner_matches,sample->key[i].name_match);
    lsp_print(&sample->graph);result=0;
done:
    printf("LSORT_END result=%d reads=%llu bytes=%llu elapsed_ms=%lu native_calls=0 private_payloads=0\n",
        result,(unsigned long long)lsp_reads,(unsigned long long)lsp_bytes,(unsigned long)(GetTickCount()-lsp_started));
    if(sample){SecureZeroMemory(sample,sizeof(*sample));free(sample);}
    if(modules!=INVALID_HANDLE_VALUE)CloseHandle(modules);CloseHandle(lsp_process);return result;
}
#endif
