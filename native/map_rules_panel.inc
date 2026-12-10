#ifndef EU5ACCESS_MAP_RULES_PANEL
#define EU5ACCESS_MAP_RULES_PANEL
/* Read-only public header and the exact supplied controller's preset model.
 * game_rules.gui plus Ghidra/instructions,20261015: vector+80 stride8,
 * selected index+C0, GetName follows the preset pointer to CUTF8String+8.
 * No editor, dropdown selection, reset/save/delete, getter or setter call.
 * Preset names are private speech buffers, never diagnostic payloads. */
#define MRC_PRESET_LIMIT 128u
#define MRC_PANEL_LIMIT (6u+MRC_PRESET_LIMIT)
#define MRC_PANEL_NODE_LIMIT 128u
enum {MRC_IRONMAN,MRC_ACHIEVEMENTS,MRC_SELECTED_PRESET,MRC_RESET,MRC_SAVE,MRC_DELETE,MRC_PRESET};
typedef struct MrcPanelItem {unsigned kind,index;WCHAR name[256],value[256];} MrcPanelItem;
typedef struct MrcPanel {
    uintptr_t controller,context,preset[MRC_PRESET_LIMIT];
    LoadGameVector presets;
    int32_t selected;
    MgrNode node[MRC_PANEL_NODE_LIMIT];unsigned node_count;
    MrcPanelItem item[MRC_PANEL_LIMIT];unsigned count;
    BOOL loaded;
} MrcPanel;
static unsigned mrc_panel_stage;
static BOOL mrc_panel_child(MrcPanel *p,const MgrNode *parent,unsigned slot,unsigned vt,unsigned count,BOOL active,MgrNode *out) {
    if(!mrc_child(parent,slot,vt,count,active,out))return FALSE;
    for(unsigned i=0;i<p->node_count;++i)if(p->node[i].widget==out->widget)
        return !memcmp(&p->node[i],out,sizeof(*out));
    if(p->node_count==MRC_PANEL_NODE_LIMIT)return FALSE;p->node[p->node_count++]=*out;return TRUE;
}
static BOOL mrc_panel_add(MrcPanel *p,unsigned kind,uintptr_t label,uintptr_t value) {
    if(p->count==MRC_PANEL_LIMIT)return FALSE;MrcPanelItem *item=&p->item[p->count];item->kind=kind;
    if(label && !mrc_text(label,item->name,256u))return FALSE;
    if(value && !mrc_text(value,item->value,256u))return FALSE;
    if(!label)wcscpy(item->name,L"Wybrany zestaw zasad");
    ++p->count;return TRUE;
}
static BOOL mrc_preset_name(uintptr_t preset,WCHAR out[256]) {
    char bytes[1025]={0},repeat[1025]={0};unsigned length=0;out[0]=0;
    BOOL okay=ld_pointer(preset) && pdx_read_utf8(preset+8u,bytes,repeat,1024u,&length) && length &&
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,(int)length+1,out,256)>1;
    if(okay)for(unsigned i=0;out[i];++i)if(out[i]<L' ' || (out[i]>=0x7Fu && out[i]<=0x9Fu)){okay=FALSE;break;}
    if(!okay)out[0]=0;SecureZeroMemory(bytes,sizeof(bytes));SecureZeroMemory(repeat,sizeof(repeat));return okay;
}
static BOOL mrc_panel_sample(const MrcRoot *root,MrcPanel *out) {
    MgrNode header={0},holder[3]={{0}},row[3]={{0}},group={0},inner={0},texts={0},name={0},value={0};
    MgrNode dropdown={0},selected={0},button={0};
    mrc_panel_stage=1u;if(!root || !root->loaded || !out)return FALSE;ZeroMemory(out,sizeof(*out));
    out->controller=root->view.controller;out->context=root->view.context;
    if(!mrc_panel_child(out,&root->body[3],0u,0x630FE00u,3u,TRUE,&header))return FALSE;
    for(unsigned i=0;i<3u;++i) {
        if(!mrc_panel_child(out,&header,i,0x6315CE8u,1u,i==0u,&holder[i]))return FALSE;
        unsigned hidden=holder[i].flags&0x18u;if(hidden && hidden!=0x18u)return FALSE;
        if(!hidden && !mrc_panel_child(out,&holder[i],0u,TESTER_ROW_VTABLE_RVA,2u,TRUE,&row[i]))return FALSE;
    }
    mrc_panel_stage=2u;
    if(!mrc_panel_child(out,&row[0],0u,0x6315CE8u,1u,TRUE,&group) ||
       !mrc_panel_child(out,&group,0u,TESTER_ROW_VTABLE_RVA,3u,TRUE,&inner) ||
       !mrc_panel_child(out,&inner,2u,0x630FE00u,3u,TRUE,&texts) ||
       !mrc_panel_child(out,&texts,0u,TEXT_VTABLE_RVA,0u,TRUE,&name) ||
       !mrc_panel_child(out,&texts,1u,TEXT_VTABLE_RVA,0u,TRUE,&value) ||
       !mrc_panel_add(out,MRC_IRONMAN,name.widget,value.widget))return FALSE;
    mrc_panel_stage=3u;
    if(!mrc_panel_child(out,&row[0],1u,0x6315CE8u,1u,TRUE,&group) ||
       !mrc_panel_child(out,&group,0u,TESTER_ROW_VTABLE_RVA,3u,TRUE,&inner) ||
       !mrc_panel_child(out,&inner,0u,0x630FE00u,2u,TRUE,&texts) ||
       !mrc_panel_child(out,&texts,0u,TEXT_VTABLE_RVA,0u,TRUE,&name) ||
       !mrc_panel_child(out,&texts,1u,TEXT_VTABLE_RVA,0u,TRUE,&value) ||
       !mrc_panel_add(out,MRC_ACHIEVEMENTS,name.widget,value.widget))return FALSE;
    if(row[1].widget) {
        mrc_panel_stage=4u;
        mrc_panel_stage=41u;if(!mrc_panel_child(out,&row[1],0u,0x656ECF8u,2u,TRUE,&dropdown))return FALSE;
        mrc_panel_stage=42u;if(!mrc_panel_child(out,&dropdown,1u,0x6315CE8u,2u,TRUE,&group))return FALSE;
        mrc_panel_stage=43u;if(!mrc_panel_child(out,&group,1u,TESTER_ROW_VTABLE_RVA,2u,TRUE,&inner))return FALSE;
        mrc_panel_stage=44u;if(!mrc_panel_child(out,&inner,0u,TESTER_ROW_VTABLE_RVA,2u,TRUE,&selected))return FALSE;
        mrc_panel_stage=45u;if(!mrc_panel_child(out,&selected,1u,TEXT_VTABLE_RVA,0u,TRUE,&value))return FALSE;
        mrc_panel_stage=46u;if(!mrc_panel_add(out,MRC_SELECTED_PRESET,0,value.widget))return FALSE;
        mrc_panel_stage=5u;
        if(!ld_vector(out->controller+0x80u,MRC_PRESET_LIMIT,8u,&out->presets) ||
           !read_exact(out->controller+0xC0u,&out->selected,4) || out->selected< -1 ||
           (out->selected>=0 && out->selected>=out->presets.count) ||
           (out->presets.count && !read_exact(out->presets.array,out->preset,(SIZE_T)out->presets.count*8u)))return FALSE;
        for(unsigned i=0;i<(unsigned)out->presets.count;++i) {
            for(unsigned j=0;j<i;++j)if(out->preset[i]==out->preset[j])return FALSE;
            MrcPanelItem *item=&out->item[out->count];item->kind=MRC_PRESET;item->index=i;
            if(!mrc_preset_name(out->preset[i],item->name))return FALSE;
            if(out->selected==(int32_t)i && wcscmp(item->name,out->item[2].value))return FALSE;
            wcscpy(item->value,out->selected==(int32_t)i?L"Wybrany":L"Niewybrany");++out->count;
        }
        mrc_panel_stage=6u;
        if(!mrc_panel_child(out,&row[1],1u,BUTTON_VTABLE_RVA,2u,TRUE,&button) ||
           !mrc_panel_child(out,&button,0u,TEXT_VTABLE_RVA,0u,TRUE,&name) ||
           !mrc_panel_add(out,MRC_RESET,name.widget,0))return FALSE;
    }
    if(row[2].widget)for(unsigned i=0;i<2u;++i) {
        mrc_panel_stage=7u+i;
        if(!mrc_panel_child(out,&row[2],i,BUTTON_VTABLE_RVA,2u,TRUE,&button) ||
           !mrc_panel_child(out,&button,1u,TEXT_VTABLE_RVA,0u,TRUE,&name) ||
           !mrc_panel_add(out,i?MRC_DELETE:MRC_SAVE,name.widget,0))return FALSE;
    }
    out->loaded=TRUE;mrc_panel_stage=0;return TRUE;
}
static BOOL mrc_panel_snapshot(const MrcRoot *root,MrcPanel *out) {
    if(!out)return FALSE;ZeroMemory(out,sizeof(*out));
    MrcPanel *sample=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,2u*sizeof(*sample));if(!sample)return FALSE;
    BOOL okay=mrc_panel_sample(root,&sample[0]) && mrc_panel_sample(root,&sample[1]) &&
        !memcmp(&sample[0],&sample[1],sizeof(*sample));
    if(okay)*out=sample[1];SecureZeroMemory(sample,2u*sizeof(*sample));HeapFree(GetProcessHeap(),0,sample);return okay;
}
static BOOL mrc_panel_identity(const MrcPanel *a,const MrcPanel *b) {
    if(!a || !b || !a->loaded || !b->loaded || a->controller!=b->controller || a->context!=b->context ||
       a->count!=b->count || a->node_count!=b->node_count || memcmp(a->node,b->node,sizeof(a->node)) ||
       memcmp(&a->presets,&b->presets,sizeof(a->presets)) || memcmp(a->preset,b->preset,sizeof(a->preset)))return FALSE;
    for(unsigned i=0;i<a->count;++i)if(a->item[i].kind!=b->item[i].kind || a->item[i].index!=b->item[i].index)return FALSE;
    return TRUE;
}
#endif
