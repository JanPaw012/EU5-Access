#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#define TEXT_VTABLE_RVA 0x630BC60u
/* Only exact module IDs/globals are substituted in their scoped fixtures.
 * Every source, cache, model, owner, request and event read is own-process RPM. */
static BOOL root_test_ids;
static BOOL root_filter_test_slot;
static uintptr_t root_filter_test_function;
static BOOL captured_test_globals;
static BOOL geometry_test_slots;
static uintptr_t geometry_test_text_event;
static uintptr_t geometry_test_mutate_direction;
static unsigned geometry_test_query_reads;
static uint32_t captured_test_guard=1u,captured_test_primary=UINT32_MAX;
static uintptr_t captured_test_virtual260,captured_test_virtual278;
static unsigned captured_test_guard_reads;
static uintptr_t captured_test_mutate_at,captured_test_mutate_value;
static BOOL tnpnf_module_read(uintptr_t,void *,SIZE_T);
static BOOL read_exact(uintptr_t a,void *out,SIZE_T n) {
    if(tnpnf_module_read(a,out,n))return TRUE;
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    if(root_test_ids && n==4u && (a==base+0x8415C18u || a==base+0x8415A24u)){
        uint32_t id=a==base+0x8415C18u?208u:205u;memcpy(out,&id,4);return TRUE;
    }
    if(root_filter_test_slot && n==8u && a==base+0x6563ED0u+8u){
        memcpy(out,&root_filter_test_function,8);return TRUE;
    }
    if(geometry_test_slots && n==8u){
        static const struct {uint32_t vt,slot,function;} slots[]={
            {TEXT_VTABLE_RVA,0x68u,0x30DEE30u},{TEXT_VTABLE_RVA,0xE8u,0x3239760u},
            {TEXT_VTABLE_RVA,0x70u,0x30E1E90u},{TEXT_VTABLE_RVA,0x78u,0xE0DA10u},
            {TEXT_VTABLE_RVA,0xC8u,0xAE3000u},
            {0x630F7E0u,8u,0x3286BF0u},{0x630F7E0u,0x30u,0x31BF6B0u},
            {0x630F7E0u,0x40u,0x31BF790u},{0x630F7E0u,0x248u,0x31BE5B0u},
            {0x630FE00u,8u,0x3286BF0u},{0x630FE00u,0x30u,0x31BF6B0u},
            {0x630FE00u,0x40u,0x31BF790u},{0x630FE00u,0x248u,0x31BE5B0u},
            {0x6315CE8u,0x40u,0x30DE0E0u}
        };
        for(unsigned i=0;i<sizeof(slots)/sizeof(slots[0]);++i)if(a==base+slots[i].vt+slots[i].slot){
            if(slots[i].vt==0x630F7E0u && slots[i].slot==0x30u &&
               ++geometry_test_query_reads==2u && geometry_test_mutate_direction){
                uint32_t direction=5u;
                memcpy((void *)geometry_test_mutate_direction,&direction,4);geometry_test_mutate_direction=0;
            }
            uintptr_t value=slots[i].vt==TEXT_VTABLE_RVA && slots[i].slot==0xE8u?
                geometry_test_text_event:base+slots[i].function;
            memcpy(out,&value,8);return TRUE;
        }
    }
    if(captured_test_globals && n==4u && (a==base+0x8350D08u || a==base+0x83521A4u)){
        if(a==base+0x8350D08u && ++captured_test_guard_reads==2u && captured_test_mutate_at){
            memcpy((void *)captured_test_mutate_at,&captured_test_mutate_value,8);
            captured_test_mutate_at=0;
        }
        uint32_t value=a==base+0x8350D08u?captured_test_guard:captured_test_primary;
        memcpy(out,&value,4);return TRUE;
    }
    if(captured_test_globals && n==8u &&
       (a==base+TEXT_VTABLE_RVA+0x260u || a==base+TEXT_VTABLE_RVA+0x278u)){
        uintptr_t value=a==base+TEXT_VTABLE_RVA+0x260u?captured_test_virtual260:captured_test_virtual278;
        memcpy(out,&value,8);return TRUE;
    }
    SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),(void *)a,out,n,&got) && got==n;
}
#include "../native/tooltip_engine.inc"
typedef struct Fixture {unsigned char source[0x300],context[0x500],root[0x300],text[0x300];
    unsigned char definition[0x60],supply[0x108],expression[0x1D8];uintptr_t bool_type;
    unsigned char properties[0x60],typed_entry[2][16];TteVector typed_vector;
    TteInfoSnapshot info;unsigned char info_model[128],manager_callback[0x50];
    unsigned char extra_properties[0x60],extra_ref[0x90],extra_widget_functor[16],extra_text_functor[16];
    unsigned char literal_expression[2][0x1D8];
    unsigned char refresh_expression[4][0x1D8];
    unsigned char property_expression[4][2][0x1D8],property_callback[0x28],property_vector[0x18];
    unsigned char property_inner[0x210],texture[2][0xB8];uintptr_t property_inner_array[2];
    unsigned char listener_callback[0x28],listener_receiver[2][0x288];
    unsigned char root_models[4][64],root_game_record[0x38],foreign_game_record[0x38],foreign_definition[0x60];
    unsigned char root_event_vtable[0x100],root_event_listener[0x48],native_candidate[32];
    unsigned char root_filter_helper[0x18],root_filter_list[0x18],root_filter_vtable[0x10];
    unsigned char captured_request[0xD0],captured_request_clone[0xD0],captured_main[0x60],captured_models[8];
    unsigned char captured_supply[0x108],captured_self[2][64];
    uintptr_t root_owner_row[1];
    uintptr_t child[1];unsigned mode,reads;BOOL bound,fresh,hwnd;} Fixture;
static void ptr(void *p,unsigned o,uintptr_t v){memcpy((char *)p+o,&v,8);}
static void u32(void *p,unsigned o,uint32_t v){memcpy((char *)p+o,&v,4);}
static BOOL hwnd(void *p){return ((Fixture *)p)->hwnd;}
static BOOL verified(void *p){return ((Fixture *)p)->hwnd;}
static BOOL current(void *p,const TteSource *s){Fixture *f=p;return f->fresh && s->source==(uintptr_t)f->source;}
static BOOL bound(void *p,const TteSource *s,uintptr_t prefab){Fixture *f=p;(void)s;return f->bound && prefab==(uintptr_t)f->root;}
/* Change only own fixture storage after the first successful provider proof.
 * The production storage recheck must refuse before any factory boundary. */
static BOOL root_bound_storage_changed(void *p,const TteSource *s,uintptr_t prefab){
    Fixture *f=p;BOOL result=bound(p,s,prefab);
    if(result)ptr(f->supply,0xF8,(uintptr_t)f->foreign_game_record);
    return result;
}
static TtePublicState visible(void *p,const TteSource *s,uintptr_t prefab,const TteNode *n){
    Fixture *f=p;(void)s;(void)prefab;
    if(n->widget==(uintptr_t)f->root)return TTE_PUBLIC_CONTAINER;
    if(n->widget==(uintptr_t)f->text)return f->mode==2?TTE_PUBLIC_UNCONFIRMED:TTE_PUBLIC_TEXT;
    return TTE_PUBLIC_UNCONFIRMED;
}
static BOOL text(void *p,uintptr_t widget,WCHAR *out,unsigned cap){
    Fixture *f=p;(void)widget;++f->reads;
    const WCHAR *v=f->mode==1 && f->reads>1?L"Zmiana":L"Nagłówek\n#TOOLTIP:GAME_CONCEPT,test Treść#!";
    if(wcslen(v)>=cap)return FALSE;wcscpy(out,v);return TRUE;
}
static void setup(Fixture *f){
    memset(f,0,sizeof(*f));f->fresh=f->bound=f->hwnd=TRUE;
    uintptr_t c=(uintptr_t)f->context,r=(uintptr_t)f->root,t=(uintptr_t)f->text;
    ptr(f->root,0,(uintptr_t)GetModuleHandleW(NULL)+0x6315CE8u);ptr(f->root,0xE0,c);
    ptr(f->root,0xF8,(uintptr_t)f->child);u32(f->root,0x100,1);u32(f->root,0x104,1);
    f->child[0]=t;ptr(f->text,0,(uintptr_t)GetModuleHandleW(NULL)+TEXT_VTABLE_RVA);
    ptr(f->text,0xE0,c);ptr(f->text,0xF0,r);
    ptr(f->source,0x1D8,(uintptr_t)f->definition);ptr(f->definition,0x58,r);
    ptr(f->root,0xE8,(uintptr_t)f->supply);ptr(f->supply,0xF8,(uintptr_t)f->source);
}
/* Own synthetic storage represents the measured common geometry callback.
 * Pin values are compared as metadata; no native function is invoked here. */
static void setup_extra(Fixture *f){
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    ptr(f->source,0x1B0,(uintptr_t)f->extra_properties);
    u32(f->source,0x1B8,1);u32(f->source,0x1BC,1);
    f->extra_properties[4]=1;
    ptr(f->extra_properties,8,base+0x75ED6E8u);
    ptr(f->extra_properties,0x20,(uintptr_t)f->extra_ref);
    ptr(f->extra_ref,0,base+0x6324378u);
    ptr(f->extra_ref,0x48,(uintptr_t)f->extra_widget_functor);
    ptr(f->extra_ref,0x88,(uintptr_t)f->extra_text_functor);
    ptr(f->extra_widget_functor,0,base+0x6325F58u);
    ptr(f->extra_widget_functor,8,base+0xE8E780u);
    ptr(f->extra_text_functor,0,base+0x6327CF8u);
    ptr(f->extra_text_functor,8,base+0xE8E850u);
}
static void setup_literal(Fixture *f,unsigned list){
    setup(f);
    memcpy(f->text+0x198,"TooltipText",11);f->text[0x1A7]=11;
    ptr(f->text,0xE8,(uintptr_t)f->supply);
    ptr(f->supply,list*0x18,(uintptr_t)f->literal_expression);
    u32(f->supply,list*0x18+8,2);u32(f->supply,list*0x18+0xC,1);
    u32(f->literal_expression[0],0x20,0x917);
    ptr(f->literal_expression[0],0x188,(uintptr_t)f->extra_ref);
}
/* Stub only the native boundary. Production guards, heap scratch lifetime,
 * batch restoration and cleanup remain the implementation under test. */
typedef struct RefreshFixture {
    Fixture *fixture;void *scratch[3];unsigned event[24],events,errors;
    unsigned dispatches,flushes,clears,cancel_after,raise_after,mutate_after;
    unsigned cancel_preflight_after,preflight_cancellations;
    uintptr_t listener,target;unsigned listener_kind,target_depth;
    BOOL permit,cancel_in_preflight,geometry_preflight;
} RefreshFixture;
static RefreshFixture refresh;
static uintptr_t refresh_target(void){
    return refresh.target?refresh.target:(uintptr_t)refresh.fixture->root;
}
static void refresh_event(unsigned event){
    if(refresh.events<24u)refresh.event[refresh.events++]=event;else ++refresh.errors;
}
static void refresh_init(void *buffer,unsigned kind){
    if(kind>2u || !buffer || ((uintptr_t)buffer&15u)){++refresh.errors;return;}
    refresh.scratch[kind]=buffer;*(unsigned char *)buffer=(unsigned char)(0xA0u+kind);
    refresh_event(1u+kind);
}
static void refresh_clear(void *buffer,unsigned kind){
    if(kind>2u || buffer!=refresh.scratch[kind] ||
       *(unsigned char *)buffer!=(unsigned char)(0xA0u+kind) ||
       refresh.fixture->supply[0x100]!=0u)++refresh.errors;
    ++refresh.clears;refresh_event(6u+kind);
}
static uint64_t refresh_dispatch(uintptr_t supply,uintptr_t widget,const TteVector *list,
                                 void *dep,void *ctx,void *any){
    Fixture *f=refresh.fixture;unsigned index=refresh.dispatches++;
    TteVector expected={0};
    if(index<4u)memcpy(&expected,f->supply+index*0x18,sizeof(expected));
    if(index>=4u || supply!=(uintptr_t)f->supply || widget!=refresh_target() ||
       !list || memcmp(list,&expected,sizeof(expected)) || f->supply[0x100]!=1u ||
       dep!=refresh.scratch[TTE_SCRATCH_DEP] || ctx!=refresh.scratch[TTE_SCRATCH_CTX] ||
       any!=refresh.scratch[TTE_SCRATCH_ANY])++refresh.errors;
    refresh_event(10u+index);
    if(refresh.cancel_after==refresh.dispatches)f->fresh=FALSE;
    if(refresh.mutate_after==refresh.dispatches)u32(f->supply,0x50,2); /* Fourth header stays valid, identity changes. */
    if(refresh.raise_after==refresh.dispatches)RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,NULL);
    return 1;
}
static unsigned char refresh_flush(uintptr_t widget){
    if(widget!=refresh_target() || refresh.fixture->supply[0x100]!=1u)
        ++refresh.errors;
    ++refresh.flushes;refresh_event(14);
    if(refresh.cancel_after==5u)refresh.fixture->fresh=FALSE;
    return 1;
}
static BOOL refresh_preflight(const TteSource *source,uintptr_t prefab,uintptr_t widget,unsigned depth){
    if(source->source!=(uintptr_t)refresh.fixture->source || prefab!=(uintptr_t)refresh.fixture->root ||
       widget!=refresh_target() || depth!=refresh.target_depth)++refresh.errors;
    BOOL permitted=refresh.permit && (!refresh.listener ||
        tte_listener_allowed(source,prefab,widget,refresh.listener,refresh.listener_kind)) &&
        (!refresh.geometry_preflight || tte_refresh_native_preflight(source,prefab,widget,depth));
    if(permitted && refresh.cancel_in_preflight && refresh.fixture->supply[0x100]==1u &&
       refresh.dispatches==refresh.cancel_preflight_after){
        refresh.fixture->fresh=FALSE;++refresh.preflight_cancellations;
    }
    return permitted;
}
static const TteRefreshApi refresh_api={refresh_init,refresh_clear,refresh_dispatch,refresh_flush,refresh_preflight};
static void setup_refresh(Fixture *f){
    setup(f);u32(f->root,0xD8,0x18u);
    memset(&refresh,0,sizeof(refresh));refresh.fixture=f;refresh.permit=TRUE;
    for(unsigned i=0;i<4u;++i){
        ptr(f->supply,i*0x18,(uintptr_t)f->refresh_expression[i]);
        u32(f->supply,i*0x18+8,1);u32(f->supply,i*0x18+0xC,1);
        u32(f->refresh_expression[i],0x20,0x800u+i);
    }
}
static void setup_refresh_bool(Fixture *f){
    setup_refresh(f);f->bool_type=(uintptr_t)GetModuleHandleW(NULL)+0x6292C58u;
    u32(f->refresh_expression[1],0x20,TTE_VISIBLE_PROPERTY);
    ptr(f->refresh_expression[1],0x30,(uintptr_t)&f->bool_type);
    f->refresh_expression[1][0x38]=1;
}
/* Synthetic own tree for the measured no-change Box route. Only fixed EXE
 * vtable QWORDs are substituted; every node/edge/flag/geometry read uses RPM.
 * Native dispatch/flush below remain the existing boundary-only fixture. */
typedef struct GeometryFixture {
    Fixture fixture;
    unsigned char text[0x418],renderer[0x28];
    unsigned char holder[0x300],box[0x318],event[0x18],listener[0x48],foreign_vt[0x250];
    uintptr_t root_child[1],holder_child[1],box_child[1];
} GeometryFixture;
static void setup_geometry(GeometryFixture *g){
    memset(g,0,sizeof(*g));Fixture *f=&g->fixture;setup_refresh(f);
    u32(f->refresh_expression[0],0x20,0x8Fu);
    for(unsigned i=1;i<4u;++i)memset(f->supply+i*0x18u,0,sizeof(TteVector));
    uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),context=(uintptr_t)f->context;
    uintptr_t root=(uintptr_t)f->root,holder=(uintptr_t)g->holder,box=(uintptr_t)g->box;
    uintptr_t widget=(uintptr_t)g->text;
    g->root_child[0]=holder;g->holder_child[0]=box;g->box_child[0]=widget;
    ptr(f->root,0xF8,(uintptr_t)g->root_child);u32(f->root,0xD8,0x4018u);
    ptr(g->holder,0,base+0x6315CE8u);ptr(g->holder,0xE0,context);ptr(g->holder,0xF0,root);
    ptr(g->holder,0xF8,(uintptr_t)g->holder_child);u32(g->holder,0x100,1);u32(g->holder,0x104,1);
    u32(g->holder,0xD8,0x4008u);
    ptr(g->box,0,base+0x630F7E0u);ptr(g->box,0xE0,context);ptr(g->box,0xF0,holder);
    ptr(g->box,0xF8,(uintptr_t)g->box_child);u32(g->box,0x100,1);u32(g->box,0x104,1);
    u32(g->box,0xD8,0x4008u);g->box[0x2F0]=1;g->box[0x2F8]=3;u32(g->box,0x314,1);
    for(unsigned axis=0;axis<2u;++axis){
        u32(g->box,0x180+axis*4u,0x4B7FFFFFu);u32(g->holder,0x180+axis*4u,0x4B7FFFFFu);
    }
    ptr(g->text,0,base+TEXT_VTABLE_RVA);ptr(g->text,0xE0,context);
    ptr(g->text,0xF0,box);ptr(g->text,0xE8,(uintptr_t)f->supply);
    u32(g->text,0xD8,0x4008u);g->text[0x152]=0x11u;g->text[0x410]=0x10u;
    ptr(g->text,0xD0,(uintptr_t)g->renderer);ptr(g->renderer,0,base+0x6582F60u);
    ptr(g->renderer,0x18,widget);
    ptr(g->text,0x138,(uintptr_t)g->event);u32(g->text,0x140,1);u32(g->text,0x144,1);
    ptr(g->event,0,box);ptr(g->foreign_vt,8,base+0x3286BF0u);
    geometry_test_text_event=base+0x3239760u;
    geometry_test_mutate_direction=0;geometry_test_query_reads=0;
    refresh.target=widget;refresh.target_depth=3;refresh.geometry_preflight=TRUE;
}
static void setup_root_models(Fixture *f,BOOL own){
    setup(f);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    ptr(f->source,0,base+TEXT_VTABLE_RVA);
    ptr(f->root,0,(uintptr_t)f->root_event_vtable);
    ptr(f->root_event_vtable,0x68,base+0x30DEE30u);
    u32(f->root,0xD8,0x18u);
    ptr(f->supply,0x90,(uintptr_t)f->root_models);
    u32(f->supply,0x98,4);u32(f->supply,0x9C,2);
    for(unsigned i=0;i<2u;++i){
        u32(f->root_models[i],0x38,i?205u:208u);
        if(own){
            ptr(f->root_models[i],0,(uintptr_t)f->root_game_record+(i?0x18u:0u));
            f->root_models[i][0x30]=f->root_models[i][0x3C]=1;
        }
    }
}
/* This event4 helper is an ordinary functor, not a fabricated widget. Its
 * one exact module VT slot is supplied above; the object/list use real RPM. */
static void setup_root_filter(Fixture *f){
    setup_root_models(f,FALSE);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    ptr(f->root,0x138,(uintptr_t)f->root_filter_list);u32(f->root,0x140,1);u32(f->root,0x144,1);
    ptr(f->root_filter_list,0,(uintptr_t)f->root_filter_helper);
    ptr(f->root_filter_helper,0,base+0x6563ED0u);
    root_filter_test_function=base+0x328D870u;
}
/* The native factory boundary creates readable fixture storage with the
 * measured borrowed-model ABI. It does not decide ownership or eligibility. */
typedef struct RootFactoryFixture {
    Fixture *active;uintptr_t owner;unsigned inits,removes,factories,errors;
    BOOL unsafe_after_init;
} RootFactoryFixture;
static RootFactoryFixture root_factory;
static void root_factory_vector(void *at){
    uintptr_t owner=0;
    for(unsigned i=0;i<TTE_ROOT_OWNER_LIMIT;++i){
        uintptr_t candidate=(uintptr_t)tte_root_owner[i].state.owner;
        if((uintptr_t)at==candidate+0x98u || (uintptr_t)at==candidate+0xB0u)owner=candidate;
    }
    if(!owner || (root_factory.owner && root_factory.owner!=owner))++root_factory.errors;
    root_factory.owner=owner;++root_factory.inits;memset(at,0,sizeof(TteVector));
    if(root_factory.unsafe_after_init && root_factory.inits==2u){
        Fixture *f=root_factory.active;
        ptr(f->root,0x10,(uintptr_t)f->root_event_listener);u32(f->root,0x18,1);u32(f->root,0x1C,1);
    }
}
static void root_factory_remove(uintptr_t owner,uintptr_t prefab){
    Fixture *f=root_factory.active;++root_factory.removes;
    if(owner!=root_factory.owner || prefab!=(uintptr_t)f->root)++root_factory.errors;
    u32((void *)owner,0xA4,0);u32((void *)owner,0xBC,1);
}
static void root_factory_create(uintptr_t owner,uintptr_t prefab,uint32_t index){
    Fixture *f=root_factory.active;++root_factory.factories;
    if(owner!=root_factory.owner || prefab!=(uintptr_t)f->root || index)++root_factory.errors;
    memset(f->root_game_record,0,sizeof(f->root_game_record));
    ptr(f->root_game_record,0x20,prefab);ptr(f->root_game_record,0x30,owner);
    f->root_owner_row[0]=(uintptr_t)f->root_game_record;
    ptr((void *)owner,0x98,(uintptr_t)f->root_owner_row);u32((void *)owner,0xA0,1);
    u32((void *)owner,0xA4,1);u32((void *)owner,0xBC,0);
    for(unsigned i=0;i<2u;++i){
        ptr(f->root_models[i],0,(uintptr_t)f->root_game_record+(i?0x18u:0u));
        f->root_models[i][0x30]=f->root_models[i][0x3C]=1;
    }
}
static const TteRootFactoryApi root_factory_api={root_factory_vector,root_factory_remove,root_factory_create};
/* Captured requests/models are real readable own storage. Only the two fixed
 * module DWORD globals and exact TEXT slots are supplied above; no native function runs.
 * Use a different self ID from the measured game instance to test resolution. */
static void setup_captured(Fixture *f){
    setup(f);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget=(uintptr_t)f->text;
    ptr(f->source,0,base+TEXT_VTABLE_RVA);ptr(f->source,0xE0,(uintptr_t)f->context);
    u32(f->root,0xD8,0x18u);u32(f->text,0xD8,8u);
    ptr(f->text,0xE8,(uintptr_t)f->captured_supply);
    ptr(f->captured_supply,0x90,(uintptr_t)f->captured_self);
    u32(f->captured_supply,0x98,2);u32(f->captured_supply,0x9C,1);
    f->captured_supply[0x101]=1;
    ptr(f->captured_self[0],0,widget);f->captured_self[0][0x30]=1;u32(f->captured_self[0],0x38,77u);
    ptr(f->listener_callback,0,base+0x6578178u);ptr(f->listener_callback,8,widget);
    ptr(f->listener_callback,0x10,(uintptr_t)f->captured_request);
    ptr(f->text,0x2D0,(uintptr_t)f->root_event_listener);u32(f->text,0x2D8,1);u32(f->text,0x2DC,1);
    ptr(f->root_event_listener,0x40,(uintptr_t)f->listener_callback);
    ptr(f->captured_request,0,(uintptr_t)f->captured_main);
    u32(f->captured_request,8,1);u32(f->captured_request,0xC,1);
    ptr(f->captured_request,0xB8,(uintptr_t)f->captured_models);
    u32(f->captured_request,0xC0,1);u32(f->captured_request,0xC4,1);u32(f->captured_models,0,77u);
    u32(f->captured_request,0x38,3);ptr(f->captured_request,0x40,base+0x791520u);
    u32(f->captured_request,0x58,UINT32_MAX);u32(f->captured_request,0x64,UINT32_MAX);
    u32(f->captured_main,0x20,1);ptr(f->captured_main,0x28,base+0x3113BE0u);
    u32(f->captured_main,0x40,77u);
    captured_test_guard=1u;captured_test_primary=UINT32_MAX;
    captured_test_virtual260=base+0x6C4F40u;captured_test_virtual278=base+0x3163520u;
    captured_test_guard_reads=0;captured_test_mutate_at=0;captured_test_mutate_value=0;
}
/* The production predicate reads these metadata pins without invoking them.
 * Both receivers are valid own objects, so foreign-receiver refusal cannot
 * accidentally pass only because an address is unreadable. */
static void setup_listener_refresh(Fixture *f){
    setup_refresh(f);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget=(uintptr_t)f->root;
    ptr(f->root,0xD0,(uintptr_t)f->listener_receiver[0]);
    for(unsigned i=0;i<2u;++i){
        ptr(f->listener_receiver[i],0,base+0x65818B0u);
        ptr(f->listener_receiver[i],0x18,widget);
    }
    ptr(f->listener_callback,0,base+0x65830C0u);
    ptr(f->listener_callback,8,base+0x32BEB70u);
    ptr(f->listener_callback,0x18,(uintptr_t)f->listener_receiver[0]);
    refresh.listener=(uintptr_t)f->listener_callback;refresh.listener_kind=TTE_LISTENER_TEXT;
}
static void setup_property_scope(Fixture *f,unsigned list,TtePropertyScope scope){
    setup(f);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),widget=(uintptr_t)f->root;
    f->bool_type=base+0x6292C58u;u32(f->root,0xD8,0x18u);
    ptr(f->supply,list*0x18,(uintptr_t)f->property_expression[list]);
    u32(f->supply,list*0x18+8,2);u32(f->supply,list*0x18+0xC,2);
    for(unsigned i=0;i<2u;++i){
        u32(f->property_expression[list][i],0x20,TTE_VISIBLE_PROPERTY);
        ptr(f->property_expression[list][i],0x30,(uintptr_t)&f->bool_type);
        f->property_expression[list][i][0x38]=(unsigned char)i;
    }
    ptr(f->property_expression[list][0],0x1C8,(uintptr_t)f->property_callback);
    if(scope==TTE_PROPERTY_TEXTURE){
        ptr(f->property_callback,0,base+TTE_VT_TEXTURE_CALLBACK);
        ptr(f->property_callback,8,(uintptr_t)f->property_vector);
        ptr(f->property_callback,0x10,widget);
        ptr(f->property_vector,0,(uintptr_t)f->texture);
        u32(f->property_vector,8,1);u32(f->property_vector,0xC,1);
    }else{
        ptr(f->property_callback,0,base+TTE_VT_WIDGET_CALLBACK);
        ptr(f->property_callback,8,widget);
        ptr(f->root,0x1F8,(uintptr_t)f->property_inner_array);
        u32(f->root,0x200,1);u32(f->root,0x204,1);
        f->property_inner_array[0]=(uintptr_t)f->property_inner;
        ptr(f->property_inner,0,base+TTE_VT_PROPERTY_MODIFIER);
    }
}
#include "tooltip_natural_read_fixtures.inc"
#include "tooltip_owned_tree_fixtures.inc"
#include "tooltip_natural_prepare_fixtures.inc"
#include "tooltip_natural_nested_prepare_fixtures.inc"
#define CHECK(c) do{++count;if(!(c)){++failures;fprintf(stderr,"FAIL line%d\n",__LINE__);}}while(0)
int main(void){
    unsigned count=0,failures=0;Fixture *f=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*f));
    TteDocument *d=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*d));
    if(!f || !d)return 2;
    test_tooltip_natural_read(&count,&failures);
    test_tooltip_owned_tree(&count,&failures);
    test_tooltip_natural_prepare(&count,&failures);
    test_tooltip_natural_nested_prepare(&count,&failures);
    setup(f);TteSource s={0};s.source=(uintptr_t)f->source;s.context=(uintptr_t)f->context;
    TteOps ops={0};ops.hwnd_thread=hwnd;ops.source_current=current;ops.prefab_bound=bound;
    ops.node_public=visible;ops.text_read=text;ops.opaque=f;
    s.conditions_evaluated=TRUE;s.evaluated_prefab=(uintptr_t)f->root;
    CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_OK && d->loaded);
    CHECK(d->segment_count==1 && d->segment[0].widget==(uintptr_t)f->text);
    CHECK(wcsstr(d->raw,L"#TOOLTIP:GAME_CONCEPT,test")!=NULL);
    f->hwnd=FALSE;CHECK(tte_document_current(&ops,d));f->hwnd=TRUE;
    f->fresh=FALSE;CHECK(!tte_document_current(&ops,d));f->fresh=TRUE;
    {
        /* Root model binding must retain the actual source definition cache.
         * Every negative is readable own storage, not a failed memory read. */
        setup(f);uintptr_t root=(uintptr_t)f->root,source=(uintptr_t)f->source;
        CHECK(!s.actual_text && !s.cache_depth && !s.owned_cache &&
              tte_root_prefab_bound(&s,root) && tte_cache_owned(&s,root));
        ptr(f->definition,0x58,(uintptr_t)f->text);
        CHECK(!tte_cache_owned(&s,root));ptr(f->definition,0x58,root);
        ptr(f->source,0x1D8,(uintptr_t)f->foreign_definition);
        CHECK(!tte_cache_owned(&s,root));ptr(f->source,0x1D8,(uintptr_t)f->definition);
        ptr(f->root,0xE0,(uintptr_t)f->text);
        CHECK(!tte_cache_owned(&s,root));ptr(f->root,0xE0,s.context);
        ptr(f->supply,0xF8,(uintptr_t)f->text);
        CHECK(!tte_cache_owned(&s,root));ptr(f->supply,0xF8,source);
        ptr(f->context,0x1C0,(uintptr_t)f->native_candidate);
        u32(f->context,0x1C8,1);u32(f->context,0x1CC,1);ptr(f->native_candidate,0,root);
        CHECK(!tte_cache_owned(&s,root));u32(f->context,0x1CC,0);
        CHECK(tte_cache_owned(&s,root) && !s.actual_text && !s.cache_depth && !s.owned_cache);
    }
    {
        TteRootModelProof proof={0},zero={0};uintptr_t root=(uintptr_t)f->root;
        TteRootModelProof diagnostic={0};TteRootModelsReason reason=TTE_ROOT_MODEL_REASON_NONE;
        uintptr_t owned=(uintptr_t)f->root_game_record,foreign=(uintptr_t)f->foreign_game_record;
        setup_root_models(f,FALSE);u32(f->supply,0x9C,0);
        CHECK(tte_root_models_sample(root,208u,205u,0,&proof)==TTE_ROOT_MODELS_NEEDS_OWN &&
              !proof.extra_matches && !proof.menu_matches && !proof.extra.record && !proof.menu.record);
        reason=TTE_ROOT_MODEL_REASON_INVALID_OUTPUT;
        CHECK(tte_root_models_sample_reason(root,208u,205u,0,&diagnostic,&reason)==TTE_ROOT_MODELS_NEEDS_OWN &&
              reason==TTE_ROOT_MODEL_REASON_NONE && !memcmp(&diagnostic,&proof,sizeof(proof)));
        setup_root_models(f,FALSE);
        CHECK(tte_root_models_sample(root,208u,205u,0,&proof)==TTE_ROOT_MODELS_NEEDS_OWN &&
              proof.extra_matches==1u && proof.menu_matches==1u &&
              proof.extra.record==(uintptr_t)f->root_models[0] &&
              proof.menu.record==(uintptr_t)f->root_models[1] &&
              !memcmp(proof.extra.value,f->root_models[0],64) &&
              !memcmp(proof.menu.value,f->root_models[1],64));
        reason=TTE_ROOT_MODEL_REASON_INVALID_OUTPUT;
        CHECK(tte_root_models_sample_reason(root,208u,205u,0,&diagnostic,&reason)==TTE_ROOT_MODELS_NEEDS_OWN &&
              reason==TTE_ROOT_MODEL_REASON_NONE && !memcmp(&diagnostic,&proof,sizeof(proof)));
        setup_root_models(f,TRUE);
        CHECK(tte_root_models_sample(root,208u,205u,owned,&proof)==TTE_ROOT_MODELS_OWN_READY &&
              proof.extra.index==0u && proof.menu.index==1u);
        reason=TTE_ROOT_MODEL_REASON_INVALID_OUTPUT;
        CHECK(tte_root_models_sample_reason(root,208u,205u,owned,&diagnostic,&reason)==TTE_ROOT_MODELS_OWN_READY &&
              reason==TTE_ROOT_MODEL_REASON_NONE && !memcmp(&diagnostic,&proof,sizeof(proof)));
        reason=TTE_ROOT_MODEL_REASON_INVALID_OUTPUT;
        CHECK(tte_root_models_once_reason(root,208u,205u,owned,&diagnostic,&reason)==TTE_ROOT_MODELS_OWN_READY &&
              reason==TTE_ROOT_MODEL_REASON_NONE && !memcmp(&diagnostic,&proof,sizeof(proof)));
        CHECK(tte_root_models_once(root,208u,205u,owned,&diagnostic)==TTE_ROOT_MODELS_OWN_READY &&
              !memcmp(&diagnostic,&proof,sizeof(proof))); /* Both legacy entry points retain their proof. */
        CHECK(tte_root_models_sample(root,208u,205u,0,&proof)==TTE_ROOT_MODELS_UNCONFIRMED &&
              !memcmp(&proof,&zero,sizeof(proof))); /* A resolved pointer without our owner is foreign. */
        memset(&diagnostic,0xA5,sizeof(diagnostic));reason=TTE_ROOT_MODEL_REASON_NONE;
        CHECK(tte_root_models_sample_reason(root,208u,205u,0,&diagnostic,&reason)==TTE_ROOT_MODELS_UNCONFIRMED &&
              reason==TTE_ROOT_MODEL_REASON_EXTRA_UNOWNED && !memcmp(&diagnostic,&zero,sizeof(zero)));
        static const TteRootModelsReason invalid_reason[]={
            TTE_ROOT_MODEL_REASON_EXTRA_POINTER,TTE_ROOT_MODEL_REASON_EXTRA_TAG,
            TTE_ROOT_MODEL_REASON_EXTRA_TAG,TTE_ROOT_MODEL_REASON_MENU_POINTER,TTE_ROOT_MODEL_REASON_EXTRA_FINAL};
        for(unsigned invalid=0;invalid<5u;++invalid){
            setup_root_models(f,TRUE);
            if(invalid==0u)ptr(f->root_models[0],0,foreign);
            if(invalid==1u)f->root_models[0][0x30]=3;
            if(invalid==2u){f->root_models[0][0x30]=0;f->root_models[0][0x3C]=0;}
            if(invalid==3u)ptr(f->root_models[1],0,owned); /* Wrong ContextMenu subobject. */
            if(invalid==4u)f->root_models[0][0x3C]=0;
            memset(&proof,0xA5,sizeof(proof));
            CHECK(tte_root_models_sample(root,208u,205u,owned,&proof)==TTE_ROOT_MODELS_UNCONFIRMED &&
                  !memcmp(&proof,&zero,sizeof(proof)));
            memset(&diagnostic,0xA5,sizeof(diagnostic));reason=TTE_ROOT_MODEL_REASON_NONE;
            CHECK(tte_root_models_sample_reason(root,208u,205u,owned,&diagnostic,&reason)==TTE_ROOT_MODELS_UNCONFIRMED &&
                  reason==invalid_reason[invalid] && !memcmp(&diagnostic,&zero,sizeof(zero)));
        }
        for(unsigned duplicate=0;duplicate<2u;++duplicate){
            setup_root_models(f,TRUE);memcpy(f->root_models[2],f->root_models[duplicate],64);
            u32(f->supply,0x9C,3);
            CHECK(tte_root_models_sample(root,208u,205u,owned,&proof)==TTE_ROOT_MODELS_UNCONFIRMED &&
                  !memcmp(&proof,&zero,sizeof(proof)));
            memset(&diagnostic,0xA5,sizeof(diagnostic));reason=TTE_ROOT_MODEL_REASON_NONE;
            CHECK(tte_root_models_sample_reason(root,208u,205u,owned,&diagnostic,&reason)==TTE_ROOT_MODELS_UNCONFIRMED &&
                  reason==(duplicate?TTE_ROOT_MODEL_REASON_DUP_MENU:TTE_ROOT_MODEL_REASON_DUP_EXTRA) &&
                  !memcmp(&diagnostic,&zero,sizeof(zero)));
        }
        setup_root_models(f,FALSE);f->root_models[0][0x3C]=1;
        CHECK(tte_root_models_sample(root,208u,205u,0,&proof)==TTE_ROOT_MODELS_UNCONFIRMED);
        CHECK(tte_root_models_sample_reason(root,208u,205u,0,&diagnostic,&reason)==TTE_ROOT_MODELS_UNCONFIRMED &&
              reason==TTE_ROOT_MODEL_REASON_EXTRA_UNOWNED && !memcmp(&diagnostic,&zero,sizeof(zero)));
        setup_root_models(f,FALSE);u32(f->supply,0x9C,1);
        CHECK(tte_root_models_sample(root,208u,205u,0,&proof)==TTE_ROOT_MODELS_NEEDS_OWN &&
              proof.extra_matches==1u && !proof.menu_matches);
        setup_root_models(f,TRUE);u32(f->root_models[2],0x38,38u);
        ptr(f->root_models[2],0,foreign);f->root_models[2][0x30]=1;u32(f->supply,0x9C,3);
        CHECK(tte_root_models_sample(root,208u,205u,owned,&proof)==TTE_ROOT_MODELS_OWN_READY);
        u32(f->supply,0x98,2);
        CHECK(tte_root_models_sample(root,208u,205u,owned,&proof)==TTE_ROOT_MODELS_UNCONFIRMED);
        CHECK(tte_root_models_sample_reason(root,208u,205u,owned,&diagnostic,&reason)==TTE_ROOT_MODELS_UNCONFIRMED &&
              reason==TTE_ROOT_MODEL_REASON_HEADER && !memcmp(&diagnostic,&zero,sizeof(zero)));
        for(unsigned invalid=0;invalid<4u;++invalid){
            static const TteRootModelsReason argument_reason[]={TTE_ROOT_MODEL_REASON_INVALID_OUTPUT,
                TTE_ROOT_MODEL_REASON_EXTRA_UINTMAX,TTE_ROOT_MODEL_REASON_MENU_UINTMAX,TTE_ROOT_MODEL_REASON_EQUAL_IDS};
            setup_root_models(f,FALSE);reason=TTE_ROOT_MODEL_REASON_NONE;memset(&diagnostic,0xA5,sizeof(diagnostic));
            CHECK(tte_root_models_sample_reason(root,invalid==1u?UINT32_MAX:208u,
                      invalid==2u?UINT32_MAX:invalid==3u?208u:205u,0,invalid?&diagnostic:NULL,&reason)==TTE_ROOT_MODELS_UNCONFIRMED &&
                  reason==argument_reason[invalid] && (!invalid || !memcmp(&diagnostic,&zero,sizeof(zero))));
        }
        for(unsigned invalid=0;invalid<3u;++invalid){
            static const TteRootModelsReason menu_reason[]={TTE_ROOT_MODEL_REASON_MENU_UNOWNED,
                TTE_ROOT_MODEL_REASON_MENU_TAG,TTE_ROOT_MODEL_REASON_MENU_FINAL};
            setup_root_models(f,TRUE);ptr(f->root_models[0],0,0);
            f->root_models[0][0x30]=f->root_models[0][0x3C]=0;
            if(invalid==1u)f->root_models[1][0x30]=3;
            if(invalid==2u)f->root_models[1][0x3C]=0;
            reason=TTE_ROOT_MODEL_REASON_NONE;memset(&diagnostic,0xA5,sizeof(diagnostic));
            CHECK(tte_root_models_sample_reason(root,208u,205u,invalid?owned:0,&diagnostic,&reason)==TTE_ROOT_MODELS_UNCONFIRMED &&
                  reason==menu_reason[invalid] && !memcmp(&diagnostic,&zero,sizeof(zero)));
        }
        setup_refresh_bool(f);TteNode node={0};uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
        CHECK(tte_evaluated_node_result(root,0,s.context,0,&node)==TTE_OK);
        f->bool_type=base+0x6286E18u;
        CHECK(tte_cache_owned(&s,root) && current(f,&s) &&
              tte_evaluated_node_result(root,0,s.context,0,&node)==TTE_UNCONFIRMED &&
              InterlockedCompareExchange(&tte_native_stage,0,0)==TTE_STAGE_EXPRESSION_PROOF);
        f->bool_type=base+0x6292C58u;f->refresh_expression[1][0x38]=2;
        CHECK(tte_evaluated_node_result(root,0,s.context,0,&node)==TTE_UNCONFIRMED);
        f->refresh_expression[1][0x38]=1;ptr(f->root,0xE0,(uintptr_t)f->text);
        CHECK(tte_evaluated_node_result(root,0,s.context,0,&node)==TTE_STALE);
        ptr(f->root,0xE0,s.context);ptr(f->root,0xF0,(uintptr_t)f->text);
        CHECK(tte_evaluated_node_result(root,0,s.context,0,&node)==TTE_STALE);
        ptr(f->root,0xF0,0);CHECK(tte_evaluated_node_result(root,0,s.context,0,&node)==TTE_OK);
    }
    {
        TteOps root_ops=ops;root_ops.native_verified=verified;
        TteSource output={0},zero={0};TteExtraBinding extra={0};TteDelayProof delay={0};
        uintptr_t root=(uintptr_t)f->root;delay.value=0x3F000000u;
        root_test_ids=TRUE;
        {
            /* Reuse only the existing exact-global seam for delay/RGBA.
             * Models, Extra, source/cache/owner and record reads are real
             * own-memory RPM; native factory remains the existing stub. */
            TnpNestedFixture *globals=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*globals));
            CHECK(globals!=NULL);
            if(globals){
                uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
                static const uint32_t root_classes[]={0x6315CE8u,0x656D6E8u};
                u32(globals->config,0xF0u,delay.value);tnpnf_active=globals;
                for(unsigned kind=0;kind<2u;++kind){
                    uintptr_t source_vt=base+root_classes[kind],other_vt=base+root_classes[1u-kind];
                    TteGameBinding proof={0},changed={0};
                    setup_root_models(f,FALSE);setup_extra(f);ptr(f->source,0,source_vt);
                    memset(tte_root_owner,0,sizeof(tte_root_owner));
                    memset(&root_factory,0,sizeof(root_factory));root_factory.active=f;
                    CHECK(tte_extra_binding_sample(s.source,&extra));
                    CHECK(tte_root_game_bind_hwnd(&root_ops,&s,root,&extra,208u,205u,&delay,
                                                 &root_factory_api,&output)==TTE_OK &&
                          output.game_mode==TTE_GAME_ROOT && !output.actual_text && !output.cache_depth &&
                          root_factory.factories==1u && root_factory.inits==2u && !root_factory.errors);
                    CHECK(tte_game_binding_sample(&output,root,&proof) && proof.source_vtable==source_vt &&
                          !memcmp(&proof.extra.source,&extra,sizeof(extra)) && !proof.action.entry);
                    TteSource reading=output;reading.conditions_evaluated=TRUE;reading.evaluated_prefab=root;
                    CHECK(tte_read_prefab(&root_ops,&reading,root,d)==TTE_OK && d->loaded &&
                          d->game.source_vtable==source_vt);
                    CHECK(tte_root_game_release(&root_ops,&output,root,&extra,TTE_UNCONFIRMED,NULL) &&
                          tte_game_binding_current(&output,root,&proof) && tte_document_current(&root_ops,d));
                    /* Both classes are allowed to produce a NEW root. A
                     * published binding must still pin its exact class. */
                    ptr(f->source,0,other_vt);
                    CHECK(tte_game_binding_sample(&output,root,&changed) && changed.source_vtable==other_vt &&
                          !tte_game_binding_current(&output,root,&proof) && !tte_document_current(&root_ops,d));
                    ptr(f->source,0,source_vt);
                    CHECK(tte_game_binding_current(&output,root,&proof) && tte_document_current(&root_ops,d));
                    memcpy(f->property_inner,f->extra_ref,sizeof(f->extra_ref));
                    ptr(f->extra_properties,0x20,(uintptr_t)f->property_inner); /* Readable, valid but different Extra identity. */
                    CHECK(tte_game_binding_sample(&output,root,&changed) && changed.extra.source.ref==(uintptr_t)f->property_inner &&
                          !tte_game_binding_current(&output,root,&proof) && !tte_document_current(&root_ops,d));
                    ptr(f->extra_properties,0x20,(uintptr_t)f->extra_ref);
                    ptr(f->root,0x1B0,(uintptr_t)f->properties);u32(f->root,0x1B8,1);u32(f->root,0x1BC,1);
                    f->properties[4]=1;ptr(f->properties,8,base+TTE_RVA_GAME_ACTION_ANY);
                    CHECK(!tte_game_binding_sample(&output,root,&changed) && !tte_document_current(&root_ops,d));
                    ptr(f->root,0x1B0,0);u32(f->root,0x1B8,0);u32(f->root,0x1BC,0);
                    CHECK(tte_game_binding_current(&output,root,&proof));
                    /* Isolate the shared binding reader's typed branch.
                     * Full typed-cache/builder proof remains in the existing
                     * natural-nested fixture; this record tests no new call. */
                    TteCachePool *typed_pool=&tte_cache_pool[1];ZeroMemory(typed_pool,sizeof(*typed_pool));
                    typed_pool->game_record=output.game_info;typed_pool->owner_initialized=TRUE;
                    uintptr_t root_owner=0;memcpy(&root_owner,f->root_game_record+0x30,8);
                    ptr(f->root_game_record,0x30,(uintptr_t)typed_pool->owner);
                    TteSource typed=output;typed.game_mode=TTE_GAME_TYPED;typed.game_slot=0;
                    typed.actual_text=s.source;typed.cache_depth=1;
                    ptr(f->source,0,base+TEXT_VTABLE_RVA);
                    CHECK(tte_game_binding_sample(&typed,root,&changed) && changed.source_vtable==base+TEXT_VTABLE_RVA);
                    ptr(f->source,0,source_vt);CHECK(!tte_game_binding_sample(&typed,root,&changed));
                    ptr(f->source,0,other_vt);CHECK(!tte_game_binding_sample(&typed,root,&changed));
                    ptr(f->source,0,base+0x631BF20u);CHECK(!tte_game_binding_sample(&typed,root,&changed));
                    ptr(f->source,0,source_vt);ptr(f->root_game_record,0x30,root_owner);
                    ZeroMemory(typed_pool,sizeof(*typed_pool));
                    CHECK(tte_game_binding_current(&output,root,&proof) && !root_factory.errors);
                }
                /* Each denial happens before initialization/remove/factory,
                 * using stable readable Extra/Any metadata, not RPM failure. */
                for(unsigned invalid=0;invalid<6u;++invalid){
                    setup_root_models(f,FALSE);setup_extra(f);
                    ptr(f->source,0,base+root_classes[invalid&1u]);
                    memset(tte_root_owner,0,sizeof(tte_root_owner));
                    memset(&root_factory,0,sizeof(root_factory));root_factory.active=f;
                    CHECK(tte_extra_binding_sample(s.source,&extra));
                    if(invalid<2u){
                        memcpy(f->property_inner,f->extra_ref,sizeof(f->extra_ref));
                        ptr(f->extra_properties,0x20,(uintptr_t)f->property_inner);
                        TteExtraBinding foreign={0};
                        CHECK(tte_extra_binding_sample(s.source,&foreign) && foreign.ref==(uintptr_t)f->property_inner);
                    }
                    if(invalid>=2u && invalid<4u){
                        ptr(f->root,0x1B0,(uintptr_t)f->properties);u32(f->root,0x1B8,1);u32(f->root,0x1BC,1);
                        f->properties[4]=1;ptr(f->properties,8,base+TTE_RVA_GAME_ACTION_ANY);
                    }
                    if(invalid==4u)ptr(f->source,0,base+0x631BF20u); /* Actual PushButton class. */
                    if(invalid==5u)ptr(f->source,0,base+0x630FE00u); /* Known but unapproved ROOT class. */
                    memset(&output,0xA5,sizeof(output));
                    CHECK(tte_root_game_bind_hwnd(&root_ops,&s,root,&extra,208u,205u,&delay,
                                                 &root_factory_api,&output)==TTE_UNCONFIRMED &&
                          InterlockedCompareExchange(&tte_native_stage,0,0)==
                              (invalid<2u?TTE_STAGE_ROOT_BIND_EXTRA:invalid<4u?TTE_STAGE_ROOT_BIND_ACTION:TTE_STAGE_ROOT_BIND_TEXT));
                    CHECK(!root_factory.inits && !root_factory.removes && !root_factory.factories &&
                          !root_factory.errors && !memcmp(&output,&zero,sizeof(output)));
                }
                tnpnf_active=NULL;SecureZeroMemory(globals,sizeof(*globals));HeapFree(GetProcessHeap(),0,globals);
                memset(tte_root_owner,0,sizeof(tte_root_owner));memset(&root_factory,0,sizeof(root_factory));
            }
        }
        /* These are public numeric diagnostic IDs, not an alternative copy
         * of preflight. Each refusal still uses the real wrapper below. */
        static const LONG root_refusal_stage[]={358,356,311,301,300,381};
        for(unsigned invalid=0;invalid<6u;++invalid){
            setup_root_models(f,FALSE);memset(tte_root_owner,0,sizeof(tte_root_owner));
            memset(&root_factory,0,sizeof(root_factory));root_factory.active=f;
            TteSource input=s;
            if(invalid==0u){
                ptr(f->root_models[0],0,(uintptr_t)f->foreign_game_record);
                f->root_models[0][0x30]=f->root_models[0][0x3C]=1;
            }
            if(invalid==1u){memcpy(f->root_models[2],f->root_models[0],64);u32(f->supply,0x9C,3);}
            if(invalid==2u){
                ptr(f->root,0x10,(uintptr_t)f->root_event_listener);u32(f->root,0x18,1);u32(f->root,0x1C,1);
            }
            if(invalid==3u)ptr(f->definition,0x58,(uintptr_t)f->text);
            if(invalid==4u)input.actual_text=(uintptr_t)f->text;
            if(invalid==5u)u32(f->root,0xD8,8u); /* Owned cache, missing requested-hidden flag. */
            CHECK(tte_extra_binding_sample(input.source,&extra));memset(&output,0xA5,sizeof(output));
            CHECK(tte_root_game_bind_hwnd(&root_ops,&input,root,&extra,208u,205u,&delay,
                                         &root_factory_api,&output)==(invalid==3u?TTE_STALE:TTE_UNCONFIRMED) &&
                  InterlockedCompareExchange(&tte_native_stage,0,0)==root_refusal_stage[invalid]);
            CHECK(!root_factory.inits && !root_factory.removes && !root_factory.factories &&
                  !root_factory.errors && !memcmp(&output,&zero,sizeof(output)));
        }
        {
            TteOps changed_ops=root_ops;changed_ops.prefab_bound=root_bound_storage_changed;
            setup_root_models(f,FALSE);memset(tte_root_owner,0,sizeof(tte_root_owner));
            memset(&root_factory,0,sizeof(root_factory));root_factory.active=f;
            CHECK(tte_extra_binding_sample(s.source,&extra));memset(&output,0xA5,sizeof(output));
            CHECK(tte_root_game_bind_hwnd(&changed_ops,&s,root,&extra,208u,205u,&delay,
                                         &root_factory_api,&output)==TTE_UNCONFIRMED &&
                  InterlockedCompareExchange(&tte_native_stage,0,0)==380);
            CHECK(!root_factory.inits && !root_factory.removes && !root_factory.factories &&
                  !root_factory.errors && !memcmp(&output,&zero,sizeof(output)));
        }
        {
            uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);TteRootModelProof models={0};
            root_filter_test_slot=TRUE;setup_root_filter(f);memset(tte_root_owner,0,sizeof(tte_root_owner));
            memset(&root_factory,0,sizeof(root_factory));root_factory.active=f;
            CHECK(tte_extra_binding_sample(s.source,&extra));
            CHECK(!tte_refresh_member_owned(&s,root,(uintptr_t)f->root_filter_helper) &&
                  tte_refresh_events_safe(&s,root,root,FALSE));
            CHECK(!tte_refresh_events_safe(&s,root,root,TRUE)); /* Event5 is not the event4 no-op route. */
            CHECK(tte_root_game_preflight(&root_ops,&s,root,&extra,208u,205u,0,&models)==TTE_OK &&
                  InterlockedCompareExchange(&tte_native_stage,0,0)==312);
            CHECK(tte_root_game_bind_hwnd(&root_ops,&s,root,&extra,208u,205u,&delay,
                                         &root_factory_api,&output)==TTE_OK &&
                  root_factory.factories==1u && root_factory.inits==2u && !root_factory.removes &&
                  !root_factory.errors && output.game_info==(uintptr_t)f->root_game_record);
            CHECK(tte_root_game_release(&root_ops,&output,root,&extra,TTE_UNCONFIRMED,NULL));
            for(unsigned invalid=0;invalid<2u;++invalid){
                setup_root_filter(f);memset(tte_root_owner,0,sizeof(tte_root_owner));
                memset(&root_factory,0,sizeof(root_factory));root_factory.active=f;
                if(!invalid){
                    ptr(f->root_filter_vtable,8,base+0x328D870u);
                    ptr(f->root_filter_helper,0,(uintptr_t)f->root_filter_vtable); /* Readable foreign VT, same function. */
                }else ++root_filter_test_function; /* Exact VT, different callee. */
                CHECK(tte_extra_binding_sample(s.source,&extra));
                CHECK(!tte_refresh_events_safe(&s,root,root,FALSE) &&
                      tte_root_game_preflight(&root_ops,&s,root,&extra,208u,205u,0,&models)==TTE_UNCONFIRMED &&
                      InterlockedCompareExchange(&tte_native_stage,0,0)==311);
                memset(&output,0xA5,sizeof(output));
                CHECK(tte_root_game_bind_hwnd(&root_ops,&s,root,&extra,208u,205u,&delay,
                                             &root_factory_api,&output)==TTE_UNCONFIRMED &&
                      InterlockedCompareExchange(&tte_native_stage,0,0)==311 &&
                      !root_factory.factories && !root_factory.inits && !root_factory.removes &&
                      !root_factory.errors && !memcmp(&output,&zero,sizeof(output)));
            }
            root_filter_test_slot=FALSE;
        }
        /* Recheck event4 after native vector initialization, immediately
         * before binding. This calls the production wrapper, not copied flow. */
        setup_root_models(f,FALSE);memset(tte_root_owner,0,sizeof(tte_root_owner));
        memset(&root_factory,0,sizeof(root_factory));root_factory.active=f;root_factory.unsafe_after_init=TRUE;
        CHECK(tte_extra_binding_sample(s.source,&extra));
        CHECK(tte_root_game_bind_hwnd(&root_ops,&s,root,&extra,208u,205u,&delay,
                                     &root_factory_api,&output)==TTE_UNCONFIRMED);
        CHECK(root_factory.inits==2u && !root_factory.removes && !root_factory.factories &&
              !root_factory.errors && !memcmp(&output,&zero,sizeof(output)));
        setup_root_models(f,FALSE);memset(tte_root_owner,0,sizeof(tte_root_owner));
        memset(&root_factory,0,sizeof(root_factory));root_factory.active=f;
        CHECK(tte_extra_binding_sample(s.source,&extra));
        CHECK(tte_root_game_bind_hwnd(&root_ops,&s,root,&extra,208u,205u,&delay,
                                     &root_factory_api,&output)==TTE_OK);
        CHECK(root_factory.inits==2u && !root_factory.removes && root_factory.factories==1u &&
              !root_factory.errors && output.game_info==(uintptr_t)f->root_game_record &&
              output.game_mode==TTE_GAME_ROOT && output.game_slot==1u &&
              !output.actual_text && !output.manager && !output.owned_cache && !output.cache_depth &&
              output.source==s.source && output.context==s.context &&
              !output.conditions_evaluated && !output.evaluated_prefab && tte_cache_owned(&output,root));
        uint32_t timer=0;uintptr_t record_source=0;
        memcpy(&timer,f->root_game_record+4,4);memcpy(&record_source,f->root_game_record+0x28,8);
        CHECK(timer==delay.value && record_source==s.source && f->root_game_record[0x1A]==1u &&
              !f->root_game_record[0x18] && !f->root_game_record[0x19]);
        TteSource first=output;uint64_t first_serial=output.cache_serial;
        ptr(f->foreign_definition,0x58,root);ptr(f->source,0x1D8,(uintptr_t)f->foreign_definition);
        CHECK(tte_root_prefab_bound(&output,root) && !tte_cache_owned(&output,root));
        ptr(f->source,0x1D8,(uintptr_t)f->definition);
        CHECK(tte_root_game_release(&root_ops,&output,root,&extra,TTE_UNCONFIRMED,NULL));
        CHECK(tte_root_game_bind_hwnd(&root_ops,&s,root,&extra,208u,205u,&delay,
                                     &root_factory_api,&output)==TTE_OK);
        CHECK(output.game_slot==first.game_slot && output.game_info==first.game_info &&
              output.cache_serial>first_serial && root_factory.inits==2u &&
              root_factory.removes==1u && root_factory.factories==2u && !root_factory.errors &&
              !tte_cache_owned(&first,root) && tte_cache_owned(&output,root));
        CHECK(tte_root_game_release(&root_ops,&output,root,&extra,TTE_UNCONFIRMED,NULL));
        /* Another actual source/definition/prefab gets a separate resident
         * owner. Its factory must not remove or repoint the first record. */
        Fixture *other=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*other));CHECK(other!=NULL);
        if(other){
            unsigned char retained[0x38];memcpy(retained,f->root_game_record,sizeof(retained));
            TteSource retained_source=output,input=s,second={0};TteOps other_ops=root_ops;
            setup_root_models(other,FALSE);input.source=(uintptr_t)other->source;input.context=(uintptr_t)other->context;
            other_ops.opaque=other;root_factory.active=other;root_factory.owner=0;
            TteExtraBinding other_extra={0};CHECK(tte_extra_binding_sample(input.source,&other_extra));
            CHECK(tte_root_game_bind_hwnd(&other_ops,&input,(uintptr_t)other->root,&other_extra,208u,205u,&delay,
                                         &root_factory_api,&second)==TTE_OK);
            CHECK(second.game_slot!=retained_source.game_slot && second.game_info!=retained_source.game_info &&
                  root_factory.inits==4u && root_factory.removes==1u && root_factory.factories==3u &&
                  !root_factory.errors && !memcmp(retained,f->root_game_record,sizeof(retained)) &&
                  tte_cache_owned(&retained_source,root) && tte_cache_owned(&second,(uintptr_t)other->root));
            CHECK(tte_root_game_release(&other_ops,&second,(uintptr_t)other->root,&other_extra,TTE_UNCONFIRMED,NULL));
            SecureZeroMemory(other,sizeof(*other));HeapFree(GetProcessHeap(),0,other);
        }
        /* Exercise the independent root-owner capacity without creating256
         * native records. Occupied rows below are selection metadata only. */
        memset(tte_root_owner,0,sizeof(tte_root_owner));setup_root_models(f,FALSE);
        for(unsigned i=0;i<TTE_ROOT_OWNER_LIMIT-1u;++i)
            tte_root_owner[i].source=(uintptr_t)f->foreign_definition;
        memset(&root_factory,0,sizeof(root_factory));root_factory.active=f;
        CHECK(tte_extra_binding_sample(s.source,&extra));
        CHECK(tte_root_game_bind_hwnd(&root_ops,&s,root,&extra,208u,205u,&delay,
                                     &root_factory_api,&output)==TTE_OK && output.game_slot==TTE_ROOT_OWNER_LIMIT &&
              root_factory.owner==(uintptr_t)tte_root_owner[TTE_ROOT_OWNER_LIMIT-1u].state.owner &&
              root_factory.inits==2u && root_factory.factories==1u && !root_factory.errors &&
              tte_cache_owned(&output,root));
        CHECK(tte_root_game_release(&root_ops,&output,root,&extra,TTE_UNCONFIRMED,NULL));
        tte_root_owner[TTE_ROOT_OWNER_LIMIT-1u].source=(uintptr_t)f->foreign_definition;
        memset(&output,0xA5,sizeof(output));
        CHECK(tte_root_game_bind_hwnd(&root_ops,&s,root,&extra,208u,205u,&delay,
                                     &root_factory_api,&output)==TTE_LIMIT &&
              !memcmp(&output,&zero,sizeof(output)) && root_factory.factories==1u &&
              root_factory.inits==2u && !root_factory.removes && !root_factory.errors);
        memset(tte_root_owner,0,sizeof(tte_root_owner));memset(&root_factory,0,sizeof(root_factory));
        root_test_ids=FALSE;
    }
    {
        uintptr_t base=(uintptr_t)GetModuleHandleW(NULL),root=(uintptr_t)f->root,widget=(uintptr_t)f->text;
        uintptr_t callback=(uintptr_t)f->listener_callback;
        TteCapturedVisibilityProof proof={0},original={0},zero={0};captured_test_globals=TRUE;
        setup_captured(f);
        CHECK(tte_captured_visibility_sample(&s,root,widget,callback,&proof) &&
              proof.callback==callback && proof.request==(uintptr_t)f->captured_request &&
              proof.main_node==(uintptr_t)f->captured_main && proof.self_type==77u && proof.stamp);
        original=proof;
        CHECK(tte_captured_visibility_sample(&s,root,widget,callback,&proof) &&
              !memcmp(&proof,&original,sizeof(proof)) &&
              tte_listener_allowed(&s,root,widget,callback,TTE_LISTENER_TEXT));
        f->captured_self[0][0x3C]=1;
        CHECK(tte_captured_visibility_sample(&s,root,widget,callback,&proof) && proof.stamp!=original.stamp);
        setup_captured(f);ptr(f->supply,0x90,(uintptr_t)f->root_models);
        u32(f->supply,0x98,2);u32(f->supply,0x9C,1);u32(f->root_models[0],0x38,77u);
        ptr(f->root_models[0],0,(uintptr_t)f->source);f->root_models[0][0x30]=3;
        CHECK(tte_captured_visibility_sample(&s,root,widget,callback,&proof)); /* Non-final ancestor is ignored. */
        f->root_models[0][0x30]=f->root_models[0][0x3C]=1;ptr(f->root_models[0],0,widget);
        CHECK(tte_captured_visibility_sample(&s,root,widget,callback,&proof)); /* Final borrowed self. */
        ptr(f->root_models[0],0,(uintptr_t)f->source);memset(&proof,0xA5,sizeof(proof));
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof) &&
              !memcmp(&proof,&zero,sizeof(proof))); /* Readable foreign final override. */
        for(unsigned duplicate=0;duplicate<2u;++duplicate){
            setup_captured(f);
            if(!duplicate){
                memcpy(f->captured_self[1],f->captured_self[0],64);u32(f->captured_supply,0x9C,2);
            }else{
                ptr(f->supply,0x90,(uintptr_t)f->root_models);u32(f->supply,0x98,2);u32(f->supply,0x9C,2);
                u32(f->root_models[0],0x38,77u);u32(f->root_models[1],0x38,77u);
            }
            CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof));
        }
        for(unsigned malformed=0;malformed<9u;++malformed){
            setup_captured(f);
            if(malformed==0u)ptr(f->captured_request,0x40,base+0x791521u);
            if(malformed==1u)ptr(f->captured_main,0x28,base+0x3113BE1u);
            if(malformed==2u)u32(f->captured_main,0x1C,1);
            if(malformed==3u)u32(f->captured_request,0x64,0);
            if(malformed==4u)u32(f->captured_models,0,78u);
            if(malformed==5u)ptr(f->listener_callback,8,(uintptr_t)f->source);
            if(malformed==6u){
                ptr(f->captured_request,0xA0,(uintptr_t)f->captured_main);
                u32(f->captured_request,0xA8,1);u32(f->captured_request,0xAC,1);
            }
            if(malformed==7u){
                ptr(f->captured_request,0x18,(uintptr_t)f->captured_main);
                u32(f->captured_request,0x20,1);u32(f->captured_request,0x24,1);
            }
            if(malformed==8u)f->captured_supply[0x101]=2;
            memset(&proof,0xA5,sizeof(proof));
            CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof) &&
                  !memcmp(&proof,&zero,sizeof(proof)));
        }
        setup_captured(f);ptr(f->captured_supply,0xF8,widget);
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof)); /* Resolver cycle, physical tree unchanged. */
        setup_captured(f);ptr(f->text,0xF8,(uintptr_t)f->child);u32(f->text,0x100,1);u32(f->text,0x104,1);
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof)); /* Non-leaf TEXT. */
        setup_captured(f);u32(f->text,0xD8,0);
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof));
        setup_captured(f);u32(f->root,0xD8,8u);
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof));
        setup_captured(f);ptr(f->root,0,base+TEXT_VTABLE_RVA);f->supply[0x101]=1;ptr(f->listener_callback,8,root);
        CHECK(tte_cache_owned(&s,root) && !tte_captured_visibility_sample(&s,root,root,callback,&proof));
        setup_captured(f);ptr(f->context,0xC8,root);
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof));
        u32(f->text,0x244,UINT32_MAX);
        CHECK(tte_captured_visibility_sample(&s,root,widget,callback,&proof)); /* Explicit no canvas index. */
        setup_captured(f);captured_test_guard=0;
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof));
        captured_test_guard=UINT32_MAX;
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof));
        captured_test_guard=1;captured_test_primary=78u;
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof));
        setup_captured(f);++captured_test_virtual260;
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof));
        setup_captured(f);++captured_test_virtual278;
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof));
        setup_captured(f);ptr(f->captured_supply,0,(uintptr_t)f->refresh_expression[0]);
        u32(f->captured_supply,8,1);u32(f->captured_supply,0xC,1);u32(f->refresh_expression[0],0x20,0x381u);
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof)); /* Setter could replace local self. */
        /* Two individually valid resolver paths must still produce one
         * identical complete proof; mutate only between the two snapshots. */
        setup_captured(f);captured_test_mutate_at=(uintptr_t)f->captured_supply+0xF8u;
        captured_test_mutate_value=s.source;memset(&proof,0xA5,sizeof(proof));
        CHECK(!tte_captured_visibility_sample(&s,root,widget,callback,&proof) &&
              !memcmp(&proof,&zero,sizeof(proof)) && !captured_test_mutate_at);
        /* Exercise the actual producer and worker freshness path. No native
         * callback is dispatched, and the public text remains identical. */
        setup_captured(f);
        CHECK(tte_read_prefab(&ops,&s,root,d)==TTE_OK && d->loaded && d->node_count==2u &&
              d->node[1].captured_stamp && tte_document_current(&ops,d));
        memcpy(f->captured_request_clone,f->captured_request,sizeof(f->captured_request));
        ptr(f->listener_callback,0x10,(uintptr_t)f->captured_request_clone);
        CHECK(tte_captured_visibility_sample(&s,root,widget,callback,&proof) && !tte_document_current(&ops,d));
        ptr(f->listener_callback,0x10,(uintptr_t)f->captured_request);
        CHECK(tte_document_current(&ops,d));
        ptr(f->captured_supply,0xF8,s.source);
        CHECK(tte_captured_visibility_sample(&s,root,widget,callback,&proof) && !tte_document_current(&ops,d));
        ptr(f->captured_supply,0xF8,0);CHECK(tte_document_current(&ops,d));
        ptr(f->captured_self[0],0,s.source);
        CHECK(!tte_document_current(&ops,d));ptr(f->captured_self[0],0,widget);
        CHECK(tte_document_current(&ops,d));
        /*101=0 retains the known no-op callback route without inspecting its
         * captured request. This is a production predicate, not dispatch. */
        f->captured_supply[0x101]=0;ptr(f->listener_callback,0x10,0);
        CHECK(tte_listener_allowed(&s,root,widget,callback,TTE_LISTENER_TEXT));
        captured_test_globals=FALSE;captured_test_mutate_at=0;
    }
    {
        uintptr_t extra_base=(uintptr_t)GetModuleHandleW(NULL);
        TteExtraBinding extra={0},changed={0};TteData route={0};
        setup(f);setup_extra(f);
        CHECK(tte_extra_binding_sample((uintptr_t)f->source,&extra) && extra.ref==(uintptr_t)f->extra_ref);
        route.callback=extra.ref;route.widget=(uintptr_t)f->root;
        CHECK(tte_root_kind(&route,&extra)==TTE_ROOT_CUSTOM);
        route.widget=0;route.text=(uintptr_t)f->text;
        CHECK(tte_root_kind(&route,&extra)==TTE_ROOT_PLAIN);
        route.text=0;CHECK(tte_root_kind(&route,&extra)==TTE_ROOT_ABSENT);
        route.widget=(uintptr_t)f->root;route.text=(uintptr_t)f->text;
        CHECK(tte_root_kind(&route,&extra)==TTE_ROOT_UNCONFIRMED);
        route.text=0;route.callback=(uintptr_t)f->root;
        CHECK(tte_root_kind(&route,&extra)==TTE_ROOT_UNCONFIRMED);
        /* Exercise the actual document producer and worker freshness path.
         * Text, tree, cache, reference and wrapper VT stay unchanged below. */
        CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_OK && d->extra_proved &&
              d->extra.ref==extra.ref && tte_document_current(&ops,d));
        ptr(f->extra_widget_functor,8,extra_base+0xE8E781u);
        CHECK(!tte_extra_binding_sample((uintptr_t)f->source,&changed));
        CHECK(!tte_document_current(&ops,d));
        ptr(f->extra_widget_functor,8,extra_base+0xE8E780u);
        CHECK(tte_document_current(&ops,d));
        ptr(f->extra_text_functor,8,extra_base+0xE8E851u);
        CHECK(!tte_extra_binding_sample((uintptr_t)f->source,&changed));
        CHECK(!tte_document_current(&ops,d));
        ptr(f->extra_text_functor,8,extra_base+0xE8E850u);
        CHECK(tte_document_current(&ops,d));
        u32(f->extra_ref,8,2);CHECK(tte_document_current(&ops,d)); /* Refcount is not identity. */
        ptr(f->extra_properties,0x20,0);CHECK(!tte_document_current(&ops,d));
        ptr(f->extra_properties,0x20,(uintptr_t)f->extra_ref);CHECK(tte_document_current(&ops,d));
        setup(f);memset(&route,0,sizeof(route));
        CHECK(tte_extra_binding_sample((uintptr_t)f->source,&extra) && !extra.ref &&
              tte_root_kind(&route,&extra)==TTE_ROOT_ABSENT);
        f->reads=0;
        CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_OK && d->loaded);
    }
    {
        uintptr_t key=(uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_GAME_ACTION_ANY;
        TteAnyWitness witness={0};uint32_t value=0;
        setup(f);
        CHECK(tte_any_sample((uintptr_t)f->root,key,0,&witness) && !witness.entry && !witness.table);
        u32(f->root,0x1B8,1);
        CHECK(!tte_any_sample((uintptr_t)f->root,key,0,&witness));
        ptr(f->root,0x1B0,(uintptr_t)f->properties);u32(f->root,0x1BC,1);
        f->properties[4]=1;ptr(f->properties,8,key);u32(f->properties,0x10,42);
        CHECK(tte_any_sample((uintptr_t)f->root,key,4,&witness) &&
              witness.entry==(uintptr_t)f->properties && witness.payload==(uintptr_t)f->properties+0x10);
        memcpy(&value,witness.value,4);CHECK(value==42);
        ptr(f->properties,8,key|1u);ptr(f->properties,0x10,(uintptr_t)f->typed_entry);
        u32(f->typed_entry,0,73);
        CHECK(tte_any_sample((uintptr_t)f->root,key,4,&witness) &&
              witness.payload==(uintptr_t)f->typed_entry);
        memcpy(&value,witness.value,4);CHECK(value==73);
        ptr(f->properties,0x10,0);
        CHECK(!tte_any_sample((uintptr_t)f->root,key,4,&witness));
        ptr(f->properties,0x10,(uintptr_t)f->typed_entry);
        memcpy(f->properties+0x30,f->properties,0x30);u32(f->root,0x1B8,2);
        CHECK(!tte_any_sample((uintptr_t)f->root,key,0,&witness));
        memset(f->properties+0x30,0,0x30);u32(f->root,0x1B8,1);
        ptr(f->properties,8,key+0x20);
        CHECK(tte_any_sample((uintptr_t)f->root,key,0,&witness) && !witness.entry);
        ptr(f->properties,8,key);f->properties[4]=0xFF;
        CHECK(tte_any_sample((uintptr_t)f->root,key,0,&witness) && !witness.entry);
        f->properties[4]=1;
        CHECK(!tte_any_sample((uintptr_t)f->root,key,9,&witness));
    }
    {
        uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);TteExtraBinding selected={0};
        TteEffectiveExtra before={0},after={0};
        setup(f);setup_extra(f);
        CHECK(tte_ref_default_sample((uintptr_t)f->extra_ref,&selected) &&
              selected.ref==(uintptr_t)f->extra_ref);
        ptr(f->extra_widget_functor,8,base+0xE8E781u);
        CHECK(!tte_ref_default_sample((uintptr_t)f->extra_ref,&selected));
        ptr(f->extra_widget_functor,8,base+0xE8E780u);
        ptr(f->extra_text_functor,8,base+0xE8E851u);
        CHECK(!tte_ref_default_sample((uintptr_t)f->extra_ref,&selected));
        ptr(f->extra_text_functor,8,base+0xE8E850u);
        CHECK(tte_ref_default_sample((uintptr_t)f->extra_ref,&selected));
        before.mode=3;before.selected=selected;after.mode=2;after.initialized=1;after.selected=selected;
        CHECK(tte_effective_extra_after(&before,&after));
        after.mode=3;CHECK(!tte_effective_extra_after(&before,&after));after.mode=2;
        after.selected.ref=(uintptr_t)f->root;
        CHECK(!tte_effective_extra_after(&before,&after));after.selected=selected;
        memset(&before.selected,0,sizeof(before.selected));
        CHECK(tte_effective_extra_after(&before,&after)); /* Known native constructor path. */
        after.selected.widget_function=base+0xE8E781u;
        CHECK(!tte_effective_extra_after(&before,&after));after.selected=selected;
        after.source.used=1;CHECK(!tte_effective_extra_after(&before,&after));after.source.used=0;
        before.mode=1;before.selected=selected;after=before;
        CHECK(tte_effective_extra_after(&before,&after));
        after.selected.value[4]=1;CHECK(!tte_effective_extra_after(&before,&after));
    }
    {
        TteLiteralProof proof={0};uintptr_t expected=(uintptr_t)f->extra_ref;
        for(unsigned list=0;list<4u;++list) {
            setup_literal(f,list);
            CHECK(tte_literal_sample((uintptr_t)f->text,expected,&proof) &&
                  proof.array[list]==(uintptr_t)f->literal_expression &&
                  proof.entry==(uintptr_t)f->literal_expression && proof.expression==expected);
        }
        setup_literal(f,2);ptr(f->literal_expression[0],0x188,(uintptr_t)f->root);
        CHECK(!tte_literal_sample((uintptr_t)f->text,expected,&proof));
        ptr(f->literal_expression[0],0x188,0);
        CHECK(!tte_literal_sample((uintptr_t)f->text,0,&proof));
        setup_literal(f,2);u32(f->literal_expression[0],0x20,0x918);
        CHECK(!tte_literal_sample((uintptr_t)f->text,0,&proof));
        setup_literal(f,2);memcpy(f->literal_expression[1],f->literal_expression[0],0x1D8);
        ptr(f->supply,0,(uintptr_t)f->literal_expression[1]);u32(f->supply,8,1);u32(f->supply,0xC,1);
        CHECK(!tte_literal_sample((uintptr_t)f->text,expected,&proof)); /* Duplicate in another list. */
        setup_literal(f,2);memcpy(f->literal_expression[1],f->literal_expression[0],0x1D8);
        u32(f->supply,0x3C,2);
        CHECK(!tte_literal_sample((uintptr_t)f->text,expected,&proof)); /* Duplicate in the same list. */
        setup_literal(f,2);u32(f->supply,0x38,0);
        CHECK(!tte_literal_sample((uintptr_t)f->text,expected,&proof));
        setup_literal(f,2);f->text[0x198]='X';
        CHECK(!tte_literal_sample((uintptr_t)f->text,expected,&proof));
        setup(f);f->reads=0;
        CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_OK && d->loaded);
    }
    {
        uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);TtePropertyTarget target={0};
        TteNode node={0};node.depth=1;
        for(unsigned list=0;list<4u;++list){
            setup_property_scope(f,list,TTE_PROPERTY_TEXTURE);
            CHECK(tte_property_target((uintptr_t)f->root,(uintptr_t)f->property_expression[list][0],&target) &&
                  target.scope==TTE_PROPERTY_TEXTURE && target.owner==(uintptr_t)f->root &&
                  target.array==(uintptr_t)f->texture && target.count==1u && !target.index);
            CHECK(tte_expression_sample((uintptr_t)f->root,&node) && node.has_visibility_expression &&
                  node.condition_visible); /* Texture306 FALSE does not hide the widget. */
        }
        setup_property_scope(f,0,TTE_PROPERTY_TEXTURE);
        node.flags=0x10u;
        CHECK(tte_expression_sample((uintptr_t)f->root,&node) && !node.condition_visible);
        node.flags=0;
        CHECK(tte_expression_sample((uintptr_t)f->root,&node) && node.condition_visible);
        ptr(f->property_callback,0x10,(uintptr_t)f->text);
        CHECK(!tte_property_target((uintptr_t)f->root,(uintptr_t)f->property_expression[0][0],&target));
        ptr(f->property_callback,0x10,(uintptr_t)f->root);u32(f->property_callback,0x18,1);
        CHECK(!tte_property_target((uintptr_t)f->root,(uintptr_t)f->property_expression[0][0],&target));
        u32(f->property_callback,0x18,0);u32(f->property_vector,0xC,2);
        CHECK(!tte_property_target((uintptr_t)f->root,(uintptr_t)f->property_expression[0][0],&target));
        u32(f->property_vector,0xC,1);ptr(f->property_callback,0,base+TTE_VT_TEXTURE_CALLBACK+8u);
        CHECK(!tte_expression_sample((uintptr_t)f->root,&node));
        ptr(f->property_callback,0,base+TTE_VT_TEXTURE_CALLBACK);
        f->bool_type=base+0x6292C59u;CHECK(!tte_expression_sample((uintptr_t)f->root,&node));
        f->bool_type=base+0x6292C58u;f->property_expression[0][1][0x38]=2;
        CHECK(!tte_expression_sample((uintptr_t)f->root,&node));
        f->property_expression[0][1][0x38]=1;
        ptr(f->property_expression[0][0],0x1C8,0);
        CHECK(!tte_expression_sample((uintptr_t)f->root,&node)); /* Duplicate direct306. */
        ptr(f->property_expression[0][0],0x1C8,(uintptr_t)f->property_callback);
        ptr(f->property_expression[0][1],0x1C8,(uintptr_t)f->property_callback);
        CHECK(tte_expression_sample((uintptr_t)f->root,&node) && !node.has_visibility_expression &&
              node.condition_visible); /* Two recognized scoped306 are legal. */
        CHECK(tte_root_visibility_safe((uintptr_t)f->root));
        setup_property_scope(f,2,TTE_PROPERTY_MODIFIER);
        CHECK(tte_property_target((uintptr_t)f->root,(uintptr_t)f->property_expression[2][0],&target) &&
              target.scope==TTE_PROPERTY_MODIFIER && target.inner==(uintptr_t)f->property_inner);
        CHECK(tte_expression_sample((uintptr_t)f->root,&node) && node.has_visibility_expression &&
              node.condition_visible); /* Modifier306 FALSE is also not widget visibility. */
        CHECK(!tte_root_visibility_safe((uintptr_t)f->root)); /* Computed direct root306 refuses before dispatch. */
        ptr(f->property_inner,0,base+TTE_VT_PROPERTY_MODIFIER+8u);
        CHECK(!tte_expression_sample((uintptr_t)f->root,&node));
        ptr(f->property_inner,0,base+TTE_VT_PROPERTY_MODIFIER);ptr(f->property_callback,8,(uintptr_t)f->text);
        CHECK(!tte_expression_sample((uintptr_t)f->root,&node));
        ptr(f->property_callback,8,(uintptr_t)f->root);u32(f->property_callback,0x10,1);
        CHECK(!tte_expression_sample((uintptr_t)f->root,&node));
        u32(f->property_callback,0x10,0);f->property_inner_array[0]=0;
        CHECK(!tte_expression_sample((uintptr_t)f->root,&node));
        setup_property_scope(f,0,TTE_PROPERTY_TEXTURE);f->reads=0;
        CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_OK && tte_document_current(&ops,d));
        ptr(f->property_callback,0x10,(uintptr_t)f->text);CHECK(!tte_document_current(&ops,d));
        ptr(f->property_callback,0x10,(uintptr_t)f->root);CHECK(tte_document_current(&ops,d));
        ptr(f->property_expression[0][1],0x188,(uintptr_t)f->root);
        CHECK(!tte_document_current(&ops,d)); /* Expression identity changes with a stable body/tree. */
        setup(f);
        f->bool_type=base+0x6292C58u;u32(f->root,0xD8,0x18u);
        ptr(f->supply,0,(uintptr_t)f->expression);u32(f->supply,8,1);u32(f->supply,0xC,1);
        u32(f->expression,0x20,TTE_VISIBLE_PROPERTY);
        ptr(f->expression,0x30,(uintptr_t)&f->bool_type);
        ptr(f->expression,0xD0,(uintptr_t)&f->bool_type);
        CHECK(tte_root_visibility_safe((uintptr_t)f->root)); /* Exact unconditional BOOL FALSE. */
        f->reads=0;
        CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_OK &&
              d->root_has_visibility_expression && d->node[0].condition_visible && tte_document_current(&ops,d));
        f->expression[0xD8]=1;
        CHECK(!tte_root_visibility_safe((uintptr_t)f->root) && !tte_document_current(&ops,d));
        f->expression[0xD8]=0;CHECK(tte_document_current(&ops,d));
        ptr(f->expression,0x188,(uintptr_t)f->root);
        CHECK(!tte_root_visibility_safe((uintptr_t)f->root));ptr(f->expression,0x188,0);
        for(unsigned dependency=0;dependency<3u;++dependency){
            unsigned offset=dependency==0u?0xCu:dependency==1u?0x64u:0x104u;
            u32(f->expression,offset,1);CHECK(!tte_root_visibility_safe((uintptr_t)f->root));
            u32(f->expression,offset,0);
        }
        f->bool_type=base+0x6292C59u;CHECK(!tte_root_visibility_safe((uintptr_t)f->root));
        f->bool_type=base+0x6292C58u;ptr(f->expression,0x1C8,(uintptr_t)f->extra_ref);
        CHECK(!tte_root_visibility_safe((uintptr_t)f->root));
        setup(f);
    }
    f->bool_type=(uintptr_t)GetModuleHandleW(NULL)+0x6292C58u;
    ptr(f->supply,0x48,(uintptr_t)f->expression);u32(f->supply,0x50,1);u32(f->supply,0x54,1);
    u32(f->expression,0x20,TTE_VISIBLE_PROPERTY);ptr(f->expression,0x30,(uintptr_t)&f->bool_type);
    f->expression[0x38]=1;u32(f->root,0xD8,0x18u);f->reads=0;
    CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_OK &&
          d->root_has_visibility_expression && d->node[0].condition_visible);
    f->expression[0x38]=0;CHECK(!tte_document_current(&ops,d));
    f->expression[0x38]=2;CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_UNREADABLE);
    setup(f);
    f->mode=1;f->reads=0;CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_STALE && !d->loaded && !*d->raw);
    f->mode=2;f->reads=0;CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_UNCONFIRMED && !d->loaded);
    f->mode=0;f->bound=FALSE;CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_UNCONFIRMED);
    f->bound=TRUE;f->hwnd=FALSE;CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_UNCONFIRMED);
    f->hwnd=TRUE;f->fresh=FALSE;CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_UNCONFIRMED);
    f->fresh=TRUE;f->child[0]=(uintptr_t)f->root;CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_STALE);
    setup(f);u32(f->root,0x104,TTE_CHILD_LIMIT+1);CHECK(tte_read_prefab(&ops,&s,(uintptr_t)f->root,d)==TTE_UNREADABLE);
    CHECK(tte_nested_hwnd(&ops,&s,(uintptr_t)f->text,"GAME_CONCEPT,test",d)==TTE_UNCONFIRMED);
    TteHeader header={0};
    CHECK(tte_header_parse("COUNTRY,c:POL|ROWLIST,x,y,z,more",&header)==TTE_OK &&
          header.group_count==2 && header.group[1].first==2 && header.group[1].count==5 &&
          tte_view_is(&header.token[6],"more"));
    CHECK(tte_header_parse("ROWLIST,a,,C,-,arg",&header)==TTE_OK && header.token_count==6 &&
          !header.token[2].length && tte_view_is(&header.token[5],"arg"));
    CHECK(tte_header_parse("GAME_CONCEPT,test,",&header)==TTE_OK && header.token_count==2);
    CHECK(tte_header_parse("COUNTRY,c:POL|DATA,encoded",&header)==TTE_UNCONFIRMED);
    CHECK(tte_header_parse("COUNTRY,c:POL||ROWLIST,x",&header)==TTE_UNCONFIRMED);
    setup(f);ptr(f->root,0x1B0,(uintptr_t)f->properties);u32(f->root,0x1B8,1);u32(f->root,0x1BC,1);
    f->properties[4]=1;ptr(f->properties,8,(uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_TYPED_ANY);
    ptr(f->properties,0x10,(uintptr_t)f->typed_entry);u32(f->properties,0x18,2);u32(f->properties,0x1C,2);
    ptr(f->typed_entry,0,0x12345);u32(f->typed_entry,8,0x917);
    TteTypedBinding binding={0},changed={0};
    CHECK(tte_typed_binding_sample((uintptr_t)f->root,&binding) && binding.count==2 &&
          !memcmp(binding.entry,f->typed_entry,32));
    ptr(f->typed_entry,0,0x54321);
    CHECK(tte_typed_binding_sample((uintptr_t)f->root,&changed) && memcmp(&binding,&changed,sizeof(binding)));
    f->typed_vector.array=(uintptr_t)f->typed_entry;f->typed_vector.capacity=f->typed_vector.count=2;
    ptr(f->properties,8,((uintptr_t)GetModuleHandleW(NULL)+TTE_RVA_TYPED_ANY)|1u);
    ptr(f->properties,0x10,(uintptr_t)&f->typed_vector);
    CHECK(tte_typed_binding_sample((uintptr_t)f->root,&binding) && binding.payload==(uintptr_t)&f->typed_vector);
    f->typed_vector.count=TTE_TYPED_LIMIT+1;
    CHECK(!tte_typed_binding_sample((uintptr_t)f->root,&binding));f->typed_vector.count=2;
    memcpy(f->properties+0x30,f->properties,0x30);
    CHECK(!tte_typed_binding_sample((uintptr_t)f->root,&binding));
    TteSource child_source=s,grandchild=s;child_source.manager=grandchild.manager=(uintptr_t)f->source;
    CHECK(tte_private_cache_next(&s,&child_source) && child_source.cache_depth==1 &&
          tte_private_cache_next(&child_source,&grandchild) && grandchild.cache_depth==2 &&
          child_source.owned_cache!=grandchild.owned_cache);
    tte_cache_pool[2].quarantined=TRUE;grandchild=s;grandchild.manager=(uintptr_t)f->source;
    CHECK(!tte_private_cache_next(&child_source,&grandchild));
    tte_cache_pool[2].quarantined=FALSE;
    CHECK(tte_private_cache_next(&child_source,&grandchild) && grandchild.cache_depth==2);
    tte_cache_pool[2].vector.count=TTE_CACHE_LIMIT;grandchild=s;grandchild.manager=(uintptr_t)f->source;
    CHECK(!tte_private_cache_next(&child_source,&grandchild));
    ptr(f->source,0x88,(uintptr_t)&f->info);f->info.padding=0xA5A5A5A5u;
    TteInfoSnapshot sentinel={0};uintptr_t sentinel_address=0;
    CHECK(tte_info_sentinel((uintptr_t)f->source,0,&sentinel_address,&sentinel) &&
          sentinel_address==(uintptr_t)&f->info && sentinel.padding==0xA5A5A5A5u);
    f->info.widget=(uintptr_t)f->root;
    CHECK(!tte_info_sentinel((uintptr_t)f->source,0,NULL,NULL));f->info.widget=0;
    f->info.index=1;CHECK(!tte_info_sentinel((uintptr_t)f->source,0,NULL,NULL));f->info.index=0;
    CHECK(!tte_info_sentinel((uintptr_t)f->source,(uintptr_t)f->root,NULL,NULL));
    ptr(f->supply,0x90,(uintptr_t)f->info_model);u32(f->supply,0x98,2);u32(f->supply,0x9C,1);
    ptr(f->info_model,0,(uintptr_t)&f->info);f->info_model[0x30]=1;u32(f->info_model,0x38,1234);
    TteInfoBinding info_binding={0};
    CHECK(tte_info_binding_at((uintptr_t)f->root,(uintptr_t)&f->info,1234,&info_binding) &&
          info_binding.record==(uintptr_t)f->info_model && info_binding.type==1234 &&
          !memcmp(info_binding.value,f->info_model,64));
    ptr(f->info_model,0,(uintptr_t)f->root);
    CHECK(!tte_info_binding_at((uintptr_t)f->root,(uintptr_t)&f->info,1234,&info_binding));
    setup(f);uintptr_t base=(uintptr_t)GetModuleHandleW(NULL);
    ptr(f->source,0,base+TTE_VT_MANAGER);ptr(f->context,0x260,(uintptr_t)f->manager_callback);
    u32(f->context,0x268,1);u32(f->context,0x26C,1);
    ptr(f->manager_callback,0,(uintptr_t)f->source);ptr(f->manager_callback,8,base+TTE_VT_NESTED_FUNCTOR);
    ptr(f->manager_callback,0x10,(uintptr_t)f->source);ptr(f->manager_callback,0x40,(uintptr_t)f->manager_callback+8);
    TteMetadata metadata={0};
    CHECK(tte_manager_sample((uintptr_t)f->context,&metadata) && metadata.manager==(uintptr_t)f->source &&
          metadata.manager_vtable==base+TTE_VT_MANAGER);
    ptr(f->source,0,base+TTE_VT_EU5_MANAGER);
    CHECK(tte_manager_sample((uintptr_t)f->context,&metadata) && metadata.manager_vtable==base+TTE_VT_EU5_MANAGER);
    CHECK(tte_metadata_result(&ops,&s,&metadata)==TTE_OK);
    ptr(f->source,0,base+0x123456u);
    CHECK(tte_metadata_result(&ops,&s,&metadata)==TTE_UNCONFIRMED);
    ops.native_verified=verified;
    CHECK(tte_root_hwnd(&ops,&s,d)==TTE_UNCONFIRMED &&
          InterlockedCompareExchange(&tte_native_stage,0,0)==TTE_STAGE_ROOT_METADATA);
    f->fresh=FALSE;CHECK(tte_metadata_result(&ops,&s,&metadata)==TTE_STALE);
    CHECK(tte_root_hwnd(&ops,&s,d)==TTE_STALE &&
          InterlockedCompareExchange(&tte_native_stage,0,0)==TTE_STAGE_ROOT_READY);f->fresh=TRUE;
    ptr(f->source,0,base+TTE_VT_EU5_MANAGER);ptr(f->manager_callback,0x10,(uintptr_t)f->root);
    CHECK(!tte_manager_sample((uintptr_t)f->context,&metadata));
    ptr(f->info_model,0,(uintptr_t)&f->info);f->info_model[0x30]=3;
    CHECK(!tte_info_binding_at((uintptr_t)f->root,(uintptr_t)&f->info,1234,&info_binding));f->info_model[0x30]=1;
    memcpy(f->info_model+64,f->info_model,64);u32(f->supply,0x9C,2);
    CHECK(!tte_info_binding_at((uintptr_t)f->root,(uintptr_t)&f->info,1234,&info_binding));u32(f->supply,0x9C,1);
    CHECK(!tte_info_binding_at((uintptr_t)f->root,(uintptr_t)&f->info,UINT32_MAX,&info_binding));
    u32(f->supply,0x98,TTE_TYPED_LIMIT+1);u32(f->supply,0x9C,TTE_TYPED_LIMIT+1);
    CHECK(!tte_info_binding_at((uintptr_t)f->root,(uintptr_t)&f->info,1234,&info_binding));
    {
        GeometryFixture *g=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*g));CHECK(g!=NULL);
        if(g){
            Fixture *own=&g->fixture;TteSource source={0};TteOps geometry_ops=ops;
            source.source=(uintptr_t)own->source;source.context=(uintptr_t)own->context;
            geometry_ops.opaque=own;geometry_ops.native_verified=verified;
            uintptr_t root=(uintptr_t)own->root,box=(uintptr_t)g->box,widget=(uintptr_t)g->text;
            geometry_test_slots=TRUE;setup_geometry(g);BOOL modified=FALSE;
            CHECK(tte_box_layout_unchanged(&source,root,box) &&
                  tte_refresh_events_safe(&source,root,widget,TRUE));
            CHECK(tte_refresh_widget(&geometry_ops,&source,root,widget,box,3,
                                     &refresh_api,&modified)==TTE_OK);
            CHECK(modified && !refresh.errors && refresh.dispatches==4u && refresh.flushes==1u &&
                  refresh.clears==3u && !own->supply[0x100]);
            /* Both nonzero axis flags are also the proved TEXT no-op branch. */
            setup_geometry(g);g->text[0x156]=1;g->text[0x157]=2;
            CHECK(tte_refresh_events_safe(&source,root,widget,TRUE));
            setup_geometry(g);ptr(g->box,0,(uintptr_t)GetModuleHandleW(NULL)+0x630FE00u);
            CHECK(tte_box_layout_unchanged(&source,root,box) &&
                  tte_refresh_events_safe(&source,root,widget,TRUE));
            /* Both shapes pass alone; a change between complete samples must
             * still invalidate the proof. Only own fixture storage changes. */
            setup_geometry(g);geometry_test_mutate_direction=box+0x314u;
            CHECK(!tte_box_layout_unchanged(&source,root,box) && !geometry_test_mutate_direction &&
                  InterlockedCompareExchange(&tte_native_stage,0,0)==337);
            CHECK(tte_box_layout_unchanged(&source,root,box));
            /* Each refusal goes through the production event gate and the
             * real refresh wrapper. No game setter or callback is invoked. */
            static const LONG refusal_stage[]={335,335,333,333,334,333,332,330,330,330,333,330,333,331};
            for(unsigned invalid=0;invalid<14u;++invalid){
                setup_geometry(g);modified=FALSE;
                switch(invalid){
                case 0:u32(g->holder,0x178,0x3F800000u);break; /* Minimum would change. */
                case 1:u32(g->holder,0x170,0x3F800000u);break; /* Measured parent size differs. */
                case 2:g->holder[0xD9]|=0x20u;break;
                case 3:g->box[0xD9]|=0x20u;break;
                case 4:g->text[0xD8]&=(unsigned char)~8u;break; /* Ancestors stay hidden. */
                case 5:ptr(g->box,0x2D0,(uintptr_t)g->listener);u32(g->box,0x2D8,1);u32(g->box,0x2DC,1);break;
                case 6:ptr(g->box,0,(uintptr_t)g->foreign_vt);break; /* Same filter fn, foreign class. */
                case 7:g->text[0x156]=1;break;
                case 8:g->text[0x157]=1;break;
                case 9:++geometry_test_text_event;break;
                case 10:g->box[0x2F8]=1;break;
                case 11:ptr(g->text,0xF8,(uintptr_t)g->box_child);u32(g->text,0x100,1);u32(g->text,0x104,1);break;
                case 12:u32(g->holder,0x180,0x7FC00000u);break; /* Readable nonfinite geometry. */
                default:ptr(g->foreign_vt,8,(uintptr_t)GetModuleHandleW(NULL)+0x3286BF1u);
                    ptr(g->box,0,(uintptr_t)g->foreign_vt);break;
                }
                CHECK(!tte_refresh_events_safe(&source,root,widget,TRUE) &&
                      InterlockedCompareExchange(&tte_native_stage,0,0)==refusal_stage[invalid] &&
                      tte_refresh_widget(&geometry_ops,&source,root,widget,box,3,
                                         &refresh_api,&modified)==TTE_UNCONFIRMED &&
                      InterlockedCompareExchange(&tte_native_stage,0,0)==refusal_stage[invalid]);
                CHECK(!modified && !refresh.errors && !refresh.events && !refresh.dispatches &&
                      !refresh.flushes && !refresh.clears && !own->supply[0x100]);
            }
            /* Same native list: reject an unsafe earlier direct property
             * before it can invalidate the later text setter's geometry. */
            for(unsigned visibility=0;visibility<2u;++visibility){
                setup_geometry(g);modified=FALSE;
                u32(own->property_expression[0][0],0x20,visibility?0x306u:0x3EAu);
                u32(own->property_expression[0][1],0x20,0x8Fu);
                ptr(own->supply,0,(uintptr_t)own->property_expression[0]);
                u32(own->supply,8,2);u32(own->supply,0xC,2);
                CHECK(tte_box_layout_unchanged(&source,root,box) &&
                      tte_refresh_events_safe(&source,root,widget,TRUE) &&
                      !tte_refresh_native_preflight(&source,root,widget,3) &&
                      InterlockedCompareExchange(&tte_native_stage,0,0)==336);
                CHECK(tte_refresh_widget(&geometry_ops,&source,root,widget,box,3,
                                         &refresh_api,&modified)==TTE_UNCONFIRMED &&
                      InterlockedCompareExchange(&tte_native_stage,0,0)==336 &&
                      !modified && !refresh.errors && !refresh.events && !refresh.dispatches &&
                      !refresh.flushes && !refresh.clears && !own->supply[0x100]);
            }
            geometry_test_slots=FALSE;SecureZeroMemory(g,sizeof(*g));HeapFree(GetProcessHeap(),0,g);
        }
    }
    {
        static const unsigned completed[]={1,2,3,10,11,12,13,14,8,7,6};
        static const unsigned cancelled[]={1,2,3,10,8,7,6};
        BOOL modified=FALSE;ops.native_verified=verified;
        TtePropertyLists lists={0};setup_refresh(f);
        CHECK(tte_property_lists((uintptr_t)f->root,&lists) && lists.supply==(uintptr_t)f->supply);
        for(unsigned list=0;list<4u;++list){
            CHECK(lists.list[list].array==(uintptr_t)f->refresh_expression[list] && lists.list[list].count==1u);
            u32(f->supply,list*0x18+0xC,2);
            CHECK(!tte_property_lists((uintptr_t)f->root,&lists));
            u32(f->supply,list*0x18+0xC,1);
        }
        setup_refresh(f);
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)==TTE_OK);
        CHECK(modified && !refresh.errors && refresh.dispatches==4u && refresh.flushes==1u &&
              refresh.clears==3u && f->supply[0x100]==0u && refresh.events==11u &&
              !memcmp(refresh.event,completed,sizeof(completed)));
        setup_refresh(f);modified=FALSE;
        for(unsigned i=0;i<4u;++i)memset(f->supply+i*0x18,0,sizeof(TteVector));
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)==TTE_OK);
        CHECK(modified && !refresh.errors && refresh.dispatches==4u && refresh.flushes==1u &&
              refresh.clears==3u && !memcmp(refresh.event,completed,sizeof(completed)));
        setup_refresh(f);modified=FALSE;refresh.permit=FALSE;
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)!=TTE_OK &&
              !modified && !refresh.events && !f->supply[0x100]);
        setup_refresh(f);modified=FALSE;u32(f->root,0xD8,0);
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)!=TTE_OK &&
              !modified && !refresh.events && !f->supply[0x100]); /* Native dispatch requires our hidden root. */
        setup_refresh(f);modified=FALSE;f->supply[0x100]=1;
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)!=TTE_OK &&
              !modified && !refresh.events && f->supply[0x100]==1u); /* Refuse somebody else's batch. */
        for(unsigned pending=0;pending<3u;++pending){
            setup_refresh(f);modified=FALSE;
            u32(pending<2u?f->supply:f->root,pending==0u?0x6Cu:pending==1u?0x84u:0x274u,1);
            CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)!=TTE_OK &&
                  !modified && !refresh.events && !f->supply[0x100]);
        }
        /* A successful but lengthy preflight can outlive source freshness.
         * The production final guard must run before the next native call. */
        for(unsigned before_flush=0;before_flush<2u;++before_flush){
            setup_refresh(f);modified=FALSE;refresh.cancel_in_preflight=TRUE;
            refresh.cancel_preflight_after=before_flush?4u:0u;
            CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,
                                     &refresh_api,&modified)==TTE_STALE);
            CHECK(refresh.preflight_cancellations==1u && modified==(before_flush!=0u) &&
                  !refresh.errors && refresh.dispatches==(before_flush?4u:0u) && !refresh.flushes &&
                  refresh.clears==3u && !f->supply[0x100] &&
                  !InterlockedCompareExchange(&tte_refresh_poisoned,0,0));
        }
        setup_refresh(f);modified=FALSE;refresh.cancel_after=1;
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)==TTE_STALE);
        CHECK(modified && !refresh.errors && refresh.dispatches==1u && !refresh.flushes &&
              refresh.clears==3u && !f->supply[0x100] && refresh.events==7u &&
              !memcmp(refresh.event,cancelled,sizeof(cancelled)));
        setup_refresh(f);modified=FALSE;refresh.cancel_after=5;
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)==TTE_STALE);
        CHECK(modified && !refresh.errors && refresh.dispatches==4u && refresh.flushes==1u &&
              refresh.clears==3u && !f->supply[0x100]);
        setup_refresh(f);modified=FALSE;refresh.mutate_after=4;
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)!=TTE_OK);
        CHECK(modified && !refresh.errors && refresh.dispatches==4u && !refresh.flushes &&
              refresh.clears==3u && !f->supply[0x100]);

        /* Renderer ownership is required even with no ontextchanged listener.
         * Exercise the production proof independently of callback metadata. */
        setup(f);uintptr_t renderer_widget=(uintptr_t)f->text;
        CHECK(tte_listener_list_safe(&s,(uintptr_t)f->root,renderer_widget,
                                     0x2D0u,TTE_LISTENER_TEXT,TRUE));
        ptr(f->text,0xD0,(uintptr_t)f->listener_receiver[0]);
        ptr(f->listener_receiver[0],0,base+0x65818B0u);
        ptr(f->listener_receiver[0],0x18,renderer_widget);
        CHECK(tte_text_renderer_owned(renderer_widget));
        ptr(f->listener_receiver[0],0,base+0x6582F60u);
        CHECK(tte_text_renderer_owned(renderer_widget));
        ptr(f->listener_receiver[0],0,base+0x6582F68u);
        CHECK(!tte_text_renderer_owned(renderer_widget));
        ptr(f->listener_receiver[0],0,base+0x65818B0u);
        ptr(f->listener_receiver[0],0x18,(uintptr_t)f->root);
        CHECK(!tte_text_renderer_owned(renderer_widget));
        ptr(f->listener_receiver[0],0x18,renderer_widget);ptr(f->text,0xD0,0);
        CHECK(!tte_text_renderer_owned(renderer_widget));

        setup_listener_refresh(f);modified=FALSE;
        CHECK(tte_listener_allowed(&s,(uintptr_t)f->root,(uintptr_t)f->root,
                                   refresh.listener,TTE_LISTENER_TEXT));
        ptr(f->listener_receiver[0],0,base+0x6582F60u);
        CHECK(tte_listener_allowed(&s,(uintptr_t)f->root,(uintptr_t)f->root,
                                   refresh.listener,TTE_LISTENER_TEXT));
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,
                                 &refresh_api,&modified)==TTE_OK);
        CHECK(modified && !refresh.errors && refresh.dispatches==4u && refresh.flushes==1u &&
              refresh.clears==3u && !f->supply[0x100] && !tte_refresh_retained);
        for(unsigned foreign=0;foreign<4u;++foreign){
            setup_listener_refresh(f);modified=FALSE;
            if(foreign==0u)ptr(f->listener_callback,0,base+0x65830C8u);
            if(foreign==1u)ptr(f->listener_callback,8,base+0x32BEB71u); /* Same wrapper, different callee. */
            if(foreign==2u)ptr(f->listener_callback,0x18,(uintptr_t)f->listener_receiver[1]);
            if(foreign==3u)ptr(f->listener_receiver[0],0x18,(uintptr_t)f->text);
            CHECK(!tte_listener_allowed(&s,(uintptr_t)f->root,(uintptr_t)f->root,
                                        refresh.listener,TTE_LISTENER_TEXT));
            CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,
                                     &refresh_api,&modified)==TTE_UNCONFIRMED);
            CHECK(!modified && !refresh.events && !refresh.errors && !refresh.dispatches &&
                  !refresh.flushes && !refresh.clears && !f->supply[0x100] && !tte_refresh_retained);
        }

        /* Last scenario deliberately retains poisoned scratch until process
         * exit. Nothing here calls the game's native code or installs a hook. */
        setup_refresh(f);modified=FALSE;refresh.raise_after=1;BOOL escaped=FALSE;
        __try {tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified);}
        __except(EXCEPTION_EXECUTE_HANDLER) {escaped=TRUE;}
        CHECK(escaped && modified && !f->supply[0x100] && tte_refresh_poisoned==1 && tte_refresh_retained);
        CHECK(!refresh.errors && refresh.dispatches==1u && !refresh.flushes && !refresh.clears);
        for(unsigned kind=0;kind<3u;++kind){
            unsigned char marker=0;
            CHECK(refresh.scratch[kind] && read_exact((uintptr_t)refresh.scratch[kind],&marker,1) &&
                  marker==(unsigned char)(0xA0u+kind));
        }
        unsigned before=refresh.events;modified=FALSE;
        CHECK(tte_refresh_widget(&ops,&s,(uintptr_t)f->root,(uintptr_t)f->root,0,0,&refresh_api,&modified)!=TTE_OK &&
              !modified && refresh.events==before && tte_refresh_retained);
    }
    printf("tooltip_engine_selftest %u checks %u failures\n",count,failures);
    SecureZeroMemory(d,sizeof(*d));HeapFree(GetProcessHeap(),0,d);HeapFree(GetProcessHeap(),0,f);return failures?1:0;
}
