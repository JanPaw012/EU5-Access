/* Own synthetic profile model/SDK fixtures. Never attaches to EU5, calls
 * its functions, creates a window, speaks, or sends a network request. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base,change_address,private_name;
static unsigned change_reads,change_after,private_reads;
static SIZE_T change_size;
static unsigned char change_value[8];
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    if((uintptr_t)address>=private_name && (uintptr_t)address<private_name+16) ++private_reads;
    BOOL ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && (uintptr_t)address==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,change_size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#include "eu5access_inprocess.c"
#include "social_profile_content.inc"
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
static BOOL all_zero(const void *value,size_t length) {
    const unsigned char *bytes=value; for(size_t i=0;i<length;++i) if(bytes[i]) return FALSE; return TRUE;
}
int main(void) {
    static unsigned char global_slots[0xC1970]={0};
    unsigned char global[0x200]={0},services[0x60]={0},backend[0xF70]={0},other_backend[0xF70]={0},api[0x60]={0},other_api[0x60]={0};
    unsigned char window[0x100]={0},data[0xB0]={0},records[128]={0},model[0x80]={0},other_model[0x80]={0};
    unsigned char submit[0xE0]={0},error_widget[0x400]={0},error_parent[0x130]={0},description[0x400]={0};
    fixture_base=(uintptr_t)global_slots-0x8382498u; private_name=(uintptr_t)model+0x58;
    ptr(global_slots,0,(uintptr_t)global); word(global_slots,0xC1968,1464);
    ptr(global,0x198,(uintptr_t)services); ptr(services,0x50,(uintptr_t)backend);
    ptr(window,0xE8,(uintptr_t)data); ptr(data,0x90,(uintptr_t)records); word(data,0x98,2); word(data,0x9C,1);
    ptr(records,0,(uintptr_t)model); records[0x30]=1; word(records,0x38,1464);
    ptr(model,0,fixture_base+0x650DEE8u); ptr(model,0x10,fixture_base+0x650D5C0u);
    ptr(model,0x28,(uintptr_t)window); fixture_pdx(model+0x40,"create_social_profile_window");
    fixture_pdx(model+0x58,""); ptr(model,0x70,(uintptr_t)api); ptr(backend,0xF10,(uintptr_t)api); word(backend,0xF28,4);
    SocialProfileLayout layout={0}; SocialProfileModel value,repeat;
    layout.window=(uintptr_t)window; layout.button[0]=(uintptr_t)submit;
    layout.error=(uintptr_t)error_widget; layout.error_parent=(uintptr_t)error_parent; layout.description=(uintptr_t)description;
    ptr(error_widget,0,fixture_base+TEXT_VTABLE_RVA); word(error_widget,0xD8,0x6028); word(error_parent,0xD8,0x4038);
    ptr(description,0,fixture_base+TEXT_VTABLE_RVA); fixture_pdx(description+0x3C8,"Synthetic public description");
    CHECK(sp_model(&layout,&value) && value.address==(uintptr_t)model && value.api==(uintptr_t)api &&
          value.backend==(uintptr_t)backend && value.record==(uintptr_t)records && value.type==1464);
    CHECK(private_reads==0); /* Metadata is independent of the name payload. */
    CHECK(!sp_model_at(&layout,1461,&value) && all_zero(&value,sizeof(value)));
    word(global_slots,0xC1968,1461); CHECK(!sp_model(&layout,&value)); word(global_slots,0xC1968,1464);
    records[0x30]=0; CHECK(!sp_model(&layout,&value)); records[0x30]=1;
    records[0x30]=2; CHECK(!sp_model(&layout,&value)); records[0x30]=1;
    word(records,0x38,1460); CHECK(!sp_model(&layout,&value)); word(records,0x38,1464);
    ptr(model,0,fixture_base+0x650DEE9u); CHECK(!sp_model(&layout,&value)); ptr(model,0,fixture_base+0x650DEE8u);
    ptr(model,0x10,fixture_base+0x650D5C1u); CHECK(!sp_model(&layout,&value)); ptr(model,0x10,fixture_base+0x650D5C0u);
    ptr(model,0x28,0); CHECK(!sp_model(&layout,&value)); ptr(model,0x28,layout.window);
    fixture_pdx(model+0x40,"different_window"); CHECK(!sp_model(&layout,&value)); fixture_pdx(model+0x40,"create_social_profile_window");
    memcpy(records+64,records,64); word(data,0x9C,2); CHECK(!sp_model(&layout,&value)); word(data,0x9C,1);
    word(data,0x9C,33); CHECK(!sp_model(&layout,&value)); word(data,0x9C,1);
    word(data,0x98,0); CHECK(!sp_model(&layout,&value)); word(data,0x98,2);
    word(data,0x98,4097); CHECK(!sp_model(&layout,&value)); word(data,0x98,2);
    ptr(data,0x90,UINTPTR_MAX-32); CHECK(!sp_model(&layout,&value)); ptr(data,0x90,(uintptr_t)records);
    ptr(model,0x70,(uintptr_t)other_api); CHECK(!sp_model(&layout,&value)); ptr(model,0x70,(uintptr_t)api);
    ptr(backend,0xF10,0); CHECK(!sp_model(&layout,&value)); ptr(backend,0xF10,(uintptr_t)api);
    ptr(backend,0xF10,(uintptr_t)other_api); CHECK(!sp_model(&layout,&value)); ptr(backend,0xF10,(uintptr_t)api);
    ptr(backend,0xF10,UINTPTR_MAX-16); ptr(model,0x70,UINTPTR_MAX-16);
    CHECK(!sp_model(&layout,&value)); ptr(backend,0xF10,(uintptr_t)api); ptr(model,0x70,(uintptr_t)api);
    ptr(services,0x50,0); CHECK(!sp_model(&layout,&value)); ptr(services,0x50,(uintptr_t)backend);
    for(unsigned phase=0;phase<8;++phase) {
        word(backend,0xF28,(int)phase); CHECK(sp_model(&layout,&value)==(phase==4));
    }
    word(backend,0xF28,4); model[0x78]=2; CHECK(!sp_model(&layout,&value)); model[0x78]=0;
    int changed=2; change_on_read((uintptr_t)api+0x38,&changed,4,1);
    CHECK(!sp_model(&layout,&value) && all_zero(&value,sizeof(value))); stop_change(); word(api,0x38,0);
    changed=123; change_on_read((uintptr_t)api+0x3C,&changed,4,1);
    CHECK(!sp_model(&layout,&value)); stop_change(); word(api,0x3C,0);
    unsigned char requested=1; change_on_read((uintptr_t)model+0x78,&requested,1,1);
    CHECK(!sp_model(&layout,&value)); stop_change(); model[0x78]=0;
    uintptr_t pointer=(uintptr_t)other_api; change_on_read((uintptr_t)model+0x70,&pointer,8,1);
    CHECK(!sp_model(&layout,&value)); stop_change(); ptr(model,0x70,(uintptr_t)api);
    change_on_read((uintptr_t)backend+0xF10,&pointer,8,1);
    CHECK(!sp_model(&layout,&value)); stop_change(); ptr(backend,0xF10,(uintptr_t)api);
    changed=3; change_on_read((uintptr_t)data+0x98,&changed,4,1);
    CHECK(!sp_model(&layout,&value)); stop_change(); word(data,0x98,2);
    changed=1463; change_on_read((uintptr_t)global_slots+0xC1968,&changed,4,1);
    CHECK(!sp_model(&layout,&value) && all_zero(&value,sizeof(value))); stop_change(); word(global_slots,0xC1968,1464);
    CHECK(private_reads==0);
    CHECK(sp_model(&layout,&value)); CHECK(!sp_submit_ready(&value));
    WCHAR speech[MAX_TESTER_SPEECH]={0},name[256]={0};
    CHECK(sp_format(&layout,&value,SP_NAME,speech) && wcsstr(speech,L"Puste"));
    fixture_pdx(model+0x58,"SyntheticProfile"); CHECK(sp_name(&value,name,256) && !wcscmp(name,L"SyntheticProfile"));
    CHECK(sp_format(&layout,&value,SP_NAME,speech) && wcsstr(speech,L"SyntheticProfile") && wcsstr(speech,L"Pole edycyjne"));
    CHECK(sp_submit_ready(&value)); CHECK(!sp_busy(&value));
    word(api,0x38,8);
    CHECK(!sp_model(&layout,&repeat) && all_zero(&repeat,sizeof(repeat)) && !sp_submit_ready(&value) && sp_busy(&value));
    word(api,0x38,-1);
    CHECK(!sp_model(&layout,&repeat) && all_zero(&repeat,sizeof(repeat)) && !sp_submit_ready(&value) && sp_busy(&value));
    word(api,0x38,0);
    for(unsigned state=1;state<=3;++state) {
        word(api,0x38,(int)state); CHECK(sp_model(&layout,&value) && sp_busy(&value) && !sp_submit_ready(&value));
    }
    word(api,0x38,0); model[0x78]=1;
    CHECK(sp_model(&layout,&value) && sp_busy(&value) && !sp_submit_ready(&value)); model[0x78]=0;
    CHECK(sp_model(&layout,&value)); word(api,0x38,2); CHECK(!sp_submit_ready(&value) && sp_busy(&value));
    uint32_t state=0; int32_t error=0;
    CHECK(sp_profile_state(&value,&state,&error) && state==2 && error==0);
    word(api,0x38,7); CHECK(sp_profile_state(&value,&state,&error) && state==7);
    /* State7 by itself reports only metadata; no request or success is inferred. */
    CHECK(sp_model(&layout,&value) && !value.requested && value.creating==7); word(api,0x38,0);
    word(api,0x3C,321); CHECK(sp_profile_state(&value,&state,&error) && state==0 && error==321);
    /* The live phase6/error-1 form is a valid idle form, not proof of a
     * successful profile write or of an outstanding request. */
    word(api,0x38,6); word(api,0x3C,-1);
    CHECK(sp_model(&layout,&value) && value.creating==6 && value.error_code==-1 && !value.requested && !sp_busy(&value));
    word(api,0x38,0); word(api,0x3C,0); CHECK(sp_model(&layout,&value));
    ptr(backend,0xF10,(uintptr_t)other_api); ptr(model,0x70,(uintptr_t)other_api);
    CHECK(!sp_current(&value,&repeat) && all_zero(&repeat,sizeof(repeat)) && !sp_submit_ready(&value));
    ptr(backend,0xF10,(uintptr_t)api); ptr(model,0x70,(uintptr_t)api);
    value.backend=(uintptr_t)other_backend;
    CHECK(!sp_current(&value,&repeat) && all_zero(&repeat,sizeof(repeat)) && sp_busy(&value) && !sp_submit_ready(&value));
    value.backend=(uintptr_t)backend;
    value.address=(uintptr_t)other_model; CHECK(!sp_current(&value,&repeat) && all_zero(&repeat,sizeof(repeat))); value.address=(uintptr_t)model;
    unsigned char digest[32],next_digest[32];
    CHECK(sp_digest(&value,digest)); fixture_pdx(model+0x58,"DifferentProfile");
    CHECK(sp_digest(&value,next_digest) && memcmp(digest,next_digest,32)); fixture_pdx(model+0x58,"SyntheticProfile");
    CHECK(sp_digest(&value,next_digest) && !memcmp(digest,next_digest,32));
    fixture_pdx(model+0x58,"\xFF"); CHECK(!sp_name(&value,name,256) && !sp_digest(&value,next_digest) && all_zero(next_digest,32));
    CHECK(!sp_format(&layout,&value,SP_NAME,speech) && !*speech); fixture_pdx(model+0x58,"SyntheticProfile");
    CHECK(sp_format(&layout,&value,SP_INFO,speech) && !wcscmp(speech,L"Synthetic public description") && !wcsstr(speech,L"Tekst"));
    CHECK(sp_format(&layout,&value,SP_ERROR,speech) && !wcscmp(speech,L"Brak komunikatu błędu."));
    model[0x78]=1; CHECK(sp_format(&layout,&value,SP_ERROR,speech) && wcsstr(speech,L"w toku")); model[0x78]=0;
    word(error_widget,0xD8,0x6020); /* No visible error with a hidden parent. */
    CHECK(!sp_format(&layout,&value,SP_ERROR,speech) && !*speech); word(error_widget,0xD8,0x6028);
    uintptr_t error_child=(uintptr_t)error_widget; float alpha[2]={1,1};
    layout.context=(uintptr_t)global; layout.root=(uintptr_t)error_parent;
    ptr(error_widget,0xE0,layout.context); ptr(error_widget,0xF0,layout.root); memcpy(error_widget+0x110,alpha,8);
    ptr(error_parent,0xE0,layout.context); ptr(error_parent,0xF8,(uintptr_t)&error_child); word(error_parent,0x104,1); memcpy(error_parent+0x110,alpha,8);
    word(error_widget,0xD8,0x6020); word(error_parent,0xD8,0x4020); fixture_pdx(error_widget+0x3C8,"Synthetic public error");
    CHECK(sp_format(&layout,&value,SP_ERROR,speech) && !wcscmp(speech,L"Synthetic public error") && !wcsstr(speech,L"Tekst"));
    alpha[0]=0; memcpy(error_widget+0x110,alpha,8); CHECK(!sp_format(&layout,&value,SP_ERROR,speech) && !*speech);
    alpha[0]=1; memcpy(error_widget+0x110,alpha,8); word(error_widget,0xD8,0x6028); word(error_parent,0xD8,0x4038);
    CHECK(sp_format(&layout,&value,SP_CREATE,speech) && wcsstr(speech,L", aktywny.") && wcsstr(speech,L"istniejącego profilu") && wcsstr(speech,L"drugim Enterem"));
    word(submit,0xD8,6); CHECK(sp_format(&layout,&value,SP_CREATE,speech) && wcsstr(speech,L"nieaktywny")); word(submit,0xD8,0);
    CHECK(sp_format(&layout,&value,SP_CANCEL,speech) && !wcscmp(speech,L"Anuluj. Przycisk."));
    CHECK(!sp_format(&layout,&value,SP_COUNT,speech) && !*speech);
    CHECK(!sp_name(NULL,name,256) && !*name); CHECK(!sp_digest(NULL,next_digest) && all_zero(next_digest,32));
    CHECK(!sp_model_at(NULL,1464,&repeat) && all_zero(&repeat,sizeof(repeat)));
    /* The second Enter can authorize a server write only for the exact
     * draft, form, navigation generation and 15-second confirmation. */
    CHECK(sp_model(&layout,&value) && sp_digest(&value,digest));
    SpUi ui={0}; ui.window=layout.window; ui.identity=value; ui.selection=SP_CREATE;
    ui.armed=TRUE; ui.armed_tick=1000; ui.generation=12;
    ui.armed_layout=layout; ui.armed_model=value; memcpy(ui.digest,digest,32);
    CHECK(sp_confirmation_matches(&ui,&layout,&value,12,1000,digest));
    CHECK(sp_confirmation_matches(&ui,&layout,&value,12,15999,digest));
    CHECK(!sp_confirmation_matches(&ui,&layout,&value,12,16000,digest));
    CHECK(!sp_confirmation_matches(&ui,&layout,&value,12,999,digest));
    CHECK(!sp_confirmation_matches(&ui,&layout,&value,13,1001,digest));
    ui.selection=SP_NAME; CHECK(!sp_confirmation_matches(&ui,&layout,&value,12,1001,digest)); ui.selection=SP_CREATE;
    SocialProfileLayout changed_layout=layout;
    changed_layout.root^=1; CHECK(!sp_confirmation_matches(&ui,&changed_layout,&value,12,1001,digest)); changed_layout=layout;
    changed_layout.context^=1; CHECK(!sp_confirmation_matches(&ui,&changed_layout,&value,12,1001,digest)); changed_layout=layout;
    changed_layout.window^=1; CHECK(!sp_confirmation_matches(&ui,&changed_layout,&value,12,1001,digest)); changed_layout=layout;
    changed_layout.edit^=1; CHECK(!sp_confirmation_matches(&ui,&changed_layout,&value,12,1001,digest));
    repeat=value; repeat.creating=7; CHECK(!sp_confirmation_matches(&ui,&layout,&repeat,12,1001,digest));
    repeat=value; repeat.requested=1; CHECK(!sp_confirmation_matches(&ui,&layout,&repeat,12,1001,digest));
    repeat=value; repeat.backend=(uintptr_t)other_backend; CHECK(!sp_confirmation_matches(&ui,&layout,&repeat,12,1001,digest));
    repeat=value; repeat.api^=1; CHECK(!sp_confirmation_matches(&ui,&layout,&repeat,12,1001,digest));
    repeat=value; repeat.address=(uintptr_t)other_model; CHECK(!sp_confirmation_matches(&ui,&layout,&repeat,12,1001,digest));
    repeat=value; repeat.records^=1; CHECK(!sp_confirmation_matches(&ui,&layout,&repeat,12,1001,digest));
    memcpy(next_digest,digest,32); next_digest[0]^=1;
    CHECK(!sp_confirmation_matches(&ui,&layout,&value,12,1001,next_digest));
    ui.armed=FALSE; CHECK(!sp_confirmation_matches(&ui,&layout,&value,12,1001,digest)); ui.armed=TRUE;
    /* Tick wrap is accepted only within the same elapsed interval. */
    ui.armed_tick=0xFFFFFFF0u;
    CHECK(sp_confirmation_matches(&ui,&layout,&value,12,20,digest));
    CHECK(!sp_confirmation_matches(&ui,&layout,&value,12,0x00003A88u,digest));
    ui.armed_tick=1000; ui.awaiting=3; ui.requested=TRUE; ui.busy=TRUE; ui.saw_inflight=TRUE; ui.deadline=61000;
    CHECK(!sp_expire_wait(&ui,60999) && ui.awaiting==3 && ui.requested && ui.busy && ui.armed);
    CHECK(sp_expire_wait(&ui,61000) && !ui.awaiting && !ui.requested && !ui.busy && !ui.saw_inflight && !ui.armed);
    CHECK(all_zero(ui.digest,32) && all_zero(&ui.armed_layout,sizeof(ui.armed_layout)) && all_zero(&ui.armed_model,sizeof(ui.armed_model)));
    CHECK(ui.window==layout.window && ui.identity.address==value.address && ui.selection==SP_CREATE);
    CHECK(!sp_expire_wait(&ui,61001));
    /* No active-window/model snapshot is needed to expire a request hidden
     * by an overlay or by a lost form. It must never retry the server write. */
    ui.window=0; ui.awaiting=3; ui.requested=TRUE; ui.busy=TRUE; ui.deadline=20;
    CHECK(!sp_expire_wait(&ui,0xFFFFFFF0u) && ui.awaiting==3 && ui.requested);
    CHECK(!sp_expire_wait(&ui,19) && ui.awaiting==3 && ui.requested);
    CHECK(sp_expire_wait(&ui,20) && !ui.awaiting && !ui.requested && !ui.busy && !ui.window);
    ui.awaiting=2; ui.requested=FALSE; ui.deadline=2000;
    CHECK(!sp_expire_wait(&ui,1999) && ui.awaiting==2 && !ui.requested);
    CHECK(sp_expire_wait(&ui,2000) && !ui.awaiting && !ui.requested);
    ui.busy=TRUE; ui.deadline=2000;
    CHECK(!sp_expire_wait(&ui,2001) && ui.busy); /* No locally dispatched wait. */
    CHECK(InterlockedCompareExchange(&activation_phase,0,0)==ACT_IDLE && activation_request.token==0);
    SecureZeroMemory(&ui,sizeof(ui));
    SecureZeroMemory(model,sizeof(model)); SecureZeroMemory(&value,sizeof(value)); SecureZeroMemory(&repeat,sizeof(repeat));
    SecureZeroMemory(name,sizeof(name)); SecureZeroMemory(speech,sizeof(speech)); SecureZeroMemory(digest,sizeof(digest)); SecureZeroMemory(next_digest,sizeof(next_digest));
    printf("SOCIAL_PROFILE_SELFTEST checks=%u PASS; metadata excludes name; no EU5/NVDA/SDK commands/network\n",checks);
    return 0;
}
