/* Interrupt atomic publication of migrated registry and maintenance files. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <engine/storage/volume6.h>

#define CHECK(condition) do { \
 if (!(condition)) { \
  fprintf(stderr, "line %d: %s\n", __LINE__, #condition); \
  exit(EXIT_FAILURE); \
 } \
} while (0)

enum {PAGE=4096,BLOCKS=4096};
#define DATA "/Data"
#define BUNDLE DATA "/Bundle"
#define STAGED BUNDLE "/Migration"
#define VISIBLE BUNDLE "/Registry"
#define OLD DATA "/Old"

typedef struct {
 unsigned char *bytes;
 unsigned calls,fail,torn;
} disk1410;

static unsigned read1410(void *context,uint64_t block,void *out,unsigned bytes){
 disk1410 *disk=context;
 if(block>=BLOCKS||bytes!=PAGE)return 1;
 memcpy(out,disk->bytes+block*PAGE,bytes);
 return 0;
}
static unsigned write1410(void *context,uint64_t block,void *data,unsigned bytes){
 disk1410 *disk=context;
 if(block>=BLOCKS||bytes!=PAGE)return 1;
 if(++disk->calls==disk->fail){
  if(disk->torn)memcpy(disk->bytes+block*PAGE,data,bytes/2);
  return 1;
 }
 memcpy(disk->bytes+block*PAGE,data,bytes);
 return 0;
}
static unsigned flush1410(void *context){
 disk1410 *disk=context;
 return ++disk->calls==disk->fail;
}
static unsigned source1410(void *context,uint64_t start,void *out,unsigned bytes){
 memcpy(out,(const char*)context+start,bytes);
 return 0;
}
static void attach1410(v6_volume *volume,disk1410 *disk){
 memset(volume,0,sizeof(*volume));
 volume->context=disk;volume->read=read1410;volume->write=write1410;
 volume->flush=flush1410;volume->blocks=BLOCKS;
}
static void put1410(v6_volume *volume,const char *path,const char *value){
 CHECK(v6_put(volume,path,strlen(value),source1410,(void*)value)==V6_OK);
}
static void check1410(v6_volume *volume,const char *path,const char *value){
 char bytes[32];unsigned read;
 CHECK(v6_verify(volume,path)==V6_OK);
 CHECK(v6_read(volume,path,0,bytes,sizeof(bytes),&read)==V6_OK);
 CHECK(read==strlen(value)&&!memcmp(bytes,value,read));
}
static unsigned publish1410(v6_volume *volume,unsigned maintenance){
 return maintenance?v6_overlay_tree1410(volume,STAGED,BUNDLE):
                    v6_move_tree11(volume,STAGED,VISIBLE,0);
}
static void publication1410(v6_volume *volume,unsigned maintenance){
 CHECK(v6_verify(volume,STAGED "/value")==V6_NOTFOUND);
 check1410(volume,maintenance?BUNDLE "/value":VISIBLE "/value","owned");
 check1410(volume,maintenance?BUNDLE "/receipt":VISIBLE "/receipt","verified");
 check1410(volume,OLD "/value","legacy");
}

static void exercise1410(unsigned maintenance){
 const size_t size=(size_t)BLOCKS*PAGE;
 disk1410 disk={.bytes=calloc(BLOCKS,PAGE)};
 unsigned char *initial=malloc(size);
 v6_volume *volume=malloc(sizeof(*volume));
 CHECK(disk.bytes&&volume&&initial);
 attach1410(volume,&disk);
 CHECK(v6_format(volume)==V6_OK);
 CHECK(v6_mkdir(volume,DATA)==V6_OK);
 CHECK(v6_mkdir(volume,BUNDLE)==V6_OK);
 CHECK(v6_mkdir(volume,STAGED)==V6_OK);
 CHECK(v6_mkdir(volume,OLD)==V6_OK);
 if(maintenance)put1410(volume,BUNDLE "/value","old-version");
 put1410(volume,STAGED "/value","owned");
 put1410(volume,STAGED "/receipt","verified");
 put1410(volume,OLD "/value","legacy");
 memcpy(initial,disk.bytes,size);
 disk.calls=0;
 CHECK(publish1410(volume,maintenance)==V6_OK);
 unsigned boundaries=disk.calls;
 CHECK(boundaries>2);
 publication1410(volume,maintenance);

 for(unsigned torn=0;torn<=1;++torn)for(unsigned operation=1;operation<=boundaries;++operation){
  memcpy(disk.bytes,initial,size);
  attach1410(volume,&disk);
  CHECK(v6_mount(volume)==V6_OK);
  disk.calls=0;disk.fail=operation;disk.torn=torn;
  CHECK(publish1410(volume,maintenance)!=V6_OK);
  CHECK(disk.calls==operation);

  disk.fail=0;
  attach1410(volume,&disk);
  CHECK(v6_mount(volume)==V6_OK);
  check1410(volume,OLD "/value","legacy");
  if(v6_verify(volume,maintenance?BUNDLE "/receipt":VISIBLE "/receipt")==V6_NOTFOUND){
   if(maintenance)check1410(volume,BUNDLE "/value","old-version");
   else CHECK(v6_verify(volume,VISIBLE "/value")==V6_NOTFOUND);
   check1410(volume,STAGED "/value","owned");
   check1410(volume,STAGED "/receipt","verified");
   CHECK(publish1410(volume,maintenance)==V6_OK);
  }
  publication1410(volume,maintenance);
 }
 printf("%s publication: %u interruption cases\n",maintenance?"Maintenance":"Migration",2*boundaries);
 free(volume);free(initial);free(disk.bytes);
}

int main(void){
 exercise1410(0);
 exercise1410(1);
 return 0;
}
