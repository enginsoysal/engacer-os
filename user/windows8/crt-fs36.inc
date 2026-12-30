/* File and environment views use the same process-owned objects as Win32. */
static int MS fs_fstat36(int fd,stat_record36 *out){
 if(!out){*f__errno()=22;return -1;}
 crt_file8 *file=crt_byfd36(fd);
 if(!file)return -1;
 crt_stream1413 *s=crt_stream_lookup1413(file);
 lock_enter142(&s->lock);
 int error=0;
 unsigned type=s->handle?f_GetFileType(s->handle):0;
 stat_record36 record={.links=1};
 if(type==2||type==3){
  record.mode=type==2?0020000:0010000;record.dev=record.rdev=fd;
 }else if(type==1){
  uint32_t info[13]={0};
  if(!f_GetFileInformationByHandle(s->handle,info))error=crt_file_error1413(f_GetLastError());
  else{
   uint64_t times[3];memcpy(times,info+1,sizeof(times));
   record.mode=0100000|0444|((info[0]&1)?0:0222);
   record.links=(int16_t)info[10];record.size=(int32_t)info[9];
   record.created=stat_seconds36(times[0]);record.access=stat_seconds36(times[1]);
   record.modified=stat_seconds36(times[2]);
  }
 }else error=9;
 lock_leave142(&s->lock);
 if(error){*f__errno()=error;return -1;}
 *out=record;return 0;
}
static char *MS fs_path36(char *out,const char *name,size_t cap){
 if(out&&!cap){*f__errno()=22;return 0;}
 char path[sizeof(cwd8)*2];
 unsigned n=name&&*name?f_GetFullPathNameA(name,sizeof(path),path,0):f_GetCurrentDirectoryA(sizeof(path),path);
 if(!n||n>=sizeof(path)||(out&&cap<=n)){
  if(out)*out=0;
  *f__errno()=n?34:crt_file_error1413(f_GetLastError());return 0;
 }
 if(!out){out=alloc8(n+1);if(!out){*f__errno()=12;return 0;}}
 memcpy(out,path,n+1);return out;
}
static int MS fs_mkdir36(const char *name){
 if(!name){*f__errno()=22;return -1;}
 return crt_path_result36(f_CreateDirectoryA(name,0));
}
static int MS fs_remove36(const char *name){
 if(!name){*f__errno()=22;return -1;}
 return crt_path_result36(f_DeleteFileA(name));
}
static int MS fs_wchmod36(const WCHAR *name,int mode){
 if(!name){*f__errno()=22;return -1;}
 unsigned a=f_GetFileAttributesW(name);
 if(a==UINT32_MAX)return crt_path_result36(0);
 if(mode&0x80)a&=~1u;else a=(a&~0x80u)|1;
 return crt_path_result36(f_SetFileAttributesW(name,a?a:0x80));
}
static WCHAR *MS env_drive36(int drive,WCHAR *out,int cap){
 if(drive<0||drive>26||(drive&&!(f_GetLogicalDrives()&(1u<<(drive-1))))){
  *f__errno()=13;return 0;
 }
 return crt_getcwd36(out,cap);
}
static int MS env_set36(const char *key,const char *value){
 if(!key||!*key||!value||f_strchr(key,'=')){*f__errno()=22;return 22;}
 size_t n=len8(key),v=len8(value);
 char *entry=alloc8(n+v+2);
 if(!entry){*f__errno()=12;return 12;}
 memcpy(entry,key,n);entry[n]='=';memcpy(entry+n+1,value,v+1);
 int result=crt_putenv36(entry)?*f__errno():0;
 free8(entry);return result;
}
static int MS env_get36(size_t *size,char *out,size_t cap,const char *key){
 if(out&&cap)*out=0;
 if(!size||!key||(!out&&cap)||(out&&!cap)){*f__errno()=22;return 22;}
 *size=0;
 if(!*key||f_strchr(key,'='))return 0;
 size_t n=len8(key);
 lock_enter142(&environment_lock143);
 char **list=crt_changed36?crt_changed36:environment_crt143();
 int error=list?0:12;
 if(list)for(;*list;++list)if(crt_key_match36(*list,key,n)){
  const char *v=*list+n+1;
  *size=len8(v)+1;
  if(out&&*size>cap)error=34;
  else if(out)memcpy(out,v,*size);
  break;
 }
 lock_leave142(&environment_lock143);
 if(error)*f__errno()=error;
 return error;
}
