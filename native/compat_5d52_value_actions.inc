enum { R52_VALUE_FLOAT=1, R52_VALUE_ENUM=2 };

static BOOL r52_next_float(float current,float low,float high,float step,BOOL later,uint32_t *bits) {
    if(!isfinite(current) || !isfinite(low) || !isfinite(high) || !isfinite(step) ||
       low>=high || current<low || current>high || step<=0 || step>high-low)return FALSE;
    float next=fmaxf(low,fminf(high,current+(later?step:-step)));
    if(next==current)return FALSE;
    memcpy(bits,&next,4);
    return TRUE;
}

static BOOL r52_value_click_binding(uintptr_t widget,unsigned offset,unsigned vtable,unsigned invoke,
                                    unsigned function,unsigned model_offset,S67Target *out) {
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    uintptr_t records=0,callback=0,vt=0,method=0,model=0;
    uint32_t count=0,capacity=0;
    if(!read_exact(widget+offset,&records,8) || !s67r_pointer(records) ||
       !read_exact(widget+offset+8,&capacity,4) || !capacity || capacity>16u ||
       !read_exact(widget+offset+12,&count,4) || count!=1 ||
       !read_exact(records+0x40,&callback,8) || callback!=records+8u ||
       !read_exact(callback,&vt,8) || vt!=base+vtable ||
       !read_exact(vt+0x10,&method,8) || method!=base+invoke ||
       !read_exact(callback+8,&method,8) || method!=base+function ||
       !read_exact(callback+model_offset,&model,8) || !s67r_pointer(model) ||
       !read_exact(records,&out->setting,8) || model!=out->setting)return FALSE;
    out->callback=callback;
    out->expression=records;
    return TRUE;
}

static BOOL r52_value_available(uintptr_t model,uintptr_t base,unsigned kind,uint32_t *value) {
    uintptr_t vt=0,type=0,blocking=0,method=0;
    if(!read_exact(model,&vt,8) || !read_exact(model+0xA8,&blocking,8) || blocking ||
       !read_exact(model+0x100,&type,8) ||
       type!=base+(kind==R52_VALUE_FLOAT?0xED37550u:0xECF1C60u) ||
       !read_exact(model+0x108,value,4))return FALSE;
    if(kind==R52_VALUE_FLOAT)return vt==base+0xC48B308u;
    static const unsigned standard[]={0xC487C18u,0xC4AEEA8u,0xC4AF038u,0xC4AF458u,0xC4AF5E8u,0xC4B4E38u,0xCFDDEE8u};
    for(unsigned i=0;i<sizeof(standard)/sizeof(*standard);++i)
        if(vt==base+standard[i])return read_exact(vt+0x80,&method,8) && method==base+0xC53550u;
    return FALSE;
}

static BOOL r52_adjust_line(const R52ObservedSurface *scope,const R52ContentLine *item,
                            unsigned index,S67Target *out,BOOL require_step) {
    static const R52ContentStep slider_path[]={{0,R52_HBOX,NULL},{0,S67_PICK_SCROLLBAR_RVA,"setting_value_scrollbar"}};
    static const R52ContentStep enum_path[]={{0,0xCBB4148u,"setting_enum_dropdown"}};
    static const R52ContentStep enum_button[]={{1,R52_WIDGET,NULL},{0,R52_BUTTON,NULL}};
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    uintptr_t parent=0;
    R52ObservedSurface row={0};
    const BOOL later=out->entry_id==S67_WIDGET_VALUE_NEXT;
    if(item->role!=R52_LINE_SETTING || !item->detail ||
       !read_exact(item->label+0xF0,&parent,8) || !r52_read_member(scope,item->detail,parent,&row) ||
       row.state!=R52_PRESENTATION_CANDIDATE || (row.flags&2u))return FALSE;
    if(row.type==R52_WIDGET && r52_named(&row,"setting_value")){
        out->argument_type=R52_VALUE_FLOAT;
        out->page=R52_PATH(scope,row.address,slider_path);
        uintptr_t descriptor=0,vt=0;
        if(!out->page || !r52_value_click_binding(out->page,0x308,0xC48FFD8u,0xA13930u,0x993950u,0x18,out) ||
           !read_exact(out->callback+0x20,&descriptor,8) || !s67r_pointer(descriptor) ||
           !read_exact(descriptor,&vt,8) || vt!=base+0xC486AD8u ||
           !read_exact(out->page+(later?0x350u:0x348u),&out->button,8) ||
           !linked_child(out->page,out->button))return FALSE;
    }else if(row.type==0xCBB13B8u && r52_named(&row,"setting_enum")){
        out->argument_type=R52_VALUE_ENUM;
        out->page=R52_PATH(scope,row.address,enum_path);
        if(!out->page || !r52_value_click_binding(out->page,0x2C8,0xC490078u,0xA13BB0u,0x8F3E830u,0x10,out))return FALSE;
        out->button=R52_PATH(scope,out->page,enum_button);
    }else return FALSE;
    uintptr_t vt=0;
    uint32_t flags=0,visual=0;
    if(!out->button || !read_exact(out->button,&vt,8) || vt!=base+R52_BUTTON ||
       !read_exact(out->page+0xD8,&flags,4) || (flags&(2u|8u|16u)) ||
       !r52_value_available(out->setting,base,out->argument_type,&out->value_before) ||
       !read_exact(out->page+(out->argument_type==R52_VALUE_FLOAT?0x32Cu:0x33Cu),&visual,4) ||
       visual!=out->value_before)return FALSE;
    if(out->argument_type==R52_VALUE_FLOAT){
        float current=0,limits[3],source[2];
        memcpy(&current,&visual,4);
        if(!read_exact(out->page+0x330,limits,sizeof(limits)) ||
           !read_exact(out->setting+0x128,source,sizeof(source)) ||
           source[0]!=limits[0] || source[1]!=limits[1] ||
           (require_step && !r52_next_float(current,limits[0],limits[1],limits[2],later,&out->expected_value)))return FALSE;
    }else{
        uintptr_t options=0;
        uint32_t count=0,capacity=0;
        if(!read_exact(out->setting+0x158,&options,8) || !s67r_pointer(options) ||
           !read_exact(out->setting+0x160,&capacity,4) ||
           !read_exact(out->setting+0x164,&count,4) || count<2 || count>128 ||
           capacity<count || capacity>256 || visual>=count)return FALSE;
        if(require_step && (later?visual+1u>=count:!visual))return FALSE;
        if(require_step)out->expected_value=later?visual+1u:visual-1u;
    }
    out->page_index=index;
    out->textbox=item->label;
    wcscpy(out->label,L"Wartość ustawienia");
    return TRUE;
}

static BOOL r52_adjust_target(const R52ObservedSurface *scope,unsigned index,S67Target *out,BOOL require_step) {
    R52ContentList list;
    return r52_content_kind(scope)==R52_CONTENT_SETTINGS && r52_content_list(scope,R52_BODY_OPTIONS,&list) &&
        index<list.count && r52_adjust_line(scope,&list.items[index],index,out,require_step);
}

static BOOL r52_adjust_seen(const S67Request *request) {
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey))return FALSE;
    const R52ObservedSurface *scope=r52_overlay_candidate(&survey);
    if(!scope || scope->address!=request->before.view.address || scope->parent!=request->before.view.parent ||
       scope->owner!=request->before.view.context)return FALSE;
    const S67Target *before=&request->target;
    S67Target now={.entry_id=request->operation};
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    return rds_finish(proof,r52_adjust_target(scope,before->page_index,&now,FALSE) &&
        now.page==before->page && now.setting==before->setting && now.textbox==before->textbox &&
        now.callback==before->callback && now.argument_type==before->argument_type &&
        now.value_before==before->expected_value);
}
