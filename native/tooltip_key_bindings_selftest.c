/* Read-only model fixtures. No EU5, keyboard hook, input or native callback. */
#include <stdio.h>
#include <stdlib.h>
#include "tooltip_key_bindings.inc"
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
typedef struct Region {uintptr_t at;void *data;size_t size;} Region;
static Region regions[16];static unsigned region_count;
static uintptr_t image=0x10000000u,from_scan,from_key,global_profile;
static uint32_t initialized,keycode;
static unsigned char context[0x700],root[0x200],registry[0xD0],profile[0x30];
static unsigned char actions[3][0xB8],replacement[3][0xB8],buckets[20][40];
static uintptr_t change_at,change_to;static unsigned change_reads,change_after;
static void add_region(uintptr_t at,void *data,size_t size) {regions[region_count++]=(Region){at,data,size};}
static int read_fixture(uintptr_t at,void *out,size_t size,void *unused) {
    (void)unused;
    for(unsigned i=0;i<region_count;++i)if(at>=regions[i].at && size<=regions[i].size &&
       at-regions[i].at<=regions[i].size-size) {
        void *actual=(unsigned char *)regions[i].data+(at-regions[i].at);
        memcpy(out,actual,size);
        if(at==change_at && ++change_reads==change_after)memcpy(actual,&change_to,8);
        return 1;
    }
    return 0;
}
static void ptr(void *data,unsigned off,uintptr_t value) {memcpy((unsigned char *)data+off,&value,8);}
static void word(void *data,unsigned off,uint32_t value) {memcpy((unsigned char *)data+off,&value,4);}
static void binding(unsigned action,unsigned slot,unsigned present,int tag,uint32_t key,uint32_t modifiers) {
    unsigned char *field=actions[action]+0x34+slot*0x2C;
    memset(field,0xDA,44);field[0x28]=(unsigned char)present;field[0x24]=(unsigned char)tag;
    word(field,0,key);word(field,4,modifiers);
}
static void init(void) {
    memset(context,0,sizeof(context));memset(root,0,sizeof(root));memset(registry,0,sizeof(registry));
    memset(profile,0,sizeof(profile));memset(actions,0,sizeof(actions));memset(buckets,0,sizeof(buckets));
    initialized=1;keycode='t';from_scan=image+0x59B2540u;from_key=image+0x59B2870u;
    global_profile=(uintptr_t)profile;
    ptr(context,0xD8,(uintptr_t)root);ptr(root,0xE0,(uintptr_t)context);
    ptr(context,0x448,(uintptr_t)registry);ptr(registry,0,(uintptr_t)context);
    ptr(registry,0x48,(uintptr_t)buckets);word(registry,0x54,15);
    ptr(registry,0x60,image+0x75C4660u);
    ptr(profile,0x20,(uintptr_t)actions);word(profile,0x28,3);word(profile,0x2C,2);
    for(unsigned a=0;a<3;++a){word(actions[a],0,11+a);for(unsigned s=0;s<3;++s)binding(a,s,0,3,'t',0x300);}
    region_count=0;
    add_region(image+0x82F2C34u,&initialized,4);add_region(image+0x75A0ED8u,&from_scan,8);
    add_region(image+0x75A0EE0u,&from_key,8);add_region(image+0x82F3C7Cu+4u*23u,&keycode,4);
    add_region(image+0x83FF680u,&global_profile,8);
    add_region((uintptr_t)context,context,sizeof(context));add_region((uintptr_t)root,root,sizeof(root));
    add_region((uintptr_t)registry,registry,sizeof(registry));add_region((uintptr_t)profile,profile,sizeof(profile));
    add_region((uintptr_t)actions,actions,sizeof(actions));add_region((uintptr_t)replacement,replacement,sizeof(replacement));
    add_region((uintptr_t)buckets,buckets,sizeof(buckets));change_at=change_to=change_reads=change_after=0;
}
static unsigned current(TtBindingsSnapshot *out) {
    return tt_bindings_current(image,(uintptr_t)context,(uintptr_t)root,read_fixture,NULL,out);
}
int main(void) {
    TtBindingsSnapshot out={0};init();
    CHECK(current(&out)==TT_KEY_BINDINGS_FREE && out.stage==TT_BINDING_STAGE_COMPLETE);
    CHECK(out.profile_count==2 && out.keycode=='t' && !out.profile_conflicts && !out.gui_conflicts);
    binding(0,0,1,0,'t',0xC0); /* The actual Ctrl+T must not conflict with Alt+T. */
    CHECK(current(&out)==TT_KEY_BINDINGS_FREE && out.keyboard_slots==1);
    binding(0,2,1,0,'t',0x300); /* Includes the native third slot, outside the GUI. */
    CHECK(current(&out)==TT_KEY_BINDINGS_CONFLICT && out.profile_conflicts==1);
    binding(0,2,1,0,'t',0x100);CHECK(current(&out)==TT_KEY_BINDINGS_CONFLICT);
    binding(0,2,1,0,'t',0x200);CHECK(current(&out)==TT_KEY_BINDINGS_CONFLICT);
    binding(0,2,1,0,'t',0x3C0);CHECK(current(&out)==TT_KEY_BINDINGS_FREE);
    binding(0,2,1,1,'t',0x300);CHECK(current(&out)==TT_KEY_BINDINGS_FREE);
    binding(0,2,1,2,'t',0x300);CHECK(current(&out)==TT_KEY_BINDINGS_FREE);
    binding(0,2,1,3,'t',0x300);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN && out.stage==TT_BINDING_STAGE_PROFILE);
    binding(0,2,2,0,'t',0x300);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);
    binding(0,2,0,3,'t',0x300);CHECK(current(&out)==TT_KEY_BINDINGS_FREE); /* Inactive stale bytes ignored. */
    word(actions[1],0,11);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);word(actions[1],0,12);
    ptr(context,0x118,(uintptr_t)root);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN && out.native_focus);
    ptr(context,0x118,0);context[0x4F8]=1;CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);context[0x4F8]=0;
    ptr(registry,8,1);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);ptr(registry,8,0);
    ptr(registry,0,99);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);ptr(registry,0,(uintptr_t)context);
    from_scan++;CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN && out.stage==TT_BINDING_STAGE_KEYMAP);from_scan--;
    keycode='y';CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);keycode='t';
    initialized=0;CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);initialized=1;
    word(registry,0x54,14);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);word(registry,0x54,15);
    unsigned index=tt_bindings_gui_hash('t',4)&15u;
    buckets[index][4]=1;word(buckets[index],8,'t');word(buckets[index],12,4);
    ptr(buckets[index],0x10,1);word(buckets[index],0x18,1);word(buckets[index],0x1C,1);
    word(registry,0x50,1);registry[0x58]=1;
    /* Address1 is not readable: a potential callback target is enough for a
     * conservative conflict; no callback/source/text pointer is followed. */
    CHECK(current(&out)==TT_KEY_BINDINGS_CONFLICT && out.gui_conflicts==1 && !out.profile_conflicts);
    word(buckets[index],0x1C,0);CHECK(current(&out)==TT_KEY_BINDINGS_FREE);
    word(buckets[index],0x1C,2);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);word(buckets[index],0x1C,1);
    /* A real collision requires distance2; compressed Alt4 is distinct from
     * SDL profile Alt0300 and must be used for the native GUI map. */
    memcpy(buckets[index+1],buckets[index],40);buckets[index+1][4]=2;
    word(buckets[index],8,'x');word(registry,0x50,2);registry[0x58]=2;
    CHECK(current(&out)==TT_KEY_BINDINGS_CONFLICT && out.gui_conflicts==1);
    word(buckets[index+1],12,0x300);CHECK(current(&out)==TT_KEY_BINDINGS_FREE);
    memcpy(replacement,actions,sizeof(actions));
    change_at=(uintptr_t)profile+0x20;change_after=2;change_to=(uintptr_t)replacement;
    CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN && out.stage==TT_BINDING_STAGE_CHANGED);
    init();ptr(root,0xE0,99);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN && out.stage==TT_BINDING_STAGE_CONTEXT);
    init();word(profile,0x28,4097);CHECK(current(&out)==TT_KEY_BINDINGS_UNKNOWN);
    CHECK(tt_bindings_current(image,(uintptr_t)context,(uintptr_t)root,read_fixture,NULL,NULL)==TT_KEY_BINDINGS_UNKNOWN);
    printf("Tooltip registered bindings: %u PASS (pure read-only fixture).\n",checks);return 0;
}
