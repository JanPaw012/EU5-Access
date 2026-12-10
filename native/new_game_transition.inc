/* Forward outcomes are read independently of the removed frontend graph.
 * This file never calls game methods or infers campaign readiness from phase.
 */
#include "new_game_transition_model.inc"
#include "new_game_transition_lobby.inc"
static BOOL ng_any_recognized(const Menu *menu) {
    NgLobbyProof proof;(void)menu;
    return ng_lobby_ready(&proof);
}
static BOOL ng_frontend_identity(void) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),first[3]={0},second[3]={0};
    for(unsigned sample=0;sample<2;++sample) {
        uintptr_t *s=sample?second:first;
        if(!read_exact(base+0x8382498u,&s[0],8) || !ach_vt(s[0],0x62914B0u) ||
           !read_exact(base+0x83823E0u,&s[1],8) || !ach_vt(s[1],0x62BD958u) ||
           !read_exact(s[1]+8,&s[2],8) || !ach_vt(s[2],0x62BD220u)) return FALSE;
    }
    return !memcmp(first,second,sizeof(first));
}
static BOOL ng_session_prepared(const Menu *menu) {
    NgSessionIdentity current;(void)menu;
    return ng_session_identity(&current);
}
