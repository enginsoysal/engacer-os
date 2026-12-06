/* Logical compatibility namespace already used by MSI system-folder properties
 * and the guarded cmd/xcopy aliases; this does not grant writes or add DLLs. */
static unsigned copy_system_directory1411(WCHAR*out,unsigned capacity,const WCHAR*path){
 unsigned length=wlen8(path);
 if(capacity<=length)return length+1;
 if(!out){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,(length+1)*sizeof(*out),2,0,0)){
  last8(998);return 0;
 }
 memcpy(out,path,(length+1)*sizeof(*out));return length;
}
static const WCHAR system_directory1411[]=u"C:\\Windows\\System32";
static const WCHAR windows_directory1411[]=u"C:\\Windows";
static unsigned MS f_GetSystemDirectoryW(WCHAR*out,unsigned capacity){
 return copy_system_directory1411(out,capacity,system_directory1411);
}
static unsigned MS f_GetWindowsDirectoryW(WCHAR*out,unsigned capacity){
 return copy_system_directory1411(out,capacity,windows_directory1411);
}
static unsigned MS f_GetSystemWindowsDirectoryW(WCHAR *out,unsigned capacity){
 return f_GetWindowsDirectoryW(out,capacity);
}
static unsigned copy_system_directory_ansi1411(char *out,unsigned capacity,const WCHAR *path){
 unsigned length=wlen8(path);
 if(capacity<=length)return length+1;
 if(!out){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,length+1,2,0,0)){last8(998);return 0;}
 /* The compatibility aliases contain only ASCII characters. */
 for(unsigned i=0;i<=length;++i)out[i]=(char)path[i];
 return length;
}
static unsigned MS f_GetSystemDirectoryA(char *out,unsigned capacity){
 return copy_system_directory_ansi1411(out,capacity,system_directory1411);
}
static unsigned MS f_GetWindowsDirectoryA(char *out,unsigned capacity){
 return copy_system_directory_ansi1411(out,capacity,windows_directory1411);
}
static unsigned MS f_GetSystemWindowsDirectoryA(char *out,unsigned capacity){
 return f_GetWindowsDirectoryA(out,capacity);
}
