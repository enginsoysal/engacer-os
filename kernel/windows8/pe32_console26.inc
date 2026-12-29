/* Console calls shared by installed i386 programs and child processes.
 * The command line is the validated startup UTF-8 buffer. Other ANSI calls support the ASCII subset. Reject other encodings
 * instead of silently rewriting a path or an environment variable. */
/* A snapshot and an atomic whole-block replacement use the same backing
 * pages as an inherited environment. The CRT startup vector remains separate. */
static uint32_t pe32_env_block36(uint32_t buffer,unsigned units){
 if(!buffer||units>W8_ENVIRONMENT_LIMIT143/2)return pe32_error1410(87,0);
 uint64_t address=UINT32_C(0x5fb00000);
 unsigned bytes=units?units*2:input8.environment_bytes;
 if(!bytes){
  uint32_t empty=0;
  return user8(buffer,&empty,4,1)?pe32_error1410(998,0):2;
 }
 if(units){
  w8_process_request request={.environment=buffer,.environment_bytes=bytes};
  unsigned error=environment_validate143(&request);
  if(error)return pe32_error1410(error,0);
  if(!input8.environment&&map8(address,W8_ENVIRONMENT_LIMIT143,3))return pe32_error1410(8,0);
 }
 uint64_t source=units?buffer:input8.environment,destination=units?address:buffer;
 if(!user_access142(source,bytes,1)||!user_access142(destination,bytes,2))return pe32_error1410(998,0);
 for(unsigned off=0;off<bytes;){
  unsigned take=bytes-off;if(take>sizeof(io8))take=sizeof(io8);
  if(user8(source+off,io8,take,0)||user8(destination+off,io8,take,1))return pe32_error1410(998,0);
  off+=take;
 }
 if(units){input8.environment=address;input8.environment_bytes=bytes;}
 return bytes/2;
}
static unsigned pe32_env_lookup32(const char *key,unsigned n,unsigned *start,unsigned *count){
 uint32_t units=input8.environment_bytes/2;
 for(unsigned off=0;off<units;){
  unsigned match=1,index=0,value=0;
  uint16_t c;
  for(;;){
   if(off>=units||user8(input8.environment+2*off++,&c,2,0))return 998;
   if(!c)break;
   if(value)continue;
   if(c=='='){value=off;continue;}
   unsigned want=index<n?(uint8_t)key[index]:0;
   if(c>='a'&&c<='z')c-=32;
   if(want>='a'&&want<='z')want-=32;
   if(c!=want)match=0;
   ++index;
  }
  if(!match||!value||index!=n)continue;
  *start=value;*count=off-value;
  return 0;
 }
 return 203;
}
/* Use the process environment when supplied, otherwise the profile's
 * virtual Temp path. Opening the returned path applies app ownership. */
static uint32_t pe32_temp32(const uint32_t *args,unsigned narrow){
 if(args[0]&&!args[1])return pe32_error1410(87,0);
 const char *names[]={"TMP","TEMP","USERPROFILE"};
 char path[2048]={0};
 for(unsigned i=0;i<3;++i){
  unsigned at,size;
  unsigned error=pe32_env_lookup32(names[i],length8(names[i]),&at,&size);
  if(error==203||(!error&&size==1))continue;
  if(error)return pe32_error1410(error,0);
  if(size>512)return pe32_error1410(206,0);
  error=path_user_string143(input8.environment+2*at,path,sizeof(path));
  if(error)return pe32_error1410(error,0);
  break;
 }
 if(!path[0]){
  path_context143 ctx={.user=input8.user_root};
  if(path_user_alias143(&ctx,path,sizeof(path))||
     path_append143(path,"\\AppData\\Temp",sizeof(path)))return pe32_error1410(206,0);
 }
 w8_path_result143 resolved={0};
 int64_t status=path_text26(path,0,&resolved,2);
 if(status)return pe32_error1410((unsigned)-status,0);
 unsigned n=0;
 while(n<260&&resolved.windows[n])++n;
 if(!n||resolved.windows[n])return pe32_error1410(206,0);
 if(resolved.windows[n-1]!='\\')resolved.windows[n++]='\\';
 if(n>260)return pe32_error1410(206,0);
 if(narrow){
  unsigned pos=0,bytes=0;
  while(pos<n){
   uint32_t cp;
   if(!decode_utf16_143(resolved.windows,n,&pos,&cp)||
      !encode_utf8_143(cp,path,sizeof(path)-1,&bytes))return pe32_error1410(1113,0);
  }
  path[bytes]=0;
  if(args[0]<=bytes)return bytes+1;
  return user8(args[1],path,bytes+1,1)?pe32_error1410(998,0):bytes;
 }
 if(args[0]<=n)return n+1;
 resolved.windows[n]=0;
 return user8(args[1],resolved.windows,2*(n+1),1)?pe32_error1410(998,0):n;
}
static uint32_t environment26(const uint32_t *a){
 char key[256];
 if(string8(a[0],key,sizeof(key)))return pe32_error1410(998,0);
 unsigned n=length8(key);
 if(!n)return pe32_error1410(87,0);
 for(unsigned i=0;i<n;++i)if((uint8_t)key[i]>=128)return pe32_error1410(1113,0);
 unsigned value,size;
 unsigned error=pe32_env_lookup32(key,n,&value,&size);
 if(error)return pe32_error1410(error,0);
 uint16_t c;
  if(a[2]<size)return size;
  if(!user_access142(a[1],size,2))return pe32_error1410(998,0);
  char bytes[2048];
  if(size>sizeof(bytes))return pe32_error1410(206,0);
  for(unsigned i=0;i<size;++i){
   if(user8(input8.environment+2*(value+i),&c,2,0))return pe32_error1410(998,0);
   if(c>=128)return pe32_error1410(1113,0);
   bytes[i]=(char)c;
  }
  return user8(a[1],bytes,size,1)?pe32_error1410(998,0):pe32_error1410(0,size-1);
}
static uint32_t clamp26(uint64_t n){return n>UINT32_MAX?UINT32_MAX:(uint32_t)n;}
static uint32_t pe32_console26(unsigned api,const uint32_t *a){
 if(api==X86_COMMAND_A26)return COMMAND_A26;
 if(api==X86_ENV26)return environment26(a);
 if(api==X86_SEEK26){
  int file=file_handle143(a[0]);
  if(file<0)return pe32_error1410(6,UINT32_MAX);
  int64_t distance=(int32_t)a[1];
  if(a[2]){
   uint32_t high;
   if(!user_access142(a[2],4,3)||user8(a[2],&high,4,0))return pe32_error1410(998,UINT32_MAX);
   distance=(int64_t)(((uint64_t)high<<32)|a[1]);
  }
  int64_t result=file_seek143((unsigned)file,distance,a[3]);
  if(result<0)return pe32_error1410((unsigned)-result,UINT32_MAX);
  uint32_t high=(uint32_t)((uint64_t)result>>32);
  if(a[2]&&user8(a[2],&high,4,1))return pe32_error1410(998,UINT32_MAX);
  return pe32_error1410(0,(uint32_t)result);
 }
 if(api==X86_TIME26){
  clock7_time utc;
  if(clock7_read(&utc))return pe32_error1410(31,0);
  uint16_t time[8]={utc.year,utc.month,(utc.days+6u)%7u,utc.day,utc.hour,utc.minute,utc.second,0};
  if(!user_access142(a[0],sizeof(time),2)||user8(a[0],time,sizeof(time),1))return pe32_error1410(998,0);
  return 0;
 }
 if(api==X86_MEMORY26||api==X86_MEMORY_EX36){
  page_stats p=pages_stats();
  uint64_t total=(uint64_t)p.total_pages*4096,used=(uint64_t)p.current_pages*4096;
  uint32_t available=clamp26(total>used?total-used:0);
  uint32_t arena=PE32_BLOCKS22*65536u,remaining=arena;
  uint16_t *regions=spaces142[active_space142]->compat_regions22;
  if(regions)for(unsigned i=0;i<PE32_BLOCKS22;++i)remaining-=((regions[i]+15u)/16u)*65536u;
  uint32_t load=total?clamp26(used*100/total):0;
  if(api==X86_MEMORY_EX36){
   uint32_t length;
   if(!a[0]||!user_access142(a[0],64,3)||user8(a[0],&length,4,0)||length!=64)
    return pe32_error1410(87,0);
   /* No swap backing. The commit budget follows physical memory.
    * The virtual budget follows the i386 allocation arena. */
   uint64_t free_bytes=total>used?total-used:0;
   uint64_t values[8]={64|((uint64_t)load<<32),total,free_bytes,total,free_bytes,arena,remaining,0};
   return user8(a[0],values,sizeof(values),1)?pe32_error1410(998,0):1;
  }
  uint32_t status[8]={32,load,clamp26(total),available,
                      clamp26(total),available,arena,remaining};
  if(!user_access142(a[0],32,2)||user8(a[0],status,32,1))return pe32_error1410(998,0);
  return 0;
 }
 return pe32_error1410(50,0);
}
