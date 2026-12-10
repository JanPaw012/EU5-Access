/* Actual DB67 document reader on synthetic public GUI; no game or speech. */
#define main unused_reader_fixture_main
#include "db67_stage_reader_selftest.c"
#undef main
#include "db67_credits_content.inc"
static void doc_setup(void){
    fp_stage_setup(TRUE);fp_object(50,DB67_VT_SCROLL_RVA,45,0,"credits_scroll_area");fp_link(45,50);
    fp_object(51,DB67_VT_TEXT_RVA,50,0,"");fp_link(50,51);fp_string(51,DB67_TEXT_STRING_HEADER_OFFSET,"One\nTwo",TRUE);
}
int main(void){
    S67Snapshot s;S67CreditsDocument d={0};WCHAR speech[MAX_TESTER_SPEECH];
    doc_setup();LP_CHECK(s67_discover(&s));LP_CHECK(s67c_load(&s,&d));LP_CHECK(d.lines.count==2 && d.layout.text==fp_at(51));
    LP_CHECK(s67c_current(&s.menu,&d));LP_CHECK(s67c_format(&d,TRUE,speech) && wcsstr(speech,L"One") && !wcsstr(speech,L"Tekst"));
    d.lines.selection=move_selection(d.lines.selection,NAV_LAST,credits_total(&d.lines));
    LP_CHECK(d.lines.selection==2 && s67c_format(&d,FALSE,speech) && wcsstr(speech,L"Wstecz. Przycisk"));
    d.lines.selection=move_selection(d.lines.selection,NAV_FIRST,credits_total(&d.lines));LP_CHECK(d.lines.selection==0);
    fp_nodes[51][DB67_TEXT_STRING_HEADER_OFFSET]='X';LP_CHECK(!s67c_current(&s.menu,&d));s67c_clear(&d);LP_CHECK(!d.lines.loaded && !d.source);
    doc_setup();LP_CHECK(s67_discover(&s));LP_CHECK(s67c_load(&s,&d));fp_u32(fp_nodes[45],0xD8,0x206018);
    LP_CHECK(!s67c_current(&s.menu,&d));s67c_clear(&d);LP_CHECK(!s67c_load(&s,&d));LP_CHECK(!d.lines.loaded && !d.source);
    doc_setup();fp_u64(fp_nodes[50],0xE0,(uintptr_t)fp_context[1]);LP_CHECK(s67_discover(&s));LP_CHECK(!s67c_load(&s,&d));
    doc_setup();fp_object(52,DB67_VT_TEXT_RVA,50,0,"");fp_link(50,52);LP_CHECK(s67_discover(&s));LP_CHECK(!s67c_load(&s,&d));
    doc_setup();fp_object(52,DB67_VT_TEXT_RVA,50,0,"");fp_link(50,52);fp_u64(fp_nodes[52],0,test_base+0x1234);
    LP_CHECK(s67_discover(&s));LP_CHECK(!s67c_load(&s,&d));
    doc_setup();fp_nodes[51][DB67_TEXT_STRING_HEADER_OFFSET+15]=15;LP_CHECK(s67_discover(&s));LP_CHECK(!s67c_load(&s,&d));
    doc_setup();fp_string(51,DB67_TEXT_STRING_HEADER_OFFSET,"\x15" "unknown X",TRUE);LP_CHECK(s67_discover(&s));LP_CHECK(!s67c_load(&s,&d));
    doc_setup();char *body=(char *)fp_nodes[56];memset(body,'A',16000);for(unsigned i=79;i<16000;i+=80)body[i]='\n';body[16000]=0;
    fp_u64(fp_nodes[51],DB67_TEXT_STRING_HEADER_OFFSET,(uintptr_t)body);fp_u32(fp_nodes[51],DB67_TEXT_STRING_HEADER_OFFSET+8,16000);
    fp_u32(fp_nodes[51],DB67_TEXT_STRING_HEADER_OFFSET+12,0x80004000);LP_CHECK(s67_discover(&s));LP_CHECK(s67c_load(&s,&d));
    LP_CHECK(d.bytes==16000 && d.lines.count==200 && s67c_current(&s.menu,&d));
    body[9000]='B';LP_CHECK(!s67c_current(&s.menu,&d));s67c_clear(&d);LP_CHECK(!fp_private_reads);
    doc_setup();LP_CHECK(s67_discover(&s));LP_CHECK(s67c_load(&s,&d));
    fp_u32(fp_nodes[42],0x104,3);LP_CHECK(!s67c_current(&s.menu,&d));s67c_clear(&d);
    doc_setup();LP_CHECK(s67_discover(&s));LP_CHECK(s67c_load(&s,&d));
    fp_u64(fp_nodes[43],0xE0,(uintptr_t)fp_context[1]);LP_CHECK(!s67c_current(&s.menu,&d));s67c_clear(&d);
    printf("PASS db67_credits_content checks=%u private_payload_reads=0 game_calls=0 hooks=0 input=0\n",fp_checks);return 0;
}
