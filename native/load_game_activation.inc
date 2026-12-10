/* Back uses the existing HWND transport and complete native button event.
 * Prepared wrapper ABI is never called as a native this-only method. */
static BOOL ld_menu_state(const ActivationRequest *request,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    LoadGameLayout layout;LoadGameModel model;
    if(!request->load_game_action || !request->menu_action || wcscmp(request->label,L"Wstecz") ||
       !ld_snapshot(&request->menu,request->load_view,&layout,&model) || model.address!=request->load_model ||
       model.list!=request->load_list || layout.inner!=request->load_inner || layout.back!=request->tester.ok_button ||
       !ld_back_binding(&layout,&model) ||
       !native_surface(&request->menu,layout.view,layout.back,layout.inner,context,root,special) ||
       *context!=layout.context || *root!=layout.root || !credits_other_contexts(&request->menu,*context)) return FALSE;
    *button=layout.back;return TRUE;
}
static BOOL request_ld_back(HMODULE self,const Menu *menu,const LoadGameLayout *layout,const LoadGameModel *model,DWORD tick) {
    ActivationRequest request={0};
    if(!layout || !model || !ld_back_binding(layout,model)) return FALSE;
    request.menu_action=TRUE;request.load_game_action=TRUE;request.entry_id=91;
    request.menu=*menu;request.found=menu->found;request.tester.ok_button=layout->back;
    request.load_view=layout->view;request.load_inner=layout->inner;
    request.load_model=model->address;request.load_list=model->list;wcscpy(request.label,L"Wstecz");
    return post_activation(self,&request,tick);
}
