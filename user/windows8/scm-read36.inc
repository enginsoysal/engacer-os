/* SCM registration is persisted in the current installation's registry. */
#define SCM_CAPACITY1411 16u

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
  if(scm_generation1411==SCM_LAST36)break;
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
 if(!scm_local36()){last8(5);return 0;}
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

static int MS f_QueryServiceStatus(HANDLE handle,w8_service_status1411 *output){
 if(!shell_access148(output,sizeof(*output),1)){last8(998);return 0;}
 WCHAR name[128];
 lock_enter142(&scm_lock1411);
 scm_grant1411 *grant=scm_grant1411_find(handle);
 unsigned error=!grant||!grant->key?6:!(grant->access&4u)?5:0;
 if(!error)widecopy8(name,grant->name,128);
 lock_leave142(&scm_lock1411);
 if(error){last8(error);return 0;}
 int64_t result=scm_query36(name,output);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}
