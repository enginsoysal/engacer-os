/* Native display-list DCs. Every retained primitive crosses checked copied IPC. */
typedef struct native_dc144 {struct native_dc144*next;HANDLE handle,window,font;unsigned thread,menu_surface,window_surface,pixel_format1413;uint32_t foreground,background;int background_mode;win_rect144 clip;
#ifdef ENGINE_M14
 image_object144 *bitmap;
 unsigned memory;
 uint32_t stock_pixel;
 unsigned region_active,region_count;
 win_rect144 region[32];
#endif
} native_dc144;
static native_dc144*dcs144;static unsigned dc_serial144,dc_count144;
static native_dc144*dc_lookup144(HANDLE h){lock_enter142(&ui_lock144);for(native_dc144*d=dcs144;d;d=d->next)if(d->handle==h&&d->thread==tid142()){lock_leave142(&ui_lock144);return d;}lock_leave142(&ui_lock144);last8(6);return 0;}
static uint32_t color_native144(uint32_t color){return((color&255)<<16)|(color&0xff00)|((color>>16)&255);}
static int draw_clipped144(native_dc144*d,wui_draw144*draw,win_rect144 clip){
 draw->clip=(wui_rect144){clip.left,clip.top,clip.right-clip.left,clip.bottom-clip.top};
 int64_t status=ui_call144(d->menu_surface?WUI_MENUDRAW145:WUI_DRAW144,d->window,draw,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static int draw_call144(native_dc144*d,wui_draw144*draw){
 if(d->window==DESKTOP_HANDLE148){last8(5);return 0;}
 if(d->window_surface){last8(50);return 0;}
#ifdef ENGINE_M14
 if(d->region_active){
  for(unsigned i=0;i<d->region_count;++i){
   win_rect144 clip=rect_intersection148(d->clip,d->region[i]);
   if(rect_nonempty144(clip)&&!draw_clipped144(d,draw,clip))return 0;
  }
  return 1;
 }
#endif
 return draw_clipped144(d,draw,d->clip);
}
static HANDLE MS f_GetDC(HANDLE h){if(!h)h=DESKTOP_HANDLE148;lock_enter142(&ui_lock144);if(h!=DESKTOP_HANDLE148){ui_window_runtime144*w=ui_window_lookup144(h);if(!w||w->thread!=tid142()){lock_leave142(&ui_lock144);last8(w?50:1400);return 0;}}win_rect144 rect;if(!f_GetClientRect(h,&rect)){lock_leave142(&ui_lock144);return 0;}if(dc_count144==64){lock_leave142(&ui_lock144);last8(1816);return 0;}native_dc144*d=calloc8(1,sizeof(*d));if(!d){lock_leave142(&ui_lock144);last8(8);return 0;}d->handle=UINT64_C(0x4443000000000000)|++dc_serial144;d->window=h;d->thread=tid142();d->foreground=0;d->background=0xffffff;d->background_mode=2;d->font=UINT64_C(0x464f00000000000d);d->clip=rect;d->next=dcs144;dcs144=d;++dc_count144;HANDLE result=d->handle;lock_leave142(&ui_lock144);return result;}
static int MS f_ReleaseDC(HANDLE h,HANDLE handle){(void)h;lock_enter142(&ui_lock144);native_dc144*d=dc_lookup144(handle);
#ifdef ENGINE_M14
 if(d&&d->memory)d=0;
#endif
 if(!d){lock_leave142(&ui_lock144);last8(6);return 0;}native_dc144**link=&dcs144;while(*link!=d)link=&(*link)->next;*link=d->next;
#ifdef ENGINE_M14
 font_select148(d->font,0);
#endif
 free8(d);--dc_count144;lock_leave142(&ui_lock144);return 1;}
#ifdef ENGINE_M14
/* A true full-window metadata DC. Non-client pixel submission is not enabled. */
static HANDLE MS f_GetWindowDC(HANDLE h){HANDLE dc=f_GetDC(h);if(!dc)return 0;win_rect144 r;if(!f_GetWindowRect(h?h:DESKTOP_HANDLE148,&r)){f_ReleaseDC(h,dc);return 0;}native_dc144*d=dc_lookup144(dc);d->window_surface=1;d->clip=(win_rect144){0,0,r.right-r.left,r.bottom-r.top};return dc;}

static int gdi_region_description148(const native_dc144 *dc,win_rect144 *bounds){
 *bounds=(win_rect144){0};
 unsigned parts=dc->region_active?dc->region_count:1,used=0;
 uint64_t area=0;
 for(unsigned i=0;i<parts;++i){
  win_rect144 rect=dc->region_active?rect_intersection148(dc->clip,dc->region[i]):dc->clip;
  if(!rect_nonempty144(rect))continue;
  if(!used)*bounds=rect;
  else *bounds=(win_rect144){bounds->left<rect.left?bounds->left:rect.left,
                            bounds->top<rect.top?bounds->top:rect.top,
                            bounds->right>rect.right?bounds->right:rect.right,
                            bounds->bottom>rect.bottom?bounds->bottom:rect.bottom};
  ++used;
  area+=(uint64_t)((int64_t)rect.right-rect.left)*((int64_t)rect.bottom-rect.top);
 }
 uint64_t box=(uint64_t)((int64_t)bounds->right-bounds->left)*((int64_t)bounds->bottom-bounds->top);
 return !used?1:area==box?2:3;
}

static int MS f_GetClipBox(HANDLE handle,win_rect144 *bounds){
 native_dc144 *dc=dc_lookup144(handle);
 if(!dc||!bounds||sys8(W8_SYS_ACCESS,(uintptr_t)bounds,sizeof(*bounds),2,0,0))return 0;
 return gdi_region_description148(dc,bounds);
}

static int MS f_ExcludeClipRect(HANDLE handle,int left,int top,int right,int bottom){
 native_dc144 *dc=dc_lookup144(handle);
 if(!dc)return 0;
 win_rect144 excluded={left,top,right,bottom},next[32],bounds;
 unsigned count=dc->region_active?dc->region_count:1,kept=0;
 for(unsigned i=0;i<count;++i){
  win_rect144 r=dc->region_active?dc->region[i]:dc->clip;
  win_rect144 cut=rect_intersection148(r,excluded);
  win_rect144 remainder[4]={r,{0},{0},{0}};
  if(rect_nonempty144(cut)){
   remainder[0]=(win_rect144){r.left,r.top,r.right,cut.top};
   remainder[1]=(win_rect144){r.left,cut.bottom,r.right,r.bottom};
   remainder[2]=(win_rect144){r.left,cut.top,cut.left,cut.bottom};
   remainder[3]=(win_rect144){cut.right,cut.top,r.right,cut.bottom};
  }
  for(unsigned j=0;j<4;++j){
   if(!rect_nonempty144(remainder[j]))continue;
   if(kept==sizeof(next)/sizeof(next[0])){last8(1816);return 0;}
   next[kept++]=remainder[j];
  }
 }
 dc->region_active=1;dc->region_count=kept;
 memcpy(dc->region,next,kept*sizeof(next[0]));
 return gdi_region_description148(dc,&bounds);
}

typedef int (MS *monitor_callback148)(HANDLE,HANDLE,win_rect144 *,int64_t);
static int MS f_EnumDisplayMonitors(HANDLE dc,const win_rect144 *clip,monitor_callback148 callback,int64_t data){
 if(!callback||(clip&&sys8(W8_SYS_ACCESS,(uintptr_t)clip,sizeof(*clip),1,0,0))){last8(87);return 0;}
 wui_metrics144 metrics;
 if(!window_metrics144(&metrics))return 0;
 win_rect144 visible={0,0,(int)metrics.width,(int)metrics.height};
 native_dc144 *surface=0;
 if(dc){
  surface=dc_lookup144(dc);
  if(!surface)return 0;
  win_rect144 origin={0};
  if(surface->window!=DESKTOP_HANDLE148){
   if(surface->window_surface){
    if(!f_GetWindowRect(surface->window,&origin))return 0;
   }else if(!f_ClientToScreen(surface->window,&origin))return 0;
  }
  f_OffsetRect(&visible,-origin.left,-origin.top);
  visible=rect_intersection148(visible,surface->clip);
 }
 if(clip)visible=rect_intersection148(visible,*clip);
 if(!rect_nonempty144(visible))return 1;
 if(!surface)return callback(MONITOR_HANDLE148,0,&visible,data);
 HANDLE window=surface->window;
 HANDLE view=surface->window_surface?f_GetWindowDC(window):f_GetDC(window);
 if(!view)return 0;
 native_dc144 *view_surface=dc_lookup144(view);
 view_surface->clip=visible;
 int result=callback(MONITOR_HANDLE148,view,&visible,data);
 f_ReleaseDC(window,view);
 return result;
}
#endif
static int MS f_GetDeviceCaps(HANDLE dc,int index){if(!dc_lookup144(dc))return 0;wui_metrics144 metrics;if(!window_metrics144(&metrics))return 0;switch(index){case 2:case 14:case 36:return 1;case 8:return(int)metrics.width;case 10:return(int)metrics.height;case 12:return 32;case 24:return -1;case 88:case 90:return 96;default:last8(50);return 0;}}
static int MS f_InvalidateRect(HANDLE h,const win_rect144*in,int erase){ui_window_runtime144*w=ui_window_lookup144(h);if(!w||w->thread!=tid142()){last8(w?50:1400);return 0;}win_rect144 client;if(!f_GetClientRect(h,&client))return 0;win_rect144 r=in?*in:client;if(r.left<0)r.left=0;if(r.top<0)r.top=0;if(r.right>client.right)r.right=client.right;if(r.bottom>client.bottom)r.bottom=client.bottom;if(r.left>=r.right||r.top>=r.bottom)return 1;if(w->invalid){if(r.left>w->damage.x)r.left=w->damage.x;if(r.top>w->damage.y)r.top=w->damage.y;if(r.right<w->damage.x+w->damage.width)r.right=w->damage.x+w->damage.width;if(r.bottom<w->damage.y+w->damage.height)r.bottom=w->damage.y+w->damage.height;}w->damage=(wui_rect144){r.left,r.top,r.right-r.left,r.bottom-r.top};w->invalid=1;w->paint_seen148=0;w->erase|=erase!=0;return 1;}
static int MS f_ValidateRect(HANDLE h,const win_rect144*r){ui_window_runtime144*w=ui_window_lookup144(h);if(!w||w->thread!=tid142()){last8(w?50:1400);return 0;}if(r&&w->invalid&&(r->left>w->damage.x||r->top>w->damage.y||r->right<w->damage.x+w->damage.width||r->bottom<w->damage.y+w->damage.height)){last8(50);return 0;}w->invalid=w->erase=0;return 1;}
static int MS f_GetUpdateRect(HANDLE h,win_rect144*out,int erase){(void)erase;ui_window_runtime144*w=ui_window_lookup144(h);if(!w){last8(1400);return 0;}if(out)*out=w->invalid?(win_rect144){w->damage.x,w->damage.y,w->damage.x+w->damage.width,w->damage.y+w->damage.height}:(win_rect144){0,0,0,0};return w->invalid!=0;}
static int paint_peek144(ui_msg144*out,HANDLE window,unsigned first,unsigned last,unsigned remove){(void)remove;if(window==UINT64_MAX||((first||last)&&(0xf<first||0xf>last)))return 0;for(ui_window_runtime144*w=ui_runtime_windows144;w;w=w->next){if(!w->invalid||w->thread!=tid142()||!w->description.visible)continue;HANDLE parent=w->handle;unsigned depth=0;while(window&&parent!=window&&parent&&depth++<WUI_WINDOWS144){ui_window_runtime144*p=ui_window_lookup144(parent);parent=p?p->description.parent:0;}if(window&&parent!=window)continue;w->paint_seen148=1;*out=(ui_msg144){.window=w->handle,.message=0xf};return 1;}return 0;}
static int MS f_UpdateWindow(HANDLE h){ui_window_runtime144*w=ui_window_lookup144(h);if(!w){last8(1400);return 0;}if(w->invalid)f_SendMessageW(h,0xf,0,0);return 1;}
typedef struct {HANDLE dc;int erase;win_rect144 rect;int restore,increment;uint8_t reserved[32];unsigned pad;} native_paint144;
_Static_assert(sizeof(native_paint144)==72,"Win64 PAINTSTRUCT layout");
static HANDLE MS f_BeginPaint(HANDLE h,native_paint144*out){if(!out){last8(87);return 0;}ui_window_runtime144*w=ui_window_lookup144(h);if(!w){last8(1400);return 0;}HANDLE dc=f_GetDC(h);if(!dc)return 0;memset(out,0,sizeof(*out));out->dc=dc;out->erase=(int)w->erase;f_GetClientRect(h,&out->rect);native_dc144*d=dc_lookup144(dc);wui_draw144 clear={.kind=3};if(!draw_call144(d,&clear)){f_ReleaseDC(h,dc);return 0;}f_ValidateRect(h,0);return dc;}
static int MS f_EndPaint(HANDLE h,const native_paint144*paint){if(!paint){last8(87);return 0;}return f_ReleaseDC(h,paint->dc);}
static uint32_t MS f_SetTextColor(HANDLE dc,uint32_t color){native_dc144*d=dc_lookup144(dc);if(!d)return UINT32_MAX;uint32_t old=d->foreground;d->foreground=color&0xffffff;return old;}
static uint32_t MS f_SetBkColor(HANDLE dc,uint32_t color){native_dc144*d=dc_lookup144(dc);if(!d)return UINT32_MAX;uint32_t old=d->background;d->background=color&0xffffff;return old;}
static int MS f_SetBkMode(HANDLE dc,int mode){native_dc144*d=dc_lookup144(dc);if(!d||mode<1||mode>2){last8(87);return 0;}int old=d->background_mode;d->background_mode=mode;return old;}
static unsigned MS f_GetSysColor(int index){switch(index){case 5:case 14:return 0xffffff;case 8:case 18:return 0;case 15:return 0xf0f0f0;case 13:return 0xc77800;case 16:return 0xa0a0a0;default:last8(50);return 0;}}
static HANDLE MS f_GetSysColorBrush(int index){if(index<0||index>30){last8(87);return 0;}return(HANDLE)(unsigned)index+1;}
static int MS f_FillRect(HANDLE dc,const win_rect144*r,HANDLE brush){native_dc144*d=dc_lookup144(dc);if(!d||!r||!brush){last8(87);return 0;}
 uint32_t color;
 if(brush<=31)color=f_GetSysColor((int)brush-1);
 else{
  lock_enter142(&image_lock144);
  image_object144 *solid=image_find144(brush,4);
  if(!solid){lock_leave142(&image_lock144);return 0;}
  color=solid->background;
  lock_leave142(&image_lock144);
 }
 if(r->left>=r->right||r->top>=r->bottom)return 1;int64_t width=(int64_t)r->right-r->left,height=(int64_t)r->bottom-r->top;if(width>16384||height>16384){last8(87);return 0;}wui_draw144 draw={.kind=1,.color=color_native144(color),.bounds={r->left,r->top,(int)width,(int)height}};return draw_call144(d,&draw);}
static int text_command144(const WCHAR*text,int count,wui_draw144*draw){if(count<0||count>159||(!text&&count)){last8(87);return 0;}WCHAR copy[160];if(count)memcpy(copy,text,(unsigned)count*2);copy[count]=0;if(utf16_to8(copy,draw->text,sizeof(draw->text))<0){last8(1113);return 0;}return 1;}
static int MS f_GetTextExtentPoint32W(HANDLE dc,const WCHAR*text,int count,void*out){native_dc144*d=dc_lookup144(dc);if(!d||!out){last8(87);return 0;}wui_draw144 draw={0};
#ifdef ENGINE_M14
 ui_font_metrics148 m;if(!font_info148(d->font,&m,0))return 0;draw.bounds.height=(int)m.em;
#endif
if(!text_command144(text,count,&draw))return 0;int64_t result=ui_call144(WUI_MEASURE144,0,&draw,0);if(result<0){last8((unsigned)-result);return 0;}((int*)out)[0]=(int)(uint32_t)result;((int*)out)[1]=(int)((uint64_t)result>>32);return 1;}
static int MS f_TextOutW(HANDLE dc,int x,int y,const WCHAR*text,int count){native_dc144*d=dc_lookup144(dc);if(!d)return 0;wui_draw144 draw={.kind=2,.color=color_native144(d->foreground),.bounds={x,y,0,16}};
#ifdef ENGINE_M14
 ui_font_metrics148 m;logfont148 lf;if(!font_info148(d->font,&m,&lf))return 0;draw.bounds.height=(int)m.em;
#endif
 if(!text_command144(text,count,&draw))return 0;if(d->background_mode==2){int size[2];if(!f_GetTextExtentPoint32W(dc,text,count,size))return 0;wui_draw144 background={.kind=1,.color=color_native144(d->background),.bounds={x,y,size[0],size[1]}};if(!draw_call144(d,&background))return 0;}if(!draw_call144(d,&draw))return 0;
#ifdef ENGINE_M14
 if(lf.underline||lf.strike){int size[2];if(!f_GetTextExtentPoint32W(dc,text,count,size))return 0;wui_draw144 line={.kind=1,.color=draw.color,.bounds={x,y, size[0],1}};if(lf.underline){line.bounds.y=y+(int)m.ascent+1;if(!draw_call144(d,&line))return 0;}if(lf.strike){line.bounds.y=y+(int)m.ascent/2;if(!draw_call144(d,&line))return 0;}}
#endif
 return 1;}
static int64_t paint_default144(HANDLE h){native_paint144 paint;HANDLE dc=f_BeginPaint(h,&paint);if(!dc)return 0;ui_window_runtime144*w=ui_window_lookup144(h);if(w&&w->class_->definition.background)f_FillRect(dc,&paint.rect,w->class_->definition.background);f_EndPaint(h,&paint);return 0;}

static void paint_changed144(HANDLE h,unsigned message){if(message==5){ui_window_runtime144*w=ui_window_lookup144(h);if(w&&!w->description.parent&&w->menu)menu_paint145(h);}if(message==5||message==0xc||message==0x30||message==0x18||message==0x444||message==0x401||message==0x104d||message==0x104c||message==0x1074||message==0x1008||message==0x1009||message==0x102b||message==0x1061||message==0x41f||message==0x404||message==0x40b)f_InvalidateRect(h,0,1);}
static void paint_release144(HANDLE h){lock_enter142(&ui_lock144);native_dc144**link=&dcs144;while(*link){native_dc144*d=*link;if(d->window==h){*link=d->next;
#ifdef ENGINE_M14
 font_select148(d->font,0);
#endif
 free8(d);--dc_count144;}else link=&d->next;}lock_leave142(&ui_lock144);}

static uint64_t MS f_SetTimer(HANDLE window,uint64_t id,unsigned interval,void*callback){if(id>INT64_MAX){last8(87);return 0;}wui_timer144 timer={id,(uint64_t)(uintptr_t)callback,interval?interval:10,0};int64_t result=ui_call144(WUI_TIMER144,window,&timer,0);if(result<0){last8((unsigned)-result);return 0;}return(uint64_t)result;}
static int MS f_KillTimer(HANDLE window,uint64_t id){wui_timer144 timer={.id=id};int64_t result=ui_call144(WUI_TIMER144,window,&timer,0);if(result<0){last8((unsigned)-result);return 0;}return(int)result;}
