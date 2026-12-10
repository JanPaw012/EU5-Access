/* Dependency mutation and per-thread isolation, in synthetic own storage.
 * No EU5, input, native game calls or NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned checks,calls,mutate_call,fixture_value;
static BOOL unreadable_now;
static struct {uint64_t id;unsigned char gap[64];} sparse_id[9];
static uintptr_t sparse_mutation_at;
static unsigned sparse_hit,sparse_mutation_on,sparse_payload_reads;
static BOOL sparse_active;
#define FAKE_ADDRESS ((uintptr_t)0x10001u)
static BOOL fixture_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T size,SIZE_T *got) {
    ++calls;if(calls==mutate_call) {fixture_value^=1u;unreadable_now=!unreadable_now;}
    if(sparse_active && (uintptr_t)at>=(uintptr_t)sparse_id &&
       (uintptr_t)at<(uintptr_t)(sparse_id+9)) {
        if(((uintptr_t)at-(uintptr_t)sparse_id)%sizeof(sparse_id[0]) || size!=8u) {
            ++sparse_payload_reads;if(got)*got=0;return FALSE;
        }
        if((uintptr_t)at==sparse_mutation_at && ++sparse_hit==sparse_mutation_on)
            *(uint64_t *)at^=1u;
    }
    if((uintptr_t)at==FAKE_ADDRESS) {
        if(unreadable_now){if(got)*got=0;return FALSE;}
        if(size!=sizeof(fixture_value))return FALSE;
        memcpy(out,&fixture_value,size);if(got)*got=size;return TRUE;
    }
    return ReadProcessMemory(process,at,out,size,got);
}
#define ReadProcessMemory fixture_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line %u: %s\n",(unsigned)__LINE__,#x);exit(1);}} while(0)
static void reset(void) {
    CHECK(!rds_current);calls=mutate_call=0;fixture_value=7;unreadable_now=TRUE;
    sparse_active=FALSE;sparse_mutation_at=0;sparse_hit=sparse_mutation_on=sparse_payload_reads=0;
}
static void sparse_cases(void) {
    for(unsigned pass=0;pass<3u;++pass) {
        reset();sparse_active=TRUE;
        for(unsigned i=0;i<9u;++i){sparse_id[i].id=100u+i;memset(sparse_id[i].gap,0xA5,sizeof(sparse_id[i].gap));}
        RdsScope *scope=rds_begin();uint64_t ids[9]={0};CHECK(scope!=NULL);
        CHECK(rds_read_u64_stride((uintptr_t)sparse_id,sizeof(sparse_id[0]),9u,ids));
        CHECK(ids[0]==100u && ids[8]==108u && calls==9u && scope->count==1u && scope->bytes==72u);
        unsigned before=calls;
        CHECK(rds_read_u64_stride((uintptr_t)sparse_id,sizeof(sparse_id[0]),9u,ids) && calls==before);
        if(pass) {sparse_mutation_at=(uintptr_t)&sparse_id[4].id;sparse_mutation_on=pass;}
        BOOL result=rds_finish(scope,TRUE);
        CHECK(!sparse_payload_reads && !rds_current && result==(pass==0u));
        if(pass)CHECK(rds_last.reason==6u && rds_last.pass==pass && !rds_last.index);
        else CHECK(calls==27u && !rds_last.reason && rds_last.ranges==1u);
        sparse_mutation_at=0;
        sparse_id[0].id=999u;
        CHECK(rds_read_u64_stride((uintptr_t)sparse_id,sizeof(sparse_id[0]),9u,ids) && ids[0]==999u);
    }
    /* Stride is part of the memo identity, even with equal address/size. */
    reset();uint64_t raw[8]={1u,2u,3u,4u,5u,6u,7u,8u},pair[2]={0};
    RdsScope *scope=rds_begin();CHECK(scope!=NULL);
    CHECK(rds_read((uintptr_t)raw,pair,16u) && pair[1]==2u);
    CHECK(rds_read_u64_stride((uintptr_t)raw,16u,2u,pair) && pair[1]==3u);
    CHECK(rds_read_u64_stride((uintptr_t)raw,24u,2u,pair) && pair[1]==4u);
    CHECK(scope->count==3u && scope->bytes==48u && rds_finish(scope,TRUE));
    for(unsigned bad=0;bad<5u;++bad) {
        reset();scope=rds_begin();CHECK(scope!=NULL);unsigned before=calls;
        uintptr_t at=bad==4u?UINTPTR_MAX-7u:(uintptr_t)raw;
        CHECK(!rds_read_u64_stride(at,bad==2u?7u:16u,
            bad==0u?0u:bad==1u?RDS_READ_LIMIT/8u+1u:2u,bad==3u?NULL:pair));
        CHECK(calls==before && scope->failed && scope->failure==1u && !rds_finish(scope,FALSE));
    }
}
static DWORD WINAPI thread_read(void *unused) {
    (void)unused;unsigned value=0;
    return !rds_current && rds_read((uintptr_t)&fixture_value,&value,sizeof(value)) && value==9u?0u:1u;
}
int main(void) {
    sparse_cases();RdsScope *scope;unsigned value=0;reset();
    CHECK(rds_read((uintptr_t)&fixture_value,&value,4) && value==7u && calls==1u);
    scope=rds_begin();CHECK(scope && !rds_begin());
    CHECK(rds_read((uintptr_t)&fixture_value,&value,4) && value==7u);
    unsigned initial=calls;
    for(unsigned i=0;i<200u;++i)CHECK(rds_read((uintptr_t)&fixture_value,&value,4) && value==7u);
    CHECK(calls==initial && rds_finish(scope,TRUE) && calls==initial+2u && !rds_current);
    CHECK(rds_last.ranges==1u && rds_last.bytes==4u && !rds_last.reason);
    for(unsigned pass=1u;pass<=2u;++pass) {
        reset();scope=rds_begin();CHECK(scope && rds_read((uintptr_t)&fixture_value,&value,4));
        mutate_call=calls+pass;CHECK(!rds_finish(scope,TRUE) && !rds_current && rds_last.reason==6u && rds_last.pass==pass);
    }
    reset();scope=rds_begin();CHECK(scope && !rds_read(FAKE_ADDRESS,&value,4));initial=calls;
    CHECK(!rds_read(FAKE_ADDRESS,&value,4) && calls==initial);
    CHECK(rds_read((uintptr_t)&fixture_value,&value,4) && rds_finish(scope,TRUE));
    CHECK(rds_last.ranges==2u && rds_last.bytes==4u);
    reset();scope=rds_begin();CHECK(scope && !rds_read(FAKE_ADDRESS,&value,4));mutate_call=calls+1u;
    CHECK(!rds_finish(scope,TRUE) && !rds_current && rds_last.reason==6u);
    reset();unreadable_now=FALSE;scope=rds_begin();CHECK(scope && rds_read(FAKE_ADDRESS,&value,4));
    mutate_call=calls+1u;CHECK(!rds_finish(scope,TRUE) && !rds_current && rds_last.reason==6u);
    reset();scope=rds_begin();CHECK(scope && rds_read((uintptr_t)&fixture_value,&value,4));
    CHECK(!rds_finish(scope,FALSE) && !rds_current && calls==1u);
    scope=rds_begin();CHECK(scope && !rds_finish(scope,TRUE) && !rds_current);
    reset();scope=rds_begin();CHECK(scope && rds_read((uintptr_t)&fixture_value,&value,4));
    fixture_value=9u;HANDLE thread=CreateThread(NULL,0,thread_read,NULL,0,NULL);CHECK(thread!=NULL);
    CHECK(WaitForSingleObject(thread,5000u)==WAIT_OBJECT_0);DWORD result=1;
    CHECK(GetExitCodeThread(thread,&result) && !result);CloseHandle(thread);
    CHECK(rds_read((uintptr_t)&fixture_value,&value,4) && value==7u);
    fixture_value=7u;CHECK(rds_finish(scope,TRUE));
    reset();scope=rds_begin();CHECK(scope!=NULL);
    unsigned char *large=calloc(1,RDS_BYTE_LIMIT+1u);CHECK(large!=NULL);
    for(unsigned i=0;i<RDS_BYTE_LIMIT/4096u;++i)CHECK(rds_read((uintptr_t)large+i*4096u,large+i*4096u,4096u));
    CHECK(!rds_read((uintptr_t)large+RDS_BYTE_LIMIT,large+RDS_BYTE_LIMIT,1u) && !rds_finish(scope,TRUE) && !rds_current);
    free(large);printf("READ_DEPENDENCY_SCOPE_SELFTEST %u PASS\n",checks);return 0;
}
