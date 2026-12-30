/* Local RPC UUID text operations. No RPC transport is advertised. */
static int rpc_parse36(const void *src,unsigned wide,uint8_t *out){
 if(!out||!shell_access148(out,16,1))return 87;
 uint8_t bytes[16]={0};
 if(src){
  WCHAR text[38];text[0]='{';text[37]='}';
  for(unsigned i=0;i<=36;++i){
   unsigned c=wide?((const WCHAR*)src)[i]:((const uint8_t*)src)[i];
   if(i==36){if(c)return 1705;break;}
   if(!c||c>127)return 1705;
   text[i+1]=(WCHAR)c;
  }
  if(!win_guid_parse(text,38,bytes))return 1705;
 }
 memcpy(out,bytes,16);return 0;
}
static int MS rpc_UuidFromStringA36(const char *src,uint8_t *id){return rpc_parse36(src,0,id);}
static int MS rpc_UuidFromStringW36(const WCHAR *src,uint8_t *id){return rpc_parse36(src,1,id);}
static int rpc_format36(const uint8_t *id,unsigned wide,void **out){
 if(!out||!shell_access148(out,sizeof(*out),1))return 87;
 static const uint8_t nil[16]={0};
 WCHAR text[39];
 if(!f_StringFromGUID2(id?id:nil,text,39))return 87;
 void *p=alloc8(wide?74:37);
 if(!p){*out=0;return 14;}
 for(unsigned i=0;i<=36;++i){
  unsigned c=i==36?0:text[i+1];
  if(c>='A'&&c<='F')c+=32;
  if(wide)((WCHAR*)p)[i]=(WCHAR)c;else ((char*)p)[i]=(char)c;
 }
 *out=p;return 0;
}
static int MS rpc_UuidToStringA36(const uint8_t *id,void **out){return rpc_format36(id,0,out);}
static int MS rpc_UuidToStringW36(const uint8_t *id,void **out){return rpc_format36(id,1,out);}
static int MS rpc_RpcStringFreeA36(void **p){
 if(!p||!shell_access148(p,sizeof(*p),1))return 87;
 if(*p)free8(*p);
 *p=0;return 0;
}
static int MS rpc_RpcStringFreeW36(void **p){return rpc_RpcStringFreeA36(p);}
