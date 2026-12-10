/* Bounded RPM-only metadata of the CLOSED preset window. No TEXT values,
 * editor buffers, native calls, input, hooks, target writes or PDB reads. */
#define main rules_preset_metadata_legacy_main
#include "tooltip_map_source_probe.c"
#undef main
#define RPM_NODE_LIMIT 128u
#define RPM_DEPTH_LIMIT 12u
#define RPM_CALLBACK_LIMIT 3u
static DWORD rpm_image_size;
typedef struct RpmNested {
    AmBindingVector args;uintptr_t wrapper;uint32_t type;
    int32_t passed,kind,argument,dependency;unsigned char flag;
} RpmNested;
typedef struct RpmExpression {
    AmBindingVector nested,args,literals,deps;uintptr_t wrapper;uint32_t type,dep[2];
    int32_t passed,kind,dependency;unsigned char flag;RpmNested child[2];
} RpmExpression;
typedef struct RpmCallback {uintptr_t vtable,function;unsigned group;BOOL recognized;RpmExpression expression;} RpmCallback;
typedef struct RpmNode {
    MgrNode node;unsigned parent,slot,depth,groups[6],actions,callbacks;BOOL edit;
    uintptr_t setter,getter;RpmCallback callback[RPM_CALLBACK_LIMIT];
} RpmNode;
typedef struct RpmSnapshot {
    RpmNode node[RPM_NODE_LIMIT];unsigned count,edits;unsigned char shown;
    uintptr_t backend_vtable[2],backend_dispatch[2];BOOL backend_present[2];
} RpmSnapshot;
static unsigned rpm_stage;
static unsigned rpm_substage,rpm_failing_node,rpm_failing_group,rpm_failing_callback,rpm_vector_limit;
static int32_t rpm_vector_count,rpm_vector_capacity;
static BOOL rpm_vector_header_readable;
static BOOL rpm_in_image(uintptr_t at) {return at>=target_base && at-target_base<rpm_image_size;}
static BOOL rpm_vector(uintptr_t at,unsigned limit,unsigned stride,AmBindingVector *out) {
    /* Failure output from the checked reader is not evidence of the live
     * header. Preserve only its raw numeric metadata before the guarded
     * reader can clear/refuse its output; never follow an oversized array. */
    rpm_vector_limit=limit;rpm_vector_count=rpm_vector_capacity=INT32_MIN;
    rpm_vector_header_readable=ld_pointer(at) && at<=UINTPTR_MAX-16u &&
        read_exact(at+8u,&rpm_vector_capacity,4) && read_exact(at+12u,&rpm_vector_count,4);
    return rpm_vector_header_readable && am_binding_vector(at,limit,stride,-1,out);
}
static BOOL rpm_expression(uintptr_t at,RpmExpression *out) {
    rpm_substage=20u;if(!ld_pointer(at) || !rpm_vector(at,2u,96u,&out->nested))return FALSE;
    rpm_substage=21u;if(!rpm_vector(at+0x18u,2u,32u,&out->args))return FALSE;
    rpm_substage=22u;if(!rpm_vector(at+0xA0u,2u,48u,&out->literals))return FALSE;
    rpm_substage=23u;if(!rpm_vector(at+0xB8u,2u,8u,&out->deps))return FALSE;
    rpm_substage=24u;
    if(!read_exact(at+0x34u,&out->passed,4) || !read_exact(at+0x38u,&out->kind,4) ||
       !read_exact(at+0x40u,&out->wrapper,8) || !rpm_in_image(out->wrapper) ||
       !read_exact(at+0x58u,&out->type,4) || !read_exact(at+0x5Cu,&out->flag,1) ||
       !read_exact(at+0x64u,&out->dependency,4))return FALSE;
    /* Argument/literal payloads may refer to private names. Only vector
     * shapes and expression/function metadata are read here. */
    rpm_substage=25u;for(unsigned i=0;i<(unsigned)out->deps.count;++i)
        if(!read_exact(out->deps.array+(uintptr_t)i*8u,&out->dep[i],4))return FALSE;
    for(unsigned i=0;i<(unsigned)out->nested.count;++i) {
        uintptr_t child=out->nested.array+(uintptr_t)i*96u;RpmNested *n=&out->child[i];
        rpm_substage=26u;if(!rpm_vector(child,2u,32u,&n->args))return FALSE;
        rpm_substage=27u;
        if(!read_exact(child+0x1Cu,&n->passed,4) || !read_exact(child+0x20u,&n->kind,4) ||
           !read_exact(child+0x28u,&n->wrapper,8) || !rpm_in_image(n->wrapper) ||
           !read_exact(child+0x40u,&n->type,4) || !read_exact(child+0x44u,&n->flag,1) ||
           !read_exact(child+0x48u,&n->argument,4) || !read_exact(child+0x4Cu,&n->dependency,4))return FALSE;
    }
    return TRUE;
}
static BOOL rpm_callbacks(RpmNode *node,unsigned group,const AmBindingVector *list) {
    rpm_failing_group=group;rpm_substage=11u;
    rpm_vector_limit=RPM_CALLBACK_LIMIT;rpm_vector_count=(int32_t)(node->callbacks+(unsigned)list->count);
    if(node->callbacks+(unsigned)list->count>RPM_CALLBACK_LIMIT)return FALSE;
    for(unsigned i=0;i<(unsigned)list->count;++i) {
        rpm_failing_callback=i;rpm_substage=12u;
        uintptr_t callback=0,owner=0,expression=0;RpmCallback *out=&node->callback[node->callbacks++];out->group=group;
        if(!read_exact(list->array+(uintptr_t)i*72u+0x40u,&callback,8) || !ld_pointer(callback) ||
           !read_exact(callback,&out->vtable,8) || !rpm_in_image(out->vtable) ||
           !read_exact(out->vtable+0x10u,&out->function,8) || !rpm_in_image(out->function))return FALSE;
        out->recognized=(out->vtable==target_base+0x630B4B0u && out->function==target_base+0xE75C20u) ||
            (out->vtable==target_base+0x657D1B0u && out->function==target_base+0x329F550u);
        /* An unknown class exposes only its exact VT/dispatch. Do not treat
         * arbitrary closure storage as a known owner/expression layout. */
        if(!out->recognized) {rpm_substage=16u;continue;}
        rpm_substage=13u;
        if(!read_exact(callback+8u,&owner,8) || owner!=node->node.widget ||
           !read_exact(callback+0x10u,&expression,8) || !rpm_expression(expression,&out->expression))return FALSE;
    }
    return TRUE;
}
static BOOL rpm_button(RpmNode *node) {
    static const unsigned offsets[]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    for(unsigned i=0;i<6u;++i) {
        AmBindingVector group={0};
        rpm_substage=10u;rpm_failing_group=i;
        if(!rpm_vector(node->node.widget+offsets[i],RPM_CALLBACK_LIMIT,72u,&group))return FALSE;
        node->groups[i]=(unsigned)group.count;
        if(!rpm_callbacks(node,i,&group))return FALSE;
    }
    AmBindingVector actions={0},callbacks={0};
    rpm_substage=14u;if(!rpm_vector(node->node.widget+0xA08u,1u,0x270u,&actions))return FALSE;
    node->actions=(unsigned)actions.count;
    if(actions.count) {
        rpm_substage=15u;if(!rpm_vector(actions.array,RPM_CALLBACK_LIMIT,72u,&callbacks))return FALSE;
        if(!rpm_callbacks(node,6u,&callbacks))return FALSE;
    }
    return TRUE;
}
static BOOL rpm_walk(RpmSnapshot *out,uintptr_t widget,uintptr_t parent,uintptr_t context,
                     unsigned parent_index,unsigned slot,unsigned depth) {
    rpm_stage=10u;
    if(depth>RPM_DEPTH_LIMIT || out->count==RPM_NODE_LIMIT)return FALSE;
    for(unsigned i=0;i<out->count;++i)if(out->node[i].node.widget==widget)return FALSE;
    unsigned index=out->count++;RpmNode *n=&out->node[index];rpm_failing_node=index;
    if(!mgr_node(widget,context,&n->node) || n->node.parent!=parent || !rpm_in_image(n->node.vtable))return FALSE;
    n->parent=parent_index;n->slot=slot;n->depth=depth;
    /* Object identifier comparison only. Never inspect native edit text. */
    n->edit=object_name_is(widget,"preset_name_edit");
    if(n->edit) {
        rpm_stage=11u;if(++out->edits!=1u || !read_exact(n->node.vtable+0x248u,&n->setter,8) ||
           !read_exact(n->node.vtable+0x260u,&n->getter,8) || !rpm_in_image(n->setter) || !rpm_in_image(n->getter))return FALSE;
    }
    rpm_stage=12u;
    if(n->node.vtable==target_base+BUTTON_VTABLE_RVA && !rpm_button(n))return FALSE;
    for(unsigned child=0;child<n->node.count;++child) {
        uintptr_t at=0;
        if(!read_exact(n->node.children+(uintptr_t)child*8u,&at,8) ||
           !rpm_walk(out,at,widget,context,index,child,depth+1u))return FALSE;
    }
    rpm_failing_node=index;rpm_substage=18u;
    MgrNode again={0};return mgr_node(widget,context,&again) && !memcmp(&again,&n->node,sizeof(again));
}
static BOOL rpm_sample(RpmSnapshot *out,MapDocument *map,MgrView *view,BOOL tree) {
    MgrNode window={0},body[3]={{0}},preset={0};rpm_stage=1u;
    if(!mp_snapshot(map) || !mgr_view_snapshot(map,view) || view->state!=MGR_OPEN ||
       !mgr_node(view->window,view->context,&window))return FALSE;
    rpm_stage=2u;
    if(!mrc_child(&window,0u,0x630FE00u,2u,TRUE,&body[0]) ||
       !mrc_child(&body[0],1u,0x630FE00u,2u,TRUE,&body[1]) ||
       !mrc_child(&body[1],1u,0x6315CE8u,3u,TRUE,&body[2]) ||
       !mrc_child(&body[2],1u,0x6565C10u,2u,FALSE,&preset) ||
       !object_name_is(preset.widget,"game_rules_preset") ||
       !read_exact(view->controller+0xE0u,&out->shown,1) || out->shown ||
       (preset.flags&0x18u)!=0x18u)return FALSE;
    rpm_stage=3u;
    for(unsigned i=0;i<2u;++i) {
        uintptr_t backend=0;
        if(!read_exact(view->controller+(i?0x160u:0x120u),&backend,8))return FALSE;
        out->backend_present[i]=backend!=0;
        if(backend && (!ld_pointer(backend) || !read_exact(backend,&out->backend_vtable[i],8) ||
           !rpm_in_image(out->backend_vtable[i]) ||
           !read_exact(out->backend_vtable[i]+0x10u,&out->backend_dispatch[i],8) ||
           !rpm_in_image(out->backend_dispatch[i])))return FALSE;
    }
    return !tree || (rpm_walk(out,preset.widget,body[2].widget,view->context,UINT32_MAX,1u,0u) && out->edits==1u);
}
/* Independent complete source scope publishes backend metadata even when
 * an unrelated button class/layout later refuses whole-window traversal. */
static BOOL rpm_backend_probe(void) {
    RpmSnapshot *snapshot=calloc(1,sizeof(*snapshot));MapDocument map={0},after_map={0};MgrView view={0},after_view={0};
    if(!snapshot)return FALSE;BOOL okay=FALSE;
    for(unsigned attempt=0;attempt<8u && !okay;++attempt) {
        SecureZeroMemory(snapshot,sizeof(*snapshot));RdsScope *scope=rds_begin();if(!scope)break;
        BOOL valid=FALSE;mgr_view_busy=FALSE;
        __try {
            valid=rpm_sample(snapshot,&map,&view,FALSE) && mp_snapshot(&after_map) && !memcmp(&map,&after_map,sizeof(map)) &&
                mgr_view_snapshot(&after_map,&after_view);
            view.frame=after_view.frame;valid=valid && !memcmp(&view,&after_view,sizeof(view));
        } __finally {okay=mrr_finish(scope,valid,view.context);}
        printf("RULES_PRESET_BACKEND_SAMPLE version=2 attempt=%u ready=%u stage=%u busy=%u reason=%u index=%u pass=%u final_checks_required=2\n",
            attempt,okay,rpm_stage,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass);
        if(!okay)Sleep(25u);
    }
    if(okay)for(unsigned i=0;i<2u;++i)printf("RULES_PRESET_BACKEND version=2 independent_scope=1 dependency_checked=1 slot=%x present=%u vt_rva=%llx dispatch_rva=%llx\n",
        i?0x160u:0x120u,snapshot->backend_present[i],
        (unsigned long long)(snapshot->backend_present[i]?snapshot->backend_vtable[i]-target_base:0),
        (unsigned long long)(snapshot->backend_present[i]?snapshot->backend_dispatch[i]-target_base:0));
    SecureZeroMemory(snapshot,sizeof(*snapshot));free(snapshot);SecureZeroMemory(&map,sizeof(map));SecureZeroMemory(&after_map,sizeof(after_map));
    SecureZeroMemory(&view,sizeof(view));SecureZeroMemory(&after_view,sizeof(after_view));return okay;
}
static BOOL rpm_probe(void) {
    RpmSnapshot *snapshot=calloc(1,sizeof(*snapshot));MapDocument map={0},after_map={0};MgrView view={0},after_view={0};
    if(!snapshot)return FALSE;BOOL okay=FALSE;
    for(unsigned attempt=0;attempt<8u && !okay;++attempt) {
        SecureZeroMemory(snapshot,sizeof(*snapshot));rpm_substage=0u;
        rpm_failing_node=rpm_failing_group=rpm_failing_callback=UINT32_MAX;
        rpm_vector_count=rpm_vector_capacity=0;rpm_vector_limit=0u;rpm_vector_header_readable=FALSE;
        RdsScope *scope=rds_begin();if(!scope)break;
        BOOL valid=FALSE;mgr_view_busy=FALSE;
        __try {
            valid=rpm_sample(snapshot,&map,&view,TRUE) && mp_snapshot(&after_map) && !memcmp(&map,&after_map,sizeof(map)) &&
                mgr_view_snapshot(&after_map,&after_view);
            view.frame=after_view.frame;
            valid=valid && !memcmp(&view,&after_view,sizeof(view));
        } __finally {okay=mrr_finish(scope,valid,view.context);}
        printf("RULES_PRESET_METADATA_SAMPLE version=2 attempt=%u ready=%u stage=%u nodes=%u failing_node=%u failing_group=%u failing_callback=%u substage=%u vector_count=%d vector_capacity=%d vector_limit=%u raw_header_readable=%u busy=%u reason=%u index=%u pass=%u final_checks_required=2 raw_diagnostic_only=%u\n",
            attempt,okay,rpm_stage,snapshot->count,rpm_failing_node,rpm_failing_group,rpm_failing_callback,rpm_substage,
            rpm_vector_count,rpm_vector_capacity,rpm_vector_limit,rpm_vector_header_readable,mgr_view_busy,rds_last.reason,rds_last.index,rds_last.pass,!okay);
        if(!okay)Sleep(25u);
    }
    if(okay) {
        printf("RULES_PRESET_METADATA_COMPLETE nodes=%u edits=%u shown=%u text_values_read=0 private_payloads=0 native_calls=0\n",snapshot->count,snapshot->edits,snapshot->shown);
        for(unsigned i=0;i<2u;++i)printf("RULES_PRESET_BACKEND slot=%x present=%u vt_rva=%llx dispatch_rva=%llx\n",i?0x160u:0x120u,snapshot->backend_present[i],
            (unsigned long long)(snapshot->backend_present[i]?snapshot->backend_vtable[i]-target_base:0),
            (unsigned long long)(snapshot->backend_present[i]?snapshot->backend_dispatch[i]-target_base:0));
        for(unsigned i=0;i<snapshot->count;++i) {
            const RpmNode *n=&snapshot->node[i];
            printf("RULES_PRESET_NODE i=%u parent=%u slot=%u depth=%u vt_rva=%llx flags=%x context_same=1 children=%u preset_edit=%u actions=%u callbacks=%u groups=%u,%u,%u,%u,%u,%u\n",
                i,n->parent,n->slot,n->depth,(unsigned long long)(n->node.vtable-target_base),n->node.flags,n->node.count,n->edit,n->actions,n->callbacks,
                n->groups[0],n->groups[1],n->groups[2],n->groups[3],n->groups[4],n->groups[5]);
            if(n->edit)printf("RULES_PRESET_EDIT_VT i=%u setter_rva=%llx getter_rva=%llx value_read=0\n",i,
                (unsigned long long)(n->setter-target_base),(unsigned long long)(n->getter-target_base));
            for(unsigned cb=0;cb<n->callbacks;++cb) {
                const RpmCallback *c=&n->callback[cb];const RpmExpression *e=&c->expression;
                if(!c->recognized) {
                    printf("RULES_PRESET_CALLBACK_UNKNOWN substage=16 i=%u callback=%u group=%u vt_rva=%llx dispatch_rva=%llx owner_read=0 expression_read=0\n",
                        i,cb,c->group,(unsigned long long)(c->vtable-target_base),(unsigned long long)(c->function-target_base));continue;
                }
                printf("RULES_PRESET_CALLBACK i=%u callback=%u group=%u vt_rva=%llx dispatch_rva=%llx wrapper_rva=%llx type=%u passed=%d kind=%d flag=%u depindex=%d nested=%d args=%d literals=%d deps=%d dep0=%u dep1=%u\n",
                    i,cb,c->group,(unsigned long long)(c->vtable-target_base),(unsigned long long)(c->function-target_base),(unsigned long long)(e->wrapper-target_base),
                    e->type,e->passed,e->kind,e->flag,e->dependency,e->nested.count,e->args.count,e->literals.count,e->deps.count,e->dep[0],e->dep[1]);
                for(unsigned child=0;child<(unsigned)e->nested.count;++child) {
                    const RpmNested *x=&e->child[child];
                    printf("RULES_PRESET_NESTED i=%u callback=%u child=%u wrapper_rva=%llx type=%u passed=%d kind=%d flag=%u argument=%d depindex=%d args=%d\n",
                        i,cb,child,(unsigned long long)(x->wrapper-target_base),x->type,x->passed,x->kind,x->flag,x->argument,x->dependency,x->args.count);
                }
            }
        }
    }
    SecureZeroMemory(snapshot,sizeof(*snapshot));free(snapshot);SecureZeroMemory(&map,sizeof(map));SecureZeroMemory(&after_map,sizeof(after_map));
    SecureZeroMemory(&view,sizeof(view));SecureZeroMemory(&after_view,sizeof(after_view));return okay;
}
#ifndef RPM_METADATA_PROBE_NO_MAIN
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--preset-metadata-v2"))return 1;
    char *end=NULL;target_id=(DWORD)strtoul(argv[1],&end,10);if(!target_id || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(!creation || *end)return 1;
    target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,target_id);
    if(modules==INVALID_HANDLE_VALUE)goto done;MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");CloseHandle(modules);
    if(!matched)goto done;target_base=(uintptr_t)module.modBaseAddr;rpm_image_size=module.modBaseSize;
    if(!exact_game_hash())goto done;
    printf("RULES_PRESET_METADATA_SCOPE version=2 pid=%lu creation=%llu exact_exe=1 max_nodes=128 max_depth=12 max_callbacks=3 max_nested=2 max_ms=15000 max_reads=3000000 input=0 target_writes=0 native_calls=0 text_values_read=0 private_payloads=0 foreground_proof=0\n",
        (unsigned long)target_id,(unsigned long long)creation);
    BOOL backend_ready=rpm_backend_probe(),tree_ready=rpm_probe();result=backend_ready && tree_ready?0:2;
done:CloseHandle(target_handle);return result;
}
#endif
