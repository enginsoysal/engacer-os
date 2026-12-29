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
 if(!(view.description.style&0x21000000u))w->normal=view.description.bounds;
 if(!(p.flags&1)&&w->width&&w->height&&!paint(w))return 0;
 message(id,0x47,0,(u32)&p);
 return 1;
}
static int WINAPI show36(unsigned id,int command){
 if(command<0||command>11)return fail(50);
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(w->thread!=bridge.tid())return fail(5);
 wui_view144 v;if(!read_window(id,&v))return 0;
 unsigned old=v.description.visible,on=!!command;
 unsigned style=v.description.style,restore=w->restore_max;
 wui_rect144 normal=w->normal;
 if(!(style&0x21000000u))normal=v.description.bounds;
 if(command==10)command=1;
 if(command==2||command==6||command==7||command==11){
  restore=restore||!!(style&0x1000000u);
  v.description.style=(style&~0x1000000u)|0x20000000u;
 }else if(command==3||(command==9&&(style&0x20000000u)&&restore)){
  wui_metrics144 metrics;if(!bridge.call(WUI_METRICS144,0,&metrics))return 0;
  v.description.bounds=(wui_rect144){0,0,(int)metrics.width,(int)metrics.work_height};
  v.description.style=(style&~0x20000000u)|0x1000000u;
 }else if(command==1||command==4||command==9){
  v.description.style=style&~0x21000000u;
  v.description.bounds=normal;restore=0;
 }
 v.description.visible=on;
 if(on)v.description.style|=0x10000000u;else v.description.style&=~0x10000000u;
 if(!update_window(id,&v.description))return 0;
 w->style=v.description.style;w->normal=normal;w->restore_max=restore;
 if(!read_window(id,&v))return 0;
 if(on&&w->width&&w->height&&!paint(w))return 0;
 if(old!=on)message(id,0x18,on,0);
 if(lookup(id)&&((style^w->style)&0x21000000u)){
  pos36 pos={.id=id};
  changed36(id,&pos);
 }
 return old;
}
