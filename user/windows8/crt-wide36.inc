/* Keep the process CRT startup snapshot independent of the mutable Win32
 * environment. Command storage has the same bound as the UTF-8 input;
 * the UTF-16 unit count never exceeds the UTF-8 byte count. */
static WCHAR **wide_argv36,**wide_initial36;
static WCHAR *wide_args36[sizeof(argv8)/sizeof(argv8[0])];
static WCHAR wide_text36[sizeof(argv_text8)];
static int MS crt_wargv_init36(int mode){
 if(!mode)return 0;
 if(mode!=1){*f__errno()=22;return 22;}
 lock_enter142(&environment_lock143);
 if(!wide_argv36){
  unsigned at=0;
  for(unsigned i=0;i<argc8;++i){
   int length=utf8_to16(argv8[i],wide_text36+at,sizeof(argv_text8)-at);
   if(length<0){
    lock_leave142(&environment_lock143);*f__errno()=42;return 42;
   }
   wide_args36[i]=wide_text36+at;
   at+=(unsigned)length+1;
  }
  wide_args36[argc8]=0;
  wide_argv36=wide_args36;
 }
 narrow_argc36=(int)argc8;
 lock_leave142(&environment_lock143);
 return 0;
}
static WCHAR ***MS crt_wargv_addr36(void){return &wide_argv36;}
static int MS crt_wenv_init36(void){
 lock_enter142(&environment_lock143);
 if(!wide_initial36){
  if(environment_ensure143())goto failed;
  unsigned count=0;
  for(unsigned i=0;environment143[i];i+=wlen8(environment143+i)+1)++count;
  size_t table=(count+1)*sizeof(WCHAR*);
  size_t bytes=environment_units143*sizeof(WCHAR);
  WCHAR **list=alloc8(table+bytes);
  if(!list)goto failed;
  WCHAR *copy=(WCHAR*)(list+count+1);
  memcpy(copy,environment143,bytes);
  for(unsigned i=0;i<count;++i){
   list[i]=copy;
   copy+=wlen8(copy)+1;
  }
  list[count]=0;
  wide_initial36=list;
 }
 lock_leave142(&environment_lock143);
 return 0;
failed:
 lock_leave142(&environment_lock143);*f__errno()=12;return 12;
}
static WCHAR **MS crt_initial_wenv36(void){
 if(crt_wenv_init36())return 0;
 return wide_initial36;
}
static unsigned MS crt_query_app36(void){return app_type8;}
