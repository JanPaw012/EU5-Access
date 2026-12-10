#ifndef EU5ACCESS_NEW_GAME_INPUT
#define EU5ACCESS_NEW_GAME_INPUT
/* Osobny zakres dla świadomej aktywacji Nowej gry. Wywołujący konsumuje
 * syntetyczne down/up przed navigation_event, nie zmieniając własności
 * wcześniej przyjętych rzeczywistych klawiszy. Bez capture i efektów ubocznych. */
enum { INPUT_MODE_NEW_GAME=6, INPUT_MODE_MAP=7, INPUT_MODE_MAP_TREE=8, INPUT_MODE_MAP_CONTENT=9,
       INPUT_MODE_MAP_LIST_BUTTON=13 }; /* MAP plus Space only at List1. */
static BOOL ng_input_synthetic_block(DWORD key,BOOL injected,unsigned mode,
                                     BOOL ready,BOOL foreground,BOOL paused) {
    return injected && ready && foreground && !paused &&
        ((mode==INPUT_MODE_NEW_GAME && (key==VK_RETURN || key==VK_SPACE)) ||
         (mode==INPUT_MODE_MAP_LIST_BUTTON && (key==VK_RETURN || key==VK_SPACE)) ||
         ((mode==INPUT_MODE_MAP || mode==INPUT_MODE_MAP_TREE || mode==INPUT_MODE_MAP_CONTENT) && key==VK_RETURN));
}
#endif
