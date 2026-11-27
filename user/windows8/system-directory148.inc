/* Logical compatibility namespace already used by MSI system-folder properties
 * and the guarded cmd/xcopy aliases; this does not grant writes or add DLLs. */
static unsigned copy_system_directory1411(WCHAR*out,unsigned capacity,const WCHAR*path){
 unsigned length=wlen8(path);
 if(capacity<=length)return length+1;
 if(!out){last8(87);return 0;}
 memcpy(out,path,(length+1)*sizeof(*out));return length;
}
static unsigned MS f_GetSystemDirectoryW(WCHAR*out,unsigned capacity){
 return copy_system_directory1411(out,capacity,u"C:\\Windows\\System32");
}
static unsigned MS f_GetWindowsDirectoryW(WCHAR*out,unsigned capacity){
 return copy_system_directory1411(out,capacity,u"C:\\Windows");
}
