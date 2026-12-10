/* Exact production route readers. Metadata only; no native calls or input. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
int main(int argc,char **argv) {
    if(argc!=3 && argc!=4) return 1;
    BOOL frontend=argc==4 && !strcmp(argv[3],"--frontend");
    if(argc==4 && !frontend) return 1;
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
    NgSessionIdentity session={0};NgLobbyProof proof={0};
    BOOL prepared=ng_session_identity(&session),ready=ng_lobby_ready(&proof),front=ng_frontend_identity();
    printf("NG_ROUTE_PRODUCTION pid=%lu creation=%llu exact_exe=1 prepared=%d lobby_ready=%d frontend=%d native_calls=0 payloads_logged=0\n",pid,expected,prepared,ready,front);
    if(prepared && !ready) {
        uintptr_t model=0,owner=0,layer=0,root=0,context=0,context_root=0,back=0;
        uint32_t modal=UINT32_MAX,type=0;NgLobbyNode n[3];NgLobbyChildren children;
        BOOL pointer=read_exact(session.handler+0x10,&model,8),typed=pointer && ach_vt(model,0x647BAA0u),
            secondary=typed && ach_vt(model+0x10,0x647C570u),name=typed && ach_pdx_equals(model+0x40,"lobbyview");
        BOOL backlink=typed && read_exact(model+0x60,&back,8) && back==session.handler;
        BOOL owned=typed && read_exact(model+0x28,&owner,8),nodes=owned && ng_lobby_node(owner,UBER_WIDGET_VTABLE_RVA,"lobbyview",0x6020u,&n[0]);
        if(nodes) {layer=n[0].parent;context=n[0].context;}
        BOOL layer_ok=nodes && ng_lobby_node(layer,WIDGET_VTABLE_RVA,"_layer_",0x4120u,&n[1]);
        if(layer_ok) root=n[1].parent;
        BOOL root_ok=layer_ok && ng_lobby_node(root,WIDGET_VTABLE_RVA,"_root_",0x4120u,&n[2]);
        BOOL ctx=root_ok && read_exact(context+0xD8,&context_root,8) && context_root==root;
        BOOL modal_read=ctx && read_exact(context+0x2CC,&modal,4);
        BOOL siblings=layer_ok && ng_lobby_children(layer,owner,&children),root_children=root_ok && ng_lobby_children(root,layer,&children);
        Found roots={0};BOOL found=discover_gui_dialogs_from_roots(&roots),matched=found && gui_roots_match_found(&roots),empty=found && tool_dialogs_empty(&roots);
        NgLobbyProof record={0};record.owner=owner;record.model=model;
        BOOL type_read=read_exact(target_base+0x8432B6Cu,&type,4);record.type=type;
        BOOL records=owned && type_read && ng_lobby_record(&record);
        uintptr_t windows=0,top=0,focus=0;int32_t count=0;
        BOOL modal_vector=ctx && ach_vector(context+0x2C0,32,8,&windows,&count) &&
            count==1 && read_exact(windows,&top,8);
        BOOL focus_read=ctx && read_exact(context+0x110,&focus,8);
        char modal_name[129]={0},modal_repeat[129]={0};unsigned modal_length=0;
        uintptr_t modal_vt=0,modal_parent=0,modal_context=0;uint32_t modal_flags=0;
        BOOL modal_metadata=modal_vector && read_exact(top,&modal_vt,8) &&
            read_exact(top+0xF0,&modal_parent,8) && read_exact(top+0xE0,&modal_context,8) &&
            read_exact(top+0xD8,&modal_flags,4) && pdx_read_utf8(top+0x198,modal_name,modal_repeat,128,&modal_length);
        printf("NG_MODAL_WIDGET metadata=%d name=%s vt_rva=%llx flags=%x parent=%llx same_context=%d\n",
            modal_metadata,modal_metadata?modal_name:"unread",(unsigned long long)(modal_vt?modal_vt-target_base:0),
            modal_flags&0xFFFFFu,(unsigned long long)modal_parent,modal_context==context);
        printf("NG_ROUTE_MODAL vector=%d count=%d top=%llx owner=%llx top_is_owner=%d focus_read=%d focus=%llx focus_is_owner=%d\n",
            modal_vector,count,(unsigned long long)top,(unsigned long long)owner,top==owner,focus_read,(unsigned long long)focus,focus==owner);
        printf("NG_ROUTE_DIAG phase=%u typed=%d secondary=%d name=%d backlink=%d owned=%d nodes=%d layer=%d root=%d context_root=%d modal_read=%d modal_count=%u siblings=%d root_children=%d roots=%d root_match=%d tools=%u tools_empty=%d records=%d\n",
            session.phase,typed,secondary,name,backlink,owned,nodes,layer_ok,root_ok,ctx,modal_read,modal,siblings,root_children,found,matched,roots.tool_dialog_count,empty,records);
    }
    if(ready) printf("NG_LOBBY model=%llx owner=%llx context=%llx root=%llx phase=%u modal_count=%u records=%u layer_children=%u root_children=%u type=%u\n",
        (unsigned long long)proof.model,(unsigned long long)proof.owner,(unsigned long long)proof.context,
        (unsigned long long)proof.root,proof.session.phase,proof.modal_count,proof.records.count,
        proof.layer_children.count,proof.root_children.count,proof.type);
    BOOL live=WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("NG_ROUTE_END live=%d expected=%s\n",live,frontend?"frontend":"lobby");
    CloseHandle(target_handle);target_handle=NULL;
    return live && (frontend?front && !prepared && !ready:ready && prepared && !front)?0:5;
}
