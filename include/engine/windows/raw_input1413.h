#ifndef ENGINE_RAW_INPUT1413_H
#define ENGINE_RAW_INPUT1413_H
#include <stdint.h>

enum { W8_RAW_LIST1413, W8_RAW_INFO1413,W8_RAW_REGISTER1413,W8_RAW_DATA1413,W8_RAW_RELEASE1413 };
enum { RAW1413_INPUT=0x10000003u, RAW1413_HEADER=0x10000005u, RAW1413_MESSAGE=0xff };
typedef struct { uint16_t usage_page,usage; uint32_t flags; uint64_t window; } raw1413_registration;
typedef struct { uint32_t type,size; uint64_t device,wparam; } raw1413_header;
typedef struct {
    raw1413_header header;
    uint16_t scan,flags,reserved,vkey;
    uint32_t message,extra;
} raw1413_keyboard;
_Static_assert(sizeof(raw1413_keyboard)==40,"Win32 x64 raw keyboard packet");
typedef struct {
    raw1413_header header;
    uint16_t flags,reserved,button_flags,button_data;
    uint32_t buttons;
    int32_t x,y;
    uint32_t extra;
} raw1413_mouse;
_Static_assert(sizeof(raw1413_mouse)==48,"Win32 x64 raw mouse packet");
#ifndef W8_USER
void w8_raw_mouse1413(unsigned,unsigned,int,int,unsigned,unsigned,int);
void w8_raw_keyboard1413(unsigned,unsigned,unsigned,unsigned);
void w8_raw_pump1413(void);
void w8_raw_suspend1413(unsigned);
#endif
enum { RAW1413_MOUSE, RAW1413_KEYBOARD, RAW1413_SLOTS=8 };
enum { RAW1413_DEVICEINFO=0x2000000bu };
typedef struct { uint64_t device; uint32_t type,reserved; } raw1413_device;
typedef struct { uint32_t size,type,details[6]; } raw1413_info;
_Static_assert(sizeof(raw1413_device)==16,"Win32 x64 RAWINPUTDEVICELIST");
_Static_assert(sizeof(raw1413_info)==32,"Win32 x64 RID_DEVICE_INFO");

#endif
