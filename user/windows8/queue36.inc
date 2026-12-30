/* The kernel owns ordering, wakeups and thread identity. Convert only copied values. */
typedef struct {u32 window,msg,wp,lp,time;int x,y;} msg36;
_Static_assert(sizeof(msg36)==28,"Win32 MSG");
static int WINAPI post(unsigned id,unsigned msg,u32 wp,u32 lp){
 window36 *w=lookup(id);if(id&&!w)return fail(1400);
 wui_message144 data={.message=msg,.wparam=wp,.lparam=lp};
 return bridge.call(WUI_POST144,w?w->native:0,&data);
}
static unsigned WINAPI message_pos(void){return bridge.call(WUI_MESSAGE_POS36,0,0);}
static void WINAPI post_quit(int code){bridge.call(WUI_QUIT144,(unsigned)code,0);}
static int retrieve_raw36(msg36 *out,unsigned id,unsigned first,unsigned last,unsigned remove,int block){
 if(!out||remove>1){fail(87);return -1;}
 window36 *w=lookup(id);
 if(id&&id!=UINT32_MAX&&!w){fail(1400);return -1;}
 wui_filter144 filter={id==UINT32_MAX?UINT64_MAX:w?w->native:0,first,last,remove,0};
 for(;;){
  wui_message144 data;
  int result=bridge.call(WUI_PEEK144,(u32)&filter,&data);
  if(result<0)return -1;
  if(result){
   unsigned token=0;
   if(data.window){
    for(unsigned i=0;i<WUI_WINDOWS144;i++)
     if(windows[i].id&&windows[i].native==data.window){token=windows[i].id;break;}
    if(!token){fail(1400);return -1;}
   }
   *out=(msg36){token,data.message,(u32)data.wparam,(u32)data.lparam,data.time,data.x,data.y};
   return 1;
  }
  if(id!=UINT32_MAX&&((!first&&!last)||(first<=15&&last>=15))){
   for(unsigned i=0;i<WUI_WINDOWS144;i++){
    window36 *p=&windows[i];
    if(!p->id||!p->invalid||(id&&id!=p->id))continue;
    wui_view144 view;
    if(!read_window(p->id,&view)||!view.description.visible||
       view.thread!=bridge.tid())continue;
    *out=(msg36){.window=p->id,.msg=15,.time=bridge.ticks()};
    return 1;
   }
  }
  if(!block)return 0;
  if(bridge.call(WUI_WAIT144,(u32)&filter,0)<0)return -1;
 }
}
static int retrieve(msg36 *out,unsigned id,unsigned first,unsigned last,unsigned remove,int block){
 int rc=retrieve_raw36(out,id,first,last,remove,block);
 if(rc>0)local_deliver36(3,remove,out);
 return rc;
}
static int WINAPI peek(msg36 *out,unsigned id,unsigned first,unsigned last,unsigned remove){
 return retrieve(out,id,first,last,remove,0)>0;
}
static int WINAPI get_msg(msg36 *out,unsigned id,unsigned first,unsigned last){
 int rc=retrieve(out,id,first,last,1,1);
 return rc<0?-1:out->msg!=0x12;
}
static int WINAPI translate36(const msg36 *m){
 if(!m)return fail(87);
 if(m->msg!=0x100&&m->msg!=0x101&&m->msg!=0x104&&m->msg!=0x105)return 0;
 window36 *w=lookup(m->window);if(m->window&&!w)return fail(1400);
 wui_message144 v={.message=m->msg,.wparam=m->wp,.lparam=m->lp,.time=m->time,.x=m->x,.y=m->y};
 return bridge.call(WUI_TRANSLATE36,w?w->native:0,&v);
}
static unsigned WINAPI message_wait36(unsigned count,const unsigned *handles,int all,unsigned timeout,unsigned mask){
 if(!count&&(mask&32u)&&!(mask&~0x1dffu)){
  for(unsigned i=0;i<WUI_WINDOWS144;i++){
   window36 *w=windows+i;
   if(w->id&&w->invalid&&w->thread==bridge.tid()&&visible(w->id))return 0;
  }
 }
 return bridge.message_wait(count,handles,all,timeout,mask);
}
static unsigned WINAPI input_idle36(unsigned handle,unsigned timeout){
 return bridge.input_idle(handle,timeout);
}
static int WINAPI dispatch(const msg36 *m){
 if(!m)return fail(87);
 if(m->msg==0x113&&m->lp){
  typedef void (WINAPI *callback)(u32,u32,u32,u32);
  ((callback)m->lp)(m->window,m->msg,m->wp,m->time);return 0;
 }
 return m->window?message(m->window,m->msg,m->wp,m->lp):0;
}
