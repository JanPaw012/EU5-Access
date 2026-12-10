#ifndef EU5ACCESS_DLC_MODS_CATEGORY_BINDING
#define EU5ACCESS_DLC_MODS_CATEGORY_BINDING
/* Ghidra3542520 ->35563D0 ->353BD10, installed GUI and PID11236:
 * only the public global Vars keys dlcs/local. Preserve the full primary
 * event; no direct variable write and no automatic opening sequence. */
typedef struct DmcCategoryBinding {
    uintptr_t button,manager,single,owner,callback,function,expression,wrapper;
    uintptr_t confirm,before,pending,side,global,anchor,target,arg_wrapper;
    AmBindingVector actions,callbacks,contexts,other[6],nested,args,literals,deps;
    uint32_t descriptor,codes[3],required,arg_type,arg_kind;
    int32_t passed,kind,index;
    unsigned char tag,enabled,flag;
} DmcCategoryBinding;
static BOOL dmc_category_binding_sample(const DmcDocument *d,unsigned group,DmcCategoryBinding *out) {
    DmcCategoryBinding b={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),e=0;
    const unsigned groups[]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!d || !d->loaded || group>1 || !(b.button=d->header[group]) || !ach_vt(b.button,BUTTON_VTABLE_RVA) ||
       !dmc_inside(&d->snapshot,b.button,TRUE) || !read_exact(b.button+0xA00,&b.manager,8) || !ld_pointer(b.manager) ||
       !read_exact(b.manager+0x88,&b.single,8) || !ach_vt(b.single,0x631D9B8u) ||
       !read_exact(b.single+0x10,&b.owner,8) || b.owner!=b.button || !read_exact(b.single+0x18,&b.descriptor,4) || b.descriptor ||
       !read_exact(b.manager+0x10,&b.confirm,8) || b.confirm || !read_exact(b.manager+0x130,&b.before,8) || b.before ||
       !read_exact(b.manager+0x170,&b.pending,8) || b.pending || !am_binding_vector(b.button+0xA08,1,0x270,1,&b.actions))return FALSE;
    for(unsigned i=0;i<6;++i)if(!am_binding_vector(b.button+groups[i],0,72,0,&b.other[i]))return FALSE;
    uintptr_t a=b.actions.array;
    if(!read_exact(a+0x268,&b.tag,1) || b.tag || !read_exact(a+0xD0,&b.enabled,1) ||
       !read_exact(a+0xB4,b.codes,12) || b.codes[0] || b.codes[1] || b.codes[2] ||
       !read_exact(a+0xC0,&b.side,8) || b.side || !read_exact(a+0xC8,&b.global,8) || b.global ||
       !am_binding_vector(a,1,72,1,&b.callbacks) || !am_binding_vector(a+0x20,0,8,0,&b.contexts) ||
       !read_exact(b.callbacks.array+0x40,&b.callback,8) || !ach_vt(b.callback,0x630B4B0u) ||
       !read_exact(base+0x630B4B0u+0x10,&b.function,8) || b.function!=base+0xE75C20u ||
       !read_exact(b.callback+8,&b.owner,8) || b.owner!=b.button || !read_exact(b.callback+0x10,&e,8) || !ld_pointer(e))return FALSE;
    b.expression=e;
    if(!am_binding_vector(e,0,96,0,&b.nested) || !am_binding_vector(e+0x18,1,32,1,&b.args) ||
       !am_binding_vector(e+0xA0,1,48,1,&b.literals) || !am_binding_vector(e+0xB8,0,8,0,&b.deps) ||
       !read_exact(e+0x34,&b.passed,4) || b.passed || !read_exact(e+0x38,&b.kind,4) || b.kind!=3 ||
       !read_exact(e+0x40,&b.wrapper,8) || b.wrapper!=base+0x3542520u ||
       !read_exact(e+0x58,&b.required,4) || b.required!=UINT32_MAX ||
       !read_exact(e+0x5C,&b.flag,1) || b.flag || !read_exact(e+0x64,&b.index,4) || b.index!=-1 ||
       !read_exact(b.args.array,&b.arg_type,4) || b.arg_type || !read_exact(b.args.array+4,&b.arg_kind,4) || b.arg_kind!=1 ||
       !read_exact(b.args.array+8,&b.arg_wrapper,8) || b.arg_wrapper!=base+0x35423C0u || !dmc_literal(e,group?"local":"dlcs"))return FALSE;
    /* The global Vars callback has no target dependency. Its category header
     * must still resolve the exact panel controller on its physical chain. */
    if(!dmc_resolve(&d->snapshot,b.button,d->type,&b.target,&b.anchor) || b.target!=d->snapshot.mods)return FALSE;
    *out=b;return TRUE;
}
static BOOL dmc_category_binding(const DmcDocument *d,unsigned group) {
    DmcCategoryBinding a,b;return dmc_category_binding_sample(d,group,&a) &&
        dmc_category_binding_sample(d,group,&b) && !memcmp(&a,&b,sizeof(a));
}
#endif
