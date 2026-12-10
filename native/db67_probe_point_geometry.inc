/* Read-only model of the measured widget position helpers for live probes. */
static float mp_anchor(unsigned bits,float length){
    if(bits==2)return length;if(bits==4)return roundf(length*0.5f);return 0;
}
static BOOL mp_origin(uintptr_t widget,float out[2],float *scale){
    float pos[2],size[2],parent_size[2]={0},s[2];unsigned char mode[2];uintptr_t parent=0;
    if(!s67p_geometry(widget) || !read_exact(widget+0xF0,&parent,8) ||
       !read_exact(widget+0x120,pos,8) || !read_exact(widget+0x130,size,8) ||
       !read_exact(widget+0x118,s,8) || !read_exact(widget+0x151,mode,2) ||
       (parent && !read_exact(parent+0x130,parent_size,8)))return FALSE;
    *scale=s[0];
    for(unsigned i=0;i<2;++i){
        unsigned shift=i*4u,a=(mode[0]>>shift)&7u,b=(mode[1]>>shift)&7u;
        float reference=mp_anchor(a,parent_size[i]);
        float aligned=(pos[i]-reference)+mp_anchor(b,size[i]);
        out[i]=(reference+aligned)-mp_anchor(b,size[i]*s[0]);
        if(!isfinite(out[i]) || fabsf(out[i])>65536)return FALSE;
    }
    return TRUE;
}
static BOOL mp_transform(void *unused,uintptr_t widget,const float in[2],float out[2]){
    (void)unused;float origin[2],scale=0;++mp_transforms;
    if(!mp_origin(widget,origin,&scale))return FALSE;
    out[0]=(in[0]-origin[0])/scale;out[1]=(in[1]-origin[1])/scale;
    return isfinite(out[0]) && isfinite(out[1]);
}
static BOOL mp_screen(const Menu *menu,uintptr_t widget,float out[2]){
    Link links[32];unsigned depth=0;float p[2]={0};
    if(!s67r_geometry_chain(menu,widget,links,&depth))return FALSE;
    for(unsigned i=0;i<depth;++i){
        float origin[2],scale=0;
        if(!mp_origin(links[i].address,origin,&scale))return FALSE;
        for(unsigned axis=0;axis<2;++axis)p[axis]=p[axis]*scale+origin[axis];
    }
    memcpy(out,p,sizeof(p));return TRUE;
}
