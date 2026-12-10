#ifndef EU5ACCESS_MAP_RULES_PRESET_TYPES
#define EU5ACCESS_MAP_RULES_PRESET_TYPES
/* Requires the current Rules view/node types; carries no private value. */
enum {MRW_RULE_WINDOW,MRW_BODY0,MRW_BODY1,MRW_HOLDER,MRW_WINDOW,MRW_WRAP,
    MRW_TITLE_HOLDER,MRW_TITLE,MRW_CONTENT,MRW_EDITOR,MRW_LIST,MRW_FOOTER,
    MRW_DELETE_BUTTON,MRW_SAVE_BUTTON,MRW_OVERWRITE_BUTTON,MRW_CLOSE_BUTTON,MRW_NODE_COUNT};
enum {MRW_OPEN=1,MRW_CLOSE,MRW_DELETE_NAME,MRW_SAVE,MRW_OVERWRITE};
typedef struct MrwLayout {
    MgrView view;
    MgrNode node[MRW_NODE_COUNT];
    uintptr_t setter,getter;
    unsigned char shown;
    BOOL loaded;
} MrwLayout;
#endif
