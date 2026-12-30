/* FILE state and descriptors refer to the same objects as fread and fwrite. */
static int MS f__isatty(int fd){
 if(fd<0||fd>=3+CRT_STREAMS1413){*f__errno()=9;return 0;}
 crt_stream1413 *s=fd<3?crt_standard1413+fd:crt_streams1413+(fd-3);
 lock_enter142(&s->lock);
 unsigned type=s->handle?f_GetFileType(s->handle):0;
 lock_leave142(&s->lock);

 return type==2?0x40:0;
}
static int MS crt_ferror36(crt_file8 *file){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s){*f__errno()=22;return 0;}
 lock_enter142(&s->lock);
 int error=(file->flags&CRT_ERROR8)!=0;
 lock_leave142(&s->lock);
 return error;
}
static void MS crt_rewind36(crt_file8 *file){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s){*f__errno()=22;return;}
 if(!crt_seek36(file,0,0)){
  lock_enter142(&s->lock);
  file->flags&=~(CRT_EOF8|CRT_ERROR8);
  lock_leave142(&s->lock);
 }
}
static int MS crt_putchar36(int ch){return f_fputc(ch,iob8+1);}
static int MS crt_puts36(const char *text){
 if(!text){*f__errno()=22;return -1;}
 return f_fputs(text,iob8+1)<0||crt_putchar36('\n')<0?-1:0;
}
/* Probe a name only. The caller must still create it exclusively. */
static int crt_temp_name36(char *a,WCHAR *w,size_t cap){
 int error=22;
 if((a||w)&&cap){
  size_t n=0;
  while(n<cap&&(a?a[n]:w[n]))++n;
  if(n<cap&&n>=6){
   size_t start=n-6,i=start;
   while(i<n&&(a?a[i]:w[i])=='X')++i;
   if(i==n){
    unsigned id=f_GetCurrentThreadId();
    for(i=n-1;i>start;--i){
     unsigned digit='0'+id%10;id/=10;
     if(a)a[i]=(char)digit;else w[i]=(WCHAR)digit;
    }
    error=17;
    for(unsigned ch='a';ch<='z';++ch){
     if(a)a[start]=(char)ch;else w[start]=(WCHAR)ch;
     if((a?f_GetFileAttributesA(a):f_GetFileAttributesW(w))!=UINT32_MAX)continue;
     unsigned e=f_GetLastError();
     if(e==2||e==3)return 0;
     error=crt_file_error1413(e);break;
    }
   }
  }
  if(a)*a=0;else *w=0;
 }
 *f__errno()=error;return error;
}
static int MS crt_temp36(char *a,size_t cap){return crt_temp_name36(a,0,cap);}
static int MS crt_wtemp36(WCHAR *w,size_t cap){return crt_temp_name36(0,w,cap);}

static void MS crt_setbuf36(crt_file8 *file,char *buffer){
 crt_setvbuf36(file,buffer,buffer?0:4,buffer?512:0);
}
static int crt_adopt36(unsigned i,HANDLE handle,unsigned modes,unsigned append,unsigned commit){
 int fd=(int)i+3;
 crt_stream1413 *s=crt_streams1413+i;
 lock_enter142(&s->lock);
 s->record=&s->file;
 s->file=(crt_file8){.flags=0x80,.file=fd};
 s->modes=modes;
 s->append=append;s->commit=commit;
 s->pending=-1;s->pushed=0;s->direction=0;s->configured=0;
 s->handle=handle;
 lock_leave142(&s->lock);
 return fd;
}
/* Transfer ownership on success. Underlying access stays with the kernel
 * object, including for handles opened with read-only or write-only access. */
static int MS crt_takehandle36(HANDLE handle,unsigned flags){
 if(!handle||handle==UINT64_MAX||!f_GetFileType(handle)){
  *f__errno()=9;return -1;
 }
 if((flags&~0xc08bu)||(flags&3)==3||(flags&0xc000)==0xc000){
  *f__errno()=22;return -1;
 }
 lock_enter142(&crt_stream_table1413);
 unsigned i=0;
 while(i<CRT_STREAMS1413&&crt_streams1413[i].handle)++i;
 if(i==CRT_STREAMS1413){
  lock_leave142(&crt_stream_table1413);*f__errno()=24;return -1;
 }
 if((flags&0x80)&&!f_SetHandleInformation(handle,1,0)){
  int error=crt_file_error1413(f_GetLastError());
  lock_leave142(&crt_stream_table1413);*f__errno()=error;return -1;
 }
 int fd=crt_adopt36(i,handle,3|((flags&CRT_TEXT1413)?CRT_TEXT1413:CRT_BINARY1413),
                     (flags&8)!=0,commode8!=0);
 lock_leave142(&crt_stream_table1413);
 return fd;
}
static int MS crt_dup36(int fd){
 if(fd<0||fd>=3+CRT_STREAMS1413){*f__errno()=9;return -1;}
 crt_stream1413 *src=fd<3?crt_standard1413+fd:crt_streams1413+(fd-3);
 lock_enter142(&crt_stream_table1413);
 lock_enter142(&src->lock);
 unsigned i=0;
 while(i<CRT_STREAMS1413&&crt_streams1413[i].handle)++i;
 int error=0,result=-1;
 HANDLE copy=0;
 if(!src->handle)error=9;
 else if(i==CRT_STREAMS1413)error=24;
 else if(!f_DuplicateHandle(UINT64_MAX,src->handle,UINT64_MAX,&copy,0,0,2))
  error=crt_file_error1413(f_GetLastError());
 else result=crt_adopt36(i,copy,src->modes,src->append,src->commit);
 lock_leave142(&src->lock);
 lock_leave142(&crt_stream_table1413);
 if(error)*f__errno()=error;
 return result;
}
