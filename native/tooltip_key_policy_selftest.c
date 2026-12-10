/* Pure fixture: no EU5, hook, injected input, native calls or NVDA. */
#include "tooltip_key_policy.h"
#include <stdio.h>
#include <stdlib.h>

static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} } while(0)
static void test_gate(void) {
    TtKeyGate gate={1,1,TT_KEY_BINDINGS_FREE,100,7,8,9};
    TtKeyModifiers modifiers={1,0,0,0,0};
    CHECK(tt_key_allowed(&gate,8,1,100,7,0,&modifiers));
    CHECK(tt_key_allowed(&gate,8,1,399,7,0,&modifiers));
    CHECK(!tt_key_allowed(&gate,8,1,400,7,0,&modifiers));
    CHECK(!tt_key_allowed(&gate,8,0,100,7,0,&modifiers));
    CHECK(!tt_key_allowed(&gate,88,1,100,7,0,&modifiers));
    CHECK(!tt_key_allowed(&gate,8,1,100,8,0,&modifiers));
    CHECK(!tt_key_allowed(&gate,8,1,100,7,1,&modifiers));
    gate.ready=0;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));gate.ready=1;
    gate.source_ready=0;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));gate.source_ready=1;
    gate.source_cookie=0;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));gate.source_cookie=9;
    gate.bindings=TT_KEY_BINDINGS_UNKNOWN;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));
    gate.bindings=TT_KEY_BINDINGS_CONFLICT;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));
    gate.bindings=TT_KEY_BINDINGS_FREE;
    modifiers.left_alt=0;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));modifiers.left_alt=1;
    modifiers.right_alt=1;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));modifiers.right_alt=0;
    modifiers.control=1;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));modifiers.control=0;
    modifiers.shift=1;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));modifiers.shift=0;
    modifiers.reserved=1;CHECK(!tt_key_allowed(&gate,8,1,100,7,0,&modifiers));modifiers.reserved=0;
    gate.tick=UINT32_MAX-100u;
    CHECK(tt_key_allowed(&gate,8,1,10,7,0,&modifiers));
    CHECK(!tt_key_allowed(&gate,8,1,199,7,0,&modifiers));
    CHECK(!tt_key_allowed(NULL,8,1,10,7,0,&modifiers));
    CHECK(!tt_key_allowed(&gate,8,1,10,7,0,NULL));
}
static void test_ownership(void) {
    TtKeyState state={0};
    tt_key_seed(&state,0);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,0,0,1)==TT_KEY_REQUEST);
    CHECK(state.held && state.owned);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,0,0,1)==TT_KEY_CONSUME);
    /* Focus, pause, readiness and modifier changes cannot orphan its up. */
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,0,0,0)==TT_KEY_CONSUME);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,0,1,1,0)==TT_KEY_PASS);
    CHECK(state.held && state.owned);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,0,1,1)==TT_KEY_PASS);
    CHECK(state.held && state.owned);
    CHECK(tt_key_event(&state,0x12,0,1,0,1)==TT_KEY_PASS); /* Alt up */
    CHECK(state.held && state.owned);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,0,1,0,0)==TT_KEY_CONSUME);
    CHECK(!state.held && !state.owned);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,0,1,0,1)==TT_KEY_PASS);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,0,0,0)==TT_KEY_PASS);
    CHECK(state.held && !state.owned);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,0,0,1)==TT_KEY_PASS);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,0,1,0,1)==TT_KEY_PASS);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,0,1,1)==TT_KEY_PASS);
    CHECK(!state.held && !state.owned);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,1,0,1)==TT_KEY_PASS);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,0,0,0,1)==TT_KEY_PASS);
    tt_key_seed(&state,1);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,0,0,1)==TT_KEY_PASS);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,0,1,0,1)==TT_KEY_PASS);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,1,0,0,1)==TT_KEY_REQUEST);
    /* Every unrelated key is passed, irrespective of an owned T. */
    for(unsigned key=0;key<256;++key) if(key!=TT_KEY_VK_T) {
        CHECK(tt_key_event(&state,key,1,0,0,1)==TT_KEY_PASS);
        CHECK(tt_key_event(&state,key,0,1,0,1)==TT_KEY_PASS);
    }
    CHECK(state.held && state.owned);
    CHECK(tt_key_event(&state,TT_KEY_VK_T,0,1,0,0)==TT_KEY_CONSUME);
    CHECK(tt_key_event(NULL,TT_KEY_VK_T,1,0,0,1)==TT_KEY_PASS);
}
int main(void) {
    test_gate();test_ownership();
    printf("Tooltip key policy: %u PASS (pure fixture).\n",checks);return 0;
}
