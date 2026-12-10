/* Read-only DB67 ToggleOpenMods binding candidate. Full native admission,
 * propagation, picker, HWND and outcome are separate and remain disabled.
 * Sources:73C6440 capture,5B8D580/7B13CF0/7B14530/5BB9E10 and live metadata. */
typedef struct S67ModsBinding {
    uintptr_t button,manager,single,statement,expression,record,callable;
    uintptr_t frontend,mods,window,source_widget,source_record;
    uint32_t type,window_flags;unsigned depth,phase;
} S67ModsBinding;
static unsigned s67dm_binding_phase;
static BOOL s67dm_resolve(const Link chain[32],unsigned depth,S67ModsBinding *b){
    for(unsigned n=0;n<depth;++n){uintptr_t data=0,redirect=0;AmBindingVector records={0};unsigned matches=0;
        s67dm_binding_phase=20+n;
        if(!read_exact(chain[n].address+0xE8,&data,8))return FALSE;if(!data)continue;
        if(!s67r_pointer(data) || !am_binding_vector(data+0x90,32,64,-1,&records))return FALSE;
        for(int32_t i=0;i<records.count;++i){uintptr_t record=records.array+(uintptr_t)i*64;uint32_t type=0;unsigned char tag=0;
            if(!read_exact(record+0x38,&type,4))return FALSE;if(type!=b->type)continue;
            if(++matches!=1 || !read_exact(record+0x30,&tag,1) || tag!=1 || !read_exact(record,&b->frontend,8) || !s67r_pointer(b->frontend))return FALSE;
            b->source_widget=chain[n].address;b->source_record=record;
        }
        if(matches)return TRUE;
        if(!read_exact(data+0x110,&redirect,8) || (redirect && redirect!=chain[n].parent))return FALSE;
    }
    return FALSE;
}
static BOOL s67dm_binding_inner(const S67ModsMetadata *m,uintptr_t button,S67ModsBinding *b){
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),vt=0,owner=0,method=0,confirm=0;AmBindingVector actions,callbacks,nested,literals,dependencies;
    int32_t kind=0,index=0,passed=0;unsigned char tag=255,flag=255;Link chain[32];unsigned depth=0;uint32_t dependency=0;
    s67dm_binding_phase=1;b->button=button;
    if(!m || !m->panel || !button || !read_exact(button,&vt,8) || vt!=base+DB67_VT_BUTTON_RVA ||
       !object_name_is(button,"mods_gui_button") || !s67r_chain(button,m->context,m->root,TRUE,chain,&depth))return FALSE;
    BOOL has_panel=FALSE;for(unsigned i=0;i<depth;++i)if(chain[i].address==m->panel)has_panel=TRUE;if(!has_panel)return FALSE;
    s67dm_binding_phase=2;
    if(!read_exact(button+0x9F8,&b->manager,8) || !s67r_pointer(b->manager) || !read_exact(b->manager+0x88,&b->single,8) ||
       !s67r_pointer(b->single) || !read_exact(b->single,&vt,8) || vt!=base+0xCCEE658u ||
       !read_exact(b->single+0x10,&owner,8) || owner!=button || !read_exact(b->manager+0x10,&confirm,8) || confirm ||
       !am_binding_vector(button+0xA00,1,0x270,1,&actions))return FALSE;
    b->record=actions.array;
    if(!read_exact(b->record+0x268,&tag,1) || tag || !am_binding_vector(b->record,1,72,1,&callbacks) ||
       !read_exact(callbacks.array+0x40,&b->callable,8) || !s67r_pointer(b->callable) || !read_exact(b->callable,&vt,8) || vt!=base+0xCCF3F38u ||
       !read_exact(vt+0x10,&method,8) || method!=base+0x73C6440u || !read_exact(b->callable+8,&owner,8) || owner!=button ||
       !read_exact(b->callable+0x10,&b->statement,8) || !s67r_pointer(b->statement) || b->statement>UINTPTR_MAX-0x480u)return FALSE;
    s67dm_binding_phase=3;b->expression=b->statement+0x248;
    if(!read_exact(b->expression+0xD4,&kind,4) || kind!=3 || !read_exact(b->expression+0xD8,&method,8) || method!=base+0x6AE3E60u ||
       !read_exact(b->expression+0xD0,&passed,4) || passed || !read_exact(b->expression+0xF0,&b->type,4) || !b->type || b->type==UINT32_MAX ||
       !read_exact(b->expression+0xF4,&flag,1) || flag || !read_exact(b->expression+0xFC,&index,4) || index ||
       !am_binding_vector(b->statement,0,0x110,0,&nested) || !am_binding_vector(b->statement+0x380,0,48,0,&literals) ||
       !am_binding_vector(b->statement+0x468,1,8,1,&dependencies) || !read_exact(dependencies.array,&dependency,4) || dependency!=b->type)return FALSE;
    if(!s67dm_resolve(chain,depth,b))return FALSE;
    s67dm_binding_phase=40;if(!read_exact(b->frontend,&vt,8) || vt!=base+0xCC722A8u)return FALSE;
    s67dm_binding_phase=41;if(!read_exact(b->frontend+0x28,&owner,8) || owner!=m->panel)return FALSE;
    s67dm_binding_phase=43;if(!read_exact(b->frontend+0x88,&b->mods,8) || !s67r_pointer(b->mods) ||
        !read_exact(b->mods,&vt,8) || vt!=base+0xCF091E8u)return FALSE;
    s67dm_binding_phase=44;if(!read_exact(b->mods+0x28,&b->window,8) || b->window!=m->window ||
        !read_exact(b->window+0xD8,&b->window_flags,4))return FALSE;
    b->window_flags&=0xFFFFFu;if(b->window_flags!=0x26020u && b->window_flags!=0x26038u)return FALSE;
    b->depth=depth;b->phase=0;s67dm_binding_phase=0;return TRUE;
}
static BOOL s67dm_binding(const S67ModsMetadata *m,uintptr_t button,S67ModsBinding *out){
    ZeroMemory(out,sizeof(*out));RdsScope *scope=rds_begin();if(!scope)return FALSE;
    if(!rds_finish(scope,s67dm_binding_inner(m,button,out))){SecureZeroMemory(out,sizeof(*out));return FALSE;}return TRUE;
}
