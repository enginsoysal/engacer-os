/* Type 1026 is a synchronous deferred Binary-table EXE, impersonated.
 * The reviewed package supplies one expected stdout digest. No authority
 * can be requested by the command line or by an MSI property. */
#define MSI_EXE_PATH19 "/.EngacerMSI/stage/action.exe"
static int hex19(char ch){
 if(ch>='0'&&ch<='9')return ch-'0';
 if(ch>='a'&&ch<='f')return ch-'a'+10;
 if(ch>='A'&&ch<='F')return ch-'A'+10;
 return -1;
}
static unsigned expected19(msia_plan147 *p,uint8_t out[32]){
 const char *s=msip_get147(&p->properties,"ENGACER_STDOUT_SHA256");
 if(len8(s)!=64)return 87;
 for(unsigned i=0;i<32;++i){
  int high=hex19(s[i*2]),low=hex19(s[i*2+1]);
  if(high<0||low<0)return 87;
  out[i]=(uint8_t)(high*16+low);
 }
 uint8_t empty[32];engine_sha256("",0,empty);
 return !memcmp(out,empty,32)?87:0;
}
static unsigned command19(msia_plan147 *p,const msia_action147 *a,char command[1200]){
 char args[1200];uint8_t expected[32];
 if(expected19(p,expected)||msia_format147(p,a->target,args,sizeof(args)))return 87;
 if(len8(p->program_alias)+len8(args)+sizeof(MSI_EXE_PATH19)+3>1200)return 206;
 copy8(command,"\"",1200);
 append8(command,p->program_alias,1200);
 append8(command,"\\.EngacerMSI\\stage\\action.exe\"",1200);
 if(args[0]){append8(command," ",1200);append8(command,args,1200);}
 return 0;
}
static unsigned stream19(const msia_action147 *a,const char *path,unsigned write){
 char name[128]="Binary.";
 if(len8(a->source)>=sizeof(name)-7)return 87;
 append8(name,a->source,sizeof(name));
 msi8_stream_reader r;
 if(!msi8_open_stream(name,&r))return 13;
 w8_file_info info;
 int h=-1;
 unsigned status=0;
 if(write){
  if(!stat8(path,&info))status=80;
  else if((h=open8(path,2))<0)status=5;
 }else if(stat8(path,&info)||info.kind!=1||info.size!=r.bytes)status=2;
 uint8_t block[4096],hash[32],actual[32];
 engine_sha256_context sha;engine_sha256_init(&sha);
 unsigned bytes=(unsigned)r.bytes;
 for(unsigned at=0;!status&&at<bytes;){
  unsigned n=bytes-at;if(n>sizeof(block))n=sizeof(block);
  if(!msi8_read_stream(&r,at,block,n)||!engine_sha256_update(&sha,block,n))status=23;
  else if(write&&write8(h,block,n)!=(int)n)status=29;
  at+=n;
 }
 msi8_close_stream(&r);
 if(h>=0){
  if(status)sys8(W8_SYS_CLOSE,(unsigned)h,1,0,0,0);
  else if(close8(h))status=1117;
 }
 if(status)return status;
 if(!engine_sha256_final(&sha,hash))return 23;
 status=msif_hash147(path,bytes,actual);
 if(status)return status;
 return memcmp(actual,hash,32)?(write?23:2):0;
}
static unsigned run19(msia_plan147 *p,unsigned index,const msica_item147 *item){
 if(job8->command!=W8_INSTALL||!item||item->operation!=19)return 5;
 w8_process_request req={0};w8_process_result child={0};
 uint8_t expected[32],digest[32];
 if(expected19(p,expected)||len8(p->product_root)+sizeof(MSI_EXE_PATH19)>sizeof(req.source))return 87;
 copy8(req.directory,p->product_root,sizeof(req.directory));
 copy8(req.source,p->product_root,sizeof(req.source));
 append8(req.source,MSI_EXE_PATH19,sizeof(req.source));
 copy8(req.command,item->data,sizeof(req.command));
 char dir[256];copy8(dir,p->product_root,sizeof(dir));append8(dir,"/.EngacerMSI/stage",sizeof(dir));
 unsigned status=msif_directory147(dir);
 if(!status)status=stream19(p->actions+index,req.source,1);
 if(status)return status;
 int64_t result=(int64_t)sys8(W8_SYS_MSI_CHILD19,(uintptr_t)&req,(uintptr_t)&child,0,0,0);
 if(result)status=result<0?(unsigned)-result:13;
 else{
  unsigned code=0;
  sys8(W8_SYS_PROCESS_CLOSE,child.thread,0,0,0,0);
  do{
   result=(int64_t)sys8(W8_SYS_PROCESS_STATUS,child.process,(uintptr_t)&code,1,0,0);
   if(result==259)sys8(W8_SYS_YIELD,0,0,0,0,0);
  }while(result==259);
  if(result||sys8(W8_SYS_MSI_OUTPUT19,child.process,(uintptr_t)digest,0,0,0))status=13;
  else{
   char hex[65];const char *digits="0123456789abcdef";
   for(unsigned i=0;i<32;++i){hex[2*i]=digits[digest[i]>>4];hex[2*i+1]=digits[digest[i]&15];}
   hex[64]=0;
   print8("MSI helper exit=");number8(code);print8(" stdout-sha256=");print8(hex);print8("\n");
   if(code)status=1603;
   else if(memcmp(expected,digest,32))status=13;
  }
  sys8(W8_SYS_PROCESS_CLOSE,child.process,0,0,0,0);
 }
 if(remove8(req.source))return 1117;
 return status;
}
