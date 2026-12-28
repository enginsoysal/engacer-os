#include <engine/winmodule36.h>
/* Translate the actual loader record. Never derive the executable from
 * argv[0], the working directory or a search for a matching leaf name. */
static unsigned pe32_module_path36(uint32_t handle,char *out,unsigned cap){
 private_space142 *space=spaces142[active_space142];
 loader25 *loader=space->dll25;
 const char *path=input8.source;
 if(handle&&handle!=space->compat_image36){
  if(!loader)return 126;
  for(unsigned i=0;i<BUILTIN_COUNT36;++i){
   if(handle!=builtin_handle36(i)||!loader->builtin_refs36[i])continue;
   /* Logical system provider name, not a physical DLL on disk. */
   unsigned e=path_copy143(out,"C:\\Windows\\SysWOW64\\",cap);
   return e?e:path_append143(out,builtin_names36[i],cap);
  }
  path=0;
  for(unsigned i=0;i<DLL_COUNT25;++i){
   module25 *m=&loader->modules[i];
   if(m->base==handle&&m->path[0]){path=m->path;break;}
  }
  if(!path)return 126;
 }
 unsigned e;
 if(prefix8(path,input8.product_root)){
  path+=length8(input8.product_root);
  const char *alias=input8.windows_root;
  if(prefix8(path,"/System/SysWOW64")){
   alias="C:\\Windows\\SysWOW64";path+=sizeof("/System/SysWOW64")-1;
  }
  if(!*alias)return 126;
  e=path_copy143(out,alias,cap);
 }else if(prefix8(path,input8.user_root)){
  path_context143 ctx={input8.user_root,input8.product_root,input8.windows_root,0,0};
  e=path_user_alias143(&ctx,out,cap);
  path+=length8(input8.user_root);
 }else return 126;
 if(!e)e=path_append143(out,path,cap);
 if(!e)for(unsigned i=0;out[i];++i)if(out[i]=='/')out[i]='\\';
 return e;
}
static uint32_t pe32_modname36(const uint32_t *a,unsigned wide){
 if(!a[2])return pe32_error1410(122,0);
 if(!a[1])return pe32_error1410(998,0);
 char path[512];uint16_t units[512];
 unsigned error=pe32_module_path36(a[0],path,sizeof(path));
 if(error)return pe32_error1410(error,0);
 unsigned n=length8(path),at=0,count=0,bytes;
 while(at<n){
  uint32_t cp;
  if(!decode_utf8_143(path,n,&at,&cp)||!encode_utf16_143(cp,units,511,&count))
   return pe32_error1410(1113,0);
 }
 void *text=wide?(void*)units:(void*)path;
 unsigned result=module_result36(text,wide,wide?count:n,a[2],&bytes);
 if(!user_access142(a[1],bytes,2)||user8(a[1],text,bytes,1))return pe32_error1410(998,0);
 return result==a[2]?pe32_error1410(122,result):result;
}
