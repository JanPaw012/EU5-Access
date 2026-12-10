/* Synthetic recorded lobby/control topology. The reused native lobby fixture
 * supplies the actual typed owner/root proof, not a stub that approves it.
 * No EU5, native calls, keyboard hooks, account/save text or campaign start. */
#define main mp_previous_lobby_selftest_main
#include "new_game_transition_lobby_selftest.c"
#undef main
#define mpf_game_type ngl_game_type
#include "map_content.inc"

typedef struct MpfFixture {
    NglFixture lobby;
    _Alignas(8) unsigned char widget[80][0x210];
    uintptr_t child[MP_PATH_LIMIT][MP_CHILD_LIMIT];
    _Alignas(8) unsigned char game_lobby[0x530],vars_entries[9][40];
} MpfFixture;
static unsigned char *mpf_node(MpfFixture *f,unsigned index) {
    return index?f->widget[index-1u]:f->lobby.owner;
}
static const unsigned mpf_parent[MP_PATH_LIMIT]={
    0,MPP_OWNER,MPP_TOP,MPP_TOP_ROW,MPP_LEFT,MPP_LEFT_ROW,MPP_BACK_OUTER,
    MPP_TOP_ROW,MPP_RIGHT,MPP_TAB_ROW,MPP_TAB,MPP_TAB,
    MPP_OWNER,MPP_RIGHT_PANEL,MPP_RIGHT_BOX,MPP_LIST_CONTAINER,
    MPP_LIST_WINDOW,MPP_LIST_BODY,MPP_LIST_CONTENT
};
static const unsigned mpf_slot[MP_PATH_LIMIT]={
    0,14,0,0,0,0,0,4,0,2,0,1,1,0,3,0,0,1,0
};
static const unsigned mpf_count[MP_PATH_LIMIT]={
    18,1,5,1,7,2,0,1,4,2,0,0,1,4,1,2,3,1,1
};
static const unsigned mpf_vt[MP_PATH_LIMIT]={
    UBER_WIDGET_VTABLE_RVA,UBER_WIDGET_VTABLE_RVA,TESTER_ROW_VTABLE_RVA,
    UBER_WIDGET_VTABLE_RVA,TESTER_ROW_VTABLE_RVA,BUTTON_VTABLE_RVA,BUTTON_VTABLE_RVA,
    UBER_WIDGET_VTABLE_RVA,TESTER_ROW_VTABLE_RVA,BUTTON_VTABLE_RVA,0x657F3A8u,TEXT_VTABLE_RVA,
    UBER_WIDGET_VTABLE_RVA,0x630FE00u,0x630FE00u,UBER_WIDGET_VTABLE_RVA,
    0x630FE00u,0x630FE00u,UBER_WIDGET_VTABLE_RVA
};
static const uint32_t mpf_flags[MP_PATH_LIMIT]={
    0x6020u,0x6000u,0x4020u,0x4020u,0x4020u,0x4000u,0x6000u,
    0x4020u,0x4020u,0x4000u,0x4020u,0x4020u,
    0x6020u,0x4020u,0x4038u,0x4008u,0x4028u,0x4028u,0x4028u
};
static void mpf_init(MpfFixture *f) {
    ZeroMemory(f,sizeof(*f));ngl_init(&f->lobby);mpf_game_type=375u;
    ngl_private_record=0; /* The map reader now intentionally validates GameLobby's public tab. */
    ngl_ptr(f->lobby.record,64,(uintptr_t)f->game_lobby);
    f->lobby.record[64+0x30]=1;f->lobby.record[64+0x3C]=1;
    ngl_ptr(f->game_lobby,0,ngl_fixture_base+0x6319598u);
    ngl_ptr(f->game_lobby,0x518,(uintptr_t)f->vars_entries);
    ngl_word(f->game_lobby,0x524,7u);
    uintptr_t context=(uintptr_t)f->lobby.context;
    for(unsigned i=0;i<MP_PATH_LIMIT;++i) {
        unsigned char *node=mpf_node(f,i);
        uintptr_t parent=i?(uintptr_t)mpf_node(f,mpf_parent[i]):(uintptr_t)f->lobby.layer;
        ngl_node(node,mpf_vt[i],i==MPP_OWNER?"lobbyview":i==MPP_LIST?"lobby_country_list":NULL,
            parent,context,mpf_flags[i]);
        ngl_ptr(node,0xF8,(uintptr_t)f->child[i]);ngl_word(node,0x104,mpf_count[i]);
    }
    for(unsigned i=1;i<MP_PATH_LIMIT;++i)
        f->child[mpf_parent[i]][mpf_slot[i]]=(uintptr_t)mpf_node(f,i);
    unsigned spare=MP_PATH_LIMIT-1u;
    for(unsigned i=0;i<MP_PATH_LIMIT;++i) for(unsigned j=0;j<mpf_count[i];++j) if(!f->child[i][j]) {
        unsigned char *node=f->widget[spare++];
        /* Back outer's second child is its actual public caption. No payload
         * is needed for this minimal iconic/semantic presentation. */
        ngl_node(node,i==MPP_BACK_OUTER?TEXT_VTABLE_RVA:UBER_WIDGET_VTABLE_RVA,NULL,
            (uintptr_t)mpf_node(f,i),context,0x4028u);
        f->child[i][j]=(uintptr_t)node;
    }
}
#define MP_REJECT(f) do {MapDocument rejected;MapLayout controls; \
    memset(&rejected,0xCC,sizeof(rejected));memset(&controls,0xCC,sizeof(controls)); \
    CHECK(!mp_snapshot(&rejected));CHECK(ngl_zero(&rejected,sizeof(rejected))); \
    CHECK(!mp_controls_snapshot(&controls));CHECK(ngl_zero(&controls,sizeof(controls)));mpf_init(f); \
} while(0)
static void mpf_positive(MpfFixture *f) {
    MapDocument doc,sample;MapLayout controls;WCHAR text[MAX_TESTER_SPEECH];
    CHECK(mp_snapshot(&doc));CHECK(mp_sample(&sample));CHECK(!memcmp(&doc,&sample,sizeof(doc)));
    CHECK(doc.loaded && doc.count==3 && doc.list_known && !doc.list_visible);
    CHECK(doc.layout.proof.owner==(uintptr_t)f->lobby.owner && doc.layout.proof.model==(uintptr_t)f->lobby.model);
    CHECK(doc.layout.back==(uintptr_t)mpf_node(f,MPP_BACK) &&
        doc.layout.back_outer==(uintptr_t)mpf_node(f,MPP_BACK_OUTER) &&
        doc.layout.tab==(uintptr_t)mpf_node(f,MPP_TAB) && doc.layout.tab_outer==doc.layout.tab &&
        doc.layout.tab_caption==(uintptr_t)mpf_node(f,MPP_TAB_CAPTION) &&
        doc.layout.list==(uintptr_t)mpf_node(f,MPP_LIST) &&
        doc.layout.list_container==(uintptr_t)mpf_node(f,MPP_LIST_CONTAINER));
    CHECK(mp_controls_snapshot(&controls));CHECK(controls.back==doc.layout.back && controls.tab==doc.layout.tab);
    CHECK(!controls.list && !controls.list_container && ngl_zero(&controls.path[MPP_RIGHT_PANEL],
        sizeof(MpPathNode)*(MP_PATH_LIMIT-MPP_RIGHT_PANEL)));
    CHECK(mp_document_current(&doc));
    CHECK(mp_format(&doc,MP_INFO,text) && wcsstr(text,L"Lobby wyboru kraju") && !wcsstr(text,L"Tekst"));
    CHECK(mp_format(&doc,MP_LIST,text) && wcsstr(text,L"Enter otwiera listę gry") && wcsstr(text,L"wybranej prezentacji") && wcsstr(text,L"nie zmienia wyboru"));
    CHECK(mp_format(&doc,MP_BACK,text) && wcsstr(text,L"Enter dwa razy") && wcsstr(text,L"15 sekund"));
    CHECK(!ngl_private_reads);
    /* Widget padding is ignored, while the complete real 20-bit state stays
     * equal. The underlying typed graph and child pointers remain required. */
    for(unsigned i=0;i<MP_PATH_LIMIT;++i) ngl_word(mpf_node(f,i),0xD8,mpf_flags[i]|0xABC00000u);
    CHECK(mp_snapshot(&sample) && !memcmp(&sample,&doc,sizeof(doc)));CHECK(mp_document_current(&doc));
    CHECK(!ngl_private_reads);mpf_init(f);
    CHECK(!mp_snapshot(NULL));CHECK(!mp_sample(NULL));CHECK(!mp_controls_sample(NULL));CHECK(!mp_controls_snapshot(NULL));
    CHECK(!mp_document_current(NULL));CHECK(!mp_format(NULL,0,text) && !text[0]);
    CHECK(!mp_format(&doc,3,text) && !text[0]);CHECK(!mp_format(&doc,0,NULL));
    sample=doc;sample.list_known=2;CHECK(!mp_format(&sample,MP_LIST,text) && !text[0]);
    sample=doc;sample.layout.list=0;CHECK(!mp_format(&sample,MP_LIST,text) && !text[0]);
    sample=doc;sample.loaded=FALSE;CHECK(!mp_format(&sample,MP_BACK,text) && !text[0]);
}
static void mpf_unknown(MpfFixture *f,BOOL expected_identity) {
    MapDocument doc;MapLayout controls;WCHAR text[MAX_TESTER_SPEECH];
    CHECK(mp_snapshot(&doc));CHECK(doc.loaded && doc.count==3 && !doc.list_known && !doc.list_visible);
    CHECK(mp_controls_snapshot(&controls));CHECK(controls.back==doc.layout.back && controls.tab==doc.layout.tab);
    CHECK((doc.layout.list!=0)==expected_identity && (doc.layout.list_container!=0)==expected_identity);
    CHECK(mp_document_current(&doc));
    CHECK(mp_format(&doc,MP_LIST,text) && wcsstr(text,L"wybranej prezentacji") &&
        wcsstr(text,L"Enter otwiera listę gry") && !wcsstr(text,L"zamknięta") && !wcsstr(text,L"otwarta"));
    CHECK(mp_format(&doc,MP_BACK,text) && wcsstr(text,L"Enter dwa razy"));CHECK(!ngl_private_reads);
    mpf_init(f);
}
static void mpf_list_states(MpfFixture *f) {
    MapDocument before,after;CHECK(mp_snapshot(&before));
    /* These hypothetical open flag combinations are NOT enabled contracts.
     * They prove recovery through fresh Back, never a guessed toggle ACK. */
    ngl_word(mpf_node(f,MPP_LIST_CONTAINER),0xD8,0x4020u);mpf_unknown(f,TRUE);
    ngl_word(mpf_node(f,MPP_LIST_WINDOW),0xD8,0x4000u);mpf_unknown(f,TRUE);
    ngl_word(mpf_node(f,MPP_LIST_BODY),0xD8,0x4020u);mpf_unknown(f,TRUE);
    ngl_word(mpf_node(f,MPP_RIGHT_PANEL),0xD8,0x6038u);mpf_unknown(f,TRUE);
    /* A failed/disconnected list path contributes neither its old identity
     * nor a stale closed state. The independent button graph remains valid. */
    ngl_ptr(mpf_node(f,MPP_LIST),0,(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA);mpf_unknown(f,FALSE);
    strcpy((char *)mpf_node(f,MPP_LIST)+0x198,"other_list");mpf_unknown(f,FALSE);
    ngl_word(mpf_node(f,MPP_RIGHT_BOX),0x104,5);mpf_unknown(f,FALSE);
    ngl_ptr(mpf_node(f,MPP_LIST_CONTENT),0xF0,(uintptr_t)f->lobby.owner);mpf_unknown(f,FALSE);
    ngl_ptr(mpf_node(f,MPP_LIST),0xE0,(uintptr_t)f->lobby.spare[0]);mpf_unknown(f,FALSE);
    ngl_word(mpf_node(f,MPP_LIST),0x110,0);mpf_unknown(f,FALSE);
    ngl_fail_address=(uintptr_t)mpf_node(f,MPP_LIST)+0x198u;mpf_unknown(f,FALSE);
    ngl_word(mpf_node(f,MPP_LIST_CONTAINER),0xD8,0x4020u);
    CHECK(!mp_document_current(&before));CHECK(mp_snapshot(&after) && !after.list_known);
    mpf_init(f);
}
static void mpf_controls_reject(MpfFixture *f) {
    /* Actual active target is Back's inner button. Replacing it with a
     * caption, sibling, detached node or different context is never accepted. */
    ngl_word(mpf_node(f,MPP_BACK),0xD8,0x6008u);MP_REJECT(f);
    ngl_word(mpf_node(f,MPP_TAB),0xD8,0x4008u);MP_REJECT(f);
    ngl_word(mpf_node(f,MPP_TOP),0xD8,0x6008u);MP_REJECT(f);
    ngl_ptr(mpf_node(f,MPP_BACK),0,(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA);MP_REJECT(f);
    ngl_ptr(mpf_node(f,MPP_TAB_ICON),0,(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA);MP_REJECT(f);
    ngl_ptr(mpf_node(f,MPP_TAB_CAPTION),0,(uintptr_t)GetModuleHandleW(NULL)+BUTTON_VTABLE_RVA);MP_REJECT(f);
    ngl_ptr(mpf_node(f,MPP_BACK),0xF0,(uintptr_t)mpf_node(f,MPP_LEFT_ROW));MP_REJECT(f);
    ngl_ptr(mpf_node(f,MPP_TAB),0xE0,(uintptr_t)f->lobby.spare[0]);MP_REJECT(f);
    ngl_word(mpf_node(f,MPP_BACK),0x110,0);MP_REJECT(f);
    ngl_word(mpf_node(f,MPP_TAB),0x114,0x7FC00000u);MP_REJECT(f);
    ngl_word(mpf_node(f,MPP_TOP_ROW),0x104,4);MP_REJECT(f);
    ngl_word(mpf_node(f,MPP_OWNER),0x104,19);MP_REJECT(f);
    ngl_ptr(mpf_node(f,MPP_LEFT_ROW),0xF8,0);MP_REJECT(f);
    f->child[MPP_TAB][1]=f->child[MPP_TAB][0];MP_REJECT(f);
    f->child[MPP_BACK_OUTER][0]=f->child[MPP_BACK_OUTER][1];MP_REJECT(f);
    ngl_ptr(mpf_node(f,MPP_TAB_ROW),0xF8,(uintptr_t)f->child[MPP_TAB_ROW]+1u);MP_REJECT(f);
    ngl_fail_address=(uintptr_t)mpf_node(f,MPP_BACK)+0xF0u;MP_REJECT(f);
    ngl_fail_address=(uintptr_t)f->child[MPP_TAB];MP_REJECT(f);
    /* Real native identity proof is used, including modal and phase gates. */
    ngl_ptr(f->lobby.model,0x60,(uintptr_t)f->lobby.spare[0]);MP_REJECT(f);
    ngl_word(f->lobby.handler,8,2);MP_REJECT(f);
    ngl_hidden_modal(&f->lobby);ngl_word(f->lobby.spare[0],0xD8,0x40B0u);MP_REJECT(f);
    ZeroMemory(ngl_roots,sizeof(ngl_roots));MP_REJECT(f);
}
static void mpf_races(MpfFixture *f) {
    uint32_t changed=0x6008u;
    ngl_change((uintptr_t)mpf_node(f,MPP_BACK)+0xD8u,(uintptr_t)mpf_node(f,MPP_BACK)+0xD8u,&changed,4,1);MP_REJECT(f);
    uintptr_t pointer=(uintptr_t)mpf_node(f,MPP_TOP_ROW);
    ngl_change((uintptr_t)mpf_node(f,MPP_BACK)+0xF0u,(uintptr_t)mpf_node(f,MPP_BACK)+0xF0u,&pointer,8,1);MP_REJECT(f);
    pointer=(uintptr_t)f->lobby.spare[0];
    ngl_change((uintptr_t)f->lobby.model+0x60u,(uintptr_t)f->lobby.model+0x60u,&pointer,8,1);MP_REJECT(f);
    pointer=(uintptr_t)f->child[MPP_TOP];
    ngl_change((uintptr_t)mpf_node(f,MPP_TAB_ROW)+0xF8u,(uintptr_t)mpf_node(f,MPP_TAB_ROW)+0xF8u,&pointer,8,1);MP_REJECT(f);
    /* A list changing from measured closed to an unknown new state between
     * samples does not produce a stable document. Back remains independently
     * available once the new structural state is sampled consistently. */
    changed=0x4020u;
    ngl_change((uintptr_t)mpf_node(f,MPP_LIST_CONTAINER)+0xD8u,
        (uintptr_t)mpf_node(f,MPP_LIST_CONTAINER)+0xD8u,&changed,4,1);
    MapDocument rejected;memset(&rejected,0xCC,sizeof(rejected));
    CHECK(!mp_snapshot(&rejected));CHECK(ngl_zero(&rejected,sizeof(rejected)));
    ngl_stop_change();mpf_unknown(f,TRUE);
}
#ifndef MAP_CONTENT_SELFTEST_FIXTURE_ONLY
int main(void) {
    MpfFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mpf_init(f);mpf_positive(f);mpf_list_states(f);mpf_controls_reject(f);mpf_races(f);
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_content_selftest: %u checks PASS\n",ngl_checks);return 0;
}
#endif
