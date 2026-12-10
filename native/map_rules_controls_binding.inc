#ifndef EU5ACCESS_MAP_RULES_CONTROLS_BINDING
#define EU5ACCESS_MAP_RULES_CONTROLS_BINDING
enum {MRE_TAB=1,MRE_PREVIOUS,MRE_NEXT,MRE_NAMES};
typedef struct MrbBinding {
    uintptr_t button,manager,single,action_record;
    AmBindingVector group[6],actions,callbacks,contexts;
    MpCallbackBinding callback[2];
    StBindingNode node[ST_BINDING_DEPTH];
    MpExpressionBinding expression;
    MpLiteralBinding literal[2];
    uintptr_t argument_getter;
    uint32_t codes[3],descriptor;
    int32_t iterator[2];
    unsigned kind,target,depth,resolved;
    unsigned char tag,enabled;
} MrbBinding;
static BOOL mrb_callback(uintptr_t at,uintptr_t button,unsigned vt,unsigned dispatcher,
                          unsigned wrapper,uint32_t type,MpCallbackBinding *out) {
    MpCallbackBinding c={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));c.address=at;
    if(!read_exact(at+0x40u,&c.callback,8) || !ld_pointer(c.callback) || !ach_vt(c.callback,vt) ||
       !read_exact(base+vt+0x10u,&c.function,8) || c.function!=base+dispatcher ||
       !read_exact(c.callback+8u,&c.owner,8) || c.owner!=button ||
       !read_exact(c.callback+0x10u,&expression,8) || !mp_expression_binding(expression,wrapper,type,3u,&c.expression))return FALSE;
    *out=c;return TRUE;
}
static BOOL mrb_page_literal(uintptr_t at,unsigned index,unsigned page,MpLiteralBinding *out) {
    static const char *const pages[]={"general_rules","mp_rules","flavour_rules"};
    MpLiteralBinding l={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);char bytes[65]={0},repeat[65]={0};
    unsigned length=0;if(!out || page>=3u || index>1u)return FALSE;
    const char *expected=index?pages[page]:"gamerules_page";ZeroMemory(out,sizeof(*out));l.address=at;
    if(!read_exact(at,&l.descriptor,8) || (l.descriptor&~(uintptr_t)1u)!=base+0x75C46C8u ||
       !read_exact(at+0x28u,&l.argument_index,4) || l.argument_index!=index)return FALSE;
    l.representation=at+8u;
    if((l.descriptor&1u) && (!read_exact(at+8u,&l.representation,8) || !ld_pointer(l.representation)))return FALSE;
    if(!pdx_read_utf8(l.representation,bytes,repeat,64u,&length) || length!=strlen(expected) || strcmp(bytes,expected))return FALSE;
    l.length=length;/* Literal bytes are public compiler constants. */
    memcpy(l.bytes,bytes,length>sizeof(l.bytes)?sizeof(l.bytes):length);
    *out=l;return TRUE;
}
static BOOL mrb_page_expression(uintptr_t at,unsigned page,MrbBinding *out) {
    MpExpressionBinding *e=&out->expression;uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    uint32_t arity=0,type=0;int32_t kind=0;
    e->address=at;
    if(!ld_pointer(at) || !am_binding_vector(at,0u,96,0,&e->nested) ||
       !am_binding_vector(at+0x18u,1u,32,1,&e->args) || !am_binding_vector(at+0xA0u,2u,48,2,&e->literals) ||
       !am_binding_vector(at+0xB8u,0u,8,0,&e->dependencies) ||
       !read_exact(at+0x30u,&arity,4) || arity!=2u || !read_exact(at+0x34u,&e->passed,4) || e->passed ||
       !read_exact(at+0x38u,&e->kind,4) || e->kind!=3 || !read_exact(at+0x40u,&e->wrapper,8) || e->wrapper!=base+0x35424E0u ||
       !read_exact(at+0x58u,&e->type,4) || e->type!=UINT32_MAX || !read_exact(at+0x5Cu,&e->flag,1) || e->flag ||
       !read_exact(at+0x64u,&e->dependency,4) || e->dependency!=-1 ||
       !read_exact(e->args.array,&type,4) || type || !read_exact(e->args.array+4u,&kind,4) || kind!=1 ||
       !read_exact(e->args.array+8u,&out->argument_getter,8) || out->argument_getter!=base+0x35423C0u ||
       !mrb_page_literal(e->literals.array,0u,page,&out->literal[0]) ||
       !mrb_page_literal(e->literals.array+48u,1u,page,&out->literal[1]))return FALSE;
    return TRUE;
}
static BOOL mrb_binding_sample(const MrcRoot *root,const MrcItem *item,unsigned kind,unsigned target,MrbBinding *out) {
    MrbBinding b={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;
    static const unsigned groups[]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));b.kind=kind;b.target=target;
    if(!root || !root->loaded || root->view.state!=MGR_OPEN)return FALSE;
    if(kind==MRE_TAB) {if(target>=3u)return FALSE;b.button=root->tab[target].widget;}
    else if(kind==MRE_PREVIOUS || kind==MRE_NEXT) {
        if(!item || !item->loaded || item->choices.count<2 || item->index>=(unsigned)root->model.count ||
           item->model!=root->model.array+(uintptr_t)item->index*16u)return FALSE;
        b.button=item->path[kind==MRE_PREVIOUS?9u:11u].widget;
    } else return FALSE;
    if(!ach_vt(b.button,BUTTON_VTABLE_RVA) || !read_exact(b.button+0xA00u,&b.manager,8))return FALSE;
    for(unsigned i=0;i<6u;++i) {
        unsigned count=kind!=MRE_TAB && i==5u?2u:0u;
        if(!am_binding_vector(b.button+groups[i],count,72,(int)count,&b.group[i]))return FALSE;
    }
    if(kind==MRE_TAB) {
        uintptr_t confirm=0,before=0,pending=0,owner=0,side=0,global=0;
        if(!ld_pointer(b.manager) || !ach_vt(b.manager,0x62FA988u) ||
           !read_exact(b.manager+0x88u,&b.single,8) || !ld_pointer(b.single) || !ach_vt(b.single,0x631D9B8u) ||
           !read_exact(b.single+0x10u,&owner,8) || owner!=b.button ||
           !read_exact(b.single+0x18u,&b.descriptor,4) || b.descriptor ||
           !read_exact(b.manager+0x10u,&confirm,8) || confirm || !read_exact(b.manager+0x130u,&before,8) || before ||
           !read_exact(b.manager+0x170u,&pending,8) || pending || !am_binding_vector(b.button+0xA08u,1u,0x270,1,&b.actions))return FALSE;
        b.action_record=b.actions.array;
        if(!read_exact(b.action_record+0x268u,&b.tag,1) || b.tag || !read_exact(b.action_record+0xD0u,&b.enabled,1) ||
           !read_exact(b.action_record+0xB4u,b.codes,sizeof(b.codes)) || b.codes[0] || b.codes[1] || b.codes[2] ||
           !read_exact(b.action_record+0xC0u,&side,8) || side || !read_exact(b.action_record+0xC8u,&global,8) || global ||
           !am_binding_vector(b.action_record,1u,72,1,&b.callbacks) || !am_binding_vector(b.action_record+0x20u,0u,8,0,&b.contexts) ||
           !read_exact(b.callbacks.array+0x40u,&b.callback[0].callback,8) || !ach_vt(b.callback[0].callback,0x630B4B0u) ||
           !read_exact(base+0x630B4B0u+0x10u,&b.callback[0].function,8) || b.callback[0].function!=base+0xE75C20u ||
           !read_exact(b.callback[0].callback+8u,&owner,8) || owner!=b.button ||
           !read_exact(b.callback[0].callback+0x10u,&expression,8) || !mrb_page_expression(expression,target,&b))return FALSE;
    } else {
        if(b.manager || !am_binding_vector(b.button+0xA08u,0u,0x270,0,&b.actions) ||
           !read_exact(b.button+0x328u,b.iterator,sizeof(b.iterator)) || b.iterator[0] || b.iterator[1]<0 ||
           b.iterator[1]>b.group[5].capacity ||
           !mrb_callback(b.group[5].array,b.button,0x657D1B0u,0x329F550u,
               kind==MRE_PREVIOUS?0x1E35780u:0x1E35760u,root->rule_type,&b.callback[0]) ||
           !mrb_callback(b.group[5].array+72u,b.button,0x657D1B0u,0x329F550u,0x787610u,UINT32_MAX,&b.callback[1]))return FALSE;
        uintptr_t widget=b.button,child=0;
        while(b.depth<ST_BINDING_DEPTH) {
            StBindingNode *n=&b.node[b.depth++];
            if(!st_binding_node(widget,child,root->rule_type,n) || n->context!=root->view.context ||
               (n->flags&0x1Au) || (n->redirect && n->redirect!=n->parent))return FALSE;
            if(n->supplied) {
                if(b.resolved || n->value!=item->model || widget!=item->path[0].widget ||
                   n->record!=item->record || n->data!=item->data)return FALSE;
                b.resolved=b.depth;break;
            }
            if(!n->parent)return FALSE;child=widget;widget=n->parent;
        }
        if(!b.resolved)return FALSE;
    }
    *out=b;return TRUE;
}
static BOOL mrb_binding(const MrcRoot *root,const MrcItem *item,unsigned kind,unsigned target,MrbBinding *out) {
    MrbBinding first={0},second={0};if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!mrb_binding_sample(root,item,kind,target,&first) || !mrb_binding_sample(root,item,kind,target,&second) ||
       memcmp(&first,&second,sizeof(first)))return FALSE;
    *out=first;return TRUE;
}
#endif
