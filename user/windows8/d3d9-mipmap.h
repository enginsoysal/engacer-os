#ifndef ENGACER_D3D9_MIPMAP_H
#define ENGACER_D3D9_MIPMAP_H

#include <stdint.h>

static inline unsigned d3d9_mip_extent(unsigned extent)
{
 return extent>1?extent/2:1;
}

static inline void d3d9_mip_downsample(const uint32_t *source,unsigned width,unsigned height,
                                       uint32_t *target,unsigned filter)
{
 unsigned next_width=d3d9_mip_extent(width),next_height=d3d9_mip_extent(height);
 for(unsigned y=0;y<next_height;++y){
  unsigned top=y*2,bottom=top+(height>1);
  for(unsigned x=0;x<next_width;++x){
   unsigned left=x*2,right=left+(width>1);
   uint32_t a=source[top*width+left];
   if(filter==1){target[y*next_width+x]=a;continue;}
   uint32_t b=source[top*width+right],c=source[bottom*width+left],d=source[bottom*width+right];
   uint32_t result=0;
   for(unsigned shift=0;shift<32;shift+=8){
    unsigned sum=((a>>shift)&255)+((b>>shift)&255)+((c>>shift)&255)+((d>>shift)&255);
    result|=((sum+2)/4)<<shift;
   }
   target[y*next_width+x]=result;
  }
 }
}
#endif
