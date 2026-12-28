#ifndef ENGINE_WINMESSAGE36_H
#define ENGINE_WINMESSAGE36_H
/* Bounded English system-message profile; unsupported IDs fail explicitly. */
static const char *win_message36(unsigned flags,unsigned code,unsigned language,unsigned *error){
 if(!(flags&0x1000u)||(flags&~0x1300u)){*error=50;return 0;}
 if(language&&language!=0x400&&language!=0x409){*error=1815;return 0;}
 *error=0;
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
 default:*error=317;return 0;}
}

#endif
