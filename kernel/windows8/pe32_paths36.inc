/* Translate only the i386 call frame. Keep the existing file grants,
 * generation checks, sharing rules, metadata and V6 operations. */
static uint32_t pe32_path_op36(unsigned api,const uint32_t *args){
 unsigned narrow=1;
 switch(api){
 case X86_GETATTR_A36:api=X86_GETATTR36;break;
 case X86_SETATTR_A36:api=X86_SETATTR36;break;
 case X86_MKDIR_A36:api=X86_MKDIR36;break;
 case X86_RMDIR_A36:api=X86_RMDIR36;break;
 case X86_DELETE_A36:api=X86_DELETE36;break;
 case X86_MOVE_A36:api=X86_MOVE36;break;
 case X86_MOVEEX_A36:api=X86_MOVEEX36;break;
 default:narrow=0;break;
 }
 uint32_t failure=api==X86_GETATTR36?UINT32_MAX:0;
 if((api==X86_MKDIR36&&args[1])||(api==X86_MOVEEX36&&(args[2]&~1u)))
  return pe32_error1410(50,failure);
 w8_path_result143 source;
 if(narrow&&!args[0])return pe32_error1410(87,failure);
 int64_t status=narrow?path_ansi26(args[0],&source):path_user_resolve1410(args[0],0,&source,0);
 if(status)return pe32_error1410((unsigned)-status,failure);
 const char *path=source.native;
 unsigned error=0;
 switch(api){
 case X86_MKDIR36:case X86_RMDIR36:
  status=directory_change36(path,api==X86_MKDIR36?16:17);
  if(status<0)error=(unsigned)-status;
  break;
 case X86_MOVE36:case X86_MOVEEX36:{
  w8_path_result143 destination;
  if(narrow&&!args[1])return pe32_error1410(87,0);
  status=narrow?path_ansi_mode36(args[1],&destination,4):path_user_resolve1410(args[1],0,&destination,4);
  if(status)return pe32_error1410((unsigned)-status,0);
  error=file_move143(path,destination.native,api==X86_MOVE36?0:args[2]);
  break;
 }
 case X86_SETATTR36:error=file_attributes143(path,args[1]);break;
 case X86_GETATTR36:case X86_DELETE36:{
  if(!path8(path,0))return pe32_error1410(5,failure);
  const v6_entry *entry=find8(path);
  if(!entry)return pe32_error1410(2,failure);
  w8_file_info info;
  error=information8(entry,&info);
  if(error)break;
  if(api==X86_GETATTR36)return info.attributes;
  error=info.kind==1?file_delete143(path):5;
  break;
 }
 default:return pe32_error1410(50,failure);
 }
 return error?pe32_error1410(error,failure):1;
}
