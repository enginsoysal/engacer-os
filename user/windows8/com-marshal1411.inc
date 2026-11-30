/* OBJREF_CUSTOM framing for app-provided COM marshalers. */
#include "com-free-marshal1411.inc"
typedef struct {
 uint32_t signature,kind;
 uint8_t iid[16],class_id[16];
 uint32_t extension,reserved;
} com_custom_reference1411;
_Static_assert(sizeof(com_custom_reference1411)==48,"OBJREF_CUSTOM header size");

static int custom_marshaler1411(void *object,void **marshal){
 static const uint8_t marshal_iid[16]={3,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 *marshal=0;
 int status=((int (MS *)(void *,const void *,void **))spy_methods1411(object)[0])(
  object,marshal_iid,marshal);
 if(status<0)return status;
 return *marshal?0:(int)0x80004002u;
}
static int MS f_CoGetMarshalSizeMax(unsigned *out,const void *iid,void *object,
                                    unsigned destination,void *reserved,unsigned flags){
 if(!out||!iid||!object||reserved||destination>5||flags>2||
    sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)iid,16,1,0,0))return (int)0x80070057u;
 *out=0;
 if(!apartment_refs1411())return (int)0x800401f0u;
 void *marshal=0;
 int status=custom_marshaler1411(object,&marshal);
 if(status)return status;
 unsigned bytes=0;
 status=((int (MS *)(void *,const void *,void *,unsigned,void *,unsigned,unsigned *))
         spy_methods1411(marshal)[4])(marshal,iid,object,destination,reserved,flags,&bytes);
 spy_release1411(marshal);
 if(status<0)return status;
 if(bytes>UINT32_MAX-sizeof(com_custom_reference1411))return (int)0x80070216u;
 *out=bytes+sizeof(com_custom_reference1411);
 return 0;
}
static int MS f_CoMarshalInterface(void *stream,const void *iid,void *object,
                                   unsigned destination,void *reserved,unsigned flags){
 if(!stream||!iid||!object||reserved||destination>5||flags>2||
    sys8(W8_SYS_ACCESS,(uintptr_t)iid,16,1,0,0))return (int)0x80070057u;
 if(!apartment_refs1411())return (int)0x800401f0u;
 void *marshal=0;
 int status=custom_marshaler1411(object,&marshal);
 if(status)return status;
 const void *const *methods=spy_methods1411(marshal);
 com_custom_reference1411 reference={.signature=0x574f454d,.kind=4};
 memcpy(reference.iid,iid,sizeof(reference.iid));
 status=((int (MS *)(void *,const void *,void *,unsigned,void *,unsigned,void *))methods[3])(
  marshal,iid,object,destination,reserved,flags,reference.class_id);
 if(status>=0){
  unsigned written=0;
  status=((int (MS *)(void *,const void *,unsigned,unsigned *))spy_methods1411(stream)[4])(
   stream,&reference,sizeof(reference),&written);
  if(status>=0&&written!=sizeof(reference))status=(int)0x80030070u;
 }
 if(status>=0)
  status=((int (MS *)(void *,void *,const void *,void *,unsigned,void *,unsigned))methods[5])(
   marshal,stream,iid,object,destination,reserved,flags);
 spy_release1411(marshal);
 return status;
}

static int read_custom_marshaler1411(void *stream,com_custom_reference1411 *reference,
                                     void **marshal){
 static const uint8_t iid[16]={3,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 if(!stream)return (int)0x80030009u;
 if(!apartment_refs1411())return (int)0x800401f0u;
 unsigned bytes=0;
 int status=((int (MS *)(void *,void *,unsigned,unsigned *))spy_methods1411(stream)[3])(
  stream,reference,sizeof(*reference),&bytes);
 if(status<0)return status;
 if(bytes!=sizeof(*reference)||reference->signature!=0x574f454d)
  return (int)0x8001011du;
 if(reference->kind!=4)return (int)0x80004001u;
 /* The protocol reserves this field. The header is followed by the custom payload. */
 if(!memcmp(reference->class_id,free_class1411,16))return free_marshal_reader1411(iid,marshal);
 return f_CoCreateInstance(reference->class_id,0,1,iid,marshal);
}

static int MS f_CoUnmarshalInterface(void *stream,const void *iid,void **out){
 static const uint8_t unknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)||
    !iid||sys8(W8_SYS_ACCESS,(uintptr_t)iid,16,1,0,0))return (int)0x80070057u;
 *out=0;
 com_custom_reference1411 reference;
 void *marshal=0;
 int status=read_custom_marshaler1411(stream,&reference,&marshal);
 if(status<0)return status;
 if(!marshal)return (int)0x80004002u;
 const void *requested=!memcmp(iid,unknown,16)?reference.iid:iid;
 status=((int (MS *)(void *,void *,const void *,void **))spy_methods1411(marshal)[6])(
  marshal,stream,requested,out);
 spy_release1411(marshal);
 return status;
}

static int MS f_CoReleaseMarshalData(void *stream){
 com_custom_reference1411 reference;
 void *marshal=0;
 int status=read_custom_marshaler1411(stream,&reference,&marshal);
 if(status<0)return status;
 if(!marshal)return (int)0x80004002u;
 status=((int (MS *)(void *,void *))spy_methods1411(marshal)[7])(marshal,stream);
 spy_release1411(marshal);
 return status;
}
