/* Win64 SAFEARRAY descriptions used by Automation callers. */
typedef struct {uint32_t elements;int32_t lower;} array_bound1411;
typedef struct {
 uint16_t dimensions,features;
 uint32_t element_bytes,locks;
 void *data;
 array_bound1411 bounds[];
} safe_array1411;
typedef union {uint8_t iid[16];void *record;uint32_t type[4];} array_metadata1411;
_Static_assert(offsetof(safe_array1411,data)==16&&sizeof(safe_array1411)==24,
               "Win64 SAFEARRAY ABI");
enum {
 ARRAY_EXTERNAL1411=7,ARRAY_RECORD1411=0x20,ARRAY_IID1411=0x40,ARRAY_TYPE1411=0x80,
 ARRAY_BSTR1411=0x100,ARRAY_UNKNOWN1411=0x200,ARRAY_DISPATCH1411=0x400,ARRAY_VARIANT1411=0x800
};
static array_metadata1411 *array_metadata_for1411(safe_array1411 *array){
 return (array_metadata1411 *)array-1;
}
static int MS f_SafeArrayAllocDescriptor(unsigned dimensions,safe_array1411 **out){
 if(!out)return (int)0x80070057u;
 *out=0;
 if(!dimensions||dimensions>UINT16_MAX)return (int)0x80070057u;
 array_metadata1411 *block=calloc8(1,sizeof(*block)+sizeof(safe_array1411)+
                                       dimensions*sizeof(array_bound1411));
 if(!block)return (int)0x8007000eu;
 *out=(safe_array1411 *)(block+1);
 (*out)->dimensions=(uint16_t)dimensions;
 return 0;
}
static int MS f_SafeArrayAllocDescriptorEx(uint16_t type,unsigned dimensions,safe_array1411 **out){
 int result=f_SafeArrayAllocDescriptor(dimensions,out);
 if(result)return result;
 safe_array1411 *array=*out;
 array_metadata1411 *meta=array_metadata_for1411(array);
 if(type==36)array->features=ARRAY_RECORD1411;
 else if(type==9||type==13){
  static const uint8_t unknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
  memcpy(meta->iid,unknown,sizeof(unknown));
  if(type==9){meta->iid[1]=4;meta->iid[2]=2;}
  array->features=ARRAY_IID1411;
 }else{
  array->features=ARRAY_TYPE1411;
  meta->type[3]=type;
 }
 return 0;
}
static int MS f_SafeArrayGetVartype(safe_array1411 *array,uint16_t *out){
 if(!array||!out)return (int)0x80070057u;
 unsigned features=array->features;
 if(features&ARRAY_RECORD1411)*out=36;
 else if(features&ARRAY_DISPATCH1411)*out=9;
 else if(features&ARRAY_UNKNOWN1411)*out=13;
 else if(features&ARRAY_TYPE1411)*out=(uint16_t)array_metadata_for1411(array)->type[3];
 else if(features&ARRAY_IID1411)*out=13;
 else return (int)0x80070057u;
 return 0;
}
static unsigned MS f_SafeArrayGetDim(const safe_array1411 *array){
 return array?array->dimensions:0;
}
static unsigned MS f_SafeArrayGetElemsize(const safe_array1411 *array){
 return array?array->element_bytes:0;
}
static int MS f_SafeArrayGetLBound(const safe_array1411 *array,unsigned dimension,int32_t *out){
 if(!array||!out)return (int)0x80070057u;
 if(!dimension||dimension>array->dimensions)return (int)0x8002000bu;
 *out=array->bounds[array->dimensions-dimension].lower;
 return 0;
}
static int MS f_SafeArrayGetUBound(const safe_array1411 *array,unsigned dimension,int32_t *out){
 if(!array||!out)return (int)0x80070057u;
 if(!dimension||dimension>array->dimensions)return (int)0x8002000bu;
 array_bound1411 bound=array->bounds[array->dimensions-dimension];
 *out=(int32_t)((uint32_t)bound.lower+bound.elements-1);
 return 0;
}
static int array_size1411(const safe_array1411 *array,size_t *bytes){
 if(!array->dimensions||!array->element_bytes)return (int)0x80070057u;
 size_t size=array->element_bytes;
 for(unsigned i=0;i<array->dimensions;++i){
  unsigned count=array->bounds[i].elements;
  if(count&&size>SIZE_MAX/count)return (int)0x8002000au;
  size*=count;
 }
 *bytes=size;
 return 0;
}
static int MS f_SafeArrayAllocData(safe_array1411 *array){
 if(!array||array->data)return (int)0x80070057u;
 size_t bytes;
 int status=array_size1411(array,&bytes);
 if(status)return status;
 array->data=calloc8(1,bytes?bytes:1);
 return array->data?0:(int)0x8007000eu;
}
static int MS f_SafeArraySetRecordInfo(safe_array1411 *array,void *record){
 if(!array||!(array->features&ARRAY_RECORD1411))return (int)0x80070057u;
 array_metadata1411 *meta=array_metadata_for1411(array);
 if(record)((unsigned (MS *)(void *))(*(const void *const **)record)[1])(record);
 void *old=meta->record;
 meta->record=record;
 if(old)((unsigned (MS *)(void *))(*(const void *const **)old)[2])(old);
 return 0;
}
static int MS f_SafeArrayDestroyDescriptor(safe_array1411 *array){
 if(!array)return 0;
 if(array->locks)return (int)0x8002000du;
 if(array->features&ARRAY_RECORD1411)f_SafeArraySetRecordInfo(array,0);
 if(!(array->features&3))free8(array_metadata_for1411(array));
 return 0;
}
static int MS f_SafeArrayDestroyData(safe_array1411 *array){
 if(!array)return (int)0x80070057u;
 if(array->locks)return (int)0x8002000du;
 if(!array->data)return 0;
 size_t bytes;
 int status=array_size1411(array,&bytes);
 if(status)return status;
 unsigned features=array->features;
 void *record=(features&ARRAY_RECORD1411)?array_metadata_for1411(array)->record:0;
 uint8_t *data=array->data;
 for(size_t offset=0;offset<bytes;offset+=array->element_bytes){
  if(record){
   status=((int (MS *)(void *,void *))(*(const void *const **)record)[4])(record,data+offset);
   if(status<0)return status;
  }else if(features&ARRAY_VARIANT1411){
   status=f_VariantClear(data+offset);
   if(status<0)return status;
  }else if(features&ARRAY_BSTR1411)f_SysFreeString(*(void **)(data+offset));
  else if(features&(ARRAY_UNKNOWN1411|ARRAY_DISPATCH1411)){
   void *element=*(void **)(data+offset);
   if(element)((unsigned (MS *)(void *))(*(const void *const **)element)[2])(element);
  }else break;
 }
 if(array->features&ARRAY_EXTERNAL1411)memset(data,0,bytes);
 else {free8(data);array->data=0;}
 return 0;
}
static int MS f_SafeArrayDestroy(safe_array1411 *array){
 if(!array)return 0;
 int status=f_SafeArrayDestroyData(array);
 return status?status:f_SafeArrayDestroyDescriptor(array);
}

static safe_array1411 *MS f_SafeArrayCreateVector(uint16_t type,int32_t lower,unsigned count){
 static const uint8_t sizes[24]={[2]=2,[3]=4,[4]=4,[5]=8,[6]=8,[7]=8,[8]=8,
  [9]=8,[10]=4,[11]=2,[12]=24,[13]=8,[14]=16,[16]=1,[17]=1,[18]=2,[19]=4,
  [20]=8,[21]=8,[22]=4,[23]=4};
 if(type>=sizeof(sizes)||!sizes[type])return 0;
 safe_array1411 *array=0;
 if(f_SafeArrayAllocDescriptorEx(type,1,&array))return 0;
 array->element_bytes=sizes[type];
 array->bounds[0]=(array_bound1411){count,lower};
 if(type==8)array->features|=ARRAY_BSTR1411;
 if(type==9)array->features|=ARRAY_DISPATCH1411;
 if(type==12)array->features|=ARRAY_VARIANT1411;
 if(type==13)array->features|=ARRAY_UNKNOWN1411;
 if(f_SafeArrayAllocData(array)){
  f_SafeArrayDestroyDescriptor(array);
  return 0;
 }
 array->features|=0x10;
 return array;
}
static int MS f_SafeArrayPutElement(safe_array1411 *array,const int32_t *indices,const void *value){
 if(!array||!indices||!array->data||!array->dimensions||!array->element_bytes)
  return (int)0x80070057u;
 size_t offset=0;
 for(unsigned i=array->dimensions;i;--i){
  array_bound1411 bound=array->bounds[i-1];
  int64_t index=(int64_t)indices[i-1]-bound.lower;
  if(index<0||(uint64_t)index>=bound.elements)return (int)0x8002000bu;
  if(offset>(SIZE_MAX-(size_t)index)/bound.elements)return (int)0x8002000au;
  offset=offset*bound.elements+(size_t)index;
 }
 if(offset>SIZE_MAX/array->element_bytes)return (int)0x8002000au;
 uint8_t *output=(uint8_t *)array->data+offset*array->element_bytes;
 if(array->features&ARRAY_BSTR1411){
  void *copy=value?f_SysAllocStringByteLen(value,f_SysStringByteLen(value)):0;
  if(value&&!copy)return (int)0x8007000eu;
  f_SysFreeString(*(void **)output);
  *(void **)output=copy;
 }else if(array->features&(ARRAY_UNKNOWN1411|ARRAY_DISPATCH1411)){
  if(value)((unsigned (MS *)(const void *))(*(const void *const **)value)[1])(value);
  void *old=*(void **)output;
  *(const void **)output=value;
  if(old)((unsigned (MS *)(void *))(*(const void *const **)old)[2])(old);
 }else if(array->features&ARRAY_VARIANT1411){
  return f_VariantCopy(output,value);
 }else if(array->features&ARRAY_RECORD1411)return (int)0x80004001u;
 else{
  if(!value)return (int)0x80070057u;
  memcpy(output,value,array->element_bytes);
 }
 return 0;
}
