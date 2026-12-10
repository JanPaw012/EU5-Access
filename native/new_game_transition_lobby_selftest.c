/* Synthetic lobby proof, including the measured >256-child layer. No EU5,
 * callbacks, native getters, campaign, hooks, NVDA or private model payloads. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t ngl_fixture_base=0x10000000u,ngl_app,ngl_idler,ngl_private_record;
static uint32_t ngl_type=1297,ngl_game_type=375;
static unsigned char ngl_app_vtable[0x148],ngl_roots[256],ngl_change_value[256];
static uintptr_t ngl_change_address,ngl_change_memory,ngl_fail_address;
static SIZE_T ngl_change_size;
static unsigned ngl_change_reads,ngl_change_after,ngl_private_reads;
static BOOL ngl_fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address,start=ngl_fixture_base+0x62914B0u;BOOL ok=FALSE;
    if(ngl_private_record && at>=ngl_private_record && at<ngl_private_record+64u &&
       !(at==ngl_private_record+0x38u && size==4)) ++ngl_private_reads;
    if(at==ngl_fail_address) {if(got) *got=0;return FALSE;}
    if(at==ngl_fixture_base+0x8382498u && size==8) {memcpy(out,&ngl_app,8);ok=TRUE;}
    else if(at==ngl_fixture_base+0x83823E0u && size==8) {memcpy(out,&ngl_idler,8);ok=TRUE;}
    else if(at==ngl_fixture_base+0x8432B6Cu && size==4) {memcpy(out,&ngl_type,4);ok=TRUE;}
    else if(at==ngl_fixture_base+0x8416A04u && size==4) {memcpy(out,&ngl_game_type,4);ok=TRUE;}
    else if(at==ngl_fixture_base+0x75DE0A8u && size==sizeof(ngl_roots)) {memcpy(out,ngl_roots,size);ok=TRUE;}
    else if(at>=start && at-start<=sizeof(ngl_app_vtable) && size<=sizeof(ngl_app_vtable)-(at-start)) {
        memcpy(out,ngl_app_vtable+(at-start),size);ok=TRUE;
    }
    if(ok) {if(got) *got=size;} else ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && at==ngl_change_address && size==ngl_change_size && ++ngl_change_reads==ngl_change_after)
        memcpy((void *)ngl_change_memory,ngl_change_value,ngl_change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)ngl_fixture_base)
#define ReadProcessMemory ngl_fixture_read
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#include "new_game_transition_model.inc"
#include "new_game_transition_lobby.inc"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned ngl_checks;
#define CHECK(x) do {++ngl_checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
typedef struct NglFixture {
    _Alignas(8) unsigned char app[0xB0],stage[8],idler[0x18],logic[8],gfx[0x78],handler[0x48],model[0x68];
    _Alignas(8) unsigned char owner[0x210],layer[0x210],root[0x210],tool[0x210],context[0x2D0];
    _Alignas(8) unsigned char spare[273][0x210],data[0xA0],record[128];
    uintptr_t layer_children[512],root_children[3],modal_entries[2];
} NglFixture;
static void ngl_ptr(unsigned char *p,unsigned at,uintptr_t value) {memcpy(p+at,&value,8);}
static void ngl_word(unsigned char *p,unsigned at,uint32_t value) {memcpy(p+at,&value,4);}
static BOOL ngl_zero(const void *p,SIZE_T size) {
    const unsigned char *bytes=p;for(SIZE_T i=0;i<size;++i) if(bytes[i]) return FALSE;return TRUE;
}
static void ngl_stop_change(void) {
    ngl_change_address=ngl_change_memory=ngl_fail_address=0;ngl_change_size=0;ngl_change_reads=ngl_change_after=0;
    SecureZeroMemory(ngl_change_value,sizeof(ngl_change_value));
}
static void ngl_change(uintptr_t at,uintptr_t memory,const void *value,SIZE_T size,unsigned after) {
    ngl_change_address=at;ngl_change_memory=memory;ngl_change_size=size;ngl_change_reads=0;ngl_change_after=after;
    memcpy(ngl_change_value,value,size);
}
static void ngl_node(unsigned char *node,unsigned vt,const char *name,uintptr_t parent,uintptr_t context,uint32_t flags) {
    ngl_ptr(node,0,ngl_fixture_base+vt);ngl_ptr(node,0xF0,parent);ngl_ptr(node,0xE0,context);ngl_word(node,0xD8,flags);
    ngl_word(node,0x110,0x3F800000u);ngl_word(node,0x114,0x3F800000u);
    if(name) strcpy((char *)node+0x198,name);
}
static void ngl_init(NglFixture *f) {
    ngl_stop_change();ZeroMemory(f,sizeof(*f));ZeroMemory(ngl_roots,sizeof(ngl_roots));ZeroMemory(ngl_app_vtable,sizeof(ngl_app_vtable));
    ngl_type=1297;ngl_private_reads=0;ngl_private_record=(uintptr_t)f->record+64u;
    ngl_app=(uintptr_t)f->app;ngl_idler=(uintptr_t)f->idler;
    ngl_ptr(f->app,0,ngl_fixture_base+0x62914B0u);ngl_ptr(f->app,0xA8,(uintptr_t)f->stage);
    ngl_ptr(ngl_app_vtable,0x80,ngl_fixture_base+0x2C41FC0u);ngl_ptr(ngl_app_vtable,0x140,ngl_fixture_base+0x6D5810u);
    ngl_ptr(f->stage,0,ngl_fixture_base+0x6298CE8u);ngl_ptr(f->idler,0,ngl_fixture_base+0x62DBCF0u);
    ngl_ptr(f->idler,8,(uintptr_t)f->logic);ngl_ptr(f->idler,0x10,(uintptr_t)f->gfx);
    ngl_ptr(f->logic,0,ngl_fixture_base+0x669D440u);ngl_ptr(f->gfx,0,ngl_fixture_base+0x62DEFB8u);
    ngl_ptr(f->gfx,0x70,(uintptr_t)f->handler+0x40u);
    ngl_ptr(f->handler,0,ngl_fixture_base+0x62D21D8u);ngl_ptr(f->handler,0x40,ngl_fixture_base+0x62EB0D0u);
    ngl_word(f->handler,8,1);ngl_ptr(f->handler,0x10,(uintptr_t)f->model);
    ngl_ptr(f->model,0,ngl_fixture_base+0x647BAA0u);ngl_ptr(f->model,0x10,ngl_fixture_base+0x647C570u);
    ngl_ptr(f->model,0x28,(uintptr_t)f->owner);fixture_pdx(f->model+0x40,"lobbyview");ngl_ptr(f->model,0x60,(uintptr_t)f->handler);
    uintptr_t context=(uintptr_t)f->context,root=(uintptr_t)f->root,layer=(uintptr_t)f->layer;
    ngl_node(f->owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",layer,context,0x6020u);
    ngl_node(f->layer,WIDGET_VTABLE_RVA,"_layer_",root,context,0x4120u);
    ngl_node(f->root,WIDGET_VTABLE_RVA,"_root_",0,context,0x4120u);
    ngl_node(f->tool,WIDGET_VTABLE_RVA,"_tools_dialog_",root,context,0x4120u);
    ngl_ptr(f->context,0xD8,root);ngl_ptr(ngl_roots,0,context);ngl_roots[8]=1;
    f->root_children[0]=layer;f->root_children[1]=(uintptr_t)f->tool;
    ngl_ptr(f->root,0xF8,(uintptr_t)f->root_children);ngl_word(f->root,0x104,2);
    f->layer_children[0]=(uintptr_t)f->owner;
    for(unsigned i=0;i<273;++i) {
        ngl_node(f->spare[i],UBER_WIDGET_VTABLE_RVA,NULL,layer,context,0x4020u);
        f->layer_children[i+1]=(uintptr_t)f->spare[i];
    }
    ngl_ptr(f->layer,0xF8,(uintptr_t)f->layer_children);ngl_word(f->layer,0x104,274);
    ngl_ptr(f->owner,0xE8,(uintptr_t)f->data);ngl_ptr(f->data,0x90,(uintptr_t)f->record);
    ngl_word(f->data,0x98,2);ngl_word(f->data,0x9C,2);
    ngl_ptr(f->record,0,(uintptr_t)f->model);f->record[0x30]=1;f->record[0x3C]=1;ngl_word(f->record,0x38,1297);
    ngl_ptr(f->record,0x28,UINTPTR_MAX);
    ngl_ptr(f->record,64,UINTPTR_MAX);ngl_ptr(f->record,64+0x28,UINTPTR_MAX);
    f->record[64+0x30]=255;f->record[64+0x3C]=255;ngl_word(f->record,64+0x38,375);
}
#define REJECT(f) do {NgLobbyProof rejected;memset(&rejected,0xCC,sizeof(rejected)); \
    CHECK(!ng_lobby_ready(&rejected));CHECK(ngl_zero(&rejected,sizeof(rejected)));ngl_init(f);} while(0)
static void ngl_positive(NglFixture *f) {
    NgLobbyProof proof,sample;uintptr_t limited[256];uint32_t count;
    CHECK(!gui_tree_children((uintptr_t)f->layer,limited,&count));
    CHECK(ng_lobby_ready_sample(&sample));CHECK(ng_lobby_ready(&proof));CHECK(!memcmp(&proof,&sample,sizeof(proof)));
    CHECK(proof.owner==(uintptr_t)f->owner && proof.layer==(uintptr_t)f->layer && proof.root==(uintptr_t)f->root &&
        proof.model==(uintptr_t)f->model && proof.handler_backlink==proof.session.handler &&
        proof.layer_children.count==274 && proof.records.count==2 && proof.type==1297 &&
        proof.record==(uintptr_t)f->record && proof.tag==1 && proof.supplied==1 && !proof.modal_count);
    CHECK(!ngl_private_reads);
    /* Padded high bits and the inactive direct-record union are not state. */
    ngl_word(f->owner,0xD8,0xAFE06020u);ngl_word(f->layer,0xD8,0xBCD04120u);ngl_word(f->root,0xD8,0xEF104120u);
    ngl_ptr(f->record,0x28,(uintptr_t)f->spare[0]);CHECK(ng_lobby_ready(&sample) && !memcmp(&sample,&proof,sizeof(proof)));
    CHECK(!ngl_private_reads);ngl_init(f);
    CHECK(!ng_lobby_ready(NULL));CHECK(!ng_lobby_ready_sample(NULL));
}
static void ngl_hidden_modal(NglFixture *f) {
    ngl_node(f->spare[0],UBER_WIDGET_VTABLE_RVA,"JominiMultiplayerEndPreparationConfirmation",
        (uintptr_t)f->layer,(uintptr_t)f->context,0x40B8u);
    f->modal_entries[0]=(uintptr_t)f->spare[0];
    ngl_ptr(f->context,0x2C0,(uintptr_t)f->modal_entries);ngl_word(f->context,0x2C8,2);ngl_word(f->context,0x2CC,1);
}
#define MODAL_REJECT(f) do {REJECT(f);ngl_hidden_modal(f);} while(0)
static void ngl_modal_checks(NglFixture *f) {
    NgLobbyProof before,after;ngl_hidden_modal(f);
    CHECK(ng_lobby_ready(&before));
    CHECK(before.modals.array==(uintptr_t)f->modal_entries && before.modals.capacity==2 && before.modals.count==1 &&
        before.modal_count==1 && before.modal==(uintptr_t)f->spare[0] && before.modal_flags==0x40B8u &&
        before.modal_parent==before.layer && before.modal_context==before.context);
    /* The native picker skip uses bit8; no speculative alpha gate is added. */
    ngl_word(f->spare[0],0x110,0);ngl_word(f->spare[0],0x114,0x7FC00000u);
    CHECK(ng_lobby_ready(&after) && !memcmp(&before,&after,sizeof(before)));
    CHECK(!ngl_private_reads);ngl_init(f);ngl_hidden_modal(f);
    ngl_word(f->spare[0],0xD8,0x40B0u);MODAL_REJECT(f);
    ngl_word(f->spare[0],0xD8,0x4018u);MODAL_REJECT(f);
    strcpy((char *)f->spare[0]+0x198,"other");MODAL_REJECT(f);
    ngl_ptr(f->spare[0],0,ngl_fixture_base+WINDOW_VTABLE_RVA);MODAL_REJECT(f);
    ngl_ptr(f->spare[0],0xF0,(uintptr_t)f->root);MODAL_REJECT(f);
    ngl_ptr(f->spare[0],0xE0,(uintptr_t)f->spare[1]);MODAL_REJECT(f);
    f->modal_entries[0]=(uintptr_t)f->owner;MODAL_REJECT(f);
    f->modal_entries[0]=(uintptr_t)f->spare[1];MODAL_REJECT(f);
    f->modal_entries[0]=0;MODAL_REJECT(f);
    ngl_ptr(f->context,0x2C0,0);MODAL_REJECT(f);
    ngl_ptr(f->context,0x2C0,(uintptr_t)f->modal_entries+1);MODAL_REJECT(f);
    ngl_word(f->context,0x2C8,0);MODAL_REJECT(f);
    ngl_word(f->context,0x2C8,4097);MODAL_REJECT(f);
    ngl_word(f->context,0x2C8,UINT32_MAX);MODAL_REJECT(f);
    f->modal_entries[1]=f->modal_entries[0];ngl_word(f->context,0x2CC,2);MODAL_REJECT(f);
    f->layer_children[1]=(uintptr_t)f->spare[272];ngl_word(f->layer,0x104,273);MODAL_REJECT(f);
    const uintptr_t failed[]={(uintptr_t)f->context+0x2C0u,(uintptr_t)f->context+0x2C8u,
        (uintptr_t)f->context+0x2CCu,(uintptr_t)f->modal_entries,(uintptr_t)f->spare[0]+0xD8u,
        (uintptr_t)f->spare[0]+0xE0u,(uintptr_t)f->spare[0]+0xF0u,(uintptr_t)f->spare[0]+0x198u};
    for(unsigned i=0;i<sizeof(failed)/sizeof(failed[0]);++i) {ngl_fail_address=failed[i];MODAL_REJECT(f);}
    uintptr_t changed=(uintptr_t)f->spare[1];
    ngl_change((uintptr_t)f->modal_entries,(uintptr_t)f->modal_entries,&changed,8,1);MODAL_REJECT(f);
    changed=(uintptr_t)&f->modal_entries[1];f->modal_entries[1]=f->modal_entries[0];
    ngl_change((uintptr_t)f->context+0x2C0u,(uintptr_t)f->context+0x2C0u,&changed,8,1);MODAL_REJECT(f);
    uint32_t value=3;
    ngl_change((uintptr_t)f->context+0x2C8u,(uintptr_t)f->context+0x2C8u,&value,4,1);MODAL_REJECT(f);
    value=0;
    ngl_change((uintptr_t)f->context+0x2CCu,(uintptr_t)f->context+0x2CCu,&value,4,1);MODAL_REJECT(f);
    value=0x40B0u;
    ngl_change((uintptr_t)f->spare[0]+0xD8u,(uintptr_t)f->spare[0]+0xD8u,&value,4,1);MODAL_REJECT(f);
    ngl_init(f);
}
static void ngl_negative(NglFixture *f) {
    ngl_word(f->handler,8,0);REJECT(f);ngl_word(f->handler,8,2);REJECT(f);
    ngl_ptr(f->handler,0x10,0);REJECT(f);ngl_ptr(f->model,0,ngl_fixture_base+0x647BAA8u);REJECT(f);
    ngl_ptr(f->model,0x10,ngl_fixture_base+0x647C578u);REJECT(f);
    fixture_pdx(f->model+0x40,"other");REJECT(f);ngl_ptr(f->model,0x60,(uintptr_t)f->spare[0]);REJECT(f);
    ngl_ptr(f->model,0x28,0);REJECT(f);
    unsigned char *nodes[3]={f->owner,f->layer,f->root};
    for(unsigned i=0;i<3;++i) {
        ngl_ptr(nodes[i],0,ngl_fixture_base+BUTTON_VTABLE_RVA);REJECT(f);
        strcpy((char *)nodes[i]+0x198,"other");REJECT(f);
        ngl_word(nodes[i],0xD8,i==0?0x6038u:0x4128u);REJECT(f);
        ngl_word(nodes[i],0x110,0);REJECT(f);ngl_word(nodes[i],0x114,0);REJECT(f);
        ngl_ptr(nodes[i],0xE0,(uintptr_t)f->spare[0]);REJECT(f);
    }
    ngl_ptr(f->owner,0xF0,(uintptr_t)f->root);REJECT(f);
    ngl_ptr(f->layer,0xF0,(uintptr_t)f->owner);REJECT(f);ngl_ptr(f->root,0xF0,(uintptr_t)f->layer);REJECT(f);
    ngl_ptr(f->context,0xD8,(uintptr_t)f->owner);REJECT(f);ngl_word(f->context,0x2CC,1);REJECT(f);
    ngl_word(f->context,0x2CC,UINT32_MAX);REJECT(f);
    f->layer_children[0]=(uintptr_t)f->spare[272];ngl_word(f->layer,0x104,273);REJECT(f);
    f->layer_children[273]=f->layer_children[272];REJECT(f);
    ngl_ptr(f->spare[272],0xF0,(uintptr_t)f->root);REJECT(f);
    ngl_word(f->layer,0x104,513);REJECT(f);ngl_ptr(f->layer,0xF8,0);REJECT(f);
    f->root_children[0]=(uintptr_t)f->tool;ngl_word(f->root,0x104,1);REJECT(f);
    ngl_ptr(f->owner,0xE8,0);REJECT(f);ngl_word(f->data,0x98,3);REJECT(f);ngl_word(f->data,0x9C,1);REJECT(f);
    ngl_type=0;REJECT(f);ngl_type=1298;REJECT(f);
    ngl_word(f->record,0x38,1298);REJECT(f);f->record[0x30]=0;REJECT(f);f->record[0x3C]=0;REJECT(f);
    ngl_ptr(f->record,0,(uintptr_t)f->spare[0]);REJECT(f);ngl_word(f->record,64+0x38,1297);REJECT(f);
    ZeroMemory(ngl_roots,sizeof(ngl_roots));REJECT(f);ngl_roots[8]=2;REJECT(f);ngl_roots[9]=1;REJECT(f);
    ngl_ptr(ngl_roots,16,(uintptr_t)f->context);ngl_roots[24]=1;REJECT(f);
    strcpy((char *)f->tool+0x198,"other");REJECT(f);ngl_ptr(f->tool,0xF0,(uintptr_t)f->layer);REJECT(f);
    ngl_ptr(f->tool,0xF8,(uintptr_t)&f->layer_children[1]);ngl_word(f->tool,0x104,1);REJECT(f);
    const uintptr_t failed[]={ngl_fixture_base+0x8432B6Cu,ngl_fixture_base+0x75DE0A8u,
        (uintptr_t)f->handler+0x10u,(uintptr_t)f->model,(uintptr_t)f->model+0x10u,
        (uintptr_t)f->model+0x40u,(uintptr_t)f->model+0x60u,(uintptr_t)f->model+0x28u,
        (uintptr_t)f->context+0x2CCu,(uintptr_t)f->owner+0xE8u,(uintptr_t)f->data+0x90u,
        (uintptr_t)f->record+0x38u,(uintptr_t)f->record+0x30u,(uintptr_t)f->record+0x3Cu,
        (uintptr_t)f->record,(uintptr_t)f->layer_children,(uintptr_t)f->root_children};
    for(unsigned i=0;i<sizeof(failed)/sizeof(failed[0]);++i) {ngl_fail_address=failed[i];REJECT(f);}
}
static void ngl_races(NglFixture *f) {
    uintptr_t changed=(uintptr_t)f->root;
    ngl_change((uintptr_t)f->owner+0xF0u,(uintptr_t)f->owner+0xF0u,&changed,8,1);REJECT(f);
    changed=(uintptr_t)f->spare[0];
    ngl_change((uintptr_t)f->model+0x28u,(uintptr_t)f->model+0x28u,&changed,8,1);REJECT(f);
    ngl_change((uintptr_t)f->record,(uintptr_t)f->record,&changed,8,1);REJECT(f);
    changed=(uintptr_t)f->spare[1];
    ngl_change((uintptr_t)f->model+0x60u,(uintptr_t)f->model+0x60u,&changed,8,1);REJECT(f);
    uint32_t value=1;
    ngl_change((uintptr_t)f->context+0x2CCu,(uintptr_t)f->context+0x2CCu,&value,4,1);REJECT(f);
    value=1298;
    ngl_change(ngl_fixture_base+0x8432B6Cu,(uintptr_t)&ngl_type,&value,4,1);REJECT(f);
    value=273;
    ngl_change((uintptr_t)f->layer+0x104u,(uintptr_t)f->layer+0x104u,&value,4,1);REJECT(f);
    unsigned char roots[256]={0};ngl_ptr(roots,16,(uintptr_t)f->context);roots[24]=1;
    ngl_change(ngl_fixture_base+0x75DE0A8u,(uintptr_t)ngl_roots,roots,sizeof(roots),1);REJECT(f);
}
int main(void) {
    NglFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    ngl_init(f);ngl_positive(f);ngl_negative(f);ngl_races(f);ngl_modal_checks(f);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("new_game_transition_lobby_selftest: %u checks PASS\n",ngl_checks);return 0;
}
