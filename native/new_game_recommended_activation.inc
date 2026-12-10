static const WCHAR *nr_action_labels[5]={L"Wybór kraju",L"Pomijanie samouczka",L"Wybierz dowolny kraj",L"Graj",L"Wstecz"};
static uintptr_t nr_action_button(const NewGameRecommendedLayout *layout,unsigned kind,unsigned index) {
    if(kind==NR_SELECT) return index<NR_SCENARIO_COUNT?layout->button[index]:0;
    if(index) return 0;
    return kind==NR_SKIP?layout->skip:kind==NR_ANY?layout->any:kind==NR_PLAY?layout->play:kind==NR_BACK?layout->back:0;
}
static BOOL nr_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    NewGameRecommendedLayout layout={0};NewGameRecommendedModel model={0};
    unsigned kind=r->recommended_kind,index=r->recommended_index;
    if(!r->menu_action || !r->recommended_action || kind>NR_BACK || wcscmp(r->label,nr_action_labels[kind]) ||
       ((kind==NR_ANY || kind==NR_PLAY) && (!r->confirmed || !ng_frontend_identity())) ||
       !nr_snapshot(&r->menu,r->recommended_view,&layout,&model) || model.address!=r->recommended_model ||
       model.database!=r->recommended_database || model.skip_setting!=r->recommended_setting || model.skip!=r->recommended_skip ||
       model.selected!=r->recommended_selected ||
       (kind==NR_SELECT?(index>=NR_SCENARIO_COUNT || model.scenario[index].address!=r->recommended_scenario):
           (kind==NR_PLAY?(!model.selected || model.selected!=r->recommended_scenario):r->recommended_scenario!=0)) ||
       nr_action_button(&layout,kind,index)!=r->tester.ok_button || !nr_button_binding(&layout,&model,kind,index) ||
       !native_surface(&r->menu,layout.view,r->tester.ok_button,layout.view,context,root,special) ||
       *context!=layout.context || *root!=layout.root || !credits_other_contexts(&r->menu,*context)) return FALSE;
    *button=r->tester.ok_button;return TRUE;
}
static BOOL request_nr_action(HMODULE self,const Menu *menu,const NewGameRecommendedDocument *doc,unsigned kind,unsigned index,BOOL confirmed,DWORD tick) {
    ActivationRequest r={0};uintptr_t button=0;
    if(!doc || !doc->loaded || kind>NR_BACK || ((kind==NR_ANY || kind==NR_PLAY) && !confirmed) ||
       !(button=nr_action_button(&doc->layout,kind,index)) || !nr_document_current(menu,doc) ||
       !nr_button_binding(&doc->layout,&doc->model,kind,index) ||
       ((kind==NR_ANY || kind==NR_PLAY) && !ng_frontend_identity())) return FALSE;
    r.menu_action=TRUE;r.recommended_action=TRUE;r.confirmed=confirmed;r.recommended_kind=kind;r.recommended_index=index;
    r.entry_id=96u+kind;r.menu=*menu;r.found=menu->found;r.tester.ok_button=button;
    r.recommended_view=doc->layout.view;r.recommended_model=doc->model.address;r.recommended_database=doc->model.database;
    r.recommended_setting=doc->model.skip_setting;r.recommended_skip=doc->model.skip;r.recommended_selected=doc->model.selected;
    r.recommended_scenario=kind==NR_SELECT?doc->model.scenario[index].address:kind==NR_PLAY?doc->model.selected:0;
    wcscpy(r.label,nr_action_labels[kind]);return post_activation(self,&r,tick);
}
