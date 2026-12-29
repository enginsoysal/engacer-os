/* Selected native apartment/target lifetime. RPC, class activation and drag loops remain separate. */
typedef struct apartment144 {struct apartment144*next;unsigned thread,model,count,ole,type;struct com_thread_context1411 *context;} apartment144;
static apartment144*apartments144;static lock142 apartment_lock144;static unsigned thread_cleanup144[16];
static apartment144 *apartment_find144(unsigned thread){for(apartment144*p=apartments144;p;p=p->next)if(p->thread==thread)return p;return 0;}
#include <engine/apartment36.h>
#ifdef ENGINE_M14
#include <engine/windows/guid.h>
static int MS f_IIDFromString(const WCHAR*input,void*out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,16,2,0,0))return (int)0x80070057u;
 unsigned n=0;WCHAR text[39];
 if(input)for(;n<39;++n){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)input+2*n,2,1,0,0))return (int)0x80070057u;
  text[n]=input[n];if(!text[n])break;
 }
 return (int)win_iid36(input?text:0,n,out);
}
#endif
static int apartment_initialize144(void*reserved,unsigned flags){
 unsigned thread=tid142(),model=flags&2;
 lock_enter142(&apartment_lock144);
 apartment144*p=apartment_find144(thread);
 unsigned previous=apartment_admit36(reserved!=0,flags,p?p->count:0,p?p->model:0);
 if(previous>1){lock_leave142(&apartment_lock144);return (int)previous;}
 if(!p){p=calloc8(1,sizeof(*p));if(!p){lock_leave142(&apartment_lock144);return(int)0x8007000eu;}p->thread=thread;p->model=model;p->type=model?3:1;
 if(model)for(apartment144 *active=apartments144;active;active=active->next)
  if(active->model){p->type=0;break;}
 p->next=apartments144;apartments144=p;}++p->count;lock_leave142(&apartment_lock144);return previous;}
#ifdef ENGINE_M14
#include "com-spy1411.inc"
static void com_local_cleanup1411(unsigned);
static int MS f_CoCreateGuid(void *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,16,2,0,0))return (int)0x80070057u;
 uint8_t guid[16];
 if(!f_SystemFunction036(guid,sizeof(guid)))return (int)0x80004005u;
 guid[7]=(guid[7]&0x0f)|0x40;
 guid[8]=(guid[8]&0x3f)|0x80;
 memcpy(out,guid,sizeof(guid));
 return 0;
}

#include "com-context1411.inc"
#else
static void apartment_free144(apartment144 *apartment){free8(apartment);}
#endif
static int MS f_CoInitializeEx(void *reserved,unsigned flags){
#ifdef ENGINE_M14
 unsigned slot=tid142()&255;
 if(slot>=16)fail8("Invalid COM initialization thread slot.");
 initialize_spy_thread1411 *thread=initialize_spies1411+slot;
 void *spies[8];
 unsigned count=spy_begin1411(thread,spies);
 for(unsigned i=0;i<count;++i)
  ((int (MS *)(void *,unsigned,unsigned))spy_methods1411(spies[i])[3])(
   spies[i],flags,apartment_refs1411());
#endif
 int status=apartment_initialize144(reserved,flags);
#ifdef ENGINE_M14
 for(unsigned i=0;i<count;++i)
  status=((int (MS *)(void *,int,unsigned,unsigned))spy_methods1411(spies[i])[4])(
   spies[i],status,flags,apartment_refs1411());
 spy_end1411(thread);
#endif
 return status;
}
#ifdef ENGINE_M14
static int MS f_CoWaitForMultipleHandles(unsigned flags,unsigned timeout,unsigned count,
                                         const HANDLE *handles,unsigned *index){
 if(!index||sys8(W8_SYS_ACCESS,(uintptr_t)index,sizeof(*index),2,0,0))
  return (int)0x80070057u;
 *index=0;
 if(!handles||(flags&~31u)||count>32)return (int)0x80070057u;
 if(!count)return (int)0x80010120u;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)handles,count*sizeof(*handles),1,0,0))
  return (int)0x80070057u;
 lock_enter142(&apartment_lock144);
 apartment144 *apartment=apartment_find144(tid142());
 unsigned sta=apartment&&apartment->model==2;
 lock_leave142(&apartment_lock144);
 /* Window-message dispatch requires the STA modal loop. */
 if(sta&&(flags&16))return (int)0x80004001u;
 f_SetErrorInfo(0,0);
 unsigned status=f_WaitForMultipleObjectsEx(count,handles,flags&1,timeout,(flags&2)!=0);
 *index=status;
 if(status==258)return (int)0x80010115u;
 if(status==UINT32_MAX){
  unsigned error=f_GetLastError();
  return error?(int)(0x80070000u|(error&65535u)):(int)0x80004005u;
 }
 return 0;
}
#endif
static int MS f_CoInitialize(void*reserved){return f_CoInitializeEx(reserved,2);}
static void drop_release144(ui_window_runtime144*w){lock_enter142(&ui_lock144);void*object=w->drop_target;unsigned pending=w->drop_pending;w->drop_target=0;w->drop_pending=0;lock_leave142(&ui_lock144);if(object&&!pending){void**vtable=*(void***)object;((unsigned(MS*)(void*))vtable[2])(object);}}
static void apartment_targets144(unsigned thread){for(;;){ui_window_runtime144*chosen=0;lock_enter142(&ui_lock144);for(ui_window_runtime144*w=ui_runtime_windows144;w;w=w->next)if(w->thread==thread&&w->drop_target&&!w->drop_pending){chosen=w;break;}lock_leave142(&ui_lock144);if(!chosen)break;drop_release144(chosen);}}
static void apartment_uninitialize144(void){unsigned thread=tid142();lock_enter142(&apartment_lock144);apartment144*p=apartment_find144(thread);unsigned removed=0;if(p&&p->count&&!--p->count){apartment144**link=&apartments144;while(*link&&*link!=p)link=&(*link)->next;if(*link)*link=p->next;apartment_free144(p);removed=1;}lock_leave142(&apartment_lock144);if(removed)apartment_targets144(thread);}
static void MS f_CoUninitialize(void){
#ifdef ENGINE_M14
 unsigned slot=tid142()&255;
 if(slot>=16)fail8("Invalid COM initialization thread slot.");
 initialize_spy_thread1411 *thread=initialize_spies1411+slot;
 void *spies[8];
 unsigned count=spy_begin1411(thread,spies);
 for(unsigned i=0;i<count;++i)
  ((int (MS *)(void *,unsigned))spy_methods1411(spies[i])[5])(spies[i],apartment_refs1411());
#endif
 apartment_uninitialize144();
#ifdef ENGINE_M14
 if(!apartment_refs1411())com_local_cleanup1411(tid142());
#endif
#ifdef ENGINE_M14
 for(unsigned i=0;i<count;++i)
  ((int (MS *)(void *,unsigned))spy_methods1411(spies[i])[6])(spies[i],apartment_refs1411());
 spy_end1411(thread);
#endif
}
static int MS f_OleInitialize(void*reserved){if(reserved)return(int)0x80070057u;int result=f_CoInitializeEx(0,2);if(result<0)return result;lock_enter142(&apartment_lock144);apartment144*p=apartment_find144(tid142());if(p)++p->ole;lock_leave142(&apartment_lock144);return result;}
static void MS f_OleUninitialize(void){lock_enter142(&apartment_lock144);apartment144*p=apartment_find144(tid142());unsigned present=p&&p->ole;if(present)--p->ole;lock_leave142(&apartment_lock144);if(present)f_CoUninitialize();}
static int MS f_RegisterDragDrop(HANDLE handle,void*object){if(!object)return(int)0x80070057u;lock_enter142(&apartment_lock144);apartment144*p=apartment_find144(tid142());unsigned initialized=p&&p->ole;lock_leave142(&apartment_lock144);if(!initialized)return(int)0x8007000eu;wui_view144 view;if(!window_view144(handle,&view)||view.thread!=tid142())return(int)0x80040102u;
 lock_enter142(&ui_lock144);ui_window_runtime144*w=ui_window_lookup144(handle);if(!w||w->destroying){lock_leave142(&ui_lock144);return(int)0x80040102u;}if(w->drop_target){lock_leave142(&ui_lock144);return(int)0x80040101u;}w->drop_target=object;w->drop_pending=1;lock_leave142(&ui_lock144);
 void**vtable=*(void***)object;((unsigned(MS*)(void*))vtable[1])(object);
 lock_enter142(&ui_lock144);w=ui_window_lookup144(handle);unsigned valid=w&&w->drop_target==object&&w->drop_pending;if(valid)w->drop_pending=0;lock_leave142(&ui_lock144);if(!valid){((unsigned(MS*)(void*))vtable[2])(object);return(int)0x80040102u;}return 0;
}
static int MS f_RevokeDragDrop(HANDLE handle){lock_enter142(&ui_lock144);ui_window_runtime144*w=ui_window_lookup144(handle);if(!w||w->thread!=tid142()){lock_leave142(&ui_lock144);return(int)0x80040102u;}if(!w->drop_target||w->drop_pending){lock_leave142(&ui_lock144);return(int)0x80040100u;}lock_leave142(&ui_lock144);drop_release144(w);return 0;}
static void cleanup_thread144(void){unsigned thread=tid142(),slot=thread&255;if(slot>=16)fail8("Invalid native GUI thread slot during cleanup.");if(thread_cleanup144[slot]==thread)fail8("Recursive native GUI thread termination.");thread_cleanup144[slot]=thread;
 for(;;){HANDLE handle=0;lock_enter142(&ui_lock144);for(ui_window_runtime144*w=ui_runtime_windows144;w;w=w->next)if(w->thread==thread&&!w->destroying){handle=w->handle;break;}lock_leave142(&ui_lock144);if(!handle)break;if(!f_DestroyWindow(handle))fail8("Native thread window cleanup failed.");}
 dialog_cleanup_thread145(thread);
#ifdef ENGINE_M14
 f_SetErrorInfo(0,0);
 com_local_cleanup1411(thread);
 initialize_spy_thread1411 *spies=initialize_spies1411+slot;
 spies->depth=0;
 for(unsigned i=0;i<8;++i)spies->entries[i].cookie=0;
 spy_collect1411(spies);
#endif
 lock_enter142(&apartment_lock144);apartment144**link=&apartments144;while(*link){apartment144*p=*link;if(p->thread==thread){*link=p->next;apartment_free144(p);break;}link=&p->next;}lock_leave142(&apartment_lock144);thread_cleanup144[slot]=0;
}
