/* Real supplemental reader/formatter on synthetic GUI. Account data below
 * is invented fixture data. Poisoned hidden/private fields must stay unread. */
#define main unused_menu_reader_fixture_main
#include "db67_stage_reader_selftest.c"
#undef main
#include "db67_menu_extras.inc"
static void obj(unsigned i,unsigned type,unsigned parent,const char *name){fp_object(i,type,(int)parent,0,name);fp_link(parent,i);}
static void text(unsigned i,unsigned parent,const char *value){obj(i,DB67_VT_TEXT_RVA,parent,"");fp_string(i,DB67_TEXT_STRING_HEADER_OFFSET,value,TRUE);}
static void extras_setup(void){
    fp_stage_setup(FALSE);
    fp_u32(fp_nodes[3],0x104,3); /* fixture's legacy private leaves are outside this layout */
    /* Structural account path 4/4/3/2, then body4/status2/buttons3. */
    obj(64,DB67_VT_UBER_WIDGET_RVA,3,""); /* panel fourth child */
    for(unsigned i=65;i<69;++i)obj(i,DB67_VT_UBER_WIDGET_RVA,64,"");
    obj(69,DB67_VT_UBER_WIDGET_RVA,68,"");obj(70,DB67_VT_UBER_WIDGET_RVA,68,"");obj(71,DB67_VT_UBER_WIDGET_RVA,68,"");
    obj(72,DB67_VT_UBER_WIDGET_RVA,71,"");obj(73,DB67_VT_UBER_WIDGET_RVA,71,"account_test");
    for(unsigned i=74;i<78;++i)obj(i,DB67_VT_UBER_WIDGET_RVA,73,"");
    obj(78,DB67_VT_UBER_WIDGET_RVA,77,"");obj(79,DB67_VT_HBOX_RVA,77,"");obj(80,DB67_VT_HBOX_RVA,77,"");
    obj(81,DB67_VT_UBER_WIDGET_RVA,79,"");obj(82,DB67_VT_TEXT_RVA,79,"login_status");fp_string(82,DB67_TEXT_STRING_HEADER_OFFSET,"FixtureUser",TRUE);fp_u32(fp_nodes[82],0xD8,0x4000);
    for(unsigned i=0;i<4;++i){obj(83+i,DB67_VT_BUTTON_RVA,80,"");text(87+i,83+i,i==2?"Profil spo\xC5\x82" "eczny":i==3?"Wyloguj si\xC4\x99":"unused");
        fp_u32(fp_nodes[83+i],0xD8,i<2?0x18u:0u);
        if(i<2){fp_u64(fp_nodes[87+i],DB67_TEXT_STRING_HEADER_OFFSET,(uintptr_t)fp_private);fp_u32(fp_nodes[87+i],DB67_TEXT_STRING_HEADER_OFFSET+8,24);fp_u32(fp_nodes[87+i],DB67_TEXT_STRING_HEADER_OFFSET+12,0x80000100);}}
    /* Continue source roles; default caption remains the poisoned node32. */
    fp_children[31][0]=fp_at(91);fp_u32(fp_nodes[31],0x104,0);obj(91,0xD00F5D8u,31,"");
    obj(92,DB67_VT_HBOX_RVA,31,"");obj(93,DB67_VT_VBOX_RVA,31,"");obj(94,DB67_VT_TEXT_RVA,31,"");text(95,92,"Kontynuuj");
    obj(96,DB67_VT_UBER_WIDGET_RVA,93,"expander");obj(97,DB67_VT_HBOX_RVA,93,"");text(98,93,"unused");obj(99,DB67_VT_UBER_WIDGET_RVA,93,"expander");
    text(100,97,"Kontynuuj jako Fixture");obj(101,DB67_VT_UBER_WIDGET_RVA,97,"");
    fp_u32(fp_nodes[31],0xD8,0x4006);fp_u32(fp_nodes[92],0xD8,0x4022);fp_u32(fp_nodes[95],0xD8,0x4022);fp_u32(fp_nodes[97],0xD8,0x403A);
    obj(102,DB67_VT_BUTTON_RVA,3,"mods_gui_button");obj(103,DB67_VT_BUTTON_RVA,3,"mods_gui_button");
    obj(105,DB67_VT_VBOX_RVA,3,"version_label");obj(106,DB67_VT_HBOX_RVA,105,"");
    obj(107,DB67_VT_VBOX_RVA,106,"");obj(108,DB67_VT_VBOX_RVA,106,"");
    obj(109,DB67_VT_HBOX_RVA,107,"");obj(110,DB67_VT_HBOX_RVA,107,"");
    obj(111,DB67_VT_HBOX_RVA,108,"");obj(112,DB67_VT_HBOX_RVA,108,"");
    obj(113,0xCCF8168u,109,"");text(114,109,"Europa Universalis V");obj(115,DB67_VT_UBER_WIDGET_RVA,109,"");
    obj(116,0xCCF8168u,110,"");text(117,110,"Suma kontrolna");obj(118,DB67_VT_UBER_WIDGET_RVA,110,"");
    obj(119,0xCCF8168u,111,"");obj(120,DB67_VT_UBER_WIDGET_RVA,111,"");text(121,111,"1.4.7 Fixture");
    obj(122,0xCCF8168u,112,"");obj(123,DB67_VT_UBER_WIDGET_RVA,112,"");text(124,112,"1234");
}
int main(void){
    S67Snapshot s;S67MenuExtras e;S67MenuValues v;WCHAR speech[MAX_TESTER_SPEECH];
    extras_setup();LP_CHECK(s67_discover(&s));LP_CHECK(s67m_discover(&s,&e));LP_CHECK(e.cont==fp_at(31) && e.mods_count==2);
    LP_CHECK(s67m_read(&s,&e,&v));LP_CHECK(v.continue_valid && !v.continue_enabled && v.mods_valid && v.account_state==2);
    LP_CHECK(v.entries.count==16 && v.entries.ids[0]==0 && menu_entries_index_of(&v.entries,8)==8 && v.info_valid);
    LP_CHECK(!wcscmp(v.version,L"1.4.7 Fixture") && !wcscmp(v.checksum,L"1234"));
    LP_CHECK(!wcscmp(v.account[0],L"FixtureUser") && !fp_private_reads);
    LP_CHECK(s67m_format(&v,s.labels,0,TRUE,speech) && wcsstr(speech,L"Kontynuuj") && wcsstr(speech,L"Niedostępny"));
    int profile=menu_entries_index_of(&v.entries,MENU_ENTRY_ACCOUNT_STATUS_ID);LP_CHECK(profile>=0 && s67m_format(&v,s.labels,(unsigned)profile,FALSE,speech));
    LP_CHECK(wcsstr(speech,L"FixtureUser") && !fp_private_reads);
    /* A second active branch is ambiguous even with a plausible caption. */
    fp_u32(fp_nodes[97],0xD8,0x4020);LP_CHECK(s67m_read(&s,&e,&v));LP_CHECK(!v.continue_valid && menu_entries_index_of(&v.entries,0)<0);
    fp_u32(fp_nodes[92],0xD8,0x4038);fp_u32(fp_nodes[31],0xD8,0x4000);
    LP_CHECK(s67m_read(&s,&e,&v) && v.continue_valid && v.continue_enabled && wcsstr(v.cont,L"Fixture"));
    /* Source mutation cannot expose an old account value. */
    fp_u64(fp_nodes[82],DB67_TEXT_STRING_HEADER_OFFSET,(uintptr_t)fp_private);fp_u32(fp_nodes[82],DB67_TEXT_STRING_HEADER_OFFSET+8,20);fp_u32(fp_nodes[82],DB67_TEXT_STRING_HEADER_OFFSET+12,0x80000014u);
    LP_CHECK(s67m_read(&s,&e,&v));LP_CHECK(!v.account_state && fp_zero(v.account,sizeof(v.account)) && !fp_private_reads);
    extras_setup();LP_CHECK(s67_discover(&s));LP_CHECK(s67m_discover(&s,&e));fp_u64(fp_nodes[95],0xE0,(uintptr_t)fp_context[1]);
    LP_CHECK(s67m_read(&s,&e,&v));LP_CHECK(!v.continue_valid && v.mods_valid);
    extras_setup();LP_CHECK(s67_discover(&s));LP_CHECK(s67m_discover(&s,&e));fp_u32(fp_nodes[37],0xD8,0x206020);
    memset(&v,0xA5,sizeof(v));LP_CHECK(!s67m_read(&s,&e,&v));LP_CHECK(fp_zero(&v,sizeof(v)));
    extras_setup();obj(104,DB67_VT_BUTTON_RVA,3,"mods_gui_button");LP_CHECK(s67_discover(&s));LP_CHECK(s67m_discover(&s,&e));LP_CHECK(!e.mods_count);
    LP_CHECK(s67m_read(&s,&e,&v) && v.continue_valid && v.account_state==2 && !v.mods_valid);LP_CHECK(!fp_private_reads);
    extras_setup();LP_CHECK(s67_discover(&s));LP_CHECK(s67m_discover(&s,&e));fp_mutate=100;
    memset(&v,0xA5,sizeof(v));LP_CHECK(!s67m_read(&s,&e,&v));LP_CHECK(fp_zero(&v,sizeof(v)) && !fp_private_reads);
    extras_setup();fp_u32(fp_nodes[83],0xD8,0);fp_u32(fp_nodes[84],0xD8,0);fp_u32(fp_nodes[85],0xD8,0x18);fp_u32(fp_nodes[86],0xD8,0x18);
    fp_string(82,DB67_TEXT_STRING_HEADER_OFFSET,"Nie zalogowano si\xC4\x99",TRUE);
    fp_string(87,DB67_TEXT_STRING_HEADER_OFFSET,"Stw\xC3\xB3rz konto",TRUE);fp_string(88,DB67_TEXT_STRING_HEADER_OFFSET,"Zaloguj si\xC4\x99",TRUE);
    LP_CHECK(s67_discover(&s));LP_CHECK(s67m_discover(&s,&e));LP_CHECK(s67m_read(&s,&e,&v));
    LP_CHECK(v.account_state==1 && menu_entries_index_of(&v.entries,MENU_ENTRY_CREATE_ACCOUNT_ID)>=0 && menu_entries_index_of(&v.entries,MENU_ENTRY_SOCIAL_PROFILE_ID)<0);
    LP_CHECK(!fp_private_reads);
    RdsScope *outer=rds_begin();LP_CHECK(outer);memset(&v,0xA5,sizeof(v));
    LP_CHECK(!s67m_read(&s,&e,&v));LP_CHECK(fp_zero(&v,sizeof(v)));LP_CHECK(!rds_finish(outer,FALSE));
    printf("PASS db67_menu_extras checks=%u private_payload_leaks=0 game_calls=0 hooks=0 input=0\n",fp_checks);return 0;
}
