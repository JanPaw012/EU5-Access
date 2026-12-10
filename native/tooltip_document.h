#ifndef EU5ACCESS_TOOLTIP_DOCUMENT_H
#define EU5ACCESS_TOOLTIP_DOCUMENT_H

#include <windows.h>
#include <stdint.h>

/* Pure presentation model. No memory reads, engine calls, speech or input.
 * Only an already proven public tooltip body may be passed here. The caller
 * owns validation of GUI/model/focus, current text generation/completeness,
 * and native link resolution. Pointer equality alone is not fresh validation.
 * A syntactically valid TOOLTIP type is preserved, not declared executable.
 * Keep the stack in resident storage, not the small native hook thread stack.
 * Calls and returned pointers have one serialized owner; an adapter may lease
 * all resident state to HWND while the navigation worker is blocked/draining. */
#define TT_TEXT_CAPACITY 32768u
#define TT_FRAGMENT_LIMIT 512u
#define TT_LINK_LIMIT 128u
#define TT_STYLE_DEPTH 32u
#define TT_STACK_LIMIT 16u
#define TT_TITLE_CAPACITY 256u
#define TT_TYPE_LIMIT 96u
#define TT_TARGET_LIMIT 2048u
#define TT_HEADER_LIMIT 4096u

typedef enum {
    TT_OK, TT_EMPTY, TT_UNSUPPORTED, TT_MALFORMED, TT_LIMIT,
    TT_INVALID, TT_STALE, TT_CLOSED, TT_NO_LINKS,
    TT_NO_TOOLTIP, TT_PENDING, TT_SPEECH_FAILED, TT_TIMEOUT,
    TT_UNSTABLE /* Terminal observation refusal; does not authorize retry. */
} TtResult;
typedef enum {TT_AREA_CONTENT, TT_AREA_LINKS} TtArea;
typedef enum {TT_MOVE_PREVIOUS, TT_MOVE_NEXT, TT_MOVE_FIRST, TT_MOVE_LAST} TtMove;
typedef struct {unsigned offset, length;} TtSpan;
typedef struct {
    TtSpan header;       /* Complete exact header, excluding TOOLTIP:. */
    TtSpan type, target; /* First type/target, auxiliary only, in raw. */
    TtSpan caption;      /* Actual visible caption span in document.text. */
} TtLink;
typedef struct {
    WCHAR raw[TT_TEXT_CAPACITY];
    WCHAR text[TT_TEXT_CAPACITY]; /* Exact paragraph/line breaks preserved. */
    unsigned raw_length, text_length, fragment_count, link_count;
    TtSpan fragments[TT_FRAGMENT_LIMIT]; /* Includes empty physical lines. */
    TtLink links[TT_LINK_LIMIT]; /* Opening order, including repeated links. */
} TtDocument;
typedef struct {uint64_t value[4];} TtToken; /* Caller-defined fresh identity. */
typedef struct {TtToken token; unsigned area, selection;} TtOrigin;
typedef struct {
    TtDocument document;
    TtToken source;
    WCHAR title[TT_TITLE_CAPACITY];
    TtArea area;
    unsigned selection[2];
} TtFrame;
typedef BOOL (*TtValidate)(const TtToken *token, void *context);
typedef enum {TT_VALIDATION_CURRENT, TT_VALIDATION_BUSY, TT_VALIDATION_CHANGED} TtValidation;
typedef TtValidation (*TtValidateState)(const TtToken *token, void *context);
typedef struct {
    TtFrame frames[TT_STACK_LIMIT];
    TtOrigin origin;
    unsigned depth;
    uint64_t serial;
    TtValidate validate;
    void *validation_context;
    /* Optional tri-state adapter, installed after the unchanged init. BUSY
     * is temporary and never authorizes reading the saved presentation. */
    TtValidateState validate_state;
} TtStack;
/* A deferred resolver must return this same ticket. Navigation, replacing
 * the document or clearing the stack invalidates outstanding tickets. */
typedef struct {
    uint64_t serial;
    unsigned depth, link_index;
    TtToken parent;
} TtLinkRequest;

TtResult tt_document_parse(TtDocument *out, const WCHAR *raw, unsigned capacity);
TtResult tt_document_copy_fragment(const TtDocument *doc, unsigned index,
                                    WCHAR *out, unsigned capacity);
TtResult tt_document_copy_caption(const TtDocument *doc, unsigned index,
                                  WCHAR *out, unsigned capacity);
TtResult tt_document_copy_type(const TtDocument *doc, unsigned index,
                               WCHAR *out, unsigned capacity);
TtResult tt_document_copy_target(const TtDocument *doc, unsigned index,
                                 WCHAR *out, unsigned capacity);
TtResult tt_document_copy_header(const TtDocument *doc, unsigned index,
                                 WCHAR *out, unsigned capacity);

void tt_stack_init(TtStack *stack, TtValidate validate, void *context);
void tt_stack_clear(TtStack *stack);
/* Pure validation; never clears, changes serial or exposes saved content. */
TtResult tt_stack_validate_token(TtStack *stack, const TtToken *token);
TtResult tt_stack_check(TtStack *stack);
TtResult tt_stack_open(TtStack *stack, const TtOrigin *origin,
                        const TtToken *source, const WCHAR *title,
                        const WCHAR *raw, unsigned capacity);
TtResult tt_stack_current(TtStack *stack, const TtFrame **frame);
TtResult tt_stack_set_area(TtStack *stack, TtArea area);
TtResult tt_stack_move(TtStack *stack, TtMove move);
TtResult tt_stack_prepare_link(TtStack *stack, TtLinkRequest *request,
                               const TtDocument **document, const TtLink **link);
TtResult tt_stack_push(TtStack *stack, const TtLinkRequest *request,
                        const TtToken *source, const WCHAR *title,
                        const WCHAR *raw, unsigned capacity);
/* Escape always closes its own layer, including BUSY. TT_PENDING after pop
 * means a retained parent is busy, or the last layer closed without a fresh
 * origin (origin is zero, with no deferred return/replay). TT_CLOSED supplies
 * a freshly validated origin. TT_STALE clears every layer. */
TtResult tt_stack_pop(TtStack *stack, TtOrigin *origin);

#endif
