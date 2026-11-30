/* Metadata and ownership for ITypeInfo returned by an MSFT library. */
typedef struct {
 uint8_t guid[16];
 uint32_t locale,reserved;
 int32_t constructor,destructor;
 void *schema;
 uint32_t bytes,kind;
 uint16_t functions,variables,implemented,vtable_bytes,alignment,flags,major,minor;
 uint64_t alias[2],idl[2];
} type_attr1411;
_Static_assert(sizeof(type_attr1411)==96&&offsetof(type_attr1411,bytes)==40,"Win64 TYPEATTR ABI");
typedef struct {
 const void *const *methods;
 unsigned refs,index;
 typelib1411 *library;
 type_attr1411 attr;
} typeinfo1411;
static const uint8_t *typelib_entry_guid1411(const typelib1411 *,const uint8_t *);

static unsigned MS typeinfo_add1411(typeinfo1411 *self){
 return __atomic_add_fetch(&self->refs,1,__ATOMIC_RELAXED);
}
static unsigned MS typeinfo_drop1411(typeinfo1411 *self){
 unsigned refs=__atomic_sub_fetch(&self->refs,1,__ATOMIC_ACQ_REL);
 if(!refs){typelib_drop1411(self->library);free8(self);}
 return refs;
}
static int MS typeinfo_query1411(typeinfo1411 *self,const void *iid,void **out){
 static const uint8_t type[16]={1,4,2,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 if(!iid||!out)return (int)0x80004003u;
 *out=0;
 if(!context_iid1411(iid,0)&&memcmp(iid,type,16))return (int)0x80004002u;
 typeinfo_add1411(self);
 *out=self;
 return 0;
}
static int MS typeinfo_get_attr1411(typeinfo1411 *self,type_attr1411 **out){
 if(!out)return (int)0x80004003u;
 *out=0;
 if(self->attr.kind==6)return (int)0x80004001u;
 type_attr1411 *copy=alloc8(sizeof(*copy));
 if(!copy)return (int)0x8007000eu;
 *copy=self->attr;
 *out=copy;
 return 0;
}
static int MS typeinfo_parent1411(typeinfo1411 *self,void **out,unsigned *index){
 if(!out||!index)return (int)0x80004003u;
 typelib_add1411(self->library);
 *out=self->library;
 *index=self->index;
 return 0;
}
static int MS typeinfo_unavailable1411(typeinfo1411 *self){
 (void)self;
 return (int)0x80004001u;
}
static void MS typeinfo_release_attr1411(typeinfo1411 *self,type_attr1411 *attr){
 (void)self;
 free8(attr);
}
static void MS typeinfo_release_descriptor1411(typeinfo1411 *self,void *descriptor){
 (void)self;(void)descriptor;
}
static const void *const typeinfo_methods1411[]={
 typeinfo_query1411,typeinfo_add1411,typeinfo_drop1411,typeinfo_get_attr1411,
 /* GetTypeComp, GetFuncDesc, GetVarDesc, GetNames */
 typeinfo_unavailable1411,typeinfo_unavailable1411,typeinfo_unavailable1411,typeinfo_unavailable1411,
 /* GetRefTypeOfImplType, GetImplTypeFlags, GetIDsOfNames, Invoke */
 typeinfo_unavailable1411,typeinfo_unavailable1411,typeinfo_unavailable1411,typeinfo_unavailable1411,
 /* GetDocumentation, GetDllEntry, GetRefTypeInfo, AddressOfMember */
 typeinfo_unavailable1411,typeinfo_unavailable1411,typeinfo_unavailable1411,typeinfo_unavailable1411,
 /* CreateInstance, GetMops, GetContainingTypeLib and descriptor releases */
 typeinfo_unavailable1411,typeinfo_unavailable1411,typeinfo_parent1411,
 typeinfo_release_attr1411,typeinfo_release_descriptor1411,typeinfo_release_descriptor1411
};
static int typeinfo_create1411(typelib1411 *library,unsigned index,const uint8_t *entry,void **out){
 typeinfo1411 *info=calloc8(1,sizeof(*info));
 if(!info)return (int)0x8007000eu;
 info->methods=typeinfo_methods1411;
 info->refs=1;
 info->index=index;
 info->library=library;
 typelib_add1411(library);
 const uint8_t *guid=typelib_entry_guid1411(library,entry);
 if(guid)memcpy(info->attr.guid,guid,16);
 unsigned kind=msft_word1411(entry),members=msft_word1411(entry+24);
 unsigned implemented=msft_word1411(entry+76),version=msft_word1411(entry+56);
 info->attr.locale=library->attr.locale;
 info->attr.constructor=-1;
 info->attr.destructor=-1;
 info->attr.bytes=msft_word1411(entry+80);
 info->attr.kind=kind&15;
 info->attr.alignment=(kind>>11)&31;
 info->attr.functions=(uint16_t)members;
 info->attr.variables=(uint16_t)(members>>16);
 info->attr.implemented=(uint16_t)implemented;
 info->attr.vtable_bytes=(uint16_t)(implemented>>16);
 info->attr.flags=(uint16_t)msft_word1411(entry+48);
 info->attr.major=(uint16_t)version;
 info->attr.minor=(uint16_t)(version>>16);
 *out=info;
 return 0;
}
