/* Real bounded map/Vars readers over owned memory. No native calls or game.
 * Exercises dictionary collisions, public-key isolation, races and the
 * independent GUI/public-state agreement needed to activate LIST. */
#define MAP_CONTENT_SELFTEST_FIXTURE_ONLY
#include "map_content_selftest.c"
static void mpv_entry(MpfFixture *f,unsigned index,unsigned distance,const char *key,const char *value) {
    unsigned char *at=f->vars_entries[index];at[4]=(unsigned char)distance;
    if(f->game_lobby[0x528]<distance) f->game_lobby[0x528]=(unsigned char)distance;
    fixture_pdx(at+8,key);fixture_pdx(at+24,value);
}
static void mpv_open(MpfFixture *f) {
    static const uint32_t flags[7]={0x6020u,0x4020u,0x4020u,0x4000u,0x4020u,0x4020u,0x4020u};
    mpv_entry(f,7u,1u,"tab","country_list");ngl_word(f->game_lobby,0x520,1);
    for(unsigned i=0;i<7u;++i) ngl_word(mpf_node(f,MPP_RIGHT_PANEL+i),0xD8,flags[i]);
}
static void mpv_reject(MpfFixture *f) {
    MpVarsState state;MapDocument doc;NgLobbyProof proof;
    CHECK(ng_lobby_ready(&proof));memset(&state,0xCC,sizeof(state));
    CHECK(!mp_vars_sample(&proof,&state));CHECK(ngl_zero(&state,sizeof(state)));
    CHECK(mp_snapshot(&doc) && !doc.list_known && !doc.vars.known);
    mpf_init(f);
}
int main(void) {
    MpfFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    MapDocument closed,open,doc;NgLobbyProof proof;MpVarsState state;
    mpf_init(f);CHECK(mp_vars_tab_hash()==0xCACD6FE7u);
    CHECK(mp_snapshot(&closed) && closed.list_known && !closed.list_visible && closed.vars.known && !closed.vars.selected);
    mpv_open(f);CHECK(mp_snapshot(&open) && open.list_known && open.list_visible && open.vars.selected);
    CHECK(open.vars.model==(uintptr_t)f->game_lobby && open.vars.record==(uintptr_t)f->lobby.record+64u);
    CHECK(!mp_document_current(&closed));CHECK(mp_document_current(&open));
    /* Reverse the same objects, not only a recreated topology. */
    f->vars_entries[7][4]=0;ngl_word(f->game_lobby,0x520,0);ngl_word(f->game_lobby,0x508,1);
    for(unsigned i=0;i<7u;++i) ngl_word(mpf_node(f,MPP_RIGHT_PANEL+i),0xD8,mpf_flags[MPP_RIGHT_PANEL+i]);
    CHECK(mp_snapshot(&doc) && doc.list_known && !doc.list_visible && !doc.vars.selected);
    CHECK(!mp_document_current(&open));
    mpf_init(f);mpv_open(f);f->vars_entries[7][4]=0;
    CHECK(mp_snapshot(&doc) && !doc.list_known && doc.vars.known && !doc.vars.selected);
    mpf_init(f);mpv_entry(f,7u,1u,"tab","country_list");ngl_word(f->game_lobby,0x520,1);
    CHECK(mp_snapshot(&doc) && !doc.list_known && doc.vars.selected);
    /* A collision must not read the unrelated value, even its tag. */
    mpf_init(f);mpv_entry(f,7u,1u,"abc","private");ngl_word(f->game_lobby,0x520,1);
    ngl_fail_address=(uintptr_t)f->vars_entries[7]+39u;
    CHECK(mp_snapshot(&doc) && doc.vars.known && !doc.vars.selected && doc.list_known);
    ngl_fail_address=0;f->game_lobby[0x528]=1;mpv_entry(f,8u,2u,"tab","country_list");
    ngl_word(f->game_lobby,0x520,2);
    CHECK(ng_lobby_ready(&proof) && mp_vars_sample(&proof,&state) && state.selected);
    /* A value of another length needs no payload read. */
    fixture_pdx(f->vars_entries[8]+24,"other");ngl_fail_address=(uintptr_t)f->vars_entries[8]+24u;
    CHECK(mp_vars_sample(&proof,&state) && state.known && !state.selected);
    ngl_fail_address=0;
    mpf_init(f);mpf_game_type=1297u;mpv_reject(f);
    ngl_ptr(f->game_lobby,0,ngl_fixture_base+0x63195A0u);mpv_reject(f);
    f->lobby.record[64+0x30]=0;mpv_reject(f);
    f->lobby.record[64+0x3C]=0;mpv_reject(f);
    ngl_word(f->game_lobby,0x524,6);mpv_reject(f);
    ngl_word(f->game_lobby,0x524,8191);mpv_reject(f);
    ngl_word(f->game_lobby,0x520,9);mpv_reject(f);
    ngl_ptr(f->game_lobby,0x518,UINTPTR_MAX-16u);mpv_reject(f);
    f->game_lobby[0x528]=255;mpv_reject(f);
    f->vars_entries[7][4]=255;mpv_reject(f);
    mpv_entry(f,7u,1u,"tab","country_list");f->vars_entries[7][39]=127;mpv_reject(f);
    mpv_entry(f,7u,1u,"tab","country_list");f->vars_entries[7][36]='x';mpv_reject(f);
    ngl_fail_address=(uintptr_t)f->game_lobby+0x508u;mpv_reject(f);
    /* A generation change between samples cannot produce a current doc. */
    uint32_t changed=1;
    ngl_change((uintptr_t)f->game_lobby+0x508u,(uintptr_t)f->game_lobby+0x508u,&changed,4,1);
    CHECK(!mp_snapshot(&doc));ngl_stop_change();
    CHECK(!mp_vars_sample(NULL,&state) && ngl_zero(&state,sizeof(state)));
    CHECK(!mp_vars_sample(&proof,NULL));
    SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    printf("map_vars_selftest: %u checks PASS\n",ngl_checks);return 0;
}
