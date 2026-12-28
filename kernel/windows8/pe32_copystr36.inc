/* Plain C strings. A counted copy pads the entire destination count
 * after the first NUL and does not append another unit at truncation. */
static uint32_t pe32_copystr36(unsigned api,const uint32_t *args){
 unsigned width=api>=X86_CRT_WCSCPY36?2:1;
 unsigned bounded=api==X86_CRT_STRNCPY36||api==X86_CRT_WCSNCPY36;
 uint64_t dst=args[0],src=args[1],left=bounded?args[2]:UINT64_MAX;
 string_window36 w={0};
 if(api==X86_CRT_STRCAT36||api==X86_CRT_WCSCAT36){
  for(;;dst+=width){
   int v=width==2?unit36(&w,dst):byte_at36(&w,dst);
   if(v<0)goto fault;
   if(!v)break;
  }
 }
 if(bounded&&left&&!user_access142(dst,left*width,2))goto fault;
 unsigned padding=0;
 while(left){
  uint8_t bytes[256];unsigned used=0;
  while(left&&used<sizeof(bytes)){
   int v=padding?0:width==2?unit36(&w,src):byte_at36(&w,src);
   if(v<0)goto fault;
   bytes[used++]=(uint8_t)v;
   if(width==2)bytes[used++]=(uint8_t)(v>>8);
   --left;
   if(v)src+=width;
   else if(bounded)padding=1;
   else left=0;
  }
  if(user8(dst,bytes,used,1))goto fault;
  dst+=used;
 }
 return args[0];
fault:
 finish8(0xc0000005u);return 0;
}
