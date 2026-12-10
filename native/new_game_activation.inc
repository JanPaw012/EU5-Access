/* All four welcome actions use the existing complete button event on HWND.
 * Never call prepared wrappers as native methods or synthesize input. */
static const WCHAR *ng_action_labels[4]={L"Wybierz dowolny kraj",L"Graj rekomendowanym krajem",L"Pomijanie powitania",L"Zamknij"};
static BOOL ng_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    NewGameLayout layout;NewGameModel model;
    unsigned kind=r->new_game_kind;
    if(!r->menu_action || !r->new_game_action || kind>NG_CLOSE || wcscmp(r->label,ng_action_labels[kind]) ||
       ((kind==NG_ANY || kind==NG_RECOMMENDED) && !r->confirmed) ||
       (kind==NG_ANY && !ng_frontend_identity()) ||
       !ng_snapshot(&r->menu,r->new_game_window,&layout,&model) || model.address!=r->new_game_model ||
       layout.panel!=r->new_game_panel || model.skip_setting!=r->new_game_setting || model.skip!=r->new_game_skip ||
       layout.button[kind]!=r->tester.ok_button || !ng_button_binding(&layout,&model,kind) ||
       !native_surface(&r->menu,layout.window,layout.button[kind],layout.window,context,root,special) ||
       *context!=layout.context || *root!=layout.root || !credits_other_contexts(&r->menu,*context)) return FALSE;
    *button=layout.button[kind];return TRUE;
}
static BOOL request_ng_action(HMODULE self,const Menu *menu,const NewGameDocument *doc,unsigned kind,BOOL confirmed,DWORD tick) {
    ActivationRequest r={0};
    if(!doc || !doc->loaded || kind>NG_CLOSE || ((kind==NG_ANY || kind==NG_RECOMMENDED) && !confirmed) ||
       !ng_document_current(menu,doc) || !ng_button_binding(&doc->layout,&doc->model,kind) ||
       (kind==NG_ANY && !ng_frontend_identity())) return FALSE;
    r.menu_action=TRUE;r.new_game_action=TRUE;r.confirmed=confirmed;r.new_game_kind=kind;r.entry_id=92u+kind;
    r.menu=*menu;r.found=menu->found;r.tester.ok_button=doc->layout.button[kind];
    r.new_game_window=doc->layout.window;r.new_game_panel=doc->layout.panel;r.new_game_model=doc->model.address;
    r.new_game_setting=doc->model.skip_setting;r.new_game_skip=doc->model.skip;wcscpy(r.label,ng_action_labels[kind]);
    return post_activation(self,&r,tick);
}
