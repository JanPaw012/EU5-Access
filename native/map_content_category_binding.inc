#ifndef EU5ACCESS_MAP_CONTENT_CATEGORY_BINDING
#define EU5ACCESS_MAP_CONTENT_CATEGORY_BINDING
#ifndef MCC_READ_TRANSACTION_ONLY
/* Read-only metadata proof of Content category toggles for exact EXE
 * C0DB...3683EF. No expression/getter evaluation, native call or input.
 * GameLobby+590 and Category+20 are distinct pointer vectors. Category+10
 * points to a full Country reference DWORD; it is never a Country pointer.
 * The complete observed button event and physical supplied-record ancestry
 * remain separate from HWND enabled/focus/modal/native picker conditions. */
#define MCC_CATEGORY_LIMIT 64u
#define MCC_ITEM_LIMIT 4096u
#define MCC_PATH_LIMIT MPP_DEPTH_LIMIT
typedef struct MpContentCategoryModel {
    uintptr_t game,category,vtable,country_reference;
    LoadGameVector categories,items;
    uintptr_t member[MCC_CATEGORY_LIMIT];
    uint32_t fullref,discriminator,category_type,item_type;
    unsigned index;
} MpContentCategoryModel;
typedef struct MpContentCategoryLiteral {
    uintptr_t address,descriptor,representation,indirect,string_pointer;
    uint32_t length,argument_index;
    signed char tag;
    unsigned char bytes[8];
} MpContentCategoryLiteral;
static BOOL mcc_reference_pointer(uintptr_t p) {
    /* A TPdxRef DWORD is not an eight-byte-aligned object pointer. */
    return p>=0x10000u && p<=0x00007FFFFFFFFFFBULL && !(p&3u);
}

/* This does not resolve CountryDB or a selected provider on its own. The
 * enclosing panel/layout check proves those identities before and after.
 * Stamp the whole small category vector; don't infer membership from a name
 * or require the categories' Item vectors to be globally disjoint. */
static BOOL mcc_category_model_sample(uintptr_t game,uintptr_t category,uint32_t fullref,
                                      MpContentCategoryModel *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MpContentCategoryModel m={0};
    LoadGameVector repeat={0};unsigned found=0u;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));m.game=game;m.category=category;m.fullref=fullref;
    if(fullref==UINT32_MAX || !ld_pointer(game) || game>UINTPTR_MAX-0x5A0u ||
       !ach_vt(game,0x6319598u) || !ld_pointer(category) || category>UINTPTR_MAX-0x30u ||
       !read_exact(base+0x83B8858u,&m.category_type,4) || !m.category_type || m.category_type>0xFFFFu ||
       !read_exact(base+0x83B4F9Cu,&m.item_type,4) || !m.item_type || m.item_type>0xFFFFu ||
       m.category_type==m.item_type ||
       !ld_vector(game+0x590u,MCC_CATEGORY_LIMIT,8u,&m.categories) || m.categories.count<=0) return FALSE;
    for(unsigned i=0;i<(unsigned)m.categories.count;++i) {
        if(!read_exact(m.categories.array+(uintptr_t)i*8u,&m.member[i],8) ||
           !ld_pointer(m.member[i]) || !ach_vt(m.member[i],0x639D8E8u)) return FALSE;
        for(unsigned j=0;j<i;++j) if(m.member[j]==m.member[i]) return FALSE;
        if(m.member[i]==category) {m.index=i;++found;}
    }
    if(found!=1u || !read_exact(category,&m.vtable,8) || m.vtable!=base+0x639D8E8u ||
       !read_exact(category+0x10u,&m.country_reference,8) || !mcc_reference_pointer(m.country_reference) ||
       m.country_reference>UINTPTR_MAX-4u || !read_exact(m.country_reference,&m.fullref,4) || m.fullref!=fullref ||
       !read_exact(category+0x18u,&m.discriminator,4) ||
       !ld_vector(category+0x20u,MCC_ITEM_LIMIT,8u,&m.items) || m.items.count<=0 ||
       !ld_vector(game+0x590u,MCC_CATEGORY_LIMIT,8u,&repeat) || memcmp(&m.categories,&repeat,sizeof(repeat))) return FALSE;
    *out=m;return TRUE;
}
static BOOL mcc_category_model(uintptr_t game,uintptr_t category,uint32_t fullref,
                               MpContentCategoryModel *out) {
    MpContentCategoryModel first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mcc_category_model_sample(game,category,fullref,&first) ||
       !mcc_category_model_sample(game,category,fullref,&second) || memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}

/* Only the public compiled literal "category" is inspected. The PdxString
 * active-union convention is shared with the proved tab/country_list literal
 * reader; inactive capacity/padding and unknown strings are never copied. */
static BOOL mcc_literal_binding(uintptr_t address,MpContentCategoryLiteral *out) {
    static const unsigned char expected[8]={'c','a','t','e','g','o','r','y'};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MpContentCategoryLiteral l={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));l.address=address;
    if(!ld_pointer(address) || address>UINTPTR_MAX-48u ||
       !read_exact(address,&l.descriptor,8) || (l.descriptor&~(uintptr_t)1)!=base+0x75C46C8u) return FALSE;
    l.representation=address+8u;
    if(l.descriptor&1u) {
        if(!read_exact(address+8u,&l.indirect,8) || !ld_pointer(l.indirect) || l.indirect>UINTPTR_MAX-16u) return FALSE;
        l.representation=l.indirect;
    }
    if(!read_exact(l.representation+15u,&l.tag,1)) return FALSE;
    if(l.tag>=0) {l.length=(unsigned char)l.tag;l.string_pointer=l.representation;}
    else if(!read_exact(l.representation,&l.string_pointer,8) ||
            !read_exact(l.representation+8u,&l.length,4)) return FALSE;
    if(l.length!=sizeof(expected) || !l.string_pointer || l.string_pointer>UINTPTR_MAX-l.length ||
       !read_exact(l.string_pointer,l.bytes,l.length) || memcmp(l.bytes,expected,sizeof(expected)) ||
       !read_exact(address+0x28u,&l.argument_index,4) || l.argument_index) return FALSE;
    *out=l;return TRUE;
}

typedef struct MccCategoryRecord {
    uintptr_t record,descriptor,representation,indirect,value,getter;
    unsigned char tag,supplied;
} MccCategoryRecord;
typedef struct MccNestedBinding {
    uintptr_t address,wrapper;
    AmBindingVector args;
    uint32_t type,argument_index;
    int32_t passed,kind,dependency;
    unsigned char flag;
} MccNestedBinding;
typedef struct MccExpressionBinding {
    uintptr_t address,wrapper,argument,argument_wrapper;
    AmBindingVector nested,args,literals,dependencies;
    uint32_t type,dependency_type[2],argument_type;
    int32_t passed,kind,dependency,argument_kind;
    unsigned char flag;
    MccNestedBinding name;
    MpContentCategoryLiteral literal;
} MccExpressionBinding;
typedef struct MccEventBinding {
    uintptr_t button,manager,single,confirm,before,pending,mode_owner;
    uintptr_t action_record,callback,function,owner,side,global;
    AmBindingVector actions,callbacks,contexts,other[6];
    uint32_t descriptor,codes[3];
    unsigned char enabled,action_tag;
    MccExpressionBinding expression;
} MccEventBinding;

/* Runtime PID38524, Content page3, exact registered Category type827.
 * Unsupplied tag0 ignores all inactive q8..q28 bytes (the probe demonstrates
 * reused string/padding there). Only supplied tag3 reads its CPdxPtr active
 * representation and exact extractor15823D0; this is not TypeCategory825. */
static BOOL mcc_category_record(const AmBindingVector *records,const uint32_t *types,
                                uint32_t type,MccCategoryRecord *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MccCategoryRecord r={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!records || !types || !type || records->count<0 || records->count>ST_BINDING_RECORDS) return FALSE;
    for(int32_t i=0;i<records->count;++i) {
        uintptr_t at=records->array+(uintptr_t)i*64u;uint32_t current_type=0;
        if(!ld_pointer(at) || at>UINTPTR_MAX-64u || !read_exact(at+0x38u,&current_type,4) || current_type!=types[i]) return FALSE;
        if(current_type!=type) continue;
        if(r.record || !ld_pointer(at) || at>UINTPTR_MAX-64u ||
           !read_exact(at+0x30u,&r.tag,1) || !read_exact(at+0x3Cu,&r.supplied,1) || r.supplied>1u) return FALSE;
        r.record=at;
        if(!r.supplied) {
            if(r.tag || !read_exact(at,&r.value,8) || r.value) return FALSE;
        } else {
            if(r.tag!=3u || !read_exact(at,&r.descriptor,8) ||
               (r.descriptor&~(uintptr_t)1u)!=base+0x75EFA98u ||
               !read_exact(at+0x28u,&r.getter,8) || r.getter!=base+0x15823D0u) return FALSE;
            r.representation=at+8u;
            if(r.descriptor&1u) {
                if(!read_exact(at+8u,&r.indirect,8) || !ld_pointer(r.indirect) || r.indirect>UINTPTR_MAX-8u) return FALSE;
                r.representation=r.indirect;
            }
            if(!read_exact(r.representation,&r.value,8) || !ld_pointer(r.value) || !ach_vt(r.value,0x639D8E8u)) return FALSE;
        }
    }
    *out=r;return TRUE;
}

/* Exactly the observed two dependencies, one dynamic GetName operand,
 * one Vars getter and one public literal. No extras, recursion or evaluation.
 * Arguments32's +10 label and nested96 padding are deliberately ignored. */
static BOOL mcc_expression_binding(uintptr_t address,uint32_t category_type,uint32_t game_type,
                                   MccExpressionBinding *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MccExpressionBinding e={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));e.address=address;
    if(!category_type || !game_type || category_type==game_type ||
       !ld_pointer(address) || address>UINTPTR_MAX-0xC8u ||
       !am_binding_vector(address,1u,96u,1,&e.nested) ||
       !am_binding_vector(address+0x18u,1u,32u,1,&e.args) ||
       !am_binding_vector(address+0xA0u,1u,48u,1,&e.literals) ||
       !am_binding_vector(address+0xB8u,2u,8u,2,&e.dependencies) ||
       !read_exact(address+0x34u,&e.passed,4) || e.passed ||
       !read_exact(address+0x38u,&e.kind,4) || e.kind!=3 ||
       !read_exact(address+0x40u,&e.wrapper,8) || e.wrapper!=base+0x1848560u ||
       !read_exact(address+0x58u,&e.type,4) || e.type!=game_type ||
       !read_exact(address+0x5Cu,&e.flag,1) || e.flag ||
       !read_exact(address+0x64u,&e.dependency,4) || e.dependency!=1 ||
       !read_exact(e.dependencies.array,&e.dependency_type[0],4) || e.dependency_type[0]!=category_type ||
       !read_exact(e.dependencies.array+8u,&e.dependency_type[1],4) || e.dependency_type[1]!=game_type) return FALSE;
    e.argument=e.args.array;
    if(!read_exact(e.argument,&e.argument_type,4) || e.argument_type ||
       !read_exact(e.argument+4u,&e.argument_kind,4) || e.argument_kind!=1 ||
       !read_exact(e.argument+8u,&e.argument_wrapper,8) || e.argument_wrapper!=base+0xE301E0u ||
       !mcc_literal_binding(e.literals.array,&e.literal)) return FALSE;
    MccNestedBinding *n=&e.name;n->address=e.nested.array;
    if(!am_binding_vector(n->address,0u,32u,0,&n->args) ||
       !read_exact(n->address+0x1Cu,&n->passed,4) || n->passed ||
       !read_exact(n->address+0x20u,&n->kind,4) || n->kind!=2 ||
       !read_exact(n->address+0x28u,&n->wrapper,8) || n->wrapper!=base+0x1580500u ||
       !read_exact(n->address+0x40u,&n->type,4) || n->type!=category_type ||
       !read_exact(n->address+0x44u,&n->flag,1) || n->flag!=1u ||
       !read_exact(n->address+0x48u,&n->argument_index,4) || n->argument_index!=1u ||
       !read_exact(n->address+0x4Cu,&n->dependency,4) || n->dependency) return FALSE;
    *out=e;return TRUE;
}
static BOOL mcc_event_sample(uintptr_t button,uint32_t category_type,uint32_t game_type,
                             MccEventBinding *out) {
    const unsigned groups[6]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),expression=0;MccEventBinding b={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));b.button=button;
    if(!ld_pointer(button) || button>UINTPTR_MAX-0xA20u || !ach_vt(button,BUTTON_VTABLE_RVA) ||
       !read_exact(button+0xA00u,&b.manager,8) || !ld_pointer(b.manager) || b.manager>UINTPTR_MAX-0x178u ||
       !ach_vt(b.manager,0x62FA988u) ||
       !read_exact(b.manager+0x88u,&b.single,8) || !ld_pointer(b.single) || b.single>UINTPTR_MAX-0x1Cu ||
       !ach_vt(b.single,0x631D9B8u) ||
       !read_exact(b.manager+0x10u,&b.confirm,8) || b.confirm ||
       !read_exact(b.manager+0x130u,&b.before,8) || b.before ||
       !read_exact(b.manager+0x170u,&b.pending,8) || b.pending ||
       !read_exact(b.single+0x10u,&b.mode_owner,8) || b.mode_owner!=button ||
       !read_exact(b.single+0x18u,&b.descriptor,4) || b.descriptor) return FALSE;
    for(unsigned i=0;i<6u;++i) if(!am_binding_vector(button+groups[i],0u,72u,0,&b.other[i])) return FALSE;
    if(!am_binding_vector(button+0xA08u,1u,0x270u,1,&b.actions)) return FALSE;
    b.action_record=b.actions.array;
    if(!read_exact(b.action_record+0x268u,&b.action_tag,1) || b.action_tag ||
       !read_exact(b.action_record+0xD0u,&b.enabled,1) ||
       !read_exact(b.action_record+0xB4u,b.codes,12) || b.codes[0] || b.codes[1] || b.codes[2] ||
       !read_exact(b.action_record+0xC0u,&b.side,8) || b.side ||
       !read_exact(b.action_record+0xC8u,&b.global,8) || b.global ||
       !am_binding_vector(b.action_record,1u,72u,1,&b.callbacks) ||
       !am_binding_vector(b.action_record+0x20u,0u,8u,0,&b.contexts) ||
       !read_exact(b.callbacks.array+0x40u,&b.callback,8) || !ld_pointer(b.callback) || b.callback>UINTPTR_MAX-24u ||
       !ach_vt(b.callback,0x630B4B0u) ||
       !read_exact(base+0x630B4B0u+0x10u,&b.function,8) || b.function!=base+0xE75C20u ||
       !read_exact(b.callback+8u,&b.owner,8) || b.owner!=button ||
       !read_exact(b.callback+0x10u,&expression,8) ||
       !mcc_expression_binding(expression,category_type,game_type,&b.expression)) return FALSE;
    *out=b;return TRUE;
}

/* Same hash as 37DC150/37DC290, two little-endian blocks of the public
 * key category. The add-before-times-five is retained from instructions. */
static uint32_t mcc_category_hash(void) {
    const uint32_t block[2]={0x65746163u,0x79726F67u};uint32_t h=0u;
    for(unsigned i=0;i<2u;++i) {
        uint32_t k=block[i]*0xCC9E2D51u;k=(k<<15)|(k>>17);k*=0x1B873593u;
        h^=k;h=(h<<13)|(h>>19);h=(h+0xFADDAF14u)*5u;
    }
    h^=8u;h=(h^(h>>16))*0x85EBCA6Bu;h=(h^(h>>13))*0xC2B2AE35u;return h^(h>>16);
}
#define MCC_PUBLIC_NAME_LIMIT 8192u
typedef struct MccPublicStringStamp {
    uintptr_t field,pointer;
    uint32_t length,capacity;
    uint64_t compared_digest;
    signed char tag;
    BOOL matches;
} MccPublicStringStamp;
typedef struct MccVarsCategoryState {
    uintptr_t game,array,bucket;
    uint32_t generation,count,mask;
    unsigned index,probe;
    unsigned char max_probe,distance;
    BOOL found,selected;
    MccPublicStringStamp key,value;
} MccVarsCategoryState;
/* Unknown-key values are never read. A value is inspected only in the
 * verified public category bucket, and only when its length equals the
 * already public raw GetName TEXT. No cleaned-caption substitution. */
static BOOL mcc_public_equals(uintptr_t field,const char *expected,unsigned length,
                              MccPublicStringStamp *out) {
    MccPublicStringStamp s={0};unsigned char bytes[128]={0};BOOL ok=FALSE;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));s.field=field;s.pointer=field;
    do {
        if(!expected || !length || length>MCC_PUBLIC_NAME_LIMIT || !field || field>UINTPTR_MAX-16u ||
           !read_exact(field+15u,&s.tag,1)) break;
        if(s.tag>=0) {s.length=(unsigned char)s.tag;if(s.length>14u) break;}
        else if(!read_exact(field,&s.pointer,8) || !read_exact(field+8u,&s.length,4) ||
                !read_exact(field+12u,&s.capacity,4) || !(s.capacity&0x80000000u) ||
                (s.capacity&0x7FFFFFFFu)<=s.length || !s.pointer || s.pointer<0x10000u ||
                s.length>MCC_PUBLIC_NAME_LIMIT || s.pointer>0x00007FFFFFFFFFFFULL-s.length-1u) break;
        if(s.length!=length) {ok=TRUE;break;}
        s.compared_digest=1469598103934665603ULL;s.matches=TRUE;
        unsigned offset=0u;
        while(offset<=length) {
            unsigned size=length+1u-offset;if(size>sizeof(bytes)) size=(unsigned)sizeof(bytes);
            if(s.pointer>UINTPTR_MAX-offset || !read_exact(s.pointer+offset,bytes,size)) break;
            for(unsigned i=0;i<size;++i) {
                unsigned pos=offset+i;
                if(pos==length) {if(bytes[i]) {offset=length+2u;break;}}
                else {
                    if(!bytes[i]) {offset=length+2u;break;}
                    if(bytes[i]!=(unsigned char)expected[pos]) s.matches=FALSE;
                    s.compared_digest=(s.compared_digest^bytes[i])*1099511628211ULL;
                }
            }
            if(offset>length) break;
            offset+=size;
        }
        if(offset!=length+1u) break;
        ok=TRUE;
    } while(0);
    SecureZeroMemory(bytes,sizeof(bytes));if(ok) *out=s;return ok;
}
static BOOL mcc_vars_category_sample(uintptr_t game,const char *raw_name,unsigned length,
                                     MccVarsCategoryState *out) {
    MccVarsCategoryState s={0};BOOL ended=FALSE;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));s.game=game;
    if(!raw_name || !length || length>MCC_PUBLIC_NAME_LIMIT || !ld_pointer(game) ||
       game>UINTPTR_MAX-0x529u || !ach_vt(game,0x6319598u) ||
       !read_exact(game+0x508u,&s.generation,4) || !read_exact(game+0x518u,&s.array,8) || !ld_pointer(s.array) ||
       !read_exact(game+0x520u,&s.count,4) || !read_exact(game+0x524u,&s.mask,4) ||
       s.mask>4095u || ((s.mask+1u)&s.mask) || s.count>s.mask+1u ||
       !read_exact(game+0x528u,&s.max_probe,1) || s.max_probe==255u ||
       s.array>UINTPTR_MAX-(uintptr_t)(s.mask+s.max_probe+2u)*40u) return FALSE;
    unsigned index=mcc_category_hash()&s.mask;
    for(unsigned probe=1u;probe<=255u;++probe,++index) {
        s.index=index;s.probe=probe;
        if(index>=s.mask+s.max_probe+1u) return FALSE;
        s.bucket=s.array+(uintptr_t)index*40u;
        if(!read_exact(s.bucket+4u,&s.distance,1) || s.distance==255u) return FALSE;
        if(s.distance<probe) {ended=TRUE;break;}
        if(!mcc_public_equals(s.bucket+8u,"category",8u,&s.key)) return FALSE;
        if(s.key.matches) {
            if(!mcc_public_equals(s.bucket+24u,raw_name,length,&s.value)) return FALSE;
            s.found=TRUE;s.selected=s.value.matches;ended=TRUE;break;
        }
    }
    if(!ended) return FALSE;
    *out=s;return TRUE;
}
static BOOL mcc_expanded_flags(uint32_t expanded_arrow,uint32_t collapsed_arrow,
                               uint32_t list_flags,unsigned list_count,unsigned item_count,
                               BOOL selected,BOOL *out) {
    if(!out) return FALSE;
    *out=FALSE;
    if(selected!=FALSE && selected!=TRUE) return FALSE;
    if(selected) {
        if(expanded_arrow!=0x4020u || collapsed_arrow!=0x4038u || list_flags!=0x4020u ||
           !item_count || list_count!=item_count) return FALSE;
        *out=TRUE;return TRUE;
    }
    /* Reverse measurement39124: Toggle hides the list and removes Vars'
     * category selection but can retain exactly its previously built rows.
     * Count alone never establishes closure; Vars and all three flags above
     * remain mandatory, and the caller proves reciprocal children twice. */
    return expanded_arrow==0x4038u && collapsed_arrow==0x4020u && list_flags==0x4038u &&
        (!list_count || (item_count && item_count<=MCC_ITEM_LIMIT && list_count==item_count));
}
typedef struct MccContentItemModel {
    uintptr_t category,item,vtable;
    LoadGameVector items;
    uint32_t type;
    unsigned index;
} MccContentItemModel;
static BOOL mcc_item_model_sample(uintptr_t category,uintptr_t item,uint32_t type,MccContentItemModel *out) {
    MccContentItemModel m={0};LoadGameVector repeat={0};unsigned found=0u;uint32_t current_type=0u;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));m.category=category;m.item=item;m.type=type;
    if(!ld_pointer(category) || category>UINTPTR_MAX-0x30u || !ach_vt(category,0x639D8E8u) ||
       !ld_pointer(item) || !read_exact(item,&m.vtable,8) || m.vtable!=(uintptr_t)GetModuleHandleW(NULL)+0x639CB00u ||
       !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x83B4F9Cu,&current_type,4) || !type || type!=current_type ||
       !ld_vector(category+0x20u,MCC_ITEM_LIMIT,8u,&m.items) || m.items.count<=0) return FALSE;
    for(unsigned i=0;i<(unsigned)m.items.count;++i) {
        uintptr_t member=0;
        if(!read_exact(m.items.array+(uintptr_t)i*8u,&member,8) || !ld_pointer(member) || !ach_vt(member,0x639CB00u)) return FALSE;
        if(member==item) {m.index=i;++found;}
    }
    if(found!=1u || !ld_vector(category+0x20u,MCC_ITEM_LIMIT,8u,&repeat) || memcmp(&m.items,&repeat,sizeof(repeat))) return FALSE;
    *out=m;return TRUE;
}
/* Item is a distinct active CPdxPtr descriptor/extractor from Category.
 * Ignore the union of every unrelated record and tag0's inactive q8..q28. */
static BOOL mcc_item_record(const AmBindingVector *records,const uint32_t *types,uint32_t type,MccCategoryRecord *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);MccCategoryRecord r={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!records || !types || !type || records->count<0 || records->count>ST_BINDING_RECORDS) return FALSE;
    for(int32_t i=0;i<records->count;++i) {
        uintptr_t at=records->array+(uintptr_t)i*64u;uint32_t current_type=0;
        if(!ld_pointer(at) || at>UINTPTR_MAX-64u || !read_exact(at+0x38u,&current_type,4) || current_type!=types[i]) return FALSE;
        if(current_type!=type) continue;
        if(r.record || !read_exact(at+0x30u,&r.tag,1) || !read_exact(at+0x3Cu,&r.supplied,1) || r.supplied>1u) return FALSE;
        r.record=at;
        if(!r.supplied) {
            if(r.tag || !read_exact(at,&r.value,8) || r.value) return FALSE;
        } else {
            if(r.tag!=3u || !read_exact(at,&r.descriptor,8) || (r.descriptor&~(uintptr_t)1u)!=base+0x75EF9E0u ||
               !read_exact(at+0x28u,&r.getter,8) || r.getter!=base+0x1582590u) return FALSE;
            r.representation=at+8u;
            if(r.descriptor&1u) {
                if(!read_exact(at+8u,&r.indirect,8) || !ld_pointer(r.indirect) || r.indirect>UINTPTR_MAX-8u) return FALSE;
                r.representation=r.indirect;
            }
            if(!read_exact(r.representation,&r.value,8) || !ld_pointer(r.value) || !ach_vt(r.value,0x639CB00u)) return FALSE;
        }
    }
    *out=r;return TRUE;
}
typedef struct MccFocusWidget {
    uintptr_t widget,vtable,parent,context,array;
    uint32_t flags,alpha[2],capacity,count;
    unsigned slot;
} MccFocusWidget;
typedef struct MccFocusHeader {
    MccFocusWidget button,header,category,row,name,count;
    uintptr_t data,redirect,button_child;
    AmBindingVector records;
    MccCategoryRecord record;
    MpContentCategoryModel model;
    uint32_t type[ST_BINDING_RECORDS];
    unsigned char initialized;
} MccFocusHeader;
/* Minimal physical bootstrap, not a focus/modal exception by itself.
 * The production caller proves the complete event, shared typed panel,
 * selected Country/source and exact Content-page ancestry afterward. */
static BOOL mcc_focus_widget(uintptr_t widget,uintptr_t parent,uintptr_t context,
                             unsigned vt,unsigned flags,unsigned count,unsigned slot,MccFocusWidget *out) {
    MccFocusWidget n={0};uint32_t raw=0u;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));n.widget=widget;n.slot=slot;
    if(!ld_pointer(widget) || widget>UINTPTR_MAX-0x118u ||
       !read_exact(widget,&n.vtable,8) || n.vtable!=(uintptr_t)GetModuleHandleW(NULL)+vt ||
       !read_exact(widget+0xF0u,&n.parent,8) || n.parent!=parent ||
       !read_exact(widget+0xE0u,&n.context,8) || n.context!=context ||
       !read_exact(widget+0xD8u,&raw,4) || (raw&0xFFFFFu)!=flags ||
       !read_exact(widget+0x110u,n.alpha,8) || n.alpha[0]!=0x3F800000u || n.alpha[1]!=0x3F800000u ||
       !read_exact(widget+0xF8u,&n.array,8) || !read_exact(widget+0x100u,&n.capacity,4) ||
       !read_exact(widget+0x104u,&n.count,4) || n.count!=count || n.capacity<n.count || n.capacity>4096u ||
       (count && (!ld_pointer(n.array) || n.array>UINTPTR_MAX-(uintptr_t)count*8u))) return FALSE;
    n.flags=raw&0xFFFFFu;*out=n;return TRUE;
}
static BOOL mcc_focus_header_sample(uintptr_t game,uint32_t fullref,uint32_t category_type,
                                    uintptr_t context,uintptr_t focus,MccFocusHeader *out) {
    MccFocusHeader h={0};uintptr_t header=0,category=0,parent=0,row=0,name=0,count=0;
    uintptr_t linked[6]={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(context) || !ld_pointer(focus) || focus>UINTPTR_MAX-0xF8u ||
       !read_exact(focus+0xF0u,&header,8) || !ld_pointer(header) || header>UINTPTR_MAX-0xF8u ||
       !read_exact(header+0xF0u,&category,8) || !ld_pointer(category) || category>UINTPTR_MAX-0xF8u ||
       !read_exact(category+0xF0u,&parent,8) || !ld_pointer(parent) ||
       !mcc_focus_widget(focus,header,context,0x631BF20u,0x6000u,1u,0u,&h.button) ||
       !mcc_focus_widget(header,category,context,0x6315CE8u,0x4020u,2u,0u,&h.header) ||
       !mcc_focus_widget(category,parent,context,0x630FE00u,0x4020u,2u,0u,&h.category) ||
       !read_exact(h.header.array,linked,16) || linked[0]!=focus || !ld_pointer(linked[1]) || linked[1]==focus ||
       !read_exact(h.category.array,linked+2u,16) || linked[2]!=header || !ld_pointer(linked[3]) || linked[3]==header) return FALSE;
    uintptr_t button_child_parent=0,button_child_context=0;
    if(!read_exact(h.button.array,&h.button_child,8) || !ld_pointer(h.button_child) || h.button_child==focus ||
       h.button_child>UINTPTR_MAX-0xF8u || !read_exact(h.button_child+0xF0u,&button_child_parent,8) || button_child_parent!=focus ||
       !read_exact(h.button_child+0xE0u,&button_child_context,8) || button_child_context!=context) return FALSE;
    row=linked[1];
    if(!mcc_focus_widget(row,header,context,0x630F7E0u,0x4020u,6u,1u,&h.row) ||
       !read_exact(h.row.array,linked,sizeof(linked))) return FALSE;
    for(unsigned i=0;i<6u;++i) {
        uintptr_t child_parent=0,child_context=0;
        if(!ld_pointer(linked[i]) || linked[i]>UINTPTR_MAX-0xF8u ||
           !read_exact(linked[i]+0xF0u,&child_parent,8) || child_parent!=row ||
           !read_exact(linked[i]+0xE0u,&child_context,8) || child_context!=context) return FALSE;
        for(unsigned j=0;j<i;++j) if(linked[j]==linked[i]) return FALSE;
    }
    name=linked[1];count=linked[3];
    if(!mcc_focus_widget(name,row,context,0x630BC60u,0x4020u,0u,1u,&h.name) ||
       !mcc_focus_widget(count,row,context,0x630BC60u,0x4020u,0u,3u,&h.count) ||
       !read_exact(category+0xE8u,&h.data,8) || !ld_pointer(h.data) || h.data>UINTPTR_MAX-0x102u ||
       !read_exact(h.data+0x101u,&h.initialized,1) || h.initialized!=1u ||
       !read_exact(h.data+0xF8u,&h.redirect,8) || (h.redirect && h.redirect!=parent) ||
       !am_binding_vector(h.data+0x90u,ST_BINDING_RECORDS,64u,-1,&h.records)) return FALSE;
    for(int32_t i=0;i<h.records.count;++i) if(!read_exact(h.records.array+(uintptr_t)i*64u+0x38u,&h.type[i],4)) return FALSE;
    if(!mcc_category_record(&h.records,h.type,category_type,&h.record) || !h.record.supplied ||
       !mcc_category_model(game,h.record.value,fullref,&h.model)) return FALSE;
    *out=h;return TRUE;
}
/* mpp_path_slots includes the page root's own slot. Thus the measured
 * 2/0/0/2/0/0/0/category/0/0 path has ten nodes, and page is reverse9.
 * Check the same slot sequence without treating its leading2 as a child. */
static BOOL mcc_focus_content_path(unsigned depth,uintptr_t page,const uintptr_t *widgets,const unsigned *slot) {
    static const unsigned expected[7]={0u,0u,0u,2u,0u,0u,2u};
    if(!widgets || !slot || !ld_pointer(page) || depth<=9u || depth>MCC_PATH_LIMIT || widgets[9]!=page ||
       slot[0] || slot[1] || slot[2]>=MCC_CATEGORY_LIMIT) return FALSE;
    for(unsigned i=0;i<7u;++i) if(slot[i+3u]!=expected[i]) return FALSE;
    return TRUE;
}

#if !defined(MCC_HELPERS_ONLY) || defined(MCC_READ_STAMPS_TEST)
typedef struct MpContentCategoryBinding {
    MpCountryPanelLayout panel;
    MpContentCategoryModel model;
    MccEventBinding event;
    MpCountryPanelNode path[MCC_PATH_LIMIT],label,count,row;
    StBindingNode game_node[MCC_PATH_LIMIT];
    MccCategoryRecord category_node[MCC_PATH_LIMIT];
    uintptr_t category_owner,game_record;
    unsigned item_index,depth,category_depth,game_depth,button_node,label_node,count_node;
    uint32_t game_type,shown_count;
    WCHAR caption[96];
} MpContentCategoryBinding;
#endif

#ifndef MCC_HELPERS_ONLY
static BOOL mcc_count_text(const WCHAR *text,uint32_t *out) {
    uint32_t value=0u;unsigned length=0u;
    if(!text || !out || !text[0]) return FALSE;
    for(;text[length];++length) {
        if(length>=10u || text[length]<L'0' || text[length]>L'9' || value>UINT32_MAX/10u) return FALSE;
        uint32_t digit=(uint32_t)(text[length]-L'0');
        if(value==UINT32_MAX/10u && digit>UINT32_MAX%10u) return FALSE;
        value=value*10u+digit;
    }
    if(!value || value>MCC_ITEM_LIMIT) return FALSE;
    *out=value;return TRUE;
}
static BOOL mcc_caption_current(const MpContentCategoryBinding *cached) {
    WCHAR caption[MPP_TEXT_CAPACITY]={0},count[MPP_TEXT_CAPACITY]={0};BOOL empty=TRUE,ok=FALSE;
    do {
        uint32_t value=0u;
        if(!mpp_text_read(cached->label.widget,caption,&empty) || empty ||
           !mpp_plain_public_text(caption,MPP_TEXT_CAPACITY) || wcscmp(caption,cached->caption) ||
           !mpp_text_read(cached->count.widget,count,&empty) || empty ||
           !mpp_plain_public_text(count,MPP_TEXT_CAPACITY) || !mcc_count_text(count,&value) ||
           value!=cached->shown_count) break;
        ok=TRUE;
    } while(0);
    SecureZeroMemory(caption,sizeof(caption));SecureZeroMemory(count,sizeof(count));return ok;
}
static BOOL mcc_path_sample(const MapDocument *doc,MpContentCategoryBinding *binding) {
    uintptr_t widget=binding->event.button,child=0;
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    while(binding->depth<MCC_PATH_LIMIT) {
        unsigned i=binding->depth;StBindingNode *n=&binding->game_node[i];MpCountryPanelNode *p=&binding->path[i];
        for(unsigned j=0;j<i;++j) if(binding->path[j].widget==widget) return FALSE;
        if(!st_binding_node(widget,child,binding->game_type,n) || n->context!=doc->layout.proof.context ||
           (n->flags&(8u|2u|16u)) || (n->redirect && n->redirect!=n->parent)) return FALSE;
        if(i) binding->path[i-1u].slot=(unsigned)n->child_index;
        if(!mpp_node_read(widget,n->parent,n->context,0u,p) || !mpp_node_visible(p) || p->flags!=n->flags ||
           !mcc_category_record(&n->records,n->types,binding->model.category_type,&binding->category_node[i])) return FALSE;
        ++binding->depth;
        MccCategoryRecord *category=&binding->category_node[i];
        if(category->supplied) {
            if(binding->category_depth || category->value!=binding->model.category ||
               p->vtable!=base+0x630FE00u) return FALSE;
            binding->category_depth=binding->depth;binding->category_owner=widget;
        }
        if(n->supplied) {
            if(binding->game_depth || widget!=doc->layout.proof.owner || n->value!=doc->vars.model ||
               n->record!=doc->vars.record) return FALSE;
            binding->game_depth=binding->depth;binding->game_record=n->record;
        }
        if(widget==doc->layout.proof.owner) {
            return binding->category_depth && binding->game_depth==binding->depth &&
                n->data==doc->layout.proof.data && n->records.array==doc->layout.proof.records.array &&
                n->records.count==doc->layout.proof.records.count && p->vtable==base+UBER_WIDGET_VTABLE_RVA;
        }
        if(!ld_pointer(n->parent)) return FALSE;
        child=widget;widget=n->parent;
    }
    return FALSE;
}
static BOOL mcc_binding_current(const MapDocument *doc,const MpCountrySource *source,
                                const MpContentCategoryBinding *cached,MpContentCategoryBinding *out) {
    MpContentCategoryBinding b={0};MpCountryPanelNode label={0},count={0},row={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !source || !cached || !cached->depth || cached->depth>MCC_PATH_LIMIT ||
       !doc->loaded || !doc->vars.known || !mp_document_current(doc) ||
       !mpp_panel_layout(doc,source,&b.panel) || memcmp(&cached->panel,&b.panel,sizeof(b.panel)) ||
       b.panel.selected_tab!=MPP_CONTENT || !b.panel.visible[MPP_CONTENT] ||
       !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8416A04u,&b.game_type,4) ||
       !b.game_type || b.game_type!=doc->vars.type || b.game_type==cached->model.category_type ||
       !mcc_category_model(doc->vars.model,cached->model.category,b.panel.fullref,&b.model) ||
       !mcc_event_sample(cached->event.button,b.model.category_type,b.game_type,&b.event)) return FALSE;
    b.item_index=cached->item_index;b.button_node=cached->button_node;b.label_node=cached->label_node;
    b.count_node=cached->count_node;b.shown_count=cached->shown_count;memcpy(b.caption,cached->caption,sizeof(b.caption));
    if(!mcc_path_sample(doc,&b) || b.category_depth!=3u || b.depth<4u ||
       b.path[0].flags!=0x6000u || b.path[0].count!=1u || b.path[0].slot!=0u ||
       b.path[1].vtable!=(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA ||
       b.path[1].flags!=0x4020u || b.path[1].count!=2u || b.path[1].slot!=0u ||
       b.path[2].vtable!=(uintptr_t)GetModuleHandleW(NULL)+0x630FE00u || b.path[2].flags!=0x4020u ||
       b.path[0].parent!=cached->row.parent ||
       !mpp_node_read(cached->row.widget,cached->row.parent,cached->row.context,1u,&row) ||
       memcmp(&row,&cached->row,sizeof(row)) || !mpp_node_visible(&row) || row.flags!=0x4020u || row.count!=6u ||
       !mpp_node_read(cached->label.widget,row.widget,row.context,1u,&label) ||
       memcmp(&label,&cached->label,sizeof(label)) || !mpp_node_visible(&label) || label.flags!=0x4020u ||
       !mpp_node_read(cached->count.widget,row.widget,row.context,3u,&count) ||
       memcmp(&count,&cached->count,sizeof(count)) || !mpp_node_visible(&count) || count.flags!=0x4020u) return FALSE;
    b.row=row;b.label=label;b.count=count;
    uintptr_t linked=0;unsigned matches=0u;
    if(!read_exact(b.path[1].array+8u,&linked,8) || linked!=row.widget) return FALSE;
    for(unsigned i=0;i<row.count;++i) {
        if(!read_exact(row.array+(uintptr_t)i*8u,&linked,8)) return FALSE;
        if(linked==label.widget) {if(i!=1u) return FALSE;++matches;}
        if(linked==count.widget) {if(i!=3u) return FALSE;++matches;}
    }
    if(matches!=2u || !mcc_caption_current(&b) || b.shown_count!=(unsigned)b.model.items.count ||
       !mp_document_current(doc) || !mp_country_source_header_current(doc,source)) return FALSE;
    *out=b;return TRUE;
}
static BOOL mcc_binding_matches(const MpContentCategoryBinding *before,const MpContentCategoryBinding *after) {
    return before && after && before->depth && before->category_depth==3u &&
        before->game_depth==before->depth && !memcmp(before,after,sizeof(*before));
}
/* Cached physical discovery only. A caller must enclose use in fresh full
 * binding checks; this seed never authorizes an action or a spoken value. */
static BOOL mcc_button_binding_seed(const MapDocument *doc,const MpCountrySource *source,
                                    const MpCountryPanelDocument *panel,unsigned item_index,
                                    MpContentCategoryBinding *out) {
    MpContentCategoryBinding cached={0};const MpCountryPanelItem *item=NULL;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !source || !panel || !panel->loaded || item_index>=panel->count ||
       panel->node_count>MPP_NODE_LIMIT || panel->count>MPP_TEXT_LIMIT ||
       panel->layout.selected_tab!=MPP_CONTENT || !panel->layout.visible[MPP_CONTENT]) return FALSE;
    item=&panel->item[item_index];
    if(item->page_notice || !item->readable || item->offset || !item->label_node_plus1 ||
       item->node>=panel->node_count || item->label_node_plus1-1u>=panel->node_count ||
       !item->label[0] || !mcc_count_text(item->text,&cached.shown_count) ||
       !mpp_item_path_current(panel,item_index)) return FALSE;
    unsigned label_node=item->label_node_plus1-1u,count_node=item->node;
    const MpCountryPanelCachedNode *label=&panel->node[label_node],*count=&panel->node[count_node];
    if(label->parent_node!=count->parent_node || label->parent_node>=panel->node_count ||
       label->identity.slot!=1u || count->identity.slot!=3u ||
       label->identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA || label->identity.count ||
       count->identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA || count->identity.count) return FALSE;
    unsigned row_node=label->parent_node,header_node=panel->node[row_node].parent_node;
    if(header_node>=panel->node_count || panel->node[row_node].identity.slot!=1u ||
       panel->node[row_node].identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TESTER_ROW_VTABLE_RVA ||
       panel->node[row_node].identity.count!=6u ||
       panel->node[header_node].identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA) return FALSE;
    unsigned found=0u;
    for(unsigned i=0;i<panel->node_count;++i) if(panel->node[i].parent_node==header_node && panel->node[i].identity.slot==0u) {
        if(++found!=1u || panel->node[i].identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA ||
           !mpp_node_path_current(panel,i)) return FALSE;
        cached.button_node=i;cached.event.button=panel->node[i].identity.widget;
    }
    if(found!=1u) return FALSE;
    unsigned category_node=panel->node[header_node].parent_node;
    if(category_node>=panel->node_count || panel->node[header_node].identity.slot!=0u) return FALSE;
    static const unsigned char prefix[]={2u,0u,0u,2u,0u,0u,0u};
    unsigned char path[8]={0};memcpy(path,prefix,sizeof(prefix));
    unsigned category_slot=panel->node[category_node].identity.slot;
    if(category_slot>=MCC_CATEGORY_LIMIT) return FALSE;
    path[7]=(unsigned char)category_slot;
    if(!mpp_path_slots(panel,category_node,path,(unsigned)sizeof(path))) return FALSE;
    StBindingNode record_node={0};MccCategoryRecord record={0};uint32_t category_type=0;
    if(!read_exact((uintptr_t)GetModuleHandleW(NULL)+0x83B8858u,&category_type,4) ||
       !st_binding_node(panel->node[category_node].identity.widget,0u,doc->vars.type,&record_node) ||
       !mcc_category_record(&record_node.records,record_node.types,category_type,&record) || !record.supplied) return FALSE;
    cached.panel=panel->layout;cached.model.category=record.value;cached.model.category_type=category_type;
    cached.depth=1u;cached.label=label->identity;cached.count=count->identity;cached.row=panel->node[row_node].identity;
    cached.category_owner=panel->node[category_node].identity.widget;
    cached.item_index=item_index;cached.label_node=label_node;cached.count_node=count_node;
    memcpy(cached.caption,item->label,sizeof(cached.caption));
    *out=cached;return TRUE;
}
static BOOL mcc_button_binding_sample(const MapDocument *doc,const MpCountrySource *source,
                                      const MpCountryPanelDocument *panel,unsigned item_index,
                                      MpContentCategoryBinding *out) {
    MpContentCategoryBinding cached={0},first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mcc_button_binding_seed(doc,source,panel,item_index,&cached)) return FALSE;
    if(!mcc_binding_current(doc,source,&cached,&first) ||
       !mcc_binding_current(doc,source,&first,&second) || !mcc_binding_matches(&first,&second) ||
       !mpp_item_path_current(panel,item_index)) return FALSE;
    *out=first;return TRUE;
}
static inline BOOL mcc_button_binding(const MapDocument *doc,const MpCountrySource *source,
                               const MpCountryPanelDocument *panel,unsigned item_index) {
    MpContentCategoryBinding binding={0};
    return mcc_button_binding_sample(doc,source,panel,item_index,&binding);
}
static MpCountryPanelNode mcc_focus_panel_node(const MccFocusWidget *node) {
    MpCountryPanelNode n={0};n.widget=node->widget;n.vtable=node->vtable;n.parent=node->parent;n.context=node->context;
    n.array=node->array;n.flags=node->flags;n.alpha[0]=node->alpha[0];n.alpha[1]=node->alpha[1];
    n.capacity=node->capacity;n.count=node->count;n.slot=node->slot;return n;
}
/* Fresh measured Category BUTTON focus is a bounded exception. No outer,
 * label, Item or similarly named widget is accepted. No full panel walk. */
static BOOL mcc_focus_button_sample(const MapDocument *doc,const MpCountrySource *source,
                                     uintptr_t focus,MpContentCategoryBinding *out) {
    MccFocusHeader a={0},b={0};MpContentCategoryBinding cached={0},first={0},second={0};
    WCHAR name[MPP_TEXT_CAPACITY]={0},count[MPP_TEXT_CAPACITY]={0};BOOL empty=TRUE,ok=FALSE;
    uint32_t type=0u;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    do {
        if(!doc || !source || !doc->loaded || !doc->vars.known || !focus || !mp_document_current(doc) ||
           !mpp_panel_layout(doc,source,&cached.panel) || cached.panel.selected_tab!=MPP_CONTENT || !cached.panel.visible[MPP_CONTENT] ||
           !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x83B8858u,&type,4) || !type || type>0xFFFFu ||
           !mcc_focus_header_sample(doc->vars.model,cached.panel.fullref,type,doc->layout.proof.context,focus,&a) ||
           !mcc_focus_header_sample(doc->vars.model,cached.panel.fullref,type,doc->layout.proof.context,focus,&b) ||
           memcmp(&a,&b,sizeof(a))) break;
        cached.model=a.model;cached.event.button=focus;cached.depth=1u;
        cached.label=mcc_focus_panel_node(&a.name);cached.count=mcc_focus_panel_node(&a.count);cached.row=mcc_focus_panel_node(&a.row);
        if(!mpp_text_read(a.name.widget,name,&empty) || empty || !mpp_plain_public_text(name,MPP_TEXT_CAPACITY) ||
           wcslen(name)>=96u || !mpp_text_read(a.count.widget,count,&empty) || empty ||
           !mpp_plain_public_text(count,MPP_TEXT_CAPACITY) || !mcc_count_text(count,&cached.shown_count)) break;
        wcscpy(cached.caption,name);
        if(!mcc_binding_current(doc,source,&cached,&first) ||
           !mcc_binding_current(doc,source,&first,&second) || !mcc_binding_matches(&first,&second)) break;
        uintptr_t widget[MCC_PATH_LIMIT]={0};unsigned slot[MCC_PATH_LIMIT]={0};
        for(unsigned i=0;i<second.depth;++i) {widget[i]=second.path[i].widget;slot[i]=second.path[i].slot;}
        if(!mcc_focus_content_path(second.depth,second.panel.page[MPP_CONTENT].widget,widget,slot) || !mp_document_current(doc) ||
           !mp_country_source_header_current(doc,source)) break;
        *out=second;ok=TRUE;
    } while(0);
    SecureZeroMemory(name,sizeof(name));SecureZeroMemory(count,sizeof(count));return ok;
}
static BOOL mcc_focus_allowed(const MapDocument *doc,const MpCountrySource *source,
                               const MpContentCategoryBinding *target,uintptr_t focus) {
    MpContentCategoryBinding focused={0},current={0};
    if(!target || !focus || !mcc_binding_current(doc,source,target,&current) ||
       !mcc_focus_button_sample(doc,source,focus,&focused) || current.depth!=focused.depth ||
       memcmp(&current.panel,&focused.panel,sizeof(current.panel)) || current.model.game!=focused.model.game ||
       current.model.fullref!=focused.model.fullref || current.game_record!=focused.game_record) return FALSE;
    for(unsigned i=3u;i<current.depth;++i) if(memcmp(&current.path[i],&focused.path[i],sizeof(current.path[i]))) return FALSE;
    return mp_document_current(doc) && mp_country_source_header_current(doc,source);
}
#endif /* !MCC_HELPERS_ONLY */
#if !defined(MCC_HELPERS_ONLY) || defined(MCC_READ_STAMPS_TEST)
typedef struct MccExpansionStamp {
    MccVarsCategoryState vars;
    MpCountryPanelNode expanded_arrow,collapsed_arrow,list;
    uintptr_t child[MPP_CHILD_LIMIT];
    BOOL expanded;
} MccExpansionStamp;
static BOOL mcc_expansion_sample(const MapDocument *doc,const MpContentCategoryBinding *b,
                                 MccExpansionStamp *out,char *raw_name,char *repeat) {
    MccExpansionStamp s={0};unsigned length=0u;uintptr_t at=0;
    if(!out || !raw_name || !repeat) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!b || b->category_depth!=3u || b->path[2].count!=2u || b->row.count!=6u ||
       !pdx_read_utf8(b->label.widget+0x3C8u,raw_name,repeat,MCC_PUBLIC_NAME_LIMIT,&length) || !length ||
       !mcc_vars_category_sample(b->model.game,raw_name,length,&s.vars) ||
       s.vars.generation!=doc->vars.generation || s.vars.array!=doc->vars.array ||
       s.vars.mask!=doc->vars.mask || s.vars.count!=doc->vars.count || s.vars.max_probe!=doc->vars.max_probe ||
       !read_exact(b->row.array+4u*8u,&at,8) ||
       !mpp_node_read(at,b->row.widget,b->row.context,4u,&s.expanded_arrow) ||
       !read_exact(b->row.array+5u*8u,&at,8) ||
       !mpp_node_read(at,b->row.widget,b->row.context,5u,&s.collapsed_arrow) ||
       !read_exact(b->path[2].array+8u,&at,8) ||
       !mpp_node_read(at,b->category_owner,b->row.context,1u,&s.list) ||
       s.expanded_arrow.vtable!=(uintptr_t)GetModuleHandleW(NULL)+0x657F3A8u ||
       s.collapsed_arrow.vtable!=(uintptr_t)GetModuleHandleW(NULL)+0x657F3A8u ||
       s.list.vtable!=(uintptr_t)GetModuleHandleW(NULL)+0x630FE00u ||
       s.expanded_arrow.count || s.collapsed_arrow.count ||
       s.expanded_arrow.alpha[0]!=0x3F800000u || s.expanded_arrow.alpha[1]!=0x3F800000u ||
       s.collapsed_arrow.alpha[0]!=0x3F800000u || s.collapsed_arrow.alpha[1]!=0x3F800000u ||
       s.list.alpha[0]!=0x3F800000u || s.list.alpha[1]!=0x3F800000u ||
       !mcc_expanded_flags(s.expanded_arrow.flags,s.collapsed_arrow.flags,s.list.flags,s.list.count,
                          (unsigned)b->model.items.count,s.vars.selected,&s.expanded)) return FALSE;
    for(unsigned i=0;i<s.list.count;++i) {
        uintptr_t parent=0,context=0;
        if(!read_exact(s.list.array+(uintptr_t)i*8u,&s.child[i],8) || !ld_pointer(s.child[i]) ||
           s.child[i]>UINTPTR_MAX-0xF8u ||
           !read_exact(s.child[i]+0xF0u,&parent,8) || parent!=s.list.widget ||
           !read_exact(s.child[i]+0xE0u,&context,8) || context!=s.list.context) return FALSE;
        for(unsigned j=0;j<i;++j) if(s.child[j]==s.child[i]) return FALSE;
    }
    *out=s;return TRUE;
}
#ifndef MCC_HELPERS_ONLY
/* Caller supplies a fresh MapDocument after Toggle, because its public
 * Vars generation may have changed. The cached binding identifies the
 * physical Category/header; arrow/list state is freshly sampled twice.
 * Does not resolve or read any body Item payload or perform a native call. */
static BOOL mcc_expansion_state(const MapDocument *doc,const MpCountrySource *source,
                                const MpContentCategoryBinding *cached,BOOL *expanded) {
    MpContentCategoryBinding first={0},second={0};MccExpansionStamp a={0},b={0};BOOL ok=FALSE;
    char *storage=NULL;SIZE_T bytes=(MCC_PUBLIC_NAME_LIMIT+1u)*3u;
    if(!expanded) return FALSE;
    *expanded=FALSE;
    if(!doc || !source || !cached) return FALSE;
    storage=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);if(!storage) return FALSE;
    char *second_name=storage+MCC_PUBLIC_NAME_LIMIT+1u,*repeat=second_name+MCC_PUBLIC_NAME_LIMIT+1u;
    if(mcc_binding_current(doc,source,cached,&first) && mcc_expansion_sample(doc,&first,&a,storage,repeat) &&
       mcc_binding_current(doc,source,cached,&second) && mcc_binding_matches(&first,&second) &&
       mcc_expansion_sample(doc,&second,&b,second_name,repeat) && !strcmp(storage,second_name) && !memcmp(&a,&b,sizeof(a)) &&
       mp_document_current(doc) && mp_country_source_header_current(doc,source)) {
        *expanded=a.expanded;ok=TRUE;
    }
    SecureZeroMemory(storage,bytes);HeapFree(GetProcessHeap(),0,storage);return ok;
}
#endif /* !MCC_HELPERS_ONLY */
typedef struct MpContentCategoryChildBinding {
    MccContentItemModel model;
    MccCategoryRecord record[4];
    StBindingNode node[4];
    MpCountryPanelNode path[4],name,type,list;
    uintptr_t category_owner;
    unsigned item_index,entry_slot;
} MpContentCategoryChildBinding;
/* One complete Item/path/membership sample inside an already fresh category
 * and expansion scope. It deliberately does not recurse into that scope. */
static BOOL mcc_child_identity_sample(const MapDocument *doc,const MpCountryPanelDocument *panel,
                                      unsigned item_index,const MpContentCategoryBinding *current,
                                      MpContentCategoryChildBinding *out) {
    MpContentCategoryChildBinding b={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!doc || !current || !panel || !panel->loaded || item_index>=panel->count ||
       panel->count>MPP_TEXT_LIMIT || panel->node_count>MPP_NODE_LIMIT ||
       memcmp(&panel->layout,&current->panel,sizeof(current->panel)) ||
       !mpp_item_path_current(panel,item_index)) return FALSE;
    const MpCountryPanelItem *item=&panel->item[item_index];
    if(!item->readable || item->page_notice || item->offset || !item->label_node_plus1 || !item->label[0] ||
       item->node>=panel->node_count || item->label_node_plus1-1u>=panel->node_count) return FALSE;
    unsigned name_node=item->label_node_plus1-1u,type_node=item->node;
    const MpCountryPanelCachedNode *name=&panel->node[name_node],*type=&panel->node[type_node];
    if(name->parent_node!=type->parent_node || name->parent_node>=panel->node_count ||
       name->identity.slot || type->identity.slot!=1u ||
       name->identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA || name->identity.count ||
       type->identity.vtable!=(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA || type->identity.count) return FALSE;
    uintptr_t widget=name->identity.widget,child=0u;
    const unsigned vt[4]={TEXT_VTABLE_RVA,0x630FE00u,TESTER_ROW_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA};
    const unsigned counts[4]={0u,2u,6u,2u};const unsigned slots[3]={0u,1u,1u};
    for(unsigned i=0;i<4u;++i) {
        StBindingNode *n=&b.node[i];MpCountryPanelNode *p=&b.path[i];
        if(!st_binding_node(widget,child,current->game_type,n) || n->context!=doc->layout.proof.context || n->supplied ||
           (n->redirect && n->redirect!=n->parent) ||
           !mpp_node_read(widget,n->parent,n->context,0u,p) || p->vtable!=(uintptr_t)GetModuleHandleW(NULL)+vt[i] ||
           p->count!=counts[i] || p->flags!=0x4020u || !mpp_node_visible(p) ||
           !mcc_item_record(&n->records,n->types,current->model.item_type,&b.record[i]) ||
           (i<3u && b.record[i].supplied) || (i==3u && !b.record[i].supplied)) return FALSE;
        if(i) {if(n->child_index!=(int32_t)slots[i-1u]) return FALSE;b.path[i-1u].slot=slots[i-1u];}
        for(unsigned j=0;j<i;++j) if(b.path[j].widget==widget) return FALSE;
        child=widget;widget=n->parent;
    }
    uintptr_t list=0u,linked=0u;unsigned entry_matches=0u;
    if(!read_exact(current->path[2].array+8u,&list,8) || widget!=list ||
       !mpp_node_read(list,current->category_owner,current->row.context,1u,&b.list) || b.list.flags!=0x4020u ||
       b.list.vtable!=(uintptr_t)GetModuleHandleW(NULL)+0x630FE00u || !mpp_node_visible(&b.list) ||
       b.list.count!=(unsigned)current->model.items.count) return FALSE;
    for(unsigned i=0;i<b.list.count;++i) {
        if(!read_exact(b.list.array+(uintptr_t)i*8u,&linked,8)) return FALSE;
        if(linked==b.path[3].widget) {b.entry_slot=i;++entry_matches;}
    }
    if(entry_matches!=1u) return FALSE;
    b.path[3].slot=b.entry_slot;
    if(!mcc_item_model_sample(current->model.category,b.record[3].value,current->model.item_type,&b.model) ||
       memcmp(&b.model.items,&current->model.items,sizeof(b.model.items)) ||
       !mpp_node_read(type->identity.widget,b.path[1].widget,b.path[1].context,1u,&b.type) ||
       memcmp(&b.type,&type->identity,sizeof(b.type)) || b.type.flags!=0x4020u || !mpp_node_visible(&b.type) ||
       !read_exact(b.path[1].array+8u,&linked,8) || linked!=b.type.widget ||
       !mpp_pair_caption_current(panel,item,(WCHAR[96]){0},96u) ||
       !mpp_item_path_current(panel,item_index)) return FALSE;
    b.name=b.path[0];b.category_owner=current->category_owner;b.item_index=item_index;*out=b;return TRUE;
}
#ifndef MCC_HELPERS_ONLY
static BOOL mcc_child_sample(const MapDocument *doc,const MpCountrySource *source,
                             const MpCountryPanelDocument *panel,unsigned item_index,
                             const MpContentCategoryBinding *category,MpContentCategoryChildBinding *out) {
    MpContentCategoryBinding current={0};MpContentCategoryChildBinding b={0};BOOL expanded=FALSE;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!panel || !panel->loaded || item_index>=panel->count || panel->count>MPP_TEXT_LIMIT || panel->node_count>MPP_NODE_LIMIT ||
       !mcc_binding_current(doc,source,category,&current) || memcmp(&panel->layout,&current.panel,sizeof(current.panel)) ||
       !mcc_expansion_state(doc,source,&current,&expanded) || !expanded ||
       !mcc_child_identity_sample(doc,panel,item_index,&current,&b) ||
       !mp_document_current(doc) || !mp_country_source_header_current(doc,source)) return FALSE;
    *out=b;return TRUE;
}
static BOOL mcc_child_binding_sample(const MapDocument *doc,const MpCountrySource *source,
                                     const MpCountryPanelDocument *panel,unsigned item_index,
                                     const MpContentCategoryBinding *category,MpContentCategoryChildBinding *out) {
    MpContentCategoryChildBinding first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!category || !mcc_child_sample(doc,source,panel,item_index,category,&first) ||
       !mcc_child_sample(doc,source,panel,item_index,category,&second) || memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}
#endif /* !MCC_HELPERS_ONLY */
#endif /* !MCC_HELPERS_ONLY || MCC_READ_STAMPS_TEST */
#endif /* !MCC_READ_TRANSACTION_ONLY */
#if !defined(MCC_HELPERS_ONLY) || defined(MCC_READ_STAMPS_TEST)
/* Speech-only transaction. Keep all category/event/source/selected Country
 * guards, but share their two fresh envelopes with the Item/text checks.
 * The action/ACK APIs above retain their independent complete validation. */
typedef struct MccReadTransaction {
    MpContentCategoryBinding seed,before,after;
    MccExpansionStamp expansion[2];
    MpContentCategoryChildBinding child[2];
    char raw_name[3][MCC_PUBLIC_NAME_LIMIT+1u];
} MccReadTransaction;
static BOOL mcc_read_text_current(const MpCountryPanelDocument *panel,unsigned index,
                                  WCHAR *out,unsigned capacity) {
    WCHAR text[MPP_TEXT_CAPACITY]={0},label[96]={0};BOOL empty=FALSE,ok=FALSE;
    if(!out || capacity<2u) return FALSE;
    out[0]=0;
    if(!panel || !panel->loaded || index>=panel->count || panel->count>MPP_TEXT_LIMIT ||
       panel->node_count>MPP_NODE_LIMIT || !panel->item[index].readable || panel->item[index].page_notice ||
       panel->item[index].node>=panel->node_count || !mpp_item_path_current(panel,index) ||
       !mpp_text_read(panel->node[panel->item[index].node].identity.widget,text,&empty) || empty ||
       !mpp_plain_public_text(text,MPP_TEXT_CAPACITY) || wcscmp(text,panel->item[index].text) ||
       !mpp_pair_caption_current(panel,&panel->item[index],label,96u) ||
       !mpp_item_path_current(panel,index)) goto done;
    const MpCountryPanelItem *item=&panel->item[index];unsigned total=(unsigned)wcslen(text);
    if(item->offset>total || item->length>total-item->offset || !item->length || item->length>MPP_SPEECH_FRAGMENT) goto done;
    text[item->offset+item->length]=0;
    if(label[0]) {
        int written=swprintf(out,capacity,L"%ls: %ls",label,text+item->offset);
        ok=written>0 && (unsigned)written<capacity;
    } else if(item->length<capacity) {wcscpy(out,text+item->offset);ok=TRUE;}
done:
    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(label,sizeof(label));
    if(!ok)out[0]=0;return ok;
}
static BOOL mcc_read_item_current(const MapDocument *doc,const MpCountrySource *source,
                                  const MpCountryPanelDocument *panel,unsigned header_index,unsigned item_index,
                                  WCHAR *out,unsigned capacity,BOOL *expanded) {
    WCHAR text[MPP_TEXT_CAPACITY]={0};BOOL ok=FALSE,child=header_index!=item_index;
    MccReadTransaction *sample=NULL;
    if(out && capacity)out[0]=0;
    if(expanded)*expanded=FALSE;
    if(!doc || !source || !panel || !out || capacity<2u || !expanded || !panel->loaded ||
       header_index>=panel->count || item_index>=panel->count || panel->count>MPP_TEXT_LIMIT ||
       panel->node_count>MPP_NODE_LIMIT) return FALSE;
    sample=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*sample));if(!sample)return FALSE;
    do {
        if(!mcc_button_binding_seed(doc,source,panel,header_index,&sample->seed) ||
           !mcc_binding_current(doc,source,&sample->seed,&sample->before) ||
           sample->before.category_owner!=sample->seed.category_owner ||
           memcmp(&panel->layout,&sample->before.panel,sizeof(panel->layout)) ||
           !mcc_expansion_sample(doc,&sample->before,&sample->expansion[0],sample->raw_name[0],sample->raw_name[2]) ||
           (child && (!sample->expansion[0].expanded ||
               !mcc_child_identity_sample(doc,panel,item_index,&sample->before,&sample->child[0]))) ||
           !mcc_read_text_current(panel,item_index,text,MPP_TEXT_CAPACITY) ||
           !mcc_expansion_sample(doc,&sample->before,&sample->expansion[1],sample->raw_name[1],sample->raw_name[2]) ||
           strcmp(sample->raw_name[0],sample->raw_name[1]) ||
           memcmp(&sample->expansion[0],&sample->expansion[1],sizeof(sample->expansion[0])) ||
           (child && (!sample->expansion[1].expanded ||
               !mcc_child_identity_sample(doc,panel,item_index,&sample->before,&sample->child[1]) ||
               memcmp(&sample->child[0],&sample->child[1],sizeof(sample->child[0])))) ||
           !mpp_item_path_current(panel,item_index) ||
           !mcc_binding_current(doc,source,&sample->before,&sample->after) ||
           !mcc_binding_matches(&sample->before,&sample->after) || wcslen(text)>=capacity) break;
        wcscpy(out,text);*expanded=sample->expansion[0].expanded;ok=TRUE;
    } while(0);
    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(sample,sizeof(*sample));HeapFree(GetProcessHeap(),0,sample);
    if(!ok)out[0]=0;return ok;
}
#endif /* !MCC_HELPERS_ONLY || MCC_READ_STAMPS_TEST */
#endif
