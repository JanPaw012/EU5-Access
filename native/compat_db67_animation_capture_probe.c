/* Exact engine callback: two typed capture pointers only, no pointee reads/calls. */
#ifdef EU5_ANIMATION_CAPTURE_SELFTEST
#define main event_existing_module_fixture_unused_main
#include "db67_native_preflight_selftest.c"
#undef main
#else
#define main event_structural_probe_unused_main
#include "compat_db67_probe.c"
#undef main
#include "db67_native_preflight.inc"
#endif
#include "db67_propagation_metadata.inc"
#define EP_MAX_RANGES 8192u
#define EP_PID 47740u
#define EP_CREATION UINT64_C(134388383042308989)
typedef struct EpRange {uintptr_t at;size_t size;unsigned char bytes[16];} EpRange;
typedef struct EpLedger {Db67NativeReadOps source;EpRange ranges[EP_MAX_RANGES];unsigned count,reason;} EpLedger;
typedef struct EpBinding {unsigned id,present;uintptr_t button,context,inner,parent,textbox,root;} EpBinding;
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
/* Indices are derived only from the two role bindings and slot40/44. */
#define AP_LIST_LIMIT 256u
#define AP_CAP_LIMIT 1048576u
static const unsigned ap_offsets[6]={0xE0,0xF8,0x110,0x128,0x140,0x158};
static const unsigned ap_strides[6]={0x218,16,0x2A8,8,8,0x30};
typedef struct ApList {Db67NativeVector vector;int32_t index[AP_LIST_LIMIT];} ApList;
typedef struct ApOwner {uintptr_t pointer,vtable,context,parent;unsigned role;uint32_t flags,parent_flags;} ApOwner;
typedef struct AcMetadata {
    uintptr_t entry,callable,vtable,method[5],col;
    unsigned present,inline_storage,col_header_consistent;uint32_t col_offset,type_rva,hierarchy_rva;
    uintptr_t capture_owner,statement,entry_owner;unsigned capture_owner_checked,owner_matches_record,owner_matches_public,statement_pointer_valid,entry_owner_matches_record;
} AcMetadata;
typedef struct ApRecord {
    uintptr_t address;int32_t index,id,resolved;unsigned present,name_observed;
    ApOwner owner;Db67NativeVector start_callbacks,stop_callbacks;int32_t iterator,end,start_iterator,start_end;uintptr_t start_allocator;
    uint32_t name_length,policy280,delay_bits;unsigned char name_tag,flags290,active,queued;AcMetadata callback;
} ApRecord;
typedef struct ApTarget {EpBinding binding;uintptr_t cache,callback_queue_allocator;Db67NativeVector records;uint32_t guard6c,lock_word;ApList lists[6];ApRecord record[2];Db67PropagationMetadata propagation;} ApTarget;
typedef struct ApSnapshot {ApTarget target[2];} ApSnapshot;
static unsigned ap_vector(EpLedger *l,uintptr_t at,unsigned stride,unsigned sample_limit,Db67NativeVector *out) {
    unsigned char bytes[16];if(!ep_read(l,at,bytes,16))return l->reason;
    memcpy(&out->array,bytes,8);memcpy(&out->capacity,bytes+8,4);memcpy(&out->count,bytes+12,4);
    if(out->count<0 || out->capacity<out->count || (unsigned)out->capacity>AP_CAP_LIMIT ||
       (unsigned)out->count>sample_limit || (out->count && (!dnp_pointer(out->array) ||
       (uint64_t)(unsigned)out->count*stride-1u>UINT64_C(0x00007fffffffffff)-out->array)))return DB67_NATIVE_VECTOR_BOUNDS;
    return 0;
}
static unsigned ap_owner(EpLedger *l,uintptr_t base,const EpBinding *b,ApOwner *o) {
    if(o->pointer==b->button)o->role=1;
    else if(b->inner && o->pointer==b->inner)o->role=2;
    else return 0; /* Unknown owner is reported only, never followed. */
    if(!ep_read(l,o->pointer,&o->vtable,8) || !ep_read(l,o->pointer+0xE0,&o->context,8) ||
       !ep_read(l,o->pointer+0xF0,&o->parent,8) || !ep_read(l,o->pointer+0xD8,&o->flags,4))return l->reason;
    uintptr_t parent=o->role==1?b->parent:b->button;
    if(o->vtable!=base+DB67_NATIVE_BUTTON_VTABLE_RVA || o->context!=b->context || o->parent!=parent)return DB67_NATIVE_IDENTITY;
    if(parent && !ep_read(l,parent+0xD8,&o->parent_flags,4))return l->reason;
    return 0;
}
static unsigned ac_capture(EpLedger *l,uintptr_t base,ApRecord *record) {
    AcMetadata *out=&record->callback;
    if(record->start_callbacks.count!=1)return DB67_NATIVE_LIST_BOUNDS;
    out->entry=record->start_callbacks.array;
    if(!ep_read(l,out->entry+0x40,&out->callable,8))return l->reason;
    if(!out->callable)return DB67_NATIVE_CALLBACK_METADATA;
    if(!dnp_pointer(out->callable))return DB67_NATIVE_CALLBACK_METADATA;
    out->present=1;out->inline_storage=out->callable==out->entry+8u;
    if(!ep_read(l,out->callable,&out->vtable,8))return l->reason;
    if(!dnp_image(base,out->vtable,0x28) || !dnp_image(base,out->vtable-8u,8))return DB67_NATIVE_CALLBACK_METADATA;
    for(unsigned i=0;i<5;++i) {
        if(!ep_read(l,out->vtable+i*8u,&out->method[i],8))return l->reason;
        if(!dnp_image(base,out->method[i],1))return DB67_NATIVE_CALLBACK_METADATA;
    }
    if(!ep_read(l,out->vtable-8u,&out->col,8))return l->reason;
    /* A missing/out-of-image COL is observable, not permission to follow it. */
    if(dnp_image(base,out->col,24)) {
        uint32_t values[6];
        if(!ep_read(l,out->col,values,16) || !ep_read(l,out->col+16,values+4,8))return l->reason;
        if(values[0]==1u && values[5]==out->col-base && dnp_image(base,base+values[3],16) && dnp_image(base,base+values[4],16)) {
            out->col_header_consistent=1;out->col_offset=values[1];out->type_rva=values[3];out->hierarchy_rva=values[4];
        }
    }
    static const uintptr_t methods[5]={0x5B769B0u,0x5B769D0u,0x5B769F0u,0x5B76A00u,0x5B76A10u};
    if(!out->inline_storage || out->vtable!=base+0xCB665F8u || out->col!=base+0xCB66630u ||
       !out->col_header_consistent || out->col_offset || out->type_rva!=0xF25B000u || out->hierarchy_rva!=0xCB66648u)
        return DB67_NATIVE_CALLBACK_METADATA;
    for(unsigned i=0;i<5;++i)if(out->method[i]!=base+methods[i])return DB67_NATIVE_CALLBACK_METADATA;
    /* InstallAnimationCallback property4BC proves these two pointer fields.
     * Observe only; do not follow either capture or evaluate the statement. */
    if(!ep_read(l,out->entry,&out->entry_owner,8) || !ep_read(l,out->callable+8,&out->capture_owner,8) || !ep_read(l,out->callable+0x10,&out->statement,8))return l->reason;
    out->entry_owner_matches_record=out->entry_owner==record->owner.pointer;
    out->capture_owner_checked=1;out->owner_matches_record=out->capture_owner==record->owner.pointer;
    out->owner_matches_public=out->owner_matches_record && record->owner.role!=0;
    out->statement_pointer_valid=dnp_pointer(out->statement);
    return 0;
}
static unsigned ap_record(EpLedger *l,uintptr_t base,const ApTarget *target,int32_t index,ApRecord *r) {
    unsigned reason;memset(r,0,sizeof(*r));r->index=index;
    if(index==-1)return 0;
    if(index<0 || index>=target->records.count || !dnp_pointer(target->records.array))return DB67_NATIVE_CACHE_ANIMATION_INDEX;
    r->address=target->records.array+(uintptr_t)index*0x2A8u;r->present=1;
    if(!ep_read(l,r->address,&r->id,4) || !ep_read(l,r->address+4,&r->resolved,4) ||
       !ep_read(l,r->address+0x20,&r->owner.pointer,8))return l->reason;
    reason=ap_owner(l,base,&target->binding,&r->owner);if(reason)return reason;
    reason=ap_vector(l,r->address+0x28,72,AP_CAP_LIMIT,&r->start_callbacks);if(reason)return reason;
    reason=ap_vector(l,r->address+0x48,72,AP_CAP_LIMIT,&r->stop_callbacks);if(reason)return reason;
    if(!ep_read(l,r->address+0x38,&r->start_allocator,8) || !ep_read(l,r->address+0x40,&r->start_iterator,4) ||
       !ep_read(l,r->address+0x44,&r->start_end,4) || !ep_read(l,r->address+0x60,&r->iterator,4) || !ep_read(l,r->address+0x64,&r->end,4) ||
       !ep_read(l,r->address+0x280,&r->policy280,4) || !ep_read(l,r->address+0x28C,&r->delay_bits,4) ||
       !ep_read(l,r->address+0x290,&r->flags290,1) || !ep_read(l,r->address+0x2A0,&r->active,1) ||
       !ep_read(l,r->address+0x2A1,&r->queued,1))return l->reason;
    if(r->resolved==-1) {
        r->name_observed=1;if(!ep_read(l,r->address+0x26F,&r->name_tag,1))return l->reason;
        if(r->name_tag&0x80u){if(!ep_read(l,r->address+0x268,&r->name_length,4))return l->reason;}
        else r->name_length=r->name_tag&15u;
    }
    return ac_capture(l,base,r);
}
static unsigned ap_propagation(EpLedger *l,uintptr_t base,const EpBinding *b,Db67PropagationMetadata *out) {
    Db67PropagationTarget target={.image_base=base,.button=b->button,.textbox=b->textbox,.inner=b->inner,.context=b->context,.entry_id=b->id};
    uintptr_t current=b->parent;
    for(unsigned i=0;i<DB67_PROPAGATION_ANCESTORS;++i) {
        if(!dnp_pointer(current))return 100u+DB67_PROPAGATION_ARGUMENT;
        for(unsigned j=0;j<i;++j)if(target.ancestors[j]==current)return 100u+DB67_PROPAGATION_ARGUMENT;
        target.ancestors[i]=current;
        if(!ep_read(l,current+0xF0,&current,8))return l->reason;
    }
    if(current || target.ancestors[6]!=b->root)return 100u+DB67_PROPAGATION_IDENTITY;
    Db67NativeReadOps ops={l,ep_read};unsigned reason=db67_propagation_check(&ops,&target,out);
    return reason?100u+reason:0;
}
static unsigned ap_capture(EpLedger *l,uintptr_t base,const EpBinding bindings[2],ApSnapshot *out) {
    static EpSnapshot preflight;unsigned reason=ep_capture(l,base,bindings,&preflight);memset(out,0,sizeof(*out));
    if(reason)return reason;
    for(unsigned i=0;i<2;++i) {
        ApTarget *t=&out->target[i];const Db67NativePreflightMetadata *m=&preflight.target[i];t->binding=bindings[i];
        if(!bindings[i].present)continue;
        reason=ap_propagation(l,base,&bindings[i],&t->propagation);if(reason)goto done;
        t->cache=m->widget.cache.pointer;t->records=m->widget.cache.animations;t->lock_word=m->widget.cache.lock_word;
        for(unsigned j=0;j<2;++j)t->record[j].index=m->events.animation_index[2+j];
        if(!t->cache)continue;
        if(!ep_read(l,t->cache+0x6C,&t->guard6c,4) || !ep_read(l,t->cache+0x168,&t->callback_queue_allocator,8)){reason=l->reason;goto done;}
        for(unsigned j=0;j<6;++j) {
            reason=ap_vector(l,t->cache+ap_offsets[j],ap_strides[j],AP_LIST_LIMIT,&t->lists[j].vector);if(reason)goto done;
            for(int32_t k=0;k<t->lists[j].vector.count;++k) {
                if(!ep_read(l,t->lists[j].vector.array+(uintptr_t)k*ap_strides[j],&t->lists[j].index[k],4)){reason=l->reason;goto done;}
            }
        }
        for(unsigned j=0;j<2;++j) {
            reason=ap_record(l,base,t,m->events.animation_index[2+j],&t->record[j]);if(reason)goto done;
        }
    }
 done:memset(&preflight,0,sizeof(preflight));if(reason)memset(out,0,sizeof(*out));return reason;
}
static unsigned ap_finish(EpLedger *l,ApSnapshot *out,unsigned reason) {
    if(!reason)reason=ep_final(l);if(reason)memset(out,0,sizeof(*out));return reason;
}
#ifndef EU5_ANIMATION_CAPTURE_SELFTEST
static unsigned ap_native_reason;
static int ap_process_read(void *opaque,uintptr_t at,void *out,size_t size){(void)opaque;return read_bytes(at,out,size);}
static BOOL ap_collect(ApSnapshot *out) {
    static Snapshot first,last;static EpLedger ledger;EpBinding binding[2]={{.id=8},{.id=16}};BOOL okay=FALSE;
    ZeroMemory(out,sizeof(*out));ZeroMemory(&ledger,sizeof(ledger));ledger.source=(Db67NativeReadOps){NULL,ap_process_read};ap_native_reason=0;
    if(!collect(&first) || !first.menu[8].present)goto done;
    const Role *roles[2]={&first.menu[8],&first.back};
    for(unsigned i=0;i<2;++i){const Role *r=roles[i];binding[i].present=r->present;
        if(r->present){binding[i].button=r->button.address;binding[i].context=r->button.context;binding[i].inner=r->has_inner?r->inner.address:0;binding[i].parent=r->button.parent;binding[i].textbox=r->text.address;
            unsigned matches=0;
            for(unsigned j=0;j<first.root_count;++j)if(first.contexts[j]==binding[i].context){binding[i].root=first.roots[j];++matches;}
            if(matches!=1)goto done;}}
    ap_native_reason=ap_capture(&ledger,module_base,binding,out);if(ap_native_reason)goto done;
    if(!collect(&last) || !same_snapshot(&first,&last))goto done;
    ap_native_reason=ap_finish(&ledger,out,0);okay=ap_native_reason==0;
 done:
    if(!okay){ZeroMemory(out,sizeof(*out));fail("animation_metadata_not_stable");}
    SecureZeroMemory(&ledger,sizeof(ledger));SecureZeroMemory(&first,sizeof(first));SecureZeroMemory(&last,sizeof(last));return okay;
}
static void ap_print_vector(const Db67NativeVector *v){printf("{\"array\":\"%llx\",\"capacity\":%d,\"count\":%d}",(unsigned long long)v->array,v->capacity,v->count);}
static void ap_print_propagation(const Db67PropagationMetadata *m) {
    printf("{\"direct_child_count\":%u,\"outer_state8f0\":%u,\"outer_propagate8f8\":%u,\"outer_receive8f9\":%u,\"inner_present\":%s,\"inner_state8f0\":%u,\"inner_propagate8f8\":%u,\"inner_receive8f9\":%u,\"ancestors\":[",
        m->direct_child_count,m->outer_state.state8f0,m->outer_state.propagate8f8,m->outer_state.receive8f9,m->binding.inner?"true":"false",m->inner_state.state8f0,m->inner_state.propagate8f8,m->inner_state.receive8f9);
    for(unsigned i=0;i<7;++i){if(i)printf(",");printf("{\"address\":\"%llx\",\"vtable_rva\":\"%llx\",\"parent\":\"%llx\",\"context\":\"%llx\"}",(unsigned long long)m->ancestors[i].address,(unsigned long long)(m->ancestors[i].vtable-module_base),(unsigned long long)m->ancestors[i].parent,(unsigned long long)m->ancestors[i].context);}
    printf("]}");
}
static void ac_print(const AcMetadata *c) {
    printf("{\"entry\":\"%llx\",\"callable\":\"%llx\",\"present\":%u,\"inline_storage\":%u,\"vtable_rva\":\"%llx\",\"method_rvas_0_8_10_18_20\":[",(unsigned long long)c->entry,(unsigned long long)c->callable,c->present,c->inline_storage,(unsigned long long)(c->vtable?c->vtable-module_base:0));
    for(unsigned i=0;i<5;++i){if(i)printf(",");printf("\"%llx\"",(unsigned long long)(c->method[i]?c->method[i]-module_base:0));}
    printf("],\"col\":\"%llx\",\"col_header_consistent\":%u,\"col_object_offset\":%u,\"type_descriptor_rva\":\"%x\",\"hierarchy_rva\":\"%x\",\"capture_owner_checked\":true,\"capture_owner\":\"%llx\",\"owner_matches_record\":%u,\"owner_matches_public\":%u,\"statement\":\"%llx\",\"statement_pointer_valid\":%u,\"statement_dereferenced\":false,\"entry_owner\":\"%llx\",\"entry_owner_matches_record\":%u}",(unsigned long long)c->col,c->col_header_consistent,c->col_offset,c->type_rva,c->hierarchy_rva,(unsigned long long)c->capture_owner,c->owner_matches_record,c->owner_matches_public,(unsigned long long)c->statement,c->statement_pointer_valid,(unsigned long long)c->entry_owner,c->entry_owner_matches_record);
}
static void ap_print_target(const ApTarget *t) {
    printf("{\"id\":%u,\"present\":%s",t->binding.id,t->binding.present?"true":"false");if(!t->binding.present){printf("}");return;}
    printf(",\"propagation\":");ap_print_propagation(&t->propagation);
    printf(",\"callback_queue_allocator168\":\"%llx\"",(unsigned long long)t->callback_queue_allocator);
    printf(",\"button\":\"%llx\",\"cache\":\"%llx\",\"guard6c\":%u,\"reader_lock\":%u,\"records\":",(unsigned long long)t->binding.button,(unsigned long long)t->cache,t->guard6c,t->lock_word);ap_print_vector(&t->records);
    printf(",\"lists\":[");for(unsigned i=0;i<6;++i){if(i)printf(",");printf("{\"offset\":\"%x\",\"stride\":%u,\"vector\":",ap_offsets[i],ap_strides[i]);ap_print_vector(&t->lists[i].vector);
        printf(",\"indices\":[");for(int32_t j=0;j<t->lists[i].vector.count;++j){if(j)printf(",");printf("%d",t->lists[i].index[j]);}printf("]}");}printf("],\"animations\":[");
    for(unsigned i=0;i<2;++i){const ApRecord *r=&t->record[i];if(i)printf(",");printf("{\"slot_offset\":\"%x\",\"index\":%d,\"present\":%s",0x40u+4u*i,r->index,r->present?"true":"false");
        if(!r->present){printf("}");continue;}
        printf(",\"address\":\"%llx\",\"record_id\":%d,\"resolved_index\":%d,\"owner\":{\"pointer\":\"%llx\",\"role_match\":%u,\"vtable_rva\":\"%llx\",\"context\":\"%llx\",\"parent\":\"%llx\",\"flags\":%u,\"parent_flags\":%u},\"start_callbacks\":",
            (unsigned long long)r->address,r->id,r->resolved,(unsigned long long)r->owner.pointer,r->owner.role,(unsigned long long)(r->owner.vtable?r->owner.vtable-module_base:0),(unsigned long long)r->owner.context,(unsigned long long)r->owner.parent,r->owner.flags,r->owner.parent_flags);
        ap_print_vector(&r->start_callbacks);printf(",\"callback\":");ac_print(&r->callback);printf(",\"stop_callbacks\":");ap_print_vector(&r->stop_callbacks);
        printf(",\"start_allocator38\":\"%llx\",\"start_iterator40\":%d,\"start_end44\":%d",(unsigned long long)r->start_allocator,r->start_iterator,r->start_end);
        printf(",\"iterator60\":%d,\"end64\":%d,\"name_length_observed\":%u,\"name_tag\":%u,\"name_length\":%u,\"policy280\":%u,\"field28c_bits\":\"%08x\",\"flags290\":%u,\"active2a0\":%u,\"queued2a1\":%u}",r->iterator,r->end,r->name_observed,r->name_tag,r->name_length,r->policy280,r->delay_bits,r->flags290,r->active,r->queued);
    }printf("]}");
}
int main(int argc,char **argv) {
    ULONGLONG pid64=0,creation=0;int code=2;WCHAR path[32768];DWORD path_size=32768;static ApSnapshot result;reset_budget();
    (void)ep_finish;(void)db67_native_widget_check;(void)db67_native_widget_cache_check;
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
    if(!ap_collect(&result))goto done;
    if(!identity_current(creation) || !exact_file(path) || !identity_current(creation)){fail("final_process_or_exe_changed");goto done;}code=0;
 done:
    if(code)SecureZeroMemory(&result,sizeof(result));
    printf("{\"kind\":\"EU5DB67AnimationCaptureMetadataProbe\",\"schema\":1,\"status\":\"%s\",\"reason\":\"%s\",\"native_metadata_reason\":%u,\"profile\":\"%s\",\"pid\":%llu,\"creation\":%llu,\"requested_phase\":\"%s\",\"reads\":%llu,\"bytes\":%llu,\"elapsed_ms\":%lu,\"game_calls\":0,\"memory_scan\":false,\"private_payload_reads\":0,\"text_payload_dereferences\":0,\"mode_evaluated\":false,\"action_ready\":false,\"phase_state_proven\":false",
        code?"refused":"metadata_observed",refusal?refusal:"none",ap_native_reason,DB67_PROFILE_ID,pid64,creation,argv[3],(unsigned long long)reads,(unsigned long long)bytes,(unsigned long)(GetTickCount()-started));
    if(!code){printf(",\"stable\":true,\"module_base\":\"%llx\",\"targets\":[",(unsigned long long)module_base);ap_print_target(&result.target[0]);printf(",");ap_print_target(&result.target[1]);printf("]");}
    printf("}\n");SecureZeroMemory(&result,sizeof(result));if(process_handle)CloseHandle(process_handle);return code;
}
#else
#define AC_ENTRY(i) (UINT64_C(0x200050000)+(uintptr_t)(i)*0x100u)
#define AC_VT (BASE+0xCB665F8u)
#define AC_COL (BASE+0xCB66630u)
#define AC_STATEMENT UINT64_C(0x200060000)
#define AP_TEXT UINT64_C(0x200030000)
#define AP_CHILDREN UINT64_C(0x200031000)
#define AP_PARENT(i) (UINT64_C(0x200040000)+(uintptr_t)(i)*0x1000u)
static void ap_fixture_init(Fixture *f,EpLedger *ledger) {
    init(f);memset(ledger,0,sizeof(*ledger));ledger->source=(Db67NativeReadOps){f,read_cell};
        scalar(f,BUTTON+0xF0,AP_PARENT(0),8);scalar(f,BUTTON+0xD8,0,4);scalar(f,BUTTON+0x8F9,0,1);
    scalar(f,CONTEXT+0xD8,AP_PARENT(6),8);vector(f,BUTTON+0xF8,AP_CHILDREN,1,1);scalar(f,AP_CHILDREN,AP_TEXT,8);
    scalar(f,AP_TEXT,BASE+0xCCF8A08u,8);scalar(f,AP_TEXT+0xE0,CONTEXT,8);scalar(f,AP_TEXT+0xF0,BUTTON,8);vector(f,AP_TEXT+0xF8,0,0,0);
    static const uintptr_t types[7]={0xCCF6618u,0xCCF6618u,0xCCF6618u,0xCCF4A68u,0xCCF4A68u,0xCECD488u,0xCECD488u};
    for(unsigned i=0;i<7;++i){scalar(f,AP_PARENT(i),BASE+types[i],8);scalar(f,AP_PARENT(i)+0xE0,CONTEXT,8);
        scalar(f,AP_PARENT(i)+0xF0,i==6?0:AP_PARENT(i+1),8);}
    scalar(f,AP_PARENT(0)+0xD8,0,4);
    scalar(f,SLOTS+0x40,0,4);scalar(f,SLOTS+0x44,1,4);scalar(f,CACHE+0x6C,0,4);scalar(f,CACHE+0x168,BASE+0xEC427A8u,8);
    for(unsigned i=0;i<6;++i)vector(f,CACHE+ap_offsets[i],0,0,0);
    vector(f,CACHE+0x128,RECORDS,4,1);scalar(f,RECORDS,999,4);
    for(unsigned i=0;i<2;++i){uintptr_t at=ANIM+(uintptr_t)i*0x2A8u;
        scalar(f,at,i,4);scalar(f,at+4,UINT32_MAX,4);scalar(f,at+0x20,BUTTON,8);
                scalar(f,at+0x38,BASE+0xEC427A8u,8);scalar(f,at+0x40,0,4);scalar(f,at+0x44,0,4);
        scalar(f,AC_ENTRY(i),BUTTON,8);vector(f,at+0x28,AC_ENTRY(i),1,1);scalar(f,AC_ENTRY(i)+0x40,AC_ENTRY(i)+8,8);scalar(f,AC_ENTRY(i)+8,AC_VT,8);
                static const uintptr_t method[5]={0x5B769B0u,0x5B769D0u,0x5B769F0u,0x5B76A00u,0x5B76A10u};
        for(unsigned j=0;j<5;++j)scalar(f,AC_VT+j*8u,BASE+method[j],8);
        scalar(f,AC_ENTRY(i)+16,BUTTON,8);scalar(f,AC_ENTRY(i)+24,AC_STATEMENT,8);
        scalar(f,AC_VT-8,AC_COL,8);
        uint32_t rtti[6]={1,0,0,0xF25B000u,0xCB66648u,0xCB66630u};cell(f,AC_COL,rtti,16);cell(f,AC_COL+16,rtti+4,8);
        vector(f,at+0x48,0,0,0);scalar(f,at+0x60,0,4);scalar(f,at+0x64,0,4);
        scalar(f,at+0x26F,0,1);scalar(f,at+0x280,0,4);scalar(f,at+0x28C,0,4);
        scalar(f,at+0x290,0,1);scalar(f,at+0x2A0,0,1);scalar(f,at+0x2A1,0,1);
    }
}
static unsigned ap_fixture_run(EpLedger *ledger,const EpBinding binding[2],ApSnapshot *out) {
    unsigned reason=ap_capture(ledger,BASE,binding,out);return ap_finish(ledger,out,reason);
}
int main(void) {
    static Fixture f;static EpLedger ledger;static ApSnapshot out;
    EpBinding binding[2]={{.id=8,.present=1,.button=BUTTON,.context=CONTEXT,.parent=AP_PARENT(0),.textbox=AP_TEXT,.root=AP_PARENT(6)},{.id=16}};
    (void)ep_finish;
    ap_fixture_init(&f,&ledger);CHECK(ap_fixture_run(&ledger,binding,&out)==0);
    CHECK(out.target[0].record[0].index==0 && out.target[0].record[1].index==1);
    CHECK(out.target[0].record[0].owner.role==1 && out.target[0].record[0].name_observed && !out.target[0].record[0].name_length);
    CHECK(out.target[0].lists[3].index[0]==999 && out.target[0].lists[3].vector.capacity==4);
    CHECK(!f.unexpected && !f.forbidden_reads);unsigned capture_reads=ledger.count;
    ap_fixture_init(&f,&ledger);scalar(&f,ANIM+0x20,0xDEADBEEF,8);f.forbidden_at=0xDEADBEEF;
    CHECK(ap_fixture_run(&ledger,binding,&out)==0 && out.target[0].record[0].owner.role==0 && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);scalar(&f,ANIM+0x26F,0x80,1);scalar(&f,ANIM+0x268,1000,4);f.forbidden_at=ANIM+0x260;
    CHECK(ap_fixture_run(&ledger,binding,&out)==0 && out.target[0].record[0].name_length==1000 && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);scalar(&f,ANIM+4,17,4);f.forbidden_at=ANIM+0x26F;
    CHECK(ap_fixture_run(&ledger,binding,&out)==0 && !out.target[0].record[0].name_observed && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);vector(&f,ANIM+0x28,0xDEADBEEF,2,2);f.forbidden_at=0xDEADBEEF;
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_LIST_BOUNDS && zero(&out,sizeof(out)) && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);scalar(&f,SLOTS+0x40,3,4);
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_CACHE_ANIMATION_INDEX && zero(&out,sizeof(out)));
    ap_fixture_init(&f,&ledger);scalar(&f,SLOTS+0x40,UINT32_MAX-1u,4);
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_CACHE_ANIMATION_INDEX && zero(&out,sizeof(out)));
    ap_fixture_init(&f,&ledger);vector(&f,CACHE+0x128,RECORDS,2,3);
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_VECTOR_BOUNDS && zero(&out,sizeof(out)));
    ap_fixture_init(&f,&ledger);vector(&f,CACHE+0x128,RECORDS,257,257);
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_VECTOR_BOUNDS && zero(&out,sizeof(out)));
    ap_fixture_init(&f,&ledger);vector(&f,CACHE+0x128,UINT64_C(0x00007ffffffffffe),2,2);
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_VECTOR_BOUNDS && zero(&out,sizeof(out)));
    ap_fixture_init(&f,&ledger);CHECK(ap_capture(&ledger,BASE,binding,&out)==0);scalar(&f,ANIM+0x2A1,1,1);
    CHECK(ap_finish(&ledger,&out,0)==DB67_NATIVE_CHANGED && zero(&out,sizeof(out)));
    ap_fixture_init(&f,&ledger);CHECK(ap_capture(&ledger,BASE,binding,&out)==0);scalar(&f,RECORDS,1000,4);
    CHECK(ap_finish(&ledger,&out,0)==DB67_NATIVE_CHANGED && zero(&out,sizeof(out)));
    ap_fixture_init(&f,&ledger);scalar(&f,CONTEXT+0xC8,0,8);
    CHECK(ap_fixture_run(&ledger,binding,&out)==0 && !out.target[0].cache && out.target[0].record[0].index==-1);
    ap_fixture_init(&f,&ledger);binding[1]=(EpBinding){.id=16,.present=1,.button=BUTTON,.context=CONTEXT};
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_ARGUMENT && zero(&out,sizeof(out)));binding[1]=(EpBinding){.id=16};
    ap_fixture_init(&f,&ledger);ledger.count=EP_MAX_RANGES;
    CHECK(ap_fixture_run(&ledger,binding,&out)!=0 && zero(&out,sizeof(out)));
        ap_fixture_init(&f,&ledger);scalar(&f,AP_PARENT(6)+0xF0,AP_PARENT(0),8);
    CHECK(ap_fixture_run(&ledger,binding,&out)==100u+DB67_PROPAGATION_IDENTITY && zero(&out,sizeof(out)));
    ap_fixture_init(&f,&ledger);scalar(&f,BUTTON+0x8F9,1,1);
    CHECK(ap_fixture_run(&ledger,binding,&out)==0 && out.target[0].propagation.outer_state.receive8f9==1);
    ap_fixture_init(&f,&ledger);CHECK(ap_capture(&ledger,BASE,binding,&out)==0);scalar(&f,BUTTON+0x8F9,1,1);
    CHECK(ap_finish(&ledger,&out,0)==DB67_NATIVE_CHANGED && zero(&out,sizeof(out)));
        ap_fixture_init(&f,&ledger);f.forbidden_at=AC_STATEMENT;
    CHECK(ap_fixture_run(&ledger,binding,&out)==0 && out.target[0].record[0].callback.col_header_consistent && out.target[0].record[0].callback.inline_storage && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);scalar(&f,AC_ENTRY(0)+0x40,0,8);
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_CALLBACK_METADATA && zero(&out,sizeof(out)));
    ap_fixture_init(&f,&ledger);scalar(&f,AC_VT-8,0xDEADBEEF,8);f.forbidden_at=0xDEADBEEF;
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_CALLBACK_METADATA && zero(&out,sizeof(out)) && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);scalar(&f,AC_ENTRY(0)+8,0xDEADBEEF,8);f.forbidden_at=0xDEADBEEF;
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_CALLBACK_METADATA && zero(&out,sizeof(out)) && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);scalar(&f,AC_VT+0x10,0xDEADBEEF,8);f.forbidden_at=0xDEADBEEF;
    CHECK(ap_fixture_run(&ledger,binding,&out)==DB67_NATIVE_CALLBACK_METADATA && zero(&out,sizeof(out)) && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);CHECK(ap_capture(&ledger,BASE,binding,&out)==0);scalar(&f,AC_VT+0x10,BASE+0x101100u,8);
    CHECK(ap_finish(&ledger,&out,0)==DB67_NATIVE_CHANGED && zero(&out,sizeof(out)));
        ap_fixture_init(&f,&ledger);scalar(&f,AC_ENTRY(0)+16,INNER,8);f.forbidden_at=INNER;
    CHECK(ap_fixture_run(&ledger,binding,&out)==0 && !out.target[0].record[0].callback.owner_matches_record && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);scalar(&f,AC_ENTRY(0)+24,0,8);
    CHECK(ap_fixture_run(&ledger,binding,&out)==0 && !out.target[0].record[0].callback.statement_pointer_valid);
    ap_fixture_init(&f,&ledger);CHECK(ap_capture(&ledger,BASE,binding,&out)==0);scalar(&f,AC_ENTRY(0)+24,AC_STATEMENT+8,8);
    CHECK(ap_finish(&ledger,&out,0)==DB67_NATIVE_CHANGED && zero(&out,sizeof(out)));
        ap_fixture_init(&f,&ledger);f.forbidden_at=BASE+0xEC427A8u;
    CHECK(ap_fixture_run(&ledger,binding,&out)==0 && out.target[0].record[0].callback.entry_owner_matches_record && !f.forbidden_reads);
    ap_fixture_init(&f,&ledger);CHECK(ap_capture(&ledger,BASE,binding,&out)==0);scalar(&f,ANIM+0x40,1,4);
    CHECK(ap_finish(&ledger,&out,0)==DB67_NATIVE_CHANGED && zero(&out,sizeof(out)));
    for(unsigned i=1;i<=capture_reads;++i){ap_fixture_init(&f,&ledger);f.fail_at=i;
        CHECK(ap_fixture_run(&ledger,binding,&out)!=0 && zero(&out,sizeof(out)));CHECK(!f.unexpected);}
    printf("PASS compat_db67_animation_capture_probe checks=%u private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0\n",checks);return 0;
}
#endif
