/* SID serialization is data handling, never a grant of native authority. */
static unsigned sid_size148(const void*pointer){
 if(!pointer||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)pointer,8,1,0,0))return 0;const uint8_t*sid=pointer;
 if(sid[0]!=1||sid[1]>15)return 0;unsigned bytes=8+(unsigned)sid[1]*4;if(sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)pointer,bytes,1,0,0))return 0;return bytes;
}
static int MS f_AllocateAndInitializeSid(const uint8_t*authority,uint8_t count,unsigned s0,unsigned s1,unsigned s2,unsigned s3,unsigned s4,unsigned s5,unsigned s6,unsigned s7,void**out){
 if(!out||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,8,2,0,0)){last8(87);return 0;}*out=0;
 if(!authority||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)authority,6,1,0,0)){last8(87);return 0;}if(count>8){last8(1337);return 0;}
 uint8_t*sid=alloc8(8+(size_t)count*4);if(!sid){last8(8);return 0;}sid[0]=1;sid[1]=count;memcpy(sid+2,authority,6);unsigned values[8]={s0,s1,s2,s3,s4,s5,s6,s7};memcpy(sid+8,values,(size_t)count*4);*out=sid;return 1;
}
static void*MS f_FreeSid(void*pointer){if(!pointer)return 0;if(allocation_size8(pointer)==SIZE_MAX){last8(87);return pointer;}free8(pointer);return 0;}
static int MS f_IsValidSid(const void*sid){return sid_size148(sid)!=0;}
static unsigned MS f_GetLengthSid(const void*sid){unsigned size=sid_size148(sid);if(!size)last8(1337);return size;}
static int MS f_EqualSid(const void*a,const void*b){unsigned first=sid_size148(a),second=sid_size148(b);if(!first||!second){last8(1337);return 0;}return first==second&&!memcmp(a,b,first);}
static uint8_t *MS f_GetSidIdentifierAuthority(void *sid){
 if(!sid_size148(sid)){last8(1337);return 0;}
 return (uint8_t *)sid+2;
}
static uint8_t *MS f_GetSidSubAuthorityCount(void *sid){
 if(!sid_size148(sid)){last8(1337);return 0;}
 return (uint8_t *)sid+1;
}
static uint32_t *MS f_GetSidSubAuthority(void *sid,unsigned index){
 unsigned bytes=sid_size148(sid);
 if(!bytes||index>=(bytes-8)/4){last8(bytes?87:1337);return 0;}
 return (uint32_t *)((uint8_t *)sid+8+index*4);
}
static int MS f_CopySid(unsigned capacity,void *destination,const void *source){
 unsigned bytes=sid_size148(source);
 if(!bytes){last8(1337);return 0;}
 if(capacity<bytes){last8(122);return 0;}
 if(!destination||sys8(W8_SYS_ACCESS,(uintptr_t)destination,bytes,2,0,0)){
  last8(998);return 0;
 }
 memmove(destination,source,bytes);
 return 1;
}
static uint16_t *sid_decimal148(uint16_t *out,uint32_t value){
 uint16_t reverse[10];
 unsigned count=0;
 do{reverse[count++]=(uint16_t)('0'+value%10);value/=10;}while(value);
 while(count)*out++=reverse[--count];
 return out;
}
static int MS f_ConvertSidToStringSidW(const void *pointer,uint16_t **out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 unsigned bytes=sid_size148(pointer);
 if(!bytes){*out=0;last8(1337);return 0;}
 const uint8_t *sid=pointer;
 uint16_t buffer[192],*end=buffer;
 *end++='S';*end++='-';*end++='1';*end++='-';
 if(sid[2]||sid[3]){
  static const char hex[]="0123456789abcdef";
  *end++='0';*end++='x';
  uint16_t *digits=end;
  for(unsigned i=0;i<12;++i){
   unsigned nibble=(sid[2+i/2]>>(i%2?0:4))&15;
   if(nibble||end!=digits)*end++=(uint16_t)hex[nibble];
  }
 }else{
  uint32_t authority=0;
  for(unsigned i=4;i<8;++i)authority=(authority<<8)|sid[i];
  end=sid_decimal148(end,authority);
 }
 for(unsigned i=8;i<bytes;i+=4){
  uint32_t part;
  memcpy(&part,sid+i,sizeof(part));
  *end++='-';
  end=sid_decimal148(end,part);
 }
 *end++=0;
 size_t size=(size_t)(end-buffer)*sizeof(*end);
 *out=alloc8(size);
 if(!*out){last8(8);return 0;}
 memcpy(*out,buffer,size);
 return 1;
}
static int sid_number148(const uint16_t **cursor,unsigned base,uint64_t limit,
                         uint64_t *value){
 const uint16_t *start=*cursor;
 *value=0;
 for(;;++*cursor){
  unsigned c=**cursor,digit;
  if(c>='0'&&c<='9')digit=c-'0';
  else if(c>='a'&&c<='f')digit=c-'a'+10;
  else if(c>='A'&&c<='F')digit=c-'A'+10;
  else break;
  if(digit>=base||*value>(limit-digit)/base)return 0;
  *value=*value*base+digit;
 }
 return *cursor!=start;
}
static int MS f_ConvertStringSidToSidW(const uint16_t *string,void **out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 *out=0;
 uint16_t input[192];
 unsigned i=0;
 for(;string&&i<sizeof(input)/sizeof(input[0]);++i){
  uintptr_t address=(uintptr_t)string+i*sizeof(*string);
  if(address<(uintptr_t)string||sys8(W8_SYS_ACCESS,address,2,1,0,0))goto invalid;
  input[i]=*(const uint16_t *)address;
  if(!input[i])break;
 }
 if(i>=5&&i<sizeof(input)/sizeof(input[0])&&!input[i]&&
    (input[0]=='S'||input[0]=='s')&&input[1]=='-'&&input[2]=='1'&&input[3]=='-'){
  const uint16_t *p=input+4;
  unsigned base=10;
  if(p[0]=='0'&&(p[1]=='x'||p[1]=='X')){p+=2;base=16;}
  uint64_t authority;
  if(sid_number148(&p,base,UINT64_C(0xffffffffffff),&authority)){
   uint32_t parts[15];
   unsigned count=0;
   while(*p=='-'&&count<15){
    uint64_t part;
    ++p;
    if(!sid_number148(&p,10,UINT32_MAX,&part))goto invalid;
    parts[count++]=(uint32_t)part;
   }
   if(!*p&&count){
    unsigned bytes=8+count*4;
    uint8_t *sid=alloc8(bytes);
    if(!sid){last8(8);return 0;}
    sid[0]=1;
    sid[1]=(uint8_t)count;
    for(i=0;i<6;++i)sid[2+i]=(uint8_t)(authority>>(8*(5-i)));
    memcpy(sid+8,parts,count*4);
    *out=sid;
    return 1;
   }
  }
 }
invalid:
 last8(1337);
 return 0;
}
static int MS f_CheckTokenMembership(HANDLE token,const void*pointer,int*out){
 if(!out||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,4,2,0,0)){last8(87);return 0;}*out=0;if(token){last8(50);return 0;}unsigned bytes=sid_size148(pointer);if(!bytes){last8(1337);return 0;}
 int64_t profile=(int64_t)sys8(W8_SYS_SECURITY148,0,0,0,0,0);if(profile<0){last8((unsigned)-profile);return 0;}const uint8_t*sid=pointer;uint8_t prefix=0;for(unsigned i=2;i<7;++i)prefix|=sid[i];unsigned sub[2]={0,0};if(bytes>=12)memcpy(sub,sid+8,4);if(bytes>=16)memcpy(sub+1,sid+12,4);
 if(!prefix&&sid[7]==1&&sid[1]==1&&sub[0]==0)*out=1;
 else if(!prefix&&sid[7]==5){if(sid[1]==1&&sub[0]==11)*out=(profile&W8_SECURITY_AUTHENTICATED148)!=0;else if(sid[1]==1&&sub[0]==4)*out=(profile&W8_SECURITY_INTERACTIVE148)!=0;else if(sid[1]==2&&sub[0]==32&&sub[1]==545)*out=(profile&W8_SECURITY_USERS148)!=0;}
 return 1;
}
