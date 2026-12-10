/* Adaptive metadata-only pass: frontend view is beside its load placeholder.
 * Reuses bounded structural helpers; no native calls or text payloads. */
#define LOAD_GAME_PROBE_TREE_ONLY
#include "load_game_probe.c"

static BOOL ld_outer_models(uintptr_t widget) {
    uintptr_t data,array; int32_t count;
    if(!read_exact(widget+0xE8,&data,8) || !data || !ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t record=array+64u*(unsigned)i,model,vt; unsigned char tag; uint32_t type;
        if(!read_exact(record,&model,8) || !read_exact(record+0x30,&tag,1) ||
           !read_exact(record+0x38,&type,4)) return FALSE;
        if(tag!=1 || !model || !read_exact(model,&vt,8)) continue;
        if(vt==target_base+0x642C8D0u && (type==1170 || type==1171)) {
            uintptr_t owner,groups; int32_t n; unsigned char pending;
            if(!ach_vt(model+0x10,0x642C898u) || !read_exact(model+0x28,&owner,8) ||
               !ach_vector(model+0x168,1024,8,&groups,&n) || !read_exact(model+0x18B,&pending,1) || pending>1) return FALSE;
            printf("LOAD_LIST_METADATA model=%llx owner=%llx groups=%llx count=%d pending=%u type=%u native_calls=0\n",
                (unsigned long long)model,(unsigned long long)owner,(unsigned long long)groups,n,pending,type);
        } else if(vt==target_base+0x6328FF8u && type==406) {
            uintptr_t owner,manager,container,list;
            if(!ach_vt(model+0x10,0x6329CD0u) || !read_exact(model+0x28,&owner,8) ||
               !read_exact(model+0x60,&manager,8) || !read_exact(model+0x68,&container,8) ||
               !read_exact(model+0x70,&list,8)) return FALSE;
            printf("LOAD_FRONTEND_METADATA model=%llx owner=%llx manager=%llx container=%llx list=%llx type=%u native_calls=0\n",
                (unsigned long long)model,(unsigned long long)owner,(unsigned long long)manager,
                (unsigned long long)container,(unsigned long long)list,type);
        }
    }
    return TRUE;
}
int main(int argc,char **argv) {
    ULONGLONG pid=0,creation=0; int result=1;
    if(argc!=3 || !load_probe_number(argv[1],UINT32_MAX,&pid) || !load_probe_number(argv[2],UINT64_MAX,&creation)) return 1;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle) return 2;
    if(!load_probe_same_process(creation)) {result=2;goto done;}
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(snap==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);
    BOOL module=Module32FirstW(snap,&mod) && !_wcsicmp(mod.szModule,L"eu5.exe");CloseHandle(snap);
    if(!module) {result=3;goto done;}target_base=(uintptr_t)mod.modBaseAddr;load_probe_image_size=mod.modBaseSize;
    if(!exact_game_hash()) {result=4;goto done;}
    printf("LOAD_OUTER_READ_ONLY pid=%llu creation=%llu exact_exe=1 native_calls=0 payloads=0\n",pid,creation);
    Menu menu={0};uintptr_t login=0;unsigned logins=0;
    if(!login_state_roots(&menu,&login,&logins)) {result=5;goto done;}
    unsigned views=0,total=0;
    for(unsigned r=0;r<menu.found.tool_dialog_count;++r) {
        uintptr_t root=menu.found.tool_dialogs[r].parent,layers[256];uint32_t count;
        if(!gui_tree_children(root,layers,&count)) {result=6;goto done;}
        for(unsigned l=0;l<count;++l) if(object_name_is(layers[l],"_layer_")) {
            uintptr_t children[256];uint32_t n;
            if(!gui_tree_children(layers[l],children,&n)) {result=6;goto done;}
            for(unsigned i=0;i<n;++i) {
                uintptr_t vt;uint32_t flags;
                if(!read_exact(children[i],&vt,8) || !read_exact(children[i]+0xD8,&flags,4)) {result=6;goto done;}
                BOOL match=object_name_is(children[i],"mainmenu_load");
                printf("LOAD_LAYER_CHILD root=%llx layer=%llx at=%llx vt_rva=%llx flags=%x name=%s load_match=%d\n",
                    (unsigned long long)root,(unsigned long long)layers[l],(unsigned long long)children[i],
                    (unsigned long long)load_probe_rva(vt),flags&0xFFFFFu,load_probe_name(children[i]),match);
                if(match) {
                    uintptr_t ctx,actualroot;unsigned nodes;
                    ++views;
                    if(!load_probe_parents(children[i],&actualroot,&ctx) || !load_probe_tree(children[i],layers[l],&nodes) ||
                       !ld_outer_models(children[i])) {result=7;goto done;}
                    total+=nodes;
                }
            }
        }
    }
    /* Inspect known placeholder's typed owner only, not arbitrary GUI payload. */
    uintptr_t placeholder,layer;unsigned matches;
    if(!load_probe_find(&menu,&placeholder,&layer,&matches) || matches!=1 || !ld_outer_models(placeholder)) {result=8;goto done;}
    BOOL stable=gui_roots_match_found(&menu.found) && load_probe_same_process(creation);
    printf("LOAD_OUTER_END views=%u nodes=%u stable=%d native_calls=0 payloads=0\n",views,total,stable);
    result=stable?0:9;
done:CloseHandle(target_handle);target_handle=NULL;return result;
}
