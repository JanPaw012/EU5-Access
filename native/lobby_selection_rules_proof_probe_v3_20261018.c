/* Start35/CoreEFE6. Pure RPM metadata for CountrySelect and Rules refusals.
 * Reuse only our V2 process/RPM/hash scaffold. No legacy main is executed.
 * FALSE is a measured observation: it still receives outer RDS final2.
 * No predicates, selection, native Mode, activation, names or target writes. */
#define main msr_v2_unused_main
#include "lobby_sort_request_proof_probe_v2_20261018.c"
#undef main

typedef struct MsvRepresentative {
    BOOL in_range,member,identity,before_read,before_valid;
} MsvRepresentative;
typedef struct MsvObservation {
    BOOL snapshot,source_before,locale_before,source_after,locale_after;
    BOOL strict_list,read_list,typed_row_popup,tuple_read,tuple_empty;
    BOOL tuple_nonempty_valid,tuple_invalid,single_player,rules_selection;
    BOOL rules_view,rules_view_busy,rules_open_binding,rules_button_header;
    BOOL rules_button_disabled;
    unsigned rules_state,rules_view_stage;
    MsvRepresentative representative[3];
} MsvObservation;

/* Same known typed provider/DB reads used by mgr_selection, without its
 * separate SP precondition. Neither resolver nor provider virtual is called. */
static BOOL msv_tuple_nonempty_valid(const MpCountrySelection *tuple) {
    uintptr_t provider_vtable=0,resolve=0,database=0,country=0;
    if(!tuple || !ld_pointer(tuple->provider) || tuple->fullref==UINT32_MAX)return FALSE;
    return read_exact(tuple->provider,&provider_vtable,8) && provider_vtable==msr_base+0x65FBB28u &&
        read_exact(provider_vtable+8u,&resolve,8) && resolve==msr_base+0x38AA340u &&
        read_exact(msr_base+0x83B3E58u,&database,8) && mpcs_resolve(database,tuple->fullref,&country);
}

static void msv_round(unsigned round,const MpCountrySource *source,const MpCountryLocaleIdentity *locale) {
    MapDocument doc={0};MgrView view={0};MpPathNode button={0};
    MpCountrySelection tuple={0},rules_tuple={0};uintptr_t rules_country=0;
    MsvObservation o={0};BOOL complete=FALSE,coherent=FALSE;
    DWORD started=GetTickCount();uint64_t reads=msr_reads,bytes=msr_bytes;
    ZeroMemory(&rds_last,sizeof(rds_last));RdsScope *scope=rds_begin();
    if(scope) {
        __try {
            o.snapshot=mp_snapshot(&doc);
            if(o.snapshot) {
                o.source_before=mp_country_source_header_current(&doc,source);
                o.locale_before=mpc_locale_current(locale);
                o.strict_list=mp_surface_ready(&doc,MP_LIST);
                o.read_list=mp_read_surface_ready(&doc,MP_LIST);
                o.typed_row_popup=mp_list_popup_ready(&doc);
                o.tuple_read=mpcs_selection_read(doc.layout.proof.model,&tuple);
                if(o.tuple_read) {
                    o.tuple_empty=!tuple.provider && tuple.fullref==UINT32_MAX;
                    o.tuple_nonempty_valid=!o.tuple_empty && msv_tuple_nonempty_valid(&tuple);
                    o.tuple_invalid=!o.tuple_empty && !o.tuple_nonempty_valid;
                }
                o.single_player=mps_single_player(&doc);
                o.rules_selection=mgr_selection(&doc,&rules_tuple,&rules_country);
                mgr_view_busy=FALSE;mgr_view_stage(MGR_VIEW_INPUT);
                o.rules_view=mgr_view_snapshot(&doc,&view);
                o.rules_view_busy=mgr_view_busy;
                o.rules_view_stage=(unsigned)InterlockedCompareExchange(&mgr_view_failure_stage,0,0);
                if(o.rules_view)o.rules_state=view.state;
                o.rules_open_binding=mgr_button_binding(&doc,FALSE);
                const MpPathNode *row=&doc.layout.path[MPP_TAB_ROW];
                if(row->count==4u)o.rules_button_header=mp_path_node(row->child[1],row->address,
                    doc.layout.proof.context,BUTTON_VTABLE_RVA,2u,&button);
                if(o.rules_button_header)o.rules_button_disabled=(button.flags&2u)!=0;
                for(unsigned sample=0;sample<3u;++sample) {
                    unsigned index=sample==0u?0u:sample==1u?1u:(unsigned)(source->count-1);
                    MpCountrySelectIdentity identity={0};MpCountrySelection before={0};
                    MsvRepresentative *r=&o.representative[sample];
                    r->in_range=source->count>0 && index<(unsigned)source->count;
                    if(r->in_range) {
                        r->member=mp_country_member_current(&doc,source,index);
                        if(r->member)r->identity=mpcs_identity(&source->country[index],&identity);
                        r->before_read=mpcs_selection_read(doc.layout.proof.model,&before);
                        if(r->identity && r->before_read)r->before_valid=mpcs_before_valid(&before,&identity);
                    }
                    SecureZeroMemory(&identity,sizeof(identity));SecureZeroMemory(&before,sizeof(before));
                }
                o.source_after=mp_country_source_header_current(&doc,source);
                o.locale_after=mpc_locale_current(locale);
            }
            /* All applicable tests have run, even when a gate returned FALSE.
             * Failed snapshot leaves dependent tests explicitly unattempted. */
            complete=TRUE;
        } __finally {coherent=rds_finish(scope,complete);}
    }
    printf("MSV_ROUND round=%u snapshot=%u map_dependent_attempted=%u source_before=%u locale_before=%u source_after=%u locale_after=%u strict_list=%u read_list=%u typed_row_popup=%u observations_complete=%u coherent=%u final_checks_required=2 elapsed_ms=%lu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u foreground_proof=0 activation_proof=0 request_admission_proof=0\n",
        round,o.snapshot,o.snapshot,o.source_before,o.locale_before,o.source_after,o.locale_after,o.strict_list,o.read_list,
        o.typed_row_popup,complete,coherent,(unsigned long)(GetTickCount()-started),(unsigned long long)(msr_reads-reads),
        (unsigned long long)(msr_bytes-bytes),rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    printf("MSV_SELECTION round=%u coherent=%u tuple_read=%u empty=%u nonempty_valid=%u invalid=%u single_player=%u rules_selection=%u payloads=0\n",
        round,coherent,o.tuple_read,o.tuple_empty,o.tuple_nonempty_valid,o.tuple_invalid,o.single_player,o.rules_selection);
    printf("MSV_RULES round=%u coherent=%u view=%u state=%u view_stage=%u view_busy=%u open_binding=%u button_header=%u disabled_bit2=%u predicate_calls=0 native_mode_calls=0\n",
        round,coherent,o.rules_view,o.rules_state,o.rules_view_stage,o.rules_view_busy,o.rules_open_binding,
        o.rules_button_header,o.rules_button_disabled);
    for(unsigned sample=0;sample<3u;++sample) {
        const MsvRepresentative *r=&o.representative[sample];
        printf("MSV_REPRESENTATIVE round=%u sample=%u coherent=%u in_range=%u exact_member=%u identity=%u before_selection_read=%u before_valid=%u select_calls=0 predicate_calls=0 payloads=0\n",
            round,sample,coherent,r->in_range,r->member,r->identity,r->before_read,r->before_valid);
    }
    SecureZeroMemory(&doc,sizeof(doc));SecureZeroMemory(&view,sizeof(view));SecureZeroMemory(&button,sizeof(button));
    SecureZeroMemory(&tuple,sizeof(tuple));SecureZeroMemory(&rules_tuple,sizeof(rules_tuple));rules_country=0;
    SecureZeroMemory(&o,sizeof(o));
}

int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--selection-rules-proof-v3"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=MSR_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=MSR_CREATION || *end)return 1;
    msr_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,MSR_PID);
    if(!msr_process)return 2;msr_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    MpCountrySource *source=NULL;MapDocument *doc=NULL;MpCountryLocaleIdentity locale={0};
    if(!GetProcessTimes(msr_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation ||
       !msr_modules() || !exact_game_hash())goto done;
    msr_started=GetTickCount();source=calloc(1,sizeof(*source));doc=calloc(1,sizeof(*doc));
    if(!source || !doc)goto done;
    printf("MSV_BEGIN session_pinned=1 loaded_core_pinned=1 exact_exe=1 max_rounds=3 representative_samples=3 max_ms=%u max_reads=%u max_bytes=%u foreground_proof=0 pause_proof=0 request_admission_proof=0 activation_proof=0 names_read=0 getters=0 native_calls=0 input=0 target_writes=0 payloads=0\n",
        MSR_MAX_MS,MSR_MAX_READS,MSR_MAX_BYTES);
    BOOL provisional=FALSE,seed=FALSE;ZeroMemory(&rds_last,sizeof(rds_last));RdsScope *scope=rds_begin();
    if(scope){__try {provisional=mp_snapshot(doc) && mp_country_source_load(doc,source) && mpc_locale_read(&locale) &&
        mp_country_source_header_current(doc,source) && mpc_locale_current(&locale);}
        __finally {seed=rds_finish(scope,provisional);}}
    printf("MSV_SOURCE provisional=%u ready=%u countries=%d ranges=%u bytes=%u reason=%u index=%u pass=%u final_checks_required=2 names=0 geography=0\n",
        provisional,seed,seed?source->count:0,rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(seed)for(unsigned round=0;round<3u && GetTickCount()-msr_started<9000u;++round)msv_round(round,source,&locale);
    if(WaitForSingleObject(msr_process,0)!=WAIT_TIMEOUT || !msr_modules() || !exact_game_hash() ||
       !GetProcessTimes(msr_process,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("MSV_END seed=%u elapsed_ms=%lu reads=%llu bytes=%llu session_post=1 loaded_core_post=1 exact_exe_post=1 native_calls=0 input=0 target_writes=0 payloads=0\n",
        seed,(unsigned long)(GetTickCount()-msr_started),(unsigned long long)msr_reads,(unsigned long long)msr_bytes);result=0;
done:
    if(source){SecureZeroMemory(source,sizeof(*source));free(source);}if(doc){SecureZeroMemory(doc,sizeof(*doc));free(doc);}
    SecureZeroMemory(&locale,sizeof(locale));CloseHandle(msr_process);return result;
}
