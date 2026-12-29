#ifndef ENGINE_TEXT_LAYOUT36_H
#define ENGINE_TEXT_LAYOUT36_H
#include <engine/winui144.h>
typedef struct {int left,top,right,bottom;} layout36;
static inline int single_line36(const uint16_t *src,int n,unsigned flags,uint16_t *line){
 if(flags&~0xd2fu||(flags&3)==3||(flags&12)==12||((flags&12)&&!(flags&32)))return -1;
 int count=0;
 for(int i=0;i<n;i++){
  unsigned c=src[i];
  if(!c||c=='\n'||c=='\r'||c=='\t')return -1;
  if(c=='&'&&!(flags&0x800)){
   if(i+1>=n||src[i+1]!='&')return -1;
   ++i;
  }
  line[count++]=(uint16_t)c;
 }
 line[count]=0;
 return count;
}
static inline int text_origin36(layout36 box,unsigned flags,const int size[2],int *x,int *y){
 int64_t a=box.left,b=box.top;
 if(flags&0x400){a+=size[0];b+=size[1];}
 else{
  int64_t dx=(int64_t)box.right-box.left-size[0],dy=(int64_t)box.bottom-box.top-size[1];
  a+=(flags&1)?dx/2:(flags&2)?dx:0;
  b+=(flags&4)?dy/2:(flags&8)?dy:0;
 }
 if(a<INT32_MIN||a>INT32_MAX||b<INT32_MIN||b>INT32_MAX)return 0;
 *x=(int)a;*y=(int)b;return 1;
}
static inline wui_rect144 text_clip36(wui_rect144 clip,layout36 box){
 int left=clip.x,top=clip.y,right=left+clip.width,bottom=top+clip.height;
 if(left<box.left)left=box.left;
 if(top<box.top)top=box.top;
 if(right>box.right)right=box.right;
 if(bottom>box.bottom)bottom=box.bottom;
 if(left>=right||top>=bottom)return (wui_rect144){0};
 return (wui_rect144){left,top,right-left,bottom-top};
}
#endif
