/* Low-level CRT file descriptors and FILE share one native handle. */
static crt_file8 *crt_byfd36(int fd){
 if(fd<0||fd>=CRT_STREAMS1413+3){*f__errno()=9;return 0;}
 return fd<3?iob8+fd:&crt_streams1413[fd-3].file;
}
static int MS crt_closefd36(int fd){
 crt_file8 *f=crt_byfd36(fd);
 return f?f_fclose(f):-1;
}
static int MS crt_wopenfd36(const WCHAR *path,unsigned flags,...){
 unsigned kind=flags&3,translation=flags&(CRT_BINARY1413|CRT_TEXT1413);
 if(!path||!*path||kind==3||(flags&~0xc78bu)||translation==0xc000||
    ((flags&0x200)&&!kind)||((flags&0x400)&&!(flags&0x100))){
  *f__errno()=22;return -1;
 }
 unsigned attr=0x80;
 if(flags&0x100){
  __builtin_ms_va_list args;
  __builtin_ms_va_start(args,flags);
  int pmode=__builtin_va_arg(args,int);
  __builtin_ms_va_end(args);
  if(pmode&~0x180){*f__errno()=22;return -1;}
  if(pmode==0x100)attr=1;
 }
 if(!translation)translation=__atomic_load_n(&fmode8,__ATOMIC_ACQUIRE)==CRT_BINARY1413?CRT_BINARY1413:CRT_TEXT1413;
 unsigned access=kind==2?0xc0000000u:kind?0x40000000u:0x80000000u;
 unsigned creation=(flags&0x100)?((flags&0x400)?1:(flags&0x200)?2:4):((flags&0x200)?5:3);
 crt_file8 *f=crt_attach36(0,path,access,3,creation,attr,translation,
                          kind?((flags&8)?'a':'w'):'r',kind==2,-1,-1);
 return f?f->file:-1;
}
static crt_file8 *MS crt_fdopenfd36(int fd,const char *mode){
 crt_file8 *f=crt_byfd36(fd);
 if(!f)return 0;
 if(!mode||(*mode!='r'&&*mode!='w'&&*mode!='a')){*f__errno()=22;return 0;}
 unsigned operation=*mode++,update=0,translation=0;
 for(;*mode;++mode){
  if(*mode=='+'&&!update)update=1;
  else if((*mode=='b'||*mode=='t')&&!translation)translation=*mode=='b'?CRT_BINARY1413:CRT_TEXT1413;
  else{*f__errno()=22;return 0;}
 }
 crt_stream1413 *s=crt_stream_lookup1413(f);
 unsigned needed=update?3:operation=='r'?1:2;
 lock_enter142(&s->lock);
 if(!s->handle||(s->modes&needed)!=needed){*f__errno()=9;f=0;}
 else if(s->direction||s->pushed||s->pending>=0){*f__errno()=22;f=0;}
 else{
  if(translation)s->modes=(s->modes&3)|translation;
  if(operation=='a')s->append=1;
  f->flags=update?0x80:needed;
 }
 lock_leave142(&s->lock);
 return f;
}
static int MS crt_feoffd36(crt_file8 *f){
 crt_stream1413 *s=crt_stream_lookup1413(f);
 if(!s){*f__errno()=22;return 0;}
 lock_enter142(&s->lock);
 int eof=s->handle&&(f->flags&CRT_EOF8);
 if(!s->handle)*f__errno()=9;
 lock_leave142(&s->lock);
 return eof;
}
static int MS crt_ftellfd36(crt_file8 *f){
 crt_stream1413 *s=crt_stream_lookup1413(f);
 if(!s){*f__errno()=22;return -1;}
 lock_enter142(&s->lock);
 int64_t pos;
 int result=-1;
 if(!s->handle)*f__errno()=9;
 else if(!f_SetFilePointerEx(s->handle,0,&pos,1))*f__errno()=crt_file_error1413(f_GetLastError());
 else{
  if(s->direction==1){
   /* On the final text block the CRT reconstructs a seek cookie from
    * logical unread characters, allowing two physical bytes for each LF.
    * CRLF pairs still in our raw buffer already occupy both bytes. */
   uint64_t size;
   if((s->modes&CRT_TEXT1413)&&f_GetFileSizeEx(s->handle,&size)&&size==(uint64_t)pos){
    const uint8_t *p=(const uint8_t *)(uintptr_t)f->ptr;
    for(unsigned i=0;i<f->count;i++)if(p[i]=='\n'&&(!i||p[i-1]!='\r'))--pos;
    for(unsigned i=0;i<s->pushed;i++)if(s->push[i]=='\n')--pos;
   }
   pos-=f->count;
  }
  pos-=s->pushed+(s->pending>=0);
  uint64_t buffered=s->direction==2?f->ptr-f->base:0;
  if(pos<0||pos>INT32_MAX||buffered>(uint64_t)(INT32_MAX-pos))*f__errno()=34;
  else result=(int)pos+(int)buffered;
 }
 lock_leave142(&s->lock);
 return result;
}
static int crt_checkaccess36(unsigned attr,int mode){
 if(attr==UINT32_MAX){*f__errno()=crt_file_error1413(f_GetLastError());return -1;}
 if((mode&2)&&(attr&0x11)==1){*f__errno()=13;return -1;}
 return 0;
}
static int MS crt_accessfd36(const char *name,int mode){
 if(!name||(mode&~6)){*f__errno()=22;return -1;}
 return crt_checkaccess36(f_GetFileAttributesA(name),mode);
}
static int MS crt_waccessfd36(const WCHAR *name,int mode){
 if(!name||(mode&~6)){*f__errno()=22;return -1;}
 return crt_checkaccess36(f_GetFileAttributesW(name),mode);
}
