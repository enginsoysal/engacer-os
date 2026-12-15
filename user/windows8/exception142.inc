/* Process-local vectored fault dispatch; structured unwinding is separate. */
typedef struct {uint64_t callback;unsigned generation,kind,live;} exception_handler142;
static exception_handler142 exception_handlers142[64];static unsigned exception_generation142;static uint64_t unhandled_filter142;static lock142 exception_lock142;
static void* add_exception_handler142(unsigned first,uint64_t callback,unsigned kind){
 if(!callback||sys8(W8_SYS_ACCESS,callback,1,5,0,0)){last8(87);return 0;}lock_enter142(&exception_lock142);unsigned at=0;while(at<64&&exception_handlers142[at].live)++at;
 if(at==64||exception_generation142>=0x7fffff){lock_leave142(&exception_lock142);last8(8);return 0;}
 /* Sequence is independent of the recycled storage slot. */
 unsigned generation=++exception_generation142;exception_handlers142[at]=(exception_handler142){callback,generation,kind|(first?4u:0u),1};lock_leave142(&exception_lock142);return (void*)(uintptr_t)(UINT64_C(0xa0000000)|((uint64_t)generation<<6)|at);
}
static unsigned remove_exception_handler142(void*handle,unsigned kind){
 uint64_t value=(uint64_t)(uintptr_t)handle;unsigned at=value&63,generation=(value&0x1fffffff)>>6;if((value&UINT64_C(0xffffffffe0000000))!=0xa0000000)return 0;
 lock_enter142(&exception_lock142);exception_handler142*h=exception_handlers142+at;unsigned valid=h->live&&(h->kind&3)==kind&&h->generation==generation;if(valid)h->live=0;lock_leave142(&exception_lock142);return valid;
}
static void* MS f_AddVectoredExceptionHandler(unsigned first,uint64_t callback){return add_exception_handler142(first,callback,1);}
static void* MS f_AddVectoredContinueHandler(unsigned first,uint64_t callback){return add_exception_handler142(first,callback,2);}
static unsigned MS f_RemoveVectoredExceptionHandler(void*handle){return remove_exception_handler142(handle,1);}
static unsigned MS f_RemoveVectoredContinueHandler(void*handle){return remove_exception_handler142(handle,2);}
static uint64_t MS f_SetUnhandledExceptionFilter(uint64_t callback){if(callback&&sys8(W8_SYS_ACCESS,callback,1,5,0,0)){last8(87);return 0;}lock_enter142(&exception_lock142);uint64_t old=unhandled_filter142;unhandled_filter142=callback;lock_leave142(&exception_lock142);return old;}
#ifdef ENGINE_M14
static int MS f_UnhandledExceptionFilter(w8_exception_pointers142 *pointers){
 if(!pointers||sys8(W8_SYS_ACCESS,(uintptr_t)pointers,sizeof(*pointers),1,0,0))return 0;
 lock_enter142(&exception_lock142);
 uint64_t filter=unhandled_filter142;
 lock_leave142(&exception_lock142);
 if(filter&&!sys8(W8_SYS_ACCESS,filter,1,5,0,0)){
  int result=((int(MS*)(w8_exception_pointers142*))(uintptr_t)filter)(pointers);
  if(result==-1||result==1)return result;
 }
 return 1;
}
#endif
static unsigned snapshot_exception_handlers142(unsigned kind,exception_handler142*out){
 unsigned count=0;lock_enter142(&exception_lock142);for(unsigned i=0;i<64;++i)if(exception_handlers142[i].live&&(exception_handlers142[i].kind&3)==kind)out[count++]=exception_handlers142[i];lock_leave142(&exception_lock142);
 for(unsigned i=1;i<count;++i){exception_handler142 value=out[i];unsigned j=i;while(j){exception_handler142 previous=out[j-1];unsigned before=(value.kind&4)?(!(previous.kind&4)||value.generation>previous.generation):(!(previous.kind&4)&&value.generation<previous.generation);if(!before)break;out[j]=previous;--j;}out[j]=value;}return count;
}
#ifdef ENGINE_M14
/* Only the local error report UI policy is supported. Preserve exit codes
 * for the loader and never imply support for upload or cloud reporting. */
static int MS f_WerGetFlags(HANDLE process,unsigned *flags){
 if(!flags||sys8(W8_SYS_ACCESS,(uintptr_t)flags,sizeof(*flags),2,0,0))return (int)0x80070057u;
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,process,W8_PROCESS_REPORT_FLAGS,0,0,0);
 if(result<0)return (int)(0x80070000u|(unsigned)-result);
 *flags=(unsigned)result;
 return 0;
}
static int MS f_WerSetFlags(unsigned flags){
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,UINT64_MAX,W8_PROCESS_REPORT_FLAGS,flags,1,0);
 return result<0?(int)(0x80070000u|(unsigned)-result):0;
}
static int MS f_SetProcessPriorityBoost(HANDLE process,int disabled){
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,process,W8_PROCESS_PRIORITY_BOOST,disabled!=0,1,0);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}
static int MS f_GetProcessPriorityBoost(HANDLE process,int *disabled){
 if(!disabled||sys8(W8_SYS_ACCESS,(uintptr_t)disabled,sizeof(*disabled),2,0,0)){last8(998);return 0;}
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,process,W8_PROCESS_PRIORITY_BOOST,0,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 *disabled=(int)result;
 return 1;
}
static lock142 crash_modules_lock1411;
static struct {char path[256];const void *context;} crash_modules1411[8];
static int crash_module_path1411(const WCHAR *name,char path[256]){
 if(!name||!nativepath8(name,path))return (int)0x80070057u;
 unsigned root=len8(job8->product_root),length=len8(path);
 if(!root||length<=root||memcmp(path,job8->product_root,root)||path[root]!='/')
  return (int)0x80070005u;
 return 0;
}
static int MS f_WerRegisterRuntimeExceptionModule(const WCHAR *name,const void *context){
 char path[256];
 int status=crash_module_path1411(name,path);
 if(status)return status;
 w8_file_info info;
 if(stat8(path,&info)||info.kind!=1)return (int)0x80070002u;
 lock_enter142(&crash_modules_lock1411);
 unsigned free_slot=8;
 for(unsigned i=0;i<8;++i){
  if(!crash_modules1411[i].path[0]){
   if(free_slot==8)free_slot=i;
  }else if(crash_modules1411[i].context==context&&!case8(crash_modules1411[i].path,path)){
   lock_leave142(&crash_modules_lock1411);
   return 0;
  }
 }
 if(free_slot<8){
  copy8(crash_modules1411[free_slot].path,path,256);
  crash_modules1411[free_slot].context=context;
 }
 lock_leave142(&crash_modules_lock1411);
 return free_slot<8?0:(int)0x8007000eu;
}
static int MS f_WerUnregisterRuntimeExceptionModule(const WCHAR *name,const void *context){
 char path[256];
 int status=crash_module_path1411(name,path);
 if(status)return status;
 lock_enter142(&crash_modules_lock1411);
 unsigned i=0;
 for(;i<8;++i){
  if(crash_modules1411[i].path[0]&&crash_modules1411[i].context==context&&
     !case8(crash_modules1411[i].path,path)){
   memset(crash_modules1411+i,0,sizeof(crash_modules1411[i]));
   break;
  }
 }
 lock_leave142(&crash_modules_lock1411);
 return i<8?0:(int)0x80070490u;
}
static void raise_text148(uint64_t);
static void exception_diagnostic148(const w8_exception_record142*record){
 print8("Unhandled exception code=");number8(record->code);print8(" flags=");number8(record->flags);print8(" parameters=");number8(record->count);print8("\n");
 lock_enter142(&crash_modules_lock1411);
 for(unsigned i=0;i<8;++i){
  const char *path=crash_modules1411[i].path;
  if(!path[0])continue;
  const char *leaf=path;
  for(;*path;++path)if(*path=='/')leaf=path+1;
  print8("Registered runtime crash module: ");print8(leaf);print8("\n");
 }
 lock_leave142(&crash_modules_lock1411);
 if((record->code==0xc06d007eu||record->code==0xc06d007fu)&&record->count==1){
  uint64_t info=record->arguments[0];if(!sys8(W8_SYS_ACCESS,info,72,1,0,0)&&*(uint32_t*)(uintptr_t)info==72){
   print8("Original delay-load DLL: ");raise_text148(*(uint64_t*)(uintptr_t)(info+24));print8(" symbol: ");
   if(*(uint32_t*)(uintptr_t)(info+32))raise_text148(*(uint64_t*)(uintptr_t)(info+40));else number8(*(uint32_t*)(uintptr_t)(info+40));
   print8(" error=");number8(*(uint32_t*)(uintptr_t)(info+64));print8("\n");
  }
 }
}
#endif
static NORETURN void exception_entry142(w8_exception_packet142*packet){
 exception_handler142 handlers[64];unsigned count=snapshot_exception_handlers142(1,handlers);int handled=0;
 for(unsigned i=0;i<count;++i){int result=((int(MS*)(w8_exception_pointers142*))(uintptr_t)handlers[i].callback)(&packet->pointers);if(result==-1){handled=1;break;}if(result!=0)break;}
 if(!handled)handled=packet->software148?pe8_software_dispatch148(&packet->record,&packet->context):pe8_exception_dispatch(&packet->record,&packet->context);
 if(!handled){lock_enter142(&exception_lock142);uint64_t filter=unhandled_filter142;lock_leave142(&exception_lock142);if(filter&&((int(MS*)(w8_exception_pointers142*))(uintptr_t)filter)(&packet->pointers)==-1)handled=1;}
 if(handled==2||(handled&&!(packet->record.flags&1))){count=snapshot_exception_handlers142(2,handlers);for(unsigned i=0;i<count;++i)((int(MS*)(w8_exception_pointers142*))(uintptr_t)handlers[i].callback)(&packet->pointers);sys8(W8_SYS_EXCEPTION_RETURN,(uint64_t)(uintptr_t)packet,0,0,0,0);exit8(0xc0000028u);}
#ifdef ENGINE_M14
 unsigned report_flags=0;
 if(f_WerGetFlags(UINT64_MAX,&report_flags)||!(report_flags&0x20u))exception_diagnostic148(&packet->record);
#endif
 print8("The Windows process ended after an unhandled native exception.\n");exit8(packet->record.code);
}
