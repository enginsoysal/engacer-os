#include "../../user/windows8/d3d9-raster.h"

__declspec(dllexport)
int draw(uint32_t *pixels,unsigned width,unsigned height,const uint32_t *vertices,unsigned cull)
{
    d3d9_screen_vertex converted[3];
    for (unsigned i=0;i<3;++i) {
        if (!d3d9_screen_coord(vertices[i*3],&converted[i].x) ||
            !d3d9_screen_coord(vertices[i*3+1],&converted[i].y)) return 0;
        converted[i].color=vertices[i*3+2];
    }
    d3d9_raster_state state={.cull=cull};
    return d3d9_triangle(pixels,width,height,converted[0],converted[1],converted[2],&state);
}
