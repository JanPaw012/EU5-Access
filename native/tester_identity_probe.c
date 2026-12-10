/* One-shot RPM diagnostic for the exact EXE's attached hardware tester.
 * No worker, callback, writes, input, memory scan or TEXT payload export.
 * The local tester walk mirrors build_tester_at_root's ordered guards so
 * each public TEXT is sampled only once (two Pdx samples internally). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static HANDLE target_handle;
static uintptr_t target_base;
static DWORD target_path(HMODULE module,WCHAR *path,DWORD capacity) {
    DWORD size=capacity;(void)module;
    return QueryFullProcessImageNameW(target_handle,0,path,&size)?size:0u;
}
#define GetCurrentProcess() target_handle
#define GetModuleHandleW(x) ((HMODULE)target_base)
#define GetModuleFileNameW(m,p,c) target_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(target_handle,a,b,c)
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"

static unsigned tid_first_stage;
static BOOL tid_fail(const char *scope,unsigned stage,uintptr_t node,unsigned id) {
    if(!tid_first_stage) tid_first_stage=stage;
    printf("TESTER_GUARD scope=%s stage=%u node=%llx id=%u error=%lu\n",scope,stage,
        (unsigned long long)node,id,(unsigned long)GetLastError());return FALSE;
}
static BOOL tid_number(const char *text,ULONGLONG limit,ULONGLONG *out) {
    ULONGLONG value=0;
    if(!text || !*text || !out)return FALSE;
    for(const char *p=text;*p;++p) {
        if(*p<'0' || *p>'9')return FALSE;
        unsigned digit=(unsigned)(*p-'0');
        if(digit>limit || value>(limit-digit)/10u)return FALSE;
        value=value*10u+digit;
    }
    if(!value)return FALSE;*out=value;return TRUE;
}
static BOOL tid_process(ULONGLONG creation) {
    FILETIME made,ended,kernel,user;
    return WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT &&
        GetProcessTimes(target_handle,&made,&ended,&kernel,&user) &&
        (((ULONGLONG)made.dwHighDateTime<<32)|made.dwLowDateTime)==creation;
}
static uintptr_t tid_rva(uintptr_t value) {
    return value>=target_base && value-target_base<0x9000000u?value-target_base:0u;
}
static BOOL tid_candidate(uintptr_t node,uintptr_t expected,Candidate *out,unsigned base) {
    uintptr_t vt=0,parent=0;uint32_t state=0;
    if(!read_exact(node,&vt,8))return tid_fail("candidate_read_vt",base,node,0);
    printf("TESTER_CANDIDATE node=%llx vt_rva=%llx expected_rva=%llx\n",
        (unsigned long long)node,(unsigned long long)tid_rva(vt),(unsigned long long)tid_rva(expected));
    if(vt!=expected)return tid_fail("candidate_vt",base+1u,node,0);
    if(!read_exact(node+0xF0u,&parent,8))return tid_fail("candidate_read_parent",base+2u,node,0);
    if(parent<0x10000u || parent>0x00007FFFFFFFFFFFULL)return tid_fail("candidate_parent",base+3u,node,0);
    if(!read_exact(node+0xD8u,&state,4))return tid_fail("candidate_read_state",base+4u,node,0);
    *out=(Candidate){node,parent,state};return TRUE;
}
static BOOL tid_children(uintptr_t node,uintptr_t out[256],uint32_t *count,unsigned base) {
    uintptr_t array=0,again=0;uint32_t repeat=0;
    if(!read_exact(node+0xF8u,&array,8))return tid_fail("children_array",base,node,0);
    if(!read_exact(node+0x104u,count,4))return tid_fail("children_count",base+1u,node,0);
    if(*count>256u)return tid_fail("children_bound",base+2u,node,*count);
    if(*count && !read_exact(array,out,(SIZE_T)*count*8u))return tid_fail("children_read",base+3u,node,*count);
    if(!read_exact(node+0xF8u,&again,8) || again!=array ||
       !read_exact(node+0x104u,&repeat,4) || repeat!=*count)return tid_fail("children_stability",base+4u,node,*count);
    return TRUE;
}
/* Only used if production discovery refuses. Its dialogs-only policy is
 * mirrored; no menu subtree, TEXT or global scan is visited here. */
static BOOL tid_roots_guard(void) {
    unsigned char table[GUI_ROOT_SLOTS*16u],again[sizeof(table)];
    uintptr_t contexts[GUI_ROOT_SLOTS],roots[GUI_ROOT_SLOTS];unsigned total=0u,tools_total=0u;
    uintptr_t address=target_base+GUI_ROOT_TABLE_RVA;
    if(!read_exact(address,table,sizeof(table)))return tid_fail("root_table",10u,address,0);
    for(unsigned slot=0;slot<GUI_ROOT_SLOTS;++slot) {
        const unsigned char *entry=table+slot*16u;uintptr_t context=0,root=0,vt=0,parent=0;
        uintptr_t children[256],repeat[256];uint32_t count=0,again_count=0;unsigned tools=0u;
        memcpy(&context,entry,8);
        if(!context) {for(unsigned k=0;k<16u;++k)if(entry[k])return tid_fail("root_null_slot",11u,address,slot);continue;}
        if(entry[8]!=1u)return tid_fail("root_slot_tag",12u,context,slot);
        for(unsigned k=9u;k<16u;++k)if(entry[k])return tid_fail("root_slot_tail",13u,context,slot);
        if(context<0x10000u || context>0x00007FFFFFFFFFFFULL ||
           !read_exact(context+0xD8u,&root,8) || root<0x10000u || root>0x00007FFFFFFFFFFFULL)
            return tid_fail("root_pointer",14u,context,slot);
        if(!read_exact(root,&vt,8) || vt!=target_base+WIDGET_VTABLE_RVA)return tid_fail("root_vt",15u,root,slot);
        if(!read_exact(root+0xF0u,&parent,8) || parent)return tid_fail("root_parent",16u,root,slot);
        if(!object_name_is(root,"_root_"))return tid_fail("root_name",17u,root,slot);
        if(!gui_tree_children(root,children,&count))return tid_fail("root_children",18u,root,slot);
        for(unsigned k=0;k<total;++k)if(contexts[k]==context || roots[k]==root)return tid_fail("root_duplicate",19u,root,slot);
        contexts[total]=context;roots[total++]=root;
        for(unsigned k=0;k<count;++k) {
            if(!read_exact(children[k],&vt,8))return tid_fail("root_child_vt_read",20u,children[k],k);
            if(!object_name_is(children[k],"_tools_dialog_"))continue;
            if(vt!=target_base+WIDGET_VTABLE_RVA || tools_total>=MAX_TOOL_DIALOGS)return tid_fail("tools_vt_bound",21u,children[k],k);
            Candidate candidate={0};
            if(read_candidate(children[k],vt,&candidate) && object_name_is(children[k],"_tools_dialog_"))++tools_total;
            ++tools;
        }
        if(tools!=1u)return tid_fail("tools_per_root",22u,root,tools);
        if(!read_exact(context+0xD8u,&parent,8) || parent!=root ||
           !gui_tree_children(root,repeat,&again_count) || again_count!=count || memcmp(children,repeat,(SIZE_T)count*8u))
            return tid_fail("root_repeat",23u,root,slot);
    }
    if(!total || total>GUI_ROOT_EXPECTED_CONTEXTS || tools_total!=total)return tid_fail("root_complete_count",24u,address,total);
    if(!read_exact(address,again,sizeof(again)) || memcmp(table,again,sizeof(table)))return tid_fail("root_table_repeat",25u,address,total);
    printf("TESTER_ROOT_DIAGNOSTIC result=1 roots=%u tools=%u\n",total,tools_total);return TRUE;
}
/* Same tagged PdxString validation as pdx_read_utf8/read_text_field, plus
 * first-failure metadata. No bytes or decoded characters are printed. */
static BOOL tid_text(uintptr_t node,unsigned id,WCHAR out[MAX_TESTER_TEXT]) {
    unsigned char header[16],again[16];char bytes[MAX_TESTER_TEXT],repeat[MAX_TESTER_TEXT];
    uintptr_t pointer=0u;uint32_t size=0u,capacity=0u;unsigned stage=0u;BOOL ok=FALSE;
    out[0]=0;
    if(!read_exact(node+0x3C8u,header,16)) {stage=100u;goto done;}
    if(!(header[15]&0x80u)) {
        size=header[15];capacity=15u;
        if(size>14u || size>MAX_TESTER_TEXT-1u || header[size] || (size && memchr(header,0,size))) {stage=101u;goto done;}
        memcpy(bytes,header,size+1u);
    } else {
        memcpy(&pointer,header,8);memcpy(&size,header+8,4);memcpy(&capacity,header+12,4);capacity&=0x7FFFFFFFu;
        if(size>MAX_TESTER_TEXT-1u || capacity<=size || pointer<0x10000u || pointer>0x00007FFFFFFFFFFFULL-size-1u) {stage=102u;goto done;}
        if(!read_exact(pointer,bytes,(SIZE_T)size+1u)) {stage=103u;goto done;}
        if(bytes[size] || (size && memchr(bytes,0,size))) {stage=104u;goto done;}
        if(!read_exact(pointer,repeat,(SIZE_T)size+1u) || memcmp(bytes,repeat,(SIZE_T)size+1u)) {stage=105u;goto done;}
    }
    if(!read_exact(node+0x3C8u,again,16) || memcmp(header,again,16)) {stage=106u;goto done;}
    if(!size) {stage=107u;goto done;}
    if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,-1,out,MAX_TESTER_TEXT)<=0) {stage=108u;goto done;}
    ok=TRUE;
done:
    printf("TESTER_TEXT id=%u node=%llx read=%d stage=%u tag15=%u bytes=%u capacity=%u wchar_length=%u payload_exported=0\n",
        id,(unsigned long long)node,ok,stage,stage==100u?0u:header[15],size,capacity,ok?(unsigned)wcslen(out):0u);
    SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(repeat,sizeof(repeat));
    return ok?TRUE:tid_fail("text_read",stage,node,id);
}
static BOOL tid_build(uintptr_t address,Tester *tester) {
    Candidate root={0},window={0},button={0},row={0};uintptr_t children[256],nodes[128],parents[128];
    uintptr_t buttons[TESTER_LOCALE_COUNT]={0},labels[TESTER_LOCALE_COUNT]={0};
    unsigned button_counts[TESTER_LOCALE_COUNT]={0},head=0u,tail=0u,title_count=0u,message_count=0u;
    uint32_t count=0u;int title_language=-1,message_language=-1;
    ZeroMemory(tester,sizeof(*tester));
    if(!tid_candidate(address,target_base+WIDGET_VTABLE_RVA,&root,30u))return FALSE;
    if(!object_name_is(address,"_tools_dialog_"))return tid_fail("tester_tools_name",35u,address,0);
    if(!object_name_is(root.parent,"_root_"))return tid_fail("tester_root_name",36u,root.parent,0);
    if(!linked_child(root.parent,address))return tid_fail("tester_root_link",37u,address,0);
    if(!tid_children(address,children,&count,40u))return FALSE;
    if(count!=1u)return tid_fail("tester_window_count",45u,address,count);
    if(!tid_candidate(children[0],target_base+WINDOW_VTABLE_RVA,&window,50u))return FALSE;
    if(window.parent!=address)return tid_fail("tester_window_parent",55u,window.address,0);
    tester->root=address;tester->window=window.address;nodes[tail]=window.address;parents[tail++]=address;
    while(head<tail) {
        uintptr_t node=nodes[head],parent=0u,vt=0u;
        for(unsigned i=0;i<head;++i)if(nodes[i]==node)return tid_fail("tester_bfs_duplicate",60u,node,head);
        if(!read_exact(node,&vt,8))return tid_fail("tester_bfs_vt",61u,node,head);
        if(!read_exact(node+0xF0u,&parent,8) || parent!=parents[head])return tid_fail("tester_bfs_parent",62u,node,head);
        printf("TESTER_NODE id=%u node=%llx vt_rva=%llx parent=%llx\n",head,(unsigned long long)node,
            (unsigned long long)tid_rva(vt),(unsigned long long)parent);
        if(vt==target_base+TEXT_VTABLE_RVA) {
            WCHAR value[MAX_TESTER_TEXT]={0};
            if(!tid_text(node,head,value)) {SecureZeroMemory(value,sizeof(value));return FALSE;}
            for(unsigned locale=0;locale<TESTER_LOCALE_COUNT;++locale) {
                const TesterLocale *known=&tester_locales[locale];size_t prefix=wcslen(known->intro);
                BOOL title=!wcscmp(value,known->title),intro=!wcsncmp(value,known->intro,prefix) && value[prefix],ok=!wcscmp(value,known->button);
                if(title || intro || ok)printf("TESTER_LOCALE id=%u locale=%u title=%d intro=%d button=%d\n",head,locale,title,intro,ok);
                if(title) {
                    if(++title_count!=1u || wcslen(value)>=64u) {SecureZeroMemory(value,sizeof(value));return tid_fail("tester_title_exact_count",70u,node,title_count);}
                    title_language=(int)locale;tester->title=node;
                }
                if(intro) {
                    if(++message_count!=1u) {SecureZeroMemory(value,sizeof(value));return tid_fail("tester_intro_exact_count",71u,node,message_count);}
                    message_language=(int)locale;tester->message=node;
                }
                if(ok && read_candidate(parent,target_base+BUTTON_VTABLE_RVA,&button)) {
                    if(++button_counts[locale]!=1u) {SecureZeroMemory(value,sizeof(value));return tid_fail("tester_button_exact_count",72u,parent,locale);}
                    buttons[locale]=button.address;labels[locale]=node;
                }
            }
            SecureZeroMemory(value,sizeof(value));
        }
        if(!tid_children(node,children,&count,80u))return FALSE;
        if(tail+count>128u)return tid_fail("tester_bfs_bound",85u,node,tail+count);
        for(unsigned i=0;i<count;++i) {nodes[tail]=children[i];parents[tail++]=node;}
        ++head;
    }
    printf("TESTER_COUNTS nodes=%u titles=%u intros=%u title_locale=%d intro_locale=%d buttons_for_locale=%u\n",
        tail,title_count,message_count,title_language,message_language,title_language>=0?button_counts[title_language]:0u);
    if(title_count!=1u || message_count!=1u || title_language<0 || title_language!=message_language || button_counts[title_language]!=1u)
        return tid_fail("tester_locale_complete",90u,address,tail);
    tester->ok_text=labels[title_language];tester->ok_button=buttons[title_language];
    if(!tid_candidate(tester->ok_button,target_base+BUTTON_VTABLE_RVA,&button,110u) ||
       !tid_candidate(button.parent,target_base+TESTER_ROW_VTABLE_RVA,&row,120u))return FALSE;
    if(!linked_child(row.address,button.address))return tid_fail("tester_row_link",125u,row.address,0);
    if(!tid_children(row.address,children,&count,130u))return FALSE;
    if(count!=1u || children[0]!=button.address)return tid_fail("tester_row_single_button",135u,row.address,count);
    return TRUE;
}
static BOOL tid_tool_state(const Found *found,uintptr_t expected) {
    unsigned matches=0u,active=0u;
    if(!found->tool_dialog_count || found->tool_dialog_count>MAX_TOOL_DIALOGS)return tid_fail("tool_state_count",140u,0,found->tool_dialog_count);
    for(unsigned i=0;i<found->tool_dialog_count;++i) {
        Candidate root={0};uintptr_t children[256],siblings[256],parent=found->tool_dialogs[i].parent;uint32_t count=0,sibling_count=0;
        if(!tid_candidate(found->tool_dialogs[i].address,target_base+WIDGET_VTABLE_RVA,&root,150u))return FALSE;
        if(root.parent!=parent || !object_name_is(root.address,"_tools_dialog_") || !object_name_is(root.parent,"_root_") ||
           !linked_child(root.parent,root.address))return tid_fail("tool_state_identity",155u,root.address,i);
        if(!tid_children(root.address,children,&count,160u))return FALSE;
        if(root.address==expected) {if(count!=1u)return tid_fail("tool_state_active",165u,root.address,count);++active;}
        else if(count)return tid_fail("tool_state_other_open",166u,root.address,count);
        unsigned j=0;for(;j<i;++j)if(found->tool_dialogs[j].parent==parent)break;
        if(j<i)continue;
        if(!tid_children(parent,siblings,&sibling_count,170u))return FALSE;
        for(j=0;j<sibling_count;++j) {
            unsigned char name[64];unsigned known=0u;
            if(!read_exact(siblings[j]+0x198u,name,sizeof(name)))return tid_fail("tool_state_sibling_name",175u,siblings[j],j);
            if(!field_equals(name,"_tools_dialog_"))continue;
            for(unsigned k=0;k<found->tool_dialog_count;++k)if(found->tool_dialogs[k].address==siblings[j] && found->tool_dialogs[k].parent==parent)++known;
            if(known!=1u)return tid_fail("tool_state_sibling_complete",176u,siblings[j],known);
            ++matches;
        }
    }
    return (matches==found->tool_dialog_count && active==(expected?1u:0u)) || tid_fail("tool_state_total",177u,expected,matches);
}
int main(int argc,char **argv) {
    ULONGLONG pid=0u,creation=0u;int result=2;Found found={0};Tester tester={0};
    if(argc!=3 || !tid_number(argv[1],MAXDWORD,&pid) || !tid_number(argv[2],UINT64_MAX,&creation))return 1;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle || !tid_process(creation))goto done;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(modules==INVALID_HANDLE_VALUE)goto done;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL exact=Module32FirstW(modules,&module) && !_wcsicmp(module.szModule,L"eu5.exe");CloseHandle(modules);
    if(!exact)goto done;target_base=(uintptr_t)module.modBaseAddr;
    if(!exact_game_hash()) {result=3;goto done;}
    printf("TESTER_IDENTITY pid=%llu creation=%llu exact_exe=1 table_rva=%x native_calls=0 payload_exported=0 scan=0 oneshot=1\n",pid,creation,GUI_ROOT_TABLE_RVA);
    BOOL discovered=discover_gui_dialogs_from_roots(&found);
    printf("TESTER_DISCOVERY production=%d tools=%u\n",discovered,found.tool_dialog_count);
    if(!discovered) {tid_roots_guard();result=4;goto done;}
    BOOL roots_before=gui_roots_match_found(&found);printf("TESTER_ROOT_MATCH before=%d\n",roots_before);
    if(!roots_before) {tid_fail("root_match_before",180u,target_base+GUI_ROOT_TABLE_RVA,0);result=4;goto done;}
    unsigned active=0u;uintptr_t active_root=0u;
    for(unsigned i=0;i<found.tool_dialog_count;++i) {
        uintptr_t children[256];uint32_t count=0;
        if(!tid_children(found.tool_dialogs[i].address,children,&count,190u)) {result=5;goto done;}
        printf("TESTER_TOOLS index=%u node=%llx parent=%llx children=%u\n",i,
            (unsigned long long)found.tool_dialogs[i].address,(unsigned long long)found.tool_dialogs[i].parent,count);
        if(count) {++active;active_root=found.tool_dialogs[i].address;}
    }
    if(active!=1u) {tid_fail("find_tester_active_count",195u,active_root,active);result=5;goto done;}
    BOOL identified=tid_build(active_root,&tester);
    printf("TESTER_FIND ordered_production_guards=1 duplicate_text_walk=0 result=%d first_stage=%u\n",identified,tid_first_stage);
    BOOL state=tid_tool_state(&found,active_root);
    BOOL stable=gui_roots_match_found(&found) && tid_process(creation);
    printf("TESTER_PROOF identified=%d tool_state=%d roots_after=%d first_stage=%u native_calls=0 payload_exported=0\n",identified,state,stable,tid_first_stage);
    result=identified && state && stable?0:6;
done:
    printf("TESTER_EXIT code=%d first_stage=%u error=%lu\n",result,tid_first_stage,(unsigned long)GetLastError());
    SecureZeroMemory(&tester,sizeof(tester));if(target_handle)CloseHandle(target_handle);return result;
}
