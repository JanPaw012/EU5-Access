#ifndef EU5ACCESS_MAP_VARS
#define EU5ACCESS_MAP_VARS
/* Exact EXE: map-vars-{predicate,lookup}-ghidra and independently decoded
 * instructions. E301E0 returns actual supplied GameLobby+500; HasValue leaf
 * 1810D10 -> EA76E0 compares two PdxStrings through the dictionary at +510.
 * This bounded RPM mirrors only the lookup for public key "tab" and compares
 * its value with public constant "country_list". Other values are never read.
 * No getter, setter, full dictionary enumeration or private text export. */
typedef struct MpVarsState {
    uintptr_t model,record,vtable,array;
    uint32_t type,generation,mask,count;
    unsigned char max_probe;
    BOOL known,selected;
} MpVarsState;

/* Seed zero, three-byte tail "tab": 37DC150 packs little endian, 37DC290
 * rotates by 15 and finalizes. Retain the arithmetic for auditability. */
static uint32_t mp_vars_tab_hash(void) {
    uint32_t k=0x00626174u*0xCC9E2D51u;
    k=(k<<15)|(k>>17);k*=0x1B873593u;k^=3u;
    k=(k^(k>>16))*0x85EBCA6Bu;k=(k^(k>>13))*0xC2B2AE35u;
    return k^(k>>16);
}
/* Length/tag and pointer are metadata. Bytes are inspected only if their
 * exact length matches the public constant; no other value is materialized. */
static BOOL mp_vars_literal(uintptr_t at,const char *literal,unsigned length,BOOL *matches) {
    signed char tag=0;uint32_t size=0;uintptr_t pointer=at;unsigned char bytes[13]={0};
    if(!matches) return FALSE;
    *matches=FALSE;
    if(!at || at>UINTPTR_MAX-16u || length>12u || !read_exact(at+15u,&tag,1)) return FALSE;
    if(tag>=0) {size=(unsigned char)tag;if(size>15u) return FALSE;}
    else if(!read_exact(at,&pointer,8) || !read_exact(at+8u,&size,4) ||
            !ld_pointer(pointer) || size>4096u) return FALSE;
    if(size!=length) return TRUE;
    if(pointer>UINTPTR_MAX-length-1u || !read_exact(pointer,bytes,length+1u) || bytes[length]) return FALSE;
    *matches=!memcmp(bytes,literal,length);return TRUE;
}
static BOOL mp_vars_sample(const NgLobbyProof *proof,MpVarsState *out) {
    MpVarsState s={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!proof || proof->records.count!=2 || proof->records.capacity!=2 ||
       !ld_pointer(proof->records.array) || proof->records.array>UINTPTR_MAX-128u ||
       !read_exact(base+0x8416A04u,&s.type,4) || !s.type || s.type>0xFFFFu || s.type==proof->type) return FALSE;
    for(unsigned i=0;i<2u;++i) {
        uintptr_t at=proof->records.array+(uintptr_t)i*64u;uint32_t type=0;
        unsigned char tag=0,supplied=0;
        if(!read_exact(at+0x38u,&type,4) || type!=proof->record_type[i]) return FALSE;
        if(type!=s.type) continue;
        if(s.record || !read_exact(at+0x30u,&tag,1) || tag!=1 ||
           !read_exact(at+0x3Cu,&supplied,1) || supplied!=1 || !read_exact(at,&s.model,8) ||
           !ld_pointer(s.model) || s.model>UINTPTR_MAX-0x529u ||
           !read_exact(s.model,&s.vtable,8) || s.vtable!=base+0x6319598u) return FALSE;
        s.record=at;
    }
    if(!s.record || !read_exact(s.model+0x508u,&s.generation,4) ||
       !read_exact(s.model+0x518u,&s.array,8) || !ld_pointer(s.array) ||
       !read_exact(s.model+0x520u,&s.count,4) ||
       !read_exact(s.model+0x524u,&s.mask,4) || s.mask>4095u || ((s.mask+1u)&s.mask) ||
       s.count>s.mask+1u || !read_exact(s.model+0x528u,&s.max_probe,1) || s.max_probe==255u ||
       s.array>UINTPTR_MAX-(uintptr_t)(s.mask+s.max_probe+2u)*40u) return FALSE;
    unsigned index=mp_vars_tab_hash()&s.mask;
    BOOL ended=FALSE;
    for(unsigned probe=1u;probe<=255u;++probe,++index) {
        unsigned char distance=0;BOOL key=FALSE;
        if(index>=s.mask+s.max_probe+1u ||
           !read_exact(s.array+(uintptr_t)index*40u+4u,&distance,1) || distance==255u) return FALSE;
        if(distance<probe) {ended=TRUE;break;}
        if(!mp_vars_literal(s.array+(uintptr_t)index*40u+8u,"tab",3u,&key)) return FALSE;
        if(key) {
            if(!mp_vars_literal(s.array+(uintptr_t)index*40u+24u,"country_list",12u,&s.selected)) return FALSE;
            ended=TRUE;break;
        }
    }
    if(!ended) return FALSE;
    s.known=TRUE;*out=s;return TRUE;
}
#endif
