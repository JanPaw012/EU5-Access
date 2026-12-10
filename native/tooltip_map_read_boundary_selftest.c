/* Actual scope runner/RDS over owned memory. No EU5, game/native callbacks,
 * input, UI, speech, profile values or process outside this fixture. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks,reads,mutate_read,environment_calls,samples;
static unsigned fixture_value=7u;
static BOOL environment_ok=TRUE,lose_environment,sample_ok=TRUE,reenter,raise_sample;
static BOOL fixture_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T size,SIZE_T *got) {
    if(at==&fixture_value && ++reads==mutate_read)fixture_value^=1u;
    return ReadProcessMemory(process,at,out,size,got);
}
#define ReadProcessMemory fixture_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
#include "tooltip_map_read_boundary.inc"
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line%u: %s\n",(unsigned)__LINE__,#x);exit(1);}}while(0)
static int owner,foreign;
static int memo_payload;
static uint64_t observed_epoch;
static BOOL environment(void *opaque) {
    CHECK(opaque==&owner);++environment_calls;
    return environment_ok && !(lose_environment && environment_calls>2u);
}
static BOOL sample(void *opaque) {
    CHECK(opaque==&owner);++samples;
    CHECK(tta_map_boundary_token(&owner)==rds_current && rds_current);
    CHECK(!tta_map_boundary_token(&foreign));
    if(reenter)CHECK(!tta_map_boundary_run(&owner,environment,sample,&owner));
    unsigned value=0;
    for(unsigned i=0;i<8u;++i)CHECK(rds_read((uintptr_t)&fixture_value,&value,4u) && value==7u);
    if(raise_sample)RaiseException(0xE0420001u,0,0,NULL);
    return sample_ok;
}
static void reset(void) {
    CHECK(!rds_current && !tta_map_boundary_token(&owner) && !tta_map_boundary_scope.owner);
    reads=mutate_read=environment_calls=samples=0;fixture_value=7u;
    environment_ok=sample_ok=TRUE;lose_environment=reenter=raise_sample=FALSE;
}
static DWORD WINAPI foreign_thread(void *unused) {
    (void)unused;
    uint64_t epoch=99u;
    return !rds_current && !tta_map_boundary_token(&owner) && !tta_map_boundary_scope.owner &&
        !tta_map_boundary_memo(&owner,NULL,&epoch) && !epoch?0u:1u;
}
static BOOL isolation_sample(void *opaque) {
    CHECK(sample(opaque));HANDLE thread=CreateThread(NULL,0,foreign_thread,NULL,0,NULL);
    CHECK(thread!=NULL && WaitForSingleObject(thread,5000u)==WAIT_OBJECT_0);
    DWORD result=1u;CHECK(GetExitCodeThread(thread,&result) && !result);CloseHandle(thread);return TRUE;
}
static BOOL memo_sample(void *opaque) {
    CHECK(sample(opaque));uint64_t epoch=0,foreign_epoch=99u;
    CHECK(tta_map_boundary_memo(&owner,rds_current,&epoch)==&memo_payload && epoch);
    if(observed_epoch)CHECK(epoch==observed_epoch);else observed_epoch=epoch;
    CHECK(!tta_map_boundary_memo(&foreign,rds_current,&foreign_epoch) && !foreign_epoch);
    CHECK(!tta_map_boundary_memo(&owner,(RdsScope *)&foreign,&foreign_epoch) && !foreign_epoch);
    CHECK(!tta_map_boundary_memo(&owner,rds_current,NULL));
    return TRUE;
}
static BOOL capacity_sample(void *opaque) {
    static uint64_t fields[RDS_RANGE_LIMIT+1u];uint64_t value=0;(void)opaque;++samples;
    for(unsigned i=0;i<RDS_RANGE_LIMIT+1u;++i)
        if(!rds_read((uintptr_t)&fields[i],&value,8u))return FALSE;
    return TRUE;
}
int main(void) {
    reset();reenter=TRUE;
    CHECK(tta_map_boundary_run(&owner,environment,sample,&owner));
    CHECK(samples==2u && reads==3u && environment_calls==3u && !rds_current && !tta_map_boundary_token(&owner));
    CHECK(rds_last.ranges==1u && !rds_last.reason);
    for(unsigned pass=1u;pass<=2u;++pass) {
        reset();mutate_read=1u+pass;
        CHECK(!tta_map_boundary_run(&owner,environment,sample,&owner));
        CHECK(samples==2u && reads==1u+pass && environment_calls==2u && rds_last.reason==6u && rds_last.pass==pass);
        CHECK(!rds_current && !tta_map_boundary_token(&owner));
    }
    reset();sample_ok=FALSE;
    CHECK(!tta_map_boundary_run(&owner,environment,sample,&owner) && samples==1u && reads==1u && !rds_current);
    reset();environment_ok=FALSE;
    CHECK(!tta_map_boundary_run(&owner,environment,sample,&owner) && !samples && !reads && !rds_current);
    reset();lose_environment=TRUE;
    CHECK(!tta_map_boundary_run(&owner,environment,sample,&owner) && samples==2u && reads==3u && environment_calls==3u);
    reset();RdsScope *outer=rds_begin();CHECK(outer!=NULL);
    CHECK(!tta_map_boundary_run(&owner,environment,sample,&owner) && rds_current==outer && !samples && !environment_calls);
    unsigned value=0;CHECK(rds_read((uintptr_t)&fixture_value,&value,4u) && rds_finish(outer,TRUE));
    reset();raise_sample=TRUE;BOOL caught=FALSE;
    __try {(void)tta_map_boundary_run(&owner,environment,sample,&owner);}
    __except(EXCEPTION_EXECUTE_HANDLER) {caught=TRUE;}
    CHECK(caught && !rds_current && !tta_map_boundary_token(&owner) && !tta_map_boundary_scope.owner);
    reset();CHECK(tta_map_boundary_run(&owner,environment,isolation_sample,&owner));
    CHECK(samples==2u && reads==3u && !rds_current && !tta_map_boundary_token(&owner));
    uint64_t previous=0,outside=99u;
    for(unsigned i=0;i<2u;++i) {
        reset();observed_epoch=0;
        CHECK(tta_map_boundary_run_with_memo(&owner,environment,memo_sample,&owner,&memo_payload));
        CHECK(observed_epoch && observed_epoch!=previous && samples==2u && reads==3u);
        previous=observed_epoch;
        CHECK(!tta_map_boundary_scope.memo && !tta_map_boundary_memo(&owner,NULL,&outside) && !outside);
    }
    reset();raise_sample=TRUE;caught=FALSE;
    __try {(void)tta_map_boundary_run_with_memo(&owner,environment,memo_sample,&owner,&memo_payload);}
    __except(EXCEPTION_EXECUTE_HANDLER) {caught=TRUE;}
    CHECK(caught && !rds_current && !tta_map_boundary_scope.memo && !tta_map_boundary_scope.epoch);
    reset();uint64_t ticks=0;
    CHECK(tta_map_boundary_run_once(&owner,environment,sample,&owner,&memo_payload,&ticks));
    CHECK(samples==1u && reads==3u && environment_calls==3u && !rds_current);
    for(unsigned pass=1u;pass<=2u;++pass) {
        reset();mutate_read=1u+pass;
        CHECK(!tta_map_boundary_run_once(&owner,environment,sample,&owner,&memo_payload,&ticks));
        CHECK(samples==1u && rds_last.reason==6u && rds_last.pass==pass && !rds_current);
    }
    static TtdTrace diagnostic;diagnostic.serial=91;
    TtdContext saved=ttd_enter(&diagnostic,TTD_POST,TTD_FRAME,2);
    reset();mutate_read=3;
    CHECK(!tta_map_boundary_run_once(&owner,environment,sample,&owner,&memo_payload,&ticks));
    TtdBucket *bucket=ttd_bucket();
    CHECK(bucket->scopes==1 && bucket->boundary_last.clause==TTD_SCOPE_FINAL);
    CHECK(bucket->boundary_last.rds_reason==6 && bucket->boundary_last.rds_pass==2);
    CHECK(bucket->ranges && bucket->bytes && bucket->scope_ticks>=bucket->final_ticks);
    ttd_leave(saved);CHECK(!ttd_context.trace);
    ZeroMemory(&diagnostic,sizeof(diagnostic));diagnostic.serial=92;
    saved=ttd_enter(&diagnostic,TTD_ACTOR,TTD_SYNC,0);reset();
    CHECK(!tta_map_boundary_run_once(&owner,environment,capacity_sample,&owner,&memo_payload,&ticks));
    bucket=ttd_bucket();
    CHECK(samples==1u && rds_last.ranges==RDS_RANGE_LIMIT && rds_last.reason==2u);
    CHECK(bucket->boundary_first.clause==TTD_SCOPE_SAMPLE && bucket->boundary_first.rds_reason==2u);
    CHECK(bucket->boundary_last.clause==TTD_SCOPE_SAMPLE && bucket->boundary_last.rds_reason==2u);
    ttd_leave(saved);CHECK(!ttd_context.trace && !rds_current);
    printf("tooltip_map_read_boundary_selftest: %u checks PASS; native_calls=0 game_start=0\n",checks);return 0;
}
