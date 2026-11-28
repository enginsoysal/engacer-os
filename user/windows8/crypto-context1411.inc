/* Volatile provider contexts are confined to this Windows process. */
static lock142 crypto_lock1411;
static HANDLE crypto_contexts1411[32];
static unsigned crypto_types1411[32];
static unsigned crypto_generation1411;

static unsigned crypto_live1411(HANDLE handle){
 return handle&&crypto_contexts1411[handle&31]==handle;
}
static const WCHAR *crypto_provider_name1411(unsigned type){
 if(type==1)return u"Engacer Verification Provider";
 if(type==24)return u"Engacer AES Verification Provider";
 return 0;
}
static int MS f_CryptEnumProvidersW(unsigned index,const unsigned *reserved,
                                    unsigned flags,unsigned *type,WCHAR *out,
                                    unsigned *bytes){
 static const unsigned types[]={1,24};
 if(reserved||flags||!type||!bytes||
    sys8(W8_SYS_ACCESS,(uintptr_t)type,sizeof(*type),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){
  last8(87);return 0;
 }
 if(index>=sizeof(types)/sizeof(types[0])){last8(259);return 0;}
 const WCHAR *name=crypto_provider_name1411(types[index]);
 unsigned capacity=*bytes,required=(wlen8(name)+1)*sizeof(*out);
 *bytes=required;
 if(out&&capacity<required){last8(234);return 0;}
 if(out&&sys8(W8_SYS_ACCESS,(uintptr_t)out,required,2,0,0)){last8(998);return 0;}
 if(out)memcpy(out,name,required);
 *type=types[index];
 return 1;
}
static int MS f_CryptGetDefaultProviderW(unsigned type,const unsigned *reserved,
                                         unsigned flags,WCHAR *out,unsigned *bytes){
 const WCHAR *name=crypto_provider_name1411(type);
 if(!name||reserved||(flags!=1&&flags!=2)||!bytes||
    sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){
  last8(87);return 0;
 }
 unsigned required=(wlen8(name)+1)*sizeof(*out),capacity=*bytes;
 *bytes=required;
 if(!out)return 1;
 if(capacity<required){last8(234);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,required,2,0,0)){last8(998);return 0;}
 memcpy(out,name,required);
 return 1;
}
#include "crypto-aes1411.inc"
#include "crypto-hash1411.inc"
static int MS f_CryptAcquireContextW(HANDLE *out,const WCHAR *container,const WCHAR *provider,
                                     unsigned type,unsigned flags){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 *out=0;
 const WCHAR *name=crypto_provider_name1411(type);
 if(container||!name||(flags&~0x40u)!=0xf0000000u){
  last8(0x80090009u);return 0;
 }
 if(provider){
  unsigned bytes=(wlen8(name)+1)*sizeof(*provider);
  if(sys8(W8_SYS_ACCESS,(uintptr_t)provider,bytes,1,0,0)||
     memcmp(provider,name,bytes)){last8(0x80090013u);return 0;}
 }
 lock_enter142(&crypto_lock1411);
 unsigned i=0;
 while(i<32&&crypto_contexts1411[i])++i;
 if(i==32||crypto_generation1411==UINT32_MAX){
  lock_leave142(&crypto_lock1411);last8(8);return 0;
 }
 HANDLE handle=UINT64_C(0x4350000000000000)|((uint64_t)++crypto_generation1411<<5)|i;
 crypto_contexts1411[i]=handle;
 crypto_types1411[i]=type;
 *out=handle;
 lock_leave142(&crypto_lock1411);
 return 1;
}
static int MS f_CryptAcquireContextA(HANDLE *out,const char *container,const char *provider,
                                     unsigned type,unsigned flags){
 return f_CryptAcquireContextW(out,container?u"":0,provider?u"":0,type,flags);
}
static int MS f_CryptReleaseContext(HANDLE handle,unsigned flags){
 if(flags){last8(0x80090009u);return 0;}
 lock_enter142(&crypto_lock1411);
 unsigned live=crypto_live1411(handle);
 if(live){
  crypto_release_keys1411(handle);
  crypto_release_hashes1411(handle);
  crypto_contexts1411[handle&31]=0;
  crypto_types1411[handle&31]=0;
 }
 lock_leave142(&crypto_lock1411);
 if(!live)last8(0x80090001u);
 return live;
}
static int MS f_CryptGenRandom(HANDLE handle,unsigned bytes,void *output){
 lock_enter142(&crypto_lock1411);
 unsigned live=crypto_live1411(handle);
 lock_leave142(&crypto_lock1411);
 if(!live){last8(0x80090001u);return 0;}
 if(bytes&&sys8(W8_SYS_ACCESS,(uintptr_t)output,bytes,2,0,0)){last8(998);return 0;}
 if(!f_SystemFunction036(output,bytes)){last8(0x80090020u);return 0;}
 return 1;
}
static int MS f_CryptGenKey(HANDLE provider,unsigned algorithm,unsigned flags,HANDLE *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 *out=0;
 if(algorithm<0x660eu||algorithm>0x6610u){last8(0x80090008u);return 0;}
 unsigned size=16+8*(algorithm-0x660eu);
 if(flags&&flags!=((size*8u)<<16)){last8(0x80090009u);return 0;}
 uint8_t blob[44]={8,2};
 memcpy(blob+4,&algorithm,4);
 memcpy(blob+8,&size,4);
 int result=f_CryptGenRandom(provider,size,blob+12)&&
            f_CryptImportKey(provider,blob,12+size,0,0,out);
 crypto_wipe1411(blob,sizeof(blob));
 return result;
}
static int MS f_CryptSetProvParam(HANDLE handle,unsigned parameter,const void *data,unsigned flags){
 (void)parameter;(void)data;(void)flags;
 lock_enter142(&crypto_lock1411);
 unsigned live=crypto_live1411(handle);
 lock_leave142(&crypto_lock1411);
 // Verification contexts have no persistent key container or provider UI.
 last8(live?0x80090009u:0x80090001u);
 return 0;
}
static int MS f_CryptGetProvParam(HANDLE handle,unsigned parameter,void *out,
                                  unsigned *bytes,unsigned flags){
 if(flags){last8(0x80090009u);return 0;}
 if(!bytes||sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){
  last8(87);return 0;
 }
 lock_enter142(&crypto_lock1411);
 unsigned type=crypto_live1411(handle)?crypto_types1411[handle&31]:0;
 lock_leave142(&crypto_lock1411);
 if(!type){last8(0x80090001u);return 0;}
 unsigned capacity=*bytes,required=sizeof(unsigned),value;
 const void *data=&value;
 char name[48];
 switch(parameter){
 case 3: value=2;break; /* CRYPT_IMPL_SOFTWARE */
 case 4: {
  const WCHAR *wide=crypto_provider_name1411(type);
  required=wlen8(wide)+1;
  for(unsigned i=0;i<required;++i)name[i]=(char)wide[i];
  data=name;
  break;
 }
 case 16: value=type;break;
 case 27: value=0;break; /* No machine keyset for verification contexts. */
 default: last8(0x8009000au);return 0;
 }
 *bytes=required;
 if(!out)return 1;
 if(capacity<required){last8(234);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,required,2,0,0)){last8(998);return 0;}
 memcpy(out,data,required);
 return 1;
}
static int MS f_CryptGetUserKey(HANDLE provider,unsigned spec,HANDLE *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 *out=0;
 lock_enter142(&crypto_lock1411);
 unsigned live=crypto_live1411(provider);
 lock_leave142(&crypto_lock1411);
 last8(!live?0x80090001u:(spec==1||spec==2)?0x8009000du:0x80090003u);
 return 0;
}
