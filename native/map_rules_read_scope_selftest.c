/* Production scope wrappers, real own-process RPM and dependency races.
 * Pure backend boundaries are substituted; no EU5, event or rule mutation. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "read_dependency_scope.inc"
#define read_exact rds_read
typedef struct MrcRoot {struct {uintptr_t context;} view;} MrcRoot;
typedef struct MrcItem {unsigned value;BOOL loaded;} MrcItem;
typedef struct MrcDocument {MrcRoot root;MrcItem item;BOOL loaded;} MrcDocument;
static struct {struct {struct {struct {uintptr_t context;}proof;}layout;}document;} mgr_job;
static BOOL mgr_view_busy;
enum {MRE_READ_UNCONFIRMED=1,MRE_READ_BUSY};
static unsigned mre_read_failure;
static unsigned char context[0x500];
static unsigned model;
static unsigned calls,mode,native_calls;
enum {FAIL_SAMPLE=1,CHANGE_MODEL,CHANGE_FRAME,CHANGE_UPDATE,THROW_SAMPLE,CAPACITY_SAMPLE,REENTER_SAMPLE,FAIL_AFTER_OUTPUT,CAPACITY_FAIL_AFTER_OUTPUT};
static BOOL sample(void) {
    ++calls;mgr_view_busy=FALSE;uint16_t frame=0;unsigned char updating=0;unsigned value=0,again=0;
    if(!read_exact((uintptr_t)context+0x4C4u,&frame,2) || !read_exact((uintptr_t)context+0x168u,&updating,1) ||
       !read_exact((uintptr_t)&model,&value,4) || !read_exact((uintptr_t)&model,&again,4) || value!=again)return FALSE;
    if(updating&8u){mgr_view_busy=TRUE;return FALSE;}
    if(mode==FAIL_SAMPLE)return FALSE;
    if(mode==CHANGE_MODEL)++model;
    if(mode==CHANGE_FRAME)++context[0x4C4];
    if(mode==CHANGE_UPDATE)context[0x168]=8u;
    if(mode==THROW_SAMPLE)RaiseException(0xE0655001u,0,0,NULL);
    if((mode==CAPACITY_SAMPLE || mode==CAPACITY_FAIL_AFTER_OUTPUT) && rds_current){rds_current->failed=TRUE;rds_current->failure=2u;return FALSE;}
    if(mode==REENTER_SAMPLE){RdsScope *inner=rds_begin();if(inner)return FALSE;}
    return TRUE;
}
static unsigned mgr_state_read_sample(ULONG_PTR serial){return serial && sample()?2u:0u;}
#include "map_rules_state_read_scope.inc"
static BOOL mre_item_read_pair(ULONG_PTR owner,const MrcRoot *root,const MrcItem *expected,MrcItem *out) {
    (void)root;mre_read_failure=MRE_READ_UNCONFIRMED;
    if(!owner || !expected || !out || !sample())return FALSE;
    *out=(MrcItem){model,TRUE};return mode!=FAIL_AFTER_OUTPUT && mode!=CAPACITY_FAIL_AFTER_OUTPUT;
}
static BOOL mre_document_read_pair(ULONG_PTR owner,MrcDocument *out) {
    if(!owner || !out || !sample())return FALSE;
    out->root.view.context=(uintptr_t)context;out->item=(MrcItem){model,TRUE};out->loaded=TRUE;return mode!=FAIL_AFTER_OUTPUT && mode!=CAPACITY_FAIL_AFTER_OUTPUT;
}
#include "map_rules_edit_read_scope.inc"
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;printf("FAIL line=%u\n",__LINE__);}}while(0)
static void reset(unsigned next_mode) {
    ZeroMemory(context,sizeof(context));model=7u;calls=0;mode=next_mode;mgr_view_busy=FALSE;mre_read_failure=0;
    mgr_job.document.layout.proof.context=(uintptr_t)context;
}
int main(void) {
    MrcRoot root={0};root.view.context=(uintptr_t)context;MrcItem expected={7u,TRUE},out={0};MrcDocument document={0};
    reset(0);CHECK(mgr_current_state(17u)==2u);CHECK(calls==1u && !rds_current && rds_last.reason==0u);
    reset(0);CHECK(mre_read(17u,&root,&expected,&out));CHECK(out.loaded && out.value==7u && !mre_read_failure && !rds_current);
    reset(0);CHECK(mre_document(17u,&document));CHECK(document.loaded && document.item.value==7u && !rds_current);
    for(unsigned bad=FAIL_SAMPLE;bad<=CHANGE_UPDATE;++bad) {
        reset(bad);CHECK(mgr_current_state(17u)==0u);CHECK(!rds_current);
        CHECK(mgr_view_busy==(bad==CHANGE_FRAME || bad==CHANGE_UPDATE));
        reset(bad);memset(&out,0xA5,sizeof(out));CHECK(!mre_read(17u,&root,&expected,&out));
        MrcItem zero={0};CHECK(!memcmp(&out,&zero,sizeof(out)) && !rds_current);
        CHECK(mre_read_failure==((bad==CHANGE_FRAME || bad==CHANGE_UPDATE)?MRE_READ_BUSY:MRE_READ_UNCONFIRMED));
        reset(bad);memset(&document,0xA5,sizeof(document));CHECK(!mre_document(17u,&document));
        MrcDocument empty={0};CHECK(!memcmp(&document,&empty,sizeof(document)) && !rds_current);
    }
    reset(0);context[0x168]=8u;CHECK(!mre_read(17u,&root,&expected,&out));CHECK(mre_read_failure==MRE_READ_BUSY && !out.loaded);
    reset(CAPACITY_SAMPLE);CHECK(mgr_current_state(17u)==2u);CHECK(calls==2u && !rds_current);
    reset(CAPACITY_SAMPLE);CHECK(mre_read(17u,&root,&expected,&out));CHECK(calls==2u && out.loaded && !rds_current);
    reset(CAPACITY_SAMPLE);CHECK(mre_document(17u,&document));CHECK(calls==2u && document.loaded && !rds_current);
    for(unsigned bad=FAIL_AFTER_OUTPUT;bad<=CAPACITY_FAIL_AFTER_OUTPUT;++bad) {
        reset(bad);CHECK(!mre_read(17u,&root,&expected,&out));CHECK(!out.loaded && !out.value && !rds_current);
        reset(bad);CHECK(!mre_document(17u,&document));CHECK(!document.loaded && !document.item.loaded && !rds_current);
    }
    reset(0);RdsScope *outer=rds_begin();CHECK(outer!=NULL);CHECK(!mre_read(17u,&root,&expected,&out));CHECK(!out.loaded && !calls && rds_current==outer);
    CHECK(!rds_finish(outer,FALSE));reset(REENTER_SAMPLE);CHECK(mre_document(17u,&document));CHECK(!rds_current);
    for(unsigned kind=0;kind<3u;++kind) {
        reset(THROW_SAMPLE);BOOL caught=FALSE;
        __try {if(kind==0)(void)mgr_current_state(17u);if(kind==1)(void)mre_read(17u,&root,&expected,&out);if(kind==2)(void)mre_document(17u,&document);}
        __except(EXCEPTION_EXECUTE_HANDLER){caught=TRUE;}
        CHECK(caught && !rds_current); /* finalizers release even on a fault */
    }
    CHECK(!native_calls);printf("map_rules_read_scope: %u checks, %u failures\n",checks,failures);return failures?1:0;
}
