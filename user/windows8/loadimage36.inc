/* Decode PE resources in the current process. The kernel receives copies
 * of clipped tiles, never a resource pointer or application bitmap. */
#include "dib-core144.h"
static unsigned WINAPI load_image36(unsigned module,const u16 *name,unsigned kind,int cx,int cy,unsigned flags){
 if(cx<0||cy<0||(flags&~0x8040u)||kind>1||(!kind&&(cx||cy||flags)))return fail(50);
 if(cx>4096||cy>4096)return fail(8);
 unsigned width=cx,height=cy,bytes=0;
 const void *raw=0;
 unsigned error=image_resource36(module,name,kind?14:2,&raw,&bytes);
 if(error)return fail(error);
 if(kind){
  if(flags&64){if(!width)width=32;if(!height)height=32;}
  unsigned id;
  error=icon_member36(raw,bytes,&width,&height,&id);
  if(error)return fail(error);
  error=image_resource36(module,(const u16*)id,3,&raw,&bytes);
  if(error)return fail(error);
 }
 dib_info144 info;
 error=dib_info_read144(raw,bytes,kind,&info);
 if(error)return fail(error);
 if(!width)width=info.width;
 if(!height)height=info.height;
 if(flags&0x8000)for(image36 *p=objects;p;p=p->next)
  if(p->type==ICON36&&p->shared==raw&&p->width==width&&p->height==height)return p->id;
 unsigned count=info.width*info.height;
 u32 *decoded=bridge.allocate(0,count*4,0x3000,4);
 if(!decoded)return fail(8);
 error=dib_decode144(raw,bytes,kind,decoded,count);
 if(error){bridge.release(decoded,0,0x8000);return fail(error);}
 image36 *p=make_image(kind?ICON36:BITMAP36,width,height);
 if(!p){bridge.release(decoded,0,0x8000);return fail(8);}
 if(width==info.width&&height==info.height)p->pixels=decoded;
 else{
  p->pixels=bridge.allocate(0,width*height*4,0x3000,4);
  if(p->pixels)for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++)
   p->pixels[y*width+x]=decoded[(y*info.height/height)*info.width+x*info.width/width];
  bridge.release(decoded,0,0x8000);
  if(!p->pixels){drop_image(p);return fail(8);}
 }
 if(flags&0x8000)p->shared=raw;
 return p->id;
}
static int WINAPI destroy_icon36(unsigned handle){
 image36 *p=find_image(handle,ICON36);
 if(!p)return 0;
 if(p->shared)return fail(87);
 return drop_image(p);
}
static int WINAPI draw_icon36(unsigned dc,int x,int y,unsigned icon,int cx,int cy,unsigned step,unsigned brush,unsigned flags){
 image36 *d=find_image(dc,DC36);if(!d)return 0;
 window36 *w=lookup(d->owner);if(!w)return fail(1400);
 if(step||brush||(flags!=2&&flags!=3))return fail(50);
 image36 *p=find_image(icon,ICON36);if(!p)return 0;
 if(cx<0||cy<0||cx>4096||cy>4096)return fail(87);
 unsigned width=cx?(unsigned)cx:p->width,height=cy?(unsigned)cy:p->height;
 return paint_pixels36(w,d,p->pixels,p->width,p->height,x,y,width,height);
}
