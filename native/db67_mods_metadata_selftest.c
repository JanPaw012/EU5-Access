/* Real metadata collector on synthetic GUI. Never reads widget values. */
#define main unused_reader_fixture_main
#include "db67_stage_reader_selftest.c"
#undef main
#include "db67_mods_metadata.inc"
static void setup_mods(void){
    fp_stage_setup(FALSE);
    fp_object(64,DB67_VT_WIDGET_RVA,0,0,"loadsave");fp_link(0,64);
    fp_object(65,DB67_VT_WINDOW_RVA,64,0,"mods_gui");fp_link(64,65);
    fp_object(66,DB67_VT_VBOX_RVA,65,0,"");fp_link(65,66);
    fp_object(67,DB67_VT_TEXT_RVA,66,0,"title");fp_link(66,67);
    fp_u64(fp_nodes[67],DB67_TEXT_STRING_HEADER_OFFSET,(uintptr_t)fp_private);
    fp_object(68,DB67_VT_BUTTON_RVA,3,0,"mods_gui_button");fp_link(3,68);
    fp_object(69,DB67_VT_BUTTON_RVA,3,0,"mods_gui_button");fp_link(3,69);
}
#ifndef EU5ACCESS_DB67_MODS_BINDING_FIXTURE
int main(void){
    S67Graph *g=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*g));S67ModsMetadata *m=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*m));
    LP_CHECK(g && m);setup_mods();LP_CHECK(s67dm_discover(g,m));LP_CHECK(m->buttons==2 && m->window==fp_at(65) && m->count==3);
    LP_CHECK(!fp_private_reads);
    setup_mods();ZeroMemory(g,sizeof(*g));fp_u64(fp_nodes[67],0xE0,(uintptr_t)fp_context[1]);
    LP_CHECK(!s67dm_discover(g,m));LP_CHECK(fp_zero(m,sizeof(*m)) && !fp_private_reads);
    setup_mods();ZeroMemory(g,sizeof(*g));fp_object(70,DB67_VT_BUTTON_RVA,3,0,"mods_gui_button");fp_link(3,70);
    LP_CHECK(!s67dm_discover(g,m));LP_CHECK(fp_zero(m,sizeof(*m)));
    setup_mods();ZeroMemory(g,sizeof(*g));fp_object(70,DB67_VT_WINDOW_RVA,64,0,"mods_gui");fp_link(64,70);
    LP_CHECK(!s67dm_discover(g,m));LP_CHECK(fp_zero(m,sizeof(*m)));
    setup_mods();ZeroMemory(g,sizeof(*g));fp_u64(fp_nodes[65],0,test_base+DB67_VT_TEXT_RVA);
    LP_CHECK(!s67dm_discover(g,m));LP_CHECK(fp_zero(m,sizeof(*m)));
    setup_mods();ZeroMemory(g,sizeof(*g));fp_children[66][1]=fp_at(67);fp_u32(fp_nodes[66],0x104,2);
    LP_CHECK(!s67dm_discover(g,m));LP_CHECK(fp_zero(m,sizeof(*m)) && !fp_private_reads);
    HeapFree(GetProcessHeap(),0,m);HeapFree(GetProcessHeap(),0,g);
    printf("PASS db67_mods_metadata checks=%u private_payload_reads=0 game_calls=0 input=0\n",fp_checks);return 0;
}
#endif
