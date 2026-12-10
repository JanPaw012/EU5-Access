#ifndef EU5ACCESS_MAP_COUNTRY_NAMES
#define EU5ACCESS_MAP_COUNTRY_NAMES
/* Public display names, not localization keys. Exact leaf/out-return ABI:
 * map-country-name-ghidra20261003 and geography-no-tooltip-ghidra20261004,
 * corroborated by full instructions and live VT+88 for this exact EXE.
 * Geography VT+78 adds game_*_continent_struct: it is not the plain name.
 * Caller proves source/fullref or geography membership and its request's
 * generation/surface. This helper additionally requires the current HWND
 * thread/focus/pause generation; it must never run from a worker/RPM probe.
 * Native output is an owned PdxString16, including heap ownership on errors.
 */
enum { MPC_NAME_COUNTRY,MPC_NAME_CONTINENT,MPC_NAME_SUBCONTINENT,MPC_NAME_COUNT };
/* Wyłącznie liczbowe rozróżnienie odmowy. Brak tekstu i payloadów nazw. */
enum {
    MPC_NAME_OK,MPC_NAME_THREAD,MPC_NAME_IDENTITY,MPC_NAME_CALL_RETURN,
    MPC_NAME_PDX,MPC_NAME_EMPTY,MPC_NAME_UTF8,MPC_NAME_MARKUP,
    MPC_NAME_POST_IDENTITY,MPC_NAME_POST_THREAD,MPC_NAME_FAULT
};
typedef struct MpCountryNameDiagnostic {
    unsigned kind,failure,length,tag15;
} MpCountryNameDiagnostic;
static MpCountryNameDiagnostic mp_country_name_diagnostic;
#define MP_COUNTRY_NAME_CAPACITY 256u
#define MP_COUNTRY_NAME_UTF8_LIMIT 1023u
typedef struct MpCountryNameIdentity {
    uintptr_t model,primary,secondary,slot,fallback,function,validator;
    unsigned kind;
} MpCountryNameIdentity;

static uintptr_t mp_country_name_function(unsigned kind) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    return kind==MPC_NAME_COUNTRY?base+0x3832790u:
        kind==MPC_NAME_CONTINENT?base+0x4B61E70u:
        kind==MPC_NAME_SUBCONTINENT?base+0x4B62AA0u:0;
}
static BOOL mp_country_name_identity_sample(unsigned kind,uintptr_t model,MpCountryNameIdentity *out) {
    MpCountryNameIdentity identity={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));ZeroMemory(&identity,sizeof(identity));
    identity.model=model;identity.kind=kind;identity.function=mp_country_name_function(kind);
    if(kind>=MPC_NAME_COUNT || !ld_pointer(model) || model>UINTPTR_MAX-0x10u ||
       !identity.function || !ok_game_code(identity.function) ||
       !ok_game_code(base+0x5B09350u) || !read_exact(model,&identity.primary,8)) return FALSE;
    if(kind==MPC_NAME_COUNTRY) {
        if(identity.primary!=base+0x65E5DD0u || model==base+0x8354508u ||
           !read_exact(base+0x8354508u,&identity.fallback,8) || model==identity.fallback ||
           !read_exact(model+8,&identity.secondary,8) || identity.secondary!=base+0x65E7AA8u ||
           !read_exact(identity.secondary+8,&identity.slot,8) || identity.slot!=base+0x6B3090u ||
           !ok_game_code(identity.slot)) return FALSE;
    } else {
        uintptr_t expected=base+(kind==MPC_NAME_CONTINENT?0x66B62E0u:0x66B2880u);
        if(identity.primary!=expected ||
           !read_exact(identity.primary+0x60,&identity.validator,8) ||
           identity.validator!=base+0x6B3090u || !ok_game_code(identity.validator) ||
           !read_exact(identity.primary+0x88,&identity.slot,8) ||
           identity.slot!=identity.function || !ok_game_code(identity.slot)) return FALSE;
    }
    *out=identity;return TRUE;
}
static BOOL mp_country_name_identity(unsigned kind,uintptr_t model,MpCountryNameIdentity *out) {
    MpCountryNameIdentity first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mp_country_name_identity_sample(kind,model,&first) ||
       !mp_country_name_identity_sample(kind,model,&second) || memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}
static BOOL mp_country_name_thread_ready(LONG generation) {
    return activation_thread && GetCurrentThreadId()==activation_thread &&
        !InterlockedCompareExchange(&activation_disabled,0,0) &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        InterlockedCompareExchange(&pause_generation,0,0)==generation &&
        activation_window_ready(activation_window,activation_thread);
}
static void *mp_country_name_call(uintptr_t function,uintptr_t model,unsigned char owned[16]) {
#ifdef EU5ACCESS_MAP_COUNTRY_NAMES_SELFTEST
    return mp_country_names_fixture_call(function,model,owned);
#else
    typedef void *(__fastcall *Name)(void *,unsigned char *);
    return ((Name)function)((void *)model,owned);
#endif
}
static void mp_country_name_free(uintptr_t function,void *allocation) {
#ifdef EU5ACCESS_MAP_COUNTRY_NAMES_SELFTEST
    mp_country_names_fixture_free(function,allocation);
#else
    typedef void (__fastcall *FreeOwned)(void *);
    ((FreeOwned)function)(allocation);
#endif
}
static BOOL mp_country_name_hwnd(unsigned kind,uintptr_t model,WCHAR out[MP_COUNTRY_NAME_CAPACITY]) {
    _Alignas(16) unsigned char owned[16]={0};char bytes[MP_COUNTRY_NAME_UTF8_LIMIT+1u]={0};
    char repeat[MP_COUNTRY_NAME_UTF8_LIMIT+1u]={0};WCHAR text[MP_COUNTRY_NAME_CAPACITY]={0};
    MpCountryNameIdentity before={0},after={0};unsigned length=0;BOOL ok=FALSE;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);LONG generation;
    ZeroMemory(&mp_country_name_diagnostic,sizeof(mp_country_name_diagnostic));
    mp_country_name_diagnostic.kind=kind;
    mp_country_name_diagnostic.failure=MPC_NAME_IDENTITY;
    if(!out) return FALSE;
    out[0]=0;generation=InterlockedCompareExchange(&pause_generation,0,0);
    mp_country_name_diagnostic.failure=MPC_NAME_THREAD;
    if(!mp_country_name_thread_ready(generation)) return FALSE;
    mp_country_name_diagnostic.failure=MPC_NAME_IDENTITY;
    if(!mp_country_name_identity(kind,model,&before)) return FALSE;
    __try {
        __try {
            /* Ta sama kolejność i liczba odczytów oraz pojedyncze wywołanie
             * co wcześniej; etapy nie ponawiają żadnej operacji. */
            do {
                mp_country_name_diagnostic.failure=MPC_NAME_THREAD;
                if(!mp_country_name_thread_ready(generation)) break;
                mp_country_name_diagnostic.failure=MPC_NAME_IDENTITY;
                if(!mp_country_name_identity(kind,model,&after) || memcmp(&before,&after,sizeof(before))) break;
                mp_country_name_diagnostic.failure=MPC_NAME_CALL_RETURN;
                void *returned=mp_country_name_call(before.function,model,owned);
                mp_country_name_diagnostic.tag15=owned[15];
                if(returned!=owned) break;
                mp_country_name_diagnostic.failure=MPC_NAME_PDX;
                BOOL parsed=pdx_read_utf8((uintptr_t)owned,bytes,repeat,MP_COUNTRY_NAME_UTF8_LIMIT,&length);
                mp_country_name_diagnostic.length=length;
                if(!parsed) break;
                mp_country_name_diagnostic.failure=MPC_NAME_EMPTY;
                if(!length) break;
                mp_country_name_diagnostic.failure=MPC_NAME_UTF8;
                int written=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,
                                                text,MP_COUNTRY_NAME_CAPACITY);
                ok=written>1 && (unsigned)written<=MP_COUNTRY_NAME_CAPACITY;
                if(!ok) break;
                mp_country_name_diagnostic.failure=MPC_NAME_MARKUP;
#ifdef EU5ACCESS_NEW_GAME_CONTENT
                ok=ng_plain_rich_text(text,MP_COUNTRY_NAME_CAPACITY) && text[0];
#else
                /* This isolated fallback does not invent a markup grammar. */
                if(wcschr(text,0x15)) ok=FALSE;
#endif
                if(!ok) break;
                mp_country_name_diagnostic.failure=MPC_NAME_POST_IDENTITY;
                ok=mp_country_name_identity(kind,model,&after) && !memcmp(&before,&after,sizeof(before));
                if(!ok) break;
                mp_country_name_diagnostic.failure=MPC_NAME_POST_THREAD;
                ok=mp_country_name_thread_ready(generation);
                if(ok) mp_country_name_diagnostic.failure=MPC_NAME_OK;
            } while(0);
        } __finally {
            mp_country_name_diagnostic.tag15=owned[15];
            if((signed char)owned[15]<0) {
                void *allocation=NULL;memcpy(&allocation,owned,8);
                if(allocation) mp_country_name_free(base+0x5B09350u,allocation);
            }
            SecureZeroMemory(owned,sizeof(owned));SecureZeroMemory(bytes,sizeof(bytes));
            SecureZeroMemory(repeat,sizeof(repeat));
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&activation_disabled,1);ok=FALSE;
        mp_country_name_diagnostic.failure=MPC_NAME_FAULT;
        SecureZeroMemory(owned,sizeof(owned));SecureZeroMemory(bytes,sizeof(bytes));
        SecureZeroMemory(repeat,sizeof(repeat));
    }
    /* Cleanup is also native code; focus/pause changes during it invalidate
     * the output. No failed/partial result is presented as a display name. */
    if(ok) {
        ok=mp_country_name_thread_ready(generation);
        if(!ok) mp_country_name_diagnostic.failure=MPC_NAME_POST_THREAD;
    }
    if(ok) memcpy(out,text,(wcslen(text)+1u)*sizeof(*out));
    else out[0]=0;
    SecureZeroMemory(text,sizeof(text));return ok;
}
#endif
