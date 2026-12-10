/* Actual flat/cache/UI with the explicit pure graph/name/select services
 * already used by the legacy tree UI fixture. Native actor guards are
 * independently exercised by map_country_flat/catalogue_selftest.
 */
#define main mpc_legacy_tree_ui_main
#include "map_country_ui_selftest.c"
#undef main
#undef mpc_ui_open
static void flat_ui_open_fixture(MpCountryUi *ui,MapDocument *doc,Speech *speech,unsigned total) {
    mpc_ui_clear(ui);reset();count=total;fixture_prepared_names=FALSE;
    ZeroMemory(doc,sizeof(*doc));doc->identity=9;doc->layout.proof.model=77;
    doc->vars.array=777;doc->vars.generation=2;doc->vars.selected=TRUE;
    CHECK(mpc_ui_open(ui,doc,speech) && ui->open && !ui->tree_mode && ui->flat && !ui->tree);
    CHECK(ui->source==ui->flat->source && ui->loaded==total && !posted && !geographies && !group_posts);
    CHECK(!ui->caption && !ui->rows && !ui->building && !ui->naming);
}
static void flat_ui_post(MpCountryUi *ui,const MapDocument *doc,Speech *speech) {
    CHECK(mpc_ui_step(ui,NULL,doc,speech) && ui->naming && !ui->pending);
    CHECK(mpc_ui_step(ui,NULL,doc,speech) && ui->naming && ui->pending && ui->flat->pending);
    CHECK(mpc_batch.mode==MPC_READ_FLAT);
}
static void flat_ui_complete(MpCountryUi *ui,const MapDocument *doc,int code) {
    int result=code;mpc_ui_result(ui,doc,&result);CHECK(!result && !ui->pending);
}
static void flat_ui_ready(MpCountryUi *ui,MapDocument *doc,Speech *speech,unsigned total) {
    flat_ui_open_fixture(ui,doc,speech,total);flat_ui_post(ui,doc,speech);
    flat_ui_complete(ui,doc,ACT_MAP_READ);
    CHECK(mpc_ui_step(ui,NULL,doc,speech) && !ui->naming && ui->announced && !ui->flat_intent);
}
static void flat_ui_navigation(void) {
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};
    flat_ui_ready(&ui,&doc,&speech,36);
    CHECK(ui.flat_position==0 && posted==1 && country_posts==1 && !group_posts && !geographies);
    CHECK(wcsstr(spoken,L"Lista krajów") && wcsstr(spoken,L"Kraj 0") && wcsstr(spoken,L"36"));
    unsigned before=posted;
    for(unsigned i=1;i<8;++i) {
        input=NAV_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==i && !ui.naming);
    }
    CHECK(posted==before && !select_requests && !geographies);
    input=NAV_LAST;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.naming && ui.flat_target==35 && ui.flat_position==7);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.pending && mpc_batch.first==32 && mpc_batch.count==4);
    flat_ui_complete(&ui,&doc,ACT_MAP_READ);CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==35 && !ui.naming);
    CHECK(wcsstr(spoken,L"Kraj 35") && !wcsstr(spoken,L"Góra i Dół") && !select_requests && posted==before+1);
    input=NAV_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==35 && posted==before+1);
    input=NAV_PREVIOUS;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==34 && posted==before+1);
    input=NAV_FIRST;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==0 && posted==before+1);
    input=NAV_AREA_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.exit_action==NAV_AREA_NEXT && ui.open && !input);
    mpc_ui_exit_clear(&ui);input=NAV_BACK;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.open && ui.exit_action==NAV_BACK && !select_requests);
    mpc_ui_clear(&ui);
}
static void flat_ui_yield_and_cancel(void) {
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};
    flat_ui_ready(&ui,&doc,&speech,36);completion_limit=4;
    input=NAV_LAST;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.naming);
    /* Use index31: its containing block16..31 needs four partial callbacks.
     * The original target/position/deadline never advances to another block. */
    ui.flat_target=31;DWORD deadline=ui.flat_deadline;
    for(unsigned part=0;part<4;++part) {
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.pending && mpc_batch.first==16+part*4 &&
            mpc_batch.count==16-part*4 && ui.flat_position==0 && ui.flat_deadline==deadline);
        if(part==0) {input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !input && !select_requests);}
        flat_ui_complete(&ui,&doc,ACT_MAP_READ);
    }
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==31 && !ui.naming && !ui.flat_intent);
    CHECK(posted==5 && !select_requests && !ui.flat->name[32].ready);
    unsigned posts_before=posted;
    for(unsigned i=0;i<4;++i)CHECK(mpc_ui_step(&ui,NULL,&doc,&speech));
    CHECK(posted==posts_before);mpc_ui_clear(&ui);
    for(unsigned kind=0;kind<9;++kind) {
        flat_ui_open_fixture(&ui,&doc,&speech,36);flat_ui_post(&ui,&doc,&speech);
        if(kind<2) {
            ULONG_PTR serial=ui.serial;DWORD deadline=ui.flat_deadline;unsigned target=ui.flat_target;
            input=kind?NAV_BACK:NAV_AREA_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech));
            CHECK(ui.pending && ui.naming && ui.flat_intent && ui.open && !ui.cancelled_naming && !ui.exit_action && !input);
            CHECK(ui.serial==serial && ui.flat_deadline==deadline && ui.flat_target==target && wcsstr(spoken,L"Lista krajów jest zajęta"));
            flat_ui_complete(&ui,&doc,ACT_MAP_READ);
            CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.naming && ui.flat->name[0].ready && !ui.exit_action);
            CHECK(posted==1 && !select_requests);mpc_ui_clear(&ui);continue;
        }
        if(kind==2)mpc_ui_suspend(&ui);
        if(kind==3)fixture_ticks=ui.flat_deadline;
        if(kind==4)++pause_generation;
        if(kind==5)++mpc_batch.serial;
        if(kind==6)focused=FALSE;
        if(kind==8)navigation_paused=1; /* Independent of generation. */
        flat_ui_complete(&ui,&doc,kind==7?ACT_STATE_REJECTED:ACT_MAP_READ);
        CHECK(!ui.flat->pending && !ui.flat->name[0].ready && !select_requests && posted==1);
        if(kind>=3)CHECK(!ui.naming && ui.name_error);
        mpc_ui_clear(&ui);
    }
}
static void flat_ui_selection_and_modes(void) {
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};
    flat_ui_ready(&ui,&doc,&speech,20);
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.pending && ui.selecting && select_requests==1 && select_index==0);
    CHECK(!mpc_ui_toggle_presentation(&ui) && !mpc_ui_open(&ui,&doc,&speech));
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !input && select_requests==1);
    mpc_select_job.dispatched=mpc_select_job.confirmed=TRUE;
    flat_ui_complete(&ui,&doc,ACT_MAP_SELECTED);CHECK(ui.selection_result==ACT_MAP_SELECTED && !ui.selecting);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.selection_result && wcsstr(spoken,L"Wybrano kraj") && select_requests==1);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && select_requests==1);
    unsigned before=posted;CHECK(mpc_ui_toggle_presentation(&ui) && ui.tree_mode && !ui.flat && !ui.source && !ui.open);
    CHECK(posted==before && select_requests==1);
    CHECK(mpc_ui_open(&ui,&doc,&speech) && ui.tree_mode && !ui.flat && ui.building && ui.source && ui.caption && ui.rows);
    CHECK(posted==before && select_requests==1 && geographies==0); /* Geography reader counted separately by legacy fixture. */
    CHECK(mpc_ui_toggle_presentation(&ui) && !ui.tree_mode && !ui.source && !ui.tree);
    CHECK(mpc_ui_open(&ui,&doc,&speech) && ui.flat && !ui.tree && !ui.flat->name[0].ready && !ui.building);
    mpc_ui_clear(&ui);
    flat_ui_ready(&ui,&doc,&speech,20);member_ok=FALSE;input=NAV_NEXT;
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.failed && ui.flat_position==0 && !select_requests);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && wcsstr(spoken,L"Nie potwierdzono"));
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !select_requests);
    input=NAV_AREA_PREV;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.exit_action==NAV_AREA_PREV && ui.open);
    mpc_ui_clear(&ui);
    flat_ui_open_fixture(&ui,&doc,&speech,0);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.announced && wcsstr(spoken,L"pusta") && !posted);
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !select_requests && !posted);
    mpc_ui_clear(&ui);
}
static void flat_ui_sort_handoff(void) {
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};unsigned position=99u;uint32_t reference=UINT32_MAX;
    flat_ui_ready(&ui,&doc,&speech,4u);unsigned before=posted;
    CHECK(mpc_ui_sort_origin(&ui,&doc,&position,&reference) && !position && !reference);
    input=NAV_LEFT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.sort_requested && !ui.flat_position && posted==before && !select_requests);
    ui.sort_requested=FALSE;input=NAV_RIGHT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.sort_requested && !select_requests);
    member_ok=FALSE;CHECK(!mpc_ui_sort_origin(&ui,&doc,&position,&reference));member_ok=TRUE;
    ui.pending=TRUE;CHECK(!mpc_ui_sort_origin(&ui,&doc,&position,&reference));ui.pending=FALSE;
    ui.validating=TRUE;CHECK(!mpc_ui_sort_origin(&ui,&doc,&position,&reference));ui.validating=FALSE;
    mpc_ui_sort_invalidate(&ui);CHECK(ui.failed && !ui.sort_requested && !ui.announced && ui.source && ui.flat);
    for(unsigned i=0;i<4u;++i)CHECK(!ui.flat->name[i].ready && !ui.flat->name[i].text[0]);
    ui.sort_requested=FALSE;input=NAV_RIGHT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !ui.sort_requested && posted==before);
    mpc_ui_clear(&ui);
    flat_ui_open_fixture(&ui,&doc,&speech,0u);CHECK(mpc_ui_step(&ui,NULL,&doc,&speech));
    CHECK(mpc_ui_sort_origin(&ui,&doc,&position,&reference) && !position && reference==UINT32_MAX);
    input=NAV_RIGHT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.sort_requested && !posted && !select_requests);
    mpc_ui_clear(&ui);
}
static void flat_ui_native_list_exit(void) {
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};
    const int exits[3]={NAV_AREA_NEXT,NAV_AREA_PREV,NAV_BACK};
    for(unsigned phase=0;phase<3u;++phase)for(unsigned key=0;key<3u;++key) {
        if(phase<2u) {
            flat_ui_open_fixture(&ui,&doc,&speech,20u);
            if(phase==1u)CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.naming && !ui.pending);
        } else {
            flat_ui_ready(&ui,&doc,&speech,20u);input=NAV_ACTIVATE;
            CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.selecting && ui.pending);
            mpc_select_job.dispatched=mpc_select_job.confirmed=TRUE;flat_ui_complete(&ui,&doc,ACT_MAP_SELECTED);
        }
        MpCountryFlat *flat=ui.flat;MpCountrySource *source=ui.source;unsigned position=ui.flat_position;
        unsigned original_posts=posted,original_selects=select_requests;BOOL announced=ui.announced;
        int selection_result=ui.selection_result;ULONG_PTR serial=ui.serial;
        last_input_tick=9876u;pause_generation=9;input=exits[key];
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.exit_action==exits[key] && !input && ui.open);
        CHECK(ui.exit_tick==9876u && ui.exit_generation==9 && ui.announced==announced && !ui.naming && !ui.flat_intent);
        CHECK(ui.flat==flat && ui.source==source && ui.flat_position==position && ui.serial==serial && ui.selection_result==selection_result);
        CHECK(posted==original_posts && select_requests==original_selects && !wcsstr(spoken,L"Powrót do przycisków mapy"));
        fixture_ticks+=900u;last_input_tick=fixture_ticks;input=NAV_LAST;
        CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && !input && ui.exit_action==exits[key] && ui.exit_tick==9876u && ui.flat_position==position);
        CHECK(posted==original_posts && select_requests==original_selects && ui.open);
        mpc_ui_exit_clear(&ui);CHECK(!ui.exit_action && !ui.exit_tick && !ui.exit_generation && ui.open && ui.source==source);
    }
    mpc_ui_clear(&ui);
}
static void flat_ui_closed_source(void) {
    MpCountryUi ui={0},next={0};MapDocument doc={0};Speech speech={0};
    for(unsigned fail=0;fail<2u;++fail) {
        flat_ui_ready(&ui,&doc,&speech,4u);
        ui.flat_position=ui.flat_target=2u;ui.selection_result=ACT_MAP_SELECTED;
        ui.tree_mode=TRUE; /* Presentation preference survives the replacement. */
        MpCountryFlat *old_flat=ui.flat;MpCountrySource *old_source=ui.source;
        unsigned before=posted,selections=select_requests;
        doc.loaded=doc.list_known=doc.vars.known=TRUE;
        doc.list_visible=doc.vars.selected=FALSE;++doc.identity;
        CHECK(!mp_country_source_header_current(&doc,old_source));
        source_ok=!fail;
        CHECK(mpc_ui_exit_source_prepare(&next,&doc)==!fail);
        CHECK(ui.open && ui.flat==old_flat && ui.source==old_source && ui.selection_result==ACT_MAP_SELECTED);
        if(!fail) {
            CHECK(next.flat && next.source && next.source!=old_source && next.flat!=old_flat);
            CHECK(next.source->loaded && next.source->identity==doc.identity && next.loaded==4u && !next.open);
            for(unsigned i=0;i<4u;++i)CHECK(!next.flat->name[i].ready && !next.flat->name[i].text[0]);
        } else CHECK(!next.flat && !next.source && !next.loaded);
        mpc_ui_exit_source_commit(&ui,&next);
        CHECK(!ui.open && !ui.selection_result && !ui.pending && !ui.naming && !ui.filter && !ui.tree);
        CHECK(ui.tree_mode && ui.flat_position==2u && ui.flat_target==2u && !next.flat && !next.source);
        if(!fail)CHECK(ui.source && ui.source->loaded && ui.source->identity==doc.identity);
        else CHECK(!ui.source && !ui.flat && !ui.loaded);
        CHECK(posted==before && select_requests==selections);
        mpc_ui_clear(&ui);source_ok=TRUE;
    }
    doc.list_visible=TRUE;
    CHECK(!mpc_ui_exit_source_prepare(&next,&doc) && !next.flat && !next.source);
    doc.list_visible=FALSE;doc.vars.selected=TRUE;
    CHECK(!mpc_ui_exit_source_prepare(&next,&doc) && !next.flat && !next.source);
}
#ifndef MPCF_UI_FIXTURE_NO_MAIN
int main(void) {
    checks=0;flat_ui_navigation();flat_ui_yield_and_cancel();flat_ui_selection_and_modes();flat_ui_sort_handoff();flat_ui_native_list_exit();flat_ui_closed_source();
    printf("map_country_flat_ui_selftest: %u/%u PASS; no EU5/native getters or events\n",checks,checks);return 0;
}
#endif
