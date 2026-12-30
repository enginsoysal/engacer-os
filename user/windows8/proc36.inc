/* Keep callbacks entirely in the owning i386 process. The class proc
 * remains callable after subclassing without routing back to the hook. */
static unsigned WINAPI set_cursor36(unsigned);
static int WINAPI show36(unsigned,int);
static int WINAPI destroy(unsigned id);
static int WINAPI message(unsigned,unsigned,u32,u32);
struct pos36;
static int changed36(unsigned,const struct pos36*);
static int WINAPI call_proc36(proc36 proc,unsigned id,unsigned msg,u32 wp,u32 lp){
 if(!proc)return fail(87);
 return proc(id,msg,wp,lp);
}
static int WINAPI default_proc36(unsigned id,unsigned msg,u32 wp,u32 lp){
 switch(msg){
 case 0x47:return changed36(id,(const struct pos36*)lp);
 case 0x20:{
  window36 *w=lookup(id);if(w&&w->cls&&w->cls->def.cursor){
   set_cursor36(w->cls->def.cursor);return 1;
  }
  return 0;
 }
 case 0xf:{
  window36 *w=lookup(id);if(!w)return fail(1400);
  w->invalid=w->erase=0;return 0;
 }
 case 0x81:return 1;
 case 0x112:
  if((wp&0xfff0)==0xf060)message(id,0x10,0,0);
  else if((wp&0xfff0)==0xf020)show36(id,2);
  else if((wp&0xfff0)==0xf030)show36(id,3);
  else if((wp&0xfff0)==0xf120)show36(id,9);
  else fail(50);
  return 0;
 case 0x10:destroy(id);return 0;
 case 0xc:case 0xd:case 0xe:return builtin36(id,msg,wp,lp);
 default:return 0;
 }
}
static int WINAPI message(unsigned id,unsigned msg,u32 wp,u32 lp){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(w->thread&&w->thread!=bridge.tid())return fail(50);
 local_sent36 sent={lp,wp,msg,id};local_deliver36(4,1,&sent);
 w=lookup(id);if(!w)return fail(1400);
 int result=call_proc36(w->proc?(proc36)w->proc:builtin36,id,msg,wp,lp);
 local_done36 done={result,{lp,wp,msg,id}};local_deliver36(12,1,&done);
 return result;
}
static unsigned WINAPI get_long36(unsigned id,int index){
 window36 *w=lookup(id);if(!w)return fail(1400);
 wui_view144 view;
 if(index>=0&&(unsigned)index+4<=w->extra_size){u32 n;__builtin_memcpy(&n,w->extra+index,4);return n;}
 switch(index){
 case -21:return w->userdata;
 case -4:return w->proc?w->proc:(unsigned)builtin36;
 case -12:return w->control;
 case -16:case -20:
  if(!read_window(id,&view))return 0;
  return index==-16?view.description.style:view.description.exstyle;
 default:return fail(1413);
 }
}
static unsigned WINAPI set_long36(unsigned id,int index,u32 value){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(w->thread&&w->thread!=bridge.tid())return fail(5);
 unsigned old;
 if(index>=0&&(unsigned)index+4<=w->extra_size){__builtin_memcpy(&old,w->extra+index,4);__builtin_memcpy(w->extra+index,&value,4);return old;}
 switch(index){
 case -21:old=w->userdata;w->userdata=value;return old;
 case -12:old=w->control;w->control=(int)value;return old;
 case -4:
  if(!value)return fail(87);
  old=w->proc?w->proc:(unsigned)builtin36;
  w->proc=value;return old;
 default:return fail(50);
 }
}
