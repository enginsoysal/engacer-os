#ifndef ENGINE_UI_GPU1413_H
#define ENGINE_UI_GPU1413_H

#include <stdint.h>

enum { W8_GPU_CREATE1413,W8_GPU_CLEAR1413,W8_GPU_READ1413,W8_GPU_DELETE1413,W8_GPU_RESIZE1413,W8_GPU_RECT1413 };
enum { GPU1413_PIXELS=16,GPU1413_MAX_WIDTH=1024,GPU1413_MAX_HEIGHT=768 };
typedef struct { uint32_t x,y,width,height,bgra; } gpu1413_rect;
typedef unsigned (*gpu1413_copy_out)(uint64_t,void *,unsigned,unsigned);

int64_t gpu1413_open(uint64_t owner,unsigned width,unsigned height);
int64_t gpu1413_resize_owned(uint64_t owner,uint64_t handle,unsigned width,unsigned height);
int64_t gpu1413_clear_owned(uint64_t owner,uint64_t handle,uint32_t bgra);
int64_t gpu1413_rect_owned(uint64_t owner,uint64_t handle,const gpu1413_rect *rect);
int64_t gpu1413_read_owned(uint64_t owner,uint64_t handle,uint64_t target,
                           unsigned pixels,gpu1413_copy_out copy);
int64_t gpu1413_close_owned(uint64_t owner,uint64_t handle);
void gpu1413_release(uint64_t owner);

#endif
