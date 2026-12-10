/* One-shot read-only metadata of the active playset warning. No payloads,
 * game calls, debugger, keyboard input or target writes. */
#define DLC_MODS_PROBE_TREE_ONLY
#include "dlc_mods_probe.c"
int main(int argc,char **argv) {
    BOOL production=argc==4 && !strcmp(argv[3],"--production");
    if(argc!=3 && !production)return 1;
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10);
    ULONGLONG expected=strtoull(argv[2],NULL,10);
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    FILETIME c,e,k,u;
    if(!target_handle || !GetProcessTimes(target_handle,&c,&e,&k,&u) ||
       (((ULONGLONG)c.dwHighDateTime<<32)|c.dwLowDateTime)!=expected)return 2;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);
    BOOL valid=snap!=INVALID_HANDLE_VALUE && Module32FirstW(snap,&mod) && !_wcsicmp(mod.szModule,L"eu5.exe");
    if(snap!=INVALID_HANDLE_VALUE)CloseHandle(snap);
    if(!valid)return 3;target_base=(uintptr_t)mod.modBaseAddr;
    if(!exact_game_hash())return 4;
    Found found={0};
    if(!discover_gui_dialogs_from_roots(&found) || !gui_roots_match_found(&found))return 5;
    if(production) {
        Menu menu={0};uintptr_t login=0;unsigned logins=0;
        if(!login_state_roots(&menu,&login,&logins) || !resolve_achievements_window(&menu.found) ||
           !build_menu_from_found(&menu))return 5;
        DlcModsSnapshot source={0};DlcWarningLayout l={0},full={0};
        uintptr_t active=dw_find(&menu),context=0,root=0,special=0;
        BOOL source_ok=dm_snapshot(&menu,&source);
        BOOL model_ok=active && source_ok && dw_model_at(active,&source,&l);
        BOOL public_ok=FALSE,modal_ok=FALSE;
        if(model_ok) {
            read_exact(active+0xE0,&l.context,8);read_exact(l.context+0xD8,&l.root,8);read_exact(active+0xF0,&l.parent,8);
            uint32_t flags=0;char parent_name[129]={0},root_name[129]={0},again_name[129]={0};unsigned name_length=0;
            read_exact(active+0xD8,&flags,4);
            pdx_read_utf8(l.parent+0x198,parent_name,again_name,128,&name_length);
            pdx_read_utf8(l.root+0x198,root_name,again_name,128,&name_length);
            printf("WARNING_ANCESTORS flags=%x parent_vt=%d parent_name=%s root_name=%s root_link=%d window_link=%d active_chain=%d\n",
                flags&0xFFFFFu,ach_vt(l.parent,WIDGET_VTABLE_RVA),parent_name,root_name,
                linked_child(l.root,l.parent),linked_child(l.parent,active),credits_parent_chain(active,l.context,l.root,TRUE));
            public_ok=dw_public_layout(&l);modal_ok=public_ok && dw_modal_context(&l);
            printf("WARNING_LAYOUT title=%d body=%d option=%d cancel=%d ok=%d hidden=%d\n",
                !!l.title,!!l.text,!!l.option,!!l.cancel,!!l.ok,!!l.hidden_ok);
        }
        unsigned snapshot_stage=0;
        BOOL snapshot=active && dw_snapshot_diagnostic(&menu,active,&full,&snapshot_stage),surface=FALSE,guard_ok=FALSE,buttons[2]={0};
        unsigned char digest[32]={0};
        if(snapshot) {
            surface=native_surface(&menu,full.window,full.cancel,full.window,&context,&root,&special) && credits_other_contexts(&menu,context);
            guard_ok=dw_guard(&full,digest);
            for(unsigned i=0;i<2;++i) {
                ActivationRequest r={0};MenuActionBinding binding;
                r.menu_action=TRUE;r.dlc_warning_action=TRUE;r.menu=menu;r.found=menu.found;
                r.dlc_warning_window=full.window;r.dlc_warning_model=full.model;r.dlc_warning_origin=full.origin;
                r.dlc_warning_kind=i?DW_ACCEPT:DW_CANCEL;r.tester.ok_button=i?full.ok:full.cancel;
                r.dlc_mods_model=full.source.mods;r.dlc_mods_main=full.source.front_model;r.dlc_mods_window=full.source.window;
                r.confirmed=TRUE;r.dlc_warning_armed=GetTickCount();memcpy(r.dlc_warning_digest,digest,32);
                buttons[i]=menu_action_state(&r,&binding);
            }
            for(unsigned i=0;i<DW_COUNT;++i) {
                WCHAR speech[MAX_TESTER_SPEECH];char text[MAX_TESTER_SPEECH*3];
                if(dw_format(&full,i,speech) && WideCharToMultiByte(CP_UTF8,0,speech,-1,text,sizeof(text),NULL,NULL))
                    printf("WARNING_PRESENTATION i=%u value=%s\n",i,text);
            }
        }
        SecureZeroMemory(digest,32);
        BOOL stable=gui_roots_match_found(&menu.found) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
        printf("WARNING_PRODUCTION source=%d open=%d active=%llx model=%d origin=%u public=%d modal=%d snapshot=%d snapshot_stage=%u surface=%d guard=%d cancel_state=%d ok_state=%d stable=%d calls=0 payloads=0\n",
            source_ok,source.open,(unsigned long long)active,model_ok,l.origin,public_ok,modal_ok,snapshot,snapshot_stage,surface,guard_ok,buttons[0],buttons[1],stable);
        CloseHandle(target_handle);return snapshot && surface && guard_ok && buttons[0] && buttons[1] && stable?0:8;
    }
    printf("WARNING_PROBE pid=%lu creation=%llu roots=%u calls=0 payloads=0\n",(unsigned long)pid,expected,found.tool_dialog_count);
    uintptr_t seen[16]={0};unsigned count=0;BOOL measured=FALSE;
    for(unsigned i=0;i<found.tool_dialog_count;++i) {
        uintptr_t ctx=0,window=0;BOOL duplicate=FALSE;
        if(!read_exact(found.tool_dialogs[i].parent+0xE0,&ctx,8))return 6;
        for(unsigned j=0;j<count;++j)if(seen[j]==ctx)duplicate=TRUE;
        if(duplicate)continue;if(count>=16)return 6;seen[count++]=ctx;
        if(!read_exact(ctx+0x110,&window,8))return 6;
        char name[129]={0},repeat[129]={0};unsigned length=0;uintptr_t vt=0;uint32_t flags=0;
        if(window && (!read_exact(window,&vt,8) || !read_exact(window+0xD8,&flags,4) ||
            !pdx_read_utf8(window+0x198,name,repeat,128,&length)))return 6;
        printf("ACTIVE_WINDOW context=%llx at=%llx vt=%llx flags=%x name=%s\n",
            (unsigned long long)ctx,(unsigned long long)window,(unsigned long long)(vt-target_base),flags&0xFFFFFu,name);
        if(window && object_name_is(window,"playset_warning_message")) {
            if(!dm_probe_contents(window,FALSE))return 7;measured=TRUE;
            uintptr_t ancestor=window;
            for(unsigned depth=0;ancestor && depth<16;++depth){dm_probe_node(ancestor,depth);read_exact(ancestor+0xF0,&ancestor,8);}
            const unsigned state_slots[]={0x110,0x118,0x120,0x130,0x148,0x150};
            for(unsigned j=0;j<6;++j){uintptr_t pointer=0;read_exact(ctx+state_slots[j],&pointer,8);
                printf("WARNING_CONTEXT offset=%x pointer=%llx\n",state_slots[j],(unsigned long long)pointer);}
            const unsigned state_lists[]={0x2C0,0x2F0,0x308,0x2D8,0x1C0};
            for(unsigned j=0;j<5;++j){AmBindingVector list={0};BOOL sampled=am_binding_vector(ctx+state_lists[j],32,8,-1,&list);
                uintptr_t first=0;if(sampled && list.count)read_exact(list.array,&first,8);
                printf("WARNING_LAYER offset=%x valid=%d count=%d first=%llx\n",state_lists[j],sampled,list.count,(unsigned long long)first);}
            uintptr_t data=0,array=0,model=0,controller=0;int32_t records=0;uint32_t type=0;
            read_exact(target_base+0x8443EACu,&type,4);read_exact(window+0xE8,&data,8);
            if(!ach_vector(data+0x90,32,64,&array,&records))return 7;
            for(int32_t row=0;row<records;++row) {
                uint32_t t=0;unsigned char tag=0;read_exact(array+64u*row+0x38,&t,4);
                if(t==type && read_exact(array+64u*row+0x30,&tag,1) && tag==1)read_exact(array+64u*row,&model,8);
            }
            uintptr_t callbacks[2]={0},owners[2]={0},vts[2]={0};unsigned char closed=0;
            read_exact(model+0xE10,&controller,8);read_exact(model+0xCD8,&callbacks[0],8);
            read_exact(model+0xD18,&callbacks[1],8);read_exact(model+0xE08,&closed,1);
            for(unsigned b=0;b<2;++b)if(callbacks[b]){read_exact(callbacks[b],&vts[b],8);read_exact(callbacks[b]+8,&owners[b],8);}
            printf("NOTIFICATION type=%u model=%llx controller=%llx controller_vt=%d accept=%llx accept_vt=%llx accept_owner=%llx decline=%llx decline_vt=%llx closed=%u\n",
                type,(unsigned long long)model,(unsigned long long)controller,ach_vt(controller,0x650E908u),
                (unsigned long long)callbacks[0],(unsigned long long)(vts[0]-target_base),(unsigned long long)owners[0],
                (unsigned long long)callbacks[1],(unsigned long long)(vts[1]-target_base),closed);
            GuiTreeNode nodes[256];unsigned head=0,tail=1;nodes[0]=(GuiTreeNode){window,0,0};
            while(head<tail) {
                GuiTreeNode n=nodes[head++];uintptr_t children[256];uint32_t number=0;
                if(!gui_tree_children(n.address,children,&number) || tail+number>256 || n.depth>24)return 7;
                if(ach_vt(n.address,TEXT_VTABLE_RVA)) {
                    WCHAR public_text[MAX_TESTER_TEXT];char utf8[MAX_TESTER_TEXT*3];
                    if(ca_widget_text(n.address,public_text,MAX_TESTER_TEXT,FALSE) &&
                       WideCharToMultiByte(CP_UTF8,0,public_text,-1,utf8,sizeof(utf8),NULL,NULL))
                        printf("WARNING_PUBLIC i=%u at=%llx value=%s\n",head-1,(unsigned long long)n.address,utf8);
                }
                if(ach_vt(n.address,BUTTON_VTABLE_RVA)) {
                    AmBindingVector primary={0};
                    if(!am_binding_vector(n.address+0x310,2,72,-1,&primary))return 7;
                    for(int32_t b=0;b<primary.count;++b) {
                        uintptr_t cb=0,expr=0;read_exact(primary.array+72u*b+64,&cb,8);read_exact(cb+0x10,&expr,8);
                        if(ach_vt(cb,0x657D1B0u) && !dm_probe_expression(expr,head-1,0))return 7;
                    }
                }
                for(unsigned j=0;j<number;++j)nodes[tail++]=(GuiTreeNode){children[j],n.address,n.depth+1};
            }
        }
    }
    BOOL stable=gui_roots_match_found(&found) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("WARNING_END measured=%d stable=%d calls=0 payloads=0\n",measured,stable);
    CloseHandle(target_handle);return measured && stable?0:8;
}
