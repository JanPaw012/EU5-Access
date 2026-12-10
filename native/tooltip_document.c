#include "tooltip_document.h"
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <wchar.h>
#include <stdlib.h>

typedef struct {WCHAR marker; unsigned link;} TtStyle;
#define TT_NO_STYLE_LINK UINT_MAX

static BOOL tt_equal(const WCHAR *text,unsigned length,const WCHAR *value) {
    unsigned size=(unsigned)wcslen(value);
    return size==length && !wmemcmp(text,value,size);
}
static BOOL tt_space(WCHAR ch) {
    return ch==L' ' || ch==L'\t' || ch==L'\n' || ch==L'\r' || ch==0xA0 ||
        ch==0x1680 || (ch>=0x2000 && ch<=0x200A) || ch==0x2028 || ch==0x2029 ||
        ch==0x202F || ch==0x205F || ch==0x3000 || ch==0xFEFF;
}
static BOOL tt_visible(const WCHAR *text,unsigned length) {
    for(unsigned i=0;i<length;++i)if(!tt_space(text[i]))return TRUE;
    return FALSE;
}
/* Installed jomini/main_menu/gui/jomini/basetextformatting.gui defines the
 * aliases below and uses the bold/italic primitives. Existing measured
 * nickname/character_name/W and L;/T;/e; spellings remain supported.
 * C0DB loading_screen/gui/textformatting.gui472/482/492 additionally defines
 * regnal_name/lastname/suffix_name as styles used by the Character name
 * family, matching the public panel parser. No link grammar changes here.
 * Exact case and a complete token are required; never strip an unknown word. */
static const WCHAR *const tt_style_names[]={
    L"nickname",L"character_name",L"italic",L"bold",L"W",
    L"regnal_name",L"lastname",L"suffix_name",
    L"G",L"R",L"Y",L"instruction",L"I",L"warning",L"X",L"value",L"V",
    L"negative_value",L"positive_value",L"zero_value",L"N",L"P",L"Z",
    L"tooltip_heading",L"T",L"tooltip_subheading",L"S",L"debug",L"D",L"editor_formatting"
};
static BOOL tt_style_name(const WCHAR *p,unsigned length) {
    for(unsigned i=0;i<sizeof(tt_style_names)/sizeof(tt_style_names[0]);++i)
        if(tt_equal(p,length,tt_style_names[i]))return TRUE;
    return FALSE;
}
static unsigned tt_style_token(const WCHAR *p,unsigned available,WCHAR marker) {
    for(unsigned i=0;i<sizeof(tt_style_names)/sizeof(tt_style_names[0]);++i) {
        unsigned n=(unsigned)wcslen(tt_style_names[i]);
        if(available>n && p[n]==L' ' && !wmemcmp(p,tt_style_names[i],n))return n+1u;
    }
    if(available>=3u && (p[0]==L'L' || p[0]==L'T' || p[0]==L'e') &&
       p[1]==L';' && p[2]==L' ')return 3u;
    if(available>=2u && (p[0]==L'W' || p[0]==L'T' || (marker==0x15 && p[0]==L'L')) &&
       p[1]==L' ')return 2u;
    return 0;
}
static BOOL tt_ascii_letter(WCHAR ch) {
    return (ch>=L'a' && ch<=L'z') || (ch>=L'A' && ch<=L'Z');
}
/* Header grammar only: no per-type identity or getter is inferred here.
 * Preserve the entire manager header for its deferred resolver. Engine
 * grammar splits compound targets on |, then comma; three or more comma
 * fields can select an override/template. Never reduce these to type/target.
 * ROWLIST and DATA retain their exact serialized payloads. */
static TtResult tt_link_header(TtDocument *doc,unsigned at,unsigned *consumed,unsigned *index) {
    unsigned first=at+9u,end=first,comma=UINT_MAX;
    while(end<doc->raw_length && doc->raw[end]!=L' ') {
        WCHAR ch=doc->raw[end];
        if(ch<0x21 || (ch>=0x7F && ch<=0x9F) || tt_space(ch) || ch==L'#')return TT_MALFORMED;
        if(end-first==TT_HEADER_LIMIT)return TT_LIMIT;
        if(ch==L',' && comma==UINT_MAX)comma=end;
        ++end;
    }
    if(end==doc->raw_length || comma==UINT_MAX || comma==first || comma+1u==end)return TT_MALFORMED;
    if(comma-first>TT_TYPE_LIMIT)return TT_LIMIT;
    for(unsigned i=first;i<comma;++i) {
        WCHAR ch=doc->raw[i];
        if(!(tt_ascii_letter(ch) || ch==L'_' || (i>first && ch>=L'0' && ch<=L'9')))
            return TT_MALFORMED;
    }
    unsigned target_end=comma+1u;
    while(target_end<end && doc->raw[target_end]!=L',' && doc->raw[target_end]!=L'|')++target_end;
    if(target_end-comma-1u>TT_TARGET_LIMIT)return TT_LIMIT;
    if(target_end==comma+1u && (target_end==end || doc->raw[target_end]!=L','))return TT_MALFORMED;
    if(doc->link_count==TT_LINK_LIMIT)return TT_LIMIT;
    *index=doc->link_count++;
    TtLink *link=&doc->links[*index];
    link->header=(TtSpan){first,end-first};
    link->type=(TtSpan){first,comma-first};
    link->target=(TtSpan){comma+1u,target_end-comma-1u};
    link->caption=(TtSpan){doc->text_length,0};
    *consumed=end-at+1u;return TT_OK;
}
static TtResult tt_parse_inner(TtDocument *out,const WCHAR *raw,unsigned capacity) {
    TtStyle styles[TT_STYLE_DEPTH];unsigned depth=0,at=0;
    if(!raw || !capacity)return TT_INVALID;
    unsigned available=capacity<TT_TEXT_CAPACITY?capacity:TT_TEXT_CAPACITY;
    unsigned length=0;
    while(length<available && raw[length])++length;
    if(length==available)return TT_LIMIT;
    if(!length)return TT_EMPTY;
    /* Copy before clearing presentation fields, so in-place reparse of raw
     * (or text) cannot silently become an empty document. */
    wmemmove(out->raw,raw,length+1u);
    memset(out->raw+length+1u,0,sizeof(WCHAR)*(TT_TEXT_CAPACITY-length-1u));
    memset(out->text,0,sizeof(*out)-offsetof(TtDocument,text));
    out->raw_length=length;
    for(unsigned i=0;i<out->raw_length;++i) {
        unsigned ch=(unsigned)out->raw[i];
        if(ch>=0xD800u && ch<=0xDBFFu) {
            if(i+1u==out->raw_length || out->raw[i+1u]<0xDC00u || out->raw[i+1u]>0xDFFFu)
                return TT_MALFORMED;
            ++i;
        } else if(ch>=0xDC00u && ch<=0xDFFFu)return TT_MALFORMED;
    }
    while(at<out->raw_length) {
        WCHAR marker=out->raw[at];
        if(marker==L'#' || marker==0x15) {
            const WCHAR *p=out->raw+at+1u;unsigned left=out->raw_length-at-1u;
            if(left && p[0]==L'!') {
                if(!depth || styles[depth-1u].marker!=marker)return TT_MALFORMED;
                TtStyle close=styles[--depth];
                if(close.link!=TT_NO_STYLE_LINK) {
                    TtLink *link=&out->links[close.link];
                    link->caption.length=out->text_length-link->caption.offset;
                    if(!tt_visible(out->text+link->caption.offset,link->caption.length))return TT_MALFORMED;
                }
                at+=2u;continue;
            }
            unsigned consumed=0,link=TT_NO_STYLE_LINK;
            if(left>=8u && !wmemcmp(p,L"TOOLTIP:",8u)) {
                TtResult result=tt_link_header(out,at,&consumed,&link);
                if(result!=TT_OK)return result;
            } else {
                unsigned style=tt_style_token(p,left,marker);
                if(style)consumed=style+1u;
            }
            if(consumed) {
                if(depth==TT_STYLE_DEPTH)return TT_LIMIT;
                styles[depth++]=(TtStyle){marker,link};at+=consumed;continue;
            }
            if(marker==0x15)return TT_UNSUPPORTED;
            unsigned word=0;
            while(word<left && (tt_ascii_letter(p[word]) || p[word]==L'_'))++word;
            if(word && word<left && (p[word]==L' ' || p[word]==L';' || p[word]==L':'))return TT_UNSUPPORTED;
            if(word==left && tt_style_name(p,word))return TT_MALFORMED;
        } else if(marker==0x16)return TT_UNSUPPORTED;
        else if((marker<0x20 && marker!=L'\t' && marker!=L'\n' && marker!=L'\r') ||
                (marker>=0x7F && marker<=0x9F))return TT_UNSUPPORTED;
        else if(marker==L'@') {
            unsigned icon=at+1u;
            while(icon<out->raw_length && (tt_ascii_letter(out->raw[icon]) ||
                (out->raw[icon]>=L'0' && out->raw[icon]<=L'9') || out->raw[icon]==L'_'))++icon;
            if(icon>at+1u && icon<out->raw_length && out->raw[icon]==L'!')return TT_UNSUPPORTED;
        }
        if(out->text_length+1u==TT_TEXT_CAPACITY)return TT_LIMIT;
        out->text[out->text_length++]=out->raw[at++];
    }
    if(depth)return TT_MALFORMED;
    if(!tt_visible(out->text,out->text_length))return TT_EMPTY;
    out->text[out->text_length]=0;
    unsigned first=0;
    for(unsigned i=0;i<=out->text_length;++i) {
        WCHAR ch=out->text[i];
        if(i!=out->text_length && ch!=L'\r' && ch!=L'\n' && ch!=0x2028 && ch!=0x2029)continue;
        if(out->fragment_count==TT_FRAGMENT_LIMIT)return TT_LIMIT;
        out->fragments[out->fragment_count++]=(TtSpan){first,i-first};
        if(ch==L'\r' && i+1u<out->text_length && out->text[i+1u]==L'\n')++i;
        first=i+1u;
    }
    return TT_OK;
}
TtResult tt_document_parse(TtDocument *out,const WCHAR *raw,unsigned capacity) {
    if(!out)return TT_INVALID;
    TtResult result=tt_parse_inner(out,raw,capacity);
    if(result!=TT_OK)memset(out,0,sizeof(*out));
    return result;
}
static TtResult tt_copy_span(const WCHAR *text,unsigned length,TtSpan span,WCHAR *out,unsigned capacity) {
    if(!out || !capacity)return TT_INVALID;
    out[0]=0;
    if(!text || length>=TT_TEXT_CAPACITY || span.offset>length || span.length>length-span.offset)return TT_INVALID;
    if(span.length>=capacity)return TT_LIMIT;
    wmemcpy(out,text+span.offset,span.length);out[span.length]=0;return TT_OK;
}
TtResult tt_document_copy_fragment(const TtDocument *doc,unsigned index,WCHAR *out,unsigned capacity) {
    if(out && capacity)out[0]=0;
    if(!doc || doc->fragment_count>TT_FRAGMENT_LIMIT || index>=doc->fragment_count)return TT_INVALID;
    return tt_copy_span(doc->text,doc->text_length,doc->fragments[index],out,capacity);
}
static TtResult tt_copy_link(const TtDocument *doc,unsigned index,WCHAR *out,unsigned capacity,unsigned part) {
    if(out && capacity)out[0]=0;
    if(!doc || doc->link_count>TT_LINK_LIMIT)return TT_INVALID;
    if(!doc->link_count)return TT_NO_LINKS;
    if(index>=doc->link_count)return TT_INVALID;
    const TtLink *link=&doc->links[index];
    return part==0?tt_copy_span(doc->text,doc->text_length,link->caption,out,capacity):
        tt_copy_span(doc->raw,doc->raw_length,part==1?link->type:(part==2?link->target:link->header),out,capacity);
}
TtResult tt_document_copy_caption(const TtDocument *doc,unsigned index,WCHAR *out,unsigned capacity) {
    return tt_copy_link(doc,index,out,capacity,0);
}
TtResult tt_document_copy_type(const TtDocument *doc,unsigned index,WCHAR *out,unsigned capacity) {
    return tt_copy_link(doc,index,out,capacity,1);
}
TtResult tt_document_copy_target(const TtDocument *doc,unsigned index,WCHAR *out,unsigned capacity) {
    return tt_copy_link(doc,index,out,capacity,2);
}
TtResult tt_document_copy_header(const TtDocument *doc,unsigned index,WCHAR *out,unsigned capacity) {
    return tt_copy_link(doc,index,out,capacity,3);
}
static BOOL tt_token_equal(const TtToken *a,const TtToken *b) {
    return !memcmp(a,b,sizeof(*a));
}
static void tt_serial(TtStack *stack) {
    ++stack->serial;if(!stack->serial)++stack->serial;
}
void tt_stack_init(TtStack *stack,TtValidate validate,void *context) {
    if(!stack)return;
    memset(stack,0,sizeof(*stack));stack->validate=validate;stack->validation_context=context;stack->serial=1;
}
void tt_stack_clear(TtStack *stack) {
    if(!stack)return;
    unsigned depth=stack->depth<=TT_STACK_LIMIT?stack->depth:TT_STACK_LIMIT;
    memset(stack->frames,0,sizeof(TtFrame)*depth);memset(&stack->origin,0,sizeof(stack->origin));
    stack->depth=0;tt_serial(stack);
}
TtResult tt_stack_validate_token(TtStack *stack,const TtToken *token) {
    if(!stack || !token || (!stack->validate_state && !stack->validate))return TT_INVALID;
    if(stack->validate_state) {
        TtValidation state=stack->validate_state(token,stack->validation_context);
        return state==TT_VALIDATION_CURRENT?TT_OK:state==TT_VALIDATION_BUSY?TT_PENDING:TT_STALE;
    }
    return stack->validate(token,stack->validation_context)?TT_OK:TT_STALE;
}
static TtResult tt_validate_pair(TtStack *stack,const TtToken *a,const TtToken *b) {
    TtResult first=tt_stack_validate_token(stack,a);
    if(first!=TT_OK && first!=TT_PENDING)return first;
    TtResult second=tt_stack_validate_token(stack,b);
    if(second!=TT_OK && second!=TT_PENDING)return second;
    return first==TT_PENDING || second==TT_PENDING?TT_PENDING:TT_OK;
}
TtResult tt_stack_check(TtStack *stack) {
    if(!stack || (!stack->validate && !stack->validate_state) || stack->depth>TT_STACK_LIMIT)return TT_INVALID;
    if(!stack->depth)return TT_CLOSED;
    TtResult result=tt_stack_validate_token(stack,&stack->origin.token);
    if(result==TT_STALE)goto stale;
    if(result!=TT_OK && result!=TT_PENDING)return result;
    for(unsigned i=0;i<stack->depth;++i) {
        const TtFrame *frame=&stack->frames[i];const TtDocument *document=&frame->document;
        if((frame->area!=TT_AREA_CONTENT && frame->area!=TT_AREA_LINKS) ||
           !document->fragment_count || document->fragment_count>TT_FRAGMENT_LIMIT ||
           document->link_count>TT_LINK_LIMIT || frame->selection[0]>=document->fragment_count ||
           (document->link_count && frame->selection[1]>=document->link_count) ||
           (!document->link_count && frame->selection[1])) {
            tt_stack_clear(stack);return TT_INVALID;
        }
        TtResult checked=tt_stack_validate_token(stack,&frame->source);
        if(checked==TT_STALE)goto stale;
        if(checked!=TT_OK && checked!=TT_PENDING)return checked;
        if(checked==TT_PENDING)result=TT_PENDING;
    }
    return result;
stale:tt_stack_clear(stack);return TT_STALE;
}
static TtResult tt_frame_parse(TtFrame *frame,const TtToken *source,const WCHAR *title,
                              const WCHAR *raw,unsigned capacity) {
    if(!source || !title)return TT_INVALID;
    TtToken saved_source=*source;WCHAR saved_title[TT_TITLE_CAPACITY];
    unsigned n=0;while(n<TT_TITLE_CAPACITY && title[n])++n;
    if(n==TT_TITLE_CAPACITY)return TT_LIMIT;
    if(!tt_visible(title,n))return TT_EMPTY;
    wmemcpy(saved_title,title,n+1u);
    TtResult result=tt_document_parse(&frame->document,raw,capacity);
    if(result!=TT_OK)return result;
    frame->source=saved_source;wmemcpy(frame->title,saved_title,n+1u);
    frame->area=TT_AREA_CONTENT;frame->selection[0]=frame->selection[1]=0;return TT_OK;
}
TtResult tt_stack_open(TtStack *stack,const TtOrigin *origin,const TtToken *source,
                     const WCHAR *title,const WCHAR *raw,unsigned capacity) {
    if(!stack || (!stack->validate && !stack->validate_state) || stack->depth>TT_STACK_LIMIT || !origin || !source)return TT_INVALID;
    TtOrigin saved_origin=*origin;TtToken saved_source=*source;
    TtResult result=tt_validate_pair(stack,&saved_origin.token,&saved_source);
    if(result==TT_PENDING)return result;
    if(result!=TT_OK) {tt_stack_clear(stack);return result;}
    /* Parse off-stack: a busy second proof must leave the old document,
     * positions, serial and all outstanding resolver tickets untouched. */
    TtFrame *parsed=calloc(1,sizeof(*parsed));if(!parsed)return TT_LIMIT;
    result=tt_frame_parse(parsed,&saved_source,title,raw,capacity);
    if(result!=TT_OK) {
        memset(parsed,0,sizeof(*parsed));free(parsed);tt_stack_clear(stack);return result;
    }
    result=tt_validate_pair(stack,&saved_origin.token,&saved_source);
    if(result==TT_OK)memcpy(&stack->frames[0],parsed,sizeof(*parsed));
    memset(parsed,0,sizeof(*parsed));free(parsed);
    if(result==TT_PENDING)return result;
    if(result!=TT_OK) {tt_stack_clear(stack);return result;}
    if(stack->depth>1u)memset(&stack->frames[1],0,sizeof(TtFrame)*(stack->depth-1u));
    stack->origin=saved_origin;stack->depth=1;tt_serial(stack);return TT_OK;
}
TtResult tt_stack_current(TtStack *stack,const TtFrame **frame) {
    if(frame)*frame=NULL;
    if(!frame)return TT_INVALID;
    TtResult result=tt_stack_check(stack);if(result!=TT_OK)return result;
    *frame=&stack->frames[stack->depth-1u];return TT_OK;
}
TtResult tt_stack_set_area(TtStack *stack,TtArea area) {
    if(area!=TT_AREA_CONTENT && area!=TT_AREA_LINKS)return TT_INVALID;
    TtResult result=tt_stack_check(stack);if(result!=TT_OK)return result;
    TtFrame *frame=&stack->frames[stack->depth-1u];
    if(frame->area!=area){frame->area=area;tt_serial(stack);}
    return TT_OK;
}
TtResult tt_stack_move(TtStack *stack,TtMove move) {
    if((unsigned)move>TT_MOVE_LAST)return TT_INVALID;
    TtResult result=tt_stack_check(stack);if(result!=TT_OK)return result;
    TtFrame *frame=&stack->frames[stack->depth-1u];
    unsigned count=frame->area==TT_AREA_CONTENT?frame->document.fragment_count:frame->document.link_count;
    if(!count)return frame->area==TT_AREA_LINKS?TT_NO_LINKS:TT_INVALID;
    unsigned *selected=&frame->selection[frame->area],before=*selected;
    if(*selected>=count)return TT_INVALID;
    if(move==TT_MOVE_PREVIOUS && *selected)--*selected;
    else if(move==TT_MOVE_NEXT && *selected+1u<count)++*selected;
    else if(move==TT_MOVE_FIRST)*selected=0;
    else if(move==TT_MOVE_LAST)*selected=count-1u;
    if(before!=*selected)tt_serial(stack);return TT_OK;
}
TtResult tt_stack_prepare_link(TtStack *stack,TtLinkRequest *request,
                              const TtDocument **document,const TtLink **link) {
    if(document)*document=NULL;if(link)*link=NULL;
    if(!request || !document || !link)return TT_INVALID;
    TtResult result=tt_stack_check(stack);if(result==TT_PENDING)return result;
    memset(request,0,sizeof(*request));if(result!=TT_OK)return result;
    TtFrame *frame=&stack->frames[stack->depth-1u];
    if(frame->area!=TT_AREA_LINKS)return TT_INVALID;
    if(!frame->document.link_count)return TT_NO_LINKS;
    unsigned selected=frame->selection[TT_AREA_LINKS];
    if(selected>=frame->document.link_count)return TT_INVALID;
    *request=(TtLinkRequest){stack->serial,stack->depth,selected,frame->source};
    *document=&frame->document;*link=&frame->document.links[selected];return TT_OK;
}
TtResult tt_stack_push(TtStack *stack,const TtLinkRequest *request,const TtToken *source,
                     const WCHAR *title,const WCHAR *raw,unsigned capacity) {
    if(!request || !source)return TT_INVALID;
    TtResult result=tt_stack_check(stack);if(result!=TT_OK)return result;
    TtFrame *parent=&stack->frames[stack->depth-1u];
    if(request->serial!=stack->serial || request->depth!=stack->depth ||
       !tt_token_equal(&request->parent,&parent->source) || parent->area!=TT_AREA_LINKS ||
       request->link_index!=parent->selection[TT_AREA_LINKS] ||
       request->link_index>=parent->document.link_count)return TT_STALE;
    if(stack->depth==TT_STACK_LIMIT)return TT_LIMIT;
    result=tt_stack_validate_token(stack,source);if(result!=TT_OK)return result;
    TtFrame *child=calloc(1,sizeof(*child));if(!child)return TT_LIMIT;
    result=tt_frame_parse(child,source,title,raw,capacity);
    if(result!=TT_OK){memset(child,0,sizeof(*child));free(child);return result;}
    result=tt_stack_check(stack);
    if(result==TT_OK)result=tt_stack_validate_token(stack,source);
    if(result==TT_OK)memcpy(&stack->frames[stack->depth],child,sizeof(*child));
    memset(child,0,sizeof(*child));free(child);
    if(result!=TT_OK)return result;
    ++stack->depth;tt_serial(stack);return TT_OK;
}
TtResult tt_stack_pop(TtStack *stack,TtOrigin *origin) {
    if(origin)memset(origin,0,sizeof(*origin));
    TtResult result=tt_stack_check(stack);if(result!=TT_OK && result!=TT_PENDING)return result;
    if(stack->depth==1u) {
        result=tt_stack_validate_token(stack,&stack->origin.token);
        if(result==TT_OK && origin)*origin=stack->origin;
        tt_stack_clear(stack);
        return result==TT_OK?TT_CLOSED:result;
    }
    memset(&stack->frames[--stack->depth],0,sizeof(TtFrame));tt_serial(stack);
    return tt_stack_check(stack);
}
