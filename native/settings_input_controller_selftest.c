/* Focused presentation/confirmation fixtures. No EU5, native callbacks,
 * profile files, key capture or speech. Root runs one integrated batch. */
#include "eu5access_inprocess.c"
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}} while(0)
int main(void) {
    CHECK(si_popup_count(FALSE)==5 && si_popup_count(TRUE)==6);
    CHECK(si_popup_kind(4,FALSE)==SI_VIEW_CANCEL && si_popup_kind(5,TRUE)==SI_VIEW_CANCEL);
    CHECK(si_popup_position(SI_VIEW_CANCEL,FALSE)==4 && si_popup_position(SI_VIEW_CANCEL,TRUE)==5);
    CHECK(si_popup_position(SI_VIEW_CAPTURE,FALSE)==1 && si_popup_position(SI_VIEW_CAPTURE,TRUE)==2);
    CHECK(si_popup_position(SI_VIEW_WARNING,FALSE)==0);
    CHECK(si_popup_kind(9,FALSE)==SI_VIEW_BODY);
    CHECK(!si_kind_supported(ST_BINDING) && !st_item_action(ST_BINDING,NAV_ACTIVATE));
    /* A fresh native formatter can omit a name for a present union. Capture
     * ACK uses desired.present, never the empty string as proof of absence. */
    StInputNativeStamp unnamed={0};unnamed.desired.present=1;unnamed.desired.type=0;
    CHECK(!wcscmp(st_input_assignment_text(unnamed.desired.present!=0,unnamed.display),L"Przypisanie istnieje, gra nie podała nazwy"));
    unnamed.desired.present=0;
    CHECK(!wcscmp(st_input_assignment_text(unnamed.desired.present!=0,unnamed.display),L"Brak przypisania"));
    wcscpy(unnamed.display,L"ESCAPE");unnamed.desired.present=1;
    CHECK(!wcscmp(st_input_assignment_text(unnamed.desired.present!=0,unnamed.display),L"ESCAPE"));
    SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));CHECK(doc!=NULL);
    StInputConfirmation confirmation={0};SettingsItem item={0};unsigned char digest[32]={0};
    doc->loaded=TRUE;doc->layout.window=100;doc->layout.context=200;doc->layout.root=300;
    doc->model.address=400;doc->model.window=100;doc->model.selected=500;
    /* Restore dispatch belongs to the own actor wait, never to native
     * Restore/SaveClose or a popup. Metadata alone is not combined ACK. */
    SettingsUi undo_ui={0};StInputUi undo_state={0};StInputNativeStamp undo_stamp={0};int undo_result=ACT_MENU_DISPATCHED;
    si_ui.pending=TRUE;si_ui.operation=SI_OP_RESTORE;undo_ui.pending=TRUE;
    si_result(&undo_ui,&undo_result,NULL);
    CHECK(!undo_result && !si_ui.pending && !undo_ui.pending && si_ui.awaiting==SI_WAIT_RESTORE);
    SecureZeroMemory(&si_ui,sizeof(si_ui));
    CHECK(si_kind_supported(ST_INPUT_RESTORE));
    undo_state.awaiting=SI_WAIT_RESTORE;undo_state.operation=SI_OP_RESTORE;undo_state.generation=7;
    undo_state.layout=doc->layout;undo_state.model=doc->model;
    undo_stamp.verified=TRUE;undo_stamp.native_valid=TRUE;undo_stamp.operation=SI_OP_RESTORE;undo_stamp.generation=7;
    undo_stamp.layout=doc->layout;undo_stamp.model=doc->model;
    CHECK(si_restore_stamp_ready(&undo_state,doc,&undo_stamp));
    undo_stamp.native_valid=FALSE;CHECK(!si_restore_stamp_ready(&undo_state,doc,&undo_stamp));undo_stamp.native_valid=TRUE;
    undo_stamp.generation=8;CHECK(!si_restore_stamp_ready(&undo_state,doc,&undo_stamp));undo_stamp.generation=7;
    undo_stamp.operation=SI_OP_PROFILE_DEFAULT;CHECK(!si_restore_stamp_ready(&undo_state,doc,&undo_stamp));undo_stamp.operation=SI_OP_RESTORE;
    undo_stamp.popup=600;CHECK(!si_restore_stamp_ready(&undo_state,doc,&undo_stamp));undo_stamp.popup=0;
    undo_stamp.capturing=TRUE;CHECK(!si_restore_stamp_ready(&undo_state,doc,&undo_stamp));undo_stamp.capturing=FALSE;
    undo_stamp.layout.root=301;CHECK(!si_restore_stamp_ready(&undo_state,doc,&undo_stamp));undo_stamp.layout.root=300;
    undo_stamp.model.selected=501;CHECK(!si_restore_stamp_ready(&undo_state,doc,&undo_stamp));undo_stamp.model.selected=500;
    undo_state.awaiting=SI_WAIT_PROFILE;CHECK(!si_restore_stamp_ready(&undo_state,doc,&undo_stamp));
    /* Loader failure must not erase the remembered physical graph. A tab
     * switch/pause is presentation state; a new window/model/root is not. */
    SettingsUi remembered={0};remembered.accepted_graph=TRUE;
    remembered.accepted_layout=doc->layout;remembered.accepted_model=doc->model;
    CHECK(!st_graph_replaced(&remembered,doc));
    doc->model.selected=501;CHECK(!st_graph_replaced(&remembered,doc));doc->model.selected=500;
    remembered.generation=999;CHECK(!st_graph_replaced(&remembered,doc));
    doc->loaded=FALSE;doc->model.address=401;CHECK(!st_graph_replaced(&remembered,doc));
    doc->loaded=TRUE;CHECK(st_graph_replaced(&remembered,doc));doc->model.address=400;
    doc->layout.window=101;CHECK(st_graph_replaced(&remembered,doc));doc->layout.window=100;
    doc->layout.root=301;CHECK(st_graph_replaced(&remembered,doc));doc->layout.root=300;
    doc->model.records=1;CHECK(st_graph_replaced(&remembered,doc));doc->model.records=0;
    remembered.accepted_graph=FALSE;doc->model.address=401;CHECK(!st_graph_replaced(&remembered,doc));doc->model.address=400;
    item.kind=ST_INPUT_LOAD;item.page=500;item.control=600;
    confirmation.armed=TRUE;confirmation.layout=doc->layout;confirmation.model=doc->model;confirmation.item=item;
    confirmation.area=ST_AREA_FOOTER;confirmation.index=2;confirmation.operation=SI_OP_PROFILE_LOAD;
    confirmation.generation=7;confirmation.deadline=1000;wcscpy(confirmation.filename,L"fixture-profile");
    CHECK(si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,999,L"fixture-profile",digest));
    CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,1000,L"fixture-profile",digest));
    CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,8,999,L"fixture-profile",digest));
    CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_OPTIONS,2,SI_OP_PROFILE_LOAD,7,999,L"fixture-profile",digest));
    CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,3,SI_OP_PROFILE_LOAD,7,999,L"fixture-profile",digest));
    CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_DEFAULT,7,999,L"fixture-profile",digest));
    CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,999,L"changed-profile",digest));
    digest[1]=1;CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,999,L"fixture-profile",digest));digest[1]=0;
    doc->layout.context=201;CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,999,L"fixture-profile",digest));doc->layout.context=200;
    doc->model.selected=501;CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,999,L"fixture-profile",digest));doc->model.selected=500;
    doc->model.pages=99;CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,999,L"fixture-profile",digest));doc->model.pages=0;
    item.control=601;CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,999,L"fixture-profile",digest));item.control=600;
    confirmation.deadline=9;CHECK(si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,UINT32_MAX-5,L"fixture-profile",digest));
    CHECK(!si_confirmation_matches(&confirmation,doc,&item,ST_AREA_FOOTER,2,SI_OP_PROFILE_LOAD,7,9,L"fixture-profile",digest));
    SettingsItem first=item,second=item;first.kind=second.kind=ST_INPUT_SLOT;first.input_action=second.input_action=1000;
    CHECK(st_same_item(&first,&second));second.input_present=TRUE;CHECK(st_same_item(&first,&second));second.input_slot=1;CHECK(!st_same_item(&first,&second));second.input_slot=0;
    second.input_action=1001;CHECK(!st_same_item(&first,&second));second.input_action=1000;second.control=601;CHECK(!st_same_item(&first,&second));
    /* A destructive conflict confirmation expires when either its native
     * candidate, actual warning, target or full input-profile digest changes. */
    StInputPopup popup={0};StInputNativeStamp native={0};
    popup.loaded=TRUE;popup.window=900;popup.button[SI_CONFIRM]=1000;wcscpy(popup.text[2],L"Synthetic conflicting action");
    native.verified=TRUE;native.warning_formatted=TRUE;wcscpy(native.warning,popup.text[2]);
    native.desired.present=1;native.desired.type=0;native.desired.payload[0]=3;
    native.layout=doc->layout;native.model=doc->model;native.popup=900;native.source_action=1000;native.actual_action=1100;native.id=5;
    confirmation.operation=SI_OP_CONFIRM;confirmation.deadline=1000;confirmation.popup=900;confirmation.confirm_button=1000;
    confirmation.desired=native.desired;wcscpy(confirmation.warning,popup.text[2]);
    confirmation.source_action=native.source_action;confirmation.actual_action=native.actual_action;confirmation.id=native.id;
    CHECK(si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));
    native.warning_formatted=FALSE;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));native.warning_formatted=TRUE;
    wcscpy(native.warning,L"Native conflicting action changed");CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));wcscpy(native.warning,popup.text[2]);
    popup.loaded=FALSE;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));popup.loaded=TRUE;
    CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,1000,digest));
    native.desired.payload[0]=4;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));native.desired.payload[0]=3;
    wcscpy(popup.text[2],L"Changed conflicting action");CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));wcscpy(popup.text[2],confirmation.warning);
    popup.button[SI_CONFIRM]=1001;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));popup.button[SI_CONFIRM]=1000;
    popup.window=901;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));popup.window=900;
    digest[3]=1;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));digest[3]=0;
    native.capturing=TRUE;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));native.capturing=FALSE;
    native.id=6;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));native.id=5;
    native.slot=1;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));native.slot=0;
    native.closed=TRUE;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));native.closed=FALSE;
    native.verified=FALSE;CHECK(!si_conflict_confirmation_matches(&confirmation,doc,&popup,&native,7,999,digest));
    SecureZeroMemory(&confirmation,sizeof(confirmation));SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);
    printf("SETTINGS_INPUT_CONTROLLER_SELFTEST checks=%u PASS\n",checks);return 0;
}
