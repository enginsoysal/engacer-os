/* Local stream endpoints are owned and paired by the kernel. */
static int loop_result_unlocked147(int result){if(result<0){last8((unsigned)-result);return -1;}return result;}
static HANDLE associate_socket147(HANDLE h,HANDLE port,uintptr_t key){
 lock_enter142(&iocp_lock1411);
 int valid=iocp_find1411(port)!=0;
 lock_leave142(&iocp_lock1411);
 if(!valid){last8(6);return 0;}
 udp147 *s=acquire_udp147(h);if(!s)return 0;
 if(!s->stream||!s->overlapped||s->completion){finish_udp147(87,0);return 0;}
 s->completion=port;s->key=key;
 finish_udp147(0,0);return port;
}
static int MS f_listen(HANDLE h,int backlog){
 return loop_result_unlocked147(loop147(LOOP_LISTEN147,h,(unsigned)backlog,0,0));
}
static int MS f_connect(HANDLE h,const endpoint147 *addr,int size){
 if(size<16||!access_wsa147(addr,16,1))return loop_result_unlocked147(-10014);
 if(addr->family!=2)return loop_result_unlocked147(-10047);
 uint32_t address=addr->address;
 uint16_t port=addr->port;
 for(;;){
  int result=loop147(LOOP_CONNECT147,h,port,address,0);
  if(result!=-10035)return loop_result_unlocked147(result);
  udp147 *s=acquire_udp147(h);if(!s)return -1;
  if(s->nonblocking)return loop_result147(result);
  lock_leave142(&network_lock147);
  sys8(W8_SYS_SLEEP,10,0,0,0,0);
 }
}
static int MS f_getpeername(HANDLE h,endpoint147 *addr,int *size){
 if(!access_wsa147(size,4,3)||*size<16||!access_wsa147(addr,16,2))return loop_result_unlocked147(-10014);
 int port=loop147(LOOP_PEER147,h,0,0,0);
 if(port<0)return loop_result_unlocked147(port);
 *addr=(endpoint147){.family=2,.port=(uint16_t)port,.address=0x0100007f};*size=16;
 return loop_result_unlocked147(loop147(LOOP_ADDRESS147,h,(uintptr_t)&addr->address,1,0));
}
static int stream_operation147(HANDLE h,unsigned op,uint64_t arg,unsigned n,unsigned peek){
 for(;;){
  udp147 *s=acquire_udp147(h);if(!s)return -1;
  int result=loop147(op,h,arg,n,peek);
  if(result!=-10035||s->nonblocking)return loop_result147(result);
  lock_leave142(&network_lock147);
  sys8(W8_SYS_SLEEP,10,0,0,0,0);
 }
}
static HANDLE MS f_accept(HANDLE h,endpoint147 *addr,int *size){
 HANDLE accepted=f_socket(2,1,6);
 if(accepted==UINT64_MAX)return accepted;
 if(stream_operation147(h,LOOP_ACCEPT147,accepted,0,0)||(addr&&f_getpeername(accepted,addr,size))){
  unsigned error=f_GetLastError();f_closesocket(accepted);last8(error);return UINT64_MAX;
 }
 return accepted;
}
static int MS f_send(HANDLE h,const void *data,int n,int flags){
 if(n<0||flags)return loop_result_unlocked147(-10045);
 return stream_operation147(h,LOOP_SEND147,(uintptr_t)data,(unsigned)n,0);
}
static int MS f_recv(HANDLE h,void *data,int n,int flags){
 if(n<0||(flags&~2))return loop_result_unlocked147(-10045);
 return stream_operation147(h,LOOP_READ147,(uintptr_t)data,(unsigned)n,flags&2);
}
