// Current process, loaded image exports only. No symbol server or PDB fallback.
typedef struct {
 unsigned size,type;
 uint64_t reserved[2];
 unsigned index,bytes;
 uint64_t module;
 unsigned flags,pad;
 uint64_t value,address;
 unsigned reg,scope,tag,length,capacity;
 char name[1];
} symbol_info36;
_Static_assert(sizeof(symbol_info36)==88&&__builtin_offsetof(symbol_info36,name)==84,"SYMBOL_INFO");
static unsigned symbols_active36;
static int MS f_SymInitialize(HANDLE process,const char *path,int invade){
 if(process!=UINT64_MAX){last8(6);return 0;}
 if(!invade||path){last8(50);return 0;}
 if(__atomic_exchange_n(&symbols_active36,1,__ATOMIC_ACQ_REL)){last8(183);return 0;}
 return 1;
}
static int MS f_SymCleanup(HANDLE process){
 if(process!=UINT64_MAX||!__atomic_exchange_n(&symbols_active36,0,__ATOMIC_ACQ_REL)){
  last8(6);return 0;
 }
 return 1;
}
static int MS f_SymFromAddr(HANDLE process,uint64_t address,uint64_t *delta,symbol_info36 *out){
 if(process!=UINT64_MAX||!__atomic_load_n(&symbols_active36,__ATOMIC_ACQUIRE)){
  last8(6);return 0;
 }
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),3,0,0)||
    (delta&&sys8(W8_SYS_ACCESS,(uintptr_t)delta,8,2,0,0))){last8(998);return 0;}
 unsigned capacity=out->capacity;
 if(out->size!=sizeof(*out)||!capacity){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out+84,capacity,2,0,0)){last8(998);return 0;}
 symbol_info36 info={.size=sizeof(info),.flags=0x200,.tag=10,.capacity=capacity};
 unsigned error=pe8_export_name36(address,&info.module,&info.address,(char *)out+84,
                                 capacity,&info.length);
 if(error){last8(error);return 0;}
 memcpy(out,&info,84);
 if(delta)*delta=address-info.address;
 return 1;
}
