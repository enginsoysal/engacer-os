#ifndef ENGINE_CHECK36_H
#define ENGINE_CHECK36_H
/* Shared checkbox geometry, expressed as system brush rectangles. */
static inline int check_style36(unsigned t){return t==2||t==3||t==5||t==6;}
static inline int check_segment36(unsigned i,int height,unsigned state,int *l,int *t,int *r,int *b){
 int mid=height/2;
 if(i<2){*l=1+i;*r=16-i;*t=mid-7+(int)i;*b=mid+8-(int)i;return i?6:17;}
 if(!state)return 0;
 if(state==2){if(i>2)return 0;*l=4;*r=13;*t=mid-1;*b=mid+2;return 14;}
 if(i>10)return 0;
 *l=2+i;*r=*l+2;*t=mid+(i<=5?(int)i-3:7-(int)i);*b=*t+2;return 14;
}
#endif
