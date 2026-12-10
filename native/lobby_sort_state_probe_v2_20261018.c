/* Finite pure metadata proof of the native sort vector alias and defaults.
 * No sort, event, getter, GUI traversal scan, payload or target write. */
#define LSORT_METADATA_PROBE_NO_MAIN
#include "lobby_sort_probe_20261018.c"
#undef LSORT_METADATA_PROBE_NO_MAIN
#if defined(LSORT_STATE_V3) || defined(LSORT_STATE_V4)
#define LSORT_V2_KEY_COUNT 16u
#ifdef LSORT_STATE_V4
#define LSORT_STATE_LABEL "LSORT_V4"
#else
#define LSORT_STATE_LABEL "LSORT_V3"
#endif
#else
#define LSORT_V2_KEY_COUNT 5u
#define LSORT_STATE_LABEL "LSORT_V2"
#endif
typedef struct LsortStateV2 {
    MapDocument document;
    MpCountrySourceHeader source;
    uintptr_t vector,key_array;
    int32_t key_count;
    unsigned active,public_key[LSORT_V2_KEY_COUNT];
    uint32_t direction,dirty,default_direction[LSORT_V2_KEY_COUNT];
    unsigned char storage[LSORT_V2_KEY_COUNT];
    BOOL vector_matches,vector_pointer,vector_array_matches,vector_count_matches,owner_matches[LSORT_V2_KEY_COUNT];
    BOOL public_known[LSORT_V2_KEY_COUNT];
    uintptr_t known_model[5];
    unsigned stage,key_substage[LSORT_V2_KEY_COUNT];
} LsortStateV2;
#ifdef LSORT_STATE_V4
static BOOL lsort_state_known_models(LsortStateV2 *s) {
    MpPathNode holder={0},row={0};const MpPathNode *box=&s->source.list_box;
    if(box->count!=3u || !mp_path_node(box->child[1],box->address,s->source.context,UBER_WIDGET_VTABLE_RVA,2u,&holder) ||
       !mp_path_node(holder.child[1],holder.address,s->source.context,TESTER_ROW_VTABLE_RVA,5u,&row))return FALSE;
    for(unsigned i=0;i<5u;++i) {
        s->stage=10u+i;MpPathNode button={0};StBindingNode model={0};
        if(!mp_path_node(row.child[i],row.address,s->source.context,BUTTON_VTABLE_RVA,1u,&button) ||
           !object_name_is(button.address,lsort_names[i]) || !st_binding_node(button.address,0,155u,&model) ||
           model.context!=s->source.context || model.tag!=1u || model.supplied!=1u || !ld_pointer(model.value))return FALSE;
        s->known_model[i]=model.value;
        for(unsigned j=0;j<i;++j)if(s->known_model[j]==s->known_model[i])return FALSE;
    }
    return TRUE;
}
#endif
static BOOL lsort_state_v2_sample(LsortStateV2 *s) {
    MapDocument after={0};MpCountrySourceHeader source_after={0};uintptr_t array=0;int32_t count=-1;
    s->stage=1u;if(!mp_snapshot(&s->document))return FALSE;
    s->stage=2u;if(!mps_single_player(&s->document))return FALSE;
    s->stage=3u;if(!mp_country_source_header_read(&s->document,&s->source))return FALSE;
    s->stage=4u;if(!read_exact(s->source.source+0x200u,&s->vector,8))return FALSE;
    s->vector_pointer=ld_pointer(s->vector);
    s->vector_matches=s->vector==s->source.source+0x3F8u;
    if(!s->vector_pointer ||
       s->vector>UINTPTR_MAX-16u || !read_exact(s->vector,&array,8) ||
       !read_exact(s->vector+0xCu,&count,4))return FALSE;
    s->vector_array_matches=array==s->source.array;s->vector_count_matches=count==s->source.count;
    s->stage=5u;if(!lsort_public_key(s->source.source+0x128u,&s->active))return FALSE;
    s->stage=6u;if(!read_exact(s->source.source+0x138u,&s->direction,4) || s->direction>1u)return FALSE;
    s->stage=7u;if(!read_exact(s->source.source+0x150u,&s->dirty,4))return FALSE;
    s->stage=8u;if(!read_exact(s->source.source+8u,&s->key_array,8) || !ld_pointer(s->key_array))return FALSE;
    s->stage=9u;if(!read_exact(s->source.source+0x14u,&s->key_count,4) ||
#if defined(LSORT_STATE_V3) || defined(LSORT_STATE_V4)
       s->key_count<1 || (unsigned)s->key_count>LSORT_V2_KEY_COUNT ||
#else
       (unsigned)s->key_count!=LSORT_V2_KEY_COUNT ||
#endif
       s->key_array>UINTPTR_MAX-LSORT_V2_KEY_COUNT*0x40u)return FALSE;
#ifdef LSORT_STATE_V4
    if(!lsort_state_known_models(s))return FALSE;
#endif
    for(unsigned i=0;i<(unsigned)s->key_count;++i) {
        s->stage=20u+i;
        uintptr_t at=s->key_array+(uintptr_t)i*0x40u,owner=0;
#ifdef LSORT_STATE_V4
        s->key_substage[i]=1u;
        if(!read_exact(at+0x10u,&s->storage[i],1))return FALSE;
        s->public_key[i]=5u;
        for(unsigned k=0;k<5u;++k)if(at==s->known_model[k]) {
            BOOL equal=FALSE;s->key_substage[i]=2u;
            if(s->storage[i] || !lsort_literal(at,lsort_names[k],&equal))return FALSE;
            s->public_known[i]=equal;s->public_key[i]=k;
        }
        s->key_substage[i]=3u;if(!read_exact(at+0x30u,&owner,8))return FALSE;
        s->owner_matches[i]=owner==s->source.source;
        s->key_substage[i]=4u;if(!read_exact(at+0x38u,&s->default_direction[i],4))return FALSE;
        s->key_substage[i]=99u;
#else
        if(!read_exact(at+0x10u,&s->storage[i],1) || s->storage[i] ||
           !lsort_public_key(at,&s->public_key[i]) || s->public_key[i]>=5u ||
           !read_exact(at+0x30u,&owner,8) ||
           !read_exact(at+0x38u,&s->default_direction[i],4) || s->default_direction[i]>1u)return FALSE;
        s->owner_matches[i]=owner==s->source.source;
        for(unsigned j=0;j<i;++j)if(s->public_key[j]==s->public_key[i])return FALSE;
#endif
    }
#ifdef LSORT_STATE_V4
    for(unsigned k=0;k<5u;++k) {
        s->stage=35u+k;unsigned matches=0;
        for(unsigned i=0;i<(unsigned)s->key_count;++i)
            if(s->public_known[i] && s->public_key[i]==k && s->owner_matches[i] &&
               !s->storage[i] && s->default_direction[i]<=1u)++matches;
        if(matches!=1u)return FALSE;
    }
#endif
    s->stage=40u;
    BOOL okay=mp_snapshot(&after) && !memcmp(&after,&s->document,sizeof(after)) &&
        mp_country_source_header_read(&after,&source_after) && !memcmp(&s->source,&source_after,sizeof(source_after));
    if(okay)s->stage=99u;return okay;
}
int main(int argc,char **argv) {
    char *end=NULL;uint64_t creation=0;int result=2;FILETIME made,ended,kernel,user;
    HANDLE modules=INVALID_HANDLE_VALUE;MODULEENTRY32W module={0};LsortStateV2 *sample=NULL;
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
    printf(LSORT_STATE_LABEL "_SCOPE pid=%lu creation=%llu native_calls=0 target_writes=0 input=0 start=0 payloads=0 max_ms=%u\n",
        (unsigned long)lsp_pid,(unsigned long long)creation,LSP_MAX_MS);
    sample=calloc(1,sizeof(*sample));if(!sample)goto done;RdsScope *scope=rds_begin();
    BOOL provisional=FALSE,valid=FALSE;if(!scope)goto done;
    __try {provisional=lsort_state_v2_sample(sample);} __finally {valid=rds_finish(scope,provisional);}
    printf(LSORT_STATE_LABEL "_PROOF provisional=%u dependency_checked=%u ranges=%u bytes=%u reason=%u index=%u pass=%u\n",
        provisional,valid,rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
#if defined(LSORT_STATE_V3) || defined(LSORT_STATE_V4)
    printf(LSORT_STATE_LABEL "_STAGE stage=%u raw200_pointer=%u raw200_alias3F8=%u vector_array_matches=%u vector_count_matches=%u key_count=%d key_array_pointer=%u\n",
        sample->stage,sample->vector_pointer,sample->vector_matches,sample->vector_array_matches,sample->vector_count_matches,
        sample->key_count,ld_pointer(sample->key_array));
#endif
#ifdef LSORT_STATE_V4
    for(unsigned i=0;i<LSORT_V2_KEY_COUNT && i<(unsigned)sample->key_count;++i)
        printf("LSORT_V4_KEY_DIAGNOSTIC index=%u substage=%u storage=%u public_known=%u public_key=%u owner_matches=%u default_raw=%u\n",
            i,sample->key_substage[i],sample->storage[i],sample->public_known[i],sample->public_key[i],sample->owner_matches[i],sample->default_direction[i]);
#endif
    if(!valid || WaitForSingleObject(lsp_process,0)!=WAIT_TIMEOUT)goto done;
    printf(LSORT_STATE_LABEL "_STATE count=%d vector200_matches_source3F8=%u active_public_key=%u direction=%u dirty=%u key_count=%d\n",
        sample->source.count,sample->vector_matches,sample->active,sample->direction,sample->dirty,sample->key_count);
    for(unsigned i=0;i<(unsigned)sample->key_count;++i)printf(LSORT_STATE_LABEL "_KEY index=%u public_key=%u storage=%u owner_matches_source=%u default_direction=%u\n",
        i,sample->public_key[i],sample->storage[i],sample->owner_matches[i],sample->default_direction[i]);
    result=0;
done:
    printf(LSORT_STATE_LABEL "_END result=%d reads=%llu bytes=%llu elapsed_ms=%lu native_calls=0 payloads=0\n",
        result,(unsigned long long)lsp_reads,(unsigned long long)lsp_bytes,(unsigned long)(GetTickCount()-lsp_started));
    if(sample){SecureZeroMemory(sample,sizeof(*sample));free(sample);}
    if(modules!=INVALID_HANDLE_VALUE)CloseHandle(modules);CloseHandle(lsp_process);return result;
}
