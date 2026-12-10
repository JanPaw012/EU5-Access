/* Synthetic cells only: no Windows API, process reads, or native callbacks. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "db67_input_readiness.inc"
#define BASE UINT64_C(0x140000000)
#define ROOT UINT64_C(0x200000000)
#define BACKEND UINT64_C(0x200001000)
typedef struct Cell {uintptr_t address;uint64_t value;size_t size;} Cell;
typedef struct Fixture {
    Cell cell[10];unsigned count,reads,unexpected,fail_call,mutate_call,mutate_index;
    uint64_t mutate_value;Db67InputReadOps ops;Db67ModeTarget target;Db67ModeInput expected;
} Fixture;
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line=%u expression=%s\n",(unsigned)__LINE__,#x);exit(1);}}while(0)
static int zero(const void *data,size_t size) {
    const unsigned char *p=data;for(size_t i=0;i<size;++i)if(p[i])return 0;return 1;
}
static int read_cell(void *opaque,uintptr_t address,void *out,size_t size) {
    Fixture *f=opaque;++f->reads;
    if(f->reads==f->mutate_call)f->cell[f->mutate_index].value=f->mutate_value;
    if(f->reads==f->fail_call){memset(out,0xCD,size);return 0;}
    for(unsigned i=0;i<f->count;++i)if(f->cell[i].address==address && f->cell[i].size==size) {
        memcpy(out,&f->cell[i].value,size);return 1;
    }
    ++f->unexpected;memset(out,0xEE,size);return 0;
}
static void cell(Fixture *f,uintptr_t address,uint64_t value,size_t size) {
    CHECK(f->count<10);f->cell[f->count++]=(Cell){address,value,size};
}
static void init(Fixture *f) {
    memset(f,0,sizeof(*f));f->ops=(Db67InputReadOps){f,read_cell};f->target.image_base=BASE;
    f->expected=(Db67ModeInput){ROOT,BACKEND,BASE+DB67_INPUT_VTABLE_RVA,
        {BASE+DB67_INPUT_SHIFT_METHOD_RVA,BASE+DB67_INPUT_CTRL_METHOD_RVA,BASE+DB67_INPUT_ALT_METHOD_RVA}};
    cell(f,BASE+DB67_MODE_INPUT_ROOT_RVA,ROOT,8);
    cell(f,ROOT+0x178,BACKEND,8);
    cell(f,BACKEND,f->expected.vtable,8);
    cell(f,f->expected.vtable+0x18,BASE+DB67_INPUT_KEY_METHOD_RVA,8);
    cell(f,f->expected.vtable+0x20,f->expected.method[0],8);
    cell(f,f->expected.vtable+0x30,f->expected.method[1],8);
    cell(f,f->expected.vtable+0x28,f->expected.method[2],8);
    cell(f,BASE+DB67_INPUT_INITIALIZED_RVA,1,4);
    cell(f,BASE+DB67_INPUT_STATE_DISPATCH_RVA,BASE+DB67_INPUT_STATE_TARGET_RVA,8);
    cell(f,BASE+DB67_INPUT_INDEX_DISPATCH_RVA,BASE+DB67_INPUT_INDEX_TARGET_RVA,8);
}
static unsigned run(Fixture *f,Db67InputReadiness *out) {
    memset(out,0xA5,sizeof(*out));unsigned result=db67_input_readiness_check(&f->ops,&f->target,&f->expected,out);
    CHECK(f->unexpected==0);CHECK(f->reads<=30);
    if(result!=DB67_INPUT_READY)CHECK(zero(out,sizeof(*out)));
    return result;
}
int main(void) {
    Fixture f;Db67InputReadiness out;unsigned reason;
    const uint32_t ready_values[]={1,2,UINT32_MAX};
    for(unsigned i=0;i<3;++i) {
        init(&f);f.cell[7].value=ready_values[i];CHECK(run(&f,&out)==DB67_INPUT_READY);
        CHECK(f.reads==30);CHECK(out.initialized==ready_values[i]);CHECK(out.binding.root==ROOT);
        CHECK(out.key_method==BASE+DB67_INPUT_KEY_METHOD_RVA);
        CHECK(out.dispatch[0]==BASE+DB67_INPUT_STATE_TARGET_RVA);
        CHECK(out.dispatch[1]==BASE+DB67_INPUT_INDEX_TARGET_RVA);
    }
    init(&f);f.cell[7].value=0;CHECK(run(&f,&out)==DB67_INPUT_NOT_INITIALIZED);CHECK(f.reads==8);
    /* Root/backend replacement is refused before following the new pointer. */
    for(unsigned i=0;i<7;++i) {
        init(&f);f.cell[i].value^=8;reason=run(&f,&out);CHECK(reason!=DB67_INPUT_READY);CHECK(f.reads==i+1);
    }
    for(unsigned i=0;i<2;++i) {
        init(&f);f.cell[8+i].value=BASE+(i?0xAFBC680u:0xAFBC600u);
        CHECK(run(&f,&out)==DB67_INPUT_WRONG_DISPATCH);
        init(&f);f.cell[8+i].value=BASE+0x101000;CHECK(run(&f,&out)==DB67_INPUT_WRONG_DISPATCH);
    }
    /* Fault/partial buffer at every read of all three snapshots. */
    for(unsigned n=1;n<=30;++n) {
        init(&f);f.fail_call=n;CHECK(run(&f,&out)==DB67_INPUT_UNREADABLE);CHECK(f.reads==n);
    }
    /* Each identity changes before snapshot 2 or the final snapshot. */
    for(unsigned phase=0;phase<2;++phase)for(unsigned i=0;i<10;++i) {
        init(&f);f.mutate_call=phase?21:11;f.mutate_index=i;
        f.mutate_value=i==7?2:f.cell[i].value^8;reason=run(&f,&out);
        CHECK(reason!=DB67_INPUT_READY);if(i==7)CHECK(reason==DB67_INPUT_CHANGED);
    }
    /* Caller binding must match exact methods; no live reads for bad input. */
    for(unsigned i=0;i<3;++i) {
        init(&f);f.expected.method[i]^=8;CHECK(run(&f,&out)==DB67_INPUT_WRONG_METHOD);CHECK(!f.reads);
    }
    init(&f);f.expected.vtable^=8;CHECK(run(&f,&out)==DB67_INPUT_WRONG_BACKEND);CHECK(!f.reads);
    init(&f);f.expected.root=0;CHECK(run(&f,&out)==DB67_INPUT_ARGUMENT);CHECK(!f.reads);
    init(&f);f.expected.backend=UINT64_MAX;CHECK(run(&f,&out)==DB67_INPUT_ARGUMENT);CHECK(!f.reads);
    init(&f);f.target.image_base=UINT64_C(0x00007ffffffffff0);
    CHECK(run(&f,&out)==DB67_INPUT_ARGUMENT);CHECK(!f.reads);
    init(&f);f.ops.read=NULL;CHECK(run(&f,&out)==DB67_INPUT_ARGUMENT);CHECK(!f.reads);
    init(&f);memset(&out,0xA5,sizeof(out));
    CHECK(db67_input_readiness_check(NULL,&f.target,&f.expected,&out)==DB67_INPUT_ARGUMENT);CHECK(zero(&out,sizeof(out)));
    CHECK(db67_input_readiness_check(&f.ops,&f.target,&f.expected,NULL)==DB67_INPUT_ARGUMENT);CHECK(!f.reads);
    printf("PASS db67_input_readiness checks=%u metadata_reads_per_success=30 metadata_bytes_per_success=228 game_calls=0 key_payload_reads=0 game_start=0 installed=0\n",checks);
    return 0;
}