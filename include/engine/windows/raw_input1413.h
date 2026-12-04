#ifndef ENGINE_RAW_INPUT1413_H
#define ENGINE_RAW_INPUT1413_H
#include <stdint.h>

enum { W8_RAW_LIST1413, W8_RAW_INFO1413 };
enum { RAW1413_MOUSE, RAW1413_KEYBOARD, RAW1413_SLOTS=8 };
enum { RAW1413_DEVICEINFO=0x2000000bu };
typedef struct { uint64_t device; uint32_t type,reserved; } raw1413_device;
typedef struct { uint32_t size,type,details[6]; } raw1413_info;
_Static_assert(sizeof(raw1413_device)==16,"Win32 x64 RAWINPUTDEVICELIST");
_Static_assert(sizeof(raw1413_info)==32,"Win32 x64 RID_DEVICE_INFO");

#endif
