#ifndef ENGINE_PROGRESS36_H
#define ENGINE_PROGRESS36_H
#include <stdint.h>
static inline int progress_limit36(int low,int high,int64_t value){
 return value<low?low:value>high?high:(int)value;
}
/* Pixel extent for signed 32-bit ranges. Binary search avoids i386 CRT division. */
static inline unsigned progress_extent36(int low,int high,int pos,unsigned pixels){
 if(high<=low||pos<=low)return 0;
 if(pos>=high)return pixels;
 uint32_t span=(uint32_t)high-low;
 uint64_t area=(uint64_t)((uint32_t)pos-low)*pixels;
 unsigned left=0,right=pixels;
 while(left<right){
  unsigned mid=left+(right-left)/2+1;
  if((uint64_t)mid*span<=area)left=mid;else right=mid-1;
 }
 return left;
}
#endif
