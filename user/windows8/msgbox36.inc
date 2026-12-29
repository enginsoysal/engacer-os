/* Modal USER32 messages for the i386 compositor client. The calling
 * thread sleeps in the native queue until it receives an actual choice. */
#include <engine/message-box36.h>
static rect36 button_bounds36(unsigned i,unsigned count,unsigned unit){
 int left=(234-(int)(64*(count-i)))*(int)unit/4;
 return (rect36){left,134,left+(int)unit*59/4,162};
}
static int box_draw36(unsigned id,const u16 *text,unsigned group,unsigned count,unsigned selected,unsigned unit){
 window36 *w=lookup(id);if(!w)return fail(1400);
 unsigned dc=get_dc(id);if(!dc)return 0;
 wui_draw144 reset={.kind=3};
 rect36 client={0,0,(int)w->width,(int)w->height};
 int ok=bridge.call(WUI_DRAW144,w->native,&reset)&&fill_rect(dc,&client,6);
 bk_mode(dc,1);
 rect36 r={20,18,client.right-20,123};
 if(ok&&text){
  while(*text){
   int n=0;
   while(text[n]&&text[n]!='\n'&&text[n]!='\r'&&n<159)n++;
   if(n&&!draw_text(dc,text,n,&r,0x820)){ok=0;break;}
   text+=n;
   if(*text=='\r')text++;
   if(*text=='\n')text++;
   r.top+=22;
  }
 }
 for(unsigned i=0;ok&&i<count;i++){
  rect36 b=button_bounds36(i,count,unit);
  ok=fill_rect(dc,&b,i==selected?14:17);
  b.left+=2;b.top+=2;b.right-=2;b.bottom-=2;
  if(ok)ok=fill_rect(dc,&b,16)&&draw_text(dc,labels36[groups36[group][i]],-1,&b,0x825);
 }
 release_dc(id,dc);return ok;
}
static int WINAPI box36(unsigned owner,const u16 *text,const u16 *caption,unsigned flags){
 unsigned group=flags&15,selected=(flags>>8)&3;
 if(group>=7||(flags&~0x30fu))return fail(50);
 if((text&&(u32)text<65536)||(caption&&(u32)caption<65536))return fail(50);
 unsigned count=1,cancel=group?0:1;
 while(count<3&&groups36[group][count])count++;
 for(unsigned i=0;i<count;i++)if(groups36[group][i]==2)cancel=2;
 if(selected>=count)selected=0;
 wui_metrics144 metrics;
 if(!bridge.call(WUI_METRICS144,0,&metrics))return 0;
 unsigned unit=metrics.base_x;
 int width=60*(int)unit+2,height=90*(int)metrics.base_y/8+41;
 int area[4]={0,0,(int)metrics.width,(int)metrics.work_height};
 if(owner&&!window_rect(owner,area))return 0;
 int x=area[0]+(area[2]-area[0]-width)/2,y=area[1]+(area[3]-area[1]-height)/2;
 unsigned slot=0;
 while(slot<WUI_WINDOWS144&&windows[slot].id)slot++;
 if(slot==WUI_WINDOWS144||sequence>=UINT32_MAX/WUI_WINDOWS144)return fail(1816);
 union {wui_description144 d;uint64_t handle;} request={0};
 request.d.bounds=(wui_rect144){x<0?0:x,y<0?0:y,width,height};
 request.d.style=0x90c80800;request.d.visible=request.d.enabled=1;
 if(owner)request.d.owner=lookup(owner)->native;
 if(!caption)caption=u"Error";
 for(unsigned i=0;caption[i];i++){if(i>=127)return fail(122);request.d.title[i]=caption[i];}
 for(unsigned i=0;i<6;i++)request.d.class_name[i]=u"#32770"[i];
 if(!bridge.call(WUI_CREATE144,0,&request))return 0;
 unsigned id=++sequence*WUI_WINDOWS144+slot;
 windows[slot]=(window36){.native=request.handle,.id=id,.width=width-2,.height=height-41,.style=0x90c80800,.thread=bridge.tid()};
 int restore=owner&&enabled(owner);
 if(restore){enable(owner,0);if(enabled(owner)){destroy(id);return fail(5);}}
 int result=0,dirty=1,pressed=-1;
 for(;;){
  if(dirty&&!box_draw36(id,text,group,count,selected,unit))break;
  dirty=0;
  msg36 m;int rc=get_msg(&m,id,0,0);
  if(rc<=0){if(!rc)post_quit((int)m.wp);break;}
  if(m.msg==0x100){
   if(m.wp==13)result=groups36[group][selected];
   if(m.wp==27)result=cancel;
   if(m.wp==9||m.wp==37||m.wp==39){
    selected=(selected+(m.wp==37?count-1:1))%count;dirty=1;
   }
  }else if(m.msg==0x10)result=cancel;
  else if(m.msg==0xf){validate(id,0);dirty=1;}
  else if(m.msg==0x201||m.msg==0x202){
   int mx=(int16_t)m.lp,my=(int16_t)(m.lp>>16),hit=-1;
   for(unsigned i=0;i<count;i++){
    rect36 b=button_bounds36(i,count,unit);
    if(mx>=b.left&&mx<b.right&&my>=b.top&&my<b.bottom)hit=(int)i;
   }
   if(m.msg==0x201){pressed=hit;if(hit>=0){selected=hit;dirty=1;}}
   else{if(hit>=0&&pressed==hit)result=groups36[group][hit];pressed=-1;}
  }
  if(result)break;
 }
 destroy(id);if(restore)enable(owner,1);
 return result;
}
static int WINAPI indirect_box36(const box_params36 *p){
 if(!p||p->size!=sizeof(*p))return fail(87);
 if(p->callback||p->language||p->icon)return fail(50);
 return box36(p->owner,p->text,p->caption,p->flags);
}
