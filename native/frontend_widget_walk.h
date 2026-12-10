#ifndef EU5ACCESS_FRONTEND_WIDGET_WALK_H
#define EU5ACCESS_FRONTEND_WIDGET_WALK_H

#include <stdbool.h>
#include <stdint.h>

enum { FRONTEND_WALK_NODES=1024, FRONTEND_WALK_CHILDREN=256, FRONTEND_WALK_DEPTH=24 };

typedef enum FrontendWalkVisit {
    FRONTEND_WALK_STOP, FRONTEND_WALK_LEAF, FRONTEND_WALK_DESCEND
} FrontendWalkVisit;

typedef struct FrontendWalk {
    void *context;
    FrontendWalkVisit (*visit)(void *,uintptr_t,uintptr_t);
    bool (*children)(void *,uintptr_t,uintptr_t[FRONTEND_WALK_CHILDREN],unsigned *);
    uintptr_t seen[FRONTEND_WALK_NODES];
    unsigned count;
} FrontendWalk;

static bool frontend_walk_subtree(FrontendWalk *walk,uintptr_t node,uintptr_t parent,unsigned depth) {
    if(!node || depth>FRONTEND_WALK_DEPTH || walk->count==FRONTEND_WALK_NODES)return false;
    for(unsigned i=0;i<walk->count;++i)if(walk->seen[i]==node)return false;
    walk->seen[walk->count++]=node;
    FrontendWalkVisit visit=walk->visit(walk->context,node,parent);
    if(visit!=FRONTEND_WALK_DESCEND)return visit==FRONTEND_WALK_LEAF;
    uintptr_t children[FRONTEND_WALK_CHILDREN];
    unsigned count=0;
    if(!walk->children(walk->context,node,children,&count) || count>FRONTEND_WALK_CHILDREN)return false;
    for(unsigned i=0;i<count;++i)
        if(!frontend_walk_subtree(walk,children[i],node,depth+1u))return false;
    return true;
}

#endif
