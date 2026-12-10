/* Bounded read-only settings GUI and typed binding metadata.
 * No account payloads, config files, writes, input, calls into EU5 or heap scan. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
#include "settings_content.inc"

/* Post-resource-reload refusal diagnostics. Inspect structure and state only;
 * never dump arbitrary TEXT, editboxes, set names or digest bytes. */
static void settings_probe_surface_node(uintptr_t widget,const char *kind,unsigned index) {
    uintptr_t vt=0,parent=0,context=0;uint32_t flags=0;float alpha[2]={0};
    const char *known="other";
    static const char *names[]={"_root_","_tooltip_root_","jomini_settings_window","settings",
        "setting_enum_dropdown","setting_enum","mainmenu_panel","mods_gui","tooltip",
        "tooltip_window","tooltip_container","country_selection_list"};
    BOOL valid=widget && read_exact(widget,&vt,8) && read_exact(widget+0xF0,&parent,8) &&
        read_exact(widget+0xE0,&context,8) && read_exact(widget+0xD8,&flags,4) && read_exact(widget+0x110,alpha,8);
    if(valid)for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i)if(object_name_is(widget,names[i])){known=names[i];break;}
    printf("SETTINGS_SURFACE_NODE kind=%s index=%u valid=%d widget=%llx vt=%llx parent=%llx context=%llx flags=%x alpha=%g,%g static_name=%s\n",
        kind,index,valid,(unsigned long long)widget,(unsigned long long)(vt?vt-target_base:0),
        (unsigned long long)parent,(unsigned long long)context,flags&0xFFFFFu,alpha[0],alpha[1],known);
}
/* Representative root request metadata. This is not a native request: no
 * widget is opened and no string or callback payload is written to a log. */
static void settings_probe_tooltip_source(uintptr_t widget,const char *kind) {
    uintptr_t text=0,definition=0,cached=0,qword=0,inline_array=0,inline_source=0;
    uint32_t flags=0,count=0;
    BOOL read=read_exact(widget+0x1D0,&text,8) && read_exact(widget+0x1D8,&definition,8) &&
        read_exact(widget+0xD8,&flags,4) && read_exact(widget+0x420,&inline_array,8) &&
        read_exact(widget+0x428,&count,4) && read_exact(widget+0x508,&inline_source,8);
    BOOL definition_read=!definition || (read_exact(definition,&qword,8) && read_exact(definition+0x58,&cached,8));
    printf("SETTINGS_TOOLTIP_SOURCE kind=%s read=%d widget=%llx text=%llx definition=%llx definition_read=%d first_unclassified=%llx cached=%llx flags=%x inline_array=%llx inline_count_unclassified=%u inline_source=%llx payloads=0 game_calls=0\n",
        kind,read,(unsigned long long)widget,(unsigned long long)text,(unsigned long long)definition,definition_read,
        (unsigned long long)qword,(unsigned long long)cached,flags&0xFFFFFu,
        (unsigned long long)inline_array,count,(unsigned long long)inline_source);
    if(text) {uintptr_t vt=0;BOOL okay=read_exact(text,&vt,8);
        printf("SETTINGS_TOOLTIP_TEXT_REF kind=%s read=%d vt=%llx\n",kind,okay,(unsigned long long)(okay?vt-target_base:0));}
    if(cached)settings_probe_surface_node(cached,"root_request_cache",0);
}
static void settings_probe_surface(const Menu *menu,const SettingsDocument *doc) {
    uintptr_t context=0,root=0,special=0;
    BOOL primary=doc && doc->loaded && native_surface(menu,doc->layout.window,doc->layout.button[ST_SAVE_CLOSE],0,&context,&root,&special);
    printf("SETTINGS_SURFACE_DIAG primary=%d other_contexts=%d\n",primary,primary && credits_other_contexts(menu,context));
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t ctx=0,hover=0,tip=0,ch[256],array=0;uint32_t count=0;int32_t entries=0;
        if(!read_exact(menu->found.tool_dialogs[r].parent+0xE0,&ctx,8))continue;
        printf("SETTINGS_CONTEXT_DIAG index=%u context=%llx active=%d\n",r,(unsigned long long)ctx,doc && ctx==doc->layout.context);
        read_exact(ctx+0x110,&hover,8);settings_probe_surface_node(hover,"hover",r);
        if(ach_vector(ctx+0x1C0,16,32,&array,&entries))for(int32_t i=0;i<entries;++i) {
            uintptr_t window=0,source=0;unsigned char direct=0;
            BOOL valid=read_exact(array+32u*i,&window,8) && read_exact(array+32u*i+8,&source,8) && read_exact(array+32u*i+16,&direct,1);
            printf("SETTINGS_WINDOW_CANDIDATE root=%u index=%d valid=%d direct=%u\n",r,i,valid,direct);
            if(valid){settings_probe_surface_node(window,"candidate_window",(unsigned)i);settings_probe_surface_node(source,"candidate_source",(unsigned)i);}
        }
        if(read_exact(ctx+0xE0,&tip,8) && object_name_is(tip,"_tooltip_root_") && gui_tree_children(tip,ch,&count))
            for(unsigned i=0;i<count;++i)settings_probe_surface_node(ch[i],"tooltip_child",i);
    }
    DlcModsSnapshot snapshot={0};DmcDocument source={0};DapDraft *draft=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*draft));
    unsigned char digest[32]={0};
    BOOL snap=dm_snapshot(menu,&snapshot),sources=snap && dmc_sources(&snapshot,&source);
    BOOL copied=sources && draft && dap_draft(&source,draft),hashed=sources && dap_digest(&source,FALSE,digest);
    printf("SETTINGS_POST_APPLY_PIN snapshot=%d sources=%d mods=%d dlcs=%d draft=%d digest=%d payloads=0 game_calls=0\n",
        snap,sources,sources?source.mod_count:0,copied?draft->dlcs:0,copied,hashed);
    if(sources)for(int32_t i=0;i<source.mod_count && i<128;++i) {
        uintptr_t member=0;int32_t id=0;unsigned order=0;
        BOOL read=read_exact(source.mod_array+8u*i,&member,8),valid=read && dmc_selected_member(&source,member,&id,&order);
        printf("SETTINGS_POST_APPLY_MOD index=%d member=%d identity=%d id=%d order=%u\n",i,read,valid,id,order);
    }
    SecureZeroMemory(digest,sizeof(digest));if(draft){SecureZeroMemory(draft,sizeof(*draft));HeapFree(GetProcessHeap(),0,draft);}
}

static BOOL settings_probe_action(uintptr_t button) {
    uintptr_t manager=0,single=0,actions=0; int32_t count=0;
    if(!read_exact(button+0xA00,&manager,8) || !manager) return TRUE;
    uint32_t descriptor=0;
    if(!read_exact(manager+0x88,&single,8) || !read_exact(single+0x18,&descriptor,4) ||
       !ach_vector(button+0xA08,8,0x270,&actions,&count)) return FALSE;
    printf("SETTINGS_ACTION_MODEL button=%llx manager=%llx single=%llx descriptor=%u records=%d\n",
        (unsigned long long)button,(unsigned long long)manager,(unsigned long long)single,descriptor,count);
    for(int32_t i=0;i<count;++i) {
        uintptr_t record=actions+(uintptr_t)i*0x270u,array=0,side=0,global=0; int32_t callbacks=0,contexts=0;
        unsigned char tag=0,enabled=0; uint32_t codes[3]={0};
        if(!read_exact(record+0x268,&tag,1) || !read_exact(record+0xD0,&enabled,1)) return FALSE;
        if(tag!=0) { printf("SETTINGS_ACTION_RECORD button=%llx index=%d tag=%u\n",(unsigned long long)button,i,tag); continue; }
        if(!ach_vector(record,8,72,&array,&callbacks) || !read_exact(record+0x2C,&contexts,4) ||
           !read_exact(record+0xB4,codes,12) || !read_exact(record+0xC0,&side,8) || !read_exact(record+0xC8,&global,8)) return FALSE;
        printf("SETTINGS_ACTION_RECORD button=%llx index=%d tag=%u enabled=%u codes=%u,%u,%u callbacks=%d contexts=%d side=%llx global=%llx\n",
            (unsigned long long)button,i,tag,enabled,codes[0],codes[1],codes[2],callbacks,contexts,
            (unsigned long long)side,(unsigned long long)global);
        for(int32_t j=0;j<callbacks;++j) {
            uintptr_t cb=0,vt=0,fn=0,owner=0,expression=0,wrapper=0;
            if(!read_exact(array+72u*j+64,&cb,8) || !read_exact(cb,&vt,8)) return FALSE;
            read_exact(vt+0x10,&fn,8); read_exact(cb+8,&owner,8); read_exact(cb+0x10,&expression,8);
            if(expression) read_exact(expression+0x40,&wrapper,8);
            printf("SETTINGS_ACTION_CALLBACK button=%llx callback=%llx vt=%llx fn=%llx owner=%llx expression=%llx wrapper=%llx\n",
                (unsigned long long)button,(unsigned long long)cb,(unsigned long long)(vt-target_base),
                (unsigned long long)(fn?fn-target_base:0),(unsigned long long)owner,(unsigned long long)expression,
                (unsigned long long)(wrapper?wrapper-target_base:0));
            if((vt==target_base+0x657D1B0u || vt==target_base+0x630B4B0u) && !login_callback_binding(button,cb,0)) return FALSE;
        }
    }
    return TRUE;
}

static BOOL settings_probe_graph(uintptr_t window) {
    uintptr_t data,records,model=0,pages,selected; int32_t count,np; unsigned matches=0;
    if(!read_exact(window+0xE8,&data,8) || !ach_vector(data+0x90,32,64,&records,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uint32_t type; unsigned char tag,final;
        if(!read_exact(records+64u*i+0x38,&type,4) || !read_exact(records+64u*i+0x30,&tag,1) ||
           !read_exact(records+64u*i+0x3C,&final,1)) return FALSE;
        if(type==1491 && tag==1 && final==1) { ++matches; if(!read_exact(records+64u*i,&model,8)) return FALSE; }
    }
    if(matches!=1 || !ach_vt(model,0x650F480u) || !read_exact(model+0x60,&selected,8) ||
       !ach_vector(model+0x68,16,8,&pages,&np)) return FALSE;
    printf("SETTINGS_GRAPH model=%llx selected=%llx pages=%d\n",(unsigned long long)model,(unsigned long long)selected,np);
    for(int32_t p=0;p<np;++p) {
        uintptr_t page,owner,groups; int32_t ng; uint32_t hash,valid; unsigned char active;
        if(!read_exact(pages+8u*p,&page,8) || !ach_vt(page,0x650FFD0u) || !read_exact(page+8,&owner,8) ||
           !ach_vector(page+0x20,32,8,&groups,&ng) || !read_exact(page+0x38,&hash,4) ||
           !read_exact(page+0x3C,&valid,4) || !read_exact(page+0x40,&active,1)) return FALSE;
        printf("SETTINGS_PAGE index=%d at=%llx owner_same=%d selected=%d active=%u hash=%x valid=%u groups=%d\n",
            p,(unsigned long long)page,owner==model,page==selected,active,hash,valid,ng);
        for(int32_t g=0;g<ng;++g) {
            uintptr_t group,entries; int32_t ne;
            if(!read_exact(groups+8u*g,&group,8) || !ach_vector(group+0x48,256,8,&entries,&ne)) return FALSE;
            printf("SETTINGS_GROUP page=%d index=%d at=%llx entries=%d\n",p,g,(unsigned long long)group,ne);
            for(int32_t e=0;e<ne;++e) {
                uintptr_t entry,setting,vt,disabled; unsigned char shown;
                if(!read_exact(entries+8u*e,&entry,8) || !read_exact(entry+0x30,&setting,8) ||
                   !read_exact(entry+0x38,&shown,1) || !read_exact(setting,&vt,8) ||
                   !read_exact(setting+0xA8,&disabled,8)) return FALSE;
                printf("SETTINGS_ENTRY page=%d group=%d index=%d at=%llx setting=%llx vt=%llx shown=%u disabled=%d\n",
                    p,g,e,(unsigned long long)entry,(unsigned long long)setting,
                    (unsigned long long)(vt-target_base),shown,disabled!=0);
            }
        }
    }
    return TRUE;
}

static BOOL settings_probe_records(uintptr_t start) {
    GuiTreeNode *queue=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,8192*sizeof(*queue));
    unsigned head=0,tail=1; BOOL ok=FALSE;
    if(!queue) return FALSE;
    queue[0]=(GuiTreeNode){start,0,0};
    while(head<tail) {
        GuiTreeNode n=queue[head++]; uintptr_t vt,data=0,records=0,children[256]; int32_t count=0; uint32_t nc;
        if(!read_exact(n.address,&vt,8) || !read_exact(n.address+0xE8,&data,8) ||
           !gui_tree_children(n.address,children,&nc) || tail+nc>8192 || (nc && n.depth>=32)) goto done;
        if(data && ach_vector(data+0x90,32,64,&records,&count)) {
            for(int32_t i=0;i<count;++i) {
                uintptr_t record=records+64u*i,model=0,mvt=0,getter=0,owner=0; uint32_t type=0; unsigned char tag=0,final=0;
                if(!read_exact(record,&model,8) || !read_exact(record+0x28,&getter,8) ||
                   !read_exact(record+0x30,&tag,1) || !read_exact(record+0x38,&type,4) ||
                   !read_exact(record+0x3C,&final,1)) goto done;
                if(tag==1 && model) { read_exact(model,&mvt,8); read_exact(model+0x28,&owner,8); }
                printf("SETTING_RECORD i=%u widget=%llx data=%llx type=%u tag=%u final=%u model=%llx vt=%llx getter=%llx owner28=%llx\n",
                    head-1,(unsigned long long)n.address,(unsigned long long)data,type,tag,final,
                    (unsigned long long)model,(unsigned long long)(mvt?mvt-target_base:0),
                    (unsigned long long)(getter?getter-target_base:0),(unsigned long long)owner);
            }
        }
        if(vt==target_base+BUTTON_VTABLE_RVA) {
            if(!settings_probe_action(n.address)) goto done;
            const unsigned offsets[]={0x310,0x510};
            for(unsigned g=0;g<2;++g) {
                uintptr_t array=0; int32_t number=0;
                if(!read_exact(n.address+offsets[g],&array,8) || !read_exact(n.address+offsets[g]+12,&number,4) || number<0 || number>8) goto done;
                for(int32_t i=0;i<number;++i) {
                    uintptr_t cb=0,cbvt=0;
                    if(!read_exact(array+72u*i+64,&cb,8) || !read_exact(cb,&cbvt,8)) goto done;
                    if(cbvt==target_base+0x657D1B0u && !login_callback_binding(n.address,cb,0)) goto done;
                }
            }
        }
        for(unsigned i=0;i<nc;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].address==children[i]) goto done;
            queue[tail++]=(GuiTreeNode){children[i],n.address,n.depth+1};
        }
    }
    printf("SETTINGS_BINDINGS_COMPLETE nodes=%u\n",tail); ok=TRUE;
done:
    HeapFree(GetProcessHeap(),0,queue); return ok;
}

/* Only the failed Input-page loader uses these diagnostics. No filename,
 * String-setting or account payload is read or printed by this path. */
static BOOL settings_probe_input_source(const SettingsDocument *doc,const SettingsItem *item,
                                         unsigned group,unsigned pair,StInputStamp *source) {
    SettingsModel current={0};StInputStamp repeat_source={0};uintptr_t setting=0,entry=0,grid=0,array=0,provider=0,datasource=0,field=0;
    int32_t count=0,capacity=0;unsigned char reverse=255;BOOL ready=st_input_source(doc,item,item->control,source);
    BOOL model=st_model(&doc->layout,&current) && current.address==doc->model.address && current.selected==item->page;
    BOOL group_member=st_member(item->page+0x20,ST_GROUP_LIMIT,item->group,NULL);
    BOOL entry_member=st_member(item->group+0x48,ST_ENTRY_LIMIT,item->entry,NULL);
    BOOL actual_setting=read_exact(item->entry+0x30,&setting,8) && setting==item->setting && ach_vt(setting,0x65C0630u);
    BOOL wrapper=ach_vt(item->control,0x656D6E8u) && object_name_is(item->control,"setting_input_binding");
    BOOL wrapper_record=st_record(item->control,1532,1,&entry) && entry==item->entry;
    BOOL setting_record=st_input_setting_record(item->control,item->setting);
    grid=ach_child(item->control,0,1,0x656BE68u);
    BOOL grid_named=grid && object_name_is(grid,"setting_input_actions_gridbox");
    BOOL vector=ach_vector(item->setting+0x130,SI_ACTION_LIMIT,0xB8,&array,&count);
    BOOL capacity_read=read_exact(item->setting+0x138,&capacity,4);
    BOOL provider_read=grid && read_exact(grid+0x378,&provider,8) && provider;
    BOOL datasource_read=provider_read && read_exact(provider,&datasource,8) && datasource;
    BOOL datasource_vt=datasource_read && ach_vt(datasource,0x65101E8u);
    BOOL datasource_field=datasource_read && read_exact(datasource+0xD8,&field,8) && field==item->setting+0x130;
    BOOL datasource_reverse=datasource_read && read_exact(datasource+0xE0,&reverse,1) && !reverse;
    BOOL source_stable=ready && st_input_source(doc,item,item->control,&repeat_source) && !memcmp(source,&repeat_source,sizeof(*source));
    printf("SETTINGS_INPUT_SOURCE_DIAG group=%u pair=%u source=%d source_stable=%d model=%d group_member=%d entry_member=%d setting=%d wrapper=%d wrapper_record=%d setting_record=%d attached=%d grid_named=%d vector=%d count=%d capacity_read=%d capacity=%d provider=%d datasource=%d datasource_vt=%d datasource_field=%d datasource_reverse=%d reverse=%u\n",
        group,pair,ready,source_stable,model,group_member,entry_member,actual_setting,wrapper,wrapper_record,setting_record,
        st_attached(&doc->layout,item->control),grid_named,vector,count,capacity_read,capacity,provider_read,
        datasource_read,datasource_vt,datasource_field,datasource_reverse,(unsigned)reverse);
    SecureZeroMemory(&current,sizeof(current));return ready;
}
static void settings_probe_input_row_failure(const SettingsDocument *doc,const SettingsItem *item,
                                              const StInputStamp *source,uintptr_t flow,unsigned row,unsigned slot,
                                              BOOL sampled,BOOL repeated,BOOL same_item,BOOL same_stamp) {
    uintptr_t parent=0,action=0,children[256];uint32_t child_count=0,flags=0,title_flags=0,caption_flags=0;
    unsigned char present=255;signed char tag=-128;BOOL enabled=FALSE;
    WCHAR title[ST_TEXT_LIMIT]={0},caption[ST_TEXT_LIMIT]={0},raw_title[ST_TEXT_LIMIT]={0},raw_caption[ST_TEXT_LIMIT]={0};
    StInputStamp value={0};
    BOOL flow_parent=read_exact(flow+0xF0,&parent,8) && parent==source->grid;
    BOOL button_parent=read_exact(item->control+0xF0,&parent,8) && parent==flow;
    BOOL record=st_record(flow,1494,0,&action);
    BOOL child_list=gui_tree_children(flow,children,&child_count);
    BOOL title_read=st_text(item->title,title,ST_TEXT_LIMIT,FALSE);
    BOOL caption_read=st_text(item->value_widget,caption,ST_TEXT_LIMIT,TRUE);
    BOOL raw_title_read=ca_widget_text(item->title,raw_title,ST_TEXT_LIMIT,FALSE);
    BOOL raw_caption_read=ca_widget_text(item->value_widget,raw_caption,ST_TEXT_LIMIT,TRUE);
    BOOL state_read=st_input_slot_state(action,slot,&value);
    BOOL present_read=action && read_exact(action+0x34u+0x2Cu*slot+0x28,&present,1);
    BOOL tag_read=present_read && present==1 && read_exact(action+0x34u+0x2Cu*slot+0x24,&tag,1);
    BOOL enabled_read=st_enabled(item->control,&enabled);
    read_exact(item->control+0xD8,&flags,4);read_exact(item->title+0xD8,&title_flags,4);
    read_exact(item->value_widget+0xD8,&caption_flags,4);
    printf("SETTINGS_INPUT_ROW_FAILURE row=%u slot=%u sampled=%d repeated=%d same_item=%d same_stamp=%d flow=%llx action=%llx flow_vt=%d flow_parent=%d button_parent=%d record=%d expected_index=%d child_list=%d children=%u title_child=%d button_child=%d button_name=%d caption_child=%d attached=%d title_valid=%d title_length=%u raw_title_valid=%d raw_title_length=%u title_first=%x caption_valid=%d caption_length=%u raw_caption_valid=%d raw_caption_length=%u caption_first=%x slot_read=%d normalized_present=%u normalized_tag=%d present_read=%d present=%u tag_read=%d tag=%d caption_agrees=%d enabled_read=%d enabled=%d flags=%x title_flags=%x caption_flags=%x\n",
        row,slot,sampled,repeated,same_item,same_stamp,(unsigned long long)flow,(unsigned long long)action,
        ach_vt(flow,0x6582930u),flow_parent,button_parent,record,
        record && action==source->array+(uintptr_t)row*0xB8u,child_list,(unsigned)child_count,
        ach_child(flow,0,3,TEXT_VTABLE_RVA)==item->title,
        ach_child(flow,1+slot,3,BUTTON_VTABLE_RVA)==item->control,
        object_name_is(item->control,slot?"input_hotkey_2":"input_hotkey_1"),
        ach_child(item->control,0,1,TEXT_VTABLE_RVA)==item->value_widget,st_attached(&doc->layout,item->control),
        title_read,title_read?(unsigned)wcslen(title):0,raw_title_read,raw_title_read?(unsigned)wcslen(raw_title):0,(unsigned)raw_title[0],
        caption_read,caption_read?(unsigned)wcslen(caption):0,raw_caption_read,raw_caption_read?(unsigned)wcslen(raw_caption):0,(unsigned)raw_caption[0],
        state_read,state_read?(unsigned)value.present:255u,state_read?(int)value.tag:-128,
        present_read,(unsigned)present,tag_read,(int)tag,caption_read && state_read && ((*caption!=0)==(value.present!=0)),
        enabled_read,enabled,flags&0xFFFFFu,title_flags&0xFFFFFu,caption_flags&0xFFFFFu);
    SecureZeroMemory(title,sizeof(title));SecureZeroMemory(caption,sizeof(caption));
    SecureZeroMemory(raw_title,sizeof(raw_title));SecureZeroMemory(raw_caption,sizeof(raw_caption));
    SecureZeroMemory(&value,sizeof(value));
}
static void settings_probe_input_binding(const SettingsDocument *doc,const SettingsItem *source,unsigned group,unsigned pair) {
    StInputStamp stamp={0};uintptr_t rows[256];uint32_t count=0;unsigned checked=0;BOOL failed=FALSE;
    if(!settings_probe_input_source(doc,source,group,pair,&stamp)) return;
    BOOL children=gui_tree_children(stamp.grid,rows,&count);
    printf("SETTINGS_INPUT_GRID_DIAG group=%u pair=%u children=%d count=%u expected_count=%d same_count=%d\n",
        group,pair,children,(unsigned)count,stamp.count,children && count==(unsigned)stamp.count);
    if(!children || count!=(unsigned)stamp.count) return;
    for(unsigned i=0;i<count && !failed;++i) {
        uintptr_t action=0;BOOL record=st_record(rows[i],1494,0,&action);
        for(unsigned slot=0;slot<2;++slot) {
            SettingsItem item=*source,a={0},b={0};StInputStamp sa={0},sb={0};
            item.kind=ST_INPUT_SLOT;item.input_action=action;item.input_slot=slot;
            item.title=ach_child(rows[i],0,3,TEXT_VTABLE_RVA);
            item.control=ach_child(rows[i],1+slot,3,BUTTON_VTABLE_RVA);
            item.value_widget=ach_child(item.control,0,1,TEXT_VTABLE_RVA);
            BOOL sampled=record && st_input_row_sample(doc,&item,&stamp,rows[i],i,&a,&sa);
            BOOL repeated=sampled && st_input_row_sample(doc,&item,&stamp,rows[i],i,&b,&sb);
            BOOL same_item=repeated && !memcmp(&a,&b,sizeof(a)),same_stamp=repeated && !memcmp(&sa,&sb,sizeof(sa));
            if(!sampled || !repeated || !same_item || !same_stamp) {
                printf("SETTINGS_INPUT_FIRST_REFUSAL group=%u pair=%u\n",group,pair);
                settings_probe_input_row_failure(doc,&item,&stamp,rows[i],i,slot,sampled,repeated,same_item,same_stamp);
                failed=TRUE;break;
            }
            ++checked;
        }
    }
    printf("SETTINGS_INPUT_ROWS_DIAG group=%u pair=%u checked=%u failed=%d\n",group,pair,checked,failed);
}
static void settings_probe_failed_load(const Menu *menu,const SettingsLayout *layout,const SettingsModel *model) {
    SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));
    if(!doc) {printf("SETTINGS_FAILURE_DIAG allocated=0\n");return;}
    doc->layout=*layout;doc->model=*model;doc->loaded=TRUE;
    if(model->selected_index>=model->page_count || !model->page[model->selected_index].id_valid ||
       model->page[model->selected_index].id_hash!=ST_INPUT_PAGE_HASH) {
        printf("SETTINGS_FAILURE_DIAG input_page=0 skipped_private_setting_payloads=1\n");goto done;
    }
    BOOL rows_ok=st_load_rows(doc);SettingsItem toolbar[4]={0};unsigned toolbar_count=0;
    BOOL toolbar_ok=st_input_toolbar(doc,toolbar,4,&toolbar_count);
    printf("SETTINGS_FAILURE_DIAG input_page=1 rows=%d partial_items=%u toolbar=%d toolbar_count=%u selected=%u selected_hash=%x selected_id_valid=%u\n",
        rows_ok,doc->count,toolbar_ok,toolbar_count,model->selected_index,
        model->page[model->selected_index].id_hash,model->page[model->selected_index].id_valid);
    for(unsigned i=0;i<toolbar_count;++i) printf("SETTINGS_TOOLBAR_DIAG index=%u kind=%u control=%llx enabled=%d label_length=%u\n",
        i,toolbar[i].kind,(unsigned long long)toolbar[i].control,toolbar[i].enabled,(unsigned)wcslen(toolbar[i].label));
    uintptr_t groups[256];uint32_t group_count=0;const SettingsPage *page=&model->page[model->selected_index];
    BOOL have_groups=gui_tree_children(layout->groups,groups,&group_count);
    printf("SETTINGS_GROUPS_DIAG children=%d count=%u expected_count=%u\n",have_groups,(unsigned)group_count,page->group_count);
    if(!have_groups || group_count!=(uint32_t)page->group_count) goto done;
    for(unsigned g=0;g<group_count;++g) {
        uintptr_t group=0,at=0,grid=0,children[256];uint32_t count=0;BOOL visible=FALSE;
        BOOL have_group=read_exact(page->groups+8u*g,&group,8) && st_record(groups[g],1489,0,&at) && at==group;
        BOOL have_visible=st_visible(groups[g],&visible);
        at=ach_child(groups[g],1,2,0x6582930u);grid=ach_child(at,0,1,0x656BE68u);
        BOOL have_children=grid && gui_tree_children(grid,children,&count);
        printf("SETTINGS_GROUP_GRID_DIAG group=%u record=%d visible_read=%d visible=%d grid=%llx children=%d count=%u\n",
            g,have_group,have_visible,visible,(unsigned long long)grid,have_children,(unsigned)count);
        if(!have_group || !have_visible || !visible || !have_children) continue;
        for(unsigned i=0,pair=0;i<count;++pair) {
            SettingsItem item={0},fresh={0};uintptr_t entry=0,setting=0;
            item.kind=ST_BINDING;item.page=page->address;item.group=group;item.group_index=g;item.title=children[i++];
            if(i<count && object_name_is(children[i],"setting_desc")) ++i;
            if(i>=count) {printf("SETTINGS_BINDING_PAIR_DIAG group=%u pair=%u incomplete=1\n",g,pair);break;}
            item.control=children[i++];
            if(!object_name_is(item.control,"setting_input_binding")) continue;
            BOOL title_record=st_record(item.title,1532,1,&entry);
            BOOL member=title_record && st_member(group+0x48,ST_ENTRY_LIMIT,entry,&item.entry_index);
            BOOL control_record=st_record(item.control,1532,1,&at) && at==entry;
            BOOL actual_setting=entry && read_exact(entry+0x30,&setting,8) && setting;
            item.entry=entry;item.setting=setting;
            BOOL sampled=member && control_record && actual_setting && st_item_sample(doc,&item,&fresh);
            printf("SETTINGS_BINDING_PAIR_DIAG group=%u pair=%u title_record=%d member=%d control_record=%d setting_read=%d kind=%u sampled=%d\n",
                g,pair,title_record,member,control_record,actual_setting,st_kind(item.control,item.setting),sampled);
            settings_probe_input_binding(doc,sampled?&fresh:&item,g,pair);
        }
    }
    SettingsModel repeated_model={0};
    printf("SETTINGS_FAILURE_DIAG model_stable=%d roots_stable=%d private_payloads=0\n",
        st_model(layout,&repeated_model) && !memcmp(model,&repeated_model,sizeof(*model)),gui_roots_match_found(&menu->found));
    SecureZeroMemory(&repeated_model,sizeof(repeated_model));
done:
    SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);
}

int main(int argc,char **argv) {
    if(argc!=3 && argc!=4) return 1;
    BOOL compact=argc==4 && !strcmp(argv[3],"--production");
    BOOL closed=argc==4 && !strcmp(argv[3],"--closed");
    if(argc==4 && !compact && !closed) return 1;
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10); ULONGLONG expected=strtoull(argv[2],NULL,10);
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    FILETIME created,ended,kernel,user;
    if(!target_handle || !GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) return 2;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    MODULEENTRY32W module={0}; module.dwSize=sizeof(module);
    if(snap==INVALID_HANDLE_VALUE || !Module32FirstW(snap,&module) || _wcsicmp(module.szModule,L"eu5.exe")) return 3;
    target_base=(uintptr_t)module.modBaseAddr; CloseHandle(snap);
    if(!exact_game_hash()) return 4;
    Menu menu={0}; uintptr_t login=0; unsigned logins=0;
    if(!login_state_roots(&menu,&login,&logins) || menu.found.settings_windows!=1 ||
       !object_name_is(menu.found.settings.address,"jomini_settings_window")) return 5;
    menu.root_snapshot=TRUE; uintptr_t window=menu.found.settings.address;
    printf("SETTINGS_READ_ONLY pid=%lu creation=%llu window=%llx game_calls=0 private_account_fields_read=0\n",
        (unsigned long)pid,(unsigned long long)expected,(unsigned long long)window);
    if(!compact && !closed && (!account_probe_tree(window) || !settings_probe_records(window) || !settings_probe_graph(window))) return 6;
    SettingsDocument *document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*document));
    BOOL built=resolve_achievements_window(&menu.found) && build_menu_from_found(&menu);
    SettingsLayout layout={0}; SettingsModel model={0};
    if(closed) {
        layout.window=window;read_exact(window+0xE0,&layout.context,8);read_exact(layout.context+0xD8,&layout.root,8);
        BOOL modeled=st_model(&layout,&model);uint32_t flags=0;read_exact(window+0xD8,&flags,4);
        if(document && modeled) {document->layout=layout;document->model=model;document->loaded=TRUE;}
        printf("SETTINGS_REVERSE flags=%x model=%llx modeled=%d hidden=%d menu=%d\n",flags&0xFFFFFu,
            (unsigned long long)model.address,modeled,document&&st_document_hidden(&menu,document),built&&lg_menu_return(&menu));
        if(document)HeapFree(GetProcessHeap(),0,document);CloseHandle(target_handle);return 0;
    }
    BOOL have_layout=built && st_layout(&menu,&layout);
    BOOL have_model=have_layout && st_model(&layout,&model);
    printf("SETTINGS_STAGES layout=%d model=%d\n",have_layout,have_model);
    BOOL loaded=document && built && st_load(&menu,document);
    printf("SETTINGS_PRODUCTION built=%d loaded=%d tabs=%u items=%u footer=%u selected=%u\n",built,loaded,
        loaded?document->tab_count:0,loaded?document->count:0,loaded?document->footer_count:0,
        loaded?document->model.selected_index:0);
    if(compact)settings_probe_surface(&menu,loaded?document:NULL);
    if(!loaded && have_model) settings_probe_failed_load(&menu,&layout,&model);
    if(loaded) for(unsigned i=0;i<document->count;++i) {
        SettingsItem *item=&document->item[i];
        if(i==1) {settings_probe_tooltip_source(item->title,"title");settings_probe_tooltip_source(item->control,"control");}
        /* Exact getter 39FC30 -> 2B174C0 -> 1F61110 -> 6CAB60:
         * supplied GUI entry1532+20, CUTF8String (75C4928). Bounded
         * read only; do not log tooltip payload or private input values. */
        if(item->kind==ST_BOOL || item->kind==ST_INT || item->kind==ST_FLOAT || item->kind==ST_ENUM) {
            SettingsItem before={0},after={0}; WCHAR body[8193]={0},repeat[8193]={0};
            BOOL verified=st_item_current(document,i,&before) &&
                ca_text(before.entry+0x20,body,8193,TRUE) &&
                ca_text(before.entry+0x20,repeat,8193,TRUE) && !wcscmp(body,repeat) &&
                st_item_current(document,i,&after) && !memcmp(&before,&after,sizeof(before));
            unsigned lines=0,styles=0,links=0,other_controls=0;
            if(verified && *body) {
                lines=1;
                for(unsigned j=0;body[j];++j) {
                    if(body[j]=='\n')++lines;
                    else if(body[j]==0x15)++styles;
                    else if(body[j]==0x16)++links;
                    else if(body[j]<32 && body[j]!='\r' && body[j]!='\t')++other_controls;
                }
            }
            printf("SETTINGS_TOOLTIP_TEXT index=%u verified=%d length=%u lines=%u style_markers=%u reference_markers=%u other_controls=%u game_calls=0\n",
                i,verified,verified?(unsigned)wcslen(body):0,lines,styles,links,other_controls);
            SecureZeroMemory(body,sizeof(body));SecureZeroMemory(repeat,sizeof(repeat));
        }
        printf("SETTINGS_PRODUCTION_ITEM index=%u kind=%u title=%llx control=%llx entry=%llx setting=%llx enabled=%d value=%g min=%g max=%g step=%g event=%u\n",
            i,item->kind,(unsigned long long)item->title,(unsigned long long)item->control,(unsigned long long)item->entry,(unsigned long long)item->setting,item->enabled,
            item->value.value,item->value.min,item->value.max,item->value.step,item->value.event_requirement);
        if(item->kind==ST_ENUM) {
            StChoices *choices=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*choices));
            BOOL have=choices && st_choices(&document->model,item,choices);
            printf("SETTINGS_CHOICES index=%u verified=%d count=%u selected=%u\n",i,have,have?choices->count:0,have?choices->selected:0);
            if(!have) {
                StEnumCache cache={0}; BOOL lookup=st_cache_lookup(&document->model,item,&cache);
                printf("SETTINGS_CACHE_DIAG index=%u lookup=%d count=%u selected=%u mask=%u probe=%u\n",i,lookup,cache.count,cache.selected,cache.mask,cache.max_probe);
                if(lookup) for(unsigned j=0;j<cache.count;++j) {
                    WCHAR label[256]={0}; char key[256]={0},own[256]={0},again[256]={0},cached[256]={0},repeat[256]={0};unsigned own_n=0,cached_n=0;
                    BOOL row=st_cache_entry(&cache,j,label,256,key);
                    BOOL own_ok=pdx_read_utf8(cache.keys+16u*j,own,again,255,&own_n);
                    BOOL cached_ok=pdx_read_utf8(cache.array+0x38u*j,cached,repeat,255,&cached_n);
                    printf("SETTINGS_CACHE_ROW index=%u row=%u verified=%d own_ok=%d own_length=%u cached_ok=%d cached_length=%u keys_same=%d\n",i,j,row,own_ok,own_n,cached_ok,cached_n,own_ok&&cached_ok&&!strcmp(own,cached));
                    if(!row) {
                        WCHAR raw[256]={0}; BOOL label_ok=ca_text(cache.array+0x38u*j+0x10,raw,256,FALSE);
                        printf("SETTINGS_CACHE_LABEL row=%u text_valid=%d length=%u leading=",j,label_ok,label_ok?(unsigned)wcslen(raw):0);
                        if(label_ok) for(unsigned q=0;q<20 && raw[q];++q) printf("%04x,",(unsigned)raw[q]);
                        printf("\n");
                    }
                }
            }
            if(choices) HeapFree(GetProcessHeap(),0,choices);
        }
    }
    if(loaded) {
        unsigned slots=0,samples=0,verified=0;uintptr_t group=0;
        for(unsigned i=0;i<document->count;++i) if(document->item[i].kind==ST_INPUT_SLOT) {
            const SettingsItem *item=&document->item[i];++slots;
            if(group!=item->setting || (i && document->item[i-1].kind==ST_INPUT_SLOT &&
               document->item[i-1].setting==item->setting && document->item[i-1].input_slot==0 &&
               (i<2 || document->item[i-2].kind!=ST_INPUT_SLOT))) {
                BOOL bound=st_input_slot_binding(document,item);++samples;verified+=bound?1u:0u;
                printf("SETTINGS_INPUT_BINDING index=%u slot=%u verified=%d\n",i,item->input_slot,bound);
                group=item->setting;
            }
        }
        if(slots) printf("SETTINGS_INPUT_SUMMARY slots=%u representative_bindings=%u verified=%u\n",slots,samples,verified);
        for(unsigned i=0;i<document->tab_count;++i) printf("SETTINGS_TAB_BINDING index=%u verified=%d\n",i,st_button_binding(document,ST_AREA_TABS,i));
        for(unsigned i=0;i<document->footer_count;++i) {
            int physical=st_footer_native_index(document,i);
            SettingsItem own={0};
            BOOL own_action=(int)i==st_footer_undo_index(document);
            BOOL bound=physical>=0?st_button_binding(document,ST_AREA_FOOTER,i):
                own_action?st_footer_extra_current(document,i,&own):
                st_input_toolbar_binding(document,&document->footer_extra[i-1]);
            if(own_action) printf("SETTINGS_OWN_FOOTER index=%u identity=%d native_callback=0 availability_not_sampled=1 private_baseline_reads=0\n",i,
                bound && own.kind==ST_INPUT_RESTORE && own.control==document->layout.window);
            else printf("SETTINGS_FOOTER_BINDING index=%u verified=%d enabled=%d\n",i,bound,document->footer_enabled[i]);
        }
        printf("SETTINGS_SURFACE verified=%d\n",st_document_surface(&menu,document));
        printf("SETTINGS_TOOLTIP_CLEAR verified=%d\n",st_tooltips_clear(&menu));
    }
    if(document) HeapFree(GetProcessHeap(),0,document);
    for(unsigned i=0;i<menu.found.tool_dialog_count;++i)
        if(!login_state_context(menu.found.tool_dialogs[i].parent)) return 7;
    BOOL stable=gui_roots_match_found(&menu.found);
    printf("SETTINGS_END roots_stable=%d\n",stable);
    CloseHandle(target_handle); return stable?0:8;
}
