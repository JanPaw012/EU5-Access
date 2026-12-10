/* Real scoped publication wrappers + RDS; synthetic outer read workers.
 * Mutation, unreadability, reentry, final-pass failure, capacity fallback
 * and clearing output are exercised here. Real public parsing/ancestry is
 * covered by map_country_panel_selftest and exact-byte live comparison.
 * No EU5, native game calls, input, NVDA or target writes. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct MapDocument {unsigned value;} MapDocument;
typedef struct MpCountrySource {unsigned value;} MpCountrySource;
typedef struct MpCountryPanelDocument {unsigned value;BOOL loaded;} MpCountryPanelDocument;
static unsigned checks,raw_reads,mutate_read,worker_calls,token;
static BOOL readable,worker_valid,large_document,raise_fault;
static unsigned char large[512u*1024u];
static BOOL fixture_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T size,SIZE_T *got) {
    (void)process;++raw_reads;if(raw_reads==mutate_read)++token;
    if(at==&token && size==sizeof(token)) {
        if(!readable){if(got)*got=0;return FALSE;}
        memcpy(out,&token,size);
    } else if((uintptr_t)at>=(uintptr_t)large && size<=sizeof(large) &&
              (uintptr_t)at-(uintptr_t)large<=sizeof(large)-size)memcpy(out,at,size);
    else {if(got)*got=0;return FALSE;}
    if(got)*got=size;return TRUE;
}
#define ReadProcessMemory fixture_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
static BOOL worker_read(unsigned *value) {
    ++worker_calls;
    for(unsigned i=0;i<40u;++i)if(!rds_read((uintptr_t)&token,value,sizeof(*value)))return FALSE;
    if(large_document && rds_current) {
        unsigned char scratch[4096];
        for(unsigned i=0;i<sizeof(large);i+=sizeof(scratch))
            if(!rds_read((uintptr_t)large+i,scratch,sizeof(scratch)))return FALSE;
    }
    if(raise_fault)RaiseException(0xE0421123u,0,0,NULL);
    return worker_valid;
}
static BOOL mpp_panel_document_pair(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelDocument *out) {
    (void)doc;(void)source;unsigned value=0;BOOL okay=worker_read(&value);
    out->value=value;out->loaded=TRUE;return okay;
}
static BOOL mpp_panel_item_sample(const MapDocument *doc,const MpCountrySource *source,
                                 const MpCountryPanelDocument *d,unsigned index,WCHAR *out,unsigned capacity) {
    (void)doc;(void)source;(void)d;(void)index;(void)capacity;
    unsigned value=0;BOOL okay=worker_read(&value);out[0]=(WCHAR)value;out[1]=0;return okay;
}
static BOOL mpp_panel_tab_sample(const MapDocument *doc,const MpCountrySource *source,
                                const MpCountryPanelDocument *d,unsigned index,WCHAR *out,unsigned capacity) {
    return mpp_panel_item_sample(doc,source,d,index,out,capacity);
}
#include "map_country_panel_read_scope.inc"
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line=%u: %s\n",(unsigned)__LINE__,#x);exit(1);}} while(0)
static void reset(void) {
    CHECK(!rds_current);raw_reads=mutate_read=worker_calls=0u;token=7u;
    readable=worker_valid=TRUE;large_document=raise_fault=FALSE;
}
static void check_publication(unsigned kind,BOOL expected) {
    MpCountryPanelDocument document;memset(&document,0xCC,sizeof(document));
    WCHAR text[8];for(unsigned i=0;i<8u;++i)text[i]=0xCCCCu;
    BOOL result=kind==0u?mpp_panel_snapshot(NULL,NULL,&document):
        kind==1u?mpp_panel_item_current(NULL,NULL,NULL,0u,text,8u):mpp_panel_tab_current(NULL,NULL,NULL,0u,text,8u);
    CHECK(result==expected && !rds_current);
    if(!kind)CHECK(expected?(document.value==token && document.loaded):(!document.value && !document.loaded));
    else CHECK(expected?(text[0]==token && !text[1]):!text[0]);
}
int main(void) {
    for(unsigned kind=0;kind<3u;++kind) {
        reset();check_publication(kind,TRUE);CHECK(raw_reads==3u && worker_calls==1u && !rds_last.reason);
        for(unsigned pass=1u;pass<=2u;++pass) {
            reset();mutate_read=pass+1u;check_publication(kind,FALSE);
            CHECK(rds_last.reason==6u && rds_last.pass==pass && worker_calls==1u);
        }
        reset();worker_valid=FALSE;check_publication(kind,FALSE);CHECK(worker_calls==1u && raw_reads==1u);
        reset();readable=FALSE;check_publication(kind,FALSE);CHECK(worker_calls==1u && raw_reads==1u);
        reset();large_document=TRUE;check_publication(kind,TRUE);CHECK(worker_calls==2u && rds_last.reason==2u);
        reset();large_document=TRUE;worker_valid=FALSE;check_publication(kind,FALSE);CHECK(worker_calls==2u);
        reset();raise_fault=TRUE;BOOL caught=FALSE;
        MpCountryPanelDocument doc={0};WCHAR text[8]={0};
        __try {
            if(!kind)(void)mpp_panel_snapshot(NULL,NULL,&doc);
            else if(kind==1u)(void)mpp_panel_item_current(NULL,NULL,NULL,0u,text,8u);
            else (void)mpp_panel_tab_current(NULL,NULL,NULL,0u,text,8u);
        } __except(EXCEPTION_EXECUTE_HANDLER) {caught=TRUE;}
        CHECK(caught && !rds_current && !doc.loaded && !text[0]);
        reset();RdsScope *outer=rds_begin();CHECK(outer!=NULL);worker_calls=0;
        BOOL result=!kind?mpp_panel_snapshot(NULL,NULL,&doc):kind==1u?
            mpp_panel_item_current(NULL,NULL,NULL,0u,text,8u):mpp_panel_tab_current(NULL,NULL,NULL,0u,text,8u);
        CHECK(!result && rds_current==outer && !worker_calls);CHECK(!rds_finish(outer,FALSE));
    }
    reset();CHECK(!mpp_panel_snapshot(NULL,NULL,NULL));
    CHECK(!mpp_panel_item_current(NULL,NULL,NULL,0u,NULL,8u));
    CHECK(!mpp_panel_tab_current(NULL,NULL,NULL,0u,NULL,8u));
    WCHAR small=L'x';CHECK(!mpp_panel_item_current(NULL,NULL,NULL,0u,&small,1u) && small==L'x');
    CHECK(!mpp_panel_tab_current(NULL,NULL,NULL,0u,&small,1u) && small==L'x');CHECK(!worker_calls && !rds_current);
    printf("MAP_COUNTRY_PANEL_SCOPE_SELFTEST %u PASS; native_calls=0\n",checks);return 0;
}
