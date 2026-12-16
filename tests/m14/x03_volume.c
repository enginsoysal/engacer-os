/* Run the real volume allocator against an in-memory disk with two data pages. */
#include <engine/storage/volume6.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static v6_volume v;
static unsigned char media[V6_DATA_START+2][V6_PAGE];
static const char *reason;
static void record(const char *msg){reason=msg;}
static unsigned rd(void*c,uint64_t b,void*p,unsigned n){
 (void)c;if(b>=v.blocks||n>V6_PAGE)return 1;
 memcpy(p,media[b],n);return 0;
}
static unsigned wr(void*c,uint64_t b,void*p,unsigned n){
 (void)c;if(b>=v.blocks||n>V6_PAGE)return 1;
 memcpy(media[b],p,n);return 0;
}
static unsigned flush(void*c){(void)c;return 0;}
static unsigned data(void*c,uint64_t b,void*p,unsigned n){
 (void)c;(void)b;memset(p,0x55,n);return 0;
}
static void reject(uint64_t bytes,const char *expected){
 uint64_t before=v.generation;
 reason=0;
 unsigned status=v6_put(&v,"/next",bytes,data,0);
 if(status!=V6_FULL||!reason||strcmp(reason,expected)||before!=v.generation)exit(4);
 printf("%s bytes=%llu result=%u generation=%llu\n",reason,(unsigned long long)bytes,status,(unsigned long long)before);
}
int main(void){
 v.blocks=V6_DATA_START+2;v.read=rd;v.write=wr;v.flush=flush;
 v6_set_capacity_report(record);
 if(v6_format(&v)||v6_put(&v,"/first",V6_PAGE+1,data,0))return 1;
 reject(2*V6_PAGE+1,"file_exceeds_volume");
 reject(1,"no_contiguous_extent");
 if(v6_verify(&v,"/first"))return 2;
 /* Occupy all catalog slots with distinct directory entries for the prepare check. */
 for(unsigned i=1;i<V6_ENTRIES;i++){
  v.entries[i].kind=2;
  snprintf(v.entries[i].path,256,"/d%u",i);
 }
 reject(1,"volume_catalog_full");
 return 0;
}
