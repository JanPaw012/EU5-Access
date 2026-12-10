/* Production metadata/geography readers via RPM only. No native getter. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
int main(int argc,char **argv) {
    if(argc!=3) return 1;
    char *end=NULL;unsigned long pid=strtoul(argv[1],&end,10);if(!pid || *end)return 1;
    ULONGLONG expected=_strtoui64(argv[2],&end,10);if(!expected || *end)return 1;
    int result=2;MpCountrySource *source=NULL;MapDocument doc={0};
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle)return 2;
    FILETIME c,e,k,u;
    if(!GetProcessTimes(target_handle,&c,&e,&k,&u) || (((ULONGLONG)c.dwHighDateTime<<32)|c.dwLowDateTime)!=expected)goto done;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(snap==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);
    BOOL module=Module32FirstW(snap,&mod) && !_wcsicmp(mod.szModule,L"eu5.exe");CloseHandle(snap);
    if(!module)goto done;target_base=(uintptr_t)mod.modBaseAddr;
    if(!exact_game_hash()){result=3;goto done;}
    source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*source));
    if(!source || !mp_snapshot(&doc) || !mp_country_source_load(&doc,source)){result=4;goto done;}
    unsigned known=0,unknown=0,continents=0,subs=0,name_identity=0;
    uintptr_t continent[64]={0},sub[256]={0};
    for(unsigned i=0;i<(unsigned)source->count;++i) {
        MpCountryGeography geography={0};MpCountryNameIdentity identity={0};
        if(!mp_country_geography_read(&source->country[i],&geography)) {
            uint16_t raw=0;(void)read_exact(source->country[i].pointer+0x44ECu,&raw,2);
            printf("COUNTRY_GEO_FAILED index=%u ref=%x direct=%u\n",i,source->country[i].fullref,raw);result=5;goto done;
        }
        if(!mp_country_name_identity(MPC_NAME_COUNTRY,source->country[i].pointer,&identity)) {
            printf("COUNTRY_NAME_IDENTITY_FAILED index=%u\n",i);result=6;goto done;
        }
        ++name_identity;
        if(geography.known) {
            if(!mp_country_name_identity(MPC_NAME_CONTINENT,geography.continent,&identity) ||
               !mp_country_name_identity(MPC_NAME_SUBCONTINENT,geography.subcontinent,&identity)){result=6;goto done;}
            ++known;unsigned p=0;while(p<continents && continent[p]!=geography.continent)++p;
            if(p==continents){if(continents==64u){result=7;goto done;}continent[continents++]=geography.continent;}
            p=0;while(p<subs && sub[p]!=geography.subcontinent)++p;
            if(p==subs){if(subs==256u){result=7;goto done;}sub[subs++]=geography.subcontinent;}
        } else ++unknown;
        if(i<3u) printf("COUNTRY_GEO index=%u ref=%x direct=%u known=%d location=%llx continent=%llx subcontinent=%llx names_identity=1\n",
            i,source->country[i].fullref,geography.direct_capital_reference,geography.known,
            (unsigned long long)geography.capital,(unsigned long long)geography.continent,(unsigned long long)geography.subcontinent);
    }
    BOOL current=mp_country_source_header_current(&doc,source) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("COUNTRY_METADATA pid=%lu creation=%llu exact_exe=1 count=%d known_geography=%u unknown_geography=%u continents=%u subcontinents=%u name_identities=%u current=%d native_calls=0 names_read=0 private_payloads=0 heap_scan=0\n",
        pid,expected,source->count,known,unknown,continents,subs,name_identity,current);
    result=current?0:8;
done:
    if(source){SecureZeroMemory(source,sizeof(*source));HeapFree(GetProcessHeap(),0,source);}
    CloseHandle(target_handle);target_handle=NULL;return result;
}
