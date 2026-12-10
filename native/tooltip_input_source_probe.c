/* Bounded read-only probe of two slots in the first current input-action row.
 * Uses production source proof, never reads profile filename/toolbar, emits
 * metadata only, and never calls, writes, focuses or sends input to EU5. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
#include "settings_content.inc"
#include "tooltip_settings_source.inc"

static void tip_source_metadata(uintptr_t widget,unsigned slot,unsigned role) {
    uintptr_t vt=0,text=0,definition=0,cache=0,repeat[4]={0};
    BOOL ok=read_exact(widget,&vt,8) && read_exact(widget+0x1D0,&text,8) &&
        read_exact(widget+0x1D8,&definition,8) &&
        (!definition || read_exact(definition+0x58,&cache,8)) &&
        read_exact(widget,&repeat[0],8) && read_exact(widget+0x1D0,&repeat[1],8) &&
        read_exact(widget+0x1D8,&repeat[2],8) &&
        (!repeat[2] || read_exact(repeat[2]+0x58,&repeat[3],8)) &&
        repeat[0]==vt && repeat[1]==text && repeat[2]==definition && repeat[3]==cache;
    printf("INPUT_TOOLTIP_SOURCE slot=%u role=%u read=%d widget=%llx vt=%llx text_present=%d definition_present=%d cache_present=%d\n",
        slot,role,ok,(unsigned long long)widget,(unsigned long long)(vt-target_base),
        text!=0,definition!=0,cache!=0);
}
int main(int argc,char **argv) {
    if(argc!=3)return 1;
    DWORD pid=(DWORD)strtoul(argv[1],NULL,10);ULONGLONG expected=strtoull(argv[2],NULL,10);
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    FILETIME created,ended,kernel,user;
    if(!target_handle || !GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected)return 2;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);
    if(snapshot==INVALID_HANDLE_VALUE || !Module32FirstW(snapshot,&module) ||
       _wcsicmp(module.szModule,L"eu5.exe"))return 3;
    target_base=(uintptr_t)module.modBaseAddr;CloseHandle(snapshot);
    if(!exact_game_hash())return 4;
    Menu menu={0};uintptr_t login=0;unsigned logins=0;
    if(!login_state_roots(&menu,&login,&logins) || menu.found.settings_windows!=1 ||
       !object_name_is(menu.found.settings.address,"jomini_settings_window"))return 5;
    menu.root_snapshot=TRUE;
    SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));
    TtsSettingsProof *proof=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*proof));
    if(!doc || !proof)return 6;
    BOOL loaded=resolve_achievements_window(&menu.found) && build_menu_from_found(&menu) &&
        st_layout(&menu,&doc->layout) && st_model(&doc->layout,&doc->model);
    uint32_t page_id=0;
    loaded=loaded && read_exact(doc->model.selected+0x38,&page_id,4) && page_id==ST_INPUT_PAGE_HASH;
    if(loaded) {doc->loaded=TRUE;loaded=st_load_rows(doc);}
    printf("INPUT_TOOLTIP_PROBE pid=%lu creation=%llu loaded=%d input_page=%d items=%u game_calls=0 writes=0 profile_fields=0 payloads=0\n",
        (unsigned long)pid,(unsigned long long)expected,loaded,page_id==ST_INPUT_PAGE_HASH,loaded?doc->count:0);
    uintptr_t action=0;unsigned sampled=0,passed=0;
    for(unsigned i=0;loaded && i<doc->count && sampled<2u;++i) {
        const SettingsItem *item=&doc->item[i];
        if(item->kind!=ST_INPUT_SLOT || (!action && item->input_slot!=0) ||
           (action && item->input_action!=action))continue;
        action=item->input_action;
        SettingsItem fresh={0};ULONGLONG start=GetTickCount64();
        BOOL current=st_item_current(doc,i,&fresh) && !memcmp(item,&fresh,sizeof(fresh));
        BOOL captured=current && tts_settings_capture(&menu,doc,item,ST_AREA_OPTIONS,i,item->title,proof);
        BOOL retained=captured && tts_settings_current(&menu,doc,item,ST_AREA_OPTIONS,i,item->title,proof);
        printf("INPUT_TOOLTIP_PROOF index=%u slot=%u item_current=%d capture=%d current=%d ranges=%u bytes=%u elapsed_ms=%llu\n",
            i,item->input_slot,current,captured,retained,proof->range_count,proof->bytes,
            (unsigned long long)(GetTickCount64()-start));
        tip_source_metadata(item->title,item->input_slot,0);
        tip_source_metadata(item->control,item->input_slot,1);
        retained=retained && tts_settings_current(&menu,doc,item,ST_AREA_OPTIONS,i,item->title,proof);
        if(!captured) {
            SecureZeroMemory(proof,sizeof(*proof));proof->layout=doc->layout;proof->model=doc->model;
            BOOL surface=tts_surface(proof,&menu);
            BOOL input=surface && tts_input_item(proof,doc,item,i);
            printf("INPUT_TOOLTIP_DIAGNOSTIC slot=%u surface=%d input=%d ranges=%u bytes=%u\n",
                item->input_slot,surface,input,proof->range_count,proof->bytes);
        }
        ++sampled;if(retained)++passed;
        SecureZeroMemory(&fresh,sizeof(fresh));SecureZeroMemory(proof,sizeof(*proof));
    }
    SettingsModel model={0};
    BOOL stable=loaded && st_model_current(doc,&model) && !memcmp(&model,&doc->model,sizeof(model)) &&
        gui_roots_match_found(&menu.found) &&
        WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT;
    printf("INPUT_TOOLTIP_END sampled=%u passed=%u stable=%d\n",sampled,passed,stable);
    SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);
    SecureZeroMemory(proof,sizeof(*proof));HeapFree(GetProcessHeap(),0,proof);
    CloseHandle(target_handle);return stable && sampled==2u && passed==2u?0:7;
}
