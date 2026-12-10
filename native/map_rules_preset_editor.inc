#ifndef EU5ACCESS_MAP_RULES_PRESET_EDITOR
#define EU5ACCESS_MAP_RULES_PRESET_EDITOR
/* Private Win32 edit/list UI, following the existing DLC/account editor.
 * These values never enter ActivationRequest, probes, logs or diagnostics.
 * This module collects an explicit user choice; native commit is a separate
 * checked boundary once this preset's callback/ABI has been proved. */
#define MRW_NAME_LIMIT 240u
typedef struct MrwPrivateValues {
    WCHAR edit[MRW_NAME_LIMIT+1u],draft[MRW_NAME_LIMIT+1u];
    WCHAR name[MRC_PRESET_LIMIT][MRW_NAME_LIMIT+1u];
    unsigned count;int32_t selected;
} MrwPrivateValues;
typedef struct MrwEditor {
    const MrwPrivateValues *values;
    Speech *speech;
    WCHAR value[MRW_NAME_LIMIT+1u];
    int choice,armed_choice;
    DWORD committed,deadline;
    BOOL list,valid,armed;
} MrwEditor;
static BOOL mrw_private_utf8(uintptr_t field,WCHAR out[MRW_NAME_LIMIT+1u]) {
    char first[MRW_NAME_LIMIT*4u+1u]={0},second[MRW_NAME_LIMIT*4u+1u]={0};unsigned length=0;
    if(!out)return FALSE;out[0]=0;
    BOOL valid=pdx_read_utf8(field,first,second,MRW_NAME_LIMIT*4u,&length) &&
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,first,(int)length+1,out,MRW_NAME_LIMIT+1u)>0;
    if(valid)for(unsigned i=0;out[i];++i)if(out[i]<L' ' || (out[i]>=0x7Fu && out[i]<=0x9Fu)){valid=FALSE;break;}
    if(!valid)SecureZeroMemory(out,sizeof(WCHAR)*(MRW_NAME_LIMIT+1u));
    SecureZeroMemory(first,sizeof(first));SecureZeroMemory(second,sizeof(second));return valid;
}
static BOOL mrw_rules_target_path(const MrwSource *s,uintptr_t target) {
    if(!s || !s->loaded || !target)return FALSE;
    uintptr_t at=target,child=0,seen[MGR_PATH_LIMIT]={0};BOOL rules=FALSE;
    for(unsigned depth=0;depth<MGR_PATH_LIMIT;++depth) {
        MgrNode n={0};TncState canvas={0};
        for(unsigned i=0;i<depth;++i)if(seen[i]==at)return FALSE;
        seen[depth]=at;
        if(!mgr_node(at,s->root.view.context,&n) || (n.flags&0x1Au) ||
           (child && !mgr_membership(&n,child)) ||
           tnc_current(mgr_canvas_read,NULL,s->root.view.context,at,1,&canvas)!=TNC_OK)return FALSE;
        if(at==s->root.view.window) {
            if(n.vtable!=s->root.view.window_vtable || !object_name_is(at,"game_rules"))return FALSE;
            rules=TRUE;
        }
        if(at==s->root.view.root)
            return rules && !n.parent && object_name_is(at,"_root_") &&
                n.vtable==(uintptr_t)GetModuleHandleW(NULL)+WIDGET_VTABLE_RVA;
        if(!n.parent)return FALSE;child=at;at=n.parent;
    }
    return FALSE;
}
/* Read eligibility only. This does not identify onselectionchanged or
 * authorize a setter/selection. Its visible measured dropdown is required
 * before private model names may populate the owned list editor. */
static BOOL mrw_private_dropdown_source(const MrwSource *s) {
    MgrNode path[4]={{0}};uintptr_t focus[2]={0};
    if(!s || !s->loaded || s->layout.shown || !s->root.loaded ||
       !mrc_child(&s->root.body[3],0u,0x630FE00u,3u,TRUE,&path[0]) ||
       !mrc_child(&path[0],1u,0x6315CE8u,1u,TRUE,&path[1]) ||
       !mrc_child(&path[1],0u,TESTER_ROW_VTABLE_RVA,2u,TRUE,&path[2]) ||
       !mrc_child(&path[2],0u,0x656ECF8u,2u,TRUE,&path[3]))return FALSE;
    for(unsigned i=0;i<4u;++i)
        if((path[i].flags&0x1Au) || !mgr_membership(i?&path[i-1u]:&s->root.body[3],path[i].widget) ||
           tnc_current(mgr_canvas_read,NULL,s->root.view.context,path[i].widget,1,&path[i].canvas)!=TNC_OK)return FALSE;
    focus[0]=focus[1]=path[3].widget;
    return mrw_rules_target_path(s,path[3].widget) && mp_surface_ready_extra(&s->map,MP_BACK,focus);
}
/* Caller owns fresh mrw_read proofs before/after and a private HWND read.
 * The known EditBox getter chooses3C8/520 through composition byte54B;
 * the model draft is independently C8 (SaveNow/HasName exact-EXE contract).
 * No hidden editor/name value can be obtained through this entry point. */
static BOOL mrw_private_values_sample(const ActivationRequest *r,const MrwSource *s,
                                      MrwPrivateValues *out,BOOL editor,DWORD committed) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));
    if(!r || !s || !s->loaded || GetCurrentThreadId()!=r->thread ||
       !ca_commit_ready(r,committed) || !mrp_model_shape(&s->model) ||
       s->presets.count<0 || (unsigned)s->presets.count>MRC_PRESET_LIMIT)return FALSE;
    if(editor) {
        unsigned char composing=0;uintptr_t widget=s->layout.node[MRW_EDITOR].widget;
        if(!s->layout.shown || (s->layout.node[MRW_EDITOR].flags&0x1Au) ||
           !mrw_surface(s,s->layout.node[MRW_CLOSE_BUTTON].widget) ||
           !read_exact(widget+0x54Bu,&composing,1) || composing>1u ||
           !mrw_private_utf8(widget+(composing?0x520u:0x3C8u),out->edit) ||
           !mrw_private_utf8(s->root.view.controller+0xC8u,out->draft) ||
           wcscmp(out->edit,out->draft))goto refused;
    } else if(!mrw_private_dropdown_source(s))goto refused;
    out->count=(unsigned)s->presets.count;out->selected=s->model.selected;
    for(unsigned i=0;i<out->count;++i)
        if(!ld_pointer(s->preset[i]) || !mrw_private_utf8(s->preset[i]+8u,out->name[i]) || !out->name[i][0])goto refused;
    return TRUE;
refused:SecureZeroMemory(out,sizeof(*out));return FALSE;
}
static INT_PTR CALLBACK mrw_editor_proc(HWND dialog,UINT message,WPARAM wp,LPARAM lp) {
    MrwEditor *e=(MrwEditor *)GetWindowLongPtrW(dialog,DWLP_USER);
    if(message==WM_INITDIALOG) {
        e=(MrwEditor *)lp;SetWindowLongPtrW(dialog,DWLP_USER,(LONG_PTR)e);HWND control=GetDlgItem(dialog,101);
        if(e->list) {
            for(unsigned i=0;i<e->values->count;++i)
                if(SendMessageW(control,LB_ADDSTRING,0,(LPARAM)e->values->name[i])<0){EndDialog(dialog,IDCANCEL);return TRUE;}
            SendMessageW(control,LB_SETCURSEL,e->choice,0);
        } else {
            SendMessageW(control,EM_SETLIMITTEXT,MRW_NAME_LIMIT,0);SetWindowTextW(control,e->value);
            SendMessageW(control,EM_SETSEL,0,-1);
        }
        SetFocus(control);return FALSE;
    }
    if(message==WM_COMMAND && e) {
        if(e->list && LOWORD(wp)==101u && HIWORD(wp)==LBN_SELCHANGE){e->armed=FALSE;return TRUE;}
        if(LOWORD(wp)==IDOK) {
            if(e->list) {
                LRESULT selected=SendDlgItemMessageW(dialog,101,LB_GETCURSEL,0,0);
                if(selected<0 || (unsigned)selected>=e->values->count)return TRUE;
                if(!e->armed || e->armed_choice!=(int)selected || (LONG)(GetTickCount()-e->deadline)>=0) {
                    e->armed=FALSE;
                    if(e->speech && ca_say(e->speech,L"Zastosować wybrany zestaw zasad? Zmieni wartości reguł i trybu Ironman. Drugi Enter w ciągu 15 sekund potwierdza. Escape anuluje.")) {
                        e->armed=TRUE;e->armed_choice=(int)selected;e->deadline=GetTickCount()+15000u;
                    }
                    return TRUE;
                }
                e->choice=(int)selected;
            } else {
                int length=GetWindowTextLengthW(GetDlgItem(dialog,101));
                if(length<0 || length>(int)MRW_NAME_LIMIT ||
                   GetDlgItemTextW(dialog,101,e->value,MRW_NAME_LIMIT+1u)!=(UINT)length)return TRUE;
            }
            e->valid=TRUE;e->committed=GetTickCount();EndDialog(dialog,IDOK);return TRUE;
        }
        if(LOWORD(wp)==IDCANCEL){EndDialog(dialog,IDCANCEL);return TRUE;}
    }
    if(message==WM_CLOSE){EndDialog(dialog,IDCANCEL);return TRUE;}return FALSE;
}
static BOOL mrw_editor_template(CreateDialogTemplate *t,BOOL list) {
    const WCHAR *title=list?L"Wybierz zestaw zasad":L"Nazwa zestawu zasad";
    ZeroMemory(t,sizeof(*t));t->valid=TRUE;
    ca_dword(t,WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_SETFONT|DS_CENTER);ca_dword(t,0);
    ca_word(t,4);ca_word(t,0);ca_word(t,0);ca_word(t,280);ca_word(t,list?205:90);ca_word(t,0);ca_word(t,0);
    ca_string(t,title);ca_word(t,10);ca_string(t,L"MS Shell Dlg");
    ca_dialog_item(t,0,8,8,264,18,100,0x82,title);
    ca_dialog_item(t,WS_TABSTOP|WS_BORDER|(list?LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL:ES_AUTOHSCROLL),
                   8,28,264,list?135:18,101,list?0x83:0x81,L"");
    ca_dialog_item(t,WS_TABSTOP|BS_DEFPUSHBUTTON,90,list?176:61,88,20,IDOK,0x80,list?L"&Wybierz":L"&Zapisz pole");
    ca_dialog_item(t,WS_TABSTOP|BS_PUSHBUTTON,184,list?176:61,88,20,IDCANCEL,0x80,L"&Anuluj");return t->valid;
}
static INT_PTR mrw_private_dialog(const ActivationRequest *r,const MrwPrivateValues *values,
                                  BOOL list,Speech *speech,MrwEditor *out) {
    if(!out)return -1;SecureZeroMemory(out,sizeof(*out));
    if(!r || !values || !ca_commit_ready(r,r->sent) || (list && (!values->count || values->count>MRC_PRESET_LIMIT)))return -1;
    CreateDialogTemplate t={0};if(!mrw_editor_template(&t,list))return -1;
    out->values=values;out->speech=speech;out->list=list;
    out->choice=values->selected>=0 && (unsigned)values->selected<values->count?values->selected:0;
    if(!list)wcscpy(out->value,values->edit);
    HMODULE own=NULL;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                      (LPCWSTR)(uintptr_t)&mrw_editor_proc,&own);
    INT_PTR result=DialogBoxIndirectParamW(own,(DLGTEMPLATE *)t.data,r->window,mrw_editor_proc,(LPARAM)out);
    SecureZeroMemory(&t,sizeof(t));if(result!=IDOK || !out->valid)SecureZeroMemory(out,sizeof(*out));return result;
}
#endif
