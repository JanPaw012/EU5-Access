#ifndef EU5ACCESS_LOBBY_WIDGET_DIAGNOSTIC
#define EU5ACCESS_LOBBY_WIDGET_DIAGNOSTIC
#include <windows.h>
#include <stdint.h>
#include <string.h>
/* Bounded metadata of an already observed GUI widget. No native operation,
 * labels, TEXT contents, callback payloads or user data. Not an action proof. */
typedef int (*LwdRead)(void *,uintptr_t,void *,size_t);
typedef struct LwdNode {uintptr_t at,vt,context,parent;uint32_t flags;} LwdNode;
typedef struct LwdSample {
    unsigned state,count,name_known,name_length;
    uint64_t name_id; /* FNV of public widget identifier at +198, never TEXT. */
    LwdNode node[8];
} LwdSample;
typedef struct LwdRange {uintptr_t at;unsigned size;unsigned char bytes[64];} LwdRange;
typedef struct LwdReader {LwdRead read;void *opaque;unsigned count;LwdRange range[40];} LwdReader;
static inline BOOL lwd_read(LwdReader *r,uintptr_t at,void *out,unsigned size) {
    if(!r || r->count>=40u || !size || size>64u || at<0x10000u || at>UINT64_C(0x7fffffffffff)-size)return FALSE;
    LwdRange *range=&r->range[r->count];
    if(!r->read(r->opaque,at,range->bytes,size))return FALSE;
    range->at=at;range->size=size;++r->count;memcpy(out,range->bytes,size);return TRUE;
}
static inline void lwd_sample(LwdRead read,void *opaque,uintptr_t widget,uintptr_t root,LwdSample *out) {
    if(!out)return;memset(out,0,sizeof(*out));if(!read || !widget)return;
    LwdReader r={.read=read,.opaque=opaque};LwdSample sample={0};
    for(unsigned i=0;i<8u && widget;++i) {
        for(unsigned j=0;j<i;++j)if(sample.node[j].at==widget)return;
        LwdNode *n=&sample.node[i];uintptr_t links[3];n->at=widget;
        if(!lwd_read(&r,widget,&n->vt,8) || !lwd_read(&r,widget+0xD8,&n->flags,4) ||
           !lwd_read(&r,widget+0xE0,links,24))return;
        n->context=links[0];n->parent=links[2];++sample.count;
        if(widget==root){sample.state=1u;break;}
        widget=n->parent;
    }
    if(!sample.state)sample.state=2u; /* Capped/not connected, not absent. */
    /* Tagged CString as in pdx_string/tnr_not_private; never guess storage. */
    unsigned char name[64]={0},head[16]={0};uintptr_t indirect=0;
    if(lwd_read(&r,sample.node[0].at+0x198,head,16)) {
        uint32_t length=head[15],capacity=0;BOOL valid=FALSE;
        if(!(head[15]&0x80u)) {
            if(length<=14u){memcpy(name,head,length+1u);valid=TRUE;}
        } else {
            memcpy(&indirect,head,8);memcpy(&length,head+8,4);memcpy(&capacity,head+12,4);
            capacity&=0x7fffffffu;
            if(length<64u && capacity>length)valid=lwd_read(&r,indirect,name,length+1u);
        }
        uint64_t hash=UINT64_C(14695981039346656037);unsigned i=0;
        while(i<64u && name[i]>=33u && name[i]<=126u){hash=(hash^name[i])*UINT64_C(1099511628211);++i;}
        if(valid && i==length && i && i<64u && !name[i]){sample.name_known=1;sample.name_length=i;sample.name_id=hash;}
    }
    unsigned char fresh[64];
    for(unsigned pass=0;pass<2u;++pass)for(unsigned i=0;i<r.count;++i) {
        LwdRange *range=&r.range[i];
        if(!read(opaque,range->at,fresh,range->size) || memcmp(fresh,range->bytes,range->size)) {
            SecureZeroMemory(&r,sizeof(r));SecureZeroMemory(name,sizeof(name));SecureZeroMemory(fresh,sizeof(fresh));return;
        }
    }
    *out=sample;
    SecureZeroMemory(&r,sizeof(r));SecureZeroMemory(name,sizeof(name));SecureZeroMemory(fresh,sizeof(fresh));
}
#endif
