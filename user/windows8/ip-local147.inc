/* The Windows socket domain currently exposes only IPv4 loopback. */
typedef struct {
 unsigned length,index;
 void *next;char *name;void *unicast,*anycast,*multicast,*dns;
 WCHAR *suffix,*description,*friendly;
 unsigned char physical[8];unsigned physical_size,flags,mtu,type,state,index6,zones[16];
 void *prefix;
} adapter_xp147;
typedef struct {
 unsigned length,flags;void *next;endpoint147 *address;int size,pad;
 unsigned origin,suffix,state,valid,preferred,lease;unsigned char bits;
} ip_unicast147;
typedef struct {
 unsigned length,flags;void *next;endpoint147 *address;int size,pad;unsigned bits;
} ip_prefix147;
typedef struct {
 adapter_xp147 adapter;
 ip_unicast147 unicast;
 ip_prefix147 prefix;
 endpoint147 host,network;
 WCHAR label[16],suffix[1];char name[16];
} ip_local147;
_Static_assert(sizeof(adapter_xp147)==184&&sizeof(ip_unicast147)==64,"x64 IP helper layout");
static unsigned MS f_GetAdaptersAddresses(unsigned family,unsigned flags,void *reserved,ip_local147 *out,unsigned *size){
 if(reserved||!access_wsa147(size,4,3))return 87;
 if(family==23)return 232;
 if(family&&family!=2)return 87;
 if(!out||*size<sizeof(*out)){*size=sizeof(*out);return 111;}
 if(!access_wsa147(out,sizeof(*out),2))return 998;
 memset(out,0,sizeof(*out));
 memcpy(out->name,"loopback",9);
 for(unsigned i=0;i<8;i++)out->label[i]=(WCHAR)"Loopback"[i];
 out->adapter=(adapter_xp147){.length=sizeof(adapter_xp147),.index=1,.name=out->name,
  .description=out->label,.friendly=(flags&32)?0:out->label,.suffix=out->suffix,
  .flags=128,.mtu=65535,.type=24,.state=1};
 out->host=(endpoint147){.family=2,.address=0x0100007f};
 if(!(flags&1)){
  out->adapter.unicast=&out->unicast;
  out->unicast=(ip_unicast147){.length=sizeof(ip_unicast147),.address=&out->host,.size=16,
   .origin=2,.suffix=2,.state=4,.valid=~0u,.preferred=~0u,.bits=8};
 }
 if(flags&16){
  out->network=(endpoint147){.family=2,.address=127};
  out->adapter.prefix=&out->prefix;
  out->prefix=(ip_prefix147){.length=sizeof(ip_prefix147),.address=&out->network,.size=16,.bits=8};
 }
 *size=sizeof(*out);return 0;
}
typedef struct addrinfo147 {
 int flags,family,type,protocol;size_t length;WCHAR *canonical;endpoint147 *addr;struct addrinfo147 *next;
} addrinfo147;
static int MS f_GetAddrInfoW(const WCHAR *name,const WCHAR *service,const addrinfo147 *hint,addrinfo147 **result){
 if(!access_wsa147(result,8,2)||(hint&&!access_wsa147(hint,sizeof(*hint),1)))return 10014;
 *result=0;
 if(hint&&hint->family&&hint->family!=2)return 10047;
 if(hint&&(hint->flags&~13))return 10022;
 unsigned port=0;
 if(service)for(unsigned i=0;;i++){
  if(!access_wsa147(service+i,2,1))return 10014;
  unsigned c=service[i];if(!c)break;
  if(i>=5||c<'0'||c>'9'||(port=port*10+c-'0')>65535)return 10109;
 }
 unsigned address=0x0100007f;
 if(!name){if(!service)return 11001;if(hint&&(hint->flags&1))address=0;}
 else{
  char host[255];unsigned i=0;
  for(;;i++){
   if(i>=sizeof(host)||!access_wsa147(name+i,2,1)||name[i]>127)return 11001;
   unsigned c=name[i];host[i]=(char)(c>='A'&&c<='Z'?c+32:c);if(!c)break;
  }
  if((i==9&&!memcmp(host,"localhost",9))||(i==10&&!memcmp(host,"localhost.",10))){
   if(hint&&(hint->flags&4))return 11001;
  }else{
   unsigned numeric=1;
   for(unsigned k=0;k<i;k++)if((host[k]<'0'||host[k]>'9')&&host[k]!='.')numeric=0;
   if(!numeric){
    if(hint&&(hint->flags&4))return 11001;
    if(i&&host[i-1]=='.')--i;
    int ticket=loop147(LOOP_DNS147,0,(uintptr_t)host,i,0);
    if(ticket<0)return -ticket;
    for(;;){
     int r=loop147(LOOP_ANSWER147,ticket,(uintptr_t)&address,0,0);
     if(!r)break;
     if(r!=-10035)return -r;
     sys8(W8_SYS_SLEEP,10,0,0,0,0);
    }
   }else{
   unsigned pos=0;address=0;
   for(unsigned j=0;j<4;j++){
    unsigned start=pos,n=0;
    while(host[pos]>='0'&&host[pos]<='9'){
     n=n*10+host[pos++]-'0';if(n>255||pos-start>3)return 11001;
    }
    if(pos==start||host[pos++]!=(j==3?0:'.'))return 11001;
    address|=n<<(8*j);
   }
   }
  }
 }
 addrinfo147 *item=calloc8(1,sizeof(*item)+16);if(!item)return 8;
 item->family=2;item->type=hint?hint->type:0;item->protocol=hint?hint->protocol:0;
 item->length=16;item->addr=(endpoint147 *)(item+1);
 *item->addr=(endpoint147){.family=2,.address=address,.port=(uint16_t)((port>>8)|(port<<8))};
 *result=item;return 0;
}
static void MS f_FreeAddrInfoW(addrinfo147 *item){if(item)free8(item);}
