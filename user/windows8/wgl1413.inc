/* Offscreen WGL color targets backed by the native VirGL context. */
typedef struct {
 HANDLE handle,dc;
 unsigned thread,bound,error;
 uint32_t color;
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
static int MS f_SetPixelFormat(HANDLE dc,int index,const pixel_format1413 *format){
 native_dc144 *target=dc_lookup144(dc);
 if(!target)return 0;
 if(target->pixel_format1413||index<1||index>2){last8(87);return 0;}
 if(f_ChoosePixelFormat(dc,format)!=index)return 0;
 target->pixel_format1413=(unsigned)index;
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
 if(!target->pixel_format1413){last8(2000);return 0;}
 lock_enter142(&ui_lock144);
 HANDLE handle=0;
 for(unsigned i=0;i<2;++i){
  if(wgl_contexts1413[i].handle)continue;
  handle=f_EngacerGpuCreateContext();
  if(handle)wgl_contexts1413[i]=(wgl_context1413){.handle=handle,.dc=dc,.thread=tid142()};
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
 int ok=context&&f_EngacerGpuDeleteContext(handle);
 if(ok)*context=(wgl_context1413){0};
 lock_leave142(&ui_lock144);
 if(!context)last8(6);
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
static void MS f_glClear(unsigned mask){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=wgl_lookup1413(0);
 if(context&&mask){
  unsigned error=mask!=0x4000?0x501:
    (!dc_lookup144(context->dc)||!f_EngacerGpuClear(context->handle,context->color)?0x502:0);
  if(!context->error)context->error=error;
 }
 lock_leave142(&ui_lock144);
}
static void MS f_glReadPixels(int x,int y,int width,int height,unsigned format,unsigned type,uint32_t *output){
 lock_enter142(&ui_lock144);
 wgl_context1413 *context=wgl_lookup1413(0);
 if(context){
  unsigned error=0;
  if(format!=0x1908||type!=0x1401)error=0x500;
  else if(x<0||y<0||x>4||y>4||width<0||height<0||width>4-x||height>4-y)error=0x501;
  else if(width&&height){
   uint32_t pixels[16];
   if(!dc_lookup144(context->dc)||sys8(W8_SYS_ACCESS,(uintptr_t)output,width*height*4,2,0,0)||
      !f_EngacerGpuReadPixels(context->handle,pixels,16))error=0x502;
   else for(int row=0;row<height;++row)for(int col=0;col<width;++col){
    uint32_t pixel=pixels[(3-y-row)*4+x+col];
    output[row*width+col]=color_native144(pixel)|(pixel&0xff000000u);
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
 if(!context||context->dc!=dc||!target||target->pixel_format1413!=2){
  lock_leave142(&ui_lock144);
  last8(6);
  return 0;
 }
 win_rect144 client;
 wui_draw144 frame={.kind=WUI_DRAW_GL_FRAME1413};
 int ok=f_GetClientRect(target->window,&client)&&client.right>client.left&&client.bottom>client.top&&
        f_EngacerGpuReadPixels(context->handle,frame.pixels,16);
 if(ok){
  frame.bounds=(wui_rect144){client.left,client.top,client.right-client.left,client.bottom-client.top};
  target->clip=client;
  ok=draw_call144(target,&frame);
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
