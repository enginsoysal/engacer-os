// There is one built-in base provider. The catalog and the actual
// socket options share the same protocol records and provider ID.
static int spi_error36(int *error,int code){
 if(access_wsa147(error,4,2))*error=code;
 return -1;
}
static int MS f_WSCEnumProtocols(const int *filter,socket_info147 *out,unsigned *bytes,int *error){
 if(!access_wsa147(error,4,2))return -1;
 unsigned saved=f_GetLastError();
 int rc=f_WSAEnumProtocolsW(filter,out,bytes);
 if(rc<0)*error=(int)f_GetLastError();
 last8(saved);
 return rc;
}
static int provider_check36(const void *id,int *error){
 if(!access_wsa147(error,4,2)||!access_wsa147(id,16,1))return spi_error36(error,10014);
 socket_info147 info;
 unsigned size=sizeof(info);
 const int tcp[]={6,0};
 if(f_WSCEnumProtocols(tcp,&info,&size,error)!=1)return -1;
 return memcmp(id,info.provider,16)?spi_error36(error,10105):0;
}
static int MS f_WSCGetProviderPath(const void *id,WCHAR *out,int *capacity,int *error){
 if(provider_check36(id,error))return -1;
 if(!access_wsa147(capacity,4,3))return spi_error36(error,10014);
 const char *path=SYSTEM_WS2_WIN36;
 int needed=(int)len8(path)+1,available=*capacity;
 *capacity=needed;
 if(available<needed||!access_wsa147(out,needed*2,2))return spi_error36(error,10014);
 for(int i=0;i<needed;i++)out[i]=(WCHAR)path[i];
 return 0;
}
static int MS f_WSCGetProviderInfo(const void *id,unsigned kind,void *out,size_t *size,unsigned flags,int *error){
 if(provider_check36(id,error))return -1;
 if(flags||kind>1)return spi_error36(error,10022);
 if(kind==1)return spi_error36(error,120);
 if(!access_wsa147(size,sizeof(*size),3))return spi_error36(error,10014);
 size_t available=*size;*size=sizeof(unsigned);
 if(available<sizeof(unsigned)||!access_wsa147(out,sizeof(unsigned),2))return spi_error36(error,10014);
 // A base provider has no layered service categories.
 unsigned categories=0;
 memcpy(out,&categories,sizeof(categories));return 0;
}
typedef struct {
 const endpoint147 *name;
 int name_bytes;
 const wsa_buf147 *buffers;
 unsigned count;
 wsa_buf147 control;
 unsigned flags;
} ws_message36;
_Static_assert(sizeof(ws_message36)==56,"WSAMSG AMD64");
static int MS f_WSASendMsg(HANDLE h,const ws_message36 *input,unsigned flags,
                            unsigned *done,overlapped143 *ov,void *callback){
 if(!access_wsa147(input,sizeof(*input),1))return loop_result_unlocked147(-10014);
 ws_message36 msg=*input;
 if(msg.control.size||flags)return loop_result_unlocked147(-10045);
 if(!msg.count||msg.count>UINT32_MAX/sizeof(wsa_buf147)||
    !access_wsa147(msg.buffers,msg.count*sizeof(wsa_buf147),1))return loop_result_unlocked147(-10014);
 if(!msg.name)return f_WSASend(h,msg.buffers,msg.count,done,flags,ov,callback);
 if(ov||callback)return loop_result_unlocked147(-10045);
 if(!access_wsa147(done,4,2))return loop_result_unlocked147(-10014);
 unsigned total=0;
 for(unsigned i=0;i<msg.count;i++){
  if(msg.buffers[i].size>65507-total)return loop_result_unlocked147(-10040);
  total+=msg.buffers[i].size;
 }
 unsigned char *data=alloc8(total?total:1);
 if(!data)return loop_result_unlocked147(-10055);
 unsigned filled=0;
 for(unsigned i=0;i<msg.count;i++){
  wsa_buf147 b=msg.buffers[i];
  if(b.size>total-filled||!access_wsa147(b.data,b.size,1)){
   free8(data);return loop_result_unlocked147(-10014);
  }
  if(b.size)memcpy(data+filled,b.data,b.size);
  filled+=b.size;
 }
 int result=f_sendto(h,data,(int)filled,0,msg.name,msg.name_bytes);
 unsigned saved=f_GetLastError();
 free8(data);last8(saved);
 if(result<0)return -1;
 *done=(unsigned)result;
 return 0;
}
