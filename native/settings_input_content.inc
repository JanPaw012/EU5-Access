#ifndef EU5ACCESS_SETTINGS_INPUT_CONTENT
#define EU5ACCESS_SETTINGS_INPUT_CONTENT
/* Exact-build, read-only input graph. No getters, game calls or filenames in
 * reports. Evidence: settings-input-contract-20261003.md and the independent
 * active/hidden popup measurements. Include after settings_content.inc. */
#define SI_ACTION_LIMIT 256u
#define SI_GLOBAL_ACTION_LIMIT 4096u
enum { SI_CANCEL,SI_CLEAR,SI_CONFIRM,SI_BUTTON_COUNT };
typedef struct StInputValue {
    unsigned char present; int32_t type; unsigned char payload[36];
} StInputValue;
typedef struct StInputStamp {
    uintptr_t wrapper,grid,flow,action,array,provider,datasource;
    int32_t count,capacity; unsigned index,slot;
    unsigned char present; signed char tag; unsigned char bytes[44];
} StInputStamp;
typedef struct StInputPopup {
    uintptr_t window,model,context,root,title,body,warning,button[3],caption[3];
    BOOL loaded,enabled[3]; WCHAR text[3][1024],label[3][256];
} StInputPopup;
typedef struct StInputGlobal {
    uintptr_t profile,array,action;
    int32_t count,capacity; uint32_t id; unsigned index;
} StInputGlobal;

/* The GUI vectors contain action copies. Native capture resolves the actual
 * current profile by action ID (350FAB0/2E4B8E0), never by a GUI-copy address. */
static BOOL st_input_find_id(uintptr_t array,int32_t count,uint32_t id,uintptr_t *out,unsigned *index) {
    uintptr_t found=0;unsigned at=0;
    if(!out) return FALSE;
    *out=0;if(index) *index=0;
    if(!array || count<0 || (unsigned)count>SI_GLOBAL_ACTION_LIMIT ||
       array>UINTPTR_MAX-(uintptr_t)count*0xB8u) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uint32_t current;
        if(!read_exact(array+(uintptr_t)i*0xB8u,&current,4)) return FALSE;
        if(current==id) {
            if(found) return FALSE;
            found=array+(uintptr_t)i*0xB8u;at=(unsigned)i;
        }
    }
    if(!found) return FALSE;
    *out=found;if(index) *index=at;return TRUE;
}
static BOOL st_input_global_sample(uintptr_t source,StInputGlobal *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),again,array;int32_t capacity,count;uint32_t id;
    StInputGlobal a={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!source || !read_exact(source,&a.id,4) || !read_exact(base+0x83FF680u,&a.profile,8) ||
       !a.profile || a.profile>UINTPTR_MAX-0x30u || !read_exact(a.profile+0x20,&a.array,8) ||
       !read_exact(a.profile+0x28,&a.capacity,4) || !read_exact(a.profile+0x2C,&a.count,4) ||
       a.capacity<a.count || a.capacity<0 || (unsigned)a.capacity>SI_GLOBAL_ACTION_LIMIT ||
       !st_input_find_id(a.array,a.count,a.id,&a.action,&a.index) ||
       !read_exact(source,&id,4) || id!=a.id || !read_exact(base+0x83FF680u,&again,8) || again!=a.profile ||
       !read_exact(a.profile+0x20,&array,8) || array!=a.array ||
       !read_exact(a.profile+0x28,&capacity,4) || capacity!=a.capacity ||
       !read_exact(a.profile+0x2C,&count,4) || count!=a.count) return FALSE;
    *out=a;return TRUE;
}
static BOOL st_input_global_action(uintptr_t source,uintptr_t *actual,uint32_t *id) {
    StInputGlobal a,b;
    if(actual) *actual=0;
    if(id) *id=0;
    if(!actual || !id) return FALSE;
    if(!st_input_global_sample(source,&a) || !st_input_global_sample(source,&b) || memcmp(&a,&b,sizeof(a))) return FALSE;
    *actual=a.action;*id=a.id;return TRUE;
}

static BOOL st_input_member(uintptr_t array,int32_t count,uintptr_t action,unsigned *index) {
    if(!array || count<0 || (unsigned)count>SI_ACTION_LIMIT ||
       array>UINTPTR_MAX-(uintptr_t)count*0xB8u || action<array) return FALSE;
    uintptr_t delta=action-array;
    if(delta%0xB8u || delta/0xB8u>=(uintptr_t)count) return FALSE;
    if(index) *index=(unsigned)(delta/0xB8u);
    return TRUE;
}
static BOOL st_input_variant(uintptr_t record,uintptr_t *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),header,payload,representation,value,again,repeat;
    if(!out) return FALSE;
    *out=0;
    if(!record || record>UINTPTR_MAX-16u || !read_exact(record,&header,8) ||
       (header&~(uintptr_t)1)!=base+0x75F34B0u || !read_exact(record+8,&payload,8)) return FALSE;
    representation=(header&1u)?payload:record+8;
    if(!representation || !read_exact(representation,&value,8) || !value ||
       !read_exact(record,&again,8) || again!=header || !read_exact(record+8,&repeat,8) || repeat!=payload ||
       !read_exact(representation,&again,8) || again!=value) return FALSE;
    *out=value;return TRUE;
}
static BOOL st_input_setting_record(uintptr_t widget,uintptr_t expected) {
    uintptr_t data,array,at,getter,again; int32_t count,repeat; unsigned matches=0;
    if(!read_exact(widget+0xE8,&data,8) || !data ||
       !ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t r=array+64u*(uintptr_t)i;uint32_t type;unsigned char tag,supplied;
        if(!read_exact(r+0x38,&type,4)) return FALSE;
        if(type!=1493) continue;
        if(++matches!=1 || !read_exact(r+0x30,&tag,1) || tag!=3 ||
           !read_exact(r+0x3C,&supplied,1) || supplied!=1 || !read_exact(r+0x28,&getter,8) ||
           getter!=(uintptr_t)GetModuleHandleW(NULL)+0x2BA7010u ||
           !st_input_variant(r,&at) || at!=expected) return FALSE;
    }
    return matches==1 && read_exact(widget+0xE8,&again,8) && again==data &&
        ach_vector(data+0x90,32,64,&again,&repeat) && again==array && repeat==count;
}
static BOOL st_input_source(const SettingsDocument *doc,const SettingsItem *item,
                            uintptr_t wrapper,StInputStamp *out) {
    SettingsModel model={0};uintptr_t setting,entry;StInputStamp stamp={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !item || !st_model(&doc->layout,&model) || model.address!=doc->model.address ||
       model.selected!=item->page || !st_member(item->page+0x20,ST_GROUP_LIMIT,item->group,NULL) ||
       !st_member(item->group+0x48,ST_ENTRY_LIMIT,item->entry,NULL) ||
       !read_exact(item->entry+0x30,&setting,8) || setting!=item->setting || !ach_vt(setting,0x65C0630u) ||
       !wrapper || !ach_vt(wrapper,0x656D6E8u) || !object_name_is(wrapper,"setting_input_binding") ||
       !st_record(wrapper,1532,1,&entry) || entry!=item->entry ||
       !st_input_setting_record(wrapper,setting) || !st_attached(&doc->layout,wrapper)) return FALSE;
    stamp.wrapper=wrapper;stamp.grid=ach_child(wrapper,0,1,0x656BE68u);
    if(!stamp.grid || !object_name_is(stamp.grid,"setting_input_actions_gridbox") ||
       !ach_vector(setting+0x130,SI_ACTION_LIMIT,0xB8,&stamp.array,&stamp.count) ||
       !read_exact(setting+0x138,&stamp.capacity,4) || stamp.capacity<stamp.count || stamp.capacity>4096 ||
       !read_exact(stamp.grid+0x378,&stamp.provider,8) || !stamp.provider ||
       !read_exact(stamp.provider,&stamp.datasource,8) || !stamp.datasource ||
       !ach_vt(stamp.datasource,0x65101E8u)) return FALSE;
    uintptr_t source;unsigned char reverse;
    if(!read_exact(stamp.datasource+0xD8,&source,8) || source!=setting+0x130 ||
       !read_exact(stamp.datasource+0xE0,&reverse,1) || reverse) return FALSE;
    *out=stamp;return TRUE;
}
/* Normalize only the live union branch. Inactive storage is not identity. */
static BOOL st_input_slot_state(uintptr_t action,unsigned slot,StInputStamp *out) {
    uintptr_t field;unsigned char present; signed char tag;
    if(!out || !action || slot>2 || action>UINTPTR_MAX-0xB8u) return FALSE;
    field=action+0x34u+0x2Cu*slot;
    ZeroMemory(out->bytes,sizeof(out->bytes));out->present=0;out->tag=-1;out->slot=slot;
    if(!read_exact(field+0x28,&present,1) || present>1) return FALSE;
    out->present=present;
    if(!present) return TRUE;
    if(!read_exact(field+0x24,&tag,1) || tag< -1 || tag>2) return FALSE;
    out->tag=tag;
    if(tag== -1) { out->bytes[0x24]=0xFF;out->bytes[0x28]=1;return TRUE; }
    SIZE_T size=tag==0?16u:(tag==1?36u:28u);
    if(!read_exact(field,out->bytes,size)) return FALSE;
    out->bytes[0x24]=(unsigned char)tag;out->bytes[0x28]=1;
    return TRUE;
}
static BOOL st_input_value(uintptr_t action,unsigned slot,StInputValue *out) {
    StInputStamp a={0},b={0};StInputValue value={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!st_input_slot_state(action,slot,&a) || !st_input_slot_state(action,slot,&b) ||
       memcmp(&a,&b,sizeof(a))) return FALSE;
    value.present=a.present;value.type=a.tag;
    if(a.present && a.tag>=0) {
        unsigned length=a.tag==0?16u:(a.tag==1?36u:28u);
        memcpy(value.payload,a.bytes,length);
    }
    *out=value;return TRUE;
}
static BOOL st_input_equal(const StInputValue *a,const StInputValue *b) {
    return a && b && a->present==b->present && a->type==b->type &&
        !memcmp(a->payload,b->payload,sizeof(a->payload));
}
/* A measured live action can have a present typed binding without a public
 * name. The reverse (absent binding with a stale nonempty caption) is unsafe. */
static BOOL st_input_caption_consistent(BOOL present,const WCHAR *caption) {
    return (present==FALSE || present==TRUE) && caption && (present || !caption[0]);
}
static const WCHAR *st_input_assignment_text(BOOL present,const WCHAR *caption) {
    if(caption && caption[0]) return caption;
    return present?L"Przypisanie istnieje, gra nie podała nazwy":L"Brak przypisania";
}
static BOOL st_input_row_sample(const SettingsDocument *doc,const SettingsItem *item,
                                const StInputStamp *source,uintptr_t flow,unsigned index,
                                SettingsItem *out,StInputStamp *stamp_out) {
    SettingsItem fresh;StInputStamp stamp;uintptr_t parent,action;
    if(!out || !stamp_out) return FALSE;
    ZeroMemory(out,sizeof(*out));ZeroMemory(stamp_out,sizeof(*stamp_out));
    if(!doc || !source || !item || item->kind!=ST_INPUT_SLOT || item->input_slot>1 ||
       index>=(unsigned)source->count || !flow || !ach_vt(flow,0x6582930u) ||
       !read_exact(flow+0xF0,&parent,8) || parent!=source->grid ||
       !read_exact(item->control+0xF0,&parent,8) || parent!=flow ||
       !st_record(flow,1494,0,&action) || action!=item->input_action ||
       action!=source->array+(uintptr_t)index*0xB8u ||
       ach_child(flow,0,3,TEXT_VTABLE_RVA)!=item->title ||
       ach_child(flow,1+item->input_slot,3,BUTTON_VTABLE_RVA)!=item->control ||
       !object_name_is(item->control,item->input_slot?"input_hotkey_2":"input_hotkey_1") ||
       ach_child(item->control,0,1,TEXT_VTABLE_RVA)!=item->value_widget ||
       !st_attached(&doc->layout,item->control)) return FALSE;
    fresh=*item;stamp=*source;stamp.index=index;stamp.flow=flow;stamp.action=action;
    WCHAR name[ST_TEXT_LIMIT];
    if(!st_text(item->title,name,ST_TEXT_LIMIT,FALSE) ||
       !st_text(item->value_widget,fresh.display,ST_TEXT_LIMIT,TRUE) ||
       !st_enabled(item->control,&fresh.enabled) || !st_input_slot_state(action,item->input_slot,&stamp)) return FALSE;
    if(!st_input_caption_consistent(stamp.present!=0,fresh.display)) return FALSE;
    fresh.input_present=stamp.present!=0;
    int n=swprintf(fresh.label,ST_TEXT_LIMIT,L"%ls. Przypisanie %u",name,item->input_slot+1);
    if(n<=0 || (unsigned)n>=ST_TEXT_LIMIT) return FALSE;
    *out=fresh;*stamp_out=stamp;return TRUE;
}
static BOOL st_input_item_sample(const SettingsDocument *doc,const SettingsItem *item,
                                 SettingsItem *out,StInputStamp *stamp_out) {
    StInputStamp source={0};uintptr_t flow,grid,wrapper;uint32_t count;unsigned index;
    if(!out || !stamp_out) return FALSE;
    ZeroMemory(out,sizeof(*out));ZeroMemory(stamp_out,sizeof(*stamp_out));
    if(!item || !read_exact(item->control+0xF0,&flow,8) || !flow ||
       !read_exact(flow+0xF0,&grid,8) || !grid || !read_exact(grid+0xF0,&wrapper,8) ||
       !st_input_source(doc,item,wrapper,&source) || source.grid!=grid ||
       !st_input_member(source.array,source.count,item->input_action,&index)) return FALSE;
    uintptr_t rows[256];
    return gui_tree_children(grid,rows,&count) && count==(unsigned)source.count && rows[index]==flow &&
        st_input_row_sample(doc,item,&source,flow,index,out,stamp_out);
}
static BOOL st_input_item_current(const SettingsDocument *doc,const SettingsItem *item,SettingsItem *out) {
    SettingsItem a,b;StInputStamp sa,sb;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!st_input_item_sample(doc,item,&a,&sa) || !st_input_item_sample(doc,item,&b,&sb) ||
       memcmp(&a,&b,sizeof(a)) || memcmp(&sa,&sb,sizeof(sa))) return FALSE;
    *out=a;return TRUE;
}
static BOOL st_input_expand(const SettingsDocument *doc,const SettingsItem *source,
                            SettingsItem *items,unsigned capacity,unsigned *count) {
    StInputStamp stamp={0},again={0};uintptr_t rows[256],repeat[256];uint32_t n,repeated;unsigned used=0;
    if(count) *count=0;
    if(!count || !items || !source || source->kind!=ST_BINDING ||
       !st_input_source(doc,source,source->control,&stamp) ||
       !gui_tree_children(stamp.grid,rows,&n) || n!=(unsigned)stamp.count || n>capacity/2u) return FALSE;
    for(unsigned i=0;i<n;++i) {
        uintptr_t action;
        if(!st_record(rows[i],1494,0,&action) || action!=stamp.array+(uintptr_t)i*0xB8u) goto fail;
        for(unsigned slot=0;slot<2;++slot) {
            SettingsItem item=*source,fresh,second;StInputStamp a,b;
            item.kind=ST_INPUT_SLOT;item.input_action=action;item.input_slot=slot;
            item.title=ach_child(rows[i],0,3,TEXT_VTABLE_RVA);
            item.control=ach_child(rows[i],1+slot,3,BUTTON_VTABLE_RVA);
            item.value_widget=ach_child(item.control,0,1,TEXT_VTABLE_RVA);
            if(!st_input_row_sample(doc,&item,&stamp,rows[i],i,&fresh,&a) ||
               !st_input_row_sample(doc,&item,&stamp,rows[i],i,&second,&b) ||
               memcmp(&fresh,&second,sizeof(fresh)) || memcmp(&a,&b,sizeof(a))) goto fail;
            items[used++]=fresh;
        }
    }
    if(!st_input_source(doc,source,source->control,&again) || memcmp(&stamp,&again,sizeof(stamp)) ||
       !gui_tree_children(stamp.grid,repeat,&repeated) || repeated!=n || memcmp(rows,repeat,(SIZE_T)n*8)) goto fail;
    *count=used;return TRUE;
fail:
    ZeroMemory(items,(SIZE_T)used*sizeof(*items));return FALSE;
}
static BOOL st_input_popup_state(const Menu *menu,const SettingsDocument *doc,uintptr_t window,BOOL active) {
    uintptr_t popup,context,root,model;uint32_t flags;SettingsModel current={0};
    if(!menu || !doc || !doc->loaded || !menu->root_snapshot || !gui_roots_match_found(&menu->found) ||
       !tool_dialogs_empty(&menu->found) || !st_model_current(doc,&current) ||
       !read_exact(current.address+0xB8,&popup,8) || popup!=window ||
       !ach_vt(window,0x6565C10u) || !object_name_is(window,"jomini_settings_popup") ||
       !st_record(window,1491,1,&model) || model!=current.address ||
       !read_exact(window+0xE0,&context,8) || context!=doc->layout.context ||
       !read_exact(context+0xD8,&root,8) || root!=doc->layout.root ||
       !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=(active?0x4800u:0x4018u) ||
       !credits_parent_chain(window,context,root,active)) return FALSE;
    return TRUE;
}
static BOOL st_input_popup_sample(const Menu *menu,const SettingsDocument *doc,StInputPopup *out) {
    StInputPopup p={0};uintptr_t at,main,footer,content;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !read_exact(doc->model.address+0xB8,&p.window,8) ||
       !st_input_popup_state(menu,doc,p.window,TRUE)) return FALSE;
    p.model=doc->model.address;p.context=doc->layout.context;p.root=doc->layout.root;
    at=ach_child(p.window,0,1,0x630FE00u);at=ach_child(at,0,1,0x630FE00u);
    main=ach_child(at,0,2,0x630FE00u);
    uintptr_t header=ach_child(at,1,2,0x630F7E0u);header=ach_child(header,1,3,0x630F7E0u);
    p.title=ach_child(header,0,1,TEXT_VTABLE_RVA);
    footer=ach_child(main,3,4,0x630F7E0u);
    p.button[0]=ach_child(footer,0,4,BUTTON_VTABLE_RVA);
    p.button[1]=ach_child(footer,2,4,BUTTON_VTABLE_RVA);
    p.button[2]=ach_child(footer,3,4,BUTTON_VTABLE_RVA);
    content=ach_child(main,1,4,0x630F7E0u);content=ach_child(content,0,1,0x6319C88u);
    content=ach_child(content,0,2,0x630FE00u);
    p.body=ach_child(content,0,3,TEXT_VTABLE_RVA);p.warning=ach_child(content,2,3,TEXT_VTABLE_RVA);
    const char *name[3]={"jomini_settings_popup_cancel","jomini_settings_popup_clear","jomini_settings_popup_confirm"};
    for(unsigned i=0;i<3;++i) {
        p.caption[i]=ach_child(p.button[i],0,1,TEXT_VTABLE_RVA);
        if(!p.caption[i] || !object_name_is(p.button[i],name[i]) ||
           !st_enabled(p.button[i],&p.enabled[i]) || !st_text(p.caption[i],p.label[i],256,FALSE)) return FALSE;
    }
    if(!st_text(p.title,p.text[0],1024,FALSE) || wcscmp(p.text[0],L"Zmień przypisanie") ||
       !st_text(p.body,p.text[1],1024,FALSE) || !st_text(p.warning,p.text[2],1024,TRUE)) return FALSE;
    SettingsLayout layout=doc->layout;layout.window=p.window;
    if(!st_attached(&layout,p.title) || !st_attached(&layout,p.body) || !st_attached(&layout,p.warning)) return FALSE;
    for(unsigned i=0;i<3;++i) if(!st_attached(&layout,p.button[i])) return FALSE;
    p.loaded=TRUE;*out=p;return TRUE;
}
static BOOL st_input_popup(const Menu *menu,const SettingsDocument *doc,StInputPopup *out) {
    StInputPopup a,b;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!st_input_popup_sample(menu,doc,&a) || !st_input_popup_sample(menu,doc,&b) || memcmp(&a,&b,sizeof(a))) return FALSE;
    *out=a;return TRUE;
}
static BOOL st_input_popup_hidden(const Menu *menu,const SettingsDocument *doc,uintptr_t window) {
    return st_input_popup_state(menu,doc,window,FALSE) && st_input_popup_state(menu,doc,window,FALSE);
}
/* Filename value remains private to speech/editor. No string payload here. */
static BOOL st_input_toolbar(const SettingsDocument *doc,SettingsItem *items,unsigned capacity,unsigned *count) {
    uintptr_t body,main,toolbar;SettingsModel current={0};
    if(count) *count=0;
    if(!count || !items || capacity<4 || !doc || !st_model(&doc->layout,&current) ||
       current.address!=doc->model.address || !current.page[current.selected_index].id_valid ||
       current.page[current.selected_index].id_hash!=ST_INPUT_PAGE_HASH) return FALSE;
    body=ach_child(doc->layout.window,0,2,0x630FE00u);main=ach_child(body,2,3,0x630FE00u);
    toolbar=ach_child(main,0,4,0x630F7E0u);
    if(!toolbar || !st_attached(&doc->layout,toolbar)) return FALSE;
    const unsigned kinds[4]={ST_INPUT_SAVE,ST_INPUT_LOAD,ST_INPUT_FILENAME,ST_INPUT_DEFAULT};
    for(unsigned i=0;i<4;++i) {
        SettingsItem item={0};item.kind=kinds[i];item.page=current.selected;item.control=ach_child(toolbar,i,4,i==2?0x656DE80u:BUTTON_VTABLE_RVA);
        if(!item.control || !st_attached(&doc->layout,item.control) || !st_enabled(item.control,&item.enabled)) goto fail;
        if(i==2) wcscpy(item.label,L"Nazwa pliku profilu przypisań");
        else {
            item.title=ach_child(item.control,0,2,TEXT_VTABLE_RVA);
            if(!item.title || !st_text(item.title,item.label,ST_TEXT_LIMIT,FALSE)) goto fail;
        }
        items[i]=item;
    }
    *count=4;return TRUE;
fail:
    ZeroMemory(items,4*sizeof(*items));return FALSE;
}
static BOOL st_input_toolbar_current(const SettingsDocument *doc,const SettingsItem *item,SettingsItem *out) {
    SettingsItem a[4],b[4];unsigned ac=0,bc=0,match=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(item && item->kind==ST_INPUT_RESTORE) {
        SettingsModel first={0},second={0};SettingsItem own={0};
        if(!doc || !doc->loaded || st_footer_undo_index(doc)<0 || item->page!=doc->model.selected ||
           item->control!=doc->layout.window || item->group || item->entry || item->setting || item->title ||
           item->value_widget || item->input_action || item->input_slot ||
           !st_model_current(doc,&first) || memcmp(&first,&doc->model,sizeof(first)) ||
           !st_model_current(doc,&second) || memcmp(&first,&second,sizeof(first))) return FALSE;
        own.kind=ST_INPUT_RESTORE;own.page=first.selected;own.control=doc->layout.window;
        wcscpy(own.label,L"Cofnij przypisania i nazwę pliku");
        *out=own;return TRUE;
    }
    if(!item || !st_input_toolbar(doc,a,4,&ac) || !st_input_toolbar(doc,b,4,&bc) ||
       ac!=4 || bc!=4 || memcmp(a,b,sizeof(a))) return FALSE;
    for(unsigned i=0;i<4;++i) if(a[i].kind==item->kind && a[i].control==item->control && a[i].page==item->page) {
        *out=a[i];++match;
    }
    if(match==1) return TRUE;
    ZeroMemory(out,sizeof(*out));return FALSE;
}
/* Explicit speech/editor path only; probes and ordinary loaders omit it. */
static BOOL st_input_filename(const SettingsDocument *doc,WCHAR *out,unsigned capacity) {
    SettingsModel a={0},b={0};WCHAR first[512],second[512];
    if(!out || capacity<2) return FALSE;
    out[0]=0;
    if(capacity>512 || !st_model_current(doc,&a) ||
       !ca_text(a.address+0xA8,first,capacity,TRUE) || !ca_text(a.address+0xA8,second,capacity,TRUE) ||
       wcscmp(first,second) || !st_model_current(doc,&b) || memcmp(&a,&b,sizeof(a))) return FALSE;
    wcscpy(out,first);return TRUE;
}
#endif
