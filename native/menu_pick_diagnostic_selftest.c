/* Pure metadata/formatter fixture. No window, EU5, RPM, speech or native call. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "menu_pick_diagnostic.inc"
static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;fprintf(stderr,"FAIL line=%u: %s\n",(unsigned)__LINE__,#x);}}while(0)
int main(void) {
    MenuPickDiagnostic d={0},zero={0};wchar_t text[MENU_PICK_DIAGNOSTIC_REASON_CAPACITY];
    uint32_t bits[8]={0u,0x80000000u,0x7FC00001u,0x7F800000u,0x3F000000u,0x3F800000u,0xBF800000u,0x00800000u};
    float screen[4],point[2],local[2];
    memcpy(screen,bits,16u);memcpy(point,bits+4u,8u);memcpy(local,bits+6u,8u);
    text[0]=L'x';CHECK(!menu_pick_diagnostic_format(&d,text,512u) && !text[0]);
    menu_pick_diagnostic_begin(&d,0,1u,2u,screen,point,local);
    menu_pick_diagnostic_complete(&d,3u);CHECK(!memcmp(&d,&zero,sizeof(d)));
    menu_pick_diagnostic_begin(&d,1,UINTPTR_MAX,UINTPTR_MAX,screen,point,local);
    CHECK(d.state==1u && d.target==UINTPTR_MAX && d.root==UINTPTR_MAX);
    CHECK(!memcmp(d.screen,bits,16u) && !memcmp(d.point,bits+4u,8u) && !memcmp(d.local,bits+6u,8u));
    CHECK(!menu_pick_diagnostic_format(&d,text,512u) && !text[0]); /* Fault/no return cannot publish. */
    memset(screen,0,sizeof(screen));memset(point,0,sizeof(point));memset(local,0,sizeof(local));
    CHECK(!memcmp(d.screen,bits,16u) && !memcmp(d.point,bits+4u,8u)); /* Copied input,not borrowed. */
    menu_pick_diagnostic_complete(&d,0u);CHECK(d.state==2u && !d.result);
    unsigned length=menu_pick_diagnostic_format(&d,text,512u);
    CHECK(length && wcslen(text)==length && wcsstr(text,L" pick_hit=0 ")!=NULL);
    CHECK(wcsstr(text,L" pick_screen=00000000,80000000,7FC00001,7F800000 ")!=NULL);
    CHECK(wcsstr(text,L" pick_point=3F000000,3F800000 pick_local=BF800000,00800000")!=NULL);
    menu_pick_diagnostic_complete(&d,4u);CHECK(!d.result); /* First returned result remains. */
    for(unsigned i=0;i<4u;++i)d.screen[i]=UINT32_MAX;
    for(unsigned i=0;i<2u;++i)d.point[i]=d.local[i]=UINT32_MAX;
    d.result=UINTPTR_MAX;length=menu_pick_diagnostic_format(&d,text,512u);
    CHECK(length==MENU_PICK_DIAGNOSTIC_SUFFIX_MAX && wcslen(text)==length);
    wchar_t short_text[MENU_PICK_DIAGNOSTIC_SUFFIX_MAX+2u];
    for(unsigned i=0;i<MENU_PICK_DIAGNOSTIC_SUFFIX_MAX+2u;++i)short_text[i]=(wchar_t)0x1234;
    CHECK(!menu_pick_diagnostic_format(&d,short_text,1u) && !short_text[0] && short_text[1]==(wchar_t)0x1234);
    CHECK(!menu_pick_diagnostic_format(&d,short_text,length) && !short_text[0] && short_text[length]==(wchar_t)0x1234);
    CHECK(menu_pick_diagnostic_format(&d,short_text,length+1u)==length && !short_text[length] && short_text[length+1u]==(wchar_t)0x1234);
    /* Actual activation prefix/suffix field widths: reason177+diagnostic199;
     * valid UTC5-digit year, uint32x10, token20, pointer16 and signed int11.
     * The complete line,includingCRLF,has641 WCHAR; NUL makes642<768. */
    CHECK(177u+length+1u<=MENU_PICK_DIAGNOSTIC_REASON_CAPACITY);
    CHECK(177u+length+265u+1u<768u);
    menu_pick_diagnostic_begin(&d,0,0u,0u,screen,point,local);CHECK(!memcmp(&d,&zero,sizeof(d)));
    text[0]=L'x';CHECK(!menu_pick_diagnostic_format(&d,text,512u) && !text[0]);
    menu_pick_diagnostic_begin(&d,1,1u,2u,NULL,point,local);CHECK(!memcmp(&d,&zero,sizeof(d)));
    CHECK(!menu_pick_diagnostic_format(NULL,text,512u) && !text[0]);
    CHECK(!menu_pick_diagnostic_format(&d,NULL,0u));
    printf("menu_pick_diagnostic checks=%u failures=%u\n",checks,failures);return failures?1:0;
}
