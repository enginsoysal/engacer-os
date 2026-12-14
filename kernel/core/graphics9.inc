/* Original buffered 2D backend. VMware register semantics are documented in the
   upstream vmwgfx device interface; no host integration service is required. */
#include <engine/process.h>
#include <engine/m3.h>
#include <engine/ui/graphics9.h>
extern void *memmove(void*,const void*,size_t);
static graphics9_info graphics9;
static uint32_t *shadow9;
static uint16_t svga9_io;
static volatile uint32_t *fifo9;
static unsigned fifo9_limit;
enum {SVGA9_EXTENDED_FIFO=0x8000,SVGA9_FIFO_CAPS=4,SVGA9_FIFO_FENCE=6,
      SVGA9_CAP_FENCE=1,SVGA9_CMD_RECT_COPY=3,SVGA9_CMD_FENCE=30};
static uint32_t fifo9_fence;
static unsigned fifo9_fences;
static unsigned cursor9_visible,cursor9_x,cursor9_y,cursor9_w,cursor9_h;
static unsigned dirty9_left,dirty9_top,dirty9_right,dirty9_bottom,dirty9_active;
static unsigned batch9;
static unsigned copied9_left,copied9_top,copied9_right,copied9_bottom,copied9_active;
static void graphics9_dirty(unsigned x,unsigned y,unsigned w,unsigned h){
 if(!shadow9||!w||!h||x>=screen->framebuffer_width||y>=screen->framebuffer_height)return;
 if(w>screen->framebuffer_width-x)w=screen->framebuffer_width-x;if(h>screen->framebuffer_height-y)h=screen->framebuffer_height-y;
 if(copied9_active&&x<copied9_right&&y<copied9_bottom&&x+w>copied9_left&&y+h>copied9_top)
  copied9_active=0;
 if(!dirty9_active){dirty9_left=x;dirty9_top=y;dirty9_right=x+w;dirty9_bottom=y+h;dirty9_active=1;}
 else{if(x<dirty9_left)dirty9_left=x;if(y<dirty9_top)dirty9_top=y;if(x+w>dirty9_right)dirty9_right=x+w;if(y+h>dirty9_bottom)dirty9_bottom=y+h;}
}
static inline void out9(uint16_t port,uint32_t value){__asm__ volatile("outl %0,%1"::"a"(value),"Nd"(port));}
static inline uint32_t in9(uint16_t port){uint32_t value;__asm__ volatile("inl %1,%0":"=a"(value):"Nd"(port));return value;}
static uint32_t pci9(unsigned bdf,unsigned reg){out9(0xcf8,0x80000000u|(bdf<<8)|(reg&252));return in9(0xcfc);}
static uint32_t svga9_read(unsigned reg){out9(svga9_io,reg);return in9(svga9_io+1);}
static void svga9_write(unsigned reg,uint32_t value){out9(svga9_io,reg);out9(svga9_io+1,value);}
static void svga9_quarantine(const char *reason){
 /* Stop explicit FIFO ownership before falling back to framebuffer writes.
    Leaving CONFIG_DONE set makes a live desktop depend on a discarded FIFO. */
 ++graphics9.fifo_failures;svga9_write(20,0);
 /* The negotiated SVGA-II interface provides explicit trace control. Keep
    framebuffer observation enabled after abandoning explicit FIFO updates. */
 if(svga9_read(0)==0x90000002u)svga9_write(45,1);
 fifo9=0;graphics9.backend=1;
 serial_text("M9_SVGA_QUARANTINED ");serial_text(reason);serial_text("\n");
 /* Repaint after changing device ownership so the fallback observes fresh
    writes, including the pixels copied before this command failed. */
 graphics9_present(0,0,screen->framebuffer_width,screen->framebuffer_height);
 serial_text("M139_SVGA_FRAMEBUFFER_RECOVERY\n");
}
static unsigned svga9_sync(unsigned force_timeout,uint32_t fence){
 if(!fifo9)return 0;svga9_write(21,1);uint64_t start=m3_clock_ticks();
 /* Allow the device the full 50 ms budget even if the host schedules
    its virtual CPU and graphics worker on different time slices. */
 unsigned polls=0;
 for(;polls<1000000;++polls){
  if(!force_timeout){
   if(fence){
    if(fifo9[SVGA9_FIFO_FENCE]==fence){++graphics9.fifo_completed_fences;return 1;}
   }else if(!svga9_read(22))return 1;
  }
  if(m3_clock_ticks()-start>=5)break;
  __asm__ volatile("pause");
 }
 if(!force_timeout){
  serial_text("M1413_SVGA_WAIT_EXPIRED polls=");serial_hex(polls);
  serial_text(" ticks=");serial_hex(m3_clock_ticks()-start);
  serial_text(" expected_fence=");serial_hex(fence);
  serial_text(" next=");serial_hex(fifo9[2]);
  serial_text(" stop=");serial_hex(fifo9[3]);
  if(fifo9_fences){
   serial_text(" device_fence=");serial_hex(fifo9[SVGA9_FIFO_FENCE]);
  }
  serial_text(" busy=");serial_hex(svga9_read(22));serial_text("\n");
 }
 svga9_quarantine("timeout");return 0;
}
static unsigned svga9_command(const uint32_t*words,unsigned count){
 if(!fifo9||count>8)return 0;unsigned min=fifo9[0],max=fifo9[1],next=fifo9[2],stop=fifo9[3];
 if(min!=4096||max!=fifo9_limit||max<=min||((min|max|next|stop)&3)||next<min||next>=max||stop<min||stop>=max)goto bad;
 unsigned needs_fence=fifo9_fences&&words[0]==SVGA9_CMD_RECT_COPY;
 unsigned free=stop>next?stop-next:max-next+stop-min;
 if(free<=(count+2*needs_fence)*4)goto bad;
 for(unsigned i=0;i<count;++i){fifo9[next/4]=words[i];next+=4;if(next==max)next=min;}
 uint32_t fence=0;
 if(needs_fence){
  if(!++fifo9_fence)++fifo9_fence;
  fence=fifo9_fence;
  fifo9[next/4]=SVGA9_CMD_FENCE;next+=4;if(next==max)next=min;
  fifo9[next/4]=fence;next+=4;if(next==max)next=min;
 }
 __asm__ volatile("mfence":::"memory");fifo9[2]=next;
 return svga9_sync(0,fence);
 bad:svga9_quarantine("ring");return 0;
}
static void svga9_begin(void){
 unsigned found=0;
 for(unsigned bus=0;bus<256&&!found;++bus)for(unsigned dev=0;dev<32&&!found;++dev){
  unsigned first=(bus<<8)|(dev<<3);if((pci9(first,0)&65535)==65535)continue;unsigned functions=(pci9(first,12)&0x800000)?8:1;
  for(unsigned f=0;f<functions;++f){unsigned bdf=first|f,id=pci9(bdf,0);if((pci9(bdf,8)>>24)!=3)continue;
   if(!graphics9.adapter_id){graphics9.adapter_bdf=bdf;graphics9.adapter_id=id;}
   if(id==0x040515ad){found=bdf+1;graphics9.adapter_bdf=bdf;graphics9.adapter_id=id;break;}
  }
 }
 if(!found)return;unsigned bdf=found-1,bar=pci9(bdf,16),fb=pci9(bdf,20),mem=pci9(bdf,24);
 if(!(bar&1)||(bar&~3u)>0xfff0||(fb&7)||(mem&7)||!(bar&~3u))return;
 svga9_io=(uint16_t)(bar&~3u);unsigned id=svga9_read(0);if(id!=0x90000002u&&id!=0x90000001u)return;
 uint64_t physical=(uint64_t)(fb&~15u)+svga9_read(14);unsigned size=svga9_read(19),base=mem&~15u;
 if(physical!=screen->framebuffer.physical_address||svga9_read(2)!=screen->framebuffer_width||svga9_read(3)!=screen->framebuffer_height||svga9_read(7)!=32||svga9_read(12)!=screen->framebuffer_stride_bytes||base<0x10000000||size<16384||size>16*1024*1024||(uint64_t)base+size>UINT64_C(0x100000000))return;
 graphics9.capabilities=svga9_read(17);fifo9=(volatile uint32_t*)(uintptr_t)base;
 if(!svga9_sync(0,0))return;
 svga9_write(20,0);unsigned limit=size&~3u;fifo9_limit=limit;
 fifo9[0]=4096;fifo9[1]=limit;fifo9[2]=fifo9[3]=4096;__asm__ volatile("mfence":::"memory");svga9_write(20,1);
 fifo9_fences=(graphics9.capabilities&SVGA9_EXTENDED_FIFO)&&(fifo9[SVGA9_FIFO_CAPS]&SVGA9_CAP_FENCE);
 if(fifo9_fences){
  fifo9_fence=fifo9[SVGA9_FIFO_FENCE];
  serial_text("M1413_SVGA_FIFO_FENCE_ENABLED\n");
 }
 graphics9.backend=2;serial_text("M9_VMWARE_SVGA_FIFO_ACTIVE\n");
}
static void graphics9_begin(void){
 if(shadow9)return;uint64_t bytes=(uint64_t)screen->framebuffer_stride_bytes*screen->framebuffer_height;
 page_stats pages=pages_stats();uint64_t free=pages.total_pages-pages.current_pages;
 if(!pages.total_pages)return;
 unsigned count=(unsigned)((bytes+4095)/4096);
 if(bytes&&bytes<=32*1024*1024&&free>count+6144){
  uint64_t address=pages_alloc_run(count);if(address){shadow9=(uint32_t*)(uintptr_t)address;graphics9.shadow_bytes=(uint64_t)count*4096;graphics9.backend=1;
   memcpy(shadow9,(const void*)(uintptr_t)screen->framebuffer.physical_address,(size_t)bytes);svga9_begin();}
 }
 serial_text("M9_GRAPHICS backend=");serial_hex(graphics9.backend);serial_text(" adapter=");serial_hex(graphics9.adapter_id);serial_text(" shadow_bytes=");serial_hex(graphics9.shadow_bytes);serial_text("\n");
}
const graphics9_info *graphics9_current(void){return &graphics9;}
#ifdef ENGINE_M14
int graphics9_console_scanout1413(void){
 /* The standard virtual VGA exposes actual palette address source blanking. */
 if(graphics9.adapter_id!=0x11111234u)return -1;
 uint64_t flags;
 uint8_t misc,attribute;
 __asm__ volatile("pushfq;popq %0;cli":"=r"(flags)::"memory");
 __asm__ volatile("inb %1,%0":"=a"(misc):"d"((uint16_t)0x3cc));
 uint16_t status=(misc&1)?0x3da:0x3ba;
 __asm__ volatile("inb %1,%0":"=a"(attribute):"d"(status));
 __asm__ volatile("inb %1,%0":"=a"(attribute):"d"((uint16_t)0x3c0));
 if(flags&512)__asm__ volatile("sti":::"memory");
 return !!(attribute&0x20);
}
#endif
#ifdef ENGINE_M13
unsigned graphics9_recovery_selftest(void){
 if(!fifo9)return 0;
 /* Deliberately withhold successful completion from the bounded wait, then
    exercise the production timeout/recovery path on the actual device.
    This is a labelled simulation, not a claim of a physical device failure. */
 serial_text("M139_DISPLAY_RECOVERY_SELFTEST_BEGIN\n");
 (void)svga9_sync(1,0);
 serial_text("M139_DISPLAY_RECOVERY_SELFTEST_TRANSITION\n");
 return !fifo9&&graphics9.backend==1&&!svga9_read(20);
}
#endif
static volatile uint32_t *pixel9(unsigned x,unsigned y){
 return (volatile uint32_t*)(uintptr_t)((shadow9?(uint64_t)(uintptr_t)shadow9:screen->framebuffer.physical_address)+(uint64_t)y*screen->framebuffer_stride_bytes+(uint64_t)x*4);
}
void graphics9_present(unsigned x,unsigned y,unsigned w,unsigned h){
 if(!shadow9||x>=screen->framebuffer_width||y>=screen->framebuffer_height||!w||!h)return;
 if(w>screen->framebuffer_width-x)w=screen->framebuffer_width-x;if(h>screen->framebuffer_height-y)h=screen->framebuffer_height-y;
 for(unsigned row=0;row<h;++row){uint64_t offset=(uint64_t)(y+row)*screen->framebuffer_stride_bytes+(uint64_t)x*4;
  void*destination=(void*)(uintptr_t)(screen->framebuffer.physical_address+offset);const void*source=(const uint8_t*)shadow9+offset;size_t qwords=w/2;
  __asm__ volatile("cld; rep movsq":"+D"(destination),"+S"(source),"+c"(qwords)::"memory");
  if(w&1)*(volatile uint32_t*)destination=*(const uint32_t*)source;
 }
 __asm__ volatile("sfence":::"memory");++graphics9.presents;graphics9.presented_pixels+=(uint64_t)w*h;
 uint32_t words[]={1,x,y,w,h};if(svga9_command(words,5))++graphics9.fifo_updates;
}
void graphics9_hide_cursor(void){
 if(cursor9_visible){cursor9_visible=0;graphics9_present(cursor9_x,cursor9_y,cursor9_w,cursor9_h);}
}
void graphics9_flush(void){
 if(batch9)return;
 unsigned copied=copied9_active;
 copied9_active=0;
 if(!dirty9_active)return;
 dirty9_active=0;
 unsigned x=dirty9_left,y=dirty9_top,r=dirty9_right,b=dirty9_bottom;
 unsigned left=x>copied9_left?x:copied9_left,top=y>copied9_top?y:copied9_top;
 unsigned right=r<copied9_right?r:copied9_right,bottom=b<copied9_bottom?b:copied9_bottom;
 if(!copied||!fifo9||left>=right||top>=bottom){
  graphics9_present(x,y,r-x,b-y);
  return;
 }
 /* Present only the strips outside pixels already copied by the device. */
 graphics9_present(x,y,r-x,top-y);
 graphics9_present(x,bottom,r-x,b-bottom);
 graphics9_present(x,top,left-x,bottom-top);
 graphics9_present(right,top,r-right,bottom-top);
 graphics9.fifo_upload_elided_pixels+=(uint64_t)(right-left)*(bottom-top);
}
void graphics9_begin_batch(void){graphics9_hide_cursor();++batch9;}
void graphics9_end_batch(void){if(batch9&&!--batch9)graphics9_flush();}
#ifdef ENGINE_M13
/* Original scalable cursor outlines: arrow, text, horizontal/vertical resize
   and both diagonals. Only a four-byte kind is retained; no cursor bitmap. */
static unsigned cursor_kind19;
unsigned graphics9_cursor_kind(unsigned kind){
 if(kind>6)kind=0;
 if(cursor_kind19!=kind){graphics9_hide_cursor();cursor_kind19=kind;return 1;}return 0;
}
static unsigned cursor_inside19(int x,int y,unsigned kind){
 if(kind==1)return(x>=84&&x<=100&&y>=24&&y<=168)||(((y>=24&&y<=40)||(y>=152&&y<=168))&&x>=52&&x<=132);
 if(kind==3){int swap=x;x=y;y=swap;kind=2;}
 if(kind==2){int d=y-96;if(d<0)d=-d;return(x>=24&&x<=168&&d<=8)||(x>=24&&x<=56&&d<=x-24)||(x>=136&&x<=168&&d<=168-x);}
 if(kind==5)x=192-x;
 int d=x-y;if(d<0)d=-d;
 return(x>=28&&x<=164&&y>=28&&y<=164&&d<=8)||(x>=28&&x<=72&&y>=28&&y<=72&&x+y<=100)||(x>=120&&x<=164&&y>=120&&y<=164&&x+y>=284);
}
static void cursor_draw19(unsigned px,unsigned py,unsigned scale){
 if(cursor_kind19==6){graphics9_hide_cursor();return;}
 graphics9_hide_cursor();graphics9_flush();
 int ox=(int)px-(int)(12*scale/2),oy=(int)py-(int)(12*scale/2);
 int left=ox<0?0:ox,top=oy<0?0:oy,right=ox+(int)(24*scale/2),bottom=oy+(int)(24*scale/2);
 if(right>(int)screen->framebuffer_width)right=screen->framebuffer_width;
 if(bottom>(int)screen->framebuffer_height)bottom=screen->framebuffer_height;
 if(left>=right||top>=bottom)return;
 for(int y=top;y<bottom;++y)for(int x=left;x<right;++x){
  unsigned covered=0,edge=0;
  for(unsigned sy=0;sy<4;++sy)for(unsigned sx=0;sx<4;++sx){
   int lx=((x-ox)*8+(int)sx*2+1)*2/(int)scale,ly=((y-oy)*8+(int)sy*2+1)*2/(int)scale;
   if(cursor_inside19(lx,ly,cursor_kind19)){++covered;if(!cursor_inside19(lx-8,ly,cursor_kind19)||!cursor_inside19(lx+8,ly,cursor_kind19)||!cursor_inside19(lx,ly-8,cursor_kind19)||!cursor_inside19(lx,ly+8,cursor_kind19))++edge;}
  }
  if(covered){unsigned alpha=covered*255/16;uint32_t fg=color(edge*2>=covered?0x173442:0xffffff),bg=*pixel9(x,y),value=0;
   for(unsigned shift=0;shift<24;shift+=8)value|=(((((fg>>shift)&255)*alpha+((bg>>shift)&255)*(255-alpha)+127)/255)<<shift);
   *(volatile uint32_t*)(uintptr_t)(screen->framebuffer.physical_address+(uint64_t)y*screen->framebuffer_stride_bytes+(uint64_t)x*4)=value;
  }
 }
 __asm__ volatile("sfence":::"memory");uint32_t words[]={1,(unsigned)left,(unsigned)top,(unsigned)(right-left),(unsigned)(bottom-top)};
 if(svga9_command(words,5))++graphics9.fifo_updates;
 cursor9_x=left;cursor9_y=top;cursor9_w=right-left;cursor9_h=bottom-top;cursor9_visible=1;
}
#endif
#ifdef ENGINE_M14
#include <engine/winui144.h>
static wui_device_cursor_view1413 device_cursor9;
static uint32_t device_cursor_pixels9[WUI_DEVICE_CURSOR_SIDE1413*WUI_DEVICE_CURSOR_SIDE1413];

unsigned graphics9_device_cursor(const wui_device_cursor_view1413 *cursor)
{
 uint64_t revision=cursor?cursor->revision:0;
 if(device_cursor9.revision==revision)return 0;
 graphics9_hide_cursor();
 device_cursor9=cursor?*cursor:(wui_device_cursor_view1413){0};
 if(cursor){
  memcpy(device_cursor_pixels9,cursor->pixels,sizeof(device_cursor_pixels9));
  device_cursor9.pixels=device_cursor_pixels9;
 }
 return 1;
}

static void graphics9_draw_device_cursor(unsigned mouse_x,unsigned mouse_y)
{
 graphics9_hide_cursor();
 if(!device_cursor9.visible)return;
 graphics9_flush();
 int64_t ox=(device_cursor9.positioned?(int64_t)device_cursor9.x:mouse_x)-device_cursor9.hot_x;
 int64_t oy=(device_cursor9.positioned?(int64_t)device_cursor9.y:mouse_y)-device_cursor9.hot_y;
 int64_t left=ox<0?0:ox,top=oy<0?0:oy;
 int64_t right=ox+WUI_DEVICE_CURSOR_SIDE1413,bottom=oy+WUI_DEVICE_CURSOR_SIDE1413;
 if(right>screen->framebuffer_width)right=screen->framebuffer_width;
 if(bottom>screen->framebuffer_height)bottom=screen->framebuffer_height;
 if(left>=right||top>=bottom)return;
 for(int64_t y=top;y<bottom;++y)for(int64_t x=left;x<right;++x){
  uint32_t argb=device_cursor_pixels9[(y-oy)*WUI_DEVICE_CURSOR_SIDE1413+x-ox];
  unsigned alpha=argb>>24;
  if(!alpha)continue;
  uint32_t fg=color(argb&0xffffff),bg=*pixel9((unsigned)x,(unsigned)y),value=0;
  for(unsigned shift=0;shift<24;shift+=8)
   value|=(((((fg>>shift)&255)*alpha+((bg>>shift)&255)*(255-alpha)+127)/255)<<shift);
  *(volatile uint32_t*)(uintptr_t)(screen->framebuffer.physical_address+
       (uint64_t)y*screen->framebuffer_stride_bytes+(uint64_t)x*4)=value;
 }
 __asm__ volatile("sfence":::"memory");
 uint32_t words[]={1,(unsigned)left,(unsigned)top,(unsigned)(right-left),(unsigned)(bottom-top)};
 if(svga9_command(words,5))++graphics9.fifo_updates;
 cursor9_x=(unsigned)left;cursor9_y=(unsigned)top;
 cursor9_w=(unsigned)(right-left);cursor9_h=(unsigned)(bottom-top);cursor9_visible=1;
}
#endif

#ifdef ENGINE_M14
/* The arrow's upper-left tip is the input origin. Coordinates are eighths
   of a logical pixel, with an inset fill and a short, rounded heel. */
typedef struct {int16_t x,y;} cursor_vertex1514;
static const cursor_vertex1514 cursor_outline1514[]={
 {0,0},{4,0},{116,96},{114,106},{76,108},{98,156},
 {93,166},{77,172},{69,168},{47,119},{10,146},{0,141}
};
static const cursor_vertex1514 cursor_fill1514[]={
 {9,17},{98,97},{62,97},{88,157},{78,162},{51,105},{9,133}
};
static unsigned cursor_contains1514(const cursor_vertex1514*polygon,unsigned count,int x,int y){
 unsigned inside=0;
 for(unsigned i=0,previous=count-1;i<count;previous=i++){
  int ax=polygon[previous].x,ay=polygon[previous].y;
  int bx=polygon[i].x,by=polygon[i].y;
  if((ay>y)==(by>y))continue;
  int cross=(bx-ax)*(y-ay)-(by-ay)*(x-ax);
  if(by>ay?cross>0:cross<0)inside^=1;
 }
 return inside;
}
#endif

static void graphics9_cursor(unsigned x,unsigned y,unsigned scale){
#ifdef ENGINE_M14
 if(device_cursor9.pixels){if(!batch9)graphics9_draw_device_cursor(x,y);return;}
#endif
#ifdef ENGINE_M13
 if(cursor_kind19){cursor_draw19(x,y,scale);return;}
#endif
 if(batch9)return;
 graphics9_hide_cursor();graphics9_flush();unsigned w=15*scale/2,h=24*scale/2;
#ifdef ENGINE_M12
 if(x>=screen->framebuffer_width||y>=screen->framebuffer_height)return;
 if(w>screen->framebuffer_width-x)w=screen->framebuffer_width-x;if(h>screen->framebuffer_height-y)h=screen->framebuffer_height-y;
#else
 if(x+w>screen->framebuffer_width)x=screen->framebuffer_width-w;if(y+h>screen->framebuffer_height)y=screen->framebuffer_height-h;
#endif
#ifdef ENGINE_M14
 uint32_t outline=color(0xf4f8fc),fill=color(0x111923);
#endif
 for(unsigned j=0;j<h;++j)for(unsigned i=0;i<w;++i){unsigned covered=0,edge=0;
  for(unsigned sy=0;sy<4;++sy)for(unsigned sx=0;sx<4;++sx){int lx=(int)(i*8+sx*2+1)*2/(int)scale,ly=(int)(j*8+sy*2+1)*2/(int)scale;
#ifdef ENGINE_M14
   if(cursor_contains1514(cursor_outline1514,sizeof(cursor_outline1514)/sizeof(*cursor_outline1514),lx,ly)){
    ++covered;
    if(!cursor_contains1514(cursor_fill1514,sizeof(cursor_fill1514)/sizeof(*cursor_fill1514),lx,ly))++edge;
   }
#else
   if(lx>=8&&ly>=8&&lx<=ly/2+8&&ly<152){++covered;if(lx<16||lx>ly/2||ly>136)++edge;}
#endif
  }
  if(covered){uint32_t bg=*pixel9(x+i,y+j),value=0;
#ifdef ENGINE_M14
   for(unsigned shift=0;shift<24;shift+=8){
    unsigned component=((outline>>shift)&255)*edge+((fill>>shift)&255)*(covered-edge)+((bg>>shift)&255)*(16-covered);
    value|=((component+8)/16)<<shift;
   }
#else
   unsigned alpha=covered*255/16;uint32_t fg=color(edge*2>=covered?0x173442:0xffffff);
   for(unsigned shift=0;shift<24;shift+=8)value|=(((((fg>>shift)&255)*alpha+((bg>>shift)&255)*(255-alpha)+127)/255)<<shift);
#endif
   *(volatile uint32_t*)(uintptr_t)(screen->framebuffer.physical_address+(uint64_t)(y+j)*screen->framebuffer_stride_bytes+(x+i)*4)=value;
  }
 }
 __asm__ volatile("sfence":::"memory");uint32_t words[]={1,x,y,w,h};if(svga9_command(words,5))++graphics9.fifo_updates;
 cursor9_x=x;cursor9_y=y;cursor9_w=w;cursor9_h=h;cursor9_visible=1;
}
unsigned graphics9_move(unsigned sx,unsigned sy,unsigned dx,unsigned dy,unsigned w,unsigned h){
 if(!shadow9||!w||!h||sx>=screen->framebuffer_width||dx>=screen->framebuffer_width||sy>=screen->framebuffer_height||dy>=screen->framebuffer_height||w>screen->framebuffer_width-sx||w>screen->framebuffer_width-dx||h>screen->framebuffer_height-sy||h>screen->framebuffer_height-dy)return 0;
 graphics9_hide_cursor();
 for(unsigned row=0;row<h;++row){unsigned at=dy>sy?h-1-row:row;
  void*destination=(void*)pixel9(dx,dy+at);const void*source=(const void*)pixel9(sx,sy+at);size_t count=w;
  if((uintptr_t)destination>(uintptr_t)source&&(uintptr_t)destination<(uintptr_t)source+(uint64_t)w*4){
   destination=(uint8_t*)destination+(uint64_t)(w-1)*4;source=(const uint8_t*)source+(uint64_t)(w-1)*4;
   __asm__ volatile("std; rep movsl; cld":"+D"(destination),"+S"(source),"+c"(count)::"memory","cc");
  }else __asm__ volatile("cld; rep movsl":"+D"(destination),"+S"(source),"+c"(count)::"memory","cc");
 }
 /* The source pixels are ready in VRAM when no earlier batch update is pending. */
 unsigned copied=0;
 if(fifo9&&!dirty9_active&&(graphics9.capabilities&2)){
  uint32_t words[]={SVGA9_CMD_RECT_COPY,sx,sy,dx,dy,w,h};
  copied=svga9_command(words,7);
  if(copied){
   ++graphics9.fifo_copies;
   if(batch9){
    copied9_left=dx;copied9_top=dy;copied9_right=dx+w;copied9_bottom=dy+h;
    copied9_active=1;
   }
  }
 }
 if(!copied){
  if(batch9)graphics9_dirty(dx,dy,w,h);
  else graphics9_present(dx,dy,w,h);
 }
 graphics9.copy_pixels+=(uint64_t)w*h;
 ++graphics9.copy_frames;
 return 1;
}
