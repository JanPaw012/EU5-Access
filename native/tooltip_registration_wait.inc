#ifndef EU5ACCESS_TOOLTIP_REGISTRATION_WAIT
#define EU5ACCESS_TOOLTIP_REGISTRATION_WAIT
/* A negative progress hint only: pending native Remove is not drained yet.
 * Two equal, bounded metadata samples may skip an expensive source proof.
 * FALSE falls through to the complete registration checks; TRUE never admits
 * Add, observer ARM, text or an action. No state/cache survives this call. */
typedef struct TtrWaitTarget {
    uintptr_t source,context,owner,post_entry;
    uint64_t post_id;TnfRoute route;const TnfCallback *post_callback;
} TtrWaitTarget;
typedef struct TtrWaitSample {
    uintptr_t source_context,owner,array,functor,vt,invoke,function,opaque;
    uint64_t id;uint32_t capacity,count,iteration[2],pending;
    unsigned char processing;
} TtrWaitSample;
static BOOL ttr_wait_sample(const TtrWaitTarget *t,TtrWaitSample *s) {
    ZeroMemory(s,sizeof(*s));
    if(!read_exact(t->source+0xE0u,&s->source_context,8) || s->source_context!=t->context ||
       !read_exact(t->context+0x430u,&s->owner,8) || s->owner!=t->owner ||
       !read_exact(t->context+0x168u,&s->processing,1) || (s->processing&8u) ||
       !read_exact(t->owner+0x18u,s->iteration,8) || s->iteration[0] || s->iteration[1] ||
       !read_exact(t->owner+0x30u,&s->pending,4) || !s->pending || s->pending>TNF_LIST_LIMIT ||
       !read_exact(t->owner+0x48u,&s->array,8) || !tte_pointer(s->array) ||
       !read_exact(t->owner+0x50u,&s->capacity,4) ||
       !read_exact(t->owner+0x54u,&s->count,4) || !s->count || s->count>TNF_LIST_LIMIT ||
       s->capacity<s->count || s->capacity>TNF_LIST_LIMIT ||
       s->array>UINTPTR_MAX-(uintptr_t)s->count*0x48u || t->post_entry<s->array ||
       t->post_entry-s->array>=(uintptr_t)s->count*0x48u || (t->post_entry-s->array)%0x48u ||
       !read_exact(t->post_entry,&s->id,8) || s->id!=t->post_id ||
       !read_exact(t->post_entry+0x40u,&s->functor,8) || !tte_pointer(s->functor) ||
       !read_exact(s->functor,&s->vt,8) || s->vt!=t->route.wrapper_vtable ||
       !read_exact(s->vt+0x10u,&s->invoke,8) || s->invoke!=t->route.invoke ||
       !read_exact(s->functor+8u,&s->function,8) || s->function!=tnf_function(1) ||
       !read_exact(s->functor+0x10u,&s->opaque,8) || s->opaque!=(uintptr_t)t->post_callback)return FALSE;
    return TRUE;
}
static BOOL ttr_pending_remove(const TtrWaitTarget *t) {
    TtrWaitSample a={0},b={0};
    return t && tte_pointer(t->source) && tte_pointer(t->context) && tte_pointer(t->owner) &&
        t->owner<=UINTPTR_MAX-0x90u && tte_pointer(t->post_entry) && t->post_id && t->post_callback &&
        ttr_wait_sample(t,&a) && ttr_wait_sample(t,&b) && !memcmp(&a,&b,sizeof(a));
}
#endif
