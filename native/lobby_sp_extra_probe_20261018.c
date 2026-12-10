/* One bounded metadata-only sample of the actual SP lobby top-left row.
 * RPM scaffold and production map reader as in tooltip_map_source_probe.c.
 * No PDB lookup, text payload, input, hook, native callback, target write,
 * process suspension, game start or installation. Not an activation proof.
 * Caller verifies the exact session and all four installed own files twice. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define LSP_NODE_LIMIT 32u
#define LSP_CHILD_LIMIT 32u
#define LSP_DEPTH_LIMIT 3u
#define LSP_CALLBACK_LIMIT 8u
#define LSP_ACTION_LIMIT 4u
#define LSP_META_LIMIT 8u
#define LSP_MAX_MS 5000u
#define LSP_MAX_READS 100000u
#define LSP_MAX_BYTES (4u*1024u*1024u)
static HANDLE lsp_process;
static uintptr_t lsp_base;
static DWORD lsp_pid,lsp_started;
static uint64_t lsp_reads,lsp_bytes;
static BOOL lsp_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    if(++lsp_reads>LSP_MAX_READS || bytes>LSP_MAX_BYTES-lsp_bytes ||
       GetTickCount()-lsp_started>=LSP_MAX_MS)return FALSE;
    lsp_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD lsp_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(lsp_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() lsp_process
#define GetCurrentProcessId() lsp_pid
#define GetModuleHandleW(x) ((HMODULE)lsp_base)
#define GetModuleFileNameW(m,p,c) lsp_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(lsp_process,a,b,c)
#define ReadProcessMemory lsp_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory

typedef struct LspArgument {
    uint32_t type,kind;uintptr_t wrapper;
} LspArgument;
typedef struct LspExpression {
    uintptr_t address,wrapper;
    AmBindingVector nested,args,literals,dependencies;
    uint32_t type,dependency_type[LSP_META_LIMIT];
    int32_t passed,kind,dependency;
    unsigned char flag;
    LspArgument argument[LSP_META_LIMIT];
} LspExpression;
typedef struct LspCallback {
    uintptr_t address,callback,vtable,function,owner;
    BOOL recognized;
    LspExpression expression;
} LspCallback;
typedef struct LspCallbacks {
    AmBindingVector vector;
    LspCallback entry[LSP_CALLBACK_LIMIT];
} LspCallbacks;
typedef struct LspAction {
    uintptr_t address,side,global;
    uint32_t codes[3];unsigned char enabled,tag;
    AmBindingVector contexts;
    LspCallbacks callbacks;
} LspAction;
typedef struct LspMode {
    uintptr_t address,vtable,owner;uint32_t descriptor;BOOL recognized;
} LspMode;
typedef struct LspBinding {
    uintptr_t manager,manager_vtable,before,pending;
    BOOL recognized;
    LspMode single,confirm;
    AmBindingVector actions;
    LspAction action[LSP_ACTION_LIMIT];
    LspCallbacks group[6];
} LspBinding;
typedef struct LspRecord {
    uint32_t type;unsigned char tag,supplied;
    BOOL typed_value,equals_lobby,equals_game;
} LspRecord;
typedef struct LspNode {
    uintptr_t address,vtable,parent,context,data,redirect,child[LSP_CHILD_LIMIT];
    AmBindingVector children,records;
    uint32_t flags,alpha[2];unsigned parent_index,slot,depth;
    unsigned char initialized;
    BOOL children_bounded,button;
    LspRecord record[ST_BINDING_RECORDS];
    LspBinding binding;
} LspNode;
typedef struct LspSample {
    MapLayout layout;MpVarsState vars;
    LspNode node[LSP_NODE_LIMIT];
    unsigned count;BOOL limit_reached;
} LspSample;

static BOOL lsp_in_image(uintptr_t value) {
    /* Bound comes from the pinned exact executable's PE SizeOfImage. */
    uint32_t pe_offset=0,size=0;
    return read_exact(lsp_base+0x3Cu,&pe_offset,4) && pe_offset>=0x40u && pe_offset<0x1000u &&
        read_exact(lsp_base+pe_offset+0x50u,&size,4) && size>=0x8000000u && size<=0x10000000u &&
        value>=lsp_base && value-lsp_base<size;
}
static unsigned long long lsp_rva(uintptr_t value) {
    return value>=lsp_base && value-lsp_base<0x10000000u?
        (unsigned long long)(value-lsp_base):0u;
}
static BOOL lsp_expression(uintptr_t at,LspExpression *out) {
    if(!ld_pointer(at) || at>UINTPTR_MAX-0xC8u)return FALSE;
    out->address=at;
    if(!am_binding_vector(at,LSP_META_LIMIT,96,-1,&out->nested) ||
       !am_binding_vector(at+0x18u,LSP_META_LIMIT,32,-1,&out->args) ||
       !am_binding_vector(at+0xA0u,LSP_META_LIMIT,48,-1,&out->literals) ||
       !am_binding_vector(at+0xB8u,LSP_META_LIMIT,8,-1,&out->dependencies) ||
       !read_exact(at+0x34u,&out->passed,4) || !read_exact(at+0x38u,&out->kind,4) ||
       !read_exact(at+0x40u,&out->wrapper,8) || !lsp_in_image(out->wrapper) ||
       !read_exact(at+0x58u,&out->type,4) || !read_exact(at+0x5Cu,&out->flag,1) ||
       !read_exact(at+0x64u,&out->dependency,4))return FALSE;
    for(int32_t i=0;i<out->dependencies.count;++i)
        if(!read_exact(out->dependencies.array+(uintptr_t)i*8u,&out->dependency_type[i],4))return FALSE;
    for(int32_t i=0;i<out->args.count;++i) {
        uintptr_t a=out->args.array+(uintptr_t)i*32u;LspArgument *v=&out->argument[i];
        if(!read_exact(a,&v->type,4) || !read_exact(a+4u,&v->kind,4) ||
           !read_exact(a+8u,&v->wrapper,8) || !lsp_in_image(v->wrapper))return FALSE;
    }
    /* Deliberately no argument value, literal bytes or nested-expression payload. */
    return TRUE;
}
static BOOL lsp_callbacks(uintptr_t at,uintptr_t button,LspCallbacks *out) {
    if(!am_binding_vector(at,LSP_CALLBACK_LIMIT,72,-1,&out->vector))return FALSE;
    for(int32_t i=0;i<out->vector.count;++i) {
        LspCallback *c=&out->entry[i];uintptr_t expression=0;
        c->address=out->vector.array+(uintptr_t)i*72u;
        if(!read_exact(c->address+0x40u,&c->callback,8) || !ld_pointer(c->callback) ||
           c->callback>UINTPTR_MAX-24u || !read_exact(c->callback,&c->vtable,8) ||
           !lsp_in_image(c->vtable) || !read_exact(c->vtable+0x10u,&c->function,8) ||
           !lsp_in_image(c->function))return FALSE;
        c->recognized=(c->vtable==lsp_base+0x630B4B0u && c->function==lsp_base+0xE75C20u) ||
            (c->vtable==lsp_base+0x657D1B0u && c->function==lsp_base+0x329F550u);
        /* Unknown callback classes expose only VT/function metadata. */
        if(c->recognized && (!read_exact(c->callback+8u,&c->owner,8) || c->owner!=button ||
           !read_exact(c->callback+0x10u,&expression,8) || !lsp_expression(expression,&c->expression)))return FALSE;
    }
    return TRUE;
}
static BOOL lsp_mode(uintptr_t at,LspMode *out) {
    out->address=at;if(!at)return TRUE;
    if(!ld_pointer(at) || at>UINTPTR_MAX-0x1Cu || !read_exact(at,&out->vtable,8) ||
       !lsp_in_image(out->vtable))return FALSE;
    out->recognized=out->vtable==lsp_base+0x631D9B8u;
    return !out->recognized || (read_exact(at+0x10u,&out->owner,8) &&
        read_exact(at+0x18u,&out->descriptor,4));
}
static BOOL lsp_binding(uintptr_t button,LspBinding *out) {
    const unsigned offsets[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    if(button>UINTPTR_MAX-0xA20u || !read_exact(button+0xA00u,&out->manager,8))return FALSE;
    if(out->manager) {
        uintptr_t single=0,confirm=0;
        if(!ld_pointer(out->manager) || out->manager>UINTPTR_MAX-0x178u ||
           !read_exact(out->manager,&out->manager_vtable,8) || !lsp_in_image(out->manager_vtable))return FALSE;
        out->recognized=out->manager_vtable==lsp_base+0x62FA988u;
        if(out->recognized && (!read_exact(out->manager+0x88u,&single,8) ||
           !read_exact(out->manager+0x10u,&confirm,8) ||
           !read_exact(out->manager+0x130u,&out->before,8) ||
           !read_exact(out->manager+0x170u,&out->pending,8) ||
           !lsp_mode(single,&out->single) || !lsp_mode(confirm,&out->confirm)))return FALSE;
    }
    for(unsigned i=0;i<6u;++i)if(!lsp_callbacks(button+offsets[i],button,&out->group[i]))return FALSE;
    if(!am_binding_vector(button+0xA08u,LSP_ACTION_LIMIT,0x270,-1,&out->actions))return FALSE;
    for(int32_t i=0;i<out->actions.count;++i) {
        LspAction *a=&out->action[i];a->address=out->actions.array+(uintptr_t)i*0x270u;
        if(!read_exact(a->address+0x268u,&a->tag,1) || !read_exact(a->address+0xD0u,&a->enabled,1) ||
           !read_exact(a->address+0xB4u,a->codes,12) || !read_exact(a->address+0xC0u,&a->side,8) ||
           !read_exact(a->address+0xC8u,&a->global,8) ||
           !am_binding_vector(a->address+0x20u,LSP_META_LIMIT,8,-1,&a->contexts) ||
           !lsp_callbacks(a->address,button,&a->callbacks))return FALSE;
    }
    return TRUE;
}
static BOOL lsp_records(const LspSample *sample,LspNode *out) {
    if(!out->data)return TRUE;
    if(!ld_pointer(out->data) || out->data>UINTPTR_MAX-0x102u ||
       !read_exact(out->data+0x101u,&out->initialized,1) ||
       !read_exact(out->data+0xF8u,&out->redirect,8) ||
       !am_binding_vector(out->data+0x90u,ST_BINDING_RECORDS,64,-1,&out->records))return FALSE;
    for(int32_t i=0;i<out->records.count;++i) {
        uintptr_t at=out->records.array+(uintptr_t)i*64u;LspRecord *r=&out->record[i];
        if(!read_exact(at+0x38u,&r->type,4) || !read_exact(at+0x30u,&r->tag,1) ||
           !read_exact(at+0x3Cu,&r->supplied,1))return FALSE;
        /* Never read the inactive union or another typed model's payload. */
        if(r->tag==1u && r->supplied==1u && (r->type==sample->layout.proof.type || r->type==375u)) {
            uintptr_t value=0;
            if(!read_exact(at,&value,8))return FALSE;
            r->typed_value=TRUE;r->equals_lobby=value==sample->layout.proof.model;
            r->equals_game=value==sample->vars.model;
        }
    }
    return TRUE;
}
static BOOL lsp_node(const LspSample *sample,LspNode *out,uintptr_t expected_parent) {
    uintptr_t at=out->address;uint32_t raw=0;
    if(!ld_pointer(at) || at>UINTPTR_MAX-0x118u || !read_exact(at,&out->vtable,8) ||
       !lsp_in_image(out->vtable) || !read_exact(at+0xF0u,&out->parent,8) || out->parent!=expected_parent ||
       !read_exact(at+0xE0u,&out->context,8) || out->context!=sample->layout.proof.context ||
       !read_exact(at+0xE8u,&out->data,8) || !read_exact(at+0xD8u,&raw,4) ||
       !read_exact(at+0x110u,out->alpha,8) ||
       !am_binding_vector(at+0xF8u,4096u,8,-1,&out->children))return FALSE;
    out->flags=raw&0xFFFFFu;out->children_bounded=(unsigned)out->children.count<=LSP_CHILD_LIMIT;
    if(out->children_bounded && out->children.count &&
       !read_exact(out->children.array,out->child,(SIZE_T)out->children.count*8u))return FALSE;
    for(int32_t i=0;out->children_bounded && i<out->children.count;++i) {
        uintptr_t parent=0;
        if(!ld_pointer(out->child[i]) || out->child[i]>UINTPTR_MAX-0xF8u ||
           !read_exact(out->child[i]+0xF0u,&parent,8) || parent!=at)return FALSE;
        for(int32_t j=0;j<i;++j)if(out->child[j]==out->child[i])return FALSE;
    }
    out->button=out->vtable==lsp_base+BUTTON_VTABLE_RVA;
    return lsp_records(sample,out) && (!out->button || lsp_binding(at,&out->binding));
}
static BOOL lsp_sample(LspSample *sample) {
    MapLayout after={0};MpVarsState vars_after={0};uint32_t multiplayer=UINT32_MAX;
    unsigned char wait=255;uintptr_t view=0;
    if(!mp_controls_sample(&sample->layout) || !mp_vars_sample(&sample->layout.proof,&sample->vars) ||
       sample->vars.type!=375u || !read_exact(lsp_base+0x8393A80u,&multiplayer,4) || multiplayer ||
       !read_exact(sample->vars.model+0x9AAu,&wait,1) || wait ||
       !read_exact(sample->vars.model+0x18u,&view,8) || view!=sample->layout.proof.model)return FALSE;
    sample->count=1u;sample->node[0].address=sample->layout.path[MPP_LEFT_ROW].address;
    sample->node[0].parent_index=UINT32_MAX;sample->node[0].slot=UINT32_MAX;
    for(unsigned i=0;i<sample->count;++i) {
        LspNode *n=&sample->node[i];uintptr_t parent=i?sample->node[n->parent_index].address:
            sample->layout.path[MPP_LEFT].address;
        if(!lsp_node(sample,n,parent))return FALSE;
        if(!n->children_bounded) {sample->limit_reached=TRUE;continue;}
        if(n->depth==LSP_DEPTH_LIMIT) {if(n->children.count)sample->limit_reached=TRUE;continue;}
        for(int32_t slot=0;slot<n->children.count;++slot) {
            if(sample->count==LSP_NODE_LIMIT) {sample->limit_reached=TRUE;break;}
            for(unsigned j=0;j<sample->count;++j)if(sample->node[j].address==n->child[slot])return FALSE;
            LspNode *child=&sample->node[sample->count++];child->address=n->child[slot];
            child->parent_index=i;child->slot=(unsigned)slot;child->depth=n->depth+1u;
        }
    }
    return mp_controls_sample(&after) && !memcmp(&sample->layout,&after,sizeof(after)) &&
        mp_vars_sample(&after.proof,&vars_after) && !memcmp(&sample->vars,&vars_after,sizeof(vars_after));
}
static void lsp_print_callbacks(unsigned node,unsigned group,unsigned action,const LspCallbacks *list) {
    for(int32_t i=0;i<list->vector.count;++i) {
        const LspCallback *c=&list->entry[i];const LspExpression *e=&c->expression;
        printf("LSP_CALLBACK node=%u group=%u action=%u index=%d vt_rva=%llx function_rva=%llx recognized=%u wrapper_rva=%llx type=%u kind=%d passed=%d flag=%u dependency=%d nested=%d args=%d literals=%d dependencies=%d\n",
            node,group,action,i,lsp_rva(c->vtable),lsp_rva(c->function),c->recognized,lsp_rva(e->wrapper),
            e->type,e->kind,e->passed,e->flag,e->dependency,e->nested.count,e->args.count,e->literals.count,e->dependencies.count);
        for(int32_t j=0;j<e->dependencies.count;++j)
            printf("LSP_DEPENDENCY node=%u group=%u action=%u callback=%d index=%d type=%u\n",node,group,action,i,j,e->dependency_type[j]);
        for(int32_t j=0;j<e->args.count;++j)
            printf("LSP_ARGUMENT node=%u group=%u action=%u callback=%d index=%d type=%u kind=%u wrapper_rva=%llx\n",
                node,group,action,i,j,e->argument[j].type,e->argument[j].kind,lsp_rva(e->argument[j].wrapper));
    }
}
static void lsp_print(const LspSample *sample) {
    printf("LSP_GRAPH row_path=%u nodes=%u limit_reached=%u all_sp_controls_proved=0 foreground_proof=0 native_enabled_proof=0\n",MPP_LEFT_ROW,sample->count,sample->limit_reached);
    for(unsigned i=0;i<sample->count;++i) {
        const LspNode *n=&sample->node[i];const LspBinding *b=&n->binding;
        printf("LSP_NODE index=%u parent_index=%u slot=%u depth=%u vt_rva=%llx flags=%x alpha0=%x alpha1=%x children=%d bounded=%u button=%u records=%d data_initialized=%u redirect_is_parent=%u redirect_present=%u\n",
            i,n->parent_index,n->slot,n->depth,lsp_rva(n->vtable),n->flags,n->alpha[0],n->alpha[1],n->children.count,
            n->children_bounded,n->button,n->records.count,n->initialized,n->redirect==n->parent,!!n->redirect);
        for(int32_t j=0;j<n->records.count;++j) {
            const LspRecord *r=&n->record[j];
            printf("LSP_RECORD node=%u index=%d type=%u tag=%u supplied=%u typed_value=%u equals_lobby=%u equals_game=%u\n",
                i,j,r->type,r->tag,r->supplied,r->typed_value,r->equals_lobby,r->equals_game);
        }
        if(!n->button)continue;
        printf("LSP_BINDING node=%u manager_present=%u manager_vt_rva=%llx recognized=%u before_present=%u pending_present=%u actions=%d single_present=%u single_vt_rva=%llx single_owner=%u single_descriptor=%u confirm_present=%u confirm_vt_rva=%llx confirm_owner=%u confirm_descriptor=%u\n",
            i,!!b->manager,lsp_rva(b->manager_vtable),b->recognized,!!b->before,!!b->pending,b->actions.count,
            !!b->single.address,lsp_rva(b->single.vtable),b->single.owner==n->address,b->single.descriptor,
            !!b->confirm.address,lsp_rva(b->confirm.vtable),b->confirm.owner==n->address,b->confirm.descriptor);
        for(unsigned j=0;j<6u;++j) {
            printf("LSP_GROUP node=%u group=%u callbacks=%d\n",i,j,b->group[j].vector.count);
            lsp_print_callbacks(i,j,UINT32_MAX,&b->group[j]);
        }
        for(int32_t j=0;j<b->actions.count;++j) {
            const LspAction *a=&b->action[j];
            printf("LSP_ACTION node=%u index=%d enabled_byte=%u tag=%u code0=%u code1=%u code2=%u side_present=%u global_present=%u contexts=%d callbacks=%d\n",
                i,j,a->enabled,a->tag,a->codes[0],a->codes[1],a->codes[2],!!a->side,!!a->global,a->contexts.count,a->callbacks.vector.count);
            lsp_print_callbacks(i,6u,(unsigned)j,&a->callbacks);
        }
    }
}
int main(int argc,char **argv) {
    char *end=NULL;uint64_t creation=0;int result=2;FILETIME made,ended,kernel,user;
    HANDLE modules=INVALID_HANDLE_VALUE;MODULEENTRY32W module={0};LspSample *sample=NULL;
    if(argc!=3)return 1;
    lsp_pid=(DWORD)strtoul(argv[1],&end,10);if(!lsp_pid || *end)return 1;
    creation=_strtoui64(argv[2],&end,10);if(!creation || *end)return 1;
    /* One explicit known session; no PID reuse, automatic discovery or retry. */
    if(lsp_pid!=38748u || creation!=UINT64_C(134367496735580201))return 1;
    lsp_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,lsp_pid);
    if(!lsp_process)return 2;
    lsp_started=GetTickCount();
    if(!GetProcessTimes(lsp_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,lsp_pid);
    if(modules==INVALID_HANDLE_VALUE)goto done;
    module.dwSize=sizeof(module);
    BOOL matched=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    CloseHandle(modules);modules=INVALID_HANDLE_VALUE;
    if(!matched)goto done;lsp_base=(uintptr_t)module.modBaseAddr;
    if(!exact_game_hash())goto done;
    /* The budget applies to RPM, excluding the already verified file hash. */
    lsp_started=GetTickCount();
    printf("LSP_SCOPE pid=%lu creation=%llu exact_exe=1 max_nodes=%u max_depth=%u max_ms=%u max_reads=%u max_bytes=%u input=0 native_calls=0 start=0 writes=0 symbols=0 private_payloads=0\n",
        (unsigned long)lsp_pid,(unsigned long long)creation,LSP_NODE_LIMIT,LSP_DEPTH_LIMIT,LSP_MAX_MS,LSP_MAX_READS,LSP_MAX_BYTES);
    sample=calloc(1,sizeof(*sample));if(!sample)goto done;
    RdsScope *scope=rds_begin();BOOL provisional=FALSE,valid=FALSE;
    if(!scope)goto done;
    __try {provisional=lsp_sample(sample);} __finally {valid=rds_finish(scope,provisional);}
    printf("LSP_PROOF provisional=%u dependency_checked=%u ranges=%u bytes=%u reason=%u index=%u pass=%u\n",
        provisional,valid,rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(!valid || WaitForSingleObject(lsp_process,0)!=WAIT_TIMEOUT)goto done;
    lsp_print(sample);result=0;
done:
    printf("LSP_END result=%d reads=%llu bytes=%llu elapsed_ms=%lu native_calls=0 private_payloads=0\n",
        result,(unsigned long long)lsp_reads,(unsigned long long)lsp_bytes,(unsigned long)(GetTickCount()-lsp_started));
    if(sample){SecureZeroMemory(sample,sizeof(*sample));free(sample);}
    if(modules!=INVALID_HANDLE_VALUE)CloseHandle(modules);
    CloseHandle(lsp_process);return result;
}
