/* Apartment-local IComThreadingInfo with a stable COM identity. */
typedef struct com_thread_context1411 {
 const void *const *methods;
 const void *const *object_methods;
 unsigned refs,thread,type;
 uint8_t logical_id[16];
 unsigned has_logical_id;
} com_thread_context1411;

static unsigned MS context_add1411(com_thread_context1411 *context){
 return __atomic_add_fetch(&context->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS context_release1411(com_thread_context1411 *context){
 unsigned remaining=__atomic_sub_fetch(&context->refs,1,__ATOMIC_ACQ_REL);
 if(!remaining)free8(context);
 return remaining;
}
static int context_iid1411(const uint8_t *iid,unsigned id){
 const uint8_t expected[16]={id&255,id>>8,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 return !memcmp(iid,expected,16);
}
static void *context_interface1411(com_thread_context1411 *context,const uint8_t *iid){
 if(context_iid1411(iid,0x1ce))return context;
 if(context_iid1411(iid,0)||context_iid1411(iid,0x1c0)||context_iid1411(iid,0x1c6))
  return &context->object_methods;
 return 0;
}
static int MS context_query1411(com_thread_context1411 *context,const void *iid,void **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 if(!iid)return (int)0x80004003u;
 *out=context_interface1411(context,iid);
 if(!*out)return (int)0x80004002u;
 context_add1411(context);
 return 0;
}
static int context_thread1411(const com_thread_context1411 *context){
 if(context->thread!=tid142())return (int)0x8001010eu;
 lock_enter142(&apartment_lock144);
 apartment144 *apartment=apartment_find144(context->thread);
 int active=apartment&&apartment->context==context;
 lock_leave142(&apartment_lock144);
 return active?0:(int)0x80010108u;
}
static int MS context_apartment_type1411(com_thread_context1411 *context,unsigned *out){
 if(!out)return (int)0x80004003u;
 int status=context_thread1411(context);
 if(status)return status;
 *out=context->type;
 return 0;
}
static int MS context_thread_type1411(com_thread_context1411 *context,unsigned *out){
 if(!out)return (int)0x80004003u;
 unsigned type;
 int status=context_apartment_type1411(context,&type);
 if(status)return status;
 *out=type!=1;
 return 0;
}
static int MS context_get_logical1411(com_thread_context1411 *context,void *out){
 if(!out)return (int)0x80004003u;
 int status=context_thread1411(context);
 if(status)return status;
 if(!context->has_logical_id){
  status=f_CoCreateGuid(context->logical_id);
  if(status)return status;
  context->has_logical_id=1;
 }
 memcpy(out,context->logical_id,16);
 return 0;
}
static int MS context_set_logical1411(com_thread_context1411 *context,const void *id){
 if(!id)return (int)0x80004003u;
 int status=context_thread1411(context);
 if(status)return status;
 memcpy(context->logical_id,id,16);
 context->has_logical_id=1;
 return 0;
}
static const void *const context_methods1411[]={context_query1411,context_add1411,
 context_release1411,context_apartment_type1411,context_thread_type1411,
 context_get_logical1411,context_set_logical1411};

static com_thread_context1411 *context_from_object1411(void *object){
 return (void *)((uint8_t *)object-offsetof(com_thread_context1411,object_methods));
}
static int MS object_context_query1411(void *object,const void *iid,void **out){
 return context_query1411(context_from_object1411(object),iid,out);
}
static unsigned MS object_context_add1411(void *object){
 return context_add1411(context_from_object1411(object));
}
static unsigned MS object_context_release1411(void *object){
 return context_release1411(context_from_object1411(object));
}
static int MS object_context_remove1411(void *object,const void *id){
 if(!id)return (int)0x80004003u;
 int status=context_thread1411(context_from_object1411(object));
 return status?status:(int)0x80004005u;
}
static int MS object_context_set1411(void *object,const void *id,unsigned flags,void *value){
 (void)flags;
 (void)value;
 return object_context_remove1411(object,id);
}
static int MS object_context_get1411(void *object,const void *id,unsigned *flags,void **value){
 if(!id||!flags||!value)return (int)0x80004003u;
 int status=context_thread1411(context_from_object1411(object));
 if(status)return status;
 *flags=0;
 *value=0;
 return 0;
}

typedef struct {const void *const *methods;unsigned refs;} context_enum1411;
static unsigned MS context_enum_add1411(context_enum1411 *object){
 return __atomic_add_fetch(&object->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS context_enum_release1411(context_enum1411 *object){
 unsigned remaining=__atomic_sub_fetch(&object->refs,1,__ATOMIC_ACQ_REL);
 if(!remaining)free8(object);
 return remaining;
}
static int MS context_enum_query1411(context_enum1411 *object,const void *iid,void **out){
 if(!iid||!out)return (int)0x80004003u;
 *out=0;
 if(!context_iid1411(iid,0)&&!context_iid1411(iid,0x1c1))return (int)0x80004002u;
 context_enum_add1411(object);
 *out=object;
 return 0;
}
static int MS context_enum_next1411(context_enum1411 *object,unsigned count,void *values,unsigned *fetched){
 (void)object;
 if(!fetched||(!values&&count))return (int)0x80004003u;
 *fetched=0;
 return count!=0;
}
static int MS context_enum_skip1411(context_enum1411 *object,unsigned count){(void)object;return count!=0;}
static int MS context_enum_reset1411(context_enum1411 *object){(void)object;return 0;}
static int MS context_enum_count1411(context_enum1411 *object,unsigned *count){
 (void)object;
 if(!count)return (int)0x80004003u;
 *count=0;
 return 0;
}
static int MS context_enum_clone1411(context_enum1411 *object,void **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 context_enum1411 *copy=calloc8(1,sizeof(*copy));
 if(!copy)return (int)0x8007000eu;
 *copy=(context_enum1411){object->methods,1};
 *out=copy;
 return 0;
}
static const void *const context_enum_methods1411[]={context_enum_query1411,context_enum_add1411,
 context_enum_release1411,context_enum_next1411,context_enum_skip1411,context_enum_reset1411,
 context_enum_clone1411,context_enum_count1411};

static int MS object_context_enum1411(void *object,void **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 int status=context_thread1411(context_from_object1411(object));
 if(status)return status;
 context_enum1411 *result=calloc8(1,sizeof(*result));
 if(!result)return (int)0x8007000eu;
 *result=(context_enum1411){context_enum_methods1411,1};
 *out=result;
 return 0;
}
static void MS object_context_reserved1411(void *object){(void)object;}
static const void *const object_context_methods1411[]={object_context_query1411,object_context_add1411,
 object_context_release1411,object_context_set1411,object_context_remove1411,object_context_get1411,
 object_context_enum1411,object_context_reserved1411,object_context_reserved1411,
 object_context_reserved1411,object_context_reserved1411,object_context_reserved1411,
 object_context_reserved1411,object_context_reserved1411};

static int context_get1411(const void *iid,void **out,unsigned retain){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return (int)0x80004003u;
 *out=0;
 if(!iid||sys8(W8_SYS_ACCESS,(uintptr_t)iid,16,1,0,0))return (int)0x80004003u;
 unsigned thread=tid142();
 lock_enter142(&apartment_lock144);
 apartment144 *apartment=apartment_find144(thread);
 if(!apartment){lock_leave142(&apartment_lock144);return (int)0x800401f0u;}
 com_thread_context1411 *context=apartment->context;
 if(!context){
  context=calloc8(1,sizeof(*context));
  if(!context){lock_leave142(&apartment_lock144);return (int)0x8007000eu;}
  context->methods=context_methods1411;
  context->object_methods=object_context_methods1411;
  context->refs=1;
  context->thread=thread;
  context->type=apartment->type;
  apartment->context=context;
 }
 void *result=context_interface1411(context,iid);
 if(result&&retain)context_add1411(context);
 lock_leave142(&apartment_lock144);
 *out=result;
 return result?0:(int)0x80004002u;
}

static int MS f_CoGetObjectContext(const void *iid,void **out){
 return context_get1411(iid,out,1);
}
static int MS f_CoGetContextToken(void **out){
 static const uint8_t iid[16]={0xc6,1,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 return context_get1411(iid,out,0);
}

static void apartment_free144(apartment144 *apartment){
 if(apartment->context)context_release1411(apartment->context);
 free8(apartment);
}
