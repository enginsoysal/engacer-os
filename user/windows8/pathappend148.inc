/* Pure MAX_PATH shell string operation: no filesystem access or authority. */
static unsigned pathappend_length148(const WCHAR*s){unsigned n=0;if(!s)return 260;while(n<260&&s[n])++n;return n;}
static int MS f_PathIsUNCW(const WCHAR *path){
 if(!path||path[0]!='\\'||path[1]!='\\')return 0;
 if(path[2]!='?'||path[3]!='\\')return 1;
 return (path[4]=='U'||path[4]=='u')&&(path[5]=='N'||path[5]=='n')&&
        (path[6]=='C'||path[6]=='c')&&path[7]=='\\';
}
static WCHAR *MS f_PathFindFileNameW(const WCHAR *path){
 if(!path)return 0;
 const WCHAR *name=path;
 for(;*path;++path)
  if((*path=='\\'||*path=='/'||*path==':')&&path[1]&&path[1]!='\\'&&path[1]!='/')
   name=path+1;
 return (WCHAR *)name;
}
static WCHAR *MS f_PathRemoveBackslashW(WCHAR *path){
 if(!path)return 0;
 unsigned length=0;
 for(;length<260;++length){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(path+length),sizeof(*path),1,0,0))return 0;
  if(!path[length])break;
 }
 if(length==260)return 0;
 if(!length)return path;
 WCHAR *last=path+length-1;
 if(*last=='\\'&&length>1&&!(length==3&&path[1]==':')){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)last,sizeof(*last),2,0,0))return 0;
  *last=0;
 }
 return last;
}
static WCHAR *MS f_StrChrW(const WCHAR *text,WCHAR match){
 if(!text)return 0;
 while(*text&&*text!=match)++text;
 return *text==match?(WCHAR *)text:0;
}
static int MS f_StrCmpNW(const WCHAR *a,const WCHAR *b,int count){
 while(count>0){
  if(*a!=*b)return (int)*a-(int)*b;
  if(!*a)return 0;
  ++a;++b;--count;
 }
 return 0;
}
static int MS f_StrToIntW(const WCHAR *text){
 if(!text)return 0;
 while(*text==' '||(*text>='\t'&&*text<='\r'))++text;
 unsigned negative=*text=='-';
 if(*text=='-'||*text=='+')++text;
 uint32_t value=0;
 while(*text>='0'&&*text<='9')value=value*10+(*text++-'0');
 return (int32_t)(negative?0u-value:value);
}
static WCHAR *MS f_PathFindExtensionW(WCHAR *path){
 if(!path)return 0;
 WCHAR *extension=0;
 for(;*path;++path){
  if(*path=='\\'||*path==' ')extension=0;
  else if(*path=='.')extension=path;
 }
 return extension?extension:path;
}
static void MS f_PathRemoveExtensionW(WCHAR *path){
 WCHAR *extension=f_PathFindExtensionW(path);
 if(extension)*extension=0;
}
static int MS f_PathIsRelativeW(const WCHAR *path){
 return !path||!*path||(*path!='\\'&&path[1]!=':');
}
static WCHAR *MS f_StrRChrW(const WCHAR *start,const WCHAR *end,WCHAR match){
 if(!start)return 0;
 const WCHAR *found=0;
 for(;(!end||(uintptr_t)start<(uintptr_t)end)&&*start;++start)
  if(*start==match)found=start;
 return (WCHAR *)found;
}
static WCHAR *MS f_PathAddBackslashW(WCHAR *path){
 if(!path)return 0;
 unsigned length=0;
 for(;length<260;++length){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(path+length),sizeof(*path),1,0,0))return 0;
  if(!path[length])break;
 }
 if(length>=259)return 0;
 if(!length||path[length-1]=='\\')return path+length;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)(path+length),2*sizeof(*path),2,0,0))return 0;
 path[length++]='\\';
 path[length]=0;
 return path+length;
}
static int path_canonicalize148(WCHAR *path,const WCHAR *raw,unsigned n){
 WCHAR clean[260];
 unsigned component_units=0;for(unsigned i=0;i<n;++i){if(raw[i]=='\\')component_units=0;else if(++component_units>256){path[0]=0;last8(206);return 0;}}
 unsigned at=0,used=0,root=0;
 if(n>=4&&raw[0]=='\\'&&raw[1]=='\\'&&raw[2]=='?'&&raw[3]=='\\'){at=4;}
 if(n-at>=2&&raw[at+1]==':'){clean[used++]=raw[at++];clean[used++]=raw[at++];if(raw[at]=='\\')clean[used++]=raw[at++];root=used;}
 else if(n-at>=2&&raw[at]=='\\'&&raw[at+1]=='\\'){
  clean[used++]='\\';clean[used++]='\\';at+=2;
  while(at<n&&raw[at]!='\\')clean[used++]=raw[at++];if(at<n)clean[used++]=raw[at++];root=used;
 }else if(raw[at]=='\\'){clean[used++]=raw[at++];root=used;}
 while(at<n){
  unsigned component=at==0||raw[at-1]=='\\'||(at==2&&raw[1]==':');
  if(component&&raw[at]=='.'&&(at+1==n||raw[at+1]=='\\')){
   if(at+1==n&&used>root&&clean[used-1]=='\\')--used;
   at+=1+(at+1<n);continue;
  }
  if(component&&raw[at]=='.'&&at+1<n&&raw[at+1]=='.'&&(at+2==n||raw[at+2]=='\\')){
   unsigned had=used>root;
   if(used>root&&clean[used-1]=='\\')--used;
   while(used>root&&clean[used-1]!='\\')--used;
   if(had&&!used){clean[used++]='\\';root=used;}
   if(at+2==n&&used>1&&clean[used-1]=='\\'&&!(used==3&&clean[1]==':'))--used;
   at+=2+(at+2<n);continue;
  }
  clean[used++]=raw[at++];
 }
 while(used>root&&clean[used-1]=='.')--used;
 if(used==2&&clean[1]==':')clean[used++]='\\';
 if(!used)clean[used++]='\\';clean[used]=0;
 memcpy(path,clean,(used+1)*sizeof(WCHAR));return 1;
}
static int MS f_PathCanonicalizeW(WCHAR *out,const WCHAR *path){
 unsigned length=pathappend_length148(path);
 if(!out||length==260){last8(87);return 0;}
 return path_canonicalize148(out,path,length);
}
static int MS f_PathAppendW(WCHAR*path,const WCHAR*more){
 unsigned a=pathappend_length148(path),b=pathappend_length148(more);
 if(!path||!more){last8(87);return 0;}
 if(a==260||b==260){path[0]=0;last8(87);return 0;}
 WCHAR raw[260];unsigned n=0,start=0;
 unsigned replace=(b>=2&&more[1]==':')||(b>=2&&more[0]=='\\'&&more[1]=='\\');
 if(!replace){for(unsigned i=0;i<a;++i)raw[n++]=path[i];if(b&&more[0]=='\\')start=1;if(n&&b>start&&raw[n-1]!='\\'){if(n==259){path[0]=0;last8(206);return 0;}raw[n++]='\\';}}
 if(b-start>=260-n){path[0]=0;last8(206);return 0;}
 for(unsigned i=start;i<b;++i)raw[n++]=more[i];raw[n]=0;
 return path_canonicalize148(path,raw,n);
}
static WCHAR *MS f_PathCombineW(WCHAR *out,const WCHAR *directory,const WCHAR *file){
 if(!out||(!directory&&!file))return 0;
 if(!directory||!file)return f_PathCanonicalizeW(out,directory?directory:file)?out:0;
 unsigned length=pathappend_length148(directory);
 if(length==260){out[0]=0;return 0;}
 WCHAR path[260];
 memcpy(path,directory,(length+1)*sizeof(WCHAR));
 if(file[0]=='\\'&&file[1]!='\\'){
  if(length>=2&&directory[1]==':')path[2]=0;
  else if(directory[0]!='\\')path[0]=0;
 }
 if(!f_PathAppendW(path,file)){out[0]=0;return 0;}
 memcpy(out,path,(pathappend_length148(path)+1)*sizeof(WCHAR));
 return out;
}
