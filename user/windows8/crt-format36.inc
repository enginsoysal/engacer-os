/* UCRT options 1 and 2 control truncation, option 4 selects legacy
 * wide string conversions. Explicit locale objects are not supported. */
static int MS crt_vswprintf36(uint64_t options,WCHAR *out,size_t cap,const WCHAR *fmt,
                               void *locale,const uint64_t *args){
 if(!fmt||locale||(options&~UINT64_C(7))||(!out&&cap)){*f__errno()=22;return -1;}
 int n=crt_wide_render36(out,cap,fmt,args,(options&4)!=0,0);
 if(n<0||!out||(size_t)n<cap)return n;
 if(options&1)return (size_t)n==cap?n:-1;
 if(cap)out[cap-1]=0;
 return options&2?n:(cap?-2:-1);
}
static int MS crt_vsnwprintf_s36(uint64_t options,WCHAR *out,size_t cap,size_t limit,
                                 const WCHAR *fmt,void *locale,const uint64_t *args){
 if(fmt&&!cap&&!out&&!limit)return 0;
 if(!out||!cap||!fmt||locale||(options&~UINT64_C(7))){
  if(out&&cap)*out=0;
  *f__errno()=22;return -1;
 }
 size_t room=limit<cap?limit+1:cap;
 int n=crt_vswprintf36(options,out,room,fmt,locale,args);
 /* A count smaller than the buffer constrains the formatter only.
  * Otherwise the secure wrapper also terminates the full buffer. */
 if(limit>=cap)out[cap-1]=0;
 if(n>=0)return n;
 if(n==-2){
  if(limit>=cap&&limit!=SIZE_MAX){*out=0;*f__errno()=34;}
 }else *out=0;
 return -1;
}
static int MS crt_vfprintf36(uint64_t options,crt_file8 *stream,const char *fmt,
                              void *locale,__builtin_ms_va_list args){
 if(!stream||!fmt||locale||(options&~UINT64_C(7))){*f__errno()=22;return -1;}
 crt_output36 probe={0,0,0};
 int error=crt_render36(&probe,fmt,args);
 if(error){*f__errno()=error;return -1;}
 if(!probe.used)return 0;
 char local[256];
 char *text=probe.used<=sizeof(local)?local:alloc8(probe.used);
 if(!text){*f__errno()=12;return -1;}
 crt_output36 dest={text,probe.used,0};
 error=crt_render36(&dest,fmt,args);
 int written=-1;
 if(error||dest.used!=probe.used)*f__errno()=error?error:22;
 else if(!crt_write8(stream,text,(unsigned)dest.used))written=(int)dest.used;
 if(text!=local)free8(text);
 return written;
}

static int MS crt_vsnprintf_s36(uint64_t options,char *out,size_t cap,size_t limit,
                                const char *fmt,void *locale,__builtin_ms_va_list args){
 if(fmt&&!cap&&!out&&!limit)return 0;
 if(!out||!cap||!fmt||locale||(options&~UINT64_C(7))){
  if(out&&cap)*out=0;
  *f__errno()=22;return -1;
 }
 size_t room=limit<cap?limit+1:cap;
 int n=crt_printf36(options,out,room,fmt,locale,args,0);
 if(limit>=cap)out[cap-1]=0;
 if(n>=0)return n;
 if(n==-2){
  if(limit>=cap&&limit!=SIZE_MAX){*out=0;*f__errno()=34;}
 }else *out=0;
 return -1;
}
static int MS crt_vfwprintf_s36(uint64_t options,crt_file8 *file,const WCHAR *fmt,
                                void *locale,const uint64_t *args){
 crt_stream1413 *stream=crt_stream_lookup1413(file);
 if(!stream||!fmt||locale||(options&~UINT64_C(7))){*f__errno()=22;return -1;}
 int n=crt_wide_render36(0,0,fmt,args,(options&4)!=0,0);
 if(n<=0)return n;
 WCHAR local[256];
 WCHAR *text=n<=256?local:alloc8((size_t)n*sizeof(WCHAR));
 if(!text){*f__errno()=12;return -1;}
 int result=-1;
 lock_enter142(&stream->lock);
 if(crt_wide_render36(text,(size_t)n,fmt,args,(options&4)!=0,
                      !(stream->modes&CRT_BINARY1413))!=n){
  lock_leave142(&stream->lock);
  *f__errno()=22;goto done;
 }
 if(stream->modes&CRT_BINARY1413){
  if(!crt_write8(file,text,(unsigned)n*2))result=n;
 }else{
  /* In the C locale each representable wide character consumes one
   * byte. The descriptor layer handles text-mode newline translation. */
  unsigned char *bytes=(unsigned char*)text;
  int i=0;
  while(i<n&&text[i]<=255){bytes[i]=(unsigned char)text[i];++i;}
  if(i&&crt_write8(file,bytes,(unsigned)i))result=-1;
  else if(i!=n)*f__errno()=42;
  else result=n;
 }
 lock_leave142(&stream->lock);
done:
 if(text!=local)free8(text);
 return result;
}

static int MS crt_vswprintf_s36(uint64_t options,WCHAR *out,size_t cap,const WCHAR *fmt,
                               void *locale,const uint64_t *args){
 if(!out||!cap||!fmt||locale||(options&~UINT64_C(7))){
  if(out&&cap)*out=0;
  *f__errno()=22;return -1;
 }
 /* Preserve legacy exact-fit and standard required-length semantics.
  * Only the default mode reports truncation as a range violation. */
 int n=crt_vswprintf36(options,out,cap,fmt,locale,args);
 if(n>=0)return n;
 *out=0;
 if(n==-2)*f__errno()=34;
 return -1;
}
