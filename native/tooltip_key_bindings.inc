#ifndef EU5ACCESS_TOOLTIP_KEY_BINDINGS
#define EU5ACCESS_TOOLTIP_KEY_BINDINGS
/* Exact-build read-only registered-binding check. No filename, text payload,
 * remap/capture, callback, allocator, SRW-lock mutation or game call.
 * Ghidra: 3130220, 3135A40, 322E3D0, 322D970, 322DD70, 322D410,
 * 5982690, 59B2540, 59B2870; independently checked PE instructions.
 * Absence is evaluated in BOTH the actual global profile and GUI map.
 * Any potential GUI target is conservatively a conflict, including hidden
 * targets: evaluating its activation callback would itself perform an action.
 * FREE is restricted to a context with no native keyboard receiver/focus;
 * callers still own source, HWND, roots, layers and pause validation. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "tooltip_key_policy.h"

#define TT_BINDING_PROFILE_LIMIT 4096u
#define TT_BINDING_BUCKET_LIMIT 65536u
#define TT_BINDING_PROBE_LIMIT 128u
enum { TT_BINDING_STAGE_NONE,TT_BINDING_STAGE_KEYMAP,TT_BINDING_STAGE_CONTEXT,
       TT_BINDING_STAGE_GUI,TT_BINDING_STAGE_PROFILE,TT_BINDING_STAGE_CHANGED,TT_BINDING_STAGE_COMPLETE };
typedef int (*TtBindingsRead)(uintptr_t address,void *out,size_t size,void *context);
typedef struct TtBindingsSnapshot {
    uintptr_t context,root,registry,buckets,profile,actions,native_focus;
    uint32_t keycode,used,mask,profile_count,profile_capacity,keyboard_slots,profile_conflicts,gui_conflicts;
    uint64_t gui_digest,profile_digest;
    unsigned probe,stage,state;
} TtBindingsSnapshot;

static uint64_t tt_bindings_digest(uint64_t digest,const void *value,size_t count) {
    const unsigned char *bytes=(const unsigned char *)value;
    for(size_t i=0;i<count;++i) {digest^=bytes[i];digest*=UINT64_C(1099511628211);}
    return digest;
}
static uint32_t tt_bindings_word_hash(uint32_t value) {
    uint32_t hash=0x811C9DC5u;
    for(unsigned i=0;i<4;++i) {hash^=(value>>(8u*i))&255u;hash*=0x1000193u;}
    return hash;
}
/* 322E3D0: exact two-DWORD hash used by the registered GUI shortcut map.
 * Its modifier word is compressed Shift1/Ctrl2/Alt4/Win8, NOT SDL0300. */
static uint32_t tt_bindings_gui_hash(uint32_t key,uint32_t modifiers) {
    uint32_t seed=tt_bindings_word_hash(key)+0x9E3779B9u;
    return (tt_bindings_word_hash(modifiers)+(seed>>2)+(seed<<6)+0x9E3779B9u)^seed;
}
static int tt_bindings_read_value(TtBindingsRead read,void *reader,uintptr_t address,void *out,size_t size) {
    return address && size && address<=UINTPTR_MAX-size && read && read(address,out,size,reader);
}
static int tt_bindings_native_t(uintptr_t base,TtBindingsRead read,void *reader,uint32_t *keycode) {
    uintptr_t from_scan=0,from_key=0;
    uint32_t initialized=0,current=0;
    /* Public _input_profile.info declares native T scancode23. This is an
     * actual keymap read, never a VK->SDL conversion or injected key. A
     * changed keymap/layout or SDL_DYNAMIC_API override declines the chord. */
    if(!base || base>UINTPTR_MAX-0x83FF690u || !keycode ||
       !tt_bindings_read_value(read,reader,base+0x82F2C34u,&initialized,4) || initialized!=1 ||
       !tt_bindings_read_value(read,reader,base+0x75A0ED8u,&from_scan,8) || from_scan!=base+0x59B2540u ||
       !tt_bindings_read_value(read,reader,base+0x75A0EE0u,&from_key,8) || from_key!=base+0x59B2870u ||
       !tt_bindings_read_value(read,reader,base+0x82F3C7Cu+4u*23u,&current,4) || current!=(uint32_t)'t')return 0;
    *keycode=current;return 1;
}
static int tt_bindings_gui_sample(uintptr_t base,TtBindingsRead read,void *reader,TtBindingsSnapshot *out) {
    uintptr_t owner=0,allocator=0;uint64_t lock=0;unsigned char probe=0,receiving=0;
    uint32_t compressed_alt=4u;
    if(!tt_bindings_read_value(read,reader,out->context+0x118,&out->native_focus,8) || out->native_focus ||
       !tt_bindings_read_value(read,reader,out->context+0x4F8,&receiving,1) || receiving ||
       !tt_bindings_read_value(read,reader,out->context+0x448,&out->registry,8) || !out->registry ||
       out->registry>UINTPTR_MAX-0xD0u ||
       !tt_bindings_read_value(read,reader,out->registry,&owner,8) || owner!=out->context ||
       !tt_bindings_read_value(read,reader,out->registry+8,&lock,8) || lock ||
       !tt_bindings_read_value(read,reader,out->registry+0x48,&out->buckets,8) || !out->buckets ||
       !tt_bindings_read_value(read,reader,out->registry+0x50,&out->used,4) ||
       !tt_bindings_read_value(read,reader,out->registry+0x54,&out->mask,4) ||
       !tt_bindings_read_value(read,reader,out->registry+0x58,&probe,1) ||
       !tt_bindings_read_value(read,reader,out->registry+0x60,&allocator,8) || allocator!=base+0x75C4660u ||
       out->mask>=TT_BINDING_BUCKET_LIMIT || ((out->mask+1u)&out->mask) ||
       out->used>out->mask+1u || probe>TT_BINDING_PROBE_LIMIT)return 0;
    out->probe=probe;
    uintptr_t last=(uintptr_t)out->mask+1u+probe;
    if(out->buckets>UINTPTR_MAX-40u*(last+1u))return 0;
    out->gui_digest=UINT64_C(14695981039346656037);
    uint32_t index=tt_bindings_gui_hash(out->keycode,compressed_alt)&out->mask;
    unsigned distance=1;
    for(;;) {
        unsigned char occupancy=0;uint32_t key=0,modifiers=0;
        uintptr_t at=out->buckets+40u*(uintptr_t)index;
        if((uintptr_t)index>last || distance>(unsigned)probe+1u ||
           !tt_bindings_read_value(read,reader,at+4,&occupancy,1))return 0;
        out->gui_digest=tt_bindings_digest(out->gui_digest,&index,sizeof(index));
        out->gui_digest=tt_bindings_digest(out->gui_digest,&occupancy,sizeof(occupancy));
        if(!occupancy || distance>occupancy)break;
        if(!tt_bindings_read_value(read,reader,at+8,&key,4) ||
           !tt_bindings_read_value(read,reader,at+12,&modifiers,4))return 0;
        out->gui_digest=tt_bindings_digest(out->gui_digest,&key,sizeof(key));
        out->gui_digest=tt_bindings_digest(out->gui_digest,&modifiers,sizeof(modifiers));
        if(key==out->keycode && modifiers==compressed_alt) {
            uintptr_t groups=0;int32_t capacity=0,count=0;
            if(!tt_bindings_read_value(read,reader,at+0x10,&groups,8) ||
               !tt_bindings_read_value(read,reader,at+0x18,&capacity,4) ||
               !tt_bindings_read_value(read,reader,at+0x1C,&count,4) || count<0 || capacity<count ||
               (unsigned)capacity>TT_BINDING_PROFILE_LIMIT || (count && !groups))return 0;
            out->gui_digest=tt_bindings_digest(out->gui_digest,&groups,sizeof(groups));
            out->gui_digest=tt_bindings_digest(out->gui_digest,&capacity,sizeof(capacity));
            out->gui_digest=tt_bindings_digest(out->gui_digest,&count,sizeof(count));
            out->gui_conflicts=(unsigned)count;
            break;
        }
        ++distance;++index;
    }
    return 1;
}
static int tt_bindings_profile_sample(uintptr_t base,TtBindingsRead read,void *reader,TtBindingsSnapshot *out) {
    uint32_t ids[TT_BINDING_PROFILE_LIMIT];
    if(!tt_bindings_read_value(read,reader,base+0x83FF680u,&out->profile,8) || !out->profile ||
       out->profile>UINTPTR_MAX-0x30u ||
       !tt_bindings_read_value(read,reader,out->profile+0x20,&out->actions,8) ||
       !tt_bindings_read_value(read,reader,out->profile+0x28,&out->profile_capacity,4) ||
       !tt_bindings_read_value(read,reader,out->profile+0x2C,&out->profile_count,4) ||
       out->profile_count>out->profile_capacity || out->profile_capacity>TT_BINDING_PROFILE_LIMIT ||
       (out->profile_count && !out->actions) ||
       out->actions>UINTPTR_MAX-0xB8u*(uintptr_t)out->profile_count)return 0;
    out->profile_digest=UINT64_C(14695981039346656037);
    for(unsigned i=0;i<out->profile_count;++i) {
        uintptr_t action=out->actions+0xB8u*i;
        uint32_t id=0;
        if(!tt_bindings_read_value(read,reader,action,&id,4))return 0;
        for(unsigned j=0;j<i;++j)if(ids[j]==id)return 0;
        ids[i]=id;out->profile_digest=tt_bindings_digest(out->profile_digest,&id,sizeof(id));
        for(unsigned slot=0;slot<3;++slot) {
            uintptr_t field=action+0x34u+0x2Cu*slot;
            unsigned char present=0; signed char tag=-1;
            unsigned char payload[36]={0};
            if(!tt_bindings_read_value(read,reader,field+0x28,&present,1) || present>1)return 0;
            out->profile_digest=tt_bindings_digest(out->profile_digest,&present,1);
            if(!present)continue; /* All inactive bytes are ignored. */
            if(!tt_bindings_read_value(read,reader,field+0x24,&tag,1) || tag< -1 || tag>2)return 0;
            out->profile_digest=tt_bindings_digest(out->profile_digest,&tag,1);
            if(tag<0)continue;
            size_t size=tag==0?16u:tag==1?36u:28u;
            if(!tt_bindings_read_value(read,reader,field,payload,size))return 0;
            out->profile_digest=tt_bindings_digest(out->profile_digest,payload,size);
            if(tag==0) {
                uint32_t key=0,modifiers=0;memcpy(&key,payload,4);memcpy(&modifiers,payload+4,4);
                ++out->keyboard_slots;
                /* Include either side of Alt, even though our chord accepts
                 * only LAlt. Profile contexts need not be guessed: any
                 * matching profile slot is conservatively a conflict. */
                if(key==out->keycode && (modifiers&0x300u) && !(modifiers&(0xC0u|3u|0xC00u)))
                    ++out->profile_conflicts;
            }
        }
    }
    return 1;
}
static int tt_bindings_sample(uintptr_t base,uintptr_t context,uintptr_t root,
                              TtBindingsRead read,void *reader,TtBindingsSnapshot *out) {
    uintptr_t recorded=0,reciprocal=0;
    memset(out,0,sizeof(*out));out->state=TT_KEY_BINDINGS_UNKNOWN;out->stage=TT_BINDING_STAGE_KEYMAP;
    if(!tt_bindings_native_t(base,read,reader,&out->keycode))return 0;
    out->stage=TT_BINDING_STAGE_CONTEXT;out->context=context;out->root=root;
    if(!context || !root || context>UINTPTR_MAX-0x700u || root>UINTPTR_MAX-0xE8u ||
       !tt_bindings_read_value(read,reader,context+0xD8,&recorded,8) || recorded!=root ||
       !tt_bindings_read_value(read,reader,root+0xE0,&reciprocal,8) || reciprocal!=context)return 0;
    out->stage=TT_BINDING_STAGE_GUI;
    if(!tt_bindings_gui_sample(base,read,reader,out))return 0;
    out->stage=TT_BINDING_STAGE_PROFILE;
    if(!tt_bindings_profile_sample(base,read,reader,out))return 0;
    /* Read the graph boundary again; repeat sampling below verifies all
     * observed profile slots and the narrow GUI lookup, including absence. */
    uintptr_t registry=0,owner=0,buckets=0,profile=0,actions=0,focus=0;
    uint32_t used=0,mask=0,capacity=0,count=0,keycode=0;uint64_t lock=0;
    unsigned char probe=0,receiving=0;
    if(!tt_bindings_native_t(base,read,reader,&keycode) || keycode!=out->keycode ||
       !tt_bindings_read_value(read,reader,context+0xD8,&recorded,8) || recorded!=root ||
       !tt_bindings_read_value(read,reader,root+0xE0,&reciprocal,8) || reciprocal!=context ||
       !tt_bindings_read_value(read,reader,context+0x118,&focus,8) || focus ||
       !tt_bindings_read_value(read,reader,context+0x4F8,&receiving,1) || receiving ||
       !tt_bindings_read_value(read,reader,context+0x448,&registry,8) || registry!=out->registry ||
       !tt_bindings_read_value(read,reader,registry,&owner,8) || owner!=context ||
       !tt_bindings_read_value(read,reader,registry+8,&lock,8) || lock ||
       !tt_bindings_read_value(read,reader,registry+0x48,&buckets,8) || buckets!=out->buckets ||
       !tt_bindings_read_value(read,reader,registry+0x50,&used,4) || used!=out->used ||
       !tt_bindings_read_value(read,reader,registry+0x54,&mask,4) || mask!=out->mask ||
       !tt_bindings_read_value(read,reader,registry+0x58,&probe,1) || probe!=out->probe ||
       !tt_bindings_read_value(read,reader,base+0x83FF680u,&profile,8) || profile!=out->profile ||
       !tt_bindings_read_value(read,reader,profile+0x20,&actions,8) || actions!=out->actions ||
       !tt_bindings_read_value(read,reader,profile+0x28,&capacity,4) || capacity!=out->profile_capacity ||
       !tt_bindings_read_value(read,reader,profile+0x2C,&count,4) || count!=out->profile_count)return 0;
    out->stage=TT_BINDING_STAGE_COMPLETE;
    out->state=out->profile_conflicts || out->gui_conflicts?TT_KEY_BINDINGS_CONFLICT:TT_KEY_BINDINGS_FREE;
    return 1;
}
static unsigned tt_bindings_current(uintptr_t base,uintptr_t context,uintptr_t root,
                                    TtBindingsRead read,void *reader,TtBindingsSnapshot *out) {
    TtBindingsSnapshot a={0},b={0};
    if(out)memset(out,0,sizeof(*out));
    if(!out)return TT_KEY_BINDINGS_UNKNOWN;
    if(!tt_bindings_sample(base,context,root,read,reader,&a)) {*out=a;return TT_KEY_BINDINGS_UNKNOWN;}
    if(!tt_bindings_sample(base,context,root,read,reader,&b)) {*out=b;return TT_KEY_BINDINGS_UNKNOWN;}
    if(memcmp(&a,&b,sizeof(a))) {*out=b;out->stage=TT_BINDING_STAGE_CHANGED;out->state=TT_KEY_BINDINGS_UNKNOWN;return out->state;}
    *out=a;return out->state;
}
#endif
