#define EU5ACCESS_DB67_MODS_CATALOG_FIXTURE
#include "db67_mods_binding_selftest.c"
#define read_exact dm_fixture_read
#include "db67_mods_catalog_metadata.inc"
#undef read_exact
static void catalog_fixture(void){
    dm_fixture();dm_vector(79,0x78,93,3,3);dm_vector(79,0xC8,91,2,2);
    fp_u64(fp_nodes[91],0,fp_at(90));fp_u64(fp_nodes[91],8,fp_at(92));
    fp_u64(fp_nodes[90],0,test_base+0xCF098B0u);fp_u32(fp_nodes[90],0x78,1);
    fp_u64(fp_nodes[92],0,test_base+0xCF098B0u);fp_u32(fp_nodes[92],0x78,2);
    fp_u32(fp_nodes[79],0x104,1);fp_u64(fp_nodes[79],0xF8,fp_at(90));fp_u64(fp_nodes[79],0x108,fp_at(90));
    dm_vector(90,0x38,94,3,3);dm_vector(90,0x50,95,4,4);
}
int main(void){
    S67Graph *g=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*g));S67ModsMetadata *m=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*m));S67ModsBinding b;S67ModsCatalogMetadata c;
    LP_CHECK(g && m);catalog_fixture();LP_CHECK(s67dm_discover(g,m));LP_CHECK(s67dm_binding(m,fp_at(69),&b));
    LP_CHECK(s67dm_catalog(m,&b,&c));LP_CHECK(c.local_header.count==3 && c.playsets.count==2 && c.selected_found && c.applied_found && c.selected==c.applied && c.selected_mods.count==3 && c.selected_dlcs.count==4);
    fp_u32(fp_nodes[79],0x104,2);LP_CHECK(s67dm_catalog(m,&b,&c) && c.selected==fp_at(92) && c.selected!=c.applied);
    fp_u32(fp_nodes[79],0x104,3);LP_CHECK(s67dm_catalog(m,&b,&c) && !c.selected_found && !c.selected);
    catalog_fixture();fp_u32(fp_nodes[90],0x50+12,5);LP_CHECK(!s67dm_catalog(m,&b,&c));LP_CHECK(fp_zero(&c,sizeof(c)));
    catalog_fixture();fp_u32(fp_nodes[92],0x78,1);memset(&c,0xA5,sizeof(c));LP_CHECK(!s67dm_catalog(m,&b,&c));LP_CHECK(fp_zero(&c,sizeof(c)));
    catalog_fixture();fp_u64(fp_nodes[92],0,test_base+DB67_VT_TEXT_RVA);LP_CHECK(!s67dm_catalog(m,&b,&c));LP_CHECK(fp_zero(&c,sizeof(c)));
    catalog_fixture();fp_u64(fp_nodes[78],0x28,fp_at(64));LP_CHECK(!s67dm_catalog(m,&b,&c));LP_CHECK(fp_zero(&c,sizeof(c)));
    catalog_fixture();RdsScope *outer=rds_begin();LP_CHECK(outer);memset(&c,0xA5,sizeof(c));LP_CHECK(!s67dm_catalog(m,&b,&c));LP_CHECK(fp_zero(&c,sizeof(c)));LP_CHECK(!rds_finish(outer,FALSE));
    LP_CHECK(!fp_private_reads);HeapFree(GetProcessHeap(),0,m);HeapFree(GetProcessHeap(),0,g);
    printf("PASS db67_mods_catalog_metadata checks=%u private_payload_reads=0 game_calls=0 input=0\n",fp_checks);return 0;
}
