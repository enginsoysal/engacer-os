/* Geometry-only positioning within the current stacking order. */
typedef struct pos36 {unsigned id,after;int x,y,width,height;unsigned flags;} pos36;
_Static_assert(sizeof(pos36)==28,"i386 WINDOWPOS");
static int valid_pos36(const pos36 *p){
 return (p->width>=0&&p->width<=16384&&p->height>=0&&p->height<=16384&&
         p->x>=-32768&&p->x<=32767&&p->y>=-32768&&p->y<=32767)||fail(87);
}
static int changed36(unsigned id,const pos36 *pos){
 if(!pos||pos->id!=id)return fail(87);
 unsigned flags=pos->flags;
 if(!(flags&2)){
  int p[2]={0};
  window36 *w=lookup(id);if(!w)return fail(1400);
  unsigned parent=w->parent;
  if(!to_screen(id,p)||(parent&&!to_client(parent,p)))return 0;
  message(id,3,0,(p[0]&65535)|((unsigned)p[1]<<16));
 }
 if(!(flags&1)){
  int r[4];if(client_rect(id,r)){
   unsigned style=lookup(id)->style;
   message(id,5,style&0x20000000?1:style&0x1000000?2:0,(r[2]&65535)|((unsigned)r[3]<<16));
  }
 }
 return 0;
}
static int WINAPI position36(unsigned id,unsigned after,int x,int y,int width,int height,unsigned flags){
 if(!wui_pos_flags36(flags))return fail(50);
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(w->thread!=bridge.tid())return fail(5);
 wui_view144 view;if(!read_window(id,&view))return 0;
 wui_rect144 a=view.description.bounds;
 pos36 p={id,after,flags&2?a.x:x,flags&2?a.y:y,flags&1?a.width:width,flags&1?a.height:height,flags};
 if(!valid_pos36(&p))return 0;
 if(!(flags&0x400))message(id,0x46,0,(u32)&p);
 if(p.id!=id)return fail(87);
 if(!wui_pos_flags36(p.flags))return fail(50);
 if(!read_window(id,&view))return 0;
 a=view.description.bounds;
 if(p.flags&2){p.x=a.x;p.y=a.y;}
 if(p.flags&1){p.width=a.width;p.height=a.height;}
 if(!valid_pos36(&p))return 0;
 if(p.x==a.x&&p.y==a.y)p.flags|=2;
 if(p.width==a.width&&p.height==a.height)p.flags|=1;
 view.description.bounds=(wui_rect144){p.x,p.y,p.width,p.height};
 if(!update_window(id,&view.description)||!read_window(id,&view))return 0;
 if(!(p.flags&1)&&w->width&&w->height&&!paint(w))return 0;
 message(id,0x47,0,(u32)&p);
 return 1;
}
static int WINAPI show36(unsigned id,int command){
 if(command!=0&&command!=1&&command!=4&&command!=5&&command!=8)return fail(50);
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(w->thread!=bridge.tid())return fail(5);
 wui_view144 v;if(!read_window(id,&v))return 0;
 unsigned old=v.description.visible,on=!!command;
 if(on==old)return old;
 v.description.visible=on;
 if(on)v.description.style|=0x10000000u;else v.description.style&=~0x10000000u;
 if(!update_window(id,&v.description))return 0;
 w->style=v.description.style;
 if(on&&!paint(w))return 0;
 message(id,0x18,on,0);
 return old;
}
