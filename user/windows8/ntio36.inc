static HANDLE MS f_ReOpenFile(HANDLE file,unsigned access,unsigned share,unsigned flags){
 if(access&~0xe00701a0u||share&~7u||flags&0xffffu){last8(87);return UINT64_MAX;}
 if(flags&~0x5e000000u){last8(50);return UINT64_MAX;}
 w8_file_request143 req=file_request36(access,share,3,flags,0);
 int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,file,W8_FILE_REOPEN36,req.access,share,req.flags);
 if(result<0){last8((unsigned)-result);return UINT64_MAX;}
 return (HANDLE)result;
}
static unsigned nt_io_status36(unsigned error){
 switch(error){
  case 5:return 0xc0000022u;
  case 6:return 0xc0000008u;
  case 8:return 0xc0000017u;
  case 33:return 0xc0000054u;
  case 87:return 0xc000000du;
  case 112:return 0xc000007fu;
  case 223:return 0xc0000904u;
  case 998:return 0xc0000005u;
  case 1117:return 0xc0000185u;
  default:return 0xc0070000u|error;
 }
}
static unsigned nt_transfer36(HANDLE file,HANDLE event,uintptr_t apc,uintptr_t context,
                              uint64_t *ios,void *data,unsigned length,const int64_t *offset,
                              const unsigned *key,unsigned writing){
 if(apc||context||key)return 0xc00000bbu;
 if(!ios||sys8(W8_SYS_ACCESS,(uintptr_t)ios,16,2,0,0)||
    (length&&(!data||sys8(W8_SYS_ACCESS,(uintptr_t)data,length,writing?1:2,0,0)))||
    (offset&&sys8(W8_SYS_ACCESS,(uintptr_t)offset,8,1,0,0)))return 0xc0000005u;
 int64_t position=offset?*offset:-2;
 if(position<0&&position!=-2&&!(writing&&position==-1))return 0xc000000du;
 unsigned saved=f_GetLastError();
 if(event&&!f_ResetEvent(event)){last8(saved);return 0xc0000008u;}
 int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,file,writing?W8_FILE_NT_WRITE36:W8_FILE_NT_READ36,
                              (uintptr_t)data,length,(uint64_t)position);
 unsigned status=result<0?nt_io_status36((unsigned)-result):
                 (!writing&&length&&!result)?0xc0000011u:0;
 ios[1]=result>0?(uint64_t)result:0;
 ios[0]=status;
 if(event)f_SetEvent(event);
 last8(saved);
 return status;
}
static unsigned MS nt_read_file36(HANDLE file,HANDLE event,uintptr_t apc,uintptr_t context,
                                  uint64_t *ios,void *data,unsigned length,const int64_t *offset,
                                  const unsigned *key){
 return nt_transfer36(file,event,apc,context,ios,data,length,offset,key,0);
}
static unsigned MS nt_write_file36(HANDLE file,HANDLE event,uintptr_t apc,uintptr_t context,
                                   uint64_t *ios,void *data,unsigned length,const int64_t *offset,
                                   const unsigned *key){
 return nt_transfer36(file,event,apc,context,ios,data,length,offset,key,1);
}
