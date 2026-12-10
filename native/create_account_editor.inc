/* A standard accessible Win32 editor, owned by the game HWND and created
 * on its thread inside this DLL. ES_PASSWORD delegates protected echo to
 * NVDA's native edit support. No helper, OS input injection or clipboard read. */
typedef struct CreateEditor {
    const CreateModel *model; unsigned kind; WCHAR value[256];
    int choice; DWORD committed; BOOL valid;
} CreateEditor;
typedef struct CreateDialogTemplate { WORD data[2048]; unsigned used; BOOL valid; } CreateDialogTemplate;
static void ca_dword(CreateDialogTemplate *t,DWORD value) {
    if(t->used+2>2048) { t->valid=FALSE; return; }
    memcpy(t->data+t->used,&value,4); t->used+=2;
}
static void ca_word(CreateDialogTemplate *t,WORD value) {
    if(t->used>=2048) { t->valid=FALSE; return; } t->data[t->used++]=value;
}
static void ca_string(CreateDialogTemplate *t,const WCHAR *value) {
    do { ca_word(t,*value); } while(*value++);
}
static void ca_dialog_item(CreateDialogTemplate *t,DWORD style,short x,short y,short w,short h,WORD id,WORD klass,const WCHAR *caption) {
    if(t->used&1) ca_word(t,0);
    ca_dword(t,style|WS_CHILD|WS_VISIBLE); ca_dword(t,0);
    ca_word(t,(WORD)x); ca_word(t,(WORD)y); ca_word(t,(WORD)w); ca_word(t,(WORD)h); ca_word(t,id);
    ca_word(t,0xFFFF); ca_word(t,klass); ca_string(t,caption); ca_word(t,0);
}
static BOOL ca_dialog_template(CreateDialogTemplate *t,unsigned kind) {
    BOOL field=kind<CA_YEAR;
    const WCHAR *title=kind==CA_EMAIL?L"Adres e-mail":kind==CA_PASSWORD?L"Hasło":kind==CA_YEAR?L"Rok urodzenia":
        kind==CA_MONTH?L"Miesiąc urodzenia":kind==CA_DAY?L"Dzień urodzenia":L"Państwo";
    ZeroMemory(t,sizeof(*t)); t->valid=TRUE;
    ca_dword(t,WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_SETFONT|DS_CENTER);
    ca_dword(t,0); ca_word(t,4); ca_word(t,0); ca_word(t,0); ca_word(t,260); ca_word(t,field?90:205);
    ca_word(t,0); ca_word(t,0); ca_string(t,title); ca_word(t,10); ca_string(t,L"MS Shell Dlg");
    ca_dialog_item(t,0,8,8,244,18,100,0x82,title);
    ca_dialog_item(t,WS_TABSTOP|WS_BORDER|(field?ES_AUTOHSCROLL|(kind==CA_PASSWORD?ES_PASSWORD:0):LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL),
        8,28,244,field?18:135,101,field?0x81:0x83,L"");
    ca_dialog_item(t,WS_TABSTOP|BS_DEFPUSHBUTTON,90,field?61:176,78,20,IDOK,0x80,L"&Zapisz");
    ca_dialog_item(t,WS_TABSTOP|BS_PUSHBUTTON,174,field?61:176,78,20,IDCANCEL,0x80,L"&Anuluj");
    return t->valid;
}
static INT_PTR CALLBACK ca_editor_proc(HWND dialog,UINT message,WPARAM wp,LPARAM lp) {
    CreateEditor *e=(CreateEditor *)GetWindowLongPtrW(dialog,DWLP_USER);
    if(message==WM_INITDIALOG) {
        e=(CreateEditor *)lp; SetWindowLongPtrW(dialog,DWLP_USER,(LONG_PTR)e);
        HWND control=GetDlgItem(dialog,101);
        if(e->kind<CA_YEAR) {
            SendMessageW(control,EM_SETLIMITTEXT,255,0); SetWindowTextW(control,e->value);
            SendMessageW(control,EM_SETSEL,0,-1);
        } else {
            unsigned kind=e->kind-CA_YEAR;
            for(int i=0;i<e->model->count[kind];++i) {
                WCHAR label[256];
                if(!ca_choice(e->model,kind,i,label) || SendMessageW(control,LB_ADDSTRING,0,(LPARAM)label)<0) { EndDialog(dialog,IDCANCEL); return TRUE; }
            }
            SendMessageW(control,LB_SETCURSEL,e->model->selected[kind],0);
        }
        SetFocus(control); return FALSE;
    }
    if(message==WM_COMMAND && e && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL)) {
        if(LOWORD(wp)==IDOK) {
            if(e->kind<CA_YEAR) {
                int length=GetWindowTextLengthW(GetDlgItem(dialog,101));
                if(length<0 || length>255 || GetDlgItemTextW(dialog,101,e->value,256)!=(UINT)length) return TRUE;
            } else {
                LRESULT index=SendDlgItemMessageW(dialog,101,LB_GETCURSEL,0,0);
                unsigned kind=e->kind-CA_YEAR;
                if(index<0 || index>=e->model->count[kind]) return TRUE; e->choice=(int)index;
            }
            e->committed=GetTickCount(); e->valid=TRUE;
        }
        /* Empty the private edit before destruction; also clear our own
         * buffers when the caller returns. Win32/NVDA handle password echo. */
        if(e->kind==CA_PASSWORD) SetDlgItemTextW(dialog,101,L"");
        EndDialog(dialog,LOWORD(wp)); return TRUE;
    }
    if(message==WM_CLOSE) {
        if(e && e->kind==CA_PASSWORD) SetDlgItemTextW(dialog,101,L"");
        EndDialog(dialog,IDCANCEL); return TRUE;
    }
    return FALSE;
}
