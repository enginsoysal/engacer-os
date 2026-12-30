/* Dialog resources in the current PE32 image. Share the PE directory and
 * standard/extended template readers with the AMD64 client. */
#include "resource-core144.h"
#include "dialog-core145.h"
static unsigned image_resource36(unsigned instance,const u16 *name,unsigned type,const void **out,unsigned *bytes){
 if(!instance)instance=bridge.image;
 unsigned size=instance==bridge.image?bridge.size:bridge.image_size(instance);
 if(!size)return 126;
 const uint8_t *base=(const uint8_t*)instance;
 if(!base||size<64)return 193;
 unsigned off=resource_u32_144(base+60);
 if(!resource_span144(off,144,size)||resource_u32_144(base+off)!=0x4550||
    resource_u16_144(base+off+24)!=0x10b)return 193;
 const uint8_t *opt=base+off+24;
 if(resource_u32_144(opt+92)<3)return 1812;
 resource_image144 image={base,size,resource_u32_144(opt+112),resource_u32_144(opt+116)};
 if(!resource_span144(image.directory,image.directory_bytes,image.image_bytes))return 193;
 resource_key144 kind={.numeric=1,.id=type},key={0};
 if((unsigned)name<=65535){key.numeric=1;key.id=(unsigned)name;}
 else while(name[key.units]){
  if(key.units==128)return 206;
  key.text[key.units]=name[key.units];key.units++;
 }
 resource_result144 item;
 unsigned rc=resource_find144(&image,&kind,&key,0x409,0,&item);
 if(rc)return rc;
 *out=base+item.data;*bytes=item.bytes;return 0;
}
static int WINAPI f_LoadStringW(unsigned instance,unsigned id,u16 *out,int capacity){
 if(!out||capacity<0||id>0xffffu){bridge.error(87);return 0;}
 const void *raw=0;unsigned bytes=0,units=0;
 const u16 *text=0;
 unsigned e=image_resource36(instance,(const u16*)((id>>4)+1),6,&raw,&bytes);
 if(!e)e=resource_string144(raw,bytes,id&15,&text,&units);
 if(e){if(capacity)out[0]=0;bridge.error(e);return 0;}
 if(!capacity){*(const u16**)out=text;return (int)units;}
 if(units>=(unsigned)capacity)units=(unsigned)capacity-1;
 for(unsigned i=0;i<units;++i)out[i]=text[i];
 out[units]=0;return (int)units;
}
static int WINAPI end_dialog36(unsigned id,int result){
 window36 *w=lookup(id);
 if(!w||!w->dialog||!w->dialog->modal||w->dialog->ended)return fail(1400);
 if(w->thread!=bridge.tid())return fail(5);
 w->dialog->result=result;w->dialog->ended=1;return 1;
}
static int WINAPI dialog_proc36(unsigned id,unsigned msg,u32 wp,u32 lp){
 window36 *w=lookup(id);if(!w||!w->dialog)return fail(1400);
 dialog36 *d=w->dialog;
 if(msg==0x82)d->ended=1;
 int handled=0;
 if(d->initialized&&d->callback)handled=((proc36)d->callback)(id,msg,wp,lp);
 if(!lookup(id)||msg==0x82)return 0;
 if(msg==0x110)return handled;
 if(handled)return 0;
 if(msg==0x10)return message(id,0x111,2,0);
 if(msg==0x111&&((wp&65535)==1||(wp&65535)==2)){
  if(d->modal)end_dialog36(id,wp&65535);else destroy(id);
  return 0;
 }
 return default_proc36(id,msg,wp,lp);
}
static unsigned WINAPI get_focus36(void){
 uint64_t native=0;
 if(!bridge.call(WUI_GETFOCUS36,0,&native))return 0;
 return local_owner36(native);
}
static unsigned WINAPI set_focus36(unsigned id){
 window36 *w=lookup(id);if(id&&!w)return fail(1400);
 uint64_t previous=0;
 if(!bridge.call(WUI_FOCUS144,w?w->native:0,&previous))return 0;
 return local_owner36(previous);
}
/* Creation sequence, not reusable slot index, determines tab order. */
static int WINAPI dialog_key36(unsigned id,const msg36 *m){
 window36 *dialog=lookup(id);
 if(!dialog||!dialog->dialog||!m||m->msg!=0x100)return 0;
 window36 *target=lookup(m->window);
 for(unsigned depth=0;target&&target!=dialog&&depth<WUI_WINDOWS144;depth++)
  target=lookup(target->parent);
 if(target!=dialog)return 0;
 if(m->wp==9){
  unsigned current=get_focus36(),next=0,wrap=0;
  int reverse=bridge.call(WUI_KEYSTATE145,16,0)&128;
  for(unsigned i=0;i<WUI_WINDOWS144;i++){
   window36 *w=windows+i;unsigned n=w->id;
   if(!n||w->parent!=id||!(w->style&0x10000)||!enabled(n)||!visible(n))continue;
   if(!wrap||(reverse?n>wrap:n<wrap))wrap=n;
   if((reverse?n<current:n>current)&&(!next||(reverse?n>next:n<next)))next=n;
  }
  if(!next)next=wrap;
  return next&&bridge.call(WUI_FOCUS144,lookup(next)->native,0);
 }
 if(m->wp!=13&&m->wp!=27)return 0;
 unsigned cmd=m->wp==27?2:1,button=0;
 for(unsigned i=0;i<WUI_WINDOWS144;i++){
  window36 *w=windows+i;
  if(!w->id||w->parent!=id)continue;
  if(m->wp==13&&w->kind==BUTTON36&&(w->style&15)==1){
   cmd=(unsigned)w->control;button=w->id;break;
  }
  if((unsigned)w->control==cmd)button=w->id;
 }
 if(button&&!enabled(button))return 0;
 message(id,0x111,cmd&65535,button);
 return 1;
}
static unsigned build_dialog36(unsigned instance,const u16 *name,unsigned owner,proc36 proc,u32 param,dialog36 *d){
 const void *data=0;unsigned size=0;
 if(owner&&!lookup(owner))return fail(1400);
 if(d->modal&&!proc)return fail(87);
 unsigned err=image_resource36(instance,name,5,&data,&size);
 if(err)return fail(err);
 dialog_template145 *t=global_alloc36(sizeof(*t));if(!t)return 0;
 err=dialog_parse145(data,size,t);
 if(!err&&(t->menu.text||t->menu.ordinal||t->title.ordinal||t->class_name.text||
    (t->class_name.ordinal&&t->class_name.ordinal!=32770)||(t->style&0x40000000)))err=50;
 if(err){global_release36(t);return fail(err);}
 wui_metrics144 metrics;
 if(!bridge.call(WUI_METRICS144,0,&metrics)){global_release36(t);return 0;}
 int ux=metrics.base_x,uy=metrics.base_y;
 int width=t->width*ux/4+2,height=t->height*uy/8+41;
 int x=t->x*ux/4,y=t->y*uy/8;
 if((t->style&0x800)||(!x&&!y)){
  int area[4]={0,0,(int)metrics.width,(int)metrics.work_height};
  if(owner&&!window_rect(owner,area)){global_release36(t);return 0;}
  x=area[0]+(area[2]-area[0]-width)/2;y=area[1]+(area[3]-area[1]-height)/2;
  if(x<0)x=0;
  if(y<0)y=0;
 }
 unsigned id=create_inner36(t->exstyle,u"#32770",t->title.text,t->style&~0x10000000u,
                    x,y,width,height,owner,0,instance,0,d);
 if(!id){global_release36(t);return 0;}
 d->callback=(u32)proc;
 unsigned first=0;
 for(unsigned i=0;i<t->count;i++){
  dialog_item145 *item=t->items+i;
  const u16 *cls=item->class_name.text;
  if(item->class_name.ordinal==0x80)cls=u"button";
  if(item->class_name.ordinal==0x82)cls=u"static";
  if(!cls||item->title.ordinal){err=50;break;}
  unsigned child=create(item->exstyle,cls,item->title.text,item->style|0x40000000u,
    item->x*ux/4,item->y*uy/8,item->width*ux/4,item->height*uy/8,id,item->id,instance,
    item->extra_bytes?(void*)item->extra:0);
  if(!child){err=1407;break;}
  if(!first&&(item->style&0x10000)&&enabled(child))first=child;
 }
 int show=d->modal||!!(t->style&0x10000000);
 global_release36(t);
 if(err){destroy(id);return fail(err);}
 d->initialized=1;
 int set_focus=message(id,0x110,first,param);
 if(!d->ended&&show){
  show36(id,5);
  if(lookup(id)&&!d->ended){
   unsigned focus=set_focus&&first&&lookup(first)?first:id;
   if(!bridge.call(WUI_FOCUS144,lookup(focus)->native,&d->previous)){
    destroy(id);return 0;
   }
  }
 }
 return id;
}
static unsigned WINAPI modeless36(unsigned instance,const u16 *name,unsigned owner,proc36 proc,u32 param){
 dialog36 *d=global_calloc36(1,sizeof(*d));if(!d)return 0;
 unsigned id=build_dialog36(instance,name,owner,proc,param,d);
 if(!id||d->ended){global_release36(d);return 0;}
 d->automatic=1;return id;
}
static int WINAPI modal36(unsigned instance,const u16 *name,unsigned owner,proc36 proc,u32 param){
 if(owner&&!lookup(owner))return fail(1400);
 dialog36 d={.modal=1};
 int restore=owner&&enabled(owner);
 if(restore){enable(owner,0);if(enabled(owner)){fail(5);return -1;}}
 unsigned id=build_dialog36(instance,name,owner,proc,param,&d);
 if(!id)d.result=-1;
 while(id&&!d.ended){
  msg36 m;int rc=get_msg(&m,0,0,0);
  if(rc<=0){if(!rc)post_quit((int)m.wp);d.result=rc<0?-1:0;break;}
  if(!dialog_key36(id,&m)){translate36(&m);dispatch(&m);}
 }
 if(lookup(id))destroy(id);
 if(restore&&lookup(owner))enable(owner,1);
 if(d.previous)bridge.call(WUI_FOCUS144,d.previous,0);
 return d.result;
}
