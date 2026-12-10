#ifndef EU5ACCESS_TOOLTIP_TRACE_FORMAT
#define EU5ACCESS_TOOLTIP_TRACE_FORMAT
/* Version 2 numeric-only lines. Values named *_ticks are inclusive QPC
 * durations, interpreted with the receipt's frequency. No text/hash payload. */
#include "tooltip_trace.h"
#include <stdio.h>
#define TTD_LINE_CAPACITY 1024u
static unsigned ttd_bucket_format(char *out,size_t capacity,uint64_t serial,unsigned phase,unsigned site,const TtdBucket *b) {
    if(out && capacity)out[0]=0;
    if(!out || !capacity || !serial || !b || phase>=TTD_PHASES || site>=TTD_SITES)return 0;
    int n=snprintf(out,capacity,
        "v=2 stage=scope serial=%llu phase=%u site=%u calls=%llu scopes=%llu nested=%llu proofs=%llu unscoped=%llu early=%llu memo=%llu scope_ticks=%llu proof_ticks=%llu semantic_ticks=%llu final_ticks=%llu ranges=%llu bytes=%llu max_proofs=%llu max_ranges=%llu failures=%llu dropped=%llu\r\n",
        (unsigned long long)serial,phase,site,(unsigned long long)b->calls,(unsigned long long)b->scopes,
        (unsigned long long)b->nested,(unsigned long long)b->proofs,(unsigned long long)b->unscoped,
        (unsigned long long)b->early,(unsigned long long)b->memo,(unsigned long long)b->scope_ticks,
        (unsigned long long)b->proof_ticks,(unsigned long long)b->semantic_ticks,(unsigned long long)b->final_ticks,
        (unsigned long long)b->ranges,(unsigned long long)b->bytes,(unsigned long long)b->max_proofs,
        (unsigned long long)b->max_ranges,(unsigned long long)b->failures,(unsigned long long)b->dropped);
    if(n<=0 || (size_t)n>=capacity){out[0]=0;return 0;}return (unsigned)n;
}
static unsigned ttd_failure_format(char *out,size_t capacity,uint64_t serial,unsigned phase,unsigned site,unsigned last,const TtdFailure *f) {
    if(out && capacity)out[0]=0;
    if(!out || !capacity || !serial || !f || !f->clause || phase>=TTD_PHASES || site>=TTD_SITES || last>3u)return 0;
    int n=snprintf(out,capacity,
        "v=2 stage=failure serial=%llu phase=%u site=%u last=%u scope=%llu epoch=%llu frame=%u clause=%u detail=%u result=%u node=%u vt=%llx rds_reason=%u rds_index=%u rds_pass=%u property=%u category=%u reader_step=%u\r\n",
        (unsigned long long)serial,phase,site,last,(unsigned long long)f->scope,(unsigned long long)f->epoch,
        f->frame,f->clause,f->detail,f->result,f->node,(unsigned long long)f->vtable,f->rds_reason,f->rds_index,f->rds_pass,
        f->property,f->category,f->reader_step);
    if(n<=0 || (size_t)n>=capacity){out[0]=0;return 0;}return (unsigned)n;
}
#endif
