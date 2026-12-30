/* i386 USER32/COMCTL32 subset. All Win32 pointers remain in user mode. */
#define W8_USER
#include <engine/winui144.h>
#include <engine/progress36.h>
#include <engine/check36.h>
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
 unsigned image,size;
 unsigned (WINAPI *fullpath)(const u16*,unsigned,u16*,u16**);
 unsigned (WINAPI *createfile)(const u16*,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned);
 int (WINAPI *closefile)(unsigned);
 unsigned (WINAPI *last)(void);
 unsigned (WINAPI *environment)(u16 *,unsigned);
 unsigned (WINAPI *attributes)(const u16 *);
 unsigned (WINAPI *modulepath)(unsigned,u16 *,unsigned);
 int (WINAPI *readfile)(unsigned,void *,unsigned,unsigned *,unsigned);
 int (WINAPI *writefile)(unsigned,const void *,unsigned,unsigned *,unsigned);
 int (WINAPI *movefile)(const u16 *,const u16 *,unsigned);
 int (WINAPI *deletefile)(const u16 *);
 int (WINAPI *regopen)(unsigned,const u16 *,unsigned,unsigned,unsigned *);
 int (WINAPI *regquery)(unsigned,const u16 *,unsigned,unsigned *,void *,unsigned *);
 int (WINAPI *regclose)(unsigned);
 unsigned (WINAPI *image_size)(unsigned);
 unsigned (WINAPI *pid)(void);
 unsigned (WINAPI *buffer)(uintptr_t,unsigned,unsigned);
 int (WINAPI *service)(const u16 *,void *);
 unsigned (WINAPI *message_wait)(unsigned,const unsigned *,int,unsigned,unsigned);
 unsigned (WINAPI *input_idle)(unsigned,unsigned);
 void *(WINAPI *local_alloc)(unsigned,unsigned);
 void *(WINAPI *local_free)(void *);
 unsigned (WINAPI *filesize)(unsigned,unsigned *);
 unsigned (WINAPI *seek)(unsigned,unsigned,unsigned *,unsigned);
} bridge36;
static volatile bridge36 bridge __attribute__((section(".bridge")));
_Static_assert(sizeof(wui_description144)==432&&sizeof(wui_draw144)==552,"copied UI records");
static const u16 progress[]=u"msctls_progress32";
static unsigned classes;
typedef struct {uint64_t previous;unsigned modal,ended,initialized,automatic,callback;int result;} dialog36;
static int WINAPI dialog_proc36(unsigned,unsigned,u32,u32);
static void global_release36(void*);
typedef struct {
 uint64_t native;
 unsigned id,width,height,style;
 int low,high,pos;
 wui_rect144 damage;
 unsigned invalid,erase,parent;
 int control;
 unsigned char kind,checked;
 unsigned thread,proc,userdata;
 struct class36 *cls;
 unsigned char *extra;
 unsigned extra_size,destroying,created,system_menu,restore_max;
 wui_rect144 normal;
 dialog36 *dialog;
 unsigned owner;
} window36;
static window36 windows[WUI_WINDOWS144];
static unsigned sequence;
static int fail(unsigned error){bridge.error(error);return 0;}
enum { PROGRESS36=1, STATIC36, BUTTON36 };
static const u16 *const names36[]={0,progress,u"static",u"button"};
static unsigned match(const u16 *name){
 if((uintptr_t)name<65536)return 0;
 for(unsigned k=(classes&32)?1:2;k<=BUTTON36;k++){
  for(unsigned i=0;;i++){
   unsigned c=name[i];if(c>='A'&&c<='Z')c+=32;
   if(c!=names36[k][i])break;
   if(!c)return k;
  }
 }
 return 0;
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
static int paint(window36 *w);
#include "window36.inc"
static int child_paint36(window36 *w);
static int paint(window36 *w){
 if(w->cls||w->dialog){w->invalid=1;return 1;}
 if(w->kind!=PROGRESS36)return child_paint36(w);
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
static int change_check36(window36 *w,unsigned value){
 if(value>2)return fail(87);
 if(!check_style36(w->style&15))return fail(50);
 unsigned old=w->checked;w->checked=value;
 if(paint(w))return 1;
 w->checked=old;return 0;
}
static int WINAPI default_proc36(unsigned,unsigned,u32,u32);
static int WINAPI builtin36(unsigned id,unsigned msg,u32 wp,u32 lp){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(msg==0x112||msg==0x10||msg==0x47||msg==0x46||msg==0x18||msg==3||msg==5||(msg>=0x8000&&msg<=0xbfff))return default_proc36(id,msg,wp,lp);
 if(w->kind==BUTTON36){
  if(msg==0xf0)return w->checked;
  if(msg==0xf1){change_check36(w,wp);return 0;}
 }
 if(w->kind!=PROGRESS36&&msg>=0x400)return fail(50);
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
typedef int (WINAPI *proc36)(unsigned,unsigned,u32,u32);
#include "class36.inc"
#include "window-name36.h"
static int WINAPI f_GetClassNameW(unsigned id,u16 *out,int cap){
 if(!out||cap<=0)return fail(87);
 window36 *w=lookup(id);if(!w)return fail(1400);
 const u16 *name=w->dialog?u"#32770":w->cls?w->cls->name:names36[w->kind];
 return copy_class_name36(name,out,cap);
}
static unsigned WINAPI f_GetWindowThreadProcessId(unsigned id,unsigned *pid){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(pid)*pid=bridge.pid();
 return w->thread;
}
#include "local-dispatch36.inc"
#include "proc36.inc"
#include "pos36.inc"
static int WINAPI info(unsigned instance,const u16 *name,u32 *out){
 (void)instance;
 if(!out)return fail(87);
 class36 *c=find_class36(name);
 if(c){*(definition36*)out=c->def;return 1;}
 if(!match(name))return fail(1411);
 for(unsigned i=0;i<10;i++)out[i]=0;
 out[1]=(u32)builtin36;out[9]=(u32)names36[match(name)];return 1;
}
static int WINAPI destroy_menu36(unsigned);
static int WINAPI is_menu36(unsigned);
static void retire36(window36 *w){
 if(w->system_menu&&is_menu36(w->system_menu))destroy_menu36(w->system_menu);
 unsigned id=w->id;w->id=0;
 if(w->cls)w->cls->windows--;
 if(w->dialog){w->dialog->ended=1;if(w->dialog->automatic)global_release36(w->dialog);}
 if(w->extra)bridge.release(w->extra,0,0x8000);
 for(unsigned i=0;i<WUI_WINDOWS144;i++)
  if(windows[i].id&&windows[i].parent==id)retire36(&windows[i]);
}
static int WINAPI destroy(unsigned id){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(w->thread!=bridge.tid()||w->destroying)return fail(5);
 w->destroying=1;
 if((w->cls&&w->created)||w->dialog)message(id,2,0,0);
 for(unsigned i=0;i<WUI_WINDOWS144;i++){
  window36 *child=windows+i;
  if(child->id&&(child->parent==id||child->owner==id)&&!child->destroying)destroy(child->id);
 }
 if(w->cls||w->dialog)message(id,0x82,0,0);
 if(!bridge.call(WUI_DESTROY144,w->native,0)){w->destroying=0;return 0;}
 retire36(w);return 1;
}
static unsigned create_inner36(unsigned ex,const u16 *name,const u16 *title,unsigned style,
 int x,int y,int width,int height,unsigned parent,unsigned menu,unsigned instance,void *param,dialog36 *dialog){
 class36 *cls=dialog?0:find_class36(name);
 unsigned kind=cls||dialog?0:match(name);if(!kind&&!cls&&!dialog)return fail(1407);
 const u16 *class_name=dialog?u"#32770":cls?cls->name:names36[kind];
 window36 *owner=lookup(parent);
 if(owner&&owner->destroying)return fail(1400);
 if(style&0x40000000){if(!owner)return fail(1400);}
 else if(menu)return fail(50);
 else if(parent&&!owner)return fail(1400);
 if(kind==BUTTON36&&(style&15)>1&&!check_style36(style&15))return fail(50);
 if(kind==STATIC36&&(style&31)>2)return fail(50);
 unsigned i=0;while(i<WUI_WINDOWS144&&windows[i].id)i++;
 if(i==WUI_WINDOWS144||sequence>=UINT32_MAX/WUI_WINDOWS144)return fail(1816);
 union {wui_description144 desc;uint64_t handle;} request={0};
 wui_description144 *d=&request.desc;
 d->style=style;d->exstyle=ex;d->visible=!!(style&0x10000000);d->enabled=!(style&0x08000000);
 d->bounds=(wui_rect144){x,y,width,height};
 if(dialog||!(style&0x40000000)){d->owner=owner?owner->native:0;parent=0;}
 else d->parent=owner?owner->native:0;
 for(unsigned k=0;class_name[k];k++)d->class_name[k]=class_name[k];
 if(title)for(unsigned k=0;k<127&&title[k];k++)d->title[k]=title[k];
 if(!bridge.call(WUI_CREATE144,0,&request))return 0;
 window36 *w=&windows[i];
 int original_height=height,original_width=width;
 height=wui_client_height36(height,style,!parent,0);
 width=wui_client_width36(width,style,!parent);
 *w=(window36){.native=request.handle,.id=++sequence*WUI_WINDOWS144+i,.width=width,.height=height,
  .style=style,.high=100,.parent=parent,.control=(int)menu,.kind=kind,.thread=bridge.tid()};
 w->normal=(wui_rect144){x,y,original_width,original_height};
 if(!parent&&owner)w->owner=owner->id;
 if(dialog){
  w->dialog=dialog;w->proc=(u32)dialog_proc36;
 }
 if(cls){
  unsigned id=w->id;
  w->cls=cls;cls->windows++;w->proc=(u32)cls->def.proc;
  w->extra_size=cls->def.win_extra;
  if(w->extra_size){
   w->extra=bridge.allocate(0,w->extra_size,0x3000,4);
   if(!w->extra){destroy(id);return 0;}
  }
  struct {void *param;unsigned instance,menu,parent;int cy,cx,y,x;unsigned style;const u16 *title,*name;unsigned ex;}
   cs={param,instance,menu,parent,original_height,original_width,y,x,style,title,name,ex};
  if(!message(id,0x81,0,(u32)&cs)){if(lookup(id))destroy(id);return 0;}
  if(!lookup(id))return 0;
  w->created=1;
  if(message(id,1,0,(u32)&cs)==-1){if(lookup(id))destroy(id);return 0;}
  if(!lookup(id))return 0;
  if(style&0x10000000)message(id,0x18,1,0);
  if(!lookup(id))return 0;
 }
 if(!paint(w)){destroy(w->id);return 0;}
 return w->id;
}
static unsigned WINAPI create(unsigned ex,const u16 *name,const u16 *title,unsigned style,
 int x,int y,int width,int height,unsigned parent,unsigned menu,unsigned instance,void *param){
 return create_inner36(ex,name,title,style,x,y,width,height,parent,menu,instance,param,0);
}
void *memset(void *dst,int c,unsigned n){
 for(unsigned i=0;i<n;i++)((unsigned char*)dst)[i]=(unsigned char)c;
 return dst;
}
static unsigned WINAPI load_cursor36(unsigned module,const u16 *name){
 unsigned id=(unsigned)name;
 if(module||!wui_stock_cursor36(id))return fail(50);
 return 0x43000000u|id;
}
static unsigned WINAPI set_cursor36(unsigned cursor){
 if(cursor&&(cursor&0xffff0000u)!=0x43000000u)return fail(6);
 int previous=bridge.call(WUI_CURSOR144,cursor&65535,0);
 return previous?0x43000000u|(unsigned)previous:0;
}
#include "images36.inc"
#include "paint36.inc"
#include "text36.inc"
#include "children36.inc"
#include "menutree36.inc"
#include <engine/metrics36.h>
static int WINAPI system_metric36(int index){
 wui_metrics144 m;int value;
 if(!bridge.call(WUI_METRICS144,0,&m))return 0;
 return metric36(&m,index,&value)?value:fail(50);
}
static int WINAPI parameters36(unsigned action,unsigned value,void *out,unsigned flags){
 (void)value;
 if(!out||flags)return fail(87);
 if(action!=0x30)return fail(50);
 wui_metrics144 m;if(!bridge.call(WUI_METRICS144,0,&m))return 0;
 *(rect36*)out=(rect36){0,0,(int)m.width,(int)m.work_height};
 return 1;
}
static int WINAPI caps36(unsigned dc,int index){
 if(!find_image(dc,DC36))return 0;
 wui_metrics144 m;int value;
 if(!bridge.call(WUI_METRICS144,0,&m))return 0;
 return display_cap36(&m,index,&value)?value:fail(50);
}
#include "queue36.inc"
static unsigned WINAPI last_popup36(unsigned id){
 window36 *w=lookup(id);if(!w)return fail(1400);
 uint64_t result=0;
 if(!bridge.call(WUI_LAST_POPUP36,w->native,&result))return 0;
 for(unsigned i=0;i<WUI_WINDOWS144;i++)
  if(windows[i].id&&windows[i].native==result)return windows[i].id;
 return fail(1400);
}
#include "popup36.inc"
#include "global36.inc"
#include "scm-client36.inc"
#include "sid148.inc"
#include "version147.inc"
#include "dialog36.inc"
#include "route36.inc"
#include "loadimage36.inc"
#include "lstrings36.inc"
#include "tempname36.inc"
#include "envvars36.inc"
#include "lookup36.inc"
#include "guidtext36.inc"
#include "processor147.h"
static int WINAPI f_IsProcessorFeaturePresent(unsigned feature){return query_processor147(feature);}
#include "profile36.inc"
static int WINAPI exit_request36(unsigned flags,unsigned reason){
 return bridge.call(WUI_EXIT_REQUEST36,flags|((uint64_t)reason<<32),0);
}
static unsigned timer36(unsigned window,unsigned id,unsigned period,unsigned callback){
 window36 *w=lookup(window);
 if(window&&!w)return fail(1400);
 wui_timer144 timer={id,callback,period,0};
 return bridge.call(WUI_TIMER144,w?w->native:0,&timer);
}
static unsigned WINAPI set_timer36(unsigned window,unsigned id,unsigned period,unsigned callback){
 return timer36(window,id,period?period:10,callback);
}
static int WINAPI kill_timer36(unsigned window,unsigned id){
 return timer36(window,id,0,0);
}
#include "userformat36.inc"
#include "msgbox36.inc"
const void *const exports[] __attribute__((section(".exports")))={init,init_ex,info,create,message,destroy,
 get_dc,release_dc,create_bitmap,delete_bitmap,create_list,destroy_list,list_count,list_size,add_masked,draw_list,
 client_rect,window_rect,to_screen,to_client,is_window,visible,enabled,enable,set_text,get_text,text_length,
 begin_paint,end_paint,invalidate,validate,update_rect,fill_rect,sys_color,solid_brush,indirect_brush,
 draw_text,extent,text_out,text_color,bk_color,bk_mode,
 post,peek,dispatch,post_quit,get_msg,message_pos,
 f_wsprintfA,f_wsprintfW,f_CharNextA,f_CharNextW,f_CharPrevW,indirect_box36,box36,
 item_text36,item_set36,item36,item_check36,item_state36,send_item36,
 system_metric36,parameters36,caps36,
 popup36,is_menu36,append36,menu_count36,menu_id36,menu_enable36,destroy_menu36,track36,
 f_GlobalAlloc,f_GlobalFree,f_GlobalLock,f_GlobalUnlock,f_GlobalSize,f_GlobalFlags,f_GlobalHandle,
 open_clip36,f_CloseClipboard,f_EmptyClipboard,f_SetClipboardData,f_GetClipboardData,
 f_IsClipboardFormatAvailable,f_CountClipboardFormats,f_EnumClipboardFormats,
 owner_clip36,opened_clip36,f_GetClipboardSequenceNumber,
 call_proc36,default_proc36,get_long36,set_long36,load_cursor36,set_cursor36,position36,show36,
 register36,unregister36,class_value36,change_class36,system_menu36,foreground36,
 end_dialog36,modeless36,modal36,exit_request36,set_timer36,kill_timer36,timeout36,find_ex36,
 load_image36,draw_icon36,destroy_icon36,
 create_font36,select_object36,current_object36,
 f_lstrcpyA,f_lstrcpynW,f_lstrcmpiA,f_lstrcmpiW,tempname36,
 env_set36,env_get36,env_expand36,f_GetShortPathNameW,f_SearchPathW,
 f_WritePrivateProfileStringW,f_GetPrivateProfileStringW,f_StringFromGUID2,f_CLSIDFromString,f_IsProcessorFeaturePresent,f_GetPrivateProfileIntW,f_LoadStringW,f_GetClassNameW,f_GetWindowThreadProcessId,last_popup36,translate36,
 f_OpenSCManagerW,f_OpenServiceW,f_QueryServiceStatus,f_CloseServiceHandle,dialog_key36,get_focus36,set_focus36,message_wait36,input_idle36,
 f_SetWindowsHookExW,f_UnhookWindowsHookEx,f_CallNextHookEx,
 f_AllocateAndInitializeSid,f_IsValidSid,f_GetLengthSid,f_EqualSid,f_CopySid,f_ConvertSidToStringSidW,f_ConvertStringSidToSidW,f_GetSidIdentifierAuthority,f_GetSidSubAuthorityCount,f_GetSidSubAuthority,f_FreeSid,
 f_GetFileVersionInfoSizeW,f_GetFileVersionInfoW,f_VerQueryValueW};

