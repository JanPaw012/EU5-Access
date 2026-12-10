/* Real read-only binding on synthetic objects; no EU5, account or actions. */
#define EU5ACCESS_DB67_MODS_BINDING_FIXTURE
#include "db67_mods_metadata_selftest.c"
static BOOL dm_fixture_read(uintptr_t at,void *out,SIZE_T n){
    if(at==test_base+0xCCF3F38u+0x10u && n==8)return read_exact(fp_at(112),out,n);
    return read_exact(at,out,n);
}
#define read_exact dm_fixture_read
#include "db67_mods_binding.inc"
#undef read_exact
static void dm_vector(unsigned object,unsigned offset,unsigned array,unsigned count,unsigned capacity){
    fp_u64(fp_nodes[object],offset,fp_at(array));fp_u32(fp_nodes[object],offset+8,capacity);fp_u32(fp_nodes[object],offset+12,count);
}
static void dm_fixture(void){
    setup_mods();
    fp_u64(fp_nodes[69],0x9F8,fp_at(70));fp_u64(fp_nodes[70],0x88,fp_at(71));
    fp_u64(fp_nodes[71],0,test_base+0xCCEE658u);fp_u64(fp_nodes[71],0x10,fp_at(69));
    dm_vector(69,0xA00,72,1,1);dm_vector(72,0,73,1,1);fp_u64(fp_nodes[73],0x40,fp_at(73)+8);
    fp_u64(fp_nodes[73],8,test_base+0xCCF3F38u);fp_u64(fp_nodes[73],16,fp_at(69));fp_u64(fp_nodes[73],24,fp_at(74));
    fp_u32(fp_nodes[74],0x248+0xD4,3);fp_u64(fp_nodes[74],0x248+0xD8,test_base+0x6AE3E60u);
    fp_u32(fp_nodes[74],0x248+0xF0,983);dm_vector(74,0x468,75,1,1);fp_u32(fp_nodes[75],0,983);
    fp_u64(fp_nodes[3],0xE8,fp_at(76));dm_vector(76,0x90,77,1,1);
    fp_u64(fp_nodes[77],0,fp_at(78));fp_nodes[77][0x30]=1;fp_u32(fp_nodes[77],0x38,983);
    fp_u64(fp_nodes[78],0,test_base+0xCC722A8u);fp_u64(fp_nodes[78],0x28,fp_at(3));fp_u64(fp_nodes[78],0x88,fp_at(79));
    fp_u64(fp_nodes[78],0x40,(uintptr_t)fp_private); /* never a required model-name payload */
    fp_u64(fp_nodes[79],0,test_base+0xCF091E8u);fp_u64(fp_nodes[79],0x28,fp_at(65));fp_u32(fp_nodes[65],0xD8,0x26038);
    fp_u64(fp_nodes[112],0,test_base+0x73C6440u);
}
static void dm_refuses(const S67ModsMetadata *m,S67ModsBinding *b){
    memset(b,0xA5,sizeof(*b));LP_CHECK(!s67dm_binding(m,fp_at(69),b));LP_CHECK(fp_zero(b,sizeof(*b)));LP_CHECK(!fp_private_reads);
}
#ifndef EU5ACCESS_DB67_MODS_CATALOG_FIXTURE
int main(void){
    S67Graph *g=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*g));S67ModsMetadata *m=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*m));S67ModsBinding b;
    LP_CHECK(g && m);dm_fixture();LP_CHECK(s67dm_discover(g,m));LP_CHECK(s67dm_binding(m,fp_at(69),&b));
    LP_CHECK(b.frontend==fp_at(78) && b.mods==fp_at(79) && b.window==fp_at(65) && b.type==983 && !fp_private_reads);
    fp_u32(fp_nodes[65],0xD8,0x26020);LP_CHECK(s67dm_binding(m,fp_at(69),&b) && b.window_flags==0x26020);
    fp_u64(fp_nodes[74],0x248+0xD8,test_base+0x6AE4190u);dm_refuses(m,&b);
    dm_fixture();fp_u64(fp_nodes[73],8,test_base+0xCB665F8u);fp_u64(fp_nodes[73],24,(uintptr_t)fp_private);dm_refuses(m,&b);
    dm_fixture();fp_u64(fp_nodes[112],0,test_base+0x73C6448u);dm_refuses(m,&b);
    dm_fixture();fp_u64(fp_nodes[73],16,fp_at(68));dm_refuses(m,&b);
    dm_fixture();fp_u32(fp_nodes[74],0x248+0xF0,982);dm_refuses(m,&b);
    dm_fixture();fp_u32(fp_nodes[74],0x248+0xFC,1);dm_refuses(m,&b);
    dm_fixture();dm_vector(74,0x380,75,1,1);dm_refuses(m,&b);
    dm_fixture();fp_u64(fp_nodes[78],0x28,fp_at(64));dm_refuses(m,&b);
    dm_fixture();fp_u64(fp_nodes[79],0x28,fp_at(66));dm_refuses(m,&b);
    dm_fixture();dm_vector(76,0x90,77,2,2);memcpy(fp_nodes[77]+64,fp_nodes[77],64);dm_refuses(m,&b);
    dm_fixture();fp_u64(fp_nodes[69],0xE8,fp_at(80));dm_vector(80,0x90,81,1,1);fp_u32(fp_nodes[81],0x38,983);fp_u64(fp_nodes[81],0,(uintptr_t)fp_private);dm_refuses(m,&b);
    dm_fixture();fp_u64(fp_nodes[69],0xE8,fp_at(80));fp_u64(fp_nodes[80],0x110,fp_at(64));dm_refuses(m,&b);
    dm_fixture();RdsScope *outer=rds_begin();LP_CHECK(outer);dm_refuses(m,&b);LP_CHECK(!rds_finish(outer,FALSE));
    HeapFree(GetProcessHeap(),0,m);HeapFree(GetProcessHeap(),0,g);
    printf("PASS db67_mods_binding checks=%u private_payload_reads=0 game_calls=0 input=0\n",fp_checks);return 0;
}
#endif
