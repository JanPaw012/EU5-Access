/* A bounded read-only credits GUI snapshot. No native calls or input. */
#define main previous_probe_main
#include "tool_dialog_probe.c"
#undef main
int main(int argc,char **argv) {
    BOOL closed=argc==4 && !strcmp(argv[3],"--closed");
    if(argc!=3 && !closed) return 1;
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
    CreditsTarget back;
    if(!credits_snapshot(&menu,&back,!closed)) return 6;
    printf("CREDITS_READ_ONLY pid=%lu creation=%llu base=%llx back=%llx view=%llx\n",(unsigned long)pid,
        (unsigned long long)expected,(unsigned long long)target_base,(unsigned long long)back.button,(unsigned long long)back.view);
    printf("BACK_CONTEXT at=%llx root=%llx\n",(unsigned long long)back.context,(unsigned long long)back.root);
    if(!closed) {
        CreditsLayout layout; CreditsState state; CreditsDocument document={0};
        if(!credits_layout_discover(&menu,&back,&layout) || !credits_layout_read(&layout,&state) ||
           !credits_document_load(&document,&layout)) { printf("CREDITS_DOCUMENT_REJECTED\n"); return 14; }
        unsigned total=credits_total(&document);
        printf("CREDITS_DOCUMENT lines=%u total=%u visible=%u enabled=%u first_utf16=%04x\n",document.count,total,
               state.visible,state.enabled,(unsigned)document.text[document.lines[0].offset]);
        credits_document_clear(&document);
    }
    uintptr_t window=0;
    for(unsigned r=0;r<menu.found.tool_dialog_count;++r) {
        GuiTreeNode queue[256]; unsigned head=0,tail=1;
        queue[0]=(GuiTreeNode){menu.found.tool_dialogs[r].parent,0,0};
        while(head<tail) {
            GuiTreeNode node=queue[head++]; uintptr_t children[256]; uint32_t count;
            if(object_name_is(node.address,"JominiCreditsWindow")) {
                if(window) return 7; window=node.address;
                printf("WINDOW at=%llx root=%llx depth=%u\n",(unsigned long long)window,
                    (unsigned long long)queue[0].address,node.depth);
            }
            if(node.depth>=2) continue;
            if(!gui_tree_children(node.address,children,&count) || tail+count>256) return 8;
            for(unsigned i=0;i<count;++i) queue[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    if(!window) return 9;
    GuiTreeNode queue[128]; unsigned head=0,tail=1; queue[0]=(GuiTreeNode){window,0,0};
    char *bytes=HeapAlloc(GetProcessHeap(),0,512u*1024u+1),*repeat=HeapAlloc(GetProcessHeap(),0,512u*1024u+1);
    if(!bytes || !repeat) return 10;
    map_fields(window);
    while(head<tail) {
        GuiTreeNode node=queue[head++]; uintptr_t children[256],vt=0,context=0; uint32_t count,flags=0; float alpha[2]={0};
        read_exact(node.address,&vt,8); read_exact(node.address+0xE0,&context,8);
        read_exact(node.address+0xD8,&flags,4); read_exact(node.address+0x110,alpha,8);
        printf("NODE depth=%u at=%llx parent=%llx vt=%llx flags=%x alpha=%g,%g ctx=%llx scroll=%d slower=%d pause=%d faster=%d\n",
            node.depth,(unsigned long long)node.address,(unsigned long long)node.parent,(unsigned long long)(vt-target_base),flags,
            alpha[0],alpha[1],(unsigned long long)context,object_name_is(node.address,"credits_scroll_area"),
            object_name_is(node.address,"slower_button"),object_name_is(node.address,"toggle_pause_button"),object_name_is(node.address,"faster_button"));
        if(vt==target_base+TEXT_VTABLE_RVA) {
            unsigned length=0; unsigned char header[16]={0}; read_exact(node.address+0x3C8,header,16);
            printf("TEXT_HEADER at=%llx",(unsigned long long)node.address);
            for(unsigned i=0;i<16;++i) printf(" %02x",header[i]);
            printf("\n");
            if(pdx_read_utf8(node.address+0x3C8,bytes,repeat,512u*1024u,&length)) {
                unsigned lines=0; for(unsigned i=0;i<length;++i) if(bytes[i]=='\n') ++lines;
                printf("TEXT_VALID bytes=%u newlines=%u prefix=",length,lines);
                for(unsigned i=0;i<length && i<400;++i) {
                    unsigned char c=(unsigned char)bytes[i]; if(c=='\n') printf("\\n"); else if(c=='\r') printf("\\r"); else putchar(c);
                }
                printf("\n");
                unsigned controls[32]={0},longest=0,line=0;
                for(unsigned i=0;i<length;++i) {
                    unsigned char c=(unsigned char)bytes[i]; if(c<32) ++controls[c];
                    if(c=='\n') { if(line>longest) longest=line; line=0; } else ++line;
                }
                if(line>longest) longest=line;
                printf("TEXT_STATS longest_bytes=%u controls=",longest);
                for(unsigned i=1;i<32;++i) if(controls[i]) printf("%02x:%u ",i,controls[i]);
                printf("\n");
                printf("TEXT_STYLES ");
                char styles[32][64]={0}; unsigned styles_count=0;
                for(unsigned i=0;i<length;++i) if(bytes[i]==0x15) {
                    char style[64]={0}; unsigned j=0;
                    while(i+1<length && bytes[i+1]!=' ' && bytes[i+1]!='\n' && bytes[i+1]!=0x15 && j<63) style[j++]=bytes[++i];
                    BOOL seen=FALSE; for(unsigned k=0;k<styles_count;++k) if(!strcmp(styles[k],style)) seen=TRUE;
                    if(!seen && styles_count<32) { strcpy(styles[styles_count++],style); printf("[%s] ",style); }
                }
                printf("\n");
            } else printf("TEXT_INVALID\n");
        }
        if(vt==target_base+BUTTON_VTABLE_RVA) {
            const unsigned groups[2]={0x3D0,0x310};
            for(unsigned g=0;g<2;++g) {
                uintptr_t array=0; int32_t count=0; read_exact(node.address+groups[g],&array,8); read_exact(node.address+groups[g]+12,&count,4);
                printf("CLICK_GROUP offset=%x count=%d\n",groups[g],count);
                if(count<0 || count>4) return 11;
                for(int32_t i=0;i<count;++i) {
                    uintptr_t callback=0,cv=0,fn=0,owner=0;
                    read_exact(array+72u*i+64,&callback,8); read_exact(callback,&cv,8);
                    read_exact(cv+0x10,&fn,8); read_exact(callback+8,&owner,8);
                    printf("CLICK callback=%llx vt=%llx function=%llx owner=%llx\n",(unsigned long long)callback,
                        (unsigned long long)(cv-target_base),(unsigned long long)(fn-target_base),(unsigned long long)owner);
                }
            }
        }
        if(!gui_tree_children(node.address,children,&count) || tail+count>128 || (count && node.depth>=16)) return 12;
        for(unsigned i=0;i<count;++i) queue[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
    }
    printf("CREDITS_TREE nodes=%u\n",tail);
    HeapFree(GetProcessHeap(),0,bytes); HeapFree(GetProcessHeap(),0,repeat); CloseHandle(target_handle); return 0;
}
