/* Resolve in-process classes from the current application's registry view. */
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

static int com_private_class_key1411(const uint8_t *id,HANDLE *key){
 static const WCHAR prefix[]=u"Software\\Classes\\CLSID\\";
 static const WCHAR suffix[]=u"\\InprocServer32";
 WCHAR name[80];
 unsigned n=sizeof(prefix)/sizeof(*prefix)-1;
 memcpy(name,prefix,n*sizeof(*name));
 n+=com_guid_text1411(name+n,id);
 memcpy(name+n,suffix,sizeof(suffix));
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

static int com_private_class_object1411(const void *clsid,const void *iid,void **out,unsigned model){
 HANDLE key=0;
 int error=com_private_class_key1411(clsid,&key);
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
 if(wlen8(path)<4||lower8(path[0])!='c'||path[1]!=':'||!url_separator1411(path[2]))
  return (int)0x80070057u;
 char native[256];
 unsigned root=len8(job8->product_root);
 if(!root||!nativepath8(path,native)||len8(native)<=root||
    memcmp(native,job8->product_root,root)||native[root]!='/')return (int)0x80070005u;
 unsigned load_error=126;
 HANDLE module=pe8_load(native,&load_error);
 if(!module)return (int)(0x80070000u|load_error);
 typedef int (MS *GetFactory)(const void *,const void *,void **);
 GetFactory get_factory=(GetFactory)f_GetProcAddress(module,"DllGetClassObject");
 if(!get_factory){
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
 return get_factory(clsid,iid,out);
}

static int MS f_CoGetClassObject(const void *clsid,unsigned context,const void *server,
                                 const void *iid,void **out){
 if(!shell_access148(out,sizeof(*out),1))return (int)0x80004003u;
 *out=0;
 if(!shell_access148(clsid,16,0)||!shell_access148(iid,16,0))return (int)0x80004003u;
 if(server||!(context&1u)||(context&~0x17u))return (int)0x80040154u;
 lock_enter142(&apartment_lock144);
 apartment144 *apartment=apartment_find144(tid142());
 unsigned initialized=apartment!=0,model=initialized?apartment->model:0;
 lock_leave142(&apartment_lock144);
 if(!initialized)return (int)0x800401f0u;
 return com_private_class_object1411(clsid,iid,out,model);
}

static int com_private_create1411(const void *clsid,const void *iid,void **out,unsigned model){
 static const uint8_t factory_iid[]={1,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 void *factory=0;
 int status=com_private_class_object1411(clsid,factory_iid,&factory,model);
 if(status<0)return status;
 if(!shell_access148(factory,sizeof(void *),0))return (int)0x80004003u;
 const uintptr_t *methods=*(const uintptr_t **)factory;
 if(!shell_access148(methods,4*sizeof(*methods),0))return (int)0x80004003u;
 status=((int (MS *)(void *,void *,const void *,void **))methods[3])(factory,0,iid,out);
 ((unsigned (MS *)(void *))methods[2])(factory);
 return status;
}
