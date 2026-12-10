#include <stdio.h>
#include <stdlib.h>
#include "../native/tooltip_trace_format.inc"
#include "../native/lobby_widget_diagnostic.h"
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL %u line%d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned reads,mutate_at;static unsigned char widget[0x300];
static int owned_read(void *opaque,uintptr_t at,void *out,size_t bytes) {
    (void)opaque;++reads;
    if(at<(uintptr_t)widget || at+bytes>(uintptr_t)widget+sizeof(widget))return 0;
    CHECK(at+bytes<=(uintptr_t)widget+0x1A8); /* Never body/editor +3C8. */
    memcpy(out,(void *)at,bytes);if(reads==mutate_at)((unsigned char *)out)[0]^=1;return 1;
}
int main(void) {
    TtdTrace *trace=calloc(1,sizeof(*trace));CHECK(trace);trace->serial=42;
    TtdContext saved=ttd_enter(trace,TTD_POST,TTD_FRAME,3);
    ttd_scope_begin();uint64_t begin=ttd_clock();ttd_proof_end(ttd_proof_begin(),TRUE);
    for(unsigned i=0;i<200;++i)ttd_memo();
    ttd_context.node=12;ttd_context.property=774;ttd_context.reader_step=23;
    ttd_fail(TTD_READER_REASON,4,0,0,0,0);
    ttd_fail(TTD_FRAME_SEMANTIC,1,0,0,0,0); /* Keep specific last cause. */
    ttd_fail(TTD_SCOPE_FINAL,0,0,6,17,2); /* Independent completion cause. */
    ttd_scope_end(begin,1,300,2000);
    TtdBucket *b=ttd_bucket();
    CHECK(b->proofs==1 && b->memo==200 && b->max_proofs==1 && b->unscoped==0);
    CHECK(b->first.clause==TTD_READER_REASON && b->last.clause==TTD_READER_REASON);
    CHECK(b->last.property==774 && b->last.reader_step==23 && b->last.node==12);
    CHECK(b->boundary_last.rds_reason==6 && b->boundary_last.rds_pass==2);
    ttd_fail(TTD_ENV,12,0,0,0,0);
    CHECK(b->last.clause==TTD_READER_REASON && b->boundary_first.clause==TTD_SCOPE_FINAL &&
        b->boundary_last.clause==TTD_ENV); /* A late deadline never erases reader cause. */
    b->lock=1;ttd_fail(TTD_ENV,1,0,0,0,0);b->lock=0;CHECK(b->dropped==1);
    char text[1024];CHECK(ttd_bucket_format(text,sizeof(text),42,TTD_POST,TTD_FRAME,b));
    CHECK(strstr(text,"proofs=1 ") && strstr(text,"memo=200 "));
    CHECK(!ttd_bucket_format(text,4,42,TTD_POST,TTD_FRAME,b) && !text[0]);
    CHECK(ttd_failure_format(text,sizeof(text),42,TTD_POST,TTD_FRAME,3,&b->boundary_last));
    CHECK(strstr(text,"clause=1 "));
    ttd_leave(saved);CHECK(!ttd_bucket());
    saved=ttd_enter(trace,TTD_OUTSIDE,TTD_SOURCE,0);
    ttd_early(1);CHECK(ttd_bucket()->proofs==0 && ttd_bucket()->early==1);
    ttd_proof_end(ttd_proof_begin(),FALSE);CHECK(ttd_bucket()->unscoped==1);
    ttd_leave(saved);
    memset(trace,0,sizeof(*trace));trace->serial=43;
    saved=ttd_enter(trace,TTD_POST,TTD_FRAME,4);CHECK(!ttd_bucket()->proofs && !ttd_bucket()->first.clause);
    ttd_context.frame=123;ttd_context.node=7;ttd_scope_begin();
    ttd_fail(TTD_READER_REASON,6u,0,0,0,0);
    ttd_context.reader_step=35;ttd_context.category=393;ttd_context.property=4;
    ttd_fail(TTD_MODEL_DETAIL,35u,258u,0,0,0);
    b=ttd_bucket();
    CHECK(b->first.clause==TTD_MODEL_DETAIL && b->first.category==393 &&
        b->first.property==4 && b->first.result==258u);
    /* The next callback's absent PRE may replace LAST, but not the original
     * precise model clause. This reproduces both AD9C Diplomacy reports. */
    ttd_context.frame=124;ttd_context.scope=0;
    ttd_fail(TTD_FRAME_PRE_MISSING,0,9u,0,0,0);
    CHECK(b->last.clause==TTD_FRAME_PRE_MISSING && b->first.clause==TTD_MODEL_DETAIL &&
        b->first.frame==123 && b->first.reader_step==35);
    CHECK(ttd_failure_format(text,sizeof(text),43,TTD_POST,TTD_FRAME,0,&b->first) &&
        strstr(text,"clause=20 ") && strstr(text,"category=393 "));
    ttd_leave(saved);
    /* A detail from a different scope/epoch/frame/node cannot decorate an
     * unrelated first generic cause. A new request starts with empty slots. */
    for(unsigned mismatch=0;mismatch<4;++mismatch) {
        memset(trace,0,sizeof(*trace));trace->serial=44u+mismatch;
        saved=ttd_enter(trace,TTD_POST,TTD_FRAME,1);ttd_scope_begin();
        ttd_fail(TTD_READER_REASON,6u,0,0,0,0);
        if(mismatch==0)++ttd_context.scope;
        if(mismatch==1)++ttd_context.epoch;
        if(mismatch==2)++ttd_context.frame;
        if(mismatch==3)++ttd_context.node;
        ttd_fail(TTD_MODEL_DETAIL,35u,259u,0,0,0);
        CHECK(ttd_bucket()->first.clause==TTD_READER_REASON);
        ttd_leave(saved);
    }
    free(trace);
    uintptr_t vt=0x12345678;memcpy(widget,&vt,8);
    memcpy(widget+0x198,"cooltip",8);widget[0x1A7]=7;
    LwdSample sample;reads=0;lwd_sample(owned_read,NULL,(uintptr_t)widget,(uintptr_t)widget,&sample);
    CHECK(sample.state==1 && sample.count==1 && sample.name_known && sample.name_length==7);
    CHECK(sample.node[0].vt==vt && reads==12); /* Four dependencies, sample+final2. */
    for(unsigned i=5;i<=12;++i){reads=0;mutate_at=i;lwd_sample(owned_read,NULL,(uintptr_t)widget,(uintptr_t)widget,&sample);CHECK(!sample.state);}
    mutate_at=0;widget[0x1A7]=15;reads=0;
    lwd_sample(owned_read,NULL,(uintptr_t)widget,(uintptr_t)widget,&sample);
    CHECK(sample.state==1 && !sample.name_known); /* Invalid CString is unavailable. */
    printf("TOOLTIP_TRACE_PASS checks=%u\n",checks);return 0;
}
