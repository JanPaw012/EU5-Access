/* One narrow, read-only snapshot. No native EU5 calls, hooks or writes. */
#define main previous_probe_main
#include "tool_dialog_probe.c"
#undef main
int main(int argc,char **argv) {
    BOOL credits=argc==4 && !strcmp(argv[3],"--credits");
    if(argc!=3 && !credits) return 1;
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10); ULONGLONG expected=strtoull(argv[2],NULL,10);
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    FILETIME created,ended,kernel,user;
    if(!target_handle || !GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) return 2;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    MODULEENTRY32W module={0}; module.dwSize=sizeof(module);
    if(snapshot==INVALID_HANDLE_VALUE || !Module32FirstW(snapshot,&module) || _wcsicmp(module.szModule,L"eu5.exe")) return 3;
    target_base=(uintptr_t)module.modBaseAddr; CloseHandle(snapshot);
    if(!exact_game_hash()) return 4;
    Menu menu={0}; Tester tester; LoadingProbe loading={0}; BOOL empty;
    if(discover_context(&menu,&tester,&loading,&empty,FALSE)!=DISCOVERY_MENU) return 5;
    WCHAR labels[MENU_COUNT][64],account_labels[3][64]; MenuAccount account={0};
    if(read_menu(&menu,labels)!=CONTEXT_MENU) return 6;
    BOOL account_ready=menu_account_discover(menu.panel,&account) && menu_account_read(&account,account_labels);
    printf("MENU_READ_ONLY pid=%lu creation=%llu base=%llx panel=%llx\n",(unsigned long)pid,
           (unsigned long long)expected,(unsigned long long)target_base,(unsigned long long)menu.panel);
    if(credits) {
        CreditsTarget target; MenuActionBinding binding; ActivationRequest request={0};
        BOOL resolved=credits_snapshot(&menu,&target,TRUE);
        request.menu=menu; request.credits_back=TRUE; request.credits_view=target.view;
        request.tester.ok_button=target.button; wcscpy(request.label,L"Wstecz");
        printf("CREDITS_BINDING snapshot=%d state=%d view=%llx button=%llx inner=%llx\n",resolved,
            resolved && menu_action_state(&request,&binding),(unsigned long long)target.view,
            (unsigned long long)target.button,(unsigned long long)target.inner);
        if(resolved) {
            uintptr_t ctx,root,special,other=0;
            printf("CREDITS_SURFACE ready=%d\n",native_surface(&menu,target.view,target.button,target.inner,&ctx,&root,&special));
            printf("CREDITS_ROOT ctx=%llx root=%llx special=%llx special_name=%d\n",(unsigned long long)ctx,
                (unsigned long long)root,(unsigned long long)special,object_name_is(special,"_tooltip_root_"));
            printf("PICKER_TREES root=%d special=%d\n",menu_pick_tree(root,ctx),menu_pick_tree(special,ctx));
            read_exact(menu.panel+0xE0,&other,8);
            printf("MENU_CONTEXT at=%llx distinct=%d\n",(unsigned long long)other,other!=ctx);
            const unsigned ps[5]={0x118,0x120,0x130,0x148,0x150},cs[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
            for(unsigned i=0;i<5;++i) {
                uintptr_t p=0; unsigned n=0; read_exact(other+ps[i],&p,8); read_exact(other+cs[i],&n,4);
                printf("OTHER_CONTEXT pointer%x=%llx known=%d count%x=%u\n",ps[i],(unsigned long long)p,menu_focus_known(&menu,p),cs[i],n);
            }
            unsigned char e8=0,ec=0,f8=0; unsigned mask=0;
            read_exact(target.button+0x8E8,&e8,1); read_exact(target.button+0x8EC,&ec,1);
            read_exact(target.button+0x8F8,&f8,1); read_exact(target.button+0x8F0,&mask,4);
            printf("BACK_STATE E8=%x EC=%x F8=%x mask=%x\n",e8,ec,f8,mask);
            const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
            for(unsigned i=0;i<6;++i) { unsigned total=0; printf("BACK_LIST offset=%x valid=%d\n",groups[i],menu_action_list(target.button+groups[i],&total)); }
            uintptr_t at=target.button,manager=0,single=0,confirm=0,pending=0,before=0;
            for(unsigned i=0;i<16 && at;++i) {
                uintptr_t parent=0,ownerctx=0; unsigned flags=0; float alpha[2]={0};
                read_exact(at+0xF0,&parent,8); read_exact(at+0xE0,&ownerctx,8);
                read_exact(at+0xD8,&flags,4); read_exact(at+0x110,alpha,8);
                printf("BACK_PARENT depth=%u at=%llx flags=%x alpha=%g,%g ctx_match=%d link=%d\n",i,
                    (unsigned long long)at,flags,alpha[0],alpha[1],ownerctx==ctx,!parent || linked_child(parent,at));
                at=parent;
            }
            read_exact(target.button+0xA00,&manager,8); read_exact(manager+0x88,&single,8);
            read_exact(manager+0x10,&confirm,8); read_exact(manager+0x170,&pending,8); read_exact(manager+0x130,&before,8);
            printf("BACK_MANAGER at=%llx single=%llx confirm=%llx pending=%llx before=%llx\n",
                (unsigned long long)manager,(unsigned long long)single,(unsigned long long)confirm,
                (unsigned long long)pending,(unsigned long long)before);
            const uintptr_t models[2]={single,confirm};
            for(unsigned i=0;i<2;++i) if(models[i]) {
                uintptr_t vt=0,owner=0; read_exact(models[i],&vt,8); read_exact(models[i]+0x10,&owner,8);
                printf("BACK_MODEL mode=%u vt_rva=%llx owner_match=%d\n",i,(unsigned long long)(vt-target_base),owner==target.button);
                const unsigned slots[6]={0x80,0x90,0x98,0xD8,0xE0,0xE8};
                for(unsigned j=0;j<6;++j) { uintptr_t f=0; read_exact(vt+slots[j],&f,8); printf("BACK_SLOT offset=%x rva=%llx code=%d\n",slots[j],(unsigned long long)(f-target_base),ok_game_code(f)); }
            }
            CloseHandle(target_handle); return 0;
        }
        GuiTreeNode nodes[2048]; unsigned head=0,tail=0;
        for(unsigned i=0;i<menu.found.tool_dialog_count;++i) nodes[tail++]=(GuiTreeNode){menu.found.tool_dialogs[i].parent,0,0};
        while(head<tail) {
            GuiTreeNode node=nodes[head++]; uintptr_t children[256],vt=0,parent=0,context=0; uint32_t count,flags=0; float alpha[2]={0};
            read_exact(node.address,&vt,8); read_exact(node.address+0xD8,&flags,4);
            BOOL target=object_name_is(node.address,"JominiFrontEndCreditsView");
            if(target) {
                printf("CREDITS_VIEW address=%llx vt_rva=%llx flags=%x\n",(unsigned long long)node.address,(unsigned long long)(vt-target_base),flags);
                uintptr_t at=node.address,ctx=0; read_exact(at+0xE0,&ctx,8);
                for(unsigned i=0;i<16 && at;++i) {
                    uintptr_t par=0,value=0; uint32_t bits=0; float a[2]={0};
                    read_exact(at,&value,8); read_exact(at+0xF0,&par,8); read_exact(at+0xD8,&bits,4); read_exact(at+0x110,a,8);
                    printf(" ANCESTOR depth=%u at=%llx vt_rva=%llx flags=%x alpha=%g,%g layer=%d root=%d\n",i,(unsigned long long)at,
                        (unsigned long long)(value-target_base),bits,a[0],a[1],object_name_is(at,"_layer_"),object_name_is(at,"_root_")); at=par;
                }
                const unsigned offsets[7]={0xD8,0xE0,0x118,0x120,0x130,0x148,0x150};
                for(unsigned i=0;i<7;++i) { uintptr_t pointer=0; read_exact(ctx+offsets[i],&pointer,8); printf(" CONTEXT pointer%x=%llx\n",offsets[i],(unsigned long long)pointer); }
                const unsigned counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
                for(unsigned i=0;i<5;++i) { unsigned count=0; read_exact(ctx+counts[i],&count,4); printf(" CONTEXT count%x=%u\n",counts[i],count); }
                nodes[head-1].depth=100; node.depth=100;
            }
            if(node.depth>=100) {
                read_exact(node.address+0xF0,&parent,8); read_exact(node.address+0xE0,&context,8); read_exact(node.address+0x110,alpha,8);
                printf(" NODE depth=%u address=%llx vt_rva=%llx flags=%x alpha=%g,%g parent=%llx context=%llx back=%d\n",node.depth,
                       (unsigned long long)node.address,(unsigned long long)(vt-target_base),flags,alpha[0],alpha[1],
                       (unsigned long long)parent,(unsigned long long)context,object_name_is(node.address,"back_button"));
                if(vt==target_base+TEXT_VTABLE_RVA) {
                    WCHAR text[64]={0}; if(menu_info_stable_text(node.address,text)) printf(" TEXT %ls owner=%llx\n",text,(unsigned long long)owning_button(node.address,target_base+BUTTON_VTABLE_RVA));
                }
                if(vt==target_base+BUTTON_VTABLE_RVA) {
                    uintptr_t manager=0,model=0,owner=0,modelvt=0; uint32_t index=0;
                    read_exact(node.address+0xA00,&manager,8); read_exact(manager+0x88,&model,8);
                    read_exact(model,&modelvt,8); read_exact(model+0x10,&owner,8); read_exact(model+0x18,&index,4);
                    printf(" ACTION manager=%llx single=%llx model_vt_rva=%llx owner=%llx index=%u\n",
                        (unsigned long long)manager,(unsigned long long)model,(unsigned long long)(modelvt-target_base),(unsigned long long)owner,index);
                }
            }
            if(!gui_tree_children(node.address,children,&count)) {
                printf("TREE_REJECT address=%llx reason=child_links head=%u tail=%u\n",(unsigned long long)node.address,head,tail);
                return 7;
            }
            if(tail+count>2048) {
                printf("TREE_REJECT address=%llx reason=limit head=%u tail=%u count=%u\n",(unsigned long long)node.address,head,tail,count);
                return 7;
            }
            if(node.depth>=116 || (node.depth<100 && node.depth>=32)) continue;
            for(unsigned i=0;i<count;++i) {
                for(unsigned j=0;j<tail;++j) if(nodes[j].address==children[i]) return 8;
                nodes[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
            }
        }
        CloseHandle(target_handle); return 0;
    }
    uintptr_t context,root,special;
    printf("SURFACE ready=%d\n",menu_native_surface(&menu,&context,&root,&special));
    printf("CONTEXT at=%llx root=%llx special=%llx root_name=%d special_name=%d\n",(unsigned long long)context,
           (unsigned long long)root,(unsigned long long)special,object_name_is(root,"_root_"),object_name_is(special,"_tooltip_root_"));
    const unsigned pointers[5]={0x118,0x120,0x130,0x148,0x150},counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned i=0;i<5;++i) {
        uintptr_t pointer=0; uint32_t count=0;
        read_exact(context+pointers[i],&pointer,8); read_exact(context+counts[i],&count,4);
        printf(" CONTEXT pointer%x=%llx count%x=%u\n",pointers[i],(unsigned long long)pointer,counts[i],count);
    }
    for(unsigned id=0;id<16;++id) {
        uintptr_t button;
        if(!menu_entry_button(&menu,account_ready?&account:NULL,id,&button)) continue;
        ActivationRequest request={0}; MenuActionBinding binding;
        request.menu=menu; request.account=account; request.entry_id=id; request.tester.ok_button=button;
        wcscpy(request.label,id<MENU_COUNT?labels[id]:account_labels[id==14?1:2]);
        uintptr_t manager=0,single=0,confirm=0; unsigned char state[3]={0}; uint32_t flags=0,mask=0;
        read_exact(button+0xA00,&manager,8); read_exact(manager+0x88,&single,8); read_exact(manager+0x10,&confirm,8);
        read_exact(button+0x8E8,&state[0],1); read_exact(button+0x8EC,&state[1],1); read_exact(button+0x8F8,&state[2],1);
        read_exact(button+0xD8,&flags,4); read_exact(button+0x8F0,&mask,4);
        printf("BUTTON id=%u address=%llx state_ok=%d flags=%x E8=%x EC=%x F8=%x mask=%x manager=%llx single=%llx confirm=%llx\n",
            id,(unsigned long long)button,menu_action_state(&request,&binding),flags,state[0],state[1],state[2],mask,
            (unsigned long long)manager,(unsigned long long)single,(unsigned long long)confirm);
        uintptr_t at=button;
        for(unsigned i=0;i<32 && at;++i) {
            uintptr_t parent=0,ctx=0; float alpha[2]={0}; uint32_t bits=0;
            read_exact(at+0xD8,&bits,4); read_exact(at+0x110,alpha,8); read_exact(at+0xE0,&ctx,8); read_exact(at+0xF0,&parent,8);
            printf(" PARENT depth=%u at=%llx flags=%x alpha=%g,%g context=%llx parent=%llx\n",i,(unsigned long long)at,bits,
                alpha[0],alpha[1],(unsigned long long)ctx,(unsigned long long)parent); at=parent;
        }
        const unsigned groups[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
        for(unsigned i=0;i<6;++i) {
            unsigned char block[32]={0}; unsigned total=0;
            read_exact(button+groups[i],block,32);
            int32_t capacity,count,iter,end; uintptr_t array;
            memcpy(&array,block,8); memcpy(&capacity,block+8,4); memcpy(&count,block+12,4); memcpy(&iter,block+24,4); memcpy(&end,block+28,4);
            printf(" LIST offset=%x valid=%d array=%llx capacity=%d count=%d iterator=%d end=%d\n",groups[i],
                menu_action_list(button+groups[i],&total),(unsigned long long)array,capacity,count,iter,end);
        }
        const uintptr_t models[2]={single,confirm};
        for(unsigned i=0;i<2;++i) if(models[i]) {
            uintptr_t vt=0,function=0; read_exact(models[i],&vt,8);
            printf(" MODEL mode=%u at=%llx vt_rva=%llx",i,(unsigned long long)models[i],(unsigned long long)(vt-target_base));
            const unsigned slots[6]={0x80,0x90,0x98,0xD8,0xE0,0xE8};
            for(unsigned j=0;j<6;++j) { read_exact(vt+slots[j],&function,8); printf(" slot%x=%llx/code%d",slots[j],(unsigned long long)(function-target_base),ok_game_code(function)); }
            printf("\n");
        }
        uintptr_t before=0,pending=0; uint32_t action_context=0;
        read_exact(manager+0x130,&before,8); read_exact(manager+0x170,&pending,8); read_exact(manager+0xA0,&action_context,4);
        printf(" MANAGER before=%llx pending=%llx context=%u\n",(unsigned long long)before,(unsigned long long)pending,action_context);
    }
    CloseHandle(target_handle); return 0;
}
