#ifndef EU5ACCESS_MAP_COUNTRY_GEOGRAPHY
#define EU5ACCESS_MAP_COUNTRY_GEOGRAPHY
/* Read-only single Country geography. Sources: targeted Ghidra reports
 * map-country-{capital-corrected,geography-name,geography-final}-20261003,
 * independently checked leaf instructions and geography RTTI. No getters,
 * native calls, source enumeration, names, account/editor data or writes.
 * Country44EC is only the direct WORD branch of3856990: 0/FFFF means this
 * conservative reader has no established geography, not 'no capital'. It
 * intentionally does not evaluate the native alternatives/world ID1.
 * Location3FFE7B0/780 prove the exact intervening pointer chain; the four
 * intermediary classes are NOT identified by these reports. Only Country,
 * Location, SubContinent and Continent have proved exact VTs here.
 */
#define MPCG_LOCATION_LIMIT 65536u
typedef struct MpCountryGeography {
    MpCountryMember country;
    uintptr_t database,array,slot,capital,capital_vtable,capital_secondary;
    uintptr_t chain[4],subcontinent,subcontinent_vtable,continent,continent_vtable,fallback;
    int32_t location_count;
    uint16_t direct_capital_reference;
    BOOL known;
} MpCountryGeography;
static BOOL mpcg_field(uintptr_t object,unsigned offset,uintptr_t *out) {
    return out && ld_pointer(object) && object<=UINTPTR_MAX-(uintptr_t)offset-8u &&
        read_exact(object+offset,out,8) && ld_pointer(*out);
}
static BOOL mpcg_typed(uintptr_t object,unsigned offset,unsigned rva,uintptr_t *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    return out && base && base<=UINTPTR_MAX-rva && ld_pointer(object) &&
        object<=UINTPTR_MAX-(uintptr_t)offset-8u && read_exact(object+offset,out,8) && *out==base+rva;
}
static BOOL mp_country_geography_sample(const MpCountryMember *member,MpCountryGeography *out) {
    MpCountryGeography g={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!member || !base || base>UINTPTR_MAX-0x83518A0u || !ld_pointer(member->pointer) ||
       member->pointer>UINTPTR_MAX-0x44EEu || member->fullref==UINT32_MAX ||
       member->vtable!=base+0x65E5DD0u || member->secondary!=base+0x65E7AA8u ||
       !mpcg_typed(member->pointer,0,0x65E5DD0u,&g.country.vtable) ||
       !mpcg_typed(member->pointer,8,0x65E7AA8u,&g.country.secondary) ||
       !read_exact(member->pointer+0x10u,&g.country.fullref,4) || g.country.fullref!=member->fullref ||
       !read_exact(member->pointer+0x44ECu,&g.direct_capital_reference,2)) return FALSE;
    g.country.pointer=member->pointer;
    if(!g.direct_capital_reference || g.direct_capital_reference==UINT16_MAX) {*out=g;return TRUE;}
    /* The native DB resolve uses array+150/count+15C and slot*8. Capacity,
     * allocator and unrelated locations are not part of this narrow read. */
    if(!read_exact(base+0x7601780u,&g.database,8) || !ld_pointer(g.database) ||
       g.database>UINTPTR_MAX-0x160u || !mpcg_field(g.database,0x150u,&g.array) ||
       !read_exact(g.database+0x15Cu,&g.location_count,4) || g.location_count<=0 ||
       (uint32_t)g.location_count>MPCG_LOCATION_LIMIT ||
       (uint32_t)g.direct_capital_reference>=(uint32_t)g.location_count ||
       g.array>UINTPTR_MAX-(uintptr_t)g.location_count*8u ||
       !read_exact(base+0x8351898u,&g.fallback,8)) return FALSE;
    g.slot=g.array+(uintptr_t)g.direct_capital_reference*8u;
    if(!read_exact(g.slot,&g.capital,8) || !ld_pointer(g.capital) || g.capital==g.fallback ||
       !mpcg_typed(g.capital,0,0x663AFF0u,&g.capital_vtable) ||
       !mpcg_typed(g.capital,8,0x663A470u,&g.capital_secondary) ||
       !mpcg_field(g.capital,0x18u,&g.chain[0]) ||
       !mpcg_field(g.chain[0],0x158u,&g.chain[1]) ||
       !mpcg_field(g.chain[1],0xA8u,&g.chain[2]) ||
       !mpcg_field(g.chain[2],0xF0u,&g.chain[3]) ||
       !mpcg_field(g.chain[3],0xA8u,&g.subcontinent) ||
       !mpcg_typed(g.subcontinent,0,0x66B2880u,&g.subcontinent_vtable) ||
       !mpcg_field(g.subcontinent,0xA8u,&g.continent) ||
       !mpcg_typed(g.continent,0,0x66B62E0u,&g.continent_vtable)) return FALSE;
    g.known=TRUE;*out=g;return TRUE;
}
static BOOL mp_country_geography_read(const MpCountryMember *member,MpCountryGeography *out) {
    MpCountryGeography first={0},second={0};
    if(!out) return FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!mp_country_geography_sample(member,&first) || !mp_country_geography_sample(member,&second) ||
       memcmp(&first,&second,sizeof(first))) return FALSE;
    *out=first;return TRUE;
}
static BOOL mp_country_geography_current(const MpCountryMember *member,const MpCountryGeography *cached) {
    MpCountryGeography current={0};
    return cached && mp_country_geography_read(member,&current) && !memcmp(cached,&current,sizeof(current));
}
#endif
