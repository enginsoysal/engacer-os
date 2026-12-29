/* i386 USER32/COMCTL32 subset. All Win32 pointers remain in user mode. */
#define W8_USER
#include <engine/winui144.h>
#include <engine/progress36.h>
#define WINAPI __attribute__((stdcall))
typedef uint32_t u32;
typedef uint16_t u16;
typedef struct {
 int (WINAPI *call)(unsigned,uint64_t,void*);
 void (WINAPI *error)(unsigned);
 void *(WINAPI *allocate)(void*,u32,u32,u32);
 int (WINAPI *release)(void*,u32,u32);
 unsigned (WINAPI *tid)(void);
 unsigned (WINAPI *ticks)(void);
} bridge36;
static volatile bridge36 bridge __attribute__((section(".bridge")));
_Static_assert(sizeof(wui_description144)==432&&sizeof(wui_draw144)==552,"copied UI records");
static const u16 progress[]=u"msctls_progress32";
static unsigned classes;
typedef struct {
 uint64_t native;
 unsigned id,width,height,style;
 int low,high,pos;
 wui_rect144 damage;
 unsigned invalid,erase;
} window36;
static window36 windows[WUI_WINDOWS144];
static unsigned sequence;
static int fail(unsigned error){bridge.error(error);return 0;}
static int match(const u16 *name){
 if(!(classes&32)||(uintptr_t)name<65536)return 0;
 for(unsigned i=0;i<sizeof(progress)/2;i++){
  unsigned c=name[i];
  if(c>='A'&&c<='Z')c+=32;
  if(c!=progress[i])return 0;
 }
 return 1;
}
static void WINAPI init(void){classes|=32;}
static int WINAPI init_ex(const unsigned *p){
 if(!p||p[0]!=8)return fail(87);
 if(p[1]&~32u)return fail(50);
 classes|=p[1];return 1;
}
static window36 *lookup(unsigned id){
 window36 *w=&windows[id%WUI_WINDOWS144];
 return id&&w->id==id?w:0;
}
#include "window36.inc"
static int paint(window36 *w){
 wui_draw144 d={.kind=3};
 if(!bridge.call(WUI_DRAW144,w->native,&d))return 0;
 d.clip=(wui_rect144){0,0,w->width,w->height};
 d.kind=1;d.color=0xe0e7eb;d.bounds=(wui_rect144){0,0,w->width,w->height};
 if(!bridge.call(WUI_DRAW144,w->native,&d))return 0;
 if(w->width<=4||w->height<=4)return 1;
 d.bounds=(wui_rect144){2,2,w->width-4,w->height-4};
 d.color=0x2a9d8f;
 if(w->style&4){
  d.bounds.height=progress_extent36(w->low,w->high,w->pos,w->height-4);
  d.bounds.y=w->height-2-d.bounds.height;
 }else d.bounds.width=progress_extent36(w->low,w->high,w->pos,w->width-4);
 return !d.bounds.width||!d.bounds.height||bridge.call(WUI_DRAW144,w->native,&d);
}
static int WINAPI message(unsigned id,unsigned msg,u32 wp,u32 lp){
 window36 *w=lookup(id);if(!w)return fail(1400);
 int old=w->pos,low=w->low,high=w->high,result=old;
 switch(msg){
 case 0x401:case 0x406:
  result=(low&65535)|((u32)high<<16);
  w->low=msg==0x401?(int)(lp&65535):(int)wp;
  w->high=msg==0x401?(int)(lp>>16):(int)lp;
  w->pos=progress_limit36(w->low,w->high,old);break;
 case 0x402:case 0x403:
  w->pos=progress_limit36(low,high,msg==0x402?(int)wp:(int64_t)old+(int)wp);break;
 case 0x407:
  if(lp){((int*)lp)[0]=low;((int*)lp)[1]=high;}
  return wp?low:high;
 case 0x408:return old;
 case 0xc:return set_text(id,(const u16*)lp);
 case 0xd:return get_text(id,(u16*)lp,(int)wp);
 case 0xe:return text_length(id);
 case 0xf:if(paint(w))w->invalid=w->erase=0;return 0;
 default:return fail(50);
 }
 if(!paint(w)){w->pos=old;w->low=low;w->high=high;return 0;}
 return result;
}
static int WINAPI info(unsigned instance,const u16 *name,u32 *out){
 (void)instance;
 if(!out)return fail(87);
 if(!match(name))return fail(1411);
 for(unsigned i=0;i<10;i++)out[i]=0;
 out[1]=(u32)message;out[9]=(u32)progress;return 1;
}
static int WINAPI destroy(unsigned id){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(!bridge.call(WUI_DESTROY144,w->native,0))return 0;
 w->id=0;return 1;
}
static unsigned WINAPI create(unsigned ex,const u16 *name,const u16 *title,unsigned style,
 int x,int y,int width,int height,unsigned parent,unsigned menu,unsigned instance,void *param){
 (void)instance;(void)param;
 if(!match(name))return fail(1407);
 if(menu||parent||(style&0x40000000))return fail(50);
 unsigned i=0;while(i<WUI_WINDOWS144&&windows[i].id)i++;
 if(i==WUI_WINDOWS144||sequence>=UINT32_MAX/WUI_WINDOWS144)return fail(1816);
 union {wui_description144 desc;uint64_t handle;} request={0};
 wui_description144 *d=&request.desc;
 d->style=style;d->exstyle=ex;d->visible=!!(style&0x10000000);d->enabled=!(style&0x08000000);
 d->bounds=(wui_rect144){x,y,width,height};
 for(unsigned k=0;k<sizeof(progress)/2;k++)d->class_name[k]=progress[k];
 if(title)for(unsigned k=0;k<127&&title[k];k++)d->title[k]=title[k];
 if(!bridge.call(WUI_CREATE144,0,&request))return 0;
 window36 *w=&windows[i];
 height=wui_client_height36(height,style,1,0);
 width=wui_client_width36(width,style,1);
 *w=(window36){request.handle,++sequence*WUI_WINDOWS144+i,width,height,style,0,100,0,{0},0,0};
 if(!paint(w)){destroy(w->id);return 0;}
 return w->id;
}
void *memset(void *dst,int c,unsigned n){
 for(unsigned i=0;i<n;i++)((unsigned char*)dst)[i]=(unsigned char)c;
 return dst;
}
#include "images36.inc"
#include "paint36.inc"
#include "text36.inc"
#include "queue36.inc"
#include "userformat36.inc"
#include "msgbox36.inc"
const void *const exports[] __attribute__((section(".exports")))={init,init_ex,info,create,message,destroy,
 get_dc,release_dc,create_bitmap,delete_bitmap,create_list,destroy_list,list_count,list_size,add_masked,draw_list,
 client_rect,window_rect,to_screen,to_client,is_window,visible,enabled,enable,set_text,get_text,text_length,
 begin_paint,end_paint,invalidate,validate,update_rect,fill_rect,sys_color,solid_brush,indirect_brush,
 draw_text,extent,text_out,text_color,bk_color,bk_mode,
 post,peek,dispatch,post_quit,get_msg,message_pos,
 f_wsprintfA,f_wsprintfW,f_CharNextA,f_CharNextW,f_CharPrevW,indirect_box36,box36};

