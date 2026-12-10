/* Actual preset source, title/name parsers, local navigation and own RPM/RDS.
 * Only the inherited fixture's documented outer services are substituted.
 * Synthetic catalog names stay in private buffers; diagnostics print no value.
 * No EU5, native action, editor/draft read, input, persistence or NVDA. */
#define MAP_RULES_PRESET_SOURCE_SELFTEST_FIXTURE_ONLY
#include "map_rules_preset_source_selftest.c"
#undef MAP_RULES_PRESET_SOURCE_SELFTEST_FIXTURE_ONLY
#include "map_rules_panel.inc"
#include "tooltip_document.c" /* Link the actual parser used by mrc_text. */

typedef struct MrwrFixture {
    _Alignas(8) unsigned char title[0x500],editor[0x500],preset[2][0x40];
    uintptr_t catalog[2];
} MrwrFixture;
static MrwrFixture *mrwr;
static unsigned mrwr_title_reads,mrwr_name_reads,mrwr_name_mask,mrwr_private_reads;
static unsigned mrwr_change_after_title;

/* Count the exact read targets, then use the real public TEXT/CUTF8 readers.
 * Neither wrapper supplies a value or approves a source/Map/root/RDS proof. */
static BOOL mrwr_text(uintptr_t widget,WCHAR *out,unsigned capacity) {
    if(widget!=(uintptr_t)mrwr->title){++mrwr_private_reads;return FALSE;}
    ++mrwr_title_reads;BOOL okay=mrc_text(widget,out,capacity);
    if(mrwr_change_after_title && mrwr_title_reads==1u) {
        if(mrwr_change_after_title==1u)mrwf_focused=FALSE;
        if(mrwr_change_after_title==2u)InterlockedExchange(&navigation_paused,1);
    }
    return okay;
}
static BOOL mrwr_name(uintptr_t preset,WCHAR out[256]) {
    unsigned matches=0,index=0;
    for(unsigned i=0;i<2u;++i)if(preset==(uintptr_t)mrwr->preset[i]){++matches;index=i;}
    if(matches!=1u){++mrwr_private_reads;return FALSE;}
    ++mrwr_name_reads;mrwr_name_mask|=1u<<index;return mrc_preset_name(preset,out);
}
#define mrc_text mrwr_text
#define mrc_preset_name mrwr_name
#include "map_rules_preset_read.inc"
#undef mrc_preset_name
#undef mrc_text
#undef CHECK
#define CHECK(x) do{++mrwf_checks;if(!(x)){++mrwf_failures;printf("FAIL line=%u\n",__LINE__);}}while(0)

static void mrwr_counters(void) {
    mrwr_title_reads=mrwr_name_reads=mrwr_name_mask=mrwr_private_reads=0;
    mrwr_change_after_title=0;ngl_private_reads=0;
}
static void mrwr_catalog(unsigned count,int32_t selected) {
    mgr_vector(mrwf->common.controller,0x80u,(uintptr_t)mrwr->catalog,count);
    ngl_word(mrwf->common.controller,0xC0u,(uint32_t)selected);
}
static void mrwr_setup(BOOL separate,MrwSource *source) {
    if(separate)mrwf_separate_layers_setup(source);else mrwf_setup(TRUE);
    ZeroMemory(mrwr,sizeof(*mrwr));
    /* Full TEXT storage replaces the older metadata-only short node. */
    memcpy(mrwr->title,mrwf_node(MRW_TITLE),0x300u);
    mrwf->child[MRW_TITLE_HOLDER][0]=(uintptr_t)mrwr->title;
    fixture_pdx(mrwr->title+0x3C8u,"Zestawy zasad");
    /* Keep the real editor node/path but mark its payload as forbidden.
     * The positive read must not acquire an editor-text dependency. */
    memcpy(mrwr->editor,mrwf_node(MRW_EDITOR),0x300u);
    mrwf->child[MRW_CONTENT][0]=(uintptr_t)mrwr->editor;
    ngl_ptr(mrwf->spare[MRW_EDITOR][0],0xF0u,(uintptr_t)mrwr->editor);
    ngl_private_record=(uintptr_t)mrwr->editor+0x3C8u;
    fixture_pdx(mrwr->editor+0x3C8u,"PRIVATE_DRAFT");
    for(unsigned i=0;i<2u;++i)mrwr->catalog[i]=(uintptr_t)mrwr->preset[i];
    fixture_pdx(mrwr->preset[0]+8u,"Przyklad A");
    fixture_pdx(mrwr->preset[1]+8u,"Przyklad B");
    mrwr_catalog(2u,1);
    CHECK(mrw_read(17u,&mrwf->common.doc,NULL,source));
    CHECK(source->loaded && source->layout.shown && source->presets.count==2 &&
        source->layout.node[MRW_TITLE].widget==(uintptr_t)mrwr->title &&
        source->layout.node[MRW_EDITOR].widget==(uintptr_t)mrwr->editor);
    mrwr_counters();
}
static BOOL mrwr_call(const MrwSource *source,const MrwNavigation *before,int action,
                     MrwSource *out,MrwNavigation *after,MrwReadDisplay *display) {
    MrwNavigation saved=*before;unsigned char controller[0x100];
    memcpy(controller,mrwf->common.controller,sizeof(controller));
    BOOL okay=mrw_navigation_read(17u,source,before,action,out,after,display);
    CHECK(!memcmp(before,&saved,sizeof(saved)));
    CHECK(!memcmp(controller,mrwf->common.controller,sizeof(controller)));
    CHECK(!mrwr_private_reads && !ngl_private_reads && !rds_current);
    SecureZeroMemory(controller,sizeof(controller));return okay;
}
static void mrwr_refused(ULONG_PTR owner,const MrwSource *source,const MrwNavigation *before,
                        MrwSource *out,MrwNavigation *after,MrwReadDisplay *display) {
    memset(out,0xA5,sizeof(*out));memset(after,0xA5,sizeof(*after));memset(display,0xA5,sizeof(*display));
    CHECK(!mrw_navigation_read(owner,source,before,0,out,after,display));
    CHECK(ngl_zero(out,sizeof(*out)) && ngl_zero(after,sizeof(*after)) &&
        ngl_zero(display,sizeof(*display)) && !rds_current);
    CHECK(!mrwr_private_reads && !ngl_private_reads);
}
static void mrwr_positive(MrwSource *source,MrwSource *out) {
    for(unsigned separate=0;separate<2u;++separate) {
        mrwr_setup(separate!=0,source);MrwNavigation before={0},after={0};MrwReadDisplay display={0};
        CHECK(mrwr_call(source,&before,0,out,&after,&display));
        CHECK(display.loaded && !wcscmp(display.title,L"Zestawy zasad") && !display.name[0] &&
            display.count==2u && display.selected==1 && !mrwr_name_reads && mrwr_title_reads==2u);
        CHECK(mrw_source_equal(source,out));
        before=after;mrwr_counters();CHECK(mrwr_call(source,&before,NAV_AREA_NEXT,out,&after,&display));
        CHECK(after.area==MRWN_CATALOG && after.position[MRWN_CATALOG]==0u && display.index==0u &&
            !wcscmp(display.name,L"Przyklad A") && mrwr_name_reads==2u && mrwr_name_mask==1u);
        before=after;mrwr_counters();CHECK(mrwr_call(source,&before,NAV_NEXT,out,&after,&display));
        CHECK(after.position[MRWN_CATALOG]==1u && display.index==1u &&
            !wcscmp(display.name,L"Przyklad B") && mrwr_name_reads==2u && mrwr_name_mask==2u);
        WCHAR speech[768]={0};CHECK(mrwn_format(&after,&display,speech,768u) && wcsstr(speech,L"Wybrany w grze"));
        SecureZeroMemory(speech,sizeof(speech));
        before=after;mrwr_counters();CHECK(mrwr_call(source,&before,NAV_AREA_NEXT,out,&after,&display));
        CHECK(after.area==MRWN_RETURN && after.position[MRWN_CATALOG]==1u && !mrwr_name_reads);
        before=after;mrwr_counters();CHECK(mrwr_call(source,&before,NAV_AREA_PREV,out,&after,&display));
        CHECK(after.area==MRWN_CATALOG && after.position[MRWN_CATALOG]==1u && mrwr_name_mask==2u);
        before=after;CHECK(mrwr_call(source,&before,NAV_FIRST,out,&after,&display));
        CHECK(!after.position[MRWN_CATALOG] && !display.index);
        before=after;CHECK(mrwr_call(source,&before,NAV_PREVIOUS,out,&after,&display));
        CHECK(!after.position[MRWN_CATALOG]);
        before=after;CHECK(mrwr_call(source,&before,NAV_LAST,out,&after,&display));
        CHECK(after.position[MRWN_CATALOG]==1u);
        before=after;CHECK(mrwr_call(source,&before,NAV_NEXT,out,&after,&display));
        CHECK(after.position[MRWN_CATALOG]==1u && !rds_last.reason);
    }
}
static void mrwr_empty_and_names(MrwSource *source,MrwSource *out) {
    MrwNavigation before={.area=MRWN_CATALOG},after={0};MrwReadDisplay display={0};
    mrwr_setup(TRUE,source);mrwr_catalog(0u,-1);before.position[MRWN_CATALOG]=99u;
    CHECK(mrwr_call(source,&before,NAV_LAST,out,&after,&display));
    CHECK(display.loaded && !display.count && !display.index && !display.name[0] &&
        display.selected==-1 && !after.position[MRWN_CATALOG] && !mrwr_name_reads);
    mrwr_setup(TRUE,source);before.position[MRWN_CATALOG]=1u;mrwr_catalog(1u,-1);
    CHECK(mrwr_call(source,&before,0,out,&after,&display));
    CHECK(display.count==1u && !display.index && !after.position[MRWN_CATALOG] && mrwr_name_mask==1u);
    mrwr_setup(TRUE,source);before.position[MRWN_CATALOG]=0u;
    fixture_pdx(mrwr->preset[0]+8u,"\xC5\x81\xC4\x85ka");
    CHECK(mrwr_call(source,&before,0,out,&after,&display));
    CHECK(!wcscmp(display.name,L"\x0141\x0105ka"));
    mrwr_setup(TRUE,source);before.area=MRWN_INFORMATION;
    fixture_pdx(mrwr->preset[0]+8u,"\xC3\x28");fixture_pdx(mrwr->preset[1]+8u,"\xC3\x28");
    CHECK(mrwr_call(source,&before,0,out,&after,&display) && !mrwr_name_reads && !display.name[0]);
    before.area=MRWN_RETURN;mrwr_counters();
    CHECK(mrwr_call(source,&before,0,out,&after,&display) && !mrwr_name_reads);
    before.area=MRWN_CATALOG;mrwr_refused(17u,source,&before,out,&after,&display);
}
static void mrwr_refusals(MrwSource *source,MrwSource *out) {
    for(unsigned mode=0;mode<12u;++mode) {
        mrwr_setup(TRUE,source);MrwNavigation before={.area=MRWN_CATALOG},after={0};MrwReadDisplay display={0};
        if(mode==0u)fixture_pdx(mrwr->title+0x3C8u,"\xC3\x28");
        if(mode==1u)fixture_pdx(mrwr->preset[0]+8u,"");
        if(mode==2u)fixture_pdx(mrwr->preset[0]+8u,"line\nbreak");
        if(mode==3u)mrwr->catalog[0]=mrwr->catalog[1];
        if(mode==4u)ngl_ptr(mrwr->title,0xE0u,(uintptr_t)mrwf->foreign);
        if(mode==5u)ngl_word(mrwr->title,0xD8u,0x4038u);
        if(mode==6u)ngl_ptr(mrwf->common.context,0xD8u,(uintptr_t)mrwf->foreign);
        if(mode==7u)mrwf_focused=FALSE;
        if(mode==8u)InterlockedExchange(&navigation_paused,1);
        if(mode==9u)before.area=MRWN_AREA_COUNT;
        if(mode==10u)ngl_word(mrwf->common.controller,0xC0u,2u);
        if(mode==11u)mrwf_force_capacity=TRUE;
        mrwr_refused(17u,source,&before,out,&after,&display);
    }
    mrwr_setup(TRUE,source);MrwNavigation before={0},after={0};MrwReadDisplay display={0};
    mrwr_refused(16u,source,&before,out,&after,&display);
    mrwr_refused(17u,NULL,&before,out,&after,&display);
    for(unsigned mode=1u;mode<=2u;++mode) {
        mrwr_setup(TRUE,source);mrwr_change_after_title=mode;
        mrwr_refused(17u,source,&before,out,&after,&display);
    }
}
static void mrwr_return_without_text(MrwSource *source,MrwSource *out) {
    mrwr_setup(TRUE,source);MrwNavigation before={.area=MRWN_CATALOG},after={0};MrwReadDisplay display={0};
    fixture_pdx(mrwr->title+0x3C8u,"\xC3\x28");fixture_pdx(mrwr->preset[0]+8u,"\xC3\x28");
    CHECK(mrwr_call(source,&before,NAV_BACK,out,&after,&display));
    CHECK(out->loaded && out->layout.shown && !display.loaded && ngl_zero(&display,sizeof(display)) &&
        !mrwr_title_reads && !mrwr_name_reads);
    before.area=MRWN_RETURN;CHECK(mrwr_call(source,&before,NAV_ACTIVATE,out,&after,&display));
    CHECK(!display.loaded && !mrwr_title_reads && !mrwr_name_reads);
    mrwr_setup(FALSE,source);mrwf_shown(FALSE);before.area=MRWN_CATALOG;mrwr_counters();
    CHECK(mrwr_call(source,&before,0,out,&after,&display));
    CHECK(out->loaded && !out->layout.shown && ngl_zero(&display,sizeof(display)) && !mrwr_title_reads && !mrwr_name_reads);
}
static void mrwr_final_races(MrwSource *source,MrwSource *out) {
    for(unsigned pass=1u;pass<=2u;++pass)for(unsigned mode=0u;mode<4u;++mode) {
        mrwr_setup(TRUE,source);MrwNavigation before={.area=MRWN_CATALOG},after={0};MrwReadDisplay display={0};
        uintptr_t at=0;unsigned char changed[16]={0};SIZE_T size=16u;
        if(mode==0u){at=(uintptr_t)mrwr->title+0x3C8u;fixture_pdx(changed,"Inny naglowek");}
        if(mode==1u){at=(uintptr_t)mrwr->preset[0]+8u;fixture_pdx(changed,"Inna nazwa");}
        if(mode==2u) {
            /* Source captures the complete 16-byte array before display
             * reads its selected 8-byte member. Trigger AFTER that later
             * member read: mutating on the earlier 16-byte read would be
             * caught by sample/final1's overlapping member, not the chosen
             * final pass. Both real dependencies remain in the scope. */
            at=(uintptr_t)mrwr->catalog;size=8u;memcpy(changed,&mrwr->catalog[1],8u);
        }
        if(mode==3u){at=(uintptr_t)mrwf->common.controller+0xC0u;uint32_t selected=0;memcpy(changed,&selected,4u);size=4u;}
        ngl_change(at,at,changed,size,pass);mrwr_refused(17u,source,&before,out,&after,&display);
        CHECK(rds_last.reason==6u && rds_last.pass==pass);ngl_stop_change();
    }
    mrwr_setup(TRUE,source);MrwNavigation before={0},after={0};MrwReadDisplay display={0};
    RdsScope *outer=rds_begin();CHECK(outer!=NULL);
    memset(out,0xA5,sizeof(*out));memset(&after,0xA5,sizeof(after));memset(&display,0xA5,sizeof(display));
    CHECK(!mrw_navigation_read(17u,source,&before,0,out,&after,&display));
    CHECK(ngl_zero(out,sizeof(*out)) && ngl_zero(&after,sizeof(after)) &&
        ngl_zero(&display,sizeof(display)) && rds_current==outer);
    CHECK(!rds_finish(outer,FALSE) && !rds_current);
}
int main(void) {
    mrwf=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mrwf));
    mrwr=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*mrwr));
    MrwSource *source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*source));
    MrwSource *out=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*out));
    if(!mrwf || !mrwr || !source || !out)return 2;
    mrwr_positive(source,out);mrwr_empty_and_names(source,out);mrwr_refusals(source,out);
    mrwr_return_without_text(source,out);mrwr_final_races(source,out);
    CHECK(!rds_current && !mrwr_private_reads && !ngl_private_reads);
    SecureZeroMemory(out,sizeof(*out));HeapFree(GetProcessHeap(),0,out);
    SecureZeroMemory(source,sizeof(*source));HeapFree(GetProcessHeap(),0,source);
    SecureZeroMemory(mrwr,sizeof(*mrwr));HeapFree(GetProcessHeap(),0,mrwr);
    SecureZeroMemory(mrwf,sizeof(*mrwf));HeapFree(GetProcessHeap(),0,mrwf);
    printf("map_rules_preset_read_selftest checks=%u failures=%u; actual source/title/catalog/RPM/RDS; no game/native/editor/draft payload\n",mrwf_checks,mrwf_failures);
    return mrwf_failures?1:0;
}
