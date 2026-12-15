/* Checked streaming single-folder cabinets; no whole-output allocation. */
#include "cab147.h"
#include <mspack.h>
#include <lzx.h>
#include <miniz_tinfl.h>
static unsigned u16cab147(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static uint32_t u32cab147(const uint8_t *p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint32_t checksum147(const uint8_t *p,unsigned n){uint32_t sum=0;while(n>=4){sum^=u32cab147(p);p+=4;n-=4;}uint32_t tail=0;for(unsigned i=0;i<n;++i)tail|=(uint32_t)p[i]<<(8*(n-1-i));return sum^tail;}
static int equal_cab147(const char *a,const char *b){unsigned i=0;while(a[i]&&a[i]==b[i])++i;return a[i]==b[i];}
void cab147_close(cab147_archive *a){if(a)free8(a);}
static unsigned cab_memory_read147(void *source,uint64_t offset,void *out,unsigned bytes){
 memcpy(out,(const uint8_t *)source+offset,bytes);
 return 1;
}

static unsigned cabinet_read147(const cab147_archive *archive,unsigned offset,void *out,unsigned bytes){
 return offset<=archive->source_bytes&&bytes<=archive->source_bytes-offset&&
        archive->read(archive->source,offset,out,bytes);
}

unsigned cab147_open_read(msi8_read_source read,void *source,unsigned size,cab147_archive **out){
 if(!out)return CAB147_FORMAT;
 *out=0;
 uint8_t header[44];
 if(!read||size<sizeof(header)||size>8u*1024u*1024u||!read(source,0,header,sizeof(header))||
    u32cab147(header)!=0x4643534d||u32cab147(header+8)!=size||header[24]!=3||header[25]!=1||
    u16cab147(header+26)!=1||u16cab147(header+30))return CAB147_FORMAT;
 unsigned count=u16cab147(header+28),file_at=u32cab147(header+16),data_at=u32cab147(header+36);
 unsigned blocks=u16cab147(header+40),compression=u16cab147(header+42),window=(compression>>8)&31;
 unsigned lzx=(compression&15)==3&&!(compression&0xe0f0)&&window>=15&&window<=21;
 if(!count||count>256||file_at<sizeof(header)||file_at>=size||data_at<file_at||data_at>=size||
    !blocks||blocks>1024||(compression!=1&&!lzx))return CAB147_FORMAT;
 cab147_archive *a=alloc8(sizeof(*a)+count*(sizeof(cab147_file)+128u));
 if(!a)return CAB147_MEMORY;
 char *names=(char *)(a->files+count);
 a->read=read;a->source=source;a->source_bytes=size;
 a->count=count;a->blocks=blocks;a->window=lzx?window:0;a->data_at=data_at;a->bytes=0;
 unsigned at=file_at;
 uint8_t *packed_data=0;
 unsigned status=CAB147_FORMAT;
 for(unsigned i=0;i<count;++i){
  uint8_t record[16];
  if(at>data_at||data_at-at<sizeof(record)||!cabinet_read147(a,at,record,sizeof(record)))goto done;
  cab147_file *f=a->files+i;
  f->size=u32cab147(record);f->offset=u32cab147(record+4);
  f->date=(uint16_t)u16cab147(record+10);f->time=(uint16_t)u16cab147(record+12);
  f->attributes=(uint16_t)u16cab147(record+14);
  if(u16cab147(record+8)||f->offset!=a->bytes||f->size>32u*1024u*1024u-a->bytes)goto done;
  a->bytes+=f->size;at+=sizeof(record);
  unsigned available=data_at-at;
  if(available>128)available=128;
  char *name=names+i*128u;
  if(!available||!cabinet_read147(a,at,name,available))goto done;
  unsigned n=0;
  while(n<available&&name[n]){
   unsigned ch=(unsigned char)name[n];
   if(ch<32||ch>=127||ch=='/'||ch==92)goto done;
   ++n;
  }
  if(!n||n==available)goto done;
  f->name=name;at+=n+1;
  for(unsigned j=0;j<i;++j)if(equal_cab147(f->name,a->files[j].name))goto done;
 }
 if(!a->bytes)goto done;
 packed_data=alloc8(UINT16_MAX);
 if(!packed_data){status=CAB147_MEMORY;goto done;}
 at=data_at;
 unsigned plain_total=0;
 for(unsigned i=0;i<blocks;++i){
  uint8_t block[8];
  if(!cabinet_read147(a,at,block,sizeof(block)))goto done;
  unsigned packed=u16cab147(block+4),plain=u16cab147(block+6);
  uint32_t checksum=u32cab147(block);
  if(!packed||!plain||plain>32768||plain>a->bytes-plain_total||
     !cabinet_read147(a,at+sizeof(block),packed_data,packed))goto done;
  if(!lzx&&(packed<3||packed>32768+12||packed_data[0]!='C'||packed_data[1]!='K'))goto done;
  if(checksum&&checksum!=(checksum147(block+4,4)^checksum147(packed_data,packed)))goto done;
  plain_total+=plain;at+=sizeof(block)+packed;
 }
 if(at!=size||plain_total!=a->bytes)goto done;
 status=CAB147_OK;
 *out=a;
done:
 free8(packed_data);
 if(status)free8(a);
 return status;
}

unsigned cab147_open(msi8_blob source,cab147_archive **out){
 return cab147_open_read(source.data?cab_memory_read147:0,source.data,source.size,out);
}
typedef struct {const cab147_archive *archive;unsigned next,at,left,blocks;} cab147_input;
typedef struct {const cab147_archive *archive;cab147_sink sink;void *context;unsigned file,offset,written,failed;} cab147_output;
static int read147(struct mspack_file *opaque,void *buffer,int bytes){
 cab147_input *in=(void *)opaque;if(bytes<0)return -1;unsigned done=0;uint8_t *out=buffer;
 while(done<(unsigned)bytes){
  if(!in->left){if(in->blocks==in->archive->blocks)break;uint8_t block[8];if(!cabinet_read147(in->archive,in->next,block,sizeof(block)))return -1;unsigned packed=u16cab147(block+4);in->at=in->next+8;in->left=packed;in->next=in->at+packed;++in->blocks;}
  unsigned n=(unsigned)bytes-done;if(n>in->left)n=in->left;if(!cabinet_read147(in->archive,in->at,out+done,n))return -1;done+=n;in->at+=n;in->left-=n;
 }return (int)done;
}
static int empty147(cab147_output *out){while(out->file<out->archive->count&&!out->archive->files[out->file].size){if(out->sink(out->context,out->archive->files+out->file,0,0,0)){out->failed=1;return 0;}++out->file;}return 1;}
static int write147(struct mspack_file *opaque,void *buffer,int bytes){
 cab147_output *out=(void *)opaque;if(bytes<0||(unsigned)bytes>out->archive->bytes-out->written)return -1;unsigned done=0;
 while(done<(unsigned)bytes){
  if(!empty147(out)||out->file==out->archive->count)return -1;const cab147_file *f=out->archive->files+out->file;unsigned n=(unsigned)bytes-done;if(n>f->size-out->offset)n=f->size-out->offset;
  if(out->sink(out->context,f,out->offset,(uint8_t *)buffer+done,n)){out->failed=1;return -1;}done+=n;out->offset+=n;out->written+=n;if(out->offset==f->size){++out->file;out->offset=0;}
 }return bytes;
}
static void *allocate147(struct mspack_system *system,size_t bytes){(void)system;return alloc8(bytes);}
static void copy147(void *source,void *target,size_t bytes){memcpy(target,source,bytes);}
static unsigned mszip147(const cab147_archive *archive,cab147_output *output){
 enum { dictionary=32768 };
 uint8_t *buffer=alloc8(3*dictionary+12);
 if(!buffer)return CAB147_MEMORY;
 tinfl_decompressor decoder;
 uint8_t *compressed=buffer+2*dictionary;
 unsigned at=archive->data_at;
 unsigned history=0,status=CAB147_OK;
 for(unsigned i=0;i<archive->blocks;++i){
  uint8_t block[8];
  if(!cabinet_read147(archive,at,block,sizeof(block))){status=CAB147_FORMAT;break;}
  unsigned packed=u16cab147(block+4),plain=u16cab147(block+6);
  if(packed<3||packed>dictionary+12||!cabinet_read147(archive,at+8,compressed,packed)){status=CAB147_FORMAT;break;}
  size_t used=packed-2,produced=plain;
  tinfl_init(&decoder);
  tinfl_status result=tinfl_decompress(&decoder,compressed+2,&used,buffer,buffer+history,
                                     &produced,TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
  if(result!=TINFL_STATUS_DONE||used!=packed-2||produced!=plain){status=CAB147_DECODE;break;}
  if(write147((void *)output,buffer+history,(int)produced)!=(int)produced){
   status=output->failed?CAB147_SINK:CAB147_DECODE;break;
  }
  history+=plain;
  if(history>dictionary){
   unsigned discard=history-dictionary;
   for(unsigned j=0;j<dictionary;++j)buffer[j]=buffer[j+discard];
   history=dictionary;
  }
  at+=8+packed;
 }
 free8(buffer);
 return status;
}
unsigned cab147_walk(const cab147_archive *archive,cab147_sink sink,void *context){
 if(!archive||!sink)return CAB147_FORMAT;cab147_input input={.archive=archive,.next=archive->data_at};cab147_output output={.archive=archive,.sink=sink,.context=context};
 if(archive->window){
  struct mspack_system system={.read=read147,.write=write147,.alloc=allocate147,.free=free8,.copy=copy147};
  struct lzxd_stream *lzx=lzxd_init(&system,(void *)&input,(void *)&output,(int)archive->window,0,4096,archive->bytes,0);
  if(!lzx)return CAB147_MEMORY;
  int status=lzxd_decompress(lzx,archive->bytes);lzxd_free(lzx);
  if(output.failed)return CAB147_SINK;
  if(status)return CAB147_DECODE;
 }else{
  unsigned status=mszip147(archive,&output);
  if(status)return status;
 }
 if(output.written!=archive->bytes)return CAB147_DECODE;
 if(!empty147(&output))return CAB147_SINK;
 return output.file==archive->count?CAB147_OK:CAB147_DECODE;
}
