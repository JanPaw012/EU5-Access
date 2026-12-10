/* Synthetic menu-account branches, identity changes and stable menu IDs.
 * Reads only this process's fixture. No game, account command or speech. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t fixture_base,change_address;
static SIZE_T change_size;
static unsigned change_reads,change_after;
static unsigned char change_value[8];
static uintptr_t watched_caption[2];
static unsigned caption_payload_reads;
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t start=(uintptr_t)address;
    for(unsigned i=0;i<2;++i) if(watched_caption[i] &&
        ((start>=watched_caption[i] && start-watched_caption[i]<16u) ||
         (start<watched_caption[i] && watched_caption[i]-start<size))) ++caption_payload_reads;
    BOOL ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && (uintptr_t)address==change_address && size==change_size && ++change_reads==change_after)
        memcpy((void *)change_address,change_value,size);
    return ok;
}
#define GetModuleHandleW(x) ((HMODULE)fixture_base)
#define ReadProcessMemory fixture_read
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static unsigned char module_slots[0x8443E70u-0x8382498u+8],global[0x200],services[0x60],backend[0xF40],wrong_backend[0xF40];
static unsigned char nodes[64][0x500],controller[0x40],other_controller[0x40],data[0xB0],records[128];
static uintptr_t children[64][8];
static unsigned node_count,root,layer,panel,widget,status,buttons,create_button,create_text,login_button,login_text;
static unsigned profile_button,profile_text,logout_button,logout_text;
static void ptr(unsigned char *a,unsigned off,uintptr_t value) { memcpy(a+off,&value,8); }
static void word(unsigned char *a,unsigned off,int value) { memcpy(a+off,&value,4); }
static uintptr_t address(unsigned node) { return (uintptr_t)nodes[node]; }
static unsigned node(unsigned rva,const char *name) {
    unsigned id=node_count++; if(id>=64) abort();
    ptr(nodes[id],0,fixture_base+rva); ptr(nodes[id],0xF8,(uintptr_t)children[id]);
    strcpy((char *)nodes[id]+0x198,name); return id;
}
static void attach(unsigned parent,unsigned child,unsigned one_based) {
    unsigned count; memcpy(&count,nodes[parent]+0x104,4);
    if(!one_based || one_based>8) abort();
    while(count<one_based) {
        unsigned filler=node(WIDGET_VTABLE_RVA,"fixture_filler");
        children[parent][count++]=address(filler); ptr(nodes[filler],0xF0,address(parent));
    }
    children[parent][one_based-1]=address(child); ptr(nodes[child],0xF0,address(parent)); word(nodes[parent],0x104,(int)count);
}
static unsigned path_child(unsigned parent,unsigned slot,const char *name,unsigned rva) {
    unsigned id=node(rva,name); attach(parent,id,slot); return id;
}
static void signed_out(void) {
    fixture_pdx(nodes[status]+0x3C8,"Nie zalogowano się"); word(backend,0xF28,0);
    word(nodes[create_button],0xD8,0); word(nodes[login_button],0xD8,0);
    word(nodes[create_text],0xD8,0x4020); word(nodes[login_text],0xD8,0x4020);
    word(nodes[profile_button],0xD8,0x1E); word(nodes[logout_button],0xD8,0x1E);
    word(nodes[profile_text],0xD8,0x402A); word(nodes[logout_text],0xD8,0x402A);
}
static void signed_in(void) {
    fixture_pdx(nodes[status]+0x3C8,"fixture***@example.invalid"); word(backend,0xF28,4);
    word(nodes[widget],0xD8,0x4020); word(nodes[status],0xD8,0x4000);
    word(nodes[create_button],0xD8,0x1E); word(nodes[login_button],0xD8,0x1E);
    word(nodes[create_text],0xD8,0x402A); word(nodes[login_text],0xD8,0x402A);
    word(nodes[profile_button],0xD8,0); word(nodes[logout_button],0xD8,0);
    word(nodes[profile_text],0xD8,0x4020); word(nodes[logout_text],0xD8,0x4020);
}
static void fixture(void) {
    ZeroMemory(module_slots,sizeof(module_slots)); ZeroMemory(global,sizeof(global)); ZeroMemory(services,sizeof(services));
    ZeroMemory(backend,sizeof(backend)); ZeroMemory(nodes,sizeof(nodes)); ZeroMemory(children,sizeof(children));
    ZeroMemory(controller,sizeof(controller)); ZeroMemory(other_controller,sizeof(other_controller));
    ZeroMemory(data,sizeof(data)); ZeroMemory(records,sizeof(records)); node_count=0;
    fixture_base=(uintptr_t)module_slots-0x8382498u;
    ptr(module_slots,0,(uintptr_t)global); ptr(global,0x198,(uintptr_t)services); ptr(services,0x50,(uintptr_t)backend);
    word(module_slots,0x8443E70u-0x8382498u,1462);
    root=node(WIDGET_VTABLE_RVA,"_root_"); layer=path_child(root,1,"_layer_",WIDGET_VTABLE_RVA);
    panel=path_child(layer,1,"mainmenu_panel",UBER_WIDGET_VTABLE_RVA);
    unsigned first=path_child(panel,4,"fixture_path_1",WIDGET_VTABLE_RVA);
    unsigned second=path_child(first,4,"fixture_path_2",WIDGET_VTABLE_RVA);
    unsigned third=path_child(second,3,"fixture_path_3",WIDGET_VTABLE_RVA);
    widget=path_child(third,2,"account_test",UBER_WIDGET_VTABLE_RVA);
    unsigned body=path_child(widget,4,"fixture_body",WIDGET_VTABLE_RVA);
    unsigned row=path_child(body,2,"fixture_status_row",WIDGET_VTABLE_RVA);
    status=path_child(row,2,"login_status",TEXT_VTABLE_RVA);
    buttons=path_child(body,3,"fixture_buttons",WIDGET_VTABLE_RVA);
    create_button=path_child(buttons,1,"fixture_create",BUTTON_VTABLE_RVA);
    login_button=path_child(buttons,2,"fixture_login",BUTTON_VTABLE_RVA);
    profile_button=path_child(buttons,3,"fixture_profile",BUTTON_VTABLE_RVA);
    logout_button=path_child(buttons,4,"fixture_logout",BUTTON_VTABLE_RVA);
    create_text=path_child(create_button,1,"fixture_caption",TEXT_VTABLE_RVA);
    login_text=path_child(login_button,1,"fixture_caption",TEXT_VTABLE_RVA);
    profile_text=path_child(profile_button,1,"fixture_caption",TEXT_VTABLE_RVA);
    logout_text=path_child(logout_button,1,"fixture_caption",TEXT_VTABLE_RVA);
    fixture_pdx(nodes[create_text]+0x3C8,"Stwórz konto"); fixture_pdx(nodes[login_text]+0x3C8,"Zaloguj się");
    fixture_pdx(nodes[profile_text]+0x3C8,"Profil społeczny"); fixture_pdx(nodes[logout_text]+0x3C8,"Wyloguj się");
    ptr(nodes[widget],0xE8,(uintptr_t)data); ptr(data,0x90,(uintptr_t)records); word(data,0x98,2); word(data,0x9C,1);
    ptr(records,0,(uintptr_t)controller); records[0x30]=1; word(records,0x38,1462);
    ptr(controller,0,(uintptr_t)backend); ptr(controller,0x10,address(widget));
    ptr(other_controller,0,(uintptr_t)backend); ptr(other_controller,0x10,address(widget)); signed_out();
}
static void change_on_read(uintptr_t at,const void *value,SIZE_T size,unsigned after) {
    change_address=at; change_size=size; change_reads=0; change_after=after; memcpy(change_value,value,size);
}
static void stop_change(void) { change_address=0; SecureZeroMemory(change_value,sizeof(change_value)); }
static BOOL all_zero(const void *p,size_t length) {
    const unsigned char *bytes=p; for(size_t i=0;i<length;++i) if(bytes[i]) return FALSE; return TRUE;
}
int main(void) {
    fixture(); MenuAccount saved,current; WCHAR labels[3][64]; uintptr_t owner,array,service;
    CHECK(menu_account_resolve(address(panel),&saved,labels) && saved.state==MENU_ACCOUNT_SIGNED_OUT && !wcscmp(labels[0],L"Nie zalogowano się"));
    CHECK(saved.create_button==address(create_button) && saved.login_button==address(login_button) && !saved.profile_button && !saved.logout_button && !saved.controller && !saved.backend);
    CHECK(menu_account_read(&saved,labels));
    /* Existing signed-out recognition deliberately does not claim SDK auth. */
    word(module_slots,0x8443E70u-0x8382498u,0); CHECK(menu_account_read(&saved,labels)); word(module_slots,0x8443E70u-0x8382498u,1462);
    signed_in(); CHECK(!menu_account_read(&saved,labels) && all_zero(labels,sizeof(labels)));
    CHECK(menu_account_resolve(address(panel),&saved,labels) && saved.state==MENU_ACCOUNT_SIGNED_IN && !wcscmp(labels[0],L"fixture***@example.invalid"));
    CHECK(saved.profile_button==address(profile_button) && saved.logout_button==address(logout_button) && saved.controller==(uintptr_t)controller && saved.backend==(uintptr_t)backend);
    CHECK(!wcscmp(labels[1],L"Profil społeczny") && !wcscmp(labels[2],L"Wyloguj się") && menu_account_read(&saved,labels));
    fixture_pdx(nodes[create_text]+0x3C8,""); fixture_pdx(nodes[login_text]+0x3C8,"");
    CHECK(menu_account_resolve(address(panel),&current,labels) && current.state==MENU_ACCOUNT_SIGNED_IN &&
          !wcscmp(labels[1],L"Profil społeczny") && !wcscmp(labels[2],L"Wyloguj się"));
    /* The signed-in branch must not even attempt the unused text headers;
     * corrupt payloads must not affect a valid typed signed-in surface. */
    memset(nodes[create_text]+0x3C8,0xFF,16); memset(nodes[login_text]+0x3C8,0xFF,16);
    watched_caption[0]=address(create_text)+0x3C8; watched_caption[1]=address(login_text)+0x3C8; caption_payload_reads=0;
    CHECK(menu_account_resolve(address(panel),&current,labels) && menu_account_read(&saved,labels) &&
          !wcscmp(labels[1],L"Profil społeczny") && !wcscmp(labels[2],L"Wyloguj się"));
    CHECK(caption_payload_reads==0);
    signed_out(); CHECK(!menu_account_resolve(address(panel),&current,labels) && caption_payload_reads>0 && all_zero(labels,sizeof(labels)));
    fixture_pdx(nodes[create_text]+0x3C8,""); fixture_pdx(nodes[login_text]+0x3C8,"Zaloguj się");
    CHECK(!menu_account_resolve(address(panel),&current,labels) && all_zero(&current,sizeof(current)) && all_zero(labels,sizeof(labels)));
    fixture_pdx(nodes[create_text]+0x3C8,"Stwórz konto"); fixture_pdx(nodes[login_text]+0x3C8,"");
    CHECK(!menu_account_resolve(address(panel),&current,labels));
    fixture_pdx(nodes[create_text]+0x3C8,"Wrong create"); fixture_pdx(nodes[login_text]+0x3C8,"Zaloguj się");
    CHECK(!menu_account_resolve(address(panel),&current,labels));
    fixture_pdx(nodes[create_text]+0x3C8,"Stwórz konto"); fixture_pdx(nodes[login_text]+0x3C8,"Wrong login");
    CHECK(!menu_account_resolve(address(panel),&current,labels));
    fixture_pdx(nodes[login_text]+0x3C8,"Zaloguj się");
    CHECK(menu_account_resolve(address(panel),&current,labels) && current.state==MENU_ACCOUNT_SIGNED_OUT &&
          !wcscmp(labels[1],L"Stwórz konto") && !wcscmp(labels[2],L"Zaloguj się"));
    watched_caption[0]=watched_caption[1]=0; signed_in(); CHECK(menu_account_read(&saved,labels));
    /* Both independently measured full pairs are allowed. Cross-pair and
     * per-control mixtures are transient/unknown states, not a new layout. */
    word(nodes[create_button],0xD8,0x18); word(nodes[login_button],0xD8,0x18);
    word(nodes[create_text],0xD8,0x4028); word(nodes[login_text],0xD8,0x4028);
    CHECK(menu_account_read(&saved,labels) && menu_account_resolve(address(panel),&current,labels) && current.state==MENU_ACCOUNT_SIGNED_IN);
    fixture_pdx(nodes[create_text]+0x3C8,""); fixture_pdx(nodes[login_text]+0x3C8,"");
    CHECK(menu_account_read(&saved,labels) && !wcscmp(labels[1],L"Profil społeczny") && !wcscmp(labels[2],L"Wyloguj się"));
    fixture_pdx(nodes[create_text]+0x3C8,"Stwórz konto"); fixture_pdx(nodes[login_text]+0x3C8,"Zaloguj się");
    word(nodes[create_text],0xD8,0x402A);
    CHECK(!menu_account_resolve(address(panel),&current,labels) && all_zero(&current,sizeof(current)) && all_zero(labels,sizeof(labels)));
    word(nodes[create_text],0xD8,0x4028); word(nodes[login_button],0xD8,0x1E); word(nodes[login_text],0xD8,0x402A);
    CHECK(!menu_account_resolve(address(panel),&current,labels) && all_zero(labels,sizeof(labels)));
    word(nodes[login_button],0xD8,0x18); word(nodes[login_text],0xD8,0x4028); word(nodes[create_button],0xD8,0x1A);
    CHECK(!menu_account_resolve(address(panel),&current,labels));
    word(nodes[create_button],0xD8,0x18); word(nodes[login_text],0xD8,0x402C);
    CHECK(!menu_account_resolve(address(panel),&current,labels));
    word(nodes[login_text],0xD8,0x4028); CHECK(menu_account_read(&saved,labels));
    signed_in(); CHECK(menu_account_read(&saved,labels));
    fixture_pdx(nodes[status]+0x3C8,"Synthetic Profile"); CHECK(menu_account_read(&saved,labels) && !wcscmp(labels[0],L"Synthetic Profile"));
    fixture_pdx(nodes[status]+0x3C8,"fixture***@example.invalid");
    int phase=-1; CHECK(menu_account_backend_phase(saved.backend,&phase) && phase==4);
    CHECK(!menu_account_backend_phase((uintptr_t)wrong_backend,&phase));
    word(backend,0xF28,0); CHECK(menu_account_backend_phase(saved.backend,&phase) && phase==0);
    CHECK(!menu_account_resolve(address(panel),&current,labels) && all_zero(&current,sizeof(current)) && all_zero(labels,sizeof(labels))); word(backend,0xF28,4);
    word(backend,0xF28,2); CHECK(!menu_account_resolve(address(panel),&current,labels)); word(backend,0xF28,4);
    word(module_slots,0x8443E70u-0x8382498u,1461); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); word(module_slots,0x8443E70u-0x8382498u,1462);
    records[0x30]=2; CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); records[0x30]=1;
    word(records,0x38,1461); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); word(records,0x38,1462);
    ptr(controller,0x10,address(panel)); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); ptr(controller,0x10,address(widget));
    ptr(controller,0,(uintptr_t)wrong_backend); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); ptr(controller,0,(uintptr_t)backend);
    ptr(services,0x50,(uintptr_t)wrong_backend); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); ptr(services,0x50,(uintptr_t)backend);
    memcpy(records+64,records,64); word(data,0x9C,2); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); word(data,0x9C,1);
    word(data,0x9C,33); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); word(data,0x9C,1);
    word(data,0x9C,-1); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); word(data,0x9C,1);
    word(data,0x98,0); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); word(data,0x98,2);
    word(data,0x98,4097); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); word(data,0x98,2);
    ptr(data,0x90,UINTPTR_MAX-32); CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); ptr(data,0x90,(uintptr_t)records);
    int changed=3; change_on_read((uintptr_t)backend+0xF28,&changed,4,1);
    CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); stop_change(); word(backend,0xF28,4);
    change_on_read((uintptr_t)backend+0xF28,&changed,4,1); CHECK(!menu_account_backend_phase(saved.backend,&phase)); stop_change(); word(backend,0xF28,4);
    uintptr_t changed_pointer=(uintptr_t)other_controller; change_on_read((uintptr_t)records,&changed_pointer,8,1);
    CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); stop_change(); ptr(records,0,(uintptr_t)controller);
    changed=2; change_on_read((uintptr_t)data+0x9C,&changed,4,1);
    CHECK(!menu_account_signed_in_model(address(widget),&owner,&array,&service)); stop_change(); word(data,0x9C,1);
    changed_pointer=(uintptr_t)wrong_backend; change_on_read((uintptr_t)services+0x50,&changed_pointer,8,1);
    CHECK(!menu_account_backend_phase(saved.backend,&phase)); stop_change(); ptr(services,0x50,(uintptr_t)backend);
    ptr(records,0,(uintptr_t)other_controller); CHECK(!menu_account_read(&saved,labels) && all_zero(labels,sizeof(labels))); ptr(records,0,(uintptr_t)controller);
    word(nodes[profile_button],0xD8,2); CHECK(!menu_account_resolve(address(panel),&current,labels)); word(nodes[profile_button],0xD8,0);
    word(nodes[create_button],0xD8,0); CHECK(!menu_account_resolve(address(panel),&current,labels)); word(nodes[create_button],0xD8,0x1E);
    word(nodes[logout_text],0xD8,0x402A); CHECK(!menu_account_resolve(address(panel),&current,labels)); word(nodes[logout_text],0xD8,0x4020);
    ptr(nodes[logout_text],0xF0,address(profile_button)); CHECK(!menu_account_resolve(address(panel),&current,labels)); ptr(nodes[logout_text],0xF0,address(logout_button));
    children[buttons][2]=address(logout_button); children[buttons][3]=address(profile_button); CHECK(!menu_account_resolve(address(panel),&current,labels)); children[buttons][2]=address(profile_button); children[buttons][3]=address(logout_button);
    fixture_pdx(nodes[profile_text]+0x3C8,"Other caption"); CHECK(!menu_account_resolve(address(panel),&current,labels)); fixture_pdx(nodes[profile_text]+0x3C8,"Profil społeczny");
    fixture_pdx(nodes[status]+0x3C8,""); CHECK(!menu_account_resolve(address(panel),&current,labels));
    fixture_pdx(nodes[status]+0x3C8,"  "); CHECK(!menu_account_resolve(address(panel),&current,labels));
    fixture_pdx(nodes[status]+0x3C8,"Synthetic\nProfile"); CHECK(!menu_account_resolve(address(panel),&current,labels));
    fixture_pdx(nodes[status]+0x3C8,"1234567890123456789012345678901234567890123456789012345678901234567890"); CHECK(!menu_account_resolve(address(panel),&current,labels));
    fixture_pdx(nodes[status]+0x3C8,"fixture***@example.invalid"); CHECK(menu_account_read(&saved,labels));
    signed_out(); CHECK(!menu_account_read(&saved,labels) && all_zero(labels,sizeof(labels)));
    CHECK(menu_account_resolve(address(panel),&current,labels) && current.state==MENU_ACCOUNT_SIGNED_OUT && !current.profile_button && !current.logout_button && !current.controller && !current.backend && !wcscmp(labels[1],L"Stwórz konto") && !wcscmp(labels[2],L"Zaloguj się"));
    ptr(nodes[widget],0xF0,0); CHECK(!menu_account_resolve(address(panel),&current,labels) && all_zero(&current,sizeof(current)) && all_zero(labels,sizeof(labels)));
    fixture();
    Menu menu={0}; menu.count=MENU_COUNT; for(unsigned i=0;i<MENU_COUNT;++i) menu.order[i]=i;
    MenuEntries entries,other; WCHAR menu_labels[MENU_COUNT][64]={{0}},speech[MAX_TESTER_SPEECH];
    CHECK(menu_entries_build(&menu,TRUE,TRUE,TRUE,0,&entries) && entries.count==13 && menu_entries_index_of(&entries,13)<0);
    CHECK(menu_entries_build(&menu,TRUE,TRUE,TRUE,1,&entries) && entries.count==16 && entries.ids[11]==13 && entries.ids[12]==14 && entries.ids[13]==15);
    CHECK(menu_entries_build(&menu,TRUE,TRUE,TRUE,2,&other) && other.count==16 && other.ids[11]==13 && other.ids[12]==16 && other.ids[13]==17);
    CHECK(menu_entries_index_of(&other,14)<0 && menu_entries_index_of(&other,15)<0 && !menu_entries_same(&entries,&other));
    CHECK(menu_entries_reconcile(&other,13,11)==11 && menu_entries_reconcile(&other,14,12)==12 && other.ids[12]==16);
    CHECK(menu_entries_reconcile(&entries,17,13)==13 && entries.ids[13]==15);
    CHECK(!menu_entries_build(&menu,TRUE,TRUE,TRUE,3,&other) && all_zero(&other,sizeof(other)));
    menu.order[1]=0; CHECK(!menu_entries_build(&menu,TRUE,TRUE,TRUE,2,&other) && all_zero(&other,sizeof(other))); menu.order[1]=1;
    menu.order[1]=MENU_COUNT; CHECK(!menu_entries_build(&menu,TRUE,TRUE,TRUE,2,&other)); menu.order[1]=1;
    menu.count=MENU_COUNT+1; CHECK(!menu_entries_build(&menu,TRUE,TRUE,TRUE,2,&other)); menu.count=MENU_COUNT;
    CHECK(menu_entries_build(&menu,FALSE,FALSE,FALSE,2,&other) && other.count==13 && other.missing_info==3);
    signed_in(); CHECK(menu_account_resolve(address(panel),&current,labels));
    CHECK(menu_entries_format(&other,10,menu_labels,labels,L"",L"",L"",FALSE,FALSE,0,speech,MAX_TESTER_SPEECH) && wcsstr(speech,L"Konto: fixture***@example.invalid") && wcsstr(speech,L"Informacja") && !wcsstr(speech,L"Nazwa profilu"));
    CHECK(menu_entries_format(&other,11,menu_labels,labels,L"",L"",L"",FALSE,FALSE,0,speech,MAX_TESTER_SPEECH) && wcsstr(speech,L"Profil społeczny") && wcsstr(speech,L"Przycisk"));
    CHECK(menu_entries_format(&other,12,menu_labels,labels,L"",L"",L"",FALSE,FALSE,0,speech,MAX_TESTER_SPEECH) && wcsstr(speech,L"Wyloguj się") && wcsstr(speech,L"Przycisk"));
    CHECK(!menu_entries_format(&other,13,menu_labels,labels,L"",L"",L"",FALSE,FALSE,0,speech,MAX_TESTER_SPEECH));
    CHECK(!menu_entries_format(&other,11,menu_labels,NULL,L"",L"",L"",FALSE,FALSE,0,speech,MAX_TESTER_SPEECH));
    other.ids[11]=MENU_ENTRY_CAPACITY; CHECK(!menu_entries_format(&other,11,menu_labels,labels,L"",L"",L"",FALSE,FALSE,0,speech,MAX_TESTER_SPEECH));
    other.count=MENU_ENTRY_CAPACITY+1; CHECK(menu_entries_index_of(&other,13)<0 && menu_entries_reconcile(&other,13,10)<0);
    SecureZeroMemory(labels,sizeof(labels)); SecureZeroMemory(speech,sizeof(speech)); SecureZeroMemory(nodes,sizeof(nodes));
    printf("MENU_ACCOUNT_SELFTEST checks=%u PASS; synthetic memory only, no game/account commands/speech\n",checks); return 0;
}
