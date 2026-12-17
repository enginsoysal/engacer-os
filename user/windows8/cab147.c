/* Checked streaming multi-folder cabinets; no whole-output allocation. */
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

static int after147(const cab147_file *a,const cab147_file *b){
 if(a->folder!=b->folder)return a->folder>b->folder;
 if(a->offset!=b->offset)return a->offset>b->offset;
 return a->size>b->size;
}
static void sift147(cab147_file *f,unsigned i,unsigned n){
 while(i*2+1<n){
  unsigned j=i*2+1;
  if(j+1<n&&after147(f+j+1,f+j))++j;
  if(!after147(f+j,f+i))break;
  cab147_file temp=f[i];f[i]=f[j];f[j]=temp;i=j;
 }
}
unsigned cab147_open_read(msi8_read_source read,void *source,unsigned size,cab147_archive **out){
 if(!out)return CAB147_FORMAT;
 *out=0;
 uint8_t header[36];
 if(!read||size<sizeof(header)||!read(source,0,header,sizeof(header))||
    u32cab147(header)!=0x4643534d||u32cab147(header+8)!=size||header[24]!=3||header[25]!=1||
    u16cab147(header+30))return CAB147_FORMAT;
 unsigned folders=u16cab147(header+26),count=u16cab147(header+28),file_at=u32cab147(header+16);
 if(!folders||folders>count||file_at<36+8*folders||file_at>=size||count>(size-file_at)/18)return CAB147_FORMAT;
 cab147_archive *a=alloc8(sizeof(*a)+count*(sizeof(cab147_file)+128u)+folders*sizeof(cab147_folder));
 if(!a)return CAB147_MEMORY;
 char *names=(char *)(a->files+count);
 a->group=(void *)(names+128u*count);
 a->read=read;a->source=source;a->source_bytes=size;
 a->count=count;a->folders=folders;a->bytes=a->replay=0;
 unsigned at=file_at,status=CAB147_FORMAT,slots=2;
 while(slots<2*count)slots*=2;
 unsigned *keys=alloc8(slots*sizeof(unsigned));
 uint8_t *packed_data=0;
 if(!keys){free8(a);return CAB147_MEMORY;}
 memset(keys,0,slots*sizeof(unsigned));
 for(unsigned i=0;i<folders;++i){
  uint8_t record[8];
  if(!cabinet_read147(a,36+8*i,record,8))goto done;
  cab147_folder *g=a->group+i;
  g->data_at=u32cab147(record);g->blocks=u16cab147(record+4);g->bytes=0;
  unsigned compression=u16cab147(record+6),window=(compression>>8)&31;
  if(!g->blocks||g->data_at<file_at||g->data_at>=size)goto done;
  if(compression==1)g->window=0;
  else if((compression&15)==3&&!(compression&0xe0f0)&&window>=15&&window<=21)g->window=window;
  else goto done;
 }
 unsigned data_at=a->group[0].data_at;
 for(unsigned i=0;i<count;++i){
  uint8_t record[16];
  if(at>data_at||data_at-at<sizeof(record)||!cabinet_read147(a,at,record,sizeof(record)))goto done;
  cab147_file *f=a->files+i;
  f->size=u32cab147(record);f->offset=u32cab147(record+4);
  f->date=(uint16_t)u16cab147(record+10);f->time=(uint16_t)u16cab147(record+12);
  f->attributes=(uint16_t)u16cab147(record+14);
  f->folder=(uint16_t)u16cab147(record+8);
  if(f->folder>=folders||f->size>UINT32_MAX-a->bytes)goto done;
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
  unsigned hash=2166136261u;
  for(unsigned j=0;j<n;++j)hash=(hash^(unsigned char)name[j])*16777619u;
  unsigned slot=hash&(slots-1);
  while(keys[slot]){
   if(equal_cab147(name,a->files[keys[slot]-1].name))goto done;
   slot=(slot+1)&(slots-1);
  }
  keys[slot]=i+1;
 }
 if(!a->bytes)goto done;
 /* CFFILE order need not match physical order. Exact shared extents can
  * be replayed, but gaps and partial overlaps cannot. */
 if(folders>1){
  for(unsigned i=count/2;i;--i)sift147(a->files,i-1,count);
  for(unsigned i=count-1;i;--i){
   cab147_file tmp=a->files[0];a->files[0]=a->files[i];a->files[i]=tmp;
   sift147(a->files,0,i);
  }
 }
 for(unsigned i=0;i<count;++i){
  cab147_file *f=a->files+i;
  cab147_folder *g=a->group+f->folder;
  if(f->offset==g->bytes)g->bytes+=f->size;
  else if(i&&folders>1&&f->folder==f[-1].folder&&f->offset==f[-1].offset&&f->size==f[-1].size){
   if(f->size>a->replay)a->replay=f->size;
  }else goto done;
 }
 packed_data=alloc8(UINT16_MAX);
 if(!packed_data){status=CAB147_MEMORY;goto done;}
 at=data_at;
 for(unsigned j=0;j<folders;++j){
 cab147_folder *g=a->group+j;
 if(at!=g->data_at)goto done;
 unsigned plain_total=0,blocks=g->blocks,lzx=g->window;
 for(unsigned i=0;i<blocks;++i){
  uint8_t block[8];
  if(!cabinet_read147(a,at,block,sizeof(block)))goto done;
  unsigned packed=u16cab147(block+4),plain=u16cab147(block+6);
  uint32_t checksum=u32cab147(block);
  if(!packed||!plain||plain>32768||plain>g->bytes-plain_total||
     !cabinet_read147(a,at+sizeof(block),packed_data,packed))goto done;
  if(!lzx&&(packed<3||packed>32768+12||packed_data[0]!='C'||packed_data[1]!='K'))goto done;
  if(checksum&&checksum!=(checksum147(block+4,4)^checksum147(packed_data,packed)))goto done;
  plain_total+=plain;at+=sizeof(block)+packed;
 }
 if(plain_total!=g->bytes)goto done;
 }
 if(at!=size)goto done;
 status=CAB147_OK;
 *out=a;
done:
 free8(keys);free8(packed_data);
 if(status)free8(a);
 return status;
}

unsigned cab147_open(msi8_blob source,cab147_archive **out){
 /* In-memory patch consumers still have fixed transaction arrays. */
 if(source.data&&source.size>=30&&u16cab147(source.data+28)>256){
  if(out)*out=0;
  return CAB147_FORMAT;
 }
 return cab147_open_read(source.data?cab_memory_read147:0,source.data,source.size,out);
}
typedef struct {const cab147_archive *archive;unsigned next,at,left,blocks,limit;} cab147_input;
typedef struct {const cab147_archive *archive;cab147_sink sink;void *context;unsigned file,offset,written,failed;uint8_t *replay;} cab147_output;
static int read147(struct mspack_file *opaque,void *buffer,int bytes){
 cab147_input *in=(void *)opaque;if(bytes<0)return -1;unsigned done=0;uint8_t *out=buffer;
 while(done<(unsigned)bytes){
  if(!in->left){if(in->blocks==in->limit)break;uint8_t block[8];if(!cabinet_read147(in->archive,in->next,block,sizeof(block)))return -1;unsigned packed=u16cab147(block+4);in->at=in->next+8;in->left=packed;in->next=in->at+packed;++in->blocks;}
  unsigned n=(unsigned)bytes-done;if(n>in->left)n=in->left;if(!cabinet_read147(in->archive,in->at,out+done,n))return -1;done+=n;in->at+=n;in->left-=n;
 }return (int)done;
}
static int empty147(cab147_output *out){while(out->file<out->archive->count&&!out->archive->files[out->file].size){if(out->sink(out->context,out->archive->files+out->file,0,0,0)){out->failed=1;return 0;}++out->file;}return 1;}
static int write147(struct mspack_file *opaque,void *buffer,int bytes){
 cab147_output *out=(void *)opaque;if(bytes<0||(unsigned)bytes>out->archive->bytes-out->written)return -1;unsigned done=0;
 while(done<(unsigned)bytes){
  if(!empty147(out)||out->file==out->archive->count)return -1;const cab147_file *f=out->archive->files+out->file;unsigned n=(unsigned)bytes-done;if(n>f->size-out->offset)n=f->size-out->offset;
  unsigned end=out->file+1;
  while(end<out->archive->count){
   const cab147_file *dup=out->archive->files+end;
   if(dup->folder!=f->folder||dup->offset!=f->offset||dup->size!=f->size)break;
   ++end;
  }
  if(end>out->file+1)memcpy(out->replay+out->offset,(uint8_t *)buffer+done,n);
  if(out->sink(out->context,f,out->offset,(uint8_t *)buffer+done,n)){out->failed=1;return -1;}
  done+=n;out->offset+=n;out->written+=n;
  if(out->offset==f->size){
   ++out->file;out->offset=0;
   while(out->file<end){
    for(unsigned at=0;at<f->size;){
     unsigned part=f->size-at;if(part>32768)part=32768;
     if(out->sink(out->context,out->archive->files+out->file,at,out->replay+at,part)){out->failed=1;return -1;}
     out->written+=part;at+=part;
    }
    ++out->file;
   }
  }
 }return bytes;
}
static void *allocate147(struct mspack_system *system,size_t bytes){(void)system;return alloc8(bytes);}
static void copy147(void *source,void *target,size_t bytes){memcpy(target,source,bytes);}
static unsigned mszip147(const cab147_archive *archive,const cab147_folder *group,cab147_output *output){
 enum { dictionary=32768 };
 uint8_t *buffer=alloc8(3*dictionary+12);
 if(!buffer)return CAB147_MEMORY;
 tinfl_decompressor decoder;
 uint8_t *compressed=buffer+2*dictionary;
 unsigned at=group->data_at;
 unsigned history=0,status=CAB147_OK;
 for(unsigned i=0;i<group->blocks;++i){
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
 if(!archive||!sink)return CAB147_FORMAT;
 cab147_output output={.archive=archive,.sink=sink,.context=context};
 if(archive->replay&&!(output.replay=alloc8(archive->replay)))return CAB147_MEMORY;
 unsigned status=CAB147_OK;
 for(unsigned i=0;i<archive->folders&&!status;++i){
  const cab147_folder *group=archive->group+i;
  cab147_input input={.archive=archive,.next=group->data_at,.limit=group->blocks};
  if(group->window){
   struct mspack_system system={.read=read147,.write=write147,.alloc=allocate147,.free=free8,.copy=copy147};
   struct lzxd_stream *lzx=lzxd_init(&system,(void *)&input,(void *)&output,(int)group->window,0,4096,group->bytes,0);
   if(!lzx){status=CAB147_MEMORY;break;}
   int result=lzxd_decompress(lzx,group->bytes);lzxd_free(lzx);
   if(output.failed)status=CAB147_SINK;
   else if(result)status=CAB147_DECODE;
  }else status=mszip147(archive,group,&output);
 }
 free8(output.replay);
 if(status)return status;
 if(output.written!=archive->bytes)return CAB147_DECODE;
 if(!empty147(&output))return CAB147_SINK;
 return output.file==archive->count?CAB147_OK:CAB147_DECODE;
}
