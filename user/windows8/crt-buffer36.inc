/* The three addresses returned to the CRT refer to the actual live state.
 * Input count is unread bytes. Output count is space left in the buffer. */
static int crt_sync_buffer36(crt_stream1413 *s){
 crt_file8 *f=s->record;
 if(!s->direction)return 1;
 if(s->direction==1&&f->count){
  if(!f_SetFilePointerEx(s->handle,-(int64_t)f->count,0,1)){
   *f__errno()=crt_file_error1413(f_GetLastError());f->flags|=CRT_ERROR8;return 0;
  }
 }
 if(s->direction==2){
  if(f->ptr<f->base||f->ptr-f->base>f->bufsiz){*f__errno()=22;return 0;}
  unsigned used=(unsigned)(f->ptr-f->base),done=0;
  while(done<used){
   unsigned n=used-done,written=0;
   if(n>4096)n=4096;
   void *src=(void *)(uintptr_t)(f->base+done);
   if(s->append){
    int64_t result=file_api143(s->handle,W8_FILE_APPEND1413,(uintptr_t)src,n);
    if(result>=0)written=(unsigned)result;
   }else if(!f_WriteFile(s->handle,src,n,&written,0))written=0;
   if(!written||written>n){
    unsigned error=f_GetLastError();
    if(done)memmove((void *)(uintptr_t)f->base,src,used-done);
    f->ptr=f->base+used-done;f->count=f->bufsiz-(used-done);
    f->flags|=CRT_ERROR8;*f__errno()=error?crt_file_error1413(error):5;return 0;
   }
   done+=written;
  }
 }
 f->ptr=f->base;f->count=0;s->direction=0;
 return 1;
}
static int MS crt_buffer_slots36(crt_file8 *file,char ***base,char ***current,int **count){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s){*f__errno()=22;return 22;}
 lock_enter142(&s->lock);
 if(!s->handle){lock_leave142(&s->lock);*f__errno()=9;return 9;}
 if(base)*base=(char **)(void *)&file->base;
 if(current)*current=(char **)(void *)&file->ptr;
 if(count)*count=(int *)(void *)&file->count;
 lock_leave142(&s->lock);return 0;
}
static int MS crt_setvbuf36(crt_file8 *file,char *buffer,int mode,size_t size){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s||(mode!=4&&((mode!=0&&mode!=64)||size<2||size>INT32_MAX))){
  *f__errno()=22;return -1;
 }
 lock_enter142(&s->lock);
 int error=0;
 if(!s->handle)error=9;
 else if(!crt_sync_buffer36(s))error=*f__errno();
 else{
  unsigned bytes=mode==4?0:(unsigned)size&~1u;
  void *next=bytes?(buffer?(void *)buffer:alloc8(bytes)):0;
  if(bytes&&!next)error=12;
  else{
   if(s->owned&&s->owned!=next)free8(s->owned);
   s->configured=1;s->owned=buffer?0:next;
   file->ptr=file->base=(uintptr_t)next;file->bufsiz=bytes;file->count=0;
  }
 }
 lock_leave142(&s->lock);
 if(error)*f__errno()=error;
 return error?-1:0;
}
static int crt_queue36(crt_stream1413 *s,const uint8_t *input,unsigned bytes){
 crt_file8 *f=s->record;
 if(s->direction==1&&!crt_sync_buffer36(s))return 0;
 while(bytes){
  if(s->direction==2&&!f->count&&!crt_sync_buffer36(s))return 0;
  if(!s->direction){s->direction=2;f->count=f->bufsiz;}
  if(f->count>f->bufsiz||f->ptr-f->base!=f->bufsiz-f->count){*f__errno()=22;return 0;}
  unsigned n=f->count<bytes?f->count:bytes;
  memcpy((void *)(uintptr_t)f->ptr,input,n);
  input+=n;bytes-=n;f->ptr+=n;f->count-=n;
 }
 return 1;
}
static int crt_buffered_byte36(crt_stream1413 *s){
 crt_file8 *f=s->record;
 if(s->direction==2&&!crt_sync_buffer36(s))return -1;
 if(!f->count){
  unsigned got=0,n=f->bufsiz>65536?65536:f->bufsiz;
  if(!f_ReadFile(s->handle,(void *)(uintptr_t)f->base,n,&got,0)){
   *f__errno()=crt_file_error1413(f_GetLastError());f->flags|=CRT_ERROR8;return -1;
  }
  s->direction=1;f->ptr=f->base;f->count=got;
  if(!got)return -1;
 }
 if(f->ptr-f->base>=f->bufsiz){*f__errno()=22;f->flags|=CRT_ERROR8;return -1;}
 --f->count;return *(uint8_t *)(uintptr_t)f->ptr++;
}
static int MS crt_rand_s36(unsigned *value){
 if(!value){*f__errno()=22;return 22;}
 unsigned word;
 if(!hardware_random8(&word,sizeof(word))){*value=0;*f__errno()=5;return 5;}
 *value=word;return 0;
}
