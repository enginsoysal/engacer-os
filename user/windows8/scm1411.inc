/* SCM registration is persisted in the current installation's registry. */
#define SCM_CAPACITY1411 16u
#define SCM_TAG1411 UINT64_C(0x53434d0000000000)
typedef struct {HANDLE key,handle;unsigned access;WCHAR name[128];} scm_grant1411;
static scm_grant1411 scm_grants1411[SCM_CAPACITY1411];
static unsigned scm_generation1411;
static lock142 scm_lock1411;

static scm_grant1411 *scm_grant1411_find(HANDLE handle){
 scm_grant1411 *grant=scm_grants1411+(handle&(SCM_CAPACITY1411-1));
 return handle&&grant->handle==handle?grant:0;
}
static HANDLE scm_grant1411_add(HANDLE key,unsigned access,const WCHAR *path){
 for(unsigned i=0;i<SCM_CAPACITY1411;++i){
  scm_grant1411 *grant=scm_grants1411+i;
  if(grant->handle)continue;
  if(scm_generation1411==UINT32_MAX)break;
  HANDLE handle=SCM_TAG1411|((uint64_t)++scm_generation1411<<4)|i;
  *grant=(scm_grant1411){.key=key,.handle=handle,.access=access};
  if(path){
   const WCHAR *leaf=path;
   for(const WCHAR *at=path;*at;++at)if(*at==92)leaf=at+1;
   widecopy8(grant->name,leaf,128);
  }
  return handle;
 }
 return 0;
}

static int scm_read_text1411(const WCHAR *source,WCHAR *out,unsigned capacity){
 if(!source)return 0;
 for(unsigned i=0;i<capacity;++i){
  if(!shell_access148(source+i,sizeof(WCHAR),0))return 0;
  if(!(out[i]=source[i]))return i!=0;
 }
 return 0;
}

static int scm_key_name1411(const WCHAR *name,WCHAR *key){
 static const WCHAR prefix[]=u"System\\CurrentControlSet\\Services\\";
 unsigned used=sizeof(prefix)/sizeof(*prefix)-1;
 memcpy(key,prefix,used*sizeof(WCHAR));
 if(!scm_read_text1411(name,key+used,128))return 0;
 for(unsigned i=used;key[i];++i)
  if(key[i]=='/'||key[i]==92)return 0;
 return 1;
}

static HANDLE MS f_OpenSCManagerW(const WCHAR *machine,const WCHAR *database,unsigned access){
 if(machine||database){last8(50);return 0;}
 if(!job8->product_root[0]){last8(5);return 0;}
 if(access&~3u){last8(50);return 0;}
 lock_enter142(&scm_lock1411);
 HANDLE handle=scm_grant1411_add(0,access|1u,0);
 lock_leave142(&scm_lock1411);
 if(!handle)last8(8);
 return handle;
}

static int MS f_CloseServiceHandle(HANDLE handle){
 lock_enter142(&scm_lock1411);
 scm_grant1411 *grant=scm_grant1411_find(handle);
 if(!grant){lock_leave142(&scm_lock1411);last8(6);return 0;}
 HANDLE key=grant->key;
 grant->handle=0;
 lock_leave142(&scm_lock1411);
 if(key)f_RegCloseKey(key);
 return 1;
}

static int scm_open_key1411(const WCHAR *path,HANDLE *key){
 w8_registry_request143 request={.root=0x80000001u,.name=(uintptr_t)path,.access=1};
 w8_registry_result143 result={0};
 int error=registry_api143(1,&request,&result);
 if(!error)*key=result.handle;
 return error;
}

static HANDLE MS f_OpenServiceW(HANDLE manager,const WCHAR *name,unsigned access){
 WCHAR path[192],command[256];
 if(!scm_key_name1411(name,path)){last8(123);return 0;}
 if(access&~0x35u){last8(50);return 0;}
 lock_enter142(&scm_lock1411);
 scm_grant1411 *grant=scm_grant1411_find(manager);
 HANDLE key=0,handle=0;
 int error=!grant||grant->key?6:scm_open_key1411(path,&key);
 if(!error)error=com_private_string1411(key,u"ImagePath",command,256);
 if(!error&&!(handle=scm_grant1411_add(key,access,path)))error=8;
 if(error&&key)f_RegCloseKey(key);
 lock_leave142(&scm_lock1411);
 if(error)last8(error==2||error==3?1060:(unsigned)error);
 return handle;
}

static HANDLE MS f_CreateServiceW(HANDLE manager,const WCHAR *name,const WCHAR *display,
 unsigned access,unsigned type,unsigned start,unsigned control,const WCHAR *binary,
 const WCHAR *group,unsigned *tag,const WCHAR *dependencies,const WCHAR *account,const WCHAR *password){
 WCHAR path[192],command[256];
 if(!scm_key_name1411(name,path)||!scm_read_text1411(binary,command,256)){last8(87);return 0;}
 if(display||group||tag||dependencies||account||password||(access&~0x35u)||
    type!=0x10||start!=3||control!=1){last8(50);return 0;}
 char native[256];
 unsigned root=len8(job8->product_root);
 if(!root||!nativepath8(command,native)||len8(native)<=root||
    memcmp(native,job8->product_root,root)||native[root]!='/'){last8(5);return 0;}
 lock_enter142(&scm_lock1411);
 scm_grant1411 *grant=scm_grant1411_find(manager);
 HANDLE key=0,handle=0;
 unsigned disposition=0;
 int error=!grant||grant->key?6:!(grant->access&2)?5:
     f_RegCreateKeyExW(0x80000001u,path,0,0,0,3,0,&key,&disposition);
 if(!error&&disposition!=1)error=1073;
 if(!error&&!(handle=scm_grant1411_add(key,access,path)))error=8;
 if(!error)error=f_RegSetValueExW(key,u"ImagePath",0,1,command,(wlen8(command)+1)*sizeof(WCHAR));
 if(error&&handle){scm_grant1411_find(handle)->handle=0;handle=0;}
 if(error&&key)f_RegCloseKey(key);
 if(error&&disposition==1)f_RegDeleteKeyW(0x80000001u,path);
 lock_leave142(&scm_lock1411);
 if(error)last8((unsigned)error);
 return handle;
}

static int MS f_StartServiceW(HANDLE handle,unsigned count,const WCHAR *const *args){
 if(count||args){last8(50);return 0;}
 WCHAR path[256],name[128];
 lock_enter142(&scm_lock1411);
 scm_grant1411 *grant=scm_grant1411_find(handle);
 int error=!grant||!grant->key?6:!(grant->access&0x10u)?5:
     com_private_string1411(grant->key,u"ImagePath",path,256);
 if(!error)widecopy8(name,grant->name,128);
 lock_leave142(&scm_lock1411);
 if(error){last8((unsigned)error);return 0;}
 startup142 startup={.size=sizeof(startup)};
 w8_process_result process;
 if(!create_process_with_service1411(path,0,0,0,0,0,0,0,&startup,&process,name))return 0;
 f_CloseHandle(process.thread);
 uint64_t start=f_GetTickCount64();
 int64_t status;
 do{
  status=(int64_t)sys8(W8_SYS_PROCESSES148,process.process,21,0,0,0);
  if(status)break;
  f_Sleep(10);
 }while(f_GetTickCount64()-start<30000);
 if(!status){f_TerminateProcess(process.process,1053);status=-1053;}
 f_CloseHandle(process.process);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}

static void (MS *service_handler1411)(unsigned);
typedef unsigned (MS *extended_handler147)(unsigned,unsigned,void*,void*);
static extended_handler147 extended_service147;
static void *service_data147;
static unsigned service_dispatch_done1411;
static int dispatcher_name147(const WCHAR *source,WCHAR *out){
 if(!source||!shell_access148(source,2,0)){last8(87);return 0;}
 if(*source){
  if(scm_read_text1411(source,out,128))return 1;
  last8(87);return 0;
 }
 /* An own-process service can pass an empty name. Use the actual registered
  * name from the kernel grant and reject ordinary interactive processes. */
 char registered[256];
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)registered,W8_PROCESS_SERVICE_NAME147,0,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 if(utf8_to16(registered,out,128)<0){last8(87);return 0;}
 return 1;
}
static unsigned MS service_control_worker1411(void *unused){
 (void)unused;
 while(!__atomic_load_n(&service_dispatch_done1411,__ATOMIC_ACQUIRE)){
  uint64_t epoch=sys8(W8_SYS_PROCESS_EPOCH,0,0,0,0,0);
  int64_t control=(int64_t)sys8(W8_SYS_PROCESSES148,0,26,0,0,0);
  if(control<0)return (unsigned)-control;
  if(control){
   void (MS *handler)(unsigned)=__atomic_load_n(&service_handler1411,__ATOMIC_ACQUIRE);
   extended_handler147 extended=__atomic_load_n(&extended_service147,__ATOMIC_ACQUIRE);
   if(extended)extended((unsigned)control,0,0,service_data147);
   else if(handler)handler((unsigned)control);
  }else sys8(W8_SYS_PARK,(uintptr_t)&service_dispatch_done1411,0,UINT32_MAX,epoch,1);
 }
 return 0;
}
typedef struct {WCHAR *name;void (MS *entry)(unsigned,WCHAR **);} service_table1411;
static int MS f_StartServiceCtrlDispatcherW(const service_table1411 *table){
 if(!shell_access148(table,2*sizeof(*table),0)||!table[0].entry||
    !shell_access148((void *)table[0].entry,1,0)||table[1].name||table[1].entry){
  last8(87);return 0;
 }
 service_table1411 service=table[0];
 WCHAR name[128];
 if(!dispatcher_name147(service.name,name))return 0;
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)name,24,0,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 HANDLE worker=f_CreateThread(0,0,(uintptr_t)service_control_worker1411,0,0,0);
 if(!worker)return 0;
 status=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)name,20,0,0,0);
 if(!status){
  WCHAR *args[]={name,0};
  service.entry(1,args);
 }
 __atomic_store_n(&service_dispatch_done1411,1,__ATOMIC_RELEASE);
 sys8(W8_SYS_WAKE,(uintptr_t)&service_dispatch_done1411,1,0,0,0);
 f_WaitForSingleObject(worker,UINT32_MAX);
 f_CloseHandle(worker);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}

static int MS f_QueryServiceStatus(HANDLE handle,w8_service_status1411 *output){
 if(!shell_access148(output,sizeof(*output),1)){last8(998);return 0;}
 WCHAR name[128];
 lock_enter142(&scm_lock1411);
 scm_grant1411 *grant=scm_grant1411_find(handle);
 unsigned error=!grant||!grant->key?6:!(grant->access&4u)?5:0;
 if(!error)widecopy8(name,grant->name,128);
 lock_leave142(&scm_lock1411);
 if(error){last8(error);return 0;}
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)name,22,(uintptr_t)output,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}

#define SERVICE_STATUS_HANDLE1411 UINT64_C(0x5356435354415401)
static HANDLE MS f_RegisterServiceCtrlHandlerW(const WCHAR *name,void (MS *handler)(unsigned)){
 WCHAR copy[128];
 if(!handler){last8(87);return 0;}
 if(!dispatcher_name147(name,copy))return 0;
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)copy,24,0,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 __atomic_store_n(&extended_service147,0,__ATOMIC_RELEASE);
 __atomic_store_n(&service_handler1411,handler,__ATOMIC_RELEASE);
 return SERVICE_STATUS_HANDLE1411;
}

static HANDLE MS f_RegisterServiceCtrlHandlerExW(const WCHAR *name,extended_handler147 handler,void *context){
 WCHAR copy[128];
 if(!handler){last8(87);return 0;}
 if(!dispatcher_name147(name,copy))return 0;
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)copy,24,0,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 service_data147=context;
 __atomic_store_n(&service_handler1411,0,__ATOMIC_RELEASE);
 __atomic_store_n(&extended_service147,handler,__ATOMIC_RELEASE);
 return SERVICE_STATUS_HANDLE1411;
}
static int MS f_SetServiceStatus(HANDLE handle,const w8_service_status1411 *status){
 if(handle!=SERVICE_STATUS_HANDLE1411||(!__atomic_load_n(&service_handler1411,__ATOMIC_ACQUIRE)&&!__atomic_load_n(&extended_service147,__ATOMIC_ACQUIRE))){
  last8(6);return 0;
 }
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)status,23,0,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}

static int MS f_ControlService(HANDLE handle,unsigned control,w8_service_status1411 *output){
 if(control!=1){last8(1052);return 0;}
 if(!shell_access148(output,sizeof(*output),1)){last8(998);return 0;}
 WCHAR name[128];
 lock_enter142(&scm_lock1411);
 scm_grant1411 *grant=scm_grant1411_find(handle);
 unsigned error=!grant||!grant->key?6:!(grant->access&0x20u)?5:0;
 if(!error)widecopy8(name,grant->name,128);
 lock_leave142(&scm_lock1411);
 if(error){last8(error);return 0;}
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)name,25,(uintptr_t)output,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}
