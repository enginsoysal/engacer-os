#include <engine/paint36.h>
/* Compare the bounding union against an independent pixel mask.
 * Existing damage belongs to the old 8 by 8 client. */
int mainCRTStartup(void){
 for(int w=1;w<=8;w++)for(int h=1;h<=8;h++)
 for(int x=0;x<8;x++)for(int y=0;y<8;y++)
 for(int rw=1;rw<=8-x;rw++)for(int rh=1;rh<=8-y;rh++){
  wui_rect144 a={x,y,rw,rh};
  int px=w/2,py=h/2;
  if(!extend_damage36(&a,1,w,h,px,py,px+1,py+1))return 1;
  int l=px,r=px,t=py,b=py;
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   if(i<x||j<y||i>=x+rw||j>=y+rh)continue;
   if(i<l)l=i;
   if(i>r)r=i;
   if(j<t)t=j;
   if(j>b)b=j;
  }
  if(a.x!=l||a.y!=t||a.width!=r-l+1||a.height!=b-t+1)return 2;
 }
 return 0;
}
