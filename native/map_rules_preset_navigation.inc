#ifndef EU5ACCESS_MAP_RULES_PRESET_NAVIGATION
#define EU5ACCESS_MAP_RULES_PRESET_NAVIGATION
/* Local reading positions only. Catalog membership/count comes from the
 * supplied controller's fresh model, not a guessed dropdown row. */
enum {MRWN_INFORMATION,MRWN_CATALOG,MRWN_RETURN,MRWN_AREA_COUNT};
typedef struct MrwNavigation {unsigned area,position[MRWN_AREA_COUNT];} MrwNavigation;
typedef struct MrwReadDisplay {
    WCHAR title[256],name[256];
    unsigned count,index;
    int32_t selected;
    BOOL loaded;
} MrwReadDisplay;
static BOOL mrwn_apply(const MrwNavigation *before,int action,unsigned count,MrwNavigation *out) {
    if(!before || !out || before->area>=MRWN_AREA_COUNT || count>128u)return FALSE;
    MrwNavigation next=*before;
    next.position[MRWN_INFORMATION]=next.position[MRWN_RETURN]=0u;
    unsigned catalog=count?count:1u;
    if(next.position[MRWN_CATALOG]>=catalog)next.position[MRWN_CATALOG]=catalog-1u;
    if(action==NAV_AREA_NEXT || action==NAV_AREA_PREV)
        next.area=(next.area+(action==NAV_AREA_NEXT?1u:MRWN_AREA_COUNT-1u))%MRWN_AREA_COUNT;
    unsigned size=next.area==MRWN_CATALOG?catalog:1u,*position=&next.position[next.area];
    if(action==NAV_FIRST)*position=0u;
    else if(action==NAV_LAST)*position=size-1u;
    else if(action==NAV_PREVIOUS && *position)--*position;
    else if(action==NAV_NEXT && *position+1u<size)++*position;
    *out=next;return TRUE;
}
/* This text exists only in private speech storage. No name is logged. */
static BOOL mrwn_format(const MrwNavigation *nav,const MrwReadDisplay *display,WCHAR *out,unsigned capacity) {
    if(!out || !capacity)return FALSE;out[0]=0;
    if(!nav || nav->area>=MRWN_AREA_COUNT || !display || !display->loaded || !display->title[0])return FALSE;
    int written=-1;
    if(nav->area==MRWN_INFORMATION)
        written=swprintf(out,capacity,L"%ls. Informacje. Liczba zapisanych zestawów: %u.",display->title,display->count);
    else if(nav->area==MRWN_RETURN)
        written=swprintf(out,capacity,L"Powrót do ustawień panelu Zasad gry. Enter zamyka tylko okno Zestawów.");
    else if(!display->count)
        written=swprintf(out,capacity,L"Katalog zestawów. Brak zapisanych zestawów.");
    else if(display->index<display->count && display->index==nav->position[MRWN_CATALOG] && display->name[0])
        written=swprintf(out,capacity,L"Katalog zestawów. %ls. %u z %u.%ls",display->name,display->index+1u,display->count,
            display->selected==(int32_t)display->index?L" Wybrany w grze.":L"");
    if(written<0 || (unsigned)written>=capacity){SecureZeroMemory(out,(SIZE_T)capacity*sizeof(*out));return FALSE;}
    return TRUE;
}
#endif
