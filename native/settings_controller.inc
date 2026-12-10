/* Three presentation areas of the measured settings window. Navigation
 * never mutates the game. Native actions belong to request_st_action on the
 * HWND thread; acknowledgements require fresh model/getter/GUI evidence. */
#ifndef EU5ACCESS_SETTINGS_CONTROLLER
#define EU5ACCESS_SETTINGS_CONTROLLER
enum { ST_WAIT_NONE,ST_WAIT_ITEM,ST_WAIT_TAB,ST_WAIT_RESTORE,ST_WAIT_CLOSE };
typedef struct SettingsUi {
    SettingsDocument *document; /* More than 2 MiB: never put it on a thread's stack. */
    uintptr_t window,last_page;
    unsigned area,pending_area,pending_index,awaiting;
    int selection[ST_AREA_COUNT],pending_action;
    BOOL announced,notice,pending;
    DWORD deadline;
    LONG generation;
    SettingsModel issued_model;
    SettingsItem issued_item;
    uintptr_t issued_page;
    /* A failed loader clears its document. Retain only the last accepted
     * physical identity, so a later recreation cannot inherit input undo. */
    SettingsLayout accepted_layout;
    SettingsModel accepted_model;
    BOOL accepted_graph;
} SettingsUi;

static void si_clear(SettingsUi *);
static void si_invalidate(SettingsUi *);
static void si_cancel_confirmation(void);
static BOOL si_kind_supported(unsigned);
static BOOL si_settings_action(SettingsUi *,HMODULE,const Menu *,Speech *,unsigned,unsigned,int,const SettingsItem *,LONG);
static BOOL si_restore_footer_format(const SettingsDocument *,unsigned,WCHAR *,unsigned);

static void st_clear(SettingsUi *ui) {
    if(!ui) return;
    si_clear(ui);
    if(ui->document) {
        SecureZeroMemory(ui->document,sizeof(*ui->document));
        HeapFree(GetProcessHeap(),0,ui->document);
    }
    AcquireSRWLockExclusive(&st_stamp_lock);SecureZeroMemory(&st_value_stamp,sizeof(st_value_stamp));ReleaseSRWLockExclusive(&st_stamp_lock);
    SecureZeroMemory(ui,sizeof(*ui));
}
/* Losing focus, pausing or changing an outer context invalidates only the
 * presentation. A queued HWND result or bounded wait must still be consumed. */
static void st_invalidate(SettingsUi *ui) {
    if(!ui) return;
    si_invalidate(ui);
    ui->announced=FALSE; ui->notice=FALSE;
}
static BOOL st_same_graph(const SettingsModel *a,const SettingsModel *b) {
    if(a->address!=b->address || a->window!=b->window || a->data!=b->data || a->record!=b->record ||
       a->records!=b->records || a->pages!=b->pages || a->page_count!=b->page_count || a->page_count>ST_PAGE_LIMIT) return FALSE;
    for(unsigned i=0;i<a->page_count;++i) {
        const SettingsPage *x=&a->page[i],*y=&b->page[i];
        if(x->address!=y->address || x->groups!=y->groups || x->group_count!=y->group_count ||
           x->id_hash!=y->id_hash || x->id_valid!=y->id_valid) return FALSE;
    }
    return TRUE;
}
static BOOL st_graph_identity_replaced(const SettingsUi *ui,const SettingsLayout *layout,const SettingsModel *model) {
    return ui && ui->accepted_graph && layout && model &&
        (ui->accepted_layout.window!=layout->window || ui->accepted_layout.context!=layout->context ||
         ui->accepted_layout.root!=layout->root || !st_same_graph(&ui->accepted_model,model));
}
static BOOL st_graph_replaced(const SettingsUi *ui,const SettingsDocument *doc) {
    return doc && doc->loaded && st_graph_identity_replaced(ui,&doc->layout,&doc->model);
}
/* An unconfirmed outer context discards the view, not the remembered graph
 * or actor's undo baseline. Only a verified replacement/closure resets it. */
static void st_forget_view(SettingsUi *ui) {
    SettingsLayout layout=ui->accepted_layout;SettingsModel model=ui->accepted_model;BOOL accepted=ui->accepted_graph;
    st_clear(ui);ui->accepted_layout=layout;ui->accepted_model=model;ui->accepted_graph=accepted;
    SecureZeroMemory(&layout,sizeof(layout));SecureZeroMemory(&model,sizeof(model));
}
static BOOL st_same_item(const SettingsItem *a,const SettingsItem *b) {
    return a->kind==b->kind && a->page==b->page && a->group==b->group &&
        a->entry==b->entry && a->setting==b->setting && a->control==b->control &&
        a->input_action==b->input_action && a->input_slot==b->input_slot;
}
enum { ST_ITEM_ACK_WAIT,ST_ITEM_ACK_GUI,ST_ITEM_ACK_RAW,ST_ITEM_ACK_NATIVE };
/* A caption can lag the verified typed value or round two steps alike.
 * Before the bounded wait expires, prefer the fresh game's formatting.
 * Afterwards a verified scalar is spoken without inventing units/scaling. */
static unsigned st_item_ack_mode(const SettingsUi *ui,const SettingsItem *fresh,BOOL exact,DWORD now) {
    if(!ui || !fresh || !exact || !st_same_item(&ui->issued_item,fresh)) return ST_ITEM_ACK_WAIT;
    if((fresh->kind!=ST_INT && fresh->kind!=ST_FLOAT) || fresh->value.bits==ui->issued_item.value.bits ||
       wcscmp(fresh->display,ui->issued_item.display)) return ST_ITEM_ACK_GUI;
    return (LONG)(now-ui->deadline)>=0?ST_ITEM_ACK_RAW:ST_ITEM_ACK_WAIT;
}
static BOOL st_numeric_fallback_format(const SettingsItem *item,WCHAR *out,unsigned cap) {
    if(!out || !cap) return FALSE;
    *out=0;
    if(!item || (item->kind!=ST_INT && item->kind!=ST_FLOAT) || !st_finite(item->value.value) ||
       !st_finite(item->value.min) || !st_finite(item->value.max) || item->value.min>item->value.max ||
       item->value.value<item->value.min || item->value.value>item->value.max) return FALSE;
    unsigned length=0;while(length<ST_TEXT_LIMIT && item->label[length]) ++length;
    if(!length || length==ST_TEXT_LIMIT) return FALSE;
    int written=swprintf(out,cap,L"Wartość potwierdzona w ustawieniach. %ls. Surowa wartość liczbowa: %.9g. Zakres od %.9g do %.9g.",
        item->label,item->value.value,item->value.min,item->value.max);
    if(written<=0 || (unsigned)written>=cap) { *out=0;return FALSE; }
    return TRUE;
}
static BOOL st_scalar_caption_format(const SettingsItem *item,const WCHAR *display,WCHAR *out,unsigned cap) {
    if(!out || !cap) return FALSE;
    *out=0;
    if(!item || !display || (item->kind!=ST_INT && item->kind!=ST_FLOAT)) return FALSE;
    unsigned label_length=0,display_length=0;
    while(label_length<ST_TEXT_LIMIT && item->label[label_length]) ++label_length;
    while(display_length<ST_TEXT_LIMIT && display[display_length]) ++display_length;
    if(!label_length || label_length==ST_TEXT_LIMIT || !display_length || display_length==ST_TEXT_LIMIT) return FALSE;
    const WCHAR *state=item->enabled?L"":L" Nieaktywne.";
    const WCHAR *event=item->value.event_requirement==2?L" Wymaga ponownego uruchomienia gry.":
        item->value.event_requirement==1?L" Zmiana zostanie zastosowana po zapisaniu.":L" Zmiana stosowana od razu.";
    int written=swprintf(out,cap,L"Wartość potwierdzona w ustawieniach. Suwak. %ls. %ls.%ls%ls",item->label,display,state,event);
    if(written<=0 || (unsigned)written>=cap) { *out=0;return FALSE; }
    return TRUE;
}
static void st_reconcile_positions(SettingsUi *ui) {
    if(ui->area>=ST_AREA_COUNT) ui->area=ST_AREA_TABS;
    for(unsigned area=0;area<ST_AREA_COUNT;++area) {
        unsigned count=st_area_count(ui->document,area);
        if(!count) ui->selection[area]=-1;
        else if(ui->selection[area]<0) ui->selection[area]=0;
        else if((unsigned)ui->selection[area]>=count) ui->selection[area]=(int)count-1;
    }
}
static unsigned st_next_area(unsigned area,int action) {
    if(area>=ST_AREA_COUNT) area=ST_AREA_TABS;
    return (area+(action==NAV_AREA_PREV?ST_AREA_COUNT-1:1))%ST_AREA_COUNT;
}
static BOOL st_expire_wait(SettingsUi *ui,DWORD now) {
    if(!ui->awaiting || (LONG)(now-ui->deadline)<0) return FALSE;
    ui->awaiting=ST_WAIT_NONE;
    SecureZeroMemory(&ui->issued_item,sizeof(ui->issued_item));
    SecureZeroMemory(&ui->issued_model,sizeof(ui->issued_model));
    ui->issued_page=0; return TRUE;
}
static void st_result(SettingsUi *ui,int *result,Speech *speech) {
    if(!ui->pending || !*result) return;
    int code=*result; *result=0; ui->pending=FALSE;
    if(code==ACT_CA_EDITED && ui->pending_area==ST_AREA_OPTIONS) ui->awaiting=ST_WAIT_ITEM;
    else if(code==ACT_MENU_DISPATCHED) {
        ui->awaiting=ui->pending_area==ST_AREA_TABS?ST_WAIT_TAB:
            ui->pending_area==ST_AREA_FOOTER?(ui->pending_index==ST_RESTORE?ST_WAIT_RESTORE:ST_WAIT_CLOSE):ST_WAIT_ITEM;
    } else {
        ui->awaiting=ST_WAIT_NONE;
        SecureZeroMemory(&ui->issued_item,sizeof(ui->issued_item));
        SecureZeroMemory(&ui->issued_model,sizeof(ui->issued_model));
        ui->issued_page=0;
        ui->announced=ca_say(speech,code==ACT_CA_CANCELLED?L"Edycja ustawienia anulowana. Nie zapisano wyboru.":
            code==ACT_EXPIRED?L"Nie wykonano akcji ustawień. Zmienił się fokus lub stan kontrolki.":
            code==ACT_OCCLUDED?L"Kontrolka ustawień jest zasłonięta.":code==ACT_DISABLED?L"Kontrolka ustawień jest nieaktywna.":
            code==ACT_FAULT?L"Błąd wywołania. Aktywacja wyłączona do następnego startu gry.":L"Nie potwierdzono wykonania akcji ustawień.");
    }
    if(ui->awaiting) ui->deadline=GetTickCount()+3000;
}
/* Content formats revalidate the selected item or tab/footer. Even the
 * empty-area announcement must still belong to this same fresh model. */
static BOOL st_say_position(SettingsUi *ui,Speech *speech,unsigned area,int index,BOOL announce_area,
                            const WCHAR *prefix,int edge) {
    SettingsDocument *doc=ui->document; SettingsModel current={0};
    WCHAR item[MAX_TESTER_SPEECH]={0},text[MAX_TESTER_SPEECH]={0}; BOOL sent=FALSE;
    if(!doc || !doc->loaded || area>=ST_AREA_COUNT || !st_model_current(doc,&current) ||
       !st_same_graph(&doc->model,&current) || current.selected!=doc->model.selected) goto done;
    unsigned count=st_area_count(doc,area);
    if(count) {
        if(index<0 || (unsigned)index>=count) goto done;
        if(area==ST_AREA_FOOTER && (int)index==st_footer_undo_index(doc)) {
            if(!si_restore_footer_format(doc,(unsigned)index,item,MAX_TESTER_SPEECH)) goto done;
        } else if(!st_format(doc,area,(unsigned)index,item,MAX_TESTER_SPEECH)) goto done;
    } else wcscpy(item,L"Brak elementów w tym obszarze.");
    const WCHAR *area_name=area==ST_AREA_TABS?L"Zakładki. ":area==ST_AREA_OPTIONS?L"Opcje bieżącej zakładki. ":L"Przyciski okna. ";
    const WCHAR *boundary=edge<0?L"Początek obszaru. ":edge>0?L"Koniec obszaru. ":L"";
    int written=swprintf(text,MAX_TESTER_SPEECH,L"%ls%ls%ls%ls",prefix?prefix:L"",announce_area?area_name:L"",boundary,item);
    if(written>0 && (unsigned)written<MAX_TESTER_SPEECH) sent=ca_say(speech,text);
done:
    SecureZeroMemory(&current,sizeof(current)); SecureZeroMemory(item,sizeof(item));
    SecureZeroMemory(text,sizeof(text)); return sent;
}
static BOOL st_say_item_outcome(SettingsUi *ui,Speech *speech,unsigned index,DWORD now) {
    SettingsDocument *doc=ui->document;SettingsItem fresh={0},repeat={0};SettingsModel model={0};
    WCHAR text[MAX_TESTER_SPEECH]={0},display[ST_TEXT_LIMIT]={0},repeat_display[ST_TEXT_LIMIT]={0};BOOL sent=FALSE;
    if(!doc || !st_item_current(doc,index,&fresh) || !st_same_item(&ui->issued_item,&fresh)) goto done;
    unsigned mode=(fresh.kind==ST_INT || fresh.kind==ST_FLOAT) && st_value_display(doc,&fresh,display,ST_TEXT_LIMIT)?
        ST_ITEM_ACK_NATIVE:st_item_ack_mode(ui,&fresh,st_value_confirmed(doc,&fresh),now);
    if(mode==ST_ITEM_ACK_NATIVE) {
        if(!st_scalar_caption_format(&fresh,display,text,MAX_TESTER_SPEECH)) goto done;
    } else if(mode==ST_ITEM_ACK_GUI) {
        const WCHAR *prefix=L"Wartość potwierdzona w ustawieniach. ";size_t length=wcslen(prefix);
        if(!st_format(doc,ST_AREA_OPTIONS,index,text+(unsigned)length,MAX_TESTER_SPEECH-(unsigned)length)) goto done;
        memcpy(text,prefix,length*sizeof(WCHAR));
    } else if(mode==ST_ITEM_ACK_RAW) {
        if(!st_numeric_fallback_format(&fresh,text,MAX_TESTER_SPEECH)) goto done;
    } else goto done;
    if(!st_item_current(doc,index,&repeat) || !st_same_item(&fresh,&repeat) || repeat.value.bits!=fresh.value.bits ||
       repeat.value.min!=fresh.value.min || repeat.value.max!=fresh.value.max ||
       wcscmp(fresh.label,repeat.label) || (mode==ST_ITEM_ACK_GUI && wcscmp(fresh.display,repeat.display)) ||
       (mode==ST_ITEM_ACK_NATIVE && (!st_value_display(doc,&repeat,repeat_display,ST_TEXT_LIMIT) || wcscmp(display,repeat_display))) ||
       !st_value_confirmed(doc,&repeat) ||
       !st_model_current(doc,&model) || !st_same_graph(&ui->issued_model,&model) || model.selected!=doc->model.selected ||
       !own_window_foreground() || ui->generation!=InterlockedCompareExchange(&pause_generation,0,0) ||
       InterlockedCompareExchange(&navigation_paused,0,0)) goto done;
    sent=ca_say(speech,text);
done:
    SecureZeroMemory(&fresh,sizeof(fresh));SecureZeroMemory(&repeat,sizeof(repeat));SecureZeroMemory(&model,sizeof(model));
    SecureZeroMemory(text,sizeof(text));SecureZeroMemory(display,sizeof(display));SecureZeroMemory(repeat_display,sizeof(repeat_display));return sent;
}
static BOOL st_known_visible(const Menu *menu,uintptr_t window) {
    uint32_t flags;
    /* This only claims an unavailable view. It cannot authorize an action. */
    return menu && menu->found.settings_windows==1 && menu->found.settings.address==window && window &&
        ach_vt(window,WINDOW_VTABLE_RVA) && object_name_is(window,"jomini_settings_window") &&
        read_exact(window+0xD8,&flags,4) && !(flags&8u);
}
static int st_find_issued_item(const SettingsUi *ui) {
    const SettingsDocument *doc=ui->document;
    if(!doc || doc->model.selected!=ui->issued_page) return -1;
    int found=-1;
    for(unsigned i=0;i<doc->count;++i) if(st_same_item(&doc->item[i],&ui->issued_item)) {
        if(found>=0) return -1;
        found=(int)i;
    }
    return found;
}
static BOOL st_item_action(unsigned kind,int action) {
    if(action==NAV_TOGGLE) return kind==ST_BOOL;
    if(action==NAV_LEFT || action==NAV_RIGHT) return kind==ST_INT || kind==ST_FLOAT;
    return action==NAV_ACTIVATE && (kind==ST_BOOL || kind==ST_INT || kind==ST_FLOAT || kind==ST_ENUM || kind==ST_STRING);
}
static void st_capture_action(SettingsUi *ui,unsigned area,unsigned index,int action,const SettingsItem *item) {
    ui->pending=TRUE; ui->pending_area=area; ui->pending_index=index; ui->pending_action=action;
    ui->issued_model=ui->document->model;
    ui->issued_page=area==ST_AREA_TABS?ui->document->tab[index].page:ui->document->model.selected;
    SecureZeroMemory(&ui->issued_item,sizeof(ui->issued_item));
    if(item) {
        ui->issued_item.kind=item->kind; ui->issued_item.page=item->page; ui->issued_item.group=item->group;
        ui->issued_item.entry=item->entry; ui->issued_item.setting=item->setting; ui->issued_item.value=item->value;
        ui->issued_item.control=item->control;ui->issued_item.title=item->title;ui->issued_item.value_widget=item->value_widget;
        ui->issued_item.input_action=item->input_action;ui->issued_item.input_slot=item->input_slot;
        memcpy(ui->issued_item.display,item->display,sizeof(item->display));
    }
    gate_input(FALSE);
}
static BOOL st_step(SettingsUi *ui,HMODULE self,const Menu *menu,Speech *speech,LONG generation,BOOL *returned_menu) {
    DWORD now=GetTickCount(); uintptr_t window=menu->found.settings.address;
    SettingsModel current={0},prior={0}; SettingsItem fresh={0}; BOOL handled=TRUE,graph_changed=FALSE,lost_wait=FALSE;
    *returned_menu=FALSE;
    if(ui->document && st_document_hidden(menu,ui->document) && lg_menu_return(menu)) {
        if(ui->awaiting==ST_WAIT_CLOSE) {
            *returned_menu=lg_return_say(speech,menu,L"Ustawienia zamknięte przyciskiem Zapisz i zamknij. Powrót do menu.");
            activation_log(L"settings_save_close_menu_recognized",NULL,NULL,1);
        } else if(ui->awaiting) {
            if(!st_expire_wait(ui,now)) { gate_input(FALSE); goto done; }
            *returned_menu=lg_return_say(speech,menu,L"Ustawienia są zamknięte. Nie potwierdzono wyniku wcześniejszej akcji. Powrót do menu.");
        } else *returned_menu=lg_return_say(speech,menu,L"Ustawienia zamknięte. Powrót do menu.");
        gate_input(FALSE);si_session_clear();st_clear(ui);handled=FALSE;goto done;
    }
    if(!st_known_visible(menu,window)) {
        if(!ui->document) { handled=FALSE; goto done; }
        gate_input(FALSE); ui->announced=FALSE;
        if(st_expire_wait(ui,now)) ui->notice=ca_say(speech,L"Nie potwierdzono wyniku ani bieżącego okna ustawień. Akcja nie jest ponawiana automatycznie.");
        if(!ui->awaiting && lg_menu_return(menu)) {
            *returned_menu=lg_return_say(speech,menu,L"Rozpoznano menu. Nie potwierdzono sposobu zamknięcia wcześniejszych ustawień.");
            st_forget_view(ui); handled=FALSE; goto done;
        }
        if(!ui->notice) ui->notice=ca_say(speech,L"Ustawienia są zasłonięte albo nie potwierdzono ich bieżącego okna. Nawigacja wstrzymana.");
        goto done;
    }
    if(!ui->document) {
        ui->document=(SettingsDocument *)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->document));
        if(!ui->document) {
            gate_input(FALSE); if(!ui->notice) ui->notice=ca_say(speech,L"Nie udało się przygotować listy ustawień. Nawigacja wstrzymana.");
            goto done;
        }
    }
    BOOL first=!ui->document->loaded;
    if(!first) prior=ui->document->model;
    BOOL cached=!first && ui->document->layout.window==window && ui->announced && !ui->awaiting && ui->generation==generation &&
        st_model_current(ui->document,&current) && st_same_graph(&prior,&current) && current.selected==prior.selected;
    if(!(first?st_load(menu,ui->document):cached?TRUE:st_update(menu,ui->document)) || !st_document_surface(menu,ui->document)) {
        gate_input(FALSE); ui->announced=FALSE;
        if(st_expire_wait(ui,now)) ui->notice=ca_say(speech,L"Upłynął czas oczekiwania. Nie potwierdzono wyniku ani bieżących kontrolek ustawień.");
        else if(!ui->notice) ui->notice=ca_say(speech,L"Ustawienia. Nie potwierdzono bieżącego modelu i kontrolek. Nawigacja wstrzymana.");
        goto done;
    }
    SettingsDocument *doc=ui->document; ui->notice=FALSE;
    graph_changed=st_graph_replaced(ui,doc);
    if(graph_changed) {
        lost_wait=ui->pending || ui->awaiting!=ST_WAIT_NONE;
        gate_input(FALSE);
        /* Detach the verified fresh heap document before clearing the old
         * presentation. Actor clear first preserves any HWND receive debt
         * and its blocked shield while discarding all old undo baselines. */
        ui->document=NULL;si_session_clear();st_clear(ui);ui->document=doc;
        ui->area=ST_AREA_TABS;ui->selection[ST_AREA_TABS]=(int)doc->model.selected_index;
    }
    ui->window=doc->layout.window;ui->accepted_layout=doc->layout;ui->accepted_model=doc->model;ui->accepted_graph=TRUE;
    if(first) { ui->area=ST_AREA_TABS; ui->selection[ST_AREA_TABS]=(int)doc->model.selected_index; }
    if(ui->last_page!=doc->model.selected) {
        si_cancel_confirmation();
        gate_input(FALSE); ui->selection[ST_AREA_OPTIONS]=0; ui->announced=FALSE;
        ui->last_page=doc->model.selected;
    }
    st_reconcile_positions(ui);
    if(ui->generation!=generation) {si_cancel_confirmation();gate_input(FALSE);ui->announced=FALSE;ui->generation=generation;}
    if(ui->awaiting) {
        gate_input(FALSE);
        BOOL confirmed=FALSE;
        if(st_model_current(doc,&current) && st_same_graph(&ui->issued_model,&current) && current.selected==doc->model.selected) {
            if(ui->awaiting==ST_WAIT_TAB && current.selected==ui->issued_page) {
                int index=-1;
                for(unsigned i=0;i<doc->tab_count;++i) if(doc->tab[i].page==ui->issued_page) index=(int)i;
                if(index>=0) {
                    ui->area=ST_AREA_TABS; ui->selection[ST_AREA_TABS]=index; ui->selection[ST_AREA_OPTIONS]=0;
                    confirmed=st_say_position(ui,speech,ST_AREA_TABS,index,TRUE,L"Zakładka otwarta. ",0);
                }
            } else if(ui->awaiting==ST_WAIT_ITEM) {
                int index=st_find_issued_item(ui);
                if(index>=0 && st_item_current(doc,(unsigned)index,&fresh) && st_same_item(&fresh,&ui->issued_item) &&
                   st_value_confirmed(doc,&fresh)) {
                    ui->area=ST_AREA_OPTIONS; ui->selection[ST_AREA_OPTIONS]=index;
                    confirmed=st_say_item_outcome(ui,speech,(unsigned)index,now);
                }
            } else if(ui->awaiting==ST_WAIT_RESTORE && st_restore_confirmed(doc)) {
                confirmed=st_say_position(ui,speech,ST_AREA_FOOTER,ui->selection[ST_AREA_FOOTER],TRUE,L"Ustawienia odrzucone. Odczyt potwierdził ich cofnięcie. Przypisania i nazwę pliku cofa osobny przycisk Cofnij przypisania i nazwę pliku. Wcześniej zapisane pliki pozostają na dysku. ",0);
            }
        }
        if(confirmed) {
            ui->awaiting=ST_WAIT_NONE; ui->announced=TRUE;
            SecureZeroMemory(&ui->issued_item,sizeof(ui->issued_item)); SecureZeroMemory(&ui->issued_model,sizeof(ui->issued_model)); ui->issued_page=0;
        } else if(st_expire_wait(ui,now)) {
            ui->announced=ca_say(speech,L"Wywołano akcję ustawień, lecz nie potwierdzono oczekiwanego wyniku. Nie ponawiam jej automatycznie.");
        }
        goto done;
    }
    if(!ui->announced) {
        gate_input(FALSE);
        ui->announced=st_say_position(ui,speech,ui->area,ui->selection[ui->area],TRUE,
            graph_changed?(lost_wait?L"Zmienił się model ustawień. Poprzednia akcja nie została potwierdzona. Zakładki i pozycje ustalono ponownie. ":
                L"Zmienił się model ustawień. Zakładki i pozycje ustalono ponownie. "):
                L"Ustawienia. Tab i Shift Tab zmieniają trzy obszary. Góra i Dół wybierają pozycje, Home i End przechodzą do krańców bieżącego obszaru. Enter aktywuje lub edytuje. ",0);
    } else {
        int action=take_input();
        if(action && action!=NAV_ACTIVATE) si_cancel_confirmation();
        if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV) {
            gate_input(FALSE); unsigned area=st_next_area(ui->area,action);
            if(st_say_position(ui,speech,area,ui->selection[area],TRUE,NULL,0)) ui->area=area;
            else ui->announced=FALSE;
        } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
            unsigned count=st_area_count(doc,ui->area); int old=ui->selection[ui->area];
            int next=move_selection(old,action,count),edge=(next==old && action==NAV_PREVIOUS)?-1:(next==old && action==NAV_NEXT)?1:0;
            if(st_say_position(ui,speech,ui->area,next,FALSE,NULL,edge)) ui->selection[ui->area]=next;
            else ui->announced=FALSE;
        } else if(action==NAV_BACK) {
            ca_say(speech,L"Odrzuć cofa ustawienia. Przypisania i nazwę pliku cofa osobny przycisk Cofnij przypisania i nazwę pliku w obszarze przycisków. Cofnięcie nie zmienia wcześniej zapisanych plików profilu. Zapisz i zamknij zapisuje ustawienia. Tab przechodzi do następnego obszaru.");
        } else if(action==NAV_ACTIVATE || action==NAV_TOGGLE || action==NAV_LEFT || action==NAV_RIGHT) {
            int index=ui->selection[ui->area]; unsigned count=st_area_count(doc,ui->area);
            if(index<0 || (unsigned)index>=count) ca_say(speech,L"Brak elementu do aktywowania w tym obszarze.");
            else if(ui->area!=ST_AREA_OPTIONS && action!=NAV_ACTIVATE) {
                ca_say(speech,L"Spacja przełącza checkbox, a Lewa i Prawa zmieniają suwak w obszarze opcji.");
            } else if(ui->area==ST_AREA_OPTIONS && !st_item_current(doc,(unsigned)index,&fresh)) {
                si_cancel_confirmation();gate_input(FALSE);ui->announced=FALSE;
                ca_say(speech,L"Nie potwierdzono bieżącego ustawienia. Akcja wstrzymana.");
            } else if(ui->area==ST_AREA_FOOTER && st_footer_native_index(doc,(unsigned)index)<0 &&
                      !st_footer_extra_current(doc,(unsigned)index,&fresh)) {
                si_cancel_confirmation();gate_input(FALSE);ui->announced=FALSE;
                ca_say(speech,L"Nie potwierdzono bieżącego przycisku profilu przypisań.");
            } else if((ui->area==ST_AREA_OPTIONS || ui->area==ST_AREA_FOOTER) && si_kind_supported(fresh.kind)) {
                si_settings_action(ui,self,menu,speech,ui->area,(unsigned)index,action,&fresh,generation);
            } else if(ui->area==ST_AREA_OPTIONS && action==NAV_ACTIVATE && (fresh.kind==ST_GROUP || fresh.kind==ST_DESC || fresh.kind==ST_BINDING)) {
                if(!st_say_position(ui,speech,ui->area,index,FALSE,NULL,0)) ui->announced=FALSE;
            } else if(ui->area==ST_AREA_OPTIONS && !st_item_action(fresh.kind,action)) {
                ca_say(speech,L"Ta pozycja nie obsługuje tej akcji. Spacja przełącza checkbox; Lewa i Prawa zmieniają suwak. Enter edytuje obsługiwaną wartość.");
            } else if((ui->area==ST_AREA_OPTIONS && !fresh.enabled) ||
                      (ui->area==ST_AREA_FOOTER && !doc->footer_enabled[index])) {
                ca_say(speech,L"Kontrolka ustawień jest nieaktywna.");
            } else if(!st_model_current(doc,&current) || !st_same_graph(&doc->model,&current) || current.selected!=doc->model.selected) {
                gate_input(FALSE); ui->announced=FALSE; ca_say(speech,L"Zmieniła się strona lub model ustawień. Akcja wstrzymana.");
            } else if(request_st_action(self,menu,doc,ui->area,(unsigned)index,action,last_input_tick)) {
                st_capture_action(ui,ui->area,(unsigned)index,action,ui->area==ST_AREA_OPTIONS?&fresh:NULL);
            } else ca_say(speech,L"Nie wysłano akcji ustawień. Sprawdź fokus i bieżący stan kontrolki.");
        }
    }
    {
        BOOL ready=ui->announced && !ui->pending && !ui->awaiting && own_window_foreground() &&
            generation==InterlockedCompareExchange(&pause_generation,0,0) && !InterlockedCompareExchange(&navigation_paused,0,0) &&
            st_model_current(doc,&current) && st_same_graph(&doc->model,&current) && current.selected==doc->model.selected &&
            st_document_surface(menu,doc);
        gate_input_mode(ready,INPUT_MODE_SETTINGS);
    }
done:
    SecureZeroMemory(&fresh,sizeof(fresh)); SecureZeroMemory(&current,sizeof(current)); SecureZeroMemory(&prior,sizeof(prior)); return handled;
}
#include "settings_input_controller.inc"
#endif
