/* One bounded, read-only process measurement. No game or private payloads. */
#define main unused_tester_probe_main
#include "db67_tester_adapter_probe.c"
#undef main
#include "db67_mods_metadata.inc"
#include "db67_mods_binding.inc"
#include "db67_mods_catalog_metadata.inc"
static void dmp_name(const char *name){putchar('"');for(const unsigned char *p=(const unsigned char *)name;*p;++p){
    if(*p=='"' || *p=='\\')putchar('\\');if(*p>=32 && *p<127)putchar(*p);else printf("\\u%04x",*p);}putchar('"');}
static void dmp_callbacks(uintptr_t button){
    AmBindingVector actions={0};unsigned phase=1;uintptr_t observed_vt=0;RdsScope *scope=rds_begin();BOOL okay=scope && am_binding_vector(button+0xA00,4,0x270,-1,&actions);
    struct {uintptr_t wrapper,vt;uint32_t required;int32_t kind;unsigned char tag;} rows[4][4]={0};unsigned counts[4]={0};
    for(int32_t i=0;okay && i<actions.count;++i){uintptr_t record=actions.array+(uintptr_t)i*0x270;AmBindingVector callbacks;
        phase=2;okay=am_binding_vector(record,4,72,-1,&callbacks);
        for(int32_t j=0;okay && j<callbacks.count;++j){uintptr_t callable=0,owner=0,statement=0,vt=0,method=0;
            phase=3;okay=read_exact(callbacks.array+(uintptr_t)j*72+0x40,&callable,8) && s67r_pointer(callable) && read_exact(callable,&vt,8);
            observed_vt=vt;
            if(okay){phase=4;okay=vt==tester_base+0xCCF3F38u && read_exact(vt+0x10,&method,8) && method==tester_base+0x73C6440u &&
                read_exact(callable+8,&owner,8) && owner==button &&
                read_exact(callable+0x10,&statement,8) && s67r_pointer(statement);
            }
            /* 5B8D580 passes the primary expression at SPdxDataStatement+248
             * to7B13CF0. These remain research metadata, not action admission. */
            if(okay){phase=5;rows[i][j].vt=vt;uintptr_t expression=statement+0x248;
                okay=read_exact(expression+0xD8,&rows[i][j].wrapper,8) &&
                read_exact(expression+0xF0,&rows[i][j].required,4) && read_exact(expression+0xD4,&rows[i][j].kind,4) &&
                read_exact(record+0x268,&rows[i][j].tag,1) && rows[i][j].wrapper>=tester_base && rows[i][j].wrapper<tester_base+DB67_SIZE_OF_IMAGE;}
        }
        if(okay)counts[i]=(unsigned)callbacks.count;
    }
    if(scope)okay=rds_finish(scope,okay);
    printf("{\"complete\":%s,\"phase\":%u,\"callable_vt_rva\":\"%llx\",\"descriptor_count\":%d,\"actions\":[",okay?"true":"false",phase,
        (unsigned long long)(observed_vt>=tester_base && observed_vt<tester_base+DB67_SIZE_OF_IMAGE?observed_vt-tester_base:0),actions.count);
    if(okay)for(int32_t i=0;i<actions.count;++i){printf("%s[",i?",":"");for(unsigned j=0;j<counts[i];++j){
        printf("%s{\"wrapper_rva\":\"%llx\",\"type\":%u,\"kind\":%d,\"tag\":%u}",j?",":"",(unsigned long long)(rows[i][j].wrapper-tester_base),rows[i][j].required,rows[i][j].kind,rows[i][j].tag);}putchar(']');}
    printf("]}");
}
static void dmp_action_metadata(const S67ModsMetadata *m,const S67ModsBinding *b){
    S67ModsMetadata *shape=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*shape));Link chain[32];unsigned depth=0;
    Db67NativeWidgetMetadata widget={0};Db67NativeReadOps ops={NULL,s67p_read};
    Db67NativeWidgetTarget target={tester_base,b->button,m->context,tester_base+DB67_VT_BUTTON_RVA};
    uintptr_t parent=0;unsigned char state[3]={0};uint32_t blocked[2]={0},mask=0;BOOL native_widget=FALSE;
    RdsScope *scope=rds_begin();BOOL okay=scope && shape && read_exact(b->button+0xF0,&parent,8) &&
        s67dm_collect(b->button,parent,m->context,shape) && s67r_chain(b->button,m->context,m->root,TRUE,chain,&depth) &&
        read_exact(b->button+0x8F0,&state[0],1) && read_exact(b->button+0x8F8,&state[1],1) &&
        read_exact(b->button+0x8F9,&state[2],1) && read_exact(b->button+0x8E0,blocked,8) && read_exact(b->button+0x8E8,&mask,4);
    if(okay)native_widget=db67_native_widget_check(&ops,&target,&widget)==DB67_NATIVE_METADATA_OBSERVED;
    if(scope)okay=rds_finish(scope,okay);
    printf("{\"complete\":%s,\"native_widget\":%s,\"state\":%u,\"propagate\":%u,\"receive\":%u,\"blocked\":[%u,%u],\"primary_mask\":%u,\"chain\":[",
        okay?"true":"false",okay && native_widget?"true":"false",state[0],state[1],state[2],blocked[0],blocked[1],mask);
    if(okay)for(unsigned i=0;i<depth;++i)printf("%s\"%llx\"",i?",":"",(unsigned long long)(chain[i].vtable-tester_base));
    printf("],\"subtree\":[");
    if(okay)for(unsigned i=0;i<shape->count;++i){int up=-1;for(unsigned j=0;j<i;++j)if(shape->nodes[j].address==shape->nodes[i].parent)up=(int)j;
        printf("%s{\"id\":%u,\"parent\":%d,\"vt_rva\":\"%llx\",\"children\":%u",i?",":"",i,up,(unsigned long long)(shape->nodes[i].vt-tester_base),shape->nodes[i].count);
        if(shape->nodes[i].vt==tester_base+DB67_VT_BUTTON_RVA){uintptr_t manager=0;int32_t descriptors=0;unsigned char state3[3]={0};
            RdsScope *inner=rds_begin();BOOL observed=inner && read_exact(shape->nodes[i].address+0x9F8,&manager,8) &&
                read_exact(shape->nodes[i].address+0xA0C,&descriptors,4) && read_exact(shape->nodes[i].address+0x8F0,&state3[0],1) &&
                read_exact(shape->nodes[i].address+0x8F8,&state3[1],1) && read_exact(shape->nodes[i].address+0x8F9,&state3[2],1);
            if(inner)observed=rds_finish(inner,observed);
            printf(",\"button_metadata\":{\"observed\":%s,\"manager_present\":%s,\"descriptors\":%d,\"state\":%u,\"propagate\":%u,\"receive\":%u}",observed?"true":"false",observed && manager?"true":"false",descriptors,state3[0],state3[1],state3[2]);}
        putchar('}');}
    printf("]}");if(shape)HeapFree(GetProcessHeap(),0,shape);
}
static void dmp_catalog_items(const S67ModsBinding *binding,const S67ModsCatalogMetadata *catalog){
    struct {uintptr_t vt;BOOL owner_matches;} item[2][128]={0};
    const AmBindingVector *list[2]={&catalog->selected_mods,&catalog->selected_dlcs};BOOL okay=catalog->selected_found;
    RdsScope *scope=rds_begin();if(!scope)okay=FALSE;
    for(unsigned group=0;okay && group<2;++group){if(list[group]->count>128){okay=FALSE;break;}
        for(int32_t i=0;okay && i<list[group]->count;++i){uintptr_t at=0,owner=0;
            okay=read_exact(list[group]->array+(uintptr_t)i*8,&at,8) && s67r_pointer(at) && read_exact(at,&item[group][i].vt,8) &&
                item[group][i].vt>=tester_base && item[group][i].vt<tester_base+DB67_SIZE_OF_IMAGE && read_exact(at+0x10,&owner,8);
            item[group][i].owner_matches=owner==binding->mods;
        }
    }
    if(scope)okay=rds_finish(scope,okay);
    printf("{\"complete\":%s,\"groups\":[",okay?"true":"false");
    if(okay)for(unsigned group=0;group<2;++group){printf("%s[",group?",":"");for(int32_t i=0;i<list[group]->count;++i){
        printf("%s{\"vt_rva\":\"%llx\",\"owner_is_mods\":%s}",i?",":"",(unsigned long long)(item[group][i].vt-tester_base),item[group][i].owner_matches?"true":"false");}putchar(']');}
    printf("]}");
}
int main(int argc,char **argv){
    if(argc!=3)return 1;char *end=NULL;unsigned long pid=strtoul(argv[1],&end,10);if(!pid || *end)return 1;
    uint64_t creation=strtoull(argv[2],&end,10);if(!creation || *end)return 1;
    tester_started=GetTickCount();tester_process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,(DWORD)pid);
    if(!tester_process)return 2;FILETIME c,e,k,u;
    if(!GetProcessTimes(tester_process,&c,&e,&k,&u) || (((uint64_t)c.dwHighDateTime<<32)|c.dwLowDateTime)!=creation)return 3;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,(DWORD)pid);MODULEENTRY32W m={.dwSize=sizeof(m)};
    if(modules==INVALID_HANDLE_VALUE || !Module32FirstW(modules,&m) || _wcsicmp(m.szModule,L"eu5.exe") || m.modBaseSize!=DB67_SIZE_OF_IMAGE)return 4;
    CloseHandle(modules);tester_base=(uintptr_t)m.modBaseAddr;if(!exact_game_hash() || WaitForSingleObject(tester_process,0)!=WAIT_TIMEOUT)return 5;
    S67Graph *g=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*g));S67ModsMetadata *out=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*out));
    BOOL okay=g && out && s67dm_discover(g,out);
    printf("{\"kind\":\"EU5DB67ModsMetadataRead\",\"pid\":%lu,\"creation\":%llu,\"complete\":%s,\"buttons\":[",pid,(unsigned long long)creation,okay?"true":"false");
    if(okay)for(unsigned i=0;i<out->buttons;++i){printf("%s{\"address\":\"%llx\",\"callback\":",i?",":"",(unsigned long long)out->button[i]);dmp_callbacks(out->button[i]);putchar('}');}
    printf("],\"bindings\":[");
    if(okay)for(unsigned i=0;i<out->buttons;++i){S67ModsBinding b={0};BOOL bound=s67dm_binding(out,out->button[i],&b);
        unsigned phase=s67dm_binding_phase;S67ModsCatalogMetadata catalog={0};BOOL sampled=bound && s67dm_catalog(out,&b,&catalog);
        printf("%s{\"index\":%u,\"bound\":%s,\"phase\":%u,\"type\":%u,\"frontend\":\"%llx\",\"mods\":\"%llx\",\"window\":\"%llx\",\"window_flags\":%u,\"catalog\":{\"sampled\":%s,\"local_count\":%d,\"playsets\":%d,\"selected_found\":%s,\"applied_found\":%s,\"selected_is_applied\":%s,\"selected_mods\":%d,\"selected_dlcs\":%d,\"field151\":%u,\"field152\":%u},\"action_metadata\":",
            i?",":"",i,bound?"true":"false",phase,b.type,(unsigned long long)b.frontend,(unsigned long long)b.mods,(unsigned long long)b.window,b.window_flags,
            sampled?"true":"false",catalog.local_header.count,catalog.playsets.count,catalog.selected_found?"true":"false",catalog.applied_found?"true":"false",
            sampled && catalog.selected_found && catalog.applied_found && catalog.selected==catalog.applied?"true":"false",catalog.selected_mods.count,catalog.selected_dlcs.count,catalog.field151,catalog.field152);
        if(bound)dmp_action_metadata(out,&b);else printf("null");printf(",\"catalog_items\":");
        if(sampled)dmp_catalog_items(&b,&catalog);else printf("null");putchar('}');}
    printf("],\"nodes\":[");
    if(okay)for(unsigned i=0;i<out->count;++i){S67Node *n=&out->nodes[i];int parent=-1;for(unsigned j=0;j<i;++j)if(out->nodes[j].address==n->parent)parent=(int)j;
        printf("%s{\"id\":%u,\"parent\":%d,\"address\":\"%llx\",\"vt_rva\":\"%llx\",\"flags\":%u,\"children\":%u,\"name\":",i?",":"",i,parent,(unsigned long long)n->address,(unsigned long long)(n->vt-tester_base),n->flags,n->count);dmp_name(n->name);putchar('}');}
    BOOL identity=GetProcessTimes(tester_process,&c,&e,&k,&u) && (((uint64_t)c.dwHighDateTime<<32)|c.dwLowDateTime)==creation &&
        WaitForSingleObject(tester_process,0)==WAIT_TIMEOUT && exact_game_hash();
    printf("],\"identity\":%s,\"reads\":%u,\"bytes\":%u,\"rds_reason\":%u,\"game_calls\":0,\"private_payload_reads\":0,\"text_logged\":false,\"action_ready\":false}\n",identity?"true":"false",tester_reads,tester_bytes,rds_last.reason);
    if(out)HeapFree(GetProcessHeap(),0,out);if(g)HeapFree(GetProcessHeap(),0,g);CloseHandle(tester_process);return okay && identity?0:6;
}
