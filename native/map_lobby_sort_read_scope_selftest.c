/* Actual READ wrapper and RDS over owned memory; reduced graph services are
 * reused from the actor fixture. No EU5, native events, input or NVDA. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static BOOL mls_scope_rpm(HANDLE,LPCVOID,LPVOID,SIZE_T,SIZE_T *);
#define ReadProcessMemory mls_scope_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
#define EU5ACCESS_MLS_REAL_RDS_SELFTEST
#define main mls_scope_previous_actor_main
#include "map_lobby_sort_activation_selftest.c"
#undef main

static unsigned view_calls,tracked_reads,change_after;
static uintptr_t tracked_at;
static unsigned tracked_size,scope_mode,scope_model;
enum {SCOPE_BASE,SCOPE_UPDATE_BUSY,SCOPE_MODEL_CHANGE,SCOPE_FRAME_CHANGE,SCOPE_UPDATE_CHANGE,
      SCOPE_CAPACITY,SCOPE_EARLY_REFUSAL,SCOPE_FOCUS_LOSS,SCOPE_GENERATION_LOSS};
static BOOL mls_scope_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    if((uintptr_t)address==tracked_at && size==tracked_size && ++tracked_reads==change_after) {
        if(scope_mode==SCOPE_FOCUS_LOSS)focused=FALSE;
        else if(scope_mode==SCOPE_GENERATION_LOSS)++pause_generation;
        else if(size==1u)*(unsigned char *)tracked_at^=8u;
        else if(size==2u){uint16_t value=0;memcpy(&value,(const void *)tracked_at,2);++value;memcpy((void *)tracked_at,&value,2);}
        else if(size==4u)++scope_model;
    }
    return ReadProcessMemory(process,address,out,size,got);
}
static BOOL mls_fixture_view_sample(const MapDocument *doc,MgrView *out) {
    ++view_calls;mgr_view_busy=FALSE;
    uint16_t frame=0;unsigned char updating=0;unsigned model=0;
    if(!mps_single_player(doc) ||
       !rds_read((uintptr_t)context_bytes+0x168u,&updating,1) ||
       !rds_read((uintptr_t)context_bytes+0x4C4u,&frame,2) ||
       !rds_read((uintptr_t)&scope_model,&model,4))return FALSE;
    if(updating&8u){mgr_view_busy=TRUE;return FALSE;}
    if(scope_mode==SCOPE_CAPACITY){rds_current->failed=TRUE;rds_current->failure=2u;return FALSE;}
    out->state=view_state;return TRUE;
}
static void scope_reset(unsigned mode,unsigned pass) {
    CHECK(!rds_current);reset();ZeroMemory(context_bytes,sizeof(context_bytes));
    scope_mode=mode;scope_model=7u;view_calls=tracked_reads=0;tracked_at=0;tracked_size=change_after=0;
    if(mode==SCOPE_UPDATE_BUSY)context_bytes[0x168]=8u;
    if(mode==SCOPE_EARLY_REFUSAL){graph=FALSE;mgr_view_busy=TRUE;}
    if(mode==SCOPE_MODEL_CHANGE){tracked_at=(uintptr_t)&scope_model;tracked_size=4u;change_after=pass+1u;}
    if(mode==SCOPE_FRAME_CHANGE){tracked_at=(uintptr_t)context_bytes+0x4C4u;tracked_size=2u;change_after=pass+1u;}
    if(mode==SCOPE_UPDATE_CHANGE){tracked_at=(uintptr_t)context_bytes+0x168u;tracked_size=1u;change_after=pass+1u;}
    if(mode==SCOPE_FOCUS_LOSS || mode==SCOPE_GENERATION_LOSS){tracked_at=(uintptr_t)&scope_model;tracked_size=4u;change_after=3u;}
}
int main(void) {
    MlsSnapshot out={0};
    scope_reset(SCOPE_BASE,0);CHECK(mls_read_snapshot(&live,&native_source,2u,&out));
    CHECK(mls_read_failure==MLS_READ_READY && out.index==2u && view_calls==1u && !rds_current && !posts);
    for(unsigned mode=SCOPE_UPDATE_BUSY;mode<=SCOPE_GENERATION_LOSS;++mode) {
        unsigned passes=mode>=SCOPE_MODEL_CHANGE && mode<=SCOPE_UPDATE_CHANGE?2u:1u;
        for(unsigned pass=1u;pass<=passes;++pass) {
            scope_reset(mode,pass);memset(&out,0xA5,sizeof(out));
            CHECK(!mls_read_snapshot(&live,&native_source,2u,&out));MlsSnapshot zero={0};
            BOOL busy=mode==SCOPE_UPDATE_BUSY || mode==SCOPE_FRAME_CHANGE || mode==SCOPE_UPDATE_CHANGE;
            CHECK(mls_read_failure==(busy?MLS_READ_BUSY:MLS_READ_UNCONFIRMED));
            CHECK(!memcmp(&out,&zero,sizeof(out)) && !rds_current && !posts);
            if(mode>=SCOPE_MODEL_CHANGE && mode<=SCOPE_UPDATE_CHANGE)CHECK(rds_last.reason==6u && rds_last.pass==pass);
            if(mode==SCOPE_EARLY_REFUSAL)CHECK(!view_calls && !mgr_view_busy);
        }
    }
    scope_reset(SCOPE_BASE,0);RdsScope *outer=rds_begin();CHECK(outer!=NULL);mgr_view_busy=TRUE;
    CHECK(!mls_read_snapshot(&live,&native_source,0u,&out));
    CHECK(mls_read_failure==MLS_READ_UNCONFIRMED && !mgr_view_busy && !view_calls && rds_current==outer);
    CHECK(!rds_finish(outer,FALSE));
    scope_reset(SCOPE_UPDATE_BUSY,0);CHECK(!mls_snapshot(&live,&native_source,0u,&out));CHECK(!posts);
    scope_reset(SCOPE_BASE,0);CHECK(mls_read_snapshot(&live,&native_source,0u,&out) && !posts);
    printf("map_lobby_sort_read_scope_selftest: %u checks PASS; native_calls=0 game_start=0\n",checks);return 0;
}
