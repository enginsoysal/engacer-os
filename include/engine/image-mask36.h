#ifndef ENGINE_IMAGE_MASK36_H
#define ENGINE_IMAGE_MASK36_H
#include <stdint.h>
static inline uint32_t mask_color36(uint32_t mask,uint32_t first){
 return mask==0xff000000u?first&0xffffffu:((mask&255)<<16)|(mask&0xff00)|((mask>>16)&255);
}
static inline uint32_t mask_pixel36(uint32_t value,uint32_t mask,uint32_t color){
 return mask!=UINT32_MAX&&(value&0xffffffu)==color?value&0xffffffu:value|0xff000000u;
}
#endif
