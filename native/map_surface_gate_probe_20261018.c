/* Bounded, numeric-only diagnostics of mp_surface_ready_extra on Core5860.
 * No native calls, input, writes, country names, TEXT/editor payloads, PDB,
 * heap scan, game start or installation. Static object-name predicates are
 * the unchanged production GUI identifiers, never emitted as payloads.
 * A coherent observation of a refusal is NOT an activation/surface proof. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define MSP_PID 39928u
#define MSP_CREATION UINT64_C(134367591758204574)
#define MSP_MAX_MS 15000u
#define MSP_MAX_READS 600000u
#define MSP_MAX_BYTES (32u*1024u*1024u)
static HANDLE msp_process;
static uintptr_t msp_base;
static DWORD msp_started;
static uint64_t msp_reads,msp_bytes;
static BOOL msp_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if(++msp_reads>MSP_MAX_READS || bytes>MSP_MAX_BYTES-msp_bytes ||
       GetTickCount()-msp_started>=MSP_MAX_MS)return FALSE;
    msp_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD msp_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(msp_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() msp_process
#define GetCurrentProcessId() MSP_PID
#define GetModuleHandleW(x) ((HMODULE)msp_base)
#define GetModuleFileNameW(m,p,c) msp_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(msp_process,a,b,c)
#define ReadProcessMemory msp_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory

typedef struct MspGates {
    BOOL snapshot,loaded,count_ok,controls_snapshot,proof_equal,path_equal,addresses_equal;
    BOOL controls_current,binding[2],context_root,special,counts[4],popup,popup_split;
    BOOL focus_read[2],focus_direct[2],focus_category[2],focus_ok[2];
    BOOL capture_read[3],capture_zero[3],found,one_tool,tool_parent,tool_address,roots_match,tools_empty;
    BOOL split_ready[2],actual_ready[2];
    uintptr_t root,special_root,focus[2],capture[3];
    uint32_t count[4];unsigned popup_stage,popup_repeat_stage,first_failure[2];
    MpPopupStamp popup_metadata;
    unsigned tool_count;uintptr_t found_tool,found_parent;
} MspGates;

/* Stages101..124 split the unchanged production popup contract. Only these
 * public typed widgets/metadata are followed; no arbitrary popup text. */
static BOOL msp_popup_sample(const NgLobbyProof *p,MpPopupStamp *out,unsigned *stage) {
    MpPopupStamp s={0};uintptr_t root=0;uint32_t raw=0;
    const unsigned offsets[3]={0x2FCu,0x314u,0x2E4u};
#define MSP_EXPECT(n,x) do{*stage=(n);if(!(x)){*out=s;return FALSE;}}while(0)
    MSP_EXPECT(101u,p && ld_pointer(p->context) && p->context<=UINTPTR_MAX-0x318u && ld_pointer(p->root));
    MSP_EXPECT(102u,read_exact(p->context+0xD8u,&s.context_root,8) && s.context_root==p->root);
    MSP_EXPECT(103u,mp_popup_node(p->root,0,p->context,WIDGET_VTABLE_RVA,"_root_",0x4120u,&s.root_node));
    MSP_EXPECT(104u,read_exact(p->context+0xE0u,&s.special,8) && s.special!=p->root);
    MSP_EXPECT(105u,mp_popup_node(s.special,0,p->context,WIDGET_VTABLE_RVA,"_tooltip_root_",UINT32_MAX,&s.special_node));
    MSP_EXPECT(106u,ld_vector(p->context+0x2C0u,1,8,&s.modals) && !memcmp(&s.modals,&p->modals,sizeof(s.modals)) &&
        (uint32_t)s.modals.count==p->modal_count && p->modal_count<=1u);
    if(s.modals.count) {
        MSP_EXPECT(107u,read_exact(s.modals.array,&root,8) && root==p->modal);
        MSP_EXPECT(108u,ng_session_typed(root,UBER_WIDGET_VTABLE_RVA,&root) && root==p->modal_vtable);
        MSP_EXPECT(109u,object_name_is(p->modal,"JominiMultiplayerEndPreparationConfirmation"));
        MSP_EXPECT(110u,read_exact(p->modal+0xD8u,&raw,4) && (raw&0xFFFFFu)==0x40B8u);
        MSP_EXPECT(111u,read_exact(p->modal+0xF0u,&root,8) && root==p->layer &&
            read_exact(p->modal+0xE0u,&root,8) && root==p->context);
    }
    for(unsigned i=0;i<3u;++i)
        MSP_EXPECT(112u+i,read_exact(p->context+offsets[i],&s.other_counts[i],4) && !s.other_counts[i]);
    MSP_EXPECT(115u,ld_vector(p->context+0x1C0u,1,32,&s.popup_list) && (!s.popup_list.array || ld_pointer(s.popup_list.array)));
    if(!s.popup_list.count){*out=s;*stage=0;return TRUE;}
    MSP_EXPECT(116u,s.popup_list.capacity==1);
    MSP_EXPECT(117u,read_exact(s.popup_list.array,&s.window,8));
    MSP_EXPECT(118u,read_exact(s.popup_list.array+8u,&s.origin,8) && !s.origin);
    MSP_EXPECT(119u,read_exact(s.popup_list.array+0x10u,&s.explicit_candidate,1) && s.explicit_candidate==1);
    MSP_EXPECT(120u,s.window!=p->root && s.window!=s.special &&
        mp_popup_node(s.window,s.special,p->context,0x656D6E8u,"CountryMapTooltip_terrain",0x4000u,&s.window_node));
    MSP_EXPECT(121u,mp_popup_children(s.special,p->context,s.window,&s.special_list,s.special_children));
    MSP_EXPECT(122u,ld_vector(s.window+0xF8u,1,8,&s.window_list) && s.window_list.count==1);
    MSP_EXPECT(123u,read_exact(s.window_list.array,&s.window_child,8) && ld_pointer(s.window_child) &&
        s.window_child!=s.window && s.window_child!=s.special && s.window_child!=p->root &&
        s.window_child<=UINTPTR_MAX-0xF8u && read_exact(s.window_child,&s.window_child_vtable,8) && s.window_child_vtable);
    MSP_EXPECT(124u,read_exact(s.window_child+0xF0u,&root,8) && root==s.window &&
        read_exact(s.window_child+0xE0u,&root,8) && root==p->context);
    *out=s;*stage=0;return TRUE;
#undef MSP_EXPECT
}
static unsigned msp_first_failure(const MspGates *g,unsigned k) {
    if(!g->snapshot)return 1;if(!g->loaded)return 2;if(!g->count_ok)return 3;
    if(!g->controls_current)return 4;if(!g->binding[k])return 5;
    if(!g->context_root)return 6;if(!g->special)return 7;
    for(unsigned i=0;i<4u;++i)if(!g->counts[i])return 8u+i;
    if(!g->popup)return 12;
    for(unsigned i=0;i<2u;++i)if(!g->focus_ok[i])return 13u+i;
    for(unsigned i=0;i<3u;++i)if(!g->capture_zero[i])return 15u+i;
    if(!g->found)return 18;if(!g->one_tool)return 19;if(!g->tool_parent)return 20;
    if(!g->tool_address)return 21;if(!g->roots_match)return 22;if(!g->tools_empty)return 23;return 0;
}
static BOOL msp_sample(MapDocument *doc,MspGates *g) {
    MapLayout fresh={0};Found roots={0};MpPopupStamp repeat={0};
    const unsigned offsets[4]={0x2CCu,0x2FCu,0x314u,0x2E4u},focus[2]={0x118u,0x120u},capture[3]={0x130u,0x148u,0x150u};
    ZeroMemory(g,sizeof(*g));g->snapshot=mp_snapshot(doc);g->loaded=doc->loaded;g->count_ok=doc->count==MP_ITEM_COUNT;
    if(!g->snapshot || !g->loaded){g->first_failure[0]=g->first_failure[1]=g->snapshot?2u:1u;return FALSE;}
    const MapLayout *l=&doc->layout;const NgLobbyProof *p=&l->proof;
    g->controls_snapshot=mp_controls_snapshot(&fresh);
    if(g->controls_snapshot) {
        g->proof_equal=!memcmp(&fresh.proof,&l->proof,sizeof(fresh.proof));
        g->path_equal=!memcmp(fresh.path,l->path,sizeof(MpPathNode)*MPP_RIGHT_PANEL);
        g->addresses_equal=fresh.back==l->back && fresh.back_outer==l->back_outer && fresh.tab==l->tab &&
            fresh.tab_outer==l->tab_outer && fresh.tab_caption==l->tab_caption;
    }
    g->controls_current=mp_controls_current(l);
    g->binding[0]=mp_button_binding(l,MP_BACK);g->binding[1]=mp_button_binding(l,MP_LIST);
    g->context_root=read_exact(p->context+0xD8u,&g->root,8) && g->root==p->root;
    g->special=read_exact(p->context+0xE0u,&g->special_root,8) && object_name_is(g->special_root,"_tooltip_root_");
    for(unsigned i=0;i<4u;++i)g->counts[i]=read_exact(p->context+offsets[i],&g->count[i],4) && g->count[i]==(i?0u:p->modal_count);
    g->popup=mp_popup_ready(p);
    BOOL a=msp_popup_sample(p,&g->popup_metadata,&g->popup_stage),b=msp_popup_sample(p,&repeat,&g->popup_repeat_stage);
    g->popup_split=a && b && !memcmp(&g->popup_metadata,&repeat,sizeof(repeat));
    for(unsigned i=0;i<2u;++i) {
        g->focus_read[i]=read_exact(p->context+focus[i],&g->focus[i],8);
        g->focus_direct[i]=g->focus_read[i] && (!g->focus[i] || g->focus[i]==l->back || g->focus[i]==l->back_outer || g->focus[i]==l->tab);
        if(g->focus_read[i] && !g->focus_direct[i])g->focus_category[i]=mcc_map_focus_allowed(doc,g->focus[i]);
        g->focus_ok[i]=g->focus_read[i] && (g->focus_direct[i] || g->focus_category[i]);
    }
    for(unsigned i=0;i<3u;++i) {
        g->capture_read[i]=read_exact(p->context+capture[i],&g->capture[i],8);
        g->capture_zero[i]=g->capture_read[i] && !g->capture[i];
    }
    g->found=discover_gui_dialogs_from_roots(&roots);g->tool_count=roots.tool_dialog_count;
    g->one_tool=g->found && roots.tool_dialog_count==1u;
    if(g->one_tool){g->found_tool=roots.tool_dialogs[0].address;g->found_parent=roots.tool_dialogs[0].parent;}
    g->tool_parent=g->one_tool && g->found_parent==p->root;g->tool_address=g->one_tool && g->found_tool==p->tool;
    g->roots_match=g->found && gui_roots_match_found(&roots);g->tools_empty=g->found && tool_dialogs_empty(&roots);
    for(unsigned k=0;k<2u;++k) {
        g->first_failure[k]=msp_first_failure(g,k);g->split_ready[k]=!g->first_failure[k];
        g->actual_ready[k]=mp_surface_ready(doc,k?MP_LIST:MP_BACK);
    }
    return TRUE; /* Complete diagnostic observations, even a refused surface. */
}
static unsigned long long msp_rva(uintptr_t p) {return p>=msp_base && p-msp_base<0x10000000u?(unsigned long long)(p-msp_base):0;}
/* Raw scalar/path fallback is diagnostic-only and runs only after a refusal
 * or incoherent sample. It does not create a MapDocument or grant BUSY. */
static void msp_raw_node(unsigned sample,unsigned role,uintptr_t at,const MapDocument *doc) {
    uintptr_t seen[16]={0};
    for(unsigned depth=0;depth<16u && at;++depth) {
        for(unsigned i=0;i<depth;++i)if(seen[i]==at)return;seen[depth]=at;
        uintptr_t vt=0,parent=0,context=0;uint32_t flags=0,count=0;
        BOOL read=ld_pointer(at) && at<=UINTPTR_MAX-0x118u && read_exact(at,&vt,8) && read_exact(at+0xF0u,&parent,8) &&
            read_exact(at+0xE0u,&context,8) && read_exact(at+0xD8u,&flags,4) && read_exact(at+0x104u,&count,4);
        printf("MSP_RAW_NODE sample=%u role=%u depth=%u read=%u address=%llx vt_rva=%llx parent=%llx context_equal=%u flags=%x children=%u back=%u back_outer=%u tab=%u tab_icon=%u tab_caption=%u list=%u owner=%u root=%u diagnostic_only=1\n",
            sample,role,depth,read,(unsigned long long)at,msp_rva(vt),(unsigned long long)parent,
            context==doc->layout.proof.context,flags,count,at==doc->layout.back,at==doc->layout.back_outer,
            at==doc->layout.tab,at==doc->layout.path[MPP_TAB_ICON].address,at==doc->layout.tab_caption,
            at==doc->layout.list,at==doc->layout.proof.owner,at==doc->layout.proof.root);
        if(!read || at==doc->layout.proof.root || at==doc->layout.proof.owner || context!=doc->layout.proof.context)return;
        at=parent;
    }
}
static void msp_raw(unsigned sample,const MapDocument *doc) {
    if(!doc->loaded || !ld_pointer(doc->layout.proof.context))return;
    uintptr_t context=doc->layout.proof.context;
    const unsigned pointer_offsets[7]={0xD8u,0xE0u,0x118u,0x120u,0x130u,0x148u,0x150u};
    for(unsigned i=0;i<7u;++i) {
        uintptr_t pointer=0;BOOL read=read_exact(context+pointer_offsets[i],&pointer,8);
        printf("MSP_RAW_POINTER sample=%u offset=%x read=%u pointer=%llx diagnostic_only=1\n",sample,pointer_offsets[i],read,(unsigned long long)pointer);
        if(read && pointer)msp_raw_node(sample,pointer_offsets[i],pointer,doc);
    }
    uintptr_t array=0;uint32_t count=0,capacity=0;
    BOOL vector=read_exact(context+0x1C0u,&array,8) && read_exact(context+0x1C8u,&capacity,4) && read_exact(context+0x1CCu,&count,4);
    printf("MSP_RAW_POPUP_VECTOR sample=%u read=%u array=%llx count=%u capacity=%u diagnostic_only=1\n",sample,vector,(unsigned long long)array,count,capacity);
    if(vector && count<=4u && count<=capacity && capacity<=32u && (!count || ld_pointer(array)))for(unsigned i=0;i<count;++i) {
        uintptr_t window=0,origin=0;unsigned char explicit_candidate=0;
        BOOL read=read_exact(array+(uintptr_t)i*32u,&window,8) && read_exact(array+(uintptr_t)i*32u+8u,&origin,8) &&
            read_exact(array+(uintptr_t)i*32u+0x10u,&explicit_candidate,1);
        printf("MSP_RAW_POPUP sample=%u index=%u read=%u window=%llx origin=%llx explicit=%u diagnostic_only=1\n",
            sample,i,read,(unsigned long long)window,(unsigned long long)origin,explicit_candidate);
        if(read)msp_raw_node(sample,0x1C0u+i,window,doc);
    }
}
static void msp_print(unsigned sample,const MapDocument *doc,const MspGates *g,BOOL provisional,BOOL coherent) {
    printf("MSP_SAMPLE sample=%u provisional=%u coherent=%u snapshot=%u loaded=%u count=%u count_ok=%u list_known=%u list_visible=%u vars_known=%u vars_selected=%u ranges=%u bytes=%u reason=%u index=%u pass=%u final_checks_required=2 foreground_proof=0 pause_proof=0 controller_ticket_proof=0\n",
        sample,provisional,coherent,g->snapshot,g->loaded,doc->count,g->count_ok,doc->list_known,doc->list_visible,doc->vars.known,doc->vars.selected,
        rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    printf("MSP_CONTROLS sample=%u snapshot=%u proof_equal=%u path_equal=%u addresses_equal=%u current=%u back_binding=%u list_binding=%u context_root=%u special_root=%u root=%llx special=%llx\n",
        sample,g->controls_snapshot,g->proof_equal,g->path_equal,g->addresses_equal,g->controls_current,g->binding[0],g->binding[1],g->context_root,g->special,
        (unsigned long long)g->root,(unsigned long long)g->special_root);
    for(unsigned i=0;i<4u;++i)printf("MSP_COUNT sample=%u index=%u value=%u expected=%u accepted=%u\n",sample,i,g->count[i],i?0u:doc->layout.proof.modal_count,g->counts[i]);
    printf("MSP_POPUP sample=%u actual=%u split=%u stage=%u repeat_stage=%u count=%d capacity=%d window=%llx origin=%llx explicit=%u modal_count=%u\n",
        sample,g->popup,g->popup_split,g->popup_stage,g->popup_repeat_stage,g->popup_metadata.popup_list.count,g->popup_metadata.popup_list.capacity,
        (unsigned long long)g->popup_metadata.window,(unsigned long long)g->popup_metadata.origin,g->popup_metadata.explicit_candidate,doc->layout.proof.modal_count);
    for(unsigned i=0;i<2u;++i)printf("MSP_FOCUS sample=%u index=%u read=%u pointer=%llx direct=%u category=%u accepted=%u\n",
        sample,i,g->focus_read[i],(unsigned long long)g->focus[i],g->focus_direct[i],g->focus_category[i],g->focus_ok[i]);
    for(unsigned i=0;i<3u;++i)printf("MSP_CAPTURE sample=%u index=%u read=%u pointer=%llx zero=%u\n",sample,i,g->capture_read[i],(unsigned long long)g->capture[i],g->capture_zero[i]);
    printf("MSP_ROOTS sample=%u found=%u count=%u one=%u parent_match=%u address_match=%u table_match=%u empty=%u tool=%llx parent=%llx\n",
        sample,g->found,g->tool_count,g->one_tool,g->tool_parent,g->tool_address,g->roots_match,g->tools_empty,(unsigned long long)g->found_tool,(unsigned long long)g->found_parent);
    for(unsigned k=0;k<2u;++k)printf("MSP_SURFACE sample=%u kind=%u actual=%u split=%u first_failure=%u observational_only=1 activation_proof=0\n",
        sample,k?MP_LIST:MP_BACK,g->actual_ready[k],g->split_ready[k],g->first_failure[k]);
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--surface-gates"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=MSP_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=MSP_CREATION || *end)return 1;
    msp_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,MSP_PID);
    if(!msp_process)return 2;msp_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(msp_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,MSP_PID);if(snap==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);BOOL matched=Module32FirstW(snap,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(snap);if(!matched)goto done;msp_base=(uintptr_t)module.modBaseAddr;if(!exact_game_hash())goto done;
    printf("MSP_BEGIN pid=%u creation=%llu exact_exe=1 max_samples=3 max_ms=%u max_reads=%u max_bytes=%u native_calls=0 text_payloads=0 private_payloads=0 name_getters=0 input=0 target_writes=0 heap_scan=0\n",
        MSP_PID,(unsigned long long)creation,MSP_MAX_MS,MSP_MAX_READS,MSP_MAX_BYTES);
    unsigned coherent_count=0,back_ready=0,list_ready=0,changing=0;MspGates previous={0};BOOL have_previous=FALSE;
    for(unsigned i=0;i<3u && GetTickCount()-msp_started<14000u;++i) {
        MapDocument *doc=calloc(1,sizeof(*doc));MspGates *g=calloc(1,sizeof(*g));
        if(!doc || !g){free(doc);free(g);goto done;}
        RdsScope *scope=rds_begin();BOOL provisional=FALSE,coherent=FALSE;
        if(scope){__try {provisional=msp_sample(doc,g);} __finally {coherent=rds_finish(scope,provisional);}}
        if(coherent)++coherent_count;if(coherent && g->actual_ready[0])++back_ready;if(coherent && g->actual_ready[1])++list_ready;
        BOOL changed=have_previous && memcmp(&previous,g,sizeof(*g));if(changed)++changing;
        msp_print(i,doc,g,provisional,coherent);
        printf("MSP_TRANSITION sample=%u changed=%u busy_mutation_candidate=%u capture_present=%u unsupported_persistent_not_proved=1\n",
            i,changed,rds_last.reason==6u,(g->capture[0] || g->capture[1] || g->capture[2])!=0);
        if(!coherent || !g->actual_ready[0] || !g->actual_ready[1])msp_raw(i,doc);
        previous=*g;have_previous=TRUE;SecureZeroMemory(g,sizeof(*g));SecureZeroMemory(doc,sizeof(*doc));free(g);free(doc);
        if(i<2u)Sleep(100u);
    }
    if(WaitForSingleObject(msp_process,0)!=WAIT_TIMEOUT || !exact_game_hash() ||
       !GetProcessTimes(msp_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("MSP_END coherent=%u back_ready=%u list_ready=%u changed_samples=%u elapsed_ms=%lu reads=%llu bytes=%llu session_post=1 exact_exe_post=1 native_calls=0 target_writes=0\n",
        coherent_count,back_ready,list_ready,changing,(unsigned long)(GetTickCount()-msp_started),(unsigned long long)msp_reads,(unsigned long long)msp_bytes);
    result=0; /* A measured surface refusal is a successful diagnostic result. */
done:CloseHandle(msp_process);return result;
}
