#include "d3d9-raster.h"
__declspec(dllimport) void __stdcall ExitProcess(unsigned);
static uint32_t color[64*64];
static uint16_t depth[64*64];
void entry(void)
{
    for(unsigned i=0;i<64*64;++i)depth[i]=UINT16_MAX;
    d3d9_screen_vertex a={6*256,6*256,0xffe49b23,16384};
    d3d9_screen_vertex b={30*256,6*256,a.color,a.depth};
    d3d9_screen_vertex c={6*256,30*256,a.color,a.depth};
    if(!d3d9_triangle(color,64,64,a,b,c,1,depth,4,1))ExitProcess(50);
    a.depth=b.depth=c.depth=49151;
    a.color=b.color=c.color=0xff402030;
    if(!d3d9_triangle(color,64,64,a,b,c,1,depth,4,1))ExitProcess(51);
    ExitProcess(color[12*64+12]==0xffe49b23&&depth[12*64+12]==16384?0:55);
}
