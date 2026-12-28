/* Per-call cache only. Never fetch bytes from the next page until
 * required by the length bound, comparison or terminator search. */
typedef struct {uint64_t begin,end;uint8_t bytes[256];} string_window36;
static int byte_at36(string_window36 *w,uint64_t address){
 if(address<w->begin||address>=w->end){
  w->begin=address&~UINT64_C(255);
  w->end=w->begin+sizeof(w->bytes);
  if(user8(w->begin,w->bytes,sizeof(w->bytes),0))return -1;
 }
 return w->bytes[address-w->begin];
}
static uint32_t pe32_strings36(unsigned api,const uint32_t *args){
 string_window36 lhs={0},rhs={0};
 uint64_t a=args[0],b=api==X86_STRLEN36?0:args[1],last=0;
 if(api==X86_STRSTR36){
  int first=byte_at36(&rhs,b);
  if(first<0)goto fault;
  if(!first)return (uint32_t)a;
  for(;;++a){
   int x=byte_at36(&lhs,a);
   if(x<0)goto fault;
   if(!x)return 0;
   if(x!=first)continue;
   for(uint64_t j=1;;++j){
    int y=byte_at36(&rhs,b+j);
    if(y<0)goto fault;
    if(!y)return (uint32_t)a;
    x=byte_at36(&lhs,a+j);
    if(x<0)goto fault;
    if(!x)return 0;
    if(x!=y)break;
   }
  }
 }
 for(uint64_t i=0;;++i){
  if(api==X86_STRNCMP36&&i==args[2])return 0;
  int x=byte_at36(&lhs,a+i);
  if(x<0)goto fault;
  if(api==X86_CRT_STRCMP36||api==X86_STRNCMP36){
   int y=byte_at36(&rhs,b+i);
   if(y<0)goto fault;
   if(!x||x!=y)return (uint32_t)(x-y);
  }else if(api==X86_STRLEN36){
   if(!x)return (uint32_t)i;
  }else{
   if(x==(uint8_t)b){
    last=a+i;
    if(api==X86_STRCHR36)return (uint32_t)last;
   }
   if(!x)return (uint32_t)last;
  }
 }
fault:
 finish8(0xc0000005u);
 return 0;
}
