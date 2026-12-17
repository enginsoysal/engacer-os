/* Fail each metadata write separately, discard RAM, restart from the disk bytes. */
#define main run_capacity
#include "x07_capacity.c"
#undef main
#include "../../kernel/storage/volume6.c"

static unsigned failed, writes;
static unsigned interrupted(void*c,uint64_t i,void*p,unsigned n){
 if(++writes==failed)return 1;
 return wr(c,i,p,n);
}
static unsigned boot(void){
 memset(&v,0,sizeof v);
 v.blocks=2100;v.read=rd;v.write=interrupted;v.flush=flush;
 unsigned s=v6_mount(&v);
 return s==V6_INVALID?v6_import_staged(&v):s;
}
static void stage(void){
 memset(media,0,224*4096);
 for(unsigned i=0;i<4096;i++)media[224][i]=(unsigned char)(i*11+23);
 unsigned char*h=media[0];
 memcpy(h,"ENGIMP01",8);
 w32(h+8,1);w32(h+12,280);w64(h+16,2100);w64(h+24,123);w32(h+32,1024);
 v6_entry file={"/original",160,4096,crc(media[224],4096),1};
 memcpy(media[1],&file,sizeof file);
 w32(h+36,crc(media[1],70*4096));
 w32(h+4092,crc(h,4092));
 writes=0;
}
int main(void){
 for(unsigned i=1;i<=212;i++){
  stage();failed=i;
  if(boot()!=V6_IO||writes!=i)return 1;
  failed=0;
  if(boot()!=V6_OK||v6_verify(&v,"/original"))return 2;
  unsigned char data[4096];unsigned got=0;
  if(v6_read(&v,"/original",0,data,4096,&got)||got!=4096)return 3;
  for(unsigned k=0;k<4096;k++)if(data[k]!=(unsigned char)(k*11+23))return 4;
  if(v.generation!=(i<=106?125:124))return 5;
 }
 puts("212/212 interrupted writes recovered the original bytes after restart");
 for(unsigned i=0;i<3;i++){
  stage();
  media[i==0?0:i==1?1:224][72]^=1;
  if(boot()!=V6_INVALID||writes)return 6;
 }
 puts("Invalid header, table and payload refused without writes");
 return 0;
}
