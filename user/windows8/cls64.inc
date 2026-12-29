/* A cursor is a shared class attribute. UpdateWindow does not assign
 * a per-window copy. The next WM_SETCURSOR consults this definition. */
static uint64_t MS f_GetClassLongPtrW(HANDLE h,int index){
 lock_enter142(&ui_lock144);
 ui_window_runtime144 *w=ui_window_lookup144(h);uint64_t value=0;
 if(!w)last8(1400);
 else{
  ui_class_definition144 *d=&w->class_->definition;
  switch(index){
  case -12:value=d->cursor;break;
  case -26:value=d->style;break;
  case -16:value=d->instance;break;
  case -24:value=(uintptr_t)d->proc;break;
  case -32:value=w->class_->atom;break;
  default:last8(50);break;
  }
 }
 lock_leave142(&ui_lock144);return value;
}
static uint64_t MS f_SetClassLongPtrW(HANDLE h,int index,uint64_t value){
 lock_enter142(&ui_lock144);
 ui_window_runtime144 *w=ui_window_lookup144(h);uint64_t old=0;
 if(!w)last8(1400);
 else if(index!=-12)last8(50);
 else if(value&&((value&~UINT64_C(0xffff))!=0x43000000u||!wui_stock_cursor36(value&65535)))last8(6);
 else{old=w->class_->definition.cursor;w->class_->definition.cursor=value;}
 lock_leave142(&ui_lock144);return old;
}
static unsigned MS f_GetClassLongW(HANDLE h,int index){return (unsigned)f_GetClassLongPtrW(h,index);}
static unsigned MS f_SetClassLongW(HANDLE h,int index,unsigned value){return (unsigned)f_SetClassLongPtrW(h,index,value);}
