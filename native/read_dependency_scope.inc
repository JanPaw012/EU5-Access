#ifndef EU5ACCESS_READ_DEPENDENCY_SCOPE
#define EU5ACCESS_READ_DEPENDENCY_SCOPE
/* An opt-in, per-thread scope for pure RPM source proofs. Repeated reads
 * share one immutable sample; finish rereads EVERY dependency twice and
 * refuses any difference. It never spans a native call, action, or frame.
 * No data survives finish. Other threads use ordinary live RPM. */
#define RDS_RANGE_LIMIT 8192u
#define RDS_SLOT_LIMIT 16384u
#define RDS_BYTE_LIMIT (512u*1024u)
#define RDS_READ_LIMIT 8193u
/* stride0 is the ordinary contiguous read. An opt-in strided range packs
 * uint64 metadata only; bytes is its packed length. No gap is sampled. */
typedef struct RdsRange {uintptr_t at;unsigned bytes,offset;BOOL readable;unsigned stride;} RdsRange;
typedef struct RdsScope {
    RdsRange range[RDS_RANGE_LIMIT];
    unsigned slot[RDS_SLOT_LIMIT];
    unsigned char value[RDS_BYTE_LIMIT];
    unsigned count,bytes,failure;BOOL failed;
} RdsScope;
static _Thread_local RdsScope *rds_current;
typedef struct RdsDiagnostic {unsigned ranges,bytes,reason,index,pass;} RdsDiagnostic;
static _Thread_local RdsDiagnostic rds_last;
static BOOL rds_raw(uintptr_t at,void *out,SIZE_T size) {
    SIZE_T got=0;
    return ReadProcessMemory(GetCurrentProcess(),(LPCVOID)at,out,size,&got) && got==size;
}
static BOOL rds_raw_range(uintptr_t at,void *out,SIZE_T size,unsigned stride) {
    if(!stride)return rds_raw(at,out,size);
    for(SIZE_T i=0;i<size/8u;++i)
        if(!rds_raw(at+i*stride,(unsigned char *)out+i*8u,8u))return FALSE;
    return TRUE;
}
static BOOL rds_capture(uintptr_t at,void *out,SIZE_T size,unsigned stride) {
    RdsScope *s=rds_current;
    if(!s)return rds_raw_range(at,out,size,stride);
    if(!size)return rds_raw(at,out,size);
    if(s->failed || !out || !size || size>RDS_READ_LIMIT || at>UINTPTR_MAX-size) {
        s->failed=TRUE;if(!s->failure)s->failure=1u;return FALSE;
    }
    uintptr_t mixed=at^(at>>17u)^((uintptr_t)size*UINT64_C(0x9e3779b97f4a7c15))^
        ((uintptr_t)stride*UINT64_C(0x85ebca6b));
    unsigned slot=(unsigned)mixed&(RDS_SLOT_LIMIT-1u);
    for(unsigned tries=0;tries<RDS_SLOT_LIMIT;++tries,slot=(slot+1u)&(RDS_SLOT_LIMIT-1u)) {
        unsigned stored=s->slot[slot];
        if(!stored) {
            if(s->count==RDS_RANGE_LIMIT || size>RDS_BYTE_LIMIT-s->bytes) {s->failed=TRUE;s->failure=2u;return FALSE;}
            BOOL read=rds_raw_range(at,out,size,stride);unsigned index=s->count++;
            s->range[index]=(RdsRange){at,(unsigned)size,s->bytes,read,stride};s->slot[slot]=index+1u;
            /* Optional representation probes may legitimately be unreadable.
             * Pin that outcome too; finish must observe failure again. */
            if(read){memcpy(s->value+s->bytes,out,size);s->bytes+=(unsigned)size;}
            return read;
        }
        const RdsRange *r=&s->range[stored-1u];
        if(r->at==at && r->bytes==size && r->stride==stride) {
            if(r->readable)memcpy(out,s->value+r->offset,size);return r->readable;
        }
    }
    s->failed=TRUE;s->failure=4u;return FALSE;
}
static BOOL rds_read(uintptr_t at,void *out,SIZE_T size) {return rds_capture(at,out,size,0u);}
/* Bounded metadata IDs, not a bulk read of native closures. All selected
 * uint64 values are remembered and freshly reread in BOTH final passes.
 * This saves dependency slots, never skips a dependency or extends a scope. */
static BOOL rds_read_u64_stride(uintptr_t at,unsigned stride,unsigned count,uint64_t *out) {
    if(!out || !count || count>RDS_READ_LIMIT/8u || stride<8u || at>UINTPTR_MAX-8u ||
       (uintptr_t)(count-1u)>(UINTPTR_MAX-at-8u)/stride) {
        if(rds_current){rds_current->failed=TRUE;if(!rds_current->failure)rds_current->failure=1u;}
        return FALSE;
    }
    return rds_capture(at,out,(SIZE_T)count*8u,stride);
}
static RdsScope *rds_begin(void) {
    if(rds_current)return NULL; /* Reentrancy must never borrow another proof. */
    RdsScope *s=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*s));
    if(s)rds_current=s;return s;
}
static BOOL rds_finish(RdsScope *s,BOOL valid) {
    if(!s || rds_current!=s)return FALSE;
    rds_current=NULL;BOOL okay=valid && !s->failed && s->count;
    rds_last=(RdsDiagnostic){s->count,s->bytes,s->failure?s->failure:valid?0u:5u,0u,0u};
    unsigned char fresh[RDS_READ_LIMIT];
    for(unsigned pass=0;okay && pass<2u;++pass)
        for(unsigned i=0;i<s->count;++i) {
            const RdsRange *r=&s->range[i];
            BOOL read=rds_raw_range(r->at,fresh,r->bytes,r->stride);
            if(read!=r->readable || (read && memcmp(fresh,s->value+r->offset,r->bytes))) {
                okay=FALSE;rds_last.reason=6u;rds_last.index=i;rds_last.pass=pass+1u;break;
            }
        }
    SecureZeroMemory(fresh,sizeof(fresh));SecureZeroMemory(s,sizeof(*s));HeapFree(GetProcessHeap(),0,s);
    return okay;
}
#endif
