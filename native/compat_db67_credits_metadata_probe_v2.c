/* Public Credits subtree and allocator metadata only, including hidden state.
 * Does not read a Textbox string, editor value, statement or call game code. */
#ifdef EU5_CREDITS_METADATA_SELFTEST
#define EU5_COMPAT_SELFTEST
#endif
#define main structural_fixture_unused_main
#include "compat_db67_probe.c"
#undef main
#ifdef EU5_CREDITS_METADATA_SELFTEST
static unsigned cm_allocator_reads,cm_mutate_allocator;
#endif
static BOOL cm_rpm(HANDLE ignored,LPCVOID at,LPVOID out,SIZE_T n,SIZE_T *got){
#ifdef EU5_CREDITS_METADATA_SELFTEST
    uintptr_t address=(uintptr_t)at,value=0;
    if(n==8){
        if(address==module_base+0xEC427A8u){value=module_base+0xC3B5BF8u;if(cm_mutate_allocator && ++cm_allocator_reads==2)value+=8;}
        if(address==module_base+0xC3B5BF8u+8)value=module_base+0x5180u;
        if(address==module_base+0xC3B5BF8u+0x10)value=module_base+0x5200u;
        if(value){*got=8;memcpy(out,&value,8);return TRUE;}
    }
#endif
    (void)ignored;*got=0;BOOL ok=read_bytes((uintptr_t)at,out,n);if(ok)*got=n;return ok;
}
#define ReadProcessMemory cm_rpm
#include "read_dependency_scope.inc"
#undef ReadProcessMemory
typedef struct CmText {uintptr_t address,parent,material,material_vt,early[3],controller;uint32_t flags,children;unsigned char flags408;} CmText;
typedef struct CmResult {uintptr_t document,context;uint32_t document_flags,alpha[2];CmText text[8];unsigned count,omitted;uintptr_t omitted_vt;
    uintptr_t cache,queue,allocator,allocator_vt,allocate,release;int32_t capacity,queued;unsigned back_length,back_hidden;} CmResult;
static BOOL cm_read(uintptr_t at,void *out,SIZE_T n){return rds_read(at,out,n);}
static BOOL cm_kind(uintptr_t vt){return vt==module_base+DB67_VT_UBER_WIDGET_RVA || vt==module_base+DB67_VT_WIDGET_RVA ||
    vt==module_base+DB67_VT_VBOX_RVA || vt==module_base+DB67_VT_HBOX_RVA || vt==module_base+DB67_VT_SCROLL_RVA ||
    vt==module_base+DB67_VT_BUTTON_RVA || vt==module_base+DB67_VT_UBER_SCROLL_WIDGET_RVA ||
    vt==module_base+DB67_VT_SCROLL_BASE_RVA || vt==module_base+DB67_VT_TEXT_RVA;}
static BOOL cm_capture(CmResult *out){
    Snapshot a,b;CmResult value={0};uintptr_t nodes[128],parents[128];unsigned head=0,tail=1;BOOL ok=FALSE;
    ZeroMemory(out,sizeof(*out));
    if(!collect(&a) || !a.has_document || !a.back.present || !a.back.has_text)return fail("credits_binding");
    value.document=a.document.address;value.context=a.document.context;value.document_flags=a.document.flags;
    value.back_hidden=!!(a.back.button.flags&8u);value.back_length=a.back.header[15];
    if(value.back_length&0x80u)memcpy(&value.back_length,a.back.header+8,4);
    RdsScope *scope=rds_begin();if(!scope)return fail("credits_scope");
    if(!cm_read(value.document+0x110,value.alpha,8))goto done;
    nodes[0]=value.document;parents[0]=a.document.parent;
    while(head<tail){uintptr_t at=nodes[head],parent=0,context=0,vt=0,array=0;uint32_t flags=0,count=0,cap=0;unsigned index=head++;
                if(!cm_read(at,&vt,8) || vt<module_base || vt>=module_base+DB67_SIZE_OF_IMAGE)goto done;
        if(!cm_kind(vt)){++value.omitted;if(!value.omitted_vt)value.omitted_vt=vt;continue;}
        if(!cm_read(at+0xF0,&parent,8) || parent!=parents[index] ||
           !cm_read(at+0xE0,&context,8) || context!=value.context || !cm_read(at+0xD8,&flags,4) ||
           !cm_read(at+0xF8,&array,8) || !cm_read(at+0x100,&cap,4) || !cm_read(at+0x104,&count,4) ||
           cap<count || cap>65536u)goto done;
        if(vt==module_base+DB67_VT_TEXT_RVA){
            if(value.count==8)goto done;CmText *t=&value.text[value.count++];t->address=at;t->parent=parent;t->flags=flags;t->children=count;
            if(!cm_read(at+0x408,&t->flags408,1) || !cm_read(at+0x1D0,&t->early[0],8) || !cm_read(at+0x1D8,&t->early[1],8) ||
               !cm_read(at+0x3A8,&t->early[2],8) || !cm_read(at+0xE8,&t->controller,8) || !cm_read(at+0xD0,&t->material,8))goto done;
            if(t->material && (!pointer_ok(t->material) || !cm_read(t->material,&t->material_vt,8) ||
                t->material_vt<module_base || t->material_vt>=module_base+DB67_SIZE_OF_IMAGE))goto done;
        }
        if(vt==module_base+DB67_VT_TEXT_RVA)continue; /* Metadata only: do not traverse Textbox descendants. */
        if(count>64u || tail+count>128u)goto done;
        for(unsigned i=0;i<count;++i){uintptr_t child=0;if(!pointer_ok(array) || !cm_read(array+i*8u,&child,8) || !pointer_ok(child))goto done;
            for(unsigned j=0;j<tail;++j)if(nodes[j]==child)goto done;nodes[tail]=child;parents[tail++]=at;}
    }
    if(!value.count || !cm_read(value.context+0xC8,&value.cache,8) || !pointer_ok(value.cache) ||
       !cm_read(value.cache+0x158,&value.queue,8) || !cm_read(value.cache+0x160,&value.capacity,4) ||
       !cm_read(value.cache+0x164,&value.queued,4) || value.queued<0 || value.capacity<value.queued || value.capacity>1048576 ||
       !cm_read(value.cache+0x168,&value.allocator,8) || value.allocator!=module_base+0xEC427A8u ||
       !cm_read(value.allocator,&value.allocator_vt,8) || value.allocator_vt!=module_base+0xC3B5BF8u ||
       !cm_read(value.allocator_vt+8,&value.allocate,8) || value.allocate!=module_base+0x5180u ||
       !cm_read(value.allocator_vt+0x10,&value.release,8) || value.release!=module_base+0x5200u)goto done;
    ok=TRUE;
done:
    if(!rds_finish(scope,ok))return fail(ok?"credits_dependencies_changed":"credits_metadata_refused");
    if(!collect(&b) || !same_snapshot(&a,&b))return fail("credits_binding_changed");
    *out=value;return TRUE;
}
#ifndef EU5_CREDITS_METADATA_SELFTEST
int main(int argc,char **argv){
    (void)&rds_read_u64_stride;ULONGLONG pid=0,creation=0;CmResult result={0};int code=1;WCHAR path[32768];DWORD path_size=32768;
    if(argc!=3 || !decimal(argv[1],&pid) || pid!=47740u || !decimal(argv[2],&creation) || creation!=UINT64_C(134388383042308989))return 2;
    reset_budget();process_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!process_handle || !identity_current(creation) || !QueryFullProcessImageNameW(process_handle,0,path,&path_size) || !exact_file(path)){fail("identity");goto done;}
    HANDLE list=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(list==INVALID_HANDLE_VALUE){fail("module_snapshot");goto done;}MODULEENTRY32W m={0};m.dwSize=sizeof(m);
    BOOL found=Module32FirstW(list,&m) && !_wcsicmp(m.szModule,L"eu5.exe") && !_wcsicmp(m.szExePath,path) && m.modBaseSize==DB67_SIZE_OF_IMAGE;
    CloseHandle(list);if(!found){fail("module_identity");goto done;}module_base=(uintptr_t)m.modBaseAddr;
    reset_budget();IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    if(!read_bytes(module_base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<=0 || dos.e_lfanew>0x10000 ||
       !read_bytes(module_base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) || nt.Signature!=IMAGE_NT_SIGNATURE ||
       nt.FileHeader.Machine!=DB67_PE_MACHINE || nt.FileHeader.TimeDateStamp!=DB67_COFF_TIMESTAMP ||
       nt.OptionalHeader.Magic!=DB67_PE_OPTIONAL_MAGIC || nt.OptionalHeader.SizeOfImage!=DB67_SIZE_OF_IMAGE){fail("mapped_identity");goto done;}
    if(!cm_capture(&result))goto done;
    if(!identity_current(creation) || !exact_file(path) || !identity_current(creation)){fail("final_identity");ZeroMemory(&result,sizeof(result));goto done;}code=0;
done:
    printf("{\"kind\":\"EU5DB67CreditsPickerMetadata\",\"status\":\"%s\",\"reason\":\"%s\",\"pid\":%llu,\"creation\":%llu,\"reads\":%llu,\"bytes\":%llu,\"elapsed_ms\":%lu,\"game_calls\":0,\"private_payload_reads\":0,\"text_payload_dereferences\":0,\"input\":0,\"hooks\":0,\"action_ready\":false",
        code?"refused":"metadata_observed",refusal?refusal:"none",pid,creation,(unsigned long long)reads,(unsigned long long)bytes,(unsigned long)(GetTickCount()-started));
    if(!code){printf(",\"document\":\"%llx\",\"document_flags\":%u,\"alpha_bits\":[%u,%u],\"back_hidden\":%s,\"back_length\":%u,\"queue\":{\"array\":\"%llx\",\"capacity\":%d,\"count\":%d,\"allocator_vt_rva\":\"%llx\",\"allocate_rva\":\"%llx\",\"release_rva\":\"%llx\"},\"texts\":[",
        (unsigned long long)result.document,result.document_flags,result.alpha[0],result.alpha[1],result.back_hidden?"true":"false",result.back_length,
        (unsigned long long)result.queue,result.capacity,result.queued,(unsigned long long)(result.allocator_vt-module_base),(unsigned long long)(result.allocate-module_base),(unsigned long long)(result.release-module_base));
        for(unsigned i=0;i<result.count;++i){const CmText *t=&result.text[i];if(i)printf(",");
            printf("{\"address\":\"%llx\",\"parent\":\"%llx\",\"children\":%u,\"flags\":%u,\"flags408\":%u,\"early_present\":[%u,%u,%u],\"controller_present\":%u,\"material\":\"%llx\",\"material_vt_rva\":\"%llx\"}",
                (unsigned long long)t->address,(unsigned long long)t->parent,t->children,t->flags,t->flags408,!!t->early[0],!!t->early[1],!!t->early[2],!!t->controller,
                (unsigned long long)t->material,(unsigned long long)(t->material_vt?t->material_vt-module_base:0));}printf("],\"omitted_nodes\":%u,\"first_omitted_vt_rva\":\"%llx\",\"full_subtree_coverage\":false",result.omitted,(unsigned long long)(result.omitted_vt?result.omitted_vt-module_base:0));}
    printf("}\n");if(process_handle)CloseHandle(process_handle);return code;
}
#else
int main(void){
    (void)&rds_read_u64_stride;CmResult result;static unsigned char cache[0x170];
    setup();ZeroMemory(cache,sizeof(cache));f_u64(f_context,0xC8,(uintptr_t)cache);
    f_u64(cache,0x168,module_base+0xEC427A8u);
    CHECK(cm_capture(&result));CHECK(result.count==1 && result.text[0].address==f_node(42));CHECK(result.capacity==0 && result.queued==0);CHECK(!private_reads);
    setup();f_u64(f_context,0xC8,(uintptr_t)cache);f_u64(f_nodes[42],0xD0,1);
    CHECK(!cm_capture(&result));CHECK(zeroed(&result,sizeof(result)));CHECK(!private_reads);
    setup();f_u64(f_nodes[42],0,module_base+0x10u);CHECK(!cm_capture(&result));CHECK(zeroed(&result,sizeof(result)));CHECK(!private_reads);
    setup();f_children[41][0]=f_node(41);CHECK(!cm_capture(&result));CHECK(zeroed(&result,sizeof(result)));CHECK(!private_reads);
    setup();f_u64(f_context,0xC8,(uintptr_t)cache);cm_allocator_reads=0;cm_mutate_allocator=1;
    CHECK(!cm_capture(&result));CHECK(zeroed(&result,sizeof(result)));CHECK(!private_reads);
        setup();f_u64(f_context,0xC8,(uintptr_t)cache);cm_mutate_allocator=0;f_u64(f_nodes[44],0,module_base+0x10u);f_link(41,44);
    CHECK(cm_capture(&result));CHECK(result.count==1 && result.omitted==1);CHECK(!private_reads);
    printf("PASS compat_db67_credits_metadata checks=%u private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0\n",checks);return 0;
}
#endif
