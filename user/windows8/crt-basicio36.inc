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
