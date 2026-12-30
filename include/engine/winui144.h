#ifndef ENGINE_WINUI144_H
#define ENGINE_WINUI144_H
#include <stdint.h>
#include <engine/ui/font-metrics148.h>
#include <engine/ui/font-raster148.h>
#include <engine/ui/image148.h>
/* Top-level geometry mirrors foreign_draw144: 1px sides, 40px header, 1px bottom. */
static inline int wui_client_width36(int width,uint32_t style,int framed){
 int w=width-((framed||(style&0x00800000u))?2:0);
 return w>0&&!(style&0x20000000u)?w:0;
}
static inline int wui_client_height36(int height,uint32_t style,int framed,int menu){
 int h=height-(framed?41+menu:((style&0x00800000u)?2:0));
 return h>0&&!(style&0x20000000u)?h:0;
}
/* Stock forms rendered by foreign_cursor_kind144. */
static inline int wui_stock_cursor36(unsigned id){
 return id==32512||id==32513||id==32642||id==32643||id==32644||id==32645;
}
static inline unsigned wui_pos_flags36(unsigned flags){return !(flags&~0x617u)&&(flags&0x14u)==0x14u;}
#define WUI_WINDOWS144 128u
#define WUI_DEPTH146 32u
#define WUI_NATIVE_ROOTS144 8u
#define WUI_QUEUE144 64u
#define WUI_APP_QUEUE144 56u
#define WUI_HANDLE144 UINT64_C(0x5744000000000000)
enum {WUI_CREATE144=1,WUI_DESTROY144,WUI_UPDATE144,WUI_POST144,WUI_PEEK144,WUI_WAIT144,WUI_THREAD_POST144,WUI_QUERY144,WUI_QUIT144,WUI_METRICS144,WUI_CURSOR144,WUI_CLIPFORMAT144,WUI_CLIPNAME144,WUI_DRAW144,WUI_MEASURE144,WUI_TIMER144,WUI_FOCUS144,WUI_CAPTURE144,WUI_NORMAL144,WUI_MENUBAR145,WUI_MENUDRAW145,WUI_KEYSTATE145,WUI_CLIPBOARD146,WUI_PICKER146,WUI_ATOM147,WUI_MESSAGE148,WUI_FONT148,WUI_IMAGE148,WUI_FOREGROUND148,WUI_RASTER148,WUI_SHELL148,WUI_PRESENT_GL1413,WUI_DEVICE_CURSOR1413,WUI_DROP_FOLDER14,WUI_MESSAGE_POS36,WUI_EXIT_REQUEST36,WUI_LAST_POPUP36,WUI_TRANSLATE36,WUI_GETFOCUS36};
enum {WCLIP_OPEN146=1,WCLIP_CLOSE146,WCLIP_EMPTY146,WCLIP_STATE146,WCLIP_READ146,WCLIP_WRITE146,WCLIP_OPEN_WINDOW146};
enum {WUI_FULLSCREEN_ACQUIRE1413=1,WUI_FULLSCREEN_PRESENT1413,WUI_FULLSCREEN_RELEASE1413};
#define WUI_DEVICE_CURSOR_SIDE1413 32u
enum {WUI_DEVICE_CURSOR_IMAGE1413=1,WUI_DEVICE_CURSOR_SHOW1413,WUI_DEVICE_CURSOR_MOVE1413,WUI_DEVICE_CURSOR_RELEASE1413};
typedef struct {
 uint64_t device,pixels;
 int32_t x,y;
 uint32_t hot_x,hot_y;
} wui_device_cursor_request1413;
typedef struct {
 const uint32_t *pixels;
 uint64_t revision;
 int32_t x,y;
 uint32_t hot_x,hot_y,visible,positioned;
} wui_device_cursor_view1413;
typedef struct {uint64_t revision,owner;uint32_t bytes,reserved;} wclip_state146;
typedef struct {uint64_t revision,buffer;uint32_t bytes,reserved;} wclip_transfer146;
#define WUI_KEY_SNAPSHOT145 0x80000000u
typedef struct {int32_t x,y,width,height;} wui_rect144;
#define WUI_DRAW_GL_FRAME1413 6u
/* Kind 4 carries copied pixels. Kind 6 references a retained image. */
typedef struct {wui_rect144 bounds,clip;uint32_t kind,color;union {char text[512];uint32_t pixels[128];};} wui_draw144;
typedef struct {uint32_t width,height,work_height,scale,base_x,base_y,pointer_x,pointer_y;} wui_metrics144;
typedef struct {uint32_t width,height,bits_per_pixel;} wui_display_mode144;
typedef struct {uint64_t id,callback;uint32_t period,reserved;} wui_timer144;
/* Fixed-width copied IPC; these are not pointers into kernel memory. */
typedef struct {uint64_t window,wparam,lparam;uint32_t message,time;int32_t x,y;uint32_t reserved[2];} wui_message144;
typedef struct {uint64_t window;uint32_t first,last,remove,reserved;} wui_filter144;
typedef struct {uint64_t parent,owner;wui_rect144 bounds;uint32_t style,exstyle,visible,enabled;uint16_t title[128],class_name[64];} wui_description144;
/* menu_height occupies the former reserved word; the copied record size is stable. */
typedef struct {uint64_t handle;wui_description144 description;uint32_t process,thread,revision,menu_height;char caption[384];} wui_view144;
#ifndef W8_USER
unsigned w8_ui_at144(unsigned,wui_view144*);
#ifdef ENGINE_M14
unsigned w8_ui_image148(uint64_t,uint64_t,wui_image_view148*);
unsigned w8_ui_fullscreen1413(uint64_t,wui_image_view148*);
unsigned w8_ui_device_cursor1413(uint64_t,wui_device_cursor_view1413*);
uint64_t w8_ui_foreground_request148(void);
void w8_ui_foreground_changed148(uint64_t);
#endif
unsigned w8_ui_draw_at144(uint64_t,unsigned,wui_draw144*);
unsigned w8_ui_input144(uint64_t,unsigned,uint64_t,uint64_t);
unsigned w8_ui_place144(uint64_t,wui_rect144,unsigned);
unsigned w8_ui_revision144(void);
unsigned w8_ui_cursor144(uint64_t);
uint64_t w8_ui_capture_root144(void);
unsigned w8_ui_normal144(uint64_t,wui_rect144*);
unsigned w8_ui_restore_max144(uint64_t);
unsigned w8_ui_visible_roots144(void);
unsigned w8_ui_style145(uint64_t,uint32_t *);
unsigned w8_ui_menuheight145(uint64_t);
unsigned w8_ui_menudraw_at145(uint64_t,unsigned,wui_draw144*);
unsigned w8_ui_modifiers145(uint64_t,unsigned);
#ifdef ENGINE_M14
unsigned w8_clipboard_native_allowed146(void);
unsigned w8_clipboard_native_readable146(void);
void w8_clipboard_native_changed146(void);
#endif
#endif
#endif
