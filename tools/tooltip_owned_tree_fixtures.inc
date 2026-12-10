#include "../native/tooltip_owned_tree.inc"
static void test_tooltip_owned_tree(unsigned *count_pointer,unsigned *failures_pointer) {
    unsigned count=*count_pointer,failures=*failures_pointer;
    Fixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));
    TtnTree *scratch=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*scratch));
    if(!f || !scratch) {++count;++failures;goto done;}
    setup(f);uintptr_t root=(uintptr_t)f->root,context=(uintptr_t)f->context;
    uintptr_t cache=(uintptr_t)f->definition,source=(uintptr_t)f->source;
    TteSource s={0};s.source=source;s.context=context;
    ptr(f->context,0xD8,root);
#define TTN_CHECK(x) do {++count;if(!(x)){++failures;fprintf(stderr,"OWNED_TREE FAIL line%d\n",__LINE__);}} while(0)
    TTN_CHECK(ttn_owned_tree(&s,root,cache,scratch) && scratch[0].count==2u);
    /* An ordinary GUI state change between requests is legal. Ownership is
     * independent of layout, alpha, requested/effective visibility and body. */
    u32(f->root,0xD8,0);u32(f->text,0xD8,0x18);u32(f->text,0x118,0xDEADBEEF);
    TTN_CHECK(ttn_owned_tree(&s,root,cache,scratch));
    u32(f->context,0x1CC,1);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));u32(f->context,0x1CC,0);
    f->context[0x168]=8;TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));f->context[0x168]=0;
    ptr(f->source,0x1D8,(uintptr_t)f->supply);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));ptr(f->source,0x1D8,cache);
    ptr(f->text,0xE0,source);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));ptr(f->text,0xE0,context);
    ptr(f->text,0xF0,source);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));ptr(f->text,0xF0,root);
    /* Duplicate edge and a cycle are readable metadata, not RPM failures. */
    uintptr_t duplicate[2]={(uintptr_t)f->text,(uintptr_t)f->text};
    ptr(f->root,0xF8,(uintptr_t)duplicate);u32(f->root,0x100,2);u32(f->root,0x104,2);
    TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));u32(f->root,0x100,1);u32(f->root,0x104,1);
    ptr(f->root,0xF8,(uintptr_t)f->child);
    f->child[0]=root;TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));f->child[0]=(uintptr_t)f->text;
    ptr(f->context,0xD8,source);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));ptr(f->context,0xD8,root);
    /* Large external layer, small privately owned subtree. Native cache and
     * source remain real fixture memory; no game callback or Show is used. */
    unsigned char layer[0x200]={0},anchor[0x200]={0};uintptr_t siblings[513]={0},anchor_child[1]={(uintptr_t)layer};
    for(unsigned i=0;i<513u;++i)siblings[i]=0x20000u+(uintptr_t)i*8u;
    siblings[292]=root;
    ptr(anchor,0,(uintptr_t)GetModuleHandleW(NULL)+0x630F7E0u);ptr(anchor,0xE0,context);
    ptr(anchor,0xF8,(uintptr_t)anchor_child);u32(anchor,0x100,1u);u32(anchor,0x104,1u);u32(anchor,0xD8,0x4120u);
    ptr(layer,0,(uintptr_t)GetModuleHandleW(NULL)+0x630F7E0u);ptr(layer,0xE0,context);
    ptr(layer,0xF0,(uintptr_t)anchor);ptr(layer,0xF8,(uintptr_t)siblings);
    u32(layer,0x100,316u);u32(layer,0x104,293u);u32(layer,0xD8,0x4120u);
    ptr(f->root,0xF0,(uintptr_t)layer);ptr(f->context,0xD8,(uintptr_t)anchor);
    TTN_CHECK(ttn_owned_tree(&s,root,cache,scratch) && scratch[0].count==2u);
    TteNode parent_node={0};TTN_CHECK(!tte_node_structure((uintptr_t)layer,(uintptr_t)anchor,context,0,&parent_node));
    u32(layer,0x100,512u);u32(layer,0x104,512u);TTN_CHECK(ttn_owned_tree(&s,root,cache,scratch));
    u32(layer,0x100,513u);u32(layer,0x104,513u);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));
    u32(layer,0x100,293u);u32(layer,0x104,293u);siblings[0]=root;
    TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));siblings[0]=0x20000u;
    u32(layer,0x100,292u);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));u32(layer,0x100,293u);
    u32(layer,0xD8,0x4128u);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));u32(layer,0xD8,0x4120u);
    ptr(layer,0xE0,source);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));ptr(layer,0xE0,context);
    ptr(layer,0xF0,(uintptr_t)layer);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));ptr(layer,0xF0,(uintptr_t)anchor);
    ptr(f->root,0xF0,source);TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch));ptr(f->root,0xF0,(uintptr_t)layer);
    u32(f->root,0x100,257u);u32(f->root,0x104,257u);ptr(f->root,0xF8,(uintptr_t)siblings);
    TTN_CHECK(!ttn_owned_tree(&s,root,cache,scratch)); /* owned subtree still256 */
    u32(f->root,0x100,1u);u32(f->root,0x104,1u);ptr(f->root,0xF8,(uintptr_t)f->child);
    TTN_CHECK(ttn_owned_tree(&s,root,cache,scratch));
#undef TTN_CHECK
done:
    if(f){SecureZeroMemory(f,sizeof(*f));HeapFree(GetProcessHeap(),0,f);}
    if(scratch){SecureZeroMemory(scratch,2u*sizeof(*scratch));HeapFree(GetProcessHeap(),0,scratch);}
    *count_pointer=count;*failures_pointer=failures;
}
