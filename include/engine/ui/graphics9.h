#ifndef ENGINE_UI_GRAPHICS9_H
#define ENGINE_UI_GRAPHICS9_H
#include <stdint.h>
typedef struct {
 uint64_t shadow_bytes,presented_pixels,presents,copy_pixels,copy_frames,fifo_updates,fifo_copies,fifo_failures;
 uint32_t adapter_bdf,adapter_id,backend,capabilities;
 uint64_t fifo_upload_elided_pixels,fifo_completed_fences;
} graphics9_info;
const graphics9_info *graphics9_current(void);
#ifdef ENGINE_M14
int graphics9_console_scanout1413(void);
#endif
void graphics9_present(unsigned,unsigned,unsigned,unsigned);
void graphics9_hide_cursor(void);
#ifdef ENGINE_M14
#include <engine/winui144.h>
unsigned graphics9_device_cursor(const wui_device_cursor_view1413 *);
#endif
void graphics9_flush(void);
void graphics9_begin_batch(void);
void graphics9_end_batch(void);
unsigned graphics9_move(unsigned,unsigned,unsigned,unsigned,unsigned,unsigned);
#ifdef ENGINE_M13
unsigned graphics9_recovery_selftest(void);
unsigned graphics9_cursor_kind(unsigned);
#endif
#endif
