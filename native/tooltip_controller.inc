#ifndef EU5ACCESS_TOOLTIP_CONTROLLER
#define EU5ACCESS_TOOLTIP_CONTROLLER
/* Pure keyboard/speech presentation controller. Native source discovery,
 * manager resolution, HWND transport, timeout and Alt+T conflict proof live
 * in the adapter. Provider callbacks never execute a normal game action.
 * One serialized owner calls this controller. An adapter may lease its entire
 * resident UI to an HWND operation while the navigation worker is blocked;
 * no controller access is allowed before that callback fully drains.
 * Providers copy ticket/header/caption; no scratch pointer is retained.
 * All speech uses the private callback and is never logged here. */
#include "tooltip_document.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef enum {
    TT_UI_OPEN, TT_UI_PREVIOUS, TT_UI_NEXT, TT_UI_FIRST, TT_UI_LAST,
    TT_UI_NEXT_AREA, TT_UI_PREVIOUS_AREA, TT_UI_ENTER, TT_UI_ESCAPE,
    TT_UI_REPEAT, TT_UI_INVALIDATE
} TtUiAction;
typedef enum {TT_UI_REQUEST_NONE, TT_UI_REQUEST_ROOT, TT_UI_REQUEST_CHILD} TtUiRequestKind;
typedef struct {uint64_t serial;TtUiRequestKind kind;TtLinkRequest link;} TtUiTicket;
typedef struct {
    TtValidate validate;
    TtResult (*request_root)(const TtUiTicket *ticket,void *context);
    TtResult (*request_child)(const TtUiTicket *ticket,const TtToken *parent,
                            const WCHAR *header,const WCHAR *caption,void *context);
    BOOL (*speak_private)(const WCHAR *text,BOOL interrupt,void *context);
    /* TT_PENDING reserves an adapter-owned return after our last layer has
     * closed. The adapter copies origin and completes/speaks it separately. */
    TtResult (*returned)(const TtOrigin *origin,void *context);
} TtUiCallbacks;
typedef struct {
    TtResult model_result;
    BOOL speech_attempted,speech_accepted,opened,returned,invalidated;
} TtUiOutcome;
typedef struct {
    WCHAR header[TT_HEADER_LIMIT+1u],caption[TT_TITLE_CAPACITY],speech[TT_TEXT_CAPACITY];
} TtUiScratch;
typedef struct {
    TtStack *stack;TtUiScratch *scratch;
    TtUiCallbacks callbacks;void *context;
    uint64_t serial;TtUiTicket pending;
    TtUiOutcome last;
} TtUi;

static inline void tt_ui_cancel_pending(TtUi *ui) {
    if(!ui)return;
    memset(&ui->pending,0,sizeof(ui->pending));
    ++ui->serial;if(!ui->serial)++ui->serial;
}
static inline BOOL tt_ui_active(const TtUi *ui) {return ui && ui->stack && ui->stack->depth;}
static inline BOOL tt_ui_pending(const TtUi *ui) {return ui && ui->pending.kind!=TT_UI_REQUEST_NONE;}
/* Initialize once before use; cancellation preserves serial across requests. */
static inline TtResult tt_ui_init(TtUi *ui,const TtUiCallbacks *callbacks,void *context) {
    if(!ui || !callbacks || !callbacks->validate || !callbacks->speak_private)return TT_INVALID;
    memset(ui,0,sizeof(*ui));ui->callbacks=*callbacks;ui->context=context;ui->serial=1;
    ui->stack=calloc(1,sizeof(*ui->stack));ui->scratch=calloc(1,sizeof(*ui->scratch));
    if(!ui->stack || !ui->scratch) {
        free(ui->stack);free(ui->scratch);ui->stack=NULL;ui->scratch=NULL;return TT_LIMIT;
    }
    tt_stack_init(ui->stack,callbacks->validate,context);return TT_OK;
}
static inline void tt_ui_destroy(TtUi *ui) {
    if(!ui)return;
    if(ui->stack){tt_stack_clear(ui->stack);free(ui->stack);}
    if(ui->scratch){memset(ui->scratch,0,sizeof(*ui->scratch));free(ui->scratch);}
    memset(ui,0,sizeof(*ui));
}
static BOOL tt_ui_say(TtUi *ui,const WCHAR *text,BOOL interrupt) {
    ui->last.speech_attempted=TRUE;
    if(!ui->callbacks.speak_private(text,interrupt,ui->context)) {
        ui->last.speech_accepted=FALSE;return FALSE;
    }
    ui->last.speech_accepted=TRUE;return TRUE;
}
static TtResult tt_ui_report(TtUi *ui,TtResult result,BOOL child) {
    const WCHAR *message=NULL;ui->last.model_result=result;
    if(result==TT_NO_TOOLTIP)message=L"Ten element nie ma podpowiedzi";
    else if(result==TT_NO_LINKS)message=L"Brak podpowiedzi w treści";
    else if(result==TT_LIMIT)message=child?L"Nie można otworzyć podpowiedzi z treści: osiągnięto limit odczytu":L"Podpowiedź przekracza limit odczytu";
    else if(result==TT_UNSUPPORTED)message=L"Nie można odczytać podpowiedzi: nieobsługiwany format lub źródło";
    else if(result==TT_STALE)message=L"Nie można odczytać podpowiedzi: źródło się zmieniło";
    else if(result==TT_UNSTABLE)message=L"Nie można potwierdzić stabilnej treści podpowiedzi";
    else if(result==TT_TIMEOUT)message=child?L"Nie udało się otworzyć podpowiedzi z treści: przekroczono limit czasu":L"Nie udało się odczytać podpowiedzi: przekroczono limit czasu";
    else if(result==TT_PENDING)message=L"Trwa odczyt podpowiedzi";
    else if(result==TT_EMPTY || result==TT_MALFORMED || result==TT_INVALID)
        message=child?L"Nie udało się otworzyć podpowiedzi z treści":L"Nie udało się odczytać podpowiedzi";
    if(message && !tt_ui_say(ui,message,TRUE))return TT_SPEECH_FAILED;
    return result;
}
static TtResult tt_ui_validation_busy(TtUi *ui) {
    ui->last.model_result=TT_PENDING;return TT_PENDING;
}
static TtResult tt_ui_current_text(TtUi *ui,BOOL announce_area,BOOL interrupt) {
    const TtFrame *frame=NULL;TtResult result=tt_stack_current(ui->stack,&frame);
    if(result!=TT_OK) {
        if(result==TT_PENDING)return tt_ui_validation_busy(ui);
        if(result==TT_STALE || result==TT_INVALID)ui->last.invalidated=TRUE;
        return tt_ui_report(ui,result,FALSE);
    }
    if(announce_area) {
        const WCHAR *area=frame->area==TT_AREA_CONTENT?L"Treść podpowiedzi":L"Podpowiedzi z treści";
        if(!tt_ui_say(ui,area,interrupt))return TT_SPEECH_FAILED;
        interrupt=FALSE;
        result=tt_stack_current(ui->stack,&frame);
        if(result!=TT_OK) {
            if(result==TT_PENDING)return tt_ui_validation_busy(ui);
            if(result==TT_STALE || result==TT_INVALID)ui->last.invalidated=TRUE;
            return tt_ui_report(ui,result,FALSE);
        }
    }
    if(frame->area==TT_AREA_LINKS && !frame->document.link_count) {
        ui->last.model_result=TT_NO_LINKS;
        return tt_ui_say(ui,L"Brak podpowiedzi w treści",interrupt)?TT_NO_LINKS:TT_SPEECH_FAILED;
    }
    if(frame->area==TT_AREA_CONTENT)
        result=tt_document_copy_fragment(&frame->document,frame->selection[0],ui->scratch->speech,TT_TEXT_CAPACITY);
    else result=tt_document_copy_caption(&frame->document,frame->selection[1],ui->scratch->speech,TT_TEXT_CAPACITY);
    if(result!=TT_OK)return tt_ui_report(ui,result,FALSE);
    ui->last.model_result=TT_OK;
    const WCHAR *text=ui->scratch->speech[0]?ui->scratch->speech:L"Pusty wiersz";
    return tt_ui_say(ui,text,interrupt)?TT_OK:TT_SPEECH_FAILED;
}
static TtResult tt_ui_announce_open(TtUi *ui) {
    const TtFrame *frame=NULL;TtResult result=tt_stack_current(ui->stack,&frame);
    if(result!=TT_OK) {
        if(result==TT_PENDING)return tt_ui_validation_busy(ui);
        if(result==TT_STALE || result==TT_INVALID)ui->last.invalidated=TRUE;
        return tt_ui_report(ui,result,FALSE);
    }
    static const WCHAR prefix[]=L"Podpowiedź: ";unsigned n=(unsigned)wcslen(prefix),title=(unsigned)wcslen(frame->title);
    if(n+title>=TT_TEXT_CAPACITY)return tt_ui_report(ui,TT_LIMIT,FALSE);
    wmemcpy(ui->scratch->speech,prefix,n);wmemcpy(ui->scratch->speech+n,frame->title,title+1u);
    if(!tt_ui_say(ui,ui->scratch->speech,TRUE))return TT_SPEECH_FAILED;
    return tt_ui_current_text(ui,TRUE,FALSE);
}
static BOOL tt_ui_ticket_matches(const TtUi *ui,const TtUiTicket *ticket,TtUiRequestKind kind) {
    return ui && ui->stack && ticket && ticket->kind==kind && ui->pending.kind==kind &&
        ticket->serial==ui->pending.serial && !memcmp(&ticket->link,&ui->pending.link,sizeof(ticket->link));
}
/* TT_NO_TOOLTIP is accepted only from a provider's fresh absence proof.
 * Empty/malformed/unsupported body is always a separate read refusal. */
static inline TtResult tt_ui_complete_root(TtUi *ui,const TtUiTicket *ticket,TtResult provider_result,
                                   const TtOrigin *origin,const TtToken *source,const WCHAR *title,
                                   const WCHAR *raw,unsigned capacity) {
    if(!tt_ui_ticket_matches(ui,ticket,TT_UI_REQUEST_ROOT))return TT_STALE;
    memset(&ui->last,0,sizeof(ui->last));
    if(provider_result!=TT_OK) {
        tt_ui_cancel_pending(ui);return tt_ui_report(ui,provider_result==TT_PENDING?TT_INVALID:provider_result,FALSE);
    }
    TtResult result=tt_stack_open(ui->stack,origin,source,title,raw,capacity);
    ui->last.model_result=result;
    if(result==TT_PENDING)return result;
    /* A busy pre-commit proof preserves the exact ticket for publication.
     * Once committed, even a busy announcement must not replay the open. */
    tt_ui_cancel_pending(ui);
    if(result!=TT_OK)return tt_ui_report(ui,result,FALSE);
    ui->last.opened=TRUE;return tt_ui_announce_open(ui);
}
static inline TtResult tt_ui_complete_child(TtUi *ui,const TtUiTicket *ticket,TtResult provider_result,
                                    const TtToken *source,const WCHAR *title,const WCHAR *raw,unsigned capacity) {
    if(!tt_ui_ticket_matches(ui,ticket,TT_UI_REQUEST_CHILD))return TT_STALE;
    TtLinkRequest link=ticket->link;
    memset(&ui->last,0,sizeof(ui->last));
    /* A terminal child refusal needs no parent-content proof. Retire it even
     * while a natural frame is busy; otherwise no actor would own the ticket. */
    if(provider_result!=TT_OK) {
        tt_ui_cancel_pending(ui);return tt_ui_report(ui,provider_result==TT_NO_TOOLTIP?TT_EMPTY:
            provider_result==TT_PENDING?TT_INVALID:provider_result,TRUE);
    }
    TtResult checked=tt_stack_check(ui->stack);
    if(checked==TT_PENDING)return tt_ui_validation_busy(ui);
    if(checked!=TT_OK) {
        tt_ui_cancel_pending(ui);ui->last.invalidated=TRUE;return tt_ui_report(ui,checked,TRUE);
    }
    TtResult result=tt_stack_push(ui->stack,&link,source,title,raw,capacity);
    ui->last.model_result=result;
    if(result==TT_PENDING)return result;
    tt_ui_cancel_pending(ui);
    if(result!=TT_OK)return tt_ui_report(ui,result,TRUE);
    ui->last.opened=TRUE;return tt_ui_announce_open(ui);
}
static TtResult tt_ui_begin_root(TtUi *ui) {
    if(!ui->callbacks.request_root)return tt_ui_report(ui,TT_UNSUPPORTED,FALSE);
    tt_ui_cancel_pending(ui);ui->pending.serial=ui->serial;ui->pending.kind=TT_UI_REQUEST_ROOT;
    TtUiTicket ticket=ui->pending;ui->last.model_result=TT_PENDING;
    TtResult result=ui->callbacks.request_root(&ticket,ui->context);
    /* An inline provider may already have completed this exact request. */
    if(!tt_ui_ticket_matches(ui,&ticket,TT_UI_REQUEST_ROOT))
        return ui->last.speech_attempted && !ui->last.speech_accepted?TT_SPEECH_FAILED:ui->last.model_result;
    if(result==TT_PENDING)return TT_PENDING;
    tt_ui_cancel_pending(ui);return tt_ui_report(ui,result==TT_OK?TT_INVALID:result,FALSE);
}
static TtResult tt_ui_begin_child(TtUi *ui) {
    if(!ui->callbacks.request_child)return tt_ui_report(ui,TT_UNSUPPORTED,TRUE);
    TtLinkRequest request;const TtDocument *document=NULL;const TtLink *link=NULL;
    TtResult result=tt_stack_prepare_link(ui->stack,&request,&document,&link);
    if(result==TT_PENDING)return tt_ui_validation_busy(ui);
    if(result!=TT_OK)return tt_ui_report(ui,result,TRUE);
    result=tt_document_copy_header(document,request.link_index,ui->scratch->header,TT_HEADER_LIMIT+1u);
    if(result==TT_OK)result=tt_document_copy_caption(document,request.link_index,ui->scratch->caption,TT_TITLE_CAPACITY);
    if(result!=TT_OK)return tt_ui_report(ui,result,TRUE);
    result=tt_stack_check(ui->stack);
    if(result==TT_PENDING)return tt_ui_validation_busy(ui);
    if(result!=TT_OK) {
        ui->last.invalidated=TRUE;return tt_ui_report(ui,result,TRUE);
    }
    tt_ui_cancel_pending(ui);ui->pending=(TtUiTicket){ui->serial,TT_UI_REQUEST_CHILD,request};
    TtUiTicket ticket=ui->pending;ui->last.model_result=TT_PENDING;
    result=ui->callbacks.request_child(&ticket,&request.parent,ui->scratch->header,ui->scratch->caption,ui->context);
    if(!tt_ui_ticket_matches(ui,&ticket,TT_UI_REQUEST_CHILD))
        return ui->last.speech_attempted && !ui->last.speech_accepted?TT_SPEECH_FAILED:ui->last.model_result;
    if(result==TT_PENDING)return TT_PENDING;
    tt_ui_cancel_pending(ui);return tt_ui_report(ui,result==TT_OK?TT_INVALID:result,TRUE);
}
static inline TtResult tt_ui_step(TtUi *ui,TtUiAction action) {
    if(!ui || !ui->stack || !ui->scratch || (unsigned)action>TT_UI_INVALIDATE)return TT_INVALID;
    memset(&ui->last,0,sizeof(ui->last));
    if(action==TT_UI_INVALIDATE) {
        tt_ui_cancel_pending(ui);tt_stack_clear(ui->stack);ui->last.invalidated=TRUE;
        ui->last.model_result=TT_STALE;return TT_STALE;
    }
    if(action==TT_UI_OPEN) {
        if(tt_ui_active(ui)) {
            TtResult result=tt_ui_current_text(ui,FALSE,TRUE);
            if(result==TT_STALE || result==TT_INVALID)tt_ui_cancel_pending(ui);
            return result;
        }
        if(tt_ui_pending(ui))return tt_ui_report(ui,TT_PENDING,FALSE);
        return tt_ui_begin_root(ui);
    }
    if(action==TT_UI_ESCAPE && !tt_ui_active(ui) && tt_ui_pending(ui)) {
        tt_ui_cancel_pending(ui);ui->last.model_result=TT_CLOSED;
        return tt_ui_say(ui,L"Anulowano odczyt podpowiedzi",TRUE)?TT_CLOSED:TT_SPEECH_FAILED;
    }
    if(!tt_ui_active(ui)) {
        if(action!=TT_UI_REPEAT)tt_ui_cancel_pending(ui);
        ui->last.model_result=TT_CLOSED;return TT_CLOSED;
    }
    /* Closing our own layer is permitted during a natural update. It never
     * publishes a busy parent or returns to an unvalidated origin. */
    if(action==TT_UI_ESCAPE) {
        tt_ui_cancel_pending(ui);
        TtOrigin origin;TtResult result=tt_stack_pop(ui->stack,&origin);ui->last.model_result=result;
        if(result==TT_OK)return tt_ui_current_text(ui,TRUE,TRUE);
        if(result==TT_PENDING) {
            if(tt_ui_active(ui))return result;
            return tt_ui_say(ui,L"Zamknięto podpowiedź; nie potwierdzono powrotu",TRUE)?result:TT_SPEECH_FAILED;
        }
        if(result!=TT_CLOSED){ui->last.invalidated=TRUE;return tt_ui_report(ui,result,FALSE);}
        result=ui->callbacks.returned?ui->callbacks.returned(&origin,ui->context):TT_UNSUPPORTED;
        if(result==TT_PENDING){ui->last.model_result=result;return result;}
        if(result!=TT_OK)return tt_ui_report(ui,result,FALSE);
        ui->last.model_result=TT_CLOSED;ui->last.returned=TRUE;
        return tt_ui_say(ui,L"Powrót do poprzedniego ekranu",TRUE)?TT_CLOSED:TT_SPEECH_FAILED;
    }
    TtResult result=tt_stack_check(ui->stack);
    if(result==TT_PENDING)return tt_ui_validation_busy(ui);
    if(result!=TT_OK) {
        tt_ui_cancel_pending(ui);ui->last.invalidated=TRUE;return tt_ui_report(ui,result,FALSE);
    }
    if(action==TT_UI_ENTER) {
        if(tt_ui_pending(ui))return tt_ui_report(ui,TT_PENDING,TRUE);
        if(ui->stack->frames[ui->stack->depth-1u].area==TT_AREA_CONTENT)
            return tt_ui_current_text(ui,FALSE,TRUE);
        return tt_ui_begin_child(ui);
    }
    if(action==TT_UI_REPEAT)return tt_ui_current_text(ui,FALSE,TRUE);
    unsigned depth=ui->stack->depth;uint64_t serial=ui->stack->serial;
    TtFrame *frame=&ui->stack->frames[depth-1u];TtArea area=frame->area;
    unsigned selected[2]={frame->selection[0],frame->selection[1]};
    if(action==TT_UI_NEXT_AREA || action==TT_UI_PREVIOUS_AREA) {
        result=tt_stack_set_area(ui->stack,area==TT_AREA_CONTENT?TT_AREA_LINKS:TT_AREA_CONTENT);
        if(result==TT_OK)result=tt_ui_current_text(ui,TRUE,TRUE);
    } else {
        TtMove move=action==TT_UI_PREVIOUS?TT_MOVE_PREVIOUS:action==TT_UI_NEXT?TT_MOVE_NEXT:
            action==TT_UI_FIRST?TT_MOVE_FIRST:TT_MOVE_LAST;
        result=tt_stack_move(ui->stack,move);
        if(result==TT_OK)result=tt_ui_current_text(ui,FALSE,TRUE);
    }
    if(result==TT_PENDING) {
        /* Navigation and completion are confined to this thread. A busy
         * presentation proof rolls back only the tentative local position;
         * the deferred native request has not been cancelled or replayed. */
        if(ui->stack->depth==depth) {
            frame=&ui->stack->frames[depth-1u];frame->area=area;
            frame->selection[0]=selected[0];frame->selection[1]=selected[1];ui->stack->serial=serial;
        }
        return tt_ui_validation_busy(ui);
    }
    tt_ui_cancel_pending(ui);
    if(result==TT_STALE || result==TT_INVALID)ui->last.invalidated=TRUE;
    if(result!=TT_OK && result!=TT_SPEECH_FAILED) {
        if(!ui->last.speech_attempted)return tt_ui_report(ui,result,FALSE);
    }
    return result;
}
#endif
