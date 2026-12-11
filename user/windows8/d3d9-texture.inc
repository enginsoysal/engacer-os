#include "d3d9-mipmap.h"

#define D3D9_AUTOGEN_MIPMAP 0x400u
#define D3D9_MAX_MIP_LEVELS 12u

typedef struct {
 size_t offset;
 unsigned width,height,locked;
} d3d9_mip_level;

struct d3d9_texture {
 d3d9_object object;
 d3d9_device *device;
 uint32_t *pixels;
 unsigned format,pool,usage,levels,filter,bound;
 d3d9_mip_level mip[D3D9_MAX_MIP_LEVELS];
 d3d9_surface surface[D3D9_MAX_MIP_LEVELS];
};

static lock142 d3d9_texture_refs;

static void d3d9_texture_free(d3d9_texture *texture)
{
 free8(texture->pixels);
 free8(texture);
}

/* Bound textures stay allocated. Only external references keep the device alive. */
static unsigned d3d9_texture_addref(d3d9_texture *texture)
{
 lock_enter142(&d3d9_texture_refs);
 unsigned refs=++texture->object.refs;
 if(refs==1)d3d9_addref(&texture->device->object);
 unsigned visible=refs+texture->bound;
 lock_leave142(&d3d9_texture_refs);
 return visible;
}

static unsigned d3d9_texture_release(d3d9_texture *texture)
{
 lock_enter142(&d3d9_texture_refs);
 d3d9_device *device=texture->device;
 unsigned refs=--texture->object.refs,visible=refs+texture->bound;
 lock_leave142(&d3d9_texture_refs);
 if(!visible)d3d9_texture_free(texture);
 if(!refs)d3d9_release(&device->object);
 return visible;
}

static void d3d9_texture_unbind(d3d9_device *device)
{
 lock_enter142(&d3d9_texture_refs);
 d3d9_texture *old=device->bound_texture;
 device->bound_texture=0;
 unsigned destroy=0;
 if(old){old->bound=0;destroy=!old->object.refs;}
 lock_leave142(&d3d9_texture_refs);
 if(destroy)d3d9_texture_free(old);
}

static int MS d3d9_create_texture(d3d9_device *device,unsigned width,unsigned height,
                unsigned levels,unsigned usage,unsigned format,unsigned pool,
                d3d9_texture **out,HANDLE *shared)
{
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 *out=0;
 if(!d3d9_same_thread(device)||shared||!d3d9_extent(width,height)||!d3d9_format(format)||
    (pool!=0&&pool!=2)||(usage&&usage!=D3D9_AUTOGEN_MIPMAP)||
    (usage&&(pool!=0||levels>1)))return D3D9_INVALID;
 d3d9_mip_level mip[D3D9_MAX_MIP_LEVELS];
 size_t pixels=0;
 unsigned count=0;
 for(;;){
  mip[count++]=(d3d9_mip_level){pixels,width,height,0};
  pixels+=(size_t)width*height;
  if((!usage&&count==levels)||(width==1&&height==1))break;
  width=d3d9_mip_extent(width);
  height=d3d9_mip_extent(height);
 }
 if(!usage&&levels>count)return D3D9_INVALID;
 d3d9_texture *texture=calloc8(1,sizeof(*texture));
 if(!texture)return D3D9_NO_MEMORY;
 texture->pixels=calloc8(pixels,sizeof(*texture->pixels));
 if(!texture->pixels){free8(texture);return D3D9_NO_MEMORY;}
 texture->object=(d3d9_object){d3d9_texture_methods,1};
 texture->device=device;
 texture->format=format;
 texture->pool=pool;
 texture->usage=usage;
 texture->levels=count;
 texture->filter=2;
 memcpy(texture->mip,mip,count*sizeof(*mip));
 unsigned exposed=usage?1:count;
 for(unsigned i=0;i<exposed;++i)
  texture->surface[i]=(d3d9_surface){
   .object={d3d9_surface_methods,0},.device=device,.texture=texture,.level=i,
   .pixels=texture->pixels+mip[i].offset,.width=mip[i].width,.height=mip[i].height,
   .format=format,.pool=pool,.usage=usage
  };
 d3d9_addref(&device->object);
 *out=texture;
 return 0;
}

static unsigned MS d3d9_texture_levels(d3d9_texture *texture){return texture->usage?1:texture->levels;}
static unsigned MS d3d9_texture_type(d3d9_texture *texture){(void)texture;return 3;}
static unsigned MS d3d9_texture_filter(d3d9_texture *texture){return texture->usage?texture->filter:0;}

static void MS d3d9_texture_generate(d3d9_texture *texture)
{
 if(!texture->usage||!d3d9_same_thread(texture->device))return;
 for(unsigned i=1;i<texture->levels;++i){
  const d3d9_mip_level *source=&texture->mip[i-1];
  d3d9_mip_downsample(texture->pixels+source->offset,source->width,source->height,
                       texture->pixels+texture->mip[i].offset,texture->filter);
 }
}

static int MS d3d9_texture_set_filter(d3d9_texture *texture,unsigned filter)
{
 if(!d3d9_same_thread(texture->device))return D3D9_INVALID;
 if(!texture->usage)return 0;
 if(filter!=1&&filter!=2)return D3D9_INVALID;
 texture->filter=filter;
 d3d9_texture_generate(texture);
 return 0;
}

static int MS d3d9_texture_device(d3d9_texture *texture,d3d9_device **out)
{
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 *out=texture->device;
 d3d9_addref(&texture->device->object);
 return 0;
}

static int MS d3d9_texture_desc(d3d9_texture *texture,unsigned level,d3d9_desc *desc)
{
 if(level>=d3d9_texture_levels(texture)||!desc||
    sys8(W8_SYS_ACCESS,(uintptr_t)desc,sizeof(*desc),2,0,0))return D3D9_INVALID;
 const d3d9_mip_level *mip=&texture->mip[level];
 *desc=(d3d9_desc){texture->format,1,texture->usage,texture->pool,0,0,mip->width,mip->height};
 return 0;
}
static int MS d3d9_texture_surface(d3d9_texture *texture,unsigned level,d3d9_surface **out)
{
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 *out=0;
 if(!d3d9_same_thread(texture->device)||level>=d3d9_texture_levels(texture))return D3D9_INVALID;
 *out=&texture->surface[level];
 d3d9_surface_addref(*out);
 return 0;
}

static int MS d3d9_texture_lock(d3d9_texture *texture,unsigned level,d3d9_locked *out,
                                const win_rect144 *rect,unsigned flags)
{
 if(!d3d9_same_thread(texture->device)||level>=texture->levels||texture->pool!=2||
    !out||(flags&~0x10u)||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return D3D9_INVALID;
 d3d9_mip_level *mip=&texture->mip[level];
 if(mip->locked)return D3D9_INVALID;
 unsigned x=0,y=0;
 if(rect){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)rect,sizeof(*rect),1,0,0)||
     rect->left<0||rect->top<0||rect->right<=rect->left||rect->bottom<=rect->top||
     (unsigned)rect->right>mip->width||(unsigned)rect->bottom>mip->height)return D3D9_INVALID;
  x=(unsigned)rect->left;y=(unsigned)rect->top;
 }
 *out=(d3d9_locked){(int32_t)(mip->width*4),texture->pixels+mip->offset+y*mip->width+x};
 mip->locked=1;
 return 0;
}

static int MS d3d9_texture_unlock(d3d9_texture *texture,unsigned level)
{
 if(!d3d9_same_thread(texture->device)||level>=texture->levels||!texture->mip[level].locked)
  return D3D9_INVALID;
 texture->mip[level].locked=0;
 return 0;
}

static int MS d3d9_update_texture(d3d9_device *device,d3d9_texture *from,d3d9_texture *to)
{
 if(!d3d9_same_thread(device)||!from||!to||
    from->object.vtable!=d3d9_texture_methods||to->object.vtable!=d3d9_texture_methods||
    from->device!=device||to->device!=device||from->pool!=2||to->pool||
    from->format!=to->format||(!to->usage&&from->levels!=to->levels))return D3D9_INVALID;
 unsigned count=to->usage?1:to->levels;
 for(unsigned i=0;i<count;++i){
  const d3d9_mip_level *a=&from->mip[i],*b=&to->mip[i];
  if(a->locked||a->width!=b->width||a->height!=b->height)return D3D9_INVALID;
 }
 for(unsigned i=0;i<count;++i){
  const d3d9_mip_level *a=&from->mip[i],*b=&to->mip[i];
  memcpy(to->pixels+b->offset,from->pixels+a->offset,(size_t)a->width*a->height*4);
 }
 d3d9_texture_generate(to);
 return 0;
}

typedef struct {int32_t x,y;} d3d9_point;
static int MS d3d9_update_surface(d3d9_device *device,d3d9_surface *from,const win_rect144 *region,
                                 d3d9_surface *to,const d3d9_point *destination)
{
 if(!d3d9_same_thread(device)||!from||!to||
    from->object.vtable!=d3d9_surface_methods||to->object.vtable!=d3d9_surface_methods||
    from->device!=device||to->device!=device||from->pool!=2||to->pool!=0||
    from->format!=to->format||
    (from->texture?from->texture->mip[from->level].locked:from->locked))
  return D3D9_INVALID;
 win_rect144 rect={0,0,(int)from->width,(int)from->height};
 d3d9_point point={0};
 if(region){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)region,sizeof(rect),1,0,0))return D3D9_INVALID;
  rect=*region;
 }
 if(destination){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)destination,sizeof(point),1,0,0))return D3D9_INVALID;
  point=*destination;
 }
 if(rect.left<0||rect.top<0||rect.right<=rect.left||rect.bottom<=rect.top||
    (unsigned)rect.right>from->width||(unsigned)rect.bottom>from->height||
    point.x<0||point.y<0)return D3D9_INVALID;
 unsigned width=(unsigned)(rect.right-rect.left),height=(unsigned)(rect.bottom-rect.top);
 if((unsigned)point.x+width>to->width||(unsigned)point.y+height>to->height)return D3D9_INVALID;
 for(unsigned row=0;row<height;++row){
  const uint32_t *src=from->pixels+((unsigned)rect.top+row)*from->width+(unsigned)rect.left;
  uint32_t *dst=to->pixels+((unsigned)point.y+row)*to->width+(unsigned)point.x;
  memcpy(dst,src,width*4);
 }
 if(to->texture&&to->level==0)d3d9_texture_generate(to->texture);
 return 0;
}
