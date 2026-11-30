/* Resolve Automation registration through the calling app's classes registry. */
static unsigned typelib_hex1411(WCHAR *out,unsigned number){
 static const WCHAR digits[]=u"0123456789abcdef";
 unsigned shift=28,units=0;
 while(shift&&!(number>>shift))shift-=4;
 for(;;){
  out[units++]=digits[(number>>shift)&15];
  if(!shift)return units;
  shift-=4;
 }
}
static int typelib_path1411(const void *guid,uint16_t major,uint16_t minor,
                            unsigned locale,WCHAR *path,unsigned capacity){
 static const WCHAR prefix[]=u"Software\\Classes\\TypeLib\\";
 static const WCHAR platform[]=u"\\win64";
 WCHAR key[100];
 unsigned used=sizeof(prefix)/sizeof(*prefix)-1;
 memcpy(key,prefix,used*sizeof(*key));
 used+=com_guid_text1411(key+used,guid);
 key[used++]='\\';
 used+=typelib_hex1411(key+used,major);
 key[used++]='.';
 used+=typelib_hex1411(key+used,minor);
 key[used++]='\\';
 const HANDLE roots[]={0x80000001u,0x80000002u};
 const unsigned locales[]={locale,locale&0x3ffu,0};
 for(unsigned i=0;i<3;++i){
  if(i&&locales[i]==locales[i-1])continue;
  unsigned end=used+typelib_hex1411(key+used,locales[i]);
  memcpy(key+end,platform,sizeof(platform));
  for(unsigned j=0;j<2;++j){
   HANDLE opened=0;
   int error=f_RegOpenKeyExW(roots[j],key,0,1,&opened);
   if(error==2||error==3)continue;
   if(error)return error;
   error=com_private_string1411(opened,u"",path,capacity);
   f_RegCloseKey(opened);
   if(error!=2&&error!=3)return error;
  }
 }
 return 2;
}
static int MS f_QueryPathOfRegTypeLib(const void *guid,uint16_t major,uint16_t minor,
                                     unsigned locale,WCHAR **out){
 if(!shell_access148(out,sizeof(*out),1))return (int)0x80070057u;
 *out=0;
 if(!shell_access148(guid,16,0))return (int)0x80070057u;
 WCHAR path[260];
 int error=typelib_path1411(guid,major,minor,locale,path,260);
 if(error)return error==2?(int)0x8002801du:(int)(0x80070000u|error);
 *out=f_SysAllocString(path);
 return *out?0:(int)0x8007000eu;
}
#include "ole-msft1411.h"

typedef struct {
 uint8_t guid[16];
 uint32_t locale,system_kind;
 uint16_t major,minor,flags;
} typelib_attr1411;
_Static_assert(sizeof(typelib_attr1411)==32,"Win64 TLIBATTR layout");
typedef struct {
 const void *const *methods;
 unsigned refs;
 typelib_attr1411 attr;
 msft_typelib1411 metadata;
 uint8_t *image;
} typelib1411;

static unsigned MS typelib_add1411(typelib1411 *self){
 return __atomic_add_fetch(&self->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS typelib_drop1411(typelib1411 *self){
 unsigned refs=__atomic_sub_fetch(&self->refs,1,__ATOMIC_ACQ_REL);
 if(!refs){free8(self->image);free8(self);}
 return refs;
}
static int MS typelib_query1411(typelib1411 *self,const void *iid,void **out){
 static const uint8_t library[16]={2,4,2,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 if(!iid||!out)return (int)0x80004003u;
 *out=0;
 if(!context_iid1411(iid,0)&&memcmp(iid,library,16))return (int)0x80004002u;
 typelib_add1411(self);
 *out=self;
 return 0;
}
static unsigned MS typelib_count1411(const typelib1411 *self){return self->metadata.type_count;}
#include "ole-typeinfo1411.inc"
#include "ole-record1411.inc"

static const uint8_t *typelib_entry1411(const typelib1411 *self,unsigned index){
 const uint8_t *image=self->image;
 unsigned offset=msft_word1411(image+self->metadata.index_offset+(size_t)index*4);
 return image+self->metadata.type_offset+offset;
}
static const uint8_t *typelib_entry_guid1411(const typelib1411 *self,const uint8_t *entry){
 unsigned offset=msft_word1411(entry+44);
 if(self->metadata.guid_bytes<16||offset>self->metadata.guid_bytes-16)return 0;
 return self->image+self->metadata.guid_base+offset;
}
static int MS typelib_type1411(typelib1411 *self,unsigned index,void **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 if(index>=self->metadata.type_count)return (int)0x8002802bu;
 return typeinfo_create1411(self,index,typelib_entry1411(self,index),out);
}
static int MS typelib_kind1411(const typelib1411 *self,unsigned index,unsigned *out){
 if(!out)return (int)0x80004003u;
 if(index>=self->metadata.type_count)return (int)0x8002802bu;
 *out=msft_word1411(typelib_entry1411(self,index))&15u;
 return 0;
}
static int MS typelib_type_guid1411(typelib1411 *self,const void *guid,void **out){
 if(!guid||!out)return (int)0x80004003u;
 *out=0;
 for(unsigned i=0;i<self->metadata.type_count;++i){
  const uint8_t *id=typelib_entry_guid1411(self,typelib_entry1411(self,i));
  if(id&&!memcmp(id,guid,16))return typelib_type1411(self,i,out);
 }
 return (int)0x8002802bu;
}
static int MS typelib_attr_get1411(typelib1411 *self,typelib_attr1411 **out){
 if(!out)return (int)0x80004003u;
 *out=&self->attr;
 return 0;
}
static int MS typelib_compiler1411(typelib1411 *self,void **out){
 (void)self;
 if(!out)return (int)0x80004003u;
 *out=0;
 return (int)0x80004001u;
}
static int MS typelib_documentation1411(typelib1411 *self,int index,WCHAR **name,
                                        WCHAR **doc,unsigned *help,WCHAR **file){
 (void)self;(void)index;
 if(name)*name=0;
 if(doc)*doc=0;
 if(help)*help=0;
 if(file)*file=0;
 return (int)0x80004001u;
}
static int MS typelib_is_name1411(typelib1411 *self,WCHAR *name,unsigned hash,int *out){
 (void)self;(void)name;(void)hash;
 if(out)*out=0;
 return (int)0x80004001u;
}
static int MS typelib_find_name1411(typelib1411 *self,WCHAR *name,unsigned hash,
                                    void **info,int *member,uint16_t *count){
 (void)self;(void)name;(void)hash;(void)info;(void)member;
 if(count)*count=0;
 return (int)0x80004001u;
}
static void MS typelib_attr_release1411(typelib1411 *self,typelib_attr1411 *attr){
 (void)self;(void)attr;
}
static const void *const typelib_methods1411[]={typelib_query1411,typelib_add1411,typelib_drop1411,
 typelib_count1411,typelib_type1411,typelib_kind1411,typelib_type_guid1411,typelib_attr_get1411,
 typelib_compiler1411,typelib_documentation1411,typelib_is_name1411,typelib_find_name1411,
 typelib_attr_release1411};

static int MS f_LoadTypeLibEx(const WCHAR *path,unsigned registration,void **out){
 const int invalid_file=(int)0x80029c4au;
 if(!shell_access148(out,sizeof(*out),1))return (int)0x80070057u;
 *out=0;
 if(!path||registration>2)return (int)0x80070057u;
 if(registration==1)return (int)0x80004001u;
 HANDLE file=f_CreateFileW(path,0x80000000u,1,0,3,0,0);
 if(file==UINT64_MAX)return invalid_file;
 uint64_t bytes=0;
 if(!f_GetFileSizeEx(file,&bytes)||bytes<84||bytes>4u*1024*1024){
  f_CloseHandle(file);
  return invalid_file;
 }
 uint8_t *image=alloc8((size_t)bytes);
 if(!image){f_CloseHandle(file);return (int)0x8007000eu;}
 unsigned read=0;
 int loaded=f_ReadFile(file,image,(unsigned)bytes,&read,0);
 f_CloseHandle(file);
 msft_typelib1411 meta;
 if(!loaded||read!=bytes||!msft_typelib_read1411(image,read,&meta)){
  free8(image);
  return invalid_file;
 }
 typelib1411 *library=calloc8(1,sizeof(*library));
 if(!library){free8(image);return (int)0x8007000eu;}
 library->methods=typelib_methods1411;
 library->refs=1;
 library->metadata=meta;
 library->image=image;
 if(meta.guid_offset)memcpy(library->attr.guid,image+meta.guid_offset,16);
 library->attr.locale=meta.locale;
 library->attr.system_kind=meta.system_kind;
 library->attr.major=meta.major;
 library->attr.minor=meta.minor;
 library->attr.flags=meta.flags;
 *out=library;
 return 0;
}
static int MS f_LoadRegTypeLib(const void *guid,uint16_t major,uint16_t minor,
                              unsigned locale,void **out){
 if(!shell_access148(out,sizeof(*out),1))return (int)0x80070057u;
 *out=0;
 if(!shell_access148(guid,16,0))return (int)0x80070057u;
 WCHAR path[260];
 int error=typelib_path1411(guid,major,minor,locale,path,260);
 if(error)return error==2?(int)0x8002801du:(int)(0x80070000u|error);
 void *loaded=0;
 int status=f_LoadTypeLibEx(path,2,&loaded);
 if(status<0)return status;
 typelib1411 *library=loaded;
 if(memcmp(library->attr.guid,guid,16)||library->attr.major!=major||library->attr.minor!=minor){
  typelib_drop1411(library);
  return (int)0x80029c4au;
 }
 *out=library;
 return 0;
}
