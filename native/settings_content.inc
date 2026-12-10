#ifndef EU5ACCESS_SETTINGS_CONTENT
#define EU5ACCESS_SETTINGS_CONTENT
#include "settings_input_policy.h"
/* Exact-build settings content. Reads only the measured GUI and its typed
 * model graph. The factory owns the controls; no expression/getter is called. */
#define ST_PAGE_LIMIT 16u
#define ST_GROUP_LIMIT 32u
#define ST_ENTRY_LIMIT 256u
#define ST_ITEM_LIMIT 1024u
#define ST_TEXT_LIMIT 512u
#define ST_CHOICE_LIMIT 256u
#define ST_INPUT_PAGE_HASH 0x3906u
enum { ST_AREA_TABS,ST_AREA_OPTIONS,ST_AREA_FOOTER,ST_AREA_COUNT };
enum { ST_GROUP,ST_BOOL,ST_INT,ST_FLOAT,ST_ENUM,ST_STRING,ST_CALLBACK,ST_DESC,ST_BINDING,ST_UNSUPPORTED,
       ST_INPUT_SLOT,ST_INPUT_FILENAME,ST_INPUT_SAVE,ST_INPUT_LOAD,ST_INPUT_DEFAULT,ST_INPUT_RESTORE };
enum { ST_RESTORE,ST_SAVE_CLOSE };
typedef struct StValue {
    unsigned kind,event_requirement; uintptr_t variant_type; uint64_t bits;
    double value,min,max,step; BOOL enabled;
} StValue;
typedef struct SettingsLayout {
    uintptr_t window,context,root,title,tabs,groups,close,button[2],caption[2];
} SettingsLayout;
typedef struct SettingsPage {
    uintptr_t address,groups; int32_t group_count; uint32_t id_hash;
    unsigned char id_valid,selected;
} SettingsPage;
typedef struct SettingsModel {
    uintptr_t address,window,data,record,records,pages,selected;
    unsigned page_count,selected_index; SettingsPage page[ST_PAGE_LIMIT];
} SettingsModel;
typedef struct SettingsTab {
    uintptr_t page,widget,caption; BOOL selected; WCHAR label[256];
} SettingsTab;
typedef struct SettingsItem {
    unsigned kind,group_index,entry_index; uintptr_t page,group,entry,setting,title,control,value_widget;
    BOOL enabled; StValue value; WCHAR label[ST_TEXT_LIMIT],display[ST_TEXT_LIMIT];
    uintptr_t input_action; unsigned input_slot; BOOL input_present;
} SettingsItem;
typedef struct SettingsDocument {
    SettingsLayout layout; SettingsModel model; SettingsTab tab[ST_PAGE_LIMIT];
    SettingsItem item[ST_ITEM_LIMIT]; unsigned count,tab_count,footer_count;
    BOOL loaded; WCHAR footer[6][256]; BOOL footer_enabled[6];
    SettingsItem footer_extra[4];
} SettingsDocument;
typedef struct StChoices {
    uintptr_t model,setting,buckets,bucket,vector,array,keys;
    unsigned count,selected; uint32_t mask; unsigned char max_probe;
    WCHAR label[ST_CHOICE_LIMIT][256]; char key[ST_CHOICE_LIMIT][256];
} StChoices;
typedef struct StEnumCache {
    uintptr_t model,setting,buckets,bucket,vector,array,keys;
    uint32_t mask; unsigned char max_probe,header[32],bucket_bytes[24];
    unsigned count,selected;
} StEnumCache;

static BOOL st_model(const SettingsLayout *,SettingsModel *);
static BOOL st_load(const Menu *,SettingsDocument *);
static BOOL st_value(uintptr_t,unsigned,unsigned,StValue *);
static BOOL st_choices(const SettingsModel *,const SettingsItem *,StChoices *);
static BOOL st_input_item_current(const SettingsDocument *,const SettingsItem *,SettingsItem *);
static BOOL st_input_expand(const SettingsDocument *,const SettingsItem *,SettingsItem *,unsigned,unsigned *);
static BOOL st_input_toolbar(const SettingsDocument *,SettingsItem *,unsigned,unsigned *);
static BOOL st_input_toolbar_current(const SettingsDocument *,const SettingsItem *,SettingsItem *);
static BOOL st_input_filename(const SettingsDocument *,WCHAR *,unsigned);
static const WCHAR *st_input_assignment_text(BOOL,const WCHAR *);
static int st_footer_native_index(const SettingsDocument *doc,unsigned index) {
    if(!doc || index>=doc->footer_count || (doc->footer_count!=2 && doc->footer_count!=3 && doc->footer_count!=5 && doc->footer_count!=6)) return -1;
    return index==0?ST_RESTORE:index==doc->footer_count-1?ST_SAVE_CLOSE:-1;
}
static int st_footer_undo_index(const SettingsDocument *doc) {
    return !doc?-1:doc->footer_count==3?1:doc->footer_count==6?4:-1;
}
/* Presentation owns this action. It has no native button or availability
 * getter: standalone read-only loaders must not inspect the private baseline. */
static BOOL st_footer_add_restore(SettingsDocument *doc) {
    SettingsItem item={0};
    if(!doc || !doc->loaded || (doc->footer_count!=2 && doc->footer_count!=5)) return FALSE;
    unsigned last=doc->footer_count-1;
    memcpy(doc->footer[last+1],doc->footer[last],sizeof(doc->footer[last]));
    doc->footer_enabled[last+1]=doc->footer_enabled[last];
    item.kind=ST_INPUT_RESTORE;item.page=doc->model.selected;item.control=doc->layout.window;
    wcscpy(item.label,L"Cofnij przypisania i nazwę pliku");
    doc->footer_extra[last-1]=item;wcscpy(doc->footer[last],item.label);
    doc->footer_enabled[last]=FALSE;++doc->footer_count;return TRUE;
}
static BOOL st_footer_extra_current(const SettingsDocument *doc,unsigned index,SettingsItem *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || (doc->footer_count!=3 && doc->footer_count!=5 && doc->footer_count!=6) ||
       !index || index>=doc->footer_count-1 || index>4 || st_footer_native_index(doc,index)>=0) return FALSE;
    return st_input_toolbar_current(doc,&doc->footer_extra[index-1],out);
}
static BOOL st_clean_label(WCHAR *text) {
    unsigned source=0,dest=0,depth=0;
    if(!text) return FALSE;
    while(text[source]) {
        if(text[source]==0x16) {
            ++source; unsigned start=source;
            while(text[source] && text[source]!='!' && source-start<128) ++source;
            if(text[source]!='!') goto fail;
            ++source; continue;
        }
        if(text[source]==0x15) {
            /* Measured resolution cache: U+0015 X; space <name> U+0015 !.
             * X is presentation markup. It never proves disabled/unsupported. */
            if(text[source+1]=='!') {
                if(!depth) goto fail;
                --depth;source+=2;continue;
            }
            if(text[source+1]!='X' || text[source+2]!=';' || text[source+3]!=' ' || depth>=8) goto fail;
            ++depth;source+=4;continue;
        }
        text[dest++]=text[source++];
    }
    if(depth) goto fail;
    text[dest]=0; return dest!=0;
fail:
    text[0]=0;return FALSE;
}
static BOOL st_text(uintptr_t widget,WCHAR *out,unsigned cap,BOOL empty) {
    if(!out || cap<2) return FALSE;
    out[0]=0;
    if(!ca_widget_text(widget,out,cap,empty)) return FALSE;
    if(!*out && empty) return TRUE;
    return st_clean_label(out);
}
/* A supplied plain model may use tag0, a pointer interface uses tag1.
 * Unresolved tag0, tag2 getters and duplicates never prove identity. */
static BOOL st_record(uintptr_t widget,uint32_t type,unsigned tag,uintptr_t *value) {
    uintptr_t data,array,again; int32_t count,repeat; unsigned matches=0; uintptr_t found=0;
    if(!value) return FALSE;
    *value=0;
    if(!read_exact(widget+0xE8,&data,8) || !data || !ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t slot=array+64u*(uintptr_t)i,at; uint32_t t; unsigned char mode,supplied;
        if(!read_exact(slot+0x38,&t,4)) return FALSE;
        if(t!=type) continue;
        if(++matches!=1 || !read_exact(slot+0x30,&mode,1) || mode!=tag ||
           !read_exact(slot+0x3C,&supplied,1) || supplied!=1 || !read_exact(slot,&at,8) || !at) return FALSE;
        found=at;
    }
    if(matches!=1 || !read_exact(widget+0xE8,&again,8) || again!=data ||
       !ach_vector(data+0x90,32,64,&again,&repeat) || again!=array || repeat!=count) return FALSE;
    *value=found; return TRUE;
}
static BOOL st_pointer_vector(uintptr_t field,unsigned limit,uintptr_t *array,int32_t *count) {
    if(!ach_vector(field,limit,8,array,count)) return FALSE;
    uintptr_t values[ST_ENTRY_LIMIT];
    if((unsigned)*count>ST_ENTRY_LIMIT || (*count && !read_exact(*array,values,(SIZE_T)*count*8))) return FALSE;
    for(int32_t i=0;i<*count;++i) {
        if(!values[i]) return FALSE;
        for(int32_t j=0;j<i;++j) if(values[i]==values[j]) return FALSE;
    }
    return TRUE;
}
static BOOL st_member(uintptr_t field,unsigned limit,uintptr_t expected,unsigned *index) {
    uintptr_t array,at; int32_t count;
    if(!expected || !st_pointer_vector(field,limit,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        if(!read_exact(array+8u*(uintptr_t)i,&at,8)) return FALSE;
        if(at==expected) { if(index) *index=(unsigned)i; return TRUE; }
    }
    return FALSE;
}
static BOOL st_model_sample(const SettingsLayout *layout,SettingsModel *out) {
    SettingsModel m={0}; uintptr_t owner; unsigned selected_count=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!layout || !layout->window || !st_record(layout->window,1491,1,&m.address) ||
       !ach_vt(m.address,0x650F480u) || !ach_vt(m.address+0x10,0x650ED88u) ||
       !read_exact(m.address+0x28,&owner,8) || owner!=layout->window ||
       !read_exact(m.address+0x60,&m.selected,8)) return FALSE;
    int32_t np;
    if(!st_pointer_vector(m.address+0x68,ST_PAGE_LIMIT,&m.pages,&np) || !np) return FALSE;
    m.window=layout->window; m.page_count=(unsigned)np;
    if(!read_exact(m.window+0xE8,&m.data,8)) return FALSE;
    int32_t nr;
    if(!ach_vector(m.data+0x90,32,64,&m.records,&nr)) return FALSE;
    for(int32_t i=0;i<nr;++i) { uint32_t type; if(!read_exact(m.records+64u*i+0x38,&type,4)) return FALSE; if(type==1491) m.record=m.records+64u*i; }
    for(unsigned i=0;i<m.page_count;++i) {
        SettingsPage *p=&m.page[i];
        if(!read_exact(m.pages+8u*i,&p->address,8) || !ach_vt(p->address,0x650FFD0u) ||
           !read_exact(p->address+8,&owner,8) || owner!=m.address ||
           !st_pointer_vector(p->address+0x20,ST_GROUP_LIMIT,&p->groups,&p->group_count) ||
           !read_exact(p->address+0x38,&p->id_hash,4) || !read_exact(p->address+0x3C,&p->id_valid,1) || p->id_valid>1 ||
           !read_exact(p->address+0x40,&p->selected,1) || p->selected>1) return FALSE;
        if(p->selected) { if(p->address!=m.selected) return FALSE; ++selected_count; m.selected_index=i; }
        else if(p->address==m.selected) return FALSE;
        for(int32_t g=0;g<p->group_count;++g) {
            uintptr_t group,entries; int32_t ne;
            if(!read_exact(p->groups+8u*(uintptr_t)g,&group,8) ||
               !st_pointer_vector(group+0x48,ST_ENTRY_LIMIT,&entries,&ne)) return FALSE;
        }
    }
    if(selected_count!=1) return FALSE;
    *out=m; return TRUE;
}
static BOOL st_model(const SettingsLayout *layout,SettingsModel *out) {
    SettingsModel a={0},b={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!st_model_sample(layout,&a) || !st_model_sample(layout,&b) || memcmp(&a,&b,sizeof(a))) return FALSE;
    *out=a; return TRUE;
}
static BOOL st_model_current(const SettingsDocument *doc,SettingsModel *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || !st_model(&doc->layout,out) || out->address!=doc->model.address ||
       out->window!=doc->model.window || out->data!=doc->model.data || out->record!=doc->model.record) {
        ZeroMemory(out,sizeof(*out)); return FALSE;
    }
    return TRUE;
}
static BOOL st_active_window(const Menu *menu,uintptr_t window,BOOL active) {
    uint32_t flags; uintptr_t ctx,root;
    if(!menu || !menu->root_snapshot || menu->found.settings_windows!=1 || menu->found.settings.address!=window ||
       !gui_roots_match_found(&menu->found) || !tool_dialogs_empty(&menu->found) ||
       !ach_vt(window,WINDOW_VTABLE_RVA) || !object_name_is(window,"jomini_settings_window") ||
       !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=(active?0x4000u:0x4018u) ||
       !read_exact(window+0xE0,&ctx,8) || !ctx || !read_exact(ctx+0xD8,&root,8) ||
       !object_name_is(root,"_root_") || !credits_parent_chain(window,ctx,root,active)) return FALSE;
    unsigned roots=0;
    for(unsigned i=0;i<menu->found.tool_dialog_count;++i) if(menu->found.tool_dialogs[i].parent==root) ++roots;
    return roots==1;
}
static BOOL st_layout(const Menu *menu,SettingsLayout *out) {
    SettingsLayout l={0}; uintptr_t body,at,main,footer; WCHAR text[256];
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!menu || !st_active_window(menu,menu->found.settings.address,TRUE)) return FALSE;
    l.window=menu->found.settings.address;
    if(!read_exact(l.window+0xE0,&l.context,8) || !read_exact(l.context+0xD8,&l.root,8)) return FALSE;
    body=ach_child(l.window,0,2,0x630FE00u);
    at=ach_child(body,0,3,0x6315CE8u); at=ach_child(at,0,1,0x630FE00u);
    at=ach_child(at,0,1,0x6315CE8u); at=ach_child(at,4,5,0x630F7E0u); l.title=ach_child(at,0,1,TEXT_VTABLE_RVA);
    at=ach_child(body,1,3,0x6315CE8u); at=ach_child(at,0,1,0x630F7E0u); at=ach_child(at,0,1,0x6319C88u);
    at=ach_child(at,0,3,0x6315CE8u); l.tabs=ach_child(at,0,1,0x630F7E0u);
    main=ach_child(body,2,3,0x630FE00u);
    at=ach_child(main,1,4,0x6319C88u); at=ach_child(at,0,3,0x6315CE8u); l.groups=ach_child(at,0,1,0x656BE68u);
    footer=ach_child(main,3,4,0x630F7E0u);
    l.button[0]=ach_child(footer,0,3,BUTTON_VTABLE_RVA); l.button[1]=ach_child(footer,2,3,BUTTON_VTABLE_RVA);
    for(unsigned i=0;i<2;++i) l.caption[i]=ach_child(l.button[i],0,2,TEXT_VTABLE_RVA);
    at=ach_child(l.window,1,2,0x6315CE8u); l.close=ach_child(at,1,2,BUTTON_VTABLE_RVA);
    if(!l.tabs || !l.groups || !l.close || !l.caption[0] || !l.caption[1] ||
       !st_text(l.title,text,256,FALSE) || wcscmp(text,L"Ustawienia") ||
       !object_name_is(l.groups,"settings")) return FALSE;
    *out=l; return TRUE;
}
/* Typed variants are read twice, including an indirect payload. Type pointer
 * comes from exact getter instructions; untyped bytes never become a value. */
static BOOL st_variant(uintptr_t setting,unsigned field,unsigned descriptor,uint64_t *bits) {
    uintptr_t type,payload,again,repeat; uint64_t result=0,second=0;
    if(!bits || !setting || setting>UINTPTR_MAX-field-16u ||
       !read_exact(setting+field,&type,8) || (type&~(uintptr_t)1)!=(uintptr_t)GetModuleHandleW(NULL)+descriptor ||
       !read_exact(setting+field+8,&payload,8)) return FALSE;
    SIZE_T size=descriptor==0x75C4980u?1:4;
    if(type&1u) { if(!payload || !read_exact(payload,&result,size)) return FALSE; }
    else memcpy(&result,&payload,size);
    if(!read_exact(setting+field,&again,8) || again!=type || !read_exact(setting+field+8,&repeat,8) || repeat!=payload) return FALSE;
    if(type&1u) { if(!read_exact(payload,&second,size) || second!=result) return FALSE; }
    *bits=result; return TRUE;
}
static BOOL st_finite(double number) { return number==number && number<=1.7976931348623157e308 && number>=-1.7976931348623157e308; }
static BOOL st_bool_type(uintptr_t setting) {
    return ach_vt(setting,0x65C01A8u) || ach_vt(setting,0x65413B8u);
}
static BOOL st_enum_type(uintptr_t setting) {
    static const unsigned whitelist[]={0x62F3EE0u,0x62F44A8u,0x62F8C00u,0x6329B88u,0x64854D8u,
        0x6534818u,0x6534B60u,0x6537068u,0x65412E0u,0x65418B8u,0x6541A10u,0x6542418u,0x6542B78u,
        0x6543940u,0x6544600u,0x6544890u,0x6545320u,0x654D350u,0x6577910u,0x65C02E0u,0x6574830u,0x65C0828u};
    for(unsigned i=0;i<sizeof(whitelist)/sizeof(whitelist[0]);++i) if(ach_vt(setting,whitelist[i])) return TRUE;
    return FALSE;
}
static BOOL st_value(uintptr_t setting,unsigned kind,unsigned field,StValue *out) {
    StValue v={0}; uintptr_t disabled,vt; unsigned char event,repeat; uintptr_t again;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!setting || !read_exact(setting,&vt,8) || !read_exact(setting+0xA8,&disabled,8) ||
       !read_exact(setting+0xB0,&event,1) || event>2) return FALSE;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL); unsigned descriptor;
    if(kind==ST_BOOL && st_bool_type(setting)) descriptor=0x75C4980u;
    else if(kind==ST_INT && vt==base+0x6328DA8u) descriptor=0x75C4750u;
    else if(kind==ST_FLOAT && vt==base+0x62E08A8u) descriptor=0x75C46E0u;
    else if(kind==ST_ENUM && st_enum_type(setting)) descriptor=0x75C4750u;
    else return FALSE;
    if(!st_variant(setting,field,descriptor,&v.bits)) return FALSE;
    v.variant_type=base+descriptor; v.kind=kind; v.enabled=!disabled; v.event_requirement=event;
    if(kind==ST_BOOL) { if(v.bits>1) return FALSE; v.value=(double)v.bits; v.min=0;v.max=1;v.step=1; }
    else if(kind==ST_FLOAT) {
        float x,range[2],step; uint32_t bits=(uint32_t)v.bits;
        memcpy(&x,&bits,4);
        if(!read_exact(setting+0x120,&step,4) || !read_exact(setting+0x128,range,8)) return FALSE;
        v.value=x;v.min=range[0];v.max=range[1];v.step=step;
    } else if(kind==ST_INT) {
        int32_t x,range[2],step; uint32_t bits=(uint32_t)v.bits; memcpy(&x,&bits,4);
        if(!read_exact(setting+0x120,&step,4) || !read_exact(setting+0x128,range,8)) return FALSE;
        v.value=x;v.min=range[0];v.max=range[1];v.step=step;
    } else {
        int32_t x,count; uintptr_t keys; uint32_t bits=(uint32_t)v.bits; memcpy(&x,&bits,4);
        if(!ach_vector(setting+0x150,256,16,&keys,&count) || x<0 || x>=count) return FALSE;
        v.value=x; v.min=0;v.max=count-1;v.step=1;
    }
    if(!st_finite(v.value) || !st_finite(v.min) || !st_finite(v.max) || !st_finite(v.step) ||
       ((kind==ST_FLOAT || kind==ST_INT) && (v.step<=0 || v.min>v.max || v.value<v.min || v.value>v.max))) return FALSE;
    if(!read_exact(setting,&again,8) || again!=vt || !read_exact(setting+0xA8,&again,8) || again!=disabled ||
       !read_exact(setting+0xB0,&repeat,1) || repeat!=event) return FALSE;
    *out=v; return TRUE;
}
static BOOL st_string(uintptr_t setting,unsigned field,WCHAR *out,unsigned cap) {
    uintptr_t type,payload,repeat,second; WCHAR text[ST_TEXT_LIMIT]={0};
    if(!out || cap<2 || cap>ST_TEXT_LIMIT) return FALSE;
    out[0]=0;
    if(!ach_vt(setting,0x65C0570u) || !read_exact(setting+field,&type,8) ||
       (type&~(uintptr_t)1)!=(uintptr_t)GetModuleHandleW(NULL)+0x75C46C8u) return FALSE;
    if(type&1u) { if(!read_exact(setting+field+8,&payload,8) || !payload) return FALSE; }
    else payload=setting+field+8;
    if(!ca_text(payload,out,cap,TRUE) || !read_exact(setting+field,&repeat,8) || repeat!=type ||
       ((type&1u) && (!read_exact(setting+field+8,&second,8) || second!=payload)) ||
       !ca_text(payload,text,cap,TRUE) || wcscmp(text,out)) { out[0]=0; return FALSE; }
    return TRUE;
}
static unsigned st_area_count(const SettingsDocument *doc,unsigned area) {
    if(!doc || !doc->loaded) return 0;
    return area==ST_AREA_TABS?doc->tab_count:area==ST_AREA_OPTIONS?doc->count:area==ST_AREA_FOOTER?doc->footer_count:0;
}

/* Logical rows remain readable outside the viewport. Hidden bits concern
 * the actual widget/ancestors; the scroll rectangle is not a membership test. */
static BOOL st_attached(const SettingsLayout *layout,uintptr_t node) {
    uintptr_t seen[32]; unsigned depth=0; BOOL window_seen=FALSE;
    if(!layout || !node) return FALSE;
    while(depth<32) {
        uintptr_t context,parent; uint32_t flags;
        for(unsigned i=0;i<depth;++i) if(seen[i]==node) return FALSE;
        seen[depth++]=node;
        if(node==layout->window) window_seen=TRUE;
        if(!read_exact(node+0xE0,&context,8) || context!=layout->context ||
           !read_exact(node+0xD8,&flags,4) || (flags&0x18u)) return FALSE;
        if(node==layout->root) return window_seen && object_name_is(node,"_root_");
        if(!read_exact(node+0xF0,&parent,8) || !parent || !linked_child(parent,node)) return FALSE;
        node=parent;
    }
    return FALSE;
}
static BOOL st_visible(uintptr_t node,BOOL *visible) {
    uint32_t flags;
    if(!visible || !node || !read_exact(node+0xD8,&flags,4)) return FALSE;
    *visible=(flags&0x18u)==0; return TRUE;
}
static BOOL st_enabled(uintptr_t node,BOOL *enabled) {
    uint32_t flags;
    if(!enabled || !read_exact(node+0xD8,&flags,4)) return FALSE;
    *enabled=(flags&0x16u)==0; return TRUE;
}
static BOOL st_cache_lookup(const SettingsModel *model,const SettingsItem *item,StEnumCache *out) {
    SettingsModel current={0}; SettingsLayout layout={0}; StEnumCache c={0}; StValue pending;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!model || !item || item->kind!=ST_ENUM || !item->setting || !st_enum_type(item->setting)) return FALSE;
    layout.window=model->window;
    if(!st_model(&layout,&current) || current.address!=model->address || current.data!=model->data ||
       current.record!=model->record || current.records!=model->records || current.selected!=item->page ||
       !st_member(current.selected+0x20,ST_GROUP_LIMIT,item->group,NULL) ||
       !st_member(item->group+0x48,ST_ENTRY_LIMIT,item->entry,NULL)) return FALSE;
    uintptr_t setting;
    if(!read_exact(item->entry+0x30,&setting,8) || setting!=item->setting ||
       !st_value(setting,ST_ENUM,0x100,&pending) || !read_exact(current.address+0x80,c.header,sizeof(c.header))) return FALSE;
    c.model=current.address;c.setting=setting;c.selected=(unsigned)pending.value;
    memcpy(&c.buckets,c.header+8,8);memcpy(&c.mask,c.header+0x14,4);c.max_probe=c.header[0x18];
    uint32_t cached_count;memcpy(&cached_count,c.header+0x10,4);
    if(!c.buckets || c.mask>4095 || ((c.mask+1)&c.mask) || c.max_probe>128 ||
       !cached_count || cached_count>c.mask+1 ||
       c.buckets>UINTPTR_MAX-((uintptr_t)c.mask+1+c.max_probe)*24u) return FALSE;
    uint32_t hash=0x811C9DC5u;
    for(unsigned i=0;i<8;++i) hash=(hash^(unsigned char)(setting>>(8u*i)))*0x1000193u;
    uintptr_t slot=c.buckets+(uintptr_t)(hash&c.mask)*24u;
    for(unsigned distance=1;distance<=(unsigned)c.max_probe+1;++distance,slot+=24u) {
        unsigned char bytes[24];uintptr_t key;
        if(!read_exact(slot,bytes,sizeof(bytes)) || bytes[4]<distance) return FALSE;
        memcpy(&key,bytes+8,8);
        if(key!=setting) continue;
        c.bucket=slot;memcpy(c.bucket_bytes,bytes,sizeof(bytes));memcpy(&c.vector,bytes+0x10,8);
        int32_t count,own_count;
        if(!c.vector || !ach_vector(c.vector,ST_CHOICE_LIMIT,0x38,&c.array,&count) || !count ||
           !ach_vector(setting+0x150,ST_CHOICE_LIMIT,16,&c.keys,&own_count) || count!=own_count || c.selected>=(unsigned)count) return FALSE;
        c.count=(unsigned)count;
        unsigned char header[32],bucket[24];
        if(!read_exact(current.address+0x80,header,sizeof(header)) || memcmp(header,c.header,sizeof(header)) ||
           !read_exact(slot,bucket,sizeof(bucket)) || memcmp(bucket,bytes,sizeof(bucket))) return FALSE;
        *out=c;return TRUE;
    }
    return FALSE;
}
static BOOL st_cache_entry(const StEnumCache *cache,unsigned index,WCHAR *label,unsigned cap,char key[256]) {
    char own[256],again[256],cached[256],repeat[256]; unsigned length,second;uintptr_t setting,check;
    if(!cache || index>=cache->count || !label || cap<2 || !key) return FALSE;
    label[0]=0;key[0]=0;
    uintptr_t entry=cache->array+(uintptr_t)index*0x38;
    if(!read_exact(entry+0x30,&setting,8) || setting!=cache->setting ||
       !pdx_read_utf8(cache->keys+(uintptr_t)index*16,own,again,255,&length) ||
       !pdx_read_utf8(entry,cached,repeat,255,&second) || second!=length || memcmp(own,cached,length) ||
       /* Measured ColorBlind default: index0 has two equal empty keys and
        * a real nonempty public label. No other type/index gets this exception. */
       (!length && (index || !ach_vt(setting,0x6574830u))) ||
       !ca_text(entry+0x10,label,cap,FALSE) || !st_clean_label(label) ||
       !read_exact(entry+0x30,&check,8) || check!=setting ||
       (!length && !ach_vt(setting,0x6574830u))) return FALSE;
    memcpy(key,own,length+1);return TRUE;
}
static BOOL st_enum_label(const SettingsModel *model,const SettingsItem *item,WCHAR *label,unsigned cap) {
    StEnumCache a={0},b={0};char key[256];WCHAR repeat[ST_TEXT_LIMIT];
    if(!label || cap<2 || cap>ST_TEXT_LIMIT) return FALSE;
    label[0]=0;
    if(!st_cache_lookup(model,item,&a) || !st_cache_entry(&a,a.selected,label,cap,key) ||
       !st_cache_lookup(model,item,&b) || memcmp(&a,&b,sizeof(a)) ||
       !st_cache_entry(&b,b.selected,repeat,cap,key) || wcscmp(label,repeat)) { label[0]=0; return FALSE; }
    return TRUE;
}
static BOOL st_choices_sample(const SettingsModel *model,const SettingsItem *item,StChoices *out) {
    StEnumCache cache={0},repeat={0};
    ZeroMemory(out,sizeof(*out));
    if(!st_cache_lookup(model,item,&cache)) return FALSE;
    out->model=cache.model;out->setting=cache.setting;out->buckets=cache.buckets;out->bucket=cache.bucket;
    out->vector=cache.vector;out->array=cache.array;out->keys=cache.keys;
    out->count=cache.count;out->selected=cache.selected;out->mask=cache.mask;out->max_probe=cache.max_probe;
    for(unsigned i=0;i<out->count;++i) {
        if(!st_cache_entry(&cache,i,out->label[i],256,out->key[i])) goto fail;
        for(unsigned j=0;j<i;++j) if(!strcmp(out->key[j],out->key[i])) goto fail;
    }
    if(!st_cache_lookup(model,item,&repeat) || memcmp(&cache,&repeat,sizeof(cache))) goto fail;
    return TRUE;
fail:
    ZeroMemory(out,sizeof(*out));return FALSE;
}
static BOOL st_choices(const SettingsModel *model,const SettingsItem *item,StChoices *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    StChoices *repeat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*repeat));
    BOOL ok=repeat && st_choices_sample(model,item,out) && st_choices_sample(model,item,repeat) && !memcmp(out,repeat,sizeof(*out));
    if(!ok) ZeroMemory(out,sizeof(*out));
    if(repeat) HeapFree(GetProcessHeap(),0,repeat);
    return ok;
}
static unsigned st_kind(uintptr_t control,uintptr_t setting) {
    if(object_name_is(control,"setting_bool") && st_bool_type(setting)) return ST_BOOL;
    if(object_name_is(control,"setting_value")) {
        if(ach_vt(setting,0x6328DA8u)) return ST_INT;
        if(ach_vt(setting,0x62E08A8u)) return ST_FLOAT;
        return ST_UNSUPPORTED;
    }
    if(object_name_is(control,"setting_enum") && st_enum_type(setting)) return ST_ENUM;
    if(object_name_is(control,"setting_string") && ach_vt(setting,0x65C0570u)) return ST_STRING;
    if(object_name_is(control,"setting_callback")) return ST_CALLBACK;
    if(object_name_is(control,"setting_desc")) return ST_DESC;
    if(object_name_is(control,"setting_input_binding")) return ST_BINDING;
    return ST_UNSUPPORTED;
}
static BOOL st_item_sample(const SettingsDocument *doc,const SettingsItem *item,SettingsItem *out) {
    SettingsItem fresh={0}; SettingsModel current={0}; uintptr_t group_array,entries,at,setting; int32_t ng,ne;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(item && item->kind==ST_INPUT_SLOT) return st_input_item_current(doc,item,out);
    if(item && item->kind>=ST_INPUT_FILENAME && item->kind<=ST_INPUT_RESTORE)
        return st_input_toolbar_current(doc,item,out);
    if(!doc || !item || !st_model_current(doc,&current) || current.selected!=item->page ||
       !st_pointer_vector(current.selected+0x20,ST_GROUP_LIMIT,&group_array,&ng) || item->group_index>=(unsigned)ng ||
       !read_exact(group_array+8u*item->group_index,&at,8) || at!=item->group ||
       !st_pointer_vector(item->group+0x48,ST_ENTRY_LIMIT,&entries,&ne) || !st_attached(&doc->layout,item->title)) return FALSE;
    fresh=*item;
    if(item->kind==ST_GROUP) {
        uintptr_t group,parent;
        if(!st_record(item->control,1489,0,&group) || group!=item->group ||
           !st_attached(&doc->layout,item->control)) return FALSE;
        parent=ach_child(item->control,0,2,0x657F3A8u);
        if(ach_child(parent,0,1,TEXT_VTABLE_RVA)!=item->title || !st_text(item->title,fresh.label,ST_TEXT_LIMIT,FALSE)) return FALSE;
        *out=fresh; return TRUE;
    }
    if(item->entry_index>=(unsigned)ne || !read_exact(entries+8u*item->entry_index,&at,8) || at!=item->entry ||
       !read_exact(item->entry+0x30,&setting,8) || setting!=item->setting ||
       !st_record(item->title,1532,1,&at) || at!=item->entry ||
       !st_record(item->control,1532,1,&at) || at!=item->entry || !st_attached(&doc->layout,item->control) ||
       st_kind(item->control,item->setting)!=item->kind || !st_text(item->title,fresh.label,ST_TEXT_LIMIT,FALSE)) return FALSE;
    uintptr_t disabled;
    if(!read_exact(item->setting+0xA8,&disabled,8)) return FALSE;
    fresh.enabled=!disabled;
    if(item->kind==ST_BOOL || item->kind==ST_INT || item->kind==ST_FLOAT || item->kind==ST_ENUM) {
        if(!st_value(item->setting,item->kind,0x100,&fresh.value)) return FALSE;
        fresh.enabled=fresh.value.enabled;
    }
    if(item->value_widget && !st_text(item->value_widget,fresh.display,ST_TEXT_LIMIT,FALSE)) return FALSE;
    if(item->kind==ST_STRING) {
        if(!st_string(item->setting,0x100,fresh.display,ST_TEXT_LIMIT)) return FALSE;
        unsigned char event;
        if(!read_exact(item->setting+0xB0,&event,1) || event>2) return FALSE;
        fresh.value.kind=ST_STRING;fresh.value.event_requirement=event;fresh.value.enabled=fresh.enabled;
        uintptr_t box=ach_child(item->control,0,1,0x656DE80u); BOOL enabled;
        if(!box || !object_name_is(box,"setting_string_eb") || !st_enabled(box,&enabled)) return FALSE;
        fresh.enabled=fresh.enabled && enabled;
    }
    if(item->kind==ST_BOOL) {
        uintptr_t cb=ach_child(item->control,0,1,0x65728D0u); BOOL enabled;
        if(!cb || !object_name_is(cb,"setting_bool_cb") || !st_enabled(cb,&enabled)) return FALSE;
        fresh.enabled=fresh.enabled && enabled;
    } else if(item->kind==ST_ENUM) {
        uintptr_t drop=ach_child(item->control,0,2,0x656ECF8u);
        uintptr_t segments=ach_child(item->control,1,2,0x656BE68u); BOOL enabled,drop_visible,segment_visible;
        if(!drop || !segments || !object_name_is(drop,"setting_enum_dropdown") ||
           !object_name_is(segments,"segmented_control") || !st_visible(drop,&drop_visible) ||
           !st_visible(segments,&segment_visible) || drop_visible==segment_visible) return FALSE;
        if(drop_visible) {
            if(!st_enabled(drop,&enabled)) return FALSE;
            fresh.enabled=fresh.enabled && enabled;
        } else {
            if(!st_enabled(segments,&enabled) || !st_enum_label(&current,item,fresh.display,ST_TEXT_LIMIT)) return FALSE;
            fresh.enabled=fresh.enabled && enabled;
        }
    } else if(item->kind==ST_INT || item->kind==ST_FLOAT) {
        uintptr_t box=ach_child(item->control,0,1,0x630F7E0u);
        uintptr_t slider=ach_child(box,0,2,0x657A430u); BOOL enabled;
        if(!slider || !object_name_is(slider,"setting_value_scrollbar") || !st_enabled(slider,&enabled)) return FALSE;
        fresh.enabled=fresh.enabled && enabled;
    }
    *out=fresh; return TRUE;
}
static BOOL st_item_current(const SettingsDocument *doc,unsigned index,SettingsItem *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || index>=doc->count) return FALSE;
    SettingsItem a={0},b={0};
    if(!st_item_sample(doc,&doc->item[index],&a) || !st_item_sample(doc,&doc->item[index],&b) || memcmp(&a,&b,sizeof(a))) return FALSE;
    *out=a; return TRUE;
}
static BOOL st_add_item(SettingsDocument *doc,const SettingsItem *item) {
    if(!doc || !item || doc->count>=ST_ITEM_LIMIT) return FALSE;
    doc->item[doc->count++]=*item; return TRUE;
}
static BOOL st_load_rows(SettingsDocument *doc) {
    uintptr_t groups[256]; uint32_t ng;
    const SettingsPage *page=&doc->model.page[doc->model.selected_index];
    if(!gui_tree_children(doc->layout.groups,groups,&ng) || ng!=(unsigned)page->group_count) return FALSE;
    for(unsigned g=0;g<ng;++g) {
        uintptr_t group,header,grid,at,children[256],entries; int32_t ne; uint32_t count; BOOL visible;
        if(!read_exact(page->groups+8u*g,&group,8) || !ach_vt(groups[g],0x6582930u) ||
           !st_record(groups[g],1489,0,&at) || at!=group || !st_visible(groups[g],&visible) ||
           !st_pointer_vector(group+0x48,ST_ENTRY_LIMIT,&entries,&ne)) return FALSE;
        if(!visible) continue;
        at=ach_child(groups[g],0,2,0x657F3A8u); header=ach_child(at,0,1,TEXT_VTABLE_RVA);
        at=ach_child(groups[g],1,2,0x6582930u); grid=ach_child(at,0,1,0x656BE68u);
        if(!grid || !object_name_is(grid,"grouping_gridbox") || !st_attached(&doc->layout,header) ||
           !gui_tree_children(grid,children,&count)) return FALSE;
        SettingsItem item={0}; item.kind=ST_GROUP; item.group_index=g; item.page=page->address;
        item.group=group; item.title=header; item.control=groups[g];
        if(!st_text(header,item.label,ST_TEXT_LIMIT,FALSE) || !st_add_item(doc,&item)) return FALSE;
        for(unsigned i=0;i<count;) {
            BOOL title_visible,control_visible,description_visible=FALSE; uintptr_t entry,setting,description=0;
            ZeroMemory(&item,sizeof(item)); item.page=page->address; item.group=group; item.group_index=g;
            item.title=children[i++];
            /* The measured Interface scale row is title, optional description,
             * control. A description never substitutes for a real control. */
            if(i<count && object_name_is(children[i],"setting_desc")) description=children[i++];
            if(i>=count) return FALSE;
            item.control=children[i++];
            if(!ach_vt(item.title,TEXT_VTABLE_RVA) || !object_name_is(item.title,"setting_title") ||
               !st_record(item.title,1532,1,&entry) || !st_member(group+0x48,ST_ENTRY_LIMIT,entry,&item.entry_index) ||
               object_name_is(item.control,"setting_title") || object_name_is(item.control,"setting_desc") ||
               !st_record(item.control,1532,1,&at) || at!=entry || !read_exact(entry+0x30,&setting,8) || !setting ||
               !st_visible(item.title,&title_visible) || !st_visible(item.control,&control_visible) || title_visible!=control_visible) return FALSE;
            if(description && (!ach_vt(description,TEXT_VTABLE_RVA) ||
               !st_record(description,1532,1,&at) || at!=entry ||
               !st_visible(description,&description_visible) || (description_visible && !title_visible))) return FALSE;
            if(!title_visible) continue;
            item.entry=entry; item.setting=setting; item.kind=st_kind(item.control,setting);
            if(item.kind==ST_INT || item.kind==ST_FLOAT) {
                at=ach_child(item.control,0,1,0x630F7E0u); item.value_widget=ach_child(at,1,2,TEXT_VTABLE_RVA);
                if(!item.value_widget) return FALSE;
            } else if(object_name_is(item.control,"setting_enum")) {
                BOOL drop_visible;
                at=ach_child(item.control,0,2,0x656ECF8u);
                if(!at || !st_visible(at,&drop_visible)) return FALSE;
                if(drop_visible) {
                    at=ach_child(at,1,2,0x6315CE8u);
                    at=ach_child(at,1,2,0x630F7E0u); item.value_widget=ach_child(at,0,2,TEXT_VTABLE_RVA);
                    if(!item.value_widget) return FALSE;
                }
            }
            SettingsItem fresh;
            if(!st_item_sample(doc,&item,&fresh)) return FALSE;
            if(item.kind==ST_BINDING) {
                unsigned added=0;
                if(!st_add_item(doc,&fresh)) return FALSE;
                if(!st_input_expand(doc,&fresh,doc->item+doc->count,ST_ITEM_LIMIT-doc->count,&added)) return FALSE;
                doc->count+=added;
            } else if(!st_add_item(doc,&fresh)) return FALSE;
            if(description_visible) {
                SettingsItem info={0},again;
                info.kind=ST_DESC;info.page=item.page;info.group=item.group;info.group_index=item.group_index;
                info.entry=item.entry;info.entry_index=item.entry_index;info.setting=item.setting;
                info.title=description;info.control=description;
                /* Repeat the supplied entry, graph, text, parent/context and
                 * visibility checks before publishing this read-only row. */
                if(!st_item_sample(doc,&info,&fresh) || !st_item_sample(doc,&info,&again) ||
                   memcmp(&fresh,&again,sizeof(fresh)) || !st_add_item(doc,&fresh)) return FALSE;
            }
        }
    }
    return TRUE;
}
static BOOL st_load(const Menu *menu,SettingsDocument *out) {
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!st_layout(menu,&out->layout) || !st_model(&out->layout,&out->model)) goto fail;
    uintptr_t children[256]; uint32_t count;
    if(!gui_tree_children(out->layout.tabs,children,&count) || count!=out->model.page_count) goto fail;
    out->tab_count=count; out->footer_count=2; out->loaded=TRUE;
    for(unsigned i=0;i<count;++i) {
        SettingsTab *tab=&out->tab[i]; uintptr_t at;
        if(!ach_vt(children[i],0x630F7E0u) || !st_record(children[i],1490,1,&at) || at!=out->model.page[i].address) goto fail;
        tab->page=at; tab->selected=out->model.page[i].selected;
        tab->widget=ach_child(children[i],0,1,BUTTON_VTABLE_RVA); at=ach_child(tab->widget,2,4,0x630F7E0u);
        tab->caption=ach_child(at,0,1,TEXT_VTABLE_RVA);
        if(!st_attached(&out->layout,tab->widget) || !st_text(tab->caption,tab->label,256,FALSE)) goto fail;
    }
    for(unsigned i=0;i<2;++i)
        if(!st_text(out->layout.caption[i],out->footer[i],256,FALSE) ||
           !st_attached(&out->layout,out->layout.button[i]) || !st_enabled(out->layout.button[i],&out->footer_enabled[i])) goto fail;
    if(!st_load_rows(out)) goto fail;
    if(out->model.page[out->model.selected_index].id_valid && out->model.page[out->model.selected_index].id_hash==ST_INPUT_PAGE_HASH) {
        SettingsItem toolbar[4];unsigned toolbar_count=0,extra=0;
        if(!st_input_toolbar(out,toolbar,4,&toolbar_count) || toolbar_count!=4) goto fail;
        memcpy(out->footer[4],out->footer[1],sizeof(out->footer[1]));out->footer_enabled[4]=out->footer_enabled[1];
        for(unsigned i=0;i<toolbar_count;++i) {
            if(toolbar[i].kind==ST_INPUT_FILENAME) { if(!st_add_item(out,&toolbar[i])) goto fail; }
            else {
                if(extra>=3 || wcslen(toolbar[i].label)>=256) goto fail;
                out->footer_extra[extra]=toolbar[i];wcscpy(out->footer[extra+1],toolbar[i].label);
                out->footer_enabled[extra+1]=toolbar[i].enabled;++extra;
            }
        }
        if(extra!=3) goto fail;
        out->footer_count=5;
    }
    if(!st_footer_add_restore(out)) goto fail;
    SettingsModel repeat;
    if(!st_model(&out->layout,&repeat) || memcmp(&out->model,&repeat,sizeof(repeat)) ||
       !st_active_window(menu,out->layout.window,TRUE)) goto fail;
    return TRUE;
fail:
    ZeroMemory(out,sizeof(*out)); return FALSE;
}
static BOOL st_update(const Menu *menu,SettingsDocument *doc) {
    if(!doc) return FALSE;
    SettingsDocument *fresh=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*fresh));
    BOOL ok=fresh && st_load(menu,fresh);
    if(ok) *doc=*fresh; else ZeroMemory(doc,sizeof(*doc));
    if(fresh) {SecureZeroMemory(fresh,sizeof(*fresh));HeapFree(GetProcessHeap(),0,fresh);}
    return ok;
}
static BOOL st_format(const SettingsDocument *doc,unsigned area,unsigned index,WCHAR *out,unsigned cap) {
    if(!out || cap<2) return FALSE;
    out[0]=0;
    if(index>=st_area_count(doc,area)) return FALSE;
    int n=-1;
    if(area==ST_AREA_TABS) {
        SettingsModel current; WCHAR label[256]; uintptr_t parent,page;
        if(!st_model_current(doc,&current) || current.page_count!=doc->tab_count ||
           current.page[index].address!=doc->tab[index].page ||
           !st_attached(&doc->layout,doc->tab[index].widget) ||
           !read_exact(doc->tab[index].widget+0xF0,&parent,8) ||
           !st_record(parent,1490,1,&page) || page!=doc->tab[index].page ||
           !st_text(doc->tab[index].caption,label,256,FALSE)) return FALSE;
        n=swprintf(out,cap,L"Zakładka. %ls. %ls",label,current.page[index].selected?L"Wybrana":L"Niewybrana");
    } else if(area==ST_AREA_FOOTER) {
        SettingsModel current; WCHAR label[256]; BOOL enabled;
        int native_index=st_footer_native_index(doc,index);
        if(native_index<0) {
            SettingsItem fresh;
            if(!st_footer_extra_current(doc,index,&fresh)) return FALSE;
            if(!SI_INPUT_ACTIONS_ENABLED)
                n=swprintf(out,cap,L"%ls. %ls. Obsługa profilu sterowania tymczasowo wyłączona.",
                    fresh.kind==ST_INPUT_RESTORE?L"Przycisk warstwy dostępności":L"Przycisk",fresh.label);
            else if(fresh.kind==ST_INPUT_RESTORE)
                n=swprintf(out,cap,L"Przycisk warstwy dostępności. %ls. Cofnięcie nie zmienia wcześniej zapisanych plików.",fresh.label);
            else n=swprintf(out,cap,L"Przycisk. %ls. %ls",fresh.label,fresh.enabled?L"Enter aktywuje":L"Niedostępny");
            if(n<0 || (unsigned)n>=cap) {out[0]=0;return FALSE;}return TRUE;
        }
        if(!st_model_current(doc,&current) || !st_text(doc->layout.caption[native_index],label,256,FALSE) ||
           !st_attached(&doc->layout,doc->layout.button[native_index]) || !st_enabled(doc->layout.button[native_index],&enabled)) return FALSE;
        n=swprintf(out,cap,L"Przycisk. %ls. %ls%ls",label,enabled?L"Enter aktywuje":L"Niedostępny",
            native_index==ST_SAVE_CLOSE?L". Zamknięcie uruchamia zapis ustawień i bieżącego profilu przypisań.":L"");
    } else {
        SettingsItem item;
        if(!st_item_current(doc,index,&item)) return FALSE;
        const WCHAR *state=item.enabled?L"":L" Niedostępne.";
        const WCHAR *event=item.value.event_requirement==2?L" Zmiana wymaga ponownego uruchomienia gry.":
            item.value.event_requirement==1?L" Zmiana wymaga zapisania ustawień.":L"";
        if(item.kind==ST_GROUP) n=swprintf(out,cap,L"Grupa. %ls",item.label);
        else if(item.kind==ST_BINDING) n=swprintf(out,cap,L"Grupa przypisań. %ls",item.label);
        else if(item.kind==ST_BOOL) n=swprintf(out,cap,L"Pole wyboru. %ls. %ls.%ls%ls%ls",item.label,item.value.bits?L"Zaznaczone":L"Niezaznaczone",state,event,
            ach_vt(item.setting,0x65413B8u)?L" Zmiana przekazuje wybór zgody na opcjonalną telemetrię do Paradox. Odczyt potwierdza wartość w grze.":L"");
        else if(item.kind==ST_INT || item.kind==ST_FLOAT) n=swprintf(out,cap,L"Suwak. %ls. %ls.%ls%ls",item.label,item.display,state,event);
        else if(item.kind==ST_ENUM) n=swprintf(out,cap,L"Lista wyboru. %ls. %ls.%ls%ls",item.label,item.display,state,event);
        else if(item.kind==ST_STRING) n=swprintf(out,cap,L"Pole edycyjne. %ls. %ls.%ls%ls Enter otwiera edytor.",item.label,*item.display?item.display:L"Puste",state,event);
        else if(item.kind==ST_INPUT_SLOT) n=swprintf(out,cap,SI_INPUT_ACTIONS_ENABLED?
            L"Przycisk. %ls. %ls.%ls Enter otwiera zmianę przypisania.":
            L"%ls. %ls.%ls Edycja przypisań tymczasowo wyłączona.",item.label,st_input_assignment_text(item.input_present,item.display),state);
        else if(item.kind==ST_INPUT_FILENAME) {
            WCHAR filename[ST_TEXT_LIMIT]={0};
            if(!st_input_filename(doc,filename,ST_TEXT_LIMIT)) return FALSE;
            n=swprintf(out,cap,SI_INPUT_ACTIONS_ENABLED?L"Pole edycyjne. %ls. %ls.%ls Enter otwiera edytor.":
                L"%ls. %ls.%ls Edycja profilu sterowania tymczasowo wyłączona.",item.label,*filename?filename:L"Puste",state);
            SecureZeroMemory(filename,sizeof(filename));
        }
        else if(item.kind==ST_CALLBACK) n=swprintf(out,cap,L"Przycisk. %ls.%ls Aktywacja tego typu przycisku nie jest jeszcze dostępna.",item.label,state);
        else if(item.kind==ST_DESC) n=swprintf(out,cap,L"%ls",item.label);
        else n=swprintf(out,cap,L"%ls. %ls. Ten typ kontrolki nie ma jeszcze obsługi zmiany.",item.label,item.display);
    }
    if(n<0 || (unsigned)n>=cap) { out[0]=0; return FALSE; }
    return TRUE;
}

#include "settings_tooltip.inc"
#include "settings_input_content.inc"
#endif
