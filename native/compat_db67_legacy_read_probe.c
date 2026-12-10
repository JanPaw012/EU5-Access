/* Separate metadata/public-label probe using unchanged production542F readers.
 * No worker, native event, process writes, hooks, input, or broad discovery.
 * Permission ranges prevent legacy prefix probes from following arbitrary
 * pointers. Only technical names and ID1..9 public caption payloads are admitted. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define EU5ACCESS_READONLY_RESEARCH
#define EU5ACCESS_DB67_LEGACY_READ_EXE
#include "compat_db67_legacy_read_profile.h"
#define LP_NODE_LIMIT 1024u
#define LP_RANGE_LIMIT 12288u
#define LP_SESSION_PID 47740u
#define LP_SESSION_CREATION UINT64_C(134388383042308989)
typedef struct LpRange {uintptr_t address;SIZE_T size;unsigned kind;} LpRange;
static HANDLE lp_process;static uintptr_t lp_base;
static LpRange lp_ranges[LP_RANGE_LIMIT];static unsigned lp_range_count;
static unsigned lp_reads,lp_denied,lp_caption_reads;static SIZE_T lp_bytes;
static DWORD lp_started;static const char *lp_reason;
#ifdef EU5_LEGACY_READ_SELFTEST
static BOOL lp_fixture_raw(uintptr_t,void *,SIZE_T,SIZE_T *);
#endif
static BOOL lp_pointer(uintptr_t p){return p>=0x10000u && p<=UINT64_C(0x00007fffffffffff);}
static BOOL lp_fail(const char *reason){if(!lp_reason)lp_reason=reason;return FALSE;}
static BOOL lp_allow(uintptr_t address,SIZE_T size,unsigned kind) {
    if(!size || !lp_pointer(address) || size-1>UINT64_C(0x00007fffffffffff)-address)return lp_fail("range_bounds");
    for(unsigned i=0;i<lp_range_count;++i)if(lp_ranges[i].address==address && lp_ranges[i].size==size && lp_ranges[i].kind==kind)return TRUE;
    if(lp_range_count==LP_RANGE_LIMIT)return lp_fail("range_budget");
    lp_ranges[lp_range_count++]=(LpRange){address,size,kind};return TRUE;
}
static BOOL WINAPI lp_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T size,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;unsigned allowed=0;*got=0;(void)process;
    if(!size || !out || !lp_pointer(at) || size-1>UINT64_C(0x00007fffffffffff)-at)return FALSE;
    for(unsigned i=0;i<lp_range_count;++i) {
        const LpRange *r=&lp_ranges[i];
        if(at>=r->address && at-r->address<=r->size && size<=r->size-(at-r->address)){allowed=r->kind+1;break;}
    }
    if(!allowed){++lp_denied;return FALSE;}
    if(++lp_reads>40000u || size>4u*1024u*1024u-lp_bytes || GetTickCount()-lp_started>5000u)return lp_fail("read_budget");
    lp_bytes+=size;if(allowed==3u)++lp_caption_reads;
#ifdef EU5_LEGACY_READ_SELFTEST
    return lp_fixture_raw(at,out,size,got);
#else
    return ReadProcessMemory(lp_process,address,out,size,got);
#endif
}
static DWORD lp_path(HMODULE module,WCHAR *path,DWORD capacity) {
    DWORD n=capacity;(void)module;return QueryFullProcessImageNameW(lp_process,0,path,&n)?n:0;
}
#define GetCurrentProcess() lp_process
#define GetModuleHandleW(x) ((HMODULE)lp_base)
#define GetModuleFileNameW(m,p,n) lp_path(m,p,n)
#define ReadProcessMemory lp_rpm
#include "eu5access_inprocess.c"
#undef ReadProcessMemory
#undef GetModuleFileNameW
#undef GetModuleHandleW
#undef GetCurrentProcess

typedef struct LpNode {
    uintptr_t address,vt,parent,context,array;uint32_t flags,count,capacity;
    char name[64];unsigned depth;
} LpNode;
typedef struct LpSnapshot {
    Menu menu;LpNode nodes[LP_NODE_LIMIT];unsigned nodes_count;
    uintptr_t roots[2],contexts[2],public_button[10];unsigned root_count;
} LpSnapshot;
typedef struct LpResult {
    unsigned context,root_count,menu_count,labels_match[10],pdx_match[10],length[10];
    uint32_t settings_flags,achievements_flags;unsigned settings_count,achievements_count;
    unsigned stable,complete_nine;
} LpResult;
static void lp_reset(void) {
    lp_range_count=lp_reads=lp_denied=lp_caption_reads=0;lp_bytes=0;lp_reason=NULL;lp_started=GetTickCount();
}
static BOOL lp_string(uintptr_t field,unsigned kind,char value[64]) {
    unsigned char header[16];unsigned length=0;char repeat[64];uintptr_t payload=0;uint32_t n=0,capacity=0;
    ZeroMemory(value,64);
    if(!lp_allow(field,64,kind) || !read_exact(field,header,16))return lp_fail("string_header");
    if(header[15]&0x80u) {
        memcpy(&payload,header,8);memcpy(&n,header+8,4);memcpy(&capacity,header+12,4);capacity&=0x7fffffffu;
        if(n>63u || capacity<=n || !lp_pointer(payload) || !lp_allow(payload,(SIZE_T)n+1,kind))return lp_fail("string_bounds");
    }
    BOOL okay=pdx_read_utf8(field,value,repeat,63,&length);
    SecureZeroMemory(repeat,sizeof(repeat));SecureZeroMemory(header,sizeof(header));
    return okay || lp_fail("string_invalid");
}
static LpNode *lp_find(LpSnapshot *s,uintptr_t at) {
    for(unsigned i=0;i<s->nodes_count;++i)if(s->nodes[i].address==at)return &s->nodes[i];return NULL;
}
static LpNode *lp_node(LpSnapshot *s,uintptr_t at,uintptr_t parent,uintptr_t context,unsigned depth) {
    LpNode *old=lp_find(s,at);if(old)return old;
    if(s->nodes_count==LP_NODE_LIMIT || depth>32 || !lp_pointer(at)){lp_fail("node_budget");return NULL;}
    const unsigned offset[]={0,0xD8,0xE0,0xF0,0xF8,0x100,0x104};
    const unsigned bytes[]={8,4,8,8,8,4,4};
    for(unsigned i=0;i<7;++i)if(!lp_allow(at+offset[i],bytes[i],0))return NULL;
    LpNode value={0};value.address=at;value.depth=depth;
    if(!read_exact(at,&value.vt,8) || value.vt<lp_base || value.vt>=lp_base+DB67_SIZE_OF_IMAGE ||
       !read_exact(at+0xD8,&value.flags,4) || !read_exact(at+0xE0,&value.context,8) ||
       !read_exact(at+0xF0,&value.parent,8) || value.parent!=parent || value.context!=context ||
       !read_exact(at+0xF8,&value.array,8) || !read_exact(at+0x100,&value.capacity,4) ||
       !read_exact(at+0x104,&value.count,4) || value.count>256 || value.capacity<value.count ||
       value.capacity>65536 || (value.count && !lp_allow(value.array,(SIZE_T)value.count*8,0)) ||
       !lp_string(at+0x198,1,value.name)){lp_fail("node_identity");return NULL;}
    s->nodes[s->nodes_count]=value;return &s->nodes[s->nodes_count++];
}
static BOOL lp_children(LpSnapshot *s,LpNode *node,uintptr_t children[256],uint32_t *count) {
    if(!child_list(node->address,children,count) || *count!=node->count)return lp_fail("children_changed");
    for(unsigned i=0;i<*count;++i) {
        for(unsigned j=0;j<i;++j)if(children[i]==children[j])return lp_fail("duplicate_child");
        LpNode *known=lp_find(s,children[i]);
        if(known && known->parent!=node->address)return lp_fail("child_owner");
        if(!lp_node(s,children[i],node->address,node->context,node->depth+1))return FALSE;
    }
    return gui_tree_children(node->address,children,count) || lp_fail("child_links");
}
static void lp_inspect_metadata(uintptr_t address,uintptr_t vt,Found *found) {
    /* This entry never passes Button or Textbox to legacy inspect_object. */
    if(vt==lp_base+WINDOW_VTABLE_RVA || vt==lp_base+WIDGET_VTABLE_RVA)
        inspect_object(address,vt,found,lp_base+BUTTON_VTABLE_RVA,lp_base+TEXT_VTABLE_RVA,
                       lp_base+WINDOW_VTABLE_RVA,lp_base+WIDGET_VTABLE_RVA);
}
static BOOL lp_discover(LpSnapshot *s) {
    unsigned char table[256];Found *f=&s->menu.found;
    if(!lp_allow(lp_base+DB67_ROOT_TABLE_RVA,sizeof(table),0) || !read_exact(lp_base+DB67_ROOT_TABLE_RVA,table,sizeof(table)))return lp_fail("root_table");
    for(unsigned slot=0;slot<16;++slot) {
        uintptr_t context=0,root=0;if(!gui_root_slot_context(table+slot*16,&context))return lp_fail("root_slot");
        if(!context)continue;if(s->root_count==2)return lp_fail("root_count");
        if(!lp_allow(context+0xD8,8,0) || !read_exact(context+0xD8,&root,8))return lp_fail("context_root");
        for(unsigned j=0;j<s->root_count;++j)if(s->roots[j]==root || s->contexts[j]==context)return lp_fail("duplicate_root");
        LpNode *r=lp_node(s,root,0,context,0);if(!r || r->vt!=lp_base+WIDGET_VTABLE_RVA || strcmp(r->name,"_root_"))return lp_fail("root_identity");
        s->roots[s->root_count]=root;s->contexts[s->root_count++]=context;
        uintptr_t children[256];uint32_t count=0;unsigned tools=0;
        if(!lp_children(s,r,children,&count))return FALSE;
        for(unsigned i=0;i<count;++i) {
            LpNode *n=lp_find(s,children[i]);
            if(!strcmp(n->name,"_tools_dialog_")) {
                if(n->vt!=lp_base+WIDGET_VTABLE_RVA)return lp_fail("tool_type");
                lp_inspect_metadata(n->address,n->vt,f);++tools;
                /* Must register children as metadata, without reading dialog text. */
                uintptr_t ch[256];uint32_t cn=0;if(!lp_children(s,n,ch,&cn))return FALSE;
            } else if(!strcmp(n->name,"windows_layer") || !strcmp(n->name,"_layer_")) {
                if(n->vt!=lp_base+WIDGET_VTABLE_RVA)return lp_fail("layer_type");
                uintptr_t ch[256];uint32_t cn=0;if(!lp_children(s,n,ch,&cn))return FALSE;
                for(unsigned j=0;j<cn;++j) {
                    LpNode *w=lp_find(s,ch[j]);
                    if(!strcmp(n->name,"windows_layer"))lp_inspect_metadata(w->address,w->vt,f);
                    else if(!strcmp(w->name,"mainmenu_panel")) {
                        if(f->panels || w->vt!=lp_base+UBER_WIDGET_VTABLE_RVA || !read_candidate(w->address,w->vt,&f->panel))return lp_fail("panel_identity");
                        ++f->panels;
                    }
                }
            }
        }
        if(tools!=1)return lp_fail("tool_count");
    }
    if(s->root_count!=2 || f->tool_dialog_count!=2 || f->panels!=1 || !gui_roots_match_found(f))return lp_fail("root_panel_count");
    return TRUE;
}
static BOOL lp_panel(LpSnapshot *s) {
    Found *f=&s->menu.found;uintptr_t queue[LP_NODE_LIMIT];unsigned head=0,tail=1;queue[0]=f->panel.address;
    while(head<tail) {
        LpNode *n=lp_find(s,queue[head++]);if(!n)return lp_fail("panel_node_missing");
        if(n->vt==lp_base+BUTTON_VTABLE_RVA) {
            unsigned id=0;for(unsigned j=1;j<10;++j)if(button_names[j] && !strcmp(n->name,button_names[j]))id=j;
            if(id){if(++f->buttons[id]!=1 || !read_candidate(n->address,n->vt,&f->button[id]))return lp_fail("duplicate_button");s->public_button[id]=n->address;}
            /* Non-public buttons (including Continue) cannot expose child text. */
            if(!id && n->name[0])continue;
        }
        if(n->vt==lp_base+TEXT_VTABLE_RVA)continue;
        uintptr_t children[256];uint32_t count=0;if(!lp_children(s,n,children,&count) || tail+count>LP_NODE_LIMIT)return lp_fail("panel_budget");
        for(unsigned i=0;i<count;++i){for(unsigned j=0;j<tail;++j)if(queue[j]==children[i])return lp_fail("panel_cycle");queue[tail++]=children[i];}
    }
    if(f->buttons[7]!=1)return lp_fail("settings_button_missing");
    for(unsigned i=0;i<tail;++i) {
        LpNode *n=lp_find(s,queue[i]);
        if(n->vt==lp_base+BUTTON_VTABLE_RVA && !n->name[0] && n->parent==f->button[7].parent &&
           directly_before(n->parent,n->address,f->button[7].address)) {
            if(s->public_button[6])return lp_fail("anonymous_duplicate");s->public_button[6]=n->address;
        }
    }
    unsigned captions[10]={0};
    for(unsigned i=0;i<tail;++i) {
        LpNode *n=lp_find(s,queue[i]);if(n->vt!=lp_base+TEXT_VTABLE_RVA)continue;
        uintptr_t owner=owning_button(n->parent,lp_base+BUTTON_VTABLE_RVA);unsigned id=0;
        for(unsigned j=1;j<10;++j)if(s->public_button[j] && s->public_button[j]==owner)id=j;
        if(!id)continue;
        if(++captions[id]!=1)return lp_fail("duplicate_public_textbox");
        char value[64];
        if(!lp_string(n->address+C0DB_TEXTBOX_APPLIED_TEXT_OFFSET,2,value))return FALSE;
        BOOL match=!strcmp(value,label_texts[id]);SecureZeroMemory(value,sizeof(value));
        if(!match)return lp_fail("public_literal_mismatch");
        Candidate text;if(!read_candidate(n->address,n->vt,&text))return lp_fail("caption_identity");
        f->textbox_candidates[f->textbox_candidate_count++]=text;
    }
    return TRUE;
}
static BOOL lp_collect(LpResult *out) {
    static LpSnapshot s;WCHAR labels[10][64]={{0}};char bytes[64],repeat[64];BOOL okay=FALSE;
    ZeroMemory(out,sizeof(*out));ZeroMemory(&s,sizeof(s));RdsScope *scope=rds_begin();
    if(!scope)return lp_fail("scope_unavailable");
    if(!lp_discover(&s) || !lp_panel(&s) || !resolve_achievements_window(&s.menu.found))goto finish;
    out->root_count=s.root_count;out->settings_count=s.menu.found.settings_windows;out->achievements_count=s.menu.found.achievements_windows;
    out->settings_flags=s.menu.found.settings.state;out->achievements_flags=s.menu.found.achievements.state;
    if(!build_menu_from_found(&s.menu)) {lp_fail("legacy_build_refused");goto finish;}
    s.menu.root_snapshot=TRUE;out->menu_count=s.menu.count;
    for(unsigned i=0;i<s.menu.count;++i)if(!s.menu.order[i]){lp_fail("id0_forbidden");goto finish;}
    out->context=(unsigned)read_menu(&s.menu,labels);
    if(out->context!=CONTEXT_MENU){lp_fail(out->context==CONTEXT_BLOCKED?"legacy_menu_blocked":"legacy_menu_lost");goto finish;}
    for(unsigned i=0;i<s.menu.count;++i) {
        unsigned id=s.menu.order[i],length=0;
        if(!pdx_read_utf8(s.menu.found.textbox[id].address+C0DB_TEXTBOX_APPLIED_TEXT_OFFSET,bytes,repeat,63,&length) || strcmp(bytes,label_texts[id])){
            lp_fail("pdx_public_mismatch");goto finish;
        }
        out->labels_match[id]=labels[id][0]!=0;out->pdx_match[id]=1;out->length[id]=(unsigned)wcslen(labels[id]);
    }
    okay=TRUE;
finish:
    /* Even BLOCKED state metadata is published only after dependency rechecks. */
    out->stable=rds_finish(scope,TRUE);
    if(!out->stable){lp_fail("dependencies_changed");okay=FALSE;out->settings_flags=out->achievements_flags=0;}
    if(!okay){ZeroMemory(out->labels_match,sizeof(out->labels_match));ZeroMemory(out->pdx_match,sizeof(out->pdx_match));ZeroMemory(out->length,sizeof(out->length));}
    else {out->complete_nine=out->menu_count==9;for(unsigned id=1;id<10;++id)out->complete_nine&=out->labels_match[id]&&out->pdx_match[id];}
    SecureZeroMemory(labels,sizeof(labels));SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(repeat,sizeof(repeat));SecureZeroMemory(&s,sizeof(s));
    return okay;
}
#ifndef EU5_LEGACY_READ_SELFTEST
static BOOL lp_identity(void) {
    FILETIME a,b,c,d;DWORD code=0;
    return GetExitCodeProcess(lp_process,&code) && code==STILL_ACTIVE &&
        GetProcessTimes(lp_process,&a,&b,&c,&d) && (((uint64_t)a.dwHighDateTime<<32)|a.dwLowDateTime)==LP_SESSION_CREATION;
}
static BOOL lp_decimal(const char *text,uint64_t *value) {
    *value=0;if(!text || !*text)return FALSE;
    for(;*text;++text){if(*text<'0' || *text>'9' || *value>(UINT64_MAX-(unsigned)(*text-'0'))/10)return FALSE;*value=*value*10+(unsigned)(*text-'0');}
    return TRUE;
}
static void lp_print_result(const LpResult *r,BOOL okay) {
    printf("{\"kind\":\"EU5DB67LegacyMenuReadProbe\",\"schema\":1,\"status\":\"%s\",\"reason\":\"%s\",\"pid\":%u,\"creation\":%llu,",
        okay?"read_confirmed":"refused",lp_reason?lp_reason:"none",LP_SESSION_PID,(unsigned long long)LP_SESSION_CREATION);
    printf("\"context\":%u,\"roots\":%u,\"menu_count\":%u,\"complete_nine\":%s,\"stable\":%s,\"settings_count\":%u,\"achievements_count\":%u,",
        r->context,r->root_count,r->menu_count,r->complete_nine?"true":"false",r->stable?"true":"false",r->settings_count,r->achievements_count);
    printf("\"settings_flags\":%u,\"settings_flags16\":%u,\"settings_flags20\":%u,\"settings_flags22\":%u,",
        r->settings_flags,r->settings_flags&0xffffu,r->settings_flags&0xfffffu,r->settings_flags&0x3fffffu);
    printf("\"achievements_flags\":%u,\"achievements_flags16\":%u,\"achievements_flags20\":%u,\"achievements_flags22\":%u,\"labels\":[",
        r->achievements_flags,r->achievements_flags&0xffffu,r->achievements_flags&0xfffffu,r->achievements_flags&0x3fffffu);
    for(unsigned id=1;id<10;++id){if(id>1)printf(",");printf("{\"id\":%u,\"legacy_match\":%s,\"pdx_match\":%s,\"utf16_length\":%u}",
        id,r->labels_match[id]?"true":"false",r->pdx_match[id]?"true":"false",r->length[id]);}
    printf("],\"reads\":%u,\"bytes\":%llu,\"denied_out_of_scope_reads\":%u,\"public_caption_reads\":%u,\"game_calls\":0,\"private_payload_reads\":0,\"id0_payload_reads\":0,\"memory_scan\":false,\"hooks\":0,\"input\":0,\"action_ready\":false}\n",
        lp_reads,(unsigned long long)lp_bytes,lp_denied,lp_caption_reads);
}
int main(int argc,char **argv) {
    uint64_t pid=0,creation=0;LpResult result={0};BOOL okay=FALSE;WCHAR path[32768];DWORD path_size=32768;
    if(argc!=3 || !lp_decimal(argv[1],&pid) || !lp_decimal(argv[2],&creation) || pid!=LP_SESSION_PID || creation!=LP_SESSION_CREATION)return 1;
    lp_reset();lp_process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!lp_process || !lp_identity() || !QueryFullProcessImageNameW(lp_process,0,path,&path_size) || !exact_game_hash()){
        lp_fail("process_or_exe_identity");goto done;
    }
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(modules==INVALID_HANDLE_VALUE){lp_fail("module_snapshot");goto done;}
    MODULEENTRY32W m={0};m.dwSize=sizeof(m);
    BOOL known=Module32FirstW(modules,&m) && !_wcsicmp(m.szModule,L"eu5.exe") && !_wcsicmp(m.szExePath,path) && m.modBaseSize==DB67_SIZE_OF_IMAGE;
    CloseHandle(modules);if(!known){lp_fail("module_identity");goto done;}lp_base=(uintptr_t)m.modBaseAddr;
    IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;lp_started=GetTickCount();
    if(!lp_allow(lp_base,sizeof(dos),0) || !read_exact(lp_base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<=0 || dos.e_lfanew>0x10000 ||
       !lp_allow(lp_base+(unsigned)dos.e_lfanew,sizeof(nt),0) || !read_exact(lp_base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) ||
       nt.Signature!=IMAGE_NT_SIGNATURE || nt.FileHeader.Machine!=DB67_PE_MACHINE || nt.FileHeader.TimeDateStamp!=DB67_COFF_TIMESTAMP ||
       nt.OptionalHeader.Magic!=DB67_PE_OPTIONAL_MAGIC || nt.OptionalHeader.SizeOfImage!=DB67_SIZE_OF_IMAGE){lp_fail("mapped_image_identity");goto done;}
    okay=lp_collect(&result);
    if(!lp_identity() || !exact_game_hash() || !lp_identity()) {
        okay=FALSE;ZeroMemory(&result,sizeof(result));lp_fail("final_identity_changed");
    }
done:
    lp_print_result(&result,okay);SecureZeroMemory(&result,sizeof(result));if(lp_process)CloseHandle(lp_process);return okay?0:2;
}
#else
static unsigned char fp_nodes[40][0xB00],fp_context[2][0x500],fp_names[40][64],fp_captions[40][64],fp_table[256],fp_private[256];
static uintptr_t fp_children[40][16];static unsigned fp_private_reads,fp_mutate,fp_checks;
#define LP_CHECK(test) do{++fp_checks;if(!(test)){fprintf(stderr,"FAIL line=%u check=%s reason=%s\n",(unsigned)__LINE__,#test,lp_reason?lp_reason:"none");exit(1);}}while(0)
static uintptr_t fp_at(unsigned i){return (uintptr_t)fp_nodes[i];}
static void fp_u32(void *p,unsigned off,uint32_t n){memcpy((unsigned char *)p+off,&n,4);}
static void fp_u64(void *p,unsigned off,uintptr_t n){memcpy((unsigned char *)p+off,&n,8);}
static BOOL fp_overlap(uintptr_t a,SIZE_T n,uintptr_t b,SIZE_T m){return a<b+m && b<a+n;}
static BOOL fp_inside(uintptr_t a,SIZE_T n,const void *p,SIZE_T m){uintptr_t b=(uintptr_t)p;return a>=b && a-b<=m && n<=m-(a-b);}
static BOOL lp_fixture_raw(uintptr_t at,void *out,SIZE_T size,SIZE_T *got) {
    static const unsigned private_nodes[]={32,34,35,36};
    if(fp_overlap(at,size,(uintptr_t)fp_private,sizeof(fp_private))){++fp_private_reads;return FALSE;}
    for(unsigned i=0;i<4;++i)if(fp_overlap(at,size,fp_at(private_nodes[i])+0x3C0,64)){++fp_private_reads;return FALSE;}
    if(at==lp_base+DB67_ROOT_TABLE_RVA && size==sizeof(fp_table)){memcpy(out,fp_table,size);*got=size;return TRUE;}
    if(!fp_inside(at,size,fp_nodes,sizeof(fp_nodes)) && !fp_inside(at,size,fp_context,sizeof(fp_context)) &&
       !fp_inside(at,size,fp_names,sizeof(fp_names)) && !fp_inside(at,size,fp_captions,sizeof(fp_captions)) &&
       !fp_inside(at,size,fp_children,sizeof(fp_children)))return FALSE;
    memcpy(out,(const void *)at,size);*got=size;
    if(fp_mutate && at==fp_at(22)+0x3C0 && size==16 && fp_mutate++==2){fp_mutate=0;fp_nodes[22][0x3C0]='X';}
    return TRUE;
}
static void fp_string(unsigned i,unsigned offset,const char *text,BOOL caption) {
    size_t length=strlen(text);unsigned char *field=fp_nodes[i]+offset;
    memset(field,0,64);if(length<=14){memcpy(field,text,length+1);field[15]=(unsigned char)length;}
    else {unsigned char *payload=caption?fp_captions[i]:fp_names[i];memcpy(payload,text,length+1);fp_u64(field,0,(uintptr_t)payload);fp_u32(field,8,(uint32_t)length);fp_u32(field,12,0x80000040u);}
}
static void fp_object(unsigned i,unsigned type,int parent,unsigned context,const char *name) {
    fp_u64(fp_nodes[i],0,lp_base+type);fp_u64(fp_nodes[i],0xF0,parent<0?0:fp_at((unsigned)parent));
    fp_u64(fp_nodes[i],0xE0,(uintptr_t)fp_context[context]);fp_u32(fp_nodes[i],0xD8,0x4020);
    fp_u64(fp_nodes[i],0xF8,(uintptr_t)fp_children[i]);fp_u32(fp_nodes[i],0x100,16);fp_string(i,0x198,name,FALSE);
}
static void fp_link(unsigned parent,unsigned child) {
    uint32_t count=0;memcpy(&count,fp_nodes[parent]+0x104,4);if(count==16)abort();fp_children[parent][count++]=fp_at(child);fp_u32(fp_nodes[parent],0x104,count);
}
static void fp_setup(void) {
    lp_reset();lp_base=UINT64_C(0x140000000);lp_process=(HANDLE)(uintptr_t)1;
    ZeroMemory(fp_nodes,sizeof(fp_nodes));ZeroMemory(fp_context,sizeof(fp_context));ZeroMemory(fp_names,sizeof(fp_names));
    ZeroMemory(fp_captions,sizeof(fp_captions));ZeroMemory(fp_table,sizeof(fp_table));ZeroMemory(fp_children,sizeof(fp_children));
    memset(fp_private,0xA5,sizeof(fp_private));fp_private_reads=fp_mutate=0;
    fp_object(0,DB67_VT_WIDGET_RVA,-1,0,"_root_");fp_object(1,DB67_VT_WIDGET_RVA,0,0,"_tools_dialog_");
    fp_object(2,DB67_VT_WIDGET_RVA,0,0,"_layer_");fp_object(3,DB67_VT_UBER_WIDGET_RVA,2,0,"mainmenu_panel");
    fp_object(4,DB67_VT_WIDGET_RVA,0,0,"windows_layer");fp_object(5,DB67_VT_WINDOW_RVA,4,0,"jomini_settings_window");
    fp_object(6,DB67_VT_WINDOW_RVA,4,0,"achievements_window");
    fp_object(7,DB67_VT_WIDGET_RVA,-1,1,"_root_");fp_object(8,DB67_VT_WIDGET_RVA,7,1,"_tools_dialog_");
    fp_object(9,DB67_VT_WIDGET_RVA,7,1,"windows_layer");fp_object(10,DB67_VT_WINDOW_RVA,9,1,"achievements_window");
    fp_object(11,DB67_VT_VBOX_RVA,3,0,"");fp_object(12,DB67_VT_HBOX_RVA,3,0,"");
    fp_link(0,1);fp_link(0,2);fp_link(0,4);fp_link(2,3);fp_link(4,5);fp_link(4,6);
    fp_link(7,8);fp_link(7,9);fp_link(9,10);fp_link(3,11);fp_link(3,12);
    for(unsigned id=1;id<10;++id) {
        unsigned button=id+12,text=id+21,parent=id<6?11:12;
        fp_object(button,DB67_VT_BUTTON_RVA,(int)parent,0,button_names[id]?button_names[id]:"");fp_link(parent,button);
        fp_object(text,DB67_VT_TEXT_RVA,(int)button,0,"");fp_link(button,text);fp_string(text,0x3C0,label_texts[id],TRUE);
    }
    fp_object(31,DB67_VT_BUTTON_RVA,11,0,"continue_button");fp_object(32,DB67_VT_TEXT_RVA,31,0,"");fp_link(11,31);fp_link(31,32);
    fp_object(33,DB67_VT_BUTTON_RVA,3,0,"login_button");fp_object(34,DB67_VT_TEXT_RVA,33,0,"");fp_link(3,33);fp_link(33,34);
    fp_object(35,DB67_VT_TEXT_RVA,3,0,"profile_text");fp_object(36,DB67_VT_TEXT_RVA,3,0,"news_text");fp_link(3,35);fp_link(3,36);
    for(unsigned i=32;i<=36;++i){fp_u64(fp_nodes[i],0x3C0,(uintptr_t)fp_private);fp_u32(fp_nodes[i],0x3C8,24);fp_u32(fp_nodes[i],0x3CC,0x80000100u);}
    fp_u32(fp_nodes[5],0xD8,0x204018);fp_u32(fp_nodes[6],0xD8,0x224018);fp_u32(fp_nodes[10],0xD8,0x224018);
    fp_u64(fp_context[0],0xD8,fp_at(0));fp_u64(fp_context[1],0xD8,fp_at(7));
    fp_u64(fp_table,0,(uintptr_t)fp_context[0]);fp_table[8]=1;fp_u64(fp_table,16,(uintptr_t)fp_context[1]);fp_table[24]=1;
}
static void fp_refused(LpResult *result,const char *reason) {
    memset(result,0xA5,sizeof(*result));LP_CHECK(!lp_collect(result));LP_CHECK(lp_reason && !strcmp(lp_reason,reason));
    for(unsigned i=0;i<10;++i)LP_CHECK(!result->labels_match[i] && !result->pdx_match[i] && !result->length[i]);
    LP_CHECK(!fp_private_reads);
}
int main(void) {
    LpResult result;
    fp_setup();LP_CHECK(lp_collect(&result));LP_CHECK(result.context==CONTEXT_MENU && result.complete_nine && result.menu_count==9 && result.root_count==2);
    LP_CHECK(result.settings_flags==0x204018 && result.achievements_flags==0x224018 && result.achievements_count==1);
    for(unsigned i=1;i<10;++i)LP_CHECK(result.labels_match[i] && result.pdx_match[i] && result.length[i]);
    LP_CHECK(!fp_private_reads && !result.labels_match[0]);
    WCHAR private_text[MAX_TESTER_TEXT]={0};LP_CHECK(!read_text_field(fp_at(35),private_text));LP_CHECK(!fp_private_reads);
    fp_setup();fp_u32(fp_nodes[5],0xD8,0x204000);fp_refused(&result,"legacy_menu_blocked");LP_CHECK(result.context==CONTEXT_BLOCKED && result.settings_flags==0x204000);
    fp_setup();fp_u64(fp_nodes[22],0xF0,fp_at(33));fp_refused(&result,"node_identity");LP_CHECK(lp_caption_reads==0);
    fp_setup();fp_string(20,0x198,"settings_button",FALSE);fp_refused(&result,"duplicate_button");LP_CHECK(lp_caption_reads==0);
    fp_setup();fp_object(37,DB67_VT_TEXT_RVA,13,0,"");fp_link(13,37);fp_string(37,0x3C0,label_texts[1],TRUE);fp_refused(&result,"duplicate_public_textbox");
    fp_setup();fp_nodes[22][0x3CF]=15;fp_refused(&result,"string_invalid");
    fp_setup();fp_string(22,0x3C0,"New game",TRUE);fp_refused(&result,"public_literal_mismatch");
    fp_setup();fp_table[24]=0;fp_refused(&result,"root_panel_count");LP_CHECK(lp_caption_reads==0);
    fp_setup();fp_u64(fp_table,32,(uintptr_t)fp_private);LP_CHECK(lp_collect(&result));LP_CHECK(!fp_private_reads);
    fp_setup();fp_mutate=1;fp_refused(&result,"dependencies_changed");LP_CHECK(!result.stable);
    printf("PASS compat_db67_legacy_read checks=%u private_payload_reads=0 id0_payload_reads=0 game_calls=0 game_start=0 hooks=0 input=0\n",fp_checks);
    return 0;
}
#endif