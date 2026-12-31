/* Native anonymous pipes; kernel grants own buffering, inheritance and blocking. */
#include <engine/winpipe147.h>
static HANDLE std_handles147[3]={1,2,3};
typedef struct {uint32_t size,pad;uint64_t descriptor;uint32_t inherit,pad2;} pipe_security147;
static unsigned pipe_handle147(HANDLE h){return(h&WPIPE_TAG_MASK147)==WPIPE_TAG147;}
static int64_t pipe_api147(unsigned op,uint64_t a,uint64_t b,uint64_t c){int64_t result=(int64_t)sys8(W8_SYS_PIPE147,op,a,b,c,0);if(result<0)last8((unsigned)-result);return result;}
static int MS f_CreatePipe(HANDLE*read,HANDLE*write,pipe_security147*security,unsigned hint){if(!read||!write){last8(87);return 0;}*read=*write=0;if(security&&(security->size!=sizeof(*security)||security->descriptor)){last8(security->descriptor?50:87);return 0;}wpipe_pair147 pair={.hint=hint,.inherit=security&&security->inherit!=0};if(pipe_api147(WPIPE_CREATE147,(uint64_t)(uintptr_t)&pair,0,0)<0)return 0;*read=pair.read;*write=pair.write;last8(0);return 1;}
_Static_assert((WPIPE_TAG147>>62)!=1,"Pipe handles must not enter USB dispatch");
_Static_assert((W8_THREAD_DUP_TAG1411>>62)!=1,"Thread handles must not enter USB dispatch");
#ifdef ENGINE_M14
static int MS f_GetNamedPipeServerProcessId(HANDLE pipe,unsigned *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(998);return 0;}
 int64_t value=pipe_api147(WPIPE_NAMED_SERVER_PID36,pipe,0,0);
 if(value<0)return 0;
 *out=(unsigned)value;return 1;
}
#endif
static int MS f_DuplicateHandle(HANDLE source_process,HANDLE source,HANDLE target_process,HANDLE*out,unsigned access,int inherit,unsigned flags){if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(87);return 0;}*out=0;
#ifdef ENGINE_M14
 if((source&UINT64_C(0xfffffffff0000000))==W8_FILE_TAG143){
  if(source_process!=UINT64_MAX||target_process!=UINT64_MAX||flags!=2){last8(50);return 0;}
  int64_t token=(int64_t)sys8(W8_SYS_FILE_OP143,source,W8_FILE_DUPLICATE36,!!inherit,0,0);
  if(token<0){last8((unsigned)-token);return 0;}
  *out=(HANDLE)token;return 1;
 }
 if(source==UINT64_MAX||(source&W8_HANDLE_TAG_MASK)==W8_PROCESS_TAG){
  if(source_process!=UINT64_MAX||target_process!=UINT64_MAX||inherit){last8(50);return 0;}
  int64_t h=(int64_t)sys8(W8_SYS_PROCESSES148,source,W8_PROCESS_DUPLICATE36,access,flags,0);
  if(h<0){last8((unsigned)-h);return 0;}
  *out=(HANDLE)h;return 1;
 }
#endif
 if(source_process==UINT64_MAX&&target_process==UINT64_MAX&&!pipe_handle147(source)&&flags==2&&!inherit){
  int64_t result=(int64_t)sys8(W8_SYS_THREAD_ID,source,1,0,0,0);
  if(result<0){last8((unsigned)-result);return 0;}
  *out=(HANDLE)result;return 1;
 }
 if(source_process!=UINT64_MAX||target_process!=UINT64_MAX||!pipe_handle147(source)){last8(50);return 0;}if(flags&~2u){last8(50);return 0;}if(!(flags&2)&&(access&~0xc0000000u)){last8(87);return 0;}wpipe_duplicate147 request={.source=source,.inherit=inherit!=0,.flags=flags,.access=((access&0x80000000u)?1u:0u)|((access&0x40000000u)?2u:0u)};if(pipe_api147(WPIPE_DUPLICATE147,(uint64_t)(uintptr_t)&request,0,0)<0)return 0;*out=request.result;return 1;}
static int MS f_GetHandleInformation(HANDLE h,unsigned*out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(87);return 0;}
 int64_t value;
 if(pipe_handle147(h))value=pipe_api147(WPIPE_QUERY147,h,0,0);
 else value=(int64_t)sys8(W8_SYS_FILE_OP143,h,W8_FILE_GET_INHERIT1411,0,0,0);
 if(value<0){last8((unsigned)-value);return 0;}
 *out=(unsigned)value;return 1;
}
static int MS f_SetHandleInformation(HANDLE h,unsigned mask,unsigned flags){
 if(pipe_handle147(h))return pipe_api147(WPIPE_FLAGS147,h,mask,flags)>=0;
 if(mask&~1u){last8(87);return 0;}
 int64_t status=(int64_t)sys8(W8_SYS_FILE_OP143,h,
    mask?W8_FILE_SET_INHERIT1411:W8_FILE_GET_INHERIT1411,mask&flags,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
static int pipe_read147(HANDLE h,void*out,unsigned size,unsigned*got){unsigned n=size>4096?4096:size;int64_t result=pipe_api147(WPIPE_READ147,h,(uint64_t)(uintptr_t)out,n);if(result<0)return 0;*got=(unsigned)result;if((uint64_t)result>>32){last8(234);return 0;}return 1;}
static int pipe_write147(HANDLE h,const void*data,unsigned size,unsigned*written){unsigned at=0;do{unsigned n=size-at;if(n>4096)n=4096;int64_t result=pipe_api147(WPIPE_WRITE147,h,(uint64_t)(uintptr_t)data+at,n);if(result<0){*written=at;return 0;}if(n&&!result){*written=at;last8(29);return 0;}at+=(unsigned)result;}while(at<size);*written=at;return 1;}
static int MS f_SetStdHandle(int32_t which,HANDLE value){unsigned at=which==-10?0:which==-11?1:which==-12?2:3;if(at==3){last8(87);return 0;}__atomic_store_n(std_handles147+at,value,__ATOMIC_RELEASE);return 1;}
static unsigned MS f_GetFileType(HANDLE h){
#ifdef ENGINE_M14
 if(serial_handle36(h))return serial_control36(h,8,0)?2:0;
#endif
if(console_slot1411(h)>=0)return 2;if(pipe_handle147(h))return pipe_api147(WPIPE_QUERY147,h,0,0)<0?0:3;int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,h,4,0,0,0);if(result<0){last8((unsigned)-result);return 0;}return 1;}
static int MS f_PeekNamedPipe(HANDLE handle,void *buffer,unsigned bytes,
                              unsigned *read,unsigned *available,unsigned *left){
 if((read&&sys8(W8_SYS_ACCESS,(uintptr_t)read,sizeof(*read),2,0,0))||
    (available&&sys8(W8_SYS_ACCESS,(uintptr_t)available,sizeof(*available),2,0,0))||
    (left&&sys8(W8_SYS_ACCESS,(uintptr_t)left,sizeof(*left),2,0,0))){
  last8(998);return 0;
 }
 int64_t result=pipe_api147(WPIPE_PEEK1411,handle,(uintptr_t)buffer,bytes);
 if(result<0)return 0;
 if(read)*read=(unsigned)result;
 if(available)*available=(unsigned)(((uint64_t)result>>32)&0xffff);
 if(left)*left=(unsigned)((uint64_t)result>>48);
 return 1;
}

static int MS f_SetNamedPipeHandleState(HANDLE handle,const unsigned *mode,
                                        const unsigned *maximum,const unsigned *timeout){
 if(maximum||timeout){last8(50);return 0;}
 if(!mode){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)mode,sizeof(*mode),1,0,0)){last8(998);return 0;}
 return pipe_api147(WPIPE_NAMED_MODE1411,handle,*mode,0)>=0;
}

static int MS f_TransactNamedPipe(HANDLE handle,const void *input,unsigned input_bytes,
                                  void *output,unsigned output_bytes,unsigned *read,void *overlapped){
 if(overlapped){last8(50);return 0;}
 if(!read){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)read,sizeof(*read),2,0,0)||
    (input_bytes&&sys8(W8_SYS_ACCESS,(uintptr_t)input,input_bytes,1,0,0))||
    (output_bytes&&sys8(W8_SYS_ACCESS,(uintptr_t)output,output_bytes,2,0,0))){
  last8(998);return 0;
 }
 *read=0;
 if(pipe_api147(WPIPE_NAMED_TRANSACTION_CHECK1411,handle,0,0)<0)return 0;
 unsigned written;
 if(!pipe_write147(handle,input,input_bytes,&written))return 0;
 return pipe_read147(handle,output,output_bytes,read);
}

static unsigned MS f_GetPriorityClass(HANDLE process){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,W8_PROCESS_CLASS36,0,0,0);
 if(status<0){last8((unsigned)-status);return 0;}return (unsigned)status;
}
static int MS f_SetPriorityClass(HANDLE process,unsigned value){
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,process,W8_PROCESS_CLASS36,value,1,0);
 if(status<0){last8((unsigned)-status);return 0;}return 1;
}
