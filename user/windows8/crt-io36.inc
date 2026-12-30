/* C stream state is shared with the existing byte and line APIs. */
static crt_file8 *MS crt_iob36(unsigned index){return index<3?iob8+index:0;}
static int crt_position36(crt_file8 *file,int64_t delta,unsigned origin,int64_t *result){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s||origin>2){*f__errno()=22;return -1;}
 lock_enter142(&s->lock);
 unsigned pending=(s->pending>=0)+s->pushed;
 int error=0;
 int64_t actual=0;
 if(!s->handle)error=9;
 else if(!crt_sync_buffer36(s))error=*f__errno();
 else if(origin==1&&delta<INT64_MIN+pending)error=22;
 else if(!f_SetFilePointerEx(s->handle,result?0:delta-(origin==1?pending:0),&actual,origin))
  error=crt_file_error1413(f_GetLastError());
 else if(result){
  if(actual<pending)error=22;
  else *result=actual-pending;
 }else{
  s->pending=-1;s->pushed=0;
  file->flags&=~CRT_EOF8;
 }
 lock_leave142(&s->lock);
 if(error)*f__errno()=error;
 return error?-1:0;
}
static int MS crt_seek64_36(crt_file8 *file,int64_t offset,int origin){
 return crt_position36(file,offset,(unsigned)origin,0);
}
static int MS crt_seek36(crt_file8 *file,int32_t offset,int origin){
 return crt_seek64_36(file,offset,origin);
}
static int MS crt_getpos36(crt_file8 *file,int64_t *pos){
 if(!pos){*f__errno()=22;return -1;}
 return crt_position36(file,0,1,pos);
}
static int MS crt_setpos36(crt_file8 *file,const int64_t *pos){
 if(!pos){*f__errno()=22;return -1;}
 return crt_position36(file,*pos,0,0);
}
static int MS crt_ungetc36(int ch,crt_file8 *file){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s||ch==-1)return -1;
 lock_enter142(&s->lock);
 int value=-1;
 if(s->handle&&(s->modes&1)&&!s->pushed){
  s->push[0]=(uint8_t)ch;s->pushed=1;file->flags&=~CRT_EOF8;value=s->push[0];
 }
 lock_leave142(&s->lock);return value;
}
static size_t MS crt_read36(void *out,size_t width,size_t count,crt_file8 *file){
 if(!width||!count)return 0;
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!out||!s||count>SIZE_MAX/width){*f__errno()=22;return 0;}
 lock_enter142(&s->lock);
 size_t done=0,total=width*count;uint8_t *dst=out;
 while(done<total){
  if(file->bufsiz||!(s->modes&CRT_BINARY1413)||s->pushed||s->pending>=0||!s->handle||!(s->modes&1)){
   int c=crt_stream_get1413(s);if(c<0)break;
   dst[done++]=(uint8_t)c;continue;
  }
  if(file->flags&CRT_EOF8)break;
  unsigned amount=total-done>65536?65536:(unsigned)(total-done),got=0;
  if(!f_ReadFile(s->handle,dst+done,amount,&got,0)){
   file->flags|=CRT_ERROR8;*f__errno()=crt_file_error1413(f_GetLastError());break;
  }
  if(!got){file->flags|=CRT_EOF8;break;}
  done+=got;
 }
 lock_leave142(&s->lock);
 return done/width;
}
static size_t MS crt_write36(const void *src,size_t width,size_t count,crt_file8 *file){
 if(!width||!count)return 0;
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!src||!s||count>SIZE_MAX/width){*f__errno()=22;return 0;}
 lock_enter142(&s->lock);
 size_t done=0,total=width*count;
 while(done<total){
  unsigned amount=total-done>4096?4096:(unsigned)(total-done);
  if((s->modes&CRT_TEXT1413)&&amount>255)amount=255;
  if(crt_stream_write1413(file,(const uint8_t *)src+done,amount))break;
  done+=amount;
 }
 lock_leave142(&s->lock);
 return done/width;
}
static unsigned short MS crt_getwc36(crt_file8 *file){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s){*f__errno()=22;return 0xffff;}
 lock_enter142(&s->lock);
 int lo=crt_stream_get1413(s),hi=lo>=0&&(s->modes&CRT_BINARY1413)?crt_stream_get1413(s):0;
 lock_leave142(&s->lock);
 return lo<0||hi<0?0xffff:(unsigned short)(lo|(hi<<8));
}
static unsigned short MS crt_putwc36(unsigned short ch,crt_file8 *file){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s){*f__errno()=22;return 0xffff;}
 lock_enter142(&s->lock);
 int ok;
 if(!(s->modes&CRT_BINARY1413)&&ch>255){*f__errno()=42;file->flags|=CRT_ERROR8;ok=0;}
 else ok=!crt_stream_write1413(file,&ch,s->modes&CRT_BINARY1413?2:1);
 lock_leave142(&s->lock);return ok?ch:0xffff;
}
static unsigned short MS crt_ungetwc36(unsigned short ch,crt_file8 *file){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s||ch==0xffff)return 0xffff;
 lock_enter142(&s->lock);
 unsigned short value=0xffff;
 if(s->handle&&(s->modes&1)&&!s->pushed&&((s->modes&CRT_BINARY1413)||ch<=255)){
  if(s->modes&CRT_BINARY1413)s->push[s->pushed++]=(uint8_t)(ch>>8);
  s->push[s->pushed++]=(uint8_t)ch;
  file->flags&=~CRT_EOF8;value=ch;
 }
 lock_leave142(&s->lock);return value;
}
