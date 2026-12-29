#include <engine/winpidl36.h>
static unsigned pe32_folder_path36(unsigned csidl,uint16_t *wide){
 if((csidl&~0xf0ffu)||((csidl&0xc000)==0xc000))return 0x80070057u;
 unsigned id=csidl&255;
 const char *suffix=folder_suffix36(id);
 if(!suffix)return id>0x3f?0x80070057u:0x80004001u;
 char alias[512];
 path_context143 ctx={input8.user_root,input8.product_root,input8.windows_root,0,0};
 if(path_user_alias143(&ctx,alias,sizeof(alias)))return 0x800700ceu;
 unsigned root=length8(alias);
 if(path_append143(alias,suffix,sizeof(alias)))return 0x800700ceu;
 unsigned n=length8(alias);
 for(unsigned i=0;i<n;++i)if(alias[i]=='/')alias[i]='\\';
 if(!(csidl&0x4000)){
  w8_path_result143 path;
  for(unsigned i=root;i<=n;++i){
   if(i<n&&(!(csidl&0x8000)||alias[i]!='\\'||i==root))continue;
   char save=alias[i];alias[i]=0;
   int64_t status=path_text26(alias,0,&path,0);
   alias[i]=save;
   if(status)return 0x80070000u|(unsigned)-status;
   const v6_entry *entry=find8(path.native);
   if(!entry&&(csidl&0x8000)){
    status=directory_change36(path.native,16);
    if(status)return 0x80070000u|(unsigned)-status;
    entry=find8(path.native);
   }
   if(!entry)return 0x80070003u;
   if(entry->kind!=2)return 0x8007010bu;
  }
 }
 unsigned at=0,count=0;
 while(at<n){
  uint32_t cp;
  if(!decode_utf8_143(alias,n,&at,&cp)||!encode_utf16_143(cp,wide,259,&count))return 0x800700ceu;
 }
 wide[count]=0;
 return 0;
}
static uint32_t pe32_folder36(unsigned api,const uint32_t *a){
 if(api==X86_TASK_FREE36){
  if(!slab_release36(a[0],2))return pe32_error1410(487,0);
  return 0;
 }
 if(api==X86_TASK_ALLOC36)return slab_alloc36(a[0]?a[0]:1,2);
 folder_item36 item={0};
 if(api==X86_PIDL_PATH36){
  uint16_t size=0;
  if(!a[0]||!a[1]||user8(a[0],&size,2,0))return 0;
  unsigned bytes=size+2u;
  if(bytes>sizeof(item)||user8(a[0],&item,bytes,0))return 0;
  unsigned length=folder_parse36(&item,bytes);
  return length&&!user8(a[1],item.path,length,1);
 }
 unsigned location=api==X86_PIDL36;
 uint32_t output=location?a[2]:a[4],zero=0;
 if(!output||user8(output,&zero,location?4:2,1))return 0x80070057u;
 if(!location&&a[2])return 0x80070005u;
 if(!location&&a[3]>1)return 0x80070057u;
 unsigned result=pe32_folder_path36(a[1],item.path);
 if(result)return result;
 unsigned bytes=folder_pack36(&item);
 if(!bytes)return 0x800700ceu;
 if(!location)return user8(output,item.path,bytes-6,1)?0x800703e6u:0;
 uint32_t p=slab_alloc36(bytes,2);
 if(!p)return 0x8007000eu;
 if(user8(p,&item,bytes,1)||user8(output,&p,4,1)){
  slab_release36(p,2);return 0x800703e6u;
 }
 return 0;
}
