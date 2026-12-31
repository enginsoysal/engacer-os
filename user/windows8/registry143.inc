/* Persistent kernel HKCU and a separately labelled legacy installed read view. */
static lock142 legacy_registry_lock143;
static struct {unsigned generation,access;} legacy_registry_caps143[16];
static unsigned legacy_registry_generation143;
static int registry_legacy_slot143(HANDLE handle){unsigned slot=(unsigned)(handle&15);return (handle&UINT64_C(0xfffffffff0000000))==UINT64_C(0xc0000000)&&registry_handles8[slot].live&&legacy_registry_caps143[slot].generation==((handle&0x0fffffffu)>>4)?(int)slot:-1;}
static int registry_api143(unsigned operation,w8_registry_request143*request,w8_registry_result143*result){request->result=(uint64_t)(uintptr_t)result;int64_t status=(int64_t)sys8(W8_SYS_REGISTRY143,operation,(uint64_t)(uintptr_t)request,0,0,0);return status<0?(int)-status:0;}
static int registry_predefined143(HANDLE root,unsigned value){return root==(HANDLE)value||root==(UINT64_C(0xffffffff00000000)|value);}
static int registry_open_legacy143(HANDLE root,const WCHAR*key,unsigned access,HANDLE*out){
 if(access&~0x20019u)return 5;lock_enter142(&legacy_registry_lock143);HANDLE old=0;int status=legacy_RegOpenKeyExW(root,key,0,access,&old);
 if(!status){unsigned slot=(unsigned)(old-0x4000);if(legacy_registry_generation143==0xffffffu){legacy_RegCloseKey(old);status=8;}else{legacy_registry_caps143[slot].generation=++legacy_registry_generation143;legacy_registry_caps143[slot].access=access;*out=UINT64_C(0xc0000000)|((uint64_t)legacy_registry_caps143[slot].generation<<4)|slot;}}
 lock_leave142(&legacy_registry_lock143);return status;
}
static int MS f_RegOpenKeyExW(HANDLE root,const WCHAR*key,unsigned options,unsigned access,HANDLE*out){
 if(!out)return 87;*out=0;if(options)return 50;
#ifndef ENGINE_M14
 if(registry_predefined143(root,0x80000002u))return registry_open_legacy143(root,key,access,out);
#endif
 w8_registry_request143 request={.root=root,.name=(uint64_t)(uintptr_t)key,.access=access};w8_registry_result143 result={0};int status=registry_api143(1,&request,&result);
 if(!status)*out=result.handle;else if(status==2&&(registry_predefined143(root,0x80000001u)
#ifdef ENGINE_M14
 ||registry_predefined143(root,0x80000002u)
#endif
 )&&!(access&~0x20019u)){return registry_open_legacy143(root,key,access,out);}
 return status;
}
static int MS f_RegCreateKeyExW(HANDLE root,const WCHAR*key,unsigned reserved,WCHAR*class_name,unsigned options,unsigned access,void*security,HANDLE*out,unsigned*disposition){
 if(!out||!key||reserved)return 87;*out=0;if(class_name||security||options)return 50;
#ifndef ENGINE_M14
 if(registry_predefined143(root,0x80000002u))return 5;
#endif
 w8_registry_request143 request={.root=root,.name=(uint64_t)(uintptr_t)key,.access=access,.flags=options};w8_registry_result143 result={0};int status=registry_api143(2,&request,&result);
 if(!status){*out=result.handle;if(disposition)*disposition=result.disposition;}return status;
}
static int MS f_RegCloseKey(HANDLE handle){
 if((handle&UINT64_C(0xfffffffff0000000))==UINT64_C(0xc0000000)){lock_enter142(&legacy_registry_lock143);int slot=registry_legacy_slot143(handle);int status=slot<0?6:legacy_RegCloseKey(0x4000+(unsigned)slot);lock_leave142(&legacy_registry_lock143);return status;}
 if(registry_predefined143(handle,0x80000002u))return 0;w8_registry_request143 request={.root=handle};return registry_api143(5,&request,0);
}
static int registry_root_view143(HANDLE root,unsigned access,unsigned create,HANDLE*out){
 if(!registry_predefined143(root,0x80000001u)
#ifdef ENGINE_M14
 &&!registry_predefined143(root,0x80000002u)
#endif
 ){*out=root;return 0;}static const WCHAR empty[]={0};
 return create?f_RegCreateKeyExW(root,empty,0,0,0,access,0,out,0):f_RegOpenKeyExW(root,empty,0,access,out);
}
static int MS f_RegQueryValueExW(HANDLE handle,const WCHAR*name,unsigned*reserved,unsigned*type,void*out,unsigned*bytes){
 if(reserved||(!bytes&&out))return 87;
 if((handle&UINT64_C(0xfffffffff0000000))==UINT64_C(0xc0000000)){lock_enter142(&legacy_registry_lock143);int slot=registry_legacy_slot143(handle);unsigned ignored=0;int status=slot<0?6:!(legacy_registry_caps143[slot].access&1)?5:legacy_RegQueryValueExW(0x4000+(unsigned)slot,name,0,type,out,bytes?bytes:&ignored);lock_leave142(&legacy_registry_lock143);return status;}
 HANDLE view=0;int status=registry_root_view143(handle,1,0,&view);if(status)return status;
 w8_registry_request143 request={.root=view,.name=(uint64_t)(uintptr_t)name,.data=(uint64_t)(uintptr_t)out,.bytes=bytes?*bytes:0};w8_registry_result143 result={0};status=registry_api143(4,&request,&result);
 if(!status||status==234){if(type)*type=result.type;if(bytes)*bytes=result.bytes;}if(view!=handle)f_RegCloseKey(view);return status;
}
/* Query a single snapshot through the caller's registry capability. The
 * kernel record holds 2048 bytes. Leave room for two UTF-16 terminators. */
static int MS f_RegGetValueW(HANDLE key,const WCHAR *sub,const WCHAR *name,
                             unsigned flags,unsigned *type,void *out,unsigned *bytes){
 if(out&&!bytes)return 87;
 if((bytes&&sys8(W8_SYS_ACCESS,(uintptr_t)bytes,4,3,0,0))||
    (type&&sys8(W8_SYS_ACCESS,(uintptr_t)type,4,2,0,0)))return 998;
 unsigned capacity=out?*bytes:0,mask=flags&65535,view=(flags>>16)&3;
 if(!mask||view==3)return 87;
 if(sub&&sys8(W8_SYS_ACCESS,(uintptr_t)sub,2,1,0,0))return 998;
 HANDLE handle=key;
 int opened=sub&&*sub;
 int status=opened?f_RegOpenKeyExW(key,sub,0,1|(view<<8),&handle):0;
 WCHAR raw[1026],*expanded=0;
 unsigned kind=0,n=sizeof(raw)-4,extra=0,expanded_bytes=0;
 if(!status){
  status=f_RegQueryValueExW(handle,name,0,&kind,raw,&n);
  if(opened)f_RegCloseKey(handle);
  if(type)*type=kind;
 }
 if(status)goto done;
 if(kind==1||kind==2||kind==7){
  if(n&1){status=13;goto done;}
  unsigned end=n/2,zeros=kind==7?2:1;
  for(unsigned i=0;i<zeros;++i)
   if(end<=i||raw[end-1-i])raw[end++]=0;
  n=end*2;
  if(kind==2&&!(flags&0x10000000u)){
   unsigned units=0;
   expanded=environment_expanded143(raw,&units);
   if(!expanded){status=f_GetLastError();if(!status)status=8;goto done;}
   /* Windows first places the unexpanded text in the output.
    * A shorter expansion overwrites only through its terminator. */
   kind=1;expanded_bytes=units*2;
   if(expanded_bytes>n)n=expanded_bytes;
  }else if(!out||capacity<n)extra=2;
 }
 unsigned bit=kind<=4?1u<<kind:kind==7?32:kind==11?64:0;
 if(type)*type=kind;
 if(bytes)*bytes=n+extra;
 if(mask!=65535&&!(mask&bit))status=1630;
 else if(out&&capacity<n)status=234;
 if(out&&capacity>=n&&n){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)out,n,2,0,0)){status=998;goto done;}
  if(expanded_bytes<n)memcpy(out,raw,n);
  if(expanded)memcpy(out,expanded,expanded_bytes);
 }
done:
 if(expanded)free8(expanded);
 if(status&&(flags&0x20000000u)&&capacity){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)out,capacity,2,0,0))return 998;
  memset(out,0,capacity);
 }
 return status;
}
static int MS f_RegOpenKeyExA(HANDLE root,const char *name,unsigned options,unsigned access,HANDLE *out)
{
 WCHAR wide[768];
 if(!out)return 87;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return 998;
 *out=0;
 if(name&&!f_MultiByteToWideChar(0,0,name,-1,wide,768))return (int)f_GetLastError();
 return f_RegOpenKeyExW(root,name?wide:0,options,access,out);
}
static int MS f_RegQueryValueExA(HANDLE key,const char *name,unsigned *reserved,
                                 unsigned *type,void *out,unsigned *bytes)
{
 if(reserved||(out&&!bytes))return 87;
 if((bytes&&sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0))||
    (type&&sys8(W8_SYS_ACCESS,(uintptr_t)type,sizeof(*type),2,0,0)))return 998;
 WCHAR wide_name[256],raw[1024];
 if(name&&!f_MultiByteToWideChar(0,0,name,-1,wide_name,256))return (int)f_GetLastError();
 unsigned kind=0,raw_size=sizeof(raw);
 int status=f_RegQueryValueExW(key,name?wide_name:0,0,&kind,raw,&raw_size);
 if(status)return status;
 unsigned string=kind==1||kind==2||kind==7;
 unsigned required=raw_size;
 if(string&&raw_size){
  if(raw_size&1)return 13;
  int converted=f_WideCharToMultiByte(0,0,raw,(int)(raw_size/2),0,0,0,0);
  if(!converted)return (int)f_GetLastError();
  required=(unsigned)converted;
 }
 unsigned capacity=bytes?*bytes:0;
 if(type)*type=kind;
 if(bytes)*bytes=required;
 if(!out||!required)return 0;
 if(capacity<required)return 234;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,required,2,0,0))return 998;
 if(string){
  if(!f_WideCharToMultiByte(0,0,raw,(int)(raw_size/2),out,(int)required,0,0))
   return (int)f_GetLastError();
 }else memcpy(out,raw,required);
 return 0;
}
static int MS f_RegSetValueExW(HANDLE handle,const WCHAR*name,unsigned reserved,unsigned type,const void*data,unsigned bytes){
 if(reserved||(!data&&bytes))return 87;if(bytes>2048)return 1450;if((handle&UINT64_C(0xfffffffff0000000))==UINT64_C(0xc0000000)
#ifndef ENGINE_M14
 ||registry_predefined143(handle,0x80000002u)
#endif
 )return 5;
 HANDLE view=0;int status=registry_root_view143(handle,3,1,&view);if(status)return status;w8_registry_request143 request={.root=view,.name=(uint64_t)(uintptr_t)name,.data=(uint64_t)(uintptr_t)data,.bytes=bytes,.type=type};status=registry_api143(3,&request,0);if(view!=handle)f_RegCloseKey(view);return status;
}
static int MS f_RegDeleteValueW(HANDLE handle,const WCHAR*name){HANDLE view=0;int status=registry_root_view143(handle,2,0,&view);if(status)return status;w8_registry_request143 request={.root=view,.name=(uint64_t)(uintptr_t)name};status=registry_api143(6,&request,0);if(view!=handle)f_RegCloseKey(view);return status;}
#ifdef ENGINE_M14
static int MS f_RegRenameKey(HANDLE root,const WCHAR*subkey,const WCHAR*name){
 if(!name)return 87;
 w8_registry_request143 request={.root=root,.name=(uintptr_t)subkey,.data=(uintptr_t)name};
 return registry_api143(14,&request,0);
}
#endif
static int MS f_RegDeleteKeyW(HANDLE handle,const WCHAR*name){if(!name)return 87;
#ifndef ENGINE_M14
 if(registry_predefined143(handle,0x80000002u))return 5;
#endif
 w8_registry_request143 request={.root=handle,.name=(uint64_t)(uintptr_t)name};return registry_api143(10,&request,0);}
static int MS f_RegEnumValueW(HANDLE handle,unsigned index,WCHAR*name,unsigned*name_units,unsigned*reserved,unsigned*type,void*data,unsigned*bytes){
 if(!name_units||reserved||(!bytes&&data))return 87;HANDLE view=0;int status=registry_root_view143(handle,1,0,&view);if(status)return status;
 w8_registry_request143 request={.root=view,.index=index,.name_output=(uint64_t)(uintptr_t)name,.name_capacity=*name_units,.data=(uint64_t)(uintptr_t)data,.bytes=bytes?*bytes:0};w8_registry_result143 result={0};status=registry_api143(7,&request,&result);
 if(!status||status==234){*name_units=result.name_units;if(type)*type=result.type;if(bytes)*bytes=result.bytes;}if(view!=handle)f_RegCloseKey(view);return status;
}
static int MS f_RegEnumKeyExW(HANDLE handle,unsigned index,WCHAR*name,unsigned*name_units,unsigned*reserved,WCHAR*class_name,unsigned*class_units,FILETIME*time){
 if(!name_units||reserved)return 87;if(class_name)return 50;HANDLE view=0;int status=registry_root_view143(handle,8,0,&view);if(status)return status;
 w8_registry_request143 request={.root=view,.index=index,.name_output=(uint64_t)(uintptr_t)name,.name_capacity=*name_units};w8_registry_result143 result={0};status=registry_api143(9,&request,&result);
 if(!status||status==234){*name_units=result.name_units;if(class_units)*class_units=0;if(time){time->lo=(uint32_t)result.time;time->hi=(uint32_t)(result.time>>32);}}if(view!=handle)f_RegCloseKey(view);return status;
}
static int MS f_RegEnumKeyW(HANDLE handle,unsigned index,WCHAR*name,unsigned capacity){
 return f_RegEnumKeyExW(handle,index,name,&capacity,0,0,0,0);
}
static int MS f_RegFlushKey(HANDLE handle){HANDLE view=0;int status=registry_root_view143(handle,1,0,&view);if(status)return status;w8_registry_request143 request={.root=view};status=registry_api143(8,&request,0);if(view!=handle)f_RegCloseKey(view);return status;}
#ifdef ENGINE_M14
static int MS f_RegQueryValueW(HANDLE handle,const WCHAR *subkey,WCHAR *out,
                               int32_t *bytes){
 if(!bytes)return 87;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0))return 998;
 if(out&&*bytes<0)return 87;
 unsigned capacity=out?(unsigned)*bytes:0;
 if(out&&capacity&&sys8(W8_SYS_ACCESS,(uintptr_t)out,capacity,2,0,0))return 998;
 HANDLE opened=handle;
 if(subkey){
  int status=f_RegOpenKeyExW(handle,subkey,0,1,&opened);
  if(status)return status;
 }
 WCHAR value[1025];
 unsigned type=0,required=sizeof(value)-sizeof(*value);
 int status=f_RegQueryValueExW(opened,0,0,&type,value,&required);
 if(subkey)f_RegCloseKey(opened);
 if(status)return status;
 if(type!=1||(required%sizeof(*value)))return 13;
 if(!required||value[required/sizeof(*value)-1]){
  value[required/sizeof(*value)]=0;
  required+=sizeof(*value);
 }
 *bytes=(int32_t)required;
 if(!out)return 0;
 if(capacity<required)return 234;
 memcpy(out,value,required);
 return 0;
}
static int MS f_RegQueryInfoKeyW(HANDLE handle,WCHAR*class_name,unsigned*class_units,unsigned*reserved,unsigned*subkeys,unsigned*max_subkey,unsigned*max_class,unsigned*values,unsigned*max_value_name,unsigned*max_value_bytes,unsigned*security_bytes,FILETIME*last_write){
 if(reserved||(class_name&&!class_units))return 87;if(security_bytes||last_write)return 50;
 unsigned*outputs[]={class_units,subkeys,max_subkey,max_class,values,max_value_name,max_value_bytes};for(unsigned i=0;i<7;++i)if(outputs[i]&&sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)outputs[i],4,3,0,0))return 998;
 if(class_name&&*class_units&&sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)class_name,2,2,0,0))return 998;
 HANDLE view=0;int status=registry_root_view143(handle,1,0,&view);if(status)return status;w8_registry_info148 info;w8_registry_request143 request={.root=view,.data=(uint64_t)(uintptr_t)&info,.bytes=sizeof(info)};status=registry_api143(12,&request,0);if(view!=handle)f_RegCloseKey(view);if(status)return status;
 if(class_name&&*class_units)*class_name=0;if(class_units)*class_units=0;if(subkeys)*subkeys=info.subkeys;if(max_subkey)*max_subkey=info.max_subkey_units;if(max_class)*max_class=info.max_class_units;if(values)*values=info.values;if(max_value_name)*max_value_name=info.max_value_name_units;if(max_value_bytes)*max_value_bytes=info.max_value_bytes;return 0;
}
static int MS f_RegQueryInfoKeyA(HANDLE handle,char *class_name,unsigned *class_bytes,
                                unsigned *reserved,unsigned *subkeys,unsigned *max_subkey,
                                unsigned *max_class,unsigned *values,unsigned *max_value_name,
                                unsigned *max_value_bytes,unsigned *security_bytes,
                                FILETIME *last_write){
 if(class_name&&!class_bytes)return 87;
 unsigned capacity=0;
 if(class_name){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)class_bytes,sizeof(*class_bytes),3,0,0))return 998;
  capacity=*class_bytes;
  if(capacity&&sys8(W8_SYS_ACCESS,(uintptr_t)class_name,1,2,0,0))return 998;
 }
 int status=f_RegQueryInfoKeyW(handle,0,class_bytes,reserved,subkeys,max_subkey,
                               max_class,values,max_value_name,max_value_bytes,
                               security_bytes,last_write);
 if(!status&&class_name&&capacity)*class_name=0;
 return status;
}
#endif

#ifdef ENGINE_M14
/* Shell convenience deletion retains existing registry capability checks. */
static int MS f_SHDeleteValueW(HANDLE root,const WCHAR*subkey,const WCHAR*value){
 HANDLE opened=0;int status=f_RegOpenKeyExW(root,subkey,0,2,&opened);if(status)return status;
 status=f_RegDeleteValueW(opened,value);int closed=f_RegCloseKey(opened);return status?status:closed;
}
static int shell_delete_tree148(HANDLE root,const WCHAR*subkey,unsigned*budget,unsigned depth){
 if(depth>=32)return 206;if(!*budget)return 8;--*budget;
 HANDLE opened=0;int status=f_RegOpenKeyExW(root,subkey,0,0x1000bu,&opened);if(status)return status;
 for(;;){WCHAR child[768];unsigned units=768;status=f_RegEnumKeyExW(opened,0,child,&units,0,0,0,0);
  if(status==259){status=0;break;}if(status)break;status=shell_delete_tree148(opened,child,budget,depth+1);if(status)break;
 }
 /* NULL clears values/children but retains the key; an empty string deletes it. */
 if(!status&&!subkey)for(;;){WCHAR value[256];unsigned units=256;status=f_RegEnumValueW(opened,0,value,&units,0,0,0,0);
  if(status==259){status=0;break;}if(status)break;if(!*budget){status=8;break;}--*budget;status=f_RegDeleteValueW(opened,value);if(status)break;
 }
 int closed=f_RegCloseKey(opened);if(!status)status=closed;
 return status||!subkey?status:f_RegDeleteKeyW(root,subkey);
}
static int MS f_SHDeleteKeyW(HANDLE root,const WCHAR*subkey){unsigned budget=1024;return shell_delete_tree148(root,subkey,&budget,0);}
static int MS f_SHSetValueW(HANDLE root,const WCHAR*subkey,const WCHAR*name,unsigned type,const void*data,unsigned bytes){
 if(subkey&&sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)subkey,2,1,0,0))return 998;
 if(!subkey||!subkey[0])return f_RegSetValueExW(root,name,0,type,data,bytes);
 HANDLE opened=0;int status=f_RegCreateKeyExW(root,subkey,0,0,0,2,0,&opened,0);if(status)return status;
 status=f_RegSetValueExW(opened,name,0,type,data,bytes);int closed=f_RegCloseKey(opened);return status?status:closed;
}
#endif

#ifdef ENGINE_M14
/* The ordinary registry entry points own all key resolution, view and
 * generation checks. Never grant a temporary subkey more than SET_VALUE. */
static int registry_change_value36(HANDLE root,const WCHAR *sub,const WCHAR *name,
                                    unsigned type,const void *data,unsigned bytes,int remove){
 if(sub&&sys8(W8_SYS_ACCESS,(uintptr_t)sub,2,1,0,0))return 998;
 if(!remove){
  if(bytes&&!data)return 87;
  if(bytes>2048)return 1450;
  if(bytes&&sys8(W8_SYS_ACCESS,(uintptr_t)data,bytes,1,0,0))return 998;
 }
 HANDLE key=root;
 int temporary=sub&&*sub;
 if(temporary){
  int error=f_RegOpenKeyExW(root,sub,0,2,&key);
  if(!remove&&error==2)
   error=f_RegCreateKeyExW(root,sub,0,0,0,2,0,&key,0);
  if(error)return error;
 }
 int status=remove?f_RegDeleteValueW(key,name):f_RegSetValueExW(key,name,0,type,data,bytes);
 if(temporary){
  int closed=f_RegCloseKey(key);
  if(!status)status=closed;
 }
 return status;
}
static int MS f_RegSetKeyValueW(HANDLE root,const WCHAR *sub,const WCHAR *name,
                                unsigned type,const void *data,unsigned bytes){
 return registry_change_value36(root,sub,name,type,data,bytes,0);
}
static int MS f_RegDeleteKeyValueW(HANDLE root,const WCHAR *sub,const WCHAR *name){
 return registry_change_value36(root,sub,name,0,0,0,1);
}
#endif

#ifdef ENGINE_M14
/* Traverse by relative name, keeping one temporary grant at a time.
 * The registry key record permits 767 UTF-8 bytes. Opening every node
 * through its original root preserves view, ownership and grant checks. */
static int MS f_RegDeleteTreeW(HANDLE root,const WCHAR *sub){
 WCHAR path[768],name[768];
 unsigned length=0;
 if(sub){
  for(;;){
   if(length==768)return 206;
   if(sys8(W8_SYS_ACCESS,(uintptr_t)(sub+length),2,1,0,0))return 998;
   if(!(path[length]=sub[length]))break;
   ++length;
  }
 }else path[0]=0;
 unsigned base=length;
 /* Do not interpret an empty name on a predefined root as permission
  * to remove the entire user or machine hive. */
 if(!base&&(registry_predefined143(root,0x80000001u)||
            registry_predefined143(root,0x80000002u)))return 5;
 for(;;){
  HANDLE node=0;
  int status=f_RegOpenKeyExW(root,path,0,0x1000bu,&node);
  if(status)return status;
  unsigned count=768;
  status=f_RegEnumKeyExW(node,0,name,&count,0,0,0,0);
  if(!status){
   int closed=f_RegCloseKey(node);
   if(closed)return closed;
   if(!count)return 13;
   if(length+!!length+count>=768)return 206;
   if(length)path[length++]='\\';
   memcpy(path+length,name,count*2);length+=count;path[length]=0;
   continue;
  }
  if(status!=259){f_RegCloseKey(node);return status;}
  if(!length){
   /* NULL subkey keeps the key itself, including its current handles. */
   for(;;){
    count=768;
    status=f_RegEnumValueW(node,0,name,&count,0,0,0,0);
    if(status)break;
    status=f_RegDeleteValueW(node,name);
    if(status)break;
   }
   int closed=f_RegCloseKey(node);
   return status==259?closed:status;
  }
  status=f_RegCloseKey(node);
  if(status)return status;
  status=f_RegDeleteKeyW(root,path);
  if(status||length==base)return status;
  while(length>base&&path[length-1]!='\\')--length;
  if(length>base)--length;
  path[length]=0;
 }
}
#endif
