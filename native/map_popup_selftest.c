/* Synthetic exact terrain-popup candidate, actual lobby proof and metadata
 * headers. No EU5, callbacks, NativePick, private text, input or campaign. */
#define main mpp_previous_lobby_selftest_main
#include "new_game_transition_lobby_selftest.c"
#undef main
static uintptr_t mpp_entry,mpp_text;
static unsigned mpp_padding_reads,mpp_text_reads;
static BOOL mpp_read(uintptr_t address,void *out,SIZE_T size) {
    /* Only [0,16) and BYTE+10 are active. Catch accidental raw record32 reads
     * including inactive bytes, rather than merely poisoning their contents. */
    if(mpp_entry && address<mpp_entry+32u && address+size>mpp_entry) {
        if(address<mpp_entry || address+size>mpp_entry+17u) {
            ++mpp_padding_reads;return FALSE;
        }
    }
    if(mpp_text && address>=mpp_text && address<mpp_text+0x100u) {
        ++mpp_text_reads;return FALSE;
    }
    return read_exact(address,out,size);
}
#define read_exact mpp_read
#include "map_popup.inc"
#undef read_exact

typedef struct MppFixture {
    NglFixture lobby;
    _Alignas(8) unsigned char context[0x320],special[0x210],popup[0x210],child[0x210],sibling[0x210];
    _Alignas(8) unsigned char entry[2][32];
    uintptr_t special_children[3],popup_children[2],replacement[3];
    NgLobbyProof proof;
} MppFixture;
static void mpp_vector(unsigned char *object,unsigned field,uintptr_t array,uint32_t capacity,uint32_t count) {
    ngl_ptr(object,field,array);ngl_word(object,field+8,capacity);ngl_word(object,field+12,count);
}
static void mpp_init(MppFixture *f) {
    ZeroMemory(f,sizeof(*f));ngl_init(&f->lobby);
    uintptr_t context=(uintptr_t)f->context,special=(uintptr_t)f->special,popup=(uintptr_t)f->popup;
    memcpy(f->context,f->lobby.context,sizeof(f->lobby.context));
    ngl_ptr(ngl_roots,0,context);
    ngl_ptr(f->lobby.owner,0xE0,context);ngl_ptr(f->lobby.layer,0xE0,context);
    ngl_ptr(f->lobby.root,0xE0,context);ngl_ptr(f->lobby.tool,0xE0,context);
    for(unsigned i=0;i<273;++i) ngl_ptr(f->lobby.spare[i],0xE0,context);
    ngl_word(f->lobby.root,0x100,2);ngl_word(f->lobby.layer,0x100,274);
    ngl_ptr(f->context,0xE0,special);
    ngl_node(f->special,WIDGET_VTABLE_RVA,"_tooltip_root_",0,context,0x4120u);
    ngl_node(f->popup,0x656D6E8u,"CountryMapTooltip_terrain",special,context,0x4000u);
    ngl_node(f->child,UBER_WIDGET_VTABLE_RVA,NULL,popup,context,0x4020u);
    ngl_node(f->sibling,UBER_WIDGET_VTABLE_RVA,NULL,special,context,0x4008u);
    f->special_children[0]=popup;f->special_children[1]=(uintptr_t)f->sibling;
    f->popup_children[0]=(uintptr_t)f->child;
    mpp_vector(f->special,0xF8,(uintptr_t)f->special_children,2,2);
    mpp_vector(f->popup,0xF8,(uintptr_t)f->popup_children,1,1);
    memset(f->entry,0xA5,sizeof(f->entry));
    ngl_ptr(f->entry[0],0,popup);ngl_ptr(f->entry[0],8,0);f->entry[0][0x10]=1;
    mpp_vector(f->context,0x1C0,(uintptr_t)f->entry,1,1);
    mpp_entry=(uintptr_t)f->entry;mpp_text=(uintptr_t)f->child+0x3C8u;
    mpp_padding_reads=mpp_text_reads=0;
    CHECK(ng_lobby_ready(&f->proof));CHECK(!ngl_private_reads);
}
#define MPP_REJECT(f) do {CHECK(!mp_popup_ready(&(f)->proof)); \
    CHECK(!mpp_padding_reads && !mpp_text_reads && !ngl_private_reads);mpp_init(f); \
} while(0)
static void mpp_positive(MppFixture *f) {
    MpPopupStamp first,second;
    CHECK(mp_popup_ready(&f->proof));CHECK(mp_popup_sample(&f->proof,&first));
    CHECK(mp_popup_sample(&f->proof,&second));CHECK(!memcmp(&first,&second,sizeof(first)));
    CHECK(first.window==(uintptr_t)f->popup && first.origin==0 && first.explicit_candidate==1);
    CHECK(first.popup_list.count==1 && first.popup_list.capacity==1);
    CHECK(first.special==(uintptr_t)f->special && first.special_list.count==2);
    CHECK(first.window_node.flags==0x4000u && first.window_child==(uintptr_t)f->child);
    CHECK(first.window_child_vtable==ngl_fixture_base+UBER_WIDGET_VTABLE_RVA);
    CHECK(!mpp_padding_reads && !mpp_text_reads && !ngl_private_reads);
    ngl_word(f->popup,0xD8,0xABC04000u);ngl_word(f->special,0xD8,0xDEF04120u);
    ngl_word(f->lobby.root,0xD8,0xFED04120u);
    CHECK(mp_popup_ready(&f->proof));CHECK(mp_popup_sample(&f->proof,&second));
    CHECK(!memcmp(&first,&second,sizeof(first)));mpp_init(f);
    /* Zero candidates, including retained allocation after closing, is not a
     * new modal. No candidate bytes need to be read in the empty case. */
    ngl_word(f->context,0x1CC,0);CHECK(mp_popup_ready(&f->proof));
    mpp_vector(f->context,0x1C0,0,0,0);CHECK(mp_popup_ready(&f->proof));mpp_init(f);
    /* The caller's existing exact hidden preparation-modal proof remains
     * admissible. Its active variant and any unknown modal are refused. */
    ngl_hidden_modal(&f->lobby);
    memcpy(f->context+0x2C0,f->lobby.context+0x2C0,16);
    ngl_ptr(f->lobby.spare[0],0xE0,(uintptr_t)f->context);
    CHECK(ng_lobby_ready(&f->proof));CHECK(mp_popup_ready(&f->proof));
    ngl_word(f->lobby.spare[0],0xD8,0x40B0u);MPP_REJECT(f);
    CHECK(!mp_popup_ready(NULL));CHECK(!mp_popup_sample(&f->proof,NULL));
    memset(&first,0xCC,sizeof(first));CHECK(!mp_popup_sample(NULL,&first));CHECK(ngl_zero(&first,sizeof(first)));
}
static void mpp_refusals(MppFixture *f) {
    ngl_word(f->context,0x1CC,2);MPP_REJECT(f);
    ngl_word(f->context,0x1C8,2);MPP_REJECT(f);
    ngl_word(f->context,0x1C8,0);MPP_REJECT(f);
    ngl_word(f->context,0x1CC,UINT32_MAX);MPP_REJECT(f);
    ngl_ptr(f->context,0x1C0,(uintptr_t)f->entry+1u);MPP_REJECT(f);
    ngl_ptr(f->entry[0],8,(uintptr_t)f->sibling);MPP_REJECT(f);
    f->entry[0][0x10]=0;MPP_REJECT(f);
    f->entry[0][0x10]=2;MPP_REJECT(f);
    ngl_ptr(f->entry[0],0,(uintptr_t)f->child);MPP_REJECT(f);
    ngl_ptr(f->popup,0,ngl_fixture_base+WINDOW_VTABLE_RVA);MPP_REJECT(f);
    ngl_ptr(f->popup,0,ngl_fixture_base+UBER_WIDGET_VTABLE_RVA);MPP_REJECT(f);
    strcpy((char *)f->popup+0x198,"CountryMapTooltipDefault");MPP_REJECT(f);
    strcpy((char *)f->popup+0x198,"CountryMapTooltip_Terrain");MPP_REJECT(f);
    ngl_word(f->popup,0xD8,0x4008u);MPP_REJECT(f);
    ngl_word(f->popup,0xD8,0x4002u);MPP_REJECT(f);
    ngl_ptr(f->popup,0xF0,(uintptr_t)f->lobby.root);MPP_REJECT(f);
    ngl_ptr(f->popup,0xE0,(uintptr_t)f->lobby.context);MPP_REJECT(f);
    ngl_ptr(f->context,0xD8,(uintptr_t)f->special);MPP_REJECT(f);
    ngl_ptr(f->context,0xE0,(uintptr_t)f->lobby.root);MPP_REJECT(f);
    ngl_ptr(f->special,0,ngl_fixture_base+UBER_WIDGET_VTABLE_RVA);MPP_REJECT(f);
    strcpy((char *)f->special+0x198,"_root_");MPP_REJECT(f);
    ngl_ptr(f->special,0xF0,(uintptr_t)f->lobby.root);MPP_REJECT(f);
    ngl_ptr(f->special,0xE0,(uintptr_t)f->lobby.context);MPP_REJECT(f);
    ngl_word(f->special,0xD8,0x4128u);MPP_REJECT(f);
    ngl_word(f->lobby.root,0xD8,0x4000u);MPP_REJECT(f);
    ngl_ptr(f->lobby.root,0xE0,(uintptr_t)f->lobby.context);MPP_REJECT(f);
    f->special_children[1]=f->special_children[0];MPP_REJECT(f);
    f->special_children[0]=(uintptr_t)f->child;MPP_REJECT(f);
    ngl_ptr(f->sibling,0xF0,(uintptr_t)f->popup);MPP_REJECT(f);
    ngl_ptr(f->sibling,0xE0,(uintptr_t)f->lobby.context);MPP_REJECT(f);
    ngl_word(f->special,0x104,0);MPP_REJECT(f);
    ngl_word(f->special,0x100,1);MPP_REJECT(f);
    ngl_word(f->special,0x104,257);ngl_word(f->special,0x100,257);MPP_REJECT(f);
    ngl_word(f->popup,0x104,0);MPP_REJECT(f);
    ngl_word(f->popup,0x104,2);ngl_word(f->popup,0x100,2);MPP_REJECT(f);
    ngl_ptr(f->child,0xF0,(uintptr_t)f->special);MPP_REJECT(f);
    ngl_ptr(f->child,0xE0,(uintptr_t)f->lobby.context);MPP_REJECT(f);
    ngl_ptr(f->child,0,0);MPP_REJECT(f);
    f->popup_children[0]=(uintptr_t)f->popup;MPP_REJECT(f);
    ngl_word(f->context,0x2CC,1);MPP_REJECT(f);
    for(unsigned i=0;i<3;++i) {
        const unsigned offsets[3]={0x2FCu,0x314u,0x2E4u};
        ngl_word(f->context,offsets[i],1);MPP_REJECT(f);
    }
    ngl_fail_address=(uintptr_t)f->entry+0x10u;MPP_REJECT(f);
    ngl_fail_address=(uintptr_t)f->special_children;MPP_REJECT(f);
    ngl_fail_address=(uintptr_t)f->popup+0x198u;MPP_REJECT(f);
    ngl_fail_address=(uintptr_t)f->context+0x1CCu;MPP_REJECT(f);
}
static void mpp_races(MppFixture *f) {
    uintptr_t pointer=(uintptr_t)f->sibling;
    ngl_change((uintptr_t)f->entry,(uintptr_t)f->entry,&pointer,8,1);MPP_REJECT(f);
    pointer=(uintptr_t)f->child;
    ngl_change((uintptr_t)f->entry+8u,(uintptr_t)f->entry+8u,&pointer,8,1);MPP_REJECT(f);
    unsigned char flag=0;
    ngl_change((uintptr_t)f->entry+0x10u,(uintptr_t)f->entry+0x10u,&flag,1,1);MPP_REJECT(f);
    uint32_t changed=0x4008u;
    ngl_change((uintptr_t)f->popup+0xD8u,(uintptr_t)f->popup+0xD8u,&changed,4,1);MPP_REJECT(f);
    changed=0x4122u;
    ngl_change((uintptr_t)f->special+0xD8u,(uintptr_t)f->special+0xD8u,&changed,4,1);MPP_REJECT(f);
    pointer=(uintptr_t)f->lobby.root;
    ngl_change((uintptr_t)f->popup+0xF0u,(uintptr_t)f->popup+0xF0u,&pointer,8,1);MPP_REJECT(f);
    pointer=ngl_fixture_base+WIDGET_VTABLE_RVA;
    ngl_change((uintptr_t)f->child,(uintptr_t)f->child,&pointer,8,1);MPP_REJECT(f);
    /* The helper snapshots both current children in one 16-byte read. Match
     * that actual read width so the injected duplicate really occurs. */
    uintptr_t changed_children[2]={(uintptr_t)f->sibling,(uintptr_t)f->sibling};
    ngl_change((uintptr_t)f->special_children,(uintptr_t)f->special_children,
        changed_children,sizeof(changed_children),1);MPP_REJECT(f);
    changed=0;
    ngl_change((uintptr_t)f->context+0x1CCu,(uintptr_t)f->context+0x1CCu,&changed,4,1);MPP_REJECT(f);
    pointer=(uintptr_t)f->replacement;
    ngl_change((uintptr_t)f->context+0x1C0u,(uintptr_t)f->context+0x1C0u,&pointer,8,1);MPP_REJECT(f);
    /* Mutating an inactive byte does not change the verified meaning. The
     * read tripwire above rejects raw-entry comparisons including padding. */
    flag=0x43;
    ngl_change((uintptr_t)f->entry+0x10u,(uintptr_t)f->entry+0x11u,&flag,1,1);
    CHECK(mp_popup_ready(&f->proof));CHECK(!mpp_padding_reads && !mpp_text_reads && !ngl_private_reads);
    mpp_init(f);
}
static void mpp_diagnostics(MppFixture *f) {
    mpp_init(f);ngl_word(f->special,0xD8u,0xABC04128u);
    CHECK(!mp_popup_ready(&f->proof));
    CHECK(mp_popup_diagnostic.sample==1u && mp_popup_diagnostic.clause==MP_POPUP_DIAG_NODE_FLAGS &&
        mp_popup_diagnostic.node==MP_POPUP_NODE_SPECIAL &&
        (mp_popup_diagnostic.known&MP_POPUP_KNOWN_SPECIAL_FLAGS) && mp_popup_diagnostic.special_flags==0xABC04128u &&
        !(mp_popup_diagnostic.known&MP_POPUP_KNOWN_HEADER));
    mpp_init(f);ngl_ptr(f->entry[0],8u,(uintptr_t)f->sibling);
    CHECK(!mp_popup_ready(&f->proof) && mp_popup_diagnostic.clause==MP_POPUP_DIAG_ORIGIN &&
        (mp_popup_diagnostic.known&MP_POPUP_KNOWN_HEADER) && mp_popup_diagnostic.popup_count==1u &&
        !(mp_popup_diagnostic.known&MP_POPUP_KNOWN_CANDIDATE));
    mpp_init(f);f->entry[0][0x10]=2u;
    CHECK(!mp_popup_ready(&f->proof) && mp_popup_diagnostic.clause==MP_POPUP_DIAG_CANDIDATE &&
        mp_popup_diagnostic.candidate==2u && (mp_popup_diagnostic.known&MP_POPUP_KNOWN_CANDIDATE));
    for(unsigned i=0;i<3u;++i) {
        const unsigned offsets[3]={0x2FCu,0x314u,0x2E4u};mpp_init(f);ngl_word(f->context,offsets[i],7u);
        CHECK(!mp_popup_ready(&f->proof) && mp_popup_diagnostic.clause==MP_POPUP_DIAG_OTHER_NONEMPTY &&
            (mp_popup_diagnostic.known&MP_POPUP_KNOWN_OTHER) && mp_popup_diagnostic.other_index==i &&
            mp_popup_diagnostic.other_count==7u && !(mp_popup_diagnostic.known&MP_POPUP_KNOWN_HEADER));
    }
    mpp_init(f);uint64_t changed=0;
    /* Change after the LAST read of sample1. The injection matches that
     * actual8B read and clears our fixture count plus adjacent zero padding;
     * changing a header during ld_vector would instead fail sample1. */
    ngl_change((uintptr_t)f->child+0xE0u,(uintptr_t)f->context+0x1CCu,&changed,8,1);
    CHECK(!mp_popup_ready(&f->proof) && mp_popup_diagnostic.sample==2u &&
        mp_popup_diagnostic.clause==MP_POPUP_DIAG_SAMPLE_REPEAT);
    mpp_init(f);CHECK(mp_popup_ready(&f->proof) && !mp_popup_diagnostic.clause);
    CHECK(!mp_popup_ready(NULL) && mp_popup_diagnostic.clause==MP_POPUP_DIAG_ARGUMENT &&
        !mp_popup_diagnostic.known && !mp_popup_diagnostic.special_flags && !mp_popup_diagnostic.candidate);
    CHECK(!mpp_padding_reads && !mpp_text_reads && !ngl_private_reads);mpp_init(f);
}
static void mpp_name_diagnostics(MppFixture *f) {
    char observed[64]="CountryMapTooltip_terrain";
    mpp_init(f);
    /* This is the same supported indirect comparison as object_name_is;
     * the accepted popup proof and its whitelist remain unchanged. */
    ZeroMemory(f->popup+0x198u,64u);ngl_ptr(f->popup,0x198u,(uintptr_t)observed);
    CHECK(object_name_is((uintptr_t)f->popup,"CountryMapTooltip_terrain"));
    CHECK(mp_popup_ready(&f->proof) && !mp_popup_diagnostic.clause);
    observed[0]='X';
    CHECK(!object_name_is((uintptr_t)f->popup,"CountryMapTooltip_terrain"));
    CHECK(!mp_popup_ready(&f->proof) && mp_popup_diagnostic.sample==1u &&
        mp_popup_diagnostic.node==MP_POPUP_NODE_WINDOW &&
        mp_popup_diagnostic.clause==MP_POPUP_DIAG_NODE_NAME &&
        !(mp_popup_diagnostic.known&MP_POPUP_KNOWN_WINDOW_FLAGS));
    ngl_fail_address=(uintptr_t)observed;
    CHECK(!object_name_is((uintptr_t)f->popup,"CountryMapTooltip_terrain"));
    CHECK(!mp_popup_ready(&f->proof) &&
        mp_popup_diagnostic.clause==MP_POPUP_DIAG_NODE_NAME_INDIRECT_READ);
    mpp_init(f);ngl_fail_address=(uintptr_t)f->popup+0x198u;
    CHECK(!object_name_is((uintptr_t)f->popup,"CountryMapTooltip_terrain"));
    CHECK(!mp_popup_ready(&f->proof) &&
        mp_popup_diagnostic.clause==MP_POPUP_DIAG_NODE_NAME_FIELD_READ);
    mpp_init(f);ZeroMemory(f->popup+0x198u,64u);
    CHECK(!object_name_is((uintptr_t)f->popup,"CountryMapTooltip_terrain"));
    CHECK(!mp_popup_ready(&f->proof) &&
        mp_popup_diagnostic.clause==MP_POPUP_DIAG_NODE_NAME_REPRESENTATION);
    /* A readable raw field that does not match, and does not provide the
     * supported indirect address, is not called an observed other string. */
    mpp_init(f);strcpy((char *)f->popup+0x198u,"CountryMapTooltipDefault");
    CHECK(!mp_popup_ready(&f->proof) &&
        mp_popup_diagnostic.clause==MP_POPUP_DIAG_NODE_NAME_REPRESENTATION);
    mpp_init(f);CHECK(mp_popup_ready(&f->proof) && !mp_popup_diagnostic.clause);
    CHECK(!mpp_padding_reads && !mpp_text_reads && !ngl_private_reads);
}
int main(void) {
    MppFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mpp_init(f);mpp_positive(f);mpp_refusals(f);mpp_races(f);mpp_diagnostics(f);mpp_name_diagnostics(f);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_popup_selftest: %u checks PASS\n",ngl_checks);return 0;
}
