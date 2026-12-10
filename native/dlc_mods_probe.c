/* Bounded read-only DLC metadata; no native calls, input, account payloads or writes. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
static BOOL dm_probe_expression(uintptr_t e,unsigned node,unsigned depth) {
    if(depth>4)return FALSE;
    uintptr_t wrapper=0;uint32_t type=0;int32_t kind=0,passed=0,index=0;
    if(!read_exact(e+0x40,&wrapper,8) || !read_exact(e+0x58,&type,4) ||
       !read_exact(e+0x38,&kind,4) || !read_exact(e+0x34,&passed,4) || !read_exact(e+0x64,&index,4))return FALSE;
    printf("EDIT_EXPR node=%u depth=%u expr=%llx wrapper=%llx type=%u kind=%d passed=%d index=%d\n",node,depth,
        (unsigned long long)e,(unsigned long long)(wrapper-target_base),type,kind,passed,index);
    const unsigned slots[]={0,0x18,0xA0,0xB8},strides[]={96,32,48,8};
    for(unsigned z=0;z<4;++z) {
        AmBindingVector v={0};if(!am_binding_vector(e+slots[z],16,strides[z],-1,&v))return FALSE;
        printf("EDIT_VECTOR node=%u depth=%u slot=%x count=%d\n",node,depth,slots[z],v.count);
        for(int32_t j=0;j<v.count;++j) {
            uintptr_t at=v.array+(uintptr_t)j*strides[z];
            if(!z) {
                /* Nested compiled nodes have a compact 96-byte layout,
                 * not the root expression header. Dump metadata only. */
                uintptr_t q[12]={0};if(!read_exact(at,q,sizeof(q)))return FALSE;
                printf("EDIT_NESTED node=%u entry=%d",node,j);
                for(unsigned x=0;x<12;++x)printf(" q%x=%llx",x*8,(unsigned long long)q[x]);printf("\n");
                if(q[5]==target_base+0x3104300u) {
                    AmBindingVector av={0};if(!am_binding_vector(at,2,32,-1,&av))return FALSE;
                    for(int32_t ai=0;ai<av.count;++ai) {
                        uintptr_t aq[4]={0};if(!read_exact(av.array+32u*ai,aq,32))return FALSE;
                        printf("EDIT_FIND_CHILD_ARG node=%u entry=%d arg=%d q0=%llx q8=%llx q10=%llx q18=%llx\n",node,j,ai,
                            (unsigned long long)aq[0],(unsigned long long)aq[1],(unsigned long long)aq[2],(unsigned long long)aq[3]);
                    }
                }
            }
            else if(z==1) {
                uint32_t t=0,k=0;uintptr_t w=0;read_exact(at,&t,4);read_exact(at+4,&k,4);read_exact(at+8,&w,8);
                printf("EDIT_ARG node=%u depth=%u entry=%d type=%u kind=%u wrapper=%llx\n",node,depth,j,t,k,(unsigned long long)(w-target_base));
            } else if(z==2) {
                uintptr_t desc=0;uint32_t idx=0;read_exact(at,&desc,8);read_exact(at+0x28,&idx,4);
                printf("EDIT_LITERAL node=%u depth=%u entry=%d descriptor=%llx index=%u payload_read=0\n",node,depth,j,
                    (unsigned long long)((desc&~(uintptr_t)1)-target_base),idx);
            } else {uint32_t dep=0;read_exact(at,&dep,4);printf("EDIT_DEP node=%u depth=%u entry=%d type=%u\n",node,depth,j,dep);}
        }
    }
    return TRUE;
}
static void dm_probe_node(uintptr_t at,unsigned depth) {
    uintptr_t vt=0,parent=0,ctx=0,data=0;uint32_t flags=0;float alpha[2]={0};
    read_exact(at,&vt,8);read_exact(at+0xF0,&parent,8);read_exact(at+0xE0,&ctx,8);
    read_exact(at+0xD8,&flags,4);read_exact(at+0x110,alpha,8);read_exact(at+0xF8,&data,8);
    printf("NODE depth=%u at=%llx vt=%llx flags=%x alpha=%g,%g parent=%llx context=%llx data=%llx\n",depth,
        (unsigned long long)at,(unsigned long long)(vt-target_base),flags,alpha[0],alpha[1],
        (unsigned long long)parent,(unsigned long long)ctx,(unsigned long long)data);
    uint32_t type=0;read_exact(target_base+0x84179B8u,&type,4);
    StBindingNode n={0};BOOL valid=st_binding_node(at,0,type,&n);
    printf("CONTEXT_BINDING valid=%d type=%u supplied=%u tag=%u value=%llx redirect=%llx records=%d\n",valid,type,
        n.supplied,n.tag,(unsigned long long)n.value,(unsigned long long)n.redirect,n.records.count);
}
static BOOL dm_probe_contents(uintptr_t window,BOOL read_text) {
    /* Only the identified mods_gui subtree. No editbox/model string payloads,
     * account roots or tooltip bodies are read. Textboxes here are public UI. */
    GuiTreeNode queue[2048];unsigned head=0,tail=1;
    queue[0]=(GuiTreeNode){window,0,0};
    while(head<tail) {
        GuiTreeNode n=queue[head++];uintptr_t vt=0,parent=0,data=0,ch[256];uint32_t flags=0,count=0;
        char name[129],repeat[129];unsigned length=0;
        if(!read_exact(n.address,&vt,8) || !read_exact(n.address+0xF0,&parent,8) ||
           (n.parent && parent!=n.parent) || !read_exact(n.address+0xD8,&flags,4) ||
           !pdx_read_utf8(n.address+0x198,name,repeat,128,&length) ||
           !gui_tree_children(n.address,ch,&count) || tail+count>2048 || (count && n.depth>=32))return FALSE;
        printf("CONTENT_NODE i=%u depth=%u at=%llx parent=%llx vt=%llx flags=%x count=%u name=%s\n",head-1,n.depth,
            (unsigned long long)n.address,(unsigned long long)parent,(unsigned long long)(vt-target_base),flags&0xFFFFFu,count,name);
        if(read_text && vt==target_base+TEXT_VTABLE_RVA) {
            WCHAR text[MAX_TESTER_TEXT];char utf8[16384];
            if(read_text_field(n.address,text) && WideCharToMultiByte(CP_UTF8,0,text,-1,utf8,sizeof(utf8),NULL,NULL))
                printf("CONTENT_TEXT i=%u value=%s\n",head-1,utf8);
        }
        uintptr_t records=0;int32_t number=0;
        if(read_exact(n.address+0xE8,&data,8) && data && ach_vector(data+0x90,32,64,&records,&number)) {
            for(int32_t j=0;j<number;++j) {
                uintptr_t model=0,mvt=0,active=0;uint32_t type=0;unsigned char tag=0,final=0;
                if(!read_exact(records+64u*j,&model,8) || !read_exact(records+64u*j+0x30,&tag,1) ||
                   !read_exact(records+64u*j+0x38,&type,4))return FALSE;
                read_exact(records+64u*j+0x3C,&final,1);if(final && type==101)read_exact(records+64u*j+8,&active,8);
                if(tag==1)read_exact(model,&mvt,8);
                uintptr_t extractor=0;read_exact(records+64u*j+0x28,&extractor,8);
                printf("CONTENT_MODEL i=%u at=%llx type=%u tag=%u final=%u active=%llx extractor=%llx vt=%llx\n",head-1,(unsigned long long)model,type,tag,final,(unsigned long long)active,(unsigned long long)(extractor-target_base),
                    (unsigned long long)(mvt-target_base));
            }
        }
        if(vt==target_base+BUTTON_VTABLE_RVA) {
            const unsigned primary_groups[]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
            for(unsigned z=0;z<6;++z) {
                AmBindingVector v={0};if(!am_binding_vector(n.address+primary_groups[z],16,72,-1,&v))return FALSE;
                for(int32_t j=0;j<v.count;++j) {
                    uintptr_t cb=0,cvt=0,fn=0,q[5]={0};
                    if(!read_exact(v.array+72u*j+0x40,&cb,8) || !read_exact(cb,q,sizeof(q)))return FALSE;
                    cvt=q[0];read_exact(cvt+0x10,&fn,8);
                    printf("NATIVE_PRIMARY i=%u group=%x entry=%d cb=%llx vt=%llx function=%llx q8=%llx q10=%llx q18=%llx q20=%llx\n",head-1,primary_groups[z],j,
                        (unsigned long long)cb,(unsigned long long)(cvt-target_base),(unsigned long long)(fn-target_base),
                        (unsigned long long)q[1],(unsigned long long)q[2],(unsigned long long)q[3],(unsigned long long)q[4]);
                }
            }
            AmBindingVector actions={0};
            if(!am_binding_vector(n.address+0xA08,16,0x270,-1,&actions))return FALSE;
            for(int32_t j=0;j<actions.count;++j) {
                AmBindingVector callbacks={0};uintptr_t record=actions.array+0x270u*j;
                if(!am_binding_vector(record,16,72,-1,&callbacks))return FALSE;
                for(int32_t k=0;k<callbacks.count;++k) {
                    uintptr_t cb=0,e=0,wrapper=0;uint32_t type=0;int32_t kind=0,passed=0;
                    if(!read_exact(callbacks.array+72u*k+0x40,&cb,8))return FALSE;
                    if(ach_vt(cb,0x630B4B0u) && read_exact(cb+0x10,&e,8)) {
                        read_exact(e+0x40,&wrapper,8);read_exact(e+0x58,&type,4);
                        read_exact(e+0x38,&kind,4);read_exact(e+0x34,&passed,4);
                        printf("CONTENT_ACTION i=%u record=%d cb=%d wrapper=%llx type=%u kind=%d passed=%d\n",head-1,j,k,
                            (unsigned long long)(wrapper-target_base),type,kind,passed);
                        if(!dm_probe_expression(e,head-1,0))return FALSE;
                        if(wrapper==target_base+0x3542520u) {
                            const unsigned slots[]={0,0x18,0xA0,0xB8};
                            for(unsigned z=0;z<4;++z) {
                                AmBindingVector v={0};am_binding_vector(e+slots[z],16,z==0?96:z==1?32:z==2?48:8,-1,&v);
                                printf("CATEGORY_EXPR i=%u slot=%x array=%llx count=%d\n",head-1,slots[z],(unsigned long long)v.array,v.count);
                                if(z==2 && v.count==1) {uintptr_t desc=0,idx=0;char literal[32]={0},repeat[32];unsigned len=0;
                                    read_exact(v.array,&desc,8);read_exact(v.array+0x28,&idx,4);
                                    if(pdx_read_utf8(v.array+8,literal,repeat,31,&len))printf("CATEGORY_LITERAL i=%u desc=%llx index=%llu value=%s\n",head-1,(unsigned long long)(desc-target_base),(unsigned long long)idx,literal);
                                }
                                if((z==0 || z==1 || z==3) && v.count)for(int32_t x=0;x<v.count;++x) {
                                    uintptr_t q[12]={0};unsigned stride=z==0?96:z==1?32:8;
                                    read_exact(v.array+(uintptr_t)x*stride,q,stride);
                                    printf("CATEGORY_RECORD i=%u slot=%x entry=%d",head-1,slots[z],x);
                                    for(unsigned y=0;y<stride/8;++y)printf(" q%u=%llx",y*8,(unsigned long long)q[y]);printf("\n");
                                }
                            }
                        }
                    }
                }
            }
        }
        if(vt==target_base+UBER_WIDGET_VTABLE_RVA) {
            uintptr_t table=0;uint32_t mask=0;unsigned char overflow=0;
            read_exact(n.address+0x1B0,&table,8);read_exact(n.address+0x1BC,&mask,4);read_exact(n.address+0x1C0,&overflow,1);
            if(table && mask<64 && !((mask+1)&mask) && overflow<=16)for(unsigned j=0;j<mask+1+overflow;++j) {
                uintptr_t entry=table+48u*j,key=0,property=entry+16,list=0;unsigned char occupied=0;
                read_exact(entry+4,&occupied,1);read_exact(entry+8,&key,8);if(!occupied)continue;
                if(key&1)read_exact(property,&property,8);
                uintptr_t first=0;read_exact(property,&first,8);
                printf("CONTENT_PROPERTY i=%u descriptor=%llx representation=%llx first=%llx\n",head-1,
                    (unsigned long long)((key&~(uintptr_t)1)-target_base),(unsigned long long)property,(unsigned long long)first);
                if((key&~(uintptr_t)1)==target_base+0x75ED6E8u) {
                    uintptr_t ctx_owner=0,ctx_vt=0;read_exact(property+0x10,&ctx_owner,8);read_exact(ctx_owner,&ctx_vt,8);
                    printf("CONTENT_CONTEXT i=%u owner=%llx vt=%llx",head-1,(unsigned long long)ctx_owner,(unsigned long long)(ctx_vt-target_base));
                    if(read_text)for(unsigned x=0;x<0xE8;x+=8) {uintptr_t word=0;if(read_exact(ctx_owner+x,&word,8))printf(" q%x=%llx",x,(unsigned long long)word);}
                    printf("\n");
                }
                if((key&~(uintptr_t)1)!=target_base+0x75ED470u)continue;
                AmBindingVector v={0};if(read_exact(property,&list,8) && am_binding_vector(list+0x90,256,0x50,-1,&v))for(int32_t x=0;x<v.count;++x) {
                    uintptr_t rec=v.array+0x50u*x,widget=0,model=0;uint32_t t=0;unsigned char tag=0;
                    read_exact(rec,&widget,8);read_exact(rec+8,&model,8);read_exact(rec+0x38,&tag,1);read_exact(rec+0x40,&t,4);
                    printf("CONTENT_LIST i=%u list=%llx rec=%llx child=%llx model=%llx tag=%u type=%u\n",head-1,(unsigned long long)list,
                        (unsigned long long)rec,(unsigned long long)widget,(unsigned long long)model,tag,t);
                }
            }
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j)if(queue[j].address==ch[i])return FALSE;
            queue[tail++]=(GuiTreeNode){ch[i],n.address,n.depth+1};
        }
    }
    printf("CONTENT_COMPLETE nodes=%u game_calls=0 account_payloads=0\n",tail);return TRUE;
}
static void dm_probe_sources(const DlcModsSnapshot *s) {
    uintptr_t selected=0,fallback=0,array=0;int32_t count=0,id=0;
    read_exact(s->mods+0xFC,&id,4);read_exact(s->mods+0xF0,&fallback,8);
    BOOL valid=ach_vector(s->mods+0xC0,64,0xA8,&array,&count);
    int32_t fid=0;read_exact(fallback+0x68,&fid,4);if(id==fid)selected=fallback;
    if(valid)for(int32_t i=0;i<count;++i) {int32_t member_id=0;uintptr_t member=array+(uintptr_t)i*0xA8;
        read_exact(member+0x68,&member_id,4);if(member_id==id)selected=member;
        printf("SOURCE_PLAYSET i=%d at=%llx id=%d selected=%d\n",i,(unsigned long long)member,member_id,member_id==id);
    }
    printf("SOURCE_SELECTED id=%d fallback=%llx fallback_id=%d selected=%llx playsets_valid=%d count=%d\n",id,
        (unsigned long long)fallback,fid,(unsigned long long)selected,valid,count);
    uintptr_t local=0;int32_t local_count=0;
    BOOL local_valid=ach_vector(s->mods+0x70,128,0x140,&local,&local_count);
    printf("SOURCE_LOCAL valid=%d array=%llx count=%d\n",local_valid,(unsigned long long)local,local_count);
    if(local_valid)for(int32_t i=0;i<local_count;++i) {
        WCHAR public_name[512];char utf8[2048];uintptr_t at=local+0x140u*i;
        if(ach_plain_text(at+8,public_name,512) && WideCharToMultiByte(CP_UTF8,0,public_name,-1,utf8,sizeof(utf8),NULL,NULL))
            printf("SOURCE_LOCAL_NAME i=%d value=%s\n",i,utf8);
        int32_t key=0;read_exact(at+0x50,&key,4);printf("SOURCE_LOCAL_ID i=%d id=%d\n",i,key);
    }
    if(!selected)return;
    const unsigned slots[]={0x28,0x40};
    for(unsigned i=0;i<2;++i) {uintptr_t rows=0;int32_t n=0;BOOL ok=ach_vector(selected+slots[i],128,8,&rows,&n);
        printf("SOURCE_VECTOR offset=%x valid=%d array=%llx count=%d\n",slots[i],ok,(unsigned long long)rows,n);
        if(ok && slots[i]==0x40)for(int32_t j=0;j<n;++j) {
            uintptr_t row=0,owner=0;uint32_t dlc_id=0;unsigned char available=0;WCHAR key[256];
            read_exact(rows+8u*j,&row,8);read_exact(row+0x10,&owner,8);read_exact(row+0x60,&dlc_id,4);read_exact(row+0x64,&available,1);
            printf("SOURCE_DLC i=%d at=%llx owner=%llx id=%u can_toggle=%u key_read=%d\n",j,(unsigned long long)row,(unsigned long long)owner,dlc_id,available,ach_plain_text(row+0x18,key,256));
            char utf8[1024];if(ach_plain_text(row+0x18,key,256) && WideCharToMultiByte(CP_UTF8,0,key,-1,utf8,sizeof(utf8),NULL,NULL))printf("SOURCE_DLC_KEY i=%d value=%s\n",j,utf8);
        }
    }
}
#ifndef DLC_MODS_PROBE_TREE_ONLY
int main(int argc,char **argv) {
    BOOL full=argc==4 && !strcmp(argv[3],"--content");
    BOOL metadata=argc==4 && !strcmp(argv[3],"--metadata");
    if(argc!=3 && !(argc==4 && (full || metadata || !strcmp(argv[3],"--state"))))return 1;
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10);ULONGLONG expected=strtoull(argv[2],NULL,10);
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    FILETIME c,e,k,u;
    if(!target_handle || !GetProcessTimes(target_handle,&c,&e,&k,&u) ||
       (((ULONGLONG)c.dwHighDateTime<<32)|c.dwLowDateTime)!=expected)return 2;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);
    BOOL match=snap!=INVALID_HANDLE_VALUE && Module32FirstW(snap,&mod) && !_wcsicmp(mod.szModule,L"eu5.exe");
    if(snap!=INVALID_HANDLE_VALUE)CloseHandle(snap);if(!match)return 3;target_base=(uintptr_t)mod.modBaseAddr;
    if(!exact_game_hash())return 4;
    Menu menu={0};uintptr_t login=0;unsigned logins=0;
    if(!login_state_roots(&menu,&login,&logins) || !resolve_achievements_window(&menu.found) ||
       !build_menu_from_found(&menu))return 5;
    GuiTreeNode queue[GUI_PANEL_NODE_LIMIT];unsigned head=0,tail=1,matches=0;uintptr_t button=0;
    queue[0]=(GuiTreeNode){menu.panel,0,0};
    while(head<tail) {
        GuiTreeNode n=queue[head++];uintptr_t ch[256];uint32_t count;
        if(object_name_is(n.address,"account_test"))continue;
        if(object_name_is(n.address,"mods_gui_button")) {++matches;button=n.address;}
        if(!gui_tree_children(n.address,ch,&count) || tail+count>GUI_PANEL_NODE_LIMIT || n.depth>=GUI_PANEL_DEPTH_LIMIT)return 6;
        for(unsigned i=0;i<count;++i)queue[tail++]=(GuiTreeNode){ch[i],n.address,n.depth+1};
    }
    uintptr_t load_view=0;BOOL load_graph=ld_find_view_checked(&menu,&load_view);
    printf("DLC_PROBE pid=%lu creation=%llu exact_exe=1 matches=%u roots=%u load_graph=%d load_view=%llx calls=0 payloads=0\n",(unsigned long)pid,expected,matches,menu.found.tool_dialog_count,load_graph,(unsigned long long)load_view);
    if(matches!=1)return 7;
    uintptr_t at=button;
    for(unsigned i=0;at && i<32;++i){dm_probe_node(at,i);read_exact(at+0xF0,&at,8);}
    uintptr_t manager=0,single=0,confirm=0,before=0,pending=0;uint32_t descriptor=0;
    read_exact(button+0xA00,&manager,8);read_exact(manager+0x88,&single,8);read_exact(manager+0x10,&confirm,8);
    read_exact(manager+0x130,&before,8);read_exact(manager+0x170,&pending,8);read_exact(single+0x18,&descriptor,4);
    printf("MANAGER at=%llx single=%llx confirm=%llx before=%llx pending=%llx descriptor=%u\n",(unsigned long long)manager,
        (unsigned long long)single,(unsigned long long)confirm,(unsigned long long)before,(unsigned long long)pending,descriptor);
    const unsigned groups[7]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310,0xA08};
    AmBindingVector actions={0};
    for(unsigned i=0;i<7;++i){AmBindingVector v={0};BOOL valid=am_binding_vector(button+groups[i],16,i==6?0x270:72,-1,&v);
        printf("GROUP offset=%x valid=%d count=%d capacity=%d\n",groups[i],valid,v.count,v.capacity);if(i==6)actions=v;}
    if(actions.count==1) {
        uintptr_t record=actions.array,side=0,global=0,cb=0,expr=0,wrapper=0;unsigned char tag=0,en=0;uint32_t codes[3]={0},type=0;int32_t passed=0,kind=0,index=0;
        AmBindingVector callbacks={0};read_exact(record+0xC0,&side,8);read_exact(record+0xC8,&global,8);
        read_exact(record+0x268,&tag,1);read_exact(record+0xD0,&en,1);read_exact(record+0xB4,codes,12);
        am_binding_vector(record,16,72,-1,&callbacks);read_exact(callbacks.array+0x40,&cb,8);read_exact(cb+0x10,&expr,8);
        read_exact(expr+0x40,&wrapper,8);read_exact(expr+0x58,&type,4);read_exact(expr+0x34,&passed,4);
        read_exact(expr+0x38,&kind,4);read_exact(expr+0x64,&index,4);
        printf("ACTION tag=%u enabled=%u codes=%u,%u,%u side=%llx global=%llx callbacks=%d wrapper=%llx type=%u passed=%d kind=%d index=%d\n",
            tag,en,codes[0],codes[1],codes[2],(unsigned long long)side,(unsigned long long)global,callbacks.count,
            (unsigned long long)(wrapper-target_base),type,passed,kind,index);
        const unsigned offsets[5]={0,0x18,0xA0,0xB8,0x20};
        for(unsigned i=0;i<5;++i){AmBindingVector v={0};BOOL valid=am_binding_vector((i==4?record:expr)+offsets[i],16,i==0?96:i==1?32:i==2?48:8,-1,&v);
            printf("EXPRESSION slot=%u valid=%d count=%d capacity=%d\n",i,valid,v.count,v.capacity);}
    }
    uint32_t type=0;uintptr_t data=0,records=0,record=0,model=0,mods=0,window=0;int32_t count=0;
    read_exact(target_base+0x84179B8u,&type,4);
    BOOL typed=ld_direct_record(menu.panel,type,&data,&records,&record,&model,&count) && ach_vt(model,0x6328AA8u);
    read_exact(model+0x80,&mods,8);read_exact(mods+0x28,&window,8);
    printf("MODELS typed=%d main=%llx mods=%llx mods_vt=%d secondary_vt=%d window=%llx named=%d\n",typed,
        (unsigned long long)model,(unsigned long long)mods,ach_vt(mods,0x6509548u),ach_vt(mods+0x10,0x6508BB0u),
        (unsigned long long)window,object_name_is(window,"mods_gui"));
    if(window){at=window;for(unsigned i=0;at && i<32;++i){dm_probe_node(at,i);read_exact(at+0xF0,&at,8);}}
    BOOL stable=gui_roots_match_found(&menu.found) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    DlcModsSnapshot state={0};DlcModsBinding binding={0};uintptr_t context=0,root=0,special=0;
    BOOL sampled=dm_snapshot(&menu,&state),bound=sampled && dm_binding_sample(&state,&binding) && dm_binding(&state);
    ActivationRequest request={0};MenuActionBinding native={0};request.menu=menu;request.menu_action=TRUE;request.dlc_mods_action=TRUE;
    request.entry_id=MENU_ENTRY_MODS_ID;request.tester.ok_button=button;request.dlc_mods_main=state.front_model;
    request.dlc_mods_model=state.mods;request.dlc_mods_window=state.window;request.dlc_mods_open=state.open;
    wcscpy(request.label,state.open?L"Zamknij panel Mody i DLC":L"Mody i DLC");
    BOOL surface=sampled && native_surface(&menu,menu.panel,state.button,state.window,&context,&root,&special);
    printf("PRODUCTION sampled=%d bound=%d open=%d flags=%x resolved=%u depth=%u surface=%d state=%d stable=%d\n",sampled,bound,
        state.open,state.window_flags,binding.resolved,binding.depth,surface,menu_action_state(&request,&native),stable);
    const unsigned ctxslots[]={0x118,0x120,0x130,0x148,0x150,0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned i=0;i<10;++i) {
        uintptr_t value=0,vt=0;uint32_t flags=0;read_exact(state.context+ctxslots[i],&value,i<5?8:4);
        if(i<5 && value){read_exact(value,&vt,8);read_exact(value+0xD8,&flags,4);}
        printf("SURFACE_FIELD offset=%x value=%llx vt=%llx flags=%x\n",ctxslots[i],(unsigned long long)value,(unsigned long long)(vt-target_base),flags&0xFFFFFu);
    }
    /* Do not enter production's private account-focus fallback for an
     * unknown focus. The metadata-only counterpart never reads that text. */
    WCHAR menu_labels[MENU_COUNT][64];
    printf("MENU_RETURN reader=%d metadata_surface=%d\n",read_menu(&menu,menu_labels),
        login_state_native_surface(&menu,&context,&root,&special));
    BOOL public_focuses=sampled;
    for(unsigned i=0;i<2 && public_focuses;++i) {
        uintptr_t focus=0;BOOL known=FALSE;
        if(!read_exact(state.context+(i?0x120:0x118),&focus,8)){public_focuses=FALSE;break;}
        known=!focus || focus==state.button || dmc_closed_focus_member(&state,focus);
        for(unsigned j=0;j<menu.count && !known;++j)known=focus==menu.found.button[menu.order[j]].address;
        public_focuses=known;
    }
    printf("MENU_RETURN public_focuses=%d production_surface=%d\n",public_focuses,
        public_focuses && menu_native_surface(&menu,&context,&root,&special) && credits_other_contexts(&menu,context));
    if(sampled && !state.open) {
        DmcDocument post={0};DapState applied={0};LoadingProbe loading={0};
        BOOL source=dmc_sources(&state,&post),valid=source && dap_state(&post,&applied);
        BOOL phase=loading_probe_discover(menu.panel,&loading);
        printf("APPLY_RETURN sources=%d state=%d busy=%u changed=%u saved=%u dirty=%u selected=%d active=%d can_apply=%d loading_phase=%d menu_ready=%d game_calls=0 payloads=0\n",
            source,valid,applied.busy,applied.selected_changed,applied.saved,applied.dirty,post.id,applied.active,
            valid && dap_can_apply(&post,&applied),phase?(int)loading_probe_phase(&loading):-1,
            public_focuses && lg_menu_return(&menu));
    }
    BOOL content=!(full || metadata) || (sampled && state.open && dm_probe_contents(state.window,full) && dm_snapshot(&menu,&state));
    if(argc==4 && sampled && state.open)dm_probe_sources(&state);
    if(argc==4 && sampled && state.open) {
        DmcDocument *doc=(DmcDocument *)calloc(1,sizeof(DmcDocument));
        BOOL loaded=doc && dmc_layout(&menu,doc);
        printf("DOCUMENT loaded=%d stage=%u\n",loaded,dmc_diagnostic);
        DmcDocument source={0};BOOL source_ok=dmc_sources(&state,&source);
        if(source_ok) {
            printf("EDIT_SOURCE id=%d mods=%d local=%d dlc=%d\n",source.id,source.mod_count,source.local_count,source.dlc_count);
            for(int32_t i=0;i<source.mod_count && i<128;++i) {
                uintptr_t member=0,vt=0;int32_t id=0,playset_id=0,order=0;
                if(read_exact(source.mod_array+8u*i,&member,8) && read_exact(member,&vt,8) &&
                   read_exact(member+0x18,&id,4) && read_exact(member+0x20,&playset_id,4) && read_exact(member+0x1C,&order,4))
                    printf("EDIT_MOD_MEMBER i=%d vt=%llx id=%d playset_id=%d order_zero_based=%d\n",i,(unsigned long long)(vt-target_base),id,playset_id,order);
            }
        }
        if(loaded)for(unsigned g=0;g<2;++g) {
            DmcCategoryBinding binding={0};BOOL checked=dmc_category_binding_sample(doc,g,&binding);
            request.dlc_mods_kind=g+1;request.dlc_mods_header=doc->header[g];request.dlc_mods_playset=doc->playset;
            request.dlc_mods_id=doc->id;request.dlc_mods_expanded=doc->expanded[g];request.tester.ok_button=doc->header[g];wcscpy(request.label,g?L"Mody":L"DLC");
            printf("DOCUMENT_CATEGORY group=%u binding=%d event_state=%d manager=%llx required=%u index=%d flag=%u\n",g,checked,
                menu_action_state(&request,&native),(unsigned long long)binding.manager,binding.required,binding.index,binding.flag);
        }
        if(loaded) {
            printf("EDIT_CREATE pair=%d binding=%d SAVE_binding=%d payload_read=0\n",dme_create_pair(doc),dme_binding(doc,DME_CREATE,NULL),dme_binding(doc,DME_SAVE,NULL));
            unsigned char flags[5]={0};int32_t active=0;uintptr_t app=0,downloader=0,vt=0,dispatch=0;
            read_exact(doc->snapshot.mods+0x148,flags,5);read_exact(doc->backend+0xF0,&active,4);
            unsigned char changed=0;read_exact(doc->playset+0xA0,&changed,1);
            read_exact(target_base+0x8382498u,&app,8);read_exact(app+0x1A0,&downloader,8);
            read_exact(downloader,&vt,8);read_exact(vt+0xA0,&dispatch,8);
            printf("APPLY binding=%d busy=%u changed_selected=%u saved=%u flag14B=%u warned=%u dirty=%u selected=%d active=%d downloader_vt=%llx signal_dispatch=%llx\n",
                dme_binding(doc,DME_APPLY,NULL),flags[0],flags[1],flags[2],flags[3],flags[4],changed,doc->id,active,
                (unsigned long long)(vt-target_base),(unsigned long long)(dispatch-target_base));
            printf("APPLY issues_empty=%d\n",ach_pdx_equals(doc->playset+0x90,""));
            DapState apply_state;unsigned char apply_digest[32];
            BOOL apply_valid=dap_state(doc,&apply_state),pinned=dap_digest(doc,TRUE,apply_digest);
            request.dlc_mods_kind=DME_APPLY;request.dlc_mods_id=doc->id;request.dlc_mods_playset=doc->playset;
            request.tester.ok_button=doc->footer[1];request.confirmed=TRUE;request.dlc_mods_apply_armed=GetTickCount();
            memcpy(request.dlc_mods_apply_digest,apply_digest,32);wcscpy(request.label,L"Zastosuj zestaw");
            printf("APPLY_PRODUCTION state=%d can_apply=%d digest_valid=%d event_state=%d private_payloads=0 game_calls=0\n",
                apply_valid,apply_valid && dap_can_apply(doc,&apply_state),pinned,pinned && menu_action_state(&request,&native));
            SecureZeroMemory(apply_digest,sizeof(apply_digest));SecureZeroMemory(request.dlc_mods_apply_digest,32);
            for(unsigned g=0;g<2;++g)for(unsigned i=0;i<doc->rows[g];++i) {
                DmeBinding b={0};BOOL ok=dme_binding_sample(doc,g?DME_MOD:DME_DLC,&doc->row[g][i],&b);
                printf("EDIT_ROW group=%u index=%u type=%u order=%u binding=%d target_matches=%d\n",g,i,doc->row[g][i].type,doc->row[g][i].order,ok,
                    ok && b.target==((!g || doc->row[g][i].type==102)?doc->row[g][i].model:doc->snapshot.mods));
            }
        }
        if(loaded)for(unsigned area=0;area<DMC_AREAS;++area)for(unsigned item=0;item<dmc_count(doc,area);++item) {
            WCHAR speech[1024];char utf8[4096];BOOL ok=dmc_format(doc,area,item,speech,1024);
            /* Public list/flags only: never print the chosen playset name. */
            printf("DOCUMENT_ITEM area=%u index=%u valid=%d\n",area,item,ok);
            if(ok && area!=DMC_SET && WideCharToMultiByte(CP_UTF8,0,speech,-1,utf8,sizeof(utf8),NULL,NULL))printf("DOCUMENT_PUBLIC value=%s\n",utf8);
        }
        free(doc);
    }
    CloseHandle(target_handle);return typed && stable && content?0:8;
}
#endif
