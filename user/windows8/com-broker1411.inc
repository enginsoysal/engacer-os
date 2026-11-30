/* A short-lived channel uses inherited standard handles for activation. */
#define COM_BROKER_BYTES1411 4096u
#define COM_BROKER_MAGIC1411 0x314d4f43u
typedef struct {uint32_t magic,factory;uint8_t clsid[16],iid[16];} com_broker_request1411;
typedef struct {int32_t status;uint32_t bytes;} com_broker_reply1411;
typedef struct {
 const void *const *methods;
 unsigned position,size,refs;
 uint8_t data[COM_BROKER_BYTES1411];
} com_broker_stream1411;

static unsigned MS broker_stream_add1411(com_broker_stream1411 *s){return ++s->refs;}
static unsigned MS broker_stream_release1411(com_broker_stream1411 *s){return --s->refs;}
static int MS broker_stream_query1411(com_broker_stream1411 *s,const uint8_t *iid,void **out){
 static const uint8_t unknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 static const uint8_t stream[16]={0x0c,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 *out=0;
 if(memcmp(iid,unknown,16)&&memcmp(iid,stream,16))return (int)0x80004002u;
 *out=s;
 broker_stream_add1411(s);
 return 0;
}
static int MS broker_stream_read1411(com_broker_stream1411 *s,void *out,unsigned bytes,unsigned *read){
 unsigned available=s->position<s->size?s->size-s->position:0;
 unsigned amount=bytes<available?bytes:available;
 if(amount)memcpy(out,s->data+s->position,amount);
 s->position+=amount;
 if(read)*read=amount;
 return amount!=bytes;
}
static int MS broker_stream_write1411(com_broker_stream1411 *s,const void *in,unsigned bytes,unsigned *written){
 if(written)*written=0;
 if(bytes>sizeof(s->data)-s->position)return (int)0x80030070u;
 if(bytes)memcpy(s->data+s->position,in,bytes);
 s->position+=bytes;
 if(s->size<s->position)s->size=s->position;
 if(written)*written=bytes;
 return 0;
}
static int MS broker_stream_seek1411(com_broker_stream1411 *s,int64_t offset,unsigned origin,uint64_t *position){
 if(origin>2)return (int)0x80030001u;
 int64_t base=origin==0?0:origin==1?s->position:s->size;
 if(offset< -base||offset>(int64_t)sizeof(s->data)-base)return (int)0x80030001u;
 s->position=(unsigned)(base+offset);
 if(position)*position=s->position;
 return 0;
}
static int MS broker_stream_unsupported1411(void){return (int)0x80004001u;}
static void broker_stream_init1411(com_broker_stream1411 *s){
 static const void *const methods[]={
  broker_stream_query1411,broker_stream_add1411,broker_stream_release1411,broker_stream_read1411,
  broker_stream_write1411,broker_stream_seek1411,broker_stream_unsupported1411,
  broker_stream_unsupported1411,broker_stream_unsupported1411,broker_stream_unsupported1411,
  broker_stream_unsupported1411,broker_stream_unsupported1411,broker_stream_unsupported1411,
  broker_stream_unsupported1411};
 memset(s,0,sizeof(*s));
 s->methods=methods;
 s->refs=1;
}
static int broker_write1411(HANDLE handle,const void *data,unsigned bytes){
 unsigned offset=0;
 while(offset<bytes){
  unsigned written=0;
  if(!f_WriteFile(handle,(const uint8_t *)data+offset,bytes-offset,&written,0)||!written)
   return 0;
  offset+=written;
 }
 return 1;
}
static int broker_read1411(HANDLE handle,void *data,unsigned bytes,uint64_t start){
 unsigned offset=0;
 while(offset<bytes){
  unsigned available=0,received=0;
  if(!f_PeekNamedPipe(handle,0,0,0,&available,0))return 0;
  if(!available){
   if(f_GetTickCount64()-start>=5000)return 0;
   f_Sleep(10);
   continue;
  }
  if(available>bytes-offset)available=bytes-offset;
  if(!f_ReadFile(handle,(uint8_t *)data+offset,available,&received,0)||!received)return 0;
  offset+=received;
 }
 return 1;
}

static int com_local_broker_activate1411(WCHAR *command,const WCHAR *executable,const void *clsid,
                                         const void *iid,void **out,unsigned factory){
 HANDLE request_read=0,request_write=0,reply_read=0,reply_write=0;
 pipe_security147 security={.size=sizeof(security),.inherit=1};
 int status=(int)0x80080005u;
 if(!f_CreatePipe(&request_read,&request_write,&security,0)||
    !f_CreatePipe(&reply_read,&reply_write,&security,0)||
    !f_SetHandleInformation(request_write,1,0)||!f_SetHandleInformation(reply_read,1,0))goto done;
 WCHAR line[280];
 widecopy8(line,command,280);
 unsigned length=wlen8(line);
 static const WCHAR suffix[]=u" -Embedding";
 memcpy(line+length,suffix,sizeof(suffix));
 startup142 startup={.size=sizeof(startup),.flags=0x100,.input=request_read,.output=reply_write,.error=3};
 w8_process_result process={0};
 if(!f_CreateProcessW(executable,line,0,0,1,0,0,0,&startup,&process))goto done;
 f_CloseHandle(process.thread);
 f_CloseHandle(request_read);request_read=0;
 f_CloseHandle(reply_write);reply_write=0;
 com_broker_request1411 request={.magic=COM_BROKER_MAGIC1411,.factory=factory};
 memcpy(request.clsid,clsid,16);
 memcpy(request.iid,iid,16);
 com_broker_reply1411 reply;
 uint64_t start=f_GetTickCount64();
 com_broker_stream1411 stream;
 broker_stream_init1411(&stream);
 if(broker_write1411(request_write,&request,sizeof(request))&&
    broker_read1411(reply_read,&reply,sizeof(reply),start)&&reply.bytes<=sizeof(stream.data)){
  if(reply.status<0&&!reply.bytes)status=reply.status;
  if(reply.status==0&&reply.bytes&&broker_read1411(reply_read,stream.data,reply.bytes,start)){
   stream.size=reply.bytes;
   status=f_CoUnmarshalInterface(&stream,iid,out);
  }
 }
 if(status==(int)0x80080005u)f_TerminateProcess(process.process,1);
 f_CloseHandle(process.process);
done:
 if(request_read)f_CloseHandle(request_read);
 if(request_write)f_CloseHandle(request_write);
 if(reply_read)f_CloseHandle(reply_read);
 if(reply_write)f_CloseHandle(reply_write);
 return status;
}

static void com_local_broker_publish1411(const uint8_t *clsid,void *factory){
 static const WCHAR suffix[]=u" -Embedding";
 unsigned length=wlen8(command8),units=sizeof(suffix)/sizeof(*suffix)-1;
 if(length<units||memcmp(command8+length-units,suffix,sizeof(suffix)))return;
 HANDLE input=f_GetStdHandle(-10),output=f_GetStdHandle(-11);
 if(!pipe_handle147(input)||!pipe_handle147(output))return;
 uint64_t start=f_GetTickCount64();
 com_broker_request1411 request;
 if(!broker_read1411(input,&request,sizeof(request),start)||request.magic!=COM_BROKER_MAGIC1411)return;
 com_broker_reply1411 reply={.status=(int)0x80040154u};
 com_broker_stream1411 stream;
 broker_stream_init1411(&stream);
 if(!memcmp(clsid,request.clsid,16)&&request.factory<=1){
  void *object=0;
  const void *const *methods=spy_methods1411(factory);
  if(request.factory)
   reply.status=((int (MS *)(void *,const void *,void **))methods[0])(factory,request.iid,&object);
  else
   reply.status=((int (MS *)(void *,void *,const void *,void **))methods[3])(factory,0,request.iid,&object);
  if(reply.status>=0)
   reply.status=object?f_CoMarshalInterface(&stream,request.iid,object,0,0,0):(int)0x80004002u;
  if(object)spy_release1411(object);
  if(reply.status>=0){reply.status=0;reply.bytes=stream.size;}
 }
 if(broker_write1411(output,&reply,sizeof(reply))&&reply.bytes)
  broker_write1411(output,stream.data,reply.bytes);
}
