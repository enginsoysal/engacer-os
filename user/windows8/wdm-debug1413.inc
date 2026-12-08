/* Private WDM diagnostics use the current application's bounded output stream. */
enum { DRIVER_DEBUG_BYTES1413=512, DRIVER_DEBUG_FORMAT1413=1024 };
#define DRIVER_DEBUG_APPEND1413(v) do { if(used<capacity)output[used++]=(char)(v); } while(0)

static unsigned driver_debug_number1413(char *out,unsigned capacity,uint64_t value,
                                       unsigned radix,unsigned upper,unsigned width,unsigned zeros,unsigned negative){
 const char *digits=upper?"0123456789ABCDEF":"0123456789abcdef";
 char reverse[24];
 unsigned count=0,used=0;
 do{
  reverse[count++]=digits[value%radix];
  value/=radix;
 }while(value);
 unsigned occupied=count+negative;
 if(zeros&&negative&&used<capacity)out[used++]='-';
 for(;width>occupied;--width){
  if(used==capacity)return used;
  out[used++]=zeros?'0':' ';
 }
 if(!zeros&&negative&&used<capacity)out[used++]='-';
 while(count&&used<capacity)out[used++]=reverse[--count];
 return used;
}

static int driver_debug_wide1413(char *out,unsigned capacity,const uint16_t *value,unsigned units,unsigned counted,unsigned *truncated){
 uint16_t text[DRIVER_DEBUG_BYTES1413+1];
 unsigned length=0;
 for(;length<DRIVER_DEBUG_BYTES1413&&(!counted||length<units);++length){
  uintptr_t address=(uintptr_t)value+length*sizeof(*value);
  if(address<(uintptr_t)value||!interface_access1413((const void *)address,sizeof(*value),1))return -1;
  text[length]=*(const uint16_t *)address;
  if(!text[length])break;
 }
 if(length==DRIVER_DEBUG_BYTES1413&&text[length-1]>=0xd800u&&text[length-1]<=0xdbffu)--length;
 text[length]=0;
 char utf8[DRIVER_DEBUG_BYTES1413*3+1];
 int converted=utf16_to8(text,utf8,sizeof(utf8));
 if(converted<0)return -1;
 unsigned bytes=(unsigned)converted;
 *truncated=bytes>capacity||length==DRIVER_DEBUG_BYTES1413;
 if(bytes>capacity){
  bytes=capacity;
  while(bytes&&((uint8_t)utf8[bytes]&0xc0)==0x80)--bytes;
 }
 memcpy(out,utf8,bytes);
 return (int)bytes;
}

static int32_t driver_debug_render1413(const char *format,__builtin_ms_va_list args,
                                       char *output,unsigned capacity,unsigned *written,unsigned *clipped){
 const int32_t invalid=(int32_t)0xc000000du,unsupported=(int32_t)0xc00000bbu;
 char format_copy[DRIVER_DEBUG_FORMAT1413];
 unsigned end=0;
 for(;end<sizeof(format_copy);++end){
  uintptr_t address=(uintptr_t)format+end;
  if(address<(uintptr_t)format||!interface_access1413((const void *)address,1,1))return invalid;
  format_copy[end]=*(const char *)address;
  if(!format_copy[end])break;
 }
 if(end==sizeof(format_copy))return invalid;
 unsigned used=0;
 int32_t status=0;
 unsigned i=0;
 for(;i<end&&used<capacity;++i){
  if(format_copy[i]!='%'){
   DRIVER_DEBUG_APPEND1413(format_copy[i]);
   continue;
  }
  if(format_copy[++i]=='%'){
   DRIVER_DEBUG_APPEND1413('%');
   continue;
  }
  unsigned width=0,zeros=format_copy[i]=='0',length=0;
  while(format_copy[i]>='0'&&format_copy[i]<='9'){
   width=width*10+(unsigned)(format_copy[i++]-'0');
   if(width>DRIVER_DEBUG_BYTES1413){status=invalid;break;}
  }
  if(status)break;
  char modifier=format_copy[i];
  if(format_copy[i]=='l'){
   ++i;length=1;
   if(format_copy[i]=='l'){++i;length=2;}
  }else if(format_copy[i]=='w'){
   ++i;length=1;
  }else if(i+3<=end&&format_copy[i]=='I'&&format_copy[i+1]=='6'&&format_copy[i+2]=='4'){
   i+=3;length=2;
  }
  char type=format_copy[i];
  if(!type||!interface_access1413(args,sizeof(uint64_t),1)){status=invalid;break;}
  if(type=='d'||type=='i'||type=='u'||type=='x'||type=='X'||type=='p'){
   if(modifier=='w'||(type=='p'&&length)){status=unsupported;break;}
   unsigned sign=type=='d'||type=='i',negative=0;
   uint64_t value;
   if(type=='p'){
    value=(uintptr_t)__builtin_va_arg(args,const void *);
    width=16;zeros=1;
   }else if(sign){
    int64_t number=length==2?__builtin_va_arg(args,int64_t):__builtin_va_arg(args,int);
    negative=number<0;
    value=negative?0-(uint64_t)number:(uint64_t)number;
   }else value=length==2?__builtin_va_arg(args,uint64_t):__builtin_va_arg(args,unsigned);
   used+=driver_debug_number1413(output+used,capacity-used,value,
      type=='x'||type=='X'||type=='p'?16:10,type=='X'||type=='p',width,zeros,negative);
  }else if(type=='S'||(type=='s'&&length==1)||(type=='Z'&&modifier=='w')){
   if(width||length==2||driver_execution_level1413()){status=unsupported;break;}
   const uint16_t *text;
   unsigned units=0;
   if(type=='Z'){
    const wdm1413_unicode_string *entry=__builtin_va_arg(args,const wdm1413_unicode_string *);
    if(!interface_access1413(entry,sizeof(*entry),1)||(entry->length&1)||
       entry->length>entry->maximum_length){status=invalid;break;}
    text=(const void *)(uintptr_t)entry->buffer;
    units=entry->length/2;
   }else text=__builtin_va_arg(args,const uint16_t *);
   unsigned truncated=0;
   int bytes=driver_debug_wide1413(output+used,capacity-used,text,units,type=='Z',&truncated);
   if(bytes<0){status=invalid;break;}
   used+=(unsigned)bytes;
   if(truncated){*clipped=1;break;}
  }else if(type=='s'&&!width&&!length){
   uintptr_t address=(uintptr_t)__builtin_va_arg(args,const char *);
   while(used<capacity){
    if(!interface_access1413((const void *)address,1,1)){status=invalid;break;}
    char byte=*(const char *)address++;
    if(!byte)break;
    DRIVER_DEBUG_APPEND1413(byte);
   }
   if(status)break;
  }else if(type=='c'&&!width&&!length){
   DRIVER_DEBUG_APPEND1413(__builtin_va_arg(args,int));
  }else{status=unsupported;break;}
 }
 if(status)return status;
 *written=used;
 *clipped|=i<end||used==capacity;
 return 0;
}

static int32_t driver_debug_vprint1413(const char *format,__builtin_ms_va_list args){
 char output[DRIVER_DEBUG_BYTES1413];
 unsigned used=0,clipped=0;
 int32_t status=driver_debug_render1413(format,args,output,sizeof(output),&used,&clipped);
 if(status)return status;
 if(used&&(int64_t)sys8(W8_SYS_OUTPUT,(uintptr_t)output,used,0,0,0)!=(int64_t)used)
  return (int32_t)0xc0000185u;
 return 0;
}
static int32_t MS driver_debug_print1413(uint32_t component,uint32_t level,const char *format,...){
 (void)component;
 /* Private default filter enables errors, consistent with the NT default mask. */
 uint32_t mask=level<32?1u<<level:level;
 if(!(mask&1))return 0;
 __builtin_ms_va_list args;
 __builtin_ms_va_start(args,format);
 int32_t status=driver_debug_vprint1413(format,args);
 __builtin_ms_va_end(args);
 return status;
}

static int32_t MS driver_debug_print_legacy1413(const char *format,...){
 /* The legacy channel writes diagnostics into the owning app's output. */
 __builtin_ms_va_list args;
 __builtin_ms_va_start(args,format);
 int32_t status=driver_debug_vprint1413(format,args);
 __builtin_ms_va_end(args);
 return status;
}

static int MS driver_vsnprintf1413(char *destination,size_t count,const char *format,
                                   __builtin_ms_va_list args){
 char output[DRIVER_DEBUG_BYTES1413+1];
 unsigned used=0,clipped=0;
 if(driver_debug_render1413(format,args,output,sizeof(output),&used,&clipped))return -1;
 unsigned copy=used<count?used:(unsigned)count;
 unsigned terminate=!clipped&&used<count;
 if(copy+terminate&&!interface_access1413(destination,copy+terminate,2))return -1;
 if(copy)memcpy(destination,output,copy);
 if(terminate)destination[copy]=0;
 return used>count||clipped?-1:(int)used;
}

#undef DRIVER_DEBUG_APPEND1413
