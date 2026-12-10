/* Production map-source adapter/types and real RDS over owned memory.
 * Only pure snapshot/current/surface/layout and foreground boundaries are replaced.
 * The actual TTM_BACK source path, double samples, labels, copy/frozen proof
 * and scope ownership are exercised. No EU5, native getter, event or input.
 * This is not a fixture for the transitive GUI/model readers themselves. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static uintptr_t mutation_at;
static unsigned mutation_read,mutation_on,raw_reads;
static BOOL owner_layout_active;
static uintptr_t owner_forbidden_text,owner_mutation_at,owner_global_at[4];
static unsigned owner_text_reads,owner_mutation_reads,owner_mutation_on;
static SIZE_T owner_mutation_bytes;
static unsigned char owner_mutation_value[16];
static uint32_t owner_global_value[4];
static BOOL boundary_rpm(HANDLE process,LPCVOID at,LPVOID out,SIZE_T bytes,SIZE_T *got) {
    ++raw_reads;
    if(mutation_at==(uintptr_t)at && bytes==sizeof(unsigned) && ++mutation_read==mutation_on)
        ++*(unsigned *)mutation_at;
    if(owner_layout_active) {
        if(owner_mutation_at==(uintptr_t)at && bytes==owner_mutation_bytes &&
           ++owner_mutation_reads==owner_mutation_on)
            memcpy((void *)owner_mutation_at,owner_mutation_value,bytes);
        /* A carrier is not TEXT. Trap an attempted PdxString header read,
         * even when its synthetic storage would otherwise be readable. */
        if(owner_forbidden_text && (uintptr_t)at>=owner_forbidden_text+0x3C8u &&
           (uintptr_t)at-owner_forbidden_text-0x3C8u<16u) {
            ++owner_text_reads;if(got)*got=0;return FALSE;
        }
        /* Only fixed public type-ID globals are substituted. Every path,
         * record, model and member byte below uses actual own-process RPM. */
        for(unsigned i=0;i<4u;++i)if((uintptr_t)at==owner_global_at[i] && bytes==4u) {
            memcpy(out,&owner_global_value[i],4u);if(got)*got=4u;return TRUE;
        }
    }
    return ReadProcessMemory(process,at,out,bytes,got);
}
#define ReadProcessMemory boundary_rpm
#define EU5ACCESS_READONLY_RESEARCH
#include "../native/eu5access_inprocess.c"
#include "../native/map_controller.inc"
#include "../native/tooltip_engine.inc"
#include "../native/tooltip_document.c"
#include "../native/tooltip_controller.inc"
#include "../native/tooltip_child_read_scope.inc"
#undef ReadProcessMemory

typedef struct MapBoundaryFixture {
    MapDocument current,saved;
    MapUi ui;
    unsigned epoch,surface;
    BOOL focused,snapshot_ready,current_ready;
    unsigned snapshots,current_checks,surface_checks;
} MapBoundaryFixture;
static MapBoundaryFixture *fixture;
typedef struct OwnerBoundaryFixture {
    MpCountryPanelLayout layout;
    MpCountryPanelDocument *panel;
    MpCountrySource *countries;
    _Alignas(8) unsigned char root[0x500],widget[11][0x500],spare[11][4][0x300];
    _Alignas(8) unsigned char lobby[0x130],category[0x70],foreign_model[0x70],country[0x200];
    _Alignas(8) unsigned char supply[0x108],record[64],definition[0x60];
    uintptr_t children[11][4],categories[2];
} OwnerBoundaryFixture;
static OwnerBoundaryFixture *owner_fixture;
static BOOL boundary_epoch(void) {
    unsigned value=0;
    return read_exact((uintptr_t)&fixture->epoch,&value,sizeof(value)) && value==7u;
}
static BOOL boundary_snapshot(MapDocument *out) {
    ++fixture->snapshots;
    if(!out || !fixture->snapshot_ready || !boundary_epoch())return FALSE;
    /* Keep all reads below RDS_READ_LIMIT. Every byte in this production
     * MapDocument is an actual dependency, not an untracked fixture memcpy. */
    for(SIZE_T offset=0;offset<sizeof(*out);) {
        SIZE_T bytes=sizeof(*out)-offset;if(bytes>4096u)bytes=4096u;
        if(!read_exact((uintptr_t)&fixture->current+offset,(unsigned char *)out+offset,bytes))return FALSE;
        offset+=bytes;
    }
    return out->loaded;
}
static BOOL boundary_current(const MapDocument *doc) {
    ++fixture->current_checks;
    return fixture->current_ready && doc && doc->loaded && boundary_epoch();
}
static BOOL boundary_surface(const MapDocument *doc,unsigned kind) {
    unsigned value=0;++fixture->surface_checks;
    return doc && doc->loaded && kind==MP_BACK && boundary_epoch() &&
        read_exact((uintptr_t)&fixture->surface,&value,sizeof(value)) && value==1u;
}
static BOOL boundary_foreground(void) {return fixture->focused;}
/* Outer panel discovery is an explicit service boundary just like the Map
 * services above. The Diplomacy proof itself is never supplied by a stub. */
static BOOL boundary_layout(const MapDocument *doc,const MpCountrySource *countries,
                            MpCountryPanelLayout *out) {
    if(!owner_layout_active)return mpp_panel_layout(doc,countries,out);
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    if(!doc || !doc->loaded || !countries || !countries->loaded || !out ||
       !owner_fixture || doc->vars.model!=(uintptr_t)owner_fixture->lobby ||
       memcmp(countries,&owner_fixture->layout.source,sizeof(MpCountrySourceHeader)))return FALSE;
    for(SIZE_T offset=0;offset<sizeof(*out);) {
        SIZE_T bytes=sizeof(*out)-offset;if(bytes>4096u)bytes=4096u;
        if(!read_exact((uintptr_t)&owner_fixture->layout+offset,
            (unsigned char *)out+offset,bytes))return FALSE;
        offset+=bytes;
    }
    return out->loaded;
}
#define mp_snapshot boundary_snapshot
#define mp_document_current boundary_current
#define mp_surface_ready boundary_surface
#define mpp_panel_layout boundary_layout
#define own_window_foreground boundary_foreground
#include "../native/tooltip_map_source.inc"
#include "../native/tooltip_map_source_memo.inc"
#undef own_window_foreground
#undef mpp_panel_layout
#undef mp_surface_ready
#undef mp_document_current
#undef mp_snapshot
#include "../native/tooltip_map_read_boundary.inc"

static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;fprintf(stderr,"FAIL line=%u: %s\n",(unsigned)__LINE__,#x);}}while(0)
static BOOL source_empty(const TteSource *source) {
    TteSource zero={0};return !memcmp(source,&zero,sizeof(zero));
}
static void poison(TteSource *source,WCHAR *label) {
    memset(source,0xA5,sizeof(*source));wcscpy(label,L"old label");
}
static void setup(void) {
    CHECK(!rds_current);
    ZeroMemory(fixture,sizeof(*fixture));mutation_at=0;mutation_read=mutation_on=raw_reads=0;
    owner_layout_active=FALSE;owner_forbidden_text=owner_mutation_at=0;
    owner_text_reads=owner_mutation_reads=owner_mutation_on=0;owner_mutation_bytes=0;
    ZeroMemory(owner_mutation_value,sizeof(owner_mutation_value));
    ZeroMemory(owner_global_at,sizeof(owner_global_at));ZeroMemory(owner_global_value,sizeof(owner_global_value));
    fixture->epoch=7u;fixture->surface=1u;
    fixture->focused=fixture->snapshot_ready=fixture->current_ready=TRUE;
    MapDocument *doc=&fixture->current;
    doc->loaded=TRUE;doc->count=MP_ITEM_COUNT;
    doc->layout.proof.context=(uintptr_t)&fixture->surface;
    doc->layout.proof.owner=(uintptr_t)&fixture->epoch;
    doc->layout.proof.model=(uintptr_t)&fixture->current;
    doc->vars.model=(uintptr_t)&fixture->saved;
    doc->layout.back=(uintptr_t)&fixture->ui;
    fixture->saved=*doc;
    fixture->ui.document=&fixture->saved;
    fixture->ui.workspace.initialized=TRUE;
    fixture->ui.workspace.area=MPW_BUTTONS;
    fixture->ui.workspace.button_position=MPW_BUTTON_BACK;
}
static TteResult snapshot(TteSource *source,WCHAR *label,RdsScope *scope) {
    return ttm_source_snapshot_at_scope(&fixture->ui,19u,source,label,TT_TITLE_CAPACITY,scope);
}
/* A real boundary consumer cannot retain provisional source/text after its
 * own finalization fails. Production's boundary owner owes this same rule. */
static BOOL finish_output(RdsScope *scope,BOOL valid,TteSource *source,WCHAR *label) {
    BOOL ready=rds_finish(scope,valid);
    if(!ready){SecureZeroMemory(source,sizeof(*source));label[0]=0;}
    return ready;
}
static void owned_and_borrowed(void) {
    TteSource expected={0},source={0};WCHAR label[TT_TITLE_CAPACITY]={0};
    setup();CHECK(ttm_source_snapshot(&fixture->ui,19u,&expected,label,TT_TITLE_CAPACITY)==TTE_OK);
    CHECK(!rds_current && rds_last.reason==0u && rds_last.ranges>2u);
    CHECK(expected.source==fixture->saved.layout.back && expected.generation==19u &&
        expected.pin[0]==(TTM_PIN_TAG|TTM_BACK) && !wcscmp(label,L"Wstecz do menu głównego"));
    CHECK(fixture->snapshots==1u && fixture->current_checks==4u && fixture->surface_checks==4u);
    CHECK(ttm_source_current(&fixture->ui,&expected));

    TtmFrozenProof proof={0};CHECK(ttm_snapshot_copy(&fixture->ui,&expected,&proof)==TTE_OK);
    CHECK(proof.loaded && proof.view && proof.view!=&fixture->ui && proof.view->document!=fixture->ui.document);
    CHECK(ttm_frozen_current(&proof,&expected,19u));
    RdsScope *scope=rds_begin();CHECK(scope!=NULL);
    RdsDiagnostic before=rds_last;
    CHECK(snapshot(&source,label,scope)==TTE_OK && ttm_source_matches(&source,&expected));
    unsigned initial_reads=raw_reads,initial_ranges=scope->count;
    for(unsigned i=0;i<4u;++i)CHECK(snapshot(&source,label,scope)==TTE_OK);
    CHECK(ttm_frozen_current_at_scope(&proof,&expected,19u,scope));
    CHECK(!ttm_frozen_current_at_scope(&proof,&expected,20u,scope));
    CHECK(raw_reads==initial_reads && scope->count==initial_ranges && rds_current==scope);
    CHECK(!memcmp(&before,&rds_last,sizeof(before))); /* Borrower never finishes. */
    CHECK(finish_output(scope,TRUE,&source,label) && !rds_current &&
        ttm_source_matches(&source,&expected) && label[0]);
    ttm_snapshot_destroy(&proof);CHECK(!proof.loaded && !proof.view);
}
static void foreign_scope_refusals(void) {
    TteSource source={0},expected={0};WCHAR label[TT_TITLE_CAPACITY]={0};
    setup();CHECK(snapshot(&expected,label,NULL)==TTE_OK);
    TtmFrozenProof proof={0};CHECK(ttm_snapshot_copy(&fixture->ui,&expected,&proof)==TTE_OK);
    RdsScope *foreign=calloc(1,sizeof(*foreign));CHECK(foreign!=NULL);if(!foreign)return;
    poison(&source,label);unsigned reads=raw_reads;
    CHECK(snapshot(&source,label,foreign)==TTE_UNCONFIRMED && source_empty(&source) && !label[0]);
    CHECK(!rds_current && raw_reads==reads);
    CHECK(!ttm_frozen_current_at_scope(&proof,&expected,19u,foreign));
    RdsScope *outer=rds_begin();CHECK(outer!=NULL);reads=raw_reads;
    poison(&source,label);CHECK(ttm_source_snapshot(&fixture->ui,19u,&source,label,TT_TITLE_CAPACITY)==TTE_UNCONFIRMED);
    CHECK(source_empty(&source) && !label[0] && rds_current==outer && raw_reads==reads);
    CHECK(!ttm_source_current(&fixture->ui,&expected) && !ttm_frozen_current(&proof,&expected,19u));
    poison(&source,label);CHECK(snapshot(&source,label,foreign)==TTE_UNCONFIRMED);
    CHECK(source_empty(&source) && !label[0] && rds_current==outer && raw_reads==reads);
    CHECK(!ttm_frozen_current_at_scope(&proof,&expected,19u,foreign));
    CHECK(!rds_finish(outer,FALSE) && !rds_current);
    free(foreign);ttm_snapshot_destroy(&proof);
}
static void dependency_final_races(void) {
    for(unsigned borrowed=0;borrowed<2u;++borrowed)for(unsigned pass=1;pass<=2u;++pass) {
        TteSource source={0};WCHAR label[TT_TITLE_CAPACITY]={0};setup();
        mutation_at=(uintptr_t)&fixture->epoch;mutation_on=pass+1u;
        poison(&source,label);
        if(borrowed) {
            RdsScope *scope=rds_begin();CHECK(scope!=NULL);
            CHECK(snapshot(&source,label,scope)==TTE_OK && source.source && label[0] && rds_current==scope);
            CHECK(!finish_output(scope,TRUE,&source,label));
        } else CHECK(snapshot(&source,label,NULL)==TTE_STALE);
        CHECK(!rds_current && rds_last.reason==6u && rds_last.pass==pass);
        CHECK(source_empty(&source) && !label[0]);
    }
}
static void refusals_clear_outputs(void) {
    for(unsigned borrowed=0;borrowed<2u;++borrowed)for(unsigned bad=0;bad<7u;++bad) {
        TteSource source={0};WCHAR label[TT_TITLE_CAPACITY]={0};setup();
        if(bad==0u)fixture->snapshot_ready=FALSE;
        else if(bad==1u)++fixture->current.vars.model; /* Incompatible fresh graph. */
        else if(bad==2u)fixture->current_ready=FALSE;
        else if(bad==3u)fixture->surface=0u;
        else if(bad==4u)fixture->focused=FALSE;
        else if(bad==5u)fixture->ui.pending=TRUE;
        else fixture->ui.workspace.button_position=MPW_BUTTON_RANDOM;
        RdsScope *scope=borrowed?rds_begin():NULL;if(borrowed)CHECK(scope!=NULL);
        poison(&source,label);CHECK(snapshot(&source,label,scope)!=TTE_OK);
        CHECK(source_empty(&source) && !label[0]);
        if(borrowed){CHECK(rds_current==scope);CHECK(!rds_finish(scope,FALSE));}
        CHECK(!rds_current);
    }
    setup();TteSource source={0};WCHAR label[TT_TITLE_CAPACITY]={0};
    poison(&source,label);CHECK(ttm_source_snapshot_at_scope(&fixture->ui,19u,&source,label,2u,NULL)==TTE_LIMIT);
    CHECK(source_empty(&source) && !label[0] && !rds_current);
}
typedef struct MemoBoundaryCase {
    TtmFrozenProof *proof;
    TteSource *source;
    TtmSourceMemo *memo;
    unsigned samples,calls,change,reads;
    uint64_t first_epoch,last_epoch;
    BOOL mixed_sources;
} MemoBoundaryCase;
static int memo_owner,memo_foreign;
static BOOL memo_environment(void *owner) {return owner==&memo_owner && fixture->focused;}
static BOOL memo_setup(TtmFrozenProof *proof,TteSource *source) {
    WCHAR label[TT_TITLE_CAPACITY]={0};setup();
    CHECK(snapshot(source,label,NULL)==TTE_OK);
    CHECK(ttm_snapshot_copy(&fixture->ui,source,proof)==TTE_OK && proof->loaded && proof->view);
    fixture->snapshots=fixture->current_checks=fixture->surface_checks=raw_reads=0;
    mutation_at=0;mutation_read=mutation_on=0;
    return proof->loaded && proof->view;
}
static BOOL memo_empty(const TtmSourceMemo *memo) {
    TtmSourceMemo zero={0};return !memcmp(memo,&zero,sizeof(zero));
}
static BOOL memo_repeated_sample(void *opaque) {
    MemoBoundaryCase *c=opaque;++c->samples;
    RdsScope *scope=tta_map_boundary_token(&memo_owner);uint64_t epoch=0,foreign_epoch=99u;
    CHECK(scope && tta_map_boundary_memo(&memo_owner,scope,&epoch)==c->memo && epoch);
    if(!c->first_epoch)c->first_epoch=epoch;c->last_epoch=epoch;
    CHECK(!tta_map_boundary_token(&memo_foreign) &&
        !tta_map_boundary_memo(&memo_foreign,scope,&foreign_epoch) && !foreign_epoch);
    /* A foreign owner obtains neither the live token nor its memo. It
     * cannot implicitly borrow the surrounding proof through legacy NULL. */
    unsigned snapshots=fixture->snapshots;
    CHECK(!ttm_frozen_current_memo(c->proof,c->source,19u,
        tta_map_boundary_token(&memo_foreign),NULL,0u));
    CHECK(fixture->snapshots==snapshots && !c->memo->poisoned);
    TteSource enriched=*c->source;
    enriched.actual_text=(uintptr_t)c+c->samples;enriched.manager=(uintptr_t)&memo_foreign;
    enriched.evaluated_prefab=(uintptr_t)&memo_owner;enriched.conditions_evaluated=TRUE;
    for(unsigned i=0;i<(c->reads?c->reads:5u);++i) {
        ++c->calls;
        const TteSource *source=c->mixed_sources && !(i&1u)?&enriched:c->source;
        if(!ttm_frozen_current_memo(c->proof,source,19u,scope,c->memo,epoch))return FALSE;
    }
    return TRUE;
}
static void memo_reuses_complete_proof(void) {
    TtmFrozenProof proof={0};TteSource source={0};TtmSourceMemo memo={0};
    if(!memo_setup(&proof,&source))return;
    MemoBoundaryCase c={0};c.proof=&proof;c.source=&source;c.memo=&memo;
    CHECK(tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo));
    CHECK(c.samples==2u && c.calls==10u && c.first_epoch==c.last_epoch &&
        fixture->snapshots==1u && fixture->current_checks==4u && fixture->surface_checks==4u);
    CHECK(memo.ready && !memo.poisoned && memo.view_copy && !rds_current &&
        !tta_map_boundary_token(&memo_owner) && !tta_map_boundary_scope.memo);
    CHECK(rds_last.reason==0u && rds_last.ranges>2u);
    /* The complete provisional result is never reusable after final2, even
     * if a caller erroneously retains the memo instead of clearing it. */
    CHECK(!ttm_frozen_current_memo(&proof,&source,19u,NULL,&memo,c.last_epoch));
    CHECK(memo.poisoned && fixture->snapshots==1u);
    ttm_source_memo_clear(&memo);CHECK(memo_empty(&memo));
    c.samples=c.calls=0;c.first_epoch=c.last_epoch=0;
    CHECK(tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo));
    CHECK(c.calls==10u && fixture->snapshots==2u && fixture->current_checks==8u && fixture->surface_checks==8u);
    ttm_source_memo_clear(&memo);CHECK(memo_empty(&memo));
    /* Different engine body/ancestor fields share this adapter's exact
     * source/context/boundary/generation/pins. Body and actual-link proof
     * remains the engine's separate obligation, not a memo permission. */
    c.samples=c.calls=0;c.first_epoch=c.last_epoch=0;c.mixed_sources=TRUE;
    CHECK(tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo));
    CHECK(c.samples==2u && c.calls==10u && fixture->snapshots==3u &&
        fixture->current_checks==12u && fixture->surface_checks==12u);
    ttm_source_memo_clear(&memo);CHECK(memo_empty(&memo));
    ttm_snapshot_destroy(&proof);
}
static void memo_scope_epoch_and_legacy(void) {
    TtmFrozenProof proof={0};TteSource source={0};TtmSourceMemo memo={0};
    if(!memo_setup(&proof,&source))return;
    /* NULL memo is the existing complete reader, both owned and borrowed.
     * It gets no implicit derived reuse, and never adopts another scope. */
    CHECK(ttm_frozen_current_memo(&proof,&source,19u,NULL,NULL,0u));
    CHECK(ttm_frozen_current_memo(&proof,&source,19u,NULL,NULL,0u));
    CHECK(fixture->snapshots==2u && !rds_current);
    RdsScope *scope=rds_begin();CHECK(scope!=NULL);if(!scope){ttm_snapshot_destroy(&proof);return;}
    CHECK(ttm_frozen_current_memo(&proof,&source,19u,scope,NULL,0u));
    CHECK(ttm_frozen_current_memo(&proof,&source,19u,scope,NULL,0u));
    CHECK(fixture->snapshots==4u && rds_finish(scope,TRUE));
    MemoBoundaryCase c={0};c.proof=&proof;c.source=&source;c.memo=&memo;
    CHECK(tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo));
    uint64_t first_epoch=c.last_epoch;unsigned snapshots=fixture->snapshots;
    c.samples=c.calls=0;c.first_epoch=c.last_epoch=0;
    CHECK(!tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo));
    CHECK(c.samples==1u && c.calls==1u && c.last_epoch!=first_epoch && memo.poisoned &&
        fixture->snapshots==snapshots && !rds_current && !tta_map_boundary_scope.memo);
    ttm_source_memo_clear(&memo);CHECK(memo_empty(&memo));
    /* A non-matching explicit scope cannot acquire or retain a memo proof. */
    RdsScope *foreign=calloc(1,sizeof(*foreign));CHECK(foreign!=NULL);
    if(foreign) {
        CHECK(!ttm_frozen_current_memo(&proof,&source,19u,foreign,&memo,1u) && memo.poisoned);
        CHECK(fixture->snapshots==snapshots && !rds_current);free(foreign);
    }
    ttm_source_memo_clear(&memo);ttm_snapshot_destroy(&proof);
}
static BOOL memo_changed_sample(void *opaque) {
    MemoBoundaryCase *c=opaque;RdsScope *scope=tta_map_boundary_token(&memo_owner);uint64_t epoch=0;
    CHECK(tta_map_boundary_memo(&memo_owner,scope,&epoch)==c->memo && epoch);
    ++c->samples;
    if(!ttm_frozen_current_memo(c->proof,c->source,19u,scope,c->memo,epoch))return FALSE;
    unsigned snapshots=fixture->snapshots;
    TtmFrozenProof alias=*c->proof;const TtmFrozenProof *proof=c->proof;
    TteSource expected=*c->source;uint64_t generation=19u,changed_epoch=epoch;
    MapUi *view=c->proof->view,*other=NULL;MapDocument *document=view->document;
    BOOL loaded=document->loaded;
    RdsScope *foreign=NULL,*token=scope;
    switch(c->change) {
        case 0:++expected.source;break;
        case 1:++expected.context;break;
        case 2:generation=20u;break;
        case 3:proof=&alias;break;
        case 4:
            other=HeapAlloc(GetProcessHeap(),0,sizeof(*other));CHECK(other!=NULL);
            if(!other)return FALSE;*other=*view;c->proof->view=other;break;
        case 5:++c->proof->source.actual_text;break;
        case 6:c->proof->label[0]^=1;break;
        case 7:c->proof->loaded=FALSE;break;
        case 8:view->workspace.area=MPW_TABS;break;
        case 9:view->workspace.button_position=MPW_BUTTON_RANDOM;break;
        case 10:view->pending=TRUE;break;
        case 11:++view->workspace.content_position;break;
        case 12:view->document=&fixture->current;break;
        case 13:fixture->focused=FALSE;break;
        case 14:++changed_epoch;break;
        case 15:
            foreign=calloc(1,sizeof(*foreign));CHECK(foreign!=NULL);
            if(!foreign)return FALSE;token=foreign;break;
        case 16:++expected.generation;break;
        case 17:++c->proof->source.pin[0];break;
        case 18:document->loaded=FALSE;break;
        case 19:++expected.boundary;break;
        case 20:++expected.pin[2];break;
    }
    CHECK(!ttm_frozen_current_memo(proof,&expected,generation,token,c->memo,changed_epoch));
    CHECK(c->memo->poisoned && fixture->snapshots==snapshots);
    /* Restoring the former inputs cannot revive a poisoned boundary or
     * silently start another complete proof under the same admission. */
    c->proof->source=c->memo->frozen_source;c->proof->loaded=TRUE;c->proof->view=view;
    memcpy(c->proof->label,c->memo->label,sizeof(c->proof->label));
    *view=*c->memo->view_copy;document->loaded=loaded;fixture->focused=TRUE;
    if(other){SecureZeroMemory(other,sizeof(*other));HeapFree(GetProcessHeap(),0,other);}
    free(foreign);
    CHECK(!ttm_frozen_current_memo(c->proof,c->source,19u,scope,c->memo,epoch));
    CHECK(fixture->snapshots==snapshots);return FALSE;
}
static void memo_rejects_changed_inputs(void) {
    for(unsigned change=0;change<21u;++change) {
        TtmFrozenProof proof={0};TteSource source={0};TtmSourceMemo memo={0};
        if(!memo_setup(&proof,&source))return;
        MemoBoundaryCase c={0};c.proof=&proof;c.source=&source;c.memo=&memo;c.change=change;
        CHECK(!tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_changed_sample,&c,&memo));
        CHECK(c.samples==1u && memo.poisoned && fixture->snapshots==1u &&
            !rds_current && !tta_map_boundary_scope.memo && !tta_map_boundary_scope.owner);
        ttm_source_memo_clear(&memo);CHECK(memo_empty(&memo));ttm_snapshot_destroy(&proof);
    }
}
static void memo_final_races(void) {
    for(unsigned pass=1u;pass<=2u;++pass) {
        TtmFrozenProof proof={0};TteSource source={0};TtmSourceMemo memo={0};
        if(!memo_setup(&proof,&source))return;
        mutation_at=(uintptr_t)&fixture->epoch;mutation_on=pass+1u;
        MemoBoundaryCase c={0};c.proof=&proof;c.source=&source;c.memo=&memo;
        CHECK(!tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo));
        CHECK(c.samples==2u && c.calls==10u && fixture->snapshots==1u &&
            rds_last.reason==6u && rds_last.pass==pass && !rds_current && !tta_map_boundary_scope.memo);
        ttm_source_memo_clear(&memo);CHECK(memo_empty(&memo));ttm_snapshot_destroy(&proof);
    }
}
static BOOL memo_raise_sample(void *opaque) {
    MemoBoundaryCase *c=opaque;uint64_t epoch=0;
    RdsScope *scope=tta_map_boundary_token(&memo_owner);
    CHECK(tta_map_boundary_memo(&memo_owner,scope,&epoch)==c->memo && epoch);
    CHECK(ttm_frozen_current_memo(c->proof,c->source,19u,scope,c->memo,epoch));
    RaiseException(0xE0420002u,0,0,NULL);return FALSE;
}
static void memo_exception_cleanup(void) {
    TtmFrozenProof proof={0};TteSource source={0};TtmSourceMemo memo={0};
    if(!memo_setup(&proof,&source))return;
    MemoBoundaryCase c={0};c.proof=&proof;c.source=&source;c.memo=&memo;BOOL caught=FALSE;
    __try {
        /* Same two nested owners as production Access: runner retires TLS
         * and RDS first; its caller always releases the owned view copy. */
        __try {(void)tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_raise_sample,&c,&memo);}
        __finally {ttm_source_memo_clear(&memo);}
    } __except(EXCEPTION_EXECUTE_HANDLER) {caught=TRUE;}
    CHECK(caught && fixture->snapshots==1u && memo_empty(&memo) && !rds_current &&
        !tta_map_boundary_scope.memo && !tta_map_boundary_scope.owner && !tta_map_boundary_scope.epoch);
    ttm_snapshot_destroy(&proof);
}
static void owner_pointer(void *storage,unsigned offset,uintptr_t value) {
    memcpy((unsigned char *)storage+offset,&value,8u);
}
static void owner_word(void *storage,unsigned offset,uint32_t value) {
    memcpy((unsigned char *)storage+offset,&value,4u);
}
static void owner_vector(void *storage,unsigned offset,uintptr_t array,unsigned count) {
    owner_pointer(storage,offset,array);owner_word(storage,offset+8u,count);owner_word(storage,offset+12u,count);
}
static void owner_widget(unsigned char *widget,unsigned vt,uintptr_t parent,uintptr_t context,
                         unsigned flags,uintptr_t children,unsigned count) {
    owner_pointer(widget,0u,(uintptr_t)GetModuleHandleW(NULL)+vt);
    owner_pointer(widget,0xE0u,context);owner_pointer(widget,0xF0u,parent);
    owner_vector(widget,0xF8u,children,count);owner_word(widget,0xD8u,flags);
    owner_word(widget,0x110u,0x3F800000u);owner_word(widget,0x114u,0x3F800000u);
}
/* Real category source: page5/G[1]/0/0/1, its supplied scalar model, unique
 * GameLobby member and all reciprocal physical edges. Only outer lobby
 * discovery and four exact module type IDs are service substitutes. */
static BOOL owner_setup(void) {
    setup();if(!owner_fixture || !owner_fixture->panel || !owner_fixture->countries)return FALSE;
    MpCountryPanelDocument *panel=owner_fixture->panel;MpCountrySource *countries=owner_fixture->countries;
    ZeroMemory(owner_fixture,sizeof(*owner_fixture));owner_fixture->panel=panel;owner_fixture->countries=countries;
    ZeroMemory(panel,sizeof(*panel));ZeroMemory(countries,sizeof(*countries));
    owner_layout_active=TRUE;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),context=fixture->saved.layout.proof.context;
    static const unsigned global[]={0x8416A04u,0x83B844Cu,0x841B4F8u,0x8350A50u};
    for(unsigned i=0;i<4u;++i){owner_global_at[i]=base+global[i];owner_global_value[i]=801u+i;}
    static const unsigned vt[]={0x630FE00u,0x630FE00u,0x630FE00u,0x6319C88u,0x6315CE8u,
        0x630FE00u,0x630FE00u,0x6315CE8u,0x630F7E0u,0x6315CE8u,0x6315CE8u};
    static const unsigned slot[]={5u,0u,2u,0u,0u,0u,0u,1u,0u,0u,1u};
    static const unsigned count[]={1u,3u,1u,4u,1u,2u,2u,1u,2u,2u,2u};
    owner_widget(owner_fixture->root,0x630FE00u,0u,context,0x4020u,0u,0u);
    for(unsigned i=0;i<11u;++i) {
        uintptr_t parent=i?(uintptr_t)owner_fixture->widget[i-1u]:(uintptr_t)owner_fixture->root;
        unsigned flags=i==3u?0x4040u:i==7u || i==8u?0x24020u:i==10u?0x6020u:0x4020u;
        owner_widget(owner_fixture->widget[i],vt[i],parent,context,flags,
            (uintptr_t)owner_fixture->children[i],count[i]);
        for(unsigned j=0;j<count[i];++j) {
            owner_widget(owner_fixture->spare[i][j],0x6315CE8u,(uintptr_t)owner_fixture->widget[i],context,
                0x4020u,0u,0u);
            owner_fixture->children[i][j]=(uintptr_t)owner_fixture->spare[i][j];
        }
    }
    for(unsigned i=1;i<11u;++i)owner_fixture->children[i-1u][slot[i]]=(uintptr_t)owner_fixture->widget[i];
    for(unsigned i=0;i<11u;++i) {
        MpCountryPanelCachedNode *node=&panel->node[i];
        uintptr_t parent=i?(uintptr_t)owner_fixture->widget[i-1u]:(uintptr_t)owner_fixture->root;
        if(!mpp_node_read((uintptr_t)owner_fixture->widget[i],parent,context,slot[i],&node->identity))return FALSE;
        node->parent_node=i?i-1u:UINT32_MAX;node->depth=i;
    }
    owner_pointer(owner_fixture->lobby,0u,base+0x6319598u);
    owner_fixture->categories[0]=(uintptr_t)owner_fixture->category;
    owner_vector(owner_fixture->lobby,0x90u,(uintptr_t)owner_fixture->categories,1u);
    owner_vector(owner_fixture->category,0x50u,0u,0u);
    owner_pointer(owner_fixture->widget[7],0xE8u,(uintptr_t)owner_fixture->supply);
    owner_vector(owner_fixture->supply,0x90u,(uintptr_t)owner_fixture->record,1u);
    owner_pointer(owner_fixture->record,0u,base+0x75EF2C8u);
    owner_pointer(owner_fixture->record,8u,(uintptr_t)owner_fixture->category);
    owner_pointer(owner_fixture->record,0x28u,base+0x13BD5F0u);
    owner_word(owner_fixture->record,0x38u,owner_global_value[1]);
    owner_fixture->record[0x30u]=3u;owner_fixture->record[0x3Cu]=1u;
    owner_pointer(owner_fixture->widget[10],0x1D8u,(uintptr_t)owner_fixture->definition);
    owner_forbidden_text=(uintptr_t)owner_fixture->widget[10];
    fixture->current.vars.model=(uintptr_t)owner_fixture->lobby;fixture->current.vars.type=owner_global_value[0];
    fixture->saved=fixture->current;
    countries->loaded=TRUE;countries->count=1;countries->model=fixture->saved.layout.proof.model;
    countries->owner=fixture->saved.layout.proof.owner;countries->context=context;
    countries->country[0].pointer=(uintptr_t)owner_fixture->country;countries->country[0].fullref=0x03000042u;
    MpCountryPanelLayout *layout=&owner_fixture->layout;
    layout->loaded=TRUE;layout->selected_tab=MPP_DIPLOMACY;layout->native_page=3u;layout->visible[MPP_DIPLOMACY]=TRUE;
    memcpy(&layout->source,countries,sizeof(layout->source));layout->member=countries->country[0];
    layout->country=(uintptr_t)owner_fixture->country;layout->provider=(uintptr_t)owner_fixture->root;
    layout->fullref=countries->country[0].fullref;layout->rootpath[5].widget=(uintptr_t)owner_fixture->root;
    layout->page[MPP_DIPLOMACY]=panel->node[0].identity;panel->layout=*layout;panel->node_count=11u;panel->loaded=TRUE;
    RdsScope *scope=rds_begin();if(!scope)return FALSE;
    BOOL built=mpd_append_owner(panel,(uintptr_t)owner_fixture->lobby,10u,MPD_CATEGORY,0u,0u,7u);
    BOOL checked=rds_finish(scope,built && panel->count==1u && panel->item[0].readable);
    if(!checked)return FALSE;
    fixture->ui.countries.source=countries;fixture->ui.workspace.document=panel;
    fixture->ui.workspace.area=MPW_CONTENT;fixture->ui.workspace.content_position=0u;
    return !owner_text_reads;
}
static BOOL owner_capture(TteSource *source,TtmFrozenProof *proof) {
    WCHAR label[TT_TITLE_CAPACITY]={0};
    if(!owner_setup())return FALSE;
    CHECK(snapshot(source,label,NULL)==TTE_OK && !owner_text_reads);
    CHECK(source->source==(uintptr_t)owner_fixture->widget[10] &&
        source->boundary==(uintptr_t)owner_fixture->root && source->generation==19u &&
        source->pin[0]==(TTM_PIN_TAG|TTM_DIPLOMACY_OWNER) &&
        !wcscmp(label,L"Kategoria relacji 1"));
    CHECK(ttm_snapshot_copy(&fixture->ui,source,proof)==TTE_OK);
    CHECK(proof->loaded && proof->view && proof->view->workspace.document!=owner_fixture->panel &&
        proof->view->countries.source!=owner_fixture->countries && !owner_text_reads && !rds_current);
    return proof->loaded && proof->view;
}
static void owner_read_frozen_and_memo(void) {
    TteSource source={0},now={0};TtmFrozenProof proof={0};TtmSourceMemo memo={0};WCHAR label[TT_TITLE_CAPACITY]={0};
    CHECK(owner_capture(&source,&proof));if(!proof.loaded)return;
    CHECK(ttm_frozen_current(&proof,&source,19u));
    /* The frozen panel is an owned copy. A later worker item change is not
     * silently shared into the already admitted resident proof. */
    owner_fixture->panel->item[0].diplomacy.model=(uintptr_t)owner_fixture->foreign_model;
    CHECK(!ttm_source_current(&fixture->ui,&source) && ttm_frozen_current(&proof,&source,19u));
    *owner_fixture->panel=*proof.view->workspace.document;
    CHECK(ttm_source_current(&fixture->ui,&source));
    fixture->snapshots=fixture->current_checks=fixture->surface_checks=0;
    MemoBoundaryCase c={0};c.proof=&proof;c.source=&source;c.memo=&memo;c.mixed_sources=TRUE;
    CHECK(tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo));
    CHECK(c.samples==2u && c.calls==10u && fixture->snapshots==1u && !owner_text_reads && !rds_current);
    ttm_source_memo_clear(&memo);CHECK(memo_empty(&memo));
    CHECK(!ttm_frozen_current(&proof,&source,20u));
    owner_pointer(owner_fixture->widget[10],0x1D8u,(uintptr_t)owner_fixture->foreign_model);
    CHECK(!ttm_source_current(&fixture->ui,&source) && !ttm_frozen_current(&proof,&source,19u));
    /* A new explicit document may prove the replacement, but gets a new
     * adapter stamp. The old source pins must never authorize that model. */
    owner_fixture->panel->count=0u;
    CHECK(mpd_append_owner(owner_fixture->panel,(uintptr_t)owner_fixture->lobby,10u,MPD_CATEGORY,0u,0u,7u));
    CHECK(snapshot(&now,label,NULL)==TTE_OK && now.source==source.source &&
        now.pin[7]!=source.pin[7] && !ttm_source_matches(&now,&source) && !owner_text_reads);
    ttm_snapshot_destroy(&proof);
}
static void owner_changed_inputs(void) {
    for(unsigned change=0;change<10u;++change) {
        TteSource source={0},now={0};TtmFrozenProof proof={0};WCHAR label[TT_TITLE_CAPACITY]={0};
        CHECK(owner_capture(&source,&proof));if(!proof.loaded)return;
        uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        if(change==0u)owner_pointer(owner_fixture->record,8u,(uintptr_t)owner_fixture->foreign_model);
        if(change==1u)owner_fixture->categories[0]=(uintptr_t)owner_fixture->foreign_model;
        if(change==2u)owner_pointer(owner_fixture->widget[10],0u,base+0x656D6E8u);
        if(change==3u)owner_pointer(owner_fixture->widget[10],0x1D0u,(uintptr_t)owner_fixture->foreign_model);
        if(change==4u)owner_word(owner_fixture->record,0x38u,owner_global_value[2]);
        if(change==5u)owner_pointer(owner_fixture->record,0u,base+0x75EF2B8u);
        if(change==6u)owner_fixture->children[9][1]=(uintptr_t)owner_fixture->spare[9][1];
        if(change==7u)owner_pointer(owner_fixture->lobby,0u,base+0x6315CE8u);
        if(change==8u)++fixture->current.vars.model;
        if(change==9u)owner_global_value[1]=owner_global_value[2];
        poison(&now,label);CHECK(snapshot(&now,label,NULL)!=TTE_OK && source_empty(&now) && !label[0]);
        CHECK(!ttm_frozen_current(&proof,&source,19u) && !owner_text_reads && !rds_current);
        ttm_snapshot_destroy(&proof);
    }
}
static void owner_final_races(void) {
    for(unsigned memoed=0;memoed<2u;++memoed)for(unsigned pass=1u;pass<=2u;++pass) {
        TteSource source={0},now={0};TtmFrozenProof proof={0};TtmSourceMemo memo={0};WCHAR label[TT_TITLE_CAPACITY]={0};
        CHECK(owner_capture(&source,&proof));if(!proof.loaded)return;
        owner_mutation_at=(uintptr_t)owner_fixture->record+8u;owner_mutation_bytes=8u;
        uintptr_t foreign=(uintptr_t)owner_fixture->foreign_model;memcpy(owner_mutation_value,&foreign,8u);
        owner_mutation_on=pass+1u;owner_mutation_reads=0;
        if(memoed) {
            fixture->snapshots=0;MemoBoundaryCase c={0};c.proof=&proof;c.source=&source;c.memo=&memo;
            CHECK(!tta_map_boundary_run_with_memo(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo));
            CHECK(c.samples==2u && c.calls==10u && fixture->snapshots==1u && memo.ready);
        } else {
            poison(&now,label);CHECK(snapshot(&now,label,NULL)==TTE_STALE && source_empty(&now) && !label[0]);
        }
        CHECK(rds_last.reason==6u && rds_last.pass==pass && !rds_current && !owner_text_reads &&
            !tta_map_boundary_scope.owner && !tta_map_boundary_scope.memo);
        ttm_source_memo_clear(&memo);ttm_snapshot_destroy(&proof);
    }
}
static void once_boundary_cost_and_commit(void) {
    for(unsigned count=1u;count<=128u;count*=2u) {
        TtmFrozenProof proof={0};TteSource source={0};TtmSourceMemo memo={0};
        if(!memo_setup(&proof,&source))return;
        MemoBoundaryCase c={0};c.proof=&proof;c.source=&source;c.memo=&memo;
        c.reads=count;
        uint64_t final_ticks=0;
        /* A stateful callback is invoked once, even though its readers ask
         * for the same source repeatedly. The next call has a fresh epoch. */
        for(unsigned i=0;i<2u;++i) {
            CHECK(tta_map_boundary_run_once(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo,&final_ticks));
            CHECK(memo.full_proofs==1u && memo.memo_hits==count-1u);
            ttm_source_memo_clear(&memo);
        }
        CHECK(c.samples==2u && c.calls==2u*count && fixture->snapshots==2u && !rds_current);
        ttm_snapshot_destroy(&proof);
    }
    for(unsigned pass=1u;pass<=2u;++pass) {
        TtmFrozenProof proof={0};TteSource source={0};TtmSourceMemo memo={0};
        if(!memo_setup(&proof,&source))return;
        MemoBoundaryCase c={0};c.proof=&proof;c.source=&source;c.memo=&memo;
        mutation_at=(uintptr_t)&fixture->epoch;mutation_on=pass+1u;
        CHECK(!tta_map_boundary_run_once(&memo_owner,memo_environment,memo_repeated_sample,&c,&memo,NULL));
        CHECK(c.samples==1u && memo.full_proofs==1u && rds_last.reason==6u && rds_last.pass==pass && !rds_current);
        ttm_source_memo_clear(&memo);ttm_snapshot_destroy(&proof);
    }
}
/* Production Enter + actual TTM source memo in one real once/final2 scope.
 * Outer pure GUI fixture remains the same explicit service boundary above;
 * child callback stages only, never performs native dispatch. */
typedef struct ChildMemoCase {
    TtUi ui;TtmFrozenProof proof;TteSource source;TtmSourceMemo memo;
    unsigned repeats,validations,stages,voices,refuse_token;BOOL inside,busy,speech_failed,completing;
} ChildMemoCase;
static BOOL child_memo_validate(const TtToken *token,void *opaque) {
    ChildMemoCase *c=opaque;++c->validations;
    if(!token || !token->value[0])return FALSE;
    if(!c->inside)return TRUE; /* presentation setup only, not a source proof */
    RdsScope *scope=tta_map_boundary_token(c);uint64_t epoch=0;
    TtmSourceMemo *memo=tta_map_boundary_memo(c,scope,&epoch);
    return scope && memo==&c->memo && ttm_frozen_current_memo(&c->proof,&c->source,19u,scope,memo,epoch) &&
        token->value[0]!=c->refuse_token;
}
static TtValidation completion_memo_state(const TtToken *token,void *opaque) {
    ChildMemoCase *c=opaque;
    return !child_memo_validate(token,c)?TT_VALIDATION_CHANGED:c->busy?TT_VALIDATION_BUSY:TT_VALIDATION_CURRENT;
}
static BOOL child_memo_voice(const WCHAR *text,BOOL interrupt,void *opaque) {
    ChildMemoCase *c=opaque;++c->voices;
    CHECK(!rds_current && !c->inside && !tta_map_boundary_token(c) && text && text[0]);
    if(c->completing && !c->refuse_token) {
        CHECK(interrupt==(c->voices==1u));
        if(c->voices==1u)CHECK(!wcscmp(text,L"Podpowiedź: Title"));
        else if(c->voices==2u)CHECK(!wcscmp(text,L"Treść podpowiedzi"));
        else CHECK(c->voices==3u && !wcscmp(text,L"Link0"));
    }
    return !c->speech_failed;
}
static TtResult child_memo_stage(const TtUiTicket *ticket,const TtToken *parent,
                                  const WCHAR *header,const WCHAR *caption,void *opaque) {
    ChildMemoCase *c=opaque;++c->stages;
    CHECK(c->inside && rds_current && ticket->kind==TT_UI_REQUEST_CHILD &&
        parent->value[0]==2u && !wcscmp(header,L"TYPE,b") && !wcscmp(caption,L"B"));
    for(unsigned i=0;i<c->repeats;++i)if(!child_memo_validate(parent,c))return TT_STALE;
    return TT_PENDING;
}
static BOOL child_memo_environment(void *opaque) {return opaque && fixture->focused;}
static BOOL child_memo_boundary(void *opaque,BOOL (*sample)(void *),void *context) {
    ChildMemoCase *c=opaque;BOOL okay=FALSE;c->inside=TRUE;
    __try {okay=tta_map_boundary_run_once(c,child_memo_environment,sample,context,&c->memo,NULL);}
    __finally {c->inside=FALSE;}return okay;
}
static void child_enter_source_cost(void) {
    static const WCHAR body[]=L"First\n#TOOLTIP:TYPE,a A#! #TOOLTIP:TYPE,b B#!";
    for(unsigned repeats=1u;repeats<=128u;repeats*=2u)for(unsigned fail=0;fail<2u;++fail) {
        ChildMemoCase *c=calloc(1,sizeof(*c));TtStack *before=calloc(1,sizeof(*before));CHECK(c && before);
        if(!c || !before){free(c);free(before);return;}
        if(!memo_setup(&c->proof,&c->source)){free(c);free(before);return;}
        TtUiCallbacks cb={child_memo_validate,NULL,child_memo_stage,child_memo_voice,NULL};
        CHECK(tt_ui_init(&c->ui,&cb,c)==TT_OK);
        TtOrigin origin={{{1u,0,0,0}},2u,7u};TtToken parent={{2u,0,0,0}};
        CHECK(tt_stack_open(c->ui.stack,&origin,&parent,L"Parent",body,sizeof(body)/sizeof(WCHAR))==TT_OK);
        CHECK(tt_stack_move(c->ui.stack,TT_MOVE_LAST)==TT_OK &&
            tt_stack_set_area(c->ui.stack,TT_AREA_LINKS)==TT_OK && tt_stack_move(c->ui.stack,TT_MOVE_LAST)==TT_OK);
        *before=*c->ui.stack;uint64_t serial=c->ui.serial;c->repeats=repeats;c->validations=0;
        if(fail){mutation_at=(uintptr_t)&fixture->epoch;mutation_on=2u;mutation_read=0;}
        TtcReadOutcome outcome={0};TtResult result=ttc_read_enter(&c->ui,child_memo_boundary,c,&outcome);
        CHECK(result==(fail?TT_UNSTABLE:TT_PENDING) && outcome.committed==!fail && outcome.samples==1u);
        CHECK(c->memo.full_proofs==1u && c->memo.memo_hits==c->validations-1u &&
            fixture->snapshots==1u && c->validations>repeats && c->stages==1u && !c->voices);
        CHECK(!memcmp(before,c->ui.stack,sizeof(*before)) && !rds_current && !c->inside &&
            !tta_map_boundary_token(c) && tt_ui_pending(&c->ui)==!fail);
        if(fail)CHECK(c->ui.serial==serial && rds_last.reason==6u && rds_last.pass==1u);
        else CHECK(c->ui.serial!=serial);
        ttm_source_memo_clear(&c->memo);ttm_snapshot_destroy(&c->proof);tt_ui_destroy(&c->ui);
        SecureZeroMemory(c,sizeof(*c));SecureZeroMemory(before,sizeof(*before));free(c);free(before);
    }
}
/* Real completion/controller + real frozen-source proof, with increasing
 * document size. Both root and child include preflight and all announcements
 * in one provisional read; final races must publish neither stack nor speech. */
static void completion_source_cost(void) {
    static const unsigned sizes[]={1u,16u,128u};
    for(unsigned size=0;size<3u;++size)for(unsigned child=0;child<2u;++child)
    for(unsigned variant=0;variant<6u;++variant) {
        unsigned links=sizes[size];
        ChildMemoCase *c=calloc(1,sizeof(*c));TtStack *before=calloc(1,sizeof(*before));
        WCHAR *body=calloc(TT_TEXT_CAPACITY,sizeof(*body));CHECK(c && before && body);
        if(!c || !before || !body){free(c);free(before);free(body);return;}
        if(!memo_setup(&c->proof,&c->source)){free(c);free(before);free(body);return;}
        TtUiCallbacks cb={child_memo_validate,NULL,child_memo_stage,child_memo_voice,NULL};
        CHECK(tt_ui_init(&c->ui,&cb,c)==TT_OK);
        TtOrigin origin={{{1u,0,0,0}},2u,7u};TtToken parent={{2u,0,0,0}},source={{child?3u:2u,0,0,0}};
        if(child) {
            static const WCHAR raw[]=L"First\n#TOOLTIP:TYPE,a A#! #TOOLTIP:TYPE,b B#!";
            CHECK(tt_stack_open(c->ui.stack,&origin,&parent,L"Parent",raw,sizeof(raw)/sizeof(WCHAR))==TT_OK);
            CHECK(tt_stack_move(c->ui.stack,TT_MOVE_LAST)==TT_OK &&
                tt_stack_set_area(c->ui.stack,TT_AREA_LINKS)==TT_OK && tt_stack_move(c->ui.stack,TT_MOVE_LAST)==TT_OK);
        }
        TtUiTicket ticket={c->ui.serial,child?TT_UI_REQUEST_CHILD:TT_UI_REQUEST_ROOT,{0}};
        if(child) {
            const TtDocument *document=NULL;const TtLink *link=NULL;
            CHECK(tt_stack_prepare_link(c->ui.stack,&ticket.link,&document,&link)==TT_OK);
        }
        c->ui.pending=ticket;c->ui.stack->validate_state=completion_memo_state;
        unsigned n=0;
        for(unsigned i=0;i<links;++i) {
            int added=swprintf(body+n,TT_TEXT_CAPACITY-n,L"#TOOLTIP:TYPE,a%u Link%u#!\n",i,i);
            CHECK(added>0 && (unsigned)added<TT_TEXT_CAPACITY-n);if(added<=0)break;n+=(unsigned)added;
        }
        *before=*c->ui.stack;uint64_t serial=c->ui.serial;c->validations=0;
        c->busy=variant==3u;c->refuse_token=variant==4u?(unsigned)source.value[0]:0u;
        c->speech_failed=variant==5u;c->completing=TRUE;
        if(c->busy){c->ui.last.opened=TRUE;c->ui.last.model_result=TT_OK;}
        if(variant==1u || variant==2u) {
            mutation_at=(uintptr_t)&fixture->epoch;mutation_on=variant+1u;mutation_read=0;
        }
        TtcCompletion complete={&ticket,&origin,&source,L"Title",body,TT_TEXT_CAPACITY,TT_INVALID};
        TtcReadOutcome out={0};TtResult result=ttc_read_complete(&c->ui,child_memo_boundary,c,&complete,&out);
        CHECK(out.samples==1u && c->memo.full_proofs==1u && fixture->snapshots==1u &&
            c->memo.memo_hits==c->validations-1u && !c->stages && !rds_current && !c->inside);
        if(variant==1u || variant==2u) {
            CHECK(result==TT_UNSTABLE && !out.committed && !c->voices && out.speeches==3u &&
                !memcmp(before,c->ui.stack,sizeof(*before)) && c->ui.serial==serial &&
                tt_ui_ticket_matches(&c->ui,&ticket,ticket.kind) && rds_last.pass==variant);
        } else if(variant==3u) {
            CHECK(result==TT_PENDING && out.committed && !out.speeches && !c->voices &&
                !memcmp(before,c->ui.stack,sizeof(*before)) && c->ui.serial==serial &&
                tt_ui_ticket_matches(&c->ui,&ticket,ticket.kind) && !c->ui.last.opened &&
                c->ui.last.model_result==TT_PENDING);
        } else if(variant==4u) {
            CHECK(result==TT_STALE && out.committed && out.speeches==1u && c->voices==1u &&
                !tt_ui_pending(&c->ui) && !memcmp(before,c->ui.stack,sizeof(*before)));
        } else {
            CHECK(result==(variant==5u?TT_SPEECH_FAILED:TT_OK) && out.committed && out.speeches==3u &&
                c->voices==(variant==5u?1u:3u) && !tt_ui_pending(&c->ui) && c->ui.last.opened &&
                c->ui.stack->depth==child+1u && c->ui.stack->frames[child].document.link_count==links);
            if(child)CHECK(!memcmp(&before->frames[0],&c->ui.stack->frames[0],sizeof(TtFrame)));
        }
        ttm_source_memo_clear(&c->memo);ttm_snapshot_destroy(&c->proof);tt_ui_destroy(&c->ui);
        SecureZeroMemory(c,sizeof(*c));SecureZeroMemory(before,sizeof(*before));
        SecureZeroMemory(body,TT_TEXT_CAPACITY*sizeof(*body));free(c);free(before);free(body);
    }
}
static void key_source_cost(void) {
    static const TtUiAction actions[]={TT_UI_PREVIOUS,TT_UI_NEXT,TT_UI_FIRST,TT_UI_LAST,
        TT_UI_NEXT_AREA,TT_UI_PREVIOUS_AREA,TT_UI_REPEAT,TT_UI_ENTER};
    static const WCHAR body[]=L"One\nTwo\n#TOOLTIP:TYPE,a A#! #TOOLTIP:TYPE,b B#!";
    for(unsigned area=0;area<2u;++area)for(unsigned key=0;key<8u;++key)for(unsigned variant=0;variant<5u;++variant) {
        ChildMemoCase *c=calloc(1,sizeof(*c));TtStack *before=calloc(1,sizeof(*before));CHECK(c && before);
        if(!c || !before){free(c);free(before);return;}
        if(!memo_setup(&c->proof,&c->source)){free(c);free(before);return;}
        TtUiCallbacks cb={child_memo_validate,NULL,child_memo_stage,child_memo_voice,NULL};
        CHECK(tt_ui_init(&c->ui,&cb,c)==TT_OK);
        TtOrigin origin={{{1u,0,0,0}},2u,7u};TtToken source={{2u,0,0,0}};
        CHECK(tt_stack_open(c->ui.stack,&origin,&source,L"Parent",body,sizeof(body)/sizeof(WCHAR))==TT_OK);
        CHECK(tt_stack_move(c->ui.stack,TT_MOVE_NEXT)==TT_OK && tt_stack_set_area(c->ui.stack,TT_AREA_LINKS)==TT_OK &&
            tt_stack_move(c->ui.stack,TT_MOVE_LAST)==TT_OK && tt_stack_set_area(c->ui.stack,(TtArea)area)==TT_OK);
        c->ui.stack->validate_state=completion_memo_state;
        *before=*c->ui.stack;c->validations=0;c->busy=variant==3u;c->speech_failed=variant==4u;
        if(variant==1u || variant==2u){mutation_at=(uintptr_t)&fixture->epoch;mutation_on=variant+1u;mutation_read=0;}
        TtcReadOutcome out={0};TtResult result=ttc_read_key(&c->ui,actions[key],child_memo_boundary,c,&out);
        if(area==TT_AREA_LINKS && actions[key]==TT_UI_ENTER) {
            CHECK(result==TT_INVALID && !out.samples && !c->memo.full_proofs && !c->stages && !c->voices &&
                !memcmp(before,c->ui.stack,sizeof(*before)));
        } else {
            CHECK(out.samples==1u && c->memo.full_proofs==1u && fixture->snapshots==1u &&
                c->memo.memo_hits==c->validations-1u && !c->stages && !rds_current && !c->inside);
            if(variant==1u || variant==2u)CHECK(result==TT_UNSTABLE && !out.committed && !c->voices &&
                !memcmp(before,c->ui.stack,sizeof(*before)) && rds_last.pass==variant);
            else if(variant==3u)CHECK(result==TT_PENDING && out.committed && !c->voices &&
                !memcmp(before,c->ui.stack,sizeof(*before)));
            else CHECK(result==(variant==4u?TT_SPEECH_FAILED:TT_OK) && out.committed &&
                c->voices==(variant==4u?1u:(actions[key]==TT_UI_NEXT_AREA || actions[key]==TT_UI_PREVIOUS_AREA)?2u:1u));
        }
        TtcReadOutcome refused={0};
        CHECK(ttc_read_key(&c->ui,TT_UI_ESCAPE,child_memo_boundary,c,&refused)==TT_INVALID && !refused.samples);
        CHECK(ttc_read_key(&c->ui,TT_UI_OPEN,child_memo_boundary,c,&refused)==TT_INVALID && !refused.samples);
        ttm_source_memo_clear(&c->memo);ttm_snapshot_destroy(&c->proof);tt_ui_destroy(&c->ui);
        SecureZeroMemory(c,sizeof(*c));SecureZeroMemory(before,sizeof(*before));free(c);free(before);
    }
}
int main(void) {
    fixture=calloc(1,sizeof(*fixture));if(!fixture)return 2;
    owner_fixture=calloc(1,sizeof(*owner_fixture));if(!owner_fixture)return 2;
    owner_fixture->panel=calloc(1,sizeof(*owner_fixture->panel));owner_fixture->countries=calloc(1,sizeof(*owner_fixture->countries));
    if(!owner_fixture->panel || !owner_fixture->countries)return 2;
    owned_and_borrowed();foreign_scope_refusals();dependency_final_races();refusals_clear_outputs();
    memo_reuses_complete_proof();memo_scope_epoch_and_legacy();memo_rejects_changed_inputs();memo_final_races();memo_exception_cleanup();
    owner_read_frozen_and_memo();owner_changed_inputs();owner_final_races();
    once_boundary_cost_and_commit();
    child_enter_source_cost();
    completion_source_cost();
    key_source_cost();
    CHECK(!rds_current);SecureZeroMemory(fixture,sizeof(*fixture));free(fixture);
    SecureZeroMemory(owner_fixture->panel,sizeof(*owner_fixture->panel));free(owner_fixture->panel);
    SecureZeroMemory(owner_fixture->countries,sizeof(*owner_fixture->countries));free(owner_fixture->countries);
    SecureZeroMemory(owner_fixture,sizeof(*owner_fixture));free(owner_fixture);
    printf("TOOLTIP_MAP_SOURCE_BOUNDARY_SELFTEST checks=%u failures=%u native_calls=0\n",checks,failures);
    return failures?1:0;
}
