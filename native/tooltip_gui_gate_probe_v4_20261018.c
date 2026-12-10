/* Start37/CoreAEFF: PDB-free, read-only metadata for the Alt+T GUI gate.
 * Scaffold reviewed from lobby_selection_rules_proof_probe_v3_20261018.c
 * and its V2 RPM/module/hash adapter. No old entry point is included.
 * Three fixed attempts, each a fresh MapDocument/header and outer RDS final2.
 * A FALSE gate is an observation, never an excuse to retry until success.
 * No source enumeration, names, text, getters, native calls or target writes.
 * Codex may be foreground: this is NOT physical focus/request admission proof.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define GUI4_PID 40996u
#define GUI4_CREATION UINT64_C(134368200738531885)
#define GUI4_CORE_BASE UINT64_C(140713219588096)
#define GUI4_CORE_SIZE 8429568u
#define GUI4_MAX_MS 10000u
#define GUI4_MAX_READS 1000000u
#define GUI4_MAX_BYTES (16u*1024u*1024u)
static HANDLE gui4_process;
static uintptr_t gui4_base;
static DWORD gui4_image_size,gui4_started;
static uint64_t gui4_reads,gui4_bytes;
static BOOL gui4_budget_refused;
static BOOL gui4_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if(++gui4_reads>GUI4_MAX_READS || bytes>GUI4_MAX_BYTES-gui4_bytes ||
       GetTickCount()-gui4_started>=GUI4_MAX_MS) {
        gui4_budget_refused=TRUE;return FALSE;
    }
    gui4_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD gui4_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(gui4_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() gui4_process
#define GetCurrentProcessId() GUI4_PID
#define GetModuleHandleW(x) ((HMODULE)gui4_base)
#define GetModuleFileNameW(m,p,c) gui4_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(gui4_process,a,b,c)
#define ReadProcessMemory gui4_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#include "tooltip_key_bindings.inc"
#undef ReadProcessMemory

static BOOL gui4_modules(void) {
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,GUI4_PID);
    if(snapshot==INVALID_HANDLE_VALUE)return FALSE;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    unsigned games=0,cores=0;BOOL matched=TRUE;
    if(Module32FirstW(snapshot,&module))do {
        if(!_wcsicmp(module.szModule,L"eu5.exe")) {
            ++games;
            if((gui4_base && gui4_base!=(uintptr_t)module.modBaseAddr) ||
               (gui4_image_size && gui4_image_size!=module.modBaseSize))matched=FALSE;
            gui4_base=(uintptr_t)module.modBaseAddr;gui4_image_size=module.modBaseSize;
        }
        if(!_wcsicmp(module.szModule,L"EU5AccessCore.dll")) {
            ++cores;
            if((uint64_t)(uintptr_t)module.modBaseAddr!=GUI4_CORE_BASE ||
               module.modBaseSize!=GUI4_CORE_SIZE)matched=FALSE;
        }
    }while(Module32NextW(snapshot,&module));
    CloseHandle(snapshot);return matched && games==1u && cores==1u;
}
static BOOL gui4_image_range(uintptr_t address,size_t bytes) {
    return gui4_base && gui4_image_size && address>=gui4_base &&
        address-gui4_base<gui4_image_size && bytes<=gui4_image_size-(address-gui4_base);
}
static BOOL gui4_known_map(const MapDocument *doc,uintptr_t address) {
    if(!doc || !address)return FALSE;
    if(address==doc->layout.proof.root || address==doc->layout.proof.owner ||
       address==doc->layout.proof.layer || address==doc->layout.proof.tool)return TRUE;
    for(unsigned i=0;i<MP_PATH_LIMIT;++i)if(address==doc->layout.path[i].address)return TRUE;
    return FALSE;
}
static int gui4_binding_read(uintptr_t address,void *out,size_t bytes,void *opaque) {
    (void)opaque;return read_exact(address,out,bytes);
}
typedef struct Gui4Observation {
    BOOL snapshot,closing_snapshot,document_same,source_before,source_after,header_same;
    BOOL strict_back,strict_list,read_back,read_list,typed_row;
    BOOL focus_read,focus_present,focus_pointer_valid,focus_vtable_read,focus_vtable_in_image;
    BOOL focus_method_read,focus_method_in_image,focus_context_read,focus_context_same;
    BOOL focus_parent_read,focus_parent_known_map,focus_known_map,focus_back,focus_back_outer,focus_tab;
    BOOL receiving_read,tuple_read,tuple_empty,tuple_nonempty_shape,tuple_malformed_shape,single_player;
    uint32_t focus_vtable_rva,focus_method_rva;
    unsigned binding_state;
    unsigned char receiving;
} Gui4Observation;

static BOOL gui4_round(unsigned round) {
    MapDocument doc={0},closing={0};MpCountrySourceHeader before={0},after={0};
    MpCountrySelection tuple={0};TtBindingsSnapshot bindings={0};Gui4Observation o={0};
    uintptr_t focus=0,vtable=0,method=0,parent=0,context=0;
    DWORD started=GetTickCount();uint64_t reads=gui4_reads,bytes=gui4_bytes;
    BOOL complete=FALSE,coherent=FALSE;ZeroMemory(&rds_last,sizeof(rds_last));
    RdsScope *scope=rds_begin();
    if(scope) {
        __try {
            o.snapshot=mp_snapshot(&doc);
            if(o.snapshot) {
                o.source_before=mp_country_source_header_read(&doc,&before);
                o.strict_back=mp_surface_ready(&doc,MP_BACK);
                o.strict_list=mp_surface_ready(&doc,MP_LIST);
                o.read_back=mp_read_surface_ready(&doc,MP_BACK);
                o.read_list=mp_read_surface_ready(&doc,MP_LIST);
                o.typed_row=mp_list_popup_ready(&doc);
                o.focus_read=read_exact(doc.layout.proof.context+0x118u,&focus,8);
                o.focus_present=o.focus_read && focus!=0;
                o.focus_pointer_valid=o.focus_present && ld_pointer(focus) && focus<=UINTPTR_MAX-0xF8u;
                if(o.focus_pointer_valid) {
                    o.focus_known_map=gui4_known_map(&doc,focus);
                    o.focus_back=focus==doc.layout.back;o.focus_back_outer=focus==doc.layout.back_outer;
                    o.focus_tab=focus==doc.layout.tab;
                    o.focus_vtable_read=read_exact(focus,&vtable,8);
                    o.focus_vtable_in_image=o.focus_vtable_read && gui4_image_range(vtable,0x70u);
                    if(o.focus_vtable_in_image) {
                        o.focus_vtable_rva=(uint32_t)(vtable-gui4_base);
                        o.focus_method_read=read_exact(vtable+0x68u,&method,8);
                        o.focus_method_in_image=o.focus_method_read && gui4_image_range(method,1u);
                        if(o.focus_method_in_image)o.focus_method_rva=(uint32_t)(method-gui4_base);
                    }
                    o.focus_context_read=read_exact(focus+0xE0u,&context,8);
                    o.focus_context_same=o.focus_context_read && context==doc.layout.proof.context;
                    o.focus_parent_read=read_exact(focus+0xF0u,&parent,8);
                    o.focus_parent_known_map=o.focus_parent_read && gui4_known_map(&doc,parent);
                }
                o.receiving_read=read_exact(doc.layout.proof.context+0x4F8u,&o.receiving,1);
                o.binding_state=tt_bindings_current(gui4_base,doc.layout.proof.context,doc.layout.proof.root,
                    gui4_binding_read,NULL,&bindings);
                o.tuple_read=mpcs_selection_read(doc.layout.proof.model,&tuple);
                if(o.tuple_read) {
                    o.tuple_empty=!tuple.provider && tuple.fullref==UINT32_MAX;
                    o.tuple_nonempty_shape=tuple.provider!=0 && tuple.fullref!=UINT32_MAX;
                    o.tuple_malformed_shape=!o.tuple_empty && !o.tuple_nonempty_shape;
                }
                o.single_player=mps_single_player(&doc);
                o.closing_snapshot=mp_snapshot(&closing);
                o.document_same=o.closing_snapshot && !memcmp(&doc,&closing,sizeof(doc));
                if(o.closing_snapshot)o.source_after=mp_country_source_header_read(&closing,&after);
                o.header_same=o.source_before && o.source_after && !memcmp(&before,&after,sizeof(before));
            }
            /* FALSE gates are retained. Coherence is not an admission proof. */
            complete=TRUE;
        } __finally {coherent=rds_finish(scope,complete);}
    }
    printf("GUI4_ROUND round=%u observations_complete=%u coherent=%u snapshot=%u closing_snapshot=%u document_same=%u source_before=%u source_after=%u header_same=%u countries=%d list_known=%u list_visible=%u strict_back=%u strict_list=%u read_back=%u read_list=%u typed_row=%u elapsed_ms=%lu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2 foreground_proof=0 pause_proof=0 request_admission_proof=0\n",
        round,complete,coherent,o.snapshot,o.closing_snapshot,o.document_same,o.source_before,o.source_after,o.header_same,
        o.source_before?before.count:0,o.snapshot && doc.list_known,o.snapshot && doc.list_visible,
        o.strict_back,o.strict_list,o.read_back,o.read_list,o.typed_row,(unsigned long)(GetTickCount()-started),
        (unsigned long long)(gui4_reads-reads),(unsigned long long)(gui4_bytes-bytes),rds_last.ranges,rds_last.bytes,
        rds_last.reason,rds_last.index,rds_last.pass);
    printf("GUI4_FOCUS round=%u coherent=%u focus_read=%u focus_present=%u pointer_valid=%u vtable_read=%u vtable_in_image=%u vtable_rva=%X slot68_read=%u slot68_in_image=%u slot68_rva=%X context_read=%u context_same=%u parent_read=%u parent_known_map=%u focus_known_map=%u equals_back=%u equals_back_outer=%u equals_tab=%u receiving_read=%u receiving_byte=%u focus_membership_proof=0 highlighted_element_proof=0\n",
        round,coherent,o.focus_read,o.focus_present,o.focus_pointer_valid,o.focus_vtable_read,o.focus_vtable_in_image,
        o.focus_vtable_rva,o.focus_method_read,o.focus_method_in_image,o.focus_method_rva,o.focus_context_read,
        o.focus_context_same,o.focus_parent_read,o.focus_parent_known_map,o.focus_known_map,o.focus_back,
        o.focus_back_outer,o.focus_tab,o.receiving_read,(unsigned)o.receiving);
    printf("GUI4_BINDINGS round=%u coherent=%u state=%u stage=%u profile_actions=%u keyboard_slots=%u profile_conflicts=%u gui_conflicts=%u native_focus_present=%u gui_entries=%u keymap_t_verified=%u callback_calls=0\n",
        round,coherent,o.binding_state,bindings.stage,bindings.profile_count,bindings.keyboard_slots,
        bindings.profile_conflicts,bindings.gui_conflicts,bindings.native_focus!=0,bindings.used,bindings.keycode==(uint32_t)'t');
    printf("GUI4_SELECTION round=%u coherent=%u tuple_read=%u exact_empty=%u nonempty_shape=%u malformed_shape=%u single_player=%u selected_country_identity_proof=0 payloads=0\n",
        round,coherent,o.tuple_read,o.tuple_empty,o.tuple_nonempty_shape,o.tuple_malformed_shape,o.single_player);
    SecureZeroMemory(&doc,sizeof(doc));SecureZeroMemory(&closing,sizeof(closing));
    SecureZeroMemory(&before,sizeof(before));SecureZeroMemory(&after,sizeof(after));
    SecureZeroMemory(&tuple,sizeof(tuple));SecureZeroMemory(&bindings,sizeof(bindings));SecureZeroMemory(&o,sizeof(o));
    focus=vtable=method=parent=context=0;return coherent;
}

int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--gui-gate-v4"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=GUI4_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=GUI4_CREATION || *end)return 1;
    gui4_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,GUI4_PID);
    if(!gui4_process)return 2;
    gui4_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(gui4_process,0)!=WAIT_TIMEOUT ||
       !GetProcessTimes(gui4_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation ||
       !gui4_modules() || !exact_game_hash())goto done;
    printf("GUI4_BEGIN session_pinned=1 loaded_core_pinned=1 exact_exe=1 rounds=3 max_ms=%u max_reads=%u max_bytes=%u pdb=0 foreground_proof=0 pause_proof=0 activation_proof=0 request_admission_proof=0 full_source_enumeration=0 names=0 text=0 getters=0 native_calls=0 input=0 target_writes=0 payloads=0\n",
        GUI4_MAX_MS,GUI4_MAX_READS,GUI4_MAX_BYTES);
    unsigned rounds=0,coherent=0;
    for(;rounds<3u && GetTickCount()-gui4_started<GUI4_MAX_MS;++rounds) {
        if(gui4_round(rounds))++coherent;
        if(rounds<2u)Sleep(25u);
    }
    if(WaitForSingleObject(gui4_process,0)!=WAIT_TIMEOUT || !gui4_modules() || !exact_game_hash() ||
       !GetProcessTimes(gui4_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("GUI4_END rounds=%u coherent_rounds=%u budget_refused=%u elapsed_ms=%lu reads=%llu bytes=%llu session_post=1 loaded_core_post=1 exact_exe_post=1 pdb=0 native_calls=0 input=0 target_writes=0 payloads=0\n",
        rounds,coherent,gui4_budget_refused,(unsigned long)(GetTickCount()-gui4_started),
        (unsigned long long)gui4_reads,(unsigned long long)gui4_bytes);
    result=rounds==3u && coherent==3u && !gui4_budget_refused?0:3;
done:
    CloseHandle(gui4_process);return result;
}
