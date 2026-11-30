/* Normal in-process marshaling holds one reference until the packet is consumed. */
typedef struct {
 const void *const *unknown;
 const void *const *marshal;
 unsigned refs;
 void *outer;
} free_marshaler1411;
typedef struct {uint64_t process,serial;} free_packet1411;
typedef struct {uint64_t serial;void *object;} free_entry1411;
static free_entry1411 free_entries1411[64];
static lock142 free_lock1411;
static uint64_t free_serial1411;
static uint64_t free_process1411(void){
 static uint64_t identity;
 uint64_t value=__atomic_load_n(&identity,__ATOMIC_ACQUIRE);
 if(value)return value;
 uint32_t low,high;
 __asm__ volatile("rdtsc":"=a"(low),"=d"(high));
 uint64_t generated=((uint64_t)high<<32)|low;
 generated^=(uint64_t)job8->process_id<<32;
 if(!generated)generated=1;
 if(__atomic_compare_exchange_n(&identity,&value,generated,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
  return generated;
 return value;
}

static const uint8_t free_class1411[16]={
 0x22,0x99,0x72,0x47,0xba,0xc5,0xb4,0x45,0x8d,0x6b,0x14,0x11,0x6d,0x61,0x72,0x73
};
static unsigned MS free_add1411(free_marshaler1411 *self){
 return __atomic_add_fetch(&self->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS free_drop1411(free_marshaler1411 *self){
 unsigned count=__atomic_sub_fetch(&self->refs,1,__ATOMIC_ACQ_REL);
 if(!count)free8(self);
 return count;
}
static free_marshaler1411 *free_owner1411(void *interface){
 return (void *)((uint8_t *)interface - offsetof(free_marshaler1411,marshal));
}
static unsigned MS free_interface_add1411(void *interface){
 free_marshaler1411 *self=free_owner1411(interface);
 if(!self->outer)return free_add1411(self);
 return ((unsigned (MS *)(void *))spy_methods1411(self->outer)[1])(self->outer);
}
static unsigned MS free_interface_drop1411(void *interface){
 free_marshaler1411 *self=free_owner1411(interface);
 if(!self->outer)return free_drop1411(self);
 return ((unsigned (MS *)(void *))spy_methods1411(self->outer)[2])(self->outer);
}
static int MS free_query1411(free_marshaler1411 *self,const void *iid,void **out){
 if(!out||!iid)return (int)0x80004003u;
 *out=0;
 if(context_iid1411(iid,0)){free_add1411(self);*out=self;}
 else if(context_iid1411(iid,3)){
  free_interface_add1411(&self->marshal);
  *out=&self->marshal;
 }else return (int)0x80004002u;
 return 0;
}
static int MS free_interface_query1411(void *interface,const void *iid,void **out){
 free_marshaler1411 *self=free_owner1411(interface);
 if(self->outer)return ((int (MS *)(void *,const void *,void **))
                         spy_methods1411(self->outer)[0])(self->outer,iid,out);
 return free_query1411(self,iid,out);
}
static int free_options1411(unsigned destination,void *reserved,unsigned flags){
 if(reserved)return (int)0x80070057u;
 return destination==3&&!flags?0:(int)0x80004001u;
}
static int MS free_class_id1411(void *self,const void *iid,void *object,unsigned destination,
                                void *reserved,unsigned flags,void *out){
 (void)self;(void)iid;(void)object;
 int status=free_options1411(destination,reserved,flags);
 if(status)return status;
 if(!out)return (int)0x80004003u;
 memcpy(out,free_class1411,sizeof(free_class1411));
 return 0;
}
static int MS free_size1411(void *self,const void *iid,void *object,unsigned destination,
                            void *reserved,unsigned flags,unsigned *out){
 (void)self;(void)iid;(void)object;
 int status=free_options1411(destination,reserved,flags);
 if(status)return status;
 if(!out)return (int)0x80004003u;
 *out=sizeof(free_packet1411);
 return 0;
}
static void *free_take1411(uint64_t serial){
 void *object=0;
 lock_enter142(&free_lock1411);
 for(unsigned i=0;i<64;++i)if(free_entries1411[i].serial==serial){
  object=free_entries1411[i].object;
  free_entries1411[i]=(free_entry1411){0};
  break;
 }
 lock_leave142(&free_lock1411);
 return object;
}
static int MS free_write1411(void *self,void *stream,const void *iid,void *object,
                             unsigned destination,void *reserved,unsigned flags){
 (void)self;
 int status=free_options1411(destination,reserved,flags);
 if(status)return status;
 if(!stream||!iid||!object)return (int)0x80070057u;
 void *value=0;
 status=((int (MS *)(void *,const void *,void **))spy_methods1411(object)[0])(object,iid,&value);
 if(status<0)return status;
 if(!value)return (int)0x80004002u;
 free_packet1411 packet={free_process1411(),0};
 lock_enter142(&free_lock1411);
 for(unsigned i=0;i<64;++i)if(!free_entries1411[i].object){
  packet.serial=++free_serial1411;
  free_entries1411[i]=(free_entry1411){packet.serial,value};
  break;
 }
 lock_leave142(&free_lock1411);
 if(!packet.serial){spy_release1411(value);return (int)0x8007000eu;}
 unsigned written=0;
 status=((int (MS *)(void *,const void *,unsigned,unsigned *))spy_methods1411(stream)[4])(
  stream,&packet,sizeof(packet),&written);
 if(status>=0&&written!=sizeof(packet))status=(int)0x80030070u;
 if(status<0){
  void *pending=free_take1411(packet.serial);
  if(pending)spy_release1411(pending);
 }
 return status;
}
static int free_read1411(void *stream,void **object){
 if(!stream)return (int)0x80030009u;
 free_packet1411 packet;
 unsigned received=0;
 int status=((int (MS *)(void *,void *,unsigned,unsigned *))spy_methods1411(stream)[3])(
  stream,&packet,sizeof(packet),&received);
 if(status<0)return status;
 if(received!=sizeof(packet)||!packet.serial||packet.process!=free_process1411())
  return (int)0x8001011du;
 *object=free_take1411(packet.serial);
 return *object?0:(int)0x800401fdu;
}
static int MS free_unmarshal1411(void *self,void *stream,const void *iid,void **out){
 (void)self;
 if(!iid||!out)return (int)0x80004003u;
 *out=0;
 void *object=0;
 int status=free_read1411(stream,&object);
 if(status)return status;
 status=((int (MS *)(void *,const void *,void **))spy_methods1411(object)[0])(object,iid,out);
 spy_release1411(object);
 return status;
}
static int MS free_release_data1411(void *self,void *stream){
 (void)self;
 void *object=0;
 int status=free_read1411(stream,&object);
 if(!status)spy_release1411(object);
 return status;
}
static int MS free_disconnect1411(void *self,unsigned reserved){
 (void)self;
 return reserved?(int)0x80070057u:(int)0x80004001u;
}
static const void *const free_unknown_methods1411[]={free_query1411,free_add1411,free_drop1411};
static const void *const free_marshal_methods1411[]={free_interface_query1411,free_interface_add1411,
 free_interface_drop1411,free_class_id1411,free_size1411,free_write1411,free_unmarshal1411,
 free_release_data1411,free_disconnect1411};
static int MS f_CoCreateFreeThreadedMarshaler(void *outer,void **out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return (int)0x80004003u;
 *out=0;
 free_marshaler1411 *result=calloc8(1,sizeof(*result));
 if(!result)return (int)0x8007000eu;
 *result=(free_marshaler1411){free_unknown_methods1411,free_marshal_methods1411,1,outer};
 *out=result;
 return 0;
}
static int free_marshal_reader1411(const void *iid,void **out){
 void *object=0;
 int status=f_CoCreateFreeThreadedMarshaler(0,&object);
 if(status)return status;
 status=free_query1411(object,iid,out);
 free_drop1411(object);
 return status;
}
