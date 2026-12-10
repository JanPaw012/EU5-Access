/* The measured OK command marks the document viewed. Hide alone reopens
 * the pending view, and the SDK controller's Logout is not a close action. */
static BOOL legal_request(HMODULE self,const Menu *menu,const LegalLayout *l,DWORD key_tick) {
    ActivationRequest r={0};
    r.legal_action=TRUE; r.menu_action=TRUE;
    r.menu=*menu; r.found=menu->found; r.legal_window=l->window; r.legal_model=l->model;
    r.tester.ok_button=l->ok; r.entry_id=50;
    wcscpy(r.label,L"OK: oznacz dokument jako przeczytany");
    return post_activation(self,&r,key_tick);
}
