/* Production routing and actual bounded tool-dialog reader on a synthetic
 * graph. Only the native menu-surface reader is replaced. No EU5, callbacks,
 * NVDA, keyboard hooks, input injection or worker execution. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
struct Menu;
static BOOL fixture_menu_surface(const struct Menu *,uintptr_t *,uintptr_t *,uintptr_t *);
#define EU5ACCESS_READONLY_RESEARCH
#define EU5ACCESS_MENU_ENTRY_SURFACE fixture_menu_surface
#include "eu5access_inprocess.c"
#undef EU5ACCESS_MENU_ENTRY_SURFACE

static unsigned checks,surface_calls;
static BOOL surface_ready,attach_during_surface;
#define CHECK(x) do { ++checks; if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} } while(0)
typedef struct RouteFixture {
    _Alignas(8) unsigned char object[6][0x240];
    uintptr_t children[6][2];
    Menu menu;
} RouteFixture;
static RouteFixture fixture;
static void fixture_ptr(unsigned n,unsigned offset,uintptr_t value) {
    memcpy(fixture.object[n]+offset,&value,sizeof(value));
}
static void fixture_count(unsigned n,uint32_t count) {
    memcpy(fixture.object[n]+0x104u,&count,sizeof(count));
}
static void fixture_init(void) {
    ZeroMemory(&fixture,sizeof(fixture));surface_calls=0;
    surface_ready=FALSE;attach_during_surface=FALSE;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    for(unsigned n=0;n<6;++n) {
        fixture_ptr(n,0,base+(n==5?WINDOW_VTABLE_RVA:WIDGET_VTABLE_RVA));
        fixture_ptr(n,0xF8u,(uintptr_t)fixture.children[n]);
    }
    strcpy((char *)fixture.object[0]+0x198u,"_root_");
    strcpy((char *)fixture.object[1]+0x198u,"_root_");
    for(unsigned n=2;n<5;++n) {
        unsigned root=n==3?1:0;
        fixture_ptr(n,0xF0u,(uintptr_t)fixture.object[root]);
        strcpy((char *)fixture.object[n]+0x198u,"_tools_dialog_");
    }
    fixture_ptr(5,0xF0u,(uintptr_t)fixture.object[2]);
    fixture.children[0][0]=(uintptr_t)fixture.object[2];
    fixture.children[1][0]=(uintptr_t)fixture.object[3];
    fixture.children[2][0]=(uintptr_t)fixture.object[5];
    fixture_count(0,1);fixture_count(1,1);
    for(unsigned n=0;n<2;++n) {
        CHECK(read_candidate((uintptr_t)fixture.object[n+2],base+WIDGET_VTABLE_RVA,
                             &fixture.menu.found.tool_dialogs[n]));
    }
    fixture.menu.found.tool_dialog_count=2;
    CHECK(tool_dialogs_empty(&fixture.menu.found));
}
static BOOL fixture_menu_surface(const struct Menu *menu,uintptr_t *context,
                                 uintptr_t *root,uintptr_t *special) {
    ++surface_calls;
    CHECK(menu==&fixture.menu);
    CHECK(tool_dialogs_empty(&menu->found)); /* First route sample preceded us. */
    if(attach_during_surface)fixture_count(2,1);
    /* Like native_surface, keep an independent tool sample. A dialog can
     * attach between the first decision and this second freshness check. */
    if(!tool_dialogs_empty(&menu->found) || !surface_ready)return FALSE;
    *context=11;*root=12;*special=13;return TRUE;
}
static MenuEntryRoute fixture_route(void) {
    uintptr_t context=77,root=78,special=79;
    MenuEntryRoute result=menu_entry_route(&fixture.menu,&context,&root,&special);
    if(result==MENU_ENTRY_READY)CHECK(context==11 && root==12 && special==13);
    else CHECK(!context && !root && !special);
    return result;
}
int main(void) {
    fixture_init();surface_ready=TRUE;
    CHECK(fixture_route()==MENU_ENTRY_READY && surface_calls==1);
    /* Menu has already been accepted, then one root gains a late window.
     * A false menu surface must not mask the need to rediscover dialogs. */
    fixture_count(2,1);surface_ready=FALSE;
    CHECK(fixture_route()==MENU_ENTRY_REDISCOVER && surface_calls==1);
    CHECK(fixture_route()==MENU_ENTRY_REDISCOVER && surface_calls==1);
    fixture_count(2,0);
    CHECK(fixture_route()==MENU_ENTRY_BLOCKED && surface_calls==2);
    surface_ready=TRUE;
    CHECK(fixture_route()==MENU_ENTRY_READY && surface_calls==3);

    fixture_init();surface_ready=FALSE;
    fixture_count(3,1); /* Late window under the other cached root. */
    CHECK(fixture_route()==MENU_ENTRY_REDISCOVER && !surface_calls);
    fixture_init();surface_ready=TRUE;
    fixture.children[0][1]=(uintptr_t)fixture.object[4];fixture_count(0,2);
    CHECK(fixture_route()==MENU_ENTRY_REDISCOVER && !surface_calls); /* Unknown sibling. */
    fixture_init();fixture_ptr(2,0xF0u,(uintptr_t)fixture.object[1]);
    CHECK(fixture_route()==MENU_ENTRY_REDISCOVER && !surface_calls); /* Broken cached link. */
    fixture_init();fixture_ptr(2,0xF8u,1);fixture_count(2,1);
    CHECK(fixture_route()==MENU_ENTRY_REDISCOVER && !surface_calls); /* Unreadable children. */
    fixture_init();fixture.menu.found.tool_dialog_count=0;
    CHECK(fixture_route()==MENU_ENTRY_REDISCOVER && !surface_calls); /* No trusted roots. */
    fixture_init();fixture_ptr(2,0,(uintptr_t)GetModuleHandleW(NULL)+UBER_WIDGET_VTABLE_RVA);
    CHECK(fixture_route()==MENU_ENTRY_REDISCOVER && !surface_calls); /* Replaced type. */

    fixture_init();surface_ready=TRUE;attach_during_surface=TRUE;
    CHECK(fixture_route()==MENU_ENTRY_BLOCKED && surface_calls==1);
    CHECK(fixture_route()==MENU_ENTRY_REDISCOVER && surface_calls==1);
    fixture_count(2,0);attach_during_surface=FALSE;
    CHECK(fixture_route()==MENU_ENTRY_READY && surface_calls==2);
    /* Routing leaves the cached root identities unchanged. */
    CHECK(fixture.menu.found.tool_dialog_count==2);
    CHECK(fixture.menu.found.tool_dialogs[0].address==(uintptr_t)fixture.object[2]);
    printf("MENU_ENTRY_ROUTE %u checks PASS; no EU5, native calls, worker or input\n",checks);
    return 0;
}
