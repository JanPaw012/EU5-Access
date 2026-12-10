#ifndef EU5ACCESS_MAP_RULES_PRESET_READ
#define EU5ACCESS_MAP_RULES_PRESET_READ
#include "map_rules_preset_navigation.inc"
/* Private speech reader of the known public title and ONE exact catalog
 * member. No editor, draft, selection, getter or native event is touched.
 * One dependency scope owns source-before, two text samples, source-after
 * and both raw final passes. This is not a surface/activation permission. */
static BOOL mrw_display_sample(const MrwSource *source,const MrwNavigation *nav,MrwReadDisplay *out) {
    if(!out)return FALSE;SecureZeroMemory(out,sizeof(*out));
    if(!source || !source->loaded || !source->layout.loaded || !source->layout.shown ||
       !nav || nav->area>=MRWN_AREA_COUNT)return FALSE;
    const MrwLayout *layout=&source->layout;LoadGameVector catalog={0};uintptr_t member=0;
    if(!mrw_modal_current(&source->map.layout.proof,layout) ||
       !mrw_target_path(layout,layout->node[MRW_TITLE].widget) ||
       !mrc_text(layout->node[MRW_TITLE].widget,out->title,256u) ||
       !ld_vector(layout->view.controller+0x80u,MRC_PRESET_LIMIT,8u,&catalog) ||
       memcmp(&catalog,&source->presets,sizeof(catalog)))return FALSE;
    out->count=(unsigned)catalog.count;out->selected=source->model.selected;
    if(nav->area==MRWN_CATALOG && out->count) {
        out->index=nav->position[MRWN_CATALOG];
        if(out->index>=out->count ||
           !read_exact(catalog.array+(uintptr_t)out->index*8u,&member,8u) ||
           member!=source->preset[out->index] || !mrc_preset_name(member,out->name))return FALSE;
    }
    out->loaded=TRUE;return TRUE;
}
static BOOL mrw_navigation_read(ULONG_PTR owner,const MrwSource *expected,
    const MrwNavigation *before,int action,MrwSource *out,MrwNavigation *after,MrwReadDisplay *display) {
    if(!out || !after || !display || out==expected || after==before)return FALSE;
    SecureZeroMemory(out,sizeof(*out));ZeroMemory(after,sizeof(*after));SecureZeroMemory(display,sizeof(*display));
    mgr_view_busy=FALSE;
    if(!expected || !expected->loaded || !before)return FALSE;
    MrwSource *pair=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*pair));
    if(!pair)return FALSE;
    MrwReadDisplay text[2]={{0}};MrwNavigation next={0};BOOL valid=FALSE,checked=FALSE;
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
    RdsScope *scope=rds_begin();
    if(!scope){HeapFree(GetProcessHeap(),0,pair);return FALSE;}
#endif
    __try {
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
        __try {
#endif
            valid=mrw_source_sample(owner,&expected->map,&expected->layout,&pair[0]) &&
                mrwn_apply(before,action,(unsigned)pair[0].presets.count,&next);
            /* Return owes the same full source proof but no private/public
             * caption. A malformed caption must not disable Escape. The
             * existing CLOSE actor still supplies all activation guards. */
            BOOL close_intent=action==NAV_BACK || (action==NAV_ACTIVATE && next.area==MRWN_RETURN);
            if(valid && pair[0].layout.shown && !close_intent)
                valid=mrw_display_sample(&pair[0],&next,&text[0]) &&
                    mrw_display_sample(&pair[0],&next,&text[1]) && !memcmp(&text[0],&text[1],sizeof(text[0]));
            if(valid)valid=mrw_source_sample(owner,&expected->map,&expected->layout,&pair[1]) &&
                mrw_source_equal(&pair[0],&pair[1]);
#ifdef EU5ACCESS_READ_DEPENDENCY_SCOPE
        } __finally {checked=mrr_finish(scope,valid,expected->layout.view.context);}
#else
        checked=valid;
#endif
        if(checked){*out=pair[1];*after=next;*display=text[1];}
    } __finally {
        SecureZeroMemory(text,sizeof(text));SecureZeroMemory(pair,2u*sizeof(*pair));HeapFree(GetProcessHeap(),0,pair);
    }
    return checked;
}
#endif
