#include <engine/winmodule36.h>
#include <engine/winmodtemp36.h>
/* Translate the actual loader record. Never derive the executable from
 * argv[0], the working directory or a search for a matching leaf name. */
static unsigned pe32_module_path36(uint32_t handle,char *out,unsigned cap){
 private_space142 *space=spaces142[active_space142];
 loader25 *loader=space->dll25;
 const char *path=input8.source;
 if(handle&&handle!=space->compat_image36){
  if(!loader)return 126;
  for(unsigned i=0;i<BUILTIN_COUNT36;++i){
   if(handle!=builtin_handle36(i)||(!loader->builtin_refs36[i]&&!(loader->builtin_borrowed36&(1u<<i))))continue;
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
 unsigned e=module_temp_alias36(path,input8.product_root,input8.user_root,out,cap);
 if(e)return e==1?0:e;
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

/* Lookup only. Private DLLs remain alive solely through the original
 * references and dependencies. System providers belong to this process. */
static uint32_t pe32_module_handle36(uint32_t address,unsigned wide){
 private_space142 *space=spaces142[active_space142];
 if(!address)return space->compat_image36;
 char name[512],candidate[512];
 if(wide){
  unsigned e=path_user_string143(address,name,sizeof(name));
  if(e)return pe32_error1410(e,0);
 }else{
  if(string8(address,name,sizeof(name)))return pe32_error1410(998,0);
  unsigned at=0,n=length8(name),cp;
  while(at<n)if(!decode_utf8_143(name,n,&at,&cp))return pe32_error1410(1113,0);
 }
 unsigned leaf=0,dot=0;
 for(unsigned i=0;name[i];++i){
  if(name[i]=='/')name[i]='\\';
  if(name[i]=='\\'){leaf=i+1;dot=0;}
  if(name[i]=='.')dot=1;
 }
 if(!name[leaf]||(!dot&&path_append143(name,".dll",sizeof(name))))return pe32_error1410(126,0);
 loader25 *l=space->dll25;
 for(unsigned i=0;i<=DLL_COUNT25;++i){
  uint32_t base=!i?space->compat_image36:l?l->modules[i-1].base:0;
  if(!base||pe32_module_path36(base,candidate,sizeof(candidate)))continue;
  const char *target=candidate;
  if(!leaf)for(unsigned j=0;candidate[j];++j)if(candidate[j]=='\\')target=candidate+j+1;
  if(pe32_name_equal1410(name,target))return base;
 }
 for(unsigned i=0;i<BUILTIN_COUNT36;++i){
  if(!pe32_name_equal1410(name+leaf,builtin_names36[i]))continue;
  if(leaf){
   if(path_copy143(candidate,"C:\\Windows\\SysWOW64\\",sizeof(candidate))||
      path_append143(candidate,builtin_names36[i],sizeof(candidate))||
      !pe32_name_equal1410(candidate,name))continue;
  }
  if(!l){
   l=(loader25*)(uintptr_t)allocate8();
   if(!l)return pe32_error1410(8,0);
   memset(l,0,sizeof(*l));space->dll25=l;
  }
  l->builtin_borrowed36|=1u<<i;
  return builtin_handle36(i);
 }
 return pe32_error1410(126,0);
}
