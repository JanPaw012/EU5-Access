/* Bounded settings popup metadata. The command accepts PID, exact creation
 * FILETIME and --popup/--preset. It uses only known-root discovery, query and RPM,
 * verifies the EXE hash, and never calls native EU5 functions or writes data.
 * Model+B8 is a candidate, not proof: WINDOW/name, same context, parent links
 * and root membership must agree before its tree is inspected. */
#define LOGIN_PROBE_TREE_ONLY
#include "login_probe.c"
#include "settings_content.inc"
#define ADVANCED_NODE_LIMIT 512u
typedef struct AdvancedNode { uintptr_t at,parent; unsigned depth; BOOL private_field,hidden; } AdvancedNode;

static BOOL advanced_private(uintptr_t vt,const char *name) {
    return vt==target_base+0x656DE80u || strstr(name,"edit") || strstr(name,"password") ||
        strstr(name,"email") || strstr(name,"filename") || strstr(name,"profile_name");
}
static BOOL advanced_records(uintptr_t widget,unsigned index) {
    uintptr_t data=0,array=0;int32_t count=0;
    if(!read_exact(widget+0xE8,&data,8)) return FALSE;
    if(!data) return TRUE;
    if(!ach_vector(data+0x90,32,64,&array,&count)) return FALSE;
    for(int32_t i=0;i<count;++i) {
        uintptr_t model=0,getter=0;unsigned char tag=0,final=0;uint32_t type=0;
        uintptr_t record=array+64u*(uintptr_t)i;
        if(!read_exact(record,&model,8) || !read_exact(record+0x28,&getter,8) ||
           !read_exact(record+0x30,&tag,1) || !read_exact(record+0x38,&type,4) ||
           !read_exact(record+0x3C,&final,1)) return FALSE;
        /* Supplied/getter union bytes are reported as metadata, never invoked
         * or interpreted as a model's private field contents. */
        printf("ADVANCED_RECORD node=%u index=%d type=%u tag=%u final=%u model=%llx getter=%llx\n",
            index,i,type,tag,final,(unsigned long long)model,(unsigned long long)getter);
    }
    return TRUE;
}
static BOOL advanced_callbacks(uintptr_t button,unsigned index) {
    const unsigned offsets[]={0x470,0x2D0,0x510,0x2F0,0x3D0,0x310};
    uintptr_t manager=0,single=0,actions=0;int32_t number=0;uint32_t descriptor=0;
    if(!read_exact(button+0xA00,&manager,8)) return FALSE;
    if(manager) {
        if(!read_exact(manager+0x88,&single,8) || !single || !read_exact(single+0x18,&descriptor,4) ||
           !ach_vector(button+0xA08,8,0x270,&actions,&number)) return FALSE;
        printf("ADVANCED_ACTION_MANAGER node=%u manager=%llx single=%llx descriptor=%u records=%d\n",
            index,(unsigned long long)manager,(unsigned long long)single,descriptor,number);
        for(int32_t i=0;i<number;++i) {
            uintptr_t record=actions+0x270u*(uintptr_t)i,array=0;int32_t callbacks=0,contexts=0;
            unsigned char tag=0,enabled=0;uint32_t codes[3]={0};
            if(!read_exact(record+0x268,&tag,1) || !read_exact(record+0xD0,&enabled,1)) return FALSE;
            if(tag==0 && (!ach_vector(record,8,72,&array,&callbacks) || !read_exact(record+0x2C,&contexts,4) ||
               !read_exact(record+0xB4,codes,12))) return FALSE;
            printf("ADVANCED_ACTION_RECORD node=%u index=%d tag=%u enabled=%u callbacks=%d contexts=%d codes=%u,%u,%u\n",
                index,i,tag,enabled,callbacks,contexts,codes[0],codes[1],codes[2]);
        }
    }
    for(unsigned g=0;g<sizeof(offsets)/sizeof(offsets[0]);++g) {
        uintptr_t array=0;int32_t count=0;
        if(!ach_vector(button+offsets[g],8,72,&array,&count)) return FALSE;
        printf("ADVANCED_CALLBACK_LIST node=%u offset=%x count=%d\n",index,offsets[g],count);
        for(int32_t i=0;i<count;++i) {
            uintptr_t callback=0,vt=0,function=0,owner=0,expression=0;
            if(!read_exact(array+72u*(uintptr_t)i+64u,&callback,8) || !callback ||
               !read_exact(callback,&vt,8) || !vt || !read_exact(vt+0x10,&function,8) ||
               !read_exact(callback+8,&owner,8)) return FALSE;
            if(vt==target_base+0x657D1B0u || vt==target_base+0x630B4B0u) {
                if(!read_exact(callback+0x10,&expression,8)) return FALSE;
            }
            printf("ADVANCED_CALLBACK node=%u offset=%x index=%d callback=%llx vt=%llx function=%llx owner=%llx expression=%llx\n",
                index,offsets[g],i,(unsigned long long)callback,(unsigned long long)(vt-target_base),
                (unsigned long long)(function?function-target_base:0),(unsigned long long)owner,(unsigned long long)expression);
            if(vt==target_base+0x657D1B0u && !login_callback_binding(button,callback,0)) return FALSE;
        }
    }
    return TRUE;
}
static BOOL advanced_popup_tree(uintptr_t popup,uintptr_t context) {
    AdvancedNode *queue=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,ADVANCED_NODE_LIMIT*sizeof(*queue));
    unsigned head=0,tail=1;BOOL ok=FALSE;
    if(!queue) return FALSE;
    queue[0]=(AdvancedNode){popup,0,0,FALSE,FALSE};
    while(head<tail) {
        unsigned index=head;AdvancedNode n=queue[head++];
        uintptr_t vt,parent,ctx,child[256];uint32_t flags,count;float alpha[2];
        char name[129]={0},repeat[129]={0};unsigned length=0;
        if(!read_exact(n.at,&vt,8) || !read_exact(n.at+0xF0,&parent,8) ||
           (n.depth && parent!=n.parent) || !read_exact(n.at+0xE0,&ctx,8) || ctx!=context ||
           !read_exact(n.at+0xD8,&flags,4) || !read_exact(n.at+0x110,alpha,8) ||
           !gui_tree_children(n.at,child,&count) || tail+count>ADVANCED_NODE_LIMIT ||
           (count && n.depth>=32)) goto done;
        BOOL named=pdx_read_utf8(n.at+0x198,name,repeat,128,&length);
        if(!named) name[0]=0;
        n.private_field=n.private_field || advanced_private(vt,name);
        n.hidden=n.hidden || (flags&0x18u)!=0;
        printf("ADVANCED_NODE index=%u depth=%u at=%llx parent=%llx vt=%llx context=%llx flags=%x alpha=%g,%g children=%u name=%s private=%d hidden=%d\n",
            index,n.depth,(unsigned long long)n.at,(unsigned long long)parent,(unsigned long long)(vt-target_base),
            (unsigned long long)ctx,flags&0xFFFFFu,alpha[0],alpha[1],count,name,n.private_field,n.hidden);
        if(!n.private_field) {
            if(!advanced_records(n.at,index)) goto done;
            if(vt==target_base+BUTTON_VTABLE_RVA && !advanced_callbacks(n.at,index)) goto done;
            if(!n.hidden && vt==target_base+TEXT_VTABLE_RVA) {
                WCHAR text[MAX_TESTER_TEXT]={0};char utf8[16384]={0};
                if(!ca_widget_text(n.at,text,MAX_TESTER_TEXT,TRUE) ||
                   WideCharToMultiByte(CP_UTF8,0,text,-1,utf8,sizeof(utf8),NULL,NULL)<=0) goto done;
                printf("ADVANCED_PUBLIC_TEXT index=%u value=%s\n",index,utf8);
            }
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].at==child[i]) goto done;
            queue[tail++]=(AdvancedNode){child[i],n.at,n.depth+1,n.private_field,n.hidden};
        }
    }
    printf("ADVANCED_TREE_COMPLETE nodes=%u private_edit_payloads_read=0\n",tail);ok=TRUE;
done:
    HeapFree(GetProcessHeap(),0,queue);return ok;
}
static BOOL advanced_identifier(uintptr_t field,char out[129]) {
    char again[129]={0};unsigned length=0;
    if(!pdx_read_utf8(field,out,again,128,&length) || !length) return FALSE;
    for(unsigned i=0;i<length;++i) {
        unsigned char c=(unsigned char)out[i];
        if(!((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') ||
           c=='_' || c=='.' || c=='/' || c==':' || c=='-' || c==' ')) return FALSE;
    }
    return TRUE;
}
static BOOL advanced_script(uintptr_t field,const char *kind,unsigned preset,unsigned dependency) {
    uintptr_t array=0,again=0;int32_t count=0,repeat=0;unsigned char bytes[4096]={0},second[4096]={0};
    if(!ach_vector(field,4096,1,&array,&count) ||
       (count && (!read_exact(array,bytes,(SIZE_T)count) || !read_exact(array,second,(SIZE_T)count) ||
                  memcmp(bytes,second,(size_t)count))) ||
       !ach_vector(field,4096,1,&again,&repeat) || again!=array || repeat!=count) return FALSE;
    printf("ADVANCED_PRESET_SCRIPT kind=%s preset=%u dependency=%u bytes=%d first128=",kind,preset,dependency,count);
    unsigned shown=(unsigned)count<128u?(unsigned)count:128u;
    for(unsigned i=0;i<shown;++i) printf("%02x",bytes[i]);
    printf("\n");return TRUE;
}
static BOOL advanced_preset_target(uintptr_t target,unsigned index) {
    uintptr_t vt=0,descriptor=0;char key[129]={0},category[129]={0};
    if(!read_exact(target,&vt,8) || !advanced_identifier(target+0x78,key) ||
       !advanced_identifier(target+0x88,category) || !read_exact(target+0x100,&descriptor,8)) return FALSE;
    unsigned kind=ST_UNSUPPORTED;
    if(vt==target_base+0x65C01A8u) kind=ST_BOOL;
    else if(vt==target_base+0x6328DA8u) kind=ST_INT;
    else if(vt==target_base+0x62E08A8u) kind=ST_FLOAT;
    else if(st_enum_type(target)) kind=ST_ENUM;
    StValue value={0};BOOL numeric=kind!=ST_UNSUPPORTED && st_value(target,kind,0x100,&value);
    printf("ADVANCED_PRESET_TARGET index=%u setting=%llx vt=%llx key=%s label_key=%s descriptor=%llx numeric_verified=%d",
        index,(unsigned long long)target,(unsigned long long)(vt-target_base),key,category,
        (unsigned long long)descriptor,numeric);
    if(numeric) printf(" kind=%u bits=%llx value=%.9g min=%.9g max=%.9g step=%.9g event=%u",
        kind,(unsigned long long)value.bits,value.value,value.min,value.max,value.step,value.event_requirement);
    printf(" string_payloads_read=0\n");return TRUE;
}
static BOOL advanced_preset(const SettingsLayout *layout,const SettingsModel *model) {
    uintptr_t setting=0;unsigned candidates=0,visited=0;
    /* Walk only the already verified all-page graph, bounded by 4096 entries.
     * This mode works while a different page or a settings popup is selected. */
    for(unsigned p=0;p<model->page_count;++p) for(int32_t g=0;g<model->page[p].group_count;++g) {
        uintptr_t group=0,entries=0;int32_t count=0;
        if(!read_exact(model->page[p].groups+8u*(uintptr_t)g,&group,8) ||
           !st_pointer_vector(group+0x48,ST_ENTRY_LIMIT,&entries,&count) || visited+(unsigned)count>4096u) return FALSE;
        visited+=(unsigned)count;
        for(int32_t i=0;i<count;++i) {
            uintptr_t entry=0,target=0;
            if(!read_exact(entries+8u*(uintptr_t)i,&entry,8) || !read_exact(entry+0x30,&target,8)) return FALSE;
            if(ach_vt(target,0x65C0828u) && target!=setting) { setting=target;++candidates; }
        }
    }
    printf("ADVANCED_PRESET_DISCOVERY candidates=%u visited=%u actual_setting=%llx\n",candidates,visited,(unsigned long long)setting);
    if(candidates!=1 || !setting) return FALSE;
    uintptr_t presets=0,targets=0;int32_t count=0,target_count=0;char key[129]={0},category[129]={0};uint64_t pending=0;
    if(!advanced_identifier(setting+0x78,key) || !advanced_identifier(setting+0x88,category) ||
       !ach_vector(setting+0x190,32,0x40,&presets,&count) || !count ||
       !ach_vector(setting+0x1A8,128,8,&targets,&target_count)) return FALSE;
    BOOL pending_ok=st_variant(setting,0x100,0x75C4750u,&pending);
    printf("ADVANCED_PRESET_MODEL key=%s label_key=%s presets=%d targets=%d pending_int_verified=%d pending_bits=%llx\n",
        key,category,count,target_count,pending_ok,(unsigned long long)(pending_ok?pending:0));
    for(int32_t p=0;p<count;++p) {
        uintptr_t preset=presets+0x40u*(uintptr_t)p,dependencies=0;int32_t nc=0;
        char preset_key[129]={0},key_sample[129]={0},key_repeat[129]={0};unsigned key_length=0;
        unsigned char key_tag=0;uintptr_t raw_array=0;int32_t raw_capacity=0,raw_count=0;
        BOOL key_tag_read=read_exact(preset+0x17,&key_tag,1);
        BOOL key_read=pdx_read_utf8(preset+8,key_sample,key_repeat,128,&key_length);
        BOOL key_identifier=advanced_identifier(preset+8,preset_key);
        BOOL vector_header_read=read_exact(preset+0x28,&raw_array,8) &&
            read_exact(preset+0x30,&raw_capacity,4) && read_exact(preset+0x34,&raw_count,4);
        BOOL vector_valid=ach_vector(preset+0x28,128,0x98,&dependencies,&nc);
        printf("ADVANCED_PRESET_STAGE index=%d record=%llx key_field_offset=8 key_tag_read=%d key_tag=%u key_read=%d key_length=%u key_empty=%d key_identifier=%d vector_field_offset=28 header_read=%d array=%llx capacity=%d count=%d vector_valid=%d\n",
            p,(unsigned long long)preset,key_tag_read,key_tag,key_read,key_length,key_read&&!key_length,key_identifier,
            vector_header_read,(unsigned long long)raw_array,raw_capacity,raw_count,vector_valid);
        /* The live record0 has a valid empty PdxString and an entirely zero
         * dependencies vector. Inspect it as an unnamed empty record only;
         * neither a user-facing name nor an actionable meaning is inferred. */
        BOOL empty_first=p==0 && key_tag_read && key_tag==0 && key_read && !key_length &&
            vector_header_read && !raw_array && !raw_capacity && !raw_count && vector_valid && !nc;
        if((!key_identifier && !empty_first) || !vector_valid) return FALSE;
        printf("ADVANCED_PRESET_ROW index=%d key=%s key_empty=%d dependencies=%d\n",p,preset_key,empty_first,nc);
        for(int32_t d=0;d<nc;++d) {
            uintptr_t dependency=dependencies+0x98u*(uintptr_t)d;unsigned char conditioned=0,negate=0;
            char target_key[129]={0},target_category[129]={0};
            if(!advanced_identifier(dependency,target_key) || !advanced_identifier(dependency+0x10,target_category) ||
               !read_exact(dependency+0x90,&conditioned,1) || conditioned>1) return FALSE;
            printf("ADVANCED_PRESET_DEPENDENCY preset=%d index=%d key=%s category=%s has_condition=%u\n",
                p,d,target_key,target_category,conditioned);
            if(!advanced_script(dependency+0x20,"value",(unsigned)p,(unsigned)d)) return FALSE;
            if(conditioned) {
                char condition_key[129]={0},condition_category[129]={0};
                if(!advanced_identifier(dependency+0x40,condition_key) ||
                   !advanced_identifier(dependency+0x50,condition_category) ||
                   !read_exact(dependency+0x88,&negate,1) || negate>1) return FALSE;
                printf("ADVANCED_PRESET_CONDITION preset=%d dependency=%d key=%s category=%s negate=%u\n",
                    p,d,condition_key,condition_category,negate);
                if(!advanced_script(dependency+0x68,"condition",(unsigned)p,(unsigned)d)) return FALSE;
            }
        }
    }
    for(int32_t i=0;i<target_count;++i) {
        uintptr_t target=0;if(!read_exact(targets+8u*(uintptr_t)i,&target,8) || !target ||
           !advanced_preset_target(target,(unsigned)i)) return FALSE;
    }
    SettingsModel repeat={0};uintptr_t again=0;int32_t number=0;
    return st_model(layout,&repeat) && !memcmp(model,&repeat,sizeof(repeat)) && ach_vt(setting,0x65C0828u) &&
        ach_vector(setting+0x190,32,0x40,&again,&number) && again==presets && number==count &&
        ach_vector(setting+0x1A8,128,8,&again,&number) && again==targets && number==target_count;
}
static BOOL advanced_input_source(uintptr_t grid,uintptr_t setting) {
    uintptr_t provider=0,source=0,vt=0,owner=0,again=0;unsigned char state=0,repeat=0;
    return read_exact(grid+0x378,&provider,8) && provider && read_exact(provider,&source,8) && source &&
        read_exact(source,&vt,8) && vt==target_base+0x65101E8u &&
        read_exact(source+0xD8,&owner,8) && owner==setting+0x130 &&
        read_exact(source+0xE0,&state,1) && !state &&
        read_exact(grid+0x378,&again,8) && again==provider && read_exact(provider,&again,8) && again==source &&
        read_exact(source,&again,8) && again==vt && read_exact(source+0xD8,&again,8) && again==owner &&
        read_exact(source+0xE0,&repeat,1) && repeat==state;
}
static BOOL advanced_show_expression(uintptr_t button,unsigned setting_index,unsigned slot) {
    uintptr_t callbacks=0,callback=0,vt=0,owner=0,expression=0,nested=0,literals=0;int32_t count=0,nn=0,nl=0;
    if(!ach_vector(button+0x310,8,72,&callbacks,&count) || count!=1 ||
       !read_exact(callbacks+0x40,&callback,8) || !callback || !read_exact(callback,&vt,8) ||
       vt!=target_base+0x657D1B0u || !read_exact(callback+8,&owner,8) || owner!=button ||
       !read_exact(callback+0x10,&expression,8) || !expression ||
       !ach_vector(expression,8,96,&nested,&nn) || !ach_vector(expression+0xA0,8,48,&literals,&nl) ||
       !login_callback_binding(button,callback,0)) return FALSE;
    printf("ADVANCED_SHOW_EXPRESSION setting_index=%u slot=%u button=%llx expression=%llx nested=%d literals=%d\n",
        setting_index,slot,(unsigned long long)button,(unsigned long long)expression,nn,nl);
    for(int32_t i=0;i<nn;++i) {
        uintptr_t at=nested+96u*(uintptr_t)i;
        struct {uintptr_t wrapper;int32_t kind,value_index,dependency_index;uint32_t type;unsigned char flag;} a={0},b={0};
        for(unsigned sample=0;sample<2;++sample) {
            if(!read_exact(at+0x20,&b.kind,4) || !read_exact(at+0x28,&b.wrapper,8) ||
               !read_exact(at+0x40,&b.type,4) || !read_exact(at+0x44,&b.flag,1) ||
               !read_exact(at+0x48,&b.value_index,4) || !read_exact(at+0x4C,&b.dependency_index,4)) return FALSE;
            if(!sample) a=b;else if(memcmp(&a,&b,sizeof(a))) return FALSE;
        }
        printf("ADVANCED_SHOW_NESTED setting_index=%u slot=%u index=%d address=%llx kind20=%d wrapper28=%llx type40=%u flag44=%u field48=%d dependency_index4c=%d unused_bytes_read=0\n",
            setting_index,slot,i,(unsigned long long)at,a.kind,(unsigned long long)(a.wrapper-target_base),a.type,a.flag,a.value_index,a.dependency_index);
    }
    for(int32_t i=0;i<nl;++i) {
        uintptr_t at=literals+48u*(uintptr_t)i,descriptor=0;uint64_t bits=0;
        if(!read_exact(at,&descriptor,8)) return FALSE;
        BOOL typed=st_variant(at,0,0x75C4750u,&bits);
        printf("ADVANCED_SHOW_LITERAL setting_index=%u slot=%u index=%d address=%llx descriptor=%llx indirect=%u int32_verified=%d",
            setting_index,slot,i,(unsigned long long)at,(unsigned long long)((descriptor&~(uintptr_t)1)-target_base),
            (unsigned)(descriptor&1u),typed);
        if(typed) printf(" value=%d",(int32_t)(uint32_t)bits);
        printf(" unused_bytes_read=0 string_payloads_read=0\n");
        if(!typed) return FALSE;
    }
    uintptr_t again=0;int32_t number=0;
    return read_exact(callback+0x10,&again,8) && again==expression &&
        ach_vector(expression,8,96,&again,&number) && again==nested && number==nn &&
        ach_vector(expression+0xA0,8,48,&again,&number) && again==literals && number==nl;
}
static BOOL advanced_input_global(uintptr_t source,unsigned setting_index,unsigned slot) {
    uintptr_t actual=0,again=0;uint32_t id=0,repeat_id=0;
    StInputValue copy={0},global={0},repeat_copy={0},repeat_global={0};BOOL ok=FALSE;
    if(!st_input_global_action(source,&actual,&id) || !st_input_value(source,slot,&copy) ||
       !st_input_value(actual,slot,&global) || !st_input_value(source,slot,&repeat_copy) ||
       !st_input_value(actual,slot,&repeat_global) || !st_input_global_action(source,&again,&repeat_id) ||
       again!=actual || repeat_id!=id || !st_input_equal(&copy,&repeat_copy) || !st_input_equal(&global,&repeat_global)) goto done;
    BOOL equal=st_input_equal(&copy,&global);
    printf("ADVANCED_INPUT_GLOBAL_STATE setting_index=%u slot=%u id=%u source=%llx actual=%llx source_present=%u source_type=%d actual_present=%u actual_type=%d equal_normalized=%d payloads_logged=0\n",
        setting_index,slot,id,(unsigned long long)source,(unsigned long long)actual,copy.present,copy.type,global.present,global.type,equal);
    ok=equal;
done:
    SecureZeroMemory(&copy,sizeof(copy));SecureZeroMemory(&global,sizeof(global));
    SecureZeroMemory(&repeat_copy,sizeof(repeat_copy));SecureZeroMemory(&repeat_global,sizeof(repeat_global));return ok;
}
static BOOL advanced_input_metadata(const SettingsLayout *layout,const SettingsModel *model) {
    GuiTreeNode *queue=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,8192u*sizeof(*queue));
    unsigned head=0,tail=1,sets=0,actions_total=0;uintptr_t seen[8]={0};BOOL ok=FALSE;
    if(!queue) return FALSE;
    queue[0]=(GuiTreeNode){layout->window,0,0};
    while(head<tail) {
        GuiTreeNode node=queue[head++];uintptr_t child[256],parent=0;uint32_t count=0;
        if(!read_exact(node.address+0xF0,&parent,8) || (node.depth && parent!=node.parent) ||
           !gui_tree_children(node.address,child,&count) || tail+count>8192u ||
           (count && node.depth>=32)) goto done;
        if(object_name_is(node.address,"setting_input_binding")) {
            uintptr_t entry=0,setting=0,array=0,grid=0;int32_t number=0;BOOL member=FALSE;
            if(sets>=8 || !ach_vt(node.address,0x656D6E8u) || count!=1 ||
               !st_record(node.address,1532,1,&entry) || !read_exact(entry+0x30,&setting,8) ||
               !ach_vt(setting,0x65C0630u)) goto done;
            for(unsigned i=0;i<sets;++i) if(seen[i]==setting) goto done;
            for(int32_t g=0;g<model->page[model->selected_index].group_count;++g) {
                uintptr_t group=0;
                if(!read_exact(model->page[model->selected_index].groups+8u*(uintptr_t)g,&group,8)) goto done;
                if(st_member(group+0x48,ST_ENTRY_LIMIT,entry,NULL)) member=TRUE;
            }
            grid=child[0];
            if(!member || !ach_vt(grid,0x656BE68u) || !object_name_is(grid,"setting_input_actions_gridbox") ||
               !st_attached(layout,node.address) || !st_attached(layout,grid) || !advanced_input_source(grid,setting) ||
               !ach_vector(setting+0x130,256,0xB8,&array,&number)) goto done;
            uintptr_t flows[256];uint32_t flow_count=0;
            if(!gui_tree_children(grid,flows,&flow_count) || flow_count!=(unsigned)number) goto done;
            printf("ADVANCED_INPUT_VECTOR index=%u wrapper=%llx entry=%llx setting=%llx vector_field=%llx array=%llx count=%d stride=b8 grid=%llx datasource_verified=1 datasource_path=grid378_to_provider0\n",
                sets,(unsigned long long)node.address,(unsigned long long)entry,(unsigned long long)setting,
                (unsigned long long)(setting+0x130),(unsigned long long)array,number,(unsigned long long)grid);
            for(unsigned i=0;i<flow_count;++i) {
                uintptr_t action=0,buttons[256];uint32_t button_count=0;BOOL visible=FALSE;
                if(!ach_vt(flows[i],0x6582930u) || !st_record(flows[i],1494,0,&action) ||
                   !st_visible(flows[i],&visible) || !st_attached(layout,flows[i]) ||
                   action<array || (action-array)%0xB8u || (action-array)/0xB8u>=(uintptr_t)number ||
                   !gui_tree_children(flows[i],buttons,&button_count) || button_count!=3 ||
                   !ach_vt(buttons[0],TEXT_VTABLE_RVA) || !ach_vt(buttons[1],BUTTON_VTABLE_RVA) ||
                   !ach_vt(buttons[2],BUTTON_VTABLE_RVA) || !object_name_is(buttons[1],"input_hotkey_1") ||
                   !object_name_is(buttons[2],"input_hotkey_2") || !st_attached(layout,buttons[0]) ||
                   !st_attached(layout,buttons[1]) || !st_attached(layout,buttons[2])) goto done;
                printf("ADVANCED_INPUT_MEMBER setting_index=%u row=%u flow=%llx action=%llx action_index=%llu visible=%d label_widget=%llx slot0=%llx slot1=%llx verified=1\n",
                    sets,i,(unsigned long long)flows[i],(unsigned long long)action,
                    (unsigned long long)((action-array)/0xB8u),visible,(unsigned long long)buttons[0],
                    (unsigned long long)buttons[1],(unsigned long long)buttons[2]);
                if(i==0 && (!advanced_input_global(action,sets,0) || !advanced_input_global(action,sets,1) ||
                   !advanced_show_expression(buttons[1],sets,0) || !advanced_show_expression(buttons[2],sets,1))) goto done;
            }
            uintptr_t repeat_array=0;int32_t repeat_count=0;
            if(!ach_vector(setting+0x130,256,0xB8,&repeat_array,&repeat_count) || repeat_array!=array || repeat_count!=number ||
               !advanced_input_source(grid,setting)) goto done;
            seen[sets++]=setting;actions_total+=(unsigned)number;
        }
        for(unsigned i=0;i<count;++i) {
            for(unsigned j=0;j<tail;++j) if(queue[j].address==child[i]) goto done;
            queue[tail++]=(GuiTreeNode){child[i],node.address,node.depth+1};
        }
    }
    SettingsModel repeat={0};
    ok=sets && st_model(layout,&repeat) && !memcmp(model,&repeat,sizeof(repeat));
    printf("ADVANCED_INPUT_COMPLETE settings=%u actions=%u graph_stable=%d payloads_read=0\n",sets,actions_total,ok);
done:
    HeapFree(GetProcessHeap(),0,queue);return ok;
}
int main(int argc,char **argv) {
    if(argc!=4 || (strcmp(argv[3],"--popup") && strcmp(argv[3],"--preset") && strcmp(argv[3],"--input-metadata"))) return 1;
    BOOL preset_mode=!strcmp(argv[3],"--preset");
    BOOL input_mode=!strcmp(argv[3],"--input-metadata");
    char *end=NULL;unsigned long parsed_pid=strtoul(argv[1],&end,10);
    if(!*argv[1] || *end || !parsed_pid || parsed_pid>MAXDWORD) return 1;
    end=NULL;ULONGLONG expected=strtoull(argv[2],&end,10);
    if(!*argv[2] || *end || !expected || argv[1][0]=='-' || argv[2][0]=='-') return 1;
    DWORD pid=(DWORD)parsed_pid;int result=2;
    target_handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    FILETIME created,ended,kernel,user;
    if(!target_handle || !GetProcessTimes(target_handle,&created,&ended,&kernel,&user) ||
       (((ULONGLONG)created.dwHighDateTime<<32)|created.dwLowDateTime)!=expected) goto done;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    MODULEENTRY32W module={0};module.dwSize=sizeof(module);result=3;
    if(snap==INVALID_HANDLE_VALUE) goto done;
    BOOL module_ok=Module32FirstW(snap,&module) && !_wcsicmp(module.szModule,L"eu5.exe");
    target_base=module_ok?(uintptr_t)module.modBaseAddr:0;CloseHandle(snap);
    if(!module_ok) goto done;
    result=4;if(!exact_game_hash()) goto done;
    Menu menu={0};uintptr_t login=0;unsigned logins=0;result=5;
    if(!login_state_roots(&menu,&login,&logins) || menu.found.settings_windows!=1 ||
       !object_name_is(menu.found.settings.address,"jomini_settings_window")) goto done;
    SettingsLayout layout={0};SettingsModel model={0},repeat_model={0};
    layout.window=menu.found.settings.address;result=6;
    if(!read_exact(layout.window+0xE0,&layout.context,8) || !layout.context ||
       !read_exact(layout.context+0xD8,&layout.root,8) || !object_name_is(layout.root,"_root_") ||
       !credits_parent_chain(layout.window,layout.context,layout.root,FALSE) || !st_model(&layout,&model)) goto done;
    if(preset_mode || input_mode) {
        printf("ADVANCED_READ_ONLY pid=%lu creation=%llu settings=%llx model=%llx mode=%s native_calls=0 heap_scan=0 private_edit_payloads_read=0\n",
            (unsigned long)pid,(unsigned long long)expected,(unsigned long long)layout.window,(unsigned long long)model.address,
            preset_mode?"preset":"input-metadata");
        BOOL stable=(preset_mode?advanced_preset(&layout,&model):advanced_input_metadata(&layout,&model)) && gui_roots_match_found(&menu.found);
        printf("ADVANCED_END stable=%d native_calls=0 string_payloads_read=0\n",stable);result=stable?0:9;goto done;
    }
    uintptr_t popup=0,again=0,context=0,parent=0,vt=0;uint32_t flags=0;
    if(!read_exact(model.address+0xB8,&popup,8)) goto done;
    printf("ADVANCED_READ_ONLY pid=%lu creation=%llu settings=%llx model=%llx popup_candidate=%llx native_calls=0 heap_scan=0 private_edit_payloads_read=0\n",
        (unsigned long)pid,(unsigned long long)expected,(unsigned long long)layout.window,
        (unsigned long long)model.address,(unsigned long long)popup);
    result=7;
    if(!popup || !read_exact(popup,&vt,8) || !read_exact(popup+0xE0,&context,8) ||
       !read_exact(popup+0xF0,&parent,8) || !read_exact(popup+0xD8,&flags,4)) goto done;
    BOOL named=object_name_is(popup,"jomini_settings_popup");
    BOOL attached=vt==target_base+WINDOW_VTABLE_RVA && named && context==layout.context &&
        credits_parent_chain(popup,context,layout.root,FALSE);
    printf("ADVANCED_POPUP vt=%llx name_exact=%d context=%llx same_context=%d parent=%llx flags=%x attached=%d shown_chain=%d\n",
        (unsigned long long)(vt-target_base),named,(unsigned long long)context,context==layout.context,
        (unsigned long long)parent,flags&0xFFFFFu,attached,attached&&credits_parent_chain(popup,context,layout.root,TRUE));
    if(!attached || !read_exact(model.address+0xB8,&again,8) || again!=popup) goto done;
    result=8;if(!advanced_popup_tree(popup,context)) goto done;
    BOOL stable=st_model(&layout,&repeat_model) && !memcmp(&model,&repeat_model,sizeof(model)) &&
        read_exact(model.address+0xB8,&again,8) && again==popup &&
        ach_vt(popup,WINDOW_VTABLE_RVA) && object_name_is(popup,"jomini_settings_popup") &&
        credits_parent_chain(popup,context,layout.root,FALSE) && gui_roots_match_found(&menu.found);
    printf("ADVANCED_END stable=%d native_calls=0 private_edit_payloads_read=0\n",stable);
    result=stable?0:9;
done:
    if(target_handle) CloseHandle(target_handle);target_handle=NULL;return result;
}
