/* Synthetic typed context, private-field presentation and confirmation.
 * No EU5, network, input injection, clipboard or registration calls. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
static uintptr_t fixture_base=0x140000000ULL;
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#include "eu5access_inprocess.c"
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
#include "pdx_string_fixture.inc"
static void ptr(unsigned char *a,unsigned off,uintptr_t p) { memcpy(a+off,&p,8); }
static void word(unsigned char *a,unsigned off,int n) { memcpy(a+off,&n,4); }
static const WORD *skip_string(const WORD *p) { while(*p++) {} return p; }
static DWORD template_control_style(const CreateDialogTemplate *t,unsigned id) {
    const WORD *p=t->data+9;
    p=skip_string(p); p=skip_string(p); p=skip_string(p); ++p; p=skip_string(p);
    for(unsigned i=0;i<4;++i) {
        if(((uintptr_t)p-(uintptr_t)t->data)&2u) ++p;
        DWORD style; memcpy(&style,p,4); unsigned current=p[8]; p+=9;
        if(*p==0xFFFF) p+=2; else p=skip_string(p);
        p=skip_string(p); p+=1+(*p+1)/2;
        if(current==id) return style;
    }
    return 0;
}
#include "legal_document_selftest.inc"
int main(void) {
    unsigned char window[0x100]={0},data[0xB0]={0},records[128]={0},model[0x100]={0};
    uint32_t years[150],months[12],days[31]; unsigned char countries[48]={0};
    for(unsigned i=0;i<150;++i) years[i]=2026-i;
    for(unsigned i=0;i<12;++i) months[i]=i+1;
    for(unsigned i=0;i<31;++i) days[i]=i+1;
    fixture_pdx(countries+8,"Choose country"); fixture_pdx(countries+32,"Poland");
    ptr(window,0xE8,(uintptr_t)data); ptr(data,0x90,(uintptr_t)records); word(data,0x98,2); word(data,0x9C,1);
    ptr(records,0,(uintptr_t)model); records[0x30]=1; word(records,0x38,1460);
    ptr(model,0,fixture_base+0x650B6E0u); ptr(model,0x10,fixture_base+0x650E7C0u);
    ptr(model,0x28,(uintptr_t)window); fixture_pdx(model+0x40,"create_container");
    const unsigned offsets[4]={0x78,0x90,0xA8,0x60}; const int counts[4]={150,12,31,2};
    const uintptr_t arrays[4]={(uintptr_t)years,(uintptr_t)months,(uintptr_t)days,(uintptr_t)countries};
    for(unsigned i=0;i<4;++i) { ptr(model,offsets[i],arrays[i]); word(model,offsets[i]+8,counts[i]); word(model,offsets[i]+12,counts[i]); }
    fixture_pdx(model+0xC0,""); fixture_pdx(model+0xD0,"");
    CreateLayout l={0}; CreateModel m; l.window=(uintptr_t)window;
    CHECK(ca_model_at(&l,1460,&m) && m.address==(uintptr_t)model && m.count[0]==150 && m.count[3]==2);
    CHECK(!ca_model_at(&l,1461,&m));
    records[0x30]=0; CHECK(!ca_model_at(&l,1460,&m)); records[0x30]=1;
    word(records,0x38,1459); CHECK(!ca_model_at(&l,1460,&m)); word(records,0x38,1460);
    ptr(model,0x28,0); CHECK(!ca_model_at(&l,1460,&m)); ptr(model,0x28,l.window);
    fixture_pdx(model+0x40,"wrong"); CHECK(!ca_model_at(&l,1460,&m)); fixture_pdx(model+0x40,"create_container");
    memcpy(records+64,records,64); word(data,0x9C,2); CHECK(!ca_model_at(&l,1460,&m)); word(data,0x9C,1);
    word(model,0xEC,31); CHECK(!ca_model_at(&l,1460,&m)); word(model,0xEC,0);
    word(model,0xA8+12,32); CHECK(!ca_model_at(&l,1460,&m)); word(model,0xA8+12,31);
    model[0xF8]=2; CHECK(!ca_model_at(&l,1460,&m)); model[0xF8]=0;
    CHECK(ca_model_at(&l,1460,&m)); WCHAR value[256],speech[MAX_TESTER_SPEECH];
    CHECK(ca_choice(&m,0,149,value) && !wcscmp(value,L"1877"));
    CHECK(ca_choice(&m,3,1,value) && !wcscmp(value,L"Poland"));
    CHECK(!ca_choice(&m,4,0,value) && !ca_choice(&m,3,2,value) && !ca_choice(&m,0,-1,value));
    years[0]=500; CHECK(!ca_choice(&m,0,0,value)); years[0]=2026;
    CHECK(ca_format(&l,&m,CA_PASSWORD,speech) && wcsstr(speech,L"Puste"));
    fixture_pdx(model+0xD0,"Dummy secret 123");
    CHECK(ca_format(&l,&m,CA_PASSWORD,speech) && wcsstr(speech,L"Wypełnione") && !wcsstr(speech,L"Dummy"));
    CHECK(ca_field(&m,CA_PASSWORD,value) && !wcscmp(value,L"Dummy secret 123")); SecureZeroMemory(value,sizeof(value));
    fixture_pdx(model+0xC0,"test@example.invalid");
    CHECK(ca_format(&l,&m,CA_EMAIL,speech) && wcsstr(speech,L"test@example.invalid"));
    unsigned char digest[32],changed[32]; CHECK(ca_digest(&m,digest));
    fixture_pdx(model+0xD0,"Changed secret"); CHECK(ca_digest(&m,changed) && memcmp(digest,changed,32));
    fixture_pdx(model+0xD0,"Dummy secret 123"); CHECK(ca_digest(&m,changed) && !memcmp(digest,changed,32));
    m.selected[3]=1; CHECK(ca_digest(&m,changed) && memcmp(digest,changed,32)); m.selected[3]=0;
    m.marketing=1; CHECK(ca_digest(&m,changed) && memcmp(digest,changed,32)); m.marketing=0;
    CreateUi ui={0}; ui.armed=TRUE; ui.model=m.address; ui.selection=CA_SUBMIT; ui.generation=3; ui.armed_tick=1000; memcpy(ui.digest,digest,32);
    CHECK(ca_confirmation_matches(&ui,&m,3,15999,digest));
    CHECK(!ca_confirmation_matches(&ui,&m,3,16000,digest));
    CHECK(!ca_confirmation_matches(&ui,&m,4,1001,digest));
    CHECK(!ca_confirmation_matches(&ui,&m,3,1001,changed));
    ui.selection=CA_CANCEL; CHECK(!ca_confirmation_matches(&ui,&m,3,1001,digest)); ui.selection=CA_SUBMIT;
    m.address++; CHECK(!ca_confirmation_matches(&ui,&m,3,1001,digest)); m.address--;
    ca_disarm(&ui); CHECK(!ui.armed && !memcmp(ui.digest,(unsigned char[32]){0},32));
    fixture_pdx(model+0xD0,"\xFF"); CHECK(!ca_format(&l,&m,CA_PASSWORD,speech) && !ca_digest(&m,changed));
    CreateDialogTemplate t; CHECK(ca_dialog_template(&t,CA_PASSWORD));
    CHECK((template_control_style(&t,101)&ES_PASSWORD)!=0 && (template_control_style(&t,IDOK)&BS_DEFPUSHBUTTON));
    CHECK(ca_dialog_template(&t,CA_EMAIL) && !(template_control_style(&t,101)&ES_PASSWORD));
    CHECK(ca_dialog_template(&t,CA_COUNTRY) && (template_control_style(&t,101)&WS_VSCROLL));
    unsigned char button[0x400]={0},actions[144]={0},cb[2][16]={{0}},vt[32]={0};
    fixture_base=(uintptr_t)vt-0x657D1B0u; ptr(vt,0x10,fixture_base+0x329F550u);
    ptr(button,0x310,(uintptr_t)actions); word(button,0x318,2); word(button,0x31C,2);
    for(unsigned i=0;i<2;++i) { ptr(actions,i*72+64,(uintptr_t)cb[i]); ptr(cb[i],0,(uintptr_t)vt); ptr(cb[i],8,(uintptr_t)button); }
    CHECK(ca_callback((uintptr_t)button,2) && !ca_callback((uintptr_t)button,1));
    ptr(cb[1],8,0); CHECK(!ca_callback((uintptr_t)button,2)); ptr(cb[1],8,(uintptr_t)button);
    ptr(vt,0x10,fixture_base+0x329F551u); CHECK(!ca_callback((uintptr_t)button,2)); ptr(vt,0x10,fixture_base+0x329F550u);
    word(button,0x31C,1); CHECK(ca_callback((uintptr_t)button,1));
    SecureZeroMemory(model,sizeof(model)); SecureZeroMemory(digest,sizeof(digest)); SecureZeroMemory(changed,sizeof(changed));
    legal_selftest();
    printf("CREATE_ACCOUNT_SELFTEST checks=%u PASS; no EU5/NVDA/registration\n",checks); return 0;
}
