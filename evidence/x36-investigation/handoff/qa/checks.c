/* Independent assertions. Input bytes are synthetic and the MSI parser is not part of this test. */
#define CHECK(tag,x) do{if(!(x)){fprintf(stderr,"%s\n",tag);exit(1);}}while(0)
#define EXEC w8_execute36(31,SOURCE,USER)
#define LATE  " --part \"two words\"   /Z=Mixed_Case "
#define ALIAS "C:\\Program Files\\Engacer Application"
static uint8_t msi[10039],exe[66u*1024u*1024u],pkg[32],pe[32];
static unsigned size,overlay;
static char args[4097],staged[256];
static void load(const char *name,uint8_t *data,unsigned cap,unsigned *n){
 FILE *f=fopen(name,"rb");CHECK("input",f);
 *n=(unsigned)fread(data,1,cap,f);
 CHECK("input EOF",*n>0&&fgetc(f)==EOF&&!ferror(f));fclose(f);
}
static void put(const char *p,void *data,unsigned n){
 CHECK("put",!v6_put(&vol,p,n,memory_source8,data));
}
static void begin(unsigned is32,unsigned n,unsigned invalid){
 CHECK("no leaked pages",!pages);
 memset(&stage18,0,sizeof(stage18));memset(&space,0,sizeof(space));memset(&setup_capture1412,0,sizeof(setup_capture1412));
 memset(&input8,0,sizeof(input8));memset(&info,0,sizeof(info));
 mail=pending=attempts=cancelled=failed_launch=logged=0;
 CHECK("format",!v6_format(&vol));
 CHECK("setup dirs",!protected_prepare143(USER "/Downloads")&&!protected_prepare143("/Applications/Windows"));
 unsigned count;
 load("package.bin",msi,sizeof(msi),&count);CHECK("package",count==sizeof(msi));
 load(overlay?"overlay.exe":is32?"x86.exe":"x64.exe",exe,sizeof(exe),&size);
 if(overlay)CHECK("overlay size",is32&&size==67108865u);
 if(invalid)exe[0]^=1;
 engine_sha256(msi,sizeof(msi),pkg);engine_sha256(exe,size,pe);
 put(SOURCE,msi,sizeof(msi));
 uint64_t gen=83;
 put(USER "/Downloads/other.dat",msi,83);
 CHECK("generation dir",!protected_prepare143("/Data/Windows/InstallGenerations"));
 put("/Data/Windows/InstallGenerations/" CODE,&gen,sizeof(gen));
 input8.command=W8_PREVIEW;input8.process_id=info.job_id147=31;
 strcpy(input8.source,SOURCE);strcpy(input8.user_root,USER);
 w8_watch18(31,2);
 if(n==9999)strcpy(args,LATE);
 else {for(unsigned i=0;i<n;++i)args[i]='a'+i%26;args[n]=0;}
 char supplied[4097];strcpy(supplied,args);
 w8_offer18 o={.code=CODE,.bytes=size,.action={.name="Observed",.binary="Body",.sequence=1543,
 .argument_bytes=(unsigned)strlen(supplied),.product="Tamarind",.version="17.5.2",.publisher="Independent Labs"},.arguments=(uintptr_t)supplied};
 memcpy(o.package,pkg,32);
 o.action.publisher[0]=0;
 CHECK("missing publisher",offer_dispatch((uintptr_t)&o,0,0,0,0)==-87);
 o.action.publisher[0]='I';o.action.product[95]='!';
 CHECK("unterminated product",offer_dispatch((uintptr_t)&o,0,0,0,0)==-87);
 o.action.product[95]=0;
 CHECK("offer",!offer_dispatch((uintptr_t)&o,0,0,0,0));
 memset(supplied,'?',sizeof(supplied));
 for(unsigned i=0;i<size;i+=4088){
  unsigned take=size-i>4088?4088:size-i;
  CHECK("stream",!offer_dispatch(0,(uintptr_t)(exe+i),take,0,0));
 }
 finish_offer18(31,50);
 CHECK("unapproved",EXEC==V6_INVALID&&!attempts&&!find8(ROOT));
 CHECK("grant",!w8_stage18(31,SOURCE,USER)&&!pages);
 CHECK("staged",w8_stage_state18(31,SOURCE)==2&&find8(stage18.file));
 strcpy(staged,stage18.file);
 CHECK("stage name",!strcmp(staged,"/Data/Windows/InstallerStage/" CODE "-84.tmp"));
}
static void unchanged(void){
 uint8_t buf[83];
 CHECK("other file",!exact8(USER "/Downloads/other.dat",0,buf,sizeof(buf))&&!memcmp(buf,msi,sizeof(buf)));
 CHECK("unexpected IO",!logged);
}
static void rejected(void){
 CHECK("no rejected dispatch",attempts==0&&!pending&&!find8(ROOT));
 CHECK("drop",!w8_drop18(31)&&!find8(staged)&&!stage18.job&&!pages);
 unchanged();
}
static void refused(void){
 begin(1,9999,0);
 CHECK("wrong job",w8_execute36(30,SOURCE,USER)==V6_INVALID&&!attempts);
 CHECK("wrong source",w8_execute36(31,USER "/Downloads/other.dat",USER)==V6_INVALID&&!attempts);
 CHECK("wrong user",w8_execute36(31,SOURCE,"/Users/Other")==V6_INVALID&&!attempts);
 info.job_id147++;
 CHECK("replaced job",EXEC==V6_INVALID&&!attempts);info.job_id147--;
 pending=1;CHECK("busy",EXEC==V6_INVALID&&!attempts);pending=0;
 stage18.arguments[2]^=1;
 CHECK("changed arguments",EXEC==V6_INVALID&&!attempts);stage18.arguments[2]^=1;
 stage18.action.version[0]^=1;
 CHECK("changed version",EXEC==V6_INVALID&&!attempts);stage18.action.version[0]^=1;
 stage18.action.sequence++;
 CHECK("changed sequence",EXEC==V6_INVALID&&!attempts);stage18.action.sequence--;
 stage18.action.binary[0]^=1;
 CHECK("changed binary",EXEC==V6_INVALID&&!attempts);stage18.action.binary[0]^=1;
 msi[9500]^=1;put(SOURCE,msi,sizeof(msi));
 CHECK("changed package",EXEC==V6_NOTFOUND&&!attempts);
 msi[9500]^=1;put(SOURCE,msi,sizeof(msi));
 exe[size-1]^=1;put(staged,exe,size);
 CHECK("changed payload",EXEC==V6_NOTFOUND&&!attempts);
 exe[size-1]^=1;put(staged,exe,size-1);
 CHECK("short payload",EXEC==V6_NOTFOUND&&!attempts);
 put(staged,exe,size);
 CHECK("existing root prep",!v6_mkdir(&vol,ROOT));
 CHECK("existing root",EXEC==V6_INVALID&&!attempts&&find8(ROOT));
 CHECK("root release",!v6_remove(&vol,ROOT));
 uint64_t gen;
 CHECK("advance",!app_generation1410(ROOT,1,&gen)&&gen==85);
 CHECK("stale generation",EXEC==V6_INVALID&&!attempts);rejected();
 puts("Denied wrong job, source, user, busy, replaced job, changed arguments/version/sequence/binary, same-size input and payload edits, short payload, existing root and stale generation");
 begin(1,9999,1);
 CHECK("invalid PE",EXEC==V6_INVALID&&find8(staged));rejected();
 begin(0,1024,0);CHECK("1024 byte arguments",EXEC==V6_INVALID&&find8(staged));rejected();
 begin(1,4096,0);CHECK("4096 byte arguments",EXEC==V6_INVALID&&find8(staged));rejected();
 begin(1,9999,0);failed_launch=1;
 CHECK("dispatch failure",EXEC==V6_FULL&&attempts==1&&!pending&&!find8(staged)&&!find8(ROOT)&&!stage18.job);
 CHECK("failed retry",EXEC==V6_INVALID&&attempts==1);unchanged();
 puts("Rejected malformed PE, overlong arguments and simulated dispatcher failure without publication");
}
static void normal(unsigned is32,unsigned n,unsigned mode){
 begin(is32,n,0);
 CHECK("launch",EXEC==V6_OK&&attempts==1&&pending);
 CHECK("architecture",seen_command==W8_RUN&&x86==is32);
 CHECK("paths",!strcmp(seen_source,INSTALLER)&&!strcmp(seen_user,USER)&&!strcmp(seen_root,ROOT));
 CHECK("arguments",!strcmp(seen_args,args)&&!strcmp(input8.arguments,args));
 CHECK("alias",!strcmp(seen_alias,is32?ALIAS:"")&&!strcmp(input8.windows_root,ALIAS));
 CHECK("mailbox",mail==(is32?0:2));
 CHECK("owner",!strcmp(space.app_id1410,CODE)&&space.app_generation1410==84&&!strcmp(space.named_owner1410,"@OWNER@"));
 CHECK("scope",setup_scope_active1412()&&setup_capture1412.receipt.generation==84&&!strcmp(input8.startup_directory,ROOT));
 CHECK("digest",!memcmp(setup_capture1412.receipt.source_digest,pe,32)&&!memcmp(setup_capture1412.receipt.identity_digest,pkg,32));
 CHECK("stage cleanup",!stage18.job&&!stage18.file[0]&&!stage18.arguments[0]&&!find8(staged)&&!pages);
 CHECK("pinned",find8(INSTALLER)&&space.image_pin148==(unsigned)(find8(INSTALLER)-vol.entries)+1);
 CHECK("pending path",!strcmp(setup_capture1412.stage,ROOT "/.Engacer/Setup/@KEY@.pending"));
 CHECK("private marker",!strcmp(setup_capture1412.standalone,ROOT)&&!find8(ROOT "/product.bin"));
 win_tx_header147 header;
 CHECK("metadata",!exact8(MARKER,0,&header,sizeof(header))&&win_tx_validate147(&header,sizeof(header))&&
      header.install_generation==84&&!strcmp(header.code,CODE)&&!strcmp(header.user,USER)&&
      !memcmp(header.source_sha,pkg,32)&&!strcmp(header.publisher,"Independent Labs")&&
      !strcmp(header.product,"Tamarind")&&!strcmp(header.version,"17.5.2"));
 CHECK("pending repeat",EXEC==V6_INVALID&&attempts==1);
 pending=0;info.job_id147=31;
 CHECK("repeat",EXEC==V6_INVALID&&attempts==1);
 char stage[256],drive[256],file[256];
 strcpy(stage,setup_capture1412.stage);strcpy(drive,stage);strcat(drive,"/Drive");
 strcpy(file,drive);strcat(file,"/data.bin");
 CHECK("fixture output dir",!protected_prepare143(drive));
 put(file,msi,73);
 if(mode==1)info.status=1602;
 if(mode==2)setup_capture1412.child_status=17;
 if(mode==3){exe[size-1]^=1;put(INSTALLER,exe,size);}
 unsigned result=finish_setup_capture1412();
 CHECK("remount",!v6_mount(&vol));
 CHECK("no pending",!find8(stage)&&!find8(MARKER));
 CHECK("second finish",!finish_setup_capture1412());
 CHECK("installer cleanup",!find8(INSTALLER));
 if(mode){
  CHECK("rollback",!find8(ROOT)&&(mode==1?!result:result!=0));
 }else{
  uint8_t data[73],hash[32];
  CHECK("committed",!result&&find8(ROOT "/product.bin")&&
    !exact8(ROOT "/.Engacer/Setup/@KEY@/Drive/data.bin",0,data,73)&&!memcmp(data,msi,73));
  CHECK("cached bytes",!hash_file8(ROOT "/.Engacer/Setup/@KEY@/source.exe",size,hash)&&!memcmp(hash,pe,32));
  if(overlay){printf("Cached PE32 overlay bytes=%u sha256=",size);
   for(unsigned j=0;j<32;j++)printf("%02x",hash[j]);
   puts(" Installer.exe absent");}
 }
 unchanged();
 printf("%s arguments=%zu owner=%s generation=84 finish=%u mode=%u remounted\n",is32?"x86":"x64",strlen(args),space.named_owner1410,result,mode);
}
int main(int argc,char **argv){
 if(argc==2){
  if(!strcmp(argv[1],"deny"))refused();
  else if(!strcmp(argv[1],"rollback"))normal(1,9999,3);
  else normal(1,9999,0);
  return 0;
 }
 overlay=1;normal(1,9999,0);overlay=0;normal(1,9999,0);normal(0,1023,0);normal(1,0,1);normal(0,9999,2);normal(1,9999,3);
 refused();
 puts("ALL HOST CASES VERIFIED");return 0;
}
