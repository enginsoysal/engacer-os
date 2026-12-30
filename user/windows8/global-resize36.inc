/* Global handles survive reallocation of moveable memory. Fixed handles
 * are pointers and can move only with the explicit GMEM_MOVEABLE flag. */
static uintptr_t MS f_GlobalReAlloc(uintptr_t handle,size_t bytes,unsigned flags){
 if(flags&~0x21c2u){last8(87);return 0;}
 lock_enter142(&global_lock146);
 global_object146 *o=global_find146(handle);
 unsigned error=0;
 if(!o){error=6;goto done;}
 if(o->flags&GLOBAL_SYSTEM146){error=5;goto done;}
 if(flags&0x80){
  if(!(o->flags&2)&&(flags&2)){
   if(global_generation146==GLOBAL_MAX_GEN146){error=1816;goto done;}
   o->handle=GLOBAL_TAG146|((uintptr_t)++global_generation146<<1)|1u;
   o->flags|=2;
  }
  goto done;
 }
 if(!bytes&&(o->flags&2)){
  if(o->locks){error=212;goto done;}
  if(o->pointer)free8(o->pointer);
  o->pointer=0;o->bytes=0;goto done;
 }
 size_t prior=o->bytes;
 size_t actual=global_resize36(o->pointer,bytes);
 if(!actual){
  if(o->locks||(!(flags&2)&&o->pointer)){error=8;goto done;}
  void *next=alloc8(bytes?bytes:1);
  if(!next){error=8;goto done;}
  actual=allocation_size8(next);
  if(o->pointer){
   memcpy(next,o->pointer,prior<bytes?prior:bytes);
   free8(o->pointer);
  }
  o->pointer=next;
  if(!(o->flags&2))o->handle=(uintptr_t)next;
 }
 if((flags&0x40)&&actual>prior)memset((uint8_t*)o->pointer+prior,0,actual-prior);
 o->bytes=actual;
done:
 handle=error?0:o->handle;
 lock_leave142(&global_lock146);
 if(error)last8(error);
 return handle;
}
