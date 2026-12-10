/* Own accessibility action. Never generates game input. Allocate before
 * clearing the clipboard, revalidate the caller's focus/data while open,
 * then verify CF_UNICODETEXT before announcing success. */
enum { CLIP_COPIED=1,CLIP_STALE,CLIP_BUSY,CLIP_FAILED };
static int copy_unicode_text(HWND owner,const WCHAR *text,BOOL (*guard)(void *),void *context) {
    HGLOBAL memory=NULL; WCHAR *buffer; int result=CLIP_FAILED;
    size_t length=text?wcsnlen(text,64):0;
    if(!owner || !length || length>=64 || !guard) return CLIP_FAILED;
    if(!guard(context)) return CLIP_STALE;
    memory=GlobalAlloc(GMEM_MOVEABLE,(length+1)*sizeof(WCHAR));
    if(!memory) return CLIP_FAILED;
    buffer=GlobalLock(memory);
    if(!buffer) { GlobalFree(memory); return CLIP_FAILED; }
    memcpy(buffer,text,(length+1)*sizeof(WCHAR)); GlobalUnlock(memory);
    if(!OpenClipboard(owner)) { GlobalFree(memory); return CLIP_BUSY; }
    if(!guard(context)) result=CLIP_STALE;
    else if(EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,memory)) {
        /* The system owns memory after SetClipboardData succeeds. */
        memory=NULL;
        HGLOBAL current=GetClipboardData(CF_UNICODETEXT);
        if(current && GlobalSize(current)>=(length+1)*sizeof(WCHAR)) {
            const WCHAR *actual=GlobalLock(current);
            if(actual) {
                if(!memcmp(actual,text,(length+1)*sizeof(WCHAR))) result=CLIP_COPIED;
                GlobalUnlock(current);
            }
        }
    }
    if(!CloseClipboard()) result=CLIP_FAILED;
    if(memory) GlobalFree(memory);
    return result;
}
