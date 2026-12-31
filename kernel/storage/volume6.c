#include <engine/storage/volume6.h>
#ifdef ENGINE_M74
#include <engine/audio74.h>
#endif
/* Copy-on-write extent volume. Native little-endian x64 format. Reject unknown layouts before reading their tables. */
_Static_assert(sizeof(v6_entry)==280,"disk entry layout");
#define TABLE_BYTES (V6_ENTRIES*sizeof(v6_entry))
#define TABLE_PAGES ((TABLE_BYTES+V6_PAGE-1)/V6_PAGE)
#define BANK_PAGES (1+TABLE_PAGES)
#ifdef ENGINE_M7
static struct {
 v6_volume *volume;uint64_t first,pages,size,limit;uint32_t sum;
 unsigned used;char path[256];uint8_t page[V6_PAGE];
#ifdef ENGINE_M11
 uint64_t verified;uint32_t verify_sum;unsigned sealed,verified_done;
#endif
} stream7;
#endif
_Static_assert(2*BANK_PAGES<=V6_DATA_START,"metadata banks must fit before file data");
static void copy(void *to,const void *from,unsigned n){uint8_t *d=to;const uint8_t *s=from;while(n--)*d++=*s++;}
static void zero(void *p,unsigned n){uint8_t *d=p;while(n--)*d++=0;}
static int equal(const char*a,const char*b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
static uint64_t r64(const void*p){uint64_t v;copy(&v,p,8);return v;}
static uint32_t r32(const void*p){uint32_t v;copy(&v,p,4);return v;}
static void w64(void*p,uint64_t v){copy(p,&v,8);}
static void w32(void*p,uint32_t v){copy(p,&v,4);}
#ifdef ENGINE_M11
/* IEEE CRC table: unchanged disk format, one KiB of immutable lookup data. */
static const uint32_t crc_table11[256]={
0x00000000u,0x77073096u,0xee0e612cu,0x990951bau,0x076dc419u,0x706af48fu,0xe963a535u,0x9e6495a3u,
0x0edb8832u,0x79dcb8a4u,0xe0d5e91eu,0x97d2d988u,0x09b64c2bu,0x7eb17cbdu,0xe7b82d07u,0x90bf1d91u,
0x1db71064u,0x6ab020f2u,0xf3b97148u,0x84be41deu,0x1adad47du,0x6ddde4ebu,0xf4d4b551u,0x83d385c7u,
0x136c9856u,0x646ba8c0u,0xfd62f97au,0x8a65c9ecu,0x14015c4fu,0x63066cd9u,0xfa0f3d63u,0x8d080df5u,
0x3b6e20c8u,0x4c69105eu,0xd56041e4u,0xa2677172u,0x3c03e4d1u,0x4b04d447u,0xd20d85fdu,0xa50ab56bu,
0x35b5a8fau,0x42b2986cu,0xdbbbc9d6u,0xacbcf940u,0x32d86ce3u,0x45df5c75u,0xdcd60dcfu,0xabd13d59u,
0x26d930acu,0x51de003au,0xc8d75180u,0xbfd06116u,0x21b4f4b5u,0x56b3c423u,0xcfba9599u,0xb8bda50fu,
0x2802b89eu,0x5f058808u,0xc60cd9b2u,0xb10be924u,0x2f6f7c87u,0x58684c11u,0xc1611dabu,0xb6662d3du,
0x76dc4190u,0x01db7106u,0x98d220bcu,0xefd5102au,0x71b18589u,0x06b6b51fu,0x9fbfe4a5u,0xe8b8d433u,
0x7807c9a2u,0x0f00f934u,0x9609a88eu,0xe10e9818u,0x7f6a0dbbu,0x086d3d2du,0x91646c97u,0xe6635c01u,
0x6b6b51f4u,0x1c6c6162u,0x856530d8u,0xf262004eu,0x6c0695edu,0x1b01a57bu,0x8208f4c1u,0xf50fc457u,
0x65b0d9c6u,0x12b7e950u,0x8bbeb8eau,0xfcb9887cu,0x62dd1ddfu,0x15da2d49u,0x8cd37cf3u,0xfbd44c65u,
0x4db26158u,0x3ab551ceu,0xa3bc0074u,0xd4bb30e2u,0x4adfa541u,0x3dd895d7u,0xa4d1c46du,0xd3d6f4fbu,
0x4369e96au,0x346ed9fcu,0xad678846u,0xda60b8d0u,0x44042d73u,0x33031de5u,0xaa0a4c5fu,0xdd0d7cc9u,
0x5005713cu,0x270241aau,0xbe0b1010u,0xc90c2086u,0x5768b525u,0x206f85b3u,0xb966d409u,0xce61e49fu,
0x5edef90eu,0x29d9c998u,0xb0d09822u,0xc7d7a8b4u,0x59b33d17u,0x2eb40d81u,0xb7bd5c3bu,0xc0ba6cadu,
0xedb88320u,0x9abfb3b6u,0x03b6e20cu,0x74b1d29au,0xead54739u,0x9dd277afu,0x04db2615u,0x73dc1683u,
0xe3630b12u,0x94643b84u,0x0d6d6a3eu,0x7a6a5aa8u,0xe40ecf0bu,0x9309ff9du,0x0a00ae27u,0x7d079eb1u,
0xf00f9344u,0x8708a3d2u,0x1e01f268u,0x6906c2feu,0xf762575du,0x806567cbu,0x196c3671u,0x6e6b06e7u,
0xfed41b76u,0x89d32be0u,0x10da7a5au,0x67dd4accu,0xf9b9df6fu,0x8ebeeff9u,0x17b7be43u,0x60b08ed5u,
0xd6d6a3e8u,0xa1d1937eu,0x38d8c2c4u,0x4fdff252u,0xd1bb67f1u,0xa6bc5767u,0x3fb506ddu,0x48b2364bu,
0xd80d2bdau,0xaf0a1b4cu,0x36034af6u,0x41047a60u,0xdf60efc3u,0xa867df55u,0x316e8eefu,0x4669be79u,
0xcb61b38cu,0xbc66831au,0x256fd2a0u,0x5268e236u,0xcc0c7795u,0xbb0b4703u,0x220216b9u,0x5505262fu,
0xc5ba3bbeu,0xb2bd0b28u,0x2bb45a92u,0x5cb36a04u,0xc2d7ffa7u,0xb5d0cf31u,0x2cd99e8bu,0x5bdeae1du,
0x9b64c2b0u,0xec63f226u,0x756aa39cu,0x026d930au,0x9c0906a9u,0xeb0e363fu,0x72076785u,0x05005713u,
0x95bf4a82u,0xe2b87a14u,0x7bb12baeu,0x0cb61b38u,0x92d28e9bu,0xe5d5be0du,0x7cdcefb7u,0x0bdbdf21u,
0x86d3d2d4u,0xf1d4e242u,0x68ddb3f8u,0x1fda836eu,0x81be16cdu,0xf6b9265bu,0x6fb077e1u,0x18b74777u,
0x88085ae6u,0xff0f6a70u,0x66063bcau,0x11010b5cu,0x8f659effu,0xf862ae69u,0x616bffd3u,0x166ccf45u,
0xa00ae278u,0xd70dd2eeu,0x4e048354u,0x3903b3c2u,0xa7672661u,0xd06016f7u,0x4969474du,0x3e6e77dbu,
0xaed16a4au,0xd9d65adcu,0x40df0b66u,0x37d83bf0u,0xa9bcae53u,0xdebb9ec5u,0x47b2cf7fu,0x30b5ffe9u,
0xbdbdf21cu,0xcabac28au,0x53b39330u,0x24b4a3a6u,0xbad03605u,0xcdd70693u,0x54de5729u,0x23d967bfu,
0xb3667a2eu,0xc4614ab8u,0x5d681b02u,0x2a6f2b94u,0xb40bbe37u,0xc30c8ea1u,0x5a05df1bu,0x2d02ef8du
};
static uint32_t crc_next(uint32_t c,const void*p,unsigned n){const uint8_t*b=p;while(n--)c=crc_table11[(c^*b++)&255]^(c>>8);return c;}
#else
static uint32_t crc_next(uint32_t c,const void *p,unsigned n){const uint8_t*b=p;while(n--){c^=*b++;for(unsigned j=0;j<8;++j)c=(c>>1)^(0xedb88320u&-(c&1));}return c;}
#endif
static uint32_t crc(const void*p,unsigned n){return ~crc_next(~0u,p,n);}
static uint64_t count(uint64_t size){return size/V6_PAGE+(size%V6_PAGE!=0);}
static unsigned valid_path(const char*p){
 if(!p||p[0]!='/'||!p[1])return 0;unsigned start=1;
 for(unsigned i=1;i<256;++i){unsigned c=(uint8_t)p[i];if(c&&c<32)return 0;if(c=='\\'||c==127)return 0;
  if(!c||c=='/'){unsigned n=i-start;if(!n||n>V6_COMPONENT_BYTES36||(n==1&&p[start]=='.')||(n==2&&p[start]=='.'&&p[start+1]=='.'))return 0;if(!c)return 1;start=i+1;}
 }return 0;
}
static int find(const v6_entry*t,const char*p){for(unsigned i=0;i<V6_ENTRIES;++i)if(t[i].kind&&equal(t[i].path,p))return (int)i;return -1;}
static unsigned parent_exists(v6_volume*v,const char*p){char b[256];unsigned last=0,i=0;for(;p[i];++i){b[i]=p[i];if(p[i]=='/')last=i;}if(!last)return 1;b[last]=0;int n=find(v->entries,b);return n>=0&&v->entries[n].kind==2;}
/* Validation may reuse the I/O page after the table CRC has been checked.
 * Sort indices only. Disk order and open file indices stay stable. */
_Static_assert(V6_ENTRIES<=UINT16_MAX,"validation workspace");
static int path_order(const char*a,const char*b){
 while(*a&&*a==*b){++a;++b;}
 return (unsigned char)*a-(unsigned char)*b;
}
static unsigned later(const v6_entry*t,unsigned a,unsigned b,unsigned by_path){
 return by_path?path_order(t[a].path,t[b].path)>0:t[a].first>t[b].first;
}
static void sift(const v6_entry*t,uint16_t*order,unsigned n,unsigned i,unsigned by_path){
 for(unsigned child=i*2+1;child<n;child=i*2+1){
  if(child+1<n&&later(t,order[child+1],order[child],by_path))++child;
  if(!later(t,order[child],order[i],by_path))break;
  uint16_t tmp=order[i];order[i]=order[child];order[child]=tmp;i=child;
 }
}
static void sort_indices(const v6_entry*t,uint16_t*order,unsigned n,unsigned by_path){
 for(unsigned i=n/2;i;--i)sift(t,order,n,i-1,by_path);
 while(n>1){
  uint16_t tmp=order[0];order[0]=order[--n];order[n]=tmp;
  sift(t,order,n,0,by_path);
 }
}
static unsigned validate(v6_volume*v,const v6_entry*t){
 uint16_t *order=v->order;
 unsigned used=0;
 for(unsigned i=0;i<V6_ENTRIES;++i){const v6_entry *e=t+i;if(!e->kind){const uint8_t *b=(const uint8_t*)e;for(unsigned k=0;k<sizeof(*e);++k)if(b[k])return V6_INVALID;continue;}
  if((e->kind!=1&&e->kind!=2)||!valid_path(e->path))return V6_INVALID;
  uint64_t n=count(e->size);if(e->kind==2&&(e->first||e->size||e->crc))return V6_INVALID;
  if(e->kind==1&&((!n&&(e->first||e->crc))||(n&&(e->first<V6_DATA_START||e->first>=v->blocks||n>v->blocks-e->first))))return V6_INVALID;
  order[used++]=(uint16_t)i;
 }
 sort_indices(t,order,used,0);
 uint64_t end=V6_DATA_START;
 for(unsigned i=0;i<used;++i){
  const v6_entry *e=t+order[i];
  if(!e->size)continue;
  if(e->first<end)return V6_INVALID;
  end=e->first+count(e->size);
 }
 sort_indices(t,order,used,1);
 for(unsigned i=0;i<used;++i){
  const char *path=t[order[i]].path;
  if(i&&equal(path,t[order[i-1]].path))return V6_INVALID;
  char parent[256];unsigned last=0;
  for(unsigned j=0;path[j];++j){parent[j]=path[j];if(path[j]=='/')last=j;}
  if(!last)continue;
  parent[last]=0;
  unsigned lo=0,hi=used;
  while(lo<hi){
   unsigned mid=lo+(hi-lo)/2;
   if(path_order(t[order[mid]].path,parent)<0)lo=mid+1;else hi=mid;
  }
  if(lo==used||t[order[lo]].kind!=2||!equal(parent,t[order[lo]].path))return V6_INVALID;
 }
 return V6_OK;
}
#ifdef ENGINE_M14
#define RIGHTS_BYTES36 (V6_ENTRIES/4)
_Static_assert(V6_ENTRIES%4==0&&64+RIGHTS_BYTES36<=4092,"rights must fit the bank header");
static unsigned rights36(const uint8_t *map,unsigned i){
 return (map[i/4]>>(2*(i%4)))&3u;
}
static void set_bits36(uint8_t *map,unsigned i,unsigned mask){
 unsigned shift=2*(i%4);
 map[i/4]=(uint8_t)((map[i/4]&~(3u<<shift))|(mask<<shift));
}
static unsigned denied36(const v6_volume *v,unsigned i,unsigned mask){
 return rights36(v->rights36[v->active],i)&mask;
}
unsigned v6_get_denied36(const v6_volume *v,const char *path,unsigned *mask){
 if(!v||!v->mounted||!path||!valid_path(path)||!mask)return V6_INVALID;
 int i=find(v->entries,path);
 if(i<0)return V6_NOTFOUND;
 if(v->entries[i].kind!=1)return V6_INVALID;
 *mask=denied36(v,(unsigned)i,3);
 return V6_OK;
}
#else
#define denied36(v,i,m) ((void)(m),0u)
#endif
static unsigned read_bank(v6_volume*v,unsigned bank,v6_entry*t,uint64_t*gen){
 if(v->read(v->context,bank*BANK_PAGES,v->page,V6_PAGE))return V6_IO;
 const char *magic="ENGINEV6";for(unsigned i=0;i<8;++i)if(v->page[i]!=(uint8_t)magic[i])return V6_INVALID;
 unsigned version=r32(v->page+8);
#ifdef ENGINE_M14
 if(version==4){
  for(unsigned i=0;i<8;i++)if(v->page[40+i]!="EGRW0001"[i])return V6_INVALID;
  copy(v->rights36[bank],v->page+64,RIGHTS_BYTES36);
 }else
#endif
 if(version!=V6_VERSION)return V6_INVALID;
#ifdef ENGINE_M14
 else zero(v->rights36[bank],RIGHTS_BYTES36);
#endif
 if(r32(v->page+12)!=sizeof(v6_entry)||r64(v->page+16)!=v->blocks||!r64(v->page+24)||r32(v->page+32)!=V6_ENTRIES||r32(v->page+4092)!=crc(v->page,4092))return V6_INVALID;
 *gen=r64(v->page+24);uint32_t expected=r32(v->page+36);unsigned offset=0;
 for(unsigned i=0;i<TABLE_PAGES;++i){if(v->read(v->context,bank*BANK_PAGES+1+i,v->page,V6_PAGE))return V6_IO;unsigned bytes=TABLE_BYTES-offset;if(bytes>V6_PAGE)bytes=V6_PAGE;copy((uint8_t*)t+offset,v->page,bytes);offset+=bytes;}
 if(crc(t,TABLE_BYTES)!=expected)return V6_INVALID;
#ifdef ENGINE_M14
 if(version==4)for(unsigned i=0;i<V6_ENTRIES;i++)
  if(t[i].kind!=1&&rights36(v->rights36[bank],i))return V6_INVALID;
#endif
 return validate(v,t);
}
unsigned v6_mount(v6_volume*v){
 v->mounted=0;v->readonly=1;v->previous_valid=0;
 if(!v->read||!v->write||!v->flush||v->blocks<V6_DATA_START+1)return V6_INVALID;
 uint64_t a=0,b=0;unsigned sa=read_bank(v,0,v->entries,&a),sb=read_bank(v,1,v->previous,&b);
#ifdef ENGINE_M14
 /* An unreadable bank may hold a later permission change. A torn write
  * with a failed checksum is different from a transport read failure. */
 if(sa==V6_IO||sb==V6_IO)return V6_IO;
#endif
 if(sa&&sb)return sa==V6_IO||sb==V6_IO?V6_IO:V6_INVALID;
 if(!sa&&!sb&&a==b)return V6_INVALID;
 if(sa||(!sb&&b>a)){copy(v->pending,v->entries,TABLE_BYTES);copy(v->entries,v->previous,TABLE_BYTES);copy(v->previous,v->pending,TABLE_BYTES);v->active=1;v->generation=b;v->previous_valid=!sa;}
 else{v->active=0;v->generation=a;v->previous_valid=!sb;}
 v->mounted=1;v->readonly=0;return V6_OK;
}
#ifdef ENGINE_M14
static void (*capacity_report)(const char*);
void v6_set_capacity_report(void (*report)(const char*)){capacity_report=report;}
static v6_guard148 mutation_guard148;
void v6_set_guard148(v6_guard148 guard){mutation_guard148=guard;}
#endif
static unsigned commit36(v6_volume*v,int changed,unsigned mask){
#ifdef ENGINE_M14
 /* Moves retain their source slot. Clearing an entry also clears its
  * restrictions. Check removals and replacements even in batch commits. */
 uint8_t *next=v->rights36[v->active^1];
 copy(next,v->rights36[v->active],RIGHTS_BYTES36);
 for(unsigned i=0;i<V6_ENTRIES;++i){
  if(!rights36(next,i))continue;
  const v6_entry *a=v->entries+i,*b=v->pending+i;
  if(denied36(v,i,V6_DENY_WRITE)&&(a->kind!=b->kind||a->first!=b->first||
     a->size!=b->size||a->crc!=b->crc||!equal(a->path,b->path)))return V6_ACCESS;
  if(!b->kind)set_bits36(next,i,0);
 }
 if(changed>=0)set_bits36(next,(unsigned)changed,mask);
 unsigned restricted=0;
 for(unsigned i=0;i<RIGHTS_BYTES36;i++)restricted|=next[i];
#ifdef ENGINE_M11
 uint32_t rights_crc36=crc(next,RIGHTS_BYTES36);
#endif
#else
 (void)changed;(void)mask;
#endif
#ifdef ENGINE_M14
 if(mutation_guard148){unsigned denied=mutation_guard148(v,0,v->pending);if(denied)return denied;}
#endif
#ifdef ENGINE_M11
 uint32_t requested_crc11=crc(v->pending,TABLE_BYTES);
#endif
 if(v->generation==UINT64_MAX)return V6_LIMIT;unsigned bank=v->active^1,offset=0;
 for(unsigned i=0;i<TABLE_PAGES;++i){zero(v->page,V6_PAGE);unsigned bytes=TABLE_BYTES-offset;if(bytes>V6_PAGE)bytes=V6_PAGE;copy(v->page,(uint8_t*)v->pending+offset,bytes);offset+=bytes;if(v->write(v->context,bank*BANK_PAGES+1+i,v->page,V6_PAGE)){v->readonly=1;return V6_IO;}}
 if(v->flush(v->context)){v->readonly=1;return V6_IO;}
 zero(v->page,V6_PAGE);copy(v->page,"ENGINEV6",8);w32(v->page+8,V6_VERSION);w32(v->page+12,sizeof(v6_entry));w64(v->page+16,v->blocks);w64(v->page+24,v->generation+1);w32(v->page+32,V6_ENTRIES);w32(v->page+36,crc(v->pending,TABLE_BYTES));
#ifdef ENGINE_M14
 if(restricted){
  w32(v->page+8,4);
  copy(v->page+40,"EGRW0001",8);
  copy(v->page+64,next,RIGHTS_BYTES36);
 }
#endif
 w32(v->page+4092,crc(v->page,4092));
 if(v->write(v->context,bank*BANK_PAGES,v->page,V6_PAGE)||v->flush(v->context)){v->readonly=1;return V6_IO;}
#ifdef ENGINE_M11
 uint64_t confirmed_generation11=0;
 if(read_bank(v,bank,v->pending,&confirmed_generation11)||confirmed_generation11!=v->generation+1||crc(v->pending,TABLE_BYTES)!=requested_crc11
#ifdef ENGINE_M14
    ||crc(next,RIGHTS_BYTES36)!=rights_crc36
#endif
    ){v->readonly=1;return V6_IO;}
#endif
 copy(v->previous,v->entries,TABLE_BYTES);copy(v->entries,v->pending,TABLE_BYTES);v->previous_valid=1;v->active=bank;++v->generation;return V6_OK;
}
static unsigned commit(v6_volume *v){return commit36(v,-1,0);}
#ifdef ENGINE_M14
unsigned v6_set_denied36(v6_volume *v,const char *path,unsigned mask){
 unsigned prior=0,status=v6_get_denied36(v,path,&prior);
 if(status)return status;
 if(mask&~3u)return V6_INVALID;
 if(v->readonly)return V6_RO;
 if(mutation_guard148&&(status=mutation_guard148(v,path,0)))return status;
 if(prior==mask)return V6_OK;
 int index=find(v->entries,path);
 copy(v->pending,v->entries,TABLE_BYTES);
 return commit36(v,index,mask);
}
/* Only for explicitly staged copies. The original 70-page table stays
 * readable until the independent second bank has been flushed and checked. */
unsigned v6_import_staged(v6_volume*v){
 enum { legacy_slots=1024, legacy_pages=70, shift=V6_DATA_START-160 };
 _Static_assert(legacy_slots*sizeof(v6_entry)==legacy_pages*V6_PAGE,"legacy table");
 _Static_assert(legacy_pages<BANK_PAGES,"staging overlaps first commit");
 if(v->mounted||!v->read||!v->write||!v->flush||v->blocks<=V6_DATA_START)return V6_INVALID;
 if(v->read(v->context,0,v->page,V6_PAGE))return V6_IO;
 for(unsigned i=0;i<8;i++)if(v->page[i]!="ENGIMP01"[i])return V6_INVALID;
 uint64_t gen=r64(v->page+24);
 if(r32(v->page+8)!=1||r32(v->page+12)!=sizeof(v6_entry)||r64(v->page+16)!=v->blocks||
    !gen||gen>UINT64_MAX-2||r32(v->page+32)!=legacy_slots||
    r32(v->page+4092)!=crc(v->page,4092))return V6_INVALID;
 uint32_t expected=r32(v->page+36);
 zero(v->rights36,sizeof(v->rights36));
 zero(v->entries,TABLE_BYTES);
 for(unsigned i=0;i<legacy_pages;i++)
  if(v->read(v->context,1+i,(uint8_t*)v->entries+i*V6_PAGE,V6_PAGE))return V6_IO;
 if(crc(v->entries,legacy_pages*V6_PAGE)!=expected)return V6_INVALID;
 for(unsigned i=0;i<legacy_slots;i++){
  v6_entry*e=v->entries+i;
  if(e->kind==1&&e->size){
   if(e->first<160||e->first>=v->blocks-shift)return V6_INVALID;
   e->first+=shift;
  }
 }
 if(validate(v,v->entries))return V6_INVALID;
 v->mounted=1;
 v->readonly=1;
 for(unsigned i=0;i<legacy_slots;i++)if(v->entries[i].kind==1){
  unsigned s=v6_verify(v,v->entries[i].path);
  if(s){v->mounted=0;return s;}
 }
 v->mounted=0;
 v->active=0;
 v->generation=gen;
 for(unsigned i=0;i<2;i++){
  copy(v->pending,v->entries,TABLE_BYTES);
  unsigned s=commit(v);
  if(s)return s;
 }
 return v6_mount(v);
}
#endif
unsigned v6_format(v6_volume*v){
#ifdef ENGINE_M14
 if(mutation_guard148){unsigned denied=mutation_guard148(v,0,0);if(denied)return denied;}
#endif
 if(!v->read||!v->write||!v->flush||v->blocks<V6_DATA_START+1)return V6_INVALID;
 v->mounted=0;v->readonly=1;zero(v->page,V6_PAGE);
 /* Caller owns destructive confirmation. Invalidate both banks before format. */
 if(v->write(v->context,0,v->page,V6_PAGE)||v->write(v->context,BANK_PAGES,v->page,V6_PAGE)||v->flush(v->context))return V6_IO;
#ifdef ENGINE_M14
 zero(v->rights36,sizeof(v->rights36));
#endif
 zero(v->entries,TABLE_BYTES);zero(v->previous,TABLE_BYTES);zero(v->pending,TABLE_BYTES);v->generation=0;v->active=1;v->previous_valid=0;
 unsigned s=commit(v);if(s)return s;v->mounted=1;v->readonly=0;return V6_OK;
}
static unsigned slot_for(v6_volume*v,const char*p,int*index){
 if(!v->mounted||v->readonly)return V6_RO;if(!valid_path(p)||!parent_exists(v,p))return V6_INVALID;
#ifdef ENGINE_M14
 if(mutation_guard148){unsigned denied=mutation_guard148(v,p,0);if(denied)return denied;}
#endif
 *index=find(v->entries,p);if(*index<0)for(unsigned i=0;i<V6_ENTRIES;++i)if(!v->entries[i].kind){*index=(int)i;break;}
 if(*index<0){
#ifdef ENGINE_M14
  if(capacity_report)capacity_report("volume_catalog_full");
#endif
  return V6_FULL;
 }return V6_OK;
}
static unsigned prepare(v6_volume*v,const char*p,int*index){
 unsigned result=slot_for(v,p,index);
 if(!result)copy(v->pending,v->entries,TABLE_BYTES);
 return result;
}
unsigned v6_mkdir(v6_volume*v,const char*p){int n;unsigned s=prepare(v,p,&n);if(s)return s;if(v->entries[n].kind)return V6_EXISTS;v6_entry *e=v->pending+n;zero(e,sizeof(*e));unsigned i=0;do{e->path[i]=p[i];}while(p[i++]);e->kind=2;return commit(v);}
#if defined(ENGINE_M14) && defined(ENGINE_M7)
/* Sealed writes reserve extents but are not names in the mounted catalog
 * until the whole group passes the usual bank commit and readback. */
static struct {v6_volume *volume;unsigned used;v6_entry files[V6_GROUP];} staged;
void v6_discard(v6_volume *v){
 if(staged.volume==v)zero(&staged,sizeof(staged));
}
unsigned v6_publish(v6_volume *v){
 if(!staged.used)return V6_OK;
 if(staged.volume!=v||!v->mounted||v->readonly)return V6_INVALID;
 copy(v->pending,v->entries,TABLE_BYTES);
 unsigned at=0;
 for(unsigned i=0;i<staged.used;i++){
  const v6_entry *file=staged.files+i;
  if(find(v->entries,file->path)>=0||!parent_exists(v,file->path))return V6_INVALID;
  while(at<V6_ENTRIES&&v->pending[at].kind)++at;
  if(at==V6_ENTRIES)return V6_FULL;
  copy(v->pending+at++,file,sizeof(*file));
 }
 unsigned result=commit(v);
 if(!result)v6_discard(v);
 return result;
}
unsigned v6_collect(v6_volume *v){
 if(stream7.volume!=v||!stream7.verified_done||!stream7.sealed||v->readonly||
    (staged.volume&&staged.volume!=v)||staged.used>=V6_GROUP)return V6_INVALID;
 for(unsigned i=0;i<staged.used;i++)if(equal(staged.files[i].path,stream7.path))return V6_EXISTS;
 staged.volume=v;
 v6_entry *e=staged.files+staged.used++;
 copy(e->path,stream7.path,256);
 e->kind=1;e->first=stream7.size?stream7.first:0;e->size=stream7.size;e->crc=~stream7.sum;
 v6_stream_abort(v);
 return staged.used==V6_GROUP?v6_publish(v):V6_OK;
}
unsigned v6_move_files(v6_volume *v,const v6_move *moves,unsigned n){
 if(!v->mounted||v->readonly||!moves||!n||n>V6_GROUP)return V6_INVALID;
 copy(v->pending,v->entries,TABLE_BYTES);
 for(unsigned i=0;i<n;++i){
  const char *from=moves[i].from,*to=moves[i].to;
  if(!valid_path(from)||!valid_path(to)||!parent_exists(v,to))return V6_INVALID;
  int index=find(v->entries,from);
  if(index<0||v->entries[index].kind!=1||!equal(v->pending[index].path,from))return V6_INVALID;
  if(find(v->entries,to)>=0)return V6_EXISTS;
  for(unsigned j=0;j<i;++j)if(equal(moves[j].to,to))return V6_EXISTS;
  if(mutation_guard148){
   unsigned denied=mutation_guard148(v,from,0);
   if(denied)return denied;
  }
  zero(v->pending[index].path,256);
  for(unsigned j=0;to[j];++j)v->pending[index].path[j]=to[j];
 }
 return commit(v);
}
#endif
static uint64_t allocate(v6_volume*v,uint64_t n){
 uint64_t first=V6_DATA_START;
#if defined(ENGINE_M14) && defined(ENGINE_M7)
 /* Prefer unused tail space in one pass. Retain the gap search for nearly
  * full disks and never reuse an extent still covered by the older bank. */
 uint64_t tail=first;
 for(unsigned bank=0;bank<1+v->previous_valid;++bank){
  const v6_entry *table=bank?v->previous:v->entries;
  for(unsigned i=0;i<V6_ENTRIES;++i)if(table[i].size){
   uint64_t end=table[i].first+count(table[i].size);
   if(end>tail)tail=end;
  }
 }
 if(stream7.volume==v&&stream7.first+stream7.pages>tail)tail=stream7.first+stream7.pages;
 if(staged.volume==v)for(unsigned i=0;i<staged.used;i++){
  uint64_t end=staged.files[i].first+count(staged.files[i].size);
  if(end>tail)tail=end;
 }
 if(tail<=v->blocks&&n<=v->blocks-tail)return tail;
#endif
 /* Each conflict advances past an extent; at most two tables of extents. */
 for(unsigned attempts=0;attempts<=V6_ENTRIES*2+128;++attempts){if(first>v->blocks||n>v->blocks-first)return 0;uint64_t next=first;
#ifdef ENGINE_M7
  if(stream7.volume==v&&first<stream7.first+stream7.pages&&stream7.first<first+n)next=stream7.first+stream7.pages;
#endif
  for(unsigned bank=0;bank<1+v->previous_valid;++bank){const v6_entry*t=bank?v->previous:v->entries;for(unsigned i=0;i<V6_ENTRIES;++i){uint64_t m=count(t[i].size);if(m&&first<t[i].first+m&&t[i].first<first+n&&next<t[i].first+m)next=t[i].first+m;}}
#if defined(ENGINE_M14) && defined(ENGINE_M7)
  if(staged.volume==v)for(unsigned i=0;i<staged.used;i++){
   uint64_t start=staged.files[i].first,end=start+count(staged.files[i].size);
   if(first<end&&start<first+n&&end>next)next=end;
  }
#endif
  if(next==first)return first;first=next;
 }return 0;
}
static unsigned no_extent(uint64_t pages,const v6_volume*v){
#ifdef ENGINE_M14
 if(capacity_report)capacity_report(pages>v->blocks-V6_DATA_START?"file_exceeds_volume":"no_contiguous_extent");
#else
 (void)pages;(void)v;
#endif
 return V6_FULL;
}
#ifdef ENGINE_M14
/* Publish a list of new immutable records together or publish none.
 * Write to unused pages and verify every payload before switching banks. */
unsigned v6_insert_records36(v6_volume*v,const v6_insert36*head){
 if(!v->mounted||v->readonly)return V6_RO;
 if(!head)return V6_INVALID;
 copy(v->pending,v->entries,TABLE_BYTES);
 unsigned total=0,index=0;
 for(const v6_insert36*r=head;r;r=r->next){
  if(!r->data||!r->bytes||r->bytes>V6_PAGE||!valid_path(r->path)||!parent_exists(v,r->path))return V6_INVALID;
  if(find(v->pending,r->path)>=0)return V6_EXISTS;
  if(mutation_guard148&&mutation_guard148(v,r->path,0))return V6_ACCESS;
  while(index<V6_ENTRIES&&v->pending[index].kind)index++;
  if(index==V6_ENTRIES)return V6_FULL;
  v6_entry*e=&v->pending[index++];
  copy(e->path,r->path,256);e->kind=1;e->size=r->bytes;e->crc=crc(r->data,r->bytes);
  total++;
 }
 uint64_t first=allocate(v,total);if(!first)return no_extent(total,v);
 unsigned used=0;
 for(unsigned i=0;i<index;i++)
  if(!v->entries[i].kind&&v->pending[i].kind)v->pending[i].first=first+used++;
 if(used!=total||validate(v,v->pending))return V6_INVALID;
 uint64_t page=first;
 for(const v6_insert36*r=head;r;r=r->next){
  zero(v->page,V6_PAGE);copy(v->page,r->data,r->bytes);
  if(v->write(v->context,page++,v->page,V6_PAGE)){v->readonly=1;return V6_IO;}
 }
 if(v->flush(v->context)){v->readonly=1;return V6_IO;}
 page=first;
 for(const v6_insert36*r=head;r;r=r->next)
  if(v->read(v->context,page++,v->page,V6_PAGE)||crc(v->page,r->bytes)!=crc(r->data,r->bytes)){
   v->readonly=1;return V6_IO;
  }
 return commit(v);
}
/* Atomic rekey of single-page records. The transform produces a new path
 * and record, or an empty path to leave that entry untouched. Re-run it
 * against the unchanged source catalog after preflight. */
unsigned v6_rewrite_records36(v6_volume*v,v6_transform36 transform,void*context,void*scratch){
 if(!v->mounted||v->readonly)return V6_RO;
 copy(v->pending,v->entries,TABLE_BYTES);
 unsigned total=0;
 for(unsigned i=0;i<V6_ENTRIES;i++){
  const v6_entry*e=&v->entries[i];if(e->kind!=1)continue;
  char path[256]={0};
  unsigned s=transform(context,e,path,scratch);if(s)return s;
  if(!path[0])continue;
  if(e->size>V6_PAGE||!e->size||!valid_path(path)||!parent_exists(v,path))return V6_INVALID;
  if(denied36(v,i,V6_DENY_READ|V6_DENY_WRITE))return V6_ACCESS;
  if(mutation_guard148&&(mutation_guard148(v,e->path,0)||mutation_guard148(v,path,0)))return V6_ACCESS;
  int old=find(v->entries,path);if(old>=0&&old!=(int)i)return V6_EXISTS;
  copy(v->pending[i].path,path,256);v->pending[i].first=0;total++;
 }
 if(!total)return V6_NOTFOUND;
 uint64_t first=allocate(v,total);if(!first)return no_extent(total,v);
 unsigned used=0;
 for(unsigned i=0;i<V6_ENTRIES;i++){
  v6_entry*e=&v->pending[i];if(e->kind!=1||!e->size||e->first)continue;
  char path[256]={0};unsigned s=transform(context,&v->entries[i],path,scratch);
  if(s)return s;
  if(!equal(path,e->path)||used>=total)return V6_INVALID;
  e->first=first+used++;e->crc=crc(scratch,(unsigned)e->size);
  zero(v->page,V6_PAGE);copy(v->page,scratch,(unsigned)e->size);
  if(v->write(v->context,e->first,v->page,V6_PAGE)){v->readonly=1;return V6_IO;}
 }
 if(used!=total||validate(v,v->pending))return V6_INVALID;
 if(v->flush(v->context)){v->readonly=1;return V6_IO;}
 for(unsigned i=0;i<V6_ENTRIES;i++){
  const v6_entry*e=&v->pending[i];
  if(e->first>=first&&e->first<first+total&&
    (v->read(v->context,e->first,v->page,V6_PAGE)||crc(v->page,(unsigned)e->size)!=e->crc)){
   v->readonly=1;return V6_IO;
  }
 }
 return commit(v);
}
unsigned v6_replace36(v6_volume*v,const char*const*names,const char*const*meta,
                      const void*updated,const void*saved,unsigned bytes){
 unsigned count36=names[2]?3:2;
 if(!updated||!bytes||bytes>V6_PAGE||(names[2]&&!saved))return V6_INVALID;
 int data[3],record[3];
 for(unsigned i=0;i<count36;i++){
  for(unsigned j=0;j<count36;j++)
   if(equal(names[i],meta[j])||(j<i&&(equal(names[i],names[j])||equal(meta[i],meta[j]))))return V6_INVALID;
  for(unsigned k=0;k<2;k++){
   const char*path=k?meta[i]:names[i];
   int index;unsigned s=slot_for(v,path,&index);if(s)return s;
   if(!v->entries[index].kind){
    if(!k&&i<2)return V6_NOTFOUND;
    index=-1;
   }else{
    if(v->entries[index].kind!=1)return V6_INVALID;
    if(denied36(v,index,V6_DENY_WRITE|V6_DENY_READ))return V6_ACCESS;
    s=v6_verify(v,path);if(s)return s;
   }
   if(k)record[i]=index;else data[i]=index;
  }
 }
 copy(v->pending,v->entries,TABLE_BYTES);
 /* Retain the destination slot and its rights. Reuse the now vacant
  * source slot for a new backup. No payload bytes need to be recopied. */
 v6_entry *dest=v->pending+data[0],*src=v->pending+data[1];
 if(names[2]){
  int b=data[2]<0?data[1]:data[2];
  v6_entry *backup=v->pending+b;
  copy(backup,dest,sizeof(*backup));zero(backup->path,sizeof(backup->path));
  for(unsigned z=0;names[2][z];z++)backup->path[z]=names[2][z];
 }
 const v6_entry *fresh=v->entries+data[1];
 dest->first=fresh->first;dest->size=fresh->size;dest->crc=fresh->crc;
 if(!names[2]||data[2]>=0)zero(src,sizeof(*src));
 if(record[1]>=0)zero(v->pending+record[1],sizeof(v6_entry));
 unsigned pages=count36-1;
 uint64_t first=allocate(v,pages);if(!first)return no_extent(pages,v);
 for(unsigned j=0;j<pages;j++){
  unsigned k=j?2:0;int n=record[k];
  if(n<0){
   for(unsigned i=0;i<V6_ENTRIES;i++)
    if(!v->pending[i].kind&&!v->entries[i].kind){n=(int)i;break;}
   if(n<0)return V6_FULL;
  }
  v6_entry *e=v->pending+n;zero(e,sizeof(*e));e->kind=1;e->size=bytes;e->first=first+j;
  for(unsigned z=0;meta[k][z];z++)e->path[z]=meta[k][z];
  zero(v->page,V6_PAGE);copy(v->page,j?saved:updated,bytes);e->crc=crc(v->page,bytes);
  if(v->write(v->context,e->first,v->page,V6_PAGE)){v->readonly=1;return V6_IO;}
 }
 if(v->flush(v->context)){v->readonly=1;return V6_IO;}
 for(unsigned j=0;j<pages;j++)
  if(v->read(v->context,first+j,v->page,V6_PAGE)||crc(v->page,bytes)!=crc(j?saved:updated,bytes)){
   v->readonly=1;return V6_IO;
  }
 if(validate(v,v->pending))return V6_INVALID;
 return commit36(v,names[2]&&data[2]<0?data[1]:-1,rights36(v->rights36[v->active],data[0]));
}
#endif
unsigned v6_put(v6_volume*v,const char*p,uint64_t size,v6_source source,void*ctx){
 int n;unsigned s=prepare(v,p,&n);if(s)return s;if(v->entries[n].kind==2||(!source&&size))return V6_INVALID;
 if(denied36(v,n,V6_DENY_WRITE))return V6_ACCESS;
 uint64_t pages=count(size);if(pages>v->blocks-V6_DATA_START)return no_extent(pages,v);uint64_t first=pages?allocate(v,pages):0;if(pages&&!first)return no_extent(pages,v);
 uint32_t sum=~0u;for(uint64_t i=0;i<pages;++i){
#ifdef ENGINE_M74
 audio74_pump();
#endif
 unsigned bytes=(unsigned)(size-i*V6_PAGE>V6_PAGE?V6_PAGE:size-i*V6_PAGE);zero(v->page,V6_PAGE);if(source(ctx,i*V6_PAGE,v->page,bytes))return V6_IO;sum=crc_next(sum,v->page,bytes);if(v->write(v->context,first+i,v->page,V6_PAGE)){v->readonly=1;return V6_IO;}}
 if(v->flush(v->context)){v->readonly=1;return V6_IO;}
#ifdef ENGINE_M11
 uint32_t check11=~0u;for(uint64_t at=0;at<pages;++at){if(v->read(v->context,first+at,v->page,V6_PAGE)){v->readonly=1;return V6_IO;}unsigned bytes=(unsigned)(size-at*V6_PAGE>V6_PAGE?V6_PAGE:size-at*V6_PAGE);check11=crc_next(check11,v->page,bytes);}if(check11!=sum){v->readonly=1;return V6_IO;}
#endif
 v6_entry *e=v->pending+n;zero(e,sizeof(*e));unsigned i=0;do{e->path[i]=p[i];}while(p[i++]);e->first=first;e->size=size;e->crc=~sum;e->kind=1;return commit(v);
}
static unsigned read_data36(v6_volume*v,const char*p,uint64_t off,void*data,unsigned cap,unsigned*bytes,unsigned required){
 if(!bytes||!v->mounted||!valid_path(p)||(!data&&cap))return V6_INVALID;*bytes=0;int n=find(v->entries,p);if(n<0)return V6_NOTFOUND;const v6_entry *e=v->entries+n;if(e->kind!=1||off>e->size)return V6_INVALID;
 if(denied36(v,n,required))return V6_ACCESS;
 if(e->size-off<cap)cap=(unsigned)(e->size-off);while(*bytes<cap){uint64_t pos=off+*bytes;unsigned at=(unsigned)(pos%V6_PAGE),length=V6_PAGE-at;if(length>cap-*bytes)length=cap-*bytes;if(v->read(v->context,e->first+pos/V6_PAGE,v->page,V6_PAGE))return V6_IO;copy((uint8_t*)data+*bytes,v->page+at,length);*bytes+=length;}return V6_OK;
}
unsigned v6_read(v6_volume*v,const char*p,uint64_t off,void*data,unsigned cap,unsigned*bytes){
 return read_data36(v,p,off,data,cap,bytes,V6_DENY_READ);
}
static unsigned verify_data36(v6_volume*v,const char*p,unsigned required){if(!v->mounted||!valid_path(p))return V6_INVALID;int n=find(v->entries,p);if(n<0)return V6_NOTFOUND;const v6_entry *e=v->entries+n;if(e->kind!=1)return V6_INVALID;
 if(denied36(v,n,required))return V6_ACCESS;
 uint32_t sum=~0u;
 for(uint64_t i=0;i<count(e->size);++i){
#ifdef ENGINE_M74
 audio74_pump();
#endif
 if(v->read(v->context,e->first+i,v->page,V6_PAGE))return V6_IO;unsigned bytes=(unsigned)(e->size-i*V6_PAGE>V6_PAGE?V6_PAGE:e->size-i*V6_PAGE);sum=crc_next(sum,v->page,bytes);}return ~sum==e->crc?V6_OK:V6_INVALID;
}
unsigned v6_verify(v6_volume*v,const char*p){
 return verify_data36(v,p,V6_DENY_READ);
}
#ifdef ENGINE_M14
/* Internal copy-on-write page preservation only. No user buffer may be
 * supplied here. Never use as a read, mapping or file-copy source. */
unsigned v6_preserve_page36(v6_volume*v,const char*p,uint64_t off,void*page,unsigned cap,unsigned*bytes){
 if(cap>V6_PAGE||(off%V6_PAGE)+cap>V6_PAGE)return V6_INVALID;
 return read_data36(v,p,off,page,cap,bytes,V6_DENY_WRITE);
}
unsigned v6_verify_update36(v6_volume*v,const char*p){
 return verify_data36(v,p,V6_DENY_WRITE);
}
#endif
unsigned v6_remove(v6_volume*v,const char*p){int n;unsigned s=prepare(v,p,&n);if(s)return s;if(!v->entries[n].kind)return V6_NOTFOUND;if(v->entries[n].kind==2){unsigned len=0;while(p[len])++len;for(unsigned i=0;i<V6_ENTRIES;++i)if(v->entries[i].kind){unsigned j=0;while(j<len&&v->entries[i].path[j]==p[j])++j;if(j==len&&v->entries[i].path[j]=='/')return V6_INVALID;}}
 zero(v->pending+n,sizeof(v6_entry));return commit(v);
}
uint64_t v6_capacity(const v6_volume*v){return v->blocks>=V6_DATA_START?(v->blocks-V6_DATA_START)*V6_PAGE:0;}
#ifdef ENGINE_M8
unsigned v6_rename(v6_volume*v,const char*source,const char*target,unsigned replace){
 if(!valid_path(source)||!valid_path(target)||replace>1)return V6_INVALID;
 int from;unsigned s=prepare(v,source,&from);if(s)return s;if(!v->entries[from].kind)return V6_NOTFOUND;
 if(equal(source,target))return V6_OK;if(v->entries[from].kind!=1||!parent_exists(v,target))return V6_INVALID;
 int to=find(v->entries,target);if(to>=0&&(!replace||v->entries[to].kind!=1))return V6_EXISTS;
 if(to>=0)zero(v->pending+to,sizeof(v6_entry));zero(v->pending[from].path,256);unsigned i=0;do{v->pending[from].path[i]=target[i];}while(target[i++]);
 return commit(v);
}
#endif
uint64_t v6_used(const v6_volume*v){uint64_t n=0;for(unsigned i=0;i<V6_ENTRIES;++i)n+=count(v->entries[i].size)*V6_PAGE;return n;}
#ifdef ENGINE_M74
unsigned v6_read_scratch(v6_volume *v,const char *p,uint64_t off,void *data,unsigned cap,unsigned *bytes,void *scratch){
 if(!v||!bytes||!scratch||data==scratch||!v->mounted||!valid_path(p)||(!data&&cap))return V6_INVALID;*bytes=0;
 int n=find(v->entries,p);if(n<0)return V6_NOTFOUND;const v6_entry *e=v->entries+n;if(e->kind!=1||off>e->size)return V6_INVALID;
 if(denied36(v,n,V6_DENY_READ))return V6_ACCESS;
 if(e->size-off<cap)cap=(unsigned)(e->size-off);
 while(*bytes<cap){uint64_t pos=off+*bytes;unsigned at=(unsigned)(pos%V6_PAGE),length=V6_PAGE-at;if(length>cap-*bytes)length=cap-*bytes;
  if(v->read(v->context,e->first+pos/V6_PAGE,scratch,V6_PAGE))return V6_IO;copy((uint8_t *)data+*bytes,(uint8_t *)scratch+at,length);*bytes+=length;
 }return V6_OK;
}
#endif
#ifdef ENGINE_M7
void v6_stream_abort(v6_volume*v){if(stream7.volume==v)zero(&stream7,sizeof(stream7));}
unsigned v6_stream_begin(v6_volume*v,const char*p,uint64_t limit){
#ifdef ENGINE_M14
 if(stream7.volume||!limit)return V6_LIMIT;
#else
 if(stream7.volume||!limit||limit>64u*1024*1024)return V6_LIMIT;
#endif
 int n;unsigned s=slot_for(v,p,&n);if(s)return s;if(v->entries[n].kind)return V6_EXISTS;
 uint64_t pages=count(limit),first=allocate(v,pages);if(!first)return no_extent(pages,v);
 zero(&stream7,sizeof(stream7));stream7.volume=v;stream7.first=first;stream7.pages=pages;stream7.limit=limit;stream7.sum=~0u;
 unsigned i=0;do{stream7.path[i]=p[i];}while(p[i++]);return V6_OK;
}
unsigned v6_stream_append(v6_volume*v,const void*data,unsigned bytes){
#ifdef ENGINE_M74
 audio74_pump();
#endif
#ifdef ENGINE_M11
 if(stream7.sealed)return V6_INVALID;
#endif
 if(stream7.volume!=v||(!data&&bytes)||bytes>V6_PAGE-stream7.used||bytes>stream7.limit-stream7.size)return V6_INVALID;
 if(v->readonly){v6_stream_abort(v);return V6_RO;}
 copy(stream7.page+stream7.used,data,bytes);stream7.used+=bytes;stream7.size+=bytes;stream7.sum=crc_next(stream7.sum,data,bytes);
 if(stream7.used==V6_PAGE){
  if(v->write(v->context,stream7.first+(stream7.size-1)/V6_PAGE,stream7.page,V6_PAGE)){v->readonly=1;v6_stream_abort(v);return V6_IO;}
  stream7.used=0;zero(stream7.page,V6_PAGE);
 }return V6_OK;
}
unsigned v6_stream_finish(v6_volume*v){
 if(stream7.volume!=v)return V6_INVALID;
 int n;unsigned s=prepare(v,stream7.path,&n);
 if(!s&&v->entries[n].kind)s=V6_EXISTS;
#ifdef ENGINE_M11
 if(!s&&!stream7.sealed){s=v6_stream_seal11(v);unsigned done11=0;while(!s&&!done11)s=v6_stream_check11(v,&done11);}
 if(!s&&!stream7.verified_done)s=V6_INVALID;
#else
 if(!s&&stream7.used&&v->write(v->context,stream7.first+stream7.size/V6_PAGE,stream7.page,V6_PAGE)){v->readonly=1;s=V6_IO;}
 if(!s&&v->flush(v->context)){v->readonly=1;s=V6_IO;}
#endif
 if(!s){v6_entry *e=v->pending+n;zero(e,sizeof(*e));copy(e->path,stream7.path,256);
  e->kind=1;e->first=stream7.size?stream7.first:0;e->size=stream7.size;e->crc=~stream7.sum;s=commit(v);}
 v6_stream_abort(v);return s;
}
#endif

#ifdef ENGINE_M11
static unsigned within11(const char*path,const char*root){unsigned n=0;while(root[n]&&path[n]==root[n])++n;return !root[n]&&(!path[n]||path[n]=='/');}
static unsigned move_tree11(v6_volume*v,const char*source,const char*target,unsigned replace,unsigned replace_tree){
 if(!valid_path(source)||!valid_path(target)||replace>1)return V6_INVALID;
 int from;unsigned status=prepare(v,source,&from);if(status)return status;if(!v->entries[from].kind)return V6_NOTFOUND;
 if(equal(source,target))return V6_OK;
 if(v->entries[from].kind==1)return v6_rename(v,source,target,replace);
 if(within11(target,source)||!parent_exists(v,target))return V6_INVALID;
 int to=find(v->entries,target);
 if(to>=0){
  if(!replace_tree)return V6_EXISTS;
  if(v->entries[to].kind!=2||within11(source,target))return V6_INVALID;
  for(unsigned i=0;i<V6_ENTRIES;++i)
   if(v->entries[i].kind&&within11(v->entries[i].path,target))zero(v->pending+i,sizeof(v6_entry));
 }
 unsigned old_length=0,new_length=0;while(source[old_length])++old_length;while(target[new_length])++new_length;
 for(unsigned i=0;i<V6_ENTRIES;++i){const v6_entry*e=v->entries+i;if(!e->kind||!within11(e->path,source))continue;
  unsigned size=0;while(e->path[size])++size;if(new_length+size-old_length>=256)return V6_LIMIT;
  char changed[256];copy(changed,target,new_length);copy(changed+new_length,e->path+old_length,size-old_length+1);
  if(!valid_path(changed))return V6_LIMIT;zero(v->pending[i].path,256);copy(v->pending[i].path,changed,new_length+size-old_length+1);
 }
 if(validate(v,v->pending))return V6_INVALID;return commit(v);
}
unsigned v6_move_tree11(v6_volume*v,const char*source,const char*target,unsigned replace){
 return move_tree11(v,source,target,replace,0);
}
#ifdef ENGINE_M14
unsigned v6_replace_tree1412(v6_volume *v,const char *stage,const char *target){
 return move_tree11(v,stage,target,0,1);
}
/* Publish a verified staging subtree in one table commit. Files outside its
 * relative paths retain their backing entries. The stage may be inside target. */
/* Flat registry values are sibling files named <key>.<value hash>. */
unsigned v6_remove_registry_key1412(v6_volume *v,const char *key){
 int index;
 unsigned status=prepare(v,key,&index);
 if(status)return status;
 if(v->entries[index].kind!=1)return V6_NOTFOUND;
 unsigned length=0;
 while(key[length])++length;
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *entry=v->entries+i;
  if(!entry->kind)continue;
  unsigned matched=0;
  while(matched<length&&entry->path[matched]==key[matched])++matched;
  if(matched!=length||entry->path[length]!='.')continue;
  const char *suffix=entry->path+length+1;
  unsigned digits=0;
  while((suffix[digits]>='0'&&suffix[digits]<='9')||(suffix[digits]>='a'&&suffix[digits]<='f'))++digits;
  if(entry->kind!=1||digits!=29||suffix[digits])return V6_INVALID;
  zero(v->pending+i,sizeof(v6_entry));
 }
 zero(v->pending+index,sizeof(v6_entry));
 return commit(v);
}

unsigned v6_overlay_files1412(v6_volume *v,const char *stage,const char *target,
                              const uint8_t remove[V6_ENTRIES/8]){
 if(!valid_path(stage)||!valid_path(target)||within11(target,stage))return V6_INVALID;
 int from;
 unsigned status=prepare(v,stage,&from);
 if(status)return status;
 int root=find(v->entries,target);
 if(v->entries[from].kind!=2||root<0||v->entries[root].kind!=2)return V6_INVALID;
 unsigned old_length=0,new_length=0;
 while(stage[old_length])++old_length;
 while(target[new_length])++new_length;
 if(remove)for(unsigned i=0;i<V6_ENTRIES;++i){
  if(!(remove[i/8]&(1u<<(i%8))))continue;
  const v6_entry *entry=v->entries+i;
  if(entry->kind!=1||!within11(entry->path,target)||within11(entry->path,stage))return V6_INVALID;
  zero(v->pending+i,sizeof(v6_entry));
 }
 for(unsigned i=0;i<V6_ENTRIES;++i){
  const v6_entry *entry=v->entries+i;
  if(!entry->kind||!within11(entry->path,stage))continue;
  if(i==(unsigned)from){
   zero(v->pending+i,sizeof(v6_entry));
   continue;
  }
  unsigned tail=0;
  while(entry->path[old_length+tail])++tail;
  if(new_length+tail>=256)return V6_LIMIT;
  char path[256];
  copy(path,target,new_length);
  copy(path+new_length,entry->path+old_length,tail+1);
  if(!valid_path(path)||within11(path,stage))return V6_INVALID;
  int previous=find(v->pending,path);
  if(previous>=0){
   if(entry->kind!=v->entries[previous].kind)return V6_EXISTS;
   if(entry->kind==2){
    zero(v->pending+i,sizeof(v6_entry));
    continue;
   }
   zero(v->pending+previous,sizeof(v6_entry));
  }
  zero(v->pending[i].path,256);
  copy(v->pending[i].path,path,new_length+tail+1);
 }
 if(validate(v,v->pending))return V6_INVALID;
 return commit(v);
}
unsigned v6_overlay_tree1410(v6_volume *v,const char *stage,const char *target){
 return v6_overlay_files1412(v,stage,target,0);
}
#endif
#ifdef ENGINE_M14
unsigned v6_remove_trees1412(v6_volume *v,const char *const *roots,unsigned count){
 if(!v->mounted||v->readonly)return V6_RO;
 if(!roots||!count||count>V6_ENTRIES)return V6_INVALID;
 for(unsigned i=0;i<count;++i){
  const char *root=roots[i];
  if(!root||!valid_path(root)||!parent_exists(v,root))return V6_INVALID;
  if(mutation_guard148){unsigned denied=mutation_guard148(v,root,0);if(denied)return denied;}
  if(find(v->entries,root)<0)return V6_NOTFOUND;
 }
 copy(v->pending,v->entries,TABLE_BYTES);
 for(unsigned i=0;i<V6_ENTRIES;++i){
  if(!v->entries[i].kind)continue;
  for(unsigned j=0;j<count;++j){
   if(!within11(v->entries[i].path,roots[j]))continue;
   zero(v->pending+i,sizeof(v6_entry));
   break;
  }
 }
 return commit(v);
}
#endif
unsigned v6_remove_tree11(v6_volume*v,const char*source){
#ifdef ENGINE_M14
 return v6_remove_trees1412(v,&source,1);
#else
 int from;unsigned status=prepare(v,source,&from);if(status)return status;if(!v->entries[from].kind)return V6_NOTFOUND;
 for(unsigned i=0;i<V6_ENTRIES;++i)if(v->entries[i].kind&&within11(v->entries[i].path,source))zero(v->pending+i,sizeof(v6_entry));
 return commit(v);
#endif
}
unsigned v6_stream_seal11(v6_volume*v){
 if(stream7.volume!=v||stream7.sealed)return V6_INVALID;
 if(v->readonly)return V6_RO;
 if(stream7.used&&v->write(v->context,stream7.first+stream7.size/V6_PAGE,stream7.page,V6_PAGE)){v->readonly=1;return V6_IO;}
 if(v->flush(v->context)){v->readonly=1;return V6_IO;}
 stream7.sealed=1;stream7.verified=0;stream7.verify_sum=~0u;stream7.verified_done=0;return V6_OK;
}
unsigned v6_stream_check11(v6_volume*v,unsigned*done){
 if(!done||stream7.volume!=v||!stream7.sealed)return V6_INVALID;*done=0;
 if(v->readonly)return V6_RO;
 if(stream7.verified<stream7.size){unsigned bytes=(unsigned)(stream7.size-stream7.verified>V6_PAGE?V6_PAGE:stream7.size-stream7.verified);
  if(v->read(v->context,stream7.first+stream7.verified/V6_PAGE,v->page,V6_PAGE)){v->readonly=1;return V6_IO;}
  stream7.verify_sum=crc_next(stream7.verify_sum,v->page,bytes);stream7.verified+=bytes;
 }
 if(stream7.verified==stream7.size){if(stream7.verify_sum!=stream7.sum){v->readonly=1;return V6_IO;}stream7.verified_done=1;*done=1;}return V6_OK;
}
unsigned v6_stream_finish_expected11(v6_volume*v,uint64_t size,uint32_t expected){
 if(stream7.volume!=v)return V6_INVALID;
 if(stream7.size!=size||~stream7.sum!=expected){v6_stream_abort(v);return V6_INVALID;}
 if(!stream7.sealed||!stream7.verified_done)return V6_LIMIT;
 return v6_stream_finish(v);
}
#endif
