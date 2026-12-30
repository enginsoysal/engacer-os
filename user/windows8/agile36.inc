/* A usage cookie keeps the process MTA alive independently of explicit
 * per-thread CoInitializeEx calls. Protected by apartment_lock144. */
typedef struct mta_cookie36 {struct mta_cookie36 *next;HANDLE id;} mta_cookie36;
static mta_cookie36 *mta_users36;
static uint64_t mta_next36;
static int implicit_mta36(void){
 if(mta_users36)return 1;
 for(apartment144 *p=apartments144;p;p=p->next)if(!p->model&&p->count)return 1;
 return 0;
}
static int MS f_CoIncrementMTAUsage(HANDLE *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return (int)0x80070057u;
 *out=0;
 mta_cookie36 *c=alloc8(sizeof(*c));
 if(!c)return (int)0x8007000eu;
 lock_enter142(&apartment_lock144);
 if(mta_next36==UINT64_MAX){
  lock_leave142(&apartment_lock144);free8(c);return (int)0x8007000eu;
 }
 c->id=++mta_next36;c->next=mta_users36;mta_users36=c;*out=c->id;
 lock_leave142(&apartment_lock144);
 return 0;
}
static int MS f_CoDecrementMTAUsage(HANDLE id){
 lock_enter142(&apartment_lock144);
 mta_cookie36 **p=&mta_users36;
 while(*p&&(*p)->id!=id)p=&(*p)->next;
 mta_cookie36 *c=*p;
 if(c)*p=c->next;
 lock_leave142(&apartment_lock144);
 if(!c)return (int)0x80070057u;
 free8(c);return 0;
}
static int MS f_CoGetApartmentType(unsigned *kind,unsigned *qualifier){
 if(!kind||!qualifier||sys8(W8_SYS_ACCESS,(uintptr_t)kind,4,2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)qualifier,4,2,0,0))return (int)0x80070057u;
 lock_enter142(&apartment_lock144);
 apartment144 *a=apartment_find144(tid142());
 unsigned implicit=!a&&implicit_mta36();
 *kind=a?a->type:implicit?1u:UINT32_MAX;
 *qualifier=implicit;
 lock_leave142(&apartment_lock144);
 return *kind==UINT32_MAX?(int)0x800401f0u:0;
}
static int agile_ready36(void){
 lock_enter142(&apartment_lock144);
 int ready=apartment_find144(tid142())!=0||implicit_mta36();
 lock_leave142(&apartment_lock144);
 return ready;
}
/* Only direct references to objects advertising IAgileObject are
 * transferable here. Never expose a raw apartment-affine interface. */
typedef struct {const void *const *vtable;unsigned refs;void *object;} agile_ref36;
static const uint8_t agile_marker36[]={0x94,0x2b,0xea,0x94,0xcc,0xe9,0xe0,0x49,0xc0,0xff,0xee,0x64,0xca,0x8f,0x5b,0x90};
static unsigned MS agile_add36(agile_ref36 *r){
 return __atomic_add_fetch(&r->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS agile_release36(agile_ref36 *r){
 unsigned left=__atomic_sub_fetch(&r->refs,1,__ATOMIC_ACQ_REL);
 if(!left){spy_release1411(r->object);free8(r);}
 return left;
}
static int MS agile_qi36(agile_ref36 *r,const void *iid,void **out){
 static const uint8_t unknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 static const uint8_t reference[16]={0x43,0x6a,0x3f,0xc0,0xa4,0x65,0x18,0x98,0x98,0x7e,0xe0,0xb8,0x10,0xd2,0xa6,0xf2};
 if(!out)return (int)0x80004003u;
 *out=0;
 if(!iid)return (int)0x80070057u;
 if(memcmp(iid,unknown,16)&&memcmp(iid,reference,16)&&memcmp(iid,agile_marker36,16))return (int)0x80004002u;
 agile_add36(r);*out=r;return 0;
}
static int agile_query36(void *object,const void *iid,void **out){
 int status=((int(MS*)(void*,const void*,void**))spy_methods1411(object)[0])(object,iid,out);
 return status<0?status:*out?status:(int)0x80004002u;
}
static int MS agile_resolve36(agile_ref36 *r,const void *iid,void **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 if(!iid)return (int)0x80070057u;
 if(!agile_ready36())return (int)0x800401f0u;
 return agile_query36(r->object,iid,out);
}
static int MS f_RoGetAgileReference(unsigned options,const void *iid,void *object,void **out){
 static const void *const methods[]={agile_qi36,agile_add36,agile_release36,agile_resolve36};
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return (int)0x80004003u;
 *out=0;
 if(options>1||!iid||!object||sys8(W8_SYS_ACCESS,(uintptr_t)iid,16,1,0,0))return (int)0x80070057u;
 if(!agile_ready36())return (int)0x800401f0u;
 void *marker=0,*target=0;
 int status=agile_query36(object,agile_marker36,&marker);
 if(status<0)return status;
 spy_release1411(marker);
 status=agile_query36(object,iid,&target);
 if(status<0)return status;
 agile_ref36 *r=alloc8(sizeof(*r));
 if(!r){spy_release1411(target);return (int)0x8007000eu;}
 *r=(agile_ref36){methods,1,target};*out=r;return 0;
}
