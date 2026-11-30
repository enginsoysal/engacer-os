/* Resolve in-process classes from the current application's registry view. */
#include "com-local1411.inc"
static lock142 com_modules_lock1411;
static HANDLE com_modules1411[32];

static unsigned com_guid_text1411(WCHAR *name,const uint8_t *id){
 static const WCHAR hex[]=u"0123456789abcdef";
 static const uint8_t order[]={3,2,1,0,5,4,7,6,8,9,10,11,12,13,14,15};
 unsigned n=0;
 name[n++]='{';
 for(unsigned i=0;i<16;++i){
  if(i==4||i==6||i==8||i==10)name[n++]='-';
  unsigned byte=id[order[i]];
  name[n++]=hex[byte>>4];
  name[n++]=hex[byte&15];
 }
 name[n++]='}';
 return n;
}

static int com_private_class_key1411(const uint8_t *id,const WCHAR *suffix,HANDLE *key){
 static const WCHAR prefix[]=u"Software\\Classes\\CLSID\\";
 WCHAR name[80];
 unsigned n=sizeof(prefix)/sizeof(*prefix)-1;
 memcpy(name,prefix,n*sizeof(*name));
 n+=com_guid_text1411(name+n,id);
 widecopy8(name+n,suffix,sizeof(name)/sizeof(*name)-n);
 w8_registry_request143 request={.root=0x80000001u,.name=(uintptr_t)name,.access=1};
 w8_registry_result143 result={0};
 int error=registry_api143(1,&request,&result);
 if(error==2){
  request.root=0x80000002u;
  error=registry_api143(1,&request,&result);
 }
 if(!error)*key=result.handle;
 return error;
}

static int com_private_string1411(HANDLE key,const WCHAR *name,WCHAR *out,unsigned capacity){
 unsigned bytes=capacity*sizeof(*out),type=0;
 int error=f_RegQueryValueExW(key,name,0,&type,(void *)out,&bytes);
 if(error)return error;
 if(type!=1||bytes<sizeof(*out)||bytes%sizeof(*out)||bytes>capacity*sizeof(*out))return 13;
 unsigned units=bytes/sizeof(*out);
 for(unsigned i=0;i<units;++i)if(!out[i])return i&&i+1==units?0:13;
 return 13;
}

static int com_parse_guid1411(const WCHAR *text,uint8_t guid[16]){
 static const uint8_t order[]={3,2,1,0,5,4,7,6,8,9,10,11,12,13,14,15};
 if(wlen8(text)!=38||*text++!='{')return 0;
 for(unsigned i=0;i<16;++i){
  if((i==4||i==6||i==8||i==10)&&*text++!='-')return 0;
  unsigned byte=0;
  for(unsigned j=0;j<2;++j){
   unsigned digit=lower8(*text++);
   if(digit>='0'&&digit<='9')digit-='0';
   else if(digit>='a'&&digit<='f')digit=digit-'a'+10;
   else return 0;
   byte=(byte<<4)|digit;
  }
  guid[order[i]]=(uint8_t)byte;
 }
 return *text=='}';
}

static int MS f_CLSIDFromProgID(const WCHAR *program_id,void *out){
 static const WCHAR prefix[]=u"Software\\Classes\\";
 static const WCHAR suffix[]=u"\\CLSID";
 const int invalid=(int)0x800401f3u;
 if(!shell_access148(out,16,1))return (int)0x80070057u;
 memset(out,0,16);
 if(!program_id)return invalid;
 WCHAR key[128];
 unsigned used=sizeof(prefix)/sizeof(*prefix)-1;
 memcpy(key,prefix,used*sizeof(*key));
 unsigned units=0;
 for(;units<64;++units){
  if(!shell_access148(program_id+units,sizeof(*program_id),0))return invalid;
  WCHAR ch=program_id[units];
  if(!ch)break;
  if(ch=='\\'||ch=='/')return invalid;
  key[used++]=ch;
 }
 if(!units||units==64)return invalid;
 memcpy(key+used,suffix,sizeof(suffix));
 const HANDLE roots[]={0x80000001u,0x80000002u};
 for(unsigned i=0;i<2;++i){
  HANDLE opened=0;
  int error=f_RegOpenKeyExW(roots[i],key,0,1,&opened);
  if(error==2||error==3)continue;
  if(error)return (int)(0x80070000u|error);
  WCHAR value[39];
  uint8_t guid[16];
  error=com_private_string1411(opened,u"",value,39);
  f_RegCloseKey(opened);
  if(error||!com_parse_guid1411(value,guid))return invalid;
  memcpy(out,guid,sizeof(guid));
  return 0;
 }
 /* Legacy OLE 1 class synthesis is not provided by this runtime. */
 return invalid;
}

static int com_private_path1411(const WCHAR *path,char native[256]){
 if(wlen8(path)<4||lower8(path[0])!='c'||path[1]!=':'||!url_separator1411(path[2]))
  return (int)0x80070057u;

 unsigned root=len8(job8->product_root);
 if(!root||!nativepath8(path,native)||len8(native)<=root||
    memcmp(native,job8->product_root,root)||native[root]!='/')return (int)0x80070005u;
 return 0;
}

static int com_private_export1411(const WCHAR *path,const char *export_name,void **function){
 char native[256];
 int status=com_private_path1411(path,native);
 if(status)return status;
 unsigned load_error=126;
 HANDLE module=pe8_load(native,&load_error);
 if(!module)return (int)(0x80070000u|load_error);
 void *entry=f_GetProcAddress(module,export_name);
 if(!entry){
  f_FreeLibrary(module);
  return (int)0x8007007fu;
 }
 /* A returned interface can continue calling its DLL until process exit. */
 lock_enter142(&com_modules_lock1411);
 unsigned slot=0;
 while(slot<32&&com_modules1411[slot]&&com_modules1411[slot]!=module)++slot;
 unsigned held=slot<32&&com_modules1411[slot];
 if(slot<32)com_modules1411[slot]=module;
 lock_leave142(&com_modules_lock1411);
 if(held||slot==32)f_FreeLibrary(module);
 if(slot==32)return (int)0x8007000eu;
 *function=entry;
 return 0;
}

static int com_private_class_object1411(const void *clsid,const void *iid,void **out,unsigned model){
 HANDLE key=0;
 int error=com_private_class_key1411(clsid,u"\\InprocServer32",&key);
 if(error)return error==2?(int)0x80040154u:(int)(0x80070000u|error);
 WCHAR path[260],threading[32];
 error=com_private_string1411(key,u"",path,260);
 if(!error)error=com_private_string1411(key,u"ThreadingModel",threading,32);
 f_RegCloseKey(key);
 if(error)return error==2?(int)0x80004001u:(int)(0x80070000u|error);
 unsigned units=wlen8(threading);
 if(environment_compare143(threading,units,u"Both",4)&&
    (model?environment_compare143(threading,units,u"Apartment",9):
           environment_compare143(threading,units,u"Free",4)))return (int)0x80004001u;
 void *entry=0;
 int status=com_private_export1411(path,"DllGetClassObject",&entry);
 if(status)return status;
 return ((int (MS *)(const void *,const void *,void **))entry)(clsid,iid,out);
}

static int com_local_server_path1411(const void *id,WCHAR command[260],WCHAR executable[260]){
 HANDLE key=0;
 int error=com_private_class_key1411(id,u"\\LocalServer32",&key);
 if(error)return error==2||error==3?(int)0x80040154u:(int)(0x80070000u|error);
 error=com_private_string1411(key,u"",command,260);
 if(!error){
  error=com_private_string1411(key,u"ServerExecutable",executable,260);
  if(error==2||error==3)
   error=first_executable142(command,executable,260)?0:87;
 }
 f_RegCloseKey(key);
 if(error)return (int)(0x80070000u|error);
 char native[256];
 int status=com_private_path1411(executable,native);
 if(status)return status;
 w8_file_info file;
 if(stat8(native,&file)||file.kind!=1)return (int)0x80070002u;
 return 0;
}

static int com_local_broker_activate1411(WCHAR *,const WCHAR *,const void *,const void *,void **,unsigned);

static int com_local_registered_server1411(const void *id,const void *iid,void **out,unsigned factory){
 WCHAR command[260],executable[260];
 int status=com_local_server_path1411(id,command,executable);
 return status?status:com_local_broker_activate1411(command,executable,id,iid,out,factory);
}

static int MS f_CoGetClassObject(const void *clsid,unsigned context,const void *server,
                                 const void *iid,void **out){
 if(!shell_access148(out,sizeof(*out),1))return (int)0x80004003u;
 *out=0;
 if(!shell_access148(clsid,16,0)||!shell_access148(iid,16,0))return (int)0x80004003u;
 if(server||!(context&5u)||(context&~0x17u))return (int)0x80040154u;
 lock_enter142(&apartment_lock144);
 apartment144 *apartment=apartment_find144(tid142());
 unsigned initialized=apartment!=0,model=initialized?apartment->model:0;
 lock_leave142(&apartment_lock144);
 if(!initialized)return (int)0x800401f0u;
 if(context&4u){
  int status=com_local_factory1411(clsid,iid,out);
  if(status!=(int)0x80040154u)return status;
  if(!(context&1u))return com_local_registered_server1411(clsid,iid,out,1);
 }
 return com_private_class_object1411(clsid,iid,out,model);
}

static int com_private_create1411(const void *clsid,const void *iid,void **out,unsigned model,unsigned context){
 static const uint8_t factory_iid[]={1,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 void *factory=0;
 int status=(int)0x80040154u;
 if(context&4u)status=com_local_factory1411(clsid,factory_iid,&factory);
 if(status==(int)0x80040154u&&(context&1u))
  status=com_private_class_object1411(clsid,factory_iid,&factory,model);
 if(status==(int)0x80040154u&&(context&4u))return com_local_registered_server1411(clsid,iid,out,0);
 if(status<0)return status;
 if(!shell_access148(factory,sizeof(void *),0))return (int)0x80004003u;
 const uintptr_t *methods=*(const uintptr_t **)factory;
 if(!shell_access148(methods,4*sizeof(*methods),0))return (int)0x80004003u;
 status=((int (MS *)(void *,void *,const void *,void **))methods[3])(factory,0,iid,out);
 ((unsigned (MS *)(void *))methods[2])(factory);
 return status;
}
