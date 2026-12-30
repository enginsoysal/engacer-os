/* Win64 legacy socket ABI. The kernel owns all stream state. */
typedef struct {unsigned count,pad;HANDLE fd[];} fdset36;
typedef struct {int32_t sec,usec;} timeval36;
typedef struct {char *name,**aliases;int16_t family,bytes;char **addresses;} host36;
typedef struct {char *name,**aliases;int16_t number;} protocol36;
typedef struct {
 host36 host;
 protocol36 protocol;
 char *addresses[2],*aliases[1];
 char text[256],protocol_name[8],address_text[16];
 uint32_t ip;
} net_result36;
static net_result36 net_results36[256];

static int net_ready36(void){
 lock_enter142(&network_lock147);
 int ready=startup_count147!=0;
 lock_leave142(&network_lock147);
 if(!ready)last8(10093);
 return ready;
}
static int net_string36(const char *text,char *copy,unsigned size){
 for(unsigned i=0;i<size;++i){
  if(!text||!access_wsa147(text+i,1,1)){last8(10014);return 0;}
  copy[i]=text[i];
  if(!copy[i])return 1;
 }
 last8(10022);return 0;
}
static int MS f_gethostname(char *out,int capacity){
 if(!net_ready36())return -1;
 WCHAR name[32];unsigned count=32;
 if(!f_GetComputerNameExW(1,name,&count))return -1;
 if(capacity<1||(unsigned)capacity<=count||!access_wsa147(out,count+1,2)){
  last8(10014);return -1;
 }
 for(unsigned i=0;i<=count;++i)out[i]=(char)name[i];
 return 0;
}
static host36 *host_result36(const char *name,uint32_t ip){
 net_result36 *r=net_results36+(tid142()&255);
 copy8(r->text,name,sizeof(r->text));
 r->ip=ip;
 r->aliases[0]=0;r->addresses[0]=(char *)&r->ip;r->addresses[1]=0;
 r->host=(host36){r->text,r->aliases,2,4,r->addresses};
 return &r->host;
}
static host36 *MS f_gethostbyname(const char *name){
 if(!net_ready36())return 0;
 char text[256],local[32];
 if(f_gethostname(local,sizeof(local)))return 0;
 if(name&&!net_string36(name,text,sizeof(text)))return 0;
 if(!name||!text[0]||!case8(local,text))return host_result36(local,0x0100007f);
 WCHAR wide[256];
 for(unsigned i=0;;++i){wide[i]=(unsigned char)text[i];if(!text[i])break;}
 addrinfo147 *item=0;
 int status=f_GetAddrInfoW(wide,0,0,&item);
 if(status){last8((unsigned)status);return 0;}
 uint32_t ip=item->addr->address;
 f_FreeAddrInfoW(item);
 return host_result36(text,ip);
}
static host36 *MS f_gethostbyaddr(const void *address,int length,int family){
 if(!net_ready36())return 0;
 if(family!=2){last8(10047);return 0;}
 if(length!=4||!access_wsa147(address,4,1)){last8(10014);return 0;}
 uint32_t ip;memcpy(&ip,address,4);
 if(ip!=0x0100007f){last8(10045);return 0;} /* No PTR resolver yet. */
 return host_result36("localhost",ip);
}
static protocol36 *protocol_result36(const char *name,int number){
 static const struct {const char *name;int number;} protocols[]={
  {"ip",0},{"icmp",1},{"igmp",2},{"tcp",6},{"udp",17},{"ipv6",41},{"icmpv6",58}
 };
 net_result36 *r=net_results36+(tid142()&255);
 for(unsigned i=0;i<sizeof(protocols)/sizeof(*protocols);++i){
  if(name?case8(name,protocols[i].name):number!=protocols[i].number)continue;
  copy8(r->protocol_name,protocols[i].name,sizeof(r->protocol_name));
  r->aliases[0]=0;
  r->protocol=(protocol36){r->protocol_name,r->aliases,(int16_t)protocols[i].number};
  return &r->protocol;
 }
 last8(11004);return 0;
}
static protocol36 *MS f_getprotobyname(const char *name){
 char text[64];
 if(!net_ready36()||!net_string36(name,text,sizeof(text)))return 0;
 return protocol_result36(text,0);
}
static protocol36 *MS f_getprotobynumber(int number){
 return net_ready36()?protocol_result36(0,number):0;
}
static int valid_set36(const fdset36 *s,unsigned mode){
 return access_wsa147(s,4,mode)&&s->count<=(UINT32_MAX-8)/8&&
        access_wsa147(s,8+s->count*8,mode);
}
static int MS f___WSAFDIsSet(HANDLE h,const fdset36 *s){
 if(!valid_set36(s,1)){last8(10014);return 0;}
 for(unsigned i=0;i<s->count;++i)if(s->fd[i]==h)return 1;
 return 0;
}
static int MS f_shutdown(HANDLE h,int how){
 if(how<0||how>2)return loop_result_unlocked147(-10022);
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 if(!s->stream)return finish_udp147(10057,0);
 return loop_result147(loop147(LOOP_SHUTDOWN36,h,(unsigned)how,0,0));
}
static int MS f_select(int ignored,fdset36 *readset,fdset36 *writeset,
                       fdset36 *exceptset,const timeval36 *time){
 (void)ignored;
 if(!net_ready36())return -1;
 uint64_t start=sys8(W8_SYS_TIME,0,0,0,0,0),limit=0;
 if(time){
  if(!access_wsa147(time,sizeof(*time),1))return loop_result_unlocked147(-10014);
  if(time->sec<0||time->usec<0||time->usec>=1000000)return loop_result_unlocked147(-10022);
  limit=(uint64_t)time->sec*1000+(time->usec+999)/1000;
 }
 fdset36 *sets[]={readset,writeset,exceptset};
 unsigned counts[3]={0},any=0;
 for(unsigned i=0;i<3;++i)if(sets[i]){
  if(!valid_set36(sets[i],3))return loop_result_unlocked147(-10014);
  counts[i]=sets[i]->count;any|=counts[i];
 }
 if(!any)return loop_result_unlocked147(-10022);
 for(;;){
  int state[64]={0},total=0;
  lock_enter142(&network_lock147);
  for(unsigned i=0;i<3;++i)for(unsigned j=0;j<counts[i];++j){
   HANDLE h=sets[i]->fd[j];unsigned slot=h&63;
   udp147 *s=sockets147+slot;
   if(!h||s->handle!=h)return finish_udp147(10038,0);
   if(!state[slot]){
    int ready=s->stream?loop147(LOOP_READY36,h,0,0,0):2+(s->head!=0);
    if(ready<0)return finish_udp147((unsigned)-ready,0);
    state[slot]=ready|8;
   }
   if(state[slot]&(1<<i))++total;
  }
  lock_leave142(&network_lock147);
  if(total||(time&&sys8(W8_SYS_TIME,0,0,0,0,0)-start>=limit)){
   for(unsigned i=0;i<3;++i)if(sets[i]){
    unsigned used=0;
    for(unsigned j=0;j<counts[i];++j){
     HANDLE h=sets[i]->fd[j];
     if(state[h&63]&(1<<i))sets[i]->fd[used++]=h;
    }
    sets[i]->count=used;
   }
   return total;
  }
  sys8(W8_SYS_SLEEP,1,0,0,0,0);
 }
}

/* BSD numeric IPv4 notation. The final field occupies the remaining octets. */
static uint32_t MS f_inet_addr(const char *text){
 if(!text)return UINT32_MAX;
 unsigned at=0;
 uint32_t address=0;
 for(unsigned field=0;field<4;++field){
  uint32_t value=0;
  unsigned radix=10,digits=0;
  if(!access_wsa147(text+at,1,1))return UINT32_MAX;
  if(text[at]=='0'){
   ++at;digits=1;radix=8;
   if(!access_wsa147(text+at,1,1))return UINT32_MAX;
   if(text[at]=='x'||text[at]=='X'){radix=16;++at;digits=0;}
  }
  for(;;){
   if(!access_wsa147(text+at,1,1))return UINT32_MAX;
   unsigned c=(unsigned char)text[at],lower=c|32;
   unsigned d=c>='0'&&c<='9'?c-'0':lower>='a'&&lower<='f'?lower-'a'+10:16;
   if(d>=radix)break;
   if(value>(UINT32_MAX-d)/radix||at==UINT32_MAX)return UINT32_MAX;
   value=value*radix+d;++at;++digits;
  }
  if(!digits)return UINT32_MAX;
  if(text[at]!='.'){
   unsigned c=(unsigned char)text[at];
   if(c&&c!=' '&&(c<9||c>13))return UINT32_MAX;
   if(value>(UINT32_MAX>>(field*8)))return UINT32_MAX;
   return f_htonl(address|value);
  }
  if(value>255||field==3||at==UINT32_MAX)return UINT32_MAX;
  address|=value<<(24-8*field);++at;
 }
 return UINT32_MAX;
}
static char *MS f_inet_ntoa(uint32_t address){
 char *text=net_results36[tid142()&255].address_text;
 unsigned used=0;
 for(unsigned i=0;i<4;i++){
  unsigned value=(address>>(i*8))&255;
  if(i)text[used++]='.';
  if(value>=100)text[used++]=(char)('0'+value/100);
  if(value>=10)text[used++]=(char)('0'+value/10%10);
  text[used++]=(char)('0'+value%10);
 }
 text[used]=0;
 return text;
}
