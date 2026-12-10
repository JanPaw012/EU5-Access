#ifndef EU5ACCESS_NEW_GAME_RECOMMENDED_CONTENT
#define EU5ACCESS_NEW_GAME_RECOMMENDED_CONTENT
/* Odczyt actual mainmenu_single_player: Ghidra/instrukcje zgodnego EXE,
 * publiczny GUI i forward/reverse PID31788. Bez getterów/callbacków gry.
 * Scenario tag0/final1 to bare pointer, nie CPdxAny. Rejestr DB dowodzi
 * członkostwa; nie przypisujemy sobie nieodczytanego indeksu TLS gry.
 * Wybór prezentacji nie wywołuje Select ani rozpoczęcia kampanii. */
#define NR_SCENARIO_COUNT 6u
#define NR_REGISTRY_COUNT 16u
#define NR_DATABASE_LIMIT 256u
#define NR_NODE_LIMIT 512u
#define NR_DEPTH_LIMIT 24u
#define NR_ITEM_LIMIT 16u
enum { NR_SELECT,NR_SKIP,NR_ANY,NR_PLAY,NR_BACK,NR_TITLE,NR_NAME,NR_DESCRIPTION,NR_STYLE,NR_STYLE_DESCRIPTION };
typedef struct NewGameRecommendedLayout {
    uintptr_t view,root,context,layer,scenario_container[NR_SCENARIO_COUNT],button[NR_SCENARIO_COUNT];
    uintptr_t outer_button[NR_SCENARIO_COUNT],inner_branch[NR_SCENARIO_COUNT][2],inner_button[NR_SCENARIO_COUNT][2];
    uintptr_t caption[NR_SCENARIO_COUNT],country_style[NR_SCENARIO_COUNT];
    uintptr_t title,back,back_caption,any,any_caption,play,play_caption,skip,skip_caption;
    uintptr_t details,selected_name,description,style_name,style_description;
} NewGameRecommendedLayout;
typedef struct NewGameRecommendedScenario {
    uintptr_t address,data,records,record;
    uint32_t id;
    int32_t record_count;
} NewGameRecommendedScenario;
typedef struct NrRegistrySlot { uintptr_t database;unsigned char initialized; } NrRegistrySlot;
typedef struct NewGameRecommendedModel {
    uintptr_t address,view,manager,data,records,record,main,main_panel,main_data,main_records,main_record;
    uintptr_t selected,null_scenario,database;
    uintptr_t skip_setting,skip_descriptor,skip_representation,skip_pointer;
    uint32_t type,main_type,scenario_type,selected_id;
    int32_t record_count,main_record_count,current,transition,selected_index;
    unsigned skip_field;
    unsigned char skip,skip_requirement;
    NrRegistrySlot slot[NR_REGISTRY_COUNT];LoadGameVector database_vector;
    uintptr_t database_member[NR_DATABASE_LIMIT];
    NewGameRecommendedScenario scenario[NR_SCENARIO_COUNT];
} NewGameRecommendedModel;
typedef struct NewGameRecommendedItem { unsigned kind,index; } NewGameRecommendedItem;
typedef struct NewGameRecommendedDocument {
    NewGameRecommendedLayout layout;NewGameRecommendedModel model;
    NewGameRecommendedItem item[NR_ITEM_LIMIT];unsigned count;BOOL loaded;
} NewGameRecommendedDocument;

static BOOL nr_find_checked(const Menu *menu,uintptr_t *view) {
    uintptr_t found=0;
    if(!view) return FALSE;
    *view=0;
    if(!menu || !menu->root_snapshot || !gui_roots_match_found(&menu->found)) return FALSE;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t layers[256];uint32_t count=0;
        if(!gui_tree_children(menu->found.tool_dialogs[r].parent,layers,&count)) return FALSE;
        for(unsigned i=0;i<count;++i) if(object_name_is(layers[i],"_layer_")) {
            uintptr_t children[256];uint32_t n=0;
            if(!gui_tree_children(layers[i],children,&n)) return FALSE;
            for(unsigned j=0;j<n;++j) if(ach_vt(children[j],UBER_WIDGET_VTABLE_RVA) &&
                object_name_is(children[j],"mainmenu_single_player")) {
                if(found || (!ld_flags(children[j],0x6020u) && !ld_flags(children[j],0x6038u))) return FALSE;
                found=children[j];
            }
        }
    }
    if(!gui_roots_match_found(&menu->found)) return FALSE;
    *view=found;return TRUE;
}
/* Tylko supplied plain record. Nieaktywny union+28 nie jest czytany. */
static BOOL nr_plain_record(uintptr_t widget,uint32_t type,NewGameRecommendedScenario *out) {
    NewGameRecommendedScenario s={0};LoadGameVector v={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!type || !read_exact(widget+0xE8,&s.data,8) || !ld_pointer(s.data) ||
       !ld_vector(s.data+0x90,32,64,&v)) return FALSE;
    for(int32_t i=0;i<v.count;++i) {
        uintptr_t at=v.array+(uintptr_t)i*64u;uint32_t t;unsigned char tag,final;
        if(!read_exact(at+0x38,&t,4)) return FALSE;
        if(t!=type) continue;
        if(s.record || !read_exact(at+0x30,&tag,1) || tag ||
           !read_exact(at+0x3C,&final,1) || final!=1 || !read_exact(at,&s.address,8) || !ld_pointer(s.address)) return FALSE;
        s.record=at;
    }
    if(!s.record) return FALSE;
    s.records=v.array;s.record_count=v.count;*out=s;return TRUE;
}
static BOOL nr_registry(NewGameRecommendedModel *out) {
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);uintptr_t seen[NR_REGISTRY_COUNT]={0};unsigned seen_count=0;
    if(!out) return FALSE;
    for(unsigned i=0;i<NR_REGISTRY_COUNT;++i) {
        uintptr_t at=base+0x7609B68u+(uintptr_t)i*16u;NrRegistrySlot *slot=&out->slot[i];
        if(!read_exact(at+8,&slot->initialized,1) || slot->initialized>1) return FALSE;
        if(!slot->initialized) continue;
        if(!read_exact(at,&slot->database,8)) return FALSE;
        if(!slot->database) continue;
        if(!ld_pointer(slot->database) || !ach_vt(slot->database,0x630EDB0u) ||
           !ach_vt(slot->database+0x38,0x631A318u)) return FALSE;
        BOOL alias=FALSE;for(unsigned j=0;j<seen_count;++j) if(seen[j]==slot->database) alias=TRUE;
        if(alias) continue;
        seen[seen_count++]=slot->database;
        LoadGameVector v={0};uintptr_t member[NR_DATABASE_LIMIT]={0};unsigned matches[NR_SCENARIO_COUNT]={0};
        if(!ld_vector(slot->database+0x98,NR_DATABASE_LIMIT,8,&v)) return FALSE;
        for(int32_t j=0;j<v.count;++j) {
            if(!read_exact(v.array+(uintptr_t)j*8,&member[j],8) || !ld_pointer(member[j])) return FALSE;
            for(unsigned s=0;s<NR_SCENARIO_COUNT;++s) if(member[j]==out->scenario[s].address) ++matches[s];
        }
        BOOL all=TRUE;for(unsigned s=0;s<NR_SCENARIO_COUNT;++s) if(matches[s]!=1) all=FALSE;
        if(all) {
            if(out->database) return FALSE;
            out->database=slot->database;out->database_vector=v;
            memcpy(out->database_member,member,(size_t)v.count*8);
        }
    }
    return out->database!=0;
}
static BOOL nr_skip_sample(NewGameRecommendedModel *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!read_exact(base+0x838BCA0u,&out->skip_setting,8) || !ld_pointer(out->skip_setting) ||
       !ach_vt(out->skip_setting,0x65C01A8u) || !read_exact(out->skip_setting+0xB0,&out->skip_requirement,1) ||
       out->skip_requirement>2) return FALSE;
    out->skip_field=out->skip_requirement==2?0xB8u:0xE8u;
    if(!read_exact(out->skip_setting+out->skip_field,&out->skip_descriptor,8) ||
       (out->skip_descriptor&~(uintptr_t)1)!=base+0x75C4980u) return FALSE;
    out->skip_representation=out->skip_setting+out->skip_field+8;
    if(out->skip_descriptor&1u) {
        if(!read_exact(out->skip_representation,&out->skip_pointer,8) || !ld_pointer(out->skip_pointer)) return FALSE;
        out->skip_representation=out->skip_pointer;
    }
    return read_exact(out->skip_representation,&out->skip,1) && out->skip<=1;
}
static BOOL nr_model_sample(const NewGameRecommendedLayout *layout,NewGameRecommendedModel *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),owner,manager,main_manager,single;
    NewGameRecommendedModel m={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));m.selected_index=-1;
    if(!layout || !ld_pointer(layout->view) ||
       !read_exact(base+0x8417994u,&m.type,4) || !m.type || !read_exact(base+0x8417844u,&m.scenario_type,4) || !m.scenario_type ||
       !read_exact(base+0x84179B8u,&m.main_type,4) || !m.main_type ||
       !ld_direct_record(layout->view,m.type,&m.data,&m.records,&m.record,&m.address,&m.record_count) ||
       !ach_vt(m.address,0x6329138u) || !ach_vt(m.address+0x10,0x6328830u) ||
       !read_exact(m.address+0x28,&owner,8) || owner!=layout->view || !ach_pdx_equals(m.address+0x40,"mainmenu_single_player") ||
       !read_exact(m.address+0x60,&m.manager,8) || !ld_pointer(m.manager) ||
       !ach_vt(m.manager,0x63289E8u) || !ach_vt(m.manager+0x60,0x6328858u) ||
       !read_exact(m.manager+8,&m.current,4) || m.current<0 || m.current>1 ||
       !read_exact(m.manager+0xC,&m.transition,4) || m.transition!=9 ||
       !read_exact(m.manager+0x10,&manager,8) || !ld_pointer(manager) ||
       !read_exact(m.manager+0x18,&single,8) || single!=m.address ||
       !read_exact(manager+0x28,&m.main_panel,8) || !ld_pointer(m.main_panel) ||
       !ach_vt(m.main_panel,UBER_WIDGET_VTABLE_RVA) || !object_name_is(m.main_panel,"mainmenu_panel") ||
       !ld_direct_record(m.main_panel,m.main_type,&m.main_data,&m.main_records,&m.main_record,&m.main,&m.main_record_count) ||
       m.main!=manager || !ach_vt(m.main,0x6328AA8u) || !ach_vt(m.main+0x10,0x6329508u) ||
       !ach_pdx_equals(m.main+0x40,"mainmenu_panel") ||
       !read_exact(m.main+0x60,&main_manager,8) || main_manager!=m.manager ||
       !read_exact(m.address+0x70,&m.selected,8) || !nr_skip_sample(&m)) return FALSE;
    m.view=layout->view;
    for(unsigned i=0;i<NR_SCENARIO_COUNT;++i) {
        if(!nr_plain_record(layout->scenario_container[i],m.scenario_type,&m.scenario[i]) ||
           !ach_vt(m.scenario[i].address,0x6739888u) || !ach_vt(m.scenario[i].address+0x60,0x673A140u) ||
           !read_exact(m.scenario[i].address+0x50,&m.scenario[i].id,4)) return FALSE;
        /* +50 jest kopiowane przy Select; nie dowiedziono unikalności ID.
         * Właściwa tożsamość listy wynika z pointera, supplied record i DB. */
        for(unsigned j=0;j<i;++j) if(m.scenario[j].address==m.scenario[i].address) return FALSE;
        if(m.selected==m.scenario[i].address) m.selected_index=(int32_t)i;
    }
    if(!nr_registry(&m)) return FALSE;
    if(m.selected) {
        if(m.selected_index<0 || !read_exact(m.address+0x68,&m.selected_id,4) ||
           m.selected_id!=m.scenario[m.selected_index].id) return FALSE;
    } else {
        /* +68 jest nieaktywnym, niezerowanym polem po SingleViewShow. */
        if(!read_exact(base+0x83B81C8u,&m.null_scenario,8) || !ld_pointer(m.null_scenario) ||
           !ach_vt(m.null_scenario,0x6311968u) || !ach_vt(m.null_scenario+0x60,0x631A720u)) return FALSE;
    }
    *out=m;return TRUE;
}
static BOOL nr_model(const NewGameRecommendedLayout *layout,NewGameRecommendedModel *out) {
    NewGameRecommendedModel a={0},b={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!nr_model_sample(layout,&a) || !nr_model_sample(layout,&b) || memcmp(&a,&b,sizeof(a))) return FALSE;
    *out=a;return TRUE;
}
static BOOL nr_alpha(uintptr_t view,BOOL active) { return ng_alpha(view,active); }
static BOOL nr_graph(const NewGameRecommendedLayout *l) {
    GuiTreeNode *q=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,NR_NODE_LIMIT*sizeof(*q));
    unsigned head=0,tail=1;BOOL ok=FALSE;
    if(!q) return FALSE;
    q[0]=(GuiTreeNode){l->view,l->layer,0};
    while(head<tail) {
        GuiTreeNode n=q[head++];uintptr_t p,c,children[256];uint32_t count=0;
        if(!read_exact(n.address+0xF0,&p,8) || p!=n.parent || !read_exact(n.address+0xE0,&c,8) || c!=l->context ||
           !gui_tree_children(n.address,children,&count) || count>NR_NODE_LIMIT-tail || (count && n.depth>=NR_DEPTH_LIMIT)) goto done;
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(q[j].address==children[i]) goto done;
            q[tail++]=(GuiTreeNode){children[i],n.address,n.depth+1};
        }
    }
    ok=tail==316;
done:HeapFree(GetProcessHeap(),0,q);return ok;
}
static BOOL nr_layout_state(const Menu *menu,uintptr_t view,BOOL active,NewGameRecommendedLayout *out) {
    NewGameRecommendedLayout l={0};NewGameRecommendedModel m={0};uintptr_t fresh=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!nr_find_checked(menu,&fresh) || fresh!=view || !view || !tool_dialogs_empty(&menu->found) ||
       !ld_flags(view,active?0x6020u:0x6038u) || !nr_alpha(view,active) ||
       !read_exact(view+0xE0,&l.context,8) || !ld_pointer(l.context) ||
       !read_exact(l.context+0xD8,&l.root,8) || !ach_vt(l.root,WIDGET_VTABLE_RVA) || !object_name_is(l.root,"_root_") ||
       !read_exact(view+0xF0,&l.layer,8) || !ach_vt(l.layer,WIDGET_VTABLE_RVA) || !object_name_is(l.layer,"_layer_") ||
       !linked_child(l.root,l.layer) || !linked_child(l.layer,view) ||
       !credits_parent_chain(view,l.context,l.root,active)) return FALSE;
    l.view=view;
    for(unsigned i=0;i<NR_SCENARIO_COUNT;++i) {
        l.scenario_container[i]=ach_child(view,i+6,13,UBER_WIDGET_VTABLE_RVA);
        l.outer_button[i]=ach_child(l.scenario_container[i],0,1,BUTTON_VTABLE_RVA);
        uintptr_t label=ach_child(l.outer_button[i],1,2,UBER_WIDGET_VTABLE_RVA),vbox=ach_child(label,0,1,0x630FE00u);
        for(unsigned variant=0;variant<2;++variant) {
            uintptr_t children[256];uint32_t count=0;
            l.inner_branch[i][variant]=ach_child(vbox,variant,4,UBER_WIDGET_VTABLE_RVA);
            uintptr_t card=ach_child(l.inner_branch[i][variant],0,2,UBER_WIDGET_VTABLE_RVA);
            l.inner_button[i][variant]=ach_child(card,1,2,BUTTON_VTABLE_RVA);
            if(!l.inner_branch[i][variant] || !l.inner_button[i][variant] ||
               !gui_tree_children(l.inner_button[i][variant],children,&count) || count) return FALSE;
        }
        uintptr_t names=ach_child(vbox,2,4,0x630FE00u);
        l.caption[i]=ach_child(names,1,4,TEXT_VTABLE_RVA);l.country_style[i]=ach_child(names,2,4,TEXT_VTABLE_RVA);
        if(!l.scenario_container[i] || !l.outer_button[i] || !l.caption[i] || !l.country_style[i]) return FALSE;
    }
    uintptr_t preload=ach_child(view,0,13,UBER_WIDGET_VTABLE_RVA);
    uintptr_t preload_inner=ach_child(preload,0,1,UBER_WIDGET_VTABLE_RVA);
    uintptr_t ui=ach_child(view,12,13,UBER_WIDGET_VTABLE_RVA),box=ach_child(ui,0,2,0x630FE00u);
    uintptr_t header=ach_child(box,0,3,UBER_WIDGET_VTABLE_RVA),row=ach_child(header,0,2,TESTER_ROW_VTABLE_RVA);
    l.title=ach_child(header,1,2,TEXT_VTABLE_RVA);l.back=ach_child(row,0,3,BUTTON_VTABLE_RVA);
    l.back_caption=ach_child(l.back,1,2,TEXT_VTABLE_RVA);l.any=ach_child(row,2,3,BUTTON_VTABLE_RVA);
    uintptr_t any_row=ach_child(l.any,0,2,TESTER_ROW_VTABLE_RVA);
    l.any_caption=ach_child(any_row,1,2,TEXT_VTABLE_RVA);l.play=ach_child(ui,1,2,BUTTON_VTABLE_RVA);
    l.play_caption=ach_child(l.play,0,1,TEXT_VTABLE_RVA);
    uintptr_t body=ach_child(box,1,3,TESTER_ROW_VTABLE_RVA),wrap=ach_child(body,0,3,0x630FE00u);
    uintptr_t detailwrap=ach_child(wrap,0,1,UBER_WIDGET_VTABLE_RVA);
    l.details=ach_child(detailwrap,0,1,UBER_WIDGET_VTABLE_RVA);
    uintptr_t detailbox=ach_child(l.details,0,2,0x630FE00u),flagbox=ach_child(detailbox,0,2,UBER_WIDGET_VTABLE_RVA);
    uintptr_t countryrow=ach_child(flagbox,0,5,TESTER_ROW_VTABLE_RVA);
    l.selected_name=ach_child(countryrow,2,4,TEXT_VTABLE_RVA);
    uintptr_t detailbody=ach_child(detailbox,1,2,0x630FE00u),inner=ach_child(detailbody,0,1,0x630FE00u);
    uintptr_t descwrap=ach_child(inner,1,5,0x630FE00u),stylewrap=ach_child(inner,2,5,0x630FE00u);
    uintptr_t descbox=ach_child(descwrap,0,1,0x630FE00u),stylebox=ach_child(stylewrap,0,1,0x630FE00u);
    l.description=ach_child(descbox,3,4,TEXT_VTABLE_RVA);l.style_description=ach_child(stylebox,3,4,TEXT_VTABLE_RVA);
    uintptr_t skiprow=ach_child(inner,4,5,TESTER_ROW_VTABLE_RVA);
    l.skip=ach_child(skiprow,0,2,BUTTON_VTABLE_RVA);l.skip_caption=ach_child(skiprow,1,2,TEXT_VTABLE_RVA);
    if(!l.title || !l.back || !l.back_caption || !l.any || !l.any_caption || !l.play || !l.play_caption ||
       !l.details || !l.selected_name || !l.description || !l.style_description || !l.skip || !l.skip_caption ||
       !preload_inner || (active && !ld_flags(preload_inner,0x4038u)) ||
       !object_name_is(l.back,"back_button") || !nr_graph(&l) || !nr_model(&l,&m) || m.current!=(active?1:0) ||
       m.main_panel!=menu->found.panel.address || !credits_parent_chain(m.main_panel,l.context,l.root,FALSE)) return FALSE;
    NewGameRecommendedScenario selected={0};
    if(!nr_plain_record(l.details,m.scenario_type,&selected) || selected.address!=(m.selected?m.selected:m.null_scenario)) return FALSE;
    /* The two physical targets belong to different visual variants. Select
     * the actually active target only after proving the same Scenario model.
     * On reverse/hidden reads keep both identities without requiring activity. */
    for(unsigned i=0;i<NR_SCENARIO_COUNT;++i) {
        unsigned variant=m.selected==m.scenario[i].address?1u:0u;
        l.button[i]=l.inner_button[i][variant];
        if(active && (!ld_flags(l.inner_branch[i][variant],0x4020u) || !ld_flags(l.button[i],0x2000u) ||
            !ld_flags(l.inner_branch[i][1u-variant],0x4038u) || !ld_flags(l.inner_button[i][1u-variant],0x2008u))) return FALSE;
    }
    if(active) {
        if(!credits_parent_chain(l.title,l.context,l.root,TRUE) || !credits_parent_chain(l.back,l.context,l.root,TRUE) ||
           !credits_parent_chain(l.any,l.context,l.root,TRUE)) return FALSE;
        for(unsigned i=0;i<NR_SCENARIO_COUNT;++i) if(!credits_parent_chain(l.button[i],l.context,l.root,TRUE) ||
            !credits_parent_chain(l.caption[i],l.context,l.root,TRUE) || !credits_parent_chain(l.country_style[i],l.context,l.root,TRUE)) return FALSE;
        if(m.selected) {
            if(!credits_parent_chain(l.details,l.context,l.root,TRUE) || !credits_parent_chain(l.play,l.context,l.root,TRUE) ||
               !credits_parent_chain(l.skip,l.context,l.root,TRUE)) return FALSE;
            for(unsigned i=0;i<3;++i) {
                uintptr_t group=ach_child(stylebox,i,4,UBER_WIDGET_VTABLE_RVA),r=ach_child(group,0,1,TESTER_ROW_VTABLE_RVA);
                uintptr_t text=ach_child(r,2,4,TEXT_VTABLE_RVA);
                if(text && credits_parent_chain(text,l.context,l.root,TRUE)) {if(l.style_name) return FALSE;l.style_name=text;}
            }
            if(!l.style_name) return FALSE;
        } else if(!ld_flags(l.details,0x6038u) || !ld_flags(l.play,0x4018u) || !ld_flags(l.skip,0x4008u)) return FALSE;
    }
    *out=l;return TRUE;
}
static BOOL nr_snapshot(const Menu *menu,uintptr_t view,NewGameRecommendedLayout *layout,NewGameRecommendedModel *model) {
    NewGameRecommendedLayout a={0},b={0};NewGameRecommendedModel x={0},y={0};
    if(!layout || !model) return FALSE;
    ZeroMemory(layout,sizeof(*layout));ZeroMemory(model,sizeof(*model));
    if(!nr_layout_state(menu,view,TRUE,&a) || !nr_model(&a,&x) || !nr_layout_state(menu,view,TRUE,&b) ||
       memcmp(&a,&b,sizeof(a)) || !nr_model(&b,&y) || memcmp(&x,&y,sizeof(x))) return FALSE;
    *layout=a;*model=x;return TRUE;
}
static BOOL nr_hidden(const Menu *menu,uintptr_t view,uintptr_t address) {
    uintptr_t fresh=0;NewGameRecommendedLayout l={0};NewGameRecommendedModel m={0};
    return view && address && nr_find_checked(menu,&fresh) && fresh==view && nr_layout_state(menu,fresh,FALSE,&l) &&
        nr_model(&l,&m) && m.address==address && m.current==0;
}
static BOOL nr_recognized(const Menu *menu) {
    uintptr_t view=0;NewGameRecommendedLayout l={0};NewGameRecommendedModel m={0};
    return nr_find_checked(menu,&view) && view && nr_snapshot(menu,view,&l,&m) && m.current==1;
}
static BOOL nr_document_load(const Menu *menu,uintptr_t view,NewGameRecommendedDocument *out) {
    NewGameRecommendedDocument d={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!nr_snapshot(menu,view,&d.layout,&d.model)) return FALSE;
    d.item[d.count++]=(NewGameRecommendedItem){NR_TITLE,0};
    for(unsigned i=0;i<NR_SCENARIO_COUNT;++i) d.item[d.count++]=(NewGameRecommendedItem){NR_SELECT,i};
    if(d.model.selected) {
        d.item[d.count++]=(NewGameRecommendedItem){NR_NAME,0};d.item[d.count++]=(NewGameRecommendedItem){NR_DESCRIPTION,0};
        d.item[d.count++]=(NewGameRecommendedItem){NR_STYLE,0};d.item[d.count++]=(NewGameRecommendedItem){NR_STYLE_DESCRIPTION,0};
        d.item[d.count++]=(NewGameRecommendedItem){NR_SKIP,0};
    }
    d.item[d.count++]=(NewGameRecommendedItem){NR_ANY,0};
    if(d.model.selected) d.item[d.count++]=(NewGameRecommendedItem){NR_PLAY,0};
    d.item[d.count++]=(NewGameRecommendedItem){NR_BACK,0};d.loaded=TRUE;*out=d;return TRUE;
}
static BOOL nr_document_items(const NewGameRecommendedDocument *doc);
static BOOL nr_document_current(const Menu *menu,const NewGameRecommendedDocument *doc) {
    NewGameRecommendedLayout l={0};NewGameRecommendedModel m={0};
    return nr_document_items(doc) && nr_snapshot(menu,doc->layout.view,&l,&m) &&
        !memcmp(&l,&doc->layout,sizeof(l)) && !memcmp(&m,&doc->model,sizeof(m));
}
static BOOL nr_document_items(const NewGameRecommendedDocument *doc) {
    NewGameRecommendedItem expected[NR_ITEM_LIMIT]={{0}};unsigned count=0;
    if(!doc || !doc->loaded) return FALSE;
    expected[count++]=(NewGameRecommendedItem){NR_TITLE,0};
    for(unsigned i=0;i<NR_SCENARIO_COUNT;++i) expected[count++]=(NewGameRecommendedItem){NR_SELECT,i};
    if(doc->model.selected) {
        expected[count++]=(NewGameRecommendedItem){NR_NAME,0};expected[count++]=(NewGameRecommendedItem){NR_DESCRIPTION,0};
        expected[count++]=(NewGameRecommendedItem){NR_STYLE,0};expected[count++]=(NewGameRecommendedItem){NR_STYLE_DESCRIPTION,0};
        expected[count++]=(NewGameRecommendedItem){NR_SKIP,0};
    }
    expected[count++]=(NewGameRecommendedItem){NR_ANY,0};
    if(doc->model.selected) expected[count++]=(NewGameRecommendedItem){NR_PLAY,0};
    expected[count++]=(NewGameRecommendedItem){NR_BACK,0};
    return doc->count==count && !memcmp(expected,doc->item,count*sizeof(expected[0]));
}
static BOOL nr_format(const NewGameRecommendedDocument *doc,unsigned index,WCHAR out[MAX_TESTER_SPEECH]) {
    WCHAR text[MAX_TESTER_SPEECH]={0},style[512]={0};NewGameRecommendedModel m={0};BOOL ok=FALSE;int n=0;
    if(!out) return FALSE;
    out[0]=0;
    if(!nr_document_items(doc) || index>=doc->count ||
       !nr_model(&doc->layout,&m) || memcmp(&m,&doc->model,sizeof(m)) || m.current!=1 ||
       !ld_flags(doc->layout.view,0x6020u) || !nr_alpha(doc->layout.view,TRUE)) goto done;
    NewGameRecommendedItem item=doc->item[index];uintptr_t widget=0;
    if(item.kind==NR_SELECT) {
        if(item.index>=NR_SCENARIO_COUNT) goto done;
        widget=doc->layout.caption[item.index];
        if(!credits_parent_chain(doc->layout.country_style[item.index],doc->layout.context,doc->layout.root,TRUE) ||
           !ca_widget_text(doc->layout.country_style[item.index],style,512,FALSE) ||
           !ng_plain_rich_text(style,512)) goto done;
    } else if(item.index) goto done;
    else if(item.kind==NR_TITLE) widget=doc->layout.title;
    else if(item.kind==NR_BACK) widget=doc->layout.back_caption;
    else if(item.kind==NR_ANY) widget=doc->layout.any_caption;
    else if(m.selected) {
        if(item.kind==NR_SKIP) widget=doc->layout.skip_caption;
        else if(item.kind==NR_PLAY) widget=doc->layout.play_caption;
        else if(item.kind==NR_NAME) widget=doc->layout.selected_name;
        else if(item.kind==NR_DESCRIPTION) widget=doc->layout.description;
        else if(item.kind==NR_STYLE) widget=doc->layout.style_name;
        else if(item.kind==NR_STYLE_DESCRIPTION) widget=doc->layout.style_description;
    }
    if(!widget || !credits_parent_chain(widget,doc->layout.context,doc->layout.root,TRUE) ||
       !ca_widget_text(widget,text,MAX_TESTER_SPEECH,FALSE) ||
       !ng_plain_rich_text(text,MAX_TESTER_SPEECH)) goto done;
    if(item.kind==NR_DESCRIPTION || item.kind==NR_STYLE_DESCRIPTION) {wcscpy(out,text);ok=TRUE;goto done;}
    if(item.kind==NR_TITLE || item.kind==NR_NAME || item.kind==NR_STYLE) n=swprintf(out,MAX_TESTER_SPEECH,L"Nagłówek. %ls",text);
    else if(item.kind==NR_SELECT) n=swprintf(out,MAX_TESTER_SPEECH,L"Kraj. %ls. %ls. %ls. Enter wybiera kraj; nie rozpoczyna kampanii.",
        text,style,m.selected==m.scenario[item.index].address?L"Wybrany":L"Niewybrany");
    else if(item.kind==NR_SKIP) n=swprintf(out,MAX_TESTER_SPEECH,
        L"Pole wyboru. %ls. %ls. Spacja lub Enter zmienia opcję i zapisuje ustawienie.",text,m.skip?L"Zaznaczone":L"Niezaznaczone");
    else if(item.kind==NR_PLAY) n=swprintf(out,MAX_TESTER_SPEECH,L"Przycisk. %ls. Rozpoczyna grę wybranym krajem; wymagany drugi Enter.",text);
    else if(item.kind==NR_ANY) n=swprintf(out,MAX_TESTER_SPEECH,L"Przycisk. %ls. Drugi Enter potwierdza dalsze przejście.",text);
    else n=swprintf(out,MAX_TESTER_SPEECH,L"Przycisk. %ls. Enter lub Escape wraca do menu.",text);
    ok=n>0 && (unsigned)n<MAX_TESTER_SPEECH;
done:SecureZeroMemory(text,sizeof(text));SecureZeroMemory(style,sizeof(style));if(!ok) out[0]=0;return ok;
}
#endif
