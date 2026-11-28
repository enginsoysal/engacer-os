/* Local Automation error objects and thread-owned error publication. */
typedef struct error_info1411 error_info1411;
typedef struct {const void *const *methods;error_info1411 *owner;} error_interface1411;
struct error_info1411 {
 error_interface1411 create,read;
 unsigned refs,help_context;
 lock142 lock;
 uint8_t guid[16];
 WCHAR *text[3];
};
static const uint8_t error_unknown_iid1411[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
static const uint8_t error_read_iid1411[16]={0x20,0xb1,0xf2,0x1c,0x7d,0x54,0x1b,0x10,0x8e,0x65,8,0,0x2b,0x2b,0xd1,0x19};
static const uint8_t error_create_iid1411[16]={0x40,0x33,0xf0,0x22,0x7d,0x54,0x1b,0x10,0x8e,0x65,8,0,0x2b,0x2b,0xd1,0x19};
static void *error_slot1411[16];

static unsigned MS error_add_ref1411(error_interface1411 *self){
 return __atomic_add_fetch(&self->owner->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS error_release1411(error_interface1411 *self){
 error_info1411 *object=self->owner;
 unsigned refs=__atomic_sub_fetch(&object->refs,1,__ATOMIC_ACQ_REL);
 if(!refs){
  for(unsigned i=0;i<3;++i)f_SysFreeString(object->text[i]);
  free8(object);
 }
 return refs;
}
static int MS error_query1411(error_interface1411 *self,const void *iid,void **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 if(!iid)return (int)0x80004003u;
 if(!memcmp(iid,error_create_iid1411,16)||!memcmp(iid,error_unknown_iid1411,16))
  *out=&self->owner->create;
 else if(!memcmp(iid,error_read_iid1411,16))*out=&self->owner->read;
 if(!*out)return (int)0x80004002u;
 error_add_ref1411(self);
 return 0;
}
static int error_text_set1411(error_interface1411 *self,const WCHAR *text,unsigned index){
 WCHAR *copy=f_SysAllocString(text);
 if(text&&!copy)return (int)0x8007000eu;
 error_info1411 *object=self->owner;
 lock_enter142(&object->lock);
 WCHAR *previous=object->text[index];
 object->text[index]=copy;
 lock_leave142(&object->lock);
 f_SysFreeString(previous);
 return 0;
}
static int error_text_get1411(error_interface1411 *self,WCHAR **out,unsigned index){
 if(!out)return (int)0x80004003u;
 error_info1411 *object=self->owner;
 lock_enter142(&object->lock);
 const WCHAR *value=object->text[index];
 *out=f_SysAllocString(value);
 lock_leave142(&object->lock);
 return value&&!*out?(int)0x8007000eu:0;
}
static int MS error_set_guid1411(error_interface1411 *self,const void *guid){
 if(!guid)return (int)0x80004003u;
 lock_enter142(&self->owner->lock);
 memcpy(self->owner->guid,guid,16);
 lock_leave142(&self->owner->lock);
 return 0;
}
static int MS error_get_guid1411(error_interface1411 *self,void *guid){
 if(!guid)return (int)0x80004003u;
 lock_enter142(&self->owner->lock);
 memcpy(guid,self->owner->guid,16);
 lock_leave142(&self->owner->lock);
 return 0;
}
static int MS error_set_source1411(error_interface1411 *self,const WCHAR *s){return error_text_set1411(self,s,0);}
static int MS error_set_description1411(error_interface1411 *self,const WCHAR *s){return error_text_set1411(self,s,1);}
static int MS error_set_help_file1411(error_interface1411 *self,const WCHAR *s){return error_text_set1411(self,s,2);}
static int MS error_get_source1411(error_interface1411 *self,WCHAR **s){return error_text_get1411(self,s,0);}
static int MS error_get_description1411(error_interface1411 *self,WCHAR **s){return error_text_get1411(self,s,1);}
static int MS error_get_help_file1411(error_interface1411 *self,WCHAR **s){return error_text_get1411(self,s,2);}
static int MS error_set_help_context1411(error_interface1411 *self,unsigned context){
 __atomic_store_n(&self->owner->help_context,context,__ATOMIC_RELAXED);
 return 0;
}
static int MS error_get_help_context1411(error_interface1411 *self,unsigned *context){
 if(!context)return (int)0x80004003u;
 *context=__atomic_load_n(&self->owner->help_context,__ATOMIC_RELAXED);
 return 0;
}
static const void *const error_create_methods1411[]={error_query1411,error_add_ref1411,error_release1411,
 error_set_guid1411,error_set_source1411,error_set_description1411,error_set_help_file1411,error_set_help_context1411};
static const void *const error_read_methods1411[]={error_query1411,error_add_ref1411,error_release1411,
 error_get_guid1411,error_get_source1411,error_get_description1411,error_get_help_file1411,error_get_help_context1411};

static int MS f_CreateErrorInfo(void **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 error_info1411 *object=calloc8(1,sizeof(*object));
 if(!object)return (int)0x8007000eu;
 object->refs=1;
 object->create=(error_interface1411){error_create_methods1411,object};
 object->read=(error_interface1411){error_read_methods1411,object};
 *out=&object->create;
 return 0;
}
static int MS f_SetErrorInfo(unsigned reserved,void *object){
 if(reserved)return (int)0x80070057u;
 unsigned slot=tid142()&255;
 if(slot>=sizeof(error_slot1411)/sizeof(*error_slot1411))return (int)0x8000ffffu;
 if(object)((unsigned (MS *)(void *))(*(const void *const **)object)[1])(object);
 void *old=error_slot1411[slot];
 error_slot1411[slot]=object;
 if(old)((unsigned (MS *)(void *))(*(const void *const **)old)[2])(old);
 return 0;
}
static int MS f_GetErrorInfo(unsigned reserved,void **out){
 if(reserved)return (int)0x80070057u;
 if(!out)return (int)0x80004003u;
 *out=0;
 unsigned slot=tid142()&255;
 if(slot>=sizeof(error_slot1411)/sizeof(*error_slot1411))return (int)0x8000ffffu;
 *out=error_slot1411[slot];
 error_slot1411[slot]=0;
 return *out?0:1;
}
