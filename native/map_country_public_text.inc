#ifndef EU5ACCESS_MAP_COUNTRY_PUBLIC_TEXT
#define EU5ACCESS_MAP_COUNTRY_PUBLIC_TEXT
/* Presentation only, after MPP's fresh typed public-panel proof or the exact
 * playset warning's typed public-text proof in dlc_warning_content. Never use
 * this parser for editors, account values, CountryNames or arbitrary text.
 * Public RPM: country-panel-selected-22292-20261004.txt (36 TEXT widgets).
 * The measured U+0015 styles/TOOLTIP wrappers carry visible text; their
 * metadata is not speech. Matching resets may nest, including empty styles.
 * Source country_header/multiplayer_lobby.gui and the existing NG report
 * also establish the source spelling #italic / #W / #T before conversion.
 * Unknown controls and incomplete wrappers clear the result, not the game.
 * Only @power! has an icon label: multiplayer_lobby.gui's Overview uses
 * CountryEstatesPowerTooltipChartCompact; shared/population_tooltip.gui
 * lines 538/588 bind [Estate.GetRelativePower|%2] @power!. Polish public
 * game_concepts_l_polish.yml:1035 calls estate_power "Wpływy stanowe".
 * Opis20748: country-panel-current-20748-20261004.txt:55 potwierdza L
 * bez średnika oraz poniższe typowane odnośniki w widocznym TEXT. Jedyna
 * pomijana dekoracja to nobles_estate! w domkniętej parze ESTATE/L z
 * niepustą etykietą. Nie pobieramy treści tooltipów. Inne ikony odmawiają.
 * Zawartość20748: country-panel-content-20748-20261004.txt:79/91
 * potwierdza odnośniki CULTUREGROUP/GOVTYPE z kluczami w visible TEXT.
 * No memory reads, native calls or activation. */
#define MPP_PUBLIC_TEXT_LIMIT 4096u
#define MPP_PUBLIC_STYLE_DEPTH 32u
enum {MPP_PUBLIC_STYLE_OTHER,MPP_PUBLIC_STYLE_LINK,MPP_PUBLIC_TOOLTIP,
      MPP_PUBLIC_TOOLTIP_NOBLES};

static BOOL mpp_public_decimal(const WCHAR *value,unsigned length) {
    uint32_t parsed=0;
    if(!length || length>10u) return FALSE;
    for(unsigned i=0;i<length;++i) {
        if(value[i]<L'0' || value[i]>L'9') return FALSE;
        unsigned digit=(unsigned)(value[i]-L'0');
        if(parsed>(UINT32_MAX-digit)/10u) return FALSE;
        parsed=parsed*10u+digit;
    }
    return TRUE;
}
static BOOL mpp_public_key(const WCHAR *value,unsigned length) {
    if(!length || length>96u || value[0]<L'a' || value[0]>L'z') return FALSE;
    for(unsigned i=1;i<length;++i)
        if((value[i]<L'a' || value[i]>L'z') &&
           (value[i]<L'0' || value[i]>L'9') && value[i]!=L'_') return FALSE;
    return TRUE;
}
static BOOL mpp_public_token_equal(const WCHAR *value,unsigned length,const WCHAR *known) {
    unsigned expected=(unsigned)wcslen(known);
    return length==expected && !wmemcmp(value,known,expected);
}
/* p starts immediately after # or U+0015. A space separates the complete
 * typed tooltip header from its visible body; a reset closes the wrapper. */
static BOOL mpp_public_tooltip(const WCHAR *p,unsigned available,unsigned *consumed,unsigned *kind) {
    unsigned comma=8u,end;
    if(available<10u || wmemcmp(p,L"TOOLTIP:",8)) return FALSE;
    while(comma<available && comma<40u && p[comma]!=L',') ++comma;
    if(comma==available || comma==40u || p[comma]!=L',') return FALSE;
    end=comma+1u;
    while(end<available && end-comma<=108u && p[end]!=L' ') ++end;
    if(end==available || end-comma>108u || p[end]!=L' ' || end==comma+1u) return FALSE;
    const WCHAR *type=p+8u,*target=p+comma+1u;
    unsigned type_length=comma-8u,target_length=end-comma-1u;
    BOOL valid=FALSE;
    if(mpp_public_token_equal(type,type_length,L"CHARACTER") ||
       mpp_public_token_equal(type,type_length,L"COUNTRY") ||
       mpp_public_token_equal(type,type_length,L"LOCATION") ||
       mpp_public_token_equal(type,type_length,L"COUNTRY_POPULATION") ||
       mpp_public_token_equal(type,type_length,L"COUNTRY_TAX_BASE") ||
       mpp_public_token_equal(type,type_length,L"CULTURE") ||
       mpp_public_token_equal(type,type_length,L"RELIGION")) {
        valid=mpp_public_decimal(target,target_length);
    } else if(mpp_public_token_equal(type,type_length,L"GAME_CONCEPT") ||
              mpp_public_token_equal(type,type_length,L"CULTUREGROUP") ||
              mpp_public_token_equal(type,type_length,L"GOVTYPE") ||
              mpp_public_token_equal(type,type_length,L"REGION") ||
              mpp_public_token_equal(type,type_length,L"AREA") ||
              mpp_public_token_equal(type,type_length,L"GOVERNMENT_REFORM") ||
              /* Visible UniqueContentItem.GetName wrappers measured in
               * Romańska; strip only metadata, never load tooltip bodies. */
              mpp_public_token_equal(type,type_length,L"ADVANCE_DEFINITION") ||
              mpp_public_token_equal(type,type_length,L"UNITTYPE") ||
              mpp_public_token_equal(type,type_length,L"POLICY") ||
              mpp_public_token_equal(type,type_length,L"TOWN_RIGHTS_TYPE") ||
              /* Kraj osiadły40164: eight double-stable, typed public Item
               * Name TEXTs (five interactions, three actions). Only the
               * visible caption is retained; no link/body is followed. */
              mpp_public_token_equal(type,type_length,L"COUNTRY_INTERACTION") ||
              mpp_public_token_equal(type,type_length,L"GENERIC_ACTION") ||
              /* Grec33080: double-stable Item801 Name in the visible
               * Name:Type pair; content-text-grec-33080-20261004.txt. */
              mpp_public_token_equal(type,type_length,L"HEIRSELECTION") ||
              /* Premie krajowe33080: 66 double-stable Item801 pairs;
               * exactly these further Name families failed the whitelist. */
              mpp_public_token_equal(type,type_length,L"BUILDING_TYPE") ||
              mpp_public_token_equal(type,type_length,L"DISASTER_TYPE") ||
              mpp_public_token_equal(type,type_length,L"BUREAUCRACY_TYPE") ||
              mpp_public_token_equal(type,type_length,L"CHARACTER_INTERACTION") ||
              mpp_public_token_equal(type,type_length,L"SOCIETAL_VALUE") ||
              mpp_public_token_equal(type,type_length,L"SUBJECT_TYPE") ||
              /* Prawosławie33080: 47 double-stable Item801 pairs,
               * public LAW and CABINET_ACTION Names, no tooltip body. */
              mpp_public_token_equal(type,type_length,L"LAW") ||
              mpp_public_token_equal(type,type_length,L"CABINET_ACTION") ||
              /* publicname-family-coverage-20261004.md: exact-EXE direct
               * GetName helpers and Polish/English tooltip_structs establish
               * these six source templates.
               * This is grammar evidence, not live hidden-name/GUI proof. */
              mpp_public_token_equal(type,type_length,L"LEVY_SETUP") ||
              mpp_public_token_equal(type,type_length,L"ESTATE_PRIVILEGE") ||
              mpp_public_token_equal(type,type_length,L"SITUATION") ||
              mpp_public_token_equal(type,type_length,L"FORMABLE_COUNTRY") ||
              mpp_public_token_equal(type,type_length,L"RELIGIOUS_ASPECT") ||
              mpp_public_token_equal(type,type_length,L"OMEN") ||
              mpp_public_token_equal(type,type_length,L"PROVINCE_DEFINITION")) {
        valid=mpp_public_key(target,target_length);
    } else if(mpp_public_token_equal(type,type_length,L"ESTATE")) {
        unsigned dot=0;
        while(dot<target_length && target[dot]!=L'.') ++dot;
        valid=dot<target_length && mpp_public_decimal(target,dot) &&
            mpp_public_key(target+dot+1u,target_length-dot-1u);
        if(valid && mpp_public_token_equal(target+dot+1u,target_length-dot-1u,L"nobles_estate"))
            *kind=MPP_PUBLIC_TOOLTIP_NOBLES;
    }
    if(!valid) return FALSE;
    *consumed=end+1u;return TRUE;
}
static unsigned mpp_public_style(const WCHAR *p,unsigned available) {
    /* Exact C0DB resource styles: loading_screen/gui/textformatting.gui
     * 472/482/492 define regnal_name/lastname/suffix_name as font/color/size.
     * Lobby2176 uses Character.GetNameToFit; character_names_l_polish12-14
     * supplies the name parts. These are styling only, not link targets. */
    static const WCHAR *const named[]={L"nickname ",L"character_name ",L"italic ",
        L"regnal_name ",L"lastname ",L"suffix_name "};
    for(unsigned i=0;i<sizeof(named)/sizeof(named[0]);++i) {
        unsigned count=(unsigned)wcslen(named[i]);
        if(available>=count && !wmemcmp(p,named[i],count)) return count;
    }
    if(available>=3u && (p[0]==L'L' || p[0]==L'T' || p[0]==L'e') &&
       p[1]==L';' && p[2]==L' ') return 3u;
    if(available>=2u && (p[0]==L'W' || p[0]==L'T') && p[1]==L' ') return 2u;
    return 0;
}
/* Wyłącznie zmierzona dekoracja: ikona przed jawną etykietą wewnątrz
 * ESTATE,nobles_estate -> L. Etykieta musi mieć własną, niepustą treść,
 * po niej dwa kolejne resety. Nie pomijamy nieznanej ikony ani wartości. */
static unsigned mpp_public_labelled_nobles_icon(const WCHAR *p,unsigned available) {
    static const WCHAR icon[]=L"nobles_estate!";
    unsigned icon_length=(unsigned)(sizeof(icon)/sizeof(icon[0])-1u),at;
    BOOL visible=FALSE;
    if(available<icon_length+6u || wmemcmp(p,icon,icon_length) || p[icon_length]!=L' ') return 0;
    at=icon_length+1u;
    while(at<available && p[at]!=0x15) {
        WCHAR ch=p[at++];
        if(ch<L' ' || (ch>=0x7F && ch<=0x9F) || ch==L'#') return 0;
        /* Same separatory Unicode nie stanowią widocznej etykiety. */
        if(ch!=L' ' && ch!=0xA0 && ch!=0x1680 && (ch<0x2000 || ch>0x200A) &&
           ch!=0x2028 && ch!=0x2029 && ch!=0x202F && ch!=0x205F && ch!=0x3000 && ch!=0xFEFF)
            visible=TRUE;
    }
    if(!visible || available-at<4u || p[at]!=0x15 || p[at+1u]!=L'!' ||
       p[at+2u]!=0x15 || p[at+3u]!=L'!') return 0;
    return icon_length+1u;
}
static BOOL mpp_plain_public_text_mode(WCHAR *text,unsigned capacity,BOOL omit_labelled_estate_icon) {
    WCHAR plain[MPP_PUBLIC_TEXT_LIMIT],markers[MPP_PUBLIC_STYLE_DEPTH];
    unsigned kinds[MPP_PUBLIC_STYLE_DEPTH];
    unsigned length=0,source=0,dest=0,depth=0;
    if(!text || !capacity) return FALSE;
    if(capacity>MPP_PUBLIC_TEXT_LIMIT) goto fail;
    while(length<capacity && text[length]) ++length;
    if(length==capacity) goto fail;
    /* Validate full UTF-16 before stripping anything, including headers. */
    for(unsigned i=0;i<length;++i) {
        unsigned ch=(unsigned)text[i];
        if(ch>=0xD800u && ch<=0xDBFFu) {
            if(i+1u==length || text[i+1u]<0xDC00u || text[i+1u]>0xDFFFu) goto fail;
            ++i;
        } else if(ch>=0xDC00u && ch<=0xDFFFu) goto fail;
    }
    while(source<length) {
        WCHAR marker=text[source];
        if(marker==L'#' || marker==0x15) {
            unsigned available=length-source-1u,token=0,kind=MPP_PUBLIC_STYLE_OTHER;
            const WCHAR *p=text+source+1u;
            if(available && p[0]==L'!') {
                if(!depth || markers[depth-1u]!=marker) goto fail;
                --depth;source+=2u;continue;
            }
            if(available>=8u && !wmemcmp(p,L"TOOLTIP:",8)) {
                kind=MPP_PUBLIC_TOOLTIP;
                if(!mpp_public_tooltip(p,available,&token,&kind)) goto fail;
            } else {
                token=mpp_public_style(p,available);
                /* Live Opis: dokładny U+0015L i spacja, bez średnika. */
                if(!token && marker==0x15 && available>=2u && p[0]==L'L' && p[1]==L' ') token=2u;
                if(token && p[0]==L'L' && (token==2u || token==3u)) kind=MPP_PUBLIC_STYLE_LINK;
            }
            if(token) {
                if(depth==MPP_PUBLIC_STYLE_DEPTH) goto fail;
                kinds[depth]=kind;markers[depth++]=marker;source+=token+1u;continue;
            }
            if(marker==0x15) goto fail;
            /* A source-looking unknown style is not an ordinary hash. */
            unsigned word=0;
            while(word<available && ((p[word]>=L'a' && p[word]<=L'z') ||
                  (p[word]>=L'A' && p[word]<=L'Z') || p[word]==L'_')) ++word;
            if(word && word<available && (p[word]==L' ' || p[word]==L';' || p[word]==L':')) goto fail;
            if(word==available && (mpp_public_token_equal(p,word,L"italic") ||
               mpp_public_token_equal(p,word,L"nickname") || mpp_public_token_equal(p,word,L"character_name") ||
               mpp_public_token_equal(p,word,L"regnal_name") || mpp_public_token_equal(p,word,L"lastname") ||
               mpp_public_token_equal(p,word,L"suffix_name") ||
               mpp_public_token_equal(p,word,L"W") || mpp_public_token_equal(p,word,L"T"))) goto fail;
        } else if(marker==0x16) {
            if(omit_labelled_estate_icon && depth>=2u && markers[depth-1u]==0x15 &&
               markers[depth-2u]==0x15 && kinds[depth-1u]==MPP_PUBLIC_STYLE_LINK &&
               kinds[depth-2u]==MPP_PUBLIC_TOOLTIP_NOBLES) {
                unsigned decoration=mpp_public_labelled_nobles_icon(text+source+1u,length-source-1u);
                if(decoration) {source+=decoration+1u;continue;}
            }
            static const WCHAR icon[]=L"power!",label[]=L"Wpływy stanowe";
            unsigned icon_length=(unsigned)(sizeof(icon)/sizeof(icon[0])-1u);
            unsigned label_length=(unsigned)(sizeof(label)/sizeof(label[0])-1u);
            if(length-source-1u<icon_length || wmemcmp(text+source+1u,icon,icon_length) ||
               label_length>=capacity-dest) goto fail;
            wmemcpy(plain+dest,label,label_length);dest+=label_length;
            source+=icon_length+1u;continue;
        } else if((marker<0x20 && marker!=L'\t' && marker!=L'\n' && marker!=L'\r') ||
                   (marker>=0x7F && marker<=0x9F)) goto fail;
        if(dest+1u>=capacity) goto fail;
        plain[dest++]=text[source++];
    }
    if(depth || !dest) goto fail;
    plain[dest]=0;wmemcpy(text,plain,dest+1u);return TRUE;
fail:text[0]=0;return FALSE;
}
static BOOL mpp_plain_public_text(WCHAR *text,unsigned capacity) {
    return mpp_plain_public_text_mode(text,capacity,TRUE);
}
#endif
