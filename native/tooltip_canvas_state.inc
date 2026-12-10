#ifndef EU5ACCESS_TOOLTIP_CANVAS_STATE
#define EU5ACCESS_TOOLTIP_CANVAS_STATE
/* Bounded read-only canvas eligibility, separate from frame completion.
 * Offsets: Ghidra31B3440/31B49B0/31D9470/31AC790 for the pinned EU5 EXE.
 * The caller proves the EXE, widget/source ownership and actual update thread.
 * No animation callback, lock, native method or target write is performed. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define TNC_VECTOR_LIMIT 65536u
typedef int (*TncRead)(void *,uintptr_t,void *,size_t);
typedef enum TncResult {TNC_OK,TNC_INPUT,TNC_CHANGED,TNC_STRUCTURE,TNC_ANIMATING,TNC_VISIBILITY} TncResult;
typedef struct TncVector {uintptr_t array;uint32_t capacity,count;} TncVector;
typedef struct TncState {
    uintptr_t widget,vtable,context,canvas;
    uint32_t flags;
    int32_t index,transition[2];
    TncVector table,animations;
    unsigned char active[2][2];
} TncState;
static inline int tnc_pointer(uintptr_t p) {return p>=0x10000u && p<=0x00007FFFFFFFFFFFULL;}
static inline int tnc_read(TncRead read,void *opaque,uintptr_t at,void *out,size_t bytes) {
    return tnc_pointer(at) && at<=UINTPTR_MAX-bytes && read(opaque,at,out,bytes);
}
static inline int tnc_vector(TncRead read,void *opaque,uintptr_t at,size_t stride,TncVector *out) {
    TncVector v={0};
    if(!tnc_read(read,opaque,at,&v,sizeof(v)) || v.count>TNC_VECTOR_LIMIT ||
       v.capacity<v.count || v.capacity>TNC_VECTOR_LIMIT ||
       (v.count && (!tnc_pointer(v.array) || v.array>UINTPTR_MAX-(uintptr_t)v.count*stride)))return 0;
    *out=v;return 1;
}
static inline TncResult tnc_sample(TncRead read,void *opaque,uintptr_t context,
                                   uintptr_t widget,int visible,TncState *out) {
    TncState s={0};
    if(!read || !out || !tnc_pointer(context) || !tnc_pointer(widget) || (visible!=0 && visible!=1))return TNC_INPUT;
    s.widget=widget;s.index=-1;s.transition[0]=s.transition[1]=-1;
    if(!tnc_read(read,opaque,widget,&s.vtable,8) || !tnc_pointer(s.vtable) ||
       !tnc_read(read,opaque,widget+0xE0,&s.context,8) || s.context!=context ||
       !tnc_read(read,opaque,widget+0xD8,&s.flags,4) ||
       !tnc_read(read,opaque,widget+0x244,&s.index,4) || s.index < -1 ||
       !tnc_read(read,opaque,context+0xC8,&s.canvas,8))return TNC_STRUCTURE;
    if(((s.flags&8u)==0)!=(visible!=0))return TNC_VISIBILITY;
    /* Native query treats absent canvas or index -1 as no transition. */
    if(!s.canvas || s.index==-1) {*out=s;return TNC_OK;}
    if(!tnc_pointer(s.canvas) || !tnc_vector(read,opaque,s.canvas+0x88,0x70,&s.table) ||
       (uint32_t)s.index>=s.table.count ||
       !tnc_read(read,opaque,s.table.array+(uintptr_t)(uint32_t)s.index*0x70+0x28,s.transition,8))return TNC_STRUCTURE;
    if(!tnc_vector(read,opaque,s.canvas+8,0x2A8,&s.animations))return TNC_STRUCTURE;
    for(unsigned i=0;i<2u;++i) {
        int32_t index=s.transition[i];
        if(index < -1 || (index!=-1 && (uint32_t)index>=s.animations.count))return TNC_STRUCTURE;
        if(index!=-1 && !tnc_read(read,opaque,s.animations.array+(uintptr_t)(uint32_t)index*0x2A8+0x2A0,
                                s.active[i],2))return TNC_STRUCTURE;
        /* 2A0 is the native full-update skip condition. 2A1 is also refused
         * until the native completion path clears it; never force it to0. */
        if(s.active[i][0] || s.active[i][1])return TNC_ANIMATING;
    }
    *out=s;return TNC_OK;
}
static inline TncResult tnc_current(TncRead read,void *opaque,uintptr_t context,
                                    uintptr_t widget,int visible,TncState *out) {
    TncState first={0},second={0};TncResult r;
    if(!out)return TNC_INPUT;memset(out,0,sizeof(*out));
    r=tnc_sample(read,opaque,context,widget,visible,&first);if(r!=TNC_OK)return r;
    r=tnc_sample(read,opaque,context,widget,visible,&second);if(r!=TNC_OK)return r;
    if(memcmp(&first,&second,sizeof(first)))return TNC_CHANGED;
    *out=second;return TNC_OK;
}
#endif
