/* Bounded RPM-only discovery rooted in the independently typed live LobbyView.
 * Object names and callback metadata only. No TEXT/EDIT, private payload,
 * native getter, callback, input, hooks, writes, launch or heap scan.
 * Existing callback diagnostics retain their historical NEW_GAME prefix.
 */
#define NEW_GAME_RECOMMENDED_PROBE_TREE_ONLY
#include "new_game_recommended_probe.c"

#define MAP_PROBE_LIMIT 8192u
#define MAP_PROBE_DEPTH 48u
typedef struct MapProbeRecord {
    uintptr_t at,value;
    uint32_t type;
    unsigned char tag,supplied;
} MapProbeRecord;
typedef struct MapProbeNode {
    uintptr_t at,parent,context,vt,data,children_array;
    unsigned index,depth,hidden;
    uint32_t flags,alpha[2],children_count;
    NgRecVector records;
    MapProbeRecord record[32];
    char name[129];
} MapProbeNode;
typedef struct MapProbeTree {
    MapProbeNode node[MAP_PROBE_LIMIT];
    unsigned count,visited;
    uintptr_t focus;
} MapProbeTree;

static BOOL map_probe_children(uintptr_t at,uintptr_t child[512],uintptr_t *array_out,uint32_t *count_out) {
    uintptr_t array=0,repeat_array=0,repeat[512];uint32_t count=0,capacity=0,again=0;
    if(!read_exact(at+0xF8,&array,8) || !read_exact(at+0x100,&capacity,4) ||
       !read_exact(at+0x104,&count,4) || count>512u || capacity<count || capacity>4096u ||
       (array && !load_probe_pointer(array)) || (count && (!array || array>UINTPTR_MAX-(uintptr_t)count*8u ||
        !read_exact(array,child,(SIZE_T)count*8u)))) return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t parent=0,vt=0;
        if(!load_probe_pointer(child[i]) || !read_exact(child[i],&vt,8) || !load_probe_rva(vt) ||
           !read_exact(child[i]+0xF0,&parent,8) || parent!=at) return FALSE;
        for(unsigned j=0;j<i;++j) if(child[i]==child[j]) return FALSE;
    }
    if(!read_exact(at+0xF8,&repeat_array,8) || repeat_array!=array ||
       !read_exact(at+0x100,&again,4) || again!=capacity ||
       !read_exact(at+0x104,&again,4) || again!=count ||
       (count && (!read_exact(array,repeat,(SIZE_T)count*8u) || memcmp(child,repeat,(SIZE_T)count*8u)))) return FALSE;
    *array_out=array;*count_out=count;return TRUE;
}
static BOOL map_probe_tree(const NgLobbyProof *proof,uintptr_t entry,MapProbeTree *out,const char **stage) {
    out->count=1;out->node[0].at=entry;out->node[0].parent=proof->layer;
    if(!read_exact(proof->context+0x110,&out->focus,8)) return FALSE;
    for(unsigned i=0;i<out->count;++i) {
        MapProbeNode *n=&out->node[i];uintptr_t parent=0,child[512];char repeat[129];unsigned length=0;
        out->visited=i+1;*stage="node";
        if(n->depth>MAP_PROBE_DEPTH || !read_exact(n->at,&n->vt,8) || !load_probe_rva(n->vt) ||
           !read_exact(n->at+0xF0,&parent,8) || parent!=n->parent ||
           !read_exact(n->at+0xE0,&n->context,8) || n->context!=proof->context ||
           !read_exact(n->at+0xD8,&n->flags,4) || !read_exact(n->at+0x110,n->alpha,8) ||
           !read_exact(n->at+0xE8,&n->data,8) ||
           !pdx_read_utf8(n->at+0x198,n->name,repeat,128,&length)) return FALSE;
        n->flags&=0xFFFFFu;n->hidden|=(n->flags&8u)!=0;
        *stage="children";
        if(!map_probe_children(n->at,child,&n->children_array,&n->children_count) ||
           out->count+n->children_count>MAP_PROBE_LIMIT) return FALSE;
        *stage="record_headers";
        if(n->data) {
            if(!load_probe_pointer(n->data) || !ng_rec_vector(n->data+0x90,32,64,&n->records)) return FALSE;
            for(int32_t r=0;r<n->records.count;++r) {
                MapProbeRecord *rec=&n->record[r];rec->at=n->records.array+(uintptr_t)r*64u;
                if(!read_exact(rec->at+0x38,&rec->type,4) || !read_exact(rec->at+0x30,&rec->tag,1) ||
                   !read_exact(rec->at+0x3C,&rec->supplied,1)) return FALSE;
                if((rec->tag==0 || rec->tag==1) && !read_exact(rec->at,&rec->value,8)) return FALSE;
            }
        }
        for(unsigned c=0;c<n->children_count;++c) {
            for(unsigned p=0;p<out->count;++p) if(out->node[p].at==child[c]) return FALSE;
            MapProbeNode *next=&out->node[out->count++];next->at=child[c];next->parent=n->at;
            next->depth=n->depth+1;next->index=c;next->hidden=n->hidden;
        }
    }
    return TRUE;
}

/* Only the two statically whitelisted operands of the verified Vars event.
 * No arbitrary string content is printed or used as a fallback. */
static BOOL map_probe_literals(ULONGLONG expected) {
    MapLayout before={0},after={0};NgRecSnapshot *snapshots=NULL;BOOL result=FALSE;
    if(!mp_controls_snapshot(&before)) return FALSE;
    snapshots=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*snapshots));
    if(!snapshots) return FALSE;
    const MpPathNode *tab=&before.path[MPP_TAB];uintptr_t data=0;
    if(!read_exact(before.tab+0xE8u,&data,8) ||
       !ng_rec_button(&snapshots[0],before.tab,tab->parent,data,tab->flags) ||
       !ng_rec_button(&snapshots[1],before.tab,tab->parent,data,tab->flags) ||
       memcmp(&snapshots[0],&snapshots[1],sizeof(*snapshots))) goto end;
    unsigned matches=0;BOOL literals=TRUE;
    for(unsigned c=0;c<snapshots[0].callbacks;++c) {
        const NgRecExpression *expression=&snapshots[0].callback[c].expression;
        if(expression->wrapper!=target_base+0x1848560u) continue;
        ++matches;
        printf("MAP_VARS_METADATA args=%d literals=%d type=%u kind=%d dependencies=%d\n",
               expression->args.count,expression->literals.count,expression->type,expression->kind,expression->dependencies.count);
        if(expression->literals.count!=2) {literals=FALSE;continue;}
        for(unsigned i=0;i<2;++i) {
            uintptr_t at=expression->literals.array+(uintptr_t)i*48u,descriptor=0,representation=at+8u;
            uint32_t length=0,argument_index=UINT32_MAX;signed char tag=0;BOOL header=FALSE;
            MpLiteralBinding actual={0};
            if(read_exact(at,&descriptor,8) && (descriptor&~(uintptr_t)1)==target_base+0x75C46C8u &&
               (!(descriptor&1u) || (read_exact(at+8u,&representation,8) && load_probe_pointer(representation))) &&
               representation<=UINTPTR_MAX-16u && read_exact(representation+15u,&tag,1) &&
               (tag>=0 || read_exact(representation+8u,&length,4)) && read_exact(at+0x28u,&argument_index,4)) {
                if(tag>=0) length=(unsigned char)tag;
                header=TRUE;
            }
            BOOL exact=header && mp_literal_binding(at,i,&actual);
            printf("MAP_LITERAL index=%u header=%d descriptor_rva=%llx indirect=%u tag=%d length=%u argument_index=%u exact_public_constant=%d payloads_printed=0\n",
                i,header,(unsigned long long)load_probe_rva(descriptor&~(uintptr_t)1),(unsigned)(descriptor&1u),
                (int)tag,length,argument_index,exact);
            literals=literals && exact;SecureZeroMemory(&actual,sizeof(actual));
        }
    }
    BOOL stable=mp_controls_snapshot(&after) && !memcmp(&before,&after,sizeof(before)) && load_probe_same_process(expected);
    BOOL list_binding=stable && mp_button_binding(&before,MP_LIST),back_binding=stable && mp_button_binding(&before,MP_BACK);
    printf("MAP_LITERAL_END vars=%u stable=%d literals=%d list_binding=%d back_binding=%d native_calls=0 private_payloads=0\n",
           matches,stable,literals,list_binding,back_binding);
    result=matches==1u && stable && literals && list_binding && back_binding;
end:
    SecureZeroMemory(snapshots,2u*sizeof(*snapshots));HeapFree(GetProcessHeap(),0,snapshots);return result;
}

int main(int argc,char **argv) {
    ULONGLONG parsed_pid=0,expected=0;BOOL tree_only=argc==4 && !strcmp(argv[3],"--tree-only");
    BOOL return_modal=argc==4 && !strcmp(argv[3],"--return-modal");
    BOOL literal_metadata=argc==4 && !strcmp(argv[3],"--literal-metadata");
    if((argc!=3 && !tree_only && !return_modal && !literal_metadata) || !load_probe_number(argv[1],UINT32_MAX,&parsed_pid) ||
       !load_probe_number(argv[2],UINT64_MAX,&expected)) return 1;
    int result=2;const char *stage="process";MapProbeTree *trees=NULL;NgRecSnapshot *buttons=NULL;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)parsed_pid);
    if(!target_handle) return 2;
    if(!load_probe_same_process(expected)) goto done;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)parsed_pid);
    if(snap==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(snap,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    if(matched) {target_base=(uintptr_t)module.modBaseAddr;load_probe_image_size=module.modBaseSize;}
    CloseHandle(snap);
    if(!matched || !exact_game_hash()) {result=4;goto done;}
    if(literal_metadata) {result=map_probe_literals(expected)?0:10;goto done;}
    NgLobbyProof proof[2]={0};stage="typed_lobby";
    if(!ng_lobby_ready(&proof[0])) {result=5;goto failure;}
    uintptr_t entry=proof[0].owner;
    if(return_modal) {
        unsigned matches=0;entry=0;
        for(unsigned i=0;i<proof[0].layer_children.count;++i) {
            uintptr_t candidate=proof[0].layer_children.child[i];
            if(object_name_is(candidate,"ingame_resign_confirmation")) {entry=candidate;++matches;}
        }
        printf("MAP_RETURN_CANDIDATE matched=%u entry=%llx active_not_assumed=1 native_calls=0\n",matches,(unsigned long long)entry);
        if(matches!=1) {result=9;goto done;}
    }
    trees=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*trees));
    buttons=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*buttons));
    if(!trees || !buttons) {result=6;goto done;}
    if(!map_probe_tree(&proof[0],entry,&trees[0],&stage) || !map_probe_tree(&proof[0],entry,&trees[1],&stage) ||
       memcmp(&trees[0],&trees[1],sizeof(trees[0])) || !ng_lobby_ready(&proof[1]) ||
       memcmp(&proof[0],&proof[1],sizeof(proof[0])) || !load_probe_same_process(expected)) {result=7;goto failure;}
    printf("MAP_ACCESS_PROBE pid=%llu creation=%llu owner=%llx model=%llx handler=%llx root=%llx context=%llx focus=%llx nodes=%u stable=1 exact_exe=1 native_calls=0 text_payloads=0 private_payloads=0 heap_scan=0\n",
        parsed_pid,expected,(unsigned long long)proof[0].owner,(unsigned long long)proof[0].model,
        (unsigned long long)proof[0].session.handler,(unsigned long long)proof[0].root,
        (unsigned long long)proof[0].context,(unsigned long long)trees[0].focus,trees[0].count);
    unsigned parsed_buttons=0,failed_buttons=0;
    for(unsigned i=0;i<trees[0].count;++i) {
        const MapProbeNode *n=&trees[0].node[i];
        printf("MAP_NODE index=%u widget=%llx parent=%llx child_index=%u depth=%u vt_rva=%llx flags=%x hidden_chain=%u alpha=%x,%x children=%u name=%s records=%d\n",
            i,(unsigned long long)n->at,(unsigned long long)n->parent,n->index,n->depth,
            (unsigned long long)load_probe_rva(n->vt),n->flags,n->hidden,n->alpha[0],n->alpha[1],n->children_count,n->name,n->records.count);
        for(int32_t r=0;r<n->records.count;++r) {
            const MapProbeRecord *rec=&n->record[r];
            printf("MAP_RECORD widget=%llx index=%d type=%u tag=%u supplied=%u value_metadata=%llx payloads=0\n",
                (unsigned long long)n->at,r,rec->type,rec->tag,rec->supplied,(unsigned long long)rec->value);
        }
        if(tree_only || n->vt!=target_base+BUTTON_VTABLE_RVA) continue;
        ZeroMemory(buttons,2u*sizeof(*buttons));
        BOOL a=ng_rec_button(&buttons[0],n->at,n->parent,n->data,n->flags),
            b=a && ng_rec_button(&buttons[1],n->at,n->parent,n->data,n->flags),
            stable=a && b && !memcmp(&buttons[0],&buttons[1],sizeof(buttons[0]));
        printf("MAP_BUTTON_METADATA widget=%llx parsed=%d stable=%d step=%u private_payloads=0\n",
            (unsigned long long)n->at,a && b,stable,buttons[0].failure.step);
        if(stable) {++parsed_buttons;ng_rec_print_bindings(&buttons[0]);} else ++failed_buttons;
    }
    if(!ng_lobby_ready(&proof[1]) || memcmp(&proof[0],&proof[1],sizeof(proof[0])) ||
       !load_probe_same_process(expected)) {result=8;goto failure;}
    printf("MAP_ACCESS_END tree_stable=1 buttons=%u unreadable_buttons=%u native_calls=0 text_payloads=0 private_payloads=0\n",parsed_buttons,failed_buttons);
    result=0;goto done;
failure:
    printf("MAP_ACCESS_FAIL stage=%s tree_samples=%u,%u visited=%u,%u native_calls=0 text_payloads=0 private_payloads=0\n",
        stage,trees?trees[0].count:0,trees?trees[1].count:0,trees?trees[0].visited:0,trees?trees[1].visited:0);
done:
    if(trees) {SecureZeroMemory(trees,2u*sizeof(*trees));HeapFree(GetProcessHeap(),0,trees);}
    if(buttons) {SecureZeroMemory(buttons,2u*sizeof(*buttons));HeapFree(GetProcessHeap(),0,buttons);}
    CloseHandle(target_handle);target_handle=NULL;return result;
}
