#ifndef EU5ACCESS_MAP_OVERVIEW_READ_SCOPE
#define EU5ACCESS_MAP_OVERVIEW_READ_SCOPE
/* Pure RPM only. Each existing pre/post getter check owns and FINISHES its
 * scope before returning: native GetConcept/GetName/free never run inside
 * a scope. Both final live passes include all source/model/path dependencies.
 * Capacity exhaustion alone uses the old complete live reader afresh. */
static BOOL mco_snapshot(const MapDocument *doc,const MpCountrySource *source,
                         const MpCountryPanelDocument *panel,McoCatalogue *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL valid=FALSE,checked=FALSE;
    __try {valid=mco_catalogue_pair(doc,source,panel,out);}
    __finally {checked=rds_finish(scope,valid);if(!checked)SecureZeroMemory(out,sizeof(*out));}
    if(!checked && rds_last.reason==2u) {
        valid=FALSE;
        __try {valid=mco_catalogue_pair(doc,source,panel,out);}
        __finally {if(!valid)SecureZeroMemory(out,sizeof(*out));}
        return valid;
    }
    return checked;
}
static BOOL mco_entry_current(const MapDocument *doc,const MpCountrySource *source,
                              const MpCountryPanelDocument *panel,const McoCatalogue *catalogue,unsigned index) {
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL valid=FALSE,checked=FALSE;
    __try {valid=mco_entry_sample(doc,source,panel,catalogue,index);}
    __finally {checked=rds_finish(scope,valid);}
    if(!checked && rds_last.reason==2u)return mco_entry_sample(doc,source,panel,catalogue,index);
    return checked;
}
#endif
