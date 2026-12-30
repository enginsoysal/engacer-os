/* Keep the initial tables alive. On _putenv prepare both encodings before
 * publishing the Win32 change, so allocation failures preserve all views. */
static char **crt_changed36;
static WCHAR **crt_wchanged36;
static int crt_key_match36(const char *entry,const char *name,size_t n){
 return !f__strnicoll(entry,name,n)&&entry[n]=='=';
}
static char *MS crt_getenv36(const char *key){
 if(!key){*f__errno()=22;return 0;}
 if(!*key||f_strchr(key,'='))return 0;
 lock_enter142(&environment_lock143);
 char **list=crt_changed36?crt_changed36:environment_crt143();
 char *result=0;
 size_t len=len8(key);
 if(!list)*f__errno()=12;
 else for(;*list;++list)if(crt_key_match36(*list,key,len)){result=*list+len+1;break;}
 lock_leave142(&environment_lock143);
 return result;
}
static WCHAR *MS crt_wgetenv36(const WCHAR *key){
 if(!key){*f__errno()=22;return 0;}
 if(!*key)return 0;
 size_t n=wlen8(key);
 for(size_t i=0;i<n;++i)if(key[i]=='=')return 0;
 lock_enter142(&environment_lock143);
 WCHAR **list=crt_wchanged36?crt_wchanged36:crt_initial_wenv36();
 WCHAR *result=0;
 if(list)for(;*list;++list)
  if(!crt_wcsnicmp36(*list,key,n)&&(*list)[n]=='='){result=*list+n+1;break;}
 lock_leave142(&environment_lock143);
 return result;
}
static int MS crt_putenv36(const char *entry){
 const char *eq=entry?f_strchr(entry,'='):0;
 if(!eq||eq==entry){*f__errno()=22;return -1;}
 size_t n=(size_t)(eq-entry);
 if(n>=1024){*f__errno()=22;return -1;}
 char key[1024];memcpy(key,entry,n);key[n]=0;
 lock_enter142(&environment_lock143);
 int error=12;
 char **next=0;
 WCHAR **wnext=0;
 char **list=crt_changed36?crt_changed36:environment_crt143();
 if(!list||crt_wenv_init36())goto failed;
 size_t count=eq[1]?1:0,bytes=count?len8(entry)+1:0;
 for(char **p=list;*p;++p)if(!crt_key_match36(*p,key,n)){++count;bytes+=len8(*p)+1;}
 if(bytes>W8_ENVIRONMENT_LIMIT143*3u){error=22;goto failed;}
 next=alloc8((count+1)*sizeof(*next)+bytes);
 wnext=alloc8((count+1)*sizeof(*wnext)+bytes*sizeof(WCHAR));
 if(!next||!wnext)goto failed;
 char *at=(char*)(next+count+1);
 WCHAR *wat=(WCHAR*)(wnext+count+1);
 size_t used=0;
 for(size_t i=0;;++i){
  const char *src=list[i];
  if(src&&crt_key_match36(src,key,n))continue;
  if(!src){if(!eq[1])break;src=entry;}
  unsigned len=len8(src)+1;
  int units=utf8_to16(src,wat,len);
  if(units<0){error=42;goto failed;}
  memcpy(at,src,len);next[used]=at;wnext[used++]=wat;
  at+=len;wat+=units+1;
  if(!list[i])break;
 }
 next[used]=0;wnext[used]=0;
 if(!f_SetEnvironmentVariableA(key,eq[1]?eq+1:0)){
  error=f_GetLastError()==8?12:22;goto failed;
 }
 if(!initenv8)initenv8=list;
 if(crt_changed36)free8(crt_changed36);
 if(crt_wchanged36)free8(crt_wchanged36);
 env8=crt_changed36=next;crt_wchanged36=wnext;
 lock_leave142(&environment_lock143);return 0;
failed:
 if(next)free8(next);
 if(wnext)free8(wnext);
 lock_leave142(&environment_lock143);*f__errno()=error;return -1;
}
