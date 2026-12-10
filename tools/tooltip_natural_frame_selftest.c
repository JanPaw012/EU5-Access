#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../native/read_dependency_scope.inc"
#include "../native/tooltip_natural_frame.inc"

/* Own-process synthetic metadata only. No game process, native registration,
 * input, expression evaluator, Show or Hide is invoked by this fixture. */
typedef struct Fixture {
    unsigned char context[0x500],owner[0x90],source[0x300];
    unsigned char widget[6][0x300],supply[6][0x108];
    unsigned char entries[2][3][0x48],functor[2][24],foreign[24],vtable[24];
    uintptr_t children[3][4],cache,invoke;
    TnfSemantic semantic[6];
    unsigned canvas[6],semantic_reads[6],notifications,metadata_reads,identity_reads;
    unsigned once_calls,once_samples,once_phase,once_depth,identity_requests,memo_hits;
    TnfResult semantic_failure;
    BOOL once_fail,memo_enabled,memo_ready,many_identity;
    uintptr_t fail_at;unsigned fail_hit,fail_on_hit,replace_word;uint32_t replacement;
    uint32_t thread;
    TnfOrigin origin;TnfRoute route;
} Fixture;
static Fixture f;
static TnfObserver observer;
static TnfProof proof;
static TnfProof superseded_proof;
static TnfFrame hidden_frame;
static unsigned char wide_entries[2][2601][0x48];
static unsigned char grown_entries[2][4][0x48];
static unsigned char pressure_entries[2][5001][0x48];
static uint64_t pressure_source[4000];
static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;printf("FAIL line=%u\n",(unsigned)__LINE__);}} while(0)
static void put8(void *b,size_t o,unsigned char v) {memcpy((unsigned char *)b+o,&v,1);}
static void put16(void *b,size_t o,uint16_t v) {memcpy((unsigned char *)b+o,&v,2);}
static void put32(void *b,size_t o,uint32_t v) {memcpy((unsigned char *)b+o,&v,4);}
static void put64(void *b,size_t o,uintptr_t v) {memcpy((unsigned char *)b+o,&v,8);}
static uintptr_t get64(const void *b,size_t o) {uintptr_t v=0;memcpy(&v,(const unsigned char *)b+o,8);return v;}
static int read_metadata(void *opaque,uintptr_t at,void *out,size_t n) {
    Fixture *s=opaque;SIZE_T got=0;++s->metadata_reads;
    if(s->fail_on_hit && at==s->fail_at && ++s->fail_hit==s->fail_on_hit) {
        if(s->replace_word && n==4u){memcpy(out,&s->replacement,4u);return 1;}
        return 0;
    }
    if(rds_current)return rds_read(at,out,n);
    return ReadProcessMemory(GetCurrentProcess(),(const void *)at,out,n,&got) && got==n;
}
static int read_ids_metadata(void *opaque,uintptr_t at,unsigned count,uint64_t *out) {
    (void)opaque;return rds_read_u64_stride(at,0x48u,count,out);
}
static uint32_t thread_metadata(void *opaque) {return ((Fixture *)opaque)->thread;}
static void post_metadata(void *opaque) {++((Fixture *)opaque)->notifications;}
static int identity_metadata(void *opaque,const TnfOrigin *origin) {
    Fixture *s=opaque;
    ++s->identity_requests;
    if(s->memo_enabled && s->once_depth && s->memo_ready) {
        ++s->memo_hits;
        return tnf_origin_same(origin,&s->origin) && s->cache==origin->prefab;
    }
    ++s->identity_reads;
    BOOL okay=tnf_origin_same(origin,&s->origin) && s->cache==origin->prefab &&
        get64(s->source,0xE0)==origin->context && origin->cache_key==(uintptr_t)&s->cache;
    if(okay && s->memo_enabled && s->once_depth)s->memo_ready=TRUE;
    return okay;
}
static int node_index(Fixture *s,uintptr_t widget) {
    for(unsigned i=0;i<6u;++i)if(widget==(uintptr_t)s->widget[i])return (int)i;
    return -1;
}
static int semantic_metadata(void *opaque,uintptr_t widget,uintptr_t vt,int boundary,TnfSemantic *out) {
    Fixture *s=opaque;int index=node_index(s,widget);
    if(index<0 || vt!=(uintptr_t)s->vtable)return 0;
    ++s->semantic_reads[index];
    if(s->semantic_failure)return -((int)s->semantic_failure+1);
    if(s->many_identity)for(unsigned i=0;i<32u;++i)if(!identity_metadata(s,&s->origin))return 0;
    if(index==4)return 0; /* Private descendant behind the first hidden frontier. */
    *out=s->semantic[index];
    if(boundary){out->content=0;out->captured=0;out->section=0;}
    return 1;
}
static int canvas_metadata(void *opaque,uintptr_t context,uintptr_t widget,int visible) {
    Fixture *s=opaque;int index=node_index(s,widget);(void)visible;
    return context==(uintptr_t)s->context && index>=0 && !s->canvas[index];
}
static unsigned char *list(unsigned kind) {return f.owner+(kind?0x48u:0u);}
static void iteration(unsigned kind,uint32_t cursor,uint32_t end) {
    put32(list(kind),0x18,cursor);put32(list(kind),0x1C,end);
}
static void setup(void) {
    memset(&f,0,sizeof(f));memset(&proof,0,sizeof(proof));memset(&hidden_frame,0,sizeof(hidden_frame));
    f.thread=77;f.invoke=(uintptr_t)&f.invoke;
    f.origin.source=(uintptr_t)f.source;f.origin.context=(uintptr_t)f.context;
    f.origin.prefab=(uintptr_t)f.widget[1];f.origin.cache_key=(uintptr_t)&f.cache;
    f.origin.serial=19;f.origin.generation=31;f.origin.hwnd_thread=f.thread;f.cache=f.origin.prefab;
    f.route.wrapper_vtable=(uintptr_t)f.vtable;f.route.invoke=f.invoke;
    put64(f.vtable,0x10,f.invoke);put64(f.source,0xE0,(uintptr_t)f.context);
    put64(f.context,0x430,(uintptr_t)f.owner);put64(f.context,0xD8,(uintptr_t)f.widget[0]);
    for(unsigned i=0;i<6u;++i) {
        put64(f.widget[i],0,(uintptr_t)f.vtable);put64(f.widget[i],0xE0,(uintptr_t)f.context);
        put64(f.widget[i],0xE8,(uintptr_t)f.supply[i]);put32(f.widget[i],0xD8,0x4000u);
        put32(f.widget[i],0x110,0x3F800000u);put32(f.widget[i],0x114,0x3F800000u);
        f.semantic[i].model=10u+i;f.semantic[i].condition=20u+i;
        f.semantic[i].content=30u+i;f.semantic[i].captured=40u+i;f.semantic[i].section=50u+i;
    }
    f.children[0][0]=(uintptr_t)f.widget[1];f.children[1][0]=(uintptr_t)f.widget[2];
    f.children[1][1]=(uintptr_t)f.widget[3];f.children[2][0]=(uintptr_t)f.widget[4];
    put64(f.widget[0],0xF8,(uintptr_t)f.children[0]);put32(f.widget[0],0x100,4);put32(f.widget[0],0x104,1);
    put64(f.widget[1],0xF0,(uintptr_t)f.widget[0]);put64(f.widget[1],0xF8,(uintptr_t)f.children[1]);
    put32(f.widget[1],0x100,4);put32(f.widget[1],0x104,2);
    put64(f.widget[2],0xF0,(uintptr_t)f.widget[1]);put64(f.widget[3],0xF0,(uintptr_t)f.widget[1]);
    put64(f.widget[3],0xF8,(uintptr_t)f.children[2]);put32(f.widget[3],0x100,4);put32(f.widget[3],0x104,1);
    put64(f.widget[4],0xF0,(uintptr_t)f.widget[3]);put32(f.widget[3],0xD8,0x4018u);put32(f.widget[4],0xD8,0x4018u);
    put64(f.widget[5],0xF0,(uintptr_t)f.widget[1]);
    TnfOps ops={read_metadata,thread_metadata,identity_metadata,semantic_metadata,canvas_metadata,&f,post_metadata,NULL,NULL};
    tnf_initialize(&observer,&ops);
    for(unsigned i=0;i<2u;++i) {
        put64(list(i),0,(uintptr_t)f.entries[i]);put32(list(i),8,3);put32(list(i),0xC,1);
        put64(f.entries[i][0],0,100u+i);put64(f.entries[i][0],0x40,(uintptr_t)f.functor[i]);
        put64(f.functor[i],0,(uintptr_t)f.vtable);put64(f.functor[i],8,tnf_function(i));
        put64(f.functor[i],0x10,(uintptr_t)&observer.callback[i]);
    }
    put64(f.foreign,0,(uintptr_t)f.vtable);
}
static TnfResult arm(void) {
    return tnf_arm(&observer,&f.origin,&f.route,100,(uintptr_t)f.entries[0][0],101,(uintptr_t)f.entries[1][0]);
}
static void pre(uint16_t frame) {
    put16(f.context,0x4C4,frame);put8(f.context,0x168,8);iteration(0,0,1);
    tnf_pre_callback(&observer.callback[0]);iteration(0,0,0);
}
static void visited(uint16_t frame) {
    for(unsigned i=0;i<6u;++i){put16(f.widget[i],0x2C4,frame);put16(f.widget[i],0x2C6,frame);}
}
static void post(void) {
    iteration(1,0,1);tnf_post_callback(&observer.callback[1]);iteration(1,0,0);put8(f.context,0x168,0);
}
static void pair(uint16_t frame) {pre(frame);visited(frame);post();}
static void pair_at(uint16_t frame,uint32_t pi,uint32_t pc,uint32_t qi,uint32_t qc) {
    put16(f.context,0x4C4,frame);put8(f.context,0x168,8);iteration(0,pi,pc);
    tnf_pre_callback(&observer.callback[0]);iteration(0,0,0);visited(frame);
    iteration(1,qi,qc);tnf_post_callback(&observer.callback[1]);iteration(1,0,0);put8(f.context,0x168,0);
}
static void ready(void) {pair(10);pair(11);}
static void hide_metadata(void) {
    put32(f.widget[1],0xD8,0x4018u);put32(f.widget[2],0xD8,0x4008u);
}
static void snapshot_diagnostics(void) {
    setup();CHECK(observer.snapshot_stage==TNF_SNAPSHOT_NONE && !observer.snapshot_list_failure.reason);
    CHECK(tnf_snapshot(&observer,NULL)==TNF_INPUT && observer.snapshot_stage==TNF_SNAPSHOT_INPUT);
    InterlockedExchange(&observer.lock,1);unsigned reads=f.metadata_reads;
    CHECK(tnf_snapshot(&observer,&proof)==TNF_BUSY && observer.snapshot_stage==TNF_SNAPSHOT_LOCK &&
        f.metadata_reads==reads);InterlockedExchange(&observer.lock,0);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_INACTIVE && observer.snapshot_stage==TNF_SNAPSHOT_ACTIVE);
    CHECK(arm()==TNF_OK);f.thread=78;reads=f.metadata_reads;
    CHECK(tnf_snapshot(&observer,&proof)==TNF_THREAD && observer.snapshot_stage==TNF_SNAPSHOT_THREAD &&
        f.metadata_reads==reads);f.thread=77;
    CHECK(tnf_snapshot(&observer,&proof)==TNF_WAIT && observer.snapshot_stage==TNF_SNAPSHOT_READY);
    ready();CHECK(tnf_snapshot(&observer,&proof)==TNF_OK && observer.snapshot_stage==TNF_SNAPSHOT_COMPLETE);
    pair(12);CHECK(observer.snapshot_stage==TNF_SNAPSHOT_COMPLETE); /* Callbacks leave it alone. */
    put32(list(1),8,2);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED && observer.snapshot_stage==TNF_SNAPSHOT_LISTS_BEFORE &&
        observer.snapshot_list_failure.kind==2u && observer.snapshot_list_failure.reason==TNF_LIST_BASELINE &&
        observer.snapshot_list_failure.mask==4u);
    /* Callback failures and a later consumer failure cannot replace the
     * first consumer diagnostic, even though last_reason remains mutable. */
    put32(list(0),0x30,1u);pre(13);
    CHECK(observer.last_reason==TNF_LIST_CHANGED && observer.snapshot_list_failure.kind==2u &&
        observer.snapshot_list_failure.reason==TNF_LIST_BASELINE && observer.snapshot_list_failure.mask==4u);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED &&
        observer.snapshot_list_failure.kind==2u && observer.snapshot_list_failure.reason==TNF_LIST_BASELINE);
    CHECK(tnf_disarm(&observer)==TNF_OK && observer.last_reason==TNF_INACTIVE &&
        observer.snapshot_stage==TNF_SNAPSHOT_LISTS_BEFORE && observer.snapshot_list_failure.kind==2u &&
        observer.snapshot_list_failure.reason==TNF_LIST_BASELINE && observer.snapshot_list_failure.mask==4u);
    setup();CHECK(arm()==TNF_OK);ready();put32(f.widget[1],0x100,0);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_STRUCTURE && observer.snapshot_stage==TNF_SNAPSHOT_CAPTURE &&
        !proof.epoch && !proof.frame.node_count);
}
static void list_failure_diagnostics(void) {
    /* Every injected read failure stops at an existing native read. The
     * diagnostic and legacy APIs must perform the same number of reads. */
    for(unsigned kind=0u;kind<2u;++kind)for(unsigned test=0u;test<27u;++test) {
        setup();CHECK(arm()==TNF_OK);TnfList sampled={0};TnfListFailure failure={0};
        unsigned char *head=list(kind),*entry=f.entries[kind][0],*fn=f.functor[kind];
        const uintptr_t address[27]={
            (uintptr_t)f.context+0x430u,(uintptr_t)head,(uintptr_t)head+8u,(uintptr_t)head+0xCu,
            (uintptr_t)head+0x18u,(uintptr_t)head+0x1Cu,(uintptr_t)head+0x30u,
            (uintptr_t)entry,(uintptr_t)entry+0x40u,(uintptr_t)entry,(uintptr_t)entry+0x40u,
            (uintptr_t)fn,(uintptr_t)f.vtable+0x10u,(uintptr_t)entry,(uintptr_t)entry+0x40u,
            (uintptr_t)fn,(uintptr_t)f.vtable+0x10u,(uintptr_t)fn,(uintptr_t)f.vtable+0x10u,
            (uintptr_t)fn+8u,(uintptr_t)fn+0x10u,(uintptr_t)head,(uintptr_t)head+8u,
            (uintptr_t)head+0xCu,(uintptr_t)head+0x18u,(uintptr_t)head+0x1Cu,(uintptr_t)head+0x30u};
        static const unsigned hit[27]={1,1,1,1,1,1,1,1,1,2,2,1,1,3,3,2,2,3,3,1,1,2,2,2,2,2,2};
        static const TnfListReason reason[27]={
            TNF_LIST_OWNER_READ,TNF_LIST_ARRAY_READ,TNF_LIST_CAPACITY_READ,TNF_LIST_COUNT_READ,
            TNF_LIST_CURSOR_READ,TNF_LIST_END_READ,TNF_LIST_PENDING_READ,TNF_LIST_OWN_ID_READ,
            TNF_LIST_OWN_FUNCTOR_READ,TNF_LIST_SAMPLE_OWN_ID_READ,TNF_LIST_SAMPLE_OWN_FUNCTOR_READ,
            TNF_LIST_SAMPLE_OWN_VT_READ,TNF_LIST_SAMPLE_OWN_INVOKE_READ,TNF_LIST_TAIL_ID_READ,
            TNF_LIST_TAIL_FUNCTOR_READ,TNF_LIST_TAIL_VT_READ,TNF_LIST_TAIL_INVOKE_READ,
            TNF_LIST_ROUTE_VT_READ,TNF_LIST_ROUTE_INVOKE_READ,TNF_LIST_FUNCTION_READ,TNF_LIST_OPAQUE_READ,
            TNF_LIST_REPEAT_ARRAY_READ,TNF_LIST_REPEAT_CAPACITY_READ,TNF_LIST_REPEAT_COUNT_READ,
            TNF_LIST_REPEAT_CURSOR_READ,TNF_LIST_REPEAT_END_READ,TNF_LIST_REPEAT_PENDING_READ};
        f.fail_at=address[test];f.fail_on_hit=hit[test];unsigned before=f.metadata_reads;
        TnfResult expected=test?TNF_LIST_CHANGED:TNF_IDENTITY;
        CHECK(tnf_list_read_with_failure(&observer,kind,0,&sampled,&failure)==expected &&
            failure.kind==kind+1u && failure.reason==(uint32_t)reason[test] && !failure.mask &&
            !observer.snapshot_list_failure.reason);
        unsigned reads=f.metadata_reads-before;f.fail_hit=0;before=f.metadata_reads;
        CHECK(tnf_list_read(&observer,kind,0,&sampled)==expected && f.metadata_reads-before==reads);
    }
    static const TnfListReason value_reason[]={TNF_LIST_OWNER_POINTER,TNF_LIST_COUNT_LIMIT,
        TNF_LIST_CAPACITY_SMALL,TNF_LIST_CAPACITY_LIMIT,TNF_LIST_COUNT_ZERO,TNF_LIST_ARRAY_POINTER,
        TNF_LIST_PENDING,TNF_LIST_ENTRY_BELOW,TNF_LIST_ENTRY_ALIGNMENT,TNF_LIST_ENTRY_INDEX,
        TNF_LIST_OWN_ID,TNF_LIST_ROUTE_VT,TNF_LIST_ROUTE_INVOKE,TNF_LIST_FUNCTION,TNF_LIST_OPAQUE,
        TNF_LIST_IDLE_CURSOR,TNF_LIST_IDLE_END,TNF_LIST_BASELINE};
    for(unsigned kind=0u;kind<2u;++kind)for(unsigned test=0u;test<18u;++test) {
        setup();CHECK(arm()==TNF_OK);TnfList sampled={0};TnfListFailure failure={0};
        if(test==0u)put64(f.context,0x430u,0u);
        if(test==1u)put32(list(kind),0xCu,TNF_LIST_LIMIT+1u);
        if(test==2u)put32(list(kind),8u,0u);
        if(test==3u)put32(list(kind),8u,TNF_LIST_LIMIT+1u);
        if(test==4u)put32(list(kind),0xCu,0u);
        if(test==5u)put64(list(kind),0u,0u);
        if(test==6u)put32(list(kind),0x30u,1u);
        if(test==7u)put64(list(kind),0u,(uintptr_t)f.entries[kind][1]);
        if(test==8u)put64(list(kind),0u,(uintptr_t)f.entries[kind][0]-1u);
        if(test==9u)put64(list(kind),0u,(uintptr_t)f.entries[kind][0]-0x48u);
        if(test==10u)put64(f.entries[kind][0],0u,999u);
        if(test==11u)put64(f.functor[kind],0u,(uintptr_t)f.foreign);
        if(test==12u)put64(f.vtable,0x10u,tnf_function(kind));
        if(test==13u)put64(f.functor[kind],8u,tnf_function(!kind));
        if(test==14u)put64(f.functor[kind],0x10u,(uintptr_t)&observer.callback[!kind]);
        if(test==15u)put32(list(kind),0x18u,1u);
        if(test==16u)put32(list(kind),0x1Cu,1u);
        if(test==17u)put32(list(kind),8u,2u);
        CHECK(tnf_list_read_with_failure(&observer,kind,0,&sampled,&failure)==
            (test?TNF_LIST_CHANGED:TNF_IDENTITY) && failure.kind==kind+1u &&
            failure.reason==(uint32_t)value_reason[test] && failure.mask==(test==17u?4u:0u));
    }
    static const unsigned repeat_offset[]={8u,0xCu,0x18u,0x1Cu,0x30u};
    static const TnfListReason repeat_reason[]={TNF_LIST_REPEAT_CAPACITY,TNF_LIST_REPEAT_COUNT,
        TNF_LIST_REPEAT_CURSOR,TNF_LIST_REPEAT_END,TNF_LIST_REPEAT_PENDING};
    for(unsigned kind=0u;kind<2u;++kind)for(unsigned test=0u;test<5u;++test) {
        setup();CHECK(arm()==TNF_OK);TnfList sampled={0};TnfListFailure failure={0};
        f.fail_at=(uintptr_t)list(kind)+repeat_offset[test];f.fail_on_hit=2u;f.replace_word=1u;
        f.replacement=test<2u?2u:1u;
        CHECK(tnf_list_read_with_failure(&observer,kind,0,&sampled,&failure)==TNF_LIST_CHANGED &&
            failure.kind==kind+1u && failure.reason==(uint32_t)repeat_reason[test] && !failure.mask);
    }
}
static void append_pre(void) {
    put32(list(0),0xC,2u);put64(f.entries[0][1],0,999u);
    put64(f.entries[0][1],0x40,(uintptr_t)f.foreign);
}
static void append_post(void) {
    put32(list(1),0xC,2u);put64(f.entries[1][1],0,1000u);
    put64(f.entries[1][1],0x40,(uintptr_t)f.foreign);
}
static BOOL once_metadata(void *opaque,unsigned phase,BOOL (*sample)(void *),void *sample_context) {
    Fixture *s=opaque;++s->once_calls;s->once_phase=phase;++s->once_samples;
    CHECK(!s->once_depth);s->once_depth=1u;s->memo_ready=FALSE;
    BOOL result=sample(sample_context);
    /* The callback's own completion flags are not committed provisionally. */
    if(phase==TNF_READ_PRE)CHECK(!observer.pre_valid && !observer.ready);
    if(phase==TNF_READ_POST)CHECK(!observer.ready);
    s->once_depth=0;s->memo_ready=FALSE;return result && !s->once_fail;
}
static void post_scope_cost(void) {
    /* Declared source-memo seam only. The separate boundary harness tests
     * actual RDS/final2; this measures one-shot POST integration, not EU5. */
    for(unsigned larger=0;larger<2u;++larger) {
        setup();
        if(larger) {
            f.children[1][2]=(uintptr_t)f.widget[5];put32(f.widget[1],0x104,3u);
        }
        CHECK(arm()==TNF_OK);observer.ops.read_once_boundary=once_metadata;
        f.memo_enabled=f.many_identity=TRUE;
        pre(10);visited(10);
        unsigned full=f.identity_reads,requests=f.identity_requests,calls=f.once_calls;
        post();
        CHECK(f.once_calls==calls+1u && f.once_phase==TNF_READ_POST && f.identity_reads==full+1u &&
            f.identity_requests>requests+100u && f.memo_hits>100u && !f.once_depth && !f.memo_ready);
        pair(11);CHECK(observer.ready);
        f.once_fail=TRUE;pre(12);visited(12);post();CHECK(!observer.ready && !observer.pre_valid && !observer.prior_valid);
    }
}
static void once_and_wait_progress(void) {
    TnfWaitStamp first={0},next={0};
    setup();CHECK(arm()==TNF_OK);observer.ops.read_once_boundary=once_metadata;
    pair(10);CHECK(f.once_calls==2u && f.once_samples==2u && f.once_phase==TNF_READ_POST &&
        observer.completed_sequence==1u && !observer.ready);
    pair(11);CHECK(f.once_calls==4u && f.once_samples==4u && observer.ready);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_OK && proof.epoch && f.once_calls==5u &&
        f.once_samples==5u && f.once_phase==TNF_READ_ACTOR);
    CHECK(tnf_wait_hint(&observer,&first)==TNF_OK);
    unsigned identities=f.identity_reads,semantics=f.semantic_reads[1],boundaries=f.once_calls;
    for(unsigned i=0;i<100u;++i)CHECK(tnf_wait_hint(&observer,&next)==TNF_OK &&
        !memcmp(&first,&next,sizeof(first)));
    CHECK(f.identity_reads==identities && f.semantic_reads[1]==semantics && f.once_calls==boundaries);
    pair(12);CHECK(tnf_wait_hint(&observer,&next)==TNF_OK && next.completed==first.completed+1u);
    f.once_fail=TRUE;CHECK(tnf_snapshot(&observer,&proof)==TNF_SEMANTIC_CHANGED && !proof.epoch);
    pair(13);CHECK(!observer.ready && !observer.pre_valid && !observer.prior_valid && observer.dirty_sequence);
    f.once_fail=FALSE;pair(14);CHECK(!observer.ready);pair(15);CHECK(observer.ready);
    CHECK(tnf_wait_hint(&observer,&first)==TNF_OK);
    InterlockedExchange(&observer.lock,1);tnf_pre_callback(&observer.callback[0]);
    CHECK(observer.missed_callback==1u);InterlockedExchange(&observer.lock,0);
    CHECK(tnf_wait_hint(&observer,&next)==TNF_OK && next.dirty==first.dirty+1u &&
        !observer.ready && !observer.pre_valid && !observer.prior_valid &&
        observer.callback_result[0]==TNF_BUSY && !observer.missed_callback);
    pair(16);CHECK(!observer.ready);pair(17);CHECK(observer.ready);
    InterlockedExchange(&observer.lock,1);tnf_post_callback(&observer.callback[1]);
    InterlockedExchange(&observer.lock,0);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_BUSY && !proof.epoch && !observer.ready &&
        observer.callback_result[1]==TNF_BUSY && !observer.missed_callback);
    append_post();CHECK(tnf_wait_hint(&observer,&next)==TNF_LIST_CHANGED);
    put8(f.context,0x168,8u);CHECK(tnf_wait_hint(&observer,&next)==TNF_BUSY);
    put8(f.context,0x168,0u);InterlockedExchange(&observer.lock,1);
    CHECK(tnf_wait_hint(&observer,&next)==TNF_BUSY);InterlockedExchange(&observer.lock,0);
}
static void sync_post_and_both(void) {
    for(unsigned both=0;both<2u;++both) {
        setup();CHECK(arm()==TNF_OK);ready();CHECK(tnf_snapshot(&observer,&superseded_proof)==TNF_OK);
        if(both)append_pre();append_post();
        CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED &&
            observer.snapshot_list_failure.kind==(both?1u:2u) && observer.snapshot_list_failure.mask==136u);
        TnfSyncDiagnostic diagnostic={0};
        CHECK(tnf_sync_append_with_diagnostic(&observer,&diagnostic)==TNF_OK &&
            diagnostic.result==TNF_OK && !diagnostic.clause && !observer.active && !observer.ready);
        post();CHECK(observer.last_reason==TNF_INACTIVE && !observer.ready);
        if(both) {
            memcpy(f.entries[0][1],f.entries[0][0],0x48u);
            put64(f.entries[0][0],0,999u);put64(f.entries[0][0],0x40,(uintptr_t)f.foreign);
        }
        CHECK(tnf_arm(&observer,&f.origin,&f.route,100u,(uintptr_t)f.entries[0][both],
            101u,(uintptr_t)f.entries[1][0])==TNF_OK);
        CHECK(tnf_hidden_matches(&observer,&superseded_proof,&hidden_frame)==TNF_IDENTITY);
        pair_at(12u,both,both+1u,0u,2u);CHECK(tnf_snapshot(&observer,&proof)==TNF_WAIT);
        pair_at(13u,both,both+1u,0u,2u);CHECK(tnf_snapshot(&observer,&proof)==TNF_OK &&
            proof.epoch>observer.window_epoch);
    }
    /* POST shrink is not append, even when count/stamp are the only changes. */
    setup();append_post();CHECK(arm()==TNF_OK);put32(list(1),0xC,1u);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED);
    CHECK(tnf_sync_append(&observer)==TNF_LIST_CHANGED && observer.active);
}
static void sync_append_window(void) {
    TnfSyncDiagnostic diagnostic={0};
    CHECK(tnf_sync_append_with_diagnostic(NULL,&diagnostic)==TNF_INPUT &&
        diagnostic.result==TNF_INPUT && diagnostic.clause==TNF_SYNC_INPUT && !diagnostic.list.reason);
    setup();InterlockedExchange(&observer.lock,1);unsigned reads=f.metadata_reads;
    CHECK(tnf_sync_append_with_diagnostic(&observer,&diagnostic)==TNF_BUSY &&
        diagnostic.result==TNF_BUSY && diagnostic.clause==TNF_SYNC_LOCK && f.metadata_reads==reads);
    InterlockedExchange(&observer.lock,0);
    setup();CHECK(arm()==TNF_OK);ready();CHECK(tnf_snapshot(&observer,&superseded_proof)==TNF_OK);
    append_pre();CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED &&
        observer.snapshot_list_failure.kind==1u && observer.snapshot_list_failure.reason==TNF_LIST_BASELINE &&
        observer.snapshot_list_failure.mask==136u);
    uint64_t epoch=(uint64_t)observer.epoch;
    CHECK(tnf_sync_append_with_diagnostic(&observer,&diagnostic)==TNF_OK && !observer.active &&
        observer.window_epoch==epoch+1u && !observer.ready && !observer.pre_valid && !observer.prior_valid &&
        !observer.pre.node_count && !observer.post.node_count && !observer.prior.node_count &&
        !observer.snapshot_list_failure.reason && observer.snapshot_stage==TNF_SNAPSHOT_NONE &&
        diagnostic.result==TNF_OK && diagnostic.clause==TNF_SYNC_NONE && !diagnostic.list.reason);
    post();CHECK(observer.last_reason==TNF_INACTIVE);
    /* Synthetic metadata models completed canonical drain/Add only. There is
     * no native registration call here; the real adapter owns that boundary. */
    memcpy(f.entries[0][1],f.entries[0][0],0x48u);
    put64(f.entries[0][0],0,999u);put64(f.entries[0][0],0x40,(uintptr_t)f.foreign);
    CHECK(tnf_arm(&observer,&f.origin,&f.route,100u,(uintptr_t)f.entries[0][1],
        101u,(uintptr_t)f.entries[1][0])==TNF_OK);
    CHECK(tnf_hidden_matches(&observer,&superseded_proof,&hidden_frame)==TNF_IDENTITY);
    put16(f.context,0x4C4,12u);put8(f.context,0x168,8u);post();
    CHECK(observer.last_reason!=TNF_OK && !observer.ready && !observer.prior_valid);
    pair_at(12u,1u,2u,0u,1u);CHECK(tnf_snapshot(&observer,&proof)==TNF_WAIT);
    pair_at(13u,1u,2u,0u,1u);CHECK(tnf_snapshot(&observer,&proof)==TNF_OK &&
        proof.epoch>superseded_proof.epoch && proof.epoch>observer.window_epoch);

    /* Only an unchanged-array append with the old own entry still in place
     * may close a window. Every other current-list/owner guard is retained. */
    static const TnfSyncClause clause[]={TNF_SYNC_PRE_MASK,TNF_SYNC_PRE_READ,TNF_SYNC_PRE_READ,
        TNF_SYNC_POST_READ,TNF_SYNC_POST_READ,TNF_SYNC_CONTEXT_ACTIVE_BEFORE,TNF_SYNC_IDENTITY_BEFORE,
        TNF_SYNC_THREAD,TNF_SYNC_PRE_REPEAT_READ,TNF_SYNC_POST_READ};
    static const TnfListReason list_reason[]={TNF_LIST_BASELINE,TNF_LIST_FUNCTION,TNF_LIST_OPAQUE,
        TNF_LIST_PENDING,TNF_LIST_IDLE_END,TNF_LIST_NONE,TNF_LIST_NONE,TNF_LIST_NONE,
        TNF_LIST_TAIL_VT_READ,TNF_LIST_BASELINE};
    for(unsigned mutation=0;mutation<10u;++mutation) {
        setup();CHECK(arm()==TNF_OK);append_pre();
        CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED);
        if(mutation==0u)put32(list(0),8,2u);
        else if(mutation==1u)put64(f.functor[0],8,tnf_function(1));
        else if(mutation==2u)put64(f.functor[0],0x10,(uintptr_t)&observer.callback[1]);
        else if(mutation==3u)put32(list(1),0x30,1u);
        else if(mutation==4u)iteration(1,0u,1u);
        else if(mutation==5u)put8(f.context,0x168,8u);
        else if(mutation==6u)f.cache=0;
        else if(mutation==7u)f.thread=78u;
        else if(mutation==8u){f.fail_at=(uintptr_t)list(0)+0xCu;f.fail_on_hit=3u;f.replace_word=1u;f.replacement=3u;}
        else put32(list(1),8,2u);
        reads=f.metadata_reads;TnfResult result=tnf_sync_append_with_diagnostic(&observer,&diagnostic);
        unsigned sampled_reads=f.metadata_reads-reads;
        CHECK(result!=TNF_OK && diagnostic.result==result && diagnostic.clause==(uint32_t)clause[mutation] &&
            diagnostic.list.reason==(uint32_t)list_reason[mutation] && observer.active && !observer.window_epoch);
        CHECK(diagnostic.list.kind==(list_reason[mutation]?(mutation==3u || mutation==4u || mutation==9u?2u:1u):0u) &&
            diagnostic.list.mask==(mutation==0u?140u:mutation==9u?4u:0u) &&
            observer.snapshot_stage==TNF_SNAPSHOT_LISTS_BEFORE && observer.snapshot_list_failure.kind==1u &&
            observer.snapshot_list_failure.reason==TNF_LIST_BASELINE && observer.snapshot_list_failure.mask==136u);
        /* Diagnostic output adds no read and leaves the original consumer
         * latch intact; the legacy wrapper takes the same first refusal. */
        f.fail_hit=0;reads=f.metadata_reads;
        CHECK(tnf_sync_append(&observer)==result && f.metadata_reads-reads==sampled_reads);
    }
    setup();CHECK(arm()==TNF_OK);put32(list(0),8,2u);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED && observer.snapshot_list_failure.mask==4u);
    CHECK(tnf_sync_append(&observer)==TNF_LIST_CHANGED && observer.active);
}
static void relocate_append(unsigned kind) {
    memset(grown_entries[kind],0,sizeof(grown_entries[kind]));
    memcpy(grown_entries[kind][0],f.entries[kind][0],0x48u);
    uintptr_t fn=get64(f.entries[kind][0],0x40);
    if(fn==(uintptr_t)f.entries[kind][0]+8u)put64(grown_entries[kind][0],0x40,(uintptr_t)grown_entries[kind][0]+8u);
    put64(grown_entries[kind][1],0,900u+kind);put64(grown_entries[kind][1],0x40,(uintptr_t)f.foreign);
    put64(list(kind),0,(uintptr_t)grown_entries[kind]);put32(list(kind),8,4u);put32(list(kind),0xC,2u);
}
static void sync_relocated_growth(void) {
    static TtdTrace rebase_trace;
    for(unsigned inline_wrapper=0;inline_wrapper<2u;++inline_wrapper)for(unsigned scenario=0;scenario<4u;++scenario) {
        setup();BOOL pre_grows=scenario!=1u,pre_relocates=scenario>=2u,post_relocates=scenario!=2u;
        for(unsigned k=0;k<2u;++k) {
            if((k?post_relocates:pre_relocates))put32(list(k),8,1u);
            if(inline_wrapper) {
                memcpy(f.entries[k][0]+8,f.functor[k],24u);
                put64(f.entries[k][0],0x40,(uintptr_t)f.entries[k][0]+8u);
            }
        }
        CHECK(arm()==TNF_OK);ready();CHECK(tnf_snapshot(&observer,&superseded_proof)==TNF_OK);
        if(pre_relocates)relocate_append(0);else if(pre_grows)append_pre();
        if(post_relocates)relocate_append(1);else append_post();
        CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED && tnf_sync_candidate(&observer.snapshot_list_failure));
        TnfSyncDiagnostic diagnostic={0};
        CHECK(tnf_sync_append_with_diagnostic(&observer,&diagnostic)==TNF_OK && !observer.active &&
            !observer.ready && !observer.pre_valid && !observer.prior_valid && !diagnostic.clause);
        unsigned char *pre_entries=pre_relocates?grown_entries[0][0]:f.entries[0][0];
        unsigned char *post_entries=post_relocates?grown_entries[1][0]:f.entries[1][0];
        /* Only model canonical PRE Remove/drain/Add completion. No native
         * call is made, and a POST-only change keeps PRE in place. */
        if(pre_grows) {
            memcpy(pre_entries+0x48,pre_entries,0x48u);
            if(inline_wrapper)put64(pre_entries+0x48,0x40,(uintptr_t)pre_entries+0x50u);
            put64(pre_entries,0,999u);put64(pre_entries,0x40,(uintptr_t)f.foreign);
        }
        CHECK(tnf_arm(&observer,&f.origin,&f.route,100u,(uintptr_t)pre_entries+(pre_grows?0x48u:0u),
            101u,(uintptr_t)post_entries)==TNF_OK);
        CHECK(tnf_hidden_matches(&observer,&superseded_proof,&hidden_frame)==TNF_IDENTITY);
        pair_at(12u,pre_grows?1u:0u,pre_grows?2u:1u,0u,2u);CHECK(tnf_snapshot(&observer,&proof)==TNF_WAIT);
        pair_at(13u,pre_grows?1u:0u,pre_grows?2u:1u,0u,2u);CHECK(tnf_snapshot(&observer,&proof)==TNF_OK);
    }
    /* A changed array is only a candidate. Reject non-growth, different
     * owner/ID/logical slot/closure, duplicates, and a changed second sample. */
    for(unsigned fault=0;fault<8u;++fault) {
        setup();put32(list(1),8,1u);CHECK(arm()==TNF_OK);ready();append_pre();
        relocate_append(1);CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED);
        if(fault==0u)observer.list[1].capacity=3u; /* New count does not exhaust the old allocation. */
        else if(fault==1u)put64(grown_entries[1][0],0,700u);
        else if(fault==2u)put64(grown_entries[1][1],0,101u);
        else if(fault==3u) {
            memcpy(grown_entries[1][2],grown_entries[1][0],0x48u);
            memcpy(grown_entries[1][0],grown_entries[1][1],0x48u);
            memcpy(grown_entries[1][1],grown_entries[1][2],0x48u);
        } else if(fault==4u)put64(f.functor[1],8,tnf_function(0));
        else if(fault==5u)put64(f.functor[1],0x10,(uintptr_t)&observer.callback[0]);
        else if(fault==6u) {
            memcpy(grown_entries[0],f.owner,sizeof(f.owner));
            put64(f.context,0x430,(uintptr_t)grown_entries[0]);
        } else {f.fail_at=(uintptr_t)list(1)+0xCu;f.fail_on_hit=3u;}
        TnfSyncDiagnostic diagnostic={0};
        ZeroMemory(&rebase_trace,sizeof(rebase_trace));rebase_trace.serial=1u;
        TtdContext trace_saved=ttd_enter(&rebase_trace,TTD_WORKER,TTD_SYNC,observer.window_epoch);
        CHECK(tnf_sync_append_with_diagnostic(&observer,&diagnostic)!=TNF_OK && observer.active &&
            diagnostic.clause && !observer.window_epoch);
        ttd_leave(trace_saved);
        if(fault==0u)CHECK(rebase_trace.bucket[TTD_WORKER][TTD_SYNC].first.clause==TTD_FRAME_LIST &&
            rebase_trace.bucket[TTD_WORKER][TTD_SYNC].first.detail==116u);
        if(fault==6u) {
            /* The replacement owner retains the old arrays: the complete
             * PRE baseline rejects owner bit1 plus append bits136 before POST rebasing. */
            BOOL owner_refused=diagnostic.clause==TNF_SYNC_PRE_MASK && diagnostic.list.kind==1u &&
                diagnostic.list.reason==TNF_LIST_BASELINE && diagnostic.list.mask==137u &&
                !rebase_trace.bucket[TTD_WORKER][TTD_SYNC].first.clause;
            if(!owner_refused)printf("owner_refusal clause=%u kind=%u reason=%u mask=%u trace=%u/%u\n",
                diagnostic.clause,diagnostic.list.kind,diagnostic.list.reason,diagnostic.list.mask,
                rebase_trace.bucket[TTD_WORKER][TTD_SYNC].first.clause,
                rebase_trace.bucket[TTD_WORKER][TTD_SYNC].first.detail);
            CHECK(owner_refused);
        }
    }
}
/* Real RDS reproducer for the observed8192 ceiling. The large lists contain
 * IDs/metadata in owned storage only, no native callback or game payload. */
static void sync_scope_pressure(void) {
    for(unsigned packed=0;packed<2u;++packed) {
    setup();put32(list(0),8,1u);put32(list(1),8,1u);CHECK(arm()==TNF_OK);ready();
    if(packed)observer.ops.read_ids=read_ids_metadata;
    for(unsigned kind=0;kind<2u;++kind) {
        ZeroMemory(pressure_entries[kind],sizeof(pressure_entries[kind]));
        memcpy(pressure_entries[kind][0],f.entries[kind][0],0x48u);
        for(unsigned i=1;i<5001u;++i) {
            put64(pressure_entries[kind][i],0,10000u+kind*5001u+i);
            put64(pressure_entries[kind][i],0x40,(uintptr_t)f.foreign);
        }
        put64(list(kind),0,(uintptr_t)pressure_entries[kind]);
        put32(list(kind),8,5001u);put32(list(kind),0xC,5001u);
    }
    CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED);
    RdsScope *scope=rds_begin();CHECK(scope!=NULL);
    for(unsigned i=0;i<4000u;++i) {
        uint64_t value=0;if(!rds_read((uintptr_t)&pressure_source[i],&value,8u))break;
    }
    CHECK(scope->count==4000u && !scope->failed);
    TnfSyncDiagnostic diagnostic={0};
    TnfResult result=tnf_sync_append_with_diagnostic(&observer,&diagnostic);
    if(!packed) {
        CHECK(result==TNF_LIST_CHANGED && diagnostic.clause==TNF_SYNC_PRE_READ &&
            diagnostic.list.reason==TNF_LIST_OWN_ID_READ && observer.active && !observer.window_epoch);
        CHECK(scope->count==8192u && scope->failed && scope->failure==2u);
        CHECK(!rds_finish(scope,FALSE) && rds_last.reason==2u && !rds_current);
    } else {
        CHECK(result==TNF_OK && !diagnostic.clause && !observer.active && observer.window_epoch && !observer.ready);
        CHECK(scope->count<4200u && !scope->failed && scope->bytes>112000u);
        CHECK(rds_finish(scope,TRUE) && !rds_last.reason && !rds_current);
    }
    printf("SYNC_RDS_PRESSURE packed=%u ranges=%u reason=%u clause=%u list_reason=%u native_calls=0\n",
        packed,rds_last.ranges,rds_last.reason,diagnostic.clause,diagnostic.list.reason);
    }
}
int main(void) {
    snapshot_diagnostics();list_failure_diagnostics();sync_append_window();sync_post_and_both();sync_relocated_growth();once_and_wait_progress();post_scope_cost();sync_scope_pressure();
    setup();CHECK(arm()==TNF_OK);pair(10);CHECK(tnf_snapshot(&observer,&proof)==TNF_WAIT);
    pair(11);CHECK(tnf_snapshot(&observer,&proof)==TNF_OK);CHECK(proof.epoch==1u);
    CHECK(proof.frame.thread==77u && proof.frame.frame==11u && proof.frame.path_count==1u);
    CHECK(proof.frame.node_count==3u && proof.frame.node[2].hidden);
    CHECK(f.semantic_reads[4]==0u);
    /* Later post listeners cannot publish the earlier callback's state. */
    ++f.semantic[2].content;CHECK(tnf_snapshot(&observer,&proof)==TNF_SEMANTIC_CHANGED);
    --f.semantic[2].content;CHECK(tnf_snapshot(&observer,&proof)==TNF_OK);
    hide_metadata();CHECK(tnf_hidden_matches(&observer,&proof,&hidden_frame)==TNF_OK);
    CHECK(hidden_frame.node_count==3u && f.semantic_reads[4]==0u);
    put32(f.widget[2],0xD8,0x4018u);CHECK(tnf_hidden_matches(&observer,&proof,&hidden_frame)==TNF_SEMANTIC_CHANGED);
    put32(f.widget[2],0xD8,0x4008u);put32(f.widget[1],0xD8,0x4058u);
    CHECK(tnf_hidden_matches(&observer,&proof,&hidden_frame)==TNF_SEMANTIC_CHANGED);
    put32(f.widget[1],0xD8,0x4018u);++f.semantic[2].captured;
    CHECK(tnf_hidden_matches(&observer,&proof,&hidden_frame)==TNF_SEMANTIC_CHANGED);--f.semantic[2].captured;
    put32(f.widget[2],0xD8,0x4000u);CHECK(tnf_hidden_matches(&observer,&proof,&hidden_frame)==TNF_HIDDEN_REQUIRED);
    put32(f.widget[2],0xD8,0x4008u);f.cache=0;CHECK(tnf_hidden_matches(&observer,&proof,&hidden_frame)==TNF_IDENTITY);

    setup();CHECK(arm()==TNF_OK);pre(10);visited(10);put8(f.context,0x168,0);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_WAIT); /* Pre-written ticks are not completion. */
    setup();CHECK(arm()==TNF_OK);pre(10);visited(10);put16(f.context,0x4C4,11);post();
    CHECK(observer.last_reason==TNF_FRAME && tnf_snapshot(&observer,&proof)==TNF_WAIT);
    setup();CHECK(arm()==TNF_OK);pre(10);visited(10);f.thread=78;post();CHECK(observer.last_reason==TNF_THREAD);
    setup();CHECK(arm()==TNF_OK);f.thread=78;ready();f.thread=77;CHECK(tnf_snapshot(&observer,&proof)==TNF_THREAD);
    CHECK(observer.observed_thread[0]==78u && observer.observed_thread[1]==78u &&
        !f.semantic_reads[0] && !f.semantic_reads[1] && !f.semantic_reads[2] && !f.semantic_reads[3]);
    setup();CHECK(arm()==TNF_OK);ready();f.thread=78;CHECK(tnf_snapshot(&observer,&proof)==TNF_THREAD);
    setup();CHECK(arm()==TNF_OK);ready();put16(f.context,0x4C4,12);CHECK(tnf_snapshot(&observer,&proof)==TNF_WAIT);

    /* Rate0 never needs a self tick write; signed delays and wrap stay native. */
    setup();CHECK(arm()==TNF_OK);pre(10);put16(f.widget[0],0x2C6,10);put16(f.widget[1],0x2C6,10);post();
    pre(11);put16(f.widget[0],0x2C6,11);put16(f.widget[1],0x2C6,11);post();
    CHECK(tnf_snapshot(&observer,&proof)==TNF_OK && proof.frame.node[0].self_frame==0u);
    CHECK(tnf_effective_rate(0xFFu,5)==5 && tnf_effective_rate(0xFEu,0)==0);
    CHECK(tnf_due(2,65534,4) && !tnf_due(2,65534,5) && tnf_due(10,10,-4));
    TnfNode rate_node={0};rate_node.child_delay=100;CHECK(tnf_children_due(10,&rate_node,0xFFu));
    TnfNode skipped={0},skipped_post={0};unsigned char effective=0;
    skipped.rate=skipped_post.rate=0xFEu;skipped.supply=skipped_post.supply=(uintptr_t)f.supply[1];
    skipped.property[0].count=skipped_post.property[0].count=1;
    CHECK(tnf_pair_node(&skipped,&skipped_post,10,0,1,0,&effective)==TNF_UNSUPPORTED);
    setup();put8(f.widget[0],0x2C0,5);put8(f.widget[1],0x2C0,0xFFu);put8(f.widget[2],0x2C0,0xFFu);
    put8(f.widget[2],0x2C1,100);CHECK(arm()==TNF_OK);pair(10);CHECK(observer.last_reason==TNF_RATE_SKIP);
    setup();put8(f.widget[0],0x2C0,5);put8(f.widget[1],0x2C0,0xFFu);CHECK(arm()==TNF_OK);pre(10);
    put16(f.widget[0],0x2C6,10);put16(f.widget[1],0x2C6,10);post();CHECK(observer.last_reason==TNF_NOT_VISITED);

    /* List proof is bounded even with real frontend-sized foreign prefixes. */
    setup();put32(list(0),0xC,2);put64(f.entries[0][1],0,999);put64(f.entries[0][1],0x40,(uintptr_t)f.foreign);
    CHECK(arm()==TNF_NOT_LAST);
    setup();CHECK(arm()==TNF_OK);put32(list(0),0xC,2);put64(f.entries[0][1],0,999);
    put64(f.entries[0][1],0x40,(uintptr_t)f.foreign);pre(10);CHECK(observer.last_reason==TNF_LIST_CHANGED);
    setup();CHECK(arm()==TNF_OK);put64(f.functor[0],8,tnf_function(1));pre(10);CHECK(observer.last_reason==TNF_LIST_CHANGED);
    setup();put32(list(0),0x30,1);CHECK(arm()==TNF_LIST_CHANGED);
    setup();CHECK(arm()==TNF_OK);put8(f.context,0x168,8);iteration(0,1,1);
    tnf_pre_callback(&observer.callback[0]);CHECK(observer.last_reason==TNF_LIST_CHANGED);
    setup();CHECK(arm()==TNF_OK);pre(10);visited(10);iteration(1,1,1);
    tnf_post_callback(&observer.callback[1]);CHECK(observer.last_reason==TNF_LIST_CHANGED);
    setup();memset(wide_entries,0,sizeof(wide_entries));
    memcpy(wide_entries[0][436],f.entries[0][0],0x48);memcpy(wide_entries[1][2522],f.entries[1][0],0x48);
    put64(list(0),0,(uintptr_t)wide_entries[0]);put32(list(0),8,500);put32(list(0),0xC,437);
    put64(list(1),0,(uintptr_t)wide_entries[1]);put32(list(1),8,2601);put32(list(1),0xC,2523);
    CHECK(tnf_arm(&observer,&f.origin,&f.route,100,(uintptr_t)wide_entries[0][436],
        101,(uintptr_t)wide_entries[1][2522])==TNF_OK);
    put16(f.context,0x4C4,10);put8(f.context,0x168,8);iteration(0,436,437);
    tnf_pre_callback(&observer.callback[0]);CHECK(observer.last_reason==TNF_OK);iteration(0,0,0);
    visited(10);iteration(1,2522,2523);tnf_post_callback(&observer.callback[1]);
    CHECK(observer.last_reason==TNF_WAIT);iteration(1,0,0);put8(f.context,0x168,0);
    /* Relocation before a new pre window is a baseline, never a blind scan. */
    setup();CHECK(arm()==TNF_OK);memset(wide_entries,0,sizeof(wide_entries));
    memcpy(wide_entries[0][436],f.entries[0][0],0x48);memcpy(wide_entries[1][2522],f.entries[1][0],0x48);
    put64(list(0),0,(uintptr_t)wide_entries[0]);put32(list(0),8,500);put32(list(0),0xC,437);
    put64(list(1),0,(uintptr_t)wide_entries[1]);put32(list(1),8,2601);put32(list(1),0xC,2523);
    pair_at(10,436,437,2522,2523);CHECK(observer.last_reason==TNF_WAIT);
    pair_at(11,436,437,2522,2523);CHECK(tnf_snapshot(&observer,&proof)==TNF_OK);
    put32(list(1),8,2600);CHECK(tnf_snapshot(&observer,&proof)==TNF_LIST_CHANGED);
    setup();CHECK(arm()==TNF_OK);pre(10);visited(10);put32(list(1),8,2);post();
    CHECK(observer.last_reason==TNF_LIST_CHANGED);
    pair(11);CHECK(observer.last_reason==TNF_WAIT);pair(12);CHECK(tnf_snapshot(&observer,&proof)==TNF_OK);

    setup();CHECK(arm()==TNF_OK);f.canvas[1]=1;pre(10);CHECK(observer.last_reason==TNF_CANVAS);
    setup();CHECK(arm()==TNF_OK);pre(10);visited(10);f.canvas[1]=1;post();CHECK(observer.last_reason==TNF_CANVAS);
    setup();CHECK(arm()==TNF_OK);put8(f.supply[2],0x100,1);pre(10);CHECK(observer.last_reason==TNF_PENDING);
    setup();CHECK(arm()==TNF_OK);put32(f.supply[2],0x6C,1);pre(10);CHECK(observer.last_reason==TNF_PENDING);
    setup();CHECK(arm()==TNF_OK);put32(f.widget[2],0x274,1);pre(10);CHECK(observer.last_reason==TNF_PENDING);
    setup();CHECK(arm()==TNF_OK);put64(f.supply[2],0x48,(uintptr_t)f.source);
    put32(f.supply[2],0x50,1);put32(f.supply[2],0x54,1);pre(10);CHECK(observer.last_reason==TNF_UNSUPPORTED);
    setup();CHECK(arm()==TNF_OK);pre(10);visited(10);f.cache=0;post();CHECK(observer.last_reason==TNF_IDENTITY);

    /* Newly generated public children require a new eligible pair. */
    setup();CHECK(arm()==TNF_OK);pre(10);visited(10);
    f.children[1][2]=(uintptr_t)f.widget[5];put32(f.widget[1],0x104,3);post();
    CHECK(observer.last_reason==TNF_GRAPH_CHANGED && !observer.ready);
    pair(11);CHECK(tnf_snapshot(&observer,&proof)==TNF_OK && proof.frame.node_count==4u);
    CHECK(tnf_disarm(&observer)==TNF_OK);pre(12);CHECK(observer.last_reason==TNF_INACTIVE);
    CHECK(tnf_snapshot(&observer,&proof)==TNF_INACTIVE);
    unsigned notifications=f.notifications;post();
    CHECK(observer.last_reason==TNF_INACTIVE && f.notifications==notifications+1u);
    CHECK(!observer.lock); /* Notify runs after lock release, including drain. */

    /* External ancestor size never broadens the private subtree reader. */
    uintptr_t ancestor_children[513];
    for(unsigned i=0;i<513u;++i)ancestor_children[i]=0x20000u+(uintptr_t)i*8u;
    setup();ancestor_children[292]=(uintptr_t)f.widget[1];
    put64(f.widget[0],0xF8,(uintptr_t)ancestor_children);put32(f.widget[0],0x100,512u);put32(f.widget[0],0x104,293u);
    CHECK(arm()==TNF_OK);ready();CHECK(tnf_snapshot(&observer,&proof)==TNF_OK && proof.frame.path[0].count==293u);
    TnfNode bounded={0};CHECK(tnf_node_read(&observer,(uintptr_t)f.widget[0],0,0,&bounded)==TNF_STRUCTURE);
    setup();ancestor_children[292]=(uintptr_t)f.widget[1];
    put64(f.widget[0],0xF8,(uintptr_t)ancestor_children);put32(f.widget[0],0x100,512u);put32(f.widget[0],0x104,512u);
    CHECK(arm()==TNF_OK);ready();CHECK(tnf_snapshot(&observer,&proof)==TNF_OK);
    setup();put64(f.widget[0],0xF8,(uintptr_t)ancestor_children);put32(f.widget[0],0x100,513u);put32(f.widget[0],0x104,513u);
    CHECK(arm()==TNF_OK);pair(10);CHECK(tnf_snapshot(&observer,&proof)!=TNF_OK);
    setup();put32(f.widget[1],0x100,257u);put32(f.widget[1],0x104,257u);
    CHECK(arm()==TNF_OK);pair(10);CHECK(tnf_snapshot(&observer,&proof)!=TNF_OK);
    /* Typed reader failures remain distinct at the actual POST boundary. */
    const TnfResult outcomes[]={TNF_BUSY,TNF_IDENTITY,TNF_SEMANTIC_CHANGED,TNF_UNSUPPORTED,TNF_LIMIT};
    for(unsigned i=0;i<sizeof(outcomes)/sizeof(outcomes[0]);++i) {
        setup();CHECK(arm()==TNF_OK);pre(10);visited(10);f.semantic_failure=outcomes[i];post();
        CHECK(observer.callback_result[1]==outcomes[i] && !observer.ready);
        TnfWaitStamp stamp={0};CHECK(tnf_wait_hint(&observer,&stamp)==TNF_OK);
        CHECK(stamp.completed==1 && !stamp.ready && stamp.post_result==(unsigned)outcomes[i]);
    }
    CHECK(tnf_semantic_status(0)==TNF_UNSUPPORTED && tnf_semantic_status(1)==TNF_OK);
    CHECK(tnf_semantic_status(-1)==TNF_UNSUPPORTED && tnf_semantic_status(2)==TNF_UNSUPPORTED);
    CHECK(tnf_semantic_status(INT_MIN)==TNF_UNSUPPORTED);
    /* A failed consumer final2 revokes readiness, then requires two fresh
     * pairs. A concurrent owner sees the atomic invalidation before use. */
    setup();CHECK(arm()==TNF_OK);ready();CHECK(observer.ready);
    uint64_t window=observer.window_epoch;
    CHECK(tnf_revoke_snapshot(&observer)==TNF_SEMANTIC_CHANGED);
    CHECK(!observer.ready && !observer.prior_valid && !observer.pre_valid && observer.active &&
        observer.window_epoch==window);
    pair(20);CHECK(!observer.ready);pair(21);CHECK(tnf_snapshot(&observer,&proof)==TNF_OK);
    CHECK(tnf_enter(&observer));CHECK(tnf_revoke_snapshot(&observer)==TNF_BUSY);
    CHECK(observer.missed_callback==3);tnf_leave(&observer);
    TnfWaitStamp revoked={0};CHECK(tnf_wait_hint(&observer,&revoked)==TNF_OK && !revoked.ready);
    pair(22);CHECK(!observer.ready);pair(23);CHECK(tnf_snapshot(&observer,&proof)==TNF_OK);
    observer.dirty_sequence=UINT64_MAX;
    CHECK(tnf_revoke_snapshot(&observer)==TNF_LIMIT && !observer.ready && !observer.lock);
    /* Production callback wrapper: trace only the current request, never a
     * late callback into an inactive/different request's diagnostic store. */
    static TtdTrace diagnostic;
    setup();CHECK(arm()==TNF_OK);diagnostic.serial=f.origin.serial;observer.trace=&diagnostic;
    pre(10);visited(10);f.thread=78;post();
    CHECK(diagnostic.bucket[TTD_PRE][TTD_FRAME].calls==1);
    CHECK(diagnostic.bucket[TTD_POST][TTD_FRAME].first.clause==TTD_FRAME_THREAD);
    LONG64 recorded=diagnostic.bucket[TTD_POST][TTD_FRAME].calls;
    ++diagnostic.serial;post();CHECK(diagnostic.bucket[TTD_POST][TTD_FRAME].calls==recorded);
    --diagnostic.serial;observer.active=0;post();CHECK(diagnostic.bucket[TTD_POST][TTD_FRAME].calls==recorded);
    CHECK(!ttd_context.trace);
    printf("natural_frame checks=%u failures=%u\n",checks,failures);
    return failures?1:0;
}
