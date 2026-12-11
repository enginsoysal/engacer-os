/* Offscreen WGL color targets backed by the native VirGL context. */
typedef struct {
 HANDLE handle,dc;
 unsigned thread,bound,error;
 int width,height;
 uint32_t color;
 unsigned scissor_enabled;
 int scissor_x,scissor_y,scissor_width,scissor_height;
} wgl_context1413;
static wgl_context1413 wgl_contexts1413[2];

typedef struct {
 uint16_t size,version;
 uint32_t flags;
 uint8_t pixel_type,color_bits,channels[8],accum[5],depth,stencil,aux,layer,reserved;
 uint32_t layer_masks[3];
} pixel_format1413;
_Static_assert(sizeof(pixel_format1413)==40,"Win64 PIXELFORMATDESCRIPTOR size");

static int MS f_ChoosePixelFormat(HANDLE dc,const pixel_format1413 *format){
 native_dc144 *target=dc_lookup144(dc);
 if(!target)return 0;
 if(!format||sys8(W8_SYS_ACCESS,(uintptr_t)format,sizeof(*format),1,0,0)||
    format->size!=sizeof(*format)||format->version!=1){last8(87);return 0;}
 if(format->pixel_type||format->color_bits!=32||format->depth||format->stencil||
    format->accum[0]||format->aux||format->layer){last8(50);return 0;}
 if(format->flags==0x20)return 1;
 if(format->flags==0x25&&target->window!=DESKTOP_HANDLE148&&!target->window_surface)return 2;
 last8(50);
 return 0;
}
static unsigned *wgl_format_slot1413(native_dc144 *target){
 if(target->window==DESKTOP_HANDLE148||target->window_surface)return &target->pixel_format1413;
 ui_window_runtime144 *window=ui_window_lookup144(target->window);
 return window?&window->pixel_format1413:0;
}
static unsigned wgl_format1413(native_dc144 *target){
 unsigned *slot=wgl_format_slot1413(target);
 return slot?*slot:0;
}
static int MS f_SetPixelFormat(HANDLE dc,int index,const pixel_format1413 *format){
 native_dc144 *target=dc_lookup144(dc);
 if(!target)return 0;
 unsigned *slot=wgl_format_slot1413(target);
 if(!slot||*slot||index<1||index>2){last8(87);return 0;}
 if(f_ChoosePixelFormat(dc,format)!=index)return 0;
 *slot=(unsigned)index;
 return 1;
}
static wgl_context1413 *wgl_lookup1413(HANDLE handle){
 unsigned thread=tid142();
 for(unsigned i=0;i<2;++i){
  wgl_context1413 *context=wgl_contexts1413+i;
  if(context->thread==thread&&context->handle&&(handle?context->handle==handle:context->bound))return context;
 }
 return 0;
}
static HANDLE MS f_wglCreateContext(HANDLE dc){
 native_dc144 *target=dc_lookup144(dc);
 if(!target)return 0;
 unsigned format=wgl_format1413(target);
 if(!format){last8(2000);return 0;}
 int width=4,height=4;
 if(format==2){
  win_rect144 client;
  if(!f_GetClientRect(target->window,&client))return 0;
  width=client.right-client.left;
  height=client.bottom-client.top;
  if(width<1||height<1||width>GPU1413_MAX_WIDTH||height>GPU1413_MAX_HEIGHT){last8(87);return 0;}
 }
 lock_enter142(&ui_lock144);
 HANDLE handle=0;
 for(unsigned i=0;i<2;++i){
  if(wgl_contexts1413[i].handle)continue;
  int64_t result=gpu_api1413(W8_GPU_CREATE1413,(unsigned)width,(unsigned)height);
  if(result>0){
   handle=(HANDLE)result;
   wgl_contexts1413[i]=(wgl_context1413){.handle=handle,.dc=dc,.thread=tid142(),
                                       .width=width,.height=height,.scissor_width=width,.scissor_height=height};
  }
  break;
 }
 lock_leave142(&ui_lock144);
 return handle;
}
static int MS f_wglMakeCurrent(HANDLE dc,HANDLE handle){
 lock_enter142(&ui_lock144);
 wgl_context1413 *previous=wgl_lookup1413(0);
 if(previous)previous->bound=0;
 wgl_context1413 *next=handle?wgl_lookup1413(handle):0;
 int ok=!handle||(next&&next->dc==dc&&dc_lookup144(dc));
 if(ok&&next)next->bound=1;
 lock_leave142(&ui_lock144);
 if(!ok)last8(6);
 return ok;
}
static int MS f_wglDeleteContext(HANDLE handle){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=handle?wgl_lookup1413(handle):0;
 int64_t status=context?(int64_t)sys8(W8_SYS_GPU1413,W8_GPU_DELETE1413,handle,0,0,0):-6;
 /* A device reset can invalidate the kernel object before its WGL owner deletes it. */
 int ok=context&&(status==0||status==-6);
 if(ok||status==-1117)*context=(wgl_context1413){0};
 lock_leave142(&ui_lock144);
 if(!ok)last8((unsigned)-status);
 return ok;
}
static void wgl_thread_exit1413(void){
 lock_enter142(&ui_lock144);
 unsigned thread=tid142();
 for(unsigned i=0;i<2;++i){
  if(!wgl_contexts1413[i].handle||wgl_contexts1413[i].thread!=thread)continue;
  f_EngacerGpuDeleteContext(wgl_contexts1413[i].handle);
  wgl_contexts1413[i]=(wgl_context1413){0};
 }
 lock_leave142(&ui_lock144);
}
static unsigned __attribute__((target("sse2"))) wgl_color_byte1413(float value){
 if(!(value>0.0f))return 0;
 return value>=1.0f?255:(unsigned)(value*255.0f+0.5f);
}
static void MS __attribute__((target("sse2"))) f_glClearColor(float red,float green,float blue,float alpha){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=wgl_lookup1413(0);
 if(context)context->color=(wgl_color_byte1413(alpha)<<24)|(wgl_color_byte1413(red)<<16)|
                            (wgl_color_byte1413(green)<<8)|wgl_color_byte1413(blue);
 lock_leave142(&ui_lock144);
}
static int wgl_resize1413(wgl_context1413 *context,native_dc144 *target){
 if(!target)return 0;
 if(wgl_format1413(target)!=2)return 1;
 win_rect144 client;
 if(!f_GetClientRect(target->window,&client))return 0;
 int width=client.right-client.left,height=client.bottom-client.top;
 if(width==context->width&&height==context->height)return 1;
 if(width<1||height<1||width>GPU1413_MAX_WIDTH||height>GPU1413_MAX_HEIGHT){last8(87);return 0;}
 int64_t result=(int64_t)sys8(W8_SYS_GPU1413,W8_GPU_RESIZE1413,context->handle,width,height,0);
 if(result<0){last8((unsigned)-result);return 0;}
 context->width=width;
 context->height=height;
 return 1;
}
static void MS f_glScissor(int x,int y,int width,int height){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=wgl_lookup1413(0);
 if(context){
  if(width<0||height<0){
   if(!context->error)context->error=0x501;
  }else{
   context->scissor_x=x;
   context->scissor_y=y;
   context->scissor_width=width;
   context->scissor_height=height;
  }
 }
 lock_leave142(&ui_lock144);
}
static void wgl_scissor_enable1413(unsigned capability,unsigned enable){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=wgl_lookup1413(0);
 if(context){
  if(capability==0x0c11)context->scissor_enabled=enable;
  else if(!context->error)context->error=0x500;
 }
 lock_leave142(&ui_lock144);
}
static void MS f_glEnable(unsigned capability){wgl_scissor_enable1413(capability,1);}
static void MS f_glDisable(unsigned capability){wgl_scissor_enable1413(capability,0);}

static int wgl_clear1413(wgl_context1413 *context){
 if(!context->scissor_enabled)return f_EngacerGpuClear(context->handle,context->color);
 int64_t x=context->scissor_x,y=context->scissor_y;
 int64_t right=x+context->scissor_width,top=y+context->scissor_height;
 if(x<0)x=0;
 if(y<0)y=0;
 if(right>context->width)right=context->width;
 if(top>context->height)top=context->height;
 if(right<=x||top<=y)return 1;
 gpu1413_rect rect={(uint32_t)x,(uint32_t)(context->height-top),
                   (uint32_t)(right-x),(uint32_t)(top-y),context->color};
 return (int64_t)sys8(W8_SYS_GPU1413,W8_GPU_RECT1413,context->handle,(uintptr_t)&rect,0,0)==0;
}

static void MS f_glClear(unsigned mask){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=wgl_lookup1413(0);
 if(context&&mask){
  unsigned error=mask!=0x4000?0x501:
    (!wgl_resize1413(context,dc_lookup144(context->dc))||
     !wgl_clear1413(context)?0x502:0);
  if(!context->error)context->error=error;
 }
 lock_leave142(&ui_lock144);
}
static uint32_t *wgl_readback1413(const wgl_context1413 *context){
 unsigned count=(unsigned)(context->width*context->height);
 uint32_t *pixels=alloc8(count*sizeof(*pixels));
 if(!pixels){last8(8);return 0;}
 int64_t status=(int64_t)sys8(W8_SYS_GPU1413,W8_GPU_READ1413,context->handle,(uintptr_t)pixels,count,0);
 if(!status)return pixels;
 free8(pixels);
 last8((unsigned)-status);
 return 0;
}
static void MS f_glReadPixels(int x,int y,int width,int height,unsigned format,unsigned type,uint32_t *output){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=wgl_lookup1413(0);
 if(context){
  unsigned error=0;
  if(format!=0x1908||type!=0x1401)error=0x500;
  else if(!wgl_resize1413(context,dc_lookup144(context->dc)))error=0x502;
  else if(x<0||y<0||x>context->width||y>context->height||width<0||height<0||
          width>context->width-x||height>context->height-y)error=0x501;
  else if(width&&height){
   if(sys8(W8_SYS_ACCESS,(uintptr_t)output,width*height*4,2,0,0))error=0x502;
   else{
    uint32_t *pixels=wgl_readback1413(context);
    if(!pixels)error=0x502;
    else{
     for(int row=0;row<height;++row)for(int col=0;col<width;++col){
      uint32_t pixel=pixels[(context->height-1-y-row)*context->width+x+col];
      output[row*width+col]=color_native144(pixel)|(pixel&0xff000000u);
     }
     free8(pixels);
    }
   }
  }
  if(!context->error)context->error=error;
 }
 lock_leave142(&ui_lock144);
}
static int MS f_SwapBuffers(HANDLE dc){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=wgl_lookup1413(0);
 native_dc144 *target=dc_lookup144(dc);
 if(!context||context->dc!=dc||!target||wgl_format1413(target)!=2){
  lock_leave142(&ui_lock144);
  last8(6);
  return 0;
 }
 int ok=0;
 if(wgl_resize1413(context,target)){
  uint32_t *pixels=wgl_readback1413(context);
  if(pixels){
   for(int i=0;i<context->width*context->height;++i)pixels[i]|=0xff000000u;
   wui_image_request148 frame={.pixels=(uintptr_t)pixels,.width=(unsigned)context->width,
    .height=(unsigned)context->height,.stride=context->width*4,.format=1,
    .clip_width=context->width,.clip_height=context->height};
   int64_t status=ui_call144(WUI_PRESENT_GL1413,target->window,&frame,0);
   if(status<0)last8((unsigned)-status);
   ok=status==0;
   free8(pixels);
  }
 }
 lock_leave142(&ui_lock144);
 return ok;
}
static unsigned MS f_glGetError(void){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=wgl_lookup1413(0);
 unsigned error=context?context->error:0;
 if(context)context->error=0;
 lock_leave142(&ui_lock144);
 return error;
}
