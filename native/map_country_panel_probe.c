/* One bounded RPM-only panel measurement. Default: identities/callback
 * metadata. --public additionally permits PUBLIC TEXT in the proven visible
 * selected-country panel only. --overview-proof reads only the public counter
 * TEXTs omitted from Overview and their typed model/entry proofs. No other
 * TEXT payload is read on that path. No EDIT/account payloads, native calls, input,
 * hooks, writes, launch, persistent loop or memory scan. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
#include "map_country_public_text.inc"
#include "map_country_panel.inc"
#define MCO_HELPERS_ONLY
#include "map_overview_categories.inc"
#undef MCO_HELPERS_ONLY
/* Tylko własny bufor publikacji. Znacznik name_present nie jest nazwą gry
 * i nigdy nie trafia do NVDA lub publicznego wyjścia sondy. */
typedef struct MpppOverviewWorkspace {
    MpCountryPanelDocument *document;
    McoCatalogue *overview;
    MpCountryLocaleIdentity overview_locale;
    WCHAR overview_name[MCO_CATEGORY_LIMIT][256];
    unsigned overview_next;
    BOOL overview_ready,overview_cached;
} MpppOverviewWorkspace;
static void mppp_overview_log(const WCHAR *event,const ActivationRequest *request,
                              const OkBinding *binding,int value) {
    (void)request;(void)binding;
    char numeric[1536]={0};
    if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,event,-1,numeric,sizeof(numeric),NULL,NULL)>0)
        printf("OVERVIEW_APPLY_DIAGNOSTIC result=%d %s\n",value,numeric);
    SecureZeroMemory(numeric,sizeof(numeric));
}
#define MPWO_APPLY_HELPERS_ONLY
#define MpWorkspace MpppOverviewWorkspace
#define MpOverviewApplyDiagnostic MpppOverviewApplyDiagnostic
#define mpwo_apply_diagnostic mppp_overview_apply_diagnostic
#define mpwo_diagnostic_number mppp_overview_number
#define mpwo_apply_report mppp_overview_report
#define mpwo_apply mppp_overview_apply
#define activation_log mppp_overview_log
#include "map_workspace_overview.inc"
#undef activation_log
#undef mpwo_apply
#undef mpwo_apply_report
#undef mpwo_diagnostic_number
#undef mpwo_apply_diagnostic
#undef MpOverviewApplyDiagnostic
#undef MpWorkspace
#undef MPWO_APPLY_HELPERS_ONLY

static BOOL mppp_number(const char *text,ULONGLONG limit,ULONGLONG *out) {
    ULONGLONG value=0;
    if(!text || !*text || !out) return FALSE;
    for(const char *p=text;*p;++p) {
        if(*p<'0' || *p>'9') return FALSE;
        unsigned digit=(unsigned)(*p-'0');
        if(digit>limit || value>(limit-digit)/10u) return FALSE;
        value=value*10u+digit;
    }
    if(!value) return FALSE;
    *out=value;return TRUE;
}
static BOOL mppp_process(ULONGLONG creation) {
    FILETIME made,ended,kernel,user;
    return WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT &&
        GetProcessTimes(target_handle,&made,&ended,&kernel,&user) &&
        (((ULONGLONG)made.dwHighDateTime<<32)|made.dwLowDateTime)==creation;
}
static uintptr_t mppp_rva(uintptr_t at) {
    return at>=target_base && at-target_base<0x9000000u?at-target_base:0;
}
/* A single zero-argument script callback, not invocation/enable evaluation.
 * The actor uses its independent full event binder and native state guards. */
static BOOL mppp_tab_binding(uintptr_t button,uint32_t type,unsigned wrapper,MpCallbackBinding *out) {
    uintptr_t manager=0,single=0,confirm=0,before=0,pending=0,owner=0,side=0,global=0;
    uint32_t descriptor=0,codes[3]={0};unsigned char tag=0;
    AmBindingVector actions={0},callbacks={0},contexts={0},other={0};
    static const unsigned groups[]={0x470u,0x2D0u,0x510u,0x2F0u,0x3D0u,0x310u};
    if(!ach_vt(button,BUTTON_VTABLE_RVA) || !read_exact(button+0xA00u,&manager,8) ||
       !ld_pointer(manager) || !ach_vt(manager,0x62FA988u) ||
       !read_exact(manager+0x88u,&single,8) || !read_exact(manager+0x10u,&confirm,8) || confirm ||
       !read_exact(manager+0x130u,&before,8) || before ||
       !read_exact(manager+0x170u,&pending,8) || pending ||
       !ld_pointer(single) || !ach_vt(single,0x631D9B8u) ||
       !read_exact(single+0x10u,&owner,8) || owner!=button ||
       !read_exact(single+0x18u,&descriptor,4) || descriptor ||
       !am_binding_vector(button+0xA08u,1u,0x270u,1,&actions)) return FALSE;
    for(unsigned i=0;i<6u;++i) if(!am_binding_vector(button+groups[i],0u,72u,0,&other)) return FALSE;
    if(!read_exact(actions.array+0x268u,&tag,1) || tag ||
       !read_exact(actions.array+0xB4u,codes,12) || codes[0] || codes[1] || codes[2] ||
       !read_exact(actions.array+0xC0u,&side,8) || side ||
       !read_exact(actions.array+0xC8u,&global,8) || global ||
       !am_binding_vector(actions.array,1u,72u,1,&callbacks) ||
       !am_binding_vector(actions.array+0x20u,0u,8u,0,&contexts)) return FALSE;
    return mp_callback_binding(callbacks.array,button,wrapper,type,3u,out);
}
static void mppp_node(const char *kind,unsigned index,const MpCountryPanelNode *n) {
    printf("PANEL_NODE kind=%s index=%u widget=%llx parent=%llx slot=%u vt_rva=%llx flags=%x alpha=%x,%x children=%u capacity=%u\n",
        kind,index,(unsigned long long)n->widget,(unsigned long long)n->parent,n->slot,
        (unsigned long long)mppp_rva(n->vtable),n->flags,n->alpha[0],n->alpha[1],n->count,n->capacity);
}
static void mppp_public(const WCHAR *text) {
    /* Escape controls/newlines so one PUBLIC_TEXT record stays one record.
     * No grammar guess is made when reporting raw public markup for review. */
    char utf8[16385]={0};
    if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,-1,utf8,sizeof(utf8),NULL,NULL)<=0) return;
    for(const unsigned char *p=(const unsigned char *)utf8;*p;++p) {
        if(*p=='\\') fputs("\\\\",stdout);
        else if(*p=='\n') fputs("\\n",stdout);
        else if(*p=='\r') fputs("\\r",stdout);
        else if(*p=='\t') fputs("\\t",stdout);
        else if(*p<32u || *p==127u) printf("\\x%02x",*p);
        else putchar(*p);
    }
    SecureZeroMemory(utf8,sizeof(utf8));
}
static void mppp_item_path(const MpCountryPanelDocument *panel,unsigned index) {
    unsigned node=panel->item[index].node,slots[MPP_DEPTH_LIMIT],depth=0,root=node;
    while(node!=UINT32_MAX && node<panel->node_count && depth<MPP_DEPTH_LIMIT) {
        root=node;slots[depth++]=panel->node[node].identity.slot;
        node=panel->node[node].parent_node;
    }
    if(node!=UINT32_MAX || !depth) return;
    printf("PUBLIC_ITEM_PATH index=%u root=%s slots=",index,
        panel->node[root].identity.widget==panel->layout.header.widget?"header":"page");
    for(unsigned i=depth;i;--i) printf("%s%u",i==depth?"":"/",slots[i-1u]);
    node=panel->item[index].node;
    unsigned parent=panel->node[node].parent_node;
    printf(" parent_node=%u parent_vt_rva=%llx parent_count=%u\n",parent,
        parent<panel->node_count?(unsigned long long)mppp_rva(panel->node[parent].identity.vtable):0ULL,
        parent<panel->node_count?panel->node[parent].identity.count:0u);
}
/* Ten wariant buduje wyłącznie metadane widocznej strony. Nie używa
 * mpp_panel_snapshot/mpp_visit, które czytają pozostałe publiczne TEXT. */
static BOOL mppp_overview_nodes(MpCountryPanelDocument *panel,const MpCountryPanelNode *identity,
                               unsigned parent,unsigned depth) {
    uintptr_t children[MPP_CHILD_LIMIT]={0},again[MPP_CHILD_LIMIT]={0};MpCountryPanelNode repeat={0};
    if(!mpp_node_visible(identity)) return TRUE;
    if(depth>=MPP_DEPTH_LIMIT || panel->node_count>=MPP_NODE_LIMIT) return FALSE;
    for(unsigned i=0;i<panel->node_count;++i)
        if(panel->node[i].identity.widget==identity->widget) return FALSE;
    unsigned node=panel->node_count++;
    panel->node[node].identity=*identity;panel->node[node].parent_node=parent;panel->node[node].depth=depth;
    if(identity->vtable==target_base+TEXT_VTABLE_RVA) {
        if(identity->count) return FALSE;
    } else if(mpp_container(identity->vtable)) {
        if(identity->count && !read_exact(identity->array,children,(SIZE_T)identity->count*8u)) return FALSE;
        for(unsigned i=0;i<identity->count;++i) {
            MpCountryPanelNode child={0};
            for(unsigned j=0;j<i;++j) if(children[i]==children[j]) return FALSE;
            if(!mpp_node_read(children[i],identity->widget,identity->context,i,&child) ||
               !mppp_overview_nodes(panel,&child,node,depth+1u)) return FALSE;
        }
        if(identity->count && (!read_exact(identity->array,again,(SIZE_T)identity->count*8u) ||
           memcmp(children,again,(SIZE_T)identity->count*8u))) return FALSE;
    }
    return mpp_node_read(identity->widget,identity->parent,identity->context,identity->slot,&repeat) &&
        !memcmp(identity,&repeat,sizeof(repeat));
}
static BOOL mppp_overview_proof(const MapDocument *doc,const MpCountrySource *source,
                               const MpCountryPanelLayout *layout,ULONGLONG creation) {
    MpCountryPanelDocument *panel=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*panel));
    McoCatalogue *catalogue=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*catalogue));
    MpCountryPanelLayout after={0};unsigned stage=1u,completed=0u,matching=0u;BOOL ok=FALSE;
    if(!panel || !catalogue || layout->selected_tab!=MPP_OVERVIEW || !layout->visible[MPP_OVERVIEW]) goto done;
    panel->layout=*layout;panel->loaded=TRUE;
    stage=2u;
    if(!mppp_overview_nodes(panel,&layout->page[MPP_OVERVIEW],UINT32_MAX,0u)) goto done;
    stage=3u;
    if(!mco_snapshot(doc,source,panel,catalogue) || !mppp_process(creation)) goto done;
    printf("OVERVIEW_PROOF categories=%u nodes=%u source_count=%d source_capacity=%d game_lobby=%llx type=%u category_type=%u double_stable=1 native_calls=0\n",
        catalogue->count,panel->node_count,catalogue->source.count,catalogue->source.capacity,
        (unsigned long long)catalogue->game_lobby,catalogue->game_lobby_type,catalogue->category_type);
    for(unsigned i=0;i<catalogue->count;++i) {
        const McoCategoryProof *entry=&catalogue->entry[i];
        WCHAR raw[MPP_TEXT_CAPACITY]={0},repeat[MPP_TEXT_CAPACITY]={0},plain[MPP_TEXT_CAPACITY]={0},expected[32]={0};
        BOOL empty=FALSE;unsigned char header[16]={0};unsigned node=entry->text_node;
        stage=4u;
        if(node>=panel->node_count || !mco_entry_current(doc,source,panel,catalogue,i)) goto row_fail;
        uintptr_t widget=panel->node[node].identity.widget;
        stage=5u;
        if(!read_exact(widget+0x3C8u,header,16u) || !mpp_text_read(widget,raw,&empty) || empty ||
           !mpp_text_read(widget,repeat,&empty) || empty || wcscmp(raw,repeat)) goto row_fail;
        wcscpy(plain,raw);BOOL parsed=mpp_plain_public_text(plain,MPP_TEXT_CAPACITY);
        BOOL equal=parsed && swprintf(expected,32u,L"%d",entry->items.count)>0 && !wcscmp(plain,expected);
        stage=6u;
        if(!mco_entry_current(doc,source,panel,catalogue,i) || !mpp_panel_layout(doc,source,&after) ||
           memcmp(layout,&after,sizeof(after)) || !mppp_process(creation)) goto row_fail;
        printf("OVERVIEW_COUNTER index=%u model=%llx row=%llx text=%llx type=%u items_count=%d items_capacity=%d entry_current=1 tag15=%u raw_length=%u parsed=%d parsed_length=%u exact_count=%d raw=",
            i,(unsigned long long)entry->model,(unsigned long long)entry->row.widget,(unsigned long long)widget,
            entry->type,entry->items.count,entry->items.capacity,header[15],(unsigned)wcslen(raw),parsed,
            parsed?(unsigned)wcslen(plain):0u,equal);
        mppp_public(raw);fputs(" plain=",stdout);if(parsed)mppp_public(plain);putchar('\n');
        ++completed;if(equal)++matching;
        SecureZeroMemory(raw,sizeof(raw));SecureZeroMemory(repeat,sizeof(repeat));SecureZeroMemory(plain,sizeof(plain));
        continue;
row_fail:
        SecureZeroMemory(raw,sizeof(raw));SecureZeroMemory(repeat,sizeof(repeat));SecureZeroMemory(plain,sizeof(plain));
        goto done;
    }
    stage=7u;
    if(!mp_document_current(doc) || !mpp_panel_layout(doc,source,&after) ||
       memcmp(layout,&after,sizeof(after)) || !mppp_process(creation)) goto done;
    ok=TRUE;stage=0u;
done:
    printf("OVERVIEW_PROOF_END stage=%u completed=%u exact_counts=%u stable=%d native_calls=0 private_payloads=0 other_text_payloads=0\n",
        stage,completed,matching,ok);
    if(catalogue){SecureZeroMemory(catalogue,sizeof(*catalogue));HeapFree(GetProcessHeap(),0,catalogue);}
    if(panel){SecureZeroMemory(panel,sizeof(*panel));HeapFree(GetProcessHeap(),0,panel);}
    return ok;
}
static BOOL mppp_overview_apply_proof(const MapDocument *doc,const MpCountrySource *source,
                                     const MpCountryPanelLayout *layout,ULONGLONG creation) {
    MpppOverviewWorkspace *workspace=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*workspace));
    MpCountryPanelLayout after={0};unsigned stage=1u,before=0u,first_count=0u;BOOL applied=FALSE,cached=FALSE,ok=FALSE;
    if(!workspace || layout->selected_tab!=MPP_OVERVIEW || !layout->visible[MPP_OVERVIEW]) goto done;
    workspace->document=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*workspace->document));
    workspace->overview=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*workspace->overview));
    stage=2u;
    if(!workspace->document || !workspace->overview || !mpc_locale_read(&workspace->overview_locale) ||
       !mpp_panel_snapshot(doc,source,workspace->document) ||
       memcmp(layout,&workspace->document->layout,sizeof(*layout)) ||
       !mco_snapshot(doc,source,workspace->document,workspace->overview) || !mppp_process(creation)) goto done;
    workspace->overview_next=workspace->overview->count;
    for(unsigned i=0;i<workspace->overview->count;++i) workspace->overview_name[i][0]=L'1';
    before=workspace->document->count;
    printf("OVERVIEW_APPLY_INPUT nodes=%u before=%u omitted=%u categories=%u locale_current=%d no_native_names=1 native_calls=0\n",
        workspace->document->node_count,before,workspace->document->omitted_category_counts,
        workspace->overview->count,mpc_locale_current(&workspace->overview_locale));
    stage=3u;
    applied=mppp_overview_apply(workspace,doc,source);
    if(!applied) goto done;
    first_count=workspace->document->count;
    stage=4u;
    if(!workspace->overview_ready || workspace->document->omitted_category_counts ||
       first_count!=before+workspace->overview->count || !mpc_locale_current(&workspace->overview_locale) ||
       !mpp_panel_layout(doc,source,&after) || memcmp(layout,&after,sizeof(after)) || !mppp_process(creation)) goto done;
    for(unsigned i=0;i<workspace->overview->count;++i) {
        if(!workspace->document->item[before+i].overview_category ||
           workspace->document->item[before+i].category_index!=i ||
           !mco_entry_current(doc,source,workspace->document,workspace->overview,i)) goto done;
    }
    stage=5u;
    if(!mpp_panel_snapshot(doc,source,workspace->document) ||
       memcmp(layout,&workspace->document->layout,sizeof(*layout)) || workspace->document->count!=before ||
       !mpc_locale_current(&workspace->overview_locale) || !mppp_process(creation)) goto done;
    stage=6u;
    cached=mppp_overview_apply(workspace,doc,source);
    if(!cached) goto done;
    stage=7u;
    if(workspace->document->count!=first_count || workspace->document->omitted_category_counts ||
       !workspace->overview_ready || !mpc_locale_current(&workspace->overview_locale) ||
       !mpp_panel_layout(doc,source,&after) || memcmp(layout,&after,sizeof(after)) || !mppp_process(creation)) goto done;
    for(unsigned i=0;i<workspace->overview->count;++i)
        if(!mco_entry_current(doc,source,workspace->document,workspace->overview,i)) goto done;
    ok=TRUE;stage=0u;
done:
    printf("OVERVIEW_APPLY_END stage=%u applied=%d cache_applied=%d before=%u first_count=%u final_count=%u stable=%d no_native_names=1 native_calls=0 private_payloads=0 nvda_calls=0\n",
        stage,applied,cached,before,first_count,workspace && workspace->document?workspace->document->count:0u,ok);
    if(workspace) {
        if(workspace->overview){SecureZeroMemory(workspace->overview,sizeof(*workspace->overview));HeapFree(GetProcessHeap(),0,workspace->overview);}
        if(workspace->document){SecureZeroMemory(workspace->document,sizeof(*workspace->document));HeapFree(GetProcessHeap(),0,workspace->document);}
        SecureZeroMemory(workspace,sizeof(*workspace));HeapFree(GetProcessHeap(),0,workspace);
    }
    return ok;
}
#ifndef MPP_PROBE_HELPERS_ONLY
int main(int argc,char **argv) {
    BOOL public_text=argc==4 && !strcmp(argv[3],"--public");
    BOOL overview_proof=argc==4 && !strcmp(argv[3],"--overview-proof");
    BOOL apply_proof=argc==4 && !strcmp(argv[3],"--overview-apply-proof");
    ULONGLONG pid=0,creation=0;int result=2;MpCountrySource *source=NULL;MpCountryPanelDocument *panel=NULL;
    if((argc!=3 && !public_text && !overview_proof && !apply_proof) || !mppp_number(argv[1],MAXDWORD,&pid) ||
       !mppp_number(argv[2],UINT64_MAX,&creation)) return 1;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle) return 2;
    if(!mppp_process(creation)) goto done;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(snapshot==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    BOOL match=Module32FirstW(snapshot,&module) && !_wcsicmp(module.szModule,L"eu5.exe");CloseHandle(snapshot);
    if(!match) {result=3;goto done;}
    target_base=(uintptr_t)module.modBaseAddr;
    if(!exact_game_hash()) {result=4;goto done;}
    MapDocument doc={0};MpCountryPanelLayout layout={0},after={0};
    source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*source));
    if(!source) {result=5;goto done;}
    BOOL map=mp_snapshot(&doc),countries=map && mp_country_source_load(&doc,source);
    BOOL loaded=countries && mpp_panel_layout(&doc,source,&layout);
    printf("COUNTRY_PANEL pid=%llu creation=%llu exact_exe=1 map=%d source=%d layout=%d stage=%u public=%d overview_proof=%d apply_proof=%d native_calls=0 heap_scan=0 private_payloads=0\n",
        pid,creation,map,countries,loaded,mpp_panel_failure_stage,public_text,overview_proof,apply_proof);
    if(!loaded) {result=6;goto done;}
    if(overview_proof) {result=mppp_overview_proof(&doc,source,&layout,creation)?0:10;goto done;}
    if(apply_proof) {result=mppp_overview_apply_proof(&doc,source,&layout,creation)?0:11;goto done;}
    printf("PANEL_SELECTION country=%llx fullref=%x provider=%llx provider_vt_rva=%llx resolve_rva=%llx source_index=%u database=%llx database_count=%u context_record=%llx descriptor_rva=%llx getter_rva=%llx native_page=%u selected_tab=%u\n",
        (unsigned long long)layout.country,layout.fullref,(unsigned long long)layout.provider,
        (unsigned long long)mppp_rva(layout.provider_vtable),(unsigned long long)mppp_rva(layout.resolve),layout.source_index,
        (unsigned long long)layout.database,layout.database_count,(unsigned long long)layout.country_record,
        (unsigned long long)mppp_rva(layout.descriptor&~(uintptr_t)1),(unsigned long long)mppp_rva(layout.getter),
        layout.native_page,layout.selected_tab);
    for(unsigned i=0;i<6u;++i) mppp_node("rootpath",i,&layout.rootpath[i]);
    mppp_node("header",0,&layout.header);
    static const unsigned wrappers[5]={0xE2F9D0u,0xE2FA30u,0xE2FA50u,0xE2F9F0u,0xE2FA10u};
    for(unsigned i=0;i<MPP_TAB_COUNT;++i) {
        MpCallbackBinding first={0},second={0};
        BOOL bound=mppp_tab_binding(layout.tab[i].widget,doc.vars.type,wrappers[i],&first) &&
            mppp_tab_binding(layout.tab[i].widget,doc.vars.type,wrappers[i],&second) && !memcmp(&first,&second,sizeof(first));
        BOOL full_binding=mpt_button_binding(&doc,layout.tab[i].widget,i);
        mppp_node("page",i,&layout.page[i]);mppp_node("tab",i,&layout.tab[i].button);
        printf("PANEL_TAB index=%u caption=%llx visible=%d selected=%d binding=%d full_binding=%d wrapper_rva=%llx callback_rva=%llx type=%u kind=%d dependency=%d\n",
            i,(unsigned long long)layout.tab[i].caption,layout.visible[i],i==layout.selected_tab,bound,full_binding,
            (unsigned long long)(bound?mppp_rva(first.expression.wrapper):0u),
            (unsigned long long)(bound?mppp_rva(first.function):0u),bound?first.expression.type:0u,
            bound?first.expression.kind:-1,bound?first.expression.dependency:-1);
    }
    MpStartBinding start={0};WCHAR start_caption[256]={0};
    BOOL start_full=mps_button_binding_sample(&doc,&start) && mps_button_binding(&doc);
    BOOL start_sp=mps_single_player(&doc);
    BOOL start_text=public_text && mps_start_caption(&doc,start_caption,256u);
    printf("PANEL_START full_binding=%d single_player=%d slot=%u button=%llx caption_read=%d native_enabled_evaluated=0\n",
        start_full,start_sp,start.active_slot,(unsigned long long)start.button,start_text);
    if(start_text) {fputs("PUBLIC_START value=",stdout);mppp_public(start_caption);putchar('\n');}
    SecureZeroMemory(start_caption,sizeof(start_caption));
    if(public_text) {
        panel=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*panel));
        if(!panel || !mpp_panel_snapshot(&doc,source,panel)) {result=7;goto done;}
        printf("PANEL_PUBLIC_SNAPSHOT nodes=%u items=%u header_items=%u omitted_category_counts=%u selected_tab=%u double_stable=1\n",
            panel->node_count,panel->count,panel->header_count,panel->omitted_category_counts,panel->layout.selected_tab);
        for(unsigned i=0;i<MPP_TAB_COUNT;++i) {
            WCHAR text[256]={0};
            if(!mpp_panel_tab_current(&doc,source,panel,i,text,256u)) {result=8;goto done;}
            printf("PUBLIC_TAB index=%u value=",i);mppp_public(text);putchar('\n');SecureZeroMemory(text,sizeof(text));
        }
        for(unsigned i=0;i<panel->count;++i) {
            mppp_item_path(panel,i);
            if(panel->item[i].page_notice) {
                WCHAR spoken[MPP_TEXT_CAPACITY]={0};
                BOOL current=mpp_panel_item_current(&doc,source,panel,i,spoken,MPP_TEXT_CAPACITY);
                printf("PUBLIC_NOTICE index=%u current=%d value=",i,current);
                if(current) mppp_public(spoken);putchar('\n');
                SecureZeroMemory(spoken,sizeof(spoken));
                if(!current) {result=8;goto done;}
                continue;
            }
            WCHAR first[MPP_TEXT_CAPACITY]={0},second[MPP_TEXT_CAPACITY]={0};BOOL empty=FALSE;
            uintptr_t widget=panel->node[panel->item[i].node].identity.widget;
            BOOL read=mpp_item_path_current(panel,i) && mpp_panel_layout(&doc,source,&after) &&
                !memcmp(&layout,&after,sizeof(layout)) && mpp_text_read(widget,first,&empty) && !empty &&
                mpp_text_read(widget,second,&empty) && !empty && !wcscmp(first,second) &&
                mpp_item_path_current(panel,i) && mpp_panel_layout(&doc,source,&after) &&
                !memcmp(&layout,&after,sizeof(layout)) && mppp_process(creation);
            printf("PUBLIC_TEXT index=%u node=%u widget=%llx offset=%u length=%u readable=%d read=%d label=",
                i,panel->item[i].node,(unsigned long long)widget,panel->item[i].offset,panel->item[i].length,panel->item[i].readable,read);
            mppp_public(panel->item[i].label);fputs(" value=",stdout);if(read) mppp_public(first);putchar('\n');
            WCHAR spoken[MPP_TEXT_CAPACITY]={0};
            BOOL current=mpp_panel_item_current(&doc,source,panel,i,spoken,MPP_TEXT_CAPACITY);
            printf("PUBLIC_SPEECH index=%u current=%d value=",i,current);if(current)mppp_public(spoken);putchar('\n');
            SecureZeroMemory(spoken,sizeof(spoken));
            SecureZeroMemory(first,sizeof(first));SecureZeroMemory(second,sizeof(second));
            if(!read) {result=8;goto done;}
        }
    }
    BOOL stable=mpp_panel_layout(&doc,source,&after) && !memcmp(&layout,&after,sizeof(layout)) && mppp_process(creation);
    printf("PANEL_END stable=%d native_calls=0 heap_scan=0 private_payloads=0\n",stable);result=stable?0:9;
done:
    if(panel) {SecureZeroMemory(panel,sizeof(*panel));HeapFree(GetProcessHeap(),0,panel);}
    if(source) {SecureZeroMemory(source,sizeof(*source));HeapFree(GetProcessHeap(),0,source);}
    CloseHandle(target_handle);target_handle=NULL;return result;
}
#endif
