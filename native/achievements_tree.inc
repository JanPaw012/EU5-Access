/* Own presentation tree of already validated filtered model rows. Expanding
 * does not call the game's visual ToggleCollapsed or write its model fields. */
static const AchItem *ach_selected_item(const AchDocument *doc) {
    if(!doc || !doc->loaded || doc->count>ACH_ITEM_LIMIT || doc->view_count>ACH_ITEM_LIMIT ||
       doc->selection<0 || (unsigned)doc->selection>=doc->view_count ||
       doc->view[doc->selection]>=doc->count) return NULL;
    return &doc->items[doc->view[doc->selection]];
}
static int ach_tree_index(const AchDocument *doc,unsigned item_index) {
    for(unsigned i=0;i<doc->view_count;++i) if(doc->view[i]==item_index) return (int)i;
    return -1;
}
static BOOL ach_tree_build(AchDocument *doc,unsigned expanded) {
    unsigned seen=0,group=ACH_GROUP_LIMIT,rows=0,group_rows=0,count=0;
    if(!doc || !doc->loaded || doc->count<3 || doc->count>ACH_ITEM_LIMIT ||
       expanded>>ACH_GROUP_LIMIT || doc->items[0].kind!=ACH_FILTER_ALL ||
       doc->items[1].kind!=ACH_FILTER_UNLOCKED || doc->items[doc->count-1].kind!=ACH_CLOSE) return FALSE;
    for(unsigned i=0;i<doc->count;++i) {
        AchItem item=doc->items[i]; BOOL show=TRUE;
        if(item.kind==ACH_GROUP) {
            if(group<ACH_GROUP_LIMIT && group_rows!=(unsigned)doc->model.group[group].visible_count) return FALSE;
            if(item.group>=ACH_GROUP_LIMIT || (seen&(1u<<item.group)) ||
               doc->model.group[item.group].visible_count<=0) return FALSE;
            group=item.group; group_rows=0; seen|=1u<<group;
        } else if(item.kind==ACH_ROW) {
            if(group>=ACH_GROUP_LIMIT || item.group!=group || item.slot!=group_rows ||
               group_rows>=(unsigned)doc->model.group[group].visible_count || !item.model) return FALSE;
            ++group_rows; ++rows; show=(expanded&(1u<<group))!=0;
        } else {
            if(group<ACH_GROUP_LIMIT && group_rows!=(unsigned)doc->model.group[group].visible_count) return FALSE;
            group=ACH_GROUP_LIMIT;
            if(!((i==0 && item.kind==ACH_FILTER_ALL) || (i==1 && item.kind==ACH_FILTER_UNLOCKED) ||
                 (i==doc->count-1 && item.kind==ACH_CLOSE) ||
                 (i==2 && doc->count==4 && doc->rows==0 && item.kind==ACH_EMPTY))) return FALSE;
        }
        if(show) doc->view[count++]=i;
    }
    if(rows!=doc->rows || (!rows && doc->count!=4)) return FALSE;
    doc->view_count=count; doc->expanded=expanded&seen;
    return TRUE;
}
static BOOL ach_tree_move(AchDocument *doc,int action) {
    const AchItem *selected=ach_selected_item(doc);
    if(!selected) return FALSE;
    AchItem item=*selected; unsigned logical=doc->view[doc->selection];
    if(action==NAV_RIGHT) {
        if(item.kind!=ACH_GROUP) return TRUE;
        if(doc->expanded&(1u<<item.group)) {
            if((unsigned)(doc->selection+1)>=doc->view_count ||
               doc->items[doc->view[doc->selection+1]].kind!=ACH_ROW ||
               doc->items[doc->view[doc->selection+1]].group!=item.group) return FALSE;
            ++doc->selection;
        } else {
            if(!ach_tree_build(doc,doc->expanded|(1u<<item.group))) return FALSE;
            doc->selection=ach_tree_index(doc,logical);
        }
    } else if(action==NAV_LEFT) {
        if(item.kind==ACH_ROW) {
            BOOL found=FALSE;
            for(unsigned i=0;i<doc->view_count;++i) {
                AchItem parent=doc->items[doc->view[i]];
                if(parent.kind==ACH_GROUP && parent.group==item.group) { doc->selection=(int)i; found=TRUE; break; }
            }
            if(!found) return FALSE;
        } else if(item.kind==ACH_GROUP && (doc->expanded&(1u<<item.group))) {
            if(!ach_tree_build(doc,doc->expanded&~(1u<<item.group))) return FALSE;
            doc->selection=ach_tree_index(doc,logical);
        }
    } else if(action==NAV_PREVIOUS || action==NAV_NEXT || action==NAV_FIRST || action==NAV_LAST) {
        doc->selection=move_selection(doc->selection,action,doc->view_count);
    } else return FALSE;
    return ach_selected_item(doc)!=NULL;
}
typedef struct AchTreeState {
    uintptr_t window,owner,groups[ACH_GROUP_LIMIT]; int filter,position;
    unsigned expanded; AchItem selected; BOOL valid;
} AchTreeState;
static void ach_tree_save(const AchDocument *doc,AchTreeState *state) {
    ZeroMemory(state,sizeof(*state)); const AchItem *selected=ach_selected_item(doc);
    if(!selected) return;
    state->window=doc->layout.window; state->owner=doc->model.address; state->filter=doc->model.filter;
    state->position=doc->selection; state->expanded=doc->expanded; state->selected=*selected; state->valid=TRUE;
    for(unsigned i=0;i<ACH_GROUP_LIMIT;++i) state->groups[i]=doc->model.group[i].model;
}
static BOOL ach_tree_restore(AchDocument *doc,const AchTreeState *state) {
    if(!state->valid || state->window!=doc->layout.window || state->owner!=doc->model.address ||
       state->filter!=doc->model.filter) return TRUE; /* New window/filter starts collapsed. */
    unsigned expanded=0;
    for(unsigned i=0;i<ACH_GROUP_LIMIT;++i) if(state->groups[i]==doc->model.group[i].model)
        expanded|=state->expanded&(1u<<i);
    if(!ach_tree_build(doc,expanded)) return FALSE;
    for(unsigned i=0;i<doc->view_count;++i) {
        AchItem item=doc->items[doc->view[i]],old=state->selected;
        if(item.kind==old.kind && item.group==old.group && item.model==old.model && item.slot==old.slot) {
            doc->selection=(int)i; return TRUE;
        }
    }
    /* A disappeared leaf returns to its own group when that group remains. */
    if(state->selected.kind==ACH_ROW && state->selected.group<ACH_GROUP_LIMIT &&
       state->groups[state->selected.group]==doc->model.group[state->selected.group].model) {
        for(unsigned i=0;i<doc->view_count;++i) {
            AchItem item=doc->items[doc->view[i]];
            if(item.kind==ACH_GROUP && item.group==state->selected.group) { doc->selection=(int)i; return TRUE; }
        }
    }
    doc->selection=move_selection(state->position,0,doc->view_count); return TRUE;
}
