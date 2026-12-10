#include <stdio.h>
#include <stdlib.h>
#include "db67_tester_dispatch.inc"
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line=%u %s\n",(unsigned)__LINE__,#x);exit(1);}}while(0)
typedef struct Fixture {unsigned current,state,pick,call,fail_current,fail_state;int pick_ok,call_ok;char trace[16];unsigned n;} Fixture;
static int current(void *p){Fixture *f=p;f->trace[f->n++]='C';return ++f->current!=f->fail_current;}
static int state(void *p){Fixture *f=p;f->trace[f->n++]='S';return ++f->state!=f->fail_state;}
static int pick(void *p){Fixture *f=p;f->trace[f->n++]='P';++f->pick;return f->pick_ok;}
static int call(void *p){Fixture *f=p;f->trace[f->n++]='A';++f->call;return f->call_ok;}
typedef struct Surfaces {unsigned calls,current,fail_current,fail_pick;uintptr_t hit[3];} Surfaces;
static int surface_current(void *p){Surfaces *s=p;return ++s->current!=s->fail_current;}
static int surface_pick(void *p,unsigned id,uintptr_t *hit){Surfaces *s=p;++s->calls;*hit=s->hit[id];return s->calls!=s->fail_pick;}
int main(void){
    Fixture f={.pick_ok=1,.call_ok=1};S67TesterDispatchOps ops={&f,current,state,pick,call};
    S67TesterDispatchResult r=s67t_dispatch(&ops);CHECK(r.called && r.returned && f.call==1 && f.state==2 && f.pick==1 && f.current==4);
    CHECK(f.trace[0]=='C' && f.trace[1]=='S' && f.trace[3]=='P' && f.trace[5]=='S' && f.trace[7]=='A');
    for(unsigned i=1;i<=4;++i){f=(Fixture){.pick_ok=1,.call_ok=1,.fail_current=i};r=s67t_dispatch(&ops);CHECK(!r.called && !r.returned && !f.call);}
    for(unsigned i=1;i<=2;++i){f=(Fixture){.pick_ok=1,.call_ok=1,.fail_state=i};r=s67t_dispatch(&ops);CHECK(!r.called && !r.returned && !f.call);}
    f=(Fixture){.call_ok=1};r=s67t_dispatch(&ops);CHECK(!r.called && !r.returned && !f.call && f.pick==1);
    f=(Fixture){.pick_ok=1};r=s67t_dispatch(&ops);CHECK(r.called && !r.returned && f.call==1); /* callback failure never retries */
    for(unsigned i=0;i<4;++i){S67TesterDispatchOps broken=ops;
        if(i==0)broken.current=NULL;if(i==1)broken.state=NULL;if(i==2)broken.pick=NULL;if(i==3)broken.call=NULL;
        r=s67t_dispatch(&broken);CHECK(!r.called && !r.returned && f.call==1);
    }
    r=s67t_dispatch(NULL);CHECK(!r.called && !r.returned);
    Surfaces surface={.hit={0,0,0x1234}};S67TesterSurfaceOps surfaces={&surface,0x1234,surface_current,surface_pick};
    CHECK(s67t_surfaces_check(&surfaces) && surface.calls==3 && surface.current==6);
    surface=(Surfaces){.hit={0x7777,0,0x1234}};CHECK(!s67t_surfaces_check(&surfaces) && surface.calls==1);
    surface=(Surfaces){.hit={0,0x7777,0x1234}};CHECK(!s67t_surfaces_check(&surfaces) && surface.calls==2);
    surface=(Surfaces){.hit={0,0,0x7777}};CHECK(!s67t_surfaces_check(&surfaces) && surface.calls==3);
    for(unsigned i=1;i<=6;++i){surface=(Surfaces){.hit={0,0,0x1234},.fail_current=i};CHECK(!s67t_surfaces_check(&surfaces));}
    for(unsigned i=1;i<=3;++i){surface=(Surfaces){.hit={0,0,0x1234},.fail_pick=i};CHECK(!s67t_surfaces_check(&surfaces) && surface.calls==i);}
    CHECK(!s67t_surfaces_check(NULL));surfaces.button=0;CHECK(!s67t_surfaces_check(&surfaces));
    printf("PASS db67_tester_dispatch checks=%u game_calls=0 game_start=0 hooks=0 input=0\n",checks);return 0;
}
