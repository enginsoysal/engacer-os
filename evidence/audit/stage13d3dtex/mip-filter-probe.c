#include "d3d9-mipmap.h"
__declspec(dllimport) void __stdcall ExitProcess(unsigned);
void entry(void)
{
    const uint32_t src[]={0x00102030,0x40506070,0x8090a0b0,0xc0d0e0f0};
    uint32_t mip[2], final;
    d3d9_mip_downsample(src,2,2,mip,2);
    if(mip[0]!=0x60708090)ExitProcess(60);
    d3d9_mip_downsample(src,1,4,mip,2);
    if(mip[0]!=0x20304050||mip[1]!=0xa0b0c0d0)ExitProcess(61);
    d3d9_mip_downsample(mip,1,2,&final,2);
    if(final!=0x60708090)ExitProcess(62);
    d3d9_mip_downsample(src,2,2,mip,1);
    ExitProcess(mip[0]==src[0]?0:63);
}
