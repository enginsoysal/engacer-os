/* Keep callbacks entirely in the owning i386 process. The class proc
 * remains callable after subclassing without routing back to the hook. */
typedef int (WINAPI *proc36)(unsigned,unsigned,u32,u32);
static int WINAPI destroy(unsigned id);
struct pos36;
static int changed36(unsigned,const struct pos36*);
static int WINAPI call_proc36(proc36 proc,unsigned id,unsigned msg,u32 wp,u32 lp){
 if(!proc)return fail(87);
 return proc(id,msg,wp,lp);
}
static int WINAPI default_proc36(unsigned id,unsigned msg,u32 wp,u32 lp){
 switch(msg){
 case 0x47:return changed36(id,(const struct pos36*)lp);
 case 0x81:return 1;
 case 0x10:return destroy(id);
 case 0xc:case 0xd:case 0xe:case 0xf:return builtin36(id,msg,wp,lp);
 default:return 0;
 }
}
static int WINAPI message(unsigned id,unsigned msg,u32 wp,u32 lp){
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(w->thread&&w->thread!=bridge.tid())return fail(50);
 return call_proc36(w->proc?(proc36)w->proc:builtin36,id,msg,wp,lp);
}
static unsigned WINAPI get_long36(unsigned id,int index){
 window36 *w=lookup(id);if(!w)return fail(1400);
 wui_view144 view;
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
