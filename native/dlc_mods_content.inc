#ifndef EU5ACCESS_DLC_MODS_CONTENT
#define EU5ACCESS_DLC_MODS_CONTENT
/* Exact EXE: Ghidra2B8C270 (LocalMod stride140),2B816F0 (DlcEntry
 * CPdxPtr),2B7EA80/2B7D030/2EFED40 (backend playset/checked). PID11236
 * supplies the matching typed rows. No game getters, writes or OCR. */
#define DMC_NODES 2048u
#define DMC_ROWS 128u
#define DMC_TEXT 512u
enum { DMC_SET,DMC_DLC,DMC_MODS,DMC_BUTTONS,DMC_AREAS };
enum { DME_DLC=3,DME_MOD,DME_CREATE,DME_SAVE,DME_NAME,DME_SELECT,DME_APPLY };
static unsigned dmc_diagnostic;
typedef struct DmcRow {
    uintptr_t model,anchor,text,button;
    uint32_t type;
    unsigned order;
    BOOL enabled,checked,selected;
} DmcRow;
typedef struct DmcDocument {
    DlcModsSnapshot snapshot;
    uintptr_t playset,backend,backend_playset,local_array,dlc_array,mod_array;
    uintptr_t header[2],list[2],arrow[2][2],info[3],footer[2];
    uintptr_t dropdown,create_edit,create_button,apply_text;
    uint32_t type,dlc_type,local_type,playset_type;
    int32_t id,local_count,dlc_count,mod_count;
    DmcRow row[2][DMC_ROWS];unsigned rows[2];BOOL expanded[2],loaded;
} DmcDocument;
typedef struct DapState {
    int32_t active;
    unsigned char busy,selected_changed,saved,warned,dirty;
} DapState;
/* Exact CanApply/NeedApply predicate A89A80/2B7ADE0, independently
 * decompiled and checked against instructions. No native getter calls. */
static BOOL dap_state(const DmcDocument *d,DapState *out) {
    DapState a={0},b={0};
    if(!d || !d->backend || !d->playset || d->id<1)return FALSE;
    for(unsigned i=0;i<2;++i) {
        DapState *s=i?&b:&a;
        if(!read_exact(d->snapshot.mods+0x148,&s->busy,1) ||
           !read_exact(d->snapshot.mods+0x149,&s->selected_changed,1) ||
           !read_exact(d->snapshot.mods+0x14A,&s->saved,1) ||
           !read_exact(d->snapshot.mods+0x14C,&s->warned,1) ||
           !read_exact(d->playset+0xA0,&s->dirty,1) ||
           !read_exact(d->backend+0xF0,&s->active,4) || s->active<1 ||
           s->busy>1 || s->selected_changed>1 || s->saved>1 || s->warned>1 || s->dirty>1)return FALSE;
    }
    if(memcmp(&a,&b,sizeof(a)))return FALSE;*out=a;return TRUE;
}
static BOOL dap_can_apply(const DmcDocument *d,const DapState *s) {
    return d && s && !s->busy && (s->selected_changed || s->saved || s->dirty || s->active!=d->id);
}
static BOOL dmc_inside(const DlcModsSnapshot *s,uintptr_t widget,BOOL visible) {
    uintptr_t seen[32]={0},at=widget;unsigned count=0;BOOL found=FALSE;
    if(!s || !widget || (visible && !s->open))return FALSE;
    while(at && count<32) {
        uintptr_t ctx=0,parent=0;uint32_t flags=0;float alpha[2];
        if(!read_exact(at+0xE0,&ctx,8) || ctx!=s->context || !read_exact(at+0xD8,&flags,4) ||
           (visible && ((flags&(8u|16u)) || !read_exact(at+0x110,alpha,8) || alpha[0]!=1 || alpha[1]!=1)) ||
           !read_exact(at+0xF0,&parent,8))return FALSE;
        for(unsigned i=0;i<count;++i)if(seen[i]==at)return FALSE;seen[count++]=at;
        if(parent && !linked_child(parent,at))return FALSE;
        if(at==s->window)found=TRUE;
        if(!parent)return found && at==s->root;
        at=parent;
    }
    return FALSE;
}
static BOOL dmc_closed_focus_member(const DlcModsSnapshot *s,uintptr_t focus) {
    /* Hide retains GUI descendants. This only classifies a stale context
     * focus; it never makes a hidden control visible, enabled or callable. */
    return s && !s->open && s->window_flags==0x26038u && focus && dmc_inside(s,focus,FALSE);
}
static BOOL dmc_raw_record(uintptr_t widget,uint32_t type,uintptr_t *value,BOOL *supplied) {
    uintptr_t data=0;AmBindingVector records={0};unsigned char init=0;unsigned found=0;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);*value=0;*supplied=FALSE;
    if(!read_exact(widget+0xE8,&data,8))return FALSE;if(!data)return TRUE;
    if(!read_exact(data+0x101,&init,1) || init!=1 || !am_binding_vector(data+0x90,32,64,-1,&records))return FALSE;
    for(int32_t i=0;i<records.count;++i) {
        uintptr_t rec=records.array+64u*i,v=0;uint32_t t=0;unsigned char tag=0,final=0;
        if(!read_exact(rec+0x38,&t,4))return FALSE;if(t!=type)continue;
        if(++found!=1 || !read_exact(rec,&v,8) || !read_exact(rec+0x30,&tag,1) ||
           !read_exact(rec+0x3C,&final,1) || final>1)return FALSE;
        if(!final) {if(tag || v)return FALSE;continue;}
        if(type==101u || type==102u) {
            uintptr_t getter=0,representation=rec+8;
            if(tag!=3 || (v&~(uintptr_t)1)!=base+(type==101u?0x75F33A8u:0x75F33E0u) ||
               !read_exact(rec+0x28,&getter,8) || getter!=base+(type==101u?0x2B816F0u:0x2B817D0u))return FALSE;
            if(v&1u)if(!read_exact(representation,&representation,8) || !ld_pointer(representation))return FALSE;
            if(!read_exact(representation,&v,8) || !ld_pointer(v))return FALSE;
        } else if(type==168u) {if(tag || !ld_pointer(v))return FALSE;}
        else {if(tag!=1 || !ld_pointer(v))return FALSE;}
        *value=v;*supplied=TRUE;
    }
    return TRUE;
}
static BOOL dmc_resolve(const DlcModsSnapshot *s,uintptr_t widget,uint32_t type,uintptr_t *value,uintptr_t *anchor) {
    uintptr_t at=widget,seen[32]={0};unsigned depth=0;*value=*anchor=0;
    while(at && depth<32) {
        BOOL supplied=FALSE;uintptr_t v=0,parent=0,data=0,redirect=0;
        for(unsigned i=0;i<depth;++i)if(seen[i]==at)return FALSE;seen[depth++]=at;
        if(!dmc_raw_record(at,type,&v,&supplied))return FALSE;
        if(supplied){*value=v;*anchor=at;return dmc_inside(s,at,TRUE);}
        if(!read_exact(at+0xE8,&data,8) || !read_exact(at+0xF0,&parent,8))return FALSE;
        if(data && (!read_exact(data+0xF8,&redirect,8) || (redirect && redirect!=parent)))return FALSE;
        if(at==s->window)return FALSE;at=parent;
    }
    return FALSE;
}
static BOOL dmc_sources(const DlcModsSnapshot *s,DmcDocument *d) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),array=0,fallback=0,app=0,services=0;int32_t count=0,id=0;unsigned matches=0;
    d->snapshot=*s;
    if(!read_exact(base+0x83B52B4u,&d->type,4) || d->type!=167u ||
       !read_exact(base+0x83555BCu,&d->dlc_type,4) || d->dlc_type!=101u ||
       !read_exact(s->mods+0xFC,&d->id,4) || !read_exact(s->mods+0xF0,&fallback,8) ||
       !ach_vector(s->mods+0xC0,128,0xA8,&array,&count))return FALSE;
    if(fallback && read_exact(fallback+0x68,&id,4) && id==d->id){d->playset=fallback;++matches;}
    for(int32_t i=0;i<count;++i){uintptr_t at=array+0xA8u*i;
        if(!read_exact(at+0x68,&id,4))return FALSE;if(id==d->id){d->playset=at;++matches;}}
    if(matches!=1 || !ach_vector(s->mods+0x70,DMC_ROWS,0x140,&d->local_array,&d->local_count) ||
       !ach_vector(d->playset+0x40,DMC_ROWS,8,&d->dlc_array,&d->dlc_count) ||
       !ach_vector(d->playset+0x28,DMC_ROWS,8,&d->mod_array,&d->mod_count) ||
       !read_exact(base+0x8382498u,&app,8) || !ld_pointer(app) ||
       !read_exact(app+0x198,&services,8) || !ld_pointer(services) ||
       !read_exact(services+0x68,&d->backend,8) || !ld_pointer(d->backend) ||
       !ach_vector(d->backend+0xC0,128,0x70,&array,&count))return FALSE;
    matches=0;
    for(int32_t i=0;i<count;++i){uintptr_t at=array+0x70u*i;
        if(!read_exact(at+0x1C,&id,4))return FALSE;if(id==d->id){d->backend_playset=at;++matches;}}
    d->local_type=168u;d->playset_type=169u;return matches==1;
}
static BOOL dmc_dlc_checked(const DmcDocument *d,uintptr_t entry,BOOL *checked) {
    uintptr_t owner=0,array=0;int32_t id=0,count=0;WCHAR key[256];unsigned matches=0;BOOL value=FALSE;
    if(!read_exact(entry+0x10,&owner,8) || owner!=d->snapshot.mods ||
       !read_exact(entry+0x60,&id,4) || id!=d->id || !ach_plain_text(entry+0x18,key,256) || !*key ||
       !ach_vector(d->backend_playset+0x28,DMC_ROWS,16,&array,&count))return FALSE;
    for(int32_t i=0;i<count;++i){uintptr_t public_key=0;WCHAR other[256];unsigned char flag=0;
        if(!read_exact(array+16u*i,&public_key,8) || !ld_pointer(public_key) || !ach_plain_text(public_key,other,256))return FALSE;
        /*2EFED40 makes a string key and compares it to this backend key. */
        if(!wcscmp(key,other)){if(++matches!=1 || !read_exact(array+16u*i+8,&flag,1) || flag>1)return FALSE;value=flag==1;}}
    *checked=value;return TRUE;
}
static unsigned dmc_action_wrapper(uintptr_t button,uintptr_t *expression) {
    AmBindingVector a={0},callbacks={0};uintptr_t cb=0,wrapper=0,base=(uintptr_t)GetModuleHandleW(NULL);
    *expression=0;
    if(!ach_vt(button,BUTTON_VTABLE_RVA) || !am_binding_vector(button+0xA08,1,0x270,1,&a) ||
       !am_binding_vector(a.array,2,72,-1,&callbacks) || callbacks.count<1 || !read_exact(callbacks.array+0x40,&cb,8) ||
       !ach_vt(cb,0x630B4B0u) || !read_exact(cb+0x10,expression,8) || !ld_pointer(*expression) ||
       !read_exact(*expression+0x40,&wrapper,8) || wrapper<base || wrapper-base>0x6000000u)return 0;
    return (unsigned)(wrapper-base);
}
static BOOL dmc_literal(uintptr_t e,const char *expected) {
    AmBindingVector literals={0};uintptr_t desc=0,at=0;uint32_t index=1;
    if(!am_binding_vector(e+0xA0,1,48,1,&literals) || !read_exact(literals.array,&desc,8) ||
       (desc&~(uintptr_t)1)!=(uintptr_t)GetModuleHandleW(NULL)+0x75C46C8u)return FALSE;
    at=literals.array+8;if(desc&1u)if(!read_exact(at,&at,8) || !ld_pointer(at))return FALSE;
    return ach_pdx_equals(at,expected) && read_exact(literals.array+0x28,&index,4) && !index;
}
static BOOL dmc_model_member(const DmcDocument *d,unsigned category,uintptr_t model) {
    if(category==DMC_MODS) {
        if(model>=d->local_array && (model-d->local_array)%0x140u==0 &&
           (model-d->local_array)/0x140u<(unsigned)d->local_count)return TRUE;
        return FALSE;
    }
    for(int32_t i=0;i<d->dlc_count;++i){uintptr_t member=0;if(!read_exact(d->dlc_array+8u*i,&member,8))return FALSE;if(member==model)return TRUE;}
    return FALSE;
}
static BOOL dmc_mod_selected(const DmcDocument *d,uintptr_t model,BOOL *selected) {
    int32_t local_id=0;unsigned found=0;*selected=FALSE;
    if(!dmc_model_member(d,DMC_MODS,model) || !read_exact(model+0x50,&local_id,4) || local_id<1)return FALSE;
    for(int32_t i=0;i<d->mod_count;++i) {
        uintptr_t member=0;int32_t id=0,playset_id=0;
        if(!read_exact(d->mod_array+8u*i,&member,8) || !ach_vt(member,0x6507EC0u) ||
           !read_exact(member+0x18,&id,4) || !read_exact(member+0x20,&playset_id,4) || playset_id!=d->id)return FALSE;
        if(id==local_id && ++found>1)return FALSE;
    }
    *selected=found==1;return TRUE;
}
static BOOL dmc_selected_member(const DmcDocument *d,uintptr_t model,int32_t *id,unsigned *order) {
    uintptr_t owner=0;int32_t playset=0,position=0;unsigned matches=0;
    if(!ach_vt(model,0x6507EC0u) || !read_exact(model+0x10,&owner,8) || owner!=d->snapshot.mods ||
       !read_exact(model+0x18,id,4) || *id<1 || !read_exact(model+0x20,&playset,4) || playset!=d->id ||
       !read_exact(model+0x1C,&position,4) || position<0 || position>=d->mod_count)return FALSE;
    for(int32_t i=0;i<d->mod_count;++i){uintptr_t member=0;
        if(!read_exact(d->mod_array+8u*i,&member,8))return FALSE;if(member==model)++matches;}
    *order=(unsigned)position+1;return matches==1;
}
static BOOL dmc_mod_id(const DmcDocument *d,const DmcRow *row,int32_t *id) {
    unsigned order=0;
    if(row->type==102)return dmc_selected_member(d,row->model,id,&order);
    return row->type==168 && dmc_model_member(d,DMC_MODS,row->model) && read_exact(row->model+0x50,id,4) && *id>0;
}
static BOOL dmc_selected_text(const DlcModsSnapshot *s,uintptr_t button,uintptr_t *text) {
    uintptr_t parent=0,ch[256];uint32_t count=0;unsigned found=0;*text=0;
    /* The selected card's primary checkbox is a sibling of its Name TEXT.
     * The load-order TEXT belongs to a separate subtree, not this hbox. */
    if(!dmc_inside(s,button,TRUE) || !read_exact(button+0xF0,&parent,8) ||
       !gui_tree_children(parent,ch,&count) || count!=7)return FALSE;
    for(unsigned i=0;i<count;++i)if(ach_vt(ch[i],TEXT_VTABLE_RVA) && dmc_inside(s,ch[i],TRUE)){*text=ch[i];++found;}
    return found==1;
}
static BOOL dmc_row_state(const DmcDocument *d,unsigned group,const DmcRow *row,DmcRow *out) {
    uintptr_t model=0,anchor=0;uint32_t flags=0;*out=*row;
    if(group>1 || !dmc_inside(&d->snapshot,row->text,TRUE) || !ach_vt(row->text,TEXT_VTABLE_RVA) ||
       !dmc_resolve(&d->snapshot,row->text,row->type,&model,&anchor) || model!=row->model || anchor!=row->anchor)return FALSE;
    out->checked=FALSE;out->selected=FALSE;
    if(group && row->type==102) {
        int32_t id=0;uintptr_t text=0,button_model=0,button_anchor=0;
        if(!dmc_selected_member(d,model,&id,&out->order) || !dmc_selected_text(&d->snapshot,row->button,&text) || text!=row->text ||
           !dmc_resolve(&d->snapshot,row->button,102,&button_model,&button_anchor) || button_model!=model || button_anchor!=anchor)return FALSE;
        out->selected=TRUE;
    } else {
        if(row->type!=(group?168u:101u) || !dmc_model_member(d,group?DMC_MODS:DMC_DLC,model))return FALSE;
        if(!group && !dmc_dlc_checked(d,model,&out->checked))return FALSE;
        if(group && (!dmc_mod_selected(d,model,&out->selected) || out->selected))return FALSE;
    }
    out->enabled=read_exact(row->button+0xD8,&flags,4) && !(flags&(2u|8u|16u));return TRUE;
}
static BOOL dmc_mod_rows(DmcDocument *d) {
    unsigned selected=0,available=0,expected=0;
    for(unsigned i=0;i<d->rows[1];++i) {
        int32_t id=0;if(!dmc_mod_id(d,&d->row[1][i],&id))return FALSE;
        if(d->row[1][i].type==102){unsigned order=0;
            if(!dmc_selected_member(d,d->row[1][i].model,&id,&order) || order!=d->row[1][i].order)return FALSE;++selected;
        } else ++available;
        for(unsigned j=0;j<i;++j){int32_t other=0;if(!dmc_mod_id(d,&d->row[1][j],&other) || other==id)return FALSE;}
    }
    for(int32_t i=0;i<d->local_count;++i){BOOL in_set=FALSE;
        if(!dmc_mod_selected(d,d->local_array+0x140u*i,&in_set))return FALSE;if(!in_set)++expected;}
    if(selected!=(unsigned)d->mod_count || available!=expected)return FALSE;
    /* Public load-order field, never BFS order or alphabetic sorting. */
    for(unsigned i=1;i<d->rows[1];++i) {
        DmcRow row=d->row[1][i];unsigned j=i;
        while(j && row.type==102 && (d->row[1][j-1].type!=102 || d->row[1][j-1].order>row.order)) {
            d->row[1][j]=d->row[1][j-1];--j;
        }
        d->row[1][j]=row;
    }
    for(unsigned i=0;i<selected;++i)if(d->row[1][i].order!=i+1)return FALSE;
    return TRUE;
}
static BOOL dmc_category_state(const DmcDocument *d,unsigned group,BOOL *expanded) {
    uint32_t a=0,b=0,f=0;*expanded=FALSE;
    if(group>1 || !dmc_inside(&d->snapshot,d->header[group],TRUE) ||
       !dmc_inside(&d->snapshot,d->list[group],FALSE) ||
       !read_exact(d->arrow[group][0]+0xD8,&a,4) || !read_exact(d->arrow[group][1]+0xD8,&b,4) ||
       !read_exact(d->list[group]+0xD8,&f,4))return FALSE;
    a&=0xFFFFFu;b&=0xFFFFFu;f&=0xFFFFFu;
    if(a==0x4038u && b==0x4020u && f==0x4020u){*expanded=TRUE;return TRUE;}
    return a==0x4020u && b==0x4038u && f==0x4028u;
}
static BOOL dmc_category_locate(DmcDocument *d,unsigned g,uintptr_t button) {
    uintptr_t parent=0,outer=0,siblings[256],ch[256],body=0,icons[256];uint32_t number=0,count=0,bc=0;
    if(g>1 || !dmc_inside(&d->snapshot,button,TRUE) || !read_exact(button+0xF0,&parent,8) ||
       !read_exact(parent+0xF0,&outer,8) || !gui_tree_children(outer,siblings,&number) ||
       !gui_tree_children(button,ch,&count))return FALSE;
    d->header[g]=button;d->list[g]=0;
    for(unsigned i=0;i+1<number;++i)if(siblings[i]==parent) {
        uintptr_t scrollch[256],inside[256];uint32_t sc=0,ic=0;
        if(!gui_tree_children(siblings[i+1],scrollch,&sc) || !sc || !gui_tree_children(scrollch[0],inside,&ic) || !ic)return FALSE;
        d->list[g]=g?scrollch[0]:inside[0];
    }
    if(!d->list[g] || !ach_vt(d->list[g],g?0x630FE00u:0x6582C28u))return FALSE;
    for(unsigned i=0;i<count;++i)if(ach_vt(ch[i],0x630F7E0u)){if(body)return FALSE;body=ch[i];}
    if(!body || !gui_tree_children(body,icons,&bc) || bc!=(g?10u:7u) ||
       !ach_vt(icons[bc-2],0x657F3A8u) || !ach_vt(icons[bc-1],0x657F3A8u))return FALSE;
    d->arrow[g][0]=icons[bc-2];d->arrow[g][1]=icons[bc-1];return TRUE;
}
static BOOL dmc_layout(const Menu *menu,DmcDocument *out) {
    DmcDocument d={0};GuiTreeNode nodes[DMC_NODES];unsigned head=0,tail=1;DlcModsSnapshot again;
    dmc_diagnostic=1;
    if(!dm_snapshot(menu,&d.snapshot) || !d.snapshot.open)return FALSE;
    dmc_diagnostic=2;if(!dmc_sources(&d.snapshot,&d))return FALSE;
    nodes[0]=(GuiTreeNode){d.snapshot.window,0,0};
    while(head<tail) {
        GuiTreeNode n=nodes[head++];uintptr_t ch[256],parent=0,vt=0,e=0;uint32_t count=0;dmc_diagnostic=1000+head-1;
        if(!read_exact(n.address,&vt,8) || !read_exact(n.address+0xF0,&parent,8) ||
           (n.parent && n.parent!=parent) || !gui_tree_children(n.address,ch,&count) ||
           tail+count>DMC_NODES || (count && n.depth>=31))return FALSE;
        BOOL visible=dmc_inside(&d.snapshot,n.address,TRUE);
        if(visible && vt==(uintptr_t)GetModuleHandleW(NULL)+0x656ECF8u && object_name_is(n.address,"playset_dropdown")) {
            if(d.dropdown)return FALSE;d.dropdown=n.address;
        }
        if(visible && vt==(uintptr_t)GetModuleHandleW(NULL)+0x656DE80u && object_name_is(n.address,"create_playset_editbox")) {
            if(d.create_edit)return FALSE;d.create_edit=n.address;
        }
        if(visible && vt==(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA) {
            unsigned wrapper=dmc_action_wrapper(n.address,&e);
            if(wrapper==0x3542520u)for(unsigned g=0;g<2;++g)if(dmc_literal(e,g?"local":"dlcs")) {
                if(d.header[g] || !dmc_category_locate(&d,g,n.address))return FALSE;
            }
            if(wrapper==0x2B7FF40u || wrapper==0x2B7FF00u){unsigned slot=wrapper==0x2B7FF40u?0:1;if(d.footer[slot])return FALSE;d.footer[slot]=n.address;}
            if(wrapper==0x2B7F6A0u){if(d.create_button)return FALSE;d.create_button=n.address;}
            if(wrapper==0x2B80C90u && !count) {
                uintptr_t model=0,anchor=0,text=0;int32_t id=0;unsigned order=0;
                if(!dmc_resolve(&d.snapshot,n.address,102,&model,&anchor) || !dmc_selected_member(&d,model,&id,&order) ||
                   !dmc_selected_text(&d.snapshot,n.address,&text) || d.rows[1]>=DMC_ROWS)return FALSE;
                DmcRow *row=&d.row[1][d.rows[1]++];*row=(DmcRow){.model=model,.anchor=anchor,.text=text,.button=n.address,.type=102};
                if(!dmc_row_state(&d,1,row,row))return FALSE;
            }
        }
        if(visible && vt==(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA) {
            WCHAR public_text[DMC_TEXT];
            /* Card/background TEXT may be intentionally empty; it is not a
             * list entry. Completeness is checked against the typed source. */
            if(!read_text_field(n.address,public_text))continue;
            if(d.footer[1] && owning_button(n.address,(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA)==d.footer[1]) {
                if(d.apply_text)return FALSE;d.apply_text=n.address;
            }
            uintptr_t model=0,anchor=0;
            for(unsigned g=0;g<2;++g)if(dmc_resolve(&d.snapshot,n.address,g?d.local_type:d.dlc_type,&model,&anchor)) {
                if(!dmc_model_member(&d,g?DMC_MODS:DMC_DLC,model) || d.rows[g]>=DMC_ROWS)return FALSE;
                for(unsigned i=0;i<d.rows[g];++i)if(d.row[g][i].model==model)return FALSE;
                DmcRow *r=&d.row[g][d.rows[g]++];r->model=model;r->anchor=anchor;r->text=n.address;r->type=g?d.local_type:d.dlc_type;
                uintptr_t p=parent;for(unsigned i=0;p && i<16 && p!=anchor;++i){uintptr_t ex=0;unsigned w=dmc_action_wrapper(p,&ex);
                    if((!g && w==0x2B81620u) || (g && w==0x2B80C70u)){r->button=p;break;}if(!read_exact(p+0xF0,&p,8))return FALSE;}
                if(!r->button || !dmc_row_state(&d,g,r,r))return FALSE;
            }
            if(dmc_resolve(&d.snapshot,n.address,d.playset_type,&model,&anchor) && model==d.playset) {
                /* Name, active caption and public counts of dropdown item;
                 * exclude rename button captions and category headers. */
                WCHAR text[DMC_TEXT];if(!read_text_field(n.address,text))continue;
                if(!*text)continue;if(!ng_plain_rich_text(text,DMC_TEXT))return FALSE;
                unsigned slot=wcsstr(text,L"Mody:") || wcsstr(text,L"Mods:")?2u:
                    (!wcscmp(text,L"(Aktywny)") || !wcscmp(text,L"(Active)"))?1u:0u;
                if(!d.info[slot])d.info[slot]=n.address;
            }
        }
        for(unsigned i=0;i<count;++i){for(unsigned j=0;j<tail;++j)if(nodes[j].address==ch[i])return FALSE;
            nodes[tail++]=(GuiTreeNode){ch[i],n.address,n.depth+1};}
    }
    dmc_diagnostic=3;if(!d.header[0] || !d.header[1] || !d.footer[0] || !d.footer[1] || !d.info[0] || !d.info[2] ||
       !d.dropdown || !d.create_edit || !d.create_button || !d.apply_text)return FALSE;
    dmc_diagnostic=4;
    for(unsigned g=0;g<2;++g) {
        dmc_diagnostic=40+g;
        if(!dmc_category_state(&d,g,&d.expanded[g]))return FALSE;
        if(d.expanded[g] && (g?!dmc_mod_rows(&d):d.rows[g]!=(unsigned)d.dlc_count)) {
            dmc_diagnostic=50000+10000*g+100*d.rows[g]+(unsigned)(g?d.local_count:d.dlc_count);return FALSE;
        }
    }
    dmc_diagnostic=5;if(!dm_snapshot(menu,&again) || memcmp(&again,&d.snapshot,sizeof(again)))return FALSE;
    DmcDocument sources={0};if(!dmc_sources(&again,&sources) || sources.playset!=d.playset || sources.id!=d.id ||
       sources.local_array!=d.local_array || sources.local_count!=d.local_count || sources.dlc_array!=d.dlc_array ||
       sources.dlc_count!=d.dlc_count || sources.mod_array!=d.mod_array || sources.mod_count!=d.mod_count ||
       sources.backend_playset!=d.backend_playset)return FALSE;
    dmc_diagnostic=0;d.loaded=TRUE;*out=d;return TRUE;
}
static BOOL dmc_current(const Menu *menu,const DmcDocument *d) {
    DlcModsSnapshot s;DmcDocument current={0};
    BOOL valid=d && d->loaded && dm_snapshot(menu,&s) && !memcmp(&s,&d->snapshot,sizeof(s)) && dmc_sources(&s,&current) &&
        current.id==d->id && current.playset==d->playset && current.backend_playset==d->backend_playset &&
        current.local_array==d->local_array && current.local_count==d->local_count && current.dlc_array==d->dlc_array &&
        current.dlc_count==d->dlc_count && current.mod_array==d->mod_array && current.mod_count==d->mod_count;
    if(!valid)return FALSE;
    for(unsigned i=0;i<d->rows[1];++i) {
        const DmcRow *row=&d->row[1][i];int32_t id=0;unsigned order=0;BOOL selected=FALSE;
        if(row->type==102){if(!dmc_selected_member(&current,row->model,&id,&order) || order!=row->order)return FALSE;}
        else if(!dmc_mod_selected(&current,row->model,&selected) || selected)return FALSE;
    }
    return TRUE;
}
static unsigned dmc_count(const DmcDocument *d,unsigned area) {
    if(!d || !d->loaded || area>=DMC_AREAS)return 0;
    if(area==DMC_SET)return (d->info[1]?3:2)+2;
    if(area==DMC_BUTTONS)return 3;
    unsigned g=area==DMC_DLC?0:1;return 1+(d->expanded[g]?d->rows[g]+(g?2:0):0);
}
static BOOL dmc_row_index(const DmcDocument *d,unsigned area,unsigned position,unsigned *row) {
    if(!position || position>=dmc_count(d,area) || (area!=DMC_DLC && area!=DMC_MODS))return FALSE;
    if(area==DMC_DLC){*row=position-1;return TRUE;}
    unsigned selected=(unsigned)d->mod_count;
    if(position==1 || position==selected+2)return FALSE;
    *row=position<selected+2?position-2:position-3;return *row<d->rows[1];
}
static unsigned dmc_row_position(const DmcDocument *d,unsigned area,unsigned row) {
    return area==DMC_MODS?row+((row<(unsigned)d->mod_count)?2:3):row+1;
}
static const WCHAR *dmc_area_name(unsigned area) {
    return area==DMC_SET?L"Zestaw":area==DMC_DLC?L"DLC":area==DMC_MODS?L"Mody":L"Przyciski panelu";
}
static BOOL dmc_format(const DmcDocument *d,unsigned area,unsigned index,WCHAR *out,unsigned capacity) {
    WCHAR text[DMC_TEXT]={0};if(index>=dmc_count(d,area))return FALSE;
    if(area==DMC_SET) {
        unsigned information=d->info[1]?3:2;
        if(index==information) {
            _snwprintf(out,capacity,L"Nazwa nowego zestawu. Pole edycji. Enter otwiera edytor; zapis pola nie tworzy zestawu.");
            out[capacity-1]=0;return TRUE;
        }
        if(index==information+1) {
            uint32_t flags=0;if(!dmc_inside(&d->snapshot,d->create_button,TRUE) || !read_exact(d->create_button+0xD8,&flags,4))return FALSE;
            _snwprintf(out,capacity,L"Utwórz zestaw. %ls. Enter tworzy nowy zestaw z wpisaną nazwą.",flags&2u?L"Przycisk nieaktywny":L"Przycisk");
            out[capacity-1]=0;return TRUE;
        }
        unsigned slot=index;if(!d->info[1] && index==1)slot=2;
        if(!dmc_inside(&d->snapshot,d->info[slot],TRUE) || !read_text_field(d->info[slot],text) || !ng_plain_rich_text(text,DMC_TEXT))return FALSE;
        _snwprintf(out,capacity,slot==0?L"Zestaw: %ls. Lista wyboru. Enter wybiera zestaw.":L"%ls",text);
    } else if(area==DMC_BUTTONS) {
        uint32_t flags=0;if(index<2 && !read_exact(d->footer[index]+0xD8,&flags,4))return FALSE;
        if(index==2)_snwprintf(out,capacity,L"Zamknij panel Mody i DLC. Przycisk. Enter lub Escape wraca do menu.");
        else if(!index)_snwprintf(out,capacity,L"Zapisz zestawy. %ls. Enter zapisuje zmiany; nie uruchamia Zastosuj.",flags&2u?L"Przycisk nieaktywny":L"Przycisk");
        else {
            DapState state;
            if(!dap_state(d,&state) || !dmc_inside(&d->snapshot,d->apply_text,TRUE) ||
               !read_text_field(d->apply_text,text) || !ng_plain_rich_text(text,DMC_TEXT))return FALSE;
            _snwprintf(out,capacity,L"%ls. %ls. %ls",text,(flags&2u) || !dap_can_apply(d,&state)?L"Przycisk nieaktywny":L"Przycisk",
                state.busy?L"Gra przygotowuje zasoby. Nie ponawiaj akcji.":L"Enter prosi o potwierdzenie zastosowania zestawu i przeładowania zasobów.");
        }
    } else {
        unsigned g=area==DMC_DLC?0:1;
        if(!index) {
            BOOL expanded=FALSE;if(!dmc_category_state(d,g,&expanded) || expanded!=d->expanded[g])return FALSE;
            _snwprintf(out,capacity,L"%ls: %u. %ls. Enter lub Prawa rozwija; Lewa zwija.",g?L"Mody":L"DLC",g?(unsigned)d->local_count:(unsigned)d->dlc_count,expanded?L"Rozwinięte":L"Zwinięte");
        } else if(g && (index==1 || index==(unsigned)d->mod_count+2)) {
            unsigned number=index==1?(unsigned)d->mod_count:d->rows[1]-(unsigned)d->mod_count;
            _snwprintf(out,capacity,index==1?L"Wybrane mody: %u. Lista w kolejności wczytywania.":L"Dostępne mody: %u. Lista poza zestawem.",number);
        } else {
            unsigned ri=0;DmcRow r;if(!dmc_row_index(d,area,index,&ri) || !dmc_row_state(d,g,&d->row[g][ri],&r) ||
               !read_text_field(r.text,text) || !ng_plain_rich_text(text,DMC_TEXT))return FALSE;
            if(g && r.selected)_snwprintf(out,capacity,L"%ls. Kolejność wczytywania: %u z %u. %ls.",text,r.order,(unsigned)d->mod_count,
                r.enabled?L"Opcja. Enter lub Spacja usuwa z zestawu":L"Opcja nieaktywna");
            else _snwprintf(out,capacity,L"%ls. %ls. %ls.",text,g?L"Poza zestawem":(r.checked?L"Włączone":L"Wyłączone"),
                r.enabled?(g?L"Opcja. Enter lub Spacja dodaje do zestawu":L"Opcja. Enter lub Spacja przełącza"):L"Opcja nieaktywna");
        }
    }
    out[capacity-1]=0;return TRUE;
}
#endif
