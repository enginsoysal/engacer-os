/* i386 PROCESS_INFORMATION uses four DWORDs. Keep all generation bits
 * but move the tag outside the i386 event and local thread namespaces. */
#define PROCESS_TAG27 UINT32_C(0x20000000)
static uint32_t duplicate_handle36(const uint32_t *a){
 uint32_t source=a[1],out=0;
 if(!a[3]||!user_access142(a[3],4,2))return pe32_error1410(87,0);
 if(user8(a[3],&out,4,1))return pe32_error1410(998,0);
 if(a[0]!=UINT32_MAX||a[2]!=UINT32_MAX)return pe32_error1410(50,0);
 if(source!=UINT32_MAX&&(source>>30)==3){
  if(a[6]&~2u)return pe32_error1410(50,0);
  if(!(a[6]&2u)&&(a[4]&~0xc0000000u))return pe32_error1410(87,0);
  pipe_cap147 *cap=pipe_find147(active_space142,WPIPE_TAG147|source);
  if(!cap)return pe32_error1410(6,0);
  if(cap->kind>=3)return pe32_error1410(50,0);
  unsigned access=a[6]&2u?cap->access:((a[4]>>31)|((a[4]>>29)&2));
  if(access&~cap->access)return pe32_error1410(5,0);
  uint64_t token=pipe_reference147(active_space142,cap->object,cap->kind,access,!!a[5]);
  if(!token)return pe32_error1410(8,0);
  out=(uint32_t)token;
  if(user8(a[3],&out,4,1)){pipe_close147(active_space142,token);return pe32_error1410(998,0);}
  return 1;
 }
 if(a[5])return pe32_error1410(50,0);
 if(source!=UINT32_MAX&&(source>>29)!=1)return pe32_error1410(6,0);
 uint64_t h=source==UINT32_MAX?UINT64_MAX:W8_PROCESS_TAG|(source&(PROCESS_TAG27-1));
 int64_t copy=duplicate_process36(h,a[4],a[6]);
 if(copy<0)return pe32_error1410((unsigned)-copy,0);
 out=PROCESS_TAG27|((uint32_t)copy&(PROCESS_TAG27-1));
 if(user8(a[3],&out,4,1)){close_process_handle142(copy);return pe32_error1410(998,0);}
 return 1;
}
static uint32_t pe32_process_handle27(trap_frame *frame,unsigned api,const uint32_t *args){
 uint32_t token=args[0];
 uint64_t handle=W8_PROCESS_TAG|(token&(PROCESS_TAG27-1));
 if(api==X86_EXIT_CODE27&&token==UINT32_MAX)handle=UINT64_MAX;
 else if((token>>29)!=1||process_handle_slot142(handle)<0)
  return pe32_error1410(6,api==X86_WAIT24?UINT32_MAX:0);
 if(api==X86_CLOSE_HANDLE1410)
  return close_process_handle142(handle)?pe32_error1410(6,0):1;
 if(api==X86_WAIT24){
  thread142 *t=threads142+current142;
  t->wait_count=1;t->wait_all=0;t->alertable=0;t->wait_handles[0]=W8_WAIT_PROCESS32|handle;
  int64_t status=finish_wait142(frame,t,args[1]);
  return status<0?pe32_error1410((unsigned)-status,UINT32_MAX):(uint32_t)status;
 }
 if(!args[1]||!user_access142(args[1],4,2))return pe32_error1410(998,0);
 int64_t status=process_status142(handle,args[1],api==X86_EXIT_CODE27?1:2);
 if(status<0)return pe32_error1410(status==-5?5:6,0);
 if(status==259){
  uint32_t active=259;
  if(user8(args[1],&active,4,1))return pe32_error1410(998,0);
 }
 return 1;
}

static uint32_t pe32_directory27(const uint32_t *args){
 path_context143 ctx={input8.user_root,input8.product_root,input8.windows_root,m6_volume()->entries,V6_ENTRIES};
 char path[1024];uint16_t out[1024];
 unsigned error=startup_path27(&ctx,path,sizeof(path));
 if(error)return pe32_error1410(error,0);
 unsigned at=0,n=0,bytes=length8(path);
 while(at<bytes){
  uint32_t cp;
  if(!decode_utf8_143(path,bytes,&at,&cp)||!encode_utf16_143(cp,out,1023,&n))
   return pe32_error1410(1113,0);
 }
 if(args[0]<=n)return n+1;
 out[n]=0;
 return user8(args[1],out,2*(n+1),1)?pe32_error1410(998,0):n;
}

/* Extract only the image name. Pass the original argument string intact. */
static unsigned image_name27(const char *line,char *name,unsigned capacity){
 while(*line==' '||*line=='\t')++line;
 unsigned quoted=*line=='"',n=0;
 line+=quoted;
 while(*line&&(quoted?*line!='"':(*line!=' '&&*line!='\t'))){
  if(n+1>=capacity)return 206;
  name[n++]=*line++;
 }
 if(!n||(quoted&&!*line))return 87;
 name[n]=0;return 0;
}

/* Only the text representation differs. Keep the same application
 * admission, ownership checks, start request and real process handles. */
static unsigned process_text36(unsigned narrow,uint32_t address,char *text,unsigned cap){
 if(!narrow)return path_user_string143(address,text,cap);
 unsigned n=0,pos=0;
 while(n<cap){
  if(user8((uint64_t)address+n,text+n,1,0))return 998;
  if(!text[n])break;
  ++n;
 }
 if(n==cap)return 206;
 while(pos<n){
  uint32_t cp;
  if(!decode_utf8_143(text,n,&pos,&cp))return 1113;
 }
 return 0;
}
static uint32_t pe32_spawn27(const uint32_t *a,unsigned narrow){
 uint32_t result[4]={0},startup[17];
 if(!a[9]||!a[8]||(!a[0]&&!a[1]))return pe32_error1410(87,0);
 if(user8(a[9],result,sizeof(result),1)||user8(a[8],startup,sizeof(startup),0))
  return pe32_error1410(998,0);
 if(startup[0]!=sizeof(startup))return pe32_error1410(87,0);
 if(a[2]||a[3]||(a[5]&~(0x04000020u|W8_DETACHED_PROCESS36))||a[6]||(startup[11]&~0x100u))return pe32_error1410(50,0);
 w8_process_request request={0};
 request.flags=a[5];
 request.error_mode148=(a[5]&0x04000000u)?0:__atomic_load_n(&input8.error_mode148,__ATOMIC_ACQUIRE);
 request.inherit147=!!a[4];
 request.startup_flags147=startup[11];
 if(startup[11])for(unsigned i=0;i<3;++i){
  uint32_t token=startup[14+i];
  if(token==UINT32_MAX)request.std_handles147[i]=UINT64_MAX;
  else if(token<=3)request.std_handles147[i]=token;
  else if((token>>30)==3)request.std_handles147[i]=WPIPE_TAG147|token;
  else return pe32_error1410(6,0);
 }
 unsigned error=process_text36(narrow,a[1]?a[1]:a[0],request.command,sizeof(request.command));
 if(error)return pe32_error1410(error,0);
 char image[1024];
 error=a[0]?process_text36(narrow,a[0],image,sizeof(image)):
            image_name27(request.command,image,sizeof(image));
 if(error||!*image)return pe32_error1410(error?error:2,0);
 w8_path_result143 path;
 unsigned leaf=!a[0],dot=0;
 for(unsigned i=0;image[i];++i){
  if(image[i]=='/'||image[i]=='\\'||image[i]==':')leaf=0;
  if(image[i]=='.')dot=1;
 }
 if(leaf&&!dot&&path_append143(image,".exe",sizeof(image)))return pe32_error1410(206,0);
 int64_t status;
 if(leaf&&prefix8(input8.source,input8.product_root)){
  char sibling[1024];
  if(path_copy143(sibling,input8.windows_root,sizeof(sibling))||
     path_append143(sibling,input8.source+length8(input8.product_root),sizeof(sibling)))
   return pe32_error1410(206,0);
  unsigned end=length8(sibling);
  while(end&&sibling[end-1]!='/')--end;
  if(!end||path_copy143(sibling+end,image,sizeof(sibling)-end))return pe32_error1410(206,0);
  status=path_text26(sibling,0,&path,0);
  if(!status&&!find8(path.native))status=path_text26(image,0,&path,0);
 }else status=path_text26(image,0,&path,0);
 if(status)return pe32_error1410((unsigned)-status,0);
 copy8(request.source,path.native,sizeof(request.source));
 if(a[7]&&narrow){
  error=process_text36(1,a[7],image,sizeof(image));
  if(error)return pe32_error1410(error,0);
  status=path_text26(image,0,&path,0);
 }else if(a[7])status=path_user_resolve1410(a[7],0,&path,0);
 else status=path_text26(".",0,&path,0);
 if(status)return pe32_error1410((unsigned)-status,0);
 copy8(request.directory,path.native,sizeof(request.directory));
 request.environment=input8.environment;
 request.environment_bytes=input8.environment_bytes;
 w8_process_result child={0};
 status=launch_process27(request,&child,0,0);
 if(status)return pe32_error1410((unsigned)-status,0);
 result[0]=PROCESS_TAG27|((uint32_t)child.process&(PROCESS_TAG27-1));
 result[1]=PROCESS_TAG27|((uint32_t)child.thread&(PROCESS_TAG27-1));
 result[2]=child.process_id;result[3]=child.thread_id;
 if(user8(a[9],result,sizeof(result),1)){
  close_process_handle142(child.process);close_process_handle142(child.thread);
  return pe32_error1410(998,0);
 }
 return 1;
}
