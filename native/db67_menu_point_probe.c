/* Bounded read-only diagnosis. Native helpers are modelled for a probe only;
 * no game function is called, no event is dispatched, no text is logged.
 * Geometry contract: existing Ghidra022116/073422 plus their instructions.
 * This observation cannot prove the actual native pick or authorize an action. */
#include <stdint.h>
static uintptr_t mp_node;static unsigned mp_stage,mp_transforms;
static uintptr_t mp_back_node;static unsigned mp_back_stage;
#define S67_BACK_OBSERVE(stage,node) (mp_back_stage=(stage),mp_back_node=(node))
#define S67_POINT_OBSERVE(node,stage) (mp_node=(node),mp_stage=(stage))
#define main tester_adapter_unused_main
#include "db67_tester_adapter_probe.c"
#undef main
#include "db67_credits_content.inc"
#include "db67_menu_extras_probe.inc"
#include "db67_menu_extras.inc"

#include "db67_probe_point_geometry.inc"
static BOOL mp_current(void *unused){(void)unused;return GetTickCount()-tester_started<5000u;}
int main(int argc,char **argv){
    if(argc!=3 && argc!=4)return 1;char *end=NULL;unsigned long pid=strtoul(argv[1],&end,10);if(!pid || *end)return 1;
    unsigned operation=argc==4?(unsigned)strtoul(argv[3],&end,10):8u;if((argc==4 && *end) || (operation!=8u && operation!=16u))return 1;
    unsigned long long creation=strtoull(argv[2],&end,10);if(!creation || *end)return 1;
    tester_started=GetTickCount();tester_process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
    if(!tester_process)return 2;
    FILETIME c,e,k,u;if(!GetProcessTimes(tester_process,&c,&e,&k,&u) || (((uint64_t)c.dwHighDateTime<<32)|c.dwLowDateTime)!=creation)return 3;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);MODULEENTRY32W m={.dwSize=sizeof(m)};
    if(snap==INVALID_HANDLE_VALUE || !Module32FirstW(snap,&m) || _wcsicmp(m.szModule,L"eu5.exe") || m.modBaseSize!=DB67_SIZE_OF_IMAGE)return 4;
    CloseHandle(snap);tester_base=(uintptr_t)m.modBaseAddr;if(!exact_game_hash())return 5;
    S67Snapshot s={0};S67Target t={0};DWORD begin=GetTickCount();BOOL found=s67_discover(&s);DWORD discover_ms=GetTickCount()-begin;
    begin=GetTickCount();BOOL bound=found && s67_prepare_target(&s,operation,&t);DWORD prepare_ms=GetTickCount()-begin;
    S67CreditsDocument document={0};BOOL document_loaded=found && operation==16 && s67c_load(&s,&document);
    BOOL document_current=document_loaded && s67c_current(&s.menu,&document);
    unsigned back_phase=mp_back_stage;uintptr_t back_node=mp_back_node;BOOL back_bound=FALSE,contexts=FALSE,model=FALSE;S67Target back={.entry_id=16};
    if(found && operation==16){RdsScope *scope=rds_begin();back_bound=scope && s67r_back(&s.surface,&back);if(scope)back_bound=rds_finish(scope,back_bound);
        scope=rds_begin();contexts=scope && back_bound && s67r_contexts(&s.menu,&back);if(scope)contexts=rds_finish(scope,contexts);
        scope=rds_begin();model=scope && back_bound && s67r_model(&back);if(scope)model=rds_finish(scope,model);}
    printf("{\"kind\":\"EU5DB67MenuPointRead\",\"pid\":%lu,\"creation\":%llu,\"operation\":%u,\"discovered\":%s,\"bound\":%s,\"discover_ms\":%lu,\"prepare_ms\":%lu,\"back\":{\"phase\":%u,\"node\":\"%llx\",\"binding\":%s,\"contexts\":%s,\"model\":%s,\"chain\":[",pid,creation,operation,found?"true":"false",bound?"true":"false",(unsigned long)discover_ms,(unsigned long)prepare_ms,back_phase,(unsigned long long)back_node,back_bound?"true":"false",contexts?"true":"false",model?"true":"false");
    Link diagnostic[32];unsigned diagnostic_depth=0;
    if(back_node && s67r_chain(back_node,s.surface.view.context,s.surface.view.root,FALSE,diagnostic,&diagnostic_depth))for(unsigned i=0;i<diagnostic_depth;++i){
        uint32_t flags=0;float alpha[2]={0};read_exact(diagnostic[i].address+0xD8,&flags,4);read_exact(diagnostic[i].address+0x110,alpha,8);
        printf("%s{\"vt_rva\":\"%llx\",\"flags\":%u,\"alpha\":[%g,%g]}",i?",":"",(unsigned long long)(diagnostic[i].vtable-tester_base),flags,alpha[0],alpha[1]);}
    printf("]},\"context_roles\":[");
    for(unsigned r=0;found && r<2;++r){uintptr_t root=s.menu.found.tool_dialogs[r].parent,ctx=0;read_exact(root+0xE0,&ctx,8);printf("%s[",r?",":"");
        unsigned offsets[5]={0x118,0x120,0x130,0x148,0x150};for(unsigned i=0;i<5;++i){uintptr_t p=0;read_exact(ctx+offsets[i],&p,8);unsigned role=p?999u:0u;
            if(p && p==back.button)role=16;if(p && p==back.inner)role=17;
            for(unsigned id=1;p && id<10;++id)if(p==s.menu.found.button[id].address)role=id;
            printf("%s%u",i?",":"",role);}printf("]");}
    printf("],\"document\":{\"loaded\":%s,\"current\":%s,\"nodes\":%u,\"lines\":%u,\"bytes\":%u},\"context_counts\":[",document_loaded?"true":"false",document_current?"true":"false",document.layout.count,document.lines.count,document.bytes);
    for(unsigned r=0;found && r<2;++r){uintptr_t root=s.menu.found.tool_dialogs[r].parent,ctx=0;read_exact(root+0xE0,&ctx,8);printf("%s[",r?",":"");
        const unsigned offsets[5]={0x2CC,0x2FC,0x314,0x2E4,0x1CC};for(unsigned i=0;i<5;++i){uint32_t n=0;uintptr_t array=0,p=0;unsigned role=0;
            read_exact(ctx+offsets[i],&n,4);if(n==1 && read_exact(ctx+offsets[i]-12u,&array,8) && array && read_exact(array,&p,8)){
                role=p==s.surface.view.address?1u:p==s.surface.document.address?2u:999u;}
            unsigned second_role=0;uintptr_t first_vt=0,first_parent=0,first_owner=0,special=0;uint32_t first_flags=0;float first_alpha[2]={0};unsigned char direct=0;
            if(n==1 && i==4 && array){uintptr_t second=0;read_exact(array+8,&second,8);
                if(p==s.menu.panel)role=6;if(second==s.menu.panel)second_role=6;
                for(unsigned k=0;k<back.depth;++k){if(p==back.chain[k].address)role=10u+k;if(second==back.chain[k].address)second_role=10u+k;}
                if(p==back.inner)role=19;if(second==back.inner)second_role=19;
                for(unsigned k=1;k<10;++k){if(p==s.menu.found.button[k].address)role=30u+k;if(second==s.menu.found.button[k].address)second_role=30u+k;}
                for(unsigned j=0;document_loaded && j<document.layout.count;++j){
                    if(p==document.layout.nodes[j].address)role=p==document.layout.scroll?3u:p==document.layout.text?4u:5u;
                    if(second==document.layout.nodes[j].address)second_role=second==document.layout.scroll?3u:second==document.layout.text?4u:5u;}}
            if(n==1 && i==4 && s67r_pointer(p)){read_exact(p,&first_vt,8);read_exact(array+16,&direct,1);
                if(first_vt==tester_base+DB67_VT_UBER_WIDGET_RVA){read_exact(p+0xF0,&first_parent,8);read_exact(p+0xE0,&first_owner,8);
                    read_exact(p+0xD8,&first_flags,4);read_exact(p+0x110,first_alpha,8);read_exact(ctx+0xE0,&special,8);}}
            printf("%s[%u,%u,%u,\"%llx\",%u,%u,%u,%u,%g,%g]",i?",":"",n,role,second_role,(unsigned long long)(first_vt>=tester_base && first_vt<tester_base+DB67_SIZE_OF_IMAGE?first_vt-tester_base:0),
                direct,first_parent && first_parent==special,first_owner && first_owner==ctx,first_flags,first_alpha[0],first_alpha[1]);}printf("]");}
    printf("],\"surfaces\":[");
    float screen[2]={0},size[2]={0},scale[2]={0},point[2]={0};BOOL geometry=FALSE;
    if(bound){RdsScope *scope=rds_begin();
        geometry=scope && mp_screen(&s.menu,t.button,screen) && read_exact(t.button+0x130,size,8) && read_exact(t.button+0x118,scale,8);
        if(scope)geometry=rds_finish(scope,geometry);
        point[0]=screen[0]+size[0]*scale[0]*scale[1]*0.5f;point[1]=screen[1]+size[1]*scale[0]*scale[1]*0.5f;
    }
    S67PointOps ops={NULL,mp_current,mp_transform};
    for(unsigned i=0;bound && geometry && i<3;++i){
        uintptr_t root=0,context=0;BOOL linked=FALSE;
        RdsScope *scope=rds_begin();
        if(scope){linked=i<2?s67r_tooltip_root(&s.menu,i,&root,&context):TRUE;if(i==2){root=t.root;linked=read_exact(root+0xE0,&context,8) && context==t.context;}
            linked=rds_finish(scope,linked);}
        float origin[2]={0},local[2]={0},sc=0;mp_node=0;mp_stage=0;mp_transforms=0;
        scope=rds_begin();BOOL transformed=scope && linked && mp_origin(root,origin,&sc);
        if(scope)transformed=rds_finish(scope,transformed);
        if(transformed){local[0]=(point[0]-origin[0])/sc;local[1]=(point[1]-origin[1])/sc;}
        BOOL proof=transformed && s67_pick_point_tree(root,context,local,&ops);
        unsigned reason=rds_last.reason,ranges=rds_last.ranges;
        uintptr_t vt=0;uint32_t flags=0,count=0;float position[2]={0},node_size[2]={0};unsigned char modes[2]={0};
        if(mp_node){read_exact(mp_node,&vt,8);read_exact(mp_node+0xD8,&flags,4);read_exact(mp_node+0x104,&count,4);
            read_exact(mp_node+0x120,position,8);read_exact(mp_node+0x130,node_size,8);read_exact(mp_node+0x151,modes,2);}
        printf("%s{\"id\":%u,\"linked\":%s,\"transform\":%s,\"proof\":%s,\"phase\":%u,\"node\":\"%llx\",\"vt_rva\":\"%llx\",\"flags\":%u,\"children\":%u,\"position\":[%g,%g],\"size\":[%g,%g],\"modes\":[%u,%u],\"rds_reason\":%u,\"rds_ranges\":%u,\"transforms\":%u,\"plain_phase\":%u}",
            i?",":"",i,linked?"true":"false",transformed?"true":"false",proof?"true":"false",mp_stage,(unsigned long long)mp_node,(unsigned long long)(vt>=tester_base?vt-tester_base:0),flags,count,position[0],position[1],node_size[0],node_size[1],modes[0],modes[1],reason,ranges,mp_transforms,s67pp_plain_phase);
    }
    BOOL identity=GetProcessTimes(tester_process,&c,&e,&k,&u) && (((uint64_t)c.dwHighDateTime<<32)|c.dwLowDateTime)==creation &&
        WaitForSingleObject(tester_process,0)==WAIT_TIMEOUT && exact_game_hash();
    printf("]");if(operation==8 && found)mp_menu_metadata(&s.menu);
    if(operation==8 && found){S67MenuExtras extras={0};S67MenuValues values={0};S67MenuAccountGui account={0};
        BOOL extras_bound=s67m_discover(&s,&extras),account_bound=FALSE;
        RdsScope *scope=rds_begin();if(scope)account_bound=rds_finish(scope,extras_bound && s67m_account_gui(&extras,&account));
        /* Privacy boundary: this probe never reads account status/captions. */
        extras.account=0;BOOL public_read=extras_bound && s67m_read(&s,&extras,&values);
        printf(",\"extras\":{\"binding\":%s,\"account_gui_binding\":%s,\"account_gui_variant\":%u,\"account_payload_reads\":0,\"public_read\":%s,\"continue\":%s,\"continue_enabled\":%s,\"mods\":%s,\"mods_sources\":%u,\"version_checksum\":%s}",
            extras_bound?"true":"false",account_bound?"true":"false",account.state,public_read?"true":"false",values.continue_valid?"true":"false",values.continue_enabled?"true":"false",values.mods_valid?"true":"false",extras.mods_count,values.info_valid?"true":"false");
        SecureZeroMemory(&values,sizeof(values));}
    identity=identity && GetProcessTimes(tester_process,&c,&e,&k,&u) && (((uint64_t)c.dwHighDateTime<<32)|c.dwLowDateTime)==creation &&
        WaitForSingleObject(tester_process,0)==WAIT_TIMEOUT && exact_game_hash();
    printf(",\"geometry\":%s,\"screen_origin\":[%g,%g],\"probe_point\":[%g,%g],\"identity\":%s,\"reads\":%u,\"bytes\":%u,\"game_calls\":0,\"private_payload_reads\":0,\"text_logged\":false,\"native_hit_proven\":false}\n",geometry?"true":"false",screen[0],screen[1],point[0],point[1],identity?"true":"false",tester_reads,tester_bytes);
    s67c_clear(&document);CloseHandle(tester_process);return identity && bound && geometry?0:6;
}
