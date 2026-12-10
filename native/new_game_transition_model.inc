#ifndef EU5ACCESS_NEW_GAME_TRANSITION_MODEL
#define EU5ACCESS_NEW_GAME_TRANSITION_MODEL
/* Exact EXE C0DB...3683EF. Sources: new-game-country-route-contract,
 * new-game-country-select-live-types-rtti, new-game-route-country-select and
 * new-game-route-lobby-model (20261003). Ghidra/instructions establish the
 * native types and handler base offset; two bounded live samples establish
 * this graph after the requested frontend transition. This snapshot proves
 * subsystem identity only: phase is retained without interpretation. It is
 * not an active GUI, readiness, selected-country or campaign-success proof.
 * No GUI, options payload, private strings, native getters or hooks are read.
 */
typedef struct NgSessionIdentity {
    uintptr_t app,app_vtable,app_method80,app_method140,stage,stage_vtable;
    uintptr_t idler,idler_vtable,logic,logic_vtable,gfx,gfx_vtable;
    uintptr_t handler_raw,handler_raw_vtable,handler,handler_vtable,handler_secondary;
    uint32_t phase;
} NgSessionIdentity;

static BOOL ng_session_typed(uintptr_t object,unsigned rva,uintptr_t *vtable) {
    uintptr_t vt=0,base=(uintptr_t)GetModuleHandleW(NULL);
    if(!vtable || !ld_pointer(object) || !read_exact(object,&vt,8) ||
       vt!=base+rva || !ach_vt(object,rva)) return FALSE;
    *vtable=vt;return TRUE;
}
static BOOL ng_session_identity_sample(NgSessionIdentity *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);NgSessionIdentity s={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ld_pointer(base) || base>UINTPTR_MAX-0x8382498u ||
       !read_exact(base+0x8382498u,&s.app,8) || !ld_pointer(s.app) || s.app>UINTPTR_MAX-0xB0u ||
       !ng_session_typed(s.app,0x62914B0u,&s.app_vtable) ||
       !read_exact(s.app_vtable+0x80,&s.app_method80,8) || s.app_method80!=base+0x2C41FC0u ||
       !read_exact(s.app_vtable+0x140,&s.app_method140,8) || s.app_method140!=base+0x6D5810u ||
       !read_exact(s.app+0xA8,&s.stage,8) || !ng_session_typed(s.stage,0x6298CE8u,&s.stage_vtable) ||
       !read_exact(base+0x83823E0u,&s.idler,8) || !ld_pointer(s.idler) || s.idler>UINTPTR_MAX-0x18u ||
       !ng_session_typed(s.idler,0x62DBCF0u,&s.idler_vtable) ||
       !read_exact(s.idler+8,&s.logic,8) || !ng_session_typed(s.logic,0x669D440u,&s.logic_vtable) ||
       !read_exact(s.idler+0x10,&s.gfx,8) || !ld_pointer(s.gfx) || s.gfx>UINTPTR_MAX-0x78u ||
       !ng_session_typed(s.gfx,0x62DEFB8u,&s.gfx_vtable) ||
       !read_exact(s.gfx+0x70,&s.handler_raw,8) || !ld_pointer(s.handler_raw) ||
       !read_exact(s.handler_raw,&s.handler_raw_vtable,8)) return FALSE;
    if(s.handler_raw_vtable==base+0x62D21D8u) s.handler=s.handler_raw;
    else if(s.handler_raw_vtable==base+0x62EB0D0u && s.handler_raw>=0x10040u) s.handler=s.handler_raw-0x40u;
    else return FALSE;
    if(!ld_pointer(s.handler) || s.handler>UINTPTR_MAX-0x48u ||
       !ng_session_typed(s.handler,0x62D21D8u,&s.handler_vtable) ||
       !ng_session_typed(s.handler+0x40u,0x62EB0D0u,&s.handler_secondary) ||
       !read_exact(s.handler+8,&s.phase,4)) return FALSE;
    *out=s;return TRUE;
}
static BOOL ng_session_identity(NgSessionIdentity *out) {
    NgSessionIdentity before,after;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!ng_session_identity_sample(&before) || !ng_session_identity_sample(&after) ||
       memcmp(&before,&after,sizeof(before))) return FALSE;
    *out=before;return TRUE;
}
#endif
