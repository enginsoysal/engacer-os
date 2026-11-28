/* Process-wide policy in the shared startup page, inherited explicitly by the
 * child broker. AMD64 does not enable an alignment-fixup emulation mode. */
static unsigned MS f_GetErrorMode(void){return __atomic_load_n(&job8->error_mode148,__ATOMIC_ACQUIRE);}
static unsigned MS f_SetErrorMode(unsigned mode){if(mode&~0x8007u)fail8("This Windows error-mode bit is not supported.");return __atomic_exchange_n(&job8->error_mode148,mode&~4u,__ATOMIC_ACQ_REL);}
static unsigned MS f_GetThreadErrorMode(void){
 return thread_error_modes1411[tid142()&255u];
}
static int MS f_SetThreadErrorMode(unsigned mode,unsigned *previous){
 if(mode&~0x8003u){last8(87);return 0;}
 if(previous&&sys8(W8_SYS_ACCESS,(uintptr_t)previous,sizeof(*previous),2,0,0)){
  last8(998);return 0;
 }
 unsigned *current=thread_error_modes1411+(tid142()&255u);
 if(previous)*previous=*current;
 *current=mode;
 return 1;
}
