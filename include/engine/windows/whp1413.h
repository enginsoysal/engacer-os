#ifndef ENGINE_WINDOWS_WHP1413_H
#define ENGINE_WINDOWS_WHP1413_H

#include <stdint.h>

enum {
    W8_WHP_CREATE1413,
    W8_WHP_SET_PROPERTY1413,
    W8_WHP_SETUP1413,
    W8_WHP_DELETE1413,
    W8_WHP_CREATE_VP1413,
    W8_WHP_DELETE_VP1413,
    W8_WHP_GET_REGS1413,
    W8_WHP_SET_REGS1413,
    W8_WHP_MAP_GPA1413,
    W8_WHP_UNMAP_GPA1413
};

enum { WHP1413_PROCESSOR_COUNT=0x1fff, WHP1413_RAX=0, WHP1413_RIP=0x10,
       WHP1413_RFLAGS=0x11, WHP1413_REG_LIMIT=3 };

typedef struct { uint64_t source,flags; } whp1413_gpa_map;
typedef struct { uint64_t names,values; } whp1413_register_io;
typedef struct { uint64_t low,high; } whp1413_register_value;

#endif
