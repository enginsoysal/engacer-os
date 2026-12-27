/* Executable sections are arrays of bytes, never host instructions. The
 * Windows bridge only receives copied names and validated guest addresses. */
#include "interpret36.h"
#include "include/x86emu.h"
extern void *calloc8(size_t,size_t);
extern void free8(void *);
extern NORETURN void exit8(unsigned);
enum {STACK36=0x60000000,STACK_SIZE36=1048576,GATE36=0x70000000,RETURN36=0x71000000};
/* Guest heap is disjoint from the PE, stack and callback namespace.
 * Ownership tags distinguish fixed local blocks from process-heap blocks. */
typedef struct block36 {
 struct block36 *next;
 unsigned start,bytes,owner;
 void *backing;
 unsigned writable;
 uint8_t data[];
} block36;
struct interp36 {
 block36 *blocks;
 x86emu_t cpu;
 uint64_t msr[X86EMU_MSRS];
 uint8_t perm[X86EMU_MSRS];
 win_pe32_image1410 layout;
 uint8_t *image,*stack,rights[WIN_PE32_IMAGE_LIMIT1410/4096];
 struct {char module[128],symbol[128];} *imports;
 unsigned count,capacity,err,finished,gate;
 result36 *result;
};
unsigned image36(interp36 *p){return p->layout.preferred;}
unsigned allocate36(interp36 *p,unsigned n,unsigned owner){
 if(!owner)return 0;
 if(!n)n=1;
 unsigned at=0x80000000u;
 block36 **slot=&p->blocks;
 while(*slot){
  if(n<=(*slot)->start-at)break;
  at=((*slot)->start+(*slot)->bytes+15)&~15u;
  slot=&(*slot)->next;
 }
 if(n>0xfffe0000u-at)return 0;
 block36 *b=calloc8(1,sizeof(*b)+n);
 if(!b)return 0;
 b->start=at;b->bytes=n;b->owner=owner;b->next=*slot;*slot=b;
 return at;
}
unsigned capacity36(interp36 *p,unsigned address,unsigned owner){
 for(block36 *b=p->blocks;b;b=b->next)
  if(b->start==address&&b->owner==owner)return b->bytes;
 return 0;
}
unsigned release36(interp36 *p,unsigned address,unsigned owner){
 block36 **slot=&p->blocks;
 while(*slot){
  block36 *b=*slot;
  if(b->start==address&&b->owner==owner){
   *slot=b->next;free8(b);return 1;
  }
  slot=&b->next;
 }
 return 0;
}
unsigned view36(interp36 *p,void *base,unsigned bytes,unsigned write){
 if(!base||!bytes)return 0;
 unsigned at=0x80000000u;
 block36 **slot=&p->blocks;
 while(*slot){
  if(at<=(*slot)->start&&bytes<=(*slot)->start-at)break;
  at=((*slot)->start+(*slot)->bytes+65535u)&~65535u;
  slot=&(*slot)->next;
 }
 if(at>0xfffe0000u||bytes>0xfffe0000u-at)return 0;
 block36 *b=calloc8(1,sizeof(*b));if(!b)return 0;
 b->backing=base;b->bytes=bytes;b->writable=write;b->start=at;
 b->next=*slot;*slot=b;return at;
}
void *unview36(interp36 *p,unsigned address){
 block36 **slot=&p->blocks;
 while(*slot){
  block36 *b=*slot;
  if(b->start==address&&b->backing)return b->backing;
  slot=&b->next;
 }
 return 0;
}
static void *heap_span36(interp36 *p,unsigned address,unsigned n,unsigned write){
 for(block36 *b=p->blocks;b&&b->start<=address;b=b->next)
  if(n<=b->bytes&&address-b->start<=b->bytes-n){
   if(b->backing&&write&&!b->writable)return 0;
   uint8_t *base=b->backing?b->backing:b->data;
   return base+(address-b->start);
  }
 return 0;
}
static unsigned fault36(x86emu_t *cpu,unsigned addr){
 interp36 *p=cpu->_private;
 if(!p->err){p->err=998;p->result->fault=addr;}
 x86emu_stop(cpu);
 return 1;
}
static int exception36(x86emu_t *cpu,uint8_t vector,unsigned type){
 (void)type;
 return (int)fault36(cpu,vector);
}
static unsigned access36(x86emu_t *cpu,unsigned addr,unsigned *value,unsigned type){
 interp36 *p=cpu->_private;
 unsigned mode=type&~255u,sz=type&255u;
 if(p->err||sz>2||mode>X86EMU_MEMIO_X)return fault36(cpu,addr);
 unsigned n=1u<<sz,off=addr-p->layout.preferred;
 uint8_t *ptr;
 if(off<=p->layout.bytes-n){
  unsigned bit=mode==X86EMU_MEMIO_X?1:mode==X86EMU_MEMIO_W?2:4;
  if(!(p->rights[off>>12]&p->rights[(off+n-1)>>12]&bit))return fault36(cpu,addr);
  ptr=p->image+off;
 }else if(addr-STACK36<=STACK_SIZE36-n&&mode!=X86EMU_MEMIO_X)ptr=p->stack+(addr-STACK36);
 else if(mode==X86EMU_MEMIO_X||!(ptr=heap_span36(p,addr,n,mode==X86EMU_MEMIO_W)))return fault36(cpu,addr);
 if(mode==X86EMU_MEMIO_W)memcpy(ptr,value,n);
 else{*value=0;memcpy(value,ptr,n);}
 return 0;
}
unsigned x86emu_read_byte_noperm(x86emu_t *cpu,unsigned addr){
 unsigned v=0;
 access36(cpu,addr,&v,X86EMU_MEMIO_R);
 return v;
}
/* Logging and debug dumps are not part of this port. Never silently
 * acknowledge a call to a missing extension. */
unsigned x86emu_clear_log(x86emu_t *cpu,int flush){(void)cpu;(void)flush;exit8(50);}
void x86emu_dump(x86emu_t *cpu,int flags){(void)cpu;(void)flags;exit8(50);}
void x86emu_reset_access_stats(x86emu_t *cpu){(void)cpu;exit8(50);}
static int before36(x86emu_t *cpu){
 interp36 *p=cpu->_private;
 unsigned pc=cpu->x86.R_EIP;
 if(p->err)return 1;
 if(pc==RETURN36){terminate36(p,cpu->x86.R_EAX);return 1;}
 if(pc>=GATE36&&!(pc&15)&&(pc-GATE36)/16<p->count){
  p->gate=(pc-GATE36)/16+1;
  return 1;
 }
 return 0;
}
unsigned load_word36(interp36 *p,unsigned index,unsigned *value){
 unsigned sp=p->cpu.x86.R_ESP;
 if(index>(UINT32_MAX-sp)/4)return 998;
 return access36(&p->cpu,sp+4*index,value,2)?998:0;
}
unsigned return36(interp36 *p,unsigned words,unsigned value){
 unsigned pc,sp=p->cpu.x86.R_ESP;
 if(load_word36(p,0,&pc)||words>=(UINT32_MAX-sp)/4)return 998;
 p->cpu.x86.R_EAX=value;p->cpu.x86.R_EIP=pc;p->cpu.x86.R_ESP+=4*(words+1);
 return 0;
}
void terminate36(interp36 *p,unsigned code){p->finished=1;p->result->exit_code=code;}
static unsigned name36(interp36 *p,unsigned rva,char out[128]){
 for(unsigned i=0;i<128;++i){
  if(rva>=p->layout.bytes||!win_pe32_mapped1410(&p->layout,rva,1))return 0;
  out[i]=(char)p->image[rva++];
  if(!out[i])return i!=0;
 }
 return 0;
}
void *span36(interp36 *p,unsigned address,unsigned n,unsigned write){
 if(!n)return 0;
 unsigned off=address-p->layout.preferred;
 if(n<=p->layout.bytes&&off<=p->layout.bytes-n){
  for(unsigned i=off>>12;i<=(off+n-1)>>12;++i)
   if(!(p->rights[i]&(write?2:4)))return 0;
  return p->image+off;
 }
 if(n<=STACK_SIZE36&&address-STACK36<=STACK_SIZE36-n)return p->stack+(address-STACK36);
 return heap_span36(p,address,n,write);
}
unsigned string36(interp36 *p,unsigned address,unsigned wide,char *out,unsigned cap){
 if(!address||wide>1)return 998;
 for(unsigned i=0;i<cap;i++){
  unsigned value=0;
  if(access36(&p->cpu,address,&value,wide))return 998;
  if(value>127)return 50;
  out[i]=(char)value;
  if(!value)return 0;
  if(address>UINT32_MAX-(1u<<wide))return 998;
  address+=1u<<wide;
 }
 return 206;
}
unsigned gate36(interp36 *p,const char *module,const char *symbol){
 unsigned m=0,n=0;
 while(m<128&&module[m])++m;
 while(n<128&&symbol[n])++n;
 if(!m||m>=128||!n||n>=128)return 0;
 for(unsigned i=0;i<p->count;i++)
  if(!memcmp(module,p->imports[i].module,m+1)&&!memcmp(symbol,p->imports[i].symbol,n+1))return GATE36+i*16;
 if(p->count==p->capacity){
    unsigned cap=p->capacity?p->capacity*2:32;
    if(cap>(RETURN36-GATE36)/16)return 0;
    void *list=calloc8(cap,sizeof(*p->imports));
    if(!list)return 0;
    if(p->count){memcpy(list,p->imports,p->count*sizeof(*p->imports));free8(p->imports);}
    p->imports=list;p->capacity=cap;
   }
 memcpy(p->imports[p->count].module,module,m+1);
 memcpy(p->imports[p->count].symbol,symbol,n+1);
 return GATE36+p->count++*16;
}
static unsigned bind36(interp36 *p){
 win_pe32_directory1410 dir=p->layout.directories[1];
 if(!dir.bytes)return 0;
 for(;dir.bytes>=20;dir.bytes-=20,dir.rva+=20){
  uint8_t *desc=p->image+dir.rva;
  unsigned table=win_pe32_u321410(desc),dll=win_pe32_u321410(desc+12),iat=win_pe32_u321410(desc+16);
  if(!table&&!dll&&!iat&&!win_pe32_u321410(desc+4)&&!win_pe32_u321410(desc+8))return 0;
  if(!iat||!dll)return 193;
  if(!table)table=iat;
  for(;;table+=4,iat+=4){
   if(!win_pe32_mapped1410(&p->layout,table,4)||!win_pe32_mapped1410(&p->layout,iat,4))return 193;
   unsigned name=win_pe32_u321410(p->image+table);
   if(!name)break;
   if(name&0x80000000u)return 50;
   char module[128],symbol[128];
   if(!name36(p,dll,module)||!name36(p,name+2,symbol))return 193;
   unsigned gate=gate36(p,module,symbol);
   if(!gate)return 8;
   memcpy(p->image+iat,&gate,4);
  }
 }
 return 193;
}
static unsigned run36(interp36 *p,win_pe32_read1410 reader,void *ctx,unsigned bytes,bridge36 bridge){
 win_pe32_image1410 *h=&p->layout;
 if(!win_pe32_layout36(reader,ctx,bytes,h,0,1)||h->preferred<65536||h->preferred>STACK36-h->bytes)return 193;
 /* Delay imports are resolved by the guest delay-load thunk via the API bridge. */
 if(h->directories[9].bytes)return 50;
 p->image=calloc8(1,h->bytes);p->stack=calloc8(1,STACK_SIZE36);
 if(!p->image||!p->stack)return 8;
 if(reader(ctx,0,p->image,h->headers))return 1117;
 memset(p->rights,4,(h->headers+4095)/4096);
 for(unsigned i=0;i<h->sections;++i){
  win_pe32_section1410 *s=h->section+i;
  if(s->bytes&&reader(ctx,s->raw,p->image+s->rva,s->bytes))return 1117;
  unsigned flags=((s->flags>>29)&1)|((s->flags>>30)&2)|((s->flags>>28)&4);
  memset(p->rights+(s->rva>>12),flags,(s->size+4095)/4096);
 }
 unsigned status=bind36(p);
 if(status)return status;
 x86emu_t *c=&p->cpu;
 c->_private=p;c->memio=access36;c->intr=exception36;c->code_check=before36;
 c->x86.msr=p->msr;c->x86.msr_perm=p->perm;c->x86.R_EFLG=2;
 for(unsigned i=0;i<6;i++){c->x86.seg[i].limit=UINT32_MAX;c->x86.seg[i].acc=i==1?0x49b:0x493;}
 c->x86.R_EIP=h->preferred+h->entry;c->x86.R_ESP=STACK36+STACK_SIZE36-16;
 unsigned sentinel=RETURN36;
 memcpy(p->stack+STACK_SIZE36-16,&sentinel,4);
 while(!p->finished&&!p->err){
  p->gate=0;
  c->max_instr=c->x86.R_TSC+1000000;
  unsigned reason=x86emu_run(c,X86EMU_RUN_MAX_INSTR);
  p->result->steps=c->x86.R_TSC;p->result->pc=c->x86.R_EIP;
  if(p->err||p->finished)break;
  if(!p->gate){if(reason==X86EMU_RUN_MAX_INSTR)continue;return 50;}
  unsigned i=p->gate-1;
  memcpy(p->result->module,p->imports[i].module,128);memcpy(p->result->symbol,p->imports[i].symbol,128);
  status=bridge(p,p->imports[i].module,p->imports[i].symbol);
  if(status)return status;
  if(!p->finished&&c->x86.R_EIP==p->result->pc)return 50;
 }
 return p->err;
}
unsigned interpret36(win_pe32_read1410 reader,void *ctx,unsigned bytes,bridge36 bridge,result36 *result){
 if(!reader||!bridge||!result)return 87;
 memset(result,0,sizeof(*result));
 interp36 *p=calloc8(1,sizeof(*p));
 if(!p)return 8;
 p->result=result;
 unsigned status=run36(p,reader,ctx,bytes,bridge);
 if(p->image)free8(p->image);
 if(p->stack)free8(p->stack);
 if(p->imports)free8(p->imports);
 while(p->blocks){block36 *b=p->blocks;p->blocks=b->next;free8(b);}
 free8(p);
 return status;
}
