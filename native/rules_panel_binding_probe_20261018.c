/* Bounded read-only numeric binding shapes of four Rules panel controls.
 * No private editor/preset names, game call, input, process write or PDB. */
#define main rules_panel_legacy_main
#include "tooltip_map_source_probe.c"
#undef main
typedef struct PbpExpression {
    uintptr_t wrapper;AmBindingVector nested,args,literals,deps;
    uint32_t type,dep[2];int32_t passed,kind,index;unsigned char flag;
    uintptr_t child_wrapper;AmBindingVector child_args;uint32_t child_type;
    int32_t child_passed,child_kind,child_argument,child_dependency;unsigned char child_flag;
} PbpExpression;
typedef struct PbpEvent {
    MgrNode button;uintptr_t manager,single;AmBindingVector groups[6],actions,callbacks;
    uintptr_t callback_vt[2],callback_fn[2];PbpExpression expression[2];unsigned count;
} PbpEvent;
static BOOL pbp_button(const MrcRoot *root,unsigned kind,MgrNode *out) {
    MgrNode header={0},holder={0},row={0},group={0},inner={0};
    unsigned slot=kind==0u?0u:kind==1u?1u:2u;
    if(!mrc_child(&root->body[3],0u,0x630FE00u,3u,TRUE,&header) ||
       !mrc_child(&header,slot,0x6315CE8u,1u,TRUE,&holder) ||
       !mrc_child(&holder,0u,TESTER_ROW_VTABLE_RVA,2u,TRUE,&row))return FALSE;
    if(kind==0u)return mrc_child(&row,0u,0x6315CE8u,1u,TRUE,&group) &&
        mrc_child(&group,0u,TESTER_ROW_VTABLE_RVA,3u,TRUE,&inner) &&
        mrc_child(&inner,0u,BUTTON_VTABLE_RVA,3u,TRUE,out);
    return mrc_child(&row,kind==1u || kind==3u?1u:0u,BUTTON_VTABLE_RVA,2u,TRUE,out);
}
static BOOL pbp_expression(uintptr_t at,PbpExpression *out) {
    if(!ld_pointer(at) || !am_binding_vector(at,1u,96u,-1,&out->nested) ||
       !am_binding_vector(at+0x18u,1u,32u,-1,&out->args) ||
       !am_binding_vector(at+0xA0u,0u,48u,0,&out->literals) ||
       !am_binding_vector(at+0xB8u,2u,8u,-1,&out->deps) ||
       !read_exact(at+0x34u,&out->passed,4) || !read_exact(at+0x38u,&out->kind,4) ||
       !read_exact(at+0x40u,&out->wrapper,8) || !read_exact(at+0x58u,&out->type,4) ||
       !read_exact(at+0x5Cu,&out->flag,1) || !read_exact(at+0x64u,&out->index,4))return FALSE;
    for(unsigned i=0;i<(unsigned)out->deps.count;++i)
        if(!read_exact(out->deps.array+(uintptr_t)i*8u,&out->dep[i],4))return FALSE;
    if(out->nested.count) {
        uintptr_t child=out->nested.array;
        if(!am_binding_vector(child,0u,32u,0,&out->child_args) ||
           !read_exact(child+0x1Cu,&out->child_passed,4) || !read_exact(child+0x20u,&out->child_kind,4) ||
           !read_exact(child+0x28u,&out->child_wrapper,8) || !read_exact(child+0x40u,&out->child_type,4) ||
           !read_exact(child+0x44u,&out->child_flag,1) || !read_exact(child+0x48u,&out->child_argument,4) ||
           !read_exact(child+0x4Cu,&out->child_dependency,4))return FALSE;
    }
    return TRUE;
}
static BOOL pbp_event(const MrcRoot *root,unsigned kind,PbpEvent *out) {
    static const unsigned groups[]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    if(!pbp_button(root,kind,&out->button) || !read_exact(out->button.widget+0xA00u,&out->manager,8))return FALSE;
    if(out->manager && (!ld_pointer(out->manager) || !read_exact(out->manager+0x88u,&out->single,8)))return FALSE;
    for(unsigned i=0;i<6u;++i)if(!am_binding_vector(out->button.widget+groups[i],2u,72u,-1,&out->groups[i]))return FALSE;
    if(!am_binding_vector(out->button.widget+0xA08u,1u,0x270u,-1,&out->actions))return FALSE;
    if(kind==0u){out->callbacks=out->groups[5];}
    else if(out->actions.count==1) {
        if(!am_binding_vector(out->actions.array,2u,72u,-1,&out->callbacks))return FALSE;
    } else return FALSE;
    out->count=(unsigned)out->callbacks.count;if(out->count>2u)return FALSE;
    for(unsigned i=0;i<out->count;++i) {
        uintptr_t callback=0,owner=0,expression=0;
        if(!read_exact(out->callbacks.array+(uintptr_t)i*72u+0x40u,&callback,8) || !ld_pointer(callback) ||
           !read_exact(callback,&out->callback_vt[i],8) ||
           !read_exact(out->callback_vt[i]+0x10u,&out->callback_fn[i],8) ||
           !read_exact(callback+8u,&owner,8) || owner!=out->button.widget ||
           !read_exact(callback+0x10u,&expression,8) || !pbp_expression(expression,&out->expression[i]))return FALSE;
    }
    return TRUE;
}
static BOOL pbp_probe(void) {
    static const char *const names[]={"ironman","reset","open_manager","delete_selected"};
    PbpEvent events[4]={0};MrcRoot root={0},after_root={0};MapDocument map={0},after_map={0};
    BOOL okay=FALSE;unsigned attempt=0;
    for(;attempt<8u && !okay;++attempt) {
        SecureZeroMemory(events,sizeof(events));RdsScope *scope=rds_begin();if(!scope)return FALSE;BOOL valid=FALSE;
        __try {
            valid=mp_snapshot(&map) && mrc_root_sample(&map,&root);
            for(unsigned kind=0;valid && kind<4u;++kind)valid=pbp_event(&root,kind,&events[kind]);
            valid=valid && mp_snapshot(&after_map) && !memcmp(&map,&after_map,sizeof(map)) &&
                mrc_root_sample(&after_map,&after_root) && mre_root_current(&root,&after_root);
        } __finally {okay=mrr_finish(scope,valid,root.view.context);}
        printf("RULES_PANEL_BINDING_SAMPLE attempt=%u ready=%u busy=%u ranges=%u reason=%u index=%u pass=%u final_checks_required=2 native_calls=0 private_payloads=0\n",attempt,okay,mgr_view_busy,rds_last.ranges,rds_last.reason,rds_last.index,rds_last.pass);
        if(!okay)Sleep(25u);
    }
    if(okay)for(unsigned kind=0;kind<4u;++kind) {
        PbpEvent *event=&events[kind];
        printf("RULES_PANEL_BINDING kind=%s button_vt_rva=%llx flags=%x children=%u manager=%u single=%u actions=%d onclick=%d callbacks=%u type=%u\n",names[kind],
            (unsigned long long)(event->button.vtable-target_base),event->button.flags,event->button.count,
            event->manager!=0,event->single!=0,event->actions.count,event->groups[5].count,event->count,root.view.type);
        for(unsigned i=0;i<event->count;++i) {
            PbpExpression *e=&event->expression[i];
            printf("RULES_PANEL_CALLBACK kind=%s i=%u vt=%llx dispatch=%llx wrapper=%llx type=%u passed=%d kind_code=%d flag=%u depindex=%d nested=%d args=%d deps=%d dep0=%u dep1=%u\n",names[kind],i,
                (unsigned long long)(event->callback_vt[i]-target_base),(unsigned long long)(event->callback_fn[i]-target_base),
                (unsigned long long)(e->wrapper-target_base),e->type,e->passed,e->kind,e->flag,e->index,e->nested.count,e->args.count,e->deps.count,e->dep[0],e->dep[1]);
            if(e->nested.count)printf("RULES_PANEL_NESTED kind=%s i=%u wrapper=%llx type=%u passed=%d kind_code=%d flag=%u argument=%d depindex=%d args=%d\n",names[kind],i,
                (unsigned long long)(e->child_wrapper-target_base),e->child_type,e->child_passed,e->child_kind,e->child_flag,e->child_argument,e->child_dependency,e->child_args.count);
        }
    }
    SecureZeroMemory(events,sizeof(events));SecureZeroMemory(&root,sizeof(root));SecureZeroMemory(&after_root,sizeof(after_root));
    SecureZeroMemory(&map,sizeof(map));SecureZeroMemory(&after_map,sizeof(after_map));return okay;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--panel-binding"))return 1;
    char *end=NULL;target_id=(DWORD)strtoul(argv[1],&end,10);if(!target_id || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(!creation || *end)return 1;
    target_handle=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,target_id);
    if(!target_handle)return 2;probe_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,target_id);
    if(snapshot==INVALID_HANDLE_VALUE)goto done;MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(snapshot,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(snapshot);if(!matched)goto done;target_base=(uintptr_t)module.modBaseAddr;if(!exact_game_hash())goto done;
    printf("RULES_PANEL_BINDING_SCOPE pid=%lu creation=%llu exact_exe=1 input=0 native_calls=0 target_writes=0 private_payloads=0 foreground_proof=0 max_ms=15000 max_reads=3000000\n",(unsigned long)target_id,(unsigned long long)creation);
    result=pbp_probe()?0:2;
done:CloseHandle(target_handle);return result;
}
