/* Resolve against the previous process directory. Publish a new Windows
 * view only after the native entry and the complete conversion succeed.
 * allocate8 pages belong to the active space and are reclaimed at exit. */
static uint32_t pe32_setdir36(uint32_t address,unsigned wide){
 if(!address)return pe32_error1410(87,0);
 w8_path_result143 path;
 int64_t status=wide?path_user_resolve1410(address,0,&path,0):path_ansi26(address,&path);
 if(status)return pe32_error1410((unsigned)-status,0);
 const v6_entry *entry=find8(path.native);
 if(!entry||entry->kind!=2)return pe32_error1410(3,0);
 char cwd[1024];
 unsigned count=0,pos=0,n=0;
 while(n<512&&path.windows[n])++n;
 if(n==512)return pe32_error1410(206,0);
 while(pos<n){
  uint32_t cp;
  if(!decode_utf16_143(path.windows,n,&pos,&cp))return pe32_error1410(1113,0);
  if(!encode_utf8_143(cp,cwd,sizeof(cwd)-1,&count))return pe32_error1410(206,0);
 }
 cwd[count]=0;
 private_space142 *space=spaces142[active_space142];
 if(!space->cwd36){
  space->cwd36=(char*)(uintptr_t)allocate8();
  if(!space->cwd36)return pe32_error1410(8,0);
 }
 memcpy(space->cwd36,cwd,count+1);
 return 1;
}
static uint32_t pe32_getdira36(const uint32_t *args){
 path_context143 ctx={input8.user_root,input8.product_root,input8.windows_root,0,0};
 char path[1024];
 unsigned error=startup_path27(&ctx,path,sizeof(path));
 if(error)return pe32_error1410(error,0);
 unsigned n=length8(path);
 if(args[0]<=n)return n+1;
 if(!args[1])return pe32_error1410(87,0);
 return user8(args[1],path,n+1,1)?pe32_error1410(998,0):n;
}
