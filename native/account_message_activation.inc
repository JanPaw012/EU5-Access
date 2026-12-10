/* Uses the existing guarded native primary button dispatcher on HWND.
 * No profile, login or logout operation is issued by this request. */
static BOOL am_request(HMODULE self,const Menu *menu,const AccountMessageLayout *layout,DWORD key_tick) {
    ActivationRequest request={0}; AccountMessageLayout fresh;
    if(!layout || !am_snapshot(menu,layout->window,&fresh) || memcmp(&fresh,layout,sizeof(fresh))) return FALSE;
    request.am_action=TRUE; request.menu_action=TRUE; request.menu=*menu; request.found=menu->found;
    request.am_window=layout->window; request.am_model=layout->model; request.tester.ok_button=layout->ok;
    request.entry_id=64; wcscpy(request.label,L"Ponów: zamknij komunikat konta");
    return post_activation(self,&request,key_tick);
}
