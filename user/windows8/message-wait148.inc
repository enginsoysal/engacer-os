static unsigned MS f_WaitForInputIdle(HANDLE process,unsigned timeout){
 w8_wait_request142 request={.all=16,.count=1,.timeout=timeout,.handles={process}};
 int64_t result=(int64_t)sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&request,0,0,0,0);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 return (unsigned)result;
}
static unsigned MS f_MsgWaitForMultipleObjectsEx(unsigned count,const HANDLE *handles,
                                                 unsigned timeout,unsigned mask,unsigned flags){
 if(count>31||(count&&!handles)||(flags&~7u)||(mask&~0x1dffu)){last8(87);return UINT32_MAX;}
 if(count&&sys8(W8_SYS_ACCESS,(uintptr_t)handles,count*sizeof(*handles),1,0,0)){
  last8(998);return UINT32_MAX;
 }
 if(!count&&(mask&32u)&&!(flags&2)){
  lock_enter142(&ui_lock144);
  unsigned ready=0;
  for(ui_window_runtime144 *window=ui_runtime_windows144;window;window=window->next)
   if(window->thread==tid142()&&window->description.visible&&window->invalid&&
      (!window->paint_seen148||(flags&4))){ready=1;break;}
  lock_leave142(&ui_lock144);
  if(ready)return 0;
 }
 w8_wait_request142 request={.all=2|(flags&5)|((flags&2)?8:0),.count=count,.timeout=timeout,.pad=mask};
 if(count)memcpy(request.handles,handles,count*sizeof(*handles));
 int64_t result=(int64_t)sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&request,0,0,0,0);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 if(result==192)dispatch_user_apcs1411();
 return (unsigned)result;
}
static unsigned MS f_MsgWaitForMultipleObjects(unsigned count,const HANDLE*handles,int all,unsigned timeout,unsigned mask){
 return f_MsgWaitForMultipleObjectsEx(count,handles,timeout,mask,all!=0);
}
