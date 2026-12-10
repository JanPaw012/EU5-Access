#ifndef EU5ACCESS_LOBBY_READ_DIAGNOSTIC
#define EU5ACCESS_LOBBY_READ_DIAGNOSTIC
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
/* Per worker intent, not a retained action or an authorization. */
typedef struct LdyRead {
    unsigned stage,state,busy,rds_reason,rds_index,rds_pass,focus_known,focus,paused_known,paused;
    ULONG_PTR requested,job;
} LdyRead;
static _Thread_local LdyRead ldy_read;
static _Thread_local uint64_t ldy_intent,ldy_counter;
static _Thread_local DWORD ldy_tick;
static _Thread_local LONG ldy_generation;
static _Thread_local ULONG_PTR ldy_owner;
static _Thread_local unsigned ldy_kind;
static inline void ldy_begin(unsigned kind,DWORD tick,LONG generation,ULONG_PTR owner) {
    if(ldy_intent && ldy_kind==kind && ldy_tick==tick && ldy_generation==generation && ldy_owner==owner)return;
    ldy_intent=++ldy_counter;if(!ldy_intent)ldy_intent=++ldy_counter;
    ldy_kind=kind;ldy_tick=tick;ldy_generation=generation;ldy_owner=owner;
    ZeroMemory(&ldy_read,sizeof(ldy_read));
}
static inline void ldy_log(unsigned event,ULONG_PTR request,unsigned state,unsigned busy,
                           unsigned environment_known,unsigned environment,LONG generation) {
#ifdef EU5ACCESS_LOBBY_DIAGNOSTICS
    WCHAR line[768];
    int n=swprintf(line,768,
        L"lobby_intent v=2 intent=%llu kind=%u event=%u owner=%llu request=%llu state=%u busy=%u environment_known=%u environment=%u generation=%ld key_generation=%ld age_ms=%lu read_stage=%u read_owner=%llu read_job=%llu rds_reason=%u rds_index=%u rds_pass=%u focus_known=%u focus=%u paused_known=%u paused=%u",
        (unsigned long long)ldy_intent,ldy_kind,event,(unsigned long long)ldy_owner,
        (unsigned long long)request,state,busy,environment_known,environment,(long)generation,(long)ldy_generation,
        (unsigned long)(GetTickCount()-ldy_tick),ldy_read.stage,(unsigned long long)ldy_read.requested,
        (unsigned long long)ldy_read.job,ldy_read.rds_reason,ldy_read.rds_index,ldy_read.rds_pass,
        ldy_read.focus_known,ldy_read.focus,ldy_read.paused_known,ldy_read.paused);
    if(n>0 && n<768)activation_log(line,NULL,NULL,0);
#else
    (void)event;(void)request;(void)state;(void)busy;(void)environment_known;(void)environment;(void)generation;
#endif
}
#endif
