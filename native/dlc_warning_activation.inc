/* Queue only the measured notification's real primary event on HWND. */
static BOOL request_dw(HMODULE self,const Menu *menu,const DlcWarningLayout *l,unsigned kind,
                       const unsigned char guard[32],DWORD armed,DWORD tick) {
    DlcWarningLayout fresh;ActivationRequest r={0};
    if(!l || (kind!=DW_CANCEL && kind!=DW_ACCEPT) || !dw_snapshot(menu,l->window,&fresh) ||
       memcmp(&fresh,l,sizeof(fresh)))return FALSE;
    if(kind==DW_ACCEPT) {
        unsigned char digest[32];BOOL ok=guard && GetTickCount()-armed<15000u && dw_guard(&fresh,digest) &&
            !memcmp(guard,digest,32);SecureZeroMemory(digest,32);if(!ok)return FALSE;
        r.confirmed=TRUE;r.dlc_warning_armed=armed;memcpy(r.dlc_warning_digest,guard,32);
    }
    r.menu_action=TRUE;r.dlc_warning_action=TRUE;r.menu=*menu;r.found=menu->found;
    r.entry_id=MENU_ENTRY_MODS_ID;r.dlc_warning_window=l->window;r.dlc_warning_model=l->model;
    r.dlc_warning_origin=l->origin;r.dlc_warning_kind=kind;
    r.dlc_mods_main=l->source.front_model;r.dlc_mods_model=l->source.mods;r.dlc_mods_window=l->source.window;
    r.tester.ok_button=kind==DW_ACCEPT?l->ok:l->cancel;wcscpy(r.label,kind==DW_ACCEPT?L"OK ostrzeżenia zestawu":L"Anuluj ostrzeżenie zestawu");
    return post_activation(self,&r,tick);
}
