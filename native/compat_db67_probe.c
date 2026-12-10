/* DB67 metadata-only research probe. No injection, game calls, hooks, input,
 * memory scan, arbitrary addresses, payload decoding, speech or installation.
 * Root registry and exact public paths only. Core is never included. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <wincrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#ifndef EU5_COMPAT_PROFILE_HEADER
#define EU5_COMPAT_PROFILE_HEADER "compat_db67_profile.h"
#endif
#ifndef EU5_COMPAT_REPORT_KIND
#define EU5_COMPAT_REPORT_KIND "EU5DB67MetadataProbe"
#endif
#include EU5_COMPAT_PROFILE_HEADER
#define NODE_LIMIT 4096u
#define CHILD_LIMIT 256u
#define READ_LIMIT 50000u
#define BYTE_LIMIT (4u*1024u*1024u)
#define TIME_LIMIT 5000u
static HANDLE process_handle;
static uintptr_t module_base;
static DWORD started;
static uint64_t reads,bytes;
static unsigned visited;
static const char *refusal;
#ifdef EU5_COMPAT_SELFTEST
static BOOL fixture_read(uintptr_t,void *,SIZE_T);
#endif
static BOOL fail(const char *reason) {if(!refusal)refusal=reason;return FALSE;}
static BOOL pointer_ok(uintptr_t p) {return p>=0x10000u && p<=0x00007FFFFFFFFFFFULL;}
static BOOL read_bytes(uintptr_t at,void *out,SIZE_T size) {
    SIZE_T got=0;
    if(!pointer_ok(at) || size>BYTE_LIMIT || at>UINTPTR_MAX-size)return fail("invalid_read_range");
    if(++reads>READ_LIMIT || bytes+size>BYTE_LIMIT || GetTickCount()-started>=TIME_LIMIT)return fail("read_budget");
    bytes+=size;
#ifdef EU5_COMPAT_SELFTEST
    (void)got;return fixture_read(at,out,size) || fail("unreadable_metadata");
#else
    return (ReadProcessMemory(process_handle,(const void *)at,out,size,&got) && got==size) || fail("unreadable_metadata");
#endif
}
static BOOL read_u64(uintptr_t p,uintptr_t *out) {return read_bytes(p,out,8);}
static BOOL read_u32(uintptr_t p,uint32_t *out) {return read_bytes(p,out,4);}
static void reset_budget(void) {started=GetTickCount();reads=bytes=visited=0;refusal=NULL;}
typedef struct Meta {uintptr_t address,vt,parent,context;uint32_t flags,count;} Meta;
typedef struct Role {BOOL present,has_text,has_inner;Meta button,text,inner;uintptr_t caption;unsigned char header[16];} Role;
typedef struct Snapshot {
    unsigned char registry[DB67_ROOT_SLOTS*DB67_ROOT_RECORD_BYTES];
    uintptr_t contexts[DB67_ROOT_SLOTS],roots[DB67_ROOT_SLOTS];unsigned root_count;
    Meta panel,view,document;BOOL has_panel,has_view,has_document;Role menu[10],back;
    Meta witnesses[512];unsigned witness_count;
#ifdef EU5_COMPAT_5D52_RESEARCH
    Meta tool_dialogs[DB67_ROOT_SLOTS];
#endif
} Snapshot;
static Snapshot *capturing;
static BOOL meta_read(uintptr_t at,Meta *out) {
    Meta m={0};m.address=at;
    if(++visited>NODE_LIMIT)return fail("node_budget");
    if(!read_u64(at,&m.vt) || m.vt<module_base || m.vt>=module_base+DB67_SIZE_OF_IMAGE ||
       !read_u64(at+DB67_WIDGET_PARENT_OFFSET,&m.parent) ||
       !read_u64(at+DB67_WIDGET_CONTEXT_OFFSET,&m.context) || !pointer_ok(m.context) ||
       !read_u32(at+DB67_WIDGET_FLAGS_OFFSET,&m.flags) ||
       !read_u32(at+DB67_WIDGET_CHILD_COUNT_OFFSET,&m.count) || m.count>CHILD_LIMIT)return fail("widget_metadata");
    if(capturing){if(capturing->witness_count>=512u)return fail("witness_budget");capturing->witnesses[capturing->witness_count++]=m;}
    *out=m;return TRUE;
}
static BOOL same_meta(const Meta *a,const Meta *b) {
    return a->address==b->address && a->vt==b->vt && a->parent==b->parent &&
        a->context==b->context && a->flags==b->flags && a->count==b->count;
}
static BOOL child_list(uintptr_t owner,uintptr_t out[CHILD_LIMIT],uint32_t *count) {
    unsigned char header[16],again[16];uintptr_t list=0,repeat[CHILD_LIMIT];uint32_t n=0,capacity=0;
    if(!read_bytes(owner+DB67_WIDGET_CHILDREN_OFFSET,header,16))return FALSE;
    memcpy(&list,header,8);memcpy(&capacity,header+8,4);memcpy(&n,header+12,4);
    if(n>CHILD_LIMIT || capacity<n || capacity>65536u || (n && !pointer_ok(list)))return fail("child_storage");
    if(n && !read_bytes(list,out,n*8u))return FALSE;
    for(unsigned i=0;i<n;++i) {
        uintptr_t parent=0;
        if(!pointer_ok(out[i]) || !read_u64(out[i]+DB67_WIDGET_PARENT_OFFSET,&parent) || parent!=owner)return fail("child_parent");
        for(unsigned j=0;j<i;++j)if(out[i]==out[j])return fail("duplicate_child");
    }
    if((n && (!read_bytes(list,repeat,n*8u) || memcmp(out,repeat,n*8u))) ||
       !read_bytes(owner+DB67_WIDGET_CHILDREN_OFFSET,again,16) || memcmp(header,again,16))return fail("child_storage_changed");
    *count=n;return TRUE;
}
enum {NAME_NONE,NAME_ROOT,NAME_LAYER,NAME_TOOLS,NAME_PANEL,NAME_VIEW,NAME_DOCUMENT,NAME_BACK,
      NAME_MAINLOAD,NAME_CONTINUE,NAME_NEW,NAME_LOAD,NAME_HOST,NAME_LOADHOST,NAME_JOIN,NAME_SETTINGS,NAME_CREDITS,NAME_EXIT};
static const char *names[]={"","_root_","_layer_","_tools_dialog_","mainmenu_panel","JominiFrontEndCreditsView",
    "JominiCreditsWindow","back_button","mainmenu_load","continue_button","single_player_button","load_button",
    "host_button","load_host_button","join_game_button","settings_button","credits_button","exit_button"};
#define NAME_EMPTY 100u
static unsigned known_name(const unsigned char *text,size_t length) {
    if(length==1 && !text[0])return NAME_EMPTY;
    for(unsigned i=1;i<sizeof(names)/sizeof(names[0]);++i)if(strlen(names[i])+1==length && !memcmp(text,names[i],length))return i;
    return NAME_NONE;
}
/* Widget Name is a separately confirmed PdxString metadata field. Read its
 * 16B header and bounded identifier only; never bytes of adjacent dictionary. */
static BOOL name_read(uintptr_t at,unsigned *role) {
    unsigned char header[16],again[16],value[64]={0},second[64]={0};uintptr_t pointer=0;uint32_t length=0,capacity=0;
    *role=NAME_NONE;if(!read_bytes(at+DB67_WIDGET_NAME_OFFSET,header,16))return FALSE;
    if(header[15]&0x80u) {
        memcpy(&pointer,header,8);memcpy(&length,header+8,4);memcpy(&capacity,header+12,4);capacity&=0x7FFFFFFFu;
        if(length>=sizeof(value) || capacity<=length || capacity>1048576u || !pointer_ok(pointer))return fail("name_header");
        if(!read_bytes(pointer,value,length+1u) || !read_bytes(pointer,second,length+1u) ||
           memcmp(value,second,length+1u))return fail("name_changed");
    } else {
        length=header[15];if(length>14u)return fail("name_header");memcpy(value,header,length+1u);
    }
    if(value[length] || memchr(value,0,length))return fail("name_terminator");
    if(!read_bytes(at+DB67_WIDGET_NAME_OFFSET,again,16) || memcmp(header,again,16))return fail("name_changed");
    *role=known_name(value,length+1u);
    SecureZeroMemory(header,16);SecureZeroMemory(again,16);SecureZeroMemory(value,sizeof(value));SecureZeroMemory(second,sizeof(second));return TRUE;
}
static int menu_id(unsigned name) {
    switch(name){case NAME_CONTINUE:return 0;case NAME_NEW:return 1;case NAME_LOAD:return 2;case NAME_HOST:return 3;
    case NAME_LOADHOST:return 4;case NAME_JOIN:return 5;case NAME_SETTINGS:return 7;case NAME_CREDITS:return 8;case NAME_EXIT:return 9;default:return -1;}
}
static BOOL read_caption(Role *role,BOOL back) {
    uintptr_t children[CHILD_LIMIT];uint32_t count=0;Meta text={0};uintptr_t caption=0;
    if(!child_list(role->button.address,children,&count) || count!=role->button.count || count!=(back?2u:1u) ||
       !read_u64(role->button.address+DB67_BUTTON_CAPTION_OFFSET,&caption) || !pointer_ok(caption))return fail("caption_shape");
    unsigned matches=0,inner_matches=0;
    for(unsigned i=0;i<count;++i){matches+=children[i]==caption;inner_matches+=children[i]==role->inner.address;}
    if(back && (!role->has_inner || inner_matches!=1u))return fail("back_inner_membership");
    if(matches!=1 || !meta_read(caption,&text) || text.vt!=module_base+DB67_VT_TEXT_RVA ||
       text.parent!=role->button.address || text.context!=role->button.context || text.count)return fail("caption_identity");
    unsigned char again[16];
    if(!read_bytes(caption+DB67_TEXT_STRING_HEADER_OFFSET,role->header,16) ||
       !read_bytes(caption+DB67_TEXT_STRING_HEADER_OFFSET,again,16) || memcmp(role->header,again,16))return fail("caption_header_changed");
    /* No dereference of any byte/pointer stored in this 16-byte public header. */
    role->text=text;role->caption=caption;role->has_text=TRUE;return TRUE;
}
static BOOL menu_group(Snapshot *s,uintptr_t group,BOOL lower) {
    uintptr_t children[CHILD_LIMIT];uint32_t count=0;unsigned found[CHILD_LIMIT];int ids[CHILD_LIMIT];BOOL relevant=FALSE;
    if(!child_list(group,children,&count))return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t vt=0;ids[i]=-1;found[i]=NAME_NONE;
        if(!read_u64(children[i],&vt))return FALSE;
        if(vt!=module_base+DB67_VT_BUTTON_RVA)continue;
        if(!name_read(children[i],&found[i]))return FALSE;
        ids[i]=menu_id(found[i]);
        if((lower && ids[i]>=7) || (!lower && ids[i]>=0 && ids[i]<=5))relevant=TRUE;
    }
    if(!relevant)return TRUE;
    if(lower) {
        if(count!=4 || found[0]!=NAME_EMPTY || ids[1]!=7 || ids[2]!=8 || ids[3]!=9)return fail("lower_public_group");
        uintptr_t vt=0;if(!read_u64(children[0],&vt) || vt!=module_base+DB67_VT_BUTTON_RVA)return fail("anonymous_button_type");ids[0]=6;
    }
    for(unsigned i=0;i<count;++i)if(ids[i]>=0) {
        unsigned id=(unsigned)ids[i];Role *r=&s->menu[id];
        if((lower && id<6) || (!lower && id>5) || r->present)return fail("duplicate_or_wrong_menu_anchor");
        if(!meta_read(children[i],&r->button) || r->button.context!=s->panel.context)return fail("menu_context");
        r->present=TRUE;
        /* Continue can contain save/model data. Never inspect its textbox. */
        if(id && !read_caption(r,FALSE))return FALSE;
    }
    return TRUE;
}
static BOOL walk_groups(Snapshot *s,uintptr_t at,const unsigned *types,unsigned remaining,BOOL lower,unsigned depth) {
    uintptr_t children[CHILD_LIMIT];uint32_t count=0;
    if(depth>16)return fail("path_depth");
    if(!remaining)return menu_group(s,at,lower);
    if(!child_list(at,children,&count))return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t vt=0;if(!read_u64(children[i],&vt))return FALSE;
        if(vt==module_base+types[0]) {
            Meta m;if(!meta_read(children[i],&m) || m.context!=s->panel.context)return fail("menu_path_context");
            if(!walk_groups(s,children[i],types+1,remaining-1,lower,depth+1))return FALSE;
        }
    }
    return TRUE;
}
static BOOL walk_back(Snapshot *s,uintptr_t at,const unsigned *types,unsigned remaining,unsigned depth) {
    uintptr_t children[CHILD_LIMIT];uint32_t count=0;
    if(depth>16)return fail("path_depth");
    if(!remaining) {
        unsigned name=0;if(!name_read(at,&name))return FALSE;if(name!=NAME_BACK)return TRUE;
        if(s->back.present)return fail("duplicate_back_anchor");
        Meta inner;uintptr_t inner_caption=1;
        if(!meta_read(at,&inner) || inner.count || !read_u64(at+DB67_BUTTON_CAPTION_OFFSET,&inner_caption) || inner_caption ||
           !meta_read(inner.parent,&s->back.button) || s->back.button.vt!=module_base+DB67_VT_BUTTON_RVA ||
           s->back.button.context!=s->view.context)return fail("back_inner_identity");
        s->back.present=TRUE;s->back.has_inner=TRUE;s->back.inner=inner;return read_caption(&s->back,TRUE);
    }
    if(!child_list(at,children,&count))return FALSE;
    for(unsigned i=0;i<count;++i) {
        uintptr_t vt=0;if(!read_u64(children[i],&vt))return FALSE;
        if(vt==module_base+types[0]) {
            Meta m;if(!meta_read(children[i],&m) || m.context!=s->view.context)return fail("back_context");
            if(depth==0){unsigned name=0;if(!name_read(children[i],&name))return FALSE;if(name!=NAME_MAINLOAD)continue;}
            if(!walk_back(s,children[i],types+1,remaining-1,depth+1))return FALSE;
        }
    }
    return TRUE;
}
static BOOL capture_body(Snapshot *s) {
    ZeroMemory(s,sizeof(*s));unsigned char again[sizeof(s->registry)];
    if(!read_bytes(module_base+DB67_ROOT_TABLE_RVA,s->registry,sizeof(s->registry)))return FALSE;
    for(unsigned slot=0;slot<DB67_ROOT_SLOTS;++slot) {
        const unsigned char *record=s->registry+slot*DB67_ROOT_RECORD_BYTES;uintptr_t context=0,root=0;
        if(record[DB67_ROOT_OCCUPIED_OFFSET]>1)return fail("root_occupancy");
        for(unsigned k=9;k<DB67_ROOT_RECORD_BYTES;++k)if(record[k])return fail("root_padding");
        if(!record[DB67_ROOT_OCCUPIED_OFFSET])continue; /* Old pointers remain unread. */
        memcpy(&context,record+DB67_ROOT_POINTER_OFFSET,8);
        if(!pointer_ok(context) || !read_u64(context+DB67_CONTEXT_ROOT_OFFSET,&root))return fail("root_context_pointer");
        for(unsigned k=0;k<s->root_count;++k)if(s->contexts[k]==context || s->roots[k]==root)return fail("duplicate_root");
        Meta m;unsigned name=0;uintptr_t children[CHILD_LIMIT];uint32_t count=0;
        if(!meta_read(root,&m) || m.vt!=module_base+DB67_VT_WIDGET_RVA || m.parent || m.context!=context ||
           !name_read(root,&name) || name!=NAME_ROOT || !child_list(root,children,&count))return fail("root_identity");
        s->contexts[s->root_count]=context;s->roots[s->root_count++]=root;unsigned tools=0;
        for(unsigned i=0;i<count;++i) {
            if(!name_read(children[i],&name))return FALSE;
            if(name==NAME_TOOLS){
                Meta tool;
                if(!meta_read(children[i],&tool) || tool.vt!=module_base+DB67_VT_WIDGET_RVA || tool.context!=context)return fail("tools_identity");
                ++tools;
#ifdef EU5_COMPAT_5D52_RESEARCH
                s->tool_dialogs[s->root_count-1]=tool;
#endif
            }
            if(name!=NAME_LAYER)continue;
            Meta layer;uintptr_t nested[CHILD_LIMIT];uint32_t n=0;
            if(!meta_read(children[i],&layer) || layer.vt!=module_base+DB67_VT_WIDGET_RVA || layer.context!=context ||
               !child_list(children[i],nested,&n))return fail("layer_identity");
            for(unsigned j=0;j<n;++j) {
                if(!name_read(nested[j],&name))return FALSE;
                Meta *target=NULL;BOOL *present=NULL;
                if(name==NAME_PANEL){target=&s->panel;present=&s->has_panel;}
                else if(name==NAME_VIEW){target=&s->view;present=&s->has_view;}
                else if(name==NAME_DOCUMENT){target=&s->document;present=&s->has_document;}
                if(!target)continue;
                if(*present)return fail("duplicate_public_anchor");
                if(!meta_read(nested[j],target) || target->vt!=module_base+DB67_VT_UBER_WIDGET_RVA || target->context!=context)return fail("public_anchor_type");
                *present=TRUE;
            }
        }
        if(tools!=1)return fail("tools_anchor_count");
        uintptr_t repeated=0;if(!read_u64(context+DB67_CONTEXT_ROOT_OFFSET,&repeated) || repeated!=root)return fail("root_changed");
    }
    if(!s->root_count || !s->has_panel)return fail("menu_root_missing");
    const unsigned upper[]={DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_SCROLL_RVA,DB67_VT_VBOX_RVA};
    const unsigned lower[]={DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_VBOX_RVA,DB67_VT_VBOX_RVA};
    if(!walk_groups(s,s->panel.address,upper,sizeof(upper)/sizeof(upper[0]),FALSE,0) ||
       !walk_groups(s,s->panel.address,lower,sizeof(lower)/sizeof(lower[0]),TRUE,0))return FALSE;
    if(!s->menu[1].present || !s->menu[7].present || !s->menu[9].present)return fail("required_menu_role_missing");
    if(s->has_view) {
        const unsigned path[]={DB67_VT_UBER_WIDGET_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_HBOX_RVA,DB67_VT_BUTTON_RVA,DB67_VT_BUTTON_RVA};
        if(!walk_back(s,s->view.address,path,sizeof(path)/sizeof(path[0]),0) || !s->back.present)return fail("back_missing");
    }
    if((s->has_view && s->view.context!=s->panel.context) || (s->has_document && s->document.context!=s->panel.context))return fail("surface_context");
    if(!read_bytes(module_base+DB67_ROOT_TABLE_RVA,again,sizeof(again)) || memcmp(s->registry,again,sizeof(again)))return fail("registry_changed");
    return TRUE;
}
static BOOL capture(Snapshot *s) {capturing=s;BOOL okay=capture_body(s);capturing=NULL;return okay;}
static BOOL same_role(const Role *a,const Role *b) {
    return a->present==b->present && a->has_text==b->has_text && a->has_inner==b->has_inner &&
        (!a->has_inner || same_meta(&a->inner,&b->inner)) && (!a->present || same_meta(&a->button,&b->button)) &&
        (!a->has_text || (a->caption==b->caption && same_meta(&a->text,&b->text) && !memcmp(a->header,b->header,16)));
}
static BOOL same_snapshot(const Snapshot *a,const Snapshot *b) {
    if(a->root_count!=b->root_count || memcmp(a->registry,b->registry,sizeof(a->registry)) ||
       a->has_panel!=b->has_panel || a->has_view!=b->has_view || a->has_document!=b->has_document ||
       !same_meta(&a->panel,&b->panel) || (a->has_view && !same_meta(&a->view,&b->view)) ||
       (a->has_document && !same_meta(&a->document,&b->document)) || !same_role(&a->back,&b->back))return FALSE;
    if(a->witness_count!=b->witness_count)return FALSE;
    for(unsigned i=0;i<a->witness_count;++i)if(!same_meta(&a->witnesses[i],&b->witnesses[i]))return FALSE;
    for(unsigned i=0;i<a->root_count;++i)if(a->roots[i]!=b->roots[i] || a->contexts[i]!=b->contexts[i])return FALSE;
    for(unsigned i=0;i<10;++i)if(!same_role(&a->menu[i],&b->menu[i]))return FALSE;
    return TRUE;
}
static BOOL collect(Snapshot *out) {
    Snapshot first,second;ZeroMemory(out,sizeof(*out));BOOL okay=capture(&first) && capture(&second) && same_snapshot(&first,&second);
    if(okay)*out=second;else fail("snapshot_changed");
    SecureZeroMemory(&first,sizeof(first));SecureZeroMemory(&second,sizeof(second));return okay;
}
static BOOL hash_matches(const BYTE hash[32]) {static const BYTE expected[32]=DB67_EXE_SHA256_BYTES;return !memcmp(hash,expected,32);}
static BOOL identity_current(ULONGLONG expected) {
    FILETIME c,e,k,u;return GetProcessTimes(process_handle,&c,&e,&k,&u) &&
        (((ULONGLONG)c.dwHighDateTime<<32)|c.dwLowDateTime)==expected && WaitForSingleObject(process_handle,0)==WAIT_TIMEOUT;
}
#ifndef EU5_COMPAT_SELFTEST
static BOOL exact_file(const WCHAR *path) {
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;BYTE digest[32],block[65536];DWORD size=32,got=0;LARGE_INTEGER length;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return FALSE;
    BOOL okay=GetFileSizeEx(file,&length) && length.QuadPart==DB67_FILE_SIZE &&
        CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) && CryptCreateHash(provider,CALG_SHA_256,0,0,&hash);
    while(okay) {if(!ReadFile(file,block,sizeof(block),&got,NULL)){okay=FALSE;break;}if(!got)break;okay=CryptHashData(hash,block,got,0);}
    okay=okay && CryptGetHashParam(hash,HP_HASHVAL,digest,&size,0) && size==32 && hash_matches(digest);
    if(hash)CryptDestroyHash(hash);if(provider)CryptReleaseContext(provider,0);CloseHandle(file);
    SecureZeroMemory(block,sizeof(block));return okay;
}
static void print_meta(const Meta *m) {
    printf("{\"address\":\"%llx\",\"type_rva\":\"%llx\",\"parent\":\"%llx\",\"context\":\"%llx\",\"raw_flags\":%u,\"children\":%u}",
        (unsigned long long)m->address,(unsigned long long)(m->vt-module_base),(unsigned long long)m->parent,
        (unsigned long long)m->context,m->flags,m->count);
}
static void print_role(const Role *r,int id) {
    printf("{\"id\":%d,\"present\":%s",id,r->present?"true":"false");
    if(r->present){printf(",\"button\":");print_meta(&r->button);}
    if(r->has_inner){printf(",\"inner\":");print_meta(&r->inner);}
    if(r->has_text) {
        uint32_t length=0,capacity=0;BOOL heap=(r->header[15]&0x80u)!=0;uintptr_t payload=0;
        if(heap){memcpy(&length,r->header+8,4);memcpy(&capacity,r->header+12,4);capacity&=0x7FFFFFFFu;memcpy(&payload,r->header,8);}
        else length=r->header[15];
        printf(",\"textbox\":");print_meta(&r->text);
        printf(",\"header_bytes_read\":16,\"historical_layout_hint\":{\"tag\":%u,\"heap\":%s,\"length_bytes\":%u,\"capacity_bytes\":%u,\"pointer_canonical\":%s},\"payload_read\":false",
            r->header[15],heap?"true":"false",length,capacity,heap&&pointer_ok(payload)?"true":"false");
    }
    if(id==0)printf(",\"caption_excluded\":\"model_dependent\"");printf("}");
}
static BOOL decimal(const char *s,ULONGLONG *out) {
    if(!s || !*s)return FALSE;for(const char *p=s;*p;++p)if(*p<'0'||*p>'9')return FALSE;
    char *end=NULL;*out=strtoull(s,&end,10);return *out && end && !*end && *out!=ULLONG_MAX;
}
int main(int argc,char **argv) {
    ULONGLONG pid64=0,creation=0;int exit_code=2;WCHAR path[32768];DWORD path_size=32768;
    Snapshot result;ZeroMemory(&result,sizeof(result));reset_budget();
    if(argc!=4 || !decimal(argv[1],&pid64) || pid64>UINT32_MAX || !decimal(argv[2],&creation) ||
       (strcmp(argv[3],"menu") && strcmp(argv[3],"credits-open") && strcmp(argv[3],"credits-closed")))return 1;
    process_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid64);
    if(!process_handle){fail("process_unavailable");goto finish;}
    if(!identity_current(creation) || !QueryFullProcessImageNameW(process_handle,0,path,&path_size)){fail("process_identity");goto finish;}
    if(!exact_file(path)){fail("exe_hash_mismatch");goto finish;}
    HANDLE list=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid64);
    if(list==INVALID_HANDLE_VALUE){fail("module_snapshot");goto finish;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL found=Module32FirstW(list,&module) && !_wcsicmp(module.szModule,L"eu5.exe") &&
        !_wcsicmp(module.szExePath,path) && module.modBaseSize==DB67_SIZE_OF_IMAGE;
    CloseHandle(list);if(!found){fail("module_identity");goto finish;}module_base=(uintptr_t)module.modBaseAddr;
    reset_budget();IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    if(!read_bytes(module_base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<=0 || dos.e_lfanew>0x10000 ||
       !read_bytes(module_base+(unsigned)dos.e_lfanew,&nt,sizeof(nt)) || nt.Signature!=IMAGE_NT_SIGNATURE ||
       nt.FileHeader.Machine!=DB67_PE_MACHINE || nt.FileHeader.TimeDateStamp!=DB67_COFF_TIMESTAMP ||
       nt.OptionalHeader.Magic!=DB67_PE_OPTIONAL_MAGIC || nt.OptionalHeader.SizeOfImage!=DB67_SIZE_OF_IMAGE){fail("mapped_image_identity");goto finish;}
    if(!collect(&result))goto finish;
    if(!identity_current(creation) || !exact_file(path) || !identity_current(creation)){fail("final_process_or_exe_changed");goto finish;}
    exit_code=0;
finish:
    printf("{\"kind\":\"" EU5_COMPAT_REPORT_KIND "\",\"schema\":1,\"status\":\"%s\",\"reason\":\"%s\",\"profile\":\"%s\",\"pid\":%llu,\"creation\":%llu,\"requested_phase\":\"%s\",\"phase_state_proven\":false,\"reads\":%llu,\"bytes\":%llu,\"elapsed_ms\":%lu,\"game_calls\":0,\"text_payload_dereferences\":0,\"private_payload_reads\":0,\"memory_scan\":false",
        exit_code?"refused":"metadata_observed",refusal?refusal:"none",DB67_PROFILE_ID,pid64,creation,argv[3],
        (unsigned long long)reads,(unsigned long long)bytes,(unsigned long)(GetTickCount()-started));
    if(!exit_code) {
        printf(",\"root_count\":%u,\"menu\":[",result.root_count);
        for(unsigned i=0;i<10;++i){if(i)printf(",");print_role(&result.menu[i],(int)i);}printf("],\"credits_view\":");
        if(result.has_view)print_meta(&result.view);else printf("null");printf(",\"credits_document\":");
        if(result.has_document)print_meta(&result.document);else printf("null");printf(",\"back\":");print_role(&result.back,16);
#ifdef EU5_COMPAT_5D52_RESEARCH
        printf(",\"tool_dialogs\":[");
        for(unsigned i=0;i<result.root_count;++i){if(i)printf(",");print_meta(&result.tool_dialogs[i]);}
        printf("]");
#endif
    }
    printf("}\n");SecureZeroMemory(&result,sizeof(result));if(process_handle)CloseHandle(process_handle);return exit_code;
}
#else/* Fixtures use only this process. The fixed module RVA maps to an own table;
 * every other read uses real ReadProcessMemory. Poison payloads must stay unread. */
static unsigned char f_nodes[48][0xA20],f_context[0x400],f_table[256],f_private_payload[256];
static uintptr_t f_children[48][CHILD_LIMIT];
static unsigned checks,private_reads,forbidden_reads,registry_reads,header_reads;
static uintptr_t forbidden;
static BOOL mutate_inner,mutate_inner_before_caption,mutate_header;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line %u %s reason=%s\n",(unsigned)__LINE__,#x,refusal?refusal:"none");exit(1);}}while(0)
static uintptr_t f_node(unsigned i){return (uintptr_t)f_nodes[i];}
static void f_u64(void *p,unsigned offset,uintptr_t value){memcpy((char *)p+offset,&value,8);}
static void f_u32(void *p,unsigned offset,uint32_t value){memcpy((char *)p+offset,&value,4);}
static BOOL overlap(uintptr_t a,SIZE_T n,uintptr_t b,SIZE_T m){return a<b+m && b<a+n;}
static BOOL fixture_read(uintptr_t at,void *out,SIZE_T size) {
    if(at==module_base+DB67_ROOT_TABLE_RVA && size==sizeof(f_table)) {
        memcpy(out,f_table,size);
        if(++registry_reads==2u && mutate_inner)f_children[38][0]=f_node(44);
        return TRUE;
    }
    if(overlap(at,size,(uintptr_t)f_private_payload,sizeof(f_private_payload)) ||
       overlap(at,size,f_node(32)+DB67_TEXT_STRING_HEADER_OFFSET,16) ||
       overlap(at,size,f_node(42)+DB67_TEXT_STRING_HEADER_OFFSET,16) ||
       overlap(at,size,f_node(43)+DB67_TEXT_STRING_HEADER_OFFSET,16)){++private_reads;return FALSE;}
    if(forbidden && overlap(at,size,forbidden,16)){++forbidden_reads;return FALSE;}
    SIZE_T got=0;BOOL okay=ReadProcessMemory(GetCurrentProcess(),(const void *)at,out,size,&got) && got==size;
    if(okay && at==f_node(39)+DB67_BUTTON_CAPTION_OFFSET && size==8 && mutate_inner_before_caption)
        f_children[38][0]=f_node(44);
    if(okay && at==f_node(23)+DB67_TEXT_STRING_HEADER_OFFSET && size==16 && ++header_reads==1u && mutate_header)
        f_nodes[23][DB67_TEXT_STRING_HEADER_OFFSET+15]^=1u;
    return okay;
}
static void f_name(unsigned i,const char *name) {
    unsigned char *header=f_nodes[i]+DB67_WIDGET_NAME_OFFSET;ZeroMemory(header,16);size_t n=strlen(name);
    if(n<=14u){memcpy(header,name,n+1u);header[15]=(unsigned char)n;}
    else {f_u64(header,0,(uintptr_t)name);f_u32(header,8,(uint32_t)n);f_u32(header,12,(uint32_t)(n+1u)|0x80000000u);}
}
static void f_object(unsigned i,unsigned vt,unsigned parent,const char *name) {
    f_u64(f_nodes[i],0,module_base+vt);f_u64(f_nodes[i],DB67_WIDGET_PARENT_OFFSET,parent==UINT32_MAX?0:f_node(parent));
    f_u64(f_nodes[i],DB67_WIDGET_CONTEXT_OFFSET,(uintptr_t)f_context);
    f_u64(f_nodes[i],DB67_WIDGET_CHILDREN_OFFSET,(uintptr_t)f_children[i]);f_u32(f_nodes[i],DB67_WIDGET_CHILD_CAPACITY_OFFSET,CHILD_LIMIT);
    f_name(i,name);
}
static void f_link(unsigned parent,unsigned child) {
    uint32_t count=0;memcpy(&count,f_nodes[parent]+DB67_WIDGET_CHILD_COUNT_OFFSET,4);
    f_children[parent][count++]=f_node(child);f_u32(f_nodes[parent],DB67_WIDGET_CHILD_COUNT_OFFSET,count);
}
static void f_caption(unsigned button,unsigned text) {
    f_link(button,text);f_u64(f_nodes[button],DB67_BUTTON_CAPTION_OFFSET,f_node(text));
    unsigned char *h=f_nodes[text]+DB67_TEXT_STRING_HEADER_OFFSET;memcpy(h,"own",4);h[15]=3;
}
static void setup(void) {
    ZeroMemory(f_nodes,sizeof(f_nodes));ZeroMemory(f_children,sizeof(f_children));ZeroMemory(f_context,sizeof(f_context));ZeroMemory(f_table,sizeof(f_table));
    module_base=0x140000000ULL;process_handle=GetCurrentProcess();private_reads=forbidden_reads=registry_reads=header_reads=0;
    mutate_inner=mutate_inner_before_caption=mutate_header=FALSE;forbidden=0;capturing=NULL;reset_budget();
    f_object(0,DB67_VT_WIDGET_RVA,UINT32_MAX,"_root_");f_object(1,DB67_VT_WIDGET_RVA,0,"_tools_dialog_");
    f_object(2,DB67_VT_WIDGET_RVA,0,"_layer_");f_link(0,1);f_link(0,2);
    f_u64(f_context,DB67_CONTEXT_ROOT_OFFSET,f_node(0));f_u64(f_table,0,(uintptr_t)f_context);f_table[8]=1;
    f_object(3,DB67_VT_UBER_WIDGET_RVA,2,"mainmenu_panel");f_link(2,3);
    unsigned types[]={DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_SCROLL_RVA,DB67_VT_VBOX_RVA};
    for(unsigned i=4;i<=9;++i){f_object(i,types[i-4],i-1,"");f_link(i-1,i);}
    f_object(10,DB67_VT_VBOX_RVA,5,"");f_link(5,10);f_object(11,DB67_VT_VBOX_RVA,10,"");f_link(10,11);
    const unsigned ids[]={NAME_CONTINUE,NAME_NEW,NAME_LOAD,NAME_HOST,NAME_LOADHOST,NAME_JOIN,NAME_NONE,NAME_SETTINGS,NAME_CREDITS,NAME_EXIT};
    for(unsigned id=0;id<10;++id) {
        unsigned index=13+id,group=id<6?9:11;
        f_object(index,DB67_VT_BUTTON_RVA,group,names[ids[id]]);f_link(group,index);
        if(id){f_object(22+id,DB67_VT_TEXT_RVA,index,"label");f_caption(index,22+id);}
    }
    f_object(12,DB67_VT_UBER_WIDGET_RVA,9,"");f_link(9,12);
    f_object(32,DB67_VT_TEXT_RVA,13,"save_private");f_link(13,32);
    f_object(33,DB67_VT_UBER_WIDGET_RVA,2,"JominiFrontEndCreditsView");f_link(2,33);
    unsigned bt[]={DB67_VT_UBER_WIDGET_RVA,DB67_VT_UBER_WIDGET_RVA,DB67_VT_VBOX_RVA,DB67_VT_HBOX_RVA,DB67_VT_BUTTON_RVA,DB67_VT_BUTTON_RVA};
    for(unsigned i=34;i<=39;++i){f_object(i,bt[i-34],i-1,i==34?"mainmenu_load":i==39?"back_button":"");f_link(i-1,i);}
    f_object(40,DB67_VT_TEXT_RVA,38,"label");f_caption(38,40);
    f_object(41,DB67_VT_UBER_WIDGET_RVA,2,"JominiCreditsWindow");f_link(2,41);
    f_object(42,DB67_VT_TEXT_RVA,41,"document_private");f_link(41,42);
    f_object(43,DB67_VT_TEXT_RVA,3,"account_private");f_link(3,43);
    f_object(44,DB67_VT_BUTTON_RVA,38,"back_button");
    f_u32(f_nodes[33],DB67_WIDGET_FLAGS_OFFSET,0x6038);f_u32(f_nodes[41],DB67_WIDGET_FLAGS_OFFSET,0x6018);
    /* Deliberately non-dereferenceable heap payload behind a PUBLIC header. */
    unsigned char *heap=f_nodes[31]+DB67_TEXT_STRING_HEADER_OFFSET;ZeroMemory(heap,16);
    f_u64(heap,0,(uintptr_t)f_private_payload);f_u32(heap,8,20);f_u32(heap,12,32u|0x80000000u);
}
static BOOL zeroed(const void *p,size_t n){const unsigned char *b=p;for(size_t i=0;i<n;++i)if(b[i])return FALSE;return TRUE;}
static void refused_zero(Snapshot *s) {memset(s,0xA5,sizeof(*s));CHECK(!collect(s));CHECK(zeroed(s,sizeof(*s)));CHECK(!private_reads && !forbidden_reads);}
int main(void) {
    static Snapshot s;
    setup();CHECK(collect(&s));CHECK(s.root_count==1 && s.has_panel && s.has_view && s.has_document && s.back.has_inner && s.back.has_text);
    for(unsigned i=0;i<10;++i)CHECK(s.menu[i].present && s.menu[i].has_text==(i!=0));
    CHECK(!private_reads && !forbidden_reads && s.menu[9].header[15]==0x80u);
    /* Empty technical name differs from an unknown nonempty name. */
    setup();f_name(19,"mystery");forbidden=f_node(28)+DB67_TEXT_STRING_HEADER_OFFSET;refused_zero(&s);CHECK(!strcmp(refusal,"lower_public_group"));
    setup();f_children[9][1]=f_children[9][0];refused_zero(&s);CHECK(!strcmp(refusal,"duplicate_child"));
    setup();f_name(15,"single_player_button");refused_zero(&s);CHECK(!strcmp(refusal,"duplicate_or_wrong_menu_anchor"));
    setup();f_name(41,"mainmenu_panel");refused_zero(&s);CHECK(!strcmp(refusal,"duplicate_public_anchor"));
    setup();f_u64(f_nodes[14],DB67_BUTTON_CAPTION_OFFSET,f_node(42));refused_zero(&s);
    setup();f_u64(f_nodes[23],DB67_WIDGET_PARENT_OFFSET,f_node(15));refused_zero(&s);
    setup();f_u64(f_nodes[23],DB67_WIDGET_CONTEXT_OFFSET,(uintptr_t)f_context+8);refused_zero(&s);
    setup();f_object(45,DB67_VT_TEXT_RVA,14,"extra");f_link(14,45);forbidden=f_node(45)+DB67_TEXT_STRING_HEADER_OFFSET;refused_zero(&s);CHECK(!strcmp(refusal,"caption_shape"));
    setup();f_u64(f_nodes[39],DB67_BUTTON_CAPTION_OFFSET,f_node(40));refused_zero(&s);
    setup();mutate_inner_before_caption=TRUE;refused_zero(&s);CHECK(!strcmp(refusal,"back_inner_membership"));
    setup();mutate_inner=TRUE;refused_zero(&s);CHECK(!strcmp(refusal,"snapshot_changed"));
    setup();mutate_header=TRUE;refused_zero(&s);CHECK(!strcmp(refusal,"caption_header_changed"));
    setup();f_u64(f_table,5u*16u,(uintptr_t)f_private_payload);CHECK(collect(&s) && !private_reads); /* occupied0 */
    setup();f_u64(f_table,16,(uintptr_t)f_context);f_table[24]=1;refused_zero(&s);CHECK(!strcmp(refusal,"duplicate_root"));
    setup();f_table[8]=2;refused_zero(&s);CHECK(!strcmp(refusal,"root_occupancy"));
    setup();f_table[9]=1;refused_zero(&s);CHECK(!strcmp(refusal,"root_padding"));
    setup();f_u64(f_table,0,UINTPTR_MAX-0xD8u+0x10000u);refused_zero(&s);
    setup();f_u32(f_nodes[9],DB67_WIDGET_CHILD_COUNT_OFFSET,CHILD_LIMIT+1);refused_zero(&s);
    setup();reads=READ_LIMIT;refused_zero(&s);CHECK(!strcmp(refusal,"read_budget"));
    setup();f_u32(f_nodes[33]+DB67_WIDGET_NAME_OFFSET,12,(uint32_t)strlen("JominiFrontEndCreditsView")|0x80000000u);refused_zero(&s);CHECK(!strcmp(refusal,"name_header"));
    setup();f_nodes[1][DB67_WIDGET_NAME_OFFSET+15]=15;refused_zero(&s);CHECK(!strcmp(refusal,"name_header"));
    setup(); /* An optional upper button can be absent; no private fallback. */
    for(unsigned i=3;i<6;++i)f_children[9][i]=f_children[9][i+1];f_u32(f_nodes[9],DB67_WIDGET_CHILD_COUNT_OFFSET,6);
    CHECK(collect(&s) && !s.menu[3].present && s.menu[1].present && !private_reads);
    setup(); /* A lazy-created Credits document may be absent; never fake hidden. */
    f_u32(f_nodes[2],DB67_WIDGET_CHILD_COUNT_OFFSET,2);CHECK(collect(&s) && s.has_view && !s.has_document);
    BYTE expected[32]=DB67_EXE_SHA256_BYTES;CHECK(hash_matches(expected));expected[0]^=1u;CHECK(!hash_matches(expected));
    FILETIME c,e,k,u;CHECK(GetProcessTimes(process_handle,&c,&e,&k,&u));ULONGLONG creation=((ULONGLONG)c.dwHighDateTime<<32)|c.dwLowDateTime;
    CHECK(identity_current(creation));CHECK(!identity_current(creation+1u));
    CHECK(!private_reads && !forbidden_reads);
    printf("PASS compat_db67_probe checks=%u private_payload_reads=0 text_payload_dereferences=0 game_calls=0 game_start=0 hooks=0 input=0\n",checks);
    return 0;
}
#endif
