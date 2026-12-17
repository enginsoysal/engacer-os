/* Bounded CFB v3/v4 and MSI relational database reader; no host installer calls. */
#include "msi_db.h"
#include <engine/sha256.h>
#include <engine/winproduct147.h>
#define END8 0xfffffffeu
#define FREE8 0xffffffffu
#define FAT8 0xfffffffdu
#define DIFAT8 0xfffffffcu

typedef struct {
 msi8_read_source read;
 void *source;
 unsigned input_bytes;
 uint8_t sector_buffer[4096];
 unsigned sectors,sector_size,*fat,mini_fat[16384],mini_count;
 uint8_t *directory,*mini_stream,*root_entries;
 unsigned directory_size,mini_size;
} compound_storage1412;
static compound_storage1412 base_storage1412;
static compound_storage1412 *current_storage1412=&base_storage1412;
#define sectors8 (current_storage1412->sectors)
#define sector_size8 (current_storage1412->sector_size)
#define fat8 (current_storage1412->fat)
#define mini_fat8 (current_storage1412->mini_fat)
#define mini_count8 (current_storage1412->mini_count)
#define directory8 (current_storage1412->directory)
#define directory_size8 (current_storage1412->directory_size)
#define mini_stream8 (current_storage1412->mini_stream)
#define mini_size8 (current_storage1412->mini_size)
#define root_entries8 (current_storage1412->root_entries)
static char **strings8;
static char *string_data8;
static unsigned base_strings8,string_capacity8;
static unsigned string_count8;
static uint16_t u16db8(const void*p){const uint8_t*b=p;return b[0]|(uint16_t)b[1]<<8;}
static uint32_t u32db8(const void*p){const uint8_t*b=p;return b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;}
static void require8(int condition,const char*message){if(!condition)fail8(message);}
static unsigned memory_read8(void *source,uint64_t offset,void *out,unsigned bytes){
 memcpy(out,(const uint8_t *)source+offset,bytes);
 return 1;
}
static void source_read8(uint64_t offset,void *out,unsigned bytes){
 require8(msi8_read_package(offset,out,bytes),"MSI package bytes could not be read.");
}
unsigned msi8_read_package(uint64_t offset,void *output,unsigned bytes){
 compound_storage1412 *storage=current_storage1412;
 return storage->read&&offset<=storage->input_bytes&&bytes<=storage->input_bytes-offset&&
        storage->read(storage->source,offset,output,bytes);
}
static const uint8_t *sector8(unsigned sector){
 require8(sector<sectors8,"MSI sector is outside the package.");
 uint8_t *out=current_storage1412->sector_buffer;
 source_read8((uint64_t)(sector+1)*sector_size8,out,sector_size8);
 return out;
}
static msi8_blob chain8(unsigned start,unsigned bytes,unsigned mini){
 require8(bytes<=WIN_MSI_SOURCE_MAX1412,"MSI stream exceeds the supported size.");
 msi8_blob result={alloc8(bytes?bytes:1),bytes};require8(result.data!=0,"Not enough memory for the MSI stream.");
 unsigned size=mini?64:sector_size8,at=start,done=0,hops=0;
 while(done<bytes){require8(++hops<=(mini?mini_count8:sectors8),"MSI sector chain has a cycle.");const uint8_t*source;
  if(mini){require8(at<mini_count8&&(uint64_t)at*64+64<=mini_size8,"MSI mini stream chain is invalid.");source=mini_stream8+at*64;}
  else source=sector8(at);
  unsigned count=bytes-done;if(count>size)count=size;memcpy(result.data+done,source,count);done+=count;
  require8(at<(mini?mini_count8:sectors8),"MSI allocation index is invalid.");at=mini?mini_fat8[at]:fat8[at];
 }
 require8(!bytes||at==END8,"MSI stream chain has unexpected trailing sectors.");return result;
}
static const char alphabet8[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz._";
static void stream_name8(const uint8_t*entry,char*out,unsigned cap,unsigned*table){
 unsigned bytes=u16db8(entry+64),used=0;require8(bytes>=2&&bytes<=64&&!(bytes&1),"MSI stream name is invalid.");*table=0;
 for(unsigned i=0;i+2<bytes;i+=2){unsigned c=u16db8(entry+i);if(!i&&c==0x4840){*table=1;continue;}
  if(c>=0x3800&&c<0x4800){c-=0x3800;require8(used+2<cap,"MSI stream name is too long.");out[used++]=alphabet8[c&63];out[used++]=alphabet8[c>>6];}
  else {if(c>=0x4800&&c<0x4840)c=(uint8_t)alphabet8[c-0x4800];require8((c>=32||(!i&&c==5))&&c<127&&used+1<cap,"MSI stream name encoding is unsupported.");out[used++]=(char)c;}
 }out[used]=0;
}
/* The root's child tree contains siblings in this storage only. A storage's
 * own child tree belongs to a separate namespace (for example a transform). */
static unsigned indexed_entry8(const uint8_t *index,unsigned id){
 return index[id/8]&(1u<<(id%8));
}
static uint8_t *storage_index8(const uint8_t *storage){
 unsigned bytes=(directory_size8/128+7)/8;
 uint8_t *index=alloc8(bytes);
 require8(index!=0,"Not enough memory for the MSI storage directory index.");
 memset(index,0,bytes);
 /* Sibling chains may be linear. Mark on enqueue to reject cycles and
    shared children without consuming the call stack. */
 unsigned count=directory_size8/128,used=0;
 uint32_t *pending=alloc8((size_t)count*sizeof(*pending));
 require8(pending!=0,"Not enough memory to walk the MSI directory.");
 const uint8_t *links=storage+76;
 unsigned children=1;
 for(;;){
  for(unsigned i=0;i<children;++i){
   unsigned id=u32db8(links+i*4);
   if(id==FREE8)continue;
   require8(id&&id<count&&!indexed_entry8(index,id),"MSI storage directory tree is invalid.");
   index[id/8]|=(uint8_t)(1u<<(id%8));
   pending[used++]=id;
  }
  if(!used)break;
  const uint8_t *entry=directory8+128*pending[--used];
  require8(entry[66]==1||entry[66]==2,"MSI storage directory entry is invalid.");
  links=entry+68;children=2;
 }
 free8(pending);
 return index;
}
static const uint8_t *storage_entry8(const uint8_t *index,const char *name,unsigned type,unsigned table){
 const uint8_t *match=0;
 for(unsigned at=0;at+128<=directory_size8;at+=128){
  const uint8_t *entry=directory8+at;
  if(entry[66]!=type||!indexed_entry8(index,at/128))continue;
  char actual[128];unsigned kind;
  stream_name8(entry,actual,sizeof(actual),&kind);
  if(kind!=table||!equal8(name,actual))continue;
  require8(!match,"MSI storage contains duplicate entry names.");
  match=entry;
 }
 return match;
}
static msi8_blob storage_stream8(const uint8_t *index,const char *name,unsigned table){
 const uint8_t *entry=storage_entry8(index,name,2,table);
 if(!entry)return (msi8_blob){0,0};
 require8(!u32db8(entry+124),"MSI stream is larger than supported.");
 unsigned bytes=u32db8(entry+120);
 return chain8(u32db8(entry+116),bytes,bytes<4096);
}
msi8_blob msi8_stream(const char *name,unsigned table){
 return storage_stream8(root_entries8,name,table);
}
unsigned msi8_open_stream(const char *name,msi8_stream_reader *reader){
 memset(reader,0,sizeof(*reader));
 const uint8_t *entry=storage_entry8(root_entries8,name,2,0);
 if(!entry||u32db8(entry+124))return 0;
 unsigned bytes=u32db8(entry+120);
 if(!bytes||bytes>current_storage1412->input_bytes)return 0;
 unsigned mini=bytes<4096,unit=mini?64:sector_size8,limit=mini?mini_count8:sectors8;
 unsigned count=(bytes-1)/unit+1,sector=u32db8(entry+116);
 if(count>limit)return 0;
 unsigned *index=alloc8((size_t)count*sizeof(*index));
 if(!index)return 0;
 for(unsigned i=0;i<count;++i){
  if(sector>=limit||(mini&&(uint64_t)sector*64+64>mini_size8)){
   free8(index);return 0;
  }
  index[i]=sector;
  sector=mini?mini_fat8[sector]:fat8[sector];
 }
 if(sector!=END8){free8(index);return 0;}
 *reader=(msi8_stream_reader){index,count,unit,bytes,mini};
 return 1;
}

unsigned msi8_read_stream(void *context,uint64_t offset,void *output,unsigned bytes){
 const msi8_stream_reader *reader=context;
 if(offset>reader->bytes||bytes>reader->bytes-offset)return 0;
 uint8_t *out=output;
 while(bytes){
  unsigned entry=(unsigned)offset/reader->sector_bytes;
  unsigned within=(unsigned)offset%reader->sector_bytes;
  unsigned count=reader->sector_bytes-within;
  if(count>bytes)count=bytes;
  unsigned sector=reader->sectors[entry];
  if(reader->mini)memcpy(out,mini_stream8+sector*64+within,count);
  else if(!msi8_read_package((uint64_t)(sector+1)*reader->sector_bytes+within,out,count))return 0;
  offset+=count;out+=count;bytes-=count;
 }
 return 1;
}

void msi8_close_stream(msi8_stream_reader *reader){
 free8(reader->sectors);
 memset(reader,0,sizeof(*reader));
}
#ifdef ENGINE_MSI_PATCH1412
msi8_blob msi8_substorage_stream1412(const char *storage,const char *name,unsigned table){
 const uint8_t *entry=storage_entry8(root_entries8,storage,1,0);
 if(!entry)return (msi8_blob){0,0};
 uint8_t *index=storage_index8(entry);
 msi8_blob contents=storage_stream8(index,name,table);
 free8(index);
 return contents;
}

#endif
static unsigned template_character1412(const uint8_t *text,unsigned width,unsigned index){
 return width==2?u16db8(text+index*2):text[index];
}
/* SummaryInformation string properties share the section code page. */
typedef struct {const uint8_t *text;unsigned width,length;} summary_string1412;
static unsigned summary_value1412(const uint8_t *data,unsigned bytes,unsigned property,
                                        unsigned expected_type, const uint8_t **out,
                                        unsigned *available,unsigned *page){
 static const uint8_t format[]={0xe0,0x85,0x9f,0xf2,0xf9,0x4f,0x68,0x10,0xab,0x91,0x08,0x00,0x2b,0x27,0xb3,0xd9};
 if(!data||bytes<48||u16db8(data)!=0xfffe||u16db8(data+2)>1||
    u32db8(data+24)!=1||memcmp(data+28,format,sizeof(format)))return 13;
 unsigned start=u32db8(data+44);
 if(start<48||(start&3)||start>bytes-8)return 13;
 const uint8_t *set=data+start;
 unsigned size=u32db8(set),count=u32db8(set+4);
 if(size<8||size>bytes-start||count>(size-8)/8||count>128)return 13;
 unsigned value=0,codepage=0;
 for(unsigned i=0;i<count;++i){
  unsigned id=u32db8(set+8+8*i),offset=u32db8(set+12+8*i);
  if(offset<8+8*count||(offset&3)||offset>size-4)return 13;
  if(id==1){
   if(codepage||offset>size-8||u32db8(set+offset)!=2)return 13;
   codepage=u16db8(set+offset+4);
   if(!codepage)return 13;
  }
  if(id==property){
   if(value||offset>size-8||u32db8(set+offset)!=expected_type)return 13;
   value=offset;
  }
 }
 if(!value||(page&&!codepage))return 13;
 unsigned limit=size;
 for(unsigned i=0;i<count;++i){
  unsigned id=u32db8(set+8+8*i),offset=u32db8(set+12+8*i);
  if(id!=property&&offset==value)return 13;
  if(offset>value&&offset<limit)limit=offset;
 }
 if(limit-value<8)return 13;
 *out=set+value+4;
 *available=limit-value-4;
 if(page)*page=codepage;
 return 0;
}
static unsigned summary_string_read1412(const uint8_t *data,unsigned bytes,unsigned property,
                                        summary_string1412 *out){
 const uint8_t *value=0;
 unsigned available=0,codepage=0;
 unsigned status=summary_value1412(data,bytes,property,30,&value,&available,&codepage);
 if(status)return status;
 unsigned width=codepage==1200?2:1,characters=u32db8(value);
 if(characters<width||characters>available-4||characters%width)return 13;
 const uint8_t *text=value+4;
 unsigned length=characters/width;
 if(template_character1412(text,width,length-1))return 13;
 *out=(summary_string1412){text,width,length};
 return 0;
}
static unsigned template_machine1412(const uint8_t *data,unsigned bytes,unsigned *machine){
 summary_string1412 property;
 *machine=0;
 unsigned status=summary_string_read1412(data,bytes,7,&property);
 if(status)return status;
 const uint8_t *text=property.text;
 unsigned width=property.width,length=property.length;
 unsigned begin=0;
 while(begin+1<length&&template_character1412(text,width,begin)==' ')++begin;
 unsigned end=begin;
 while(end+1<length&&template_character1412(text,width,end)!=';')++end;
 if(template_character1412(text,width,end)!=';')return 1633;
 while(end>begin&&template_character1412(text,width,end-1)==' ')--end;
 char platform[6]={0};
 if(end-begin>=sizeof(platform))return 1633;
 for(unsigned i=begin;i<end;++i){
  unsigned c=template_character1412(text,width,i);
  if(c>127)return 1633;
  platform[i-begin]=(char)(c>='A'&&c<='Z'?c+('a'-'A'):c);
 }
 if(end-begin==3&&!memcmp(platform,"x64",3))*machine=0x8664;
 else if(end-begin==5&&!memcmp(platform,"intel",5))*machine=0x014c;
 return *machine?0:1633;
}
unsigned msi8_package_machine1412(unsigned *machine){
 msi8_blob summary=msi8_stream("\005SummaryInformation",0);
 unsigned status=template_machine1412(summary.data,summary.size,machine);
 if(summary.data)free8(summary.data);
 return status;
}
#ifdef ENGINE_MSI_PATCH1412
/* PID_TEMPLATE in an MSP lists candidate product codes. Transform-level
 * version and language checks are separate from this preliminary filter. */
static unsigned patch_target1412(const uint8_t *data,unsigned bytes,const char *product){
 if(!win_product_guid147(product,0))return 87;
 summary_string1412 property;
 unsigned status=summary_string_read1412(data,bytes,7,&property);
 if(status)return status;
 unsigned end=property.length-1,at=0,matched=0;
 if(!end)return 13;
 while(at<end){
  if(end-at<38)return 13;
  char code[39]={0};
  for(unsigned i=0;i<38;++i){
   unsigned c=template_character1412(property.text,property.width,at++);
   if(c>127)return 13;
   code[i]=(char)c;
  }
  if(!win_product_guid147(code,0))return 13;
  unsigned equal=1;
  for(unsigned i=0;i<38;++i)
   if((code[i]|32)!=(product[i]|32))equal=0;
  matched|=equal;
  if(at<end){
   if(template_character1412(property.text,property.width,at++)!=';'||at==end)return 13;
  }
 }
 return matched?0:1642;
}
static unsigned installer_storage_class1412(const uint8_t *entry,unsigned kind){
 static const uint8_t suffix[]={0x10,0x0c,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 return entry&&entry[80]==kind&&!memcmp(entry+81,suffix,sizeof(suffix));
}
static unsigned patch_transforms1412(const uint8_t *data,unsigned bytes,
                                     msi8_transform1412 *transforms,unsigned capacity,unsigned *count){
 summary_string1412 property;
 unsigned status=summary_string_read1412(data,bytes,8,&property);
 if(status)return status;
 unsigned end=property.length-1,at=0,used=0;
 while(at<end){
  if(used==capacity)return 122;
  if(template_character1412(property.text,property.width,at)==':')++at;
  char *name=transforms[used].name;
  unsigned length=0;
  while(at<end){
   unsigned c=template_character1412(property.text,property.width,at++);
   if(c==';')break;
   if(c<32||c>126||c=='/'||c=='\\'||c==':'||length==sizeof(transforms[used].name)-1)return 13;
   name[length++]=(char)c;
  }
  if(!length||(at==end&&template_character1412(property.text,property.width,at-1)==';'))return 13;
  name[length]=0;
  const uint8_t *entry=storage_entry8(root_entries8,name,1,0);
  if(!installer_storage_class1412(entry,0x82))return 13;
  for(unsigned i=0;i<used;++i)if(equal8(transforms[i].name,name))return 13;
  ++used;
 }
 if(used<2)return 13;
 *count=used;
 return 0;
}
unsigned msi8_patch_target1412(const char *product){
 if(!installer_storage_class1412(directory8,0x86))return 13;
 msi8_blob summary=msi8_stream("\005SummaryInformation",0);
 unsigned status=patch_target1412(summary.data,summary.size,product);
 if(summary.data)free8(summary.data);
 return status;
}
unsigned msi8_patch_code1412(char code[39]){
 if(!code||!installer_storage_class1412(directory8,0x86))return 13;
 msi8_blob summary=msi8_stream("\005SummaryInformation",0);
 summary_string1412 property;
 unsigned status=summary_string_read1412(summary.data,summary.size,9,&property);
 if(!status){
  unsigned length=property.length-1;
  if(!length||length%38)status=13;
  for(unsigned at=0;!status&&at<length;at+=38){
   char item[39]={0};
   for(unsigned i=0;i<38;++i){
    unsigned c=template_character1412(property.text,property.width,at+i);
    if(c>127){status=13;break;}
    item[i]=(char)c;
   }
   if(!win_product_guid147(item,0))status=13;
   if(!status&&!at)memcpy(code,item,sizeof(item));
  }
 }
 if(summary.data)free8(summary.data);
 return status;
}
unsigned msi8_patch_transforms1412(msi8_transform1412 *transforms,unsigned capacity,unsigned *count){
 if(!count)return 87;
 *count=0;
 if(!transforms||!capacity||capacity>255)return 87;
 if(!installer_storage_class1412(directory8,0x86))return 13;
 msi8_blob summary=msi8_stream("\005SummaryInformation",0);
 unsigned status=patch_transforms1412(summary.data,summary.size,transforms,capacity,count);
 if(summary.data)free8(summary.data);
 return status;
}
static unsigned revision_char1412(const summary_string1412 *value,unsigned at){
 return at<value->length?template_character1412(value->text,value->width,at):0;
}
static void revision_space1412(const summary_string1412 *value,unsigned *at){
 while(revision_char1412(value,*at)==' ')++*at;
}
static unsigned revision_code1412(const summary_string1412 *value,unsigned *at,char code[39]){
 revision_space1412(value,at);
 if(value->length-1-*at<38)return 13;
 for(unsigned i=0;i<38;++i){
  unsigned c=revision_char1412(value,(*at)++);
  if(c>127)return 13;
  code[i]=(char)c;
 }
 code[38]=0;
 return win_product_guid147(code,0)?0:13;
}
static unsigned revision_version1412(const summary_string1412 *value,unsigned *at,unsigned parts[3]){
 revision_space1412(value,at);
 for(unsigned i=0;i<3;++i){
  unsigned c=revision_char1412(value,*at),number=0,limit=i<2?255:65535;
  if(c<'0'||c>'9')return 13;
  do{
   number=number*10+c-'0';
   if(number>limit)return 13;
   c=revision_char1412(value,++*at);
  }while(c>='0'&&c<='9');
  parts[i]=number;
  if(i<2&&c!='.')break;
  if(i<2)++*at;
 }
 /* Windows Installer compares the first three version components. */
 if(revision_char1412(value,*at)=='.'){
  unsigned c=revision_char1412(value,++*at);
  if(c<'0'||c>'9')return 13;
  do{c=revision_char1412(value,++*at);}while(c>='0'&&c<='9');
 }
 revision_space1412(value,at);
 if(revision_char1412(value,*at)!=';')return 13;
 ++*at;
 return 0;
}
static unsigned transform_revision1412(const uint8_t *data,unsigned bytes,
                                       msi8_transform_revision1412 *out){
 summary_string1412 property;
 unsigned status=summary_string_read1412(data,bytes,9,&property);
 if(status)return status;
 unsigned at=0;
 msi8_transform_revision1412 revision={0};
 if(revision_code1412(&property,&at,revision.original_code)||
    revision_version1412(&property,&at,revision.original_version)||
    revision_code1412(&property,&at,revision.updated_code)||
    revision_version1412(&property,&at,revision.updated_version)||
    revision_code1412(&property,&at,revision.upgrade_code))return 13;
 revision_space1412(&property,&at);
 if(at!=property.length-1)return 13;
 *out=revision;
 return 0;
}
unsigned msi8_read_transform_revision1412(const char *name,msi8_transform_revision1412 *out){
 if(!name||!out)return 87;
 const uint8_t *entry=storage_entry8(root_entries8,name,1,0);
 if(!installer_storage_class1412(entry,0x82))return 13;
 msi8_blob summary=msi8_substorage_stream1412(name,"\005SummaryInformation",0);
 unsigned status=transform_revision1412(summary.data,summary.size,out);
 if(summary.data)free8(summary.data);
 return status;
}
static unsigned guid_equal1412(const char *left,const char *right){
 if(!win_product_guid147(left,0)||!win_product_guid147(right,0))return 0;
 for(unsigned i=0;i<38;++i)if((left[i]|32)!=(right[i]|32))return 0;
 return 1;
}
static unsigned transform_language1412(const uint8_t *data,unsigned bytes,unsigned language){
 summary_string1412 property;
 unsigned status=summary_string_read1412(data,bytes,7,&property);
 if(status)return status;
 unsigned at=0;
 while(revision_char1412(&property,at)&&revision_char1412(&property,at)!=';')++at;
 if(revision_char1412(&property,at++)!=';')return 13;
 unsigned parsed=0,start=at,c;
 while((c=revision_char1412(&property,at))>='0'&&c<='9'){
  parsed=parsed*10+c-'0';
  if(parsed>65535)return 13;
  ++at;
 }
 if(at!=property.length-1||at==start)return 13;
 return parsed==language?0:1642;
}
static unsigned transform_match1412(const uint8_t *data,unsigned bytes,
                                     const msi8_transform_target1412 *target,unsigned *errors){
 const uint8_t *value=0;
 unsigned available=0;
 unsigned status=summary_value1412(data,bytes,16,3,&value,&available,0);
 if(status)return status;
 unsigned flags=u32db8(value)>>16;
 unsigned precision=flags&0x38,relation=flags&0x7c0;
 if((flags&~0xffbu)||(precision&(precision-1))||(relation&(relation-1))||
    (relation&&!precision))return 50;
 msi8_transform_revision1412 revision;
 status=transform_revision1412(data,bytes,&revision);
 if(status)return status;
 if((flags&2)&&!guid_equal1412(target->product,revision.original_code))return 1642;
 if((flags&0x800)&&!guid_equal1412(target->upgrade,revision.upgrade_code))return 1642;
 if(flags&1){
  status=transform_language1412(data,bytes,target->language);
  if(status)return status;
 }
 unsigned parts=precision==0x20?3:precision==0x10?2:precision==8?1:0;
 int order=0;
 for(unsigned i=0;i<parts;++i){
  if(target->version[i]==revision.original_version[i])continue;
  order=target->version[i]<revision.original_version[i]?-1:1;
  break;
 }
 if(parts){
  switch(relation){
   case 0x40: if(order>=0)return 1642;break;
   case 0x80: if(order>0)return 1642;break;
   case 0x200: if(order<0)return 1642;break;
   case 0x400: if(order<=0)return 1642;break;
   default: if(order)return 1642;break;
  }
 }
 *errors=u32db8(value)&0xffff;
 return 0;
}
unsigned msi8_match_transform1412(const char *name,const msi8_transform_target1412 *target,unsigned *errors){
 if(!name||!target||!errors)return 87;
 *errors=0;
 const uint8_t *entry=storage_entry8(root_entries8,name,1,0);
 if(!installer_storage_class1412(entry,0x82))return 13;
 uint8_t *index=storage_index8(entry);
 msi8_blob summary=storage_stream8(index,"\005SummaryInformation",0);
 free8(index);
 unsigned status=transform_match1412(summary.data,summary.size,target,errors);
 if(summary.data)free8(summary.data);
 return status;
}
/* Match the database transform against the original product. Its companion
 * adds patch media and file servicing data and follows it in the package. */
unsigned msi8_patch_pair1412(const msi8_transform1412 *transforms,unsigned count,
                            const msi8_transform_target1412 *target,unsigned *pair){
 if(!transforms||!target||!pair)return 87;
 unsigned found=UINT32_MAX;
 for(unsigned i=0;i<count;++i){
  const char *name=transforms[i].name;
  if(name[0]=='#')continue;
  unsigned errors=0;
  unsigned status=msi8_match_transform1412(name,target,&errors);
  if(status==1642)continue;
  if(status)return status;
  if(found!=UINT32_MAX)return 13;
  if(i+1==count||transforms[i+1].name[0]!='#'||!equal8(transforms[i+1].name+1,name))return 13;
  found=i;
 }
 if(found==UINT32_MAX)return 1642;
 *pair=found;
 return 0;
}
unsigned msi8_transform_row_read1412(const msi8_table *schema,const msi8_blob *rows,
                                    unsigned string_width,unsigned *offset,
                                    msi8_transform_row1412 *out){
 if(!schema||!rows||!offset||!out||(string_width!=2&&string_width!=3)||
    !schema->columns||schema->columns>32)return 87;
 unsigned at=*offset;
 if(at==rows->size)return 259;
 if(!rows->data||at>rows->size||rows->size-at<2)return 13;
 msi8_transform_row1412 row={.mask=u16db8(rows->data+at)};
 at+=2;
 if(row.mask&1){
  unsigned consecutive=row.mask>>8;
  if(!consecutive||consecutive>schema->columns||(row.mask&0xfe))return 13;
  row.present=UINT32_MAX>>(32-consecutive);
 }else{
  if(schema->columns<16&&(row.mask>>schema->columns))return 13;
  row.present=row.mask;
 }
 for(unsigned i=0;i<schema->columns;++i){
  uint32_t bit=UINT32_C(1)<<i;
  unsigned type=schema->column[i].type,key=type&0x2000;
  if(key){
   if(row.mask&1){if(!(row.present&bit))return 13;}
   else row.present|=bit;
  }
  if(!(row.present&bit))continue;
  unsigned width=type&0xff;
  if(type&0x800)width=(type&~0x1000u)==0x900u?2:string_width;
  else if(width!=2&&width!=4)return 13;
  if(width>rows->size-at)return 13;
  for(unsigned j=0;j<width;++j)row.value[i]|=(uint32_t)rows->data[at++]<<(8*j);
  /* Newly authored _Columns records may omit their ordinal. */
  if(key&&!row.value[i]&&!(i==1&&(row.mask&1)&&equal8(schema->name,"_Columns")))return 13;
 }
 if(!row.present)return 13;
 *offset=at;
 *out=row;
 return 0;
}
typedef struct {unsigned offset,length;} transform_string1412;
static unsigned transform_string_index1412(const msi8_blob *pool,const msi8_blob *text,
                                            transform_string1412 *index,unsigned *width,
                                            unsigned *count,unsigned *codepage){
 unsigned offset=0,used=1;
 unsigned header=u32db8(pool->data);
 *width=(header&0x80000000u)?3:2;
 *codepage=header&0x7fffffffu;
 for(unsigned at=4;at<pool->size;at+=4){
  unsigned length=u16db8(pool->data+at);
  if(!length&&u16db8(pool->data+at+2)){
   if(pool->size-at<8)return 13;
   at+=4;
   length=u32db8(pool->data+at);
   if(length<=65535)return 13;
  }
  if(length>text->size-offset)return 13;
  index[used++]=(transform_string1412){offset,length};
  offset+=length;
 }
 if(offset!=text->size)return 13;
 *count=used;
 return 0;
}
unsigned msi8_visit_transform_table1412(const char *storage,const msi8_table *schema,
                                       msi8_transform_visit1412 visitor,void *context){
 if(!storage||!schema||!visitor)return 87;
 const uint8_t *entry=storage_entry8(root_entries8,storage,1,0);
 if(!installer_storage_class1412(entry,0x82))return 13;
 uint8_t *directory_index=storage_index8(entry);
 msi8_blob rows=storage_stream8(directory_index,schema->name,1);
 if(!rows.data){free8(directory_index);return 0;}
 msi8_blob pool=storage_stream8(directory_index,"_StringPool",1);
 msi8_blob text=storage_stream8(directory_index,"_StringData",1);
 free8(directory_index);
 unsigned status=13;
 transform_string1412 *index=0;
 if(pool.data&&pool.size>=4&&!(pool.size%4)&&pool.size/4<=65536&&text.data){
  index=alloc8(pool.size/4*sizeof(*index));
  status=index?0:8;
 }
 unsigned width=0,count=0,codepage=0;
 if(!status)status=transform_string_index1412(&pool,&text,index,&width,&count,&codepage);
 for(unsigned at=0;!status&&at<rows.size;){
  msi8_transform_row1412 row;
  status=msi8_transform_row_read1412(schema,&rows,width,&at,&row);
  if(status)break;
  msi8_transform_text1412 strings[32]={0};
  for(unsigned col=0;col<schema->columns;++col){
   unsigned type=schema->column[col].type,id=row.value[col];
   if(!(row.present&(UINT32_C(1)<<col))||!id||!(type&0x800)||
      (type&~0x1000u)==0x900u)continue;
   if(id>=count||!index[id].length){status=13;break;}
   strings[col]=(msi8_transform_text1412){text.data+index[id].offset,index[id].length};
  }
  if(!status)status=visitor(context,&row,strings,codepage);
 }
 if(index)free8(index);
 if(pool.data)free8(pool.data);
 if(text.data)free8(text.data);
 free8(rows.data);
 return status;
}
static unsigned catalog_name1412(msi8_transform_text1412 text,const char *name){
 unsigned i=0;
 while(i<text.size&&name[i]&&(unsigned char)name[i]==text.data[i])++i;
 return i==text.size&&!name[i];
}
static unsigned catalog_table1412(void *context,const msi8_transform_row1412 *row,
                                  const msi8_transform_text1412 text[32],unsigned codepage){
 (void)codepage;
 msi8_table *table=context;
 if(!catalog_name1412(text[0],table->name))return 0;
 if(!(row->mask&1)||row->present!=1||table->columns)return 13;
 table->columns=1; /* A declaration was found. Columns are read separately. */
 return 0;
}
static unsigned catalog_column1412(void *context,const msi8_transform_row1412 *row,
                                    const msi8_transform_text1412 text[32],unsigned codepage){
 (void)codepage;
 msi8_table *table=context;
 if(!catalog_name1412(text[0],table->name))return 0;
 if(!(row->mask&1)||row->present!=15||!text[2].size||text[2].size>=sizeof(table->column[0].name))return 13;
 unsigned ordinal=row->value[1]?row->value[1]^0x8000:table->columns+1;
 if(!ordinal||ordinal>32||table->column[ordinal-1].type||row->value[3]<0x8000)return 13;
 unsigned type=row->value[3]^0x8000, width=type&255;
 if(!(type&0x800)&&width!=2&&width!=4)return 13;
 char *name=table->column[ordinal-1].name;
 for(unsigned i=0;i<text[2].size;++i){
  unsigned c=text[2].data[i];
  if(c<32||c>126)return 13;
  name[i]=(char)c;
 }
 name[text[2].size]=0;
 table->column[ordinal-1].type=type;
 if(ordinal>table->columns)table->columns=ordinal;
 return 0;
}
unsigned msi8_transform_new_schema1412(const char *storage,msi8_table *table){
 if(!storage||!table||!table->name[0]||table->columns||table->data.data)return 87;
 static const msi8_table table_catalog={.name="_Tables",.columns=1,.column={{"Name",0x2800}}};
 static const msi8_table column_catalog={.name="_Columns",.columns=4,
                                       .column={{"Table",0x2800},{"Number",0x2002},{"Name",0x800},{"Type",2}}};
 unsigned status=msi8_visit_transform_table1412(storage,&table_catalog,catalog_table1412,table);
 if(status||!table->columns)return status;
 table->columns=0;
 status=msi8_visit_transform_table1412(storage,&column_catalog,catalog_column1412,table);
 if(status)return status;
 if(!table->columns)return 13;
 unsigned keys=0;
 for(unsigned i=0;i<table->columns;++i){
  if(!table->column[i].type)return 13;
  keys|=table->column[i].type&0x2000;
 }
 return keys?0:13;
}
/* Values must already be mapped from the transform string pool to the
 * destination string pool. MSI table data is laid out column by column. */
unsigned msi8_merge_transform_row1412(msi8_table *table,const msi8_transform_row1412 *change){
 if(!table||!change||!table->columns||table->columns>32||table->rows>4096)return 87;
 uint32_t all=UINT32_MAX>>(32-table->columns),keys=0;
 if(change->present&~all)return 13;
 unsigned stride=0,width[32],base[32];
 for(unsigned col=0;col<table->columns;++col){
  unsigned type=table->column[col].type;
  width[col]=type&0x800?2:type&255;
  if(width[col]!=2&&width[col]!=4)return 13;
  base[col]=stride*table->rows;
  stride+=width[col];
  uint32_t bit=UINT32_C(1)<<col;
  if(type&0x2000){
   if(!change->value[col])return 13;
   keys|=bit;
  }
  if((change->present&bit)&&width[col]==2&&change->value[col]>65535)return 13;
 }
 if(!keys||(change->present&keys)!=keys||(!change->mask&&change->present!=keys)||
    table->data.size!=stride*table->rows||
    (table->data.size&&!table->data.data))return 13;
 unsigned match=table->rows;
 for(unsigned row=0;row<table->rows;++row){
  unsigned equal=1;
  for(unsigned col=0;col<table->columns;++col){
   if(!(keys&(UINT32_C(1)<<col)))continue;
   const uint8_t *cell=table->data.data+base[col]+width[col]*row;
   unsigned value=width[col]==2?u16db8(cell):u32db8(cell);
   if(value!=change->value[col]){equal=0;break;}
  }
  if(equal){
   if(match!=table->rows)return 13;
   match=row;
  }
 }
 unsigned adding=match==table->rows,deleting=!change->mask;
 if(adding&&(deleting||!(change->mask&1)))return 1168;
 if(adding&&table->rows==4096)return 1816;
 unsigned next_rows=table->rows+adding-deleting,bytes=stride*next_rows;
 uint8_t *data=table->data.data;
 if(next_rows!=table->rows){
  data=alloc8(bytes?bytes:1);
  if(!data)return 8;
 }
 unsigned destination=0;
 for(unsigned col=0;col<table->columns;++col){
  unsigned size=width[col],before=base[col];
  uint32_t bit=UINT32_C(1)<<col;
  uint8_t *output=data+destination;
  if(deleting){
   unsigned leading=size*match,trailing=size*(table->rows-match-1);
   if(leading)memcpy(output,table->data.data+before,leading);
   if(trailing)memcpy(output+leading,table->data.data+before+leading+size,trailing);
  }else{
   if(adding&&table->rows)memcpy(output,table->data.data+before,size*table->rows);
   if(adding||(change->present&bit)){
    unsigned value=(change->present&bit)?change->value[col]:0;
    for(unsigned i=0;i<size;++i)output[size*match+i]=(uint8_t)(value>>(8*i));
   }
  }
  destination+=size*next_rows;
 }
 if(next_rows!=table->rows){
  if(table->data.data)free8(table->data.data);
  table->data=(msi8_blob){data,bytes};
  table->rows=next_rows;
 }
 return 0;
}
static unsigned transform_utf8_1412(const uint8_t *input,unsigned bytes){
 for(unsigned at=0;at<bytes;){
  unsigned first=input[at++];
  if(!first)return 13;
  if(first<=0x7f)continue;
  unsigned trailing=first<=0xdf?1:first<=0xef?2:3;
  if(first<0xc2||first>0xf4||trailing>bytes-at)return 13;
  unsigned next=input[at];
  if((first==0xe0&&next<0xa0)||(first==0xed&&next>=0xa0)||
     (first==0xf0&&next<0x90)||(first==0xf4&&next>=0x90))return 13;
  while(trailing--)if((input[at++]&0xc0)!=0x80)return 13;
 }
 return 0;
}
static unsigned intern_transform_text1412(msi8_transform_text1412 text,unsigned codepage,
                                          uint32_t *id){
 if(!text.data||!text.size)return 13;
 if(text.size>4096||(codepage!=1252&&codepage!=65001&&codepage!=0))return 50;
 char *decoded=alloc8(text.size*(codepage==65001?1:2)+1);
 if(!decoded)return 8;
 unsigned used=0,status=0;
 if(codepage==65001){
  status=transform_utf8_1412(text.data,text.size);
  if(!status){memcpy(decoded,text.data,text.size);used=text.size;}
 }else{
  /* Keep the same CP1252 subset as the base MSI string reader. */
  for(unsigned i=0;i<text.size;++i){
   unsigned c=text.data[i];
   if(!c||(c>=128&&c<160)){status=13;break;}
   if(c>=160){decoded[used++]=(char)(0xc0|(c>>6));c=0x80|(c&63);}
   decoded[used++]=(char)c;
  }
 }
 if(!status){
  decoded[used]=0;
  for(unsigned i=1;i<string_count8;++i){
   if(strings8[i]&&equal8(strings8[i],decoded)){*id=i;free8(decoded);return 0;}
  }
  if(string_count8==string_capacity8&&string_capacity8<65536u){
   unsigned capacity=string_capacity8>32768u?65536u:string_capacity8*2;
   char **grown=alloc8(capacity*sizeof(*grown));
   if(!grown){free8(decoded);return 8;}
   memcpy(grown,strings8,string_count8*sizeof(*grown));
   free8(strings8);strings8=grown;string_capacity8=capacity;
  }
  if(string_count8<string_capacity8){
   *id=string_count8;
   strings8[string_count8++]=decoded;
   return 0;
  }
  status=1816;
 }
 free8(decoded);
 return status;
}
unsigned msi8_merge_transform_text1412(msi8_table *table,const msi8_transform_row1412 *change,
                                       const msi8_transform_text1412 strings[32],unsigned codepage){
 if(!table||!change||!strings||!string_count8||!table->columns||table->columns>32)return 87;
 unsigned before=string_count8,status=0;
 msi8_transform_row1412 mapped=*change;
 for(unsigned col=0;!status&&col<table->columns;++col){
  unsigned type=table->column[col].type;
  if(!(change->present&(UINT32_C(1)<<col))||!change->value[col]||
     !(type&0x800)||(type&~0x1000u)==0x900u)continue;
  status=intern_transform_text1412(strings[col],codepage,mapped.value+col);
 }
 if(!status)status=msi8_merge_transform_row1412(table,&mapped);
 if(status){
  while(string_count8>before){
   free8(strings8[--string_count8]);
   strings8[string_count8]=0;
  }
 }
 return status;
}
#endif
static unsigned column_width8(unsigned type){if(type&0x800)return 2;unsigned width=type&255;require8(width==2||width==4,"MSI column type is unsupported.");return width;}
static unsigned value8(const msi8_table*t,unsigned row,unsigned column){
 require8(row<t->rows&&column<t->columns,"MSI table access is outside its bounds.");unsigned offset=0;
 for(unsigned i=0;i<column;++i)offset+=column_width8(t->column[i].type)*t->rows;
 unsigned width=column_width8(t->column[column].type);offset+=row*width;require8(offset+width<=t->data.size,"MSI table data is truncated.");return width==2?u16db8(t->data.data+offset):u32db8(t->data.data+offset);
}
const char *msi8_string(unsigned id){require8(id<string_count8,"MSI string reference is invalid.");return strings8[id]?strings8[id]:"";}
unsigned msi8_raw(const msi8_table*t,unsigned row,unsigned column){return value8(t,row,column);}
const char *msi8_text(const msi8_table*t,unsigned row,unsigned column){require8(t->column[column].type&0x800,"MSI column is not a string.");return msi8_string(value8(t,row,column));}
int32_t msi8_integer(const msi8_table*t,unsigned row,unsigned column){require8(!(t->column[column].type&0x800),"MSI column is not numeric.");unsigned v=value8(t,row,column);return !v?INT32_MIN:(column_width8(t->column[column].type)==2?(int32_t)v-0x8000:(int32_t)(v^0x80000000u));}
static msi8_table columns_table8;
msi8_table msi8_table_open(const char*name){
 msi8_table t={0};copy8(t.name,name,sizeof(t.name));unsigned width=0;
 for(unsigned row=0;row<columns_table8.rows;++row)if(equal8(msi8_text(&columns_table8,row,0),name)){
  int number=msi8_integer(&columns_table8,row,1);require8(number>=1&&number<=32,"MSI column number is unsupported.");unsigned i=(unsigned)number-1;require8(!t.column[i].type,"MSI has duplicate columns.");copy8(t.column[i].name,msi8_text(&columns_table8,row,2),64);t.column[i].type=(unsigned)msi8_integer(&columns_table8,row,3);if((unsigned)number>t.columns)t.columns=(unsigned)number;
 }
 for(unsigned i=0;i<t.columns;++i){require8(t.column[i].type!=0,"MSI column sequence has a gap.");width+=column_width8(t.column[i].type);}
 /* Authored empty tables may retain columns without a row-data stream. */
 t.data=msi8_stream(name,1);if(!t.data.data)return t;
 require8(width&&!(t.data.size%width)&&t.data.size/width<=((equal8(name,"Component")||equal8(name,"File")||equal8(name,"FeatureComponents"))?65535u:4096u),"MSI table row layout is unsupported.");t.rows=t.data.size/width;return t;
}
static void close_compound1412(void){
 if(fat8)free8(fat8);
 if(directory8)free8(directory8);
 if(mini_stream8)free8(mini_stream8);
 if(root_entries8)free8(root_entries8);
 directory8=mini_stream8=root_entries8=0;
 fat8=0;
 directory_size8=mini_size8=mini_count8=0;
 current_storage1412->read=0;current_storage1412->source=0;current_storage1412->input_bytes=0;sectors8=sector_size8=0;
}
void msi8_database_close(void){
 /* Patch strings are individual allocations after the original string pool. */
 if(strings8){
  for(unsigned i=base_strings8;i<string_count8;++i)free8(strings8[i]);
  free8(strings8);
 }
 if(string_data8)free8(string_data8);
 strings8=0;string_data8=0;string_count8=base_strings8=string_capacity8=0;
 if(columns_table8.data.data)free8(columns_table8.data.data);
 memset(&columns_table8,0,sizeof(columns_table8));
 close_compound1412();
}
static void read_fat8(const uint8_t *header){
 unsigned entries=sector_size8/4,fat_sectors=u32db8(header+44);
 unsigned difat_count=u32db8(header+72),next=u32db8(header+68);
 const unsigned ids_max=(sectors8+entries-1)/entries;
 require8(fat_sectors&&fat_sectors<=ids_max&&fat_sectors*entries>=sectors8&&
          difat_count<=(ids_max+entries-2)/(entries-1),"MSI FAT exceeds its supported bounds.");
 uint32_t *ids=alloc8((size_t)(fat_sectors+difat_count)*sizeof(*ids));
 require8(ids!=0,"Not enough memory for the MSI sector index.");
 uint32_t *difat=ids+fat_sectors;
 unsigned found=0;
 for(unsigned i=0;i<109;++i){
  uint32_t id=u32db8(header+76+i*4);
  if(id==FREE8)continue;
  require8(found<fat_sectors&&id<sectors8,"MSI header FAT sector is invalid.");
  ids[found++]=id;
 }
 for(unsigned i=0;i<difat_count;++i){
  require8(next<sectors8,"MSI extended FAT chain is invalid.");
  difat[i]=next;
  const uint8_t *sector=sector8(next);
  for(unsigned j=0;j+1<entries;++j){
   uint32_t id=u32db8(sector+j*4);
   if(id==FREE8)continue;
   require8(found<fat_sectors&&id<sectors8,"MSI extended FAT sector is invalid.");
   ids[found++]=id;
  }
  next=u32db8(sector+(entries-1)*4);
 }
 require8(found==fat_sectors&&(!difat_count||next==END8),"MSI FAT chain is incomplete.");
 fat8=alloc8((size_t)sectors8*sizeof(*fat8));
 require8(fat8!=0,"Not enough memory for the MSI FAT.");
 unsigned count=0;
 uint8_t *seen=alloc8((sectors8+7)/8);
 require8(seen!=0,"Not enough memory to validate MSI sectors.");
 memset(seen,0,(sectors8+7)/8);
 for(unsigned i=0;i<found;++i){
  unsigned id=ids[i],bit=1u<<(id&7);
  require8(!(seen[id/8]&bit),"MSI FAT sector is repeated.");
  seen[id/8]|=bit;
  const uint8_t *sector=sector8(ids[i]);
  for(unsigned j=0;j<entries&&count<sectors8;++j)fat8[count++]=u32db8(sector+j*4);
 }
 for(unsigned i=0;i<found;++i)require8(fat8[ids[i]]==FAT8,"MSI FAT sector ownership is invalid.");
 for(unsigned i=0;i<difat_count;++i){
  for(unsigned j=0;j<i;++j)require8(difat[i]!=difat[j],"MSI extended FAT sector is repeated.");
  require8(fat8[difat[i]]==DIFAT8,"MSI extended FAT sector ownership is invalid.");
 }
 free8(seen);free8(ids);
}
static void open_compound1412(msi8_read_source read,void *source,unsigned bytes){
 static const uint8_t magic[]={0xd0,0xcf,0x11,0xe0,0xa1,0xb1,0x1a,0xe1};
 uint8_t header[512];
 require8(read&&bytes>=sizeof(header),"This is not a supported MSI compound file.");
 current_storage1412->read=read;
 current_storage1412->source=source;
 current_storage1412->input_bytes=bytes;
 source_read8(0,header,sizeof(header));
 require8(!memcmp(header,magic,sizeof(magic)),"This is not a supported MSI compound file.");
 unsigned version=u16db8(header+26),shift=u16db8(header+30);
 require8(((version==3&&shift==9)||(version==4&&shift==12))&&u16db8(header+28)==0xfffe&&u16db8(header+32)==6&&u32db8(header+56)==4096,"MSI compound-file geometry is unsupported.");
 sector_size8=1u<<shift;require8(bytes>=sector_size8&&!(bytes%sector_size8),"MSI compound-file sector length is invalid.");
 sectors8=bytes/sector_size8-1;
 read_fat8(header);
 unsigned at=u32db8(header+48),dir_sectors=0;
 for(;at!=END8;at=fat8[at]){require8(at<sectors8&&++dir_sectors<=1024,"MSI directory chain is invalid.");}
 require8(version==3?u32db8(header+40)==0:u32db8(header+40)==dir_sectors,"MSI directory-sector count is invalid.");
 msi8_blob dir=chain8(u32db8(header+48),dir_sectors*sector_size8,0);directory8=dir.data;directory_size8=dir.size;
 const uint8_t*root=directory8;require8(directory_size8>=128&&root[66]==5&&!u32db8(root+124),"MSI root storage is invalid.");
 root_entries8=storage_index8(root);
 msi8_blob mini=chain8(u32db8(root+116),u32db8(root+120),0);mini_stream8=mini.data;mini_size8=mini.size;
 unsigned mini_sectors=u32db8(header+64);require8(mini_sectors<=sizeof(mini_fat8)/sector_size8,"MSI mini FAT exceeds its bound.");
 msi8_blob mini_fat=chain8(u32db8(header+60),mini_sectors*sector_size8,0);mini_count8=mini_fat.size/4;for(unsigned i=0;i<mini_count8;++i)mini_fat8[i]=u32db8(mini_fat.data+i*4);free8(mini_fat.data);
}
#ifdef ENGINE_MSI_PATCH1412
msi8_blob msi8_base_stream1412(const char *name){
 compound_storage1412 *current=current_storage1412;
 current_storage1412=&base_storage1412;
 msi8_blob stream=msi8_stream(name,0);
 current_storage1412=current;
 return stream;
}
unsigned msi8_read_patch1412(const void *data,unsigned bytes,
                             msi8_patch_read1412 read,void *context){
 if(current_storage1412!=&base_storage1412||!data||!bytes||!read)return 87;
 compound_storage1412 *patch=alloc8(sizeof(*patch));
 if(!patch)return 8;
 memset(patch,0,sizeof(*patch));
 current_storage1412=patch;
 open_compound1412(memory_read8,(void *)data,bytes);
 unsigned status=read(context);
 close_compound1412();
 current_storage1412=&base_storage1412;
 free8(patch);
 return status;
}
#endif
void msi8_database_read(msi8_read_source read,void *source,unsigned bytes){
 msi8_database_close();
 open_compound1412(read,source,bytes);
 msi8_blob pool=msi8_stream("_StringPool",1),text=msi8_stream("_StringData",1);require8(pool.data&&text.data&&pool.size>=4&&!(pool.size%4),"MSI string pool is missing.");
 unsigned codepage=u32db8(pool.data);require8(codepage==1252||codepage==65001||codepage==0,"MSI code page is unsupported.");
 require8(pool.size/4<=65536u,"MSI requires wider string references.");
 string_count8=base_strings8=string_capacity8=pool.size/4;
 strings8=alloc8(string_count8*sizeof(*strings8));
 /* Each CP1252 input byte admitted below expands to at most two UTF-8 bytes. */
 string_data8=alloc8((size_t)text.size*2+string_count8);
 require8(strings8&&string_data8,"Not enough memory for the MSI string pool.");
 strings8[0]="";unsigned offset=0;
 char *cursor=string_data8;
 for(unsigned i=1;i<string_count8;++i){unsigned length=u16db8(pool.data+i*4);require8(length||!u16db8(pool.data+i*4+2),"MSI long string encoding is unsupported.");require8(offset<=text.size&&length<=text.size-offset,"MSI string data is truncated.");char*out=cursor;unsigned used=0;
  for(unsigned j=0;j<length;++j){unsigned c=text.data[offset+j];require8(c!=0,"MSI string contains an embedded terminator.");if(codepage!=65001&&c>=128){require8(c>=160,"MSI CP1252 control-range characters are unsupported.");out[used++]=(char)(0xc0|(c>>6));out[used++]=(char)(0x80|(c&63));}else out[used++]=(char)c;}out[used]=0;strings8[i]=out;cursor+=used+1;offset+=length;
 }require8(offset==text.size,"MSI string data contains trailing bytes.");free8(pool.data);free8(text.data);
 columns_table8=(msi8_table){.columns=4,.column={{"Table",0x800},{"Number",2},{"Name",0x800},{"Type",2}},.data=msi8_stream("_Columns",1)};
 require8(columns_table8.data.data&&!(columns_table8.data.size%8)&&columns_table8.data.size/8<=4096,"MSI column catalog is invalid.");columns_table8.rows=columns_table8.data.size/8;
}

void msi8_database(const void *data,unsigned bytes){
 require8(data!=0,"This is not a supported MSI compound file.");
 msi8_database_read(memory_read8,(void *)data,bytes);
}
static int stream_order1410(const char *left,const char *right){
 while(*left&&*left==*right){++left;++right;}
 return (unsigned char)*left-(unsigned char)*right;
}
static void digest_text1410(engine_sha256_context *hash,const char *text){
 engine_sha256_update(hash,text,len8(text)+1);
}
static unsigned metadata_stream1410(const char *name,const char *cabinet){
 return equal8(name,cabinet)||equal8(name,"_StringData")||equal8(name,"_StringPool")||
        equal8(name,"\005SummaryInformation");
}
unsigned msi8_update_shape1410(const char *cabinet,uint8_t digest[32]){
 if(!cabinet||!cabinet[0])return 87;
 engine_sha256_context hash;engine_sha256_init(&hash);
 char previous[128]={0};
 for(;;){
  char name[128]={0};unsigned table=0;
  for(unsigned at=0;at+128<=directory_size8;at+=128){
   const uint8_t *entry=directory8+at;
   if(entry[66]!=2||!indexed_entry8(root_entries8,at/128))continue;
   unsigned kind;char candidate[128];stream_name8(entry,candidate,sizeof(candidate),&kind);
   if(metadata_stream1410(candidate,cabinet)||stream_order1410(candidate,previous)<=0)continue;
   if(!name[0]||stream_order1410(candidate,name)<0){copy8(name,candidate,sizeof(name));table=kind;}
  }
  if(!name[0])break;
  digest_text1410(&hash,name);copy8(previous,name,sizeof(previous));
  engine_sha256_update(&hash,&table,sizeof(table));
  if(table&&!equal8(name,"_Columns")&&!equal8(name,"_Tables")){
   msi8_table rows=msi8_table_open(name);
   engine_sha256_update(&hash,&rows.columns,sizeof(rows.columns));
   engine_sha256_update(&hash,&rows.rows,sizeof(rows.rows));
   for(unsigned col=0;col<rows.columns;++col){
    const msi8_column *column=rows.column+col;
    digest_text1410(&hash,column->name);
    engine_sha256_update(&hash,&column->type,sizeof(column->type));
    for(unsigned row=0;row<rows.rows;++row){
     if(equal8(name,"File")&&(equal8(column->name,"FileSize")||equal8(column->name,"Version")))continue;
     if(equal8(name,"MsiFileHash")&&!equal8(column->name,"File_"))continue;
     if(equal8(name,"Property")&&col==1&&equal8(msi8_text(&rows,row,0),"ProductVersion"))continue;
     if(column->type&0x800){
      const char *value=msi8_text(&rows,row,col);
      for(unsigned i=0,length=len8(value);i+14<=length;++i)
       if(!memcmp(value+i,"ProductVersion",14)){
        if(!equal8(name,"_Validation")&&(!equal8(name,"Property")||col!=0||!equal8(value,"ProductVersion"))){
         free8(rows.data.data);return 50;
        }
       }
      digest_text1410(&hash,value);
     }else{
      unsigned value=msi8_raw(&rows,row,col);
      engine_sha256_update(&hash,&value,sizeof(value));
     }
    }
   }
   if(rows.data.data)free8(rows.data.data);
  }else if(!table){
   msi8_blob data=msi8_stream(name,0);
   if(!data.data)return 13;
   engine_sha256_update(&hash,&data.size,sizeof(data.size));
   engine_sha256_update(&hash,data.data,data.size);
   free8(data.data);
  }
 }
 return engine_sha256_final(&hash,digest)?0:87;
}
