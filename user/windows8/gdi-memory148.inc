/* Process-owned 32-bit bitmap objects and memory DCs. */
#define GDI_STOCK_BITMAP148 UINT64_C(0x60000000)

static void gdi_unselect_bitmap148(image_object144 *image)
{
 if(!image)return;
 image->selected_dc=0;
 if(image->delete_pending)image_destroy144(image);
}

static HANDLE gdi_select_bitmap148(native_dc144 *dc,HANDLE object)
{
 lock_enter142(&image_lock144);
 image_object144 *next=object==GDI_STOCK_BITMAP148?0:image_find144(object,2);
 if((!next&&object!=GDI_STOCK_BITMAP148)||
    (next&&next->selected_dc&&next->selected_dc!=dc->handle)){
  lock_leave142(&image_lock144);
  return 0;
 }
 image_object144 *previous=dc->bitmap;
 HANDLE result=previous&&!previous->delete_pending?previous->handle:GDI_STOCK_BITMAP148;
 if(next!=previous){
  dc->bitmap=next;
  if(next)next->selected_dc=dc->handle;
  gdi_unselect_bitmap148(previous);
  dc->clip=(win_rect144){0,0,next?(int)next->width:1,next?(int)next->height:1};
  dc->region_active=0;dc->region_count=0;
 }
 lock_leave142(&image_lock144);
 return result;
}

static HANDLE MS f_CreateCompatibleDC(HANDLE reference)
{
 lock_enter142(&ui_lock144);
 if(reference&&!dc_lookup144(reference)){lock_leave142(&ui_lock144);return 0;}
 if(dc_count144==64){lock_leave142(&ui_lock144);last8(1816);return 0;}
 native_dc144 *dc=calloc8(1,sizeof(*dc));
 if(!dc){lock_leave142(&ui_lock144);last8(8);return 0;}
 dc->handle=UINT64_C(0x4443000000000000)|++dc_serial144;
 dc->thread=tid142();dc->memory=1;dc->background=0xffffff;dc->background_mode=2;
 dc->font=UINT64_C(0x464f00000000000d);dc->clip=(win_rect144){0,0,1,1};
 dc->next=dcs144;dcs144=dc;++dc_count144;
 HANDLE handle=dc->handle;
 lock_leave142(&ui_lock144);
 return handle;
}

static int MS f_DeleteDC(HANDLE handle)
{
 lock_enter142(&ui_lock144);
 native_dc144 *dc=dc_lookup144(handle);
 if(!dc||!dc->memory){lock_leave142(&ui_lock144);last8(6);return 0;}
 native_dc144 **link=&dcs144;
 while(*link!=dc)link=&(*link)->next;
 *link=dc->next;
 lock_enter142(&image_lock144);
 gdi_unselect_bitmap148(dc->bitmap);
 lock_leave142(&image_lock144);
 font_select148(dc->font,0);
 free8(dc);--dc_count144;
 lock_leave142(&ui_lock144);
 return 1;
}

static HANDLE MS f_CreateBitmap(int width,int height,unsigned planes,unsigned depth,const void *bits)
{
 if(width<=0||height<=0||width>4096||height>4096||planes!=1||depth!=32||
    (uint64_t)width*height>IMAGE_BYTES144/4){last8(87);return 0;}
 size_t bytes=(size_t)width*height*4;
 if(bits&&sys8(W8_SYS_ACCESS,(uintptr_t)bits,bytes,1,0,0)){last8(998);return 0;}
 lock_enter142(&image_lock144);
 image_object144 *image=image_new144(2,(unsigned)width,(unsigned)height);
 if(image){
  image->pixels=image_memory144(bytes);
  if(!image->pixels){image_destroy144(image);image=0;}
  else if(bits)memcpy(image->pixels,bits,bytes);
 }
 HANDLE handle=image?image->handle:0;
 lock_leave142(&image_lock144);
 return handle;
}

typedef struct {
 uint32_t size;
 int32_t width,height;
 uint16_t planes,depth;
 uint32_t compression,bytes;
 int32_t x_resolution,y_resolution;
 uint32_t colors,important;
} gdi_bitmap_info148;
_Static_assert(sizeof(gdi_bitmap_info148)==40,"BITMAPINFOHEADER layout");

static int MS f_GetDIBits(HANDLE handle,HANDLE bitmap,unsigned start,unsigned count,void *output,
                           gdi_bitmap_info148 *info,unsigned usage)
{
 if(!dc_lookup144(handle)||usage||!info||sys8(W8_SYS_ACCESS,(uintptr_t)info,sizeof(*info),3,0,0)||
    info->size!=sizeof(*info)){last8(87);return 0;}
 lock_enter142(&image_lock144);
 image_object144 *image=image_find144(bitmap,2);
 if(!image){lock_leave142(&image_lock144);return 0;}
 unsigned width=image->width,height=image->height;
 if(!output&&!info->depth){
  *info=(gdi_bitmap_info148){.size=sizeof(*info),.width=(int)width,.height=(int)height,
   .planes=1,.depth=32,.compression=3,.bytes=width*height*4};
  lock_leave142(&image_lock144);
  return 1;
 }
 int64_t rows=info->height<0?-(int64_t)info->height:info->height;
 if(!output||info->planes!=1||info->depth!=32||(info->compression!=0&&info->compression!=3)||
    info->width!=(int)width||rows!=height||start>=height){
  lock_leave142(&image_lock144);last8(87);return 0;
 }
 if(count>height-start)count=height-start;
 if(count&&sys8(W8_SYS_ACCESS,(uintptr_t)output,(uint64_t)width*count*4,2,0,0)){
  lock_leave142(&image_lock144);last8(998);return 0;
 }
 for(unsigned i=0;i<count;++i){
  unsigned row=info->height<0?start+i:height-1-start-i;
  memcpy((uint8_t *)output+(size_t)i*width*4,image->pixels+(size_t)row*width,(size_t)width*4);
 }
 info->bytes=width*height*4;
 lock_leave142(&image_lock144);
 return (int)count;
}

static int gdi_copy_box148(native_dc144 *dst,int x,int y,int width,int height,
                             native_dc144 *src,int sx,int sy,win_rect144 clip)
{
 lock_enter142(&image_lock144);
 unsigned from_width=src->bitmap?src->bitmap->width:1,from_height=src->bitmap?src->bitmap->height:1;
 uint32_t *from=src->bitmap?src->bitmap->pixels:&src->stock_pixel;
 if(!dst->memory&&(dst->window==DESKTOP_HANDLE148||dst->menu_surface||dst->window_surface)){
  lock_leave142(&image_lock144);last8(50);return 0;
 }
 int64_t left=x,top=y,right=left+width,bottom=top+height;
 if(left<clip.left)left=clip.left;
 if(top<clip.top)top=clip.top;
 if(right>clip.right)right=clip.right;
 if(bottom>clip.bottom)bottom=clip.bottom;
 if(left>=right||top>=bottom){lock_leave142(&image_lock144);return 1;}
 int64_t ox=(int64_t)sx+left-x,oy=(int64_t)sy+top-y,cols=right-left,rows=bottom-top;
 if(ox<0||oy<0||ox+cols>from_width||oy+rows>from_height){
  lock_leave142(&image_lock144);last8(87);return 0;
 }
 if(dst->memory){
  unsigned to_width=dst->bitmap?dst->bitmap->width:1;
  uint32_t *to=dst->bitmap?dst->bitmap->pixels:&dst->stock_pixel;
  int reverse=to==from&&top>oy;
  for(int64_t i=0;i<rows;++i){
   int64_t row=reverse?rows-i-1:i;
   memmove(to+(top+row)*to_width+left,from+(oy+row)*from_width+ox,(size_t)cols*4);
  }
  lock_leave142(&image_lock144);
  return 1;
 }
 if((uint64_t)cols*rows>1024u*1024u){lock_leave142(&image_lock144);last8(8);return 0;}
 uint32_t *copy=alloc8((size_t)cols*rows*4);
 if(!copy){lock_leave142(&image_lock144);last8(8);return 0;}
 for(int64_t j=0;j<rows;++j)
  for(int64_t i=0;i<cols;++i)copy[j*cols+i]=from[(oy+j)*from_width+ox+i]|0xff000000u;
 lock_leave142(&image_lock144);
 wui_image_request148 image={.pixels=(uintptr_t)copy,.width=(unsigned)cols,.height=(unsigned)rows,
  .stride=(int32_t)cols*4,.format=2,.x=(int)left,.y=(int)top,.clip_x=(int)left,.clip_y=(int)top,
  .clip_width=(int)cols,.clip_height=(int)rows};
 int64_t status=ui_call144(WUI_IMAGE148,dst->window,&image,0);
 free8(copy);
 if(status<0)last8((unsigned)-status);
 return status==0;
}

static int MS f_BitBlt(HANDLE destination,int x,int y,int width,int height,HANDLE source,
                       int sx,int sy,unsigned operation)
{
 native_dc144 *dst=dc_lookup144(destination),*src=dc_lookup144(source);
 if(!dst||!src||!src->memory||operation!=0x00cc0020u||width<=0||height<=0){last8(50);return 0;}
 if(!dst->region_active)return gdi_copy_box148(dst,x,y,width,height,src,sx,sy,dst->clip);
 if(dst==src&&dst->region_count>1){last8(50);return 0;}
 for(unsigned i=0;i<dst->region_count;++i){
  win_rect144 clip=rect_intersection148(dst->clip,dst->region[i]);
  if(rect_nonempty144(clip)&&!gdi_copy_box148(dst,x,y,width,height,src,sx,sy,clip))return 0;
 }
 return 1;
}
