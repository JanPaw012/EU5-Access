/* Narrow DB67 context-list observer. Read-only; no native calls or actions.
 * Ghidra ContextPointerEvent: 5B9F7F0/F7 -> Widget* ->90C8FE0(parentF0).
 * Inserter5B9EB20: headers2F0/308, pointer0/capacity8/countC, stride8.
 * 1C0 is stride32, and2D8 is deferred removal: never follow them here. */
#ifdef EU5_LIST_SELFTEST
#define EU5_COMPAT_SELFTEST
#endif
#define main compat_structural_probe_unused_main
#include "compat_db67_probe.c"
#undef main
#define LP_MAX_ENTRIES 8u
#define LP_MAX_CHAIN 32u
#define LP_MAX_RANGES 2048u
typedef struct LpRange {uintptr_t at;unsigned size;unsigned char value[16];} LpRange;
typedef struct LpLedger {LpRange ranges[LP_MAX_RANGES];unsigned count;} LpLedger;
typedef struct LpWidget {Meta meta;uint32_t alpha[2];char name[64];} LpWidget;
typedef struct LpEntry {LpWidget chain[LP_MAX_CHAIN];unsigned depth;} LpEntry;
typedef struct LpList {unsigned offset;int32_t count,capacity;uintptr_t array;LpEntry entries[LP_MAX_ENTRIES];} LpList;
typedef struct LpContext {uintptr_t context,root;LpList list[5];} LpContext;
typedef struct LpInput {BOOL observed,local_ready;uintptr_t root,backend,vt,method[4],dispatch[2];uint32_t ready_marker;} LpInput;
typedef struct LpSnapshot {Snapshot structural;LpContext contexts[DB67_ROOT_SLOTS];LpInput input;} LpSnapshot;
static uintptr_t lp_failure_type;
#ifdef EU5_LIST_SELFTEST
static BOOL lp_test_raw(uintptr_t,void *,SIZE_T);
#endif
static BOOL lp_raw(uintptr_t at,void *out,SIZE_T n) {
#ifdef EU5_LIST_SELFTEST
    return lp_test_raw(at,out,n);
#else
    return read_bytes(at,out,n);
#endif
}
static BOOL lp_read(LpLedger *l,uintptr_t at,void *out,unsigned n) {
    if(!n || n>16u || l->count>=LP_MAX_RANGES)return fail("list_read_budget");
    unsigned char value[16]={0};if(!lp_raw(at,value,n))return FALSE;
    LpRange *r=&l->ranges[l->count++];r->at=at;r->size=n;memcpy(r->value,value,n);memcpy(out,value,n);return TRUE;
}
static BOOL lp_bytes(LpLedger *l,uintptr_t at,void *out,unsigned n) {
    for(unsigned i=0;i<n;){unsigned chunk=n-i;if(chunk>16)chunk=16;
        if(!lp_read(l,at+i,(unsigned char *)out+i,chunk))return FALSE;i+=chunk;}
    return TRUE;
}
static BOOL lp_final(LpLedger *l) {
    unsigned char value[16];
    for(unsigned pass=0;pass<2;++pass)for(unsigned j=0;j<l->count;++j) {
        LpRange *r=&l->ranges[pass?j:l->count-1u-j];
        if(!lp_raw(r->at,value,r->size) || memcmp(value,r->value,r->size))return fail("list_metadata_changed");
    }
    SecureZeroMemory(value,sizeof(value));return TRUE;
}
static BOOL lp_type(uintptr_t vt) {
    static const unsigned allowed[]={DB67_VT_WIDGET_RVA,DB67_VT_WINDOW_RVA,DB67_VT_BUTTON_RVA,
        DB67_VT_TEXT_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_HBOX_RVA,DB67_VT_VBOX_RVA,DB67_VT_SCROLL_RVA,
        DB67_VT_BUTTON_BASE_RVA,DB67_VT_TEXT_BASE_RVA,DB67_VT_SCROLL_BASE_RVA,
        DB67_VT_UBER_TEXT_WIDGET_RVA,DB67_VT_UBER_SCROLL_WIDGET_RVA};
    for(unsigned i=0;i<sizeof(allowed)/sizeof(allowed[0]);++i)if(vt==module_base+allowed[i])return TRUE;
    if(vt>=module_base && vt<module_base+DB67_SIZE_OF_IMAGE)lp_failure_type=vt-module_base;
    return fail("list_unrecognized_widget_type");
}
static BOOL lp_name(LpLedger *l,uintptr_t at,char name[64]) {
    unsigned char h[16];uintptr_t pointer=0;uint32_t n=0,capacity=0;ZeroMemory(name,64);
    if(!lp_read(l,at+0x198,h,16))return FALSE;
    if(h[15]&0x80u) {
        memcpy(&pointer,h,8);memcpy(&n,h+8,4);memcpy(&capacity,h+12,4);capacity&=0x7fffffffu;
        if(n>=64u || capacity<=n || capacity>1048576u || !pointer_ok(pointer))return fail("list_name_header");
        if(!lp_bytes(l,pointer,name,n+1u))return FALSE;
    } else {n=h[15];if(n>14u)return fail("list_name_header");memcpy(name,h,n+1u);}
    if(name[n] || memchr(name,0,n))return fail("list_name_terminator");
    /* Technical identifiers only; no editor/string payload is read or printed. */
    for(unsigned i=0;i<n;++i) {
        unsigned char c=(unsigned char)name[i];
        if(!((c>='a'&&c<='z') || (c>='A'&&c<='Z') || (c>='0'&&c<='9') ||
              c=='_' || c=='-' || c=='.' || c==':' || c=='/' || c=='$'))return fail("list_non_identifier_name");
    }
    return TRUE;
}
static BOOL lp_widget(LpLedger *l,uintptr_t at,LpWidget *w) {
    ZeroMemory(w,sizeof(*w));w->meta.address=at;
    if(!lp_read(l,at,&w->meta.vt,8) || !lp_type(w->meta.vt))return FALSE;
    if(!lp_read(l,at+0xD8,&w->meta.flags,4) || !lp_read(l,at+0xE0,&w->meta.context,8) ||
       !lp_read(l,at+0xF0,&w->meta.parent,8) || !lp_read(l,at+0x104,&w->meta.count,4) ||
       w->meta.count>CHILD_LIMIT || !lp_read(l,at+0x110,w->alpha,8) || !lp_name(l,at,w->name))return fail("list_widget_metadata");
    return TRUE;
}
static BOOL lp_membership(LpLedger *l,uintptr_t parent,uintptr_t child) {
    unsigned char h[16];uintptr_t array=0,children[CHILD_LIMIT];uint32_t count=0,capacity=0;unsigned matches=0;
    if(!lp_read(l,parent+0xF8,h,16))return FALSE;
    memcpy(&array,h,8);memcpy(&capacity,h+8,4);memcpy(&count,h+12,4);
    if(count>CHILD_LIMIT || capacity<count || capacity>65536u || (count && !pointer_ok(array)))return fail("list_parent_children");
    if(count && !lp_bytes(l,array,children,count*8u))return FALSE;
    for(unsigned i=0;i<count;++i) {
        if(!pointer_ok(children[i]))return fail("list_child_pointer");
        for(unsigned j=0;j<i;++j)if(children[j]==children[i])return fail("list_duplicate_child");
        matches+=children[i]==child;
    }
    return matches==1u || fail("list_parent_membership");
}
static BOOL lp_entry(LpLedger *l,const Snapshot *s,uintptr_t widget,uintptr_t context,uintptr_t root,LpEntry *out) {
    uintptr_t at=widget;ZeroMemory(out,sizeof(*out));unsigned known=0;
    for(unsigned i=0;i<s->root_count;++i)known+=s->contexts[i]==context && s->roots[i]==root;
    if(known!=1u)return fail("list_context_root");
    while(at) {
        if(out->depth>=LP_MAX_CHAIN)return fail("list_chain_limit");
        for(unsigned i=0;i<out->depth;++i)if(out->chain[i].meta.address==at)return fail("list_parent_cycle");
        LpWidget *w=&out->chain[out->depth++];
        if(!lp_widget(l,at,w) || w->meta.context!=context)return fail("list_widget_context");
        if(w->meta.parent) {if(!lp_membership(l,w->meta.parent,at))return FALSE;}
        else if(at!=root || w->meta.vt!=module_base+DB67_VT_WIDGET_RVA || strcmp(w->name,"_root_"))return fail("list_root_identity");
        at=w->meta.parent;
    }
    return out->depth!=0;
}
static BOOL lp_input(LpLedger *l,LpInput *out) {
    ZeroMemory(out,sizeof(*out));
    const unsigned slots[4]={0x18,0x20,0x30,0x28},methods[4]={0xBEDA10,0xBEDA90,0xBEDAD0,0xBEDB50};
    if(!lp_read(l,module_base+0xEBFD5B0u,&out->dispatch[0],8) ||
       !lp_read(l,module_base+0xEBFD5D0u,&out->dispatch[1],8) ||
       !lp_read(l,module_base+0xFA3FD78u,&out->ready_marker,4))return FALSE;
    for(unsigned i=0;i<2;++i)if(out->dispatch[i] &&
        (out->dispatch[i]<module_base || out->dispatch[i]>=module_base+DB67_SIZE_OF_IMAGE))return fail("list_input_dispatch_range");
    if(!lp_read(l,module_base+0xFABFF30u,&out->root,8))return FALSE;
    if(!out->root)return TRUE;
    if(!pointer_ok(out->root) || !lp_read(l,out->root+0x178,&out->backend,8))return fail("list_input_root");
    if(!out->backend)return TRUE;
    if(!pointer_ok(out->backend) || !lp_read(l,out->backend,&out->vt,8) ||
       out->vt!=module_base+0xC45DE38u)return fail("list_input_exact_type");
    for(unsigned i=0;i<4;++i)if(!lp_read(l,out->vt+slots[i],&out->method[i],8) ||
        out->method[i]!=module_base+methods[i])return fail("list_input_exact_method");
    out->observed=TRUE;
    out->local_ready=out->ready_marker!=0u && out->dispatch[0]==module_base+0xB0AF440u && out->dispatch[1]==module_base+0xB0AF500u;
    return TRUE;
}
static BOOL lp_collect(LpSnapshot *out) {
    static LpSnapshot candidate;static Snapshot final_structure;static LpLedger ledger;
    ZeroMemory(out,sizeof(*out));ZeroMemory(&candidate,sizeof(candidate));ZeroMemory(&ledger,sizeof(ledger));lp_failure_type=0;
    BOOL okay=collect(&candidate.structural);
    static const unsigned counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned r=0;okay && r<candidate.structural.root_count;++r) {
        LpContext *c=&candidate.contexts[r];c->context=candidate.structural.contexts[r];c->root=candidate.structural.roots[r];
        for(unsigned j=0;okay && j<5;++j) {
            LpList *v=&c->list[j];v->offset=counts[j];
            if(!lp_read(&ledger,c->context+counts[j],&v->count,4)){okay=FALSE;break;}
            if(v->count<0 || v->count>(int32_t)LP_MAX_ENTRIES){okay=fail("list_count_limit");break;}
            if(j!=1 && j!=2){if(v->count)okay=fail("unsupported_list_shape");continue;}
            unsigned char h[16];int32_t repeat=0;uintptr_t pointers[LP_MAX_ENTRIES]={0};
            if(!lp_read(&ledger,c->context+counts[j]-12u,h,16)){okay=FALSE;break;}
            memcpy(&v->array,h,8);memcpy(&v->capacity,h+8,4);memcpy(&repeat,h+12,4);
            if(repeat!=v->count || v->capacity<v->count || v->capacity<0 || v->capacity>65536 ||
               (v->count && !pointer_ok(v->array))){okay=fail("list_vector_header");break;}
            if(v->count && !lp_bytes(&ledger,v->array,pointers,(unsigned)v->count*8u)){okay=FALSE;break;}
            for(int32_t i=0;okay && i<v->count;++i) {
                if(!pointer_ok(pointers[i])){okay=fail("list_widget_pointer");break;}
                for(int32_t k=0;k<i;++k)if(pointers[i]==pointers[k]){okay=fail("list_duplicate_entry");break;}
                if(okay)okay=lp_entry(&ledger,&candidate.structural,pointers[i],c->context,c->root,&v->entries[i]);
            }
        }
    }
    if(okay)okay=lp_input(&ledger,&candidate.input);
    if(okay)okay=collect(&final_structure) && same_snapshot(&candidate.structural,&final_structure);
    if(okay)okay=lp_final(&ledger);
    if(okay)*out=candidate;else fail("list_snapshot_changed");
    SecureZeroMemory(&candidate,sizeof(candidate));SecureZeroMemory(&final_structure,sizeof(final_structure));
    SecureZeroMemory(&ledger,sizeof(ledger));return okay;
}
#ifndef EU5_LIST_SELFTEST
static void lp_print_entry(const LpEntry *e) {
    printf("{\"ancestors\":[");
    for(unsigned i=0;i<e->depth;++i) {
        const LpWidget *w=&e->chain[i];if(i)printf(",");printf("{\"meta\":");print_meta(&w->meta);
        printf(",\"technical_name\":\"%s\",\"flags22_candidate\":%u,\"alpha_bits\":[%u,%u]}",
            w->name,w->meta.flags&0x3fffffu,w->alpha[0],w->alpha[1]);
    }printf("]}");
}
int main(int argc,char **argv) {
    ULONGLONG pid64=0,creation=0;int code=2;WCHAR path[32768];DWORD size=32768;static LpSnapshot result;
    reset_budget();
    if(argc!=3 || !decimal(argv[1],&pid64) || pid64>UINT32_MAX || !decimal(argv[2],&creation))return 1;
    process_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid64);
    if(!process_handle){fail("process_unavailable");goto done;}
    if(!identity_current(creation) || !QueryFullProcessImageNameW(process_handle,0,path,&size) || !exact_file(path)) {fail("process_or_exe_identity");goto done;}
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid64);
    if(modules==INVALID_HANDLE_VALUE){fail("module_snapshot");goto done;}
    MODULEENTRY32W m={0};m.dwSize=sizeof(m);
    BOOL known=Module32FirstW(modules,&m) && !_wcsicmp(m.szModule,L"eu5.exe") && !_wcsicmp(m.szExePath,path) && m.modBaseSize==DB67_SIZE_OF_IMAGE;
    CloseHandle(modules);if(!known){fail("module_identity");goto done;}module_base=(uintptr_t)m.modBaseAddr;
    reset_budget();IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    if(!read_bytes(module_base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<=0 || dos.e_lfanew>0x10000 ||
       !read_bytes(module_base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) || nt.Signature!=IMAGE_NT_SIGNATURE ||
       nt.FileHeader.Machine!=DB67_PE_MACHINE || nt.FileHeader.TimeDateStamp!=DB67_COFF_TIMESTAMP ||
       nt.OptionalHeader.Magic!=DB67_PE_OPTIONAL_MAGIC || nt.OptionalHeader.SizeOfImage!=DB67_SIZE_OF_IMAGE){fail("mapped_image_identity");goto done;}
    if(!lp_collect(&result))goto done;
    if(!identity_current(creation) || !exact_file(path) || !identity_current(creation)){fail("final_process_or_exe_changed");goto done;}
    code=0;
done:
    printf("{\"kind\":\"EU5DB67ListMetadataProbe\",\"schema\":1,\"status\":\"%s\",\"reason\":\"%s\",\"profile\":\"%s\",\"pid\":%llu,\"creation\":%llu,\"reads\":%llu,\"bytes\":%llu,\"elapsed_ms\":%lu,\"game_calls\":0,\"memory_scan\":false,\"private_payload_reads\":0,\"text_payload_dereferences\":0,\"mode_evaluated\":false,\"action_ready\":false,\"unrecognized_type_rva\":\"%llx\"",
        code?"refused":"metadata_observed",refusal?refusal:"none",DB67_PROFILE_ID,pid64,creation,
        (unsigned long long)reads,(unsigned long long)bytes,(unsigned long)(GetTickCount()-started),(unsigned long long)lp_failure_type);
    if(!code) {
        const LpInput *input=&result.input;
        printf(",\"input_readiness\":{\"backend_observed\":%s,\"local_dynapi_metadata_ready\":%s,\"root\":\"%llx\",\"backend\":\"%llx\",\"vtable_rva\":\"%llx\",\"slots\":[\"18\",\"20\",\"30\",\"28\"],\"method_rvas\":[",
            input->observed?"true":"false",input->local_ready?"true":"false",(unsigned long long)input->root,
            (unsigned long long)input->backend,(unsigned long long)(input->observed?input->vt-module_base:0));
        for(unsigned i=0;i<4;++i){if(i)printf(",");printf("\"%llx\"",(unsigned long long)(input->observed?input->method[i]-module_base:0));}
        printf("],\"dynapi_target_rvas\":[\"%llx\",\"%llx\"],\"ready_marker\":%u}",
            (unsigned long long)(input->dispatch[0]?input->dispatch[0]-module_base:0),
            (unsigned long long)(input->dispatch[1]?input->dispatch[1]-module_base:0),input->ready_marker);
        printf(",\"contexts\":[");
        for(unsigned r=0;r<result.structural.root_count;++r) {
            LpContext *c=&result.contexts[r];if(r)printf(",");
            printf("{\"context\":\"%llx\",\"root\":\"%llx\",\"lists\":[",(unsigned long long)c->context,(unsigned long long)c->root);
            for(unsigned j=0;j<5;++j) {
                LpList *v=&c->list[j];if(j)printf(",");
                printf("{\"count_offset\":\"%x\",\"widget_vector_supported\":%s,\"count\":%d,\"capacity\":%d,\"array\":\"%llx\",\"entries\":[",
                    v->offset,(j==1||j==2)?"true":"false",v->count,v->capacity,(unsigned long long)v->array);
                for(int32_t i=0;i<v->count;++i){if(i)printf(",");lp_print_entry(&v->entries[i]);}printf("]}");
            }printf("]}");
        }printf("]");
    }
    printf("}\n");SecureZeroMemory(&result,sizeof(result));if(process_handle)CloseHandle(process_handle);return code;
}
#else
static uintptr_t lp_test_vectors[2][LP_MAX_ENTRIES];static unsigned lp_private,lp_mutation;static uintptr_t lp_mutation_at;
static unsigned char lp_input_system[0x180],lp_input_backend[8];
static uintptr_t lp_input_root,lp_input_slots[4],lp_input_targets[2];static uint32_t lp_input_ready;
static BOOL lp_test_raw(uintptr_t at,void *out,SIZE_T n) {
    for(unsigned i=0;i<48;++i)if(overlap(at,n,f_node(i)+0x9F8,8) ||
        overlap(at,n,f_node(i)+DB67_TEXT_STRING_HEADER_OFFSET,16)){++lp_private;return fail("list_forbidden_field");}
    BOOL okay=FALSE;
    if(at==module_base+0xFABFF30u && n==8){memcpy(out,&lp_input_root,8);okay=TRUE;}
    else if(at==module_base+0xEBFD5B0u && n==8){memcpy(out,&lp_input_targets[0],8);okay=TRUE;}
    else if(at==module_base+0xEBFD5D0u && n==8){memcpy(out,&lp_input_targets[1],8);okay=TRUE;}
    else if(at==module_base+0xFA3FD78u && n==4){memcpy(out,&lp_input_ready,4);okay=TRUE;}
    else {
        const unsigned slots[4]={0x18,0x20,0x30,0x28};
        for(unsigned i=0;i<4;++i)if(at==module_base+0xC45DE38u+slots[i] && n==8){memcpy(out,&lp_input_slots[i],8);okay=TRUE;break;}
        if(!okay)okay=read_bytes(at,out,n);
    }
    if(okay && lp_mutation && at==lp_mutation_at) {
        if(lp_mutation==1)lp_test_vectors[0][0]=f_node(41);
        if(lp_mutation==2)f_u64(f_nodes[33],0xE0,(uintptr_t)f_context+8);
        if(lp_mutation==3)f_u32(f_context,0x2FC,0);
        if(lp_mutation==4)f_nodes[12][0x198]^=1u;
        if(lp_mutation==5)lp_input_targets[0]=module_base+0xAFBC600u;
        lp_mutation=0;
    }
    return okay;
}
static void lp_setup(void) {
    setup();ZeroMemory(lp_test_vectors,sizeof(lp_test_vectors));lp_private=lp_mutation=0;lp_mutation_at=0;
    ZeroMemory(lp_input_system,sizeof(lp_input_system));ZeroMemory(lp_input_backend,sizeof(lp_input_backend));
    lp_input_root=(uintptr_t)lp_input_system;f_u64(lp_input_system,0x178,(uintptr_t)lp_input_backend);
    f_u64(lp_input_backend,0,module_base+0xC45DE38u);
    const unsigned methods[4]={0xBEDA10,0xBEDA90,0xBEDAD0,0xBEDB50};
    for(unsigned i=0;i<4;++i)lp_input_slots[i]=module_base+methods[i];
    lp_input_targets[0]=module_base+0xB0AF440u;lp_input_targets[1]=module_base+0xB0AF500u;lp_input_ready=1;
    lp_test_vectors[0][0]=f_node(33);f_u64(f_context,0x2F0,(uintptr_t)lp_test_vectors[0]);
    f_u32(f_context,0x2F8,LP_MAX_ENTRIES);f_u32(f_context,0x2FC,1);
    f_u64(f_context,0x308,(uintptr_t)lp_test_vectors[1]);f_u32(f_context,0x310,LP_MAX_ENTRIES);
    for(unsigned i=0;i<48;++i){f_u32(f_nodes[i],0x110,0x3f800000u);f_u32(f_nodes[i],0x114,0x3f800000u);}
}
static void lp_refused(LpSnapshot *s,const char *reason) {
    memset(s,0xa5,sizeof(*s));CHECK(!lp_collect(s));CHECK(zeroed(s,sizeof(*s)));
    if(strcmp(refusal,reason))fprintf(stderr,"expected=%s observed=%s\n",reason,refusal);
    CHECK(!strcmp(refusal,reason));CHECK(!private_reads && !lp_private);
}
int main(void) {
    static LpSnapshot s;
    lp_setup();CHECK(lp_collect(&s));CHECK(s.contexts[0].list[1].count==1 &&
        !strcmp(s.contexts[0].list[1].entries[0].chain[0].name,"JominiFrontEndCreditsView"));
    CHECK(!private_reads && !lp_private && s.contexts[0].list[1].entries[0].chain[0].meta.flags==0x6038);
    lp_setup();f_u32(f_context,0x2FC,0);f_u64(f_context,0x2F0,(uintptr_t)f_private_payload);
    CHECK(lp_collect(&s) && !private_reads && !s.contexts[0].list[1].count);
    lp_setup();lp_test_vectors[1][0]=f_node(41);f_u32(f_context,0x314,1);
    CHECK(lp_collect(&s) && s.contexts[0].list[2].count==1);
    lp_setup();f_u32(f_context,0x1CC,1);f_u64(f_context,0x1C0,(uintptr_t)f_private_payload);lp_refused(&s,"unsupported_list_shape");
    lp_setup();f_u32(f_context,0x2E4,1);lp_refused(&s,"unsupported_list_shape");
    lp_setup();f_u32(f_context,0x2CC,1);lp_refused(&s,"unsupported_list_shape");
    lp_setup();f_u32(f_context,0x2FC,9);lp_refused(&s,"list_count_limit");
    lp_setup();f_u32(f_context,0x2FC,UINT32_MAX);lp_refused(&s,"list_count_limit");
    lp_setup();f_u32(f_context,0x2F8,0);lp_refused(&s,"list_vector_header");
    lp_setup();f_u64(f_context,0x2F0,0);lp_refused(&s,"list_vector_header");
    lp_setup();lp_test_vectors[0][1]=f_node(33);f_u32(f_context,0x2FC,2);lp_refused(&s,"list_duplicate_entry");
    lp_setup();lp_test_vectors[0][0]=f_node(44);lp_refused(&s,"list_parent_membership");
    lp_setup();lp_test_vectors[0][0]=f_node(12);f_u64(f_nodes[12],0,module_base+0x1234);
    lp_refused(&s,"list_unrecognized_widget_type");CHECK(lp_failure_type==0x1234);
    lp_setup();lp_mutation=1;lp_mutation_at=(uintptr_t)lp_test_vectors[0];lp_refused(&s,"list_metadata_changed");
    lp_setup();lp_mutation=2;lp_mutation_at=f_node(33)+0x110;lp_refused(&s,"public_anchor_type");
    lp_setup();lp_mutation=3;lp_mutation_at=(uintptr_t)f_context+0x2F0;lp_refused(&s,"list_metadata_changed");
    lp_setup();lp_test_vectors[0][0]=f_node(12);f_name(12,"node");
    lp_mutation=4;lp_mutation_at=f_node(12)+0x198;lp_refused(&s,"list_metadata_changed");
    lp_setup();lp_test_vectors[0][0]=f_node(12);f_name(12,"not identifier");lp_refused(&s,"list_non_identifier_name");
    lp_setup();CHECK(lp_collect(&s) && s.input.observed && s.input.local_ready && s.input.method[0]==module_base+0xBEDA10u);
    const uint32_t initialized[]={2u,UINT32_MAX};
    for(unsigned i=0;i<2;++i){lp_setup();lp_input_ready=initialized[i];CHECK(lp_collect(&s) && s.input.local_ready);}
    lp_setup();lp_input_ready=0;lp_input_targets[0]=module_base+0xAFBC600u;lp_input_targets[1]=module_base+0xAFBC680u;
    CHECK(lp_collect(&s) && s.input.observed && !s.input.local_ready);
    lp_setup();lp_input_root=0;CHECK(lp_collect(&s) && !s.input.observed && !s.input.local_ready);
    lp_setup();f_u64(lp_input_backend,0,module_base+DB67_VT_WIDGET_RVA);lp_refused(&s,"list_input_exact_type");
    lp_setup();lp_input_slots[0]=module_base+0xBEDA90u;lp_refused(&s,"list_input_exact_method");
    lp_setup();lp_input_targets[0]=module_base+DB67_SIZE_OF_IMAGE;lp_refused(&s,"list_input_dispatch_range");
    lp_setup();lp_mutation=5;lp_mutation_at=module_base+0xC45DE38u+0x28u;lp_refused(&s,"list_metadata_changed");
    CHECK(!private_reads && !lp_private);
    printf("PASS compat_db67_list_probe checks=%u private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0\n",checks);
    return 0;
}
#endif
