/* Isolated metadata-only SDL readiness. No game or OS calls. */
#include "db67_input_readiness.h"
#include <string.h>
_Static_assert(sizeof(uintptr_t)==8,"DB67 input readiness requires 64-bit pointers");
static int db67_input_pointer(uintptr_t address) {
    return address>=0x10000u && address<=UINT64_C(0x00007fffffffffff);
}
static int db67_input_read(const Db67InputReadOps *ops,uintptr_t address,void *out,size_t size) {
    memset(out,0,size);
    if(!size || !db67_input_pointer(address) || size-1>UINT64_C(0x00007fffffffffff)-address ||
       !ops->read(ops->opaque,address,out,size)) {
        memset(out,0,size);return 0;
    }
    return 1;
}
static unsigned db67_input_snapshot(const Db67InputReadOps *ops,uintptr_t base,
                                    const Db67ModeInput *expected,Db67InputReadiness *snapshot) {
    static const unsigned slot[3]={0x20,0x30,0x28};
    static const uintptr_t method[3]={DB67_INPUT_SHIFT_METHOD_RVA,
                                    DB67_INPUT_CTRL_METHOD_RVA,DB67_INPUT_ALT_METHOD_RVA};
    memset(snapshot,0,sizeof(*snapshot));
    if(!db67_input_read(ops,base+DB67_MODE_INPUT_ROOT_RVA,&snapshot->binding.root,8))
        return DB67_INPUT_UNREADABLE;
    if(snapshot->binding.root!=expected->root) return DB67_INPUT_BINDING_MISMATCH;
    if(!db67_input_read(ops,expected->root+0x178,&snapshot->binding.backend,8))
        return DB67_INPUT_UNREADABLE;
    if(snapshot->binding.backend!=expected->backend) return DB67_INPUT_BINDING_MISMATCH;
    if(!db67_input_read(ops,expected->backend,&snapshot->binding.vtable,8))
        return DB67_INPUT_UNREADABLE;
    if(snapshot->binding.vtable!=base+DB67_INPUT_VTABLE_RVA) return DB67_INPUT_WRONG_BACKEND;
    if(!db67_input_read(ops,snapshot->binding.vtable+0x18,&snapshot->key_method,8))
        return DB67_INPUT_UNREADABLE;
    if(snapshot->key_method!=base+DB67_INPUT_KEY_METHOD_RVA) return DB67_INPUT_WRONG_METHOD;
    for(unsigned i=0;i<3;++i) {
        if(!db67_input_read(ops,snapshot->binding.vtable+slot[i],&snapshot->binding.method[i],8))
            return DB67_INPUT_UNREADABLE;
        if(snapshot->binding.method[i]!=base+method[i]) return DB67_INPUT_WRONG_METHOD;
    }
    if(!db67_input_read(ops,base+DB67_INPUT_INITIALIZED_RVA,&snapshot->initialized,4))
        return DB67_INPUT_UNREADABLE;
    /* AFC7D45 compares DWORD against zero, JNE skips init. It writes 1 when
     * initializing, but the native predicate is !=0, not an exact value 1. */
    if(!snapshot->initialized) return DB67_INPUT_NOT_INITIALIZED;
    if(!db67_input_read(ops,base+DB67_INPUT_STATE_DISPATCH_RVA,&snapshot->dispatch[0],8) ||
       !db67_input_read(ops,base+DB67_INPUT_INDEX_DISPATCH_RVA,&snapshot->dispatch[1],8))
        return DB67_INPUT_UNREADABLE;
    if(snapshot->dispatch[0]!=base+DB67_INPUT_STATE_TARGET_RVA ||
       snapshot->dispatch[1]!=base+DB67_INPUT_INDEX_TARGET_RVA) return DB67_INPUT_WRONG_DISPATCH;
    return DB67_INPUT_READY;
}
static int db67_input_same(const Db67InputReadiness *a,const Db67InputReadiness *b) {
    if(a->binding.root!=b->binding.root || a->binding.backend!=b->binding.backend ||
       a->binding.vtable!=b->binding.vtable || a->key_method!=b->key_method ||
       a->initialized!=b->initialized || a->dispatch[0]!=b->dispatch[0] ||
       a->dispatch[1]!=b->dispatch[1]) return 0;
    for(unsigned i=0;i<3;++i) if(a->binding.method[i]!=b->binding.method[i]) return 0;
    return 1;
}
static unsigned db67_input_readiness_check(const Db67InputReadOps *ops,
        const Db67ModeTarget *target,const Db67ModeInput *expected,Db67InputReadiness *out) {
    Db67InputReadiness first,second,final_snapshot;unsigned reason;
    static const uintptr_t method[3]={DB67_INPUT_SHIFT_METHOD_RVA,
                                    DB67_INPUT_CTRL_METHOD_RVA,DB67_INPUT_ALT_METHOD_RVA};
    if(out) memset(out,0,sizeof(*out));
    if(!ops || !ops->read || !target || !expected || !out ||
       !db67_input_pointer(target->image_base) ||
       target->image_base>UINT64_C(0x00007fffffffffff)-DB67_MODE_IMAGE_SIZE ||
       !db67_input_pointer(expected->root) || !db67_input_pointer(expected->backend))
        return DB67_INPUT_ARGUMENT;
    if(expected->vtable!=target->image_base+DB67_INPUT_VTABLE_RVA)
        return DB67_INPUT_WRONG_BACKEND;
    for(unsigned i=0;i<3;++i)
        if(expected->method[i]!=target->image_base+method[i]) return DB67_INPUT_WRONG_METHOD;
    if((reason=db67_input_snapshot(ops,target->image_base,expected,&first))) return reason;
    if((reason=db67_input_snapshot(ops,target->image_base,expected,&second))) return reason;
    if(!db67_input_same(&first,&second)) return DB67_INPUT_CHANGED;
    if((reason=db67_input_snapshot(ops,target->image_base,expected,&final_snapshot))) return reason;
    if(!db67_input_same(&first,&final_snapshot)) return DB67_INPUT_CHANGED;
    *out=final_snapshot;
    return DB67_INPUT_READY;
}