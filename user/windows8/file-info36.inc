/* Only report information classes backed by the regular V6 file object. */
static int MS f_GetFileInformationByHandleEx(HANDLE file,unsigned kind,void *out,unsigned capacity){
 unsigned need=kind==1?24:kind==2?8:kind==9?8:0;
 if(!need){last8(50);return 0;}
 if(capacity<need){last8(24);return 0;}
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,need,2,0,0)){last8(998);return 0;}
 if(kind==1)return file_api143(file,W8_FILE_STANDARD36,(uintptr_t)out,0)>=0;
 if(kind==9){
  w8_file_info info;
  if(file_api143(file,8,(uintptr_t)&info,0)<0)return 0;
  uint32_t attrs[2]={info.attributes,0};
  memcpy(out,attrs,sizeof(attrs));return 1;
 }
 WCHAR path[512];
 unsigned units=f_GetFinalPathNameByHandleW(file,path,512,4);
 if(!units)return 0;
 if(units>=512){last8(206);return 0;}
 unsigned bytes=units*2;
 unsigned copied=bytes<capacity-4?bytes:(capacity-4)&~1u;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,4+copied,2,0,0)){last8(998);return 0;}
 memcpy(out,&bytes,4);memcpy((uint8_t*)out+4,path,copied);
 if(copied<bytes){last8(234);return 0;}
 return 1;
}
static int MS f_SetFileInformationByHandle(HANDLE file,unsigned kind,const void *in,unsigned capacity){
 if(kind!=6){last8(50);return 0;}
 if(capacity<8){last8(24);return 0;}
 if(!in||sys8(W8_SYS_ACCESS,(uintptr_t)in,8,1,0,0)){last8(998);return 0;}
 uint64_t bytes;
 memcpy(&bytes,in,sizeof(bytes));
 return file_api143(file,W8_FILE_RESIZE36,bytes,0)>=0;
}
