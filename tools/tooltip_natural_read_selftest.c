/* Run only the existing actual natural-reader fixtures. Reuse their engine
 * setup without invoking the unrelated engine main. No EU5/game calls,
 * HWND input, native Show/Hide or installation. */
#define main tooltip_read_unused_engine_main
#include "tooltip_engine_selftest.c"
#undef main
int main(void) {
    unsigned checked=0,failed=0;
    test_tooltip_natural_read(&checked,&failed);
    TnrContext *reader=calloc(1,sizeof(*reader));TnfSemantic sample={0};
    if(!reader)return 2;
    ++checked;if(tnf_semantic_status(tnr_semantic_sample_typed(NULL,0,0,0,&sample))!=TNF_IDENTITY)++failed;
    reader->lock=1;reader->reason=TNR_REASON_MODEL;
    ++checked;if(tnf_semantic_status(tnr_semantic_sample_typed(reader,0,0,0,&sample))!=TNF_BUSY ||
        reader->reason!=TNR_REASON_MODEL || reader->lock!=1)++failed;
    reader->lock=0;
    ++checked;if(tnf_semantic_status(tnr_semantic_sample_typed(reader,0,0,0,&sample))!=TNF_SEMANTIC_CHANGED)++failed;
    const LONG transient[]={TNR_REASON_CLASS,TNR_REASON_TEXT,TNR_REASON_MODEL,TNR_REASON_PROPERTY};
    for(unsigned i=0;i<sizeof(transient)/sizeof(transient[0]);++i) {
        (void)tnr_fail(reader,transient[i]);
        ++checked;if(reader->failure_result!=TNF_SEMANTIC_CHANGED)++failed;
    }
    (void)tnr_fail(reader,TNR_REASON_SOURCE);
    ++checked;if(reader->failure_result!=TNF_IDENTITY)++failed;
    free(reader);
    printf("tooltip_natural_read_selftest %u checks %u failures\n",checked,failed);
    return failed?1:0;
}
