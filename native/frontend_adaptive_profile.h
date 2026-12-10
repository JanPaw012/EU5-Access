#ifndef EU5ACCESS_FRONTEND_ADAPTIVE_PROFILE_H
#define EU5ACCESS_FRONTEND_ADAPTIVE_PROFILE_H

/* MSVC RTTI and the context registry are located in the current PE image.
 * The result authorizes structural reads only. It carries no native entries. */
typedef struct FaType {
    const char *name;
    unsigned role, descriptor, locator, table;
} FaType;

typedef struct FaProfile {
    unsigned root_table, image_size, type_count, registry_count;
    unsigned registries[8];
    FaType types[24];
} FaProfile;

typedef struct FaRange {unsigned start,size;} FaRange;
typedef struct FaImage {
    const unsigned char *view;
    uintptr_t pointer_base;
    unsigned size;
    FaRange code, constants, data, unwind;
} FaImage;

static BOOL fa_contains(FaRange range,unsigned at,size_t size) {
    return at>=range.start && at-range.start<=range.size && size<=range.size-(at-range.start);
}

static uint32_t fa_word(const unsigned char *at) {
    uint32_t value;
    memcpy(&value,at,sizeof(value));
    return value;
}

static uintptr_t fa_pointer(const unsigned char *at) {
    uintptr_t value;
    memcpy(&value,at,sizeof(value));
    return value;
}

static BOOL fa_image(const unsigned char *view,BOOL preferred_base,FaImage *out) {
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER *)view;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<64 || dos->e_lfanew>4096)return FALSE;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64 *)(view+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
       nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
       nt->FileHeader.SizeOfOptionalHeader!=sizeof(nt->OptionalHeader) ||
       nt->FileHeader.NumberOfSections>32 || nt->OptionalHeader.SizeOfHeaders>65536u ||
       nt->OptionalHeader.SizeOfImage<65536u || nt->OptionalHeader.SizeOfImage>512u*1024u*1024u ||
       nt->OptionalHeader.NumberOfRvaAndSizes<=IMAGE_DIRECTORY_ENTRY_EXCEPTION)return FALSE;
    *out=(FaImage){.view=view,.size=nt->OptionalHeader.SizeOfImage,
        .pointer_base=preferred_base?(uintptr_t)nt->OptionalHeader.ImageBase:(uintptr_t)view};
    const IMAGE_SECTION_HEADER *section=(const IMAGE_SECTION_HEADER *)(nt+1);
    if((const unsigned char *)(section+nt->FileHeader.NumberOfSections)-view>nt->OptionalHeader.SizeOfHeaders)return FALSE;
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i) {
        const IMAGE_SECTION_HEADER *s=&section[i];
        FaRange range={s->VirtualAddress,s->Misc.VirtualSize};
        if(!range.size || !fa_contains((FaRange){0,out->size},range.start,range.size))return FALSE;
        const unsigned flags=s->Characteristics&(IMAGE_SCN_MEM_READ|IMAGE_SCN_MEM_WRITE|IMAGE_SCN_MEM_EXECUTE);
        FaRange *destination=NULL;
        if(!memcmp(s->Name,".text\0\0",8) && flags==(IMAGE_SCN_MEM_READ|IMAGE_SCN_MEM_EXECUTE))destination=&out->code;
        if(!memcmp(s->Name,".rdata\0",8) && flags==IMAGE_SCN_MEM_READ)destination=&out->constants;
        if(!memcmp(s->Name,".data\0\0",8) && flags==(IMAGE_SCN_MEM_READ|IMAGE_SCN_MEM_WRITE))destination=&out->data;
        if(!memcmp(s->Name,".pdata\0",8) && flags==IMAGE_SCN_MEM_READ)destination=&out->unwind;
        if(destination){if(destination->size)return FALSE;*destination=range;}
    }
    IMAGE_DATA_DIRECTORY exception=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    if(!out->code.size || !out->constants.size || !out->data.size || !exception.Size ||
       exception.Size%12u || !fa_contains(out->unwind,exception.VirtualAddress,exception.Size))return FALSE;
    out->unwind=(FaRange){exception.VirtualAddress,exception.Size};
    return TRUE;
}

static BOOL fa_type_name(const FaImage *image,unsigned descriptor,const char *name) {
    const size_t size=16+strlen(name)+1;
    return (fa_contains(image->data,descriptor,size) || fa_contains(image->constants,descriptor,size)) &&
        !memcmp(image->view+descriptor+16,name,size-16);
}

static BOOL fa_hierarchy(const FaImage *image,unsigned at,unsigned descriptor) {
    if(!fa_contains(image->constants,at,16) || fa_word(image->view+at))return FALSE;
    unsigned count=fa_word(image->view+at+8),list=fa_word(image->view+at+12);
    if(!count || count>128u || !fa_contains(image->constants,list,count*4u))return FALSE;
    for(unsigned i=0;i<count;++i) {
        unsigned base=fa_word(image->view+list+i*4u);
        if(!fa_contains(image->constants,base,24) || fa_word(image->view+base+4)>=count ||
           (!i && fa_word(image->view+base)!=descriptor))return FALSE;
    }
    return TRUE;
}

static BOOL fa_types(const FaImage *image,FaProfile *profile) {
    const FaRange ranges[]={image->data,image->constants};
    for(unsigned s=0;s<sizeof(ranges)/sizeof(*ranges);++s){
        const FaRange r=ranges[s];
        for(unsigned at=r.start;fa_contains(r,at,22);at+=8u){
            if(image->view[at+16]!='.' || image->view[at+17]!='?')continue;
            for(unsigned i=0;i<profile->type_count;++i){
                FaType *type=&profile->types[i];
                if(!fa_type_name(image,at,type->name))continue;
                if(type->descriptor)return FALSE;
                type->descriptor=at;
            }
        }
    }
    const FaRange r=image->constants;
    for(unsigned at=r.start;fa_contains(r,at,24);at+=4u){
        const unsigned char *p=image->view+at;
        if(fa_word(p)!=1 || fa_word(p+4) || fa_word(p+8) || fa_word(p+20)!=at)continue;
        unsigned descriptor=fa_word(p+12);
        for(unsigned i=0;i<profile->type_count;++i){
            FaType *type=&profile->types[i];
            if(descriptor!=type->descriptor)continue;
            if(!descriptor || type->locator || !fa_hierarchy(image,fa_word(p+16),descriptor))return FALSE;
            type->locator=at;
        }
    }
    for(unsigned at=r.start;fa_contains(r,at,16);at+=8u){
        uintptr_t locator=fa_pointer(image->view+at);
        if(locator<image->pointer_base+r.start || locator>=image->pointer_base+r.start+r.size)continue;
        for(unsigned i=0;i<profile->type_count;++i){
            FaType *type=&profile->types[i];
            if(!type->locator || locator!=image->pointer_base+type->locator)continue;
            uintptr_t first=fa_pointer(image->view+at+8);
            if(first<image->pointer_base || first-image->pointer_base>UINT32_MAX ||
               !fa_contains(image->code,(unsigned)(first-image->pointer_base),1) || type->table)return FALSE;
            type->table=at+8u;
        }
    }
    return TRUE;
}

static FaRange fa_function(const FaImage *image,unsigned address) {
    unsigned lo=0,hi=image->unwind.size/12u;
    while(lo<hi){
        unsigned mid=lo+(hi-lo)/2u;
        const unsigned char *entry=image->view+image->unwind.start+mid*12u;
        unsigned start=fa_word(entry),end=fa_word(entry+4);
        if(start<address){lo=mid+1;continue;}
        if(start>address){hi=mid;continue;}
        if(end>start && end-start<=2048u && fa_contains(image->code,start,end-start))return (FaRange){start,end-start};
        break;
    }
    return (FaRange){0};
}

static BOOL fa_code_has(const FaImage *image,FaRange function,const unsigned char *witness,size_t size) {
    if(size>function.size)return FALSE;
    for(unsigned j=0;j<=function.size-size;++j)
        if(!memcmp(image->view+function.start+j,witness,size))return TRUE;
    return FALSE;
}

static unsigned fa_rel32(unsigned origin,const unsigned char *operand) {
    int64_t result=(int64_t)origin+(int32_t)fa_word(operand);
    return result>0 && result<=UINT32_MAX?(unsigned)result:0;
}

static BOOL fa_registry_writer(const FaImage *image,FaRange writer) {
    static const unsigned char stride[]={0x48,0xc1,0xe3,0x04};
    static const unsigned char slot_test[]={0x80,0x7c,0x1e,0x20,0x01};
    static const unsigned char slot_commit[]={0x48,0x89,0x44,0x1e,0x18,0xc6,0x44,0x1e,0x20,0x01};
    return fa_code_has(image,writer,stride,sizeof(stride)) &&
        fa_code_has(image,writer,slot_test,sizeof(slot_test)) &&
        fa_code_has(image,writer,slot_commit,sizeof(slot_commit));
}

static BOOL fa_registry_call(const FaImage *image,FaRange function,BOOL (*matches)(const FaImage *,FaRange)) {
    for(unsigned j=0;j+5u<=function.size;++j){
        const unsigned char *call=image->view+function.start+j;
        if(*call!=0xe8)continue;
        FaRange target=fa_function(image,fa_rel32(function.start+j+5u,call+1));
        if(target.size && matches(image,target))return TRUE;
    }
    return FALSE;
}

static BOOL fa_registry_register(const FaImage *image,FaRange function) {
    static const unsigned char limit[]={0x83,0xfe,0x10};
    static const unsigned char slot_test[]={0x49,0xc1,0xe6,0x04,0x42,0x80,0x7c,0x33,0x20,0x00};
    return fa_code_has(image,function,limit,sizeof(limit)) && fa_code_has(image,function,slot_test,sizeof(slot_test)) &&
        fa_registry_call(image,function,fa_registry_writer);
}

static BOOL fa_registry_resolve(const FaImage *image,FaRange resolver) {
    static const unsigned char slot_test[]={0x48,0xc1,0xe0,0x04,0x80,0x7c,0x06,0x20,0x00};
    return fa_code_has(image,resolver,slot_test,sizeof(slot_test)) && fa_registry_call(image,resolver,fa_registry_register);
}

/* 5D52/5427 both have the same resolver/registrar/writer witnesses. The
 * RIP-relative operands and function ranges are read from this image. */
static BOOL fa_find_registries(const FaImage *image,FaProfile *profile) {
    static const unsigned char head[]={0x48,0x83,0xec,0x28,0x48,0x8d,0x0d};
    static const unsigned char tail[]={0x48,0x8b,0x00,0x48,0x83,0xc4,0x28,0xc3};
    for(unsigned row=0;row<image->unwind.size;row+=12u){
        const unsigned char *entry=image->view+image->unwind.start+row;
        unsigned start=fa_word(entry),end=fa_word(entry+4);
        if(end<start || end-start!=24u || !fa_contains(image->code,start,24))continue;
        const unsigned char *p=image->view+start;
        if(memcmp(p,head,sizeof(head)) || p[11]!=0xe8 || memcmp(p+16,tail,sizeof(tail)))continue;
        unsigned manager=fa_rel32(start+11,p+7);
        if(!fa_contains(image->data,manager,0x18u+256u))continue;
        FaRange resolver=fa_function(image,fa_rel32(start+16,p+12));
        if(!fa_registry_resolve(image,resolver))continue;
        const unsigned table=manager+0x18u;
        unsigned i=0;
        while(i<profile->registry_count && profile->registries[i]!=table)++i;
        if(i<profile->registry_count)continue;
        if(i>=sizeof(profile->registries)/sizeof(*profile->registries))return FALSE;
        profile->registries[profile->registry_count++]=table;
    }
    return profile->registry_count!=0;
}

static BOOL fa_profile(const unsigned char *view,BOOL preferred_base,
                       const FaType *roles,unsigned count,FaProfile *out) {
    ZeroMemory(out,sizeof(*out));
    if(!view || !count || count>sizeof(out->types)/sizeof(*out->types))return FALSE;
    FaProfile profile={.type_count=count};
    memcpy(profile.types,roles,count*sizeof(*roles));
    __try {
        FaImage image;
        if(!fa_image(view,preferred_base,&image) || !fa_types(&image,&profile))return FALSE;
        profile.image_size=image.size;
        if(!fa_find_registries(&image,&profile))return FALSE;
    }__except(EXCEPTION_EXECUTE_HANDLER){return FALSE;}
    *out=profile;
    return TRUE;
}

#endif
