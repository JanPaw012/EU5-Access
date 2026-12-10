#include <shlobj.h>

/* Use Windows' current Documents path. Only the settings file's timestamp
 * and attributes are sampled, with no reads of its contents. */
static BOOL r52_settings_write_time(FILETIME *time) {
    static const WCHAR suffix[]=L"\\Paradox Interactive\\Europa Universalis V\\pdx_settings.json";
    WCHAR path[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA file;
    if(SHGetFolderPathW(NULL,CSIDL_PERSONAL,NULL,SHGFP_TYPE_CURRENT,path)!=S_OK ||
       wcslen(path)+sizeof(suffix)/sizeof(*suffix)>MAX_PATH)return FALSE;
    wcscat(path,suffix);
    if(!GetFileAttributesExW(path,GetFileExInfoStandard,&file)){
        DWORD error=GetLastError();
        *time=(FILETIME){0};
        return error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND;
    }
    if((file.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
       !(file.ftLastWriteTime.dwHighDateTime || file.ftLastWriteTime.dwLowDateTime))return FALSE;
    *time=file.ftLastWriteTime;
    return TRUE;
}

/* Only the native footer in the measured dirty variant. The clean footer
 * uses the separately verified cross, since its own callback also saves. */
static BOOL r52_settings_footer_target(const R52ObservedSurface *scope,unsigned operation,S67Target *out) {
    R52ContentList footer;
    uint32_t flags=0;
    const unsigned index=operation==S67_SETTINGS_RESTORE?0u:1u;
    if(r52_content_kind(scope)!=R52_CONTENT_SETTINGS ||
       !r52_content_list(scope,R52_BODY_FOOTER,&footer) || footer.count!=2 ||
       !s67r_label(footer.items[1].label,"Zapisz",out->label) ||
       !read_exact(footer.items[0].control+DB67_WIDGET_FLAGS_OFFSET,&flags,4) || (flags&2u))
        return FALSE;
    const R52ContentLine *item=&footer.items[index];
    out->button=item->control;
    out->textbox=item->label;
    out->page=r52_settings_window_model(scope);
    return out->page && r52_settings_model(out->button,scope->address,1599)==out->page &&
        s67r_label(item->label,index?"Zapisz":"Odrzu\xC4\x87",out->label);
}

static BOOL r52_settings_checkbox_line(const R52ObservedSurface *scope,const R52ContentLine *item,S67Target *out) {
    WCHAR name[MAX_TESTER_TEXT];
    if(r52_content_kind(scope)!=R52_CONTENT_SETTINGS || item->role!=R52_LINE_SETTING ||
       !r52_checkbox_read(scope,item->label,item->detail,&out->button,&out->value_before) ||
       !read_text_field(item->label,name) || !name[0] || wcslen(name)>=64)return FALSE;
    out->textbox=item->label;
    out->page=r52_settings_window_model(scope);
    wcscpy(out->label,name);
    return out->page!=0;
}

static BOOL r52_settings_checkbox_target(const R52ObservedSurface *scope,unsigned index,S67Target *out) {
    R52ContentList options;
    out->page_index=index;
    return r52_content_list(scope,R52_BODY_OPTIONS,&options) && index<options.count &&
        r52_settings_checkbox_line(scope,&options.items[index],out);
}

static uintptr_t r52_click_records(uintptr_t button,unsigned expected) {
    uintptr_t records=0;
    uint32_t count=0,capacity=0;
    return read_exact(button+0x308,&records,8) && s67r_pointer(records) &&
        read_exact(button+0x310,&capacity,4) && capacity>=expected && capacity<=16u &&
        read_exact(button+0x314,&count,4) && count==expected?records:0;
}

static BOOL r52_unmanaged_expression(S67Target *out,unsigned wrapper,unsigned type) {
    uintptr_t manager=0,callback=0;
    uintptr_t records=r52_click_records(out->button,1);
    uint32_t count=0;
    return records && read_exact(records+0x40,&callback,8) &&
        read_exact(out->button+0x9F8,&manager,8) && !manager &&
        read_exact(out->button+0xA0C,&count,4) && !count &&
        r52_settings_expression(out,callback,0xD019158u,0xA10B200u,wrapper,type);
}

/* In the two-callback variant, the GUI registers the generic CheckButton
 * toggle first. It returns immediately in the settings-owned mode (931=0).
 * Its member thunk must resolve to this CheckButton. */
static BOOL r52_settings_checkbox_aux(uintptr_t button,uintptr_t record) {
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    uintptr_t callback=0,vt=0,invoke=0,method=0,receiver=0;
    int32_t adjustment=0;
    unsigned char mode=0;
    return read_exact(record+0x40,&callback,8) && callback==record+8u &&
        read_exact(callback,&vt,8) && vt==base+0xCBAFC18u &&
        read_exact(vt+0x10,&invoke,8) && invoke==base+0x5BB5050u &&
        read_exact(callback+8,&method,8) && method==base+0x5B2FD70u &&
        read_exact(callback+0x10,&adjustment,4) && adjustment>=0 && adjustment<0x930 &&
        read_exact(callback+0x18,&receiver,8) && s67r_pointer(receiver) &&
        receiver+(uintptr_t)adjustment==button && read_exact(button+0x931,&mode,1) && !mode;
}

static BOOL r52_settings_unmanaged_binding(S67Target *out) {
    if(out->entry_id==S67_SETTINGS_SAVE)
        return r52_unmanaged_expression(out,0x8F37BC0u,1599u);
    if(out->entry_id!=S67_SETTINGS_CHECKBOX)return FALSE;
    uintptr_t records=r52_click_records(out->button,2),callback=0,vt=0;
    uintptr_t setting_record=records;
    if(records){
        if(!r52_settings_checkbox_aux(out->button,records))return FALSE;
        setting_record=records+0x48u;
    }else records=setting_record=r52_click_records(out->button,1);
    if(!setting_record || !read_exact(setting_record+0x40,&callback,8) || callback!=setting_record+8u)return FALSE;
    const uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    uintptr_t invoke=0,method=0,model=0,type=0;
    unsigned char pending=2;
    /* A13F90 captures the same model in the record and its closure.
     * 8F40890 derives the next state from the widget and updates the
     * CPdxBoolSetting using event 1. */
    if(!read_exact(callback,&vt,8) || vt!=base+0xC490118u ||
       !read_exact(vt+0x10,&invoke,8) || invoke!=base+0xA141C0u ||
       !read_exact(callback+8,&method,8) || method!=base+0x8F40890u ||
       !read_exact(callback+0x10,&model,8) || !s67r_pointer(model) ||
       !read_exact(setting_record,&out->setting,8) || out->setting!=model ||
       !read_exact(model,&vt,8) || vt!=base+0xC4BA3C8u ||
       !read_exact(model+0x100,&type,8) || type!=base+0xECF1238u ||
       !read_exact(model+0x108,&pending,1) || pending!=out->value_before)return FALSE;
    out->callback=callback;
    out->expression=records;
    return TRUE;
}

static BOOL r52_settings_checkbox_changed(const S67Request *request) {
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey))return FALSE;
    const R52ObservedSurface *scope=r52_overlay_candidate(&survey);
    if(!scope || scope->address!=request->before.view.address || scope->parent!=request->before.view.parent ||
       scope->owner!=request->before.view.context)return FALSE;
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    const S67Target *before=&request->target;
    S67Target now={.entry_id=S67_SETTINGS_CHECKBOX};
    return rds_finish(proof,r52_settings_checkbox_target(scope,before->page_index,&now) &&
        r52_settings_unmanaged_binding(&now) && now.button==before->button && now.textbox==before->textbox &&
        now.page==before->page && now.callback==before->callback && now.expression==before->expression &&
        now.setting==before->setting &&
        !wcscmp(now.label,before->label) && now.value_before==(before->value_before^1u));
}

static BOOL r52_settings_restored(const S67Request *request) {
    R52SurfaceSurvey survey;
    if(!r52_surface_survey(&survey))return FALSE;
    const R52ObservedSurface *scope=r52_overlay_candidate(&survey);
    if(!scope || scope->address!=request->before.view.address || scope->parent!=request->before.view.parent ||
       scope->owner!=request->before.view.context)return FALSE;
    RdsScope *proof=rds_begin();if(!proof)return FALSE;
    uintptr_t close=0,status=0;
    return rds_finish(proof,r52_settings_window_model(scope)==request->target.page &&
        r52_settings_close_button(scope,&close,&status));
}
