#ifndef EU5ACCESS_SETTINGS_INPUT_IO
#define EU5ACCESS_SETTINGS_INPUT_IO
/* Input profile I/O observations, not an alternative profile serializer.
 * Invoke only for an explicit Save/Load/Default/filename action whose real
 * GUI binding and fresh surface the caller has verified. Ordinary loaders,
 * probes and polling must not read the filename through this helper.
 *
 * Evidence: settings-input-profile-ghidra-20261003.txt (2B9DB80/2B9DFD0/
 * 2B9E100/2B9D9D0), settings-input-body-warning-ghidra-20261003.txt
 * (2B9E9F0). The game's virtual filesystem namespace has no proven OS path
 * resolver here. We neither guess Documents nor open an existing profile.
 * A void native callback, setting change, mtime or hash alone cannot prove
 * that current bindings were serialized to the requested file. */
#define SI_IO_FILENAME_LIMIT 255u
typedef struct StInputIoState {
    SettingsModel model;
    uintptr_t filename_setting;
    unsigned char event_requirement;
    WCHAR draft[ST_TEXT_LIMIT];
    WCHAR startup[ST_TEXT_LIMIT],pending[ST_TEXT_LIMIT],current[ST_TEXT_LIMIT];
    DWORD tick; BOOL verified;
} StInputIoState;

static void st_input_io_clear(StInputIoState *state) {
    if(state) SecureZeroMemory(state,sizeof(*state));
}
static BOOL st_input_io_basename(const WCHAR *text) {
    unsigned length=0,stem=0;WCHAR reserved[9]={0};
    if(!text) return FALSE;
    while(length<=SI_IO_FILENAME_LIMIT && text[length]) {
        WCHAR c=text[length];
        if(c<32 || c==L'/' || c==L'\\' || c==L':' || c==L'<' || c==L'>' || c==L'"' ||
           c==L'|' || c==L'?' || c==L'*') return FALSE;
        ++length;
    }
    if(!length || length>SI_IO_FILENAME_LIMIT || text[length-1]==L'.' || text[length-1]==L' ') return FALSE;
    /* Windows device names remain reserved when followed by an extension.
     * This policy accepts a single filename, never a path or a namespace. */
    while(stem<length && text[stem]!=L'.' && stem<8) {reserved[stem]=text[stem];++stem;}
    BOOL small_stem=stem==length || (stem<length && text[stem]==L'.');
    if(small_stem && (!_wcsicmp(reserved,L"CON") || !_wcsicmp(reserved,L"PRN") ||
       !_wcsicmp(reserved,L"AUX") || !_wcsicmp(reserved,L"NUL") ||
       !_wcsicmp(reserved,L"CONIN$") || !_wcsicmp(reserved,L"CONOUT$") ||
       (stem==4 && (!_wcsnicmp(reserved,L"COM",3) || !_wcsnicmp(reserved,L"LPT",3)) &&
        ((reserved[3]>=L'1' && reserved[3]<=L'9') || reserved[3]==0xB9 || reserved[3]==0xB2 || reserved[3]==0xB3)))) return FALSE;
    /* Check UTF-16 without converting or retaining the user's payload. */
    return WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,(int)length,NULL,0,NULL,NULL)>0;
}
static BOOL st_input_io_sample(const SettingsDocument *doc,StInputIoState *out) {
    StInputIoState state={0};SettingsModel repeat={0};uintptr_t pointer=0;unsigned char event=0;
    BOOL ok=FALSE;
    if(!out) return FALSE;
    st_input_io_clear(out);
    if(!doc || !doc->loaded || !st_model_current(doc,&state.model) ||
       state.model.selected!=doc->model.selected ||
       !state.model.page[state.model.selected_index].id_valid ||
       state.model.page[state.model.selected_index].id_hash!=ST_INPUT_PAGE_HASH ||
       !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8394A38u,&state.filename_setting,8) ||
       !state.filename_setting || !ach_vt(state.filename_setting,0x65C0570u) ||
       !read_exact(state.filename_setting+0xB0,&state.event_requirement,1) || state.event_requirement>2 ||
       !ca_text(state.model.address+0xA8,state.draft,ST_TEXT_LIMIT,TRUE) ||
       !st_string(state.filename_setting,0xB8,state.startup,ST_TEXT_LIMIT) ||
       !st_string(state.filename_setting,0x100,state.pending,ST_TEXT_LIMIT) ||
       !st_string(state.filename_setting,0xE8,state.current,ST_TEXT_LIMIT) ||
       !read_exact((uintptr_t)GetModuleHandleW(NULL)+0x8394A38u,&pointer,8) || pointer!=state.filename_setting ||
       !ach_vt(pointer,0x65C0570u) || !read_exact(pointer+0xB0,&event,1) || event!=state.event_requirement ||
       !st_model_current(doc,&repeat) || memcmp(&state.model,&repeat,sizeof(repeat))) goto done;
    state.verified=TRUE;*out=state;ok=TRUE;
done:
    st_input_io_clear(&state);SecureZeroMemory(&repeat,sizeof(repeat));return ok;
}
static BOOL st_input_io_state(const SettingsDocument *doc,StInputIoState *out) {
    StInputIoState a={0},b={0};BOOL ok=FALSE;
    if(!out) return FALSE;
    st_input_io_clear(out);
    if(st_input_io_sample(doc,&a) && st_input_io_sample(doc,&b) && !memcmp(&a,&b,sizeof(a))) {
        *out=a;out->tick=GetTickCount();ok=TRUE;
    }
    st_input_io_clear(&a);st_input_io_clear(&b);return ok;
}
static BOOL st_input_io_same_graph(const StInputIoState *a,const StInputIoState *b) {
    DWORD now=GetTickCount();
    return a && b && a->verified && b->verified && now-a->tick<5000 && now-b->tick<5000 &&
        a->filename_setting==b->filename_setting &&
        a->event_requirement==b->event_requirement && !memcmp(&a->model,&b->model,sizeof(a->model));
}
/* Exact source used by GetUserBindingFileName before its presentation-only
 * removal of namespace prefixes. Startup is B8, not pending100. The returned
 * pointer belongs to state and must not be logged or retained after clear. */
static const WCHAR *st_input_io_selected(const StInputIoState *state) {
    return state && state->verified && GetTickCount()-state->tick<5000?
        (state->event_requirement==2?state->startup:state->current):NULL;
}
static BOOL st_input_io_selected_copy(const StInputIoState *state,WCHAR *out,unsigned cap) {
    const WCHAR *value=st_input_io_selected(state);
    if(!out || cap<2) return FALSE;
    out[0]=0;
    if(!value || wcslen(value)>=cap) return FALSE;
    wcscpy(out,value);return TRUE;
}
/* This is intentionally never a disk-success predicate. Future disk proof
 * must bind a native-resolved OS path and verified serialized profile bytes
 * to the same requested action; existence, timestamps and hashes alone do
 * not establish either the target or its correspondence to live bindings. */
static BOOL st_input_io_disk_confirmed(const StInputIoState *state) {
    (void)state;return FALSE;
}
static BOOL st_input_io_notice(unsigned kind,const StInputIoState *before,const StInputIoState *after,
                                WCHAR *out,unsigned cap) {
    const WCHAR *notice=NULL;BOOL changed=FALSE;
    if(!out || cap<2) return FALSE;
    out[0]=0;
    if(st_input_io_same_graph(before,after)) {
        const WCHAR *old=st_input_io_selected(before),*now=st_input_io_selected(after);
        changed=old && now && wcscmp(old,now)!=0;
    }
    if(kind==ST_INPUT_SAVE)
        notice=L"Zlecono zapis profilu przypisań. Nie potwierdzono zapisu pliku na dysku.";
    else if(kind==ST_INPUT_LOAD)
        notice=changed?L"Po żądaniu wczytania zmienił się wybrany w grze profil przypisań. Nie potwierdzono zgodności pliku z bieżącymi przypisaniami.":
            L"Zlecono wczytanie profilu przypisań. Nie potwierdzono wyniku wczytywania.";
    else if(kind==ST_INPUT_DEFAULT)
        notice=L"Zlecono przywrócenie domyślnego profilu przypisań. Potwierdzenie wymaga świeżego odczytu wszystkich przypisań.";
    if(!notice || wcslen(notice)>=cap) return FALSE;
    wcscpy(out,notice);return TRUE;
}
#endif
