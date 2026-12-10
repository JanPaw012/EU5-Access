/* Exercise allocation/ownership and focus/data failure paths without touching
 * the user's real clipboard. OS movable memory remains real; clipboard is fake. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
static unsigned checks,allocated,freed,opened,closed,emptied,guard_calls;
static BOOL fail_alloc,fail_open,fail_set,fail_get,fail_close;
static unsigned fail_guard;
static HGLOBAL content;
#define CHECK(x) do { ++checks; if(!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static HGLOBAL fake_alloc(UINT flags,SIZE_T bytes) { if(fail_alloc) return NULL; ++allocated; return GlobalAlloc(flags,bytes); }
static HGLOBAL fake_free(HGLOBAL memory) { ++freed; return GlobalFree(memory); }
static BOOL fake_open(HWND owner) { CHECK(owner!=NULL); if(fail_open) return FALSE; ++opened; return TRUE; }
static BOOL fake_close(void) { ++closed; return !fail_close; }
static BOOL fake_empty(void) { ++emptied; if(content) { fake_free(content); content=NULL; } return TRUE; }
static HANDLE fake_set(UINT format,HANDLE memory) { CHECK(format==CF_UNICODETEXT); if(fail_set) return NULL; content=memory; return memory; }
static HANDLE fake_get(UINT format) { CHECK(format==CF_UNICODETEXT); return fail_get?NULL:content; }
#define GlobalAlloc fake_alloc
#define GlobalFree fake_free
#define OpenClipboard fake_open
#define CloseClipboard fake_close
#define EmptyClipboard fake_empty
#define SetClipboardData fake_set
#define GetClipboardData fake_get
#include "clipboard_text.inc"
static BOOL guard(void *unused) { (void)unused; return ++guard_calls!=fail_guard; }
static int copy(const WCHAR *text) { guard_calls=0; return copy_unicode_text((HWND)1,text,guard,NULL); }
int main(void) {
    CHECK(copy(L"1.3.11(Pavia)")==CLIP_COPIED); CHECK(opened==1 && closed==1 && emptied==1);
    WCHAR *actual=GlobalLock(content); CHECK(actual && !wcscmp(actual,L"1.3.11(Pavia)")); GlobalUnlock(content);
    HGLOBAL first=content; fail_guard=1;
    CHECK(copy(L"b08d")==CLIP_STALE && content==first && emptied==1 && opened==1);
    fail_guard=2; CHECK(copy(L"b08d")==CLIP_STALE && content==first && emptied==1 && opened==2 && closed==2);
    fail_guard=0; fail_open=TRUE; CHECK(copy(L"b08d")==CLIP_BUSY && content==first); fail_open=FALSE;
    fail_alloc=TRUE; CHECK(copy(L"b08d")==CLIP_FAILED && content==first); fail_alloc=FALSE;
    CHECK(copy(L"")==CLIP_FAILED && content==first);
    WCHAR long_value[65]; for(unsigned i=0;i<64;++i) long_value[i]=L'a'; long_value[64]=0;
    CHECK(copy(long_value)==CLIP_FAILED && content==first);
    CHECK(copy_unicode_text(NULL,L"b08d",guard,NULL)==CLIP_FAILED && content==first);
    CHECK(copy_unicode_text((HWND)1,L"b08d",NULL,NULL)==CLIP_FAILED && content==first);
    CHECK(copy(L"b08d")==CLIP_COPIED); actual=GlobalLock(content);
    CHECK(actual && !wcscmp(actual,L"b08d")); GlobalUnlock(content);
    fail_set=TRUE; CHECK(copy(L"Nowa wartość")==CLIP_FAILED && !content); fail_set=FALSE;
    fail_get=TRUE; CHECK(copy(L"Nowa wartość")==CLIP_FAILED && content); fail_get=FALSE;
    fail_close=TRUE; CHECK(copy(L"Nowa wartość")==CLIP_FAILED); fail_close=FALSE;
    fake_empty(); CHECK(allocated==freed && opened==closed);
    printf("PASS clipboard: %u checks; stale/busy/failure/verified Unicode/ownership; real clipboard untouched\n",checks);
    return 0;
}
