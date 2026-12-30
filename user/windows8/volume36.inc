/* Each process sees a single projected drive rooted at C:. Keep the
 * underlying V6 product and user storage paths out of public names. */
static const WCHAR device_root36[]=u"\\Device\\EngacerVolume";
static unsigned MS f_QueryDosDeviceW(const WCHAR *name,WCHAR *out,unsigned capacity){
 const WCHAR *text=u"C:";
 if(name){
  for(unsigned i=0;i<3;i++){
   if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+i),2,1,0,0)){last8(998);return 0;}
   if(!i?(name[i]!='C'&&name[i]!='c'):i==1?name[i]!=':':name[i]!=0){
    last8(2);return 0;
   }
  }
  text=device_root36;
 }
 unsigned n=wlen8(text)+2;
 if(capacity<n){last8(122);return 0;}
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,n*2,2,0,0)){last8(998);return 0;}
 memcpy(out,text,(n-1)*2);out[n-1]=0;return n;
}
static int MS f_GetVolumePathNameW(const WCHAR *path,WCHAR *out,unsigned capacity){
 WCHAR full[512];
 unsigned n=f_GetFullPathNameW(path,512,full,0);
 if(!n){if(f_GetLastError()==15)last8(2);return 0;}
 if(n>=512){last8(206);return 0;}
 if(n<3||full[1]!=':'||full[2]!='\\'){last8(2);return 0;}
 if(capacity<3){last8(206);return 0;}
 unsigned count=capacity==3?2:3;
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,(count+1)*2,2,0,0)){last8(998);return 0;}
 memcpy(out,full,count*2);out[count]=0;return 1;
}
static unsigned device_path36(const WCHAR *path,WCHAR *out,unsigned capacity,unsigned flags,int image){
 if((path[0]!='C'&&path[0]!='c')||path[1]!=':'||path[2]!='\\'){last8(50);return 0;}
 const WCHAR *prefix=flags==2?device_root36:flags==4?u"":u"\\\\?\\";
 const WCHAR *suffix=path+(flags?2:0);
 unsigned base=wlen8(prefix),n=base+wlen8(suffix);
 if(capacity<=n){
  if(image){last8(122);return 0;}
  return n+1;
 }
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,(n+1)*2,2,0,0)){last8(998);return 0;}
 memcpy(out,prefix,base*2);memcpy(out+base,suffix,(n+1-base)*2);return n;
}
static unsigned MS f_K32GetProcessImageFileNameW(HANDLE process,WCHAR *out,unsigned capacity){
 WCHAR path[512];unsigned units=512;
 if(!f_QueryFullProcessImageNameW(process,0,path,&units))return 0;
 return device_path36(path,out,capacity,2,1);
}
static unsigned MS f_GetFinalPathNameByHandleW(HANDLE file,WCHAR *out,unsigned capacity,unsigned flags){
 if(flags!=0&&flags!=2&&flags!=4){last8(flags==1||flags==8?50:87);return 0;}
 char native[256],windows[512];WCHAR path[512];
 int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,file,W8_FILE_FINAL_PATH36,(uintptr_t)native,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 winpath8(native,windows,sizeof(windows));
 if(utf8_to16(windows,path,512)<0){last8(1113);return 0;}
 return device_path36(path,out,capacity,flags,0);
}

static int MS f_GetVolumeInformationW(const WCHAR *root,WCHAR *label,unsigned label_cap,
 unsigned *serial,unsigned *component,unsigned *flags,WCHAR *fs,unsigned fs_cap){
 if(root){
  for(unsigned i=0;i<4;i++){
   if(sys8(W8_SYS_ACCESS,(uintptr_t)(root+i),2,1,0,0)){last8(998);return 0;}
   if(i==0&&root[i]!='C'&&root[i]!='c'){last8(15);return 0;}
   if((i==1&&root[i]!=':')||(i==2&&root[i]!='\\'&&root[i]!='/')||(i==3&&root[i])){
    last8(144);return 0;
   }
  }
 }
 unsigned values[3];
 int64_t rc=(int64_t)sys8(W8_SYS_INFO,W8_INFO_VOLUME36,(uintptr_t)values,0,0,0);
 if(rc<0){last8((unsigned)-rc);return 0;}
 // V6 has no user-defined label and uses byte-counted path components.
 const WCHAR name[]=u"V6";
 if((label&&!label_cap)||(fs&&fs_cap<sizeof(name)/sizeof(*name))){last8(234);return 0;}
 unsigned *outputs[]={serial,component,flags};
 for(unsigned i=0;i<3;i++){
  if(outputs[i]&&sys8(W8_SYS_ACCESS,(uintptr_t)outputs[i],4,2,0,0)){last8(998);return 0;}
 }
 if((label&&sys8(W8_SYS_ACCESS,(uintptr_t)label,2,2,0,0))||
    (fs&&sys8(W8_SYS_ACCESS,(uintptr_t)fs,sizeof(name),2,0,0))){last8(998);return 0;}
 if(label)*label=0;
 if(fs)memcpy(fs,name,sizeof(name));
 for(unsigned i=0;i<3;i++)if(outputs[i])*outputs[i]=values[i];
 return 1;
}
