/* Filesystem executable "open" only. Route into the same process, image,
 * ownership and environment checks as CreateProcess. No verb substitution. */
typedef struct {
 uint32_t size,mask;
 uint64_t hwnd,verb,file,parameters,directory;
 int32_t show;uint32_t padding;
 uint64_t instance,id_list,class_name,class_key;
 uint32_t hot_key,reserved;
 uint64_t icon,process;
} shell_execute64_36;
typedef struct {
 uint32_t size,mask,hwnd,verb,file,parameters,directory,show,instance,
          id_list,class_name,class_key,hot_key,icon,process;
} shell_execute32_36;
_Static_assert(sizeof(shell_execute64_36)==112&&sizeof(shell_execute32_36)==60,"SHELLEXECUTEINFOW");
static unsigned shell_launch36(const shell_execute64_36*s,uint64_t*process){
 if(s->hwnd||(s->mask&~0x440u)||s->show!=1)return 50;
 if(!s->file)return 87;
 char text[1024];unsigned error;
 if(s->verb){
  error=path_user_string143(s->verb,text,sizeof(text));
  if(error)return error;
  if(*text&&equal_utf8_143(text,length8(text),"open",4)!=1)return 50;
 }
 error=path_user_string143(s->file,text,sizeof(text));
 if(error)return error;
 unsigned n=length8(text);
 if(!n)return 2;
 if(n<7||text[1]!=':'||(text[2]!='\\'&&text[2]!='/')||
    equal_utf8_143(text+n-4,4,".exe",4)!=1)return 50;
 for(unsigned i=0;i<n;++i)if(text[i]=='"'||text[i]=='*'||text[i]=='?'||(uint8_t)text[i]<32)return 123;
 w8_process_request request={0};
 w8_path_result143 path;
 int64_t status=path_text26(text,0,&path,0);
 if(status)return (unsigned)-status;
 copy8(request.source,path.native,sizeof(request.source));
 if(n+3>sizeof(request.command))return 206;
 request.command[0]='"';
 memcpy(request.command+1,text,n);
 request.command[n+1]='"';
 if(s->parameters){
  error=path_user_string143(s->parameters,text,sizeof(text));
  if(error)return error;
  if(*text){
   if(n+4+length8(text)>sizeof(request.command))return 206;
   request.command[n+2]=' ';
   memcpy(request.command+n+3,text,length8(text)+1);
  }
 }
 status=s->directory?path_user_resolve1410(s->directory,0,&path,0):path_text26(".",0,&path,0);
 if(status)return (unsigned)-status;
 copy8(request.directory,path.native,sizeof(request.directory));
 request.environment=input8.environment;request.environment_bytes=input8.environment_bytes;
 request.error_mode148=input8.error_mode148;
 w8_process_result child={0};
 status=launch_process27(request,&child,0,0);
 if(status)return (unsigned)-status;
 close_process_handle142(child.thread);
 if(s->mask&0x40u)*process=child.process;
 else close_process_handle142(child.process);
 return 0;
}
static unsigned shell_execute36(uint64_t address,unsigned compat){
 shell_execute64_36 s={0};
 unsigned bytes=compat?sizeof(shell_execute32_36):sizeof(s),size;
 if(!address)return 87;
 if(user8(address,&size,4,0))return 998;
 if(size!=bytes)return 87;
 if(!user_access142(address,bytes,2))return 998;
 if(compat){
  shell_execute32_36 b;
  if(user8(address,&b,bytes,0))return 998;
  s.mask=b.mask;s.hwnd=b.hwnd;s.verb=b.verb;s.file=b.file;s.parameters=b.parameters;
  s.directory=b.directory;s.show=(int32_t)b.show;
 }else if(user8(address,&s,bytes,0))return 998;
 uint64_t handle=0;
 unsigned error=shell_launch36(&s,&handle);
 /* Legacy hInstApp is a status code greater than 32 on success. */
 uint64_t code=error?(error==2||error==3||error==8?error:error==193?11:5):33;
 uint64_t exposed=compat&&handle?(handle&UINT64_C(0x1fffffff))|UINT64_C(0x20000000):handle;
 unsigned width=compat?4:8;
 if(user8(address+(compat?32:56),&code,width,1)||
    user8(address+bytes-width,&exposed,width,1)){
  if(handle)close_process_handle142(handle);
  return 998;
 }
 return error;
}
