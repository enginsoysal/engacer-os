#include <bearssl_block.h>

typedef struct {
 HANDLE handle,provider;
 unsigned bytes,algorithm,exponent;
 uint8_t key[512],iv[16],feedback[16];
} crypto_key1411;
static crypto_key1411 crypto_keys1411[32];
static unsigned key_generation1411;

static void crypto_wipe1411(void *buffer,size_t bytes){
 volatile uint8_t *p=buffer;
 while(bytes--)*p++=0;
}
static void crypto_release_keys1411(HANDLE provider){
 for(unsigned i=0;i<32;++i)
  if(crypto_keys1411[i].provider==provider)
   crypto_wipe1411(crypto_keys1411+i,sizeof(crypto_keys1411[i]));
}
static int MS f_CryptImportKey(HANDLE provider,const uint8_t *blob,unsigned bytes,
                                HANDLE public_key,unsigned flags,HANDLE *out){
 if(!out||!blob||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)blob,bytes,1,0,0)){
  last8(87);return 0;
 }
 *out=0;
 if(public_key||flags){last8(0x80090009u);return 0;}
 if(bytes<12||blob[1]!=2||blob[2]||blob[3]){
  last8(0x80090005u);return 0;
 }
 unsigned algorithm,size,exponent=0;
 unsigned offset=12;
 memcpy(&algorithm,blob+4,4);
 memcpy(&size,blob+8,4);
 if(blob[0]==6&&(algorithm==0x2400u||algorithm==0xa400u)){
  unsigned bits;
  if(bytes<20||size!=0x31415352u){last8(0x80090005u);return 0;}
  memcpy(&bits,blob+12,4);
  memcpy(&exponent,blob+16,4);
  size=bits/8;offset=20;
  if(bits<512||bits>4096||(bits&7)||bytes!=offset+size||
     exponent<3||!(exponent&1)||!(blob[offset]&1)||!(blob[bytes-1]&128)){
   last8(0x80090005u);return 0;
  }
 }else if(blob[0]!=8||algorithm<0x660e||algorithm>0x6610||
          size!=16+8*(algorithm-0x660e)||bytes!=offset+size){
  last8(0x80090008u);return 0;
 }
 lock_enter142(&crypto_lock1411);
 unsigned slot=0,error=0;
 if(!crypto_live1411(provider))error=0x80090001u;
 else{
  while(slot<32&&crypto_keys1411[slot].handle)++slot;
  if(slot==32||key_generation1411==UINT32_MAX)error=8;
 }
 if(!error){
  crypto_key1411 *key=crypto_keys1411+slot;
  key->handle=UINT64_C(0x434b000000000000)|((uint64_t)++key_generation1411<<5)|slot;
  key->provider=provider;key->bytes=size;key->algorithm=algorithm;key->exponent=exponent;
  memcpy(key->key,blob+offset,size);
  *out=key->handle;
 }
 lock_leave142(&crypto_lock1411);
 if(error)last8(error);
 return !error;
}
static int MS f_CryptExportKey(HANDLE handle,HANDLE wrapping,unsigned kind,
                                unsigned flags,uint8_t *out,unsigned *bytes){
 if(!bytes||sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){
  last8(87);return 0;
 }
 if(wrapping||flags||kind!=6){last8(0x80090009u);return 0;}
 unsigned capacity=*bytes,error=0;
 lock_enter142(&crypto_lock1411);
 const crypto_key1411 *key=crypto_keys1411+(handle&31);
 if(!handle||key->handle!=handle||!key->exponent)error=0x80090003u;
 else{
  unsigned required=20+key->bytes;
  *bytes=required;
  if(out&&capacity<required)error=234;
  else if(out&&sys8(W8_SYS_ACCESS,(uintptr_t)out,required,2,0,0))error=998;
  else if(out){
   unsigned header[]={0x206u,key->algorithm,0x31415352u,key->bytes*8,key->exponent};
   memcpy(out,header,sizeof(header));
   memcpy(out+sizeof(header),key->key,key->bytes);
  }
 }
 lock_leave142(&crypto_lock1411);
 if(error)last8(error);
 return !error;
}
static int MS f_CryptDestroyKey(HANDLE handle){
 lock_enter142(&crypto_lock1411);
 crypto_key1411 *key=crypto_keys1411+(handle&31);
 int valid=handle&&key->handle==handle;
 if(valid)crypto_wipe1411(key,sizeof(*key));
 lock_leave142(&crypto_lock1411);
 if(!valid)last8(0x80090003u);
 return valid;
}
static int MS f_CryptSetKeyParam(HANDLE handle,unsigned param,const void *data,unsigned flags){
 unsigned bytes=param==1?16:4;
 if(flags||!data||(param!=1&&param!=3&&param!=4)){last8(0x80090009u);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)data,bytes,1,0,0)){last8(998);return 0;}
 lock_enter142(&crypto_lock1411);
 crypto_key1411 *key=crypto_keys1411+(handle&31);
 unsigned error=0;
 if(!handle||key->handle!=handle)error=0x80090003u;
 else if(key->exponent)error=0x80090009u;
 else if(param==1){
  memcpy(key->iv,data,16);
  memcpy(key->feedback,key->iv,16);
 }else{
  unsigned value;
  memcpy(&value,data,sizeof(value));
  if(value!=1)error=0x80090005u;
 }
 lock_leave142(&crypto_lock1411);
 if(error)last8(error);
 return !error;
}
static int MS f_CryptGetKeyParam(HANDLE handle,unsigned param,void *out,unsigned *bytes,unsigned flags){
 if(flags||!bytes||(param!=1&&param!=3&&param!=4&&param!=7&&param!=8&&param!=9)){
  last8(0x80090009u);return 0;
 }
 if(sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){last8(998);return 0;}
 unsigned capacity=*bytes,required=param==1?16:4,error=0;
 lock_enter142(&crypto_lock1411);
 crypto_key1411 *key=crypto_keys1411+(handle&31);
 if(!handle||key->handle!=handle)error=0x80090003u;
 else if(key->exponent&&param!=7&&param!=8&&param!=9)error=0x80090009u;
 else{
  *bytes=required;
  if(out&&capacity<required)error=234;
  else if(out&&sys8(W8_SYS_ACCESS,(uintptr_t)out,required,2,0,0))error=998;
  else if(out){
   unsigned value=param==7?key->algorithm:param==8?(key->exponent?0:128):param==9?key->bytes*8:1;
   memcpy(out,param==1?(const void *)key->iv:&value,required);
  }
 }
 lock_leave142(&crypto_lock1411);
 if(error)last8(error);
 return !error;
}
static unsigned crypto_cipher1411(HANDLE handle,HANDLE hash,int final,unsigned flags,
                                   uint8_t *data,unsigned *length,unsigned capacity,int encrypt){
 if(hash||flags)return 0x80090009u;
 if(!length||sys8(W8_SYS_ACCESS,(uintptr_t)length,sizeof(*length),3,0,0))return 87;
 unsigned bytes=*length,needed=bytes;
 if(encrypt&&final){
  if(bytes>UINT32_MAX-16)return 0x80090004u;
  needed=(bytes&~15u)+16;
 }else if(bytes&15)return 0x80090005u;
 if(!encrypt&&final&&!bytes)return 0x80090005u;
 lock_enter142(&crypto_lock1411);
 crypto_key1411 *key=crypto_keys1411+(handle&31);
 unsigned error=0;
 if(!handle||key->handle!=handle)error=0x80090003u;
 else if(key->exponent)error=0x80090008u;
 else if(encrypt&&!data)*length=needed;
 else if(encrypt&&capacity<needed){*length=needed;error=234;}
 else if(!data||(needed&&sys8(W8_SYS_ACCESS,(uintptr_t)data,needed,3,0,0)))error=998;
 else if(encrypt){
  br_aes_ct64_cbcenc_keys cipher;
  br_aes_ct64_cbcenc_init(&cipher,key->key,key->bytes);
  memset(data+bytes,needed-bytes,needed-bytes);
  br_aes_ct64_cbcenc_run(&cipher,key->feedback,data,needed);
  crypto_wipe1411(&cipher,sizeof(cipher));
  *length=needed;
 }else{
  br_aes_ct64_cbcdec_keys cipher;
  uint8_t iv[16];
  memcpy(iv,key->feedback,sizeof(iv));
  br_aes_ct64_cbcdec_init(&cipher,key->key,key->bytes);
  br_aes_ct64_cbcdec_run(&cipher,iv,data,bytes);
  crypto_wipe1411(&cipher,sizeof(cipher));
  if(final){
   unsigned padding=data[bytes-1],bad=(padding-1u)>=16;
   for(unsigned i=0;i<16;++i)bad|=(data[bytes-1-i]^padding)&(0u-(i<padding));
   if(bad)error=0x80090005u;
   else *length=bytes-padding;
  }else memcpy(key->feedback,iv,sizeof(iv));
 }
 if(!error&&data&&final)memcpy(key->feedback,key->iv,sizeof(key->iv));
 lock_leave142(&crypto_lock1411);
 return error;
}
static int MS f_CryptEncrypt(HANDLE key,HANDLE hash,int final,unsigned flags,
                              uint8_t *data,unsigned *length,unsigned capacity){
 unsigned error=crypto_cipher1411(key,hash,final,flags,data,length,capacity,1);
 if(error)last8(error);
 return !error;
}
static int MS f_CryptDecrypt(HANDLE key,HANDLE hash,int final,unsigned flags,
                              uint8_t *data,unsigned *length){
 unsigned error=crypto_cipher1411(key,hash,final,flags,data,length,0,0);
 if(error)last8(error);
 return !error;
}
