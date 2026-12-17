/* Exercise the real format, writes and remount on a throwaway memory disk. */
#include <engine/storage/volume6.h>
#include <stdio.h>
#include <string.h>
static unsigned char media[2100][4096];
static v6_volume v;
static unsigned rd(void*c,uint64_t i,void*p,unsigned n){(void)c;if(i>=2100||n!=4096)return 1;memcpy(p,media[i],n);return 0;}
static unsigned wr(void*c,uint64_t i,void*p,unsigned n){(void)c;if(i>=2100||n!=4096)return 1;memcpy(media[i],p,n);return 0;}
static unsigned flush(void*c){(void)c;return 0;}
static unsigned src(void*c,uint64_t off,void*p,unsigned n){(void)off;memcpy(p,c,n);return 0;}
int main(void){
 v.blocks=2100;v.read=rd;v.write=wr;v.flush=flush;
 if(v6_format(&v))return 1;
 char name[32];
 for(unsigned i=0;i<1537;i++){
  snprintf(name,sizeof name,"/sample-%u",i);
  unsigned status=v6_put(&v,name,sizeof i,src,&i);
  if(status){
   printf("files=%u next=%u status=%u generation=%llu\n",i,i+1,status,(unsigned long long)v.generation);
   if(i!=1536||status!=V6_FULL)return 2;
   break;
  }
 }
 if(v6_mount(&v))return 3;
 for(unsigned i=0;i<1536;i++){
  unsigned value=0,count=0;
  snprintf(name,sizeof name,"/sample-%u",i);
  if(v6_read(&v,name,0,&value,sizeof value,&count)||count!=sizeof value||value!=i||v6_verify(&v,name))return 4;
 }
 puts("remount and all 1536 values verified");
 return 0;
}
