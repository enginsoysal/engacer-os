/* SCM registration is persisted in the current installation's registry. */
#define SCM_CAPACITY1411 16u
#define SCM_TAG1411 UINT64_C(0x53434d0000000000)
typedef struct {HANDLE key,handle;unsigned access;} scm_grant1411;
static scm_grant1411 scm_grants1411[SCM_CAPACITY1411];
static unsigned scm_generation1411;
static lock142 scm_lock1411;

static scm_grant1411 *scm_grant1411_find(HANDLE handle){
 scm_grant1411 *grant=scm_grants1411+(handle&(SCM_CAPACITY1411-1));
 return handle&&grant->handle==handle?grant:0;
}
static HANDLE scm_grant1411_add(HANDLE key,unsigned access){
 for(unsigned i=0;i<SCM_CAPACITY1411;++i){
  scm_grant1411 *grant=scm_grants1411+i;
  if(grant->handle)continue;
  if(scm_generation1411==UINT32_MAX)break;
  HANDLE handle=SCM_TAG1411|((uint64_t)++scm_generation1411<<4)|i;
  *grant=(scm_grant1411){key,handle,access};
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
 HANDLE handle=scm_grant1411_add(0,access|1u);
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
 if(access&~0x15u){last8(50);return 0;}
 lock_enter142(&scm_lock1411);
 scm_grant1411 *grant=scm_grant1411_find(manager);
 HANDLE key=0,handle=0;
 int error=!grant||grant->key?6:scm_open_key1411(path,&key);
 if(!error)error=com_private_string1411(key,u"ImagePath",command,256);
 if(!error&&!(handle=scm_grant1411_add(key,access)))error=8;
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
 if(display||group||tag||dependencies||account||password||(access&~0x15u)||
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
 if(!error&&!(handle=scm_grant1411_add(key,access)))error=8;
 if(!error)error=f_RegSetValueExW(key,u"ImagePath",0,1,command,(wlen8(command)+1)*sizeof(WCHAR));
 if(error&&handle){scm_grant1411_find(handle)->handle=0;handle=0;}
 if(error&&key)f_RegCloseKey(key);
 if(error&&disposition==1)f_RegDeleteKeyW(0x80000001u,path);
 lock_leave142(&scm_lock1411);
 if(error)last8((unsigned)error);
 return handle;
}
