/* Actual map reader/state binding through bounded RPM. No native calls,
 * input, GUI writes, TEXT/EDIT payloads or historical Menu dependency. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
static uintptr_t mp_probe_rva(uintptr_t at) {
    return at>=target_base && at-target_base<0x9000000u?at-target_base:0;
}
int main(int argc,char **argv) {
    if(argc!=3) return 1;
    char *end=NULL;unsigned long pid=strtoul(argv[1],&end,10);if(!pid || *end) return 1;
    ULONGLONG expected=_strtoui64(argv[2],&end,10);if(!expected || *end) return 1;
    int result=2;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!target_handle) return 2;
    FILETIME created,ended,kernel,user;
    if(!GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) goto done;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);
    if(snap==INVALID_HANDLE_VALUE) {result=3;goto done;}
    MODULEENTRY32W mod={0};mod.dwSize=sizeof(mod);
    BOOL matched=Module32FirstW(snap,&mod) && !_wcsicmp(mod.szModule,L"eu5.exe");CloseHandle(snap);
    if(!matched) {result=3;goto done;}target_base=(uintptr_t)mod.modBaseAddr;
    if(!exact_game_hash()) {result=4;goto done;}
    MapDocument doc={0};MapLayout controls={0};NgLobbyProof proof={0};
    BOOL ready=ng_lobby_ready(&proof),control_ready=mp_controls_snapshot(&controls),loaded=mp_snapshot(&doc);
    printf("MAP_PRODUCTION pid=%lu creation=%llu exact_exe=1 ready=%d controls=%d loaded=%d count=%u list_known=%d list_visible=%d native_calls=0 text_payloads=0 private_payloads=0\n",
        pid,expected,ready,control_ready,loaded,doc.count,doc.list_known,doc.list_visible);
    if(!loaded) {result=5;goto done;}
    printf("MAP_PUBLIC_TAB known=%d selected=%d model=%llx type=%u record=%llx generation=%u dictionary_count=%u mask=%u max_probe=%u public_values_only=1\n",
        doc.vars.known,doc.vars.selected,(unsigned long long)doc.vars.model,doc.vars.type,
        (unsigned long long)doc.vars.record,doc.vars.generation,doc.vars.count,doc.vars.mask,doc.vars.max_probe);
    uintptr_t selected_provider=0,provider_vt=0,provider_get=0,world=0,world_vt=0,database=0,db_vt=0;
    uint32_t selected_ref=UINT32_MAX;
    BOOL selection_read=read_exact(doc.layout.proof.model+0x68u,&selected_provider,8) &&
        read_exact(doc.layout.proof.model+0x70u,&selected_ref,4);
    if(ld_pointer(selected_provider)) {
        (void)read_exact(selected_provider,&provider_vt,8);
        if(mp_probe_rva(provider_vt)) (void)read_exact(provider_vt+8u,&provider_get,8);
    }
    (void)read_exact(target_base+0x83572E0u,&world,8);
    if(ld_pointer(world)) (void)read_exact(world,&world_vt,8);
    (void)read_exact(target_base+0x83B3E58u,&database,8);
    if(ld_pointer(database)) (void)read_exact(database,&db_vt,8);
    printf("MAP_SELECTED_METADATA read=%d provider=%llx provider_vt_rva=%llx provider_get_rva=%llx fullref=%x world=%llx world_vt_rva=%llx country_database=%llx database_vt_rva=%llx native_calls=0\n",
        selection_read,(unsigned long long)selected_provider,(unsigned long long)mp_probe_rva(provider_vt),
        (unsigned long long)mp_probe_rva(provider_get),selected_ref,(unsigned long long)world,
        (unsigned long long)mp_probe_rva(world_vt),(unsigned long long)database,(unsigned long long)mp_probe_rva(db_vt));
    uintptr_t location_db=0,country_provider=0,country_provider_vt=0,country_resolve=0,world_child=0;
    unsigned char world_byte=0;
    BOOL provider_read=read_exact(target_base+0x7601780u,&location_db,8) && ld_pointer(location_db) &&
        read_exact(location_db+0x108u,&country_provider,8) && ld_pointer(country_provider);
    if(provider_read) country_provider+=0x21DF8u; /* inline wrapper, complete3828EC0 */
    provider_read=provider_read &&
        read_exact(country_provider,&country_provider_vt,8) && mp_probe_rva(country_provider_vt) &&
        read_exact(country_provider_vt+8u,&country_resolve,8);
    BOOL world_read=world_vt==target_base+0x640ED08u && read_exact(world+0x20B8u,&world_child,8) &&
        ld_pointer(world_child) && read_exact(world_child+0x45u,&world_byte,1);
    printf("MAP_SELECTION_GUARD_METADATA provider_read=%d provider_vt_rva=%llx resolve_rva=%llx resolver_uses_global_country_db=%d world_read=%d child_flags=%x native_calls=0\n",
        provider_read,(unsigned long long)mp_probe_rva(country_provider_vt),(unsigned long long)mp_probe_rva(country_resolve),
        country_provider_vt==target_base+0x65FBB28u && country_resolve==target_base+0x38AA340u,world_read,world_byte);
    MpCountrySourceHeader metadata={0};MpCountryMember first_member={0};MpCountrySelectIdentity selection_identity={0};
    uintptr_t metadata_vt=0;BOOL identity_ready=FALSE;
    if(read_exact(doc.layout.proof.session.handler+0xF88u,&metadata.source,8) && ld_pointer(metadata.source) &&
       read_exact(metadata.source,&metadata_vt,8) && metadata_vt==target_base+0x6390B08u &&
       read_exact(metadata.source+0x3F8u,&metadata.array,8) && read_exact(metadata.source+0x404u,&metadata.count,4) &&
       metadata.count>0 && (unsigned)metadata.count<=MP_COUNTRY_LIMIT &&
       mp_country_member_read(&metadata,0,&first_member))
        identity_ready=mpcs_identity(&first_member,&selection_identity);
    printf("MAP_COUNTRY_SELECT_IDENTITY ready=%d source_count=%d kind=%d state=%d only_identity=1 playable_not_evaluated=1 native_calls=0\n",
        identity_ready,metadata.count,identity_ready?selection_identity.country_kind:-1,
        identity_ready?selection_identity.country_state:-1);
    if(selection_read && selected_ref!=UINT32_MAX && ld_pointer(database)) {
        uintptr_t slots=0,country=0,primary=0,secondary=0,provider_function=0;uint32_t count=0,reference=UINT32_MAX;
        BOOL resolved=read_exact(database+0x30u,&slots,8) && ld_pointer(slots) &&
            read_exact(database+0x3Cu,&count,4) && (selected_ref&0xFFFFFFu)<count &&
            read_exact(slots+(uintptr_t)(selected_ref&0xFFFFFFu)*16u+8u,&country,8) && ld_pointer(country) &&
            read_exact(country,&primary,8) && primary==target_base+0x65E5DD0u &&
            read_exact(country+8u,&secondary,8) && secondary==target_base+0x65E7AA8u &&
            read_exact(country+0x10u,&reference,4) && reference==selected_ref;
        if(resolved) (void)read_exact(primary+0x10u,&provider_function,8);
        printf("MAP_SELECTED_COUNTRY resolved=%d country=%llx fullref_match=%d provider_function_rva=%llx no_text=1\n",
            resolved,(unsigned long long)country,reference==selected_ref,(unsigned long long)mp_probe_rva(provider_function));
    }
    const unsigned state_offsets[]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};
    for(unsigned i=0;i<5;++i) {
        uint32_t count=UINT32_MAX;BOOL read=read_exact(doc.layout.proof.context+state_offsets[i],&count,4);
        printf("MAP_CONTEXT_LIST offset=%x read=%d count=%u\n",state_offsets[i],read,count);
    }
    const unsigned pointer_offsets[]={0xD8,0xE0,0x118,0x120,0x130,0x148,0x150};
    for(unsigned i=0;i<7;++i) {
        uintptr_t pointer=0,vt=0,parent=0,context=0;BOOL read=read_exact(doc.layout.proof.context+pointer_offsets[i],&pointer,8);
        if(pointer && ld_pointer(pointer)) {
            (void)read_exact(pointer,&vt,8);(void)read_exact(pointer+0xF0,&parent,8);(void)read_exact(pointer+0xE0,&context,8);
        }
        printf("MAP_CONTEXT_POINTER offset=%x read=%d pointer=%llx vt_rva=%llx parent=%llx context=%llx is_back=%d is_tab=%d is_tab_icon=%d is_tab_caption=%d\n",
            pointer_offsets[i],read,(unsigned long long)pointer,(unsigned long long)(vt?vt-target_base:0),
            (unsigned long long)parent,(unsigned long long)context,pointer==doc.layout.back,pointer==doc.layout.tab,
            pointer==doc.layout.path[MPP_TAB_ICON].address,pointer==doc.layout.tab_caption);
    }
    uintptr_t popup_array=0;uint32_t popup_count=0,popup_capacity=0;
    if(read_exact(doc.layout.proof.context+0x1C0u,&popup_array,8) &&
       read_exact(doc.layout.proof.context+0x1C8u,&popup_capacity,4) &&
       read_exact(doc.layout.proof.context+0x1CCu,&popup_count,4) &&
       popup_count<=4u && popup_capacity>=popup_count && popup_capacity<=32u &&
       (!popup_count || ld_pointer(popup_array))) {
        for(unsigned i=0;i<popup_count;++i) {
            uintptr_t window=0,owner=0,vt=0,parent=0,context=0;unsigned char flag=0;
            uint32_t flags=0,count=0;char name[129]={0},repeat[129]={0};unsigned length=0;
            uintptr_t entry=popup_array+(uintptr_t)i*32u;
            BOOL read=read_exact(entry,&window,8) && read_exact(entry+8u,&owner,8) && read_exact(entry+0x10u,&flag,1) &&
                ld_pointer(window) && read_exact(window,&vt,8) && read_exact(window+0xF0u,&parent,8) &&
                read_exact(window+0xE0u,&context,8) && read_exact(window+0xD8u,&flags,4) &&
                read_exact(window+0x104u,&count,4) && pdx_read_utf8(window+0x198u,name,repeat,128,&length);
            printf("MAP_POPUP index=%u read=%d array=%llx capacity=%u window=%llx owner=%llx flag=%u vt_rva=%llx parent=%llx context=%llx flags=%x children=%u name=%s\n",
                i,read,(unsigned long long)popup_array,popup_capacity,(unsigned long long)window,(unsigned long long)owner,flag,
                (unsigned long long)(vt?vt-target_base:0),(unsigned long long)parent,(unsigned long long)context,flags&0xFFFFFu,count,read?name:"unreadable");
        }
    }
    for(unsigned i=MPP_RIGHT_PANEL;i<MP_PATH_LIMIT;++i) {
        const MpPathNode *node=&doc.layout.path[i];
        printf("MAP_LIST_PATH index=%u widget=%llx flags=%x count=%u\n",i,(unsigned long long)node->address,node->flags,node->count);
    }
    printf("MAP_CONTROL_SNAPSHOT_CURRENT=%d\n",mp_controls_current(&doc.layout));
    BOOL all=TRUE;
    for(unsigned kind=MP_LIST;kind<=MP_BACK;++kind) {
        BOOL bound=mp_button_binding(&doc.layout,kind),surface=mp_surface_ready(&doc,kind);
        ActivationRequest r={0};MenuActionBinding actual={0};
        r.menu_action=TRUE;r.map_action=TRUE;r.map_kind=kind;r.confirmed=kind==MP_BACK;
        r.entry_id=104u+kind;r.map_owner=doc.layout.proof.owner;r.map_model=doc.layout.proof.model;
        r.map_handler=doc.layout.proof.session.handler;r.map_layer=doc.layout.proof.layer;
        r.map_root=doc.layout.proof.root;r.map_context=doc.layout.proof.context;
        r.map_back=doc.layout.back;r.map_tab=doc.layout.tab;r.map_list=doc.layout.list;r.map_list_visible=doc.list_visible;
        r.map_game_lobby=doc.vars.model;
        r.tester.ok_button=kind==MP_BACK?doc.layout.back:doc.layout.tab;wcscpy(r.label,mp_action_label(kind));
        BOOL roots=discover_gui_dialogs_from_roots(&r.found),state=roots && menu_action_state(&r,&actual);
        BOOL picker=state && map_pick_tree(actual.root,actual.context,actual.large_layer) &&
            menu_pick_tree(actual.special,actual.context);
        printf("MAP_CONTROL kind=%u button=%llx bound=%d surface=%d roots=%d common_state=%d depth=%u large_layer=%llx picker_preflight=%d\n",
            kind,(unsigned long long)r.tester.ok_button,bound,surface,roots,state,actual.depth,(unsigned long long)actual.large_layer,picker);
        all=all && bound && surface && state && picker;
    }
    for(unsigned i=0;i<doc.count;++i) {
        WCHAR speech[MAX_TESTER_SPEECH]={0};BOOL formatted=mp_format(&doc,i,speech);
        printf("MAP_ITEM index=%u formatted=%d speech_length=%zu\n",i,formatted,formatted?wcslen(speech):0u);
        all=all && formatted;SecureZeroMemory(speech,sizeof(speech));
    }
    BOOL stable=mp_document_current(&doc) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("MAP_END stable=%d native_calls=0 heap_scan=0\n",stable);
    result=all && stable?0:6;
    SecureZeroMemory(&doc,sizeof(doc));SecureZeroMemory(&controls,sizeof(controls));SecureZeroMemory(&proof,sizeof(proof));
done:
    CloseHandle(target_handle);target_handle=NULL;return result;
}
