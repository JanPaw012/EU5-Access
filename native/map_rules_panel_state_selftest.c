/* Production numeric reader/helpers on real own-process RPM buffers.
 * No foreign process, game, native getter, text payload or private data.
 * Fixture getters model borrowed pointers; exceptions escape to a caller SEH. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define MRC_RULE_LIMIT 128u
#define MRC_CHOICE_LIMIT 128u
typedef struct LoadGameVector {uintptr_t array;int32_t capacity,count;} LoadGameVector;
typedef struct MrcRoot {struct {uintptr_t controller;} view;LoadGameVector model;BOOL loaded;} MrcRoot;
static _Alignas(8) unsigned char controller[0x100],rules[3][0x80],settings[3][3][8],foreign_setting[8];
static uintptr_t pairs[3][2],choices[3][3];
static uintptr_t fail_at;static unsigned reads,foreign_refused,checks,failures,getter_calls,getter_mode,bad_getter_args;
static BOOL owned(uintptr_t at,SIZE_T size,const void *base,size_t bytes) {
    uintptr_t low=(uintptr_t)base;return at>=low && size<=bytes && at-low<=bytes-size;
}
static BOOL read_exact(uintptr_t at,void *out,SIZE_T size) {
    ++reads;if(at==fail_at)return FALSE;
    if(!owned(at,size,controller,sizeof(controller)) && !owned(at,size,rules,sizeof(rules)) &&
       !owned(at,size,pairs,sizeof(pairs)) && !owned(at,size,choices,sizeof(choices))) {
        ++foreign_refused;return FALSE;
    }
    SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),(const void *)at,out,size,&got) && got==size;
}
static BOOL ld_pointer(uintptr_t at){return at>=0x10000u && at<UINT64_C(0x800000000000) && !(at&7u);}
static BOOL ld_vector(uintptr_t at,unsigned limit,unsigned stride,LoadGameVector *out) {
    LoadGameVector a={0},b={0};
    if(!read_exact(at,&a,sizeof(a)) || !read_exact(at,&b,sizeof(b)) || memcmp(&a,&b,sizeof(a)) ||
       a.count<0 || (unsigned)a.count>limit || a.capacity<a.count || a.capacity>4096 ||
       (a.count && (!ld_pointer(a.array) || a.array>UINTPTR_MAX-(uintptr_t)a.count*stride)))return FALSE;
    *out=a;return TRUE;
}
#include "map_rules_panel_state.inc"
static MrcRoot root;static MrpModelState model,other,zero;
static uintptr_t target[MRC_RULE_LIMIT],zero_target[MRC_RULE_LIMIT];
#define CHECK(x) do{++checks;if(!(x)){++failures;printf("FAIL line=%u: %s\n",__LINE__,#x);}}while(0)
static void vector(void *at,uintptr_t array,unsigned count){LoadGameVector v={array,(int32_t)count,(int32_t)count};memcpy(at,&v,sizeof(v));}
static void i32(void *at,int32_t value){memcpy(at,&value,4);}
static void setup(void) {
    ZeroMemory(controller,sizeof(controller));ZeroMemory(rules,sizeof(rules));ZeroMemory(settings,sizeof(settings));
    ZeroMemory(pairs,sizeof(pairs));ZeroMemory(choices,sizeof(choices));ZeroMemory(&root,sizeof(root));
    ZeroMemory(&model,sizeof(model));ZeroMemory(&other,sizeof(other));
    fail_at=0;reads=foreign_refused=getter_calls=getter_mode=bad_getter_args=0;
    for(unsigned i=0;i<3u;++i) {
        for(unsigned j=0;j<3u;++j)choices[i][j]=(uintptr_t)settings[i][j];
        pairs[i][0]=(uintptr_t)rules[i];pairs[i][1]=choices[i][0];
        vector(rules[i]+0x30u,(uintptr_t)choices[i],3u);
    }
    vector(controller+0x58u,(uintptr_t)pairs,3u);i32(controller+0xC0u,-1);
    root.loaded=TRUE;root.view.controller=(uintptr_t)controller;
    memcpy(&root.model,controller+0x58u,sizeof(root.model));
}
static void refused(void){memset(&model,0xA5,sizeof(model));CHECK(!mrp_model_sample(&root,&model));CHECK(!memcmp(&model,&zero,sizeof(model)));}
static uintptr_t fixture_default(uintptr_t rule) {
    ++getter_calls;
    unsigned index=3u;for(unsigned i=0;i<3u;++i)if(rule==(uintptr_t)rules[i])index=i;
    if(index==3u){++bad_getter_args;return 0u;}
    if(getter_mode==1u)return 0u;
    if(getter_mode==2u)return (uintptr_t)foreign_setting;
    if(getter_mode==3u)return choices[index][getter_calls&1u?2u:1u];
    if(getter_mode==4u && getter_calls==3u)RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,NULL);
    return choices[index][index==0u?2u:1u]; /* Both are deliberately not choice0. */
}
static void refused_targets(const MrpModelState *source,MrpDefaultGetter getter) {
    memset(target,0xA5,sizeof(target));CHECK(!mrp_default_targets(source,target,getter));
    CHECK(!memcmp(target,zero_target,sizeof(target)));
}
int main(void) {
    setup();CHECK(mrp_model_sample(&root,&model));CHECK(reads && !foreign_refused && model.loaded && model.model.count==3);
    CHECK(model.rule[2].rule==(uintptr_t)rules[2] && model.rule[1].setting==choices[1][0]);
    CHECK(!model.ironman && !model.preset_window && model.selected==-1 && mrp_model_shape(&model));
    setup();controller[0x70u]=controller[0xE0u]=1u;i32(controller+0xC0u,2);
    CHECK(mrp_model_sample(&root,&model) && model.ironman && model.preset_window && model.selected==2);
    setup();root.loaded=FALSE;refused();CHECK(!reads);
    memset(&model,0xA5,sizeof(model));CHECK(!mrp_model_sample(NULL,&model));CHECK(!memcmp(&model,&zero,sizeof(model)));
    CHECK(!mrp_model_sample(&root,NULL));
    setup();root.model.count=2;refused();setup();root.model.array+=16u;refused();
    setup();vector(controller+0x58u,(uintptr_t)pairs,0u);root.model.count=root.model.capacity=0;refused();
    setup();vector(controller+0x58u,(uintptr_t)pairs,129u);refused();
    setup();controller[0x70u]=2u;refused();setup();controller[0xE0u]=2u;refused();
    setup();i32(controller+0xC0u,-2);refused();
    setup();pairs[1][0]=pairs[0][0];refused();setup();pairs[1][1]=0;refused();
    setup();pairs[1][0]=0x10000u;refused();CHECK(foreign_refused==1u);
    setup();vector(rules[1]+0x30u,0x10000u,3u);refused();CHECK(foreign_refused==1u);
    setup();vector(rules[1]+0x30u,(uintptr_t)choices[1],0u);refused();
    setup();vector(rules[1]+0x30u,(uintptr_t)choices[1],129u);refused();
    setup();choices[1][2]=choices[1][1];refused();setup();choices[1][1]=0;refused();
    setup();pairs[1][1]=(uintptr_t)foreign_setting;refused();
    setup();fail_at=(uintptr_t)rules[1]+0x30u;refused(); /* Partial earlier rows are erased. */

    setup();CHECK(mrp_model_sample(&root,&model));other=model;
    CHECK(mrp_model_rules_same(&model,&other) && mrp_model_settings_same(&model,&other));
    other.rule[0].setting=choices[0][2];CHECK(mrp_model_rules_same(&model,&other) && !mrp_model_settings_same(&model,&other));
    other=model;other.ironman=1u;other.preset_window=1u;other.selected=1;
    CHECK(mrp_model_settings_same(&model,&other)); /* Helper names deliberately compare only rules/settings. */
    other=model;other.model.array+=16u;CHECK(!mrp_model_rules_same(&model,&other));
    other=model;other.model.capacity++;CHECK(!mrp_model_rules_same(&model,&other));
    other=model;other.rule[1].rule=(uintptr_t)rules[2];CHECK(!mrp_model_rules_same(&model,&other));
    other=model;other.rule[1].choice[1]=choices[2][1];CHECK(!mrp_model_rules_same(&model,&other));
    other=model;other.rule[1].choices.array+=8u;CHECK(!mrp_model_rules_same(&model,&other));
    other=model;other.model.count=129;CHECK(!mrp_model_rules_same(&model,&other));
    other=model;other.rule[0].choices.count=129;CHECK(!mrp_model_rules_same(&model,&other));
    CHECK(!mrp_model_rules_same(NULL,&model) && !mrp_model_settings_same(&model,NULL));

    CHECK(mrp_default_targets(&model,target,fixture_default));
    CHECK(getter_calls==6u && !bad_getter_args && target[0]==choices[0][2] && target[1]==choices[1][1] && !target[3]);
    CHECK(!mrp_model_targets(&model,&model,target));other=model;
    for(unsigned i=0;i<3u;++i)other.rule[i].setting=target[i];
    CHECK(mrp_model_targets(&model,&other,target));
    target[1]=(uintptr_t)foreign_setting;CHECK(!mrp_model_targets(&model,&other,target));
    CHECK(!mrp_model_targets(&model,&other,NULL));
    for(unsigned mode=1u;mode<=3u;++mode) {
        getter_mode=mode;getter_calls=0u;refused_targets(&model,fixture_default);CHECK(getter_calls==2u && !bad_getter_args);
    }
    getter_calls=0u;refused_targets(&model,NULL);CHECK(!getter_calls);
    refused_targets(NULL,fixture_default);CHECK(!getter_calls);
    other=model;other.loaded=FALSE;refused_targets(&other,fixture_default);CHECK(!getter_calls);
    other=model;other.model.count=129;refused_targets(&other,fixture_default);CHECK(!getter_calls);
    other=model;other.rule[0].choice[2]=other.rule[0].choice[1];refused_targets(&other,fixture_default);CHECK(!getter_calls);
    CHECK(!mrp_default_targets(&model,NULL,fixture_default) && !getter_calls);
    getter_mode=4u;getter_calls=0u;BOOL caught=FALSE;memset(target,0xA5,sizeof(target));
    __try {(void)mrp_default_targets(&model,target,fixture_default);}
    __except(EXCEPTION_EXECUTE_HANDLER) {caught=TRUE;}
    CHECK(caught && getter_calls==3u && !bad_getter_args);
    CHECK(!memcmp(target,zero_target,sizeof(target))); /* Caller owns fault; no partial targets escape. */
    printf("map_rules_panel_state: %u checks, %u failures; own RPM and fixture getters only, no EU5/native getter/private payload\n",checks,failures);
    return failures?1:0;
}
