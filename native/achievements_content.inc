/* Exact-build Achievements: the real filtered logical model and attached GUI.
 * Sources: EU5 GUI override, targeted Ghidra and inverse trial PID27540.
 * Text outside the scroll viewport is part of the logical list. Group collapse
 * is a visual presentation control; it does not discard filtered model rows. */
#define ACH_GROUP_LIMIT 5u
#define ACH_ROW_LIMIT 256u
#define ACH_MODEL_ROW_STRIDE 0x80u
#define ACH_ITEM_LIMIT (ACH_GROUP_LIMIT*(ACH_ROW_LIMIT+1u)+4u)
typedef struct AchLayout {
    uintptr_t window,context,root,close,tabs[2],captions[2],title,groups;
} AchLayout;
typedef struct AchGroup {
    uintptr_t model,all,visible,gui_rows,title,counter;
    int32_t all_count,visible_count; unsigned char collapsed;
} AchGroup;
typedef struct AchModel {
    uintptr_t address,groups; int32_t count,filter;
    AchGroup group[ACH_GROUP_LIMIT];
} AchModel;
enum { ACH_FILTER_ALL,ACH_FILTER_UNLOCKED,ACH_GROUP,ACH_ROW,ACH_EMPTY,ACH_CLOSE };
typedef struct AchItem { unsigned kind,group; uintptr_t model; unsigned slot; } AchItem;
typedef struct AchDocument {
    AchLayout layout; AchModel model; AchItem items[ACH_ITEM_LIMIT];
    unsigned count,rows; int selection; BOOL loaded;
    unsigned view[ACH_ITEM_LIMIT],view_count,expanded;
} AchDocument;
#include "achievements_tree.inc"
static const WCHAR *ach_filter_labels[2]={L"Pokaż wszystkie osiągnięcia",L"Pokaż zdobyte osiągnięcia"};
static BOOL ach_pdx_equals(uintptr_t at,const char *value) {
    char bytes[129],repeat[129]; unsigned length;
    return pdx_read_utf8(at,bytes,repeat,128,&length) && !strcmp(bytes,value);
}
static BOOL ach_vt(uintptr_t at,unsigned rva) {
    uintptr_t vt; return at && read_exact(at,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+rva;
}
static uintptr_t ach_child(uintptr_t at,unsigned index,unsigned expected,unsigned vt) {
    uintptr_t children[256],parent; uint32_t count;
    if(!gui_tree_children(at,children,&count) || count!=expected || index>=count ||
       !read_exact(children[index]+0xF0,&parent,8) || parent!=at || !ach_vt(children[index],vt)) return 0;
    return children[index];
}
static BOOL ach_layout(const Menu *menu,AchLayout *out) {
    uintptr_t window=0,at,body,context,root; Candidate candidate;
    WCHAR labels[MENU_COUNT][64],label[64]; uint32_t flags;
    ZeroMemory(out,sizeof(*out));
    if(!menu->root_snapshot || !gui_roots_match_found(&menu->found) ||
       read_menu(menu,labels)!=CONTEXT_BLOCKED ||
       achievements_family_state(&menu->found,&window)!=1 || !window ||
       !read_candidate(window,(uintptr_t)GetModuleHandleW(NULL)+WINDOW_VTABLE_RVA,&candidate) ||
       candidate.parent!=menu->found.achievements.parent || (candidate.state&0xFFFFFu)!=0x24000u ||
       !object_name_is(window,"achievements_window") || !tool_dialogs_empty(&menu->found) ||
       !read_exact(menu->found.settings.address+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4018u ||
       !read_exact(window+0xE0,&context,8) || !context || !read_exact(context+0xD8,&root,8) ||
       !object_name_is(root,"_root_") || !credits_parent_chain(window,context,root,TRUE)) return FALSE;
    at=ach_child(window,0,2,UBER_WIDGET_VTABLE_RVA);
    out->close=ach_child(at,1,2,BUTTON_VTABLE_RVA);
    body=ach_child(window,1,2,0x630FE00u);
    at=ach_child(body,0,3,UBER_WIDGET_VTABLE_RVA);
    at=ach_child(at,0,1,0x630FE00u);
    at=ach_child(at,0,1,UBER_WIDGET_VTABLE_RVA);
    at=ach_child(at,4,5,0x630F7E0u);
    out->title=ach_child(at,0,1,TEXT_VTABLE_RVA);
    if(!menu_info_stable_text(out->title,label) || wcscmp(label,L"Osiągnięcia")) return FALSE;
    at=ach_child(body,1,3,UBER_WIDGET_VTABLE_RVA);
    at=ach_child(at,0,1,0x630F7E0u);
    at=ach_child(at,0,1,0x6319C88u);
    at=ach_child(at,0,3,UBER_WIDGET_VTABLE_RVA);
    at=ach_child(at,0,1,0x630F7E0u);
    for(unsigned i=0;i<2;++i) {
        out->tabs[i]=ach_child(at,i,3,BUTTON_VTABLE_RVA);
        uintptr_t caption=ach_child(out->tabs[i],0,3,0x630F7E0u);
        out->captions[i]=ach_child(caption,0,1,TEXT_VTABLE_RVA);
        if(!menu_info_stable_text(out->captions[i],label) || wcscmp(label,ach_filter_labels[i]) ||
           !credits_parent_chain(out->tabs[i],context,root,TRUE)) return FALSE;
    }
    /* Possible is hidden in this main-menu variant. Do not silently interpret
     * a campaign window using this main-menu layout. */
    uintptr_t possible=ach_child(at,2,3,BUTTON_VTABLE_RVA);
    if(!read_exact(possible+0xD8,&flags,4) || !(flags&8u)) return FALSE;
    at=ach_child(body,2,3,0x630FE00u);
    at=ach_child(at,0,1,0x6319C88u);
    at=ach_child(at,0,4,UBER_WIDGET_VTABLE_RVA);
    at=ach_child(at,0,1,0x630FE00u);
    out->groups=ach_child(at,0,2,0x630FE00u);
    if(!out->close || !out->groups || !credits_parent_chain(out->close,context,root,TRUE)) return FALSE;
    out->window=window; out->context=context; out->root=root; return TRUE;
}
static BOOL ach_vector(uintptr_t field,unsigned limit,unsigned stride,uintptr_t *array,int32_t *count) {
    int32_t capacity; uintptr_t again; int32_t repeat;
    if(!read_exact(field,array,8) || !read_exact(field+8,&capacity,4) || !read_exact(field+12,count,4) ||
       *count<0 || (unsigned)*count>limit || capacity<*count || capacity>4096 ||
       (*count && (!*array || *array>UINTPTR_MAX-(uintptr_t)*count*stride)) ||
       !read_exact(field,&again,8) || again!=*array || !read_exact(field+12,&repeat,4) || repeat!=*count) return FALSE;
    return TRUE;
}
static BOOL ach_model_at(uintptr_t manager,const AchLayout *layout,AchModel *out) {
    uintptr_t array,base=(uintptr_t)GetModuleHandleW(NULL); int32_t count;
    ZeroMemory(out,sizeof(*out));
    if(!ach_vector(manager+0x60,8,72,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t owner,callback_vt,callback_owner,window;
        uintptr_t record=array+(uintptr_t)i*72;
        if(!read_exact(record,&owner,8) || !read_exact(owner+0x28,&window,8)) return FALSE;
        if(window!=layout->window) continue;
        if(out->address || !ach_vt(owner,0x642FD80u) || !ach_vt(owner+0x10,0x642F560u) ||
           !ach_vt(owner+0x58,0x642FB58u) || !read_exact(record+8,&callback_vt,8) || callback_vt!=base+0x642F588u ||
           !read_exact(record+16,&callback_owner,8) || callback_owner!=owner ||
           !ach_pdx_equals(owner+0x40,"achievements_window") ||
           !ach_vector(owner+0x60,ACH_GROUP_LIMIT,0x78,&out->groups,&out->count) || out->count!=5 ||
           !read_exact(owner+0x78,&out->filter,4) || (out->filter!=0 && out->filter!=2)) return FALSE;
        out->address=owner;
    }
    return out->address!=0;
}
static BOOL ach_model_read(const AchLayout *layout,AchModel *out) {
    uintptr_t manager,again,base=(uintptr_t)GetModuleHandleW(NULL);
    if(!read_exact(base+0x8357198u,&manager,8) || !manager || !ach_model_at(manager,layout,out)) return FALSE;
    uintptr_t gui[256]; uint32_t gui_count;
    if(!gui_tree_children(layout->groups,gui,&gui_count) || gui_count!=(unsigned)out->count) return FALSE;
    for(int32_t i=0;i<out->count;++i) {
        AchGroup *group=&out->group[i]; uintptr_t at;
        group->model=out->groups+(uintptr_t)i*0x78;
        if(!ach_vt(group->model,0x642FB08u) || !read_exact(group->model+8,&group->collapsed,1) || group->collapsed>1 ||
           !ach_vector(group->model+0x48,ACH_ROW_LIMIT,ACH_MODEL_ROW_STRIDE,&group->all,&group->all_count) ||
           !ach_vector(group->model+0x60,ACH_ROW_LIMIT,8,&group->visible,&group->visible_count) ||
           group->visible_count>group->all_count || (out->filter==0 && group->visible_count!=group->all_count) ||
           !ach_vt(gui[i],0x630F7E0u) || !linked_child(layout->groups,gui[i])) return FALSE;
        uintptr_t body=ach_child(gui[i],0,1,0x630FE00u);
        at=ach_child(body,0,2,UBER_WIDGET_VTABLE_RVA);
        at=ach_child(at,0,1,0x630F7E0u);
        group->title=ach_child(at,2,6,TEXT_VTABLE_RVA);
        at=ach_child(at,4,6,0x630F7E0u);
        group->counter=ach_child(at,1,3,TEXT_VTABLE_RVA);
        at=ach_child(body,1,2,0x630FE00u);
        group->gui_rows=ach_child(at,0,1,0x630FE00u);
        uintptr_t rows[256]; uint32_t rows_count;
        if(!group->title || !group->counter || !gui_tree_children(group->gui_rows,rows,&rows_count) ||
           rows_count!=(unsigned)group->visible_count) return FALSE;
    }
    return read_exact(base+0x8357198u,&again,8) && again==manager;
}
static BOOL ach_plain_text(uintptr_t field,WCHAR *out,unsigned capacity) {
    char bytes[8193],repeat[8193]; unsigned length;
    if(!pdx_read_utf8(field,bytes,repeat,8192,&length) || !length ||
       MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,out,(int)capacity)<=0) return FALSE;
    for(unsigned i=0;out[i];++i) {
        if(out[i]==L'\n' || out[i]==L'\r' || out[i]==L'\t') out[i]=L' ';
        else if(out[i]<32) return FALSE; /* Unknown rich markup is not guessed. */
    }
    return TRUE;
}
static BOOL ach_row_read(uintptr_t row,WCHAR name[256],WCHAR description[2048],BOOL *unlocked) {
    uintptr_t achievement,api,vt,function,again; unsigned char state,repeat;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!read_exact(row,&achievement,8) || !achievement || !read_exact(achievement+0x10,&api,8) || !api ||
       !read_exact(api,&vt,8) || vt!=base+0x65459F0u || !read_exact(vt+0x28,&function,8) || function!=base+0x19636D0u ||
       !read_exact(api+0x40,&state,1) || state>1 || !ach_plain_text(row+8,name,256) ||
       !ach_plain_text(row+0x18,description,2048) || !read_exact(row,&again,8) || again!=achievement ||
       !read_exact(achievement+0x10,&again,8) || again!=api || !read_exact(api+0x40,&repeat,1) || repeat!=state) return FALSE;
    *unlocked=state!=0; return TRUE;
}
static BOOL ach_row_gui(uintptr_t gui,uintptr_t row) {
    WCHAR name[256],description[2048],text[MAX_TESTER_TEXT]; BOOL unlocked; uint32_t flags[2];
    if(!ach_vt(gui,UBER_WIDGET_VTABLE_RVA) || !ach_row_read(row,name,description,&unlocked)) return FALSE;
    uintptr_t at=ach_child(gui,1,2,0x630F7E0u);
    at=ach_child(at,0,1,0x630FE00u);
    uintptr_t name_node=ach_child(at,0,2,TEXT_VTABLE_RVA);
    at=ach_child(at,1,2,0x6319C88u);
    at=ach_child(at,0,2,0x630FE00u);
    uintptr_t description_node=ach_child(at,0,1,TEXT_VTABLE_RVA);
    if(!read_text_field(name_node,text) || wcscmp(text,name) ||
       !read_text_field(description_node,text) || wcscmp(text,description)) return FALSE;
    at=ach_child(gui,0,2,UBER_WIDGET_VTABLE_RVA);
    at=ach_child(at,0,1,UBER_WIDGET_VTABLE_RVA);
    uintptr_t locked=ach_child(at,1,6,UBER_WIDGET_VTABLE_RVA);
    uintptr_t achieved=ach_child(at,2,6,UBER_WIDGET_VTABLE_RVA);
    return read_exact(locked+0xD8,&flags[0],4) && read_exact(achieved+0xD8,&flags[1],4) &&
        ((flags[0]&8u)!=0)==unlocked && ((flags[1]&8u)==0)==unlocked;
}
static BOOL ach_row_member(const AchGroup *group,uintptr_t row) {
    return group->all && group->all_count>0 && group->all_count<=(int32_t)ACH_ROW_LIMIT && row>=group->all &&
        !((row-group->all)%ACH_MODEL_ROW_STRIDE) && (row-group->all)/ACH_MODEL_ROW_STRIDE<(uintptr_t)group->all_count;
}
static BOOL ach_document_load(AchDocument *doc,const AchLayout *layout) {
    AchModel model,repeat; unsigned count=2,rows_total=0;
    ZeroMemory(doc,sizeof(*doc));
    if(!ach_model_read(layout,&model)) return FALSE;
    doc->items[0]=(AchItem){ACH_FILTER_ALL,0,0,0}; doc->items[1]=(AchItem){ACH_FILTER_UNLOCKED,0,0,0};
    for(int32_t g=0;g<model.count;++g) {
        AchGroup *group=&model.group[g]; WCHAR title[64],model_title[64];
        if(!menu_info_stable_text(group->title,title) || !ach_plain_text(group->model+0x20,model_title,64) ||
           wcscmp(title,model_title)) return FALSE;
        if(!group->visible_count) continue;
        doc->items[count++]=(AchItem){ACH_GROUP,(unsigned)g,group->model,0};
        uintptr_t gui[256]; uint32_t gui_count;
        if(!gui_tree_children(group->gui_rows,gui,&gui_count) || gui_count!=(unsigned)group->visible_count) return FALSE;
        uintptr_t seen[ACH_ROW_LIMIT];
        for(int32_t i=0;i<group->visible_count;++i) {
            uintptr_t row;
            if(count>=ACH_ITEM_LIMIT-1 || !read_exact(group->visible+(uintptr_t)i*8,&row,8) || !ach_row_member(group,row) ||
               !ach_row_gui(gui[i],row)) return FALSE;
            for(int32_t j=0;j<i;++j) if(seen[j]==row) return FALSE;
            seen[i]=row;
            doc->items[count++]=(AchItem){ACH_ROW,(unsigned)g,row,(unsigned)i}; ++rows_total;
        }
    }
    if(!rows_total) doc->items[count++]=(AchItem){ACH_EMPTY,0,0,0};
    doc->items[count++]=(AchItem){ACH_CLOSE,0,0,0};
    if(!ach_model_read(layout,&repeat) || memcmp(&model,&repeat,sizeof(model))) return FALSE;
    doc->layout=*layout; doc->model=model; doc->count=count; doc->rows=rows_total; doc->loaded=TRUE;
    if(!ach_tree_build(doc,0)) { doc->loaded=FALSE; return FALSE; }
    return TRUE;
}
static BOOL ach_document_current(const AchDocument *doc,const Menu *menu) {
    AchLayout layout; AchModel model;
    return doc->loaded && ach_layout(menu,&layout) && !memcmp(&layout,&doc->layout,sizeof(layout)) &&
        ach_model_read(&layout,&model) && !memcmp(&model,&doc->model,sizeof(model));
}
static BOOL ach_format_item(const AchDocument *doc,BOOL introduction,WCHAR out[MAX_TESTER_SPEECH]) {
    const AchItem *selected=ach_selected_item(doc);
    if(!selected) return FALSE;
    AchItem item=*selected; WCHAR content[MAX_TESTER_TEXT]; int written;
    switch(item.kind) {
        case ACH_FILTER_ALL: case ACH_FILTER_UNLOCKED:
            written=swprintf(content,MAX_TESTER_TEXT,L"%ls. Filtr%ls. Enter wybiera filtr.",ach_filter_labels[item.kind],
                doc->model.filter==(item.kind==ACH_FILTER_ALL?0:2) ? L", wybrany" : L""); break;
        case ACH_GROUP: {
            WCHAR title[64],counter[64];
            if(item.group>=ACH_GROUP_LIMIT || !menu_info_stable_text(doc->model.group[item.group].title,title) ||
               !menu_info_stable_text(doc->model.group[item.group].counter,counter)) return FALSE;
            BOOL expanded=(doc->expanded&(1u<<item.group))!=0;
            written=swprintf(content,MAX_TESTER_TEXT,L"%ls. Grupa trudności, poziom 1, %ls. Licznik: %ls. %ls",
                title,expanded?L"rozwinięta":L"zwinięta",counter,
                expanded?L"Prawa strzałka przechodzi do pierwszego osiągnięcia. Lewa zwija grupę.":L"Prawa strzałka rozwija grupę."); break;
        }
        case ACH_ROW: {
            WCHAR name[256],description[2048]; BOOL unlocked; uintptr_t current;
            if(item.group>=ACH_GROUP_LIMIT || item.slot>=(unsigned)doc->model.group[item.group].visible_count ||
               !read_exact(doc->model.group[item.group].visible+(uintptr_t)item.slot*8,&current,8) || current!=item.model ||
               !ach_row_read(item.model,name,description,&unlocked) || (doc->model.filter==2 && !unlocked)) return FALSE;
            written=swprintf(content,MAX_TESTER_TEXT,L"%ls. Osiągnięcie, %ls. Poziom 2. %ls Lewa strzałka wraca do grupy.",name,unlocked?L"zdobyte":L"niezdobyte",description); break;
        }
        case ACH_EMPTY: written=swprintf(content,MAX_TESTER_TEXT,L"Brak osiągnięć spełniających wybrany filtr."); break;
        case ACH_CLOSE: written=swprintf(content,MAX_TESTER_TEXT,L"Zamknij. Przycisk. Enter lub Escape zamyka Osiągnięcia."); break;
        default: return FALSE;
    }
    if(written<=0 || written>=(int)MAX_TESTER_TEXT) return FALSE;
    written=swprintf(out,MAX_TESTER_SPEECH,L"%ls%ls Pozycja %d z %u.",introduction?
        L"Osiągnięcia. Drzewo. Góra i Dół zmieniają wybór. Prawa rozwija grupę, Lewa zwija lub wraca do grupy. Home wybiera pierwszy filtr, End Zamknij. " : L"",
        content,doc->selection+1,doc->view_count);
    return written>0 && written<(int)MAX_TESTER_SPEECH;
}
