/* Reuse the same revision, ownership and conversion rules as AMD64.
 * Only the owner tokens, calling convention and bridge are ABI specific. */
#include <engine/wintext36.h>
typedef u16 WCHAR;
typedef struct {uint64_t pointer,argument;int64_t result;} clip_request36;
static int64_t clipboard_call146(unsigned op,uint64_t pointer,uint64_t argument){
 clip_request36 request={pointer,argument,0};
 if(!bridge.call(WUI_CLIPBOARD146,op,&request))return -998;
 return request.result;
}
static void *copy_clip36(void *dest,const void *src,unsigned bytes){
 for(unsigned i=0;i<bytes;i++)((unsigned char*)dest)[i]=((const unsigned char*)src)[i];
 return dest;
}
#define memcpy copy_clip36
#define tid142 bridge.tid
#define f_OpenClipboard open_native36
#define f_GetClipboardOwner owner_native36
#define f_GetOpenClipboardWindow opened_native36
#include "clipboard146.inc"
#undef f_GetOpenClipboardWindow
#undef f_GetClipboardOwner
#undef f_OpenClipboard
#undef tid142
#undef memcpy
static unsigned local_owner36(uint64_t native){
 if(!native)return 0;
 for(unsigned i=0;i<WUI_WINDOWS144;i++)
  if(windows[i].id&&windows[i].native==native)return windows[i].id;
 return fail(50);
}
static int WINAPI open_clip36(unsigned id){
 window36 *w=lookup(id);if(id&&!w)return fail(1400);
 return open_native36(w?w->native:0);
}
static unsigned WINAPI owner_clip36(void){return local_owner36(owner_native36());}
static unsigned WINAPI opened_clip36(void){return local_owner36(opened_native36());}
