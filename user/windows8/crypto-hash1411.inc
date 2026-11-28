#include <engine/sha256.h>
#include <bearssl_hash.h>
#include <bearssl_rsa.h>

typedef struct {
 HANDLE handle,provider;
 unsigned finished,algorithm;
 union {engine_sha256_context sha256;br_sha1_context sha1;} state;
 uint8_t digest[32];
} crypto_hash1411;
static crypto_hash1411 crypto_hashes1411[32];
static unsigned hash_generation1411;
static unsigned crypto_hash_bytes1411(const crypto_hash1411 *hash){
 return hash->algorithm==0x8004u?20u:32u;
}

static crypto_hash1411 *crypto_hash_find1411(HANDLE handle){
 crypto_hash1411 *hash=crypto_hashes1411+(handle&31);
 return handle&&hash->handle==handle?hash:0;
}
static void crypto_release_hashes1411(HANDLE provider){
 for(unsigned i=0;i<32;++i)
  if(crypto_hashes1411[i].provider==provider)
   crypto_wipe1411(crypto_hashes1411+i,sizeof(crypto_hashes1411[i]));
}
static int MS f_CryptCreateHash(HANDLE provider,unsigned algorithm,HANDLE key,
                                unsigned flags,HANDLE *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(87);return 0;}
 *out=0;
 if((algorithm!=0x800cu&&algorithm!=0x8004u)||key||flags){last8(0x80090008u);return 0;}
 lock_enter142(&crypto_lock1411);
 unsigned slot=0,error=0;
 if(!crypto_live1411(provider))error=0x80090001u;
 else{
  while(slot<32&&crypto_hashes1411[slot].handle)++slot;
  if(slot==32||hash_generation1411==UINT32_MAX)error=8;
 }
 if(!error){
  crypto_hash1411 *hash=crypto_hashes1411+slot;
  hash->handle=UINT64_C(0x4348000000000000)|((uint64_t)++hash_generation1411<<5)|slot;
  hash->provider=provider;
  hash->algorithm=algorithm;
  if(algorithm==0x8004u)br_sha1_init(&hash->state.sha1);
  else engine_sha256_init(&hash->state.sha256);
  *out=hash->handle;
 }
 lock_leave142(&crypto_lock1411);
 if(error)last8(error);
 return !error;
}
static int MS f_CryptHashData(HANDLE handle,const void *data,unsigned bytes,unsigned flags){
 if(flags){last8(0x80090009u);return 0;}
 if(bytes&&sys8(W8_SYS_ACCESS,(uintptr_t)data,bytes,1,0,0)){last8(998);return 0;}
 lock_enter142(&crypto_lock1411);
 crypto_hash1411 *hash=crypto_hash_find1411(handle);
 unsigned error=!hash?0x80090002u:hash->finished?0x8009000cu:0;
 if(!error&&bytes){
  if(hash->algorithm==0x8004u)br_sha1_update(&hash->state.sha1,data,bytes);
  else if(!engine_sha256_update(&hash->state.sha256,data,bytes))error=0x80090004u;
 }
 lock_leave142(&crypto_lock1411);
 if(error)last8(error);
 return !error;
}
static int MS f_CryptDestroyHash(HANDLE handle){
 lock_enter142(&crypto_lock1411);
 crypto_hash1411 *hash=crypto_hash_find1411(handle);
 if(hash)crypto_wipe1411(hash,sizeof(*hash));
 lock_leave142(&crypto_lock1411);
 if(!hash)last8(0x80090002u);
 return hash!=0;
}
static unsigned crypto_finish_hash1411(crypto_hash1411 *hash){
 if(hash->finished)return 1;
 if(hash->algorithm==0x8004u){
  br_sha1_out(&hash->state.sha1,hash->digest);
  hash->finished=1;
 }else hash->finished=engine_sha256_final(&hash->state.sha256,hash->digest);
 return hash->finished;
}
static int MS f_CryptVerifySignatureW(HANDLE hash_handle,const uint8_t *signature,
                                       unsigned bytes,HANDLE key_handle,
                                       const uint16_t *description,unsigned flags){
 (void)description;
 if(flags){last8(0x80090009u);return 0;}
 if(!signature||!bytes||bytes>512||
    sys8(W8_SYS_ACCESS,(uintptr_t)signature,bytes,1,0,0)){last8(87);return 0;}
 uint8_t modulus[512],encoded[512],exponent[4],digest[32];
 unsigned error=0;
 lock_enter142(&crypto_lock1411);
 crypto_hash1411 *hash=crypto_hash_find1411(hash_handle);
 const crypto_key1411 *key=crypto_keys1411+(key_handle&31);
 if(!hash)error=0x80090002u;
 else if(hash->algorithm!=0x800cu)error=0x80090008u;
 else if(!key_handle||key->handle!=key_handle||!key->exponent||
         key->provider!=hash->provider)error=0x80090003u;
 else if(!crypto_finish_hash1411(hash))error=0x80090020u;
 else if(key->bytes!=bytes)error=0x80090006u;
 else{
  for(unsigned i=0;i<bytes;++i){
   modulus[i]=key->key[bytes-1-i];
   encoded[i]=signature[bytes-1-i];
  }
  for(unsigned i=0;i<4;++i)exponent[i]=(uint8_t)(key->exponent>>(8*(3-i)));
  memcpy(digest,hash->digest,sizeof(digest));
 }
 lock_leave142(&crypto_lock1411);
 if(!error){
  br_rsa_public_key public_key={modulus,bytes,exponent,sizeof(exponent)};
  uint8_t actual[32];
  if(!br_rsa_i31_pkcs1_vrfy(encoded,bytes,BR_HASH_OID_SHA256,sizeof(actual),&public_key,actual)||
     memcmp(actual,digest,sizeof(digest)))error=0x80090006u;
 }
 if(error)last8(error);
 return !error;
}
static int MS f_CryptVerifySignatureA(HANDLE hash,const uint8_t *signature,
                                      unsigned bytes,HANDLE key,
                                      const char *description,unsigned flags){
 (void)description;
 return f_CryptVerifySignatureW(hash,signature,bytes,key,0,flags);
}
static int MS f_CryptGetHashParam(HANDLE handle,unsigned param,void *out,unsigned *bytes,unsigned flags){
 if(flags||param<1||param>4||param==3){last8(0x80090009u);return 0;}
 if(!bytes||sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){last8(87);return 0;}
 unsigned capacity=*bytes,error=0;
 lock_enter142(&crypto_lock1411);
 crypto_hash1411 *hash=crypto_hash_find1411(handle);
 if(!hash)error=0x80090002u;
 else{
  unsigned digest_bytes=crypto_hash_bytes1411(hash),required=param==2?digest_bytes:4;
  *bytes=required;
  if(out){
   if(capacity<required)error=234;
   else if(sys8(W8_SYS_ACCESS,(uintptr_t)out,required,2,0,0))error=998;
   else if(param==2){
    if(!crypto_finish_hash1411(hash))error=0x80090020u;
    else memcpy(out,hash->digest,required);
   }else{
    unsigned value=param==1?hash->algorithm:digest_bytes;
    memcpy(out,&value,required);
   }
  }
 }
 lock_leave142(&crypto_lock1411);
 if(error)last8(error);
 return !error;
}
static int MS f_CryptSetHashParam(HANDLE handle,unsigned param,const void *data,unsigned flags){
 if(flags||param!=2){last8(0x80090009u);return 0;}
 lock_enter142(&crypto_lock1411);
 crypto_hash1411 *hash=crypto_hash_find1411(handle);
 unsigned error=!hash?0x80090002u:0;
 if(!error){
  unsigned bytes=crypto_hash_bytes1411(hash);
  if(!data||sys8(W8_SYS_ACCESS,(uintptr_t)data,bytes,1,0,0))error=998;
  else{
   memcpy(hash->digest,data,bytes);
   hash->finished=1;
  }
 }
 lock_leave142(&crypto_lock1411);
 if(error)last8(error);
 return !error;
}
static int MS f_CryptSignHashW(HANDLE handle,unsigned spec,const uint16_t *description,
                               unsigned flags,void *signature,unsigned *bytes){
 (void)description;(void)signature;
 if(!bytes||sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){
  last8(87);return 0;
 }
 if(flags){last8(0x80090009u);return 0;}
 lock_enter142(&crypto_lock1411);
 int live=crypto_hash_find1411(handle)!=0;
 lock_leave142(&crypto_lock1411);
 /* Verification contexts never contain an AT_SIGNATURE or AT_KEYEXCHANGE key. */
 last8(!live?0x80090002u:(spec==1||spec==2)?0x8009000du:0x80090003u);
 return 0;
}
static int MS f_CryptDeriveKey(HANDLE provider,unsigned algorithm,HANDLE source,
                                unsigned flags,HANDLE *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(87);return 0;}
 *out=0;
 if(algorithm<0x660e||algorithm>0x6610){last8(0x80090008u);return 0;}
 unsigned size=16+8*(algorithm-0x660e);
 if(flags&&(flags!=(size*8u)<<16)){last8(0x80090009u);return 0;}
 lock_enter142(&crypto_lock1411);
 crypto_hash1411 *hash=crypto_hash_find1411(source);
 unsigned error=!crypto_live1411(provider)?0x80090001u:
                (!hash||hash->provider!=provider)?0x80090002u:
                hash->algorithm!=0x800cu?0x80090008u:
                !crypto_finish_hash1411(hash)?0x80090020u:0;
 int result=0;
 if(!error){
  uint8_t blob[44]={8,2};
  memcpy(blob+4,&algorithm,4);
  memcpy(blob+8,&size,4);
  memcpy(blob+12,hash->digest,size);
  result=f_CryptImportKey(provider,blob,12+size,0,0,out);
  crypto_wipe1411(blob,sizeof(blob));
 }
 lock_leave142(&crypto_lock1411);
 if(error)last8(error);
 return result;
}
