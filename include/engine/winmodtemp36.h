#ifndef ENGINE_WINMODTEMP36_H
#define ENGINE_WINMODTEMP36_H
#include <engine/sha256.h>
/* Inverse of the private Temp mapping for names of already loaded modules.
 * No disk lookup, directory creation, environment or new access grant. */
static inline unsigned module_temp_alias36(const char *path,const char *product,
                                           const char *user,char *out,unsigned cap){
 const char *p=path,*start=user,*name=user;
 if(!*product||!*user)return 0;
 for(;*product;++product)if(*p++!=*product)return 0;
 for(const char *s="/.Engacer/Temp/";*s;++s)if(*p++!=*s)return 0;
 for(;*user;++user)if(*user=='/')name=user+1;
 if(!*name)return 0;
 uint8_t digest[32];
 engine_sha256(start,(size_t)(user-start),digest);
 const char *hex="0123456789abcdef";
 for(unsigned i=0;i<16;++i){
  if(*p++!=hex[digest[i]>>4]||*p++!=hex[digest[i]&15])return 0;
 }
 if(*p!='/'||!p[1])return 0;
 const char *parts[]={"C:\\Users\\",name,"\\AppData\\Temp",p};
 unsigned n=0;
 for(unsigned i=0;i<4;++i)for(const char *s=parts[i];*s;++s){
  if(n+1>=cap)return 206;
  out[n++]=*s=='/'?'\\':*s;
 }
 out[n]=0;
 return 1;
}
#endif
