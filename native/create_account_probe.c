/* Bounded read-only account layout measurement. Never reads editbox contents
 * or account model payloads. No input, calls into EU5, writes or heap scan. */
#define main previous_probe_main
#include "tool_dialog_probe.c"
#undef main
typedef struct AccountProbeNode { uintptr_t at,parent; unsigned depth; BOOL private_field; } AccountProbeNode;
static BOOL account_probe_tree(uintptr_t window) {
    AccountProbeNode *q=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,8192*sizeof(*q));
    unsigned head=0,tail=1;
    if(!q) return FALSE;
    q[0]=(AccountProbeNode){window,0,0,FALSE};
    while(head<tail) {
        AccountProbeNode n=q[head++]; uintptr_t vt,parent,ctx,children[256]; uint32_t flags,count; float alpha[2];
        char name[129],repeat[129]; unsigned length;
        if(!read_exact(n.at,&vt,8) || !read_exact(n.at+0xF0,&parent,8) ||
           (n.depth && parent!=n.parent) || !read_exact(n.at+0xE0,&ctx,8) ||
           !read_exact(n.at+0xD8,&flags,4) || !read_exact(n.at+0x110,alpha,8) ||
           !gui_tree_children(n.at,children,&count) || tail+count>8192 || (count && n.depth>=32)) goto fail;
        BOOL named=pdx_read_utf8(n.at+0x198,name,repeat,128,&length);
        if(named && (!strcmp(name,"entry_create_email") || !strcmp(name,"entry_create_password") ||
          !strncmp(name,"entry_login",11) || !strncmp(name,"login_entry",11) ||
          !strcmp(name,"edit_username") || !strcmp(name,"sdk_editbox"))) n.private_field=TRUE;
        printf("NODE i=%u depth=%u at=%llx parent=%llx vt=%llx context=%llx flags=%x alpha=%g,%g count=%u name=%s private=%d\n",
          head-1,n.depth,(unsigned long long)n.at,(unsigned long long)parent,(unsigned long long)(vt-target_base),
          (unsigned long long)ctx,flags,alpha[0],alpha[1],count,named?name:"",n.private_field);
        if(!n.private_field && vt==target_base+TEXT_VTABLE_RVA) {
            WCHAR text[MAX_TESTER_TEXT]; char utf8[16384];
            unsigned char header[16]; uint32_t text_length=0;
            if(read_exact(n.at+0x3C8,header,16)) {
                if(header[15]&0x80u) memcpy(&text_length,header+8,4); else text_length=header[15];
                printf("TEXT_BYTES i=%u length=%u\n",head-1,text_length);
            }
            if(read_text_field(n.at,text) && WideCharToMultiByte(CP_UTF8,0,text,-1,utf8,sizeof(utf8),NULL,NULL)>0)
                printf("TEXT i=%u value=%s\n",head-1,utf8);
        }
        if(vt==target_base+BUTTON_VTABLE_RVA) {
            uintptr_t mgr=0,model=0,mvt=0,owner=0; unsigned char mode=0;
            read_exact(n.at+0xA00,&mgr,8); read_exact(mgr+0x88,&model,8); read_exact(model,&mvt,8); read_exact(model+0x10,&owner,8);
            read_exact(n.at+0x8F8,&mode,1);
            printf("BUTTON i=%u manager=%llx model=%llx vt=%llx owner=%llx mode=%u\n",head-1,(unsigned long long)mgr,
                (unsigned long long)model,(unsigned long long)(mvt-target_base),(unsigned long long)owner,mode);
            unsigned offsets[6]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
            for(unsigned g=0;g<6;++g) {
                uintptr_t a=0; int32_t c=0; read_exact(n.at+offsets[g],&a,8); read_exact(n.at+offsets[g]+12,&c,4);
                printf("LIST i=%u offset=%x count=%d\n",head-1,offsets[g],c);
                if(c<0 || c>8) goto fail;
                for(int32_t j=0;j<c;++j) {
                    uintptr_t cb=0,cv=0,fn=0,co=0; read_exact(a+72u*j+64,&cb,8); read_exact(cb,&cv,8);
                    read_exact(cv+0x10,&fn,8); read_exact(cb+8,&co,8);
                    printf("CALLBACK i=%u offset=%x record=%d cb=%llx vt=%llx fn=%llx owner=%llx\n",head-1,offsets[g],j,
                      (unsigned long long)cb,(unsigned long long)(cv-target_base),(unsigned long long)(fn-target_base),(unsigned long long)co);
                }
            }
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(q[j].at==children[i]) goto fail;
            q[tail++]=(AccountProbeNode){children[i],n.at,n.depth+1,n.private_field};
        }
    }
    printf("ACCOUNT_TREE_COMPLETE nodes=%u; editbox payloads excluded\n",tail);
    HeapFree(GetProcessHeap(),0,q); return TRUE;
fail:
    HeapFree(GetProcessHeap(),0,q); return FALSE;
}
#ifndef ACCOUNT_PROBE_TREE_ONLY
int main(int argc,char **argv) {
    if(argc!=3 && !(argc==4 && !strcmp(argv[3],"--legal"))) return 1;
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10); ULONGLONG expected=strtoull(argv[2],NULL,10);
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    FILETIME created,ended,kernel,user;
    if(!target_handle || !GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) return 2;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid); MODULEENTRY32W m={0}; m.dwSize=sizeof(m);
    if(snap==INVALID_HANDLE_VALUE || !Module32FirstW(snap,&m) || _wcsicmp(m.szModule,L"eu5.exe")) return 3;
    target_base=(uintptr_t)m.modBaseAddr; CloseHandle(snap); if(!exact_game_hash()) return 4;
    Found f={0}; if(!discover_gui_from_roots(&f,NULL) || !gui_roots_match_found(&f) || !tool_dialogs_empty(&f)) return 5;
    GuiTreeNode *q=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,8192*sizeof(*q)); if(!q) return 6;
    unsigned head=0,tail=0,found=0; uintptr_t window=0,legal_window=0;
    for(unsigned i=0;i<f.tool_dialog_count;++i) q[tail++]=(GuiTreeNode){f.tool_dialogs[i].parent,0,0};
    while(head<tail) {
        GuiTreeNode n=q[head++]; uintptr_t children[256]; uint32_t count;
        if(ach_vt(n.address,WINDOW_VTABLE_RVA)) {
            char public_name[129],repeat_name[129]; unsigned public_len; uint32_t public_flags; uintptr_t public_context;
            if(pdx_read_utf8(n.address+0x198,public_name,repeat_name,128,&public_len) &&
               read_exact(n.address+0xD8,&public_flags,4) && read_exact(n.address+0xE0,&public_context,8))
                printf("PUBLIC_WINDOW name=%s at=%llx flags=%x context=%llx\n",public_name,
                    (unsigned long long)n.address,public_flags&0xFFFFFu,(unsigned long long)public_context);
            if(object_name_is(n.address,"legal_docs_viewer")) legal_window=n.address;
        }
        if(object_name_is(n.address,"create_container")) { ++found; window=n.address; continue; }
        if(!gui_tree_children(n.address,children,&count) || tail+count>8192 || (count && n.depth>=32)) return 7;
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(q[j].address==children[i]) return 8;
            q[tail++]=(GuiTreeNode){children[i],n.address,n.depth+1};
        }
    }
    HeapFree(GetProcessHeap(),0,q);
    if(argc==4) {
        printf("LEGAL_READ_ONLY window=%llx\n",(unsigned long long)legal_window);
        Menu pm={0}; LegalLayout pl={0}; CreditsDocument pd={0}; uintptr_t ctx=0,root=0,special=0;
        pm.found=f; pm.root_snapshot=TRUE;
        BOOL menu_ok=build_menu_from_found(&pm),layout_ok=menu_ok && legal_layout(&pm,legal_window,&pl);
        BOOL load_ok=layout_ok && legal_load(&pl,&pd);
        BOOL surface_ok=layout_ok && native_surface(&pm,pl.window,pl.ok,pl.window,&ctx,&root,&special);
        BOOL others_ok=surface_ok && credits_other_contexts(&pm,ctx);
        printf("LEGAL_PRODUCTION menu=%d found=%llx layout=%d load=%d lines=%u surface=%d other_contexts=%d\n",menu_ok,
            (unsigned long long)(menu_ok?legal_find(&pm):0),layout_ok,load_ok,pd.count,
            surface_ok,others_ok);
        credits_document_clear(&pd);
        MenuAccount account={0}; WCHAR labels[MENU_ACCOUNT_LABEL_COUNT][64]; uint32_t owner_type=0;
        read_exact(target_base+0x8443E70u,&owner_type,4);
        if(menu_ok && menu_account_resolve(pm.panel,&account,labels)) {
            uintptr_t data=0,array=0; int32_t owners=0;
            if(read_exact(account.widget+0xE8,&data,8) && ach_vector(data+0x90,32,64,&array,&owners)) {
                printf("LEGAL_OWNER_CONTEXT widget=%llx registered=%u records=%d\n",(unsigned long long)account.widget,owner_type,owners);
                for(int32_t i=0;i<owners;++i) {
                    uintptr_t owner=0,backend=0,widget=0,model=0,listener=0; uint32_t type=0; unsigned char tag=0;
                    read_exact(array+64u*i,&owner,8); read_exact(array+64u*i+0x30,&tag,1); read_exact(array+64u*i+0x38,&type,4);
                    if(type!=owner_type || tag!=1) continue;
                    read_exact(owner,&backend,8); read_exact(owner+0x10,&widget,8); read_exact(owner+0x30,&model,8); read_exact(owner+0x38,&listener,8);
                    printf("LEGAL_OWNER at=%llx backend=%llx widget10=%llx model30=%llx listener38=%llx\n",
                        (unsigned long long)owner,(unsigned long long)backend,(unsigned long long)widget,(unsigned long long)model,(unsigned long long)listener);
                }
            }
        }
        for(uintptr_t at=legal_window;at;) {
            uintptr_t parent=0,vt=0; uint32_t flags=0; char name[129],again[129]; unsigned length=0;
            if(!read_exact(at,&vt,8) || !read_exact(at+0xF0,&parent,8) || !read_exact(at+0xD8,&flags,4) ||
               !pdx_read_utf8(at+0x198,name,again,128,&length)) break;
            printf("LEGAL_PARENT at=%llx parent=%llx vt=%llx flags=%x name=%s linked=%d\n",
                (unsigned long long)at,(unsigned long long)parent,(unsigned long long)(vt-target_base),
                flags&0xFFFFFu,name,parent?linked_child(parent,at):1);
            at=parent;
        }
        uintptr_t typed=0,records=0; int32_t count=0;
        if(read_exact(legal_window+0xE8,&typed,8) && ach_vector(typed+0x90,32,64,&records,&count)) {
            printf("LEGAL_CONTEXT records=%llx count=%d\n",(unsigned long long)records,count);
            for(int32_t i=0;i<count;++i) {
                uintptr_t model=0,vt=0,owner=0; unsigned char tag=0; uint32_t type=0;
                read_exact(records+64u*i,&model,8); read_exact(model,&vt,8); read_exact(model+0x28,&owner,8);
                read_exact(records+64u*i+0x30,&tag,1); read_exact(records+64u*i+0x38,&type,4);
                printf("LEGAL_MODEL at=%llx vt=%llx owner28=%llx tag=%u type=%u\n",(unsigned long long)model,
                    (unsigned long long)(vt-target_base),(unsigned long long)owner,tag,type);
                if(vt==target_base+0x650D160u && type==1463 && tag==1) {
                    unsigned char header[16]; uint32_t length=0;
                    if(read_exact(model+0x78,header,16)) {
                        if(header[15]&0x80u) memcpy(&length,header+8,4); else length=header[15];
                        printf("LEGAL_MODEL_TEXT_BYTES length=%u\n",length);
                    }
                    char *bytes=HeapAlloc(GetProcessHeap(),0,262145),*repeat=HeapAlloc(GetProcessHeap(),0,262145); unsigned lines=0,styles=0;
                    if(bytes && repeat && pdx_read_utf8(model+0x78,bytes,repeat,262144,&length)) {
                        for(unsigned j=0;j<length;++j) {
                            if(bytes[j]=='\n') ++lines;
                            if(bytes[j]==0x15 && styles++<16) {
                                char style[65]={0}; unsigned n=0;
                                while(j+1+n<length && n<64 && bytes[j+1+n]!=' ' && bytes[j+1+n]!='\n' && bytes[j+1+n]!=0x15) { style[n]=bytes[j+1+n]; ++n; }
                                printf("LEGAL_STYLE value=%s\n",style);
                            }
                        }
                        printf("LEGAL_TEXT_STATS length=%u newlines=%u styles=%u\n",length,lines,styles);
                    }
                    if(bytes) HeapFree(GetProcessHeap(),0,bytes); if(repeat) HeapFree(GetProcessHeap(),0,repeat);
                }
            }
        }
        BOOL ok=legal_window && account_probe_tree(legal_window); CloseHandle(target_handle); return ok?0:11;
    }
    printf("ACCOUNT_READ_ONLY pid=%lu creation=%llu base=%llx matches=%u window=%llx search_nodes=%u\n",
      (unsigned long)pid,(unsigned long long)expected,(unsigned long long)target_base,found,(unsigned long long)window,tail);
    if(found!=1) return 9;
    Menu production_menu={0}; CreateLayout production_layout; CreateModel production_model;
    production_menu.found=f; production_menu.root_snapshot=TRUE;
    BOOL menu_ok=build_menu_from_found(&production_menu);
    printf("ACCOUNT_PRODUCTION_BINDING menu=%d active=%d layout=%d model=%d snapshot=%d\n",menu_ok,
        menu_ok && ca_active_window(&production_menu,window,TRUE),
        menu_ok && ca_layout(&production_menu,window,&production_layout),
        menu_ok && ca_model(&(CreateLayout){.window=window},&production_model),
        menu_ok && ca_snapshot(&production_menu,window,&production_layout,&production_model));
    for(uintptr_t at=window;at;) {
        uintptr_t parent=0,vt=0; uint32_t fl=0; char name[129],again[129]; unsigned len;
        if(!read_exact(at,&vt,8) || !read_exact(at+0xF0,&parent,8) || !read_exact(at+0xD8,&fl,4)) return 10;
        BOOL named=pdx_read_utf8(at+0x198,name,again,128,&len);
        printf("ACCOUNT_ANCESTOR at=%llx parent=%llx vt=%llx flags=%x name=%s\n",(unsigned long long)at,
          (unsigned long long)parent,(unsigned long long)(vt-target_base),fl,named?name:"");
        at=parent;
    }
    uintptr_t inner[256]; uint32_t inners;
    uintptr_t manager=0,array=0; int32_t models=0;
    if(gui_tree_children(window,inner,&inners) && inners==1 && read_exact(window+0xE8,&manager,8) &&
       ach_vector(manager+0x90,32,64,&array,&models)) {
        printf("ACCOUNT_DATA_CONTEXT at=%llx records=%llx count=%d\n",(unsigned long long)manager,(unsigned long long)array,models);
        for(int32_t i=0;i<models;++i) {
            uintptr_t model=0,vt=0,owner=0,interface=0,cbvt=0,cbowner=0;
            read_exact(array+64u*i,&model,8); read_exact(model,&vt,8); read_exact(model+0x28,&owner,8);
            printf("ACCOUNT_CONTEXT_RECORD i=%d model=%llx vt=%llx owner=%llx\n",i,(unsigned long long)model,(unsigned long long)(vt-target_base),(unsigned long long)owner);
            if(vt!=target_base+0x650B6E0u) continue;
            unsigned char tag=0; uint32_t type=0,registered=0;
            read_exact(array+64u*i+0x30,&tag,1); read_exact(array+64u*i+0x38,&type,4); read_exact(target_base+0x8443BDCu,&registered,4);
            printf("ACCOUNT_MODEL_VARIANT tag=%u type=%u registered=%u\n",tag,type,registered);
            read_exact(model+0x10,&interface,8); read_exact(array+64u*i+8,&cbvt,8); read_exact(array+64u*i+16,&cbowner,8);
            printf("ACCOUNT_MODEL model=%llx vt=%llx interface=%llx window=%llx callback_vt=%llx callback_owner=%llx\n",
              (unsigned long long)model,(unsigned long long)(vt-target_base),(unsigned long long)(interface-target_base),
              (unsigned long long)owner,(unsigned long long)(cbvt-target_base),(unsigned long long)cbowner);
            char name[129],repeat[129]; unsigned len;
            if(pdx_read_utf8(model+0x40,name,repeat,128,&len)) printf("ACCOUNT_MODEL_NAME value=%s\n",name);
            unsigned offsets[4]={0x60,0x78,0x90,0xA8};
            for(unsigned j=0;j<4;++j) {
                uintptr_t entries=0; int32_t c=0;
                if(ach_vector(model+offsets[j],256,j?4:24,&entries,&c)) {
                    printf("ACCOUNT_CHOICES kind=%u entries=%llx count=%d\n",j,(unsigned long long)entries,c);
                    for(int32_t k=0;k<c;++k) {
                        uint32_t value=0; read_exact(entries+(j?4u:24u)*k,&value,4);
                        if(j) printf("ACCOUNT_VALUE kind=%u i=%d value=%u\n",j,k,value);
                        else if(pdx_read_utf8(entries+24u*k+8,name,repeat,128,&len)) printf("ACCOUNT_COUNTRY i=%d id=%u name=%s\n",k,value,name);
                    }
                }
            }
            int32_t selection[4]; unsigned char state[2];
            if(read_exact(model+0xE8,selection,16) && read_exact(model+0xF8,state,2))
                printf("ACCOUNT_SELECTION country=%d day=%d month=%d year=%d marketing=%u creating=%u\n",
                  selection[0],selection[1],selection[2],selection[3],state[0],state[1]);
        }
    }
    uintptr_t context=0; read_exact(window+0xE0,&context,8); metadata_block("context-pointers",context+0xD8,0x90);
    unsigned counts[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned i=0;i<5;++i) { uint32_t n=0; read_exact(context+counts[i],&n,4); printf("ACCOUNT_CONTEXT_COUNT offset=%x count=%u\n",counts[i],n); }
    BOOL ok=account_probe_tree(window) && gui_roots_match_found(&f); CloseHandle(target_handle); return ok?0:10;
}
#endif
