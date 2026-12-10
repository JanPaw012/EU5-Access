/* Pure tooltip grammar, deferred-resolution ticket and navigation fixtures.
 * Known markup spellings come from map_country_public_text and the measured
 * ROWLIST warning. Synthetic types prove no body/getter whitelist is embedded;
 * none of these fixtures is runtime or NVDA evidence. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "tooltip_document.c"
#define FMT L"\x0015"
#define RESET FMT L"!"
#define CHECK(condition) do {if(condition)++passed;else {++failed;fprintf(stderr,"FAIL line %u: %s\n",(unsigned)__LINE__,#condition);}} while(0)
static unsigned passed,failed;
static TtDocument *doc;
static TtStack *stack;
static WCHAR raw[TT_TEXT_CAPACITY+1u],copied[TT_TEXT_CAPACITY];
typedef struct {unsigned stale_id,calls,fail_at,busy_id,busy_at;} Validation;
static Validation validation;
static TtToken token(unsigned id) {TtToken t={{id,123u,456u,789u}};return t;}
static BOOL validate(const TtToken *t,void *context) {
    Validation *v=(Validation *)context;++v->calls;
    return t->value[0] && t->value[0]!=v->stale_id && (!v->fail_at || v->calls<v->fail_at);
}
static TtValidation validate_state(const TtToken *t,void *context) {
    Validation *v=context;
    if(!validate(t,context))return TT_VALIDATION_CHANGED;
    return t->value[0]==v->busy_id || (v->busy_at && v->calls>=v->busy_at)?
        TT_VALIDATION_BUSY:TT_VALIDATION_CURRENT;
}
static TtResult parse(const WCHAR *text) {
    return tt_document_parse(doc,text,(unsigned)wcslen(text)+1u);
}
static BOOL empty_document(void) {
    const unsigned char *p=(const unsigned char *)doc;
    for(unsigned i=0;i<sizeof(*doc);++i)if(p[i])return FALSE;
    return TRUE;
}
static void character_name_style_fixtures(void) {
    /* Own substitutions in the resource-backed Character name family.
     * Styling must preserve the visible link caption and all resolver bytes;
     * this parser fixture does not resolve a character or open a tooltip. */
    const WCHAR *name=L"Jan III Próbny, senior";
    const WCHAR *ruler=L"Władca: " FMT L"TOOLTIP:CHARACTER,42 " FMT L"L; "
        FMT L"character_name Jan" RESET L" " FMT L"regnal_name III" RESET L" "
        FMT L"lastname Próbny" RESET FMT L"suffix_name , senior" RESET RESET RESET
        L"\r\nZwykłe słowa: regnal_name lastname suffix_name.";
    CHECK(parse(ruler)==TT_OK && !wcscmp(doc->raw,ruler));
    CHECK(doc->link_count==1u && doc->fragment_count==2u &&
        !wcscmp(doc->text,L"Władca: Jan III Próbny, senior\r\nZwykłe słowa: regnal_name lastname suffix_name."));
    CHECK(tt_document_copy_caption(doc,0u,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,name));
    CHECK(tt_document_copy_type(doc,0u,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"CHARACTER"));
    CHECK(tt_document_copy_target(doc,0u,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"42"));
    CHECK(tt_document_copy_header(doc,0u,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"CHARACTER,42"));
    CHECK(tt_document_copy_fragment(doc,1u,copied,TT_TEXT_CAPACITY)==TT_OK &&
        !wcscmp(copied,L"Zwykłe słowa: regnal_name lastname suffix_name."));
    CHECK(tt_document_parse(doc,doc->raw,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(doc->raw,ruler));
    CHECK(tt_document_copy_caption(doc,0u,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,name));
    CHECK(parse(L"#TOOLTIP:CHARACTER,42 #L; #character_name Jan#! #regnal_name III#! "
        L"#lastname Próbny#!#suffix_name , senior#!#!#!")==TT_OK);
    CHECK(tt_document_copy_caption(doc,0u,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,name));
    CHECK(tt_document_copy_header(doc,0u,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"CHARACTER,42"));
    CHECK(parse(FMT L"TOOLTIP:CHARACTER,42 " FMT L"character_name " FMT L"regnal_name III" RESET L" "
        FMT L"lastname Próbny" RESET FMT L"suffix_name , senior" RESET RESET RESET)==TT_OK);
    CHECK(tt_document_copy_caption(doc,0u,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"III Próbny, senior"));
    const WCHAR *malformed[]={L"#regnal_name",L"#lastname",L"#suffix_name",
        L"#TOOLTIP:CHARACTER,42 #regnal_name III#!",FMT L"lastname Próbny#!",
        L"#TOOLTIP:CHARACTER,42 #suffix_name senior#!#!#!"};
    for(unsigned i=0u;i<sizeof(malformed)/sizeof(malformed[0]);++i) {
        CHECK(parse(malformed[i])==TT_MALFORMED);CHECK(empty_document());
    }
    const WCHAR *unsupported[]={L"#regnal_names III#!",FMT L"lastname_extra Próbny" RESET,
        L"#SUFFIX_NAME senior#!",L"#prefix_name Niepotwierdzony#!"};
    for(unsigned i=0u;i<sizeof(unsupported)/sizeof(unsupported[0]);++i) {
        CHECK(parse(unsupported[i])==TT_UNSUPPORTED);CHECK(empty_document());
    }
}
static void parser_fixtures(void) {
    const WCHAR *plain=L"Nagłówek\r\n\r\nZwykłe słowo italic; #42.\nOstatni akapit";
    CHECK(parse(plain)==TT_OK);CHECK(!wcscmp(doc->text,plain));
    CHECK(doc->fragment_count==4u && !doc->link_count);
    CHECK(tt_document_copy_fragment(doc,1,copied,TT_TEXT_CAPACITY)==TT_OK && !copied[0]);
    CHECK(tt_document_copy_fragment(doc,2,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"Zwykłe słowo italic; #42."));
    CHECK(tt_document_copy_caption(doc,0,copied,TT_TEXT_CAPACITY)==TT_NO_LINKS && !copied[0]);
    CHECK(tt_document_copy_fragment(doc,3,copied,4)==TT_LIMIT && !copied[0]);
    CHECK(parse(L"#T Nagłówek#!\n\n#italic Pełny tekst#!")==TT_OK);
    CHECK(!wcscmp(doc->text,L"Nagłówek\n\nPełny tekst") && doc->fragment_count==3u);
    CHECK(parse(FMT L"W " FMT L"italic Tekst" RESET RESET)==TT_OK && !wcscmp(doc->text,L"Tekst"));
    /* Own text exercises installed style aliases, nesting and exact tokens;
     * no localization/game body is copied into these fixtures. */
    CHECK(parse(L"#tooltip_heading #bold Nagłówek#!#!\n\n#instruction Klawisz#! / #warning Ostrzeżenie#!")==TT_OK);
    CHECK(!wcscmp(doc->text,L"Nagłówek\n\nKlawisz / Ostrzeżenie") && doc->fragment_count==3u);
    CHECK(parse(FMT L"tooltip_subheading Podtytuł" RESET L"\n" FMT L"positive_value Dodatnia" RESET
                L" / " FMT L"negative_value Ujemna" RESET L" / " FMT L"zero_value Zero" RESET)==TT_OK);
    CHECK(!wcscmp(doc->text,L"Podtytuł\nDodatnia / Ujemna / Zero"));
    CHECK(parse(L"#G Zielony#! #R Czerwony#! #Y Żółty#! #I Instrukcja#! #X Błąd#!\n"
                L"#V Wartość#! #N Minus#! #P Plus#! #Z Zero#! #S Śródtytuł#! #D Diagnostyka#!")==TT_OK);
    CHECK(!wcscmp(doc->text,L"Zielony Czerwony Żółty Instrukcja Błąd\nWartość Minus Plus Zero Śródtytuł Diagnostyka"));
    CHECK(parse(FMT L"value #bold Treść#!" RESET L"; #debug Dane#!; #editor_formatting Edytor#!")==TT_OK);
    CHECK(!wcscmp(doc->text,L"Treść; Dane; Edytor"));
    CHECK(parse(L"Zwykłe słowa bold warning tooltip_heading; #42.")==TT_OK);
    CHECK(!wcscmp(doc->text,L"Zwykłe słowa bold warning tooltip_heading; #42."));
    CHECK(parse(FMT L"TOOLTIP:GAME_CONCEPT,action " FMT L"L; Działanie" RESET RESET
                L" oraz #TOOLTIP:SYNTHETIC_FUTURE,203.key #L; #italic Inna nazwa#!#!#!")==TT_OK);
    CHECK(doc->link_count==2u && !wcscmp(doc->text,L"Działanie oraz Inna nazwa"));
    CHECK(tt_document_copy_caption(doc,1,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"Inna nazwa"));
    CHECK(tt_document_copy_type(doc,1,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"SYNTHETIC_FUTURE"));
    CHECK(tt_document_copy_target(doc,1,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"203.key"));
    CHECK(tt_document_copy_header(doc,1,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"SYNTHETIC_FUTURE,203.key"));
    CHECK(tt_document_parse(doc,doc->raw,TT_TEXT_CAPACITY)==TT_OK && doc->link_count==2u);
    CHECK(parse(L"#TOOLTIP:OUTER,first Zewnętrzny #TOOLTIP:INNER,second wewnętrzny#!#!")==TT_OK);
    CHECK(doc->link_count==2u);
    CHECK(tt_document_copy_caption(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"Zewnętrzny wewnętrzny"));
    CHECK(tt_document_copy_caption(doc,1,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"wewnętrzny"));
    CHECK(tt_document_copy_type(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"OUTER"));
    CHECK(parse(FMT L"TOOLTIP:ROWLIST,QUJDRA== " FMT L"L problemy" RESET RESET)==TT_OK);
    CHECK(tt_document_copy_target(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"QUJDRA=="));
    const WCHAR *compound=L"#TOOLTIP:TYPE,a|TYPE,b,override,extra Nazwa#!";
    CHECK(parse(compound)==TT_OK && !wcscmp(doc->raw,compound));
    CHECK(tt_document_copy_header(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"TYPE,a|TYPE,b,override,extra"));
    CHECK(tt_document_copy_type(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"TYPE"));
    CHECK(tt_document_copy_target(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"a"));
    CHECK(tt_document_copy_header(doc,0,copied,8u)==TT_LIMIT && !copied[0]);
    CHECK(parse(FMT L"TOOLTIP:TYPE,target,override Nazwa" RESET)==TT_OK);
    CHECK(tt_document_copy_header(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"TYPE,target,override"));
    CHECK(parse(L"#TOOLTIP:MixedCase_type,a|lower_case,b Nazwa#!")==TT_OK);
    CHECK(tt_document_copy_header(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"MixedCase_type,a|lower_case,b"));
    CHECK(parse(L"#TOOLTIP:DATA,QUJDRA== Nazwa#!")==TT_OK);
    CHECK(tt_document_copy_header(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"DATA,QUJDRA=="));
    CHECK(parse(L"#TOOLTIP:TYPE,,explicit_template Nazwa#!")==TT_OK);
    CHECK(tt_document_copy_header(doc,0,copied,TT_TEXT_CAPACITY)==TT_OK && !wcscmp(copied,L"TYPE,,explicit_template"));
    CHECK(parse(L"#TOOLTIP:GAME_CONCEPT,action A#! i #TOOLTIP:GAME_CONCEPT,action A#!")==TT_OK && doc->link_count==2u);
    CHECK(parse(L"#TOOLTIP:GAME_CONCEPT,action Treść#!\n\n")==TT_OK && doc->fragment_count==3u);
    CHECK(parse(L"Znak \xD83D\xDE00")==TT_OK && doc->text_length==7u);
    const WCHAR *malformed[]={
        FMT L"TOOLTIP:GAME_CONCEPT,action " FMT L"L; treść" RESET,
        FMT L"TOOLTIP:GAME_CONCEPT,action treść#!",
        L"Widoczna treść #!",L"#italic treść",L"#bold",FMT L"tooltip_heading Nazwa",L"#warning treść",L"#TOOLTIP:,key treść#!",
        L"#TOOLTIP:9invalid,key treść#!",L"#TOOLTIP:GAME_CONCEPT, treść#!",
        L"#TOOLTIP:GAME_CONCEPT,key\tTreść#!",L"#TOOLTIP:GAME_CONCEPT,key ",
        L"#TOOLTIP:GAME_CONCEPT,key #italic  #!#!",L"#TOOLTIP:GAME_CONCEPT,key#bad Treść#!",
        L"\xD800",L"Znak \xDC00",FMT L"TOOLTIP:GAME_CONCEPT,\xD800 Treść" RESET
    };
    for(unsigned i=0;i<sizeof(malformed)/sizeof(malformed[0]);++i) {
        CHECK(parse(malformed[i])==TT_MALFORMED);CHECK(empty_document());
    }
    const WCHAR *unsupported[]={
        L"Treść #unknown_style słowo#!",FMT L"unknown_style słowo" RESET,
        L"#bold_extra Słowo#!",FMT L"warning_extra Słowo" RESET,L"#BOLD Słowo#!",
        L"#header Słowo#!",L"#highlight Słowo#!",L"#bold; Słowo#!",
        FMT L"?",L"Tekst\x0016power!",L"Tekst @power!",L"Tekst\x0001",L"#TOOLTIP_URL:https://example.invalid treść#!"
    };
    for(unsigned i=0;i<sizeof(unsupported)/sizeof(unsupported[0]);++i) {
        CHECK(parse(unsupported[i])==TT_UNSUPPORTED);CHECK(empty_document());
    }
    CHECK(parse(L"")==TT_EMPTY && empty_document());
    CHECK(parse(L" \n\t ")==TT_EMPTY && empty_document());
    CHECK(tt_document_parse(doc,NULL,1)==TT_INVALID && empty_document());
    CHECK(tt_document_parse(NULL,L"Tekst",6)==TT_INVALID);
    WCHAR no_nul[3]={L'A',L'B',L'C'};
    CHECK(tt_document_parse(doc,no_nul,3)==TT_LIMIT && empty_document());
}
static void limits_fixtures(void) {
    unsigned used=0;
    for(unsigned i=0;i<TT_STYLE_DEPTH;++i) {wmemcpy(raw+used,L"#italic ",8);used+=8;}
    raw[used++]=L'X';
    for(unsigned i=0;i<TT_STYLE_DEPTH;++i) {wmemcpy(raw+used,L"#!",2);used+=2;}
    raw[used]=0;CHECK(parse(raw)==TT_OK && !wcscmp(doc->text,L"X"));
    wmemmove(raw+8,raw,used+1u);wmemcpy(raw,L"#italic ",8);used+=8;
    wmemcpy(raw+used,L"#!",3);CHECK(parse(raw)==TT_LIMIT && empty_document());
    for(unsigned i=0;i<TT_FRAGMENT_LIMIT;++i){raw[i*2u]=L'X';raw[i*2u+1u]=L'\n';}
    raw[TT_FRAGMENT_LIMIT*2u-1u]=0;
    CHECK(parse(raw)==TT_OK && doc->fragment_count==TT_FRAGMENT_LIMIT);
    raw[TT_FRAGMENT_LIMIT*2u-1u]=L'\n';raw[TT_FRAGMENT_LIMIT*2u]=0;
    CHECK(parse(raw)==TT_LIMIT && empty_document());
    static const WCHAR one[]=L"#TOOLTIP:SYNTHETIC,key caption#!";
    unsigned size=(unsigned)wcslen(one);used=0;
    for(unsigned i=0;i<TT_LINK_LIMIT;++i){wmemcpy(raw+used,one,size);used+=size;}
    raw[used]=0;CHECK(parse(raw)==TT_OK && doc->link_count==TT_LINK_LIMIT);
    wmemcpy(raw+used,one,size+1u);CHECK(parse(raw)==TT_LIMIT && empty_document());
    wcscpy(raw,L"#TOOLTIP:SYNTHETIC,");used=(unsigned)wcslen(raw);
    for(unsigned i=0;i<TT_TARGET_LIMIT;++i)raw[used+i]=L'A';
    wcscpy(raw+used+TT_TARGET_LIMIT,L" caption#!");
    CHECK(parse(raw)==TT_OK && doc->links[0].target.length==TT_TARGET_LIMIT);
    wmemmove(raw+used+TT_TARGET_LIMIT+1u,raw+used+TT_TARGET_LIMIT,11u);raw[used+TT_TARGET_LIMIT]=L'A';
    CHECK(parse(raw)==TT_LIMIT && empty_document());
    wcscpy(raw,L"#TOOLTIP:X,a,");used=(unsigned)wcslen(raw);
    for(unsigned i=0;i<TT_HEADER_LIMIT-4u;++i)raw[used+i]=L'A';
    wcscpy(raw+used+TT_HEADER_LIMIT-4u,L" caption#!");
    CHECK(parse(raw)==TT_OK && doc->links[0].header.length==TT_HEADER_LIMIT);
    CHECK(tt_document_copy_header(doc,0,copied,TT_HEADER_LIMIT+1u)==TT_OK && wcslen(copied)==TT_HEADER_LIMIT);
    wmemmove(raw+used+TT_HEADER_LIMIT-3u,raw+used+TT_HEADER_LIMIT-4u,11u);raw[used+TT_HEADER_LIMIT-4u]=L'A';
    CHECK(parse(raw)==TT_LIMIT && empty_document());
    for(unsigned i=0;i<TT_TEXT_CAPACITY-1u;++i)raw[i]=L'X';raw[TT_TEXT_CAPACITY-1u]=0;
    CHECK(parse(raw)==TT_OK && doc->text_length==TT_TEXT_CAPACITY-1u);
    raw[TT_TEXT_CAPACITY-1u]=L'X';raw[TT_TEXT_CAPACITY]=0;
    CHECK(parse(raw)==TT_LIMIT && empty_document());
}
static const WCHAR body[]=L"Pierwsza linia\n\n#TOOLTIP:GAME_CONCEPT,one Pierwszy#! i #TOOLTIP:SYNTHETIC_TWO,two Drugi#!";
static TtOrigin origin;
static TtResult open_root(const WCHAR *text) {
    validation=(Validation){0};tt_stack_init(stack,validate,&validation);
    origin=(TtOrigin){token(1),2,7};TtToken source=token(2);
    return tt_stack_open(stack,&origin,&source,L"Źródłowy element",text,(unsigned)wcslen(text)+1u);
}
static TtLinkRequest request_link(void) {
    TtLinkRequest request;const TtDocument *document=NULL;const TtLink *link=NULL;
    CHECK(tt_stack_prepare_link(stack,&request,&document,&link)==TT_OK);
    CHECK(document && link);return request;
}
static TtResult push(const TtLinkRequest *request,unsigned id,const WCHAR *text) {
    TtToken source=token(id);
    return tt_stack_push(stack,request,&source,L"Podpowiedź z treści",text,(unsigned)wcslen(text)+1u);
}
static void stack_fixtures(void) {
    const TtFrame *frame=NULL;TtOrigin restored;
    CHECK(open_root(body)==TT_OK && stack->depth==1u);
    CHECK(tt_stack_move(stack,TT_MOVE_LAST)==TT_OK);
    CHECK(tt_stack_set_area(stack,TT_AREA_LINKS)==TT_OK);
    CHECK(tt_stack_move(stack,TT_MOVE_LAST)==TT_OK);
    TtLinkRequest first=request_link();
    CHECK(push(&first,3,body)==TT_OK && stack->depth==2u);
    CHECK(tt_stack_move(stack,TT_MOVE_NEXT)==TT_OK);
    CHECK(tt_stack_set_area(stack,TT_AREA_LINKS)==TT_OK);
    TtLinkRequest second=request_link();
    CHECK(push(&second,4,L"Ostatnia warstwa bez odnośników")==TT_OK && stack->depth==3u);
    CHECK(tt_stack_set_area(stack,TT_AREA_LINKS)==TT_OK);
    CHECK(tt_stack_move(stack,TT_MOVE_NEXT)==TT_NO_LINKS);
    const TtDocument *no_document=(const TtDocument *)1;const TtLink *no_link=(const TtLink *)1;TtLinkRequest no_request;
    CHECK(tt_stack_prepare_link(stack,&no_request,&no_document,&no_link)==TT_NO_LINKS && !no_document && !no_link);
    CHECK(tt_stack_pop(stack,&restored)==TT_OK && !restored.token.value[0]);
    CHECK(tt_stack_current(stack,&frame)==TT_OK && frame->area==TT_AREA_LINKS && frame->selection[0]==1u && frame->selection[1]==0u);
    CHECK(tt_stack_pop(stack,&restored)==TT_OK);
    CHECK(tt_stack_current(stack,&frame)==TT_OK && frame->area==TT_AREA_LINKS && frame->selection[0]==2u && frame->selection[1]==1u);
    CHECK(tt_stack_set_area(stack,TT_AREA_CONTENT)==TT_OK && stack->frames[0].selection[0]==2u);
    CHECK(tt_stack_pop(stack,&restored)==TT_CLOSED && !memcmp(&restored,&origin,sizeof(origin)) && !stack->depth);
    CHECK(tt_stack_current(stack,&frame)==TT_CLOSED && !frame);
    CHECK(open_root(body)==TT_OK);
    CHECK(tt_stack_open(stack,&stack->origin,&stack->frames[0].source,stack->frames[0].title,
                        stack->frames[0].document.raw,TT_TEXT_CAPACITY)==TT_OK);
    CHECK(stack->depth==1u && stack->frames[0].document.link_count==2u &&
          stack->origin.token.value[0]==1u && stack->frames[0].source.value[0]==2u);
    CHECK(open_root(body)==TT_OK);CHECK(tt_stack_set_area(stack,TT_AREA_LINKS)==TT_OK);
    first=request_link();uint64_t before=stack->serial;
    CHECK(push(&first,3,L"#italic Niedomknięte")==TT_MALFORMED && stack->depth==1u && stack->serial==before);
    CHECK(push(&first,3,L"Treść #unknown_style ukryte#!")==TT_UNSUPPORTED && stack->depth==1u && stack->serial==before);
    CHECK(tt_stack_move(stack,TT_MOVE_NEXT)==TT_OK);
    CHECK(push(&first,3,body)==TT_STALE && stack->depth==1u);
    first=request_link();validation.stale_id=3;
    CHECK(push(&first,3,body)==TT_STALE && stack->depth==1u);validation.stale_id=0;
    tt_stack_clear(stack);TtToken reopened_source=token(2);
    CHECK(tt_stack_open(stack,&origin,&reopened_source,L"Źródłowy element",body,(unsigned)wcslen(body)+1u)==TT_OK);
    CHECK(tt_stack_set_area(stack,TT_AREA_LINKS)==TT_OK);
    CHECK(push(&first,3,body)==TT_STALE && stack->depth==1u);
    first=request_link();
    CHECK(push(&first,3,body)==TT_OK);CHECK(tt_stack_set_area(stack,TT_AREA_LINKS)==TT_OK);
    second=request_link();CHECK(push(&second,4,body)==TT_OK);
    validation.stale_id=2;
    CHECK(tt_stack_current(stack,&frame)==TT_STALE && !frame && !stack->depth);
    CHECK(tt_stack_pop(stack,&restored)==TT_CLOSED && !restored.token.value[0]);
    CHECK(open_root(body)==TT_OK);validation.stale_id=1;
    restored=origin;CHECK(tt_stack_pop(stack,&restored)==TT_STALE && !restored.token.value[0] && !stack->depth);
    CHECK(open_root(body)==TT_OK);validation.fail_at=validation.calls+2u;
    CHECK(tt_stack_move(stack,TT_MOVE_NEXT)==TT_STALE && !stack->depth);
    CHECK(open_root(body)==TT_OK);
    for(unsigned i=1;i<TT_STACK_LIMIT;++i) {
        CHECK(tt_stack_set_area(stack,TT_AREA_LINKS)==TT_OK);first=request_link();
        CHECK(push(&first,i+2u,body)==TT_OK);
    }
    CHECK(tt_stack_set_area(stack,TT_AREA_LINKS)==TT_OK);first=request_link();before=stack->serial;
    CHECK(push(&first,TT_STACK_LIMIT+2u,body)==TT_LIMIT && stack->depth==TT_STACK_LIMIT && stack->serial==before);
    tt_stack_clear(stack);CHECK(!stack->depth && tt_stack_check(stack)==TT_CLOSED);
    CHECK(open_root(L"Prosta treść")==TT_OK);
    CHECK(tt_stack_move(stack,TT_MOVE_PREVIOUS)==TT_OK && stack->frames[0].selection[0]==0);
    CHECK(tt_stack_move(stack,TT_MOVE_NEXT)==TT_OK && stack->frames[0].selection[0]==0);
    CHECK(tt_stack_set_area(stack,(TtArea)7)==TT_INVALID);
    CHECK(tt_stack_move(stack,(TtMove)9)==TT_INVALID);
    CHECK(open_root(L"#italic Niedomknięte")==TT_MALFORMED && !stack->depth);
    validation=(Validation){0};tt_stack_init(stack,NULL,NULL);
    CHECK(tt_stack_check(stack)==TT_INVALID);
}
static void busy_stack_fixtures(void) {
    TtStack *saved=calloc(1,sizeof(*saved));const TtFrame *frame=NULL;
    const TtDocument *document=NULL;const TtLink *link=NULL;TtOrigin restored;
    TtToken root_source=token(2);
    CHECK(saved!=NULL);if(!saved)return;
    CHECK(open_root(body)==TT_OK);
    /* Unchanged BOOL API is still usable; tri-state is installed separately. */
    CHECK(tt_stack_validate_token(stack,&root_source)==TT_OK);
    stack->validate_state=validate_state;
    CHECK(tt_stack_set_area(stack,TT_AREA_LINKS)==TT_OK);
    TtLinkRequest ticket=request_link(),out=ticket;
    memcpy(saved,stack,sizeof(*saved));validation.busy_id=2;
    CHECK(tt_stack_validate_token(stack,&root_source)==TT_PENDING && !memcmp(stack,saved,sizeof(*saved)));
    CHECK(tt_stack_check(stack)==TT_PENDING && !memcmp(stack,saved,sizeof(*saved)));
    frame=(const TtFrame *)1;
    CHECK(tt_stack_current(stack,&frame)==TT_PENDING && !frame && !memcmp(stack,saved,sizeof(*saved)));
    CHECK(tt_stack_move(stack,TT_MOVE_NEXT)==TT_PENDING && !memcmp(stack,saved,sizeof(*saved)));
    CHECK(tt_stack_set_area(stack,TT_AREA_CONTENT)==TT_PENDING && !memcmp(stack,saved,sizeof(*saved)));
    CHECK(tt_stack_prepare_link(stack,&out,&document,&link)==TT_PENDING && !document && !link &&
        !memcmp(&out,&ticket,sizeof(out)) && !memcmp(stack,saved,sizeof(*saved)));
    CHECK(tt_stack_open(stack,&origin,&root_source,L"Nowy",L"Nowa treść",11u)==TT_PENDING &&
        !memcmp(stack,saved,sizeof(*saved)));
    CHECK(push(&ticket,3,body)==TT_PENDING && !memcmp(stack,saved,sizeof(*saved)));
    validation.busy_id=3;
    CHECK(push(&ticket,3,body)==TT_PENDING && !memcmp(stack,saved,sizeof(*saved)));
    /* BUSY only at the second proof must not overwrite a root or parsed child. */
    validation.busy_id=0;validation.busy_at=validation.calls+3u;
    CHECK(tt_stack_open(stack,&origin,&root_source,L"Nowy",L"Nowa treść",11u)==TT_PENDING &&
        !memcmp(stack,saved,sizeof(*saved)));
    validation.busy_at=validation.calls+6u;
    CHECK(push(&ticket,3,body)==TT_PENDING && !memcmp(stack,saved,sizeof(*saved)));
    validation.busy_at=0;
    CHECK(push(&ticket,3,body)==TT_OK && stack->depth==2u);
    validation.busy_id=2;uint64_t serial=stack->serial;
    CHECK(tt_stack_pop(stack,&restored)==TT_PENDING && stack->depth==1u && stack->serial!=serial &&
        !restored.token.value[0] && stack->frames[0].area==TT_AREA_LINKS &&
        stack->frames[0].selection[1]==saved->frames[0].selection[1]);
    validation.busy_id=0;
    CHECK(tt_stack_current(stack,&frame)==TT_OK && frame->source.value[0]==2u);
    CHECK(tt_stack_pop(stack,&restored)==TT_CLOSED && !memcmp(&restored,&origin,sizeof(origin)));

    CHECK(open_root(body)==TT_OK);stack->validate_state=validate_state;validation.busy_id=1;
    CHECK(tt_stack_pop(stack,&restored)==TT_PENDING && !stack->depth && !restored.token.value[0]);
    validation.busy_id=0;
    CHECK(tt_stack_pop(stack,&restored)==TT_CLOSED && !restored.token.value[0]);
    CHECK(open_root(body)==TT_OK);stack->validate_state=validate_state;validation.busy_id=2;
    CHECK(tt_stack_pop(stack,&restored)==TT_CLOSED && !stack->depth &&
        !memcmp(&restored,&origin,sizeof(origin))); /* Only origin needs returning. */

    CHECK(open_root(body)==TT_OK);stack->validate_state=validate_state;
    validation.stale_id=2;serial=stack->serial;
    CHECK(tt_stack_validate_token(stack,&root_source)==TT_STALE && stack->depth==1u && stack->serial==serial);
    CHECK(tt_stack_check(stack)==TT_STALE && !stack->depth && stack->serial!=serial);
    CHECK(open_root(body)==TT_OK);stack->validate_state=validate_state;
    validation.busy_id=2;validation.stale_id=1;
    CHECK(tt_stack_pop(stack,&restored)==TT_STALE && !stack->depth && !restored.token.value[0]);
    memset(saved,0,sizeof(*saved));free(saved);
}
int main(void) {
    doc=calloc(1,sizeof(*doc));stack=calloc(1,sizeof(*stack));
    if(!doc || !stack){fprintf(stderr,"allocation failed\n");free(doc);free(stack);return 2;}
    parser_fixtures();character_name_style_fixtures();limits_fixtures();stack_fixtures();busy_stack_fixtures();
    printf("tooltip_document_selftest: %u passed, %u failed\n",passed,failed);
    free(doc);free(stack);return failed?1:0;
}
