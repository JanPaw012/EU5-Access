/* Own-process synthetic graph. No WinAPI, game memory, hooks or native calls. */
#include <stdio.h>
#include <stdlib.h>
#include "db67_propagation_metadata.inc"
#define PBASE UINT64_C(0x140000000)
#define PBUTTON UINT64_C(0x220000000)
#define PTEXT UINT64_C(0x220002000)
#define PINNER UINT64_C(0x220004000)
#define PCONTEXT UINT64_C(0x220006000)
#define PCHILDREN UINT64_C(0x220008000)
#define PPRIVATE UINT64_C(0x330000000)
#define PANCESTOR(i) (UINT64_C(0x220010000)+(uintptr_t)(i)*0x2000u)
typedef struct PCell {uintptr_t at;size_t size;unsigned char bytes[16];} PCell;
typedef struct PFixture {
    PCell cells[96];unsigned count,reads,unexpected,private_reads,fail_at,mutate_at,mutate_cell;
    Db67NativeReadOps ops;Db67PropagationTarget target;
} PFixture;
static unsigned checks;
#define PCHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line=%u %s\n",(unsigned)__LINE__,#x);exit(1);}}while(0)
static int pzero(const void *p,size_t n){const unsigned char *b=p;for(size_t i=0;i<n;++i)if(b[i])return 0;return 1;}
static unsigned pcell(PFixture *f,uintptr_t at,const void *value,size_t n){
    PCHECK(n && n<=16);
    for(unsigned i=0;i<f->count;++i)if(f->cells[i].at==at && f->cells[i].size==n){memcpy(f->cells[i].bytes,value,n);return i;}
    PCHECK(f->count<96);unsigned i=f->count++;f->cells[i].at=at;f->cells[i].size=n;memcpy(f->cells[i].bytes,value,n);return i;
}
static unsigned pscalar(PFixture *f,uintptr_t at,uint64_t value,size_t n){return pcell(f,at,&value,n);}
static unsigned pvector(PFixture *f,uintptr_t at,uintptr_t p,int32_t cap,int32_t count){
    unsigned char b[16];memcpy(b,&p,8);memcpy(b+8,&cap,4);memcpy(b+12,&count,4);return pcell(f,at,b,16);
}
static int pread(void *opaque,uintptr_t at,void *out,size_t n){
    PFixture *f=opaque;++f->reads;
    if(at>=PPRIVATE && at<PPRIVATE+0x10000u){++f->private_reads;return 0;}
    if(f->reads==f->mutate_at)f->cells[f->mutate_cell].bytes[0]^=1;
    if(f->reads==f->fail_at){memset(out,0xEE,n);return 0;}
    for(unsigned i=0;i<f->count;++i)if(f->cells[i].at==at && f->cells[i].size==n){memcpy(out,f->cells[i].bytes,n);return 1;}
    ++f->unexpected;return 0;
}
static void pnode(PFixture *f,uintptr_t at,uintptr_t type,uintptr_t parent){
    pscalar(f,at,PBASE+type,8);pscalar(f,at+0xE0,PCONTEXT,8);pscalar(f,at+0xF0,parent,8);
}
static void pinit(PFixture *f,unsigned id){
    memset(f,0,sizeof(*f));f->ops=(Db67NativeReadOps){f,pread};
    f->target=(Db67PropagationTarget){.image_base=PBASE,.button=PBUTTON,.textbox=PTEXT,.context=PCONTEXT,.entry_id=id};
    static const uintptr_t menu[7]={0xCCF6618u,0xCCF6618u,0xCCF6618u,0xCCF4A68u,0xCCF4A68u,0xCECD488u,0xCECD488u};
    static const uintptr_t back[7]={0xCCF5D18u,0xCCF6618u,0xCCF4A68u,0xCCF4A68u,0xCCF4A68u,0xCECD488u,0xCECD488u};
    const uintptr_t *types=id==8?menu:back;
    for(unsigned i=0;i<7;++i){f->target.ancestors[i]=PANCESTOR(i);pnode(f,PANCESTOR(i),types[i],i==6?0:PANCESTOR(i+1));}
    pscalar(f,PCONTEXT+0xD8,PANCESTOR(6),8);pnode(f,PBUTTON,DB67_NATIVE_BUTTON_VTABLE_RVA,PANCESTOR(0));
    pnode(f,PTEXT,0xCCF8A08u,PBUTTON);pvector(f,PTEXT+0xF8,PPRIVATE,0,0);
    pvector(f,PBUTTON+0xF8,PCHILDREN,id==8?1:2,id==8?1:2);pscalar(f,PCHILDREN,PTEXT,8);
    pscalar(f,PBASE+DB67_NATIVE_BUTTON_VTABLE_RVA+0x240,PBASE+DB67_NATIVE_BUTTON_PROPAGATE_RVA,8);
    pscalar(f,PBUTTON+0x8F0,33,1);pscalar(f,PBUTTON+0x8F8,1,1);pscalar(f,PBUTTON+0x8F9,0,1);
    if(id==16){f->target.inner=PINNER;pnode(f,PINNER,DB67_NATIVE_BUTTON_VTABLE_RVA,PBUTTON);
        pvector(f,PINNER+0xF8,PPRIVATE,0,0);pscalar(f,PCHILDREN+8,PINNER,8);
        pscalar(f,PINNER+0x8F0,1,1);pscalar(f,PINNER+0x8F8,1,1);pscalar(f,PINNER+0x8F9,1,1);}
}
static unsigned prun(PFixture *f,Db67PropagationMetadata *out){
    memset(out,0xA5,sizeof(*out));unsigned reason=db67_propagation_check(&f->ops,&f->target,out);
    PCHECK(!f->unexpected && !f->private_reads);PCHECK(f->reads<=3u*DB67_PROPAGATION_RANGES);
    if(reason)PCHECK(pzero(out,sizeof(*out)));
    return reason;
}
int main(void){
    static PFixture f;Db67PropagationMetadata out;
    pinit(&f,8);PCHECK(prun(&f,&out)==0);unsigned menu_reads=f.reads;
    PCHECK(menu_reads%3u==0 && out.direct_child_count==1 && out.outer_state.propagate8f8==1 && !out.inner.address);
    pinit(&f,16);PCHECK(prun(&f,&out)==0);unsigned back_reads=f.reads;
    PCHECK(back_reads%3u==0 && out.direct_child_count==2 && out.inner_state.receive8f9==1 && out.inner.count==0);
    pinit(&f,16);pscalar(&f,PCHILDREN,PINNER,8);pscalar(&f,PCHILDREN+8,PTEXT,8);PCHECK(prun(&f,&out)==0);
    /* Observed flags are metadata, not a blanket ban on propagation. */
    for(unsigned value=0;value<3;++value){pinit(&f,16);pscalar(&f,PINNER+0x8F8,value,1);pscalar(&f,PINNER+0x8F9,value,1);
        PCHECK(prun(&f,&out)==0 && out.inner_state.propagate8f8==value && out.inner_state.receive8f9==value);}
    pinit(&f,8);f.target.entry_id=7;PCHECK(prun(&f,&out)==DB67_PROPAGATION_ARGUMENT && !f.reads);
    pinit(&f,8);f.target.inner=PINNER;PCHECK(prun(&f,&out)==DB67_PROPAGATION_ARGUMENT && !f.reads);
    pinit(&f,16);f.target.inner=0;PCHECK(prun(&f,&out)==DB67_PROPAGATION_ARGUMENT && !f.reads);
    pinit(&f,8);f.target.ancestors[6]=PANCESTOR(0);PCHECK(prun(&f,&out)==DB67_PROPAGATION_ARGUMENT && !f.reads);
    pinit(&f,8);pscalar(&f,PCONTEXT+0xD8,PANCESTOR(5),8);PCHECK(prun(&f,&out)==DB67_PROPAGATION_IDENTITY);
    pinit(&f,8);pscalar(&f,PANCESTOR(0),PBASE+DB67_NATIVE_BUTTON_VTABLE_RVA,8);PCHECK(prun(&f,&out)==DB67_PROPAGATION_IDENTITY);
    pinit(&f,8);pscalar(&f,PANCESTOR(6)+0xF0,PANCESTOR(0),8);PCHECK(prun(&f,&out)==DB67_PROPAGATION_IDENTITY);
    pinit(&f,16);pscalar(&f,PINNER+0xE0,PCONTEXT+8,8);PCHECK(prun(&f,&out)==DB67_PROPAGATION_IDENTITY);
    pinit(&f,16);pscalar(&f,PINNER+0xF0,PTEXT,8);PCHECK(prun(&f,&out)==DB67_PROPAGATION_IDENTITY);
    pinit(&f,16);pscalar(&f,PINNER,PBASE+0xCCF8A08u,8);PCHECK(prun(&f,&out)==DB67_PROPAGATION_IDENTITY);
    pinit(&f,16);pscalar(&f,PBASE+DB67_NATIVE_BUTTON_VTABLE_RVA+0x240,PBASE+0x1000u,8);PCHECK(prun(&f,&out)==DB67_PROPAGATION_IDENTITY);
    pinit(&f,8);pvector(&f,PBUTTON+0xF8,PPRIVATE,3,3);PCHECK(prun(&f,&out)==DB67_PROPAGATION_SHAPE);
    pinit(&f,8);pvector(&f,PTEXT+0xF8,PPRIVATE,1,1);PCHECK(prun(&f,&out)==DB67_PROPAGATION_SHAPE);
    pinit(&f,16);pvector(&f,PINNER+0xF8,PPRIVATE,1,1);PCHECK(prun(&f,&out)==DB67_PROPAGATION_SHAPE);
    pinit(&f,16);pscalar(&f,PCHILDREN+8,PTEXT,8);PCHECK(prun(&f,&out)==DB67_PROPAGATION_SHAPE);
    pinit(&f,16);pscalar(&f,PCHILDREN+8,PPRIVATE,8);PCHECK(prun(&f,&out)==DB67_PROPAGATION_SHAPE);
    pinit(&f,16);pvector(&f,PBUTTON+0xF8,PCHILDREN,1,2);PCHECK(prun(&f,&out)==DB67_PROPAGATION_SHAPE);
    /* Every bounded read can fail, including partial garbage and both finals. */
    for(unsigned i=1;i<=back_reads;++i){pinit(&f,16);f.fail_at=i;PCHECK(prun(&f,&out)==DB67_PROPAGATION_UNREADABLE);}
    const uintptr_t changes[]={PCHILDREN+8,PINNER+0xF0,PINNER+0x8F9,PANCESTOR(0),PBUTTON+0x8F8};
    const size_t sizes[]={8,8,1,8,1};
    const uint64_t original[]={PINNER,PBUTTON,1,PBASE+0xCCF5D18u,1};
    for(unsigned i=0;i<sizeof(changes)/sizeof(changes[0]);++i){
        for(unsigned pass=1;pass<=2;++pass){pinit(&f,16);f.mutate_cell=pscalar(&f,changes[i],original[i],sizes[i]);
            f.mutate_at=pass*(back_reads/3u)+1u;PCHECK(prun(&f,&out)==DB67_PROPAGATION_CHANGED);}
    }
    printf("PASS db67_propagation_metadata checks=%u menu_reads=%u back_reads=%u game_calls=0 private_payload_reads=0 game_start=0 installed=0\n",checks,menu_reads,back_reads);
    return 0;
}