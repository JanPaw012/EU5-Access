/* One RPM-only diagnostic of OUR pinned 61F9 DLL's failed country mailbox.
 * Fixed RVA independently matched in our source listing and own PE code.
 * No process writes, native calls, injection, heap scan or text output.
 * Country captions are inspected only for empty/nonempty first code unit.
 */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"

typedef struct Own61Caption {
    MpCountryGeography geography;
    WCHAR name[256],continent_name[256],subcontinent_name[256];
} Own61Caption;
typedef struct Own61Batch {
    MapDocument document;
    MpCountrySourceHeader header;
    MpCountryMember member[16];
    Own61Caption caption[16];
    ULONG_PTR serial;
    unsigned first,count,completed;
    BOOL ready;
} Own61Batch;
_Static_assert(sizeof(Own61Batch)==41048,"Exact original61F9 batch size");
_Static_assert(offsetof(Own61Batch,serial)==41024,"Original61F9 serial instruction");
_Static_assert(offsetof(Own61Batch,header)==12904,"Original61F9 header instruction");
_Static_assert(offsetof(Own61Batch,caption)==13760,"Original61F9 caption instruction");
static BOOL own61_hash(const WCHAR *path) {
    static const unsigned char expected[32]={0x61,0xf9,0x32,0x24,0x68,0x1c,0x5d,0x4d,
        0x17,0x8d,0x43,0x91,0x0d,0xc9,0x62,0x8c,0x96,0xdb,0x98,0x00,0x70,0x20,0x6b,0x39,
        0x14,0xa8,0x71,0xc8,0x54,0x61,0xf9,0xf9};
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;unsigned char bytes[8192],digest[32];
    DWORD count=0,size=32;BOOL result=FALSE;
    if(file==INVALID_HANDLE_VALUE) return FALSE;
    if(!CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)) goto done;
    for(;;) {
        if(!ReadFile(file,bytes,sizeof(bytes),&count,NULL)) goto done;
        if(!count) break;
        if(!CryptHashData(hash,bytes,count,0)) goto done;
    }
    result=CryptGetHashParam(hash,HP_HASHVAL,digest,&size,0) && size==32 && !memcmp(digest,expected,32);
done:
    if(hash) CryptDestroyHash(hash);
    if(provider) CryptReleaseContext(provider,0);
    CloseHandle(file);return result;
}
static void own61_diff(const char *label,const void *a,const void *b,size_t size) {
    const unsigned char *x=a,*y=b;unsigned total=0,shown=0;
    for(size_t i=0;i<size;++i) if(x[i]!=y[i]) {
        if(shown<24) {printf("OWN_DIFF %s offset=%zu cached=%u fresh=%u\n",label,i,x[i],y[i]);++shown;}
        ++total;
    }
    printf("OWN_DIFF_TOTAL %s bytes=%u\n",label,total);
}
int main(int argc,char **argv) {
    if(argc!=3) return 1;
    char *end=NULL;unsigned long pid=strtoul(argv[1],&end,10);if(!pid || *end) return 1;
    ULONGLONG expected=_strtoui64(argv[2],&end,10);if(!expected || *end) return 1;
    int result=2;uintptr_t own=0;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle) return 2;
    FILETIME created,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) goto done;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(snap==INVALID_HANDLE_VALUE) goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);unsigned games=0,cores=0;
    BOOL core_hash=FALSE;
    if(Module32FirstW(snap,&module)) do {
        if(!_wcsicmp(module.szModule,L"eu5.exe")) {target_base=(uintptr_t)module.modBaseAddr;++games;}
        if(!_wcsicmp(module.szModule,L"EU5AccessCore.dll")) {
            own=(uintptr_t)module.modBaseAddr;++cores;
            core_hash=module.modBaseSize>=0xC2198u && own61_hash(module.szExePath);
        }
    } while(Module32NextW(snap,&module));
    CloseHandle(snap);
    if(games!=1 || cores!=1 || !core_hash || !exact_game_hash()) {result=3;goto done;}
    /* Read public model/header metadata, members and bookkeeping separately;
     * the caption text buffers are never copied or printed by this probe. */
    Own61Batch job={0},repeat={0};uintptr_t at=own+0xB8140u;
    const SIZE_T prefix=offsetof(Own61Batch,caption),tail=sizeof(job)-offsetof(Own61Batch,serial);
    if(!read_exact(at,&job,prefix) || !read_exact(at,&repeat,prefix) || memcmp(&job,&repeat,prefix) ||
       !read_exact(at+offsetof(Own61Batch,serial),&job.serial,tail) ||
       !read_exact(at+offsetof(Own61Batch,serial),&repeat.serial,tail) ||
       memcmp(&job.serial,&repeat.serial,tail) || !job.serial || !job.count || job.count>16 ||
       job.first>=4096 || job.completed>job.count) {result=4;goto done;}
    printf("OWN_MAILBOX pid=%lu creation=%llu core61F9=1 exe_exact=1 stable=1 serial=%llu first=%u count=%u completed=%u ready=%d native_calls=0 text_payloads=0 private_payloads=0 heap_scan=0\n",
        pid,expected,(unsigned long long)job.serial,job.first,job.count,job.completed,job.ready);
    MapDocument current={0};BOOL snapshot=mp_snapshot(&current);
    BOOL doc_equal=snapshot && !memcmp(&job.document,&current,sizeof(current));
    MpCountrySourceHeader header={0};BOOL hread=mp_country_source_header_read(&job.document,&header);
    printf("OWN_CURRENT snapshot=%d document_equal=%d source_header_read=%d header_equal=%d source_count=%d cached_vars_generation=%u current_vars_generation=%u\n",
        snapshot,doc_equal,hread,hread && !memcmp(&job.header,&header,sizeof(header)),job.header.count,
        job.document.vars.generation,current.vars.generation);
    if(snapshot) own61_diff("MapDocument",&job.document,&current,sizeof(current));
    if(hread) own61_diff("SourceHeader",&job.header,&header,sizeof(header));
    printf("OWN_SCHEMA vars=%zu path=%zu header_list_box=%zu caption_geography=%zu\n",
        offsetof(MapDocument,vars),offsetof(MapDocument,layout)+offsetof(MapLayout,path),
        offsetof(MpCountrySourceHeader,list_box),offsetof(Own61Caption,geography));
    for(unsigned i=0;i<job.count;++i) {
        uintptr_t cap=at+offsetof(Own61Batch,caption)+sizeof(Own61Caption)*i;
        MpCountryGeography g={0},g2={0},fresh={0};WCHAR present[3]={0};MpCountryMember member={0};
        BOOL stable=read_exact(cap,&g,sizeof(g)) && read_exact(cap,&g2,sizeof(g2)) && !memcmp(&g,&g2,sizeof(g));
        BOOL georead=mp_country_geography_read(&job.member[i],&fresh);
        BOOL member_read=mp_country_member_read(&job.header,job.first+i,&member);
        BOOL names=read_exact(cap+offsetof(Own61Caption,name),&present[0],2) &&
            read_exact(cap+offsetof(Own61Caption,continent_name),&present[1],2) &&
            read_exact(cap+offsetof(Own61Caption,subcontinent_name),&present[2],2);
        printf("OWN_MEMBER i=%u source_i=%u stable=%d member_current=%d geography_stored=%d known=%d geography_fresh=%d geo_equal=%d name_present=%d continent_name_present=%d subcontinent_name_present=%d\n",
            i,job.first+i,stable,member_read && !memcmp(&member,&job.member[i],sizeof(member)),
            g.country.pointer!=0,g.known,georead,georead && !memcmp(&g,&fresh,sizeof(g)),
            names && present[0]!=0,names && present[1]!=0,names && present[2]!=0);
        if(i==0 && stable && g.known) {
            uintptr_t models[2]={g.continent,g.subcontinent};
            for(unsigned k=0;k<2;++k) {
                uintptr_t vt=0;if(!read_exact(models[k],&vt,8) || vt<target_base || vt-target_base>0x9000000u) continue;
                for(unsigned offset=0x60;offset<=0x90;offset+=8) {
                    uintptr_t fn=0;
                    BOOL read=read_exact(vt+offset,&fn,8) && fn>=target_base && fn-target_base<0x9000000u;
                    printf("OWN_GEO_VIRTUAL kind=%u vt_rva=%llx offset=%x read=%d function_rva=%llx\n",
                        k,(unsigned long long)(vt-target_base),offset,read,read?(unsigned long long)(fn-target_base):0ULL);
                }
            }
        }
    }
    result=0;
done:
    CloseHandle(target_handle);return result;
}
