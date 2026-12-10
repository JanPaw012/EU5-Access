/* Syntetyczne wiązania powitania. Bez procesu EU5, callbacków gry, HWND,
 * klawiatury, NVDA, danych konta ani zapisu preferencji/konfiguracji. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u,change_address;
static SIZE_T change_size;
static unsigned change_after,change_reads;
static uintptr_t padding_begin,padding_end;
static unsigned padding_reads;
static unsigned char change_value[16],tooltip_vtable[24],plain_vtable[24];
static uint32_t registered_type=409;
static DWORD fixture_tick=10000;
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    BOOL ok=FALSE;uintptr_t at=(uintptr_t)address;
    if(padding_begin && size && at<padding_end &&
       (at>=padding_begin || size>padding_begin-at)) ++padding_reads;
    uintptr_t a=fixture_base+0x630B4B0u,b=fixture_base+0x657D1B0u;
    if(at==fixture_base+0x84179B8u && size==4) {
        memcpy(out,&registered_type,4);if(got) *got=4;ok=TRUE;
    } else if(at>=a && at-a<=sizeof(tooltip_vtable) && size<=sizeof(tooltip_vtable)-(at-a)) {
        memcpy(out,tooltip_vtable+(at-a),size);if(got) *got=size;ok=TRUE;
    } else if(at>=b && at-b<=sizeof(plain_vtable) && size<=sizeof(plain_vtable)-(at-b)) {
        memcpy(out,plain_vtable+(at-b),size);if(got) *got=size;ok=TRUE;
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
#include "new_game_binding.inc"
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static void ptr(unsigned char *a,unsigned off,uintptr_t value) { memcpy(a+off,&value,8); }
static void word(unsigned char *a,unsigned off,int32_t value) { memcpy(a+off,&value,4); }
static void vec(unsigned char *a,unsigned off,uintptr_t values,int count) {
    ptr(a,off,values);word(a,off+8,count);word(a,off+12,count);
}
static void stop_change(void) {
    change_address=0;change_size=0;change_after=0;change_reads=0;SecureZeroMemory(change_value,sizeof(change_value));
    padding_begin=padding_end=0;padding_reads=0;
}
static void change_on_read(uintptr_t at,const void *value,SIZE_T size,unsigned after) {
    change_address=at;change_size=size;change_after=after;change_reads=0;memcpy(change_value,value,size);
}
typedef struct NgBindingFixture {
    unsigned char button[4][0xA20],callback[4][24],expression[4][0xD0],callback_record[4][72],dependency[4][8];
    unsigned char manager[4][0x180],single[4][0x20],action[4][0x270];
    unsigned char literal[2][48],variant_heap[2][16],string_heap[2][16];
    unsigned char row[2][0x210],window[0x210],panel[0x210],layer[0x210],root[0x210],foreign[0x210],model_bytes[0x140];
    unsigned char data[8][0x110],record[8][128],extra_expression[0xD0],extra_record[128],extra_literal[48];
    uintptr_t row_children[2][3],window_children[3],panel_children[2],layer_children[2],root_children[2];
    NewGameLayout layout;NewGameModel model;
} NgBindingFixture;
static void typed_data(unsigned char *widget,unsigned char *data,unsigned char *record,BOOL supplied,uintptr_t value) {
    ptr(widget,0xE8,(uintptr_t)data);data[0x101]=1;vec(data,0x90,(uintptr_t)record,1);
    ptr(record,0,value);word(record,0x38,(int32_t)registered_type);
    record[0x30]=(unsigned char)supplied;record[0x3C]=(unsigned char)supplied;
}
static void set_literal(NgBindingFixture *f,unsigned i,BOOL variant_heap,BOOL string_heap) {
    const char *text=i?"OnSinglePlayer":"StartNewGame";unsigned n=i?14u:12u;
    ZeroMemory(f->literal[i],48);ZeroMemory(f->variant_heap[i],16);ZeroMemory(f->string_heap[i],16);
    ptr(f->literal[i],0,fixture_base+0x75C46C8u+(variant_heap?1u:0u));
    unsigned char *s=variant_heap?f->variant_heap[i]:f->literal[i]+8;
    if(variant_heap) ptr(f->literal[i],8,(uintptr_t)s);
    if(string_heap) {
        memcpy(f->string_heap[i],text,n);ptr(s,0,(uintptr_t)f->string_heap[i]);word(s,8,(int32_t)n);s[15]=0xFF;
    } else {memcpy(s,text,n);s[15]=(unsigned char)n;}
}
static void fixture_init(NgBindingFixture *f) {
    stop_change();ZeroMemory(f,sizeof(*f));ZeroMemory(tooltip_vtable,sizeof(tooltip_vtable));
    ZeroMemory(plain_vtable,sizeof(plain_vtable));registered_type=409;
    uintptr_t w=(uintptr_t)f->window,p=(uintptr_t)f->panel,l=(uintptr_t)f->layer,r=(uintptr_t)f->root;
    uintptr_t c=(uintptr_t)f->foreign,m=(uintptr_t)f->model_bytes;
    ptr(tooltip_vtable,0x10,fixture_base+0xE75C20u);ptr(plain_vtable,0x10,fixture_base+0x329F550u);
    ptr(f->model_bytes,0,fixture_base+0x6328AA8u);ptr(f->model_bytes,0x10,fixture_base+0x6329508u);
    ptr(f->model_bytes,0x28,p);ptr(f->model_bytes,0x60,c);f->model_bytes[0x121]=1;
    unsigned char *ancestors[5]={f->row[0],f->row[1],f->window,f->panel,f->layer};
    for(unsigned i=0;i<5;++i) {ptr(ancestors[i],0,fixture_base+WIDGET_VTABLE_RVA);ptr(ancestors[i],0xE0,c);}
    ptr(f->window,0,fixture_base+WINDOW_VTABLE_RVA);ptr(f->panel,0,fixture_base+UBER_WIDGET_VTABLE_RVA);
    ptr(f->root,0,fixture_base+WIDGET_VTABLE_RVA);ptr(f->root,0xE0,c);
    ptr(f->row[0],0xF0,w);ptr(f->row[1],0xF0,w);ptr(f->window,0xF0,p);ptr(f->panel,0xF0,l);ptr(f->layer,0xF0,r);
    f->window_children[0]=(uintptr_t)f->row[0];f->window_children[1]=(uintptr_t)f->row[1];
    f->panel_children[0]=w;f->layer_children[0]=p;f->root_children[0]=l;
    vec(f->window,0xF8,(uintptr_t)f->window_children,2);vec(f->panel,0xF8,(uintptr_t)f->panel_children,1);
    vec(f->layer,0xF8,(uintptr_t)f->layer_children,1);vec(f->root,0xF8,(uintptr_t)f->root_children,1);
    typed_data(f->row[0],f->data[4],f->record[4],FALSE,0);typed_data(f->row[1],f->data[5],f->record[5],FALSE,0);
    typed_data(f->window,f->data[6],f->record[6],FALSE,0);typed_data(f->panel,f->data[7],f->record[7],TRUE,m);
    for(unsigned i=0;i<4;++i) {
        unsigned row=i<2?0u:1u,position=i<2?i:i-2u;uintptr_t b=(uintptr_t)f->button[i];
        ptr(f->button[i],0,fixture_base+BUTTON_VTABLE_RVA);ptr(f->button[i],0xE0,c);ptr(f->button[i],0xF0,(uintptr_t)f->row[row]);
        f->row_children[row][position]=b;typed_data(f->button[i],f->data[i],f->record[i],FALSE,0);
        ptr(f->callback_record[i],0x40,(uintptr_t)f->callback[i]);
        ptr(f->callback[i],8,b);ptr(f->callback[i],0x10,(uintptr_t)f->expression[i]);
        word(f->expression[i],0x38,3);
        if(i==NG_SKIP) {
            vec(f->data[i],0x90,(uintptr_t)f->record[i],0);
            vec(f->button[i],0x310,(uintptr_t)f->callback_record[i],1);
            ptr(f->callback[i],0,fixture_base+0x657D1B0u);ptr(f->expression[i],0x40,fixture_base+0xF094F0u);
            word(f->expression[i],0x58,-1);word(f->expression[i],0x64,-1);
        } else {
            /* Obcy dynamiczny rekord24 jest nieaktywną zależnością tego wywołania. */
            word(f->record[i],64+0x38,24);f->record[i][64+0x30]=3;f->record[i][64+0x3C]=1;
            ptr(f->record[i],64+0x28,UINTPTR_MAX);vec(f->data[i],0x90,(uintptr_t)f->record[i],2);
            ptr(f->button[i],0xA00,(uintptr_t)f->manager[i]);ptr(f->manager[i],0x88,(uintptr_t)f->single[i]);
            ptr(f->single[i],0,fixture_base+0x631D9B8u);ptr(f->single[i],0x10,b);
            vec(f->button[i],0xA08,(uintptr_t)f->action[i],1);vec(f->action[i],0,(uintptr_t)f->callback_record[i],1);
            word(f->action[i],0xD0,3);ptr(f->callback[i],0,fixture_base+0x630B4B0u);
            ptr(f->expression[i],0x40,fixture_base+(i==NG_CLOSE?0xF0A090u:0xF0A1E0u));
            word(f->expression[i],0x58,409);vec(f->expression[i],0xB8,(uintptr_t)f->dependency[i],1);word(f->dependency[i],0,409);
        }
        f->layout.button[i]=b;
    }
    vec(f->row[0],0xF8,(uintptr_t)f->row_children[0],2);vec(f->row[1],0xF8,(uintptr_t)f->row_children[1],2);
    for(unsigned i=0;i<2;++i) {set_literal(f,i,FALSE,FALSE);vec(f->expression[i],0xA0,(uintptr_t)f->literal[i],1);}
    f->layout.window=w;f->layout.panel=p;f->layout.root=r;f->layout.context=c;
    f->model.address=m;f->model.type=409;f->model.panel=p;f->model.manager=c;f->model.showing=1;
    f->model.data=(uintptr_t)f->data[7];f->model.records=(uintptr_t)f->record[7];
    f->model.record=(uintptr_t)f->record[7];f->model.record_count=1;
}
#define REJECT(f,i) do { CHECK(!ng_button_binding(&(f)->layout,&(f)->model,(i)));fixture_init(f); } while(0)
static void enabled_cache_checks(NgBindingFixture *f) {
    static const unsigned char values[6]={0,1,2,3,0x80,0xFF};
    NgButtonBinding before,after;
    /* DB80E0 owns the native enabled decision. A stable BYTE cache is
     * binding metadata; D1..D3 are unproved padding and must not be read. */
    for(unsigned i=0;i<4;++i) if(i!=NG_SKIP) {
        for(unsigned j=0;j<sizeof(values);++j) {
            f->action[i][0xD0]=values[j];
            padding_begin=(uintptr_t)f->action[i]+0xD1u;padding_end=padding_begin+3u;
            CHECK(ng_button_binding_sample(&f->layout,&f->model,i,&before));
            CHECK(before.enabled==values[j]);
            f->action[i][0xD1]=0xA5;f->action[i][0xD2]=0x5A;f->action[i][0xD3]=0xFF;
            CHECK(ng_button_binding_sample(&f->layout,&f->model,i,&after));
            CHECK(!memcmp(&before,&after,sizeof(before)));
            CHECK(ng_button_binding(&f->layout,&f->model,i));CHECK(!padding_reads);
            fixture_init(f);
        }
        for(unsigned off=0xD1;off<=0xD3;++off) {
            unsigned char poison=0xCD;
            change_on_read((uintptr_t)f->action[i]+off,&poison,1,1);
            CHECK(ng_button_binding(&f->layout,&f->model,i));CHECK(!change_reads);
            fixture_init(f);
        }
        unsigned char changed=2;
        change_on_read((uintptr_t)f->action[i]+0xD0,&changed,1,1);
        REJECT(f,i);
    }
    SecureZeroMemory(&before,sizeof(before));SecureZeroMemory(&after,sizeof(after));
}
static void literal_checks(NgBindingFixture *f) {
    NgLiteralBinding l;
    for(unsigned i=0;i<2;++i) for(unsigned heap=0;heap<2;++heap) for(unsigned string=0;string<2;++string) {
        set_literal(f,i,(BOOL)heap,(BOOL)string);CHECK(ng_button_binding(&f->layout,&f->model,i));
        CHECK(ng_literal_binding((uintptr_t)f->literal[i],i,&l));CHECK(l.length==(i?14u:12u));fixture_init(f);
    }
    CHECK(!ng_literal_binding((uintptr_t)f->literal[0],NG_SKIP,&l));
    CHECK(!ng_literal_binding((uintptr_t)f->literal[0],NG_ANY,NULL));
    CHECK(!ng_literal_binding(0,NG_ANY,&l));
    ptr(f->literal[0],0,fixture_base+0x75C4750u);REJECT(f,NG_ANY);
    ptr(f->literal[0],0,(fixture_base+0x75C46C8u)|1u);ptr(f->literal[0],8,0);REJECT(f,NG_ANY);
    set_literal(f,0,FALSE,TRUE);ptr(f->literal[0],8,0);REJECT(f,NG_ANY);
    f->literal[0][23]=11;REJECT(f,NG_ANY);f->literal[0][23]=13;REJECT(f,NG_ANY);
    f->literal[1][23]=15;REJECT(f,NG_RECOMMENDED);
    f->literal[0][8]='s';REJECT(f,NG_ANY);f->literal[1][21]='x';REJECT(f,NG_RECOMMENDED);
    word(f->literal[0],0x28,1);REJECT(f,NG_ANY);
    vec(f->expression[0],0xA0,(uintptr_t)f->literal[1],1);REJECT(f,NG_ANY);
    vec(f->expression[1],0xA0,(uintptr_t)f->literal[0],1);REJECT(f,NG_RECOMMENDED);
    /* Nieaktywny padding i trailing bytes nie są częścią literału. */
    f->literal[0][20]=0xAA;f->literal[0][21]=0xBB;f->literal[0][22]=0xCC;
    memset(f->literal[0]+24,0xCD,16);CHECK(ng_button_binding(&f->layout,&f->model,NG_ANY));fixture_init(f);
    set_literal(f,0,TRUE,TRUE);word(f->variant_heap[0],8,13);REJECT(f,NG_ANY);
    set_literal(f,0,TRUE,TRUE);ptr(f->variant_heap[0],0,UINTPTR_MAX);REJECT(f,NG_ANY);
    uintptr_t changed=(uintptr_t)f->extra_literal;
    memcpy(f->extra_literal,f->literal[0],48);change_on_read((uintptr_t)f->expression[0]+0xA0,&changed,8,1);REJECT(f,NG_ANY);
    unsigned char bytes[12];memcpy(bytes,"startNewGame",12);
    change_on_read((uintptr_t)f->literal[0]+8,bytes,12,1);REJECT(f,NG_ANY);
    SecureZeroMemory(&l,sizeof(l));
}
static void binding_checks(NgBindingFixture *f) {
    NgButtonBinding sample;
    for(unsigned i=0;i<4;++i) {
        CHECK(ng_button_binding_sample(&f->layout,&f->model,i,&sample));
        CHECK(sample.depth==6 && sample.window_depth==3 && sample.panel_depth==4 && sample.resolved==4);
        CHECK(sample.target==f->model.address && sample.type==409 && sample.showing==1);
        CHECK(ng_button_binding(&f->layout,&f->model,i));
    }
    CHECK(!ng_button_binding(NULL,&f->model,NG_CLOSE));CHECK(!ng_button_binding(&f->layout,NULL,NG_CLOSE));
    CHECK(!ng_button_binding_sample(&f->layout,&f->model,NG_CLOSE,NULL));CHECK(!ng_button_binding(&f->layout,&f->model,4));
    f->layout.window=0;REJECT(f,NG_CLOSE);f->layout.panel=0;REJECT(f,NG_CLOSE);f->layout.root=0;REJECT(f,NG_CLOSE);
    f->layout.context=0;REJECT(f,NG_CLOSE);f->layout.button[3]=0;REJECT(f,NG_CLOSE);
    f->model.address=0;REJECT(f,NG_CLOSE);f->model.type=0;REJECT(f,NG_CLOSE);
    f->model.panel=(uintptr_t)f->window;REJECT(f,NG_CLOSE);f->model.showing=0;REJECT(f,NG_CLOSE);
    f->model.manager=0;REJECT(f,NG_CLOSE);f->model.manager=(uintptr_t)f->layer;REJECT(f,NG_CLOSE);
    f->model.data=(uintptr_t)f->data[6];REJECT(f,NG_CLOSE);
    f->model.records=(uintptr_t)f->record[6];REJECT(f,NG_CLOSE);
    f->model.record=(uintptr_t)f->record[7]+64;REJECT(f,NG_CLOSE);
    f->model.record_count=0;REJECT(f,NG_CLOSE);f->model.record_count=2;REJECT(f,NG_CLOSE);
    registered_type=0;REJECT(f,NG_CLOSE);registered_type=410;REJECT(f,NG_CLOSE);f->model.type=410;REJECT(f,NG_CLOSE);
    ptr(f->model_bytes,0,fixture_base+0x6328AA9u);REJECT(f,NG_CLOSE);
    ptr(f->model_bytes,0x10,fixture_base+0x6329509u);REJECT(f,NG_CLOSE);
    ptr(f->model_bytes,0x28,(uintptr_t)f->window);REJECT(f,NG_CLOSE);
    ptr(f->model_bytes,0x60,(uintptr_t)f->layer);REJECT(f,NG_CLOSE);
    f->model_bytes[0x121]=0;REJECT(f,NG_CLOSE);f->model_bytes[0x121]=2;REJECT(f,NG_CLOSE);
    /* Numer rejestracji jest odczytany świeżo, nie zakodowany jako409. */
    registered_type=410;f->model.type=410;
    for(unsigned i=0;i<8;++i) word(f->record[i],0x38,410);
    for(unsigned i=0;i<4;++i) if(i!=NG_SKIP) {word(f->expression[i],0x58,410);word(f->dependency[i],0,410);}
    CHECK(ng_button_binding(&f->layout,&f->model,NG_ANY));fixture_init(f);
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    for(unsigned i=0;i<6;++i) {vec(f->button[0],groups[i],(uintptr_t)f->callback_record[0],1);REJECT(f,NG_ANY);}
    for(unsigned i=0;i<5;++i) {vec(f->button[2],groups[i],(uintptr_t)f->callback_record[2],1);REJECT(f,NG_SKIP);}
    for(unsigned i=0;i<4;++i) {
        ptr(f->button[i],0,fixture_base+WIDGET_VTABLE_RVA);REJECT(f,i);
        ptr(f->callback[i],0,fixture_base+(i==NG_SKIP?0x630B4B0u:0x657D1B0u));REJECT(f,i);
        ptr(f->callback_record[i],0x40,0);REJECT(f,i);
        ptr(f->callback[i],8,(uintptr_t)f->foreign);REJECT(f,i);
        ptr(f->callback[i],0x10,0);REJECT(f,i);
        ptr(f->expression[i],0x40,fixture_base+0xF0A0D0u);REJECT(f,i);
        word(f->expression[i],0xC,1);REJECT(f,i);word(f->expression[i],0x24,1);REJECT(f,i);
        word(f->expression[i],0x34,1);REJECT(f,i);word(f->expression[i],0x38,4);REJECT(f,i);
        f->expression[i][0x5C]=1;REJECT(f,i);
        word(f->expression[i],0x64,i==NG_SKIP?0:1);REJECT(f,i);
        word(f->expression[i],0x58,i==NG_SKIP?409:410);REJECT(f,i);
    }
    for(unsigned i=0;i<4;++i) if(i!=NG_SKIP) {
        ptr(f->button[i],0xA00,0);REJECT(f,i);ptr(f->manager[i],0x88,0);REJECT(f,i);
        ptr(f->single[i],0,fixture_base+0x631D9B9u);REJECT(f,i);
        word(f->single[i],0x18,1);REJECT(f,i);ptr(f->single[i],0x10,(uintptr_t)f->foreign);REJECT(f,i);
        const unsigned fields[3]={0x10,0x130,0x170};
        for(unsigned j=0;j<3;++j) {ptr(f->manager[i],fields[j],(uintptr_t)f->foreign);REJECT(f,i);}
        f->action[i][0x268]=1;REJECT(f,i);
        for(unsigned off=0xB4;off<=0xBC;off+=4) {word(f->action[i],off,1);REJECT(f,i);}
        ptr(f->action[i],0xC0,(uintptr_t)f->foreign);REJECT(f,i);ptr(f->action[i],0xC8,(uintptr_t)f->foreign);REJECT(f,i);
        vec(f->action[i],0x20,(uintptr_t)f->root_children,1);REJECT(f,i);
        word(f->action[i],0xC,2);REJECT(f,i);word(f->button[i],0xA14,2);REJECT(f,i);
        word(f->dependency[i],0,410);REJECT(f,i);word(f->expression[i],0xC4,0);REJECT(f,i);
    }
    ptr(f->button[2],0xA00,(uintptr_t)f->manager[2]);REJECT(f,NG_SKIP);
    vec(f->button[2],0xA08,(uintptr_t)f->action[2],1);REJECT(f,NG_SKIP);
    word(f->button[2],0x31C,0);REJECT(f,NG_SKIP);word(f->button[2],0x31C,2);REJECT(f,NG_SKIP);
    word(f->button[2],0x328,1);REJECT(f,NG_SKIP);word(f->button[2],0x32C,2);REJECT(f,NG_SKIP);
    word(f->expression[2],0xC4,1);REJECT(f,NG_SKIP);word(f->expression[2],0xAC,1);REJECT(f,NG_SKIP);
    word(f->expression[3],0xAC,1);REJECT(f,NG_CLOSE);
    ptr(tooltip_vtable,0x10,fixture_base+0xE75C21u);REJECT(f,NG_ANY);
    ptr(plain_vtable,0x10,fixture_base+0x329F551u);REJECT(f,NG_SKIP);
    /* Najbliższy supplied jest autorytatywny; null/dynamic nie jest omijany. */
    f->record[0][0x30]=2;ptr(f->record[0],0x28,UINTPTR_MAX);REJECT(f,NG_ANY);
    f->record[0][0x30]=3;REJECT(f,NG_ANY);f->record[0][0x3C]=1;REJECT(f,NG_ANY);
    f->record[0][0x30]=1;f->record[0][0x3C]=1;REJECT(f,NG_ANY);
    ptr(f->record[0],0,(uintptr_t)f->foreign);REJECT(f,NG_ANY);
    f->record[0][0x30]=1;f->record[0][0x3C]=1;ptr(f->record[0],0,(uintptr_t)f->foreign);REJECT(f,NG_ANY);
    f->record[0][0x30]=1;f->record[0][0x3C]=1;ptr(f->record[0],0,f->model.address);
    CHECK(ng_button_binding(&f->layout,&f->model,NG_ANY));fixture_init(f);
    ptr(f->record[7],0,0);REJECT(f,NG_SKIP);f->record[7][0x3C]=0;REJECT(f,NG_CLOSE);
    word(f->record[7],0x38,410);REJECT(f,NG_CLOSE);ptr(f->record[7],0,(uintptr_t)f->foreign);REJECT(f,NG_CLOSE);
    ptr(f->record[0],0x28,UINTPTR_MAX);ptr(f->record[7],0x28,UINTPTR_MAX);
    CHECK(ng_button_binding(&f->layout,&f->model,NG_ANY));fixture_init(f);
    memcpy(f->record[0]+64,f->record[0],64);vec(f->data[0],0x90,(uintptr_t)f->record[0],2);REJECT(f,NG_ANY);
    f->data[2][0x101]=0;REJECT(f,NG_SKIP);
    ptr(f->data[0],0xF8,(uintptr_t)f->row[0]);CHECK(ng_button_binding(&f->layout,&f->model,NG_ANY));fixture_init(f);
    ptr(f->data[0],0xF8,(uintptr_t)f->panel);REJECT(f,NG_ANY);
    ptr(f->button[0],0xE8,0);REJECT(f,NG_ANY);ptr(f->panel,0xE8,0);REJECT(f,NG_CLOSE);
    ptr(f->button[2],0xE8,0);CHECK(ng_button_binding(&f->layout,&f->model,NG_SKIP));fixture_init(f);
    unsigned char *physical[6]={f->button[0],f->row[0],f->window,f->panel,f->layer,f->root};
    for(unsigned i=0;i<6;++i) for(unsigned flag=2;flag<=16;flag*=2) if(flag!=4) {
        word(physical[i],0xD8,(int32_t)flag);REJECT(f,NG_ANY);
    }
    ptr(f->window,0,fixture_base+WIDGET_VTABLE_RVA);REJECT(f,NG_ANY);
    ptr(f->panel,0,fixture_base+WINDOW_VTABLE_RVA);REJECT(f,NG_ANY);
    ptr(f->root,0,fixture_base+WINDOW_VTABLE_RVA);REJECT(f,NG_ANY);
    ptr(f->window,0xF0,(uintptr_t)f->layer);REJECT(f,NG_ANY);
    ptr(f->button[0],0xF0,(uintptr_t)f->button[0]);REJECT(f,NG_ANY);
    ptr(f->root,0xF0,(uintptr_t)f->panel);REJECT(f,NG_ANY);
    ptr(f->row[0],0xE0,(uintptr_t)f->window);REJECT(f,NG_ANY);
    f->row_children[0][0]=(uintptr_t)f->foreign;REJECT(f,NG_ANY);
    f->row_children[0][2]=f->row_children[0][0];vec(f->row[0],0xF8,(uintptr_t)f->row_children[0],3);REJECT(f,NG_ANY);
    f->panel_children[0]=(uintptr_t)f->foreign;REJECT(f,NG_CLOSE);
    f->root_children[0]=(uintptr_t)f->foreign;REJECT(f,NG_CLOSE);
    /* Dwie próbki wykrywają podmianę expression/recordu między odczytami. */
    uintptr_t changed;
    memcpy(f->extra_expression,f->expression[3],sizeof(f->extra_expression));changed=(uintptr_t)f->extra_expression;
    change_on_read((uintptr_t)f->callback[3]+0x10,&changed,8,1);REJECT(f,NG_CLOSE);
    memcpy(f->extra_record,f->record[7],sizeof(f->extra_record));changed=(uintptr_t)f->extra_record;
    change_on_read((uintptr_t)f->data[7]+0x90,&changed,8,1);REJECT(f,NG_CLOSE);
    changed=fixture_base+0xF0A0D0u;change_on_read((uintptr_t)f->expression[3]+0x40,&changed,8,1);REJECT(f,NG_CLOSE);
    unsigned char hidden=0;change_on_read((uintptr_t)f->model_bytes+0x121,&hidden,1,1);REJECT(f,NG_CLOSE);
    CHECK(ng_button_binding(&f->layout,&f->model,NG_CLOSE));SecureZeroMemory(&sample,sizeof(sample));
}
int main(void) {
    NgBindingFixture *fixture=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*fixture));CHECK(fixture!=NULL);
    fixture_init(fixture);binding_checks(fixture);literal_checks(fixture);enabled_cache_checks(fixture);stop_change();
    SecureZeroMemory(fixture,sizeof(*fixture));HeapFree(GetProcessHeap(),0,fixture);
    SecureZeroMemory(tooltip_vtable,sizeof(tooltip_vtable));SecureZeroMemory(plain_vtable,sizeof(plain_vtable));
    printf("NEW_GAME_BINDING_SELFTEST checks=%u PASS; synthetic only, no EU5/callbacks/hooks/account/config\n",checks);
    return 0;
}
