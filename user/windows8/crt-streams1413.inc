/* CRT streams use process-owned Win32 handles and unbuffered native I/O. */
enum { CRT_STREAMS1413=29, CRT_TEXT1413=0x4000, CRT_BINARY1413=0x8000 };
typedef struct {
 crt_file8 file;
 crt_file8 *record;
 lock142 lock;
 HANDLE handle;
 unsigned modes,append,commit;
 int pending;
 unsigned pushed,direction,configured;
 void *owned;
 uint8_t push[2];
} crt_stream1413;
static crt_stream1413 crt_streams1413[CRT_STREAMS1413],crt_standard1413[3];
static lock142 crt_stream_table1413;

static int crt_file_error1413(unsigned error){
 if(error==2||error==3)return 2;
 if(error==4)return 24;
 if(error==5||error==32)return 13;
 if(error==6)return 9;
 if(error==8)return 12;
 if(error==80||error==183)return 17;
 if(error==87)return 22;
 if(error==112)return 28;
 return 5;
}

static void crt_initialize_standard1413(void){
 for(unsigned i=0;i<CRT_STREAMS1413;++i)crt_streams1413[i].record=&crt_streams1413[i].file;
 for(unsigned i=0;i<3;++i){
  crt_standard1413[i].record=iob8+i;
  crt_standard1413[i].handle=crt_std_handles8[i];
  crt_standard1413[i].modes=CRT_TEXT1413|(i?2u:1u);
  crt_standard1413[i].pending=-1;
 }
}

static crt_stream1413 *crt_stream_lookup1413(crt_file8 *file){
 for(unsigned i=0;i<3;++i)if(file==iob8+i)return crt_standard1413+i;
 for(unsigned i=0;i<CRT_STREAMS1413;++i)if(file==&crt_streams1413[i].file)return &crt_streams1413[i];
 return 0;
}

#include "crt-buffer36.inc"

static crt_file8 *crt_attach36(const char *path,const WCHAR *wide,unsigned access,unsigned share,unsigned creation,
 unsigned attributes,unsigned translation,unsigned operation,unsigned update,int commit,int fd){
 lock_enter142(&crt_stream_table1413);
 if(fd<0){
  unsigned i=0;
  while(i<CRT_STREAMS1413&&crt_streams1413[i].handle)++i;
  if(i==CRT_STREAMS1413){lock_leave142(&crt_stream_table1413);*f__errno()=24;return 0;}
  fd=(int)i+3;
 }
 crt_stream1413 *stream=fd<3?crt_standard1413+fd:crt_streams1413+(fd-3);
 lock_enter142(&stream->lock);
 HANDLE handle=wide?f_CreateFileW(wide,access,share,0,creation,attributes,0):
                    f_CreateFileA(path,access,share,0,creation,attributes,0);
 if(handle==UINT64_MAX){
  int error=crt_file_error1413(f_GetLastError());
  lock_leave142(&stream->lock);
  lock_leave142(&crt_stream_table1413);
  *f__errno()=error;
  return 0;
 }
 stream->record=fd<3?iob8+fd:&stream->file;
 *stream->record=(crt_file8){.flags=update?0x80u:operation=='r'?1u:2u,.file=fd};
 if(fd<3){
  crt_std_handles8[fd]=handle;
  __atomic_store_n(std_handles147+fd,handle,__ATOMIC_RELEASE);
 }
 stream->modes=translation|((access>>31)&1u)|((access>>29)&2u);
 stream->append=operation=='a';
 stream->commit=commit<0?commode8!=0:(unsigned)commit;
 stream->pending=-1;stream->pushed=0;stream->configured=0;
 stream->handle=handle;
 lock_leave142(&stream->lock);
 lock_leave142(&crt_stream_table1413);
 return stream->record;
}
static crt_file8 *crt_open_at36(const char *path,const WCHAR *wide,const char *mode,int sharing,int fd){
 unsigned share;
 switch(sharing){
  case 0x10:share=0;break;
  case 0x20:share=1;break;
  case 0x30:share=2;break;
  case 0x40:share=3;break;
  default:*f__errno()=22;return 0;
 }
 if((wide?!*wide:(!path||!*path))||!mode||(*mode!='r'&&*mode!='w'&&*mode!='a')){*f__errno()=22;return 0;}
 unsigned operation=(uint8_t)*mode++,translation=0,update=0,exclusive=0;
 int commit=-1;
 for(;*mode;++mode){
  if((*mode=='b'||*mode=='t')&&!translation)translation=*mode=='b'?CRT_BINARY1413:CRT_TEXT1413;
  else if(*mode=='+'&&!update)update=1;
  else if((*mode=='c'||*mode=='n')&&commit<0)commit=*mode=='c';
  else if(*mode=='x'&&operation=='w'&&!exclusive)exclusive=1;
  else{*f__errno()=22;return 0;}
 }
 if(!translation)translation=__atomic_load_n(&fmode8,__ATOMIC_ACQUIRE)==CRT_BINARY1413?CRT_BINARY1413:CRT_TEXT1413;
 unsigned access=((operation=='r'||update)?0x80000000u:0)|((operation!='r'||update)?0x40000000u:0);
 unsigned creation=operation=='r'?3:operation=='a'?4:exclusive?1:2;
 return crt_attach36(path,wide,access,share,creation,0x80,translation,operation,update,commit,fd);
}
static crt_file8 *crt_open36(const char *path,const WCHAR *wide,const char *mode,int sharing){
 return crt_open_at36(path,wide,mode,sharing,-1);
}

static crt_file8 *MS f_fopen(const char *path,const char *mode){
 return crt_open36(path,0,mode,0x40);
}
static crt_file8 *MS crt_fsopen36(const char *path,const char *mode,int sharing){
 return crt_open36(path,0,mode,sharing);
}
static crt_file8 *MS crt_wfsopen36(const WCHAR *path,const WCHAR *mode,int sharing){
 if(!mode||!path){*f__errno()=22;return 0;}
 char ascii[8];unsigned i=0;
 while(mode[i]){
  if(i>=sizeof(ascii)-1||mode[i]>127){*f__errno()=22;return 0;}
  ascii[i]=(char)mode[i];++i;
 }
 ascii[i]=0;return crt_open36(0,path,ascii,sharing);
}

static int MS f_fclose(crt_file8 *file){
 crt_stream1413 *stream=crt_stream_lookup1413(file);
 if(!stream){*f__errno()=22;return -1;}
 int standard=-1;
 for(unsigned i=0;i<3;++i)if(stream==crt_standard1413+i)standard=(int)i;
 lock_enter142(&crt_stream_table1413);
 lock_enter142(&stream->lock);
 if(!stream->handle){
  lock_leave142(&stream->lock);lock_leave142(&crt_stream_table1413);
  *f__errno()=9;return -1;
 }
 if(stream->direction==2&&!crt_sync_buffer36(stream)){
  lock_leave142(&stream->lock);lock_leave142(&crt_stream_table1413);return -1;
 }
 if(stream->commit&&(stream->modes&2)&&!f_FlushFileBuffers(stream->handle)){
  *f__errno()=crt_file_error1413(f_GetLastError());
  lock_leave142(&stream->lock);lock_leave142(&crt_stream_table1413);return -1;
 }
 int ok=(standard>=0&&console_slot1411(stream->handle)>=0)||f_CloseHandle(stream->handle);
 int error=ok?0:crt_file_error1413(f_GetLastError());
 if(ok){
  if(stream->owned)free8(stream->owned);
  stream->owned=0;stream->direction=0;
  if(standard>=0){
   crt_std_handles8[standard]=0;
   HANDLE previous=stream->handle;
   __atomic_compare_exchange_n(std_handles147+standard,&previous,0,0,__ATOMIC_RELEASE,__ATOMIC_RELAXED);
  }
  stream->handle=0;*stream->record=(crt_file8){0};
 }
 lock_leave142(&stream->lock);
 lock_leave142(&crt_stream_table1413);
 if(error)*f__errno()=error;
 return ok?0:-1;
}

static int MS f__fileno(crt_file8 *file){
 for(unsigned i=0;i<3;++i)if(file==iob8+i)return (int)i;
 crt_stream1413 *stream=crt_stream_lookup1413(file);
 if(!stream){*f__errno()=22;return -1;}
 lock_enter142(&stream->lock);
 int fd=stream->handle?(int)stream->file.file:-1;
 lock_leave142(&stream->lock);
 if(fd<0)*f__errno()=9;
 return fd;
}

static int crt_stream_raw_get1413(crt_stream1413 *stream){
 if(stream->pending>=0){int byte=stream->pending;stream->pending=-1;return byte;}
 /* The default text reader needs an actual input buffer for ftell cookies.
  * Leave explicit setvbuf requests, pipes and console reads untouched. */
 if(!stream->configured&&(stream->modes&CRT_TEXT1413)){
  stream->configured=1;
  if(f_GetFileType(stream->handle)==1){
   stream->owned=alloc8(4096);
   if(stream->owned){
    stream->record->ptr=stream->record->base=(uintptr_t)stream->owned;
    stream->record->count=0;stream->record->bufsiz=4096;
   }
  }
 }
 if(stream->record->bufsiz)return crt_buffered_byte36(stream);
 uint8_t byte;
 unsigned got=0;
 if(!f_ReadFile(stream->handle,&byte,1,&got,0)){
  if(f_GetLastError()==109)return -1;
  stream->record->flags|=CRT_ERROR8;*f__errno()=crt_file_error1413(f_GetLastError());return -1;
 }
 return got?byte:-1;
}

static int crt_stream_get1413(crt_stream1413 *stream){
 if(!stream->handle||!(stream->modes&1)){
  stream->record->flags|=CRT_ERROR8;*f__errno()=9;return -1;
 }
 if(stream->pushed)return stream->push[--stream->pushed];
 if(stream->record->flags&CRT_EOF8)return -1;
 int byte=crt_stream_raw_get1413(stream);
 if(byte<0){
  if(!(stream->record->flags&CRT_ERROR8))stream->record->flags|=CRT_EOF8;
  return -1;
 }
 if(stream->modes&CRT_TEXT1413){
  if(byte==26){stream->record->flags|=CRT_EOF8;return -1;}
  if(byte==13){
   int next=crt_stream_raw_get1413(stream);
   if(next==10)return 10;
   stream->pending=next;
  }
 }
 return byte;
}

static int crt_stream_getc1413(crt_file8 *file){
 crt_stream1413 *stream=crt_stream_lookup1413(file);
 if(!stream){*f__errno()=22;return -1;}
 lock_enter142(&stream->lock);
 int value=crt_stream_get1413(stream);
 lock_leave142(&stream->lock);
 return value;
}

static char *MS f_fgets(char *destination,int count,crt_file8 *file){
 crt_stream1413 *stream=crt_stream_lookup1413(file);
 if(!destination||count<=0||(!stream&&file!=iob8)){*f__errno()=22;return 0;}
 if(stream)lock_enter142(&stream->lock);
 int used=0;
 while(used<count-1){
  int byte=stream?crt_stream_get1413(stream):f_fgetc(file);
  if(byte<0)break;
  destination[used++]=(char)byte;
  if(byte==10)break;
 }
 if(stream)lock_leave142(&stream->lock);
 if(!used&&count>1)return 0;
 destination[used]=0;
 return destination;
}

static int crt_output_bytes36(crt_file8 *file,const void *bytes,unsigned size,int direct){
 crt_stream1413 *stream=crt_stream_lookup1413(file);
 if(!stream){*f__errno()=22;return -1;}
 lock_enter142(&stream->lock);
 int error=0;
 if(!stream->handle||!(stream->modes&2))error=9;
 const uint8_t *input=bytes;
 while(!error&&size){
  uint8_t translated[512];
  const void *payload=input;
  unsigned consumed=size>4096?4096:size,provided=consumed;
  if(stream->modes&CRT_TEXT1413){
   provided=0;consumed=0;
   while(consumed<size&&provided+1<sizeof(translated)){
    if(input[consumed]==10)translated[provided++]=13;
    translated[provided++]=input[consumed++];
   }
   payload=translated;
  }
  unsigned written=0;
  if(!direct&&file->bufsiz){
   if(!crt_queue36(stream,payload,provided))error=*f__errno();
   else written=provided;
  }else if(stream->append){
   int64_t result=file_api143(stream->handle,W8_FILE_APPEND1413,(uintptr_t)payload,provided);
   if(result>=0)written=(unsigned)result;
   else error=crt_file_error1413(f_GetLastError());
  }else if(!f_WriteFile(stream->handle,payload,provided,&written,0))
   error=crt_file_error1413(f_GetLastError());
  if(!error&&written!=provided)error=5;
  input+=consumed;size-=consumed;
 }
 if(error){stream->record->flags|=CRT_ERROR8;*f__errno()=error;}
 lock_leave142(&stream->lock);
 return error?-1:0;
}

static int crt_stream_write1413(crt_file8 *file,const void *bytes,unsigned size){
 return crt_output_bytes36(file,bytes,size,0);
}
static int MS crt_fd_write36(int fd,const void *data,unsigned bytes){
 if(fd<0||fd>=3+CRT_STREAMS1413){*f__errno()=9;return -1;}
 if((!data&&bytes)||bytes>INT32_MAX){*f__errno()=22;return -1;}
 crt_stream1413 *s=fd<3?crt_standard1413+fd:crt_streams1413+(fd-3);
 return crt_output_bytes36(s->record,data,bytes,1)?-1:(int)bytes;
}
static int MS crt_set_fmode36(int mode){
 if(mode!=CRT_TEXT1413&&mode!=CRT_BINARY1413){*f__errno()=22;return 22;}
 __atomic_store_n(&fmode8,(unsigned)mode,__ATOMIC_RELEASE);return 0;
}
static int MS crt_get_fmode36(int *mode){
 if(!mode){*f__errno()=22;return 22;}
 *mode=(int)__atomic_load_n(&fmode8,__ATOMIC_ACQUIRE);return 0;
}
static int *MS crt_commode36(void){return (int*)&commode8;}

static int MS f__setmode(int fd,int mode){
 if(mode!=CRT_TEXT1413&&mode!=CRT_BINARY1413){*f__errno()=22;return -1;}
 if(fd<0||fd>=3+CRT_STREAMS1413){*f__errno()=9;return -1;}
 crt_stream1413 *stream=fd<3?crt_standard1413+fd:crt_streams1413+(fd-3);
 lock_enter142(&stream->lock);
 if(!stream->handle||stream->handle==UINT64_MAX){
  lock_leave142(&stream->lock);*f__errno()=9;return -1;
 }
 if(!crt_sync_buffer36(stream)){lock_leave142(&stream->lock);return -1;}
 int previous=(int)(stream->modes&(CRT_TEXT1413|CRT_BINARY1413));
 stream->modes=(stream->modes&~(CRT_TEXT1413|CRT_BINARY1413))|(unsigned)mode;
 lock_leave142(&stream->lock);
 return previous;
}

static int64_t crt_stream_handle1413(int fd){
 if(fd<3||fd>=3+CRT_STREAMS1413){*f__errno()=9;return -1;}
 crt_stream1413 *stream=crt_streams1413+(fd-3);
 lock_enter142(&stream->lock);
 HANDLE handle=stream->handle;
 lock_leave142(&stream->lock);
 if(!handle){*f__errno()=9;return -1;}
 return (int64_t)handle;
}

static int crt_stream_flush1413(crt_file8 *file){
 crt_stream1413 *stream=crt_stream_lookup1413(file);
 if(!stream){*f__errno()=22;return -1;}
 lock_enter142(&stream->lock);
 int error=!stream->handle?9:0;
 if(!error&&!crt_sync_buffer36(stream))error=*f__errno();
 if(!error&&(stream->modes&2)&&!f_FlushFileBuffers(stream->handle))
  error=crt_file_error1413(f_GetLastError());
 lock_leave142(&stream->lock);
 if(error)*f__errno()=error;
 return error?-1:0;
}

static int crt_stream_flush_all1413(void){
 int error=0;
 for(unsigned i=0;i<3;i++){
  crt_stream1413 *s=crt_standard1413+i;
  lock_enter142(&s->lock);
  if(s->direction==2&&!crt_sync_buffer36(s))error=*f__errno();
  lock_leave142(&s->lock);
 }
 for(unsigned i=0;i<CRT_STREAMS1413;++i){
  crt_stream1413 *stream=crt_streams1413+i;
  lock_enter142(&stream->lock);
  if(stream->handle&&stream->direction==2&&!crt_sync_buffer36(stream))error=*f__errno();
  else if(stream->handle&&(stream->modes&2)&&!f_FlushFileBuffers(stream->handle))
   error=crt_file_error1413(f_GetLastError());
  lock_leave142(&stream->lock);
 }
 if(error)*f__errno()=error;
 return error?-1:0;
}

static crt_file8 *MS crt_wfopen36(const WCHAR *path,const WCHAR *mode){
 return crt_wfsopen36(path,mode,0x40);
}
static crt_file8 *MS crt_reopen36(const char *path,const char *mode,crt_file8 *file){
 crt_stream1413 *stream=crt_stream_lookup1413(file);
 if(!stream||!path||!*path||!mode||!*mode){*f__errno()=22;return 0;}
 lock_enter142(&crt_stream_table1413);
 lock_enter142(&stream->lock);
 int fd=-1;
 for(unsigned i=0;i<3;i++)if(stream==crt_standard1413+i)fd=(int)i;
 if(fd<0)fd=(int)(stream-crt_streams1413)+3;
 crt_file8 *result=0;
 if(fd<0||fd>=3+CRT_STREAMS1413||!stream->handle)*f__errno()=9;
 else if(!f_fclose(file))result=crt_open_at36(path,0,mode,0x40,fd);
 lock_leave142(&stream->lock);
 lock_leave142(&crt_stream_table1413);
 return result;
}

#include "crt-descriptors36.inc"
