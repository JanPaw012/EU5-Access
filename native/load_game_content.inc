#ifndef EU5ACCESS_LOAD_GAME_CONTENT
#define EU5ACCESS_LOAD_GAME_CONTENT
/* Actual frontend Load view, not the standalone mainmenu_load_window leaf.
 * Layout and reverse flags: PID30004. Typed identities/offsets: targeted
 * Ghidra and independent instructions for exact EXE C0DB...3683EF.
 * Reads only GUI/model metadata and the public Back caption. No save paths,
 * label payloads, native getters, loading/deletion callbacks or hooks.
 * Nonempty lists remain explicitly unsupported until live row verification.
 */
#define LD_NODE_LIMIT 2048u
#define LD_DEPTH_LIMIT 32u
#define LD_GROUP_LIMIT 256u
#define LD_SAVE_LIMIT 4096u
#define LD_ITEM_LIMIT 2u
enum { LD_INFO,LD_GROUP,LD_SAVE,LD_BACK };
typedef struct LoadGameLayout {
    uintptr_t view,inner,container,back,caption,context,root,grid[2];
} LoadGameLayout;
typedef struct LoadGameModel {
    uintptr_t address,list,inner;
    uintptr_t data,records,record,list_data,list_records,list_record,load_record,inner_front_record;
    uintptr_t groups,job,worker;
    uint32_t type,list_type,load_type,group_type,save_type,worker_phase;
    int32_t record_count,list_record_count,group_count,group_capacity,blocking,total_saves;
    unsigned char pending,disabled;
    BOOL enabled;
} LoadGameModel;
typedef struct LoadGameItem { unsigned kind; } LoadGameItem;
typedef struct LoadGameDocument {
    LoadGameLayout layout;
    LoadGameModel model;
    LoadGameItem item[LD_ITEM_LIMIT];
    unsigned count;
    BOOL loaded,busy,empty,incomplete;
} LoadGameDocument;
typedef struct LoadGameVector {
    uintptr_t array;
    int32_t capacity,count;
} LoadGameVector;

static BOOL ld_pointer(uintptr_t p) {
    return p>=0x10000u && p<=0x00007FFFFFFFFFFFULL && !(p&7u);
}
static BOOL ld_vector(uintptr_t field,unsigned limit,unsigned stride,LoadGameVector *out) {
    LoadGameVector first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(field) || !stride ||
       !read_exact(field,&first.array,8) || !read_exact(field+8,&first.capacity,4) ||
       !read_exact(field+12,&first.count,4) || first.count<0 || first.capacity<first.count ||
       (unsigned)first.count>limit || first.capacity>4096 ||
       (first.count && (!ld_pointer(first.array) || first.array>UINTPTR_MAX-(uintptr_t)first.count*stride)) ||
       !read_exact(field,&second.array,8) || !read_exact(field+8,&second.capacity,4) ||
       !read_exact(field+12,&second.count,4) || memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first; return TRUE;
}
/* Only direct tag1/final1 records. tag0, tag2 and tag3 are not resolved here,
 * and overlapping getter data on a direct record is never called. */
static BOOL ld_direct_record(uintptr_t widget,uint32_t type,uintptr_t *data_out,
                             uintptr_t *array_out,uintptr_t *record_out,uintptr_t *model_out,
                             int32_t *count_out) {
    uintptr_t data=0,again=0,record=0,model=0; LoadGameVector vector={0},repeat={0};
    if(!type || !data_out || !array_out || !record_out || !model_out || !count_out) return FALSE;
    *data_out=*array_out=*record_out=*model_out=0; *count_out=0;
    if(!read_exact(widget+0xE8,&data,8) || !ld_pointer(data) ||
       !ld_vector(data+0x90,32,0x40,&vector)) return FALSE;
    for(int32_t i=0;i<vector.count;++i) {
        uintptr_t at=vector.array+(uintptr_t)i*0x40u,value=0;
        uint32_t current_type=0; unsigned char tag=0,final=0;
        if(!read_exact(at+0x38,&current_type,4)) return FALSE;
        if(current_type!=type) continue;
        if(record || !read_exact(at+0x30,&tag,1) || tag!=1 ||
           !read_exact(at+0x3C,&final,1) || final!=1 || !read_exact(at,&value,8) ||
           !ld_pointer(value)) return FALSE;
        record=at; model=value;
    }
    uint32_t current_type=0; unsigned char tag=0,final=0;
    if(!record || !read_exact(widget+0xE8,&again,8) || again!=data ||
       !ld_vector(data+0x90,32,0x40,&repeat) || memcmp(&vector,&repeat,sizeof(vector)) ||
       !read_exact(record,&again,8) || again!=model || !read_exact(record+0x38,&current_type,4) || current_type!=type ||
       !read_exact(record+0x30,&tag,1) || tag!=1 || !read_exact(record+0x3C,&final,1) || final!=1) return FALSE;
    *data_out=data; *array_out=vector.array; *record_out=record; *model_out=model; *count_out=vector.count;
    return TRUE;
}
static BOOL ld_model(const LoadGameLayout *layout,LoadGameModel *out);
static BOOL ld_layout_state(const Menu *menu,uintptr_t view,BOOL active,LoadGameLayout *out);

static BOOL ld_find_view_checked(const Menu *menu,uintptr_t *out) {
    uintptr_t found=0;
    if(!out) return FALSE;
    *out=0;
    if(!menu || !menu->root_snapshot || !gui_roots_match_found(&menu->found)) return FALSE;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t layers[256]; uint32_t count=0;
        if(!gui_tree_children(menu->found.tool_dialogs[r].parent,layers,&count)) return FALSE;
        for(unsigned i=0;i<count;++i) if(object_name_is(layers[i],"_layer_")) {
            uintptr_t children[256]; uint32_t n=0;
            if(!gui_tree_children(layers[i],children,&n)) return FALSE;
            for(unsigned j=0;j<n;++j) if(ach_vt(children[j],UBER_WIDGET_VTABLE_RVA) &&
                object_name_is(children[j],"mainmenu_load")) {
                if(found) return FALSE;
                found=children[j];
            }
        }
    }
    if(!gui_roots_match_found(&menu->found)) return FALSE;
    *out=found;return TRUE;
}
static uintptr_t ld_find_view(const Menu *menu) {
    uintptr_t view=0;return ld_find_view_checked(menu,&view)?view:0;
}
static BOOL ld_flags(uintptr_t at,uint32_t expected) {
    uint32_t raw=0,again=0;
    return read_exact(at+0xD8,&raw,4) && (raw&0xFFFFFu)==expected &&
        read_exact(at+0xD8,&again,4) && (again&0xFFFFFu)==expected;
}
static BOOL ld_under(uintptr_t at,uintptr_t ancestor,uintptr_t context) {
    uintptr_t visited[LD_DEPTH_LIMIT]; unsigned depth=0;
    while(at && depth<LD_DEPTH_LIMIT) {
        uintptr_t parent=0,ctx=0;
        for(unsigned i=0;i<depth;++i) if(visited[i]==at) return FALSE;
        visited[depth++]=at;
        if(!read_exact(at+0xE0,&ctx,8) || ctx!=context) return FALSE;
        if(at==ancestor) return TRUE;
        if(!read_exact(at+0xF0,&parent,8) || !parent || !linked_child(parent,at)) return FALSE;
        at=parent;
    }
    return FALSE;
}
static BOOL ld_layout_state(const Menu *menu,uintptr_t view,BOOL active,LoadGameLayout *out) {
    LoadGameLayout l={0}; GuiTreeNode *queue=NULL; unsigned head=0,tail=1,grids=0; BOOL ok=FALSE;
    uintptr_t layer=0,parent=0,children[256]; uint32_t count=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!menu || !menu->root_snapshot || !gui_roots_match_found(&menu->found) || !tool_dialogs_empty(&menu->found) ||
       ld_find_view(menu)!=view || !ach_vt(view,UBER_WIDGET_VTABLE_RVA) ||
       !object_name_is(view,"mainmenu_load") || !ld_flags(view,active?0x6020u:0x6038u) ||
       !read_exact(view+0xE0,&l.context,8) || !l.context ||
       !read_exact(l.context+0xD8,&l.root,8) || !object_name_is(l.root,"_root_") ||
       !read_exact(view+0xF0,&layer,8) || !ach_vt(layer,WIDGET_VTABLE_RVA) || !object_name_is(layer,"_layer_") ||
       !read_exact(layer+0xF0,&parent,8) || parent!=l.root ||
       !linked_child(l.root,layer) || !linked_child(layer,view)) return FALSE;
    unsigned roots=0;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) if(menu->found.tool_dialogs[i].parent==l.root) ++roots;
    if(roots!=1) return FALSE;
    l.view=view;
    queue=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,LD_NODE_LIMIT*sizeof(*queue));
    if(!queue) return FALSE;
    queue[0]=(GuiTreeNode){view,layer,0};
    while(head<tail) {
        GuiTreeNode node=queue[head++]; uintptr_t at=node.address,vt=0,ctx=0,owner=0;
        if(!read_exact(at,&vt,8) || !read_exact(at+0xE0,&ctx,8) || ctx!=l.context ||
           !read_exact(at+0xF0,&owner,8) || owner!=node.parent ||
           !gui_tree_children(at,children,&count) || count>LD_NODE_LIMIT-tail ||
           (count && node.depth>=LD_DEPTH_LIMIT)) goto done;
        if(vt==(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA && object_name_is(at,"load_window_container")) {
            if(l.container) goto done;
            l.container=at;
        }
        if(vt==(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA && object_name_is(at,"mainmenu_load_window")) {
            if(l.inner) goto done;
            l.inner=at;
        }
        if(vt==(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA && object_name_is(at,"back_button")) {
            if(l.back) goto done;
            l.back=at;
        }
        if(vt==(uintptr_t)GetModuleHandleW(NULL)+0x630FE00u && object_name_is(at,"savegame_grid")) {
            if(grids>=2) goto done;
            l.grid[grids++]=at;
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].address==children[i]) goto done;
            queue[tail++]=(GuiTreeNode){children[i],at,node.depth+1};
        }
    }
    if(!l.container || !l.inner || !l.back || grids!=2 ||
       !read_exact(l.inner+0xF0,&parent,8) || parent!=l.container || !linked_child(l.container,l.inner) ||
       !ld_flags(l.container,active?0x24020u:0x24028u) ||
       !ld_flags(l.inner,active?0x6020u:0x6038u) || !ld_flags(l.back,active?0x4000u:0x4008u) ||
       !ld_under(l.grid[0],l.inner,l.context) || !ld_under(l.grid[1],l.inner,l.context) ||
       !gui_tree_children(l.back,children,&count) || count!=1 || !ach_vt(children[0],TEXT_VTABLE_RVA)) goto done;
    l.caption=children[0];
    if(!credits_parent_chain(view,l.context,l.root,active) ||
       !credits_parent_chain(l.inner,l.context,l.root,active) ||
       !credits_parent_chain(l.back,l.context,l.root,active) ||
       !gui_roots_match_found(&menu->found) || ld_find_view(menu)!=view) goto done;
    *out=l; ok=TRUE;
done:
    HeapFree(GetProcessHeap(),0,queue); return ok;
}
static BOOL ld_layout(const Menu *menu,uintptr_t view,LoadGameLayout *out) {
    return ld_layout_state(menu,view,TRUE,out);
}

/* The vectors are fully metadata-checked. Labels, descriptor contents and
 * dates are deliberately not read until a nonempty live row is confirmed. */
static BOOL ld_group_metadata(const LoadGameVector *groups,int32_t *total_out) {
    uintptr_t members[LD_GROUP_LIMIT]; uint32_t ids[LD_GROUP_LIMIT]; int32_t total=0;
    if(!groups || !total_out) return FALSE;
    *total_out=0;
    for(int32_t i=0;i<groups->count;++i) {
        uintptr_t group=0,again=0; uint32_t id=0,id_again=0; unsigned char selected=0,selected_again=0;
        LoadGameVector items={0},repeat={0};
        if(!read_exact(groups->array+(uintptr_t)i*8,&group,8) || !ach_vt(group,0x642C528u) ||
           !ld_vector(group+0x70,LD_SAVE_LIMIT,0x80,&items) || !items.count ||
           !read_exact(group+0x88,&id,4) || !read_exact(group+0x8C,&selected,1) || selected>1 ||
           items.count>(int32_t)LD_SAVE_LIMIT-total) return FALSE;
        for(int32_t j=0;j<i;++j) if(members[j]==group || ids[j]==id) return FALSE;
        members[i]=group; ids[i]=id;
        for(int32_t j=0;j<items.count;++j) {
            uintptr_t item=items.array+(uintptr_t)j*0x80u,descriptor=0,repeat_descriptor=0;
            uint32_t item_id=0,repeat_id=0; unsigned char item_selected=0,repeat_selected=0;
            if(!read_exact(item+0x60,&descriptor,8) || !ld_pointer(descriptor) ||
               !read_exact(item+0x68,&item_id,4) || !read_exact(item+0x6C,&item_selected,1) || item_selected>1 ||
               !read_exact(item+0x60,&repeat_descriptor,8) || descriptor!=repeat_descriptor ||
               !read_exact(item+0x68,&repeat_id,4) || item_id!=repeat_id ||
               !read_exact(item+0x6C,&repeat_selected,1) || item_selected!=repeat_selected) return FALSE;
        }
        if(!read_exact(groups->array+(uintptr_t)i*8,&again,8) || again!=group || !ach_vt(group,0x642C528u) ||
           !ld_vector(group+0x70,LD_SAVE_LIMIT,0x80,&repeat) || memcmp(&items,&repeat,sizeof(items)) ||
           !read_exact(group+0x88,&id_again,4) || id!=id_again ||
           !read_exact(group+0x8C,&selected_again,1) || selected!=selected_again) return FALSE;
        total+=items.count;
    }
    *total_out=total; return TRUE;
}
static BOOL ld_model_sample(const LoadGameLayout *layout,LoadGameModel *out) {
    LoadGameModel m={0}; const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    const unsigned global[5]={0x8417904u,0x8427318u,0x84273E0u,0x8350924u,0x8355E24u};
    uint32_t type[5]={0},again_type=0; uintptr_t owner=0,container=0,list=0,inner=0;
    uintptr_t duplicate_data=0,duplicate_array=0,duplicate_record=0,duplicate_model=0;
    int32_t duplicate_count=0; LoadGameVector groups={0},repeat={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!layout || !layout->view || !layout->inner || !layout->container) return FALSE;
    for(unsigned i=0;i<5;++i) {
        if(!read_exact(base+global[i],&type[i],4) || !type[i]) return FALSE;
        for(unsigned j=0;j<i;++j) if(type[i]==type[j]) return FALSE;
    }
    m.type=type[0]; m.list_type=type[1]; m.load_type=type[2]; m.group_type=type[3]; m.save_type=type[4]; m.inner=layout->inner;
    if(!ld_direct_record(layout->view,m.type,&m.data,&m.records,&m.record,&m.address,&m.record_count) ||
       !ach_vt(m.address,0x6328FF8u) || !ach_vt(m.address+0x10,0x6329CD0u) ||
       !read_exact(m.address+0x28,&owner,8) || owner!=layout->view ||
       !ach_pdx_equals(m.address+0x40,"mainmenu_load") ||
       !read_exact(m.address+0x68,&container,8) || container!=layout->container ||
       !read_exact(m.address+0x70,&list,8) || !ld_pointer(list) ||
       !ld_direct_record(layout->inner,m.list_type,&m.list_data,&m.list_records,&m.list_record,&m.list,&m.list_record_count) ||
       m.list!=list || !ach_vt(m.list,0x642C8D0u) || !ach_vt(m.list+0x10,0x642C898u) ||
       !read_exact(m.list+0x28,&inner,8) || inner!=layout->inner ||
       !ld_direct_record(layout->inner,m.load_type,&duplicate_data,&duplicate_array,&m.load_record,&duplicate_model,&duplicate_count) ||
       duplicate_model!=m.list || duplicate_data!=m.list_data || duplicate_array!=m.list_records || duplicate_count!=m.list_record_count ||
       !ld_direct_record(layout->inner,m.type,&duplicate_data,&duplicate_array,&m.inner_front_record,&duplicate_model,&duplicate_count) ||
       duplicate_model!=m.address || duplicate_data!=m.list_data || duplicate_array!=m.list_records || duplicate_count!=m.list_record_count ||
       !ld_vector(m.list+0x168,LD_GROUP_LIMIT,8,&groups) ||
       !read_exact(m.list+0x18B,&m.pending,1) || m.pending>1 ||
       !read_exact(m.list+0x189,&m.disabled,1) || m.disabled>1 ||
       !read_exact(m.list+0x1A0,&m.blocking,4) || !read_exact(m.list+0x180,&m.job,8)) return FALSE;
    m.groups=groups.array; m.group_count=groups.count; m.group_capacity=groups.capacity;
    if(m.job && (!ld_pointer(m.job) || !read_exact(m.job+0x18,&m.worker,8))) return FALSE;
    if(m.worker && (!ld_pointer(m.worker) || !read_exact(m.worker+0x60,&m.worker_phase,4))) return FALSE;
    m.enabled=m.blocking<1 && !m.pending && !m.disabled && (!m.job || !m.worker || m.worker_phase==2 || m.worker_phase==3);
    if(!ld_group_metadata(&groups,&m.total_saves) || !ld_vector(m.list+0x168,LD_GROUP_LIMIT,8,&repeat) ||
       memcmp(&groups,&repeat,sizeof(groups))) return FALSE;
    for(unsigned i=0;i<5;++i)
        if(!read_exact(base+global[i],&again_type,4) || type[i]!=again_type) return FALSE;
    /* ld_model calls this twice, including exact record and owner links. */
    (void)duplicate_record;
    *out=m; return TRUE;
}
static BOOL ld_model(const LoadGameLayout *layout,LoadGameModel *out) {
    LoadGameModel first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_model_sample(layout,&first) || !ld_model_sample(layout,&second) || memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first; return TRUE;
}
#ifdef EU5ACCESS_READONLY_RESEARCH
static BOOL ld_active_view(const Menu *menu,uintptr_t view,BOOL active) {
    LoadGameLayout layout={0}; LoadGameModel model={0};
    return ld_layout_state(menu,view,active,&layout) && ld_model(&layout,&model);
}
#endif
static BOOL ld_snapshot(const Menu *menu,uintptr_t view,LoadGameLayout *layout,LoadGameModel *model) {
    LoadGameLayout first={0},second={0}; LoadGameModel before={0},after={0};
    if(!layout || !model) return FALSE;
    ZeroMemory(layout,sizeof(*layout)); ZeroMemory(model,sizeof(*model));
    if(!ld_layout(menu,view,&first) || !ld_model(&first,&before) ||
       !ld_layout(menu,view,&second) || memcmp(&first,&second,sizeof(first)) ||
       !ld_model(&second,&after) || memcmp(&before,&after,sizeof(before))) return FALSE;
    *layout=first; *model=before; return TRUE;
}
static BOOL ld_hidden(const Menu *menu,uintptr_t view,uintptr_t address,uintptr_t list) {
    LoadGameLayout layout={0}; LoadGameModel model={0};
    /* Locate the current physical graph before touching any prior UI address. */
    return view && address && list && ld_find_view(menu)==view &&
        ld_layout_state(menu,view,FALSE,&layout) && ld_model(&layout,&model) &&
        model.address==address && model.list==list;
}
static BOOL ld_document_load(const Menu *menu,uintptr_t view,LoadGameDocument *out) {
    LoadGameDocument d={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_snapshot(menu,view,&d.layout,&d.model)) return FALSE;
    d.busy=d.model.pending || !d.model.enabled;
    d.empty=!d.busy && d.model.group_count==0;
    d.incomplete=!d.busy && d.model.group_count>0;
    d.item[0].kind=LD_INFO; d.item[1].kind=LD_BACK; d.count=2; d.loaded=TRUE;
    *out=d; return TRUE;
}
static BOOL ld_document_current(const Menu *menu,const LoadGameDocument *doc) {
    LoadGameLayout l={0}; LoadGameModel m={0};
    return doc && doc->loaded && ld_snapshot(menu,doc->layout.view,&l,&m) &&
        !memcmp(&doc->layout,&l,sizeof(l)) && !memcmp(&doc->model,&m,sizeof(m));
}
static BOOL ld_format(const LoadGameDocument *doc,unsigned index,WCHAR out[MAX_TESTER_SPEECH]) {
    LoadGameModel fresh={0};
    if(!out) return FALSE;
    out[0]=0;
    if(!doc || !doc->loaded || index>=doc->count || doc->count!=2 || doc->item[1].kind!=LD_BACK ||
       !ld_model(&doc->layout,&fresh) || memcmp(&doc->model,&fresh,sizeof(fresh)) ||
       !ld_flags(doc->layout.view,0x6020u) || !ld_flags(doc->layout.inner,0x6020u) ||
       !ld_flags(doc->layout.back,0x4000u) ||
       !credits_parent_chain(doc->layout.back,doc->layout.context,doc->layout.root,TRUE)) return FALSE;
    if(doc->item[index].kind==LD_BACK) {
        WCHAR caption[256]={0};
        if(!ca_widget_text(doc->layout.caption,caption,256,FALSE)) return FALSE;
        int n=swprintf(out,MAX_TESTER_SPEECH,L"Przycisk. %ls. Enter wraca do menu.",caption);
        SecureZeroMemory(caption,sizeof(caption));
        return n>0 && (unsigned)n<MAX_TESTER_SPEECH;
    }
    if(doc->item[index].kind!=LD_INFO) return FALSE;
    if(doc->busy) wcscpy(out,L"Wczytywanie zapisów. Lista nie jest jeszcze gotowa.");
    else if(doc->empty) wcscpy(out,L"Brak zapisów do wczytania.");
    else if(doc->incomplete) {
        int n=swprintf(out,MAX_TESTER_SPEECH,L"Liczba rozgrywek: %d. Liczba zapisów: %d. Odczyt wpisów tej listy nie jest jeszcze obsługiwany. Wstecz jest dostępny na końcu listy.",
            doc->model.group_count,doc->model.total_saves);
        return n>0 && (unsigned)n<MAX_TESTER_SPEECH;
    } else return FALSE;
    return TRUE;
}
#endif
