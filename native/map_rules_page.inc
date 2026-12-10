#ifndef EU5ACCESS_MAP_RULES_PAGE
#define EU5ACCESS_MAP_RULES_PAGE
/* Public singleton UI-variable key only. Constructor6B3E30/SetEDF6D0 and
 * dispatcher353BC50 were checked in Ghidra and instructions,20261014.
 * No enumeration of values and no native getter/setter call. */
typedef struct MrcPageState {
    uintptr_t array,allocator,bucket;
    uint32_t count,mask;
    unsigned char distance;
    unsigned page;
    BOOL exists;
} MrcPageState;
static uint32_t mrc_page_hash(void) {
    static const unsigned char key[]="gamerules_page";
    uint32_t h=0,k=0;
    for(unsigned i=0;i<12u;i+=4u) {
        k=(uint32_t)key[i]|((uint32_t)key[i+1u]<<8)|((uint32_t)key[i+2u]<<16)|((uint32_t)key[i+3u]<<24);
        k*=0xCC9E2D51u;k=(k<<15)|(k>>17);k*=0x1B873593u;h^=k;
        h=(h<<13)|(h>>19);h=h*5u+0xE6546B64u;
    }
    k=(uint32_t)key[12]|((uint32_t)key[13]<<8);k*=0xCC9E2D51u;k=(k<<15)|(k>>17);k*=0x1B873593u;h^=k;
    h^=14u;h=(h^(h>>16))*0x85EBCA6Bu;h=(h^(h>>13))*0xC2B2AE35u;return h^(h>>16);
}
static BOOL mrc_page_literal(uintptr_t at,const char *expected,BOOL *match) {
    unsigned char tag=0,bytes[16]={0};uint32_t length=0;uintptr_t pointer=at;
    if(!match)return FALSE;*match=FALSE;
    unsigned wanted=(unsigned)strlen(expected);
    if(wanted>15u || !read_exact(at+15u,&tag,1))return FALSE;
    if((signed char)tag>=0) {length=tag;if(length>15u)return FALSE;}
    else if(!read_exact(at,&pointer,8) || !ld_pointer(pointer) || !read_exact(at+8u,&length,4) || length>4096u)return FALSE;
    if(length!=wanted)return TRUE;
    if(!read_exact(pointer,bytes,wanted+1u) || bytes[wanted])return FALSE;
    *match=!memcmp(bytes,expected,wanted);return TRUE;
}
static BOOL mrc_page_sample(MrcPageState *out) {
    MrcPageState s={0};uintptr_t owner=(uintptr_t)GetModuleHandleW(NULL)+0x845D300u;
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!read_exact(owner+8u,&s.array,8) || !ld_pointer(s.array) ||
       !read_exact(owner+0x10u,&s.count,4) || !read_exact(owner+0x14u,&s.mask,4) ||
       s.mask>4095u || (s.mask&(s.mask+1u)) || s.count>s.mask+1u ||
       !read_exact(owner+0x18u,&s.distance,1) || s.distance==255u ||
       !read_exact(owner+0x20u,&s.allocator,8) || s.allocator!=(uintptr_t)GetModuleHandleW(NULL)+0x75C4660u)return FALSE;
    unsigned index=mrc_page_hash()&s.mask;BOOL ended=FALSE;
    for(unsigned probe=1u;probe<=255u;++probe,++index) {
        unsigned char distance=0;BOOL key=FALSE;
        if(index>=s.mask+s.distance+1u || !read_exact(s.array+(uintptr_t)index*40u+4u,&distance,1) || distance==255u)return FALSE;
        if(distance<probe){ended=TRUE;break;}
        if(!mrc_page_literal(s.array+(uintptr_t)index*40u+8u,"gamerules_page",&key))return FALSE;
        if(!key)continue;
        static const char *const values[]={"general_rules","mp_rules","flavour_rules"};
        s.bucket=s.array+(uintptr_t)index*40u;s.exists=TRUE;unsigned matches=0;
        for(unsigned i=0;i<3u;++i) {
            BOOL match=FALSE;if(!mrc_page_literal(s.bucket+24u,values[i],&match))return FALSE;
            if(match){s.page=i;++matches;}
        }
        if(matches!=1u)return FALSE;ended=TRUE;break;
    }
    /* Resource declares the default General page iff this key is absent. */
    if(!ended)return FALSE;*out=s;return TRUE;
}
#endif
