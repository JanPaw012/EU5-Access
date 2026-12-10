/* Separate event-tail/material metadata adapter. No game calls or admission. */
#ifdef EU5_EVENT_PREFLIGHT_SELFTEST
#define main event_existing_module_fixture_unused_main
#include "db67_native_preflight_selftest.c"
#undef main
#else
#define main event_structural_probe_unused_main
#include "compat_db67_probe.c"
#undef main
#include "db67_native_preflight.inc"
#endif
#define EP_MAX_RANGES 8192u
#define EP_PID 47740u
#define EP_CREATION UINT64_C(134388383042308989)
typedef struct EpRange {uintptr_t at;size_t size;unsigned char bytes[16];} EpRange;
typedef struct EpLedger {Db67NativeReadOps source;EpRange ranges[EP_MAX_RANGES];unsigned count,reason;} EpLedger;
typedef struct EpBinding {unsigned id,present;uintptr_t button,context,inner;} EpBinding;
typedef struct EpSnapshot {EpBinding binding[2];Db67NativePreflightMetadata target[2];} EpSnapshot;
static int ep_read(void *opaque,uintptr_t at,void *out,size_t size) {
    EpLedger *l=opaque;memset(out,0,size);
    if(!size || size>16 || l->count==EP_MAX_RANGES){l->reason=DB67_NATIVE_BUDGET;return 0;}
    if(!l->source.read(l->source.opaque,at,out,size)){l->reason=DB67_NATIVE_UNREADABLE;return 0;}
    EpRange *r=&l->ranges[l->count++];r->at=at;r->size=size;memcpy(r->bytes,out,size);return 1;
}
static unsigned ep_final(EpLedger *l) {
    unsigned char bytes[16];
    if(l->reason)return l->reason;
    for(unsigned pass=0;pass<2;++pass) {
        for(unsigned j=0;j<l->count;++j) {
            const EpRange *r=&l->ranges[pass?j:l->count-1u-j];
            if(!l->source.read(l->source.opaque,r->at,bytes,r->size))return DB67_NATIVE_UNREADABLE;
            if(memcmp(r->bytes,bytes,r->size))return DB67_NATIVE_CHANGED;
        }
    }
    return DB67_NATIVE_METADATA_OBSERVED;
}
static unsigned ep_one(EpLedger *l,uintptr_t base,const EpBinding *binding,Db67NativePreflightMetadata *out) {
    memset(out,0,sizeof(*out));
    if(!binding || (binding->id!=8 && binding->id!=16) || !binding->present || !dnp_pointer(binding->button) ||
       !dnp_pointer(binding->context) || (binding->id==8 && binding->inner))return DB67_NATIVE_ARGUMENT;
    Db67NativePreflightTarget target={0};target.context=binding->context;target.inner=binding->inner;
    target.action.image_base=base;target.action.button=binding->button;target.action.entry_id=binding->id;target.action.credits_back=binding->id==16;
    if(!ep_read(l,binding->button+0x9F8,&target.action.manager,8) || !dnp_pointer(target.action.manager) ||
       !ep_read(l,target.action.manager+0x88,&target.action.single_model,8) ||
       !ep_read(l,target.action.manager+0x10,&target.action.confirm_model,8))return DB67_NATIVE_UNREADABLE;
    Db67NativeReadOps ops={l,ep_read};return db67_native_preflight_check(&ops,&target,out);
}
static unsigned ep_capture(EpLedger *l,uintptr_t base,const EpBinding binding[2],EpSnapshot *out) {
    memset(out,0,sizeof(*out));unsigned reason=DB67_NATIVE_ARGUMENT;
    if(binding[0].id!=8 || binding[1].id!=16 || !binding[0].present ||
       (binding[1].present && binding[0].button==binding[1].button))return reason;
    for(unsigned i=0;i<2;++i){out->binding[i]=binding[i];if(!binding[i].present)continue;
        reason=ep_one(l,base,&binding[i],&out->target[i]);if(reason){memset(out,0,sizeof(*out));return reason;}}
    return DB67_NATIVE_METADATA_OBSERVED;
}
static unsigned ep_finish(EpLedger *l,EpSnapshot *out,unsigned reason) {
    if(!reason)reason=ep_final(l);if(reason)memset(out,0,sizeof(*out));return reason;
}
#ifndef EU5_EVENT_PREFLIGHT_SELFTEST
static unsigned ep_native_reason;
static int ep_process_read(void *opaque,uintptr_t at,void *out,size_t size){(void)opaque;return read_bytes(at,out,size);}
static BOOL ep_collect(EpSnapshot *out) {
    static Snapshot first,last;static EpLedger ledger;EpBinding binding[2]={{.id=8},{.id=16}};BOOL okay=FALSE;
    ZeroMemory(out,sizeof(*out));ZeroMemory(&ledger,sizeof(ledger));ledger.source=(Db67NativeReadOps){NULL,ep_process_read};ep_native_reason=0;
    if(!collect(&first) || !first.menu[8].present)goto done;
    const Role *roles[2]={&first.menu[8],&first.back};
    for(unsigned i=0;i<2;++i){const Role *r=roles[i];binding[i].present=r->present;
        if(r->present){binding[i].button=r->button.address;binding[i].context=r->button.context;binding[i].inner=r->has_inner?r->inner.address:0;}}
    ep_native_reason=ep_capture(&ledger,module_base,binding,out);if(ep_native_reason)goto done;
    if(!collect(&last) || !same_snapshot(&first,&last))goto done;
    ep_native_reason=ep_finish(&ledger,out,0);okay=ep_native_reason==0;
 done:
    if(!okay){ZeroMemory(out,sizeof(*out));fail("event_preflight_not_stable");}
    SecureZeroMemory(&ledger,sizeof(ledger));SecureZeroMemory(&first,sizeof(first));SecureZeroMemory(&last,sizeof(last));return okay;
}
static void ep_vector(const Db67NativeVector *v){printf("{\"array\":\"%llx\",\"capacity\":%d,\"count\":%d}",(unsigned long long)v->array,v->capacity,v->count);}
static void ep_callback(const Db67NativeCallback *v){printf("{\"pointer\":\"%llx\",\"vtable_rva\":\"%llx\",\"method10_rva\":\"%llx\"}",(unsigned long long)v->pointer,(unsigned long long)(v->vtable?v->vtable-module_base:0),(unsigned long long)(v->method10?v->method10-module_base:0));}
static void ep_widget(const Db67NativeWidgetMetadata *w){
    const Db67NativeCache *c=&w->cache;
    printf("{\"widget\":\"%llx\",\"context\":\"%llx\",\"vtable_rva\":\"%llx\",\"method58_rva\":\"%llx\",\"material\":\"%llx\",\"material_vtable_rva\":\"%llx\",\"material_method30_rva\":\"%llx\",\"material_mask_observed\":%u,\"material_mask238\":\"%llx\",\"cache\":{\"pointer\":\"%llx\",\"lock_word\":%u,\"widget_index\":%d,\"animation_index\":%d,\"mapped\":%u,\"excluded\":%u,\"widgets\":",
        (unsigned long long)w->binding.widget,(unsigned long long)w->binding.context,(unsigned long long)(w->binding.vtable-module_base),(unsigned long long)(w->method58-module_base),
        (unsigned long long)w->material,(unsigned long long)(w->material_vtable?w->material_vtable-module_base:0),(unsigned long long)(w->material_method30?w->material_method30-module_base:0),w->material_mask_observed,(unsigned long long)w->material_mask238,
        (unsigned long long)c->pointer,c->lock_word,c->widget_index,c->animation_index,c->mapped,c->excluded);
    ep_vector(&c->widgets);printf(",\"animations\":");ep_vector(&c->animations);printf("}}");
}
static void ep_target(const EpBinding *binding,const Db67NativePreflightMetadata *t){
    printf("{\"id\":%u,\"present\":%s",binding->id,binding->present?"true":"false");if(!binding->present){printf("}");return;}
    printf(",\"manager\":\"%llx\",\"single\":\"%llx\",\"confirm\":\"%llx\",\"model_vtable_rva\":\"%llx\",\"model_owner\":\"%llx\",\"model_primary\":%u,\"pending170\":\"%llx\",\"lateral_a0\":%u,\"state8f0\":%u,\"primary_mask8e8\":%u,\"blocked_masks\":[%u,%u],\"before130\":",
        (unsigned long long)t->binding.action.manager,(unsigned long long)t->binding.action.single_model,(unsigned long long)t->binding.action.confirm_model,(unsigned long long)(t->model_vtable-module_base),(unsigned long long)t->model_owner,t->model_primary,
        (unsigned long long)t->pending,t->lateral,t->state,t->primary_mask,t->blocked_masks[0],t->blocked_masks[1]);
    ep_callback(&t->before);printf(",\"widget\":");ep_widget(&t->widget);printf(",\"inner_widget\":");if(binding->inner)ep_widget(&t->inner);else printf("null");
    const Db67NativeEventMetadata *e=&t->events;
    printf(",\"events\":{\"method50_rva\":\"%llx\",\"method240_rva\":\"%llx\",\"click_observer8d0\":\"%llx\",\"propagate8f8\":%u,\"cache_route\":%u,\"indices_sampled\":%s,\"animation_indices\":[%d,%d,%d,%d,%d]},\"policy\":{\"pointer\":\"%llx\",\"vtable_rva\":\"%llx\",\"secondary_vtable_rva\":\"%llx\",\"heap_index\":%s,\"index\":%d,\"value\":%d,\"options\":",
        (unsigned long long)(e->method50-module_base),(unsigned long long)(e->method240-module_base),(unsigned long long)e->click_observer8d0,e->propagate8f8,e->cache_route,e->cache_route==DB67_EVENT_CACHE_INDICES?"true":"false",
        e->animation_index[0],e->animation_index[1],e->animation_index[2],e->animation_index[3],e->animation_index[4],(unsigned long long)t->policy.pointer,(unsigned long long)(t->policy.vtable-module_base),(unsigned long long)(t->policy.secondary-module_base),
        (t->policy.value_tag&1u)?"true":"false",t->policy.index,t->policy.value);ep_vector(&t->policy.options);printf("},\"lists\":[");
    static const unsigned offset[6]={0x468,0x2C8,0x508,0x2E8,0x3C8,0x308};
    for(unsigned i=0;i<6;++i){const Db67NativeList *l=&t->lists[i];if(i)printf(",");printf("{\"offset\":\"%x\",\"vector\":",offset[i]);ep_vector(&l->vector);
        printf(",\"iterator\":%d,\"end\":%d,\"callbacks\":[",l->iterator,l->end);for(int32_t j=0;j<l->vector.count;++j){if(j)printf(",");ep_callback(&l->callback[j]);}printf("]}");}printf("]}");
}
int main(int argc,char **argv) {
    ULONGLONG pid64=0,creation=0;int code=2;WCHAR path[32768];DWORD path_size=32768;static EpSnapshot result;reset_budget();
    (void)db67_native_widget_check;(void)db67_native_widget_cache_check;
    if(argc!=4 || !decimal(argv[1],&pid64) || pid64!=EP_PID || !decimal(argv[2],&creation) || creation!=EP_CREATION ||
       (strcmp(argv[3],"menu") && strcmp(argv[3],"credits-open") && strcmp(argv[3],"credits-closed")))return 1;
    process_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid64);
    if(!process_handle){fail("process_unavailable");goto done;}
    if(!identity_current(creation) || !QueryFullProcessImageNameW(process_handle,0,path,&path_size)){fail("process_identity");goto done;}
    if(!exact_file(path)){fail("exe_hash_mismatch");goto done;}
    HANDLE list=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid64);if(list==INVALID_HANDLE_VALUE){fail("module_snapshot");goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);BOOL found=Module32FirstW(list,&module) && !_wcsicmp(module.szModule,L"eu5.exe") && !_wcsicmp(module.szExePath,path) && module.modBaseSize==DB67_SIZE_OF_IMAGE;
    CloseHandle(list);if(!found){fail("module_identity");goto done;}module_base=(uintptr_t)module.modBaseAddr;
    reset_budget();IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    if(!read_bytes(module_base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<=0 || dos.e_lfanew>0x10000 ||
       !read_bytes(module_base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) || nt.Signature!=IMAGE_NT_SIGNATURE || nt.FileHeader.Machine!=DB67_PE_MACHINE ||
       nt.FileHeader.TimeDateStamp!=DB67_COFF_TIMESTAMP || nt.OptionalHeader.Magic!=DB67_PE_OPTIONAL_MAGIC || nt.OptionalHeader.SizeOfImage!=DB67_SIZE_OF_IMAGE){fail("mapped_image_identity");goto done;}
    if(!ep_collect(&result))goto done;
    if(!identity_current(creation) || !exact_file(path) || !identity_current(creation)){fail("final_process_or_exe_changed");goto done;}code=0;
 done:
    if(code)SecureZeroMemory(&result,sizeof(result));
    printf("{\"kind\":\"EU5DB67EventPreflightMetadataProbe\",\"schema\":1,\"status\":\"%s\",\"reason\":\"%s\",\"native_metadata_reason\":%u,\"profile\":\"%s\",\"pid\":%llu,\"creation\":%llu,\"requested_phase\":\"%s\",\"reads\":%llu,\"bytes\":%llu,\"elapsed_ms\":%lu,\"game_calls\":0,\"memory_scan\":false,\"private_payload_reads\":0,\"text_payload_dereferences\":0,\"mode_evaluated\":false,\"action_ready\":false,\"phase_state_proven\":false",
        code?"refused":"metadata_observed",refusal?refusal:"none",ep_native_reason,DB67_PROFILE_ID,pid64,creation,argv[3],(unsigned long long)reads,(unsigned long long)bytes,(unsigned long)(GetTickCount()-started));
    if(!code){printf(",\"stable\":true,\"module_base\":\"%llx\",\"targets\":[",(unsigned long long)module_base);ep_target(&result.binding[0],&result.target[0]);printf(",");ep_target(&result.binding[1],&result.target[1]);printf("]");}
    printf("}\n");SecureZeroMemory(&result,sizeof(result));if(process_handle)CloseHandle(process_handle);return code;
}
#else
/* Reuse the existing module's synthetic cells; do not run its broad matrix. */
static int ep_fixture_read(void *opaque,uintptr_t at,void *out,size_t size){return read_cell(opaque,at,out,size);}
static void ep_fixture_init(Fixture *f,EpLedger *l){init(f);memset(l,0,sizeof(*l));l->source=(Db67NativeReadOps){f,ep_fixture_read};}
int main(void) {
    static Fixture f;static EpLedger ledger;EpSnapshot out;Db67NativePreflightMetadata back;
    EpBinding binding[2]={{8,1,BUTTON,CONTEXT,0},{16,0,0,0,0}};
    ep_fixture_init(&f,&ledger);CHECK(ep_capture(&ledger,BASE,binding,&out)==0);CHECK(ep_finish(&ledger,&out,0)==0);
    CHECK(out.target[0].events.cache_route==DB67_EVENT_CACHE_INDICES && out.target[0].events.animation_index[4]==-1);
    CHECK(!out.binding[1].present && !f.unexpected && !f.forbidden_reads);
    ep_fixture_init(&f,&ledger);scalar(&f,MATERIAL,BASE+DB67_NATIVE_FRAMED_MATERIAL_RVA,8);
    scalar(&f,BASE+DB67_NATIVE_FRAMED_MATERIAL_RVA+0x30,BASE+DB67_NATIVE_MATERIAL_CONTAINS_RVA,8);scalar(&f,MATERIAL+0x238,0xDEADBEEF,8);f.forbidden_at=0xDEADBEEF;
    CHECK(ep_capture(&ledger,BASE,binding,&out)==0 && ep_finish(&ledger,&out,0)==0);
    CHECK(out.target[0].widget.material_mask_observed && out.target[0].widget.material_mask238==0xDEADBEEF && !f.forbidden_reads);
    ep_fixture_init(&f,&ledger);scalar(&f,BUTTON+0x8D0,0xDEADBEEF,8);scalar(&f,BUTTON+0x8F8,2,1);f.forbidden_at=0xDEADBEEF;
    CHECK(ep_capture(&ledger,BASE,binding,&out)==0 && ep_finish(&ledger,&out,0)==0);CHECK(out.target[0].events.click_observer8d0==0xDEADBEEF && out.target[0].events.propagate8f8==2 && !f.forbidden_reads);
    ep_fixture_init(&f,&ledger);scalar(&f,BUTTON+0x244,UINT32_MAX,4);f.forbidden_at=SLOTS+0x30;
    CHECK(ep_capture(&ledger,BASE,binding,&out)==0 && ep_finish(&ledger,&out,0)==0);CHECK(out.target[0].events.cache_route==DB67_EVENT_CACHE_NO_WIDGET_INDEX && !f.forbidden_reads);
    ep_fixture_init(&f,&ledger);scalar(&f,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA+0x50,BASE+0x100u,8);
    CHECK(ep_capture(&ledger,BASE,binding,&out)==DB67_NATIVE_IDENTITY && zero(&out,sizeof(out)));
    ep_fixture_init(&f,&ledger);CHECK(ep_capture(&ledger,BASE,binding,&out)==0);scalar(&f,BUTTON+0x8F8,1,1);
    CHECK(ep_finish(&ledger,&out,0)==DB67_NATIVE_CHANGED && zero(&out,sizeof(out)));
    ep_fixture_init(&f,&ledger);widget(&f,INNER,1,BASE+DB67_NATIVE_BUTTON_VTABLE_RVA);scalar(&f,INNER+0xF0,BUTTON,8);
    EpBinding inner={16,1,BUTTON,CONTEXT,INNER};CHECK(ep_one(&ledger,BASE,&inner,&back)==0 && ep_final(&ledger)==0);CHECK(back.binding.action.entry_id==16 && back.inner.binding.widget==INNER);
    ep_fixture_init(&f,&ledger);binding[1]=(EpBinding){16,1,BUTTON,CONTEXT,0};CHECK(ep_capture(&ledger,BASE,binding,&out)==DB67_NATIVE_ARGUMENT && !ledger.count && zero(&out,sizeof(out)));
    CHECK(!f.unexpected && !f.forbidden_reads);printf("PASS compat_db67_event_preflight_probe checks=%u private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0\n",checks);return 0;
}
#endif
