/* Production V6, simulated block transport. No access to host devices. */
#include <engine/storage/volume6.h>
#include <stdio.h>
#include <string.h>
#define N (V6_DATA_START+24)
static unsigned char disk[N][V6_PAGE];
static v6_volume volume;
static unsigned stop, writes, reads, unreadable=N;
static unsigned fetch(void *c,uint64_t i,void *b,unsigned n){
 (void)c;if(i>=N||n!=V6_PAGE)return 1;
 if(i==unreadable)return 1;
 ++reads;memcpy(b,disk[i],n);return 0;
}
static unsigned store(void *c,uint64_t i,void *b,unsigned n){
 (void)c;if(i>=N||n!=V6_PAGE||++writes==stop)return 1;
 memcpy(disk[i],b,n);return 0;
}
static unsigned sync_disk(void *c){(void)c;return 0;}
static unsigned source(void *c,uint64_t i,void *b,unsigned n){
 memcpy(b,(char*)c+i,n);return 0;
}
static void reset(void){
 memset(&volume,0,sizeof volume);volume.blocks=N;
 volume.read=fetch;volume.write=store;volume.flush=sync_disk;
}
#define CHECK(x) do{if(!(x)){printf("failed line %d %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 v6_volume *v=&volume;
 unsigned mask=0,n=0;char buf[8]={0};
 reset();CHECK(!v6_format(v));CHECK(!v6_mkdir(v,"/a"));
 CHECK(!v6_put(v,"/a/x",4,source,"test"));
 CHECK(!v6_put(v,"/y",4,source,"next"));
 reset();CHECK(!v6_mount(v));
 CHECK(!v6_get_denied36(v,"/a/x",&mask)&&mask==0);
 CHECK(v6_set_denied36(v,"/a",1)==V6_INVALID);
 CHECK(v6_set_denied36(v,"/y",4)==V6_INVALID);
 CHECK(v6_set_denied36(v,"/absent",1)==V6_NOTFOUND);
 CHECK(!v6_set_denied36(v,"/a/x",2));
 unreadable=841*v->active;
 reset();CHECK(v6_mount(v)==V6_IO&&!v->mounted);
 unreadable=N;reset();CHECK(!v6_mount(v));
 unsigned before=writes;
 CHECK(v6_put(v,"/a/x",4,source,"bad!")==V6_ACCESS);
 CHECK(v6_remove_tree11(v,"/a")==V6_ACCESS);
 CHECK(v6_rename(v,"/y","/a/x",1)==V6_ACCESS);
 CHECK(v6_remove(v,"/a/x")==V6_ACCESS);
 CHECK(writes==before);
 CHECK(!v6_read(v,"/a/x",0,buf,4,&n)&&n==4&&!memcmp(buf,"test",4));
 CHECK(!v6_put(v,"/y",4,source,"okay"));
 reset();CHECK(!v6_mount(v));
 CHECK(!v6_get_denied36(v,"/a/x",&mask)&&mask==2);
 for(unsigned i=1;i<=841;i+=420){
  stop=writes+i;
  CHECK(v6_set_denied36(v,"/a/x",0)==V6_IO);
  reset();CHECK(!v6_mount(v));CHECK(!v6_get_denied36(v,"/a/x",&mask)&&mask==2);
  CHECK(v6_put(v,"/a/x",4,source,"bad!")==V6_ACCESS);
 }
 stop=0;CHECK(!v6_set_denied36(v,"/a/x",1));
 CHECK(!v6_rename(v,"/a/x","/z",0));
 reset();CHECK(!v6_mount(v));
 before=reads;
 CHECK(v6_read(v,"/z",0,buf,4,&n)==V6_ACCESS&&n==0&&reads==before);
 CHECK(v6_verify(v,"/z")==V6_ACCESS&&reads==before);
 CHECK(!v6_put(v,"/z",4,source,"done"));
 CHECK(v6_read(v,"/z",0,buf,4,&n)==V6_ACCESS);
 CHECK(!v6_set_denied36(v,"/z",0));
 CHECK(!v6_read(v,"/z",0,buf,4,&n)&&n==4&&!memcmp(buf,"done",4));
 CHECK(!v6_set_denied36(v,"/z",1));
 CHECK(!v6_remove(v,"/z"));CHECK(!v6_put(v,"/z",4,source,"new!"));
 reset();CHECK(!v6_mount(v));
 CHECK(!v6_get_denied36(v,"/z",&mask)&&mask==0);
 CHECK(!v6_read(v,"/z",0,buf,4,&n)&&n==4&&!memcmp(buf,"new!",4));
 puts("V6 file restrictions, three interrupted commits, rename, delete, re-use and restoration passed");
 return 0;
}
