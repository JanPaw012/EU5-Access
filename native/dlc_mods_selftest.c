/* Reuse only the synthetic graph helpers, never the original test run. */
#define main unused_ng_test_main
#include "new_game_binding_selftest.c"
#undef main
static DlcModsSnapshot dm_fixture(NgBindingFixture *f) {
    fixture_init(f);
    ptr(f->expression[NG_CLOSE],0x40,fixture_base+0xF09870u);
    DlcModsSnapshot s={0};s.button=(uintptr_t)f->button[NG_CLOSE];s.panel=f->layout.panel;
    s.context=f->layout.context;s.root=f->layout.root;s.front_model=f->model.address;s.type=f->model.type;
    s.data=f->model.data;s.records=f->model.records;s.record=f->model.record;s.record_count=f->model.record_count;
    s.mods=(uintptr_t)f->row[0];s.window=(uintptr_t)f->window;return s;
}
#define DM_REJECT() do {CHECK(!dm_binding(&s));s=dm_fixture(&f);} while(0)
static DmcDocument dmc_fixture(NgBindingFixture *f) {
    DmcDocument d={0};d.snapshot=dm_fixture(f);d.snapshot.open=TRUE;d.loaded=TRUE;
    d.type=registered_type;d.header[0]=(uintptr_t)f->button[NG_CLOSE];d.snapshot.mods=f->model.address;
    unsigned char *anc[]={f->button[NG_CLOSE],f->row[0],f->row[1],f->window,f->panel,f->layer,f->root};
    const float alpha[2]={1,1};for(unsigned i=0;i<7;++i)memcpy(anc[i]+0x110,alpha,8);
    typed_data(f->window,f->data[6],f->record[6],TRUE,f->model.address);
    unsigned char *e=f->expression[NG_CLOSE];ptr(e,0x40,fixture_base+0x3542520u);word(e,0x58,-1);word(e,0x64,-1);
    vec(e,0xB8,0,0);vec(e,0x18,(uintptr_t)f->extra_record,1);word(f->extra_record,4,1);ptr(f->extra_record,8,fixture_base+0x35423C0u);
    ZeroMemory(f->extra_literal,48);ptr(f->extra_literal,0,fixture_base+0x75C46C8u);memcpy(f->extra_literal+8,"dlcs",4);f->extra_literal[23]=4;
    vec(e,0xA0,(uintptr_t)f->extra_literal,1);return d;
}
#define DMC_REJECT() do {CHECK(!dmc_category_binding(&d,0));d=dmc_fixture(&f);} while(0)
static void dme_checks(void) {
    NgBindingFixture f;DmcDocument d=dmc_fixture(&f);DmeBinding b;
    registered_type=d.type=167;word(f.record[6],0x38,167);word(f.dependency[NG_CLOSE],0,167);
    d.footer[0]=(uintptr_t)f.button[NG_CLOSE];ptr(f.expression[NG_CLOSE],0x40,fixture_base+0x2B7FF40u);
    word(f.expression[NG_CLOSE],0x58,167);word(f.expression[NG_CLOSE],0x64,0);
    vec(f.expression[NG_CLOSE],0x18,0,0);vec(f.expression[NG_CLOSE],0xA0,0,0);vec(f.expression[NG_CLOSE],0xB8,(uintptr_t)f.dependency[NG_CLOSE],1);
    CHECK(dme_binding_sample(&d,DME_SAVE,NULL,&b));CHECK(dme_binding(&d,DME_SAVE,NULL));
    ptr(f.expression[NG_CLOSE],0x40,fixture_base+0x2B7FF00u);CHECK(!dme_binding(&d,DME_SAVE,NULL));
    d.footer[1]=d.footer[0];CHECK(dme_binding(&d,DME_APPLY,NULL));
    ptr(f.expression[NG_CLOSE],0x40,fixture_base+0x2B7FF40u);CHECK(!dme_binding(&d,DME_APPLY,NULL));
    ptr(f.expression[NG_CLOSE],0x40,fixture_base+0x2B7FF40u);
    vec(f.action[NG_CLOSE],0,(uintptr_t)f.callback_record[NG_CLOSE],2);CHECK(!dme_binding(&d,DME_SAVE,NULL));
    vec(f.action[NG_CLOSE],0,(uintptr_t)f.callback_record[NG_CLOSE],1);
    ptr(f.callback[NG_CLOSE],8,(uintptr_t)f.button[0]);CHECK(!dme_binding(&d,DME_SAVE,NULL));ptr(f.callback[NG_CLOSE],8,d.footer[0]);
    vec(f.button[NG_CLOSE],0x310,(uintptr_t)f.callback_record[NG_CLOSE],1);CHECK(!dme_binding(&d,DME_SAVE,NULL));vec(f.button[NG_CLOSE],0x310,0,0);
    ptr(f.manager[NG_CLOSE],0x170,(uintptr_t)f.extra_record);CHECK(!dme_binding(&d,DME_SAVE,NULL));ptr(f.manager[NG_CLOSE],0x170,0);
    unsigned char changed=0x7F;change_on_read((uintptr_t)f.action[NG_CLOSE]+0xD0,&changed,1,1);CHECK(!dme_binding(&d,DME_SAVE,NULL));stop_change();
    /* Compiler nodes are separately typed: wrong implicit parent/getter or
     * argument dependency must never open/create an unrelated object. */
    unsigned char e[0xD0]={0},nodes[192]={0},args[32]={0},deps[16]={0};DmeExpression x;
    vec(e,0,(uintptr_t)nodes,2);vec(e,0xB8,(uintptr_t)deps,2);word(deps,0,38);word(deps,8,167);
    unsigned char literal[48]={0};char child_name[]="create_playset_editbox";
    ptr(literal,0,fixture_base+0x75C46C8u);ptr(literal,8,(uintptr_t)child_name);
    word(literal,16,(int)strlen(child_name));word(literal,20,0x80000000u|(unsigned)sizeof(child_name));
    vec(e,0xA0,(uintptr_t)literal,1);
    word(e,0x34,2);word(e,0x38,3);ptr(e,0x40,fixture_base+0x2B7F6A0u);word(e,0x58,167);word(e,0x64,1);
    vec(nodes,0,(uintptr_t)args,1);word(nodes,0x20,1);ptr(nodes,0x28,fixture_base+0x3104300u);word(nodes,0x40,38);word(nodes,0x48,1);
    word(args,4,1);ptr(args,8,fixture_base+0x31041D0u);
    word(nodes+96,0x1C,1);word(nodes+96,0x20,2);ptr(nodes+96,0x28,fixture_base+0x316BA10u);
    word(nodes+96,0x40,-1);nodes[96+0x44]=1;word(nodes+96,0x48,2);word(nodes+96,0x4C,-1);
    const uint32_t create_deps[]={38,167};CHECK(dme_expression((uintptr_t)e,0x2B7F6A0u,167,2,1,2,0,create_deps,2,&x));
    ptr(args,8,fixture_base+0x31042E0u);CHECK(!dme_expression((uintptr_t)e,0x2B7F6A0u,167,2,1,2,0,create_deps,2,&x));ptr(args,8,fixture_base+0x31041D0u);
    word(nodes+96,0x4C,0);CHECK(!dme_expression((uintptr_t)e,0x2B7F6A0u,167,2,1,2,0,create_deps,2,&x));word(nodes+96,0x4C,-1);
    child_name[0]='x';CHECK(!dme_expression((uintptr_t)e,0x2B7F6A0u,167,2,1,2,0,create_deps,2,&x));child_name[0]='c';
    word(literal,0x28,1);CHECK(!dme_expression((uintptr_t)e,0x2B7F6A0u,167,2,1,2,0,create_deps,2,&x));word(literal,0x28,0);
    vec(e,0xA0,0,0);CHECK(!dme_expression((uintptr_t)e,0x2B7F6A0u,167,2,1,2,0,create_deps,2,&x));
    /* ID50 is not the pointer/metadata at offset0. Typed entries20 must
     * belong to the selected playset; duplicates/missing IDs fail closed. */
    unsigned char local[0x140]={0},entry[0x48]={0};uintptr_t entries[2]={(uintptr_t)entry,(uintptr_t)entry};BOOL selected=FALSE;
    d.local_array=(uintptr_t)local;d.local_count=1;d.id=12;d.mod_array=(uintptr_t)entries;d.mod_count=1;
    ptr(local,0,UINTPTR_MAX);word(local,0x50,9);ptr(entry,0,fixture_base+0x6507EC0u);word(entry,0x18,9);word(entry,0x20,12);
    CHECK(dmc_mod_selected(&d,(uintptr_t)local,&selected) && selected);
    word(entry,0x18,10);CHECK(dmc_mod_selected(&d,(uintptr_t)local,&selected) && !selected);word(entry,0x18,9);
    d.mod_count=2;CHECK(!dmc_mod_selected(&d,(uintptr_t)local,&selected));d.mod_count=1;
    word(entry,0x20,13);CHECK(!dmc_mod_selected(&d,(uintptr_t)local,&selected));word(entry,0x20,12);
    ptr(entry,0,fixture_base+0x6507EC8u);CHECK(!dmc_mod_selected(&d,(uintptr_t)local,&selected));
    unsigned char controller[0x160]={0},front[3][0xA8]={{0}},backend[0x100]={0},back[3][0x70]={{0}};DmePlaysets p;
    d.snapshot.mods=(uintptr_t)controller;d.backend=(uintptr_t)backend;d.loaded=TRUE;
    vec(controller,0xC0,(uintptr_t)front,3);vec(backend,0xC0,(uintptr_t)back,3);word(backend,0xF0,12);
    for(unsigned i=0;i<3;++i){word(front[i],0x68,i?11+(int)i:1);word(back[i],0x1C,i?11+(int)i:1);}
    memcpy(back[1],"Set one",7);back[1][15]=7;memcpy(back[2],"Set two",7);back[2][15]=7;
    CHECK(dme_playsets(&d,&p) && p.count==2 && p.id[0]==12 && p.id[1]==13);
    controller[0x148]=1;CHECK(!dme_playsets(&d,&p));controller[0x148]=0;
    word(back[2],0x1C,12);CHECK(!dme_playsets(&d,&p));word(back[2],0x1C,13);
    word(front[2],0x68,12);CHECK(!dme_playsets(&d,&p));word(front[2],0x68,13);
    vec(backend,0xC0,(uintptr_t)back,2);CHECK(!dme_playsets(&d,&p));SecureZeroMemory(&p,sizeof(p));
}
static void dap_checks(void) {
    CHECK(dap_transition_menu(TRUE,TRUE,TRUE,LOADING_PHASE_ACTIVE));
    CHECK(dap_transition_menu(TRUE,TRUE,TRUE,LOADING_PHASE_READY));
    CHECK(dap_transition_menu(TRUE,TRUE,TRUE,LOADING_PHASE_ABSENT));
    CHECK(!dap_transition_menu(TRUE,TRUE,TRUE,LOADING_PHASE_UNKNOWN));
    CHECK(!dap_transition_menu(FALSE,TRUE,TRUE,LOADING_PHASE_ACTIVE));
    CHECK(!dap_transition_menu(TRUE,FALSE,TRUE,LOADING_PHASE_ACTIVE));
    CHECK(!dap_transition_menu(TRUE,TRUE,FALSE,LOADING_PHASE_ACTIVE));
    CHECK(!dap_transition_menu(TRUE,TRUE,TRUE,(LoadingPhase)4));
    /* Rebuilding backend catalogs must not silence a confirmed GUI menu.
     * Neither a loading banner nor an unconfirmed model proves completion. */
    CHECK(dap_menu_phase(TRUE,TRUE,TRUE,LOADING_PHASE_ACTIVE,TRUE,FALSE,FALSE,TRUE)==DAP_MENU_READONLY);
    CHECK(dap_menu_phase(TRUE,TRUE,TRUE,LOADING_PHASE_READY,FALSE,FALSE,FALSE,TRUE)==DAP_MENU_READONLY);
    CHECK(dap_menu_phase(TRUE,TRUE,TRUE,LOADING_PHASE_ABSENT,TRUE,TRUE,FALSE,TRUE)==DAP_MENU_READONLY);
    CHECK(dap_menu_phase(TRUE,TRUE,TRUE,LOADING_PHASE_READY,TRUE,FALSE,TRUE,TRUE)==DAP_MENU_READONLY);
    CHECK(dap_menu_phase(TRUE,TRUE,TRUE,LOADING_PHASE_READY,TRUE,FALSE,FALSE,FALSE)==DAP_MENU_READONLY);
    CHECK(dap_menu_phase(TRUE,TRUE,TRUE,LOADING_PHASE_ABSENT,TRUE,FALSE,FALSE,TRUE)==DAP_MENU_COMPLETE);
    CHECK(dap_menu_phase(FALSE,TRUE,TRUE,LOADING_PHASE_ABSENT,TRUE,FALSE,FALSE,TRUE)==DAP_MENU_BLOCKED);
    CHECK(dap_menu_phase(TRUE,FALSE,TRUE,LOADING_PHASE_READY,TRUE,FALSE,FALSE,TRUE)==DAP_MENU_BLOCKED);
    unsigned char controller[0x160]={0},playset[0xA8]={0},backend[0x100]={0};
    DmcDocument d={0};d.id=12;d.snapshot.mods=(uintptr_t)controller;d.playset=(uintptr_t)playset;
    d.backend=(uintptr_t)backend;d.backend_playset=(uintptr_t)playset;word(backend,0xF0,12);
    memcpy(playset,"Fixture",7);playset[15]=7;
    DapState state;
    CHECK(dap_state(&d,&state) && !dap_can_apply(&d,&state));
    controller[0x149]=1;CHECK(dap_state(&d,&state) && dap_can_apply(&d,&state));controller[0x149]=0;
    controller[0x14A]=1;CHECK(dap_state(&d,&state) && dap_can_apply(&d,&state));controller[0x14A]=0;
    playset[0xA0]=1;CHECK(dap_state(&d,&state) && dap_can_apply(&d,&state));playset[0xA0]=0;
    word(backend,0xF0,13);CHECK(dap_state(&d,&state) && dap_can_apply(&d,&state));word(backend,0xF0,12);
    controller[0x148]=1;controller[0x149]=1;CHECK(dap_state(&d,&state) && !dap_can_apply(&d,&state));controller[0x148]=0;
    controller[0x14C]=2;CHECK(!dap_state(&d,&state));controller[0x14C]=0;
    unsigned char changed=1;change_on_read((uintptr_t)controller+0x148,&changed,1,1);CHECK(!dap_state(&d,&state));stop_change();controller[0x148]=0;
    unsigned char first[32]={0},second[32]={0},guard[32]={0};
    CHECK(dap_digest(&d,FALSE,first));CHECK(dap_digest(&d,TRUE,guard));
    d.id=13;CHECK(dap_digest(&d,FALSE,second) && !memcmp(first,second,32));d.id=12;
    playset[0]='X';CHECK(dap_digest(&d,FALSE,second) && memcmp(first,second,32));playset[0]='F';
    CHECK(dap_confirm_live(TRUE,100,15099,4,4,guard,guard));
    CHECK(!dap_confirm_live(TRUE,100,15100,4,4,guard,guard));
    CHECK(!dap_confirm_live(FALSE,100,101,4,4,guard,guard));
    CHECK(!dap_confirm_live(TRUE,100,101,4,5,guard,guard));
    CHECK(!dap_confirm_live(TRUE,100,101,4,4,first,guard));
    /* Canonical DLC order remains stable; toggling a DLC invalidates the
     * pin. Duplicate identifiers and non-boolean states fail closed. */
    unsigned char key[2][16]={{0}};uintptr_t rows[4];
    memcpy(key[0],"dlc_a",5);key[0][15]=5;memcpy(key[1],"dlc_b",5);key[1][15]=5;
    rows[0]=(uintptr_t)key[0];rows[1]=1;rows[2]=(uintptr_t)key[1];rows[3]=0;
    vec(playset,0x28,(uintptr_t)rows,2);CHECK(dap_digest(&d,FALSE,first));
    uintptr_t swap=rows[0];rows[0]=rows[2];rows[2]=swap;rows[1]=0;rows[3]=1;
    CHECK(dap_digest(&d,FALSE,second) && !memcmp(first,second,32));
    rows[3]=0;CHECK(dap_digest(&d,FALSE,second) && memcmp(first,second,32));
    rows[3]=2;CHECK(!dap_digest(&d,FALSE,second));rows[3]=1;
    rows[2]=rows[0];CHECK(!dap_digest(&d,FALSE,second));
}
static void dme_selected_checks(void) {
    NgBindingFixture f;DmcDocument d=dmc_fixture(&f);DmeBinding b;
    unsigned char entry[2][0x48]={{0}},local[3][0x140]={{0}},backend[0x100]={0};
    uintptr_t members[2]={(uintptr_t)entry[1],(uintptr_t)entry[0]};
    d.snapshot.mods=f.model.address;d.id=13;d.backend=(uintptr_t)backend;word(backend,0xF0,13);
    d.mod_array=(uintptr_t)members;d.mod_count=2;d.local_array=(uintptr_t)local;d.local_count=3;
    for(unsigned i=0;i<2;++i){ptr(entry[i],0,fixture_base+0x6507EC0u);ptr(entry[i],0x10,d.snapshot.mods);
        word(entry[i],0x18,10+(int)i);word(entry[i],0x20,13);word(entry[i],0x1C,(int)i);}
    for(unsigned i=0;i<3;++i)word(local[i],0x50,10+(int)i);
    /* Selected pointer vector may be encountered in any traversal order.
     * Presentation order comes from the public load-order field. */
    d.rows[1]=3;d.expanded[1]=TRUE;
    d.row[1][0]=(DmcRow){.model=(uintptr_t)local[2],.type=168};
    d.row[1][1]=(DmcRow){.model=(uintptr_t)entry[1],.type=102,.order=2};
    d.row[1][2]=(DmcRow){.model=(uintptr_t)entry[0],.type=102,.order=1};
    CHECK(dmc_mod_rows(&d));CHECK(d.row[1][0].model==(uintptr_t)entry[0] && d.row[1][1].model==(uintptr_t)entry[1]);
    CHECK(dmc_count(&d,DMC_MODS)==6);unsigned index=99;
    CHECK(!dmc_row_index(&d,DMC_MODS,1,&index));CHECK(!dmc_row_index(&d,DMC_MODS,4,&index));
    CHECK(dmc_row_index(&d,DMC_MODS,2,&index) && index==0);CHECK(dmc_row_index(&d,DMC_MODS,5,&index) && index==2);
    CHECK(dmc_row_position(&d,DMC_MODS,1)==3 && dmc_row_position(&d,DMC_MODS,2)==5);
    WCHAR label[256];CHECK(dmc_format(&d,DMC_MODS,1,label,256) && wcsstr(label,L"Wybrane mody: 2"));
    CHECK(dmc_format(&d,DMC_MODS,4,label,256) && wcsstr(label,L"Dostępne mody: 1"));
    d.row[1][1].order=1;CHECK(!dmc_mod_rows(&d));d.row[1][1].order=2;
    d.row[1][2].model=(uintptr_t)local[1];CHECK(!dmc_mod_rows(&d));d.row[1][2].model=(uintptr_t)local[2];
    int32_t id=0;unsigned order=0;
    CHECK(dmc_selected_member(&d,(uintptr_t)entry[0],&id,&order) && id==10 && order==1);
    word(entry[0],0x20,14);CHECK(!dmc_selected_member(&d,(uintptr_t)entry[0],&id,&order));word(entry[0],0x20,13);
    ptr(entry[0],0x10,0);CHECK(!dmc_selected_member(&d,(uintptr_t)entry[0],&id,&order));ptr(entry[0],0x10,d.snapshot.mods);
    word(entry[0],0x1C,2);CHECK(!dmc_selected_member(&d,(uintptr_t)entry[0],&id,&order));word(entry[0],0x1C,0);
    /* Real primary checkbox Remove, not the card's right-click action. */
    DmcRow row={.model=(uintptr_t)entry[0],.type=102,.button=(uintptr_t)f.button[NG_CLOSE]};
    registered_type=167;word(f.record[6],0x38,102);f.record[6][0x30]=3;f.record[6][0x3C]=1;
    ptr(f.record[6],0,fixture_base+0x75F33E0u);ptr(f.record[6],8,row.model);ptr(f.record[6],0x28,fixture_base+0x2B817D0u);
    unsigned char nested[96]={0},args[32]={0},deps[16]={0};unsigned char *e=f.expression[NG_CLOSE];
    vec(e,0,(uintptr_t)nested,1);vec(e,0x18,(uintptr_t)args,1);vec(e,0xA0,0,0);vec(e,0xB8,(uintptr_t)deps,2);
    word(deps,0,102);word(deps,8,102);word(e,0x34,0);word(e,0x38,3);ptr(e,0x40,fixture_base+0x2B80C90u);
    word(e,0x58,102);word(e,0x64,1);word(args,4,1);ptr(args,8,fixture_base+0x2B81440u);
    word(nested,0x20,2);ptr(nested,0x28,fixture_base+0x1107200u);word(nested,0x40,102);nested[0x44]=1;
    CHECK(dme_binding_sample(&d,DME_MOD,&row,&b) && b.target==row.model);CHECK(dme_binding(&d,DME_MOD,&row));
    f.action[NG_CLOSE][0x268]=1;CHECK(!dme_binding(&d,DME_MOD,&row));f.action[NG_CLOSE][0x268]=0;
    ptr(args,8,fixture_base+0x2B7F960u);CHECK(!dme_binding(&d,DME_MOD,&row));ptr(args,8,fixture_base+0x2B81440u);
    ptr(nested,0x28,fixture_base+0x27572E0u);CHECK(!dme_binding(&d,DME_MOD,&row));ptr(nested,0x28,fixture_base+0x1107200u);
    word(deps,8,167);CHECK(!dme_binding(&d,DME_MOD,&row));word(deps,8,102);
    ptr(f.record[6],0x28,fixture_base+0x2B816F0u);CHECK(!dme_binding(&d,DME_MOD,&row));ptr(f.record[6],0x28,fixture_base+0x2B817D0u);
    word(backend,0xF0,14);CHECK(!dme_binding(&d,DME_MOD,&row));word(backend,0xF0,13);
    d.mod_count=0;CHECK(!dme_binding(&d,DME_MOD,&row));
    d.mod_count=0;d.rows[1]=0;CHECK(dmc_count(&d,DMC_MODS)==3);
    CHECK(dmc_format(&d,DMC_MODS,1,label,256) && wcsstr(label,L"Wybrane mody: 0"));
    CHECK(!dmc_row_index(&d,DMC_MODS,2,&index));
}
int main(void) {
    NgBindingFixture f;DlcModsSnapshot s=dm_fixture(&f);DlcModsBinding b;
    CHECK(dm_binding_sample(&s,&b));CHECK(dm_binding(&s));CHECK(b.resolved && b.panel_depth && b.depth==6);
    ptr(f.expression[NG_CLOSE],0x40,fixture_base+0xF0A090u);DM_REJECT();
    ptr(f.callback[NG_CLOSE],8,(uintptr_t)f.button[0]);DM_REJECT();
    word(f.expression[NG_CLOSE],0x58,registered_type+1);DM_REJECT();
    word(f.dependency[NG_CLOSE],0,registered_type+1);DM_REJECT();
    word(f.expression[NG_CLOSE],0x64,1);DM_REJECT();
    word(f.expression[NG_CLOSE],0x38,2);DM_REJECT();
    f.expression[NG_CLOSE][0x5C]=1;DM_REJECT();
    vec(f.expression[NG_CLOSE],0xA0,(uintptr_t)f.extra_literal,1);DM_REJECT();
    vec(f.action[NG_CLOSE],0x20,(uintptr_t)f.extra_record,1);DM_REJECT();
    word(f.action[NG_CLOSE],0xB4,1);DM_REJECT();
    ptr(f.action[NG_CLOSE],0xC0,(uintptr_t)f.extra_record);DM_REJECT();
    f.action[NG_CLOSE][0x268]=1;DM_REJECT();
    ptr(f.manager[NG_CLOSE],0x10,(uintptr_t)f.single[0]);DM_REJECT();
    ptr(f.manager[NG_CLOSE],0x130,(uintptr_t)f.callback[0]);DM_REJECT();
    ptr(f.manager[NG_CLOSE],0x170,(uintptr_t)f.callback[0]);DM_REJECT();
    word(f.single[NG_CLOSE],0x18,1);DM_REJECT();
    vec(f.button[NG_CLOSE],0x310,(uintptr_t)f.callback_record[0],1);DM_REJECT();
    ptr(f.record[NG_CLOSE],0,(uintptr_t)f.extra_record);f.record[NG_CLOSE][0x30]=1;f.record[NG_CLOSE][0x3C]=1;DM_REJECT();
    ptr(f.panel,0xF0,(uintptr_t)f.window);DM_REJECT();
    word(f.row[1],0xD8,8);DM_REJECT();
    unsigned char en=2;change_on_read((uintptr_t)f.action[NG_CLOSE]+0xD0,&en,1,1);DM_REJECT();
    f.action[NG_CLOSE][0xD0]=43;memset(f.action[NG_CLOSE]+0xD1,0xFF,3);CHECK(dm_binding(&s));
    DlcModsSnapshot next=s;CHECK(!dm_transition(&s,&next));next.open=TRUE;CHECK(dm_transition(&s,&next));
    ++next.front_model;CHECK(!dm_transition(&s,&next));next=s;next.open=TRUE;++next.window;CHECK(!dm_transition(&s,&next));
    next=s;next.open=TRUE;++next.button;CHECK(!dm_transition(&s,&next));CHECK(!dm_transition(NULL,&next));
    Menu menu={0};menu.count=MENU_COUNT;for(unsigned i=0;i<MENU_COUNT;++i)menu.order[i]=i;
    MenuEntries entries;CHECK(menu_entries_build(&menu,TRUE,TRUE,TRUE,2,&entries));CHECK(menu_entries_add_mods(&entries));
    CHECK(entries.count==17 && entries.ids[11]==MENU_ENTRY_MODS_ID && entries.ids[12]==MENU_ENTRY_ACCOUNT_STATUS_ID);
    CHECK(entries.ids[15]==MENU_ENTRY_VERSION_ID && entries.ids[16]==MENU_ENTRY_CHECKSUM_ID);
    CHECK(!menu_entries_add_mods(&entries));CHECK(menu_entries_reconcile(&entries,MENU_ENTRY_MODS_ID,0)==11);
    WCHAR labels[MENU_COUNT][64]={{0}},speech[512];
    CHECK(menu_entries_format(&entries,11,labels,NULL,NULL,NULL,NULL,FALSE,FALSE,0,speech,512));
    CHECK(wcsstr(speech,L"Mody i DLC") && wcsstr(speech,L"Przycisk"));
    CHECK(menu_entries_build(&menu,FALSE,FALSE,FALSE,0,&entries) && menu_entries_add_mods(&entries));
    CHECK(entries.count==11 && entries.ids[10]==MENU_ENTRY_MODS_ID);
    DmcDocument d=dmc_fixture(&f);CHECK(dmc_category_binding(&d,0));
    CHECK(!dmc_category_binding(&d,1));CHECK(!dmc_category_binding(&d,2));
    f.extra_literal[8]='x';DMC_REJECT();word(f.extra_literal,0x28,1);DMC_REJECT();
    ptr(f.extra_literal,0,fixture_base+0x75C4980u);DMC_REJECT();
    ptr(f.expression[NG_CLOSE],0x40,fixture_base+0xF09870u);DMC_REJECT();
    vec(f.expression[NG_CLOSE],0xB8,(uintptr_t)f.dependency[NG_CLOSE],1);DMC_REJECT();
    vec(f.expression[NG_CLOSE],0x18,(uintptr_t)f.extra_record,2);DMC_REJECT();
    ptr(f.extra_record,8,fixture_base+0x35423C1u);DMC_REJECT();word(f.extra_record,4,2);DMC_REJECT();
    word(f.expression[NG_CLOSE],0x64,0);DMC_REJECT();f.expression[NG_CLOSE][0x5C]=1;DMC_REJECT();
    ptr(f.callback[NG_CLOSE],8,(uintptr_t)f.button[0]);DMC_REJECT();
    ptr(f.manager[NG_CLOSE],0x170,(uintptr_t)f.extra_record);DMC_REJECT();
    word(f.single[NG_CLOSE],0x18,1);DMC_REJECT();vec(f.button[NG_CLOSE],0x310,(uintptr_t)f.callback_record[NG_CLOSE],1);DMC_REJECT();
    word(f.row[1],0xD8,8);DMC_REJECT();ptr(f.record[6],0,(uintptr_t)f.extra_record);DMC_REJECT();
    uintptr_t resolved=0;BOOL supplied=FALSE;
    word(f.record[NG_CLOSE],0x38,101);f.record[NG_CLOSE][0x30]=3;f.record[NG_CLOSE][0x3C]=1;
    ptr(f.record[NG_CLOSE],0,fixture_base+0x75F33A8u);ptr(f.record[NG_CLOSE],8,(uintptr_t)f.extra_record);ptr(f.record[NG_CLOSE],0x28,fixture_base+0x2B816F0u);
    CHECK(dmc_raw_record((uintptr_t)f.button[NG_CLOSE],101,&resolved,&supplied) && supplied && resolved==(uintptr_t)f.extra_record);
    ptr(f.record[NG_CLOSE],0x28,fixture_base+0x2B816F1u);CHECK(!dmc_raw_record((uintptr_t)f.button[NG_CLOSE],101,&resolved,&supplied));
    f.record[NG_CLOSE][0x3C]=0;CHECK(!dmc_raw_record((uintptr_t)f.button[NG_CLOSE],101,&resolved,&supplied));
    CHECK(input_context_key(VK_TAB,INPUT_MODE_DLC_MODS));CHECK(input_context_key(VK_LEFT,INPUT_MODE_DLC_MODS));
    CHECK(!input_key_modifiers(VK_TAB,INPUT_MODE_DLC_MODS,FALSE,TRUE,FALSE));
    CHECK(input_key_modifiers(VK_RETURN,INPUT_MODE_DLC_MODS,FALSE,TRUE,FALSE));
    CHECK(input_key_modifiers(VK_TAB,INPUT_MODE_DLC_MODS,TRUE,FALSE,FALSE));
    d.loaded=TRUE;d.rows[0]=3;d.rows[1]=3;CHECK(dmc_count(&d,DMC_DLC)==1);d.expanded[0]=TRUE;CHECK(dmc_count(&d,DMC_DLC)==4);
    CHECK(dmc_count(&d,DMC_BUTTONS)==3);CHECK(dmc_count(&d,99)==0);
    unsigned char keys[2][16]={{0}},backend[0x80]={0},dlc[0x70]={0};uintptr_t dlc_entries[4]={0};
    memcpy(keys[0],"dlc_test",8);keys[0][15]=8;memcpy(keys[1],"dlc_other",9);keys[1][15]=9;
    memcpy(dlc+0x18,keys[0],16);ptr(dlc,0x10,d.snapshot.mods);word(dlc,0x60,24);d.id=24;
    d.backend_playset=(uintptr_t)backend;dlc_entries[0]=(uintptr_t)keys[0];dlc_entries[1]=1;dlc_entries[2]=(uintptr_t)keys[1];
    vec(backend,0x28,(uintptr_t)dlc_entries,2);BOOL checked=FALSE;
    CHECK(dmc_dlc_checked(&d,(uintptr_t)dlc,&checked) && checked);dlc_entries[1]=0;CHECK(dmc_dlc_checked(&d,(uintptr_t)dlc,&checked) && !checked);
    dlc_entries[1]=2;CHECK(!dmc_dlc_checked(&d,(uintptr_t)dlc,&checked));dlc_entries[1]=1;dlc_entries[2]=dlc_entries[0];CHECK(!dmc_dlc_checked(&d,(uintptr_t)dlc,&checked));
    d=dmc_fixture(&f);CHECK(dmc_inside(&d.snapshot,d.header[0],TRUE));
    CHECK(!dmc_closed_focus_member(&d.snapshot,d.header[0]));
    d.snapshot.open=FALSE;d.snapshot.window_flags=0x26038u;word(f.window,0xD8,0x26038);
    CHECK(dmc_closed_focus_member(&d.snapshot,d.header[0]));
    CHECK(!dmc_inside(&d.snapshot,d.header[0],TRUE));
    CHECK(!dmc_closed_focus_member(&d.snapshot,0));CHECK(!dmc_closed_focus_member(&d.snapshot,(uintptr_t)f.panel));
    word(f.row[1],0xE0,0);CHECK(!dmc_closed_focus_member(&d.snapshot,d.header[0]));ptr(f.row[1],0xE0,d.snapshot.context);
    ptr(f.row[1],0xF0,(uintptr_t)f.row[1]);CHECK(!dmc_closed_focus_member(&d.snapshot,d.header[0]));ptr(f.row[1],0xF0,d.snapshot.window);
    f.row_children[1][1]=0;CHECK(!dmc_closed_focus_member(&d.snapshot,d.header[0]));f.row_children[1][1]=d.header[0];
    d.snapshot.window_flags=0x26020u;CHECK(!dmc_closed_focus_member(&d.snapshot,d.header[0]));
    dme_checks();dme_selected_checks();dap_checks();printf("DLC_MODS_SELFTEST PASS checks=%u native_calls=0 game_start=0\n",checks);return 0;
}

