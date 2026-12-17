/* Test the actual storage implementation, using a memory-backed block device. */
#define main run_capacity
#include "x07_capacity.c"
#undef main
#include "../../kernel/storage/volume6.c"
static uint64_t cut;
static int hit;
static unsigned interrupted(void*c,uint64_t i,void*p,unsigned n){
 if(i==cut){hit++;return 1;}
 return wr(c,i,p,n);
}
int main(void){
 v.blocks=2100;v.read=rd;v.write=wr;v.flush=flush;
 unsigned x=42,y=98;
 if(v6_format(&v)||v6_put(&v,"/one",4,src,&x)||v6_put(&v,"/two",4,src,&y))return 1;
 v.write=interrupted;
 for(unsigned page=0;page<BANK_PAGES;page++){
  hit=0;cut=(v.active^1)*BANK_PAGES+page;
  uint64_t old=v.generation;
  if(v6_put(&v,"/one",4,src,&y)!=V6_IO||hit!=1)return 2;
  if(v6_mount(&v)||v.generation!=old)return 3;
  unsigned got=0,n=0;
  if(v6_read(&v,"/one",0,&got,4,&n)||n!=4||got!=x||v6_verify(&v,"/two"))return 4;
 }
 printf("remounted original after each of %u interrupted metadata writes\n",(unsigned)BANK_PAGES);
 v.write=wr;
 if(v6_put(&v,"/one",4,src,&y)||v6_mount(&v)||validate(&v,v.entries))return 5;
 unsigned a=find(v.entries,"/one"),b=find(v.entries,"/two");
 if(a>=V6_ENTRIES||b>=V6_ENTRIES)return 6;
 v6_entry saved=v.entries[a];
 v.entries[a].first=v.entries[b].first;
 if(validate(&v,v.entries)!=V6_INVALID)return 7;
 v.entries[a]=saved;
 memcpy(v.entries[a].path,"/two",sizeof "/two");
 if(validate(&v,v.entries)!=V6_INVALID)return 8;
 memcpy(v.entries[a].path,"/absent/one",sizeof "/absent/one");
 if(validate(&v,v.entries)!=V6_INVALID)return 9;
 memcpy(v.entries[a].path,"/two/one",sizeof "/two/one");
 if(validate(&v,v.entries)!=V6_INVALID)return 10;
 v.entries[a]=saved;
 if(validate(&v,v.entries))return 11;
 puts("rejected overlap, duplicate name, absent parent and file as parent");
 return 0;
}
