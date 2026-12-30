/* The i386 gate uses the actual i386 stack argument block, not the Win64
 * syscall register convention. Only known immutable stub return PCs enter. */
static unsigned pe32_error1410(unsigned error,uint32_t result){
 spaces142[active_space142]->compat_error[current142]=error;
 return result;
}
#include "pe32_memory22.inc"
#include "pe32_profile36.inc"
#include "pe32_protect36.inc"
#include "pe32_heap36.inc"
#include "pe32_bstr36.inc"
static uint32_t pe32_write1410(const uint32_t *args){
 uint32_t output=args[3],done=0;
 if(!output||args[4])return pe32_error1410(87,0);
 if(!user_access142(output,sizeof(done),2))return pe32_error1410(998,0);
 if(user8(output,&done,sizeof(done),1))return pe32_error1410(998,0);
 if(args[2]&&!user_access142(args[1],args[2],1))return pe32_error1410(998,0);
 unsigned console=args[0]==2||args[0]==3;
 int file=console?-1:file_handle143(args[0]);
 if(!console&&file<0)return pe32_error1410(6,0);
 while(done<args[2]){
  unsigned bytes=args[2]-done;
  if(bytes>4096)bytes=4096;
  if(console){
   if(user8(args[1]+done,io8,bytes,0))return pe32_error1410(998,0);
   output8((const char*)io8,bytes);
  }else{
   int64_t written=file_write143((unsigned)file,args[1]+done,bytes);
   if(written<0)return pe32_error1410((unsigned)-written,0);
   bytes=(unsigned)written;
   if(!bytes)break;
  }
  done+=bytes;
  if(user8(output,&done,sizeof(done),1))return pe32_error1410(998,0);
 }
 return 1;
}
static uint32_t pe32_create_file1410(const uint32_t *args,unsigned ansi){
 unsigned access=args[1],share=args[2],creation=args[4],flags=args[5];
 if(args[3]||args[6]||(flags&~0x1c0001a7u))return pe32_error1410(50,UINT32_MAX);
 if(access&~0xc0010180u||share&~7u)return pe32_error1410(87,UINT32_MAX);
 unsigned grant=((access&0x80000000u)?9u:0u)|((access&0x40000000u)?18u:0u)|
                ((access&0x10000u)||(flags&0x04000000u)?4u:0u)|((access&0x80u)?8u:0u)|((access&0x100u)?16u:0u);
 w8_path_result143 path;
 int64_t status=ansi?path_ansi26(args[0],&path):path_user_resolve1410(args[0],0,&path,0);
 if(status)return pe32_error1410((unsigned)-status,UINT32_MAX);
 unsigned existed=find8(path.native)!=0;
 status=file_open143(path.native,grant,share,creation,flags&0x040001a7u,0);
 if(status<0)return pe32_error1410((unsigned)-status,UINT32_MAX);
 return pe32_error1410(existed&&(creation==2||creation==4)?183:0,
                       (uint32_t)file_token143((unsigned)status));
}

static uint32_t pe32_read1410(const uint32_t *args){
 uint32_t output=args[3],done=0;
 if(!output||args[4])return pe32_error1410(87,0);
 if(!user_access142(output,sizeof(done),2))return pe32_error1410(998,0);
 if(user8(output,&done,sizeof(done),1))return pe32_error1410(998,0);
 if(args[2]&&!user_access142(args[1],args[2],2))return pe32_error1410(998,0);
 int file=file_handle143(args[0]);
 if(file<0)return pe32_error1410(6,0);
 while(done<args[2]){
  unsigned requested=args[2]-done;
  if(requested>4096)requested=4096;
  int64_t count=file_read143((unsigned)file,args[1]+done,requested);
  if(count<0)return pe32_error1410((unsigned)-count,0);
  done+=(uint32_t)count;
  if(user8(output,&done,sizeof(done),1))return pe32_error1410(998,0);
  if((unsigned)count<requested)break;
 }
 return 1;
}

static uint32_t pe32_registry1410(unsigned api,const uint32_t *args){
 w8_registry_request143 request={.root=args[0],.name=args[1]};
 w8_registry_result143 result={0};
 int64_t status;
 switch(api){
 case X86_REG_OPEN1410:case X86_REG_CREATE1410:{
  unsigned create=api==X86_REG_CREATE1410;
  uint32_t handle=args[create?7:4],disposition=create?args[8]:0;
  if(args[2]||(create&&(args[3]||args[4]||args[6]))||!handle)return 87;
  unsigned zero=0;
  if(user8(handle,&zero,sizeof(zero),1)||
     (disposition&&user8(disposition,&zero,sizeof(zero),1)))return 998;
  request.access=args[create?5:3];
  status=registry_request1410(create?2:1,request,&result);
  if(status)return (uint32_t)-status;
  uint32_t value=(uint32_t)result.handle;
  if(user8(handle,&value,sizeof(value),1)||
     (disposition&&user8(disposition,&result.disposition,sizeof(result.disposition),1))){
   (void)registry_close143(result.handle);return 998;
  }
  return 0;
 }
 case X86_REG_QUERY1410:
  if(args[2]||(args[4]&&!args[5]))return 87;
  if(args[5]&&user8(args[5],&request.bytes,sizeof(request.bytes),0))return 998;
  request.data=args[4];status=registry_request1410(4,request,&result);
  if(status&&status!=-234)return (uint32_t)-status;
  if((args[3]&&user8(args[3],&result.type,sizeof(result.type),1))||
     (args[5]&&user8(args[5],&result.bytes,sizeof(result.bytes),1)))return 998;
  return (uint32_t)-status;
 case X86_REG_SET1410:
  if(args[2])return 87;
  request.type=args[3];request.data=args[4];request.bytes=args[5];
  return (uint32_t)-registry_request1410(3,request,0);
 case X86_DELKEY36:
  if(!request.name)return 87;
  return (uint32_t)-registry_request1410(10,request,0);
 case X86_ENUMKEY36:case X86_ENUMVALUE36:case X86_DELVALUE36:{
  unsigned values=api==X86_ENUMVALUE36,remove=api==X86_DELVALUE36;
  if(!remove){
   request.index=args[1];request.name=0;request.name_output=args[2];
   if(values){
    if(!args[3]||args[4]||(args[6]&&!args[7]))return 87;
    request.data=args[6];
    if(user8(args[3],&request.name_capacity,4,0)||
       (args[7]&&user8(args[7],&request.bytes,4,0)))return 998;
   }else request.name_capacity=args[3];
  }
  /* Predefined roots need the same temporary view as the 64-bit API.
   * For all other handles keep the caller's original access mask. */
  unsigned predefined=args[0]==0x80000001u||args[0]==0x80000002u;
  if(predefined){
   w8_registry_request143 open={.root=request.root,.access=remove?2u:values?1u:8u};
   w8_registry_result143 view={0};
   status=registry_request1410(1,open,&view);
   if(status)return (uint32_t)-status;
   request.root=view.handle;
  }
  status=registry_request1410(remove?6:values?7:9,request,&result);
  if(predefined)(void)registry_close143(request.root);
  if(values&&(!status||status==-234)){
   if(user8(args[3],&result.name_units,4,1)||
      (args[5]&&user8(args[5],&result.type,4,1))||
      (args[7]&&user8(args[7],&result.bytes,4,1)))return 998;
  }
  return (uint32_t)-status;
 }
 case X86_REG_CLOSE1410:return (uint32_t)-registry_request1410(5,request,0);
 default:return 50;
 }
}

#include "pe32_exception1410.inc"
#include "pe32_threads24.inc"
#include "pe32_dll25.inc"
#include "pe32_modname36.inc"
#include "pe32_message36.inc"
#include "pe32_console26.inc"
#include "pe32_process27.inc"
#include "pe32_cwd36.inc"
#include "pe32_find36.inc"
#include <engine/winsignal36.h>
#include <engine/winatomic36.h>
#include "pe32_bytes36.inc"
#include "pe32_strings36.inc"
#include "pe32_wide36.inc"
#include "pe32_copystr36.inc"
#include "pe32_event36.inc"
#include "pe32_mapping36.inc"
#include "pe32_pipe28.inc"
#include "pe32_error36.inc"
#include <engine/wincontrol36.h>
#include "pe32_shared36.inc"
#include "pe32_paths36.inc"
#include "pe32_folders36.inc"
#include "pe32_text36.inc"
#include "pe32_filetime36.inc"
#include "pe32_critical36.inc"
#include "activate36.inc"
#include <engine/windows/guid.h>
static uint32_t pe32_iid36(const uint32_t*a){
 uint16_t text[39];unsigned n=0;uint8_t out[16];
 if(!a[1]||!user_access142(a[1],16,2))return 0x80070057u;
 if(a[0])for(;n<39;++n){
  if(user8((uint64_t)a[0]+2*n,text+n,2,0))return 0x80070057u;
  if(!text[n])break;
 }
 unsigned status=win_iid36(a[0]?text:0,n,out);
 if(status)return status;
 return user8(a[1],out,16,1)?0x80070057u:0;
}
#include <engine/apartment36.h>
static uint32_t apartment_call36(unsigned api,const uint32_t*a){
 /* create24 clears the complete thread record before reusing a slot. */
 thread142*t=threads142+current142;
 if(api==X86_CO_END36||api==X86_OLE_END36){
  if(api==X86_OLE_END36){
   if(!t->ole_refs36)return 0;
   --t->ole_refs36;
  }
  if(t->apartment_refs36&&!--t->apartment_refs36){
   t->apartment_model36=0;t->ole_refs36=0;
  }
  return 0;
 }
 unsigned flags=api==X86_CO_INITEX36?a[1]:2;
 unsigned status=apartment_admit36(a[0],flags,t->apartment_refs36,t->apartment_model36);
 if(status>1)return status;
 if(api==X86_OLE_INIT36&&t->ole_refs36==UINT32_MAX)return 0x8007000eu;
 t->apartment_model36=flags&2;
 ++t->apartment_refs36;
 if(api==X86_OLE_INIT36)++t->ole_refs36;
 return status;
}
static uint32_t dispatch_pe321410(trap_frame *frame){
 if(frame->cs!=0x3b||!app_context_current1410(spaces142[active_space142])){
  finish8(0xc0000005u);return 0;
 }
 if((uint32_t)frame->rax==0x14100100u&&frame->rip==PE32_SEH36+7){
  spaces142[active_space142]->compat_exception[current142]=0;
  return 0;
 }
 if((uint32_t)frame->rax==PE32_EXCEPTION_RESUME1410&&
    frame->rip==PE32_EXCEPTION_RETURN1410+10u){
  uint32_t disposition;
  if(frame->rsp>UINT32_MAX-4||user8(frame->rsp+4,&disposition,sizeof(disposition),0)){
   finish8(0xc0000005u);return 0;
  }
  return pe32_finish_filter1410(frame,disposition);
 }
 if((uint32_t)frame->rax==X86_RESUME25&&frame->rip==PE32_DLL_RETURN25+10u){
  uint32_t result;
  if(frame->rsp>UINT32_MAX-4||user8(frame->rsp+4,&result,4,0)){finish8(0xc0000005u);return 0;}
  return pe32_dll25(frame,X86_RESUME25,&result);
 }
 uint32_t api=(uint32_t)frame->rax-PE32_GATE_FIRST1410;
 if(api>=EXT_FIRST36){
  if(api<EXT_SELECTOR36||api>=EXT_SELECTOR36+256u){finish8(0xc000001du);return 0;}
  api=EXT_FIRST36+api-EXT_SELECTOR36;
 }
 if(api>=sizeof(pe32_kernel1410)/sizeof(*pe32_kernel1410)||
    (frame->rip!=gate_address36(api)+7u&&
     (api!=X86_EXIT_THREAD24||frame->rip!=PE32_THREAD_RETURN24+10u)&&
     (api!=X86_EXIT1410||frame->rip!=PE32_EXIT_RETURN1410+10u))){
  finish8(0xc000001du);return 0;
 }
 uint32_t args[10]={0};
 unsigned count=pe32_kernel1410[api].arguments;
 if(frame->rsp>UINT32_MAX-4||count>sizeof(args)/sizeof(*args)||
    (count&&user8(frame->rsp+4,args,count*sizeof(*args),0)))return pe32_error1410(998,0);
 if(spaces142[active_space142]->seal_mask36){
  /* Compress consecutive identical calls within this process. No change
   * to dispatch. A crash can leave the final repeated run incomplete. */
  private_space142 *space=spaces142[active_space142];
  if(api==X86_CREATE_FILE1410||api==X86_CREATE_A26){
   serial_text("PE32_OPEN36 access=");serial_hex(args[1]);
   serial_text(" share=");serial_hex(args[2]);serial_text(" security=");serial_hex(!!args[3]);
   serial_text(" create=");serial_hex(args[4]);serial_text(" flags=");serial_hex(args[5]);
   serial_text(" template=");serial_hex(!!args[6]);serial_text("\n");
  }
  if(api==X86_SETATTR36||api==X86_SETATTR_A36){
   serial_text("PE32_ATTRIBUTES36 flags=");serial_hex(args[1]);serial_text("\n");
  }
  if(space->trace_api36!=api||space->trace_count36==UINT32_MAX){
   if(space->trace_count36>8){
    serial_text("PE32_REPEAT36 pid=");serial_hex(input8.process_id);
    serial_text(" api=");serial_text(pe32_kernel1410[space->trace_api36].name);
    serial_text(" additional=");serial_hex(space->trace_count36-8);serial_text("\n");
   }
   space->trace_api36=api;space->trace_count36=0;
  }
  if(++space->trace_count36<=8){
   serial_text("PE32_CALL36 pid=");serial_hex(input8.process_id);
   serial_text(" api=");serial_text(pe32_kernel1410[api].name);serial_text("\n");
  }
 }
 if(api==X86_PIPE28||api==X86_GET_FLAGS28||api==X86_SET_FLAGS28||
    ((api==X86_READ1410||api==X86_WRITE1410||api==X86_CLOSE_HANDLE1410)&&
     (args[0]>>30)==3))return pe32_pipe28(frame,api,args);
 if(api==X86_CREATE_PROCESS27||api==X86_PROCESS_A36)return pe32_spawn27(args,api==X86_PROCESS_A36);
 if(api>=X86_SCALE36&&api<=X86_SYSWINA36)return pe32_shared36(api,args);
 if((api>=X86_MKDIR36&&api<=X86_MOVEEX36)||(api>=X86_GETATTR_A36&&api<=X86_MOVEEX_A36))return pe32_path_op36(api,args);
 if(api==X86_MODNAME_W36||api==X86_MODNAME_A36)return pe32_modname36(args,api==X86_MODNAME_W36);
 if(api==X86_LOCAL_ALLOC36)return local_alloc36(args[0],args[1]);
 if(api==X86_LOCAL_FREE36)return local_free36(args[0]);
 if(api==X86_FORMAT_W36||api==X86_FORMAT_A36){
  if(spaces142[active_space142]->seal_mask36){
   serial_text("PE32_MESSAGE36 flags=");serial_hex(args[0]);
   serial_text(" code=");serial_hex(args[2]);serial_text("\n");
  }
  return pe32_message36(args,api==X86_FORMAT_W36);
 }
 if(api==X86_MODULE_W36||api==X86_MODULE_A36)return pe32_module_handle36(args[0],api==X86_MODULE_W36);
 if(api>=X86_VINIT36&&api<=X86_VCOPY36)return pe32_variant36(api,args);
 if(api>=X86_BSTR36&&api<=X86_BSTR_BSIZE36)return pe32_bstr36(api,args);
 if(api==X86_DEFAULT_DIRS36){
  uint32_t flags=args[0];
  if(!flags||(flags&~0x1e00u))return pe32_error1410(87,0);
  spaces142[active_space142]->search_flags36=(flags&0x1000)?0xe00:flags;
  return 1;
 }
 if(api==X86_DLL_DIR36){
  private_space142 *space=spaces142[active_space142];
  uint16_t first=0;
  if(args[0]&&user8(args[0],&first,2,0))return pe32_error1410(998,0);
  if(!first){
   if(space->search_dir36)space->search_dir36[0]=0;
   return 1;
  }
  w8_path_result143 path;
  int64_t status=path_user_resolve1410(args[0],0,&path,0);
  if(status)return pe32_error1410((unsigned)-status,0);
  if(!input8.product_root[0]||!prefix8(path.native,input8.product_root))return pe32_error1410(5,0);
  const v6_entry *entry=find8(path.native);
  if(!entry||entry->kind!=2)return pe32_error1410(3,0);
  if(!space->search_dir36)space->search_dir36=(char*)(uintptr_t)allocate8();
  if(!space->search_dir36)return pe32_error1410(8,0);
  copy8(space->search_dir36,path.native,256);
  return 1;
 }
 if(api==X86_FIRST_STREAM36||api==X86_NEXT_STREAM36)return pe32_find36(api,args);
 if(api>=X86_FIND_A36&&api<=X86_FIND_CLOSE36)return pe32_find36(api,args);
 if(api==X86_EOF36){
  int slot=file_handle143(args[0]);
  if(slot<0)return pe32_error1410(6,0);
  unsigned error=file_end36(files8+slot);
  return error?pe32_error1410(error,0):1;
 }
 if(api==X86_AFFINITY36){
  uint64_t handle=UINT64_MAX;
  if(args[0]!=UINT32_MAX){
   if((args[0]>>29)!=1)return pe32_error1410(6,0);
   handle=W8_PROCESS_TAG|(args[0]&(PROCESS_TAG27-1));
  }
  int64_t status=affinity36(handle,args[1],args[2],4);
  return status?pe32_error1410((unsigned)-status,0):1;
 }
 if(api==X86_INFO36||api==X86_NATIVE_INFO36){
  int64_t status=processor_info36(args[0],1,api==X86_NATIVE_INFO36);
  return status?pe32_error1410((unsigned)-status,0):0;
 }
 if(api==X86_FILE_INFO36){
  int slot=file_handle143(args[0]);
  if(slot<0)return pe32_error1410(6,0);
  int64_t status=file_handle_info36(file_objects143[files8[slot].object],args[1]);
  return status?pe32_error1410((unsigned)-status,0):1;
 }
 if(api==X86_SLEEP36){
  threads142[current142].alertable=0;
  sleep_thread36(frame,args[0],0,0);
  return 0;
 }
 if(api==X86_VERSION_A36||api==X86_VERSION_W36){
  uint32_t fields[71];
  unsigned size=api==X86_VERSION_A36?148:276;
  if(!args[0]||user8(args[0],fields,4,0))return pe32_error1410(87,0);
  unsigned bytes=fields[0];
  if((bytes!=size&&bytes!=size+8)||!user_access142(args[0],bytes,2))
   return pe32_error1410(87,0);
  version_profile148(fields,bytes,size+8);
  return user8(args[0],fields,bytes,1)?pe32_error1410(87,0):1;
 }
 if((api>=X86_SECTION_A36&&api<=X86_UNVIEW36)||
    (api==X86_CLOSE_HANDLE1410&&(args[0]>>28)==9))return section36(api,args);
 if(api==X86_RAISE36)return pe32_raise36(frame,args);
 if(api>=X86_EXCHANGE36&&api<=X86_DECREMENT36){
  uint64_t address=args[0];
  if((address&3)||!user_access142(address,4,2)){finish8(0xc0000005u);return 0;}
  uint64_t *entry=pte8(address,0);
  if(!(*entry&1)&&commit141(address,1,0)){finish8(0xc0000005u);return 0;}
  if((*entry&7)!=7){finish8(0xc0000005u);return 0;}
  if(*entry&WRITE_WATCH1411)*entry|=PAGE_DIRTY1411;
  volatile uint32_t *p=(void*)(uintptr_t)((*entry&UINT64_C(0x000ffffffffff000))+(address&4095));
  switch(api){
  case X86_EXCHANGE36:return exchange36(p,args[1]);
  case X86_COMPAREEXCHANGE36:return compare_exchange36(p,args[1],args[2]);
  case X86_EXCHANGEADD36:return exchange_add36(p,args[1]);
  case X86_INCREMENT36:return increment36(p);
  case X86_DECREMENT36:return decrement36(p);
  }
 }
 if(api==X86_START_A36||api==X86_START_W36){
  /* Both STARTUPINFO layouts use 17 DWORDs on i386. The supported
   * launch policy has no desktop, title or reserved string pointers. */
  uint32_t startup[17]={sizeof(startup)};
  startup[11]=input8.startup_flags147;
  for(unsigned i=0;i<3;++i)
   startup[14+i]=(startup[11]&0x100u)?(uint32_t)input8.std_handles147[i]:i+1;
  if(!user_access142(args[0],sizeof(startup),2)||user8(args[0],startup,sizeof(startup),1))
   return pe32_error1410(998,0);
  return 0;
 }
 if(api>=X86_COPY36&&api<=X86_COMPARE36)return pe32_bytes36(api,args);
 if(api==X86_THROW36)return pe32_throw36(frame,args);
 if(api>=X86_STRLEN36&&api<=X86_STRSTR36)return pe32_strings36(api,args);
 if(api>=X86_CRT_WCSLEN36&&api<=X86_CRT_WCSSTR36)return pe32_wide36(api,args);
 if(api>=X86_CRT_STRCPY36&&api<=X86_CRT_WCSCAT36)return pe32_copystr36(api,args);
 if(api==X86_TYPE_DTOR36){
  /* MS i386 thiscall supplies the descriptor in ECX. The name cache is
   * the second pointer. Neither the vtable nor the raw name is owned. */
  uint64_t slot=(uint64_t)(uint32_t)frame->rcx+4;
  uint32_t cached,empty=0;
  if(user8(slot,&cached,4,0)){finish8(0xc0000005u);return 0;}
  if(!cached)return 0;
  if(user8(slot,&empty,4,1)){finish8(0xc0000005u);return 0;}
  return crt_free36(cached);
 }
 if(api==X86_SIGNAL36||api==X86_XCPT36){
  uint32_t *actions=spaces142[active_space142]->compat_signals36[current142];
  unsigned subtype=0,sig=api==X86_SIGNAL36?args[0]:signal_class36(args[0],&subtype);
  unsigned slot=signal_slot36(sig);
  if(api==X86_SIGNAL36){
   if(slot>=3||(args[1]>1&&!pe32_executable1410(args[1])))return pe32_error1410(87,UINT32_MAX);
   uint32_t old=actions[slot];actions[slot]=args[1];return old;
  }
  if(slot>=3||!actions[slot])return 0;
  if(actions[slot]==1)return UINT32_MAX;
  uint32_t handler=actions[slot];
  actions[slot]=0;
  uint32_t back=PE32_SEH36+(uint32_t)((uintptr_t)seh36_signal_return-(uintptr_t)seh36_begin);
  uint32_t call[4]={back,sig,subtype,0};
  if(frame->rsp<16||!pe32_executable1410(handler)||user8(frame->rsp-16,call,sizeof(call),1)){
   finish8(0xc0000005u);return 0;
  }
  frame->rsp-=16;frame->rip=handler;return 0;
 }
 if(api==X86_ONEXIT36||api==X86_CEXIT36||api==X86_NORMAL_EXIT36){
  private_space142 *space=spaces142[active_space142];
  if(api==X86_ONEXIT36){
   if(space->exit_count36>=64||!pe32_executable1410(args[0]))return 0;
   space->exit_callbacks36[space->exit_count36++]=args[0];
   return args[0];
  }
  if(space->exit_count36){
   /* Pop before entering the callback. A new registration made by the
    * callback becomes the next item. Return to this same immutable gate
    * with the original arguments and the original aligned stack. */
   uint32_t fn=space->exit_callbacks36[--space->exit_count36];
   uint32_t back=PE32_SEH36+(uint32_t)((uintptr_t)crt36_callback_return-(uintptr_t)seh36_begin);
   uint32_t call[4]={back,0,0,(uint32_t)frame->rip-7};
   if(frame->rsp<16||!pe32_executable1410(fn)||user8(frame->rsp-16,call,sizeof(call),1)){
    finish8(0xc0000005u);return 0;
   }
   frame->rsp-=16;frame->rip=fn;return 0;
  }
  if(api==X86_NORMAL_EXIT36)finish8(args[0]);
  return 0;
 }
 if(api==X86_CONTROLFP36)return fp_control36(args[0],args[1],1);
 if(api==X86_APP_TYPE36){spaces142[active_space142]->crt_type36=args[0];return 0;}
 if(api==X86_ERROR_MODE36){
  private_space142 *space=spaces142[active_space142];
  unsigned old=space->crt_error_mode36;
  if(args[0]>3){
   uint32_t invalid=22;
   user8(threads142[current142].teb+512,&invalid,4,1);
   return UINT32_MAX;
  }
  if(args[0]!=3)space->crt_error_mode36=args[0];
  return old;
 }
 if(api==X86_PURE36)return pe32_amsg36(frame,25);
 if(api==X86_AMSG36)return pe32_amsg36(frame,args[0]);
 if(api==X86_COMMODE36)return PE32_COMMODE36;
 if(api==X86_FMODE36)return PE32_FMODE36;
 if(api==X86_ENV_PTR36)return ARGS_PAGE36;
 if(api==X86_MAINARGS36){
  if(args[3])return pe32_error1410(50,UINT32_MAX);
  uint32_t argc,argv=ARGS_PAGE36+8,env=ARGS_PAGE36+4096;
  if(!user_access142(args[0],4,2)||!user_access142(args[1],4,2)||!user_access142(args[2],4,2)||
     user8(ARGS_PAGE36+4,&argc,4,0)||user8(args[0],&argc,4,1)||
     user8(args[1],&argv,4,1)||user8(args[2],&env,4,1))return pe32_error1410(998,UINT32_MAX);
  return 0;
 }
 if((api>=X86_OPEN_TOKEN36&&api<=X86_ADJUST36)||
    (api==X86_CLOSE_HANDLE1410&&(args[0]>>28)==3))return pe32_profile36(api,args);
 if(api==X86_SET_DACL36||api==X86_GET_DACL36){
  if(args[1]!=4)return pe32_error1410(50,0);
  unsigned error=file_security36(api==X86_SET_DACL36,args[0],args[2],args[3],args[4],1);
  return error?pe32_error1410(error,0):1;
 }
 if(api>=X86_PIDL36&&api<=X86_TASK_ALLOC36)return pe32_folder36(api,args);
 /* Process state is shared by the process threads, copied at child
  * creation and discarded together with the private address space. */
 if(api==X86_UILANG36)return windows_ui_language36;
 if(api==X86_SERVICE_QUERY36){
  _Static_assert(sizeof(w8_service_status1411)==28,"Win32 service status");
  if(!input8.product_root[0])return (uint32_t)-5;
  if(!args[0]&&!args[1])return 1;
  if(!args[0]||!args[1])return (uint32_t)-87;
  return (uint32_t)process_service_status1411(args[0],args[1]);
 }
 if(api==X86_BUFFER36)return user_access142(args[0],args[1],args[2]);
 if(api==X86_IMAGE_SIZE36){
  /* Read the loader's extent, never an address or size supplied by a DLL header. */
  loader25 *loader=spaces142[active_space142]->dll25;
  if(loader&&args[0])for(unsigned i=0;i<DLL_COUNT25;++i){
   const module25 *m=&loader->modules[i];
   if(m->base==args[0]&&m->path[0])return m->image.bytes;
  }
  return 0;
 }
 if(api==X86_OPEN_PROCESS36){
  int64_t h=open_process148(args[2],args[0],args[1]!=0);
  return h<0?pe32_error1410((unsigned)-h,0):PROCESS_TAG27|((unsigned)h&(PROCESS_TAG27-1));
 }
 if(api==X86_DUP_HANDLE36)return duplicate_handle36(args);
 if(api==X86_WOW36||api==X86_MACHINE36||api==X86_TERMINATE36){
  uint32_t token=args[0];
  if(token!=UINT32_MAX&&(token>>29)!=1)return pe32_error1410(6,0);
  uint64_t handle=token==UINT32_MAX?UINT64_MAX:W8_PROCESS_TAG|(token&(PROCESS_TAG27-1));
  if(api==X86_TERMINATE36){
   int64_t status=terminate_process142(handle,args[1]);
   return status<0?pe32_error1410(status==-1?6:(unsigned)-status,0):1;
  }
  unsigned pair=api==X86_MACHINE36;
  int64_t status=process_machine36(handle,args[1],pair?args[2]:0,pair);
  return status<0?pe32_error1410((unsigned)-status,0):1;
 }
 if(api==X86_ADMIN36){
  int64_t groups=profile_groups36();
  if(groups<0)return pe32_error1410((unsigned)-groups,0);
  return w8_builtin_member36((unsigned)groups,544);
 }
 if(api==X86_ENV_BLOCK36)return pe32_env_block36(args[0],args[1]);
 if(api==X86_GETMODE36)return __atomic_load_n(&input8.error_mode148,__ATOMIC_ACQUIRE);
 if(api==X86_SETMODE36){
  if(args[0]&~0x8007u)return pe32_error1410(87,0);
  return __atomic_exchange_n(&input8.error_mode148,args[0]&~4u,__ATOMIC_ACQ_REL);
 }
 if(api==X86_COPYFILE36)return pe32_copyfile36(args);
 if(api==X86_DISKFREE36)return pe32_diskfree36(args);
 if(api==X86_FULLPATH36)return pe32_full_path36(args);
 if(api==X86_UI36){
  if(args[0]==WUI_LAST_POPUP36){
   uint64_t target=args[1]|((uint64_t)args[2]<<32);
   int64_t rc=ui_syscall144(WUI_LAST_POPUP36,target,0,0,0,frame);
   if(rc<0)return pe32_error1410((unsigned)-rc,0);
   return user8(args[3],&rc,sizeof(rc),1)?pe32_error1410(998,0):1;
  }
  if(args[0]==WUI_FOREGROUND148){
   if(args[3])return pe32_error1410(87,0);
   uint64_t target=args[1]|((uint64_t)args[2]<<32);
   int64_t rc=ui_syscall144(WUI_FOREGROUND148,target,0,0,0,frame);
   return rc<0?pe32_error1410((unsigned)-rc,0):(uint32_t)rc;
  }
  if(args[0]==WUI_TIMER144||args[0]==WUI_EXIT_REQUEST36){
   uint64_t id=args[1]|((uint64_t)args[2]<<32);
   int64_t rc=args[0]==WUI_TIMER144?
    ui_syscall144(WUI_TIMER144,id,args[3],0,0,frame):
    ui_syscall144(WUI_EXIT_REQUEST36,args[1],0,args[2],0,frame);
   return rc<0?pe32_error1410((unsigned)-rc,0):(uint32_t)rc;
  }
  if(args[0]==WUI_CURSOR144){
   if(args[2]||args[3])return pe32_error1410(87,0);
   int64_t previous=ui_syscall144(WUI_CURSOR144,args[1],0,0,0,frame);
   if(previous<0)return pe32_error1410((unsigned)-previous,0);
   return (uint32_t)previous;
  }
  if(args[0]==WUI_CLIPBOARD146){
   struct {uint64_t pointer,argument;int64_t result;} r;
   if(args[2]||user8(args[3],&r,sizeof(r),0))return pe32_error1410(998,0);
   if(args[1]!=WCLIP_OPEN146&&r.pointer>UINT32_MAX)return pe32_error1410(998,0);
   r.result=ui_syscall144(WUI_CLIPBOARD146,args[1],r.pointer,r.argument,0,frame);
   return user8(args[3],&r,sizeof(r),1)?pe32_error1410(998,0):1;
  }
  if(args[0]==WUI_GETFOCUS36){
   if(args[1]||args[2])return pe32_error1410(87,0);
   int64_t rc=ui_syscall144(WUI_FOCUS144,0,0,1,0,frame);
   if(rc<0)return pe32_error1410((unsigned)-rc,0);
   return user8(args[3],&rc,sizeof(rc),1)?pe32_error1410(998,0):1;
  }
  if(args[0]==WUI_KEYSTATE145){
   if(args[2]||args[3])return pe32_error1410(87,0);
   int64_t rc=ui_syscall144(WUI_KEYSTATE145,args[1],0,0,0,frame);
   return rc<0?pe32_error1410((unsigned)-rc,0):(uint32_t)rc;
  }
  if(args[0]==WUI_FOCUS144||args[0]==WUI_CAPTURE144){
   uint64_t target=args[1]|((uint64_t)args[2]<<32);
   int64_t previous=ui_syscall144(args[0],target,0,0,0,frame);
   if(previous<0)return pe32_error1410((unsigned)-previous,0);
   if(args[3]&&user8(args[3],&previous,sizeof(previous),1)){
    ui_syscall144(args[0],(uint64_t)previous,0,0,0,frame);
    return pe32_error1410(998,0);
   }
   return 1;
  }
  if(args[0]==WUI_PEEK144||args[0]==WUI_WAIT144){
   if(args[2])return pe32_error1410(87,UINT32_MAX);
   int64_t rc=ui_syscall144(args[0],0,args[3],args[1],0,frame);
   return rc<0?pe32_error1410((unsigned)-rc,UINT32_MAX):(uint32_t)rc;
  }
  if(args[0]==WUI_TRANSLATE36||args[0]==WUI_POST144||args[0]==WUI_QUIT144||args[0]==WUI_MESSAGE_POS36){
   uint64_t id=args[1]|((uint64_t)args[2]<<32);
   unsigned op=args[0];
   uint64_t arg=0;
   if(op==WUI_QUIT144){arg=id;id=0;}
   if(op==WUI_POST144&&!id){op=WUI_THREAD_POST144;id=thread_token142(current142);}
   int64_t rc=ui_syscall144(op,id,args[3],arg,0,frame);
   if(rc<0)return pe32_error1410((unsigned)-rc,0);
   return (op==WUI_MESSAGE_POS36||op==WUI_TRANSLATE36)?(uint32_t)rc:1;
  }
  if(args[0]!=WUI_CREATE144&&args[0]!=WUI_DRAW144&&args[0]!=WUI_DESTROY144&&
     args[0]!=WUI_QUERY144&&args[0]!=WUI_UPDATE144&&args[0]!=WUI_MEASURE144&&args[0]!=WUI_FONT148&&args[0]!=WUI_METRICS144)
   return pe32_error1410(50,0);
  uint64_t handle=args[1]|((uint64_t)args[2]<<32);
  int64_t result=ui_syscall144(args[0],handle,args[3],0,0,frame);
  if(result<0)return pe32_error1410((unsigned)-result,0);
  if(args[0]==WUI_MEASURE144)
   return user8(args[3],&result,sizeof(result),1)?pe32_error1410(998,0):1;
  if(args[0]==WUI_CREATE144){
   if(user8(args[3],&result,sizeof(result),1)){
    ui_syscall144(WUI_DESTROY144,result,0,0,0,frame);
    return pe32_error1410(998,0);
   }
  }
  return 1;
 }
 if(api==X86_IID36)return pe32_iid36(args);
 if(api==X86_ACTIVATE36)return activate36(args);
 if(api>=X86_LINK36&&api<=X86_LINK_END36)return link_method36(api-X86_LINK36,args);
 if(api>=X86_OLE_INIT36&&api<=X86_CO_END36)return apartment_call36(api,args);
 if(api==X86_FILEINFO36)return pe32_file_info36(args);
 if(api==X86_EXECUTE36){
  unsigned error=shell_execute36(args[0],1);
  return error?pe32_error1410(error,0):1;
 }
 if(api==X86_BROWSE36){
  if(frame->rsp<1024)return pe32_error1410(998,0);
  uint32_t scratch=(uint32_t)frame->rsp-1024;
  int64_t bytes=browse36(args[0],scratch,1,frame);
  if(bytes<=0)return pe32_error1410((unsigned)-bytes,0);
  folder_item36 item;
  if(bytes>(int64_t)sizeof(item)||user8(scratch,&item,bytes,0))return pe32_error1410(998,0);
  uint32_t pidl=slab_alloc36(bytes,2);
  if(!pidl)return pe32_error1410(8,0);
  if(user8(pidl,&item,bytes,1)){slab_release36(pidl,2);return pe32_error1410(998,0);}
  return pidl;
 }
 if(api==X86_FILEOP36)return shell_operation36(args[0],1);
 if(api==X86_SELF36)return UINT32_MAX; /* Process pseudo-handle consumed by GetExitCodeProcess. */
 if(api>=X86_MB36&&api<=X86_CMPTIME36)return pe32_text36(api,args);
 if(api==X86_GETTIME36||api==X86_SETTIME36)return pe32_filetime36(api==X86_SETTIME36,args);
 if(api>=X86_CS_INIT36&&api<=X86_CS_DELETE36)return pe32_critical36(frame,api,args);
 if(api==X86_TEMP32||api==X86_TEMP_A36)return pe32_temp32(args,api==X86_TEMP_A36);
 if(api==X86_SETDIR_W36||api==X86_SETDIR_A36)return pe32_setdir36(args[0],api==X86_SETDIR_W36);
 if(api==X86_GETDIR_A36)return pe32_getdira36(args);
 if(api==X86_DIRECTORY27)return pe32_directory27(args);
 if(api==X86_EXIT_CODE27||((api==X86_WAIT24||api==X86_CLOSE_HANDLE1410||api==X86_STATUS24)&&
    (args[0]>>29)==1))return pe32_process_handle27(frame,api,args);
 if(api==X86_EVENT_A36||api==X86_EVENT24){
  if(args[3])return named_event36(args,api==X86_EVENT24);
  uint32_t token=pe32_thread24(frame,X86_EVENT24,args);
  return token?pe32_error1410(0,token):0;
 }
 if((args[0]>>29)==5&&(api==X86_SET24||api==X86_RESET24||api==X86_WAIT24||api==X86_CLOSE_HANDLE1410))
  return named_operation36(frame,api,args);
 if(api==X86_INPUT_IDLE36){
  if((args[0]>>29)!=1)return pe32_error1410(6,UINT32_MAX);
  thread142 *t=threads142+current142;
  t->wait_count=1;t->wait_all=16;t->alertable=0;
  t->wait_handles[0]=W8_PROCESS_TAG|(args[0]&(PROCESS_TAG27-1));
  int64_t rc=finish_wait142(frame,t,args[1]);
  return rc<0?pe32_error1410((unsigned)-rc,UINT32_MAX):(uint32_t)rc;
 }
 if(api==X86_WAIT_MANY36||api==X86_MESSAGE_WAIT36){
  uint32_t tokens[32];
  unsigned n=args[0];
  unsigned messages=api==X86_MESSAGE_WAIT36;
  if((messages?(n>31||(args[4]&~0x1dffu)):(!n||n>32))||(n&&!args[1]))
   return pe32_error1410(87,UINT32_MAX);
  if(n&&user8(args[1],tokens,n*4,0))return pe32_error1410(998,UINT32_MAX);
  if(messages&&!ui_queue144(active_space142,current142,1))return pe32_error1410(8,UINT32_MAX);
  thread142 *t=threads142+current142;
  for(unsigned i=0;i<n;++i){
   uint32_t h=tokens[i];
   for(unsigned j=0;j<i;++j)if(tokens[j]==h)return pe32_error1410(87,UINT32_MAX);
   if((h>>29)==5)t->wait_handles[i]=named_token36(h);
   else if((h>>29)==1)t->wait_handles[i]=W8_WAIT_PROCESS32|W8_PROCESS_TAG|(h&(PROCESS_TAG27-1));
   else if(h==UINT32_MAX)t->wait_handles[i]=UINT64_MAX;
   else if(h==UINT32_MAX-1)t->wait_handles[i]=UINT64_MAX-1;
   else if((h>>28)==8||(h>>30)==1)t->wait_handles[i]=h;
   else return pe32_error1410(6,UINT32_MAX);
  }
  t->message_wait_mask=messages?args[4]:0;
  t->wait_count=n;t->wait_all=(messages?2:0)|!!args[2];t->alertable=0;
  int64_t result=finish_wait142(frame,t,args[3]);
  return result<0?pe32_error1410((unsigned)-result,UINT32_MAX):(uint32_t)result;
 }
 if(api==X86_SET24){
  uint32_t result=pe32_thread24(frame,api,args);
  if(result)refresh_sync_waits142();
  return result;
 }
 if(api>=X86_THREAD24&&api<=X86_TLS_FREE24)return pe32_thread24(frame,api,args);
 /* CRT callers pop the cdecl arguments. The worker itself uses the same
  * stdcall entry and return trampoline as a Windows thread. */
 if(api==X86_CRT_BEGIN36)return create24(args);
 if(api==X86_CRT_END36)return pe32_thread24(frame,X86_EXIT_THREAD24,args);
 switch(api){
 case X86_FILE_ANSI36:return !spaces142[active_space142]->file_oem36;
 case X86_SET_ANSI36:case X86_SET_OEM36:
  spaces142[active_space142]->file_oem36=api==X86_SET_OEM36;
  return 0;
 case X86_GET_ACP36:return WIN_ACP36;
 case X86_GET_OEM36:return WIN_OEMCP36;
 case X86_LOADEX36:case X86_LOAD_A36:case X86_LOAD25:case X86_PROC25:case X86_FREE25:return pe32_dll25(frame,api,args);
 case X86_TICKS24:return (uint32_t)(m3_clock_ticks()*10);
 case X86_PROTECT36:{
  uint32_t ok=pe32_protect36(args);
  if(spaces142[active_space142]->seal_mask36){
   serial_text("PE32_PROTECT36 base=");serial_hex(args[0]);
   serial_text(" bytes=");serial_hex(args[1]);serial_text(" mode=");serial_hex(args[2]);
   serial_text(" out=");serial_hex(args[3]);serial_text(" ok=");serial_hex(ok);
   if(!ok){serial_text(" error=");serial_hex(spaces142[active_space142]->compat_error[current142]);}
   serial_text("\n");
  }
  return ok;
 }
 case X86_ALLOC22:return pe32_alloc22(args);
 case X86_FREE22:
  if(crt_owner36(args[0]))return pe32_error1410(487,0);
  return pe32_free22(args);
 case X86_MALLOC36:{
  uint32_t result=crt_malloc36(args[0]);
  if(spaces142[active_space142]->seal_mask36&&(!result||args[0]>=65536u)){
   serial_text("PE32_HEAP36 bytes=");serial_hex(args[0]);
   serial_text(" result=");serial_hex(result);serial_text(" limit=");serial_hex(mapping_limit141(PE32_ARENA22,args[0]));
   serial_text(" pages=");serial_hex(virtual_pages141);serial_text("\n");
  }
  return result;
 }
 case X86_CFREE36:return crt_free36(args[0]);
 /* The default CRT termination policy has no signal handler or WER.
  * Abort the process, including any other waiting threads. */
 case X86_CRT_TERMINATE36:case X86_CRT_ABORT36:finish8(3);return 0;
 case X86_CRT_EXIT36:case X86_EXIT1410:finish8(args[0]);return 0;
 case X86_GET_ERROR1410:return spaces142[active_space142]->compat_error[current142];
 case X86_SET_ERROR1410:return pe32_error1410(args[0],0);
 case X86_PID1410:return input8.process_id;
 case X86_STD_HANDLE1410:{
  unsigned index=args[0]==(uint32_t)-10?0:args[0]==(uint32_t)-11?1:args[0]==(uint32_t)-12?2:3;
  if(index==3)return pe32_error1410(87,UINT32_MAX);
  return input8.startup_flags147&0x100?(uint32_t)input8.std_handles147[index]:(input8.startup_flags&W8_DETACHED_PROCESS36?0:index+1);
 }
 case X86_WRITE1410:return pe32_write1410(args);
 case X86_CREATE_FILE1410:case X86_CREATE_A26:return pe32_create_file1410(args,api==X86_CREATE_A26);
 case X86_COMMAND_A26:case X86_ENV26:case X86_SEEK26:case X86_TIME26:case X86_MEMORY_EX36:case X86_MEMORY26:
  return pe32_console26(api,args);
 case X86_READ1410:return pe32_read1410(args);
 case X86_CLOSE_HANDLE1410:{
  if((args[0]>>30)==1||(args[0]>>28)==8)return pe32_thread24(frame,api,args);
  int file=file_handle143(args[0]);
  if(file<0)return pe32_error1410(6,0);
  unsigned status=close8((unsigned)file,1);
  return status?pe32_error1410(status,0):1;
 }
 case X86_COMMAND1410:return PE32_COMMAND1410;
 case X86_FILTER1410:return pe32_set_filter1410(args[0]);
 case X86_REG_OPEN1410:case X86_REG_CREATE1410:case X86_REG_QUERY1410:
 case X86_ENUMKEY36:case X86_ENUMVALUE36:case X86_DELKEY36:case X86_DELVALUE36:
 case X86_REG_SET1410:case X86_REG_CLOSE1410:return pe32_registry1410(api,args);
 default:return pe32_error1410(50,0);
 }
}
