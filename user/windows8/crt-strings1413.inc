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
