/* Research only. Outputs callback/class RVAs and bounded states for the
 * known settings controls. No expression is evaluated. */
typedef struct P52SettingsControl {
    unsigned kind,index,vtable,flags,state,manager,callback,wrapper,function,required_type,records;
    unsigned active,model_type,model_owner,entry_type,setting_type,check_slot,check_method,compiled_kind,contexts;
    unsigned count[6];
    unsigned extra_callback,extra_invoke,extra_wrapper;
    unsigned first_callback,first_invoke,first_wrapper;
    unsigned ancestor_type,ancestor_flags,viewport_type,viewport_flags,viewport_method,viewport_owner,viewport_parent;
    unsigned point_stage,point_type,point_method;
    BOOL captured,point_covered;
    BOOL edit_bound,left_bound,right_bound;
    BOOL valid;
} P52SettingsControl;

typedef struct P52SettingsControls {
    P52SettingsControl item[42];
    unsigned count,active_page,tabs_bound;
    unsigned close_preflight,tab_preflight,close_guards,tab_guards;
    unsigned close_material,tab_material,close_contains,tab_contains,close_observer,close_observer_entry;
    unsigned point_stage,point_type,point_method,point_plain;
    BOOL stable,clean_close_bound;
} P52SettingsControls;

#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
static BOOL p52_settings_target_point(const Menu *menu,const S67Target *target,P52SettingsControls *out);
#endif

static unsigned p52_settings_preflight(const S67Target *bound,unsigned *guards,unsigned *material,unsigned *contains,
                                        unsigned *observer,unsigned *observer_entry) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    Db67NativeReadOps ops={NULL,s67p_read};
    Db67NativePreflightTarget target={{.image_base=base,.button=bound->button,.manager=bound->manager,
        .single_model=bound->single,.entry_id=bound->entry_id,.family=DB67_MODE_STATIC_TAG0},bound->context,0};
    Db67NativePreflightMetadata metadata;
    unsigned result=db67_native_preflight_check(&ops,&target,&metadata);
    if(result!=DB67_NATIVE_METADATA_OBSERVED)return result;
    *material=p52_image_rva(metadata.widget.material_vtable);
    *contains=p52_image_rva(metadata.widget.material_method30);
    if(observer && metadata.events.click_observer8d0){
        uintptr_t vt=0,member=0;
        if(read_exact(metadata.events.click_observer8d0,&vt,8) && p52_image_rva(vt) && read_exact(vt+8,&member,8)){
            *observer=p52_image_rva(vt);*observer_entry=p52_image_rva(member);
        }
    }
    *guards=(metadata.widget.material!=0) | (metadata.widget.material_mask_observed==1u?2u:0u) |
        (metadata.widget.material_mask238?4u:0u) | (metadata.widget.cache.excluded?8u:0u) |
        (metadata.before.pointer?16u:0u) | (metadata.pending?32u:0u) | ((metadata.primary_mask&1u)?64u:0u) |
        ((metadata.blocked_masks[0] || metadata.blocked_masks[1])?128u:0u) |
        (metadata.events.click_observer8d0?256u:0u) | (((metadata.state&1u) && !(metadata.state&12u))?512u:0u);
    for(unsigned i=0;i<6;++i)if(metadata.lists[i].vector.count || metadata.lists[i].iterator || metadata.lists[i].end){
        *guards|=1024u;break;
    }
    return result;
}

static BOOL p52_s_vector(uintptr_t field,unsigned limit,uintptr_t *array,unsigned *count) {
    uint32_t capacity=0;
    return read_exact(field,array,8) && read_exact(field+8,&capacity,4) &&
        read_exact(field+12,count,4) && *count<=limit && capacity>=*count && capacity<=4096 &&
        (!*count || s67r_pointer(*array));
}

static BOOL p52_s_record(uintptr_t at,unsigned wanted,uintptr_t *model,unsigned *type) {
    uintptr_t data=0,records=0;
    *model=0;*type=0;
    if(!read_exact(at+0xE8,&data,8))return FALSE;
    if(!data)return TRUE;
    unsigned count=0;
    if(!p52_s_vector(data+0x90,32,&records,&count))return FALSE;
    for(unsigned i=0;i<count;++i){
        uintptr_t row=records+(uintptr_t)i*64u,owner=0;
        uint32_t id=0;unsigned char tag=0;
        if(!read_exact(row+0x38,&id,4))return FALSE;
        if(wanted && wanted!=id)continue;
        if(!read_exact(row+0x30,&tag,1))return FALSE;
        if(tag!=1)continue;
        if(*model || !read_exact(row,&owner,8) || !s67r_pointer(owner))return FALSE;
        *model=owner;*type=id;
    }
    return TRUE;
}

static BOOL p52_s_inherited(uintptr_t at,uintptr_t root,unsigned wanted,uintptr_t *model,unsigned *type) {
    for(unsigned i=0;i<16;++i){
        if(!p52_s_record(at,wanted,model,type))return FALSE;
        if(*model || at==root)return TRUE;
        uintptr_t next=0;
        if(!read_exact(at+0xF0,&next,8) || !s67r_pointer(next) || !linked_child(next,at))return FALSE;
        at=next;
    }
    return FALSE;
}

static BOOL p52_s_value_control(uintptr_t control,P52SettingsControl *out) {
    const unsigned offset=out->kind==6?0x2C8u:0x308u;
    const unsigned model_offset=out->kind==5?0x18u:0x10u;
    uintptr_t records=0,callback=0,vt=0,fn=0,method=0,model=0,record_model=0,pending=0,blocking=0;
    if(!read_exact(control+0xD8,&out->flags,4) ||
       !p52_s_vector(control+offset,16,&records,&out->records))return FALSE;
    if(out->kind==4 && out->records==2){
        /* Identify both callback shapes without evaluating them. */
        uintptr_t second=records+0x48u;
        if(!read_exact(second+0x40,&callback,8) ||
           (callback && (!read_exact(callback,&vt,8) || !p52_image_rva(vt) ||
            !read_exact(vt+0x10,&fn,8) || !read_exact(callback+8,&method,8))))return FALSE;
        out->count[4]=callback==second+8u;
        out->extra_callback=p52_image_rva(vt);out->extra_invoke=p52_image_rva(fn);out->extra_wrapper=p52_image_rva(method);
        uintptr_t first=0,first_vt=0;
        if(!read_exact(records+0x40,&first,8) || !first || !read_exact(first,&first_vt,8) ||
           !read_exact(first_vt+0x10,&fn,8) || !read_exact(first+8,&method,8))return FALSE;
        out->first_callback=p52_image_rva(first_vt);out->first_invoke=p52_image_rva(fn);
        out->first_wrapper=p52_image_rva(method);out->count[5]=first==records+8u;
        if(p52_image_rva(first_vt)!=0xC490118u && out->extra_callback==0xC490118u)records=second;
    }else if(out->records!=1)return TRUE;
    if(!read_exact(records+0x40,&callback,8) || !callback || !read_exact(callback,&vt,8) ||
       !p52_image_rva(vt) || !read_exact(vt+0x10,&fn,8) || !read_exact(callback+8,&method,8))return FALSE;
    out->count[0]=callback==records+8u;
    out->callback=p52_image_rva(vt);out->function=p52_image_rva(fn);out->wrapper=p52_image_rva(method);
    if(out->kind==4 && out->callback!=0xC490118u)return TRUE;
    if(!read_exact(callback+model_offset,&model,8) || !read_exact(records,&record_model,8))return FALSE;
    out->model_owner=s67r_pointer(model) && model==record_model;
    if(!out->model_owner)return TRUE;
    if(!read_exact(model,&vt,8) || !read_exact(model+0xA8,&blocking,8) ||
       !read_exact(model+0x100,&pending,8))return FALSE;
    out->model_type=p52_image_rva(vt);out->setting_type=p52_image_rva(pending);
    out->count[1]=blocking!=0;
    if(out->kind==5){
        uintptr_t descriptor=0;
        uint32_t minimum[2],range[2];
        if(!read_exact(callback+0x20,&descriptor,8) || !s67r_pointer(descriptor) ||
           !read_exact(descriptor,&vt,8) || !read_exact(control+0x330,range,8) ||
           !read_exact(model+0x128,minimum,8))return FALSE;
        out->check_slot=p52_image_rva(vt);
        out->count[3]=range[0]==minimum[0] && range[1]==minimum[1];
    }else if(out->kind==6){
        uintptr_t options=0,viewport=0;
        if(!read_exact(vt+0x80,&method,8) || !p52_s_vector(model+0x158,128,&options,&out->count[3]))return FALSE;
        out->check_slot=p52_image_rva(method);
        if(!read_exact(control+0x318,&viewport,8))return FALSE;
        if(viewport){
            uintptr_t owner=0,own=0,parent=0;
            if(!read_exact(viewport,&vt,8) || !p52_image_rva(vt) || !read_exact(vt+0x58,&method,8) ||
               !read_exact(viewport+0xD8,&out->viewport_flags,4) ||
               !read_exact(viewport+0xE0,&owner,8) || !read_exact(control+0xE0,&own,8) ||
               !read_exact(viewport+0xF0,&parent,8))return FALSE;
            out->viewport_type=p52_image_rva(vt);out->viewport_method=p52_image_rva(method);
            out->viewport_owner=owner==own;out->viewport_parent=parent==control;
        }
    }
    const unsigned visual_offset=out->kind==4?0x930u:out->kind==5?0x32Cu:0x33Cu;
    const size_t value_size=out->kind==4?1u:4u;
    uint32_t applied=0,visual=0;
    if(!read_exact(model+0x108,&applied,value_size) || !read_exact(control+visual_offset,&visual,value_size))return FALSE;
    out->count[2]=applied==visual;
    return TRUE;
}

#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
static void p52_settings_chain_failure(uintptr_t target,P52SettingsControl *sample) {
    for(unsigned depth=0;target && depth<32;++depth){
        uintptr_t vt=0,parent=0;
        uint32_t flags=0;
        float alpha[2];
        if(!read_exact(target,&vt,8) || !read_exact(target+0xD8,&flags,4) ||
           !read_exact(target+0x110,alpha,8) || !read_exact(target+0xF0,&parent,8))return;
        if(!s67r_type(vt) || (flags&(2u|8u|16u)) || alpha[0]!=1.0f || alpha[1]!=1.0f ||
           (parent && !linked_child(parent,target))){
            sample->ancestor_type=p52_image_rva(vt);sample->ancestor_flags=flags;
            return;
        }
        target=parent;
    }
}
#endif

static BOOL p52_s_control(const R52ObservedSurface *scope,uintptr_t control,P52SettingsControl *out) {
    static const unsigned offsets[]={0x468,0x2C8,0x508,0x2E8,0x3C8,0x308};
    uintptr_t vt=0,manager=0,actions=0,callback=0,expression=0,wrapper=0,callback_vt=0,fn=0;
    uintptr_t callbacks=0,candidate=0;
    unsigned n=0,callback_count=0;
    if(!read_exact(control,&vt,8))return FALSE;
    out->vtable=p52_image_rva(vt);
    if(out->kind==4){
        uintptr_t a=0,b=0;
        unsigned char checked=0;
        if(out->vtable!=0xCB9EA98u || !read_exact(vt+0x108,&a,8) || !read_exact(vt+0x110,&b,8) ||
           !read_exact(control+0x930,&checked,1) || checked>1)return FALSE;
        out->check_slot=p52_image_rva(a);out->check_method=p52_image_rva(b);
        out->state=checked;
        return p52_s_value_control(control,out);
    }
    if(out->kind>=5)return p52_s_value_control(control,out);
    unsigned char state=0;
    if(out->vtable!=DB67_VT_BUTTON_RVA || !read_exact(control+0xD8,&out->flags,4) ||
       !read_exact(control+0x8F0,&state,1) || !read_exact(control+0x9F8,&manager,8) ||
       !p52_s_vector(control+0xA00,16,&actions,&n))return FALSE;
    out->flags&=0xFFFFFu;
    out->state=state;
    out->records=n;
    out->manager=manager!=0;
    for(unsigned i=0;i<6;++i){
        if(!p52_s_vector(control+offsets[i],16,&candidate,&out->count[i]))return FALSE;
        if(i==5 && out->count[i]==1)callbacks=candidate;
    }
    if(n==1 && !p52_s_vector(actions,8,&callbacks,&callback_count))return FALSE;
    if((n==1 && callback_count==1) || (!n && out->count[5]==1)){
        uintptr_t inputs=0;
        if(!read_exact(callbacks+0x40,&callback,8) || !s67r_pointer(callback) ||
           !read_exact(callback,&callback_vt,8) || !read_exact(callback_vt+0x10,&fn,8) ||
           !read_exact(callback+0x10,&expression,8) || !s67r_pointer(expression) ||
           !read_exact(expression+0x320,&wrapper,8) || !read_exact(expression+0x31C,&out->compiled_kind,4) ||
           !p52_s_vector(expression+0x468,8,&inputs,&out->contexts) ||
           (out->contexts && !read_exact(inputs,&out->required_type,4)))return FALSE;
        out->callback=p52_image_rva(callback_vt);out->function=p52_image_rva(fn);out->wrapper=p52_image_rva(wrapper);
    }
    uintptr_t model=0,model_vt=0,owner=0;
    if(out->required_type && !p52_s_inherited(control,scope->address,out->required_type,&model,&out->entry_type))return FALSE;
    if(!model && out->kind==1){
        uintptr_t parent=0;
        if(!read_exact(control+0xF0,&parent,8) || !p52_s_record(parent,0,&model,&out->entry_type))return FALSE;
    }
    if(!model && out->kind==2 && !p52_s_record(scope->address,0,&model,&out->entry_type))return FALSE;
    if(model && out->kind<=3){
        if(!read_exact(model,&model_vt,8) || !read_exact(model+(out->kind==1?8:0x28),&owner,8))return FALSE;
        out->model_type=p52_image_rva(model_vt);
        if(out->kind==1 && owner){
            if(!read_exact(owner+0x28,&owner,8))return FALSE;
        }
        out->model_owner=owner==scope->address;
        if(out->kind==1){
            unsigned char active=0;
            if(!read_exact(model+0x40,&active,1))return FALSE;
            out->active=active;
        }
    }
    return TRUE;
}

static BOOL p52_s_add(const R52ObservedSurface *scope,uintptr_t button,unsigned kind,unsigned index,
                      P52SettingsControls *out) {
    if(!button || out->count>=sizeof(out->item)/sizeof(*out->item))return FALSE;
    P52SettingsControl *item=&out->item[out->count++];
    item->kind=kind;item->index=index;
    item->valid=p52_s_control(scope,button,item);
    return TRUE;
}

static void p52_settings_controls(const R52SurfaceSurvey *survey,P52SettingsControls *out) {
    const R52ObservedSurface *scope=r52_overlay_candidate(survey);
    if(r52_content_kind(scope)!=R52_CONTENT_SETTINGS)return;
    RdsScope *proof=rds_begin();if(!proof)return;
    R52ContentList list;
    R52ChromeShape chrome;
    uintptr_t title,tabs[R52_OVERLAY_TABS],buttons[R52_OVERLAY_TABS];
    unsigned count=0;
    BOOL okay=r52_overlay_shape(scope,&chrome) && r52_chrome_sources(&chrome,&title,tabs,buttons,&count) && count==7;
    for(unsigned i=0;okay && i<count;++i){
        okay=p52_s_add(scope,buttons[i],1,i,out);
        if(okay && out->item[out->count-1].active==1)out->active_page=i+1;
    }
    if(okay){
        okay=r52_content_list(scope,R52_BODY_FOOTER,&list) && list.count==2;
        for(unsigned i=0;okay && i<list.count;++i){
            const R52ContentLine *line=&list.items[i];
            okay=p52_s_add(scope,line->control,2,i,out);
            if(okay){
                static const R52ContentStep first_text[]={{0,R52_TEXT,NULL}};
                WCHAR label[64],spoken[MAX_TESTER_SPEECH];
                P52SettingsControl *sample=&out->item[out->count-1];
                uintptr_t first=R52_PATH(scope,line->control,first_text);
                const char *expected=i?"Zamknij":"Odrzu\xC4\x87";
                sample->edit_bound=r52_content_format(scope,line,spoken);
                sample->left_bound=s67r_label(line->label,expected,label);
                sample->right_bound=first && s67r_label(first,expected,label);
                sample->count[0]=line->label==first;
            }
        }
    }
    if(okay){
        static const R52ContentStep close_path[]={{1,R52_WIDGET,NULL},{1,R52_BUTTON,NULL}};
        uintptr_t close=R52_PATH(scope,scope->address,close_path);
        if(close)okay=p52_s_add(scope,close,3,0,out);
    }
    if(okay){
        okay=r52_content_list(scope,R52_BODY_OPTIONS,&list);
        for(unsigned i=0,measured[3]={0};okay && i<list.count;++i){
            const R52ContentLine *line=&list.items[i];
            if(line->role!=R52_LINE_SETTING || !line->detail)continue;
            static const R52ContentStep check[]={{0,0xCB9EA98u,"setting_bool_cb"}};
            static const R52ContentStep slider[]={{0,R52_HBOX,NULL},{0,S67_PICK_SCROLLBAR_RVA,NULL}};
            static const R52ContentStep dropdown[]={{0,0xCBB4148u,"setting_enum_dropdown"}};
            unsigned kind=0;
            uintptr_t control=0;
            if(object_name_is(line->detail,"setting_bool")){kind=4;control=R52_PATH(scope,line->detail,check);}
            else if(object_name_is(line->detail,"setting_value")){kind=5;control=R52_PATH(scope,line->detail,slider);}
            else if(object_name_is(line->detail,"setting_enum")){kind=6;control=R52_PATH(scope,line->detail,dropdown);}
            if(kind && control && measured[kind-4]<8){
                okay=p52_s_add(scope,control,kind,i,out);
                ++measured[kind-4];
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
                if(okay){
                    P52SettingsControl *sample=&out->item[out->count-1];
                    S67Target target={.entry_id=kind==4?S67_SETTINGS_CHECKBOX:S67_WIDGET_VALUE_NEXT};
                    if(kind==4)sample->edit_bound=r52_settings_checkbox_line(scope,line,&target) &&
                        r52_settings_unmanaged_binding(&target);
                    else{
                        sample->edit_bound=r52_adjust_line(scope,line,i,&target,FALSE);
                        sample->right_bound=r52_adjust_line(scope,line,i,&target,TRUE);
                        target=(S67Target){.entry_id=S67_WIDGET_VALUE_PREV};
                        sample->left_bound=r52_adjust_line(scope,line,i,&target,TRUE);
                        if(kind==5)sample->count[5]=object_name_is(control,"setting_value_scrollbar");
                    }
                    if(sample->edit_bound)p52_settings_chain_failure(target.button,sample);
                }
#endif
            }
        }
    }
    out->stable=rds_finish(proof,okay);
    if(out->stable){
        S67Snapshot snapshot;
        if(!s67_discover(&snapshot) || snapshot.menu_context!=CONTEXT_BLOCKED)return;
        S67Target target;
        out->clean_close_bound=r52_settings_capture(&snapshot.menu,scope,S67_CLOSE_CLEAN_SETTINGS,0,&target);
        if(out->clean_close_bound)out->close_preflight=p52_settings_preflight(&target,&out->close_guards,
            &out->close_material,&out->close_contains,&out->close_observer,&out->close_observer_entry);
        for(unsigned i=0;i<7;++i){
            if(!r52_settings_capture(&snapshot.menu,scope,S67_SETTINGS_TAB,i,&target))continue;
            ++out->tabs_bound;
            if(out->tabs_bound==1)out->tab_preflight=p52_settings_preflight(&target,&out->tab_guards,
                &out->tab_material,&out->tab_contains,NULL,NULL);
        }
#ifdef EU5ACCESS_5D52_UNIFIED_FRONTEND
        for(unsigned i=0,covered=0;i<out->count;++i){
            P52SettingsControl *sample=&out->item[i];
            if(sample->kind<4 || !sample->edit_bound || (covered&(1u<<sample->kind)))continue;
            const unsigned operation=sample->kind==4?S67_SETTINGS_CHECKBOX:
                sample->right_bound?S67_WIDGET_VALUE_NEXT:S67_WIDGET_VALUE_PREV;
            sample->captured=r52_settings_capture(&snapshot.menu,scope,operation,sample->index,&target);
            if(sample->captured){
                P52SettingsControls point={0};
                sample->point_covered=p52_settings_target_point(&snapshot.menu,&target,&point);
                sample->point_stage=point.point_stage;
                sample->point_type=point.point_type;
                sample->point_method=point.point_method;
                covered|=1u<<sample->kind;
            }
        }
#endif
    }
}

static BOOL p52_settings_point_current(void *unused) {
    (void)unused;
    return WaitForSingleObject(p52_process,0)==WAIT_TIMEOUT && p52_reads<p52_read_limit;
}

static BOOL p52_settings_target_point(const Menu *menu,const S67Target *target,P52SettingsControls *out) {
    Link links[32];unsigned depth=0;
    float origin[2],size[2],point[2],scale=1.0f;
    if(!s67r_geometry_chain(menu,target->button,links,&depth) ||
       !mp_screen(menu,target->button,origin) || !read_exact(target->button+0x130,size,8))return FALSE;
    for(unsigned i=0;i<depth;++i){
        float factor=0,local[2];
        if(!mp_origin(links[i].address,local,&factor))return FALSE;
        scale*=factor;
    }
    for(unsigned i=0;i<2;++i)point[i]=origin[i]+size[i]*scale*0.5f;
    float local[2];
    if(!mp_transform(NULL,target->root,point,local))return FALSE;
    const S67PointOps path={NULL,p52_settings_point_current,mp_transform};
    p52_point_node=0;p52_point_stage=0;
    BOOL proven=s67_pick_point_tree(target->root,target->context,local,&path);
    out->point_stage=p52_point_stage;out->point_plain=s67pp_plain_phase;
    uintptr_t vt=0,method=0;
    if(p52_point_node && read_exact(p52_point_node,&vt,8) && p52_image_rva(vt) && read_exact(vt+0x58,&method,8)){
        out->point_type=p52_image_rva(vt);out->point_method=p52_image_rva(method);
    }
    return proven;
}

static void p52_settings_point(const R52SurfaceSurvey *survey,P52SettingsControls *out) {
    const R52ObservedSurface *scope=r52_overlay_candidate(survey);
    if(r52_content_kind(scope)!=R52_CONTENT_SETTINGS)return;
    S67Snapshot snapshot;
    S67Target tab;
    if(s67_discover(&snapshot) && r52_settings_capture(&snapshot.menu,scope,S67_SETTINGS_TAB,6,&tab))
        out->stable=p52_settings_target_point(&snapshot.menu,&tab,out);
}

static BOOL p52_button_ancestor(const R52ObservedSurface *scope,uintptr_t widget,uintptr_t *out) {
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    for(unsigned depth=0;depth<8 && widget!=scope->address;++depth){
        uintptr_t vt=0,parent=0,owner=0;
        if(!read_exact(widget,&vt,8) || !read_exact(widget+0xE0,&owner,8) || owner!=scope->owner ||
           !read_exact(widget+0xF0,&parent,8) || !linked_child(parent,widget))return FALSE;
        if(vt==base+DB67_VT_BUTTON_RVA){*out=widget;return TRUE;}
        widget=parent;
    }
    return FALSE;
}

static void p52_other_controls(const R52SurfaceSurvey *survey,P52SettingsControls *out) {
    const R52ObservedSurface *scope=r52_overlay_candidate(survey);
    if(!scope)scope=r52_frontend_candidate(survey,TRUE);
    const R52ContentKind kind=r52_content_kind(scope);
    if(kind!=R52_CONTENT_ACHIEVEMENTS && kind!=R52_CONTENT_LOAD && kind!=R52_CONTENT_RECOMMENDED)return;
    RdsScope *proof=rds_begin();if(!proof)return;
    BOOL okay=r52_content_surface_current(scope);
    if(okay && kind==R52_CONTENT_ACHIEVEMENTS){
        static const R52ContentStep close_path[]={{0,R52_WIDGET,NULL},{1,R52_BUTTON,NULL}};
        static const R52ContentStep group_list[]={{0,R52_SCROLL,NULL},{0,R52_WIDGET,NULL},{0,R52_VBOX,NULL},{0,R52_VBOX,NULL}};
        static const R52ContentStep group_toggle[]={{0,R52_VBOX,NULL},{0,R52_WIDGET,NULL},{0,R52_HBOX,NULL},{5,R52_BUTTON,NULL}};
        R52ObservedSurface body={0};
        R52ChromeShape chrome;
        uintptr_t title=0,tabs[R52_OVERLAY_TABS],buttons[R52_OVERLAY_TABS],children[256];
        unsigned count=0;uint32_t group_count=0;
        okay=r52_overlay_shape(scope,&chrome) && r52_chrome_sources(&chrome,&title,tabs,buttons,&count) && count==2;
        for(unsigned i=0;okay && i<count;++i)okay=p52_s_add(scope,buttons[i],5,i,out);
        uintptr_t close=okay?R52_PATH(scope,scope->address,close_path):0;
        if(close)okay=p52_s_add(scope,close,6,0,out);
        uintptr_t groups=okay && r52_content_root(scope,&body)?R52_PATH(scope,body.address,group_list):0;
        okay=groups && gui_tree_children(groups,children,&group_count) && group_count<=5;
        for(unsigned i=0;okay && i<group_count;++i){
            R52ObservedSurface group={0};
            okay=r52_read_member(scope,children[i],groups,&group) && group.type==R52_HBOX;
            if(!okay || group.state!=R52_PRESENTATION_CANDIDATE)continue;
            uintptr_t button=R52_PATH(scope,group.address,group_toggle);
            if(button)okay=p52_s_add(scope,button,8,i,out);
        }
    }else if(okay){
        R52ContentList list;
        uintptr_t button=0;
        okay=r52_content_list(scope,R52_BODY_OPTIONS,&list) && list.count>=3 &&
            p52_button_ancestor(scope,list.items[list.count-1].label,&button) &&
            object_name_is(button,"back_button") && p52_s_add(scope,button,7,0,out);
        for(unsigned i=1;okay && kind==R52_CONTENT_RECOMMENDED && i+1<list.count;++i)
            okay=p52_button_ancestor(scope,list.items[i].label,&button) && p52_s_add(scope,button,9,i-1,out);
    }
    out->stable=rds_finish(proof,okay);
}
