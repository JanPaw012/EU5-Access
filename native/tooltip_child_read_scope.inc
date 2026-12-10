#ifndef EU5ACCESS_TOOLTIP_CHILD_READ_SCOPE
#define EU5ACCESS_TOOLTIP_CHILD_READ_SCOPE
/* Include after tooltip_controller.inc. The caller owns the complete UI
 * lease and guarantees that request_child ONLY stages resident identities;
 * it must not send input, post transport, wait, call the game or speak.
 * Run Enter or completion once on a provisional stack. The boundary
 * owns fresh source proof/final2. No provisional mutation or speech survives
 * a failed boundary. Actual speech and dispatch happen outside this helper's
 * read sample. No body, header or caption is logged. */
typedef BOOL (*TtcReadBoundary)(void *,BOOL (*)(void *),void *);
typedef TtResult (*TtcReadOperation)(TtUi *,void *);
enum {TTC_SPEECH_LIMIT=3u};
typedef struct TtcReadOutcome {BOOL committed;unsigned samples,speeches;TtResult computed;} TtcReadOutcome;
typedef struct TtcReadTxn {
    TtUi *ui;TtUi before;TtStack *stack;
    TtcReadOutcome outcome;
    TtcReadOperation operation;void *operation_context;
    unsigned speech_limit;
    WCHAR speech[TTC_SPEECH_LIMIT][TT_TEXT_CAPACITY];BOOL interrupt[TTC_SPEECH_LIMIT];
} TtcReadTxn;
static BOOL ttc_validate(const TtToken *token,void *opaque) {
    TtcReadTxn *t=opaque;
    return t->before.callbacks.validate(token,t->before.context);
}
static TtResult ttc_no_root(const TtUiTicket *ticket,void *opaque) {
    (void)ticket;(void)opaque;return TT_UNSUPPORTED;
}
static TtResult ttc_no_return(const TtOrigin *origin,void *opaque) {
    (void)origin;(void)opaque;return TT_UNSUPPORTED;
}
static TtResult ttc_stage_child(const TtUiTicket *ticket,const TtToken *parent,
                                 const WCHAR *header,const WCHAR *caption,void *opaque) {
    TtcReadTxn *t=opaque;
    return t->before.callbacks.request_child?
        t->before.callbacks.request_child(ticket,parent,header,caption,t->before.context):TT_UNSUPPORTED;
}
static BOOL ttc_queue_speech(const WCHAR *text,BOOL interrupt,void *opaque) {
    TtcReadTxn *t=opaque;unsigned n=0;
    if(!text || t->outcome.speeches>=t->speech_limit)return FALSE;
    while(n<TT_TEXT_CAPACITY && text[n])++n;
    if(n==TT_TEXT_CAPACITY)return FALSE;
    unsigned i=t->outcome.speeches++;
    wmemcpy(t->speech[i],text,n+1u);t->interrupt[i]=interrupt;return TRUE;
}
static BOOL ttc_sample(void *opaque) {
    TtcReadTxn *t=opaque;
    if(++t->outcome.samples!=1u)return FALSE;
    t->outcome.computed=t->operation(t->ui,t->operation_context);
    /* A stable refusal is a computed result too. Final2 must still decide
     * whether the observed failure was coherent before committing it. */
    return TRUE;
}
static TtResult ttc_read_operation(TtUi *ui,TtcReadBoundary boundary,void *owner,
                                    TtcReadOperation operation,void *context,
                                    unsigned speech_limit,BOOL stage_child,TtcReadOutcome *out) {
    if(out){ZeroMemory(out,sizeof(*out));out->computed=TT_INVALID;}
    if(!ui || !ui->stack || !ui->scratch || !boundary || !operation || !out ||
       ui->stack->depth>TT_STACK_LIMIT || !speech_limit || speech_limit>TTC_SPEECH_LIMIT)return TT_INVALID;
    TtcReadTxn *t=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*t));
    if(!t)return TT_LIMIT;
    t->stack=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*t->stack));
    if(!t->stack){SecureZeroMemory(t,sizeof(*t));HeapFree(GetProcessHeap(),0,t);return TT_LIMIT;}
    t->ui=ui;t->before=*ui;*t->stack=*ui->stack;t->outcome.computed=TT_INVALID;
    t->operation=operation;t->operation_context=context;t->speech_limit=speech_limit;
    BOOL committed=FALSE;TtResult result=TT_INVALID;
    ui->stack=t->stack;ui->context=t;
    ui->callbacks=(TtUiCallbacks){ttc_validate,ttc_no_root,stage_child?ttc_stage_child:NULL,
        ttc_queue_speech,ttc_no_return};
    __try {
        committed=boundary(owner,ttc_sample,t) && t->outcome.samples==1u;
        if(committed) {
            *t->before.stack=*t->stack;
            ui->stack=t->before.stack;ui->callbacks=t->before.callbacks;ui->context=t->before.context;
            result=t->outcome.computed;
        } else {
            *ui=t->before;
            SecureZeroMemory(ui->scratch->header,sizeof(ui->scratch->header));
            SecureZeroMemory(ui->scratch->caption,sizeof(ui->scratch->caption));
            result=TT_UNSTABLE;
        }
        t->outcome.committed=committed;*out=t->outcome;
        /* No boundary or memo may remain active here. The caller's normal
         * private speech callback retains live focus/deadline checks. */
        for(unsigned i=0;committed && i<t->outcome.speeches;++i) {
            ui->last.speech_accepted=ui->callbacks.speak_private(t->speech[i],t->interrupt[i],ui->context);
            if(!ui->last.speech_accepted){result=TT_SPEECH_FAILED;break;}
        }
    } __finally {
        if(!committed)*ui=t->before;
        else {ui->stack=t->before.stack;ui->callbacks=t->before.callbacks;ui->context=t->before.context;}
        SecureZeroMemory(t->stack,sizeof(*t->stack));HeapFree(GetProcessHeap(),0,t->stack);
        SecureZeroMemory(t,sizeof(*t));HeapFree(GetProcessHeap(),0,t);
    }
    return result;
}
static TtResult ttc_enter_operation(TtUi *ui,void *opaque) {
    (void)opaque;return tt_ui_step(ui,TT_UI_ENTER);
}
static TtResult ttc_read_enter(TtUi *ui,TtcReadBoundary boundary,void *owner,TtcReadOutcome *out) {
    if(out){ZeroMemory(out,sizeof(*out));out->computed=TT_INVALID;}
    if(!ui || !ui->stack || !ui->stack->depth || ui->stack->depth>TT_STACK_LIMIT ||
       tt_ui_pending(ui) || ui->stack->frames[ui->stack->depth-1u].area!=TT_AREA_LINKS)return TT_INVALID;
    return ttc_read_operation(ui,boundary,owner,ttc_enter_operation,NULL,1u,TRUE,out);
}
/* Only local movement/reading. Opening, child requests, return and invalidate
 * have their own contracts; none can be reached through this entry point. */
static BOOL ttc_read_key_allowed(const TtUi *ui,TtUiAction action) {
    if(!ui || !ui->stack || !ui->stack->depth || ui->stack->depth>TT_STACK_LIMIT)return FALSE;
    if(action==TT_UI_ENTER)return ui->stack->frames[ui->stack->depth-1u].area==TT_AREA_CONTENT;
    return action==TT_UI_PREVIOUS || action==TT_UI_NEXT || action==TT_UI_FIRST || action==TT_UI_LAST ||
        action==TT_UI_NEXT_AREA || action==TT_UI_PREVIOUS_AREA || action==TT_UI_REPEAT;
}
static TtResult ttc_key_operation(TtUi *ui,void *opaque) {return tt_ui_step(ui,*(const TtUiAction *)opaque);}
static TtResult ttc_read_key(TtUi *ui,TtUiAction action,TtcReadBoundary boundary,void *owner,TtcReadOutcome *out) {
    if(out){ZeroMemory(out,sizeof(*out));out->computed=TT_INVALID;}
    if(!ttc_read_key_allowed(ui,action))return TT_INVALID;
    return ttc_read_operation(ui,boundary,owner,ttc_key_operation,&action,2u,FALSE,out);
}
/* Completion is pure controller work: preflight, parse, stack proofs and
 * three announcements. No provider request or return callback can run here.
 * Keep even the preflight in the same scope; final2 precedes stack commit,
 * and the buffered speech is delivered only after the scope has ended. */
typedef struct TtcCompletion {
    const TtUiTicket *ticket;const TtOrigin *origin;const TtToken *source;
    const WCHAR *title,*raw;unsigned capacity;TtResult checked;
} TtcCompletion;
static TtResult ttc_complete_operation(TtUi *ui,void *opaque) {
    TtcCompletion *c=opaque;
    memset(&ui->last,0,sizeof(ui->last));
    c->checked=c->ticket->kind==TT_UI_REQUEST_CHILD?tt_stack_check(ui->stack):
        tt_stack_validate_token(ui->stack,&c->origin->token);
    if(c->checked==TT_OK)c->checked=tt_stack_validate_token(ui->stack,c->source);
    if(c->checked==TT_PENDING)return tt_ui_validation_busy(ui);
    return c->ticket->kind==TT_UI_REQUEST_ROOT?
        tt_ui_complete_root(ui,c->ticket,c->checked,c->origin,c->source,c->title,c->raw,c->capacity):
        tt_ui_complete_child(ui,c->ticket,c->checked,c->source,c->title,c->raw,c->capacity);
}
static TtResult ttc_read_complete(TtUi *ui,TtcReadBoundary boundary,void *owner,
                                   TtcCompletion *completion,TtcReadOutcome *out) {
    if(out){ZeroMemory(out,sizeof(*out));out->computed=TT_INVALID;}
    if(!ui || !completion || !completion->ticket || !completion->source ||
       !completion->title || !completion->raw ||
       (completion->ticket->kind!=TT_UI_REQUEST_ROOT && completion->ticket->kind!=TT_UI_REQUEST_CHILD) ||
       (completion->ticket->kind==TT_UI_REQUEST_ROOT && !completion->origin) ||
       !tt_ui_ticket_matches(ui,completion->ticket,completion->ticket->kind))return TT_INVALID;
    completion->checked=TT_INVALID;
    return ttc_read_operation(ui,boundary,owner,ttc_complete_operation,completion,TTC_SPEECH_LIMIT,FALSE,out);
}
#endif
