/* Rules is currently CLOSED. Inspect only its retained known editor's
 * numeric bindings. No visible-state change, surface permission or value. */
#define RPM_METADATA_PROBE_NO_MAIN 1
#include "rules_preset_metadata_probe_v2_20261018.c"
#undef RPM_METADATA_PROBE_NO_MAIN
#ifndef RPE_METADATA_VERSION
#define RPE_METADATA_VERSION 3u
#define RPE_METADATA_CLI "--preset-editor-metadata-v3"
#endif
#define RPE_CALLBACK_LIMIT 8u
typedef struct RpeCallback {uintptr_t object,vt,dispatch,owner;BOOL recognized;RpmExpression expression;unsigned group;} RpeCallback;
typedef struct RpeSnapshot {
    MgrNode node[8];
    AmBindingVector group[2];
    RpeCallback callback[RPE_CALLBACK_LIMIT];unsigned callbacks;
    uintptr_t validator,validator_vt,validator_check,validator_apply,setter,getter,notify;
    uint32_t maximum;unsigned char shown;
} RpeSnapshot;
static unsigned rpe_stage,rpe_group,rpe_callback;
#ifdef RPE_PATH_DIAGNOSTICS
typedef struct RpeRawNode {uintptr_t vt,parent,context;uint32_t flags,capacity,count;BOOL readable;} RpeRawNode;
typedef struct RpePathDiagnostic {
    unsigned edge,slot,expected_vt,expected_count;BOOL active,result,parent_same,slot_same;
    uintptr_t expected_parent,expected_context;
    uint32_t expected_parent_flags,expected_parent_count,expected_parent_capacity;
    unsigned membership_matches;
    RpeRawNode parent,parent_after,first,after;
} RpePathDiagnostic;
static RpePathDiagnostic rpe_path_diagnostic;
static unsigned rpe_path_edge,rpe_path_operation;
static BOOL rpe_raw_node(uintptr_t at,RpeRawNode *out) {
    ZeroMemory(out,sizeof(*out));
    out->readable=ld_pointer(at) && at<=UINTPTR_MAX-0x108u &&
        read_exact(at,&out->vt,8) && read_exact(at+0xF0u,&out->parent,8) &&
        read_exact(at+0xE0u,&out->context,8) && read_exact(at+0xD8u,&out->flags,4) &&
        read_exact(at+0x100u,&out->capacity,4) && read_exact(at+0x104u,&out->count,4);
    return out->readable;
}
#endif
/* V6 uses the same local full-width representation as the MRW reader.
 * All relation/type/slot/active/two-sample guards stay equivalent to MRC;
 * only the flags representation differs before exact mgr_membership. */
#ifdef RPE_FULL_NODE_REPRESENTATION
static BOOL rpe_full_child(const MgrNode *parent,unsigned slot,unsigned vt,unsigned count,BOOL active,MgrNode *out) {
    uintptr_t at=0,again=0;MgrNode first={0},second={0};
    if(!parent || !out || slot>=parent->count ||
       !read_exact(parent->children+(uintptr_t)slot*8u,&at,8) ||
       !mgr_node(at,parent->context,&first) || first.parent!=parent->widget ||
       first.vtable!=target_base+vt || first.count!=count || (active && (first.flags&0x18u)) ||
       !read_exact(parent->children+(uintptr_t)slot*8u,&again,8) || again!=at ||
       !mgr_node(at,parent->context,&second) || memcmp(&first,&second,sizeof(first)))return FALSE;
    *out=first;return TRUE;
}
#endif
static BOOL rpe_child(const MgrNode *parent,unsigned slot,unsigned vt,unsigned count,BOOL active,MgrNode *out) {
#ifdef RPE_PATH_DIAGNOSTICS
    RpePathDiagnostic *d=&rpe_path_diagnostic;ZeroMemory(d,sizeof(*d));
    d->edge=++rpe_path_edge;d->slot=slot;d->expected_vt=vt;d->expected_count=count;d->active=active;
    rpe_path_operation=1u;uintptr_t first=0,after=0;
    if(parent && rpe_raw_node(parent->widget,&d->parent)) {
        d->expected_parent=parent->widget;d->expected_context=parent->context;
        d->parent_same=d->parent.vt==parent->vtable && d->parent.parent==parent->parent &&
            d->parent.context==parent->context && d->parent.flags==parent->flags &&
            d->parent.count==parent->count && d->parent.capacity==parent->capacity;
        if(slot<parent->count && read_exact(parent->children+(uintptr_t)slot*8u,&first,8))
            (void)rpe_raw_node(first,&d->first);
    }
#endif
#ifdef RPE_FULL_NODE_REPRESENTATION
    BOOL valid=rpe_full_child(parent,slot,vt,count,active,out);
#else
    BOOL valid=mrc_child(parent,slot,vt,count,active,out);
#endif
#ifdef RPE_PATH_DIAGNOSTICS
    d->result=valid;
    if(parent && slot<parent->count && read_exact(parent->children+(uintptr_t)slot*8u,&after,8)) {
        d->slot_same=first==after;(void)rpe_raw_node(after,&d->after);
    }
#endif
    return valid;
}
#ifdef RPE_MEMBERSHIP_DIAGNOSTICS
static BOOL rpe_membership(const MgrNode *parent,const MgrNode *child,unsigned edge) {
    RpePathDiagnostic *d=&rpe_path_diagnostic;ZeroMemory(d,sizeof(*d));
    d->edge=edge;d->slot=UINT32_MAX;d->expected_vt=(unsigned)(child->vtable-target_base);d->expected_count=child->count;
    d->expected_parent=parent->widget;d->expected_context=parent->context;
    d->expected_parent_flags=parent->flags;d->expected_parent_count=parent->count;d->expected_parent_capacity=parent->capacity;
    rpe_path_edge=edge;rpe_path_operation=2u;
    (void)rpe_raw_node(parent->widget,&d->parent);(void)rpe_raw_node(child->widget,&d->first);
    d->parent_same=d->parent.readable && d->parent.vt==parent->vtable && d->parent.parent==parent->parent &&
        d->parent.context==parent->context && d->parent.flags==parent->flags &&
        d->parent.count==parent->count && d->parent.capacity==parent->capacity;
    if(parent->count<=MGR_CHILD_LIMIT)for(unsigned i=0;i<parent->count;++i) {
        uintptr_t at=0;if(!read_exact(parent->children+(uintptr_t)i*8u,&at,8))break;
        if(at==child->widget)++d->membership_matches;
    }
    BOOL valid=mgr_membership(parent,child->widget);d->result=valid;
    (void)rpe_raw_node(parent->widget,&d->parent_after);(void)rpe_raw_node(child->widget,&d->after);
    return valid;
}
#endif
static BOOL rpe_callbacks(uintptr_t editor,unsigned group,RpeSnapshot *out) {
    const AmBindingVector *v=&out->group[group];
    if((unsigned)v->count>RPE_CALLBACK_LIMIT-out->callbacks)return FALSE;
    for(unsigned i=0;i<(unsigned)v->count;++i) {
        rpe_group=group;rpe_callback=i;
        RpeCallback *c=&out->callback[out->callbacks++];c->group=group;uintptr_t expression=0;
        if(!read_exact(v->array+(uintptr_t)i*72u+0x40u,&c->object,8) || !ld_pointer(c->object) ||
           !read_exact(c->object,&c->vt,8) || !rpm_in_image(c->vt) ||
           !read_exact(c->vt+0x10u,&c->dispatch,8) || !rpm_in_image(c->dispatch))return FALSE;
        c->recognized=(c->vt==target_base+0x630B4B0u && c->dispatch==target_base+0xE75C20u) ||
            (c->vt==target_base+0x657D1B0u && c->dispatch==target_base+0x329F550u);
        if(!c->recognized)continue; /* No owner/expression layout assumption. */
        if(!read_exact(c->object+8u,&c->owner,8) || c->owner!=editor ||
           !read_exact(c->object+0x10u,&expression,8) || !ld_pointer(expression) ||
           !rpm_expression(expression,&c->expression))return FALSE;
    }
    return TRUE;
}
static BOOL rpe_sample(const MapDocument *map,const MgrView *view,RpeSnapshot *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));rpe_stage=1u;
#ifdef RPE_PATH_DIAGNOSTICS
    rpe_path_edge=0;rpe_path_operation=0;ZeroMemory(&rpe_path_diagnostic,sizeof(rpe_path_diagnostic));
#endif
    if(!map || !map->loaded || !view || view->state!=MGR_CLOSED ||
       !read_exact(view->controller+0xE0u,&out->shown,1) || out->shown ||
       !mgr_node(view->window,view->context,&out->node[0]) ||
       (out->node[0].flags&0x18u)!=0x18u)return FALSE;
    rpe_stage=2u;
    if(!rpe_child(&out->node[0],0u,0x630FE00u,2u,FALSE,&out->node[1]) ||
       !rpe_child(&out->node[1],1u,0x630FE00u,2u,FALSE,&out->node[2]) ||
       !rpe_child(&out->node[2],1u,0x6315CE8u,3u,FALSE,&out->node[3]) ||
       !rpe_child(&out->node[3],1u,0x6565C10u,2u,FALSE,&out->node[4]))return FALSE;
#ifdef RPE_PATH_DIAGNOSTICS
    rpe_path_operation=3u;
#endif
    if(!object_name_is(out->node[4].widget,"game_rules_preset"))return FALSE;
#ifdef RPE_PATH_DIAGNOSTICS
    rpe_path_operation=4u;
#endif
    if((out->node[4].flags&0x18u)!=0x18u)return FALSE;
    if(!rpe_child(&out->node[4],0u,0x630FE00u,2u,FALSE,&out->node[5]) ||
       !rpe_child(&out->node[5],1u,0x630FE00u,3u,FALSE,&out->node[6]) ||
       !rpe_child(&out->node[6],0u,0x656DE80u,1u,FALSE,&out->node[7]))return FALSE;
#ifdef RPE_PATH_DIAGNOSTICS
    rpe_path_operation=3u;
#endif
    if(!object_name_is(out->node[7].widget,"preset_name_edit"))return FALSE;
    for(unsigned i=1;i<8u;++i) {
        unsigned parent=i==6u?5u:i==7u?6u:i-1u;
#ifdef RPE_PATH_DIAGNOSTICS
        rpe_path_operation=2u;rpe_path_edge=i;
#endif
#ifdef RPE_MEMBERSHIP_DIAGNOSTICS
        if(!rpe_membership(&out->node[parent],&out->node[i],i))return FALSE;
#else
        if(!mgr_membership(&out->node[parent],out->node[i].widget))return FALSE;
#endif
        for(unsigned j=0;j<i;++j)if(out->node[i].widget==out->node[j].widget)return FALSE;
    }
    uintptr_t editor=out->node[7].widget;rpe_stage=3u;
    if(!read_exact(target_base+0x656DE80u+0x248u,&out->setter,8) || out->setter!=target_base+0x323AFE0u ||
       !read_exact(target_base+0x656DE80u+0x260u,&out->getter,8) || out->getter!=target_base+0x3163500u ||
       !read_exact(target_base+0x656DE80u+0x280u,&out->notify,8) || out->notify!=target_base+0x3163080u ||
       !read_exact(editor+0x3E8u,&out->maximum,4) || out->maximum>4096u ||
       !read_exact(editor+0x408u,&out->validator,8))return FALSE;
    if(out->validator && (!ld_pointer(out->validator) || !read_exact(out->validator,&out->validator_vt,8) ||
       !rpm_in_image(out->validator_vt) || !read_exact(out->validator_vt+8u,&out->validator_check,8) ||
       !rpm_in_image(out->validator_check) || !read_exact(out->validator_vt+0x10u,&out->validator_apply,8) ||
       !rpm_in_image(out->validator_apply)))return FALSE;
    rpe_stage=4u;
    for(unsigned i=0;i<2u;++i) {
        rpe_group=i;
        if(!rpm_vector(editor+(i?0x420u:0x2D0u),RPE_CALLBACK_LIMIT,72u,&out->group[i]) ||
           !rpe_callbacks(editor,i,out))return FALSE;
    }
    rpe_stage=5u;
    for(unsigned i=0;i<8u;++i) {
        MgrNode current={0};
        if(!mgr_node(out->node[i].widget,view->context,&current) || memcmp(&current,&out->node[i],sizeof(current)))return FALSE;
    }
    unsigned char shown=1;
    return read_exact(view->controller+0xE0u,&shown,1) && shown==out->shown;
}
static BOOL rpe_probe(void) {
    RpeSnapshot *snapshot=calloc(2u,sizeof(*snapshot));if(!snapshot)return FALSE;
    MapDocument map={0},after_map={0};MgrView view={0},after_view={0};BOOL okay=FALSE;
    for(unsigned attempt=0;attempt<8u && !okay && probe_reads<3000000u &&
        probe_bytes<96u*1024u*1024u && GetTickCount()-probe_started<15000u;++attempt) {
        ZeroMemory(snapshot,2u*sizeof(*snapshot));rpe_stage=rpe_group=rpe_callback=0u;
        rpm_vector_count=rpm_vector_capacity=INT32_MIN;rpm_vector_header_readable=FALSE;rpm_substage=0u;
        RdsScope *scope=rds_begin();if(!scope)break;BOOL valid=FALSE;
        __try {
            valid=mp_snapshot(&map) && mgr_view_snapshot(&map,&view) && view.state==MGR_CLOSED &&
                rpe_sample(&map,&view,&snapshot[0]) && rpe_sample(&map,&view,&snapshot[1]) &&
                !memcmp(&snapshot[0],&snapshot[1],sizeof(*snapshot)) && mp_snapshot(&after_map) &&
                !memcmp(&map,&after_map,sizeof(map)) && mgr_view_snapshot(&after_map,&after_view);
            view.frame=after_view.frame;valid=valid && !memcmp(&view,&after_view,sizeof(view));
        } __finally {okay=mrr_finish(scope,valid,view.context);}
        printf("RULES_PRESET_EDITOR_SAMPLE version=%u attempt=%u ready=%u rules_state=%u stage=%u group=%u callback=%u expression_substage=%u raw_count=%d raw_capacity=%d raw_header_readable=%u raw_diagnostic_only=%u busy=%u reason=%u index=%u pass=%u final_checks_required=2\n",
            RPE_METADATA_VERSION,attempt,okay,view.state,rpe_stage,rpe_group,rpe_callback,rpm_substage,rpm_vector_count,rpm_vector_capacity,
            rpm_vector_header_readable,!okay,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
#ifdef RPE_PATH_DIAGNOSTICS
        if(!okay && rpe_stage==2u) {
            const RpePathDiagnostic *d=&rpe_path_diagnostic;
            printf("RULES_PRESET_EDITOR_PATH_RAW_DIAGNOSTIC version=%u operation=%u edge=%u last_child_edge=%u slot=%u expected_vt=%x expected_count=%u active=%u child_result=%u parent_header_same=%u slot_same=%u parent_readable=%u parent_vt_rva=%llx parent_flags=%x parent_count=%u parent_capacity=%u first_readable=%u first_vt_rva=%llx first_flags=%x first_count=%u first_capacity=%u first_parent_same=%u first_context_same=%u after_readable=%u after_vt_rva=%llx after_flags=%x after_count=%u after_capacity=%u header_same=%u raw_diagnostic_only=1 surface_permission=0\n",
                RPE_METADATA_VERSION,rpe_path_operation,rpe_path_edge,d->edge,d->slot,d->expected_vt,d->expected_count,d->active,d->result,d->parent_same,d->slot_same,
                d->parent.readable,(unsigned long long)(rpm_in_image(d->parent.vt)?d->parent.vt-target_base:0u),d->parent.flags,d->parent.count,d->parent.capacity,
                d->first.readable,(unsigned long long)(rpm_in_image(d->first.vt)?d->first.vt-target_base:0u),d->first.flags,d->first.count,d->first.capacity,
                d->first.parent==d->expected_parent,
                d->first.context==d->expected_context,d->after.readable,(unsigned long long)(rpm_in_image(d->after.vt)?d->after.vt-target_base:0u),
                d->after.flags,d->after.count,d->after.capacity,!memcmp(&d->first,&d->after,sizeof(d->first)));
#ifdef RPE_MEMBERSHIP_DIAGNOSTICS
            if(rpe_path_operation==2u)
                printf("RULES_PRESET_EDITOR_MEMBERSHIP_RAW_DIAGNOSTIC version=%u edge=%u expected_parent_flags=%x expected_parent_count=%u expected_parent_capacity=%u raw_parent_vt_rva=%llx raw_parent_flags=%x raw_parent_count=%u raw_parent_capacity=%u raw_parent_readable=%u raw_parent_after_flags=%x raw_parent_after_count=%u raw_parent_after_capacity=%u raw_parent_after_readable=%u raw_parent_stable=%u matches=%u mgr_membership_result=%u child_parent_same=%u child_context_same=%u raw_diagnostic_only=1 source_final2=0 surface_permission=0\n",
                    RPE_METADATA_VERSION,d->edge,d->expected_parent_flags,d->expected_parent_count,d->expected_parent_capacity,
                    (unsigned long long)(rpm_in_image(d->parent.vt)?d->parent.vt-target_base:0u),d->parent.flags,d->parent.count,d->parent.capacity,d->parent.readable,
                    d->parent_after.flags,d->parent_after.count,d->parent_after.capacity,d->parent_after.readable,
                    !memcmp(&d->parent,&d->parent_after,sizeof(d->parent)),d->membership_matches,d->result,
                    d->first.parent==d->expected_parent,d->first.context==d->expected_context);
#endif
        }
#endif
        if(!okay)Sleep(25u);
    }
    if(okay) {
        const RpeSnapshot *s=&snapshot[1];
        printf("RULES_PRESET_EDITOR_COMPLETE rules_state=%u shown=%u maximum=%u callbacks_changed=%d callbacks_edited=%d setter_rva=%llx getter_rva=%llx notify_rva=%llx validator_present=%u validator_vt_rva=%llx check_rva=%llx apply_rva=%llx text_values_read=0 private_payloads=0 native_calls=0 source_final2=1 surface_permission=0\n",
            view.state,s->shown,s->maximum,s->group[0].count,s->group[1].count,(unsigned long long)(s->setter-target_base),
            (unsigned long long)(s->getter-target_base),(unsigned long long)(s->notify-target_base),s->validator!=0,
            (unsigned long long)(s->validator?s->validator_vt-target_base:0u),
            (unsigned long long)(s->validator?s->validator_check-target_base:0u),(unsigned long long)(s->validator?s->validator_apply-target_base:0u));
        for(unsigned i=0;i<s->callbacks;++i) {
            const RpeCallback *c=&s->callback[i];const RpmExpression *e=&c->expression;
            printf("RULES_PRESET_EDITOR_CALLBACK i=%u group=%x known=%u vt_rva=%llx dispatch_rva=%llx owner_same=%u expression_read=%u wrapper_rva=%llx type=%u passed=%d kind=%d flag=%u depindex=%d nested=%d args=%d literals=%d deps=%d dep0=%u dep1=%u\n",
                i,c->group?0x420u:0x2D0u,c->recognized,(unsigned long long)(c->vt-target_base),(unsigned long long)(c->dispatch-target_base),
                c->recognized && c->owner==s->node[7].widget,c->recognized,(unsigned long long)(c->recognized?e->wrapper-target_base:0u),
                e->type,e->passed,e->kind,e->flag,e->dependency,e->nested.count,e->args.count,e->literals.count,e->deps.count,e->dep[0],e->dep[1]);
        }
    }
    SecureZeroMemory(snapshot,2u*sizeof(*snapshot));free(snapshot);return okay;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],RPE_METADATA_CLI))return 1;
    char *end=NULL;target_id=(DWORD)strtoul(argv[1],&end,10);if(!target_id || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(!creation || *end)return 1;
    target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) || (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,target_id);
    if(modules==INVALID_HANDLE_VALUE)goto done;MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");CloseHandle(modules);
    if(!matched)goto done;target_base=(uintptr_t)module.modBaseAddr;rpm_image_size=module.modBaseSize;
    if(!exact_game_hash())goto done;
    printf("RULES_PRESET_EDITOR_SCOPE version=%u pid=%lu creation=%llu exact_exe=1 required_rules_state=1 max_nodes=8 max_callbacks=8 max_nested=2 max_ms=15000 max_reads=3000000 input=0 target_writes=0 native_calls=0 text_values_read=0 private_payloads=0 surface_permission=0\n",
        RPE_METADATA_VERSION,(unsigned long)target_id,(unsigned long long)creation);
    result=rpe_probe()?0:2;
done:CloseHandle(target_handle);return result;
}
