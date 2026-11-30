/* Record ownership for Automation records made of inline scalar fields. */
typedef struct {
 int32_t member;
 void *schema;
 uint32_t offset,padding;
 uint64_t type_data;
 uint16_t type;
 uint8_t descriptor_tail[26];
 uint32_t kind;
} record_var1411;
_Static_assert(offsetof(record_var1411,kind)==60,"Win64 VARDESC layout");

typedef struct {
 const void *const *methods;
 unsigned refs,bytes,fields;
 uint8_t guid[16];
 void *info;
} record_info1411;
static unsigned MS record_add1411(record_info1411 *self){
 return __atomic_add_fetch(&self->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS record_drop1411(record_info1411 *self){
 unsigned refs=__atomic_sub_fetch(&self->refs,1,__ATOMIC_ACQ_REL);
 if(!refs){spy_release1411(self->info);free8(self);}
 return refs;
}
static int MS record_query1411(record_info1411 *self,const void *iid,void **out){
 if(!iid||!out)return (int)0x80004003u;
 *out=0;
 if(!context_iid1411(iid,0)&&!context_iid1411(iid,0x2f))return (int)0x80004002u;
 record_add1411(self);
 *out=self;
 return 0;
}
static int MS record_clear1411(record_info1411 *self,void *record){
 if(!record)return (int)0x80070057u;
 memset(record,0,self->bytes);
 return 0;
}
static int MS record_copy1411(record_info1411 *self,const void *from,void *to){
 if(!from||!to)return (int)0x80070057u;
 memmove(to,from,self->bytes);
 return 0;
}
static int MS record_guid1411(record_info1411 *self,void *out){
 if(!out)return (int)0x80004003u;
 memcpy(out,self->guid,16);
 return 0;
}
static int MS record_name1411(record_info1411 *self,WCHAR **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 return ((int (MS *)(void *,int,WCHAR **,WCHAR **,unsigned *,WCHAR **))
          spy_methods1411(self->info)[12])(self->info,-1,out,0,0,0);
}
static int MS record_size1411(record_info1411 *self,unsigned *out){
 if(!out)return (int)0x80004003u;
 *out=self->bytes;
 return 0;
}
static int MS record_type1411(record_info1411 *self,void **out){
 if(!out)return (int)0x80004003u;
 ((unsigned (MS *)(void *))spy_methods1411(self->info)[1])(self->info);
 *out=self->info;
 return 0;
}
static int MS record_get_field1411(record_info1411 *self,void *record,const WCHAR *name,void *out){
 (void)self;(void)record;(void)name;(void)out;
 return (int)0x80004001u;
}
static int MS record_get_no_copy1411(record_info1411 *self,void *record,const WCHAR *name,
                                      void *out,void **array){
 if(array)*array=0;
 return record_get_field1411(self,record,name,out);
}
static int MS record_put_field1411(record_info1411 *self,unsigned flags,void *record,
                                    const WCHAR *name,const void *value){
 (void)flags;
 return record_get_field1411(self,record,name,(void *)value);
}
static int MS record_names1411(record_info1411 *self,unsigned *count,WCHAR **names){
 if(!count)return (int)0x80004003u;
 if(names&&self->fields)return (int)0x80004001u;
 *count=self->fields;
 return 0;
}
static int MS record_match1411(record_info1411 *self,void *other){
 if(other==self)return 1;
 if(!other)return 0;
 uint8_t guid[16],empty[16]={0};
 if(!memcmp(self->guid,empty,16))return 0;
 int status=((int (MS *)(void *,void *))spy_methods1411(other)[6])(other,guid);
 return status==0&&!memcmp(self->guid,guid,16);
}
static void *MS record_create1411(record_info1411 *self){
 return calloc8(1,self->bytes?self->bytes:1);
}
static int MS record_create_copy1411(record_info1411 *self,const void *from,void **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 if(!from)return (int)0x80070057u;
 void *copy=record_create1411(self);
 if(!copy)return (int)0x8007000eu;
 memcpy(copy,from,self->bytes);
 *out=copy;
 return 0;
}
static int MS record_destroy1411(record_info1411 *self,void *record){
 (void)self;
 if(!record)return (int)0x80070057u;
 free8(record);
 return 0;
}
static const void *const record_methods1411[]={record_query1411,record_add1411,record_drop1411,
 record_clear1411,record_clear1411,record_copy1411,record_guid1411,record_name1411,
 record_size1411,record_type1411,record_get_field1411,record_get_no_copy1411,record_put_field1411,
 record_put_field1411,record_names1411,record_match1411,record_create1411,record_create_copy1411,
 record_destroy1411};

static int MS f_GetRecordInfoFromTypeInfo(void *info,void **out){
 if(!out||!shell_access148(out,sizeof(*out),1))return (int)0x80070057u;
 *out=0;
 if(!info)return (int)0x80070057u;
 const void *const *methods=spy_methods1411(info);
 type_attr1411 *attr=0;
 int status=((int (MS *)(void *,type_attr1411 **))methods[3])(info,&attr);
 if(status<0)return status;
 if(!attr)return (int)0x80004005u;
 type_attr1411 metadata=*attr;
 ((void (MS *)(void *,type_attr1411 *))methods[19])(info,attr);
 if(metadata.kind!=1||metadata.bytes>4u*1024*1024)return (int)0x80028019u;
 static const uint8_t sizes[24]={[2]=2,[3]=4,[4]=4,[5]=8,[6]=8,[7]=8,[10]=4,[11]=2,
  [14]=16,[16]=1,[17]=1,[18]=2,[19]=4,[20]=8,[21]=8,[22]=4,[23]=4};
 for(unsigned i=0;i<metadata.variables;++i){
  record_var1411 *field=0;
  status=((int (MS *)(void *,unsigned,record_var1411 **))methods[6])(info,i,&field);
  if(status<0)return status;
  if(!field)return (int)0x80004005u;
  unsigned size=field->type<sizeof(sizes)?sizes[field->type]:0;
  int valid=field->kind==0&&size&&field->offset<=metadata.bytes&&size<=metadata.bytes-field->offset;
  ((void (MS *)(void *,record_var1411 *))methods[21])(info,field);
  if(!valid)return (int)0x80028019u;
 }
 record_info1411 *result=calloc8(1,sizeof(*result));
 if(!result)return (int)0x8007000eu;
 ((unsigned (MS *)(void *))methods[1])(info);
 result->methods=record_methods1411;
 result->refs=1;
 result->bytes=metadata.bytes;
 result->fields=metadata.variables;
 result->info=info;
 memcpy(result->guid,metadata.guid,16);
 *out=result;
 return 0;
}
