/* Copied image snapshots. No compositor pointer refers to application memory. */
struct ui_image148 {struct ui_image148*next;uint64_t id;uint32_t width,height,format,pages,gl_frame;uint64_t tables[2];};
enum {UI_IMAGE_GDI148,UI_IMAGE_CLIENT1413,UI_IMAGE_FULLSCREEN1413};
static unsigned ui_image_count148,ui_image_pages148;static uint64_t ui_image_generation148;
static uint64_t*ui_image_table148(ui_image148*image,unsigned page){return(uint64_t*)(uintptr_t)image->tables[page/512];}
static void ui_image_free148(ui_image148*image){if(!image)return;for(unsigned page=0;page<image->pages;++page){uint64_t*p=ui_image_table148(image,page);ui_free144((void*)(uintptr_t)p[page%512]);--ui_image_pages148;}for(unsigned i=0;i<2;++i)ui_free144((void*)(uintptr_t)image->tables[i]);ui_free144(image);}
static void ui_images_release148(ui_window144*w){ui_image148*image=w->images148;while(image){ui_image148*next=image->next;ui_image_free148(image);--ui_image_count148;image=next;}w->images148=0;w->image_count148=0;}
static int64_t ui_image_call148(uint64_t handle,uint64_t pointer,unsigned gl_frame){
 ui_window144*w=ui_owned144(handle);if(!w)return -1400;if(w->thread!=current142)return -5;wui_image_request148 r;if(user8(pointer,&r,sizeof(r),0))return -998;
 if(r.reserved[0]||r.reserved[1]||!r.width||!r.height||r.width>16384||r.height>16384||(r.format!=1&&r.format!=2)||(r.stride&3)||r.x< -32768||r.x>32767||r.y< -32768||r.y>32767||r.clip_x< -32768||r.clip_x>32767||r.clip_y< -32768||r.clip_y>32767||r.clip_width<0||r.clip_height<0||r.clip_width>16384||r.clip_height>16384)return -87;
 if(gl_frame==UI_IMAGE_FULLSCREEN1413&&
    (ui73_scale()!=2||r.width!=ui73_width()||r.height!=ui73_height()||
     r.format!=2||r.x||r.y||r.clip_x||r.clip_y||
     (unsigned)r.clip_width!=r.width||(unsigned)r.clip_height!=r.height))return -87;
 uint64_t bytes=(uint64_t)r.width*r.height*4,pitch=r.stride<0?-(int64_t)r.stride:r.stride,offset=pitch*(r.height-1);if(bytes>4u*1024*1024||pitch<(uint64_t)r.width*4||offset>24u*1024*1024||!r.pixels||r.pixels>UINT64_MAX-(uint64_t)r.width*4||(r.stride<0&&r.pixels<offset)||(r.stride>=0&&(r.pixels>UINT64_MAX-offset||r.pixels+offset>UINT64_MAX-(uint64_t)r.width*4)))return -87;
 ui_image148 *previous=0;
 if(gl_frame)
  for(ui_image148 *candidate=w->images148;candidate;candidate=candidate->next)
   if(candidate->gl_frame==gl_frame){previous=candidate;break;}
 unsigned pages=(unsigned)((bytes+4095)/4096);
 if((!previous&&(w->image_count148==8||ui_image_count148==32||w->draw_count==224))||
    pages>2048-ui_image_pages148||ui_image_generation148==UINT64_MAX)return -1816;
 ui_image148*image=ui_page144();if(!image)return -8;image->width=r.width;image->height=r.height;image->format=r.format;image->gl_frame=gl_frame;unsigned tables=(pages+511)/512;for(unsigned i=0;i<tables;++i){image->tables[i]=(uint64_t)(uintptr_t)ui_page144();if(!image->tables[i]){ui_image_free148(image);return -8;}}
 for(unsigned i=0;i<pages;++i){uint64_t*table=ui_image_table148(image,i);table[i%512]=(uint64_t)(uintptr_t)ui_page144();if(!table[i%512]){ui_image_free148(image);return -8;}++image->pages;++ui_image_pages148;}
 for(unsigned row=0;row<r.height;++row){uint64_t source=r.stride<0?r.pixels-(uint64_t)row*pitch:r.pixels+(uint64_t)row*pitch;uint64_t target=(uint64_t)row*r.width*4;unsigned remaining=r.width*4;while(remaining){unsigned page=(unsigned)(target/4096),within=(unsigned)(target%4096),chunk=4096-within;if(chunk>remaining)chunk=remaining;uint64_t*table=ui_image_table148(image,page);if(user8(source,(void*)(uintptr_t)(table[page%512]+within),chunk,0)){ui_image_free148(image);return -998;}source+=chunk;target+=chunk;remaining-=chunk;}}
 image->id=++ui_image_generation148;
 wui_draw144 draw={.kind=gl_frame?WUI_DRAW_GL_FRAME1413:5,
                  .bounds={r.x,r.y,(int)r.width,(int)r.height},
                  .clip={r.clip_x,r.clip_y,r.clip_width,r.clip_height}};
 memcpy(draw.text,&image->id,8);
 int64_t status=gl_frame==UI_IMAGE_FULLSCREEN1413?0:ui_draw_store144(w,&draw,0);
 if(status){ui_image_free148(image);return status;}
 image->next=w->images148;
 w->images148=image;
 if(previous){
  ui_image148 **link=&image->next;
  while(*link!=previous)link=&(*link)->next;
  *link=previous->next;
  ui_image_free148(previous);
 }else{
  ++w->image_count148;
  ++ui_image_count148;
 }
 if(gl_frame==UI_IMAGE_FULLSCREEN1413)++ui_revision144;
 return 0;
}

static int64_t ui_fullscreen_call1413(uint64_t handle,uint64_t pointer,uint64_t command)
{
 ui_window144 *w=ui_owned144(handle);
 if(!w)return -1400;
 if(command==WUI_FULLSCREEN_RELEASE1413&&!pointer){
  if(!w->fullscreen1413)return -87;
  ui_image148 **link=&w->images148;
  while(*link&&(*link)->gl_frame!=UI_IMAGE_FULLSCREEN1413)link=&(*link)->next;
  if(*link){
   ui_image148 *image=*link;
   *link=image->next;
   ui_image_free148(image);
   --w->image_count148;
   --ui_image_count148;
  }
  w->fullscreen1413=0;
  ++ui_revision144;
  return 0;
 }
 if(w->thread!=current142)return -5;
 if(w->view.description.parent||!w->view.description.visible||
    !w->view.description.enabled||(w->view.description.style&0x20000000u))return -5;
 if(command==WUI_FULLSCREEN_ACQUIRE1413&&!pointer){
  if(w->fullscreen1413||ui73_scale()!=2)return -87;
  w->fullscreen1413=1;
  return 0;
 }
 if(command==WUI_FULLSCREEN_PRESENT1413&&pointer){
  if(!w->fullscreen1413||ui_foreground148!=handle)return -5;
  return ui_image_call148(handle,pointer,UI_IMAGE_FULLSCREEN1413);
 }
 return -87;
}

unsigned w8_ui_fullscreen1413(uint64_t handle,wui_image_view148 *out)
{
 ui_window144 *w=ui_lookup144(handle);
 if(!w||!out||!w->fullscreen1413||ui_foreground148!=handle||ui73_scale()!=2||
    !w->view.description.visible||!w->view.description.enabled||
    (w->view.description.style&0x20000000u))return 0;
 for(ui_image148 *image=w->images148;image;image=image->next)
  if(image->gl_frame==UI_IMAGE_FULLSCREEN1413&&
     image->width==ui73_width()&&image->height==ui73_height())
   return w8_ui_image148(handle,image->id,out);
 return 0;
}
unsigned w8_ui_image148(uint64_t handle,uint64_t id,wui_image_view148*out){ui_window144*w=ui_lookup144(handle);if(!w||!out)return 0;for(ui_image148*i=w->images148;i;i=i->next)if(i->id==id){*out=(wui_image_view148){{i->tables[0],i->tables[1]},i->width,i->height,i->format,0};return 1;}return 0;}
