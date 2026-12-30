/* Current xHCI device instances. The kernel's generation and slot form
 * a DEVINST. A removal followed by port reuse must invalidate the old ID. */
typedef struct {unsigned id;WCHAR name[160];} cm_node36;
typedef struct {unsigned count;cm_node36 node[RAW1413_SLOTS];} cm_list36;
static unsigned cm_snapshot36(cm_list36 *list){
 w8_usb_vendor_device1413 devices[RAW1413_SLOTS];
 int64_t count=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_INSTANCE_LIST36,
                            0,(uintptr_t)devices,sizeof(devices),0);
 if(count<0||count>RAW1413_SLOTS)return CM_FAILURE1413;
 list->count=0;
 for(unsigned i=0;i<(unsigned)count;++i){
  cm_node36 *node=list->node+list->count;
  node->id=(unsigned)devices[i].device;
  if(usb_instance1413(&devices[i].identity,node->name))++list->count;
 }
 return 0;
}
static cm_node36 *cm_find36(cm_list36 *list,unsigned id){
 for(unsigned i=0;i<list->count;++i)if(list->node[i].id==id)return list->node+i;
 return 0;
}
static unsigned MS cm_locate36(unsigned *out,const WCHAR *name,unsigned flags){
 if(!out)return CM_INVALID_POINTER1413;
 if(flags)return CM_INVALID_FLAG1413;
 if(!name||!*name)return 0x34;
 cm_list36 list;
 if(cm_snapshot36(&list))return CM_FAILURE1413;
 for(unsigned i=0;i<list.count;++i)if(!text_wcsicmp36(list.node[i].name,name)){
  *out=list.node[i].id;return 0;
 }
 return 13;
}
static unsigned MS cm_id36(unsigned id,WCHAR *out,unsigned capacity,unsigned flags){
 if(!out)return CM_INVALID_POINTER1413;
 if(flags)return CM_INVALID_FLAG1413;
 cm_list36 list;
 if(cm_snapshot36(&list))return CM_FAILURE1413;
 cm_node36 *node=cm_find36(&list,id);
 if(!node)return 13;
 unsigned need=wlen8(node->name)+1;
 memcpy(out,node->name,(need<capacity?need:capacity)*sizeof(WCHAR));
 return capacity<need?CM_BUFFER_SMALL1413:0;
}
typedef struct {unsigned size,flags,type,reserved;WCHAR instance[200];} cm_filter36;
typedef struct {unsigned type,reserved;WCHAR instance[200];} cm_event36;
typedef unsigned (MS *cm_callback36)(HANDLE,void*,unsigned,const cm_event36*,unsigned);
typedef struct cm_watch36 {
 struct cm_watch36 *next;
 HANDLE cookie,stop,thread;
 unsigned worker_id;
 cm_callback36 callback;
 void *context;
 WCHAR filter[200];
 cm_list36 previous;
} cm_watch36;
static cm_watch36 *cm_watches36;
static lock142 cm_lock36;
static uint64_t cm_serial36;
static void cm_emit36(cm_watch36 *watch,const cm_node36 *node,unsigned action){
 if(*watch->filter&&text_wcsicmp36(watch->filter,node->name))return;
 cm_event36 event={.type=2};
 unsigned bytes=(wlen8(node->name)+1)*sizeof(WCHAR);
 memcpy(event.instance,node->name,bytes);
 watch->callback(watch->cookie,watch->context,action,&event,8+bytes);
}
static unsigned MS cm_worker36(void *arg){
 cm_watch36 *watch=arg;
 cm_list36 current;
 while(f_WaitForSingleObject(watch->stop,25)==258){
  if(cm_snapshot36(&current))continue;
  for(unsigned i=0;i<watch->previous.count;++i){
   cm_node36 *old=watch->previous.node+i;
   if(!cm_find36(&current,old->id))cm_emit36(watch,old,9);
  }
  for(unsigned i=0;i<current.count;++i){
   cm_node36 *node=current.node+i;
   if(!cm_find36(&watch->previous,node->id)){
    cm_emit36(watch,node,7);
    cm_emit36(watch,node,8);
   }
  }
  watch->previous=current;
 }
 return 0;
}
static unsigned MS cm_subscribe36(const cm_filter36 *filter,void *context,cm_callback36 callback,HANDLE *out){
 if(!filter||!callback||!out)return CM_INVALID_POINTER1413;
 *out=0;
 if(filter->size!=sizeof(*filter))return 0x3b;
 if(filter->reserved||filter->type>2)return 0x1f;
 if(filter->type!=2)return 0x34;
 if(filter->flags&~2u)return CM_INVALID_FLAG1413;
 if((filter->flags==2)!=(!filter->instance[0]))return 0x1f;
 unsigned n=0;
 while(n<200&&filter->instance[n])++n;
 if(n==200)return 0x1f;
 cm_watch36 *watch=alloc8(sizeof(*watch));
 if(!watch)return 2;
 memset(watch,0,sizeof(*watch));
 if(cm_snapshot36(&watch->previous)){free8(watch);return CM_FAILURE1413;}
 watch->stop=f_CreateEventW(0,1,0,0);
 if(!watch->stop){free8(watch);return 2;}
 watch->callback=callback;watch->context=context;
 memcpy(watch->filter,filter->instance,n*sizeof(WCHAR));
 lock_enter142(&cm_lock36);
 watch->cookie=++cm_serial36;
 watch->thread=f_CreateThread(0,0,(uintptr_t)cm_worker36,watch,0,&watch->worker_id);
 if(!watch->thread){
  lock_leave142(&cm_lock36);f_CloseHandle(watch->stop);free8(watch);return 2;
 }
 watch->next=cm_watches36;cm_watches36=watch;
 *out=watch->cookie;lock_leave142(&cm_lock36);return 0;
}
static unsigned MS cm_cancel36(HANDLE cookie){
 lock_enter142(&cm_lock36);
 cm_watch36 **p=&cm_watches36;
 while(*p&&(*p)->cookie!=cookie)p=&(*p)->next;
 cm_watch36 *watch=*p;
 if(!watch){lock_leave142(&cm_lock36);return 0x1f;}
 if(watch->worker_id==tid142()||!f_SetEvent(watch->stop)){
  lock_leave142(&cm_lock36);return CM_FAILURE1413;
 }
 *p=watch->next;
 lock_leave142(&cm_lock36);
 if(f_WaitForSingleObject(watch->thread,UINT32_MAX)!=0)return CM_FAILURE1413;
 f_CloseHandle(watch->thread);f_CloseHandle(watch->stop);
 free8(watch);return 0;
}
