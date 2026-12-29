/* Per-window dirty rectangles and lifetime-bound paint DCs for PE32. */
#include <engine/paint36.h>
typedef struct {int left,top,right,bottom;} rect36;
typedef struct {unsigned dc;int erase;rect36 rect;int restore,increment;unsigned char reserved[32];} paint36;
_Static_assert(sizeof(paint36)==64,"i386 PAINTSTRUCT");
static int WINAPI invalidate(unsigned id,const rect36 *in,int erase){
 int client[4];if(!client_rect(id,client))return 0;
 window36 *w=lookup(id);if(!w)return fail(1400);
 rect36 r=in?*in:(rect36){0,0,client[2],client[3]};
 if(!extend_damage36(&w->damage,w->invalid,client[2],client[3],r.left,r.top,r.right,r.bottom))return 1;
 w->invalid=1;w->erase|=!!erase;return 1;
}
static int WINAPI validate(unsigned id,const rect36 *r){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(r&&w->invalid&&(r->left>w->damage.x||r->top>w->damage.y||
    r->right<w->damage.x+w->damage.width||r->bottom<w->damage.y+w->damage.height))return fail(50);
 w->invalid=w->erase=0;return 1;
}
static int WINAPI update_rect(unsigned id,rect36 *out,int erase){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(erase&&w->invalid&&w->erase)return fail(50);
 if(out)*out=w->invalid?(rect36){w->damage.x,w->damage.y,w->damage.x+w->damage.width,w->damage.y+w->damage.height}:(rect36){0};
 return w->invalid;
}
static unsigned WINAPI begin_paint(unsigned id,paint36 *out){
 if(!out)return fail(87);
 window36 *w=lookup(id);if(!w)return fail(1400);
 unsigned dc=get_dc(id);if(!dc)return 0;
 image36 *d=find_image(dc,DC36);
 if(!d)return 0;
 *out=(paint36){.dc=dc,.erase=(int)w->erase};
 update_rect(id,&out->rect,0);
 d->painting=1;
 d->clip=w->invalid?w->damage:(wui_rect144){0};
 if(d->clip.x==0&&d->clip.y==0&&d->clip.width==(int)w->width&&d->clip.height==(int)w->height){
  wui_draw144 clear={.kind=3};
  if(!bridge.call(WUI_DRAW144,w->native,&clear)){release_dc(id,dc);return 0;}
 }
 validate(id,0);return dc;
}
static int WINAPI end_paint(unsigned id,const paint36 *p){
 if(!p)return fail(87);
 image36 *d=find_image(p->dc,DC36);
 if(!d||!d->painting||d->owner!=id)return fail(6);
 return release_dc(id,p->dc);
}
static unsigned WINAPI sys_color(int index){
 u32 c;
 if(!system_color36(index,&c))return fail(50);
 return c;
}
static unsigned WINAPI solid_brush(u32 color){
 if(color>>24)return fail(50);
 image36 *p=make_image(BRUSH36,0,0);
 if(!p)return 0;
 p->color=color;return p->id;
}
static unsigned WINAPI indirect_brush(const u32 *p){
 if(!p)return fail(87);
 if(p[0])return fail(50);
 return solid_brush(p[1]);
}
static int WINAPI fill_rect(unsigned dc,const rect36 *r,unsigned brush){
 image36 *d=find_image(dc,DC36);if(!d||!r||!brush)return fail(87);
 window36 *w=lookup(d->owner);if(!w)return fail(1400);
 u32 color;
 if(brush<=31){if(!system_color36(brush-1,&color))return fail(50);}
 else{
  image36 *b=find_image(brush,BRUSH36);if(!b)return 0;
  color=b->color;
 }
 if(r->right<=r->left||r->bottom<=r->top)return 1;
 if((int64_t)r->right-r->left>16384||(int64_t)r->bottom-r->top>16384)return fail(87);
 wui_draw144 draw={.kind=1,.color=mask_color36(color,0),.clip=d->clip,
                   .bounds={r->left,r->top,r->right-r->left,r->bottom-r->top}};
 return bridge.call(WUI_DRAW144,w->native,&draw);
}
