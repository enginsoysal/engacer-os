"""Verify that Windows device dispatch rejects stale installations."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[2]
source = (root / "kernel/windows8/process.c").read_text(encoding="utf-8")
owner_start = source.index("static unsigned device_space_installation_current1413(")
owner_end = source.index("\n}", source.index("static unsigned device_installation_current1413(", owner_start)) + 2
dispatch_start = source.index(" case W8_SYS_PRINT1413:")
dispatch_end = source.index(" case W8_SYS_DEPENDENCY1412:", dispatch_start)

fixture = r"""
#include <assert.h>
#include <stdint.h>
#include <engine/windows/raw_input1413.h>
#include <engine/ui/gpu1413.h>

typedef struct { uint64_t app_generation1410; unsigned background_service1411; } private_space142;
static private_space142 client;
static private_space142 *spaces142[] = {&client};
static unsigned active_space142;
static uint64_t stored_generation;
static unsigned corrupt_generation, audio_starts, audio_releases, print_calls, raw_device_calls, raw_packet_calls;
typedef struct { unsigned kind; } v6_entry;
static v6_entry bundle = {2};
static unsigned bundle_missing, gpu_clears;
static const v6_entry *find8(const char *path){
    assert(path[0] == 'A');
    return bundle_missing ? 0 : &bundle;
}
static struct { uint64_t process_id; } input8 = {12};

static unsigned app_owner_root1412(const private_space142 *space, char root[256]){
    assert(space == &client);
    root[0] = 'A';
    return 1;
}
static unsigned app_generation1410(const char *root, unsigned reserve, uint64_t *result){
    assert(root[0] == 'A' && !reserve);
    *result = stored_generation;
    return corrupt_generation;
}
enum { W8_SYS_PRINT1413, W8_SYS_AUDIO1413, W8_SYS_WHP1413, W8_SYS_GPU1413, W8_SYS_RAWINPUT1413 };
enum { W8_SYS_USB_INTERFACE1413 = 5 };
static int64_t usb_interface_call1413(uint64_t a,uint64_t b,uint64_t c,uint64_t d){(void)a;(void)b;(void)c;(void)d;return -5;}

enum { AUDIO74_STARTED, AUDIO74_BUSY, AUDIO74_BAD_SOURCE };
static void audio74_release(uint64_t owner){
    assert(owner == input8.process_id);
    ++audio_releases;
}
static unsigned audio74_play_owned(uint64_t owner, const char *path){
    assert(owner == input8.process_id && path[0] == 'A');
    ++audio_starts;
    return AUDIO74_STARTED;
}
static unsigned user8(uint64_t a, void *b, unsigned c, unsigned d){
    (void)a; (void)b; (void)c; (void)d;
    return 1;
}
int64_t gpu1413_open(uint64_t owner, unsigned width, unsigned height){
    assert(owner == input8.process_id && width == 4 && height == 4);
    return 17;
}
int64_t gpu1413_clear_owned(uint64_t owner, uint64_t handle, uint32_t color){
    assert(owner == input8.process_id && handle == 17 && color == 0xff123456);
    ++gpu_clears;
    return 0;
}
int64_t gpu1413_read_owned(uint64_t owner, uint64_t handle, uint64_t target, unsigned pixels, gpu1413_copy_out copy){
    (void)owner; (void)handle; (void)target; (void)pixels; (void)copy;
    assert(0);
    return -1;
}
int64_t gpu1413_rect_owned(uint64_t owner, uint64_t handle, const gpu1413_rect *rect){
    (void)owner; (void)handle; (void)rect;
    assert(0);
    return -1;
}
int64_t gpu1413_close_owned(uint64_t owner, uint64_t handle){
    (void)owner; (void)handle;
    assert(0);
    return -1;
}
int64_t gpu1413_resize_owned(uint64_t owner, uint64_t handle, unsigned width, unsigned height){
    (void)owner; (void)handle; (void)width; (void)height;
    assert(0);
    return -1;
}
static unsigned string8(uint64_t address, char *out, unsigned capacity){
    assert(address == 1 && capacity == 256);
    out[0] = 'A';
    return 0;
}
static unsigned path_content1410(const char *path){ return path[0] == 'A'; }
static int64_t printer_call1413(uint64_t a, uint64_t b, uint64_t c, uint64_t d){
    assert(a == 1 && !b && !c && !d);
    ++print_calls;
    return 7;
}
static int32_t whp1413_call(unsigned a, uint64_t b, uint64_t c, uint64_t d, uint64_t e){
    assert(a == 1 && !b && !c && !d && !e);
    return 3;
}
static int64_t raw_input1413(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e){
    assert(a == W8_RAW_LIST1413 && !b && !c && !d && !e);
    ++raw_device_calls;
    return 2;
}
static int64_t raw_report1413(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e){
    assert(a == W8_RAW_DATA1413 && !b && !c && !d && !e);
    ++raw_packet_calls;
    return 3;
}
""" + source[owner_start:owner_end] + r"""
static int64_t dispatch(unsigned call, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e){
    char path[256];
    switch(call){
""" + source[dispatch_start:dispatch_end] + r"""
    default: return -87;
    }
}
int main(void){
    client.app_generation1410 = stored_generation = 1;
    assert(dispatch(W8_SYS_PRINT1413,1,0,0,0,0) == 7);
    assert(dispatch(W8_SYS_AUDIO1413,1,0,0,0,0) == 0);
    assert(dispatch(W8_SYS_WHP1413,1,0,0,0,0) == 3);
    assert(dispatch(W8_SYS_RAWINPUT1413,W8_RAW_LIST1413,0,0,0,0) == 2);
    assert(dispatch(W8_SYS_RAWINPUT1413,W8_RAW_DATA1413,0,0,0,0) == 3);
    assert(dispatch(W8_SYS_GPU1413,W8_GPU_CREATE1413,4,4,0,0) == 17);
    assert(dispatch(W8_SYS_GPU1413,W8_GPU_CLEAR1413,17,0xff123456,0,0) == 0);
    ++stored_generation;
    assert(dispatch(W8_SYS_GPU1413,W8_GPU_CLEAR1413,17,0xff123456,0,0) == -5);
    assert(dispatch(W8_SYS_PRINT1413,1,0,0,0,0) == -5);
    assert(dispatch(W8_SYS_AUDIO1413,1,0,0,0,0) == -5);
    assert(dispatch(W8_SYS_AUDIO1413,0,0,0,0,0) == -5);
    assert(dispatch(W8_SYS_WHP1413,1,0,0,0,0) == (int32_t)0x80070005u);
    assert(dispatch(W8_SYS_RAWINPUT1413,W8_RAW_LIST1413,0,0,0,0) == -5);
    assert(dispatch(W8_SYS_RAWINPUT1413,W8_RAW_DATA1413,0,0,0,0) == -5);
    assert(print_calls == 1 && audio_starts == 1 && audio_releases == 0);
    client.app_generation1410 = stored_generation;
    assert(dispatch(W8_SYS_PRINT1413,1,0,0,0,0) == 7);
    assert(dispatch(W8_SYS_AUDIO1413,0,0,0,0,0) == 0);
    corrupt_generation = 1;
    assert(dispatch(W8_SYS_GPU1413,W8_GPU_CLEAR1413,17,0xff123456,0,0) == -5);
    assert(gpu_clears == 1);
    corrupt_generation = 0;
    client.background_service1411 = 1;
    assert(dispatch(W8_SYS_GPU1413,W8_GPU_CLEAR1413,17,0xff123456,0,0) == 0);
    bundle_missing = 1;
    assert(dispatch(W8_SYS_GPU1413,W8_GPU_CLEAR1413,17,0xff123456,0,0) == -5);
    assert(dispatch(W8_SYS_AUDIO1413,1,0,0,0,0) == -5);
    assert(gpu_clears == 2);
    assert(dispatch(W8_SYS_PRINT1413,1,0,0,0,0) == -5);
    assert(dispatch(W8_SYS_AUDIO1413,1,0,0,0,0) == -5);
    assert(dispatch(W8_SYS_RAWINPUT1413,W8_RAW_LIST1413,0,0,0,0) == -5);
    assert(dispatch(W8_SYS_RAWINPUT1413,W8_RAW_DATA1413,0,0,0,0) == -5);
    assert(raw_device_calls == 1 && raw_packet_calls == 1);
    assert(print_calls == 2 && audio_starts == 1 && audio_releases == 1);
}
"""

with TemporaryDirectory() as work:
    test = Path(work) / "device-generation.c"
    executable = test.with_suffix(".exe")
    test.write_text(fixture, encoding="utf-8")
    subprocess.run(["clang", "-Wall", "-Wextra", "-Werror", "-I", str(root / "include"), str(test), "-o", str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
print("PASS Windows device dispatch rejects stale or unreadable installation generations")
