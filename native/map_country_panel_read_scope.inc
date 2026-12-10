#ifndef EU5ACCESS_MAP_COUNTRY_PANEL_READ_SCOPE
#define EU5ACCESS_MAP_COUNTRY_PANEL_READ_SCOPE
/* Only pure public-panel RPM/parser work belongs in these scopes. Keep the
 * existing double samples and all their identity/visibility/model guards.
 * Finalization rereads every dependency twice live before publication;
 * a changed/unreadable dependency clears the result. A large document that
 * exceeds the optimization's bounded capacity uses the original full live
 * reader afresh; no previous sample is reused. No scope/cache spans
 * an action, native call, frame, or the next key. Nested entry refuses.
 * The tooltip adapter uses the _sample workers inside its own wider scope. */
static BOOL mpp_panel_snapshot(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelDocument *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL valid=FALSE,checked=FALSE;
    __try {valid=mpp_panel_document_pair(doc,source,out);}
    __finally {checked=rds_finish(scope,valid);if(!checked)SecureZeroMemory(out,sizeof(*out));}
    if(!checked && rds_last.reason==2u) {
        valid=FALSE;
        __try {valid=mpp_panel_document_pair(doc,source,out);}
        __finally {if(!valid)SecureZeroMemory(out,sizeof(*out));}
        return valid;
    }
    return checked;
}
static BOOL mpp_panel_item_current(const MapDocument *doc,const MpCountrySource *source,
                                  const MpCountryPanelDocument *d,unsigned index,WCHAR *out,unsigned capacity) {
    if(!out || capacity<2u)return FALSE;out[0]=0;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL valid=FALSE,checked=FALSE;
    __try {valid=mpp_panel_item_sample(doc,source,d,index,out,capacity);}
    __finally {checked=rds_finish(scope,valid);if(!checked)SecureZeroMemory(out,(SIZE_T)capacity*sizeof(*out));}
    if(!checked && rds_last.reason==2u) {
        valid=FALSE;
        __try {valid=mpp_panel_item_sample(doc,source,d,index,out,capacity);}
        __finally {if(!valid)SecureZeroMemory(out,(SIZE_T)capacity*sizeof(*out));}
        return valid;
    }
    return checked;
}
static BOOL mpp_panel_tab_current(const MapDocument *doc,const MpCountrySource *source,
                                 const MpCountryPanelDocument *d,unsigned tab,WCHAR *out,unsigned capacity) {
    if(!out || capacity<2u)return FALSE;out[0]=0;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL valid=FALSE,checked=FALSE;
    __try {valid=mpp_panel_tab_sample(doc,source,d,tab,out,capacity);}
    __finally {checked=rds_finish(scope,valid);if(!checked)SecureZeroMemory(out,(SIZE_T)capacity*sizeof(*out));}
    if(!checked && rds_last.reason==2u) {
        valid=FALSE;
        __try {valid=mpp_panel_tab_sample(doc,source,d,tab,out,capacity);}
        __finally {if(!valid)SecureZeroMemory(out,(SIZE_T)capacity*sizeof(*out));}
        return valid;
    }
    return checked;
}
#endif
