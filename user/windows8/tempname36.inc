/* CREATE_NEW is the authority for uniqueness, even between tasks. */
#include "temp-format36.h"
static unsigned temp_sequence36;
static unsigned WINAPI tempname36(const u16 *directory,const u16 *prefix,unsigned unique,u16 *out){
 if(!directory||!prefix||!out)return fail(87);
 unsigned dn=0;
 while(directory[dn])if(++dn>246)return fail(111);
 u16 folder[512],name[260];
 unsigned fn=bridge.fullpath(directory,512,folder,0);
 if(!fn)return 0;
 if(fn>=512)return fail(206);
 for(unsigned attempt=0;attempt<65535;attempt++){
  unsigned number=unique;
  if(!unique){
   number=__atomic_add_fetch(&temp_sequence36,1,__ATOMIC_RELAXED)&65535;
   if(!number){attempt--;continue;}
  }
  unsigned used=0;
  unsigned error=temp_format36(folder,fn,prefix,number,name,&used);
  if(error)return fail(error);
  if(!unique){
   unsigned h=bridge.createfile(name,0x40000000u,0,0,1,128,0);
   if(h==UINT32_MAX){if(bridge.last()==80)continue;return 0;}
   if(!bridge.closefile(h))return 0;
  }
  for(unsigned i=0;i<=used;i++)out[i]=name[i];
  return number;
 }
 return fail(80);
}
