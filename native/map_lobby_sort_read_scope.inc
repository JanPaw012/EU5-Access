#ifndef EU5ACCESS_MAP_LOBBY_SORT_READ_SCOPE
#define EU5ACCESS_MAP_LOBBY_SORT_READ_SCOPE
/* Read-only classification, using the existing Rules idle-frame contract.
 * A BUSY sample is discarded in full. Only a freshly proved idle source
 * may later be published; this helper never retries or authorizes input. */
enum {MLS_READ_UNCONFIRMED=0,MLS_READ_BUSY,MLS_READ_READY};
static _Thread_local unsigned mls_read_failure;
static unsigned mls_read_scope_finish(RdsScope *scope,BOOL provisional,uintptr_t context,BOOL view_busy) {
    unsigned frame=UINT32_MAX,updating=UINT32_MAX;
    BOOL explicit_busy=!provisional && view_busy;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    if(!scope)return MLS_READ_UNCONFIRMED;
    if(scope->failed)explicit_busy=FALSE;
    if(context && context<=UINTPTR_MAX-0x4C6u)for(unsigned i=0;i<scope->count;++i) {
        if(scope->range[i].at==context+0x4C4u && scope->range[i].bytes==2u)frame=i;
        if(scope->range[i].at==context+0x168u && scope->range[i].bytes==1u)updating=i;
    }
#else
    (void)context;(void)frame;(void)updating;
#endif
    BOOL checked=rds_finish(scope,provisional);
    if(checked)return MLS_READ_READY;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    if(rds_last.reason==6u && (rds_last.index==frame || rds_last.index==updating))return MLS_READ_BUSY;
    if(explicit_busy && rds_last.reason==5u)return MLS_READ_BUSY;
#else
    if(explicit_busy)return MLS_READ_BUSY;
#endif
    return MLS_READ_UNCONFIRMED;
}
#endif
