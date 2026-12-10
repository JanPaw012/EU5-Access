#ifndef EU5ACCESS_NEW_GAME_RECOMMENDED_BINDING
#define EU5ACCESS_NEW_GAME_RECOMMENDED_BINDING
/* Strict metadata binding for the measured Single frontend. No expression,
 * getter or game callback is evaluated here. Select accepts only the measured
 * active inner target with its complete ordered Select/Warp pair. The outer
 * card is an ancestor identity, never a fallback target for activation.
 * Owners and complete argument graphs are part of the proof. Native enabled/focus/modal/occlusion checks
 * still belong to the HWND actor. Plain Scenario records are read separately
 * from the generic interface reader; its accepted subset is not widened. */
typedef struct NrArgumentBinding {
    uintptr_t address,wrapper;
    uint32_t type;
    int32_t kind;
} NrArgumentBinding;
typedef struct NrNestedBinding {
    uintptr_t address,wrapper;
    AmBindingVector args;
    uint32_t type,argument_index;
    int32_t passed,kind,dependency;
    unsigned char flag;
    NrArgumentBinding argument[1];
} NrNestedBinding;
typedef struct NrExpressionBinding {
    uintptr_t address,wrapper;
    AmBindingVector nested,args,literals,dependencies;
    uint32_t type,dep[2];
    int32_t passed,kind,dependency;
    unsigned char flag;
    NrNestedBinding nested_call[2];
} NrExpressionBinding;
typedef struct NrAudioBinding {
    uintptr_t address,vtable,function[4];
} NrAudioBinding;
typedef struct NrActionBinding {
    uintptr_t address,callback,function,owner,side,global;
    AmBindingVector callbacks,contexts;
    uint32_t enabled,codes[3];
    unsigned char tag;
    NrAudioBinding audio;
    NrExpressionBinding expression;
} NrActionBinding;
typedef struct NrPlainBinding {
    uintptr_t record,value;
    unsigned char tag,supplied;
} NrPlainBinding;
typedef struct NrWidgetBinding {
    uintptr_t record,value;
    unsigned char tag,supplied;
} NrWidgetBinding;
typedef struct NrButtonBinding {
    uintptr_t button,target,scenario,manager,single,confirm,before,pending,mode_owner;
    uintptr_t model_owner,model_manager;
    AmBindingVector actions,other[6],inner_children;
    uint32_t type,scenario_type,descriptor;
    int32_t current,transition;
    unsigned kind,index,depth,resolved,view_depth,scenario_depth,action_count,inner_variant;
    NrActionBinding action[2];
    StBindingNode node[ST_BINDING_DEPTH];
    NrPlainBinding plain[ST_BINDING_DEPTH];
    NrWidgetBinding widget[ST_BINDING_DEPTH];
} NrButtonBinding;

/* Exact EXE/PID28488 metadata binds type38 to E2C460 (Widget.WarpCursor).
 * No registry global for this type is asserted. 31421C0/3140190 first convert
 * the own tag1 +0 pointer even when final=0; union+28 is inactive for tag1.
 * 3142B40 may then overwrite it from a supplied ancestor record. Reject that
 * shadowing, duplicate records and dynamic getters instead of evaluating any.
 * This separate reader does not widen st_binding_node's interface subset. */
static BOOL nr_binding_widget(const StBindingNode *node,NrWidgetBinding *out) {
    if(!out || !node) return FALSE;
    ZeroMemory(out,sizeof(*out));
    for(int32_t i=0;i<node->records.count;++i) {
        if(node->types[i]!=38u) continue;
        uintptr_t at=node->records.array+(uintptr_t)i*64u;
        if(out->record || !read_exact(at,&out->value,8) ||
           !read_exact(at+0x30,&out->tag,1) || !read_exact(at+0x3C,&out->supplied,1) ||
           out->supplied || (out->tag==1 ? out->value!=node->widget :
                            out->tag!=0 || out->value!=0)) return FALSE;
        out->record=at;
    }
    return TRUE;
}

static BOOL nr_binding_plain(const StBindingNode *node,uint32_t type,NrPlainBinding *out) {
    if(!out || !node || !type) return FALSE;
    ZeroMemory(out,sizeof(*out));
    for(int32_t i=0;i<node->records.count;++i) {
        if(node->types[i]!=type) continue;
        uintptr_t at=node->records.array+(uintptr_t)i*64u;
        if(out->record || !read_exact(at,&out->value,8) ||
           !read_exact(at+0x30,&out->tag,1) || out->tag ||
           !read_exact(at+0x3C,&out->supplied,1) || out->supplied>1 ||
           (out->supplied ? !ld_pointer(out->value) : out->value!=0)) return FALSE;
        out->record=at;
    }
    return TRUE;
}
static BOOL nr_binding_expression(uintptr_t expression,unsigned wrapper,uint32_t type,
                                  const uint32_t *deps,unsigned count,unsigned nested,
                                  NrExpressionBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);NrExpressionBinding e={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));e.address=expression;
    if(!ld_pointer(expression) || expression>UINTPTR_MAX-0xC8u || count>2 || nested>1 ||
       !am_binding_vector(expression,nested,96,(int)nested,&e.nested) ||
       !am_binding_vector(expression+0x18,0,32,0,&e.args) ||
       !am_binding_vector(expression+0xA0,0,48,0,&e.literals) ||
       !am_binding_vector(expression+0xB8,count,8,(int)count,&e.dependencies) ||
       !read_exact(expression+0x34,&e.passed,4) || e.passed ||
       !read_exact(expression+0x38,&e.kind,4) || e.kind!=3 ||
       !read_exact(expression+0x40,&e.wrapper,8) || e.wrapper!=base+wrapper ||
       !read_exact(expression+0x58,&e.type,4) || e.type!=type ||
       !read_exact(expression+0x5C,&e.flag,1) || e.flag ||
       !read_exact(expression+0x64,&e.dependency,4) || e.dependency!=(count?(int32_t)count-1:-1)) return FALSE;
    for(unsigned i=0;i<count;++i) if(!read_exact(e.dependencies.array+(uintptr_t)i*8u,&e.dep[i],4) || e.dep[i]!=deps[i]) return FALSE;
    *out=e;return TRUE;
}
/* C0 is the post-A08 command factory, not an enabled predicate. Targeted
 * Ghidra 339E930/3394C30/33A95E0 and the measured factory identify this exact
 * Wwise event description; +8 is its active public PdxString16 event name.
 * Production new-game-recommended-production-diag2-31788-20261003.txt
 * stores the 25-byte lowercase event, unlike the mixed-case GUI declaration.
 * Keep exact matching; do not accept arbitrary case variants.
 * No command is invoked here, and no arbitrary event payload is retained. */
static BOOL nr_binding_audio_sample(uintptr_t description,NrAudioBinding *out) {
    static const unsigned methods[4]={0x339E100u,0x339E0D0u,0x339E130u,0x6B3090u};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);NrAudioBinding a={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));a.address=description;
    if(!ld_pointer(description) || description>UINTPTR_MAX-24u ||
       !read_exact(description,&a.vtable,8) || a.vtable!=base+0x658E930u) return FALSE;
    for(unsigned i=0;i<4;++i)
        if(!read_exact(a.vtable+(uintptr_t)i*8u,&a.function[i],8) || a.function[i]!=base+methods[i]) return FALSE;
    if(!ach_pdx_equals(description+8,"ui_button_gamenew_confirm")) return FALSE;
    *out=a;return TRUE;
}
static BOOL nr_binding_audio(uintptr_t description,NrAudioBinding *out) {
    NrAudioBinding a,b;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!nr_binding_audio_sample(description,&a) || !nr_binding_audio_sample(description,&b) ||
       memcmp(&a,&b,sizeof(a))) return FALSE;
    *out=a;return TRUE;
}
static BOOL nr_binding_action(uintptr_t record,uintptr_t button,unsigned wrapper,uint32_t type,
                              const uint32_t *deps,unsigned count,unsigned nested,unsigned code,
                              NrActionBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;NrActionBinding a={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));a.address=record;
    if(!ld_pointer(record) || record>UINTPTR_MAX-0x270u ||
       !read_exact(record+0x268,&a.tag,1) || a.tag ||
       /* DB80E0 reads BYTE D0. D1..D3 are not part of this proved state;
        * never compare their diagnostic DWORD/padding as binding identity. */
       !read_exact(record+0xD0,&a.enabled,1) ||
       !read_exact(record+0xB4,a.codes,12) || a.codes[0]!=code ||
       a.codes[1]!=(wrapper==0xF0B280u?1u:0u) || a.codes[2] ||
       !read_exact(record+0xC0,&a.side,8) || !read_exact(record+0xC8,&a.global,8) || a.global ||
       ((wrapper==0xF0B280u || wrapper==0xF0B2C0u) ? !nr_binding_audio(a.side,&a.audio) : a.side!=0) ||
       !am_binding_vector(record,1,72,1,&a.callbacks) || !am_binding_vector(record+0x20,0,8,0,&a.contexts) ||
       !read_exact(a.callbacks.array+0x40,&a.callback,8) || !ld_pointer(a.callback) ||
       !ach_vt(a.callback,0x630B4B0u) || !read_exact(base+0x630B4B0u+0x10,&a.function,8) ||
       a.function!=base+0xE75C20u || !read_exact(a.callback+8,&a.owner,8) || a.owner!=button ||
       !read_exact(a.callback+0x10,&expression,8) ||
       !nr_binding_expression(expression,wrapper,type,deps,count,nested,&a.expression)) return FALSE;
    *out=a;return TRUE;
}

/* PID31788 selected-model report: Self has one context-conversion record for
 * Play (GetSelectedScenario), and none for direct Scenario.Self selection.
 * Only the three active metadata fields of args32 are read, never its label. */
static BOOL nr_binding_nested(NrExpressionBinding *expression,unsigned kind,uint32_t single,uint32_t scenario) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);NrNestedBinding n={0};
    unsigned count=kind==NR_PLAY?1u:0u;
    if(!expression || (kind!=NR_SELECT && kind!=NR_PLAY) || expression->nested.count!=1 ||
       !ld_pointer(expression->nested.array)) return FALSE;
    n.address=expression->nested.array;
    if(n.address>UINTPTR_MAX-96u || !am_binding_vector(n.address,count,32,(int)count,&n.args) ||
       !read_exact(n.address+0x1C,&n.passed,4) || n.passed ||
       !read_exact(n.address+0x20,&n.kind,4) || n.kind!=2 ||
       !read_exact(n.address+0x28,&n.wrapper,8) || n.wrapper!=base+0xF12AF0u ||
       !read_exact(n.address+0x40,&n.type,4) || n.type!=(kind==NR_PLAY?single:scenario) ||
       !read_exact(n.address+0x44,&n.flag,1) || n.flag!=1 ||
       !read_exact(n.address+0x48,&n.argument_index,4) || n.argument_index ||
       !read_exact(n.address+0x4C,&n.dependency,4) || n.dependency) return FALSE;
    if(count) {
        NrArgumentBinding *a=&n.argument[0];a->address=n.args.array;
        if(!ld_pointer(a->address) || a->address>UINTPTR_MAX-32u ||
           !read_exact(a->address,&a->type,4) || a->type ||
           !read_exact(a->address+4,&a->kind,4) || a->kind!=2 ||
           !read_exact(a->address+8,&a->wrapper,8) || a->wrapper!=base+0xF0B000u) return FALSE;
    }
    expression->nested_call[0]=n;return TRUE;
}
static BOOL nr_binding_confirm(NrButtonBinding *binding) {
    return binding && !binding->single && ld_pointer(binding->confirm) &&
        binding->confirm<=UINTPTR_MAX-0x1Cu && ach_vt(binding->confirm,0x631D9B8u) &&
        read_exact(binding->confirm+0x10,&binding->mode_owner,8) && binding->mode_owner==binding->button &&
        read_exact(binding->confirm+0x18,&binding->descriptor,4) && !binding->descriptor &&
        ach_vt(binding->manager,0x62FA988u);
}

static BOOL nr_button_binding_sample(const NewGameRecommendedLayout *layout,const NewGameRecommendedModel *model,
                                     unsigned kind,unsigned index,NrButtonBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget,child=0;NewGameRecommendedModel current={0};
    const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    NrButtonBinding b={0};uint32_t deps[2]={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!layout || !model || !layout->view || !layout->context || !layout->root ||
       kind>NR_BACK || (kind==NR_SELECT ? index>=NR_SCENARIO_COUNT : index!=0) ||
       !nr_model(layout,&current) || memcmp(&current,model,sizeof(current)) || model->current!=1 ||
       !nr_alpha(layout->view,TRUE) || !ld_flags(layout->view,0x6020u)) return FALSE;
    b.kind=kind;b.index=index;b.target=model->address;b.type=model->type;b.scenario_type=model->scenario_type;
    b.current=model->current;b.transition=model->transition;b.model_owner=model->view;b.model_manager=model->manager;
    if(kind==NR_SELECT) {b.button=layout->button[index];b.scenario=model->scenario[index].address;}
    else if(kind==NR_SKIP) {b.button=layout->skip;if(!model->selected) return FALSE;}
    else if(kind==NR_ANY) b.button=layout->any;
    else if(kind==NR_PLAY) {b.button=layout->play;b.scenario=model->selected;if(!b.scenario) return FALSE;}
    else b.button=layout->back;
    if(!ld_pointer(b.button) || b.button>UINTPTR_MAX-0xA20u || !ach_vt(b.button,BUTTON_VTABLE_RVA) ||
       !read_exact(b.button+0xA00,&b.manager,8) || !ld_pointer(b.manager) || b.manager>UINTPTR_MAX-0x178u ||
       !ach_vt(b.manager,0x62FA988u) ||
       !read_exact(b.manager+0x88,&b.single,8) || !read_exact(b.manager+0x10,&b.confirm,8) ||
       !read_exact(b.manager+0x130,&b.before,8) || b.before ||
       !read_exact(b.manager+0x170,&b.pending,8) || b.pending) return FALSE;
    for(unsigned i=0;i<6;++i) if(!am_binding_vector(b.button+groups[i],0,72,0,&b.other[i])) return FALSE;
    if(kind==NR_ANY) {if(b.single || !nr_binding_confirm(&b)) return FALSE;}
    else if(b.confirm || !ld_pointer(b.single) || !ach_vt(b.single,0x631D9B8u) ||
        !read_exact(b.single+0x10,&b.mode_owner,8) || b.mode_owner!=b.button ||
        !read_exact(b.single+0x18,&b.descriptor,4) || b.descriptor) return FALSE;
    BOOL inner=kind==NR_SELECT;
    b.inner_variant=inner && model->selected==b.scenario?1u:0u;
    if(kind==NR_SELECT && (!ld_pointer(layout->outer_button[index]) ||
       b.button==layout->outer_button[index] ||
       (b.button!=layout->inner_button[index][b.inner_variant] ||
                  !ld_flags(b.button,0x2000u) ||
                  !am_binding_vector(b.button+0xF8,0,8,0,&b.inner_children)))) return FALSE;
    b.action_count=inner?2u:1u;
    if(!am_binding_vector(b.button+0xA08,b.action_count,0x270,(int)b.action_count,&b.actions)) return FALSE;
    deps[0]=b.type;
    unsigned wrapper=kind==NR_BACK?0xF0B240u:kind==NR_ANY?0xF0B280u:kind==NR_SKIP?0xF0B320u:
        kind==NR_PLAY?0xF0B2C0u:0xF0B0C0u;
    unsigned depcount=kind==NR_SKIP?0u:(kind==NR_SELECT || kind==NR_PLAY)?2u:1u;
    if(depcount==2) {deps[0]=kind==NR_SELECT?b.scenario_type:b.type;deps[1]=b.type;}
    if(!nr_binding_action(b.actions.array,b.button,wrapper,kind==NR_SKIP?UINT32_MAX:b.type,
        deps,depcount,depcount==2,0,&b.action[0])) return FALSE;
    if(depcount==2 && !nr_binding_nested(&b.action[0].expression,kind,b.type,b.scenario_type)) return FALSE;
    if(inner) {
        uint32_t widget_type=38u;
        if(!nr_binding_action(b.actions.array+0x270u,b.button,0xE2C460u,widget_type,
            &widget_type,1,0,1,&b.action[1])) return FALSE;
    }
    widget=b.button;
    while(b.depth<ST_BINDING_DEPTH) {
        for(unsigned i=0;i<b.depth;++i) if(b.node[i].widget==widget) return FALSE;
        unsigned at=b.depth++;StBindingNode *node=&b.node[at];
        if(!st_binding_node(widget,child,b.type,node) || node->context!=layout->context ||
           (node->flags&(8u|2u|16u)) || (node->redirect && node->redirect!=node->parent)) return FALSE;
        if(inner) {
            NrWidgetBinding *typed=&b.widget[at];
            if(!nr_binding_widget(node,typed) || (!at && (!typed->record || typed->tag!=1 ||
                typed->value!=b.button))) return FALSE;
            /* Current active branch is determined by the fresh selected model.
             * Both measured variants have the same physical path and pair. */
            if(at==1 && (node->vtable!=base+UBER_WIDGET_VTABLE_RVA || node->children.count!=2 ||
                         node->child_index!=1)) return FALSE;
            if(at==2 && (widget!=layout->inner_branch[index][b.inner_variant] ||
                         node->vtable!=base+UBER_WIDGET_VTABLE_RVA || node->flags!=0x4020u || node->children.count!=2 ||
                         node->child_index!=0)) return FALSE;
            if(at==3 && (node->vtable!=base+0x630FE00u || node->children.count!=4 ||
                         node->child_index!=(int32_t)b.inner_variant)) return FALSE;
            if(at==4 && (node->vtable!=base+UBER_WIDGET_VTABLE_RVA || node->children.count!=1 ||
                         node->child_index!=0)) return FALSE;
            if(at==5 && (widget!=layout->outer_button[index] || node->vtable!=base+BUTTON_VTABLE_RVA ||
                         node->children.count!=2 || node->child_index!=1)) return FALSE;
            if(at==6 && (widget!=layout->scenario_container[index] || node->children.count!=1 ||
                         node->child_index!=0)) return FALSE;
        }
        if(!b.view_depth && !b.resolved && node->supplied) {
            if(node->value!=b.target) return FALSE;
            b.resolved=b.depth;
        }
        if(kind==NR_SELECT && !b.scenario_depth) {
            NrPlainBinding *plain=&b.plain[at];
            if(!nr_binding_plain(node,b.scenario_type,plain)) return FALSE;
            if(plain->supplied && plain->value!=b.scenario) return FALSE;
            if(widget==layout->scenario_container[index]) {
                const NewGameRecommendedScenario *s=&model->scenario[index];
                if(!plain->supplied || plain->record!=s->record || node->data!=s->data ||
                   node->records.array!=s->records || node->records.count!=s->record_count) return FALSE;
                b.scenario_depth=b.depth;
            } else if(plain->supplied) return FALSE;
        }
        if(widget==layout->view) {
            if(b.view_depth || !b.resolved || node->vtable!=base+UBER_WIDGET_VTABLE_RVA ||
               node->data!=model->data || node->records.array!=model->records || node->records.count!=model->record_count ||
               node->record!=model->record || node->tag!=1 || node->supplied!=1 || node->value!=b.target ||
               (kind==NR_SELECT && !b.scenario_depth)) return FALSE;
            b.view_depth=b.depth;
        }
        if(widget==layout->root) {
            if(!b.view_depth || node->parent || node->vtable!=base+WIDGET_VTABLE_RVA) return FALSE;
            *out=b;return TRUE;
        }
        if(!node->parent || (!child && kind!=NR_SKIP && !node->record)) return FALSE;
        child=widget;widget=node->parent;
    }
    return FALSE;
}
static BOOL nr_button_binding(const NewGameRecommendedLayout *layout,const NewGameRecommendedModel *model,
                              unsigned kind,unsigned index) {
    NrButtonBinding before,after;
    return nr_button_binding_sample(layout,model,kind,index,&before) &&
        nr_button_binding_sample(layout,model,kind,index,&after) && !memcmp(&before,&after,sizeof(before));
}
#endif
