#ifndef ENGACER_D3D9_RASTER_H
#define ENGACER_D3D9_RASTER_H

#include <stdint.h>

/* Transformed color vertices in signed 24.8 screen coordinates. */
typedef struct { int32_t x,y; uint32_t color; uint16_t depth; float u,v,rhw; } d3d9_screen_vertex;
typedef struct { unsigned x,y,width,height; } d3d9_raster_clip;
typedef uint32_t (*d3d9_fragment)(const void *,const d3d9_screen_vertex *,
                                  const d3d9_screen_vertex *,const d3d9_screen_vertex *,
                                  int64_t,int64_t,int64_t,uint32_t);

#define D3D9_RASTER_COORDBOUND (32768*256)

static inline int d3d9_screen_coord(uint32_t binary32,int32_t *coordinate)
{
    unsigned exponent=(binary32>>23)&255u;
    if (exponent>142u) return 0;
    if (exponent<118u) { *coordinate=0; return 1; }
    unsigned shift=142u-exponent;
    uint32_t significand=(binary32&0x7fffffu)|0x800000u;
    uint32_t magnitude=shift?(significand+(UINT32_C(1)<<(shift-1)))>>shift:significand;
    if (magnitude>D3D9_RASTER_COORDBOUND) return 0;
    *coordinate=binary32>>31?-(int32_t)magnitude:(int32_t)magnitude;
    return 1;
}

static inline int64_t d3d9_edge(d3d9_screen_vertex a,d3d9_screen_vertex b,int32_t x,int32_t y)
{
    return (int64_t)(b.x-a.x)*(y-a.y)-(int64_t)(b.y-a.y)*(x-a.x);
}

static inline int d3d9_edge_includes(d3d9_screen_vertex a,d3d9_screen_vertex b)
{
    return a.y>b.y || (a.y==b.y && a.x<b.x);
}

static inline int32_t d3d9_min3(int32_t a,int32_t b,int32_t c)
{
    int32_t low=a<b?a:b;
    return low<c?low:c;
}

static inline uint32_t d3d9_color(d3d9_screen_vertex a,d3d9_screen_vertex b,
                                    d3d9_screen_vertex c,int64_t w0,int64_t w1,
                                    int64_t w2,int64_t area)
{
    if (a.color==b.color && b.color==c.color) return a.color;
    uint32_t pixel=0;
    for (unsigned shift=0;shift<32;shift+=8) {
        int64_t value=w0*((a.color>>shift)&255u)+w1*((b.color>>shift)&255u)
                      +w2*((c.color>>shift)&255u);
        pixel|=(uint32_t)((value+area/2)/area)<<shift;
    }
    return pixel;
}

/* Direct3D 9 transformed vertices address integer pixel centers. */
static inline int d3d9_depth_pass(unsigned comparison,uint16_t value,uint16_t previous)
{
    switch(comparison){
    case 1:return 0;
    case 2:return value<previous;
    case 3:return value==previous;
    case 4:return value<=previous;
    case 5:return value>previous;
    case 6:return value!=previous;
    case 7:return value>=previous;
    case 8:return 1;
    default:return 0;
    }
}

static inline int d3d9_triangle(uint32_t *pixels,unsigned width,unsigned height,
                               d3d9_screen_vertex a,d3d9_screen_vertex b,d3d9_screen_vertex c,
                               unsigned cull,uint16_t *depth,unsigned comparison,unsigned depth_write,
                               d3d9_fragment fragment,const void *context,
                               const d3d9_raster_clip *clip)
{
    if (!pixels || !width || !height || width>32768u || height>32768u ||
        cull<1 || cull>3) return 0;
    const d3d9_screen_vertex vertices[]={a,b,c};
    for (unsigned i=0;i<3;++i)
        if (vertices[i].x < -D3D9_RASTER_COORDBOUND || vertices[i].x > D3D9_RASTER_COORDBOUND ||
            vertices[i].y < -D3D9_RASTER_COORDBOUND || vertices[i].y > D3D9_RASTER_COORDBOUND) return 0;
    int64_t area=d3d9_edge(a,b,c.x,c.y);
    if (!area || (area>0 && cull==2) || (area<0 && cull==3)) return 1;
    if (area<0) { d3d9_screen_vertex swap=b;b=c;c=swap;area=-area; }
    int32_t left=d3d9_min3(a.x,b.x,c.x),top=d3d9_min3(a.y,b.y,c.y);
    int32_t right=-d3d9_min3(-a.x,-b.x,-c.x),bottom=-d3d9_min3(-a.y,-b.y,-c.y);
    if (right<0 || bottom<0) return 1;
    left=left<0?0:(left+255)/256;
    top=top<0?0:(top+255)/256;
    right=right/256>=(int32_t)width?(int32_t)width-1:right/256;
    bottom=bottom/256>=(int32_t)height?(int32_t)height-1:bottom/256;
    if(clip){
        int32_t end_x=(int32_t)(clip->x+clip->width)-1,end_y=(int32_t)(clip->y+clip->height)-1;
        if(left<(int32_t)clip->x)left=(int32_t)clip->x;
        if(top<(int32_t)clip->y)top=(int32_t)clip->y;
        if(right>end_x)right=end_x;
        if(bottom>end_y)bottom=end_y;
    }
    int64_t e0=d3d9_edge(b,c,left*256,top*256);
    int64_t e1=d3d9_edge(c,a,left*256,top*256);
    int64_t e2=d3d9_edge(a,b,left*256,top*256);
    int threshold0=!d3d9_edge_includes(b,c);
    int threshold1=!d3d9_edge_includes(c,a);
    int threshold2=!d3d9_edge_includes(a,b);
    for (int32_t y=top;y<=bottom;++y) {
        int64_t w0=e0,w1=e1,w2=e2;
        uint32_t *row=pixels+(uint32_t)y*width;
        for (int32_t x=left;x<=right;++x) {
            if (w0>=threshold0 && w1>=threshold1 && w2>=threshold2) {
                if (depth) {
                    /* The maximum twice-area is 2^48 within the coordinate bound. */
                    uint64_t weighted=(uint64_t)w0*a.depth+(uint64_t)w1*b.depth+(uint64_t)w2*c.depth;
                    uint16_t value=(uint16_t)((weighted+(uint64_t)area/2)/(uint64_t)area);
                    uint16_t *stored=depth+(uint32_t)y*width+x;
                    if(!d3d9_depth_pass(comparison,value,*stored))goto next_pixel;
                    if(depth_write)*stored=value;
                }
                uint32_t color=d3d9_color(a,b,c,w0,w1,w2,area);
                row[x]=fragment?fragment(context,&a,&b,&c,w0,w1,w2,color):color;
            }
next_pixel:
            w0+=(int64_t)(b.y-c.y)*256;
            w1+=(int64_t)(c.y-a.y)*256;
            w2+=(int64_t)(a.y-b.y)*256;
        }
        e0+=(int64_t)(c.x-b.x)*256;
        e1+=(int64_t)(a.x-c.x)*256;
        e2+=(int64_t)(b.x-a.x)*256;
    }
    return 1;
}

#endif
