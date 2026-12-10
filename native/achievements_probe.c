/* Bounded read-only snapshot of the exact attached achievements window.
 * No native calls, writes, input, hooks or process-wide memory scan. */
#define main previous_probe_main
#include "tool_dialog_probe.c"
#undef main
int main(int argc,char **argv) {
    if(argc!=3 && argc!=4) return 1;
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
    Menu menu={0}; LoadingProbe loading={0};
    if(!discover_gui_from_roots(&menu.found,&loading) || !gui_roots_match_found(&menu.found) ||
       !resolve_achievements_window(&menu.found) || !build_menu_from_found(&menu) || !tool_dialogs_empty(&menu.found)) return 5;
    menu.root_snapshot=TRUE;
    uintptr_t window=menu.found.achievements.address;
    if(!window || !object_name_is(window,"achievements_window")) return 6;
    printf("ACHIEVEMENTS_READ_ONLY pid=%lu creation=%llu base=%llx window=%llx\n",(unsigned long)pid,
           (unsigned long long)expected,(unsigned long long)target_base,(unsigned long long)window);
    if(argc==4 && !strcmp(argv[3],"--integration")) {
        AchLayout layout; AchModel model; AchDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));
        uint32_t wf=0,sf=0; WCHAR ml[MENU_COUNT][64];
        read_exact(window+0xD8,&wf,4); read_exact(menu.found.settings.address+0xD8,&sf,4);
        printf("INTEGRATION window_flags=%x settings_flags=%x menu_context=%d\n",wf,sf,read_menu(&menu,ml));
        BOOL layout_ok=ach_layout(&menu,&layout);
        printf("INTEGRATION layout=%d close=%llx title=%llx tabs=%llx,%llx captions=%llx,%llx groups=%llx window=%llx\n",
            layout_ok,(unsigned long long)layout.close,(unsigned long long)layout.title,
            (unsigned long long)layout.tabs[0],(unsigned long long)layout.tabs[1],
            (unsigned long long)layout.captions[0],(unsigned long long)layout.captions[1],
            (unsigned long long)layout.groups,(unsigned long long)layout.window);
        if(layout_ok) {
            BOOL model_ok=ach_model_read(&layout,&model);
            printf("INTEGRATION model=%d address=%llx filter=%d group_count=%d\n",model_ok,(unsigned long long)model.address,model.filter,model.count);
            for(int32_t g=0;g<model.count && g<5;++g) printf("INTEGRATION group=%d title=%llx counter=%llx rows=%llx total=%d visible=%d\n",
                g,(unsigned long long)model.group[g].title,(unsigned long long)model.group[g].counter,
                (unsigned long long)model.group[g].gui_rows,model.group[g].all_count,model.group[g].visible_count);
            if(model_ok && doc) {
                BOOL loaded=ach_document_load(doc,&layout);
                printf("INTEGRATION document=%d rows=%u count=%u\n",loaded,doc->rows,doc->count);
                for(int32_t g=0;g<model.count;++g) {
                    uintptr_t first=0,second=0;
                    read_exact(model.group[g].visible,&first,8); read_exact(model.group[g].visible+8,&second,8);
                    printf("INTEGRATION model_stride_group=%d first=%llx second=%llx delta=%llu\n",g,
                        (unsigned long long)first,(unsigned long long)second,(unsigned long long)(second-first));
                    WCHAR title[64],model_title[64];
                    BOOL a=menu_info_stable_text(model.group[g].title,title),b=ach_plain_text(model.group[g].model+0x20,model_title,64);
                    printf("INTEGRATION title_group=%d gui=%d model=%d equal=%d\n",g,a,b,a && b && !wcscmp(title,model_title));
                    uintptr_t gui[256]; uint32_t gc;
                    if(!gui_tree_children(model.group[g].gui_rows,gui,&gc)) continue;
                    for(unsigned i=0;i<gc;++i) {
                        uintptr_t row=0; WCHAR n[256],d[2048]; BOOL unlocked;
                        read_exact(model.group[g].visible+i*8,&row,8);
                        BOOL rr=ach_row_read(row,n,d,&unlocked),rg=ach_row_gui(gui[i],row);
                        if(!rr || !rg) {
                            printf("INTEGRATION mismatch_group=%d row=%u model=%llx gui=%llx read=%d gui_check=%d stride=%llu\n",g,i,
                                (unsigned long long)row,(unsigned long long)gui[i],rr,rg,(unsigned long long)(row-model.group[g].all));
                            metadata_block("mismatch-gui-model",row,0x50);
                            uintptr_t ach=0,api=0,av=0,fn=0;
                            read_exact(row,&ach,8); read_exact(ach+0x10,&api,8); read_exact(api,&av,8); read_exact(av+0x28,&fn,8);
                            printf("INTEGRATION mismatch_api=%llx vt=%llx fn=%llx\n",(unsigned long long)api,
                                (unsigned long long)(av-target_base),(unsigned long long)(fn-target_base));
                            break;
                        }
                    }
                }
            }
        }
        if(doc) HeapFree(GetProcessHeap(),0,doc);
        CloseHandle(target_handle); return 0;
    }
    if(argc==4) {
        uintptr_t manager=0,table=0,context=0;
        uint32_t flags=0; read_exact(window+0xD8,&flags,4);
        printf("WINDOW_FLAGS raw=%x low20=%x hidden=%u\n",flags,flags&0xFFFFFu,(flags>>3)&1u);
        read_exact(target_base+0x8357198u,&manager,8);
        metadata_block("registered-window-manager",manager,0x100);
        if(read_exact(manager+0x60,&table,8)) {
            metadata_block("registered-model-table",table,0x100);
            for(unsigned i=0;i<0x100;i+=8) {
                uintptr_t pointer=0,vt=0;
                uintptr_t owner=0;
                if(read_exact(table+i,&pointer,8) && read_exact(pointer,&vt,8) && vt==target_base+0x642FD80u &&
                   read_exact(pointer+0x28,&owner,8) && owner==window) {
                    metadata_block("achievement-window-model",pointer,0x98);
                    uintptr_t groups=0; int32_t groups_count=0;
                    read_exact(pointer+0x60,&groups,8); read_exact(pointer+0x6C,&groups_count,4);
                    if(groups_count>0 && groups_count<=5) {
                        metadata_block("achievement-group-first",groups,0x78);
                        uintptr_t achievements=0,achievement=0,api=0,av=0,fn=0;
                        read_exact(groups+0x48,&achievements,8);
                        metadata_block("gui-achievement-first",achievements,0x50);
                        read_exact(achievements,&achievement,8);
                        metadata_block("achievement-first",achievement,0x50);
                        read_exact(achievement+0x10,&api,8); read_exact(api,&av,8); read_exact(av+0x28,&fn,8);
                        printf("UNLOCKED_API api=%llx vt=%llx fn=%llx\n",(unsigned long long)api,
                          (unsigned long long)(av-target_base),(unsigned long long)(fn-target_base));
                    }
                    break;
                }
            }
        }
        read_exact(window+0xE0,&context,8);
        metadata_block("gui-context",context+0xD8,0x90);
        uintptr_t children[256]; uint32_t count;
        if(gui_tree_children(window,children,&count) && count==2) {
            uintptr_t close_nodes[256]; uint32_t close_count;
            if(gui_tree_children(children[0],close_nodes,&close_count) && close_count==2) {
                uintptr_t action=0,model=0;
                map_fields(close_nodes[1]);
                read_exact(close_nodes[1]+0xA00,&action,8);
                metadata_block("close-action-manager",action,0x180);
                read_exact(action+0x88,&model,8);
                metadata_block("close-action-model",model,0x100);
            }
        }
        CloseHandle(target_handle); return 0;
    }
    GuiTreeNode *queue=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,8192*sizeof(*queue));
    if(!queue) return 7;
    unsigned head=0,tail=1,texts=0,buttons=0; queue[0]=(GuiTreeNode){window,0,0};
    map_fields(window);
    while(head<tail) {
        GuiTreeNode node=queue[head++]; uintptr_t children[256],vt,parent,context; uint32_t count,flags; float alpha[2];
        if(!read_exact(node.address,&vt,8) || !read_exact(node.address+0xF0,&parent,8) ||
           (node.depth && parent!=node.parent) || !read_exact(node.address+0xE0,&context,8) ||
           !read_exact(node.address+0xD8,&flags,4) || !read_exact(node.address+0x110,alpha,8) ||
           !gui_tree_children(node.address,children,&count) || tail+count>8192 || (count && node.depth>=32)) return 8;
        char name[129],repeat[129]; unsigned length;
        BOOL named=pdx_read_utf8(node.address+0x198,name,repeat,128,&length);
        printf("NODE index=%u depth=%u at=%llx parent=%llx vt=%llx flags=%x alpha=%g,%g context=%llx count=%u name=%s\n",
            head-1,node.depth,(unsigned long long)node.address,(unsigned long long)parent,
            (unsigned long long)(vt-target_base),flags,alpha[0],alpha[1],(unsigned long long)context,count,named?name:"");
        if(vt==target_base+TEXT_VTABLE_RVA) {
            WCHAR text[MAX_TESTER_TEXT]; ++texts;
            if(read_text_field(node.address,text)) {
                char utf8[16384]; int length=WideCharToMultiByte(CP_UTF8,0,text,-1,utf8,sizeof(utf8),NULL,NULL);
                if(length>0) printf("TEXT index=%u owner=%llx value=%s\n",head-1,
                    (unsigned long long)owning_button(node.address,target_base+BUTTON_VTABLE_RVA),utf8);
            }
        }
        if(vt==target_base+BUTTON_VTABLE_RVA) {
            ++buttons; uintptr_t manager=0,model=0,owner=0,mvt=0; uint32_t index=0; unsigned char state[3]={0};
            read_exact(node.address+0xA00,&manager,8); read_exact(manager+0x88,&model,8);
            read_exact(model,&mvt,8); read_exact(model+0x10,&owner,8); read_exact(model+0x18,&index,4);
            read_exact(node.address+0x8E8,state,1); read_exact(node.address+0x8EC,state+1,1); read_exact(node.address+0x8F8,state+2,1);
            printf("ACTION index=%u manager=%llx model=%llx vt=%llx owner=%llx descriptor=%u e8=%u ec=%u f8=%u\n",head-1,
                (unsigned long long)manager,(unsigned long long)model,(unsigned long long)(mvt-target_base),(unsigned long long)owner,
                index,state[0],state[1],state[2]);
            const unsigned groups[2]={0x3D0,0x310};
            for(unsigned g=0;g<2;++g) {
                uintptr_t array=0; int32_t count=0; read_exact(node.address+groups[g],&array,8); read_exact(node.address+groups[g]+12,&count,4);
                printf("CLICK index=%u offset=%x count=%d\n",head-1,groups[g],count);
                if(count<0 || count>4) return 9;
                for(int32_t i=0;i<count;++i) {
                    uintptr_t callback=0,cv=0,fn=0,owner=0;
                    read_exact(array+72u*i+64,&callback,8); read_exact(callback,&cv,8); read_exact(cv+0x10,&fn,8); read_exact(callback+8,&owner,8);
                    printf("CALLBACK at=%llx vt=%llx fn=%llx owner=%llx\n",(unsigned long long)callback,
                        (unsigned long long)(cv-target_base),(unsigned long long)(fn-target_base),(unsigned long long)owner);
                }
            }
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].address==children[i]) return 10;
            queue[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    printf("ACHIEVEMENTS_TREE nodes=%u texts=%u buttons=%u\n",tail,texts,buttons);
    HeapFree(GetProcessHeap(),0,queue); CloseHandle(target_handle); return 0;
}
