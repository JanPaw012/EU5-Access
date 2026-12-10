#ifndef EU5ACCESS_MAP_PICKER
#define EU5ACCESS_MAP_PICKER
/* Wymaga wcześniejszego menu_picker.inc. Wywołujący musi świeżo dowieść,
 * że large_layer jest warstwą tego samego typed LobbyView/root/context.
 * Wskaźnik0 nie daje wyjątku, np. dla osobnego korzenia tooltipów.
 * To wyłącznie preflight drzewa NativePick: fokus i model akcji dowodzi
 * osobny actor/surface. Bez metod gry, wejścia, yield ani zależności od Menu.
 */
#define MAP_PICK_LARGE_CHILDREN 512u
static BOOL map_pick_tree(uintptr_t root,uintptr_t context,uintptr_t large_layer) {
    GuiTreeNode nodes[MENU_PICK_NODES];uintptr_t seen[MENU_PICK_SEEN]={0};
    uintptr_t code[MENU_PICK_CODE_CACHE];unsigned code_count=0,head=0,tail=1;
    if(!context || (large_layer && (large_layer<0x10000u || large_layer>0x00007FFFFFFFFFFFULL)) ||
       !menu_pick_seen(seen,root)) return FALSE;
    nodes[0]=(GuiTreeNode){root,0,0};
    while(head<tail) {
        GuiTreeNode node=nodes[head++];MenuPickHeader header;
        uintptr_t vt,function,children[MAP_PICK_LARGE_CHILDREN],repeat[MAP_PICK_LARGE_CHILDREN];
        struct {uintptr_t array;uint32_t capacity,count;} list_again;
        if(!read_exact(node.address,&vt,8) || !vt ||
           !read_exact(node.address+0xD0,&header,sizeof(header)) ||
           (node.depth && header.parent!=node.parent)) return FALSE;
        /* Ukryty węzeł nadal wymaga czytelnej VT i rzeczywistego parent.
         * NativePick nie odwiedza jego potomków; ich danych nie czytamy. */
        if(header.flags&8u) continue;
        unsigned child_limit=node.address==large_layer?MAP_PICK_LARGE_CHILDREN:256u;
        if(header.context!=context || !read_exact(vt+0x58,&function,8) ||
           !menu_pick_code(function,code,&code_count) ||
           (header.material && (!read_exact(header.material,&vt,8) ||
                !read_exact(vt+0x30,&function,8) || !menu_pick_code(function,code,&code_count))) ||
           header.count>child_limit || header.capacity<header.count ||
           tail+header.count>MENU_PICK_NODES || (header.count && node.depth>=32)) return FALSE;
        /* Pełne dwie próbki, bez obcinania do limitu. Nagłówek zamyka próbkę,
         * a każdy potomek później potwierdza własną relację z rodzicem. */
        if(header.count && (!read_exact(header.children,children,(SIZE_T)header.count*8u) ||
                            !read_exact(header.children,repeat,(SIZE_T)header.count*8u) ||
                            memcmp(children,repeat,(SIZE_T)header.count*8u))) return FALSE;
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
#endif
