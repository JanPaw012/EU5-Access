/* Synthetic public widget storage only; no game, hooks, NVDA or installation. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
static uintptr_t mutation_address,watched_private;
static SIZE_T mutation_size;static unsigned mutation_after,mutation_reads,private_reads;
static unsigned char mutation_value[16];
static BOOL fixture_read(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;
    if(watched_private && at<watched_private+16u && at+size>watched_private)++private_reads;
    BOOL ok=ReadProcessMemory(process,address,out,size,got);
    if(ok && at==mutation_address && size==mutation_size && ++mutation_reads==mutation_after)
        memcpy((void *)mutation_address,mutation_value,mutation_size);
    return ok;
}
#define ReadProcessMemory fixture_read
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#include <stdlib.h>
#include "pdx_string_fixture.inc"
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static unsigned char nodes[8][0xA20];static uintptr_t lists[8][8];
static uintptr_t address(unsigned n){return (uintptr_t)nodes[n];}
static void pointer(unsigned n,unsigned offset,uintptr_t value){memcpy(nodes[n]+offset,&value,8);}
static void number(unsigned n,unsigned offset,uint32_t value){memcpy(nodes[n]+offset,&value,4);}
static void initialize(void) {
    memset(nodes,0,sizeof(nodes));memset(lists,0,sizeof(lists));
    mutation_address=0;mutation_reads=0;private_reads=0;watched_private=address(4)+0x3C8;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    for(unsigned i=0;i<8u;++i){pointer(i,0,base+UBER_WIDGET_VTABLE_RVA);pointer(i,0xE0,address(7));pointer(i,0xF8,(uintptr_t)lists[i]);}
    strcpy((char *)nodes[0]+0x198,"mainmenu_panel");
    pointer(1,0,base+BUTTON_VTABLE_RVA);pointer(1,0xF0,address(0));
    strcpy((char *)nodes[1]+0x198,"settings_button");
    pointer(2,0,base+TEXT_VTABLE_RVA);pointer(2,0xF0,address(1));
    pointer(1,0x908,address(2));lists[0][0]=address(1);number(0,0x104,1);
    lists[1][0]=address(2);number(1,0x104,1);fixture_pdx(nodes[2]+0x3C8,"Settings");
    pointer(3,0,base+BUTTON_VTABLE_RVA);pointer(3,0xF0,address(1));
    strcpy((char *)nodes[3]+0x198,"back_button");
    pointer(4,0,base+TEXT_VTABLE_RVA);pointer(4,0xF0,address(1));
    fixture_pdx(nodes[4]+0x3C8,"Private sentinel");
}
static BOOL zero_label(const WCHAR label[64]){for(unsigned i=0;i<64u;++i)if(label[i])return FALSE;return TRUE;}
static void reject(PublicCaptionBinding *binding,WCHAR label[64]) {
    for(unsigned i=0;i<64u;++i)label[i]=L'X';
    CHECK(public_caption_read(binding,label)!=PBC_OK && zero_label(label));
}
static void mutate(uintptr_t at,SIZE_T size,unsigned after,const void *value) {
    CHECK(size<=sizeof(mutation_value));mutation_address=at;mutation_size=size;
    mutation_after=after;mutation_reads=0;memcpy(mutation_value,value,size);
}
int main(void) {
    PublicCaptionBinding binding,other;WCHAR label[64];uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    initialize();CHECK(public_caption_bind(address(1),address(0),&binding,label)==PBC_OK);
    CHECK(!wcscmp(label,L"Settings") && binding.text==address(2) && binding.depth==3u && !private_reads);
    fixture_pdx(nodes[2]+0x3C8,"Zażółć");CHECK(public_caption_read(&binding,label)==PBC_OK && !wcscmp(label,L"Zażółć"));
    fixture_pdx_heap(nodes[2]+0x3C8,"Other localized label");
    CHECK(public_caption_read(&binding,label)==PBC_OK && !wcscmp(label,L"Other localized label"));
    char maximum[65];memset(maximum,'A',63);maximum[63]=0;fixture_pdx_heap(nodes[2]+0x3C8,maximum);
    CHECK(public_caption_read(&binding,label)==PBC_OK && wcslen(label)==63u);
    maximum[63]='A';maximum[64]=0;fixture_pdx_heap(nodes[2]+0x3C8,maximum);reject(&binding,label);
    fixture_pdx(nodes[2]+0x3C8,"\xFF");reject(&binding,label);
    fixture_pdx(nodes[2]+0x3C8,"   ");reject(&binding,label);
    fixture_pdx(nodes[2]+0x3C8,"bad\ntext");reject(&binding,label);
    fixture_pdx(nodes[2]+0x3C8,"Back");nodes[2][0x3D7]=15;reject(&binding,label);
    fixture_pdx_heap(nodes[2]+0x3C8,"Back");number(2,0x3D4,0x80000004u);reject(&binding,label);
    fixture_pdx(nodes[2]+0x3C8,"Back");
    pointer(1,0x908,0);reject(&binding,label);pointer(1,0x908,address(2));
    pointer(2,0,base+BUTTON_VTABLE_RVA);reject(&binding,label);pointer(2,0,base+TEXT_VTABLE_RVA);
    pointer(1,0,base+TEXT_VTABLE_RVA);reject(&binding,label);pointer(1,0,base+BUTTON_VTABLE_RVA);
    pointer(2,0xF0,address(3));reject(&binding,label);pointer(2,0xF0,address(1));
    pointer(2,0xE0,address(6));reject(&binding,label);pointer(2,0xE0,address(7));
    pointer(0,0xE0,address(6));reject(&binding,label);pointer(0,0xE0,address(7));
    lists[1][1]=address(2);number(1,0x104,2);reject(&binding,label);number(1,0x104,1);
    /* Extra text and nested button do not become the dedicated caption, nor
     * cause their payloads to be read. Order of outer children is irrelevant. */
    lists[1][0]=address(3);lists[1][1]=address(4);lists[1][2]=address(2);number(1,0x104,3);
    CHECK(public_caption_read(&binding,label)==PBC_OK && !wcscmp(label,L"Back") && !private_reads);
    CHECK(!menu_caption_shape(address(1),address(2)) && !credits_caption_shape(address(1),address(3),address(2)));
    lists[1][0]=address(3);lists[1][1]=address(2);number(1,0x104,2);
    CHECK(credits_caption_shape(address(1),address(3),address(2)));
    lists[1][0]=address(2);lists[1][1]=address(3);
    CHECK(credits_caption_shape(address(1),address(3),address(2)));
    pointer(3,0x908,address(4));CHECK(!credits_caption_shape(address(1),address(3),address(2)));pointer(3,0x908,0);
    CHECK(public_caption_bind(address(3),address(0),&other,label)==PBC_POINTER && zero_label(label));
    Found found={0};inspect_object(address(4),base+TEXT_VTABLE_RVA,&found,
        base+BUTTON_VTABLE_RVA,base+TEXT_VTABLE_RVA,base+WINDOW_VTABLE_RVA,base+WIDGET_VTABLE_RVA);
    CHECK(!private_reads && !found.textbox_candidate_count);
    uintptr_t changed=address(4);mutate(address(1)+0x908,8,1,&changed);reject(&binding,label);
    initialize();CHECK(public_caption_bind(address(1),address(0),&binding,label)==PBC_OK);
    unsigned char changed_text[16]={0};fixture_pdx(changed_text,"Modified");
    mutate(address(2)+0x3C8,16,1,changed_text);reject(&binding,label);
    initialize();CHECK(public_caption_bind(address(1),address(0),&binding,label)==PBC_OK);
    changed=address(6);mutate(address(0)+0xE0,8,1,&changed);reject(&binding,label);
    /* Queued Back retains actual text and every binding link. The native
     * state gates remain in menu_action_state; this checks its predicate. */
    initialize();CHECK(public_caption_bind(address(1),address(0),&binding,label)==PBC_OK);
    static ActivationRequest request;CreditsTarget target={0};
    target.view=address(0);target.button=address(1);target.inner=address(3);target.caption=binding;
    wcscpy(target.label,L"Return to menu");request.credits_view=target.view;
    request.tester.ok_button=target.button;request.credits_inner=target.inner;request.credits_caption=binding;
    wcscpy(request.label,target.label);CHECK(credits_request_matches(&request,&target));
    wcscpy(target.label,L"Changed");CHECK(!credits_request_matches(&request,&target));wcscpy(target.label,request.label);
    ++target.caption.text;CHECK(!credits_request_matches(&request,&target));target.caption=binding;
    ++target.caption.context;CHECK(!credits_request_matches(&request,&target));target.caption=binding;
    ++target.inner;CHECK(!credits_request_matches(&request,&target));--target.inner;
    fixture_pdx(nodes[1]+0x198,"");CHECK(menu_anonymous_name(address(1)));
    char *aligned=VirtualAlloc(NULL,4096u,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    CHECK(aligned && !((uintptr_t)aligned&255u));strcpy(aligned,"Named");
    fixture_pdx_heap(nodes[1]+0x198,aligned);CHECK(!menu_anonymous_name(address(1)));
    CHECK(VirtualFree(aligned,0,MEM_RELEASE));
    printf("PUBLIC_CAPTION_SELFTEST_OK checks=%u private_payload_reads=%u\n",checks,private_reads);return 0;
}
