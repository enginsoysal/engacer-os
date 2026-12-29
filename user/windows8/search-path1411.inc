#ifndef __i386__
static int search_regular36(const WCHAR *name){
 w8_file_info info;
 return file_path_api143(15,name,&info,0)&&info.kind==1;
}
static int search_output36(void *out,unsigned bytes){
 return !sys8(W8_SYS_ACCESS,(uintptr_t)out,bytes,2,0,0);
}
#endif
static int search_path_candidate1411(const WCHAR *directory,unsigned units,const WCHAR *leaf,
                                     WCHAR *out){
 WCHAR path[512];
 unsigned length=wlen8(leaf);
 if(units+length+2>512)return 0;
 if(units)memcpy(path,directory,units*sizeof(*path));
 if(units&&path[units-1]!='\\'&&path[units-1]!='/')path[units++]='\\';
 memcpy(path+units,leaf,(length+1)*sizeof(*path));
 unsigned size=f_GetFullPathNameW(path,512,out,0);
 return size&&size<512&&search_regular36(out);
}
static int search_path_list1411(const WCHAR *directories,const WCHAR *leaf,WCHAR *out){
 for(const WCHAR *start=directories;;){
  unsigned count=0;
  while(start[count]&&start[count]!=';')++count;
  if(search_path_candidate1411(start,count,leaf,out))return 1;
  if(!start[count])return 0;
  start+=count+1;
 }
}
static unsigned MS f_SearchPathW(const WCHAR *directories,const WCHAR *filename,
                                 const WCHAR *extension,unsigned capacity,WCHAR *out,WCHAR **part){
 if(!filename||!*filename||(capacity&&!out)||
    (part&&!search_output36(part,sizeof(*part)))){
  last8(87);return 0;
 }
 WCHAR leaf[512],result[512],directory[512];
 unsigned units=wlen8(filename),dot=0,qualified=0;
 if(units>=512){last8(206);return 0;}
 for(unsigned i=0;i<units;++i){
  if(filename[i]=='\\'||filename[i]=='/'||filename[i]==':'){qualified=1;dot=0;}
  else if(filename[i]=='.')dot=1;
 }
 unsigned append=extension&&!dot?wlen8(extension):0;
 if(append&&extension[0]!='.'){last8(87);return 0;}
 if(append>=512-units){last8(206);return 0;}
 memcpy(leaf,filename,units*sizeof(*leaf));
 if(append)memcpy(leaf+units,extension,append*sizeof(*leaf));
 leaf[units+append]=0;
 int found;
 if(qualified)found=search_path_candidate1411(0,0,leaf,result);
 else if(directories)found=search_path_list1411(directories,leaf,result);
 else{
  unsigned image=f_GetModuleFileNameW(0,directory,512);
  while(image&&image<512&&directory[image-1]!='\\')--image;
  found=image&&image<512&&search_path_candidate1411(directory,image,leaf,result);
  if(!found)found=search_path_candidate1411(system_directory1411,wlen8(system_directory1411),leaf,result);
  if(!found)found=search_path_candidate1411(windows_directory1411,wlen8(windows_directory1411),leaf,result);
  if(!found)found=search_path_candidate1411(0,0,leaf,result);
  if(!found){
   unsigned path=f_GetEnvironmentVariableW(u"PATH",directory,512);
   if(path&&path<512)found=search_path_list1411(directory,leaf,result);
  }
 }
 if(!found){last8(2);return 0;}
 unsigned length=wlen8(result);
 if(capacity<=length)return length+1;
 if(!search_output36(out,(length+1)*sizeof(*out))){last8(998);return 0;}
 memcpy(out,result,(length+1)*sizeof(*out));
 if(part){unsigned start=length;while(start&&out[start-1]!='\\')--start;*part=out+start;}
 return length;
}
