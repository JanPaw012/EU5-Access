/* Controller fixtures: fake source/resolver/private speech callbacks only.
 * They verify the panel state separately from speech acceptance. No EU5,
 * HWND events, keyboard hook or NVDA listening is part of these tests. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "tooltip_document.c"
#include "tooltip_controller.inc"
#define CHECK(condition) do {if(condition)++passed;else {++failed;fprintf(stderr,"FAIL line %u: %s\n",(unsigned)__LINE__,#condition);}} while(0)
static unsigned passed,failed;
static const WCHAR body[]=L"Nagłówek\n\n#TOOLTIP:TYPE,one Pierwszy#! i #TOOLTIP:TYPE,a|TYPE,b,override,extra Drugi#!";
typedef struct {
    TtUi ui;TtUiTicket root,child;TtOrigin origin;
    unsigned root_requests,child_requests,voices,returns,stale_id,fail_voice_at,stale_after_voice;
    unsigned busy_id,state_calls,busy_at,busy_after_voice;
    TtResult root_result,child_result,return_result;
    BOOL inline_root,inline_child,restored,last_interrupt;
    const WCHAR *root_body,*child_body;
    WCHAR speech[TT_TEXT_CAPACITY],header[TT_HEADER_LIMIT+1u],caption[TT_TITLE_CAPACITY];
} Fixture;
static Fixture *fixture;
static TtToken token(unsigned id) {TtToken t={{id,11u,22u,33u}};return t;}
static BOOL validate(const TtToken *source,void *context) {
    Fixture *f=context;return source->value[0] && source->value[0]!=f->stale_id;
}
static TtValidation validate_state(const TtToken *source,void *context) {
    Fixture *f=context;++f->state_calls;
    if(!validate(source,context))return TT_VALIDATION_CHANGED;
    return source->value[0]==f->busy_id || (f->busy_at && f->state_calls>=f->busy_at)?
        TT_VALIDATION_BUSY:TT_VALIDATION_CURRENT;
}
static BOOL speak_private(const WCHAR *text,BOOL interrupt,void *context) {
    Fixture *f=context;++f->voices;f->last_interrupt=interrupt;
    unsigned length=(unsigned)wcslen(text);
    CHECK(length<TT_TEXT_CAPACITY);
    if(length>=TT_TEXT_CAPACITY)return FALSE;
    wmemcpy(f->speech,text,length+1u);
    if(f->stale_after_voice && f->voices==f->stale_after_voice)f->stale_id=2u;
    if(f->busy_after_voice && f->voices==f->busy_after_voice)f->busy_id=2u;
    return !f->fail_voice_at || f->voices<f->fail_voice_at;
}
static TtResult request_root(const TtUiTicket *ticket,void *context) {
    Fixture *f=context;++f->root_requests;f->root=*ticket;
    if(f->inline_root) {
        TtToken source=token(2);
        tt_ui_complete_root(&f->ui,ticket,f->root_result,&f->origin,&source,L"Element",
                            f->root_body,(unsigned)wcslen(f->root_body)+1u);
        return TT_OK;
    }
    return f->root_result;
}
static TtResult request_child(const TtUiTicket *ticket,const TtToken *parent,
                              const WCHAR *header,const WCHAR *caption,void *context) {
    Fixture *f=context;++f->child_requests;f->child=*ticket;
    CHECK(parent->value[0]>=2u);
    wcscpy(f->header,header);wcscpy(f->caption,caption);
    if(f->inline_child) {
        TtToken source=token(3u+f->child_requests);
        tt_ui_complete_child(&f->ui,ticket,f->child_result,&source,f->caption,
                             f->child_body,(unsigned)wcslen(f->child_body)+1u);
        return TT_OK;
    }
    return f->child_result;
}
static TtResult returned(const TtOrigin *origin,void *context) {
    Fixture *f=context;++f->returns;
    CHECK(!memcmp(origin,&f->origin,sizeof(*origin)));
    if(f->return_result==TT_OK && validate(&origin->token,context))f->restored=TRUE;
    return f->return_result;
}
static const TtUiCallbacks callbacks={validate,request_root,request_child,speak_private,returned};
static void reset(void) {
    tt_ui_destroy(&fixture->ui);memset(fixture,0,sizeof(*fixture));
    fixture->origin=(TtOrigin){token(1),2u,7u};
    fixture->root_result=fixture->child_result=TT_PENDING;fixture->return_result=TT_OK;
    fixture->root_body=fixture->child_body=body;
    CHECK(tt_ui_init(&fixture->ui,&callbacks,fixture)==TT_OK);
}
static TtResult complete_root(TtResult result,const WCHAR *text) {
    TtToken source=token(2);
    return tt_ui_complete_root(&fixture->ui,&fixture->root,result,&fixture->origin,&source,L"Element",text,
                               text?(unsigned)wcslen(text)+1u:0u);
}
static TtResult complete_child(TtResult result,unsigned id,const WCHAR *text) {
    TtToken source=token(id);
    return tt_ui_complete_child(&fixture->ui,&fixture->child,result,&source,fixture->caption,text,
                                text?(unsigned)wcslen(text)+1u:0u);
}
static void open_panel(void) {
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    CHECK(complete_root(TT_OK,body)==TT_OK);
}
static void navigation_and_nested(void) {
    reset();CHECK(!tt_ui_active(&fixture->ui));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING && tt_ui_pending(&fixture->ui) && !fixture->voices);
    CHECK(complete_root(TT_OK,body)==TT_OK && tt_ui_active(&fixture->ui) && !tt_ui_pending(&fixture->ui));
    CHECK(fixture->ui.last.opened && fixture->ui.last.model_result==TT_OK && fixture->ui.last.speech_accepted);
    CHECK(!wcscmp(fixture->speech,L"Nagłówek") && !fixture->last_interrupt);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_OK && !fixture->child_requests && !wcscmp(fixture->speech,L"Nagłówek"));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT)==TT_OK && !wcscmp(fixture->speech,L"Pusty wiersz"));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_LAST)==TT_OK && fixture->ui.stack->frames[0].selection[0]==2u);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK && !wcscmp(fixture->speech,L"Pierwszy"));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_LAST)==TT_OK && !wcscmp(fixture->speech,L"Drugi"));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING && fixture->child_requests==1u);
    CHECK(!wcscmp(fixture->header,L"TYPE,a|TYPE,b,override,extra") && !wcscmp(fixture->caption,L"Drugi"));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING && fixture->child_requests==1u);
    CHECK(complete_child(TT_OK,3,body)==TT_OK && fixture->ui.stack->depth==2u);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_PREVIOUS_AREA)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
    CHECK(complete_child(TT_OK,4,L"Zwykła podpowiedź")==TT_OK && fixture->ui.stack->depth==3u);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_NO_LINKS && !wcscmp(fixture->speech,L"Brak podpowiedzi w treści"));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_NO_LINKS && fixture->child_requests==2u);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_OK && fixture->ui.stack->depth==2u);
    CHECK(fixture->ui.stack->frames[1].area==TT_AREA_LINKS && fixture->ui.stack->frames[1].selection[0]==1u && fixture->ui.stack->frames[1].selection[1]==0u);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_OK && fixture->ui.stack->depth==1u);
    CHECK(fixture->ui.stack->frames[0].area==TT_AREA_LINKS && fixture->ui.stack->frames[0].selection[0]==2u && fixture->ui.stack->frames[0].selection[1]==1u);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_OK && fixture->root_requests==1u && !wcscmp(fixture->speech,L"Drugi"));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_CLOSED && !tt_ui_active(&fixture->ui));
    CHECK(fixture->restored && fixture->returns==1u && fixture->ui.last.returned && fixture->ui.last.model_result==TT_CLOSED);
    CHECK(!wcscmp(fixture->speech,L"Powrót do poprzedniego ekranu"));
}
static void failed_reads_and_freshness(void) {
    reset();CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    CHECK(complete_root(TT_NO_TOOLTIP,NULL)==TT_NO_TOOLTIP && !tt_ui_active(&fixture->ui));
    CHECK(!wcscmp(fixture->speech,L"Ten element nie ma podpowiedzi"));
    reset();CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    CHECK(complete_root(TT_OK,L"")==TT_EMPTY && !tt_ui_active(&fixture->ui));
    CHECK(!wcscmp(fixture->speech,L"Nie udało się odczytać podpowiedzi"));
    reset();CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    CHECK(complete_root(TT_OK,L"#unknown Tekst#!")==TT_UNSUPPORTED && !tt_ui_active(&fixture->ui));
    reset();open_panel();CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_LAST)==TT_OK);CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
    CHECK(complete_child(TT_OK,3,L"#italic Niedomknięte")==TT_MALFORMED && fixture->ui.stack->depth==1u);
    CHECK(fixture->ui.stack->frames[0].selection[1]==1u && fixture->ui.stack->frames[0].area==TT_AREA_LINKS);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);fixture->stale_id=2;
    CHECK(complete_child(TT_OK,3,body)==TT_STALE && !tt_ui_active(&fixture->ui) && fixture->ui.last.invalidated);
    reset();open_panel();fixture->stale_id=1;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_REPEAT)==TT_STALE && !tt_ui_active(&fixture->ui) && fixture->ui.last.invalidated);
    reset();open_panel();fixture->stale_after_voice=fixture->voices+1u;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_STALE && !tt_ui_active(&fixture->ui));
    CHECK(!wcscmp(fixture->speech,L"Nie można odczytać podpowiedzi: źródło się zmieniło"));
    reset();open_panel();fixture->return_result=TT_STALE;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_STALE && !fixture->ui.last.returned && !fixture->restored && !tt_ui_active(&fixture->ui));
}
static void pending_cancel_and_late_completion(void) {
    reset();CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING && fixture->root_requests==1u);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_CLOSED && !tt_ui_pending(&fixture->ui));
    unsigned voices=fixture->voices;
    CHECK(complete_root(TT_OK,body)==TT_STALE && fixture->voices==voices && !tt_ui_active(&fixture->ui));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);TtUiTicket cancelled=fixture->root;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_INVALIDATE)==TT_STALE && !tt_ui_pending(&fixture->ui) && fixture->voices==voices);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    TtToken source=token(2);
    CHECK(tt_ui_complete_root(&fixture->ui,&cancelled,TT_OK,&fixture->origin,&source,L"Element",body,(unsigned)wcslen(body)+1u)==TT_STALE);
    CHECK(tt_ui_pending(&fixture->ui) && fixture->voices==voices);
    CHECK(complete_root(TT_OK,body)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);cancelled=fixture->child;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT)==TT_OK && !tt_ui_pending(&fixture->ui));voices=fixture->voices;
    CHECK(complete_child(TT_OK,3,body)==TT_STALE && fixture->voices==voices && fixture->ui.stack->depth==1u);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
    CHECK(tt_ui_complete_child(&fixture->ui,&cancelled,TT_OK,&source,L"Dawny",body,(unsigned)wcslen(body)+1u)==TT_STALE);
    CHECK(tt_ui_pending(&fixture->ui) && fixture->voices==voices);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_CLOSED && !tt_ui_pending(&fixture->ui));voices=fixture->voices;
    CHECK(complete_child(TT_OK,3,body)==TT_STALE && fixture->voices==voices && !tt_ui_active(&fixture->ui));
}
static void speech_and_inline_providers(void) {
    reset();fixture->fail_voice_at=1u;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    CHECK(complete_root(TT_OK,body)==TT_SPEECH_FAILED && tt_ui_active(&fixture->ui));
    CHECK(fixture->ui.last.model_result==TT_OK && fixture->ui.last.opened && fixture->ui.last.speech_attempted && !fixture->ui.last.speech_accepted);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_SPEECH_FAILED && !tt_ui_active(&fixture->ui));
    CHECK(fixture->ui.last.returned && fixture->ui.last.model_result==TT_CLOSED && !fixture->ui.last.speech_accepted);
    reset();fixture->inline_root=TRUE;fixture->root_result=TT_OK;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_OK && tt_ui_active(&fixture->ui) && !tt_ui_pending(&fixture->ui));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
    fixture->inline_child=TRUE;fixture->child_result=TT_OK;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_OK && fixture->ui.stack->depth==2u && !tt_ui_pending(&fixture->ui));
    reset();fixture->root_result=TT_NO_TOOLTIP;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_NO_TOOLTIP && !tt_ui_pending(&fixture->ui) && !tt_ui_active(&fixture->ui));
    CHECK(tt_ui_step(&fixture->ui,(TtUiAction)99)==TT_INVALID);
}
static void timeout_preserves_panel_state(void) {
    reset();CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    CHECK(complete_root(TT_TIMEOUT,NULL)==TT_TIMEOUT && !tt_ui_active(&fixture->ui) &&
          !tt_ui_pending(&fixture->ui) && !fixture->ui.last.opened && !fixture->ui.last.invalidated);
    CHECK(fixture->ui.last.model_result==TT_TIMEOUT && fixture->root_requests==1u &&
          !wcscmp(fixture->speech,L"Nie udało się odczytać podpowiedzi: przekroczono limit czasu"));
    reset();fixture->root_result=TT_TIMEOUT;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_TIMEOUT && !tt_ui_active(&fixture->ui) &&
          !tt_ui_pending(&fixture->ui) && !fixture->ui.last.invalidated);
    reset();open_panel();
    CHECK(tt_ui_step(&fixture->ui,TT_UI_LAST)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_LAST)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
    CHECK(complete_child(TT_TIMEOUT,3,NULL)==TT_TIMEOUT && tt_ui_active(&fixture->ui) &&
          !tt_ui_pending(&fixture->ui) && fixture->ui.stack->depth==1u);
    CHECK(fixture->ui.stack->frames[0].source.value[0]==2u &&
          fixture->ui.stack->frames[0].area==TT_AREA_LINKS &&
          fixture->ui.stack->frames[0].selection[0]==2u && fixture->ui.stack->frames[0].selection[1]==1u);
    CHECK(!fixture->ui.last.opened && !fixture->ui.last.invalidated && !fixture->ui.last.returned &&
          fixture->ui.last.model_result==TT_TIMEOUT &&
          !wcscmp(fixture->speech,L"Nie udało się otworzyć podpowiedzi z treści: przekroczono limit czasu"));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_REPEAT)==TT_OK && !wcscmp(fixture->speech,L"Drugi"));
}
static void unstable_observation_preserves_parent(void) {
    reset();CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    CHECK(complete_root(TT_UNSTABLE,NULL)==TT_UNSTABLE && !tt_ui_active(&fixture->ui) &&
        !tt_ui_pending(&fixture->ui) && !fixture->ui.last.opened && fixture->root_requests==1u);
    CHECK(!wcscmp(fixture->speech,L"Nie można potwierdzić stabilnej treści podpowiedzi"));
    reset();open_panel();CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
    CHECK(complete_child(TT_UNSTABLE,3,NULL)==TT_UNSTABLE && fixture->ui.stack->depth==1u &&
        !tt_ui_pending(&fixture->ui) && !fixture->ui.last.opened && !fixture->ui.last.invalidated &&
        !fixture->ui.last.returned && fixture->child_requests==1u);
    CHECK(!wcscmp(fixture->speech,L"Nie można potwierdzić stabilnej treści podpowiedzi"));
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_CLOSED && !tt_ui_active(&fixture->ui));
}
static void deferred_return_after_last_close(void) {
    reset();open_panel();fixture->return_result=TT_PENDING;
    unsigned voices=fixture->voices;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_PENDING && !tt_ui_active(&fixture->ui) &&
        !tt_ui_pending(&fixture->ui) && fixture->returns==1u && !fixture->restored);
    CHECK(fixture->ui.last.model_result==TT_PENDING && !fixture->ui.last.returned &&
        !fixture->ui.last.opened && !fixture->ui.last.invalidated &&
        !fixture->ui.last.speech_attempted && !fixture->ui.last.speech_accepted);
    CHECK(fixture->voices==voices && fixture->root_requests==1u && !fixture->child_requests);
    /* The controller does not retain/replay the adapter's return intent. */
    fixture->return_result=TT_OK;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_REPEAT)==TT_CLOSED && fixture->returns==1u &&
        !fixture->restored && fixture->voices==voices);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_CLOSED && fixture->returns==1u &&
        !fixture->restored && fixture->voices==voices && !tt_ui_pending(&fixture->ui));
}
static void busy_validation_and_publication(void) {
    TtStack *saved=calloc(1,sizeof(*saved));CHECK(saved!=NULL);if(!saved)return;
    reset();open_panel();fixture->ui.stack->validate_state=validate_state;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_LAST)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
    TtUiTicket ticket=fixture->ui.pending;uint64_t serial=fixture->ui.serial;
    memcpy(saved,fixture->ui.stack,sizeof(*saved));fixture->busy_id=2u;
    unsigned voices=fixture->voices;
    static const TtUiAction actions[]={TT_UI_PREVIOUS,TT_UI_NEXT,TT_UI_FIRST,TT_UI_LAST,
        TT_UI_NEXT_AREA,TT_UI_PREVIOUS_AREA,TT_UI_ENTER,TT_UI_REPEAT,TT_UI_OPEN};
    for(unsigned i=0;i<sizeof(actions)/sizeof(actions[0]);++i) {
        CHECK(tt_ui_step(&fixture->ui,actions[i])==TT_PENDING &&
            !memcmp(saved,fixture->ui.stack,sizeof(*saved)) &&
            !memcmp(&ticket,&fixture->ui.pending,sizeof(ticket)) && fixture->ui.serial==serial);
        CHECK(fixture->voices==voices && fixture->child_requests==1u &&
            !fixture->ui.last.invalidated && !fixture->ui.last.speech_attempted);
    }
    CHECK(complete_child(TT_OK,3,body)==TT_PENDING && tt_ui_pending(&fixture->ui) &&
        !fixture->ui.last.opened && fixture->voices==voices &&
        !memcmp(&ticket,&fixture->ui.pending,sizeof(ticket)) &&
        !memcmp(saved,fixture->ui.stack,sizeof(*saved)));
    fixture->busy_id=0;
    CHECK(complete_child(TT_OK,3,body)==TT_OK && fixture->ui.stack->depth==2u &&
        !tt_ui_pending(&fixture->ui) && fixture->child_requests==1u);
    fixture->busy_id=2;voices=fixture->voices;uint64_t stack_serial=fixture->ui.stack->serial;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_PENDING && fixture->ui.stack->depth==1u &&
        fixture->ui.stack->serial!=stack_serial && fixture->voices==voices &&
        !fixture->returns && !fixture->ui.last.returned && !fixture->ui.last.invalidated &&
        fixture->ui.stack->frames[0].area==TT_AREA_LINKS && fixture->ui.stack->frames[0].selection[1]==1u);
    fixture->busy_id=0;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_REPEAT)==TT_OK && !wcscmp(fixture->speech,L"Drugi"));

    /* A late busy root proof retains its publication ticket. After actual
     * commit a busy announcement retires it and cannot repeat the open. */
    reset();fixture->ui.stack->validate_state=validate_state;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==TT_PENDING);
    ticket=fixture->ui.pending;serial=fixture->ui.serial;voices=fixture->voices;
    memcpy(saved,fixture->ui.stack,sizeof(*saved));fixture->busy_at=3u;
    CHECK(complete_root(TT_OK,body)==TT_PENDING && !fixture->ui.stack->depth &&
        !fixture->ui.last.opened && fixture->voices==voices && fixture->ui.serial==serial &&
        !memcmp(&ticket,&fixture->ui.pending,sizeof(ticket)) &&
        !memcmp(saved,fixture->ui.stack,sizeof(*saved)));
    fixture->busy_at=0;fixture->busy_after_voice=fixture->voices+1u;
    CHECK(complete_root(TT_OK,body)==TT_PENDING && fixture->ui.stack->depth==1u &&
        fixture->ui.last.opened && !tt_ui_pending(&fixture->ui) && !fixture->ui.last.invalidated);
    voices=fixture->voices;
    CHECK(complete_root(TT_OK,body)==TT_STALE && fixture->voices==voices && fixture->root_requests==1u);

    /* Late child-source validation also keeps the same completed request. */
    reset();open_panel();fixture->ui.stack->validate_state=validate_state;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
    ticket=fixture->ui.pending;serial=fixture->ui.serial;voices=fixture->voices;
    memcpy(saved,fixture->ui.stack,sizeof(*saved));fixture->busy_at=fixture->state_calls+8u;
    CHECK(complete_child(TT_OK,3,body)==TT_PENDING && !fixture->ui.last.opened &&
        fixture->voices==voices && fixture->ui.serial==serial &&
        !memcmp(&ticket,&fixture->ui.pending,sizeof(ticket)) &&
        !memcmp(saved,fixture->ui.stack,sizeof(*saved)));
    fixture->busy_at=0;
    CHECK(complete_child(TT_OK,3,body)==TT_OK && fixture->ui.stack->depth==2u && fixture->child_requests==1u);

    /* BUSY at the presentation proof rolls back a tentative navigation and
     * preserves the child ticket; no deferred action is automatically replayed. */
    reset();open_panel();fixture->ui.stack->validate_state=validate_state;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
    ticket=fixture->ui.pending;serial=fixture->ui.serial;voices=fixture->voices;
    memcpy(saved,fixture->ui.stack,sizeof(*saved));fixture->busy_at=fixture->state_calls+5u;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT)==TT_PENDING && fixture->voices==voices &&
        fixture->ui.serial==serial && !memcmp(&ticket,&fixture->ui.pending,sizeof(ticket)) &&
        !memcmp(saved,fixture->ui.stack,sizeof(*saved)));
    fixture->busy_at=0;
    CHECK(complete_child(TT_OK,3,body)==TT_OK && fixture->child_requests==1u);

    /* Last-layer close is independent of a busy frame, but origin has its
     * own fresh proof. Busy origin closes without returned or deferred replay. */
    reset();open_panel();fixture->ui.stack->validate_state=validate_state;fixture->busy_id=1u;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_PENDING && !tt_ui_active(&fixture->ui) &&
        !fixture->returns && !fixture->ui.last.returned && !fixture->ui.last.invalidated &&
        !wcscmp(fixture->speech,L"Zamknięto podpowiedź; nie potwierdzono powrotu"));
    fixture->busy_id=0;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_REPEAT)==TT_CLOSED && !fixture->returns && fixture->root_requests==1u);
    reset();open_panel();fixture->ui.stack->validate_state=validate_state;fixture->busy_id=2u;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_ESCAPE)==TT_CLOSED && !tt_ui_active(&fixture->ui) &&
        fixture->returns==1u && fixture->ui.last.returned);
    reset();open_panel();fixture->ui.stack->validate_state=validate_state;fixture->stale_id=2u;
    CHECK(tt_ui_step(&fixture->ui,TT_UI_REPEAT)==TT_STALE && !tt_ui_active(&fixture->ui) &&
        fixture->ui.last.invalidated && !tt_ui_pending(&fixture->ui));

    /* Terminal refusals retire an actor's ticket even if parent validation
     * is currently BUSY. They speak only the refusal, preserving the parent. */
    static const TtResult failures[]={TT_TIMEOUT,TT_STALE,TT_UNSUPPORTED,TT_UNSTABLE};
    for(unsigned i=0;i<sizeof(failures)/sizeof(failures[0]);++i) {
        reset();open_panel();fixture->ui.stack->validate_state=validate_state;
        CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
        CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
        memcpy(saved,fixture->ui.stack,sizeof(*saved));fixture->busy_id=2u;
        unsigned calls=fixture->state_calls;
        CHECK(complete_child(failures[i],3,NULL)==failures[i] && !tt_ui_pending(&fixture->ui) &&
            !memcmp(saved,fixture->ui.stack,sizeof(*saved)) && fixture->state_calls==calls &&
            !fixture->ui.last.opened && !fixture->ui.last.invalidated && !fixture->ui.last.returned);
    }
    /* Active OPEN follows the repeat path, but a changed/invalid parent must
     * also retire its pending child instead of leaving an actorless ticket. */
    for(unsigned invalid=0;invalid<2u;++invalid) {
        reset();open_panel();fixture->ui.stack->validate_state=validate_state;
        CHECK(tt_ui_step(&fixture->ui,TT_UI_NEXT_AREA)==TT_OK);
        CHECK(tt_ui_step(&fixture->ui,TT_UI_ENTER)==TT_PENDING);
        if(invalid)fixture->ui.stack->frames[0].document.fragment_count=0;
        else fixture->stale_id=2u;
        CHECK(tt_ui_step(&fixture->ui,TT_UI_OPEN)==(invalid?TT_INVALID:TT_STALE) &&
            !tt_ui_active(&fixture->ui) && !tt_ui_pending(&fixture->ui) &&
            fixture->ui.last.invalidated && fixture->child_requests==1u && fixture->root_requests==1u);
        voices=fixture->voices;
        CHECK(complete_child(TT_OK,3,body)==TT_STALE && fixture->voices==voices && !tt_ui_active(&fixture->ui));
    }
    memset(saved,0,sizeof(*saved));free(saved);
}
int main(void) {
    fixture=calloc(1,sizeof(*fixture));if(!fixture)return 2;
    navigation_and_nested();failed_reads_and_freshness();pending_cancel_and_late_completion();speech_and_inline_providers();
    timeout_preserves_panel_state();unstable_observation_preserves_parent();
    deferred_return_after_last_close();busy_validation_and_publication();
    tt_ui_destroy(&fixture->ui);free(fixture);
    printf("tooltip_controller_selftest: %u passed, %u failed\n",passed,failed);return failed?1:0;
}
