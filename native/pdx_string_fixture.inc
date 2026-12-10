/* Real 16-byte representation proved in this exact EXE. */
static void fixture_pdx_heap(unsigned char *field,const char *value) {
    uintptr_t pointer=(uintptr_t)value; uint32_t length=(uint32_t)strlen(value),capacity=(length+1)|0x80000000u;
    memset(field,0,16); memcpy(field,&pointer,8); memcpy(field+8,&length,4); memcpy(field+12,&capacity,4);
}
static void fixture_pdx(unsigned char *field,const char *value) {
    size_t length=strlen(value);
    if(length>=15) { fixture_pdx_heap(field,value); return; }
    memset(field,0,16); memcpy(field,value,length+1); field[15]=(unsigned char)length;
}
