/* Synthetic warning identities, primary bindings, modal guards and public
 * text. No EU5/native callback, input, account data, NVDA or configuration. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base=0x10000000u;
static uint32_t warning_type=1455;
static BOOL fixture_read(HANDLE p,LPCVOID source,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)source,value=0;
    if(at==fixture_base+0x8443EACu && size==4) {
        memcpy(out,&warning_type,4);if(got)*got=4;return TRUE;
    }
    if(size==8) {
        if(at==fixture_base+0x65087B8u+0x10)value=fixture_base+0x2B88F40u;
        if(at==fixture_base+0x6508908u+0x10)value=fixture_base+0x2B88EE0u;
        if(at==fixture_base+0x6508E30u+0x10 || at==fixture_base+0x65081D8u+0x10)value=fixture_base+0x6AC920u;
        if(at==fixture_base+0x657D1B0u+0x10)value=fixture_base+0x329F550u;
        if(value){memcpy(out,&value,8);if(got)*got=8;return TRUE;}
    }
    return ReadProcessMemory(p,source,out,size,got);
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
static void ptr(unsigned char *a,unsigned offset,uintptr_t v){memcpy(a+offset,&v,8);}
static void word(unsigned char *a,unsigned offset,uint32_t v){memcpy(a+offset,&v,4);}
static void vec(unsigned char *a,unsigned offset,uintptr_t array,uint32_t count){ptr(a,offset,array);word(a,offset+8,count);word(a,offset+12,count);}
static void warning_model_checks(void) {
    unsigned char window[0x220]={0},data[0x110]={0},records[128]={0},model[0xE20]={0},controller[0x60]={0};
    unsigned char accept[16]={0},decline[16]={0},mods[8]={0};DlcModsSnapshot source={0};DlcWarningLayout l;
    source.open=TRUE;source.mods=(uintptr_t)mods;
    ptr(window,0,fixture_base+WINDOW_VTABLE_RVA);fixture_pdx(window+0x198,"playset_warning_message");
    ptr(window,0xE8,(uintptr_t)data);vec(data,0x90,(uintptr_t)records,1);
    ptr(records,0,(uintptr_t)model);records[0x30]=1;word(records,0x38,warning_type);
    ptr(model,0xE10,(uintptr_t)controller);ptr(controller,0,fixture_base+0x650E908u);
    ptr(controller,0x10,fixture_base+0x650F4D0u);ptr(controller,0x28,(uintptr_t)window);ptr(controller,0x58,(uintptr_t)model);
    ptr(model,0xCD8,(uintptr_t)accept);ptr(model,0xD18,(uintptr_t)decline);
    ptr(accept,0,fixture_base+0x65087B8u);ptr(accept,8,source.mods);ptr(decline,0,fixture_base+0x6508E30u);
    CHECK(dw_model_at((uintptr_t)window,&source,&l) && l.origin==DW_SAVE && l.model==(uintptr_t)model);
    ptr(accept,0,fixture_base+0x6508908u);ptr(decline,0,fixture_base+0x65081D8u);
    CHECK(dw_model_at((uintptr_t)window,&source,&l) && l.origin==DW_APPLY);
    ptr(decline,0,fixture_base+0x6508E30u);CHECK(!dw_model_at((uintptr_t)window,&source,&l));
    ptr(accept,0,fixture_base+0x65087B8u);
    ptr(accept,8,(uintptr_t)window);CHECK(!dw_model_at((uintptr_t)window,&source,&l));ptr(accept,8,source.mods);
    source.open=FALSE;CHECK(!dw_model_at((uintptr_t)window,&source,&l));source.open=TRUE;
    model[0xE08]=1;CHECK(!dw_model_at((uintptr_t)window,&source,&l));model[0xE08]=0;
    ptr(controller,0x58,0);CHECK(!dw_model_at((uintptr_t)window,&source,&l));ptr(controller,0x58,(uintptr_t)model);
    ptr(controller,0x28,source.mods);CHECK(!dw_model_at((uintptr_t)window,&source,&l));ptr(controller,0x28,(uintptr_t)window);
    ptr(controller,0x10,0);CHECK(!dw_model_at((uintptr_t)window,&source,&l));ptr(controller,0x10,fixture_base+0x650F4D0u);
    records[0x30]=0;CHECK(!dw_model_at((uintptr_t)window,&source,&l));records[0x30]=1;
    records[0x30]=2;CHECK(!dw_model_at((uintptr_t)window,&source,&l));records[0x30]=1;
    memcpy(records+64,records,64);vec(data,0x90,(uintptr_t)records,2);CHECK(!dw_model_at((uintptr_t)window,&source,&l));vec(data,0x90,(uintptr_t)records,1);
    warning_type=0;CHECK(!dw_model_at((uintptr_t)window,&source,&l));warning_type=1455;
    fixture_pdx(window+0x198,"jomini_message");CHECK(!dw_model_at((uintptr_t)window,&source,&l));
    fixture_pdx(window+0x198,"playset_warning_message");CHECK(dw_model_at((uintptr_t)window,&source,&l));
}
static void primary_checks(void) {
    unsigned char button[0xA10]={0},data[0x110]={0},record[64]={0},expr[0xD0]={0},cb[24]={0},actions[72]={0},deps[8]={0},model[8]={0};
    ptr(button,0,fixture_base+BUTTON_VTABLE_RVA);ptr(button,0xE8,(uintptr_t)data);data[0x101]=1;
    vec(button,0x310,(uintptr_t)actions,1);ptr(actions,64,(uintptr_t)cb);
    ptr(cb,0,fixture_base+0x657D1B0u);ptr(cb,8,(uintptr_t)button);ptr(cb,0x10,(uintptr_t)expr);
    word(expr,0x38,3);ptr(expr,0x40,fixture_base+0x2BA0AF0u);word(expr,0x58,1455);
    vec(expr,0xB8,(uintptr_t)deps,1);word(deps,0,1455);vec(data,0x90,(uintptr_t)record,1);
    ptr(record,0,(uintptr_t)model);record[0x30]=1;word(record,0x38,1455);
    AmAcceptBinding direct;
    CHECK(am_notification_binding_sample((uintptr_t)button,(uintptr_t)model,1455,FALSE,&direct));
    CHECK(!am_notification_binding_sample((uintptr_t)button,(uintptr_t)model,1455,TRUE,&direct));
    ptr(expr,0x40,fixture_base+0x2BA0AD0u);CHECK(am_notification_binding_sample((uintptr_t)button,(uintptr_t)model,1455,TRUE,&direct));
    CHECK(!am_notification_binding_sample((uintptr_t)button,(uintptr_t)model,1455,FALSE,&direct));
    word(expr,0x64,1);CHECK(!am_notification_binding_sample((uintptr_t)button,(uintptr_t)model,1455,TRUE,&direct));word(expr,0x64,0);
    ptr(record,0,(uintptr_t)button);CHECK(!am_notification_binding_sample((uintptr_t)button,(uintptr_t)model,1455,TRUE,&direct));ptr(record,0,(uintptr_t)model);
    word(expr,0x24,1);CHECK(!am_notification_binding_sample((uintptr_t)button,(uintptr_t)model,1455,TRUE,&direct));word(expr,0x24,0);
    word(button,0x47C,1);CHECK(!am_notification_binding_sample((uintptr_t)button,(uintptr_t)model,1455,TRUE,&direct));word(button,0x47C,0);
    ptr(button,0xA00,(uintptr_t)cb);CHECK(!am_notification_binding_sample((uintptr_t)button,(uintptr_t)model,1455,TRUE,&direct));
}
static void inherited_checks(void) {
    unsigned char button[0xA10]={0},window[0x220]={0},data[0x110]={0},window_data[0x110]={0};
    unsigned char record[128]={0},window_record[64]={0},expr[0xD0]={0},cb[24]={0},actions[72]={0},deps[8]={0},model[8]={0};
    uintptr_t child=(uintptr_t)button;DlcWarningLayout l={0};DlcWarningBinding sample;
    l.window=(uintptr_t)window;l.context=0x400000;l.model=(uintptr_t)model;l.type=1455;
    ptr(button,0,fixture_base+BUTTON_VTABLE_RVA);ptr(button,0xE0,l.context);ptr(button,0xF0,l.window);
    ptr(button,0xE8,(uintptr_t)data);data[0x101]=1;vec(data,0x90,(uintptr_t)record,1);word(record,0x38,1455);
    /* Inactive union bytes are deliberately nonzero; neither tag0 nor tag1
     * uses them as an extractor. */
    ptr(record,0x28,0xabcdef);ptr(window_record,0x28,0xabcdef);
    ptr(window,0,fixture_base+WINDOW_VTABLE_RVA);ptr(window,0xE0,l.context);ptr(window,0xE8,(uintptr_t)window_data);
    vec(window,0xF8,(uintptr_t)&child,1);window_data[0x101]=1;vec(window_data,0x90,(uintptr_t)window_record,1);
    ptr(window_record,0,l.model);window_record[0x30]=1;window_record[0x3C]=1;word(window_record,0x38,1455);
    vec(button,0x310,(uintptr_t)actions,1);ptr(actions,64,(uintptr_t)cb);
    ptr(cb,0,fixture_base+0x657D1B0u);ptr(cb,8,(uintptr_t)button);ptr(cb,0x10,(uintptr_t)expr);
    word(expr,0x38,3);ptr(expr,0x40,fixture_base+0x2BA0AF0u);word(expr,0x58,1455);
    vec(expr,0xB8,(uintptr_t)deps,1);word(deps,0,1455);
    CHECK(dw_binding_sample(&l,(uintptr_t)button,FALSE,&sample) && sample.depth==2 && sample.resolved==2);
    CHECK(dw_button_binding(&l,(uintptr_t)button,FALSE));CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));
    ptr(expr,0x40,fixture_base+0x2BA0AD0u);CHECK(dw_button_binding(&l,(uintptr_t)button,TRUE));
    AmAcceptBinding direct;CHECK(!am_notification_binding_sample((uintptr_t)button,l.model,1455,TRUE,&direct));
    record[0x3C]=1;CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));record[0x3C]=0;
    record[0x30]=2;CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));record[0x30]=0;
    ptr(record,0,(uintptr_t)button);record[0x30]=1;record[0x3C]=1;
    CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));ptr(record,0,0);record[0x30]=0;record[0x3C]=0;
    ptr(data,0xF8,l.window);CHECK(dw_button_binding(&l,(uintptr_t)button,TRUE));ptr(data,0xF8,(uintptr_t)model);
    CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));ptr(data,0xF8,0);
    child=(uintptr_t)model;CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));child=(uintptr_t)button;
    ptr(window,0xE0,0x400001);CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));ptr(window,0xE0,l.context);
    memcpy(record+64,record,64);vec(data,0x90,(uintptr_t)record,2);CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));vec(data,0x90,(uintptr_t)record,1);
    window_record[0x3C]=0;CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));window_record[0x3C]=1;
    ptr(window_record,0,(uintptr_t)button);CHECK(!dw_button_binding(&l,(uintptr_t)button,TRUE));ptr(window_record,0,l.model);
    CHECK(dw_button_binding(&l,(uintptr_t)button,TRUE));
}
static void modal_checks(void) {
    unsigned char ctx[0x320]={0};uintptr_t entries[2]={0x1000,0x2000};DlcWarningLayout l={0};
    l.context=(uintptr_t)ctx;l.window=0x1000;l.cancel=0x2000;l.ok=0x3000;l.checkbox=0x4000;
    ptr(ctx,0x110,l.window);vec(ctx,0x2C0,(uintptr_t)entries,1);CHECK(dw_modal_context(&l));
    const unsigned focuses[]={0x118,0x120},counts[]={0x2FC,0x314,0x2E4,0x1CC},captures[]={0x130,0x148,0x150};
    for(unsigned i=0;i<2;++i){ptr(ctx,focuses[i],l.cancel);CHECK(dw_modal_context(&l));
        ptr(ctx,focuses[i],l.checkbox);CHECK(dw_modal_context(&l));ptr(ctx,focuses[i],0x6000);CHECK(!dw_modal_context(&l));ptr(ctx,focuses[i],0);}
    for(unsigned i=0;i<4;++i){word(ctx,counts[i],1);CHECK(!dw_modal_context(&l));word(ctx,counts[i],0);}
    for(unsigned i=0;i<3;++i){ptr(ctx,captures[i],l.ok);CHECK(!dw_modal_context(&l));ptr(ctx,captures[i],0);}
    entries[0]=l.ok;CHECK(!dw_modal_context(&l));entries[0]=l.window;
    vec(ctx,0x2C0,(uintptr_t)entries,2);CHECK(!dw_modal_context(&l));vec(ctx,0x2C0,(uintptr_t)entries,1);
    ptr(ctx,0x110,l.ok);CHECK(!dw_modal_context(&l));
}
static void confirmation_layer_checks(void) {
    unsigned char root[0x220]={0},layer[0x220]={0},context[0xE0]={0};uintptr_t child=(uintptr_t)layer;
    ptr(root,0,fixture_base+WIDGET_VTABLE_RVA);fixture_pdx(root+0x198,"_root_");ptr(root,0xE0,(uintptr_t)context);
    vec(root,0xF8,(uintptr_t)&child,1);ptr(context,0xD8,(uintptr_t)root);
    ptr(layer,0,fixture_base+WIDGET_VTABLE_RVA);fixture_pdx(layer+0x198,"confirmation");
    ptr(layer,0xE0,(uintptr_t)context);ptr(layer,0xF0,(uintptr_t)root);
    CHECK(dw_confirmation_layer((uintptr_t)layer,(uintptr_t)context,(uintptr_t)root));
    fixture_pdx(layer+0x198,"windows_layer");CHECK(!dw_confirmation_layer((uintptr_t)layer,(uintptr_t)context,(uintptr_t)root));
    fixture_pdx(layer+0x198,"confirmation");ptr(context,0xD8,(uintptr_t)layer);
    CHECK(!dw_confirmation_layer((uintptr_t)layer,(uintptr_t)context,(uintptr_t)root));ptr(context,0xD8,(uintptr_t)root);
    child=(uintptr_t)root;CHECK(!dw_confirmation_layer((uintptr_t)layer,(uintptr_t)context,(uintptr_t)root));child=(uintptr_t)layer;
    ptr(root,0xF0,(uintptr_t)layer);CHECK(!dw_confirmation_layer((uintptr_t)layer,(uintptr_t)context,(uintptr_t)root));ptr(root,0xF0,0);
    CHECK(dw_confirmation_layer((uintptr_t)layer,(uintptr_t)context,(uintptr_t)root));
}
static void text_confirmation_checks(void) {
    WCHAR text[MPP_PUBLIC_TEXT_LIMIT];
    wcscpy(text,L"Występują \x15TOOLTIP:ROWLIST,QUJDRA== \x15L problemy\x15!\x15! z zestawem modów. Czy chcesz kontynuować mimo to?");
    CHECK(dw_plain_body(text,MPP_PUBLIC_TEXT_LIMIT));CHECK(!wcscmp(text,L"Występują problemy z zestawem modów. Czy chcesz kontynuować mimo to?"));
    const WCHAR *bad[]={L"\x15TOOLTIP:ROWLIST,QUJ D\x15!",L"\x15TOOLTIP:ROWLIST,QU$D D\x15!",L"\x15TOOLTIP:ROWLIST,QU==JD D\x15!",
        L"\x15TOOLTIP:ROWLIST, D\x15!",L"\x15TOOLTIP:ROWLIST,QUJDRA== text",L"\x15TOOLTIP:OTHER,12 x\x15!"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);++i){wcscpy(text,bad[i]);CHECK(!dw_plain_body(text,MPP_PUBLIC_TEXT_LIMIT));}
    unsigned char a[32]={1},b[32]={1};CHECK(dap_confirm_live(TRUE,100,15099,3,3,a,b));
    CHECK(!dap_confirm_live(TRUE,100,15100,3,3,a,b));CHECK(!dap_confirm_live(FALSE,100,101,3,3,a,b));
    CHECK(!dap_confirm_live(TRUE,100,101,3,4,a,b));b[0]=2;CHECK(!dap_confirm_live(TRUE,100,101,3,3,a,b));
    DlcWarningUi ui={0};ui.armed=TRUE;memset(ui.guard,1,32);dw_disarm(&ui);
    CHECK(!ui.armed);for(unsigned i=0;i<32;++i)CHECK(ui.guard[i]==0);
}
int main(void) {
    warning_model_checks();primary_checks();inherited_checks();modal_checks();confirmation_layer_checks();text_confirmation_checks();
    CHECK(InterlockedCompareExchange(&activation_phase,0,0)==ACT_IDLE);
    printf("DLC_WARNING_SELFTEST checks=%u PASS; no EU5/callback/input/NVDA/configuration\n",checks);return 0;
}
