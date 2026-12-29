#ifndef ENGINE_PAINT36_H
#define ENGINE_PAINT36_H
#include <engine/winui144.h>
static inline int system_color36(int i,uint32_t *c){
 switch(i){
 case 5:case 14:*c=0xffffff;break;
 case 8:case 18:*c=0;break;
 case 15:*c=0xf0f0f0;break;
 case 13:*c=0xc77800;break;
 case 16:*c=0xa0a0a0;break;
 default:return 0;
 }
 return 1;
}
/* Dirty state represents the bounding rectangle, not arbitrary regions. */
static inline int extend_damage36(wui_rect144 *d,int valid,int width,int height,int l,int t,int r,int b){
 if(l<0)l=0;
 if(t<0)t=0;
 if(r>width)r=width;
 if(b>height)b=height;
 if(l>=r||t>=b)return 0;
 /* The previous damage may belong to a larger client. Clip it before
  * taking the union, otherwise BeginPaint replays out-of-date extents. */
 if(valid&&d->x<width&&d->y<height){
  if(l>d->x)l=d->x;
  if(t>d->y)t=d->y;
  if(r<d->x+d->width)r=d->x+d->width;
  if(b<d->y+d->height)b=d->y+d->height;
  if(r>width)r=width;
  if(b>height)b=height;
 }
 *d=(wui_rect144){l,t,r-l,b-t};
 return 1;
}
#endif
