/* Exact supported EXE: Ghidra PdxStringInitialize 0x371EA90 and consumers
 * in CreditsBuildText 0x2BD86A0. Byte +15 selects inline vs heap; +8 is
 * heap length and +12 is capacity with bit 31 set. No pointer-byte guessing.
 * Caller owns two buffers, each maximum+1 bytes. */
static BOOL pdx_read_utf8(uintptr_t field,char *bytes,char *repeat,unsigned maximum,unsigned *length) {
    unsigned char header[16],again[16]; uint32_t size,capacity; uintptr_t pointer;
    *length=0;
    if(!bytes || !repeat || !maximum || maximum>1024u*1024u || !read_exact(field,header,16)) return FALSE;
    if(!(header[15]&0x80)) {
        size=header[15];
        /* Capacity 15 includes the terminator; +15 itself is metadata. */
        if(size>14 || size>maximum || header[size] || (size && memchr(header,0,size))) return FALSE;
        memcpy(bytes,header,size+1);
    } else {
        memcpy(&pointer,header,8); memcpy(&size,header+8,4); memcpy(&capacity,header+12,4);
        capacity&=0x7FFFFFFFu;
        if(size>maximum || capacity<=size || pointer<0x10000u ||
           pointer>0x00007FFFFFFFFFFFULL-size-1 || !read_exact(pointer,bytes,(SIZE_T)size+1) ||
           bytes[size] || (size && memchr(bytes,0,size)) ||
           !read_exact(pointer,repeat,(SIZE_T)size+1) || memcmp(bytes,repeat,(SIZE_T)size+1)) return FALSE;
    }
    if(!read_exact(field,again,16) || memcmp(header,again,16)) return FALSE;
    *length=size; return TRUE;
}
