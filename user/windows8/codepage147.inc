/* Selected UTF-8 ACP/OEM and explicit Windows-1252 codec profile. */
#include "../../include/engine/wintext36.h"
#include <engine/winfilecp36.h>
static unsigned MS f_GetOEMCP(void){return WIN_OEMCP36;}
static unsigned MS f_GetACP(void){return WIN_ACP36;}
/* UTF-8 is variable-width, not a Windows double-byte code page. Neither
 * supported explicit encoding has DBCS lead ranges; preserve last error on
 * valid negative results and reject unsupported code pages explicitly. */
static int MS f_IsDBCSLeadByte(uint8_t value){(void)value;return 0;}
static int MS f_IsDBCSLeadByteEx(unsigned cp,uint8_t value){(void)value;if(cp!=0&&cp!=1&&cp!=3&&cp!=65001&&cp!=1252)last8(87);return 0;}
static int MS f_MultiByteToWideChar(unsigned cp,unsigned flags,const char*src,int count,WCHAR*out,int capacity){
 unsigned error=0;
 if(src&&count==-1)count=(int)(len8(src)+1);
 int result=win_mb36(&error,cp,flags,src,count,out,capacity);
 if(error)last8(error);
 return result;
}
int MS f_WideCharToMultiByte(unsigned cp,unsigned flags,const WCHAR*src,int count,char*out,int capacity,const char*default_char,int*used_default){
 unsigned error=0;
 if(src&&count==-1)count=(int)(wlen8(src)+1);
 int result=win_wc36(&error,cp,flags,src,count,out,capacity,default_char,used_default);
 if(error)last8(error);
 return result;
}
#ifdef ENGINE_M14
static int MS f_IsValidCodePage(unsigned cp){return cp==65001||cp==1252;}
static int MS f_GetCPInfo(unsigned cp,void*out){
 if(!out||(cp!=0&&cp!=1&&!f_IsValidCodePage(cp))){last8(87);return 0;}
 unsigned char info[20]={0};unsigned size=cp==1252?1u:4u;memcpy(info,&size,4);info[4]='?';memcpy(out,info,sizeof(info));return 1;
}
#endif
