/* Bounded query/RPM only: exact process, GUI roots, SingleView and six
 * supplied plain Scenario records. Public TEXT is read only inside this
 * verified view; no EDIT, account/save/profile payloads, getters, input,
 * hooks, writes, launch, heap scan or settings changes. No per-PID addresses. */
#define NEW_GAME_MODEL_PROBE_TREE_ONLY
#include "new_game_model_probe.c"

#define NG_REC_SCENARIOS 6u
#define NG_REC_DATABASES 16u
#define NG_REC_DB_LIMIT 256u
#define NG_REC_TEXT_LIMIT 96u
#define NG_REC_NODE_LIMIT 512u
#define NG_REC_TEXT_BYTES 4096u
#define NG_REC_BUTTON_LIMIT 64u
#define NG_REC_CALLBACK_LIMIT 128u
#define NG_REC_ACTION_LIMIT 8u
#define NG_REC_NESTED_LIMIT 4u
#define NG_REC_ARGUMENT_LIMIT 4u
#define NG_REC_DEPENDENCY_LIMIT 8u
typedef struct NgRecVector {
    uintptr_t array,allocator;
    int32_t capacity,count;
} NgRecVector;
typedef struct NgRecArgument {
    uintptr_t address,wrapper;
    uint32_t type;
    int32_t kind;
} NgRecArgument;
typedef struct NgRecNested {
    uintptr_t address,wrapper;
    NgRecVector args;
    uint32_t type,argument_index;
    int32_t passed,kind,dependency_index;
    unsigned char flag;
    NgRecArgument argument[NG_REC_ARGUMENT_LIMIT];
} NgRecNested;
typedef struct NgRecExpression {
    uintptr_t address,wrapper;
    NgRecVector nested,args,literals,dependencies;
    uint32_t type,dependency[NG_REC_DEPENDENCY_LIMIT];
    int32_t passed,kind,dependency_index;
    unsigned char flag;
    NgRecNested call[NG_REC_NESTED_LIMIT];
    NgRecArgument argument[NG_REC_ARGUMENT_LIMIT];
} NgRecExpression;
typedef struct NgRecCallback {
    uintptr_t widget,address,vt,function,owner;
    unsigned group,action_index,callback_index,compiled;
    NgRecExpression expression;
} NgRecCallback;
typedef struct NgRecAction {
    uintptr_t address,side,global,side_vt,side_function[4];
    NgRecVector callbacks,contexts;
    uint32_t enabled_raw,codes[3];
    unsigned callback_first,callback_count,side_audio,side_identifier_valid;
    unsigned side_identifier_length,side_identifier_expected;
    unsigned char tag;
} NgRecAction;
typedef struct NgRecButton {
    uintptr_t address,parent,data,manager,manager_vt,single,confirm,before,pending;
    uintptr_t single_vt,single_owner,confirm_vt,confirm_owner;
    uint32_t flags,single_descriptor,confirm_descriptor;
    int32_t iterator[2];
    NgRecVector other[6],actions;
    unsigned callback_first[6],callback_count[6];
    NgRecAction action[NG_REC_ACTION_LIMIT];
} NgRecButton;
typedef struct NgRecFailure {
    uintptr_t widget,data,array,record,model,vt,secondary,previous_model;
    unsigned child,step;
    int32_t count;
    uint32_t type,id,previous_id;
    unsigned char tag,supplied;
} NgRecFailure;
typedef struct NgRecScenario {
    uintptr_t container,data,array,record,model,vt,secondary;
    int32_t count;
    uint32_t flags,id,country;
    unsigned char tag,supplied;
} NgRecScenario;
typedef struct NgRecDatabase {
    uintptr_t slot,model,vt,secondary,array;
    int32_t capacity,count;
    unsigned char initialized;
    uintptr_t items[NG_REC_DB_LIMIT];
    unsigned members;
} NgRecDatabase;
typedef struct NgRecText {
    uintptr_t widget,parent;
    uint32_t flags,length;
    char bytes[NG_REC_TEXT_BYTES+1u];
} NgRecText;
typedef struct NgRecSnapshot {
    NgProbeMain main;
    uintptr_t view,parent,root,context,data,array,record,model,owner,manager;
    uintptr_t main_view,single_view,selected,null_scenario,db;
    uintptr_t skip_setting,skip_vt,skip_header,skip_representation;
    int32_t count,current,transition;
    uint32_t type,scenario_type,flags,selected_id;
    unsigned char skip_requirement,skip_value;
    NgRecScenario scenario[NG_REC_SCENARIOS];
    NgRecDatabase database[NG_REC_DATABASES];
    NgRecText text[NG_REC_TEXT_LIMIT];
    NgRecButton button[NG_REC_BUTTON_LIMIT];
    NgRecCallback callback[NG_REC_CALLBACK_LIMIT];
    NgRecFailure failure;
    unsigned buttons,callbacks;
    unsigned scenarios,texts,nodes,registry_matches;
} NgRecSnapshot;

/* Engine3140190: tag0 and tag1 each contain the bare pointer at record+0.
 * Supplied must be one. Union+28 is inactive for this exact subset. */
static BOOL ng_rec_record(uintptr_t widget,uint32_t type,unsigned expected_tag,
                          BOOL optional,uintptr_t *data_out,uintptr_t *array_out,
                          int32_t *count_out,uintptr_t *record_out,uintptr_t *model_out,
                          NgRecFailure *failure) {
    uintptr_t data=0,array=0,record=0,model=0;int32_t count=0;unsigned matches=0;
    *data_out=*array_out=*record_out=*model_out=0;*count_out=0;
    failure->widget=widget;failure->type=type;failure->step=1;
    failure->data=failure->array=failure->record=failure->model=0;
    failure->vt=failure->secondary=0;failure->count=0;failure->tag=failure->supplied=0;
    if(!read_exact(widget+0xE8,&data,8)) return FALSE;
    failure->data=data;
    /* A model-free direct child may have no data object. That is only a
     * successful no-record result for the optional discovery operation. */
    if(!data) return optional;
    failure->step=2;
    if(!load_probe_pointer(data) || !ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    failure->array=array;failure->count=count;
    for(int32_t i=0;i<count;++i) {
        uintptr_t at=array+(uintptr_t)i*64u;uint32_t candidate;unsigned char tag,supplied;
        failure->step=3;
        if(!read_exact(at+0x38,&candidate,4)) return FALSE;
        if(candidate!=type) continue;
        failure->record=at;failure->step=4;
        if(++matches!=1 || !read_exact(at+0x30,&tag,1) ||
           !read_exact(at+0x3C,&supplied,1) || !read_exact(at,&model,8)) return FALSE;
        failure->tag=tag;failure->supplied=supplied;failure->model=model;
        if(tag!=expected_tag || supplied!=1 || !load_probe_pointer(model)) return FALSE;
        record=at;
    }
    if(!matches && !optional) return FALSE;
    *data_out=data;*array_out=array;*count_out=count;*record_out=record;*model_out=model;
    return TRUE;
}
static BOOL ng_rec_find_view(const Menu *menu,uintptr_t *out) {
    uintptr_t found=0;
    for(unsigned r=0;r<menu->found.tool_dialog_count;++r) {
        uintptr_t layers[256];uint32_t count=0;
        if(!gui_tree_children(menu->found.tool_dialogs[r].parent,layers,&count)) return FALSE;
        for(unsigned l=0;l<count;++l) if(object_name_is(layers[l],"_layer_")) {
            uintptr_t views[256];uint32_t n=0;
            if(!gui_tree_children(layers[l],views,&n)) return FALSE;
            for(unsigned v=0;v<n;++v) if(object_name_is(views[v],"mainmenu_single_player")) {
                if(found) return FALSE;
                found=views[v];
            }
        }
    }
    *out=found;return found && ach_vt(found,UBER_WIDGET_VTABLE_RVA);
}
static BOOL ng_rec_parent_chain(const Menu *menu,uintptr_t view,uintptr_t *root,uintptr_t *context) {
    uintptr_t seen[32],at=view,ctx=0;unsigned depth=0;
    while(at && depth<32u) {
        uintptr_t parent,current;
        for(unsigned i=0;i<depth;++i) if(seen[i]==at) return FALSE;
        seen[depth++]=at;
        if(!read_exact(at+0xF0,&parent,8) || !read_exact(at+0xE0,&current,8) ||
           !load_probe_pointer(current) || (ctx && ctx!=current) ||
           (parent && !linked_child(parent,at))) return FALSE;
        ctx=current;
        if(!parent) {
            unsigned roots=0;uintptr_t context_root=0;
            for(unsigned i=0;i<menu->found.tool_dialog_count;++i)
                if(menu->found.tool_dialogs[i].parent==at) ++roots;
            if(roots!=1 || !object_name_is(at,"_root_") ||
               !read_exact(ctx+0xD8,&context_root,8) || context_root!=at) return FALSE;
            *root=at;*context=ctx;return TRUE;
        }
        at=parent;
    }
    return FALSE;
}
static BOOL ng_rec_skip(NgRecSnapshot *out) {
    uintptr_t representation,header;
    if(!read_exact(target_base+0x838BCA0u,&out->skip_setting,8) ||
       !load_probe_pointer(out->skip_setting) || !ach_vt(out->skip_setting,0x65C01A8u) ||
       !read_exact(out->skip_setting,&out->skip_vt,8) ||
       !read_exact(out->skip_setting+0xB0,&out->skip_requirement,1) || out->skip_requirement>2u) return FALSE;
    unsigned offset=out->skip_requirement==2u?0xB8u:0xE8u;
    if(!read_exact(out->skip_setting+offset,&header,8) ||
       (header&~(uintptr_t)1)!=target_base+0x75C4980u) return FALSE;
    representation=out->skip_setting+offset+8u;
    if((header&1u) && (!read_exact(representation,&representation,8) || !load_probe_pointer(representation))) return FALSE;
    out->skip_header=header;out->skip_representation=representation;
    return read_exact(representation,&out->skip_value,1) && out->skip_value<=1u;
}
static BOOL ng_rec_databases(NgRecSnapshot *out) {
    uintptr_t matched=0;
    for(unsigned d=0;d<NG_REC_DATABASES;++d) {
        NgRecDatabase *db=&out->database[d];db->slot=target_base+0x7609B68u+(uintptr_t)d*16u;
        if(!read_exact(db->slot,&db->model,8) || !read_exact(db->slot+8,&db->initialized,1) || db->initialized>1u) return FALSE;
        if(!db->initialized || !db->model) continue;
        if(!load_probe_pointer(db->model) || !ach_vt(db->model,0x630EDB0u) ||
           !ach_vt(db->model+0x38,0x631A318u) || !read_exact(db->model,&db->vt,8) ||
           !read_exact(db->model+0x38,&db->secondary,8) ||
           !ach_vector(db->model+0x98,NG_REC_DB_LIMIT,8,&db->array,&db->count) ||
           !read_exact(db->model+0xA0,&db->capacity,4) || db->capacity<db->count ||
           (db->count && !read_exact(db->array,db->items,(SIZE_T)db->count*8u))) return FALSE;
        for(int32_t i=0;i<db->count;++i) {
            if(!load_probe_pointer(db->items[i])) return FALSE;
            for(int32_t j=0;j<i;++j) if(db->items[i]==db->items[j]) return FALSE;
        }
        for(unsigned s=0;s<NG_REC_SCENARIOS;++s) {
            unsigned matches=0;
            for(int32_t i=0;i<db->count;++i) if(db->items[i]==out->scenario[s].model) ++matches;
            if(matches>1u) return FALSE;
            db->members+=matches;
        }
        if(db->members==NG_REC_SCENARIOS) {
            if(matched && matched!=db->model) return FALSE;
            matched=db->model;++out->registry_matches;
        }
    }
    out->db=matched;return matched!=0;
}
static BOOL ng_rec_vector(uintptr_t at,unsigned limit,unsigned stride,NgRecVector *out) {
    uintptr_t array=0;int32_t count=0;
    if(!ach_vector(at,limit,stride,&array,&count) ||
       !read_exact(at,&out->array,8) || !read_exact(at+8,&out->capacity,4) ||
       !read_exact(at+12,&out->count,4) || !read_exact(at+16,&out->allocator,8) ||
       out->array!=array || out->count!=count) return FALSE;
    return TRUE;
}
/* Second owned level: the exact 32-byte context conversion records consumed
 * by 351BDF0. Only type/kind/function are read. The +10 PdxString label and
 * every other payload/padding byte are deliberately skipped. */
static BOOL ng_rec_arguments(const NgRecVector *vector,NgRecArgument *out) {
    for(int32_t i=0;i<vector->count;++i) {
        NgRecArgument *a=&out[i];a->address=vector->array+(uintptr_t)i*32u;
        if(!read_exact(a->address,&a->type,4) || !read_exact(a->address+4,&a->kind,4) ||
           !read_exact(a->address+8,&a->wrapper,8)) return FALSE;
    }
    return TRUE;
}
/* The expression owns 96-byte prepared calls. Their argument vectors own
 * 32-byte context conversion records. No native getter is executed; literal
 * vectors are sampled as headers only, without following their payloads. */
static BOOL ng_rec_expression(uintptr_t address,NgRecExpression *out) {
    out->address=address;
    if(!load_probe_pointer(address) || address>UINTPTR_MAX-0xC8u ||
       !ng_rec_vector(address,NG_REC_NESTED_LIMIT,96,&out->nested) ||
       !ng_rec_vector(address+0x18,NG_REC_ARGUMENT_LIMIT,32,&out->args) ||
       !ng_rec_vector(address+0xA0,4,48,&out->literals) ||
       !ng_rec_vector(address+0xB8,NG_REC_DEPENDENCY_LIMIT,8,&out->dependencies) ||
       !read_exact(address+0x34,&out->passed,4) || !read_exact(address+0x38,&out->kind,4) ||
       !read_exact(address+0x40,&out->wrapper,8) || !read_exact(address+0x58,&out->type,4) ||
       !read_exact(address+0x5C,&out->flag,1) || !read_exact(address+0x64,&out->dependency_index,4) ||
       !ng_rec_arguments(&out->args,out->argument)) return FALSE;
    for(int32_t i=0;i<out->dependencies.count;++i)
        if(!read_exact(out->dependencies.array+(uintptr_t)i*8u,&out->dependency[i],4)) return FALSE;
    for(int32_t i=0;i<out->nested.count;++i) {
        NgRecNested *n=&out->call[i];n->address=out->nested.array+(uintptr_t)i*96u;
        if(!ng_rec_vector(n->address,NG_REC_ARGUMENT_LIMIT,32,&n->args) ||
           !read_exact(n->address+0x1C,&n->passed,4) || !read_exact(n->address+0x20,&n->kind,4) ||
           !read_exact(n->address+0x28,&n->wrapper,8) || !read_exact(n->address+0x40,&n->type,4) ||
           !read_exact(n->address+0x44,&n->flag,1) || !read_exact(n->address+0x48,&n->argument_index,4) ||
           !read_exact(n->address+0x4C,&n->dependency_index,4) ||
           !ng_rec_arguments(&n->args,n->argument)) return FALSE;
    }
    return TRUE;
}
static BOOL ng_rec_callbacks(NgRecSnapshot *snapshot,uintptr_t widget,unsigned group,
                             unsigned action_index,const NgRecVector *vector,
                             unsigned *first,unsigned *count) {
    *first=snapshot->callbacks;*count=0;
    for(int32_t i=0;i<vector->count;++i) {
        if(snapshot->callbacks>=NG_REC_CALLBACK_LIMIT) return FALSE;
        NgRecCallback *c=&snapshot->callback[snapshot->callbacks];
        c->widget=widget;c->group=group;c->action_index=action_index;c->callback_index=(unsigned)i;
        snapshot->failure.step=40;snapshot->failure.widget=widget;
        if(!read_exact(vector->array+(uintptr_t)i*72u+64u,&c->address,8) ||
           !load_probe_pointer(c->address) || !read_exact(c->address,&c->vt,8) || !load_probe_rva(c->vt)) return FALSE;
        if(!read_exact(c->vt+0x10,&c->function,8)) return FALSE;
        c->compiled=c->vt==target_base+0x657D1B0u || c->vt==target_base+0x630B4B0u;
        if(c->compiled) {
            uintptr_t expression=0;snapshot->failure.step=41;snapshot->failure.record=c->address;
            if(!read_exact(c->address+8,&c->owner,8) ||
               !read_exact(c->address+0x10,&expression,8) || !ng_rec_expression(expression,&c->expression)) return FALSE;
        }
        ++snapshot->callbacks;++*count;
    }
    return TRUE;
}
static BOOL ng_rec_mode(uintptr_t mode,uintptr_t *vt,uintptr_t *owner,uint32_t *descriptor) {
    if(!mode) return TRUE;
    return load_probe_pointer(mode) && mode<=UINTPTR_MAX-0x20u &&
        read_exact(mode,vt,8) && load_probe_rva(*vt) &&
        read_exact(mode+0x10,owner,8) && read_exact(mode+0x18,descriptor,4);
}
static BOOL ng_rec_button(NgRecSnapshot *snapshot,uintptr_t widget,uintptr_t parent,
                          uintptr_t data,uint32_t flags) {
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    if(snapshot->buttons>=NG_REC_BUTTON_LIMIT) return FALSE;
    NgRecButton *b=&snapshot->button[snapshot->buttons];
    b->address=widget;b->parent=parent;b->data=data;b->flags=flags;
    snapshot->failure.widget=widget;snapshot->failure.step=30;
    if(!read_exact(widget+0xA00,&b->manager,8) || !read_exact(widget+0x328,b->iterator,8) ||
       !ng_rec_vector(widget+0xA08,NG_REC_ACTION_LIMIT,0x270,&b->actions)) return FALSE;
    for(unsigned g=0;g<6;++g) {
        if(!ng_rec_vector(widget+groups[g],8,72,&b->other[g]) ||
           !ng_rec_callbacks(snapshot,widget,groups[g],UINT32_MAX,&b->other[g],
                             &b->callback_first[g],&b->callback_count[g])) return FALSE;
    }
    snapshot->failure.step=31;
    if(b->manager && (!load_probe_pointer(b->manager) ||
       !read_exact(b->manager,&b->manager_vt,8) || !load_probe_rva(b->manager_vt) ||
       !read_exact(b->manager+0x88,&b->single,8) || !read_exact(b->manager+0x10,&b->confirm,8) ||
       !read_exact(b->manager+0x130,&b->before,8) || !read_exact(b->manager+0x170,&b->pending,8) ||
       !ng_rec_mode(b->single,&b->single_vt,&b->single_owner,&b->single_descriptor) ||
       !ng_rec_mode(b->confirm,&b->confirm_vt,&b->confirm_owner,&b->confirm_descriptor))) return FALSE;
    for(int32_t i=0;i<b->actions.count;++i) {
        NgRecAction *a=&b->action[i];a->address=b->actions.array+(uintptr_t)i*0x270u;
        snapshot->failure.step=32;snapshot->failure.record=a->address;
        if(!read_exact(a->address+0x268,&a->tag,1)) return FALSE;
        /* Only the actual action branch tag0 has these metadata fields. */
        if(a->tag) continue;
        if(!read_exact(a->address+0xD0,&a->enabled_raw,4) ||
           !read_exact(a->address+0xB4,a->codes,12) || !read_exact(a->address+0xC0,&a->side,8) ||
           !read_exact(a->address+0xC8,&a->global,8) ||
           !ng_rec_vector(a->address+0x20,8,8,&a->contexts) ||
           !ng_rec_vector(a->address,8,72,&a->callbacks) ||
           !ng_rec_callbacks(snapshot,widget,0xA08,(unsigned)i,&a->callbacks,&a->callback_first,&a->callback_count)) return FALSE;
        /* E3FFA0 consumes C0 as an event factory, not a compiled callback.
         * Exact RTTI/instructions prove this Wwise description's public
         * event identifier at +8. Unknown factories remain metadata-only. */
        if(a->side && (!load_probe_pointer(a->side) || !read_exact(a->side,&a->side_vt,8) ||
           !load_probe_rva(a->side_vt) || !read_exact(a->side_vt,a->side_function,sizeof(a->side_function)))) return FALSE;
        if(a->side_vt==target_base+0x658E930u &&
           a->side_function[0]==target_base+0x339E100u &&
           a->side_function[1]==target_base+0x339E0D0u &&
           a->side_function[2]==target_base+0x339E130u &&
           a->side_function[3]==target_base+0x6B3090u) {
            char name[65],repeat[65];unsigned length=0;
            a->side_audio=1;
            a->side_identifier_valid=(unsigned)pdx_read_utf8(a->side+8,name,repeat,64,&length);
            if(a->side_identifier_valid) {
                a->side_identifier_length=length;
                a->side_identifier_expected=(unsigned)!strcmp(name,"UI_button_gameNew_confirm");
            }
            SecureZeroMemory(name,sizeof(name));SecureZeroMemory(repeat,sizeof(repeat));
        }
    }
    ++snapshot->buttons;return TRUE;
}
/* Read no payload from hidden branches or non-TEXT widgets, especially EDIT.
 * The selected-panel descriptions and captions are public frontend content. */
static BOOL ng_rec_public_text(NgRecSnapshot *out) {
    typedef struct NgRecVisit {uintptr_t at,parent;unsigned hidden,depth;} NgRecVisit;
    NgRecVisit queue[NG_REC_NODE_LIMIT];unsigned read=0,write=1;
    queue[0]=(NgRecVisit){out->view,out->parent,0,0};
    while(read<write) {
        NgRecVisit visit=queue[read++];uintptr_t parent,context,vt,data;uint32_t raw;
        out->failure.widget=visit.at;out->failure.child=read-1;out->failure.step=20;
        if(visit.depth>32u || !read_exact(visit.at+0xF0,&parent,8) || parent!=visit.parent ||
           !linked_child(parent,visit.at) || !read_exact(visit.at+0xE0,&context,8) || context!=out->context ||
           !read_exact(visit.at,&vt,8) || !read_exact(visit.at+0xD8,&raw,4) ||
           !read_exact(visit.at+0xE8,&data,8)) return FALSE;
        unsigned hidden=visit.hidden || ((raw&8u)!=0);
        if(vt==target_base+BUTTON_VTABLE_RVA && !ng_rec_button(out,visit.at,parent,data,raw&0xFFFFFu)) return FALSE;
        if(!hidden && vt==target_base+TEXT_VTABLE_RVA) {
            if(out->texts>=NG_REC_TEXT_LIMIT) return FALSE;
            NgRecText *text=&out->text[out->texts];char repeat[NG_REC_TEXT_BYTES+1u];unsigned length=0;
            text->widget=visit.at;text->parent=parent;text->flags=raw&0xFFFFFu;
            if(!pdx_read_utf8(visit.at+0x3C8,text->bytes,repeat,NG_REC_TEXT_BYTES,&length)) return FALSE;
            text->length=(uint32_t)length;SecureZeroMemory(repeat,sizeof(repeat));
            if(length) ++out->texts;
            else ZeroMemory(text,sizeof(*text));
        }
        uintptr_t children[256];uint32_t count=0;
        if(!gui_tree_children(visit.at,children,&count) || count>NG_REC_NODE_LIMIT-write) return FALSE;
        for(uint32_t c=0;c<count;++c) {
            for(unsigned i=0;i<write;++i) if(queue[i].at==children[c]) return FALSE;
            queue[write++]=(NgRecVisit){children[c],visit.at,hidden,visit.depth+1u};
        }
    }
    out->nodes=write;ZeroMemory(&out->failure,sizeof(out->failure));return TRUE;
}
static BOOL ng_rec_sample(const Menu *menu,NgRecSnapshot *out,const char **stage) {
    ZeroMemory(out,sizeof(*out));*stage="main";
    if(!ng_probe_main(menu,&out->main)) return FALSE;
    *stage="view";
    if(!ng_rec_find_view(menu,&out->view) || !read_exact(out->view+0xF0,&out->parent,8) ||
       !ng_rec_parent_chain(menu,out->view,&out->root,&out->context) ||
       !read_exact(out->view+0xD8,&out->flags,4) ||
       !read_exact(target_base+0x8417994u,&out->type,4) || !out->type || out->type>65535u ||
       !read_exact(target_base+0x8417844u,&out->scenario_type,4) || !out->scenario_type ||
       out->scenario_type>65535u || out->type==out->scenario_type ||
       !ng_rec_record(out->view,out->type,1,FALSE,&out->data,&out->array,&out->count,&out->record,&out->model,&out->failure) ||
       !ach_vt(out->model,0x6329138u) || !ach_vt(out->model+0x10,0x6328830u) ||
       !read_exact(out->model+0x28,&out->owner,8) || out->owner!=out->view ||
       !ach_pdx_equals(out->model+0x40,"mainmenu_single_player")) return FALSE;
    *stage="manager";
    if(!read_exact(out->model+0x60,&out->manager,8) || out->manager!=out->main.manager ||
       !ach_vt(out->manager,0x63289E8u) || !ach_vt(out->manager+0x60,0x6328858u) ||
       !read_exact(out->manager+8,&out->current,4) || out->current<0 || out->current>1 ||
       !read_exact(out->manager+0xC,&out->transition,4) ||
       !read_exact(out->manager+0x10,&out->main_view,8) || out->main_view!=out->main.model ||
       !read_exact(out->manager+0x18,&out->single_view,8) || out->single_view!=out->model ||
       !read_exact(out->model+0x68,&out->selected_id,4) || !read_exact(out->model+0x70,&out->selected,8) ||
       !read_exact(target_base+0x83B81C8u,&out->null_scenario,8) ||
       !ach_vt(out->null_scenario,0x6311968u) || !ach_vt(out->null_scenario+0x60,0x631A720u)) return FALSE;
    *stage="scenarios";
    uintptr_t children[256];uint32_t count=0;
    if(!gui_tree_children(out->view,children,&count)) return FALSE;
    for(uint32_t c=0;c<count;++c) {
        NgRecScenario value={0};value.container=children[c];uintptr_t parent,context;
        out->failure.child=c;
        if(!ng_rec_record(value.container,out->scenario_type,0,TRUE,&value.data,&value.array,&value.count,&value.record,&value.model,&out->failure)) return FALSE;
        if(!value.record) continue;
        value.tag=0;value.supplied=1;
        out->failure.step=5;
        if(out->scenarios>=NG_REC_SCENARIOS || !read_exact(value.model,&value.vt,8) ||
           !read_exact(value.model+0x60,&value.secondary,8)) return FALSE;
        out->failure.vt=value.vt;out->failure.secondary=value.secondary;
        if(value.vt!=target_base+0x6739888u || value.secondary!=target_base+0x673A140u ||
           !read_exact(value.container+0xF0,&parent,8) || parent!=out->view || !linked_child(parent,value.container) ||
           !read_exact(value.container+0xE0,&context,8) || context!=out->context ||
           !read_exact(value.container+0xD8,&value.flags,4) ||
           !read_exact(value.model+0x50,&value.id,4) || !read_exact(value.model+0x54,&value.country,4)) return FALSE;
        out->failure.id=value.id;out->failure.step=6;
        for(unsigned i=0;i<out->scenarios;++i) {
            out->failure.previous_model=out->scenario[i].model;out->failure.previous_id=out->scenario[i].id;
            /* IsScenarioSelected(EFF3A0) compares pointer+70. SelectScenario
             * copies +50 to Single+68, but no static contract makes +50
             * globally unique. Six unique pointers and DB membership do. */
            if(out->scenario[i].model==value.model) return FALSE;
        }
        out->scenario[out->scenarios++]=value;
    }
    if(out->scenarios!=NG_REC_SCENARIOS) return FALSE;
    if(out->selected) {
        unsigned matches=0;
        for(unsigned i=0;i<out->scenarios;++i) if(out->scenario[i].model==out->selected && out->scenario[i].id==out->selected_id) ++matches;
        if(matches!=1) return FALSE;
    }
    *stage="registry";
    if(!ng_rec_databases(out)) return FALSE;
    *stage="skip";
    if(!ng_rec_skip(out)) return FALSE;
    *stage="public_text";
    return ng_rec_public_text(out);
}
static void ng_rec_print_public(const char *text,uint32_t length) {
    for(uint32_t i=0;i<length;++i) {
        unsigned char c=(unsigned char)text[i];
        if(c=='\n') fputs("\\n",stdout);
        else if(c=='\r') fputs("\\r",stdout);
        else if(c=='\t') fputs("\\t",stdout);
        else if(c=='\\') fputs("\\\\",stdout);
        else if(c<32u || c==127u) printf("\\x%02x",(unsigned)c);
        else putchar(c);
    }
}
static void ng_rec_print_arguments(uintptr_t widget,uintptr_t callback,unsigned nested,
                                   const NgRecVector *vector,const NgRecArgument *argument) {
    for(int32_t i=0;i<vector->count;++i) {
        const NgRecArgument *a=&argument[i];
        printf("NEW_GAME_RECOMMENDED_CONTEXT_ARGUMENT widget=%llx callback=%llx nested_index=%u index=%d address=%llx type=%u kind=%d wrapper_rva=%llx wrapper_code=%d string_label_read=0 payloads_read=0\n",
            (unsigned long long)widget,(unsigned long long)callback,nested,i,(unsigned long long)a->address,
            a->type,a->kind,(unsigned long long)load_probe_rva(a->wrapper),
            load_probe_rva(a->wrapper)!=0 && ok_game_code(a->wrapper));
    }
}
static void ng_rec_print_bindings(const NgRecSnapshot *s) {
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    for(unsigned i=0;i<s->buttons;++i) {
        const NgRecButton *b=&s->button[i];
        printf("NEW_GAME_RECOMMENDED_BUTTON index=%u widget=%llx parent=%llx data=%llx flags=%x manager=%llx manager_vt_rva=%llx single=%llx single_vt_rva=%llx single_owner=%llx single_owner_same=%d single_descriptor=%u confirm=%llx confirm_vt_rva=%llx confirm_owner=%llx confirm_owner_same=%d confirm_descriptor=%u before=%llx pending=%llx actions=%d iterator=%d,%d\n",
            i,(unsigned long long)b->address,(unsigned long long)b->parent,(unsigned long long)b->data,b->flags,
            (unsigned long long)b->manager,(unsigned long long)load_probe_rva(b->manager_vt),
            (unsigned long long)b->single,(unsigned long long)load_probe_rva(b->single_vt),
            (unsigned long long)b->single_owner,b->single && b->single_owner==b->address,b->single_descriptor,
            (unsigned long long)b->confirm,(unsigned long long)load_probe_rva(b->confirm_vt),
            (unsigned long long)b->confirm_owner,b->confirm && b->confirm_owner==b->address,b->confirm_descriptor,
            (unsigned long long)b->before,(unsigned long long)b->pending,b->actions.count,b->iterator[0],b->iterator[1]);
        for(unsigned g=0;g<6;++g)
            printf("NEW_GAME_RECOMMENDED_CALLBACK_VECTOR widget=%llx group=%x array=%llx count=%d capacity=%d\n",
                (unsigned long long)b->address,groups[g],(unsigned long long)b->other[g].array,b->other[g].count,b->other[g].capacity);
        for(int32_t a=0;a<b->actions.count;++a) {
            const NgRecAction *r=&b->action[a];
            printf("NEW_GAME_RECOMMENDED_ACTION widget=%llx index=%d record=%llx tag=%u enabled_raw_dword=%u enabled_not_interpreted=1 codes=%u,%u,%u contexts=%d callbacks=%d side=%llx global=%llx active_branch_read=%d\n",
                (unsigned long long)b->address,a,(unsigned long long)r->address,r->tag,r->enabled_raw,
                r->codes[0],r->codes[1],r->codes[2],r->contexts.count,r->callbacks.count,
                (unsigned long long)r->side,(unsigned long long)r->global,r->tag==0);
            if(r->side)
                printf("NEW_GAME_RECOMMENDED_COMMAND_FACTORY widget=%llx action_index=%d factory=%llx vt_rva=%llx virtual0_rva=%llx virtual8_rva=%llx virtual10_rva=%llx virtual18_rva=%llx audio_type=%u public_identifier_valid=%u public_identifier_length=%u expected_confirm_event=%u arbitrary_payload_logged=0 native_calls=0\n",
                    (unsigned long long)b->address,a,(unsigned long long)r->side,(unsigned long long)load_probe_rva(r->side_vt),
                    (unsigned long long)load_probe_rva(r->side_function[0]),(unsigned long long)load_probe_rva(r->side_function[1]),
                    (unsigned long long)load_probe_rva(r->side_function[2]),(unsigned long long)load_probe_rva(r->side_function[3]),
                    r->side_audio,r->side_identifier_valid,r->side_identifier_length,r->side_identifier_expected);
        }
    }
    for(unsigned i=0;i<s->callbacks;++i) {
        const NgRecCallback *c=&s->callback[i];const NgRecExpression *e=&c->expression;
        printf("NEW_GAME_RECOMMENDED_CALLBACK index=%u widget=%llx group=%x action_index=%u callback_index=%u callback=%llx vt_rva=%llx function_rva=%llx owner=%llx owner_same=%d compiled=%u\n",
            i,(unsigned long long)c->widget,c->group,c->action_index,c->callback_index,
            (unsigned long long)c->address,(unsigned long long)load_probe_rva(c->vt),
            (unsigned long long)load_probe_rva(c->function),(unsigned long long)c->owner,c->owner==c->widget,c->compiled);
        if(!c->compiled) continue;
        printf("NEW_GAME_RECOMMENDED_EXPRESSION widget=%llx callback=%llx expression=%llx wrapper_rva=%llx wrapper_code=%d nested=%d nested_array=%llx args=%d literals=%d dependencies=%d type=%u passed=%d kind=%d flag=%u dependency_index=%d payloads_read=0\n",
            (unsigned long long)c->widget,(unsigned long long)c->address,(unsigned long long)e->address,
            (unsigned long long)load_probe_rva(e->wrapper),load_probe_rva(e->wrapper)!=0 && ok_game_code(e->wrapper),
            e->nested.count,(unsigned long long)e->nested.array,e->args.count,e->literals.count,e->dependencies.count,
            e->type,e->passed,e->kind,e->flag,e->dependency_index);
        for(int32_t d=0;d<e->dependencies.count;++d)
            printf("NEW_GAME_RECOMMENDED_DEPENDENCY widget=%llx callback=%llx index=%d type=%u selected=%d\n",
                (unsigned long long)c->widget,(unsigned long long)c->address,d,e->dependency[d],d==e->dependency_index);
        ng_rec_print_arguments(c->widget,c->address,UINT32_MAX,&e->args,e->argument);
        for(int32_t n=0;n<e->nested.count;++n) {
            const NgRecNested *a=&e->call[n];
            printf("NEW_GAME_RECOMMENDED_NESTED widget=%llx callback=%llx index=%d node=%llx wrapper_rva=%llx wrapper_code=%d args=%d args_array=%llx type=%u passed=%d kind=%d flag=%u argument_index=%u dependency_index=%d payloads_read=0\n",
                (unsigned long long)c->widget,(unsigned long long)c->address,n,(unsigned long long)a->address,
                (unsigned long long)load_probe_rva(a->wrapper),load_probe_rva(a->wrapper)!=0 && ok_game_code(a->wrapper),
                a->args.count,(unsigned long long)a->args.array,a->type,a->passed,a->kind,a->flag,a->argument_index,a->dependency_index);
            ng_rec_print_arguments(c->widget,c->address,(unsigned)n,&a->args,a->argument);
        }
    }
}
#ifndef NEW_GAME_RECOMMENDED_PROBE_TREE_ONLY
int main(int argc,char **argv) {
    ULONGLONG parsed_pid=0,expected=0;int result=1;const char *stage="args";
    NgRecSnapshot *sample=NULL;
    if(argc!=3 || !load_probe_number(argv[1],UINT32_MAX,&parsed_pid) ||
       !load_probe_number(argv[2],UINT64_MAX,&expected)) return 1;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)parsed_pid);
    if(!target_handle) return 2;
    if(!load_probe_same_process(expected)) {result=2;goto done;}
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)parsed_pid);
    if(snap==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL ok=Module32FirstW(snap,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    if(ok) {target_base=(uintptr_t)module.modBaseAddr;load_probe_image_size=module.modBaseSize;}
    CloseHandle(snap);if(!ok || !load_probe_image_size || !exact_game_hash()) {result=4;goto done;}
    sample=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*sample));
    if(!sample) {result=5;goto done;}
    Menu menu={0};uintptr_t login=0;unsigned logins=0;stage="roots";
    if(!login_state_roots(&menu,&login,&logins) || menu.found.panels!=1 ||
       !ng_rec_sample(&menu,&sample[0],&stage) || !ng_rec_sample(&menu,&sample[1],&stage) ||
       memcmp(&sample[0],&sample[1],sizeof(sample[0])) ||
       !gui_roots_match_found(&menu.found) || !load_probe_same_process(expected)) {result=6;goto failure;}
    const NgRecSnapshot *s=&sample[0];
    printf("NEW_GAME_RECOMMENDED pid=%llu creation=%llu view=%llx model=%llx record=%llx type=%u scenario_type=%u root=%llx context=%llx flags=%x owner_same=1 exact_exe=1 stable=1 native_calls=0 heap_scan=0 private_payloads=0\n",
        parsed_pid,expected,(unsigned long long)s->view,(unsigned long long)s->model,(unsigned long long)s->record,
        s->type,s->scenario_type,(unsigned long long)s->root,(unsigned long long)s->context,s->flags&0xFFFFFu);
    printf("NEW_GAME_RECOMMENDED_MANAGER manager=%llx current=%d transition=%d main=%llx single=%llx main_showing=%u selected=%llx selected_id=%u selected_present=%d two_samples=1\n",
        (unsigned long long)s->manager,s->current,s->transition,(unsigned long long)s->main_view,
        (unsigned long long)s->single_view,s->main.showing,(unsigned long long)s->selected,s->selected_id,s->selected!=0);
    for(unsigned i=0;i<s->scenarios;++i) {
        const NgRecScenario *a=&s->scenario[i];
        printf("NEW_GAME_RECOMMENDED_SCENARIO index=%u container=%llx record=%llx tag=%u supplied=%u model=%llx vt_rva=%llx secondary_rva=%llx flags=%x id=%u country_raw=%u selected=%d member=1 two_samples=1\n",
            i,(unsigned long long)a->container,(unsigned long long)a->record,a->tag,a->supplied,(unsigned long long)a->model,
            (unsigned long long)load_probe_rva(a->vt),(unsigned long long)load_probe_rva(a->secondary),a->flags&0xFFFFFu,a->id,a->country,s->selected==a->model);
    }
    for(unsigned i=0;i<NG_REC_DATABASES;++i) {
        const NgRecDatabase *d=&s->database[i];
        printf("NEW_GAME_RECOMMENDED_REGISTRY index=%u initialized=%u database=%llx count=%d six_members=%u matched=%d same_db_alias_allowed=1 tls_current_index_unknown=1\n",
            i,d->initialized,(unsigned long long)(d->initialized?d->model:0),d->count,d->members,d->model==s->db);
    }
    ng_rec_print_bindings(s);
    printf("NEW_GAME_RECOMMENDED_SKIP global_rva=838bca0 setting=%llx requirement=%u descriptor_rva=%llx heap=%u value=%u two_samples=1 native_calls=0\n",
        (unsigned long long)s->skip_setting,s->skip_requirement,(unsigned long long)load_probe_rva(s->skip_header&~(uintptr_t)1),
        (unsigned)(s->skip_header&1u),s->skip_value);
    for(unsigned i=0;i<s->texts;++i) {
        printf("NEW_GAME_RECOMMENDED_PUBLIC_TEXT index=%u widget=%llx parent=%llx flags=%x length=%u value=",i,
            (unsigned long long)s->text[i].widget,(unsigned long long)s->text[i].parent,s->text[i].flags,s->text[i].length);
        ng_rec_print_public(s->text[i].bytes,s->text[i].length);putchar('\n');
    }
    printf("NEW_GAME_RECOMMENDED_END stable=1 scenarios=%u database_unique=1 database_alias_slots=%u texts=%u nodes=%u buttons=%u callbacks=%u native_calls=0 tls_getter_calls=0 private_payloads=0\n",
        s->scenarios,s->registry_matches,s->texts,s->nodes,s->buttons,s->callbacks);result=0;goto done;
failure:
    printf("NEW_GAME_RECOMMENDED_FAIL stage=%s stable=0 native_calls=0 text_payloads_printed=0 private_payloads=0\n",stage);
    if(sample) for(unsigned i=0;i<2;++i) {
        const NgRecFailure *f=&sample[i].failure;
        printf("NEW_GAME_RECOMMENDED_FAIL_METADATA sample=%u step=%u child=%u widget=%llx type=%u data=%llx records=%llx count=%d record=%llx tag=%u supplied=%u model=%llx vt_rva=%llx secondary_rva=%llx field50=%u previous_model=%llx previous_field50=%u duplicate_model=%d duplicate_field50=%d scenarios_read=%u buttons_read=%u callbacks_read=%u payloads_printed=0\n",
            i,f->step,f->child,(unsigned long long)f->widget,f->type,(unsigned long long)f->data,
            (unsigned long long)f->array,f->count,(unsigned long long)f->record,f->tag,f->supplied,
            (unsigned long long)f->model,(unsigned long long)load_probe_rva(f->vt),
            (unsigned long long)load_probe_rva(f->secondary),f->id,(unsigned long long)f->previous_model,f->previous_id,
            f->model!=0 && f->model==f->previous_model,f->id==f->previous_id,
            sample[i].scenarios,sample[i].buttons,sample[i].callbacks);
    }
done:
    if(sample) {SecureZeroMemory(sample,2u*sizeof(*sample));HeapFree(GetProcessHeap(),0,sample);}
    CloseHandle(target_handle);target_handle=NULL;return result;
}
#endif
