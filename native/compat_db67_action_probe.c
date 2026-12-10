/* Separate DB67 metadata probe; no game calls, state writes, input or speech.
 * Sources: compat-mode-contract/action/layout-20261111. Only ID8 and outer16
 * action models. Structural reader/profile below remain frozen and unchanged. */
#ifdef EU5_ACTION_SELFTEST
#define EU5_COMPAT_SELFTEST
#endif
#define main compat_structural_probe_unused_main
#include "compat_db67_probe.c"
#undef main

#define AP_MODEL_VT 0xCCEE658u
#define AP_MANAGER 0x9F8u
#define AP_VECTOR 0xA00u
#define AP_DESC_LIMIT 16u
#define AP_RANGES 2048u
#define AP_CHAIN 32u
#define AP_BLOCK 0xFBA39D0u
#define AP_INPUT_ROOT 0xFABFF30u
typedef struct ApRange {uintptr_t at;unsigned size;unsigned char value[16];} ApRange;
typedef struct ApLedger {ApRange ranges[AP_RANGES];unsigned count;} ApLedger;
typedef struct ApWidget {Meta meta;uint32_t alpha[2],size[2];} ApWidget;
typedef struct ApChain {ApWidget nodes[AP_CHAIN];unsigned count;} ApChain;
typedef struct ApModel {uintptr_t address,vt,owner;uint32_t primary;} ApModel;
typedef struct ApDescriptor {uint32_t primary,kind,mask;unsigned char tag,d0,subkind,validity;} ApDescriptor;
typedef struct ApTarget {
    BOOL present;unsigned id;unsigned char state8f0;uintptr_t button,manager,array;uint32_t capacity,count,lateral;
    ApModel model[2];ApDescriptor descriptors[AP_DESC_LIMIT];ApChain chain;
} ApTarget;
typedef struct ApContext {uintptr_t context,root,special,focus[2],capture[3];uint32_t modal[5];} ApContext;
typedef struct ApInput {BOOL observed;uintptr_t root,backend,vt,method[3];} ApInput;
typedef struct ApSnapshot {
    Snapshot structural;ApTarget targets[2];ApContext contexts[DB67_ROOT_SLOTS];
    ApChain panel,view,document,settings,achievements[32];unsigned settings_count,achievements_count;
    BOOL achievements_settings_layer[32];unsigned char global_block;ApInput input;
} ApSnapshot;
#ifdef EU5_ACTION_SELFTEST
static BOOL ap_test_raw(uintptr_t,void *,SIZE_T);
#endif
static BOOL ap_raw(uintptr_t at,void *out,SIZE_T n) {
#ifdef EU5_ACTION_SELFTEST
    return ap_test_raw(at,out,n);
#else
    return read_bytes(at,out,n);
#endif
}
static BOOL ap_read(ApLedger *l,uintptr_t at,void *out,unsigned size) {
    if(!size || size>16u || l->count>=AP_RANGES)return fail("action_read_budget");
    unsigned char value[16]={0};
    if(!ap_raw(at,value,size))return FALSE;
    ApRange *r=&l->ranges[l->count++];r->at=at;r->size=size;
    memcpy(r->value,value,size);memcpy(out,value,size);return TRUE;
}
static BOOL ap_bytes(ApLedger *l,uintptr_t at,void *out,unsigned size) {
    for(unsigned done=0;done<size;) {
        unsigned n=size-done;if(n>16u)n=16u;
        if(!ap_read(l,at+done,(unsigned char *)out+done,n))return FALSE;done+=n;
    }
    return TRUE;
}
static BOOL ap_final(ApLedger *l) {
    unsigned char value[16];
    for(unsigned pass=0;pass<2;++pass)for(unsigned j=0;j<l->count;++j) {
        unsigned i=pass?j:l->count-j-1u;ApRange *r=&l->ranges[i];
        if(!ap_raw(r->at,value,r->size) || memcmp(value,r->value,r->size))return fail("action_metadata_changed");
    }
    SecureZeroMemory(value,sizeof(value));return TRUE;
}
static BOOL ap_widget(ApLedger *l,uintptr_t at,ApWidget *out) {
    ZeroMemory(out,sizeof(*out));Meta *m=&out->meta;m->address=at;
    if(!ap_read(l,at,&m->vt,8) || m->vt<module_base || m->vt>=module_base+DB67_SIZE_OF_IMAGE ||
       !ap_read(l,at+0xD8,&m->flags,4) || !ap_read(l,at+0xE0,&m->context,8) || !pointer_ok(m->context) ||
       !ap_read(l,at+0xF0,&m->parent,8) || !ap_read(l,at+0x104,&m->count,4) || m->count>CHILD_LIMIT ||
       !ap_read(l,at+0x110,out->alpha,8) || !ap_read(l,at+0x130,out->size,8))return fail("action_widget_metadata");
    return TRUE;
}
static BOOL ap_children(ApLedger *l,uintptr_t at,uintptr_t children[CHILD_LIMIT],uint32_t *count) {
    unsigned char h[16];uintptr_t array=0;uint32_t n=0,capacity=0;
    if(!ap_read(l,at+0xF8,h,16))return FALSE;
    memcpy(&array,h,8);memcpy(&capacity,h+8,4);memcpy(&n,h+12,4);
    if(n>CHILD_LIMIT || capacity<n || capacity>65536u || (n && !pointer_ok(array)))return fail("action_children_bounds");
    if(n && !ap_bytes(l,array,children,n*8u))return FALSE;
    for(unsigned i=0;i<n;++i) {
        if(!pointer_ok(children[i]))return fail("action_child_pointer");
        for(unsigned j=0;j<i;++j)if(children[i]==children[j])return fail("action_duplicate_child");
    }
    *count=n;return TRUE;
}
static BOOL ap_chain(ApLedger *l,const Snapshot *s,const Meta *initial,ApChain *out) {
    uintptr_t at=initial->address,context=initial->context;ZeroMemory(out,sizeof(*out));
    while(at) {
        if(out->count>=AP_CHAIN)return fail("action_chain_limit");
        for(unsigned i=0;i<out->count;++i)if(out->nodes[i].meta.address==at)return fail("action_parent_cycle");
        ApWidget *node=&out->nodes[out->count++];
        if(!ap_widget(l,at,node) || node->meta.context!=context)return fail("action_chain_context");
        if(out->count==1u && !same_meta(initial,&node->meta))return fail("action_role_changed");
        uintptr_t parent=node->meta.parent;
        if(parent) {
            uintptr_t children[CHILD_LIMIT];uint32_t count=0;unsigned matches=0;
            if(!ap_children(l,parent,children,&count))return FALSE;
            for(unsigned i=0;i<count;++i)matches+=children[i]==at;
            if(matches!=1u)return fail("action_parent_membership");
        } else {
            unsigned matches=0;
            for(unsigned i=0;i<s->root_count;++i)matches+=s->roots[i]==at && s->contexts[i]==context;
            if(matches!=1u || node->meta.vt!=module_base+DB67_VT_WIDGET_RVA)return fail("action_root_identity");
        }
        at=parent;
    }
    return out->count!=0;
}
/* Only technical names of root-level windows; identifiers are never exported. */
static BOOL ap_name(ApLedger *l,uintptr_t at,unsigned *name) {
    unsigned char h[16],value[64]={0};uintptr_t p=0;uint32_t n=0,capacity=0;*name=0;
    if(!ap_read(l,at+0x198,h,16))return FALSE;
    if(h[15]&0x80u) {
        memcpy(&p,h,8);memcpy(&n,h+8,4);memcpy(&capacity,h+12,4);capacity&=0x7fffffffu;
        if(n>=64u || capacity<=n || capacity>1048576u || !pointer_ok(p))return fail("action_name_header");
        if(!ap_bytes(l,p,value,n+1u))return FALSE;
    } else {n=h[15];if(n>14u)return fail("action_name_header");memcpy(value,h,n+1u);}
    if(value[n] || memchr(value,0,n))return fail("action_name_terminator");
    const char *allowed[]={"windows_layer","jomini_settings_window","achievements_window"};
    for(unsigned i=0;i<3;++i)if(strlen(allowed[i])==n && !memcmp(value,allowed[i],n))*name=i+1u;
    SecureZeroMemory(value,sizeof(value));return TRUE;
}
static BOOL ap_windows(ApLedger *l,ApSnapshot *out) {
    const Snapshot *s=&out->structural;uintptr_t settings_parent=0;
    for(unsigned r=0;r<s->root_count;++r) {
        uintptr_t children[CHILD_LIMIT];uint32_t count=0;
        if(!ap_children(l,s->roots[r],children,&count))return FALSE;
        for(unsigned i=0;i<count;++i) {
            unsigned name=0;if(!ap_name(l,children[i],&name))return FALSE;if(name!=1u)continue;
            ApWidget layer;
            if(!ap_widget(l,children[i],&layer) || layer.meta.parent!=s->roots[r] ||
               layer.meta.context!=s->contexts[r] || layer.meta.vt!=module_base+DB67_VT_WIDGET_RVA)return fail("action_windows_layer");
            uintptr_t windows[CHILD_LIMIT];uint32_t n=0;if(!ap_children(l,children[i],windows,&n))return FALSE;
            for(unsigned j=0;j<n;++j) {
                if(!ap_name(l,windows[j],&name))return FALSE;if(name!=2u && name!=3u)continue;
                ApWidget w;if(!ap_widget(l,windows[j],&w) || w.meta.vt!=module_base+DB67_VT_WINDOW_RVA ||
                    w.meta.context!=s->contexts[r] || w.meta.parent!=children[i])return fail("action_window_identity");
                if(name==2u) {
                    if(out->settings_count++)return fail("action_duplicate_settings");
                    settings_parent=children[i];if(!ap_chain(l,s,&w.meta,&out->settings))return FALSE;
                } else {
                    if(out->achievements_count>=32u)return fail("action_achievements_limit");
                    if(!ap_chain(l,s,&w.meta,&out->achievements[out->achievements_count++]))return FALSE;
                }
            }
        }
    }
    for(unsigned i=0;i<out->achievements_count;++i) {
        const Meta *w=&out->achievements[i].nodes[0].meta;
        out->achievements_settings_layer[i]=out->settings_count &&
            w->parent==settings_parent && w->context==out->settings.nodes[0].meta.context;
    }
    return TRUE;
}
static BOOL ap_target(ApLedger *l,const Snapshot *s,const Role *role,unsigned id,ApTarget *out) {
    ZeroMemory(out,sizeof(*out));out->id=id;out->present=role->present;
    if(!role->present)return TRUE;
    out->button=role->button.address;
    if((id!=8u && id!=16u) || role->button.vt!=module_base+DB67_VT_BUTTON_RVA ||
       !ap_chain(l,s,&role->button,&out->chain) ||
       !ap_read(l,out->button+0x8F0,&out->state8f0,1) ||
       !ap_read(l,out->button+AP_MANAGER,&out->manager,8))return fail("action_target_identity");
    if(out->manager) {
        if(!pointer_ok(out->manager) || !ap_read(l,out->manager+0x88,&out->model[0].address,8) ||
           !ap_read(l,out->manager+0x10,&out->model[1].address,8) ||
           !ap_read(l,out->manager+0xA0,&out->lateral,4))return fail("action_manager");
        for(unsigned i=0;i<2;++i)if(out->model[i].address) {
            ApModel *m=&out->model[i];
            if(!pointer_ok(m->address) || !ap_read(l,m->address,&m->vt,8) || m->vt!=module_base+AP_MODEL_VT ||
               !ap_read(l,m->address+0x10,&m->owner,8) || m->owner!=out->button ||
               !ap_read(l,m->address+0x18,&m->primary,4) || m->primary!=0u)return fail("action_bound_model");
        }
    }
    unsigned char h[16];if(!ap_read(l,out->button+AP_VECTOR,h,16))return FALSE;
    memcpy(&out->array,h,8);memcpy(&out->capacity,h+8,4);memcpy(&out->count,h+12,4);
    if(out->count>AP_DESC_LIMIT || out->capacity<out->count || out->capacity>256u ||
       (out->count && (!pointer_ok(out->array) || out->array>0x00007FFFFFFFFFFFULL-out->count*0x270u)))return fail("action_descriptor_bounds");
    for(unsigned i=0;i<out->count;++i) {
        uintptr_t at=out->array+i*0x270u;ApDescriptor *d=&out->descriptors[i];
        if(!ap_read(l,at+0x268,&d->tag,1))return FALSE;
        if(d->tag>1u)return fail("action_descriptor_tag");
        uint32_t code[3];if(!ap_read(l,at+(d->tag?0x1D0:0xB4),code,12))return FALSE;
        d->primary=code[0];d->kind=code[1];d->mask=code[2];
        if(d->primary>1u || d->kind>1u || (d->mask&~7u))return fail("action_descriptor_codes");
        if(!d->tag) {if(!ap_read(l,at+0xD0,&d->d0,1))return FALSE;}
        else if(!ap_read(l,at+0x118,&d->subkind,1) || !ap_read(l,at+0x120,&d->validity,1) ||
                d->subkind>2u)return fail("action_dynamic_metadata");
    }
    return TRUE;
}
static BOOL ap_input(ApLedger *l,ApInput *out) {
    ZeroMemory(out,sizeof(*out));const unsigned slots[3]={0x20,0x30,0x28};
    if(!ap_read(l,module_base+AP_INPUT_ROOT,&out->root,8))return FALSE;
    if(!out->root)return TRUE;
    if(!pointer_ok(out->root) || !ap_read(l,out->root+0x178,&out->backend,8))return fail("action_input_root");
    if(!out->backend)return TRUE;
    if(!pointer_ok(out->backend) || !ap_read(l,out->backend,&out->vt,8) ||
       out->vt<module_base || out->vt>=module_base+DB67_SIZE_OF_IMAGE-0x38u)return fail("action_input_vtable");
    for(unsigned i=0;i<3;++i)if(!ap_read(l,out->vt+slots[i],&out->method[i],8) ||
        out->method[i]<module_base || out->method[i]>=module_base+DB67_SIZE_OF_IMAGE)return fail("action_input_method");
    out->observed=TRUE;return TRUE;
}
static BOOL ap_collect(ApSnapshot *out) {
    static ApSnapshot candidate;static Snapshot final_structure;static ApLedger ledger;
    ZeroMemory(out,sizeof(*out));ZeroMemory(&candidate,sizeof(candidate));ZeroMemory(&ledger,sizeof(ledger));
    BOOL okay=collect(&candidate.structural);
    if(okay && !candidate.structural.menu[8].present)okay=fail("action_credits_menu_missing");
    if(okay)okay=ap_chain(&ledger,&candidate.structural,&candidate.structural.panel,&candidate.panel);
    if(okay && candidate.structural.has_view)okay=ap_chain(&ledger,&candidate.structural,&candidate.structural.view,&candidate.view);
    if(okay && candidate.structural.has_document)okay=ap_chain(&ledger,&candidate.structural,&candidate.structural.document,&candidate.document);
    const unsigned counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    const unsigned focus[2]={0x118,0x120},capture_fields[3]={0x130,0x148,0x150};
    for(unsigned i=0;okay && i<candidate.structural.root_count;++i) {
        ApContext *c=&candidate.contexts[i];c->context=candidate.structural.contexts[i];c->root=candidate.structural.roots[i];
        okay=ap_read(&ledger,c->context+0xE0,&c->special,8);
        for(unsigned j=0;okay && j<5;++j)okay=ap_read(&ledger,c->context+counts[j],&c->modal[j],4);
        for(unsigned j=0;okay && j<2;++j)okay=ap_read(&ledger,c->context+focus[j],&c->focus[j],8);
        for(unsigned j=0;okay && j<3;++j)okay=ap_read(&ledger,c->context+capture_fields[j],&c->capture[j],8);
    }
    if(okay)okay=ap_windows(&ledger,&candidate) && ap_read(&ledger,module_base+AP_BLOCK,&candidate.global_block,1) &&
        ap_target(&ledger,&candidate.structural,&candidate.structural.menu[8],8,&candidate.targets[0]) &&
        ap_target(&ledger,&candidate.structural,&candidate.structural.back,16,&candidate.targets[1]) &&
        ap_input(&ledger,&candidate.input);
    if(okay)okay=collect(&final_structure) && same_snapshot(&candidate.structural,&final_structure);
    if(okay)okay=ap_final(&ledger);
    if(okay)*out=candidate;else fail("action_snapshot_changed");
    SecureZeroMemory(&candidate,sizeof(candidate));SecureZeroMemory(&final_structure,sizeof(final_structure));
    SecureZeroMemory(&ledger,sizeof(ledger));return okay;
}
#ifndef EU5_ACTION_SELFTEST
static void ap_print_chain(const ApChain *c) {
    printf("[");for(unsigned i=0;i<c->count;++i) {
        const ApWidget *w=&c->nodes[i];if(i)printf(",");printf("{\"meta\":");print_meta(&w->meta);
        printf(",\"flags22_candidate\":%u,\"alpha_bits\":[%u,%u],\"size_bits\":[%u,%u]}",
            w->meta.flags&0x3fffffu,w->alpha[0],w->alpha[1],w->size[0],w->size[1]);
    }printf("]");
}
static void ap_print_target(const ApTarget *t) {
    printf("{\"id\":%u,\"present\":%s",t->id,t->present?"true":"false");if(!t->present){printf("}");return;}
    printf(",\"button\":\"%llx\",\"raw_state8f0\":%u,\"manager\":\"%llx\",\"lateral\":%u,\"models\":[",
        (unsigned long long)t->button,t->state8f0,(unsigned long long)t->manager,t->lateral);
    for(unsigned i=0;i<2;++i){const ApModel *m=&t->model[i];if(i)printf(",");
        printf("{\"kind\":%u,\"address\":\"%llx\",\"type_rva\":\"%llx\",\"owner\":\"%llx\",\"primary\":%u}",i,
            (unsigned long long)m->address,(unsigned long long)(m->address?m->vt-module_base:0),
            (unsigned long long)m->owner,m->primary);}
    printf("],\"descriptor_count\":%u,\"descriptor_capacity\":%u,\"descriptors\":[",t->count,t->capacity);
    for(unsigned i=0;i<t->count;++i) {
        const ApDescriptor *d=&t->descriptors[i];if(i)printf(",");
        printf("{\"index\":%u,\"tag\":%u,\"primary\":%u,\"kind\":%u,\"required_mask\":%u",i,d->tag,d->primary,d->kind,d->mask);
        if(!d->tag)printf(",\"d0\":%u,\"literal_visible_bit\":%s,\"literal_enabled_bit\":%s",d->d0,d->d0&1u?"true":"false",d->d0&2u?"true":"false");
        else printf(",\"subkind\":%u,\"validity\":%u,\"visibility\":\"unresolved\",\"enable\":\"unresolved\"",d->subkind,d->validity);
        printf("}");
    }
    printf("],\"ancestors\":");ap_print_chain(&t->chain);printf(",\"action_ready\":false}");
}
int main(int argc,char **argv) {
    ULONGLONG pid64=0,creation=0;int code=2;WCHAR path[32768];DWORD size=32768;static ApSnapshot result;
    reset_budget();
    if(argc!=4 || !decimal(argv[1],&pid64) || pid64>UINT32_MAX || !decimal(argv[2],&creation) ||
       (strcmp(argv[3],"menu") && strcmp(argv[3],"credits-open") && strcmp(argv[3],"credits-closed")))return 1;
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
    if(!ap_collect(&result))goto done;
    if(!identity_current(creation) || !exact_file(path) || !identity_current(creation)){fail("final_process_or_exe_changed");goto done;}
    code=0;
done:
    printf("{\"kind\":\"EU5DB67ActionMetadataProbe\",\"schema\":1,\"status\":\"%s\",\"reason\":\"%s\",\"profile\":\"%s\",\"pid\":%llu,\"creation\":%llu,\"requested_phase\":\"%s\",\"reads\":%llu,\"bytes\":%llu,\"elapsed_ms\":%lu,\"game_calls\":0,\"memory_scan\":false,\"private_payload_reads\":0,\"text_payload_dereferences\":0,\"mode_evaluated\":false,\"action_ready\":false",
        code?"refused":"metadata_observed",refusal?refusal:"none",DB67_PROFILE_ID,pid64,creation,argv[3],
        (unsigned long long)reads,(unsigned long long)bytes,(unsigned long)(GetTickCount()-started));
    if(!code) {
        printf(",\"input_backend\":{\"backend_observed\":%s,\"root\":\"%llx\",\"backend\":\"%llx\",\"vtable_rva\":\"%llx\",\"method_rvas\":[\"%llx\",\"%llx\",\"%llx\"]}",
            result.input.observed?"true":"false",(unsigned long long)result.input.root,(unsigned long long)result.input.backend,
            (unsigned long long)(result.input.observed?result.input.vt-module_base:0),
            (unsigned long long)(result.input.observed?result.input.method[0]-module_base:0),
            (unsigned long long)(result.input.observed?result.input.method[1]-module_base:0),
            (unsigned long long)(result.input.observed?result.input.method[2]-module_base:0));
        printf(",\"ready_tiers\":{\"structural_snapshot\":true,\"stable_state_metadata\":true,\"native_mode\":false,\"native_picker\":false,\"action\":false},\"global_block\":%u,\"targets\":[",result.global_block);
        ap_print_target(&result.targets[0]);printf(",");ap_print_target(&result.targets[1]);printf("],\"contexts\":[");
        for(unsigned i=0;i<result.structural.root_count;++i) {
            const ApContext *c=&result.contexts[i];if(i)printf(",");
            printf("{\"address\":\"%llx\",\"root\":\"%llx\",\"special\":\"%llx\",\"modal_counts\":[%u,%u,%u,%u,%u],\"focus\":[\"%llx\",\"%llx\"],\"capture\":[\"%llx\",\"%llx\",\"%llx\"]}",
                (unsigned long long)c->context,(unsigned long long)c->root,(unsigned long long)c->special,
                c->modal[0],c->modal[1],c->modal[2],c->modal[3],c->modal[4],
                (unsigned long long)c->focus[0],(unsigned long long)c->focus[1],
                (unsigned long long)c->capture[0],(unsigned long long)c->capture[1],(unsigned long long)c->capture[2]);
        }
        printf("],\"panel\":");ap_print_chain(&result.panel);printf(",\"credits_view\":");ap_print_chain(&result.view);
        printf(",\"credits_document\":");ap_print_chain(&result.document);printf(",\"settings_count\":%u,\"settings\":",result.settings_count);ap_print_chain(&result.settings);
        printf(",\"achievements_count\":%u,\"achievements\":[",result.achievements_count);
        for(unsigned i=0;i<result.achievements_count;++i) {
            if(i)printf(",");printf("{\"settings_layer_member\":%s,\"ancestors\":",
                result.achievements_settings_layer[i]?"true":"false");
            ap_print_chain(&result.achievements[i]);printf("}");
        }printf("]");
    }
    printf("}\n");SecureZeroMemory(&result,sizeof(result));if(process_handle)CloseHandle(process_handle);return code;
}
#else
/* Synthetic own-process graph; poison other actions and descriptor payloads. */
static unsigned char ap_managers[2][0x180],ap_models[2][2][0x20],ap_descriptors[2][AP_DESC_LIMIT][0x270],ap_block;
static unsigned ap_private_reads,ap_mutation;static uintptr_t ap_mutation_at;
static unsigned char ap_input_system[0x180],ap_input_backend[8];
static uintptr_t ap_input_root,ap_input_methods[3];
static unsigned char ap_extra_nodes[4][0xA20],ap_extra_context[0x400];
static uintptr_t ap_extra_children[4][CHILD_LIMIT];
static BOOL ap_test_raw(uintptr_t at,void *out,SIZE_T n) {
    for(unsigned i=0;i<48;++i)if(i!=21u && i!=38u && overlap(at,n,f_node(i)+AP_MANAGER,8)) {
        ++ap_private_reads;return fail("other_action_read");
    }
    for(unsigned t=0;t<2;++t)for(unsigned i=0;i<AP_DESC_LIMIT;++i) {
        uintptr_t p=(uintptr_t)ap_descriptors[t][i];
        if(!overlap(at,n,p,0x270))continue;
        BOOL allowed=(at==p+0x268 && n==1) || (at==p+0xB4 && n==12) || (at==p+0x1D0 && n==12) ||
            (at==p+0xD0 && n==1) || (at==p+0x118 && n==1) || (at==p+0x120 && n==1);
        if(!allowed){++ap_private_reads;return fail("descriptor_payload_read");}
    }
    BOOL okay;
    if(at==module_base+AP_BLOCK && n==1){*(unsigned char *)out=ap_block;okay=TRUE;}
    else if(at==module_base+AP_INPUT_ROOT && n==8){memcpy(out,&ap_input_root,8);okay=TRUE;}
    else if(n==8 && (at==module_base+0xC000000u+0x20u || at==module_base+0xC000000u+0x30u || at==module_base+0xC000000u+0x28u)) {
        unsigned i=at==module_base+0xC000000u+0x20u?0u:at==module_base+0xC000000u+0x30u?1u:2u;
        memcpy(out,&ap_input_methods[i],8);okay=TRUE;
    } else okay=read_bytes(at,out,n);
    if(okay && ap_mutation && at==ap_mutation_at) {
        if(ap_mutation==1)f_u64(ap_models[0][0],0x10,f_node(20));
        if(ap_mutation==2)ap_descriptors[0][0][0xD0]^=2u;
        if(ap_mutation==3)f_u64(f_context,0x118,f_node(20));
        if(ap_mutation==4)f_u32(f_nodes[47],0xD8,0x4010);
        if(ap_mutation==5)f_u64(ap_input_system,0x178,0);
        if(ap_mutation==6)f_u64(ap_extra_nodes[3],0xE0,(uintptr_t)f_context);
        ap_mutation=0;
    }
    return okay;
}
static void ap_setup(void) {
    setup();ZeroMemory(ap_managers,sizeof(ap_managers));ZeroMemory(ap_models,sizeof(ap_models));
    ZeroMemory(ap_descriptors,sizeof(ap_descriptors));ap_block=0;ap_private_reads=ap_mutation=0;ap_mutation_at=0;
    for(unsigned i=0;i<48;++i) {
        f_u32(f_nodes[i],0x110,0x3f800000u);f_u32(f_nodes[i],0x114,0x3f800000u);
        f_u32(f_nodes[i],0x130,0x42c80000u);f_u32(f_nodes[i],0x134,0x41a00000u);
    }
    ZeroMemory(ap_input_system,sizeof(ap_input_system));ZeroMemory(ap_input_backend,sizeof(ap_input_backend));
    ap_input_root=(uintptr_t)ap_input_system;f_u64(ap_input_system,0x178,(uintptr_t)ap_input_backend);
    f_u64(ap_input_backend,0,module_base+0xC000000u);
    for(unsigned i=0;i<3;++i)ap_input_methods[i]=module_base+0x100000u+i*0x1000u;
    const unsigned node[2]={21,38};
    for(unsigned t=0;t<2;++t) {
        f_nodes[node[t]][0x8F0]=1;
        f_u64(f_nodes[node[t]],AP_MANAGER,(uintptr_t)ap_managers[t]);
        f_u64(ap_managers[t],0x88,(uintptr_t)ap_models[t][0]);
        f_u64(ap_models[t][0],0,module_base+AP_MODEL_VT);f_u64(ap_models[t][0],0x10,f_node(node[t]));
        f_u64(f_nodes[node[t]],AP_VECTOR,(uintptr_t)ap_descriptors[t]);f_u32(f_nodes[node[t]],AP_VECTOR+8,AP_DESC_LIMIT);f_u32(f_nodes[node[t]],AP_VECTOR+12,1);
        ap_descriptors[t][0][0xD0]=3;
    }
    f_object(45,DB67_VT_WIDGET_RVA,0,"windows_layer");f_link(0,45);
    f_object(46,DB67_VT_WINDOW_RVA,45,"jomini_settings_window");f_link(45,46);
    f_object(47,DB67_VT_WINDOW_RVA,45,"achievements_window");f_link(45,47);
    f_u32(f_nodes[46],0xD8,0x204018);f_u32(f_nodes[47],0xD8,0x224018);
}
static void ap_second_context(void) {
    ZeroMemory(ap_extra_nodes,sizeof(ap_extra_nodes));ZeroMemory(ap_extra_context,sizeof(ap_extra_context));
    ZeroMemory(ap_extra_children,sizeof(ap_extra_children));
    const char *extra_names[]={"_root_","_tools_dialog_","windows_layer","achievements_window"};
    const unsigned parent[]={UINT32_MAX,0,0,2};
    for(unsigned i=0;i<4;++i) {
        unsigned char *node=ap_extra_nodes[i],*h=node+0x198;size_t n=strlen(extra_names[i]);
        f_u64(node,0,module_base+(i==3?DB67_VT_WINDOW_RVA:DB67_VT_WIDGET_RVA));
        f_u64(node,0xE0,(uintptr_t)ap_extra_context);
        f_u64(node,0xF0,parent[i]==UINT32_MAX?0:(uintptr_t)ap_extra_nodes[parent[i]]);
        f_u64(node,0xF8,(uintptr_t)ap_extra_children[i]);f_u32(node,0x100,CHILD_LIMIT);
        f_u32(node,0x110,0x3f800000u);f_u32(node,0x114,0x3f800000u);
        f_u32(node,0x130,0x42c80000u);f_u32(node,0x134,0x41a00000u);
        if(n<=14u){memcpy(h,extra_names[i],n+1u);h[15]=(unsigned char)n;}
        else {f_u64(h,0,(uintptr_t)extra_names[i]);f_u32(h,8,(uint32_t)n);f_u32(h,12,(uint32_t)n+1u+0x80000000u);}
    }
    ap_extra_children[0][0]=(uintptr_t)ap_extra_nodes[1];ap_extra_children[0][1]=(uintptr_t)ap_extra_nodes[2];
    ap_extra_children[2][0]=(uintptr_t)ap_extra_nodes[3];f_u32(ap_extra_nodes[0],0x104,2);f_u32(ap_extra_nodes[2],0x104,1);
    f_u32(ap_extra_nodes[3],0xD8,0x224018);f_u64(ap_extra_context,0xD8,(uintptr_t)ap_extra_nodes[0]);
    f_u64(f_table,16,(uintptr_t)ap_extra_context);f_table[24]=1;
}
static void ap_refused(ApSnapshot *s,const char *reason) {
    memset(s,0xa5,sizeof(*s));CHECK(!ap_collect(s));CHECK(zeroed(s,sizeof(*s)));
    CHECK(!strcmp(refusal,reason));CHECK(!private_reads && !ap_private_reads);
}
int main(void) {
    static ApSnapshot s;
    ap_setup();CHECK(ap_collect(&s));CHECK(s.targets[0].id==8 && s.targets[1].id==16);
    CHECK(s.targets[0].model[0].owner==f_node(21) && s.targets[1].model[0].owner==f_node(38));
    CHECK(s.settings_count==1 && s.achievements_count==1 && s.settings.nodes[0].meta.flags==0x204018);
    CHECK(s.targets[0].descriptors[0].d0==3 && !private_reads && !ap_private_reads);
    ap_setup();ap_descriptors[0][0][0x268]=1;ap_descriptors[0][0][0x118]=2;ap_descriptors[0][0][0x120]=1;
    f_u32(ap_descriptors[0][0],0xB4,0xdeadbeefu); /* Wrong union branch must not supply codes. */
    f_u32(ap_descriptors[0][0],0x1D4,1);f_u32(ap_descriptors[0][0],0x1D8,4);
    f_u64(ap_managers[0],0x10,(uintptr_t)ap_models[0][1]);
    f_u64(ap_models[0][1],0,module_base+AP_MODEL_VT);f_u64(ap_models[0][1],0x10,f_node(21));
    CHECK(ap_collect(&s) && s.targets[0].descriptors[0].tag==1 && s.targets[0].descriptors[0].subkind==2 &&
        s.targets[0].descriptors[0].kind==1 && s.targets[0].descriptors[0].mask==4 &&
        s.targets[0].model[1].owner==f_node(21));
    ap_setup();f_u64(ap_models[0][0],0,module_base+DB67_VT_BUTTON_RVA);ap_refused(&s,"action_bound_model");
    ap_setup();f_u64(ap_models[0][0],0x10,f_node(20));ap_refused(&s,"action_bound_model");
    ap_setup();f_u32(ap_models[0][0],0x18,1);ap_refused(&s,"action_bound_model");
    ap_setup();f_u64(f_nodes[21],AP_MANAGER,0x1234);ap_refused(&s,"action_manager");
    ap_setup();f_u32(f_nodes[21],AP_VECTOR+12,AP_DESC_LIMIT+1);ap_refused(&s,"action_descriptor_bounds");
    ap_setup();f_u32(f_nodes[21],AP_VECTOR+8,0);ap_refused(&s,"action_descriptor_bounds");
    ap_setup();ap_descriptors[0][0][0x268]=2;ap_refused(&s,"action_descriptor_tag");
    ap_setup();f_u32(ap_descriptors[0][0],0xB8,2);ap_refused(&s,"action_descriptor_codes");
    ap_setup();f_u32(ap_descriptors[0][0],0xBC,8);ap_refused(&s,"action_descriptor_codes");
    ap_setup();ap_descriptors[0][0][0x268]=1;ap_descriptors[0][0][0x118]=3;ap_refused(&s,"action_dynamic_metadata");
    ap_setup();ap_mutation=1;ap_mutation_at=(uintptr_t)ap_models[0][0]+0x18;ap_refused(&s,"action_metadata_changed");
    ap_setup();ap_mutation=2;ap_mutation_at=(uintptr_t)ap_descriptors[0][0]+0xD0;ap_refused(&s,"action_metadata_changed");
    ap_setup();ap_mutation=3;ap_mutation_at=(uintptr_t)f_context+0x118;ap_refused(&s,"action_metadata_changed");
    ap_setup();ap_mutation=4;ap_mutation_at=f_node(47)+0x110;ap_refused(&s,"action_role_changed");
    ap_setup();f_name(47,"jomini_settings_window");ap_refused(&s,"action_duplicate_settings");
    ap_setup();f_u64(f_nodes[47],0xE0,(uintptr_t)f_context+8);ap_refused(&s,"action_window_identity");
    ap_setup();f_u64(f_nodes[21],AP_MANAGER,0);CHECK(ap_collect(&s) && !s.targets[0].manager);
    ap_setup();f_u64(f_context,0x118,(uintptr_t)f_private_payload);f_u64(f_context,0x130,(uintptr_t)f_private_payload);
    CHECK(ap_collect(&s) && s.contexts[0].focus[0]==(uintptr_t)f_private_payload && !private_reads && !ap_private_reads);
    ap_setup();f_u32(f_nodes[2],0x104,1);CHECK(ap_collect(&s) && !s.targets[1].present && !s.view.count && !s.document.count);
    ap_setup();f_u32(f_nodes[21],0xD8,0x6038);f_nodes[21][0x8F0]=0x5a;
    CHECK(ap_collect(&s) && s.targets[0].chain.nodes[0].meta.flags==0x6038 && s.targets[0].state8f0==0x5a);
    ap_setup();CHECK(ap_collect(&s) && s.input.observed && s.input.root==ap_input_root &&
        s.input.backend==(uintptr_t)ap_input_backend && s.input.method[1]==module_base+0x101000u);
    ap_setup();ap_input_root=0;CHECK(ap_collect(&s) && !s.input.observed && !s.input.backend);
    ap_setup();f_u64(ap_input_system,0x178,0);CHECK(ap_collect(&s) && !s.input.observed && s.input.root);
    ap_setup();f_u64(ap_input_backend,0,module_base-8u);ap_refused(&s,"action_input_vtable");
    ap_setup();ap_input_methods[1]=module_base+DB67_SIZE_OF_IMAGE;ap_refused(&s,"action_input_method");
    ap_setup();ap_mutation=5;ap_mutation_at=module_base+0xC000000u+0x28u;ap_refused(&s,"action_metadata_changed");
    ap_setup();ap_second_context();
    CHECK(ap_collect(&s) && s.structural.root_count==2 && s.settings_count==1 && s.achievements_count==2);
    CHECK(s.achievements_settings_layer[0] && !s.achievements_settings_layer[1] &&
        s.achievements[1].nodes[0].meta.context==(uintptr_t)ap_extra_context);
    ap_setup();ap_second_context();ap_mutation=6;ap_mutation_at=module_base+0xC000000u+0x28u;
    ap_refused(&s,"action_metadata_changed");
    ap_setup();BYTE expected[32]=DB67_EXE_SHA256_BYTES;CHECK(hash_matches(expected));expected[0]^=1;CHECK(!hash_matches(expected));
    CHECK(!private_reads && !ap_private_reads);
    printf("PASS compat_db67_action_probe checks=%u private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0\n",checks);
    return 0;
}
#endif
