#ifndef EU5ACCESS_MAP_COUNTRY_TREE
#define EU5ACCESS_MAP_COUNTRY_TREE
#include <limits.h>
/* Pure presentation of rows already proved by the caller. There is no GUI
 * read, game call, input injection, country selection or campaign action.
 * Geography is supplied only with its exact parent identity (e.g. verified
 * capital geography); missing evidence is displayed as Nieustalone.
 * All large storage is on the heap. Failed updates preserve the old tree,
 * but the caller must withhold navigation until a fresh update succeeds.
 */
#define MPCT_COUNTRY_LIMIT 4096u
#define MPCT_CONTINENT_LIMIT 64u
#define MPCT_SUBCONTINENT_LIMIT 256u
#define MPCT_NODE_LIMIT (MPCT_COUNTRY_LIMIT+MPCT_CONTINENT_LIMIT+MPCT_SUBCONTINENT_LIMIT)
#define MPCT_NAME_CAP 256u
#define MPCT_NONE UINT32_MAX
enum { MPCT_CONTINENT,MPCT_SUBCONTINENT,MPCT_COUNTRY };
enum { MPCT_UP=1,MPCT_DOWN,MPCT_HOME,MPCT_END,MPCT_LEFT,MPCT_RIGHT };
typedef struct MpCountryTreeRow {
    uint32_t reference;
    uintptr_t model;
    const WCHAR *name;
    BOOL continent_known,subcontinent_known;
    uintptr_t continent,subcontinent;
    const WCHAR *continent_name,*subcontinent_name;
    BOOL name_pending;
} MpCountryTreeRow;
typedef struct MpCountryTreeNode {
    unsigned kind;
    uint32_t reference,parent,first_child,last_child,next_sibling,child_count,country_count,source_index;
    uintptr_t model,continent,subcontinent;
    BOOL continent_known,subcontinent_known,expanded;
    BOOL name_pending; /* Pending country leaves are never navigable. */
    WCHAR name[MPCT_NAME_CAP];
} MpCountryTreeNode;
typedef struct MpCountryTree {
    uintptr_t session_identity;
    unsigned node_count,country_count,continent_count,subcontinent_count,visible_count;
    uint32_t first_root,last_root,view[MPCT_NODE_LIMIT],source_node[MPCT_COUNTRY_LIMIT];
    int selection;
    BOOL loaded;
    MpCountryTreeNode node[MPCT_NODE_LIMIT];
} MpCountryTree;
static BOOL mpct_text(WCHAR out[MPCT_NAME_CAP],const WCHAR *text) {
    if(!text) return FALSE;
    unsigned n=0;while(n<MPCT_NAME_CAP && text[n]) ++n;
    if(!n || n==MPCT_NAME_CAP) return FALSE;
    memcpy(out,text,(SIZE_T)(n+1u)*sizeof(WCHAR));return TRUE;
}
static BOOL mpct_identity(const MpCountryTreeNode *a,const MpCountryTreeNode *b) {
    if(a->kind!=b->kind) return FALSE;
    if(a->kind==MPCT_COUNTRY) return a->reference==b->reference && a->model==b->model;
    if(a->continent_known!=b->continent_known || a->continent!=b->continent) return FALSE;
    return a->kind==MPCT_CONTINENT ||
        (a->subcontinent_known==b->subcontinent_known && a->subcontinent==b->subcontinent);
}
static BOOL mpct_node_name(const MpCountryTreeNode *n) {
    for(unsigned i=0;i<MPCT_NAME_CAP;++i) if(!n->name[i]) return i!=0;
    return FALSE;
}
/* Bounded three-level traversal: parent checks, per-list counts and total
 * count reject cycles, disconnected rows, aliases and wrong node kinds. */
static BOOL mp_country_tree_valid(const MpCountryTree *t) {
    if(!t || !t->loaded || !t->session_identity || t->country_count>MPCT_COUNTRY_LIMIT ||
       t->continent_count>MPCT_CONTINENT_LIMIT || t->subcontinent_count>MPCT_SUBCONTINENT_LIMIT ||
       t->node_count>MPCT_NODE_LIMIT || t->node_count!=t->country_count+t->continent_count+t->subcontinent_count ||
       t->visible_count>t->node_count) return FALSE;
    if(!t->node_count) return !t->country_count && !t->continent_count && !t->subcontinent_count &&
        !t->visible_count && t->selection==-1 && t->first_root==MPCT_NONE && t->last_root==MPCT_NONE;
    if(!t->visible_count || t->selection<0 || (unsigned)t->selection>=t->visible_count) return FALSE;
    unsigned continents=0,subs=0,countries=0,visible=0;uint32_t last_root=MPCT_NONE;
    for(uint32_t c=t->first_root;c!=MPCT_NONE;c=t->node[c].next_sibling) {
        if(c>=t->node_count || ++continents>t->continent_count) return FALSE;
        const MpCountryTreeNode *cn=&t->node[c];
        if(cn->kind!=MPCT_CONTINENT || cn->parent!=MPCT_NONE || !mpct_node_name(cn) || cn->name_pending ||
           !cn->child_count || cn->model || cn->subcontinent || cn->subcontinent_known ||
           (cn->continent_known ? !cn->continent : cn->continent!=0) ||
           visible>=t->visible_count || t->view[visible++]!=c) return FALSE;
        unsigned sub_count=0,country_count=0;uint32_t last_sub=MPCT_NONE;
        for(uint32_t s=cn->first_child;s!=MPCT_NONE;s=t->node[s].next_sibling) {
            if(s>=t->node_count || ++subs>t->subcontinent_count || ++sub_count>cn->child_count) return FALSE;
            const MpCountryTreeNode *sn=&t->node[s];
            if(sn->kind!=MPCT_SUBCONTINENT || sn->parent!=c || !mpct_node_name(sn) || !sn->child_count || sn->model ||
               sn->continent_known!=cn->continent_known || sn->continent!=cn->continent ||
               (sn->subcontinent_known ? (!sn->subcontinent || !sn->continent_known) : sn->subcontinent!=0)) return FALSE;
            if(cn->expanded && (visible>=t->visible_count || t->view[visible++]!=s)) return FALSE;
            unsigned leaves=0;BOOL pending=FALSE;uint32_t last_country=MPCT_NONE;
            for(uint32_t k=sn->first_child;k!=MPCT_NONE;k=t->node[k].next_sibling) {
                if(k>=t->node_count || ++countries>t->country_count || ++leaves>sn->child_count) return FALSE;
                const MpCountryTreeNode *kn=&t->node[k];
                if(kn->kind!=MPCT_COUNTRY || kn->parent!=s ||
                   (kn->name_pending?kn->name[0]!=0:!mpct_node_name(kn)) || !kn->model ||
                   kn->reference==UINT32_MAX || kn->source_index>=t->country_count ||
                   t->source_node[kn->source_index]!=k || kn->expanded ||
                   kn->first_child!=MPCT_NONE || kn->last_child!=MPCT_NONE || kn->child_count || kn->country_count!=1 ||
                   kn->continent_known!=sn->continent_known || kn->continent!=sn->continent ||
                   kn->subcontinent_known!=sn->subcontinent_known || kn->subcontinent!=sn->subcontinent) return FALSE;
                if(kn->name_pending) pending=TRUE;
                if(cn->expanded && sn->expanded && (visible>=t->visible_count || t->view[visible++]!=k)) return FALSE;
                last_country=k;
            }
            if(leaves!=sn->child_count || leaves!=sn->country_count || last_country!=sn->last_child ||
               sn->name_pending!=pending || (pending && sn->expanded)) return FALSE;
            country_count+=leaves;last_sub=s;
        }
        if(sub_count!=cn->child_count || country_count!=cn->country_count || last_sub!=cn->last_child) return FALSE;
        last_root=c;
    }
    return continents==t->continent_count && subs==t->subcontinent_count && countries==t->country_count &&
        visible==t->visible_count && last_root==t->last_root;
}
static BOOL mpct_view(MpCountryTree *t) {
    unsigned count=0,walk=0;
    for(uint32_t c=t->first_root;c!=MPCT_NONE;c=t->node[c].next_sibling) {
        if(c>=t->node_count || ++walk>t->node_count || count>=MPCT_NODE_LIMIT) return FALSE;
        t->view[count++]=c;
        if(!t->node[c].expanded) continue;
        for(uint32_t s=t->node[c].first_child;s!=MPCT_NONE;s=t->node[s].next_sibling) {
            if(s>=t->node_count || ++walk>t->node_count || count>=MPCT_NODE_LIMIT) return FALSE;
            t->view[count++]=s;
            if(!t->node[s].expanded) continue;
            if(t->node[s].name_pending) return FALSE;
            for(uint32_t k=t->node[s].first_child;k!=MPCT_NONE;k=t->node[k].next_sibling) {
                if(k>=t->node_count || ++walk>t->node_count || count>=MPCT_NODE_LIMIT) return FALSE;
                t->view[count++]=k;
            }
        }
    }
    t->visible_count=count;t->selection=count?0:-1;return TRUE;
}
static int mpct_visible_index(const MpCountryTree *t,uint32_t node) {
    for(unsigned i=0;i<t->visible_count;++i) if(t->view[i]==node) return (int)i;
    return -1;
}
static uint32_t mpct_find(const MpCountryTree *t,const MpCountryTreeNode *node) {
    for(unsigned i=0;i<t->node_count;++i) if(mpct_identity(&t->node[i],node)) return i;
    return MPCT_NONE;
}
static void mp_country_tree_free(MpCountryTree **owned) {
    if(!owned || !*owned) return;
    SecureZeroMemory(*owned,sizeof(**owned));HeapFree(GetProcessHeap(),0,*owned);*owned=NULL;
}
static BOOL mpct_append(MpCountryTree *t,MpCountryTreeNode node,uint32_t parent,uint32_t *index) {
    if(t->node_count>=MPCT_NODE_LIMIT) return FALSE;
    uint32_t n=t->node_count++;node.parent=parent;
    node.first_child=node.last_child=node.next_sibling=MPCT_NONE;t->node[n]=node;
    if(parent==MPCT_NONE) {
        if(t->last_root!=MPCT_NONE) t->node[t->last_root].next_sibling=n;else t->first_root=n;
        t->last_root=n;
    } else {
        MpCountryTreeNode *p=&t->node[parent];
        if(p->last_child!=MPCT_NONE) t->node[p->last_child].next_sibling=n;else p->first_child=n;
        p->last_child=n;++p->child_count;
    }
    *index=n;return TRUE;
}
static BOOL mpct_row(MpCountryTree *t,const MpCountryTreeRow *row,unsigned source_index) {
    MpCountryTreeNode continent={0},sub={0},country={0};uint32_t c=MPCT_NONE,s=MPCT_NONE,k=MPCT_NONE;
    if(!row->model || row->reference==UINT32_MAX ||
       (row->subcontinent_known && !row->continent_known) ||
       (row->name_pending ? (row->name && row->name[0]) : !mpct_text(country.name,row->name))) return FALSE;
    country.kind=MPCT_COUNTRY;country.reference=row->reference;country.model=row->model;
    country.source_index=source_index;country.country_count=1;
    country.name_pending=row->name_pending!=FALSE;
    continent.kind=MPCT_CONTINENT;continent.continent_known=row->continent_known!=FALSE;
    if(continent.continent_known) {
        if(!row->continent || !mpct_text(continent.name,row->continent_name)) return FALSE;
        continent.continent=row->continent;
    } else if(!mpct_text(continent.name,L"Nieustalone")) return FALSE;
    sub.kind=MPCT_SUBCONTINENT;sub.continent_known=continent.continent_known;sub.continent=continent.continent;
    sub.subcontinent_known=row->subcontinent_known!=FALSE;
    if(sub.subcontinent_known) {
        if(!row->subcontinent || !mpct_text(sub.name,row->subcontinent_name)) return FALSE;
        sub.subcontinent=row->subcontinent;
    } else if(!mpct_text(sub.name,L"Nieustalone")) return FALSE;
    country.continent_known=sub.continent_known;country.continent=sub.continent;
    country.subcontinent_known=sub.subcontinent_known;country.subcontinent=sub.subcontinent;
    for(unsigned i=0;i<t->node_count;++i) {
        const MpCountryTreeNode *old=&t->node[i];
        if(old->kind==MPCT_COUNTRY && (old->reference==row->reference || old->model==row->model)) return FALSE;
        if(old->kind==MPCT_SUBCONTINENT && sub.subcontinent_known && old->subcontinent_known &&
           old->subcontinent==sub.subcontinent && (old->continent!=sub.continent || old->continent_known!=sub.continent_known)) return FALSE;
    }
    c=mpct_find(t,&continent);
    if(c!=MPCT_NONE) {if(wcscmp(t->node[c].name,continent.name)) return FALSE;}
    else {
        if(t->continent_count>=MPCT_CONTINENT_LIMIT || !mpct_append(t,continent,MPCT_NONE,&c)) return FALSE;
        ++t->continent_count;
    }
    s=mpct_find(t,&sub);
    if(s!=MPCT_NONE) {if(t->node[s].parent!=c || wcscmp(t->node[s].name,sub.name)) return FALSE;}
    else {
        if(t->subcontinent_count>=MPCT_SUBCONTINENT_LIMIT || !mpct_append(t,sub,c,&s)) return FALSE;
        ++t->subcontinent_count;
    }
    if(!mpct_append(t,country,s,&k)) return FALSE;
    if(country.name_pending) t->node[s].name_pending=TRUE;
    t->source_node[source_index]=k;
    ++t->country_count;++t->node[c].country_count;++t->node[s].country_count;return TRUE;
}
static BOOL mp_country_tree_update(MpCountryTree **owned,uintptr_t session_identity,
                                   const MpCountryTreeRow *rows,unsigned count) {
    if(!owned || !session_identity || count>MPCT_COUNTRY_LIMIT || (count && !rows) ||
       (*owned && !mp_country_tree_valid(*owned))) return FALSE;
    MpCountryTree *fresh=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*fresh));
    if(!fresh) return FALSE;
    fresh->session_identity=session_identity;fresh->first_root=fresh->last_root=MPCT_NONE;fresh->selection=-1;
    for(unsigned i=0;i<count;++i) if(!mpct_row(fresh,&rows[i],i)) {mp_country_tree_free(&fresh);return FALSE;}
    uint32_t focus=MPCT_NONE;
    if(*owned && (*owned)->session_identity==session_identity) {
        const MpCountryTree *old=*owned;
        for(unsigned i=0;i<fresh->node_count;++i) if(fresh->node[i].kind!=MPCT_COUNTRY) {
            uint32_t previous=mpct_find(old,&fresh->node[i]);
            if(previous!=MPCT_NONE && !fresh->node[i].name_pending)
                fresh->node[i].expanded=old->node[previous].expanded;
        }
        if(old->visible_count) {
            uint32_t ancestor=old->view[old->selection];
            while(ancestor!=MPCT_NONE) {
                focus=mpct_find(fresh,&old->node[ancestor]);
                if(focus!=MPCT_NONE) break;
                ancestor=old->node[ancestor].parent;
            }
        }
    }
    /* Keep a surviving selected country visible even if its verified parent
     * changed: reveal only its ancestor chain, without choosing it in EU5. */
    if(focus!=MPCT_NONE && fresh->node[focus].kind==MPCT_COUNTRY &&
       fresh->node[fresh->node[focus].parent].name_pending)
        focus=fresh->node[focus].parent;
    if(focus!=MPCT_NONE) for(uint32_t p=fresh->node[focus].parent;p!=MPCT_NONE;p=fresh->node[p].parent)
        if(!fresh->node[p].name_pending) fresh->node[p].expanded=TRUE;
    if(!mpct_view(fresh)) {mp_country_tree_free(&fresh);return FALSE;}
    if(focus!=MPCT_NONE) fresh->selection=mpct_visible_index(fresh,focus);
    fresh->loaded=TRUE;
    if(!mp_country_tree_valid(fresh)) {mp_country_tree_free(&fresh);return FALSE;}
    mp_country_tree_free(owned);*owned=fresh;return TRUE;
}
static const MpCountryTreeNode *mp_country_tree_selected(const MpCountryTree *t) {
    if(!mp_country_tree_valid(t) || !t->visible_count) return NULL;
    return &t->node[t->view[t->selection]];
}
/* All names of one exact subgroup commit together. No partial leaf becomes
 * visible; the tree allocation, selection and unrelated expansions survive.
 * The caller supplies freshly proved source-indexed rows and locale. */
static BOOL mp_country_tree_names_commit(MpCountryTree *t,uint32_t group,
                                        const MpCountryTreeRow *rows,unsigned count) {
    WCHAR checked[MPCT_NAME_CAP];unsigned seen=0;
    if(!mp_country_tree_valid(t) || !rows || count!=t->country_count || group>=t->node_count ||
       t->node[group].kind!=MPCT_SUBCONTINENT || !t->node[group].name_pending || t->node[group].expanded) return FALSE;
    for(uint32_t k=t->node[group].first_child;k!=MPCT_NONE;k=t->node[k].next_sibling) {
        const MpCountryTreeNode *n=&t->node[k];const MpCountryTreeRow *r=&rows[n->source_index];
        if(++seen>t->node[group].country_count || r->name_pending || r->model!=n->model ||
           r->reference!=n->reference || r->continent_known!=n->continent_known ||
           r->subcontinent_known!=n->subcontinent_known || r->continent!=n->continent ||
           r->subcontinent!=n->subcontinent || !mpct_text(checked,r->name)) return FALSE;
    }
    if(seen!=t->node[group].country_count) return FALSE;
    for(uint32_t k=t->node[group].first_child;k!=MPCT_NONE;k=t->node[k].next_sibling) {
        MpCountryTreeNode *n=&t->node[k];
        memcpy(n->name,rows[n->source_index].name,(wcslen(rows[n->source_index].name)+1u)*sizeof(WCHAR));
        n->name_pending=FALSE;
    }
    t->node[group].name_pending=FALSE;return mp_country_tree_valid(t);
}
static BOOL mp_country_tree_move(MpCountryTree *t,unsigned action) {
    if(!mp_country_tree_valid(t) || action<MPCT_UP || action>MPCT_RIGHT) return FALSE;
    if(!t->visible_count) return TRUE;
    uint32_t current=t->view[t->selection];MpCountryTreeNode *n=&t->node[current];
    if(action==MPCT_UP) {if(t->selection>0) --t->selection;}
    else if(action==MPCT_DOWN) {if((unsigned)(t->selection+1)<t->visible_count) ++t->selection;}
    else if(action==MPCT_HOME) t->selection=0;
    else if(action==MPCT_END) t->selection=(int)t->visible_count-1;
    else if(action==MPCT_RIGHT && n->kind!=MPCT_COUNTRY) {
        if(n->name_pending) return FALSE; /* UI requests this full group's names. */
        if(n->expanded) {
            int position=mpct_visible_index(t,n->first_child);if(position<0) return FALSE;t->selection=position;
        } else {
            n->expanded=TRUE;if(!mpct_view(t)) return FALSE;t->selection=mpct_visible_index(t,current);
        }
    } else if(action==MPCT_LEFT) {
        if(n->kind!=MPCT_COUNTRY && n->expanded) {
            n->expanded=FALSE;if(!mpct_view(t)) return FALSE;t->selection=mpct_visible_index(t,current);
        } else if(n->parent!=MPCT_NONE) {
            int position=mpct_visible_index(t,n->parent);if(position<0) return FALSE;t->selection=position;
        }
    }
    return mp_country_tree_valid(t);
}
static BOOL mp_country_tree_format(const MpCountryTree *t,WCHAR *out,unsigned capacity) {
    if(!out || !capacity) return FALSE;out[0]=0;
    if(capacity>INT_MAX || !mp_country_tree_valid(t)) return FALSE;
    int written=0;
    if(!t->visible_count) written=swprintf(out,capacity,L"Lista krajów jest pusta.");
    else {
        const MpCountryTreeNode *n=&t->node[t->view[t->selection]];
        if(n->kind==MPCT_CONTINENT) written=swprintf(out,capacity,
            L"%ls. %ls. Liczba krajów: %u.",n->name,n->expanded?L"rozwinięte":L"zwinięte",n->country_count);
        else if(n->kind==MPCT_SUBCONTINENT) written=swprintf(out,capacity,
            L"%ls. %ls. Liczba krajów: %u.",n->name,n->expanded?L"rozwinięte":L"zwinięte",n->country_count);
        else written=swprintf(out,capacity,L"%ls.",n->name);
    }
    if(written<=0 || (unsigned)written>=capacity) {SecureZeroMemory(out,(SIZE_T)capacity*sizeof(WCHAR));return FALSE;}
    return TRUE;
}
#endif
