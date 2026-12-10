#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../native/tooltip_canvas_state.inc"
static unsigned char context[0x100],widget[0x248],canvas[0x100],table[0x70*2],animations[0x2A8*2];
static unsigned checks,failures,reads;
static int mutate;
static void put(void *p,size_t off,const void *v,size_t bytes) {memcpy((unsigned char *)p+off,v,bytes);}
static void ptr(void *p,size_t off,const void *v) {uintptr_t n=(uintptr_t)v;put(p,off,&n,8);}
static void u32(void *p,size_t off,uint32_t v) {put(p,off,&v,4);}
static int within(uintptr_t at,size_t bytes,const void *p,size_t size) {
    return at>=(uintptr_t)p && at-(uintptr_t)p<=size && bytes<=size-(at-(uintptr_t)p);
}
static int read_sample(void *unused,uintptr_t at,void *out,size_t bytes) {
    (void)unused;++reads;
    if(!within(at,bytes,context,sizeof(context)) && !within(at,bytes,widget,sizeof(widget)) &&
       !within(at,bytes,canvas,sizeof(canvas)) && !within(at,bytes,table,sizeof(table)) &&
       !within(at,bytes,animations,sizeof(animations)))return 0;
    memcpy(out,(const void *)at,bytes);
    if(mutate && at==(uintptr_t)canvas+8) {u32(widget,0xD8,8);mutate=0;}
    return 1;
}
static void setup(void) {
    memset(context,0,sizeof(context));memset(widget,0,sizeof(widget));memset(canvas,0,sizeof(canvas));
    memset(table,0,sizeof(table));memset(animations,0,sizeof(animations));reads=0;mutate=0;
    ptr(widget,0,widget);ptr(widget,0xE0,context);ptr(context,0xC8,canvas);u32(widget,0x244,1);
    ptr(canvas,0x88,table);u32(canvas,0x90,2);u32(canvas,0x94,2);
    ptr(canvas,8,animations);u32(canvas,0x10,2);u32(canvas,0x14,2);
    u32(table,0x70+0x28,0);u32(table,0x70+0x2C,1);
}
#define CHECK(x) do {++checks;if(!(x)){++failures;printf("FAIL line=%u\n",(unsigned)__LINE__);}}while(0)
int main(void) {
    TncState state={0};
    setup();CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_OK);
    CHECK(state.index==1 && state.transition[0]==0 && state.transition[1]==1 && reads<40);
    animations[0x2A0]=1;CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_ANIMATING);
    animations[0x2A0]=0;animations[0x2A8+0x2A1]=1;
    CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_ANIMATING);
    setup();u32(widget,0xD8,8);CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,0,&state)==TNC_OK);
    CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_VISIBILITY);
    setup();ptr(widget,0xE0,canvas);CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_STRUCTURE);
    setup();u32(widget,0x244,2);CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_STRUCTURE);
    setup();u32(widget,0x244,UINT32_MAX);CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_OK);
    setup();ptr(context,0xC8,NULL);CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_OK);
    setup();u32(table,0x70+0x2C,2);CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_STRUCTURE);
    setup();u32(table,0x70+0x28,UINT32_MAX);u32(table,0x70+0x2C,UINT32_MAX);
    CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_OK);
    setup();u32(table,0x70+0x28,UINT32_MAX-1u);CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_STRUCTURE);
    setup();u32(canvas,0x90,1);CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_STRUCTURE);
    setup();u32(canvas,0x94,TNC_VECTOR_LIMIT+1u);CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_STRUCTURE);
    setup();ptr(canvas,0x88,(const void *)(UINTPTR_MAX-4u));CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_STRUCTURE);
    setup();mutate=1;CHECK(tnc_current(read_sample,NULL,(uintptr_t)context,(uintptr_t)widget,1,&state)==TNC_VISIBILITY);
    printf("canvas_state checks=%u failures=%u\n",checks,failures);return failures?1:0;
}
