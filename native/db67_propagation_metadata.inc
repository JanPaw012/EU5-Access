#include "db67_propagation_metadata.h"
#include <string.h>

#ifndef DB67_PROPAGATION_HBOX_RVA
#define DB67_PROPAGATION_HBOX_RVA 0xCCF5D18u
#define DB67_PROPAGATION_VBOX_RVA 0xCCF6618u
#define DB67_PROPAGATION_UBER_WIDGET_RVA 0xCCF4A68u
#define DB67_PROPAGATION_WIDGET_RVA 0xCECD488u
#define DB67_PROPAGATION_TEXT_RVA 0xCCF8A08u
#endif
_Static_assert(sizeof(uintptr_t)==8,"DB67 propagation needs x64");
typedef struct DpmRange {uintptr_t at;size_t size;unsigned char bytes[16];} DpmRange;
typedef struct DpmLedger {const Db67NativeReadOps *ops;DpmRange ranges[DB67_PROPAGATION_RANGES];unsigned count,reason;} DpmLedger;
static int dpm_pointer(uintptr_t p){return p>=0x10000u && p<=UINT64_C(0x00007fffffffffff);}
static int dpm_fail(DpmLedger *l,unsigned r){if(!l->reason)l->reason=r;return 0;}
static int dpm_raw(DpmLedger *l,uintptr_t at,void *out,size_t n){
    memset(out,0,n);
    if(!n || n>16u || !dpm_pointer(at) || n-1u>UINT64_C(0x00007fffffffffff)-at || !l->ops->read(l->ops->opaque,at,out,n)){
        memset(out,0,n);return dpm_fail(l,DB67_PROPAGATION_UNREADABLE);
    }
    return 1;
}
static int dpm_read(DpmLedger *l,uintptr_t at,void *out,size_t n){
    if(l->count==DB67_PROPAGATION_RANGES)return dpm_fail(l,DB67_PROPAGATION_BUDGET);
    DpmRange *r=&l->ranges[l->count];
    if(!dpm_raw(l,at,r->bytes,n))return 0;
    r->at=at;r->size=n;++l->count;memcpy(out,r->bytes,n);return 1;
}
static int dpm_final(DpmLedger *l){
    unsigned char bytes[16];
    for(unsigned pass=0;pass<2;++pass){
        for(unsigned i=0;i<l->count;++i){
            DpmRange *r=&l->ranges[pass?i:l->count-i-1u];
            if(!dpm_raw(l,r->at,bytes,r->size))return 0;
            if(memcmp(r->bytes,bytes,r->size))return dpm_fail(l,DB67_PROPAGATION_CHANGED);
        }
    }
    return 1;
}
static int dpm_node(DpmLedger *l,uintptr_t at,uintptr_t vt,uintptr_t parent,uintptr_t context,Db67PropagationNode *n){
    n->address=at;
    if(!dpm_read(l,at,&n->vtable,8) || !dpm_read(l,at+0xE0,&n->context,8) || !dpm_read(l,at+0xF0,&n->parent,8))return 0;
    if(n->vtable!=vt || n->context!=context || n->parent!=parent)return dpm_fail(l,DB67_PROPAGATION_IDENTITY);
    return 1;
}
static int dpm_children(DpmLedger *l,Db67PropagationNode *n,unsigned count){
    unsigned char header[16];
    if(!dpm_read(l,n->address+0xF8,header,16))return 0;
    memcpy(&n->children,header,8);memcpy(&n->capacity,header+8,4);memcpy(&n->count,header+12,4);
    if(n->count!=(int32_t)count || n->capacity<n->count || n->capacity>128 ||
       (count && (!dpm_pointer(n->children) || count*8u-1u>UINT64_C(0x00007fffffffffff)-n->children)))
        return dpm_fail(l,DB67_PROPAGATION_SHAPE);
    return 1;
}
static int dpm_button(DpmLedger *l,uintptr_t base,const Db67PropagationNode *n,Db67PropagationButton *b){
    if(!dpm_read(l,n->vtable+0x240,&b->method240,8))return 0;
    if(b->method240!=base+DB67_NATIVE_BUTTON_PROPAGATE_RVA)return dpm_fail(l,DB67_PROPAGATION_IDENTITY);
    return dpm_read(l,n->address+0x8F0,&b->state8f0,1) &&
        dpm_read(l,n->address+0x8F8,&b->propagate8f8,1) && dpm_read(l,n->address+0x8F9,&b->receive8f9,1);
}
static int dpm_collect(DpmLedger *l,const Db67PropagationTarget *t,Db67PropagationMetadata *m){
    static const uintptr_t menu[7]={DB67_PROPAGATION_VBOX_RVA,DB67_PROPAGATION_VBOX_RVA,DB67_PROPAGATION_VBOX_RVA,
        DB67_PROPAGATION_UBER_WIDGET_RVA,DB67_PROPAGATION_UBER_WIDGET_RVA,DB67_PROPAGATION_WIDGET_RVA,DB67_PROPAGATION_WIDGET_RVA};
    static const uintptr_t back[7]={DB67_PROPAGATION_HBOX_RVA,DB67_PROPAGATION_VBOX_RVA,DB67_PROPAGATION_UBER_WIDGET_RVA,
        DB67_PROPAGATION_UBER_WIDGET_RVA,DB67_PROPAGATION_UBER_WIDGET_RVA,DB67_PROPAGATION_WIDGET_RVA,DB67_PROPAGATION_WIDGET_RVA};
    const uintptr_t *types=t->entry_id==8?menu:back;unsigned count=t->inner?2u:1u;
    m->binding=*t;m->direct_child_count=count;uintptr_t root=0;
    if(!dpm_read(l,t->context+0xD8,&root,8))return 0;
    if(root!=t->ancestors[6])return dpm_fail(l,DB67_PROPAGATION_IDENTITY);
    if(!dpm_node(l,t->button,t->image_base+DB67_NATIVE_BUTTON_VTABLE_RVA,t->ancestors[0],t->context,&m->button) ||
       !dpm_children(l,&m->button,count))return 0;
    for(unsigned i=0;i<count;++i)if(!dpm_read(l,m->button.children+i*8u,&m->child[i],8))return 0;
    if((count==1 && m->child[0]!=t->textbox) || (count==2 && !((m->child[0]==t->textbox && m->child[1]==t->inner) ||
       (m->child[1]==t->textbox && m->child[0]==t->inner))))return dpm_fail(l,DB67_PROPAGATION_SHAPE);
    if(!dpm_node(l,t->textbox,t->image_base+DB67_PROPAGATION_TEXT_RVA,t->button,t->context,&m->textbox) || !dpm_children(l,&m->textbox,0))return 0;
    if(t->inner && (!dpm_node(l,t->inner,t->image_base+DB67_NATIVE_BUTTON_VTABLE_RVA,t->button,t->context,&m->inner) ||
        !dpm_children(l,&m->inner,0)))return 0;
    for(unsigned i=0;i<DB67_PROPAGATION_ANCESTORS;++i){
        uintptr_t parent=i+1u<DB67_PROPAGATION_ANCESTORS?t->ancestors[i+1u]:0;
        if(!dpm_node(l,t->ancestors[i],t->image_base+types[i],parent,t->context,&m->ancestors[i]))return 0;
    }
    return dpm_button(l,t->image_base,&m->button,&m->outer_state) &&
        (!t->inner || dpm_button(l,t->image_base,&m->inner,&m->inner_state));
}
static unsigned db67_propagation_check(const Db67NativeReadOps *ops,const Db67PropagationTarget *t,Db67PropagationMetadata *out){
    if(out)memset(out,0,sizeof(*out));
    if(!ops || !ops->read || !t || !out || !dpm_pointer(t->image_base) ||
       t->image_base>UINT64_C(0x00007fffffffffff)-DB67_MODE_IMAGE_SIZE || !dpm_pointer(t->context) ||
       (t->entry_id!=8 && t->entry_id!=16) || (t->entry_id==8 && t->inner) || (t->entry_id==16 && !t->inner))return DB67_PROPAGATION_ARGUMENT;
    uintptr_t all[10]={t->button,t->textbox};unsigned nodes=2;
    if(t->inner)all[nodes++]=t->inner;
    for(unsigned i=0;i<7;++i)all[nodes++]=t->ancestors[i];
    for(unsigned i=0;i<nodes;++i){
        if(!dpm_pointer(all[i]) || all[i]==t->context)return DB67_PROPAGATION_ARGUMENT;
        for(unsigned j=0;j<i;++j)if(all[i]==all[j])return DB67_PROPAGATION_ARGUMENT;
    }
    Db67PropagationMetadata value;DpmLedger ledger;memset(&value,0,sizeof(value));memset(&ledger,0,sizeof(ledger));ledger.ops=ops;
    if(!dpm_collect(&ledger,t,&value) || !dpm_final(&ledger))return ledger.reason;
    *out=value;return DB67_PROPAGATION_OBSERVED;
}
