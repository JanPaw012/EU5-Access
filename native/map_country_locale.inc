#ifndef EU5ACCESS_MAP_COUNTRY_LOCALE
#define EU5ACCESS_MAP_COUNTRY_LOCALE
/* Exact PE/Ghidra contracts: locale-active-language-ghidra20261004 and
 * locale-{version-registration,active-manager,language-table}-instructions.
 * Read only the shared root transaction, public active language key, language
 * table membership and the registered NameUtils localization version. This
 * is not CPdxLanguageSetting's desired/pending index. No getter is called.
 * Worker reads the explicit shared manager. The actor also proves its own
 * existing TLS transaction equals that root before/after native formatting.
 * Unknown/uninitialized transaction or observer fails without a fallback.
 */
#define MPC_LOCALE_LANGUAGE_LIMIT 64u
#define MPC_LOCALE_KEY_LIMIT 63u
typedef struct MpCountryLocaleIdentity {
    uintptr_t base,manager,language,array,allocator;
    uintptr_t observer_table,observer_bucket,observer_callback;
    uintptr_t dictionary_buckets,dictionary_allocator,key_data;
    uint64_t transaction;
    uint32_t version,observer_count,observer_mask,dictionary_count,dictionary_mask;
    int32_t capacity,count,registration;
    unsigned key_length;
    unsigned char observer_distance,dictionary_distance;
    char key[MPC_LOCALE_KEY_LIMIT+1u]; /* Public key identity; never logged. */
} MpCountryLocaleIdentity;
static BOOL mpc_locale_sample(MpCountryLocaleIdentity *out) {
    MpCountryLocaleIdentity s={0};uintptr_t members[MPC_LOCALE_LANGUAGE_LIMIT]={0};
    uintptr_t callback_vt=0,callback_slot=0,owner=0;
    unsigned char ready=0,writing=0,raw_key[16]={0};uint32_t lock=0,hash=2166136261u;
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));s.base=(uintptr_t)GetModuleHandleW(NULL);
    if(!s.base || s.base>UINTPTR_MAX-0x84661E0u ||
       !read_exact(s.base+0x84661DCu,&s.registration,4) || !s.registration || s.registration==-1 ||
       !read_exact(s.base+0x75F57B8u,&s.version,4) ||
       !read_exact(s.base+0x8382904u,&lock,4) || lock ||
       !read_exact(s.base+0x83840C2u,&writing,1) || writing ||
       !read_exact(s.base+0x7620390u,&s.transaction,8) ||
       (uint32_t)s.transaction>=16u) return FALSE;
    s.manager=s.base+0x75DEBC8u+(uintptr_t)(uint32_t)s.transaction*0xD0u;
    if(!read_exact(s.manager+0xC8u,&ready,1) || ready!=1 ||
       !read_exact(s.manager+0x80u,&s.language,8) || !ld_pointer(s.language) ||
       s.language>UINTPTR_MAX-0xD0u ||
       !read_exact(s.manager+0x88u,&s.array,8) || !ld_pointer(s.array) ||
       !read_exact(s.manager+0x90u,&s.capacity,4) ||
       !read_exact(s.manager+0x94u,&s.count,4) || s.count<=0 || s.count>(int32_t)MPC_LOCALE_LANGUAGE_LIMIT ||
       s.capacity<s.count || !read_exact(s.manager+0x98u,&s.allocator,8) || !ld_pointer(s.allocator) ||
       s.array>UINTPTR_MAX-(uintptr_t)s.count*8u ||
       !read_exact(s.array,members,(SIZE_T)s.count*8u)) return FALSE;
    unsigned membership=0;
    for(int32_t i=0;i<s.count;++i) if(members[i]==s.language) ++membership;
    if(membership!=1 || !read_exact(s.language,raw_key,16)) return FALSE;
    if((signed char)raw_key[15]<0) {
        int32_t length=0;memcpy(&s.key_data,raw_key,8);memcpy(&length,raw_key+8,4);
        if(!ld_pointer(s.key_data) || length<=0 || length>(int32_t)MPC_LOCALE_KEY_LIMIT ||
           s.key_data>UINTPTR_MAX-(uintptr_t)length || !read_exact(s.key_data,s.key,(SIZE_T)length)) return FALSE;
        s.key_length=(unsigned)length;
    } else {
        s.key_length=raw_key[15];
        if(!s.key_length || s.key_length>15u) return FALSE;
        s.key_data=s.language;memcpy(s.key,raw_key,s.key_length);
    }
    for(unsigned i=0;i<s.key_length;++i)
        if(!s.key[i] || (unsigned char)s.key[i]<0x20u || (unsigned char)s.key[i]>0x7Eu) return FALSE;
    /* SLanguageData's actual localization dictionary metadata, not text rows. */
    if(!read_exact(s.language+0x30u,&s.dictionary_buckets,8) || !ld_pointer(s.dictionary_buckets) ||
       !read_exact(s.language+0x38u,&s.dictionary_count,4) ||
       !read_exact(s.language+0x3Cu,&s.dictionary_mask,4) ||
       !read_exact(s.language+0x40u,&s.dictionary_distance,1) ||
       !read_exact(s.language+0x48u,&s.dictionary_allocator,8) || !ld_pointer(s.dictionary_allocator) ||
       !s.dictionary_count || s.dictionary_mask>0x7FFFFFu ||
       (s.dictionary_mask&(s.dictionary_mask+1u)) || s.dictionary_count>s.dictionary_mask+1u) return FALSE;
    /* Exact owner-address FNV lookup in the existing observer map. Requiring
     * the real counter callback makes version zero meaningful only after
     * NameUtils has registered its observer through ordinary game usage. */
    if(!read_exact(s.base+0x83FF7B8u,&s.observer_table,8) || !ld_pointer(s.observer_table) ||
       s.observer_table>UINTPTR_MAX-0x28u ||
       !read_exact(s.observer_table+0x10u,&s.observer_count,4) || !s.observer_count ||
       !read_exact(s.observer_table+0x14u,&s.observer_mask,4) || s.observer_mask>65535u ||
       (s.observer_mask&(s.observer_mask+1u)) || s.observer_count>s.observer_mask+1u ||
       !read_exact(s.observer_table+0x18u,&s.observer_distance,1)) return FALSE;
    uintptr_t buckets=0;owner=s.base+0x75F57B8u;
    if(!read_exact(s.observer_table+8u,&buckets,8) || !ld_pointer(buckets) ||
       buckets>UINTPTR_MAX-((uintptr_t)s.observer_mask+1u+s.observer_distance)*0x58u) return FALSE;
    for(unsigned i=0;i<8u;++i) {hash^=(unsigned char)(owner>>(i*8u));hash*=16777619u;}
    for(unsigned distance=1;distance<=s.observer_distance;++distance) {
        uintptr_t at=buckets+((uintptr_t)(hash&s.observer_mask)+distance-1u)*0x58u,entry_owner=0;
        unsigned char occupied=0;
        if(!read_exact(at+4u,&occupied,1) || occupied<distance ||
           !read_exact(at+8u,&entry_owner,8)) return FALSE;
        if(entry_owner!=owner) continue;
        s.observer_bucket=at;
        if(!read_exact(at+0x50u,&s.observer_callback,8) || !ld_pointer(s.observer_callback) ||
           !read_exact(s.observer_callback,&callback_vt,8) || callback_vt!=s.base+0x66908B8u ||
           !read_exact(callback_vt+0x10u,&callback_slot,8) || callback_slot!=s.base+0x43AB110u) return FALSE;
        *out=s;return TRUE;
    }
    return FALSE;
}
static BOOL mpc_locale_read(MpCountryLocaleIdentity *out) {
    MpCountryLocaleIdentity a={0},b={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mpc_locale_sample(&a) || !mpc_locale_sample(&b) || memcmp(&a,&b,sizeof(a))) return FALSE;
    *out=a;return TRUE;
}
static BOOL mpc_locale_current(const MpCountryLocaleIdentity *expected) {
    MpCountryLocaleIdentity now={0};
    return expected && mpc_locale_read(&now) && !memcmp(expected,&now,sizeof(now));
}
static BOOL mpc_locale_hwnd_current(const MpCountryLocaleIdentity *expected) {
    uintptr_t teb=(uintptr_t)NtCurrentTeb(),tls_array=0,tls=0;uint64_t transaction=0;
    uint32_t initialized=0;
    return expected && activation_thread && GetCurrentThreadId()==activation_thread &&
        teb && read_exact(teb+0x58u,&tls_array,8) && ld_pointer(tls_array) &&
        read_exact(tls_array,&tls,8) && ld_pointer(tls) && tls<=UINTPTR_MAX-0x4A2Cu &&
        read_exact(tls+0x4A28u,&initialized,4) && (initialized&1u) &&
        read_exact(tls+0x47A8u,&transaction,8) && transaction==expected->transaction &&
        mpc_locale_current(expected);
}
#endif
