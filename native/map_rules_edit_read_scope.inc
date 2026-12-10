#ifndef EU5ACCESS_MAP_RULES_EDIT_READ_SCOPE
#define EU5ACCESS_MAP_RULES_EDIT_READ_SCOPE
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
static BOOL mre_read(ULONG_PTR owner,const MrcRoot *expected,const MrcItem *item,MrcItem *out) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));
    mre_read_failure=MRE_READ_UNCONFIRMED;mgr_view_busy=FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL valid=FALSE,checked=FALSE;
    __try {valid=mre_item_read_pair(owner,expected,item,out);}
    __finally {checked=mrr_finish(scope,valid,expected?expected->view.context:0u);if(!checked)SecureZeroMemory(out,sizeof(*out));}
    if(!checked && rds_last.reason==2u) {
        valid=FALSE;
        __try {valid=mre_item_read_pair(owner,expected,item,out);}
        __finally {if(!valid)SecureZeroMemory(out,sizeof(*out));}
        return valid;
    }
    mre_read_failure=checked?0u:mgr_view_busy?MRE_READ_BUSY:MRE_READ_UNCONFIRMED;
    return checked;
}
static BOOL mre_document(ULONG_PTR owner,MrcDocument *out) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));mgr_view_busy=FALSE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL valid=FALSE,checked=FALSE;
    __try {valid=mre_document_read_pair(owner,out);}
    __finally {checked=mrr_finish(scope,valid,valid?out->root.view.context:0u);if(!checked)SecureZeroMemory(out,sizeof(*out));}
    if(!checked && rds_last.reason==2u) {
        valid=FALSE;
        __try {valid=mre_document_read_pair(owner,out);}
        __finally {if(!valid)SecureZeroMemory(out,sizeof(*out));}
        return valid;
    }
    return checked;
}
#else
static BOOL mre_read(ULONG_PTR owner,const MrcRoot *expected,const MrcItem *item,MrcItem *out) {
    return mre_item_read_pair(owner,expected,item,out);
}
static BOOL mre_document(ULONG_PTR owner,MrcDocument *out) {return mre_document_read_pair(owner,out);}
#endif
#endif
