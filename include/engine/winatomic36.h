#ifndef ENGINE_WINATOMIC36_H
#define ENGINE_WINATOMIC36_H
#include <stdint.h>
/* LONG has 32 bits on both Windows ABIs. Unsigned arithmetic implements
 * wraparound without signed overflow. All five operations are full barriers. */
static inline uint32_t exchange36(volatile uint32_t *p,uint32_t value){
 return __atomic_exchange_n(p,value,__ATOMIC_SEQ_CST);
}
static inline uint32_t compare_exchange36(volatile uint32_t *p,uint32_t value,uint32_t expected){
 __atomic_compare_exchange_n(p,&expected,value,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);
 return expected;
}
static inline uint32_t exchange_add36(volatile uint32_t *p,uint32_t value){
 return __atomic_fetch_add(p,value,__ATOMIC_SEQ_CST);
}
static inline uint32_t increment36(volatile uint32_t *p){
 return __atomic_add_fetch(p,1u,__ATOMIC_SEQ_CST);
}
static inline uint32_t decrement36(volatile uint32_t *p){
 return __atomic_sub_fetch(p,1u,__ATOMIC_SEQ_CST);
}
#endif
