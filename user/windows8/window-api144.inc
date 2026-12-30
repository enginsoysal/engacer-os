/* Compatibility coordinates are 96-DPI logical units; the compositor applies the native display scale. */
typedef struct {int left,top,right,bottom;} win_rect144;

static int MS f_SetRect(win_rect144 *out,int left,int top,int right,int bottom){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return 0;
 *out=(win_rect144){left,top,right,bottom};
 return 1;
}

static int MS f_SetRectEmpty(win_rect144 *out){return f_SetRect(out,0,0,0,0);}

static int MS f_OffsetRect(win_rect144 *rect,int x,int y){
 if(!rect||sys8(W8_SYS_ACCESS,(uintptr_t)rect,sizeof(*rect),3,0,0))return 0;
 *rect=(win_rect144){
  (int32_t)((uint32_t)rect->left+(uint32_t)x),(int32_t)((uint32_t)rect->top+(uint32_t)y),
  (int32_t)((uint32_t)rect->right+(uint32_t)x),(int32_t)((uint32_t)rect->bottom+(uint32_t)y)
 };
 return 1;
}

static int rect_nonempty144(win_rect144 rect){
 return rect.left<rect.right&&rect.top<rect.bottom;
}

#ifdef ENGINE_M14
static win_rect144 rect_intersection148(win_rect144 a,win_rect144 b){
 win_rect144 result={a.left>b.left?a.left:b.left,a.top>b.top?a.top:b.top,
                     a.right<b.right?a.right:b.right,a.bottom<b.bottom?a.bottom:b.bottom};
 return rect_nonempty144(result)?result:(win_rect144){0};
}

static int MS f_IntersectRect(win_rect144 *out,const win_rect144 *a,const win_rect144 *b){
 if(!out||!a||!b||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)a,sizeof(*a),1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)b,sizeof(*b),1,0,0))return 0;
 *out=rect_intersection148(*a,*b);
 return rect_nonempty144(*out);
}
#endif

static int MS f_UnionRect(win_rect144 *out,const win_rect144 *a,const win_rect144 *b){
 if(!out||!a||!b||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)a,sizeof(*a),1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)b,sizeof(*b),1,0,0))return 0;
 win_rect144 left=*a,right=*b;
 int left_present=rect_nonempty144(left),right_present=rect_nonempty144(right);
 if(!left_present)*out=right_present?right:(win_rect144){0};
 else if(!right_present)*out=left;
 else *out=(win_rect144){
  left.left<right.left?left.left:right.left,
  left.top<right.top?left.top:right.top,
  left.right>right.right?left.right:right.right,
  left.bottom>right.bottom?left.bottom:right.bottom
 };
 return left_present||right_present;
}
static unsigned window_metrics144(wui_metrics144*out){int64_t status=ui_call144(WUI_METRICS144,0,out,0);if(status<0){last8((unsigned)-status);return 0;}return 1;}
typedef struct {
 WCHAR device[32];
 uint16_t spec_version,driver_version,size,driver_extra;
 uint32_t fields;
 uint8_t display_options[16];
 uint16_t printer_options[5];
 WCHAR form_name[32];
 uint16_t log_pixels;
 uint32_t bits_per_pixel,width,height,flags,frequency;
 uint32_t extended[8];
} win_display_mode144;
_Static_assert(sizeof(win_display_mode144)==220,"Win64 DEVMODEW size");
_Static_assert(offsetof(win_display_mode144,bits_per_pixel)==168,"Win64 DEVMODEW display fields");

#ifdef ENGINE_M14
static const WCHAR display_adapter148[]=u"\\\\.\\DISPLAY1";
static unsigned display_adapter_name148(const WCHAR *name){
 return !name||((uintptr_t)name>65535&&ui_class_name_equal144(display_adapter148,name));
}
#endif
static int MS f_EnumDisplaySettingsW(const WCHAR *device,unsigned index,win_display_mode144 *out){
#ifdef ENGINE_M14
 if(!display_adapter_name148(device)||(index!=0&&index!=UINT32_MAX&&index!=UINT32_MAX-1))return 0;
#else
 if(device||(index!=0&&index!=UINT32_MAX))return 0;
#endif
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),3,0,0)||
    out->size!=sizeof(*out))return 0;
 wui_display_mode144 mode;
 if(ui_call144(WUI_METRICS144,0,&mode,1)<0)return 0;
 *out=(win_display_mode144){
  .size=sizeof(*out),.fields=0x1c0000,
  .bits_per_pixel=mode.bits_per_pixel,.width=mode.width,.height=mode.height
 };
#ifdef ENGINE_M14
 memcpy(out->device,display_adapter148,sizeof(display_adapter148));
#endif
 return 1;
}
static HANDLE MS f_GetDesktopWindow(void){wui_metrics144 metrics;return window_metrics144(&metrics)?DESKTOP_HANDLE148:0;}
#ifdef ENGINE_M14
#define WINDOW_STATION1411 UINT64_C(0x5753540000000001)
static int MS f_InSendMessage(void){
 // The window dispatcher accepts synchronous sends only on the owning thread.
 return 0;
}
static HANDLE MS f_GetProcessWindowStation(void){
 wui_metrics144 metrics;
 if(!window_metrics144(&metrics)){last8(6);return 0;}
 return WINDOW_STATION1411;
}
static int MS f_GetUserObjectInformationW(HANDLE object,int index,void *output,
                                          unsigned capacity,unsigned *needed){
 if(object!=WINDOW_STATION1411){last8(6);return 0;}
 unsigned flags[3]={0,0,1};
 const void *value;
 unsigned bytes;
 switch(index){
 case 1:value=flags;bytes=sizeof(flags);break;
 case 2:value=u"WinSta0";bytes=sizeof(u"WinSta0");break;
 case 3:value=u"WindowStation";bytes=sizeof(u"WindowStation");break;
 default:last8(87);return 0;
 }
 if(needed){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)needed,sizeof(*needed),2,0,0)){last8(998);return 0;}
  *needed=bytes;
 }
 if(!output||capacity<bytes){last8(122);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)output,bytes,2,0,0)){last8(998);return 0;}
 memcpy(output,value,bytes);
 return 1;
}
#endif
#include <engine/metrics36.h>
static int MS f_GetSystemMetrics(int index){wui_metrics144 metrics;if(!window_metrics144(&metrics))return 0;int value;if(!metric36(&metrics,index,&value)){last8(50);return 0;}return value;}
static int MS f_AdjustWindowRectEx(win_rect144*out,unsigned style,int menu,unsigned exstyle){
 if(!out||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,sizeof(*out),3,0,0)){last8(87);return 0;}
 unsigned child=(style&0x40000000u)!=0;if(exstyle||(child&&menu)||(!child&&(style&0x00c00000u)!=0x00c00000u)){last8(50);return 0;}
 int border=style&0x00800000u?1:0,top=child?border:40+(menu?24:0),bottom=child?border:1;
 int64_t left=(int64_t)out->left-border,right=(int64_t)out->right+border,upper=(int64_t)out->top-top,lower=(int64_t)out->bottom+bottom;
 if(left<INT32_MIN||left>INT32_MAX||right<INT32_MIN||right>INT32_MAX||upper<INT32_MIN||upper>INT32_MAX||lower<INT32_MIN||lower>INT32_MAX){last8(87);return 0;}
 *out=(win_rect144){(int)left,(int)upper,(int)right,(int)lower};return 1;
}
static int MS f_AdjustWindowRect(win_rect144*out,unsigned style,int menu){return f_AdjustWindowRectEx(out,style,menu,0);}
static unsigned window_view144(HANDLE handle,wui_view144*out){if(handle==DESKTOP_HANDLE148){wui_metrics144 metrics;if(!window_metrics144(&metrics))return 0;memset(out,0,sizeof(*out));out->handle=handle;out->description.bounds=(wui_rect144){0,0,(int)metrics.width,(int)metrics.height};out->description.style=0x10000000;out->description.visible=out->description.enabled=1;ui_wide144(out->description.class_name,64,u"Desktop");return 1;}int64_t status=ui_call144(WUI_QUERY144,handle,out,0);if(status<0){last8((unsigned)-status);return 0;}return 1;}
static int MS f_IsWindowVisible(HANDLE handle){
 for(unsigned depth=0;depth<WUI_WINDOWS144;depth++){
  wui_view144 view;
  if(!window_view144(handle,&view)||!view.description.visible)return 0;
  if(!view.description.parent)return 1;
  handle=view.description.parent;
 }
 last8(87);return 0;
}
static int MS f_GetClientRect(HANDLE handle,win_rect144*out){if(!out){last8(87);return 0;}wui_view144 v;if(!window_view144(handle,&v))return 0;int width=wui_client_width36(v.description.bounds.width,v.description.style,!v.description.parent&&handle!=DESKTOP_HANDLE148),height=wui_client_height36(v.description.bounds.height,v.description.style,!v.description.parent&&handle!=DESKTOP_HANDLE148,(int)v.menu_height);if(v.description.style&0x20000000u)width=height=0;*out=(win_rect144){0,0,width>0?width:0,height>0?height:0};return 1;}
static int MS f_GetWindowRect(HANDLE handle,win_rect144*out){if(!out){last8(87);return 0;}wui_view144 v;if(!window_view144(handle,&v))return 0;int64_t x=v.description.bounds.x,y=v.description.bounds.y;unsigned width=(unsigned)v.description.bounds.width,height=(unsigned)v.description.bounds.height;HANDLE parent=v.description.parent;
 for(unsigned depth=0;parent;++depth){if(depth>=WUI_WINDOWS144||!window_view144(parent,&v))return 0;x+=v.description.bounds.x;y+=v.description.bounds.y;int border=v.description.style&0x00800000?1:0;x+=v.description.parent?border:1;y+=v.description.parent?border:40+(int)v.menu_height;parent=v.description.parent;}
 if(x<INT32_MIN||y<INT32_MIN||x+width>INT32_MAX||y+height>INT32_MAX){last8(87);return 0;}*out=(win_rect144){(int)x,(int)y,(int)(x+width),(int)(y+height)};return 1;
}
static int window_origin144(HANDLE handle,int*x,int*y){if(handle==DESKTOP_HANDLE148){*x=*y=0;return 1;}win_rect144 r;wui_view144 v;if(!f_GetWindowRect(handle,&r)||!window_view144(handle,&v))return 0;int border=v.description.style&0x00800000?1:0;*x=r.left+(v.description.parent?border:1);*y=r.top+(v.description.parent?border:40+(int)v.menu_height);return 1;}
static int window_point144(HANDLE handle,void*point,int direction){if(!point){last8(87);return 0;}int x,y;if(!window_origin144(handle,&x,&y))return 0;int*p=point;int64_t a=(int64_t)p[0]+(int64_t)direction*x,b=(int64_t)p[1]+(int64_t)direction*y;if(a<INT32_MIN||a>INT32_MAX||b<INT32_MIN||b>INT32_MAX){last8(87);return 0;}p[0]=(int)a;p[1]=(int)b;return 1;}
static int MS f_ClientToScreen(HANDLE handle,void*point){return window_point144(handle,point,1);}
static int MS f_ScreenToClient(HANDLE handle,void*point){return window_point144(handle,point,-1);}
#ifdef ENGINE_M14
#include "map-points148.inc"
#endif
static int MS f_UpdateWindow(HANDLE);
static int MS f_MoveWindow(HANDLE handle,int x,int y,int width,int height,int repaint){
 lock_enter142(&ui_lock144);
 ui_window_runtime144 *w=ui_window_lookup144(handle);
 if(!w||w->thread!=tid142()||!ui_refresh144(w)){
  lock_leave142(&ui_lock144);
  last8(w?5:1400);
  return 0;
 }
 wui_description144 previous=w->description;
 w->description.bounds=(wui_rect144){x,y,width,height};
 unsigned ok=ui_sync144(w);
 if(!ok)w->description=previous;
 lock_leave142(&ui_lock144);
 if(!ok)return 0;
 f_SendMessageW(handle,3,0,(x&65535)|((int64_t)(y&65535)<<16));
 win_rect144 client;
 if(f_GetClientRect(handle,&client))
  send_message144(handle,5,0,(client.right&65535)|((int64_t)(client.bottom&65535)<<16),repaint!=0);
 if(repaint)f_UpdateWindow(handle);
 return 1;
}
static HANDLE MS f_GetDlgItem(HANDLE parent,int id){lock_enter142(&ui_lock144);HANDLE result=0;for(ui_window_runtime144*w=ui_runtime_windows144;w;w=w->next)if(w->description.parent==parent&&w->id==id){result=w->handle;break;}lock_leave142(&ui_lock144);if(!result)last8(1421);return result;}
static int64_t MS f_SendDlgItemMessageW(HANDLE parent,int id,unsigned message,uint64_t wp,int64_t lp){HANDLE child=f_GetDlgItem(parent,id);return child?f_SendMessageW(child,message,wp,lp):0;}
static int MS f_SetDlgItemTextW(HANDLE parent,int id,const WCHAR*text){HANDLE child=f_GetDlgItem(parent,id);return child?f_SetWindowTextW(child,text):0;}
static int MS f_IsWindowEnabled(HANDLE handle){wui_view144 v;return window_view144(handle,&v)?(int)v.description.enabled:0;}
static int MS f_EnableWindow(HANDLE handle,int enable){lock_enter142(&ui_lock144);ui_window_runtime144*w=ui_window_lookup144(handle);if(!w||w->thread!=tid142()||!ui_refresh144(w)){lock_leave142(&ui_lock144);last8(w?5:1400);return 0;}unsigned old=w->description.enabled;w->description.enabled=enable!=0;if(enable)w->description.style&=~0x08000000u;else w->description.style|=0x08000000u;unsigned ok=ui_sync144(w);lock_leave142(&ui_lock144);if(ok&&old!=(unsigned)(enable!=0))f_SendMessageW(handle,10,enable!=0,0);return !old;}
static int MS f_IsZoomed(HANDLE handle){wui_view144 v;return window_view144(handle,&v)&&(v.description.style&0x01000000u)!=0;}
static unsigned MS f_GetDialogBaseUnits(void){wui_metrics144 m;return window_metrics144(&m)?(m.base_x&65535)|(m.base_y<<16):0;}
static int MS f_MapDialogRect(HANDLE handle,win_rect144*rect){if(!rect||!f_IsWindow(handle)){last8(87);return 0;}unsigned units=f_GetDialogBaseUnits();int64_t values[4]={(int64_t)rect->left*(units&65535)/4,(int64_t)rect->top*(units>>16)/8,(int64_t)rect->right*(units&65535)/4,(int64_t)rect->bottom*(units>>16)/8};for(unsigned i=0;i<4;++i)if(values[i]<INT32_MIN||values[i]>INT32_MAX){last8(87);return 0;}*rect=(win_rect144){(int)values[0],(int)values[1],(int)values[2],(int)values[3]};return 1;}
static int MS f_SystemParametersInfoW(unsigned action,unsigned value,void*out,unsigned flags){(void)value;if(!out||flags){last8(87);return 0;}wui_metrics144 m;if(!window_metrics144(&m))return 0;if(action==0x30){*(win_rect144*)out=(win_rect144){0,0,(int)m.width,(int)m.work_height};return 1;}last8(50);return 0;}
#ifdef ENGINE_M14
static int MS f_SystemParametersInfoA(unsigned action,unsigned value,void*out,unsigned flags){
 /* SPI_GETWORKAREA uses the same RECT on both entry points. */
 if(action!=0x30){last8(50);return 0;}
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(win_rect144),2,0,0)){last8(998);return 0;}
 return f_SystemParametersInfoW(action,value,out,flags);
}
#endif
static HANDLE MS f_MonitorFromWindow(HANDLE handle,unsigned flags){if(flags>2){last8(87);return 0;}if(!f_IsWindow(handle)&&!flags)return 0;return UINT64_C(0x4d000001);}
#ifdef ENGINE_M14
#include "monitor148.inc"
static int MS f_GetMonitorInfoA(HANDLE monitor,void*out){return monitor_info148(monitor,out,0);}
#else
static int MS f_GetMonitorInfoA(HANDLE monitor,void*out){if(monitor!=UINT64_C(0x4d000001)||!out||(*(unsigned*)out!=40&&*(unsigned*)out!=72)){last8(87);return 0;}wui_metrics144 m;if(!window_metrics144(&m))return 0;win_rect144*r=(void*)((uint8_t*)out+4);r[0]=(win_rect144){0,0,(int)m.width,(int)m.height};r[1]=(win_rect144){0,0,(int)m.width,(int)m.work_height};*(unsigned*)((uint8_t*)out+36)=1;if(*(unsigned*)out==72){memset((uint8_t*)out+40,0,32);copy8((char*)out+40,"Engacer Display",32);}return 1;}
#endif
static int MS f_GetCursorPos(void*out){if(!out){last8(87);return 0;}wui_metrics144 m;if(!window_metrics144(&m))return 0;((int*)out)[0]=(int)m.pointer_x;((int*)out)[1]=(int)m.pointer_y;return 1;}
static HANDLE MS f_LoadCursorW(HANDLE module,const WCHAR*name){if(module||(uintptr_t)name>65535){last8(50);return 0;}unsigned id=(unsigned)(uintptr_t)name;if(!wui_stock_cursor36(id)){last8(50);return 0;}return UINT64_C(0x43000000)|id;}
static HANDLE MS f_SetCursor(HANDLE cursor){if(cursor&&(cursor&~UINT64_C(0xffff))!=UINT64_C(0x43000000)){last8(6);return 0;}int64_t old=ui_call144(WUI_CURSOR144,cursor&65535,0,0);if(old<0){last8((unsigned)-old);return 0;}return old?UINT64_C(0x43000000)|(unsigned)old:0;}

static unsigned MS f_RegisterClipboardFormatW(const WCHAR*name){if(!name){last8(87);return 0;}int64_t result=ui_call144(WUI_CLIPFORMAT144,0,(void*)name,0);if(result<0){last8((unsigned)-result);return 0;}return(unsigned)result;}
static int MS f_GetClipboardFormatNameW(unsigned format,WCHAR*out,int capacity){if(capacity<=0){last8(87);return 0;}int64_t result=ui_call144(WUI_CLIPNAME144,format,out,(unsigned)capacity);if(result<0){last8((unsigned)-result);return 0;}return(int)result;}

static HANDLE MS f_GetFocus(void){int64_t result=ui_call144(WUI_FOCUS144,0,0,1);if(result<0){last8((unsigned)-result);return 0;}return(HANDLE)result;}
static HANDLE MS f_SetFocus(HANDLE window){int64_t result=ui_call144(WUI_FOCUS144,window,0,0);if(result<0){last8((unsigned)-result);return 0;}HANDLE previous=(HANDLE)result;if(previous!=window){if(previous)f_SendMessageW(previous,8,window,0);if(window&&f_GetFocus()==window)f_SendMessageW(window,7,previous,0);}return previous;}
#ifdef ENGINE_M14
static int MS f_SetForegroundWindow(HANDLE window){int64_t result=ui_call144(WUI_FOREGROUND148,window,0,0);if(result<0){last8((unsigned)-result);return 0;}return(int)result;}
static HANDLE MS f_GetLastActivePopup(HANDLE window){
 int64_t rc=ui_call144(WUI_LAST_POPUP36,window,0,0);
 if(rc<0){last8((unsigned)-rc);return 0;}
 return (HANDLE)rc;
}
static HANDLE MS f_GetForegroundWindow(void){int64_t result=ui_call144(WUI_FOREGROUND148,0,0,1);if(result<0){last8((unsigned)-result);return 0;}return(HANDLE)result;}
#endif
static HANDLE MS f_GetCapture(void){int64_t result=ui_call144(WUI_CAPTURE144,0,0,1);if(result<0){last8((unsigned)-result);return 0;}return(HANDLE)result;}
static HANDLE MS f_SetCapture(HANDLE window){int64_t result=ui_call144(WUI_CAPTURE144,window,0,0);if(result<0){last8((unsigned)-result);return 0;}if((HANDLE)result!=window&&result)f_SendMessageW((HANDLE)result,0x215,0,(int64_t)window);return(HANDLE)result;}
static int MS f_ReleaseCapture(void){HANDLE previous=f_GetCapture();int64_t result=ui_call144(WUI_CAPTURE144,0,0,2);if(result<0){last8((unsigned)-result);return 0;}if(previous)f_SendMessageW(previous,0x215,0,0);return(int)result;}

typedef struct {unsigned length,flags,show;int min_x,min_y,max_x,max_y;win_rect144 normal;} window_placement144;
_Static_assert(sizeof(window_placement144)==44,"Win64 WINDOWPLACEMENT layout");
static int MS f_GetWindowPlacement(HANDLE handle,window_placement144*out){if(!out||out->length!=44){last8(87);return 0;}lock_enter142(&ui_lock144);ui_window_runtime144*w=ui_window_lookup144(handle);if(!w||!ui_refresh144(w)){lock_leave142(&ui_lock144);last8(1400);return 0;}if(ui_call144(WUI_NORMAL144,handle,&w->normal_bounds,0)<0){lock_leave142(&ui_lock144);last8(1400);return 0;}w->restore_max=(unsigned)ui_call144(WUI_NORMAL144,handle,0,2);wui_rect144 normal=w->normal_bounds;*out=(window_placement144){44,0,w->description.style&0x20000000u?2u:w->description.style&0x01000000u?3u:1u,-1,-1,-1,-1,{normal.x,normal.y,normal.x+normal.width,normal.y+normal.height}};lock_leave142(&ui_lock144);return 1;}
static int MS f_SetWindowPlacement(HANDLE handle,const window_placement144*in){if(!in||in->length!=44||(in->flags&~3u)||in->show>11){last8(87);return 0;}if(in->flags&1u){last8(50);return 0;}int64_t width=(int64_t)in->normal.right-in->normal.left,height=(int64_t)in->normal.bottom-in->normal.top;if(width<0||height<0||width>16384||height>16384||in->normal.left< -32768||in->normal.left>32767||in->normal.top< -32768||in->normal.top>32767){last8(87);return 0;}lock_enter142(&ui_lock144);ui_window_runtime144*w=ui_window_lookup144(handle);if(!w||w->thread!=tid142()){lock_leave142(&ui_lock144);last8(w?5:1400);return 0;}unsigned move=!(w->description.style&0x21000000u);w->normal_bounds=(wui_rect144){in->normal.left,in->normal.top,(int)width,(int)height};w->restore_max=(in->flags&2)!=0;if(ui_call144(WUI_NORMAL144,handle,&w->normal_bounds,1)<0){lock_leave142(&ui_lock144);last8(87);return 0;}lock_leave142(&ui_lock144);if(move&&!f_MoveWindow(handle,in->normal.left,in->normal.top,(int)width,(int)height,1))return 0;if(ui_call144(WUI_NORMAL144,handle,(void*)(uintptr_t)((in->flags&2u)!=0),3)<0){last8(1400);return 0;}unsigned previous;return show_window144(handle,(int)in->show,&previous);}

#include "window-position148.inc"
