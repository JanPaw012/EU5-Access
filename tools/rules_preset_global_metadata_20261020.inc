/* Read-only global input metadata for the pinned session49 helper.
 * DC9E30 inserts entries at context+1D8: owner, closure, closure pointer,
 * priority, stride50. Only the exact 630E2C0 closure has a read receiver.
 * This is discovery metadata, not proof of an Escape recipient or actor. */
#define MRG20_PRIORITY_LIMIT 128u
#define MRG20_PROFILE_LIMIT 4096u
typedef struct Mrg20ThreadBasic {
    LONG status;uintptr_t teb,pid,tid,affinity;LONG priority,base_priority;
} Mrg20ThreadBasic;
_Static_assert(sizeof(Mrg20ThreadBasic)==48u,"Win64 THREAD_BASIC_INFORMATION");
typedef LONG (WINAPI *Mrg20QueryThread)(HANDLE,ULONG,void *,ULONG,ULONG *);
typedef struct Mrg20Window {HWND window;DWORD thread;unsigned count;} Mrg20Window;
typedef struct Mrg20Thread {
    uintptr_t hwnd,teb,tls_array,tls_block,record,context;
    uint32_t thread,gui_init,gui_index,primary_init;
    unsigned char primary,secondary,record_initialized;
} Mrg20Thread;
static BOOL CALLBACK mrg20_window_visit(HWND window,LPARAM opaque) {
    Mrg20Window *out=(Mrg20Window *)opaque;DWORD pid=0,tid=GetWindowThreadProcessId(window,&pid);
    if(pid==target_id && IsWindowVisible(window) && !GetWindow(window,GW_OWNER)) {
        ++out->count;out->window=window;out->thread=tid;
    }
    return TRUE;
}
/* Resolve the getter through the actual HWND thread. No guessed TLS index,
 * current helper TEB, initializer, suspend, context write or game call. */
static BOOL mrg20_thread_sample(uintptr_t expected,Mrg20Thread *out) {
    Mrg20Window first={0},last={0};Mrg20ThreadBasic a={0},b={0};ULONG returned=0;
    if(!EnumWindows(mrg20_window_visit,(LPARAM)&first) || first.count!=1u || !first.thread)return FALSE;
    HMODULE ntdll=GetModuleHandleW(L"ntdll.dll");
    Mrg20QueryThread query=ntdll?(Mrg20QueryThread)(void *)GetProcAddress(ntdll,"NtQueryInformationThread"):NULL;
    if(!query)return FALSE;
    HANDLE thread=OpenThread(THREAD_QUERY_INFORMATION|SYNCHRONIZE,FALSE,first.thread);
    if(!thread)return FALSE;BOOL ready=FALSE;
    if(WaitForSingleObject(thread,0)!=WAIT_TIMEOUT || query(thread,0,&a,sizeof(a),&returned)!=0 ||
       returned!=sizeof(a) || a.status!=STILL_ACTIVE || a.pid!=target_id || a.tid!=first.thread || !ld_pointer(a.teb))goto done;
    out->hwnd=(uintptr_t)first.window;out->thread=first.thread;out->teb=a.teb;
    if(!read_exact(a.teb+0x58u,&out->tls_array,8) || !ld_pointer(out->tls_array) ||
       !read_exact(out->tls_array,&out->tls_block,8) || !ld_pointer(out->tls_block) ||
       !read_exact(out->tls_block+0x49E0u,&out->primary_init,4) || !(out->primary_init&1u) ||
       !read_exact(out->tls_block+0x49ACu,&out->primary,1) || out->primary!=1u ||
       !read_exact(out->tls_block+0x49ADu,&out->secondary,1) || out->secondary ||
       !read_exact(out->tls_block+0x4A28u,&out->gui_init,4) || !(out->gui_init&1u) ||
       !read_exact(out->tls_block+0x47A8u,&out->gui_index,4) || out->gui_index>=16u)goto done;
    out->record=target_base+0x75DE0A8u+(uintptr_t)out->gui_index*16u;
    if(!read_exact(out->record,&out->context,8) || out->context!=expected ||
       !read_exact(out->record+8u,&out->record_initialized,1) || out->record_initialized!=1u ||
       !EnumWindows(mrg20_window_visit,(LPARAM)&last) || last.count!=1u ||
       last.window!=first.window || last.thread!=first.thread ||
       query(thread,0,&b,sizeof(b),&returned)!=0 || returned!=sizeof(b) || b.status!=STILL_ACTIVE ||
       b.teb!=a.teb || b.pid!=a.pid || b.tid!=a.tid || WaitForSingleObject(thread,0)!=WAIT_TIMEOUT)goto done;
    ready=TRUE;
done:CloseHandle(thread);return ready;
}
typedef struct Mrg20Priority {
    uintptr_t owner,callback,callback_vt,invoke,body,receiver,receiver_vt,method;
    int32_t priority;
    unsigned known,owner_matches;
} Mrg20Priority;
typedef struct Mrg20Slot {
    unsigned char present; signed char tag; unsigned char keyboard[16];
} Mrg20Slot;
typedef struct Mrg20Action {uint32_t id;Mrg20Slot slot[3];} Mrg20Action;
typedef struct Mrg20Metadata {
    uintptr_t context,profile;
    Mrg20Thread thread;
    LoadGameVector priorities,actions;
    Mrg20Priority priority[MRG20_PRIORITY_LIMIT];
    Mrg20Action action[MRG20_PROFILE_LIMIT];
    unsigned stage,index,known,escape_slots;
} Mrg20Metadata;
static BOOL mrg20_sample(uintptr_t context,Mrg20Metadata *m) {
    m->context=context;m->stage=1u;
    if(!ld_pointer(context) || !mrg20_thread_sample(context,&m->thread) ||
       !ld_vector(context+0x1D8u,MRG20_PRIORITY_LIMIT,0x50u,&m->priorities))return FALSE;
    m->stage=2u;
    for(unsigned i=0;i<(unsigned)m->priorities.count;++i) {
        Mrg20Priority *p=&m->priority[i];uintptr_t at=m->priorities.array+(uintptr_t)i*0x50u;m->index=i;
        if(!read_exact(at,&p->owner,8) || !read_exact(at+0x40u,&p->callback,8) || !ld_pointer(p->callback) ||
           !read_exact(at+0x48u,&p->priority,4) || !read_exact(p->callback,&p->callback_vt,8) ||
           !mrk20_rva(p->callback_vt) || !read_exact(p->callback_vt+0x10u,&p->invoke,8) || !mrk20_rva(p->invoke))return FALSE;
        if(p->callback_vt==target_base+0x630E2C0u) {
            if(!read_exact(p->callback+8u,&p->body,8) || p->body!=target_base+0xE87208u ||
               !read_exact(p->callback+0x18u,&p->receiver,8) || !ld_pointer(p->receiver) ||
               !read_exact(p->receiver,&p->receiver_vt,8) || !mrk20_rva(p->receiver_vt) ||
               !read_exact(p->receiver_vt+0x70u,&p->method,8) || !mrk20_rva(p->method))return FALSE;
            p->known=1u;p->owner_matches=p->owner==p->receiver;++m->known;
        }
    }
    m->stage=3u;
    if(!read_exact(target_base+0x83FF680u,&m->profile,8) || !ld_pointer(m->profile) ||
       !ld_vector(m->profile+0x20u,MRG20_PROFILE_LIMIT,0xB8u,&m->actions))return FALSE;
    m->stage=4u;
    for(unsigned i=0;i<(unsigned)m->actions.count;++i) {
        Mrg20Action *a=&m->action[i];uintptr_t at=m->actions.array+(uintptr_t)i*0xB8u;m->index=i;
        if(!read_exact(at,&a->id,4))return FALSE;
        for(unsigned j=0;j<i;++j)if(m->action[j].id==a->id)return FALSE;
        for(unsigned j=0;j<3u;++j) {
            Mrg20Slot *s=&a->slot[j];uintptr_t field=at+0x34u+(uintptr_t)j*0x2Cu;
            if(!read_exact(field+0x28u,&s->present,1) || s->present>1u)return FALSE;
            if(!s->present)continue;
            if(!read_exact(field+0x24u,&s->tag,1) || s->tag< -1 || s->tag>2)return FALSE;
            if(s->tag!=0)continue;
            if(!read_exact(field,s->keyboard,sizeof(s->keyboard)))return FALSE;
            uint32_t key=0,mods=0;memcpy(&key,s->keyboard,4);memcpy(&mods,s->keyboard+4u,4);
            if(key==27u && !mods)++m->escape_slots;
        }
    }
    m->stage=m->index=0u;return TRUE;
}
static void mrg20_print(unsigned round,const Mrg20Metadata *m) {
    printf("MRG20_CURRENT round=%u priority_count=%d known_global_instances=%u profile_actions=%d escape_slots=%u hwnd_thread=%u gui_index=%u getter_context_equal=1 thread_query_pre_post=1 full_priority_metadata=1 native_winner_proof=0 callback_result_proof=0 names=0\n",
        round,m->priorities.count,m->known,m->actions.count,m->escape_slots,m->thread.thread,m->thread.gui_index);
    for(unsigned i=0;i<(unsigned)m->priorities.count;++i) {
        const Mrg20Priority *p=&m->priority[i];
        printf("MRG20_PRIORITY round=%u index=%u priority=%ld callback_vt_rva=%X invoke_rva=%X known=%u body_rva=%X owner_matches=%u receiver_vt_rva=%X method_rva=%X\n",
            round,i,(long)p->priority,mrk20_rva(p->callback_vt),mrk20_rva(p->invoke),p->known,mrk20_rva(p->body),p->owner_matches,
            mrk20_rva(p->receiver_vt),mrk20_rva(p->method));
    }
    for(unsigned i=0;i<(unsigned)m->actions.count;++i)for(unsigned j=0;j<3u;++j) {
        const Mrg20Slot *s=&m->action[i].slot[j];uint32_t key=0,mods=0;
        if(!s->present || s->tag!=0)continue;
        memcpy(&key,s->keyboard,4);memcpy(&mods,s->keyboard+4u,4);
        if(key==27u && !mods)printf("MRG20_ESCAPE_SLOT round=%u action_id=%u slot=%u key=27 modifiers=0 action_name_proof=0\n",round,m->action[i].id,j);
    }
}
