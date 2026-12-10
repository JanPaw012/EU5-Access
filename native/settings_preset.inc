#ifndef EU5ACCESS_SETTINGS_PRESET
#define EU5ACCESS_SETTINGS_PRESET
/* Exact-build Compound setting planning. This module owns no native dispatch
 * and never writes a game object. Conditions are evaluated only through the
 * caller's HWND adapter. Unknown script grammar fails before native mutation. */
#define STP_PRESET_LIMIT 32u
#define STP_DEPENDENCY_LIMIT 128u
#define STP_TARGET_LIMIT 128u
#define STP_BLOB_LIMIT 4096u
#define STP_IDENTIFIER_LIMIT 128u

typedef BOOL (*StPresetConditionFn)(void *context,uintptr_t condition,
    uintptr_t expected_target,BOOL *matches);
typedef struct StPresetLiteral {
    unsigned kind; uint32_t version; uint64_t bits;
    char key[STP_IDENTIFIER_LIMIT+1u];
} StPresetLiteral;
typedef struct StPresetTarget {
    uintptr_t setting,vtable; uint32_t version; unsigned kind;
    StValue pending,current;
    uintptr_t keys; unsigned key_count; uint64_t expected_bits;
    char key[STP_IDENTIFIER_LIMIT+1u],label_key[STP_IDENTIFIER_LIMIT+1u];
    char pending_key[STP_IDENTIFIER_LIMIT+1u],current_key[STP_IDENTIFIER_LIMIT+1u];
    char expected_key[STP_IDENTIFIER_LIMIT+1u];
} StPresetTarget;
typedef struct StPresetDependency {
    uintptr_t address,blob,condition_blob,condition_target;
    unsigned length,condition_length; BOOL conditioned,negated,applied;
    unsigned target_index; StPresetLiteral expected,condition_expected;
    StPresetTarget condition;
    char key[STP_IDENTIFIER_LIMIT+1u],category[STP_IDENTIFIER_LIMIT+1u];
    char condition_category[STP_IDENTIFIER_LIMIT+1u];
    unsigned char bytes[STP_BLOB_LIMIT],condition_bytes[STP_BLOB_LIMIT];
} StPresetDependency;
typedef struct StPresetPlan {
    BOOL valid; uintptr_t window,model,page,group,entry,setting;
    uintptr_t presets,dependencies,target_array,keys;
    uintptr_t registry,categories; unsigned category_count,target_vector_count;
    unsigned preset_count,dependency_count,target_count,key_count,index,before_index;
    unsigned preset_event;
    StValue preset_pending,preset_current;
    uint32_t preset_version;
    char setting_key[STP_IDENTIFIER_LIMIT+1u],setting_label_key[STP_IDENTIFIER_LIMIT+1u];
    char preset_key[STP_IDENTIFIER_LIMIT+1u];
    uintptr_t target_pointer[STP_TARGET_LIMIT];
    SettingsModel graph;
    StPresetTarget target[STP_TARGET_LIMIT];
    StPresetDependency dependency[STP_DEPENDENCY_LIMIT];
} StPresetPlan;

static BOOL st_preset_type(uintptr_t setting) {
    uintptr_t function;
    return ach_vt(setting,0x65C0828u) &&
        read_exact((uintptr_t)GetModuleHandleW(NULL)+0x65C0828u+0x80u,&function,8) &&
        function==(uintptr_t)GetModuleHandleW(NULL)+0x36CCF10u;
}
static BOOL stp_identifier_empty(uintptr_t field,char out[STP_IDENTIFIER_LIMIT+1u],BOOL empty) {
    char repeat[STP_IDENTIFIER_LIMIT+1u]={0}; unsigned length=0;
    if(!out) return FALSE;
    out[0]=0;
    if(!pdx_read_utf8(field,out,repeat,STP_IDENTIFIER_LIMIT,&length) || (!length && !empty)) return FALSE;
    for(unsigned i=0;i<length;++i) {
        unsigned char c=(unsigned char)out[i];
        if(!((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') ||
            c=='_' || c=='.' || c=='-' || c==' ')) { out[0]=0; return FALSE; }
    }
    return TRUE;
}
static BOOL stp_identifier(uintptr_t field,char out[STP_IDENTIFIER_LIMIT+1u]) {
    return stp_identifier_empty(field,out,FALSE);
}
static BOOL stp_blob(uintptr_t field,uintptr_t *array,unsigned *length,unsigned char bytes[STP_BLOB_LIMIT]) {
    uintptr_t first,second; int32_t count,again;
    unsigned char *repeat;
    if(!array || !length || !bytes) return FALSE;
    *array=0;*length=0;ZeroMemory(bytes,STP_BLOB_LIMIT);
    if(!ach_vector(field,STP_BLOB_LIMIT,1,&first,&count) || count<=0) return FALSE;
    repeat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,STP_BLOB_LIMIT);
    if(!repeat) return FALSE;
    BOOL ok=read_exact(first,bytes,(SIZE_T)count) && read_exact(first,repeat,(SIZE_T)count) &&
        !memcmp(bytes,repeat,(size_t)count) && ach_vector(field,STP_BLOB_LIMIT,1,&second,&again) &&
        first==second && count==again;
    HeapFree(GetProcessHeap(),0,repeat);
    if(!ok) { ZeroMemory(bytes,STP_BLOB_LIMIT); return FALSE; }
    *array=first;*length=(unsigned)count;return TRUE;
}
static unsigned stp_target_kind(uintptr_t setting) {
    /* Telemetry is deliberately excluded from a graphics preset. Its bool
     * observer can change SDK consent. String/vector/callback are not literals
     * admitted by this planner. Compound recursion is also excluded. */
    if(ach_vt(setting,0x65C01A8u)) return ST_BOOL;
    if(ach_vt(setting,0x6577910u) || ach_vt(setting,0x62F8C00u) ||
        ach_vt(setting,0x62F3EE0u) || ach_vt(setting,0x64854D8u)) return ST_ENUM;
    return ST_UNSUPPORTED;
}
static BOOL stp_enum_keys(uintptr_t setting,const char *wanted,uintptr_t *keys,unsigned *count,unsigned *index) {
    uintptr_t array,again; int32_t length,repeat; unsigned matches=0,selected=0;
    if(!wanted || !keys || !count || !index ||
        !ach_vector(setting+0x150,ST_CHOICE_LIMIT,16,&array,&length) || length<=0) return FALSE;
    for(int32_t i=0;i<length;++i) {
        char key[STP_IDENTIFIER_LIMIT+1u];
        if(!stp_identifier(array+16u*(unsigned)i,key)) return FALSE;
        if(!strcmp(wanted,key)) { ++matches;selected=(unsigned)i; }
    }
    if(matches!=1 || !ach_vector(setting+0x150,ST_CHOICE_LIMIT,16,&again,&repeat) ||
        array!=again || length!=repeat) return FALSE;
    *keys=array;*count=(unsigned)length;*index=selected;return TRUE;
}
static BOOL stp_target_sample(uintptr_t setting,BOOL condition,StPresetTarget *out) {
    StPresetTarget target={0}; uintptr_t again; uint32_t version;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    target.setting=setting;target.kind=stp_target_kind(setting);
    if(condition && ach_vt(setting,0x6542B78u)) target.kind=ST_ENUM;
    if(target.kind==ST_UNSUPPORTED || !read_exact(setting,&target.vtable,8) ||
        !read_exact(setting+0x98,&target.version,4) ||
        !stp_identifier(setting+0x78,target.key) || !stp_identifier(setting+0x88,target.label_key) ||
        !st_value(setting,target.kind,0x100,&target.pending) ||
        !st_value(setting,target.kind,0xE8,&target.current) || !target.pending.enabled ||
        !read_exact(setting,&again,8) || again!=target.vtable ||
        !read_exact(setting+0x98,&version,4) || version!=target.version) return FALSE;
    if(target.kind==ST_ENUM) {
        uintptr_t keys,again; int32_t count,repeat; unsigned index,found_count; uintptr_t found_keys;
        if(!ach_vector(setting+0x150,ST_CHOICE_LIMIT,16,&keys,&count) || count<=0 ||
            target.pending.bits>=(uint64_t)(unsigned)count || target.current.bits>=(uint64_t)(unsigned)count ||
            !stp_identifier(keys+16u*(unsigned)target.pending.bits,target.pending_key) ||
            !stp_identifier(keys+16u*(unsigned)target.current.bits,target.current_key) ||
            !stp_enum_keys(setting,target.pending_key,&found_keys,&found_count,&index) ||
            keys!=found_keys || (unsigned)count!=found_count || index!=target.pending.bits ||
            !stp_enum_keys(setting,target.current_key,&found_keys,&found_count,&index) ||
            keys!=found_keys || (unsigned)count!=found_count || index!=target.current.bits ||
            !ach_vector(setting+0x150,ST_CHOICE_LIMIT,16,&again,&repeat) || keys!=again || count!=repeat) return FALSE;
        target.keys=keys;target.key_count=(unsigned)count;
    }
    *out=target;return TRUE;
}
static BOOL stp_target(uintptr_t setting,BOOL condition,StPresetTarget *out) {
    StPresetTarget first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!stp_target_sample(setting,condition,&first) || !stp_target_sample(setting,condition,&second) ||
        memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}
static BOOL stp_graph_member(const SettingsModel *model,uintptr_t setting) {
    unsigned matches=0,visited=0;
    if(!model || !setting) return FALSE;
    for(unsigned p=0;p<model->page_count;++p) for(int32_t g=0;g<model->page[p].group_count;++g) {
        uintptr_t group,entries; int32_t count;
        if(!read_exact(model->page[p].groups+8u*(unsigned)g,&group,8) ||
            !st_pointer_vector(group+0x48,ST_ENTRY_LIMIT,&entries,&count) ||
            visited+(unsigned)count>4096u) return FALSE;
        visited+=(unsigned)count;
        for(int32_t i=0;i<count;++i) {
            uintptr_t entry,target,again;
            if(!read_exact(entries+8u*(unsigned)i,&entry,8) || !read_exact(entry+0x30,&target,8)) return FALSE;
            if(target==setting) ++matches;
            if(!read_exact(entry+0x30,&again,8) || again!=target ||
                !read_exact(entries+8u*(unsigned)i,&again,8) || again!=entry) return FALSE;
        }
    }
    return matches==1;
}
static BOOL stp_selected_member(const SettingsDocument *doc,const SettingsItem *item,SettingsModel *model) {
    uintptr_t setting;
    return doc && item && st_model_current(doc,model) && model->selected==item->page &&
        st_member(model->selected+0x20,ST_GROUP_LIMIT,item->group,NULL) &&
        st_member(item->group+0x48,ST_ENTRY_LIMIT,item->entry,NULL) &&
        read_exact(item->entry+0x30,&setting,8) && setting==item->setting && st_preset_type(setting);
}

/* Measured complete blobs from this build use a ScriptWriter text block with
 * version first and exactly one enabled=yes/no or quoted enum value. Admit
 * only that observed literal subset, with no escapes, comments or extra AST. */
static void stp_space(const unsigned char *bytes,unsigned length,unsigned *position) {
    while(*position<length && (bytes[*position]==' ' || bytes[*position]=='\t' ||
        bytes[*position]=='\r' || bytes[*position]=='\n')) ++*position;
}
static BOOL stp_token(const unsigned char *bytes,unsigned length,unsigned *position,const char *token) {
    stp_space(bytes,length,position);
    size_t size=strlen(token);
    if(size>length-*position || memcmp(bytes+*position,token,size)) return FALSE;
    *position+=(unsigned)size;return TRUE;
}
static BOOL stp_parse_literal(const unsigned char *bytes,unsigned length,StPresetLiteral *out) {
    StPresetLiteral value={0}; unsigned at=0,digits=0;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!bytes || !length || length>STP_BLOB_LIMIT ||
        !stp_token(bytes,length,&at,"{") || !stp_token(bytes,length,&at,"version") ||
        !stp_token(bytes,length,&at,"=")) return FALSE;
    stp_space(bytes,length,&at);
    unsigned start=at;
    while(at<length && bytes[at]>='0' && bytes[at]<='9') {
        unsigned digit=bytes[at++]-'0';
        if(value.version>(UINT32_MAX-digit)/10u) return FALSE;
        value.version=value.version*10u+digit;++digits;
    }
    if(!digits || (digits>1 && bytes[start]=='0') || at>=length ||
        !(bytes[at]==' ' || bytes[at]=='\t' || bytes[at]=='\r' || bytes[at]=='\n')) return FALSE;
    stp_space(bytes,length,&at);
    if(at+7u<=length && !memcmp(bytes+at,"enabled",7)) {
        at+=7u;value.kind=ST_BOOL;
        if(!stp_token(bytes,length,&at,"=")) return FALSE;
        stp_space(bytes,length,&at);
        if(at+3u<=length && !memcmp(bytes+at,"yes",3)) { at+=3u;value.bits=1; }
        else if(at+2u<=length && !memcmp(bytes+at,"no",2)) at+=2u;
        else return FALSE;
    } else if(at+5u<=length && !memcmp(bytes+at,"value",5)) {
        at+=5u;value.kind=ST_ENUM;
        if(!stp_token(bytes,length,&at,"=") || !stp_token(bytes,length,&at,"\"")) return FALSE;
        unsigned used=0;
        while(at<length && bytes[at]!='\"') {
            unsigned char c=bytes[at++];
            if(used>=STP_IDENTIFIER_LIMIT || !((c>='a' && c<='z') || (c>='A' && c<='Z') ||
                (c>='0' && c<='9') || c=='_' || c=='.' || c=='-' || c==' ')) return FALSE;
            value.key[used++]=(char)c;
        }
        if(!used || at>=length || bytes[at++]!='\"') return FALSE;
    } else return FALSE;
    if(!stp_token(bytes,length,&at,"}")) return FALSE;
    stp_space(bytes,length,&at);
    if(at!=length) return FALSE;
    *out=value;return TRUE;
}

static BOOL stp_registry(uintptr_t *registry,uintptr_t *categories,unsigned *count) {
    uintptr_t first,second,array,again; int32_t length,repeat;
    uintptr_t global=(uintptr_t)GetModuleHandleW(NULL)+0x8350120u;
    if(!registry || !categories || !count || !read_exact(global,&first,8) || !first ||
        !st_pointer_vector(first+0x18,128,&array,&length) || length<=0 ||
        !read_exact(global,&second,8) || first!=second ||
        !st_pointer_vector(first+0x18,128,&again,&repeat) || array!=again || length!=repeat) return FALSE;
    *registry=first;*categories=array;*count=(unsigned)length;return TRUE;
}
static BOOL stp_resolve(const StPresetPlan *plan,const char *section,const char *key,uintptr_t *setting) {
    uintptr_t registry,categories,category=0,settings,again; unsigned count; int32_t length,repeat;
    unsigned categories_matched=0,settings_matched=0,category_index=0,setting_index=0; uintptr_t selected=0;
    if(!plan || !section || !key || !setting || !stp_registry(&registry,&categories,&count) ||
        registry!=plan->registry || categories!=plan->categories || count!=plan->category_count) return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t candidate; char name[STP_IDENTIFIER_LIMIT+1u];
        if(!read_exact(categories+8u*i,&candidate,8) || !stp_identifier(candidate,name)) return FALSE;
        if(!strcmp(section,name)) { category=candidate;category_index=i;++categories_matched; }
    }
    if(categories_matched!=1 || !st_pointer_vector(category+0x10,2048,&settings,&length)) return FALSE;
    for(int32_t i=0;i<length;++i) {
        uintptr_t candidate;char name[STP_IDENTIFIER_LIMIT+1u];
        if(!read_exact(settings+8u*(unsigned)i,&candidate,8) || !stp_identifier(candidate+0x78,name)) return FALSE;
        if(!strcmp(name,key)) { selected=candidate;setting_index=(unsigned)i;++settings_matched; }
    }
    if(settings_matched!=1 || !st_pointer_vector(category+0x10,2048,&again,&repeat) ||
        settings!=again || length!=repeat || !stp_registry(&registry,&categories,&count) ||
        registry!=plan->registry || categories!=plan->categories || count!=plan->category_count ||
        !read_exact(categories+8u*category_index,&again,8) || again!=category ||
        !read_exact(settings+8u*setting_index,&again,8) || again!=selected) return FALSE;
    *setting=selected;return TRUE;
}
static BOOL stp_literal_bits(const StPresetLiteral *literal,const StPresetTarget *target,uint64_t *bits) {
    if(!literal || !target || !bits || literal->kind!=target->kind || literal->version!=target->version) return FALSE;
    if(literal->kind==ST_BOOL) { *bits=literal->bits;return *bits<=1; }
    uintptr_t keys;unsigned count,index;
    if(literal->kind!=ST_ENUM || !stp_enum_keys(target->setting,literal->key,&keys,&count,&index) ||
        keys!=target->keys || count!=target->key_count) return FALSE;
    *bits=index;return TRUE;
}
static BOOL stp_value_meta(const StValue *first,const StValue *second) {
    return first->kind==second->kind && first->event_requirement==second->event_requirement &&
        first->variant_type==second->variant_type && first->min==second->min &&
        first->max==second->max && first->step==second->step && first->enabled && second->enabled;
}
static BOOL stp_target_meta(const StPresetTarget *first,const StPresetTarget *second) {
    return first->setting==second->setting && first->vtable==second->vtable && first->version==second->version &&
        first->kind==second->kind && first->keys==second->keys && first->key_count==second->key_count &&
        !strcmp(first->key,second->key) && !strcmp(first->label_key,second->label_key) &&
        stp_value_meta(&first->pending,&second->pending) && stp_value_meta(&first->current,&second->current);
}
static BOOL stp_target_before(const StPresetTarget *first,const StPresetTarget *second) {
    return stp_target_meta(first,second) && first->pending.bits==second->pending.bits &&
        first->current.bits==second->current.bits && !strcmp(first->pending_key,second->pending_key) &&
        !strcmp(first->current_key,second->current_key);
}
static BOOL stp_dependency_current(const StPresetPlan *plan,const StPresetDependency *dep) {
    char key[STP_IDENTIFIER_LIMIT+1u],section[STP_IDENTIFIER_LIMIT+1u];
    unsigned char bytes[STP_BLOB_LIMIT],flag;uintptr_t array,target;unsigned count;
    if(!stp_identifier(dep->address,key) || strcmp(key,dep->key) ||
        !stp_identifier(dep->address+0x10,section) || strcmp(section,dep->category) ||
        !stp_blob(dep->address+0x20,&array,&count,bytes) || array!=dep->blob || count!=dep->length ||
        memcmp(bytes,dep->bytes,count) || !read_exact(dep->address+0x90,&flag,1) || flag!=(unsigned char)dep->conditioned ||
        !stp_resolve(plan,dep->category,dep->key,&target) || target!=plan->target[dep->target_index].setting) return FALSE;
    uint64_t bits;
    if(!stp_literal_bits(&dep->expected,&plan->target[dep->target_index],&bits) || bits!=dep->expected.bits) return FALSE;
    if(!dep->conditioned) return TRUE;
    StPresetTarget condition={0};uint32_t version;
    if(!stp_identifier(dep->address+0x40,key) || strcmp(key,dep->condition.key) ||
        !stp_identifier(dep->address+0x50,section) || strcmp(section,dep->condition_category) ||
        !stp_resolve(plan,section,key,&target) || target!=dep->condition_target ||
        !read_exact(dep->address+0x80,&array,8) || array!=target ||
        !read_exact(dep->address+0x60,&version,4) || version!=dep->condition.version ||
        !read_exact(dep->address+0x88,&flag,1) || flag!=(unsigned char)dep->negated ||
        !stp_blob(dep->address+0x68,&array,&count,bytes) || array!=dep->condition_blob || count!=dep->condition_length ||
        memcmp(bytes,dep->condition_bytes,count) || !stp_target(target,TRUE,&condition) ||
        !stp_target_before(&dep->condition,&condition) ||
        !stp_literal_bits(&dep->condition_expected,&condition,&bits) || bits!=dep->condition_expected.bits) return FALSE;
    return TRUE;
}
static BOOL stp_plan_verify(const SettingsDocument *doc,const SettingsItem *item,const StPresetPlan *plan,BOOL after) {
    SettingsModel model={0};uintptr_t array,registry,categories;int32_t count;unsigned category_count;
    char key[STP_IDENTIFIER_LIMIT+1u];StValue preset={0},current={0};uint32_t version;
    if(!plan || !plan->valid || !stp_selected_member(doc,item,&model) || memcmp(&model,&plan->graph,sizeof(model)) ||
        doc->layout.window!=plan->window || model.address!=plan->model || item->page!=plan->page ||
        item->group!=plan->group || item->entry!=plan->entry || item->setting!=plan->setting ||
        !stp_identifier(item->setting+0x78,key) || strcmp(key,plan->setting_key) ||
        !stp_identifier(item->setting+0x88,key) || strcmp(key,plan->setting_label_key) ||
        !read_exact(item->setting+0x98,&version,4) || version!=plan->preset_version ||
        !stp_registry(&registry,&categories,&category_count) ||
        registry!=plan->registry || categories!=plan->categories || category_count!=plan->category_count ||
        !st_value(item->setting,ST_ENUM,0x100,&preset) || !st_value(item->setting,ST_ENUM,0xE8,&current) ||
        !stp_value_meta(&preset,&plan->preset_pending) || !stp_value_meta(&current,&plan->preset_current) ||
        preset.event_requirement!=plan->preset_event ||
        !preset.enabled || preset.bits!=(after?plan->index:plan->before_index) ||
        current.bits!=(after && plan->preset_event==0?plan->index:plan->preset_current.bits) ||
        !ach_vector(item->setting+0x190,STP_PRESET_LIMIT,0x40,&array,&count) ||
        array!=plan->presets || (unsigned)count!=plan->preset_count ||
        !stp_identifier_empty(array+0x40u*plan->index+8u,key,plan->index==0) || strcmp(key,plan->preset_key) ||
        !ach_vector(array+0x40u*plan->index+0x28u,STP_DEPENDENCY_LIMIT,0x98,&array,&count) ||
        array!=plan->dependencies || (unsigned)count!=plan->dependency_count ||
        !ach_vector(item->setting+0x1A8,STP_TARGET_LIMIT,8,&array,&count) ||
        array!=plan->target_array || (unsigned)count!=plan->target_vector_count) return FALSE;
    for(unsigned i=0;i<plan->target_vector_count;++i) {
        uintptr_t target;
        if(!read_exact(array+8u*i,&target,8) || target!=plan->target_pointer[i]) return FALSE;
    }
    if(!ach_vector(item->setting+0x150,STP_PRESET_LIMIT,16,&array,&count) ||
        array!=plan->keys || (unsigned)count!=plan->key_count) return FALSE;
    if(plan->index && (!stp_identifier(array+16u*plan->index,key) || strcmp(key,plan->preset_key))) return FALSE;
    for(unsigned i=0;i<plan->target_count;++i) {
        const StPresetTarget *before=&plan->target[i];StPresetTarget now={0};
        if(!stp_graph_member(&model,before->setting) || !stp_target(before->setting,FALSE,&now) ||
            !stp_target_meta(before,&now)) return FALSE;
        if(!after) { if(!stp_target_before(before,&now)) return FALSE; }
        else {
            if(now.pending.bits!=before->expected_bits ||
                now.current.bits!=(before->pending.event_requirement==0?before->expected_bits:before->current.bits)) return FALSE;
            if(before->kind==ST_ENUM) {
                if(strcmp(now.pending_key,before->expected_key) ||
                    strcmp(now.current_key,before->pending.event_requirement==0?before->expected_key:before->current_key)) return FALSE;
            }
        }
    }
    for(unsigned i=0;i<plan->dependency_count;++i) if(!stp_dependency_current(plan,&plan->dependency[i])) return FALSE;
    SettingsModel repeated={0};
    if(!stp_selected_member(doc,item,&repeated) || memcmp(&model,&repeated,sizeof(model)) ||
        !st_value(item->setting,ST_ENUM,0x100,&current) || memcmp(&preset,&current,sizeof(preset)) ||
        !stp_registry(&registry,&categories,&category_count) || registry!=plan->registry ||
        categories!=plan->categories || category_count!=plan->category_count ||
        !ach_vector(item->setting+0x1A8,STP_TARGET_LIMIT,8,&array,&count) ||
        array!=plan->target_array || (unsigned)count!=plan->target_vector_count) return FALSE;
    for(unsigned i=0;i<plan->target_vector_count;++i) {
        uintptr_t target;
        if(!read_exact(array+8u*i,&target,8) || target!=plan->target_pointer[i]) return FALSE;
    }
    return TRUE;
}
static BOOL st_preset_plan_current(const SettingsDocument *doc,const SettingsItem *item,const StPresetPlan *plan) {
    return stp_plan_verify(doc,item,plan,FALSE);
}
static BOOL st_preset_ack(const SettingsDocument *doc,const SettingsItem *item,const StPresetPlan *plan) {
    return stp_plan_verify(doc,item,plan,TRUE);
}
static BOOL st_preset_plan(const SettingsDocument *doc,const SettingsItem *item,unsigned index,
    StPresetConditionFn condition_fn,void *context,StPresetPlan *plan) {
    uintptr_t record;int32_t count;StValue value={0};char key[STP_IDENTIFIER_LIMIT+1u];
    if(!plan) return FALSE;
    ZeroMemory(plan,sizeof(*plan));
    if(!stp_selected_member(doc,item,&plan->graph) ||
        !stp_identifier(item->setting+0x78,key) || strcmp(key,"quality") ||
        !st_value(item->setting,ST_ENUM,0x100,&value) || !value.enabled ||
        !ach_vector(item->setting+0x190,STP_PRESET_LIMIT,0x40,&plan->presets,&count) || count<=0 || index>=(unsigned)count) goto fail;
    plan->preset_count=(unsigned)count;plan->index=index;plan->before_index=(unsigned)value.bits;
    plan->preset_pending=value;
    if(!st_value(item->setting,ST_ENUM,0xE8,&plan->preset_current)) goto fail;
    plan->preset_event=value.event_requirement;plan->window=doc->layout.window;plan->model=plan->graph.address;
    plan->page=item->page;plan->group=item->group;plan->entry=item->entry;plan->setting=item->setting;
    memcpy(plan->setting_key,key,sizeof(plan->setting_key));
    if(!stp_identifier(item->setting+0x88,plan->setting_label_key) ||
        !read_exact(item->setting+0x98,&plan->preset_version,4)) goto fail;
    if(!ach_vector(item->setting+0x150,STP_PRESET_LIMIT,16,&plan->keys,&count) || (unsigned)count!=plan->preset_count) goto fail;
    plan->key_count=(unsigned)count;record=plan->presets+0x40u*index;
    if(!stp_identifier_empty(record+8u,plan->preset_key,index==0) ||
        (index && (!stp_identifier(plan->keys+16u*index,key) || strcmp(key,plan->preset_key))) ||
        !ach_vector(record+0x28u,STP_DEPENDENCY_LIMIT,0x98,&plan->dependencies,&count) ||
        (index==0 && (plan->preset_key[0] || count)) || (index!=0 && !count)) goto fail;
    plan->dependency_count=(unsigned)count;
    if(!stp_registry(&plan->registry,&plan->categories,&plan->category_count) ||
        !ach_vector(item->setting+0x1A8,STP_TARGET_LIMIT,8,&plan->target_array,&count) || count<=0) goto fail;
    plan->target_vector_count=(unsigned)count;
    for(unsigned i=0;i<plan->target_vector_count;++i) {
        uintptr_t target;unsigned match=plan->target_count;
        if(!read_exact(plan->target_array+8u*i,&target,8) || !target || !stp_graph_member(&plan->graph,target)) goto fail;
        plan->target_pointer[i]=target;
        for(unsigned j=0;j<plan->target_count;++j) if(plan->target[j].setting==target) { match=j;break; }
        if(match==plan->target_count) {
            if(!stp_target(target,FALSE,&plan->target[match])) goto fail;
            plan->target[match].expected_bits=plan->target[match].pending.bits;
            memcpy(plan->target[match].expected_key,plan->target[match].pending_key,sizeof(plan->target[match].expected_key));
            ++plan->target_count;
        }
    }
    for(unsigned i=0;i<plan->dependency_count;++i) {
        StPresetDependency *dep=&plan->dependency[i];uintptr_t target;unsigned char flag;
        dep->address=plan->dependencies+0x98u*i;
        if(!stp_identifier(dep->address,dep->key) || !stp_identifier(dep->address+0x10,dep->category) ||
            (strcmp(dep->category,"Graphics") && strcmp(dep->category,"Terrain")) ||
            !stp_resolve(plan,dep->category,dep->key,&target) ||
            !stp_blob(dep->address+0x20,&dep->blob,&dep->length,dep->bytes) ||
            !stp_parse_literal(dep->bytes,dep->length,&dep->expected) ||
            !read_exact(dep->address+0x90,&flag,1) || flag>1) goto fail;
        dep->conditioned=flag;dep->target_index=plan->target_count;
        for(unsigned j=0;j<plan->target_count;++j) if(plan->target[j].setting==target) { dep->target_index=j;break; }
        if(dep->target_index==plan->target_count ||
            !stp_literal_bits(&dep->expected,&plan->target[dep->target_index],&dep->expected.bits)) goto fail;
        BOOL already=FALSE,matched=TRUE;
        for(unsigned j=0;j<i;++j) if(plan->dependency[j].applied &&
            !strcmp(plan->dependency[j].key,dep->key) && !strcmp(plan->dependency[j].category,dep->category)) already=TRUE;
        if(dep->conditioned) {
            char section[STP_IDENTIFIER_LIMIT+1u],condition_key[STP_IDENTIFIER_LIMIT+1u];uint32_t version;uintptr_t cached;
            if(!stp_identifier(dep->address+0x40,condition_key) || !stp_identifier(dep->address+0x50,section) ||
                strcmp(section,"Graphics") || strcmp(condition_key,"resolution") ||
                !stp_resolve(plan,section,condition_key,&dep->condition_target) ||
                !stp_graph_member(&plan->graph,dep->condition_target) ||
                !stp_target(dep->condition_target,TRUE,&dep->condition) ||
                !read_exact(dep->address+0x80,&cached,8) || cached!=dep->condition_target ||
                !read_exact(dep->address+0x60,&version,4) || version!=dep->condition.version ||
                !read_exact(dep->address+0x88,&flag,1) || flag>1 ||
                !stp_blob(dep->address+0x68,&dep->condition_blob,&dep->condition_length,dep->condition_bytes) ||
                !stp_parse_literal(dep->condition_bytes,dep->condition_length,&dep->condition_expected) ||
                !stp_literal_bits(&dep->condition_expected,&dep->condition,&dep->condition_expected.bits)) goto fail;
            dep->negated=flag;
            memcpy(dep->condition_category,section,sizeof(dep->condition_category));
            if(!already) {
                /* Evaluating every condition before mutation is valid only if
                 * no earlier applied immediate target can change that current
                 * condition value. Refuse such a sequential dependency. */
                for(unsigned j=0;j<i;++j) if(plan->dependency[j].applied) {
                    const StPresetTarget *prior=&plan->target[plan->dependency[j].target_index];
                    if(prior->setting==dep->condition_target && prior->pending.event_requirement==0 &&
                        prior->expected_bits!=prior->current.bits) goto fail;
                }
                BOOL native_match=FALSE;
                matched=dep->condition.current.bits==dep->condition_expected.bits;
                if(dep->negated) matched=!matched;
                if(!condition_fn || !condition_fn(context,dep->address+0x38,dep->condition_target,&native_match) ||
                    matched!=native_match) goto fail;
            }
        }
        dep->applied=!already && matched;
        if(dep->applied) {
            StPresetTarget *target_value=&plan->target[dep->target_index];
            target_value->expected_bits=dep->expected.bits;
            memcpy(target_value->expected_key,dep->expected.key,sizeof(target_value->expected_key));
        }
    }
    plan->valid=TRUE;
    if(!st_preset_plan_current(doc,item,plan)) goto fail;
    return TRUE;
fail:
    ZeroMemory(plan,sizeof(*plan));return FALSE;
}

#endif
