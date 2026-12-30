#include "path-core143.inc"
#include <engine/winfilecp36.h>
#include "find-core143.inc"
static unsigned path_user_string143(uint64_t source,char*out,unsigned cap){
 unsigned at=0;
 for(unsigned i=0;i<1024;++i){uint16_t units[2];unsigned count=1;
  if(user8(source+(uint64_t)i*2,units,2,0))return 998;
  if(!units[0]){out[at]=0;return 0;}
  if(units[0]>=0xd800&&units[0]<=0xdbff){if(++i==1024)return 206;if(user8(source+(uint64_t)i*2,units+1,2,0))return 998;count=2;}
  unsigned position=0;uint32_t cp;if(!decode_utf16_143(units,count,&position,&cp))return 1113;
  if(!encode_utf8_143(cp,out,cap-1,&at))return 206;
 }return 206;
}
/* Reconstruct the Windows view of a native startup directory. The kernel
 * checks its native location when admitting a child. */
static unsigned startup_path27(const path_context143 *ctx,char *cwd,unsigned cap){
 const char *current=spaces142[active_space142]->cwd36;
 if(current)return path_copy143(cwd,current,cap);
 const char *path=input8.startup_directory;
 unsigned error;
 if(!*path||prefix8(path,ctx->user)){
  error=path_user_alias143(ctx,cwd,cap);
  path=*path?path+length8(ctx->user):"\\Documents";
 }else if(*ctx->product&&prefix8(path,ctx->product)){
  error=path_copy143(cwd,ctx->windows,cap);
  path+=length8(ctx->product);
 }else return 5;
 if(error)return error;
 error=path_append143(cwd,path,cap);
 if(!error)for(unsigned i=0;cwd[i];++i)if(cwd[i]=='/')cwd[i]='\\';
 return error;
}
/* Only directory identity is visible for ancestors of the private Temp alias.
 * Do not change path8, directory enumeration, or any content grant. */
static unsigned profile_ancestor36(const char *path){
 const char *root=input8.user_root;
 if(!root[0])return 0;
 unsigned n=path_length143(root,256);
 if(!n||n>=256)return 0;
#ifdef ENGINE_M14
 /* An unpublished installer gets private Temp, but its AppData parent
  * is outside the working tree. Only recognize that exact directory. */
 if(setup_scope_active1412()&&!setup_published_scope1412()&&app_temp_enabled1410()&&
    path_length143(path,256)==n+8&&!memcmp(path,root,n)&&equal8(path+n,"/AppData")){
  const v6_entry *owner=find8(root),*entry=find8(path);
  return owner&&owner->kind==2&&entry&&entry->kind==2;
 }
#endif
 while(n&&root[n-1]!='/')--n;
 if(n<=1||!root[n])return 0;
 if(!equal8(root,path)&&(path_length143(path,256)!=n-1||memcmp(root,path,n-1)))return 0;
 const v6_entry *owner=find8(root),*entry=find8(path);
 return owner&&owner->kind==2&&entry&&entry->kind==2;
}
static int64_t path_text26(const char *text,uint64_t directory,w8_path_result143 *result,uint64_t flags){
 char cwd[1024];
 unsigned error;
 path_context143 context={input8.user_root,input8.product_root,input8.windows_root,m6_volume()->entries,V6_ENTRIES};
 if(directory)error=path_user_string143(directory,cwd,sizeof(cwd));
 else error=startup_path27(&context,cwd,sizeof(cwd));
 if(error)return -(int64_t)error;
#ifdef ENGINE_M14
 const unsigned identity_only=flags==8;
 if(identity_only){
  flags=0;
  char clean[1024],user[512];
  unsigned used=0;
  error=path_normalize143(text,cwd,0,clean);
  if(error)return -(int64_t)error;
  if(path_user_alias143(&context,user,sizeof(user)))return -206;
  unsigned parent=path_length143(user,sizeof(user));
  while(parent&&user[parent-1]!='\\')parent--;
  if(parent)user[parent-1]=0;
  if(parent&&path_prefix143(clean,user,&used)&&!clean[used]){
   unsigned n=path_length143(context.user,256);
   if(n>=256)return -206;
   while(n&&context.user[n-1]!='/')n--;
   if(n<=1)return -5;
   memset(result,0,sizeof(*result));
   memcpy(result->native,context.user,n-1);
   if(!profile_ancestor36(result->native))return -5;
   for(unsigned j=0;j<used;j++)result->windows[j]=(uint8_t)user[j];
   return 0;
  }
 }
 unsigned compat=spaces142[active_space142]->compat_x86;
 if(app_temp_enabled1410()){
  char temporary[256],assembly[256],appdata[256];
  app_work_root1411("Temp/",temporary);
  app_work_root1411("Assembly/",assembly);
  app_work_root1411("AppData/",appdata);
  error=path_policy_with_temp1410(&context,text,cwd,(unsigned)flags,result,temporary,assembly,
                                 app_data_enabled261207()?appdata:0,compat);
  if(error==5&&setup_scope_active1412()){
   char drive[256];
   setup_stage_root1412(drive);
   error=path_append143(drive,"/Drive",sizeof(drive));
   if(error)return -(int64_t)error;
   /* Unsupported absolute C: destinations in a reviewed setup resolve to
    * its owner's private scratch drive. Normal app path grants still apply. */
   path_context143 staging=context;
   staging.product=drive;
   staging.windows="C:";
   error=path_policy_with_temp1410(&staging,text,cwd,(unsigned)flags,result,0,0,0,compat);
   if(error)return -(int64_t)error;
   if(!prefix8(result->native,drive))return -5;
   if(!find8(drive)){
    error=protected_prepare143(drive);
    if(error)return -(int64_t)error;
   }
  }
  if(error)return -(int64_t)error;
  const char *work=prefix8(result->native,temporary)?temporary:
                   prefix8(result->native,assembly)?assembly:
                   prefix8(result->native,appdata)?appdata:0;
  if(work&&app_work_grant1411(result->native)){
   const v6_entry *bundle=find8(input8.product_root);
   if(!bundle||bundle->kind!=2)return -3;
   if(!find8(work))error=protected_prepare143(work);
   if(!error&&work==appdata){
    static const char *const folders[]={"/Local","/LocalLow","/Roaming"};
    unsigned prepared=0;
    for(unsigned i=0;i<sizeof(folders)/sizeof(folders[0])&&!error;++i){
     char folder[256];copy8(folder,appdata,sizeof(folder));
     error=path_append143(folder,folders[i],sizeof(folder));
     if(!error&&!find8(folder)){error=protected_prepare143(folder);prepared=1;}
    }
    if(!error&&prepared)
     error=path_policy_with_temp1410(&context,text,cwd,(unsigned)flags,result,temporary,assembly,appdata,compat);
   }
  }
 }else if(compat)error=path_policy_with_temp1410(&context,text,cwd,(unsigned)flags,result,0,0,0,compat);
 else
#endif
 error=path_policy143(&context,text,cwd,(unsigned)flags,result);
 if(error)return -(int64_t)error;
 if(!(flags&2)&&!path8(result->native,0)){
#ifdef ENGINE_M14
  if(identity_only&&profile_ancestor36(result->native))return 0;
#endif
  return -5;
 }
 return 0;
}
static int64_t path_user_resolve1410(uint64_t name,uint64_t directory,w8_path_result143 *result,uint64_t flags){
 if(flags!=8&&(flags&~UINT64_C(7)))return -87;
 char text[2048];
 unsigned error=path_user_string143(name,text,sizeof(text));if(error)return -(int64_t)error;
 return path_text26(text,directory,result,flags);
}
#ifdef ENGINE_M14
static int64_t path_ansi_mode36(uint32_t name,w8_path_result143 *result,uint64_t flags){
 char text[1024];
 if(string8(name,text,sizeof(text)))return -998;
 /* The V6 path resolver consumes UTF-8. Validate the entire input
  * before resolving or creating anything. Never substitute a filename. */
 if(win_file_cp36(spaces142[active_space142]->file_oem36)!=65001)return -87;
 unsigned bytes=0,at=0,scalar;
 while(text[bytes])++bytes;
 while(at<bytes)if(!decode_utf8_143(text,bytes,&at,&scalar))return -1113;
 return path_text26(text,0,result,flags);
}
static int64_t path_ansi26(uint32_t name,w8_path_result143 *result){
 return path_ansi_mode36(name,result,0);
}
#endif
static int64_t path_syscall143(uint64_t name,uint64_t directory,uint64_t output,uint64_t flags){
 w8_path_result143 result;
 int64_t status=path_user_resolve1410(name,directory,&result,flags);
 return status?status:user8(output,&result,sizeof(result),1)?-998:0;
}
static int64_t text_compare143(uint64_t first,uint64_t second){
 char a[1024],b[1024];unsigned error=path_user_string143(first,a,sizeof(a));if(!error)error=path_user_string143(second,b,sizeof(b));if(error)return -(int64_t)error;
 unsigned at=0,bt=0,an=length8(a),bn=length8(b);
 while(at<an&&bt<bn){uint32_t x,y;if(!decode_utf8_143(a,an,&at,&x)||!decode_utf8_143(b,bn,&bt,&y))return -1113;x=fold143(x);y=fold143(y);if(x!=y)return x<y?1:2;}
 return at==an&&bt==bn?0:at==an?1:2;
}
static int64_t text_find143(uint64_t pattern_address,uint64_t name_address){
 char pattern[256],name[256];char*outputs[]={pattern,name};uint64_t inputs[]={pattern_address,name_address};unsigned lengths[2]={0};
 for(unsigned item=0;item<2;++item){unsigned at=0;for(;at<256;++at){if(user8(inputs[item]+at,outputs[item]+at,1,0))return -998;if(!outputs[item][at])break;}if(at==256)return -206;lengths[item]=at;}
 unsigned matched=0,error=find_match_core143(pattern,lengths[0],name,lengths[1],&matched);return error?-(int64_t)error:matched;
}
