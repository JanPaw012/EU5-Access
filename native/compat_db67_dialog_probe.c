/* Narrow DB67 context-list observer. Read-only; no native calls or actions.
 * Ghidra ContextPointerEvent: 5B9F7F0/F7 -> Widget* ->90C8FE0(parentF0).
 * Inserter5B9EB20: headers2F0/308, pointer0/capacity8/countC, stride8.
 * 1C0 is stride32, and2D8 is deferred removal: never follow them here. */
#ifdef EU5_DIALOG_SELFTEST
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
typedef struct DpNode {LpWidget widget;unsigned depth;} DpNode;
typedef struct LpSnapshot {Snapshot structural;LpContext contexts[DB67_ROOT_SLOTS];LpInput input;DpNode dialog[64];unsigned dialog_count;} LpSnapshot;
static uintptr_t lp_failure_type;
#ifdef EU5_DIALOG_SELFTEST
static BOOL lp_test_raw(uintptr_t,void *,SIZE_T);
#endif
static BOOL lp_raw(uintptr_t at,void *out,SIZE_T n) {
#ifdef EU5_DIALOG_SELFTEST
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
/* Only the anonymous Window observed in session65/list2FC. No arbitrary input. */
#ifdef EU5_DIALOG_SELFTEST
#define DP_WINDOW (f_node(44))
#define DP_TOOLS (f_node(1))
#define DP_CONTEXT ((uintptr_t)f_context)
#define DP_ROOT (f_node(0))
#else
#define DP_WINDOW UINT64_C(0x3F769063000)
#define DP_TOOLS UINT64_C(0x3F77C171B00)
#define DP_CONTEXT UINT64_C(0x3F77CA11200)
#define DP_ROOT UINT64_C(0x3F77C171200)
#endif
static BOOL dp_collect_tree(LpLedger *l,LpSnapshot *s) {
    const LpEntry *entry=NULL;
    for(unsigned r=0;r<s->structural.root_count;++r) {
        const LpContext *c=&s->contexts[r];const LpList *v=&c->list[1];
        if(c->context!=DP_CONTEXT)continue;
        if(c->root!=DP_ROOT || v->count!=1)return fail("dialog_priority_identity");
        entry=&v->entries[0];
    }
    if(!entry || entry->depth!=3 || entry->chain[0].meta.address!=DP_WINDOW ||
       entry->chain[0].meta.vt!=module_base+DB67_VT_WINDOW_RVA || entry->chain[0].name[0] ||
       entry->chain[0].meta.parent!=DP_TOOLS || entry->chain[0].meta.context!=DP_CONTEXT ||
       entry->chain[0].meta.count!=2 || entry->chain[1].meta.address!=DP_TOOLS ||
       strcmp(entry->chain[1].name,"_tools_dialog_") || entry->chain[2].meta.address!=DP_ROOT)return fail("dialog_exact_role");
    s->dialog[0].widget=entry->chain[0];s->dialog[0].depth=0;s->dialog_count=1;
    for(unsigned head=0;head<s->dialog_count;++head) {
        const DpNode *node=&s->dialog[head];const Meta *parent=&node->widget.meta;
        unsigned char h[16];uintptr_t array=0,children[64]={0};uint32_t count=0,capacity=0;
        if(!lp_read(l,parent->address+0xF8,h,16))return FALSE;
        memcpy(&array,h,8);memcpy(&capacity,h+8,4);memcpy(&count,h+12,4);
        if(count!=parent->count || count>64 || capacity<count || capacity>65536u ||
           (count && (!pointer_ok(array) || node->depth>=12u || count>64u-s->dialog_count)))return fail("dialog_subtree_bounds");
        if(count && !lp_bytes(l,array,children,count*8u))return FALSE;
        for(unsigned i=0;i<count;++i) {
            if(!pointer_ok(children[i]))return fail("dialog_child_pointer");
            for(unsigned j=0;j<s->dialog_count;++j)if(s->dialog[j].widget.meta.address==children[i])return fail("dialog_duplicate_or_cycle");
            DpNode *next=&s->dialog[s->dialog_count];
            if(!lp_widget(l,children[i],&next->widget) || next->widget.meta.parent!=parent->address ||
               next->widget.meta.context!=DP_CONTEXT)return fail("dialog_child_identity");
            next->depth=node->depth+1u;++s->dialog_count;
        }
    }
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
    if(okay)okay=dp_collect_tree(&ledger,&candidate) && lp_input(&ledger,&candidate.input);
    if(okay)okay=collect(&final_structure) && same_snapshot(&candidate.structural,&final_structure);
    if(okay)okay=lp_final(&ledger);
    if(okay)*out=candidate;else fail("list_snapshot_changed");
    SecureZeroMemory(&candidate,sizeof(candidate));SecureZeroMemory(&final_structure,sizeof(final_structure));
    SecureZeroMemory(&ledger,sizeof(ledger));return okay;
}
#ifndef EU5_DIALOG_SELFTEST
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
    if(argc!=3 || !decimal(argv[1],&pid64) || !decimal(argv[2],&creation) ||
       pid64!=47740u || creation!=UINT64_C(134388383042308989))return 1;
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
    printf("{\"kind\":\"EU5DB67DialogMetadataProbe\",\"schema\":1,\"status\":\"%s\",\"reason\":\"%s\",\"profile\":\"%s\",\"pid\":%llu,\"creation\":%llu,\"reads\":%llu,\"bytes\":%llu,\"elapsed_ms\":%lu,\"game_calls\":0,\"memory_scan\":false,\"private_payload_reads\":0,\"text_payload_dereferences\":0,\"mode_evaluated\":false,\"action_ready\":false,\"unrecognized_type_rva\":\"%llx\"",
        code?"refused":"metadata_observed",refusal?refusal:"none",DB67_PROFILE_ID,pid64,creation,
        (unsigned long long)reads,(unsigned long long)bytes,(unsigned long)(GetTickCount()-started),(unsigned long long)lp_failure_type);
    if(!code) {
        printf(",\"observed_dialog\":\"%llx\",\"dialog_nodes\":[",(unsigned long long)DP_WINDOW);
        for(unsigned i=0;i<result.dialog_count;++i) {
            const DpNode *node=&result.dialog[i];const LpWidget *w=&node->widget;
            if(i)printf(",");printf("{\"depth\":%u,\"meta\":",node->depth);print_meta(&w->meta);
            printf(",\"technical_name\":\"%s\",\"flags22_candidate\":%u,\"alpha_bits\":[%u,%u]}",
                w->name,w->meta.flags&0x3fffffu,w->alpha[0],w->alpha[1]);
        }printf("]");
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
static uintptr_t dp_vector[1],dp_input_root,dp_input_slots[4],dp_targets[2];
static unsigned char dp_input_system[0x180],dp_input_backend[8];
static uint32_t dp_ready;static unsigned dp_private,dp_mutation;static uintptr_t dp_mutation_at;
static BOOL lp_test_raw(uintptr_t at,void *out,SIZE_T n) {
    for(unsigned i=0;i<48;++i)if(overlap(at,n,f_node(i)+0x9F8,8) ||
        overlap(at,n,f_node(i)+DB67_TEXT_STRING_HEADER_OFFSET,16)){++dp_private;return fail("dialog_forbidden_field");}
    BOOL okay=FALSE;
    if(at==module_base+0xFABFF30u && n==8){memcpy(out,&dp_input_root,8);okay=TRUE;}
    else if(at==module_base+0xEBFD5B0u && n==8){memcpy(out,&dp_targets[0],8);okay=TRUE;}
    else if(at==module_base+0xEBFD5D0u && n==8){memcpy(out,&dp_targets[1],8);okay=TRUE;}
    else if(at==module_base+0xFA3FD78u && n==4){memcpy(out,&dp_ready,4);okay=TRUE;}
    else {
        const unsigned slots[4]={0x18,0x20,0x30,0x28};
        for(unsigned i=0;i<4;++i)if(at==module_base+0xC45DE38u+slots[i] && n==8){memcpy(out,&dp_input_slots[i],8);okay=TRUE;break;}
        if(!okay)okay=read_bytes(at,out,n);
    }
    if(okay && dp_mutation && at==dp_mutation_at) {
        if(dp_mutation==1)f_u64(f_nodes[45],0xE0,(uintptr_t)f_context+8);
        if(dp_mutation==2)f_children[44][0]=f_node(47);
        if(dp_mutation==3)dp_vector[0]=f_node(33);
        dp_mutation=0;
    }
    return okay;
}
static void dp_setup(void) {
    setup();dp_private=dp_mutation=0;dp_mutation_at=0;
    f_object(44,DB67_VT_WINDOW_RVA,1,"");f_link(1,44);
    f_object(45,DB67_VT_TEXT_RVA,44,"message_text");f_link(44,45);
    f_object(46,DB67_VT_BUTTON_RVA,44,"button_ok");f_link(44,46);
    f_object(47,DB67_VT_TEXT_RVA,46,"label");f_link(46,47);
    f_u64(f_nodes[45],DB67_TEXT_STRING_HEADER_OFFSET,(uintptr_t)f_private_payload);
    dp_vector[0]=f_node(44);f_u64(f_context,0x2F0,(uintptr_t)dp_vector);f_u32(f_context,0x2F8,1);f_u32(f_context,0x2FC,1);
    for(unsigned i=0;i<48;++i){f_u32(f_nodes[i],0x110,0x3f800000u);f_u32(f_nodes[i],0x114,0x3f800000u);}
    ZeroMemory(dp_input_system,sizeof(dp_input_system));ZeroMemory(dp_input_backend,sizeof(dp_input_backend));
    dp_input_root=(uintptr_t)dp_input_system;f_u64(dp_input_system,0x178,(uintptr_t)dp_input_backend);
    f_u64(dp_input_backend,0,module_base+0xC45DE38u);
    const unsigned methods[4]={0xBEDA10,0xBEDA90,0xBEDAD0,0xBEDB50};
    for(unsigned i=0;i<4;++i)dp_input_slots[i]=module_base+methods[i];
    dp_targets[0]=module_base+0xB0AF440u;dp_targets[1]=module_base+0xB0AF500u;dp_ready=1;
}
static void dp_refused(LpSnapshot *s,const char *reason) {
    memset(s,0xa5,sizeof(*s));CHECK(!lp_collect(s));CHECK(zeroed(s,sizeof(*s)));
    if(strcmp(refusal,reason))fprintf(stderr,"expected=%s observed=%s\n",reason,refusal);
    CHECK(!strcmp(refusal,reason));CHECK(!private_reads && !dp_private);
}
int main(void) {
    static LpSnapshot s;
    dp_setup();CHECK(lp_collect(&s));CHECK(s.dialog_count==4 && s.dialog[3].depth==2 &&
        !strcmp(s.dialog[1].widget.name,"message_text") && !strcmp(s.dialog[2].widget.name,"button_ok"));
    CHECK(!private_reads && !dp_private && s.input.local_ready);
    dp_setup();dp_vector[0]=f_node(33);dp_refused(&s,"dialog_exact_role");
    dp_setup();f_name(44,"other");dp_refused(&s,"dialog_exact_role");
    dp_setup();f_u32(f_nodes[44],0x104,1);dp_refused(&s,"dialog_exact_role");
    dp_setup();f_u64(f_nodes[45],0xF0,f_node(46));dp_refused(&s,"dialog_child_identity");
    dp_setup();f_u64(f_nodes[45],0xE0,(uintptr_t)f_context+8);dp_refused(&s,"dialog_child_identity");
    dp_setup();f_u64(f_nodes[45],0,module_base+0x1234);dp_refused(&s,"list_unrecognized_widget_type");
    dp_setup();f_u32(f_nodes[46],0x104,65);dp_refused(&s,"dialog_subtree_bounds");
    dp_setup();f_children[44][1]=f_node(45);dp_refused(&s,"dialog_duplicate_or_cycle");
    dp_setup();f_children[46][0]=f_node(44);dp_refused(&s,"dialog_duplicate_or_cycle");
    dp_setup();dp_mutation=1;dp_mutation_at=module_base+0xC45DE38u+0x28u;dp_refused(&s,"list_metadata_changed");
    dp_setup();dp_mutation=2;dp_mutation_at=module_base+0xC45DE38u+0x28u;dp_refused(&s,"list_metadata_changed");
    dp_setup();dp_mutation=3;dp_mutation_at=module_base+0xC45DE38u+0x28u;dp_refused(&s,"list_metadata_changed");
    CHECK(!private_reads && !dp_private);
    printf("PASS compat_db67_dialog_probe checks=%u private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0\n",checks);
    return 0;
}
#endif
