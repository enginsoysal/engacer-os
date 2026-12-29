/* Lazy process-private image objects; copied image-list pixels survive source destruction. */
#include "dib-core144.h"
typedef struct image_object144 {struct image_object144*next;uint64_t handle,resource;unsigned kind,width,height,shared,count,capacity,grow,background;uint32_t*pixels;uint32_t**items;
#ifdef ENGINE_M14
 HANDLE selected_dc;
 unsigned delete_pending;
#endif
} image_object144;
#ifndef ENGINE_M14
_Static_assert(sizeof(image_object144)==72,"Image background reuses metadata padding");
#endif
#ifdef ENGINE_M14
#define SHIELD_RESOURCE148 UINT64_C(0x534849454c443134)
static uint32_t*shield_pixels148;static unsigned shield_refs148;
#endif
static image_object144*images144;static unsigned image_count144,image_sequence144;static size_t image_bytes144;static lock142 image_lock144;
#define IMAGE_BYTES144 (16u*1024*1024)
static image_object144 *image_find144(HANDLE handle,unsigned kind){for(image_object144*p=images144;p;p=p->next)if(p->handle==handle&&(!kind||p->kind==kind))return p;last8(6);return 0;}
static unsigned image_size145(HANDLE handle,unsigned kind,unsigned*width,unsigned*height){lock_enter142(&image_lock144);image_object144*p=image_find144(handle,kind);unsigned found=p!=0;if(p){*width=p->width;*height=p->height;}lock_leave142(&image_lock144);return found;}
static void*image_memory144(size_t bytes){if(bytes>IMAGE_BYTES144-image_bytes144){last8(8);return 0;}void*p=calloc8(1,bytes);if(!p){last8(8);return 0;}image_bytes144+=bytes;return p;}
static void image_free144(void*p,size_t bytes){if(p){free8(p);image_bytes144-=bytes;}}
static image_object144 *image_new144(unsigned kind,unsigned width,unsigned height){if(image_count144==256||image_sequence144==0xfffffff){last8(1816);return 0;}image_object144*p=image_memory144(sizeof(*p));if(!p)return 0;p->handle=UINT64_C(0x60000000)|++image_sequence144;p->kind=kind;p->width=width;p->height=height;p->next=images144;images144=p;++image_count144;return p;}
static void image_destroy144(image_object144*p){image_object144**link=&images144;while(*link&&*link!=p)link=&(*link)->next;if(!*link)return;*link=p->next;size_t bytes=(size_t)p->width*p->height*4;
#ifdef ENGINE_M14
 if(p->kind==1&&p->resource==SHIELD_RESOURCE148){if(shield_refs148&&!--shield_refs148){image_free144(shield_pixels148,16*16*4);shield_pixels148=0;}}else{
#endif
 image_free144(p->pixels,bytes);
#ifdef ENGINE_M14
 }
#endif
 for(unsigned i=0;i<p->count;++i)image_free144(p->items[i],bytes);image_free144(p->items,(size_t)p->capacity*sizeof(void*));image_free144(p,sizeof(*p));--image_count144;}
static HANDLE image_load_dib144(HANDLE resource,const void*data,unsigned bytes,unsigned kind,unsigned target_w,unsigned target_h,unsigned shared){
 dib_info144 info;unsigned error=dib_info_read144(data,bytes,kind==1,&info);if(error){last8(error);return 0;}if(!target_w)target_w=info.width;if(!target_h)target_h=info.height;if(target_w>4096||target_h>4096||(uint64_t)target_w*target_h>IMAGE_BYTES144/4){last8(8);return 0;}
 lock_enter142(&image_lock144);if(shared)for(image_object144*p=images144;p;p=p->next)if(p->shared&&p->resource==resource&&p->kind==kind&&p->width==target_w&&p->height==target_h){HANDLE found=p->handle;lock_leave142(&image_lock144);return found;}
 size_t source_bytes=(size_t)info.width*info.height*4;uint32_t*decoded=image_memory144(source_bytes);if(!decoded){lock_leave142(&image_lock144);return 0;}error=dib_decode144(data,bytes,kind==1,decoded,info.width*info.height);if(error){image_free144(decoded,source_bytes);lock_leave142(&image_lock144);last8(error);return 0;}
 image_object144*p=image_new144(kind,target_w,target_h);if(!p){image_free144(decoded,source_bytes);lock_leave142(&image_lock144);return 0;}
 if(target_w==info.width&&target_h==info.height)p->pixels=decoded;
 else{p->pixels=image_memory144((size_t)target_w*target_h*4);if(!p->pixels){image_destroy144(p);image_free144(decoded,source_bytes);lock_leave142(&image_lock144);return 0;}for(unsigned y=0;y<target_h;++y)for(unsigned x=0;x<target_w;++x)p->pixels[y*target_w+x]=decoded[(uint64_t)y*info.height/target_h*info.width+(uint64_t)x*info.width/target_w];image_free144(decoded,source_bytes);}
 p->resource=resource;p->shared=shared;HANDLE result=p->handle;lock_leave142(&image_lock144);return result;
}
static HANDLE icon_load144(HANDLE module,const WCHAR*name,unsigned width,unsigned height,unsigned shared){
 unsigned error;HANDLE group=pe8_find_resource(module,(const WCHAR*)(uintptr_t)14,name,0x409,0,&error);if(error){last8(error);return 0;}const void*raw;unsigned bytes;error=pe8_resource_data(module,group,&raw,&bytes);if(error){last8(error);return 0;}const uint8_t*data=raw;if(bytes<6||resource_u16_144(data)||resource_u16_144(data+2)!=1){last8(193);return 0;}unsigned count=resource_u16_144(data+4);if(!count||count>256||!resource_span144(6,(uint64_t)count*14,bytes)){last8(193);return 0;}
 /* Unspecified dimensions use the first resource's actual size, not SM_CXICON. */
 if(!width)width=data[6]?data[6]:256;if(!height)height=data[7]?data[7]:256;unsigned chosen=0,best=UINT32_MAX;
 for(unsigned i=0;i<count;++i){const uint8_t*entry=data+6+i*14;unsigned w=entry[0]?entry[0]:256,h=entry[1]?entry[1]:256;unsigned distance=(w>width?w-width:width-w)+(h>height?h-height:height-h);unsigned score=distance*64+(32u-(resource_u16_144(entry+6)>32?32:resource_u16_144(entry+6)));if(score<best){best=score;chosen=i;}}
 unsigned id=resource_u16_144(data+6+chosen*14+12);HANDLE icon=pe8_find_resource(module,(const WCHAR*)(uintptr_t)3,(const WCHAR*)(uintptr_t)id,0x409,0,&error);if(error){last8(error);return 0;}error=pe8_resource_data(module,icon,&raw,&bytes);if(error){last8(error);return 0;}return image_load_dib144(icon,raw,bytes,1,width,height,shared);
}
static HANDLE MS f_LoadIconW(HANDLE module,const WCHAR*name){return icon_load144(module,name,32,32,1);}
static HANDLE MS f_LoadBitmapW(HANDLE module,const WCHAR*name){unsigned error;HANDLE resource=pe8_find_resource(module,(const WCHAR*)(uintptr_t)2,name,0x409,0,&error);if(error){last8(error);return 0;}const void*data;unsigned bytes;error=pe8_resource_data(module,resource,&data,&bytes);if(error){last8(error);return 0;}return image_load_dib144(resource,data,bytes,2,0,0,0);}
static HANDLE MS f_LoadImageW(HANDLE module,const WCHAR*name,unsigned type,int width,int height,unsigned flags){if(width<0||height<0||(flags&~0x8040u)){last8(50);return 0;}if(type==1){if(flags&0x40){if(!width)width=32;if(!height)height=32;}return icon_load144(module,name,(unsigned)width,(unsigned)height,(flags&0x8000)!=0);}if(!type&&!width&&!height&&!flags)return f_LoadBitmapW(module,name);last8(50);return 0;}
static int MS f_DestroyIcon(HANDLE handle){lock_enter142(&image_lock144);image_object144*p=image_find144(handle,1);if(!p||p->shared){lock_leave142(&image_lock144);if(p)last8(87);return 0;}image_destroy144(p);lock_leave142(&image_lock144);return 1;}
/* Solid RGB brushes have the same lifetime and per-process handle
 * namespace as other GDI objects. They do not own a bitmap. */
static HANDLE MS f_CreateSolidBrush(uint32_t color){
 if(color&0xff000000u){last8(50);return 0;}
 lock_enter142(&image_lock144);
 image_object144 *brush=image_new144(4,0,0);
 if(brush)brush->background=color;
 HANDLE result=brush?brush->handle:0;
 lock_leave142(&image_lock144);
 return result;
}
static HANDLE MS f_CreateBrushIndirect(const unsigned *brush){
 if(!brush){last8(87);return 0;}
 if(brush[0]){last8(50);return 0;}
 return f_CreateSolidBrush(brush[1]);
}
static int MS f_DeleteObject(HANDLE handle){
#ifdef ENGINE_M14
 if(font_handle148(handle))return font_delete148(handle);
#endif
lock_enter142(&image_lock144);image_object144*p=image_find144(handle,0);
if(!p||(p->kind!=2&&p->kind!=4)){lock_leave142(&image_lock144);last8(6);return 0;}
#ifdef ENGINE_M14
if(p->selected_dc){p->delete_pending=1;lock_leave142(&image_lock144);return 1;}
#endif
image_destroy144(p);lock_leave142(&image_lock144);return 1;}
static HANDLE MS f_ImageList_Create(int width,int height,unsigned flags,int initial,int grow){if(width<=0||height<=0||width>1024||height>1024||initial<0||initial>512||grow<0||grow>512||(flags&~0xffu)){last8(87);return 0;}lock_enter142(&image_lock144);image_object144*p=image_new144(3,(unsigned)width,(unsigned)height);if(p){p->resource=flags;p->background=UINT32_MAX;p->grow=(unsigned)grow;unsigned cap=initial?(unsigned)initial:4;p->items=image_memory144((size_t)cap*sizeof(void*));if(!p->items){image_destroy144(p);p=0;}else p->capacity=cap;}HANDLE result=p?p->handle:0;lock_leave142(&image_lock144);return result;}
static int MS f_ImageList_Destroy(HANDLE handle){lock_enter142(&image_lock144);image_object144*p=image_find144(handle,3);if(!p){lock_leave142(&image_lock144);return 0;}image_destroy144(p);lock_leave142(&image_lock144);return 1;}
static int MS f_ImageList_GetImageCount(HANDLE handle){lock_enter142(&image_lock144);image_object144*p=image_find144(handle,3);int count=p?(int)p->count:0;lock_leave142(&image_lock144);return count;}
static unsigned image_capacity144(image_object144*p,unsigned needed){if(needed>512){last8(1816);return 0;}if(needed<=p->capacity)return 1;unsigned cap=p->capacity+(p->grow?p->grow:p->capacity);if(cap<needed)cap=needed;if(cap>512)cap=512;uint32_t**next=image_memory144((size_t)cap*sizeof(void*));if(!next)return 0;memcpy(next,p->items,(size_t)p->count*sizeof(void*));image_free144(p->items,(size_t)p->capacity*sizeof(void*));p->items=next;p->capacity=cap;return 1;}
static int MS f_ImageList_ReplaceIcon(HANDLE list,int index,HANDLE icon){lock_enter142(&image_lock144);image_object144*p=image_find144(list,3),*source=image_find144(icon,1);if(!p||!source||index< -1||(index>=0&&(unsigned)index>=p->count)){lock_leave142(&image_lock144);last8(87);return -1;}unsigned at=index<0?p->count:(unsigned)index;if(!image_capacity144(p,at+1)){lock_leave142(&image_lock144);return -1;}size_t bytes=(size_t)p->width*p->height*4;uint32_t*copy=image_memory144(bytes);if(!copy){lock_leave142(&image_lock144);return -1;}for(unsigned y=0;y<p->height;++y)for(unsigned x=0;x<p->width;++x)copy[y*p->width+x]=source->pixels[(uint64_t)y*source->height/p->height*source->width+(uint64_t)x*source->width/p->width];if(index>=0)image_free144(p->items[at],bytes);p->items[at]=copy;if(index<0)++p->count;lock_leave142(&image_lock144);return(int)at;}
#include <engine/image-mask36.h>
static int MS f_ImageList_AddMasked(HANDLE list,HANDLE bitmap,uint32_t mask){lock_enter142(&image_lock144);image_object144*p=image_find144(list,3),*source=image_find144(bitmap,2);if(!p||!source||source->height<p->height||source->width%p->width){lock_leave142(&image_lock144);last8(87);return -1;}unsigned count=source->width/p->width,first=p->count;if(!count||!image_capacity144(p,first+count)){lock_leave142(&image_lock144);return -1;}unsigned done=0;size_t bytes=(size_t)p->width*p->height*4;uint32_t color=mask_color36(mask,source->pixels[0]);
 for(;done<count;++done){uint32_t*copy=image_memory144(bytes);if(!copy)break;for(unsigned y=0;y<p->height;++y)for(unsigned x=0;x<p->width;++x){uint32_t value=source->pixels[y*source->width+done*p->width+x];copy[y*p->width+x]=mask_pixel36(value,mask,color);}p->items[first+done]=copy;}
 if(done!=count){while(done)image_free144(p->items[first+--done],bytes);lock_leave142(&image_lock144);return -1;}p->count+=count;lock_leave142(&image_lock144);return(int)first;
}

#ifdef ENGINE_M14
/* Unique icon handles share one original native shield mask per process. */
static HANDLE shield_create148(void){lock_enter142(&image_lock144);if(!shield_pixels148){shield_pixels148=image_memory144(16*16*4);if(!shield_pixels148){lock_leave142(&image_lock144);return 0;}for(unsigned y=1;y<15;++y){unsigned half=y<8?6:15-y;for(unsigned x=8-half;x<8+half;++x){unsigned edge=y==1||x==8-half||x+1==8+half||y==14;shield_pixels148[y*16+x]=0xff000000u|(edge?0x28485au:((x<8)==(y<8)?0x2386c8u:0xefc158u));}}}image_object144*icon=image_new144(1,16,16);if(!icon){if(!shield_refs148){image_free144(shield_pixels148,16*16*4);shield_pixels148=0;}lock_leave142(&image_lock144);return 0;}icon->resource=SHIELD_RESOURCE148;icon->pixels=shield_pixels148;++shield_refs148;HANDLE handle=icon->handle;lock_leave142(&image_lock144);return handle;}
#endif
