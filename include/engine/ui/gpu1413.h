#ifndef ENGINE_UI_GPU1413_H
#define ENGINE_UI_GPU1413_H

#include <stdint.h>

enum { W8_GPU_CREATE1413,W8_GPU_CLEAR1413,W8_GPU_READ1413,W8_GPU_DELETE1413 };
enum { GPU1413_PIXELS=16 };

int64_t gpu1413_open(uint64_t owner);
int64_t gpu1413_clear_owned(uint64_t owner,uint64_t handle,uint32_t bgra);
int64_t gpu1413_read_owned(uint64_t owner,uint64_t handle,uint32_t pixels[GPU1413_PIXELS]);
int64_t gpu1413_close_owned(uint64_t owner,uint64_t handle);
void gpu1413_release(uint64_t owner);

#endif
