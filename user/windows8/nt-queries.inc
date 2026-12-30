/* Synchronous NT queries for native x64 handles. Unsupported classes and
 * asynchronous operations must not report success or publish output. */
static int nt_writeable8(void *p,unsigned n){
 return p&&!sys8(W8_SYS_ACCESS,(uintptr_t)p,n,2,0,0);
}
static int32_t nt_result8(void *out,unsigned size,unsigned *length,const void *data,unsigned needed){
 if(length&&!nt_writeable8(length,4))return (int32_t)0xc0000005u;
 if(length)*length=needed;
 if(size<needed)return (int32_t)0xc0000004u;
 if(!nt_writeable8(out,needed))return (int32_t)0xc0000005u;
 memcpy(out,data,needed);
 return 0;
}
static int32_t MS f_NtQueryInformationProcess(HANDLE process,unsigned kind,void *out,unsigned size,unsigned *length){
 if(kind!=26)return (int32_t)0xc0000003u;
 int wow=0;
 if(!f_IsWow64Process(process,&wow))return (int32_t)(f_GetLastError()==5?0xc0000022u:0xc0000008u);
 if(wow)return (int32_t)0xc00000bbu;
 uintptr_t peb32=0;
 return nt_result8(out,size,length,&peb32,sizeof(peb32));
}
static int32_t MS f_NtQuerySystemInformation(unsigned kind,void *out,unsigned size,unsigned *length){
 /* SystemTimeOfDayInformation, boot and current time prefix only. */
 if(kind!=3)return (int32_t)0xc0000003u;
 if(size!=8&&size!=16)return (int32_t)0xc0000004u;
 uint64_t times[2];f_GetSystemTimeAsFileTime(times+1);
 uint64_t elapsed=f_GetTickCount64()*10000;
 if(times[1]<elapsed)return (int32_t)0xc0000001u;
 times[0]=times[1]-elapsed;
 return nt_result8(out,size,length,times,size);
}
static int32_t MS f_NtSetInformationFile(HANDLE file,io_status_block1413 *ios,
 const void *input,unsigned bytes,unsigned kind){
 if(kind!=14)return (int32_t)0xc0000003u; /* FilePositionInformation */
 if(bytes<8)return (int32_t)0xc0000004u;
 if(!nt_writeable8(ios,sizeof(*ios))||!input||
    sys8(W8_SYS_ACCESS,(uintptr_t)input,8,1,0,0))return (int32_t)0xc0000005u;
 int64_t offset;memcpy(&offset,input,8);
 if(offset<0)return (int32_t)0xc000000du;
 if(!f_SetFilePointerEx(file,offset,0,0))return (int32_t)(f_GetLastError()==6?0xc0000008u:0xc000000du);
 ios->status=ios->information=0;
 return 0;
}
static int32_t MS f_NtQueryVolumeInformationFile(HANDLE file,io_status_block1413 *ios,
 void *out,unsigned bytes,unsigned kind){
 if(kind!=4)return (int32_t)0xc0000003u; /* FileFsDeviceInformation */
 if(bytes<8)return (int32_t)0xc0000004u;
 if(!nt_writeable8(ios,sizeof(*ios))||!nt_writeable8(out,8))return (int32_t)0xc0000005u;
 if(usb_file_handle1413(file))return (int32_t)0xc00000bbu;
 uint64_t size;
 if(!f_GetFileSizeEx(file,&size))return (int32_t)0xc0000008u;
 const uint32_t device[]={7,0}; /* Local, non-removable native disk. */
 memcpy(out,device,sizeof(device));
 ios->information=sizeof(device);ios->status=0;
 return 0;
}
static int32_t MS f_NtQueryDirectoryFile(HANDLE file,HANDLE event,void *apc,void *context,
 io_status_block1413 *ios,void *out,unsigned bytes,unsigned kind,uint8_t single,
 const void *pattern,uint8_t restart){
 (void)kind;(void)single;(void)pattern;(void)restart;
 if(event||apc||context||usb_file_handle1413(file))return (int32_t)0xc00000bbu;
 if(!nt_writeable8(ios,sizeof(*ios))||!nt_writeable8(out,bytes))return (int32_t)0xc0000005u;
 /* CreateFile currently grants regular files only. FindFirstFile search
  * tokens are not directory handles. Never synthesize an empty listing. */
 uint64_t size;
 return (int32_t)(f_GetFileSizeEx(file,&size)?0xc0000103u:0xc0000008u);
}

/* Only the current process and MemoryBasicInformation. Reuse the page
 * walker and allocation bounds. A provider token is not a mapped PE. */
static int32_t MS nt_query_vm36(HANDLE process,const void *address,unsigned kind,
                               void *out,size_t bytes,size_t *written){
 if(kind)return (int32_t)0xc0000003u;
 if(bytes<sizeof(w8_memory_basic1411))return (int32_t)0xc0000004u;
 if(process!=UINT64_MAX)return (int32_t)(process?0xc00000bbu:0xc0000008u);
 if(!nt_writeable8(out,sizeof(w8_memory_basic1411))||
    (written&&!nt_writeable8(written,sizeof(*written))))return (int32_t)0xc0000005u;
 unsigned saved=f_GetLastError();
 size_t count=f_VirtualQuery(address,out,bytes);
 unsigned error=f_GetLastError();last8(saved);
 if(!count)return (int32_t)(error==998?0xc0000005u:0xc000000du);
 if(written)*written=count;
 return 0;
}
