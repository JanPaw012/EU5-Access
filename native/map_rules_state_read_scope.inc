#ifndef EU5ACCESS_MAP_RULES_STATE_READ_SCOPE
#define EU5ACCESS_MAP_RULES_STATE_READ_SCOPE
/* Pure RPM only, no native action. Synthetic actor fixtures replace the
 * dependencies and exercise the original sample; the separate scope fixture
 * exercises this optimization with real RPM and injected dependency races. */
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
static BOOL mrr_finish(RdsScope *scope,BOOL valid,uintptr_t context) {
    unsigned frame=UINT32_MAX,updating=UINT32_MAX;
    for(unsigned i=0;i<scope->count;++i) {
        if(scope->range[i].at==context+0x4C4u && scope->range[i].bytes==2u)frame=i;
        if(scope->range[i].at==context+0x168u && scope->range[i].bytes==1u)updating=i;
    }
    BOOL checked=rds_finish(scope,valid);
#ifdef EU5ACCESS_LOBBY_READ_DIAGNOSTIC
    ldy_read.rds_reason=rds_last.reason;ldy_read.rds_index=rds_last.index;ldy_read.rds_pass=rds_last.pass;
#endif
    /* Only a changed frame/update byte is BUSY. A model/path/text/cache
     * mutation remains an unconfirmed source; no saved value may be used. */
    if(!checked && rds_last.reason==6u && (rds_last.index==frame || rds_last.index==updating))mgr_view_busy=TRUE;
#ifdef EU5ACCESS_LOBBY_READ_DIAGNOSTIC
    ldy_read.busy=!!mgr_view_busy;
#endif
    return checked;
}
static unsigned mgr_current_state(ULONG_PTR serial) {
#ifdef EU5ACCESS_LOBBY_READ_DIAGNOSTIC
    ldy_read=(LdyRead){.requested=serial,.job=mgr_job.serial};
#endif
    RdsScope *scope=rds_begin();if(!scope){mgr_view_busy=FALSE;return 0u;}
    unsigned state=0;BOOL checked=FALSE;
    __try {state=mgr_state_read_sample(serial);}
    __finally {checked=mrr_finish(scope,state!=0u,mgr_job.document.layout.proof.context);}
    if(!checked && rds_last.reason==2u)return mgr_state_read_sample(serial);
    return checked?state:0u;
}
#else
static unsigned mgr_current_state(ULONG_PTR serial) {return mgr_state_read_sample(serial);}
#endif
#endif
