/* One bounded remote observation of the real stage graph/animation inputs.
 * No native calls, input, hooks, injection, text payload or installation. */
#define main structural_probe_unused_main
#include "compat_db67_probe.c"
#undef main
#include <math.h>
static uintptr_t pp_node,pp_vt,pp_last8_at,pp_last8_value;
static unsigned pp_headers,pp_tree;
static BOOL pp_rpm(HANDLE ignored,LPCVOID at,LPVOID out,SIZE_T size,SIZE_T *got) {
    (void)ignored;*got=0;BOOL okay=read_bytes((uintptr_t)at,out,size);if(okay)*got=size;return okay;
}
#define ReadProcessMemory pp_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {
    BOOL okay=rds_read(at,out,size);
    if(size==0x38u){pp_node=at-0xD0u;pp_vt=pp_last8_at==pp_node?pp_last8_value:0;++pp_headers;}
    if(okay && size==8u){pp_last8_at=at;memcpy(&pp_last8_value,out,8);}
    return okay;
}
static HMODULE pp_module(LPCWSTR ignored){(void)ignored;return (HMODULE)module_base;}
#define GetModuleHandleW pp_module
#include "db67_native_preflight.inc"
#include "db67_stage_picker_zero_window.inc"
#undef GetModuleHandleW
#include "db67_animation_contract.inc"
static BOOL pp_geometry(uintptr_t at,uintptr_t context,uintptr_t root) {
    uintptr_t seen[32]={0};
    for(unsigned i=0;i<32u;++i){uintptr_t parent=0,c=0,vt=0;float scale[2];
        if(!pointer_ok(at))return FALSE;
        for(unsigned j=0;j<i;++j)if(seen[j]==at)return FALSE;seen[i]=at;
        if(!read_exact(at,&vt,8) || !s67p_kind(module_base,vt) ||
           !read_exact(at+0xE0,&c,8) || c!=context || !read_exact(at+0xF0,&parent,8) ||
           !s67p_geometry(at) || !read_exact(at+0x118,scale,8))return FALSE;
        if(parent && (!isfinite(scale[0]*scale[1]) || scale[0]*scale[1]<=0))return FALSE;
        if(at==root)return !parent;at=parent;
    }return FALSE;
}
static BOOL pp_collect(const char *phase,unsigned *animation_reason) {
    Snapshot a,b;BOOL okay=FALSE;uintptr_t root=0,special=0,parent=0;float size[2];
    memset(&a,0,sizeof(a));memset(&b,0,sizeof(b));
    if(!collect(&a) || a.root_count!=2 || !a.menu[8].present || !a.back.present)return fail("binding");
    const Role *role=!strcmp(phase,"credits-open")?&a.back:&a.menu[8];
    RdsScope *scope=rds_begin();if(!scope)return fail("scope");
    for(unsigned i=0;i<DB67_ROOT_SLOTS;++i)if(a.contexts[i]){
        if(a.contexts[i]==role->button.context)root=a.roots[i];
    }
    {
        Db67NativeReadOps ops={NULL,s67p_read};Db67AnimationResult result;
        Db67AnimationTarget target={module_base,role->button.address,role->button.context,role->button.parent,
            !strcmp(phase,"credits-open")?16u:8u};
        *animation_reason=db67_animation_check(&ops,&target,DB67_ANIMATION_INITIAL,NULL,&result);
        SecureZeroMemory(&result,sizeof(result));
    }
    pp_tree=1;
    if(!root || !s67p_walk(root,role->button.context))goto done;
    pp_tree=2;
    if(!read_exact(role->button.context+0xE0,&special,8) || !read_exact(special+0xF0,&parent,8) || parent!=root ||
       !s67p_walk(special,role->button.context))goto done;
    pp_tree=3;
    for(unsigned i=0;i<DB67_ROOT_SLOTS;++i)if(a.contexts[i] && a.contexts[i]!=role->button.context){
        uintptr_t other=0;
        if(!read_exact(a.contexts[i]+0xE0,&other,8) || !read_exact(other+0xF0,&parent,8) || parent!=a.roots[i] ||
           !s67p_walk(other,a.contexts[i]) || !pp_geometry(other,a.contexts[i],a.roots[i]))goto done;
    }
    pp_tree=4;
    if(!pp_geometry(role->button.address,role->button.context,root) || !pp_geometry(root,role->button.context,root) ||
       !pp_geometry(special,role->button.context,root) || !read_exact(role->button.address+0x130,size,8) ||
       !(size[0]>0 && size[0]<8192 && size[1]>0 && size[1]<8192))goto done;
    pp_tree=5;
    okay=TRUE;
done:
    if(!rds_finish(scope,okay))return fail(okay?"dependencies_changed":"graph_or_geometry_refused");
    if(!collect(&b) || !same_snapshot(&a,&b))return fail("binding_changed");
    return TRUE;
}
static void pp_diagnostic(void) {
    S67PickHeader h={0};float scale[2]={0},pos[2]={0},size[2]={0};unsigned char modes[2]={0};uintptr_t method=0;
    Db67NativeWidgetMetadata m={0};unsigned reason=DB67_NATIVE_ARGUMENT;BOOL ok=FALSE;unsigned stable=0;
    if(!pp_node || !s67p_kind(module_base,pp_vt))return;
    RdsScope *s=rds_begin();if(!s)return;
    ok=rds_read(pp_node+0xD0,&h,sizeof(h)) && rds_read(pp_node+0x118,scale,8) && rds_read(pp_node+0x120,pos,8) &&
       rds_read(pp_node+0x130,size,8) && rds_read(pp_node+0x151,modes,2) && rds_read(pp_vt+0x58,&method,8);
    if(ok){Db67NativeReadOps ops={NULL,s67p_read};Db67NativeWidgetTarget t={module_base,pp_node,h.context,pp_vt};
        reason=s67p_kind(module_base,pp_vt)==2?db67_native_widget_check(&ops,&t,&m):db67_native_widget_cache_check(&ops,&t,&m);}
    stable=rds_finish(s,ok);
    printf(",\"diagnostic\":{\"stable\":%s,\"flags\":%u,\"method58_rva\":\"%llx\",\"scale\":[\"%.9g\",\"%.9g\"],\"position\":[\"%.9g\",\"%.9g\"],\"size\":[\"%.9g\",\"%.9g\"],\"modes\":[%u,%u],\"widget_metadata_reason\":%u,\"cache_mapped\":%s,\"cache_excluded\":%u}",
        stable?"true":"false",h.flags,(unsigned long long)(method>=module_base?method-module_base:0),
        (double)scale[0],(double)scale[1],(double)pos[0],(double)pos[1],(double)size[0],(double)size[1],modes[0],modes[1],reason,m.cache.mapped?"true":"false",m.cache.excluded);
}
int main(int argc,char **argv) {
    (void)&db67_native_preflight_check;(void)&s67_pick_tree;(void)&rds_read_u64_stride;
    if(argc!=4)return 2;
    char *end=NULL;unsigned long long pid=strtoull(argv[1],&end,10);if(!end || *end || pid!=47740u)return 2;
    unsigned long long creation=strtoull(argv[2],&end,10);if(!end || *end || creation!=UINT64_C(134388383042308989))return 2;
    if(strcmp(argv[3],"menu") && strcmp(argv[3],"credits-open") && strcmp(argv[3],"credits-closed"))return 2;
    int code=1;unsigned animation_reason=DB67_ANIMATION_ARGUMENT;WCHAR path[32768];DWORD path_size=32768;
    reset_budget();process_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!process_handle){fail("process_open");goto done;}
    if(!identity_current(creation) || !QueryFullProcessImageNameW(process_handle,0,path,&path_size) || !exact_file(path)){fail("process_or_exe_identity");goto done;}
    HANDLE list=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(list==INVALID_HANDLE_VALUE){fail("module_snapshot");goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL found=Module32FirstW(list,&module) && !_wcsicmp(module.szModule,L"eu5.exe") &&
        !_wcsicmp(module.szExePath,path) && module.modBaseSize==DB67_SIZE_OF_IMAGE;CloseHandle(list);
    if(!found){fail("module_identity");goto done;}module_base=(uintptr_t)module.modBaseAddr;
    reset_budget();IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    if(!read_bytes(module_base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<=0 || dos.e_lfanew>0x10000 ||
       !read_bytes(module_base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) || nt.Signature!=IMAGE_NT_SIGNATURE ||
       nt.FileHeader.Machine!=DB67_PE_MACHINE || nt.FileHeader.TimeDateStamp!=DB67_COFF_TIMESTAMP ||
       nt.OptionalHeader.Magic!=DB67_PE_OPTIONAL_MAGIC || nt.OptionalHeader.SizeOfImage!=DB67_SIZE_OF_IMAGE){fail("mapped_image_identity");goto done;}
    if(!pp_collect(argv[3],&animation_reason))goto done;
    if(!identity_current(creation) || !exact_file(path) || !identity_current(creation)){fail("final_identity");goto done;}code=0;
done:
    printf("{\"kind\":\"EU5DB67PickerGraphProbe\",\"schema\":1,\"status\":\"%s\",\"reason\":\"%s\",\"requested_phase\":\"%s\",\"pid\":%llu,\"creation\":%llu,\"reads\":%llu,\"bytes\":%llu,\"elapsed_ms\":%lu,\"headers_visited\":%u,\"stage\":%u,\"last_node\":\"%llx\",\"last_vtable_rva\":\"%llx\",\"rds_reason\":%u,\"rds_ranges\":%u,\"animation_reason\":%u,\"game_calls\":0,\"private_payload_reads\":0,\"text_payload_dereferences\":0,\"hooks\":0,\"input\":0,\"action_ready\":false,\"native_hit_proven\":false",
        code?"refused":"graph_observed",refusal?refusal:"none",argv[3],pid,creation,(unsigned long long)reads,(unsigned long long)bytes,
        (unsigned long)(GetTickCount()-started),pp_headers,pp_tree,(unsigned long long)pp_node,
        (unsigned long long)(pp_vt>=module_base?pp_vt-module_base:0),rds_last.reason,rds_last.ranges,animation_reason);
    if(code && module_base)pp_diagnostic();printf("}\n");if(process_handle)CloseHandle(process_handle);return code;
}
