#ifndef ENGINE_APARTMENT36_H
#define ENGINE_APARTMENT36_H
/* The caller owns the thread state. A failed initialization never
 * acquires a reference and cannot change the concurrency model. */
static unsigned apartment_admit36(unsigned reserved,unsigned flags,unsigned refs,unsigned model){
 if(reserved||(flags&~14u))return 0x80070057u;
 if(refs&&model!=(flags&2u))return 0x80010106u;
 if(refs==0xffffffffu)return 0x8007000eu;
 return refs?1u:0u;
}
#endif
