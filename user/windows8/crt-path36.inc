/* CRT paths use the same Windows view and grants as their Win32 peers. */
static int crt_path_result36(int ok){
 if(ok)return 0;
 *f__errno()=crt_file_error1413(f_GetLastError());return -1;
}
static int MS crt_chdir36(const WCHAR *name){
 if(!name||!*name){*f__errno()=22;return -1;}
 return crt_path_result36(f_SetCurrentDirectoryW(name));
}
static int MS crt_rmdir36(const WCHAR *name){
 if(!name||!*name){*f__errno()=22;return -1;}
 return crt_path_result36(f_RemoveDirectoryW(name));
}
static int MS crt_remove36(const WCHAR *name){
 if(!name||!*name){*f__errno()=22;return -1;}
 return crt_path_result36(f_DeleteFileW(name));
}
static int MS crt_rename36(const WCHAR *src,const WCHAR *dst){
 if(!src||!*src||!dst||!*dst){*f__errno()=22;return -1;}
 return crt_path_result36(f_MoveFileW(src,dst));
}
static WCHAR *MS crt_getcwd36(WCHAR *out,int capacity){
 if(capacity<0||(out&&capacity==0)){*f__errno()=22;return 0;}
 WCHAR path[sizeof(cwd8)/sizeof(*cwd8)];
 unsigned n=f_GetCurrentDirectoryW(sizeof(path)/sizeof(*path),path);
 if(!n||n>=sizeof(path)/sizeof(*path)||(out&&(unsigned)capacity<=n)){
  *f__errno()=34;return 0;
 }
 if(!out){
  size_t need=(unsigned)capacity>n?(unsigned)capacity:n+1;
  out=alloc8(need*sizeof(WCHAR));
  if(!out){*f__errno()=12;return 0;}
 }
 memcpy(out,path,(n+1)*sizeof(WCHAR));return out;
}
static void MS crt_lock_file36(crt_file8 *file){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s){*f__errno()=22;return;}
 lock_enter142(&s->lock);
}
static void MS crt_unlock_file36(crt_file8 *file){
 crt_stream1413 *s=crt_stream_lookup1413(file);
 if(!s||s->lock.owner!=tid142()){*f__errno()=22;return;}
 lock_leave142(&s->lock);
}

static WCHAR *MS crt_fullpath36(WCHAR *out,const WCHAR *path,size_t cap){
 if(out&&!cap){*f__errno()=22;return 0;}
 WCHAR buf[512];
 unsigned n=path&&*path?f_GetFullPathNameW(path,512,buf,0):f_GetCurrentDirectoryW(512,buf);
 if(!n||n>=512){
  if(out)*out=0;
  *f__errno()=n?34:crt_file_error1413(f_GetLastError());return 0;
 }
 if(out&&cap<=n){*out=0;*f__errno()=34;return 0;}
 if(!out){
  out=alloc8((n+1)*sizeof(*out));
  if(!out){*f__errno()=12;return 0;}
 }
 memcpy(out,buf,(n+1)*sizeof(*out));return out;
}
