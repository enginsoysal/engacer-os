#ifndef ENGINE_METRICS36_H
#define ENGINE_METRICS36_H
#include <engine/winui144.h>
/* The desktop exposes one logical display with its origin at (0,0).
 * A successful query may return zero, so keep support separate. */
static inline int metric36(const wui_metrics144 *m,int index,int *out){
 switch(index){
 case 0:case 78:*out=m->width;break;
 case 1:case 79:*out=m->height;break;
 case 76:case 77:case 42:*out=0;break;
 case 80:case 81:*out=1;break;
 default:return 0;
 }
 return 1;
}
static inline int display_cap36(const wui_metrics144 *m,int index,int *out){
 /* Native compositor uses 32-bit direct colour in one plane.
  * Dimensions and DPI describe the logical coordinate space. */
 switch(index){
 case 2:case 14:case 36:*out=1;break;
 case 8:*out=m->width;break;
 case 10:*out=m->height;break;
 case 12:*out=32;break;
 case 24:*out=-1;break;
 case 88:case 90:*out=96;break;
 default:return 0;
 }
 return 1;
}
#endif
