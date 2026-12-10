/* Synthetic LoginView identity, private presentation and SDK state reads.
 * No EU5, SDK command, editor window, transport, NVDA or network call. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base;
static uintptr_t change_address;
static unsigned change_reads,change_after;
static SIZE_T change_size;
static unsigned char change_value[8];
/* Reproduce a change between the production reader's repeated reads without
 * a racing thread or timing-dependent test. Only our fixture is modified. */
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    BOOL ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && (uintptr_t)address==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
#include "pdx_string_fixture.inc"
static void ptr(unsigned char *a,unsigned off,uintptr_t p) { memcpy(a+off,&p,8); }
static void word(unsigned char *a,unsigned off,int n) { memcpy(a+off,&n,4); }
static void change_on_read(uintptr_t address,const void *value,SIZE_T size,unsigned after) {
    change_address=address; change_size=size; change_reads=0; change_after=after; memcpy(change_value,value,size);
}
static void stop_change(void) { change_address=0; SecureZeroMemory(change_value,sizeof(change_value)); }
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
int main(void) {
    unsigned char global_slot[8]={0},global[0x200]={0},services[0x60]={0},backend[0xF40]={0},wrong_backend[0xF40]={0};
    unsigned char window[0x100]={0},data[0xB0]={0},records[128]={0},model[0xB0]={0},submit[0xE0]={0};
    fixture_base=(uintptr_t)global_slot-0x8382498u;
    ptr(global_slot,0,(uintptr_t)global); ptr(global,0x198,(uintptr_t)services); ptr(services,0x50,(uintptr_t)backend);
    ptr(window,0xE8,(uintptr_t)data); ptr(data,0x90,(uintptr_t)records); word(data,0x98,2); word(data,0x9C,1);
    ptr(records,0,(uintptr_t)model); records[0x30]=1; word(records,0x38,1461);
    ptr(model,0,fixture_base+0x650ED38u); ptr(model,0x10,fixture_base+0x650DDE0u);
    ptr(model,0x28,(uintptr_t)window); fixture_pdx(model+0x40,"login_window");
    fixture_pdx(model+0x58,""); fixture_pdx(model+0x68,""); fixture_pdx(model+0x78,""); ptr(model,0x98,(uintptr_t)backend);
    LoginLayout layout={0}; LoginModel value; layout.window=(uintptr_t)window; layout.button[2]=(uintptr_t)submit;
    CHECK(lg_model_at(&layout,1461,&value) && value.address==(uintptr_t)model && value.backend==(uintptr_t)backend && value.type==1461);
    CHECK(!lg_model_at(&layout,1460,&value));
    records[0x30]=0; CHECK(!lg_model_at(&layout,1461,&value)); records[0x30]=1;
    records[0x30]=2; CHECK(!lg_model_at(&layout,1461,&value)); records[0x30]=1;
    word(records,0x38,1460); CHECK(!lg_model_at(&layout,1461,&value)); word(records,0x38,1461);
    ptr(model,0,fixture_base+0x650ED39u); CHECK(!lg_model_at(&layout,1461,&value)); ptr(model,0,fixture_base+0x650ED38u);
    ptr(model,0x10,fixture_base+0x650DDE1u); CHECK(!lg_model_at(&layout,1461,&value)); ptr(model,0x10,fixture_base+0x650DDE0u);
    ptr(model,0x28,0); CHECK(!lg_model_at(&layout,1461,&value)); ptr(model,0x28,layout.window);
    fixture_pdx(model+0x40,"other_window"); CHECK(!lg_model_at(&layout,1461,&value)); fixture_pdx(model+0x40,"login_window");
    memcpy(records+64,records,64); word(data,0x9C,2); CHECK(!lg_model_at(&layout,1461,&value)); word(data,0x9C,1);
    word(data,0x9C,33); CHECK(!lg_model_at(&layout,1461,&value)); word(data,0x9C,1);
    word(data,0x9C,-1); CHECK(!lg_model_at(&layout,1461,&value)); word(data,0x9C,1);
    word(data,0x98,0); CHECK(!lg_model_at(&layout,1461,&value)); word(data,0x98,2);
    word(data,0x98,4097); CHECK(!lg_model_at(&layout,1461,&value)); word(data,0x98,2);
    ptr(data,0x90,UINTPTR_MAX-32); CHECK(!lg_model_at(&layout,1461,&value)); ptr(data,0x90,(uintptr_t)records);
    ptr(model,0x98,(uintptr_t)wrong_backend); CHECK(!lg_model_at(&layout,1461,&value)); ptr(model,0x98,(uintptr_t)backend);
    ptr(services,0x50,0); CHECK(!lg_model_at(&layout,1461,&value)); ptr(services,0x50,(uintptr_t)backend);
    word(model,0xA8,5); CHECK(!lg_model_at(&layout,1461,&value)); word(model,0xA8,0);
    for(int state=0;state<=4;++state) { word(model,0xA8,state); CHECK(lg_model_at(&layout,1461,&value) && value.state==(unsigned)state); }
    word(model,0xA8,0);
    int changed=1; change_on_read((uintptr_t)model+0xA8,&changed,4,1);
    CHECK(!lg_model_at(&layout,1461,&value)); stop_change(); word(model,0xA8,0);
    changed=3; change_on_read((uintptr_t)backend+0xF28,&changed,4,1);
    CHECK(!lg_model_at(&layout,1461,&value)); stop_change(); word(backend,0xF28,0);
    uintptr_t changed_pointer=(uintptr_t)wrong_backend;
    change_on_read((uintptr_t)model+0x98,&changed_pointer,8,1);
    CHECK(!lg_model_at(&layout,1461,&value)); stop_change(); ptr(model,0x98,(uintptr_t)backend);
    changed=2; change_on_read((uintptr_t)data+0x9C,&changed,4,1);
    CHECK(!lg_model_at(&layout,1461,&value)); stop_change(); word(data,0x9C,1);
    CHECK(lg_model_at(&layout,1461,&value)); int phase=-1;
    CHECK(lg_backend_phase(&value,&phase) && phase==0 && !lg_busy(&value));
    word(backend,0xF28,2); CHECK(lg_backend_phase(&value,&phase) && phase==2 && lg_busy(&value));
    word(backend,0xF28,3); value.cached_phase=2; CHECK(lg_busy(&value)); value.cached_phase=0;
    CHECK(lg_backend_phase(&value,&phase) && phase==3 && !lg_busy(&value));
    /* UI state alone is never evidence of authentication. The exact SDK
     * phase is valid independently of a transient normal/logged-in branch. */
    word(backend,0xF28,0); value.state=1; CHECK(lg_backend_phase(&value,&phase) && phase!=4);
    word(backend,0xF28,4); value.state=0; CHECK(lg_backend_phase(&value,&phase) && phase==4);
    value.state=1; CHECK(lg_backend_phase(&value,&phase) && phase==4);
    changed=3; change_on_read((uintptr_t)backend+0xF28,&changed,4,1);
    CHECK(!lg_backend_phase(&value,&phase)); stop_change(); word(backend,0xF28,0);
    change_on_read((uintptr_t)backend+0xF28,&changed,4,1);
    CHECK(lg_busy(&value)); stop_change(); word(backend,0xF28,0);
    value.backend=(uintptr_t)wrong_backend; CHECK(!lg_backend_phase(&value,&phase) && lg_busy(&value)); value.backend=(uintptr_t)backend;
    ptr(model,0x98,(uintptr_t)wrong_backend); CHECK(!lg_backend_phase(&value,&phase) && lg_busy(&value)); ptr(model,0x98,(uintptr_t)backend);
    ptr(services,0x50,(uintptr_t)wrong_backend); CHECK(!lg_backend_phase(&value,&phase) && lg_busy(&value)); ptr(services,0x50,(uintptr_t)backend);
    uintptr_t zero=0; change_on_read((uintptr_t)global_slot,&zero,8,1);
    CHECK(!lg_backend_phase(&value,&phase)); stop_change(); ptr(global_slot,0,(uintptr_t)global);
    CHECK(lg_model_at(&layout,1461,&value)); WCHAR speech[MAX_TESTER_SPEECH],field[256];
    CHECK(lg_format(&layout,&value,LG_PASSWORD,speech) && wcsstr(speech,L"Puste"));
    fixture_pdx(model+0x78,"Synthetic password 123");
    CHECK(lg_format(&layout,&value,LG_PASSWORD,speech) && wcsstr(speech,L"Wypełnione") && !wcsstr(speech,L"Synthetic"));
    CHECK(lg_field(&value,LG_PASSWORD,field) && !wcscmp(field,L"Synthetic password 123")); SecureZeroMemory(field,sizeof(field));
    fixture_pdx(model+0x68,"test@example.invalid");
    CHECK(lg_format(&layout,&value,LG_EMAIL,speech) && wcsstr(speech,L"test@example.invalid"));
    CHECK(lg_submit_ready(&value));
    word(backend,0xF28,3); CHECK(lg_submit_ready(&value));
    word(backend,0xF28,5); CHECK(lg_submit_ready(&value));
    word(backend,0xF28,1); CHECK(!lg_submit_ready(&value));
    word(backend,0xF28,2); CHECK(!lg_submit_ready(&value));
    word(backend,0xF28,4); value.state=0; CHECK(!lg_submit_ready(&value));
    value.state=1; CHECK(!lg_submit_ready(&value)); value.state=0;
    word(backend,0xF28,7); CHECK(!lg_submit_ready(&value)); word(backend,0xF28,0);
    value.cached_phase=2; CHECK(!lg_submit_ready(&value)); value.cached_phase=0;
    value.state=1; CHECK(!lg_submit_ready(&value)); value.state=0;
    value.backend=(uintptr_t)wrong_backend; CHECK(!lg_submit_ready(&value)); value.backend=(uintptr_t)backend;
    fixture_pdx(model+0x68,""); CHECK(!lg_submit_ready(&value)); fixture_pdx(model+0x68,"test@example.invalid");
    fixture_pdx(model+0x78,""); CHECK(!lg_submit_ready(&value)); fixture_pdx(model+0x78,"Synthetic password 123");
    unsigned char digest[32],next_digest[32]; CHECK(lg_digest(&value,digest));
    fixture_pdx(model+0x78,"Changed synthetic password"); CHECK(lg_digest(&value,next_digest) && memcmp(digest,next_digest,32));
    fixture_pdx(model+0x78,"Synthetic password 123"); CHECK(lg_digest(&value,next_digest) && !memcmp(digest,next_digest,32));
    fixture_pdx(model+0x68,"different@example.invalid"); CHECK(lg_digest(&value,next_digest) && memcmp(digest,next_digest,32));
    fixture_pdx(model+0x68,"test@example.invalid"); CHECK(lg_digest(&value,next_digest) && !memcmp(digest,next_digest,32));
    fixture_pdx(model+0x78,"\xFF"); CHECK(!lg_format(&layout,&value,LG_PASSWORD,speech) && !lg_digest(&value,next_digest));
    fixture_pdx(model+0x78,"Synthetic password 123");
    CHECK(lg_format(&layout,&value,LG_SUBMIT,speech) && wcsstr(speech,L", aktywny."));
    word(submit,0xD8,2); CHECK(lg_format(&layout,&value,LG_SUBMIT,speech) && wcsstr(speech,L"nieaktywny")); word(submit,0xD8,0);
    word(backend,0xF28,2); CHECK(lg_format(&layout,&value,LG_SUBMIT,speech) && wcsstr(speech,L"nieaktywny")); word(backend,0xF28,0);
    CHECK(!lg_format(&layout,&value,LG_COUNT,speech));
    CreateDialogTemplate dialog;
    CHECK((int)LG_EMAIL==(int)CA_EMAIL && (int)LG_PASSWORD==(int)CA_PASSWORD);
    CHECK(ca_dialog_template(&dialog,LG_PASSWORD) && (template_control_style(&dialog,101)&ES_PASSWORD) &&
          (template_control_style(&dialog,IDOK)&BS_DEFPUSHBUTTON));
    CHECK(ca_dialog_template(&dialog,LG_EMAIL) && !(template_control_style(&dialog,101)&ES_PASSWORD));
    /* A modal/unknown overlay may make the GUI snapshot unavailable. The
     * pure expiry path must still release a pending network wait on time. */
    LoginUi ui={0}; ui.window=1; ui.model=2; ui.backend=3; ui.selection=LG_SUBMIT;
    ui.pending_kind=LG_SUBMIT; ui.awaiting=3; ui.requested=TRUE; ui.busy=TRUE; ui.deadline=1000+60000;
    CHECK(!lg_expire_wait(&ui,60999) && ui.awaiting==3 && ui.requested && ui.busy);
    CHECK(lg_expire_wait(&ui,61000) && !ui.awaiting && !ui.requested && !ui.busy);
    CHECK(ui.window==1 && ui.model==2 && ui.backend==3 && ui.selection==LG_SUBMIT && ui.pending_kind==LG_SUBMIT && !ui.pending);
    CHECK(!lg_expire_wait(&ui,61001));
    ui.busy=TRUE; ui.deadline=0;
    CHECK(!lg_expire_wait(&ui,61000) && ui.busy);
    ui.awaiting=5; ui.requested=TRUE;
    CHECK(!lg_expire_wait(&ui,61000) && ui.awaiting==5 && ui.requested && ui.busy);
    ui.awaiting=0; ui.deadline=61000;
    CHECK(lg_expire_wait(&ui,61000) && !ui.awaiting && !ui.requested && !ui.busy);
    ui.awaiting=3; ui.requested=TRUE; ui.busy=TRUE; ui.deadline=20;
    CHECK(!lg_expire_wait(&ui,0xFFFFFFF0u) && ui.awaiting==3 && ui.requested && ui.busy);
    CHECK(!lg_expire_wait(&ui,19) && ui.awaiting==3 && ui.requested && ui.busy);
    CHECK(lg_expire_wait(&ui,20) && !ui.awaiting && !ui.requested && !ui.busy);
    CHECK(InterlockedCompareExchange(&activation_phase,0,0)==ACT_IDLE && activation_request.token==0);
    SecureZeroMemory(&ui,sizeof(ui));
    SecureZeroMemory(model,sizeof(model)); SecureZeroMemory(backend,sizeof(backend)); SecureZeroMemory(&value,sizeof(value));
    SecureZeroMemory(digest,sizeof(digest)); SecureZeroMemory(next_digest,sizeof(next_digest)); SecureZeroMemory(speech,sizeof(speech));
    printf("LOGIN_SELFTEST checks=%u PASS; no EU5/NVDA/SDK commands/network\n",checks); return 0;
}
