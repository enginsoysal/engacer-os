/* Per-process drawing resources. No shared or privileged pixel pointers. */
#include <engine/image-mask36.h>
enum { DC36=1,BITMAP36,LIST36,BRUSH36,ICON36,FONT36 };
#define STOCK_FONT36 0x5000000du
typedef struct image36 {
 struct image36 *next;
 unsigned id,type,width,height,count,capacity,grow,owner;
 u32 *pixels;
 const void *shared;
 wui_rect144 clip;
 unsigned painting,color,foreground,background,mode;
 struct image36 *font;
} image36;
static image36 *objects;
static unsigned object_id;
static image36 *find_image(unsigned id,unsigned type){
 for(image36 *p=objects;p;p=p->next)if(p->id==id&&p->type==type)return p;
 fail(6);return 0;
}
static image36 *make_image(unsigned type,unsigned width,unsigned height){
 if(object_id==0xfffffff){fail(1816);return 0;}
 image36 *p=bridge.allocate(0,sizeof(*p),0x3000,4);
 if(!p)return 0;
 *p=(image36){.id=0x60000000u+(++object_id),.width=width,.height=height,.type=type,.next=objects};
 objects=p;
 return p;
}
static int drop_image(image36 *p){
 if(!p)return 0;
 image36 **link=&objects;
 while(*link&&*link!=p)link=&(*link)->next;
 if(!*link)return fail(6);
 if(p->pixels&&!bridge.release(p->pixels,0,0x8000))return 0;
 image36 *next=p->next,*selected=p->font;
 if(!bridge.release(p,0,0x8000))return 0;
 if(selected)selected->count--;
 *link=next;return 1;
}
static unsigned WINAPI get_dc(unsigned id){
 int client[4];if(!client_rect(id,client))return 0;
 image36 *dc=make_image(DC36,0,0);
 if(!dc)return 0;
 dc->background=0xffffff;dc->mode=2;
 dc->clip=(wui_rect144){0,0,client[2],client[3]};
 dc->owner=id;return dc->id;
}
static int WINAPI release_dc(unsigned id,unsigned dc){
 image36 *p=find_image(dc,DC36);
 if(!p||p->owner!=id)return fail(6);
 return drop_image(p);
}
static unsigned WINAPI create_bitmap(int width,int height,unsigned planes,unsigned depth,const u32 *bits){
 if(width<=0||width>4096||height<=0||height>4096||planes!=1||depth!=32)return fail(87);
 image36 *p=make_image(BITMAP36,width,height);
 if(!p)return 0;
 p->pixels=bridge.allocate(0,width*height*4,0x3000,4);
 if(!p->pixels){drop_image(p);return fail(8);}
 if(bits)for(int i=0;i<width*height;i++)p->pixels[i]=bits[i];
 return p->id;
}
static int WINAPI delete_bitmap(unsigned id){
 if(id==STOCK_FONT36)return 1;
 for(image36 *p=objects;p;p=p->next)if(p->id==id){
  if(p->type==FONT36&&p->count)return fail(170);
  if(p->type==BRUSH36||p->type==BITMAP36||p->type==FONT36)return drop_image(p);
  break;
 }
 return fail(6);
}
static int reserve_list(image36 *p,unsigned count){
 if(count<=p->capacity)return 1;
 unsigned per=p->width*p->height;
 unsigned limit=UINT32_MAX/(4*per);
 if(count>limit)return fail(8);
 unsigned growth=p->grow?p->grow:p->capacity;
 unsigned cap=growth>limit-p->capacity?count:p->capacity+growth;
 if(cap<count)cap=count;
 u32 *pixels=bridge.allocate(0,cap*per*4,0x3000,4);
 if(!pixels)return 0;
 for(unsigned i=0;i<p->count*per;i++)pixels[i]=p->pixels[i];
 if(p->pixels&&!bridge.release(p->pixels,0,0x8000)){
  bridge.release(pixels,0,0x8000);return fail(8);
 }
 p->pixels=pixels;p->capacity=cap;return 1;
}
static unsigned WINAPI create_list(int width,int height,unsigned flags,int initial,int grow){
 if(width<=0||width>1024||height<=0||height>1024||(flags&~255u)||initial<0||grow<0)return fail(87);
 image36 *p=make_image(LIST36,width,height);
 if(!p)return 0;
 if(initial&&!reserve_list(p,initial)){drop_image(p);return fail(8);}
 p->grow=grow;return p->id;
}
static int WINAPI destroy_list(unsigned id){return drop_image(find_image(id,LIST36));}
static int WINAPI list_count(unsigned id){
 image36 *p=find_image(id,LIST36);return p?(int)p->count:0;
}
static int WINAPI list_size(unsigned id,int *x,int *y){
 if(!x||!y)return fail(87);
 image36 *p=find_image(id,LIST36);if(!p)return 0;
 *x=p->width;*y=p->height;return 1;
}
static int WINAPI add_masked(unsigned id,unsigned bitmap,u32 mask){
 image36 *p=find_image(id,LIST36),*b=find_image(bitmap,BITMAP36);
 if(!p||!b||b->height<p->height||b->width%p->width){fail(87);return -1;}
 unsigned n=b->width/p->width,first=p->count;
 if(!reserve_list(p,first+n))return -1;
 u32 color=mask_color36(mask,b->pixels[0]);
 u32 *out=p->pixels+first*p->width*p->height;
 for(unsigned k=0;k<n;k++)for(unsigned y=0;y<p->height;y++)for(unsigned x=0;x<p->width;x++)
  *out++=mask_pixel36(b->pixels[y*b->width+k*p->width+x],mask,color);
 p->count+=n;return (int)first;
}
static int paint_pixels36(window36 *w,image36 *d,const u32 *src,unsigned sw,unsigned sh,
                          int x,int y,unsigned width,unsigned height){
 if(x< -32768||y< -32768||x>32767-(int)width||y>32767-(int)height)return fail(87);
 for(unsigned top=0;top<height;top+=8)for(unsigned left=0;left<width;left+=16){
  unsigned cols=width-left,rows=height-top;
  if(cols>16)cols=16;
  if(rows>8)rows=8;
  wui_draw144 draw={.kind=4,.bounds={x+(int)left,y+(int)top,cols,rows},.clip=d->clip};
  for(unsigned r=0;r<rows;r++)for(unsigned c=0;c<cols;c++)
   draw.pixels[r*cols+c]=src[((top+r)*sh/height)*sw+(left+c)*sw/width];
  if(!bridge.call(WUI_DRAW144,w->native,&draw))return 0;
 }
 return 1;
}
static int WINAPI draw_list(unsigned id,int index,unsigned dc,int x,int y,unsigned flags){
 image36 *d=find_image(dc,DC36);if(!d)return 0;
 window36 *w=lookup(d->owner);if(!w)return fail(1400);
 image36 *p=find_image(id,LIST36);
 if(!p||index<0||(unsigned)index>=p->count)return fail(87);
 if(flags&~1u)return fail(50);
 const u32 *src=p->pixels+index*p->width*p->height;
 return paint_pixels36(w,d,src,p->width,p->height,x,y,p->width,p->height);
}
