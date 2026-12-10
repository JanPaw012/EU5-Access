/* Bounded read-only measurements of the verified hardware tester.
 * No debugger, game calls, writes, hooks, clicks or synthetic keyboard input.
 */
#define main read_probe_main
#include "tool_dialog_probe.c"
#undef main

typedef struct StateNode {
    uintptr_t address, vtable, parent, context, material, point_function;
    uint32_t flags;
    float alpha[2], scale, inherited_scale, position[2], size[2];
    unsigned char layout[8];
} StateNode;
typedef struct StateLayer {
    uintptr_t address, vtable, parent;
    uint32_t flags;
} StateLayer;
typedef struct StateList {
    uintptr_t array;
    uint32_t count;
    StateLayer entries[32];
} StateList;
typedef struct StateSample {
    StateNode nodes[64];
    unsigned depth;
    uintptr_t model, callback, context, base_root, special_root;
    uintptr_t hover, focus, pending_focus, capture, dragged, drag_target;
    StateList priority[3], excluded;
    uintptr_t popup_array;
    uint32_t popup_count;
    uintptr_t popup_window[32], popup_owner[32];
    unsigned char popup_flags[32];
    unsigned char button_state[3];
    int32_t actions[20];
    HWND window, foreground, active_window, focus_window, capture_window;
    DWORD window_thread, foreground_pid;
} StateSample;
static const unsigned primary_action_counts[20] = {
    0x2DC,0x31C,0x33C,0x2FC,0x47C,0x49C,0x4BC,0x4DC,0x3DC,0x3FC,
    0x41C,0x43C,0x5BC,0x5DC,0x5FC,0x61C,0x51C,0x53C,0x55C,0x57C
};
static HWND state_window;
static DWORD state_window_thread;
static BOOL CALLBACK state_find_window(HWND window, LPARAM pid) {
    DWORD owner = 0;
    DWORD thread = GetWindowThreadProcessId(window, &owner);
    if (owner == (DWORD)pid && IsWindowVisible(window) && !GetWindow(window, GW_OWNER)) {
        if (state_window) { state_window_thread = 0; return FALSE; }
        state_window = window;
        state_window_thread = thread;
    }
    return TRUE;
}
static BOOL state_layer(uintptr_t address, StateLayer *out) {
    out->address = address;
    if (!address) return TRUE;
    return read_exact(address, &out->vtable, 8) &&
           read_exact(address+0xD8u, &out->flags, 4) &&
           read_exact(address+0xF0u, &out->parent, 8);
}
static BOOL state_list(uintptr_t context, unsigned offset, StateList *out) {
    uintptr_t repeat_array;
    uint32_t repeat_count;
    uintptr_t pointers[32], repeat[32];
    if (!read_exact(context+offset, &out->array, 8) ||
        !read_exact(context+offset+12u, &out->count, 4) || out->count > 32u ||
        (out->count && (!out->array || !read_exact(out->array, pointers, out->count*8u) ||
                       !read_exact(out->array, repeat, out->count*8u) ||
                       memcmp(pointers, repeat, out->count*8u)))) return FALSE;
    for (unsigned i = 0; i < out->count; ++i)
        if (!state_layer(pointers[i], &out->entries[i])) return FALSE;
    return read_exact(context+offset, &repeat_array, 8) && repeat_array == out->array &&
           read_exact(context+offset+12u, &repeat_count, 4) && repeat_count == out->count;
}
static BOOL state_model(uintptr_t button, uintptr_t *model_out, uintptr_t *callback_out) {
    uintptr_t row, table, table_again, property=0, list, records, widget, model, callback;
    uint32_t mask, count, type, registered;
    unsigned char overflow, tag, model_bytes[0x50], repeat[0x50];
    if(!read_exact(button+0xF0u,&row,8) || !linked_child(row,button) ||
       !read_exact(row+0x1B0u,&table,8) || !table ||
       !read_exact(row+0x1BCu,&mask,4) || mask>63 || ((mask+1u)&mask) ||
       !read_exact(row+0x1C0u,&overflow,1) || overflow>16) return FALSE;
    for(unsigned i=0;i<mask+1u+overflow;++i) {
        unsigned char entry[48]; uintptr_t key;
        if(!read_exact(table+48u*i,entry,sizeof(entry))) return FALSE;
        if(!entry[4]) continue;
        memcpy(&key,entry+8,8);
        if((key&~(uintptr_t)1u)!=target_base+0x75ED470u) continue;
        if(property) return FALSE;
        property=table+48u*i+16u;
        if(key&1u) memcpy(&property,entry+16,8);
    }
    if(!property || !read_exact(row+0x1B0u,&table_again,8) || table_again!=table ||
       !read_exact(property,&list,8) || !read_exact(list+0x90u,&records,8) ||
       !read_exact(list+0x9Cu,&count,4) || count!=1 ||
       !read_exact(records,&widget,8) || widget!=button ||
       !read_exact(records+8u,&model,8) ||
       !read_exact(records+0x38u,&tag,1) || tag!=1 ||
       !read_exact(records+0x40u,&type,4) ||
       !read_exact(target_base+0x844E208u,&registered,4) || type!=registered || !registered ||
       !read_exact(model,model_bytes,sizeof(model_bytes)) ||
       !read_exact(model,repeat,sizeof(repeat)) || memcmp(model_bytes,repeat,sizeof(repeat)) ||
       model_bytes[0]!='O' || model_bytes[1]!='K' || model_bytes[2] || model_bytes[15]!=2) return FALSE;
    memcpy(&callback,model_bytes+0x48u,8);
    if(!callback) return FALSE;
    *model_out=model; *callback_out=callback;
    return TRUE;
}
static BOOL state_context(uintptr_t context, StateSample *out) {
    out->context=context;
    if(!context || !read_exact(context+0xD8u,&out->base_root,8) ||
       !read_exact(context+0xE0u,&out->special_root,8) ||
       !read_exact(context+0x110u,&out->hover,8) ||
       !read_exact(context+0x118u,&out->focus,8) ||
       !read_exact(context+0x120u,&out->pending_focus,8) ||
       !read_exact(context+0x130u,&out->capture,8) ||
       !read_exact(context+0x148u,&out->dragged,8) ||
       !read_exact(context+0x150u,&out->drag_target,8) ||
       !state_list(context,0x2C0u,&out->priority[0]) ||
       !state_list(context,0x2F0u,&out->priority[1]) ||
       !state_list(context,0x308u,&out->priority[2]) ||
       !state_list(context,0x2D8u,&out->excluded) ||
       !read_exact(context+0x1C0u,&out->popup_array,8) ||
       !read_exact(context+0x1CCu,&out->popup_count,4) || out->popup_count>32) return FALSE;
    for(unsigned i=0;i<out->popup_count;++i) {
        uintptr_t entry=out->popup_array+0x20u*i;
        if(!out->popup_array || !read_exact(entry,&out->popup_window[i],8) ||
           !read_exact(entry+8u,&out->popup_owner[i],8) ||
           !read_exact(entry+0x10u,&out->popup_flags[i],1)) return FALSE;
    }
    return TRUE;
}
static void state_tree(uintptr_t at, unsigned depth, unsigned *budget) {
    uintptr_t vt,parent,array,children[64],material=0,mvt=0,pointfn=0;
    uint32_t flags,count;
    unsigned char name[16];
    if(!at || depth>16 || !*budget || !read_exact(at,&vt,8) ||
       !read_exact(at+0xF0u,&parent,8) || !read_exact(at+0xD8u,&flags,4) ||
       !read_exact(at+0xF8u,&array,8) || !read_exact(at+0x104u,&count,4) || count>64 ||
       (count && (!array || !read_exact(array,children,count*8u)))) {
        printf("SPECIAL_TREE_REJECTED depth=%u addr=%llx\n",depth,(unsigned long long)at); return;
    }
    --*budget;
    ZeroMemory(name,sizeof(name)); read_exact(at+0x198u,name,sizeof(name));
    read_exact(at+0xD0u,&material,8);
    if(material && read_exact(material,&mvt,8)) read_exact(mvt+0x30u,&pointfn,8);
    printf("SPECIAL_NODE depth=%u addr=%llx vt_rva=%llx parent=%llx flags=%05X children=%u name_bytes=",depth,
        (unsigned long long)at,(unsigned long long)(vt-target_base),(unsigned long long)parent,flags&0xFFFFFu,count);
    for(unsigned i=0;i<16;++i) printf("%02X",name[i]);
    printf(" material_vt_rva=%llx point_fn_rva=%llx\n",mvt?(unsigned long long)(mvt-target_base):0ULL,
        pointfn?(unsigned long long)(pointfn-target_base):0ULL);
    for(unsigned i=0;i<count;++i) {
        if(!linked_child(at,children[i])) { printf("SPECIAL_TREE_LINK_REJECTED\n"); return; }
        state_tree(children[i],depth+1u,budget);
    }
}
static BOOL state_sample(const Found *found, const Tester *saved, StateSample *out) {
    Tester current;
    uintptr_t at, cbvt = 0, cbfn = 0, cbowner = 0, nested = 0, modelcb = 0;
    GUITHREADINFO info;
    ZeroMemory(out, sizeof(*out));
    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    if (!tester_context(found, saved, &current) || !gui_roots_match_found(found) ||
        current.ok_button != observed_button || current.window != observed_window ||
        !observed_model || !observed_callback) return FALSE;
    /* The chain is rediscovered before use; these are only identities from
     * that discovery, never reused after tester/root validation fails. */
    out->model = observed_model;
    out->callback = observed_callback;
    uintptr_t fresh_model, fresh_callback;
    if (!state_model(current.ok_button,&fresh_model,&fresh_callback) || fresh_model!=out->model || fresh_callback!=out->callback ||
        !read_exact(out->model+0x48u, &modelcb, 8) || modelcb != out->callback ||
        !read_exact(out->callback, &cbvt, 8) || cbvt != target_base+0x6563800u ||
        !read_exact(cbvt+0x10u, &cbfn, 8) || cbfn != target_base+0x311AB70u ||
        !read_exact(out->callback+8u, &cbowner, 8) || cbowner != current.window ||
        !read_exact(out->callback+0x48u, &nested, 8) || nested) return FALSE;
    at = current.ok_button;
    while (at && out->depth < 64u) {
        StateNode *node = &out->nodes[out->depth++];
        uintptr_t material_vt = 0;
        node->address = at;
        if (!read_exact(at, &node->vtable, 8) ||
            !read_exact(at+0xD0u, &node->material, 8) ||
            !read_exact(at+0xD8u, &node->flags, 4) ||
            !read_exact(at+0xE0u, &node->context, 8) ||
            !read_exact(at+0xF0u, &node->parent, 8) ||
            !read_exact(at+0x110u, node->alpha, 8) ||
            !read_exact(at+0x118u, &node->scale, 4) ||
            !read_exact(at+0x11Cu, &node->inherited_scale, 4) ||
            !read_exact(at+0x120u, node->position, 8) ||
            !read_exact(at+0x130u, node->size, 8) ||
            !read_exact(at+0x150u, node->layout, 8)) return FALSE;
        node->flags &= 0xFFFFFu;
        if (node->material && read_exact(node->material, &material_vt, 8))
            read_exact(material_vt+0x30u, &node->point_function, 8);
        if (out->depth == 1u) out->context = node->context;
        if (node->context != out->context) return FALSE;
        for (unsigned i = 0; i+1u < out->depth; ++i)
            if (out->nodes[i].address == node->parent) return FALSE;
        if (node->parent && !linked_child(node->parent, at)) return FALSE;
        at = node->parent;
    }
    if (at || !out->context) return FALSE;
    if (!read_exact(current.ok_button+0x8E8u, &out->button_state[0], 1) ||
        !read_exact(current.ok_button+0x8ECu, &out->button_state[1], 1) ||
        !read_exact(current.ok_button+0x8F8u, &out->button_state[2], 1)) return FALSE;
    for (unsigned i = 0; i < 20; ++i)
        if (!read_exact(current.ok_button+primary_action_counts[i], &out->actions[i], 4) ||
            out->actions[i] < 0 || out->actions[i] > 128) return FALSE;
    if(!state_context(out->context,out)) return FALSE;
    out->window = state_window;
    out->window_thread = state_window_thread;
    out->foreground = GetForegroundWindow();
    GetWindowThreadProcessId(out->foreground, &out->foreground_pid);
    if (!state_window_thread || !GetGUIThreadInfo(state_window_thread, &info)) return FALSE;
    out->active_window = info.hwndActive;
    out->focus_window = info.hwndFocus;
    out->capture_window = info.hwndCapture;
    return gui_roots_match_found(found) && tester_context(found, saved, &current) &&
           state_model(current.ok_button,&fresh_model,&fresh_callback) &&
           fresh_model==out->model && fresh_callback==out->callback;
}
static void state_print(const StateSample *sample, unsigned id) {
    SYSTEMTIME utc;
    GetSystemTime(&utc);
    printf("STATE id=%u utc=%04u-%02u-%02uT%02u:%02u:%02u.%03uZ context=%llx model=%llx callback=%llx\n",
        id, utc.wYear,utc.wMonth,utc.wDay,utc.wHour,utc.wMinute,utc.wSecond,utc.wMilliseconds,
        (unsigned long long)sample->context,(unsigned long long)sample->model,(unsigned long long)sample->callback);
    if(sample->model) printf("WIN32 hwnd=%llx thread=%lu foreground=%llx foreground_pid=%lu active=%llx focus=%llx capture=%llx\n",
        (unsigned long long)(uintptr_t)sample->window,(unsigned long)sample->window_thread,
        (unsigned long long)(uintptr_t)sample->foreground,(unsigned long)sample->foreground_pid,
        (unsigned long long)(uintptr_t)sample->active_window,(unsigned long long)(uintptr_t)sample->focus_window,
        (unsigned long long)(uintptr_t)sample->capture_window);
    for (unsigned i = 0; i < sample->depth; ++i) {
        const StateNode *n = &sample->nodes[i];
        printf("ANCESTOR depth=%u addr=%llx vt_rva=%llx parent=%llx flags=%05X alpha=%g,%g effective=%g scale=%g inherited=%g pos=%g,%g size=%g,%g layout=",
            i,(unsigned long long)n->address,(unsigned long long)(n->vtable-target_base),
            (unsigned long long)n->parent,n->flags,n->alpha[0],n->alpha[1],n->alpha[0]*n->alpha[1],n->scale,n->inherited_scale,
            n->position[0],n->position[1],n->size[0],n->size[1]);
        for (unsigned j=0;j<8;++j) printf("%02X",n->layout[j]);
        printf(" material=%llx point_fn_rva=%llx\n",(unsigned long long)n->material,
               n->point_function ? (unsigned long long)(n->point_function-target_base) : 0ULL);
    }
    if(sample->model) {
        printf("BUTTON_STATE E8=%02X EC=%02X F8=%02X primary_counts=",sample->button_state[0],sample->button_state[1],sample->button_state[2]);
        for (unsigned i=0;i<20;++i) printf("%s%X:%d",i?",":"",primary_action_counts[i],sample->actions[i]);
        printf("\n");
    }
    printf("CONTEXT base=%llx special=%llx hover=%llx focus=%llx pending=%llx capture=%llx dragged=%llx drag_target=%llx\n",
        (unsigned long long)sample->base_root,(unsigned long long)sample->special_root,
        (unsigned long long)sample->hover,(unsigned long long)sample->focus,(unsigned long long)sample->pending_focus,
        (unsigned long long)sample->capture,(unsigned long long)sample->dragged,(unsigned long long)sample->drag_target);
    for (unsigned l=0;l<4;++l) {
        const StateList *list=l<3?&sample->priority[l]:&sample->excluded;
        printf("LAYER_LIST kind=%u array=%llx count=%u\n",l,(unsigned long long)list->array,list->count);
        for (unsigned i=0;i<list->count;++i) {
            const StateLayer *e=&list->entries[i];
            printf("LAYER index=%u addr=%llx vt_rva=%llx parent=%llx flags=%05X\n",i,
                (unsigned long long)e->address,(unsigned long long)(e->vtable-target_base),
                (unsigned long long)e->parent,e->flags&0xFFFFFu);
        }
    }
    printf("POPUP_STACK array=%llx count=%u\n",(unsigned long long)sample->popup_array,sample->popup_count);
    for(unsigned i=0;i<sample->popup_count;++i)
        printf("POPUP index=%u window=%llx owner=%llx flags=%02X\n",i,
            (unsigned long long)sample->popup_window[i],(unsigned long long)sample->popup_owner[i],sample->popup_flags[i]);
    fflush(stdout);
}
int main(int argc, char **argv) {
    DWORD pid;
    HANDLE snapshot;
    MODULEENTRY32W module;
    FILETIME created,ended,kernel,user;
    ULONGLONG started;
    StateSample previous;
    BOOL have_previous=FALSE, reported=FALSE;
    unsigned samples=0, rejected=0, changes=0;
    BOOL menu_context_only=argc==3 && !strcmp(argv[2],"--menu-context");
    if((argc!=2 && !menu_context_only) || !(pid=(DWORD)strtoul(argv[1],NULL,10))) return 1;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    if(!target_handle || !GetProcessTimes(target_handle,&created,&ended,&kernel,&user)) return 2;
    snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    ZeroMemory(&module,sizeof(module)); module.dwSize=sizeof(module);
    if(snapshot==INVALID_HANDLE_VALUE || !Module32FirstW(snapshot,&module) || _wcsicmp(module.szModule,L"eu5.exe")) return 3;
    target_base=(uintptr_t)module.modBaseAddr; CloseHandle(snapshot);
    if(!exact_game_hash()) return 4;
    printf("STATE_READ_ONLY pid=%lu creation=%llu base=%llx duration_ms=%u mode=%s\n",(unsigned long)pid,
        ((unsigned long long)created.dwHighDateTime<<32)|created.dwLowDateTime,(unsigned long long)target_base,
        menu_context_only?5000u:120000u,menu_context_only?"menu-context":"tester");
    fflush(stdout); started=GetTickCount64();
    while(GetTickCount64()-started<(menu_context_only?5000u:120000u) && WaitForSingleObject(target_handle,0)==WAIT_TIMEOUT) {
        Found found; Tester tester;
        ZeroMemory(&found,sizeof(found));
        if(!menu_context_only && discover_gui_dialogs_from_roots(&found) && find_tester(&found,&tester) && tool_dialogs_state(&found,tester.root)) {
            StateSample first, second;
            /* Re-establish model membership each time; metadata dumps are deduplicated. */
            observed_model=observed_callback=0;
            observed_window=tester.window; observed_button=tester.ok_button;
            state_model(tester.ok_button,&observed_model,&observed_callback);
            if(!reported && observed_callback) {
                reported=report_tester(&found,&tester);
                if(reported) {
                    uintptr_t context=0,special=0; unsigned budget=256;
                    if(read_exact(tester.ok_button+0xE0u,&context,8) && read_exact(context+0xE0u,&special,8))
                        state_tree(special,0,&budget);
                }
            }
            if(!state_window_thread) {
                state_window=NULL;
                EnumWindows(state_find_window,(LPARAM)pid);
            }
            if(state_sample(&found,&tester,&first) && state_sample(&found,&tester,&second) &&
                !memcmp(&first,&second,sizeof(first))) {
                ++samples;
                if(!have_previous || memcmp(&first,&previous,sizeof(first))) {
                    state_print(&first,++changes); previous=first; have_previous=TRUE;
                }
            } else { ++rejected; have_previous=FALSE; }
        } else {
            /* Do not touch remembered objects when the identity/context is lost. */
            observed_model=observed_callback=observed_window=observed_button=0;
            have_previous=FALSE;
            if((reported || menu_context_only) && discover_gui_from_roots(&found,NULL) && tool_dialogs_empty(&found)) {
                Menu menu={0}; menu.found=found;
                if(build_menu_from_found(&menu)) {
                    StateSample inverse={0}, again={0}; uintptr_t context=0;
                    if(read_exact(found.settings.address+0xE0u,&context,8) &&
                       state_context(context,&inverse) && state_context(context,&again) &&
                       !memcmp(&inverse,&again,sizeof(inverse))) {
                        printf("MENU_CONTEXT_INVERSE tool_dialogs_empty=1 context=%llx\n",(unsigned long long)context);
                        state_print(&inverse,++changes);
                        unsigned budget=256; state_tree(inverse.special_root,0,&budget);
                    } else { printf("MENU_CONTEXT_REJECTED\n"); CloseHandle(target_handle); return 7; }
                    printf("STATE_END tester_gone=1 menu_recognized=1 samples=%u rejected=%u changes=%u elapsed_ms=%llu\n",
                        samples,rejected,changes,GetTickCount64()-started);
                    CloseHandle(target_handle); return (samples || menu_context_only)?0:6;
                }
            }
        }
        fflush(stdout); Sleep(250);
    }
    printf("STATE_END tester_gone=0 samples=%u rejected=%u changes=%u\n",samples,rejected,changes);
    CloseHandle(target_handle); return (!menu_context_only && samples)?0:6;
}
