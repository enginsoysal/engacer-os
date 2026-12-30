/* Literal conversion works without WSAStartup. No DNS for inet_pton.
 * The native resolver currently returns one IPv4 endpoint per lookup. */
static int net_v4_text36(const char *s,uint8_t *bytes){
 for(unsigned i=0;i<4;i++){
  const char *start=s;unsigned n=0;
  while(*s>='0'&&*s<='9'){
   n=n*10+(*s++-'0');
   if(n>255||s-start>3)return 0;
  }
  if(s==start||(s-start>1&&*start=='0')||*s++!=(i==3?0:'.'))return 0;
  bytes[i]=(uint8_t)n;
 }
 return 1;
}
static int net_v6_text36(const char *s,uint8_t *bytes){
 unsigned n=0,gap=17;
 if(*s==':'){
  if(s[1]!=':')return 0;
  gap=0;s+=2;
 }
 while(*s){
  const char *start=s;
  unsigned v=0;
  if(n==16)return 0;
  for(;;){
   unsigned c=(unsigned char)*s,d=c|32;
   if(c>='0'&&c<='9')v=v*16+c-'0';
   else if(d>='a'&&d<='f')v=v*16+d-'a'+10;
   else break;
   if(++s-start>4)return 0;
  }
  if(s==start)return 0;
  if(*s=='.'){
   if(n>12||!net_v4_text36(start,bytes+n))return 0;
   n+=4;break;
  }
  bytes[n++]=(uint8_t)(v>>8);bytes[n++]=(uint8_t)v;
  if(!*s)break;
  if(*s++!=':'||!*s)return 0;
  if(*s==':'){
   if(gap!=17)return 0;
   gap=n;++s;
  }
 }
 if(gap==17)return n==16;
 if(n==16)return 0;
 for(unsigned i=n;i>gap;--i)bytes[i-1+16-n]=bytes[i-1];
 for(unsigned i=gap;i<gap+16-n;++i)bytes[i]=0;
 return 1;
}
static int MS net_pton36(int af,const char *src,void *dst){
 if(af!=2&&af!=23){last8(10047);return -1;}
 unsigned size=af==2?4:16;
 char text[48];uint8_t bytes[16];
 if(!access_wsa147(dst,size,2)){last8(10014);return -1;}
 for(unsigned i=0;;++i){
  if(i==sizeof(text))return 0;
  if(!src||!access_wsa147(src+i,1,1)){last8(10014);return -1;}
  if(!(text[i]=src[i]))break;
 }
 if(!(af==2?net_v4_text36(text,bytes):net_v6_text36(text,bytes)))return 0;
 __builtin_memcpy(dst,bytes,size);return 1;
}
static char *MS net_ntop36(int af,const void *src,char *out,size_t cap){
 if(af!=2&&af!=23){last8(10047);return 0;}
 if(!access_wsa147(src,af==2?4:16,1)){last8(10014);return 0;}
 const uint8_t *b=src;
 char text[48];unsigned n=0;
 if(af==23){
  unsigned words[8],run=0,best=1,start=8;
  for(unsigned i=0;i<8;i++){
   words[i]=b[2*i]*256u+b[2*i+1];
   run=words[i]?0:run+1;
   if(run>best){best=run;start=i+1-run;}
  }
  int mapped=start==0&&best==5&&words[5]==65535;
  for(unsigned i=0;i<(mapped?6u:8u);){
   if(i==start){text[n++]=':';text[n++]=':';i+=best;continue;}
   if(i&&text[n-1]!=':')text[n++]=':';
   unsigned word=words[i++];
   for(int shift=12;shift>=0;shift-=4)
    if(!shift||(word>>shift))text[n++]="0123456789abcdef"[(word>>shift)&15];
  }
  if(mapped){text[n++]=':';b+=12;af=2;}
 }
 if(af==2){
  for(unsigned i=0;i<4;i++){
   unsigned x=b[i];
   if(i)text[n++]='.';
   if(x>=100)text[n++]=(char)('0'+x/100);
   if(x>=10)text[n++]=(char)('0'+x/10%10);
   text[n++]=(char)('0'+x%10);
  }
 }
 if(cap<=n){last8(10022);return 0;}
 if(!access_wsa147(out,n+1,2)){last8(10014);return 0;}
 text[n]=0;__builtin_memcpy(out,text,n+1);return out;
}
static int net_lookup_impl36(const char *node,const char *service,const addrinfo147 *hint,addrinfo147 **out){
 if(!access_wsa147(out,sizeof(*out),2))return 10014;
 *out=0;
 if(!net_ready36())return 10093;
 if(hint&&!access_wsa147(hint,sizeof(*hint),1))return 10014;
 if(hint&&(hint->flags&2))return 10022;
 if(hint&&hint->type&&hint->type!=1&&hint->type!=2&&hint->type!=3)return 10044;
 WCHAR host[256],port[16];
 if(node){
  char name[256];
  if(!net_string36(node,name,sizeof(name)))return 11001;
  for(unsigned i=0;;i++){host[i]=(unsigned char)name[i];if(!name[i])break;}
 }
 if(service){
  char s[64];
  if(!net_string36(service,s,sizeof(s))||!*s)return 10109;
  unsigned number=0,i=0;
  while(s[i]>='0'&&s[i]<='9')number=(uint16_t)(number*10+s[i++]-'0');
  if(s[i]){
   if(hint&&(hint->flags&8))return 11001;
   static const struct {const char *name;unsigned port;} services[]={
    {"ftp",21},{"ssh",22},{"smtp",25},{"domain",53},{"http",80},{"pop3",110},
    {"ntp",123},{"imap",143},{"https",443},{"imaps",993},{"pop3s",995}
   };
   number=0;
   for(i=0;i<sizeof(services)/sizeof(*services);++i)
    if(!case8(s,services[i].name)){number=services[i].port;break;}
   if(!number)return 10109;
  }
  unsigned count=0;
  do{port[count++]=(WCHAR)('0'+number%10);number/=10;}while(number);
  port[count]=0;
  for(i=0;i<count/2;i++){
   WCHAR digit=port[i];port[i]=port[count-i-1];port[count-i-1]=digit;
  }
 }
 return f_GetAddrInfoW(node?host:0,service?port:0,hint,out);
}
static int MS net_lookup36(const char *node,const char *service,const addrinfo147 *hint,addrinfo147 **out){
 int status=net_lookup_impl36(node,service,hint,out);
 if(status)last8((unsigned)status);
 return status;
}
