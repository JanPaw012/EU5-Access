/* Synthetic binding fixtures. Content model sampling is stubbed explicitly;
 * its own fixtures verify registry/model ABI. These checks exercise complete
 * callback ownership, argument graphs and physical typed resolution without
 * EU5, native calls, HWND, hooks, NVDA or configuration. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t nr_fixture_base=0x10000000u,nr_change_address;
static SIZE_T nr_change_size;
static unsigned nr_change_reads,nr_change_after;
static unsigned char nr_change_bytes[32],nr_tooltip_vtable[24],nr_audio_vtable[32];
static BOOL nr_fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address,start=nr_fixture_base+0x630B4B0u;BOOL ok=FALSE;
    if(at>=start && at-start<=sizeof(nr_tooltip_vtable) && size<=sizeof(nr_tooltip_vtable)-(at-start)) {
        memcpy(out,nr_tooltip_vtable+(at-start),size);if(got) *got=size;ok=TRUE;
    }
    start=nr_fixture_base+0x658E930u;
    if(at>=start && at-start<=sizeof(nr_audio_vtable) && size<=sizeof(nr_audio_vtable)-(at-start)) {
        memcpy(out,nr_audio_vtable+(at-start),size);if(got) *got=size;ok=TRUE;
    }
    if(!ok) ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && at==nr_change_address && size==nr_change_size && ++nr_change_reads==nr_change_after) {
        void *target=(void *)nr_change_address;
        if(at>=start && at-start<=sizeof(nr_audio_vtable) && size<=sizeof(nr_audio_vtable)-(at-start))
            target=nr_audio_vtable+(at-start);
        memcpy(target,nr_change_bytes,nr_change_size);
    }
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)nr_fixture_base)
#define ReadProcessMemory nr_fixture_read
#define EU5ACCESS_READONLY_RESEARCH
/* Core request helpers refer to the binding while this fixture defers its
 * definition until after the explicit model sampler stub. */
struct NewGameRecommendedLayout;
struct NewGameRecommendedModel;
static BOOL nr_button_binding(const struct NewGameRecommendedLayout *,
                              const struct NewGameRecommendedModel *,unsigned,unsigned);
#define EU5ACCESS_NEW_GAME_RECOMMENDED_BINDING
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include "new_game_recommended_content.inc"
#undef EU5ACCESS_NEW_GAME_RECOMMENDED_BINDING
static NewGameRecommendedModel nr_fresh_model;
static BOOL nr_fixture_model_available;
static BOOL nr_fixture_model(const NewGameRecommendedLayout *layout,NewGameRecommendedModel *out) {
    if(!out || !layout || !nr_fixture_model_available || layout->view!=nr_fresh_model.view) return FALSE;
    *out=nr_fresh_model;return TRUE;
}
#define nr_model nr_fixture_model
#include "new_game_recommended_binding.inc"
#undef nr_model
#include <stdlib.h>
static unsigned nr_checks;
#define CHECK(x) do { ++nr_checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} } while(0)
static void nptr(unsigned char *a,unsigned at,uintptr_t value) {memcpy(a+at,&value,8);}
static void nword(unsigned char *a,unsigned at,int32_t value) {memcpy(a+at,&value,4);}
static void nvec(unsigned char *a,unsigned at,uintptr_t array,int count) {
    nptr(a,at,array);nword(a,at+8,count);nword(a,at+12,count);
}
typedef struct NrBindingFixture {
    unsigned char button[10][0xA20],manager[10][0x180],mode[10][0x20];
    unsigned char action[10][2][0x270],callback[10][2][24],callback_record[10][2][72];
    unsigned char expression[10][2][0xD0],nested[10][2][96],argument[10][32],dependency[10][2][16];
    unsigned char data[17][0x110],record[17][192];
    unsigned char inner_button[6][2][0xA20],inner_path[6][6][0x210],inner_dummy[6][7][0x210];
    unsigned char outer_data[6][0x110],outer_record[6][64];
    unsigned char scenario[6][0x70],container[6][0x210],view[0x210],layer[0x210],root[0x210],foreign[0x210];
    unsigned char audio_description[48],audio_other[48],audio_name[26];
    uintptr_t container_child[6],view_child[10],layer_child,root_child;
    uintptr_t outer_children[6][2],path_children[6][6][4];
    NewGameRecommendedLayout layout;NewGameRecommendedModel model;
} NrBindingFixture;
static void nr_stop_change(void) {
    nr_change_address=0;nr_change_size=0;nr_change_reads=0;nr_change_after=0;
    SecureZeroMemory(nr_change_bytes,sizeof(nr_change_bytes));
}
static void nr_mutate_on_read(uintptr_t at,const void *value,SIZE_T size,unsigned after) {
    nr_change_address=at;nr_change_size=size;nr_change_reads=0;nr_change_after=after;memcpy(nr_change_bytes,value,size);
}
static void nr_node(unsigned char *widget,uintptr_t vt,uintptr_t context,uintptr_t parent) {
    nptr(widget,0,vt);nptr(widget,0xE0,context);nptr(widget,0xF0,parent);
    float alpha[2]={1,1};memcpy(widget+0x110,alpha,sizeof(alpha));
}
static void nr_typed(unsigned char *widget,unsigned char *data,unsigned char *record,
                     uint32_t type,unsigned char tag,unsigned char final,uintptr_t value) {
    nptr(widget,0xE8,(uintptr_t)data);data[0x101]=1;nvec(data,0x90,(uintptr_t)record,1);
    nptr(record,0,value);record[0x30]=tag;record[0x3C]=final;nword(record,0x38,(int32_t)type);
}
static void nr_fixture_init(NrBindingFixture *f) {
    nr_stop_change();ZeroMemory(f,sizeof(*f));nr_fixture_model_available=TRUE;
    ZeroMemory(nr_tooltip_vtable,sizeof(nr_tooltip_vtable));nptr(nr_tooltip_vtable,0x10,nr_fixture_base+0xE75C20u);
    nptr(nr_audio_vtable,0,nr_fixture_base+0x339E100u);nptr(nr_audio_vtable,8,nr_fixture_base+0x339E0D0u);
    nptr(nr_audio_vtable,16,nr_fixture_base+0x339E130u);nptr(nr_audio_vtable,24,nr_fixture_base+0x6B3090u);
    memcpy(f->audio_name,"ui_button_gamenew_confirm",sizeof(f->audio_name));
    nptr(f->audio_description,0,nr_fixture_base+0x658E930u);nptr(f->audio_description,8,(uintptr_t)f->audio_name);
    nword(f->audio_description,16,25);nword(f->audio_description,20,(int32_t)0x8000001Au);
    memcpy(f->audio_other,f->audio_description,sizeof(f->audio_description));
    uintptr_t c=(uintptr_t)f->foreign,v=(uintptr_t)f->view,l=(uintptr_t)f->layer,r=(uintptr_t)f->root;
    nr_node(f->view,nr_fixture_base+UBER_WIDGET_VTABLE_RVA,c,l);nword(f->view,0xD8,0x6020);
    nr_node(f->layer,nr_fixture_base+WIDGET_VTABLE_RVA,c,r);nr_node(f->root,nr_fixture_base+WIDGET_VTABLE_RVA,c,0);
    f->root_child=l;f->layer_child=v;nvec(f->root,0xF8,(uintptr_t)&f->root_child,1);nvec(f->layer,0xF8,(uintptr_t)&f->layer_child,1);
    f->layout.view=v;f->layout.context=c;f->layout.root=r;f->layout.layer=l;
    f->model.address=(uintptr_t)f->foreign;f->model.view=v;f->model.manager=(uintptr_t)f->root;
    f->model.type=414;f->model.scenario_type=412;f->model.current=1;f->model.transition=9;
    nr_typed(f->view,f->data[16],f->record[16],414,1,1,f->model.address);
    f->model.data=(uintptr_t)f->data[16];f->model.records=(uintptr_t)f->record[16];
    f->model.record=f->model.records;f->model.record_count=1;
    for(unsigned i=0;i<10;++i) {
        BOOL card=i<6;uintptr_t button=(uintptr_t)f->button[i];unsigned kind=card?NR_SELECT:i==6?NR_SKIP:i==7?NR_ANY:i==8?NR_PLAY:NR_BACK;
        uintptr_t parent=card?(uintptr_t)f->container[i]:v;
        nr_node(f->button[i],nr_fixture_base+BUTTON_VTABLE_RVA,c,parent);
        nr_typed(f->button[i],f->data[i],f->record[i],414,0,0,0);
        if(card) {
            nr_node(f->container[i],nr_fixture_base+UBER_WIDGET_VTABLE_RVA,c,v);
            nr_typed(f->container[i],f->data[10+i],f->record[10+i],414,0,0,0);
            nword(f->record[10+i],64+0x38,412);f->record[10+i][64+0x3C]=1;
            nptr(f->record[10+i],64,(uintptr_t)f->scenario[i]);nvec(f->data[10+i],0x90,(uintptr_t)f->record[10+i],2);
            f->container_child[i]=button;nvec(f->container[i],0xF8,(uintptr_t)&f->container_child[i],1);
            f->layout.scenario_container[i]=parent;f->layout.button[i]=button;
            f->layout.outer_button[i]=button;f->view_child[i]=parent;
            f->model.scenario[i].address=(uintptr_t)f->scenario[i];f->model.scenario[i].data=(uintptr_t)f->data[10+i];
            f->model.scenario[i].records=(uintptr_t)f->record[10+i];f->model.scenario[i].record=f->model.scenario[i].records+64;
            f->model.scenario[i].record_count=2;f->model.scenario[i].id=100+i;
        } else f->view_child[i]=button;
        nptr(f->button[i],0xA00,(uintptr_t)f->manager[i]);
        nptr(f->manager[i],0,nr_fixture_base+0x62FA988u);
        nptr(f->manager[i],kind==NR_ANY?0x10:0x88,(uintptr_t)f->mode[i]);
        nptr(f->mode[i],0,nr_fixture_base+0x631D9B8u);nptr(f->mode[i],0x10,button);
        nvec(f->button[i],0xA08,(uintptr_t)f->action[i],1);
        nvec(f->action[i][0],0,(uintptr_t)f->callback_record[i][0],1);nword(f->action[i][0],0xD0,3);
        nptr(f->callback_record[i][0],0x40,(uintptr_t)f->callback[i][0]);
        nptr(f->callback[i][0],0,nr_fixture_base+0x630B4B0u);nptr(f->callback[i][0],8,button);
        nptr(f->callback[i][0],0x10,(uintptr_t)f->expression[i][0]);nword(f->expression[i][0],0x38,3);
        unsigned wrapper=kind==NR_BACK?0xF0B240u:kind==NR_SKIP?0xF0B320u:kind==NR_ANY?0xF0B280u:kind==NR_PLAY?0xF0B2C0u:0xF0B0C0u;
        nptr(f->expression[i][0],0x40,nr_fixture_base+wrapper);
        nword(f->expression[i][0],0x58,kind==NR_SKIP?-1:414);
        if(kind==NR_SKIP) nword(f->expression[i][0],0x64,-1);
        else {
            unsigned count=card || kind==NR_PLAY?2u:1u;nword(f->expression[i][0],0x64,(int32_t)count-1);
            nvec(f->expression[i][0],0xB8,(uintptr_t)f->dependency[i][0],(int)count);
            nword(f->dependency[i][0],0,card?412:414);if(count==2) nword(f->dependency[i][0],8,414);
            if(count==2) {
                nvec(f->expression[i][0],0,(uintptr_t)f->nested[i][0],1);
                nword(f->nested[i][0],0x20,2);nptr(f->nested[i][0],0x28,nr_fixture_base+0xF12AF0u);
                nword(f->nested[i][0],0x40,card?412:414);f->nested[i][0][0x44]=1;
                if(kind==NR_PLAY) {
                    nvec(f->nested[i][0],0,(uintptr_t)f->argument[i],1);
                    nword(f->argument[i],4,2);nptr(f->argument[i],8,nr_fixture_base+0xF0B000u);
                }
            }
        }
        if(kind==NR_ANY) nword(f->action[i][0],0xB8,1);
        if(kind==NR_ANY || kind==NR_PLAY) nptr(f->action[i][0],0xC0,(uintptr_t)f->audio_description);
    }
    nvec(f->view,0xF8,(uintptr_t)f->view_child,10);
    f->layout.skip=(uintptr_t)f->button[6];f->layout.any=(uintptr_t)f->button[7];
    f->layout.play=(uintptr_t)f->button[8];f->layout.back=(uintptr_t)f->button[9];
    f->model.selected=f->model.scenario[0].address;f->model.selected_id=100;f->model.selected_index=0;
    nr_fresh_model=f->model;
}
/* Both real visual variants use the same strict five-edge inner path. This
 * fixture supplies a complete Select/Warp list on the chosen physical target,
 * while the original outer action remains a separate widget's event. */
static void nr_fixture_inner(NrBindingFixture *f,unsigned i,BOOL selected) {
    uintptr_t c=f->layout.context,outer=(uintptr_t)f->button[i];
    if(selected) {
        f->model.selected=f->model.scenario[i].address;f->model.selected_id=f->model.scenario[i].id;
        f->model.selected_index=(int)i;
    } else {f->model.selected=0;f->model.selected_id=0;f->model.selected_index=-1;}
    unsigned variant=selected?1u:0u;uintptr_t button=(uintptr_t)f->inner_button[i][variant];
    for(unsigned j=0;j<6;++j)
        nr_node(f->inner_path[i][j],nr_fixture_base+(j==1?0x630FE00u:UBER_WIDGET_VTABLE_RVA),c,0);
    for(unsigned j=0;j<7;++j) nr_node(f->inner_dummy[i][j],nr_fixture_base+UBER_WIDGET_VTABLE_RVA,c,0);
    uintptr_t a=(uintptr_t)f->inner_path[i][0],b=(uintptr_t)f->inner_path[i][1];
    nptr(f->inner_path[i][0],0xF0,outer);nptr(f->inner_path[i][1],0xF0,a);
    f->outer_children[i][0]=(uintptr_t)f->inner_dummy[i][0];f->outer_children[i][1]=a;
    nptr(f->inner_dummy[i][0],0xF0,outer);nvec(f->button[i],0xF8,(uintptr_t)f->outer_children[i],2);
    f->path_children[i][0][0]=b;nvec(f->inner_path[i][0],0xF8,(uintptr_t)f->path_children[i][0],1);
    f->path_children[i][1][2]=(uintptr_t)f->inner_dummy[i][1];
    f->path_children[i][1][3]=(uintptr_t)f->inner_dummy[i][2];
    nptr(f->inner_dummy[i][1],0xF0,b);nptr(f->inner_dummy[i][2],0xF0,b);
    for(unsigned v=0;v<2;++v) {
        unsigned ci=2+v*2,di=ci+1;uintptr_t branch=(uintptr_t)f->inner_path[i][ci],card=(uintptr_t)f->inner_path[i][di];
        uintptr_t inner=(uintptr_t)f->inner_button[i][v];
        f->path_children[i][1][v]=branch;nptr(f->inner_path[i][ci],0xF0,b);
        nword(f->inner_path[i][ci],0xD8,v==variant?0x4020:0x4038);
        f->path_children[i][ci][0]=card;f->path_children[i][ci][1]=(uintptr_t)f->inner_dummy[i][3+v];
        nptr(f->inner_path[i][di],0xF0,branch);nptr(f->inner_dummy[i][3+v],0xF0,branch);
        nvec(f->inner_path[i][ci],0xF8,(uintptr_t)f->path_children[i][ci],2);
        f->path_children[i][di][0]=(uintptr_t)f->inner_dummy[i][5+v];f->path_children[i][di][1]=inner;
        nptr(f->inner_dummy[i][5+v],0xF0,card);nvec(f->inner_path[i][di],0xF8,(uintptr_t)f->path_children[i][di],2);
        nr_node(f->inner_button[i][v],nr_fixture_base+BUTTON_VTABLE_RVA,c,card);
        nword(f->inner_button[i][v],0xD8,v==variant?0x2000:0x2008);
        f->layout.inner_branch[i][v]=branch;f->layout.inner_button[i][v]=inner;
    }
    nvec(f->inner_path[i][1],0xF8,(uintptr_t)f->path_children[i][1],4);
    nr_typed(f->button[i],f->outer_data[i],f->outer_record[i],414,0,0,0);
    nr_typed(f->inner_button[i][variant],f->data[i],f->record[i],414,0,0,0);
    nword(f->record[i],64+0x38,412);
    nword(f->record[i],128+0x38,38);f->record[i][128+0x30]=1;nptr(f->record[i],128,button);
    nvec(f->data[i],0x90,(uintptr_t)f->record[i],3);
    nptr(f->inner_button[i][variant],0xA00,(uintptr_t)f->manager[i]);nptr(f->mode[i],0x10,button);
    nvec(f->inner_button[i][variant],0xA08,(uintptr_t)f->action[i],2);
    nptr(f->callback[i][0],8,button);
    nvec(f->action[i][1],0,(uintptr_t)f->callback_record[i][1],1);
    nword(f->action[i][1],0xD0,255);nword(f->action[i][1],0xB4,1);
    nptr(f->callback_record[i][1],0x40,(uintptr_t)f->callback[i][1]);
    nptr(f->callback[i][1],0,nr_fixture_base+0x630B4B0u);nptr(f->callback[i][1],8,button);
    nptr(f->callback[i][1],0x10,(uintptr_t)f->expression[i][1]);
    nword(f->expression[i][1],0x38,3);nptr(f->expression[i][1],0x40,nr_fixture_base+0xE2C460u);
    nword(f->expression[i][1],0x58,38);nvec(f->expression[i][1],0xB8,(uintptr_t)f->dependency[i][1],1);
    nword(f->dependency[i][1],0,38);
    f->layout.button[i]=button;nr_fresh_model=f->model;
}
#define NREJECT(f,k,i) do {CHECK(!nr_button_binding(&(f)->layout,&(f)->model,(k),(i)));nr_fixture_init(f); \
    if((k)==NR_SELECT) nr_fixture_inner(f,(i),TRUE);} while(0)
#define NRINNERREJECT(f) do {CHECK(!nr_button_binding(&(f)->layout,&(f)->model,NR_SELECT,0)); \
    nr_fixture_init(f);nr_fixture_inner(f,0,TRUE);} while(0)
static void nr_plain_checks(NrBindingFixture *f) {
    StBindingNode node;NrPlainBinding plain;
    CHECK(st_binding_node((uintptr_t)f->container[0],(uintptr_t)f->button[0],414,&node));
    CHECK(nr_binding_plain(&node,412,&plain));
    CHECK(plain.tag==0 && plain.supplied==1 && plain.value==f->model.scenario[0].address &&
        plain.record==f->model.scenario[0].record);
    nptr(f->record[10],64+0x28,UINTPTR_MAX);CHECK(nr_binding_plain(&node,412,&plain));nr_fixture_init(f);
    CHECK(st_binding_node((uintptr_t)f->button[0],0,414,&node));
    CHECK(nr_binding_plain(&node,412,&plain) && !plain.record);
    nword(f->record[0],64+0x38,412);nvec(f->data[0],0x90,(uintptr_t)f->record[0],2);
    CHECK(st_binding_node((uintptr_t)f->button[0],0,414,&node));
    CHECK(nr_binding_plain(&node,412,&plain) && plain.record && !plain.supplied && !plain.value);
    f->record[0][64+0x3C]=1;CHECK(!nr_binding_plain(&node,412,&plain));nr_fixture_init(f);
    CHECK(st_binding_node((uintptr_t)f->container[0],0,414,&node));
    f->record[10][64+0x30]=1;CHECK(!nr_binding_plain(&node,412,&plain));nr_fixture_init(f);
    CHECK(st_binding_node((uintptr_t)f->container[0],0,414,&node));
    f->record[10][64+0x3C]=2;CHECK(!nr_binding_plain(&node,412,&plain));nr_fixture_init(f);
    CHECK(st_binding_node((uintptr_t)f->container[0],0,414,&node));
    nptr(f->record[10],64,0);CHECK(!nr_binding_plain(&node,412,&plain));nr_fixture_init(f);
    nword(f->record[10],128+0x38,412);nvec(f->data[10],0x90,(uintptr_t)f->record[10],3);
    CHECK(st_binding_node((uintptr_t)f->container[0],0,414,&node));
    CHECK(!nr_binding_plain(&node,412,&plain));nr_fixture_init(f);
    CHECK(!nr_binding_plain(NULL,412,&plain));CHECK(!nr_binding_plain(&node,0,&plain));
    CHECK(!nr_binding_plain(&node,412,NULL));
}
static void nr_simple_checks(NrBindingFixture *f) {
    NrButtonBinding b;CHECK(nr_button_binding_sample(&f->layout,&f->model,NR_BACK,0,&b));
    CHECK(b.action_count==1 && b.resolved && b.view_depth && b.target==f->model.address);
    CHECK(nr_button_binding(&f->layout,&f->model,NR_SKIP,0));
    CHECK(!nr_button_binding(&f->layout,&f->model,NR_TITLE,0));CHECK(!nr_button_binding(&f->layout,&f->model,NR_BACK,1));
    CHECK(!nr_button_binding(&f->layout,&f->model,NR_SELECT,NR_SCENARIO_COUNT));
    CHECK(!nr_button_binding_sample(&f->layout,&f->model,NR_BACK,0,NULL));
    CHECK(!nr_button_binding_sample(NULL,&f->model,NR_BACK,0,&b));
    nword(f->expression[9][0],0x38,4);NREJECT(f,NR_BACK,0);
    nptr(f->expression[9][0],0x40,nr_fixture_base+0xF0B280u);NREJECT(f,NR_BACK,0);
    nword(f->expression[9][0],0x58,413);NREJECT(f,NR_BACK,0);
    nword(f->expression[9][0],0x64,-1);NREJECT(f,NR_BACK,0);
    nword(f->expression[9][0],0x34,1);NREJECT(f,NR_BACK,0);
    f->expression[9][0][0x5C]=1;NREJECT(f,NR_BACK,0);
    nword(f->dependency[9][0],0,413);NREJECT(f,NR_BACK,0);
    nvec(f->expression[9][0],0,(uintptr_t)f->nested[9][0],1);NREJECT(f,NR_BACK,0);
    nvec(f->expression[9][0],0x18,(uintptr_t)f->nested[9][0],1);NREJECT(f,NR_BACK,0);
    nvec(f->expression[9][0],0xA0,(uintptr_t)f->nested[9][0],1);NREJECT(f,NR_BACK,0);
    nptr(f->callback[9][0],8,(uintptr_t)f->button[8]);NREJECT(f,NR_BACK,0);
    nptr(f->callback[9][0],0,nr_fixture_base+0x657D1B0u);NREJECT(f,NR_BACK,0);
    nptr(nr_tooltip_vtable,0x10,nr_fixture_base+0x329F550u);NREJECT(f,NR_BACK,0);
    nvec(f->action[9][0],0,(uintptr_t)f->callback_record[9],2);NREJECT(f,NR_BACK,0);
    nvec(f->button[9],0xA08,(uintptr_t)f->action[9],2);NREJECT(f,NR_BACK,0);
    nvec(f->button[9],0x310,(uintptr_t)f->callback_record[9],1);NREJECT(f,NR_BACK,0);
    f->action[9][0][0x268]=1;NREJECT(f,NR_BACK,0);
    nword(f->action[9][0],0xB8,1);NREJECT(f,NR_BACK,0);
    nptr(f->action[9][0],0xC0,(uintptr_t)f->foreign);NREJECT(f,NR_BACK,0);
    nptr(f->action[9][0],0xC8,(uintptr_t)f->foreign);NREJECT(f,NR_BACK,0);
    nvec(f->action[9][0],0x20,(uintptr_t)&f->root_child,1);NREJECT(f,NR_BACK,0);
    nptr(f->manager[9],0x10,(uintptr_t)f->mode[8]);NREJECT(f,NR_BACK,0);
    nptr(f->mode[9],0x10,(uintptr_t)f->button[8]);NREJECT(f,NR_BACK,0);
    nword(f->mode[9],0x18,1);NREJECT(f,NR_BACK,0);
    nptr(f->manager[9],0x130,(uintptr_t)f->foreign);NREJECT(f,NR_BACK,0);
    nptr(f->manager[9],0x170,(uintptr_t)f->foreign);NREJECT(f,NR_BACK,0);
    nword(f->view,0xD8,0x6038);NREJECT(f,NR_BACK,0);
    nword(f->button[9],0xD8,16);NREJECT(f,NR_BACK,0);
    nptr(f->button[9],0xE0,(uintptr_t)f->root);NREJECT(f,NR_BACK,0);
    nptr(f->data[9],0xF8,(uintptr_t)f->foreign);NREJECT(f,NR_BACK,0);
    f->data[9][0x101]=0;NREJECT(f,NR_BACK,0);
    /* A nearest supplied alias to the same model is legitimate. A different
     * supplied pointer must shadow it and refuse resolution to the view. */
    nptr(f->record[9],0,f->model.address);f->record[9][0x30]=1;f->record[9][0x3C]=1;
    CHECK(nr_button_binding(&f->layout,&f->model,NR_BACK,0));
    nptr(f->record[9],0,(uintptr_t)f->scenario[0]);NREJECT(f,NR_BACK,0);
    nptr(f->record[16],0,(uintptr_t)f->scenario[0]);NREJECT(f,NR_BACK,0);
    f->view_child[9]=f->view_child[8];NREJECT(f,NR_BACK,0);
    f->view_child[8]=f->view_child[9];NREJECT(f,NR_BACK,0);
    nptr(f->root,0xF0,(uintptr_t)f->view);NREJECT(f,NR_BACK,0);
    ++nr_fresh_model.type;NREJECT(f,NR_BACK,0);
    nr_fixture_model_available=FALSE;NREJECT(f,NR_BACK,0);
    /* D0 is a cached bitfield, not the native enabled predicate. */
    nword(f->action[9][0],0xD0,255);CHECK(nr_button_binding(&f->layout,&f->model,NR_BACK,0));nr_fixture_init(f);
    NrButtonBinding before,after;
    CHECK(nr_button_binding_sample(&f->layout,&f->model,NR_BACK,0,&before));
    nword(f->action[9][0],0xD0,0x7F080003);
    CHECK(nr_button_binding_sample(&f->layout,&f->model,NR_BACK,0,&after));
    CHECK(before.action[0].enabled==3 && after.action[0].enabled==3 && !memcmp(&before,&after,sizeof(before)));
    CHECK(nr_button_binding(&f->layout,&f->model,NR_BACK,0));nr_fixture_init(f);
    nptr(f->record[9],0x28,UINTPTR_MAX);nptr(f->record[16],0x28,UINTPTR_MAX);
    CHECK(nr_button_binding(&f->layout,&f->model,NR_BACK,0));nr_fixture_init(f);
    uintptr_t replacement=(uintptr_t)f->callback[8][0];
    nr_mutate_on_read((uintptr_t)f->callback_record[9][0]+0x40,&replacement,8,1);NREJECT(f,NR_BACK,0);
    unsigned char state=1;nr_mutate_on_read((uintptr_t)f->action[9][0]+0xD0,&state,1,1);NREJECT(f,NR_BACK,0);
}
static void nr_nested_checks(NrBindingFixture *f) {
    NrExpressionBinding expression;uint32_t select_deps[2]={412,414},play_deps[2]={414,414};
    for(unsigned i=0;i<6;++i) {
        /* A correct outer Select graph is deliberately not an activation
         * target after the native picker proved it occluded by its inner. */
        CHECK(!nr_button_binding(&f->layout,&f->model,NR_SELECT,i));
    }
    CHECK(nr_binding_expression((uintptr_t)f->expression[0][0],0xF0B0C0u,414,select_deps,2,1,&expression));
    CHECK(nr_binding_nested(&expression,NR_SELECT,414,412));
    CHECK(expression.nested_call[0].type==412 && expression.nested_call[0].argument_index==0 &&
        !expression.nested_call[0].args.count);
    CHECK(nr_binding_expression((uintptr_t)f->expression[8][0],0xF0B2C0u,414,play_deps,2,1,&expression));
    CHECK(nr_binding_nested(&expression,NR_PLAY,414,412));
    CHECK(expression.nested_call[0].type==414 && expression.nested_call[0].args.count==1 &&
        expression.nested_call[0].argument[0].type==0 && expression.nested_call[0].argument[0].kind==2 &&
        expression.nested_call[0].argument[0].wrapper==nr_fixture_base+0xF0B000u);
    nr_fixture_inner(f,0,TRUE);
    nword(f->nested[0][0],0x20,3);NREJECT(f,NR_SELECT,0);
    nptr(f->nested[0][0],0x28,nr_fixture_base+0xF0B000u);NREJECT(f,NR_SELECT,0);
    nword(f->nested[0][0],0x40,414);NREJECT(f,NR_SELECT,0);
    f->nested[0][0][0x44]=0;NREJECT(f,NR_SELECT,0);
    nword(f->nested[0][0],0x48,1);NREJECT(f,NR_SELECT,0);
    nword(f->nested[0][0],0x4C,1);NREJECT(f,NR_SELECT,0);
    nword(f->nested[0][0],0x1C,1);NREJECT(f,NR_SELECT,0);
    nvec(f->nested[0][0],0,(uintptr_t)f->argument[0],1);NREJECT(f,NR_SELECT,0);
    nptr(f->record[10],64,(uintptr_t)f->scenario[1]);NREJECT(f,NR_SELECT,0);
    f->record[10][64+0x3C]=0;NREJECT(f,NR_SELECT,0);
    nword(f->record[0],64+0x38,412);f->record[0][64+0x3C]=1;
    nptr(f->record[0],64,(uintptr_t)f->scenario[0]);NREJECT(f,NR_SELECT,0);
    /* Neither truncating the inner pair nor substituting the old outer is
     * permitted, even if its first Select graph would otherwise be valid. */
    nvec(f->inner_button[0][1],0xA08,(uintptr_t)f->action[0],1);NREJECT(f,NR_SELECT,0);
    nword(f->dependency[0][0],0,414);NREJECT(f,NR_SELECT,0);
    nword(f->dependency[0][0],8,412);NREJECT(f,NR_SELECT,0);
    nptr(f->record[10],64+0x28,UINTPTR_MAX);CHECK(nr_button_binding(&f->layout,&f->model,NR_SELECT,0));
    nr_fixture_init(f);nr_fixture_inner(f,0,TRUE);
    /* Nonunique field50 is legitimate; pointer identity distinguishes cards. */
    for(unsigned i=0;i<6;++i) f->model.scenario[i].id=1;
    f->model.selected_id=1;
    nr_fresh_model=f->model;CHECK(nr_button_binding(&f->layout,&f->model,NR_SELECT,0));
    nr_fixture_init(f);nr_fixture_inner(f,0,TRUE);
    uint32_t changed=1;nr_mutate_on_read((uintptr_t)f->nested[0][0]+0x48,&changed,4,1);NREJECT(f,NR_SELECT,0);
}
static void nr_inner_checks(NrBindingFixture *f) {
    NrButtonBinding before,after;
    for(unsigned i=0;i<NR_SCENARIO_COUNT;++i) {
        nr_fixture_init(f);nr_fixture_inner(f,i,TRUE);
        CHECK(nr_button_binding_sample(&f->layout,&f->model,NR_SELECT,i,&before));
        CHECK(before.action_count==2 && before.inner_variant==1 && before.depth==10 &&
            before.node[5].widget==f->layout.outer_button[i] && before.scenario_depth==7 &&
            before.action[0].expression.wrapper==nr_fixture_base+0xF0B0C0u &&
            before.action[1].expression.wrapper==nr_fixture_base+0xE2C460u &&
            before.action[1].codes[0]==1 && before.widget[0].tag==1 && !before.widget[0].supplied &&
            before.widget[0].value==f->layout.inner_button[i][1]);
        CHECK(nr_button_binding(&f->layout,&f->model,NR_SELECT,i));
    }
    nr_fixture_init(f);nr_fixture_inner(f,0,FALSE);
    CHECK(nr_button_binding_sample(&f->layout,&f->model,NR_SELECT,0,&before) && before.inner_variant==0);
    CHECK(before.button==f->layout.inner_button[0][0]);
    nr_fixture_init(f);nr_fixture_inner(f,0,TRUE);
    /* Neither the other visual variant nor an outer's callback can replace
     * the actual active target chosen for this same fresh Scenario model. */
    f->layout.button[0]=f->layout.inner_button[0][0];NRINNERREJECT(f);
    f->layout.outer_button[0]=(uintptr_t)f->button[1];NRINNERREJECT(f);
    f->layout.inner_branch[0][1]=f->layout.inner_branch[0][0];NRINNERREJECT(f);
    nword(f->inner_button[0][1],0xD8,0x2008);NRINNERREJECT(f);
    nword(f->inner_path[0][4],0xD8,0x4038);NRINNERREJECT(f);
    f->model.selected=0;f->model.selected_index=-1;f->model.selected_id=0;nr_fresh_model=f->model;NRINNERREJECT(f);
    nvec(f->inner_button[0][1],0xF8,(uintptr_t)f->path_children[0][5],1);NRINNERREJECT(f);
    nvec(f->inner_button[0][1],0xA08,(uintptr_t)f->action[0],1);NRINNERREJECT(f);
    nvec(f->inner_button[0][1],0xA08,(uintptr_t)f->action[0],3);NRINNERREJECT(f);
    nptr(f->callback[0][1],8,f->layout.outer_button[0]);NRINNERREJECT(f);
    nptr(f->callback[0][0],8,f->layout.outer_button[0]);NRINNERREJECT(f);
    nptr(f->expression[0][1],0x40,nr_fixture_base+0xF0B0C0u);NRINNERREJECT(f);
    nptr(f->expression[0][0],0x40,nr_fixture_base+0xE2C460u);NRINNERREJECT(f);
    nword(f->action[0][1],0xB4,0);NRINNERREJECT(f);
    nword(f->action[0][1],0xB8,1);NRINNERREJECT(f);
    nword(f->action[0][1],0xBC,1);NRINNERREJECT(f);
    nptr(f->action[0][1],0xC0,(uintptr_t)f->audio_description);NRINNERREJECT(f);
    nptr(f->action[0][1],0xC8,(uintptr_t)f->foreign);NRINNERREJECT(f);
    nvec(f->action[0][1],0,(uintptr_t)f->callback_record[0],2);NRINNERREJECT(f);
    nvec(f->action[0][1],0x20,(uintptr_t)&f->root_child,1);NRINNERREJECT(f);
    nvec(f->inner_button[0][1],0x310,(uintptr_t)f->callback_record[0][1],1);NRINNERREJECT(f);
    nword(f->expression[0][1],0x58,414);NRINNERREJECT(f);
    nword(f->expression[0][1],0x64,-1);NRINNERREJECT(f);
    nword(f->dependency[0][1],0,414);NRINNERREJECT(f);
    nvec(f->expression[0][1],0,(uintptr_t)f->nested[0][1],1);NRINNERREJECT(f);
    nvec(f->expression[0][1],0x18,(uintptr_t)f->argument[0],1);NRINNERREJECT(f);
    nvec(f->expression[0][1],0xA0,(uintptr_t)f->argument[0],1);NRINNERREJECT(f);
    /* Direct-self is the sole allowed own Widget context; supplied ancestors
     * would replace it in the engine's parent-dependency resolver. */
    nptr(f->record[0],128,(uintptr_t)f->button[0]);NRINNERREJECT(f);
    f->record[0][128+0x30]=0;NRINNERREJECT(f);
    f->record[0][128+0x30]=2;NRINNERREJECT(f);
    f->record[0][128+0x3C]=1;NRINNERREJECT(f);
    nword(f->record[0],128+0x38,39);NRINNERREJECT(f);
    nword(f->record[0],64+0x38,38);NRINNERREJECT(f);
    /* A nonfinal ancestor's own Widget remains ignored by3142B40 and cannot
     * override the initial inner context; supplying it changes that contract. */
    nword(f->outer_record[0],0x38,38);f->outer_record[0][0x30]=1;
    nptr(f->outer_record[0],0,f->layout.outer_button[0]);
    CHECK(nr_button_binding(&f->layout,&f->model,NR_SELECT,0));
    nr_fixture_init(f);nr_fixture_inner(f,0,TRUE);
    nword(f->outer_record[0],0x38,38);f->outer_record[0][0x30]=1;
    f->outer_record[0][0x3C]=1;nptr(f->outer_record[0],0,f->layout.outer_button[0]);NRINNERREJECT(f);
    nword(f->record[10],128+0x38,38);f->record[10][128+0x30]=1;f->record[10][128+0x3C]=1;
    nptr(f->record[10],128,(uintptr_t)f->container[0]);nvec(f->data[10],0x90,(uintptr_t)f->record[10],3);
    f->model.scenario[0].record_count=3;nr_fresh_model=f->model;NRINNERREJECT(f);
    nptr(f->record[10],64,(uintptr_t)f->scenario[1]);NRINNERREJECT(f);
    f->path_children[0][1][1]=f->path_children[0][1][0];NRINNERREJECT(f);
    f->path_children[0][5][0]=f->path_children[0][5][1];NRINNERREJECT(f);
    nptr(f->inner_path[0][1],0,nr_fixture_base+UBER_WIDGET_VTABLE_RVA);NRINNERREJECT(f);
    /* Active union fields are sampled twice; inactive getter storage and D0
     * padding must not enter the stamp or trigger the synthetic mutation. */
    CHECK(nr_button_binding_sample(&f->layout,&f->model,NR_SELECT,0,&before));
    nptr(f->record[0],128+0x28,UINTPTR_MAX);nword(f->action[0][1],0xD0,0x7F0800FF);
    CHECK(nr_button_binding_sample(&f->layout,&f->model,NR_SELECT,0,&after));
    CHECK(!memcmp(&before,&after,sizeof(before)));
    uintptr_t replacement=(uintptr_t)f->button[0];
    nr_mutate_on_read((uintptr_t)f->record[0]+128+0x28,&replacement,8,1);
    CHECK(nr_button_binding(&f->layout,&f->model,NR_SELECT,0) && nr_change_reads==0);
    nr_stop_change();
    nr_mutate_on_read((uintptr_t)f->record[0]+128,&replacement,8,1);NRINNERREJECT(f);
    replacement=(uintptr_t)f->callback[0][0];
    nr_mutate_on_read((uintptr_t)f->callback_record[0][1]+0x40,&replacement,8,1);NRINNERREJECT(f);
    unsigned char changed=3;nr_mutate_on_read((uintptr_t)f->action[0][1]+0xD0,&changed,1,1);NRINNERREJECT(f);
    nr_fixture_init(f);
}
static void nr_audio_route_checks(NrBindingFixture *f) {
    NrAudioBinding audio;NrButtonBinding binding;
    CHECK(nr_binding_audio((uintptr_t)f->audio_description,&audio));
    CHECK(audio.address==(uintptr_t)f->audio_description && audio.vtable==nr_fixture_base+0x658E930u &&
        audio.function[0]==nr_fixture_base+0x339E100u && audio.function[3]==nr_fixture_base+0x6B3090u);
    CHECK(!nr_binding_audio(0,&audio) && !audio.address);
    CHECK(!nr_binding_audio((uintptr_t)f->audio_description,NULL));
    CHECK(nr_button_binding(&f->layout,&f->model,NR_PLAY,0));
    CHECK(nr_button_binding_sample(&f->layout,&f->model,NR_PLAY,0,&binding));
    CHECK(binding.action[0].audio.address==(uintptr_t)f->audio_description && binding.scenario==f->model.selected &&
        binding.action[0].expression.nested_call[0].argument[0].wrapper==nr_fixture_base+0xF0B000u);
    CHECK(nr_button_binding(&f->layout,&f->model,NR_ANY,0));
    CHECK(nr_button_binding_sample(&f->layout,&f->model,NR_ANY,0,&binding));
    CHECK(binding.confirm==(uintptr_t)f->mode[7] && !binding.single && binding.action[0].codes[1]==1 &&
        binding.action[0].audio.address==(uintptr_t)f->audio_description);
    nptr(f->action[8][0],0xC0,0);NREJECT(f,NR_PLAY,0);
    nptr(f->action[7][0],0xC0,0);NREJECT(f,NR_ANY,0);
    nptr(f->audio_description,0,nr_fixture_base+0x658E938u);NREJECT(f,NR_PLAY,0);
    for(unsigned i=0;i<4;++i) {nptr(nr_audio_vtable,i*8u,nr_fixture_base+0x6B3098u);NREJECT(f,NR_ANY,0);}
    /* The GUI's declared spelling is not the measured native payload.
     * Same length and same audio vtable do not authorize a wrong case. */
    memcpy(f->audio_name,"UI_button_gameNew_confirm",sizeof(f->audio_name));NREJECT(f,NR_PLAY,0);
    memcpy(f->audio_name,"UI_button_gameNew_confirm",sizeof(f->audio_name));NREJECT(f,NR_ANY,0);
    f->audio_name[0]='U';NREJECT(f,NR_PLAY,0);
    f->audio_name[10]='\0';NREJECT(f,NR_ANY,0);
    f->audio_name[25]='x';NREJECT(f,NR_PLAY,0);
    nword(f->audio_description,16,24);NREJECT(f,NR_ANY,0);
    nword(f->audio_description,20,(int32_t)0x80000019u);NREJECT(f,NR_PLAY,0);
    nptr(f->audio_description,8,0);NREJECT(f,NR_ANY,0);
    ZeroMemory(f->audio_description+8,16);NREJECT(f,NR_PLAY,0);
    /* An otherwise valid audio command is not authorized on unrelated roles. */
    nptr(f->action[9][0],0xC0,(uintptr_t)f->audio_description);NREJECT(f,NR_BACK,0);
    nptr(f->action[6][0],0xC0,(uintptr_t)f->audio_description);NREJECT(f,NR_SKIP,0);
    nptr(f->action[0][0],0xC0,(uintptr_t)f->audio_description);NREJECT(f,NR_SELECT,0);
    nptr(f->action[7][0],0xC8,(uintptr_t)f->foreign);NREJECT(f,NR_ANY,0);
    nptr(f->manager[7],0x88,(uintptr_t)f->mode[7]);NREJECT(f,NR_ANY,0);
    nptr(f->mode[7],0x10,(uintptr_t)f->button[8]);NREJECT(f,NR_ANY,0);
    nword(f->mode[7],0x18,1);NREJECT(f,NR_ANY,0);
    nptr(f->manager[7],0x10,0);NREJECT(f,NR_ANY,0);
    f->model.selected=0;nr_fresh_model=f->model;NREJECT(f,NR_PLAY,0);
    nword(f->argument[8],0,414);NREJECT(f,NR_PLAY,0);
    nword(f->argument[8],4,3);NREJECT(f,NR_PLAY,0);
    nptr(f->argument[8],8,nr_fixture_base+0xF0B0C0u);NREJECT(f,NR_PLAY,0);
    nword(f->nested[8][0],0x40,412);NREJECT(f,NR_PLAY,0);
    nvec(f->nested[8][0],0,(uintptr_t)f->argument[8],0);NREJECT(f,NR_PLAY,0);
    /* Header/payload races must not authorize a changed public event. */
    unsigned char header[16];memcpy(header,f->audio_description+8,16);header[8]=24;
    nr_mutate_on_read((uintptr_t)f->audio_description+8,header,16,1);NREJECT(f,NR_PLAY,0);
    unsigned char name[26];memcpy(name,f->audio_name,sizeof(name));name[0]='U';
    nr_mutate_on_read((uintptr_t)f->audio_name,name,sizeof(name),1);NREJECT(f,NR_ANY,0);
    uintptr_t replacement=(uintptr_t)f->audio_other;
    nr_mutate_on_read((uintptr_t)f->action[8][0]+0xC0,&replacement,8,1);NREJECT(f,NR_PLAY,0);
    /* Change the factory method between its first and second sample. */
    replacement=nr_fixture_base+0x339E0D8u;
    nr_mutate_on_read(nr_fixture_base+0x658E930u+8,&replacement,8,1);NREJECT(f,NR_PLAY,0);
}
int main(void) {
    NrBindingFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    nr_fixture_init(f);nr_plain_checks(f);nr_simple_checks(f);nr_nested_checks(f);nr_inner_checks(f);nr_audio_route_checks(f);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("new_game_recommended_binding_selftest: %u checks PASS\n",nr_checks);return 0;
}
