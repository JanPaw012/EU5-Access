#include "frontend_adaptive_profile.h"

/* Numeric roles name existing reader contracts. They are never used as
 * addresses while running the adaptive reader. */
static const FaType r52_adaptive_roles[]={
    { .name=".?AVCPdxGuiWidget@@", .role=DB67_VT_WIDGET_RVA },
    { .name=".?AVCPdxGuiWindow@@", .role=DB67_VT_WINDOW_RVA },
    { .name=".?AVCPdxGuiUberButton@@", .role=DB67_VT_BUTTON_RVA },
    { .name=".?AVCPdxGuiUberTextbox@@", .role=DB67_VT_TEXT_RVA },
    { .name=".?AV?$CPdxGuiUberWidget@VCPdxGuiWidget@@@@", .role=DB67_VT_UBER_WIDGET_RVA },
    { .name=".?AVCPdxGuiUberHBoxLayout@@", .role=DB67_VT_HBOX_RVA },
    { .name=".?AVCPdxGuiUberVBoxLayout@@", .role=DB67_VT_VBOX_RVA },
    { .name=".?AVCPdxGuiUberScrollArea@@", .role=DB67_VT_SCROLL_RVA },
    { .name=".?AVCPdxGuiUberIcon@@", .role=S67_PUBLIC_ICON_RVA },
    { .name=".?AVCPdxGuiScrollBar@@", .role=S67_CREDITS_SCROLLBAR_RVA },
    { .name=".?AVCPdxGuiFlowContainer@@", .role=S67_PICK_FLOW_RVA },
    { .name=".?AVCPdxGuiDynamicGridBox@@", .role=0xCBB4418u },
    { .name=".?AVCPdxGuiCheckButton@@", .role=0xCB9EA98u },
    { .name=".?AVCPdxGuiContainer@@", .role=0xCBB13B8u },
    { .name=".?AVCPdxGuiDropdown@@", .role=0xCBB4148u },
};

static FaProfile r52_adaptive;

static unsigned r52_reader_rva(unsigned role) {
    if(!r52_adaptive.type_count)return role;
    for(unsigned i=0;i<r52_adaptive.type_count;++i)
        if(r52_adaptive.types[i].role==role && r52_adaptive.types[i].table)return r52_adaptive.types[i].table;
    /* No actual module address can match this marker. */
    return UINT32_MAX;
}

static unsigned r52_reader_type(unsigned rva) {
    if(!r52_adaptive.type_count)return rva;
    for(unsigned i=0;i<r52_adaptive.type_count;++i)
        if(r52_adaptive.types[i].table==rva)return r52_adaptive.types[i].role;
    return 0;
}

static BOOL r52_adaptive_profile(const unsigned char *view,BOOL preferred_base,FaProfile *out) {
    if(!fa_profile(view,preferred_base,r52_adaptive_roles,sizeof(r52_adaptive_roles)/sizeof(*r52_adaptive_roles),out))return FALSE;
    for(unsigned i=0;i<8u;++i)
        if(!out->types[i].table){ZeroMemory(out,sizeof(*out));return FALSE;}
    return TRUE;
}

#define S67_READ_RVA(ROLE) r52_reader_rva(ROLE)
#define S67_READ_TYPE(RVA) r52_reader_type(RVA)
#define S67_READ_ROOT_RVA (r52_adaptive.type_count?r52_adaptive.root_table:DB67_ROOT_TABLE_RVA)
#define S67_READ_IMAGE_SIZE (r52_adaptive.type_count?r52_adaptive.image_size:DB67_SIZE_OF_IMAGE)
#define S67_READ_ADAPTIVE (r52_adaptive.type_count!=0)
