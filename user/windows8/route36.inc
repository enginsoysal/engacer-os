/* Search the calling runtime's own direct children. No foreign HWND or
 * message-only namespace is exposed across installation boundaries. */
static unsigned matches36(const uint16_t *value,const uint16_t *term){
 if(!term)return 1;
 for(unsigned i=0;;i++){
  unsigned a=value[i],b=term[i];
  if(a>='A'&&a<='Z')a+=32;
  if(b>='A'&&b<='Z')b+=32;
  if(a!=b)return 0;
  if(!a)return 1;
 }
}
static unsigned filter36(const wui_description144 *d,unsigned atom,
                         const uint16_t *name,const uint16_t *title){
 if(name&&(uintptr_t)name<=65535){
  if(atom!=(uintptr_t)name)return 0;
 }else if(!matches36(d->class_name,name))return 0;
 return matches36(d->title,title);
}
static unsigned timeout_flags36(unsigned flags){
 /* SMTO_NORMAL, BLOCK, ABORTIFHUNG, NOTIMEOUTIFNOTHUNG, ERRORONEXIT */
 return !(flags&~0x2bu);
}
#if defined(__i386__)
static unsigned WINAPI find_ex36(unsigned parent,unsigned after,const u16 *name,const u16 *title){
 if(parent==(unsigned)-3)return fail(50);
 if(title&&(u32)title<=65535)return fail(87);
 window36 *previous=lookup(after);
 if((parent&&!lookup(parent))||(after&&(!previous||previous->parent!=parent)))return fail(1400);
 unsigned result=0;
 for(unsigned i=0;i<WUI_WINDOWS144;i++){
  window36 *w=windows+i;
  if(!w->id||w->parent!=parent)continue;
  if(after&&(parent?w->id<=after:w->id>=after))continue;
  if(result&&(parent?w->id>=result:w->id<=result))continue;
  wui_view144 view;
  if(!read_window(w->id,&view))return 0;
  if(filter36(&view.description,w->cls?w->cls->atom:0,name,title))result=w->id;
 }
 return result;
}
static int WINAPI timeout36(unsigned id,unsigned msg,u32 wp,u32 lp,unsigned flags,unsigned timeout,u32 *out){
 (void)timeout;
 if(!timeout_flags36(flags))return fail(87);
 if(id==65535)return fail(50);
 window36 *w=lookup(id);if(!w)return fail(1400);
 if(w->thread!=bridge.tid())return fail(50);
 u32 value=message(id,msg,wp,lp);
 if((flags&32)&&!lookup(id))return fail(1400);
 if(out)*out=value;
 return 1;
}
#else
static HANDLE MS f_FindWindowExW(HANDLE parent,HANDLE after,const WCHAR *name,const WCHAR *title){
 if(parent==(HANDLE)-3){last8(50);return 0;}
 if(title&&(uintptr_t)title<=65535){last8(87);return 0;}
 lock_enter142(&ui_lock144);
 ui_window_runtime144 *previous=ui_window_lookup144(after);
 if((parent&&!ui_window_lookup144(parent))||(after&&(!previous||previous->description.parent!=parent))){
  lock_leave142(&ui_lock144);last8(1400);return 0;
 }
 /* The runtime list is newest first. Child windows start at the bottom,
  * so select the oldest matching child before the continuation marker. */
 HANDLE result=0;
 for(ui_window_runtime144 *w=ui_runtime_windows144;w;w=w->next){
  if(w->description.parent!=parent)continue;
  if(w==previous){if(parent)break;previous=0;continue;}
  if(!parent&&previous)continue;
  if(filter36(&w->description,w->class_->atom,name,title)){
   result=w->handle;
   if(!parent)break;
  }
 }
 lock_leave142(&ui_lock144);
 return result;
}
static int64_t MS f_SendMessageTimeoutW(HANDLE h,unsigned msg,uint64_t wp,int64_t lp,unsigned flags,unsigned timeout,uint64_t *out){
 (void)timeout;
 if(!timeout_flags36(flags)){last8(87);return 0;}
 if(h==65535){last8(50);return 0;}
 lock_enter142(&ui_lock144);
 ui_window_runtime144 *w=ui_window_lookup144(h);
 unsigned thread=w?w->thread:0;
 lock_leave142(&ui_lock144);
 if(!thread){last8(1400);return 0;}
 if(thread!=tid142()){last8(50);return 0;}
 if(out&&sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(998);return 0;}
 int64_t value=f_SendMessageW(h,msg,wp,lp);
 if(flags&32){
  lock_enter142(&ui_lock144);unsigned live=ui_window_lookup144(h)!=0;lock_leave142(&ui_lock144);
  if(!live){last8(1400);return 0;}
 }
 if(out)*out=(uint64_t)value;
 return 1;
}
#endif
