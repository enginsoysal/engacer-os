/* In-memory COM properties. The store owns a copy of every key and value.
 * Publishing a change replaces the old allocation only after a full copy. */
typedef struct {
 uint16_t type,reserved[3];
 union {uint64_t bits;WCHAR *text;char *bytes;float single;double real;};
 uint64_t tail;
} pv36;
_Static_assert(sizeof(pv36)==24,"AMD64 property value");
typedef struct {uint8_t guid[16];uint32_t id;} property_key36;
typedef struct {property_key36 key;pv36 value;} property_entry36;
typedef struct {
 const void *const *vtable;
 unsigned refs,count,capacity;
 lock142 lock;
 property_entry36 *entries;
} property_store36;
static unsigned MS pv_clear36(pv36 *v){
 if(!v)return 0x80070057u;
 if(v->type==30||v->type==31||v->type==72){
  if(v->bytes)free8(v->bytes);
 }else{
  int hr=f_VariantClear(v);
  if(hr)return (unsigned)hr;
 }
 memset(v,0,sizeof(*v));return 0;
}
static unsigned pv_clone36(pv36 *out,const pv36 *v){
 if(v->type!=30&&v->type!=31&&v->type!=72){
  if(v->type&0x4000)return 0x80004001u;
  return (unsigned)f_VariantCopy(out,v);
 }
 pv36 copy=*v;
 if(v->bytes){
  size_t n=v->type==72?16:v->type==30?len8(v->bytes)+1:(wlen8(v->text)+1)*sizeof(WCHAR);
  copy.bytes=alloc8(n);
  if(!copy.bytes)return 0x8007000eu;
  memcpy(copy.bytes,v->bytes,n);
 }
 *out=copy;return 0;
}
static unsigned MS store_add36(property_store36 *o){
 return __atomic_add_fetch(&o->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS store_release36(property_store36 *o){
 unsigned n=__atomic_sub_fetch(&o->refs,1,__ATOMIC_ACQ_REL);
 if(!n){
  for(unsigned i=0;i<o->count;++i)pv_clear36(&o->entries[i].value);
  if(o->entries)free8(o->entries);
  free8(o);
 }
 return n;
}
static unsigned MS store_query36(property_store36 *o,const void *iid,void **out){
 static const uint8_t store[16]={0xeb,0x8e,0x6d,0x88,0xf2,0x8c,0x46,0x44,0x8d,2,0xcd,0xba,0x1d,0xbd,0xcf,0x99};
 static const uint8_t unknown[16]={0,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 if(!out)return 0x80004003u;
 *out=0;
 if(!iid)return 0x80070057u;
 if(memcmp(iid,store,16)&&memcmp(iid,unknown,16))return 0x80004002u;
 store_add36(o);*out=o;return 0;
}
static unsigned MS store_count36(property_store36 *o,unsigned *count){
 if(!count)return 0x80004003u;
 lock_enter142(&o->lock);*count=o->count;lock_leave142(&o->lock);return 0;
}
static unsigned MS store_at36(property_store36 *o,unsigned i,property_key36 *key){
 if(!key)return 0x80004003u;
 lock_enter142(&o->lock);
 unsigned hr=i<o->count?0:0x80070057u;
 if(!hr)*key=o->entries[i].key;
 lock_leave142(&o->lock);return hr;
}
static unsigned store_find36(property_store36 *o,const property_key36 *key){
 unsigned i=0;
 while(i<o->count&&memcmp(key,&o->entries[i].key,sizeof(*key)))++i;
 return i;
}
static unsigned MS store_get36(property_store36 *o,const property_key36 *key,pv36 *out){
 if(!out||!key)return 0x80004003u;
 memset(out,0,sizeof(*out));
 lock_enter142(&o->lock);
 unsigned i=store_find36(o,key);
 unsigned hr=i==o->count?0:pv_clone36(out,&o->entries[i].value);
 lock_leave142(&o->lock);return hr;
}
static unsigned MS store_set36(property_store36 *o,const property_key36 *key,const pv36 *v){
 if(!key||!v)return 0x80004003u;
 pv36 next={0};
 unsigned hr=pv_clone36(&next,v);
 if(hr)return hr;
 lock_enter142(&o->lock);
 unsigned i=store_find36(o,key);
 if(i==o->capacity){
  unsigned cap=i?2*i:4;
  property_entry36 *entries=cap>i?f_realloc(o->entries,(size_t)cap*sizeof(*entries)):0;
  if(!entries){lock_leave142(&o->lock);pv_clear36(&next);return 0x8007000eu;}
  o->entries=entries;o->capacity=cap;
 }
 if(i<o->count)pv_clear36(&o->entries[i].value);
 else ++o->count;
 o->entries[i]=(property_entry36){*key,next};
 lock_leave142(&o->lock);return 0;
}
static unsigned MS store_commit36(property_store36 *o){
 /* SetValue publishes immediately. Compact excess capacity at the sync
  * boundary. Memory stores have no persistent backing file. */
 lock_enter142(&o->lock);
 if(o->count&&o->count<o->capacity){
  property_entry36 *compact=f_realloc(o->entries,(size_t)o->count*sizeof(*compact));
  if(compact){o->entries=compact;o->capacity=o->count;}
 }
 lock_leave142(&o->lock);return 0;
}
static unsigned MS store_create36(const void *iid,void **out){
 static const void *const methods[]={store_query36,store_add36,store_release36,store_count36,
  store_at36,store_get36,store_set36,store_commit36};
 if(!out)return 0x80004003u;
 *out=0;
 property_store36 *o=alloc8(sizeof(*o));
 if(!o)return 0x8007000eu;
 memset(o,0,sizeof(*o));o->refs=1;o->vtable=methods;
 unsigned hr=store_query36(o,iid,out);store_release36(o);return hr;
}
static int pv_integer36(const pv36 *v,uint64_t *magnitude){
 int64_t n;
 switch(v->type){
 case 16:n=(int8_t)v->bits;break;
 case 2:case 11:n=(int16_t)v->bits;break;
 case 3:case 10:case 22:n=(int32_t)v->bits;break;
 case 20:n=(int64_t)v->bits;break;
 case 17:*magnitude=(uint8_t)v->bits;return 1;
 case 18:*magnitude=(uint16_t)v->bits;return 1;
 case 19:case 23:*magnitude=(uint32_t)v->bits;return 1;
 case 21:*magnitude=v->bits;return 1;
 default:return 0;
 }
 *magnitude=n<0?0-(uint64_t)n:(uint64_t)n;
 return n<0?-1:1;
}
static unsigned MS pv_text36(const pv36 *v,WCHAR *out,unsigned cap){
 if(!v||!out||!cap)return 0x80070057u;
 out[0]=0;
 const WCHAR *text=0;
 WCHAR digits[22];unsigned i=21;
 digits[i]=0;
 if(v->type==8||v->type==31)text=v->text;
 else if(v->type==30&&v->bytes){
  size_t len=len8(v->bytes),n=len<cap?len:cap-1;
  for(size_t j=0;j<n;++j)out[j]=(unsigned char)v->bytes[j];
  out[n]=0;return len<cap?0:0x8007007au;
 }else if(v->type>1){
  uint64_t n;int sign=pv_integer36(v,&n);
  if(!sign)return 0x80004001u;
  do{digits[--i]=(WCHAR)('0'+n%10);n/=10;}while(n);
  if(sign<0)digits[--i]='-';
  text=digits+i;
 }
 if(!text)return 0;
 size_t len=wlen8(text),n=len<cap?len:cap-1;
 memcpy(out,text,n*sizeof(WCHAR));out[n]=0;
 return len<cap?0:0x8007007au;
}
static int pv_digit36(WCHAR c){return c>='0'&&c<='9';}
static int pv_strings36(const WCHAR *a,const WCHAR *b){
 if(!a)a=u"";
 if(!b)b=u"";
 while(*a&&*b){
  if(pv_digit36(*a)&&pv_digit36(*b)){
   const WCHAR *x=a,*y=b;
   while(*a=='0')++a;
   while(*b=='0')++b;
   size_t m=0,n=0;
   while(pv_digit36(a[m]))++m;
   while(pv_digit36(b[n]))++n;
   if(m!=n)return m<n?-1:1;
   for(size_t i=0;i<m;++i)if(a[i]!=b[i])return a[i]<b[i]?-1:1;
   if(a-x!=b-y)return a-x>b-y?-1:1;
   a+=m;b+=n;
  }else{
   int cmp=crt_wcsnicmp36(a,b,1);
   if(cmp)return cmp<0?-1:1;
   ++a;++b;
  }
 }
 return !!*a-!!*b;
}
static int MS __attribute__((target("sse2"))) pv_compare36(const pv36 *a,const pv36 *b){
 if(a->type<=1||b->type<=1)return (a->type>1)-(b->type>1);
 uint64_t x=0,y=0;
 int sx=pv_integer36(a,&x),sy=pv_integer36(b,&y);
 if(sx&&sy)return sx!=sy?(sx<sy?-1:1):sx*((x>y)-(x<y));
 if((sx||a->type==4||a->type==5)&&(sy||b->type==4||b->type==5)){
  double left=sx?sx*(double)x:a->type==4?a->single:a->real;
  double right=sy?sy*(double)y:b->type==4?b->single:b->real;
  return (left>right)-(left<right);
 }
 if(a->type==8&&b->type==8)return pv_strings36(a->text,b->text);
 if(a->type!=b->type)return a->type<b->type?-1:1;
 /* Unsupported aggregate types cannot safely be compared as scalars. */
 fail8("VariantCompare requires a supported scalar or BSTR value.");
}
