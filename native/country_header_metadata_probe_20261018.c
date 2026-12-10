/* Start37/CoreAEFF, PDB-free. Only the native selected-country header is
 * traversed, using the real mpp_visit/header and public TEXT parser. No page,
 * Overview catalogue, tooltip body, EDIT, getter, input or native operation.
 * Two complete header samples and outer RDS final2 precede item publication.
 * No own DLL layout is consumed: RPM into the pinned Core range refuses. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define CHP_PID 40996u
#define CHP_CREATION UINT64_C(134368200738531885)
#define CHP_CORE_BASE UINT64_C(140713219588096)
#define CHP_CORE_SIZE 8429568u
#define CHP_MAX_MS 10000u
#define CHP_MAX_READS 1000000u
#define CHP_MAX_BYTES (16u*1024u*1024u)
#define CHP_ITEMS 6u
static HANDLE chp_process;
static uintptr_t chp_base;
static DWORD chp_image_size,chp_started;
static uint64_t chp_reads,chp_bytes;
static BOOL chp_budget_refused,chp_own_read_refused;
static BOOL chp_rpm(HANDLE process,LPCVOID address,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    uintptr_t at=(uintptr_t)address;
    if(bytes && (at>UINTPTR_MAX-bytes ||
       (at<CHP_CORE_BASE+CHP_CORE_SIZE && at+bytes>CHP_CORE_BASE))) {
        chp_own_read_refused=TRUE;return FALSE;
    }
    if(++chp_reads>CHP_MAX_READS || bytes>CHP_MAX_BYTES-chp_bytes ||
       GetTickCount()-chp_started>=CHP_MAX_MS) {chp_budget_refused=TRUE;return FALSE;}
    chp_bytes+=bytes;return ReadProcessMemory(process,address,out,bytes,got);
}
static DWORD chp_path(HMODULE unused,WCHAR *out,DWORD capacity) {
    (void)unused;DWORD size=capacity;
    return QueryFullProcessImageNameW(chp_process,0,out,&size)?size:0;
}
#define GetCurrentProcess() chp_process
#define GetCurrentProcessId() CHP_PID
#define GetModuleHandleW(x) ((HMODULE)chp_base)
#define GetModuleFileNameW(m,p,c) chp_path(m,p,c)
#define VirtualQuery(a,b,c) VirtualQueryEx(chp_process,a,b,c)
#define ReadProcessMemory chp_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "eu5access_inprocess.c"
#undef ReadProcessMemory

static BOOL chp_modules(void) {
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,CHP_PID);
    if(snapshot==INVALID_HANDLE_VALUE)return FALSE;
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    unsigned games=0,cores=0;BOOL matched=TRUE;
    if(Module32FirstW(snapshot,&module))do {
        if(!_wcsicmp(module.szModule,L"eu5.exe")) {
            ++games;
            if((chp_base && chp_base!=(uintptr_t)module.modBaseAddr) ||
               (chp_image_size && chp_image_size!=module.modBaseSize))matched=FALSE;
            chp_base=(uintptr_t)module.modBaseAddr;chp_image_size=module.modBaseSize;
        }
        if(!_wcsicmp(module.szModule,L"EU5AccessCore.dll")) {
            ++cores;
            if((uint64_t)(uintptr_t)module.modBaseAddr!=CHP_CORE_BASE ||
               module.modBaseSize!=CHP_CORE_SIZE)matched=FALSE;
        }
    }while(Module32NextW(snapshot,&module));
    CloseHandle(snapshot);return matched && games==1u && cores==1u;
}
enum {CHP_LABEL_NONE,CHP_LABEL_COUNTRY,CHP_LABEL_RULER,CHP_LABEL_AGE,
    CHP_LABEL_ADM,CHP_LABEL_DIP,CHP_LABEL_MIL,CHP_LABEL_LOCATIONS,
    CHP_LABEL_POPULATION,CHP_LABEL_TAX,CHP_LABEL_ARMY,CHP_LABEL_NAVY,
    CHP_LABEL_EVENTS,CHP_LABEL_FLAVOR,CHP_LABEL_OTHER_STATIC};
enum {CHP_MARK_STYLE=1u,CHP_MARK_ICON=2u,CHP_MARK_HASH=4u,CHP_MARK_RESET=8u,
    CHP_MARK_TOOLTIP=16u,CHP_MARK_CHARACTER=32u,CHP_MARK_UNKNOWN_STYLE=64u,
    CHP_MARK_BAD_TOOLTIP=128u,CHP_MARK_UNKNOWN_ICON=256u,CHP_MARK_OTHER_CONTROL=512u,
    CHP_MARK_REGNAL_NAME=1024u,CHP_MARK_LASTNAME=2048u,CHP_MARK_SUFFIX_NAME=4096u};
typedef struct ChpItem {
    unsigned node,parent,depth,slots[MPP_DEPTH_LIMIT],vtable_rva,parent_vtable_rva,parent_count;
    uint32_t flags,alpha[2];unsigned label_kind,offset,length,raw_utf8_length,raw_utf16_length,plain_length,markers;
    BOOL root_header,path_complete,readable,overview_category,raw_utf8_read,raw_read,raw_empty,parse_ok;
    BOOL raw_again_same,item_path_current,item_current,plain_plus_decimal;
} ChpItem;
static unsigned chp_label_kind(const MpCountryPanelDocument *d,unsigned node,const WCHAR *label) {
    static const unsigned char country[]={0u,0u,1u,0u,0u,1u};
    static const WCHAR *const labels[]={L"Władca lub regent",L"Wiek władcy lub regenta",
        L"Zdolności administracyjne",L"Zdolności dyplomatyczne",L"Zdolności wojskowe",
        L"Posiadane lokacje",L"Ludność",L"Baza podatkowa",L"Siła armii i potencjalnych poborów",
        L"Siła floty",L"Wydarzenia krajowe",L"Premie krajowe"};
    if(mpp_path_slots(d,node,country,sizeof(country)))return CHP_LABEL_COUNTRY;
    if(!label[0])return CHP_LABEL_NONE;
    for(unsigned i=0;i<sizeof(labels)/sizeof(labels[0]);++i)
        if(!wcscmp(label,labels[i]))return CHP_LABEL_RULER+i;
    return CHP_LABEL_OTHER_STATIC;
}
/* Log only marker families, never a token's argument or visible body. The
 * actual parser result below, not this diagnostic mask, decides readability. */
static unsigned chp_name_style_marker(const WCHAR *p,unsigned available) {
    static const struct {const WCHAR *token;unsigned flag;} styles[]={
        {L"regnal_name ",CHP_MARK_REGNAL_NAME},{L"lastname ",CHP_MARK_LASTNAME},
        {L"suffix_name ",CHP_MARK_SUFFIX_NAME}};
    for(unsigned i=0u;i<sizeof(styles)/sizeof(styles[0]);++i) {
        unsigned length=(unsigned)wcslen(styles[i].token);
        if(available>=length && !wmemcmp(p,styles[i].token,length))return styles[i].flag;
    }
    return 0u;
}
static unsigned chp_markers(const WCHAR *text) {
    unsigned flags=0,length=(unsigned)wcslen(text);
    for(unsigned i=0;i<length;++i) {
        WCHAR marker=text[i];
        if(marker==0x15 || marker==L'#') {
            flags|=marker==0x15?CHP_MARK_STYLE:CHP_MARK_HASH;
            unsigned available=length-i-1u,consumed=0,kind=MPP_PUBLIC_TOOLTIP;const WCHAR *p=text+i+1u;
            if(available && p[0]==L'!'){flags|=CHP_MARK_RESET;continue;}
            if(available>=8u && !wmemcmp(p,L"TOOLTIP:",8u)) {
                flags|=CHP_MARK_TOOLTIP;
                if(available>=18u && !wmemcmp(p,L"TOOLTIP:CHARACTER,",18u))flags|=CHP_MARK_CHARACTER;
                if(!mpp_public_tooltip(p,available,&consumed,&kind))flags|=CHP_MARK_BAD_TOOLTIP;
            } else {
                /* Only a complete, exact, space-terminated token sets one
                 * of these three finite flags. Never export another token. */
                flags|=chp_name_style_marker(p,available);
                if(!mpp_public_style(p,available) &&
                   !(marker==0x15 && available>=2u && p[0]==L'L' && p[1]==L' '))flags|=CHP_MARK_UNKNOWN_STYLE;
            }
        } else if(marker==0x16) {
            flags|=CHP_MARK_ICON;
            if(length-i-1u<6u || wmemcmp(text+i+1u,L"power!",6u))flags|=CHP_MARK_UNKNOWN_ICON;
        } else if((marker<L' ' && marker!=L'\t' && marker!=L'\n' && marker!=L'\r') ||
                  (marker>=0x7Fu && marker<=0x9Fu))flags|=CHP_MARK_OTHER_CONTROL;
    }
    return flags;
}
static BOOL chp_item_sample(const MapDocument *doc,const MpCountrySource *source,
                            const MpCountryPanelDocument *panel,unsigned index,ChpItem *out) {
    ChpItem item={0};const MpCountryPanelItem *value=&panel->item[index];unsigned at=value->node,root=at;
    WCHAR raw[MPP_TEXT_CAPACITY]={0},again[MPP_TEXT_CAPACITY]={0},plain[MPP_TEXT_CAPACITY]={0},current[MPP_TEXT_CAPACITY]={0};
    char bytes[8193]={0},repeat[8193]={0};BOOL second_empty=FALSE;unsigned byte_length=0;
    if(at>=panel->node_count)return FALSE;
    const MpCountryPanelCachedNode *node=&panel->node[at];
    if(node->identity.vtable!=chp_base+TEXT_VTABLE_RVA || node->identity.count)return FALSE;
    item.node=at;item.parent=node->parent_node;item.flags=node->identity.flags;
    memcpy(item.alpha,node->identity.alpha,sizeof(item.alpha));
    item.vtable_rva=(unsigned)(node->identity.vtable-chp_base);
    if(item.parent<panel->node_count) {
        item.parent_vtable_rva=(unsigned)(panel->node[item.parent].identity.vtable-chp_base);
        item.parent_count=panel->node[item.parent].identity.count;
    }
    while(at!=UINT32_MAX && at<panel->node_count && item.depth<MPP_DEPTH_LIMIT) {
        root=at;item.slots[item.depth++]=panel->node[at].identity.slot;at=panel->node[at].parent_node;
    }
    item.path_complete=at==UINT32_MAX && item.depth;
    item.root_header=item.path_complete && panel->node[root].identity.widget==panel->layout.header.widget;
    if(!item.root_header)return FALSE;
    item.label_kind=chp_label_kind(panel,item.node,value->label);item.offset=value->offset;item.length=value->length;
    item.readable=value->readable;item.overview_category=value->overview_category;
    item.raw_utf8_read=pdx_read_utf8(node->identity.widget+0x3C8u,bytes,repeat,8192u,&byte_length);
    if(item.raw_utf8_read)item.raw_utf8_length=byte_length;
    item.raw_read=mpp_text_read(node->identity.widget,raw,&item.raw_empty);
    if(item.raw_read) {
        item.raw_utf16_length=(unsigned)wcslen(raw);item.markers=chp_markers(raw);wcscpy(plain,raw);
        item.parse_ok=!item.raw_empty && mpp_plain_public_text(plain,MPP_TEXT_CAPACITY);
        if(item.parse_ok) {
            item.plain_length=(unsigned)wcslen(plain);item.plain_plus_decimal=item.plain_length>1u && plain[0]==L'+';
            for(unsigned i=1u;item.plain_plus_decimal && i<item.plain_length;++i)
                if(plain[i]<L'0' || plain[i]>L'9')item.plain_plus_decimal=FALSE;
        }
    }
    item.raw_again_same=mpp_text_read(node->identity.widget,again,&second_empty) && item.raw_read &&
        second_empty==item.raw_empty && !wcscmp(raw,again);
    item.item_path_current=mpp_item_path_current(panel,index);
    item.item_current=mpp_panel_item_sample(doc,source,panel,index,current,MPP_TEXT_CAPACITY);
    *out=item;
    SecureZeroMemory(raw,sizeof(raw));SecureZeroMemory(again,sizeof(again));SecureZeroMemory(plain,sizeof(plain));
    SecureZeroMemory(current,sizeof(current));SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(repeat,sizeof(repeat));
    return TRUE;
}
static BOOL chp_header_sample(const MapDocument *doc,const MpCountrySource *source,MpCountryPanelDocument *out) {
    ZeroMemory(out,sizeof(*out));
    if(!mpp_panel_layout(doc,source,&out->layout) || out->layout.selected_tab!=MPP_OVERVIEW ||
       !mpp_visit(out,&out->layout.header,UINT32_MAX,0u,TRUE))return FALSE;
    out->header_count=out->count;out->loaded=TRUE;return TRUE;
}
typedef struct ChpSurface {
    BOOL list_known,list_visible,vars_known,vars_selected;
    BOOL strict_back,read_back,typed_row,source_header_read;
} ChpSurface;
/* An independent observation: Rules return may legitimately hide List and
 * remove its sort record. A refused header read must not erase a separately
 * coherent surface result. FALSE read/gate values require two equal samples
 * and their own complete final2, exactly like TRUE values. */
static BOOL chp_surface_round(unsigned round) {
    MapDocument doc[2];MpCountrySourceHeader header[2];ChpSurface observed[2];
    BOOL source_match=FALSE,valid=FALSE,coherent=FALSE;
    ZeroMemory(doc,sizeof(doc));ZeroMemory(header,sizeof(header));ZeroMemory(observed,sizeof(observed));
    ZeroMemory(&rds_last,sizeof(rds_last));RdsScope *scope=rds_begin();
    if(scope) {
        __try {
            for(unsigned i=0;i<2u;++i) {
                if(!mp_snapshot(&doc[i]))__leave;
                observed[i].list_known=doc[i].list_known;observed[i].list_visible=doc[i].list_visible;
                observed[i].vars_known=doc[i].vars.known;observed[i].vars_selected=doc[i].vars.selected;
                observed[i].strict_back=mp_surface_ready(&doc[i],MP_BACK);
                observed[i].read_back=mp_read_surface_ready(&doc[i],MP_BACK);
                observed[i].typed_row=mp_list_popup_ready(&doc[i]);
                observed[i].source_header_read=mp_country_source_header_read(&doc[i],&header[i]);
            }
            source_match=observed[0].source_header_read && observed[1].source_header_read &&
                !memcmp(&header[0],&header[1],sizeof(header[0]));
            valid=!memcmp(&doc[0],&doc[1],sizeof(doc[0])) && !memcmp(&observed[0],&observed[1],sizeof(observed[0])) &&
                (!observed[0].source_header_read || source_match);
        } __finally {coherent=rds_finish(scope,valid);}
    }
    printf("HEADER_SURFACE round=%u coherent=%u",round,coherent);
    if(coherent)printf(" list_known=%u list_visible=%u vars_known=%u vars_selected=%u strict_back=%u read_back=%u typed_row=%u source_header_read=%u source_header_match=%u final_checks_required=2 values=0\n",
        observed[0].list_known,observed[0].list_visible,observed[0].vars_known,observed[0].vars_selected,
        observed[0].strict_back,observed[0].read_back,observed[0].typed_row,observed[0].source_header_read,source_match);
    else printf(" observations_published=0 reason=%u index=%u pass=%u final_checks_required=2\n",rds_last.reason,rds_last.index,rds_last.pass);
    SecureZeroMemory(doc,sizeof(doc));SecureZeroMemory(header,sizeof(header));SecureZeroMemory(observed,sizeof(observed));
    return coherent;
}
static BOOL chp_round(unsigned round) {
    MapDocument doc={0},after_doc={0};MpCountryPanelLayout after_layout={0};
    MpCountrySource *source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*source));
    MpCountryPanelDocument *panel=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*panel));
    ChpItem item[CHP_ITEMS]={0};unsigned count=0,stage=1u,panel_stage=0;
    DWORD started=GetTickCount();uint64_t reads=chp_reads,bytes=chp_bytes;
    BOOL complete=FALSE,coherent=FALSE;
    ZeroMemory(&rds_last,sizeof(rds_last));
    if(!source || !panel)goto done;
    RdsScope *scope=rds_begin();if(!scope)goto done;
    __try {
        if(!mp_snapshot(&doc))__leave;
        stage=2u;if(!mp_country_source_load(&doc,source))__leave;
        stage=3u;if(!chp_header_sample(&doc,source,&panel[0]))__leave;
        stage=4u;if(!chp_header_sample(&doc,source,&panel[1]) || !panel[0].count ||
            memcmp(&panel[0],&panel[1],sizeof(panel[0])))__leave;
        stage=5u;count=panel[0].count<CHP_ITEMS?panel[0].count:CHP_ITEMS;
        for(unsigned i=0;i<count;++i)if(!chp_item_sample(&doc,source,&panel[0],i,&item[i]))__leave;
        stage=6u;
        if(!mp_snapshot(&after_doc) || memcmp(&doc,&after_doc,sizeof(doc)) ||
           !mp_country_source_header_current(&after_doc,source) ||
           !mp_country_member_current(&after_doc,source,panel[0].layout.source_index) ||
           !mpp_panel_layout(&after_doc,source,&after_layout) || memcmp(&panel[0].layout,&after_layout,sizeof(after_layout)))__leave;
        complete=TRUE;stage=7u;
    } __finally {panel_stage=mpp_panel_failure_stage;coherent=rds_finish(scope,complete);}
done:
    printf("HEADER_ROUND round=%u complete=%u coherent=%u stage=%u panel_stage=%u header_nodes=%u header_items=%u published_items=%u selected_page=%u selected_member_proved=%u countries=%d elapsed_ms=%lu reads=%llu bytes=%llu ranges=%u scope_bytes=%u reason=%u index=%u pass=%u final_checks_required=2\n",
        round,complete,coherent,stage,panel_stage,coherent?panel[0].node_count:0u,coherent?panel[0].count:0u,
        coherent?count:0u,coherent?panel[0].layout.selected_tab:0u,coherent,coherent?source->count:0,
        (unsigned long)(GetTickCount()-started),(unsigned long long)(chp_reads-reads),(unsigned long long)(chp_bytes-bytes),
        rds_last.ranges,rds_last.bytes,rds_last.reason,rds_last.index,rds_last.pass);
    if(coherent)for(unsigned i=0;i<count;++i) {
        const ChpItem *p=&item[i];
        printf("HEADER_ITEM round=%u index=%u root_header=%u node=%u parent=%u path_complete=%u slots=",round,i,p->root_header,p->node,p->parent,p->path_complete);
        for(unsigned j=p->depth;j;--j)printf("%s%u",j==p->depth?"":"/",p->slots[j-1u]);
        printf(" vt=%X parent_vt=%X parent_count=%u flags=%X alpha=%X,%X label_kind=%u readable=%u overview_category=%u offset=%u length=%u raw_utf8_read=%u raw_utf8_length=%u raw_read=%u raw_empty=%u raw_utf16_length=%u raw_again_same=%u parse_ok=%u plain_length=%u plain_plus_decimal=%u markers=%X path_current=%u item_current=%u values=0\n",
            p->vtable_rva,p->parent_vtable_rva,p->parent_count,p->flags,p->alpha[0],p->alpha[1],p->label_kind,
            p->readable,p->overview_category,p->offset,p->length,p->raw_utf8_read,p->raw_utf8_length,p->raw_read,p->raw_empty,
            p->raw_utf16_length,p->raw_again_same,p->parse_ok,p->plain_length,p->plain_plus_decimal,p->markers,p->item_path_current,p->item_current);
    }
    if(source){SecureZeroMemory(source,sizeof(*source));HeapFree(GetProcessHeap(),0,source);}
    if(panel){SecureZeroMemory(panel,2u*sizeof(*panel));HeapFree(GetProcessHeap(),0,panel);}
    SecureZeroMemory(item,sizeof(item));return coherent;
}
int main(int argc,char **argv) {
    if(argc!=4 || strcmp(argv[3],"--header-metadata"))return 1;
    char *end=NULL;uint64_t pid=_strtoui64(argv[1],&end,10);if(pid!=CHP_PID || *end)return 1;
    uint64_t creation=_strtoui64(argv[2],&end,10);if(creation!=CHP_CREATION || *end)return 1;
    chp_process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,CHP_PID);if(!chp_process)return 2;
    chp_started=GetTickCount();int result=2;FILETIME made,ended,kernel,user;
    if(WaitForSingleObject(chp_process,0)!=WAIT_TIMEOUT || !GetProcessTimes(chp_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation || !chp_modules() || !exact_game_hash())goto done;
    printf("HEADER_BEGIN session_pinned=1 loaded_core_pinned=1 exact_exe=1 rounds=3 max_items=%u max_ms=%u max_reads=%u max_bytes=%u pdb=0 own_layout=0 source_enumeration=1 page_traversal=0 public_header_text_internal=1 values=0 editors=0 tooltip_bodies=0 getters=0 native_calls=0 input=0 target_writes=0 foreground_proof=0 request_admission_proof=0\n",
        CHP_ITEMS,CHP_MAX_MS,CHP_MAX_READS,CHP_MAX_BYTES);
    printf("HEADER_STYLE_BITS regnal_name=%X lastname=%X suffix_name=%X exact_complete_tokens=1 values=0\n",
        CHP_MARK_REGNAL_NAME,CHP_MARK_LASTNAME,CHP_MARK_SUFFIX_NAME);
    unsigned rounds=0,coherent=0,surface_coherent=0;
    for(;rounds<3u && GetTickCount()-chp_started<CHP_MAX_MS;++rounds) {
        if(chp_surface_round(rounds))++surface_coherent;
        if(chp_round(rounds))++coherent;if(rounds<2u)Sleep(25u);
    }
    if(WaitForSingleObject(chp_process,0)!=WAIT_TIMEOUT || !chp_modules() || !exact_game_hash() ||
       !GetProcessTimes(chp_process,&made,&ended,&kernel,&user) ||
       (((uint64_t)made.dwHighDateTime<<32u)|made.dwLowDateTime)!=creation)goto done;
    printf("HEADER_END rounds=%u coherent_rounds=%u coherent_surface_rounds=%u budget_refused=%u own_core_read_refused=%u elapsed_ms=%lu reads=%llu bytes=%llu session_post=1 loaded_core_post=1 exact_exe_post=1 pdb=0 own_layout=0 values=0 native_calls=0 input=0 target_writes=0\n",
        rounds,coherent,surface_coherent,chp_budget_refused,chp_own_read_refused,(unsigned long)(GetTickCount()-chp_started),
        (unsigned long long)chp_reads,(unsigned long long)chp_bytes);
    result=rounds==3u && (coherent || surface_coherent) && !chp_budget_refused && !chp_own_read_refused?0:3;
done:CloseHandle(chp_process);return result;
}
