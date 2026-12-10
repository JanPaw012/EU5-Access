/* Bounded native-preflight metadata, ID8 and outer Credits Back only.
 * No native calls, text payloads, input, model mutation or action admission. */
#ifdef EU5_PREFLIGHT_SELFTEST
#define EU5_COMPAT_SELFTEST
#endif
#define main compat_structural_probe_unused_main
#include "compat_db67_probe.c"
#undef main
#include "db67_input_readiness.inc"
#define NP_RANGES 2048u
#define NP_CALLBACKS 32u
#define NP_POLICY_GLOBAL 0xFBA3108u
#define NP_POLICY_VT 0xC467F98u
#define NP_POLICY_SECONDARY 0xC468080u

typedef struct NpRange {uintptr_t at;unsigned size;unsigned char bytes[16];} NpRange;
typedef struct NpLedger {NpRange range[NP_RANGES];unsigned count;} NpLedger;
typedef struct NpVector {uintptr_t array;int32_t capacity,count;} NpVector;
typedef struct NpCallback {uintptr_t pointer,vt,method;} NpCallback;
typedef struct NpList {NpVector vector;int32_t iterator,end;NpCallback callback[NP_CALLBACKS];} NpList;
typedef struct NpCache {
    uintptr_t context,pointer;NpVector widget,animation;int32_t widget_index,animation_index;
    unsigned char excluded;BOOL mapped;uint32_t lock_word;
} NpCache;
typedef struct NpPicker {Meta meta;uintptr_t method58,material,material_vt,material_method30;NpCache cache;} NpPicker;
typedef struct NpTarget {
    unsigned id;BOOL present,has_inner;NpPicker picker,inner;uintptr_t manager,single,confirm,pending;
    uintptr_t model_vt,model_owner;uint32_t model_primary,lateral,mask,blocked_masks[2];unsigned char state;
    NpCallback before;NpList list[6];
} NpTarget;
typedef struct NpPolicy {
    uintptr_t pointer,vt,secondary,index_pointer;uint64_t value_tag;int32_t index,value;NpVector options;
} NpPolicy;
typedef struct NpSnapshot {Snapshot structural;NpTarget target[2];NpPolicy policy;Db67InputReadiness input;} NpSnapshot;
#ifdef EU5_PREFLIGHT_SELFTEST
static BOOL np_test_read(uintptr_t,void *,SIZE_T);
#endif
static BOOL np_raw(uintptr_t at,void *out,SIZE_T size) {
#ifdef EU5_PREFLIGHT_SELFTEST
    return np_test_read(at,out,size);
#else
    return read_bytes(at,out,size);
#endif
}
static BOOL np_read(NpLedger *l,uintptr_t at,void *out,unsigned size) {
    unsigned char value[16]={0};
    if(!size || size>16 || l->count>=NP_RANGES)return fail("preflight_read_budget");
    if(!np_raw(at,value,size))return FALSE;
    NpRange *r=&l->range[l->count++];r->at=at;r->size=size;memcpy(r->bytes,value,size);memcpy(out,value,size);return TRUE;
}
static int np_input_read(void *opaque,uintptr_t at,void *out,size_t size) {
    return size<=16u && np_read(opaque,at,out,(unsigned)size);
}
static BOOL np_final(NpLedger *l) {
    unsigned char value[16];
    for(unsigned pass=0;pass<2;++pass)for(unsigned j=0;j<l->count;++j) {
        NpRange *r=&l->range[pass?j:l->count-1u-j];
        if(!np_raw(r->at,value,r->size) || memcmp(value,r->bytes,r->size))return fail("preflight_changed");
    }
    SecureZeroMemory(value,sizeof(value));return TRUE;
}
static BOOL np_image(uintptr_t at) {return at>=module_base && at<module_base+DB67_SIZE_OF_IMAGE;}
static BOOL np_array(uintptr_t pointer,unsigned count,unsigned stride) {
    return !count || (pointer_ok(pointer) && pointer<=UINT64_C(0x00007fffffffffff)-(uint64_t)count*stride);
}
static BOOL np_vector(NpLedger *l,uintptr_t at,NpVector *v,unsigned limit,unsigned stride) {
    unsigned char h[16];if(!np_read(l,at,h,16))return FALSE;
    memcpy(&v->array,h,8);memcpy(&v->capacity,h+8,4);memcpy(&v->count,h+12,4);
    return (v->count>=0 && v->capacity>=v->count && (unsigned)v->capacity<=limit &&
        np_array(v->array,(unsigned)v->count,stride)) || fail("preflight_vector_bounds");
}
static BOOL np_callback(NpLedger *l,uintptr_t pointer,NpCallback *c) {
    c->pointer=pointer;if(!pointer)return TRUE;
    return (pointer_ok(pointer) && np_read(l,pointer,&c->vt,8) && np_image(c->vt) &&
        np_read(l,c->vt+0x10,&c->method,8) && np_image(c->method)) || fail("preflight_callback_metadata");
}
static BOOL np_list(NpLedger *l,uintptr_t at,NpList *v) {
    if(!np_vector(l,at,&v->vector,256u,72u) || v->vector.count>(int32_t)NP_CALLBACKS ||
       !np_read(l,at+0x18,&v->iterator,4) || !np_read(l,at+0x1C,&v->end,4) ||
       v->iterator<0 || v->iterator>v->end || v->end<0 || v->end>v->vector.capacity)return fail("preflight_list_bounds");
    for(int32_t i=0;i<v->vector.count;++i) {
        uintptr_t callback=0;if(!np_read(l,v->vector.array+(uintptr_t)i*72u+64u,&callback,8) || !callback ||
            !np_callback(l,callback,&v->callback[i]))return fail("preflight_list_callback");
    }
    return TRUE;
}
static BOOL np_policy(NpLedger *l,NpPolicy *p) {
    if(!np_read(l,module_base+NP_POLICY_GLOBAL,&p->pointer,8) || !pointer_ok(p->pointer) ||
       !np_read(l,p->pointer,&p->vt,8) || p->vt!=module_base+NP_POLICY_VT ||
       !np_read(l,p->pointer+8,&p->secondary,8) || p->secondary!=module_base+NP_POLICY_SECONDARY ||
       !np_read(l,p->pointer+0xE8,&p->value_tag,8) ||
       !np_vector(l,p->pointer+0x198,&p->options,64u,4u))return fail("preflight_policy_identity");
    p->index_pointer=p->pointer+0xF0;
    if((p->value_tag&1u) && (!np_read(l,p->pointer+0xF0,&p->index_pointer,8) || !pointer_ok(p->index_pointer)))
        return fail("preflight_policy_index_pointer");
    if(!np_read(l,p->index_pointer,&p->index,4) || p->index<0 || p->index>=p->options.count)
        return fail("preflight_policy_index_bounds");
    if(!np_read(l,p->options.array+(uintptr_t)p->index*4u,&p->value,4))return FALSE;
    return (p->value>=0 && p->value<=1) || fail("preflight_policy_variant");
}
static BOOL np_cache(NpLedger *l,const Meta *m,NpCache *c) {
    c->context=m->context;c->animation_index=-1;
    if(!np_read(l,m->address+0x244,&c->widget_index,4) || !np_read(l,m->context+0xC8,&c->pointer,8))return FALSE;
    if(!c->pointer)return TRUE;
    if(!pointer_ok(c->pointer) || !np_read(l,module_base+0xFB899ACu,&c->lock_word,4) || (c->lock_word&1u))
        return fail("preflight_cache_busy");
    if(!np_vector(l,c->pointer+0x88,&c->widget,1048576u,0x70u) ||
       !np_vector(l,c->pointer+8,&c->animation,1048576u,0x2A8u))return FALSE;
    if(c->widget_index==-1 || !c->widget.array)return TRUE;
    if(c->widget_index<0 || c->widget_index>=c->widget.count)return fail("preflight_cache_widget_index");
    if(!np_read(l,c->widget.array+(uintptr_t)c->widget_index*0x70u+0x2Cu,&c->animation_index,4))return FALSE;
    if(c->animation_index==-1)return TRUE;
    if(c->animation_index<0 || c->animation_index>=c->animation.count)return fail("preflight_cache_animation_index");
    if(!np_read(l,c->animation.array+(uintptr_t)c->animation_index*0x2A8u+0x2A0u,&c->excluded,1))return FALSE;
    c->mapped=TRUE;return TRUE;
}
static BOOL np_picker(NpLedger *l,const Meta *m,NpPicker *p) {
    p->meta=*m;uintptr_t context=0,vt=0;
    if(!np_read(l,m->address,&vt,8) || vt!=m->vt || vt!=module_base+DB67_VT_BUTTON_RVA ||
       !np_read(l,m->address+0xE0,&context,8) || context!=m->context ||
       !np_read(l,vt+0x58,&p->method58,8) || p->method58!=module_base+0xA0B8E10u ||
       !np_read(l,m->address+0xD0,&p->material,8))return fail("preflight_button_identity");
    if(p->material && (!pointer_ok(p->material) ||
       !np_read(l,p->material,&p->material_vt,8) || !np_image(p->material_vt) ||
       !np_read(l,p->material_vt+0x30,&p->material_method30,8) || !np_image(p->material_method30)))
        return fail("preflight_button_material");
    return np_cache(l,m,&p->cache);
}
static BOOL np_target(NpLedger *l,const Role *role,unsigned id,NpTarget *t) {
    static const unsigned group[6]={0x468,0x2C8,0x508,0x2E8,0x3C8,0x308};
    t->id=id;t->present=role->present;if(!role->present)return TRUE;
    uintptr_t button=role->button.address,before=0;
    if(!np_picker(l,&role->button,&t->picker) || !np_read(l,button+0x8F0,&t->state,1) ||
       !np_read(l,button+0x8E8,&t->mask,4) || !np_read(l,button+0x8E0,t->blocked_masks,8) ||
       !np_read(l,button+0x9F8,&t->manager,8) || !pointer_ok(t->manager) ||
       !np_read(l,t->manager+0x88,&t->single,8) || !pointer_ok(t->single) ||
       !np_read(l,t->manager+0x10,&t->confirm,8) || !np_read(l,t->manager+0xA0,&t->lateral,4) ||
       !np_read(l,t->manager+0x130,&before,8) || !np_read(l,t->manager+0x170,&t->pending,8) ||
       !np_callback(l,before,&t->before) || !np_read(l,t->single,&t->model_vt,8) || t->model_vt!=module_base+0xCCEE658u ||
       !np_read(l,t->single+0x10,&t->model_owner,8) || t->model_owner!=button ||
       !np_read(l,t->single+0x18,&t->model_primary,4) || t->model_primary!=0)return fail("preflight_manager_identity");
    for(unsigned i=0;i<6;++i)if(!np_list(l,button+group[i],&t->list[i]))return FALSE;
    t->has_inner=role->has_inner;
    if(t->has_inner && !np_picker(l,&role->inner,&t->inner))return FALSE;
    return TRUE;
}
static BOOL np_input(NpLedger *l,Db67InputReadiness *out) {
    Db67ModeInput expected={0};Db67ModeTarget target={0};target.image_base=module_base;
    if(!np_read(l,module_base+DB67_MODE_INPUT_ROOT_RVA,&expected.root,8) || !pointer_ok(expected.root) ||
       !np_read(l,expected.root+0x178,&expected.backend,8) || !pointer_ok(expected.backend))return fail("preflight_input_root");
    expected.vtable=module_base+DB67_INPUT_VTABLE_RVA;
    expected.method[0]=module_base+DB67_INPUT_SHIFT_METHOD_RVA;
    expected.method[1]=module_base+DB67_INPUT_CTRL_METHOD_RVA;
    expected.method[2]=module_base+DB67_INPUT_ALT_METHOD_RVA;
    Db67InputReadOps ops={l,np_input_read};
    return db67_input_readiness_check(&ops,&target,&expected,out)==DB67_INPUT_READY || fail("preflight_input_not_ready");
}
static BOOL np_collect(NpSnapshot *out) {
    static NpSnapshot candidate;static Snapshot last;static NpLedger ledger;
    ZeroMemory(out,sizeof(*out));ZeroMemory(&candidate,sizeof(candidate));ZeroMemory(&ledger,sizeof(ledger));
    BOOL okay=collect(&candidate.structural) && candidate.structural.menu[8].present &&
        np_policy(&ledger,&candidate.policy) && np_input(&ledger,&candidate.input) &&
        np_target(&ledger,&candidate.structural.menu[8],8,&candidate.target[0]) &&
        np_target(&ledger,&candidate.structural.back,16,&candidate.target[1]);
    if(okay)okay=collect(&last) && same_snapshot(&candidate.structural,&last) && np_final(&ledger);
    if(okay)*out=candidate;else fail("preflight_not_stable");
    SecureZeroMemory(&candidate,sizeof(candidate));SecureZeroMemory(&last,sizeof(last));SecureZeroMemory(&ledger,sizeof(ledger));return okay;
}
#ifndef EU5_PREFLIGHT_SELFTEST
static void np_print_vector(const NpVector *v) {
    printf("{\"array\":\"%llx\",\"capacity\":%d,\"count\":%d}",(unsigned long long)v->array,v->capacity,v->count);
}
static void np_print_callback(const NpCallback *c) {
    printf("{\"pointer\":\"%llx\",\"vtable_rva\":\"%llx\",\"method10_rva\":\"%llx\"}",(unsigned long long)c->pointer,
        (unsigned long long)(c->vt?c->vt-module_base:0),(unsigned long long)(c->method?c->method-module_base:0));
}
static void np_print_picker(const NpPicker *p) {
    const NpCache *c=&p->cache;
    printf("{\"widget\":\"%llx\",\"context\":\"%llx\",\"flags_d8\":%u,\"method58_rva\":\"%llx\",\"material\":\"%llx\",\"material_vtable_rva\":\"%llx\",\"material_method30_rva\":\"%llx\",\"material_present\":%s,\"cache\":{\"pointer\":\"%llx\",\"lock_word\":%u,\"widget_index\":%d,\"animation_index\":%d,\"mapped\":%s,\"excluded\":%u,\"widgets\":",
        (unsigned long long)p->meta.address,(unsigned long long)p->meta.context,p->meta.flags,(unsigned long long)(p->method58-module_base),
        (unsigned long long)p->material,(unsigned long long)(p->material_vt?p->material_vt-module_base:0),
        (unsigned long long)(p->material_method30?p->material_method30-module_base:0),p->material?"true":"false",
        (unsigned long long)c->pointer,c->lock_word,c->widget_index,c->animation_index,c->mapped?"true":"false",c->excluded);
    np_print_vector(&c->widget);printf(",\"animations\":");np_print_vector(&c->animation);printf("}}");
}
static void np_print_target(const NpTarget *t) {
    printf("{\"id\":%u,\"present\":%s",t->id,t->present?"true":"false");if(!t->present){printf("}");return;}
    printf(",\"state8f0\":%u,\"primary_mask8e8\":%u,\"blocked_masks\":[%u,%u],\"manager\":\"%llx\",\"single\":\"%llx\",\"confirm\":\"%llx\",\"pending170\":\"%llx\",\"lateral_a0\":%u,\"model_vtable_rva\":\"%llx\",\"model_owner\":\"%llx\",\"model_primary\":%u,\"before130\":",
        t->state,t->mask,t->blocked_masks[0],t->blocked_masks[1],(unsigned long long)t->manager,(unsigned long long)t->single,
        (unsigned long long)t->confirm,(unsigned long long)t->pending,t->lateral,(unsigned long long)(t->model_vt-module_base),
        (unsigned long long)t->model_owner,t->model_primary);
    np_print_callback(&t->before);printf(",\"picker\":");np_print_picker(&t->picker);printf(",\"inner_picker\":");
    if(t->has_inner)np_print_picker(&t->inner);else printf("null");printf(",\"lists\":[");
    static const unsigned group[6]={0x468,0x2C8,0x508,0x2E8,0x3C8,0x308};
    for(unsigned i=0;i<6;++i){const NpList *l=&t->list[i];if(i)printf(",");
        printf("{\"offset\":\"%x\",\"vector\":",group[i]);np_print_vector(&l->vector);
        printf(",\"iterator\":%d,\"end\":%d,\"callbacks\":[",l->iterator,l->end);
        for(int32_t j=0;j<l->vector.count;++j){if(j)printf(",");np_print_callback(&l->callback[j]);}printf("]}");
    }printf("]}");
}
int main(int argc,char **argv) {
    ULONGLONG pid64=0,creation=0;int code=2;WCHAR path[32768];DWORD path_size=32768;static NpSnapshot result;reset_budget();
    if(argc!=4 || !decimal(argv[1],&pid64) || pid64>UINT32_MAX || !decimal(argv[2],&creation) ||
       (strcmp(argv[3],"menu") && strcmp(argv[3],"credits-open") && strcmp(argv[3],"credits-closed")))return 1;
    process_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid64);
    if(!process_handle){fail("process_unavailable");goto done;}
    if(!identity_current(creation) || !QueryFullProcessImageNameW(process_handle,0,path,&path_size)){fail("process_identity");goto done;}
    if(!exact_file(path)){fail("exe_hash_mismatch");goto done;}
    HANDLE list=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid64);
    if(list==INVALID_HANDLE_VALUE){fail("module_snapshot");goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL found=Module32FirstW(list,&module) && !_wcsicmp(module.szModule,L"eu5.exe") &&
        !_wcsicmp(module.szExePath,path) && module.modBaseSize==DB67_SIZE_OF_IMAGE;
    CloseHandle(list);if(!found){fail("module_identity");goto done;}module_base=(uintptr_t)module.modBaseAddr;
    reset_budget();IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    if(!read_bytes(module_base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<=0 || dos.e_lfanew>0x10000 ||
       !read_bytes(module_base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) || nt.Signature!=IMAGE_NT_SIGNATURE ||
       nt.FileHeader.Machine!=DB67_PE_MACHINE || nt.FileHeader.TimeDateStamp!=DB67_COFF_TIMESTAMP ||
       nt.OptionalHeader.Magic!=DB67_PE_OPTIONAL_MAGIC || nt.OptionalHeader.SizeOfImage!=DB67_SIZE_OF_IMAGE){fail("mapped_image_identity");goto done;}
    if(!np_collect(&result))goto done;
    if(!identity_current(creation) || !exact_file(path) || !identity_current(creation)){fail("final_process_or_exe_changed");goto done;}
    code=0;
done:
    printf("{\"kind\":\"EU5DB67NativePreflightMetadataProbe\",\"schema\":1,\"status\":\"%s\",\"reason\":\"%s\",\"profile\":\"%s\",\"pid\":%llu,\"creation\":%llu,\"requested_phase\":\"%s\",\"reads\":%llu,\"bytes\":%llu,\"elapsed_ms\":%lu,\"game_calls\":0,\"memory_scan\":false,\"private_payload_reads\":0,\"text_payload_dereferences\":0,\"mode_evaluated\":false,\"action_ready\":false,\"phase_state_proven\":false",
        code?"refused":"metadata_observed",refusal?refusal:"none",DB67_PROFILE_ID,pid64,creation,argv[3],
        (unsigned long long)reads,(unsigned long long)bytes,(unsigned long)(GetTickCount()-started));
    if(!code) {
        const NpPolicy *p=&result.policy;
        printf(",\"stable\":true,\"module_base\":\"%llx\",\"policy\":{\"pointer\":\"%llx\",\"vtable_rva\":\"%llx\",\"secondary_vtable_rva\":\"%llx\",\"heap_index\":%s,\"index\":%d,\"value\":%d,\"options\":",
            (unsigned long long)module_base,(unsigned long long)p->pointer,(unsigned long long)(p->vt-module_base),
            (unsigned long long)(p->secondary-module_base),(p->value_tag&1u)?"true":"false",p->index,p->value);
        np_print_vector(&p->options);printf("},\"input_readiness\":{\"exact_backend\":true,\"exact_methods\":true,\"exact_dispatch\":true,\"initialized\":%u},\"targets\":[",result.input.initialized);
        np_print_target(&result.target[0]);printf(",");np_print_target(&result.target[1]);printf("]");
    }
    printf("}\n");SecureZeroMemory(&result,sizeof(result));if(process_handle)CloseHandle(process_handle);return code;
}
#else
/* All objects are synthetic and local. No executable callbacks are invoked. */
typedef struct NpCell {uintptr_t at;uint64_t value;unsigned size;} NpCell;
static NpCell np_cells[16];static unsigned np_cells_count,np_private,np_mutation;static uintptr_t np_mutation_at;
static unsigned char np_policy_object[0x1B0],np_managers[2][0x180],np_models[2][0x20],np_materials[3][8];
static unsigned char np_cache_object[0x170],np_slots[3][0x70],np_animations[3][0x2A8],np_system[0x180],np_backend[8];
static unsigned char np_list_records[2][72],np_callback_object[8];static uint32_t np_options[2],np_index;
static void np_cell(uintptr_t at,uint64_t value,unsigned size){np_cells[np_cells_count++]=(NpCell){at,value,size};}
static BOOL np_test_read(uintptr_t at,void *out,SIZE_T n) {
    for(unsigned i=0;i<48;++i)if(i!=21u && i!=38u && overlap(at,n,f_node(i)+0x9F8,8)){
        ++np_private;return fail("other_action_read");}
    for(unsigned i=0;i<3;++i){
        if(overlap(at,n,(uintptr_t)np_slots[i],0x70) && !(at==(uintptr_t)np_slots[i]+0x2C && n==4)){
            ++np_private;return fail("cache_payload_read");}
        if(overlap(at,n,(uintptr_t)np_animations[i],0x2A8) && !(at==(uintptr_t)np_animations[i]+0x2A0 && n==1)){
            ++np_private;return fail("animation_payload_read");}
    }
    for(unsigned i=0;i<2;++i)if(overlap(at,n,(uintptr_t)np_list_records[i],72) && !(at==(uintptr_t)np_list_records[i]+64 && n==8)){
        ++np_private;return fail("action_payload_read");}
    BOOL okay=FALSE;
    for(unsigned i=0;i<np_cells_count;++i)if(at==np_cells[i].at && n==np_cells[i].size){memcpy(out,&np_cells[i].value,n);okay=TRUE;break;}
    if(!okay)okay=read_bytes(at,out,n);
    if(okay && np_mutation && at==np_mutation_at){
        if(np_mutation==1)np_options[0]^=1u;
        if(np_mutation==2)f_u32(np_slots[0],0x2C,2);
        if(np_mutation==3)f_u64(np_models[0],0x10,f_node(20));
        if(np_mutation==4)np_animations[0][0x2A0]^=1u;
        if(np_mutation==5)f_u64(np_materials[0],0,module_base+0xC100008u);
        np_mutation=0;
    }
    return okay;
}
static void np_setup(void) {
    setup();ZeroMemory(np_policy_object,sizeof(np_policy_object));ZeroMemory(np_managers,sizeof(np_managers));
    ZeroMemory(np_models,sizeof(np_models));ZeroMemory(np_cache_object,sizeof(np_cache_object));ZeroMemory(np_slots,sizeof(np_slots));
    ZeroMemory(np_animations,sizeof(np_animations));ZeroMemory(np_system,sizeof(np_system));ZeroMemory(np_list_records,sizeof(np_list_records));
    np_cells_count=np_private=np_mutation=0;np_mutation_at=0;np_options[0]=0;np_options[1]=1;np_index=0;
    np_cell(module_base+NP_POLICY_GLOBAL,(uintptr_t)np_policy_object,8);
    f_u64(np_policy_object,0,module_base+NP_POLICY_VT);f_u64(np_policy_object,8,module_base+NP_POLICY_SECONDARY);
    f_u64(np_policy_object,0x198,(uintptr_t)np_options);f_u32(np_policy_object,0x1A0,2);f_u32(np_policy_object,0x1A4,2);
    f_u64(np_system,0x178,(uintptr_t)np_backend);f_u64(np_backend,0,module_base+DB67_INPUT_VTABLE_RVA);
    np_cell(module_base+DB67_MODE_INPUT_ROOT_RVA,(uintptr_t)np_system,8);
    np_cell(module_base+DB67_INPUT_VTABLE_RVA+0x18,module_base+DB67_INPUT_KEY_METHOD_RVA,8);
    np_cell(module_base+DB67_INPUT_VTABLE_RVA+0x20,module_base+DB67_INPUT_SHIFT_METHOD_RVA,8);
    np_cell(module_base+DB67_INPUT_VTABLE_RVA+0x30,module_base+DB67_INPUT_CTRL_METHOD_RVA,8);
    np_cell(module_base+DB67_INPUT_VTABLE_RVA+0x28,module_base+DB67_INPUT_ALT_METHOD_RVA,8);
    np_cell(module_base+DB67_INPUT_STATE_DISPATCH_RVA,module_base+DB67_INPUT_STATE_TARGET_RVA,8);
    np_cell(module_base+DB67_INPUT_INDEX_DISPATCH_RVA,module_base+DB67_INPUT_INDEX_TARGET_RVA,8);
    np_cell(module_base+DB67_INPUT_INITIALIZED_RVA,1,4);
    np_cell(module_base+DB67_VT_BUTTON_RVA+0x58,module_base+0xA0B8E10u,8);
    np_cell(module_base+0xC100000u+0x30,module_base+0x100000u,8);
    np_cell(module_base+0xC100100u+0x10,module_base+0x100100u,8);
    np_cell(module_base+0xFB899ACu,0,4);
    f_u64(np_callback_object,0,module_base+0xC100100u);
    f_u64(f_context,0xC8,(uintptr_t)np_cache_object);
    f_u64(np_cache_object,0x88,(uintptr_t)np_slots);f_u32(np_cache_object,0x90,3);f_u32(np_cache_object,0x94,3);
    f_u64(np_cache_object,8,(uintptr_t)np_animations);f_u32(np_cache_object,0x10,3);f_u32(np_cache_object,0x14,3);
    const unsigned nodes[3]={21,38,39};
    for(unsigned i=0;i<3;++i){f_u32(f_nodes[nodes[i]],0x244,i);f_u32(np_slots[i],0x2C,i);
        f_u64(f_nodes[nodes[i]],0xD0,(uintptr_t)np_materials[i]);f_u64(np_materials[i],0,module_base+0xC100000u);}
    for(unsigned i=0;i<2;++i){f_u64(f_nodes[nodes[i]],0x9F8,(uintptr_t)np_managers[i]);
        f_u64(np_managers[i],0x88,(uintptr_t)np_models[i]);f_u64(np_models[i],0,module_base+0xCCEE658u);
        f_u64(np_models[i],0x10,f_node(nodes[i]));f_u32(f_nodes[nodes[i]],0x8E8,1);}
}
static void np_refused(NpSnapshot *s,const char *reason) {
    memset(s,0xa5,sizeof(*s));CHECK(!np_collect(s));CHECK(zeroed(s,sizeof(*s)));CHECK(!strcmp(refusal,reason));CHECK(!private_reads && !np_private);
}
int main(void) {
    static NpSnapshot s;
    np_setup();CHECK(np_collect(&s));CHECK(s.target[0].id==8 && s.target[1].id==16 && s.target[1].has_inner);
    CHECK(s.policy.value==0 && s.target[0].picker.cache.mapped && s.target[1].inner.cache.animation_index==2 && s.input.initialized==1);
    CHECK(!private_reads && !np_private);
    np_setup();f_u64(np_policy_object,0xE8,1);np_index=1;f_u64(np_policy_object,0xF0,(uintptr_t)&np_index);
    CHECK(np_collect(&s) && s.policy.value==1 && s.policy.index==1);
    np_setup();f_u64(f_context,0xC8,0);CHECK(np_collect(&s) && !s.target[0].picker.cache.pointer);
    np_setup();f_u32(f_nodes[21],0x244,UINT32_MAX);CHECK(np_collect(&s) && !s.target[0].picker.cache.mapped);
    np_setup();f_u32(np_slots[0],0x2C,UINT32_MAX);CHECK(np_collect(&s) && !s.target[0].picker.cache.mapped);
    np_setup();f_u64(f_nodes[38],0xD0,0);CHECK(np_collect(&s) && !s.target[1].picker.material);
    np_setup();np_animations[0][0x2A0]=1;CHECK(np_collect(&s) && s.target[0].picker.cache.excluded==1);
    np_setup();f_u64(f_nodes[21],0x468,(uintptr_t)np_list_records);f_u32(f_nodes[21],0x470,2);f_u32(f_nodes[21],0x474,2);
    f_u64(np_list_records[0],64,(uintptr_t)np_callback_object);f_u64(np_list_records[1],64,(uintptr_t)np_callback_object);
    f_u64(np_managers[0],0x130,(uintptr_t)np_callback_object);
    CHECK(np_collect(&s) && s.target[0].list[0].vector.count==2 && s.target[0].before.pointer==(uintptr_t)np_callback_object);
    np_setup();f_u64(np_policy_object,0,module_base+NP_POLICY_VT+8);np_refused(&s,"preflight_policy_identity");
    np_setup();f_u32(np_policy_object,0xF0,2);np_refused(&s,"preflight_policy_index_bounds");
    np_setup();f_u32(np_policy_object,0xF0,UINT32_MAX);np_refused(&s,"preflight_policy_index_bounds");
    np_setup();f_u32(np_policy_object,0x1A0,1);np_refused(&s,"preflight_vector_bounds");
    np_setup();f_u64(np_policy_object,0xE8,1);f_u64(np_policy_object,0xF0,1);np_refused(&s,"preflight_policy_index_pointer");
    np_setup();np_options[0]=2;np_refused(&s,"preflight_policy_variant");
    np_setup();f_u32(f_nodes[21],0x244,3);np_refused(&s,"preflight_cache_widget_index");
    np_setup();f_u32(np_slots[0],0x2C,3);np_refused(&s,"preflight_cache_animation_index");
    np_setup();f_u32(np_cache_object,0x14,4);np_refused(&s,"preflight_vector_bounds");
    np_setup();np_cells[np_cells_count-1].value=1;np_refused(&s,"preflight_cache_busy");
    np_setup();f_u64(np_materials[0],0,1);np_refused(&s,"preflight_button_material");
    np_setup();f_u64(np_models[0],0x10,f_node(20));np_refused(&s,"preflight_manager_identity");
    np_setup();f_u32(f_nodes[21],0x474,33);np_refused(&s,"preflight_vector_bounds");
    np_setup();np_cells[8].value=0;np_refused(&s,"preflight_input_not_ready");
    const uintptr_t change_at[5]={(uintptr_t)&np_options[0],(uintptr_t)np_slots[0]+0x2C,(uintptr_t)np_models[0]+0x10,
        (uintptr_t)np_animations[0]+0x2A0,(uintptr_t)np_materials[0]};
    for(unsigned i=0;i<5;++i){np_setup();np_mutation=i+1;np_mutation_at=change_at[i];np_refused(&s,"preflight_changed");}
    np_setup();forbidden=(uintptr_t)np_options;memset(&s,0xa5,sizeof(s));CHECK(!np_collect(&s));CHECK(zeroed(&s,sizeof(s)) && forbidden_reads==1);
    CHECK(!private_reads && !np_private);
    printf("PASS compat_db67_native_preflight_probe checks=%u private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0\n",checks);
    return 0;
}
#endif