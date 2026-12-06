/* Bounded narrow-string operations for the Windows CRT provider. */
enum { CRT_INVALID_STRING1413=22, CRT_STRING_RANGE1413=34, CRT_STRING_TRUNCATED1413=80 };

static int crt_string_error1413(char *destination,size_t capacity,int error)
{
 if(destination&&capacity)destination[0]=0;
 *f__errno()=error;
 return error;
}

static int crt_string_copy1413(char *destination,size_t capacity,const char *source,
                               size_t count,size_t start,int truncate)
{
 size_t copied=0,available=capacity-start-1;
 while(copied<count&&copied<available&&source[copied]){
  destination[start+copied]=source[copied];
  ++copied;
 }
 if(copied<count&&source[copied]){
  if(!truncate)return crt_string_error1413(destination,capacity,CRT_STRING_RANGE1413);
  destination[start+copied]=0;
  return CRT_STRING_TRUNCATED1413;
 }
 destination[start+copied]=0;
 return 0;
}

static int MS f_strcpy_s(char *destination,size_t capacity,const char *source)
{
 if(!destination||!capacity||!source)
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 return crt_string_copy1413(destination,capacity,source,SIZE_MAX,0,0);
}

static int MS f_strncpy_s(char *destination,size_t capacity,const char *source,size_t count)
{
 if(!count&&!destination&&!capacity)return 0;
 if(!destination||!capacity||(!source&&count))
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 return crt_string_copy1413(destination,capacity,source,count,0,count==SIZE_MAX);
}

static int MS f_strcat_s(char *destination,size_t capacity,const char *source)
{
 if(!destination||!capacity||!source)
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 size_t start=0;
 while(start<capacity&&destination[start])++start;
 if(start==capacity)
  return crt_string_error1413(destination,capacity,CRT_INVALID_STRING1413);
 return crt_string_copy1413(destination,capacity,source,SIZE_MAX,start,0);
}

/* Split the narrow path in the runtime's single-byte CRT locale. */
static int MS f__splitpath_s(const char *path,char *drive,size_t drive_capacity,
                             char *directory,size_t directory_capacity,
                             char *name,size_t name_capacity,char *extension,size_t extension_capacity)
{
 char *outputs[]={drive,directory,name,extension};
 const size_t capacities[]={drive_capacity,directory_capacity,name_capacity,extension_capacity};
 int error=path?0:CRT_INVALID_STRING1413;
 for(unsigned i=0;i<4;++i)
  if((outputs[i]!=0)!=(capacities[i]!=0))error=CRT_INVALID_STRING1413;
 if(!error){
  const char *relative=path+(path[0]&&path[1]==':'?2:0);
  const char *filename=relative,*dot=0,*end=relative;
  for(;*end;++end){
   if(*end=='/'||*end=='\\'){filename=end+1;dot=0;}
   else if(*end=='.')dot=end;
  }
  if(!dot)dot=end;
  const char *components[]={path,relative,filename,dot};
  const size_t lengths[]={relative-path,filename-relative,dot-filename,end-dot};
  for(unsigned i=0;i<4;++i)
   if(outputs[i]&&lengths[i]>=capacities[i])error=CRT_STRING_RANGE1413;
  if(!error){
   for(unsigned i=0;i<4;++i)if(outputs[i]){
    memcpy(outputs[i],components[i],lengths[i]);
    outputs[i][lengths[i]]=0;
   }
   return 0;
  }
 }
 for(unsigned i=0;i<4;++i)if(outputs[i]&&capacities[i])outputs[i][0]=0;
 *f__errno()=error;
 return error;
}
