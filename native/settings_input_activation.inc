#ifndef EU5ACCESS_SETTINGS_INPUT_ACTIVATION
#define EU5ACCESS_SETTINGS_INPUT_ACTIVATION
/* Exact-build native input actor. The GUI action arrays contain copies;
 * every mutation resolves the current profile by its unique public ID.
 * Native calls and the receiving byte belong exclusively to the game HWND
 * thread. No input conversion, profile serializer or guessed OS path. */
enum { SI_OP_SHOW,SI_OP_FILENAME,SI_OP_PROFILE_SAVE,SI_OP_PROFILE_LOAD,
       SI_OP_PROFILE_DEFAULT,SI_OP_CANCEL,SI_OP_CLEAR,SI_OP_CONFIRM,SI_OP_CAPTURE,SI_OP_RESTORE };
#define SI_FILENAME_LIMIT 255u
typedef struct StInputNativeStamp {
    SettingsLayout layout;SettingsModel model;
    uintptr_t popup,source_action,actual_action,manager;uint32_t id;
    unsigned slot,operation;LONG generation;DWORD tick;
    StInputValue original,desired;
    BOOL verified,closed,capturing,formatted,native_valid;WCHAR display[ST_TEXT_LIMIT];
    BOOL warning_formatted;WCHAR warning[1024];
} StInputNativeStamp;
typedef struct SiActionValue { uint32_t id;StInputValue slot[3]; } SiActionValue;
typedef struct SiGlobalSnapshot {
    uintptr_t profile,array,notify_manager;int32_t count,capacity;
    uintptr_t contexts;int32_t context_count,context_capacity;
    SiActionValue action[SI_GLOBAL_ACTION_LIMIT];
} SiGlobalSnapshot;
typedef struct SiNativeSession {
    Menu menu;SettingsLayout layout;SettingsModel model;SettingsItem item;
    StInputNativeStamp stamp;HWND hwnd;DWORD thread;
    BOOL owns_popup;LONG serial;
} SiNativeSession;
typedef struct SiFilenameBaseline {
    SettingsLayout layout;SettingsModel model;WCHAR draft[ST_TEXT_LIMIT];BOOL verified;
} SiFilenameBaseline;
static SRWLOCK si_native_lock=SRWLOCK_INIT;
static SiNativeSession si_native_session;
static SiGlobalSnapshot *si_baseline;
static SettingsLayout si_baseline_layout;
static SettingsModel si_baseline_model;
static SiFilenameBaseline si_filename_baseline;
static LONG si_session_serial;

/* Selection is presentation state. The baseline must survive switching
 * Bindings -> Audio -> Restore, while retaining the whole physical graph. */
static BOOL si_same_graph(const SettingsModel *a,const SettingsModel *b) {
    if(!a || !b || a->address!=b->address || a->window!=b->window || a->data!=b->data ||
       a->record!=b->record || a->records!=b->records || a->pages!=b->pages ||
       !a->page_count || a->page_count>ST_PAGE_LIMIT || a->page_count!=b->page_count) return FALSE;
    for(unsigned i=0;i<a->page_count;++i) {
        const SettingsPage *x=&a->page[i],*y=&b->page[i];
        if(x->address!=y->address || x->groups!=y->groups || x->group_count!=y->group_count ||
           x->id_hash!=y->id_hash || x->id_valid!=y->id_valid) return FALSE;
    }
    return TRUE;
}
static BOOL si_same_layout(const SettingsLayout *a,const SettingsLayout *b) {
    return a && b && a->window==b->window && a->context==b->context && a->root==b->root;
}
/* A user-entered filename is a single basename, never an OS path. The old
 * form draft has a separate restorable predicate: Undo may restore an empty
 * original draft and does not perform file I/O or normalize its contents. */
static BOOL si_filename_valid(const WCHAR *text) {
    unsigned length=0,stem=0;WCHAR reserved[9]={0};
    if(!text) return FALSE;
    while(length<=SI_FILENAME_LIMIT && text[length]) {
        WCHAR c=text[length];
        if(c<32 || c==L'/' || c==L'\\' || c==L':' || c==L'<' || c==L'>' || c==L'"' ||
           c==L'|' || c==L'?' || c==L'*') return FALSE;
        ++length;
    }
    if(!length || length>SI_FILENAME_LIMIT || text[length-1]==L'.' || text[length-1]==L' ') return FALSE;
    while(stem<length && text[stem]!=L'.' && stem<8) {reserved[stem]=text[stem];++stem;}
    BOOL small_stem=stem==length || (stem<length && text[stem]==L'.');
    if(small_stem && (!_wcsicmp(reserved,L"CON") || !_wcsicmp(reserved,L"PRN") || !_wcsicmp(reserved,L"AUX") ||
       !_wcsicmp(reserved,L"NUL") || !_wcsicmp(reserved,L"CONIN$") || !_wcsicmp(reserved,L"CONOUT$") ||
       (stem==4 && (!_wcsnicmp(reserved,L"COM",3) || !_wcsnicmp(reserved,L"LPT",3)) &&
        ((reserved[3]>=L'1' && reserved[3]<=L'9') || reserved[3]==0xB9 || reserved[3]==0xB2 || reserved[3]==0xB3)))) return FALSE;
    return WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,(int)length,NULL,0,NULL,NULL)>0;
}
static BOOL si_filename_restorable(const WCHAR *text) {
    if(!text) return FALSE;
    unsigned length=0;while(length<=SI_FILENAME_LIMIT && text[length]) ++length;
    return length<=SI_FILENAME_LIMIT && WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,-1,NULL,0,NULL,NULL)>0;
}
static BOOL si_filename_baseline_matches(const SiFilenameBaseline *baseline,const SettingsLayout *layout,const SettingsModel *model) {
    return baseline && baseline->verified && si_same_layout(&baseline->layout,layout) &&
        si_same_graph(&baseline->model,model) && si_filename_restorable(baseline->draft);
}
static BOOL si_filename_baseline_ensure(const SettingsDocument *doc) {
    SiFilenameBaseline baseline={0};BOOL exists,ready=FALSE;SettingsModel current;
    if(!doc || !doc->loaded || !st_model_current(doc,&current) || !si_same_graph(&current,&doc->model)) return FALSE;
    AcquireSRWLockShared(&si_native_lock);baseline=si_filename_baseline;ReleaseSRWLockShared(&si_native_lock);
    exists=baseline.verified;
    if(exists) {ready=si_filename_baseline_matches(&baseline,&doc->layout,&current);goto done;}
    if(!st_input_filename(doc,baseline.draft,ST_TEXT_LIMIT) || !si_filename_restorable(baseline.draft) ||
       !st_model_current(doc,&current) || !si_same_graph(&current,&doc->model)) goto done;
    baseline.layout=doc->layout;baseline.model=current;baseline.verified=TRUE;
    AcquireSRWLockExclusive(&si_native_lock);
    if(!si_filename_baseline.verified) {si_filename_baseline=baseline;ready=TRUE;}
    else ready=si_filename_baseline_matches(&si_filename_baseline,&doc->layout,&current);
    ReleaseSRWLockExclusive(&si_native_lock);
done:
    SecureZeroMemory(&baseline,sizeof(baseline));return ready;
}
static BOOL si_filename_baseline_copy(const SettingsDocument *doc,SiFilenameBaseline *out,BOOL *present) {
    SettingsModel current;BOOL ready=FALSE;
    if(present) *present=FALSE;
    if(!out || !present || !doc || !doc->loaded || !st_model_current(doc,&current)) return FALSE;
    SecureZeroMemory(out,sizeof(*out));
    AcquireSRWLockShared(&si_native_lock);
    if(!si_filename_baseline.verified) ready=TRUE;
    else if(si_filename_baseline_matches(&si_filename_baseline,&doc->layout,&current)) {
        *out=si_filename_baseline;*present=TRUE;ready=TRUE;
    }
    ReleaseSRWLockShared(&si_native_lock);return ready;
}
static BOOL si_filename_restore_confirmed(const SettingsDocument *doc) {
    SiFilenameBaseline baseline={0};WCHAR current[ST_TEXT_LIMIT]={0};BOOL present=FALSE,ready=FALSE;
    if(!si_filename_baseline_copy(doc,&baseline,&present)) goto done;
    ready=!present || (st_input_filename(doc,current,ST_TEXT_LIMIT) && !wcscmp(current,baseline.draft));
done:
    SecureZeroMemory(&baseline,sizeof(baseline));SecureZeroMemory(current,sizeof(current));return ready;
}
static BOOL si_value_restorable(const StInputValue *value) {
    if(!value || value->present>1 || value->type< -1 || value->type>2) return FALSE;
    unsigned active=!value->present?0u:value->type==0?16u:value->type==1?36u:value->type==2?28u:0u;
    if((!value->present && value->type!= -1) || (value->present && value->type<0)) return FALSE;
    for(unsigned i=active;i<sizeof(value->payload);++i) if(value->payload[i]) return FALSE;
    return TRUE;
}
static BOOL si_encode_union(const StInputValue *value,unsigned char out[40]) {
    if(!out) return FALSE;ZeroMemory(out,40);
    if(!si_value_restorable(value)) return FALSE;
    out[0x24]=value->present?(unsigned char)value->type:0xFF;
    if(value->present) memcpy(out,value->payload,value->type==0?16u:value->type==1?36u:28u);
    return TRUE;
}
static BOOL si_global_header(SiGlobalSnapshot *out) {
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(!out || !read_exact(base+0x83FF680u,&out->profile,8) || !out->profile ||
       out->profile>UINTPTR_MAX-0x48u || !read_exact(base+0x8355660u,&out->notify_manager,8) || !out->notify_manager ||
       !read_exact(out->profile+0x20,&out->array,8) || !read_exact(out->profile+0x28,&out->capacity,4) ||
       !read_exact(out->profile+0x2C,&out->count,4) || out->count<=0 || out->capacity<out->count ||
       out->capacity<0 || (unsigned)out->capacity>SI_GLOBAL_ACTION_LIMIT || !out->array ||
       out->array>UINTPTR_MAX-(uintptr_t)out->count*0xB8u ||
       !read_exact(out->profile+0x38,&out->contexts,8) || !read_exact(out->profile+0x40,&out->context_capacity,4) ||
       !read_exact(out->profile+0x44,&out->context_count,4) || out->context_count<0 ||
       out->context_capacity<out->context_count || out->context_capacity<0 ||
       (unsigned)out->context_capacity>SI_GLOBAL_ACTION_LIMIT ||
       (out->context_count && (!out->contexts || out->contexts>UINTPTR_MAX-(uintptr_t)out->context_count*0x20u))) return FALSE;
    return TRUE;
}
static BOOL si_same_header(const SiGlobalSnapshot *a,const SiGlobalSnapshot *b) {
    return a && b && a->profile==b->profile && a->array==b->array && a->notify_manager==b->notify_manager &&
        a->count==b->count && a->capacity==b->capacity && a->contexts==b->contexts &&
        a->context_count==b->context_count && a->context_capacity==b->context_capacity;
}
static BOOL si_snapshot_unique(const SiGlobalSnapshot *snapshot) {
    if(!snapshot || snapshot->count<=0 || (unsigned)snapshot->count>SI_GLOBAL_ACTION_LIMIT) return FALSE;
    for(int32_t i=0;i<snapshot->count;++i) {
        for(int32_t j=0;j<i;++j) if(snapshot->action[i].id==snapshot->action[j].id) return FALSE;
        for(unsigned s=0;s<3;++s) if(!si_value_restorable(&snapshot->action[i].slot[s])) return FALSE;
    }
    return TRUE;
}
static BOOL si_global_snapshot(SiGlobalSnapshot *out) {
    SiGlobalSnapshot *repeat=NULL;BOOL ok=FALSE;
    if(!out) return FALSE;SecureZeroMemory(out,sizeof(*out));
    repeat=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*repeat));
    if(!repeat || !si_global_header(out)) goto done;
    for(int32_t i=0;i<out->count;++i) {
        uintptr_t at=out->array+(uintptr_t)i*0xB8u;
        if(!read_exact(at,&out->action[i].id,4)) goto done;
        for(unsigned s=0;s<3;++s) if(!st_input_value(at,s,&out->action[i].slot[s])) goto done;
    }
    if(!si_snapshot_unique(out) || !si_global_header(repeat) || !si_same_header(out,repeat)) goto done;
    for(int32_t i=0;i<repeat->count;++i) {
        uintptr_t at=repeat->array+(uintptr_t)i*0xB8u;
        if(!read_exact(at,&repeat->action[i].id,4) || repeat->action[i].id!=out->action[i].id) goto done;
        for(unsigned s=0;s<3;++s) if(!st_input_value(at,s,&repeat->action[i].slot[s]) ||
            !st_input_equal(&out->action[i].slot[s],&repeat->action[i].slot[s])) goto done;
    }
    SecureZeroMemory(repeat,sizeof(*repeat));
    ok=si_global_header(repeat) && si_same_header(out,repeat);
done:
    if(repeat) {SecureZeroMemory(repeat,sizeof(*repeat));HeapFree(GetProcessHeap(),0,repeat);}
    if(!ok) SecureZeroMemory(out,sizeof(*out));return ok;
}
static const SiActionValue *si_snapshot_id(const SiGlobalSnapshot *snapshot,uint32_t id) {
    const SiActionValue *found=NULL;
    if(!snapshot || snapshot->count<=0 || (unsigned)snapshot->count>SI_GLOBAL_ACTION_LIMIT) return NULL;
    for(int32_t i=0;i<snapshot->count;++i) if(snapshot->action[i].id==id) {
        if(found) return NULL;found=&snapshot->action[i];
    }
    return found;
}
static BOOL si_snapshot_membership(const SiGlobalSnapshot *baseline,const SiGlobalSnapshot *current) {
    if(!si_snapshot_unique(baseline) || !si_snapshot_unique(current) || baseline->count!=current->count) return FALSE;
    for(int32_t i=0;i<baseline->count;++i) if(!si_snapshot_id(current,baseline->action[i].id)) return FALSE;
    return TRUE;
}
static BOOL si_snapshot_values_equal(const SiGlobalSnapshot *baseline,const SiGlobalSnapshot *current) {
    if(!si_snapshot_membership(baseline,current)) return FALSE;
    for(int32_t i=0;i<baseline->count;++i) {
        const SiActionValue *value=si_snapshot_id(current,baseline->action[i].id);
        for(unsigned s=0;s<3;++s) if(!st_input_equal(&baseline->action[i].slot[s],&value->slot[s])) return FALSE;
    }
    return TRUE;
}
static BOOL si_globals_digest(const SettingsDocument *doc,unsigned char out[32]) {
    SiGlobalSnapshot *snapshot=NULL;SettingsModel model,repeat;
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;DWORD length=32;BOOL ok=FALSE;
    if(!out) return FALSE;ZeroMemory(out,32);
    snapshot=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*snapshot));
    if(!doc || !snapshot || !st_model_current(doc,&model) || !si_same_graph(&model,&doc->model) ||
       model.selected!=doc->model.selected ||
       !si_global_snapshot(snapshot) || !CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) ||
       !CryptHashData(hash,(BYTE *)&snapshot->profile,sizeof(snapshot->profile),0) ||
       !CryptHashData(hash,(BYTE *)&snapshot->count,sizeof(snapshot->count),0)) goto done;
    const uintptr_t identity[8]={model.address,model.window,model.data,model.record,model.records,model.pages,model.selected,model.page_count};
    if(!CryptHashData(hash,(BYTE *)identity,sizeof(identity),0)) goto done;
    for(unsigned p=0;p<model.page_count;++p) {
        const SettingsPage *page=&model.page[p];
        const uintptr_t graph[5]={page->address,page->groups,(uintptr_t)page->group_count,page->id_hash,page->id_valid};
        if(!CryptHashData(hash,(BYTE *)graph,sizeof(graph),0)) goto done;
    }
    for(int32_t i=0;i<snapshot->count;++i) {
        if(!CryptHashData(hash,(BYTE *)&snapshot->action[i].id,sizeof(uint32_t),0)) goto done;
        for(unsigned s=0;s<3;++s) {
            const StInputValue *value=&snapshot->action[i].slot[s];
            if(!CryptHashData(hash,&value->present,1,0) ||
               !CryptHashData(hash,(BYTE *)&value->type,sizeof(value->type),0) ||
               !CryptHashData(hash,value->payload,sizeof(value->payload),0)) goto done;
        }
    }
    ok=st_model_current(doc,&repeat) && !memcmp(&model,&repeat,sizeof(model)) &&
        CryptGetHashParam(hash,HP_HASHVAL,out,&length,0) && length==32;
done:
    if(hash) CryptDestroyHash(hash);if(provider) CryptReleaseContext(provider,0);
    if(snapshot) {SecureZeroMemory(snapshot,sizeof(*snapshot));HeapFree(GetProcessHeap(),0,snapshot);}
    if(!ok) ZeroMemory(out,32);return ok;
}
static BOOL si_profile_digest(const SettingsDocument *doc,unsigned char out[32]) {
    unsigned char globals[32]={0};WCHAR filename[ST_TEXT_LIMIT]={0},repeat[ST_TEXT_LIMIT]={0};
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;DWORD length=32;BOOL ok=FALSE;
    if(!out) return FALSE;ZeroMemory(out,32);
    if(!st_input_filename(doc,filename,ST_TEXT_LIMIT) || !si_globals_digest(doc,globals) ||
       !st_input_filename(doc,repeat,ST_TEXT_LIMIT) || wcscmp(filename,repeat) ||
       !CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) || !CryptHashData(hash,globals,32,0) ||
       !CryptHashData(hash,(BYTE *)filename,(DWORD)((wcslen(filename)+1)*sizeof(WCHAR)),0)) goto done;
    ok=CryptGetHashParam(hash,HP_HASHVAL,out,&length,0) && length==32;
done:
    if(hash) CryptDestroyHash(hash);if(provider) CryptReleaseContext(provider,0);
    SecureZeroMemory(globals,sizeof(globals));SecureZeroMemory(filename,sizeof(filename));SecureZeroMemory(repeat,sizeof(repeat));
    if(!ok) ZeroMemory(out,32);return ok;
}
static void si_session_copy(SiNativeSession *out) {
    AcquireSRWLockShared(&si_native_lock);*out=si_native_session;ReleaseSRWLockShared(&si_native_lock);
}
static void si_publish(const SiNativeSession *session) {
    AcquireSRWLockExclusive(&si_native_lock);
    if(session->serial==si_session_serial) si_native_session=*session;
    ReleaseSRWLockExclusive(&si_native_lock);
}
static void si_session_initialize(SiNativeSession *session,const ActivationRequest *request,const SettingsDocument *doc) {
    ZeroMemory(session,sizeof(*session));session->menu=request->menu;session->layout=doc->layout;session->model=doc->model;
    session->hwnd=request->window;session->thread=request->thread;
    AcquireSRWLockShared(&si_native_lock);session->serial=si_session_serial;ReleaseSRWLockShared(&si_native_lock);
    session->stamp.layout=doc->layout;session->stamp.model=doc->model;
    session->stamp.operation=request->settings_input_operation;session->stamp.generation=request->generation;
    session->stamp.tick=GetTickCount();
}
static BOOL si_owned_window(const Menu *menu,const SiNativeSession *session,BOOL active) {
    uintptr_t popup,context,root,model;uint32_t flags;SettingsModel current={0};
    if(!menu || !session || !session->owns_popup || !session->stamp.popup ||
       menu->panel!=session->menu.panel || !menu->root_snapshot || !gui_roots_match_found(&menu->found) ||
       !tool_dialogs_empty(&menu->found) || !st_model(&session->layout,&current) ||
       !si_same_graph(&current,&session->model) || current.selected!=session->model.selected ||
       !read_exact(current.address+0xB8,&popup,8) || popup!=session->stamp.popup ||
       !ach_vt(popup,0x6565C10u) || !object_name_is(popup,"jomini_settings_popup") ||
       !st_record(popup,1491,1,&model) || model!=current.address ||
       !read_exact(popup+0xE0,&context,8) || context!=session->layout.context ||
       !read_exact(context+0xD8,&root,8) || root!=session->layout.root ||
       !read_exact(popup+0xD8,&flags,4) || (flags&0xFFFFFu)!=(active?0x4800u:0x4018u) ||
       !credits_parent_chain(popup,context,root,active)) return FALSE;
    return TRUE;
}
static BOOL si_modal_window(const Menu *menu,uintptr_t context,uintptr_t surface) {
    SiNativeSession session;uintptr_t windows,pointer,again;int32_t count,repeat;BOOL ok=FALSE;si_session_copy(&session);
    /* Never admit the Settings window itself under its modal. */
    if(surface==session.stamp.popup && context==session.layout.context &&
       si_owned_window(menu,&session,TRUE) &&
       ach_vector(context+0x2C0,32,8,&windows,&count) && count==1 &&
       read_exact(windows,&pointer,8) && pointer==surface &&
       ach_vector(context+0x2C0,32,8,&again,&repeat) && again==windows && repeat==count &&
       read_exact(windows,&pointer,8) && pointer==surface) ok=TRUE;
    SecureZeroMemory(&session,sizeof(session));return ok;
}
static BOOL si_focus_extra(const Menu *menu,uintptr_t surface,uintptr_t focus) {
    SiNativeSession session;BOOL ok=FALSE;si_session_copy(&session);
    if(focus && surface==session.stamp.popup && si_owned_window(menu,&session,TRUE)) {
        SettingsDocument *doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));StInputPopup popup;
        if(doc) {
            doc->loaded=TRUE;doc->layout=session.layout;doc->model=session.model;
            if(st_input_popup(menu,doc,&popup)) {
                ok=focus==popup.window || focus==popup.title || focus==popup.body || focus==popup.warning;
                for(unsigned i=0;i<3;++i) if(focus==popup.button[i] || focus==popup.caption[i]) ok=TRUE;
            }
            SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);SecureZeroMemory(&popup,sizeof(popup));
        }
    }
    SecureZeroMemory(&session,sizeof(session));return ok;
}
static BOOL si_baseline_ensure(const SettingsDocument *doc) {
    SiGlobalSnapshot *snapshot=NULL;SettingsModel current;BOOL ready=FALSE;
    if(!doc || !st_model_current(doc,&current) || !si_same_graph(&current,&doc->model)) return FALSE;
    AcquireSRWLockShared(&si_native_lock);
    BOOL exists=si_baseline!=NULL;
    ready=exists && si_same_layout(&doc->layout,&si_baseline_layout) && si_same_graph(&current,&si_baseline_model);
    ReleaseSRWLockShared(&si_native_lock);
    if(exists) return ready;
    snapshot=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*snapshot));
    if(!snapshot || !si_global_snapshot(snapshot) || !st_model_current(doc,&current) ||
       !si_same_graph(&current,&doc->model)) goto done;
    AcquireSRWLockExclusive(&si_native_lock);
    if(!si_baseline) {
        si_baseline=snapshot;si_baseline_layout=doc->layout;si_baseline_model=current;snapshot=NULL;ready=TRUE;
    } else ready=si_same_layout(&doc->layout,&si_baseline_layout) && si_same_graph(&current,&si_baseline_model);
    ReleaseSRWLockExclusive(&si_native_lock);
done:
    if(snapshot) {SecureZeroMemory(snapshot,sizeof(*snapshot));HeapFree(GetProcessHeap(),0,snapshot);}return ready;
}
static void si_session_clear(void) {
    SiGlobalSnapshot *baseline;SiNativeSession obligation={0};BOOL receiving=FALSE;
    AcquireSRWLockExclusive(&si_native_lock);baseline=si_baseline;si_baseline=NULL;
    receiving=si_native_session.owns_popup && si_native_session.stamp.capturing;
    if(receiving) obligation=si_native_session;
    SecureZeroMemory(&si_native_session,sizeof(si_native_session));
    SecureZeroMemory(&si_baseline_layout,sizeof(si_baseline_layout));SecureZeroMemory(&si_baseline_model,sizeof(si_baseline_model));
    SecureZeroMemory(&si_filename_baseline,sizeof(si_filename_baseline));
    ++si_session_serial;
    if(receiving) {
        obligation.serial=si_session_serial;obligation.stamp.native_valid=FALSE;obligation.stamp.formatted=FALSE;
        SecureZeroMemory(&obligation.item,sizeof(obligation.item));SecureZeroMemory(obligation.stamp.display,sizeof(obligation.stamp.display));
        si_native_session=obligation;
    }
    ReleaseSRWLockExclusive(&si_native_lock);
    if(baseline) {SecureZeroMemory(baseline,sizeof(*baseline));HeapFree(GetProcessHeap(),0,baseline);}
    if(receiving) si_capture_block(obligation.hwnd,obligation.stamp.generation);
    else {si_capture_stop();si_capture_shield(NULL,0,FALSE);}
    SecureZeroMemory(&obligation,sizeof(obligation));
}
static BOOL si_manager_original(uintptr_t manager,const StInputValue *original) {
    signed char type,again;unsigned char bytes[36]={0},repeat[36]={0};
    if(!manager || !si_value_restorable(original) || !read_exact(manager+0x4F0,&type,1) ||
       type!=(original->present?original->type:-1)) return FALSE;
    unsigned size=type<0?0u:type==0?16u:type==1?36u:28u;
    /* Manager backup is a union, not the optional slot: +28 is its slot ID,
     * so only the active payload and signed discriminator belong here. */
    if(size && (!read_exact(manager+0x4CC,bytes,size) || memcmp(bytes,original->payload,size))) return FALSE;
    BOOL ok=read_exact(manager+0x4F0,&again,1) && again==type &&
        (!size || (read_exact(manager+0x4CC,repeat,size) && !memcmp(bytes,repeat,size)));
    SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(repeat,sizeof(repeat));return ok;
}
static BOOL si_manager_matches(uintptr_t manager,const StInputNativeStamp *stamp,unsigned char *receiving) {
    uint32_t id,slot,again_id,again_slot;unsigned char state,again_state;
    if(!stamp || !stamp->verified || !manager || manager>UINTPTR_MAX-0x4F9u ||
       (stamp->manager && stamp->manager!=manager) || stamp->slot>1 ||
       !read_exact(manager+0x4C8,&id,4) || id!=stamp->id ||
       !read_exact(manager+0x4F4,&slot,4) || slot!=stamp->slot ||
       !read_exact(manager+0x4F8,&state,1) || state>1 || !si_manager_original(manager,&stamp->original) ||
       !read_exact(manager+0x4C8,&again_id,4) || again_id!=id ||
       !read_exact(manager+0x4F4,&again_slot,4) || again_slot!=slot ||
       !read_exact(manager+0x4F8,&again_state,1) || again_state!=state) return FALSE;
    if(receiving) *receiving=state;return TRUE;
}
static BOOL si_native_target(const SiNativeSession *session,uintptr_t *actual,StInputValue *value) {
    SettingsModel current={0};uintptr_t window,model,context,root;uint32_t flags,id;
    if(!session || !session->owns_popup || !session->stamp.verified ||
       !st_model(&session->layout,&current) || !si_same_graph(&current,&session->model) ||
       !read_exact(current.address+0xB8,&window,8) || window!=session->stamp.popup ||
       !ach_vt(window,0x6565C10u) || !object_name_is(window,"jomini_settings_popup") ||
       !st_record(window,1491,1,&model) || model!=current.address ||
       !read_exact(window+0xE0,&context,8) || context!=session->layout.context ||
       !read_exact(context+0xD8,&root,8) || root!=session->layout.root ||
       !read_exact(window+0xD8,&flags,4) || (flags&0xFFFFFu)!=0x4800u ||
       !credits_parent_chain(window,context,root,TRUE) ||
       !st_input_global_action(session->stamp.source_action,actual,&id) || id!=session->stamp.id ||
       !st_input_value(*actual,session->stamp.slot,value) || !si_value_restorable(value)) return FALSE;
    return TRUE;
}
static BOOL si_native_stamp(const SettingsDocument *doc,StInputNativeStamp *out) {
    SiNativeSession session;SettingsModel current;uintptr_t actual=0;uint32_t id=0;
    StInputValue value={0};BOOL ok=FALSE;unsigned char receiving=0;
    if(!out) return FALSE;ZeroMemory(out,sizeof(*out));si_session_copy(&session);
    if(!doc || !doc->loaded || !session.stamp.verified || !session.stamp.native_valid || !si_same_layout(&doc->layout,&session.layout) ||
       !st_model_current(doc,&current) || !si_same_graph(&current,&session.model) ||
       current.selected!=session.model.selected) goto done;
    if(session.stamp.operation==SI_OP_FILENAME || session.stamp.operation==SI_OP_RESTORE || (session.stamp.operation>=SI_OP_PROFILE_SAVE &&
       session.stamp.operation<=SI_OP_PROFILE_DEFAULT)) {
        if(GetTickCount()-session.stamp.tick>=5000) goto done;
        if(session.stamp.operation==SI_OP_RESTORE && !si_restore_bindings_confirmed(doc)) goto done;
    } else {
        if(!st_input_global_action(session.stamp.source_action,&actual,&id) || id!=session.stamp.id ||
           !st_input_value(actual,session.stamp.slot,&value) || !si_value_restorable(&value)) goto done;
        if(session.stamp.closed) {
            if(GetTickCount()-session.stamp.tick>=5000 ||
               !st_input_popup_hidden(&session.menu,doc,session.stamp.popup) ||
               !st_input_equal(&value,&session.stamp.desired)) goto done;
        } else if(!si_owned_window(&session.menu,&session,TRUE) ||
                  !si_manager_matches(session.stamp.manager,&session.stamp,&receiving)) goto done;
        if(!session.stamp.capturing && (receiving || !st_input_equal(&value,&session.stamp.desired))) goto done;
        session.stamp.actual_action=actual;
    }
    *out=session.stamp;ok=TRUE;
done:
    SecureZeroMemory(&session,sizeof(session));SecureZeroMemory(&value,sizeof(value));return ok;
}
static BOOL si_capture_due(unsigned phase,DWORD event_tick,DWORD now,BOOL capturing,BOOL ready) {
    return capturing && (!ready || phase>SI_CAPTURE_STOP || phase==SI_CAPTURE_STOP || phase==SI_CAPTURE_IDLE ||
        (phase==SI_CAPTURE_KEY && now-event_tick>=500u) ||
        (phase==SI_CAPTURE_ARMED && now-event_tick>=15000u));
}
static BOOL si_capture_wake(void) {
    if(!SI_INPUT_ACTIONS_ENABLED) return FALSE;
    SiNativeSession session;BOOL ok=FALSE;si_session_copy(&session);
    /* Token zero is not a request token. The own WH_GETMESSAGE hook merely
     * runs safety, turns this wake into WM_NULL, and cannot dispatch a call. */
    if(session.owns_popup && session.stamp.capturing && activation_hook && activation_message &&
       activation_window==session.hwnd && activation_thread==session.thread)
        ok=PostMessageW(activation_window,activation_message,0,0);
    SecureZeroMemory(&session,sizeof(session));return ok;
}
static BOOL si_current_popup(const Menu *menu,const SettingsDocument *doc,StInputPopup *out) {
    StInputNativeStamp stamp;StInputPopup popup;BOOL ok=FALSE;
    if(!out) return FALSE;ZeroMemory(out,sizeof(*out));
    if(st_input_popup(menu,doc,&popup) && si_native_stamp(doc,&stamp) && !stamp.closed && !stamp.capturing &&
       stamp.popup==popup.window && stamp.warning_formatted) {
        wcscpy(popup.text[2],stamp.warning);*out=popup;ok=TRUE;
    }
    SecureZeroMemory(&stamp,sizeof(stamp));SecureZeroMemory(&popup,sizeof(popup));return ok;
}
static void si_capture_fail_closed(const SiNativeSession *session) {
    si_capture_block(session->hwnd,session->stamp.generation);
}
static BOOL si_closed_receive_idle(const SiNativeSession *session,uintptr_t manager) {
    SettingsModel current;uintptr_t popup,model;uint32_t flags;unsigned char receiving;
    unsigned char repeat;
    return session && session->owns_popup && manager && manager==session->stamp.manager &&
        st_model(&session->layout,&current) && si_same_graph(&current,&session->model) &&
        read_exact(current.address+0xB8,&popup,8) && popup==session->stamp.popup &&
        ach_vt(popup,0x6565C10u) && object_name_is(popup,"jomini_settings_popup") &&
        st_record(popup,1491,1,&model) && model==current.address &&
        read_exact(popup+0xD8,&flags,4) && (flags&0xFFFFFu)==0x4018u &&
        read_exact(manager+0x4F8,&receiving,1) && !receiving &&
        read_exact(manager+0x4F8,&repeat,1) && repeat==receiving;
}
#ifndef EU5ACCESS_READONLY_RESEARCH
static uintptr_t si_tls_manager(void) {
    typedef uintptr_t (*Manager)(void);
    return ((Manager)((uintptr_t)GetModuleHandleW(NULL)+0x31A09C0u))();
}
static BOOL si_pause_receiving(SiNativeSession *session) {
    uintptr_t actual,manager;StInputValue value;unsigned char receiving;
    if(GetCurrentThreadId()!=session->thread || !si_native_target(session,&actual,&value) ||
       !(manager=si_tls_manager()) || !si_manager_matches(manager,&session->stamp,&receiving)) return FALSE;
    session->stamp.manager=manager;
    /* Proven independent receive gate; no EndRemap and no ID/backup write. */
    *(volatile unsigned char *)(manager+0x4F8)=0;
    if(!si_manager_matches(manager,&session->stamp,&receiving) || receiving ||
       !si_native_target(session,&actual,&value)) return FALSE;
    session->stamp.manager=manager;session->stamp.actual_action=actual;session->stamp.desired=value;
    session->stamp.native_valid=TRUE;si_capture_unblock(session->hwnd);return TRUE;
}
static BOOL si_read_warning(SiNativeSession *,WCHAR out[1024]);
static BOOL si_fresh_key_display(SiNativeSession *session) {
    uintptr_t actual,again;StInputValue value,repeat;unsigned char owned[16]={0};BOOL ok=FALSE;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);session->stamp.formatted=FALSE;session->stamp.display[0]=0;
    typedef void *(*Format)(uintptr_t,void *,uintptr_t,uint32_t);
    typedef void (*FreeOwned)(void *);
    if(!si_native_target(session,&actual,&value) || !st_input_equal(&value,&session->stamp.desired)) return FALSE;
    __try {
        ok=((Format)(base+0x2B9CAC0u))(session->model.address,owned,actual,session->stamp.slot)==owned &&
            ca_text((uintptr_t)owned,session->stamp.display,ST_TEXT_LIMIT,TRUE) &&
            si_native_target(session,&again,&repeat) && again==actual && st_input_equal(&value,&repeat);
    } __finally {
        if((signed char)owned[15]<0) {void *pointer=NULL;memcpy(&pointer,owned,8);if(pointer)((FreeOwned)(base+0x5B09350u))(pointer);}
        SecureZeroMemory(owned,sizeof(owned));SecureZeroMemory(&value,sizeof(value));SecureZeroMemory(&repeat,sizeof(repeat));
    }
    if(!ok) session->stamp.display[0]=0;session->stamp.formatted=ok;
    session->stamp.warning_formatted=ok && si_read_warning(session,session->stamp.warning);
    session->stamp.formatted=ok && session->stamp.warning_formatted;return session->stamp.formatted;
}
static BOOL si_read_warning(SiNativeSession *session,WCHAR out[1024]) {
    unsigned char owned[16]={0};WCHAR text[1024]={0};StInputValue before,after;uintptr_t actual,again;BOOL ok=FALSE;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    typedef void *(*Warning)(uintptr_t,void *);typedef void (*FreeOwned)(void *);
    if(!out) return FALSE;out[0]=0;
    if(!si_native_target(session,&actual,&before) || !st_input_equal(&before,&session->stamp.desired)) return FALSE;
    __try {
        ok=((Warning)(base+0x2B9E5F0u))(session->model.address,owned)==owned &&
            ca_text((uintptr_t)owned,text,1024,TRUE) &&
            si_native_target(session,&again,&after) && actual==again && st_input_equal(&before,&after);
        if(ok) wcscpy(out,text);
    } __finally {
        if((signed char)owned[15]<0) {void *pointer=NULL;memcpy(&pointer,owned,8);if(pointer)((FreeOwned)(base+0x5B09350u))(pointer);}
        SecureZeroMemory(owned,sizeof(owned));SecureZeroMemory(text,sizeof(text));
        SecureZeroMemory(&before,sizeof(before));SecureZeroMemory(&after,sizeof(after));
    }
    return ok;
}
static BOOL si_warning_matches(SiNativeSession *session,const WCHAR *expected) {
    WCHAR text[1024]={0};BOOL ok=expected && si_read_warning(session,text) && !wcscmp(text,expected);
    SecureZeroMemory(text,sizeof(text));return ok;
}
#endif
static void si_capture_safety_on_hwnd(void) {
    if(!SI_INPUT_ACTIONS_ENABLED) return;
    SiNativeSession session;DWORD tick;unsigned phase=si_capture_phase(&tick);si_session_copy(&session);
    BOOL ready=session.hwnd && GetForegroundWindow()==session.hwnd && own_window_foreground() &&
        !InterlockedCompareExchange(&navigation_paused,0,0) &&
        session.stamp.generation==InterlockedCompareExchange(&pause_generation,0,0);
    if(!session.owns_popup || GetCurrentThreadId()!=session.thread ||
       !si_capture_due(phase,tick,GetTickCount(),session.stamp.capturing,ready)) goto done;
#ifndef EU5ACCESS_READONLY_RESEARCH
    __try {
        if(si_pause_receiving(&session)) {
            session.stamp.capturing=FALSE;session.stamp.tick=GetTickCount();
            (void)si_fresh_key_display(&session);si_publish(&session);si_capture_stop();
        } else if(si_closed_receive_idle(&session,si_tls_manager())) {
            session.owns_popup=FALSE;session.stamp.capturing=FALSE;session.stamp.native_valid=FALSE;
            session.stamp.verified=FALSE;si_publish(&session);si_capture_unblock(session.hwnd);si_capture_stop();si_capture_shield(NULL,0,FALSE);
        } else {
            /* Lost ownership is not permission to touch an unknown manager. */
            session.stamp.native_valid=FALSE;session.stamp.formatted=FALSE;
            /* Keep the native-receiving obligation and wake until a fresh
             * proof can lower it. IDLE would leak navigation into recording. */
            session.stamp.capturing=TRUE;si_publish(&session);si_capture_fail_closed(&session);
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&activation_disabled,1);session.stamp.native_valid=FALSE;session.stamp.formatted=FALSE;
        session.stamp.capturing=TRUE;si_publish(&session);si_capture_fail_closed(&session);
    }
#endif
done:
    SecureZeroMemory(&session,sizeof(session));
}
static BOOL si_confirm_digest(const SettingsDocument *doc,const StInputPopup *popup,unsigned char out[32]) {
    unsigned char profile[32]={0};HCRYPTPROV provider=0;HCRYPTHASH hash=0;DWORD length=32;BOOL ok=FALSE;
    if(!out) return FALSE;ZeroMemory(out,32);
    if(!doc || !popup || !popup->loaded || popup->model!=doc->model.address ||
       !si_globals_digest(doc,profile) || !CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) || !CryptHashData(hash,profile,32,0) ||
       !CryptHashData(hash,(BYTE *)&popup->window,sizeof(popup->window),0) ||
       !CryptHashData(hash,(BYTE *)popup->button,sizeof(popup->button),0) ||
       !CryptHashData(hash,(BYTE *)popup->text[2],(DWORD)((wcslen(popup->text[2])+1)*sizeof(WCHAR)),0)) goto done;
    ok=CryptGetHashParam(hash,HP_HASHVAL,out,&length,0) && length==32;
done:
    if(hash) CryptDestroyHash(hash);if(provider) CryptReleaseContext(provider,0);
    SecureZeroMemory(profile,sizeof(profile));if(!ok) ZeroMemory(out,32);return ok;
}
static BOOL si_request_model(const ActivationRequest *request,const SettingsDocument *doc) {
    return request && doc && doc->loaded && doc->layout.window==request->settings_window &&
        doc->model.address==request->settings_model && doc->model.pages==request->settings_pages &&
        doc->model.records==request->settings_records && doc->model.selected==request->settings_page;
}
static BOOL si_request_value(const ActivationRequest *request,const StInputValue *value) {
    return request && value && si_value_restorable(value) && request->settings_input_present==value->present &&
        request->settings_input_type==value->type && !memcmp(request->settings_input_payload,value->payload,36);
}
static BOOL si_same_row(const SettingsItem *a,const SettingsItem *b) {
    return a && b && a->kind==b->kind && a->page==b->page && a->group==b->group && a->entry==b->entry &&
        a->setting==b->setting && a->control==b->control && a->title==b->title && a->value_widget==b->value_widget &&
        a->input_action==b->input_action && a->input_slot==b->input_slot;
}
static BOOL si_request_row(const ActivationRequest *request,const SettingsDocument *doc,SettingsItem *out) {
    SettingsItem fresh={0};
    if(!si_request_model(request,doc) || !out) return FALSE;
    if(request->settings_area==ST_AREA_OPTIONS) {
        if(request->settings_index>=doc->count ||
           !(request->settings_kind==ST_INPUT_SLOT?st_input_item_current(doc,&doc->item[request->settings_index],&fresh):
              st_input_toolbar_current(doc,&doc->item[request->settings_index],&fresh))) return FALSE;
    } else if(request->settings_area==ST_AREA_FOOTER) {
        unsigned matches=0;SettingsItem candidate={0};
        for(unsigned i=0;i<3;++i) if(doc->footer_extra[i].kind==request->settings_kind &&
           doc->footer_extra[i].control==request->settings_control) {candidate=doc->footer_extra[i];++matches;}
        if(matches!=1 || !st_input_toolbar_current(doc,&candidate,&fresh)) return FALSE;
    } else return FALSE;
    if(fresh.kind!=request->settings_kind || fresh.entry!=request->settings_entry ||
       fresh.setting!=request->settings_setting || fresh.control!=request->settings_control ||
       fresh.input_action!=request->settings_input_action_model || fresh.input_slot!=request->settings_input_slot ||
       !fresh.enabled) return FALSE;
    *out=fresh;return TRUE;
}
static BOOL si_popup_surface(const Menu *menu,const SettingsDocument *doc,const StInputPopup *popup,unsigned button,BOOL pick) {
    uintptr_t context,root,special;
    return popup && popup->loaded && button<SI_BUTTON_COUNT && popup->enabled[button] &&
        native_surface(menu,popup->window,popup->button[button],popup->window,&context,&root,&special) &&
        context==doc->layout.context && root==doc->layout.root && credits_other_contexts(menu,context) &&
        st_tooltips_clear(menu) && (!pick || ca_visible_widget(menu,context,root,popup->button[button]));
}
static BOOL si_restore_copy(const SettingsDocument *doc,SiGlobalSnapshot *out,BOOL *present) {
    SettingsModel current;BOOL ok=FALSE;
    if(present) *present=FALSE;
    if(!out || !present || !doc || !doc->loaded || !st_model_current(doc,&current)) return FALSE;
    AcquireSRWLockShared(&si_native_lock);
    if(!si_baseline) {ok=TRUE;}
    else if(si_same_layout(&doc->layout,&si_baseline_layout) && si_same_graph(&current,&si_baseline_model)) {
        *out=*si_baseline;*present=TRUE;ok=TRUE;
    }
    ReleaseSRWLockShared(&si_native_lock);return ok;
}
/* The accessibility Undo is independent of native HasChanged. The latter
 * only sees setting variants, not the actual input slots or Window+A8. */
static BOOL si_undo_values(const SiGlobalSnapshot *baseline,const SiGlobalSnapshot *current,
                           const SiFilenameBaseline *filename,const WCHAR *draft,BOOL *available) {
    if(!available) return FALSE;*available=FALSE;
    if(baseline) {
        if(!current || !si_snapshot_membership(baseline,current)) return FALSE;
        *available=!si_snapshot_values_equal(baseline,current);
    }
    if(filename && filename->verified) {
        if(!draft || !si_filename_restorable(filename->draft) || !si_filename_restorable(draft)) {
            *available=FALSE;return FALSE;
        }
        if(wcscmp(filename->draft,draft)) *available=TRUE;
    }
    return TRUE;
}
static BOOL si_undo_available(const SettingsDocument *doc,BOOL *available) {
    SiGlobalSnapshot *baseline=NULL,*current=NULL;SiFilenameBaseline filename={0};
    SettingsModel model,repeat;WCHAR draft[ST_TEXT_LIMIT]={0};BOOL present=FALSE,filename_present=FALSE,ok=FALSE;LONG serial;
    if(!available) return FALSE;*available=FALSE;
    if(!SI_INPUT_ACTIONS_ENABLED) return TRUE;
    AcquireSRWLockShared(&si_native_lock);serial=si_session_serial;ReleaseSRWLockShared(&si_native_lock);
    baseline=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*baseline));
    if(!doc || !doc->loaded || !baseline || !st_model_current(doc,&model) ||
       !si_same_graph(&model,&doc->model) || model.selected!=doc->model.selected ||
       !si_restore_copy(doc,baseline,&present) || !si_filename_baseline_copy(doc,&filename,&filename_present)) goto done;
    if(present) {
        current=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*current));
        if(!current || !si_global_snapshot(current)) goto done;
    }
    /* Never read a private filename merely because a baseline of input
     * slots exists. It is read only when an explicit edit/load created its
     * own private rollback baseline. */
    if(filename_present && !st_input_filename(doc,draft,ST_TEXT_LIMIT)) goto done;
    if(!si_undo_values(present?baseline:NULL,current,filename_present?&filename:NULL,draft,available) ||
       !st_model_current(doc,&repeat) || memcmp(&model,&repeat,sizeof(model))) goto done;
    AcquireSRWLockShared(&si_native_lock);ok=serial==si_session_serial;ReleaseSRWLockShared(&si_native_lock);
done:
    if(baseline) {SecureZeroMemory(baseline,sizeof(*baseline));HeapFree(GetProcessHeap(),0,baseline);}
    if(current) {SecureZeroMemory(current,sizeof(*current));HeapFree(GetProcessHeap(),0,current);}
    SecureZeroMemory(&filename,sizeof(filename));SecureZeroMemory(draft,sizeof(draft));
    SecureZeroMemory(&model,sizeof(model));SecureZeroMemory(&repeat,sizeof(repeat));
    if(!ok) *available=FALSE;return ok;
}
static BOOL si_restore_idle(void) {
    SiNativeSession session;DWORD tick;si_session_copy(&session);
    BOOL idle=!session.stamp.capturing && si_capture_phase(&tick)==SI_CAPTURE_IDLE;
    SecureZeroMemory(&session,sizeof(session));return idle;
}
static BOOL si_restore_request_identity(const ActivationRequest *request,const SettingsDocument *doc) {
    if(!si_request_model(request,doc)) return FALSE;
    if(request->settings_input_action) {
        int index=st_footer_undo_index(doc);
        return !request->settings_action && request->settings_input_operation==SI_OP_RESTORE &&
            request->settings_area==ST_AREA_FOOTER && index>=0 && request->settings_index==(unsigned)index &&
            request->settings_kind==ST_INPUT_RESTORE && !request->tester.ok_button &&
            request->settings_control==doc->layout.window && doc->footer_extra[index-1].kind==ST_INPUT_RESTORE &&
            doc->footer_extra[index-1].control==doc->layout.window && doc->footer_extra[index-1].page==doc->model.selected;
    }
    return request->settings_action && request->settings_area==ST_AREA_FOOTER &&
        request->settings_index==ST_RESTORE && doc->footer_enabled[ST_RESTORE] &&
        request->tester.ok_button==doc->layout.button[ST_RESTORE];
}
/* Seal the current values and the in-memory rollback target together.
 * Baseline replacement cannot authorize a queued request for another state.
 * No values, filename or digest are placed in a log or public label. */
static BOOL si_restore_digest(const SettingsDocument *doc,unsigned char out[32]) {
    SiGlobalSnapshot *baseline=NULL;SiFilenameBaseline filename={0};SettingsModel model,repeat;
    unsigned char globals[32]={0};WCHAR draft[ST_TEXT_LIMIT]={0},again[ST_TEXT_LIMIT]={0};
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;DWORD length=32;LONG serial;BOOL present=FALSE,filename_present=FALSE,ok=FALSE;
    if(!out) return FALSE;ZeroMemory(out,32);
    AcquireSRWLockShared(&si_native_lock);serial=si_session_serial;ReleaseSRWLockShared(&si_native_lock);
    baseline=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*baseline));
    if(!doc || !baseline || !st_model_current(doc,&model) || !si_same_graph(&model,&doc->model) ||
       model.selected!=doc->model.selected || !si_restore_copy(doc,baseline,&present) ||
       !si_filename_baseline_copy(doc,&filename,&filename_present) || (!present && !filename_present) ||
       (present && !si_snapshot_unique(baseline)) ||
       (present && !si_globals_digest(doc,globals)) ||
       (filename_present && (!st_input_filename(doc,draft,ST_TEXT_LIMIT) || !si_filename_restorable(draft))) ||
       !CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) ||
       !CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) ||
       !CryptHashData(hash,(BYTE *)&serial,sizeof(serial),0) ||
       !CryptHashData(hash,(BYTE *)&present,sizeof(present),0) ||
       !CryptHashData(hash,(BYTE *)&filename_present,sizeof(filename_present),0)) goto done;
    const uintptr_t identity[7]={model.address,model.window,model.data,model.record,model.records,model.pages,model.selected};
    if(!CryptHashData(hash,(BYTE *)identity,sizeof(identity),0)) goto done;
    if(present) {
        if(!CryptHashData(hash,globals,32,0) || !CryptHashData(hash,(BYTE *)&baseline->count,sizeof(baseline->count),0)) goto done;
        for(int32_t i=0;i<baseline->count;++i) {
            if(!CryptHashData(hash,(BYTE *)&baseline->action[i].id,sizeof(uint32_t),0)) goto done;
            for(unsigned s=0;s<3;++s) {
                const StInputValue *value=&baseline->action[i].slot[s];
                if(!CryptHashData(hash,&value->present,1,0) || !CryptHashData(hash,(BYTE *)&value->type,sizeof(value->type),0) ||
                   !CryptHashData(hash,value->payload,sizeof(value->payload),0)) goto done;
            }
        }
    }
    if(filename_present && (!CryptHashData(hash,(BYTE *)filename.draft,(DWORD)((wcslen(filename.draft)+1)*sizeof(WCHAR)),0) ||
       !CryptHashData(hash,(BYTE *)draft,(DWORD)((wcslen(draft)+1)*sizeof(WCHAR)),0) ||
       !st_input_filename(doc,again,ST_TEXT_LIMIT) || wcscmp(draft,again))) goto done;
    if(!st_model_current(doc,&repeat) || memcmp(&model,&repeat,sizeof(model))) goto done;
    AcquireSRWLockShared(&si_native_lock);ok=serial==si_session_serial;ReleaseSRWLockShared(&si_native_lock);
    ok=ok && CryptGetHashParam(hash,HP_HASHVAL,out,&length,0) && length==32;
done:
    if(hash) CryptDestroyHash(hash);if(provider) CryptReleaseContext(provider,0);
    if(baseline) {SecureZeroMemory(baseline,sizeof(*baseline));HeapFree(GetProcessHeap(),0,baseline);}
    SecureZeroMemory(&filename,sizeof(filename));SecureZeroMemory(globals,sizeof(globals));
    SecureZeroMemory(draft,sizeof(draft));SecureZeroMemory(again,sizeof(again));
    SecureZeroMemory(&model,sizeof(model));SecureZeroMemory(&repeat,sizeof(repeat));if(!ok) ZeroMemory(out,32);return ok;
}
static BOOL si_restore_bindings_confirmed(const SettingsDocument *doc) {
    SiGlobalSnapshot *baseline=NULL,*current=NULL;BOOL present=FALSE,ok=FALSE;
    baseline=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*baseline));
    if(!baseline || !si_restore_copy(doc,baseline,&present)) goto done;
    if(!present) {ok=si_filename_restore_confirmed(doc);goto done;}
    current=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*current));
    ok=current && si_global_snapshot(current) && si_snapshot_values_equal(baseline,current) && si_filename_restore_confirmed(doc);
done:
    if(baseline) {SecureZeroMemory(baseline,sizeof(*baseline));HeapFree(GetProcessHeap(),0,baseline);}
    if(current) {SecureZeroMemory(current,sizeof(*current));HeapFree(GetProcessHeap(),0,current);}return ok;
}
#ifndef EU5ACCESS_READONLY_RESEARCH
static BOOL si_set_filename(uintptr_t,const WCHAR *);
static BOOL si_restore_native_idle(void) {
    uintptr_t manager=si_tls_manager(),again;unsigned char receiving,repeat;
    if(!manager || manager>UINTPTR_MAX-0x4F9u || !read_exact(manager+0x4F8,&receiving,1) || receiving) return FALSE;
    again=si_tls_manager();
    return again==manager && read_exact(manager+0x4F8,&repeat,1) && !repeat;
}
#endif
static BOOL si_restore_bindings(const SettingsDocument *doc) {
    if(!SI_INPUT_ACTIONS_ENABLED) return FALSE;
    SiGlobalSnapshot *baseline=NULL,*current=NULL;BOOL present=FALSE,filename_present=FALSE,ok=FALSE;SettingsModel model;
    SiFilenameBaseline filename={0};WCHAR current_filename[ST_TEXT_LIMIT]={0};ActivationRequest request={0};
    baseline=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*baseline));
    if(!baseline || !si_restore_copy(doc,baseline,&present) || !si_filename_baseline_copy(doc,&filename,&filename_present)) goto done;
    AcquireSRWLockShared(&activation_lock);request=activation_request;ReleaseSRWLockShared(&activation_lock);
    if(GetCurrentThreadId()!=activation_thread || !activation_window_ready(activation_window,activation_thread) ||
       !si_restore_request_identity(&request,doc) || !si_restore_idle() ||
       !st_document_surface(&request.menu,doc) || !st_tooltips_clear(&request.menu) ||
       !ca_commit_ready(&request,request.sent)) goto done;
#ifndef EU5ACCESS_READONLY_RESEARCH
    if(!si_restore_native_idle() || !ca_commit_ready(&request,request.sent)) goto done;
#endif
    if(!present && !filename_present) {ok=TRUE;goto done;}
    if(present) {
        current=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*current));
        if(!current || !si_global_snapshot(current) || !si_snapshot_membership(baseline,current)) goto done;
    }
    /* Preflight private draft and the entire input graph before our first
     * mutation. No inferred global filename and no file rollback. */
    if(!st_model_current(doc,&model) || !si_same_graph(&model,&doc->model) ||
       (filename_present && (!si_filename_baseline_matches(&filename,&doc->layout,&model) ||
        !st_input_filename(doc,current_filename,ST_TEXT_LIMIT))) || !ca_commit_ready(&request,request.sent)) goto done;
#ifndef EU5ACCESS_READONLY_RESEARCH
    typedef void (*Undo)(const void *,const void *);typedef void (*Notify)(void);
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    /* A request can be queued while game state changes. Recheck the sealed
     * own target immediately before our first mutation, not after Undo has
     * already changed the globals/draft. */
    if(request.settings_input_action) {
        unsigned char digest[32]={0};BOOL matched=si_restore_digest(doc,digest) &&
            !memcmp(digest,request.settings_input_digest,32) && si_restore_native_idle() &&
            ca_commit_ready(&request,request.sent);
        SecureZeroMemory(digest,sizeof(digest));if(!matched) goto done;
    }
    if(filename_present && wcscmp(current_filename,filename.draft)) {
        if(!si_set_filename(model.address,filename.draft) || !st_input_filename(doc,current_filename,ST_TEXT_LIMIT) ||
           wcscmp(current_filename,filename.draft)) goto done;
    }
    if(!present) {ok=si_filename_restore_confirmed(doc);goto done;}
    /* Preflight every ID and all three restorable variants before any write.
     * The native setter only reads ID+0/slot+2C in this local descriptor.
     * Its incidental RAX is not a success result. */
    for(int32_t i=0;i<baseline->count;++i) for(unsigned s=0;s<3;++s) {
        const SiActionValue *before=si_snapshot_id(current,baseline->action[i].id);
        if(st_input_equal(&before->slot[s],&baseline->action[i].slot[s])) continue;
        unsigned char descriptor[48]={0},value[40]={0};uint32_t slot=s;
        SiGlobalSnapshot *header=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*header));
        BOOL ready=header && si_global_header(header) && si_same_header(header,current) &&
            ca_commit_ready(&request,request.sent);
        if(header) {SecureZeroMemory(header,sizeof(*header));HeapFree(GetProcessHeap(),0,header);}
        if(!ready || !si_encode_union(&baseline->action[i].slot[s],value)) goto done;
        memcpy(descriptor,&baseline->action[i].id,4);memcpy(descriptor+0x2C,&slot,4);
        ((Undo)(base+0x2B92A30u))(descriptor,value);
        SecureZeroMemory(descriptor,sizeof(descriptor));SecureZeroMemory(value,sizeof(value));
    }
    /* Load/Default can replace the profile allocation. Membership was keyed
     * by ID; Notify uses the current native globals, not baseline pointers. */
    SiGlobalSnapshot *verify=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*verify));
    if(!verify) goto done;
    BOOL verified=si_global_snapshot(verify) && si_snapshot_values_equal(baseline,verify) &&
        st_model_current(doc,&model) && si_same_graph(&model,&doc->model) && ca_commit_ready(&request,request.sent);
    if(verified) ((Notify)(base+0x2E4B8E0u))();
    SecureZeroMemory(verify,sizeof(*verify));HeapFree(GetProcessHeap(),0,verify);
    ok=verified && si_global_snapshot(current) && si_snapshot_values_equal(baseline,current) && si_filename_restore_confirmed(doc);
#endif
done:
    if(baseline) {SecureZeroMemory(baseline,sizeof(*baseline));HeapFree(GetProcessHeap(),0,baseline);}
    if(current) {SecureZeroMemory(current,sizeof(*current));HeapFree(GetProcessHeap(),0,current);}
    SecureZeroMemory(&filename,sizeof(filename));SecureZeroMemory(current_filename,sizeof(current_filename));
    SecureZeroMemory(&request,sizeof(request));return ok;
}
#ifndef EU5ACCESS_READONLY_RESEARCH
static BOOL si_set_filename(uintptr_t model,const WCHAR *text) {
    char utf8[SI_FILENAME_LIMIT*4u+1u]={0};unsigned char borrowed[16]={0};WCHAR readback[ST_TEXT_LIMIT]={0};BOOL ok=FALSE;
    if(!model || !text || !si_filename_restorable(text)) return FALSE;
    int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,-1,utf8,sizeof(utf8),NULL,NULL);
    if(size<=0) goto done;
    /* 2B9E190 reads pointer/length and tail-calls the native char copy. It
     * neither retains nor destroys its const argument. Capacity/tag only
     * select the borrowed heap representation; no guessed game allocator. */
    uintptr_t pointer=(uintptr_t)utf8;uint32_t length=(uint32_t)size-1,capacity=(uint32_t)size|0x80000000u;
    memcpy(borrowed,&pointer,8);memcpy(borrowed+8,&length,4);memcpy(borrowed+12,&capacity,4);
    typedef void (*Edit)(uintptr_t,const void *);
    ((Edit)((uintptr_t)GetModuleHandleW(NULL)+0x2B9E190u))(model,borrowed);
    ok=ca_text(model+0xA8,readback,ST_TEXT_LIMIT,TRUE) && !wcscmp(readback,text);
done:
    SecureZeroMemory(utf8,sizeof(utf8));SecureZeroMemory(borrowed,sizeof(borrowed));SecureZeroMemory(readback,sizeof(readback));return ok;
}
static int si_filename_call(const ActivationRequest *request,SettingsDocument *doc,SettingsItem *item,SiNativeSession *session) {
    StEditor editor={0};CreateDialogTemplate t={0};WCHAR before[ST_TEXT_LIMIT]={0},repeat[ST_TEXT_LIMIT]={0};
    unsigned char digest[32]={0};int result=ACT_CA_CANCELLED;DWORD committed=0;
    editor.text=TRUE;wcscpy(editor.title,L"Nazwa pliku profilu przypisań");
    wcscpy(editor.hint,L"Wpisz pojedynczą nazwę pliku, bez ścieżki. Maksymalnie255 znaków. Enter zapisuje nazwę w formularzu.");
    if(!st_input_filename(doc,before,ST_TEXT_LIMIT) || wcscmp(before,request->settings_before_text) ||
       wcslen(before)>SI_FILENAME_LIMIT || !si_profile_digest(doc,digest) || !st_editor_template(&t,&editor)) {
        result=ACT_STATE_REJECTED;goto done;
    }
    wcscpy(editor.value,before);
    HMODULE own=NULL;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCWSTR)(uintptr_t)&st_editor_proc,&own);
    INT_PTR dialog=DialogBoxIndirectParamW(own,(DLGTEMPLATE *)t.data,request->window,st_editor_proc,(LPARAM)&editor);
    if(dialog==-1) {result=ACT_CALL_FAILED;goto done;}
    if(dialog!=IDOK || !editor.valid) goto done;
    committed=editor.committed;
    if(!si_filename_valid(editor.value)) {result=ACT_STATE_REJECTED;goto done;}
    unsigned char fresh_digest[32]={0};SettingsItem fresh;
    if(!ca_commit_ready(request,committed) || !st_update(&request->menu,doc) ||
       !si_request_row(request,doc,&fresh) || !si_same_row(item,&fresh) || !st_document_surface(&request->menu,doc) ||
       !st_input_filename(doc,repeat,ST_TEXT_LIMIT) || wcscmp(repeat,before) ||
       !si_profile_digest(doc,fresh_digest) || memcmp(digest,fresh_digest,32) ||
       !ca_visible_widget(&request->menu,doc->layout.context,doc->layout.root,fresh.control) ||
       !ca_commit_ready(request,committed)) {SecureZeroMemory(fresh_digest,sizeof(fresh_digest));result=ACT_EXPIRED;goto done;}
    SecureZeroMemory(fresh_digest,sizeof(fresh_digest));
    /* Cancellation never establishes an undo target. Capture the original
     * only after the explicit editor commit has passed all fresh gates and
     * immediately before the first potentially changing native setter. */
    if(!si_filename_baseline_ensure(doc) || !ca_commit_ready(request,committed)) {result=ACT_EXPIRED;goto done;}
    if(!si_set_filename(doc->model.address,editor.value) || !st_input_filename(doc,repeat,ST_TEXT_LIMIT) ||
       wcscmp(repeat,editor.value) || !st_document_surface(&request->menu,doc)) {result=ACT_CALL_FAILED;goto done;}
    session->stamp.verified=TRUE;session->stamp.native_valid=TRUE;session->stamp.tick=GetTickCount();
    si_publish(session);result=ACT_CA_EDITED;
done:
    SecureZeroMemory(&editor,sizeof(editor));SecureZeroMemory(&t,sizeof(t));SecureZeroMemory(before,sizeof(before));
    SecureZeroMemory(repeat,sizeof(repeat));SecureZeroMemory(digest,sizeof(digest));return result;
}
#endif
static int si_checked_call(const ActivationRequest *request,OkBinding *binding) {
    SettingsDocument *doc=NULL;SettingsItem item={0};SiNativeSession session={0};StInputPopup popup={0};
    StInputValue value={0},source={0};uintptr_t actual=0;uint32_t id=0;unsigned char digest[32]={0};
    int result=ACT_STATE_REJECTED;unsigned operation=request->settings_input_operation;BOOL receiving_obligation=FALSE;
#ifdef EU5ACCESS_READONLY_RESEARCH
    (void)receiving_obligation;
#endif
    if(!SI_INPUT_ACTIONS_ENABLED) {result=ACT_DISABLED;goto done;}
    if(!request->settings_input_action || operation>SI_OP_RESTORE || !ca_commit_ready(request,request->sent)) goto done;
    doc=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*doc));
    if(!doc || !st_load(&request->menu,doc) || !si_request_model(request,doc)) goto done;
    binding->model=doc->model.address;binding->context=doc->layout.context;binding->base_root=doc->layout.root;
    if(operation==SI_OP_RESTORE) {
        BOOL available=FALSE;SettingsItem own;
        if(!si_restore_request_identity(request,doc) || !si_restore_idle() ||
           !st_footer_extra_current(doc,request->settings_index,&own) || own.kind!=ST_INPUT_RESTORE ||
           own.control!=request->settings_control || own.page!=request->settings_page ||
           !st_document_surface(&request->menu,doc) || !st_tooltips_clear(&request->menu) ||
           !si_undo_available(doc,&available) || !available ||
           !si_restore_digest(doc,digest) || memcmp(digest,request->settings_input_digest,32)) goto done;
        si_session_initialize(&session,request,doc);
    } else if(operation==SI_OP_SHOW || operation==SI_OP_FILENAME ||
       (operation>=SI_OP_PROFILE_SAVE && operation<=SI_OP_PROFILE_DEFAULT)) {
        if(!si_request_row(request,doc,&item) || !st_document_surface(&request->menu,doc) || !st_tooltips_clear(&request->menu)) goto done;
        si_session_initialize(&session,request,doc);session.item=item;
        if(operation==SI_OP_SHOW) {
            if(item.kind!=ST_INPUT_SLOT || item.input_slot>1 || !st_input_slot_binding(doc,&item) ||
               !st_input_global_action(item.input_action,&actual,&id) || !st_input_value(actual,item.input_slot,&value) ||
               !st_input_value(item.input_action,item.input_slot,&source) || !st_input_equal(&value,&source) ||
               !si_request_value(request,&value) || !si_baseline_ensure(doc) ||
               !read_exact(doc->model.address+0xB8,&session.stamp.popup,8) ||
               !st_input_popup_hidden(&request->menu,doc,session.stamp.popup)) goto done;
            session.stamp.source_action=item.input_action;session.stamp.actual_action=actual;session.stamp.id=id;
            session.stamp.slot=item.input_slot;session.stamp.original=value;session.stamp.desired=value;
        } else if(operation==SI_OP_FILENAME) {
            if(item.kind!=ST_INPUT_FILENAME || !ca_visible_widget(&request->menu,doc->layout.context,doc->layout.root,item.control)) goto done;
        } else {
            unsigned expected=operation==SI_OP_PROFILE_SAVE?ST_INPUT_SAVE:operation==SI_OP_PROFILE_LOAD?ST_INPUT_LOAD:ST_INPUT_DEFAULT;
            if(item.kind!=expected || !request->confirmed || !st_input_toolbar_binding(doc,&item) ||
               !si_profile_digest(doc,digest) || memcmp(digest,request->settings_input_digest,32) ||
               !ca_visible_widget(&request->menu,doc->layout.context,doc->layout.root,item.control) ||
               !si_baseline_ensure(doc)) goto done;
            if(operation!=SI_OP_PROFILE_SAVE && !si_filename_baseline_ensure(doc)) goto done;
            if(operation!=SI_OP_PROFILE_DEFAULT && !si_filename_valid(request->settings_before_text)) goto done;
        }
    } else {
        si_session_copy(&session);
        if(!session.owns_popup || !session.stamp.verified || !session.stamp.native_valid ||
           session.hwnd!=request->window || session.thread!=request->thread ||
           !si_same_layout(&session.layout,&doc->layout) || !si_same_graph(&session.model,&doc->model) ||
           session.model.selected!=doc->model.selected || session.stamp.popup!=request->settings_input_popup ||
           session.stamp.source_action!=request->settings_input_action_model || session.stamp.slot!=request->settings_input_slot ||
           !si_current_popup(&request->menu,doc,&popup) || popup.window!=session.stamp.popup ||
           !si_native_target(&session,&actual,&value) || !si_request_value(request,&value)) goto done;
        if(operation==SI_OP_CAPTURE) {
            if(!si_popup_surface(&request->menu,doc,&popup,SI_CANCEL,TRUE)) goto done;
        } else {
            unsigned button=operation==SI_OP_CANCEL?SI_CANCEL:operation==SI_OP_CLEAR?SI_CLEAR:SI_CONFIRM;
            if(request->tester.ok_button!=popup.button[button] || !st_input_popup_binding(doc,&popup,button) ||
               !si_popup_surface(&request->menu,doc,&popup,button,TRUE)) goto done;
            if(operation==SI_OP_CONFIRM && (!si_confirm_digest(doc,&popup,digest) ||
               memcmp(digest,request->settings_input_digest,32) || (*popup.text[2] && !request->confirmed))) goto done;
        }
        session.stamp.generation=request->generation;session.stamp.operation=operation;
        session.stamp.tick=GetTickCount();session.stamp.desired=value;
    }
#ifndef EU5ACCESS_READONLY_RESEARCH
    __try {
        if(!ca_commit_ready(request,request->sent)) {result=ACT_EXPIRED;goto native_done;}
        uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        if(operation==SI_OP_RESTORE) {
            if(!si_restore_idle() || !st_document_surface(&request->menu,doc) || !st_tooltips_clear(&request->menu) ||
               !si_restore_digest(doc,digest) || memcmp(digest,request->settings_input_digest,32) ||
               !ca_commit_ready(request,request->sent)) {result=ACT_EXPIRED;goto native_done;}
            /* This is our own button. Do not call the disabled native
             * Restore widget or change its flags/ordinary setting variants. */
            if(!si_restore_bindings(doc) || !si_restore_bindings_confirmed(doc) ||
               !st_document_surface(&request->menu,doc)) {result=ACT_CALL_FAILED;goto native_done;}
            session.stamp.verified=TRUE;session.stamp.native_valid=TRUE;session.stamp.tick=GetTickCount();
            si_publish(&session);result=ACT_MENU_DISPATCHED;
        } else if(operation==SI_OP_SHOW) {
            SettingsItem fresh;StInputValue latest;uintptr_t latest_actual;uint32_t latest_id;
            if(!si_request_row(request,doc,&fresh) || !si_same_row(&item,&fresh) ||
               !st_native_enabled(&fresh) || !st_input_slot_binding(doc,&fresh) ||
               !st_document_surface(&request->menu,doc) ||
               !st_input_global_action(fresh.input_action,&latest_actual,&latest_id) || latest_actual!=actual || latest_id!=id ||
               !st_input_value(latest_actual,fresh.input_slot,&latest) || !st_input_equal(&latest,&value) ||
               !ca_commit_ready(request,request->sent)) {result=ACT_EXPIRED;goto native_done;}
            session.owns_popup=TRUE;session.stamp.verified=TRUE;session.stamp.native_valid=TRUE;
            session.stamp.capturing=TRUE;receiving_obligation=TRUE;si_publish(&session);
            si_capture_block(request->window,request->generation);
            typedef void (*Show)(uintptr_t,uintptr_t,uintptr_t,uint32_t);
            ((Show)(base+0x2B9C2C0u))(doc->model.address,fresh.setting,fresh.input_action,fresh.input_slot);
            if(!si_pause_receiving(&session)) {
                session.stamp.native_valid=FALSE;si_publish(&session);si_capture_fail_closed(&session);result=ACT_CALL_FAILED;goto native_done;
            }
            session.stamp.capturing=FALSE;receiving_obligation=FALSE;
            session.stamp.tick=GetTickCount();(void)si_fresh_key_display(&session);si_publish(&session);
            result=session.stamp.formatted?ACT_MENU_DISPATCHED:ACT_CALL_FAILED;
        } else if(operation==SI_OP_FILENAME) result=si_filename_call(request,doc,&item,&session);
        else if(operation>=SI_OP_PROFILE_SAVE && operation<=SI_OP_PROFILE_DEFAULT) {
            if(!si_profile_digest(doc,digest) || memcmp(digest,request->settings_input_digest,32) ||
               !st_input_toolbar_binding(doc,&item) || !ca_commit_ready(request,request->sent)) {
                result=ACT_EXPIRED;goto native_done;
            }
            const unsigned rva[3]={0x2B9DB80u,0x2B9DFD0u,0x2B9E100u};typedef void (*Profile)(uintptr_t);
            ((Profile)(base+rva[operation-SI_OP_PROFILE_SAVE]))(doc->model.address);
            SettingsModel model;
            if(!st_model_current(doc,&model) || !si_same_graph(&model,&doc->model)) {result=ACT_CALL_FAILED;goto native_done;}
            session.stamp.verified=TRUE;session.stamp.native_valid=TRUE;session.stamp.tick=GetTickCount();
            si_publish(&session);result=ACT_MENU_DISPATCHED; /* dispatch, never a disk success */
        } else {
            uintptr_t manager=si_tls_manager();unsigned char receiving;
            if(!si_manager_matches(manager,&session.stamp,&receiving) || receiving ||
               !si_native_target(&session,&actual,&value) || !si_request_value(request,&value) ||
               !ca_commit_ready(request,request->sent)) {result=ACT_EXPIRED;goto native_done;}
            if(operation==SI_OP_CAPTURE) {
                si_capture_shield(request->window,request->generation,TRUE);
                if(!si_capture_arm(request->window,request->generation)) {result=ACT_DISABLED;goto native_done;}
                if(!si_manager_matches(manager,&session.stamp,&receiving) || receiving ||
                   !ca_commit_ready(request,request->sent)) {si_capture_stop();result=ACT_EXPIRED;goto native_done;}
                session.stamp.capturing=TRUE;receiving_obligation=TRUE;si_publish(&session);
                *(volatile unsigned char *)(manager+0x4F8)=1;
                if(!si_manager_matches(manager,&session.stamp,&receiving) || receiving!=1) {
                    if(si_pause_receiving(&session)) {session.stamp.capturing=FALSE;receiving_obligation=FALSE;si_capture_stop();}
                    else {session.stamp.native_valid=FALSE;si_capture_fail_closed(&session);}
                    si_publish(&session);result=ACT_CALL_FAILED;goto native_done;
                }
                session.stamp.capturing=TRUE;session.stamp.formatted=FALSE;session.stamp.display[0]=0;
                session.stamp.tick=GetTickCount();si_publish(&session);result=ACT_MENU_DISPATCHED;
            } else {
                unsigned button=operation==SI_OP_CANCEL?SI_CANCEL:operation==SI_OP_CLEAR?SI_CLEAR:SI_CONFIRM;
                StInputPopup fresh_popup;
                if(!si_current_popup(&request->menu,doc,&fresh_popup) || memcmp(&popup,&fresh_popup,sizeof(popup)) ||
                   !st_input_popup_binding(doc,&fresh_popup,button) ||
                   !si_popup_surface(&request->menu,doc,&fresh_popup,button,TRUE) ||
                   (operation==SI_OP_CONFIRM && (!si_confirm_digest(doc,&fresh_popup,digest) ||
                    memcmp(digest,request->settings_input_digest,32))) ||
                   !ca_commit_ready(request,request->sent)) {result=ACT_EXPIRED;goto native_done;}
                if(operation==SI_OP_CONFIRM) {
                    typedef unsigned char (*Enabled)(void);
                    /* The GUI observer can lag behind a captured key. Never
                     * allow stale empty warning to authorize conflict removal. */
                    if(!si_warning_matches(&session,fresh_popup.text[2]) ||
                       !si_confirm_digest(doc,&fresh_popup,digest) || memcmp(digest,request->settings_input_digest,32) ||
                       !ca_commit_ready(request,request->sent)) {result=ACT_STATE_REJECTED;goto native_done;}
                    if(!((Enabled)(base+0x2B9CC20u))() || !ca_commit_ready(request,request->sent)) {result=ACT_DISABLED;goto native_done;}
                }
                StInputValue expected=value;
                if(operation==SI_OP_CANCEL) expected=session.stamp.original;
                if(operation==SI_OP_CLEAR) {ZeroMemory(&expected,sizeof(expected));expected.type=-1;}
                const unsigned rva[3]={0x2B9CFF0u,0x2B9D020u,0x2B9CD00u};typedef void (*Close)(uintptr_t);
                ((Close)(base+rva[button]))(doc->model.address);
                uintptr_t chosen;uint32_t chosen_id;StInputValue chosen_value;
                if(!st_input_popup_hidden(&request->menu,doc,session.stamp.popup) ||
                   !st_input_global_action(session.stamp.source_action,&chosen,&chosen_id) || chosen_id!=session.stamp.id ||
                   !st_input_value(chosen,session.stamp.slot,&chosen_value) || !st_input_equal(&expected,&chosen_value)) {
                    result=ACT_CALL_FAILED;goto native_done;
                }
                session.owns_popup=FALSE;session.stamp.closed=TRUE;session.stamp.capturing=FALSE;
                session.stamp.desired=chosen_value;session.stamp.actual_action=chosen;session.stamp.tick=GetTickCount();
                si_publish(&session);si_capture_stop();si_capture_shield(NULL,0,FALSE);result=ACT_MENU_DISPATCHED;
            }
        }
native_done:;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&activation_disabled,1);
        if(receiving_obligation && session.owns_popup) {
            session.stamp.capturing=TRUE;session.stamp.native_valid=FALSE;session.stamp.formatted=FALSE;
            si_publish(&session);si_capture_fail_closed(&session);
        } else si_capture_stop();
        result=ACT_FAULT;
    }
#endif
done:
    if(doc) {SecureZeroMemory(doc,sizeof(*doc));HeapFree(GetProcessHeap(),0,doc);}
    SecureZeroMemory(&session,sizeof(session));SecureZeroMemory(&popup,sizeof(popup));SecureZeroMemory(&item,sizeof(item));
    SecureZeroMemory(&value,sizeof(value));SecureZeroMemory(&source,sizeof(source));SecureZeroMemory(digest,sizeof(digest));return result;
}
static BOOL si_prepare_request(const Menu *menu,const SettingsDocument *doc,unsigned operation,const SettingsItem *item,
                               const StInputPopup *popup,unsigned button,const unsigned char approved[32],ActivationRequest *out) {
    ActivationRequest request={0};SettingsItem fresh={0};SettingsModel model;StInputNativeStamp stamp;
    StInputValue actual_value={0},source_value={0};uintptr_t actual;uint32_t id;
    unsigned char digest[32]={0};StInputPopup current_popup={0};BOOL ok=FALSE;
    if(!out) return FALSE;ZeroMemory(out,sizeof(*out));
    if(!SI_INPUT_ACTIONS_ENABLED) return FALSE;
    if(!menu || !doc || !doc->loaded || operation>SI_OP_CAPTURE || !st_model_current(doc,&model) ||
       !si_same_graph(&model,&doc->model) || model.selected!=doc->model.selected) goto done;
    request.settings_input_action=TRUE;request.settings_input_operation=operation;request.menu=*menu;request.found=menu->found;
    request.settings_window=doc->layout.window;request.settings_model=model.address;request.settings_pages=model.pages;
    request.settings_records=model.records;request.settings_page=model.selected;request.entry_id=80+operation;
    if(operation==SI_OP_SHOW || operation==SI_OP_FILENAME ||
       (operation>=SI_OP_PROFILE_SAVE && operation<=SI_OP_PROFILE_DEFAULT)) {
        if(!item || !st_document_surface(menu,doc) ||
           !(operation==SI_OP_SHOW?st_input_item_current(doc,item,&fresh):st_input_toolbar_current(doc,item,&fresh)) ||
           !fresh.enabled) goto done;
        request.settings_area=ST_AREA_OPTIONS;request.settings_index=UINT_MAX;
        for(unsigned i=0;i<doc->count;++i) if(si_same_row(&doc->item[i],&fresh)) {
            if(request.settings_index!=UINT_MAX) goto done;request.settings_index=i;
        }
        if(request.settings_index==UINT_MAX) {
            request.settings_area=ST_AREA_FOOTER;unsigned matches=0;
            for(unsigned i=0;i<3;++i) if(si_same_row(&doc->footer_extra[i],&fresh)) {
                request.settings_index=i;++matches;
            }
            if(matches!=1) goto done;
        }
        request.settings_kind=fresh.kind;request.settings_entry=fresh.entry;request.settings_setting=fresh.setting;
        request.settings_control=fresh.control;request.settings_input_action_model=fresh.input_action;
        request.settings_input_slot=fresh.input_slot;
        if(operation==SI_OP_SHOW) {
            if(fresh.kind!=ST_INPUT_SLOT || !st_input_slot_binding(doc,&fresh) ||
               !st_input_global_action(fresh.input_action,&actual,&id) ||
               !st_input_value(actual,fresh.input_slot,&actual_value) || !si_value_restorable(&actual_value) ||
               !st_input_value(fresh.input_action,fresh.input_slot,&source_value) ||
               !st_input_equal(&actual_value,&source_value)) goto done;
            request.settings_input_present=actual_value.present;request.settings_input_type=actual_value.type;
            memcpy(request.settings_input_payload,actual_value.payload,36);wcscpy(request.label,L"Zmień przypisanie");
        } else if(operation==SI_OP_FILENAME) {
            if(fresh.kind!=ST_INPUT_FILENAME || !st_input_filename(doc,request.settings_before_text,ST_TEXT_LIMIT)) goto done;
            wcscpy(request.label,L"Nazwa pliku profilu");
        } else {
            unsigned expected=operation==SI_OP_PROFILE_SAVE?ST_INPUT_SAVE:operation==SI_OP_PROFILE_LOAD?ST_INPUT_LOAD:ST_INPUT_DEFAULT;
            /* The ordinary helper cannot authorize a profile effect. Only a
             * digest explicitly approved by the presentation's second Enter
             * seals D2 -> this fresh D3 -> HWND D4. */
            if(!approved || fresh.kind!=expected || !st_input_toolbar_binding(doc,&fresh) ||
               !st_input_filename(doc,request.settings_before_text,ST_TEXT_LIMIT) || !si_profile_digest(doc,digest) ||
               memcmp(digest,approved,32) ||
               (operation!=SI_OP_PROFILE_DEFAULT && !si_filename_valid(request.settings_before_text))) goto done;
            request.confirmed=TRUE;memcpy(request.settings_input_digest,digest,32);
            wcscpy(request.label,operation==SI_OP_PROFILE_SAVE?L"Zapisz profil":operation==SI_OP_PROFILE_LOAD?L"Wczytaj profil":L"Domyślne przypisania");
        }
    } else {
        if(!popup || !popup->loaded || !si_native_stamp(doc,&stamp) || !stamp.native_valid || stamp.closed || stamp.capturing ||
           !si_current_popup(menu,doc,&current_popup) || current_popup.window!=stamp.popup || memcmp(popup,&current_popup,sizeof(*popup)) ||
           !st_input_global_action(stamp.source_action,&actual,&id) || id!=stamp.id ||
           !st_input_value(actual,stamp.slot,&actual_value) || !si_value_restorable(&actual_value)) goto done;
        request.settings_input_popup=stamp.popup;request.settings_input_action_model=stamp.source_action;request.settings_input_slot=stamp.slot;
        request.settings_input_present=actual_value.present;request.settings_input_type=actual_value.type;
        memcpy(request.settings_input_payload,actual_value.payload,36);
        if(operation==SI_OP_CAPTURE) {
            if(!si_popup_surface(menu,doc,&current_popup,SI_CANCEL,FALSE)) goto done;
            wcscpy(request.label,L"Odbierz jeden klawisz");
        } else {
            unsigned expected=operation==SI_OP_CANCEL?SI_CANCEL:operation==SI_OP_CLEAR?SI_CLEAR:SI_CONFIRM;
            if(button!=expected || !st_input_popup_binding(doc,&current_popup,expected) ||
               !si_popup_surface(menu,doc,&current_popup,expected,FALSE)) goto done;
            request.tester.ok_button=current_popup.button[expected];
            if(operation==SI_OP_CONFIRM) {
                if(!si_confirm_digest(doc,&current_popup,digest) ||
                   (*current_popup.text[2] && (!approved || memcmp(approved,digest,32))) ||
                   (approved && memcmp(approved,digest,32))) goto done;
                request.confirmed=approved!=NULL;memcpy(request.settings_input_digest,digest,32);
            }
            wcscpy(request.label,operation==SI_OP_CANCEL?L"Anuluj przypisanie":operation==SI_OP_CLEAR?L"Wyczyść przypisanie":L"Zatwierdź przypisanie");
        }
    }
    *out=request;ok=TRUE;
done:
    SecureZeroMemory(&request,sizeof(request));SecureZeroMemory(&fresh,sizeof(fresh));SecureZeroMemory(&stamp,sizeof(stamp));
    SecureZeroMemory(&actual_value,sizeof(actual_value));SecureZeroMemory(&source_value,sizeof(source_value));
    SecureZeroMemory(&current_popup,sizeof(current_popup));SecureZeroMemory(digest,sizeof(digest));return ok;
}
static BOOL request_si_action_approved(HMODULE self,const Menu *menu,const SettingsDocument *doc,unsigned operation,
                                      const SettingsItem *item,const StInputPopup *popup,unsigned button,DWORD key_tick,
                                      const unsigned char approved_digest[32]) {
    ActivationRequest request={0};BOOL ok=si_prepare_request(menu,doc,operation,item,popup,button,approved_digest,&request) &&
        post_activation(self,&request,key_tick);
    SecureZeroMemory(&request,sizeof(request));return ok;
}
static BOOL request_si_action(HMODULE self,const Menu *menu,const SettingsDocument *doc,unsigned operation,
                             const SettingsItem *item,const StInputPopup *popup,unsigned button,DWORD key_tick) {
    return request_si_action_approved(self,menu,doc,operation,item,popup,button,key_tick,NULL);
}
static BOOL si_prepare_restore_request(const Menu *menu,const SettingsDocument *doc,ActivationRequest *out) {
    ActivationRequest request={0};SettingsModel model,repeat;SettingsItem own={0};
    unsigned char digest[32]={0};BOOL available=FALSE,ok=FALSE;int index;
    if(!out) return FALSE;SecureZeroMemory(out,sizeof(*out));
    if(!SI_INPUT_ACTIONS_ENABLED) return FALSE;
    if(!menu || !doc || !doc->loaded || !st_model_current(doc,&model) ||
       !si_same_graph(&model,&doc->model) || model.selected!=doc->model.selected ||
       (index=st_footer_undo_index(doc))<0 || !st_footer_extra_current(doc,(unsigned)index,&own) ||
       own.kind!=ST_INPUT_RESTORE || own.control!=doc->layout.window || own.page!=model.selected ||
       !si_restore_idle() || !st_document_surface(menu,doc) || !st_tooltips_clear(menu) ||
       !si_undo_available(doc,&available) || !available || !si_restore_digest(doc,digest) ||
       !st_model_current(doc,&repeat) || memcmp(&model,&repeat,sizeof(model))) goto done;
    request.settings_input_action=TRUE;request.settings_input_operation=SI_OP_RESTORE;
    request.menu=*menu;request.found=menu->found;request.entry_id=80+SI_OP_RESTORE;
    request.settings_window=doc->layout.window;request.settings_model=model.address;
    request.settings_pages=model.pages;request.settings_records=model.records;request.settings_page=model.selected;
    request.settings_area=ST_AREA_FOOTER;request.settings_index=(unsigned)index;
    request.settings_kind=ST_INPUT_RESTORE;request.settings_control=doc->layout.window;
    memcpy(request.settings_input_digest,digest,32);wcscpy(request.label,L"Cofnij przypisania");
    if(!si_restore_request_identity(&request,doc)) goto done;
    *out=request;ok=TRUE;
done:
    SecureZeroMemory(&request,sizeof(request));SecureZeroMemory(&model,sizeof(model));
    SecureZeroMemory(&repeat,sizeof(repeat));SecureZeroMemory(&own,sizeof(own));SecureZeroMemory(digest,sizeof(digest));return ok;
}
static BOOL request_si_restore_action(HMODULE self,const Menu *menu,const SettingsDocument *doc,DWORD key_tick) {
    ActivationRequest request={0};BOOL ok=si_prepare_restore_request(menu,doc,&request) && post_activation(self,&request,key_tick);
    SecureZeroMemory(&request,sizeof(request));return ok;
}
#endif
