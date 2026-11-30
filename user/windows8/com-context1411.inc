/* Apartment-local IComThreadingInfo with a stable COM identity. */
typedef struct com_thread_context1411 {
 const void *const *methods;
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
static int context_supports1411(const uint8_t *iid){
 static const uint8_t unknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 static const uint8_t info[16]={0xce,1,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 return !memcmp(iid,unknown,16)||!memcmp(iid,info,16);
}
static int MS context_query1411(com_thread_context1411 *context,const void *iid,void **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 if(!iid)return (int)0x80004003u;
 if(!context_supports1411(iid))return (int)0x80004002u;
 context_add1411(context);
 *out=context;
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

static int MS f_CoGetObjectContext(const void *iid,void **out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return (int)0x80004003u;
 *out=0;
 if(!iid||sys8(W8_SYS_ACCESS,(uintptr_t)iid,16,1,0,0))return (int)0x80004003u;
 unsigned thread=tid142();
 lock_enter142(&apartment_lock144);
 apartment144 *apartment=apartment_find144(thread);
 if(!apartment){lock_leave142(&apartment_lock144);return (int)0x800401f0u;}
 if(!context_supports1411(iid)){lock_leave142(&apartment_lock144);return (int)0x80004002u;}
 com_thread_context1411 *context=apartment->context;
 if(!context){
  context=calloc8(1,sizeof(*context));
  if(!context){lock_leave142(&apartment_lock144);return (int)0x8007000eu;}
  context->methods=context_methods1411;
  context->refs=1;
  context->thread=thread;
  context->type=apartment->type;
  apartment->context=context;
 }
 context_add1411(context);
 lock_leave142(&apartment_lock144);
 *out=context;
 return 0;
}

static void apartment_free144(apartment144 *apartment){
 if(apartment->context)context_release1411(apartment->context);
 free8(apartment);
}
