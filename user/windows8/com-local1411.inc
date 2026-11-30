static void com_local_broker_publish1411(const uint8_t *,void *);
/* Class factories remain in the apartment that registered them. */
typedef struct {
 uint8_t clsid[16];
 void *factory;
 unsigned apartment,cookie;
} com_local_class1411;
static com_local_class1411 com_local_classes1411[32];
static unsigned com_local_class_cookie1411;
static lock142 com_local_class_lock1411;

static int MS f_CoRegisterClassObject(const void *clsid,void *object,unsigned context,
                                     unsigned flags,unsigned *cookie){
 static const uint8_t factory_iid[16]={1,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 if(!shell_access148(cookie,sizeof(*cookie),1))return (int)0x80004003u;
 *cookie=0;
 if(!shell_access148(clsid,16,0)||!shell_access148(object,sizeof(void *),0))
  return (int)0x80004003u;
 if(context!=4||flags!=1)return (int)0x80004001u;
 if(!apartment_refs1411())return (int)0x800401f0u;
 unsigned apartment=tid142();
 const void *const *methods=spy_methods1411(object);
 if(!shell_access148(methods,3*sizeof(*methods),0))return (int)0x80004003u;
 uint8_t id[16];
 memcpy(id,clsid,sizeof(id));
 void *factory=0;
 int status=((int (MS *)(void *,const void *,void **))methods[0])(object,factory_iid,&factory);
 if(status<0)return status;
 if(!factory)return (int)0x80004002u;
 if(!apartment_refs1411()){spy_release1411(factory);return (int)0x800401f0u;}
 lock_enter142(&com_local_class_lock1411);
 unsigned slot=0;
 while(slot<32&&com_local_classes1411[slot].factory)++slot;
 if(slot<32&&com_local_class_cookie1411<UINT32_MAX){
  com_local_class1411 *entry=com_local_classes1411+slot;
  memcpy(entry->clsid,id,sizeof(entry->clsid));
  entry->factory=factory;
  entry->apartment=apartment;
  *cookie=entry->cookie=++com_local_class_cookie1411;
 }
 lock_leave142(&com_local_class_lock1411);
 if(*cookie){
  com_local_broker_publish1411(id,factory);
  return 0;
 }
 spy_release1411(factory);
 return (int)0x8007000eu;
}

static void *com_local_remove1411(unsigned apartment,unsigned cookie){
 void *factory=0;
 lock_enter142(&com_local_class_lock1411);
 for(unsigned i=0;i<32;++i){
  com_local_class1411 *entry=com_local_classes1411+i;
  if(entry->factory&&entry->apartment==apartment&&(!cookie||entry->cookie==cookie)){
   factory=entry->factory;
   memset(entry,0,sizeof(*entry));
   break;
  }
 }
 lock_leave142(&com_local_class_lock1411);
 return factory;
}

static void com_local_cleanup1411(unsigned apartment){
 void *factory;
 while((factory=com_local_remove1411(apartment,0)))spy_release1411(factory);
}

static int MS f_CoRevokeClassObject(unsigned cookie){
 if(!apartment_refs1411())return (int)0x800401f0u;
 void *factory=cookie?com_local_remove1411(tid142(),cookie):0;
 if(!factory)return (int)0x80070057u;
 spy_release1411(factory);
 return 0;
}

static int com_local_factory1411(const void *clsid,const void *iid,void **out){
 unsigned apartment=tid142();
 void *factory=0;
 lock_enter142(&com_local_class_lock1411);
 for(unsigned i=0;i<32;++i){
  const com_local_class1411 *entry=com_local_classes1411+i;
  if(entry->factory&&entry->apartment==apartment&&!memcmp(entry->clsid,clsid,16)){
   factory=entry->factory;
   break;
  }
 }
 lock_leave142(&com_local_class_lock1411);
 if(!factory)return (int)0x80040154u;
 const void *const *methods=spy_methods1411(factory);
 ((unsigned (MS *)(void *))methods[1])(factory);
 int status=((int (MS *)(void *,const void *,void **))methods[0])(factory,iid,out);
 spy_release1411(factory);
 return status;
}
