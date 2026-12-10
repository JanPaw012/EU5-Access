#ifndef EU5ACCESS_MAP_RULES_PANEL_STATE
#define EU5ACCESS_MAP_RULES_PANEL_STATE
/* Numeric model only. All rows, including other tabs, participate in a
 * reset/preset result. No assumption that the first choice is the default.
 * Values returned by the separate HWND default getter remain borrowed and
 * must occur exactly once in these freshly validated choice vectors. */
typedef struct MrpRuleState {
    uintptr_t rule,setting,choice[MRC_CHOICE_LIMIT];
    LoadGameVector choices;
} MrpRuleState;
typedef struct MrpModelState {
    LoadGameVector model;
    MrpRuleState rule[MRC_RULE_LIMIT];
    unsigned char ironman,preset_window;
    int32_t selected;
    BOOL loaded;
} MrpModelState;
static BOOL mrp_model_sample(const MrcRoot *root,MrpModelState *out) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));
    if(!root || !root->loaded)goto refused;
    if(!ld_vector(root->view.controller+0x58u,MRC_RULE_LIMIT,16u,&out->model) ||
       out->model.count<=0 || memcmp(&out->model,&root->model,sizeof(out->model)) ||
       !read_exact(root->view.controller+0x70u,&out->ironman,1u) || out->ironman>1u ||
       !read_exact(root->view.controller+0xE0u,&out->preset_window,1u) || out->preset_window>1u ||
       !read_exact(root->view.controller+0xC0u,&out->selected,4u) || out->selected< -1)goto refused;
    for(unsigned i=0;i<(unsigned)out->model.count;++i) {
        MrpRuleState *r=&out->rule[i];uintptr_t pair[2]={0};
        if(!read_exact(out->model.array+(uintptr_t)i*16u,pair,sizeof(pair)) ||
           !ld_pointer(pair[0]) || !ld_pointer(pair[1]))goto refused;
        r->rule=pair[0];r->setting=pair[1];
        for(unsigned j=0;j<i;++j)if(out->rule[j].rule==r->rule)goto refused;
        if(!ld_vector(r->rule+0x30u,MRC_CHOICE_LIMIT,8u,&r->choices) || r->choices.count<=0 ||
           !read_exact(r->choices.array,r->choice,(SIZE_T)r->choices.count*8u))goto refused;
        unsigned selected=0;
        for(unsigned j=0;j<(unsigned)r->choices.count;++j) {
            if(!ld_pointer(r->choice[j]))goto refused;
            for(unsigned k=0;k<j;++k)if(r->choice[k]==r->choice[j])goto refused;
            if(r->choice[j]==r->setting)++selected;
        }
        if(selected!=1u)goto refused;
    }
    out->loaded=TRUE;return TRUE;
refused:SecureZeroMemory(out,sizeof(*out));return FALSE;
}
/* Cached numeric shape only, never a substitute for the caller's fresh
 * source proof. Bound every helper before indexing or passing a rule pointer
 * to an explicitly supplied HWND getter. This performs no native call/RPM. */
static BOOL mrp_model_shape(const MrpModelState *model) {
    if(!model || !model->loaded || model->model.count<=0 ||
       (unsigned)model->model.count>MRC_RULE_LIMIT || model->model.capacity<model->model.count ||
       model->model.capacity>4096 || !ld_pointer(model->model.array) ||
       model->ironman>1u || model->preset_window>1u || model->selected< -1)return FALSE;
    for(unsigned i=0;i<(unsigned)model->model.count;++i) {
        const MrpRuleState *r=&model->rule[i];unsigned selected=0;
        if(!ld_pointer(r->rule) || !ld_pointer(r->setting) || r->choices.count<=0 ||
           (unsigned)r->choices.count>MRC_CHOICE_LIMIT || r->choices.capacity<r->choices.count ||
           r->choices.capacity>4096 || !ld_pointer(r->choices.array))return FALSE;
        for(unsigned j=0;j<i;++j)if(model->rule[j].rule==r->rule)return FALSE;
        for(unsigned j=0;j<(unsigned)r->choices.count;++j) {
            if(!ld_pointer(r->choice[j]))return FALSE;
            for(unsigned k=0;k<j;++k)if(r->choice[k]==r->choice[j])return FALSE;
            if(r->choice[j]==r->setting)++selected;
        }
        if(selected!=1u)return FALSE;
    }
    return TRUE;
}
static BOOL mrp_model_rules_same(const MrpModelState *a,const MrpModelState *b) {
    if(!mrp_model_shape(a) || !mrp_model_shape(b) || memcmp(&a->model,&b->model,sizeof(a->model)))return FALSE;
    for(unsigned i=0;i<(unsigned)a->model.count;++i) {
        const MrpRuleState *x=&a->rule[i],*y=&b->rule[i];
        if(x->rule!=y->rule || memcmp(&x->choices,&y->choices,sizeof(x->choices)) ||
           memcmp(x->choice,y->choice,sizeof(x->choice)))return FALSE;
    }
    return TRUE;
}
static BOOL mrp_model_settings_same(const MrpModelState *a,const MrpModelState *b) {
    if(!mrp_model_rules_same(a,b))return FALSE;
    for(unsigned i=0;i<(unsigned)a->model.count;++i)if(a->rule[i].setting!=b->rule[i].setting)return FALSE;
    return TRUE;
}
static BOOL mrp_model_targets(const MrpModelState *before,const MrpModelState *after,
                              const uintptr_t target[MRC_RULE_LIMIT]) {
    if(!target || !mrp_model_rules_same(before,after))return FALSE;
    for(unsigned i=0;i<(unsigned)before->model.count;++i) {
        unsigned found=0;
        for(unsigned j=0;j<(unsigned)before->rule[i].choices.count;++j)
            if(before->rule[i].choice[j]==target[i])++found;
        if(found!=1u || after->rule[i].setting!=target[i])return FALSE;
    }
    return TRUE;
}
/* Borrowed setting pointer, never owned/freed by this helper. The exact-EXE
 * HWND caller supplies the ABI-verified getter and owns source/identity/TTL
 * checks before/after, plus SEH/fault handling. No scope may cross a getter.
 * Nothing here authorizes a worker call or guesses that choice0 is default.
 * Commit only after the full two-result/member proof; a getter exception
 * escapes to the caller while the output remains completely zero. */
typedef uintptr_t (*MrpDefaultGetter)(uintptr_t rule);
static BOOL mrp_default_targets(const MrpModelState *model,uintptr_t out[MRC_RULE_LIMIT],MrpDefaultGetter getter) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(uintptr_t)*MRC_RULE_LIMIT);
    if(!getter || !mrp_model_shape(model))return FALSE;
    uintptr_t target[MRC_RULE_LIMIT]={0};
    for(unsigned i=0;i<(unsigned)model->model.count;++i) {
        const MrpRuleState *r=&model->rule[i];
        uintptr_t first=getter(r->rule),second=getter(r->rule);unsigned found=0;
        if(!first || first!=second)return FALSE;
        for(unsigned j=0;j<(unsigned)r->choices.count;++j)if(r->choice[j]==first)++found;
        if(found!=1u)return FALSE;target[i]=first;
    }
    memcpy(out,target,sizeof(target));SecureZeroMemory(target,sizeof(target));return TRUE;
}
#endif
