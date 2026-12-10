#ifndef EU5ACCESS_DLC_MODS_EDIT_BINDING
#define EU5ACCESS_DLC_MODS_EDIT_BINDING
/* Exact EXE, installed GUI, targeted Ghidra and live probes. Only the
 * primary action is admitted; Apply requires its separate guarded route.
 * Rename and delete remain unsupported. */
typedef struct DmeNode {
    uintptr_t wrapper,arg_wrapper;
    AmBindingVector args;
    int32_t passed,kind,argument,dependency;
    uint32_t type,arg_type,arg_kind;
    unsigned char flag;
} DmeNode;
typedef struct DmeExpression {
    uintptr_t address,wrapper;
    AmBindingVector nested,args,literals,deps;
    int32_t passed,kind,index;
    uint32_t type,dep[2],arg_type,arg_kind;
    uintptr_t arg_wrapper;
    unsigned char flag;
    DmeNode node[2];
} DmeExpression;
typedef struct DmeBinding {
    uintptr_t button,manager,single,owner,confirm,before,pending,side,global,callback[2],target,anchor;
    AmBindingVector actions,callbacks,contexts,other[6];
    uint32_t descriptor,codes[3];unsigned char tag,enabled;
    DmeExpression expression[2];
} DmeBinding;
static BOOL dme_node(uintptr_t at,unsigned wrapper,uint32_t type,int kind,unsigned args,
                     unsigned argwrapper,unsigned argument,int dependency,unsigned flag,DmeNode *out) {
    DmeNode n={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!am_binding_vector(at,args,32,(int)args,&n.args) || !read_exact(at+0x1C,&n.passed,4) || n.passed!=(wrapper==0x316BA10u?1:0) ||
       !read_exact(at+0x20,&n.kind,4) || n.kind!=kind || !read_exact(at+0x28,&n.wrapper,8) || n.wrapper!=base+wrapper ||
       !read_exact(at+0x40,&n.type,4) || n.type!=type || !read_exact(at+0x44,&n.flag,1) || n.flag!=flag ||
       !read_exact(at+0x48,&n.argument,4) || n.argument!=(int)argument ||
       !read_exact(at+0x4C,&n.dependency,4) || n.dependency!=dependency)return FALSE;
    if(args && (!read_exact(n.args.array,&n.arg_type,4) || n.arg_type || !read_exact(n.args.array+4,&n.arg_kind,4) || n.arg_kind!=1 ||
                !read_exact(n.args.array+8,&n.arg_wrapper,8) || n.arg_wrapper!=base+argwrapper))return FALSE;
    *out=n;return TRUE;
}
static BOOL dme_expression(uintptr_t e,unsigned wrapper,uint32_t type,int passed,int index,
                            unsigned nested,unsigned args,const uint32_t *deps,unsigned depcount,DmeExpression *out) {
    DmeExpression x={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);x.address=e;
    unsigned literal_count=(wrapper==0x2B7F6A0u || wrapper==0x316B9F0u)?1:0;
    if(!ld_pointer(e) || !am_binding_vector(e,nested,96,(int)nested,&x.nested) ||
       !am_binding_vector(e+0x18,args,32,(int)args,&x.args) || !am_binding_vector(e+0xA0,literal_count,48,(int)literal_count,&x.literals) ||
       !am_binding_vector(e+0xB8,depcount,8,(int)depcount,&x.deps) || depcount>2 ||
       !read_exact(e+0x34,&x.passed,4) || x.passed!=passed || !read_exact(e+0x38,&x.kind,4) || x.kind!=3 ||
       !read_exact(e+0x40,&x.wrapper,8) || x.wrapper!=base+wrapper || !read_exact(e+0x58,&x.type,4) || x.type!=type ||
       !read_exact(e+0x5C,&x.flag,1) || x.flag || !read_exact(e+0x64,&x.index,4) || x.index!=index)return FALSE;
    for(unsigned i=0;i<depcount;++i)if(!read_exact(x.deps.array+8u*i,&x.dep[i],4) || x.dep[i]!=deps[i])return FALSE;
    if(args && (!read_exact(x.args.array,&x.arg_type,4) || x.arg_type || !read_exact(x.args.array+4,&x.arg_kind,4) || x.arg_kind!=1 ||
       !read_exact(x.args.array+8,&x.arg_wrapper,8) || x.arg_wrapper!=base+(wrapper==0x2B80C90u?0x2B81440u:0x2B7F960u)))return FALSE;
    if(wrapper==0x2B80C70u && !dme_node(x.nested.array,0x27572E0u,168,2,0,0,0,0,1,&x.node[0]))return FALSE;
    if(wrapper==0x2B80C90u && !dme_node(x.nested.array,0x1107200u,102,2,0,0,0,0,1,&x.node[0]))return FALSE;
    if(wrapper==0x2B7F6A0u || wrapper==0x316B9F0u) {
        if(!dmc_literal(e,"create_playset_editbox"))return FALSE;
        if(!dme_node(x.nested.array,0x3104300u,38,1,1,0x31041D0u,1,0,0,&x.node[0]))return FALSE;
        if(nested==2 && !dme_node(x.nested.array+96,0x316BA10u,UINT32_MAX,2,0,0,2,-1,1,&x.node[1]))return FALSE;
    }
    *out=x;return TRUE;
}
static BOOL dme_create_pair(const DmcDocument *d) {
    uintptr_t parent=0,other=0,ch[256],function=0;uint32_t n=0;unsigned edits=0,buttons=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!ach_vt(d->create_edit,0x656DE80u) || !object_name_is(d->create_edit,"create_playset_editbox") ||
       !dmc_inside(&d->snapshot,d->create_edit,TRUE) || !read_exact(d->create_edit+0xF0,&parent,8) ||
       !read_exact(d->create_button+0xF0,&other,8) || other!=parent || !gui_tree_children(parent,ch,&n) || n>8 ||
       !read_exact(base+0x656DE80u+0x248,&function,8) || function!=base+0x323AFE0u ||
       !read_exact(base+0x656DE80u+0x260,&function,8) || function!=base+0x3163500u)return FALSE;
    for(unsigned i=0;i<n;++i){if(ch[i]==d->create_edit)++edits;if(ch[i]==d->create_button)++buttons;}
    return edits==1 && buttons==1;
}
static BOOL dme_binding_sample(const DmcDocument *d,unsigned kind,const DmcRow *row,DmeBinding *out) {
    DmeBinding b={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),e=0,function=0;
    const unsigned groups[]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    unsigned cbcount=kind==DME_CREATE?2:1;uint32_t deps[2]={0};unsigned depcount=1,wrapper=0,nested=0,args=0;int index=0,passed=0;
    if(!d || !d->loaded || !out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(kind==DME_DLC){if(!row)return FALSE;b.button=row->button;wrapper=0x2B81620u;deps[0]=101;}
    else if(kind==DME_MOD){if(!row || (row->type!=168 && row->type!=102))return FALSE;b.button=row->button;
        wrapper=row->type==102?0x2B80C90u:0x2B80C70u;deps[0]=row->type;deps[1]=row->type==102?102:167;depcount=2;nested=args=1;index=1;}
    else if(kind==DME_CREATE){b.button=d->create_button;wrapper=0x2B7F6A0u;deps[0]=38;deps[1]=167;depcount=2;nested=2;passed=2;index=1;if(!dme_create_pair(d))return FALSE;}
    else if(kind==DME_SAVE){b.button=d->footer[0];wrapper=0x2B7FF40u;deps[0]=167;}
    else if(kind==DME_APPLY){b.button=d->footer[1];wrapper=0x2B7FF00u;deps[0]=167;}
    else return FALSE;
    if(!ach_vt(b.button,BUTTON_VTABLE_RVA) || !dmc_inside(&d->snapshot,b.button,TRUE) ||
       !read_exact(b.button+0xA00,&b.manager,8) || !ld_pointer(b.manager) ||
       !read_exact(b.manager+0x88,&b.single,8) || !ach_vt(b.single,0x631D9B8u) ||
       !read_exact(b.single+0x10,&b.owner,8) || b.owner!=b.button || !read_exact(b.single+0x18,&b.descriptor,4) || b.descriptor ||
       !read_exact(b.manager+0x10,&b.confirm,8) || b.confirm || !read_exact(b.manager+0x130,&b.before,8) || b.before ||
       !read_exact(b.manager+0x170,&b.pending,8) || b.pending || !am_binding_vector(b.button+0xA08,1,0x270,1,&b.actions))return FALSE;
    for(unsigned i=0;i<6;++i)if(!am_binding_vector(b.button+groups[i],0,72,0,&b.other[i]))return FALSE;
    uintptr_t a=b.actions.array;
    if(!read_exact(a+0x268,&b.tag,1) || b.tag || !read_exact(a+0xD0,&b.enabled,1) ||
       !read_exact(a+0xB4,b.codes,12) || b.codes[0] || b.codes[1] || b.codes[2] ||
       !read_exact(a+0xC0,&b.side,8) || b.side || !read_exact(a+0xC8,&b.global,8) || b.global ||
       !am_binding_vector(a,cbcount,72,(int)cbcount,&b.callbacks) || !am_binding_vector(a+0x20,0,8,0,&b.contexts) ||
       !read_exact(base+0x630B4B0u+0x10,&function,8) || function!=base+0xE75C20u)return FALSE;
    for(unsigned i=0;i<cbcount;++i) {
        if(!read_exact(b.callbacks.array+72u*i+0x40,&b.callback[i],8) || !ach_vt(b.callback[i],0x630B4B0u) ||
           !read_exact(b.callback[i]+8,&b.owner,8) || b.owner!=b.button || !read_exact(b.callback[i]+0x10,&e,8))return FALSE;
        if(!i) {
            if(!dme_expression(e,wrapper,kind==DME_DLC?101:(kind==DME_MOD && row->type==102?102:167),passed,index,nested,args,deps,depcount,&b.expression[i]))return FALSE;
        } else {
            uint32_t clear_dep=38;
            if(!dme_expression(e,0x316B9F0u,UINT32_MAX,1,-1,1,0,&clear_dep,1,&b.expression[i]))return FALSE;
        }
    }
    BOOL entry=kind==DME_MOD && row->type==102;
    if(!dmc_resolve(&d->snapshot,b.button,kind==DME_DLC?101:(entry?102:167),&b.target,&b.anchor) ||
       b.target!=((kind==DME_DLC || entry)?row->model:d->snapshot.mods))return FALSE;
    if(kind==DME_MOD) {
        uintptr_t model=0,anchor=0;int32_t active=0,id=0;unsigned order=0;
        if(!dmc_resolve(&d->snapshot,b.button,row->type,&model,&anchor) || model!=row->model ||
           (entry?!dmc_selected_member(d,model,&id,&order):!dmc_model_member(d,DMC_MODS,model)) ||
           !read_exact(d->backend+0xF0,&active,4) || active!=d->id)return FALSE;
    }
    *out=b;return TRUE;
}
static BOOL dme_binding(const DmcDocument *d,unsigned kind,const DmcRow *row) {
    DmeBinding a,b;return dme_binding_sample(d,kind,row,&a) && dme_binding_sample(d,kind,row,&b) && !memcmp(&a,&b,sizeof(a));
}
/* Only private editor/speech callers may read this value. The getter3163500
 * chooses +3C8/+520 using composition flag54B. Empty text is valid. */
static BOOL dme_name(const DmcDocument *d,WCHAR text[256]) {
    unsigned char composing=0;char utf8[1025]={0},again[1025]={0};unsigned length=0;
    BOOL ok=dme_create_pair(d) && read_exact(d->create_edit+0x54B,&composing,1) && composing<=1 &&
        pdx_read_utf8(d->create_edit+(composing?0x520:0x3C8),utf8,again,1024,&length) &&
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8,-1,text,256)>0;
    SecureZeroMemory(utf8,sizeof(utf8));SecureZeroMemory(again,sizeof(again));return ok;
}
#endif
