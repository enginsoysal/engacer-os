/* Process-private Direct3D 9 software color pipeline. */
#include "d3d9-raster.h"

#define D3D9_INVALID ((int32_t)0x8876086cu)
#define D3D9_UNAVAILABLE ((int32_t)0x8876086au)
#define D3D9_LOST ((int32_t)0x88760868u)
#define D3D9_NO_MEMORY ((int32_t)0x8007000eu)
#define D3D9_NO_INTERFACE ((int32_t)0x80004002u)
#define D3D9_XRGB 22u
#define D3D9_ARGB 21u
#define D3D9_D16 80u
#define D3D9_SWAP_DISCARD 1u
#define D3D9_SWAP_COPY 3u
#define D3D9_MAX_PRIMITIVES 4096u

typedef const void *const *d3d9_vtable;
typedef struct {d3d9_vtable vtable;unsigned refs;} d3d9_object;
typedef struct d3d9_device d3d9_device;
typedef struct d3d9_texture d3d9_texture;
typedef struct {d3d9_raster_clip rectangle;uint32_t min_z,max_z;} d3d9_viewport;
typedef struct {
 d3d9_object object;
 d3d9_device *device;
 d3d9_texture *texture;
 uint32_t *pixels;
 unsigned width,height,format,pool,locked,usage,level;
} d3d9_surface;
struct d3d9_device {
 d3d9_object object;
 d3d9_object *api;
 HANDLE window,focus;
 uint64_t thread;
 unsigned in_scene,cull,fvf,flags,fullscreen,cursor_configured;
 uint16_t *depth;
 unsigned depth_enabled,depth_write,depth_compare;
 unsigned lighting;
 unsigned alpha_test,alpha_compare,alpha_ref,alpha_blend,source_blend,dest_blend,blend_op;
 d3d9_viewport viewport;
 d3d9_texture *bound_texture;
 unsigned sampler[14],texture_stage[7];
 uint32_t transforms[3][16];
 d3d9_surface target;
};
typedef struct {
 uint32_t width,height,format,count,samples,quality,swap;
 HANDLE window;
 uint32_t windowed,depth,depth_format,flags,refresh,interval;
} d3d9_parameters;
typedef struct {int32_t pitch;void *bits;} d3d9_locked;
typedef struct {uint32_t format,type,usage,pool,samples,quality,width,height;} d3d9_desc;
typedef struct {uint32_t width,height,refresh,format;} d3d9_display_mode;
typedef struct {
 char driver[512],description[512],device_name[32];
 uint64_t driver_version;
 uint32_t vendor_id,device_id,subsystem_id,revision;
 uint8_t identifier[16];
 uint32_t whql_level;
} d3d9_adapter_identifier;
typedef struct {
 uint32_t device_type,adapter_ordinal;
 uint32_t caps,caps2,caps3,presentation_intervals;
 uint32_t cursor_and_raster_caps[4],depth_comparisons,other_pipeline_caps[34];
 uint32_t max_primitive_count;
 uint32_t vertex_and_shader_caps[12];
 uint32_t adapters_in_group,vertex_declaration_types,simultaneous_targets;
 uint32_t advanced_caps[15];
} d3d9_caps;

_Static_assert(offsetof(d3d9_parameters,window)==32 && sizeof(d3d9_parameters)==64,"D3D9 present ABI");
_Static_assert(sizeof(d3d9_locked)==16 && sizeof(d3d9_desc)==32,"D3D9 surface ABI");
_Static_assert(sizeof(d3d9_viewport)==24,"D3D9 viewport ABI");
_Static_assert(sizeof(d3d9_adapter_identifier)==1104,"D3D9 adapter identifier ABI");
_Static_assert(sizeof(d3d9_caps)==304 && offsetof(d3d9_caps,simultaneous_targets)==240,
               "D3D9 caps ABI");

static const void *const d3d9_api_methods[17],*const d3d9_device_methods[119],
                  *const d3d9_surface_methods[17],*const d3d9_texture_methods[22];
static unsigned d3d9_texture_release(d3d9_texture *);
static unsigned d3d9_texture_addref(d3d9_texture *);
static void d3d9_texture_unbind(d3d9_device *);
static __attribute__((target("sse2"))) int d3d9_draw_textured(d3d9_device *,
                                          d3d9_screen_vertex *,const uint32_t [3][7]);
static int MS d3d9_texture_lock(d3d9_texture *,unsigned,d3d9_locked *,const win_rect144 *,unsigned);
static int MS d3d9_texture_unlock(d3d9_texture *,unsigned);
static const uint8_t d3d9_iunknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
static const uint8_t d3d9_iapi[16]={0xca,0xcb,0xbd,0x81,0xd4,0x64,0x6d,0x42,0xae,0x8d,0xad,1,0x47,0xf4,0x27,0x5c};
static const uint8_t d3d9_idevice[16]={0x96,0x3b,0x22,0xd0,0x7a,0xbf,0xfd,0x43,0x92,0xbd,0xa4,0x3b,0x0d,0x82,0xb9,0xeb};
static const uint8_t d3d9_isurface[16]={0x3a,0xaf,0xfb,0x0c,0xf6,0x9f,0x9a,0x42,0x99,0xb3,0xa2,0x79,0x6a,0xf8,0xb8,0x9b};
static const uint8_t d3d9_iresource[16]={0x5d,0xc0,0xee,0x05,0x7d,0x8f,0x62,0x43,0xb9,0x99,0xd1,0xba,0xf3,0x57,0xc7,0x04};
static const uint8_t d3d9_itexture[16]={0x27,0x12,0xc3,0x85,0xe5,0x3d,0x00,0x4f,0x9b,0x3a,0xf1,0x1a,0xc3,0x8c,0x18,0xb5};
static const uint8_t d3d9_ibasetexture[16]={0x7e,0xa8,0x0c,0x58,0x3c,0x1d,0x54,0x4d,0x99,0x1d,0xb7,0xd3,0xe3,0xc2,0x98,0xce};

static unsigned d3d9_diagnostic_count;
static int d3d9_diagnostic(const char *operation,uint64_t caller)
{
 unsigned count=__atomic_load_n(&d3d9_diagnostic_count,__ATOMIC_RELAXED);
 if(count>=16||!__atomic_compare_exchange_n(&d3d9_diagnostic_count,&count,count+1,0,
                                          __ATOMIC_RELAXED,__ATOMIC_RELAXED))return 0;
 print8("Direct3D 9 unavailable: ");print8(operation);print8(" caller=");number8(caller);
 print8(" image=");number8(pe8_main());print8("\n");
 return 1;
}

static int MS d3d9_unsupported(void){
 d3d9_diagnostic("interface method",(uintptr_t)__builtin_return_address(0));
 return D3D9_UNAVAILABLE;
}
static unsigned MS d3d9_addref(d3d9_object *object){
 if(object->vtable==d3d9_texture_methods)return d3d9_texture_addref((d3d9_texture *)object);
 return __atomic_add_fetch(&object->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS d3d9_release(d3d9_object *object)
{
 if(object->vtable==d3d9_texture_methods)return d3d9_texture_release((d3d9_texture *)object);
 unsigned refs=__atomic_sub_fetch(&object->refs,1,__ATOMIC_ACQ_REL);
 if(refs)return refs;
 if(object->vtable==d3d9_device_methods){
  d3d9_device *device=(d3d9_device *)object;
  d3d9_texture_unbind(device);
  if(device->cursor_configured){
   wui_device_cursor_request1413 request={.device=(uintptr_t)device};
   ui_call144(WUI_DEVICE_CURSOR1413,device->window,&request,WUI_DEVICE_CURSOR_RELEASE1413);
  }
  if(device->fullscreen)
   ui_call144(WUI_PRESENT_GL1413,device->window,0,WUI_FULLSCREEN_RELEASE1413);
  free8(device->depth);
  free8(device->target.pixels);
  d3d9_release(device->api);
 }else if(object->vtable==d3d9_surface_methods){
  d3d9_surface *surface=(d3d9_surface *)object;
  d3d9_device *device=surface->device;
  if(surface->texture){
   d3d9_release((d3d9_object *)surface->texture);
   return 0;
  }
  if(surface==&device->target){
   d3d9_release(&device->object);
   return 0;
  }
  free8(surface->pixels);
  d3d9_release(&device->object);
 }
 free8(object);
 return 0;
}

static unsigned MS d3d9_surface_addref(d3d9_surface *surface)
{
 unsigned refs=d3d9_addref(&surface->object);
 if(refs==1){
  if(surface->texture)d3d9_addref((d3d9_object *)surface->texture);
  else if(surface==&surface->device->target)d3d9_addref(&surface->device->object);
 }
 return refs;
}

static int MS d3d9_query(d3d9_object *object,const void *iid,void **result)
{
 if(!iid||!result)return D3D9_INVALID;
 *result=0;
 const uint8_t *own=object->vtable==d3d9_api_methods?d3d9_iapi:
                    object->vtable==d3d9_device_methods?d3d9_idevice:
                    object->vtable==d3d9_texture_methods?d3d9_itexture:d3d9_isurface;
 if(memcmp(iid,own,16)&&memcmp(iid,d3d9_iunknown,16)&&
    ((own!=d3d9_isurface&&own!=d3d9_itexture)||memcmp(iid,d3d9_iresource,16))&&
    (own!=d3d9_itexture||memcmp(iid,d3d9_ibasetexture,16)))return D3D9_NO_INTERFACE;
 if(own==d3d9_isurface)d3d9_surface_addref((d3d9_surface *)object);
 else d3d9_addref(object);
 *result=object;
 return 0;
}

static int d3d9_format(unsigned format){return format==D3D9_XRGB||format==D3D9_ARGB;}
static int d3d9_depth_value(uint32_t bits,uint16_t *out)
{
 if(bits==0x80000000u)bits=0;
 if(bits>0x3f800000u)return 0;
 unsigned exponent=bits>>23;
 if(exponent<110){*out=0;return 1;}
 unsigned shift=150-exponent;
 uint64_t scaled=(uint64_t)((bits&0x7fffffu)|0x800000u)*UINT16_MAX;
 *out=(uint16_t)((scaled+(UINT64_C(1)<<(shift-1)))>>shift);
 return 1;
}
static int d3d9_extent(unsigned width,unsigned height)
{
 return width&&height&&width<=2048&&height<=2048&&(uint64_t)width*height<=1024u*1024u;
}
static int d3d9_surface_init(d3d9_surface *surface,d3d9_device *device,unsigned width,
                              unsigned height,unsigned format,unsigned pool)
{
 uint32_t *pixels=calloc8((size_t)width*height,4);
 if(!pixels)return 0;
 *surface=(d3d9_surface){.object={d3d9_surface_methods,pool==0?0:1},
  .device=device,.pixels=pixels,.width=width,.height=height,.format=format,
  .pool=pool,.usage=pool==0?1:0};
 return 1;
}
static int d3d9_same_thread(const d3d9_device *device){return device->thread==tid142();}
static int d3d9_fullscreen_mode(d3d9_display_mode *out)
{
 wui_metrics144 metrics;
 if(!window_metrics144(&metrics)||metrics.scale!=2||!d3d9_extent(metrics.width,metrics.height))
  return 0;
 *out=(d3d9_display_mode){metrics.width,metrics.height,0,D3D9_XRGB};
 return 1;
}

static int d3d9_reject_profile(unsigned adapter,unsigned type,unsigned behavior,
                               const d3d9_parameters *p,uintptr_t caller)
{
 if(d3d9_diagnostic("CreateDevice profile",caller)){
  print8("Direct3D 9 adapter=");number8(adapter);
  print8(" type=");number8(type);print8(" behavior=");number8(behavior);
  print8(" width=");number8(p->width);print8(" height=");number8(p->height);
  print8(" format=");number8(p->format);print8(" count=");number8(p->count);
  print8(" samples=");number8(p->samples);print8(" quality=");number8(p->quality);
  print8(" swap=");number8(p->swap);print8(" windowed=");number8(p->windowed);
  print8(" depth=");number8(p->depth);print8(" depth_format=");number8(p->depth_format);
  print8(" flags=");number8(p->flags);print8(" refresh=");number8(p->refresh);
  print8(" interval=");number8(p->interval);print8("\n");
 }
 return D3D9_UNAVAILABLE;
}

static int MS d3d9_create_device(d3d9_object *api,unsigned adapter,unsigned type,HANDLE focus,
                                  unsigned flags,d3d9_parameters *parameters,d3d9_device **out)
{
 if(!parameters||!out)return D3D9_INVALID;
 *out=0;
 if(adapter||type!=1||flags!=0x20u||(parameters->depth&&parameters->depth_format!=D3D9_D16)||
    parameters->samples||parameters->quality||parameters->flags||parameters->refresh||
    (parameters->interval!=0&&parameters->interval!=1&&parameters->interval!=0x80000000u)||
    parameters->count>1||
    (parameters->swap!=D3D9_SWAP_DISCARD&&
     !(parameters->windowed&&parameters->swap==D3D9_SWAP_COPY)))
  return d3d9_reject_profile(adapter,type,flags,parameters,(uintptr_t)__builtin_return_address(0));
 HANDLE window=parameters->window?parameters->window:focus;
 win_rect144 client;
 if(!window||!f_GetClientRect(window,&client))return D3D9_INVALID;
 unsigned width=parameters->width?parameters->width:(unsigned)(client.right-client.left);
 unsigned height=parameters->height?parameters->height:(unsigned)(client.bottom-client.top);
 unsigned format=parameters->format?parameters->format:D3D9_XRGB;
 unsigned fullscreen=!parameters->windowed;
 if(fullscreen){
  d3d9_display_mode mode;
  if(!d3d9_fullscreen_mode(&mode)||width!=mode.width||height!=mode.height||format!=mode.format||
     parameters->interval==1)
   return d3d9_reject_profile(adapter,type,flags,parameters,(uintptr_t)__builtin_return_address(0));
 }
 if(!d3d9_extent(width,height)||!d3d9_format(format))return D3D9_INVALID;
 d3d9_device *device=calloc8(1,sizeof(*device));
 if(!device)return D3D9_NO_MEMORY;
 device->object=(d3d9_object){d3d9_device_methods,1};
 if(!d3d9_surface_init(&device->target,device,width,height,format,0)){free8(device);return D3D9_NO_MEMORY;}
 device->api=api;device->window=window;device->focus=focus;device->flags=flags;
 device->thread=tid142();device->cull=3;
 device->viewport=(d3d9_viewport){{0,0,width,height},0,0x3f800000u};
 device->lighting=1;
 device->source_blend=2;
 device->dest_blend=1;
 device->blend_op=1;
 device->alpha_compare=8;
 device->sampler[1]=device->sampler[2]=device->sampler[5]=device->sampler[6]=1;
 device->texture_stage[1]=4;
 device->texture_stage[2]=device->texture_stage[5]=2;
 device->texture_stage[3]=device->texture_stage[6]=1;
 device->texture_stage[4]=2;
 for(unsigned stage=0;stage<3;++stage)
  for(unsigned i=0;i<4;++i)device->transforms[stage][5*i]=0x3f800000u;
 if(parameters->depth){
  device->depth=calloc8((size_t)width*height,sizeof(*device->depth));
  if(!device->depth){free8(device->target.pixels);free8(device);return D3D9_NO_MEMORY;}
 }
 device->depth_enabled=parameters->depth!=0;
 device->depth_write=1;
 device->depth_compare=4;
 if(fullscreen&&ui_call144(WUI_PRESENT_GL1413,window,0,WUI_FULLSCREEN_ACQUIRE1413)<0){
  free8(device->depth);
  free8(device->target.pixels);
  free8(device);
  return D3D9_UNAVAILABLE;
 }
 device->fullscreen=fullscreen;
 d3d9_addref(api);
 parameters->width=width;parameters->height=height;parameters->format=format;parameters->count=1;
 *out=device;
 return 0;
}

static unsigned MS d3d9_adapter_count(d3d9_object *api){(void)api;return 1;}
static int MS d3d9_get_adapter_identifier(d3d9_object *api,unsigned adapter,unsigned flags,
                                           d3d9_adapter_identifier *out)
{
 (void)api;
 if(adapter||(flags&~2u)||!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))
  return D3D9_INVALID;
 memset(out,0,sizeof(*out));
 copy8(out->driver,"d3d9.dll",sizeof(out->driver));
 copy8(out->description,"Engacer Direct3D 9 software adapter",sizeof(out->description));
 for(unsigned i=0;i<sizeof(display_adapter148)/sizeof(display_adapter148[0]);++i)
  out->device_name[i]=(char)display_adapter148[i];
 static const uint8_t software_id[16]={0x9a,0xd3,0x04,0xa7,0x45,0x20,0x57,0x4d,
                                      0xb5,0xa3,0xdc,0xad,0x36,0x08,0xee,0xba};
 memcpy(out->identifier,software_id,sizeof(software_id));
 return 0;
}

static int MS d3d9_get_caps(d3d9_object *api,unsigned adapter,unsigned type,d3d9_caps *out)
{
 (void)api;
 if(adapter||!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 if(type!=1)return D3D9_UNAVAILABLE;
 memset(out,0,sizeof(*out));
 out->device_type=type;
 out->presentation_intervals=0x80000000u; /* Immediate software presentation. */
 out->depth_comparisons=0xffu;
 out->max_primitive_count=D3D9_MAX_PRIMITIVES;
 out->adapters_in_group=1;
 out->simultaneous_targets=1;
 return 0;
}

static int MS d3d9_device_get_caps(d3d9_device *device,d3d9_caps *out)
{
 return d3d9_get_caps(device->api,0,1,out);
}

static int d3d9_current_mode(d3d9_display_mode *out)
{
 if(!out)return D3D9_INVALID;
 wui_display_mode144 mode;
 if(ui_call144(WUI_METRICS144,0,&mode,1)<0||!mode.width||!mode.height||mode.bits_per_pixel!=32)
  return D3D9_UNAVAILABLE;
 *out=(d3d9_display_mode){mode.width,mode.height,0,D3D9_XRGB};
 return 0;
}
static unsigned MS d3d9_adapter_mode_count(d3d9_object *api,unsigned adapter,unsigned format)
{
 (void)api;
 d3d9_display_mode mode;
 return !adapter&&format==D3D9_XRGB&&d3d9_current_mode(&mode)==0;
}
static int MS d3d9_adapter_enum_mode(d3d9_object *api,unsigned adapter,unsigned format,
                                     unsigned index,d3d9_display_mode *out)
{
 (void)api;
 if(adapter||index||format!=D3D9_XRGB)return D3D9_INVALID;
 return d3d9_current_mode(out);
}
static int MS d3d9_adapter_display_mode(d3d9_object *api,unsigned adapter,d3d9_display_mode *out)
{
 (void)api;
 return adapter?D3D9_INVALID:d3d9_current_mode(out);
}
static int MS d3d9_check_device_type(d3d9_object *api,unsigned adapter,unsigned type,
                                      unsigned display,unsigned backbuffer,int windowed)
{
 (void)api;
 if(adapter)return D3D9_INVALID;
 if(type==1&&windowed&&display==D3D9_XRGB&&(!backbuffer||d3d9_format(backbuffer)))return 0;
 d3d9_display_mode mode;
 if(type==1&&!windowed&&display==D3D9_XRGB&&backbuffer==D3D9_XRGB&&
    d3d9_fullscreen_mode(&mode))return 0;
 if(d3d9_diagnostic("CheckDeviceType",(uintptr_t)__builtin_return_address(0))){
  print8("Direct3D 9 device type=");number8(type);
  print8(" display=");number8(display);
  print8(" backbuffer=");number8(backbuffer);
  print8(" windowed=");number8((unsigned)windowed);print8("\n");
 }
 return D3D9_UNAVAILABLE;
}
static int MS d3d9_check_device_format(d3d9_object *api,unsigned adapter,unsigned type,
                                      unsigned display,unsigned usage,unsigned resource,unsigned format)
{
 (void)api;
 if(adapter)return D3D9_INVALID;
 return type==1&&display==D3D9_XRGB&&usage==2&&resource==1&&format==D3D9_D16?
        0:D3D9_UNAVAILABLE;
}

static int MS d3d9_check_depth_match(d3d9_object *api,unsigned adapter,unsigned type,
                                     unsigned display,unsigned color,unsigned depth)
{
 (void)api;
 if(adapter)return D3D9_INVALID;
 return type==1&&display==D3D9_XRGB&&d3d9_format(color)&&depth==D3D9_D16?
        0:D3D9_UNAVAILABLE;
}
static HANDLE MS d3d9_adapter_monitor(d3d9_object *api,unsigned adapter)
{
 (void)api;
 d3d9_display_mode mode;
 return !adapter&&d3d9_current_mode(&mode)==0?MONITOR_HANDLE148:0;
}
static int MS d3d9_device_display_mode(d3d9_device *device,unsigned chain,d3d9_display_mode *out)
{
 (void)device;
 return chain?D3D9_INVALID:d3d9_current_mode(out);
}
static int MS d3d9_get_api(d3d9_device *device,d3d9_object **out)
{
 if(!out)return D3D9_INVALID;
 d3d9_addref(device->api);*out=device->api;return 0;
}
static int MS d3d9_cooperative(d3d9_device *device)
{
 return d3d9_same_thread(device)&&f_IsWindow(device->window)?0:D3D9_LOST;
}
static int MS d3d9_scene_begin(d3d9_device *device)
{
 if(!d3d9_same_thread(device)||device->in_scene)return D3D9_INVALID;
 if(!f_IsWindow(device->window))return D3D9_LOST;
 device->in_scene=1;
 return 0;
}
static int MS d3d9_scene_end(d3d9_device *device)
{
 if(!d3d9_same_thread(device)||!device->in_scene)return D3D9_INVALID;
 device->in_scene=0;
 return 0;
}
static int MS d3d9_set_fvf(d3d9_device *device,unsigned fvf)
{
 if(!d3d9_same_thread(device))return D3D9_INVALID;
 if(fvf!=0x44u&&fvf!=0x42u&&fvf!=0x144u){
  if(d3d9_diagnostic("SetFVF",(uintptr_t)__builtin_return_address(0))){
   print8("Direct3D 9 FVF=");number8(fvf);print8("\n");
  }
  return D3D9_INVALID;
 }
 device->fvf=fvf;
 return 0;
}
static int MS d3d9_get_fvf(d3d9_device *device,unsigned *fvf)
{
 if(!fvf)return D3D9_INVALID;
 *fvf=device->fvf;
 return 0;
}
static int MS d3d9_set_state(d3d9_device *device,unsigned state,unsigned value)
{
 if(!d3d9_same_thread(device))return D3D9_INVALID;
 switch(state){
 case 7:if(value>1||(value&&!device->depth))return D3D9_INVALID;device->depth_enabled=value;break;
 case 14:if(value>1)return D3D9_INVALID;device->depth_write=value;break;
 case 15:if(value>1)return D3D9_INVALID;device->alpha_test=value;break;
 case 19:if(value<1||value>10)return D3D9_INVALID;device->source_blend=value;break;
 case 20:if(value<1||value>10)return D3D9_INVALID;device->dest_blend=value;break;
 case 22:if(value<1||value>3)return D3D9_INVALID;device->cull=value;break;
 case 23:if(value<1||value>8)return D3D9_INVALID;device->depth_compare=value;break;
 case 24:if(value>255)return D3D9_INVALID;device->alpha_ref=value;break;
 case 25:if(value<1||value>8)return D3D9_INVALID;device->alpha_compare=value;break;
 case 27:if(value>1)return D3D9_INVALID;device->alpha_blend=value;break;
 case 137:if(value>1)return D3D9_INVALID;device->lighting=value;break;
 case 171:if(value<1||value>5)return D3D9_INVALID;device->blend_op=value;break;
 default:return D3D9_INVALID;
 }
 return 0;
}
static int MS d3d9_get_state(d3d9_device *device,unsigned state,unsigned *value)
{
 if(!value)return D3D9_INVALID;
 switch(state){
 case 7:*value=device->depth_enabled;break;
 case 14:*value=device->depth_write;break;
 case 15:*value=device->alpha_test;break;
 case 19:*value=device->source_blend;break;
 case 20:*value=device->dest_blend;break;
 case 22:*value=device->cull;break;
 case 23:*value=device->depth_compare;break;
 case 24:*value=device->alpha_ref;break;
 case 25:*value=device->alpha_compare;break;
 case 27:*value=device->alpha_blend;break;
 case 137:*value=device->lighting;break;
 case 171:*value=device->blend_op;break;
 default:return D3D9_INVALID;
 }
 return 0;
}

static int MS d3d9_clear(d3d9_device *device,unsigned count,const win_rect144 *rect,
                         unsigned flags,uint32_t color,uint32_t depth,unsigned stencil)
{
 (void)stencil;
 if(!d3d9_same_thread(device)||!flags||(flags&~3u)||count>4096||
    (count&&(!rect||sys8(W8_SYS_ACCESS,(uintptr_t)rect,count*sizeof(*rect),1,0,0))))
  return D3D9_INVALID;
 uint16_t depth_value=0;
 if((flags&2)&&(!device->depth||!d3d9_depth_value(depth,&depth_value)))return D3D9_INVALID;
 d3d9_surface *target=&device->target;
 if(target->format==D3D9_XRGB)color|=0xff000000u;
 d3d9_raster_clip vp=device->viewport.rectangle;
 unsigned right=vp.x+vp.width,bottom=vp.y+vp.height;
 win_rect144 all={(int)vp.x,(int)vp.y,
                  (int)(right<target->width?right:target->width),
                  (int)(bottom<target->height?bottom:target->height)};
 if(!count){count=1;rect=&all;}
 for(unsigned i=0;i<count;++i){
  int left=rect[i].left>all.left?rect[i].left:all.left;
  int top=rect[i].top>all.top?rect[i].top:all.top;
  int right=rect[i].right<all.right?rect[i].right:all.right;
  int bottom=rect[i].bottom<all.bottom?rect[i].bottom:all.bottom;
  if(left>=right||top>=bottom)continue;
  for(int y=top;y<bottom;++y)
   for(int x=left;x<right;++x){
    unsigned index=(unsigned)y*target->width+(unsigned)x;
    if(flags&1)target->pixels[index]=color;
    if(flags&2)device->depth[index]=depth_value;
   }
 }
 return 0;
}

static int d3d9_rasterize(d3d9_device *device,d3d9_screen_vertex a,
                          d3d9_screen_vertex b,d3d9_screen_vertex c,
                          d3d9_fragment fragment,const void *context)
{
 const d3d9_surface *target=&device->target;
 d3d9_raster_state state={.clip=&device->viewport.rectangle,.fragment=fragment,.context=context,
  .cull=device->cull,.depth=device->depth_enabled?device->depth:0,
  .depth_compare=device->depth_compare,.depth_write=device->depth_write,
  .alpha_compare=device->alpha_test?device->alpha_compare:0,.alpha_ref=device->alpha_ref,
  .blend_op=device->alpha_blend?device->blend_op:0,.source_blend=device->source_blend,
  .dest_blend=device->dest_blend,.opaque=target->format==D3D9_XRGB};
 return d3d9_triangle(target->pixels,target->width,target->height,a,b,c,&state);
}

#include "d3d9-transform.inc"

static int d3d9_invalid_draw(const d3d9_device *device,unsigned primitive,unsigned stride,
                             const char *reason,uintptr_t caller)
{
 if(d3d9_diagnostic(reason,caller)){
  print8("Direct3D 9 FVF=");number8(device->fvf);
  print8(" primitive=");number8(primitive);
  print8(" stride=");number8(stride);print8("\n");
 }
 return D3D9_INVALID;
}

static unsigned d3d9_triangle_vertex(unsigned primitive,unsigned triangle,unsigned corner)
{
 if(primitive==4)return triangle*3+corner;
 if(primitive==6)return corner?triangle+corner:0;
 /* A strip flips the first two vertices on each odd triangle. */
 return triangle+(corner<2?corner^(triangle&1u):corner);
}

/* The Windows ABI preserves XMM6–XMM15 across calls into the SSE raster path. */
static int MS __attribute__((target("sse2"))) d3d9_draw_up(d3d9_device *device,unsigned primitive,unsigned count,
                            const uint8_t *stream,unsigned stride)
{
 unsigned xyz=device->fvf==0x42u,textured=device->fvf==0x144u;
 unsigned vertex_bytes=xyz?16:textured?28:20;
 uintptr_t caller=(uintptr_t)__builtin_return_address(0);
 if(!d3d9_same_thread(device)||!device->in_scene||
    (xyz?device->lighting:(!textured&&device->fvf!=0x44u))||
    primitive<4||primitive>6||count>D3D9_MAX_PRIMITIVES||stride<vertex_bytes||stride>2048||!stream)
  return d3d9_invalid_draw(device,primitive,stride,"DrawPrimitiveUP state",caller);
 if(!count)return 0;
 unsigned vertex_count=primitive==4?count*3:count+2;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)stream,(uint64_t)(vertex_count-1)*stride+vertex_bytes,1,0,0))
  return d3d9_invalid_draw(device,primitive,stride,"DrawPrimitiveUP stream",caller);
 for(unsigned i=0;i<count;++i){
  const uint8_t *corners[3];
  for(unsigned j=0;j<3;++j)corners[j]=stream+d3d9_triangle_vertex(primitive,i,j)*stride;
  if(xyz){
   if(!d3d9_draw_xyz(device,corners))return D3D9_INVALID;
   continue;
  }
  d3d9_screen_vertex vertices[3]={0};
  uint32_t input[3][7];
  for(unsigned j=0;j<3;++j){
   uint32_t *words=input[j];
   memcpy(words,corners[j],vertex_bytes);
   if(!d3d9_screen_coord(words[0],&vertices[j].x)||
      !d3d9_screen_coord(words[1],&vertices[j].y)||
      !d3d9_depth_value(words[2],&vertices[j].depth)||
      (words[3]&0x80000000u)||!words[3]||words[3]>=0x7f800000u)return D3D9_INVALID;
   vertices[j].color=words[4];
  }
  if(textured&&device->bound_texture&&device->texture_stage[1]!=1){
   if(!d3d9_draw_textured(device,vertices,input))return D3D9_INVALID;
   continue;
  }
  if(!d3d9_rasterize(device,vertices[0],vertices[1],vertices[2],0,0))return D3D9_INVALID;
 }
 return 0;
}

static int MS d3d9_get_target(d3d9_device *device,unsigned index,d3d9_surface **out)
{
 if(index||!out)return D3D9_INVALID;
 d3d9_surface_addref(&device->target);
 *out=&device->target;
 return 0;
}
static int MS d3d9_get_backbuffer(d3d9_device *device,unsigned chain,unsigned index,
                                   unsigned type,d3d9_surface **out)
{
 return chain||type?D3D9_INVALID:d3d9_get_target(device,index,out);
}
static int MS d3d9_create_offscreen(d3d9_device *device,unsigned width,unsigned height,
                                    unsigned format,unsigned pool,d3d9_surface **out,HANDLE *shared)
{
 if(!out)return D3D9_INVALID;
 *out=0;
 if(!d3d9_same_thread(device)||pool!=2||shared||!d3d9_extent(width,height)||!d3d9_format(format))
  return D3D9_INVALID;
 d3d9_surface *surface=calloc8(1,sizeof(*surface));
 if(!surface)return D3D9_NO_MEMORY;
 if(!d3d9_surface_init(surface,device,width,height,format,pool)){free8(surface);return D3D9_NO_MEMORY;}
 d3d9_addref(&device->object);
 *out=surface;
 return 0;
}
static int MS d3d9_read_target(d3d9_device *device,d3d9_surface *from,d3d9_surface *to)
{
 if(!d3d9_same_thread(device)||from!=&device->target||!to||to->object.vtable!=d3d9_surface_methods||
    to->device!=device||to->pool!=2||to->texture||to->locked||from->width!=to->width||
    from->height!=to->height||from->format!=to->format)return D3D9_INVALID;
 memcpy(to->pixels,from->pixels,(size_t)from->width*from->height*4);
 return 0;
}
static int MS d3d9_lock_surface(d3d9_surface *surface,d3d9_locked *out,const win_rect144 *in,unsigned flags)
{
 if(surface->texture)return d3d9_texture_lock(surface->texture,surface->level,out,in,flags);
 if(!d3d9_same_thread(surface->device)||surface->pool!=2||!out||surface->locked||(flags&~0x810u))
  return D3D9_INVALID;
 unsigned x=0,y=0;
 if(in){
  if(in->left<0||in->top<0||in->right<=in->left||in->bottom<=in->top||
     (unsigned)in->right>surface->width||(unsigned)in->bottom>surface->height)return D3D9_INVALID;
  x=(unsigned)in->left;y=(unsigned)in->top;
 }
 out->bits=surface->pixels+(size_t)y*surface->width+x;
 out->pitch=(int32_t)(surface->width*4);
 surface->locked=1;
 return 0;
}
static int MS d3d9_unlock_surface(d3d9_surface *surface)
{
 if(surface->texture)return d3d9_texture_unlock(surface->texture,surface->level);
 if(!d3d9_same_thread(surface->device)||!surface->locked)return D3D9_INVALID;
 surface->locked=0;
 return 0;
}
static int MS d3d9_surface_desc(d3d9_surface *surface,d3d9_desc *desc)
{
 if(!desc)return D3D9_INVALID;
 *desc=(d3d9_desc){surface->format,1,surface->usage,surface->pool,0,0,surface->width,surface->height};
 return 0;
}
static unsigned MS d3d9_surface_type(d3d9_surface *surface){(void)surface;return 1;}
static int MS d3d9_surface_container(d3d9_surface *surface,const void *iid,void **out)
{
 if(!iid||!out||sys8(W8_SYS_ACCESS,(uintptr_t)iid,16,1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 *out=0;
 if(!surface->texture)return D3D9_NO_INTERFACE;
 return d3d9_query((d3d9_object *)surface->texture,iid,out);
}
static int MS d3d9_surface_device(d3d9_surface *surface,d3d9_device **out)
{
 if(!out)return D3D9_INVALID;
 *out=surface->device;d3d9_addref(&surface->device->object);return 0;
}
static int MS d3d9_present(d3d9_device *device,const void *source,const void *target,HANDLE override,
                           const void *dirty)
{
 if(!d3d9_same_thread(device)||device->in_scene||source||target||dirty||
    (override&&override!=device->window))return D3D9_INVALID;
 const d3d9_surface *surface=&device->target;
 uint32_t *opaque=0;
 if(surface->format==D3D9_ARGB){
  size_t count=(size_t)surface->width*surface->height;
  opaque=alloc8(count*4);
  if(!opaque)return D3D9_NO_MEMORY;
  for(size_t i=0;i<count;++i)opaque[i]=surface->pixels[i]|0xff000000u;
 }
 wui_image_request148 image={.pixels=(uintptr_t)(opaque?opaque:surface->pixels),.width=surface->width,
  .height=surface->height,.stride=(int32_t)(surface->width*4),.format=2,
  .clip_width=(int)surface->width,.clip_height=(int)surface->height};
 /* The compositor copies the image, so COPY keeps the same backbuffer contents. */
 int64_t status=ui_call144(WUI_PRESENT_GL1413,device->window,&image,
                           device->fullscreen?WUI_FULLSCREEN_PRESENT1413:0);
 if(opaque)free8(opaque);
 return status==0?0:status==-8||status==-1816?D3D9_NO_MEMORY:D3D9_LOST;
}

static int MS d3d9_set_cursor_properties(d3d9_device *device,unsigned hot_x,unsigned hot_y,
                                        d3d9_surface *surface)
{
 if(!d3d9_same_thread(device)||!surface||surface->object.vtable!=d3d9_surface_methods||
    surface->device!=device||surface->width!=WUI_DEVICE_CURSOR_SIDE1413||
    surface->height!=WUI_DEVICE_CURSOR_SIDE1413||surface->format!=D3D9_ARGB||
    surface->locked||hot_x>=surface->width||hot_y>=surface->height)return D3D9_INVALID;
 wui_device_cursor_request1413 request={.device=(uintptr_t)device,.pixels=(uintptr_t)surface->pixels,
                                       .hot_x=hot_x,.hot_y=hot_y};
 int64_t result=ui_call144(WUI_DEVICE_CURSOR1413,device->window,&request,WUI_DEVICE_CURSOR_IMAGE1413);
 if(result<0)return result==-8?D3D9_NO_MEMORY:D3D9_INVALID;
 device->cursor_configured=1;
 return 0;
}

static void MS d3d9_set_cursor_position(d3d9_device *device,int x,int y,unsigned flags)
{
 if(!device->cursor_configured||!d3d9_same_thread(device)||(flags&~1u))return;
 wui_device_cursor_request1413 request={.device=(uintptr_t)device,.x=x,.y=y};
 ui_call144(WUI_DEVICE_CURSOR1413,device->window,&request,WUI_DEVICE_CURSOR_MOVE1413);
}

static int MS d3d9_show_cursor(d3d9_device *device,int visible)
{
 if(!device->cursor_configured||!d3d9_same_thread(device))return 0;
 wui_device_cursor_request1413 request={.device=(uintptr_t)device,.x=visible!=0};
 return ui_call144(WUI_DEVICE_CURSOR1413,device->window,&request,WUI_DEVICE_CURSOR_SHOW1413)==1;
}

static unsigned MS d3d9_one_chain(d3d9_device *device){(void)device;return 1;}
static unsigned MS d3d9_available_texture_memory(d3d9_device *device){
 (void)device;
 /* Software textures use the process heap. This is a coarse allocation estimate. */
 const size_t mib=1024u*1024u;
 return (unsigned)(((process_heap_available8()+mib/2)/mib)*mib);
}
static unsigned MS d3d9_no_memory_query(d3d9_device *device){(void)device;return 0;}
static int MS d3d9_software_vertex_processing(d3d9_device *device){return device->flags==0x20u;}
static void MS d3d9_surface_preload(d3d9_surface *surface){(void)surface; /* System RAM is already resident on access. */}
static NORETURN void MS d3d9_unsupported_void(void){fail8("The Direct3D 9 method is unavailable in this software profile.");}
static float MS __attribute__((target("sse2"))) d3d9_no_npatch(d3d9_device *device){(void)device;return 0.0f;}

#include "d3d9-texture.inc"
#include "d3d9-sampler.inc"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winitializer-overrides"
static const void *const d3d9_api_methods[17]={
 [0 ... 16]=d3d9_unsupported,[0]=d3d9_query,[1]=d3d9_addref,[2]=d3d9_release,
 [4]=d3d9_adapter_count,[5]=d3d9_get_adapter_identifier,[6]=d3d9_adapter_mode_count,
 [7]=d3d9_adapter_enum_mode,[8]=d3d9_adapter_display_mode,[9]=d3d9_check_device_type,
 [10]=d3d9_check_device_format,[12]=d3d9_check_depth_match,
 [14]=d3d9_get_caps,[15]=d3d9_adapter_monitor,
 [16]=d3d9_create_device
};
static const void *const d3d9_device_methods[119]={
 [0 ... 118]=d3d9_unsupported,[0]=d3d9_query,[1]=d3d9_addref,[2]=d3d9_release,
 [3]=d3d9_cooperative,[4]=d3d9_available_texture_memory,[6]=d3d9_get_api,[7]=d3d9_device_get_caps,
 [8]=d3d9_device_display_mode,
 [10]=d3d9_set_cursor_properties,[11]=d3d9_set_cursor_position,[12]=d3d9_show_cursor,[15]=d3d9_one_chain,
 [17]=d3d9_present,[18]=d3d9_get_backbuffer,[21]=d3d9_unsupported_void,[22]=d3d9_unsupported_void,
 [23]=d3d9_create_texture,[30]=d3d9_update_surface,[31]=d3d9_update_texture,
 [32]=d3d9_read_target,[36]=d3d9_create_offscreen,[38]=d3d9_get_target,
 [41]=d3d9_scene_begin,[42]=d3d9_scene_end,[43]=d3d9_clear,[44]=d3d9_set_transform,
 [45]=d3d9_get_transform,[47]=d3d9_set_viewport,[48]=d3d9_get_viewport,[57]=d3d9_set_state,
 [58]=d3d9_get_state,[64]=d3d9_get_texture,[65]=d3d9_set_texture,
 [66]=d3d9_get_stage,[67]=d3d9_set_stage,[68]=d3d9_get_sampler,[69]=d3d9_set_sampler,
 [78]=d3d9_software_vertex_processing,[80]=d3d9_no_npatch,
 [83]=d3d9_draw_up,[89]=d3d9_set_fvf,[90]=d3d9_get_fvf
};
static const void *const d3d9_surface_methods[17]={
 [0 ... 16]=d3d9_unsupported,[0]=d3d9_query,[1]=d3d9_surface_addref,[2]=d3d9_release,
 [3]=d3d9_surface_device,[7]=d3d9_no_memory_query,[8]=d3d9_no_memory_query,
 [9]=d3d9_surface_preload,[10]=d3d9_surface_type,[11]=d3d9_surface_container,[12]=d3d9_surface_desc,
 [13]=d3d9_lock_surface,[14]=d3d9_unlock_surface
};
static const void *const d3d9_texture_methods[22]={
 [0 ... 21]=d3d9_unsupported,[0]=d3d9_query,[1]=d3d9_addref,[2]=d3d9_release,
 [3]=d3d9_texture_device,[7]=d3d9_no_memory_query,[8]=d3d9_no_memory_query,
 [9]=d3d9_unsupported_void,[10]=d3d9_texture_type,[11]=d3d9_no_memory_query,
 [12]=d3d9_no_memory_query,[13]=d3d9_texture_levels,[14]=d3d9_texture_set_filter,
 [15]=d3d9_texture_filter,[16]=d3d9_texture_generate,[17]=d3d9_texture_desc,
 [18]=d3d9_texture_surface,[19]=d3d9_texture_lock,[20]=d3d9_texture_unlock
};
#pragma clang diagnostic pop

static d3d9_object *MS f_Direct3DCreate9(unsigned sdk)
{
 if(sdk!=32u){
  d3d9_diagnostic("SDK version",(uintptr_t)__builtin_return_address(0));
  return 0;
 }
 d3d9_object *api=alloc8(sizeof(*api));
 if(api)*api=(d3d9_object){d3d9_api_methods,1};
 return api;
}
