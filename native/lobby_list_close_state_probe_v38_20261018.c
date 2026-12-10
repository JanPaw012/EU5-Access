/* Start38/Core6ABA. PDB-free metadata, using the reviewed HeaderMetadata
 * RPM/module adapter and production pure GUI/source readers. A bounded full
 * source is checked without captions, private payloads, own DLL layout or
 * any native operation.
 * Current local pairs cannot reconstruct the installed DLL's saved job. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define LCS_PID 33392u
#define LCS_CREATION UINT64_C(134368261512022434)
#define LCS_CORE_BASE UINT64_C(140713219522560)
#define LCS_CORE_SIZE 8458240u
#define LCS_MAX_MS 10000u
#define LCS_MAX_READS 1000000u
#define LCS_MAX_BYTES (16u*1024u*1024u)
static HANDLE lcs_process;
static uintptr_t lcs_base;
static DWORD lcs_image_size,lcs_started;
static uint64_t lcs_reads,lcs_bytes;
static BOOL lcs_budget_refused,lcs_own_read_refused;
static BOOL lcs_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;
    if(bytes && (at>UINTPTR_MAX-bytes ||
       (at<LCS_CORE_BASE+LCS_CORE_SIZE && at+bytes>LCS_CORE_BASE))) {
        lcs_own_read_refused=TRUE;return FALSE;
    }
    if(++lcs_reads>LCS_MAX_READS || bytes>LCS_MAX_BYTES-lcs_bytes ||
       GetTickCount()-lcs_started>=LCS_MAX_MS) {lcs_budget_refused=TRUE;return FALSE;}
    lcs_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD lcs_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(lcs_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() lcs_process
#define GetCurrentProcessId() LCS_PID
#define GetModuleHandleW(x) ((HMODULE)lcs_base)
#define GetModuleFileNameW(m,p,c) lcs_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(lcs_process,a,b,c)
#define ReadProcessMemory lcs_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory

static BOOL lcs_modules(void) {
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,LCS_PID);
    if(snapshot==INVALID_HANDLE_VALUE)return FALSE;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    unsigned games=0,cores=0;BOOL matched=TRUE;
    if(Module32FirstW(snapshot,&module))do {
        if(!_wcsicmp(module.szModule,L"eu5.exe")) {
            ++games;
            if((lcs_base && lcs_base!=(uintptr_t)module.modBaseAddr) ||
               (lcs_image_size && lcs_image_size!=module.modBaseSize))matched=FALSE;
            lcs_base=(uintptr_t)module.modBaseAddr;lcs_image_size=module.modBaseSize;
        }
        if(!_wcsicmp(module.szModule,L"EU5AccessCore.dll")) {
            ++cores;
            if((uint64_t)(uintptr_t)module.modBaseAddr!=LCS_CORE_BASE || module.modBaseSize!=LCS_CORE_SIZE)matched=FALSE;
        }
    }while(Module32NextW(snapshot,&module));
    CloseHandle(snapshot);return matched && games==1u && cores==1u;
}
typedef struct LcsObservation {
    BOOL strict_back,strict_list,read_back,read_list,typed_row,close_pick_precondition;
    BOOL tuple_read,tuple_empty,tuple_nonempty_shape,tuple_malformed,selection_resolved,single_player;
    BOOL header_read,box_present,box_vt_read,box_vt_expected,box_parent_same,box_context_same;
    BOOL box_read,sort_type_read,sort_record_bound,raw_source_read,raw_source_vt_expected;
    uintptr_t box_address,box_vtable,box_parent,box_context,raw_source,raw_source_vtable;
    uint32_t box_flags,box_children;
    MpCountrySelection tuple;
    uintptr_t resolved_country;
    MpCountrySourceHeader header,raw_header,sort_header;
    MpPathNode box;
} LcsObservation;
static void lcs_observe(const MapDocument *doc,LcsObservation *out) {
    LcsObservation o;ZeroMemory(&o,sizeof(o));uintptr_t base=lcs_base;uint32_t sort_type=0;
    o.strict_back=mp_surface_ready(doc,MP_BACK);o.strict_list=mp_surface_ready(doc,MP_LIST);
    o.read_back=mp_read_surface_ready(doc,MP_BACK);o.read_list=mp_read_surface_ready(doc,MP_LIST);
    o.typed_row=mp_list_popup_ready(doc);o.close_pick_precondition=mp_list_close_pick_surface_ready(doc);
    o.single_player=mps_single_player(doc);o.tuple_read=mpcs_selection_read(doc->layout.proof.model,&o.tuple);
    if(o.tuple_read) {
        o.tuple_empty=!o.tuple.provider && o.tuple.fullref==UINT32_MAX;
        o.tuple_nonempty_shape=ld_pointer(o.tuple.provider) && o.tuple.fullref!=UINT32_MAX;
        o.tuple_malformed=!o.tuple_empty && !o.tuple_nonempty_shape;
    }
    MpCountrySelection resolved={0};
    o.selection_resolved=mgr_selection(doc,&resolved,&o.resolved_country) && o.tuple_read &&
        !memcmp(&resolved,&o.tuple,sizeof(resolved));
    o.header_read=mp_country_source_header_read(doc,&o.header);
    const MpPathNode *list=&doc->layout.path[MPP_LIST];
    if(list->count && list->count<=MP_CHILD_LIMIT && ld_pointer(list->child[0])) {
        o.box_address=list->child[0];o.box_present=TRUE;
        o.box_vt_read=read_exact(o.box_address,&o.box_vtable,8);
        o.box_vt_expected=o.box_vt_read && o.box_vtable==base+0x630FE00u;
        o.box_parent_same=read_exact(o.box_address+0xF0u,&o.box_parent,8) && o.box_parent==doc->layout.list;
        o.box_context_same=read_exact(o.box_address+0xE0u,&o.box_context,8) && o.box_context==doc->layout.proof.context;
        if(!read_exact(o.box_address+0xD8u,&o.box_flags,4))o.box_flags=UINT32_MAX;
        if(!read_exact(o.box_address+0x104u,&o.box_children,4))o.box_children=UINT32_MAX;
        o.box_read=mp_path_node(o.box_address,doc->layout.list,doc->layout.proof.context,0x630FE00u,3u,&o.box);
        o.sort_type_read=mp_country_type(base+0x83B48A8u,&sort_type);
    }
    /* Exactly the known handler source pointer, VT and 24 public metadata
     * bytes. This refusal diagnostic never substitutes for the full header. */
    uintptr_t handler=doc->layout.proof.session.handler;
    if(ld_pointer(handler) && handler<=UINTPTR_MAX-0xF90u &&
       read_exact(handler+0xF88u,&o.raw_source,8) && ld_pointer(o.raw_source) &&
       o.raw_source!=base+0x8404990u && o.raw_source<=UINTPTR_MAX-0x410u &&
       read_exact(o.raw_source,&o.raw_source_vtable,8)) {
        o.raw_source_vt_expected=o.raw_source_vtable==base+0x6390B08u;
        if(o.raw_source_vt_expected) {
            unsigned char fields[24]={0};
            o.raw_source_read=read_exact(o.raw_source+0x3F8u,fields,sizeof(fields));
            if(o.raw_source_read) {
                memcpy(&o.raw_header.array,fields,8);memcpy(&o.raw_header.capacity_metadata,fields+8,4);
                memcpy(&o.raw_header.count,fields+12,4);memcpy(&o.raw_header.allocator,fields+16,8);
            }
            SecureZeroMemory(fields,sizeof(fields));
        }
    }
    if(o.box_read && o.sort_type_read && o.raw_source_vt_expected)
        o.sort_record_bound=mp_country_sort_record(&o.box,sort_type,o.raw_source,&o.sort_header);
    *out=o;
}
static BOOL lcs_round(unsigned round) {
    MapDocument doc[2];LcsObservation o[2];
    ZeroMemory(doc,sizeof(doc));ZeroMemory(o,sizeof(o));ZeroMemory(&rds_last,sizeof(rds_last));
    DWORD started=GetTickCount();uint64_t reads=lcs_reads,bytes=lcs_bytes;
    BOOL complete=FALSE,coherent=FALSE,pair_same=FALSE,identity_same=FALSE,header_same=FALSE;
    RdsScope *scope=rds_begin();
    if(scope) {
        __try {
            for(unsigned i=0;i<2u;++i) {if(!mp_snapshot(&doc[i]))__leave;lcs_observe(&doc[i],&o[i]);}
            pair_same=!memcmp(&doc[0],&doc[1],sizeof(doc[0]));
            identity_same=mpl_close_identity_same(&doc[0],&doc[1]);
            header_same=o[0].header_read && o[1].header_read && !memcmp(&o[0].header,&o[1].header,sizeof(o[0].header));
            complete=pair_same && identity_same && !memcmp(&o[0],&o[1],sizeof(o[0]));
        } __finally {coherent=rds_finish(scope,complete);}
    }
    printf("LCS38_SAMPLE round=%u observations_complete=%u coherent=%u elapsed_ms=%lu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2\n",
        round,complete,coherent,(unsigned long)(GetTickCount()-started),(unsigned long long)(lcs_reads-reads),
        (unsigned long long)(lcs_bytes-bytes),rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(coherent) {
        const LcsObservation *s=&o[0];
        printf("LCS38_SURFACE round=%u list_known=%u list_visible=%u vars_known=%u vars_selected=%u fullpath_known_closed=%u strict_back=%u strict_list=%u read_back=%u read_list=%u typed_row=%u close_pick_precondition=%u current_pair_same=%u current_pair_close_identity_same=%u saved_job_compared=0\n",
            round,doc[0].list_known,doc[0].list_visible,doc[0].vars.known,doc[0].vars.selected,
            doc[0].list_known && !doc[0].list_visible && doc[0].vars.known && !doc[0].vars.selected,
            s->strict_back,s->strict_list,s->read_back,s->read_list,s->typed_row,s->close_pick_precondition,pair_same,identity_same);
        printf("LCS38_SOURCE round=%u full_header_read=%u current_pair_header_same=%u full_header_list_box_flags=%X raw_source_vt_expected=%u raw_source_read=%u raw_count=%d raw_capacity_metadata=%d raw_array_present=%u raw_allocator_present=%u box_present=%u box_vt_read=%u box_vt_expected=%u box_parent_same=%u box_context_same=%u box_flags=%X box_children=%u box_full_read=%u sort_type_read=%u sort_record_bound=%u full_count=%d sort_records_count=%d cached_ui_header_compared=0\n",
            round,s->header_read,header_same,s->header_read?s->header.list_box.flags:0u,s->raw_source_vt_expected,s->raw_source_read,
            s->raw_header.count,s->raw_header.capacity_metadata,!!s->raw_header.array,!!s->raw_header.allocator,
            s->box_present,s->box_vt_read,s->box_vt_expected,s->box_parent_same,s->box_context_same,
            s->box_flags,s->box_children,s->box_read,s->sort_type_read,s->sort_record_bound,
            s->header_read?s->header.count:0,s->sort_record_bound?s->sort_header.sort_records.count:0);
        printf("LCS38_SELECTION round=%u tuple_read=%u empty=%u nonempty_shape=%u malformed=%u typed_selection_valid=%u country_present=%u single_player=%u values=0\n",
            round,s->tuple_read,s->tuple_empty,s->tuple_nonempty_shape,s->tuple_malformed,
            s->selection_resolved,!!s->resolved_country,s->single_player);
    } else printf("LCS38_DISCARDED round=%u observations_published=0 saved_job_compared=0\n",round);
    SecureZeroMemory(doc,sizeof(doc));SecureZeroMemory(o,sizeof(o));return coherent;
}
static BOOL lcs_full_source_round(unsigned round) {
    MapDocument doc={0},after={0};MpCountrySelection selected={0},again={0};uintptr_t country=0,again_country=0;
    MpCountrySource *source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*source));
    BOOL snapshot=FALSE,loaded=FALSE,selection=FALSE,header_current=FALSE,member_current=FALSE;
    BOOL complete=FALSE,coherent=FALSE;unsigned matches=0,index=UINT32_MAX;
    DWORD started=GetTickCount();uint64_t reads=lcs_reads,bytes=lcs_bytes;
    ZeroMemory(&rds_last,sizeof(rds_last));
    if(!source)return FALSE;
    RdsScope *scope=rds_begin();
    if(scope) {
        __try {
            snapshot=mp_snapshot(&doc);if(!snapshot)__leave;
            loaded=mp_country_source_load(&doc,source);
            selection=mgr_selection(&doc,&selected,&country);
            if(loaded && selection && country)for(unsigned i=0;i<(unsigned)source->count;++i)
                if(source->country[i].pointer==country && source->country[i].fullref==selected.fullref){++matches;index=i;}
            if(matches==1u)member_current=mp_country_member_current(&doc,source,index);
            if(loaded)header_current=mp_country_source_header_current(&doc,source);
            BOOL selection_again=mgr_selection(&doc,&again,&again_country);
            complete=mp_snapshot(&after) && !memcmp(&doc,&after,sizeof(doc)) &&
                (!loaded || header_current) && selection_again==selection &&
                (!selection || (!memcmp(&selected,&again,sizeof(selected)) && country==again_country));
        } __finally {coherent=rds_finish(scope,complete);}
    }
    printf("LCS38_FULLSOURCE round=%u snapshot=%u observations_complete=%u coherent=%u elapsed_ms=%lu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2",
        round,snapshot,complete,coherent,(unsigned long)(GetTickCount()-started),(unsigned long long)(lcs_reads-reads),
        (unsigned long long)(lcs_bytes-bytes),rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(coherent)printf(" fullpath_known_closed=%u full_source_loaded=%u count=%d header_current=%u list_box_flags=%X selected_tuple_valid=%u selected_empty=%u selected_country_present=%u selected_matches=%u selected_unique=%u selected_member_current=%u cached_ui_header_compared=0 names=0\n",
        doc.list_known && !doc.list_visible && doc.vars.known && !doc.vars.selected,loaded,loaded?source->count:0,
        header_current,loaded?source->list_box.flags:0u,selection,selection && !selected.provider && selected.fullref==UINT32_MAX,
        !!country,matches,matches==1u,member_current);
    else printf(" observations_published=0 cached_ui_header_compared=0 names=0\n");
    SecureZeroMemory(source,sizeof(*source));HeapFree(GetProcessHeap(),0,source);return coherent;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--list-close-v38"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=LCS_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=LCS_CREATION || *end)return 1;
    lcs_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,LCS_PID);if(!lcs_process)return 2;
    lcs_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(lcs_process,0)!=WAIT_TIMEOUT || !GetProcessTimes(lcs_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !lcs_modules() || !exact_game_hash())goto done;
    printf("LCS38_BEGIN session_pinned=1 loaded_core_pinned=1 exact_exe=1 rounds=3 max_ms=%u max_reads=%u max_bytes=%u pdb=0 own_layout=0 saved_job_compared=0 source_enumeration=1 source_limit=4096 compiled_pure_reader=1 installed_reader_claim=0 captions=0 private_payloads=0 native_calls=0 getters=0 input=0 target_writes=0 foreground_proof=0 activation_proof=0\n",
        LCS_MAX_MS,LCS_MAX_READS,LCS_MAX_BYTES);
    unsigned rounds=0,coherent=0,source_coherent=0;
    for(;rounds<3u && GetTickCount()-lcs_started<LCS_MAX_MS;++rounds) {
        if(lcs_round(rounds))++coherent;if(lcs_full_source_round(rounds))++source_coherent;if(rounds<2u)Sleep(25u);
    }
    if(WaitForSingleObject(lcs_process,0)!=WAIT_TIMEOUT || !lcs_modules() || !exact_game_hash() ||
       !GetProcessTimes(lcs_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("LCS38_END rounds=%u coherent_rounds=%u coherent_fullsource_rounds=%u budget_refused=%u own_core_read_refused=%u elapsed_ms=%lu reads=%llu bytes=%llu session_post=1 loaded_core_post=1 exact_exe_post=1 saved_job_compared=0 cached_ui_header_compared=0 native_calls=0 target_writes=0\n",
        rounds,coherent,source_coherent,lcs_budget_refused,lcs_own_read_refused,(unsigned long)(GetTickCount()-lcs_started),
        (unsigned long long)lcs_reads,(unsigned long long)lcs_bytes);
    result=rounds==3u && coherent>=2u && source_coherent>=2u && !lcs_budget_refused && !lcs_own_read_refused?0:3;
done:CloseHandle(lcs_process);return result;
}
