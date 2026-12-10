/* Fresh control identities are independent of the destination panel state.
 * Uses the recorded real topology/typed proof from the content fixture.
 * No EU5, callbacks, setters, input hooks, speech or writes to another process. */
#define MAP_CONTENT_SELFTEST_FIXTURE_ONLY
#include "map_content_selftest.c"
static void mpa_request(ActivationRequest *r,const MapDocument *doc,unsigned kind) {
    ZeroMemory(r,sizeof(*r));const MapLayout *l=&doc->layout;const NgLobbyProof *p=&l->proof;
    r->map_kind=kind;r->map_owner=p->owner;r->map_model=p->model;r->map_handler=p->session.handler;
    r->map_layer=p->layer;r->map_root=p->root;r->map_context=p->context;
    r->map_back=l->back;r->map_tab=l->tab;r->map_list=l->list;r->map_list_visible=doc->list_visible;
    r->map_game_lobby=doc->vars.model;
}
int main(void) {
    MpfFixture *fixture=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*fixture));CHECK(fixture!=NULL);
    mpf_init(fixture);MapDocument before={0},after={0};ActivationRequest request={0};
    CHECK(mp_snapshot(&before));CHECK(mp_controls_current(&before.layout));
    mpa_request(&request,&before,MP_BACK);CHECK(mp_request_matches(&request,&before));
    /* Unknown/broken destination cannot turn a different element into Back
     * or LIST. Their own model, event and active path remain required. */
    ngl_word(mpf_node(fixture,MPP_LIST_CONTAINER),0xD8,0x4020u);
    CHECK(mp_snapshot(&after) && !after.list_known);CHECK(!mp_document_current(&before));
    CHECK(mp_controls_current(&before.layout));CHECK(mp_request_matches(&request,&after));
    ngl_ptr(mpf_node(fixture,MPP_LIST_CONTENT),0xF0,(uintptr_t)fixture->lobby.owner);
    CHECK(mp_snapshot(&after) && !after.list_known && !after.layout.list);
    CHECK(mp_controls_current(&before.layout));CHECK(mp_request_matches(&request,&after));
    request.map_kind=MP_LIST;request.map_game_lobby=before.vars.model;CHECK(!mp_request_matches(&request,&after));
    mpf_init(fixture);CHECK(mp_snapshot(&after));mpa_request(&request,&after,MP_LIST);
    CHECK(mp_request_matches(&request,&after));after.list_visible=TRUE;CHECK(mp_request_matches(&request,&after));
    after=before;after.layout.list+=8;CHECK(!mp_request_matches(&request,&after));
    after=before;CHECK(mp_list_open_request_valid(&after));after.list_visible=TRUE;CHECK(!mp_list_open_request_valid(&after));
    after=before;after.list_known=FALSE;CHECK(!mp_list_open_request_valid(&after));
    after=before;after.vars.selected=TRUE;CHECK(!mp_list_open_request_valid(&after));
    after=before;after.vars.model+=8;CHECK(!mp_request_matches(&request,&after));
    request.map_kind=MP_INFO;CHECK(!mp_request_matches(&request,&after));
    const unsigned members[]={0,1,2,3,4,5,6,7};
    for(unsigned i=0;i<sizeof(members)/sizeof(members[0]);++i) {
        after=before;mpa_request(&request,&before,MP_BACK);
        if(i==0) ++after.layout.proof.owner;
        if(i==1) ++after.layout.proof.model;
        if(i==2) ++after.layout.proof.session.handler;
        if(i==3) ++after.layout.proof.layer;
        if(i==4) ++after.layout.proof.root;
        if(i==5) ++after.layout.proof.context;
        if(i==6) ++after.layout.back;
        if(i==7) ++after.layout.tab;
        CHECK(!mp_request_matches(&request,&after));
    }
    ngl_word(mpf_node(fixture,MPP_BACK),0xD8,0x6008u);CHECK(!mp_controls_current(&before.layout));
    mpf_init(fixture);ngl_ptr(mpf_node(fixture,MPP_TAB),0xE0,(uintptr_t)fixture->lobby.spare[0]);
    CHECK(!mp_controls_current(&before.layout));
    CHECK(!mp_controls_current(NULL));
    SecureZeroMemory(&request,sizeof(request));SecureZeroMemory(&before,sizeof(before));SecureZeroMemory(&after,sizeof(after));
    SecureZeroMemory(fixture,sizeof(*fixture));HeapFree(GetProcessHeap(),0,fixture);
    printf("map_activation_selftest: %u checks PASS\n",ngl_checks);return 0;
}
