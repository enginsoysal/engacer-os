/* Parse the unmodified extracted binary strictly as data. */
#include <stdio.h>
#include <engine/winpe32_1410.h>
static unsigned reads, last, count;
static unsigned reader(void *context,unsigned offset,void *out,unsigned n){
 FILE *f=context;
 ++reads;last=offset;count=n;
 return fseek(f,offset,SEEK_SET)!=0||fread(out,1,n,f)!=n;
}
int main(int argc,char **argv){
 if(argc!=2)return 2;
 FILE *f=fopen(argv[1],"rb");
 if(!f||fseek(f,0,SEEK_END))return 3;
 long length=ftell(f);
 if(length<=0)return 4;
 win_pe32_image1410 im={0};
 unsigned accepted=win_pe32_parse1410(reader,f,(uint32_t)length,&im);
 fclose(f);
 printf("{\"accepted\":%u,\"length\":%ld,\"reads\":%u,\"lastRead\":%u,\"lastSize\":%u,\"imageBytes\":%u,\"sections\":%u,\"firstFlags\":%u}\n",
 accepted,length,reads,last,count,im.bytes,im.sections,im.section[0].flags);
 return 0;
}
