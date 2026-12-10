/* Own-memory unit fixture only. No Windows API, target process, or game call. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "db67_mode.inc"
#define BASE UINT64_C(0x140000000)
#define BUTTON UINT64_C(0x200000000)
#define MANAGER UINT64_C(0x200010000)
#define SINGLE UINT64_C(0x200020000)
#define CONFIRM UINT64_C(0x200030000)
#define TABLE UINT64_C(0x200040000)
#define TEB UINT64_C(0x200050000)
#define VECTOR UINT64_C(0x200060000)
#define TLS UINT64_C(0x200070000)
#define GUI UINT64_C(0x200080000)
#define INPUT_ROOT UINT64_C(0x200090000)
#define INPUT_BACKEND UINT64_C(0x2000A0000)
#define INPUT_VTABLE (BASE+0xC000000)
#define REG (BASE+DB67_MODE_REGISTRY_RVA+0x20)
typedef struct Cell {uintptr_t address;size_t size;unsigned char bytes[8];unsigned reads;} Cell;
typedef struct Fixture {
    Cell cells[192];unsigned cells_count,reads,unexpected_reads,actor_calls,native_calls,predicate_calls;
    unsigned order[4],fault_step,mutate_step,actor_ok,actual_thread,mask,possible,valid,kind;
    uintptr_t gui,context_address,mutation_address;uint64_t mutation_value;size_t mutation_size;
    unsigned mutate_actor,mutate_context,abi_errors,input_ok,cancel_on_block_read,expected_unreadable;
    Db67ModeTarget target;Db67ModeOps ops;
} Fixture;
static unsigned checks;
#define CHECK(condition) do {++checks;if(!(condition)){fprintf(stderr,"FAIL line=%u check=%s\n",(unsigned)__LINE__,#condition);exit(1);}} while(0)
static Cell *cell(Fixture *f,uintptr_t address) {
    for(unsigned i=0;i<f->cells_count;++i)if(f->cells[i].address==address)return &f->cells[i];
    return NULL;
}
static void put(Fixture *f,uintptr_t address,uint64_t value,size_t size) {
    Cell *c=cell(f,address);
    if(!c){if(f->cells_count>=192 || size>8)abort();c=&f->cells[f->cells_count++];c->address=address;}
    c->size=size;memcpy(c->bytes,&value,size);
}
static unsigned reads_at(Fixture *f,uintptr_t address) {Cell *c=cell(f,address);return c?c->reads:0;}
static int fixture_read(void *opaque,uintptr_t address,void *out,size_t size) {
    Fixture *f=opaque;Cell *c=cell(f,address);++f->reads;
    if(!c || c->size!=size){++f->unexpected_reads;return 0;}
    ++c->reads;memcpy(out,c->bytes,size);
    if(address==BASE+DB67_MODE_GLOBAL_BLOCK_RVA && c->reads==f->cancel_on_block_read)f->actor_ok=0;
    return 1;
}
static int fixture_actor(void *opaque,const Db67ModeTarget *target,uint32_t *thread,uintptr_t *teb) {
    Fixture *f=opaque;++f->actor_calls;
    if(target->actor_window!=0x678 || target->actor_thread!=19)++f->abi_errors;
    *thread=f->actual_thread;*teb=TEB;return (int)f->actor_ok;
}
static int fixture_input_approved(void *opaque,const Db67ModeTarget *target,const Db67ModeInput *input) {
    Fixture *f=opaque;
    if(target->image_base!=BASE)++f->abi_errors;
    return f->input_ok && input->root==INPUT_ROOT && input->backend==INPUT_BACKEND &&
        input->vtable==INPUT_VTABLE && input->method[0]==BASE+0x101000 &&
        input->method[1]==BASE+0x102000 && input->method[2]==BASE+0x103000;
}
static int fixture_call(Fixture *f,unsigned type) {
    if(f->native_calls>=4){++f->abi_errors;return 0;}
    f->order[f->native_calls++]=type;
    if(f->native_calls==f->mutate_step) {
        if(f->mutation_address)put(f,f->mutation_address,f->mutation_value,f->mutation_size);
        if(f->mutate_actor)f->actor_ok=0;
    }
    return f->fault_step!=f->native_calls;
}
static int fixture_current_gui(void *opaque,uintptr_t address,uintptr_t *out) {
    Fixture *f=opaque;if(address!=BASE+DB67_MODE_CURRENT_GUI_RVA)++f->abi_errors;
    *out=f->gui;return fixture_call(f,1);
}
static int fixture_input(void *opaque,uintptr_t address,uint32_t *out) {
    Fixture *f=opaque;if(address!=BASE+DB67_MODE_INPUT_MASK_RVA)++f->abi_errors;
    *out=f->mask;return fixture_call(f,2);
}
static int fixture_predicate(void *opaque,uintptr_t function,uintptr_t model,uint32_t context[4],unsigned char *out) {
    Fixture *f=opaque;unsigned which=f->predicate_calls++;
    uintptr_t expected=BASE+(which?DB67_MODE_VALID_RVA:DB67_MODE_POSSIBLE_RVA);
    uint32_t lateral=0;Cell *c=cell(f,MANAGER+0xA0);memcpy(&lateral,c->bytes,4);
    if(function!=expected || model!=(f->kind?CONFIRM:SINGLE) || context[0]!=0 || context[1]!=f->kind ||
       context[2]!=f->mask || context[3]!=lateral)++f->abi_errors;
    if(which && f->context_address!=(uintptr_t)context)++f->abi_errors;
    f->context_address=(uintptr_t)context;
    *out=(unsigned char)(which?f->valid:f->possible);
    if(f->mutate_context)context[2]^=1;
    return fixture_call(f,which?4:3);
}
static void descriptor(Fixture *f,unsigned index,unsigned tag) {
    uintptr_t p=TABLE+(uintptr_t)index*DB67_MODE_DESCRIPTOR_STRIDE;
    put(f,p+0x268,tag,1);put(f,p+0xB4,0,4);put(f,p+0xB8,index&1,4);
    put(f,p+0xBC,0,4);put(f,p+0xD0,3,1);
}
static void setup(Fixture *f) {
    memset(f,0,sizeof(*f));f->actor_ok=1;f->input_ok=1;f->actual_thread=19;f->gui=GUI;f->mask=5;f->possible=1;f->valid=1;
    f->target=(Db67ModeTarget){BASE,BUTTON,MANAGER,SINGLE,CONFIRM,0x678,19,8,0,DB67_MODE_STATIC_TAG0};
    f->ops=(Db67ModeOps){f,fixture_read,fixture_actor,fixture_input_approved,fixture_current_gui,fixture_input,fixture_predicate};
    put(f,BASE+DB67_MODE_TLS_INDEX_RVA,3,4);put(f,TEB+0x58,VECTOR,8);put(f,VECTOR+24,TLS,8);
    put(f,TLS+0xDD0,1,1);put(f,TLS+0xDC8,2,4);put(f,REG+8,1,1);put(f,REG,GUI,8);
    put(f,BUTTON,BASE+DB67_MODE_BUTTON_VTABLE_RVA,8);put(f,BUTTON+0x9F8,MANAGER,8);
    put(f,MANAGER+0x88,SINGLE,8);put(f,MANAGER+0x10,CONFIRM,8);put(f,MANAGER+0xA0,2,4);
    for(unsigned i=0;i<2;++i){uintptr_t model=i?CONFIRM:SINGLE;put(f,model,BASE+DB67_MODE_ACTION_VTABLE_RVA,8);
        put(f,model+0x10,BUTTON,8);put(f,model+0x18,0,4);}
    put(f,BASE+DB67_MODE_ACTION_VTABLE_RVA+0x80,BASE+DB67_MODE_POSSIBLE_RVA,8);
    put(f,BASE+DB67_MODE_ACTION_VTABLE_RVA+0x90,BASE+DB67_MODE_VALID_RVA,8);
    put(f,BUTTON+0xA00,TABLE,8);put(f,BUTTON+0xA0C,2,4);descriptor(f,0,0);descriptor(f,1,0);
    put(f,BASE+DB67_MODE_GLOBAL_BLOCK_RVA,0,1);
    put(f,BASE+DB67_MODE_INPUT_ROOT_RVA,INPUT_ROOT,8);put(f,INPUT_ROOT+0x178,INPUT_BACKEND,8);
    put(f,INPUT_BACKEND,INPUT_VTABLE,8);put(f,INPUT_VTABLE+0x20,BASE+0x101000,8);
    put(f,INPUT_VTABLE+0x30,BASE+0x102000,8);put(f,INPUT_VTABLE+0x28,BASE+0x103000,8);
}
static Db67ModeResult run(Fixture *f) {
    Db67ModeResult r=db67_mode_check(&f->ops,&f->target,0,f->kind);
    CHECK(f->abi_errors==0);CHECK(f->unexpected_reads==f->expected_unreadable);CHECK(r.native_calls==f->native_calls);CHECK(r.predicate_calls==f->predicate_calls);
    CHECK(!r.enabled || (r.status==DB67_MODE_COMPLETE && r.reason==DB67_MODE_REASON_NONE));return r;
}
static void denied_before_native(Fixture *f,unsigned reason) {
    Db67ModeResult r=run(f);CHECK(r.status==DB67_MODE_REFUSED);CHECK(r.reason==reason);
    CHECK(r.enabled==0);CHECK(r.native_calls==0);
}
static void mutate(Fixture *f,unsigned step,uintptr_t address,uint64_t value,size_t size) {
    f->mutate_step=step;f->mutation_address=address;f->mutation_value=value;f->mutation_size=size;
}
int main(void) {
    Fixture f;Db67ModeResult r;
    for(unsigned kind=0;kind<2;++kind)for(unsigned mask=0;mask<8;++mask) {
        setup(&f);f.kind=kind;f.mask=mask;r=run(&f);
        CHECK(r.enabled==1);CHECK(r.native_calls==4);CHECK(r.predicate_calls==2);
        CHECK(f.order[0]==1 && f.order[1]==2 && f.order[2]==3 && f.order[3]==4);CHECK(f.unexpected_reads==0);
    }
    setup(&f);f.target.entry_id=16;f.target.credits_back=1;r=run(&f);CHECK(r.enabled==1);
    setup(&f);f.target.family=DB67_MODE_UNCONFIRMED;denied_before_native(&f,DB67_MODE_FAMILY_UNCONFIRMED);CHECK(f.reads==0);
    setup(&f);f.target.family=99;denied_before_native(&f,DB67_MODE_FAMILY_UNCONFIRMED);CHECK(f.reads==0);
    setup(&f);f.target.entry_id=0;denied_before_native(&f,DB67_MODE_ARGUMENT);CHECK(f.reads==0);
    setup(&f);f.target.credits_back=1;denied_before_native(&f,DB67_MODE_ARGUMENT);
    setup(&f);f.kind=2;denied_before_native(&f,DB67_MODE_ARGUMENT);
    setup(&f);r=db67_mode_check(&f.ops,&f.target,1,0);CHECK(r.reason==DB67_MODE_ARGUMENT && !f.reads);
    r=db67_mode_check(NULL,NULL,0,0);CHECK(r.status==DB67_MODE_REFUSED && !r.enabled);
    setup(&f);f.actor_ok=0;denied_before_native(&f,DB67_MODE_WRONG_ACTOR);CHECK(f.reads==0);
    setup(&f);f.actual_thread=20;denied_before_native(&f,DB67_MODE_WRONG_ACTOR);
    setup(&f);put(&f,TLS+0xDD0,0,1);denied_before_native(&f,DB67_MODE_TLS_UNREADY);
    setup(&f);put(&f,TLS+0xDD0,2,1);r=run(&f);CHECK(r.enabled==1); /* native nonzero flag */
    setup(&f);put(&f,TLS+0xDC8,UINT32_MAX,4);denied_before_native(&f,DB67_MODE_TLS_UNREADY);
    setup(&f);put(&f,TLS+0xDC8,16,4);denied_before_native(&f,DB67_MODE_TLS_UNREADY);
    setup(&f);put(&f,BASE+DB67_MODE_TLS_INDEX_RVA,4096,4);denied_before_native(&f,DB67_MODE_TLS_UNREADY);
    setup(&f);put(&f,VECTOR+24,0,8);denied_before_native(&f,DB67_MODE_TLS_UNREADY);
    setup(&f);put(&f,REG+8,0,1);denied_before_native(&f,DB67_MODE_TLS_UNREADY);CHECK(reads_at(&f,REG)==0);
    setup(&f);put(&f,REG+8,2,1);denied_before_native(&f,DB67_MODE_TLS_UNREADY);CHECK(reads_at(&f,REG)==0);
    setup(&f);put(&f,BUTTON,BASE+0x1234,8);denied_before_native(&f,DB67_MODE_BINDING_INVALID);
    setup(&f);put(&f,BUTTON+0x9F8,MANAGER+8,8);denied_before_native(&f,DB67_MODE_BINDING_INVALID);
    setup(&f);put(&f,MANAGER+0x88,0,8);denied_before_native(&f,DB67_MODE_BINDING_INVALID);
    setup(&f);put(&f,SINGLE,BASE+0x555,8);denied_before_native(&f,DB67_MODE_BINDING_INVALID);CHECK(reads_at(&f,SINGLE+0x10)==0);
    setup(&f);put(&f,SINGLE+0x10,BUTTON+8,8);denied_before_native(&f,DB67_MODE_BINDING_INVALID);
    setup(&f);put(&f,CONFIRM+0x18,1,4);denied_before_native(&f,DB67_MODE_BINDING_INVALID);
    setup(&f);put(&f,BASE+DB67_MODE_ACTION_VTABLE_RVA+0x80,BASE+DB67_MODE_VALID_RVA,8);denied_before_native(&f,DB67_MODE_BINDING_INVALID);
    setup(&f);put(&f,BUTTON+0xA0C,UINT32_MAX,4);denied_before_native(&f,DB67_MODE_DESCRIPTOR_INVALID);
    setup(&f);put(&f,BUTTON+0xA0C,17,4);denied_before_native(&f,DB67_MODE_DESCRIPTOR_INVALID);
    setup(&f);put(&f,BUTTON+0xA00,0,8);denied_before_native(&f,DB67_MODE_DESCRIPTOR_INVALID);
    setup(&f);put(&f,TABLE+0xB4,2,4);denied_before_native(&f,DB67_MODE_DESCRIPTOR_INVALID);
    setup(&f);put(&f,TABLE+0xB8,2,4);denied_before_native(&f,DB67_MODE_DESCRIPTOR_INVALID);
    setup(&f);put(&f,TABLE+0xBC,8,4);denied_before_native(&f,DB67_MODE_DESCRIPTOR_INVALID);
    for(unsigned index=0;index<2;++index)for(unsigned tag=1;tag<3;++tag) {
        setup(&f);descriptor(&f,index,tag);denied_before_native(&f,DB67_MODE_DESCRIPTOR_UNSUPPORTED);
        CHECK(reads_at(&f,TABLE+(uintptr_t)index*0x270+0xB4)==0);CHECK(f.unexpected_reads==0);
    }
    setup(&f);put(&f,BUTTON+0xA0C,16,4);for(unsigned i=2;i<16;++i)descriptor(&f,i,0);
    r=run(&f);CHECK(r.enabled==1 && f.unexpected_reads==0);
    /* Static bits are not a replacement for the real predicate result. */
    setup(&f);put(&f,TABLE+0xD0,0,1);put(&f,TABLE+0x270+0xD0,0,1);r=run(&f);CHECK(r.enabled==1);
    setup(&f);f.possible=0;r=run(&f);CHECK(r.status==DB67_MODE_COMPLETE && !r.enabled && r.native_calls==3 && r.predicate_calls==1 && f.order[3]==0);
    setup(&f);f.valid=0;r=run(&f);CHECK(r.status==DB67_MODE_COMPLETE && !r.enabled && r.native_calls==4 && r.predicate_calls==2);
    setup(&f);f.possible=7;f.valid=2;r=run(&f);CHECK(r.enabled==1); /* AL nonzero */
    setup(&f);f.gui=0;r=run(&f);CHECK(r.reason==DB67_MODE_NO_CURRENT_GUI && !r.enabled && r.native_calls==1);
    setup(&f);f.gui=GUI+8;r=run(&f);CHECK(r.reason==DB67_MODE_CURRENT_GUI_CHANGED && !r.enabled && r.native_calls==1);
    setup(&f);f.input_ok=0;denied_before_native(&f,DB67_MODE_INPUT_UNREADY);
    setup(&f);put(&f,BASE+DB67_MODE_INPUT_ROOT_RVA,0,8);denied_before_native(&f,DB67_MODE_INPUT_UNREADY);
    setup(&f);put(&f,INPUT_ROOT+0x178,0,8);denied_before_native(&f,DB67_MODE_INPUT_UNREADY);
    setup(&f);put(&f,INPUT_BACKEND,0,8);denied_before_native(&f,DB67_MODE_INPUT_UNREADY);
    setup(&f);put(&f,INPUT_VTABLE+0x20,BASE+DB67_MODE_IMAGE_SIZE,8);denied_before_native(&f,DB67_MODE_INPUT_UNREADY);
    setup(&f);put(&f,INPUT_VTABLE+0x20,BASE+0x104000,8);denied_before_native(&f,DB67_MODE_INPUT_UNREADY);
    setup(&f);mutate(&f,1,INPUT_ROOT+0x178,0,8);r=run(&f);CHECK(r.reason==DB67_MODE_INPUT_UNREADY && !r.enabled && r.native_calls==1);
    setup(&f);f.mask=8;r=run(&f);CHECK(r.reason==DB67_MODE_INPUT_INVALID && !r.enabled && r.native_calls==2);
    setup(&f);put(&f,BASE+DB67_MODE_GLOBAL_BLOCK_RVA,1,1);r=run(&f);
    CHECK(r.reason==DB67_MODE_GLOBAL_BLOCKED && !r.enabled && r.native_calls==2);
    setup(&f);put(&f,MANAGER+0x88,0,8);f.target.single_model=0;r=run(&f);
    CHECK(r.reason==DB67_MODE_MODEL_ABSENT && !r.enabled && r.native_calls==2);
    setup(&f);put(&f,MANAGER+0xA0,0xFEED,4);r=run(&f);CHECK(r.enabled==1); /* copy, never infer */
    for(unsigned step=1;step<=4;++step) {
        setup(&f);f.fault_step=step;r=run(&f);CHECK(r.status==DB67_MODE_FAULT && !r.enabled);
        CHECK(r.reason==DB67_MODE_NATIVE_FAILURE && r.native_calls==step);
        setup(&f);f.mutate_step=step;f.mutate_actor=1;r=run(&f);
        CHECK(r.reason==DB67_MODE_WRONG_ACTOR && !r.enabled && r.native_calls==step);
        setup(&f);mutate(&f,step,REG,GUI+8,8);r=run(&f);
        CHECK(r.reason==DB67_MODE_TLS_CHANGED && !r.enabled && r.native_calls==step);
        setup(&f);mutate(&f,step,TABLE+0xBC,1,4);r=run(&f);
        CHECK(r.reason==DB67_MODE_BINDING_CHANGED && !r.enabled && r.native_calls==step);
    }
    setup(&f);mutate(&f,1,SINGLE+0x10,BUTTON+8,8);r=run(&f);CHECK(!r.enabled && r.native_calls==1);
    setup(&f);mutate(&f,2,TABLE+0x270+0x268,1,1);r=run(&f);
    CHECK(r.reason==DB67_MODE_DESCRIPTOR_UNSUPPORTED && !r.enabled && r.native_calls==2);
    setup(&f);mutate(&f,3,BASE+DB67_MODE_GLOBAL_BLOCK_RVA,1,1);r=run(&f);
    CHECK(r.reason==DB67_MODE_GLOBAL_BLOCKED && !r.enabled && r.native_calls==3);
    setup(&f);f.mutate_context=1;r=run(&f);CHECK(r.reason==DB67_MODE_BINDING_CHANGED && !r.enabled && r.native_calls==3);
    for(unsigned block_read=1;block_read<=4;++block_read) {
        setup(&f);f.cancel_on_block_read=block_read;r=run(&f);
        CHECK(r.reason==DB67_MODE_WRONG_ACTOR && r.status==DB67_MODE_REFUSED && !r.enabled);
        CHECK(r.native_calls==(block_read<2?2:block_read));CHECK(f.unexpected_reads==0);
    }
    setup(&f);cell(&f,SINGLE+0x18)->size=8;f.expected_unreadable=1;denied_before_native(&f,DB67_MODE_UNREADABLE);
    /* No output contains public/private strings, external addresses, or text. */
    printf("PASS db67_mode checks=%u game_calls=0 private_payload_reads=0 game_start=0 installed=0\n",checks);
    return 0;
}