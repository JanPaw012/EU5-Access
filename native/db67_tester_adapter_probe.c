/* Read-only validation of the actual DLL reader/binder. Never loads the Core,
 * starts a thread, invokes game code, or reads private widget payloads. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
static HANDLE tester_process;static uintptr_t tester_base;static DWORD tester_started;
static unsigned tester_reads,tester_bytes;
static DWORD tester_path(HMODULE ignored,WCHAR *out,DWORD cap){(void)ignored;return QueryFullProcessImageNameW(tester_process,0,out,&cap)?cap:0;}
static BOOL tester_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T n,SIZE_T *got){
    if(++tester_reads>50000 || n>4194304u-tester_bytes || GetTickCount()-tester_started>=5000u){*got=0;return FALSE;}
    tester_bytes+=(unsigned)n;return ReadProcessMemory(process,address,out,n,got);
}
#define GetCurrentProcess() tester_process
#define GetModuleHandleW(x) ((HMODULE)tester_base)
#define GetModuleFileNameW tester_path
#define VirtualQuery(a,b,c) VirtualQueryEx(tester_process,a,b,c)
#define ReadProcessMemory tester_rpm
#define EU5ACCESS_READONLY_RESEARCH
#define EU5ACCESS_DB67_STAGE_CORE
#include "db67_stage_profile.h"
#include "eu5access_inprocess.c"
#include "db67_stage.h"
#include "db67_stage_reader.inc"
#include "db67_tester_reader.inc"
#include "db67_native_preflight.inc"
#include "db67_stage_picker_point.inc"
static BOOL s67_request_fresh(const S67Request *r,BOOL a){(void)r;(void)a;return FALSE;}
static BOOL s67_actor_post(HMODULE h,const S67Request *r){(void)h;(void)r;return FALSE;}
static BOOL s67_actor_poll(S67ActorResult *r){(void)r;return FALSE;}
static BOOL s67_actor_pending(void){return FALSE;}
static void s67_actor_stop(void){}
int main(int argc,char **argv){
    if(argc!=3)return 1;char *end=NULL;unsigned long pid=strtoul(argv[1],&end,10);if(!pid || *end)return 1;
    unsigned long long creation=strtoull(argv[2],&end,10);if(!creation || *end)return 1;
    tester_started=GetTickCount();tester_process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!tester_process)return 2;
    FILETIME c,e,k,u;if(!GetProcessTimes(tester_process,&c,&e,&k,&u) || (((uint64_t)c.dwHighDateTime<<32)|c.dwLowDateTime)!=creation)return 3;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    MODULEENTRY32W module={.dwSize=sizeof(module)};
    if(snapshot==INVALID_HANDLE_VALUE || !Module32FirstW(snapshot,&module) || _wcsicmp(module.szModule,L"eu5.exe") || module.modBaseSize!=DB67_SIZE_OF_IMAGE)return 4;
    CloseHandle(snapshot);tester_base=(uintptr_t)module.modBaseAddr;
    if(!exact_game_hash() || WaitForSingleObject(tester_process,0)!=WAIT_TIMEOUT)return 5;
    S67Graph *g=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*g));S67Tester t={0};S67TesterBinding b={0};
    BOOL roots=g && s67r_discover(g);if(roots){g->menu.root_snapshot=TRUE;g->menu.panel=g->menu.found.panel.address;}
    BOOL reader=roots && s67t_read(&g->menu,&t);unsigned phase=s67t_read_phase;BOOL binding=reader && s67t_binding(&t,&b);
    uintptr_t base=tester_base,mat=0,vt=0,owner=0,mask=1;uint32_t blocked[2]={1,1};unsigned char state=0;
    BOOL extra=binding && read_exact(t.text.window+0xD0,&mat,8) && read_exact(mat,&vt,8) && vt==base+0xD010FD8u &&
        read_exact(mat+0x18,&owner,8) && owner==t.text.window && read_exact(mat+0x1F0,&mask,8) &&
        read_exact(t.text.ok_button+0x8E0,blocked,8) && read_exact(t.text.ok_button+0x8F0,&state,1);
    unsigned roles[2][5]={{0}};const unsigned offsets[5]={0x118,0x120,0x130,0x148,0x150};
    if(roots)for(unsigned r=0;r<2;++r){uintptr_t context=0,pointer=0;
        if(!read_exact(g->menu.found.tool_dialogs[r].parent+0xE0,&context,8))continue;
        for(unsigned i=0;i<5;++i){if(!read_exact(context+offsets[i],&pointer,8)){roles[r][i]=998;continue;}
            if(!pointer)continue;roles[r][i]=999;
            for(unsigned n=0;n<26;++n)if(pointer==g->menu.found.tool_dialogs[r].address)roles[r][i]=2;
        }
    }
    S67Snapshot frontend={0};BOOL discovered=s67_discover(&frontend);
    float caption_size[2]={0};unsigned char caption_flags=0;uintptr_t early[3]={0},controller=0;uint32_t controller54=0;
    if(reader){read_exact(t.text.ok_text+0x130,caption_size,8);read_exact(t.text.ok_text+0x408,&caption_flags,1);
        read_exact(t.text.ok_text+0x1D0,&early[0],8);read_exact(t.text.ok_text+0x1D8,&early[1],8);read_exact(t.text.ok_text+0x3A8,&early[2],8);}
    if(reader && read_exact(t.text.ok_text+0xE8,&controller,8) && controller){read_exact(controller+0x54,&controller54,4);}
    BOOL plain=FALSE,button_metadata=FALSE,button_mask_empty=FALSE;
    Db67NativeWidgetMetadata button_meta={0};
    if(reader){RdsScope *scope=rds_begin();plain=scope && rds_finish(scope,s67pp_text_plain(base,t.text.ok_text));
        Db67NativeReadOps ops={NULL,s67p_read};Db67NativeWidgetTarget target={base,t.text.ok_button,t.context,base+DB67_VT_BUTTON_RVA};
        button_metadata=db67_native_widget_check(&ops,&target,&button_meta)==DB67_NATIVE_METADATA_OBSERVED;
        button_mask_empty=button_metadata && button_meta.material_mask_observed && !button_meta.material_mask238;
    }
    uintptr_t caption_material=0,caption_material_vt=0,caption_owner=0;uint32_t caption_links=0;int32_t default_action=0;
    float button_size[2]={0};
    if(reader){read_exact(t.text.ok_button+0x130,button_size,8);read_exact(t.text.ok_text+0xD0,&caption_material,8);
        if(caption_material && read_exact(caption_material,&caption_material_vt,8) && (caption_material_vt==base+0xD0108D8u || caption_material_vt==base+0xD010938u)){
            read_exact(caption_material+0x18,&caption_owner,8);read_exact(caption_material+0x30C,&caption_links,4);read_exact(base+0xFB3E034,&default_action,4);
        }}
    unsigned char input_block=255;uint32_t tooltip_count[2]={0},tooltip_flags[2]={0},tooltip_parent_kind[2]={0};uintptr_t tooltip_child_vt[2]={0},tooltip_root_vt[2]={0};BOOL tooltip_root_name[2]={0},tooltip_root_owner[2]={0};
    read_exact(base+0xFBA39D0u,&input_block,1);
    if(roots)for(unsigned r=0;r<2;++r){uintptr_t context=0,special=0,ch[256];uint32_t count=0;
        if(read_exact(g->menu.found.tool_dialogs[r].parent+0xE0,&context,8) && read_exact(context+0xE0,&special,8) &&
           gui_tree_children(special,ch,&count)){
            tooltip_count[r]=count;uintptr_t parent=0,owner=0;char technical[64];
            read_exact(special,&tooltip_root_vt[r],8);read_exact(special+0xF0,&parent,8);read_exact(special+0xE0,&owner,8);
            tooltip_parent_kind[r]=parent?(parent==g->menu.found.tool_dialogs[r].parent?1u:2u):0u;
            tooltip_root_owner[r]=owner==context;
            tooltip_root_name[r]=s67r_string(special+0x198,1,technical) && !strcmp(technical,"_tooltip_root_");
            if(count){read_exact(ch[0],&tooltip_child_vt[r],8);read_exact(ch[0]+0xD8,&tooltip_flags[r],4);}
        }
    }
    BOOL geometry_positive=reader;
    if(reader)for(unsigned i=1;i<t.depth;++i){float scale[2];
        if(!read_exact(t.chain[i].address+0x118,scale,8) || !isfinite(scale[0]*scale[1]) || (t.chain[i].parent && scale[0]*scale[1]<=0))geometry_positive=FALSE;
    }
    BOOL special_geometry[2]={FALSE,FALSE};
    if(reader)for(unsigned r=0;r<2;++r){Link links[32];unsigned depth=0;RdsScope *scope=rds_begin();
        BOOL okay=scope && s67r_geometry_chain(&g->menu,t.special[r],links,&depth) && depth==1 && !links[0].parent && s67p_geometry(links[0].address);
        if(scope)special_geometry[r]=rds_finish(scope,okay);
    }
    BOOL identity=GetProcessTimes(tester_process,&c,&e,&k,&u) && (((uint64_t)c.dwHighDateTime<<32)|c.dwLowDateTime)==creation &&
        WaitForSingleObject(tester_process,0)==WAIT_TIMEOUT && exact_game_hash();
    printf("{\"kind\":\"EU5DB67TesterAdapterRead\",\"pid\":%lu,\"creation\":%llu,\"identity\":%s,\"roots\":%s,\"reader\":%s,\"binding\":%s,\"extra_metadata\":%s,\"window_mask_empty\":%s,\"blocked_masks\":[%u,%u],\"button_state\":%u,\"input_block\":%u,\"tooltip_counts\":[%u,%u],\"tooltip_parent_kind\":[%u,%u],\"tooltip_root_type_rvas\":[\"%llx\",\"%llx\"],\"tooltip_root_name_matches\":[%u,%u],\"tooltip_root_owners\":[%u,%u],\"tooltip_first_type_rvas\":[\"%llx\",\"%llx\"],\"tooltip_first_flags\":[%u,%u],\"geometry_positive\":%s,\"special_geometry_valid\":[%u,%u],\"reads\":%u,\"bytes\":%u,\"rds_reason\":%u,\"reader_phase\":%u,\"frontend_discovered\":%s,\"frontend_context\":%u,\"caption_size\":[%g,%g],\"caption_early\":%s,\"caption_plain_preflight\":%s,\"caption_plain_phase\":%u,\"caption_material_vt_rva\":\"%llx\",\"caption_same_owner\":%s,\"caption_layout_span_count\":%u,\"default_span_action\":%d,\"button_size\":[%g,%g],\"button_metadata\":%s,\"button_mask_empty\":%s,\"caption_controller_present\":%s,\"caption_controller54\":%u,\"context_refusal\":[%u,%u,%u],\"context_pointer_roles\":[[%u,%u,%u,%u,%u],[%u,%u,%u,%u,%u]],\"game_calls\":0,\"private_payload_reads\":0,\"text_logged\":false}\n",
        pid,creation,identity?"true":"false",roots?"true":"false",reader?"true":"false",binding?"true":"false",extra?"true":"false",mask?"false":"true",blocked[0],blocked[1],state,input_block,tooltip_count[0],tooltip_count[1],tooltip_parent_kind[0],tooltip_parent_kind[1],(unsigned long long)(tooltip_root_vt[0]?tooltip_root_vt[0]-base:0),(unsigned long long)(tooltip_root_vt[1]?tooltip_root_vt[1]-base:0),(unsigned)tooltip_root_name[0],(unsigned)tooltip_root_name[1],(unsigned)tooltip_root_owner[0],(unsigned)tooltip_root_owner[1],(unsigned long long)(tooltip_child_vt[0]?tooltip_child_vt[0]-base:0),(unsigned long long)(tooltip_child_vt[1]?tooltip_child_vt[1]-base:0),tooltip_flags[0],tooltip_flags[1],geometry_positive?"true":"false",(unsigned)special_geometry[0],(unsigned)special_geometry[1],tester_reads,tester_bytes,rds_last.reason,phase,discovered?"true":"false",frontend.menu_context,caption_size[0],caption_size[1],(caption_flags&0x20u)||early[0]||early[1]||early[2]?"true":"false",plain?"true":"false",s67pp_plain_phase,(unsigned long long)(caption_material_vt?caption_material_vt-base:0),caption_owner==t.text.ok_text?"true":"false",caption_links,default_action,button_size[0],button_size[1],button_metadata?"true":"false",button_mask_empty?"true":"false",controller?"true":"false",controller54,s67t_context_offset,s67t_context_count,s67t_context_expected,roles[0][0],roles[0][1],roles[0][2],roles[0][3],roles[0][4],roles[1][0],roles[1][1],roles[1][2],roles[1][3],roles[1][4]);
    SecureZeroMemory(&t,sizeof(t));if(g){SecureZeroMemory(g,sizeof(*g));HeapFree(GetProcessHeap(),0,g);}CloseHandle(tester_process);
    return identity && reader && binding && extra?0:6;
}
