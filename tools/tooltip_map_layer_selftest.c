/* Production types/comparator and real own-process RPM. No game, dispatch,
 * native builder or synthetic input. The only seam injects a dependency race. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
static uintptr_t race_at;
static unsigned race_reads;
static BOOL fixture_rpm(HANDLE h,LPCVOID at,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if((uintptr_t)at==race_at && ++race_reads==2u) {
        uintptr_t changed=0;memcpy((void *)race_at,&changed,8);
    }
    return ReadProcessMemory(h,at,out,bytes,got);
}
#define ReadProcessMemory fixture_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "../native/eu5access_inprocess.c"
#include "../native/map_controller.inc"
#include "../native/tooltip_engine.inc"
#include "../native/tooltip_map_layer.inc"
#undef ReadProcessMemory
static unsigned count,failures;
#define CHECK(x) do{++count;if(!(x)){++failures;printf("FAIL line=%u\n",__LINE__);}}while(0)
typedef struct LayerFixture {
    MapDocument saved,current;
    unsigned char context[0x300],manager[0xA0],callback[0x50],functor[16];
    unsigned char text[0x400],prefab[0x300],wrapper[0x30],foreign[0x300],second_wrapper[0x30];
    uintptr_t layer[4];
} LayerFixture;
static LayerFixture fixture;
static void pointer(void *out,unsigned offset,uintptr_t value){memcpy((unsigned char *)out+offset,&value,8);}
static void number(void *out,unsigned offset,uint32_t value){memcpy((unsigned char *)out+offset,&value,4);}
static void setup(void) {
    LayerFixture *f=&fixture;uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    ZeroMemory(f,sizeof(*f));ZeroMemory(tte_cache_pool,sizeof(tte_cache_pool));race_at=0;race_reads=0;
    f->saved.loaded=TRUE;f->saved.count=MP_ITEM_COUNT;
    f->saved.layout.proof.context=(uintptr_t)f->context;f->saved.layout.proof.layer=(uintptr_t)f->layer;
    f->saved.layout.proof.owner=42u;f->saved.vars.model=43u;
    f->saved.layout.proof.layer_children.array=(uintptr_t)f->layer;
    f->saved.layout.proof.layer_children.count=2u;
    f->saved.layout.proof.layer_children.child[0]=41u;f->saved.layout.proof.layer_children.child[1]=42u;
    f->current=f->saved;f->current.layout.proof.layer_children.count=3u;
    f->current.layout.proof.layer_children.child[2]=(uintptr_t)f->prefab;
    pointer(f->context,0x260,(uintptr_t)f->callback);number(f->context,0x268,1u);number(f->context,0x26C,1u);
    pointer(f->callback,0,(uintptr_t)f->manager);pointer(f->callback,0x40,(uintptr_t)f->functor);
    pointer(f->manager,0,base+TTE_VT_EU5_MANAGER);
    pointer(f->functor,0,base+TTE_VT_NESTED_FUNCTOR);pointer(f->functor,8,(uintptr_t)f->manager);
    pointer(f->prefab,0,base+0x656D6E8u);pointer(f->prefab,0xE0,(uintptr_t)f->context);
    pointer(f->prefab,0xF0,(uintptr_t)f->layer);number(f->prefab,0xD8,0x4018u);
    pointer(f->text,0,base+TEXT_VTABLE_RVA);pointer(f->text,0xE0,(uintptr_t)f->context);
    pointer(f->wrapper,0,base+TTE_VT_TYPED_WRAPPER);pointer(f->wrapper,0x28,(uintptr_t)f->prefab);
    TteCachePool *p=&tte_cache_pool[1];p->context=(uintptr_t)f->context;p->manager=(uintptr_t)f->manager;p->serial=1;
    p->vector=(TteVector){(uintptr_t)p->row,TTE_CACHE_LIMIT,1u,base+TTE_RVA_ALLOCATOR};
    p->row[0][0]=(uintptr_t)f->text;p->row[0][1]=(uintptr_t)f->wrapper;p->quarantined=TRUE;
}
static BOOL compatible(void) {
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    /* Production obtains current through mp_snapshot in this scope. Even an
     * unchanged graph therefore has live dependencies to finalize. */
    BOOL loaded=FALSE;
    BOOL result=read_exact((uintptr_t)&fixture.current.loaded,&loaded,sizeof(loaded)) && loaded &&
        ttm_map_document_compatible(&fixture.saved,&fixture.current);
    return rds_finish(scope,result);
}
int main(void) {
    setup();MapDocument original=fixture.saved;CHECK(compatible());CHECK(!memcmp(&fixture.saved,&original,sizeof(original)));
    CHECK(tte_cache_pool[1].quarantined); /* Source proof never settles native ownership. */
    setup();fixture.current=fixture.saved;CHECK(compatible());
    setup();fixture.current.layout.proof.layer_children.array+=128u;CHECK(compatible()); /* Native reallocation, same prefix. */
    setup();number(fixture.prefab,0xD8,0x4000u);CHECK(compatible()); /* Provider still owes Show/canvas proof. */
    for(unsigned bad=0;bad<29u;++bad) {
        setup();TteCachePool *p=&tte_cache_pool[1];NgLobbyChildren *c=&fixture.current.layout.proof.layer_children;
        switch(bad) {
            case 0:fixture.saved.loaded=FALSE;break;
            case 1:fixture.current.loaded=FALSE;break;
            case 2:fixture.current.count=0;break;
            case 3:fixture.current.vars.model++;break;
            case 4:fixture.current.layout.proof.owner++;break;
            case 5:fixture.current.layout.proof.modal_count++;break;
            case 6:fixture.current.layout.proof.root_table[7]++;break;
            case 7:fixture.current.layout.path[0].address++;break;
            case 8:fixture.current.layout.proof.root_children.count++;break;
            case 9:c->child[0]++;break;
            case 10:{uintptr_t tmp=c->child[0];c->child[0]=c->child[1];c->child[1]=tmp;break;}
            case 11:c->count=1;break;
            case 12:c->count=NG_LOBBY_CHILD_LIMIT+1u;break;
            case 13:c->child[2]=(uintptr_t)fixture.foreign;break;
            case 14:c->child[2]=c->child[0];break;
            case 15:fixture.current.layout.proof.context++;break;
            case 16:pointer(fixture.prefab,0xF0,0);break;
            case 17:pointer(fixture.prefab,0xE0,0);break;
            case 18:p->context++;break;
            case 19:p->manager++;break;
            case 20:p->serial=0;break;
            case 21:p->vector.array++;break;
            case 22:p->vector.count=TTE_CACHE_LIMIT+1u;break;
            case 23:p->vector.capacity--;break;
            case 24:p->vector.allocator++;break;
            case 25:pointer(fixture.wrapper,0,0);break;
            case 26:pointer(fixture.wrapper,0x28,0);break;
            case 27:pointer(fixture.text,0,0);break;
            case 28:pointer(fixture.text,0xE0,0);break;
        }
        CHECK(!compatible());CHECK(tte_cache_pool[1].quarantined);
    }
    setup();tte_cache_pool[1].vector.count=2u;memcpy(tte_cache_pool[1].row[1],tte_cache_pool[1].row[0],16);CHECK(!compatible());
    setup();memcpy(fixture.foreign,fixture.prefab,sizeof(fixture.prefab));
    memcpy(fixture.second_wrapper,fixture.wrapper,sizeof(fixture.wrapper));pointer(fixture.second_wrapper,0x28,(uintptr_t)fixture.foreign);
    TteCachePool *second=&tte_cache_pool[2];*second=tte_cache_pool[1];second->vector.array=(uintptr_t)second->row;
    second->row[0][1]=(uintptr_t)fixture.second_wrapper;
    fixture.current.layout.proof.layer_children.count=4u;fixture.current.layout.proof.layer_children.child[3]=(uintptr_t)fixture.foreign;
    CHECK(compatible());pointer(fixture.foreign,0xE0,0);CHECK(!compatible());
    setup();race_at=(uintptr_t)fixture.wrapper+0x28u;CHECK(!compatible());CHECK(rds_last.reason==6u);
    setup();RdsScope *scope=rds_begin();CHECK(scope!=NULL);CHECK(ttm_map_document_compatible(&fixture.saved,&fixture.current));
    fixture.current.layout.proof.layer_children.child[2]=(uintptr_t)fixture.foreign;CHECK(!rds_finish(scope,FALSE));
    printf("TOOLTIP_MAP_LAYER_SELFTEST checks=%u failures=%u native_calls=0\n",count,failures);return failures?1:0;
}
