#ifndef EU5ACCESS_TOOLTIP_SETTINGS_SOURCE
#define EU5ACCESS_TOOLTIP_SETTINGS_SOURCE
/* Include after settings content/binding/activation and GUI-root discovery.
 * The caller supplies an already fully validated, resident Menu/document/item.
 * Capture selects this source's dependencies. Current rereads exact bounded
 * ranges. ST_INPUT_SLOT additionally samples the production selected row twice
 * and compares its normalized binding stamp; those samples validate bounded
 * page/group/entry pointer vectors through st_model, without profile content.
 * No game getter, expression, callback or action is invoked. Foreground, HWND,
 * request serial/generation and the physical-key deadline remain caller guards.
 * Full source validation at request start/end remains mandatory. */
#define TTS_RANGE_LIMIT 512u
#define TTS_BYTES_LIMIT (96u*1024u)
#define TTS_RANGE_BYTES 8193u
#define TTS_CHAIN_LIMIT 32u
typedef struct TtsRange {uintptr_t address;unsigned offset,length;} TtsRange;
typedef struct TtsSettingsProof {
    SettingsLayout layout;
    SettingsModel model;
    SettingsItem item;
    StInputStamp input_stamp;
    uintptr_t source,panel,dialog[GUI_ROOT_EXPECTED_CONTEXTS],root[GUI_ROOT_EXPECTED_CONTEXTS];
    unsigned area,index,root_count,range_count,bytes;
    BOOL valid;
    TtsRange range[TTS_RANGE_LIMIT];
    unsigned char value[TTS_BYTES_LIMIT];
} TtsSettingsProof;
static BOOL tts_pointer(uintptr_t at,unsigned size) {
    return at>=0x10000u && at<=UINT64_C(0x00007FFFFFFFFFFF)-size;
}
static BOOL tts_watch(TtsSettingsProof *p,uintptr_t at,void *out,unsigned size) {
    if(!p || !size || size>TTS_RANGE_BYTES || !tts_pointer(at,size))return FALSE;
    for(unsigned i=0;i<p->range_count;++i)if(p->range[i].address==at && p->range[i].length==size) {
        unsigned char fresh[TTS_RANGE_BYTES];
        BOOL ok=read_exact(at,fresh,size) && !memcmp(fresh,p->value+p->range[i].offset,size);
        if(ok && out)memcpy(out,fresh,size);
        SecureZeroMemory(fresh,sizeof(fresh));return ok;
    }
    if(p->range_count==TTS_RANGE_LIMIT || size>TTS_BYTES_LIMIT-p->bytes)return FALSE;
    TtsRange *r=&p->range[p->range_count];r->address=at;r->offset=p->bytes;r->length=size;
    if(!read_exact(at,p->value+p->bytes,size))return FALSE;
    if(out)memcpy(out,p->value+p->bytes,size);
    ++p->range_count;p->bytes+=size;return TRUE;
}
static BOOL tts_vt(TtsSettingsProof *p,uintptr_t at,unsigned rva) {
    uintptr_t vt=0;return tts_watch(p,at,&vt,8) && vt==(uintptr_t)GetModuleHandleW(NULL)+rva;
}
static BOOL tts_vector_header(TtsSettingsProof *p,uintptr_t field,unsigned limit,unsigned stride,
                              uintptr_t *array,unsigned *count) {
    unsigned char h[16];int32_t capacity=0,n=0;uintptr_t data=0;
    if(!tts_watch(p,field,h,sizeof(h)))return FALSE;
    memcpy(&data,h,8);memcpy(&capacity,h+8,4);memcpy(&n,h+12,4);
    if(!stride || n<0 || (unsigned)n>limit || capacity<n || capacity>4096 ||
       (n && ((unsigned)n>UINT32_MAX/stride || !tts_pointer(data,(unsigned)n*stride))))return FALSE;
    *array=data;*count=(unsigned)n;return TRUE;
}
static BOOL tts_vector(TtsSettingsProof *p,uintptr_t field,unsigned limit,unsigned stride,
                       uintptr_t *array,unsigned *count) {
    return tts_vector_header(p,field,limit,stride,array,count) &&
        (!*count || (*count<=TTS_RANGE_BYTES/stride && tts_watch(p,*array,NULL,*count*stride)));
}
static BOOL tts_slot(TtsSettingsProof *p,uintptr_t field,unsigned limit,unsigned index,
                     uintptr_t expected,uintptr_t *array_out) {
    uintptr_t array=0,at=0;unsigned count=0;
    if(!tts_vector(p,field,limit,8,&array,&count) || index>=count ||
       !tts_watch(p,array+(uintptr_t)index*8u,&at,8) || at!=expected)return FALSE;
    if(array_out)*array_out=array;return TRUE;
}
/* Same tagged UTF-8 string contract as pdx_string.inc; bytes stay private. */
static BOOL tts_string(TtsSettingsProof *p,uintptr_t field,char bytes[8193],unsigned *length) {
    unsigned char h[16];uint32_t size=0,capacity=0;uintptr_t data=0;
    if(!tts_watch(p,field,h,sizeof(h)))return FALSE;
    if(!(h[15]&0x80u)) {
        size=h[15];if(size>14u || h[size] || (size && memchr(h,0,size)))return FALSE;
        memcpy(bytes,h,size+1u);
    } else {
        memcpy(&data,h,8);memcpy(&size,h+8,4);memcpy(&capacity,h+12,4);capacity&=0x7FFFFFFFu;
        if(size>8192u || capacity<=size || !tts_watch(p,data,bytes,size+1u) ||
           bytes[size] || (size && memchr(bytes,0,size)))return FALSE;
    }
    *length=size;return TRUE;
}
static BOOL tts_text(TtsSettingsProof *p,uintptr_t widget,const WCHAR *expected,BOOL clean) {
    char bytes[8193];WCHAR text[ST_TEXT_LIMIT];unsigned length=0;BOOL ok=FALSE;
    if(tts_vt(p,widget,TEXT_VTABLE_RVA) && tts_string(p,widget+0x3C8,bytes,&length) &&
       MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,text,ST_TEXT_LIMIT)>0 &&
       (!clean || st_clean_label(text)) && (!expected || !wcscmp(text,expected)))ok=TRUE;
    SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(text,sizeof(text));return ok;
}
static BOOL tts_name(TtsSettingsProof *p,uintptr_t widget,const char *expected) {
    char bytes[8193];unsigned length=0;
    BOOL ok=tts_string(p,widget+0x198,bytes,&length) && (!expected || !strcmp(bytes,expected));
    SecureZeroMemory(bytes,sizeof(bytes));return ok;
}
static BOOL tts_entry_tooltip(TtsSettingsProof *p,uintptr_t entry) {
    /* GetTooltip39FC30 -> 2B174C0 -> 6CAB60 returns GUI entry1532+20,
     * a CUTF8String. Track header and actual heap bytes, never make a panel
     * from this body or copy it to a diagnostic. Empty is a valid dependency. */
    char bytes[8193];unsigned length=0;
    BOOL ok=tts_string(p,entry+0x20,bytes,&length);
    SecureZeroMemory(bytes,sizeof(bytes));return ok;
}
/* Watch all bounded supply records so a newly inserted nearer/duplicate type
 * cannot silently change this source's resolved model. Inactive unions are
 * copied as identity bytes; they are never interpreted or called. */
static BOOL tts_record(TtsSettingsProof *p,uintptr_t widget,uint32_t type,
                       BOOL required,uintptr_t *value,unsigned *tag,unsigned *supplied) {
    uintptr_t supply=0,array=0;unsigned count=0,matches=0;unsigned char records[32u*64u],initialized=0;
    *value=0;*tag=*supplied=0;
    if(!tts_watch(p,widget+0xE8,&supply,8))return FALSE;
    if(!supply)return !required;
    if(!tts_watch(p,supply+0x101,&initialized,1) || initialized!=1u ||
       !tts_vector(p,supply+0x90,32,64,&array,&count))return FALSE;
    if(count && !tts_watch(p,array,records,count*64u))return FALSE;
    for(unsigned i=0;i<count;++i) {
        const unsigned char *record=records+i*64u;uint32_t actual=0;
        memcpy(&actual,record+0x38,4);if(actual!=type)continue;
        if(++matches!=1u || record[0x30]>1u || record[0x3C]>1u)return FALSE;
        memcpy(value,record,8);*tag=record[0x30];*supplied=record[0x3C];
    }
    return matches==1u || (!required && !matches);
}
static BOOL tts_exact_record(TtsSettingsProof *p,uintptr_t widget,uint32_t type,
                             unsigned expected_tag,uintptr_t expected) {
    uintptr_t value=0;unsigned tag=0,supplied=0;
    return tts_record(p,widget,type,TRUE,&value,&tag,&supplied) &&
        supplied==1u && tag==expected_tag && value==expected;
}
static BOOL tts_child(TtsSettingsProof *p,uintptr_t parent,unsigned index,unsigned count,
                      unsigned vt,uintptr_t *out) {
    uintptr_t array=0,child=0;unsigned n=0;
    if(!tts_vector(p,parent+0xF8,256,8,&array,&n) || n!=count || index>=n ||
       !tts_watch(p,array+(uintptr_t)index*8u,&child,8) || !tts_vt(p,child,vt))return FALSE;
    *out=child;return TRUE;
}
/* A physical chain plus its complete bounded sibling arrays. Current compares
 * those arrays in bulk, retaining the initial reciprocal/unique-slot proof. */
static BOOL tts_chain(TtsSettingsProof *p,uintptr_t start,uintptr_t stop,BOOL strict) {
    uintptr_t seen[TTS_CHAIN_LIMIT];unsigned depth=0;uintptr_t at=start;
    while(depth<TTS_CHAIN_LIMIT) {
        uintptr_t vt=0,context=0,parent=0,array=0;unsigned count=0;uint32_t flags=0;
        float alpha[2];
        for(unsigned i=0;i<depth;++i)if(seen[i]==at)return FALSE;
        seen[depth++]=at;
        if(!tts_watch(p,at,&vt,8) || !vt || !tts_watch(p,at+0xD8,&flags,4) ||
           !tts_watch(p,at+0xE0,&context,8) || !tts_watch(p,at+0xF0,&parent,8) ||
           !tts_watch(p,at+0x110,alpha,sizeof(alpha)))return FALSE;
        if(context!=p->layout.context || (flags&0x18u) ||
           (strict && ((flags&2u) || alpha[0]!=1 || alpha[1]!=1)))return FALSE;
        if(at==stop)return TRUE;
        if(!parent || !tts_vector(p,parent+0xF8,256,8,&array,&count))return FALSE;
        uintptr_t children[256];unsigned matches=0;
        if(count && !tts_watch(p,array,children,count*8u))return FALSE;
        for(unsigned i=0;i<count;++i)if(children[i]==at)++matches;
        if(matches!=1u)return FALSE;at=parent;
    }
    return FALSE;
}
static BOOL tts_surface(TtsSettingsProof *p,const Menu *menu) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),pointer=0,context=0;
    unsigned char roots[GUI_ROOT_SLOTS*16u];
    if(!menu || !menu->root_snapshot || !menu->found.tool_dialog_count ||
       menu->found.tool_dialog_count>GUI_ROOT_EXPECTED_CONTEXTS ||
       !gui_roots_match_found(&menu->found) || !tool_dialogs_empty(&menu->found) ||
       !tts_watch(p,base+GUI_ROOT_TABLE_RVA,roots,sizeof(roots)) ||
       !tts_chain(p,p->layout.window,p->layout.root,TRUE) ||
       !tts_vt(p,p->layout.window,WINDOW_VTABLE_RVA) ||
       !tts_name(p,p->layout.window,"jomini_settings_window") ||
       !tts_name(p,p->layout.root,"_root_"))return FALSE;
    p->panel=menu->panel;p->root_count=menu->found.tool_dialog_count;
    const unsigned lists[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    const unsigned focuses[2]={0x118,0x120},captures[3]={0x130,0x148,0x150};
    unsigned active=0;
    for(unsigned r=0;r<p->root_count;++r) {
        uintptr_t root=menu->found.tool_dialogs[r].parent,dialog=menu->found.tool_dialogs[r].address,array=0;
        unsigned count=0;uint32_t n=0;
        p->root[r]=root;p->dialog[r]=dialog;
        if(!tts_vt(p,root,WIDGET_VTABLE_RVA) || !tts_vt(p,dialog,WIDGET_VTABLE_RVA) ||
           !tts_watch(p,root+0xE0,&context,8) || !context ||
           !tts_watch(p,context+0xD8,&pointer,8) || pointer!=root ||
           !tts_watch(p,context+0xE0,&pointer,8) ||
           !tts_vector(p,root+0xF8,256,8,&array,&count) ||
           !tts_watch(p,dialog+0xF0,&pointer,8) || pointer!=root ||
           !tts_name(p,dialog,"_tools_dialog_") ||
           !tts_vector(p,dialog+0xF8,256,8,&array,&count) || count)return FALSE;
        if(context==p->layout.context)++active;
        if(!tts_watch(p,context+0x110,&pointer,8))return FALSE;
        for(unsigned i=0;i<5u;++i)if(!tts_watch(p,context+lists[i],&n,4) || n)return FALSE;
        for(unsigned i=0;i<2u;++i) {
            if(!tts_watch(p,context+focuses[i],&pointer,8))return FALSE;
            if(pointer && context==p->layout.context && !tts_chain(p,pointer,p->layout.window,FALSE))return FALSE;
        }
        for(unsigned i=0;i<3u;++i)if(!tts_watch(p,context+captures[i],&pointer,8) || pointer)return FALSE;
    }
    return active==1u;
}
static BOOL tts_value(TtsSettingsProof *p,const SettingsItem *item) {
    uintptr_t type=0,payload=0,disabled=0;uint64_t bits=0;unsigned size=0;StValue actual={0};unsigned char scratch[16];
    if(!tts_watch(p,item->setting,NULL,8) || !tts_watch(p,item->setting+0xA8,scratch,9))return FALSE;
    memcpy(&disabled,scratch,8);
    if(item->kind==ST_BOOL || item->kind==ST_INT || item->kind==ST_FLOAT || item->kind==ST_ENUM) {
        if(!st_value(item->setting,item->kind,0x100,&actual) || memcmp(&actual,&item->value,sizeof(actual)) ||
           !tts_watch(p,item->setting+0x100,&type,8) ||
           (type&~(uintptr_t)1)!=item->value.variant_type)return FALSE;
        size=item->kind==ST_BOOL?1u:4u;payload=item->setting+0x108;
        if((type&1u) && !tts_watch(p,payload,&payload,8))return FALSE;
        if(!tts_watch(p,payload,&bits,size) || bits!=item->value.bits ||
           (!disabled)!=item->value.enabled || scratch[8]!=item->value.event_requirement)return FALSE;
        if(item->kind==ST_INT || item->kind==ST_FLOAT)
            return tts_watch(p,item->setting+0x120,NULL,4) && tts_watch(p,item->setting+0x128,NULL,8);
        if(item->kind==ST_ENUM) {uintptr_t array=0;unsigned count=0;
            return tts_vector(p,item->setting+0x150,ST_CHOICE_LIMIT,16,&array,&count);
        }
        return TRUE;
    } else if(item->kind==ST_STRING) {
        char bytes[8193];WCHAR text[ST_TEXT_LIMIT];unsigned length=0;BOOL ok=FALSE;
        if(!tts_vt(p,item->setting,0x65C0570u) || scratch[8]!=item->value.event_requirement ||
           (!disabled)!=item->value.enabled || !tts_watch(p,item->setting+0x100,&type,8) ||
           (type&~(uintptr_t)1)!=(uintptr_t)GetModuleHandleW(NULL)+0x75C46C8u)return FALSE;
        payload=item->setting+0x108;if((type&1u) && !tts_watch(p,payload,&payload,8))return FALSE;
        if(tts_string(p,payload,bytes,&length) &&
           MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,text,ST_TEXT_LIMIT)>0 &&
           !wcscmp(text,item->display))ok=TRUE;
        SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(text,sizeof(text));return ok;
    }
    return (!disabled)==item->enabled;
}
/* The selected segmented caption uses the measured Settings enum cache.
 * Only its bounded probe chain and selected entry are dependencies; no model
 * scan or traversal of other enum choices is needed. */
static BOOL tts_enum_caption(TtsSettingsProof *p,const SettingsItem *item) {
    unsigned char header[32],bucket[24];uintptr_t buckets=0,vector=0,array=0,keys=0,key=0;
    uint32_t mask=0,cached_count=0;unsigned count=0,key_count=0;unsigned char max_probe=0;
    char own[8193],cached[8193],caption[8193];WCHAR text[ST_TEXT_LIMIT];unsigned n=0,m=0,k=0;
    BOOL ok=FALSE;
    if(!tts_watch(p,p->model.address+0x80,header,sizeof(header)))goto done;
    memcpy(&buckets,header+8,8);memcpy(&mask,header+0x14,4);
    memcpy(&cached_count,header+0x10,4);max_probe=header[0x18];
    if(!buckets || mask>4095u || ((mask+1u)&mask) || max_probe>128u ||
       !cached_count || cached_count>mask+1u ||
       !tts_pointer(buckets,(mask+1u+(unsigned)max_probe)*24u))goto done;
    uint32_t hash=0x811C9DC5u;
    for(unsigned i=0;i<8u;++i)hash=(hash^(unsigned char)(item->setting>>(8u*i)))*0x1000193u;
    uintptr_t slot=buckets+(uintptr_t)(hash&mask)*24u;
    for(unsigned distance=1u;distance<=(unsigned)max_probe+1u;++distance,slot+=24u) {
        if(!tts_watch(p,slot,bucket,sizeof(bucket)) || bucket[4]<distance)goto done;
        memcpy(&key,bucket+8,8);if(key!=item->setting)continue;
        memcpy(&vector,bucket+0x10,8);
        if(!tts_vector_header(p,vector,ST_CHOICE_LIMIT,0x38,&array,&count) || !count ||
           !tts_vector(p,item->setting+0x150,ST_CHOICE_LIMIT,16,&keys,&key_count) ||
           count!=key_count || item->value.value<0 || item->value.value>=(double)count)goto done;
        unsigned selected=(unsigned)item->value.value;uintptr_t entry=array+(uintptr_t)selected*0x38u;
        if(!tts_watch(p,entry+0x30,&key,8) || key!=item->setting ||
           !tts_string(p,keys+(uintptr_t)selected*16u,own,&n) ||
           !tts_string(p,entry,cached,&m) || n!=m || memcmp(own,cached,n) ||
           !tts_string(p,entry+0x10,caption,&k) ||
           MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,caption,-1,text,ST_TEXT_LIMIT)<=0 ||
           !st_clean_label(text) || wcscmp(text,item->display))goto done;
        ok=TRUE;break;
    }
done:
    SecureZeroMemory(own,sizeof(own));SecureZeroMemory(cached,sizeof(cached));
    SecureZeroMemory(caption,sizeof(caption));SecureZeroMemory(text,sizeof(text));return ok;
}
static BOOL tts_control_enabled(TtsSettingsProof *p,const SettingsItem *item,uintptr_t control) {
    uintptr_t disabled=0;uint32_t flags=0;
    return tts_watch(p,item->setting+0xA8,&disabled,8) && tts_watch(p,control+0xD8,&flags,4) &&
        ((!disabled && !(flags&0x16u))==item->enabled);
}
static BOOL tts_item(TtsSettingsProof *p,const SettingsItem *item) {
    uintptr_t at=0,setting=0;
    static const char *names[]={NULL,"setting_bool","setting_value","setting_value","setting_enum",
                               "setting_string","setting_callback","setting_desc"};
    if(!item || item->kind>ST_DESC || item->page!=p->model.selected ||
       !tts_slot(p,item->page+0x20,ST_GROUP_LIMIT,item->group_index,item->group,NULL) ||
       !tts_chain(p,item->title,p->layout.window,FALSE) || !tts_text(p,item->title,item->label,TRUE) ||
       !tts_chain(p,item->control,p->layout.window,FALSE))return FALSE;
    if(item->kind==ST_GROUP) {
        return tts_exact_record(p,item->control,1489,0,item->group) &&
            tts_child(p,item->control,0,2,0x657F3A8u,&at) &&
            tts_child(p,at,0,1,TEXT_VTABLE_RVA,&at) && at==item->title;
    }
    if(!tts_slot(p,item->group+0x48,ST_ENTRY_LIMIT,item->entry_index,item->entry,NULL) ||
       !tts_watch(p,item->entry+0x30,&setting,8) || setting!=item->setting ||
       !tts_entry_tooltip(p,item->entry) ||
       !tts_exact_record(p,item->title,1532,1,item->entry) ||
       !tts_exact_record(p,item->control,1532,1,item->entry) ||
       st_kind(item->control,item->setting)!=item->kind || !tts_name(p,item->control,names[item->kind]) ||
       !tts_value(p,item))return FALSE;
    if(item->value_widget && (!tts_chain(p,item->value_widget,p->layout.window,FALSE) ||
       !tts_text(p,item->value_widget,item->display,TRUE)))return FALSE;
    if(item->kind==ST_BOOL)
        return tts_child(p,item->control,0,1,0x65728D0u,&at) && tts_chain(p,at,p->layout.window,FALSE) &&
            tts_control_enabled(p,item,at);
    if(item->kind==ST_INT || item->kind==ST_FLOAT)
        return tts_child(p,item->control,0,1,0x630F7E0u,&at) &&
            tts_child(p,at,0,2,0x657A430u,&at) && tts_chain(p,at,p->layout.window,FALSE) &&
            tts_control_enabled(p,item,at);
    if(item->kind==ST_STRING)
        return tts_child(p,item->control,0,1,0x656DE80u,&at) && tts_chain(p,at,p->layout.window,FALSE) &&
            tts_control_enabled(p,item,at);
    if(item->kind==ST_ENUM) {
        uintptr_t drop=0,segments=0;uint32_t flags[2];
        if(!tts_child(p,item->control,0,2,0x656ECF8u,&drop) ||
           !tts_child(p,item->control,1,2,0x656BE68u,&segments) ||
           !tts_watch(p,drop+0xD8,&flags[0],4) || !tts_watch(p,segments+0xD8,&flags[1],4) ||
           ((flags[0]&0x18u)==0)==((flags[1]&0x18u)==0))return FALSE;
        at=(flags[0]&0x18u)?segments:drop;
        if(!tts_chain(p,at,p->layout.window,FALSE) || !tts_control_enabled(p,item,at))return FALSE;
        if(at==segments && !tts_enum_caption(p,item))return FALSE;
    }
    return TRUE;
}
/* The input title is the action-name TEXT, not the synthetic slot label and
 * not an Entry1532 TEXT. Prove the production selected row and its normalized
 * live union separately; unchanged captions do not pin a changed typed key. */
static BOOL tts_input_sample(const SettingsDocument *doc,const SettingsItem *item,unsigned index,
                              StInputStamp *out) {
    SettingsItem fresh={0};StInputStamp stamp={0};BOOL ok=FALSE;
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));
    if(doc && doc->loaded && item && item->kind==ST_INPUT_SLOT && index<doc->count &&
       !memcmp(item,&doc->item[index],sizeof(*item)) &&
       st_input_item_sample(doc,&doc->item[index],&fresh,&stamp) &&
       !memcmp(&fresh,item,sizeof(fresh))) {*out=stamp;ok=TRUE;}
    SecureZeroMemory(&fresh,sizeof(fresh));SecureZeroMemory(&stamp,sizeof(stamp));return ok;
}
/* Recognized supplied1493 only. Watch its native descriptor representation;
 * never invoke the getter, or accept another dynamic getter as this setting. */
static BOOL tts_input_setting(TtsSettingsProof *p,uintptr_t wrapper,uintptr_t setting) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),data=0,array=0;
    unsigned count=0,matches=0;unsigned char records[32u*64u],initialized=0;BOOL ok=FALSE;
    if(!tts_watch(p,wrapper+0xE8,&data,8) || !data ||
       !tts_watch(p,data+0x101,&initialized,1) || initialized!=1u ||
       !tts_vector(p,data+0x90,32,64,&array,&count) ||
       (count && !tts_watch(p,array,records,count*64u)))goto done;
    for(unsigned i=0;i<count;++i) {
        unsigned char *r=records+64u*i;uint32_t type=0;uintptr_t getter=0,header=0,at=0;
        memcpy(&type,r+0x38,4);if(type!=1493u)continue;
        memcpy(&getter,r+0x28,8);memcpy(&header,r,8);
        if(++matches!=1u || r[0x30]!=3u || r[0x3C]!=1u || getter!=base+0x2BA7010u ||
           (header&~(uintptr_t)1)!=base+0x75F34B0u)goto done;
        uintptr_t representation=array+64u*i+8u;
        if(header&1u)memcpy(&representation,r+8,8);
        if(!tts_watch(p,representation,&at,8) || at!=setting)goto done;
    }
    ok=matches==1u;
done:SecureZeroMemory(records,sizeof(records));return ok;
}
/* InputActionBinding1494 is a supplied plain model (tag0). The first final
 * record consumed by the native resolver must be this row's actual action.
 * Unknown/duplicate nearer shadows and non-parent supply redirects refuse.
 * Keep the bounded physical chain and every inspected model header/record in
 * the source proof; pointer equality at the flow alone is insufficient. */
static BOOL tts_input_action(TtsSettingsProof *p,uintptr_t source,uintptr_t action) {
    uintptr_t at=source;BOOL resolved=FALSE;
    for(unsigned depth=0;depth<TTS_CHAIN_LIMIT;++depth) {
        uintptr_t value=0,parent=0,data=0,redirect=0;unsigned tag=0,supplied=0;
        if(!tts_record(p,at,1494u,FALSE,&value,&tag,&supplied))return FALSE;
        if(!resolved && supplied) {if(tag || value!=action)return FALSE;resolved=TRUE;}
        else if(!supplied && (tag || value))return FALSE;
        if(!tts_watch(p,at+0xE8,&data,8) || !tts_watch(p,at+0xF0,&parent,8) ||
           (data && (!tts_watch(p,data+0xF8,&redirect,8) || (redirect && redirect!=parent))))return FALSE;
        if(at==p->layout.window)return resolved;
        if(!parent)return FALSE;at=parent;
    }
    return FALSE;
}
static BOOL tts_input_item(TtsSettingsProof *p,const SettingsDocument *doc,
                            const SettingsItem *item,unsigned index) {
    StInputStamp a={0},b={0};uintptr_t at=0,setting=0,provider=0,datasource=0,field=0;
    uint32_t page_id=0;unsigned char page_valid=0,reverse=255;BOOL ok=FALSE;
    if(!tts_input_sample(doc,item,index,&a) || item->page!=p->model.selected ||
       !tts_watch(p,item->page+0x38,&page_id,4) || page_id!=ST_INPUT_PAGE_HASH ||
       !tts_watch(p,item->page+0x3C,&page_valid,1) || page_valid!=1u ||
       !tts_slot(p,item->page+0x20,ST_GROUP_LIMIT,item->group_index,item->group,NULL) ||
       !tts_slot(p,item->group+0x48,ST_ENTRY_LIMIT,item->entry_index,item->entry,NULL) ||
       !tts_watch(p,item->entry+0x30,&setting,8) || setting!=item->setting ||
       !tts_vt(p,setting,0x65C0630u) ||
       !tts_chain(p,item->title,p->layout.window,FALSE) || !tts_text(p,item->title,NULL,FALSE) ||
       !tts_chain(p,item->control,p->layout.window,FALSE) ||
       !tts_chain(p,item->value_widget,p->layout.window,FALSE) ||
       !tts_text(p,item->value_widget,item->display,item->display[0]!=0) ||
       !tts_vt(p,a.wrapper,0x656D6E8u) || !tts_name(p,a.wrapper,"setting_input_binding") ||
       !tts_exact_record(p,a.wrapper,1532u,1,item->entry) ||
       !tts_input_setting(p,a.wrapper,setting) ||
       !tts_child(p,a.wrapper,0,1,0x656BE68u,&at) || at!=a.grid ||
       !tts_name(p,a.grid,"setting_input_actions_gridbox") ||
       !tts_slot(p,a.grid+0xF8,SI_ACTION_LIMIT,a.index,a.flow,NULL) ||
       !tts_vt(p,a.flow,0x6582930u) || !tts_exact_record(p,a.flow,1494u,0,a.action) ||
       !tts_child(p,a.flow,0,3,TEXT_VTABLE_RVA,&at) || at!=item->title ||
       !tts_child(p,a.flow,1u+item->input_slot,3,BUTTON_VTABLE_RVA,&at) || at!=item->control ||
       !tts_name(p,item->control,item->input_slot?"input_hotkey_2":"input_hotkey_1") ||
       !tts_child(p,item->control,0,1,TEXT_VTABLE_RVA,&at) || at!=item->value_widget ||
       !tts_vector_header(p,setting+0x130,SI_ACTION_LIMIT,0xB8,&at,&page_id) ||
       at!=a.array || page_id!=(unsigned)a.count ||
       !tts_watch(p,a.action,NULL,4) ||
       !tts_watch(p,a.grid+0x378,&provider,8) || provider!=a.provider ||
       !tts_watch(p,provider,&datasource,8) || datasource!=a.datasource ||
       !tts_vt(p,datasource,0x65101E8u) ||
       !tts_watch(p,datasource+0xD8,&field,8) || field!=setting+0x130 ||
       !tts_watch(p,datasource+0xE0,&reverse,1) || reverse ||
       !tts_input_action(p,item->title,a.action) ||
       !tts_input_sample(doc,item,index,&b) || memcmp(&a,&b,sizeof(a)))goto done;
    p->input_stamp=a;ok=TRUE;
done:SecureZeroMemory(&a,sizeof(a));SecureZeroMemory(&b,sizeof(b));return ok;
}
static BOOL tts_button_model(TtsSettingsProof *p,uintptr_t widget,uint32_t type,uintptr_t target) {
    uintptr_t at=widget;BOOL first=TRUE,resolved=FALSE;
    for(unsigned depth=0;depth<TTS_CHAIN_LIMIT;++depth) {
        uintptr_t value=0,parent=0,supply=0,redirect=0;unsigned tag=0,supplied=0;
        if(!tts_record(p,at,type,first,&value,&tag,&supplied))return FALSE;
        if(supplied && !resolved) {if(tag!=1u || value!=target)return FALSE;resolved=TRUE;}
        else if(!supplied && (tag || value))return FALSE;
        if(!tts_watch(p,at+0xE8,&supply,8) || !tts_watch(p,at+0xF0,&parent,8))return FALSE;
        if(supply && (!tts_watch(p,supply+0xF8,&redirect,8) || (redirect && redirect!=parent)))return FALSE;
        if(at==p->layout.window)return resolved;
        if(!parent)return FALSE;at=parent;first=FALSE;
    }
    return FALSE;
}
static BOOL tts_settings_current(const Menu *menu,const SettingsDocument *doc,const SettingsItem *item,
                                  unsigned area,unsigned index,uintptr_t source,const TtsSettingsProof *p) {
    unsigned char fresh[1024];StInputStamp input={0};BOOL ok=FALSE;
    if(!p || !p->valid || !menu || !doc || !doc->loaded || !menu->root_snapshot ||
       area!=p->area || index!=p->index || source!=p->source || menu->panel!=p->panel ||
       memcmp(&doc->layout,&p->layout,sizeof(p->layout)) || memcmp(&doc->model,&p->model,sizeof(p->model)) ||
       menu->found.tool_dialog_count!=p->root_count || !p->root_count || p->root_count>GUI_ROOT_EXPECTED_CONTEXTS || !p->range_count ||
       p->range_count>TTS_RANGE_LIMIT || p->bytes>TTS_BYTES_LIMIT ||
       (area==ST_AREA_OPTIONS && (!item || memcmp(item,&p->item,sizeof(*item)))))goto done;
    for(unsigned i=0;i<p->root_count;++i)if(menu->found.tool_dialogs[i].address!=p->dialog[i] ||
       menu->found.tool_dialogs[i].parent!=p->root[i])goto done;
    if(area==ST_AREA_OPTIONS && p->item.kind==ST_INPUT_SLOT &&
       (!tts_input_sample(doc,item,index,&input) || memcmp(&input,&p->input_stamp,sizeof(input))))goto done;
    for(unsigned pass=0;pass<2u;++pass)for(unsigned i=0;i<p->range_count;++i) {
        const TtsRange *r=&p->range[i];
        if(!r->length || r->length>TTS_RANGE_BYTES || r->offset>p->bytes || r->length>p->bytes-r->offset ||
           !tts_pointer(r->address,r->length))goto done;
        for(unsigned off=0;off<r->length;) {
            unsigned size=r->length-off;if(size>sizeof(fresh))size=sizeof(fresh);
            if(!read_exact(r->address+off,fresh,size) || memcmp(fresh,p->value+r->offset+off,size))goto done;
            off+=size;
        }
    }
    if(area==ST_AREA_OPTIONS && p->item.kind==ST_INPUT_SLOT &&
       (!tts_input_sample(doc,item,index,&input) || memcmp(&input,&p->input_stamp,sizeof(input))))goto done;
    ok=TRUE;
done:SecureZeroMemory(fresh,sizeof(fresh));SecureZeroMemory(&input,sizeof(input));return ok;
}
static BOOL tts_settings_capture(const Menu *menu,const SettingsDocument *doc,const SettingsItem *item,
                                  unsigned area,unsigned index,uintptr_t source,TtsSettingsProof *p) {
    uintptr_t model=0,owner=0,selected=0,pages=0;unsigned tag=0,supplied=0,count=0;
    unsigned char selected_flag=0;BOOL ok=FALSE;
    if(!p)return FALSE;SecureZeroMemory(p,sizeof(*p));
    if(!menu || !doc || !doc->loaded || area>=ST_AREA_COUNT || index>=st_area_count(doc,area) ||
       !source || (area==ST_AREA_OPTIONS && (!item || item->title!=source)))goto done;
    p->layout=doc->layout;p->model=doc->model;p->source=source;p->area=area;p->index=index;
    if(item)p->item=*item;
    if(!tts_surface(p,menu) || !tts_record(p,p->layout.window,1491,TRUE,&model,&tag,&supplied) ||
       tag!=1u || supplied!=1u || model!=p->model.address ||
       !tts_vt(p,model,0x650F480u) || !tts_vt(p,model+0x10,0x650ED88u) ||
       !tts_watch(p,model+0x28,&owner,8) || owner!=p->layout.window ||
       !tts_watch(p,model+0x60,&selected,8) || selected!=p->model.selected ||
       !tts_vector(p,model+0x68,ST_PAGE_LIMIT,8,&pages,&count) || pages!=p->model.pages || count!=p->model.page_count ||
       !tts_slot(p,model+0x68,ST_PAGE_LIMIT,p->model.selected_index,selected,NULL) ||
       !tts_vt(p,selected,0x650FFD0u) || !tts_watch(p,selected+8,&owner,8) || owner!=model ||
       !tts_watch(p,selected+0x40,&selected_flag,1) || selected_flag!=1u ||
       !tts_chain(p,source,p->layout.window,FALSE))goto done;
    if(area==ST_AREA_OPTIONS) {
        if(item->kind==ST_INPUT_SLOT) {if(!tts_input_item(p,doc,item,index))goto done;}
        else if(!tts_item(p,item))goto done;
    }
    else if(area==ST_AREA_TABS) {
        if(index>=doc->tab_count || source!=doc->tab[index].widget ||
           !tts_slot(p,model+0x68,ST_PAGE_LIMIT,index,doc->tab[index].page,NULL) ||
           !tts_vt(p,source,BUTTON_VTABLE_RVA) ||
           !tts_button_model(p,source,1490,doc->tab[index].page) ||
           !tts_text(p,doc->tab[index].caption,doc->tab[index].label,TRUE))goto done;
    } else {
        int native=st_footer_native_index(doc,index);
        if(native<0 || source!=doc->layout.button[native] || !tts_vt(p,source,BUTTON_VTABLE_RVA) ||
           !tts_button_model(p,source,1491,model) ||
           !tts_text(p,doc->layout.caption[native],doc->footer[index],TRUE))goto done;
    }
    p->valid=TRUE;ok=tts_settings_current(menu,doc,item,area,index,source,p);
done:if(!ok)SecureZeroMemory(p,sizeof(*p));return ok;
}
#endif
