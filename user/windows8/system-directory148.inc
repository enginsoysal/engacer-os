#include "../../include/engine/winshared36.h"
static unsigned copy_system_directory1411(void *out,unsigned capacity,unsigned system,unsigned wide){
 win_dir36 result;
 unsigned count=win_directory36(&result,system,wide,capacity);
 if(!result.bytes)return count;
 if(!out){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,result.bytes,2,0,0)){last8(998);return 0;}
 memcpy(out,result.storage,result.bytes);return count;
}
static unsigned MS f_GetSystemDirectoryW(WCHAR *out,unsigned capacity){
 return copy_system_directory1411(out,capacity,1,1);
}
static unsigned MS f_GetWindowsDirectoryW(WCHAR *out,unsigned capacity){
 return copy_system_directory1411(out,capacity,0,1);
}
static unsigned MS f_GetSystemWindowsDirectoryW(WCHAR *out,unsigned capacity){
 return copy_system_directory1411(out,capacity,0,1);
}
static unsigned MS f_GetSystemDirectoryA(char *out,unsigned capacity){
 return copy_system_directory1411(out,capacity,1,0);
}
static unsigned MS f_GetWindowsDirectoryA(char *out,unsigned capacity){
 return copy_system_directory1411(out,capacity,0,0);
}
static unsigned MS f_GetSystemWindowsDirectoryA(char *out,unsigned capacity){
 return copy_system_directory1411(out,capacity,0,0);
}
