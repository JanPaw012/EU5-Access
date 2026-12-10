/* Read-only follow-up: only the bounded local-player selector proven by
 * 2C44D70:88 plus numeric guards of DD1CA0. No current ID is reported.
 * No entry calls, text, symbols, input, hooks, writes, launch or retry. */
#define main lsp_metadata_legacy_main
#include "lobby_sp_extra_probe_20261018.c"
#undef main
#define LSS_PLAYERS 32u
#define LSS_CONTENT 512u
typedef struct LssSample {
    MapLayout layout;MpVarsState vars;
    uintptr_t service,service_vtable,array,player,player_vtable,content,content_vtable,content_array;
    int32_t count;uint32_t content_count;
    unsigned matches;unsigned char flags,game_guard,preparation;
    BOOL expansion;
} LssSample;
static BOOL lss_sample(LssSample *s) {
    MapLayout last={0};MpVarsState vars_last={0};uint32_t multiplayer=UINT32_MAX;
    unsigned char wait=255;uintptr_t view=0;int32_t local_id=0;
    if(!mp_controls_sample(&s->layout) || !mp_vars_sample(&s->layout.proof,&s->vars) ||
       s->vars.type!=375u || !read_exact(lsp_base+0x8393A80u,&multiplayer,4) || multiplayer ||
       !read_exact(s->vars.model+0x9AAu,&wait,1) || wait ||
       !read_exact(s->vars.model+0x18u,&view,8) || view!=s->layout.proof.model ||
       !read_exact(s->layout.proof.session.idler+0x18u,&s->service,8) || !ld_pointer(s->service) ||
       s->service>UINTPTR_MAX-0x4B4u || !read_exact(s->service,&s->service_vtable,8) ||
       !lsp_in_image(s->service_vtable) || !read_exact(s->service+0x498u,&s->array,8) ||
       !read_exact(s->service+0x4A4u,&s->count,4) || s->count<0 || (unsigned)s->count>LSS_PLAYERS ||
       !read_exact(s->service+0x4B0u,&local_id,4) ||
       (s->count && (!ld_pointer(s->array) || s->array>UINTPTR_MAX-(uintptr_t)s->count*8u)))return FALSE;
    for(int32_t i=0;i<s->count;++i) {
        uintptr_t player=0;int32_t id=0;
        if(!read_exact(s->array+(uintptr_t)i*8u,&player,8) || !ld_pointer(player) ||
           player>UINTPTR_MAX-0x54u || !read_exact(player+0x50u,&id,4))return FALSE;
        if(id!=local_id)continue;
        if(++s->matches!=1u || !read_exact(player,&s->player_vtable,8) || !lsp_in_image(s->player_vtable) ||
           !read_exact(player+0x28u,&s->flags,1))return FALSE;
        s->player=player;
    }
    if(!read_exact(s->vars.model+0x9A8u,&s->game_guard,1) ||
       !read_exact(lsp_base+0x8393A8Cu,&s->preparation,1) ||
       !read_exact(lsp_base+0x7601780u,&s->content,8) || !ld_pointer(s->content) ||
       s->content>UINTPTR_MAX-0x98u || !read_exact(s->content,&s->content_vtable,8) ||
       !lsp_in_image(s->content_vtable) || !read_exact(s->content+0x88u,&s->content_array,8) ||
       !read_exact(s->content+0x94u,&s->content_count,4) || s->content_count>LSS_CONTENT ||
       (s->content_count && (!ld_pointer(s->content_array) ||
        s->content_array>UINTPTR_MAX-(uintptr_t)s->content_count*4u)))return FALSE;
    for(uint32_t i=0;i<s->content_count;++i) {
        uint32_t id=0;if(!read_exact(s->content_array+(uintptr_t)i*4u,&id,4))return FALSE;
        if(id==0x3484u)s->expansion=TRUE;
    }
    return mp_controls_sample(&last) && !memcmp(&last,&s->layout,sizeof(last)) &&
        mp_vars_sample(&last.proof,&vars_last) && !memcmp(&vars_last,&s->vars,sizeof(vars_last));
}
int main(int argc,char **argv) {
    char *end=NULL;uint64_t creation=0;int result=2;FILETIME made,ended,kernel,user;
    HANDLE modules=INVALID_HANDLE_VALUE;MODULEENTRY32W module={0};LssSample *sample=NULL;
    if(argc!=3)return 1;
    lsp_pid=(DWORD)strtoul(argv[1],&end,10);if(!lsp_pid || *end)return 1;
    creation=_strtoui64(argv[2],&end,10);if(!creation || *end)return 1;
    if(lsp_pid!=38748u || creation!=UINT64_C(134367496735580201))return 1;
    lsp_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,lsp_pid);
    if(!lsp_process)return 2;lsp_started=GetTickCount();
    if(!GetProcessTimes(lsp_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,lsp_pid);
    if(modules==INVALID_HANDLE_VALUE)goto done;module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(modules);modules=INVALID_HANDLE_VALUE;if(!matched)goto done;
    lsp_base=(uintptr_t)module.modBaseAddr;if(!exact_game_hash())goto done;lsp_started=GetTickCount();
    printf("LSS_SCOPE pid=%lu creation=%llu input=0 native_calls=0 start=0 writes=0 symbols=0 current_ids=0 private_payloads=0 max_ms=%u max_players=%u max_content=%u\n",
        (unsigned long)lsp_pid,(unsigned long long)creation,LSP_MAX_MS,LSS_PLAYERS,LSS_CONTENT);
    sample=calloc(1,sizeof(*sample));if(!sample)goto done;
    RdsScope *scope=rds_begin();BOOL provisional=FALSE,valid=FALSE;if(!scope)goto done;
    __try {provisional=lss_sample(sample);} __finally {valid=rds_finish(scope,provisional);}
    printf("LSS_PROOF provisional=%u dependency_checked=%u ranges=%u bytes=%u reason=%u index=%u pass=%u\n",
        provisional,valid,rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(!valid || WaitForSingleObject(lsp_process,0)!=WAIT_TIMEOUT)goto done;
    printf("LSS_MODE service_vt_rva=%llx player_vt_rva=%llx players=%d local_matches=%u observer=%u game_guard_nonzero=%u preparation=%u content_vt_rva=%llx content_count=%u expansion3484=%u actor_permission=0\n",
        lsp_rva(sample->service_vtable),lsp_rva(sample->player_vtable),sample->count,sample->matches,
        !!(sample->flags&0x20u),!!sample->game_guard,sample->preparation,lsp_rva(sample->content_vtable),sample->content_count,sample->expansion);
    result=0;
done:
    printf("LSS_END result=%d reads=%llu bytes=%llu elapsed_ms=%lu native_calls=0 private_payloads=0\n",
        result,(unsigned long long)lsp_reads,(unsigned long long)lsp_bytes,(unsigned long)(GetTickCount()-lsp_started));
    if(sample){SecureZeroMemory(sample,sizeof(*sample));free(sample);}
    if(modules!=INVALID_HANDLE_VALUE)CloseHandle(modules);CloseHandle(lsp_process);return result;
}
