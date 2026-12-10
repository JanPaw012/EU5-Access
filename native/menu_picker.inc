/* Validate only the tree the native picker can visit. Work is linear in
 * its bounded node count; code-address checks are shared within this walk.
 * Every enqueued child, including a hidden child, must have a readable
 * vtable and reciprocal parent. Hidden descendants are never traversed.
 * This runs on the HWND thread, without calling game code or yielding. */
#define MENU_PICK_NODES 4096u
#define MENU_PICK_SEEN 8192u
#define MENU_PICK_CODE_CACHE 128u
typedef struct MenuPickHeader {
    uintptr_t material;
    uint32_t flags,padding;
    uintptr_t context,reserved,parent,children;
    uint32_t capacity,count;
} MenuPickHeader;
_Static_assert(sizeof(MenuPickHeader)==0x38,"EU5 picker header D0..107");
_Static_assert(offsetof(MenuPickHeader,parent)==0x20,"EU5 parent F0");
_Static_assert(offsetof(MenuPickHeader,count)==0x34,"EU5 child count 104");
static BOOL menu_pick_seen(uintptr_t seen[MENU_PICK_SEEN],uintptr_t address) {
    if(address<0x10000u || address>0x00007FFFFFFFFFFFULL) return FALSE;
    unsigned slot=(unsigned)(((address>>4)*0x9E3779B97F4A7C15ULL)>>51);
    for(unsigned i=0;i<MENU_PICK_SEEN;++i) {
        unsigned at=(slot+i)&(MENU_PICK_SEEN-1);
        if(seen[at]==address) return FALSE;
        if(!seen[at]) { seen[at]=address; return TRUE; }
    }
    return FALSE;
}
static BOOL menu_pick_code(uintptr_t function,uintptr_t cache[MENU_PICK_CODE_CACHE],unsigned *count) {
    for(unsigned i=0;i<*count;++i) if(cache[i]==function) return TRUE;
    if(!ok_game_code(function)) return FALSE;
    if(*count<MENU_PICK_CODE_CACHE) cache[(*count)++]=function;
    return TRUE;
}
static BOOL menu_pick_tree(uintptr_t root,uintptr_t context) {
    GuiTreeNode nodes[MENU_PICK_NODES]; uintptr_t seen[MENU_PICK_SEEN]={0};
    uintptr_t code[MENU_PICK_CODE_CACHE]; unsigned code_count=0,head=0,tail=1;
    if(!context || !menu_pick_seen(seen,root)) return FALSE;
    nodes[0]=(GuiTreeNode){root,0,0};
    while(head<tail) {
        GuiTreeNode node=nodes[head++]; MenuPickHeader header;
        uintptr_t vt,function,children[256],repeat[256];
        struct { uintptr_t array; uint32_t capacity,count; } list_again;
        if(!read_exact(node.address,&vt,8) || !vt ||
           !read_exact(node.address+0xD0,&header,sizeof(header)) ||
           (node.depth && header.parent!=node.parent)) return FALSE;
        if(header.flags&8) continue;
        if(header.context!=context || !read_exact(vt+0x58,&function,8) ||
           !menu_pick_code(function,code,&code_count) ||
           (header.material && (!read_exact(header.material,&vt,8) ||
                !read_exact(vt+0x30,&function,8) || !menu_pick_code(function,code,&code_count))) ||
           header.count>256 || tail+header.count>MENU_PICK_NODES ||
           (header.count && node.depth>=32)) return FALSE;
        /* Two complete reads of the child pointers, bracketed by headers.
         * Reciprocal links are validated when each child is processed.
         * A duplicate/cycle fails here, even if that child is hidden. */
        if(header.count && (!read_exact(header.children,children,header.count*8u) ||
                            !read_exact(header.children,repeat,header.count*8u) ||
                            memcmp(children,repeat,header.count*8u))) return FALSE;
        if(!read_exact(node.address+0xF8,&list_again,sizeof(list_again)) ||
           list_again.array!=header.children || list_again.count!=header.count ||
           list_again.capacity!=header.capacity) return FALSE;
        for(unsigned i=0;i<header.count;++i) {
            if(!menu_pick_seen(seen,children[i])) return FALSE;
            nodes[tail++]=(GuiTreeNode){children[i],node.address,node.depth+1};
        }
    }
    return TRUE;
}
