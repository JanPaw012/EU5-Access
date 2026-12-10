/* Exact production readers/bindings, metadata only. No game method/input. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
int main(int argc,char **argv) {
    if(argc!=3) return 1;
    char *end;unsigned long pid=strtoul(argv[1],&end,10);if(!pid || *end) return 1;
    ULONGLONG expected=_strtoui64(argv[2],&end,10);if(!expected || *end) return 1;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle) return 2;
    FILETIME created,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) return 2;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(snap==INVALID_HANDLE_VALUE) return 3;
    MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);
    BOOL matched=Module32FirstW(snap,&mod) && !_wcsicmp(mod.szModule,L"eu5.exe");CloseHandle(snap);
    if(!matched) return 3;target_base=(uintptr_t)mod.modBaseAddr;
    if(!exact_game_hash()) return 4;
    Menu menu={0};uintptr_t login=0;unsigned logins=0;
    BOOL roots=login_state_roots(&menu,&login,&logins),built=roots && build_menu_from_found(&menu);
    printf("NR_PRODUCTION pid=%lu creation=%llu exact_exe=1 roots=%d menu_built=%d native_calls=0 payloads_logged=0\n",pid,expected,roots,built);
    if(!built) return 5;
    uintptr_t view=0;BOOL found=nr_find_checked(&menu,&view);NewGameRecommendedDocument *document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*document));
    if(!document) return 6;
    BOOL loaded=found && view && nr_document_load(&menu,view,document);
    printf("NR_GRAPH found=%d view=%llx loaded=%d model=%llx selected_index=%d count=%u\n",found,
        (unsigned long long)view,loaded,(unsigned long long)document->model.address,document->model.selected_index,document->count);
    BOOL all=loaded,formatted=loaded;
    if(loaded) for(unsigned i=0;i<document->count;++i) {
        NewGameRecommendedItem item=document->item[i];WCHAR text[MAX_TESTER_SPEECH];
        BOOL text_ok=nr_format(document,i,text),bound=TRUE;
        if(item.kind<=NR_BACK) bound=nr_button_binding(&document->layout,&document->model,item.kind,item.index);
        printf("NR_ITEM position=%u kind=%u index=%u formatted=%d length=%zu binding=%d\n",i,item.kind,item.index,text_ok,text_ok?wcslen(text):0u,bound);
        if(item.kind==NR_NAME && !text_ok) {
            WCHAR public_name[512]={0};BOOL raw_name=ca_widget_text(document->layout.selected_name,public_name,512,TRUE);
            printf("NR_PUBLIC_NAME_DIAG widget=%llx readable=%d length=%zu utf16_prefix=",
                (unsigned long long)document->layout.selected_name,raw_name,raw_name?wcslen(public_name):0u);
            if(raw_name) for(unsigned q=0;public_name[q] && q<96;++q) printf("%04x,",(unsigned)public_name[q]);
            printf("\n");SecureZeroMemory(public_name,sizeof(public_name));
        }
        all=all && bound;formatted=formatted && text_ok;SecureZeroMemory(text,sizeof(text));
    }
    uintptr_t context=0,root=0,special=0;
    BOOL surface=loaded && native_surface(&menu,view,document->layout.back,view,&context,&root,&special);
    BOOL other=surface && credits_other_contexts(&menu,context);
    BOOL stable=gui_roots_match_found(&menu.found) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    if(loaded && (!all || !formatted)) {
        uintptr_t button[2]={document->layout.any,document->layout.play},caption[2]={document->layout.any_caption,document->layout.play_caption};
        for(unsigned k=0;k<2;++k) {
            uint32_t flags=0;uintptr_t actions=0,side=0;char event[65]={0},again[65]={0};unsigned length=0;
            BOOL audio=read_exact(button[k]+0xA08,&actions,8) && read_exact(actions+0xC0,&side,8) &&
                ach_vt(side,0x658E930u) && pdx_read_utf8(side+8,event,again,64,&length);
            read_exact(caption[k]+0xD8,&flags,4);
            printf("NR_DIAG kind=%u button=%llx caption=%llx caption_flags=%x chain=%d audio_read=%d public_gui_audio_event=%s\n",
                k?NR_PLAY:NR_ANY,(unsigned long long)button[k],(unsigned long long)caption[k],flags&0xFFFFFu,
                credits_parent_chain(caption[k],document->layout.context,document->layout.root,TRUE),audio,audio?event:"unreadable");
            uintptr_t children[256];uint32_t count=0;
            if(gui_tree_children(button[k],children,&count)) for(unsigned j=0;j<count;++j) {
                uint32_t child_flags=0;unsigned text_length=0;uintptr_t vt=0;char public_text[129]={0},public_again[129]={0};
                read_exact(children[j],&vt,8);read_exact(children[j]+0xD8,&child_flags,4);
                if(vt==target_base+TEXT_VTABLE_RVA) pdx_read_utf8(children[j]+0x3C8,public_text,public_again,128,&text_length);
                printf("NR_DIAG_CHILD kind=%u index=%u widget=%llx vt_rva=%llx flags=%x text_length_header=%u\n",
                    k?NR_PLAY:NR_ANY,j,(unsigned long long)children[j],(unsigned long long)(vt?vt-target_base:0),child_flags&0xFFFFFu,text_length);
                if(vt==target_base+TESTER_ROW_VTABLE_RVA) {
                    uintptr_t row_children[256];uint32_t row_count=0;
                    if(gui_tree_children(children[j],row_children,&row_count)) for(unsigned q=0;q<row_count;++q) {
                        uintptr_t row_vt=0;unsigned row_length=0;read_exact(row_children[q],&row_vt,8);
                        if(row_vt==target_base+TEXT_VTABLE_RVA) pdx_read_utf8(row_children[q]+0x3C8,public_text,public_again,128,&row_length);
                        printf("NR_DIAG_ROW kind=%u row_index=%u count=%u index=%u widget=%llx vt_rva=%llx text_length=%u\n",
                            k?NR_PLAY:NR_ANY,j,row_count,q,(unsigned long long)row_children[q],(unsigned long long)(row_vt?row_vt-target_base:0),row_length);
                    }
                }
            }
        }
    }
    printf("NR_END stable=%d surface=%d other_contexts=%d all_bindings=%d all_formats=%d native_calls=0\n",stable,surface,other,all,formatted);
    SecureZeroMemory(document,sizeof(*document));HeapFree(GetProcessHeap(),0,document);CloseHandle(target_handle);target_handle=NULL;
    return loaded && stable && surface && other && all && formatted?0:6;
}
