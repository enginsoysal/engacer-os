/* Shared OLE string representation. GUID fields 1-3 are little-endian. */
#include <engine/windows/guid.h>
#ifdef __i386__
#define GUIDCALL36 WINAPI
static int progid36(const uint16_t *name,void *out){
 static const uint16_t prefix[]=u"Software\\Classes\\",suffix[]=u"\\CLSID";
 const int invalid=(int)0x800401f3u;
 uint16_t key[128];unsigned used=0,n=0;
 while(prefix[used]){key[used]=prefix[used];used++;}
 while(n<64&&name[n]){
  if(name[n]=='/'||name[n]=='\\')return invalid;
  key[used++]=name[n++];
 }
 if(!n||n==64)return invalid;
 for(unsigned i=0;i<sizeof(suffix)/2;i++)key[used++]=suffix[i];
 for(unsigned hive=0;hive<2;hive++){
  unsigned handle=0;
  int rc=bridge.regopen(0x80000001u+hive,key,0,1,&handle);
  if(rc==2||rc==3)continue;
  if(rc)return (int)(0x80070000u|(unsigned)rc);
  uint16_t text[39];unsigned bytes=sizeof(text),type=0;
  rc=bridge.regquery(handle,u"",0,&type,text,&bytes);
  bridge.regclose(handle);
  if(rc||type!=1||bytes!=sizeof(text)||text[38])return invalid;
  uint8_t value[16];
  if(!win_guid_parse(text,38,value))return invalid;
  for(unsigned j=0;j<16;j++)((uint8_t*)out)[j]=value[j];
  return 0;
 }
 return invalid;
}
#else
#define GUIDCALL36 MS
#define progid36 f_CLSIDFromProgID
#endif
static int GUIDCALL36 f_StringFromGUID2(const uint8_t *id,uint16_t *out,int capacity){
 static const uint8_t order[]={3,2,1,0,5,4,7,6,8,9,10,11,12,13,14,15};
 static const uint16_t digits[]=u"0123456789ABCDEF";
 if(!id||!out||capacity<39)return 0;
#ifndef __i386__
 if(!shell_access148(id,16,0)||!shell_access148(out,78,1))return 0;
#endif
 uint16_t text[39];unsigned n=0;text[n++]='{';
 for(unsigned i=0;i<16;i++){
  if(i==4||i==6||i==8||i==10)text[n++]='-';
  unsigned byte=id[order[i]];
  text[n++]=digits[byte>>4];text[n++]=digits[byte&15];
 }
 text[n++]='}';text[n++]=0;
 for(unsigned i=0;i<n;i++)out[i]=text[i];
 return (int)n;
}
static int GUIDCALL36 f_CLSIDFromString(const uint16_t *name,uint8_t *out){
 if(!out)return (int)0x80070057u;
#ifndef __i386__
 if(!shell_access148(out,16,1)||(name&&!shell_access148(name,2,0)))return (int)0x80070057u;
#endif
 uint8_t id[16]={0};
 if(name){
  if(name[0]!='{')return progid36(name,out);
  unsigned n=0;
  while(n<39){
#ifndef __i386__
   if(!shell_access148(name+n,2,0))return (int)0x80070057u;
#endif
   if(!name[n])break;
   n++;
  }
  if(!win_guid_parse(name,n,id))return (int)0x800401f3u;
 }
 for(unsigned i=0;i<16;i++)out[i]=id[i];
 return 0;
}
#undef GUIDCALL36
#ifndef __i386__
#undef progid36
#endif
