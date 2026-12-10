/* Actual flat UI and local filter model, synthetic pure source/geography/
 * GROUPS/name/select services. No EU5, HWND calls, NVDA or native events. */
#define MPCF_UI_FIXTURE_NO_MAIN 1
#include "map_country_flat_ui_selftest.c"

static void filter_ui_prepare(MpCountryUi *ui,MapDocument *doc) {
    ui->filter=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui->filter));
    CHECK(ui->filter && mpfilter_begin(ui->filter,doc,ui->source));
    unsigned state=MPFILTER_BUSY;
    for(unsigned i=0;i<40u && state==MPFILTER_BUSY;++i) {
        state=mpfilter_prepare_step(ui->filter,doc);
        if(mpfilter_needs_labels(ui->filter)) {
            ULONG_PTR serial=0;
            CHECK(mpfilter_request_labels(ui->filter,NULL,doc,&serial) && serial && mpc_ui_owned(ui));
            CHECK(mpfilter_labels_result(ui->filter,doc,serial,ACT_MAP_READ) && !mpc_ui_owned(ui));
        }
    }
    CHECK(state==MPFILTER_READY && ui->filter->loaded && !select_requests);
}
static unsigned filter_ui_group(const MpCountryUi *ui,uintptr_t subcontinent) {
    for(unsigned i=1;i<ui->filter->group_count;++i)
        if(ui->filter->group[i].kind==MPFILTER_SUBCONTINENT &&
           ui->filter->group[i].subcontinent==subcontinent)return i;
    CHECK(FALSE);return UINT32_MAX;
}
static void filter_ui_apply(MpCountryUi *ui,MapDocument *doc,unsigned group) {
    unsigned focus=ui->flat_position;
    CHECK(mpfilter_apply(ui->filter,doc,ui->source,group,&focus));
    CHECK(mpc_ui_filter_apply_focus(ui,doc,focus));
}
static void filter_ui_sparse_native_indices(void) {
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};
    flat_ui_ready(&ui,&doc,&speech,20u);
    CHECK(!ui.filter && !geography_reads && !geographies && !group_posts);
    fixture_interleaved_geography=TRUE;filter_ui_prepare(&ui,&doc);
    CHECK(group_posts==1u && country_posts==1u && !select_requests);
    unsigned sub=filter_ui_group(&ui,12u),before=posted;
    filter_ui_apply(&ui,&doc,sub);
    CHECK(ui.flat_position==1u && mpc_ui_flat_count(&ui)==10u && posted==before && !select_requests);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.announced && wcsstr(spoken,L"Kraj 1") && wcsstr(spoken,L"1 z 10"));
    input=NAV_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==3u && wcsstr(spoken,L"2 z 10"));
    input=NAV_LAST;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.naming && ui.flat_target==19u && ui.flat_position==3u);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.pending && mpc_batch.mode==MPC_READ_FLAT &&
          mpc_batch.first==16u && mpc_batch.count==4u);
    flat_ui_complete(&ui,&doc,ACT_MAP_READ);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==19u && wcsstr(spoken,L"Kraj 19") && wcsstr(spoken,L"10 z 10"));
    input=NAV_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==19u);
    input=NAV_FIRST;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==1u);
    unsigned position=0;uint32_t reference=0;
    CHECK(mpc_ui_sort_origin(&ui,&doc,&position,&reference) && position==1u && reference==1u);
    input=NAV_ACTIVATE;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.selecting && select_requests==1u && select_index==1u);
    mpc_select_job.dispatched=mpc_select_job.confirmed=TRUE;
    flat_ui_complete(&ui,&doc,ACT_MAP_SELECTED);CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && wcsstr(spoken,L"Wybrano kraj"));
    before=geographies;unsigned before_reads=geography_reads;
    filter_ui_apply(&ui,&doc,0u);
    CHECK(ui.flat_position==1u && mpc_ui_flat_count(&ui)==20u && geographies==before && geography_reads==before_reads);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && wcsstr(spoken,L"Wszystkie kraje"));
    input=NAV_NEXT;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.flat_position==2u && select_requests==1u);
    CHECK(geographies==before && geography_reads==before_reads);
    mpc_ui_clear(&ui);CHECK(!ui.filter && !ui.flat && !ui.source);
}
static void filter_ui_rejected_target_and_owned_clear(void) {
    MpCountryUi ui={0};MapDocument doc={0};Speech speech={0};
    flat_ui_ready(&ui,&doc,&speech,20u);fixture_interleaved_geography=TRUE;
    filter_ui_prepare(&ui,&doc);filter_ui_apply(&ui,&doc,filter_ui_group(&ui,12u));
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech));
    input=NAV_LAST;CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.naming);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.pending);
    geo_ok=FALSE;flat_ui_complete(&ui,&doc,ACT_MAP_READ);
    CHECK(!ui.flat->name[19].ready && ui.name_error && !ui.naming && !select_requests);
    geo_ok=TRUE;ui.name_error=FALSE;
    CHECK(mpc_ui_open(&ui,&doc,&speech) && !ui.filter && ui.flat_filter_reset);
    flat_ui_post(&ui,&doc,&speech);flat_ui_complete(&ui,&doc,ACT_MAP_READ);
    CHECK(mpc_ui_step(&ui,NULL,&doc,&speech) && ui.announced && !ui.flat_filter_reset &&
          wcsstr(spoken,L"Usunięto poprzedni filtr geograficzny") && wcsstr(spoken,L"Wszystkie kraje"));
    mpc_ui_clear(&ui);
    flat_ui_ready(&ui,&doc,&speech,4u);fixture_interleaved_geography=TRUE;
    ui.filter=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*ui.filter));
    CHECK(ui.filter && mpfilter_begin(ui.filter,&doc,ui.source));
    CHECK(mpfilter_prepare_step(ui.filter,&doc)==MPFILTER_BUSY && mpfilter_needs_labels(ui.filter));
    ULONG_PTR serial=0;CHECK(mpfilter_request_labels(ui.filter,NULL,&doc,&serial) && mpc_ui_owned(&ui));
    MpCountryFilter *saved=ui.filter;MpCountryFlat *saved_flat=ui.flat;
    mpc_ui_clear(&ui);CHECK(ui.filter==saved && ui.flat==saved_flat && mpc_ui_owned(&ui));
    CHECK(!mpc_ui_toggle_presentation(&ui) && !mpc_ui_open(&ui,&doc,&speech));
    CHECK(!mpfilter_labels_result(ui.filter,NULL,serial,ACT_MAP_READ) && !mpc_ui_owned(&ui));
    mpc_ui_clear(&ui);CHECK(!ui.filter && !ui.flat && !ui.source);
}
int main(void) {
    checks=0;filter_ui_sparse_native_indices();filter_ui_rejected_target_and_owned_clear();
    printf("map_country_filter_ui_selftest: %u checks PASS; synthetic services only\n",checks);return 0;
}
