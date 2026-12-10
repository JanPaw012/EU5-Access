/* Synthetic Back binding only. No EU5 process, save payload, native
 * callback, HWND, keyboard hook, NVDA, load/delete or configuration write. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,change_address;
static SIZE_T change_size;
static unsigned change_after,change_reads;
static unsigned char change_value[8],callback_vtable[24];
static uint32_t registered_type=406;
static DWORD fixture_tick=10000;
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    BOOL ok=FALSE;uintptr_t at=(uintptr_t)address,first=fixture_base+0x630B4B0u;
    if(at==fixture_base+0x8417904u && size==4) {
        memcpy(out,&registered_type,4);if(got) *got=4;ok=TRUE;
    } else if(at>=first && at-first<=sizeof(callback_vtable) && size<=sizeof(callback_vtable)-(at-first)) {
        memcpy(out,callback_vtable+(at-first),size);if(got) *got=size;ok=TRUE;
    }
    if(!ok) ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && at==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define GetTickCount() fixture_tick
#define ReadProcessMemory fixture_read
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t value) { memcpy(a+off,&value,8); }
static void word(unsigned char *a,unsigned off,int32_t value) { memcpy(a+off,&value,4); }
static void vec(unsigned char *a,unsigned off,uintptr_t values,int count) {
    ptr(a,off,values);word(a,off+8,count);word(a,off+12,count);
}
static void change_on_read(uintptr_t at,const void *value,SIZE_T size,unsigned after) {
    change_address=at;change_size=size;change_after=after;change_reads=0;memcpy(change_value,value,size);
}
static void stop_change(void) {
    change_address=0;change_size=0;change_after=0;change_reads=0;SecureZeroMemory(change_value,sizeof(change_value));
}
typedef struct BackFixture {
    unsigned char button[0xA20],callback[24],expression[0xD0],callback_record[72],dependency[8];
    unsigned char manager[0x180],single[0x20],action[0x270];
    unsigned char row[0x210],view[0x210],foreign[0x210],model_bytes[0x78];
    unsigned char data[3][0x110],record[3][128];
    unsigned char extra_expression[0xD0],extra_callback_record[72],extra_record[128];
    uintptr_t row_children[2],view_children[2];
    LoadGameLayout layout;
    LoadGameModel model;
} BackFixture;
static void typed_data(unsigned char *widget,unsigned char *data,unsigned char *record,BOOL final,uintptr_t value) {
    ptr(widget,0xE8,(uintptr_t)data);data[0x101]=1;vec(data,0x90,(uintptr_t)record,1);
    ptr(record,0,value);word(record,0x38,406);record[0x30]=(unsigned char)final;record[0x3C]=(unsigned char)final;
}
static void fixture_init(BackFixture *f) {
    stop_change();ZeroMemory(f,sizeof(*f));ZeroMemory(callback_vtable,sizeof(callback_vtable));registered_type=406;
    uintptr_t b=(uintptr_t)f->button,r=(uintptr_t)f->row,v=(uintptr_t)f->view,c=(uintptr_t)f->foreign,m=(uintptr_t)f->model_bytes;
    ptr(callback_vtable,0x10,fixture_base+0xE75C20u);
    ptr(f->button,0,fixture_base+BUTTON_VTABLE_RVA);ptr(f->button,0xE0,c);ptr(f->button,0xF0,r);
    ptr(f->row,0,fixture_base+WIDGET_VTABLE_RVA);ptr(f->row,0xE0,c);ptr(f->row,0xF0,v);
    ptr(f->view,0,fixture_base+UBER_WIDGET_VTABLE_RVA);ptr(f->view,0xE0,c);
    ptr(f->model_bytes,0,fixture_base+0x6328FF8u);ptr(f->model_bytes,0x10,fixture_base+0x6329CD0u);ptr(f->model_bytes,0x28,v);
    f->row_children[0]=b;f->view_children[0]=r;
    vec(f->row,0xF8,(uintptr_t)f->row_children,1);vec(f->view,0xF8,(uintptr_t)f->view_children,1);
    typed_data(f->button,f->data[0],f->record[0],FALSE,0);
    typed_data(f->row,f->data[1],f->record[1],FALSE,0);
    typed_data(f->view,f->data[2],f->record[2],TRUE,m);
    ptr(f->button,0xA00,(uintptr_t)f->manager);ptr(f->manager,0x88,(uintptr_t)f->single);
    ptr(f->single,0,fixture_base+0x631D9B8u);ptr(f->single,0x10,b);
    vec(f->button,0xA08,(uintptr_t)f->action,1);vec(f->action,0,(uintptr_t)f->callback_record,1);word(f->action,0xD0,1);
    ptr(f->callback_record,0x40,(uintptr_t)f->callback);
    ptr(f->callback,0,fixture_base+0x630B4B0u);ptr(f->callback,8,b);ptr(f->callback,0x10,(uintptr_t)f->expression);
    word(f->expression,0x38,3);ptr(f->expression,0x40,fixture_base+0xF09020u);word(f->expression,0x58,406);
    vec(f->expression,0xB8,(uintptr_t)f->dependency,1);word(f->dependency,0,406);
    f->layout.view=v;f->layout.back=b;f->layout.context=c;f->model.address=m;f->model.type=406;
}
#define REJECT(f) do { CHECK(!ld_back_binding(&(f)->layout,&(f)->model));fixture_init(f); } while(0)
static void binding_checks(BackFixture *f) {
    LoadGameBackBinding sample;
    CHECK(ld_back_binding_sample(&f->layout,&f->model,&sample));
    CHECK(sample.depth==3 && sample.resolved==3 && sample.type==406 && sample.target==f->model.address);
    CHECK(sample.node[0].tag==0 && !sample.node[0].supplied && sample.node[1].tag==0 && !sample.node[1].supplied);
    CHECK(sample.node[2].tag==1 && sample.node[2].supplied==1 && sample.node[2].value==f->model.address);
    CHECK(ld_back_binding(&f->layout,&f->model));
    CHECK(!ld_back_binding(NULL,&f->model));CHECK(!ld_back_binding(&f->layout,NULL));
    CHECK(!ld_back_binding_sample(&f->layout,&f->model,NULL));
    f->layout.view=0;REJECT(f);f->layout.back=0;REJECT(f);f->model.address=0;REJECT(f);f->model.type=0;REJECT(f);
    registered_type=0;REJECT(f);registered_type=407;REJECT(f);
    f->model.type=407;REJECT(f);
    /* A matching foreign type must not redefine the F09020 contract. */
    f->model.type=407;word(f->expression,0x58,407);word(f->dependency,0,407);
    for(unsigned i=0;i<3;++i) word(f->record[i],0x38,407);
    REJECT(f);
    ptr(f->model_bytes,0,fixture_base+0x6328FF9u);REJECT(f);
    ptr(f->model_bytes,0x10,fixture_base+0x6329CD1u);REJECT(f);
    ptr(f->model_bytes,0x28,(uintptr_t)f->row);REJECT(f);
    ptr(f->button,0,fixture_base+WIDGET_VTABLE_RVA);REJECT(f);
    ptr(f->button,0xA00,0);REJECT(f);ptr(f->manager,0x88,0);REJECT(f);
    ptr(f->single,0,fixture_base+0x631D9B9u);REJECT(f);
    ptr(f->single,0x10,(uintptr_t)f->row);REJECT(f);word(f->single,0x18,1);REJECT(f);
    const unsigned manager_fields[3]={0x10,0x130,0x170};
    for(unsigned i=0;i<3;++i) {ptr(f->manager,manager_fields[i],(uintptr_t)f->foreign);REJECT(f);}
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    for(unsigned i=0;i<6;++i) {vec(f->button,groups[i],(uintptr_t)f->callback_record,1);REJECT(f);}
    word(f->button,0xA14,0);REJECT(f);word(f->button,0xA14,2);REJECT(f);word(f->button,0xA10,0);REJECT(f);
    f->action[0x268]=1;REJECT(f);word(f->action,0xD0,0);REJECT(f);word(f->action,0xD0,2);REJECT(f);
    for(unsigned off=0xB4;off<=0xBC;off+=4) {word(f->action,off,1);REJECT(f);}
    ptr(f->action,0xC0,(uintptr_t)f->row);REJECT(f);ptr(f->action,0xC8,(uintptr_t)f->row);REJECT(f);
    vec(f->action,0x20,(uintptr_t)f->view_children,1);REJECT(f);
    word(f->action,0xC,0);REJECT(f);word(f->action,0xC,2);REJECT(f);
    ptr(f->callback_record,0x40,0);REJECT(f);ptr(f->callback,0,fixture_base+0x657D1B0u);REJECT(f);
    ptr(callback_vtable,0x10,fixture_base+0xE75C21u);REJECT(f);
    ptr(f->callback,8,(uintptr_t)f->row);REJECT(f);ptr(f->callback,0x10,0);REJECT(f);
    ptr(f->expression,0x40,fixture_base+0xF09021u);REJECT(f);
    const unsigned expression_counts[4]={0xC,0x24,0x34,0xAC};
    for(unsigned i=0;i<4;++i) {word(f->expression,expression_counts[i],1);REJECT(f);}
    word(f->expression,0x38,4);REJECT(f);word(f->expression,0xC4,0);REJECT(f);word(f->expression,0xC4,2);REJECT(f);
    word(f->expression,0x58,407);REJECT(f);word(f->dependency,0,407);REJECT(f);
    f->expression[0x5C]=1;REJECT(f);word(f->expression,0x64,1);REJECT(f);
    /* The nearest supplied record is authoritative, including invalid/null. */
    f->record[0][0x30]=2;ptr(f->record[0],0x28,(uintptr_t)f->expression);REJECT(f);
    f->record[0][0x30]=3;ptr(f->record[0],0x28,(uintptr_t)f->expression);REJECT(f);
    f->record[0][0x3C]=1;REJECT(f);
    f->record[0][0x30]=1;f->record[0][0x3C]=1;REJECT(f);
    ptr(f->record[0],0,(uintptr_t)f->foreign);REJECT(f);
    f->record[0][0x30]=1;f->record[0][0x3C]=1;ptr(f->record[0],0,(uintptr_t)f->foreign);REJECT(f);
    f->record[0][0x30]=1;f->record[0][0x3C]=1;ptr(f->record[0],0,f->model.address);
    CHECK(ld_back_binding(&f->layout,&f->model));fixture_init(f);
    ptr(f->record[2],0,0);REJECT(f);f->record[2][0x3C]=0;REJECT(f);
    word(f->record[2],0x38,407);REJECT(f);ptr(f->record[2],0,(uintptr_t)f->foreign);REJECT(f);
    /* Inactive unions are ignored; unrelated dynamic records are not evaluated. */
    ptr(f->record[0],0x28,UINTPTR_MAX);ptr(f->record[2],0x28,UINTPTR_MAX);
    CHECK(ld_back_binding(&f->layout,&f->model));fixture_init(f);
    word(f->record[0],64+0x38,9999);f->record[0][64+0x30]=2;f->record[0][64+0x3C]=1;
    ptr(f->record[0],64,UINTPTR_MAX);ptr(f->record[0],64+0x28,UINTPTR_MAX);vec(f->data[0],0x90,(uintptr_t)f->record[0],2);
    CHECK(ld_back_binding(&f->layout,&f->model));fixture_init(f);
    memcpy(f->record[0]+64,f->record[0],64);vec(f->data[0],0x90,(uintptr_t)f->record[0],2);REJECT(f);
    f->data[0][0x101]=0;REJECT(f);ptr(f->button,0xE8,0);REJECT(f);
    /* A physical parent may have no typed record; the button and final view may not. */
    ptr(f->row,0xE8,0);CHECK(ld_back_binding(&f->layout,&f->model));fixture_init(f);
    ptr(f->view,0xE8,0);REJECT(f);
    ptr(f->data[0],0xF8,(uintptr_t)f->row);CHECK(ld_back_binding(&f->layout,&f->model));fixture_init(f);
    ptr(f->data[0],0xF8,(uintptr_t)f->view);REJECT(f);
    ptr(f->row,0xE0,(uintptr_t)f->view);REJECT(f);
    unsigned char *physical[3]={f->button,f->row,f->view};
    const unsigned bad_flags[3]={8,2,16};
    for(unsigned i=0;i<3;++i) for(unsigned j=0;j<3;++j) {word(physical[i],0xD8,(int32_t)bad_flags[j]);REJECT(f);}
    ptr(f->view,0,fixture_base+WINDOW_VTABLE_RVA);REJECT(f);
    ptr(f->button,0xF0,0);REJECT(f);ptr(f->button,0xF0,(uintptr_t)f->button);REJECT(f);
    ptr(f->row,0xF0,(uintptr_t)f->button);vec(f->button,0xF8,(uintptr_t)f->view_children,1);f->view_children[0]=(uintptr_t)f->row;REJECT(f);
    f->row_children[0]=(uintptr_t)f->foreign;REJECT(f);
    f->row_children[1]=f->row_children[0];vec(f->row,0xF8,(uintptr_t)f->row_children,2);REJECT(f);
    f->view_children[0]=(uintptr_t)f->foreign;REJECT(f);
    /* Both samples can be individually valid yet refer to different objects. */
    uintptr_t changed;
    memcpy(f->extra_expression,f->expression,sizeof(f->extra_expression));changed=(uintptr_t)f->extra_expression;
    change_on_read((uintptr_t)f->callback+0x10,&changed,8,1);REJECT(f);
    memcpy(f->extra_callback_record,f->callback_record,sizeof(f->extra_callback_record));changed=(uintptr_t)f->extra_callback_record;
    change_on_read((uintptr_t)f->action,&changed,8,1);REJECT(f);
    memcpy(f->extra_record,f->record[2],sizeof(f->extra_record));changed=(uintptr_t)f->extra_record;
    change_on_read((uintptr_t)f->data[2]+0x90,&changed,8,1);REJECT(f);
    changed=fixture_base+0xF09021u;change_on_read((uintptr_t)f->expression+0x40,&changed,8,1);REJECT(f);
    changed=(uintptr_t)f->foreign;change_on_read((uintptr_t)f->record[2],&changed,8,1);REJECT(f);
    CHECK(ld_back_binding(&f->layout,&f->model));SecureZeroMemory(&sample,sizeof(sample));
}
int main(void) {
    BackFixture *fixture=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*fixture));CHECK(fixture!=NULL);
    fixture_init(fixture);binding_checks(fixture);stop_change();
    SecureZeroMemory(fixture,sizeof(*fixture));HeapFree(GetProcessHeap(),0,fixture);
    SecureZeroMemory(callback_vtable,sizeof(callback_vtable));
    printf("LOAD_GAME_BINDING_SELFTEST checks=%u PASS; synthetic only, no EU5/native callback/save data/hooks/config\n",checks);
    return 0;
}
