/* Streaming synchronous copying through checked file handles and owner grants. */
typedef unsigned (MS *copy_progress36)(uint64_t,uint64_t,uint64_t,uint64_t,
                                      unsigned,unsigned,HANDLE,HANDLE,void *);
static unsigned progress_copy36(HANDLE in,HANDLE out,uint64_t length,
                                 copy_progress36 callback,void *context,
                                 const volatile int *cancel,int *remove){
 uint8_t *block=alloc8(65536);
 if(!block)return 8;
 unsigned error=0;
 uint64_t done=0;
 for(;;){
  if(cancel&&*cancel){*remove=1;error=1235;break;}
  if(callback){
   unsigned action=callback(length,done,length,done,1,done?0:1,in,out,context);
   if(action==3)callback=0;
   else if(action==1||action==2){*remove=action==1;error=1235;break;}
   else if(action){error=87;break;}
  }
  if(cancel&&*cancel){*remove=1;error=1235;break;}
  if(done==length)break;
  unsigned amount=length-done>65536?65536:(unsigned)(length-done);
  unsigned read=0,written=0;
  if(!f_ReadFile(in,block,amount,&read,0)){error=f_GetLastError();break;}
  if(!read){error=38;break;}
  if(!f_WriteFile(out,block,read,&written,0)){error=f_GetLastError();break;}
  if(written!=read){error=29;break;}
  done+=written;
 }
 free8(block);return error;
}
static int MS f_CopyFileExW(const WCHAR*from,const WCHAR*to,copy_progress36 callback,
                            void *context,const volatile int *cancel,unsigned flags){
 if(flags&~1u){last8(50);return 0;}
 if(cancel&&sys8(W8_SYS_ACCESS,(uintptr_t)cancel,sizeof(*cancel),1,0,0)){last8(998);return 0;}
 if(cancel&&*cancel){last8(1235);return 0;}
 int fail_exists=flags&1,remove=0;
 w8_file_info source={0},target,completed;char destination[256];
 if(!nativepath_mode143(to,destination,4))return 0;
 HANDLE input=f_CreateFileW(from,0x80000000u,1,0,3,0x80,0);if(input==UINT64_MAX)return 0;
 unsigned error=0;HANDLE output=UINT64_MAX;
 if(file_api143(input,8,(uint64_t)(uintptr_t)&source,0)<0)error=f_GetLastError();
 else if(source.kind!=1)error=5;
 int64_t exists=(int64_t)sys8(W8_SYS_FILE_OP143,0,15,(uint64_t)(uintptr_t)destination,(uint64_t)(uintptr_t)&target,0);
 if(!error&&exists>=0){if(fail_exists)error=80;else if(target.kind!=1||(target.attributes&3))error=5;else if(source.identity&&source.identity==target.identity)error=32;}
 if(!error&&exists<0&&exists!=-2&&exists!=-3)error=(unsigned)-exists;
 if(!error){output=f_CreateFileW(to,0x40000000u,0,0,fail_exists?1:(callback||cancel?2:4),0x80,0);if(output==UINT64_MAX)error=f_GetLastError();}
 if(!error&&(callback||cancel))
  error=progress_copy36(input,output,source.size,callback,context,cancel,&remove);
 else if(!error&&file_api143(output,W8_FILE_COPY148,input,0)<0)error=f_GetLastError();
 if(!error&&file_api143(output,8,(uint64_t)(uintptr_t)&completed,0)<0)error=f_GetLastError();
 if(!error){completed.attributes=source.attributes;completed.time[1]=sys8(W8_SYS_TIME,1,0,0,0,0);completed.time[2]=source.time[2];if(file_api143(output,9,(uint64_t)(uintptr_t)&completed,0)<0)error=f_GetLastError();}
 if(output!=UINT64_MAX&&file_api143(output,7,0,0)<0&&!error)error=f_GetLastError();
 if(file_api143(input,7,0,0)<0&&!error)error=f_GetLastError();
 if(remove){
  /* The callback may have changed the process current directory. */
  int64_t rc=(int64_t)sys8(W8_SYS_FILE_OP143,0,10,(uintptr_t)destination,0,0);
  if(rc<0&&rc!=-2)error=(unsigned)-rc;
 }
 if(error){last8(error);return 0;}return 1;
}
static int MS f_CopyFileW(const WCHAR *from,const WCHAR *to,int fail_exists){
 return f_CopyFileExW(from,to,0,0,0,fail_exists?1:0);
}
