/* WinRT class activation for in-process servers registered by this app. */
typedef struct {uint32_t magic,length;WCHAR text[];} winrt_string1411;
#define WINRT_STRING_MAGIC1411 0x52545348u

static const winrt_string1411 *winrt_string_get1411(const void *handle){
 size_t bytes=f_HeapSize(PROCESS_HEAP144,0,handle);
 if(bytes==SIZE_MAX||bytes<sizeof(winrt_string1411)+sizeof(WCHAR))return 0;
 const winrt_string1411 *string=handle;
 return string->magic==WINRT_STRING_MAGIC1411&&
        string->length<(bytes-sizeof(*string))/sizeof(WCHAR)&&
        !string->text[string->length]?string:0;
}

static int MS f_WindowsCreateString(const WCHAR *source,unsigned length,void **out){
 if(!shell_access148(out,sizeof(*out),1))return (int)0x80004003u;
 *out=0;
 if(!length)return 0;
 if(length>0x7ffffffeu)return (int)0x80070057u;
 if(!shell_access148(source,(size_t)length*sizeof(WCHAR),0))return (int)0x80004003u;
 winrt_string1411 *string=alloc8(sizeof(*string)+((size_t)length+1)*sizeof(WCHAR));
 if(!string)return (int)0x8007000eu;
 string->magic=WINRT_STRING_MAGIC1411;
 string->length=length;
 memcpy(string->text,source,(size_t)length*sizeof(WCHAR));
 string->text[length]=0;
 *out=string;
 return 0;
}

static const WCHAR *MS f_WindowsGetStringRawBuffer(const void *handle,unsigned *length){
 static const WCHAR empty[]={0};
 const winrt_string1411 *string=handle?winrt_string_get1411(handle):0;
 if(length&&shell_access148(length,sizeof(*length),1))*length=string?string->length:0;
 return string?string->text:empty;
}

static int MS f_WindowsDeleteString(void *handle){
 if(!handle)return 0;
 if(!winrt_string_get1411(handle))return (int)0x80070057u;
 free8(handle);
 return 0;
}

static int MS f_RoInitialize(unsigned type){
 if(type>1)return (int)0x80070057u;
 return f_CoInitializeEx(0,type==0?2:0);
}
static void MS f_RoUninitialize(void){f_CoUninitialize();}

static int winrt_private_factory1411(const void *class_id,void **factory){
 static const WCHAR prefix[]=u"Software\\Microsoft\\WindowsRuntime\\ActivatableClassId\\";
 WCHAR name[256],path[260],threading[16];
 unsigned prefix_length=sizeof(prefix)/sizeof(*prefix)-1,length=0;
 const WCHAR *class_name=f_WindowsGetStringRawBuffer(class_id,&length);
 if(!length||length>=256-prefix_length)return (int)0x80070057u;
 memcpy(name,prefix,prefix_length*sizeof(WCHAR));
 for(unsigned i=0;i<length;++i){
  WCHAR ch=class_name[i];
  if(!ch||ch=='/'||ch=='\\')return (int)0x80070057u;
  name[prefix_length+i]=ch;
 }
 name[prefix_length+length]=0;
 lock_enter142(&apartment_lock144);
 apartment144 *apartment=apartment_find144(tid142());
 unsigned initialized=apartment!=0,model=initialized?apartment->model:0;
 lock_leave142(&apartment_lock144);
 if(!initialized)return (int)0x800401f0u;
 HANDLE key=0;
 int error=f_RegOpenKeyExW(0x80000001u,name,0,1,&key);
 if(error==2||error==3)error=f_RegOpenKeyExW(0x80000002u,name,0,1,&key);
 if(error)return error==2||error==3?(int)0x80040154u:(int)(0x80070000u|error);
 error=com_private_string1411(key,u"DllPath",path,260);
 if(!error)error=com_private_string1411(key,u"ThreadingModel",threading,16);
 f_RegCloseKey(key);
 if(error)return (int)(0x80070000u|error);
 unsigned units=wlen8(threading);
 if(environment_compare143(threading,units,u"Both",4)&&
    environment_compare143(threading,units,model?u"STA":u"MTA",3))
  return (int)0x8001010eu;
 void *entry=0;
 int status=com_private_export1411(path,"DllGetActivationFactory",&entry);
 return status?status:((int (MS *)(const void *,void **))entry)(class_id,factory);
}

static int MS f_RoGetActivationFactory(const void *class_id,const void *iid,void **out){
 if(!shell_access148(out,sizeof(*out),1))return (int)0x80004003u;
 *out=0;
 if(!shell_access148(iid,16,0))return (int)0x80004003u;
 void *factory=0;
 int status=winrt_private_factory1411(class_id,&factory);
 if(status<0)return status;
 if(!factory)return (int)0x80004005u;
 void **methods=*(void ***)factory;
 status=((int (MS *)(void *,const void *,void **))methods[0])(factory,iid,out);
 ((unsigned (MS *)(void *))methods[2])(factory);
 return status;
}

static int MS f_RoActivateInstance(const void *class_id,void **out){
 static const uint8_t factory_iid[]={0x35,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 if(!shell_access148(out,sizeof(*out),1))return (int)0x80004003u;
 *out=0;
 void *factory=0;
 int status=f_RoGetActivationFactory(class_id,factory_iid,&factory);
 if(status<0)return status;
 void **methods=*(void ***)factory;
 status=((int (MS *)(void *,void **))methods[6])(factory,out);
 ((unsigned (MS *)(void *))methods[2])(factory);
 return status;
}
