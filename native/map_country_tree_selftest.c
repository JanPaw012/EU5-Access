/* Synthetic presentation only. No EU5, memory probe, GUI, country action,
 * callbacks, hooks, NVDA, campaign, configuration or geography inference. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "map_country_tree.inc"
static unsigned mct_checks;
#define CHECK(x) do {++mct_checks;if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}} while(0)
typedef struct MctFixture {
    MpCountryTree *tree;
    MpCountryTreeRow row[8];
} MctFixture;
static MpCountryTreeRow mct_row(uint32_t ref,uintptr_t model,const WCHAR *name,
                               uintptr_t continent,const WCHAR *continent_name,
                               uintptr_t subcontinent,const WCHAR *subcontinent_name) {
    MpCountryTreeRow r={0};r.reference=ref;r.model=model;r.name=name;
    r.continent_known=continent!=0;r.subcontinent_known=subcontinent!=0;
    r.continent=continent;r.continent_name=continent_name;
    r.subcontinent=subcontinent;r.subcontinent_name=subcontinent_name;return r;
}
static void mct_init(MctFixture *f) {
    mp_country_tree_free(&f->tree);ZeroMemory(f,sizeof(*f));
    f->row[0]=mct_row(0,101,L"Norwegia",10,L"Europa",11,L"Europa Północna");
    f->row[1]=mct_row(0x1000001u,102,L"Szwecja",10,L"Europa",11,L"Europa Północna");
    f->row[2]=mct_row(0x1000002u,103,L"Węgry",10,L"Europa",12,L"Europa Wschodnia");
    f->row[3]=mct_row(0x1000003u,104,L"Ming",20,L"Azja",21,L"Azja Wschodnia");
    f->row[4]=mct_row(0x1000004u,105,L"Kraj bez geografii",0,NULL,0,NULL);
    f->row[5]=mct_row(0x1000005u,106,L"Kraj bez podkontynentu",10,L"Europa",0,NULL);
    CHECK(mp_country_tree_update(&f->tree,77,f->row,6));CHECK(mp_country_tree_valid(f->tree));
}
static uint32_t mct_country(const MpCountryTree *t,uintptr_t model) {
    for(unsigned i=0;i<t->node_count;++i) if(t->node[i].kind==MPCT_COUNTRY && t->node[i].model==model) return i;
    return MPCT_NONE;
}
static void mct_choose(MpCountryTree *t,uint32_t selected) {
    CHECK(selected<t->node_count);
    for(uint32_t p=t->node[selected].parent;p!=MPCT_NONE;p=t->node[p].parent) t->node[p].expanded=TRUE;
    CHECK(mpct_view(t));t->selection=mpct_visible_index(t,selected);CHECK(mp_country_tree_valid(t));
}
static void mct_navigation(MctFixture *f) {
    WCHAR text[512]={0};MpCountryTree *t=f->tree;
    CHECK(t->continent_count==3 && t->subcontinent_count==5 && t->country_count==6 && t->node_count==14);
    CHECK(t->visible_count==3 && t->selection==0);
    const MpCountryTreeNode *n=mp_country_tree_selected(t);CHECK(n && n->kind==MPCT_CONTINENT && n->continent==10);
    CHECK(n->country_count==4 && n->child_count==3);
    /* Four descendant countries, although only three direct subgroups. */
    CHECK(mp_country_tree_format(t,text,512) && !wcscmp(text,L"Europa. zwinięte. Liczba krajów: 4."));
    CHECK(mp_country_tree_move(t,MPCT_UP) && t->selection==0);
    CHECK(mp_country_tree_move(t,MPCT_LEFT) && t->selection==0);
    CHECK(mp_country_tree_move(t,MPCT_RIGHT) && t->selection==0 && t->visible_count==6);
    CHECK(mp_country_tree_selected(t)->expanded);
    CHECK(mp_country_tree_format(t,text,512) && !wcscmp(text,L"Europa. rozwinięte. Liczba krajów: 4."));
    CHECK(mp_country_tree_move(t,MPCT_RIGHT));n=mp_country_tree_selected(t);
    CHECK(n && n->kind==MPCT_SUBCONTINENT && n->subcontinent==11 && !n->expanded);
    CHECK(n->country_count==2 && mp_country_tree_format(t,text,512) &&
        !wcscmp(text,L"Europa Północna. zwinięte. Liczba krajów: 2."));
    int sub_position=t->selection;
    CHECK(mp_country_tree_move(t,MPCT_RIGHT) && t->selection==sub_position && t->visible_count==8);
    CHECK(mp_country_tree_format(t,text,512) &&
        !wcscmp(text,L"Europa Północna. rozwinięte. Liczba krajów: 2."));
    CHECK(mp_country_tree_move(t,MPCT_RIGHT));n=mp_country_tree_selected(t);
    CHECK(n && n->kind==MPCT_COUNTRY && n->model==101 && n->reference==0 && n->source_index==0);
    int country_position=t->selection;
    CHECK(mp_country_tree_move(t,MPCT_RIGHT) && t->selection==country_position);
    CHECK(mp_country_tree_format(t,text,512) && !wcscmp(text,L"Norwegia."));
    CHECK(mp_country_tree_move(t,MPCT_DOWN) && mp_country_tree_selected(t)->model==102);
    CHECK(mp_country_tree_move(t,MPCT_UP) && mp_country_tree_selected(t)->model==101);
    CHECK(mp_country_tree_move(t,MPCT_LEFT) && t->selection==sub_position);
    CHECK(mp_country_tree_move(t,MPCT_LEFT) && t->selection==sub_position && t->visible_count==6);
    CHECK(!mp_country_tree_selected(t)->expanded);
    CHECK(mp_country_tree_move(t,MPCT_LEFT) && t->selection==0);
    CHECK(mp_country_tree_move(t,MPCT_LEFT) && t->visible_count==3 && t->selection==0);
    CHECK(mp_country_tree_move(t,MPCT_END) && t->selection==2);
    CHECK(mp_country_tree_format(t,text,512) && wcsstr(text,L"Nieustalone") &&
        wcsstr(text,L"Liczba krajów: 1.") && !wcsstr(text,L"Kontynent"));
    CHECK(mp_country_tree_move(t,MPCT_DOWN) && t->selection==2);
    CHECK(mp_country_tree_move(t,MPCT_RIGHT) && t->selection==2);
    CHECK(mp_country_tree_move(t,MPCT_DOWN));
    CHECK(mp_country_tree_format(t,text,512) && wcsstr(text,L"Nieustalone") &&
        wcsstr(text,L"Liczba krajów: 1.") && !wcsstr(text,L"Podkontynent"));
    CHECK(mp_country_tree_move(t,MPCT_HOME) && t->selection==0);
    CHECK(!mp_country_tree_move(t,0) && !mp_country_tree_move(t,7));
    memset(text,0xCC,sizeof(text));CHECK(!mp_country_tree_format(t,text,4));
    for(unsigned i=0;i<4;++i) CHECK(!text[i]);
    CHECK(!mp_country_tree_format(t,NULL,512));CHECK(!mp_country_tree_format(t,text,0));
}
static void mct_refresh(MctFixture *f) {
    MpCountryTree *t=f->tree;uint32_t chosen=mct_country(t,102);mct_choose(t,chosen);
    uint32_t parent=t->node[chosen].parent,continent=t->node[parent].parent;
    MpCountryTreeNode old_parent=t->node[parent],old_continent=t->node[continent];
    MpCountryTreeRow reordered[6]={f->row[3],f->row[1],f->row[0],f->row[5],f->row[4],f->row[2]};
    reordered[1].name=L"Szwecja — nowy podpis";
    CHECK(mp_country_tree_update(&f->tree,77,reordered,6));t=f->tree;
    CHECK(mp_country_tree_selected(t)->model==102 && mp_country_tree_selected(t)->source_index==1);
    CHECK(!wcscmp(mp_country_tree_selected(t)->name,L"Szwecja — nowy podpis"));
    CHECK(t->node[mpct_find(t,&old_parent)].expanded && t->node[mpct_find(t,&old_continent)].expanded);
    /* Closing/reopening a branch changes only its visible view; the exact
     * descendants and their own expansion state survive. */
    CHECK(mp_country_tree_move(t,MPCT_LEFT));CHECK(mp_country_tree_move(t,MPCT_LEFT));
    CHECK(mp_country_tree_move(t,MPCT_LEFT));CHECK(mp_country_tree_move(t,MPCT_LEFT));
    CHECK(mp_country_tree_move(t,MPCT_RIGHT));CHECK(mp_country_tree_move(t,MPCT_RIGHT));
    CHECK(mp_country_tree_move(t,MPCT_RIGHT));CHECK(mp_country_tree_selected(t)->kind==MPCT_SUBCONTINENT);
    mct_choose(t,mct_country(t,102));
    /* Same country, new verified geography: keep exact focus and reveal its
     * new parents, rather than substituting the former country's position. */
    reordered[1].continent=20;reordered[1].continent_name=L"Azja";
    reordered[1].subcontinent=22;reordered[1].subcontinent_name=L"Azja Zachodnia";
    CHECK(mp_country_tree_update(&f->tree,77,reordered,6));t=f->tree;
    CHECK(mp_country_tree_selected(t)->model==102 && mp_country_tree_selected(t)->continent==20);
    parent=t->node[t->view[t->selection]].parent;
    MpCountryTreeNode moved_parent=t->node[parent],moved_continent=t->node[t->node[parent].parent];
    MpCountryTreeRow removed[5]={reordered[0],reordered[2],reordered[3],reordered[4],reordered[5]};
    /* A sibling retains the formerly selected leaf's subcontinent. */
    removed[0].subcontinent=22;removed[0].subcontinent_name=L"Azja Zachodnia";
    CHECK(mp_country_tree_update(&f->tree,77,removed,5));t=f->tree;
    CHECK(mpct_identity(mp_country_tree_selected(t),&moved_parent));
    /* Removing that subcontinent falls back to its surviving continent. */
    removed[0].subcontinent=21;removed[0].subcontinent_name=L"Azja Wschodnia";
    CHECK(mp_country_tree_update(&f->tree,77,removed,5));t=f->tree;
    CHECK(mpct_identity(mp_country_tree_selected(t),&moved_continent));
    mct_choose(t,mct_country(t,101));
    removed[1].reference=0x2000000u; /* same model, changed full generation */
    CHECK(mp_country_tree_update(&f->tree,77,removed,5));t=f->tree;
    CHECK(mp_country_tree_selected(t)->kind==MPCT_SUBCONTINENT);
    CHECK(mp_country_tree_selected(t)->subcontinent==11); /* no old leaf identity */
    mct_choose(t,mct_country(t,101));
    CHECK(mp_country_tree_update(&f->tree,88,removed,5));t=f->tree;
    CHECK(t->visible_count==3 && t->selection==0 && !mp_country_tree_selected(t)->expanded);
    CHECK(mp_country_tree_update(&f->tree,88,NULL,0));t=f->tree;
    CHECK(mp_country_tree_valid(t) && !t->node_count && t->selection==-1 && !mp_country_tree_selected(t));
    WCHAR text[64];CHECK(mp_country_tree_format(t,text,64) && wcsstr(text,L"pusta"));
    for(unsigned action=MPCT_UP;action<=MPCT_RIGHT;++action) CHECK(mp_country_tree_move(t,action));
    CHECK(mp_country_tree_update(&f->tree,88,f->row,6));
    CHECK(f->tree->visible_count==3 && f->tree->selection==0);
}
#define MCT_REFUSE(f,rows,count) do {MpCountryTree *before=(f)->tree; \
    CHECK(!mp_country_tree_update(&(f)->tree,77,rows,count)); \
    CHECK((f)->tree==before && mp_country_tree_valid(before));} while(0)
static void mct_refusals(MctFixture *f) {
    MpCountryTreeRow rows[6];memcpy(rows,f->row,sizeof(rows));
    rows[1]=rows[0];MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[1].reference=rows[0].reference;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[1].model=rows[0].model;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[1].reference=0x2000000u;rows[1].model=rows[0].model;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].reference=UINT32_MAX;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].model=0;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].name=L"";MCT_REFUSE(f,rows,6);
    rows[0].name=NULL;MCT_REFUSE(f,rows,6);
    WCHAR long_name[MPCT_NAME_CAP+1u];for(unsigned i=0;i<MPCT_NAME_CAP;++i) long_name[i]=L'x';long_name[MPCT_NAME_CAP]=0;
    rows[0].name=long_name;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].continent_name=long_name;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].subcontinent_name=long_name;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].continent=0;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].subcontinent=0;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].continent_name=NULL;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].subcontinent_name=L"";MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[0].continent_known=FALSE;MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[1].continent_name=L"Inny podpis tej samej tożsamości";MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[1].subcontinent_name=L"Inny podpis tej samej tożsamości";MCT_REFUSE(f,rows,6);
    memcpy(rows,f->row,sizeof(rows));rows[3].subcontinent=11;rows[3].subcontinent_name=L"Europa Północna";MCT_REFUSE(f,rows,6);
    MCT_REFUSE(f,NULL,1);MCT_REFUSE(f,f->row,MPCT_COUNTRY_LIMIT+1u);
    MpCountryTree *before=f->tree;CHECK(!mp_country_tree_update(&f->tree,0,f->row,6) && f->tree==before);
    CHECK(!mp_country_tree_update(NULL,77,f->row,6));
    /* Same public labels are not identities; two exact distinct groups and
     * countries are preserved without deduplicating by localized text. */
    memcpy(rows,f->row,sizeof(rows));rows[3].name=rows[0].name;
    rows[3].continent_name=rows[0].continent_name;rows[3].subcontinent_name=rows[0].subcontinent_name;
    CHECK(mp_country_tree_update(&f->tree,77,rows,6));CHECK(f->tree->country_count==6 && f->tree->continent_count==3);
    /* Inactive/unknown geography is never dereferenced, even when poisoned. */
    memcpy(rows,f->row,sizeof(rows));rows[4].continent=rows[4].subcontinent=UINTPTR_MAX;
    rows[4].continent_name=rows[4].subcontinent_name=(const WCHAR *)UINTPTR_MAX;
    rows[5].subcontinent=UINTPTR_MAX;rows[5].subcontinent_name=(const WCHAR *)UINTPTR_MAX;
    CHECK(mp_country_tree_update(&f->tree,77,rows,6));
}
static void mct_topology(MctFixture *f) {
    MpCountryTree *t=f->tree;uint32_t country=mct_country(t,101),sub=t->node[country].parent;
    uint32_t cont=t->node[sub].parent;MpCountryTreeNode saved=t->node[country];
    t->node[country].parent=cont;CHECK(!mp_country_tree_valid(t));t->node[country]=saved;
    t->node[country].next_sibling=country;CHECK(!mp_country_tree_valid(t));t->node[country]=saved;
    t->node[country].kind=MPCT_CONTINENT;CHECK(!mp_country_tree_valid(t));t->node[country]=saved;
    t->node[country].first_child=country;CHECK(!mp_country_tree_valid(t));t->node[country]=saved;
    t->node[country].expanded=TRUE;CHECK(!mp_country_tree_valid(t));t->node[country]=saved;
    t->node[country].source_index=1;CHECK(!mp_country_tree_valid(t));t->node[country]=saved;
    saved=t->node[sub];t->node[sub].parent=MPCT_NONE;CHECK(!mp_country_tree_valid(t));t->node[sub]=saved;
    t->node[sub].last_child=sub;CHECK(!mp_country_tree_valid(t));t->node[sub]=saved;
    ++t->node[sub].country_count;CHECK(!mp_country_tree_valid(t));t->node[sub]=saved;
    uint32_t first=t->view[0];t->view[0]=country;CHECK(!mp_country_tree_valid(t));t->view[0]=first;
    uint32_t source=t->source_node[0];t->source_node[0]=sub;CHECK(!mp_country_tree_valid(t));t->source_node[0]=source;
    int selection=t->selection;t->selection=(int)t->visible_count;
    CHECK(!mp_country_tree_selected(t) && !mp_country_tree_move(t,MPCT_DOWN));t->selection=selection;
    CHECK(mp_country_tree_valid(t));
}
static void mct_lazy_names(MctFixture *f) {
    mct_init(f);MpCountryTreeRow rows[6];memcpy(rows,f->row,sizeof(rows));
    rows[0].name=rows[1].name=L"";rows[0].name_pending=rows[1].name_pending=TRUE;
    CHECK(mp_country_tree_update(&f->tree,77,rows,6));MpCountryTree *t=f->tree;
    uint32_t country=mct_country(t,101),sub=t->node[country].parent;
    uint32_t other=t->node[mct_country(t,103)].parent;
    t->node[other].expanded=TRUE;mct_choose(t,sub);
    int selected=t->selection;unsigned visible=t->visible_count;
    CHECK(t->country_count==6 && t->node[sub].country_count==2 && t->node[sub].name_pending);
    CHECK(mpct_visible_index(t,country)<0 && !mp_country_tree_move(t,MPCT_RIGHT));
    CHECK(t->selection==selected && t->visible_count==visible && !t->node[sub].expanded);
    MpCountryTree *saved=HeapAlloc(GetProcessHeap(),0,sizeof(*saved));CHECK(saved!=NULL);memcpy(saved,t,sizeof(*saved));
    rows[0]=f->row[0];CHECK(!mp_country_tree_names_commit(t,sub,rows,6));
    CHECK(!memcmp(saved,t,sizeof(*saved))); /* Partial names expose no leaf. */
    rows[1]=f->row[1];++rows[1].reference;
    CHECK(!mp_country_tree_names_commit(t,sub,rows,6) && !memcmp(saved,t,sizeof(*saved)));
    rows[1]=f->row[1];++rows[1].subcontinent;
    CHECK(!mp_country_tree_names_commit(t,sub,rows,6) && !memcmp(saved,t,sizeof(*saved)));
    rows[1]=f->row[1];CHECK(!mp_country_tree_names_commit(t,sub,rows,5));
    CHECK(mp_country_tree_names_commit(t,sub,rows,6) && f->tree==t && mp_country_tree_valid(t));
    CHECK(!t->node[sub].name_pending && !t->node[sub].expanded && t->node[other].expanded);
    CHECK(t->selection==selected && t->visible_count==visible && t->country_count==6);
    CHECK(mp_country_tree_move(t,MPCT_RIGHT) && t->node[sub].expanded && t->selection==selected);
    CHECK(mp_country_tree_move(t,MPCT_RIGHT) && mp_country_tree_selected(t)->model==101);
    /* A refreshed pending name cannot leave focus on an unnamed leaf. */
    rows[0].name=L"";rows[0].name_pending=TRUE;
    CHECK(mp_country_tree_update(&f->tree,77,rows,6));t=f->tree;
    CHECK(mp_country_tree_selected(t)->kind==MPCT_SUBCONTINENT && !mp_country_tree_selected(t)->expanded);
    CHECK(mp_country_tree_selected(t)->name_pending && t->node[other].expanded && t->country_count==6);
    HeapFree(GetProcessHeap(),0,saved);
}
static void mct_limits(void) {
    MpCountryTree *tree=NULL;
    MpCountryTreeRow *rows=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,(MPCT_COUNTRY_LIMIT+1u)*sizeof(*rows));CHECK(rows!=NULL);
    for(unsigned i=0;i<MPCT_COUNTRY_LIMIT;++i) rows[i]=mct_row(0x1000000u+i,0x100000u+i,L"Kraj",
        1u+i/64u,L"Kontynent",1u+i/16u,L"Podkontynent");
    CHECK(mp_country_tree_update(&tree,1,rows,MPCT_COUNTRY_LIMIT));
    CHECK(tree->country_count==4096 && tree->continent_count==64 && tree->subcontinent_count==256 && tree->node_count==MPCT_NODE_LIMIT);
    for(unsigned i=0;i<tree->node_count;++i) if(tree->node[i].kind!=MPCT_COUNTRY) tree->node[i].expanded=TRUE;
    CHECK(mpct_view(tree) && mp_country_tree_valid(tree) && tree->visible_count==MPCT_NODE_LIMIT);
    CHECK(mp_country_tree_move(tree,MPCT_END));
    CHECK(mp_country_tree_selected(tree)->reference==rows[MPCT_COUNTRY_LIMIT-1u].reference);
    MpCountryTree *before=tree;CHECK(!mp_country_tree_update(&tree,1,rows,MPCT_COUNTRY_LIMIT+1u) && tree==before);
    for(unsigned i=0;i<65;++i) rows[i]=mct_row(i,100u+i,L"Kraj",1u+i,L"Kontynent",1u+i,L"Podkontynent");
    CHECK(!mp_country_tree_update(&tree,1,rows,65) && tree==before);
    rows[64].continent_known=rows[64].subcontinent_known=FALSE;
    CHECK(!mp_country_tree_update(&tree,1,rows,65) && tree==before); /* unknown counts toward limit */
    for(unsigned i=0;i<257;++i) rows[i]=mct_row(i,100u+i,L"Kraj",1,L"Kontynent",1u+i,L"Podkontynent");
    CHECK(!mp_country_tree_update(&tree,1,rows,257) && tree==before);
    rows[256].subcontinent_known=FALSE;
    CHECK(!mp_country_tree_update(&tree,1,rows,257) && tree==before);
    CHECK(mp_country_tree_valid(tree));mp_country_tree_free(&tree);CHECK(tree==NULL);mp_country_tree_free(&tree);
    SecureZeroMemory(rows,(MPCT_COUNTRY_LIMIT+1u)*sizeof(*rows));HeapFree(GetProcessHeap(),0,rows);
}
int main(void) {
    MctFixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));CHECK(f!=NULL);
    mct_init(f);mct_navigation(f);mct_init(f);mct_refresh(f);
    mct_init(f);mct_refusals(f);mct_init(f);mct_topology(f);mct_lazy_names(f);mct_limits();
    mp_country_tree_free(&f->tree);SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);
    CHECK(!mp_country_tree_valid(NULL) && !mp_country_tree_selected(NULL));
    mp_country_tree_free(NULL);printf("map_country_tree_selftest: %u checks PASS\n",mct_checks);return 0;
}
