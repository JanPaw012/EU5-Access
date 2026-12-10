static BOOL dm_menu_state(const ActivationRequest *r,uintptr_t *button,uintptr_t *context,uintptr_t *root,uintptr_t *special) {
    DlcModsSnapshot s;
    if(r->dlc_mods_kind>=DME_DLC) return dme_menu_state(r,button,context,root,special);
    if(r->dlc_mods_kind) {
        unsigned group=r->dlc_mods_kind-1;DmcDocument *d=(DmcDocument *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(DmcDocument));
        BOOL ok=group<2 && d && dm_snapshot(&r->menu,&d->snapshot) && d->snapshot.open &&
            dmc_sources(&d->snapshot,d) && dmc_category_locate(d,group,r->dlc_mods_header) &&
            dmc_category_state(d,group,&d->expanded[group]) && (d->loaded=TRUE) && d->snapshot.front_model==r->dlc_mods_main &&
            d->snapshot.mods==r->dlc_mods_model && d->snapshot.window==r->dlc_mods_window &&
            d->playset==r->dlc_mods_playset && d->id==r->dlc_mods_id && d->header[group]==r->dlc_mods_header &&
            d->header[group]==r->tester.ok_button && d->expanded[group]==r->dlc_mods_expanded &&
            !wcscmp(r->label,group?L"Mody":L"DLC") && dmc_category_binding(d,group) &&
            native_surface(&r->menu,d->snapshot.window,d->snapshot.button,d->snapshot.window,context,root,special) &&
            credits_other_contexts(&r->menu,*context);
        if(ok)*button=d->header[group];if(d)HeapFree(GetProcessHeap(),0,d);return ok;
    }
    if(!r->dlc_mods_action || !r->menu_action || r->entry_id!=MENU_ENTRY_MODS_ID ||
       wcscmp(r->label,r->dlc_mods_open?L"Zamknij panel Mody i DLC":L"Mody i DLC") ||
       !dm_snapshot(&r->menu,&s) || s.open!=r->dlc_mods_open || s.front_model!=r->dlc_mods_main ||
       s.mods!=r->dlc_mods_model || s.window!=r->dlc_mods_window || s.button!=r->tester.ok_button || !dm_binding(&s) ||
       !native_surface(&r->menu,r->menu.panel,s.button,s.window,context,root,special) ||
       *context!=s.context || *root!=s.root || !credits_other_contexts(&r->menu,*context))return FALSE;
    *button=s.button;return TRUE;
}
static BOOL request_dmc_category(HMODULE self,const Menu *menu,const DmcDocument *d,unsigned group,DWORD tick) {
    ActivationRequest r={0};BOOL expanded=FALSE;
    if(group>1 || !dmc_current(menu,d) || !dmc_category_state(d,group,&expanded) || expanded!=d->expanded[group] ||
       !dmc_category_binding(d,group))return FALSE;
    r.menu_action=TRUE;r.dlc_mods_action=TRUE;r.menu=*menu;r.found=menu->found;r.entry_id=MENU_ENTRY_MODS_ID;
    r.dlc_mods_kind=group+1;r.dlc_mods_header=d->header[group];r.dlc_mods_expanded=expanded;
    r.dlc_mods_main=d->snapshot.front_model;r.dlc_mods_model=d->snapshot.mods;r.dlc_mods_window=d->snapshot.window;
    r.dlc_mods_playset=d->playset;r.dlc_mods_id=d->id;r.tester.ok_button=d->header[group];wcscpy(r.label,group?L"Mody":L"DLC");
    return post_activation(self,&r,tick);
}
static BOOL request_dm_toggle(HMODULE self,const Menu *menu,const DlcModsSnapshot *s,DWORD tick) {
    ActivationRequest r={0};DlcModsSnapshot current;
    if(!s || !dm_snapshot(menu,&current) || memcmp(&current,s,sizeof(current)) || !dm_binding(s))return FALSE;
    r.menu_action=TRUE;r.dlc_mods_action=TRUE;r.entry_id=MENU_ENTRY_MODS_ID;r.menu=*menu;r.found=menu->found;
    r.tester.ok_button=s->button;r.dlc_mods_main=s->front_model;r.dlc_mods_model=s->mods;r.dlc_mods_window=s->window;
    r.dlc_mods_open=s->open;wcscpy(r.label,s->open?L"Zamknij panel Mody i DLC":L"Mody i DLC");
    return post_activation(self,&r,tick);
}
