/* Bounded English system-message profile; unsupported IDs fail explicitly. */
static const char *system_message148(unsigned flags,unsigned code,unsigned language){
 if(!(flags&0x1000u)||(flags&~0x1300u)){last8(50);return 0;}
 if(language&&language!=0x400&&language!=0x409){last8(1815);return 0;}
 switch(code){
 case 0:return "The operation completed successfully.\r\n";
 case 2:return "The system cannot find the file specified.\r\n";
 case 3:return "The system cannot find the path specified.\r\n";
 case 5:return "Access is denied.\r\n";
 case 6:return "The handle is invalid.\r\n";
 case 8:return "Not enough memory resources are available to process this command.\r\n";
 case 14:return "Not enough memory resources are available to complete this operation.\r\n";
 case 19:return "The media is write protected.\r\n";
 case 29:return "The system cannot write to the specified device.\r\n";
 case 30:return "The system cannot read from the specified device.\r\n";
 case 1117:return "The request could not be performed because of an I/O device error.\r\n";
 case 32:return "The process cannot access the file because it is being used by another process.\r\n";
 case 33:return "The process cannot access the file because another process has locked a portion of the file.\r\n";
 case 38:return "Reached the end of the file.\r\n";
 case 50:return "The request is not supported.\r\n";
 case 80:return "The file exists.\r\n";
 case 183:return "Cannot create a file when that file already exists.\r\n";
 case 87:return "The parameter is incorrect.\r\n";
 case 112:return "There is not enough space on the disk.\r\n";
 case 122:return "The data area passed to a system call is too small.\r\n";
 case 145:return "The directory is not empty.\r\n";
 case 223:return "The file size exceeds the limit allowed and cannot be saved.\r\n";
 case 998:return "Invalid access to memory location.\r\n";
 default:last8(317);return 0;}
}

static unsigned message_output148(unsigned flags,void*out,unsigned capacity,
                                  const void*text,unsigned units,unsigned width){
 if(!(flags&0x100)&&capacity<units){last8(122);return 0;}
 unsigned bytes=units*width;
 if(!out||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,flags&0x100?sizeof(void*):bytes,2,0,0)){
  last8(998);return 0;
 }
 if(flags&0x100){
  if(capacity>65536){last8(8);return 0;}
  unsigned size=(capacity>units?capacity:units)*width;
  void*buffer=alloc8(size);
  if(!buffer){last8(8);return 0;}
  memcpy(buffer,text,bytes);*(void**)out=buffer;
 }else memcpy(out,text,bytes);
 return units-1;
}

static int MS f_FormatMessageW(unsigned flags,const void*source,unsigned code,unsigned language,void*out,unsigned capacity,void*arguments){
 (void)source;(void)arguments;
 const char*message=system_message148(flags,code,language);
 if(!message)return 0;
 WCHAR wide[128];
 int units=utf8_to16(message,wide,128);
 if(units<0)return 0;
 return message_output148(flags,out,capacity,wide,(unsigned)units+1,sizeof(WCHAR));
}

#ifdef ENGINE_M14
static unsigned MS f_FormatMessageA(unsigned flags,const void*source,unsigned code,unsigned language,void*out,unsigned capacity,void*arguments){
 (void)source;(void)arguments;
 const char*message=system_message148(flags,code,language);
 return message?message_output148(flags,out,capacity,message,len8(message)+1,1):0;
}
#endif
